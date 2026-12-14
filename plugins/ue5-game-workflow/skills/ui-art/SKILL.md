---
name: ui-art
description: Generate claude-ue5's painted interface art, icons, labels, posters or sign pictures with FLUX on the user's LAN InvokeAI server (rdm4_ui_gen.py), cut and measure them (rdm4_ui_cut.py), check every contact sheet by eye, and export them for the game's stages. Use when a list asks for item pictures, menu art, product labels, billboards or decals made by an image generator.
when_to_use: New icons or pictures for items, spells, menus, signs, billboards, product labels; any FLUX batch.
---

# Generated interface art

## The pipeline

1. **Describe the elements** in a json like `SourceArt/<area>/ui_art.json` or `art22/goods22_art.json`. Each element
   has a prompt, a kind (its style), a size, and optionally `style`, `backdrop`, `holes`, `pieces`, `symmetric`,
   `slice`, `export`. A common style and backdrop apply to all.
2. **Generate:** `python pipeline/blender_numpy/rdm4_ui_gen.py <json> <out_dir> [--only a,b] [--seeds N] [--tag T]`
   queues FLUX on the InvokeAI server (`http://192.168.1.35:9090`, the user's LAN machine, allowed for this
   project) and downloads to `<out_dir>/raw/` with `manifest.json`. Seeds come from the element's name, so a run
   repeats. Pictures already downloaded are not asked for again. The out_dir goes in the scratch folder or an ignored
   `SourceArt` folder, never in a committed path.
3. **Cut and measure:** `python pipeline/blender_numpy/rdm4_ui_cut.py <json> <out_dir> --sheet sheet.jpg [--export
   <dir> [--merge]]` (numpy, scipy, Pillow: the amv-maker venv). It removes the near-white ground, crops, and flags
   `backdrop`, `border`, `fills`, `closed`, `lopsided`, `pale`, `uneven`. `--export` writes the game's sizes and
   `layout.json` (borders and insides for nine-slices).
4. **Look at every contact sheet.** No number catches a maker's mark, a signature, words, a plate or a backdrop.
   Refuse a picture in the json (`reject`) and pick another seed (`pick`).
5. **Import** through the area's stage (for example `830`, `946 goods`, `976 products`, `923 icons <dir>`).

## FLUX's rules

- **Positive prompts only.** FLUX ignores "no X". Describe what should be there: "a plain white ground", "a flat
  printed sheet".
- **A container's name paints the container.** "tin", "jar" or "bottle" before "label" painted the whole can on a
  backdrop. Ask for the label alone, then crop to its detail.
- **Real makers' marks appear unasked.** Running shoes came with a sportswear mark, and a label read "Viagma". Check
  every picture for words, logos and brands. A game's picture carries no real maker.
- **No words.** Signs and boards take their words from the game's own font pass (`bs_signs.py`), not from FLUX.
- Textures meant to tile or mask (wear, wetness, moss) were wrong from FLUX. Make masks procedurally
  (`clutter26_masks.py`).

## Licensing

Generated pictures are the project's own. Pictures from the packs or the `I:\game assets` library are never committed.
Only the gallery and docs stills under `docs/images/` are committed.
