"""The Martial Artist's chi attacks corrected (the user's of 2026-12-22): her Chain Punch's arms merged (0.57 and 0.69 s), her Straight
Punch's fingers hung open at the ends instead of a closed fist, and her Roundhouse, Side and Spinning Kicks are to move as three
videos do. In Blender and the three.js viewer only: the game keeps its clips.

The kicks are authored anew from the videos, frame by frame (KICKS below): each limb's way was read off the picture (the first two
are filmed square to the kick, so a limb's way in the picture is its way forward and up, and what it lacks of its length is depth).
The three are kicked with the left leg; hers are their mirror, with her right leg, as her clips always were:
  Roundhouse   roundhouse-kick.mp4: the back leg lifted behind the standing leg with the shin folded, the knee brought through and up,
               the hips turned over, the shin whipped out to a straight leg at chest height, folded back with the knee still up
  Side Kick    side-kick.mp4: a step up beside the standing foot, the knee raised, a kick at hip height, the knee drawn back, a second
               at head height with the body leaning away, the knee drawn back, the foot set down
  Spinning     a spinning hook kick (a YouTube short's last kick, 9.44 to 10.65 s): she turns away on her front foot, the leg goes up
               as her back comes round, sweeps through the target with the heel and hooks back, her body laid over away from it
A pose: her pelvis and her chest each turned and tilted (the spine shares what is between), the standing leg reaching its foot on the
floor (her pelvis as high as that leg's length allows), the kicking leg by its thigh's and shin's ways, the arms reaching for places
given in her chest's frame. The first and the last pose are the clip's own.

The punches keep the clip's body and legs. The Chain Punch's fists each keep to their own side of her middle, so they pass each
other without crossing. The fist: each finger's three joints closed toward the palm until its last bone's skin rests on it, the thumb
laid across the fingers' middle bones (--fist: kept in this file, solved when it is not there; so are the grips round a hilt).

Any other clip of hers (the user's of 2026-12-22: the 11 with the same open hand) keeps every bone but her fingers: the new fist where a
hand was in the old one, eased to the clip's own hand where it opens (the Piercing Palm, the Meteor Fist). Her three dagger stabs are
anim_stab_fix.py's.

  blender -b -P anim_chi_fix.py -- <export dir> <Hero> <clip file name>[,<clip>...] <out dir> [--record <json, or a folder for several clips>] [--fist <json>]
(numpy only besides anim30_measure, anim_elbow_fix and anim_slash_fix: Blender's Python runs it. The game is not touched.)"""
import argparse, json, math, os, sys
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import anim30_measure as M
from anim_elbow_fix import Arm, unit, rot3, m2q, turn_of
from anim_slash_fix import basis, write

RATE = 60                                  # (written keys a second)
X, Y, Z = np.eye(3)                        # (her left, up, her front)
FIST_GAP = 0.3                             # (cm: a finger's or the thumb's skin rests this near what it lies on)

