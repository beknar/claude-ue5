// The user's list of 2026-12-14 (docs/improvements28.txt; the plan docs/improvements28_plan.md), PR 15: PCG at run time (RDList28m.cpp).
// A chunk's plants of the layer kinds that have a graph (977 pcg: one PCG graph a kind, PCG_W28_<kind>) laid by PCG instead of the C++
// scatter, with rd.WildPcg28 1: the chunk's worker samples the world as before and keeps what the scatter reads (the chunk's 2 m grid:
// its biomes, heights, slopes, normals, water and the masks; its clearings, trails and landmarks) in an immutable field; the chunk's
// UPCGComponent (one a kind, GenerateOnDemand) runs the kind's graph: its points node (thread-safe, cacheable by the chunk's key) decides
// every candidate cell by the entry's rules on that field, its spawner (the game thread, in slices) hands the points back to the chunk's
// own instanced components and the near set. An entry with a neighbourhood rule (PR 3) or the forests' debris (PR 11) is left to the
// C++ scatter: their rules look past the chunk (a margin of candidates decided by FRDWScatter28), which the field does not hold.
#pragma once

#include "CoreMinimal.h"
#include "PCGSettings.h"
#include "PCGElement.h"
#include "PCGContext.h"
#include "PCGComponent.h"
#include "RD/RDWild.h"
#include "RD/RDWildChunkData.h"
#include <atomic>
#include "RDList28m.generated.h"

class ARDDungeonGenerator;
class ARDWildChunk;
class UHierarchicalInstancedStaticMeshComponent;
class UStaticMesh;

/** one vertex of a chunk's 2 m grid as the scatter reads it (FRDWSample's fields the rules ask) */
struct FRDWPcgCell28
{
	float W1 = 1.f, Canopy = 0.f, Road = 0.f, Terrace = 0.f, Snow = 0.f, Field = 0.f, Water = -1e9f;
	int32 Biome = 0, Biome2 = 0, WaterKind = 0;
	uint8 FarmKind = 0;
};

/** what a chunk's worker keeps for its graphs (RDWildPcg28Field, RDWildChunk.cpp): never changed after it is made, read by the points
 *  node on PCG's workers. Positions are the chunk's own (metres from its -X / -Y corner, cm up) as the C++ scatter's */
struct FRDWPcgField28
{
	FIntPoint Coord = FIntPoint::ZeroValue;
	double X0 = 0.0, Y0 = 0.0, Cm = 250.0, St = 2.0;
	int32 Nv = 0;
	TArray<FRDWPcgCell28> Cells;          // Nv x Nv
	TArray<float> Z;                      // Nv x Nv (cm; a loaded town's hole sunk, as the chunk's ground)
	TArray<FVector> FineN;                // Nv x Nv
	TArray<float> FineSlope;              // Nv x Nv (degrees)
	TArray<uint8> Wet;                    // Nv x Nv (within ~10 m of water)
	TArray<FVector4> Clears;              // the scenery's clearings (x, y, half size, yaw)
	TArray<FVector4> TrSegs; TArray<double> TrHalf; TArray<FVector> TrClear;          // PR 5's trails (as the chunk took them)
	TArray<FVector2D> Lm;                 // PR 10's landmarks' sites
	TArray<int32> Present;                // the biomes present in the chunk
	// (the job's stamps, as the C++ scatter reads them)
	int32 Layers28 = 0, Jungle28 = 0, Savannah28 = 0, Forests28 = 0, Trails28 = 0;
	int32 Lava29 = 0;          // (the list of 2026-12-17's PR 13b: rd.Lava29 as the job was asked)
	TSharedPtr<const struct FRDWLavaNear31, ESPMode::ThreadSafe> Lava31;          // (the list of 2026-12-24, PR 4: the lava near the chunk with its look on)
	int32 Clump31 = 0;         // (the list of 2026-12-24's PR 3: rd.Clump31 as the job was asked)
	TArray<float> Zb31;        // (its PR 3: with it on, the heights with their border, (Nv + 2) x (Nv + 2), as the C++ scatter's)
	float Jungle28Density = 1.f;
	bool bTownHole = false;
	FVector2D TownAt = FVector2D::ZeroVector;
	double TownHalfM = 252.0;
	TSharedPtr<const FRDWLayers28, ESPMode::ThreadSafe> Rules28;
	TSharedPtr<const FRDWPcgCover28, ESPMode::ThreadSafe> Cover;
	/** the key of the chunk's points for PCG's cache: its place, the world's seed and every stamp above (not the job's ticket: a chunk made
	 *  again with the same stamps has the same plants) */
	uint32 Key = 0;
};

