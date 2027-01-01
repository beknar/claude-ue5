// random_dungeon_level: shared data types (filled by pipeline/unreal/772_rd_level.py).
#pragma once

#include "CoreMinimal.h"
#include "RDDamage29.h"          // (the list of 2026-12-17, PR 14: ERDDamageType)
#include "RDTypes.generated.h"

/** the game's last tier (Heaven's dungeon's last: the list of 2026-11-12's sixth phase; 25 before): the town's prices and gold, the
 *  console's rd.Tier and the wilds' tiers run to it (SourceArt/balance/tier25.json's tiers.count says the same for the stages) */
constexpr int32 RDGameTierMax = 30;

/** the list of 2026-11-20: the object channel of her allies' capsules (Config/DefaultEngine.ini's "RDAlly", blocked by default):
 *  solid to her, passed by the monsters (each overlaps it) and her other allies; what blocks only pawns blocks it too */
#define ECC_RDAlly ECC_GameTraceChannel1

class UStaticMesh;
class USkeletalMesh;
class UAnimationAsset;
class UAnimSequenceBase;
class UNiagaraSystem;
class USoundBase;
class UFXSystemAsset;
class APawn;
class UTexture2D;
class UMaterialInterface;

/** A placeable mesh normalised by Adjust to the dungeon frame: origin at the footprint centre on the floor, front toward
 *  +X (furniture faces +X; wall pieces run along Y with their room face toward +X; floor tiles centred, top at z = 0;
 *  ceiling tiles centred, underside at z = 0). Size = footprint (X depth, Y width) and height after Adjust. */
USTRUCT(BlueprintType)
struct FRDPiece
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UStaticMesh> Mesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FTransform Adjust;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector Size = FVector(100);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bCollision = true;
	/** collision only (invisible blockers, e.g. behind cell bars whose own collision is unusable) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bHidden = false;
	/** hinge (door leaves: piece frame, the leaf spans +Y from it) or lid hinge (containers: piece frame) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector Hinge = FVector::ZeroVector;
	/** containers: the lid / door part that moves (same Adjust as Mesh) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UStaticMesh> Moving = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UStaticMesh> Moving2 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector Hinge2 = FVector::ZeroVector;
	/** prefab: an actor blueprint spawned instead of an instanced mesh (Mesh may stay empty); Adjust applies */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TSubclassOf<AActor> ActorClass;
	/** Brokenspire: the mesh drawn in this material instead of its own (a burned house's timbers: House Forge's burnt wood) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<class UMaterialInterface> Material = nullptr;
	/** Brokenspire (the third list, 2026-11-02): small things in their thousands (the short grass, the garden's plants) fade
	 *  out from this distance on (cm; 0: always drawn) and cast no shadow */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CullDistance = 0.f;
};

/** the list of 2026-11-27's fourth phase (951 stalls, RDList18c.cpp): a square stand's design, its parts pieces of the generator's table laid
 *  in the stand's frame (its counter +X); the trades it suits (RDList17b.cpp's twelve; none: any), the modern (Heaven's) or the medieval */
USTRUCT(BlueprintType)
struct FRDStallDesign18
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") FName Id;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") bool bModern = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") TArray<FName> Parts;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") TArray<int32> Trades;
	/** each part's own place in the stand's frame (PR #149's review: Heaven's boxes share one piece a material, Stall18.Box.<material>, and
	 *  are placed by this; a pack's part's place is its piece's Adjust and this is identity) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") TArray<FTransform> PartXf;
};

/** the list of 2026-11-27's fifth phase (951 gates, RDList18d.cpp): a town gate's design in the gate's frame (its way out +X, the wall along
 *  Y, the 4 m gap about the origin): its frame's pieces (static), its leaf's pieces (the one portcullis mover), each placed by its piece's
 *  Adjust and its own transform; how far the leaf rises, the length of wall it takes each side of the gap, whether the wall's stretched
 *  lintel stands over it, and its levers' place along the wall */
USTRUCT(BlueprintType)
struct FRDGateDesign18
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") FName Id;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") bool bModern = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") TArray<FName> Frame;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") TArray<FTransform> FrameXf;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") TArray<FName> Leaf;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") TArray<FTransform> LeafXf;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") float Lift = 275.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") float WallCut = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") bool bLintel = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") float LeverY = 320.f;
};

/** the list of 2026-11-27's third phase (951 windows, RDList18b.cpp): a window opening measured on its piece's or house mesh's own faces.
 *  Key: a window piece's name (Side 0: Box in the piece frame, X from its inner face to its outer, Y along the wall, Z up), or a village house
 *  mesh's path (Side 1 to 4: its +X, -X, +Y, -Y wall; Box's X the reveal's faces along that axis, Y the opening along the wall, Z up) */
USTRUCT(BlueprintType)
struct FRDWindowHole18
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") FName Key;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") int32 Side = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") FBox Box = FBox(ForceInit);
};

/** the list of 2026-11-22's phase 27: a part of one of the Alien Planet pack's baked clusters (947 world): a piece, placed in the cluster's frame */
USTRUCT(BlueprintType)
struct FRDAlienPart27
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") FName Piece;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") FTransform Xf;
};

/** one of the pack's level instances its PCG graphs copy (LI_*: flowers, pebbles, spike rocks, trees...), centred on its middle;
 *  bBlocks: its tiles are blocked (spike rocks, trees), else walked through (plants, pebbles) */
USTRUCT(BlueprintType)
struct FRDAlienCluster27
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") FName Kind;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") FVector2D Half = FVector2D(100.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") bool bBlocks = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") TArray<FRDAlienPart27> Parts;
};

/** random_dungeonmagic_level5: what a monster's blow does to her besides its damage */
UENUM(BlueprintType)
enum class ERDMonsterAbility : uint8
{
	None, Poison, Weaken, Slow
};

/** the list of 2026-11-10: what a townsperson of a role says ("generate at least 30 different things the non-interactive NPCs
 *  can say depending on what their job is"), for every town (Town empty) or one (its name: Heaven's modern people, Brokenspire's
 *  castle lines); bOnly: that town's lines alone, the shared ones left out; ExceptTown: not in these towns (comma-separated: a line
 *  that names a town is not said in it (PR #41's review)) */
USTRUCT(BlueprintType)
struct FRDRoleLines
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") FName Role;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") FString Town;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") bool bOnly = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") FString ExceptTown;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") TArray<FString> Lines;
};

/** the list of 2026-11-10's sixth phase ("the buildings in the wilderness do not have an interior and there is no way to get
 *  inside"): a wild house's mesh with its doorways open (the village houses' _open copies), its doors' leaves on their hinges and
 *  its inside (mesh units: the house is laid at the generator's WildHouseScale), measured by 916 */
USTRUCT(BlueprintType)
struct FRDWildHouseDoor
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") TObjectPtr<UStaticMesh> Leaf = nullptr;
	/** its hinge in the house mesh's frame; the leaf runs +Y from it */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") FVector Pivot = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") float Width = 148.f;
};
/** the list of 2026-12-25 (RDList32e.cpp): a part of a village's piece that moves, where it is on it (cm): it turns about its own axis (Spin,
 *  turns a minute), rises and sinks by Bob (cm) once in BobSecs (Hammer: up slowly, down at once), or goes round the piece's middle (Orbit) */
USTRUCT(BlueprintType)
struct FRDVillageMove32
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village32") TObjectPtr<UStaticMesh> Mesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village32") FVector At = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village32") FRotator Tilt = FRotator::ZeroRotator;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village32") float Scale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village32") FVector Axis = FVector::UpVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village32") float Spin = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village32") float Orbit = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village32") float Bob = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village32") float BobSecs = 6.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village32") bool bHammer = false;
};
/** a light of a village's piece (candelas; bNight: from dusk to bed time only) */
USTRUCT(BlueprintType)
struct FRDVillageLight32
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village32") FVector At = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village32") float Candelas = 40.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village32") FLinearColor Color = FLinearColor(1.f, 0.74f, 0.46f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village32") float Radius = 900.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village32") bool bNight = true;
	/** a lamp: lit from dusk to dawn (bNight: a room's, out at the household's bed) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village32") bool bLamp = false;
};
/** a piece of a forge, holy or arcane village, "<Kind>.<Name>" (985 villages, SourceArt/list32/villages32.json) */
USTRUCT(BlueprintType)
struct FRDVillagePiece32
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village32") FName Id;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village32") TObjectPtr<UStaticMesh> Mesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village32") TArray<FRDVillageMove32> Moves;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village32") TArray<FRDVillageLight32> Lights;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village32") TArray<FVector> Smoke;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village32") TArray<FRDWildHouseDoor> Doors;
	/** its room (an open one: a temple, a forge, a hall), its floor over its ground */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village32") FVector2D InMin = FVector2D::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village32") FVector2D InMax = FVector2D::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Village32") float FloorZ = 0.f;
};
USTRUCT(BlueprintType)
struct FRDWildHouse
{
	GENERATED_BODY()
	/** the list of 2026-12-25 (RDList32e.cpp): its own floor's height over its mesh's ground (cm; 0: the wooden tiles laid at its ground) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") float FloorZ = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") TObjectPtr<UStaticMesh> Mesh = nullptr;
	/** its room inside the walls (mesh units) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") FVector2D InMin = FVector2D(-600.f, -500.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") FVector2D InMax = FVector2D(600.f, 500.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") TArray<FRDWildHouseDoor> Doors;
	/** the list of 2026-12-26 (RDList33e.cpp): its furniture where the house's own shape wants it: "<piece>|x|y|yaw[|<container's kind>]" (cm, its mesh's frame; the scrap kit's
	 *  piece "W33.<piece>" where there is one); empty: laid by its room as before */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") TArray<FString> Furn33;
};

/** the list of 2026-11-11's fourth phase ("all the farms use the exact same design. have at least 50 different designs for farms,
 *  and they should all have interiors"): one part of a farmstead's design (919, SourceArt/wilderness/farm_designs.json), in the
 *  farm's frame (metres along its way U and across it V): a building of the town's kit (house, barn, shed, coop, granary: Nx tiles
 *  deep along its door's way (its +X after Yaw), Ny wide; Style 0 timber, 1 stone, 2 thatch; Animals in a barn's stall), a pen
 *  (Hu, Hv half sizes; Shape 0 a rectangle, 1 two pens side by side, 2 round), a garden (Variant: its crops, Town.CropN by digit), or
 *  a yard thing (well, cart, woodpile, hay, trough, scarecrow) */
USTRUCT(BlueprintType)
struct FRDFarmPart
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") FName Kind;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") float U = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") float V = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") float Yaw = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") int32 Nx = 3;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") int32 Ny = 3;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") float Hu = 3.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") float Hv = 3.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") int32 Style = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") int32 Shape = 0;
	/** the animals: "Kind:count", several comma-separated (a double pen's two halves) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") FString Animals;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") FString Variant;
};
USTRUCT(BlueprintType)
struct FRDFarmDesign
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") FName Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") TArray<FRDFarmPart> Parts;
};

/** the list of 2026-11-10: a crowd body's separate parts (the NPC Characters pack's _Full_02 bodies carry their heads and hair as
 *  meshes of their own, Separate/), following the body (leader pose); CrowdParts[i] goes with CrowdMeshes[i] */
USTRUCT(BlueprintType)
struct FRDCrowdParts
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") TArray<TObjectPtr<USkeletalMesh>> Parts;
};

/** the list of 2026-12-28, PR 6 (stage 987 `cars`, RDList34d.cpp): a car body of Heaven's streets: its piece at its true size, its class (car, taxi, police, van, truck, bus, moto), how often it
 *  is met, where its driver and passenger sit (cm, the piece's frame: +X its front, +Z up from the road, the seated clip's root on the car's floor) and their bodies' scales, its roof over the driver */
USTRUCT(BlueprintType)
struct FRDCar34
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") FName Piece;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") FName Class = TEXT("car");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") float Weight = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") FVector Driver = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") float DriverScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") FVector Rider = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") float RiderScale = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Car") float Roof = 0.f;
};

/** The list of 2026-12-25, PR 11 (RDList32f.cpp): a firearm in its hand (FRDMonsterDef::WeaponMesh): its shot leaves the barrel's end */
USTRUCT(BlueprintType)
struct FRDGun32
{
	GENERATED_BODY()
	/** the barrel's end in the weapon's own frame (cm; zero: no gun) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector Muzzle = FVector::ZeroVector;
	/** a shot's spread (degrees either way), its pellets, how many shots it holds (0: never reloads) and how long it reloads */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Spread = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Pellets = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Magazine = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Reload = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> ReloadClip = nullptr;
	/** the generator's Sounds of its shot and its reload */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName ShotSound = NAME_None;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName ReloadSound = NAME_None;
	/** the distance its bearer keeps from its foe (cm; 0: it comes on as every shooter), and whether it goes behind what stands near to reload */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Keep = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bCover = false;
};