# ---------------------------------------------------------------- the kicks
# Each track is keyed by itself: (seconds, value...). Ways are (front, up, her left) in the ground's frame.
#   pel  pelvis: turn (degrees toward her left), tilt toward her left, tilt to the front      che  the chest, the same
#   head the head's                                                    at   the pelvis' place on the ground (her left, front; m)
#   fr   the standing leg's reach (of its length)      sup  which leg carries her (0 left, 1 right)
#   fl / fr_  the left / right foot on the ground: the ball's place (her left, front; m), its lift, its turn, its heel's lift (degrees)
#   air  how far the right leg is a kicking leg (0 to 1); th, sh its thigh's and shin's ways; kn her kneecap's while it is straight;
#   pf   the kicking foot's point (degrees)
#   ar / al  the right / left wrist from its shoulder (of the arm's length), in the frame named by the clip's `arms`
KICKS = {
    "AS_MartialArtist_Chi_RoundhouseKick": {
        "length": 1.60, "arms": "ground", "hit": 0.73,
        "pel": [(0, 0, 0, 0), (.18, 15, 0, 0), (.26, 20, 0, -2), (.33, 28, 0, -3), (.40, 42, 0, -6), (.47, 60, 0, -12), (.53, 72, 0, -20), (.59, 82, 0, -29),
                (.67, 90, 0, -40), (.73, 93, 0, -44), (.80, 93, 0, -45), (.88, 91, 0, -42), (.95, 88, 0, -38), (1.02, 84, 0, -34), (1.10, 76, 0, -28), (1.22, 58, 0, -16), (1.42, 12, 0, -2), (1.60, 0, 0, 0)],
        "che": [(0, -24, 0, 4), (.18, 40, 0, -2), (.26, 55, 0, -4), (.40, 72, 0, -8), (.47, 78, 0, -11), (.59, 84, 0, -17), (.73, 88, 0, -24), (.88, 88, 0, -23),
                (1.02, 84, 0, -19), (1.22, 66, 0, -10), (1.42, 0, 0, 2), (1.60, -24, 0, 4)],
        "head": [(0, -4, 0, 2), (.26, 14, 0, 0), (.59, 22, 0, -4), (.88, 24, 0, -6), (1.22, 14, 0, -2), (1.60, -4, 0, 2)],
        "at": [(0, 0, 0), (.18, .03, .03), (.33, .09, .10), (.47, .10, .11), (.73, .09, .06), (.95, .09, .06), (1.22, .08, .09), (1.42, .03, .03), (1.60, 0, 0)],
        "fr": [(0, .945), (.33, .94), (.47, .965), (.73, .985), (.95, .98), (1.22, .95), (1.60, .945)], "sup": [(0, 0), (1.6, 0)],
        "fl": [(0, None), (.18, 0, 0, 0, 0, 4), (.40, 0, 0, 0, 28, 12), (.53, 0, 0, 0, 62, 14), (.67, 0, 0, 0, 92, 10), (.80, 0, 0, 0, 100, 4), (1.02, 0, 0, 0, 92, 6), (1.22, 0, 0, 0, 60, 12), (1.45, 0, 0, 0, 0, 3), (1.60, None)],
        "fr_": [(0, None), (.18, 0, 0, 0, -20, 22), (.28, .02, .06, .02, 0, 48), (1.30, 0, .06, .05, -10, 45), (1.44, 0, 0, 0, -34, 14), (1.60, None)],
        "air": [(0, 0), (.20, 0), (.30, 1), (1.24, 1), (1.42, 0), (1.60, 0)],
        "th": [(.18, .02, -.98, -.18), (.26, .10, -.97, -.18), (.33, .30, -.93, -.22), (.40, .52, -.80, -.28), (.47, .80, -.56, -.05), (.53, .97, -.18, .15), (.59, .93, .10, .32), (.63, .88, .28, .36), (.67, .87, .34, .34), (.73, .90, .40, .16),
               (.80, .90, .41, .14), (.88, .92, .36, .12), (.95, .93, .32, .16), (1.02, .92, .28, .26), (1.10, .88, .18, .42), (1.22, .70, -.10, .68), (1.32, .45, -.80, .20), (1.42, .0, -.99, -.10)],
        "sh": [(.18, -.62, -.74, -.12), (.26, -.74, -.62, -.18), (.33, -.80, -.42, -.36), (.40, -.84, -.26, -.46), (.47, -.76, -.30, -.56), (.53, -.60, -.48, -.62), (.59, -.10, -.54, -.82), (.63, .30, -.54, -.76), (.67, .72, -.26, -.60), (.73, .94, .30, -.06),
               (.80, .95, .30, .0), (.88, .98, .17, .02), (.95, .98, -.13, .08), (1.02, .82, -.54, .12), (1.10, .37, -.91, .12), (1.22, -.10, -.98, .10), (1.32, -.45, -.88, .0), (1.42, -.40, -.90, -.10)],
        "kn": [(.18, .8, -.1, .1), (.67, -.2, .6, .8), (.73, -.25, .82, .45), (.95, -.25, .85, .4), (1.2, .6, .6, .3), (1.42, .9, .1, .1)],
        "pf": [(0, 0), (.26, 30), (.47, 28), (.59, 34), (.67, 40), (.73, 44), (.88, 44), (1.02, 36), (1.22, 30), (1.42, 10)],
        "ar": [(0, None), (.18, .30, .18, .15), (.26, .28, .28, .26), (.40, .60, .12, .35), (.47, .74, -.06, .30), (.53, .83, -.28, .16), (.59, .76, -.46, -.05), (.65, .62, -.58, -.34), (.73, .50, -.60, -.46), (.88, .56, -.55, -.46),
               (.95, .68, -.42, -.34), (1.02, .84, -.24, -.10), (1.10, .80, -.12, .10), (1.22, .58, -.04, .32), (1.60, None)],
        "al": [(0, None), (.18, .25, -.45, .25), (.26, .0, -.62, .30), (.40, -.10, -.56, .36), (.47, .0, -.44, .46), (.53, .12, -.26, .50), (.59, .26, -.06, .50), (.73, .32, .04, .46), (1.02, .32, .04, .46), (1.22, .34, .02, .42), (1.60, None)]},
    "AS_MartialArtist_Chi_SideKick": {
        "length": 2.40, "arms": "ground", "hit": 0.98,
        "pel": [(0, 0, 0, 0), (.14, 40, 0, 0), (.28, 78, 0, 0), (.50, 82, 0, 0), (.64, 82, 0, -3), (.74, 82, 0, -8), (.83, 86, 0, -22), (.88, 90, 0, -33), (.92, 92, 0, -40), (.98, 95, 0, -45), (1.04, 95, 0, -44), (1.11, 92, 0, -38), (1.19, 88, 0, -30),
                (1.27, 92, 0, -44), (1.32, 96, 0, -52), (1.38, 98, 0, -58), (1.46, 98, 0, -57), (1.52, 96, 0, -52), (1.60, 92, 0, -40), (1.68, 86, 0, -27), (1.76, 82, 0, -16), (1.90, 70, 0, -4), (2.14, 22, 0, 0), (2.40, 0, 0, 0)],
        "che": [(0, -24, 0, 4), (.14, 25, 0, 2), (.28, 68, 0, 0), (.50, 74, 0, -1), (.64, 76, 0, -4), (.83, 80, 0, -14), (.98, 86, 0, -24), (1.04, 86, 0, -25), (1.19, 82, 0, -20), (1.32, 90, 0, -36), (1.38, 94, 0, -45), (1.46, 94, 0, -45),
                (1.60, 86, 0, -30), (1.76, 76, 0, -13), (1.90, 60, 0, -3), (2.14, 5, 0, 2), (2.40, -24, 0, 4)],
        "head": [(0, -4, 0, 2), (.28, 10, 0, 0), (.98, 18, 0, -5), (1.38, 22, 0, -16), (1.76, 12, 0, -4), (2.40, -4, 0, 2)],
        "at": [(0, 0, 0), (.14, .0, -.01), (.28, .02, .12), (.42, .01, .24), (.54, .01, .28), (.74, .01, .20), (.98, .01, .15), (1.19, .01, .17), (1.38, .01, .13), (1.60, .01, .15), (1.76, .02, .20), (1.92, .03, .21), (2.08, .02, .14), (2.20, .01, .05), (2.40, 0, 0)],
        "fr": [(0, .945), (.14, .90), (.28, .80), (.40, .88), (.54, .96), (.74, .97), (.98, .985), (1.19, .975), (1.38, .988), (1.60, .975), (1.76, .96), (1.90, .92), (2.14, .93), (2.40, .945)],
        "sup": [(0, 0), (.05, .8), (.09, .8), (.15, 0), (.21, 0), (.30, .5), (.34, 1), (.46, 1), (.56, 0), (1.90, 0), (1.97, 1), (2.03, 1), (2.11, 0), (2.4, 0)],
        "fl": [(0, None), (.07, -.02, -.10, .04, 22, 14), (.14, -.05, -.20, 0, 45, 8), (.28, -.09, -.22, 0, 92, 0), (.36, -.09, -.14, .035, 92, 25), (.44, -.09, .0, .035, 88, 14), (.52, -.09, .07, 0, 88, 0), (.74, -.09, .07, 0, 96, 5), (.98, -.09, .07, 0, 116, 5), (1.19, -.09, .07, 0, 108, 5),
               (1.38, -.09, .07, 0, 122, 6), (1.60, -.09, .07, 0, 110, 5), (1.80, -.09, .07, 0, 92, 4), (1.93, -.09, .07, 0, 78, 12), (2.01, -.05, .04, .04, 42, 14), (2.09, 0, 0, 0, 8, 4), (2.22, 0, 0, 0, 0, 0), (2.40, None)],
        "fr_": [(0, None), (.12, 0, 0, 0, -30, 22), (.20, .10, .40, .06, 15, 10), (.29, .13, .72, 0, 52, 0), (.52, .13, .72, 0, 55, 0), (.60, .13, .70, .01, 58, 22), (.68, .13, .66, .05, 60, 38), (1.82, .13, .66, .05, 52, 28), (1.91, .13, .62, 0, 42, 10), (2.08, .13, .62, 0, 26, 24),
                (2.17, .06, .28, .06, -6, 24), (2.26, 0, 0, 0, -32, 8), (2.40, None)],
        "air": [(0, 0), (.62, 0), (.74, 1), (1.76, 1), (1.88, 0), (2.4, 0)],
        "th": [(.64, .28, -.90, .34), (.70, .38, -.58, .72), (.74, .42, -.12, .90), (.79, .50, .22, .84), (.84, .56, .50, .66), (.88, .66, .58, .48), (.92, .80, .48, .32), (.98, .95, .24, .14), (1.04, .95, .22, .16), (1.11, .82, .38, .40), (1.19, .58, .42, .68),
               (1.27, .40, .70, .58), (1.32, .70, .62, .32), (1.38, .83, .54, .12), (1.46, .85, .50, .12), (1.52, .88, .42, .20), (1.60, .60, .50, .60), (1.68, .52, .24, .80), (1.76, .50, -.20, .82), (1.86, .42, -.76, .40)],
        "sh": [(.64, .06, -.99, -.10), (.70, -.06, -.94, -.30), (.74, -.07, -.90, -.42), (.79, .0, -.93, -.34), (.84, .32, -.90, -.30), (.88, .64, -.72, -.24), (.92, .86, -.28, -.18), (.98, .98, .17, .02), (1.04, .99, .12, .02), (1.11, .82, -.56, -.14), (1.19, .16, -.90, -.40),
               (1.27, .62, -.68, -.38), (1.32, .92, .12, -.18), (1.38, .85, .52, .0), (1.46, .87, .48, .0), (1.52, .95, .30, -.04), (1.60, .42, -.78, -.44), (1.68, .14, -.92, -.34), (1.76, .08, -.96, -.20), (1.86, .20, -.97, -.02)],
        "kn": [(.64, .5, .0, .8), (.92, -.1, .7, .7), (.98, -.18, .75, .62), (1.38, -.42, .66, .62), (1.7, .3, .4, .8), (1.86, .5, .2, .8)],
        "pf": [(.64, 22), (.74, 30), (.84, 22), (.92, 4), (.98, -6), (1.04, -6), (1.19, 18), (1.27, 14), (1.32, 0), (1.38, -8), (1.46, -6), (1.60, 16), (1.76, 28), (1.86, 20)],
        "ar": [(0, None), (.28, .66, .02, .22), (.50, .66, .02, .22), (.64, .55, .06, .28), (.74, .38, .10, .40), (.84, .38, .02, .42), (.98, .46, -.05, .42), (1.04, .47, -.03, .41), (1.19, .42, .03, .40), (1.27, .40, .02, .42), (1.38, .84, .16, .26), (1.46, .82, .15, .26),
               (1.60, .44, .06, .40), (1.76, .48, .08, .32), (2.0, .52, .06, .24), (2.40, None)],
        "al": [(0, None), (.28, .42, -.12, .46), (.64, .42, -.10, .46), (.98, .40, -.02, .46), (1.38, .30, -.02, .48), (1.76, .22, -.04, .50), (2.0, .22, .0, .50), (2.40, None)]},
    "AS_MartialArtist_Chi_SpinningKick": {
        "length": 1.32, "arms": "chest", "hit": 0.56,
        "pel": [(0, 0, 0, 0), (.08, -8, 0, 0), (.14, -28, 0, 2), (.21, -82, 2, 4), (.28, -145, 8, 2), (.34, -190, 16, 0), (.41, -236, 34, 0), (.48, -258, 44, 0), (.52, -268, 49, 0), (.56, -278, 53, 0), (.60, -286, 56, 0), (.68, -299, 58, 0), (.76, -309, 53, 0),
                (.86, -322, 40, 0), (.96, -340, 22, 0), (1.06, -356, 8, 0), (1.18, -360, 0, 0), (1.32, -360, 0, 0)],
        "che": [(0, -24, 0, 4), (.08, -30, 0, 4), (.14, -62, 0, 5), (.21, -112, 4, 6), (.28, -170, 14, 4), (.34, -212, 24, 2), (.41, -250, 46, 0), (.48, -268, 56, 0), (.56, -282, 66, 0), (.64, -296, 73, 0), (.70, -304, 73, 0), (.78, -314, 64, 0), (.86, -326, 50, 0),
                (.96, -346, 28, 0), (1.06, -368, 9, 0), (1.18, -382, 0, 3), (1.32, -384, 0, 4)],
        "head": [(0, -4, 0, 2), (.14, -50, 0, 3), (.21, -135, 2, 4), (.28, -205, 8, 2), (.34, -250, 14, 0), (.41, -298, 22, -2), (.48, -322, 30, -6), (.56, -338, 34, -10), (.68, -346, 38, -12), (.86, -352, 26, -6), (1.06, -362, 5, 0), (1.32, -364, 0, 2)],
        "at": [(0, 0, 0), (.14, .06, .06), (.28, .12, .13), (.41, .13, .14), (.56, .09, .14), (.68, .07, .14), (.86, .08, .14), (1.06, .06, .08), (1.32, 0, 0)],
        "fr": [(0, .945), (.14, .92), (.28, .94), (.41, .975), (.56, .988), (.76, .985), (.96, .96), (1.10, .945), (1.32, .945)], "sup": [(0, 0), (1.32, 0)],
        "fl": [(0, None), (.12, 0, 0, 0, -14, 6), (.21, 0, 0, 0, -78, 22), (.28, 0, 0, 0, -140, 24), (.34, 0, 0, 0, -188, 20), (.41, 0, 0, 0, -232, 14), (.48, 0, 0, 0, -258, 8), (.56, 0, 0, 0, -272, 4), (.76, 0, 0, 0, -288, 4), (.86, 0, 0, 0, -304, 10),
               (.96, 0, 0, 0, -332, 14), (1.06, 0, 0, 0, -358, 8), (1.16, 0, 0, 0, -368, 0), (1.32, None, -360)],
        "fr_": [(0, None), (.12, 0, 0, 0, -50, 14), (.21, .02, .03, .035, -80, 45), (.28, .05, .06, .08, -120, 50), (.98, .0, .04, .10, -370, 40), (1.12, 0, 0, 0, -396, 14), (1.32, None, -360)],
        "air": [(0, 0), (.14, 0), (.30, 1), (.98, 1), (1.12, 0), (1.32, 0)],
        "th": [(.18, -.12, -.98, -.1), (.28, -.22, -.95, .16), (.34, .02, -.74, .67), (.41, .28, -.05, .95), (.45, .42, .06, .90), (.48, .56, .18, .80), (.52, .80, .46, .38), (.56, .72, .68, -.06), (.60, .46, .66, -.58), (.64, .30, .40, -.86), (.68, .14, .16, -.97), (.72, .06, .04, -.99),
               (.76, .06, -.10, -.98), (.86, .20, -.28, -.92), (.96, .32, -.42, -.84), (1.01, .24, -.66, -.66), (1.12, -.05, -.98, -.15)],
        "sh": [(.14, -.30, -.94, .20), (.21, .42, -.66, .62), (.28, .66, -.62, .42), (.34, .46, -.86, .10), (.41, -.24, -.95, .14), (.45, .18, -.72, .66), (.48, .44, -.10, .89), (.52, .76, .52, .38), (.56, .70, .72, -.04), (.60, .44, .66, -.60), (.64, .28, .40, -.87), (.68, .08, .14, -.98), (.72, -.12, .0, -.99),
               (.76, -.46, -.34, -.82), (.86, -.84, -.44, .22), (.96, -.72, -.62, .32), (1.01, -.66, -.72, .16), (1.12, -.36, -.93, -.05)],
        "kn": [(.14, .6, .1, -.6), (.28, -.7, .1, -.3), (.36, -.5, .3, .5), (.48, .1, .98, -.1), (.52, -.35, .75, .55), (.56, -.4, .45, .80), (.60, .45, .45, .75), (.64, .80, .35, .45), (.68, .92, .30, .18), (.76, .9, .3, .1), (1.12, .9, .1, -.2)],
        "pf": [(.18, 10), (.28, 35), (.41, 30), (.48, 14), (.56, 4), (.68, 8), (.76, 24), (.96, 28), (1.12, 10)],
        "ar": [(0, None), (.08, .62, -.12, .36), (.14, .82, -.18, .10), (.21, .88, -.08, .06), (.28, .90, .02, .16), (.34, .88, .06, .24), (.41, .42, .46, .42), (.48, .20, .44, .46), (.52, .14, .22, .54), (.56, .12, -.10, .54), (.68, .12, -.26, .48), (.86, .16, -.16, .48), (1.06, .16, .0, .50), (1.32, None)],
        "al": [(0, None), (.08, .14, -.06, .56), (.14, -.06, .02, .76), (.21, -.04, .0, .82), (.28, .12, -.04, .56), (.41, .10, -.10, .46), (.56, .10, -.22, .48), (.86, .12, -.14, .48), (1.06, .14, .0, .50), (1.32, None)]},
}
# The Chain Punch's fists: from the base of her neck, (cm outward on the fist's own side, front, up). Out: how far a striking fist stands
# from her middle, and the one drawn back; the two never come nearer to each other than the sum.
CHAIN = {"strike": (8.0, 44.0, -4.0), "last": (6.5, 50.0, -3.0), "back": (15.5, 23.0, -12.0),
         "beats": [(0.12, "r"), (0.22, "l"), (0.32, "r"), (0.42, "l"), (0.52, "r"), (0.62, "l"), (0.76, "R"), (0.92, "R")]}

