# Séance : audit des pertes et duplications d'objets, et autres bugs possibles

*Ouverte le 2026-12-08. Démarre quand le chantier « objets perdus sur la prise vers un sac » (items.cpp) est fermé et compilé.*

## Le sujet, dans les mots de l'utilisateur
« Je pensais que c'était réglé ces histoires d'items qui disparaissaient, j'veux que tu fasses sincèrement un tour de toutes les possibilités ... on doit pouvoir préshot ça ... un énorme travail sur ça et d'autres bugs possibles. »

## Ce qu'on cherche
Faire le tour de **tous** les chemins par lesquels un objet passe d'un jeu à l'autre (coffres, sacs portés, comptoirs, sol, dons, prises, ventes, morts, cages, rechargements, crash, déconnexion, actions simultanées) et trouver d'avance (« préshot ») ceux qui peuvent perdre ou dupliquer un objet, avant que les joueurs ne le voient. Puis les autres bugs possibles du même genre.

## Point de départ
- Le registre, famille O (et P pour les personnages) : `conseil/REGISTRE.md`.
- La perte du 2026-12-08 (10 pris, 6 arrivés) : un règlement « oui » sans compter le réel.

## Sièges pressentis
Conservation des objets, Autorité et réseau, Monde persistant, Technique, Preuve, Mémoire (Villes et PNJ pour les comptoirs et les ventes).

## À produire ici
- `positions/` : la position de chaque siège.
- `SEANCE.md` : le compte rendu, la liste des chemins à risque classée, et les gardes à écrire.
