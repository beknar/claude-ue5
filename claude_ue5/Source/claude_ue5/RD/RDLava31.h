// The list of 2026-12-24, PR 4 (RDList31c.cpp): the lava's look. Where lava lies, one shared pure function of the world: the distance to
// the lava's edge (m, negative inside it), asked by the surface's mesh, the ground's colour round it, the three scatters, the decals, the
// rocks, the smoke, rd.GoToLava and the test. What lies near a box is gathered once a job (FRDWLavaNear31); a point's answer does not
// depend on the box it was gathered for, as long as the point is within it.
#pragma once

#include "CoreMinimal.h"

class FRDWildWorld;
struct FRDWildFoliage;
struct FRDWChunkData;

/** what comes near a box of the world: the lava rivers' segments, the pools, and whether a volcano's gullies reach it */
struct FRDWLavaNear31
{
	struct FSeg { FVector2D A, B; float Ha = 0.f, Hb = 0.f, L0 = 0.f, L1 = 0.f, Len = 0.f; int32 River = -1; bool bToPool = false; };
	TArray<FSeg> Segs;
	TArray<int32> Pools;
	bool bGully = false;
};

/** the lava at a point: the edge's distance (m, negative inside), its kind (0 none near, 1 river, 2 pool, 3 gully) and its flow */
struct FRDWLavaAt31
{
	float Edge = 99.f;
	int32 Kind = 0;
	int32 River = -1;                              // (the river whose way Along and Across are of)
	double Along = 0.0, Across = 0.0;              // (m from the river's head, and off its middle)
	FVector2D Flow = FVector2D(1.0, 0.0);          // (the way it flows, a unit vector of the world)
	float Speed = 0.f;                             // (0 still, 1 the fastest)
};

/** rd.LavaLook31 (1, the default; 0 the lava as before) */
int32 RDLavaLook31Switch();
/** the lava near a box (world m); null when none reaches it */
TSharedPtr<const FRDWLavaNear31, ESPMode::ThreadSafe> RDWildLavaNear31(const FRDWildWorld& W, double X0, double Y0, double X1, double Y1);
/** the lava's edge at a point within the box Near was gathered for (99: none near) */
float RDWildLavaEdge31(const FRDWildWorld& W, const FRDWLavaNear31* Near, double X, double Y, FRDWLavaAt31* Out = nullptr);
/** the same for one point, what is near it gathered for it alone (the decals, the tests) */
float RDWildLavaEdgeAt31(const FRDWildWorld& W, double X, double Y, FRDWLavaAt31* Out = nullptr);
/** the black basalt's share (0-1) at a point whose edge lies Edge m off: 1 by the lava, 0 from 12 to 25 m out by a noise */
float RDWildLavaBank31(const FRDWildWorld& W, double X, double Y, float Edge);
/** the ground's hook (RDWildComputeChunk, a worker): the lava near the chunk gathered into D.Lava31 and the 2 m grid's colours and layers
 *  turned to basalt round it, no glow of the ground's own */
void RDWildLava31Ground(const FRDWildWorld& W, FRDWChunkData& D, int32 Nv, double X0, double Y0, double St);
/** the scatters' hook: whether a plant at a point is left out (on the lava; on its basalt by a draw of its own; a rock only on the lava) */
bool RDWildLava31Off(const FRDWildWorld& W, const FRDWLavaNear31* Near, const FRDWildFoliage& F, double X, double Y, int32 Wx, int32 Wy, uint32 Hs);
