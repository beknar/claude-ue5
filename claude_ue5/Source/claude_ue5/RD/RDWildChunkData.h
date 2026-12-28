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
		/** (PR 12, RDList28j.cpp) the entries thinned together by a least distance: the mesh's Field, or its rule's LeastGroup's own */
		uint32 Group = 0;
		/** (PR 11, RDList28i.cpp) the density the scatter uses (a hectare): the entry's own, or its forest rule's in the forests' table */
		float Density = 0.f;
		/** (PR 11) the forest rule taken (the forests' table only): L is Layer28 with the rule's groups over it; the share kept in a clearing
		 *  and outside (bOpen when either is under 1); debris along the slope, its yaw off the contour, its jitter and its bottom's sink */
		bool bForest = false, bOpen = false, bDebris = false;
		float OpenIn = 1.f, OpenOut = 1.f, DebrisYaw = 0.f, DebrisJitter = 0.f, DebrisSink = 0.f, DebrisReach = 0.f;
		/** (PR 10) an entry appended for a switch (FRDWildFoliage::bGateOnly28) whose switch is off: laid nowhere */
		bool bOff = false;
	};
	TArray<TArray<FEntry>> By;          // [biome][entry], as WildBiomes
	int32 Rules = 0;                    // entries with a rule
	int32 Version = 0;
	/** (PR 11) the forests' table (made with bForests28) and its entries with a forest rule */
	bool bForests = false;
	int32 Forest = 0;
	/** (PR 11, PR #272's review) the farthest any debris keeps off a trail (m: its reach at its largest scale and its kind's 1.2 m, plus
	 *  the soft band's 1 m): the chunk gathers the trails this far round it, so a log rooted by its edge sees a trail past it */
	float MaxDebrisKeepM = 0.f;
	/** (PR 3) entries with a neighbourhood rule, and the widest of each kind (m, capped): the margins the jobs look into */
	int32 Neigh = 0;
	float MaxLeastM = 0.f, MaxTreeM = 0.f, MaxWaterM = 0.f, MaxPathM = 0.f;
	/** (PR 12) the widest near-trails rule (m, capped at 30), and whether the table is rd.Savannah28's (the savannahs' entries and rules) */
	float MaxTrailM = 0.f;
	bool bSavannah28 = false;
	/** (PR 10, RDList28h.cpp) the switches on as the table was made (RDWildGates28: 1 rd.Grass28, 2 rd.Meadows28), the entries with a
	 *  landmark rule and their widest reach (m), and the groups of the switches on, each resolved to its biomes' entries */
	uint32 Gates = 0;
	int32 Landmark = 0;
	float MaxLandmarkM = 0.f;
	struct FGroup
	{
		FString Name;
		uint32 Salt = 0;
		float CellM = 80.f, Chance = 0.2f, MinWeight = 0.7f, NoiseScaleM = 0.f, NoiseThreshold = 0.f, NoiseContrast = 2.f;
		float SlopeMinDeg = 0.f, SlopeMaxDeg = 30.f, WaterM = 0.f, WaterMul = 1.f, LandmarkM = 0.f, LandmarkMul = 1.f, PathM = 4.f;
		/** the design's reach (m: its farthest member's distance) */
		float ReachM = 0.f;
		TArray<int32> Biomes;
		/** [biome of Biomes][slot]: the biome's entry of the slot's mesh (-1 none: that member left out) */
		TArray<TArray<int32>> Entry;
		struct FMember { int32 Slot = 0; float Dx = 0.f, Dy = 0.f, S = 1.f, Yaw = 0.f; };
		TArray<TArray<FMember>> Designs;
	};
	TArray<FGroup> Groups;
};
/** a rule's factors at a point: the share kept (noise x height x slope), each part, the scale's multiplier and the colour's shift; (PR 10)
 *  Rise how much of a full rise the curve rule found (0-1) */
