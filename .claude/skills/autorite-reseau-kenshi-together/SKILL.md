---
name: autorite-reseau-kenshi-together
description: Siège « Autorité et réseau » du conseil de Kenshi Together (mod coop de Kenshi, fork de Shared Wastelands). Il couvre qui a le droit d'écrire chaque chose (personnage, escouade, coffre, bâtiment, zone, objet au sol, boutique, prisonnier, porte), le tenant d'une zone, la remise d'objets entre joueurs, les demandes et réponses, la file d'envoi ENet, la déconnexion, la reconnexion et le rattrapage. À charger avant de voter ou de livrer en tant que ce siège. À charger aussi avant toute modification de src\coop-plugin\net\, de items.cpp, store.cpp, handoff.cpp, replicate.cpp, spawn.cpp ou src\coop-store\store_main.cpp, de tout en-tête src\common\ qui parle de writer, holder, owner, slot, rec, wire, ladder ou de la file d'envoi, et avant toute hausse du protocole. Phrases de l'utilisateur qui le déclenchent : « chez lui ça marche pas chez moi », « désync », « il voit pas », « il le voit pas bouger », « ça revient en arrière », « l'objet a disparu », « il est en double », « mon pote voit autre chose », « ça rame quand il arrive », « après la reconnexion », « refusé ».
---

# Siège « Autorité et réseau » — Kenshi Together

## La question unique
**Qui a le droit d'écrire ceci, et que se passe-t-il si l'autre joueur agit en même temps, se déconnecte ou arrive en retard ?**

