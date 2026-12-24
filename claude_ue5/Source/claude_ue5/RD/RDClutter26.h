// The user's list of 2026-12-09 (docs/improvements26.txt, "organic clutter"; the plan docs/improvements26_plan.md), PR 5: the clutter's
// foundations, the tools PRs 6 to 9 lay the docks', the squares', the streets' and the wear's clutter with. RDClutter26.cpp.
//   "Use these unreal engine features: PCG Framework to scatter crates, barrels, ropes, sacks, posts, and debris with rules (density falloff
//   near water, avoid walkable paths, cluster near stalls, random rotation/scale). Foliage Mode + Instanced Static Meshes (ISM/HISM) to paint
//   or procedurally place thousands of small props with per-instance variation. Chaos Physics / Simulate + Freeze to drop piles of
//   crates/barrels and let them settle naturally, then convert to static. Decals + Vertex Painting / Layered Materials for dirt paths, wet
//   patches, wear on wood, moss, water stains, footprints. ... Niagara for chimney smoke, dust, flies, subtle cloth/rope movement."
//   - ARDClutter26: one light actor a town's section (made by the generator's town tick once the section is built, gone with it, as list 24's
//     ARDSquareLife24). It gathers the town's zones as points with attributes (FRDClutterPoint26: a dock's edge, a wall's foot, a stall's
//     surround, a doorway, an alley, a house's facade, a window, the square), and lays the rule table's kinds (the generator's ClutterKinds26,
//     written by 975 level from SourceArt/list26/clutter26.json) through one of two back-ends behind rd.ClutterPcg26:
//       1 PCG at run time: a UPCGComponent on the actor runs the kind's graph (975 pcg: the zone's points (URDClutterPoints26Settings, our node
//         that hands the kind's points to PCG with their attributes), attribute noise on the density, the density filter, self-pruning, the
//         turn and scale jitter, our spawn node (URDClutterSpawn26Settings) that lays what is left), seeded from the town's hash;
//       0 the same rules in C++ (the same points and density, the same keep test, pruning and jitter): the default, PCG having measured
//         too slow for a frame (884 clutter26: the gate's rule, PCG behind the switch until a run shows it under 50 ms a frame).
//     Both lay through one door (LayKind): the hard rules asked again (ARDSection::Clutter26Why: off the walked lanes, the doors, the stands
//     and their fronts, the spots, posts and places of work, the ramps), apart from what is laid, clear of what the world has built there, kept
//     by the Crowd line's share (list 24's ClutterShare24) by a hash of its own, into HISMs (a component per piece per town) with four floats of
//     per-instance custom data (0 the tint's blend, 1 its brightness, 2 the wear, 3 the wetness) that MF_Clutter26 reads.
//   - Piles settled by Chaos: ARDPileSettle26 drops a design's pieces with physics on a floor far over her in the play world, waits until they
//     sleep, and writes their settled places to SourceArt/list26/piles26.json; the game lays a pile as static instances (LayPile).
//   - Decals (AddDecal: deferred decals of 975 decals' materials), the ground's fourth channel (AddGroundPaint: M_IV_Ground26's B, mud and
//     wetness, written into the town ground's vertex colours), effects (AddFx: the generator's Effects, tied to a thing), each drawn within
//     40 m only, the effects capped (rd.ClutterFx26), the decals capped (rd.ClutterDecals26).
//   - No hash of the plan's or the section's streams: every draw is a hash of the town's seed and name (list 24's rule), so the saved build,
//     its containers and its people stay where they were.
// The API PRs 6 to 9 use: AddZone / AddZoneSegment / AddZonePoints, RunKind, LayKind, LayPile, AddDecal, AddGroundPaint, AddFx, Why, and a
// layer registered with FRDClutterLayer26 (a file's static: its name, its order, its function), run when the town's clutter is laid.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RDClutter26.generated.h"

class ARDDungeonGenerator;
class ARDSection;
class UHierarchicalInstancedStaticMeshComponent;
class UDecalComponent;
class UNiagaraComponent;
class UStaticMeshComponent;
class UPCGComponent;
class UPCGGraph;
class UMaterialInterface;
class USceneComponent;
class UPhysicalMaterial;

