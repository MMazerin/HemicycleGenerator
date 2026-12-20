# Versions et tests · Versions and tests

Le plugin **5.0** a un numéro indépendant de la version d’Unreal. Les branches partent du même code C++ portable. Chaque branche peut évoluer séparément. Utiliser uniquement des binaires compilés pour la distribution et la version exactes du moteur.

Plugin version **5.0** is independent of the Unreal version. Branches start from shared C++ sources and can evolve separately. Use binaries built against your exact engine version and distribution.

| Branche / Branch | UE | Win64 | Test en moteur / Runtime check |
|---|---|---|---|
| [ue/5.1](https://github.com/MMazerin/HemicycleGenerator/tree/ue/5.1) | 5.1.1 | À vérifier / Pending | — |
| [ue/5.2](https://github.com/MMazerin/HemicycleGenerator/tree/ue/5.2) | 5.2.1 | À vérifier / Pending | — |
| [ue/5.3](https://github.com/MMazerin/HemicycleGenerator/tree/ue/5.3) | 5.3.2 | À vérifier / Pending | — |
| [ue/5.4](https://github.com/MMazerin/HemicycleGenerator/tree/ue/5.4) | 5.4.4 | À vérifier / Pending | — |
| [ue/5.5](https://github.com/MMazerin/HemicycleGenerator/tree/ue/5.5) | 5.5.4 | À vérifier / Pending | — |
| [ue/5.6](https://github.com/MMazerin/HemicycleGenerator/tree/ue/5.6) | 5.6.1 | À vérifier / Pending | — |
| [ue/5.7](https://github.com/MMazerin/HemicycleGenerator/tree/ue/5.7) | 5.7.4 | À vérifier / Pending | — |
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
