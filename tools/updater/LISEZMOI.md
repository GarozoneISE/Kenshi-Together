# Mises à jour automatiques – Shared Wastelands (version GaroZone)

## Pour ton pote (une seule fois)
1. Lui envoyer `Installer-SharedWastelands.bat`.
2. Il double-clique dessus. Ça crée le raccourci **Kenshi Coop** sur son bureau, télécharge le mod dans
   `Kenshi\mods\Shared Wastelands` puis lance le jeu.
3. Ensuite il lance **toujours** le jeu avec le raccourci **Kenshi Coop** : le mod se met à jour avant chaque partie.

Si un jour le programme affiche « WARNING: last time the game ran the OLD Steam Workshop copy » :
se désabonner de l'objet Shared Wastelands sur le Workshop Steam.

## Pour toi : publier un correctif
1. Compiler : `set SW_SKIP_SIGPROOF=1` puis `src\coop-plugin\build.bat`, et ensuite `src\coop-store\build.bat`.
2. Publier :
   `powershell -NoProfile -ExecutionPolicy Bypass -File tools\updater\Publish-Update.ps1 -Notes "ce qui change"`
3. Au prochain lancement par le raccourci, vous avez tous les deux la nouvelle version.

Les deux joueurs doivent avoir **la même version** : le serveur refuse deux mods différents.
Lancez le jeu après la publication, pas pendant.
