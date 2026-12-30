CFLAGS = -Wall -Wextra -D_DEFAULT_SOURCE

all: serveur client serveur_ssl client_ssl cert.pem

serveur client: %: %.c commun.h
	gcc $(CFLAGS) $< -o $@

serveur_ssl client_ssl: %_ssl: %.c commun.h
	gcc $(CFLAGS) -DUSE_SSL $< -o $@ -lssl -lcrypto

cert.pem:
	openssl req -x509 -newkey rsa:2048 -nodes -keyout key.pem -out cert.pem -days 30 -subj "/CN=localhost"

clean:
	rm -f serveur client serveur_ssl client_ssl cert.pem key.pem recu_*
