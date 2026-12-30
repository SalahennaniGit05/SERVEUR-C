#include "commun.h"

int main(void) {
    signal(SIGPIPE, SIG_IGN);
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) { perror("socket"); return 1; }

    struct sockaddr_in a = {0};
    a.sin_family = AF_INET;
    a.sin_port = htons(PORT);
    inet_pton(AF_INET, "127.0.0.1", &a.sin_addr);
    if (connect(fd, (struct sockaddr *)&a, sizeof a) < 0) { perror("connect"); return 1; }

#ifdef USE_SSL
    SSL_CTX *ctx = SSL_CTX_new(TLS_client_method());
    if (!ctx || SSL_CTX_load_verify_locations(ctx, "cert.pem", NULL) != 1) {
        ERR_print_errors_fp(stderr);
        return 1;
    }
    SSL_CTX_set_verify(ctx, SSL_VERIFY_PEER, NULL);  /* vérifier le serveur */
    SSL *c = SSL_new(ctx);
    SSL_set_fd(c, fd);
    if (SSL_connect(c) != 1) { ERR_print_errors_fp(stderr);
         return 1; 
        }
    printf("Connexion chiffree : %s\n", SSL_get_version(c));
#else
    int c = fd;
#endif

    char cmd[TAILLE_CMD];
    for (;;) {
        printf("mini-ssh> ");
        fflush(stdout);
        if (!fgets(cmd, sizeof cmd, stdin)) break;
        cmd[strcspn(cmd, "\n")] = '\0';
        if (cmd[0] == '\0') continue;

        if (envoyer_msg(c, cmd, (uint32_t)strlen(cmd)) < 0) break;
        if (strcmp(cmd, "exit") == 0) break;

        uint32_t n;
        char *rep = recevoir_msg(c, &n);
        if (!rep || n == 0) { free(rep); printf("Connexion fermee\n"); break; }

        if (rep[0] == '+' && strncmp(cmd, "get ", 4) == 0) {
            const char *nom = strrchr(cmd + 4, '/');
            nom = nom ? nom + 1 : cmd + 4;
            char sortie[TAILLE_CMD + 8];
            snprintf(sortie, sizeof sortie, "recu_%s", nom);
            FILE *f = fopen(sortie, "wb");
            if (f) {
                fwrite(rep + 1, 1, n - 1, f);
                fclose(f);
                printf("Fichier enregistre : %s (%u octets)\n", sortie, n - 1);
            } else perror("fopen");
        } else {
            fwrite(rep + 1, 1, n - 1, stdout);
        }
        free(rep);
    }
#ifdef USE_SSL
    SSL_shutdown(c);
    SSL_free(c);
    SSL_CTX_free(ctx);
#endif
    close(fd);
    return 0;
}
