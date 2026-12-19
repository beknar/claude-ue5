// The user's list of 2026-12-17 (docs/improvements29.txt; the plan docs/improvements29_plan.md), PR 8: no stutter in a walking line
// (rd.Smooth29; RDList29g.h has the hooks the other files call). The user's picture: a line of townsfolk crossing the square in single file
// some 1.6 m apart, their bodies and limbs smeared by the motion blur. What made it, most to least:
//   - the procession's file (RDList25d.cpp, list 25 PR 4): the leader's distance along his way was the length of the trail he left, a point
//     each time he had walked 20 cm past the last, so it grew in steps of 20 cm; every walker behind kept its 160 cm to the one before by
//     catching up at 110 cm/s and standing, so each stood and walked again about four times a second. A walker's step of the frame under
//     3 cm (75 cm/s at 25 frames a second or more) took its way away, so the next frame played its stand clip, and the frame after started
//     its walk clip again from its first frame (SetFigClip's PlayAnimation): idle and walk in turn, the pose jumping each frame. Now the
//     leader's distance is the trail's and his way since its last point; each walker behind keeps the one before's speed and eases the error
//     of its gap (its speed changing at a bounded rate, never inside the gap); and a walker walks while its distance moves 12 cm/s or more and
//     stands under 4, whatever its step of the frame;
//   - the townsfolk past 15 m (RDList25c.cpp, list 25 PR 3): drawn, they think at an interval of 1/30 to 0.1 s and their steps come with it,
//     so at 30 to 60 frames a second a walker 15 to 40 m off moved every second or third frame and stood between. Their thinking stays at the
//     interval; each step is spread over the interval by the body (drawn between the last place and the new, the actor where the step put it)
//     for those drawn within rd.Smooth29Reach (40 m);
//   - the square's crowd, its life and its figures' actor (the procession's) stepped at an interval while the camera is past 15 m from the
//     square's edge: drawn and within the reach they step every frame now (the same cost as standing in the square, already taken).
// The animation of the walkers was not a cause: within 15 m the budget never skips them, a walker's skipped frames are interpolated
// (RDList26d.cpp), and the square's figures are never skipped. The avoidance (rd.Avoid25) eases its turns and its waits are waits.
// rd.Smooth29 0 puts every rule back as it was.
#include "RD/RDList29g.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDTown.h"
#include "RD/RDCrowd24.h"
#include "RD/RDSquare24.h"
#include "RD/RDList25c.h"
#include "RD/RDList25h.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"
#include "Misc/DelayedAutoRegister.h"
#include "UObject/ObjectKey.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList29g, Log, All);

static TAutoConsoleVariable<int32> CVarRDSmooth29(TEXT("rd.Smooth29"), 1,
	TEXT("The list of 2026-12-17, PR 8: walkers move every frame. 1 (default): the procession's file keeps its leader's speed and an eased gap, the townsfolk drawn within rd.Smooth29Reach have each step spread over their interval, the square's stepped actors step every frame while drawn within the reach; 0: the rules before (the file's 20 cm steps, stepped at the interval)."),
	ECVF_Default);
static TAutoConsoleVariable<float> CVarRDSmooth29Reach(TEXT("rd.Smooth29Reach"), 40.f,
	TEXT("The list of 2026-12-17, PR 8: metres from the camera within which a drawn walker moves every frame (rd.Smooth29)."),
	ECVF_Default);

namespace
{
	/** the procession's walkers: their distances at the frame's start, their eased speeds, their walking flags and measured speeds */
	struct FRDL29gProc
	{
		TArray<float> PrevS, V, SpeedEma;
		TArray<uint8> bWalk;
		float Dt = 0.f;
		uint64 Frame = 0;
	};
	TMap<FObjectKey, FRDL29gProc> GRDL29gProc;

