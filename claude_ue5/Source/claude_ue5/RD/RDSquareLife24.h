// The user's list of 2026-12-05 (docs/improvements24.txt, "4. Clutter and mess" and "5. Sound"; the plan docs/improvements24_plan.md), PR 10:
// clutter, loose animals and sound in every city's market square. ARDSquareLife24 is one light actor a town's section (made when the section is
// built, gone with it, as ARDCrowd24): the clutter in one instanced component a piece (laid from hashes of the town's seed, never the plan's
// streams), the animals as skinned components on lines of their own (no capsule, no controller, no collision), the square's sounds (the crowd's
// bed, the hawkers, the smith, the bell, the carts, the dog, laughter and arguing). RDList24j.cpp.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RDTypes.h"
#include "RDSquareLife24.generated.h"

class ARDDungeonGenerator;
class ARDSection;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class UHierarchicalInstancedStaticMeshComponent;
class UAudioComponent;
class UAnimationAsset;

/** a piece of clutter as laid (tests): its kind, piece, where, its footprint's radius, how it stands */
USTRUCT()
struct FRDClutter24
{
	GENERATED_BODY()
	FName Kind; FName Piece;
	FVector At = FVector::ZeroVector; float Yaw = 0.f; float R = 0.f; float Top = 0.f;
	/** 0 by a wall (solid), 1 flat on the ground, 2 under a stand, 3 the gutter, 4 overhead (a line's part), 5 on a wall (a sign, an awning, a banner),
	 *  6 a posted awning's foot (the list of 2026-12-17, PR 2: its post's footprint, no piece of its own) */
	uint8 Place = 0;
	bool bSolid = false;
};

/** a loose animal of the square */
USTRUCT()
struct FRDSquareAnimal24
{
	GENERATED_BODY()
	UPROPERTY() TObjectPtr<USkeletalMeshComponent> Body = nullptr;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Rope = nullptr;
	UPROPERTY() TObjectPtr<UAnimationAsset> Idle = nullptr;
	UPROPERTY() TObjectPtr<UAnimationAsset> Eat = nullptr;
	UPROPERTY() TObjectPtr<UAnimationAsset> Walk = nullptr;
	UPROPERTY() TObjectPtr<UAnimationAsset> Run = nullptr;
	/** the list of 2026-12-07, PR 5: a Blender animal's own clips (none: a stand-in) and the clip playing */
	UPROPERTY() TObjectPtr<UAnimationAsset> Sit = nullptr;
	UPROPERTY() TObjectPtr<UAnimationAsset> Flee = nullptr;
	UPROPERTY() TObjectPtr<UAnimationAsset> TakeOff = nullptr;
	UPROPERTY() TObjectPtr<UAnimationAsset> Fly = nullptr;
	UPROPERTY() TObjectPtr<UAnimationAsset> Playing = nullptr;
	/** its def in the generator's SquareAnimals25 (-1: a stand-in) */
	int32 Def25 = -1;
	/** the speed it moves along its line now (0: its WalkSpeed); when a take-off gives way to Fly (game s) */
	float SpeedNow = 0.f, FlyAt = -1.f;
	/** 0 a hen, 1 a pigeon, 2 the dog, 3 the goat, 4 a cat */
	uint8 Kind = 0;
	/** 0 standing, 1 pecking or sniffing (its Eat clip), 2 walking its line, 3 fleeing (a hen runs, a pigeon flies) */
	uint8 State = 0;
	FVector Pos = FVector::ZeroVector, Home = FVector::ZeroVector, Post = FVector::ZeroVector;
	float Yaw = 0.f, Scale = 1.f, MeshYaw = 0.f, MeshZ = 0.f, WalkSpeed = 40.f, WalkClip = 40.f, Reach = 250.f;
	TArray<FVector> Line; int32 Seg = 0;
	/** a flight's arc: from, to, its top over the line, its start and length (s) */
	FVector From = FVector::ZeroVector, To = FVector::ZeroVector; float Arc = 0.f, T0 = 0.f, Dur = 0.f;
	float Until = 0.f; uint32 Draws = 0; int32 Id = 0;
	int8 Clip = -1; float Rate = 1.f;
	/** the dog: the stand it goes to or sniffs at; how many it reached, and which */
	int32 Stall = -1; int32 Visits = 0; TSet<int32> Seen;
	/** times it scattered from her; when it last did */
	int32 Scatters = 0; float LastScatter = -100.f;
	/** the highest it rose over the ground in a flight (cm; tests) */
	float PeakRise = 0.f;
	bool bHidden = false;
};

UCLASS()
class CLAUDE_UE5_API ARDSquareLife24 : public AActor
{
	GENERATED_BODY()
public:
	ARDSquareLife24();
	/** a frame, stepped by the generator's town tick (TickSquareLife24), not the actor's own tick (v25: the relayings by the Crowd line and
	 *  the market day never came, and the pigeons' flights jumped to their ends; the crowd's own was moved so in PR 6 for the same) */
	void Step(float Dt);
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	void Init(ARDDungeonGenerator* InGen, ARDSection* InSection, uint32 InSeed);
	/** everything taken away (the clutter's footprints from the town's too) */
	void Clear();

