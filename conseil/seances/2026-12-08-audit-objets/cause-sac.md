# La viande perdue dans le sac : la cause et la réparation

*2026-12-08. Partie de la version 0.4.6-gz.20261208-163936 (celle qui a ajouté la surveillance « gz-packtake watch »). Preuves tirées de `shared_wastelands_log.start.txt` (le début de ce lancement, lignes 5363 à 5935) et de `shared_wastelands_incidents.txt` (lignes 123 à 129 et 208).*

**État : réparation écrite, ni compilée ni essayée.** Les tests hors ligne sont écrits mais n'ont jamais tourné. Rien n'a été vu en jeu.

## Ce qui s'est passé, en clair

1. Rin (uid 23558) prend cinq viandes, une par une, dans le coffre à nourriture de l'ami (boîte 882) et les met dans son sac porté. Chaque prise est réglée et inscrite normalement :
   - 195.410 à 195.552 : les prises 606, 607, 608 et 609 sont posées dans le sac, chacune sur sa case, et le sac « holds 4 unit(s) of it in 4 stack(s) » ;
   - 196.693 : la prise 610 est posée en 2,7 et le sac en tient 5, en 5 piles.
2. Rin avait l'ordre « Pille » sur ce même coffre. Ligne 193.277 :

   ```
   goal=Pille(26)->bld 882-gamedata.base@... source=order
   ```

   Juste avant, à 189.039, son but était déjà « Se débarrasse de ressources (242) ».
3. Vers 197.78, **le moteur de Kenshi remet lui-même la viande du sac dans le coffre**. Personne n'a cliqué ni glissé : aucune ligne de clic ou de glisser n'apparaît.
   - Il pose 606 dans une case vide du coffre, puis **fusionne 607, 608 et 609 dessus**. La surveillance l'écrit à 197.789 : « DESTROYED (its destroy said 'addItem') ». L'objet 606 tient alors 4 viandes.
   - 610 est posé à part.
4. Le mod voit ces mouvements comme des dons au coffre de l'ami. Il les apparie par la route « paire de pointeurs dans la même passe », à la fin de la boucle d'envoi du drain. **Cette route n'écrit aucune ligne**, d'où l'absence de trace du clic.
   - Le seul signe, ce sont les lignes HELD : 197.783 (don 611, l'objet 606) et 197.789 (don 612, l'objet 610).
   - La ligne HELD du don 664 a été tue par la limite de lignes de HovSay. On ne voit que sa fermeture, à 220.591.
5. **Le don 611 demande 1 viande** : le compte de la ligne « retiré » du sac. Mais son objet en tient 4.
   - La remise en place met l'objet de 4 sous garantie.
   - Au « oui » de l'ami, la garantie est **détruite entière** (4 viandes). Ligne 197.858 : « DESTROYED (… 'a given item's escrow - the other game has it now') ».
   - L'ami ne construit que 1 viande. Le don 612 (1 pour 1) est juste.
6. Résultat dans le coffre de l'ami : à 199.548, le journal dit « box 0 stack(s) -> 1 ; added['42334-changes_otto.mod' x2] ». **Le coffre reçoit 2 viandes pour 5 parties du sac : 3 sont perdues.**

## Question 2 : pourquoi le coffre a aussi perdu de la viande

Le coffre n'a rien perdu de ce qu'il avait. Il a reçu **moins que ce qui a quitté le sac**. L'ami construit le compte demandé (1 par don), alors que la garantie détruite chez nous tenait les unités fusionnées.

- **Premier incident :** 5 sortis, 2 arrivés, **3 perdus**.
- **Second incident (218.2 à 221.1), même mécanisme :**
  - 2 prises (662, 663) ;
  - le moteur fusionne 663 sur 662 (220.530, « addItem ») ;
  - le don 664 demande 1 ;
  - la garantie de 2 est détruite (220.600) ;
  - le coffre passe à 1 pile (gen 128, à 221.073) ;
  - **1 viande perdue.**

Pourquoi aucune garde existante ne l'a rattrapé :

- la route du « lâcher » (let-go), qui rend chaque objet séparément, saute les sacs ;
- la route « filet » (T-932) refuse tout changement dans un sac ;
- la fusion (montée de compte, op 2) sur l'objet arrivé a été avalée par HdMergedAt, sans être comptée dans le don.

## La réparation (dans `src/coop-plugin/items.cpp`, règles dans `src/common/givecount.h`)

1. **Un don demande les unités que son objet tient vraiment, quand ce sont les nôtres.**
   - Le drain compte, pour chaque don apparié par pointeurs, les unités de nos autres objets fusionnées sur l'objet arrivé (`s_giveOurs`). Les sacs portés sont compris.
   - `ItCrossTransfer` demande alors le compte vivant, seulement s'il vaut exactement « retiré + fusionné à partir de nos objets » (`givecount::UnitsAtSend`). Sinon il garde le compte demandé.
   - Ici, le don 611 demanderait 4, et le coffre recevrait 5. C'est le transport légitime de l'IA qui garde le compte : règle (d).
