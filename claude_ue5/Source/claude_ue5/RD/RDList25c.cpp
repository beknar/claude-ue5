// The user's list of 2026-12-07 (docs/improvements25.txt; the plan docs/improvements25_plan.md), PR 3: the significance manager, ticks and
// pooling (see RDList25c.h). Every rule is a switch, so it can be measured with and without in one session.
//   - The significance manager (the SignificanceManager plugin's, the ini's class; one of ours where the world has none) holds an entry
//     (URDSig25) for every townsperson and worker, the square's crowd, its square actor and its square life, every horse, every monster
//     alive and Heaven's cars, listed once a second. Four times a second it scores them from the camera (one view: the score is the
//     distance and whether the thing was drawn in the last quarter second; nothing hidden scores) and the rules apply the scores:
//       full rate under rd.SigNear25 (15 m, the crowd's and the budget's near band);
//       farther an interval from 0.1 s to 0.5 s at rd.SigFar25 (80 m), from 1/30 s to 0.1 s while drawn (a walker 40 m off on screen does not
//       hop);
//       off beyond rd.SigOff25 (110 m: the distance rule's band, RDList16d.cpp, where it hides them) when not drawn, and for whatever the
//       interior or distance rules hide.
//     The townsfolk turned off are stepped by a heartbeat every rd.SigBeat25 s (their day goes on: to bed at night, home in the evening),
//     the square actor too; the crowd and the square's life are stepped by the generator at their interval with the time gathered.
//   - The monsters (no controller, no behaviour tree, no perception: their sight traces and choices are their own tick, RDMonster.cpp)
//     think at the interval, and their CharacterMovementComponent ticks at it too while they are not drawn (drawn, every frame, given their
//     last input again in the frames they did not think); far and unseen, both off. Allies, a monster in a fight and the final boss at
//     full rate; the dead are left to their own freeze.
//   - The townsfolk's own steps at their interval (ARDTownsfolk::TickSig25): the time since the last step walked in steps, each step up to
//     its next waypoint and the time it took counted (a waypoint reached costs none), so its path and its arrival keep to the time passed.
//   - The budget (PR 2) is left the animation: no interval is ever set on a body it drives (16d's bands too), and turning a body's tick off
//     goes through the allocator (USkeletalMeshComponentBudgeted::SetComponentTickEnabled); the significance manager turns a body off only
//     with its actor (off band, hidden), never slows it.
//   - The pool (rd.Pool25): crowd members' bodies and parts, the passers' held things, horses, ropes, trolleys and lines over heads, the
//     workers' props, from a pool per kind. Given back, a component is reset (its materials and faded copies, its leader, clip, rate, LOD,
//     bounds box, the budget's registration, tags, collision; hidden, its tick off) and kept by its owner, registered; an owner that goes
//     hands its idle ones to the pool's own actor (unregistered), up to the High crowd's size (CrowdCounts24.Z) and a few, for the next town.
#include "RD/RDList25c.h"
#include "RD/RDList25b.h"
#include "RD/RDList29g.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDTown.h"
#include "RD/RDCrowd24.h"
#include "RD/RDList25h.h"
#include "RD/RDSquare24.h"
#include "RD/RDSquareLife24.h"
#include "RD/RDMonster.h"
#include "RD/RDHorse.h"
#include "SignificanceManager.h"
#include "IAnimationBudgetAllocator.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/AnimationAsset.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"
#include "UObject/UObjectGlobals.h"
#include "Misc/ScopeExit.h"

bool RDGait34On();          // (RDList34e.cpp)

