// random_dungeon_level: one 252 m x 252 m dungeon section (84 x 84 tiles of 3 m). Plan() lays out the rooms and hallways
// from (section, seed) alone; the static part (floors, walls, ceilings, furniture as instanced meshes, lights, fire
// effects) is built once (saved with the level for the editor-built start section) and the interactive part (doors,
// containers, monsters, map data) is rebuilt for play.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RDTypes.h"
#include "RDList22.h"
#include "RDList34b.h"
#include "RDSection.generated.h"

class ARDDungeonGenerator;
class ARDMonster;
class UInstancedStaticMeshComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInterface;
struct FRDWanderWay25;          // (RDList25h.h)
struct FRDEdge29Job;            // (RDList29e.cpp)

/** the list of 2026-12-03 (the second), PR 1: rd.Pews23 (RDList23a.cpp) */
bool RDPews23();
/** the list of 2026-12-03 (the second), PR 1: a place and scale a mesh can be laid with: every number finite, the scale at least 1 % (a zero
 *  or NaN scale makes a matrix the renderer cannot invert, and Lumen's cards assert on it) */
inline bool RDLaySane23(const FVector& Loc, const FVector& Scale)
{
	return !Loc.ContainsNaN() && !Scale.ContainsNaN() && FMath::Abs(Loc.X) < 1e9 && FMath::Abs(Loc.Y) < 1e9 && FMath::Abs(Loc.Z) < 1e9
		&& FMath::Abs(Scale.X) >= 0.01 && FMath::Abs(Scale.Y) >= 0.01 && FMath::Abs(Scale.Z) >= 0.01 && Scale.GetAbsMax() < 1000.0;
}

/** the list of 2026-12-03 (the second), PR 6 (RDList23f.cpp; docs/improvements23_plan.md): rd.Plans23, Heaven's buildings planned as several
 *  rooms after the reference drawings, their footprints by kind (1); 0 every building one room and the footprints of before */
bool RDPlans23On();
/** PR 7 (RDList23i.cpp): rd.Surfaces23, Heaven's interiors textured (1: floors by room, walls lined and painted, ceilings tiled, panels dimmed) */
bool RDSurfaces23On();
/** a planned room's use. PR 6 lays the offices' (office-floor1 / offoce-floor2); PRs 8 and 9 add the homes', apartments', hotel's and
 *  services' plans and their furnishing under the same roles (RDPlanRoleName23 names them for the tests) */
enum ERDPlanRole23 : uint8
{
	PR23_None = 0, PR23_Open, PR23_Lobby, PR23_Reception, PR23_Cubicles, PR23_Conference, PR23_Office, PR23_Restrooms, PR23_Break, PR23_Closet, PR23_Data,
	PR23_Garage, PR23_Entry, PR23_Living, PR23_Kitchen, PR23_Dining, PR23_Bedroom, PR23_Bath, PR23_Laundry, PR23_Corridor, PR23_Unit, PR23_GuestRoom,
	PR23_Exam, PR23_Waiting, PR23_Lab, PR23_Vault, PR23_Teller, PR23_Sales, PR23_Stock, PR23_Bay, PR23_Parts, PR23_DayRoom, PR23_Latrine, PR23_Showers,
	PR23_Dorm, PR23_Count
};
const TCHAR* RDPlanRoleName23(uint8 Role);
/** a plan's room on a building's tiles, in the plan's own coordinates: a along the building's depth (0 at its back wall, D - 1 its door's
 *  row), b across it (0 at the side the stair core takes: the side away from the door's half), max exclusive. A storey's room 0 is its
 *  open room (the circulation: the reception and cubicle area, a lobby, a corridor), the whole footprint less the rooms laid over it.
 *  Via: the room it opens off (0 the open room; PRs 8-9: a bath off a bedroom); bSplit: two doors on one side and a partition between them
 *  (the women's and men's restrooms of one room); Section: its room in the section (the ground floor's), -1 none */
struct FRDPlanRoom23 { FString Name; uint8 Role = 0; int32 A0 = 0, A1 = 0, B0 = 0, B1 = 0; int32 Via = 0; bool bSplit = false; int32 Section = -1;
	/** a split room's second half, a room of the section of its own (its first half Section), -1 none */
	int32 Section2 = -1; };
/** a doorway between two of a storey's rooms (Rb 0 the open room), its tiles in the plan's coordinates (Ta in Ra, Tb in Rb) */
struct FRDPlanDoor23 { int32 Ra = -1, Rb = -1; FIntPoint Ta = FIntPoint::ZeroValue, Tb = FIntPoint::ZeroValue; };
/** a storey's plan: its rooms, its doorways, the tiles kept clear of furniture (doorways, the ways to them, the core and its way in) */
struct FRDPlanStorey23 { FString Name; TArray<FRDPlanRoom23> Rooms; TArray<FRDPlanDoor23> Doors; TSet<FIntPoint> Keep; TArray<int32> Grid; int32 Walls = 0, Pieces = 0, Unblocked = 0;
	/** a tile of the open room held for a fixture its ways go round (the office's reception desk beside the way in), (-1, -1) none */
	FIntPoint Desk = FIntPoint(-1, -1); };
/** a building's plan: its depth D and width W in tiles, its door's b, whether b runs against the building's own +Y (mirrored), whether a
 *  stair core stands in it (a 0-2, b 0-3, its way in a 3, b 1-3), a plan for each storey */
struct FRDBldPlan23 { int32 D = 0, W = 0, DoorB = 0; bool bMirror = false, bCore = false; TArray<FRDPlanStorey23> Storeys;
	/** the list of 2026-12-07, PR 9: the core's size in tiles (a, b): 3 x 4, the hotel's spiral core 2 x 2 (rd.Spiral25) */
	int32 CoreA = 3, CoreB = 4; };
// ---- PR 8 (RDList23g.cpp): Heaven's houses, apartment buildings and hotel
/** FurnishPlan23's tools for a room furnished in another file (its lambdas, in the plan's cm: u along the depth, v across; Wd a wall id: a
 *  room's index times 2). Put(name, u, v, theta, wd, z over the floor, free of checks); Against(name, tile, side, offset -1..1, z);
 *  Free(box, wd): the box on that wall id's tiles, clear of the doorways' zones, the ways kept and the pieces laid; Block(box): kept clear
 *  (and its tiles off the townsfolk's paths on the ground floor); WallBox(u0, u1, v0, v1, z0, z1): a colliding partition box */
struct FRDPlanFurn23
{
	int32 BI; int32 K; float Z; float Top; float M; int32 D; int32 W;
	FRDBldPlan23* P; FRDPlanStorey23* S;
	TFunctionRef<bool(FName, float, float, float, int32, float, bool)> Put;
	TFunctionRef<bool(FName, const FIntPoint&, int32, float, float)> Against;
	TFunctionRef<int32(int32, int32)> WidAt;
	TFunctionRef<bool(const FIntPoint&, int32)> WallSide;
	TFunctionRef<bool(const FBox2D&, int32)> Free;
	TFunctionRef<void(const FBox2D&)> Block;
	TFunctionRef<void(float, float, float, float, float, float)> WallBox;
};
/** a planned home's or hotel's sleeping places for the tests and the beds' households: each "Bed" recorded with its room and household
 *  (a house one household, an apartment building a household a unit, -1 the hotel's guests), whether it is a child's */
struct FRDHomeBed23 { FVector At = FVector::ZeroVector; int32 K = 0, Room = -1, House = -1; bool bChild = false; };
struct FRDHome23 { TArray<FRDHomeBed23> Beds; TArray<FString> Lines; /** each household's spot (its people's posts), by household */ TArray<FVector> Spots; };
// ---- PR 8 end

// ---- PR 9 (RDList23h.cpp): Heaven's services planned after their drawings
/** a kind whose Heaven building takes a services' plan: the clinic, the bank, the market and the shops, the gear shop, the barracks */
bool RDServiceKind23(uint8 Kind);
struct FRDPlanBuilder23;
/** FurnishPlan23's own helpers (RDList23f.cpp) as the services' furnishing uses them: pieces in the plan's cm (u along a, v along b), Theta
 *  the piece's front in the plan, Wd a room's wall id (its index * 2) */
struct FRDPlanKit23
{
	TFunctionRef<bool(FName, float, float, float, int32, float, bool)> Put;
	TFunctionRef<bool(FName, const FIntPoint&, int32, float, float)> Against;
	TFunctionRef<bool(const FIntPoint&, int32)> WallSide;
	TFunctionRef<TArray<FIntPoint>(int32)> TilesOf;
	TFunctionRef<bool(float, float, float, int32, bool)> Desk;
	TFunctionRef<bool(const FBox2D&, int32)> Inside;
	TFunctionRef<int32(int32, int32)> WidAt;
	TArray<FBox2D>& Used;
	TArray<FBox2D>& Zones;
};

/** a fire that is heard in play: 0 torch, 1 brazier / cooking fire, 2 hearth */
struct FRDFirePoint { FVector At; uint8 Kind; };

/** a container's moving part opens 100 degrees about Axis, the way that swings its middle (Tip, from the hinge) toward Want: the
 *  sign of that turn (the dungeon's containers and the wilds' (AddWildBox) alike) */
inline float RDContainerSign(const FVector& Axis, const FVector& Tip, const FVector& Want)
{
	const FVector P = FQuat(Axis, FMath::DegreesToRadians(60.f)).RotateVector(Tip);
	return FVector::DotProduct(P - Tip, Want) >= 0.f ? 1.f : -1.f;
}