	/** a townsperson whose body is drawn between its steps */
	struct FRDL29gFolk
	{
		TWeakObjectPtr<ARDTownsfolk> F;
		FVector From = FVector::ZeroVector, To = FVector::ZeroVector, Shown = FVector::ZeroVector, BaseRel = FVector::ZeroVector;
		double T0 = 0.0, LastStep = 0.0;
		float Span = 0.05f;
		uint64 Seen = 0;
	};
	TMap<FObjectKey, FRDL29gFolk> GRDL29gFolk;

	float RDL29gReachCm() { return FMath::Max(CVarRDSmooth29Reach.GetValueOnGameThread(), 0.f) * 100.f; }

	FRDL29gProc& RDL29gProcOf(const UObject* Square, int32 N)
	{
		FRDL29gProc& P = GRDL29gProc.FindOrAdd(FObjectKey(Square));
		if (P.PrevS.Num() < N) { P.PrevS.SetNumZeroed(N); P.V.SetNumZeroed(N); P.SpeedEma.SetNumZeroed(N); P.bWalk.SetNumZeroed(N); }
		return P;
	}

	const TCHAR* RDL29gCrowdKind(const FRDCrowdMember24& M)
	{
		switch (M.Kind)
		{
		case 1: return TEXT("shopper"); case 2: return TEXT("porter"); case 3: return TEXT("leader"); case 4: return TEXT("trolley"); case 6: return TEXT("child");
		case RDWanderKind25: return TEXT("wanderer");
		default: return TEXT("crowd");
		}
	}

	/** the generator of a world (the first; found again at most once a second) */
	TWeakObjectPtr<ARDDungeonGenerator> GRDL29gGen;
	double GRDL29gFind = -10.0;
	ARDDungeonGenerator* RDL29gGen(UWorld* W)
	{
		if (ARDDungeonGenerator* G = GRDL29gGen.Get(); G && G->GetWorld() == W) return G;
		const double Now = FPlatformTime::Seconds();
		if (Now - GRDL29gFind < 1.0) return nullptr;
		GRDL29gFind = Now;
		for (TActorIterator<ARDDungeonGenerator> It(W); It; ++It) { GRDL29gGen = *It; return *It; }
		GRDL29gGen.Reset();
		return nullptr;
	}

	/** every frame after the actors' ticks (and their movement): the townsfolk's bodies, the recorder */
	void RDL29gPostTick(UWorld* W, ELevelTick, float Dt)
	{
		if (!W || !W->IsGameWorld()) return;
		if (ARDDungeonGenerator* G = RDL29gGen(W)) G->TickSmooth29(Dt);
	}
}

static FDelayedAutoRegisterHelper GRDL29gRegister(EDelayedRegisterRunPhase::EndOfEngineInit, []()
{
	FWorldDelegates::OnWorldPostActorTick.AddStatic(&RDL29gPostTick);
});

bool RDSmooth29On() { return CVarRDSmooth29.GetValueOnGameThread() != 0; }

bool RDSmooth29Full(float DistCm, bool bOnScreen)
{
	return RDSmooth29On() && bOnScreen && DistCm < RDL29gReachCm();
}

// ================================================================================================ the procession's file
void RDSmooth29ProcBegin(const UObject* Square, const TArray<float>& S, float Dt)
{
	if (!Square) return;
	FRDL29gProc& P = RDL29gProcOf(Square, S.Num());
	for (int32 K = 0; K < S.Num(); ++K) P.PrevS[K] = S[K];
	P.Dt = FMath::Max(Dt, 1e-4f);
	P.Frame = GFrameCounter;
	// (the squares gone: their records with them)
	if (GRDL29gProc.Num() > 4)
		for (auto It = GRDL29gProc.CreateIterator(); It; ++It) if (!It->Key.ResolveObjectPtr()) It.RemoveCurrent();
}

float RDSmooth29LeaderS(float TrailLen, const FVector& TrailLast, const FVector& LeaderPos)
{
	if (!RDSmooth29On()) return TrailLen;
	return TrailLen + FVector::Dist2D(TrailLast, LeaderPos);
}