DEFINE_LOG_CATEGORY_STATIC(LogRDList25c, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDSig25(TEXT("rd.Sig25"), 1, TEXT("The significance manager scores the town's people, the square's actors, horses, monsters and cars and sets their ticks (1), or every tick as before (0)"));
	TAutoConsoleVariable<int32> CVarRDSigTick25(TEXT("rd.SigTick25"), 1, TEXT("Ticks from the significance: full near, an interval farther, off beyond rd.SigOff25 or hidden (1), or full rate (0)"));
	TAutoConsoleVariable<int32> CVarRDSigMonster25(TEXT("rd.SigMonster25"), 1, TEXT("The monsters' own tick and movement by their significance (1), or every frame (0)"));
	TAutoConsoleVariable<int32> CVarRDSigFolk25(TEXT("rd.SigFolk25"), 1, TEXT("The townsfolk's own steps at their interval, the time passed walked in steps (1), or every frame as before (0)"));
	TAutoConsoleVariable<int32> CVarRDPool25(TEXT("rd.Pool25"), 1, TEXT("The crowd's, passers' and workers' components taken from a pool and given back (1), or made and destroyed (0)"));
	TAutoConsoleVariable<float> CVarRDSigNear25(TEXT("rd.SigNear25"), 15.f, TEXT("Metres from the camera within which everything scored ticks at full rate"));
	TAutoConsoleVariable<float> CVarRDSigFar25(TEXT("rd.SigFar25"), 80.f, TEXT("Metres from the camera at which the interval reaches its longest (0.5 s; 0.1 s while drawn)"));
	TAutoConsoleVariable<float> CVarRDSigOff25(TEXT("rd.SigOff25"), 110.f, TEXT("Metres from the camera beyond which what is not drawn is not ticked (the town's far band, RDList16d.cpp's 110 m)"));
	TAutoConsoleVariable<float> CVarRDSigCarOff25(TEXT("rd.SigCarOff25"), 70.f, TEXT("Metres beyond which a car's driver and riders are not ticked (the traffic hides them past 60 m)"));
	TAutoConsoleVariable<float> CVarRDSigBeat25(TEXT("rd.SigBeat25"), 2.f, TEXT("Seconds between the heartbeats of a townsperson or square actor whose tick is off (their day goes on)"));
	TAutoConsoleVariable<int32> CVarRDForgeShadow25(TEXT("rd.ForgeShadow25"), 1, TEXT("The forge lights' shadows by the town's distance rule alone, list 23's pass only turning a taken light off (1), or both passes setting them as before (0)"));
	TAutoConsoleVariable<float> CVarRDSigCatch25(TEXT("rd.SigCatch25"), 30.f, TEXT("The most time (s) a townsperson's steps make up at once"));
	TAutoConsoleVariable<float> CVarRDCartStall25(TEXT("rd.CartStall25"), 3.f, TEXT("Seconds a square's cart may stand held before the crowd at its way's edge stops waiting for it (G25b: a held cart froze the doomsayer's ring for 70 s); -1 waits for ever (list 24's rule)"));
	TAutoConsoleVariable<int32> CVarRDRingStale25(TEXT("rd.RingStale25"), 1, TEXT("A ring's member sent and not standing in it 3 s past its ring's end is let go, its place free for another (1), or kept on its way (0)"));

	const FName RDL25cKindNames[7] = { TEXT("Folk25"), TEXT("Crowd25"), TEXT("Square25"), TEXT("SquareLife25"), TEXT("Horse25"), TEXT("Monster25"), TEXT("Car25") };

	// ============================================================================================ the pool
	TMap<TObjectKey<UWorld>, TWeakObjectPtr<ARDNpcPool25>> GRDL25cPools;

	/** the pool's kind of a component (0 body, 1 part, 2 static mesh, 3 plain skinned mesh, 4 text), -1 none of them */
	int32 RDL25cKind(const UActorComponent* C)
	{
		if (!C) return -1;
		if (const URDNpcMesh25* N = Cast<URDNpcMesh25>(C)) return N->bPart25 ? 1 : 0;
		const UClass* K = C->GetClass();
		if (K == USkeletalMeshComponent::StaticClass()) return 3;
		if (K == UStaticMeshComponent::StaticClass()) return 2;
		if (K == UTextRenderComponent::StaticClass()) return 4;
		return -1;
	}

	const UObject* RDL25cMeshOf(const UActorComponent* C)
	{
		if (const USkeletalMeshComponent* S = Cast<USkeletalMeshComponent>(C)) return S->GetSkeletalMeshAsset();
		if (const UStaticMeshComponent* M = Cast<UStaticMeshComponent>(C)) return M->GetStaticMesh();
		return nullptr;
	}

	bool RDL25cWorldOk(const UWorld* W) { return W && W->IsGameWorld() && !W->bIsTearingDown; }

	/** half the view's angle and a margin (degrees), set each pass from the camera (read by the score on its workers) */
	float GRDL25cConeHalf = 65.f;
	/** in the view's cone (a ball of radius R at At): what will be drawn, before it is (z25a: a render time comes a frame after the thing is
	 *  already drawn, at a stale place, and the shadow and Lumen passes stamped a monster behind the camera as drawn) */
	bool RDL25cInCone(const FTransform& View, const FVector& At, float R)
	{
		const FVector D = At - View.GetLocation();
		const float L = (float)D.Size();
		if (L <= R + 300.f) return true;
		const float Cosv = FMath::Clamp((float)FVector::DotProduct(D / L, View.GetRotation().GetForwardVector()), -1.f, 1.f);
		const float Ang = FMath::RadiansToDegrees(FMath::Acos(Cosv));
		return Ang <= GRDL25cConeHalf + FMath::RadiansToDegrees(FMath::Asin(FMath::Min(R / L, 1.f)));
	}

	ARDNpcPool25* RDL25cPool(UWorld* W, bool bMake)
	{
		if (!RDL25cWorldOk(W)) return nullptr;
		if (const TWeakObjectPtr<ARDNpcPool25>* P = GRDL25cPools.Find(TObjectKey<UWorld>(W)); P && P->IsValid()) return P->Get();
		if (!bMake) return nullptr;
		FActorSpawnParameters Sp;
		Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Sp.ObjectFlags |= RF_Transient;
		ARDNpcPool25* P = W->SpawnActor<ARDNpcPool25>(ARDNpcPool25::StaticClass(), FTransform::Identity, Sp);
		if (P) GRDL25cPools.Add(TObjectKey<UWorld>(W), P);
		for (auto It = GRDL25cPools.CreateIterator(); It; ++It) if (!It->Value.IsValid()) It.RemoveCurrent();
		return P;
	}

	int32 RDL25cCap(const ARDNpcPool25* P, int32 Kind)
	{
		const int32 B = FMath::Max(P ? P->CapBodies : 96, 8);
		return Kind == 0 ? B : Kind == 1 ? B * 4 : Kind == 2 ? 48 : Kind == 3 ? 12 : 24;
	}

	int32 RDL25cIdleOf(const ARDNpcPool25* P, int32 Kind)
	{
		int32 N = 0;
		for (const UActorComponent* C : P->Idle) if (IsValid(C) && RDL25cKind(C) == Kind) ++N;
		return N;
	}

	/** a component's state put back to a fresh one's: what the holders set is set again by the next holder */
	void RDL25cReset(UActorComponent* C)
	{
		AActor* Ow = C->GetOwner();
		if (USkeletalMeshComponent* S = Cast<USkeletalMeshComponent>(C))
		{
			S->SetLeaderPoseComponent(nullptr);
			if (S->GetSingleNodeInstance()) S->Stop();
			S->SetPlayRate(1.f);
			S->bPauseAnims = false;
			S->SetForcedLOD(0);
			S->SetComponentTickInterval(0.f);
			if (URDNpcMesh25* N = Cast<URDNpcMesh25>(S))
			{
				N->SetFixedBox25(nullptr);
				N->bPooled25 = true;
				// (out of the budget: the allocator's unregistering turns its tick back on, so the tick is turned off after it)
				// (the allocator's own handle check makes this nothing for a body it does not hold)
				if (IAnimationBudgetAllocator* Al = IAnimationBudgetAllocator::Get(S->GetWorld())) Al->UnregisterComponent(N);
			}
		}
		if (UMeshComponent* M = Cast<UMeshComponent>(C)) M->EmptyOverrideMaterials();
		if (UTextRenderComponent* T = Cast<UTextRenderComponent>(C)) T->SetText(FText::GetEmpty());
		if (UPrimitiveComponent* P = Cast<UPrimitiveComponent>(C))
		{
			P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			P->SetCastShadow(false);
			P->SetVisibility(false, false);
		}
		if (USceneComponent* Sc = Cast<USceneComponent>(C))
		{
			// (on its owner's root, not on what it hung from: a body or a hand that goes would take it along)
			USceneComponent* Root = Ow ? Ow->GetRootComponent() : nullptr;
			if (Root && Root != Sc && Sc->GetAttachParent() != Root) Sc->AttachToComponent(Root, FAttachmentTransformRules::KeepRelativeTransform);
			Sc->SetRelativeTransform(FTransform::Identity);
		}
		C->ComponentTags.Reset();
		C->SetComponentTickEnabled(false);
	}

	/** take: one idle of the kind (its own mesh and its owner first), moved to Owner and attached, or made; registered, shown, ticking */
	UActorComponent* RDL25cTake(AActor* Owner, int32 Kind, USceneComponent* Parent, FName Socket, UObject* Mesh)
	{
		if (!Owner || !IsValid(Owner)) return nullptr;
		UWorld* W = Owner->GetWorld();
		ARDNpcPool25* P = CVarRDPool25.GetValueOnGameThread() != 0 ? RDL25cPool(W, true) : nullptr;
		if (!Parent) Parent = Owner->GetRootComponent();
		UActorComponent* C = nullptr;
		bool bSame = false;
		if (P)
		{
			// (round k29's j29b: the best was kept as an index, and a stale entry found after it was removed by a swap that moved the last
			// entry into its slot and shrank the list: the index then lay past the end (45 into 45) or named another component. The stale
			// are taken out first, the best is held by its pointer)
			P->Idle.RemoveAllSwap([W](const TObjectPtr<UActorComponent>& Ic) { return !IsValid(Ic) || Ic->GetWorld() != W; });
			UActorComponent* BestC = nullptr;
			int32 BestScore = -1;
			for (int32 I = P->Idle.Num() - 1; I >= 0; --I)
			{
				UActorComponent* Ic = P->Idle[I];
				if (RDL25cKind(Ic) != Kind) continue;
				const int32 Score = (RDL25cMeshOf(Ic) == Mesh ? 2 : 0) + (Ic->GetOwner() == Owner ? 1 : 0);
				if (Score > BestScore) { BestScore = Score; BestC = Ic; if (Score == 3) break; }
			}
			if (BestC)
			{
				C = BestC;
				P->Idle.RemoveSingleSwap(BestC);
				bSame = BestScore >= 2;
			}
		}
		if (C)
		{
			USceneComponent* Sc = CastChecked<USceneComponent>(C);
			if (C->GetOwner() != Owner)
			{
				// (another's: unregistered, renamed into Owner (its owned components with it), attached and registered again)
				if (C->IsRegistered()) C->UnregisterComponent();
				Sc->DetachFromComponent(FDetachmentTransformRules::KeepRelativeTransform);
				const FName Nm = MakeUniqueObjectName(Owner, C->GetClass(), FName(TEXT("RDPool25")));
				C->Rename(*Nm.ToString(), Owner, REN_DontCreateRedirectors | REN_NonTransactional | REN_DoNotDirty);
			}
			if (!bSame)
			{
				if (USkeletalMeshComponent* S = Cast<USkeletalMeshComponent>(C)) S->SetSkeletalMeshAsset(Cast<USkeletalMesh>(Mesh));
				else if (UStaticMeshComponent* M = Cast<UStaticMeshComponent>(C)) M->SetStaticMesh(Cast<UStaticMesh>(Mesh));
			}
			Sc->SetRelativeTransform(FTransform::Identity);
			if (C->IsRegistered()) Sc->AttachToComponent(Parent, FAttachmentTransformRules::KeepRelativeTransform, Socket);
			else { Sc->SetupAttachment(Parent, Socket); C->RegisterComponent(); }
			++P->Reused[Kind]; if (bSame) ++P->SameMesh;
		}
		else
		{
			if (Kind == 0) C = RDNewNpcBody25(Owner);
			else if (Kind == 1) C = RDNewNpcPart25(Owner);
			else if (Kind == 2) C = NewObject<UStaticMeshComponent>(Owner);
			else if (Kind == 3) C = NewObject<USkeletalMeshComponent>(Owner);
			else C = NewObject<UTextRenderComponent>(Owner);
			USceneComponent* Sc = CastChecked<USceneComponent>(C);
			if (USkeletalMeshComponent* S = Cast<USkeletalMeshComponent>(C)) S->SetSkeletalMeshAsset(Cast<USkeletalMesh>(Mesh));
			else if (UStaticMeshComponent* M = Cast<UStaticMeshComponent>(C)) { M->SetStaticMesh(Cast<UStaticMesh>(Mesh)); M->SetMobility(EComponentMobility::Movable); }
			Sc->SetupAttachment(Parent, Socket);
			C->RegisterComponent();
			if (P) ++P->Made[Kind];
		}
		if (UPrimitiveComponent* Pr = Cast<UPrimitiveComponent>(C)) { Pr->SetVisibility(true, false); Pr->SetHiddenInGame(false); }
		C->SetComponentTickEnabled(true);
		if (URDNpcMesh25* N = Cast<URDNpcMesh25>(C))
		{
			if (N->bPooled25) ++N->PoolUses25;
			N->bPooled25 = false;
			// (a body back under the budget; one registered again with the world begins play itself and is registered then: the allocator takes a
			// second registering as an update of its prerequisites)
			if (!N->bPart25 && W && W->HasBegunPlay())
				if (IAnimationBudgetAllocator* Al = IAnimationBudgetAllocator::Get(W)) Al->RegisterComponent(N);
		}
		return C;
	}
}