UCLASS()
class CLAUDE_UE5_API ARDSection : public AActor
{
	GENERATED_BODY()

public:
	ARDSection();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") FIntPoint Coord = FIntPoint::ZeroValue;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") int32 Seed = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") bool bEditorBuilt = false;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") TObjectPtr<ARDDungeonGenerator> Generator;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") int32 NumInstances = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") int32 NumLights = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") float GenerateMs = 0.f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") TArray<TObjectPtr<ARDMonster>> SpawnedMonsters;
	/** the section's fires (play only; also of the saved start section): the generator gives the nearest a looping voice */
	TArray<FRDFirePoint> FirePoints;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") int32 GetNumFirePoints() const { return FirePoints.Num(); }
	/** flame and smoke particles alive now in this section's effects within Radius of Location (tests: a light without a
	    flame counts 0; far effects are asleep and count 0 too) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") int32 GetEffectParticlesNear(FVector Location, float Radius) const;
	/** effect components within Radius of Location */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") int32 GetNumEffectsNear(FVector Location, float Radius) const;
	/** how many of this section's wall segments use each wall piece (tests: the variants of a broken wall) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") TMap<FName, int32> GetWallPieceCounts() const { return WallCounts; }
	/** wall segments that got the same piece as the segment before them along the wall or below them, among walls with variants */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") int32 GetWallRepeats() const { return WallRepeats; }
	/** the wall segments that got a backing or a seal (a wall piece "<name>_Back" / "<name>_Seal" in the generator's Pieces:
	 *  the broken walls): each segment's frame (wall line, room face toward +X) and its piece. Tests. */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") TArray<FTransform> GetBackedWallSegments(TArray<FName>& Names) const { Names = WallSegmentNames; return WallSegments; }
	/** the prison cells: each cell's frame (its middle on the floor, toward the room = +X) and where its hay pile stands;
	 *  how many cell sides got bars. Tests. */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") TArray<FTransform> GetPrisonCells(TArray<FVector>& Hay) const { Hay = CellHay; return CellFrames; }
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") int32 GetPrisonCellSides() const { return CellSides; }
	/** random_dungeonmagic_level5: where its anvils stand (the furniture's AnvilPiece; play also for the saved start section) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") TArray<FVector> GetAnvilPoints() const { return AnvilPoints; }
	/** the room the anvil added by EnsureAnvil stands in (-1: none was added) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon") int32 AnvilRoom = -1;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") FVector GetFirePoint(int32 Index) const { return FirePoints.IsValidIndex(Index) ? FirePoints[Index].At : FVector::ZeroVector; }
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") int32 GetFireKind(int32 Index) const { return FirePoints.IsValidIndex(Index) ? FirePoints[Index].Kind : -1; }
	/** prefab actors (bookshelves, candle stands...) owned by the section */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") TArray<TObjectPtr<AActor>> OtherActors;

	/** editor build or runtime generation: plan + static + interactive (+ monsters and map data in play) */
	void Generate(ARDDungeonGenerator* InGenerator, FIntPoint InCoord, int32 InSeed, bool bEditorBuild);
	/** runtime generation spread over frames: BeginGenerate builds the shell and doors (and registers the map),
	 *  ContinueGenerate furnishes rooms / hallways within a time budget; true once finished (monsters spawned) */
	void BeginGenerate(ARDDungeonGenerator* InGenerator, FIntPoint InCoord, int32 InSeed, bool bEditorBuild);
	bool ContinueGenerate(double BudgetSeconds);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") bool IsBuilding() const { return bBuilding; }
	/** saved (editor-built) section at the start of play: plan again, rebuild the interactive part, monsters, map data */
	void ActivateForPlay();
	/** generation indicator: translucent walls on the section border (UV.y 0 at the floor, 1 at the top) */
	void ShowCurtain(UMaterialInterface* Material, float StartTime, float Height, float Lifetime);

	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") FVector2D GetSectionMin() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") int32 GetNumRooms() const { return Rooms.Num(); }
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") int32 GetNumDoors() const { return Doors.Num(); }
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") int32 GetNumContainers() const { return Containers.Num(); }
	// ---- the list of 2026-12-11, PR 4 (RDList27d.cpp): a save keeps the doors and the maps
	/** each door that swings (no cell, lift or lever), "<i>|<target>|<alpha>|<open angle>|<x>|<y>|<z>|<by a monster>|<angle measured on its pivot>" */
	TArray<FString> GetDoorStates27() const;
	/** a door laid as it was kept: at once, no swing heard (false: no such door, or not the one kept there: its middle 30 cm off) */
	bool SetDoorState27(int32 I, const FVector2D& Center, float Target, float Angle, bool bByMonster);
	/** a set's map from its plan alone, nothing built (as Census: its rooms and hallways, no doors, chests or torches) */
	static bool PlanMap27(class ARDDungeonGenerator* InGenerator, FIntPoint InCoord, int32 InSeed, FRDSectionMap& Out);
	/** its table food, "<i>|<x>|<y>|<z>|<taken>|<pieces drawn>|<items, comma separated>" */
	TArray<FString> GetTableFood27() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") FVector GetDoorLocation(int32 Index) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") float GetDoorOpenAlpha(int32 Index) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") bool IsDoorCell(int32 Index) const;
	/** list 34 (RDList34i.cpp): every doorway measured with a body of her size; a hallway's crusher block made low */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List34") TArray<FString> GetDoorways34() const;
	/** the rooms no path reaches (CountReachableRooms' question), a line a group of them: "<rooms cut off>|<one room>|<kind>|<w>x<h>|<the blocked tiles on the shortest way to it, each: x y (room, kind, shape, size, its lane; or hallway): what stands there>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List34") TArray<FString> GetUnreachable34() const;
	/** a piece allowed on a room's lanes (hearth, altar, forge, dais): laid there, would it shut a doorway off from another or from the room's lane tile? */
	bool CutsRoom34(int32 RI, const FVector& Loc, float Yaw, const FVector2D& Size) const;
	bool bLane34 = false;
	void CrusherLow34(int32 I, UStaticMeshComponent* Block);
	/** the list of 2026-12-05 (RDList24a.cpp), tests: the doorways' leaves, "<door>|<partner>|<floor x>|<y>|<z>|<normal x>|<y>|<open alpha>|
	 *  <target>|<leaf mesh>|<leaf component's name>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") TArray<FString> GetDoorLines24() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") FVector GetContainerLocation(int32 Index) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") float GetContainerOpenAlpha(int32 Index) const;
	/** the list of 2026-12-03, for the tests: the middle of a container's moving part (its lid or door) in the world, as it stands now */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List22") FVector GetContainerPartMid22(int32 Index) const;
	/** the list of 2026-12-03 (the second), PR 2 (RDList23b.cpp): a hidden box over every laid Debris and charred beam (rd.Slabs23), made in play
	 *  from the section's instances after it is built or activated (the saved sets too); again when called. The number boxed */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List23") int32 ApplySlabs23();
	/** its lines: "slabs23|on|laid|boxed|lane|door|stair|debris boxed|beams boxed", then each piece's
	 *  "slab|<piece>|x|y|z|half x|half y|half z|yaw|boxed|<lane, door, stair, off or empty>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List23") TArray<FString> GetSlabs23() const { return Slabs23Lines; }
	TArray<FString> Slabs23Lines;
	/** the list of 2026-12-11, PR 2 (RDList27b.cpp): Graymourne's bodies by the docks and every dock piece taller than her step on land get a
	 *  hidden box over their bounds (rd.DockSolid27), made once the town's clutter is laid; again when called. The number boxed */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List27") int32 ApplyDockSolid27();
	/** its lines: "docksolid27|on|measured|boxed|bodies|bodies boxed|low|water|overhead|flat|on a way|clutter solid already|ms|clutter read|why",
	 *  "kind27|<port or clutter>|<piece or kind>|<body, tall, water, indoors, flat, roof>", then each piece measured: "dock27|<port or clutter>|
	 *  <kind>|<piece>|x|y|z|half x|half y|half z|yaw|boxed|<why not: low, water, overhead, flat, door, pier, landing, quay, off; empty boxed>|
	 *  <ground z>|<its top over the ground>" (x .. half z the box laid, or where it would be; the piece's own box when it would have none) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List27") TArray<FString> GetDockSolid27() const { return DockSolid27Lines; }
	TArray<FString> DockSolid27Lines;
	/** its boxes taken away (a new laying of the clutter starts with none) */
	void ClearDockSolid27();
	/** the list of 2026-12-09, PR 1 (RDList26a.cpp), tests: every fountain room of the set as furnished and what stands in it, measured on the
	 *  set's instances: "fountain26|<room>|<kind now>|<how: quad, tile, none, reverted>|<x>|<y>|<z>|<scale>|<fountain meshes in the room>|
	 *  <fixtures of the room>|<kind before it was made special>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List26") TArray<FString> GetFountain26Lines() const;
	/** its treasuries, measured on the set's instances and lights: "room26|<room>|<quadrants>|<pedestals>|<crystals>|<blue lights>",
	 *  "crystal26|<room>|<x>|<y>|<bottom z>|<nearest pedestal, cm across>|<its top z>|<bottom less top>|<a line down: what it met's top z>|
	 *  <1: it met a pedestal>", "light26|<room>|<x>|<y>|<z>|<nearest pedestal, cm across>|<z less its top>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List26") TArray<FString> GetTreasury26Lines() const;
	/** its crushers: "crusher26|<trap>|<state>|<x>|<y>|<z>|<block laid>|<block x>|<y>|<z>|<half x>|<y>|<z>|<yaw>|<collides>|<who was
	 *  pushed out from under it, cm>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List26") TArray<FString> GetCrusher26Lines() const;
	/** what furnishing said of each fountain room (the how, where, scale) */
	struct FFountain26 { int32 Room = -1; FString How; FVector At = FVector::ZeroVector; float Scale = 1.f; };
	TArray<FFountain26> Fountain26;
	/** the crushers' last push-outs, by trap */
	TMap<int32, FString> CrusherPush26;
	/** each treasury's quadrants as furnished */
	TMap<int32, int32> TreasuryQuads26;
	/** the crusher's block landed (or laid again, bRelay): a hidden box over it that blocks her and the monsters, not the camera; whoever
	 *  stands under it pushed out to its nearest free side first (rd.Crusher26) */
	void CrusherSolid26(int32 TrapIndex, class UStaticMeshComponent* Block, bool bRelay);
	/** a spent crusher's block laid down again with its set (rd.Crusher26) */
	void CrusherRelay26(int32 TrapIndex);
	/** it was opened once: what it held was found (a wardrobe's two doors are one container). Kept by the generator, so a
	 *  section dropped and generated again has its looted containers looted still; it never fills again */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") bool IsContainerLooted(int32 Index) const;
	/** the index a container's loot is kept under (a wardrobe's two doors: the lower) */
	int32 ContainerKey(int32 Index) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") FString GetContainerKind(int32 Index) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") FString GetRoomKind(int32 Index) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") FVector GetRoomCenter(int32 Index) const;
	/** room rectangle (world XY min / max) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") void GetRoomBounds(int32 Index, FVector2D& Min, FVector2D& Max) const;
	/** walkable tile centres of a room (walk test) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") TArray<FVector> GetRoomFreeTiles(int32 Index) const;
	/** room index at a world location (-1: none / hallway) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") int32 RoomAt(FVector Location) const;
	/** tile path between two world points over walkable tiles (tile centres, world); empty if none */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") TArray<FVector> FindPathWorld(FVector From, FVector To) const;
	/** number of rooms reachable from the first room over walkable tiles and doorways (connectivity check) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") int32 CountReachableRooms() const;
	/** world points of the hallway ends on this section's border (walk test) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") TArray<FVector> GetPortalPoints() const;
	/** the section a hallway end leads into; Border: where the hallway meets the section's border (world, on the floor),
	 *  Outward: the way out of this section */
	FIntPoint PortalNeighbour(int32 Portal, FVector& Border, FVector& Outward) const;
	int32 GetNumPortals() const { return Portals.Num(); }

	// ---- random_dungeonmagic_level5: tiers
	/** monsters its spawning order planned (the killed ones too) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") int32 MonstersPlanned = 0;
	/** its chests and trunks, by container key (what the tiers count as its loot) */
	TArray<int32> GetChestKeys() const;
	/** a grating across each hallway end into a section the generator will not generate yet, a wall at the end of the
	 *  dungeon (GetSealKind), each with a blocker as tall as the hallway; rebuilt as the tiers open */
	void UpdateSeals();
	/** hallway ends sealed now (Kind 1: a grating, 2: a wall; 0: both) and where (world, on the border) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") int32 GetNumSeals(int32 Kind = 0) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") TArray<FVector> GetSealPoints(TArray<int32>& Kinds) const { Kinds = SealKinds; return SealAt; }

	// ---- mistward_castle
	/** the set's theme (its pieces "<Theme>.<Name>") */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") FName Theme;
	/** a room's shape ("rect", "circle", "octagon", "hexagon", "triangle", "L", "T", "U", "dome", "pyramid", "tall") */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") FString GetRoomShape(int32 Index) const;
	/** mistward5: a room's ceiling ("flat", "raised", "beamed", "sail dome", "groin vault", "barrel vault", "cloister vault",
	 *  "hipped"), where its vault springs and how high it rises (cm over the floor; 0 for a flat one) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") FString GetRoomCeiling(int32 Index, float& Spring, float& Rise) const;
	/** the ceiling's height over the floor at a world point of a room (its vault, else its tile's) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") float GetCeilingHeightAt(FVector Location) const;
	/** procedural vault meshes built (tests) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon") int32 VaultMeshes = 0;
	/** a room's floor tiles (world, tile centres) and the height of the ceiling over each */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") TArray<FVector> GetRoomTiles(int32 Index, TArray<float>& Heights) const;
	/** furniture that collides, as placed (tests): each footprint's middle, half size (x, y) and yaw; the containers'
	 *  ways in (the space before their fronts) as the same */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") TArray<FVector> GetFootprints(TArray<FVector>& HalfYaw, TArray<FString>& Names) const;
	/** counts what a set of rooms would hold without building it: rooms (not the hallway junctions), chests and trunks, the
	 *  monsters its spawning plans (the tiers' share rule for sets she has not reached) */
	static bool Census(ARDDungeonGenerator* InGenerator, FIntPoint InCoord, int32 InSeed, int32& OutRooms, int32& OutChests, int32& OutMonsters);
	/** its traps: their kind, where, whether set off, spent, disarmed, seen by her (RDTraps.cpp) */
	struct FTrapInst
	{
		int32 Def = 0; FVector At = FVector::ZeroVector; float Yaw = 0.f; int32 Room = -1; bool bHall = false;
		uint8 State = 0;          // 0 set, 1 going off, 2 spent, 3 disarmed
		bool bSeen = false;
		float Time = 0.f, Next = 0.f, Stay = 0.f; int32 Step = 0;
		FVector Goal = FVector::ZeroVector;
		TArray<TWeakObjectPtr<USceneComponent>> Comps;
		TWeakObjectPtr<UStaticMeshComponent> Moving;
		TArray<TWeakObjectPtr<class UFXSystemComponent>> Fx;
	};
	TArray<FTrapInst> TrapList;
	/** what a trap throws or drops, on its way: darts, stones, the crusher's block */
	struct FTrapShot { TWeakObjectPtr<UStaticMeshComponent> C; FVector Vel = FVector::ZeroVector; FVector Goal = FVector::ZeroVector; int32 Trap = -1; uint8 Kind = 0; bool bDone = false; float Life = 0.f; };
	TArray<FTrapShot> TrapShots;
	void TickTraps(float Dt, class APawn* Her, class URDCombatComponent* Pc);
	/** a trap's strike on her (its share of her hit points) if she is within Radius of At */
	void TrapStrike(int32 Index, const FVector& At, float Radius, float Share);
	void TrapShoot(int32 Index, uint8 Kind, const FVector& From, const FVector& To, float Speed);
	/** tests: a trap of a kind added where she stands (it goes off at once) */
	int32 AddTrapAt(int32 Def, const FVector& At, uint8 State);
	/** where a teleport or a spring plate puts her: three monsters of the set's tier round At, or four glyphs going off one
	 *  after the other round her (by H); the message names the trap (How). Adds to TrapList: hold no reference into it. */
	void TrapAmbush(const FVector& At, uint32 H, const TCHAR* How);
	/** tests: what the last ambush was ("monsters" / "glyphs") and where */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon") FString LastAmbush;
	bool FireTrap(int32 Index);
	void SpendTrap(int32 Index, uint8 State);
	/** the prison cells and who is in each (0 nobody, 1 a prisoner, 2 a monster), the cell door's index */
	struct FCell { FTransform Frame; int32 Door = -1; uint8 Occupant = 0; int32 Def = 0; TWeakObjectPtr<AActor> Who; bool bOpened = false; };
	TArray<FCell> Cells;
	/** the cell whose door this is (-1: none) */
	int32 CellOfDoor(int32 Door) const;
	/** what F at a cell door does (mistward: a locked cell with someone in it); "" not a cell of these */
	FString DescribeCell(int32 Door) const;
	bool OpenCell(int32 Door);
	void TickCells(float Dt, class APawn* Her);
	/** the cells (tests): "<cell>|<door>|<occupant 0 none, 1 prisoner, 2 monster>|<opened>|<x>|<y>|<z>|<who there>|<who x>|<y>|<z>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward") TArray<FString> GetCellLines() const;
	/** the room with this section's teleporter pad (-1: none) */
	int32 PadRoom = -1;

	// ---- the third list (docs/improvements2.txt; RDMistward2.cpp)
	/** a trap she has seen: its outline and its ring on the floor (the generator's bTrapOutline) */
	void OutlineTrap(int32 Index);
	/** an armory table's weapon or shield to take up (the generator's bWeaponPickups): the item, where, its mesh */
	struct FPickup { FName Item; FVector At = FVector::ZeroVector; TWeakObjectPtr<UStaticMeshComponent> Mesh; };
	TArray<FPickup> Pickups;
	/** a special room's fixture (a shrine's statue, a fountain), what it is and its glow */
	struct FFixture { ERDRoomKind Kind = ERDRoomKind::Shrine; FVector At = FVector::ZeroVector; int32 Room = -1;
		TWeakObjectPtr<class UPointLightComponent> Light; TWeakObjectPtr<class UFXSystemComponent> Fx; };
	TArray<FFixture> Fixtures;
	/** the special rooms laid out (the generator's bSpecialRooms), from a stream of their own after the plan's rooms */
	void AssignSpecialRooms();
	/** their play part (after the furniture, in play): fixtures' glows, the vault's key and chests, the throne's usurper */
	void PlaceSpecial();
	/** the special rooms' containers whose loot the rules set (the vault's chests, the gauntlet's chest): their keys */
	TArray<int32> SpecialChests;
	/** a fixture used: its glow dimmed */
	void DimFixture(int32 Index);
	/** a room's doors shut (an arena beginning) */
	void ShutRoomDoors(int32 Room);
	/** the room a door leads into or out of (-1: a hallway's or a cell's) */
	int32 DoorRoom(int32 Door) const;
	/** a room's doors (both leaves of each doorway; tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") TArray<int32> GetRoomDoors(int32 Room) const
	{
		TArray<int32> Out;
		for (int32 I = 0; I < Doors.Num(); ++I) if (DoorRoom(I) == Room) Out.Add(I);
		return Out;
	}
	/** a weapon or shield laid flat on a table at P (its longest side across the table, turned Yaw) */
	void AddPickup(FName Item, const FVector& P, float Yaw, bool bLaid = true);
	ERDRoomKind GetRoomKindEnum(int32 Index) const { return Rooms.IsValidIndex(Index) ? Rooms[Index].Kind : ERDRoomKind::Junction; }
	/** free tiles of a room in the order of their distance from its middle (the arena's spawns) */
	TArray<FVector> GetRoomFreeTilesNear(int32 Index, const FVector& From) const;

	// ---- Brokenspire (the generator's bTown; RDTownPlan.cpp): the start section is the town. Its tiles: the walkable ground
	// is one hallway (Corrs[0], owner 1000), each building's rooms are rooms; the town wall's ring and what stands outside it
	// are void. Buildings are House Forge's modules (the village's pieces, "Town.<style>_<part>"), the castle the dungeon's
	// Castle theme turned out and in; doors are single leaves on the building's doorway.
	/** a building of the town: its kind (RDTownKinds), its rectangle (local tiles, max exclusive), its door (side 0 -X, 1 +X,
	 *  2 -Y, 3 +Y; the tile inside it), its state (0 lived in, 1 burned, 2 boarded), style, its rooms */
	struct FTownBld
	{
		uint8 Kind = 0; FIntPoint Min = FIntPoint::ZeroValue, Max = FIntPoint::ZeroValue;
		/** the list of 2026-11-26: a medieval city's store's kind (0 the general store, 1 the outfitter, 2 the apothecary), -1 none */
		int8 Store17 = -1;
		int32 DoorSide = 0; FIntPoint DoorTile = FIntPoint::ZeroValue; uint8 State = 0; uint8 Style = 0; int32 Storeys = 2;
		TArray<int32> Rooms; int32 Door = -1; bool bBoarded = false; uint32 Seed = 0; FString Label;
		/** the list of 2026-12-03 (the second), PR 6: a Heaven home's kind (0 none or the old, 1 a house, 2 an apartment building) */
		uint8 Home23 = 0;
	};
	TArray<FTownBld> TownBlds;
	/** the list of 2026-12-26 (RDList33d.cpp): the number of the building (or landmark) a forge's window stands at, and every window of the town given its own */
	float WindowBuilding33(const FVector& At, int32* Which = nullptr) const;
	int32 DressWindows33();
	/** a point in a building's frame, for the generator (the list of 2026-11-22's phase 24) */
	FVector TownBldPoint24(const FTownBld& B, float X, float Y, float Z) const { return TownBldPoint(B, X, Y, Z); }
	/** what stands outside: its kind (RDTownSpots), where, its yaw (and the building it belongs to, -1) */
	struct FTownSpot { uint8 Kind = 0; FVector At = FVector::ZeroVector; float Yaw = 0.f; int32 Bld = -1; };
	TArray<FTownSpot> TownSpots;
	/** the list of 2026-11-27's fourth phase: the design laid at a square's stand (RDList18c.cpp), or -1 */
	int32 StallDesign18At(const FVector& At) const;
	/** the straight cobbled roads, the forecourt and the stair turret's path (local tile rectangles, max exclusive) */
	TArray<FIntRect> TownRoads;
	/** the winding earth roads (since 2026-11-02): their middles (world XY) and half their width (cm) */
	struct FTownPath { TArray<FVector2D> Pts; float HalfWidth = 300.f; };
	TArray<FTownPath> TownPaths;
	/** the wall's outline (world XY, in order round the town; since 2026-11-02 it is irregular) */
	TArray<FVector2D> TownBorder;
	/** the watchtowers' doors from the town (x, y: the door's middle; z: the spiral's start angle, world yaw) and their middles */
	TArray<FVector> TownTowerDoors, TownTowerMids;
	/** a tile's road: 0 none, 1 cobbles, 2 an earth road, 3 the lane inside the wall */
	TArray<uint8> TownRoadMask;
	bool InsideTownBorder(const FVector2D& World) const;
	FString PointInfo21(const FVector& P) const;          // (the list of 2026-12-01: tests)
	float TownBorderDist(const FVector2D& World) const;
	/** a trade's sign's words, painted on both faces of its board (SignT: the sign piece's transform) */
	void AddSignText(const FTransform& SignT, const FString& Text);
	/** a hidden box over a piece's whole mesh bounds as placed (a window's sill its own collision leaves out) */
	void AddMeshBoundsCollider(FName Piece, const FTransform& T);
	/** each earth road's wander (tests): the farthest its middle goes from the straight line between its ends, m */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") TArray<float> GetTownPathWander() const;
	/** the town's outline and earth roads for tests: "border|x|y" a corner, "path|<n points>|<half width>", "roads|<cobble tiles>|<earth tiles>|<lane tiles>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") TArray<FString> GetTownShapeLines() const;
	FIntRect TownSquare;
	/** inside the town wall (local tiles, max exclusive) */
	FIntRect TownInner;
	/** a tile's ground: 0 void (outside the wall, a tower), 1 ground, 2 a room (Type) */
	uint8 TownTileType(FIntPoint Local) const { return In(Local) && Type.Num() == N * N ? Type[Idx(Local)] : 0; }
	int32 GetTownTiles() const { return N; }
	/** the gate (its tiles' middle, world; the way out) and the Mistgate (the castle hall's back wall: walking into it opens
	 *  Mistward Castle); the castle hall's room */
	FVector TownGate = FVector::ZeroVector, TownGateOut = FVector::ZeroVector, MistgateAt = FVector::ZeroVector, MistgateNormal = FVector::ZeroVector;
	/** Kethrys Spire's black tower: the top of its round tower (cm over the town's ground; 0 none) (tests) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Town") float TowerTopZ = 0.f;
	/** Heaven: its tallest tower's top (cm over the town's ground) and its shield's radius (cm; 0 none) (tests) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Town") float HeavenTallestZ = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Town") float HeavenDomeRadius = 0.f;
	/** Heaven's traffic: a car driving one street's lane, turning back into the other lane at the street's end */
	struct FRDHeavenCar
	{
		TWeakObjectPtr<USceneComponent> C;
		FVector L0 = FVector::ZeroVector, L1 = FVector::ZeroVector;      // (the street's middle line, its ends)
		float Lane = 220.f, S = 0.f, Speed = 900.f;
		int32 Street = 0;          // (its street: a car checks only the cars of its street ahead of it)
		bool bFwd = true;
	};
	TArray<FRDHeavenCar> HeavenCars;
	int32 CastleHallRoom = -1, CastleBld = -1;
	/** the castle's round corner towers (the user's of 2026-11-02: medieval walls, not the dungeon's arches): their middles
	 *  (world, z 0), which of them holds the stair up to the wall walk (-1 none), its ground door and its door onto the walk */
	TArray<FVector> CastleTowers;
	int32 CastleStairTower = -1;
	FVector CastleStairDoor = FVector::ZeroVector, CastleWalkDoor = FVector::ZeroVector;
	/** the wall walk's height (the roof's top over the castle; world z above the section) */
	float CastleWalkZ = 0.f;
	/** the trees, bushes and grass of the town as placed (x, y, kind: 1-3 a tree, 4 a bush): the papyrus map draws them */
	TArray<FVector> TownGreens;
	/** the town's work (the third list, 2026-11-02: "the town should look more lively"): a place where a townsperson does a
	 *  kind of work, its clip's name ("Stir" at a cooking pot, "Crank" at a spit, "Tend" in a garden, "Scatter" at a pen,
	 *  "SitDrink" / "SitTalk" on a tavern's seat, "CarryIdle" serving at a tavern's table, "Talk" at the well, the bar or a
	 *  camp, "Hammer" / "Forge" in the smithy), where its feet go (world) and which way it faces; its group (RDTownWorkGroup:
	 *  the kinds of place a round of work is made of), its building (-1 outdoors) and the thing it holds (a prop's name) */
	struct FTownWork { FName Kind; FVector At = FVector::ZeroVector; float Yaw = 0.f; uint8 Group = 0; int32 Bld = -1; FName Prop; int32 Thing = -1;
		/** the list of 2026-12-05, PR 9 (RDList24i.cpp): on the way to this place a clip of its own ("CarryBoard": none, the walk), a thing
		 *  in the hand (a bucket, the board of loaves) and a run (the apprentices') */
		FName WalkClip, WalkProp; bool bRun24 = false; };
	TArray<FTownWork> TownWorks;
	/** the pens (world: middle, half size along and across its yaw) and the animal kind in each (the generator's TownAnimals) */
	struct FTownPen { FVector At = FVector::ZeroVector; FVector2D Half = FVector2D(300.f, 300.f); float Yaw = 0.f; int32 Animal = 0; };
	TArray<FTownPen> TownPens;
	/** the gardens (world: middle, half size, yaw) and how many plants grow in each */
	struct FTownGarden { FVector At = FVector::ZeroVector; FVector2D Half = FVector2D(300.f, 150.f); float Yaw = 0.f; int32 Plants = 0; TArray<uint8> Crops; };
	TArray<FTownGarden> TownGardens;
	// ---- the user's list of 2026-11-04 (docs/improvements7.txt; RDTownPlan.cpp, RDTown7.cpp)
	/** the bread ovens of the town's kitchens (world): F at one bakes the oven's recipes */
	TArray<FVector> TownOvens;
	/** food set out on a table (bread, cheese, apples): F takes it (its items), its meshes go */
	struct FTownFood { FVector At = FVector::ZeroVector, Key34 = FVector::ZeroVector; TArray<FName> Items; TArray<TWeakObjectPtr<UStaticMeshComponent>> Comps; bool bTaken = false; };
	TArray<FTownFood> TownFoods;
	/** the gate's portcullis (a door that lifts) and the levers that raise it, the pens' gates (all indices into the doors) */
	int32 TownPortcullis = -1;
	/** the list of 2026-11-27's fifth phase: the gate design the wall's frame and cut were laid for (saved with the build; -1 the gate of
	 *  before) and the leaf's (laid in play) */
	UPROPERTY() int32 GateLaid18 = -1;
	int32 LeafLaid18 = -1;
	TArray<int32> TownLevers, TownPenGates, TownCemeteryGates21;
	// ---- the list of 2026-11-07 (docs/improvements8.txt; RDTown8.cpp)
	/** the barracks' training dummies and targets: a mesh of their own on a pivot at their foot (play only, never instanced), rocked
	 *  away from a blow or a bolt that meets them (a swing that dies away) */
	struct FTownDummy
	{
		TWeakObjectPtr<USceneComponent> Pivot; TWeakObjectPtr<UStaticMeshComponent> Mesh;
		/** its body for bolts: a capsule round it on its pivot (query only, Visibility): a bolt's trace is simple, and the dummy's
		 *  simple collision is its post alone, so bolts flew through its straw body (the TODO sweep, 884 dummies) */
		TWeakObjectPtr<UPrimitiveComponent> Body;
		FVector At = FVector::ZeroVector; FQuat Rest = FQuat::Identity; FName Kind;
		float Radius = 40.f, Height = 180.f;
		FVector Axis = FVector(0, 1, 0); float HitAt = -100.f, Amp = 0.f; int32 Hits = 0;
	};
	TArray<FTownDummy> TownDummies;
	void AddTownDummy(FName Kind, const struct FRDPiece* P, const FTransform& T, float Lift);
	/** rocks dummy I away from From (Strength 1 a full blow) */
	void HitTownDummy(int32 I, const FVector& From, float Strength);
	void TickTownDummies(float Now);
	/** the dummy whose mesh is C (a bolt's trace hit it), -1 none */
	int32 TownDummyOf(const UPrimitiveComponent* C) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") TArray<FString> GetTownDummyLines() const;
	/** the ground's rise and fall (the list's "terrain above and below the ground level"): a weight per tile (0 flat where
	 *  anything stands or is walked to, 1 open ground), the height there is TownLiftAt */
	TArray<float> TownLiftW;
	bool bTownLiftOn = false;
	/** the ground's height (cm, from the section's z) at a world point: 0 where buildings, roads, gardens, pens and the
	 *  square are, rising and falling up to TownLiftAmp over open ground */
	float TownLiftAt(const FVector2D& World) const;
	/** tests: the ground's height at a point (cm over the section) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") float GetTownLiftAt(FVector Location) const { return TownLiftAt(FVector2D(Location)); }
	/** tests: "gate|<door>|<open target>|<alpha>|<x>|<y>|<z>", "lever|<door>|<x>|<y>|<z>", "pengate|<door>|<open>|<x>|<y>|<z>",
	 *  "oven|<x>|<y>|<z>", "food|<i>|<taken>|<x>|<y>|<z>|<items, comma>", "garden|<i>|<crops, comma>|<x>|<y>", "lift|<max cm>|<min cm>|<under buildings max |cm|>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") TArray<FString> GetTownImproveLines() const;
	/** what F reaches of the list's things at From: "food", "oven", "garden", "lever", or "" (index set) */
	FString FindTownThing(const FVector& From, float Reach, int32& OutIndex) const;
	/** the portcullis's state kept by the game (Brokenspire's own: it stays as she left it) */
	void RecordPortcullis(bool bUp);
	/** the food of a table taken (its meshes hidden) */
	bool TakeTownFood(int32 Index);
	/** a door's index for the town's levers and gates (tests): the door at the lever pushed as F does */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Brokenspire") bool PullTownLever(int32 Lever, FVector Opener);
	/** the portcullis up (or on its way up) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") bool IsPortcullisUp() const { return Doors.IsValidIndex(TownPortcullis) && Doors[TownPortcullis].Target > 0.5f; }
	/** tests: the drawn ground's layers at a point (R trodden floor, G cobbles, A earth; -1 none) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") FLinearColor GetTownGroundColorAt(FVector Location) const;
	/** a door's kind ("door", "gate" (a pen's), "lever", "portcullis") */
	FString GetDoorKind(int32 Index) const { return Doors.IsValidIndex(Index) ? Doors[Index].Kind : FString(); }
	/** the spits (world: the rod's middle, its yaw): the generator turns their meat in play while someone turns the crank */
	TArray<FVector4> TownSpits;
	/** the short grass's clumps and the small bushes placed (tests) */
	int32 TownGrassClumps = 0, TownSmallBushes = 0;
	/** the castle's stair inside (the third list: "there should be a way down from the battlements to the floor of the
	 *  castle"): its foot and its top (world), and the tiles left open over it (no ceiling, no roof: the stairwell) */
	FVector CastleStairFoot = FVector::ZeroVector, CastleStairTop = FVector::ZeroVector;
	TArray<FIntPoint> CastleStairwell;
	int32 CastleStairRoom = -1;
	/** a library's bookshelves (the list of 2026-11-10: searched with F for scrolls, their parts and tomes): where each stands (its
	 *  middle), its yaw (its front toward the room, +X), its depth, its room */
	struct FShelf { FVector At = FVector::ZeroVector; float Yaw = 0.f; float Depth = 50.f; int32 Room = -1;
		/** the list of 2026-11-20: its door leaves' hinges (interactive parts: none without bShelfDoors15), how far open (0 to 1) */
		TWeakObjectPtr<USceneComponent> DoorL, DoorR; float Open15 = 0.f; };
	/** the list of 2026-11-20 (RDList15c.cpp): a shelf's doors hung (open at once if it was searched); a shelf's doors opened (swung
	 *  over ShelfSwing15's time, or at once) */
	void MakeShelfDoors15(int32 I);
	void OpenShelfDoors15(int32 I, bool bNow = false);
	TArray<int32> ShelfSwing15;
	/** the list of 2026-11-20 (item 22, bHearth15): the kit fireplace's flame cards (its slot 4) hidden on this section's saved pieces */
	void HideHearthCards15();
	void TickShelfDoors15(float Dt);
	/** a piece on a free tile off a room's lanes whose four neighbours are free, the nearest such to Anchor, its front toward the lane
	 *  (no random draw; its tile blocked; added to Points): the alchemist's and librarian's tables', the oven's rule */
	bool PlaceNearAnchor15(FName Piece, int32 RI, const FVector& Anchor, TArray<FVector>& Points);
	/** a bread oven by the start set's great hall's anvil */
	void EnsureOven15();
	/** a test's: the chapels' altars and pews as laid (by Furnish) */
	struct FChapel15 { int32 Room = -1; FVector Altar = FVector::ZeroVector; TArray<FTransform> Pews; };
	TArray<FChapel15> Chapels15;
	/** the list of 2026-12-03 (the second), PR 1 (RDList23a.cpp): the cathedral's nave furnished once. The room whose chapel furnishing
	 *  runs dry (its draws from the plan's stream made, its altar and pews not laid), -1 none; set by TownFurnish while it furnishes the
	 *  cathedral with rd.Pews23 on */
	int32 ChapelDry23 = -1;
	/** the cathedral's one set of pews in its nave, each at its mesh's own size, in rows either side of the aisle facing the altar at the
	 *  nave's front (the choir's end); recorded in Chapels15. In_ the way from the cathedral's door in. The pews laid */
	int32 CathedralNave23(int32 BI, const FVector& In_);
	/** the list of 2026-12-03 (the second), PR 6 (RDList23f.cpp): Heaven's floor plans. Each planned building's plan (PlanTown fits it:
	 *  HeavenPlanRooms23 lays its ground floor's rooms and doorways with the plan's AddRoomRect and AddEdge, as the castle's); FurnishPlan23
	 *  lays a storey's partitions (the ground floor's doors are the town's movers, the upper storeys' doorways open) and its rooms' furniture
	 *  by role, as the building's interior */
	TMap<int32, FRDBldPlan23> Plans23;
	/** each planned doorway's edge (EdgeKey) and the tile of the room it opens into: its leaf swings into that room (TownDoors, FMover::Swing23) */
	TMap<int64, FIntPoint> Swing23Room;
	/** the planned ground floors' kept tiles (local): their doorways and the ways to them; MarkBlocked and a made bed leave them walkable */
	TSet<FIntPoint> KeptLocal23;
	bool HeavenPlanRooms23(int32 BI, TFunctionRef<int32(int32, const FIntRect&, ERDRoomKind, FIntPoint)> AddRoom, TFunctionRef<void(FIntPoint, FIntPoint)> AddEdgeF);
	bool FitPlan23(int32 BI, FRDBldPlan23& P) const;
	FIntPoint PlanTile23(const FTownBld& B, const FRDBldPlan23& P, int32 A, int32 Bb) const;
	FVector PlanPoint23(const FTownBld& B, const FRDBldPlan23& P, float U, float V, float Z) const;
	float PlanYaw23(const FTownBld& B, const FRDBldPlan23& P, float Theta) const;
	void FurnishPlan23(int32 BI, int32 Storey);
	/** for the tests: a planned building's plan, storeys, rooms, doorways and walls between rooms (world, at each storey's floor):
	 *  "plan|<bi>|<kind>|<storeys>|<D>|<W>|<door b>|<mirror>|<core>", "storey|<k>|<name>|<rooms>|<doors>|<walls>|<pieces>|<z>",
	 *  "room|<k>|<i>|<section room>|<name>|<role>|<a0>|<a1>|<b0>|<b1>|<tiles>|<x>|<y>|<in x>|<in y>" (its middle; a tile inside its first door),
	 *  "door|<k>|<ra>|<rb>|<ax>|<ay>|<bx>|<by>|<the town's door, -1 none>", "wall|<k>|<ra>|<rb>|<ax>|<ay>|<bx>|<by>" (two tiles' middles),
	 *  "outer|<ax>|<ay>|<bx>|<by>|<door>" (inside, outside); "none" when the building has no plan */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List23") TArray<FString> GetBldRooms23(int32 BI) const;
	/** for the tests: "plans23|<on>|<buildings>|<planned>|<homes>|<houses>|<apartments>|<beds>|<offices>|<hotels>" and each planned
	 *  building "bld|<bi>|<kind>|<home kind>|<storeys>|<nx>|<ny>|<rooms>|<doors>" and each Heaven building "foot|<bi>|<kind>|<home>|<nx>|<ny>|<storeys>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List23") TArray<FString> GetPlans23() const;
	// ---- PR 8 (RDList23g.cpp): Heaven's houses (house-plan1), apartment buildings (apart-building-8floors / -1unit) and hotel
	// (architectural-floor-plan-drawing) planned; their rooms' furnishing, enclosures (baths, closets, the laundry), beds and households
	/** FitPlan23's branch for TK_Home and TK_Tavern (false for the other kinds) */
	bool FitHomes23(int32 BI, FRDBldPlan23& P) const;
	/** FurnishPlan23's rooms of the roles PR 8 plans (garage, living, kitchen, bedroom, unit, corridor, guest room, lobby, laundry) */
	void FurnishHomeRole23(FRDPlanFurn23& Cx, int32 R);
	TMap<int32, FRDHome23> Homes23;
	/** a resident of a planned home's bed: its household's (by the post nearest its own), a grown-up's double bed first, a child's own; -1 none */
	int32 HouseholdBed23(int32 Hb, const FVector& Post, bool bChild) const;
	/** one who sleeps in none of its building's beds: the planned hotel's drunk (its lying clip lay 30 cm over a mattress and half off it:
	 *  heaven16_sleep, sleep10), on a bedroll by the bar */
	bool NoBed23(int32 Hb, ERDTownRole TownRl) const;
	/** the apartment buildings' households: a household a unit (up to rd.AptHouseholds23 a building), their posts in its corridor (PlanHouseholds) */
	void UnitHouseholds23();
	int32 TownAptHouseholds23 = 0;
	/** for the tests: a planned home's or the hotel's "bed|<k>|<room>|<house>|<child>|<x>|<y>|<z>", "encl|<k>|<room>|<kind>|<x>|<y>|<pieces>",
	 *  "piece|<k>|<room>|<name>" (each piece laid by name), "household|<i>|<x>|<y>", "keeper|<x>|<y>|<desk x>|<desk y>|<front x>|<front y>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List23") TArray<FString> GetHomes23(int32 BI) const;
	// ---- PR 8 end
	// ---- PR 9 (RDList23h.cpp): Heaven's services' plans (the clinic, the bank, the market and shops, the gear shop, the barracks)
	/** a storey's plan of a service's building (FitPlan23 asks it for those kinds) */
	bool FitService23(int32 BI, const FRDBldPlan23& P, FRDPlanBuilder23& Pb, FRDPlanStorey23& Out) const;
	/** a room of a service's plan furnished (FurnishPlan23's rooms its own switch leaves); its counters' spots, keepers' posts and works */
	void FurnishService23(int32 BI, int32 K, int32 R, const FRDPlanKit23& Kit);
	/** a planned service's building: its counters, spots and works laid with its rooms (TownFurnish lays no service piece of its own) */
	bool ServicePlanned23(int32 BI) const;
	/** for the tests: "counter|<bi>|<kind>|<service>|<spot x>|<y>|<z>|<keeper x>|<y>|<yaw>|<piece>|<room>" and every piece laid
	 *  "p|<bi>|<storey>|<room>|<name>|<how: put, against, container>|<x>|<y>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List23") TArray<FString> GetServices23() const { return Services23; }
	TArray<FString> Services23;
	/** a stair core would be laid in it (the kind, its storeys, its state and size, the pieces, rd.Storeys20; RDHeaven20.cpp) */
	bool CoreWanted20(int32 BI) const;
	/** the forges of the set (the list of 2026-11-10: the generator's ForgePieces where they stand) and the one put by the anvil */
	TArray<FVector> ForgePoints;
	void EnsureForge();
	/** the list of 2026-11-16's fifth phase: the alchemist's and librarian's tables where they stand (recorded by AddPiece, in play
	 *  too for the saved start section); a dungeon's put by its anvil; a town building's after its furnishing */
	TArray<FVector> AlchemistPoints;
	TArray<FVector> LibrarianPoints;
	void EnsureTables14();
	void TownTables14(int32 BI);
	/** the list of 2026-11-10's fourth phase: the town's beds (where each stands, its yaw (its foot toward +X), its building, who
	 *  has it); the ones put in play for sleepers who had none (their meshes); the households' extra people planned */
	/** a made bed's tiles it blocked (freed with it: the townsfolk spawned again lay theirs afresh) */
	struct FTownBed { FVector At = FVector::ZeroVector; float Yaw = 0.f; int32 Bld = -1; int32 Taken = -1; bool bMade = false; TArray<int32> Blocks; };
	/** the made beds taken away: their meshes, footprints and blocked tiles (before the townsfolk are spawned again) */
	void ClearMadeTownBeds();
	TArray<FTownBed> TownBeds;
	UPROPERTY(Transient) TArray<TObjectPtr<class UStaticMeshComponent>> TownBedMeshes;
	int32 TownAdults2 = 0, TownHomeKids = 0, TownSquareKidsDropped = 0;
	/** a bed put in a building on a free tile of its rooms (no random draw); its index, -1 none */
	int32 AddTownBed(int32 Bld);
	/** the list of 2026-12-01: a bedroll (Town.Bedroll21, themed) laid where a sleeper with no bed sleeps, recorded as a made bed */
	int32 AddTownBedroll21(const FVector& At, float Yaw, int32 Bld);
	/** the households' second grown-ups and children (bMorePeople) */
	void PlanHouseholds();
	/** a piece FurnishWalls placed: where (its middle), its yaw, its size */
	struct FPlacedPiece { FVector At = FVector::ZeroVector; float Yaw = 0.f; FVector Size = FVector::ZeroVector; };
	TArray<FShelf> Shelves;
	/** the stair's mesh of blocks and wall (the list of 2026-11-10; tagged RDCastleStair), for the tests */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "RandomDungeon|Brokenspire") TObjectPtr<class UProceduralMeshComponent> CastleStairMesh;
	/** the castle's towers and stair (tests; world): "tower|<x>|<y>|<stair 0/1>", "stairdoor|<x>|<y>|<z>", "walkdoor|<x>|<y>|<z>",
	 *  "stairmid|<x>|<y>|<z>", "spiral|<start angle in the castle's frame>|<quarter turns>", "walk|<z>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") TArray<FString> GetCastleShapeLines() const;
	/** the containers' building (-1 none) and where each townsperson stands or walks (role, the point, the building, wander
	 *  radius cm) */
	/** (the list of 2026-12-03, items 16, 17: bKeepAt22, kept where posted though the tile holds furniture (a clerk behind a counter), and given
	 *  no round of work) */
	struct FTownPost { ERDTownRole Role = ERDTownRole::Townsfolk; FVector At = FVector::ZeroVector; float Yaw = 0.f; int32 Bld = -1; float Wander = 0.f; int32 Index = 0; bool bKeepAt22 = false; };
	/** the list of 2026-12-03 (items 16, 17), for the tests: each Heaven shop's, store's and bank's keeper's post and its counter or desk:
	 *  "clerk|<bld>|<kind>|<post x>|<post y>|<yaw>|<counter x>|<counter y>|<counter yaw>|<desk pieces>", the bank's then
	 *  "|<desk's footprint x>|<y>|<its depth>|<its width>|<in x>|<in y>|<door tile x>|<y>|<desk mesh>|<on the cross lane>" (RDList22d.cpp) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List22") TArray<FString> GetClerks22() const { return Clerks22; }
	TArray<FString> Clerks22;
	/** the list of 2026-12-03 (items 16, 17): a Heaven keeper's post set behind its counter (RDList22d.cpp); the bank's reception desk with
	 *  its computer laid beside the way in among the room's furniture (its service's furnishing), its keeper's post moved behind it */
	void Clerk22(int32 BI, FTownPost& P);
	void BankDesk22(int32 BI, int32 RI);
	/** the list of 2026-12-03b (docs/improvements23_plan.md, PR 5: the shimmer; RDList23e.cpp): an Ashenreach forge's or fire basket's
	 *  light tagged with how near it stands to a building's wall (rd.ForgeLights23 takes the near ones' shadows and most of their flicker);
	 *  each tick: Heaven's textures' origin (MPC_HV23, rd.HvOrigin23), the asphalt's old material (rd.HvAsphalt23 0), the forges' lights and
	 *  sparks (rd.ForgeLights23, rd.ForgeFx23) */
	void ForgeLight23(UPointLightComponent* L);
	/** the distance (cm) from a world point to the nearest building tile within 25 m (1e9: none) */
	float WallDist23(const FVector& World) const;
	void Shimmer23Tick(float Now);
	float Shimmer23Next = 0.f;
	/** for the tests: "shimmer23|<origin x>|<origin y>|<asphalt comps old>|<asphalt comps>|<forge lights>|<near>|<shadowless>|<sparks shown>|<sparks>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List23") FString GetShimmer23() const;
	/** the list of 2026-12-03 (item 13): whether a building's own door (and its partner leaf) stands open: 1 open, 0 shut, -1 no door */
	int32 OuterDoorOpen22(int32 BI) const;
	TArray<FTownPost> TownPosts;
	/** the building a world point is in (-1: outdoors) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") int32 TownBuildingAt(FVector Location) const;
	/** the list of 2026-12-03 (items 14, 15), for the tests: each building's style ("i|style|kind"; Heaven's facings 7 to 15) (RDList22b.cpp) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List22") TArray<FString> GetTownStyles22() const;
	/** the building's kind name ("smithy", "home"...) */
	static FString TownKindName(uint8 Kind);
	/** a boarded house's boards are pried loose (F at its door): its door opens from then on */
	bool PryBoards(int32 Bld);
	/** the door of a boarded house that is still boarded (-1: none) */
	int32 BoardedDoorBld(int32 Door) const;
	/** a walk from L along Dir (Reach on): the door on the edge to the next tile, if closed, is opened (Opener L): -1 none in the
	 *  way (or open), 0 being opened (wait for it), 1 boarded (it never opens). The townsfolk's walks and the showcase tour */
	int32 OpenDoorAhead(const FVector& L, const FVector& Dir, float Reach, bool bByMonster);
	int32 OpenGateAhead21(const FVector& L, const FVector& Dir, float Reach, bool bByMonster);
	/** a door's index on the edge between two tiles (the town's walk test) */
	TArray<FVector> GetTownDoorPoints() const;

	// ---- interaction (doors, containers)
	/** nearest door / container within MaxDistance: returns distance (or 1e9) */
	float FindNearestInteractive(const FVector& From, float MaxDistance, bool& bDoor, int32& Index) const;
	/** opener: who is pushing (the door swings away) */
	void ToggleDoor(int32 Index, const FVector& Opener, bool bByMonster = false);
	/** tests: a door pushed by her from Opener, as F does (a locked room's door stays as it is) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") void PushDoor(int32 Index, FVector Opener) { if (Doors.IsValidIndex(Index)) ToggleDoor(Index, Opener); }
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") void ToggleContainer(int32 Index);
	bool IsDoorOpenIndex(int32 Index) const;
	/** open or opening (target) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") bool IsTargetOpen(bool bDoor, int32 Index) const;

	// ---- the list of 2026-11-22's caves (RDCave16.cpp): a test's lines of the set's kit pieces and walkable tiles (the generator's
	// GetCavePieces16 / GetCaveTiles16 say what they hold)
	TArray<FString> CavePieces16() const;
	TArray<FString> CaveTiles16() const;
	/** the floor's height over the set's at a tile (the kit's rooms are uneven, its tunnels climb; 0 off the cave) */
	float CaveFloorAt16(FIntPoint Local) const { return In(Local) && CaveZ16.IsValidIndex(Idx(Local)) ? CaveZ16[Idx(Local)] : 0.f; }
	/** the floor near a tile she may stand on off the tiles (FloorZAt's, the safety net's) */
	float CaveFloorNear16(FIntPoint Local) const;
	/** the list of 2026-12-01 (RDCave21.cpp): the set's walkable points traced for holes (ProbeCaveHoles21's lines); the first room's way out */
	TArray<FString> CaveHoles21(float Step) const;
	bool CaveExitOf21(FVector& At, FVector2D& Out) const { At = CaveExitAt21; Out = CaveExitOut21; return bCaveExit21; }
	/** the list of 2026-12-01: the first room's flattest stretch of wall for the way out (its foot in the world, the way into the wall) */
	bool CaveWallExit21(FVector& Face, FVector& OutDir) const;
	/** the list of 2026-12-03b (RDList23c.cpp): the shell's cap standing within Within cm of a point (world), or none */
	class UStaticMeshComponent* CaveCapNear23(const FVector& At, float Within) const;
	/** how long the set's plan took (ms; the planner runs in one frame) */
	double PlanMs16 = 0.0, PlanStepMs16 = 0.0;

	// ---- monsters (tile pathing)
	FIntPoint WorldToLocal(const FVector& L) const;
	FVector LocalToWorld(FIntPoint T) const;
	bool IsWalkable(FIntPoint Local) const;
	/** door index on the edge between two adjacent local tiles (-1 if none) */
	int32 DoorBetween(FIntPoint A, FIntPoint B) const;
	bool FindPath(FIntPoint From, FIntPoint To, TArray<FIntPoint>& Out) const;
	FIntPoint RandomRoomTile(FRandomStream& R, int32 NotRoom = -1) const;
	int32 RoomAtLocal(FIntPoint Local) const;
	/** the catacombs: a local tile's floor over the set's (a stair's rise there; 0 off the stairs) */
	float StairRiseAt(FIntPoint Local) const { return IsStairTile(Local) ? StairZ[Idx(Local)] : 0.f; }
	/** the floor's height in the world under a point of the set (its own floor, or the stair's ramp there) */
	float FloorZAt(const FVector& P) const;

	// ---- map
	FRDSectionMap BuildMapData() const;

	/** the port's harbour (the list of 2026-11-11: the water under her, the ramps' lines for the tests) */
	bool HasHarbour() const { return TownHarbour.Area() > 0; }
	bool IsHarbourWaterTile(const FIntPoint& Local) const { return InHarbourWater(Local); }
	const TArray<FVector>& GetRampFeet() const { return TownRampFeet; }
	const TArray<FVector>& GetRampTops() const { return TownRampTops; }

	/** the list of 2026-11-22's seventh phase (RDList16e.cpp): a town building's interior (what TownFurnish lays in it) in instanced
	 *  components of its own, keyed by building, mesh (or a piece's own material) and collision, so the engine's occlusion culling
	 *  hides what its walls hide and the game's own rule can hide it whole; culled from 40 m (its small clutter from 25 m); its
	 *  windows (their middle on the wall, their way out) for the rule's sight lines */
	int32 Bld16 = -1;
	TMap<FString, UInstancedStaticMeshComponent*> HismsBld16;
	TMap<FString, TArray<FTransform>> PendingBld16;
	TMap<int32, TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>>> TownBldIsm16;
	/** (the list of 2026-11-27: the window's piece and its transform, for its boards (RDList18b.cpp)) */
	struct FTownWin16 { int32 Bld = -1; FVector At = FVector::ZeroVector, Out = FVector::ForwardVector; FName Piece; FTransform Xf; };
	TArray<FTownWin16> TownWindows16;

	// ---- the list of 2026-12-05, PR 6 (RDList24f.cpp): the square's crowd's ground
	/** why a point is no crowd ground within R cm ("" it is): off the square, an unwalkable tile, a footprint, a stand, a post, a door */
	FString CrowdWhy24(const FVector& P, float R) const;
	bool CrowdFree24(const FVector& P, float R) const { return CrowdWhy24(P, R).IsEmpty(); }
	/** a straight way free every 40 cm */
	bool CrowdSegFree24(const FVector& A, const FVector& B, float R) const;
	/** a way over the square's free tiles (8 ways, its corners pulled straight), A and B included */
	bool CrowdTilePath24(const FVector& A, const FVector& B, TArray<FVector>& Out) const;
	/** the ground's height under a point (the town's lift) */
	float CrowdGroundZ24(const FVector2D& P) const;
	/** a building's walls between the camera and a point (the town's buildings' boxes, their storeys' height) */
	bool CrowdSightBlocked24(const FVector& Cam, const FVector& P) const;
	/** the square's waypoints: the stands' fronts (and the way each faces), round the well, the roads' mouths at its edge, free tiles */
	void CrowdPoints24(TArray<FVector>& Stalls, TArray<float>& StallYaw, TArray<FVector>& Wells, TArray<FVector>& Mouths, TArray<FVector>& Free) const;
	/** (the footprints near the square, and the square's free tiles, gathered again when the town's footprints change) */
	mutable TArray<int32> CrowdFeet24, CrowdSpots24, CrowdPosts24, CrowdWorks24; mutable TSet<FIntPoint> CrowdDoors24; mutable uint32 CrowdFeetN24 = 0; mutable TArray<uint8> CrowdGrid24;
	void CrowdCache24() const;
	/** (PR 8: whether the straight way from a square's tile's middle to its neighbour's is free, by tile and way; kept while CrowdFeetN24 holds) */
	mutable TMap<int32, uint8> CrowdEdge24; mutable uint32 CrowdEdgeKey24 = 0;

	// ---- the list of 2026-12-07, PR 10 (RDList25h.cpp): the wanderers' streets
	/** why a point is no ground for a wanderer within R cm ("" it is): in the square the crowd's rule (CrowdWhy24); elsewhere off the open
	 *  ground, a blocked tile, off the cobbled streets (bPave, Heaven: off the pavement), a footprint, a spot (a stand, a well, a rune circle),
	 *  a post, a place of work, a doorway */
	FString WanderWhy25(const FVector& P, float R, bool bPave) const;
	/** a straight way free every 40 cm by WanderWhy25 */
	bool WanderSegFree25(const FVector& A, const FVector& B, float R, bool bPave) const;
	/** the main streets out of the square, north, south, east and west: each the way over the street's tiles (a search kept to their middle)
	 *  from the square to its farthest tile that way, near the wall or the gate */
	void WanderWays25(bool bPave, TArray<FRDWanderWay25>& Out) const;
	/** what WanderWhy25 reads near a tile (footprints, spots, posts, places of work, doorways: an index list a tile), made again when they change */
	mutable TArray<TArray<int32>> WanderGrid25; mutable uint32 WanderGridKey25 = 0;
	void WanderCache25() const;
	/** the key WanderCache25 is made for (the things it reads, counted) */
	uint32 WanderKey25() const;
	/** what stands there, measured: a 50 cm cell of the ground under a body at P (radius R) is solid when anything static of the world is
	 *  in it from 50 to 170 cm over the town's ground (a raised platform, a bench, a bin, a post, an awning low over the pavement); each cell
	 *  asked once while WanderKey25 holds */
	bool WanderSolid25(const FVector& P, float R) const;
	mutable TMap<int64, uint8> WanderSolidCells25; mutable uint32 WanderSolidKey25 = 0;

	// ---- the list of 2026-12-05, PR 9 (RDList24i.cpp): the squares' places of work (laid in play after the furnishing, off the plan's streams)
	/** why a point is no ground for a place of work within R cm ("" it is): off the town (or, bSquare, off the square), an unwalkable or blocked
	 *  tile, a road's tile in the square (bRoads: only a road's middle line), a mouth of the square's roads, a footprint, a stand and its keeper's room, a spot (the well's), a post,
	 *  a place of work, before a door */
	FString Work24Why(const FVector& P, float R, bool bSquare, bool bRoads = false) const;
	/** a piece laid for a place (play only, a component of its own: no saved build holds it), its footprint into the town's (the crowd keeps
	 *  off it) and its tile blocked for the paths; none when the piece is missing */
	UStaticMeshComponent* AddWork24Piece(FName Piece, const FVector& At, float Yaw);
	/** everything the last laying made taken away (its pieces, footprints, blocked tiles and places of work) */
	void ClearWork24();
	/** what was laid (tests): a place's kind (a piece's "piece:<name>"), where, its place of work (-1 a piece), the pieces, what it is by
	 *  ("trough", "well", "stand"...; a piece's "laid" or "missing") */
	struct FWork24Place { FName Kind; FVector At = FVector::ZeroVector; float Yaw = 0.f; int32 Work = -1; TArray<FName> Pieces; FString Where; };
	TArray<FWork24Place> Work24Places;
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Work24Meshes;
	TArray<int32> Work24Blocked;
	/** the square's ways out (a road's tile just past its edge): where a worker with no home walks off at dusk and comes back in the morning */
	TArray<FVector> Work24Exits;

	// ---- the list of 2026-12-05, PR 10 (RDList24j.cpp): the square's clutter (laid in play by ARDSquareLife24, off the plan's streams)
	/** why a point is no ground for a piece of clutter within R cm ("" it is): Work24Why's rule in the square (bFlat: a road's tiles allowed but its
	 *  middle line) with the clutter's own footprints left out, and the crowd's ways in kept: round the well (its ring of waypoints), a stand's front */
	FString Clutter24Why(const FVector& P, float R, bool bFlat, bool bStallTiles26 = false, bool bPost29 = false) const;          // (bStallTiles26: a tile blocked by a market stand's own footprint is no refusal (list 26, PR 7's vendors); bPost29: a post's foot (the list of 2026-12-17, PR 2): the square's ways (off the square, the roads, their mouths, the places of work) asked of no post, so they hide none of the rest)
	/** a solid piece's footprint into the town's ("Clutter24.<kind>": the crowd and the places of work keep off it) */
	void AddClutter24Foot(FName Kind, const FVector& At, float R);
	/** every "Clutter24." footprint taken out of the town's (the crowd's ground gathered again); how many were there */
	int32 ClearClutter24Feet();
	int32 CountClutter24Feet() const;
	/** a hash of what the town laid round the square but the clutter (its other footprints, the blocked tiles of the places of work and events) */
	uint32 TownRound24() const;
	/** the square's walls: each square tile's edge against a building (its middle on the wall's line), the way out of the wall, the building */
	void SquareWalls24(TArray<FVector>& At, TArray<FVector>& Out, TArray<int32>& Bld) const;
	/** the building whose rectangle holds a tile (-1 none) */
	int32 BldAtTile24(FIntPoint T) const;
	float TileSize24() const;
	// ---- the list of 2026-12-05, PR 8 (RDList24h.cpp): the footprints of what the square's things happening laid (a performer's place, the
	// puppet booth, the stocks, pillory and gallows): into the town's (the crowd and the places of work keep off them), a tile blocked for
	// the paths where bBlock; all taken away again by ClearEvent24
	void AddEvent24Foot(const FVector& At, const FVector2D& Half, float Yaw, FName Name, bool bBlock);
	void ClearEvent24();
	TArray<int32> Event24Blocked;
	// ---- the list of 2026-12-09, PR 5 (RDClutter26.cpp): the clutter's foundations, the town read for ARDClutter26
	/** the town's own zones as points (RDClutter26.h: a dock's edge, a wall's foot, a facade, a doorway, an alley, a window, a stand's surround, the
	 *  square), their place, way out, zone and building; their distances are the clutter's (ARDClutter26::PointAttrs) */
	void Clutter26Zones(TArray<struct FRDClutterPoint26>& Out) const;
	/** a point's tile ("" it is ground for clutter): off the town, no ground (a dock's pier allowed with Flags 2, a wall's with 4), not the open
	 *  ground, outside the wall, the harbour's water */
	FString Clutter26TileWhy(const FVector& P, uint32 Flags) const;
	/** a footprint of the town's within R of a point (the clutter's own "Clutter26." left out: the clutter keeps its own apart), "" none */
	FString Clutter26FootWhy(const FVector& P, float R) const;
	/** the harbour's water's distance from a point (cm; a pier's deck its edge's; 1e5 no harbour) */
	float Clutter26WaterDist(const FVector& P) const;
	/** the walked lanes' cores (world, z 0): the streets' middles (130 cm short of their edges), the earth roads and lanes (TownPaths), the doors'
	 *  ways out (two tiles), the piers' middles; their half widths; their kinds (0 street, 1 path, 2 door, 3 pier) */
	void Clutter26Lanes(TArray<FVector>& A, TArray<FVector>& B, TArray<float>& Half, TArray<uint8>& Kind) const;
	/** a solid piece's footprint into the town's ("Clutter26.<kind>": the crowd and the places of work keep off it); all taken out again */
	void AddClutter26Foot(FName Kind, const FVector& At, float R);
	int32 ClearClutter26Feet();
	// ---- the list of 2026-12-09, PR 6 (RDClutter26Docks.cpp): Graymourne's docks read for the clutter
	/** the harbour (RDClutter26Docks.h's FRDDocks26: the main quay's edge, the piers, ramps, gangplanks, the quay's way, the band of quay ground);
	 *  bOk false where there is no harbour */
	void Clutter26Docks(struct FRDDocks26& Out) const;
	/** the docks' walked ways, added to Clutter26Lanes: a ramp's head, a gangplank's landing, a pier's root (kind 4), the quay's way (kind 5) */
	void Clutter26DockLanes(TArray<FVector>& A, TArray<FVector>& B, TArray<float>& Half, TArray<uint8>& Kind) const;