float RDSmooth29ProcFollow(const UObject* Square, int32 K, float S, float SAhead, float Gap, float Catch, float Dt)
{
	const float Want = SAhead - Gap;
	FRDL29gProc* P = Square ? GRDL29gProc.Find(FObjectKey(Square)) : nullptr;
	if (!P || !P->PrevS.IsValidIndex(K) || K < 1 || Dt <= 0.f)
		return Want > S ? FMath::Min(S + Catch * Dt, Want) : S;           // (the rule before)
	// (the one ahead's speed this frame (it was stepped before this one), eased over a few frames: a frame's time varies)
	const float VAhead = FMath::Max((SAhead - P->PrevS[K - 1]) / Dt, 0.f);
	float& V = P->V[K];
	// (the speed it wants: the one ahead's, and the gap's error made up at 1.5 per second; at most the catch-up speed)
	const float Err = Want - S;
	const float Target = FMath::Clamp(VAhead + 1.5f * Err, 0.f, Catch);
	// (its speed changes at a bounded rate: 150 cm/s each second up, 300 down)
	V = Target > V ? FMath::Min(V + 150.f * Dt, Target) : FMath::Max(V - 300.f * Dt, Target);
	// (a few centimetres short with nothing ahead moving: it stands there)
	if (Err < 3.f && VAhead < 4.f && V < 8.f) { V = 0.f; return Err > 0.f ? Want : S; }
	float N = S + V * Dt;
	if (N > Want) { N = FMath::Max(Want, S); V = FMath::Min(V, (N - S) / Dt); }
	return N;
}

void RDSmooth29ProcHeld(const UObject* Square, int32 K)
{
	if (FRDL29gProc* P = Square ? GRDL29gProc.Find(FObjectKey(Square)) : nullptr; P && P->V.IsValidIndex(K)) P->V[K] = 0.f;
}

bool RDSmooth29ProcWalking(const UObject* Square, int32 K, float S, float Dt, float& OutV)
{
	OutV = 0.f;
	FRDL29gProc* P = Square ? GRDL29gProc.Find(FObjectKey(Square)) : nullptr;
	if (!P || !P->PrevS.IsValidIndex(K) || Dt <= 0.f) return false;
	const float Sp = FMath::Abs(S - P->PrevS[K]) / Dt;
	float& E = P->SpeedEma[K];
	E = FMath::Lerp(E, Sp, FMath::Min(1.f, Dt * 10.f));
	uint8& W = P->bWalk[K];
	if (W) { if (E < 4.f && Sp < 4.f) W = 0; }
	else if (E >= 12.f || Sp >= 30.f) W = 1;
	OutV = FMath::Max(E, Sp);
	return W != 0;
}

