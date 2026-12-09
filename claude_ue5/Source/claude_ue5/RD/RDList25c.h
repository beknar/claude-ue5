// The user's list of 2026-12-07 (docs/improvements25.txt; the plan docs/improvements25_plan.md), PR 3: the significance manager, ticks and
// pooling (RDList25c.cpp). Each part is a switch of its own, so it can be measured with and without in one session:
//   rd.Sig25       the engine's significance manager (the SignificanceManager plugin) scores every townsperson and worker, the square's
//                  crowd and its two square actors, every horse, monster and Heaven's cars by their distance to the camera and whether they
//                  were drawn; 0 puts every tick back as it was
//   rd.SigTick25   the score sets the tick: full rate near, 0.1 to 0.5 s farther (1/30 to 0.1 s while drawn), off beyond the town's far band
//                  (rd.SigOff25, 16d's 110 m) and for what the interior or distance rules hide
//   rd.SigMonster25 the monsters' own tick (their sight traces are in it: they have no controller, tree or perception) and their
//                  CharacterMovementComponent's, off when far and unseen
//   rd.SigFolk25   the townsfolk's own steps at their interval, the time passed walked in steps (their path and its timing kept), and a
//                  heartbeat every rd.SigBeat25 s while their tick is off (their day goes on)
//   rd.Pool25      the crowd's members, its passers' things, the workers' props (and PR 10's wanderers) taken from a pool of components
//                  and given back to it, kept across towns up to the High crowd's size
// The significance manager decides actor ticks; the animation budget (PR 2) decides the bodies' animation. Neither sets what the other
// owns: no tick interval is ever set on a body the budget drives, and a body's tick enabled flag goes through the allocator
// (USkeletalMeshComponentBudgeted::SetComponentTickEnabled).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/PrimitiveComponent.h"
#include "RDList25c.generated.h"

class USkeletalMesh;
class UStaticMesh;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class USceneComponent;
class URDNpcMesh25;

/** what a significance entry stands for */
enum class ERDSig25 : uint8 { Folk = 0, Crowd = 1, Square = 2, SquareLife = 3, Horse = 4, Monster = 5, Car = 6 };

/** an entry of the significance manager: the thing it stands for, what the score function last read (on a worker thread: its own entry
 *  only) and what the rules applied (the game thread) */
UCLASS(Transient)
class CLAUDE_UE5_API URDSig25 : public UObject
{
	GENERATED_BODY()
public:
	TWeakObjectPtr<UObject> Target;
	ERDSig25 Kind = ERDSig25::Folk;
	/** read by the score: the nearest view's distance (cm), drawn in the last 0.25 s, hidden by a rule (or not drawn at all) */
	float Dist = 0.f; bool bOnScreen = false, bHidden = false;
	/** applied: -1 none, 0 full rate, 1 at an interval, 2 off (a heartbeat for the townsfolk and square actors) */
	int8 Mode = -1; float Interval = 0.f;
	/** its tick turned off by these rules (put back only then) */
	bool bOffByMe = false;
	/** the stepped kinds (the crowd, the square's life): time gathered since its last step; heartbeats given */
	float Accum = 0.f; double LastBeat = -1.0; int32 Beats = 0;
	/** the probe (tests): frames counted, the target's own ticks at the probe's start */
	int32 ProbeFrames = 0, Ticks0 = 0, Steps = 0;
	/** the probe: the engine's own interval ticks of its actor tick (its last interval tick's time seen to change), a frame at a time */
	int32 EngineTicks = 0; double EngineLast = -1.0;
	/** the probe: its mode changed (a pass's rule against the one before) */
	int32 ModeChanges = 0;
	/** the square's kinds: where they are scored from (the square's middle) and how far its people spread from it */
	FVector Center = FVector::ZeroVector; float Radius = 0.f;
	/** a car: its body (drawn or not), its driver and riders (their ticks); a horse: its body and saddle */
	TArray<TWeakObjectPtr<class UPrimitiveComponent>> Parts;
	/** a monster slowed: its ticks when last looked at (its last input given again in the frames it did not think) */
	int32 LastTicks = -1;
};

/** the pool's components: idle ones hidden, their tick off; those of an actor still standing stay its own and registered, those of an actor
 *  gone are this actor's (unregistered) until another takes them */
UCLASS()
class CLAUDE_UE5_API ARDNpcPool25 : public AActor
{
	GENERATED_BODY()
public:
	ARDNpcPool25();
	/** every idle component, of any owner */
	UPROPERTY(Transient) TArray<TObjectPtr<UActorComponent>> Idle;
	/** by kind (0 body, 1 part, 2 static mesh, 3 plain skinned mesh, 4 text): made new, taken from the pool, given back, moved to this actor
	 *  when their owner went, dropped past the caps */
	int32 Made[5] = { 0, 0, 0, 0, 0 }, Reused[5] = { 0, 0, 0, 0, 0 }, Given[5] = { 0, 0, 0, 0, 0 }, Moved[5] = { 0, 0, 0, 0, 0 }, Dropped[5] = { 0, 0, 0, 0, 0 };
	/** taken with its own mesh already on it (no new mesh set) */
	int32 SameMesh = 0;
	/** idle bodies kept at most: the High crowd's size and a few for the passers (set by the generator's pass); parts four times it */
	int32 CapBodies = 96;
};

/** a component from the pool (rd.Pool25) or made, registered, attached to Parent (at Socket), owned by Owner, shown, its tick on; the caller
 *  sets the rest as it did before. A body is registered with the animation budget; a part has no leader yet */
URDNpcMesh25* RDPoolBody25(AActor* Owner, USceneComponent* Parent, USkeletalMesh* Mesh);
URDNpcMesh25* RDPoolPart25(AActor* Owner, USceneComponent* Parent, USkeletalMesh* Mesh);
UStaticMeshComponent* RDPoolStatic25(AActor* Owner, USceneComponent* Parent, FName Socket, UStaticMesh* Mesh);
USkeletalMeshComponent* RDPoolSkel25(AActor* Owner, USceneComponent* Parent, USkeletalMesh* Mesh);
UTextRenderComponent* RDPoolText25(AActor* Owner, USceneComponent* Parent);
/** a component given back (reset: materials and fade copies, leader pose, clip, bounds, the budget's registration, its tags; hidden, tick
 *  off); destroyed with rd.Pool25 0 or past the pool's caps. Null is nothing */
void RDPoolGive25(UActorComponent* C);
/** Owner is going: its idle components move to the pool's own actor (unregistered), up to the caps */
void RDPoolAdopt25(AActor* Owner);
/** the pool on (rd.Pool25) */
bool RDPoolOn25();

/** rd.Sig25 and rd.SigFolk25 on: the townsfolk's steps are this PR's (16d leaves their tick interval alone) */
bool RDSigFolkOn25();

/** rd.ForgeShadow25: the forge lights' shadows by the distance rule alone (RDList16d.cpp), list 23's pass only turning a taken one off (1),
 *  or both passes as before (0) */
bool RDForgeShadow25On();
/** rd.CartStall25: seconds a square's cart may stand held before it holds nobody at its way's edge; -1 off (list 24's rule) */
float RDCartStallS25();
