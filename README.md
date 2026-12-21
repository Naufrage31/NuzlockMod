# Nuzlocke Ultra-Lune (plugin .3gx)

Plugin [CTRPluginFramework](https://github.com/PabloMK7/CTRPluginFramework) open source
(GPL-3.0) pour **Pokémon Ultra-Lune** (TitleID `00040000001B5100`), utilisable avec
Luma3DS et l'émulateur Azahar.

## ⚠ État du projet
**Les adresses mémoire ne sont pas encore renseignées** (voir [OFFSETS.md](OFFSETS.md)).
Tant qu'elles valent `0`, le plugin s'ouvre (Select) mais n'applique aucune règle.
Le menu, la sauvegarde `.bin`, le HUD et le chiffrement PK7 sont en place ;
il manque les valeurs RAM vérifiées. Les contributions sont bienvenues.

## Fonctionnalités
Mort définitive (Boîte 32), limite de niveau (automatique si les drapeaux de progression sont renseignés, sinon palier manuel), 1 capture par zone, clause des doublons,
mode Défini forcé, HUD (cap / zone / morts), sauvegarde dans `/luma/Nuzlocke/UltraLune.bin`.

Limites connues : le Level Cap gèle l'XP en fin de combat (pas de hook ASM) ; la table
des lignées évolutives (`kEvoPairs`) est incomplète.

## Télécharger
Chaque tag `vX.Y.Z` publie un `UltraLuneNuzlocke.3gx` dans l'onglet **Releases**
(construit par GitHub Actions). Chaque push produit aussi un artefact téléchargeable.

## Installer
- **3DS (Luma3DS)** : activer *Enable game patching*, puis copier le fichier dans
  `sdmc:/luma/plugins/00040000001B5100/UltraLuneNuzlocke.3gx`.
- **Azahar** : activer le chargeur de plugins, même chemin dans le dossier sdmc émulé.

## Compiler
```bash
# devkitPro + 3ds-dev + libctrpf (ou l'image Docker pablomk7/libctrpf:0.8.0)
make
```

## Licence
GPL-3.0 (voir `LICENSE`), compatible avec CTRPluginFramework.