struct FRDWLayer28Eval { float Keep = 1.f, Noise = 1.f, Height = 1.f, Slope = 1.f, Scale = 1.f, Tint = 0.f, Rise = 0.f; };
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
/** the table from a biome list (game thread: it reads the meshes' paths); (PR 10) Gates the switches on (an entry's gated rule, an
 *  appended entry laid or not) and the groups of those switches; bForests28 (PR 11): the forests' table, each entry's Forest28
 *  taken where it is on (its density, its rules over the entry's rule, its clearings' shares, its debris); false: the table before PR 11
 *  bSavannah28 (PR 12): rd.Savannah28's table, each entry's SavannahLayer28 where it has one and the savannah-only entries ruled;
 *  without it those entries have no rule (they are not laid) */
TSharedPtr<const FRDWLayers28, ESPMode::ThreadSafe> RDWildLayers28Build(const TArray<FRDWildBiome>& Biomes, int32 Version = 0, uint32 Gates = 0, const TArray<FRDWildGroup28>* Groups = nullptr,
	bool bForests28 = false, bool bSavannah28 = false);
/** (PR 12, RDList28j.cpp) rd.Savannah28 (1 by default; 0: the savannahs as before PR 12: no savannah-only entry laid, every rule Layer28) */
int32 RDWildSavannah28Switch();
/** (PR 10, RDList28h.cpp) rd.Grass28 (bit 1) and rd.Meadows28 (bit 2) as they are now (game thread); a switch's bit by its name (0 none) */
uint32 RDWildGates28();
uint32 RDWildGateBit28(const FString& Gate);
/** (PR 10) the groups of the switches on into the table, each design parsed and its meshes found among its biomes' entries */
void RDWildGroups28Fill(FRDWLayers28& T, const TArray<FRDWildBiome>& Biomes, const TArray<FRDWildGroup28>& Groups, uint32 Gates);
/** (PR 10) the landmark rule's share kept at a point, its landmarks' sites near (from LandmarksIn28 over the chunk and the reach) */
float RDWildLandmark28Factor(const FRDWildLayer28& L, const TArray<FVector2D>& Sites, double X, double Y);
/** (PR 10) the world's prevailing wind (a unit vector from its seed) and a lean of Deg down it */
FVector2D RDWildPrevailing28(const FRDWildWorld& W);
FQuat RDWildLean28(const FRDWildWorld& W, float Deg);
/** (PR 10) a group's member as laid: its entry (biome, index), its world place (m), ground z (cm), scale and yaw */
struct FRDWGroupMember28 { int32 Biome = -1, Foliage = -1; double X = 0.0, Y = 0.0; float Z = 0.f, S = 1.f, Yaw = 0.f; FVector N = FVector::UpVector; };
/** (PR 10) a group's site in a cell of its kind: false when there is none; its members as laid (water, roads and steep ground left out),
 *  its site (m) and Why ("ok" laid, else the rule that refused it: draw, continent, biome, water, road, terrace, field, ground, slope,
 *  town, path, place, members) */
bool RDWildGroupSite28(const FRDWildWorld& W, const FRDWLayers28& T, int32 Kind, int32 Ci, int32 Cj, bool bTrails, TArray<FRDWGroupMember28>& Out, FVector2D& Site, FString& Why);
struct FRDWChunkData;
/** (PR 10) a chunk's groups: every site in it of every kind the job's table has, its members into the chunk's instances */
void RDWildGroups28Chunk(const FRDWildWorld& W, FRDWChunkData& D);
/** rd.WildLayers28 (1 by default; 0: the rules ignored and the scatter's hash the entry's index, the wilds as before the list) */
int32 RDWildLayers28Switch();
/** (PR 11, RDList28i.cpp) rd.Forests28 (1 by default; 0: the forests as before PR 11). Read only with rd.WildLayers28 on */
int32 RDWildForests28Switch();
/** (PR 11) a rule's groups laid over another's: each group Over sets (its bUse..., a cull, a far form, a least distance) replaces Base's */
FRDWildLayer28 RDWildForest28Merge(const FRDWildLayer28& Base, const FRDWildLayer28& Over);
/** (PR 11) how open the forest is at a point (0 closed to 1 a clearing): the larger of a clearing round the lows of the world's noise (its
 *  own salt off the world's seed) and of a forest path's clearing where three paths meet (TrailClear: x, y, radius m, as RDWildTrailSegs28
 *  gives them; empty with rd.Trails28 0 as the job was asked), each eased over its edge. A pure function of the world and the point.
 *  OutNoise / OutTrail: each part */