OLD_FIST = ("AS_MartialArtist_Chi_StraightPunch", 0.17)          # (the old open fist, as the export has it)
FINGERS = ("thumb", "index", "middle", "ring", "pinky")


def cubic(keys, t):
    """a smooth curve through the keys (each key's slope that of the parabola through it and its neighbours, at rest at both ends)"""
    ts = np.array([k[0] for k in keys], float); V = np.array([k[1] for k in keys], float)
    if t <= ts[0]: return V[0]
    if t >= ts[-1]: return V[-1]
    k = int(np.searchsorted(ts, t, side="right")) - 1; h = ts[k + 1] - ts[k]; u = (t - ts[k]) / h
    def slope(i):
        if i in (0, len(ts) - 1): return np.zeros_like(V[0])
        a, b = ts[i] - ts[i - 1], ts[i + 1] - ts[i]; da, db = (V[i] - V[i - 1]) / a, (V[i + 1] - V[i]) / b
        m = (da * b + db * a) / (a + b)
        return np.where(da * db <= 0, 0.0, np.sign(m) * np.minimum(np.abs(m), 3 * np.minimum(np.abs(da), np.abs(db))))   # (no overshoot)
    u2, u3 = u * u, u * u * u
    return (2 * u3 - 3 * u2 + 1) * V[k] + (u3 - 2 * u2 + u) * h * slope(k) + (3 * u2 - 2 * u3) * V[k + 1] + (u3 - u2) * h * slope(k + 1)