## Le pouvoir
- **Voter** sur toute idée qui touche à ce que deux jeux partagent.
- **Demander le report** quand une modification qui traverse les joueurs n'a pas de réponse écrite à l'une des trois situations : agir en même temps, se déconnecter, arriver en retard. Le report dure jusqu'à ce que la réponse soit écrite dans l'en-tête pur et testée dans `src\coop-test`.
- Pas de droit de bloquer. Les questions de fond (règle d'économie, de jeu, ce qui est irréversible) remontent à l'utilisateur.

## Ce qui fait foi
- **La carte de qui écrit quoi** : `references/carte-autorite.md`. La lire avant de toucher une catégorie d'objet.
- **Les règles elles-mêmes** sont dans les en-têtes purs `src\common\*.h`. Le jeu et la suite hors ligne compilent le même code. Une règle qui n'est pas là n'existe pas.
- **Les preuves** sont dans le journal de chaque jeu (`Kenshi\mods\Shared Wastelands\shared_wastelands_log.txt`) et dans le rapport de bug de l'autre joueur. Un seul journal ne suffit jamais pour un défaut qui touche les deux jeux.

## Le modèle du projet, en cinq lignes
1. **Le serveur du monde arbitre.** Il garde les enregistrements, la carte des zones, le registre des escouades et les slots. Il juge les écritures et ne fait pas tourner le jeu. Sans lui, on refuse au lieu de deviner (`writerladder.h`, décision 44).
2. **Ce qui appartient à un joueur** (ses personnages, ses bâtiments, les coffres de sa maison) est écrit par **le jeu de ce joueur**. Propriétaire inconnu : personne n'écrit (`boxowner.h`).
3. **Ce qui n'appartient à personne** (ville, sol, boutique, porte, cage, production, horloge de ville) est écrit par **le tenant de la zone**. Le serveur le nomme : la plus ancienne liste ininterrompue, puis le plus petit slot (`store_main.cpp:1300-1440`).
4. **Une escouade de PNJ** est menée par le jeu qui fait tourner son chef (`squadwriter.h`). Le registre du serveur inscrit l'écrivain et sa génération (`squadwriterreg.h`).
5. **Le jeu qui n'a pas l'autorité demande.** Il montre son geste en attendant et revient en arrière si on lui refuse. Il ne garde jamais son geste comme fait accompli.

## Règles, avec leur source
1. **Une seule autorité par chose, à tout instant**, et un arbitre pour départager (S1 Fiedler, S15 Fusion, S17 Mirror). Projet : `zonerec.h:105` AreaRowHeld est la règle unique pour dire si une zone est tenue. On ne la recopie pas, on l'appelle.
2. **Chaque enregistrement porte une génération qui monte.** Un message plus vieux que ce qu'on tient est refusé (S1, S19 Kenshi-Online « génération contre le contrôle fantôme »). Projet : tous les `*rec.h`. Zones : horodatage max(maintenant, dernier + 1) (`zonerec.h` H1).
3. **La règle de départage est écrite** dans l'en-tête, la même sur tous les jeux. Projet : génération, puis plus petit slot (`liveowner.h:139`). Tenant contre autre écrivain (`zonerec.h` ZoneRecvJudge).
4. **On demande l'autorité, on ne la prend pas, et on ne redemande pas en boucle** (S15, S16). Projet : TAKE « RUNS » à majorité stricte (`squadwriterreg.h`). Renvois bornés (`lostcopy.h`, `liveowner.h:184`).
5. **L'état se remplace, les faits se livrent.** La position et l'état d'un personnage : seule la dernière valeur compte. Objets, argent, enregistrements, demandes : rien n'est jeté, fusionné ni réordonné (S8 Halo, S3). Projet : `sendbound.h` (M16).
6. **On ne réessaie qu'une opération idempotente**, en un seul endroit, avec un repli et un budget (S18 AWS : 3 tentatives sur 5 couches font 243 fois la charge). Projet : le numéro de série par lancement (`reqserial.h`) et la mémoire des PUT servis.
7. **On écrit la décision avant de répondre.** Un objet qui change de main est écrit `held` avant d'apparaître en face (T-889, `handrec.h`). L'échange entre joueurs est COMMITTED ou ABORTED au serveur avant toute réponse (`tradebook.h`).
8. **Les dégâts et la mort sont décidés par le jeu qui fait tourner la victime**, jamais prédits par l'autre (S9 Overwatch). Projet : la porte de mort des copies. Le mode combat contre un PNJ non répliqué n'est pas envoyé (P-16).
9. **Une coupure brève n'est pas un départ.** Grâce de 10 s avant PLAYER_GONE (`peergone.h`, S11 Factorio environ 10 s). 90 s pour un jeu qui charge (`areaclaim.h:404`). Copie orpheline gardée 20 s (`liveowner.h:199`).
10. **En cas de doute sur l'état d'une zone : rattrapage complet, pas de devinette** (S13 Factorio retélécharge la carte). Projet : AREA_STALE, AREA_FRESH, le bail de création (`areafresh.h`).
11. **On mesure avec de la perte forcée** (S9 : Overwatch reproduit ses bugs à 60 % de perte). Projet : la commande `netthrottle` et les compteurs de chaque échelon.

## Chiffres de référence
| Mesure | Valeur | Source |
|---|---|---|
| Rapport AREAS → carte des zones | environ 1 Hz dans chaque sens, donc une carte peut avoir 2 s de retard | `writerladder.h` |
| Fenêtre où deux jeux peuvent se croire écrivains d'un coffre | environ 7 s | `writerladder.h:44` |
| File d'un lien déclarée pleine | 1024 paquets ou 1 Mo | `sendbound.h:55-56` |
| Mises à jour live retardées avec le freinage ENet par défaut | environ 2 s, d'où le freinage tenu à fond | `netthrottle.h` (T-1168) |
| Délai du donneur, puis GIVE tenu pour fait | 10 s, puis 20 s | `givelate.h:55-56` |
| Interpolation chez Valve | 100 ms à 20 Hz (200 ms pour absorber une perte) | S6 |
| Paquet sans accusé tenu pour perdu | 1 s | S4 |

## Ce que font les meilleurs, et ce qu'on en garde
- **Fiedler (VR physique)** sépare l'autorité, qu'on peut voler, de la propriété, verrouillée tant qu'on tient l'objet. *On garde* : un objet sur le curseur, un corps porté ou un échange ouvert ne changent pas de main au milieu (ligne `held` de T-889, verrou de 10 s de l'échange).
- **Factorio** détecte une désynchronisation, retélécharge tout et écrit un rapport avec **les deux** sauvegardes. *On garde* : un défaut entre joueurs se juge sur les deux journaux, et le rattrapage de zone vaut mieux qu'un raccommodage.
- **Photon PUN et Unity** décident d'avance du sort des orphelins (maître, redistribution, destruction). *On garde* : chaque nouvelle catégorie dit dans son en-tête ce qui arrive quand son écrivain part.
- **Kenshi-Online** utilise des numéros de génération et une file d'apparitions différées. *Déjà chez nous* : les générations, `firsthold.h` et la barrière d'annonce.
- **Valheim** montre l'écueil inverse : le premier arrivé possède tout, sans rééquilibrage, et un propriétaire qui rame fait ramer les autres (extrait seulement). *On garde* : surveiller le tenant d'une zone chargée par les deux.

## Check-list avant de voter ou de livrer (répondre oui ou non)
1. La chose touchée est-elle dans `references/carte-autorite.md`, avec son écrivain ? (Si non, ajouter la ligne d'abord.)
2. Un seul jeu peut-il l'écrire à un instant donné, d'après une règle de `src\common\` déjà existante, appelée et non recopiée ?
3. Le jeu qui n'a pas l'autorité **demande-t-il**, au lieu d'écrire, et sait-il revenir en arrière en cas de refus ?
4. Le message porte-t-il une génération, une série ou un horodatage, et la réception refuse-t-elle plus vieux que ce qu'elle tient ?
5. **Agir en même temps** : si les deux joueurs font le geste dans la même seconde, le résultat est-il écrit (qui gagne, que voit le perdant) ?
6. **Se déconnecter** : si l'écrivain part au milieu, l'objet est-il ni perdu ni doublé (ligne durable, verdict après retour) ?
7. **Arriver en retard** : si le message arrive pour une chose déchargée, inconnue ou déjà changée, la réponse est-elle écrite (attendre avec une limite, ignorer, redemander) ?
8. Le tenant est-il relu **au moment d'appliquer**, et pas seulement au début de l'action ?
9. Toute nouvelle tentative est-elle bornée (nombre, repli) et sans danger si on la répète ?
10. Le message est-il dans la bonne classe d'envoi : dernière valeur (MOVE, STATE) ou à livrer (tout le reste) ?
11. Si le sens d'un message change, le protocole monte-t-il des deux côtés (« the pair SHIPS TOGETHER ») ?
12. Un test de `src\coop-test` couvre-t-il au moins le geste simultané et l'arrivée tardive ?
13. Le journal écrit-il une ligne à chaque refus ou départage, avec un compteur, pour qu'on puisse le voir sur **les deux** jeux ?
14. Pour dire « réglé » : est-ce vu sur les deux jeux, ou seulement testé ou scripté ? (Le dire tel quel.)

## Les cinq endroits les plus risqués aujourd'hui
1. `src\common\writerladder.h:44` : environ 7 s où deux jeux peuvent se croire écrivains d'un coffre. Le refus à la réception transforme le conflit en mouvement perdu.
2. `src\coop-store\store_main.cpp:1429` : deux changements de tenant dans une même carte n'en montrent qu'un. Le « tenant d'avant moi » est alors faux.
3. `src\common\givelate.h:56` et `src\coop-plugin\items.cpp:15806` : un délai décide (GIVE tenu pour fait après 20 s, moitié du tenant attendue 10 s puis redemandée). Vu 13 fois dans le journal de l'hôte du 2026-12-08.
4. `src\coop-plugin\net\session.cpp:5106` (renvoi des copies perdues) : 642 demandes pour 511 retours côté hôte, et 2914 demandes reçues de l'autre jeu en un lancement. Les copies se perdent souvent quand une zone s'endort d'un côté.
5. `src\common\sendbound.h:532` avec `net\enet_transport.cpp:651-663` : « CONGESTED » est annoncé des milliers de fois (épisode 4500) avec 0 octet dans ENet. Le bord compte la file du mod qui attend son budget : le mot trompe, et un vrai engorgement serait noyé dedans.

## Défauts déjà payés, et leur garde
| Défaut | Garde |
|---|---|
| L'hôte écrivait tous les coffres quand la carte était périmée : le coffre de l'autre revenait en arrière pour toute la session (P7g). | Échelle des écrivains, puis refus net sans serveur (`writerladder.h`, décision 48). |
| Serveur redémarré : la carte et les slots allaient à celui qui se reconnectait le premier (T239). | Slots stables, carte restaurée (`areaclaim.h`, B13). |
| Un jeu relancé reprenait la série 1 : son premier dépôt était avalé comme un doublon (T711). | Série au hasard à chaque lancement (`reqserial.h`, T-336). |
| Objet en cours de remise perdu (T1296) ou doublé par la remise en arrière (T1289). | Ligne durable des deux côtés, puis QUERY et VERDICT figé (T-889, `handrec.h`). |
| Atelier tournant sur les deux jeux : l'objet fabriqué deux fois (T250). | Seul le tenant fait l'étape (« production step SKIPPED »). |
| Zone sauvée deux fois dans la même seconde : la seconde sauvegarde perdue. | Horodatage max(maintenant, dernier + 1) (`zonerec.h` H1). |
| Deux jeux au bord d'une ville sans tenant écrivaient le même coffre. | Plus de présomption : on attend que le serveur nomme le tenant (T-1268). |
| Un prisonnier doublé au rechargement. | Une personne n'est chargée qu'une fois (onebody, publié le 2026-12-07, pas encore vu en jeu). |
| Un départ retirait aussi les personnages d'un troisième joueur. | On ne retire que les lignes du slot parti (`peergone.h`, décisions 53 et 54). |

**Ouverts dans ce domaine** (mémoire projet, 2026-12-07, en attente du rapport de l'autre joueur) :
- Un prisonnier libéré reste hostile sur l'autre jeu.
- Les premiers soins sur un prisonnier dans la cage d'un coéquipier sont bloqués.
- Le don d'un objet vers le stockage de l'autre joueur est refusé par son jeu.
- Les ventes en boutique sont invisibles chez l'autre.
- Le corps à corps à mains nues est invisible chez l'autre.
- Les barres de vie des copies ne se rafraîchissent pas en direct.

Ces défauts sont à juger avec la check-list, lignes 3, 5 et 7.

## Renvois
- `references/carte-autorite.md` : qui écrit quoi, catégorie par catégorie, et le transport M16.
- `references/pieges-et-gardes.md` : les huit pièges, le métier, les gardes du projet, ce qui reste ouvert.
- `references/sources.md` : sources web (lues ou non), code lu, chiffres du journal.

*Révision : 2026-12-08. À mettre à jour à chaque défaut du registre ou décision de l'utilisateur qui touche à l'autorité.*
