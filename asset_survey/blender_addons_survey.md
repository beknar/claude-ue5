# Blender add-ons and character assets: what Claude can use

The survey of 2026-12-07 of `I:\game assets\3d blender assets addons`: Blender add-ons, character base meshes, hair cards,
creature parts and courses, bought as bundles. The question asked: can Claude use them to make more varied human faces,
human bodies and other things for the game?

Nothing was installed and nothing was copied into the repository. The zips' file lists, manifests and licence texts were
read in place. Two base meshes were extracted to the session's scratch folder and opened in Blender 5.1 run headless
(`-b --disable-autoexec`), with a script that listed their meshes, shape keys, rigs and drivers.

## In short

- **The base meshes are the most useful part.** Their faces and bodies vary by shape keys, and a script sets those
  directly: no add-on and no viewport is needed. Random mixes of the keys give hundreds of distinct faces and bodies.
- **Most add-ons are interactive.** Their tools are placed or drawn in the viewport by hand. Two only map sliders to the
  base meshes' shape keys, which a script reaches without them.
- **The `.rar` archives cannot be read yet.** No RAR extractor (7-Zip, unrar) is installed on the machine, and installing
  one needs the owner's go-ahead.
- **Licences.** No clause against AI or automated use was found in the texts that could be read. The `.rar` contents and
  some PDFs were not read. Most packs are royalty-free with no redistribution. Two are for personal, non-commercial use
  only. None of it may be committed (`.gitignore` and `CLAUDE.md`'s Git section).

## The two base meshes measured

| | GoE female base mesh (`male_female_basemesh_ccgoe_bundle_full_update.zip` → `Female_Basemesh_CCGOE_Full.zip` → `Female_Basemesh_CCGOE.blend`) | Customisable Male Basemesh v2.1.2 (`customisable male basemesh v2.1.blend`) |
|---|---|---|
| Body | `F_Basemesh_B_GOE_Body`: 19,068 vertices, 37,827 triangles, 148 shape keys | `MESH - Male Basemesh`: 16,835 vertices, 33,338 triangles, 143 shape keys, 6 materials |
| Face shapes | Round, Long, Indian, Black, Japan face; nose height, width, size; brows up / down; eye shape, spacing, up / down; anime eyes | Chin (forward, back, narrow, square, long, short), jaw (thin, square, up, down, forward), cheeks (full, sunken, cheekbones), and more in groups |
| Body shapes | Bodybuilder size and details, emaciated, pear figure, anime proportions | Large or skinny face, jaw, neck, arms, torso, hips, legs, breasts and butt; muscles |
| Expressions | Afraid, angry, happy, sad, scream, surprise, frown, glare and more (`Anim*`) | — |
| Face tracking shapes | The ARKit-style set (`eyeBlinkLeft`, `eyeLookInLeft`, `jawOpen`, `mouthFunnel`, `mouthSmile`…) on the body, eyes, teeth and tongue: the curves Unreal's facial animation and Live Link Face drive | — |
| Parts | Eyes (64 shape keys), upper and lower teeth, tongue, eyebrows (84), three hairstyles (one with 98 shape keys), decal planes for scars and tattoos | One mesh |
| Rig | `FemaleR_Rig`, 527 bones (Auto-Rig Pro style: `c_root_master.x`, `thigh_ik.l`), 223 drivers | `Male Basemesh Rig`, 919 bones (Rigify: `DEF-spine`, `VIS_*`), 208 drivers; its `metarig` of 174 bones kept |
| Presets | Through the GoE assistant add-on's slider map | `Basemesh_Presets_Separated.json` and `Default_Presets.json`, in the .blend and in the add-on: Bodybuilder, Curvy, Default, Fat, Hourglass, Large, Pixar Mom, Short and Stout and more |
| Textures | 19 images; decals for under-eye, freckles and more under `Texture/Decals` | 21 images; skin tones and overlays (freckles and others) |

The GoE base mesh is anatomically complete under its clothing (some of its shape keys are adult anatomy). A version for
the game needs clothes on it.

## Every item

| Item | What it is | Usable by a script? | Notes |
|---|---|---|---|
| `male_female_basemesh_ccgoe_bundle_full_update.zip` | GoE male and female base meshes, poses, decals, the assistant add-on | Yes | Measured above |
| `goe_character_creator_assistant_v12.zip` | A sidebar of sliders over the GoE base meshes' shape keys (`FACE_SK_MAP`) | Yes, without it | It maps slider names to shape keys, which a script sets directly |
| `Customisable Male Basemesh v2.1.2.zip`, `Customisable Female Basemesh v2.1.2.zip` | A base mesh each and its add-on: body, face, eyes, eyebrows, clothes, presets | Yes | Measured above (male) |
| `Base_Meshes.zip` (17 inner zips) | Human body base meshes at 1k, 10k and 20k polygons, rigged and animated sets (one with 28 animations), stylized bodies with an IK/FK rig and shape keys, rigged and animated cartoon animals | Yes | Plain meshes; `Base_Meshes_DETAILS.xlsx` lists them |
| `BaseMeshesCharacterStarterKitV2_8.zip`, `V2_9.zip` | Base meshes as FBX and OBJ (Superhero Male A and others), with hands, fists and feet apart | Yes | |
| `Source files - Characterz Adultz.zip` | `Male.blend`, `Female.blend`, skin colours, two shirt textures | Yes | Not opened |
| `Realistic-Rigged-Human-GUM.zip` | Rigged gums and teeth, 4K textures, Blender and FBX | Yes | Mouth interior detail |
| `CGC_VonnBots_280.zip`, `_2781.zip` | Robot characters (.blend) with an animation script | Yes | Royalty-free licence PDF inside |
| `HairCards_*.zip` (13: 1A to 1C straight, 2A to 2C wavy, 3A to 3C curly, 4A to 4B coily, 4C dread, 4C frizzy) | Hair-card textures by colour, thickness and density: diffuse, normal, depth, roughness, specular, start mask | Yes | Plain textures, ready for hair-card materials in Unreal |
| `body_type_generator_pro_v3_1_*.zip`, `BTG_Pro_BodyTest_*.blend`, `BTG_Pro_Guide_v3_1.pdf` | Body variants from guide markers, zones and shape keys | Partly | Its guide markers are placed by hand in the viewport (drawn with `gpu`); driving it from a script is untested |
| `faceit-release-v2.3.73.zip` | Facial rigging and ARKit expressions from landmarks, motion capture | Partly | Its landmarks are placed by hand. The GoE base mesh already has the ARKit shapes it would make |
| `Figaro-1.4.1.zip` | "Quick and easy character base meshes", drawn with templates (Blender 4.5+) | Partly | An interactive drawing tool |
| `StrandKit_V1.8_hb.zip` | Hair from geometry nodes | Partly | Its hair would need converting for Unreal (grooms or cards) |
| `blaze_puppeteer-1.3.0-*.zip` | AI motion in-betweening on any humanoid rig (NVIDIA's Kimodo model), for Blender 4.2 to 5.0 and 5.1 to 5.2 | Partly | Generation runs on this machine from preset motions, anchors and paths. Text prompts need its server (`auth.blazeanimation.com`): a sign-in and credits. The Windows package for Blender 5.1 installs PyTorch 2.10 with CUDA 12.8 into Blender (3.8 GB): installing it needs the owner's go-ahead |
| `Demo_Character.zip` | Blaze Puppeteer's demo scene (`Puppeteer_Demo_V03.blend`) | Yes | |
| `Retopoflow_4.1.9.zip` | Retopology tools | No | Interactive only |
| `The_3DMage_AddonWrangler_1.2.1.zip` | Add-on management | No | Not relevant |
| `M.S Creature *` and `MS-Creature-*` (ears, eyes, noses, teeth, gums: Blender libraries, VDM brushes, FBX, OBJ, ZBrush) | Creature parts | Not yet | Mostly `.rar`, which no installed tool reads. The zips (`- Assets Library.zip`, `Gums Vol.1/2`) are readable but were not opened |
| `GlobalSkinBundle.part1.rar`, `part2.rar`, `GlobalSkin_QuickStart_Guide.pdf` | Skin textures | Not yet | `.rar` |
| `BASEMESH_course-*`, `CONCEPT_*`, `pothead_*`, `RF4-Course_*`, StrandKit's `.mp4` files | Courses and tutorial videos | No | Claude cannot watch video. `BASEMESH_CourseFiles.zip`, `CONCEPT_LessonFiles.zip`, `pothead_source-files.zip` and `RF4-course_files.zip` hold their lesson files |

## Licences

| Product | Terms (from the texts beside them) |
|---|---|
| Add-ons' Python code (Faceit, Body Type Generator Pro, StrandKit, Figaro, Addon Wrangler, Blaze Puppeteer) | GNU GPL v3 or later |
| Blaze Puppeteer's model (Kimodo-SOMA-RP-v1.1) | NVIDIA Open Model License: usable commercially; NVIDIA claims no ownership of outputs |
| StrandKit's assets | Superhive Standard Royalty Free: personal, educational or commercial use; no resale or redistribution; not in a logo |
| Body Type Generator Pro's included sample meshes | Standard tier: personal, learning and non-commercial work only; the Commercial tier is needed for games. Its code and the user's own meshes are not limited |
| GoE Character Creator (Humble Bundle edition) | The original product's licence applies (`LICENSE.txt`, part A) |
| ThreeDee's resources (`License.pdf`) | Royalty-free in personal and commercial projects, a game included; no redistribution |
| M.S Creature parts (`READ_ME_FIRST.pdf`) | Standard licence: personal projects, not commercial; no resale as-is |
| VonnBots | Royalty-free (`License_Royalty-Free.pdf` in the zip) |

## What using them would take

1. In Blender, make face and body variants from the base meshes by setting their shape keys (random mixes or presets),
   with skin tones, decals and hair cards.
2. Export them, and bind each to the townsfolk's skeleton (the NPC packs' Manny) so they play the existing walk, talk and
   work clips. The base meshes' rigs are Auto-Rig Pro and Rigify, so this is the same work as the Tripo characters'
   retarget (`tripo_build.py`, `hero_rigs.py`).
3. Give them to the squares' crowd, the workers and the vendors in place of the 60 dyed peasant looks (list 21's
   `953 peasants`, list 24's crowd).

The extracted files would go to an ignored folder, never into a committed one, as the Fab packs do. `I:\game assets` stays
read only.
