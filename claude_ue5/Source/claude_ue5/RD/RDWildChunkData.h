// What a worker thread computes for one wilderness chunk (RDWildChunk.cpp) and the game thread makes into an ARDWildChunk.
#pragma once

#include "CoreMinimal.h"
#include "Containers/Queue.h"
#include "Async/Future.h"
#include "RD/RDWild.h"
#include "ProceduralMeshComponent.h"
#include "Templates/UniquePtr.h"

/** the list of 2026-12-14's PR 2 (RDList28a.cpp): the scatter's rules as a job reads them, made on the game thread from the generator's
 *  WildBiomes (each entry's Layer28 and its stable salt) and never changed after: a job holds the table it was given, so a change while
 *  chunks are made never mixes two tables in one chunk */
struct FRDWLayers28
{
	struct FEntry
	{
		FRDWildLayer28 L;
		/** the entry's own hash salt: its biome's name, its mesh's path and which of that mesh's entries in the biome it is (0 the first), so
		 *  an entry appended or split moves no other entry's plants */
		uint32 Salt = 0;
		/** the salt of the rule's fields (its noise, scale and colour): its mesh's path alone, so a mesh's patches run on across a biome's
		 *  border instead of breaking there (a28b: by the biome's salt, a third of the meadows' grass was the next biome's, patched apart) */
		uint32 Field = 0;
		bool bAny = false;
		/** (PR 3) a neighbourhood rule: the entry is scattered by FRDWScatter28 */
		bool bNeigh = false;
	};
	TArray<TArray<FEntry>> By;          // [biome][entry], as WildBiomes
	int32 Rules = 0;                    // entries with a rule
	int32 Version = 0;
	/** (PR 3) entries with a neighbourhood rule, and the widest of each kind (m, capped): the margins the jobs look into */
	int32 Neigh = 0;
	float MaxLeastM = 0.f, MaxTreeM = 0.f, MaxWaterM = 0.f, MaxPathM = 0.f;
};
/** a rule's factors at a point: the share kept (noise x height x slope), each part, the scale's multiplier and the colour's shift */
struct FRDWLayer28Eval { float Keep = 1.f, Noise = 1.f, Height = 1.f, Slope = 1.f, Scale = 1.f, Tint = 0.f; };
FRDWLayer28Eval RDWildLayer28Eval(const FRDWildLayer28& L, uint32 Salt, double Xm, double Ym, float Hm, float SlopeDeg);

/** a foliage entry's cells in a chunk of Cm metres: their spacing Sp (m) and Ng a side. bWhole (rd.WildLayers28 on, as the job was
 *  asked): the spacing stretched so whole cells fill the chunk; off, as before: from the chunk's -X / -Y corner, up to one spacing on its
 *  far sides held none (lanes 10 to 13 m wide without the forests' pines every 250 m, found by PR #264's tests) */
inline void RDWildCells28(double Cm, float Density, bool bWhole, double& Sp, int32& Ng)
{
	Sp = 100.0 / FMath::Sqrt(Density);
	if (!bWhole) { Ng = FMath::Max(1, FMath::FloorToInt(Cm / Sp)); return; }
	Ng = FMath::Max(1, FMath::RoundToInt(Cm / Sp));
	Sp = Cm / Ng;
}
/** the table from a biome list (game thread: it reads the meshes' paths) */
TSharedPtr<const FRDWLayers28, ESPMode::ThreadSafe> RDWildLayers28Build(const TArray<FRDWildBiome>& Biomes, int32 Version = 0);
/** rd.WildLayers28 (1 by default; 0: the rules ignored and the scatter's hash the entry's index, the wilds as before the list) */
int32 RDWildLayers28Switch();