/** The list of 2026-12-28, PR 12 (RDBunkerFoes34.cpp): what a bunker's own kinds do besides a blow and a shot; every field off by default */
USTRUCT(BlueprintType)
struct FRDFoe34
{
	GENERATED_BODY()
	/** it bursts BurstAfter seconds after it is killed: within BurstCm, BurstShare of its blow, less the farther off, of the type BurstType (an effect and no
	 *  BurstCm: only seen and heard) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BurstCm = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BurstAfter = 0.9f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BurstShare = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) ERDDamageType BurstType = ERDDamageType::None;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> BurstFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BurstFxScale = 1.f;
	/** a shield held before it: the share of a hit it stops from within ShieldArc degrees of its front, but while it is stunned or its attack ShieldDown
	 *  (which of its attacks; -1 none) is under way */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ShieldStop = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ShieldArc = 60.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 ShieldDown = -1;
	/** a machine: sparks and no blood */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bMachine = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> SparkFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SparkScale = 1.f;
	/** it stands where it was set: TurnBone turned at its foe about TurnAxis (up, in the frame of the bone's parent) in the place of its body; its Walk is the clip it
	 *  plays while it aims */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bFixed = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName TurnBone = NAME_None;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector TurnAxis = FVector::UpVector;
	/** a shot of so many rounds, ShotGap seconds apart, the shot's damage shared by them; it leaves MuzzleBone at Muzzle (cm, the bone's frame) with ShotSound (one of
	 *  the generator's Sounds) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Shots = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ShotGap = 0.12f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName MuzzleBone = NAME_None;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector Muzzle = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName ShotSound = NAME_None;
	/** at least so long from one flinch to the next (0: at every blow); which of its attacks knocks her down (-1: none) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FlinchGap = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Knock = -1;
};

/** A wandering monster type: its own skeletal mesh and idle / walk clips (played directly, no AnimBP). */
USTRUCT(BlueprintType)
struct FRDMonsterDef
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<USkeletalMesh> Mesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> Idle = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> Walk = nullptr;
	/** walking speed (cm/s) and the root speed of the walk clip at rate 1 (play rate = speed / this) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float WalkSpeed = 140.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float WalkClipSpeed = 140.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CapsuleRadius = 40.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CapsuleHalfHeight = 90.f;
	/** mesh relative transform: z (feet on the capsule bottom), yaw (mesh forward to +X), scale */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MeshZ = -90.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MeshYaw = -90.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Scale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Weight = 1.f;
	// ---- fighting (random_dungeoncombat_level): clips played directly, like idle / walk
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<TObjectPtr<UAnimationAsset>> Attacks;
	/** seconds into each attack clip at which the blow lands */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<float> HitTimes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> GetHit = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> Death = nullptr;
	/** this kind's hit points and damage against the average monster (the generator scales the average to the player) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HealthFactor = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DamageFactor = 1.f;
	/** how far beyond its own capsule a blow reaches (cm), and seconds between two attacks */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Reach = 110.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AttackInterval = 1.6f;
	/** its voice and footsteps: the generator's Sounds "Monster.<SoundSet>.Step / Hurt / Roar / Attack / Death / Idle" */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName SoundSet;
	/** ground covered between two footstep sounds (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float StepLength = 80.f;
	// ---- random_dungeonmagic_level5: the monster gallery's tiers (docs/monsters.md, pipeline/unreal/859)
	/** the tier of rooms it lives in (0: any; with the generator's MaxTier a section spawns only the kinds of its tier) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Tier = 0;
	/** (the rebalance to tier 25, the list of 2026-11-08b's fifth phase) the wilderness's tiers it meets her in, Min to Max
	 *  (0: its Tier): the dungeons' kinds spread along the roads from Brokenspire to Heaven */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 WildTierMin = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 WildTierMax = 0;
	/** what its blow does to her besides its damage (none, poison: hit points over a few seconds, weaken: her blows and
	 *  spells do less for a while, slow: she moves slower for a while); the generator's tier scales how strong */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) ERDMonsterAbility Ability = ERDMonsterAbility::None;
	/** parts that follow its body (on its skeleton: a head, a weapon made on the same skeleton) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<TObjectPtr<USkeletalMesh>> Parts;
	/** a weapon in its hand (a static mesh on HandBone, placed by WeaponGrip) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UStaticMesh> WeaponMesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName WeaponBone = NAME_None;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FTransform WeaponGrip;
	/** the gallery's name (the HUD's bar shows it) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Title;
	/** its look instead of its mesh's own (every slot; none: the mesh's): The War Engine's iron golem (2026-11-07) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<class UMaterialInterface> Material = nullptr;
	// ---- mistward_castle, the list of 2026-10-31b (docs/improvements5.txt; RDMistward5.cpp, pipeline/unreal/879): a shot
	// from afar in its kind's theme (half the kinds), weaker than its blow and with a longer wait
	/** it shoots: from RangedMin out to RangedRange (cm), with a sight line; RangedDamage of its blow's damage; then waits
	 *  RangedCooldown seconds before shooting again (at its kind's AttackInterval: a tier that quickens its blows quickens
	 *  this as much, so the wait stays longer than its blows'); its blows keep their own interval */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bShoots = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RangedRange = 800.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RangedMin = 300.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RangedDamage = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RangedCooldown = 4.f;
	/** the shot's speed (cm/s) and its effects: in flight, at the hand that throws it, where it lands */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RangedSpeed = 1500.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> RangedFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> RangedMuzzleFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> RangedHitFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RangedFxScale = 1.f;
	/** the clip it shoots with (its Shout or Shot clip, else its first attack) and when in it the shot leaves (a share of
	 *  the clip's length) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> RangedClip = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RangedRelease = 0.5f;
	/** what the shot is ("a thrown axe": the HUD's line when it lands) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString RangedTheme;
	// ---- mistward_castle's final boss (the user's spec of 2026-11-03: Aurorim; RDAurorim.cpp, pipeline/unreal/889)
	/** it levitates: its mesh raised this far over its capsule (cm), bobbing HoverBob up and down every HoverPeriod seconds;
	 *  down on the floor when it dies */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HoverHeight = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HoverBob = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HoverPeriod = 1.6f;
	/** a flyer whose own clips carry it up (the list of 2026-11-22's phase 25: Military_Drone's quadcopters): its mesh lowered this far
	 *  when it dies, onto the floor, where a levitating kind only loses its hover */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DeathDrop = 0.f;
	/** its shot is a thing that flies (a thrown lance): this mesh along the shot's way, turned by RangedMeshRot from the way's
	 *  rotation (the lance's point is its +Z: pitch -90 lays it along the way) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UStaticMesh> RangedMesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RangedMeshScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FRotator RangedMeshRot = FRotator::ZeroRotator;
	/** a beam of light from above at its foe from BeamMin to BeamMax (cm): its BeamClip, at BeamRelease of it a mark where its
	 *  foe stands, and BeamDelay seconds after the light falls there: BeamDamage of its blow's damage within BeamRadius; then it
	 *  waits BeamCooldown seconds (scaled as its blows' interval with its tier) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bSkyBeam = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BeamMin = 400.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BeamMax = 1400.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BeamDamage = 0.9f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BeamRadius = 220.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BeamDelay = 0.9f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BeamCooldown = 6.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> BeamClip = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BeamRelease = 0.6f;
	/** the light falling (from above), the mark on the floor before it, the burst where it lands */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> BeamFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> BeamMarkFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> BeamHitFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BeamFxScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BeamMarkScale = 1.f;
	/** each effect's scale goes into its User.Scale (the Stylized Shields packs) rather than its component's (a system that
	 *  honours both is scaled twice) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bBeamFxUserScale = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bBeamMarkUserScale = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bBeamHitUserScale = false;
	/** effects round its fists while it strikes with them (wind): each FistFx[i] at FistFxScale[i] on every bone of FistBones,
	 *  from the blow's start to its end */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<TObjectPtr<UFXSystemAsset>> FistFx;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<float> FistFxScale;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<bool> FistFxUserScale;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> FistBones;
	// ---- the list of 2026-11-22's phase 25 (the fortress's defenders, RDFortress25.cpp, 947): a medic heals its side
	/** it heals: in a fight, the most hurt of its side within HealRange (with a sight line, missing HealBelow of its hit points or
	 *  more) gets HealShare of its hit points back at HealRelease of HealClip (else its first attack); then it waits HealCooldown */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bHeals = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HealRange = 1000.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HealShare = 0.3f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HealBelow = 0.15f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HealCooldown = 6.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> HealClip = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HealRelease = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> HealFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HealFxScale = 1.f;
	/** its look's variant: these materials slot by slot over its mesh's own (none: the mesh's); a kind's colour or design */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<TObjectPtr<class UMaterialInterface>> Materials;
	/** the list of 2026-12-17, PR 14 (979 types, SourceArt/list29/monster_types29.json): the damage types of its blows, of its shot
	 *  (bShoots) and of its beam from above (bSkyBeam) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) ERDDamageType BlowType = ERDDamageType::None;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) ERDDamageType ShotType = ERDDamageType::None;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) ERDDamageType BeamType = ERDDamageType::None;
	// the list of 2026-12-17, PR 15 (RDList29n.cpp): its resistances and weaknesses by type (979 resist, SourceArt/list29/monster_resist29.json):
	// its magic by tier, a second magic at tiers 25-30 by its look, its body's by its nature
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FRDResist29> Resists29;
	// ---- the list of 2026-12-25, PR 6 (RDList32b.cpp): what a big beast, a horde or a vehicle needs; every field off by default
	/** it runs: its own clip and speed after a foe or away from one (RunSpeed cm/s, 0: the chase's capped walk), the clip's ground speed at rate 1;
	 *  a kind with a run crossfades its clips */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> Run = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RunSpeed = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RunClipSpeed = 400.f;
	/** how fast it turns (degrees a second; 0: as every kind) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TurnRate = 0.f;
	/** for each attack, the way its blow goes from its front (degrees, + to its right; 180: behind) and how wide (none: in front, as every kind) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<float> AttackYaws;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<float> AttackArcs;
	/** its body: balls on these bones (cm at Scale 1): her blows, bolts and spells reach them, its own blows reach from them, she is pushed out of them */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> BodyBones;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<float> BodyRadii;
	/** its side, the sides it fights, how far it sees one (cm), its blow at one of them against its blow at her */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Side = NAME_None;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> Foes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SideSight = 3500.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SideBlow = 1.f;
	/** struck, or its herd struck, it runs from the one who did it rather than fight */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bFlees = false;
	/** how far from its home it goes after a foe (cm; 0: 60 m, as every kind) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Leash = 0.f;
	/** clips it plays while it stands (it grazes, it looks about) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<TObjectPtr<UAnimationAsset>> Rests;
	/** the clip it plays as it notices a foe (a roar; none: at it at once) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> RoarClip = nullptr;
	/** PR 11: the firearm in its hand */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FRDGun32 Gun32;
	/** the list of 2026-12-28, PR 12: a bunker's own kind */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FRDFoe34 Foe34;
};

/** Sounds for one occasion ("Player.Hurt", "Env.DoorOpen", "Monster.Troll.Roar"...): one of them is played each time,
 *  at Volume and Pitch (+- PitchVariation). Unless b2D it is played where it happens and fades with the distance to the
 *  player: full volume within InnerRadius, silent FalloffDistance beyond that. */
USTRUCT(BlueprintType)
struct FRDSoundSet
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<TObjectPtr<USoundBase>> Sounds;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Volume = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Pitch = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PitchVariation = 0.05f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float InnerRadius = 200.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FalloffDistance = 2500.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool b2D = false;
};

/** An effect on her body during an attack (the Martial Artist's chi attacks, the user's of 2026-10-29: wind round her fist,
 *  lightning round her leg...). From StartAt to StopAt (seconds of the clip) it follows Bone (Offset in the bone's space),
 *  turned as she faces (Turn on top: the bones of a Tripo rig point every way); then it fades for Life seconds and is
 *  destroyed. StopAt <= StartAt: a one-shot (fireworks off the kick, a spark at each punch) left where the bone is at
 *  StartAt, destroyed after Life. bUserScale: the packs' User.Scale (else the component's scale). */
USTRUCT(BlueprintType)
struct FRDLimbFx
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> Fx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Bone = TEXT("hand_r");
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector Offset = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FRotator Turn = FRotator::ZeroRotator;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Scale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float StartAt = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float StopAt = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Life = 0.4f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bUserScale = true;
};

/** the list of 2026-12-28, PR 13 (988 loot, RDGuns34.cpp): what makes a weapon a gun. The rest of it is a crossbow's (bSpell with a BoltMesh: hold,
 *  clip, muzzle, speed, range); Magazine 0: no gun */
USTRUCT(BlueprintType)
struct FRDGun34
{
	GENERATED_BODY()
	/** shots it holds; seconds a reload takes; what it is loaded with (an item) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Magazine = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ReloadSeconds = 2.4f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Shell = NAME_None;
	/** pellets a shot (its damage shared among them), each within Spread degrees of the aim */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Pellets = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Spread = 0.f;
	/** a flame thrower: nothing flies: everyone within FlameAngle degrees either side of the aim and the weapon's Reach burns */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bFlame = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FlameAngle = 22.f;
	/** the weapon's BoltMesh is drawn as it flies (a bolt pistol's, a nail gun's); a bullet's is not: its tracer is the BoltEffect */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bDrawBolt = false;
	/** a shot is heard this far (m): a wall between halves it, two stop it */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float NoiseM = 30.f;
	/** a sound set of the generator's, and a clip (none: her arms stay as they are) for the reload */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName ReloadSound = NAME_None;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> ReloadClip = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> MuzzleEffect = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MuzzleScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> FlameEffect = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FlameScale = 1.f;
	/** with no shell left it strikes: a club's clips, blow, hold and sound in the place of its own */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<TObjectPtr<UAnimSequenceBase>> ClubAttacks;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<float> ClubStarts;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<float> ClubEnds;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<float> ClubHits;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ClubRate = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ClubReach = 170.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ClubArc = 120.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ClubDamage = 10.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FTransform ClubGrip;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName ClubSound = NAME_None;
};

/** One of the player's melee weapons: the mesh in her hand (and a shield on her other arm), what it does, and the
 *  clips she wields it with (retargeted to her skeleton by pipeline/unreal/790). */
