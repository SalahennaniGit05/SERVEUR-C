/* Code partagé. Compilé avec -DUSE_SSL = version chiffrée. */
#ifndef COMMUN_H
#define COMMUN_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <signal.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#define PORT 8080
#define TAILLE_CMD 1024
#define TAILLE_MAX (10u * 1024 * 1024)

#ifdef USE_SSL
#include <openssl/ssl.h>
#include <openssl/err.h>
typedef SSL *Canal;
#define LIRE(c, b, n)   SSL_read(c, b, (int)(n))
#define ECRIRE(c, b, n) SSL_write(c, b, (int)(n))
#else
typedef int Canal;
#define LIRE(c, b, n)   recv(c, b, n, 0)
#define ECRIRE(c, b, n) send(c, b, n, 0)
#endif

/* TCP est un flux : on boucle jusqu'à avoir exactement n octets. */
static int lire_tout(Canal c, void *buf, size_t n) {
    char *p = buf;
    while (n > 0) {
        int r = LIRE(c, p, n);
        if (r <= 0) return -1;
        p += r; n -= r;
    }
    return 0;
}

static int ecrire_tout(Canal c, const void *buf, size_t n) {
    const char *p = buf;
    while (n > 0) {
        int r = ECRIRE(c, p, n);
        if (r <= 0) return -1;
        p += r; n -= r;
    }
    return 0;
}

/* Un message = taille (4 octets) puis les données. */
static int envoyer_msg(Canal c, const void *data, uint32_t n) {
    uint32_t t = htonl(n);
    if (ecrire_tout(c, &t, sizeof t) < 0) return -1;
    return ecrire_tout(c, data, n);
}

/* Retourne un tampon alloué (terminé par '\0') ou NULL. */
static char *recevoir_msg(Canal c, uint32_t *n) {
    uint32_t t;
    if (lire_tout(c, &t, sizeof t) < 0) return NULL;
    *n = ntohl(t);
    if (*n > TAILLE_MAX) return NULL;
    char *buf = malloc((size_t)*n + 1);
    if (!buf) return NULL;
    if (lire_tout(c, buf, *n) < 0) { free(buf); return NULL; }
    buf[*n] = '\0';
    return buf;
}
#endif
