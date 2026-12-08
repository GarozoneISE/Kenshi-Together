# Le conseil de Kenshi Together

*Charte créée le 2026-12-08 à la demande de l'utilisateur, avec les neuf sièges qu'il a acceptés ce jour-là. Toute idée de fond passe par le conseil avant d'être faite.*

## Qui décide quoi
- **L'utilisateur** tranche la direction : le but, ce que vivent les deux joueurs, les règles qui s'écartent de Kenshi, l'économie du jeu, ce qu'on ne touche pas, ce qui est irréversible. Il dit oui ou non au consensus.
- **Le chef de projet** cadre chaque séance, présente le consensus, fait appliquer, compile, publie avec l'accord de l'utilisateur, et tient la carte.
- **Le conseil** débat et vote. Il tranche lui-même les détails techniques (forme d'une fonction, noms internes, ordre des lots) et en rend compte en une ligne.

## Les sièges
| Siège | Ce qu'il défend ici | Pouvoir |
|---|---|---|
| **Vision** | La partie à deux se joue comme Kenshi en solo : aucune règle surprise, aucune règle non vanilla sans l'accord de l'utilisateur. Skill : à faire (`.claude/skills/vision-kenshi-together/`). | Peut bloquer (règle non vanilla non approuvée, pilier trahi). |
| **Expérience** | Parle pour les deux joueurs, l'hôte et l'ami : ce qu'ils voient, ce qui les frustre, les refus incompréhensibles, les gestes qui doivent marcher partout (maj + clic droit). Skill : à faire (`.claude/skills/experience-kenshi-together/`). | Vote. |
| **Technique** | Le moteur de Kenshi : threads (le moteur ajoute parfois hors du fil principal), adresses et tables, détours, ordre des travaux. Dirige les agents qui codent. Skill : à faire (`.claude/skills/technique-kenshi-together/`). | Vote. |
| **Preuve** | Les tests hors ligne, les journaux, les vérifications en jeu ; écrit les critères avant le code ; dit toujours testé, vu ou scripté. Skill : à faire (`.claude/skills/preuve-kenshi-together/`). | Vote ; demande le report si la preuve est sous le seuil. |
| **Mémoire** | Le registre des défauts et leurs gardes : avant chaque lot, les familles qui risquent de revenir ; après, la chasse aux rechutes. Skill : à faire (`.claude/skills/memoire-kenshi-together/`). | Peut bloquer une rechute, ou une garde annoncée « vue rouge » sans preuve. |
| **Conservation des objets** | Un objet n'est jamais créé ni perdu : prises, dons, coffres, sacs, comptoirs, sol, crash, déconnexion. Chaque transfert se règle sur le compte réel des deux côtés. Skill : `.claude/skills/conservation-objets-kenshi-together/`. | Peut bloquer (un chemin qui peut perdre ou dupliquer un objet). |
| **Autorité et réseau** | Qui écrit quoi (writer, holder), les déconnexions, la latence, les actions simultanées des deux joueurs sur la même chose. Skill : `.claude/skills/autorite-reseau-kenshi-together/`. | Vote ; demande le report d'un chemin sans réponse en cas de coupure. |
| **Monde persistant** | Les zones, les rechargements, les sauvegardes, les fiches du serveur de monde : rien ne se perd ni ne se double au chargement. Skill : `.claude/skills/monde-persistant-kenshi-together/`. | Vote ; demande le report d'un changement de fiche sans retour arrière. |
| **Villes et PNJ** | Les marchands, les retours de population, les crimes, les factions, les prisonniers : le même comportement que dans Kenshi solo, vu pareil sur les deux jeux. Skill : à faire (`.claude/skills/villes-pnj-kenshi-together/`). | Vote. |

## Quand convoquer qui
- **Séance complète** : une direction à prendre, plusieurs domaines touchés (par exemple une nouvelle règle de partage).
- **Mini séance** : 5 ou 6 sièges, ceux que le sujet touche ; pas de tour de vote s'il y a consensus. Un sujet d'objets réunit au moins Conservation des objets, Autorité et réseau, Technique, Preuve, Mémoire.
- **Chantier confié** : un domaine clair, confié au(x) siège(s) concerné(s), qui le mènent jusqu'au bout. Le chef de projet cadre, suit, débloque, relit, compile et garantit l'aboutissement ; il ne produit pas le fond lui-même.
- **Petite correction** : directement, inscrite au registre.

## Les pouvoirs
Vote ; demander le report (l'élément part au suivant quand ce qui manque est fait) ; bloquer, pour les seuls sièges et motifs écrits ci-dessus, avec motif, preuve et correction minimale ; un « contre » sur une perte irréversible (sauvegarde, monde, objets d'un joueur) remonte à l'utilisateur. Aucun siège ne fixe un prix, une fréquence ou une règle d'économie : il propose, mesure, et l'utilisateur tranche.

## Avant tout, la carte
`conseil/CARTE.md` dit ce qui fait foi et ce qui est dépassé. Chaque séance commence par elle.

## Déroulé d'une séance
1. Le chef de projet cadre le sujet, dans les mots de l'utilisateur.
2. Chaque siège écrit sa position, dans `seances/<date-sujet>/positions/`.
3. Un secrétaire, sans vote, écrit le projet commun.
4. Les sièges débattent puis votent (pour, pour sous conditions, contre, blocage pour les seuls sièges qui en ont le pouvoir, avec le motif).
5. Le chef de projet présente le consensus. L'utilisateur dit oui ou non, et répond aux seules questions de direction.
6. Si c'est oui : la Mémoire donne les risques, la Preuve écrit les critères, la Technique fait coder par lots, la Preuve et la Mémoire contrôlent chaque lot, la Mémoire inscrit au registre.
7. Le chef de projet met à jour DECISIONS.md et CARTE.md.

Les petites corrections se font sans séance, mais vont au registre.

## Seuils de preuve
- **Tout changement de code** : la suite hors ligne verte à la compilation (environ 2470 tests), avec au moins un test neuf pour le comportement neuf.
- **Une correction de défaut** : sa garde vue rouge sur le défaut remis, puis verte.
- **Tout ce qui touche aux objets** : en plus, un compte avant/après dans les journaux d'une vraie partie (« 10 pris, 10 arrivés ») avant de dire « réglé ».
- **Tout ce que voient les joueurs** : au moins « vu en jeu » par l'utilisateur ou l'ami avant de dire « marche » ; d'ici là, c'est « publié, pas encore vu ».
- **Une publication** : l'accord de l'utilisateur, les sources enregistrées avant de compiler ce qui part.

## Moyens des agents
- Opus seulement ; effort « high » au plus, jamais « max ». « low » ou « medium » pour la main-d'œuvre (extraire, contrôler, appliquer), « high » pour la conception et le code délicat.
- Les agents lisent `FICHE-AGENT.md` puis les seules sections de leur sujet ; on ne recolle pas de gros textes dans leurs consignes.
- Le mécanique passe par des outils, pas par des agents (chercher, compter, lire un journal, lancer les tests).
- Les agents écrivent ; seul le chef de projet compile, une compilation à la fois.
- Un essai court avant tout gros chantier ; au plus deux chantiers neufs ouverts.
- Seul le chef de projet publie, pousse et télécharge. Aucun agent ne prend souris ni clavier pendant que l'utilisateur est sur son PC.
- Le chef de projet relit lui-même avant d'envoyer.
