# Serveur de commandes (type SSH) en C

## Objectif
Le client envoie une commande, le serveur l'exécute et renvoie le résultat.

## Algorithme du serveur
    créer la socket ; bind(127.0.0.1:8080) ; listen
    TANT QUE vrai
        accepter un client (+ poignée de main TLS en version SSL)
        TANT QUE on reçoit une commande différente de "exit"
            SI "cd dossier"      -> changer de dossier
            SINON SI "get f"     -> envoyer le contenu de f
            SINON                -> exécuter avec popen
            envoyer statut + résultat
        fermer la connexion

## Algorithme du client
    créer la socket ; connect (+ TLS et vérification du certificat)
    RÉPÉTER
        lire une commande ; l'envoyer
        SI "exit" -> sortir
        recevoir la réponse
        SI "get" réussi -> enregistrer le fichier, SINON afficher
    fermer

## Protocole
Chaque message : taille sur 4 octets (ordre réseau) puis les données.
La réponse commence par '+' (succès) ou '-' (erreur).

## Compilation et exécution (Ubuntu / WSL)
    sudo apt install build-essential libssl-dev openssl
    make
    ./serveur          (terminal 1)    ./client         (terminal 2)
    ./serveur_ssl      (terminal 1)    ./client_ssl     (terminal 2)
Lancer un seul serveur à la fois (même port), depuis le dossier du projet.

## Tests à capturer
ls, pwd, cd .. puis pwd, get Makefile, commande inexistante, exit.

## Comparaison sans / avec SSL
Observer avec : sudo tcpdump -i lo -A port 8080
Sans SSL les commandes sont lisibles ; avec SSL elles sont chiffrées.

## Limites
Un seul client à la fois, pas d'authentification (écoute locale uniquement),
pas de commandes interactives (nano, top), sortie limitée à 10 Mo.
cd ne gère qu'un chemin simple (pas de ~ ni de guillemets).