USTRUCT(BlueprintType)
struct FRDWeaponDef
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Name;
	/** the list of 2026-11-11: what the player is shown for it, when not its Name (the Martial Artist's "Fists" are shown as
	 *  "Basic Attacks"; the Name stays its key in saves, the quick bar and the tables) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Label;
	FString Shown() const { return Label.IsEmpty() ? Name.ToString() : Label; }
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UStaticMesh> Mesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName HandBone = TEXT("hand_r");
	/** the mesh relative to the hand bone */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FTransform Grip;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UStaticMesh> OffHandMesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName OffHandBone = TEXT("lowerarm_l");
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FTransform OffHandGrip;
	/** hit points a blow takes; how far it reaches from her to a monster's capsule (cm); the arc in front of her (degrees) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Damage = 20.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Reach = 170.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Arc = 120.f;
	/** attack clips, played in turn; of each the part played (seconds: start, end; 0 = the clip's end) and when the blow lands */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<TObjectPtr<UAnimSequenceBase>> Attacks;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<float> AttackStarts;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<float> AttackEnds;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<float> HitTimes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PlayRate = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> GetHit = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> Death = nullptr;
	// ---- a spell (random_dungeonmagic_level): at the hit time a bolt leaves her hand instead of a blow landing. It flies
	// at BoltSpeed after the monster she turned to (steering at most BoltTurnRate degrees a second), at most Reach cm,
	// and bursts on the first monster or wall it meets: that monster takes Damage, every other one within BoltSplash cm
	// of the burst half of it. Arc is not used.
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bSpell = false;
	/** a spell cast with keys of its own (right mouse button or E; Y or the left trigger) while the weapon she has drawn
	 *  stays in her hand (random_dungeonmagic_level2: the fire from her left hand, the sword in her right); the number
	 *  keys do not draw it */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bAlongside = false;
	/** where the bolt leaves her (and the charge burns while she gathers it) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName SpellBone = TEXT("hand_r");
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BoltSpeed = 1600.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BoltTurnRate = 220.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BoltSplash = 170.f;
	/** the farthest its bolt flies before it bursts (cm; 0: its Reach and 1.5 m more). The Martial Artist's chi attacks:
	 *  4 m (the user's of 2026-10-28); with no monster within it, a chi attack is refused unless bChiWithoutTarget */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BoltRange = 0.f;
	/** a chi attack's burst effect destroyed this long after it began (s; 0: 2 s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BurstLife = 0.f;
	/** effects (a Niagara system or a Cascade particle system): on her hand from the start of the cast to the release,
	 *  on the bolt, and where it bursts; each with its scale. When the charge is the same system as the bolt, the charge
	 *  itself leaves her hand as the bolt (a system that takes a while to build up is full grown when it flies). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> ChargeEffect = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ChargeEffectScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> BoltEffect = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BoltEffectScale = 1.f;
	/** a second system on the bolt (its core, under the flames) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> BoltCoreEffect = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BoltCoreEffectScale = 1.f;
	/** the burst: a one-shot system, and flames that burn on where it burst for BurstFlameSeconds (a looping system is
	 *  stopped then and its particles die away) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> BurstEffect = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BurstEffectScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> BurstFlameEffect = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BurstFlameEffectScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BurstFlameSeconds = 0.6f;
	/** effects on her fists and legs while the attack plays (FRDLimbFx; the Martial Artist's chi attacks) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FRDLimbFx> LimbFx;
	/** the bolt lights what it passes (a point light that goes with it; brighter for a moment where it bursts) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FLinearColor SpellLightColor = FLinearColor(1.f, 0.45f, 0.12f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SpellLightIntensity = 0.f;
	// ---- a crossbow (random_dungeonmagic_level3): a spell whose bolt is a mesh, shot from the weapon (BoltTurnRate 0:
	// it flies straight at the monster she turned to)
	/** the flying bolt's mesh, placed by BoltMeshTransform in the bolt's frame (+X the way it flies, its point at the origin) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UStaticMesh> BoltMesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FTransform BoltMeshTransform;
	/** the bolt leaves from BoltMuzzle, a point of the weapon's mesh (its own space), instead of SpellBone */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bBoltFromWeapon = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector BoltMuzzle = FVector::ZeroVector;
	/** the next bolt lies on the weapon (LoadedBoltTransform: the bolt mesh relative to the weapon's mesh), gone from the
	 *  shot until the attack is over (she has loaded it again) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bShowLoadedBolt = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FTransform LoadedBoltTransform;
	/** seconds a bolt stays stuck where it struck a wall, a door or the floor */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BoltStickSeconds = 0.f;
	// ---- where the weapon is carried while another one is drawn (none: out of sight), and its off-hand mesh
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName HolsterBone = NAME_None;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FTransform HolsterGrip;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName OffHandHolsterBone = NAME_None;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FTransform OffHandHolsterGrip;
	/** random_dungeonmagic_level4: the mana a cast takes (0: none; a cast is refused while she has less) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ManaCost = 0.f;
	/** random_dungeonmagic_level4: its picture among the generator's UIArt (none: the HUD shows its name only) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Icon = NAME_None;
	// ---- random_dungeonmagic_level5: a weapon found in a container (an item of kind Weapon, made for her hero)
	/** its sounds are those of this name ("Player.Hit.<SoundKey>", "Player.Cast.<SoundKey>"...; none: its own Name) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName SoundKey = NAME_None;
	/** blows (or bolts) that land before it breaks (0: it never breaks: the weapons she starts with) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Durability = 0.f;
	/** the weapons table's ratings (1 the worst, 10 the best; 0: none) and its type, for the inventory */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 SpeedRating = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 DamageRating = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString WeaponType;
	/** the item it came from (none: one she starts with) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Item = NAME_None;
	// ---- random_dungeonmagic_level5: the spell table (the generator's Spells)
	/** the spell of the generator's Spells it casts (-1: none, a weapon or a plain bolt); its release does what the spell's
	 *  Kind says, the bolt (for the spells that fly) with the spell's effects */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 SpellIndex = -1;
	/** seconds before it can be cast again (0: none) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Cooldown = 0.f;
	/** mistward_castle (docs/improvements2.txt): the slash put on it (the generator's Slashes by name; none: none). Its
	 *  effect plays on every swing (or shot) and its bonus and effect land with every hit */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Slash = NAME_None;
	/** mistward_castle (docs/improvements3.txt, the Summoner's summons): a cast takes this share of her mana pool (0: ManaCost);
	 *  ManaCost follows her pool (URDCombatComponent::UpdateManaShares) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ManaShare = 0.f;
	/** mistward_castle (docs/improvements3.txt): a scroll being read: a spell weapon of no mana that stands after hers for the
	 *  cast only (not on the bar, not in the inventory, gone when its cast and its bolts are done) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bScroll = false;
	/** the list of 2026-11-20 (item 13): her bare hands (no mesh; its attack refused): a weapon put away */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bUnarmed15 = false;
	/** the list of 2026-12-17, PR 14 (979 types): what its blows (or its bolts) deal: swords and axes slash, blades, spears, bows and
	 *  crossbows pierce, clubs and fists blunt; a spell weapon its spell's (FRDSpellDef::DamageType comes first) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) ERDDamageType DamageType = ERDDamageType::None;
	/** the list of 2026-12-17, PR 17 (979 blunt, RDList29w.cpp): a flail. Mesh is its haft; its chain (FlailLinks29 links of
	 *  FlailLink29, FlailPitch29 cm from one link's middle to the next's) hangs from FlailTip29 (the haft mesh's space) with its head
	 *  (FlailHead29: its eye at its origin, the ball along +X) at the end, swung by URDFlail29Component (none: no flail) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UStaticMesh> FlailHead29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UStaticMesh> FlailLink29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 FlailLinks29 = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FlailPitch29 = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector FlailTip29 = FVector::ZeroVector;
	/** the list of 2026-12-28, PR 13: a gun (Gun34.Magazine 0: none); bClub34 while it is a club for want of shells (in play, not in the data) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FRDGun34 Gun34;
	UPROPERTY(Transient, BlueprintReadOnly) bool bClub34 = false;
};

/** mistward_castle (docs/improvements2.txt): what a slash does with a hit, besides its bonus damage */
UENUM(BlueprintType)
enum class ERDSlashEffect : uint8
{
	/** Amount more of the hit over Seconds (fire) */
	Burn,
	/** the monster Amount slower for Seconds (frost) */
	Slow,
	/** Amount of hurt over Seconds (poison) */
	Poison,
	/** her speed Amount more for Seconds */
	Swift,
	/** Amount of the hit's damage back to her as hit points */
	Drain,
	/** the monster pushed Amount cm */
	Knockback,
	/** Amount hit points a second for Seconds */
	Regen,
	/** Amount of the blows on her miss for Seconds */
	Evade,
	/** her next blow taken is absorbed (at most once every Seconds) */
	Shield,
	/** Count more monsters within Radius take Amount of the hit */
	Chain,
	/** the monster's blows miss Amount of the time for Seconds */
	Blind,
	/** an arc in front of her: every monster in it slowed Amount for Seconds and pushed Radius cm */
	Tide,
	/** every monster within Radius takes the hit too, and burns Amount more of it over Seconds */
	Inferno,
	/** the hit ignores armour; the monster takes Amount more damage for Seconds */
	Curse,
	/** her attacks Amount faster for Seconds */
	Haste,
	/** Amount of the blows on her are turned back on the attacker for Seconds */
	Deflect,
	/** burning ground within Radius: Amount hurt a second for Seconds */
	Magma,
	/** monsters within Radius pulled to the one she hit and slowed Amount */
	Void,
	/** the monster held for Seconds (once every Radius seconds for each monster) */
	Stun,
	/** each hit one of Burn, Slow, Poison, Drain at random */
	Prismatic,
	// ---- the list of 2026-11-11: ten more (the Weapon Slash pack's looks, RDList11c.cpp)
	/** every monster in an arc before her within Radius takes Amount of the hit */
	Cleave,
	/** a monster under Amount of its hit points takes the hit again */
	Execute,
	/** Amount of the hit bled over Seconds, stacking with each hit */
	Bleed,
	/** the monster takes Amount more from everything for Seconds */
	Sunder,
	/** the hit comes again, Amount of it, a moment later */
	Echo,
	/** the ground shakes: every monster within Radius held for Seconds */
	Quake,
	/** a kill with it gives her Amount of her hit points back */
	Rally,
	/** every monster round her within Radius takes Amount of the hit */
	Whirl,
	/** the monster's blows Amount weaker for Seconds */
	Weaken,
	/** a kill with it bursts: every monster within Radius takes Amount of the hit */
	Soulfire
};

/** the list of 2026-11-11: the Warlock's curses (a Curse spell's CurseEffect; RDList11c.cpp) */
UENUM(BlueprintType)
enum class ERDCurseEffect : uint8
{
	/** (an older curse: Curse of Frailty's share on what it takes and deals) */
	None,
	/** 6 % of its hit points as poison over 8 s, up to 3 at once */
	Rot,
	/** an area: 30 % slower, its blows 15 % slower, for 6 s */
	Lethargy,
	/** marked through walls for 20 s, her blows 10 % likelier to strike twice as hard; one mark at a time */
	Hunted,
	/** killed while cursed: 50 % more gold, 15 % a thing besides */
	Greed,
	/** no shot, beam or ability for 3 s (1.5 s an elite or a boss) */
	Silence,
	/** half the healing it gets and none of its own for 10 s */
	Withering,
	/** 25 % more from blows of weapons for 8 s, and those that strike twice as hard knock it down */
	Brittle,
	/** 15 % of every hurt it takes heals her, for 10 s */
	Leech,
	/** an area: they run from her for 3 s and take 15 % more; one that takes a tenth of its hit points stops running */
	Dread,
	/** killed while cursed: its curses go to up to 3 within 8 m with the time they had left */
	Contagion,
	/** 40 % more from one element (fire, frost, shock, shadow: the element of the spell she cast last) for 12 s */
	Ruin,
	/** up to 4 bound for 8 s: 30 % of what one takes is split among the others */
	Kinship,
	/** after 10 s it takes half of all it took meanwhile; under a fifth of its hit points before that it dies (a boss: the burst) */
	Doom,
	Count
};

/** mistward_castle (docs/improvements2.txt): a weapon flourish a boss gives (the Stylized Slashes pack's effects): it goes on
 *  any weapon her hero can put one on, comes off again and goes on another */
USTRUCT(BlueprintType)
struct FRDSlashDef
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Tier = 1;
	/** the swing's effect and the hit's (NS_Slash_<x>, NS_SlashImpact_<x>) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> Fx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> ImpactFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FxScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ImpactFxScale = 1.f;
	/** its bonus damage on every hit, its damage type's name (the table's), what it does */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Bonus = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Type;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) ERDSlashEffect Effect = ERDSlashEffect::Burn;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Amount = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Seconds = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Radius = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Count = 0;
	/** the table's line (the inventory shows it) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Text;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FLinearColor Color = FLinearColor(1.f, 0.5f, 0.2f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Icon = NAME_None;
	/** the list of 2026-11-11: its Fx is a trail on her weapon (the Weapon Slash pack's static-mesh versions): attached to the
	 *  weapon in her hand for the swing (on a bolt, to the bolt), not set before her at the hit */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bTrail = false;
};

/** random_dungeonmagic_level5: the spell table's types; a hero learns the types her card lists (FRDHeroDef::Learns) */
UENUM(BlueprintType)
enum class ERDSpellType : uint8
{
	Offense, Protection, Curse, Summon
};
/** a spell type's name as the messages and the inventory write it ("offense", "protection", "curse", "summoning") */
inline const TCHAR* RDSpellTypeName(ERDSpellType T)
{
	switch (T) { case ERDSpellType::Offense: return TEXT("offense"); case ERDSpellType::Protection: return TEXT("protection"); case ERDSpellType::Curse: return TEXT("curse"); default: return TEXT("summoning"); }
}

/** random_dungeonmagic_level5: what a spell does when it is released (each is played by URDCombatComponent::ReleaseSpell) */
UENUM(BlueprintType)
enum class ERDSpellKind : uint8
{
	/** a bolt after the monster she faces: Damage, Splash (cm; a fireball's whole Damage within it), Pierce (on through
	 *  monsters), Slow (a share of their speed for Duration), Burn (Amount of Damage again over Duration, a share Drain
	 *  back to her), Count jumps to the next monster within Radius (chain lightning) */
	Bolt,
	/** an arc in front of her (Reach, Radius the arc in degrees): Damage and a push of Amount cm */
	Lash,
	/** a shield on her that takes the next Count blows whole (or Amount of her hit points, when Amount > 0) for Duration */
	Ward,
	/** her armour's share of a blow up by Amount for Duration */
	Skin,
	/** her poison, weakness and slowness end; none takes hold for Duration */
	Dispel,
	/** a channel for Duration: Damage a second to the monster she faces, Amount of it back to her as hit points */
	Drain,
	/** an area round the target (Radius) for Duration: Damage a second, Slow on the monsters in it */
	Cloud,
	/** monsters lose her for Duration (and do not see her); Amount of their blows miss her; it ends when she attacks */
	Veil,
	/** an area round the target (Radius): monsters take Amount more and deal Amount less for Duration */
	Curse,
	/** up to Count corpses within Reach rise as her allies for Duration */
	Raise,
	/** a zone at her feet (Radius) for Duration: blows on her inside it take Amount less */
	Rune,
	/** she spends Amount of her hit points: a ring of Damage round her (Radius) */
	Nova,
	/** for Duration blows on her are turned back on the attacker (Amount of them; she takes the rest) */
	Mirror,
	/** at once on the monster she faces: Damage */
	Rend,
	/** corpses within Reach of the target (Count at most) burst: Damage within Radius of each */
	Corpse,
	/** a column at the target: Damage within Radius at once, then burning ground (Damage a second) for Duration */
	Pillar,
	/** a rift at the target for Duration: monsters within Radius are pulled toward it, Damage a second */
	Rift,
	/** once within Duration, a blow that would kill her leaves her at Amount of her hit points instead */
	Pact,
	/** a champion fights for her until it falls (one at a time; casting again heals it) */
	Knight,
	/** Count strikes over Duration within Radius of the target, Damage within Splash of each */
	Meteors,
	/** a zone at her feet (Radius) for Duration: no blow hurts her (or her allies) inside it */
	Sanctum,
	/** every monster she can see within Reach: Damage */
	Apocalypse,
	/** mistward_castle (docs/improvements3.txt, the Summoner): one monster of SummonKind comes to her side in front of her, as
	 *  strong as a monster of its own tier, until it falls; she leads Count of them at most (a cast past that is refused) */
	Summon
};

/** random_dungeonmagic_level5: one entry of the spell table (SourceArt/random_dungeon_magic5/spells.json, pipeline/unreal/858).
 *  A tome found in a container teaches it to a hero whose card learns its type; it then joins her weapons as a spell
 *  (FRDWeaponDef::SpellIndex) cast with her own cast clips. */
USTRUCT(BlueprintType)
struct FRDSpellDef
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Number = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) ERDSpellType Type = ERDSpellType::Offense;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) ERDSpellKind Kind = ERDSpellKind::Bolt;
	/** the table's line (the inventory shows it) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Effect;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Mana = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Cooldown = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Duration = 0.f;
	/** the table's drop chance (a share: the 30 add up to 1): how likely a tome is this spell among those of its tier */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DropChance = 0.f;
	/** the tier of rooms whose tomes may teach it (by its mana) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Tier = 1;
	/** (the rebalance to tier 25) its tome's place, one spell to each of the dungeons' tiers in the chain's order: 1-5 Mistward
	 *  Castle's, 6-10 Vel Morrath's ... 26-30 Heaven's (0: no place; then a tome picks by Tier and DropChance as before) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Slot = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Damage = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Reach = 1400.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Radius = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Splash = 170.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Amount = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Count = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Slow = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Burn = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Drain = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bPierce = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BoltSpeed = 1700.f;
	/** effects (MagicProjectilesVol4 / 5, ToonExplosionVol1 / ToonExplosionsVol2, StylizedShieldsVol1): on her hand while
	 *  she casts, on the bolt, where it strikes (or where the spell lands), over its area while it lasts (fired again every
	 *  AreaEvery seconds when it plays once), on her while it lasts (a shield) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> CastFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> BoltFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> ImpactFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> AreaFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> ShieldFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CastFxScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BoltFxScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ImpactFxScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AreaFxScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ShieldFxScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AreaEvery = 0.f;
	/** the projectile packs' colours (User.Color01..03), set when bUseColors */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bUseColors = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FLinearColor> Colors;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FLinearColor LightColor = FLinearColor(1.f, 0.45f, 0.12f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float LightIntensity = 0.f;
	/** its sounds: "Player.Charge.<SoundKey>", "Player.Cast.<SoundKey>", "Player.Hit.<SoundKey>" */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName SoundKey = TEXT("Fire");
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Icon = NAME_None;
	/** a Summon spell: the monster kind that comes (the generator's Monsters by name) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName SummonKind = NAME_None;
	/** the list of 2026-11-20 (item 18): the kinds she may choose among (SummonKind one of them; 934 summons: four more of its tier's
	 *  table, on this map); empty: SummonKind alone */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> SummonKinds;
	/** the list of 2026-11-11: a curse of the Warlock's (Kind Curse); the heroes alone who learn it (empty: every hero whose card
	 *  learns its type); its element (fire, frost, shock, shadow or none: Elemental Ruin's) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) ERDCurseEffect CurseEffect = ERDCurseEffect::None;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> OnlyHeroes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Element = NAME_None;
	/** the list of 2026-12-17, PR 14 (979 types): what its hurt deals (None: a spell that hurts nothing, a protection or a summoning) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) ERDDamageType DamageType = ERDDamageType::None;
	/** the list of 2026-12-31, PR 6 (989 spells): the share more it deals for every further foe it reaches, up to eight (0: none) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Group35 = 0.f;
	/** with it: half of a piercing or a single spell's blow to those within so many cm of the first it strikes (0: none); more leaps of a chain */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Near35 = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Leaps35 = 0;
};

