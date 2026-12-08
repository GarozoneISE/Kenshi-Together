# Essai à deux de 15 minutes (objets)

*À faire après chaque publication qui touche aux objets. Pour les deux joueurs : l'hôte (celui qui ouvre la partie) et l'ami. Il faut seulement un coffre chez l'ami, un sac à dos porté chez l'hôte, et quelques piles d'objets (viande, matériaux). Prévoir un papier ou une note pour compter.*

**Règle d'or : on compte avant, on compte après, des deux côtés.** Un essai est réussi seulement si les deux joueurs trouvent les mêmes nombres, et si chaque objet est quelque part (ni perdu, ni en double).

---

## 1. Avant de commencer (2 min)
- **Les deux** : lancez la partie ensemble, attendez que tout soit chargé (plus de message « l'autre jeu charge »).
- **L'ami** : ouvre un de ses coffres. **Les deux** prennent une capture d'écran de ce coffre et notent combien il y a de chaque objet.
- **L'hôte** : ouvre le sac à dos porté par un de ses personnages, capture et note son contenu.
- Notez l'heure de début.

## 2. Prendre et rendre, vers le sac (2 min)
- **L'hôte** prend **10 objets d'une même pile** du coffre de l'ami vers son **sac à dos**, par **Maj + clic droit**.
- **Les deux** comptent : combien sont arrivés dans le sac de l'hôte ? Combien restent dans le coffre, vu par l'hôte et vu par l'ami ?
- **L'hôte** rend les 10 au coffre de la même façon. **Les deux** recomptent.

## 3. Prendre vers le personnage, puis à la souris (2 min)
- **L'hôte** refait la même chose, mais vers **l'inventaire du personnage** (pas le sac).
- Puis il **glisse à la souris** une pile entière du coffre vers son personnage, et la remet.
- Puis il glisse **une seule unité** d'une pile, et la remet.
- **Les deux** recomptent après chaque geste.

## 4. Le feu de camp de l'ami (2 min)
- **L'hôte** donne **3 viandes crues** au feu de camp de l'ami.
- **Les deux** attendent la cuisson.
- **L'hôte** reprend les viandes **une par une**. **Les deux** comptent : combien sont parties, combien sont revenues, cuites ou crues.

## 5. Les matériaux dans le stockage de l'ami (2 min)
- **L'hôte** pose des matériaux dans un stockage de l'ami, d'abord **à la main**, puis en laissant un personnage le faire **tout seul** (ordre automatique).
- **Les deux** notent si le jeu refuse, et combien sont entrés.

## 6. Les cas difficiles (2 min)
- **Les deux en même temps** : chacun prend la **même pile** dans le même coffre au même moment. Comptez : un seul doit l'avoir.
- **L'hôte** donne un objet au coffre de l'ami **pendant que l'ami quitte la partie** (retour au menu). Quand l'ami revient, comptez. Si l'objet est en double, notez-le : c'est le choix « un double plutôt qu'une perte », mais il doit être compté au journal.

## 7. Le compte final et l'envoi (3 min)
- **Les deux** recomptent le coffre de l'ami et le sac de l'hôte, et prennent une capture.
- Comparez avec les nombres du début, en tenant compte de ce qui a été pris ou donné.
- **Les deux**, chacun de son côté : touche **Échap**, puis **REPORT A BUG**. Dans la case, écrivez « essai objets », la date, et les nombres qui ne tombent pas juste (par exemple « pris 10, vu 6 »). Puis **SEND**.
- Si l'envoi ne marche pas : envoyez à la main le fichier `shared_wastelands_log.txt` (et `shared_wastelands_log.prev.txt` s'il existe) du dossier `Kenshi\mods\Shared Wastelands`. **Ne relancez pas le jeu avant**, sinon le journal tourne et la preuve se perd.

---

## Ce qu'on regarde ensuite (pour le chef de projet)
- Les deux journaux passent dans `tools/pair_logs.py --hote ... --ami ...` : il liste les échanges où un jeu a détruit sa copie sans que l'autre ait posé l'objet, et les doubles possibles.
- Un nombre qui ne tombe pas juste sans ligne au journal est un trou de preuve : à noter au registre, famille O.
- Quand la ligne de compte par geste du lot D existera, l'essai n'est réussi que si elle dit « perdu=0 » partout.
