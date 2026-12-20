# Versions et tests · Versions and tests

Le plugin **5.0** a un numéro indépendant de la version d’Unreal. Les branches partent du même code C++ portable. Chaque branche peut évoluer séparément. Utiliser uniquement des binaires compilés pour la distribution et la version exactes du moteur.

Plugin version **5.0** is independent of the Unreal version. Branches start from shared C++ sources and can evolve separately. Use binaries built against your exact engine version and distribution.

| Branche / Branch | UE | Win64 | Test en moteur / Runtime check |
|---|---|---|---|
| [ue/5.1](https://github.com/MMazerin/HemicycleGenerator/tree/ue/5.1) | 5.1.1 | Editor OK | — |
| [ue/5.2](https://github.com/MMazerin/HemicycleGenerator/tree/ue/5.2) | 5.2.1 | Editor OK | — |
| [ue/5.3](https://github.com/MMazerin/HemicycleGenerator/tree/ue/5.3) | 5.3.2 | Editor OK | — |
| [ue/5.4](https://github.com/MMazerin/HemicycleGenerator/tree/ue/5.4) | 5.4.4 | Editor OK | — |
| [ue/5.5](https://github.com/MMazerin/HemicycleGenerator/tree/ue/5.5) | 5.5.4 | Editor OK | — |
| [ue/5.6](https://github.com/MMazerin/HemicycleGenerator/tree/ue/5.6) | 5.6.1 | Editor OK | — |
| [ue/5.7](https://github.com/MMazerin/HemicycleGenerator/tree/ue/5.7) | 5.7.4 | BuildPlugin OK | — |
| [ue/5.8](https://github.com/MMazerin/HemicycleGenerator/tree/ue/5.8) | 5.8.4 | BuildPlugin OK | — |
| [ue/5.9](https://github.com/MMazerin/HemicycleGenerator/tree/ue/5.9) | 5.9.0 | BuildPlugin OK | OK · 395 |

## Vérification dans Unreal Editor · Editor check

Activer le plugin et Python Editor Script Plugin. Hors production, exécuter le script avec UnrealEditor-Cmd. Il crée un acteur transitoire puis le détruit sans enregistrer la carte. Vérifier le code de sortie 0 et le marqueur `HEMICYCLE_CHECK_OK` dans le journal.

Enable the plugin and Python Editor Script Plugin. Run the commandlet off air. It creates a transient actor and destroys it without saving the map. Check for exit code 0 and `HEMICYCLE_CHECK_OK` in the log.

```powershell
& "C:/UE/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "C:/Project/Project.uproject" -run=pythonscript "-script=C:/Project/Plugins/HemicycleGenerator/Tests/check_editor.py" -nullrhi -unattended -nop4 -NoSound
```

Le contrôle couvre les six parcours, les indices de 395 sièges, le mesh, le fichier exemple, une importation texte avec guillemets, les changements de groupe, les rejets et la suppression. Il ne valide ni le rendu, ni le débit en direct, ni Pixotope.

The check covers six traversal combinations, 395 indices, mesh assignment, example file import, quoted text input, group boundaries, rejected input and clearing. Rendering, live performance and Pixotope are outside its scope.

## Portée de la vérification · Test scope

Les archives locales Win64 Editor sont destinées aux versions Epic exactes du tableau. Décompresser le dossier HemicycleGenerator dans Plugins, éditeur fermé. Les sources Git restent la référence pour compiler une autre distribution. Les identifiants de compilation des modules sont comparés à ceux des moteurs installés. Les DLL ne sont pas publiées sur GitHub.

The local Win64 Editor archives target the exact Epic builds listed above. Close the editor and extract the HemicycleGenerator directory into Plugins. Build other distributions from the Git sources. Module build IDs are checked against the installed engines. No DLLs are hosted on GitHub.

- **5.1–5.2** · Compilation éditeur avec MSVC 14.36. / Editor build using MSVC 14.36.
- **5.3–5.6** · Compilation éditeur isolée sans les modules Marketplace en double. Les installations contenant deux versions de RuntimeAudioImporter peuvent échouer avant compilation du plugin. / Isolated editor builds exclude duplicate Marketplace modules. Installations with two copies of RuntimeAudioImporter can fail before the plugin compiles.
- **5.7–5.9** · BuildPlugin Win64, cibles Editor, Development et Shipping. / Win64 BuildPlugin for Editor, Development and Shipping.
- **Excel** · Avec les dépendances de Tools/requirements.txt, lancer `python Tests/check_excel.py`. Le test utilise un classeur fictif et vérifie que les entrées refusées ne remplacent pas le fichier précédent. / With Tools/requirements.txt installed, run `python Tests/check_excel.py`. The test uses synthetic workbook data and checks that invalid updates preserve the previous file.
