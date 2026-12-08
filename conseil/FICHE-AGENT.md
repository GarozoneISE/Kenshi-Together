# Fiche agent (à lire à la place de CARTE.md et DECISIONS.md en entier)

*Une page, tenue par le chef de projet. Ne lis la carte, les décisions ou le registre que pour la section de ton sujet (cherche-la), jamais en entier.*

## Le projet
Kenshi Together : un mod coop pour Kenshi (fork de Shared Wastelands). L'utilisateur héberge (place 0), un ami joue en place 1 ; chaque joueur a son propre Kenshi, un serveur de monde garde d'accord personnages (des copies chez l'autre), objets, coffres, bâtiments et zones. Le « writer » (ou « holder ») est le jeu qui a autorité sur une chose. Racine : `C:\code\shared-wastelands` (chemin court obligatoire).

## Où sont les choses
- Code du jeu : `src/coop-plugin/` (objets dans `items.cpp`) ; règles pures testables : `src/common/*.h` ; tests hors ligne : `src/coop-test/` (`test_main.cpp` liste, `suite_part*.cpp` contient).
- Journaux : `C:\Program Files (x86)\Steam\steamapps\common\Kenshi\mods\Shared Wastelands\shared_wastelands_log*.txt`. Rapports de l'ami : zips dans Téléchargements (lecture seule).
- **Tu ne compiles pas.** Seul le chef de projet compile (une seule compilation à la fois, environ 10 min 30, suite comprise). Tu écris le code et ses tests, il compile et te rend la sortie.
- **Tu ne publies pas, tu ne commits pas, tu ne pousses pas.** Publication et `git push` : chef de projet, avec l'accord de l'utilisateur.
- Ton dossier de travail : `conseil/seances/<date-sujet>/`.

## Règles qui valent partout
- Français simple dans ce que tu écris pour l'utilisateur. Dans ce que voit le joueur : ni long tiret, ni point médian comme séparateur, ni libellé de développeur.
- **Jamais** de mention d'un assistant ni de ligne de co-auteur, dans un fichier ou un message de commit. Aucun mot de passe.
- **Un objet n'est jamais créé ni perdu.** Toute opération d'objet entre deux jeux se règle comme une transaction : rien n'est détruit chez l'un tant que l'autre n'a pas confirmé l'ajout réel.
- **Parité avec Kenshi solo par défaut** ; une règle non vanilla demande l'accord de l'utilisateur. Aucun prix, fréquence ou règle d'économie sans mesure avant/après et accord.
- Ne détruis jamais une sauvegarde, un monde du serveur ou un fichier de l'utilisateur.
- Avant de toucher un fichier, regarde dans la carte (section 0) s'il est tenu par un autre : si oui, arrête et dis-le. Lis un fichier avant de l'écrire.
- Nouvelle garde : réserve son numéro dans l'index du registre avant d'écrire le code ; elle doit être vue rouge sur le défaut remis, puis verte.
- Tu ne télécharges rien, tu ne prends jamais souris ni clavier.
- Dis ce qui est **testé**, **scripté**, **vu**, ou pas vérifié. Rapport final de dix lignes.

## Leçons déjà payées
- Un clic jamais enregistré entre deux jeux duplique d'un côté et perd de l'autre (fenêtre de sac, d26c230) : chaque chemin d'objet doit être apparié des deux côtés. REGISTRE, famille O.
- Une fiche d'escouade périmée rechargée à côté d'un corps déjà présent doublait un prisonnier : une personne ne se charge qu'une fois (onebody.h). REGISTRE, famille P.
- 2026-12-08 : une prise de 10 objets n'en a livré que 6 ; des ajouts ont échoué sans bruit pendant que la prise se réglait « oui » et détruisait la copie de garantie. Ne jamais conclure « oui » sans compter ce qui est vraiment arrivé. REGISTRE, famille O.
- Le chemin long casse la compilation (MAX_PATH) : toujours `C:\code\shared-wastelands`.
- Deux compilations à la fois se marchent dessus : une seule, par le chef de projet.
