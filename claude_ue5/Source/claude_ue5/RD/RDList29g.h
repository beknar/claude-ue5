// The user's list of 2026-12-17 (docs/improvements29.txt; the plan docs/improvements29_plan.md), PR 8: no stutter in a walking line
// (RDList29g.cpp, rd.Smooth29). The hooks the other files call: the procession's file (RDList25d.cpp) and the significance manager's rule for
// the square's stepped actors (RDList25c.cpp); the townsfolk's bodies and the tests' recorder are the generator's (RDDungeonGenerator.h).
#pragma once

#include "CoreMinimal.h"

class UObject;

/** rd.Smooth29 on (1, the default): the rules below; 0 the rules before (the file's 20 cm steps, the stepped actors at their interval) */
bool RDSmooth29On();
/** rd.Smooth29 on and a significance entry at DistCm from the camera (the square's stepped actors: from the square's edge), drawn, within
 *  rd.Smooth29Reach: stepped every frame */
bool RDSmooth29Full(float DistCm, bool bOnScreen);

/** the procession's frame begins: each walker's distance along the way before this frame's steps (its speed over the frame before is read
 *  from it: one held there keeps no speed it was easing to) */
void RDSmooth29ProcBegin(const UObject* Square, const TArray<float>& S, float Dt);
/** the leader's distance along his recorded way: the trail's length and his way since its last point (rd.Smooth29 0: the trail's length,
 *  which grows in steps of 20 cm) */
float RDSmooth29LeaderS(float TrailLen, const FVector& TrailLast, const FVector& LeaderPos);
/** a walker behind another (K from 1): its new distance, the one ahead's speed kept and the error of its gap eased, never inside the gap */
float RDSmooth29ProcFollow(const UObject* Square, int32 K, float S, float SAhead, float Gap, float Catch, float Dt);
/** walker K held (for her, at a door): its eased speed taken to nothing */
void RDSmooth29ProcHeld(const UObject* Square, int32 K);
/** whether walker K walks this frame (its distance moved 12 cm/s or more; it stands again under 4), and that speed (cm/s) */
bool RDSmooth29ProcWalking(const UObject* Square, int32 K, float S, float Dt, float& OutV);