struct FRDWFarms28;          // (PR 9, RDList28g.cpp: below)
struct FRDWChunkData
{
	FIntPoint Coord = FIntPoint::ZeroValue;
	double ChunkM = 250.0, StepM = 2.0;
	int32 Nv = 0;
	/** a loaded town's section square here: the ground sinks under the town's own */
	bool bTownHole = false;
	FVector2D TownAt = FVector2D::ZeroVector;
	double TownHalfM = 252.0;
	// the ground (positions relative to the chunk's corner, cm)
	TArray<FVector> V, N;
	TArray<int32> T;
	/** UV1 (rock, snow), UV2 (sand, mud), UV3 (the road, its ruts' noise): the ground material's layers */
	TArray<FVector2D> UV0, UV1, UV2, UV3;
	TArray<FLinearColor> C;
	TArray<float> Slope;
	TArray<FProcMeshTangent> Tan;
	// water: 0 fresh (lakes, rivers, ponds, marsh pools), 1 the sea, 2 hot springs, 3 lava
	struct FWater { TArray<FVector> V; TArray<int32> T; TArray<FVector2D> UV; TArray<FLinearColor> C; };
	FWater Water[4];
	// the wading floor under deep water and the sea's barrier (collision only)
	TArray<FVector> Block;
	TArray<int32> BlockT;
	// the plants and rocks: per biome and table entry
	// (the list of 2026-12-14: Cull28 its own cull distance (cm; 0 the entry's), bFar28 an entry's far form, Tint28 each instance's colour
	// shift (empty: none); any of them puts its instances on a component of their own, RDList28a.cpp)
	struct FInst
	{
		int32 Biome = 0, Foliage = 0; bool bNear = false; TArray<FTransform> X; float Cull28 = 0.f; bool bFar28 = false; TArray<float> Tint28;
		bool Own28() const { return Cull28 > 0.f || bFar28 || Tint28.Num() > 0; }
	};
	TArray<FInst> Inst;
	TArray<FRDWildPlace> Places;
	double Ms = 0.0;
	/** asked for at this generation of the streaming (a chunk dropped and asked again is computed again) */
	int32 Ticket = 0;
	/** its collision cooked at once (she is put on it, or she runs faster than a worker's cooking: rd.WildRunSpeed) */
	bool bSyncCollision = false;
	/** made at once because she is put on it (left out of the streaming's measures; a fast run's streamed chunks stay in them) */
	bool bPutOn = false;
	/** the list of 2026-11-22's third phase (RDList16c.cpp): the drawn ground takes every DrawEvery-th vertex of the 2 m grid (1, 2 or 4,
	 *  the border's last always), with a skirt under its edges; its collision (CV, CT: the whole 2 m grid) only when bCollision; a
	 *  ground-only job (bGroundOnly) computes the ground alone for a chunk standing (its level of detail or its collision changed) */
	int32 DrawEvery = 1;
	bool bCollision = true, bGroundOnly = false;
	int32 RegridSeq = 0;
	TArray<FVector> CV;
	TArray<int32> CT;
	/** the list of 2026-12-14 (RDList28a.cpp): rd.WildLayers28 as the job was asked (read once, on the game thread) and the rules' table it
	 *  was given; 0 (or no table): every plant where it was before the list */
	int32 Layers28 = 0;
	TSharedPtr<const FRDWLayers28, ESPMode::ThreadSafe> Rules28;
	/** (PR 3, RDList28a.cpp) the neighbourhood rules' work in this job: candidates decided (own and the margin's), the margin's alone,
	 *  those thinned by a least distance, world samples taken beyond the chunk's own, and its time (ms) */
	int32 Neigh28Cands = 0, Neigh28Margin = 0, Neigh28Thinned = 0, Neigh28Samples = 0;
	double Neigh28Ms = 0.0;
	/** (PR 5, RDList28c.cpp) rd.Trails28 as the job was asked (read once, on the game thread): 0 the scatter's path rule sees no trail */
	int32 Trails28 = 0;
	/** (PR 6, RDList28d.cpp) rd.Ground28 as the job was asked (StampWildGround28, on the game thread): 0 (a job nobody stamped too: the
	 *  probe's) the ground's vertices as before the list; 1 the new layers and the field rows' crop carried to a field's edge. The world
	 *  samples the layers took beyond the chunk's own (the fresh water's lattice in its margin) and their time (ms) */
	int32 Ground28 = 0;
	int32 Ground28Samples = 0;
	double Ground28Ms = 0.0;
	/** (PR 9, RDList28g.cpp) rd.Farms28 as the job was asked (StampWildFarms28, on the game thread) and the farms' table it was given; 0
	 *  (or no table): the fields' crops in their rows as before the list, no plants at their edges. The crops laid by layout, the edges'
	 *  plants, and the time (ms) */
	int32 Farms28 = 0;
	TSharedPtr<const FRDWFarms28, ESPMode::ThreadSafe> FarmRules28;
	int32 Farms28Crops = 0, Farms28Edge = 0;
	double Farms28Ms = 0.0;
};