/** the list of 2026-11-11: a spell's own cast clip on a hero (Starfall, Singularity, Soul Rend): the clip, its release (s), its end */
USTRUCT(BlueprintType)
struct FRDSpellClip
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> Clip = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Hit = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float End = 0.f;
};

/** mistward_castle (docs/improvements3.txt): a monster family's part, harvested from the dead of these tiers (the family is
 *  the monster's SoundSet: Troll, Mutant, Daemon, Horned, Dog, Spider) */
USTRUCT(BlueprintType)
struct FRDHarvestPart
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Family;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Part;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<int32> Tiers;
};

/** random_dungeonmagic_level5: the rings' kinds */
UENUM(BlueprintType)
enum class ERDRingKind : uint8
{
	/** her mana: Amount more of it (spellcasters) */
	Magic,
	/** her hit points: Amount more of them */
	Health,
	/** her ranged weapons' damage: Amount more */
	Dexterity,
	/** the list of 2026-11-22's caves: monsters within Amount metres as dim pings on her maps */
	Echo,
	/** more from a cave's vein or growth: Amount more of it */
	Lucky,
	/** a charm (the charm slot): its good and cost are the generator's Charms16 */
	Charm
};

/** random_dungeonmagic_level5: what an anvil breaks a found weapon of these types into (each part Count a tier of the
 *  weapon: the lowest tier its item is found in) */
USTRUCT(BlueprintType)
struct FRDBreakdown
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> Types;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> Gives;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<int32> PerTier;
};

/** random_dungeonmagic_level5: a found weapon as one hero wields it (her clips for its type, its mesh in her hand) */
USTRUCT(BlueprintType)
struct FRDWeaponFit
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Hero;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FRDWeaponDef Weapon;
};

/** random_dungeonmagic_level5: how far a section (a set of rooms) is from cleared. Its rooms (not the hallway junctions),
 *  its chests and trunks (container keys) and its monsters (by the order they were spawned in) are recorded when it is
 *  first generated; what she did there is kept when it is dropped and generated again. (SaveGame: a dungeon left for the town keeps
 *  each set's whole progress, FRDDungeonSave::Progress22, the list of 2026-12-03) */
USTRUCT(BlueprintType)
struct FRDSectionProgress
{
	GENERATED_BODY()
	UPROPERTY(SaveGame, BlueprintReadOnly) FIntPoint Coord = FIntPoint::ZeroValue;
	UPROPERTY(SaveGame, BlueprintReadOnly) int32 Tier = 1;
	UPROPERTY(SaveGame, BlueprintReadOnly) int32 Rooms = 0;
	UPROPERTY(SaveGame, BlueprintReadOnly) int32 RoomsExplored = 0;
	UPROPERTY(SaveGame, BlueprintReadOnly) TArray<int32> Chests;
	UPROPERTY(SaveGame, BlueprintReadOnly) int32 ChestsLooted = 0;
	UPROPERTY(SaveGame, BlueprintReadOnly) int32 Monsters = 0;
	UPROPERTY(SaveGame, BlueprintReadOnly) TArray<int32> Killed;
	UPROPERTY(SaveGame, BlueprintReadOnly) bool bCleared = false;
	/** where each one she killed lies (by spawn index): a section generated again lays its corpse there */
	UPROPERTY(SaveGame, BlueprintReadOnly) TMap<int32, FTransform> Corpses;
	/** corpses gone for good (burst, or risen and fallen again) */
	UPROPERTY(SaveGame, BlueprintReadOnly) TArray<int32> Consumed;
};

/** random_dungeonmagic_level4: a painted piece of the interface (SourceArt/random_dungeon_magic4/ui_art.json, made on an
 *  image server and cut out by pipeline/blender_numpy/rdm4_ui_*.py, imported by pipeline/unreal/830). Border: how much
 *  of each side (left, top, right, bottom; shares of the picture) is the frame when the piece is stretched to another
 *  shape: the corners keep their size and the edges stretch. Inner: the open inside of a hollow frame (left, top, right,
 *  bottom shares): a bar's fill is drawn there. */
USTRUCT(BlueprintType)
struct FRDUIArt
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UTexture2D> Texture = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector4 Border = FVector4(0.0, 0.0, 0.0, 0.0);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector4 Inner = FVector4(0.0, 0.0, 1.0, 1.0);
};

/** random_dungeonmagic_level4: a typeface of the painted interface's lettering (pipeline/blender_numpy/rdm4_fonts.py
 *  fetches it, pipeline/unreal/830 imports it). The HUDs keep it under a role: "title" (Cinzel), "text" (Alegreya),
 *  "label" (Alegreya SC). Size: against the engine's Roboto that the plain HUD draws with, so that the same scale gives
 *  letters as tall (Alegreya's are smaller at the same point size). Lift: how much higher it is drawn (shares of the
 *  engine font's em at that scale) so that its capitals start where Roboto's would: its line has more room above the
 *  capitals than Roboto's, and the HUD's layouts were made for Roboto (the line height reported is Roboto's too). */
USTRUCT(BlueprintType)
struct FRDUIFont
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<class UFontFace> Face = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Size = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Lift = 0.f;
};

/** random_dungeonmagic_level4: what a potion or a food does (random_dungeonmagic_level5: or a set of armour she wears) */
UENUM(BlueprintType)
enum class ERDItemKind : uint8
{
	Healing, Mana, Speed, Food, Armour, Weapon,
	/** random_dungeonmagic_level5: a crafting material (an anvil makes repair items from them) */
	Component,
	/** random_dungeonmagic_level5: mends Amount of an armour set's or a found weapon's full durability (up to full) */
	Repair,
	/** random_dungeonmagic_level5: a ring (RingKind: Amount more mana, hit points or ranged damage while she wears it; one
	 *  of each kind at a time) */
	Ring,
	/** random_dungeonmagic_level5: a tome that teaches its Spell to a hero who learns spells of its type */
	Tome,
	/** mistward_castle: a shield carried in the left hand (WeaponFits: its mesh on her left arm, OffHand fields); Amount
	 *  the share of a blow it takes, Slower the share of her speed, Durability the hurt it can take before it breaks */
	Shield,
	/** mistward_castle: a torch carried in the left hand (WeaponFits: its mesh in her hand); it lights her way */
	Torch,
	/** mistward_castle: a teleport ring (TeleportTier): used, it takes her to the first tier's teleporter, whose pad takes
	 *  her back to the teleporter of that tier */
	Teleport,
	/** mistward_castle (docs/improvements2.txt): a slash (the generator's Slashes by the item's name): used, she chooses the
	 *  weapon it goes on */
	Slash,
	/** mistward_castle (docs/improvements2.txt): a vault's key: F at the vault's door with it opens the vault (used up) */
	Key,
	/** mistward_castle (docs/improvements3.txt): a scroll of its Spell: read, the spell is cast once at no mana (sharing the
	 *  spell's cooldown) and the scroll is used up; only a hero whose card reads scrolls of the spell's type (ScrollTypes) */
	Scroll,
	/** the list of 2026-11-08b's sixth phase: an Angel Token: used, she chooses one of her hero's secondary abilities to raise a
	 *  rank (the generator's Secondaries) */
	Token,
	/** the list of 2026-11-10: the revealing light (the ankh), carried in the left hand as the torch: it lights her way and, within
	 *  its Amount of metres, outlines traps, shows stealthed monsters and marks hidden caches */
	Light,
	/** the list of 2026-11-16's sixth phase: a recipe found: read from the inventory, it teaches how to make its Teaches (kept for
	 *  the game in URDGameInstance::KnownRecipes) and is used up */
	Recipe,
	/** the list of 2026-11-20's seventeenth phase: a buff's kind among her effects only (a warm meal's: the cold builds up more slowly;
	 *  a cool drink's: the heat does), never an item's own kind */
	Warmth UMETA(Hidden),
	Cooling UMETA(Hidden),
	/** the list of 2026-11-22's caves (phase 10): buffs' kinds among her effects only: darksight (a dim light of Amount metres on her,
	 *  no torch needed), poison guarded (a poison's blows Amount less), lamp oil (the torch and ankh burn 1 + Amount times as long) */
	Darksight UMETA(Hidden),
	PoisonGuard UMETA(Hidden),
	LampOil UMETA(Hidden),
	/** the list of 2026-12-17, PR 22: a resistance potion on her (its terms in its item's name: RDList29s.cpp) */
	Resist29 UMETA(Hidden),
	/** the list of 2026-12-17, PR 24 (RDList29u.cpp): a book ("<kind>#<seed>"): read from the inventory, it names a component or an
	 *  essence and a place in the wilds, marked on her map (kept, not used up) */
	Book,
	/** the list of 2026-12-24, PRs 12 and 13 (RDList31e.cpp): buffs' kinds among her effects only: the breath draught (her breath under
	 *  water 1 + Amount times as long), the fog-cough's tonic (no fog-cough takes hold while it lasts) */
	Breath31 UMETA(Hidden),
	Lungs31 UMETA(Hidden),
	/** the list of 2026-12-31, PRs 2 and 3: the Rogue's own: a vial that coats the weapon in her hand (RDList35a.cpp), a trap laid before
	 *  her feet (RDList35b.cpp) */
	Poison35,
	Trap35
};

/** the list of 2026-11-08b's eighth phase (913): the ridable horse: its meshes (her bay, the stable's grey), its clips (made in
 *  farm_animals.py: Idle, Walk, Run a gallop), the speeds its soles keep in the walk and the gallop (the clips play at her speed
 *  over them), the speed from which it gallops, its saddle bone (the rider's root), what it costs (x the tier's price), how much
 *  faster she goes on it */
USTRUCT(BlueprintType)
struct FRDHorseDef
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<USkeletalMesh> Mesh;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<USkeletalMesh> MeshB;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> Idle;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> Walk;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> Run;
	/** the list of 2026-11-12 ("horses when either walking or galloping move in an unnatural manner"): a canter between the walk
	 *  and the gallop, each gait made for the speeds it is ridden at (farm_animals.py's real_gait) and played from its own speed up */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> Canter;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float WalkClipSpeed = 87.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CanterClipSpeed = 650.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RunClipSpeed = 260.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CanterFrom = 400.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float GallopFrom = 420.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName SaddleBone = TEXT("saddle");
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Price = 60.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SpeedMul = 5.5f;          // (the list of 2026-11-10: at least five times her own; 2.2 until then)
	/** her root this far over the saddle bone (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RiderLift = 0.f;
	/** the list of 2026-11-16 (item 6): the saddle's seat from its bone, along the horse toward its head and up (cm; the bone stands
	 *  on the cantle: blender_numpy/horse_seat.py measures the seat on the model), and where the reins are held (her hands' grip,
	 *  ReinApart between them) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SeatAhead = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SeatUp = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ReinAhead = 25.f;          // (her hands' hold from her pelvis: ahead, up, apart)
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ReinUp = 25.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ReinApart = 22.f;
	/** the bit (the reins' other end) from the horse's head bone, along the horse and up (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BitAhead = 30.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BitUp = -15.f;

	// ---- the user's of 2026-11-18 ("there is a new ultimate horse kit downloaded in the fab cache. use those resources to improve the
	// horse movement and riding mechanics"; the user's choices: the pack's horse with its own clips, momentum and gaits, mounting and
	// getting down, a jump and a rear, the hooves' sound and dust, swimming, and a natural gallop of about 12 m/s): the Ultimate Horse
	// Pack's realistic horse (RDHorse15.cpp, 933). bPack on: everything below is used, the Tripo fields above are not
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bPack = false;
	/** its saddle, a second mesh posed by the horse's; the mesh's own +Y is its front: turned MeshYaw under the actor */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<USkeletalMesh> SaddleMesh;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MeshYaw = -90.f;
	/** the coat's and the mane's material slots, and the bay's and the grey's materials on them */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 CoatSlot = 2;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 HairSlot = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UMaterialInterface> CoatA;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UMaterialInterface> CoatB;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UMaterialInterface> HairA;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UMaterialInterface> HairB;
	/** its clips besides Idle / Walk / Run (the gallop): backing, the sudden stop's pose, the jump's three, the rear, the swim's two,
	 *  the four hit reactions (front, back, left, right), the idles it shifts through standing */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> Back;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> Stop;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> JumpStart;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> JumpLoop;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> JumpLand;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> Rear;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> SwimIdle;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> Swim;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<TObjectPtr<UAnimSequenceBase>> Hits;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<TObjectPtr<UAnimSequenceBase>> Idles;
	/** the ground speed of each clip at rate 1 (cm/s: a planted hoof's speed back along the horse, 933 measures it on the clip) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BackClipSpeed = 145.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SwimClipSpeed = 300.f;
	/** where each hoof lands in the walk and the gallop (shares of the loop) and its bone (front left, front right, hind left, hind
	 *  right): the hooves' sounds and dust */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<float> WalkFalls;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<float> RunFalls;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<float> BackFalls;          // (the backing clip's own landings, by phase)
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> HoofBones;
	/** the ride: top speeds (walk mode, run mode, backing, swimming: cm/s), speeding up and slowing (cm/s/s; HardStop when let go at
	 *  a gallop), the turn (deg/s standing and at the top speed), the walk / gallop edge, the jump's lift */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TopWalk = 200.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TopRun = 1200.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TopBack = 140.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TopSwim = 300.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Accel = 320.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Decel = 500.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HardStop = 1100.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TurnSlow = 150.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TurnFast = 65.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float GallopEdge = 420.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float JumpZ = 560.f;
	/** the rider's frame: the horse's socket she is carried by (its place in the reference pose, the horse's component space) and
	 *  how far over the horse's origin her mesh's origin sits there (the pack's rider: 20 cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName RiderSocket = TEXT("RiderSocket");
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FTransform RiderSocketRef;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RiderFrameUp = 20.f;
	/** how much of the socket's turn from its rest the rider takes (0: none, her frame stays the horse's; the pack's rear clip leans
	 *  her itself) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RiderTurnShare = 0.f;
	/** the pack's rider's pelvis seated (its mount idle's, in the rider's frame): where each hero's is brought (tests) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector SeatPelvis = FVector(-0.7f, -13.f, 140.1f);
	/** swimming: the water at least this deep under the face where she stands (cm), and the horse's origin this far over the face */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SwimDepth = 110.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SwimLift = 25.f;
	/** the dust at a hoof on dirt, a stride's at the gallop, the sudden stop's; and the wind at the top speed */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<class UNiagaraSystem> DustStep;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<class UNiagaraSystem> DustGallop;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<class UNiagaraSystem> DustStop;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DustScale = 1.f;
	/** the pack's mesh holds its own reins: none drawn (the list of 2026-11-16's cords) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bModelReins = false;
};

/** the list of 2026-11-12's third phase ("have at least 20 kinds of ruins", "add these ruin types in the wilderness: temple ruins,
 *  castle and fortress ruins, ..."): a kind of ruin a wild place of kind "ruins" is laid as (RDWildRuin12.cpp; 924 writes the table
 *  from SourceArt/wilderness/ruins12.json). Its parts are lines of key=value pairs (a layout, a piece's prefix, a count, sizes),
 *  laid from the place's own random stream */