smooth = lambda x: (lambda c: c * c * (3 - 2 * c))(min(1.0, max(0.0, x)))
yaw_ = lambda d: rot3(Y, d)
way = lambda v: unit(np.array([v[2], v[1], v[0]], float))             # ((front, up, her left) -> glTF's axes)


def turned(yaw, tl, tf):
    """a turn about the up axis, then a tilt toward her left (tl) and her front (tf) as the ground has them"""
    a = math.hypot(tl, tf); return (rot3(-tl * Z + tf * X, a) if a > 1e-6 else np.eye(3)) @ yaw_(yaw)


def blend(A, B, w):
    """the turn w of the way from A to B"""
    R = B @ A.T; a = turn_of(R)
    if a < 1e-4: return A if w < 0.5 else B
    ax = np.array([R[2, 1] - R[1, 2], R[0, 2] - R[2, 0], R[1, 0] - R[0, 1]])
    return rot3(ax, a * w) @ A


class Rig:
    def __init__(self, body, fist=None):
        self.b = body; self.ix = ix = body.index; self.R = R = body.world_rest; self.arm = {s: Arm(body, s) for s in "lr"}
        self.r0 = {i: M._rot3(R[i]) for i in R}; p = lambda n: R[ix[n]][:3, 3]; self.p0 = p
        self.seg = {}
        for s in "lr":
            for a, b, c in (("upperarm", "lowerarm", "hand"), ("thigh", "calf", "foot")):
                hg = self.r0[ix[f"{a}_{s}"]] @ body.hinge[(a, s)][3]; A, B, C = (p(f"{n}_{s}") for n in (a, b, c))
                self.seg[a, s] = (basis(B - A, hg), basis(C - B, hg), float(np.linalg.norm(B - A)), float(np.linalg.norm(C - B)))
        self.spine = [ix[n] for n in ("spine_01", "spine_02", "spine_03", "spine_04", "spine_05")]; self.share = (0.14, 0.34, 0.58, 0.82, 1.0)
        self.fist = fist or {s: make_fist(body, s) for s in "lr"}; self.tw = {}

    def put(self, W, i, Rn, p=None):
        """bone i turned to Rn (at p), and all under it carried along"""
        T = np.eye(4); T[:3, :3] = Rn; T[:3, 3] = W[i][:3, 3] if p is None else p
        old = np.eye(4); old[:3, :3] = M._rot3(W[i]); old[:3, 3] = W[i][:3, 3]; W2 = dict(W); self.arm["r"].under(W2, W, i, T @ np.linalg.inv(old)); W.clear(); W.update(W2)

    def turn(self, W, i): return M._rot3(W[i]) @ self.r0[i].T

    def limb(self, W, kind, s, d1, d2, hg):
        """the limb's two bones laid along d1 and d2, their hinge along hg"""
        B1, B2, _, _ = self.seg[kind, s]; a, b = {"upperarm": ("upperarm", "lowerarm"), "thigh": ("thigh", "calf")}[kind]; i, j = self.ix[f"{a}_{s}"], self.ix[f"{b}_{s}"]
        self.put(W, i, basis(d1, hg) @ B1.T @ self.r0[i]); self.put(W, j, basis(d2, hg) @ B2.T @ self.r0[j])

    def reach(self, kind, s, d, pole):
        """(the two bones' ways, the hinge) that carry the limb's end by d from its root, the middle joint toward `pole`"""
        _, _, a, b = self.seg[kind, s]; n = min(max(np.linalg.norm(d), abs(a - b) + 0.02), (a + b) * 0.998); u = unit(d); q = unit(pole - u * (pole @ u))
        c = (a * a + n * n - b * b) / (2 * a * n); d1 = u * c + q * math.sqrt(max(0.0, 1 - c * c)); d2 = unit(u * n - d1 * a)
        return d1, d2, unit(np.cross(d1, -q))

    def collar(self, W, s, d):
        """the collarbone's turn for an arm reaching along d: lifted and brought forward (or back) with it"""
        i = self.ix[f"clavicle_{s}"]; C = self.turn(W, self.spine[-1]); d = C.T @ d; o = X if s == "l" else -X; v = float(d @ Z); e = max(0.0, (float(d @ Y) + 0.6) / 1.6)
        self.put(W, i, C @ rot3(np.cross(o, Z), (16.0 if v > 0 else 10.0) * v) @ rot3(np.cross(o, Y), 24.0 * e * e * (3 - 2 * e)) @ self.r0[i])

    def arm_to(self, W, s, d, pole, palm, straight=(0.0, 0.0), own=False):
        """the wrist by d from the shoulder, the fist in line with the forearm, its palm toward `palm` as near as the forearm turns;
        straight: the wrist's bend; own: its two ways the turned hand's, not the forearm's at rest"""
        self.collar(W, s, unit(d)); A = self.arm[s]; k = 1.8 * smooth((unit(d) @ pole - 0.35) / 0.5); pole = unit(pole - k * (self.turn(W, self.spine[-1]) @ Z))   # (an arm hanging down: its elbow behind it)
        self.limb(W, "upperarm", s, *self.reach("upperarm", s, d, pole)); F = M._rot3(W[A.la])
        q = F.T @ palm; ax = A.ax0; q = q - ax * (q @ ax); w = math.degrees(math.atan2(float(np.cross(A.p0, q) @ ax), float(A.p0 @ q)))
        last = self.tw.get(s)                                  # (the forearm eases toward it: where the palm's way lies along the forearm it is no way at all)
        w = float(np.clip(w if last is None else last + (w - last + 180) % 360 - 180, -72, 72)); w = w if last is None else last + float(np.clip(0.3 * (w - last), -9, 9)); self.tw[s] = w
        if own: a = math.radians(w); straight = (straight[0] * math.cos(a) - straight[1] * math.sin(a), straight[0] * math.sin(a) + straight[1] * math.cos(a))
        self.put(W, A.hd, A.hand_turn(F, straight[0], straight[1], w)); self.close(W, s)
        for i in A.tws: self.put(W, i, F @ rot3(ax, w * (0.6 if "01" in self.b.name[i] else 0.3)) @ self.r0[A.la].T @ self.r0[i])

    def close(self, W, s):
        """her hand closed to a fist"""
        for i, T in self.fist[s].items(): W[i] = W[self.arm[s].hd] @ T

    def wrist_at(self, W, s): return W[self.arm[s].hd][:3, 3]