/** where clutter goes: the kinds of zone the town is read as */
UENUM(BlueprintType)
enum class ERDClutterZone26 : uint8
{
	/** a quay's or a pier's edge over the harbour's water */
	DockEdge,
	/** the foot of a building's wall on the open ground (not its door's side) */
	WallFoot,
	/** behind and beside a square's stand (never its front or its queue) */
	StallSurround,
	/** either side of a building's door, outside it */
	Doorway,
	/** open ground between two buildings a tile apart */
	Alley,
	/** the foot of a building's wall on its door's side */
	Facade,
	/** under a window, on the wall (window boxes) */
	Window,
	/** the square's open ground */
	Square,
	/** a zone a layer made of its own */
	Ground,
	Count UMETA(Hidden)
};
const TCHAR* RDClutterZoneName26(ERDClutterZone26 Z);
ERDClutterZone26 RDClutterZoneByName26(const FString& Name);

/** a point of a zone: where, its way out (from the wall, the stand, the water), the surface's normal, its zone and building, and what the rules
 *  read (cm): the harbour's water, the nearest walked lane's core, the nearest stand, the nearest door; the building's kind (255 none) */
struct FRDClutterPoint26
{
	FVector At = FVector::ZeroVector;
	FVector Out = FVector::ForwardVector;
	FVector Normal = FVector::UpVector;
	ERDClutterZone26 Zone = ERDClutterZone26::Ground;
	int32 Bld = -1;
	uint8 BldKind = 255;
	float DWater = 1e5f, DPath = 1e5f, DStall = 1e5f, DDoor = 1e5f;
	/** a hash of where it is (its draws), set when it is added */
	uint32 Hash = 0;
};

/** a kind of clutter: the rules one PCG graph (975 pcg) and the C++ back-end both read. Distances in cm. */
USTRUCT(BlueprintType)
struct FRDClutterKind26
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") FName Name;
	/** the zones it is laid in (ERDClutterZone26 names) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") TArray<FName> Zones;
	/** its pieces (the generator's table: "Town.Clutter26.<name>"), one drawn a place by a hash */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") TArray<FName> Pieces;
	/** 0 any town, 1 the medieval cities only, 2 Heaven only */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") uint8 Era = 1;
	/** the towns it is laid in (empty: all of its era) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") TArray<FString> Towns;
	/** the building kinds a wall, facade, doorway or window point must belong to (RDTownKindName; empty: any) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") TArray<FString> BldKinds;
	/** a point's density before the falloffs (0 to 1), and the least density times a draw kept (PCG's density filter's lower bound) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") float Density = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") float Threshold = 0.3f;
	/** the water's falloff: the density times WaterBoost at the water's edge, easing to x1 at WaterNear (a boost under 1 thins near water) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") float WaterNear = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") float WaterBoost = 1.f;
	/** the walked lanes: none within PathClear of a lane's core (a hard rule), the density eased in over PathSoft beyond it */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") float PathClear = 60.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") float PathSoft = 150.f;
	/** clustering: the density times StallBoost at a stand, easing to x1 at StallNear; the same round the doors */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") float StallNear = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") float StallBoost = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") float DoorNear = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") float DoorBoost = 1.f;
	/** its footprint's radius at scale 1, the least distance between two of it (self-pruning), the gap kept to any other piece */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") float Radius = 35.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") float Prune = 100.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") float Gap = 10.f;
	/** its scale's range, its turn's jitter either way (degrees; 180 any turn), facing out of its zone or not, how far off the wall's line */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") FVector2D Scale = FVector2D(0.9f, 1.1f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") float YawJitter = 25.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") bool bFaceOut = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") float WallOffset = 12.f;
	/** height over the ground (a window box under its window: the zone point's own height is kept when bOnWall) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") bool bOnWall = false;
	/** the per-instance data's ranges: the tint's blend (0 warm, 1 cool), its brightness, the wear; wet within WetNear of the water, WetBase elsewhere */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") FVector2D Tint = FVector2D(0.f, 1.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") FVector2D Bright = FVector2D(0.85f, 1.1f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") FVector2D Wear = FVector2D(0.1f, 0.6f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") float WetNear = 500.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") float WetBase = 0.f;
	/** small: culled from 25 m and no shadow (else 60 m and a shadow); solid: it collides and its footprint goes into the town's; flat: lies on
	 *  the ground (a walkable thing: a road's tile is allowed outside the lanes' cores) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") bool bSmall = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") bool bSolid = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") bool bFlat = false;
	/** the most laid a town (0 no limit) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") int32 Max = 0;
	/** a place now and then a settled pile in its stead (ClutterPiles26's ids, or a prefix ending '*'), at PileChance */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") TArray<FName> Piles;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") float PileChance = 0.f;
	/** an effect over it (ClutterFx26's) at FxChance; a decal under it (ClutterDecals26's) at DecalChance */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") FName Fx;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") float FxChance = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") FName Decal;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") float DecalChance = 0.f;
	/** the ground's mud and wetness (M_IV_Ground26's B) painted round it: its radius (cm; 0 none) and strength (0 to 1) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") float Paint = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") float PaintStrength = 0.8f;
	/** laid by PR 5's own sample in the square (rd.ClutterSample26 1, the test) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") bool bSample = false;
	/** its PCG graph (975 pcg; a hard reference, so the cook takes it) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") TObjectPtr<UPCGGraph> Graph = nullptr;
};

/** a pile settled by Chaos (975 piles' designs, settled by ARDPileSettle26 into piles26.json, written here by 975 level): its pieces in the
 *  pile's frame (the pile's middle on the ground, z 0 the ground), each piece's transform its piece frame (the piece's Adjust before it) */
