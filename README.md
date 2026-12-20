# Hemicycle Generator

**Français** · [English guide](README.en.md) · [Exemple Excel / CSV](Examples/groups.csv) · [Versions](VERSIONS.md)

Plugin C++ pour Unreal Engine 5. Chaque siège est un composant indépendant accessible en Blueprint. Le préréglage propose **395 sièges sur 10 rangées**, répartis en six groupes. Les dimensions, les angles et les effectifs restent modifiables.

## Installation

1. Choisir la branche du moteur, de `ue/5.1` à `ue/5.9`. Vérifier le [tableau des essais](VERSIONS.md). Le tag `original-4.0` conserve les sources historiques.
2. Fermer Unreal. Placer le dossier du plugin sous `Plugins/HemicycleGenerator` dans le projet. Le fichier `HemicycleGenerator.uplugin` doit se trouver directement dans ce dossier.
3. Compiler la cible **Development Editor** avec la chaîne C++ du moteur. Activer **Hemicycle Generator** dans Plugins et redémarrer si demandé. Une distribution modifiée comme Pixotope exige une compilation avec son propre moteur.
4. Créer un Blueprint enfant de **Hemicycle Generator Actor** et le placer dans le niveau. Dans les détails, affecter un **Seat Mesh**. Pour un premier essai, choisir le cube du moteur avec une échelle de groupe de 0,15 sur les trois axes. Sans mesh ni affectation Blueprint, les sièges restent invisibles.

## Choisir le sens de remplissage

Les groupes occupent les indices successifs dans l’ordre du tableau **Groups**. Le paramètre **Distribution** règle le parcours. **Reverse Seats** inverse le sens à l’intérieur de chaque rangée dans les deux modes par rangée.

| Distribution | Parcours |
|---|---|
| Inner To Outer | Première rangée du tableau Rows, puis les suivantes. Par défaut du bas vers le haut. |
| Outer To Inner | Dernière rangée de Rows, puis les précédentes. |
| Angular Legacy | Tri angulaire historique avec Radial Row Bias. Mode initial pour préserver les scènes existantes. Reverse Seats inverse le tri global. |

Pour compter de gauche à droite et de bas en haut, utiliser **Inner To Outer**, laisser **Reverse Seats** décoché et vérifier le côté de départ depuis la caméra. Le parcours va de **Start Angle** vers **End Angle** dans le repère local. Si la caméra est de l’autre côté, inverser **Reverse Seats**. Les indices commencent à zéro. Avec les valeurs initiales, la première rangée occupe 0 à 25, la deuxième 26 à 54 et la dernière 342 à 394. Les coordonnées physiques Row Index et Seat Index In Row restent indépendantes du sens de lecture.

## Actualiser depuis Excel ou LibreOffice

1. Ouvrir [groups.csv](Examples/groups.csv) dans le tableur. Conserver les deux colonnes **Group** et **Seats**. Une ligne représente un groupe. Le premier groupe reçoit les premiers sièges.
2. Enregistrer en **CSV UTF-8** avec virgule ou point-virgule. Utiliser un en-tête simple `Group,Seats` ou `Group;Seats`. Les noms doivent être uniques sans distinction de casse, de 1 à 128 caractères, hors `None`. Utiliser des entiers positifs ou nuls. Le total doit égaler **Get Row Seat Total**.
3. Dans **Hemicycle → Data**, renseigner **Groups File** puis cliquer sur **Reload Groups File**. Vérifier **Import Status**. Un chemin relatif part du répertoire du projet. En utilisation packagée, déployer le CSV comme fichier externe lisible.
4. Après une modification, réexporter puis relancer le chargement. Pour une régie ou une autre source de données, appeler **Apply Groups CSV** depuis Blueprint avec le texte complet et vérifier le booléen retourné. Le plugin ne surveille aucun dossier et ne lit pas directement les classeurs XLSX.

Un import refusé conserve les derniers sièges. Les groupes reconnus par nom conservent leur rotation et leur échelle. Les nouveaux groupes reprennent les réglages par défaut. Vérifier manuellement le total si les groupes sont modifiés directement dans l’inspecteur, car cette voie ne passe pas par la validation CSV.

### Convertir directement un classeur XLSX en fichier de régie

L’utilitaire facultatif fonctionne localement avec Python 3.10+ et ne démarre pas Excel. Placer les noms en colonne A et les effectifs entiers en colonne B, avec **Group** en A1 et **Seats** en B1. Utiliser une feuille dédiée. Enregistrer et recalculer le classeur dans Excel avant la conversion, car seules les dernières valeurs enregistrées des formules sont lues. Depuis la racine du dépôt sous Windows, exécuter les trois premières lignes une fois, puis la dernière à chaque actualisation.

```powershell
python -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r Tools/requirements.txt
.\.venv\Scripts\python.exe Tests/check_excel.py
.\.venv\Scripts\python.exe Tools/excel_to_csv.py "C:/Data/results.xlsx" "C:/Data/live.csv" --sheet "Results" --total 395
```

Sans **--sheet**, la première feuille est utilisée. Adapter **--total** à la capacité réelle. Choisir un fichier CSV de sortie dédié, remplacé après validation. Pointer **Groups File** vers ce fichier puis appeler **Reload Groups File**. Garder les données réelles hors du dépôt.

## Pilotage Blueprint

- **Generate Hemicycle** recrée les composants. Si la génération automatique est désactivée, appeler cette fonction après avoir modifié les paramètres. Un import valide la déclenche déjà.
- **On Seat Generated** reçoit le composant, les indices et le groupe après affectation du mesh commun. Utiliser cet événement pour choisir un autre mesh ou appliquer un matériau par groupe.
- **Generated Seat Meshes** fournit les composants, **Generated Seats** leurs métadonnées. Renouveler les références après chaque génération.
- **Clear Hemicycle** supprime les composants générés. **Reset Rows To Aligned 395** remet les dix rangées alignées et régénère les sièges. Les groupes restent inchangés.

Pour un essai hors antenne, voir [le test automatisé](Tests/check_editor.py) et [ses conditions](VERSIONS.md).