protected:
	virtual void BeginPlay() override;
	virtual void Destroyed() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	struct FRoom
	{
		FIntPoint Min, Max;       // local tiles, max exclusive
		ERDRoomKind Kind = ERDRoomKind::Junction;
		int32 Block = 0;
		FIntPoint Lane;           // local tile: centre row (Y) and centre column (X) kept free (door lines)
		bool bDoorSide[4] = { false, false, false, false };    // -X, +X, -Y, +Y
		uint8 Shape = 0;          // mistward: 0 rect (see RDShapeName)
		uint8 Ceil = 0;           // mistward5: its ceiling's style (RDCeilNames), how high a vault rises (cm)
		float CeilRise = 0.f;
		ERDRoomKind KindBefore26 = ERDRoomKind::Junction;          // the list of 2026-12-09: its kind before AssignSpecialRooms made it special
	};
	/** mistward5: each room's ceiling style (its own stream after the plan) */
	void StyleCeilings();
	/** mistward5: the vaults, ribs and beams of the styled rooms (static build), from where their walls end */
	void ShellVaults();
	/** the top of each room's walls as stacked (a vault springs from there) */
	TArray<float> RoomWallTop;
	/** a vault's height over the floor at P in room RI (-1: the room has none) */
	float VaultHeightAt(int32 RI, const FVector& P) const;
	/** the vault's shape at (U, V) in -1..1 across the room: 0 at its walls, 1 at its crown */
	static float VaultShape(uint8 Style, float U, float V, bool bAlongX);
	/** mistward: a room tile's ceiling height (0: the room's or hallway's own) */
	TArray<float> CeilH;
	float CeilAt(FIntPoint T) const;
	/** the catacombs (the generator's bTierFloors, 2026-11-06): a hallway's stair up to the shallower set beyond the border, its
	 *  tiles' floor over the set's (the tile's middle) and the side of the tile it rises toward (255: no stair) */
	TArray<float> StairZ;
	TArray<uint8> StairSide;
	/** the stair's length in tiles and its rise over one tile, as the plan laid it (the ramp, the safety net and the tile
	 *  heights all read these) */
	int32 StairLen = 4;
	float StairRise = 0.f;
	bool IsStairTile(FIntPoint T) const { return In(T) && StairSide.IsValidIndex(Idx(T)) && StairSide[Idx(T)] != 255; }
	/** mistward: the room's shape cut out of its rectangle (tiles outside it void), the ceiling heights of the shapes that rise */
	void ShapeRoom(FRandomStream& R, int32 RI);
	/** mistward: a piece of the set's theme ("<Theme>.<Name>") or else the plain one, and the name that resolves to */
	const FRDPiece* Pc(FName Name) const;
	FName PcName(FName Name) const;
	/** Heaven's theme, or the fortress's Office (the list of 2026-11-22's phase 26): modern lamps, no fires, upright locker doors, the containers' words */