# ---------------------------------------------------------------- the fist
def make_fist(body, s, hilt=None):
    """{finger bone: its place in the hand's frame}, closed: see the head of the file; hilt (a point of its line, its way, its radius in cm): closed round it"""
    ix = body.index; R = body.world_rest; hd = ix[f"hand_{s}"]; inv = np.linalg.inv(R[hd]); G = {i: inv @ R[i] for i in R}
    jn = [body.name[j] for j in body.joints]; ibm = {n: body.ibm[k] for k, n in enumerate(jn)}; dom = body.dom; P1 = np.c_[body.P, np.ones(len(body.P))]
    pts = lambda H, n: (P1[dom == n] @ (H[ix[n]] @ ibm[n]).T)[:, :3]; at = lambda H, n: H[ix[n]][:3, 3]
    A = Arm(body, s); back = body.world_rest[hd][:3, :3].T @ (M._rot3(R[A.la]) @ -A.p0)                                          # (the back of the hand's way)
    kn = unit(at(G, f"index_01_{s}") - at(G, f"pinky_01_{s}"))
    def turn(H, chain, k, Q):
        H2 = dict(H); p = H[chain[k]][:3, 3]; T = np.eye(4); T[:3, :3] = Q; T[:3, 3] = p - Q @ p
        for i in chain[k:]: H2[i] = T @ H[i]
        return H2
    palm = np.concatenate([pts(G, n) for n in jn if n == f"hand_{s}" or (n.endswith("_" + s) and "metacarpal" in n)])
    palm = palm[(palm @ back) < np.median(palm @ back)]                                                                                                   # (the palm's own side)
    flat = lambda v: unit(v - back * (v @ back)); mdl = flat(at(G, f"middle_02_{s}") - at(G, f"middle_01_{s}"))
    for fn in ("index", "ring", "pinky"):                                              # (the fingers side by side, not spread as at rest)
        ch = [ix[f"{fn}_{j}_{s}"] for j in ("01", "02", "03")]; v = flat(at(G, f"{fn}_02_{s}") - at(G, f"{fn}_01_{s}")); G = turn(G, ch, 0, rot3(back, math.degrees(math.atan2(float(np.cross(v, mdl) @ back), float(v @ mdl)))))
    for fn in ("index", "middle", "ring", "pinky"):
        nm = [f"{fn}_{j}_{s}" for j in ("01", "02", "03")]; ch = [ix[n] for n in nm]; d = unit(at(G, nm[1]) - at(G, nm[0])); ax = unit(np.cross(d, -back)); best = None
        for a1 in range(20 if hilt else 62, 93, 6):
            H1 = turn(G, ch, 0, rot3(ax, a1))
            for a2 in range(48 if hilt else 84, 112, 6):
                H2 = turn(H1, ch, 1, rot3(ax, a2))
                for a3 in range(18 if hilt else 30, 82, 6):
                    H3 = turn(H2, ch, 2, rot3(ax, a3)); Q = pts(H3, nm[2]); dd = np.sqrt(((Q[:, None] - palm[None]) ** 2).sum(2)).min(1) * 100
                    # (through the palm: nearer its back than the palm's own skin beside it)
                    near = palm[np.argmin(((Q[:, None] - palm[None]) ** 2).sum(2), 1)]; deep = np.maximum(0, ((Q - near) @ back) * 100)
                    c = (dd.min() - FIST_GAP) ** 2 * 4 + 6 * deep.max() ** 2 + 0.002 * ((a1 - 80) ** 2 + (a2 - 98) ** 2 + (a3 - 62) ** 2) / 4
                    if hilt:                                                           # (each bone's skin on the hilt or off it, never in it; the end back round it)
                        gap = [np.linalg.norm((V := pts(H, n) - hilt[0]) - np.outer(V @ hilt[1], hilt[1]), axis=1).min() * 100 - hilt[2] for H, n in ((H1, nm[0]), (H2, nm[1]), (H3, nm[2]))]
                        c = sum(k * (12 * min(0.0, g) ** 2 + max(0.0, g) ** 2) for k, g in zip((0.4, 1.0, 1.0), gap)) + 6 * deep.max() ** 2 + 2 * max(0.0, 0.1 - dd.min()) ** 2 - 0.004 * (a2 + a3)
                    if best is None or c < best[0]: best = (c, H3, (a1, a2, a3), dd.min(), deep.max())
        G = best[1]; print(f"  {fn}_{s}: bent {best[2]}, its tip {best[3]:.2f} cm from the palm, {best[4]:.2f} into it")
    # (the thumb: its last bone across the index's and the middle finger's middle bones, its skin resting on them)
    ch = [ix[f"thumb_{j}_{s}"] for j in ("01", "02", "03")]; nm = [body.name[i] for i in ch]
    fing = np.concatenate([pts(G, f"{f}_{j}_{s}") for f in ("index", "middle", "ring") for j in ("01", "02", "03")])[::3]; hand = np.concatenate([fing, palm[::3]])
    mid = lambda f: pts(G, f"{f}_02_{s}"); face = lambda f: float((mid(f) @ -back).max()); out = -back; goal = 0.4 * mid("index").mean(0) + 0.6 * mid("middle").mean(0)
    goal = goal + out * (0.5 * (face("index") + face("middle")) - goal @ out + 0.008); base = {i: M._rot3(G[i]) for i in ch}; rel = lambda H, i, j: M._rot3(H[i]).T @ M._rot3(H[j]); rel0 = [rel(G, ch[0], ch[1]), rel(G, ch[1], ch[2])]
    def cost(H):
        tip = pts(H, nm[2]); c = 1.0 * float(np.sum((tip.mean(0) - goal) ** 2)) * 1e4 + 8 * (1 - unit(tip.mean(0) - at(H, nm[2])) @ -kn)
        for n, k in ((nm[1], 0.6), (nm[2], 1.0)):
            Q = pts(H, n)[::2]; D = ((Q[:, None] - hand[None]) ** 2).sum(2); q = D.argmin(1); dm = np.sqrt(D.min(1)) * 100
            deep = np.where(dm < 1.3, np.maximum(0, -((Q - hand[q]) @ out) * 100), 0).max(); c += k * (2 * max(0, dm.min() - FIST_GAP) ** 2 + 8 * deep ** 2)
        tw = [turn_of(M._rot3(H[ch[0]]) @ base[ch[0]].T), turn_of(rel(H, ch[0], ch[1]) @ rel0[0].T), turn_of(rel(H, ch[1], ch[2]) @ rel0[1].T)]
        return c + sum(0.0004 * a * a + 0.02 * max(0.0, a - m) ** 2 for a, m in zip(tw, (65, 60, 75)))
    rng = np.random.default_rng(5); best = None
    for start in range(9):
        H = G
        if start:
            for k in range(3): H = turn(H, ch, k, rot3(rng.normal(size=3), rng.uniform(10, 55)))
        c0 = cost(H)
        for step in (24.0, 12.0, 6.0, 3.0):
            for _ in range(12):
                hit = False
                for k in range(3):
                    for ax in np.eye(3):
                        for sg in (-1, 1):
                            H2 = turn(H, ch, k, rot3(ax, sg * step)); c = cost(H2)
                            if c < c0 - 1e-5: H, c0, hit = H2, c, True
                if not hit: break
        if best is None or c0 < best[0]: best = (c0, H)
    c0, G = best; print(f"  thumb_{s}: cost {c0:.2f}, its end {np.linalg.norm(pts(G, nm[2]).mean(0) - goal) * 100:.1f} cm from its place across the fingers, {math.degrees(math.acos(min(1.0, unit(pts(G, nm[2]).mean(0) - at(G, nm[2])) @ -kn))):.0f} degrees off their line")
    kids = [i for i in ix.values() if (body.name[i] or "").split("_")[0] in ("thumb", "index", "middle", "ring", "pinky") and body.name[i].endswith("_" + s)]
    return {i: G[i] for i in kids}