// ================================================================================================ the townsfolk's bodies and the recorder
void ARDDungeonGenerator::TickSmooth29(float Dt)
{
	UWorld* W = GetWorld();
	if (!W || !W->IsGameWorld()) return;
	const double Now = W->GetTimeSeconds();
	const bool bOn = RDSmooth29On();
	const float Reach = RDL29gReachCm();
	const float Fd = FMath::Max(Dt, 1e-3f);
	const uint64 Frame = GFrameCounter;
	Smooth29Now = 0;
	if (bOn)
		for (ARDTownsfolk* F : TownPeople)
		{
			if (!IsValid(F) || F->IsActorBeingDestroyed()) continue;
			USkeletalMeshComponent* B = F->Body;
			USceneComponent* Root = F->GetRootComponent();
			if (!B || !Root || B->GetAttachParent() != Root) continue;
			// (thinking at an interval (the manager's mode 1), drawn, within the reach, up and alive)
			bool bWant = F->bSig25 && F->IsActorTickEnabled() && !F->bInBed && !F->bSleeping && !F->bWildDead14;
			float Interval = 0.f;
			if (bWant)
			{
				URDSig25* const* Ep = SigByTarget25.Find(FObjectKey(F));
				const URDSig25* E = Ep ? *Ep : nullptr;
				bWant = E && E->Mode == 1 && E->bOnScreen && E->Dist < Reach;
				if (bWant) Interval = E->Interval;
			}
			const FObjectKey Key(F);
			FRDL29gFolk* St = GRDL29gFolk.Find(Key);
			const FVector Loc = F->GetActorLocation();
			if (!bWant) continue;                                    // (an entry not seen this frame is put back below)
			if (!St)
			{
				if (!F->IsWalking()) continue;
				St = &GRDL29gFolk.Add(Key);
				St->F = F; St->BaseRel = B->GetRelativeLocation();
				St->From = St->To = St->Shown = Loc; St->T0 = St->LastStep = Now; St->Span = FMath::Max(Interval, Fd);
				++Smooth29Ever;
			}
			St->Seen = Frame;
			// (a new step: from where the body is drawn to where the step put the actor, over the time its steps come at)
			if (FVector::DistSquared(Loc, St->To) > 0.01f)
			{
				const float Gap = (float)(Now - St->LastStep);
				St->Span = FMath::Clamp(Gap, Fd, FMath::Max(Interval * 1.5f, Fd));
				St->From = St->Shown; St->To = Loc; St->T0 = Now; St->LastStep = Now;
				if (FVector::Dist(St->From, St->To) > 150.f) { St->From = St->To; ++Smooth29Snaps; }          // (put somewhere: no slide)
			}
			// (this frame's share of the step: the step's own frame already shows one frame of it, so no frame stands)
			const float A = FMath::Clamp((float)(Now - St->T0 + Fd) / FMath::Max(St->Span, 1e-3f), 0.f, 1.f);
			St->Shown = FMath::Lerp(St->From, St->To, A);
			if (!F->IsWalking() && A >= 1.f)
			{
				B->SetRelativeLocation(St->BaseRel);
				GRDL29gFolk.Remove(Key);
				continue;
			}
			B->SetWorldLocation(Root->GetComponentTransform().TransformPosition(St->BaseRel) + (St->Shown - Loc));
			++Smooth29Now;
		}
	// ---- the bodies no longer smoothed (out of the reach, stopped, the switch off, gone): put back on their actors
	for (auto It = GRDL29gFolk.CreateIterator(); It; ++It)
	{
		if (It->Value.Seen == Frame) continue;
		if (ARDTownsfolk* F = It->Value.F.Get(); IsValid(F) && F->Body && F->Body->GetAttachParent() == F->GetRootComponent())
			F->Body->SetRelativeLocation(It->Value.BaseRel);
		It.RemoveCurrent();
	}
	// ---- the recorder (tests): every drawn walker within its radius, a line each, every frame
	if (bWalkers29)
	{
		if (WalkerFrames29.Num() < 400000)
		{
			const FString Pre = FString::Printf(TEXT("%d|%.4f|%.4f|"), WalkerFrameN29, Now, Dt);
			GatherWalkers29(WalkersR29, WalkerFrames29, Pre);
		}
		++WalkerFrameN29;
	}
}

