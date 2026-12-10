# asset_survey

Surveys of the assets on the project owner's machine. None of the assets is in the repository, only what the surveys
wrote about them.

| File | What it is | Written by |
|---|---|---|
| `all3d_survey.py` | The survey of every 3D asset in five places. It writes [docs/all3dassets.md](../docs/all3dassets.md). | (itself) |
| `ue_only.json` | The "UE only?" column of `docs/all3dassets.md`: one decision per row, by the row's key. | by hand (see below) |
| `fab_library_ue5_survey.md` | The report of 2026-10-08 on the Fab packs downloaded as Unity packages: what works in UE5, and which clips drive which models. Not brought up to date since. | `pipeline/blender_numpy/fab_report.py` |
| `fab_survey.json`, `fab_animations.csv` | That report's data: the packs, and every clip with its rig (`anim_text.py` reads the CSV). | `fab_report.py` |
| `blender_addons_survey.md` | The survey of 2026-12-07 of `I:\game assets\3d blender assets addons`: the Blender add-ons, character base meshes, hair cards and creature parts, what Claude can use by script, and their licences. | by hand |
| `asset_dirs.json` | The library's folders that hold no Unreal content (2D, sound, music, fonts), for `docs/assets.md`'s "Other asset libraries on disk". | `pipeline/blender_numpy/asset_dirs_survey.py` |

## The 3D survey (`all3d_survey.py`)

```
python asset_survey/all3d_survey.py
```

`pdftotext` on the PATH is optional; it supplies the CGAxis interiors' descriptions. Nothing is extracted or opened in an
editor. The survey reads:

1. **The project** (`E:\code\claude-ue5`):
   - `claude_ue5/Content`'s folders. A whole pack project placed inside `Content`, with its own `.uproject` and `Content`, is matched to its Fab pack by its own `Content`'s folders.
   - The pack projects in the repository's root or in `claude_ue5`.
   - `ai models` and `old models`.
   - The 3D files under `claude_ue5/SourceArt`.
2. **CGAxis** (`I:\game assets\3d cgaxis models`): the zips' file lists and the catalogues beside them.
3. **The Fab library** (`I:\game assets\3d fab library data cache`):
   - The downloads' manifests in `VaultCache`. Their binary manifests are read too.
   - The library's listings in `VaultCache\FabLibrary`.
   - The loose zips.
   - The copy of the project's files.
4. **KitBash3D** (`I:\game assets\3d kitbash3d assets`): the kits' USD files, compared with the Cargo app's copy.
5. **AI-made models** (`I:\game assets\3d unity samples`, added 2026-12-02): the owner's own `.glb` files.
   - The fleet, made with Tripo.
   - The generator tests in `test`: Pixal3D, Hunyuan3D 2.0 and 2.1, TRELLIS and TRELLIS 2.
   - Each file's maker comes from the glTF's `asset.generator` when it names one, else from its file or test folder's name.

A missing library drive or folder, or a zip that cannot be read, is reported in the document; it does not stop the survey.

## The "UE only?" column (`ue_only.json`)

Each row of `docs/all3dassets.md` has a key, such as `Content/<folder>`, `root/<folder>`, `SourceArt/<folder>`,
`fab/VaultCache/<pack folder>`, `fab/FabLibrary/<listing folder>`, `fab/zip/<zip>`, `cgaxis/volume/<n>`, `kitbash/<kit>` or
`ai/<path>`. `ue_only.json` gives that key `[value]` or `[value, note]`. The values:

- **UE only**: content Epic designates "UE-Only Content - Licensed for Use Only with Unreal Engine-based Products". That covers only Epic's own listings on Fab, such as City Sample.
- **Not UE only**: the licence allows other engines.
  - Fab's Standard licence and the old UE Marketplace licence allow other engines for anything not made by Epic. Megascans claimed on Fab are under the Standard licence too.
  - CC BY 4.0, CGAxis's licence and KitBash3D's kits name no single engine.
  - The project's own work and the owner's AI-made models are not under any engine's licence.
- **Unknown**: not settled. This covers the Third Person template's mannequins, map and input (the UE EULA's "Examples"), and the loose zips that have no manifest and no identified listing.

A note names any Epic content a pack bundles: Starter Content, which is under the UE EULA and not royalty-free in a non-Unreal product, or Paragon props. The document's "UE only?" paragraph gives the sources of these rules.

**A new row.** A key that is not in `ue_only.json` is written "Unknown (not checked: new since 2026-12-02)". To decide it:

1. Run the survey. At the end it prints the rows that `ue_only.json` lacks, and any keys of `ue_only.json` that no row asked for (a folder renamed or gone).
2. For each new pack, check whether it is an Epic product. Compare its title and maker with Epic's own Fab listings, and read the seller on its fab.com page when the title leaves any doubt. Fetching Fab's internal listing API (`/i/listings/<id>`) from a script was refused by this machine's permission check on 2026-12-02; use the public pages.
3. Look through its files for Epic content (`*/StarterContent/*`, Paragon) and write a note if any is there. The Epic mannequins and Third Person folders that many demo maps carry are not noted.
4. Add the decisions, one line per row, keeping the file's layout. Then run the survey again: no row should read "not checked".

**2026-12-02:** 259 rows were new since 2026-11-23:
- 84 folders in `claude_ue5/Content`
- 111 Fab downloads
- 16 library listings
- one pack project in `claude_ue5` (Drivable Military Truck)
- two `SourceArt` folders (`list21`'s ships and `rogue12`'s caltrop)
- the 45 AI-made models of the new fifth section

All 259 are "Not UE only". None of the packs is an Epic product: they are third-party kits and environments, and the 31 "VOL." rows are Dekogon Studios' series, whose seller was checked on 2026-11-23. Beach House Modular Kit and Modular Gladiator Arena bundle Epic's Starter Content, and their rows say so. The three Robot Wars listings have no manifest (an expired-token note). The 13 rows that are Unknown are the ones left Unknown on 2026-11-23.