# ---------------------------------------------------------------- a kick
class Kick:
    def __init__(self, rig, K, W0):
        self.g, self.K, self.W0 = rig, K, W0; ix = rig.ix; self.root = W0[ix["pelvis"]][:3, 3] * [1, 0, 1]
        self.ball0 = {s: W0[ix[f"ball_{s}"]][:3, 3] for s in "lr"}; self.sole = rig.p0("ball_l")[1]; self.tr = {}
        for k in ("pel", "che", "head", "at", "fr", "sup", "air", "pf", "th", "sh", "kn"):
            self.tr[k] = [(v[0], way(v[1:])) if k in ("th", "sh", "kn") else (v[0], v[1:]) for v in K[k]]
        for k, s in (("fl", "l"), ("fr_", "r")):                                       # (None: the clip's own stance; a place is off it)
            rows = []; f = unit((W0[ix[f"ball_{s}"]][:3, 3] - W0[ix[f"foot_{s}"]][:3, 3]) * [1, 0, 1]); fy = math.degrees(math.atan2(f[0], f[2])) - math.degrees(math.atan2(*(lambda q: (q[0], q[2]))(rig.p0(f"ball_{s}") - rig.p0(f"foot_{s}"))))
            for v in K[k]: rows.append((v[0], (0, 0, 0, fy + (v[2] if len(v) > 2 else 0), 0)) if v[1] is None else (v[0], v[1:]))
            self.tr[k] = rows
        che = lambda t: turned(*cubic(self.tr["che"], t)); C0 = rig.turn(W0, rig.spine[-1])
        for k, s in (("ar", "r"), ("al", "l")):
            L = sum(rig.seg["upperarm", s][2:]); o = X if s == "l" else -X; d0 = C0.T @ (rig.wrist_at(W0, s) - W0[ix[f"upperarm_{s}"]][:3, 3]) / L; rows = []
            for v in K[k]: rows.append((v[0], d0 if v[1] is None else (che(v[0]).T @ np.array([v[3], v[2], v[1]]) if K["arms"] == "ground" else o * v[1] + Y * v[2] + Z * v[3])))
            self.tr[k] = rows

    def at(self, k, t): return cubic(self.tr[k], t)

    def foot(self, s, t):
        """(the ankle, the foot's turn, the toes') of a foot on the ground"""
        x, z, up, fy, pitch = self.at("fl" if s == "l" else "fr_", t); D = yaw_(fy) @ rot3(X, pitch); B = np.array([self.ball0[s][0] + x, self.sole + up, self.ball0[s][2] + z])
        return B - D @ (self.g.p0(f"ball_{s}") - self.g.p0(f"foot_{s}")), D, yaw_(fy)

    def pose(self, t):
        g, ix = self.g, self.g.ix; W = dict(g.R); P, C, H = (turned(*self.at(k, t)) for k in ("pel", "che", "head")); at = self.at("at", t); pv = ix["pelvis"]
        feet = {s: self.foot(s, t) for s in "lr"}; pl = self.root + X * at[0] + Z * at[1]; fr, sup = float(self.at("fr", t)[0]), float(np.clip(self.at("sup", t)[0], 0, 1)); hs = []
        for s in "lr":                                                                 # (as high as the standing leg's reach puts her)
            off = P @ (g.p0(f"thigh_{s}") - g.p0("pelvis")); a = feet[s][0]; L = sum(g.seg["thigh", s][2:]) * fr; dx = np.hypot(*(pl + off - a)[[0, 2]]); hs.append(a[1] + math.sqrt(max(0.05, L * L - dx * dx)) - off[1])
        pl = pl + Y * (hs[0] * (1 - sup) + hs[1] * sup); g.put(W, pv, P @ g.r0[pv], pl)
        for i, w in zip(g.spine, g.share): g.put(W, i, blend(P, C, w) @ g.r0[i])
        for n, w in (("neck_01", 0.35), ("neck_02", 0.65), ("head", 1.0)): g.put(W, ix[n], blend(C, H, w) @ g.r0[ix[n]])
        for s in "lr":
            a, D, T = feet[s]; hip = W[ix[f"thigh_{s}"]][:3, 3]; pole = unit(0.7 * (D @ Z) * [1, 0, 1] + 0.3 * (P @ Z)); d1, d2, hg = g.reach("thigh", s, a - hip, pole); air = smooth(self.at("air", t)[0]) if s == "r" else 0.0
            if air > 0:
                e1, e2 = unit(self.at("th", t)), unit(self.at("sh", t)); q = e2 - e1 * (e1 @ e2); bend = math.degrees(math.asin(min(1.0, np.linalg.norm(q)))) if e1 @ e2 > 0 else 90.0
                w = smooth((bend - 8) / 25); k = self.at("kn", t); k = unit(k - e1 * (k @ e1)); k = unit((unit(-q) if w > 0 else 0) * w + k * (1 - w)); f = max(bend, 4.0) if e1 @ e2 > 0 else math.degrees(math.acos(e1 @ e2))
                e2 = unit(e1 * math.cos(math.radians(f)) - k * math.sin(math.radians(f)))                             # (the shin folds away from the kneecap, never the other way)
                hk = unit(np.cross(e1, -k)); d1, d2 = unit(d1 * (1 - air) + e1 * air), unit(d2 * (1 - air) + e2 * air); hg = unit(hg * (1 - air) + hk * air)
                q = d2 - d1 * (d1 @ d2)
                if np.linalg.norm(q) > 0.15: hg = unit(np.cross(d1, d2)) * (1 if np.cross(d1, d2) @ hg > 0 else -1)
            g.limb(W, "thigh", s, d1, d2, hg); fi, bi = ix[f"foot_{s}"], ix[f"ball_{s}"]; Dc = g.turn(W, ix[f"calf_{s}"]); Da = Dc @ rot3(X, float(self.at("pf", t)[0])); g.put(W, fi, blend(D, Da, air) @ g.r0[fi]); g.put(W, bi, blend(T, Da, air) @ g.r0[bi])
        self.arms(W, t); return W

    def arms(self, W, t):
        g = self.g; C = g.turn(W, g.spine[-1])
        for k, s in (("ar", "r"), ("al", "l")):
            o = X if s == "l" else -X; g.arm_to(W, s, C @ self.at(k, t) * sum(g.seg["upperarm", s][2:]), C @ unit(0.55 * o - Y - 0.15 * Z), C @ unit(-o + 0.15 * Y))