2. **La garantie n'est détruite entière que si elle tient exactement le compte demandé** (`givecount::EscrowWhole`, dans `ItShowStart` et `ItCrossTransfer`).
   - Sinon, l'objet reste chez nous jusqu'à la réponse, et un « oui » retire exactement les unités demandées (`giveUnits`).
   - Même si les fusions ne sont pas reconnues, rien ne se perd : 1 part, 3 restent à Rin. C'est la règle (b).
3. **Un don sans clic, sans glisser tenu, et qui part d'un de nos personnages, n'est accepté que si le but du moment l'explique** (`givecount::NoGestureGive`, lu par `AiPlanForHandover`). Il est accepté dans quatre cas :
   - le but vise ce coffre ou ce personnage ;
   - c'est un travail (job) ;
   - c'est une tâche propre au personnage ;
   - c'est la tâche « Se débarrasse de ressources » (242).

   Sinon, le don est **refusé** :
   - la remise en place reste et rien n'est demandé ;
   - l'argent éventuel est rendu ;
   - la case du donneur est republiée si elle a changé ;
   - une ligne d'erreur part au journal des incidents.

   C'est la règle (c). Ici, le but « Pille → boîte 882 » vise le coffre : le don aurait été accepté, avec le bon compte.
4. **Une fusion ou un déplacement du moteur à l'intérieur de notre propre inventaire ne devient jamais un don** (règle (a)).
   - C'était déjà vrai par construction : la paire n'est un don que si le retrait est chez nous et l'ajout chez l'autre.
   - Un test le fige désormais.
   - Le levier d'essai « itemgive » n'est pas jugé : il est lui-même le geste.

## Tests (garde G21 au registre, statut E)

Fichier `src/coop-test/suite_part_lotB.cpp` :

- `lotb_givecount_rules` : les règles pures.
- `lotb_pack_dump_merge` : le scénario exact, sur le banc à deux jeux.
  - 5 prises simples vers le sac (coffre 5, sac 0, compte gardé).
  - Puis le vidage avec fusion de 3 : le drain réparé demande 4 + 1, et le coffre reçoit 5.
  - L'ancien drain donne un coffre à 2, avec 3 perdus : le test le montre rouge sur le modèle.
  - Si le compte d'avant la fusion n'est pas lu, le compte est gardé.
  - Si les fusions ne sont pas reliées, 3 restent au donneur.
  - Sans but, le don est refusé entier.
- `lotb_pack_dump_second` : le second incident (2 demandés, l'ancien drain en donnait 1).
- `lotb_pack_merge_own` : une fusion dans notre propre sac n'est jamais un don.
- `lotb_givecount_wiring` : vérifie dans le source que `items.cpp` appelle bien ces règles aux bons endroits.

Les tests qui lisent le source (T-1266 et les autres) cherchent des textes que j'ai laissés intacts. Je l'ai vérifié par recherche, sans compiler.

## Ce qui est prouvé, et ce qui ne l'est pas

**Prouvé par le journal et le code :**

- la route (paire de pointeurs muette) ;
- la fusion de 607 à 609 sur 606 ;
- la garantie de 4 détruite pour 1 demandé ;
- le coffre à 2 ;
- le second incident à 1 perdu.

**Pas prouvé :**

- **Le moment exact où le moteur vide le sac.** On ne sait pas si c'est la fin de l'ordre « Pille », l'ouverture de la fenêtre du coffre ou le rangement automatique de la tâche 242. Le journal montre seulement le but au moment du vidage.
- **Si la fusion du sac porte bien le lien vers l'objet fusionné** (`relObj`) sur la montée de compte. S'il manque, la réparation 1 ne joue pas. La réparation 2 garde alors le compte : 3 viandes restent dans le sac au lieu d'aller au coffre.

**Lignes ajoutées pour le prouver la prochaine fois.** Elles sont limitées : les 40 premières, puis une sur 100.

- `[CONSERVE] give with no click: … removed xN, the object holds xL, merged onto it from our other objects xM, asked xA; stands: <raison> (goal …)` : dit le but lu, le compte vivant et les unités fusionnées reconnues. Si M vaut 0 alors que L > N, le lien manque.
- `[CONSERVE] give: … asked xA (giveCount sentLive #)` : un don avec clic dont le compte a été corrigé.
- `Error … [ITEMS] cause-sac: give … is not lifted whole into the escrow … (giveCount escrowCount #)` : la garantie entière évitée.
- `Error … [ITEMS] cause-sac: give REFUSED … (giveNoGesture refused #)` : un don sans geste refusé, avec le but lu.

Les deux lignes « Error » vont au journal des incidents. Les lignes `[CONSERVE]` y vont aussi.

## Le risque à connaître

La règle (c) n'existe pas dans Kenshi seul. Un rangement du moteur dont le but se lit vide à cet instant (personnage « sans but ») ou vise un autre bâtiment sera **refusé** : l'objet reste au donneur, sans perte, et une ligne d'incident l'écrit. Si ces lignes apparaissent pour des gestes normaux, il faudra élargir la liste des tâches qui expliquent un don.