void ARDDungeonGenerator::GatherWalkers29(float RadiusCm, TArray<FString>& Out, const FString& Prefix) const
{
	const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC || !PC->PlayerCameraManager) return;
	const FVector Cam = PC->PlayerCameraManager->GetCameraLocation();
	const FVector Fwd = PC->PlayerCameraManager->GetCameraRotation().Vector();
	const float Cos = FMath::Cos(FMath::DegreesToRadians(FMath::Clamp(PC->PlayerCameraManager->GetFOVAngle() * 0.5f + 5.f, 10.f, 89.f)));
	const float R2 = RadiusCm * RadiusCm;
	auto InView = [&](const USceneComponent* B, FVector& At) -> bool
	{
		if (!B || !B->IsVisible() || B->bHiddenInGame) return false;
		At = B->GetComponentLocation();
		const FVector D = At + FVector(0.f, 0.f, 90.f) - Cam;
		if (D.SizeSquared() > R2) return false;
		return FVector::DotProduct(D.GetSafeNormal(), Fwd) >= Cos;
	};
	auto Line = [&](const FString& Id, const TCHAR* Kind, const FVector& At, int32 Mode, float I)
	{
		Out.Add(FString::Printf(TEXT("%s%s|%s|%.1f|%.1f|%.1f|%d|%.3f"), *Prefix, *Id, Kind, At.X, At.Y, At.Z, Mode, I));
	};
	FVector At;
	for (const ARDTownsfolk* F : TownPeople)
	{
		if (!IsValid(F) || !InView(F->GetBody(), At)) continue;
		int32 Mode = -1; float I = 0.f;
		if (URDSig25* const* Ep = SigByTarget25.Find(FObjectKey(F)); Ep && *Ep) { Mode = (*Ep)->Mode; I = (*Ep)->Interval; }
		Line(FString::Printf(TEXT("folk:%s"), *F->GetName()), F->bWork24 ? TEXT("worker") : (F->bPave22 ? TEXT("pedestrian") : TEXT("folk")), At, Mode, I);
	}
	const URDSig25* const* CrE = Crowd24 ? SigByTarget25.Find(FObjectKey(Crowd24.Get())) : nullptr;
	if (Crowd24)
		for (const FRDCrowdMember24& M : Crowd24->Members)
		{
			if (M.bInst || !InView(M.Body.Get(), At)) continue;
			Line(FString::Printf(TEXT("crowd:%d"), M.Id), RDL29gCrowdKind(M), At, CrE && *CrE ? (*CrE)->Mode : -1, CrE && *CrE ? (*CrE)->Interval : 0.f);
		}
	if (Square24)
	{
		TSet<int32> Proc;
		for (const FRDSqEvent24& E : Square24->Events) if (E.Kind == TEXT("procession") && E.End < 0.f) Proc.Append(E.Figs);
		const URDSig25* const* SqE = SigByTarget25.Find(FObjectKey(Square24.Get()));
		for (int32 I = 0; I < Square24->Figs.Num(); ++I)
		{
			const FRDSqFig24& F = Square24->Figs[I];
			if (F.bDone || F.Animal >= 0 || !InView(F.Body.Get(), At)) continue;
			Line(FString::Printf(TEXT("fig:%d"), F.Id), Proc.Contains(I) ? TEXT("procession") : TEXT("figure"), At, SqE && *SqE ? (*SqE)->Mode : -1, SqE && *SqE ? (*SqE)->Interval : 0.f);
		}
	}
}

void ARDDungeonGenerator::ArmWalkers29(bool bOn, float RadiusM)
{
	bWalkers29 = bOn;
	if (bOn) { WalkerFrames29.Reset(); WalkerFrameN29 = 0; WalkersR29 = FMath::Max(RadiusM, 1.f) * 100.f; }
	UE_LOG(LogRDList29g, Log, TEXT("RDSMOOTH29 recorder %s (%.0f m, rd.Smooth29 %d)"), bOn ? TEXT("on") : TEXT("off"), WalkersR29 / 100.f, CVarRDSmooth29.GetValueOnGameThread());
}

TArray<FString> ARDDungeonGenerator::GetWalkerFrames29() const
{
	return WalkerFrames29;
}

TArray<FString> ARDDungeonGenerator::GetWalkers29(float RadiusM) const
{
	TArray<FString> Out;
	GatherWalkers29(FMath::Max(RadiusM, 1.f) * 100.f, Out, FString());
	return Out;
}

FString ARDDungeonGenerator::GetSmooth29State() const
{
	return FString::Printf(TEXT("%d|%.1f|%d|%d|%d|%d|%d|%d|%d"), CVarRDSmooth29.GetValueOnGameThread(), RDL29gReachCm() / 100.f, Smooth29Now, Smooth29Ever,
		Smooth29Snaps, bWalkers29 ? 1 : 0, WalkerFrameN29, WalkerFrames29.Num(), GRDL29gProc.Num());
}