public:
	bool IsModernTheme26() const { return Theme == FName(TEXT("Heaven")) || Theme == FName(TEXT("Office")) || IsBunkerTheme34(); }
	/** the list of 2026-12-28, PR 11: a bunker's halls (988): lamps, no fires, upright locker doors, the containers' words, as the offices' */
	bool IsBunkerTheme34() const { return Theme == FName(TEXT("Bunker")) || Theme == FName(TEXT("BunkerDeep")); }
public:
	// ---- the list of 2026-11-22's phase 27: an open theme (the fortress's alien tiers; RDAlien27.cpp)
	bool IsOpenTheme27() const;
	void AlienSolid27(FIntPoint T);
	int32 AlienCluster27(FRandomStream& Ra, const FVector& At, bool bBlocking, int32 RI);
	void AlienDress27(int32 RI);
	void AlienCorridor27(int32 CI);
	void AlienSeal27(const FVector& Border, const FVector& Out);
	/** for the tests: "open=|ground=|blockers=|rocks=|clusters=|parts=|blocking=" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Alien27") FString GetAlienStats27() const;
	/** for the tests: the blocking clusters' places */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Alien27") TArray<FVector> GetAlienBlocking27() const { return AlienBlocking27; }
	/** for the tests: is the tile under this point blocked for the monsters' paths */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Alien27") bool IsTileBlocked27(FVector At) const;
	int32 AlienGround27N = 0, AlienBlockers27N = 0, AlienRocks27N = 0, AlienClusters27N = 0, AlienParts27N = 0, AlienPartsPlaced27N = 0;
	/** for the tests: is the tile under this point walked ground (a tile of the plan, not blocked by furniture) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Alien27") bool IsWalkableAt27(FVector At) const { return IsWalkable(WorldToLocal(At)); }
	/** for the tests: the seals' places at the border, and their kinds */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Alien27") TArray<FVector> GetSealPoints27() const { return SealAt; }
	/** for the tests: each doorway of a room (not a junction): the room's tile and the path's tile beyond it, as world points */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Alien27") TArray<FVector> GetDoorways27() const;
	TArray<FVector> AlienBlocking27;
