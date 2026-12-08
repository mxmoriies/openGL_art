# Animation 02 — à venir

Deuxième pièce prévue après validation de l'animation 01.

Pistes envisagées (à confirmer) :

- autre fleur / autre sujet, même langage pointilliste ;
- variation de la palette et du rythme (caméra plus mobile, profondeur de champ) ;
- réutilisation de `artkit` : seule la géométrie, les shaders et les paramètres changent.

Pour ajouter l'application :

1. Créer `apps/animation_02/` sur le modèle de `apps/animation_01/`.
2. Ajouter `add_subdirectory(apps/animation_02)` dans le `CMakeLists.txt` racine.
3. Le build produit `build/<preset>/bin/animation_02.exe`, et `scripts/export.ps1 -App animation_02`
   fonctionne sans modification.