/** (PR 9, RDList28g.cpp) the farms' rules as a job reads them, made on the game thread from the generator's WildFarmCrops28,
 *  WildFarmParams28 and WildFarmEdge28 (977 farms) and never changed after */
struct FRDWFarms28
{
	/** a crop's layout (by the farms biome's Crops index): 0 (a crop with no line in WildFarmCrops28) and 1 rows with a noise off the
	 *  line and gaps (the rows before the list only with rd.Farms28 0), 2 broadcast (an even scatter, no rows), 3 patches (sprawling
	 *  clusters) */
	struct FCrop { uint8 Layout = 0; float Density = 1.f; };
	TArray<FCrop> Crops;
	float WobbleM = 0.12f, WobbleScaleM = 9.f, GapScaleM = 6.f, GapBelow = -0.42f, GapSoft = 0.1f, RowJitter = 0.12f;
	float BroadJitter = 0.45f;
	float PatchScaleM = 6.f, PatchAbove = 0.02f, PatchSoft = 0.18f, PatchSpacing = 0.85f;
	/** the thinning toward a field's edge: the share kept from ThinLo (none) to ThinHi (all) of the field's weight without its furrows */
	float ThinLo = 0.4f, ThinHi = 0.9f;
	/** the edges' band: a point whose own field weight is MaxField or less with a field of NeedField or more at a 2 m vertex round it */
	float EdgeSpacingM = 0.75f, EdgeMaxField = 0.42f, EdgeNeedField = 0.55f, EdgeBandM = 3.5f, EdgeKeep = 0.75f, EdgeClumpM = 4.f, EdgeClump = 0.5f, EdgeTrailM = 0.3f, EdgeSlopeMax = 35.f;
	/** the edges' plants: entries of the farms biome (Density 0, so the scatter passes them by), each by its weight */
	struct FEdge { int32 Foliage = -1; float Weight = 1.f; uint8 Role = 0; };          // (Role: 0 a weed, 1 a wildflower, 2 a tall grass)
	TArray<FEdge> Edge;
	float EdgeWsum = 0.f;
	int32 Version = 0;
};
/** (PR 9) a chunk's samples and lookups, lent to the farms' pass on its worker */
struct FRDWFarmCtx28
{
	const TArray<FRDWSample>& S;
	const TArray<float>& Z;
	const TArray<float>& FineSlope;
	int32 Nv, Nb;
	double St, X0, Y0, Cm;
	/** the trails' edge distance (x m, y m, cap m, woody) and the scenery's clearings (x m, y m), as the chunk's own scatter asks */
	TFunctionRef<double(double, double, double, bool)> TrailEdge;
	TFunctionRef<bool(double, double)> InClear;
};
/** (PR 9) the fields' crops by their layouts and the plants of the fields' edges, on a chunk's worker (rd.Farms28 1 as the job was asked) */
void RDWildFarms28Chunk(const FRDWildWorld& W, FRDWChunkData& D, const FRDWFarmCtx28& X);
/** (PR 9) rd.Farms28 (1 by default; 0: the farms as before the list) */
int32 RDWildFarms28Switch();

/** (PR 3) a chunk's cell of an entry with a neighbourhood rule: kept or not, and the rule's factors for its laying */
struct FRDWScatter28Own { bool bKeep = false; FRDWLayer28Eval E; };
/** (PR 3, RDList28a.cpp) the neighbourhood rules for one chunk's job, on its worker: each candidate decided by the world's functions as
 *  the chunk owning it decides it (its sample at its nearest 2 m vertex, its slope from the vertices round it, the clump, the grove, the
 *  clearings, the local rules), over a margin round the chunk where a rule looks past it (a least distance, the trees near), so no chunk's
 *  edge is a seam whatever order the chunks are made in. Made only when the job's table has a neighbourhood rule */