USTRUCT(BlueprintType)
struct FRDWildRuinKind
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Name;
	/** what she is told as she comes to it ("Temple ruins"), and a line of what it is */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Title;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Text;
	/** the biomes it is found in ("*": any) and how often against the other kinds there */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> Biomes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Weight = 1.f;
	/** only where water lies within 30 m (its parts laid into it: the submerged ruins) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bWater = false;
	/** "L=<at|ring|line|rect|scatter|grid|tiers>;p=<piece prefix>;n=<count>;r=..;h=<metres>;..." (RDWildRuin12.cpp) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> Parts;
	/** its containers' things ("Item|min|max|chance;..."), and how many of the place's monsters guard it */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Loot;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Guards = 0;
	/** the list of 2026-11-12's fourth phase, a lair's cover (WildLairCovers): the circle its monsters keep to (metres; they stand
	 *  and wander in its inner 0.6), and the way its opening faces in the place's frame (degrees), the way out they take after her */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HideR = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float GapYaw = 0.f;
};

/** the list of 2026-11-27's seventh phase ("there are occasionally giant beasts that roam the wilderness"): a giant, one of the monsters'
 *  own kinds by name laid bigger (RDList18f.cpp; 951 giants from SourceArt/wilderness/giants18.json) */
USTRUCT(BlueprintType)
struct FRDGiantKind18
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Name;
	/** its monster kind (a Monsters def's name) and what she is told it is */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Def;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Title;
	/** its kind's standing height and the height it is scaled to (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SourceCm = 200.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TargetCm = 600.f;
	/** peaceful until struck (the seventh phase's second part) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bPassive = false;
};

/** the list of 2026-12-25, PR 12 (RDList32d.cpp; 985 junkcars): one who may sit in a junk vehicle's seat: the body, its seated clip, where it is on the seat's bone */
USTRUCT(BlueprintType)
struct FRDCarMan32
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<USkeletalMesh> Mesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> Clip = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FTransform Seat;
};

USTRUCT(BlueprintType)
struct FRDCarSeat32
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Bone;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FRDCarMan32> Bodies;
};

/** a kind of junk vehicle, by its Monsters def (cm, seconds, degrees; its front +X, its origin on the ground), as junkcars32.py measured it */
USTRUCT(BlueprintType)
struct FRDCarKind32
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Def;
	/** its driving clip (its wheels' whole turns) and the ground that clip covers in a second */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> Drive = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DriveCms = 1300.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TurnRadius = 600.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SteerDeg = 26.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TopSpeed = 1500.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CruiseSpeed = 800.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Accel = 500.f;
	/** its axles ahead of its origin, half its track, half its length and width */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AxleF = 115.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AxleR = -115.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HalfTrack = 75.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HalfLength = 200.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HalfWidth = 100.f;
	/** its solid boxes in its own frame */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FBox> Boxes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FRDCarSeat32> Seats;
	/** how far it sees her; over 0: it circles her at this distance rather than ram her; a ram's hurt at its top speed against its blow */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SightCm = 6000.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float KeepOff = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RamShare = 1.5f;
	/** its gun: its pivot on the body bone, its muzzle on the gun_pitch bone, its arc (bGunRound: all round), its shots a burst */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bGun = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bGunRound = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector GunAt = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector Muzzle = FVector(100, 0, 0);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float GunYawMin = -50.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float GunYawMax = 50.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float GunPitchMin = -12.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float GunPitchMax = 35.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Burst = 4;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BurstGap = 0.14f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Spread = 0.02f;
	/** its effects: exhausts and engine in its own frame */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FVector> Exhausts;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FRotator ExhaustTurn = FRotator(0, 180, 0);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector EngineAt = FVector(100, 0, 100);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> ExhaustFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ExhaustScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> DustFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DustScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> SmokeFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SmokeScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> SparkFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SparkScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> FireFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FireScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> BoomFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BoomScale = 1.f;
	/** destroyed: it blows up this long after, hurting within BoomCm by BoomShare of its blow, and burns on; its wreck, the pieces round it */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BoomAfter = 2.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BoomCm = 550.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BoomShare = 2.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BurnSeconds = 60.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UStaticMesh> Wreck = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<TObjectPtr<UStaticMesh>> Debris;
	/** the kinds that climb out of it, a seat's chance */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> CrewDefs;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CrewShare = 0.5f;
};

/** the list of 2026-12-28, PR 14 (RDBunkerCar34.cpp; 988 vehicles): a pack's vehicle is laid of its parts over a hidden rig of list 32's: one static part, where it
 *  is in the vehicle's own frame (front +X, the ground at 0), and what moves it: Body (nothing), Wheel (rolls about its middle), Steer (rolls, and turns with
 *  the steering), Yaw (turns with the gun about GunAt), Pitch (and rises with it) */
USTRUCT(BlueprintType)
struct FRDCarPart34
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UStaticMesh> Mesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FTransform At;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Role = TEXT("Body");
	/** a wheel's middle and radius */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector Pivot = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Radius = 50.f;
};

/** a bone of the vehicle's own skeletal model that the game turns: the same roles */
USTRUCT(BlueprintType)
struct FRDCarBone34
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Bone;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Role;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Radius = 50.f;
};

/** a weak place: Kind Wheel, Engine or Driver; At in the vehicle's frame; a hit nearer to it than Radius (and than to any other) is a hit on it, worth Mul. A wheel
 *  names what goes with it: a part, a bone of the model or of the rig */
USTRUCT(BlueprintType)
struct FRDCarWeak34
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Kind;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector At = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Radius = 80.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Mul = 1.5f;
};

/** a vehicle of the bunkers' halls: list 32's kind with the hall's own speeds, turns and distances (Car), and what the hall asks besides (cm, seconds, degrees) */
USTRUCT(BlueprintType)
struct FRDBunkerCarDef34
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FRDCarKind32 Car;
	/** the tiers of the game it is met at, how often against the others of the tier */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 TierMin = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 TierMax = 30;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Weight = 1.f;
	/** its middle ahead of its origin (its footprint is Car.HalfLength by Car.HalfWidth round it) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MidX = 0.f;
	/** it turns on the spot at PivotRate degrees a second (tracks, a hover skirt) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bPivot = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PivotRate = 50.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ReverseSpeed = 260.f;
	/** a charge: from how near to how far; it stands and revs so long first (her warning); a charge that ends in a wall or a pillar leaves it standing so long */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ChargeMin = 650.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ChargeMax = 1700.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RevSeconds = 0.9f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ChargeWait = 2.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CrashStun = 1.6f;
	/** its gun holds on her so long before it fires (her warning) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AimHold = 0.8f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float GunTurn = 80.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName GunSound = TEXT("Car.Gun");
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FRDCarWeak34> Weak;
	/** a wheel goes once it has taken this share of the vehicle's hit points */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float WheelShare = 0.12f;
	/** its own look over a rig that is not drawn: parts, or a skeletal model (its place in the vehicle's frame), or both; none: the rig itself is what is seen */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FRDCarPart34> Parts;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<USkeletalMesh> Model = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FTransform ModelAt;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FRDCarBone34> Bones;
	/** what its own look is painted with once it has burnt */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UMaterialInterface> Burnt = nullptr;
	bool OwnLook() const { return Model != nullptr || Parts.Num() > 0; }
};

/** the list of 2026-12-25, PR 7 (RDList32c.cpp; 985 dinofoes, wastefoes, survivors): a kind of group in the wilds: a herd, a pack, a horde, a band */
USTRUCT(BlueprintType)
struct FRDHerdKind32
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Id;
	/** its monsters' kinds (Monsters defs' names) and how many of each against the others; its first is always of the first */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> Defs;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<float> Shares;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> Biomes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 MinN = 3;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 MaxN = 6;
	/** how often against the others of its biomes, by night (-1: the same) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Weight = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float NightWeight = -1.f;
	/** peaceful until struck; hunts the peaceful ones; its steps shake her view */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bPassive = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bHunter = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bShakes = false;
	/** the share of its groups with water within 150 m of their round that go down to it to drink, three minutes in eight (PR 8) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DrinkShare = 0.f;
	/** the share of its members that are young, and their size */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Young = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float YoungScale = 0.45f;
	/** metres between its members, its round's radius (0: it stays where it is) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SpreadM = 6.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RoundM = 90.f;
	/** a giant's strength: how far between its tier's strongest and the next tier's weakest (GiantStrength18; -1: its kind's own) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Strength = -1.f;
	/** what she takes from one she killed, "item|chance" */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> Loot;
	/** PR 12: over 0 it drives (cm/s) a long loop, two straights RoundM each way of its middle and a turn TurnM wide at each end, one behind another */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DriveCms = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TurnM = 18.f;
};

/** the list of 2026-12-17, PR 21a (RDList29r.cpp; 980 monsters from SourceArt/list29/wildfoes29.json): one of the wilds' own kinds, a
 *  Monsters def (Tier 0, Weight 0, band 99) drawn by where and when the wilds lay a monster */
USTRUCT(BlueprintType)
struct FRDWildFoe29
{
	GENERATED_BODY()
	/** its monster kind (a Monsters def's name) and what she is told it is */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Def;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Title;
	/** the biomes it is drawn in ("*": any) and the draws it takes (empty: any; "ruin", "ruin:<kind>", "site", "site:<kind>", "lair",
	 *  "spawn", "roam", "ambush", "scenery") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> Biomes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> Places;
	/** the area's tiers it is drawn at, and how often against the others that fit */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 TierMin = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 TierMax = 30;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Weight = 1.f;
	/** only by night (the werewolf); a giant (in GiantKinds18: laid as list 18's giants, only in its biomes and band) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bNight = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bGiant = false;
};

/** the list of 2026-12-17, PR 21b (RDList29y.cpp; 980 behave from SourceArt/list29/behave29.json): a wild kind's behaviour */
USTRUCT(BlueprintType)
struct FRDWildBehave29
{
	GENERATED_BODY()
	/** its monster kind (a Monsters def's name) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Def;
	/** pack, rise, drop, caster, charge or swoop */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Kind;
	/** a drop's fall and a swoop's circle (cm over its feet; 0: 600 for a drop, 1200 for a swoop) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Height = 0.f;
	/** a swoop's clip while it is high (none: its walk) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> FlyClip = nullptr;
};

/** the list of 2026-11-27's sixth phase ("have at least 20 designs for these (tents, wrecked house, etc.)"): a design of the wilds' tent
 *  spots (RDList18e.cpp; 951 tents from SourceArt/wilderness/tents18.json): a ruin kind's parts, biomes and weight, the points of interest
 *  it lays for, where its pile lies in its frame and whether that point is under cover */
USTRUCT(BlueprintType)
struct FRDTentDesign18 : public FRDWildRuinKind
{
	GENERATED_BODY()
	/** the pile's point in the design's frame (metres; +X its front, the spot's yaw), Z metres over the game's own 40 cm */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector Pile = FVector(1.2, 0.0, 0.0);
	/** a trace up from the pile meets the design */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bCovered = false;
	/** the points of interest's kinds it lays for (abandoned_camp, bandit_cache; none: both) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> Pois;
};

/** the list of 2026-11-12's fifth phase ("add these quest types that can be found in the wilderness ... they should have some
 *  kind of physical structure that holds them ... those structures can have containers, traps, hold prisoners"): a structure of
 *  the wilds (a cave system, a ruined fortress, a titan's carcass ...): a ruin kind's fields (its parts laid by the ruins'
 *  layout language, its biomes, weight, loot, guards) and the water it needs ("sea", "lake", "river", "any": its middle on that
 *  water's shore within 150 m; "" none), its prisoners (in cages: F frees them), its traps (spikes underfoot) and the quests it
 *  can hold (SourceArt/wilderness/sites12.json; RD/RDWildSite12.cpp, RD/RDWildQuest12.cpp) */
USTRUCT(BlueprintType)
struct FRDWildSiteKind : public FRDWildRuinKind
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString NeedWater;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Prisoners = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Traps = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> Quests;
};

/** the list of 2026-11-14 (docs/improvements13.txt: "for these biomes ... these are a list of scenery that are in them"): a piece of
 *  a biome's scenery (a lone tree with a hanged man, a burrow town, a wagon wreck, a fairy ring ...): a structure's fields (its parts
 *  laid by the ruins' layout language, its biomes, weight, water, loot, guards) and where it stands (Place: "" open ground, "road"
 *  beside a road, "crossroads" where two roads meet, "rise" the highest ground near, "low" a hollow), what F does at it (Uses), what
 *  hurts there (Hazards), the herd that roams it and its ambush (SourceArt/wilderness/scenery13.json, 926; RD/RDWildScenery13.cpp) */
USTRUCT(BlueprintType)
struct FRDWildSceneryKind : public FRDWildSiteKind
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Place;
	/** "do=<loot|lore|heal|buff|honey|fish|forage|milestone|rumour|fairy>;x=..;y=..;r=..;things=Item|min|max|chance,...;text=..;
	 *  verb=..;what=..;night=1;reuse=<s>" (x, y in the place's frame, metres) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> Uses;
	/** "kind=<collapse|sting|lurker|...>;x=..;y=..;r=..;p=.." */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> Hazards;
	/** a herd that roams it: "<fauna>:<count>;migrate=1;stampede=1" */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Herd;
	/** its guards lie hidden until she comes within AmbushR metres, then hunt her (0: they keep watch as a ruin's) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AmbushR = 0.f;
	/** the list of 2026-12-25: its guards are of these kinds alone, each any of them: "<a monster's name begins>+..." (empty: the land's) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Keepers;
	/** its people (the second phase: nomads, survivors, herders): "<townsfolk def's name begins>|<title>|<line>/<line>/...|x|y" */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> Folk;
	/** the list of 2026-12-26 (986 places, SourceArt/list33/places33.json): its mark on the wilds' maps ("fort": wmap_fort); empty: on no map */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString MapMark33;
	/** how far its walls and pieces stand from its middle (m): she is put down outside it */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Reach33 = 0.f;
	/** the list of 2026-12-26, PR 6 (986 forts, RDList33e.cpp): a big place: the small row whose cells take it where they have room (Big33; it has no weight of its
	 *  own), the way from its middle to its gate (m), the most its ground may rise over it (m) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Big33;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BigR33 = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BigRise33 = 1.6f;
	/** its pieces (KitPieces33): "<piece>|x|y|yaw|z|far"; its guards' posts: "<kind>|x|y|z|yaw|hold|name|health"; its places of work: "<work>|x|y|yaw" (metres, degrees, its
	 *  frame); how many of its homes have a household */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> Kit33;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> Posts33;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> Spots33;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Homes33 = 0;
};

/** the list of 2026-11-14: something seen far off over a land (a storm cell over the plains, a grass fire's smoke over the savannah):
 *  its mesh laid Km off, drifting across her view for Seconds, now and then (Chance a half minute's look) while she is in one of
 *  its Biomes; one at a time */
USTRUCT(BlueprintType)
struct FRDWildFarSight
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> Biomes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<class UStaticMesh> Mesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Chance = 0.15f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector2D Km = FVector2D(5.f, 10.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Drift = 9.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Seconds = 360.f;
};

/** the list of 2026-11-12's fifth phase: a quest of the wilds, found at a structure (RD/RDWildQuest12.cpp; 924 quests from
 *  SourceArt/wilderness/quests12.json). Its stages are lines of key=value pairs ("do=kill;at=far;n=1;named=The Grey Widow;..."):
 *  do one of talk, choose, goto, kill, collect, escort, defend, capture, tame, deliver, rite, survive, strand, reward; at a point
 *  (site, near, far, trail, town, water, shelter, place:<kind>); "if=a" / "if=b" a branch of the choice; say what she is told
 *  as it begins, hint the tracker's line */
USTRUCT(BlueprintType)
struct FRDWildQuestDef
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Title;
	/** the giver (a townsfolk def's name begins with it) and what they are called; their offer */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Giver;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString GiverTitle;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Offer;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> Stages;
	/** its reward: gold (by the tier, as the wilds' gold) and things ("Item|n;...") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Gold = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Things;
};

/** a hero's rider clips (the Animals pack's camel rider's, retargeted to her by 913) */
USTRUCT(BlueprintType)
struct FRDRiderClips
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> Idle;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> Walk;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> Run;
	/** the user's of 2026-11-18 (the Ultimate Horse Pack's rider, retargeted to her by 933): up from the horse's left and right, down
	 *  to each side, the jump's three, the rear */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> MountL;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> MountR;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> DismountL;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> DismountR;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> JumpStart;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> JumpLoop;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> JumpLand;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> Rear;
	/** her mesh moved this far in the rider's frame (her mesh's own axes) so her pelvis sits where the pack's rider's does: her rig is
	 *  not the pack's (933 measures her seated pelvis against the pack's); and on the ground at the mount's start (her lowest foot
	 *  on the ground as she steps up) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector SeatOffset = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector GroundOffset = FVector::ZeroVector;
};

/** the user's of 2026-11-12 ("create swimming animations for all current playable classes"): a hero's two swimming clips, the
 *  "92 Animations For Warrior" pack's treading idle and swim loop retargeted onto her rig (921 clips) */
USTRUCT(BlueprintType)
struct FRDSwimClips
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> Idle;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> Swim;
};