	TWeakObjectPtr<ARDSection> Section;
	TWeakObjectPtr<ARDDungeonGenerator> Gen;
	uint32 TownSeed = 0;
	bool bModern = false;

	// ---- the clutter
	UPROPERTY() TMap<FName, TObjectPtr<UHierarchicalInstancedStaticMeshComponent>> Hisms;
	TArray<FRDClutter24> Laid;
	/** what it was laid with (the Crowd line, a market day, the switch): laid again when one changes */
	int32 LaidKey = -1;
	int32 CandidatesSeen = 0, Refused = 0;
	TMap<FName, int32> RefusedWhy;
	void LayClutter();
	void ClearClutter();
	/** the overhead lines (bunting, laundry) laid: their ends (tests) */
	TArray<TPair<FVector, FVector>> Lines;

	// ---- the animals
	UPROPERTY() TArray<FRDSquareAnimal24> Animals;
	bool bAnimalsMade = false;
	void MakeAnimals();
	void ClearAnimals();

	// ---- the sound
	UPROPERTY() TObjectPtr<UAudioComponent> Bed = nullptr;
	float BedVol = 0.f, BedTarget = 0.f; int32 BedNear = 0;
	struct FHawk { FVector At = FVector::ZeroVector; FVector Front = FVector::ZeroVector; FName Key; float Next = 0.f; float Pitch = 1.f; int32 Trade = -1; bool bWorker = false; };
	TArray<FHawk> Hawks;
	FVector Smithy = FVector::ZeroVector; bool bSmithy = false; float HammerNext = 0.f; int32 HammerLeft = 0;
	FVector Bell = FVector::ZeroVector; int32 BellLeft = 0; float BellNext = 0.f; int32 BellHour = -1;
	float CartNext = 0.f, BarkNext = 0.f, LaughNext = 0.f, ArgueNext = 0.f, ArgueReply = -1.f; FVector ArgueAt = FVector::ZeroVector;
	/** played (tests): hawkers' calls, hammer strokes, bell strokes, carts, barks, laughs, argues; the last hawker's set and place */
	int32 NHawk = 0, NHammer = 0, NBell = 0, NCart = 0, NBark = 0, NLaugh = 0, NArgue = 0;
	FName LastHawk; FVector LastHawkAt = FVector::ZeroVector; float LastHawkTime = -1.f;
	FRandomStream SndR;
	void InitSound();
	void TickSound(float Dt, float Now, const FVector& Her, bool bDay);
	/** one of a set played at a place (an environment sound: the Environment volume), its own stream; false: no such set */
	bool Play(FName Key, const FVector& At, float Pitch = 1.f);
	bool Force(FName What);

	// ---- the tests' lines
	TArray<FString> ClutterLines() const;
	TArray<FString> AnimalLines() const;
	FString SoundState() const;
	bool bDormant = false;
	float HerSpeed = 0.f; FVector HerLast = FVector::ZeroVector; bool bHerLast = false;
	/** her places over the last half second of real time (her speed read over them: v26 read a 100 cm/s walk as a run from one frame's game time) */
	TArray<TPair<double, FVector>> HerTrail;
	/** the share the clutter was last laid at, and how often it was laid (tests) */
	float LaidShare = -1.f; int32 Lays = 0;
	/** the town's round (TownRound24) it was laid on, and when (game s) */
	int64 LaidRound = -1; float LaidAt = 0.f;
	/** real seconds: the next slow pass, the last laying */
	double SlowAt = 0.0, LaidReal = -100.0;

private:
	float SlowClock = 0.f;
	void TickAnimals(float Dt, float Now, const FVector& Her);
	void AnimalClip(FRDSquareAnimal24& A, int8 Clip, float Rate);
	void PlaceAnimal(FRDSquareAnimal24& A);
	float ARand(FRDSquareAnimal24& A, uint32 Salt);
	bool FreeFlat(const FVector& P, float R) const;
	void NextGoal(FRDSquareAnimal24& A, float Now);
	TArray<FVector> StallFronts; TArray<int32> StallIds;
public:
	/** the list of 2026-12-07, PR 5 (RDList25j.cpp): the generator's SquareAnimals25 of a kind (1 pigeon, 2 dog, 4 cat), or none while
	 *  rd.Animals25 is 0; the def the n-th animal of that kind takes (the coats in turn from a hash of the town's seed, rd.Animals25Shift on) */
	TArray<int32> Defs25(int32 Kind) const;
	int32 PickDef25(const TArray<int32>& Defs, int32 Nth) const;
	/** a made animal given its def's clips, coat and speeds */
	void Apply25(FRDSquareAnimal24& A, int32 Def);
	/** the tests' lines (ARDDungeonGenerator::GetAnimals25Lines) */
	TArray<FString> Animal25Lines() const;
	/** rd.Animals25 and rd.Animals25Shift as the animals were made with (made anew when either changes) */
	int32 Animals25Key = -1;
	static int32 Animals25KeyNow();
};