ARDNpcPool25::ARDNpcPool25()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetActorHiddenInGame(true);
}

bool RDPoolOn25() { return CVarRDPool25.GetValueOnGameThread() != 0; }

URDNpcMesh25* RDPoolBody25(AActor* Owner, USceneComponent* Parent, USkeletalMesh* Mesh) { return Cast<URDNpcMesh25>(RDL25cTake(Owner, 0, Parent, NAME_None, Mesh)); }
URDNpcMesh25* RDPoolPart25(AActor* Owner, USceneComponent* Parent, USkeletalMesh* Mesh) { return Cast<URDNpcMesh25>(RDL25cTake(Owner, 1, Parent, NAME_None, Mesh)); }
UStaticMeshComponent* RDPoolStatic25(AActor* Owner, USceneComponent* Parent, FName Socket, UStaticMesh* Mesh) { return Cast<UStaticMeshComponent>(RDL25cTake(Owner, 2, Parent, Socket, Mesh)); }
USkeletalMeshComponent* RDPoolSkel25(AActor* Owner, USceneComponent* Parent, USkeletalMesh* Mesh) { return Cast<USkeletalMeshComponent>(RDL25cTake(Owner, 3, Parent, NAME_None, Mesh)); }
UTextRenderComponent* RDPoolText25(AActor* Owner, USceneComponent* Parent) { return Cast<UTextRenderComponent>(RDL25cTake(Owner, 4, Parent, NAME_None, nullptr)); }

void RDPoolGive25(UActorComponent* C)
{
	if (!C || !IsValid(C) || C->IsBeingDestroyed()) return;
	UWorld* W = C->GetWorld();
	const int32 K = RDL25cKind(C);
	ARDNpcPool25* P = K >= 0 && CVarRDPool25.GetValueOnGameThread() != 0 ? RDL25cPool(W, true) : nullptr;
	if (!P) { C->DestroyComponent(); return; }
	if (P->Idle.Contains(C)) return;
	if (RDL25cIdleOf(P, K) >= RDL25cCap(P, K)) { ++P->Dropped[K]; C->DestroyComponent(); return; }
	RDL25cReset(C);
	P->Idle.Add(C);
	++P->Given[K];
}

void RDPoolAdopt25(AActor* Owner)
{
	if (!Owner) return;
	UWorld* W = Owner->GetWorld();
	ARDNpcPool25* P = RDL25cPool(W, false);
	if (!P || P == Owner) return;
	for (int32 I = P->Idle.Num() - 1; I >= 0; --I)
	{
		UActorComponent* C = P->Idle[I];
		if (!IsValid(C)) { P->Idle.RemoveAtSwap(I); continue; }
		if (C->GetOwner() != Owner) continue;
		const int32 K = RDL25cKind(C);
		// (the caps: what is kept by the pool's actor and every other owner)
		int32 Kept = 0; for (const UActorComponent* O : P->Idle) if (O != C && IsValid(O) && RDL25cKind(O) == K && O->GetOwner() != Owner) ++Kept;
		if (Kept >= RDL25cCap(P, K)) { P->Idle.RemoveAtSwap(I); ++P->Dropped[K]; C->DestroyComponent(); continue; }
		USceneComponent* Sc = Cast<USceneComponent>(C);
		if (Sc) Sc->DetachFromComponent(FDetachmentTransformRules::KeepRelativeTransform);
		if (C->IsRegistered()) C->UnregisterComponent();
		const FName Nm = MakeUniqueObjectName(P, C->GetClass(), FName(TEXT("RDPool25")));
		C->Rename(*Nm.ToString(), P, REN_DontCreateRedirectors | REN_NonTransactional | REN_DoNotDirty);
		if (Sc) Sc->SetupAttachment(P->GetRootComponent());
		++P->Moved[K];
	}
}

bool RDForgeShadow25On() { return CVarRDForgeShadow25.GetValueOnGameThread() != 0; }
float RDCartStallS25() { const float S = CVarRDCartStall25.GetValueOnGameThread(); return S < 0.f ? -1.f : S; }

bool RDSigFolkOn25()
{
	return CVarRDSig25.GetValueOnGameThread() != 0 && CVarRDSigTick25.GetValueOnGameThread() != 0 && CVarRDSigFolk25.GetValueOnGameThread() != 0;
}

void ARDDungeonGenerator::PoolFolk25(ARDTownsfolk* T)
{
	if (!IsValid(T)) return;
	if (T->LanternLight) { T->LanternLight->DestroyComponent(); T->LanternLight = nullptr; T->bLanternOn = false; }
	if (T->PropComp) { RDPoolGive25(T->PropComp); T->PropComp = nullptr; }
	RDPoolAdopt25(T);
}

// ================================================================================================ the townsfolk's steps
void ARDTownsfolk::TickSig25(float Dt, bool bBeat)
{
	UWorld* W = GetWorld();
	if (!W) return;
	const double Now = W->GetTimeSeconds();
	// (the time since its last step: an engine tick's own delta counts from its last engine tick, and a heartbeat may have stepped it since)
	const bool bMine = bSig25 && SigLastT25 >= 0.0;
	const double Gap = bMine ? FMath::Max(Now - SigLastT25, 0.0) : (double)Dt;
	SigLastT25 = Now;
	if (bBeat) ++SigBeats25; else ++SigTicks25;
	// (at full rate, or not the significance manager's: one step of the frame's time, as before. The gap is held against the world's frame,
	// not the tick's own delta: an interval tick's delta is the gap itself (s25b: every far walker took its whole interval in one step,
	// no substeps, and a long sweep stopped it short of its way's end))
	const double Frame = FMath::Max((double)W->GetDeltaSeconds(), 0.001);
	if (!bSig25 || !RDSigFolkOn25() || Gap <= FMath::Max(Frame * 1.5, 0.05))
	{
		const float S = bMine ? (float)Gap : Dt;
		const bool bWalked = Path.Num() > 0 || Act == 2;
		if (S > 0.f) TickStep25(S);
		if (bWalked && Path.Num() == 0 && Act != 2) SigArriveAt25 = Now;
		return;
	}
	// (the time passed, walked in steps: a step goes up to its next waypoint, and only the time it walked is counted; a waypoint reached costs
	// nothing (its step pops it and stands); standing, a second at a time, so a trip due in the gap begins in it)
	float Left = (float)FMath::Min(Gap, (double)FMath::Max(CVarRDSigCatch25.GetValueOnGameThread(), 0.1f));
	int32 Guard = 0, Idle = 0;
	while (Left > 0.002f && Guard++ < 256)
	{
		const bool bWalk = Path.Num() > 0 || Act == 2;
		// (walking, a quarter second at most a step: a step's sweep is no longer than at four frames a second, so it meets no more of the
		// people in its way than a frame's would)
		const float C = FMath::Min(Left, bWalk ? 0.25f : 1.f);
		const int32 PathN = Path.Num();
		const uint8 Act0 = Act;
		const FVector L0 = GetActorLocation();
		TickStep25(C);
		++SigSubSteps25;
		if (!IsValid(this) || IsActorBeingDestroyed()) return;
		float Used = C;
		const bool bEnded = bWalk && Path.Num() == 0 && Act != 2;
		if (bWalk)
		{
			const float Moved = FVector::Dist2D(L0, GetActorLocation());
			const float Sp = FMath::Max(Speed * (Act0 == 2 ? 0.8f : 1.f), 1.f);
			if (Path.Num() != PathN || Act != Act0) Used = FMath::Min(Moved / Sp, C);
			else if (Moved > 0.5f && Moved < Sp * C * 0.9f) Used = Moved / Sp;          // (stopped on its waypoint: the rest of the time is the next step's)
		}
		// (nothing moved and nothing changed a few times over: it stands (a door ahead, a way held): the time is spent standing)
		if (Used < 0.002f) { if (++Idle > 3) Used = C; } else Idle = 0;
		// (its walk ended in this step: when, in the time made up, not when the catch-up is seen (a heartbeat's comes up to 2 s later))
		if (bEnded) SigArriveAt25 = Now - Left + (bWalk ? Used : 0.f);
		Left -= Used;
	}
}

// ================================================================================================ the significance manager
float ARDDungeonGenerator::SigStepDt25(AActor* A, float Dt)
{
	URDSig25* const* Ep = A ? SigByTarget25.Find(FObjectKey(A)) : nullptr;
	URDSig25* E = Ep ? *Ep : nullptr;
	if (!E || E->Mode <= 0 || CVarRDSig25.GetValueOnGameThread() == 0 || CVarRDSigTick25.GetValueOnGameThread() == 0)
	{
		if (E) { E->Accum = 0.f; ++E->Steps; }
		return Dt;
	}
	E->Accum += Dt;
	const float Want = E->Mode == 1 ? E->Interval : FMath::Max(CVarRDSigBeat25.GetValueOnGameThread(), 0.1f);
	if (E->Accum + 1e-4f < Want) return 0.f;
	const float R = E->Accum;
	E->Accum = 0.f; ++E->Steps;
	return R;
}