/** the list of 2026-11-08b's seventh phase (SourceArt/wilderness/poi.json, 912): a kind of the wilderness's small points of interest
 *  ("the player should be able to interact or encounter something every 40 seconds when roaming the wilderness"): where it
 *  stands (its regions' biomes by name, "*" any; beside a road or off it; Layer 0 a small vignette, 1 mid-size, 2 a landmark
 *  (rarer, bigger)), what it is made of (Props: "prefix|count|ring radius m|scale|sink|collide" of the wilds' pieces), and what
 *  she does there (Use: loot, resource, guarded, nest, buff, heal, lore, milestone, none). bRoaming: the encounter director's
 *  (met on her way, not placed) */
USTRUCT(BlueprintType)
struct FRDWildPoiKind
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Title;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> Biomes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Weight = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Layer = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bRoad = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bRoaming = false;
	/** the list of 2026-11-10: an ambush: its monsters hunt her (a roaming one's at once; a placed one's once she is within 60 m) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bHunts = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> Props;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Use;
	/** what it holds: "Item|min|max|chance" */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> Things;
	/** what F says (lore, a blessing's name) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Text;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Monsters = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MonsterHealth = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BuffDamage = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BuffArmour = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BuffSeconds = 0.f;
	/** used again after a while (a wayshrine); else once a game */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bReusable = false;
	/** the list of 2026-11-11 ("there should be more different types of events that the player can encounter in the wilderness --
	 *  most of the types encountered are the satchels found and ambushers"): a roaming kind the director meets her with may be
	 *  one of the points of interest laid ahead of her (Place: their names, comma-separated, one of them of her region), a
	 *  herd of the wild animals (Animals: "Kind:count, ..."), or a person on the way (Folk: a townsfolk def's name) who talks
	 *  (Text) and gives (Gift: "Item|min|max|chance" entries joined by ";", and GiftGold) the first time she speaks to them */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Place;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Animals;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Folk;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Gift;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 GiftGold = 0;
	/** the list of 2026-11-20's fifteenth phase (RDList15n.cpp): a story the director plays out ("courier", "chased", "cart", "rival") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Story15;
};

/** the list of 2026-11-08b's sixth phase: how a secondary ability is used */
UENUM(BlueprintType)
enum class ERDSecondaryKind : uint8
{
	/** on the quick bar ("@<Name>"), made with its cooldown */
	Active,
	/** on the quick bar, on and off */
	Toggle,
	/** always on once learned */
	Passive
};

/** the list of 2026-11-08b's sixth phase (SourceArt/balance/secondary.json, 911): a hero's secondary ability, earned with Angel
 *  Tokens (a token a rank, six ranks; the first learns it). Its numbers by rank: Values and Values2 as its Text says ({v},
 *  {v2}), Seconds it lasts, Cooldowns; RDSecondary.cpp makes each by its Name */
USTRUCT(BlueprintType)
struct FRDSecondaryDef
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Hero;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Title;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Text;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) ERDSecondaryKind Kind = ERDSecondaryKind::Active;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<float> Values;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<float> Values2;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<float> Seconds;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<float> Cooldowns;
	/** how far it reaches (cm; 0: its own rule) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Reach = 0.f;
	/** a share of its own (a mana swarm's light: a share of her first spell's damage; the ablation's blow back; a parry's stagger) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Share = 0.f;
	/** a spell whose look it takes (the mana swarm's lights) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName LookSpell;
	/** it raises a spell she chooses at its first rank (the Mage's spell boosts) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bChoosesSpell = false;
	// ---- the list of 2026-11-12's seventh phase: the Rogue's arts (SourceArt/balance/rogue12.json, 925; RD/RDRogue12.cpp)
	/** an art: learned from its manual (an item of kind Tome whose Spell is this Name), found at its place among the dungeons'
	 *  tiers (the chain's index x 5 + the tier, as the tome spells' Slot), never raised by an Angel Token (0: a token's ability) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Slot = 0;
	/** what it costs of her dexterity energy */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Dex = 0.f;
	/** its look: the thing it throws or lays (caltrops, a vial, a coin, a knife, the net, the hook), its effects (the main one and a
	 *  second: a trail, a hit, a burst), a material of its own (the crosshair, the pool, the rope, her double), their tint and
	 *  scale; the clip of hers it plays ("dagger": her blade's first strike, "crossbow": her shot; none: no clip) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UStaticMesh> Mesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MeshScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UNiagaraSystem> Fx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UNiagaraSystem> Fx2 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FxScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UMaterialInterface> Material = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FLinearColor Tint = FLinearColor::White;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Clip;
	/** the list of 2026-12-17, PR 14 (979 types): what a Rogue art's hits deal (None: her blade's or bolt's, Pierce) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) ERDDamageType DamageType = ERDDamageType::None;
};

/** random_dungeonmagic_level5: how heavy a set of armour is; each hero wears only some weights (FRDHeroDef::Wears) */
UENUM(BlueprintType)
enum class ERDArmourWeight : uint8
{
	Light, Medium, Heavy
};

/** random_dungeonmagic_level5: a set of armour made to fit one hero: its meshes, on her skeleton, follow her pose */
USTRUCT(BlueprintType)
struct FRDArmourFit
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Hero;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<TObjectPtr<USkeletalMesh>> Meshes;
};

/** the list of 2026-12-31, PR 2: what one of the Rogue's poisons does to whom its coated weapon strikes. Now and Over are in seconds of her
 *  weapon's own damage (0.5: half a second's worth), so a poison grows with her weapons; the rest are shares and seconds. */
USTRUCT(BlueprintType)
struct FRDPoison35
{
	GENERATED_BODY()
	/** blows or bolts that land a coat lasts */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Hits = 8;
	/** damage at once; damage a second for Seconds, up to Stack times over */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Now = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Over = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Stack = 1;
	/** how long its working lasts: Over, Slow, Weaken, Expose */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Seconds = 6.f;
	/** slower of step and blow; its blows weaker; it takes more from everyone */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Slow = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Weaken = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Expose = 0.f;
	/** seconds it turns on its own; sleeps (until struck: that blow WakeMul times as hard); cannot move */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Confuse = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Sleep = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float WakeMul = 2.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Paralyse = 0.f;
};

/** the list of 2026-12-31, PR 3: one of the Rogue's traps, by what it does (several at once: the combined ones). Now, Burn and Wall are in
 *  seconds of her best weapon's damage, as it was when she laid it. */
USTRUCT(BlueprintType)
struct FRDTrap35
{
	GENERATED_BODY()
	/** how near a foe springs it; how far it reaches */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Step = 90.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Radius = 200.f;
	/** a blow on everyone within Radius, Delay seconds after it is sprung, and what stun it leaves */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Now = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) ERDDamageType Type = ERDDamageType::Pierce;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Delay = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Stun = 0.f;
	/** holds who stepped in it (or everyone within Radius) for so long */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Hold = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bHoldAll = false;
	/** the ground burns for Ground seconds: Burn a second to who stands in it, and 2 s after */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Burn = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Ground = 0.f;
	/** a mist for so long: her weapon's poison, else Own, a dose a second */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Mist = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FRDPoison35 Own;
	/** thrown so far (cm) the way she faced; a wall on the way: Wall's damage and WallStun seconds */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Push = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Wall = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float WallStun = 0.f;
	/** set down elsewhere, having lost her for Lost seconds */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bDisplace = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Lost = 0.f;
	/** how it looks and sounds */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UStaticMesh> Mesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FTransform MeshAt;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UStaticMesh> Drop = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FTransform DropAt;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> TriggerFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TriggerFxScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> HitFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HitFxScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> GroundFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float GroundFxScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> MistFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MistFxScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Sound = NAME_None;
};

/** random_dungeonmagic_level4: a potion or a food found in a container. Amount is a share: of her hit points at once
 *  (Healing), of her mana at once (Mana), of her speed for Seconds (Speed), of her hit points every second for Seconds
 *  (Food), of each blow she takes that it takes off while she wears it (Armour: worn, not used up; one set at a time).
 *  Weight: how likely a container holds it against the others (the item table's rarity; 0: only where it is put). */
USTRUCT(BlueprintType)
struct FRDItemDef
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) ERDItemKind Kind = ERDItemKind::Healing;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Amount = 0.1f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Seconds = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Weight = 1.f;
	/** its picture among the generator's UIArt (none: the HUD shows its name only) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Icon = NAME_None;
	/** armour: the heroes it fits (made for each: SourceArt/summoner3/armour.json, 849-851) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FRDArmourFit> Fits;
	/** armour: a line of what it is (the inventory shows it) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Looks;
	/** armour: light, medium or heavy (a hero wears only the weights her Wears lists) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) ERDArmourWeight ArmourWeight = ERDArmourWeight::Light;
	/** random_dungeonmagic_level5: the tiers of rooms whose containers may hold it (empty: every tier) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<int32> Tiers;
	/** a weapon (kind Weapon): how each hero who can wield it does (none for a hero: she carries it but cannot wield it).
	 *  Amount is its durability. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FRDWeaponFit> WeaponFits;
	/** armour: its full durability (each blow that reaches her takes 1 off; at 0 Amount counts half; 0: it never wears) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Durability = 0.f;
	/** armour: the share of her speed she loses while she wears it */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Slower = 0.f;
	/** armour: the table's ratings (1-10: damage reduction, the lowest to the best; speed, the most slowing to the least)
	 *  and its type (full plate, heavy, medium, light, partial, orc); the inventory shows them */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 DamageRating = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 SpeedRating = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString ArmourType;
	/** a container that holds it gives 1 to this many of it (components come in bundles) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 FoundMax = 1;
	/** a ring: its kind */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) ERDRingKind RingKind = ERDRingKind::Magic;
	/** a tome: the spell it teaches (the generator's Spells by name) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Spell = NAME_None;
	/** a weapon: its type in the weapons table (what an anvil breaks it into; mistward_castle: armour and shields too, by
	 *  the breakdown table's types) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString WeaponType;
	/** mistward_castle: a teleport ring's tier (2 to 5) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 TeleportTier = 0;
	/** the list of 2026-11-16's sixth phase: a recipe's item (ERDItemKind::Recipe): the item whose recipe it teaches */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Teaches = NAME_None;
	/** the sixth phase: a potion's or food's buff besides its own effect: "resist" (blows on her take BuffAmount less), "might" (her
	 *  blows BuffAmount more), "speed" (BuffAmount faster), "regen" (BuffAmount of her hit points a second), for BuffSeconds */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName BuffKind = NAME_None;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BuffAmount = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BuffSeconds = 0.f;
	/** the list of 2026-12-17, PR 17 (979 blunt): one of the blunt weapons the list added (and its quality bands' copies): with
	 *  rd.Blunt29 0 its weight is 0 in every draw (ARDDungeonGenerator::ApplyBlunt29) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bBlunt29 = false;
	/** the list of 2026-12-28, PR 13 (988 loot): found in a bunker alone (ARDDungeonGenerator::CaveItemAllowed16: in no other draw, store or
	 *  armory); its weight in a bunker's own draws (0: not in them; the wasteland's rusty weapons have one and are not bBunker34); a gun, its
	 *  shells or its blueprint (in no draw with rd.Guns34 0) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bBunker34 = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BunkerWeight34 = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bGun34 = false;
	/** the list of 2026-12-31: a poison's or a trap's family (its five grades are items of their own) and grade, and what it does */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Family35 = NAME_None;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Grade35 = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FRDPoison35 Poison35;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FRDTrap35 Trap35;
	/** PRs 4 and 5: "Forged" (the Warrior's works), "Wraps" (the Martial Artist's sets), "WrapMat" (what those are made of): in no draw or store of
	 *  the others' (RDList35c.cpp) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Make35 = NAME_None;
};

/** mistward_castle: the kinds of trap */
UENUM(BlueprintType)
enum class ERDTrapKind : uint8
{
	/** mechanical: the floor gives way (she falls in, hurt, held a moment) */
	Pit,
	/** mechanical: darts or arrows from the walls */
	Missiles,
	/** mechanical: stones fall from the ceiling */
	Deadfall,
	/** mechanical: a stone block slams down */
	Crusher,
	/** mechanical: a rope snare holds her */
	Snare,
	/** magical: a rune on the floor bursts */
	Glyph,
	/** magical: a barrier across the way burns and throws her back */
	Ward,
	/** magical: a cloud that hurts and slows her while she stays in it */
	Emanation,
	/** magical: a cursed object (a skull on a plinth): touched, it weakens her */
	Cursed,
	/** complex: a chain of traps one after the other (a snare, then the deadfall, then a glyph) */
	Chain,
	/** complex: the longer she stays the worse it gets (darts, then fire, then the ceiling) */
	Lingering,
	/** a teleport: she is carried off to a room with monsters, or a room of traps */
	Teleport,
	/** directional: a spring plate on a room's way hurls her along it to the room's far end, where monsters wait or a ring
	 *  of glyphs (the list's "directional ... traps", added 2026-10-27) */
	Push,
	/** the list of 2026-11-20 (item 12): a rune stone that looks as the cursed one does, and blesses her (a buff for a while) */
	Blessed
};

/** mistward_castle: one kind of trap (the generator's Traps; pipeline/unreal/86x). Damage is a share of her hit points. */
USTRUCT(BlueprintType)
struct FRDTrapDef
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) ERDTrapKind Kind = ERDTrapKind::Pit;
	/** what the HUD calls it ("pit trap", "glyph of fire") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Label;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bMagic = false;
	/** the share of her hit points a strike takes, the radius it is set off within (cm), how long it holds her, burns or
	 *  curses her (s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Damage = 0.15f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Radius = 110.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Seconds = 2.f;
	/** the first tier of rooms it is set in, and how likely it is against the others */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 MinTier = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Weight = 1.f;
	/** what is seen of it before it goes off (a pressure plate, a rune, a skull; none: nothing) and what it throws or drops
	 *  (a dart, a stone, the crusher's block) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UStaticMesh> Mesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FTransform MeshTransform;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UStaticMesh> Missile = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FTransform MissileTransform;
	/** effects: on it while it waits (a rune's glow), when it goes off, where it strikes */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> IdleFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> TriggerFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UFXSystemAsset> HitFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float IdleFxScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TriggerFxScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HitFxScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FLinearColor Color = FLinearColor(1.f, 0.4f, 0.1f);
	/** its sounds: "Trap.<SoundKey>.Trigger", "Trap.<SoundKey>.Hit" (none: the generator's Env sounds) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName SoundKey = NAME_None;
};

/** mistward_castle: someone locked in a prison cell (the NPC packs): a mesh and its clips (idle, walking out, thanks) */
USTRUCT(BlueprintType)
struct FRDPrisonerDef
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<USkeletalMesh> Mesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<TObjectPtr<USkeletalMesh>> Parts;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> Idle = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> Walk = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> Thanks = nullptr;
	/** mesh relative to its feet (z) and turned so that it faces +X (yaw) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MeshZ = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MeshYaw = -90.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float WalkSpeed = 120.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float WalkClipSpeed = 120.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Title;
};

/** random_dungeonmagic_level5: what a recipe takes of one kind: Count of any of AnyOf together ("wood (any)": hardwood,
 *  timber and wood logs) */
