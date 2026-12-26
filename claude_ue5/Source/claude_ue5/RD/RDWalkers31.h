// The list of 2026-12-24 (docs/improvements31_plan.md), PR 10 and PR 15: the things that walk the cities' main streets (RDWalkers31.cpp):
// Ashenreach's clankers (clanker31.py) and Kethrys Spire's creatures of light (creature31.py), on one walker. pipeline/unreal/walkers31.py
// writes the kinds onto brokenspire's generator (WalkerKinds31).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RDWalkers31.generated.h"

class ARDDungeonGenerator;
class ARDSection;
class UAnimSequenceBase;
class UCapsuleComponent;
class UNiagaraComponent;
class UNiagaraSystem;
class UPointLightComponent;
class USkeletalMesh;
class USkeletalMeshComponent;

/** a kind of walker (cm, seconds; its mesh's front +X, its origin on the ground under it) */
USTRUCT(BlueprintType)
struct FRDWalkerKind31
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Walkers31") FName Name;
	/** the town's plan (2 Ashenreach, 4 Kethrys Spire) and how many of it that town has */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Walkers31") int32 Plan = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Walkers31") int32 Count = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Walkers31") TObjectPtr<USkeletalMesh> Mesh = nullptr;
	/** Walk: in place, its ground speed ClipSpeed (a creature in the air: its Drift); TurnL and TurnR on the spot; the others may be none */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Walkers31") TObjectPtr<UAnimSequenceBase> Walk = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Walkers31") TObjectPtr<UAnimSequenceBase> Idle = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Walkers31") TObjectPtr<UAnimSequenceBase> TurnL = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Walkers31") TObjectPtr<UAnimSequenceBase> TurnR = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Walkers31") TObjectPtr<UAnimSequenceBase> Vent = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Walkers31") float Scale = 1.f;
	/** its body between Low and Height over the ground, Radius round its middle (at scale 1) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Walkers31") float Low = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Walkers31") float Height = 200.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Walkers31") float Radius = 60.f;
	/** its speed, the clip's ground speed at rate 1 (its rate follows the speed), its turn on the spot at rate 1 (degrees a second) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Walkers31") float Speed = 100.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Walkers31") float ClipSpeed = 100.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Walkers31") float TurnDegS = 20.f;
	/** the share of its walk a foot is planted (0: not told): half of it in, one foot is under the body and the other over the ground beside it, the
	 *  pose nearest its Idle: it stops there and sets out from there, so no planted foot is dragged by the blend (884 k31a) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Walkers31") float Planted = 0.f;
	/** solid to her and to people, and gives way to them (a clanker); not: nothing touches it (a creature) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Walkers31") bool bSolid = false;
	/** 0: to and fro along its lane, turning on the spot at its ends; else round and round it, this far each side of its middle (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Walkers31") float Loop = 0.f;
	/** risen and sunk by this besides its clip (cm), once in HoverSecs */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Walkers31") float Hover = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Walkers31") float HoverSecs = 7.f;
	/** it stops now and then (drawn between these, s): to vent (with a Vent clip), else to stand a while in its Idle; 0 never */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Walkers31") FVector2D RestEvery = FVector2D(25.0, 60.0);
	/** steam from these bones while the vent clip is between VentFrom and VentTo (s), only near her */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Walkers31") TArray<FName> VentBones;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Walkers31") float VentFrom = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Walkers31") float VentTo = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Walkers31") TObjectPtr<UNiagaraSystem> SteamFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Walkers31") float SteamScale = 1.f;
	/** a light it carries (candelas; 0 none): no shadow, drawn to 35 m */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Walkers31") float Candelas = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Walkers31") FLinearColor LightColor = FLinearColor(0.35f, 0.7f, 1.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Walkers31") float LightZ = 150.f;
	/** (tests) its foot bones, and where each sole is in the mesh as built (its front +X, cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Walkers31") TArray<FName> FootBones;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Walkers31") TArray<FVector> FootSoles;
};

/** a walker */
USTRUCT()
struct FRDWalker31
{
	GENERATED_BODY()
	UPROPERTY() TObjectPtr<USkeletalMeshComponent> Body = nullptr;
	UPROPERTY() TObjectPtr<UCapsuleComponent> Cap = nullptr;
	UPROPERTY() TObjectPtr<UPointLightComponent> Light = nullptr;
	UPROPERTY() TArray<TObjectPtr<UNiagaraComponent>> Steam;
	int32 Id = 0, Kind = -1, Way = -1;
	/** its own stretch of the street: a line it walks (bLoop: closed), how long */
	TArray<FVector> Lane; float LaneLen = 0.f; bool bLoop = false;
	/** along it; which way (1, -1); its place, its yaw, the yaw it turns to, its turn (-1 left, 1 right) */
	float S = 0.f, Sign = 1.f; FVector Pos = FVector::ZeroVector; float Yaw = 0.f, WantYaw = 0.f, TurnSide = 0.f;
	/** 0 walking, 1 turning on the spot, 2 standing, 3 venting; since; until (standing) */
	uint8 State = 0; float Since = 0.f, Until = 0.f, RestAt = 0.f, SpeedNow = 0.f;
	/** what it waits for ("" nothing), since when it has not moved on (game s, -1 moving), the longest it has stood for anything but her */
	FString Why; float StillSince = -1.f, LongestHeld = 0.f; int32 Turns = 0, Vents = 0;
	/** out of her sight since (s, -1 seen); its lane is gone (the street's ground changed): it goes once unseen */
	float Unseen = -1.f; bool bLeaving = false;
	bool bAsleep = false, bHidden = false, bThrough = false;
	float Dist = 0.f, PinAt = 0.f, Phase = 0.f;
	uint32 Draws = 0;
};

/** the city's walkers: one light actor, stepped by the generator's town tick */
UCLASS(NotBlueprintable, NotPlaceable)
class CLAUDE_UE5_API ARDWalkers31 : public AActor
{
	GENERATED_BODY()
public:
	ARDWalkers31();
	void Init(ARDDungeonGenerator* InGen, ARDSection* InSection, uint32 InSeed);
	void Step(float Dt);
	/** every one gone at once (the town goes, the switch is off) */
	void Clear();
	/** whether she can see a body standing there (her view a little widened; its head, middle, foot and sides; the world's static things hide it) */
	bool Seen(const FVector& Foot, float InHeight, float InRadius) const;
	/** (tests) a walker put at a share of its lane, or made to vent */
	bool Put(int32 Id, float Share);
	bool ForceVent(int32 Id);
	TArray<FString> Lines() const;
	FString StateLine() const;

	/** the list of 2026-12-25, PR 13: the walkers of a village of the wilds (its kind's city's plan; its lanes given, no town's section) */
	void InitVillage32(ARDDungeonGenerator* InGen, int32 InVillage, int32 InPlan, const TArray<TArray<FVector>>& InLanes, uint32 InSeed);
	int32 Village32 = -1, Plan32 = 0; TArray<TArray<FVector>> Lanes32;
	bool Ready32() const { return Gen.IsValid() && (Village32 >= 0 || Section.IsValid()); }
	float GroundAt(const FVector2D& P) const;

	TWeakObjectPtr<ARDDungeonGenerator> Gen;
	TWeakObjectPtr<ARDSection> Section;
	UPROPERTY() TArray<FRDWalker31> Walkers;
	/** the walkers planned (kind, street, their stretch) and not yet made: no body */
	TArray<FRDWalker31> Waiting;
	TArray<FString> Events; int32 EventBase = 0;
	int32 Made = 0, Gone = 0, GoneSeen = 0, Through = 0, NoRoom = 0; uint64 Steps = 0;
	/** the frame's cost, eased (ms) */
	float Ms = 0.f;

private:
	float Rand01(FRDWalker31& W, uint32 Salt) const;
	uint32 GroundKey() const;
	void Plan();
	bool MakeLane(FRDWalker31& W) const;
	bool Free(const FVector& P, float R, float Low, float High) const;
	FVector At(const FRDWalker31& W, float InS, FVector* Dir = nullptr) const;
	void Spawn(FRDWalker31& W);
	void Remove(int32 I, bool bSeen, const TCHAR* Ev);
	void Note(const TCHAR* Ev, const FRDWalker31& W, bool bSeen);
	void Clip(FRDWalker31& W, UAnimSequenceBase* A, bool bLoops, float Rate, float Blend, float Start) const;
	FString Ahead(const FRDWalker31& W, const FVector& Dir, const FVector& Next) const;
	void MoveAside(const FRDWalker31& W, float Dt) const;
	void Give(FRDWalker31& W, const FVector& Her, float Now);
	void StepOne(FRDWalker31& W, float Dt, float Now);
	void Place(FRDWalker31& W, float Now) const;
	/** how far on the walk's next pose with one foot under its body is (cm), half a stride in Half (0: not told) */
	float ToPass(const FRDWalker31& W, float& Half) const;
	void Bands(FRDWalker31& W, const FVector& Cam, float Now);

	uint32 Seed = 0, Key = 0, PlannedKey = 0; float KeyAt = 0.f, KeySince = 0.f, PassAt = 0.f; int32 PlanAt = -1; bool bPlanned = false;
};