/** a plant the points node decided: its transform in the chunk's frame (cm), its entry, its far form, its colour's shift, its share kept */
struct FRDWPcgPoint28
{
	FTransform Xf;
	int32 Biome = 0, Foliage = 0;
	bool bFar = false;
	float Tint = 0.f, Keep = 1.f;
};

/** one kind's generation for one chunk (the game thread's; the points node writes only the atomics) */
struct FRDWPcgJob28
{
	TSharedPtr<const FRDWildWorld, ESPMode::ThreadSafe> W;
	TSharedPtr<const FRDWPcgField28, ESPMode::ThreadSafe> Field;
	TWeakObjectPtr<ARDDungeonGenerator> Gen;
	TWeakObjectPtr<ARDWildChunk> Chunk;
	TWeakObjectPtr<UPCGComponent> Comp;
	FIntPoint Coord = FIntPoint::ZeroValue;
	int32 Slot = 0, Ticket = 0;
	FString Kind;
	/** 0 queued, 1 generating, 2 laying (the fallback's points), 3 done, 4 dropped (its chunk gone) */
	int32 State = 0;
	double Asked = 0.0, Started = 0.0;
	FString Fallback;          // why the graph's points were not used ("" none)
	// (the points node, on a worker)
	std::atomic<int32> Points{ -1 }, Cands{ 0 };
	std::atomic<int64> PointsUs{ 0 };
	// (the spawner: the plants grouped as the chunk's own entries (Hold's Inst), laid in slices from GroupAt / InstAt)
	TSharedPtr<FRDWChunkData, ESPMode::ThreadSafe> Hold;
	bool bGrouped = false, bSpawned = false, bFallbackRunning = false;
	// (the fallback's points, made on the thread pool when the graph failed before it gave any: Hold written, then the flag)
	TSharedPtr<FRDWChunkData, ESPMode::ThreadSafe> FallbackHold;
	std::atomic<bool> bFallbackReady{ false };
	int32 GroupAt = 0, InstAt = 0, Laid = 0, Slices = 0;
	double SliceMsMax = 0.0, SpawnMs = 0.0;
	TMap<TPair<UStaticMesh*, int32>, UHierarchicalInstancedStaticMeshComponent*> Comps;          // (the chunk's set's components this job made)
};

/** the job a PCG component runs (the points node's and the spawner's way to their chunk); null when none */
TSharedPtr<FRDWPcgJob28, ESPMode::ThreadSafe> RDWildPcg28JobOf(const UObject* Source);
/** the plants of the covered entries of one kind slot on a chunk's field: the C++ scatter's rules (RDWildChunk.cpp's loop, its branch
 *  without a neighbourhood rule), the same candidates, draws and placement. Any thread. Returns the candidates tried */
int32 RDWildPcg28Scatter(const FRDWildWorld& W, const FRDWPcgField28& Fd, int32 Slot, TArray<FRDWPcgPoint28>& Out);
/** the points (transforms in the chunk's frame) grouped as the chunk's FInst records (each entry's own cull, far form and colour as the
 *  C++ scatter gives them) */
