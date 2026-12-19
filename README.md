<h1 align="center">Logicraft</h1>

<p align="center">
  <strong>Construis une machine assez grande pour te promener dedans.</strong><br>
  Un bac à sable 3D où chaque bloc peut faire partie d’un circuit.
</p>

<p align="center">
  <a href="https://github.com/Jzn-wbr/Logicraft/releases/latest"><strong>Télécharger pour Windows 64 bits</strong></a> ·
  <a href="docs/guide.md">Guide et commandes</a> ·
  <a href="https://github.com/Jzn-wbr/Logicraft/issues">Proposer une idée</a>
</p>

![Le compteur à sept segments de Syslog Update affiche le chiffre 2 derrière sa vitre](docs/screenshots/compteur.jpg)

## Que se passe-t-il derrière le 2 ?

Fais le tour de l’afficheur. Derrière la vitre, des câbles montent d’un étage à l’autre pour allumer les bons segments au bon moment. Remonte jusqu’à l’horloge, change sa fréquence et regarde le compteur accélérer.

Dans **Logicraft**, tu peux démonter chaque machine, copier la partie qui t’intéresse et t’en servir dans ta prochaine invention. Un bouton, un câble et une LED suffisent pour commencer.

## À toi de jouer

1. Télécharge [le dernier installateur Windows](https://github.com/Jzn-wbr/Logicraft/releases/latest) et lance le fichier `Logicraft-…-win64.exe`. **Syslog et Syslog Update sont incluses.**
2. À l’accueil, ouvre **Cartes**. Sélectionne **SYSLOGUPDATE**, puis **Charger** pour explorer les circuits des captures. **SYSLOG** te permet de redécouvrir la carte originale.
3. Appuie deux fois sur `Espace` pour survoler les câblages. Une machine t’intrigue ? Pose-toi avec `Maj` et fais un clic droit sur un bouton.

**Tu préfères partir de zéro ?** Ouvre **Cartes → Tutoriel** pour allumer ta première LED. Pour expérimenter sur une carte en gardant l’originale, utilise **Dupliquer** avant de commencer.

## Défi du jour — fais courir la lumière

![Le chenillard de Syslog Update, ses LED jaunes et ses câbles reliés à l’horloge](docs/screenshots/chenillard.jpg)

Repère le panneau **chenillard**. Suis la lumière d’une LED à la suivante, puis essaie de ralentir la séquence assez pour prédire quelle LED va s’allumer. Vise l’horloge et ouvre ses réglages avec `Q` ou `F` selon ton profil clavier.

- **Observe le signal.** Vise un bloc et appuie sur `F9` pour poser une sonde. Appuie à nouveau pour la retirer.
- **Change le câblage.** Avec un câble en main, utilise `T` pour choisir de 1 à 8 bits ou laisser le jeu adapter la largeur au raccord.
- **Trouve la panne.** Si un réseau devient noir, cherche le `!` près du raccord fautif. Vérifie la largeur des câbles et assure-toi qu’une seule sortie alimente le réseau.

## Et ta prochaine machine ?

![La palette créative ouverte au-dessus des circuits de Syslog Update](docs/screenshots/palette.jpg)

Ouvre l’inventaire avec `E`, puis la palette avec `Tab`. Tape le nom d’un bloc pour le retrouver et clique avec la molette pour le garder en favori.

| Ton idée | Les premières pièces à essayer |
| --- | --- |
| Un voyant qui exige deux boutons | Deux boutons, une porte AND et une LED pour tester la combinaison |
| Un tableau de score | Un compteur, un décodeur et des rangées de LED |
| Une calculatrice binaire | Des boutons multibits, un additionneur et un séparateur de bits |

Pour réutiliser un montage, marque deux coins avec `Ctrl + B`, copie avec `Ctrl + C` et prévisualise avec `Ctrl + V`. Tourne le groupe avec `T`, puis valide avec `Entrée`. Un bloc de travers ? `Ctrl + Z` annule ta dernière modification.

**Garde ta création** avec `Ctrl + S`. Pour la partager, ouvre **Cartes** avec `Ctrl + O` et choisis **Exporter**. Tes amis pourront ouvrir le fichier `.bulldog` avec **Importer**.

[Commandes complètes](docs/guide.md#commandes) · [Cartes et sauvegardes](docs/guide.md#cartes-et-sauvegardes) · [Compiler et contribuer](docs/guide.md#contribuer)