void ARDDungeonGenerator::Tick25c(float Dt)
{
	UWorld* W = GetWorld();
	if (!W || !W->IsGameWorld()) return;
	const double Now = W->GetTimeSeconds();
	// ---- every frame: the heartbeats of what is off, the slowed monsters' last input given again, the probe, the walk followed
	const bool bSig = CVarRDSig25.GetValueOnGameThread() != 0;
	const float Beat = FMath::Max(CVarRDSigBeat25.GetValueOnGameThread(), 0.1f);
	int32 Beats = 0;
	if (bSigProbe25) ++SigProbeFrames25;
	for (URDSig25* E : Sig25)
	{
		if (!E) continue;
		UObject* T = E->Target.Get();
		if (bSigProbe25)
		{
			++E->ProbeFrames;
			// (the engine's own: its actor tick's last interval tick, seen to change)
			if (const AActor* A = Cast<AActor>(T))
			{
				const double Lt = A->PrimaryActorTick.GetLastTickGameTime();
				if (Lt >= 0.0 && Lt != E->EngineLast) { if (E->EngineLast >= 0.0) ++E->EngineTicks; E->EngineLast = Lt; }
			}
		}
		if (!T || E->Mode < 0) continue;
		if (E->Mode == 2 && E->bOffByMe && Beats < 24)
		{
			if (ARDTownsfolk* F = Cast<ARDTownsfolk>(T); F && E->Kind == ERDSig25::Folk)
			{
				if (F->SigLastT25 < 0.0 || Now - F->SigLastT25 >= Beat) { F->TickSig25(0.f, true); ++E->Beats; ++Beats; }
			}
			else if (E->Kind == ERDSig25::Square)
			{
				AActor* A = Cast<AActor>(T);
				if (E->LastBeat < 0.0) E->LastBeat = Now;
				else if (A && Now - E->LastBeat >= Beat) { const float G = (float)(Now - E->LastBeat); E->LastBeat = Now; A->Tick(G); ++E->Beats; ++Beats; }
			}
		}
		if (E->Kind == ERDSig25::Monster && E->Mode == 1)
		{
			// (a monster thinking at an interval: in the frames it did not think, its movement is given its last input again (it walks on))
			ARDMonster* M = Cast<ARDMonster>(T);
			if (M && !M->IsDead())
			{
				if (RDGait34On()) M->Repeat34();          // (the list of 2026-12-28, PR 8: its own last input, whatever the order of the frame: RDList34e.cpp)
				else if (M->SigTicks25 == E->LastTicks) M->AddMovementInput(M->GetLastMovementInputVector(), 1.f);
				E->LastTicks = M->SigTicks25;
			}
		}
	}
	if (ARDTownsfolk* Wk = SigWalker25.Get(); Wk && SigWalkDone25 < 0.0)
	{
		if (!Wk->IsWalking()) SigWalkDone25 = Wk->SigArriveAt25 >= SigWalkAt25 ? Wk->SigArriveAt25 : Now;
		else
		{
			const URDSig25* const* Ep = SigByTarget25.Find(FObjectKey(Wk));
			const URDSig25* E = Ep ? *Ep : nullptr;
			const float I = !Wk->IsActorTickEnabled() ? Beat : Wk->PrimaryActorTick.TickInterval;
			if (E && E->Mode >= 0) SigWalkMaxInterval25 = FMath::Max(SigWalkMaxInterval25, I);
		}
	}
	// ---- the switch turned: everything put back, or listed now
	const int32 On = bSig ? 1 : 0;
	if (On != SigWas25) { SigWas25 = On; SigClock25 = 0.f; SigScanClock25 = 0.f; }
	SigClock25 -= Dt; SigScanClock25 -= Dt;
	if (SigClock25 > 0.f) return;
	SigClock25 = 0.25f;
	ApplySig25();
}

