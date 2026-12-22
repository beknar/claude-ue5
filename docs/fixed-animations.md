# Fixed animations

Hero clips with a fault seen in the three.js viewer, fixed in Blender and shown fixed in the viewer.

| Hero | Clip in the viewer | Weapon | Blender | three.js viewer | The game |
|---|---|---|---|---|---|
| Warrior | [B29 Smash](#warrior-b29-smash) | Mace | **Fixed** | **Fixed** | old clip |
| Warrior | [B29 Smash2H](#warrior-b29-smash2h) | Troll's Maul | **Fixed** | **Fixed** | old clip |
| Warrior | [B29 Smash2H Staff](#warrior-b29-smash2h-staff) | Shaman's Totem Staff, Primitive Shaman's Staff | **Fixed** | **Fixed** | the staffs still play the old B29 Smash2H |

"Fixed" is measured on her skinned body (120 samples a second, 24 for a weapon's distance from her body) and judged in still pictures. The clips have not been watched in motion. What is left to do is in [TODO.md](../TODO.md).

The pictures were taken as each fix was finished. Where a later fix changed the same moment, the caption says so.

## Warrior: B29 Smash

Fixed 2026-12-22, [PR #320](https://github.com/beknar/claude-ue5/pull/320). Scripts: `anim_elbow_fix.py` (the clip), `skin_elbow_fix.py` (the arm's skin weights, so this part holds for all her clips).

| Fault | Before | After |
|---|---|---|
| Right elbow turned in toward her body, at most | 17.8 cm | 1.4 cm |
| The same at 0.50 s, in the blow | 8.8 cm inward | 0.6 cm outward |
| Bicep narrowing toward the elbow: the thinnest part's width against the arm at rest, elbow bent 134 degrees | 39 % | 80 % |
| Wrist past its natural range, at most | 8.1 degrees | 0 |
| Wrist's fastest twist in 1/24 s | 51 degrees | 22 degrees |

**The bicep.** The reported view (left) against the fixed viewer at 0.417 s (middle and right):

![B29 Smash: the bicep before, and after from two distances](images/fixed_animations/smash_bicep_your_view.jpg)

Five moments of the wind-up, before (top) and after (bottom). The wrist fix below came later and changed the hand's angle at these moments:

![B29 Smash: the bicep at five moments, before and after](images/fixed_animations/smash_bicep_frames.jpg)

**The wrist.** Before (left) and after (right), at 0.34 s and 0.50 s. The elbow at 0.50 s was fixed after this picture:

![B29 Smash: the wrist at 0.34 and 0.50 s, before and after](images/fixed_animations/smash_wrist_before_after.jpg)

The frames round both moments, after the wrist fix. The bottom row was solved again for the elbow:

![B29 Smash: the wrist frame by frame after the fix](images/fixed_animations/smash_wrist_frames.jpg)

**The elbow in the blow.** Before (left) and after (right), at 0.50 s from above and from the front:

![B29 Smash: the elbow at 0.50 s, before and after](images/fixed_animations/smash_elbow_before_after.jpg)

From 0.458 to 0.625 s, before (top) and after (bottom), from above and then from the front:

![B29 Smash: the elbow through the blow from above, before and after](images/fixed_animations/smash_elbow_frames_above.jpg)

![B29 Smash: the elbow through the blow from the front, before and after](images/fixed_animations/smash_elbow_frames_front.jpg)

## Warrior: B29 Smash2H

Fixed 2026-12-22, [PR #321](https://github.com/beknar/claude-ue5/pull/321). Script: `anim_two_hand_fix.py`.

| Fault | Before | After |
|---|---|---|
| Right elbow turned inward | up to 53 degrees, for 0.45 s | never |
| Left elbow turned inward | up to 145 degrees, for 1.02 s | never |
| Arms merging: the least distance between their centre lines | 0.3 cm | 14.7 cm |
| Wrists past their natural range, at most | 11.9 degrees | 0 |

Two things look different on purpose: her torso leans 40 degrees into the blow, and the maul ends level at hip height instead of pointing at the ground. Her arms cannot hold it lower without the twist coming back.

At 0.23, 0.57, 0.68, 0.79 and 1.33 s, before (top) and after (bottom), from two high front views:

![B29 Smash2H from her front right, before and after](images/fixed_animations/smash2h_front_right.jpg)

![B29 Smash2H from her front left, before and after](images/fixed_animations/smash2h_front_left.jpg)

From her side, 0.57 to 1.33 s:

![B29 Smash2H from her side, before and after](images/fixed_animations/smash2h_side.jpg)

## Warrior: B29 Smash2H Staff

Fixed 2026-12-22, [PR #322](https://github.com/beknar/claude-ue5/pull/322). Script: `anim_two_hand_fix.py --as`. A new clip: the two shaman staffs shared B29 Smash2H, and once that was solved for the maul, their longer butts went through her hips.

| Fault | Sharing the maul's fixed clip | Their own clip |
|---|---|---|
| Shaman's Totem Staff through her body | 0.54 s | never |
| Primitive Shaman's Staff through her body | 0.67 s | 0.04 s, at the very start |
| Shaman's Totem Staff at the end | 3.7 cm inside her | 4.5 cm clear |
| Primitive Shaman's Staff at the end | 3.6 cm inside her | 6.5 cm clear |

The blow comes down to her front right and the butt passes outside her left hip. Her elbows turn inward by 2.9 degrees (0.2 cm) at most, and her wrists stay in their range.

One part is left: both staffs still touch her in about the first 0.1 s (up to 4.7 cm deep). The clip's starting pose has them there, and it was kept so the swing still joins her ready stance.

The Shaman's Totem Staff, sharing the maul's clip (top) and on its own clip (bottom), from her left and from the front:

![Shaman's Totem Staff from her left, before and after](images/fixed_animations/staff_totem_left.jpg)

![Shaman's Totem Staff from the front, before and after](images/fixed_animations/staff_totem_front.jpg)

The Primitive Shaman's Staff on the new clip (after only), from her left and from the front:

![Primitive Shaman's Staff from her left, after](images/fixed_animations/staff_primitive_left.jpg)

![Primitive Shaman's Staff from the front, after](images/fixed_animations/staff_primitive_front.jpg)

## Where the fixes are

- **The viewer:** <http://127.0.0.1:8922/> on this machine, built by `pipeline/blender_numpy/hero_viewer.py` with `--overlay renders/HeroViewer/blender_fix`. The fixed clips and mesh are in that folder, which is not in the repository.
- **The records:** `claude_ue5/SourceArt/hero_viewer/blender_fix/Warrior/` holds each fix's solved poses and measurements.
- **The scripts:** `pipeline/blender_numpy/`; each one's opening text gives its command.