USTRUCT(BlueprintType)
struct FRDClutterPile26
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") FName Id;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") FName Kind;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") TArray<FName> Pieces;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") TArray<FTransform> Xf;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") float Radius = 100.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") float Height = 100.f;
};

/** a decal kind (975 decals): its material (a deferred decal, Substrate's grey transmittance), its size's range (cm across), the depth it
 *  projects through, on a wall (projected along the wall's normal) or on the ground */
USTRUCT(BlueprintType)
struct FRDClutterDecal26
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") FName Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") TObjectPtr<UMaterialInterface> Material = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") FVector2D Size = FVector2D(150.f, 300.f);
	/** its length over its width (a path, a rut: longer than wide) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") float Aspect = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") float Depth = 60.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") bool bWall = false;
};

/** an effect kind (975 fx): the generator's Effects entry it plays, its scale, its place over the thing it is tied to */
USTRUCT(BlueprintType)
struct FRDClutterFx26
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") FName Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") FName Effect;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") float Scale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") FVector Offset = FVector::ZeroVector;
	/** by day only (dust), at night only, or always (0) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") uint8 When = 0;
};

/** what was laid (tests): its kind, piece (or "pile:<id>"), where, turn, footprint radius, whether it collides, the back-end (0 C++, 1 PCG, 2
 *  a layer's own), its custom data */
struct FRDClutterLaid26
{
	FName Kind; FName Piece;
	FVector At = FVector::ZeroVector; float Yaw = 0.f; float R = 0.f; float Top = 0.f;
	bool bSolid = false; bool bSmall = false; uint8 Backend = 2; FVector4f Data = FVector4f(0.5f, 1.f, 0.f, 0.f);
	ERDClutterZone26 Zone = ERDClutterZone26::Ground;
};

/** a place a kind is laid with, after the rules' selection: its transform (piece frame: Adjust is applied after), its hash, its water's distance */
struct FRDClutterLayIn26
{
	FTransform Xf; uint32 Hash = 0; float DWater = 1e5f; ERDClutterZone26 Zone = ERDClutterZone26::Ground; int32 Bld = -1;
};

class ARDClutter26;
/** a layer of clutter (PRs 6 to 9): registered by a static in its own file, run in its order when the town's clutter is laid */
struct CLAUDE_UE5_API FRDClutterLayer26
{
	typedef void (*FFn)(ARDClutter26& C);
	/** (2026-12-23) a layer that can stop: laid on from where it was until Deadline (FPlatformTime::Seconds); bFirst begins it; true when it is
	 *  laid to the end. A layer without one is laid by Fn in one frame */
	typedef bool (*FStepFn)(ARDClutter26& C, double Deadline, bool bFirst);
	const TCHAR* Name; int32 Order; FFn Fn; FStepFn StepFn;
	FRDClutterLayer26(const TCHAR* InName, int32 InOrder, FFn InFn, FStepFn InStep = nullptr);
	static TArray<FRDClutterLayer26*>& All();
};

/** rd.Clutter26 (the master switch), rd.ClutterPcg26 (the back-end), rd.ClutterSample26 (PR 5's sample in the square) */
bool RDClutter26On();
/** the list of 2026-12-24 (RDList31a.cpp): a pile's whole circle asked for the harbour's water */
bool RDPileFoot31On();
bool RDClutterPcg26On();
bool RDClutterSample26On();

