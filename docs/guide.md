# Guide de Logicraft

[Retour au jeu](../README.md)

## Commandes

| Action | Touche |
| --- | --- |
| Regarder autour de soi | Souris |
| Se déplacer | `W/A/S/D` (Auto accepte aussi `Z` pour avancer) ou `Z/Q/S/D` avec le profil AZERTY |
| Sauter | `Espace` — deux appuis pour voler |
| Sprinter | Deux appuis sur Avancer, ou `Alt` |
| S’accroupir au sol / descendre en vol | `Maj` |
| Casser ou poser plusieurs blocs | Maintenir le clic gauche ou droit |
| Actionner un bouton ou modifier un panneau | Clic droit, `Maj` + clic droit pour poser à côté |
| Sélectionner le bloc visé / copier ses réglages | Clic molette / `Ctrl` + clic molette |
| Changer de case rapide | Molette |
| Sélectionner une case | `1` à `9` |
| Ouvrir l’inventaire / afficher la palette créative | `E` / `Tab` dans l’inventaire |
| Ouvrir les réglages du bloc visé | `Q` par défaut, `F` si `Q` sert à aller à gauche |
| Orienter un composant avant la pose / tourner le bloc visé | `T` / `Maj` + `T` |
| Annuler / rétablir une modification | `Ctrl` + `Z` / `Ctrl` + `Y` |
| Revenir au point de départ | `R` |
| Sélectionner deux coins / copier / afficher l’aperçu | `Ctrl` + `B` deux fois / `Ctrl` + `C` / `Ctrl` + `V` |
| Tourner le groupe / confirmer le collage | `T` / `Entrée` |
| Charger / sauvegarder un circuit réutilisable | `F3` / `F4` |
| Poser ou retirer une sonde sur le bloc visé | `F9` |
| Plein écran | `F11` |
| Menu pause / fermer une fenêtre | `Échap` |

Les réglages proposent des profils clavier et des raccourcis modifiables pour les déplacements, l’inventaire, la configuration des blocs, la rotation et le retour au départ.

La simulation vise une cadence fixe de vingt mises à jour par seconde. Chaque réseau de câbles sangria a une largeur fixe de 1 à 8 bits, avec un brin par bit. Il accepte une seule sortie. Deux largeurs différentes restent isolées au raccord. Un réseau relié à plusieurs sorties est mis à zéro, même si l’une d’elles est éteinte. Chaque réseau en erreur s’affiche en noir sur toute sa longueur, avec un `!` aux raccords fautifs.

Avec un câble en main, utilisez `T` pour choisir sa largeur ou revenir au mode automatique. En automatique, un câble se pose à 1 bit en l’absence de raccord, et hérite de la largeur du câble ou du port visé quand elle est connue. Dans l’inspecteur de bus, saisissez une largeur de 1 à 8 dans le champ encadré, puis validez avec `Entrée` pour redimensionner le réseau. Pour élargir un signal, combinez-le avec des bits à zéro via le Merger. Pour en prendre une partie, utilisez le Splitter.

En jeu, le clic gauche manipule une pile et le clic droit en prend la moitié ou dépose une unité. Le glissement répartit la pile, le double clic rassemble les objets identiques, et `Maj` transfère une pile vers l’autre zone ou toutes les piles identiques avec un double clic. Survole une case et appuie sur `1` à `9` pour l’échanger avec ce raccourci. Dans la palette créative, tape pour filtrer, appuie sur `Entrée` pour changer de catégorie et utilise le clic molette pour marquer un favori.

## Cartes et sauvegardes

Utilisez **Cartes** à l’accueil, `Ctrl` + `O` pour ouvrir le gestionnaire. Le gestionnaire donne aussi accès au tutoriel bouton–fil–LED.

- **Enregistrer** ou `Ctrl` + `S` enregistre la carte active. **Enregistrer sous** dans le gestionnaire ou `Ctrl` + `Maj` + `S` permet de choisir un autre nom.
- **Écraser** demande une confirmation dans le jeu. Charger une carte ou quitter avec des modifications propose **Annuler**, **Sans enregistrer** ou **Enregistrer**.
- **Reprendre** ouvre la sauvegarde la plus récente. Jusqu’à trois versions automatiques figurent dans la liste sous un nom commençant par `recuperation-`.
- Le fichier compagnon `.bulldog.hotbar` contient les raccourcis et favoris de la carte. Gardez-le avec le fichier `.bulldog` lors d’une copie manuelle.

Les cartes sont enregistrées en v13. Le format reprend les dix octets par cellule du v12, y compris l’orientation. Pour un câble, le champ de largeur devient sa largeur fixe. Les anciennes cartes restent lisibles. Le jeu conserve les largeurs enregistrées ou les déduit des sorties quand l’ancien format ne stockait pas cette information. Les cas ambigus restent inspectables en jeu.

---

## Contribuer

Vous souhaitez améliorer Logicraft, ajouter des blocs ou proposer une nouvelle idée ? Les contributions sont les bienvenues. Ouvrez une issue pour partager votre proposition ou une pull request pour soumettre directement une amélioration.

### Compiler depuis les sources — Windows

Prérequis :

- CMake 3.21+
- vcpkg (par exemple `C:\vcpkg`)
- Visual Studio Build Tools 2022 (`cl.exe`)

Configurer et compiler dans PowerShell :

```powershell
cmake -B build -S . -G "Visual Studio 17 2022" -A x64 `
  -DCMAKE_TOOLCHAIN_FILE="C:/vcpkg/scripts/buildsystems/vcpkg.cmake" `
  -DVCPKG_TARGET_TRIPLET=x64-windows

cmake --build build --config Release
```

Lancer le jeu :

```powershell
.\build\Release\logicraft.exe
```

### Créer l’installateur

NSIS est nécessaire pour générer l’installateur avec CPack.

```powershell
cmake -S . -B build
cmake --build build --config Release
cpack -C Release --config build\CPackConfig.cmake -B build
```

L’installateur sera créé dans `build`.

## Structure du projet

- `src/` : code C++
- `images/` : textures et visuels
- `maps/` : cartes sauvegardées (`.bulldog`)
- `config.cfg` : configuration utilisateur
- `CMakeLists.txt` et `vcpkg.json` : compilation et dépendances
- `build/` : fichiers générés par CMake (ignorés par Git)

## Notes techniques

SDL2 et GLEW sont liés dynamiquement par défaut. Leurs DLL sont copiées à côté de l’exécutable afin que le jeu fonctionne sans configuration supplémentaire.

Pour désactiver la copie des DLL, utilisez `-DVCPKG_APPLOCAL_DEPS=OFF` et ajoutez `C:\\vcpkg\\installed\\x64-windows\\bin` au `PATH`, ou choisissez le triplet statique `x64-windows-static`.