void ARDDungeonGenerator::ApplySig25()
{
	UWorld* W = GetWorld();
	if (!W || !W->IsGameWorld()) return;
	++SigPasses25;
	const bool bSig = CVarRDSig25.GetValueOnGameThread() != 0;
	const bool bTick = bSig && CVarRDSigTick25.GetValueOnGameThread() != 0;
	const bool bMon = bSig && CVarRDSigMonster25.GetValueOnGameThread() != 0;
	const bool bFolk = bTick && CVarRDSigFolk25.GetValueOnGameThread() != 0;
	USignificanceManager* Mgr = USignificanceManager::Get(W);
	if (!Mgr)
	{
		if (!SigOwn25) SigOwn25 = NewObject<USignificanceManager>(W, USignificanceManager::StaticClass());
		Mgr = Cast<USignificanceManager>(SigOwn25.Get());
	}
	// (PR 10: and the wanderers at High besides (RDList25h.cpp))
	if (ARDNpcPool25* P = RDL25cPool(W, false)) P->CapBodies = FMath::Max(CrowdCounts24.Z, 8) + 16 + RDWanderCap25(this);

	// ---- a thing's ticks put back as they were (the rules let go of it)
	auto Restore = [&](URDSig25* E)
	{
		UObject* T = E->Target.Get();
		const bool bWasOff = E->bOffByMe;
		E->Mode = -1; E->Interval = 0.f; E->bOffByMe = false; E->Accum = 0.f; E->LastBeat = -1.0;
		if (!T) return;
		switch (E->Kind)
		{
		case ERDSig25::Folk:
			if (ARDTownsfolk* F = Cast<ARDTownsfolk>(T))
			{
				F->bSig25 = false;
				F->SetActorTickInterval(0.f);
				if (bWasOff) { F->SetActorTickEnabled(true); TInlineComponentArray<USkeletalMeshComponent*> Ms(F); for (USkeletalMeshComponent* M : Ms) M->SetComponentTickEnabled(true); }
			}
			break;
		case ERDSig25::Square:
			if (AActor* A = Cast<AActor>(T)) { A->SetActorTickInterval(0.f); if (bWasOff) A->SetActorTickEnabled(true); }
			break;
		case ERDSig25::Monster:
			if (ARDMonster* M = Cast<ARDMonster>(T))
			{
				M->SetActorTickInterval(0.f);
				UCharacterMovementComponent* Cm = M->GetCharacterMovement();
				if (Cm) Cm->SetComponentTickInterval(0.f);
				if (bWasOff && !M->IsDead()) { M->SetActorTickEnabled(true); if (Cm) Cm->SetComponentTickEnabled(true); if (M->GetMesh()) M->GetMesh()->SetComponentTickEnabled(true); }
			}
			break;
		case ERDSig25::Horse: case ERDSig25::Car:
			for (const TWeakObjectPtr<UPrimitiveComponent>& Pc : E->Parts)
				if (USkeletalMeshComponent* S = Cast<USkeletalMeshComponent>(Pc.Get())) { S->SetComponentTickInterval(0.f); if (bWasOff || !S->IsComponentTickEnabled()) S->SetComponentTickEnabled(true); }
			break;
		default: break;
		}
	};
	auto Drop = [&](int32 I)
	{
		URDSig25* E = Sig25[I];
		if (E)
		{
			Restore(E);
			if (Mgr) Mgr->UnregisterObject(E);
			for (auto It = SigByTarget25.CreateIterator(); It; ++It) if (It->Value == E) { It.RemoveCurrent(); break; }
		}
		Sig25.RemoveAtSwap(I);
	};
	if (!bSig || !Mgr)
	{
		for (int32 I = Sig25.Num() - 1; I >= 0; --I) Drop(I);
		return;
	}

	// ---- the list, once a second: every thing of the kinds, new ones registered, gone ones dropped
	if (SigScanClock25 <= 0.f)
	{
		SigScanClock25 = 1.f;
		TSet<FObjectKey> Seen;
		auto Score = [](USignificanceManager::FManagedObjectInfo* Info, const FTransform& View) -> float
		{
			// (on a worker thread: reads only, writes its own entry)
			URDSig25* E = Info ? Cast<URDSig25>(Info->GetObject()) : nullptr;
			UObject* T = E ? E->Target.Get() : nullptr;
			if (!T) return -1.f;
			const FVector V = View.GetLocation();
			FVector At = FVector::ZeroVector; bool bOn = false, bHid = false;
			switch (E->Kind)
			{
			case ERDSig25::Crowd: case ERDSig25::SquareLife: case ERDSig25::Square:
			{
				const AActor* A = Cast<AActor>(T);
				At = E->Center; bOn = A && RDL25cInCone(View, At, E->Radius + 200.f);
				const float D = FMath::Max(0.f, (float)FVector::Dist(V, At) - E->Radius);
				E->Dist = D; E->bOnScreen = bOn; E->bHidden = false;
				return (bOn ? 2e6f : 1e6f) - FMath::Min(D, 999999.f);
			}
			case ERDSig25::Car:
			{
				const USceneComponent* C = Cast<USceneComponent>(T);
				At = C ? C->GetComponentLocation() : FVector::ZeroVector;
				const UPrimitiveComponent* Body = E->Parts.Num() > 0 ? E->Parts[0].Get() : nullptr;
				bOn = RDL25cInCone(View, At, 400.f);
				bHid = !Body || !Body->IsVisible();
				break;
			}
			case ERDSig25::Horse:
			{
				const AActor* A = Cast<AActor>(T);
				At = A ? A->GetActorLocation() : FVector::ZeroVector;
				bOn = A && RDL25cInCone(View, At, 250.f); bHid = !A || A->IsHidden();
				break;
			}
			default:
			{
				const AActor* A = Cast<AActor>(T);
				At = A ? A->GetActorLocation() : FVector::ZeroVector;
				bOn = A && RDL25cInCone(View, At, 150.f); bHid = !A || A->IsHidden();
				// (the list of 2026-12-17, PR 21b (RDList29y.cpp): an ambusher of the wilds lies hidden under the ground or over her and must go
				// on thinking to notice her coming: taken as hidden here its tick was switched off (Mode 2), and in round i29i the insect and
				// the Nun stayed buried with her 7 m off (rises 0, aggro 0). It is ticked by its distance as one shown)
				if (bHid && E->Kind == ERDSig25::Monster)
					if (const ARDMonster* Mb = Cast<ARDMonster>(A); Mb && Mb->IsBuried29()) bHid = false;
				break;
			}
			}
			const float D = FVector::Dist(V, At);
			E->Dist = D; E->bOnScreen = bOn && !bHid; E->bHidden = bHid;
			return bHid ? 0.f : (E->bOnScreen ? 2e6f : 1e6f) - FMath::Min(D, 999999.f);
		};
		auto Add = [&](UObject* T, ERDSig25 K) -> URDSig25*
		{
			if (!T) return nullptr;
			const FObjectKey Key(T);
			Seen.Add(Key);
			if (URDSig25* const* Ep = SigByTarget25.Find(Key)) return *Ep;
			URDSig25* E = NewObject<URDSig25>(this);
			E->Target = T; E->Kind = K;
			Sig25.Add(E); SigByTarget25.Add(Key, E);
			Mgr->RegisterObject(E, RDL25cKindNames[(int32)K], Score, USignificanceManager::EPostSignificanceType::None);
			return E;
		};
		for (ARDTownsfolk* T : TownPeople) if (IsValid(T) && !T->IsActorBeingDestroyed()) Add(T, ERDSig25::Folk);
		// (the square's middle and its people's reach, from the crowd's free ground)
		FVector SqC = FVector::ZeroVector; float SqR = 2000.f;
		if (Crowd24 && Crowd24->PFree.Num() > 0)
		{
			for (const FVector& P : Crowd24->PFree) SqC += P;
			SqC /= Crowd24->PFree.Num();
			SqR = 0.f; for (const FVector& P : Crowd24->PFree) SqR = FMath::Max(SqR, (float)FVector::Dist2D(P, SqC));
		}
		else if (!GetTownPlace(TEXT("square"), SqC)) SqC = FVector::ZeroVector;
		for (AActor* A : { (AActor*)Crowd24.Get(), (AActor*)Square24.Get(), (AActor*)SquareLife24.Get() })
		{
			if (!IsValid(A)) continue;
			URDSig25* E = Add(A, A == Crowd24.Get() ? ERDSig25::Crowd : A == Square24.Get() ? ERDSig25::Square : ERDSig25::SquareLife);
			if (E) { E->Center = SqC; E->Radius = SqR; }
		}
		for (TActorIterator<ARDHorse> It(W); It; ++It)
			if (URDSig25* E = Add(*It, ERDSig25::Horse); E && E->Parts.Num() == 0) { E->Parts.Add(It->Body.Get()); E->Parts.Add(It->Saddle.Get()); }
		for (TActorIterator<ARDMonster> It(W); It; ++It) if (!It->IsDead() && !It->IsActorBeingDestroyed()) Add(*It, ERDSig25::Monster);
		if (ARDSection* S = bTown ? GetSection(FIntPoint::ZeroValue) : nullptr)
			for (const ARDSection::FCar23& Cr : S->Cars23)
				if (USceneComponent* C = Cr.C.Get())
					if (URDSig25* E = Add(C, ERDSig25::Car))
					{
						E->Parts.Reset(); E->Parts.Add(Cr.Body.Get()); E->Parts.Add(Cr.Driver.Get());
						for (const TWeakObjectPtr<USkeletalMeshComponent>& Rd : Cr.Riders) E->Parts.Add(Rd.Get());
					}
		for (int32 I = Sig25.Num() - 1; I >= 0; --I)
		{
			URDSig25* E = Sig25[I];
			UObject* T = E ? E->Target.Get() : nullptr;
			if (!E || !T || !Seen.Contains(FObjectKey(T))) Drop(I);
		}
	}

	// ---- the scores from the camera
	const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC || !PC->PlayerCameraManager) return;
	const FTransform View(PC->PlayerCameraManager->GetCameraRotation(), PC->PlayerCameraManager->GetCameraLocation());
	GRDL25cConeHalf = FMath::Clamp(PC->PlayerCameraManager->GetFOVAngle() * 0.5f + 20.f, 30.f, 89.f);
	Mgr->Update(TArrayView<const FTransform>(&View, 1));

	// ---- the rules from the scores
	const float Near = FMath::Max(CVarRDSigNear25.GetValueOnGameThread(), 0.f) * 100.f;
	const float Far = FMath::Max(CVarRDSigFar25.GetValueOnGameThread() * 100.f, Near + 100.f);
	const float Off = FMath::Max(CVarRDSigOff25.GetValueOnGameThread() * 100.f, Far);
	const float CarOff = FMath::Max(CVarRDSigCarOff25.GetValueOnGameThread() * 100.f, Near + 100.f);
	auto Decide = [&](const URDSig25* E, float OffAt, float& OutI) -> int8
	{
		OutI = 0.f;
		if (E->bHidden) return 2;
		if (E->Dist < Near) return 0;
		if (E->Dist >= OffAt && !E->bOnScreen) return 2;
		// (off stays off until 5 m inside the far band: the distance rule hides a townsperson at 110 m with no margin, and one walking about
		// that line came off and went off again pass after pass, ticking each time (B25b: 6 ticks among those off before and after a probe))
		if (E->Mode == 2 && !E->bOnScreen && E->Dist >= OffAt - 500.f) return 2;
		const float T = FMath::Clamp((E->Dist - Near) / (Far - Near), 0.f, 1.f);
		OutI = E->bOnScreen ? FMath::Lerp(1.f / 30.f, 0.1f, T) : FMath::Lerp(0.1f, 0.5f, T);
		// (in steps of 1/30 s: every change of a tick's interval starts its cooldown again, and a walker's interval set anew every pass by
		// a few centimetres of distance was pushed back over and over (x25a's monster: 0.72 of its interval's ticks))
		OutI = FMath::Max(1.f / 30.f, FMath::RoundToFloat(OutI * 30.f) / 30.f);
		return 1;
	};
	auto SetSkel = [](USkeletalMeshComponent* S, bool bOnTick, float I)
	{
		if (!S) return;
		// (a body the budget drives: never an interval of its own (PR 2); its tick switched through the allocator)
		const bool bBudget = RDNpcBudgeted25(S);
		const float Want = bBudget ? 0.f : I;
		if (!FMath::IsNearlyEqual(S->PrimaryComponentTick.TickInterval, Want)) S->SetComponentTickInterval(Want);
		if (S->IsComponentTickEnabled() != bOnTick) S->SetComponentTickEnabled(bOnTick);
	};
	for (URDSig25* E : Sig25)
	{
		UObject* T = E ? E->Target.Get() : nullptr;
		if (!T) continue;
		float I = 0.f;
		const int8 Prev = E->Mode;
		ON_SCOPE_EXIT { if (bSigProbe25 && Prev >= 0 && E->Mode != Prev) ++E->ModeChanges; };
		switch (E->Kind)
		{
		case ERDSig25::Folk:
		{
			ARDTownsfolk* F = Cast<ARDTownsfolk>(T);
			if (!F) break;
			// (a guard at a fight, a militiaman, one she is talking to: every frame)
			const bool bKeep = F->GuardFoe.IsValid() || F->bMilitia22 || W->GetTimeSeconds() < F->FaceUntil;
			if (!bFolk) { if (E->Mode >= 0) Restore(E); break; }
			F->bSig25 = true;
			int8 Mode = bKeep ? 0 : Decide(E, Off, I);
			if (Mode == 2)
			{
				if (F->IsActorTickEnabled()) F->SetActorTickEnabled(false);
				TInlineComponentArray<USkeletalMeshComponent*> Ms(F);
				for (USkeletalMeshComponent* M : Ms) SetSkel(M, false, 0.f);
				E->bOffByMe = true;
				if (F->SigLastT25 < 0.0) F->SigLastT25 = W->GetTimeSeconds();
			}
			else
			{
				if (!FMath::IsNearlyEqual(F->PrimaryActorTick.TickInterval, I)) F->SetActorTickInterval(I);
				if (E->bOffByMe)
				{
					F->SetActorTickEnabled(true);
					TInlineComponentArray<USkeletalMeshComponent*> Ms(F);
					for (USkeletalMeshComponent* M : Ms) if (!M->IsComponentTickEnabled()) M->SetComponentTickEnabled(true);
					E->bOffByMe = false;
				}
			}
			E->Mode = Mode; E->Interval = I;
			break;
		}
		case ERDSig25::Crowd: case ERDSig25::SquareLife:
		{
			// (stepped by the generator: SigStepDt25 reads the mode and interval)
			if (!bTick) { E->Mode = -1; E->Interval = 0.f; break; }
			E->Mode = Decide(E, Off, I); E->Interval = I;
			// (the list of 2026-12-17, PR 8 (rd.Smooth29): drawn within its reach, stepped every frame: at an interval its walkers moved every
			// second or third frame)
			if (E->Mode == 1 && RDSmooth29Full(E->Dist, E->bOnScreen)) { E->Mode = 0; E->Interval = 0.f; }
			break;
		}
		case ERDSig25::Square:
		{
			AActor* A = Cast<AActor>(T);
			if (!A) break;
			if (!bTick) { if (E->Mode >= 0) Restore(E); break; }
			int8 Mode = Decide(E, Off, I);
			if (Mode == 1 && RDSmooth29Full(E->Dist, E->bOnScreen)) { Mode = 0; I = 0.f; }          // (the list of 2026-12-17, PR 8: its figures every frame)
			if (Mode == 2) { if (A->IsActorTickEnabled()) A->SetActorTickEnabled(false); if (!E->bOffByMe) E->LastBeat = W->GetTimeSeconds(); E->bOffByMe = true; }
			else
			{
				if (!FMath::IsNearlyEqual(A->PrimaryActorTick.TickInterval, I)) A->SetActorTickInterval(I);
				if (E->bOffByMe) { A->SetActorTickEnabled(true); E->bOffByMe = false; }
			}
			E->Mode = Mode; E->Interval = I;
			break;
		}
		case ERDSig25::Horse:
		{
			if (!bTick) { if (E->Mode >= 0) Restore(E); break; }
			const int8 Mode = Decide(E, Off, I);
			for (const TWeakObjectPtr<UPrimitiveComponent>& Pc : E->Parts) SetSkel(Cast<USkeletalMeshComponent>(Pc.Get()), Mode != 2, I);
			E->bOffByMe = Mode == 2; E->Mode = Mode; E->Interval = I;
			break;
		}
		case ERDSig25::Car:
		{
			if (!bTick) { if (E->Mode >= 0) Restore(E); break; }
			const int8 Mode = Decide(E, CarOff, I);
			// (each rider's own: one the traffic hides (an empty seat, a driver beyond 60 m) does not tick)
			for (int32 K = 1; K < E->Parts.Num(); ++K)
				if (USkeletalMeshComponent* S = Cast<USkeletalMeshComponent>(E->Parts[K].Get())) SetSkel(S, Mode != 2 && S->IsVisible(), I);
			E->bOffByMe = true; E->Mode = Mode; E->Interval = I;
			break;
		}
		case ERDSig25::Monster:
		{
			ARDMonster* M = Cast<ARDMonster>(T);
			if (!M) break;
			if (M->IsDead()) { if (E->Mode >= 0) { M->SetActorTickInterval(0.f); if (UCharacterMovementComponent* Cm = M->GetCharacterMovement()) Cm->SetComponentTickInterval(0.f); E->Mode = -1; E->bOffByMe = false; } break; }
			if (!bMon) { if (E->Mode >= 0) Restore(E); break; }
			// (her allies, a monster in a fight, the final boss: every frame)
			const bool bKeep = M->IsAlly() || M->IsAggro() || M->bFinalBoss;
			const int8 Mode = bKeep ? 0 : Decide(E, Off, I);
			UCharacterMovementComponent* Cm = M->GetCharacterMovement();
			USkeletalMeshComponent* Mesh = M->GetMesh();
			if (Mode == 2)
			{
				if (M->IsActorTickEnabled()) M->SetActorTickEnabled(false);
				if (Cm && Cm->IsComponentTickEnabled()) Cm->SetComponentTickEnabled(false);
				if (Mesh && Mesh->IsComponentTickEnabled()) Mesh->SetComponentTickEnabled(false);
				E->bOffByMe = true;
			}
			else
			{
				// (drawn, its movement every frame (given its last input in the frames it does not think); unseen, at its interval with it)
				const float Ci = Mode == 1 && !E->bOnScreen ? I : 0.f;
				if (!FMath::IsNearlyEqual(M->PrimaryActorTick.TickInterval, I)) M->SetActorTickInterval(I);
				if (Cm && !FMath::IsNearlyEqual(Cm->PrimaryComponentTick.TickInterval, Ci)) Cm->SetComponentTickInterval(Ci);
				if (E->bOffByMe)
				{
					M->SetActorTickEnabled(true);
					if (Cm) Cm->SetComponentTickEnabled(true);
					if (Mesh) Mesh->SetComponentTickEnabled(true);
					E->bOffByMe = false;
				}
				if (Mode == 1 && E->Mode != 1) E->LastTicks = M->SigTicks25;
			}
			E->Mode = Mode; E->Interval = I;
			break;
		}
		default: break;
		}
	}
}