private:
	/** PcName's answers for the theme they were found for (a name formatted and looked up once per piece name, not per piece) */
	mutable TMap<FName, FName> ThemeNames;
	mutable FName ThemeNamesOf;
	/** mistward (bTidyFurniture): footprints placed in the room being furnished; a container's way in */
	struct FFoot { FVector2D C; FVector2D H; float Yaw = 0.f; bool bAccess = false; FName Name; };
	TArray<FFoot> Feet;
	/** the town's every footprint and container's way in, kept past each room's furnishing (the list of 2026-11-10: a bed put
	 *  for a sleeper goes on none of them: PR #41's review) */
	TArray<FFoot> TownFeet;
	int32 FurnRoom = -1;
	bool FootFree(const FVector& Loc, float Yaw, const FVector2D& Size, bool bAccess) const;
	/** the list of 2026-12-28, PR 9: a piece that stands in a doorway's way in moved into the room until she can pass; false: there is no room for it */
	bool ClearOfDoors34(const struct FRDPiece* P, FTransform& T, int32 RI) const;
	void DoorWays34(int32 RI, TArray<FVector2D>& Mids, TArray<FVector>& Ins) const;
	/** a vault nobody has opened yet: no way leads through it (RDList34i.cpp) */
public:
	bool VaultShut34(int32 Room) const;
	FVector OnFloor34(int32 Room, const FVector& P, bool bInRoom, int32& Moved) const;
private:
	FVector Moved34 = FVector::ZeroVector;          // (how far the last piece laid was moved so: what stands on it or by it goes with it)
	bool bRefused34 = false;          // (the last piece was refused by this rule alone: what is drawn after it is drawn all the same, or every later room of the set would be another)
	/** on the room's own floor (every tile under it is the room's) */
	bool OnRoomFloor(const FVector& Loc, float Yaw, const FVector2D& Size, int32 RI) const;
	void AddFoot(const FVector& Loc, float Yaw, const FVector2D& Size, bool bAccess, FName Name);
	/** a piece's footprint as built: its nominal size, or its mesh's box where that is bigger (a table's top, a wardrobe's
	 *  cornice), centred where the box is; and how far its front (+X) reaches from where it is placed */
	void FootOf(const struct FRDPiece* P, const FTransform& T, FVector& OutCenter, FVector2D& OutSize, float& OutFront) const;
	bool bCensus = false;
	int32 CensusChests = 0;
	void BuildShellCensus(FRandomStream& R);
	/** mistward: actors of its own (prisoners, the teleporter pad), gone with it */
	UPROPERTY(Transient) TArray<TObjectPtr<AActor>> MistActors;
	/** mistward: its traps, prisoners and pad (after the furniture, from streams of their own) */
	void PlaceTraps();
	void PlaceCellOccupants();
	void PlacePad();
	void BuildTrapVisual(int32 Index);
	struct FCorr { FIntPoint Min, Max; bool bHoriz = true; int32 Theme = 0; };
	struct FMover
	{
		USceneComponent* Pivot = nullptr;
		TArray<UStaticMeshComponent*> Parts;
		FQuat Closed = FQuat::Identity;
		FVector Axis = FVector::UpVector;
		float OpenAngle = 95.f;
		float Alpha = 0.f, Target = 0.f;
		bool bDoor = false, bCell = false;
		bool bByMonster = false;
		float MonsterCloseTimer = 0.f;
		FString Kind;
		FVector Center = FVector::ZeroVector;
		FVector Normal = FVector::ZeroVector;   // doors: leaf normal (world) when closed
		float LeafSign = 1.f;                    // doors: +1 when the leaf extends along +Y of its pivot
		/** the list of 2026-12-03 (the second), PR 6: a planned building's inner door swings always one way (+1 / -1 the side it is opened
		 *  from as ToggleDoor reads it), into its room, never into the hall it opens on; 0 away from whoever opens it */
		int8 Swing23 = 0;
		FIntPoint TileA = FIntPoint(-1), TileB = FIntPoint(-1);
		int32 Partner = -1;                      // double door / wardrobe partner
		bool bLooted = false;                    // containers: opened once (what it held was found)
		/** improvements7: a part that slides up instead of turning (the town gate's portcullis): LiftZ cm at open, from where
		 *  its pivot was closed */
		bool bLift = false;
		float LiftZ = 0.f;
		FVector ClosedLoc = FVector::ZeroVector;
		/** improvements7: a lever's mover: pulling it moves this other door (the portcullis) the same way */
		int32 Link = -1;
		/** the list of 2026-11-22's phase 21: what she is told it is ("fridge"), where it is not its kind's word */
		FString Word;
	};
	struct FFlicker { UPointLightComponent* Light; float Base; float Phase; float Amount; };
	// ---- Brokenspire (RDTownPlan.cpp)
	void PlanTown(FRandomStream& R);
	/** the town's static part, a building / the outdoors at a time (static build): NextRoom counts buildings, NextCorr the
	 *  outdoor steps */
	void TownShellBuilding(int32 BI);
	/** the castle's outside (RDTownPlan.cpp): its towers' places, the void under them and the path to the stair turret (the
	 *  plan; no draws), an outer wall segment (Castle Forge's: slits, windows, the walk's strip, the battlements), the towers */
	void CastleTowersPlan();
	float CastleWalkTop() const;
	void CastleOuterFace(const FVector& Edge, const FVector& OutW, float Yaw, float T, float Z0, float Z1, const FIntPoint& Tl, int32 Side, bool bOverDoor);
	void CastleTowersBuild(const FTownBld& B);
	/** the castle's stair from its wing up to the wall walk, its stairwell's balustrade on the walk (the third list) */
	void CastleStairPlan();
	void CastleStairBuild();
	/** Vel Morrath's holy city (RDHoly.cpp, 2026-11-06): the cathedral's shell (its rooms' walls of their heights, the outer
	 *  stone and its tall windows, the vaults, the gabled roofs, the bell towers and their spires, the arch of the stair down);
	 *  a gabled roof of a style's pieces over a rectangle of tiles */
	void CathedralShell(int32 BI);
	void HolyGable(const FIntRect& Rc, float Top, const TCHAR* Style);
	/** Ashenreach's forge city (2026-11-07, RDForge.cpp): the besieged foundry's shell, and what stands on its square: the
	 *  guild's great anvil, an open forge (its fire, sparks, smoke and the work at it), an ore cart on its rails, a stretch of
	 *  the barricade before the foundry */
	/** Graymourne's port (2026-11-07, RDPort.cpp): its inner harbour (local tiles; empty: none) and its piers, the harbour's
	 *  water and the blockers along the quay and the piers, the things on the harbour's spots, the sewer gate in the sluice house */
	FIntRect TownHarbour;
	TArray<FIntRect> TownPiers;
	void HarbourBuild();
	void PortSpotBuild(const FTownSpot& Sp);
	/** the list of 2026-12-01, PR 9 (RDPort21.cpp): a ship spot's ship of 955's: its place (its origin on the waterline it rides at), half
	 *  length and beam, kind and the gangplank's two ends; whether a line passes within Margin of any ship's hull; the ship laid
	 *  (public: the generator's GetShips21 reads the ships' places for the tests) */
public:
	bool ShipXf21(const FTownSpot& Sp, FTransform& Xf, FVector2D& Half, FString& Kind, FVector& PlankA, FVector& PlankB) const;
	bool NearShip21(const FVector& A, const FVector& B, float Margin) const;
	bool ShipBuild21(const FTownSpot& Sp);
private:
	void SewerGateBuild(int32 BI);
	bool InHarbourWater(const FIntPoint& T) const;
	/** the list of 2026-11-11: whether the harbour is open to the sea (the generator's bPortWaterOpen) and a world point is within
	 *  Reach cm of its rectangle (no town wall or tower stands there) */
	bool NearOpenHarbour(const FVector& W, float Reach) const;
	/** the harbour's walked floor under its water (cm, the section's): 1.7 m under the quay, 2.5 m with the harbour open to the
	 *  sea, where she swims (the user's of 2026-11-12: 140 cm of water, deeper than her swimming's 120) */
	float HarbourFloorZ() const;
	/** tests: the ramps up out of the harbour (world: foot in the water, top on the quay) */
	TArray<FVector> TownRampFeet, TownRampTops;
	void FoundryShell(int32 BI);
	/** Kethrys Spire's mage city (the list of 2026-11-08b, RDMage.cpp): the black tower (its gatehouse and hall, the round tower
	 *  over the hall, its cap, the sealed gate), a rune circle or a crystal pylon outdoors, a laboratory's cauldrons and tables */
	void SpireShell(int32 BI);
	void MageSpotBuild(const FTownSpot& Sp);
	void MageLabBuild(int32 BI);
	/** Heaven's modern city (the list of 2026-11-08b, RDHeaven.cpp): the research facility, a flat roof (a tower's floors over
	 *  its lobby), the streets' asphalt and paving, a street light or a street's furniture, the shield and the traffic */
	void ResearchShell(int32 BI);
	void ModernRoof(int32 BI, float Top);
	void HeavenStreets();
	void HeavenSpotBuild(const FTownSpot& Sp);
	void HeavenWorks();
	void TickHeavenCars(float Dt, const FVector& Her);
	void ForgeAnvilBuild(const FTownSpot& Sp);
	void OpenForgeBuild(const FTownSpot& Sp, bool bWork = true);
	void OreCartBuild(const FTownSpot& Sp);
	void BarricadeBuild(const FTownSpot& Sp);
	void TownOutdoors(FRandomStream& R, int32 Step);
	/** the town's life (the third list): gardens, pens, cooking fires with a pot or a spit, by the homes; the places of work */
	void TownLife(FRandomStream& R);
	/** the short grass and the small bushes on the free ground */
	void TownGrass(FRandomStream& R);
	static constexpr int32 TownOutdoorSteps = 8;
	void TownFurnish(FRandomStream& R, int32 BI);
	void TownDoors();
	void TownGround();
	/** the list of 2026-11-04 (RDTown7.cpp): the ground's lift field from what stands where (after the town's life, before the
	 *  trees and the grass, which then stand on it) */
	void TownLiftPlan();
	/** the gate's portcullis as a door that lifts, a lever each side of it (interactive build) */
	void TownGateWorks();
	/** food set out on a table's top at Top (bread, cheese, apples: the kit's), taken with F */
	void TownFoodOn(FRandomStream& R, const FVector& Top, float Yaw);
	/** a swinging gate in a pen's fence: a fence segment hinged at its end (interactive build) */
	void TownPenGate(const FVector& HingeW, float Yaw, float Len);
	/** the list of 2026-12-01 (RDTown7.cpp): the cemetery's gate on a hinge, solid, opened with F */
	void CemeteryGate21(const FVector& HingeW, float Yaw, float Len);
	/** a single door leaf on a building's doorway (the kit's door piece, its hinge) */
	void AddTownDoor(int32 BI, FIntPoint RoomTile, FIntPoint OutTile, FName Piece, int32 Room);
	/** the pieces of a building's style ("Town.<Style>_<Part>") */
	FName TownPiece(const FTownBld& B, const TCHAR* Part) const;
	/** House Forge's kit at a building's frame: a point in it (x along its door's outward way, y across), its yaw */
	FVector TownBldPoint(const FTownBld& B, float X, float Y, float Z) const;
	float TownBldYaw(const FTownBld& B) const;
	/** boarded houses' planks (their components, hidden when pried loose) */
	TMap<int32, TArray<TWeakObjectPtr<UStaticMeshComponent>>> TownBoards;
	/** pieces drawn in a material of their own (the burned houses): one instanced component per piece name */
	TMap<FName, UInstancedStaticMeshComponent*> HismsMat;
	TMap<FName, TArray<FTransform>> PendingMat;

	// plan (pure function of Coord + Seed)
	int32 N = 84;
	TArray<FRoom> Rooms;
	TArray<FCorr> Corrs;
	TArray<uint8> Type;        // 0 void, 1 room, 2 hallway
	TArray<int16> Owner;       // room index, or 1000 + hallway index
	TArray<uint8> Blocked;     // furniture on the tile (monster pathing)
	/** the list of 2026-12-03 (item 10): a tile of cave room J a tall solid rock may stand on (against a wall straight beside it, its
	 *  room's other tiles round it still joined without it, clear of its openings and of what is laid); the way from its middle to
	 *  those walls (the sum of the straight ways to its wall neighbours, flat, unit; zero when it is not such a tile); the rocks laid
	 *  solid and those left out for want of such a tile (RDList22.cpp) */
	bool CaveRockTileOk22(int32 J, const FIntPoint& Tl) const;
	FVector CaveRockWallWay22(const FIntPoint& Tl) const;
	int32 CaveRocksSolid22 = 0, CaveRocksMoved22 = 0, CaveRocksBand22 = 0;
	/** the solid rocks' components, a mesh each (the soft ones stay in CaveDressIsm16); made on the first instance */
	TMap<UStaticMesh*, TObjectPtr<class UInstancedStaticMeshComponent>> CaveDressIsmSolid22;
	class UInstancedStaticMeshComponent* CaveSolidIsm22(UStaticMesh* M);
	/** a room's tall rocks as the dressing drew them (its draws made in its order), laid after the furnishing (CaveRocksLay22, before the
	 *  monsters): its containers and anvil are on their tiles then, and every tile a rock's box covers is blocked for what comes after */
	struct FCaveRock22 { UStaticMesh* Mesh = nullptr; int32 Room = -1; FIntPoint Tile = FIntPoint::ZeroValue; float Scale = 1.f; float Yaw = 0.f; };
	TArray<FCaveRock22> CaveRocksPending22;
	void CaveRocksLay22();
	TMap<int64, int32> DoorEdges;
	TArray<FIntPoint> Portals; // local tiles of hallway ends on the border

	// build state
	bool bBuildStatic = true, bBuildInteractive = true;
	bool bNoBlock = false;          // hallway decoration: never blocks a tile (1-tile passages)
	bool bBuilding = false;
	int32 NextRoom = 0, NextCorr = 0;
	FRandomStream GenR;
	double GenStart = 0.0, ShellMs = 0.0, FurnishMs = 0.0;
	int32 GenTicks = 0;
	TArray<FBox2D> QuadBoxes;       // furnishing: the current room's quadrants (between the lanes and the walls)
	TMap<UStaticMesh*, UInstancedStaticMeshComponent*> Hisms;
	TMap<UStaticMesh*, UInstancedStaticMeshComponent*> HismsNoCol;
	TMap<UStaticMesh*, TArray<FTransform>> Pending, PendingNoCol, PendingHidden;
	TMap<UStaticMesh*, UInstancedStaticMeshComponent*> HismsHidden;
	/** (2026-11-29) a closed building's floor and storeys: hidden collision that ignores the camera (PR #156's review: a hidden slab got
	 *  no see-through proxy and stopped the camera under Heaven's upper storeys) */
	TMap<UStaticMesh*, TArray<FTransform>> PendingInner17;
	TMap<UStaticMesh*, UInstancedStaticMeshComponent*> HismsInner17;
	TArray<FMover> Doors;
	TArray<FMover> Containers;
	TArray<FFlicker> Flickers;
	TArray<FTransform> MonsterSpawns;
	UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> SealComps;
	TArray<FVector> SealAt;
	TArray<int32> SealKinds;

	int32 Idx(FIntPoint T) const { return T.Y * N + T.X; }
	bool In(FIntPoint T) const { return T.X >= 0 && T.Y >= 0 && T.X < N && T.Y < N; }
	// ---- the caves (RDCave16.cpp): the set laid by the cave planner instead of Plan's rooms and hallways
	/** a kit room laid in the set: its kit entry, the tile its mesh's pivot stands on, its quarter turns, its pivot's height over
	 *  the set's floor, which of its openings a tunnel took */
	struct FCavePlace16 { int32 Kit = -1; FIntPoint At = FIntPoint::ZeroValue; int32 Turn = 0; float Z = 0.f; TArray<bool> Used; TArray<FVector> JAt; TArray<FVector2D> JOut; };
	/** a tunnel: its kit entry, its spline's points on the floor (the set's frame, cm), the places it joins (room index, or -1 - the
	 *  portal's index) */
	struct FCaveRun16 { int32 Kit = 0; TArray<FVector> Points; int32 From = -1, To = -1; float Length = 0.f; int32 Room = -1; };
	TArray<FCavePlace16> CavePlaced16;          // (in step with Rooms: a tunnel's entry has no kit, Kit -1)
	TArray<FCaveRun16> CaveRuns16;              // (each run's Room: its Rooms entry, its tiles' owner)
	TArray<FTransform> CaveCaps16;
	/** the list of 2026-12-01 (RDCave21.cpp): the first room's first opening no tunnel took (the set's frame, on its floor; its way out of
	 *  the room): the cave's way out, a dark opening at its cap */
	FVector CaveExitAt21 = FVector::ZeroVector; FVector2D CaveExitOut21 = FVector2D::ZeroVector; bool bCaveExit21 = false;
	TArray<float> CaveZ16;
	void PlanCave16(FRandomStream& R);
	/** one try of the plan: the rooms cut off (no tunnel reached them) */
	int32 PlanCaveOnce16(FRandomStream& R, int32 Try);
	/** a try laid from its own stream (CaveBase16 + 7919 * Try): its score (-1000 a room cut off, +10 a portal) */
	int32 CaveTryOnce16(int32 Try);
	/** the plan's next step (a try, or the best laid again at the end): false when the plan is done */
	bool CaveStep16();
	int32 CaveBase16 = 0, CaveTry16 = 0, CaveBestTry16 = 0, CaveBestScore16 = 0, CaveLastTry16 = -1;
	/** in play: the plan's tries a frame each (ContinueGenerate), not all in BeginGenerate */
	bool bCaveSpread16 = false;
	/** the kit's meshes for the set laid (in play: a set saved in the level keeps none, its shell is never saved) */
	void CaveShell16();
	/** the tunnels' pieces from where the last call stopped, within Budget seconds: true when all are laid */
	bool CaveShellPieces16(double Budget);
	int32 CaveShellRun16 = 0, CaveShellPiece16 = 0;
	/** a set made in play: CaveShell16 lays the rooms and caps, ContinueGenerate the tunnels' pieces a budget a frame */
	bool bShellSpread16 = false;
	/** a cave room's light (the dressing's torches, god rays and containers are phase 9's) */
	void CaveFurnish16(FRandomStream& R, int32 RI);
	/** the kit's cap across a portal's tunnel into a shut tier, and its blocker */
	void CaveSeal16(const FVector& Border, const FVector& Out, int32 Kind);
	UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> CaveComps16;
	/** phase 9: the torches by the rooms' wall-light points and on the tunnels' walls, the god rays, then the kit's dressing scattered over
	 *  the set's floors and roofs (traced: after the tunnels' pieces) */
	void CaveDressSet16();
	void CaveDressBegin16();
	bool CaveDressStep16(double Budget);
	FRandomStream CaveDressR16;
	int32 CaveDressStage16 = 0, CaveDressI16 = 0, CaveDressJ16 = 0, CaveDressTorches16 = 0;
	TMap<TObjectPtr<UStaticMesh>, TObjectPtr<UInstancedStaticMeshComponent>> CaveDressIsm16;
	TMap<FString, int32> CaveDressLaid16;
	TArray<TArray<FIntPoint>> CaveRoomTiles16;
	/** phase 10: the veins and growths of the set's kit rooms, after the dressing */
	void CaveNodesSet16();