class FRDWScatter28
{
public:
	FRDWScatter28(const FRDWildWorld& InW, FRDWChunkData& InD, const TArray<FRDWSample>& InS, const TArray<FVector4>& InClears, const TArray<int32>& InPresent);
	~FRDWScatter28();
	/** the chunk's own cells of an entry (Gi * Ng + Gj): false when the entry has no neighbourhood rule (the chunk's own loop decides) */
	bool Own(int32 Bi, int32 Fi, TArray<FRDWScatter28Own>& Out);
	struct FImpl;
private:
	TUniquePtr<FImpl> P;
};
/** (PR 3) the ground's curvature at a point: the mean of BareHeight RadiusM north, south, east and west less its own (m; > 0 a hollow) */
float RDWildCurve28(const FRDWildWorld& W, double X, double Y, float RadiusM);
/** (PR 3) the distance from a point to the nearest road's or track's bed (its line less its half width: a major road 4.9 m, a track
 *  2.2 m), and PR 5's trails' (RDWildTrailDist28) when bTrails (as a chunk asked with rd.Trails28 1 sees them); MaxM when none is nearer */
float RDWildPathDist28(const FRDWildWorld& W, double X, double Y, float MaxM, bool bTrails);
/** (PR 5, RDList28c.cpp) the trails' distance from a point: from the nearest trail's edge (its line less its half width), MaxM when none
 *  is nearer; a pure function of the world (the trails made per cell when first asked) */
float RDWildTrailDist28(const FRDWildWorld& W, double X, double Y, float MaxM);
/** (PR 5) the trails' segments over a box (world m: x0, y0, x1, y1), their half widths, and the forest paths' clearings (x, y, radius m) */
void RDWildTrailSegs28(const FRDWildWorld& W, const FBox2D& Box, TArray<FVector4>& OutSegs, TArray<double>& OutHalf, TArray<FVector>& OutClear);
/** (PR 5) rd.Trails28 (1 by default; 0: no trail drawn, the scatter's trail distance off) */
int32 RDWildTrails28Switch();

/** what the worker threads hand back, and the world's making (shared: the tasks outlive nothing they point at) */
struct FRDWStream
{
	TQueue<TSharedPtr<FRDWChunkData, ESPMode::ThreadSafe>, EQueueMode::Mpsc> Done;
	TFuture<void> Init;
};

void RDWildComputeChunk(const FRDWildWorld& W, FRDWChunkData& D);
/** (PR 6, RDList28d.cpp) rd.Ground28 (1 by default; 0: the ground's new layers at 0 and the field rows as before) */
int32 RDWildGround28Switch();
/** (PR 6) the new layers at a point from the world's functions: its sample, the distance to the nearest fresh water (m: a lake, a river,
 *  a pond, a marsh pool; FreshM capped at the search's reach) */
FRDWGroundLayers28 RDWildGround28Weights(const FRDWildWorld& W, const FRDWSample& Q, double X, double Y, float FreshM);
/** (PR 6) every vertex's layers of a chunk's 2 m grid (Nv x Nv, its samples S with their border of one), on its worker */
void RDWildGround28Chunk(const FRDWildWorld& W, FRDWChunkData& D, const TArray<FRDWSample>& S, TArray<FRDWGroundLayers28>& Out);
/** (PR 6's test, RDList28d.cpp) a layer's edge near a point ("1|on x|on y|off x|off y|on|off|cells" or "0|..."), a point well on it, and
 *  RDWildProbe's -Ground28Find: both, with why the points off it were refused and the jungles' share round the point */
FString RDWildGround28Find(const FRDWildWorld& W, int32 Layer, double X, double Y, double RadiusM);
FString RDWildGround28FindOn(const FRDWildWorld& W, int32 Layer, double X, double Y);
void RDWildGround28FindProbe(const FRDWildWorld& W, int32 Layer, double X, double Y, double RadiusM, FString& Out);
/** RDWildProbe's -Layers28 (RDList28a.cpp): each biome asked, at a point of it, its square's chunks computed with the switch off, on
 *  with the rules cleared and on with the table's rules; the rules' statistics as lines into Out */
bool RDWildLayers28Probe(const FRDWildWorld& W, const TArray<FRDWildBiome>& Biomes, const TArray<FString>& Want, double X, double Y, double Half, double ChunkM, double StepM, FString& Out, int32 Trails28);
/** RDWildProbe's -Trails28 (RDList28c.cpp): each trail biome's square (Half m round the region's site nearest (X, Y)): its trails by kind,
 *  their share of the biome's ground, and what they cross (fields, roads, water, terraces, yards: each should be 0), as lines into Out */
bool RDWildTrails28Probe(const FRDWildWorld& W, const TArray<FString>& Want, double X, double Y, double Half, FString& Out);