UCLASS()
class CLAUDE_UE5_API ARDClutter26 : public AActor
{
	GENERATED_BODY()
public:
	ARDClutter26();
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	/** made for a town's section with the town's hash; gathers the zones and lays the layers (Build) */
	void Init(ARDDungeonGenerator* InGen, ARDSection* InSection, uint32 InSeed);
	/** a frame, stepped by the generator's town tick: the PCG queue, the effects' and decals' distances */
	void Step(float Dt);
	/** every registered layer in order, and PR 5's sample while rd.ClutterSample26: the whole of it now */
	void Build();
	/** (2026-12-23) the same begun, and laid on a slice a frame (Step) until rd.ClutterSliceMs31 is spent; FinishBuild31 lays what is left now */
	void StartBuild31();
	bool StepBuild31(double Deadline);
	void FinishBuild31();
	int32 KeyNow31() const;
	struct FBuild31
	{
		bool bOn = false; int32 Stage = 0, NextPoint = 0, Layer = 0, Frames = 0; bool bLayerFirst = true;
		TArray<FRDClutterPoint26> Own; TArray<FRDClutterLayer26*> Ls;
		double GatherMs = 0.0, ZonesMs = 0.0, LayerMs = 0.0, Ms = 0.0, Longest = 0.0, Started = 0.0; FString LayersMs, LongestAt;
	};
	FBuild31 Bld31;
	/** the last build's milliseconds, its frames and the longest of them (Lines' "build31|") */
	FString BuildLine31;
	/** everything laid taken away (its footprints out of the town's, the ground's paint undone) */
	void ClearAll();

	TWeakObjectPtr<ARDDungeonGenerator> Gen;
	TWeakObjectPtr<ARDSection> Section;
	uint32 TownSeed = 0;
	bool bModern = false;
	FString TownName;
	/** what it was laid with (the Crowd line, the switches): laid again when one changes */
	int32 LaidKey = -1;

	// ---- the zones
	TArray<FRDClutterPoint26> Points;
	/** the town's own zones (ARDSection::Clutter26Zones); how many */
	int32 GatherZones();
	/** a layer's zone: points of its own, a segment (a point every Step cm, Out its way out), or points with their ways out */
	int32 AddZone(ERDClutterZone26 Zone, const TArray<FRDClutterPoint26>& Pts);
	int32 AddZoneSegment(ERDClutterZone26 Zone, const FVector& A, const FVector& B, const FVector& Out, int32 Bld = -1, float Step = 50.f);
	int32 AddZonePoints(ERDClutterZone26 Zone, const TArray<FVector>& At, const TArray<FVector>& Out, int32 Bld = -1);
	/** a point's attributes read from the town (its distances, its building's kind, its hash) */
	void PointAttrs(FRDClutterPoint26& P) const;

