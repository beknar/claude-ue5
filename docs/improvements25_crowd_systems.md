# The engine's large-crowd systems (the list of 2026-12-07, PR 2)

The plan (`docs/improvements25_plan.md`, "The engine's large-crowd systems") asks what UE 5.9 ships for large crowds, and what replacing
the squares' crowd's far band with it would take. Neither system is adopted in PR 2. This page records what was found in the engine
folder and why. Nothing here was measured in play: the cost of a prototype square is the part still open (see the end).

## What the crowd does now

The squares' crowd is `ARDCrowd24` (`RD/RDCrowd24.cpp`): one actor a square, its 40 to 80 members skinned components of it, each on a
single-node animation instance. Its bands by distance from the camera, set four times a second:

- **near (under 15 m):** full rate, shadows for the nearest 10;
- **middle (to 30 m):** a slower tick and a middle level of detail;
- **far (to 45 m):** frozen at the lowest level of detail;
- **very far (past 45 m):** the skinned body hidden and drawn as an instance of its look's pre-posed static copy (three poses: idle,
  mid-walk, talk; `963 crowd`), or not drawn when a building stands between it and the camera.

PR 2 puts every member under the animation budget allocator inside those bands (`RD/RDList25b.cpp`). The "far band" the plan names is
the last two: the frozen bodies and the instances.

## What 5.9 ships (`E:\Program Files\Epic Games\UE_5.9\Engine`)

| Piece | Where | State in 5.9 | What it is |
|---|---|---|---|
| MassEntity | `Source/Runtime/MassEntity` (engine module) | runtime | The entity and fragment store and the processors that run over it in parallel. |
| MassGameplay | `Plugins/Runtime/MassGameplay` (v0.4) | experimental | Spawning, LOD (`MassLOD`), representation (`MassRepresentation`: an actor near, an instanced static mesh far, switched by LOD), movement, simulation. Depends on ZoneGraph, StateTree, SmartObjects, PoseSearch. |
| MassAI | `Plugins/AI/MassAI` (v0.4) | experimental | Navigation (ZoneGraph lanes or the nav mesh), behaviour by StateTree. |
| MassCrowd | `Plugins/AI/MassCrowd` (v0.4) | experimental | "Spline based AI crowd system": agents walking ZoneGraph lanes, lane density and crossings. Depends on ZoneGraph, MassGameplay, MassAI, StateTree. |
| AnimToTexture | `Plugins/Experimental/AnimToTexture` (v2.1) | experimental | An editor bake of skeletal clips into textures (`EAnimToTextureMode`: Vertex, or Bone with up to 4 influences a vertex), played by a material function in the mesh's world position offset; a static mesh drawn instanced. Its sample is the UE4 mannequin on an instancer Blueprint. |
| MassCharacters | `Plugins/Experimental/MassCharacters` (v0.1, new) | experimental | Mass characters with an animation handler over AnimToTexture and Chooser, a client config, replication. Depends on GameFeatures and ModularGameplay. |
| UAFMass | `Plugins/Experimental/UAF/UAFMass` (v0.1) | experimental | Mass on the new animation framework (UAF). |
| AnimationSharing | `Plugins/Developer/AnimationSharing` (v1.0) | not experimental | Leader-pose sharing by state for whole actors (see below). |

## Mass with representation switching, for the far band

**What it would replace.** The far band is two rules in `ARDCrowd24::BandPass`: a frozen skinned body and an instance of a pre-posed copy.
Mass's representation does the same switch (actor or skinned mesh near, an instanced static mesh far), keyed by Mass LOD. The far band
alone is about fifteen lines of the crowd's code and costs nothing on the game thread (its instances are rebuilt four times a second).

**What it would take.**

- The members would become Mass entities, and their decisions would have to move into processors. The decisions are the lines across
  the square's free tiles, the stands' queues, the rings round a performer, the carts, the pairs and the children at play: lists 24's
  PR 6 to PR 11, several thousand lines (`RDCrowd24.cpp`, `RDList24f.cpp`, `RDList24g.cpp`, `RDList24h.cpp`, `RDList24k.cpp`).
- Mass's movement and navigation want ZoneGraph lanes, or the nav mesh. The town is generated in play from its seed and has its own tile
  paths. ZoneGraph's lanes are built from ZoneShape components in the editor; lanes for a town made in play would have to be laid as
  components at runtime and registered with the ZoneGraph subsystem.
