#include "commun.h"

/* Réponse : 1er octet '+' (succès) ou '-' (erreur), puis le contenu. */
static void repondre(Canal c, char statut, const char *data, size_t n) {
    char *r = malloc(n + 1);
    if (!r) return;
    r[0] = statut;
    memcpy(r + 1, data, n);
    envoyer_msg(c, r, (uint32_t)(n + 1));
    free(r);
}

static void texte(Canal c, char statut, const char *s) {
    repondre(c, statut, s, strlen(s));
}

/* Lit un flux en entier (limité à TAILLE_MAX - 1). */
static char *lire_flux(FILE *f, size_t *n) {
    char *buf = malloc(TAILLE_MAX);
    if (buf) *n = fread(buf, 1, TAILLE_MAX - 1, f);
    return buf;
}

static void traiter(Canal c, const char *cmd) {
    size_t n = 0;
    char *res;

    if (strncmp(cmd, "cd ", 3) == 0) {          /* cd : dans le serveur lui-même */
        if (chdir(cmd + 3) == 0) texte(c, '+', "");
        else texte(c, '-', "cd : dossier introuvable\n");
    } else if (strncmp(cmd, "get ", 4) == 0) {  /* get : envoyer un fichier */
        FILE *f = fopen(cmd + 4, "rb");
        if (!f) { texte(c, '-', "get : fichier introuvable\n"); return; }
        res = lire_flux(f, &n);
        if (!res || ferror(f)) texte(c, '-', "get : lecture impossible\n");
        else repondre(c, '+', res, n);
        free(res);
        fclose(f);
    } else {                                    /* toute autre commande */
        char ligne[TAILLE_CMD + 32];
        snprintf(ligne, sizeof ligne, "( %s\n) 2>&1 </dev/null", cmd);
        FILE *p = popen(ligne, "r");
        if (!p) { texte(c, '-', "execution impossible\n"); return; }
        res = lire_flux(p, &n);
        if (res) repondre(c, '+', res, n);
        else texte(c, '-', "memoire insuffisante\n");
        free(res);
        pclose(p);
    }
}

static void session(Canal c) {
    uint32_t n;
    char *cmd;
    while ((cmd = recevoir_msg(c, &n)) != NULL) {
        if (n >= TAILLE_CMD || strcmp(cmd, "exit") == 0) { free(cmd); break; }
        printf("Commande recue : %s\n", cmd);
        fflush(stdout);
        traiter(c, cmd);
        free(cmd);
    }
}

int main(void) {
    signal(SIGPIPE, SIG_IGN);
#ifdef USE_SSL
    SSL_CTX *ctx = SSL_CTX_new(TLS_server_method());
    if (!ctx ||
        SSL_CTX_use_certificate_file(ctx, "cert.pem", SSL_FILETYPE_PEM) != 1 ||
        SSL_CTX_use_PrivateKey_file(ctx, "key.pem", SSL_FILETYPE_PEM) != 1) {
        ERR_print_errors_fp(stderr);
        return 1;
    }
#endif
    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) { perror("socket"); return 1; }
    int opt = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof opt);

    struct sockaddr_in a = {0};
    a.sin_family = AF_INET;
    a.sin_port = htons(PORT);
    a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);  /* 127.0.0.1 seulement */

    if (bind(s, (struct sockaddr *)&a, sizeof a) < 0) { perror("bind"); return 1; }
    if (listen(s, 5) < 0) { perror("listen"); return 1; }
    printf("Serveur en attente sur 127.0.0.1:%d\n", PORT);
    fflush(stdout);

    for (;;) {                                   /* un client à la fois */
        int fd = accept(s, NULL, NULL);
        if (fd < 0) { perror("accept"); continue; }
#ifdef USE_SSL
        SSL *ssl = SSL_new(ctx);
        SSL_set_fd(ssl, fd);
        if (SSL_accept(ssl) == 1) { session(ssl); SSL_shutdown(ssl); }
        else ERR_print_errors_fp(stderr);
        SSL_free(ssl);
#else
        session(fd);
#endif
        close(fd);
    }
}