	// ---- the rules
	const FRDClutterKind26* FindKind(FName Kind) const;
	bool KindHere(const FRDClutterKind26& K) const;
	/** a kind's zones as a mask (bit per ERDClutterZone26) */
	static uint32 ZoneMask(const FRDClutterKind26& K);
	/** whether a point is the kind's (its zone in the mask, its building's kind, off the lanes' cores by PathClear) */
	bool PointFor(const FRDClutterKind26& K, const FRDClutterPoint26& P, uint32 Mask) const;
	/** a point's density for a kind: the base, the water's falloff, the lanes' ease, the stands' and doors' clustering (0 to 1) */
	float PointDensity(const FRDClutterKind26& K, const FRDClutterPoint26& P) const;
	/** where a kind stands at a point before its jitter (off the wall by WallOffset and its radius, on the ground unless bOnWall) */
	FTransform PointXf(const FRDClutterKind26& K, const FRDClutterPoint26& P) const;
	/** a kind laid over its zones (Mask 0: the kind's own; Max -1: its own), by the back-end asked (-1 rd.ClutterPcg26, 0 C++, 1 PCG); the
	 *  instances laid now (C++) or 0 (PCG: queued, laid when its graph has run; a failed graph is laid by C++) */
	int32 RunKind(FName Kind, int32 Backend = -1, uint32 Mask = 0, int32 Max = -1);
	/** the C++ back-end: the points, density x draw >= threshold, pruned, turned and scaled, laid */
	int32 RunCpp(const FRDClutterKind26& K, uint32 Mask, int32 Max);
	/** the one door both back-ends lay through: the hard rules, apart, clear, the share; a pile, a decal or an effect now and then */
	int32 LayKind(const FRDClutterKind26& K, const TArray<FRDClutterLayIn26>& In, uint8 Backend, int32 Max);
	/** one instance of a piece (its Adjust applied) with its data; its record; -1 refused (no piece, a bad transform) */
	int32 LayInstance(FName Piece, const FTransform& Xf, const FVector4f& Data, const FRDClutterLaid26& Rec);
	/** a settled pile (ClutterPiles26) at a transform on the ground; its pieces' count (0: no design) */
	int32 LayPile(FName Design, const FTransform& At, const FVector4f& Data, FName Kind = NAME_None, ERDClutterZone26 Zone = ERDClutterZone26::Ground);          // (Zone: its point's, on every record it writes: the rules' recheck reads it (a dock's pile on a pier))
	/** a decal (ClutterDecals26) at a point, projected against Normal (the ground's up, a wall's out), Size cm across, turned Yaw about its normal */
	int32 AddDecal(FName Decal, const FVector& At, const FVector& Normal, float Size, float Yaw = 0.f);
	/** mud and wetness painted into the town ground's B channel round a point (max with what is there, a soft edge) */
	int32 AddGroundPaint(const FVector& Center, float Radius, float Strength);
	/** an effect (ClutterFx26) at a point or tied to a component, drawn within 40 m only and capped by rd.ClutterFx26 */
	int32 AddFx(FName Fx, const FVector& At, USceneComponent* Attach = nullptr);
	/** why a point is no place for clutter within R cm ("" it is): the section's Clutter26Why (Flags: 1 flat, 2 on a dock, 4 on a wall) */
	FString Why(const FVector& P, float R, uint32 Flags) const;

	// ---- what was laid
	UPROPERTY() TMap<FName, TObjectPtr<UHierarchicalInstancedStaticMeshComponent>> Hisms;
	TArray<FRDClutterLaid26> Laid;
	/** (2026-12-23, rd.ClutterFast31) what LayKind asks of Laid, kept as records are added instead of read again at every call: the records with
	 *  a radius by 4 m cells, and how many of each kind (a pile's own record not counted); how many records are read into them */
	TMap<FIntPoint, TArray<int32>> LaidCells31;
	TMap<FName, int32> LaidKinds31;
	int32 LaidRead31 = 0;
	void ReadLaid31();
	struct FDecal { FName Name; TWeakObjectPtr<UDecalComponent> C; FVector At = FVector::ZeroVector; FVector Normal = FVector::UpVector; float Size = 0.f, Depth = 0.f; bool bShown = false; };
	TArray<FDecal> Decals;
	struct FFx { FName Name; FName Effect; FVector At = FVector::ZeroVector; TWeakObjectPtr<USceneComponent> Attach; TWeakObjectPtr<UNiagaraComponent> C; float Scale = 1.f; uint8 When = 0; bool bActive = false; };
	TArray<FFx> Fxs;
	/** the ground's painted vertices (their index and B before) */
	TMap<int32, uint8> Painted;
	TWeakObjectPtr<class UProceduralMeshComponent> GroundMesh;
	TWeakObjectPtr<UMaterialInterface> GroundMatWas;
	int32 Refused = 0, Candidates = 0;
	TMap<FName, int32> RefusedWhy;
	TMap<FString, int32> RefusedByKind;          // ("<kind>|<why>": a kind that laid nothing says why, Lines' refusedk)
	/** a run of a kind (tests): its back-end, the candidates, kept by the density, after pruning, laid; its time (ms; PCG: from asked to laid),
	 *  the frames it spanned and the longest of them (ms), why a PCG run fell back to C++ */
	struct FRun { FName Kind; uint8 Backend = 0; int32 Points = 0, Kept = 0, Pruned = 0, Laid = 0, Frames = 0; double Ms = 0.0, MaxFrameMs = 0.0; FString Fallback; };
	TArray<FRun> Runs;