// ================================================================================================ the tests
void ARDDungeonGenerator::ArmSigProbe25(bool bOn)
{
	bSigProbe25 = bOn;
	if (!bOn) return;
	SigProbeFrames25 = 0;
	for (URDSig25* E : Sig25)
	{
		if (!E) continue;
		E->ProbeFrames = 0; E->Beats = 0; E->Steps = 0; E->EngineTicks = 0; E->EngineLast = -1.0; E->ModeChanges = 0;
		UObject* T = E->Target.Get();
		if (const ARDTownsfolk* F = Cast<ARDTownsfolk>(T)) E->Ticks0 = F->SigTicks25;
		else if (const ARDMonster* M = Cast<ARDMonster>(T)) E->Ticks0 = M->SigTicks25;
		else E->Ticks0 = 0;
	}
}

FString ARDDungeonGenerator::GetSigState25() const
{
	int32 ByKind[7] = { 0, 0, 0, 0, 0, 0, 0 }, ByMode[3] = { 0, 0, 0 };
	for (const URDSig25* E : Sig25)
	{
		if (!E || !E->Target.IsValid()) continue;
		++ByKind[(int32)E->Kind];
		if (E->Mode >= 0 && E->Mode <= 2) ++ByMode[E->Mode];
	}
	const UWorld* W = GetWorld();
	const USignificanceManager* Mgr = W ? USignificanceManager::Get(W) : nullptr;
	const int32 Which = Mgr ? 1 : SigOwn25 ? 0 : -1;
	if (!Mgr) Mgr = Cast<USignificanceManager>(SigOwn25.Get());
	TArray<USignificanceManager::FManagedObjectInfo*> Objs;
	if (Mgr) Mgr->GetManagedObjects(Objs);
	return FString::Printf(TEXT("%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%.1f|%.1f|%.1f|%.2f|%d|%d|%d"),
		CVarRDSig25.GetValueOnGameThread(), CVarRDSigTick25.GetValueOnGameThread(), CVarRDSigMonster25.GetValueOnGameThread(), CVarRDSigFolk25.GetValueOnGameThread(),
		CVarRDPool25.GetValueOnGameThread(), Which, Sig25.Num(), SigPasses25, ByKind[0], ByKind[1], ByKind[2], ByKind[3], ByKind[4], ByKind[5], ByKind[6],
		ByMode[0], ByMode[1], ByMode[2], CVarRDSigNear25.GetValueOnGameThread(), CVarRDSigFar25.GetValueOnGameThread(), CVarRDSigOff25.GetValueOnGameThread(),
		CVarRDSigBeat25.GetValueOnGameThread(), bSigProbe25 ? 1 : 0, SigProbeFrames25, Objs.Num());
}