# ---------------------------------------------------------------- the punches
def chain(rig, clip, t, W0):
    """the clip's body and legs, the fists each on its own side of her middle"""
    W = rig.b.world(clip.local(t)); ix = rig.ix; N = lambda V: V[ix["neck_01"]][:3, 3]; end = clip.length
    for s in "lr":
        o = X if s == "l" else -X; pt = lambda k: o * CHAIN[k][0] / 100 + Z * CHAIN[k][1] / 100 + Y * CHAIN[k][2] / 100; g0 = rig.wrist_at(W0, s) - N(W0)
        keys = [(0.0, g0)] + [(b, pt("last" if (h == "R" and s == "r") else "strike" if h == s else "back")) for b, h in CHAIN["beats"]] + [(end, g0)]
        d = N(W) + cubic(keys, t) - W[ix[f"upperarm_{s}"]][:3, 3]; rig.arm_to(W, s, d, unit(0.35 * o - Y - 0.1 * Z), unit(-o + 0.1 * Y))
    return W


def fists(rig, clip, t):
    """the clip with her hands closed"""
    W = rig.b.world(clip.local(t))
    for s in "lr": rig.close(W, s)
    return W


# ---------------------------------------------------------------- the measures
def arms_apart(body, own, Xs):
    """cm between the two arms' skin at the nearest (elbow to fingertips); 0 or less where one is in the other"""
    A, B = Xs[own["l"]], Xs[own["r"]]; D = np.sqrt(((A[::3, None] - B[None, ::3]) ** 2).sum(2)); return float(D.min() * 100)


def lines_apart(P1, Q1, P2, Q2):
    """the least distance between two pieces of line, cm"""
    a = np.linspace(0, 1, 33)[:, None]; A, B = P1 + (Q1 - P1) * a, P2 + (Q2 - P2) * a; return float(np.sqrt(((A[:, None] - B[None]) ** 2).sum(2)).min() * 100)


def report(rig, poses, ts):
    b, ix = rig.b, rig.ix; low = [str(n).lower() for n in b.dom]; own = {s: np.where([n.endswith("_" + s) and n.startswith(("lowerarm", "hand", "thumb", "index", "middle", "ring", "pinky")) for n in low])[0] for s in "lr"}
    p = lambda W, n: W[ix[n]][:3, 3]; pin = rig.arm["r"].pin; rows = []
    for t, W in zip(ts, poses):
        Xs = b.skin(W); m = M.pose_measure(b, W, X=Xs, pin=pin); hd = [(p(W, f"lowerarm_{s}"), p(W, f"middle_01_{s}")) for s in "lr"]
        rows.append({"t": round(float(t), 3), "forearms_apart_cm": round(lines_apart(*hd[0], *hd[1]), 1), "arms_skin_apart_cm": round(arms_apart(b, own, Xs), 1), "arm_in_her_cm": round(m["arms_in_all"], 1),
                     "elbow": [round(m["elbow"][s][0]) for s in "lr"], "knee": [round(m["knee"][s]) for s in "lr"], "wrist_past_deg": round(max(w[3] for w in m["wrist3"].values()), 1),
                     "lowest_cm": round(float(Xs[:, 1].min() * 100), 1), "foot_r": [round(float(x), 3) for x in p(W, "foot_r")], "ball_l": [round(float(x), 3) for x in p(W, "ball_l")]})
    f = np.array([r["foot_r"] for r in rows]); sp = np.linalg.norm(np.diff(f, axis=0), axis=1) / np.diff(ts); lo = lambda k: min(rows, key=lambda r: r[k]); hi = lambda k: max(rows, key=lambda r: r[k])
    return {"length_s": round(float(ts[-1]), 3), "forearms_least_apart_cm": [lo("forearms_apart_cm")["forearms_apart_cm"], lo("forearms_apart_cm")["t"]], "arms_skin_least_apart_cm": [lo("arms_skin_apart_cm")["arms_skin_apart_cm"], lo("arms_skin_apart_cm")["t"]],
            "arm_in_her_most_cm": [hi("arm_in_her_cm")["arm_in_her_cm"], hi("arm_in_her_cm")["t"]], "wrist_past_most_deg": [hi("wrist_past_deg")["wrist_past_deg"], hi("wrist_past_deg")["t"]],
            "elbow_least_deg": min(min(r["elbow"]) for r in rows), "knee_least_deg": min(min(r["knee"]) for r in rows), "lowest_cm": [lo("lowest_cm")["lowest_cm"], lo("lowest_cm")["t"]],
            "right_ankle_highest_cm": [round(float(f[:, 1].max() * 100), 1), round(float(ts[int(f[:, 1].argmax())]), 3)], "right_ankle_fastest_m_s": [round(float(sp.max()), 1), round(float(ts[int(sp.argmax())]), 3)]}, rows