public:
	TArray<FString> CaveNodeLines16;
	/** phase 12: the rubble across a side tunnel (its tiles blocked till it is broken) and the cache behind it; the lost blade */
	struct FCaveRubble16 { FVector At = FVector::ZeroVector; FVector Dir = FVector::ForwardVector; int32 Index = 0, Hits = 0; TArray<FIntPoint> Tiles; TArray<TObjectPtr<UPrimitiveComponent>> Comps; FVector Cache = FVector::ZeroVector; };
	TArray<FCaveRubble16> CaveRubble16;
	/** a side tunnel to nowhere's far end (its run's To) */
	static constexpr int32 CaveSpurTo16 = -1000;
	FString CaveLostLine16;
	void CaveRubbleSet16();
	/** phase 15: a cave painting on a set's wall (a decal), studied by F */
	struct FCavePainting16 { FVector At = FVector::ZeroVector, Normal = FVector::ForwardVector; };
	TArray<FCavePainting16> CavePaintings16;
	void CavePaintingSet16();
	/** phase 16: a lost traveller in the set's deepest room (a set beyond the first, by its seed's hash), freed by F */
	void CaveTravellerSet16();
	/** the list of 2026-11-22: a Heaven street lamp's light and glowing head */
	void HeavenLamp16(const FVector& At, float Yaw);
	// ---- the list of 2026-11-22's nineteenth phase: Heaven's streets (RDHeaven19.cpp)
	struct FSignal19 { FVector At = FVector::ZeroVector; float Offset = 0.f; int32 First = -1; uint8 Shown = 255; };
	/** a stretch of a street between its crossings: its road, along X or Y, its tiles along [S, E), across [C0, C1); its ends at a
	 *  crossing (and which, -1 a road beyond its end) */
	struct FRun19 { int32 Road = -1; bool bX = true; int32 S = 0, E = 0, C0 = 0, C1 = 0; bool bStartJ = false, bEndJ = false; int32 StartJ = -1, EndJ = -1; };
	struct FJunction19 { FIntPoint Min = FIntPoint::ZeroValue, Max = FIntPoint::ZeroValue; FVector Mid = FVector::ZeroVector; bool bPlaza = false; int32 Signal = -1; FString NameX, NameY; };
	struct FPark19 { int32 Run = -1; int32 Side = 1; int32 A = 0, B = 0; bool bLot = false; };
	/** a stop line: its lane's middle, the way its lane drives, the crossing's signal (-1: a stop sign or none), the road's axis */
	struct FStop19 { FVector At = FVector::ZeroVector; FVector Way = FVector::ZeroVector; int32 Signal = -1; bool bAlongX = true; };
	TArray<FSignal19> Signals19;
	TWeakObjectPtr<class UInstancedStaticMeshComponent> SignalLenses19;
	TArray<FRun19> Runs19;
	TArray<int32> JGroup19;
	TArray<FJunction19> Junctions19;
	TSet<int32> ParkTiles19;
	TArray<FPark19> Parks19;
	TArray<FStop19> StopLines19;
	TArray<FString> Streets19;
	/** Heaven's yard things by the homes (a trailer, a parked car, a dumpster, pallets, a bin): "yard|<x>|<y>|<yaw>|<length>|<width>" */
	TArray<FString> YardLines19;
	// ---- the list of 2026-11-22's twenty-first phase: Heaven's shops, services and containers (RDHeaven21.cpp)
	int32 ShopKind21(int32 BI) const;
	/** the list of 2026-11-26's fourth phase (RDList17c.cpp): a medieval city's store's kind (0 the general store, 1 the outfitter, 2 the
	 *  apothecary, -1 not one), its sign's words, a Heaven shop's place among the shops, the gondola shelves a Heaven shop kind takes */
	int32 StoreKind17(int32 BI) const;
	/** the list of 2026-11-26's fifth phase (RDBuilding17.cpp): an enterable building's furnishing recorded, not drawn, in Closed Structures (its
	 *  level lays it): its pieces by mesh, material and collision, its blueprint props */
	struct FBldRecPiece17 { UStaticMesh* Mesh = nullptr; UMaterialInterface* Mat = nullptr; bool bCol = false, bSmall = false; float Cull = 0.f; TArray<FTransform> T; };
	/** (the user's of 2026-11-29: a closed building's inside a level of its own) Shell: its walls, windows, pillars and roof, drawn in the
	 *  town and copied for its level (shown there while its door is shut and the town is not drawn); Inner: its floor and storeys, kept
	 *  in the town only as hidden collision and drawn by its level */
	struct FBldRec17 { TMap<FString, FBldRecPiece17> Pieces; TArray<TPair<TObjectPtr<UClass>, FTransform>> Actors; int32 N = 0; TMap<FString, FBldRecPiece17> Shell, Inner; int32 NShell = 0, NInner = 0; };
	TMap<int32, FBldRec17> BldRec17;
	/** the record's meshes, materials and classes held for the collector (PR #141's review: its own pointers are plain) */
	UPROPERTY(Transient) TArray<TObjectPtr<UObject>> BldRecRefs17;
	bool BldClosed17 = false;
	/** the list of 2026-12-01 (RDUpscaler31.cpp's UpWindows21, the windows in RDTownPlan.cpp): built while DLSS Ultra Performance was the upscaler: Heaven's glass see-through, no window covered */
	bool BldUp21 = false;
	int32 See21 = 0;          // (the see-through windows laid)
	/** a closed building entered so: one whose furnishing this town recorded */
	bool HasRecord17(int32 BI) const { return BldClosed17 && BldRec17.Contains(BI); }
	/** one she can go into: recorded and enterable (a burned or boarded house is recorded too under rd.Far30, never entered) */
	bool Enterable17(int32 BI) const;
	/** the user's of 2026-11-30 (RD/RDList30.cpp): Closed Structures' buildings empty shells. Everything inside a closed building (one she can
	 *  enter, a burned or a boarded house; not the castle, the cities' halls or the skyscrapers) is lifted Far30Up straight up once the town is
	 *  built (its furnishing's record laid up there when she comes in, its containers, doors, lights, fires, beds and stations moved there), and
	 *  its people stand up there while they are within its walls. Read when the town is built (rd.Far30) */
	bool BldFar30 = false;
	static constexpr double Far30Up = 2000000.0;
	bool Empties30(int32 BI) const;
	/** the emptied building whose walls P stands within, Inset cm in from them (P's height not asked), or -1 */
	int32 Far30BldAt(const FVector& P, float Inset) const;
	/** the height of a building's roof line in the town (its walls' top) */
	double Far30RoofZ(int32 BI) const;
	/** up there: over half the lift */
	bool IsUp30(const FVector& P) const { return BldFar30 && P.Z > GetActorLocation().Z + Far30Up * 0.5; }
	/** what a person standing at P is lifted by: Far30Up within an emptied building's walls, else 0 */
	double Far30PersonUp(const FVector& P) const { return Far30BldAt(P, 20.f) >= 0 ? Far30Up : 0.0; }
	void LiftInteriors30();
	/** a door's pivot and leaf (the copy of a building's door up there), and the doors and containers whose middle In takes (tests) */
	USceneComponent* Far30DoorPivot(int32 D) const;
	UStaticMeshComponent* Far30DoorLeaf(int32 D) const;
	int32 Far30MoversIn(TFunctionRef<bool(const FVector&)> In, int32 SkipDoor) const;
	TMap<int32, int32> Far30RoomBld;
	int32 Far30Comps = 0, Far30Inst = 0, Far30Data = 0, Far30Floors = 0, Far30Blds = 0;
	/** the seventh phase: a building's window piece as its kit and theme give it (its name too) */
	const FRDPiece* WindowPiece17(int32 BI, FName& Name) const;
	bool RecordsBuilding17(int32 BI) const;
	void RecordPiece17(int32 BI, UStaticMesh* Mesh, UMaterialInterface* Mat, bool bCol, bool bSmall, float Cull, const FTransform& W);
	void RecordActor17(int32 BI, UClass* Class, const FTransform& W);
	/** while a closed building's shell is laid (TownShellBuilding): its index, and what is being laid (1 its shell, 2 its inside) */
	int32 Shell17Bld = -1;
	uint8 Shell17Kind = 0;
	void RecordShell17(int32 BI, bool bInner, UStaticMesh* Mesh, UMaterialInterface* Mat, const FTransform& W);
	FString StoreWord17(int32 BI) const;
	int32 ShopOrder17(int32 BI) const;
	int32 GondolaOf17(int32 Kind) const;
	FString ShopWord21(int32 BI) const;
	float ShopSide21(int32 BI) const;
	FTransform ShopFurnish21(int32 BI);
	TArray<FString> Shops21;
	/** for the tests: "shop|<building>|<kind>|<gondolas>|<checkout x>|<y>|<rect x0>|<y0>|<x1>|<y1>|<clerk x>|<y>|<customer x>|<y>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Heaven21") TArray<FString> GetShops21() const;
	/** a container's word for her: its Word, else its kind */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Heaven21") FString GetContainerWord(int32 I) const;
	/** for the tests: every container's kind, word, place, state and its moving part's turn from shut */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Heaven21") TArray<FString> GetContainerLines21() const;
	// ---- the list of 2026-11-22's twenty-second phase: Heaven's life (RDHeaven22.cpp)
	/** the pavements, made from the streets' runs once: 1 a pavement's tile beside a street (a walk's goal), 2 a zebra's tile across a
	 *  street, 3 other open ground walked between them (the square, a second row), 0 not walked (the asphalt, the lay-bys) */
	mutable TArray<uint8> Pave22;
	mutable TArray<FIntPoint> PaveTiles22;
	void MakePave22() const;
	uint8 PaveAt22(const FVector& W) const;
	/** a pedestrian's way between two points over the pavements and the zebras only (false: none within 200 tiles) */
	bool FindPavePath22(const FVector& From, const FVector& To, TArray<FVector>& Out) const;
	FVector PaveTileWorld22(int32 K) const { return PaveTiles22.IsValidIndex(K) ? TileWorld(PaveTiles22[K]) : FVector::ZeroVector; }
	/** the pedestrians on the street (a zebra, the asphalt): the cars wait for them as for her */
	TArray<FVector> CarYield22;
	/** a shop's, the market's, the hotel's, the clinic's or the gear shop's front: its neon over the door */
	void HeavenFront22(int32 BI, float Hx, float Hy, int32 DoorK, float Yaw0);
	/** a billboard on a roof by the street (by the building's seed) */
	void HeavenBillboard22(int32 BI, float Top, float Hx, float Hy, float Yaw0);
	/** the list of 2026-12-03 (item 20, PR 7's review; RDList22e.cpp): a walled design's skyscraper, Floors storeys of its facing's walls and
	 *  windows from the lobby's Top, its roof and parapet (false: a glass design, Heaven.TowerMid's); full-height columns at its bays' edges */
	bool HeavenTowerWalls22(int32 BI, float Top, int32 Floors);
	void HeavenTowerColumns22(int32 BI, float Z0, float Z1, float Out);
	TWeakObjectPtr<class UInstancedStaticMeshComponent> Neon22;
	/** for the tests: "front|<building>|<kind>|<tubes>|<r>|<g>|<b>|<x>|<y>|<z>", "board|<building>|<x>|<y>|<z>|<yaw>|<face>" */
	TArray<FString> Fronts22;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Heaven22") TArray<FString> GetFronts22() const { return Fronts22; }
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Heaven22") TArray<FString> GetPave22Lines() const;
	// ---- the list of 2026-11-22's twenty-third phase: Heaven's traffic (RDHeaven23.cpp)
	/** a lane: one way along a street's run between its crossings, on the right; from A (past the last crossing's zebra) to B (its
	 *  stop line, or a street's end); the crossing it ends at, its signal or stop sign, the lane the other way */
	struct FLane23 { int32 Run = -1; int32 Dir = 1; FVector A = FVector::ZeroVector, B = FVector::ZeroVector, Way = FVector::ZeroVector; float Len = 0.f;
		int32 FromJ = -1, ToJ = -1, Reverse = -1, Signal = -1; bool bStopSign = false, bAlongX = true; };
	TArray<FLane23> Lanes23;
	TMap<int32, TArray<int32>> LanesOut23;
	/** a free parking bay (a lay-by or a lot's bay with no parked car): its lane and place along it, where it is, its heading, its car */
	struct FBay23 { int32 Lane = -1; float S = 0.f; FVector At = FVector::ZeroVector; float Yaw = 0.f; int32 Car = -1; };
	TArray<FBay23> Bays23;
	struct FStop23 { int32 Lane = -1; float S = 0.f; FVector At = FVector::ZeroVector; float Yaw = 0.f; int32 Boarded = 0, Alighted = 0; };
	TArray<FStop23> BusStops23;
	TArray<TArray<int32>> BusRoutes23;
	/** a car: its pivot, body, driver and riders; its lane and place, speed; its state (0 along its lane, 1 across a crossing, 2 into
	 *  its bay, 3 parked, 4 out of it); the curve across; its goals (0 home, 1 work, 2 lunch, 3 errand, 4 a bus's stop) and route */
	struct FCar23
	{
		TWeakObjectPtr<USceneComponent> C; TWeakObjectPtr<UStaticMeshComponent> Body; TWeakObjectPtr<class USkeletalMeshComponent> Driver;
		TArray<TWeakObjectPtr<class USkeletalMeshComponent>> Riders;
		int32 Lane = -1, Next = -1, Goal = -1, GoalLane = -1, Bay = -1, Home = -1, Work = -1, Lunch = -1, Errand = -1, BusRoute = -1, BusNext = 0, Passengers = 0, DriverDef = -1;
		float S = 0.f, V = 0.f, VMax = 1000.f, Len = 450.f, Wid = 200.f, T = 0.f, CrossLen = 0.f, StopAt = -1.f, Until = 0.f, GoalS = 0.f, Yaw = 0.f;
		uint8 State = 0; bool bBus = false, bStoppedHere = false, bShown = true, bDriverShown = true, bCol = true; uint32 Seed = 0; float Rethink = 0.f;
		/** what held it last (0 nothing, 1 the car ahead, 2 her, 3 a pedestrian, 4 a red or amber light, 5 a stop sign, 6 a left turn's
		 *  yield, 7 its curve not clear, 8 a car coming into its lane, 9 its bay or stop) and since when it has stood */
		uint8 Why = 0; float StillSince = -1.f, Entered = 0.f; bool bLost = false, bGoing = false;
		FVector P0 = FVector::ZeroVector, P1 = FVector::ZeroVector, P2 = FVector::ZeroVector, Pos = FVector::ZeroVector;
		TArray<int32> Route;
	};
	TArray<FCar23> Cars23;
	int32 RedRuns23 = 0, StopSignStops23 = 0, StopSignRolls23 = 0, Boarded23 = 0, Alighted23 = 0, Parks23 = 0, Arrivals23 = 0, BusStops23Made = 0;
	float MinGap23 = 1e9f, FarClock23 = 0.f;
	bool bTraffic23Due = false;
	FString MinGapWhat23;
	FVector LanePoint23(int32 L, float S) const;
	void BuildRoads23();
	TArray<int32> NextLanes23(int32 L) const;
	bool Route23(int32 From, int32 To, TArray<int32>& Out) const;
	int32 RouteOn23(int32 I);
	/** the streets' runs and parking as the static build planned them (a replan with static building off plans none: kept for the traffic) */
	TArray<FRun19> KeptRuns19; TArray<FJunction19> KeptJunctions19; TArray<int32> KeptJGroup19; TArray<FPark19> KeptParks19; TSet<int32> KeptParkTiles19; int32 KeptSeed19 = 0;
	int32 AddressLane23(int32 Bld, float& OutS) const;
	int32 GoalOf23(const FCar23& Cr, float Hour) const;
	int32 GoalBuilding23(const FCar23& Cr, int32 Goal) const;
	void SetGoal23(int32 Ci, float Hour);
	class USkeletalMeshComponent* SeatPerson23(USceneComponent* Pv, int32 Def, const FVector& At, FName Clip, bool bDriver, float BodyScale = 1.f);
	void HeavenTraffic23();
	void PlaceCar23(FCar23& Cr);
	void TickTraffic23(float Dt, const FVector& Her);
	void BusArrive23(int32 Ci);
	bool CurveClear23(int32 I, const FVector& P0, const FVector& P1, const FVector& P2, float T0, float T1, float Margin, bool bStillTight = false) const;
	void CurveOf23(int32 L, int32 Nx, FVector& P0, FVector& P1, FVector& P2) const;
	/** for the tests: "traffic|<lanes>|<bays>|<stops>|<cars>|<buses>|<drivers>|<red runs>|<stop sign stops>|<rolled stops>|<boarded>|
	 *  <alighted>|<parked>|<arrived>|<least gap cm>|<bus loops>", "car|...", "lane|...", "busstop|..." */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Heaven23") TArray<FString> GetTraffic23Lines() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Heaven23") void ResetTrafficCounts23() { RedRuns23 = StopSignStops23 = StopSignRolls23 = Boarded23 = Alighted23 = Parks23 = Arrivals23 = 0; MinGap23 = 1e9f; MinGapWhat23.Reset(); }
	// ---- the list of 2026-11-22's twentieth phase: Heaven's storeys (RDHeaven20.cpp)
	/** a building's stair and lift core: three strips of four tiles from its back wall (X0, its local X), from a back corner (Y0) along Sgn */
	/** (the list of 2026-12-05, PR 5 (RDList24e.cpp, rd.DcStairs24): bBack24 the lift's strip against the back wall and the two stair strips
	 *  before it, so that the even storeys' landings (at the strips' tile 0) open onto the row before the core; Strip24 maps a strip's role
	 *  (0, 1 the stairs, 2 the lift; 3 the row before the core) to its place from the back wall) */
	struct FCore20 { int32 Bld = -1; int32 N = 0; float Sgn = 1.f; float X0 = 0.f, Y0 = 0.f; bool bBack24 = false; bool bSpiral25 = false;
		float Strip24(float S) const { return !bBack24 ? S : S == 0.f ? 1.f : S == 1.f ? 2.f : S == 2.f ? 0.f : S; } };
	/** the list of 2026-12-05, PR 5: every storey of a cored building walked on its plan's tiles from its floor to its stair's landings (the
	 *  open room's tiles and the core's floor tiles, the shaft, openings and flights left out); lines "reach24|..." and the way to them
	 *  "reachpt24|..." in Storeys20, a warning logged for each landing not reached */
	void CheckCoreReach24(int32 BI);
	/** a datacentre's rack piece by a hash: one of 966's machines (Heaven.ServerRack24_<n>) when laid, else 959's Heaven.ServerRack23 */
	FName RackPiece24(uint32 H) const;
	/** a lift: its shaft's middle (z 0), the way out of its door, each floor's height (the roof's last), where it stands and goes */
	struct FLift20 { int32 Bld = -1; FVector Shaft = FVector::ZeroVector, Entry = FVector::ZeroVector; TArray<float> Floors; int32 At = 0, Target = 0; float Z = 0.f; bool bMoving = false;
		TWeakObjectPtr<class UStaticMeshComponent> Platform; TArray<TWeakObjectPtr<class UPrimitiveComponent>> Gates;
		/** the list of 2026-12-01: each landing's two sliding leaves (2 a floor: the -Across one, the +Across one) and how far open (0..1) */
		TArray<TWeakObjectPtr<class UStaticMeshComponent>> Doors; TArray<float> DoorAlpha; FVector Across = FVector::ZeroVector; float DoorW = 0.f;
		/** the list of 2026-12-03 (items 12, 18): its car (RDList22.h); how long it has stood open; its doors shut by themselves at a floor */
		FRDLiftCar22 Car22; float OpenFor22 = 0.f; bool bIdleShut22 = false; };
	/** the list of 2026-12-03 (items 12, 18): a lift's car made round its platform (RDHeaven20.cpp); its doors shut once it has stood open */
	void MakeLiftCar20(FLift20& L, int32 BI);
	TArray<FString> GetLiftCars22() const;
	TMap<int32, FCore20> Cores20;
	TArray<FLift20> Lifts20;
	/** the list of 2026-12-01 (RDHeaven20.cpp): a lift's landing doors made (bMake) or found again by their tag, and laid at their slide */
	void LiftDoors20(FLift20& L, int32 BI, const FVector& Entry, const FVector& Along, bool bMake);
	void PlaceLiftDoors20(FLift20& L, int32 K);
	TMap<int32, FVector> LiftDoorAt20;
	TArray<FString> Storeys20;
	bool HeavenCorePlan20(int32 BI);
	FVector CorePoint20(const FCore20& C, float Strip, float Tile, float Z) const;
	bool CoreOpenAt20(int32 BI, int32 Storey, const FVector& W) const;
	void HeavenStoreys20(int32 BI);
	// ---- PR 7 (the list of 2026-12-03 (the second), RDList23i.cpp): Heaven's interior surfaces (rd.Surfaces23)
	/** the outer wall pieces TownShellBuilding laid for the building in hand, by (side, segment, storey): read by HvSurfaces23 for the lining */
	TMap<FIntVector, FName> Lining23Segs;
	/** per building: the lining's boxes and the ceiling's tiles laid (for the tests) */
	TMap<int32, FIntVector> Surf23Counts;
	/** a Heaven floor tile's piece (the ground floor's or a storey's slab): the floor of its room's role (Heaven.Floor23.<surface>), or Default */
	FName HvFloorPiece23(int32 BI, int32 Storey, int32 I, int32 J, FName Default) const;
	/** a Heaven building's wall paint (0 white, 1 off-white, 2 light grey, 3 greige) and its partition piece (Heaven.Wall23.<paint>, or Default) */
	int32 HvPaint23(int32 BI) const;
	FName HvWallPiece23(int32 BI, FName Default) const;
	/** a Heaven building's lining inside its outer walls (Heaven.Lining23.<paint>) and its ceilings under its slabs and roof (Heaven.Ceil23) */
	void HvSurfaces23(int32 BI);
	/** Heaven's ceiling panel, ceiling light and desk lamp laid dimmed (their ".Dim23" pieces), nullptr otherwise; a light inside a Heaven
	 *  building scaled by rd.HvLight23 */
	const FRDPiece* HvLampSwap23(const FRDPiece* P) const;
	float HvLight23() const;
	/** for the tests: "surf23|<on>|<bi>|<kind>|<state>|<storeys>|<planned>|<paint>|<lining piece>|<lining material>|<partition piece>|<partition
	 *  material>|<ceiling material>|<lining boxes>|<ceiling tiles>" and each storey's room "room23|<storey>|<room, -1 none>|<role>|<floor piece>|
	 *  <floor material>|<x>|<y>|<z>|<tiles>" (its tiles' middle at its floor's top) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List23") TArray<FString> GetSurfaces23(int32 BI);
	// ---- (PR 7 ends)
	/** the list of 2026-12-05, PR 4 (RDList24d.cpp): a town's lights inside its buildings with a lower specular (rd.FaceSpec24) and, where one
	 *  hangs under 230 cm over what is below it, lifted to 30 cm under what is over it; rd.Faces24 0 puts them back. In play, every town */
	void ApplyFaces24();
	void AddCoreFeet20(int32 RI);
	void FurnishStoreys20(int32 BI);
	void UpdateLiftGates20(FLift20& L);
	void TickLifts20(float Dt);
	int32 LiftNear20(const FVector& From, int32& OutFloor, bool& bOnIt) const;
	FString LiftFloorName20(const FLift20& L, int32 K) const;
	float LiftDist20(const FVector& From) const;
	FString LiftDescribe20(const FVector& From, float NearerThan = 1e9f) const;
	FString LiftUse20(const FVector& From, float NearerThan = 1e9f);
	/** the list of 2026-12-01 (RDHeaven20.cpp): the lift she stands on (-1 none); its floors' names and the one it is at; sent to a floor */
	int32 LiftOn20(const FVector& From) const;
	bool LiftPanel20(int32 I, TArray<FString>& Names, int32& At) const;
	bool LiftGo20(int32 I, int32 K);
	/** tests: "liftdoor|<lift>|<floor>|<alpha>|<leaf -x>|<y>|<z>|<leaf +x>|<y>|<z>" */
	TArray<FString> GetLiftDoors21() const;
	TSet<FIntPoint> CoreTiles20;
	/** a point over a stair and lift core's tiles (a lamp, a hung piece or a kitchen's fire kept out of it) */
	bool InCore20(const FVector& P) const;
	/** for the tests: "core|<building>|<kind>|<storeys>|<x>|<y>|<slabs>|<flights>|<rails>", "route|<building>|<x>|<y>|<z>" (the way up),
	 *  "furnished|<building>|<pieces>", "lift|...", "liftfloor|<i>|<k>|<z>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Heaven20") TArray<FString> GetStoreys20() const;
	void HeavenSignal19(const FTownSpot& Sp);
	void TickSignals19(float Now);
	void HeavenRuns19();
	bool ParkFree19(const FIntPoint& T) const;
	void HeavenStreets19Plan();
	void HeavenStreets19Build();
	void AddText19(const FString& Text, const FTransform& T, float MaxW, float MaxH, const FColor& Col);
	FString StreetName19(int32 Road) const;
	/** for the tests: "signals|<n>|<time>", "sig|<i>|<x>|<y>|<x phase>|<y phase>|<lenses lit>|<which>" (phase 2 green, 1 amber, 0 red) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Heaven19") TArray<FString> GetSignals19() const;
	/** for the tests: "streets|<runs>|<dashes>|<edges>|<zebra bars>|<stop lines>|<stop signs>|<name signs>|<districts>|<crossings>|
	 *  <signalled>|<parked>|<bays>|<lots>|<signals>", "road|...", "junction|...", "stopline|...", "stopsign|...", "namesign|...",
	 *  "district|...", "car|<x>|<y>|<yaw>|<lot>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Heaven19") TArray<FString> GetHeavenStreets19() const;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon") float HeavenResearchTopZ16 = 0.f;
	/** the kit's room with the lowest floor at least 15 m from Away: its walkable tile nearest its middle, on the floor */
	bool CaveDeepSpot16(const FVector& Away, FVector& Out) const;
	TWeakObjectPtr<class ARDPrisoner> CaveTraveller16;
	FString CaveTravellerName16;
	/** phase 13: a flooded side tunnel (its stretch under water, the water's face) */
	struct FCaveFlood16 { TArray<FVector> Pts; float Half = 300.f, WaterZ = 0.f; TArray<TObjectPtr<UPrimitiveComponent>> Comps; };
	TArray<FCaveFlood16> CaveFloods16;
	bool CaveFloodSet16(const FCaveRun16& Run, float Half, float F0, float F1);
	void CaveLostBlade16();
	/** broken: its pieces gone, its tiles open */
	void ClearRubble16(int32 K);