TArray<FString> ARDDungeonGenerator::GetSigLines25() const
{
	TArray<FString> Out;
	const UWorld* W = GetWorld();
	const USignificanceManager* Mgr = W ? USignificanceManager::Get(W) : nullptr;
	if (!Mgr) Mgr = Cast<USignificanceManager>(SigOwn25.Get());
	for (const URDSig25* E : Sig25)
	{
		const UObject* T = E ? E->Target.Get() : nullptr;
		if (!T) continue;
		const AActor* A = Cast<AActor>(T);
		const USceneComponent* Sc = Cast<USceneComponent>(T);
		const FVector At = A ? A->GetActorLocation() : Sc ? Sc->GetComponentLocation() : FVector::ZeroVector;
		int32 ActOn = -1, CmOn = -1, BodyOn = -1, Ticks = -1, Sub = 0, Budgeted = 0;
		float ActI = -1.f, CmI = -1.f, BodyI = -1.f;
		if (A) { ActOn = A->IsActorTickEnabled() ? 1 : 0; ActI = A->PrimaryActorTick.TickInterval; }
		const USkeletalMeshComponent* Body = nullptr;
		if (const ARDTownsfolk* F = Cast<ARDTownsfolk>(T)) { Body = F->GetBody(); Ticks = F->SigTicks25 - E->Ticks0; Sub = F->SigSubSteps25; }
		else if (const ARDMonster* M = Cast<ARDMonster>(T))
		{
			Body = M->GetMesh(); Ticks = M->SigTicks25 - E->Ticks0;
			if (const UCharacterMovementComponent* Cm = M->GetCharacterMovement()) { CmOn = Cm->IsComponentTickEnabled() ? 1 : 0; CmI = Cm->PrimaryComponentTick.TickInterval; }
		}
		else if (E->Parts.Num() > 0)
		{
			for (int32 K = 0; K < E->Parts.Num() && !Body; ++K) Body = Cast<USkeletalMeshComponent>(E->Parts[E->Kind == ERDSig25::Car ? FMath::Min(K + 1, E->Parts.Num() - 1) : K].Get());
		}
		if (Body) { BodyOn = Body->IsComponentTickEnabled() ? 1 : 0; BodyI = Body->PrimaryComponentTick.TickInterval; Budgeted = RDNpcBudgeted25(Body) ? 1 : 0; }
		const USignificanceManager::FManagedObjectInfo* Info = Mgr ? Mgr->GetManagedObject(E) : nullptr;
		Out.Add(FString::Printf(TEXT("%d|%s|%.0f|%d|%d|%d|%.3f|%d|%.3f|%d|%.3f|%d|%.3f|%d|%d|%d|%d|%.0f|%.0f|%.0f|%.0f|%d|%d|%d|%d"),
			(int32)E->Kind, A ? *A->GetName() : *T->GetName(), E->Dist, E->bOnScreen ? 1 : 0, E->bHidden ? 1 : 0, (int32)E->Mode, E->Interval, ActOn, ActI, CmOn, CmI,
			BodyOn, BodyI, Ticks, E->ProbeFrames, E->Beats, E->Steps, Info ? Info->GetSignificance() : -1.f, At.X, At.Y, At.Z, Sub, Budgeted, E->EngineTicks, E->ModeChanges));
	}
	return Out;
}

int32 ARDDungeonGenerator::SigPickWalker25(float MinM, float MaxM, bool bBehind, const TArray<int32>& Skip) const
{
	const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC || !PC->PlayerCameraManager) return -1;
	const FVector Cam = PC->PlayerCameraManager->GetCameraLocation();
	const FVector Fwd = PC->PlayerCameraManager->GetCameraRotation().Vector();
	int32 Best = -1; float Bd = 1e18f;
	for (int32 I = 0; I < TownPeople.Num(); ++I)
	{
		const ARDTownsfolk* T = TownPeople[I];
		if (Skip.Contains(I)) continue;
		if (!IsValid(T) || T->bWork24 || T->bPave22 || T->bMilitia22 || T->bRoadWalker || T->GuardFoe.IsValid() || T->Path.Num() > 0 || T->Act != 0
			|| T->bInBed || T->bSleeping || T->IsHidden() || !T->Section) continue;
		const FVector L = T->GetActorLocation();
		const float D = FVector::Dist(L, Cam);
		if (D < MinM * 100.f || D > MaxM * 100.f) continue;
		if (bBehind && FVector::DotProduct((L - Cam).GetSafeNormal(), Fwd) > -0.2f) continue;
		// (the middle of the range first)
		const float Score = FMath::Abs(D - (MinM + MaxM) * 50.f);
		if (Score < Bd) { Bd = Score; Best = I; }
	}
	return Best;
}

float ARDDungeonGenerator::SigWalk25(ARDTownsfolk* T, FVector To)
{
	SigWalker25 = nullptr; SigWalkDone25 = -1.0; SigWalkAt25 = -1.0; SigWalkLen25 = 0.f; SigWalkMaxInterval25 = 0.f;
	if (!IsValid(T) || !T->Section || !GetWorld()) return -1.f;
	const FVector L = T->GetActorLocation();
	TArray<FVector> P = T->Section->FindPathWorld(L, To);
	if (P.Num() < 2) return -1.f;
	P.RemoveAt(0);
	for (FVector& Q : P) Q.Z = L.Z;
	float Len = 0.f; FVector Prev = L;
	for (const FVector& Q : P) { Len += FVector::Dist2D(Prev, Q); Prev = Q; }
	SigWalkEnd25 = P.Last();
	const float Now = GetWorld()->GetTimeSeconds();
	T->Path = P; ++T->Walks;
	T->NextTrip = Now + 60.f;          // (it stands where it arrives: the arrival is read)
	T->SetClip(true);
	SigWalker25 = T; SigWalkLen25 = Len; SigWalkSpeed25 = T->Speed; SigWalkAt25 = Now;
	SigWalkTicks0_25 = T->SigTicks25; SigWalkBeats0_25 = T->SigBeats25; SigWalkSub0_25 = T->SigSubSteps25;
	return Len;
}

FString ARDDungeonGenerator::GetSigWalk25() const
{
	const ARDTownsfolk* T = SigWalker25.Get();
	const UWorld* W = GetWorld();
	const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	const FVector Cam = PC && PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector;
	const FVector L = T ? T->GetActorLocation() : FVector::ZeroVector;
	return FString::Printf(TEXT("%d|%.0f|%.1f|%.3f|%.3f|%.3f|%.0f|%.3f|%d|%d|%d|%.0f|%.0f|%.0f"), T && T->IsWalking() ? 1 : 0, SigWalkLen25, SigWalkSpeed25, SigWalkAt25, SigWalkDone25,
		W ? W->GetTimeSeconds() : 0.f, T ? FVector::Dist(L, Cam) : -1.f, SigWalkMaxInterval25, T ? T->SigTicks25 - SigWalkTicks0_25 : 0, T ? T->SigBeats25 - SigWalkBeats0_25 : 0,
		T ? T->SigSubSteps25 - SigWalkSub0_25 : 0, L.X, L.Y, T ? FVector::Dist2D(L, SigWalkEnd25) : -1.f);
}

FString ARDDungeonGenerator::GetPoolState25() const
{
	const ARDNpcPool25* P = RDL25cPool(GetWorld(), false);
	auto Five = [](const int32* V) { return FString::Printf(TEXT("%d,%d,%d,%d,%d"), V[0], V[1], V[2], V[3], V[4]); };
	int32 Idle[5] = { 0, 0, 0, 0, 0 };
	if (P) for (const UActorComponent* C : P->Idle) if (const int32 K = RDL25cKind(C); IsValid(C) && K >= 0) ++Idle[K];
	const int32 Z[5] = { 0, 0, 0, 0, 0 };
	return FString::Printf(TEXT("%d|%s|%s|%s|%s|%s|%s|%d|%d"), CVarRDPool25.GetValueOnGameThread(), *Five(P ? P->Made : Z), *Five(P ? P->Reused : Z), *Five(P ? P->Given : Z),
		*Five(P ? P->Moved : Z), *Five(P ? P->Dropped : Z), *Five(Idle), P ? P->SameMesh : 0, P ? P->CapBodies : 0);
}

void ARDDungeonGenerator::ResetPoolCounts25()
{
	ARDNpcPool25* P = RDL25cPool(GetWorld(), false);
	if (!P) return;
	for (int32 K = 0; K < 5; ++K) P->Made[K] = P->Reused[K] = P->Given[K] = P->Moved[K] = P->Dropped[K] = 0;
	P->SameMesh = 0;
}