USTRUCT(BlueprintType)
struct FRDRecipePart
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Label;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> AnyOf;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Count = 1;
};

/** random_dungeonmagic_level5: an item an anvil makes, and what it takes */
USTRUCT(BlueprintType)
struct FRDRecipe
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Item;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FRDRecipePart> Parts;
	/** mistward_castle (docs/improvements3.txt, the generator's bRecipeTiers): the anvil offers it once this tier is open (0:
	 *  always) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Tier = 0;
	/** the list of 2026-11-04: where it is made: none an anvil, "Oven" a town kitchen's bread oven (the gardens' ingredients) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Station;
	/** the list of 2026-12-28, PR 13: how many one making gives (shells: a handful) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Makes34 = 1;
};

/** random_dungeonmagic_level4: one of the characters to choose from (the menu level's ARDHeroSelect shows them; the
 *  dungeon's generator puts the one chosen into its own fields when play begins: ARDDungeonGenerator::ApplyHero). */
USTRUCT(BlueprintType)
struct FRDHeroDef
{
	GENERATED_BODY()
	/** Warrior, Mage, Warlock, Rogue: the menu opens the dungeon with ?Hero=<Name> */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Name;
	/** over the status panel and on the menu */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Title;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TSubclassOf<APawn> PawnClass;
	/** her inventory's weapons (and spells): the first one is drawn when play begins */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FRDWeaponDef> Weapons;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MaxHealth = 100.f;
	/** mana (0: she has none) and how much comes back a second */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MaxMana = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ManaPerSecond = 0.f;
	/** a melee weapon's blows / a ranged weapon's bolts (a spell with a bolt mesh) do this share more */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MeleeBonus = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RangedBonus = 0.f;
	/** the Rogue's layout (the wheel or Y switch weapons, B dodges) and her roll; none for the others */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bRogueControls = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> RollClip = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> RollBackClip = nullptr;
	/** the HUD's controls panel ("key|what it does"), keyboard and mouse; gamepad */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> ControlsKeys;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> ControlsPad;
	/** the menu: a line each for her main abilities, what she can wear, the weapons she starts with, a colour of her own */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> Abilities;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Armour;
	/** the weights of armour she can wear (empty: none); a set of one of them is worn when a fit was made for her */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<ERDArmourWeight> Wears;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString StartsWith;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FLinearColor Accent = FLinearColor(1.f, 0.8f, 0.4f);
	/** random_dungeonmagic_level5: the types of spell she learns from tomes (empty: none) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<ERDSpellType> Learns;
	/** random_dungeonmagic_level5: the kinds of ring she can wear */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<ERDRingKind> RingKinds;
	/** random_dungeonmagic_level5 and mistward_castle (the user's of 2026-10-28): a spell that, once she knows it, makes her
	 *  mana pool at least this much (rings no longer add past it): the Mage's Null Sanctum 220 and Apocalypse 300, which cost
	 *  more than the best ring gives (871) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TMap<FName, float> TomeMana;
	/** the list of 2026-11-11: a spell's own cast clip on her (by the spell's name: Starfall, Singularity, Soul Rend); the others
	 *  are cast with her first spell's clips */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TMap<FName, FRDSpellClip> SpellClips;
	/** the Martial Artist (the user's of 2026-10-28, mistward_castle and martial_arts): the share more damage a weapon type
	 *  does in her hands (her knives and daggers: "short blades") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TMap<FString, float> TypeBonus;
	/** the weapon types a Dexterity ring adds to besides a ranged weapon's bolts (hers: her fists, "unarmed", and her knives;
	 *  never a spell: her chi attacks are spells) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> DexterityTypes;
	/** her dash forward (V / the gamepad's X): the clip (in place: the dash carries her); none: no dash */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimSequenceBase> DashClip = nullptr;
	/** weapons (her chi attacks) she gains UnlockPerBoss at a time, in their order, each time she slays a tier's boss */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FRDWeaponDef> LockedWeapons;
	/** (the rebalance to tier 25: "additional summoner, rogue, and martial artist abilities ... after the mistward castle dungeon is
	 *  defeated so that they can be earned in the other dungeons") one for each later dungeon of the chain in its order (Vel Morrath,
	 *  The War Engine, the Sewers, Kethrys Spire, Heaven), hers once that dungeon's last tier's boss has fallen (its counter
	 *  bossdone:5), kept by the game: ARDDungeonGenerator::StartWeaponsOf, GrantLaterWeapons */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FRDWeaponDef> LaterWeapons;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 UnlockPerBoss = 2;
	/** mistward_castle (docs/improvements3.txt): the types of spell whose scrolls she reads (empty: none) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<ERDSpellType> ScrollTypes;
	/** mistward_castle (docs/improvements6.txt, the generator's bStealth): her dexterity energy (0: none), back a second; a
	 *  stealth's cost and how long it lasts; the share more her first blow out of it does */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DexEnergy = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DexPerSecond = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float StealthCost = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float StealthSeconds = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float AmbushBonus = 0.f;
	/** mistward_castle (the generator's bTierGrowth): for each tier open past the first, the share more hit points, the share
	 *  more damage of her spells and chi attacks, of her own weapons (her hero's, not found ones: her fists, her crossbow); mana
	 *  back a second as a share of her pool (0: ManaPerSecond) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HealthPerTier = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SpellPowerPerTier = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float OwnWeaponPowerPerTier = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ManaRegenShare = 0.f;
	/** (the Summoner's balance of 2026-11-05, the generator's bTierGrowth): for each tier open past the first, the share more
	 *  mana; her summons grow with the tiers opened (the generator's SummonTierStrength) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float ManaPerTier = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bSummonsGrow = false;
};

UENUM(BlueprintType)
enum class ERDRoomKind : uint8
{
	Hall, Barracks, Prison, Torture, Storeroom, Armory, Kitchen, Library, Chapel, Crypt, Treasury, GuardRoom, Forge, Junction,
	/** mistward_castle (docs/improvements2.txt, the generator's bSpecialRooms): a statue's blessing; fountains that heal, give
	 *  speed, give mana; an arena of waves; a hall of traps with a chest at its end; a vault its key opens; a throne room and
	 *  its usurper */
	Shrine, HealFountain, SpeedFountain, ManaFountain, Arena, TrapGauntlet, Vault, ThroneRoom,
	/** the list of 2026-12-28, PR 14: the bunkers' vehicle hall (RDBunkerCar34.cpp) */
	VehicleHall
};

/** map data of one room or corridor (tile rectangle, global tile coords, max exclusive) */
USTRUCT(BlueprintType)
struct FRDMapRect
{
	GENERATED_BODY()
	UPROPERTY(BlueprintReadOnly) FIntPoint Min = FIntPoint::ZeroValue;
	UPROPERTY(BlueprintReadOnly) FIntPoint Max = FIntPoint::ZeroValue;
	UPROPERTY(BlueprintReadOnly) ERDRoomKind Kind = ERDRoomKind::Junction;
	/** room (false) or corridor (true) */
	UPROPERTY(BlueprintReadOnly) bool bCorridor = false;
	UPROPERTY(BlueprintReadOnly) bool bDiscovered = false;
	/** mistward_castle: a room of another shape than its rectangle: its tiles, row by row (Y, then X), 1 where it has floor
	 *  (empty: the whole rectangle); its shape's name */
	UPROPERTY(BlueprintReadOnly) TArray<uint8> Mask;
	UPROPERTY(BlueprintReadOnly) FString Shape;
	/** a tile of the rectangle (global) is the room's */
	bool HasTile(const FIntPoint& T) const
	{
		if (T.X < Min.X || T.Y < Min.Y || T.X >= Max.X || T.Y >= Max.Y) return false;
		if (Mask.Num() == 0) return true;
		const int32 W = Max.X - Min.X, I = (T.Y - Min.Y) * W + (T.X - Min.X);
		return Mask.IsValidIndex(I) && Mask[I] != 0;
	}
};

/** Brokenspire (docs/brokenspire.txt): who someone of the town is. The first three have functionality (quests, what is
 *  happening); the keepers stand at the buildings whose services she uses (the services are the buildings' own: the anvil,
 *  the counter, the altar); the rest live there. */
UENUM(BlueprintType)
enum class ERDTownRole : uint8
{
	Elder, Scholar, Captain,
	Smith, Trader, Healer, Priest, Keeper, Innkeeper,
	Drunk, Witch, Child, Refugee, Idiot, Preacher, Mourner, Guard, Militia, Soldier, Townsfolk,
	// (Vel Morrath's holy city, 2026-11-06: its monks and nuns, pilgrims, beggars at the cathedral's steps, templars)
	Monk, Pilgrim, Beggar, Templar,
	// (Ashenreach's forge city, 2026-11-07: the guild's workers at the open forges and in the workshops)
	Worker,
	// (Graymourne's port, 2026-11-07: sailors on the piers, dockhands on the quay and in the warehouses, fishers at the racks)
	Sailor, Dockhand, Fisher,
	// (the list of 2026-12-05, PR 9 (RDList24i.cpp): the squares' workers, every city; Heaven's sweeper, street cook and courier)
	Washerwoman, WaterCarrier, Butcher, Fishmonger, BakerBoy, Apprentice, Scribe, Sweeper, StreetCook, Courier
};

/** the list of 2026-12-01, PR 8: a material put on one slot of a townsperson's body (Part -1) or of one of its parts (its index in
 *  Parts): the sixty peasants' new colourways (953 peasants) */
USTRUCT(BlueprintType)
struct FRDMatSwap21
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Part = -1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Slot = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UMaterialInterface> Material = nullptr;
};

/** Brokenspire: a townsperson (the NPC packs: a whole-body mesh and its idle and in-place walk clips, as the prisoners) and
 *  what they say. pipeline/unreal/882 fills the town's from SourceArt/brokenspire/town.json. */
USTRUCT(BlueprintType)
struct FRDTownsfolkDef
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) ERDTownRole Role = ERDTownRole::Townsfolk;
	/** the town they live in (empty: Brokenspire, and the small towns' common folk); a town with people of its own for a role
	 *  (Vel Morrath, 2026-11-06) has those in that role, the shared ones in the others */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Town;
	/** their name and what they are ("Aldric Venn", "the elder of Brokenspire") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Title;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Calling;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<USkeletalMesh> Mesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<TObjectPtr<USkeletalMesh>> Parts;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> Idle = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> Walk = nullptr;
	/** mesh relative to its feet (z), turned so that it faces +X (yaw), its scale */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MeshZ = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MeshYaw = -90.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Scale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float WalkSpeed = 110.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float WalkClipSpeed = 150.f;
	/** how many of this one the town has (refugees, children, guards) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Count = 1;
	/** what F at them gets: one of these at random (their bark) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> Lines;
	/** what can be asked of them: "<question>|<answer>" (the scholar's what is happening, the elder's why he needs her) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> Topics;
	/** the town's work (the third list, 2026-11-02): a clip for each kind of work it does ("Stir", "Crank", "Tend",
	 *  "Scatter", "SitDrink", "SitTalk", "CarryWalk", "CarryIdle", "Talk", "Hammer", "Forge"); a kind it has no clip for it
	 *  does not take up. 886 fills them. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TMap<FName, TObjectPtr<UAnimationAsset>> WorkClips;
	/** the list of 2026-11-11: a guard's sword drawn when it fights (none: it strikes bare-handed) and where it is held on hand_r
	 *  (918 guards: its pack's own sword, the grip from the body's reference pose) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UStaticMesh> GuardWeapon = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FTransform GuardGrip;
	/** the list of 2026-12-01: materials on its body's and parts' slots (none: the meshes' own) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FRDMatSwap21> MaterialSwaps;
};

/** the list of 2026-12-05 (docs/improvements24.txt), PR 6: a look of the squares' crowd (963 squares24 crowd writes them): a body, its
 *  parts and dyes, its clips (walk, idle, talk), how it stands (as FRDTownsfolkDef), the cities it walks in by weight ("Brokenspire" is
 *  every medieval town without looks of its own), and its pre-posed static copies for the far band (0 idle, 1 mid-walk, 2 talk: the
 *  body and its parts merged, their slots in order body then parts; none: the far band keeps the skinned body, frozen) */
USTRUCT(BlueprintType)
struct FRDCrowdLook24
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TMap<FString, float> CityWeights;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<USkeletalMesh> Mesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<TObjectPtr<USkeletalMesh>> Parts;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FRDMatSwap21> Swaps;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> Idle = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> Walk = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> Talk = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MeshZ = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MeshYaw = -90.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Scale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float WalkClipSpeed = 150.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<TObjectPtr<UStaticMesh>> Poses;
	/** the list of 2026-12-05, PR 8 (963 clips24): onlookers clapping in a ring round a performer (none: they watch on their idle) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> Clap = nullptr;
	/** the list of 2026-12-05, PR 7 (963 clips_shop): a porter's walk with a sack on the shoulder, and a horse led by its rope (none: no
	 *  porter of this look; a leader walks on its plain walk) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> SackCarry = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> LeadWalk = nullptr;
};

/** Brokenspire: a thing a townsperson holds at work (the third list, 2026-11-02: a ladle, a tray, a mug, a bowl, a hammer):
 *  its mesh, the bone it goes on and where on it (the bone's frame) */
USTRUCT(BlueprintType)
struct FRDTownProp
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UStaticMesh> Mesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Bone = TEXT("hand_r");
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FTransform Grip;
};

/** Brokenspire: a farm animal for the pens (pipeline/blender_numpy/farm_animals.py makes them; 886 imports them): its
 *  mesh, its idle, grazing and in-place walk clips, the walk's ground speed and how many go in a pen */
USTRUCT(BlueprintType)
struct FRDTownAnimalDef
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<USkeletalMesh> Mesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> Idle = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> Graze = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> Walk = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float WalkSpeed = 40.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Scale = 1.f;
	/** the mesh turned so that it faces +X */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MeshYaw = 0.f;
	/** its body's half length and half width (the pen keeps it inside by them) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector2D HalfSize = FVector2D(50.f, 25.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 PenMin = 2;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 PenMax = 4;
	/** the list of 2026-11-16's seventh phase (929): out on the wilds' farmsteads, its hit points (0: it cannot be hurt) and what it
	 *  leaves when killed ("Item|min|max|chance;...") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Health = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Drops;
};

/** the wilderness's animals (the user's list of 2026-11-04: "more animals and insects that are appropriate for that biome.
 *  those animals should flee from the player if the player gets too close (1-3 meters)"): a kind's mesh and clips (Wildlands'
 *  deer, wolf and squirrel; the farm's rabbit), the biomes it lives in and how many a square kilometre, its speeds, and how
 *  near she comes before it runs (a distance of its own for each, between FleeMin and FleeMax). 890 fills them. */