float RDWildForestOpen28(const FRDWildWorld& W, double X, double Y, const TArray<FVector>& TrailClear, float* OutNoise = nullptr, float* OutTrail = nullptr);
/** (PR 11) an entry's share kept at that openness */
inline float RDWildForest28Keep(const FRDWLayers28::FEntry& E, float Open) { return FMath::Lerp(E.OpenOut, E.OpenIn, FMath::Clamp(Open, 0.f, 1.f)); }

struct FRDWFarms28;          // (PR 9, RDList28g.cpp: below)
/** (PR 15, RDList28m.cpp) which entries the PCG graphs lay, made on the game thread from the generator's WildPcgKinds28 / WildPcgGraphs28
 *  and the job's rules table (StampWildPcg28) and never changed after: By[biome][entry] 0 the C++ scatter's, k + 1 the graph of Kinds[k]
 *  (an entry of a kind with a graph, not a crop, with no neighbourhood rule (PR 3) and no debris (PR 11): those look past the chunk) */
struct FRDWPcgCover28
{
	TArray<TArray<uint8>> By;
	TArray<FString> Kinds;
	int32 Covered = 0, LeftNeigh = 0;
	const void* Table = nullptr;
	int32 Layers28 = 0, Graphs = 0;
};
struct FRDWPcgField28;
struct FRDWChunkData
{
	FIntPoint Coord = FIntPoint::ZeroValue;
	double ChunkM = 250.0, StepM = 2.0;
	int32 Nv = 0;
	/** a loaded town's section square here: the ground sinks under the town's own */
	bool bTownHole = false;
	FVector2D TownAt = FVector2D::ZeroVector;
	double TownHalfM = 252.0;
	/** (the list of 2026-12-17's PR 6, RDList29e.cpp) rd.EdgeBlend29 as the job was asked (WildTownHole, on the game thread): 1 the normals
	 *  of the ground outside the hole and on its rim from the land's own heights, not the sunk ones (the rim's normals had tilted ~30
	 *  degrees toward the sunk ground: a 2 m strip lit apart along the town's square, the line the band left, g29f); 0 as before */
	int32 Edge29Rim = 0;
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
	// (PR 14, RDList28l.cpp: Root28 each instance's ground colour at its root (linear RGB; empty: none, the entry not marked or rd.Blend28 0):
	// a component of their own too, with RDWildBlend28Floats custom floats)
	struct FInst
	{
		int32 Biome = 0, Foliage = 0; bool bNear = false; TArray<FTransform> X; float Cull28 = 0.f; bool bFar28 = false; TArray<float> Tint28;
		TArray<FVector3f> Root28;
		bool Own28() const { return Cull28 > 0.f || bFar28 || Tint28.Num() > 0 || Root28.Num() > 0; }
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
	/** (PR 11, RDList28i.cpp) rd.Forests28 as the job was asked (only with Layers28 on): 1 its Rules28 is the forests' table */
	int32 Forests28 = 0;
	/** (PR 6, RDList28d.cpp) rd.Ground28 as the job was asked (StampWildGround28, on the game thread): 0 (a job nobody stamped too: the
	 *  probe's) the ground's vertices as before the list; 1 the new layers and the field rows' crop carried to a field's edge. The world
	 *  samples the layers took beyond the chunk's own (the fresh water's lattice in its margin) and their time (ms) */
	int32 Ground28 = 0;
	int32 Ground28Samples = 0;
	double Ground28Ms = 0.0;
	/** (PR 14, RDList28l.cpp) rd.Blend28 as the job was asked (StampWildJob28, on the game thread): 0 (a job nobody stamped too: the probe's)
	 *  no root colour; 1 every marked entry's instances given the ground's colour at their root (FInst::Root28). How many, and the time (ms) */
	int32 Blend28 = 0;
	int32 Blend28Insts = 0;
	double Blend28Ms = 0.0;
	/** (PR 13, RDList28k.cpp) rd.Jungle28 as the job was asked (StampWildJob28, on the game thread): 0 (a job nobody stamped too: the
	 *  probe's) PR 4's jungle, its stand-ins laid and the dressing not; 1 the dressing laid and the stand-ins not (FRDWildFoliage::Jungle28) */
	int32 Jungle28 = 0;
	/** (PR 13) rd.Jungle28Density as the job was asked: the dressing's plants kept by a draw of their own (1 all of them; the cost's measure) */
	float Jungle28Density = 1.f;
	/** (the list of 2026-12-17's PR 13b, RDList29x.cpp) rd.Lava29 as the job was asked (StampWildJob28, whatever the layers' switch): 0 (a job
	 *  nobody stamped too: the probe's) the volcanoes as list 28 left them; 1 the burned land's entries laid and the green ones thinned */
	int32 Lava29 = 0;
	/** (the list of 2026-12-24, PR 4, RDList31c.cpp) rd.LavaLook31 as the job was asked (StampWildGround28, every job, a ground's alone too): 0 (a
	 *  job nobody stamped too) the lava as before; 1 the look, and what lava comes near the chunk (RDWildLava31Ground; null: none) */
	int32 LavaLook31 = 0;
	TSharedPtr<const struct FRDWLavaNear31, ESPMode::ThreadSafe> Lava31;
	/** (the list of 2026-12-24's PR 3, RDList31b.cpp) rd.Clump31 as the job was asked (StampWildJob28, whatever the layers' switch): 0 (a job
	 *  nobody stamped too: the probe's) the low plants laid as before; 1 the marked ones held to the drawn ground by their outline */
	int32 Clump31 = 0;
	/** (the list of 2026-12-28, PR 15, RDList34h.cpp) rd.Steppes34 as the job was asked (StampSteppes34, every job, a ground's alone too; 0: a job
	 *  nobody stamped, the probe's): Pools34 the steppes' pools in its ground and water, PoolsNear34 those near it (found as the job starts),
	 *  Steppes34 the appended plants laid, at Steppes34Density of them */
	int32 Pools34 = 0, Steppes34 = 0;
	float Steppes34Density = 1.f;
	TSharedPtr<const struct FRDWPoolsNear34, ESPMode::ThreadSafe> PoolsNear34;
	/** (PR 12, RDList28j.cpp) rd.Savannah28 as the job was asked (StampWildJob28; 0 with rd.WildLayers28 0): 0 (a job nobody stamped too)
	 *  no savannah-only entry laid and the table Layer28's; 1 the savannahs' entries laid and Rules28 rd.Savannah28's table */
	int32 Savannah28 = 0;
	/** (PR 9, RDList28g.cpp) rd.Farms28 as the job was asked (StampWildFarms28, on the game thread) and the farms' table it was given; 0
	 *  (or no table): the fields' crops in their rows as before the list, no plants at their edges. The crops laid by layout, the edges'
	 *  plants, and the time (ms) */
	int32 Farms28 = 0;
	TSharedPtr<const FRDWFarms28, ESPMode::ThreadSafe> FarmRules28;
	int32 Farms28Crops = 0, Farms28Edge = 0;
	double Farms28Ms = 0.0;
	/** (PR 10, RDList28h.cpp) the groups laid in this job (their sites and members) and their time (ms) */
	int32 Groups28Sites = 0, Groups28Members = 0;
	double Groups28Ms = 0.0;
	/** (PR 15, RDList28m.cpp) rd.WildPcg28 as the job was asked (StampWildPcg28, on the game thread): 0 (a job nobody stamped too: the
	 *  probe's) every entry by the C++ scatter; 1 the entries Pcg28Cover gives a graph skipped by the scatter (counted in Pcg28Skipped)
	 *  and the chunk's field kept for their graphs (Pcg28Field, taken by StartWildPcg28 once the chunk is made) */
	int32 Pcg28 = 0;
	TSharedPtr<const FRDWPcgCover28, ESPMode::ThreadSafe> Pcg28Cover;
	TSharedPtr<const FRDWPcgField28, ESPMode::ThreadSafe> Pcg28Field;
	int32 Pcg28Skipped = 0;
};

/** (PR 15) whether the job's PCG graphs lay the entry (the C++ scatter then passes it by) */
inline bool RDWildPcg28Covers(const FRDWChunkData& D, int32 Bi, int32 Fi)
{
	return D.Pcg28 != 0 && D.Pcg28Cover.IsValid() && D.Pcg28Cover->By.IsValidIndex(Bi) && D.Pcg28Cover->By[Bi].IsValidIndex(Fi) && D.Pcg28Cover->By[Bi][Fi] != 0;
}
/** (PR 15, RDList28m.cpp) the chunk's field for its graphs, on its worker, from what the scatter reads (the 2 m grid's samples, heights,
 *  normals, slopes and water mask; the clearings, trails and landmarks; the biomes present) */
void RDWildPcg28Field(const FRDWildWorld& W, FRDWChunkData& D, const TArray<FRDWSample>& S, const TArray<float>& Z, int32 Nb, const TArray<FVector>& FineN,
	const TArray<float>& FineSlope, const TArray<uint8>& Wet, const TArray<FVector4>& Clears, const TArray<FVector4>& TrSegs, const TArray<double>& TrHalf,
	const TArray<FVector>& TrClear, const TArray<FVector2D>& Lm, const TMap<int32, int32>& Present);
/** (PR 15) rd.WildPcg28 (0 by default: the C++ scatter; 1 the graphs of 977 pcg lay the entries they cover) */
int32 RDWildPcg28Switch();

/** (PR 13) whether a job with that rd.Jungle28 lays the entry: an entry of either side always, the dressing (1) only on, the stand-ins
 *  (2) only off. Every pass that scatters or counts the scattered (the chunk's loop, the neighbourhood's candidates and its trees) asks it */
inline bool RDWildJungle28Lays(const FRDWildFoliage& F, int32 Jungle28)
{
	return F.Jungle28 == 0 || (F.Jungle28 == 1) == (Jungle28 != 0);
}
/** (PR 13) rd.Jungle28 (1 by default; 0: the jungles as PR 4 left them: its stand-ins, no mist, shafts or jungle insects) */
int32 RDWildJungle28Switch();
/** (PR 13) rd.Jungle28Density (1; 0.05 to 1): the share of the dressing's plants laid */
float RDWildJungle28Density();
/** (PR 13, RDWildProbe's -Jungle28) the table without the PR: its dressing taken out, its stand-ins plain entries */
void RDWildJungle28OldTable(TArray<FRDWildBiome>& Table, int32& Dressed, int32& Standins);
/** (PR 13, RDWildProbe's -Jungle28) the jungle's chunks with the switch at 0 against the table without the PR, and at 1 its layers counted */
bool RDWildJungle28Probe(const FRDWildWorld& W, const FRDWildWorld& Wold, double X, double Y, double Half, double ChunkM, double StepM, float SteepDeg, FString& Out);
/** (PR 13) a dressing's plant thinned by rd.Jungle28Density (its own draw at its cell, so the same plants stay at every density over it) */
inline bool RDWildJungle28Thinned(const FRDWildFoliage& F, float Density, int32 Wx, int32 Wy, uint32 Hs)
{
	return F.Jungle28 == 1 && Density < 1.f && FRDWildWorld::Rand01(Wx, Wy, Hs + 0x2813u) > Density;
}
/** (the list of 2026-12-17's PR 13b, RDList29x.cpp) whether a job with that rd.Lava29 lays the entry: the burned land's (1) only on. Every
 *  pass that asks RDWildJungle28Lays asks it */
inline bool RDWildLava29Lays(const FRDWildFoliage& F, int32 Lava29)
{
	return F.Lava29 != 1 || Lava29 != 0;
}
/** (PR 13b) a volcanic biome's green plant (Lava29 2) thinned with rd.Lava29 on to its entry's Lava29Keep (its own draw at its cell) */
inline bool RDWildLava29Thinned(const FRDWildFoliage& F, int32 Lava29, int32 Wx, int32 Wy, uint32 Hs)
{
	return F.Lava29 == 2 && Lava29 != 0 && F.Lava29Keep < 1.f && FRDWildWorld::Rand01(Wx, Wy, Hs + 0x2914u) >= F.Lava29Keep;
}
/** (the list of 2026-12-28, PR 15, RDList34h.cpp) whether a job with that rd.Steppes34 lays the entry (the appended ones only on), and an appended
 *  plant thinned by rd.Steppes34Density (its own draw at its cell). Every pass that asks RDWildLava29Lays asks them */
inline bool RDWildSteppes34Lays(const FRDWildFoliage& F, int32 Steppes34) { return F.Steppes34 == 0 || Steppes34 != 0; }
inline bool RDWildSteppes34Thinned(const FRDWildFoliage& F, float Density, int32 Wx, int32 Wy, uint32 Hs)
{
	return F.Steppes34 != 0 && Density < 1.f && FRDWildWorld::Rand01(Wx, Wy, Hs + 0x3415u) > Density;
}

/** (the list of 2026-12-24's PR 3, RDList31b.cpp) rd.Clump31 (1 by default) */
int32 RDWildClump31Switch();
/** (its PR 3) a marked plant (FRDWildFoliage::bClump31) at Loc (cm from the chunk's corner), turned Rq, held to the ground the chunk draws (Z: Nb x Nb
 *  heights, one vertex of border round the chunk, StM metres apart): turned onto it when it lies along it, sunk until no edge hangs. False: it
 *  would be buried by more than half its height, not to be laid. No draw is taken; an unmarked plant is left as it is (true) */
bool RDWildClump31(const FRDWildFoliage& F, float Sc, const TArray<float>& Z, int32 Nb, double StM, FQuat& Rq, FVector& Loc);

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
/** (the list of 2026-12-17's PR 6, RDList29e.cpp) rd.EdgeBlend29 (1 by default) */
int32 RDEdgeBlend29Switch();
/** (PR 6) the new layers at a point from the world's functions: its sample, the distance to the nearest fresh water (m: a lake, a river,
 *  a pond, a marsh pool; FreshM capped at the search's reach) */
FRDWGroundLayers28 RDWildGround28Weights(const FRDWildWorld& W, const FRDWSample& Q, double X, double Y, float FreshM);
/** (PR 6) every vertex's layers of a chunk's 2 m grid (Nv x Nv, its samples S with their border of one), on its worker */
void RDWildGround28Chunk(const FRDWildWorld& W, FRDWChunkData& D, const TArray<FRDWSample>& S, TArray<FRDWGroundLayers28>& Out);
/** (PR 14's test, RDList28d.cpp) the layers at one point of the world as a chunk's vertex there takes them (its sample Q; the fresh water's
 *  lattice asked of the world) */
FRDWGroundLayers28 RDWildGround28At(const FRDWildWorld& W, const FRDWSample& Q, double X, double Y);
/** (PR 14, RDList28l.cpp) rd.Blend28 (1 by default; 0: no root colour stored, the wilds as before) */
int32 RDWildBlend28Switch();
/** (PR 14) the custom floats of a component of marked instances: [0] PR 2's tint, [1..3] the root's colour, [4] the blend's strength */
constexpr int32 RDWildBlend28Floats = 5;
/** (PR 14) a point (m, the chunk's frame) on the 2 m grid: its quad's corner (clamped inside) and the shares across it, as the plants' height */
void RDWildBlend28Cell(double Lx, double Ly, double St, int32 Nv, int32& I0, int32& J0, float& Fx, float& Fy);
/** (PR 14) a value of the quad's corners (A (i, j), B (i+1, j), C (i, j+1), E (i+1, j+1)) on the drawn triangle under (Fx, Fy) */
FLinearColor RDWildBlend28Tri(const FLinearColor& A, const FLinearColor& B, const FLinearColor& C, const FLinearColor& E, float Fx, float Fy);
/** (PR 14) every marked entry's instances given the ground's colour at their root, from the chunk's 2 m grid's vertex colours (FineC,
 *  Nv x Nv, RDWildGroundVertex's), on its worker after the scatter */
void RDWildBlend28Chunk(const FRDWildWorld& W, FRDWChunkData& D, const TArray<FLinearColor>& FineC);
/** (PR 14's test) a chunk's vertex (I, J) of the 2 m grid computed again from the world's functions, as RDWildComputeChunk computes it (the
 *  loaded towns' sunk ground aside) */
FLinearColor RDWildBlend28VertexAt(const FRDWildWorld& W, double X0, double Y0, int32 I, int32 J, double St, bool bGround28);
/** (PR 6's test, RDList28d.cpp) a layer's edge near a point ("1|on x|on y|off x|off y|on|off|cells" or "0|..."), a point well on it, and
 *  RDWildProbe's -Ground28Find: both, with why the points off it were refused and the jungles' share round the point */
FString RDWildGround28Find(const FRDWildWorld& W, int32 Layer, double X, double Y, double RadiusM);
FString RDWildGround28FindOn(const FRDWildWorld& W, int32 Layer, double X, double Y);
void RDWildGround28FindProbe(const FRDWildWorld& W, int32 Layer, double X, double Y, double RadiusM, FString& Out);
/** RDWildProbe's -Layers28 (RDList28a.cpp): each biome asked, at a point of it, its square's chunks computed with the switch off, on
 *  with the rules cleared and on with the table's rules; the rules' statistics as lines into Out */
bool RDWildLayers28Probe(const FRDWildWorld& W, const TArray<FRDWildBiome>& Biomes, const TArray<FString>& Want, double X, double Y, double Half, double ChunkM, double StepM, FString& Out, int32 Trails28,
	uint32 Gates28 = 0, const TArray<FRDWildGroup28>* Groups28 = nullptr, bool bForests28 = false);
/** RDWildProbe's -Trails28 (RDList28c.cpp): each trail biome's square (Half m round the region's site nearest (X, Y)): its trails by kind,
 *  their share of the biome's ground, and what they cross (fields, roads, water, terraces, yards: each should be 0), as lines into Out */
bool RDWildTrails28Probe(const FRDWildWorld& W, const TArray<FString>& Want, double X, double Y, double Half, FString& Out);
/** RDWildProbe's -Savannah28 (RDList28j.cpp): a savannah square (Half m round its first point from (X, Y)) computed with rd.Savannah28 0 on the
 *  level's table and on the table without PR 12's entries and rules (the same instances: "off|"), with 1 and with 1 in the reverse order
 *  ("order|"), and the acacias' spacing and ground, the shrubs' and rocks' distance to the trees and trails against a random scatter's, the
 *  grasses' count and spread, as lines into Out. W0 is the world made from the table without PR 12's entries */
bool RDWildSavannah28Probe(const FRDWildWorld& W, const FRDWildWorld& W0, const TArray<FRDWildBiome>& Biomes, const TArray<FRDWildBiome>& Biomes0, double X, double Y, double Half, double ChunkM, double StepM, FString& Out);
/** (PR 12) a biome table without PR 12: the savannah-only entries taken out and every SavannahLayer28 left unused (the level before 977 savannah) */
TArray<FRDWildBiome> RDWildSavannah28Strip(const TArray<FRDWildBiome>& Biomes);