TArray<FString> ARDDungeonGenerator::GetPoolLines25() const
{
	TArray<FString> Out;
	if (!Crowd24) return Out;
	for (const FRDCrowdMember24& M : Crowd24->Members)
	{
		const URDNpcMesh25* B = Cast<URDNpcMesh25>(M.Body.Get());
		if (!B || !CrowdLooks24.IsValidIndex(M.Look)) continue;
		const FRDCrowdLook24& L = CrowdLooks24[M.Look];
		const bool bSteady = M.FadeDir == 0 && M.Fade >= 1.f;
		int32 Wrong = 0, Faded = 0, OffPose = 0;
		// (each slot against its look's: the dye where the look swaps it, else the mesh's own)
		auto Check = [&](const USkeletalMeshComponent* C, const USkeletalMesh* Sk, int32 Part)
		{
			if (!C || !Sk) return;
			const TArray<FSkeletalMaterial>& Ms = Sk->GetMaterials();
			for (int32 K = 0; K < C->GetNumMaterials(); ++K)
			{
				const UMaterialInterface* Now = C->GetMaterial(K);
				if (Now && Now->GetName().StartsWith(TEXT("RDFade24"))) ++Faded;
				const UMaterialInterface* Want = Ms.IsValidIndex(K) ? Ms[K].MaterialInterface.Get() : nullptr;
				for (const FRDMatSwap21& Sw : L.Swaps) if (Sw.Part == Part && Sw.Slot == K && Sw.Material) Want = Sw.Material;
				if (Want && Now != Want) ++Wrong;
			}
		};
		Check(B, L.Mesh, -1);
		int32 Parts = 0;
		for (int32 P = 0; P < M.Parts.Num(); ++P)
		{
			const USkeletalMeshComponent* C = M.Parts[P].Get();
			if (!C) continue;
			++Parts;
			if (C->LeaderPoseComponent.Get() != B) ++OffPose;
			Check(C, L.Parts.IsValidIndex(P) ? L.Parts[P].Get() : nullptr, P);
		}
		const UAnimSingleNodeInstance* Si = B->GetSingleNodeInstance();
		const UAnimationAsset* Playing = Si ? Si->GetAnimationAsset() : nullptr;
		const UAnimationAsset* Want = M.Clip == 1 ? L.Walk.Get() : M.Clip == 2 ? L.Talk.Get() : M.Clip == 3 ? L.Clap.Get() : M.Clip == 4 ? L.SackCarry.Get() : M.Clip == 5 ? L.LeadWalk.Get() : L.Idle.Get();
		const bool bClip = M.Clip < 0 || Playing == Want || ((M.Clip == 4 || M.Clip == 5) && Playing == L.Walk.Get()) || (!Want && Playing == L.Idle.Get());
		Out.Add(FString::Printf(TEXT("%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d"), M.Id, B->PoolUses25, bSteady ? 1 : 0, bSteady ? Wrong : 0, Faded, Parts, OffPose,
			bClip ? 1 : 0, B->IsUsingExternalTickRateControl() ? 1 : 0, B->bPooled25 ? 1 : 0, B->IsVisible() ? 1 : 0, B->bFixedOn25 ? 1 : 0, (int32)M.Kind));
	}
	return Out;
}

// ================================================================================================ the rings' record (F25b's empty doomsayer's ring)
void ARDCrowd24::RingStale25(float Now)
{
	// (a member sent to a ring and not standing in it 3 s past its ring's end never arrived: its walk was held. Let go, it frees its place
	// in the ring's count (Gather24 counts every member sent, there or not), and goes on as to a free tile)
	if (CVarRDRingStale25.GetValueOnGameThread() == 0) return;
	for (FRDCrowdMember24& M : Members)
	{
		if (M.Kind != 0 || M.Ring < 0 || M.State == 4 || M.FadeDir < 0 || Now < M.RingUntil + 3.f) continue;
		if (FRDRing25* R = Ring25.Find(M.Ring)) ++R->Stale;
		UE_LOG(LogRDList25c, Log, TEXT("RDRING25 member %d of ring %d let go: not there %.1f s past its ring's end (state %d, goal %d, %d of %d waypoints, %.0f cm from its place, held %.1f s more)"),
			M.Id, M.Ring, Now - M.RingUntil, (int32)M.State, (int32)M.Goal, M.Seg, M.Line.Num(), FVector::Dist2D(M.Pos, M.RingAt), FMath::Max(M.AsideUntil - Now, 0.f));
		M.Ring = -1;
		if (M.Goal == 4) M.Goal = 3;
	}
}

TArray<FString> ARDCrowd24::RingLines25(int32 Tag) const
{
	TArray<FString> Out;
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	const FRDRing25* R = Ring25.Find(Tag);
	const FRDRing25 Z;
	const FRDRing25& Rd = R ? *R : Z;
	Out.Add(FString::Printf(TEXT("ring|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%.1f|%.0f|%.0f|%d|%d"), Tag, Rd.Calls, Rd.Dormant, Rd.Full, Rd.NoneNear, Rd.Sent,
		Rd.Kind, Rd.InRing, Rd.Fading, Rd.Faded, Rd.Watching, Rd.Far, Rd.Stale, Rd.LastAt >= 0.f ? Now - Rd.LastAt : -1.f, Rd.At.X, Rd.At.Y, bDormant ? 1 : 0, Members.Num()));
	// (its members: state (0 walking, 1 browsing, 2 talking, 3 standing, 4 watching), goal, waypoints, distance to its place, seconds to its
	// ring's end, held still for, band, drawn, kind)
	for (const FRDCrowdMember24& M : Members)
		if (M.Ring == Tag)
			Out.Add(FString::Printf(TEXT("member|%d|%d|%d|%d|%d|%.0f|%.1f|%.1f|%d|%d|%d|%.0f|%.0f"), M.Id, (int32)M.State, (int32)M.Goal, M.Seg, M.Line.Num(),
				FVector::Dist2D(M.Pos, M.RingAt), M.RingUntil - Now, FMath::Max(M.AsideUntil - Now, 0.f), (int32)M.Band, M.bHidden ? 0 : 1, (int32)M.Kind, M.Pos.X, M.Pos.Y));
	// (the members at leisure nearest the ring's middle: whom it could have asked)
	TArray<TPair<float, int32>> Near;
	for (int32 I = 0; I < Members.Num(); ++I) Near.Add(TPair<float, int32>((float)FVector::Dist2D(Members[I].Pos, Rd.At), I));
	Near.Sort([](const TPair<float, int32>& A, const TPair<float, int32>& B) { return A.Key < B.Key; });
	for (int32 K = 0; K < Near.Num() && K < 8; ++K)
	{
		const FRDCrowdMember24& M = Members[Near[K].Value];
		Out.Add(FString::Printf(TEXT("near|%d|%.0f|%d|%d|%d|%d|%.2f|%d|%.1f"), M.Id, Near[K].Key, (int32)M.Kind, M.Ring, (int32)M.State, (int32)M.FadeDir, M.Fade, (int32)M.Goal, FMath::Max(M.AsideUntil - Now, 0.f)));
	}
	// (the carts under way: why each is held and since when, how far along, how far from the ring's middle (G25b: the ring's members were held
	// 0.6 s every frame by a cart's way for 70 s))
	for (const FRDShopCart24& C : Carts24)
		if (!C.bDone)
			Out.Add(FString::Printf(TEXT("cart|%d|%s|%.1f|%.0f|%.0f|%.0f"), C.Id, C.Why.IsEmpty() ? TEXT("-") : *C.Why, C.HeldSince >= 0.f ? Now - C.HeldSince : -1.f,
				C.S, C.Len, FVector::Dist2D(C.Pos, Rd.At)));
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetRingLines25(int32 Tag) const
{
	TArray<FString> Out;
	if (const ARDCrowd24* C = Crowd24.Get())
	{
		Out = C->RingLines25(Tag);
		// (the crowd's significance: its mode, interval, the distance it was scored at; -1 when not listed)
		const URDSig25* const* Ep = SigByTarget25.Find(FObjectKey(C));
		const URDSig25* E = Ep ? *Ep : nullptr;
		Out.Add(FString::Printf(TEXT("sig|%d|%.3f|%.0f|%d"), E ? (int32)E->Mode : -1, E ? E->Interval : 0.f, E ? E->Dist : -1.f, E ? E->Steps : -1));
		if (const ARDSquare24* Q = Square24.Get())
		{
			const URDSig25* const* Eq = SigByTarget25.Find(FObjectKey(Q));
			const URDSig25* F = Eq ? *Eq : nullptr;
			Out.Add(FString::Printf(TEXT("sigsquare|%d|%.3f|%.0f|%d"), F ? (int32)F->Mode : -1, F ? F->Interval : 0.f, F ? F->Dist : -1.f, Q->IsActorTickEnabled() ? 1 : 0));
		}
	}
	return Out;
}