private:
	void CaveTorch16(const FTransform& At);
	TArray<FString> CaveDressLines16;
	int32 CaveContainers16 = 0;
public:
	TArray<FString> CaveDressing16() const;
	float CaveRoomFloor16(int32 RI) const { return CavePlaced16.IsValidIndex(RI) && CavePlaced16[RI].Kit >= 0 ? CavePlaced16[RI].Z : 0.f; }
public:
	// ---- the list of 2026-12-28, PR 14 (RDBunkerCar34.cpp): the bunkers' vehicle hall
	/** a thing no vehicle drives through: a box in plan, turned; its height over the floor (0: nothing stands there, a vehicle keeps off all the same) */
	struct FBlock34 { FVector2D C = FVector2D::ZeroVector, H = FVector2D::ZeroVector; float Yaw = 0.f, Tall = 0.f; };
	struct FHall34
	{
		int32 Room = -1;
		FBox2D Floor;          // (its walls' line, world)
		float Z = 0.f;
		TArray<FBlock34> Blocks;
		FVector Gate = FVector::ZeroVector, Chest = FVector::ZeroVector;
		float GateYaw = 0.f;          // (into the hall)
	};
	FHall34 Hall34;
	/** its vehicle put at the gate (burnt out already: the one she killed before) */
	class ARDBunkerCar34* LayHallCar34(FName Def, int32 AtTier, bool bWrecked);
	class ARDBunkerCar34* GetHallCar34() const;
	/** the block of this set that is its hall (-1: it has none) */
	int32 HallBlock34() const;
	/** tests: "room|min x|min y|max x|max y|floor z|ceiling cm|gate x|gate y|gate yaw|doors", then a line a block "x|y|half x|half y|yaw|tall" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List34") TArray<FString> GetHall34() const;
private:
	void PlanHall34(int32 RI);
	void FurnishHall34(int32 RI);
	void PlaceHallCar34();
	void RaiseHall34(FRoom& Rm);
	static int64 EdgeKey(FIntPoint A, FIntPoint B);

	void Plan(FRandomStream& R);
	void BuildShell(FRandomStream& R);
	void ShellPrepare(FRandomStream& R);
	void ShellColumn(FRandomStream& R, int32 X);
	void ShellCorners();
	TArray<FName> ShellFloor, ShellWall;
	// a wall piece's variants ("Wall_Rough", "Wall_Rough_2", ...) and which one each segment got (key: tile, side, layer)
	TMap<FName, TArray<FName>> WallVariants;
	TMap<uint32, uint8> WallPicks;
	UPROPERTY() TMap<FName, int32> WallCounts;
	UPROPERTY() int32 WallRepeats = 0;
	UPROPERTY() TArray<FTransform> WallSegments;
	UPROPERTY() TArray<FName> WallSegmentNames;
	UPROPERTY() TArray<FTransform> CellFrames;
	UPROPERTY() TArray<FVector> CellHay;
	UPROPERTY() int32 CellSides = 0;
	FName WallVariant(FName Name, const FIntPoint& T, int32 Side, int32 Layer);
	int32 ShellX = 0;
	void Furnish(FRandomStream& R, int32 RoomIndex);
	/** level 5 (generator bAnvilEverySection): an anvil for a section whose furniture brought none */
	void EnsureAnvil();
	TArray<FVector> AnvilPoints;
	void DecorateCorridor(FRandomStream& R, int32 CorrIndex);
	void ClearInteractive();
	void SpawnMonsters(FRandomStream& R);
	void FlushInstances();
	void RegisterMap();
	void CollectFlicker();
	void AddDoors();

	// placement helpers (world space)
	FVector TileWorld(FIntPoint Local, float Z = 0.f) const;
	/** false: not placed (no such piece; mistward: it would overlap other furniture or stand where a container is opened) */
	bool AddPiece(FName Name, const FTransform& T, bool bForceNoCollision = false);
	/** the list of 2026-12-28, PR 3 (RDList34b.cpp): the furniture standing, and what is laid on it set down on its faces */
	FRDRest34 Rest34;
	/** a computer's tower on the floor at a desk's end (At, Fw, Rt: the desk's middle and ways; its half depth and width), whichever end is free */
	bool PcOnFloor34(FName Name, const FVector& At, const FVector& Fw, const FVector& Rt, float HalfD, float HalfW, float Yaw);
public:
	int32 GetRestSet34() const { return Rest34.Set_; }
	int32 GetRestLeft34() const { return Rest34.Left; }
private:
	bool AddPieceAt(FName Name, const FVector& Loc, float Yaw, float Scale = 1.f, bool bForceNoCollision = false);
	UPointLightComponent* AddLight(const FVector& Loc, const FLinearColor& Color, float Candelas, float Radius, bool bShadows, float Flicker);
	void AddEffect(FName Name, const FVector& Loc, float Scale = 1.f);
	void AddTorch(const FVector& WallPoint, float InYaw, float Candelas, bool bLit = true);
	void AddDoor(FIntPoint RoomTile, FIntPoint OutTile, int32 RoomIndex);
	void AddCellDoor(const FVector& HingeWorld, float Yaw, float Width);
	bool AddContainer(FName Name, const FVector& Loc, float Yaw, const FString& Kind);
	void MarkBlocked(const FVector& Loc, float Yaw, const FVector2D& Size, bool bLaneToo = false);
	/** the list of 2026-11-26's third phase (RDList17b.cpp): the square's twelve stands, their trades and keepers (no draw of the plan's
	 *  streams); a stand's FTownSpot::Bld is its trade, 16 added for a new one (its mesh by a hash) */
	void PlanStalls17();
	/** the list of 2026-11-27's fifth phase (RDList18d.cpp): the town gate design's frame, laid with the wall */
	void LayGateFrame18(const FTransform& GateT);
	/** the gate's frame on the wall's line through it: its foot there, its +X the wall's outward normal (false: no gate on the wall) */
