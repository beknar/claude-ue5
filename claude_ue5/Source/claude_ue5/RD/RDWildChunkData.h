// What a worker thread computes for one wilderness chunk (RDWildChunk.cpp) and the game thread makes into an ARDWildChunk.
#pragma once

#include "CoreMinimal.h"
#include "Containers/Queue.h"
#include "Async/Future.h"
#include "RD/RDWild.h"
#include "ProceduralMeshComponent.h"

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
	};
	TArray<TArray<FEntry>> By;          // [biome][entry], as WildBiomes
	int32 Rules = 0;                    // entries with a rule
	int32 Version = 0;
};
/** a rule's factors at a point: the share kept (noise x height x slope), each part, the scale's multiplier and the colour's shift */
struct FRDWLayer28Eval { float Keep = 1.f, Noise = 1.f, Height = 1.f, Slope = 1.f, Scale = 1.f, Tint = 0.f; };
FRDWLayer28Eval RDWildLayer28Eval(const FRDWildLayer28& L, uint32 Salt, double Xm, double Ym, float Hm, float SlopeDeg);
/** the table from a biome list (game thread: it reads the meshes' paths) */
TSharedPtr<const FRDWLayers28, ESPMode::ThreadSafe> RDWildLayers28Build(const TArray<FRDWildBiome>& Biomes, int32 Version = 0);
/** rd.WildLayers28 (1 by default; 0: the rules ignored and the scatter's hash the entry's index, the wilds as before the list) */
int32 RDWildLayers28Switch();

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
};

/** what the worker threads hand back, and the world's making (shared: the tasks outlive nothing they point at) */
struct FRDWStream
{
	TQueue<TSharedPtr<FRDWChunkData, ESPMode::ThreadSafe>, EQueueMode::Mpsc> Done;
	TFuture<void> Init;
};

void RDWildComputeChunk(const FRDWildWorld& W, FRDWChunkData& D);
/** RDWildProbe's -Layers28 (RDList28a.cpp): each biome asked, at a point of it, its square's chunks computed with the switch off, on
 *  with the rules cleared and on with the table's rules; the rules' statistics as lines into Out */
bool RDWildLayers28Probe(const FRDWildWorld& W, const TArray<FRDWildBiome>& Biomes, const TArray<FString>& Want, double X, double Y, double Half, double ChunkM, double StepM, FString& Out);