USTRUCT(BlueprintType)
struct FRDWildFauna
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<USkeletalMesh> Mesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> Idle = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> Eat = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> Walk = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> Run = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Scale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MeshYaw = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MeshZ = 0.f;
	/** cm/s, and its clips' ground speed at Scale 1 (the clip plays at speed / clip speed) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float WalkSpeed = 90.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RunSpeed = 600.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float WalkClipSpeed = 90.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RunClipSpeed = 600.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FleeMin = 100.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FleeMax = 300.f;
	/** the biomes' names it lives in, and how many a km² there */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> Biomes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PerKm2 = 20.f;
	/** its body's half length (it keeps that far from what blocks it) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HalfLength = 60.f;
	/** the list of 2026-11-07: its hit points; its body's middle over its feet (cm) and its reach for blows and bolts (cm);
	 *  what it gives when killed, each "Item|min|max|chance" (an item of the generator's Items) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Health = 30.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BodyZ = 60.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float BodyRadius = 45.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> Drops;
	/** its cry when struck and when it dies (sound sets; none: silent) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName HurtSound;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName DeathSound;
};

/** the list of 2026-12-07, PR 5 (969 pigeons,dogs,cats; pipeline/blender_numpy/animals25.py; RDList25j.cpp): a square animal made in
 *  Blender in place of list 24's stand-ins (ARDSquareLife24: the tinted hen, the small wolf, the squirrel): one shape and coat. Its clips
 *  are in place (the square moves the component); the coats of one shape share its mesh and skeleton, each its own material. */
USTRUCT(BlueprintType)
struct FRDSquareAnimal25
{
	GENERATED_BODY()
	/** "<Shape>.<Coat>": Pigeon.Feral, Hound.Tricolour, Cat.Tabby... */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Name;
	/** ARDSquareLife24's kind it stands for: 1 a pigeon, 2 the dog, 4 a cat */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Kind = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<USkeletalMesh> Mesh = nullptr;
	/** its coat on every slot (none: the mesh's own) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UMaterialInterface> Material = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> Idle = nullptr;
	/** the pigeon's Peck, the dogs' Sniff (none: the cat) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> Eat = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> Walk = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> Run = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> Flee = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> Sit = nullptr;
	/** the pigeon's (played once, then Fly) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> TakeOff = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> Fly = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Scale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MeshYaw = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float MeshZ = 0.f;
	/** its strides' ground speeds at Scale 1 (cm/s; the clip plays at the speed it is moved / this) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float WalkClipSpeed = 30.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RunClipSpeed = 100.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FleeClipSpeed = 120.f;
	/** TakeOff's length (s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TakeOffSecs = 0.5f;
	/** its planted bones (feet, paws) and their heads' height over the ground at rest (cm at Scale 1): the test reads them */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> Feet;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FootZ = 0.f;
	/** its body's half length (cm at Scale 1) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HalfLength = 20.f;
};

/** the list of 2026-12-07 (docs/improvements25.txt), PR 6: the covered wagon made in Blender (pipeline/blender_numpy/wagon25.py; 969 wagon
 *  fills it from SourceArt/list25/wagon25.json and wagon25_horse.json), drawn by two of the pack's horses (brokenspire's HorseDef) and driven
 *  by a crowd look on the reins clips (town_work_clips.py's Reins, ReinsDrive). Every place is in the wagon's frame (UE cm: +X its front, +Y
 *  its right, the ground under its bed's middle at the origin) unless said */
USTRUCT(BlueprintType)
struct FRDWagon25
{
	GENERATED_BODY()
	/** the wagon (a poseable mesh: its wheels and front axle turned in code), the collar (a static mesh on each horse's neck bone) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<USkeletalMesh> Mesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UStaticMesh> Collar = nullptr;
	/** the driver's clips: seated holding the reins (standing), and driving (moving) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> DriverIdle = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UAnimationAsset> DriverDrive = nullptr;
	/** the reins' and traces' material (leather; none: the generator's ReinsMaterial) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UMaterialInterface> LineMaterial = nullptr;
	/** the crowd looks (CrowdLooks24 names) whose skeleton plays the driver's clips */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> DriverLooks;
	/** the front axle's bone and its king pin; the wheels' bones (front left, front right, rear left, rear right), their rim marks, radii */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName AxleBone = TEXT("axle_f");
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector AxlePivot = FVector(112.f, 0.f, 54.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> WheelBones;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> WheelMarks;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<float> WheelRadius;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RearAxleX = -118.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FrontAxleX = 112.f;
	/** the singletrees' ends at rest (left pair, then right pair: the traces' ends; they turn with the front axle) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FVector> Singletrees;
	/** where the driver's buttocks rest, the footboard's top */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector SeatPoint = FVector(164.f, 0.f, 157.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FootZ = 112.f;
	/** the clips' seat from her root (forward, up), her pelvis over her root, her fists' holes from her root (her right, forward, up), and
	 *  the line's frame in each hand bone (z along the line toward the horses) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DriverSeatFwd = 2.7f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DriverSeatUp = 45.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DriverPelvisUp = 58.3f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector FistR = FVector(13.f, 36.f, 84.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector FistL = FVector(-13.f, 36.f, 84.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FTransform ReinSocketL;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FTransform ReinSocketR;
	/** the colliders: the body's box (the bed, the bonnet, the wheels' hubs), the tongue's (from before the front wheels to its tip) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector BodyBoxCentre = FVector(13.f, 0.f, 135.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector BodyBoxHalf = FVector(220.f, 89.f, 135.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TongueFromX = 172.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TongueToX = 470.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TongueHalfY = 8.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float TongueTopZ = 106.f;
	/** each horse's middle off the tongue; its tail's tip this far before the singletrees; the wagon's speed (cm/s); its weave across the
	 *  road (cm, and its wave's length: the front axle steers with it) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PairHalf = 52.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HitchGap = 25.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Speed = 130.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float WeaveAmp = 22.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float WeaveLen = 3000.f;
	/** the collar on the horse: its bone and its place there (scaled to the neck as measured); its hooks (the collar's own frame) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName CollarBone;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FTransform CollarXf;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector CollarHookL = FVector(-6.f, -25.f, 0.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector CollarHookR = FVector(-6.f, 25.f, 0.f);
	/** the bit's left and right rings on the horse's head bone (bone-local) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName BitBone;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector BitL = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector BitR = FVector::ZeroVector;
	/** the pack's horse measured on its triangles (its own frame): behind and before its origin, half width, height */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HorseBack = 120.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HorseFront = 130.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HorseHalfW = 32.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HorseHeight = 200.f;
};

/** the wilderness's insects and the sky's birds (the list of 2026-11-04): a Niagara system of the packs' (butterflies,
 *  fireflies, flies; flocks of birds), the biomes it is in ("*": any; "town": Brokenspire's walls), by day, by night or both,
 *  how high over the ground (birds: tens of metres) and its scale */
USTRUCT(BlueprintType)
struct FRDWildSwarm
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UNiagaraSystem> System = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> Biomes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bDay = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bNight = false;
	/** 0 insects near the ground round her, 1 birds in the sky */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Layer = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Height = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Scale = 1.f;
	/** how many at once round her where it lives */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Count = 3;
	/** not near the coast (0), or only near it (1: within 3 km of the sea), or anywhere (2) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Coast = 2;
	/** the list of 2026-12-14's PR 13 (977 jungle, RDList28k.cpp): 1 a jungle's own swarm, laid only with rd.Jungle28 on, and then in the
	 *  jungles in place of the rows of every biome (0: every row before the PR, as it was) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Jungle28 = 0;
};

/** Brokenspire: a quest. Its Goal is a counter the game keeps across the levels (URDGameInstance::Counters): "talk:<role>",
 *  "guards" (the Mistward Hall's guards killed), "enter" (Mistward Castle entered), "kills" (monsters killed in the castle),
 *  "kind:<monster>", "boss" (a tier's boss slain), "prisoners" (freed from the cells), "tier" (the highest castle tier open:
 *  counted whole, not from when it was taken), "wild:<what>" (the wilderness's: "wolves" the Mill Road Den's pack killed,
 *  "patrol" the lost patrol found at the old watchtower; read from the world, whole: RDWildQuest.cpp). */
USTRUCT(BlueprintType)
struct FRDQuestDef
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Id;
	/** who gives it and takes it back: "Elder", "Scholar", "Captain", "Board" (the quest board) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Giver;
	/** the town whose giver it is (empty: Brokenspire; Vel Morrath's archbishop's, 2026-11-06) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Town;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Title;
	/** what the giver says offering it, and turning it in */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Offer;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Done;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Goal;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Count = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Gold = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName RewardItem;
	/** offered once this one is turned in (none: at once) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName After;
	/** the list of 2026-11-20 (item 20): its goal counts what she has done before it was taken too (a "boss" goal: Mistward Castle's
	 *  tiers whose boss she has slain; the generator's bBossGoalCastle15). The First Warden's alone (934 town) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bGoalWhole15 = false;
	/** the tracker's line ("Kill the guards of the Mistward Hall") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Hint;
};

/** map data of one section: kept for the whole session (also after the section is unloaded) */
USTRUCT(BlueprintType)
struct FRDSectionMap
{
	GENERATED_BODY()
	UPROPERTY(BlueprintReadOnly) FIntPoint Coord = FIntPoint::ZeroValue;
	UPROPERTY(BlueprintReadOnly) TArray<FRDMapRect> Rects;
	/** door positions (world XY) */
	UPROPERTY(BlueprintReadOnly) TArray<FVector2D> Doors;
	/** containers and lights (world XY): the stylised maps draw them */
	UPROPERTY(BlueprintReadOnly) TArray<FVector2D> Chests;
	UPROPERTY(BlueprintReadOnly) TArray<FVector2D> Torches;
	UPROPERTY(BlueprintReadOnly) float GeneratedTime = -1.f;
	UPROPERTY(BlueprintReadOnly) bool bStart = false;
};

/** the list of 2026-11-22's caves (RDCave16.cpp, 945): one of the Hyper Cave Building Toolkit's rooms (small, medium, large) or its
 *  stairs, as 945 measured it: its combined mesh, its walkable tiles traced on that mesh (Mask, Size.X by Size.Y, the mesh's pivot at
 *  tile Pivot's middle, unturned) with each tile's floor over the pivot (Floor, cm), and its openings (Joints: where a tunnel meets
 *  it, in the room's frame, X out of the room; an unused one closed by the kit's cap) */
USTRUCT(BlueprintType)
struct FRDCaveRoom16
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Kind;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UStaticMesh> Mesh = nullptr;
	/** the pieces over it (the kit's roof with its hole), in the room's frame */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<TObjectPtr<UStaticMesh>> Roof;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FTransform> RoofAt;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FIntPoint Size = FIntPoint(1, 1);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FIntPoint Pivot = FIntPoint::ZeroValue;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<uint8> Mask;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<float> Floor;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FTransform> Joints;
	/** where the kit's god rays come down through the roof's hole (room frame; zero: none) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector GodRay = FVector::ZeroVector;
	/** how often the planner draws it (the stairs: 0, laid only where the floor's height changes) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Weight = 1.f;
	/** its wall-light points (the kit's Blueprint's Wall_Light_Parent children), in the room's frame, a torch's facing their yaw */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FTransform> Lights;
};

/** the list of 2026-11-22's caves, phase 9: one mesh of the kit's PCG dressing as 945 measured it on the example map: in tunnels
 *  (instances a metre, on the floor or hanging from the roof, their distance from the line a share of the tunnel's half-width) or in
 *  rooms (instances a walkable tile), their scale's range */
USTRUCT(BlueprintType)
struct FRDCaveDress16
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UStaticMesh> Mesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bTunnel = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bRoof = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PerUnit = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector2D Lateral = FVector2D(0.f, 0.5f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector2D Scale = FVector2D(1.f, 1.f);
};

/** one of the kit's tunnels: its mesh bent along a spline in pieces of Segment cm, each overlapping the next by Overlap (as the
 *  kit's BP_Cave_Spline_* lay them), its walkable half-width and its floor's height against the mesh's pivot (FloorZ: the floor
 *  FloorZ over the pivot, negative: below it) */
USTRUCT(BlueprintType)
struct FRDCaveTunnel16
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Kind;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UStaticMesh> Mesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Segment = 1770.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Overlap = 200.f;
	/** measured by 945 (the mesh's walkable half-width, straight); the tiles take 2.15 m either side of the line whatever it says (wider,
	 *  the paths hugged the walls' feet on the bends; narrower, a diagonal's tiles touched only at their corners) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HalfWalk = 150.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FloorZ = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Weight = 1.f;
	/** the kit's tunnels are walls and a roof (its example stands them on a ground of its own): their floor is the kit's floor strip
	 *  of the same size bent along the same curve, widened to FloorWidth (cm) so it runs under the walls' feet */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UStaticMesh> FloorMesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float FloorWidth = 800.f;
};
/** the list of 2026-11-22's caves (phase 10): a vein or a growth laid in a cave's rooms (on a wall or the floor), its mesh, and the
 *  harvest pile before it (Item, Count.X to Count.Y); PerRoom.X to PerRoom.Y a room; a region's only if Region is set (the cave's
 *  region by its tower's biome: CaveRegions16) */
USTRUCT(BlueprintType)
struct FRDCaveNode16
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UStaticMesh> Mesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UMaterialInterface> Material = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector2D Scale = FVector2D(1.f, 1.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Item;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FIntPoint Count = FIntPoint(1, 2);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FIntPoint PerRoom = FIntPoint(0, 1);
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bWall = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Region;
};

/** the list of 2026-11-22's caves (phase 10): a region of the land for its caves: the biomes its towers stand in, and the items found
 *  only in its caves (a geode's colour, frost quartz in the cold, sun-glass in the heat) */
USTRUCT(BlueprintType)
struct FRDCaveRegion16
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Name;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> Biomes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> Items;
};

/** the list of 2026-11-22's caves, phase 11: a socket stone's bonus while the weapon in her hands or the armour she wears holds
 *  it. Stat: "damage" (her blows' share more), "guard" (a blow on her a share less), "warm" / "cool" (the climate's cold or heat
 *  that much slower, as a buff of that kind), "regen" (a share of her hit points a second), "speed" (her speed a share more) */
/** the list of 2026-11-22's caves, phase 12: a weapon mended only by these things (the shard blade: geode shards), each a share
 *  of its full durability */
USTRUCT(BlueprintType)
struct FRDMend16
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> By;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Share = 0.25f;
};

/** the list of 2026-11-22's caves, phase 13: what a set of armour does while it is worn (beside its share of a blow) */
USTRUCT(BlueprintType)
struct FRDArmourPerk16
{
	GENERATED_BODY()
	/** monsters notice her from this share of their distance (the spelunker's quiet steps: 0.8) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Notice = 1.f;
	/** a darksight light of this many metres on her */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Darksight = 0.f;
	/** a poison's hurt this share less */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float PoisonGuard = 0.f;
	/** her breath under water this many times as long */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Breath = 1.f;
	/** the list of 2026-12-31, PR 5: the share of blows on her that miss; her mana (the Martial Artist's chi) back this share sooner */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Evade35 = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Mana35 = 0.f;
};

/** the list of 2026-11-22's caves, phase 14: a charm's good and, for a cursed relic, its cost (a stat and its share each: "damage",
 *  "guard", "speed", "gold", "notice", "maxhp", "bleed" (a share of her hit points a second), "light" (metres)); a temple lifts the
 *  cost for LiftPrice gold (by the game's tier) */
USTRUCT(BlueprintType)
struct FRDCharm16
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Good;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float GoodAmount = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Cost;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float CostAmount = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 LiftPrice = 0;
};

USTRUCT(BlueprintType)
struct FRDSocket16
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Stat;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Amount = 0.f;
};