	// ---- the PCG back-end
	UPROPERTY() TObjectPtr<UPCGComponent> Pcg = nullptr;
	struct FPcgJob { FName Kind; uint32 Mask = 0; int32 Max = -1; double Asked = 0.0, Started = 0.0; int32 Frames = 0; double MaxFrameMs = 0.0; int32 Points = 0, Laid = -1; bool bStarted = false; };
	TArray<FPcgJob> PcgQueue;
	double LastStepReal = 0.0;
	/** the clutter whose graph PCG runs now (one at a time), for our two nodes */
	static ARDClutter26* Running26();
	/** the PCG node's points of the running job (their density the kind's rule), with their attributes */
	void PcgPoints(TArray<FRDClutterPoint26>& Out, TArray<float>& Density, FName& OutKind) const;
	/** the spawn node's points (after PCG's filters): laid through LayKind */
	int32 PcgLay(FName Kind, const TArray<FRDClutterLayIn26>& In);
	bool IsBusy() const { return Bld31.bOn || PcgQueue.Num() > 0; }
	/** the kind of the job PCG runs now (NAME_None none) */
	FName PcgKindNow() const { return PcgQueue.Num() > 0 ? PcgQueue[0].Kind : NAME_None; }

	// ---- the tests' lines
	TArray<FString> Lines() const;
	FString State() const;
	int32 ZoneCount(ERDClutterZone26 Z) const;
	double SlowAt = 0.0;
	/** the PCG gate of a packaged game (-RDClutter26Gate): the sample by PCG, then by C++, each logged (RDCLUTTER26 gate ...) */
	int32 GateStage = 0;
	double GateT = 0.0;
	void StepGate();

private:
	void StepPcg();
	void StepDistances();
	void FlushGround();
	bool bGroundDirty = false;
	float ShareNow() const;
	uint32 KindHash(FName Kind) const { return HashCombine(TownSeed ^ 0x26C1u, GetTypeHash(Kind)); }
};

/** Chaos piles (975 piles' designs in SourceArt/list26/piles26_spec.json): each design's pieces dropped with physics on a floor 2.5 km over
 *  her in the play world, 20 m apart, each design until none of its pieces moved 0.5 cm or turned 0.5 degrees in a second (then its bodies
 *  stop where they lie) or max_sec, then their settled
 *  places written to piles26.json with the last second's largest move and turn */
UCLASS()
class CLAUDE_UE5_API ARDPileSettle26 : public AActor
{
	GENERATED_BODY()
public:
	ARDPileSettle26();
	virtual void Tick(float DeltaSeconds) override;
	bool Start(ARDDungeonGenerator* InGen, const FString& SpecPath, const FString& OutPath, const FVector& Near);
	FString StateLine() const;
	struct FPiece { FName Piece; TObjectPtr<UStaticMeshComponent> Mesh = nullptr; TObjectPtr<class UPrimitiveComponent> Body = nullptr; FTransform Adjust;
		FVector PrevAt = FVector::ZeroVector; FQuat PrevQ = FQuat::Identity; float Moved = 0.f, Turned = 0.f;          // (its move and turn over the last window)
		bool bBoxed31 = false; };          // (2026-12-24: carried by a box)
	struct FDesign { FName Id; FName Kind; FVector Origin = FVector::ZeroVector; TArray<FPiece> Pieces; TObjectPtr<UStaticMeshComponent> Floor = nullptr; float Moved = 0.f, Turned = 0.f;
		bool bFrozen = false; double FrozenAt = -1.0; };          // (still: its bodies stopped where they lay, Moved / Turned that second's)
	TArray<FDesign> Designs;
	TWeakObjectPtr<ARDDungeonGenerator> Gen;
	FString Out;
	double T0 = 0.0, QuietSince = -1.0;
	/** the stillness measured: every piece's move (cm) and turn (degrees) over the last 1 s of game time, the largest of them; settled when
	 *  both stay under StillCm / StillDeg; the bodies' damping raised from DampFrom s on (Chaos lets a round body roll on for ever) */
	double WinT0 = -1.0, GT0 = -1.0; int32 Windows = 0, DampStage = 0;
	float MaxMoved = -1.f, MaxTurned = -1.f, StillCm = 0.5f, StillDeg = 0.5f, DampFrom = 3.f;
	UPROPERTY(Transient) TObjectPtr<UPhysicalMaterial> Grip = nullptr;          // (friction 1, no bounce: the floor's, the rim's and the pieces')
	int32 State = 0;          // 0 idle, 1 settling, 2 written, 3 failed
	FString Error;
	int32 Dropped = 0, Written = 0;
	bool bTimedOut = false;
	float MaxSec = 12.f;
private:
	void Finish();
};