def keep_fists(path, rig):
    """the solved fists, and the grips round a hilt (anim_stab_fix.py's "<grip>_<side>"), kept in the --fist file"""
    if path:
        with open(path, "w", encoding="utf-8", newline="\n") as fh: fh.write(json.dumps({s: {rig.b.name[i]: np.round(T, 6).tolist() for i, T in v.items()} for s, v in rig.fist.items()}) + "\n")


def hands_only(A, rig, name):
    """a clip with nothing but her fingers changed"""
    b, ix = rig.b, rig.ix; src = os.path.join(A.export, A.hero, "clips", name + ".glb"); clip = M.Clip(b, src); ts = np.linspace(0, clip.length, int(round(clip.length * RATE)) + 1)
    Ws = [b.world(clip.local(float(t))) for t in ts]; old = b.world(M.Clip(b, os.path.join(A.export, A.hero, "clips", OLD_FIST[0] + ".glb")).local(OLD_FIST[1])); turns, rec = {}, {"hero": A.hero, "clip": name, "length_s": round(clip.length, 3)}
    for s in "lr":
        hd = rig.arm[s].hd; bones = [i for i in rig.fist[s] if "metacarpal" not in b.name[i]]; up = {i: b.parent[i] for i in bones}; loc = lambda W, i: M._rot3(W[up[i]]).T @ M._rot3(W[i]); F = dict(rig.fist[s])
        H = dict(old); H.update({i: old[hd] @ T for i, T in F.items()}); new = {i: loc(H, i) for i in bones}; was = {i: loc(old, i) for i in bones}
        off = np.array([max(turn_of(loc(W, i) @ was[i].T) for i in bones) for W in Ws]); most = off.max() if off.max() > 15 else 1e9
        rec["new_fist_share_" + s] = round(float(np.mean(off < 5)), 2); rec["old_hand_at_most_deg"] = max(rec.get("old_hand_at_most_deg", 0), round(float(off.max())))
        for i in bones: turns[b.name[i]] = [m2q(blend(new[i], loc(W, i), smooth(o / most))) for W, o in zip(Ws, off)]
    dst = os.path.join(A.out, A.hero, "clips", name + ".glb"); write(src, dst, b, ts, turns); k = M.Clip(b, dst); n = np.linspace(0, clip.length, 13)
    keep = [i for i in ix.values() if (b.name[i] or "").split("_")[0] not in FINGERS]; rec["other_bones_moved_cm"] = round(max(float(np.abs(np.stack([V[i] - U[i] for i in keep])).max()) for U, V in ((b.world(clip.local(float(t))), b.world(k.local(float(t)))) for t in n)) * 100, 3)
    rec["before"], rec["after"] = (report(rig, [b.world(c.local(float(t))) for t in n], n)[0] for c in (clip, k)); print(" ", json.dumps(rec))
    if A.record:
        os.makedirs(A.record, exist_ok=True)
        with open(os.path.join(A.record, name + ".json"), "w", encoding="utf-8", newline="\n") as fh: fh.write(json.dumps(rec, indent=1) + "\n")


def main():
    argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else sys.argv[1:]
    ap = argparse.ArgumentParser(); ap.add_argument("export"); ap.add_argument("hero"); ap.add_argument("clip"); ap.add_argument("out"); ap.add_argument("--record", default=""); ap.add_argument("--fist", default=""); A = ap.parse_args(argv)
    d = os.path.join(A.export, A.hero); body = M.Body(os.path.join(d, "mesh.glb")); fist = None
    if A.fist and os.path.exists(A.fist): fist = {s: {body.index[n]: np.array(T) for n, T in v.items()} for s, v in json.load(open(A.fist, encoding="utf-8")).items()}
    rig = Rig(body, fist)
    if not fist: keep_fists(A.fist, rig)
    if A.clip not in KICKS and not A.clip.endswith(("ChainPunch", "StraightPunch")):
        for name in A.clip.split(","):
            assert "_Stab" not in name, f"{name}: anim_stab_fix.py's"
            hands_only(A, rig, name)
        return
    src = os.path.join(d, "clips", A.clip + ".glb"); clip = M.Clip(body, src); W0 = body.world(clip.local(0.0))
    end = KICKS[A.clip]["length"] if A.clip in KICKS else clip.length; ts = np.linspace(0, end, int(round(end * RATE)) + 1); poses = []
    if A.clip in KICKS:
        k = Kick(rig, KICKS[A.clip], W0); poses = [k.pose(float(t)) for t in ts]
    elif A.clip.endswith("ChainPunch"): poses = [chain(rig, clip, float(t), W0) for t in ts]
    else: poses = [fists(rig, clip, float(t)) for t in ts]
    loc = lambda W, i: np.linalg.inv(W[body.parent[i]]) @ W[i]; names = [i for i in body.index.values() if i in body.parent and body.name[i] != "root" and body.name[body.parent[i]] is not None]
    pv = body.index["pelvis"]; first = {i: loc(fists(rig, clip, 0.0), i) for i in names}; turns = {body.name[i]: [] for i in names}; place = []
    for t, W in zip(ts, poses):                                                        # (out of the clip's own stance and back into it, over 0.1 s)
        w = 1.0 if A.clip not in KICKS else smooth(t / 0.10) * smooth((end - t) / 0.12)
        for i in names: turns[body.name[i]].append(m2q(blend(M._rot3(first[i]), M._rot3(loc(W, i)), w)))
        place.append(first[pv][:3, 3] * (1 - w) + loc(W, pv)[:3, 3] * w)
    turns[("pelvis", "translation")] = place; dst = os.path.join(A.out, A.hero, "clips", A.clip + ".glb"); write(src, dst, body, ts, turns)
    new = M.Clip(body, dst); n = lambda e: np.linspace(0, e, int(round(e * 30)) + 1)
    b0, _ = report(rig, [body.world(clip.local(float(t))) for t in n(clip.length)], n(clip.length)); b1, rows = report(rig, [body.world(new.local(float(t))) for t in n(end)], n(end))
    print("  before:", json.dumps(b0)); print("  after: ", json.dumps(b1)); print("  wrote", dst, "length", new.length)
    if A.record:
        os.makedirs(os.path.dirname(os.path.abspath(A.record)), exist_ok=True)
        with open(A.record, "w", encoding="utf-8", newline="\n") as fh:
            fh.write(json.dumps({"hero": A.hero, "clip": A.clip, "hit": KICKS.get(A.clip, {}).get("hit"), "before": b0, "after": b1}, indent=1)[:-2] + ',\n "rows": [\n  ' + ",\n  ".join(json.dumps(r) for r in rows) + "\n ]\n}\n")


if __name__ == "__main__":
    main()