public:
	bool GateWallXf18(FTransform& Out) const;
	// ---- the list of 2026-12-09, PR 3 (RDList26c.cpp): no torchlight through the thatch
	/** rd.TorchOut26: a town torch's sconce moved onto its wall's own face on its side (the segment's piece measured through its Adjust), from
	 *  where AddTorch was asked to put it; any other light of a town building inside a wall's box moved 10 cm clear of the face on its side */
	FVector TorchWallPoint26(const FVector& WallPoint, float InYaw);
	FVector LightClearOfWall26(const FVector& L);
	/** the shell's wall pieces as laid (building, side as TownShellBuilding's Sides, segment, storey) */
	void NoteWall26(int32 BI, int32 Si, int32 K, int32 St, FName Nm);
	TMap<uint64, FName> WallSegs26;
	int32 LastWallBld26 = -1;
	/** a wall piece's depth inside its line (In) and outside it (Out), cm, from its mesh's box through its Adjust (false: no mesh) */
	bool WallDepth26(FName Nm, float& In, float& Out) const;
	/** a building whose walls are the shell's pieces (not the castle, the cathedral, the foundry, the spire, the research facility, Heaven's) */
	bool WallBld26(int32 BI) const;
	/** its frame: middle, yaw, half depth and width, the door's segment */
	void BldFrame26(int32 BI, FVector& C, float& Yaw, float& Hx, float& Hy, int32& DoorK) const;
	/** the shell building whose rectangle grown by Grow holds P (its storeys' height too), the one P is deepest in; -1 none */
	int32 WallBldAt26(const FVector& P, float Grow) const;
	bool InBld26(int32 BI, const FVector& P, float Grow) const;
	/** building BI's wall nearest P: its side, P's depth inside its line (cm, + inward), its piece's depths; false: none within 150 cm */
	bool WallAt26(int32 BI, const FVector& P, int32& Side, float& DepthIn, float& In, float& Out) const;
	FVector SideOut26(int32 BI, int32 Side) const;
	int32 TorchPushed26 = 0, LightPushed26 = 0;
	float TorchPushMax26 = 0.f, LightPushMax26 = 0.f;
	/** tests: each shell building "<bi>|<style>|<kind>|<state>|<boarded>|<wall in>|<wall out>|<doorway in>|<doorway out>|<cx>|<cy>|<cz>|<yaw>|
	 *  <hx>|<hy>|<door k>|<patch x0>|<y0>|<x1>|<y1>|<z0>|<z1>|<normal x>|<normal y>|<door x>|<door y>" (the patch: the door wall's outer face
	 *  beside the door torch, 1 cm out of it, away from the doorway) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List26") TArray<FString> GetBldWalls26() const;
	/** tests: each town torch light "<x>|<y>|<z>|<bld>|<style>|<depth inside its wall's line>|<wall in>|<wall out>|<in the wall's box>|<casting>|
	 *  <intensity>|<visible>|<tagged>|<allowed in MegaLights>|<its MegaLights shadow method>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List26") TArray<FString> GetTorches26() const;
	/** tests: "thatch26|<rd.TorchOut26>|<rd.TorchShadow26>|<rd.TorchFlicker26>|<torches moved>|<their largest move>|<lights moved>|<their
	 *  largest move>|<torch lights>|<in a wall's box>|<other lights in a wall's box>|<rd.TorchMega26>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List26") FString GetThatch26() const;
	// ---- the list of 2026-12-07, PR 8 (RDList25f.cpp): Heaven's ceilings and the towers' names
	/** the face over storey K of Heaven's building BI (its frame's z, as TownBldPoint's): the slab's underside or the roof's, less the acoustic
	 *  board (HvSurfaces23) where it is laid */
	float HvCeilUnder25(int32 BI, int32 K) const;
	/** a ceiling panel's foot under that face (rd.HangLights25; off: Old) */
	float HvPanelZ25(int32 BI, int32 K, float Old) const;
	/** the tower's name on a plate over its door, in the street (rd.TowerSigns25) */
	void HeavenTowerName25(int32 BI);
	TArray<FString> TowerNames25;
	/** the lamps hung from a ceiling (Heaven's panels and chandeliers) measured against the lowest ceiling face over each: "lamps25|..." and the worst */
	TArray<FString> HvLamps25() const;
	// ---- the list of 2026-12-07, PR 9 (RDList25g.cpp): Heaven's hotel, roofs, streets and kiosks
	/** the hotel's core two tiles by two with a spiral stair (rd.Spiral25, 973's Heaven.Spiral25): the lift's shaft at (0, 0), its landing (0, 1),
	 *  the spiral at (1, 0), its landing (1, 1) (places from the back wall, tiles from the side wall) */
	bool SpiralWanted25(int32 BI) const;
	/** the spiral a storey (the flights' count) and the tests' lines (probes, the roof's edge, the way in, the route up, "spiral25|...") */
	int32 SpiralFlights25(int32 BI, const FCore20& C);
	void SpiralLines25(int32 BI, const FCore20& C);
	void CheckSpiralReach25(int32 BI);
	/** a door's leaf made in play (no collision; open while she or a townsperson is near): Kind 1 a hotel room's, 2 a bath's, 3 a roof housing's */
	struct FDoor25g { int32 Bld = -1, K = 0; uint8 Kind = 0; FString Label; FVector Along = FVector::ZeroVector, In = FVector::ZeroVector; float W = 118.f, H = 220.f;
		float Yaw0 = 0.f, Sign = 1.f, Alpha = 0.f, Hold = 0.f; TWeakObjectPtr<class USceneComponent> Pivot; TWeakObjectPtr<class UStaticMeshComponent> Leaf;
		/** the list of 2026-12-11, PR 7 (RDList27g.cpp): a guest room's lock's key (HotelLockKey27), empty for any other leaf */
		FString Lock27; };
	TArray<FDoor25g> Doors25g;
	/** tests: every leaf open (1), shut (0), or by the rule (-1) */
	int32 Doors25gForce = -1;
	/** a guest room's number (its text beside its door) */
	struct FNumber25 { int32 Bld = -1, K = 0, Room = -1; FString Label; TWeakObjectPtr<class UTextRenderComponent> Text; };
	TArray<FNumber25> Numbers25g;
	/** a bath enclosure's doorway noted as it is laid (RDList23g.cpp), for its leaf once its building is furnished */
	struct FBathDoor25 { int32 Bld = -1, K = 0; FVector Mid = FVector::ZeroVector, Along = FVector::ZeroVector, In = FVector::ZeroVector; float W = 90.f; };
	TArray<FBathDoor25> BathDoors25;
	void NoteBathDoor25(int32 BI, int32 K, const FVector& Mid, const FVector& Along, const FVector& In, float W);
	int32 MakeDoor25g(int32 BI, int32 K, uint8 Kind, const FString& Label, const FVector& Mid, const FVector& Along, const FVector& In, float W, float H);
	void ClearDoors25g(int32 BI, uint8 Kind);
	/** the hotel's rooms' and baths' leaves and its guest rooms' numbers (after its storeys are furnished; rd.HotelDoors25) */
	void HotelDoors25(int32 BI);
	/** walls, a roof and a door over a core's tiles on its building's roof (rd.RoofHousing25) */
	void RoofHousing25(int32 BI);
	/** a Heaven kiosk's board of its trade's words behind it (rd.KioskSigns25) */
	void KioskSign25(const FTownSpot& Sp, const struct FRDStallDesign18& Ds);
	/** 973's stop sign at P facing Yaw (false: not laid, phase 19's to be laid) */
	bool StopSign25(const FVector& P, float Yaw);
	void TickDoors25(float Dt, const FVector& Her, const TArray<FVector>& Folk);
	/** a planned hotel in Heaven whose people sleep in its guest rooms (rd.HotelSleep25) */
	bool HotelSleep25(int32 Hb) const;
	/** the plan's room index under a point of a planned hotel (0 the open room: the lobby on the ground floor), -1 none; its storey and building */
	int32 HotelRoomAt25(const FVector& W, int32* OutStorey, int32* OutBld) const;
	void HotelLines25(TArray<FString>& Out) const;
	/** "hotel25|...", "housing25|...", "hway25|...", "kiosk25|...", "stop25|..." */
	TArray<FString> Lines25g;
	// ---- the list of 2026-12-11, PR 7 (RDList27g.cpp, rd.HotelLocks27): Heaven's hotel's guest rooms locked for her
	/** a guest room's doorway with the town's own leaf (the ground floor, where its plan's edge took one): its door in Doors, its key */
	struct FHotelTownLock27 { int32 Bld = -1, K = 0, Door = -1; FString Key, Label; FVector Mid = FVector::ZeroVector, In = FVector::ZeroVector; };
	TArray<FHotelTownLock27> HotelTownLocks27;
	/** a guest room's lock as found for her: a leaf of Doors25g's (Door25) or a town door (TownLock: its index in HotelTownLocks27) */
	struct FHotelLockAt27 { int32 Door25 = -1, TownLock = -1; FString Key, Label; FVector Mid = FVector::ZeroVector, In = FVector::ZeroVector, Along = FVector::ZeroVector; bool bShut = true; };
	/** "<town>|<section seed>|<building>|<storey>|<room's name>" */
	FString HotelLockKey27(int32 BI, int32 K, const FString& Label) const;
	/** a guest room's doorway noted as HotelDoors25 lays it (its leaf made in play, or the town's door) */
	void NoteHotelLock27(int32 BI, int32 K, const FString& Label, int32 Door25, int32 TownDoor, const FVector& Mid, const FVector& In);
	/** 0 locked, 1 opened (picked, or by magic), 2 broken (left open): kept by the game instance for the session; with rd.HotelLocks27 0 none
	 *  is locked (1) */
	uint8 HotelLockState27(const FString& Key) const;
	/** the guest room's lock nearest P within Reach at her height, on its hallway's side (false: none) */
	bool HotelLockNear27(const FVector& P, float Reach, FHotelLockAt27& Out) const;
	bool HotelLockByKey27(const FString& Key, FHotelLockAt27& Out) const;
	/** its door opened for her (the town's door turned; a leaf held open by the rule) */
	void OpenHotelLock27(const FHotelLockAt27& L, const FVector& From);
	/** tests: "lock27|..." each guest room's lock */
	void HotelLines27(TArray<FString>& Out) const;
	// ---- the list of 2026-12-11, PR 5 (RDList27e.cpp): Heaven's cars painted, junked vehicles, drivers to scale
	/** the bays planned for the grown cars (rd.Drivers27 when the streets were planned): three-tile lay-bys, a lot's bays along the street */
	bool bBays27 = false;
	bool Drivers27() const;
	int32 LayBy27() const { return bBays27 ? 3 : 2; }
	/** the longest car a bay takes (cm) */
	float BayCap27() const;
	/** car kind K's piece: its grown one ("Heaven.Car_<K>.D27") with the grown bays, else the kind's own */
	FName CarKind27(int32 K) const;
	/** the list of 2026-12-28, PRs 6 and 7 (RDList34d.cpp): Heaven's cars at their true size (decided once with the plan), the bodies to choose from and one of them by its weight */
	bool bTrueCars34 = false;
	bool TrueCars34() const;
	const struct FRDCar34* CarOf34(FName Piece) const;
	TArray<FName> CarKinds34(float MaxLen, bool bBuses) const;
	FName PickCar34(const TArray<FName>& From, uint32 Hash) const;
	/** a bay of the grown plan: where it is, its axis (along the street), out across the pavement, its heading (its lane's), length and
	 *  longest car, lot or lay-by, a car parked in it, its hash (19's), its run and lane's direction */
	struct FParkBay27 { FVector At = FVector::ZeroVector, Av = FVector::ForwardVector, Out = FVector::RightVector; float Yaw = 0.f, Len = 0.f, Cap = 0.f; bool bLot = false, bTaken = false; uint32 Hash = 0; int32 Run = -1, Dir = 1; };
	void ParkBays27(TArray<FParkBay27>& Out) const;
	/** a parked car laid (painted by its hash with rd.CarPaint27, in components of their own); its colour, -1 unpainted */
	int32 ParkCar27(FName Piece, const FVector& At, float Yaw, uint32 Hash);
	/** a moving car's body painted by its hash; its colour, -1 unpainted (Force >= 0: that colour) */
	int32 PaintCar27(class UStaticMeshComponent* Body, FName Piece, uint32 Hash, int32 Force = -1);
	/** the palette's colour for a hash, -1 none */
	int32 PickColour27(uint32 Hash) const;
	/** a seated driver leant back about the hip by its kind's recline */
	void Recline27(class USkeletalMeshComponent* Sk, FName Piece) const;
	/** the junked vehicles laid in the back lots, yards and road ends (rd.Junk27; after the streets are built) */
	void LayJunk27();
	/** the traffic held where it stands (rd.TrafficHold27 1: the tests' pictures; the world's time dilation drew them black) */
	bool TrafficHeld27() const;
	TArray<FString> Junk27Lines;
	/** every parked car: "<piece>|<colour>|<x>|<y>"; every moving car's piece and colour by its index in Cars23 */
	TArray<FString> Parked27;
	TMap<int32, FName> CarPiece27; TMap<int32, int32> CarColour27;
	/** the paints made, by "<kind>#<slot>#<colour>" */
	TMap<FString, TWeakObjectPtr<class UMaterialInstanceDynamic>> Paints27;
	class UMaterialInterface* Paint27(FName Kind, int32 Slot, int32 Colour);
	// ---- the list of 2026-12-17, PR 6 (RDList29e.cpp, rd.EdgeBlend29): the town's drawn ground outside its wall eased into the wilds' ground.
	// The town ground's triangles outside the wall are drawn by a band of the same vertices in the wilds' material, its vertex data the town's
	// look at the wall and the world's own sample at the section's edge; the town ground keeps every vertex, only its index buffer changes
	/** the generator's wild tick: the band made once the town is built and the world ready (sampled on the thread pool), switched by
	 *  rd.EdgeBlend29 */
	void TickEdge29();
	/** the band shown and the town ground's triangles under it taken out (true), or the town ground whole and the band hidden */
	void ApplyEdge29(bool bOn);
	/** the band let go (its ground gone or built again) */
	void ResetEdge29();
	TWeakObjectPtr<class UProceduralMeshComponent> Edge29Ground, Edge29Band;
	TSharedPtr<FRDEdge29Job, ESPMode::ThreadSafe> Edge29Job;
	/** the town ground's index buffer whole and without the band's triangles */
	TArray<uint32> Edge29Full, Edge29Cut;
	/** each town ground vertex's weight in the band (0 the wall's foot, 1 the section's edge), -1 not in it */
	TArray<float> Edge29S;
	/** 0 waiting, 1 sampling, 2 made, 3 none (Edge29Why) */
	int32 Edge29State = 0, Edge29Verts = 0, Edge29Tris = 0, Edge29Samples = 0, Edge29Water = 0;
	double Edge29Ms = 0.0, Edge29Look = 0.0;
	bool bEdge29Shown = false;
	FString Edge29Why;
	/** (the review of PR #285) the town ground TownGround made last and which of its vertices it sank out of sight (under a floor or Heaven's
	 *  streets, the harbour's bed), set where it is made (RDTownPlan.cpp): the band takes its ground and its sunk vertices from here, not by a
	 *  name or a depth. A ground saved with the level has neither: the band finds it by its name and tells its sunk vertices by their heights */
	TWeakObjectPtr<class UProceduralMeshComponent> TownGroundMesh29;
	TArray<uint8> TownGroundSunk29;
private:
	/** the list of 2026-11-27's fourth phase (RDList18c.cpp): the square's stands' designs (by the stand's place), matched once a town */
	void PickStalls18();
	bool LayStall18(const FTownSpot& Sp);
	bool bStalls18Picked = false;
	TMap<FIntPoint, int32> Stalls18;
	void PostStallKeepers17();
	/** the list of 2026-12-24, PR 6 (RDCity31.cpp): the cities' set pieces planned (after every spot) and laid (after the town wall), a
	 *  building's dress (after its shell), what of them moves */
	struct FCitySetLaid31 { int32 Spec = -1; FName Piece; FVector At = FVector::ZeroVector; float Yaw = 0.f; FVector Scale = FVector::OneVector; FIntRect Tiles, Tiles2; };
	struct FCityLaid31 { int32 Bld = -1; FName Piece; FVector At = FVector::ZeroVector; float Yaw = 0.f, Scale = 1.f; FName How; };
	struct FCityMover31 { TWeakObjectPtr<USceneComponent> Pivot; TWeakObjectPtr<class UNiagaraComponent> Fx; FTransform Base; int32 Set = -1; FName Motion; FVector Axis = FVector::ForwardVector;
		float Speed = 0.f, Amp = 0.f, Phase = 0.f; bool bSky = false; TArray<TWeakObjectPtr<class UMaterialInstanceDynamic>> Mids; };
	float CitySkyGlow31 = -1.f;
	TArray<FCitySetLaid31> CitySets31Laid; TArray<FCityLaid31> CityLaid31; TArray<FCityMover31> CityMovers31; TArray<FString> CityWhy31;
	void PlanCity31();
	/** a tile of the town's ground its city paves back from the harbour's edge (FRDCityGround31::Quay) */
	bool CityQuay31(const FIntPoint& T) const;
public:
	/** the top of the stack the city's dress put on a building (its "Chimney", "Stack" or "StovePipe"), for the smoke of list 26 */
	bool StackOf31(int32 BI, FVector& Top) const;
	/** how far a facing's roof stands off the packs' 45 degree roof at the ridge (cm): a flat roof's the half span down */
	float RoofOff31(int32 BI, float HalfSpan) const;
private:
	void LayCity31();
	void CityDress31(int32 BI);
	void CityRoof31(int32 BI, float Top);
	/** a wall piece as an upper storey wears it: "<piece>Up" where the city's facing has one (the ground storey 0: itself) */
	FName CityUp31(FName Piece, int32 Storey) const;
	/** (PR 7) Vel Morrath's cathedral in the kit's marble: its piece's name (the old one where the kit has none), its roofs, spires, porch and
	 *  drapes; the porch's flights, on which the people posted there stand */
	FName HolyPc31(const TCHAR* Part, const TCHAR* Was) const;
	bool CathedralTop31(int32 BI, float T);
	void CathedralPorch31(const FVector& Edge, const FVector& Out, float T);
	FVector PorchAt31 = FVector::ZeroVector, PorchOut31 = FVector::ZeroVector;
	void TickCity31(float Dt, float Now, const FVector& Her);
	/** the lights of the cities' dress and set pieces, as rd.DressLights31 says (PR 16): read when it changes */
	TArray<TWeakObjectPtr<class UPointLightComponent>> CityLights31; int32 CityLightsMode31 = -1;
	void CityLight31(class UPointLightComponent* L);
	void TickCityLights31();
	FVector GateIn31() const;
public:
	/** (for the generator's GetCity31Lines / GetCityMovers31: this section's own part) */
	TArray<FString> City31Lines() const;
	/** how high the cathedral's porch stands over the ground at a point (cm; 0 off its flights) */
	float PorchLift31(const FVector2D& P) const;
	TArray<FString> CityMoverLines31() const;
private:
	/** the square's middle and axes, kept by the plan for PlanStalls17 */
	FVector Stall17Mid = FVector::ZeroVector, Stall17Ua = FVector::ForwardVector, Stall17Va = FVector::RightVector;
	USceneComponent* AddPivot(USceneComponent* Parent, const FTransform& Rel);
	UStaticMeshComponent* AddMesh(USceneComponent* Parent, UStaticMesh* Mesh, const FTransform& Rel, bool bCollision);

	// furnishing helpers: room-local geometry
	FBox2D RoomBox(const FRoom& Rm, float Inset = 0.f) const;
	/** points along the inside of a wall (side 0..3), every Spacing, keeping Clear cm from the lane door lines */
	TArray<FVector> WallSlots(const FRoom& Rm, int32 Side, float Spacing, float Clear, float Margin) const;
	static float InwardYaw(int32 Side);
	bool LaneFree(const FRoom& Rm, const FVector& P, float Radius) const;
	void FurnishWalls(FRandomStream& R, const FRoom& Rm, const TArray<FName>& Names, float Spacing, float Chance, bool bContainers = false, TArray<FPlacedPiece>* Placed = nullptr);
	void LightRoom(FRandomStream& R, const FRoom& Rm, int32 RoomIndex);

	// ---- the list of 2026-12-09, PR 1 (RDList26a.cpp): the dungeon's fixes
	/** a fountain room after its quadrants were tried (bLaid: one took it, at At): noted; else (rd.Fountain26) the fountain on the room's free
	 *  spot nearest its middle off the lanes, at 1, 0.85 or 0.7 of its size; else the room given back its kind and furnished as that from a
	 *  stream of its own, the draws the fountain room would have taken from R taken all the same. True: the room was given back (Furnish
	 *  returns) */
	bool FountainAfterQuads26(FRandomStream& R, int32 RI, FName Main, const FVector& At, bool bLaid);
	/** the fountain laid anywhere in the room it fits (its fixture and glow too); false: nowhere */
	bool FountainAnywhere26(int32 RI, FName Main, FVector& OutAt, float& OutScale);
	/** a piece's top over its foot, from its mesh's box through its Adjust (else its size) */
	float PieceTop26(FName Name, float Fallback) const;
};