void RDWildPcg28Group(const FRDWildWorld& W, const FRDWPcgField28& Fd, const TArray<FRDWPcgPoint28>& Pts, TArray<FRDWChunkData::FInst>& Out);
/** the cover of the entries of the given kinds (a kind's slot + 1 for an entry the graphs lay) for a rules' table (null: no rules) */
TSharedPtr<const FRDWPcgCover28, ESPMode::ThreadSafe> RDWildPcg28MakeCover(const TArray<FRDWildBiome>& Biomes, const TArray<FString>& Kinds, const TArray<bool>& HasGraph,
	const FRDWLayers28* Rules, int32 Layers28);

// ================================================================================================ the nodes
/** the chunk's candidates decided by its entries' rules: no input; one point a plant (its transform in the world, Color = (biome, entry,
 *  far 0/1, colour shift), Density its share kept). Thread-safe and cacheable (the chunk's key in its CRC) */
UCLASS(BlueprintType, ClassGroup = (Procedural))
class CLAUDE_UE5_API URDWildPcgPoints28Settings : public UPCGSettings
{
	GENERATED_BODY()
public:
#if WITH_EDITOR
	virtual FName GetDefaultNodeName() const override { return FName(TEXT("RDWildPoints28")); }
	virtual FText GetDefaultNodeTitle() const override { return FText::FromString(TEXT("RD Wild Points 28")); }
	virtual EPCGSettingsType GetType() const override { return EPCGSettingsType::Spatial; }
#endif
	/** the layer kind ("grass", "flower", "bush", "tree", "rock", ...): the entries of that kind the chunk's cover gives PCG */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings) FString Kind;
protected:
	virtual TArray<FPCGPinProperties> InputPinProperties() const override;
	virtual TArray<FPCGPinProperties> OutputPinProperties() const override;
	virtual FPCGElementPtr CreateElement() const override;
};

class FRDWildPcgPoints28Element : public IPCGElement
{
public:
	virtual bool CanExecuteOnlyOnMainThread(FPCGContext* Context) const override { return false; }
	virtual bool IsCacheable(const UPCGSettings* InSettings) const override { return true; }
	virtual void GetDependenciesCrc(const FPCGGetDependenciesCrcParams& InParams, FPCGCrc& OutCrc) const override;
protected:
	virtual bool ExecuteInternal(FPCGContext* Context) const override;
};

/** the points handed back to the chunk: its instanced components (the near set's entries into its kept data, laid now if she is near),
 *  on the game thread, up to rd.WildPcg28SliceMs a call (PCG calls it again while it returns false) */
UCLASS(BlueprintType, ClassGroup = (Procedural))
class CLAUDE_UE5_API URDWildPcgSpawn28Settings : public UPCGSettings
{
	GENERATED_BODY()
public:
#if WITH_EDITOR
	virtual FName GetDefaultNodeName() const override { return FName(TEXT("RDWildSpawn28")); }
	virtual FText GetDefaultNodeTitle() const override { return FText::FromString(TEXT("RD Wild Spawn 28")); }
	virtual EPCGSettingsType GetType() const override { return EPCGSettingsType::Spawner; }
#endif
	virtual bool CanCullTaskIfUnwired() const override { return false; }
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings) FString Kind;
protected:
	virtual TArray<FPCGPinProperties> InputPinProperties() const override;
	virtual TArray<FPCGPinProperties> OutputPinProperties() const override;
	virtual FPCGElementPtr CreateElement() const override;
};

struct FRDWildPcgSpawn28Context : public FPCGContext
{
	bool bGathered = false;
	int32 Calls = 0;
};

class FRDWildPcgSpawn28Element : public IPCGElementWithCustomContext<FRDWildPcgSpawn28Context>
{
public:
	virtual bool CanExecuteOnlyOnMainThread(FPCGContext* Context) const override { return true; }
	virtual bool IsCacheable(const UPCGSettings* InSettings) const override { return false; }
protected:
	virtual bool ExecuteInternal(FPCGContext* Context) const override;
};