- MassAI's and MassCrowd's behaviour is StateTree. The user ruled that out for the crowd in list 24 ("should not involve the typical FSM or
  goal trees").
- Every plugin in the chain is experimental (v0.4, MassCharacters v0.1). Each engine preview has changed them, and the project moves to
  each preview.

**What it could gain.** Mass runs its processors over many entities on worker threads. The crowd's own cost is on the game thread: list
24's package measured 1.6 ms of the game thread for 40 more members. But the far band is the part that costs least. Replacing it alone
gains nothing on the game thread. The gain would need the whole crowd moved into Mass, which is the rewrite described above.

**Decision:** not adopted. A replacement of only the far band cannot be faster than the far band we have, and a whole-crowd rewrite does
not fit this list.

## Animation to texture (vertex or bone animation textures), for the far band

**What it would replace.** The very far band's pre-posed copies (three static poses, chosen by state) would become instances that walk
and idle in the vertex shader. Past 45 m the crowd would move its legs instead of gliding in a held pose, and the frozen band (30 to
45 m) could join it.

**What it would take.**

- **A bake.** Each body with its parts, posed per clip, into a mesh and its textures. `963 crowd` already merges each body and its parts
  into one static mesh at its last level of detail (`SM_C24_<crc>_<pose>`). AnimToTexture would bake each clip (walk, idle, talk) of each
  body into position and normal textures (Vertex mode), or bone textures and per-vertex bone weights in the UVs (Bone mode: four
  influences a vertex at most).
- **Its materials.** Every master material the looks draw with (the packs' masters and 953's and 963's dyed copies, `M_P21_*`,
  `M_V23_*`, and 962's faded copies of each) would need AnimToTexture's material function in its world position offset. That means a
  copy of every master, because the townsfolk on the same masters must not take it.
- **Per instance:** the clip and its frame offset as instance custom data.
- **Its cost.** The far band's instances draw no shadow and are hidden behind buildings. An animated instance adds texture reads per
  vertex and world position offset to the base pass, and to the velocity pass. Every look is already its own instanced component per
  pose, so the number of draws would be the same or a little less (one component a look instead of three).

**Decision:** not adopted. The plan keeps a system only "if the prototype is faster than list 24's instanced far band at the same look",
and an animated instance does more work per vertex than a static one with the same triangles. It can only buy motion in the far band,
at a cost. If the far band's stillness is ever judged a fault in the pictures, AnimToTexture in Bone mode is the way to fix it. The
materials are the larger part of that work, not the bake.

## The animation sharing plugin, against leader pose (item 8 of PR 2)

**What it is.** `UAnimationSharingManager` (`Plugins/Developer/AnimationSharing`) registers whole actors (`RegisterActor`). It makes
every skeletal mesh component of each actor follow a shared leader that plays one state (a clip) per skeleton. The leaders are set up in a
`UAnimationSharingSetup` asset, per skeleton and per state, and a state processor class picks each actor's state.

**Why it is not used for the crowd:**

- **It works per actor.** The crowd is one actor whose members are its components. Registered, its 80 members would be one actor in one
  state. To use it, each member would have to become an actor of its own, which brings back the per-actor cost the components avoid.
- **One skeleton a setup.** Every NPC pack has its own copy of the Manny skeleton (Brokenspire's rules), and the crowd's looks span them.
- **A follower has no pose of its own.**
  - A member's walk plays at its own rate against its own speed (`SetPlayRate(M.Speed / M.ClipSpeed)`). Shared, every member on one clip
    walks at one rate, and their feet slide.
  - PR 11's head turn writes the member's own bone transforms after its pose is final (`OnBoneTransformsFinalized`). A follower's bones
    are its leader's, so one turned head would turn the heads of every member on that clip.
  - Phases would match: members on one clip step in time.
- **What is left to save is small.** The crowd's parts already follow their bodies by leader pose (clothes, heads, hair). Past 30 m the
  far band either freezes the body or does not draw it, so animation evaluation is spent only in the near and middle bands, where the
  budget allocator now throttles it.

**Decision:** not implemented, and no switch was added. The code path is not sound for this crowd (one actor, per-member rates, head
turns). Leader pose stays as it is, for each member's parts.

## What a prototype square would measure (open)

If either system is taken up later, the measure the plan asks for is:

- one square, the same looks;
- list 24's far band against the prototype, in the package;
- PR 1's places at 1920 x 1080 and 3840 x 2160;
- the GPU's base pass and velocity pass;
- the game thread's crowd `Pass` and `Step` (PR 1's `perf25|` line).

That is not done here. Both decisions above follow from what each system would do, not from a measured prototype.
