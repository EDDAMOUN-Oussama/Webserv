# Intégration de Webserv

Branche de travail exemple-merge. La base est feat/core (5ba2010), qui contient main (1809433) et feat/config-cgi (c8dfb39). Le second parent feat/http (255b1e6) conserve l’historique de Hassan. Les exécutables historiques de son banc d’essai ne participent pas à la compilation.

| Fichier | Modification et raison |
|---|---|
| Makefile | Compile les deux sources HTTP et les véritables unités Server et Client. Le main de test est isolé dans http-check pour éviter deux points d’entrée. |
| include/http/httpRequest.hpp | Renomme la requête locale ParsedRequest et réutilise le HttpHeader partagé. Les champs de la ligne de requête restent accessibles au code de Hassan. |
| include/http/requestparser.hpp, src/http/httpRequest.cpp | Transmet la limite de corps du serveur. Corrige la conversion du port en C++98, le retour des chunks invalides, les dépassements et les contrôles de cible. Un message incomplet conserve son tampon. |
| include/http/httpResponse.hpp, src/http/httpResponse.cpp | Publie handleInput, handleResponse, httpError et serializeHttp. Route le chemin décodé avec Router, applique méthodes, redirection, index et autorisation d’upload. Prépare le contexte CGI avec SCRIPT_NAME et PATH_INFO et vérifie le chemin du script avant CgiTaskBuilder. Les erreurs utilisent les pages configurées. Le sérialiseur traite aussi la sortie de CgiResponseParser. |
| include/core/Client.hpp, src/core/Client.cpp | Expose le tampon d’entrée au parseur pour traiter les lectures partielles puis libérer le message traité. |
| include/core/Server.hpp, src/core/Server.cpp | Remplace la réponse fictive de 5 Mio. Le listener utilise l’adresse configurée. Le pair fournit REMOTE_ADDR et REMOTE_PORT. Un seul poll surveille sockets et pipes CGI. Chaque client a sa tâche, un délai de 5 secondes et un plafond de sortie de 8 Mio. Une tâche annulée reste suivie jusqu’à récupération du fils. Le serveur ignore SIGPIPE et protège les sockets lors de exec. |
| src/http/main.cpp | Transforme la démonstration en assertions reproductibles pour le parseur, le routage, les réponses et les données CGI. |

## Vérifications

À la racine, exécuter `make`, puis `make http-check`. Lancer `./webserv config/default.conf` depuis la racine pour résoudre les chemins relatifs. Un fichier de configuration alternatif peut être fourni en argument.

Contrôle effectué sur TCP loopback avec un répertoire temporaire, une location autorisant GET, POST et DELETE, upload_store, et l’association .py à /usr/bin/python3. GET a retourné le fichier exact avec 200. POST vers un script qui recopie stdin après Content-Type a retourné 200 et les cinq octets « hello ». Un POST de fichier a retourné 201 et DELETE a retourné 204 sans corps.

## Périmètre de la vérification

Compilation avec -Wall -Wextra -Werror -std=c++98. Une réponse par connexion. Le POST de fichier utilise un corps brut ; multipart renvoie 501. Le test de module et le contrôle TCP ne constituent pas une évaluation officielle 42. Le comportement sous charge, toutes les erreurs système et la conformité exhaustive à la version du sujet de votre campus restent à vérifier.
