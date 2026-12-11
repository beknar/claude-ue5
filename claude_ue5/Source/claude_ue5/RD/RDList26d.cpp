// The user's list of 2026-12-09 (docs/improvements26.txt; the plan docs/improvements26_plan.md), PR 4: far people walk (see RDList26d.h).
// The rule lives in the crowd's own passes (ARDCrowd24: the band pass ranks the walkers past 45 m, a frame holds a walker beyond the cap
// and places a walking pre-posed copy every frame) and in the budget's pass (RDList25b.cpp: a walker's significance and interpolation);
// this file holds those parts, the switches and the probe the test reads.
#include "RD/RDList26d.h"
#include "RD/RDCrowd24.h"
#include "RD/RDList25b.h"
#include "RD/RDList25h.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDTown.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "SkeletalMeshComponentBudgeted.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList26d, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDFarWalk26(TEXT("rd.FarWalk26"), 1, TEXT("A walking NPC keeps its animation in every band it is drawn in, past 45 m the nearest rd.FarWalkers26 skinned and the rest on screen held still (1), or the crowd's bands of list 24 (0: frozen bodies moved along their lines)"));
	// (a26e: 24 skinned walkers past 45 m cost 9.5 ms of the editor's render at Brokenspire's far stand and 28 ms at Heaven's: 12)
	TAutoConsoleVariable<int32> CVarRDFarWalkers26(TEXT("rd.FarWalkers26"), 12, TEXT("How many walkers past 45 m on screen stay skinned and animated (the nearest first, those animated already kept ahead by 10 m); the others hold still until they are among them"));
	TAutoConsoleVariable<float> CVarRDFarWalkSig26(TEXT("rd.FarWalkSig26"), 0.1f, TEXT("The least budget significance of a walking NPC body (the distance's own, 0.02 at 80 m, below it)"));
	TAutoConsoleVariable<float> CVarRDFarWalkRate26(TEXT("rd.FarWalkRate26"), 0.1f, TEXT("A far walker's animation interval (s) where the budget does not drive its body (rd.AnimBudget25 0)"));
	TAutoConsoleVariable<float> CVarRDFarWalkGap26(TEXT("rd.FarWalkGap26"), 0.3f, TEXT("The longest a walker's animation may stand between updates (s): while the budget's slowest rate (a.Budget.MaxTickRate frames) is longer at the frame rate now, walking bodies are never skipped (0: the budget alone)"));

	/** the frame time, smoothed, and whether the walkers are never skipped now (on past rd.FarWalkGap26, off below 0.8 of it) */
	float GRDL26dDt = 1.f / 30.f;
	uint64 GRDL26dDtFrame = 0;
	bool GRDL26dGapNever = false;

	int32 RDL26dCVarInt(const TCHAR* Name, int32 Def)
	{
		const IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(Name);
		return V ? V->GetInt() : Def;
	}

	/** a body's speed from its place at the budget's last pass (four times a second): the townsfolk move by their own steps, not a velocity */
	struct FRDL26dSeen { FVector At = FVector::ZeroVector; double T = -1.0; bool bWalk = false; };
	TMap<TObjectKey<URDNpcMesh25>, FRDL26dSeen> GRDL26dSeen;

	// ---- the probe
	enum ERDL26dKind : uint8 { RDL26dKCrowd = 0, RDL26dKInst, RDL26dKShopper, RDL26dKPorter, RDL26dKLeader, RDL26dKTrolley, RDL26dKChild, RDL26dKWanderer, RDL26dKFolk, RDL26dKHorse, RDL26dKNum };
	const TCHAR* RDL26dKindName[RDL26dKNum] = { TEXT("crowd"), TEXT("inst"), TEXT("shopper"), TEXT("porter"), TEXT("leader"), TEXT("trolley"), TEXT("child"), TEXT("wanderer"), TEXT("folk"), TEXT("horse") };

	struct FRDL26dBody
	{
		TWeakObjectPtr<USkeletalMeshComponent> C;
		uint8 Kind = RDL26dKCrowd;
		TArray<FVector> Prev;
		double WinT0 = -1.0; FVector WinAt = FVector::ZeroVector;
		int32 WinFrames = 0, WinDrawn = 0, WinHeld = 0, WinOwn = 0, WinStopped = 0; float WinBones = 0.f; double PrevT = 0.0;
		/** (q26b: its clip's time last frame and how far it advanced in the window, in seconds of the clip) */
		float PrevClipT = -1.f, WinClipAdv = 0.f;
		/** (t26: the frames its tick function was on when read) */
		int32 WinTickOn = 0;
		bool bSeen = false;
	};
	struct FRDL26dTally { TSet<FString> Bodies; int32 Windows = 0, Moving = 0, FarMoving = 0, Glides = 0, Held = 0; };

	bool GRDL26dArmed = false;
	int32 GRDL26dFrames = 0;
	double GRDL26dT0 = 0.0, GRDL26dTLast = 0.0;
	TMap<FString, FRDL26dBody> GRDL26dBodies;
	FRDL26dTally GRDL26dTally[RDL26dKNum];
	TArray<FString> GRDL26dGlides;
	int32 GRDL26dGlideN = 0;

	/** drawn on screen within the last frames (the render thread stamps a frame or two behind the game) */
	bool RDL26dDrawn(const USkeletalMeshComponent* C, float Now, float Within)
	{
		if (!C || !C->IsVisible()) return false;
		if (C->GetLastRenderTimeOnScreen() >= Now - Within) return true;
		for (USceneComponent* K : C->GetAttachChildren())
			if (const USkeletalMeshComponent* S = Cast<USkeletalMeshComponent>(K); S && S->LeaderPoseComponent.Get() == C && S->GetLastRenderTimeOnScreen() >= Now - Within) return true;
		return false;
	}

	/** the largest movement of any bone in the body's own frame since the last frame it was read (cm; 0 the first time) */
	float RDL26dBoneMove(FRDL26dBody& B, const USkeletalMeshComponent* C)
	{
		if (!C) { B.Prev.Reset(); return 0.f; }
		const TArray<FTransform>& Cs = C->GetComponentSpaceTransforms();
		float Most = 0.f;
		const bool bSame = B.Prev.Num() == Cs.Num();
		if (!bSame) B.Prev.SetNum(Cs.Num());
		for (int32 I = 0; I < Cs.Num(); ++I)
		{
			const FVector P = Cs[I].GetLocation();
			if (bSame) Most = FMath::Max(Most, (float)FVector::Dist(P, B.Prev[I]));
			B.Prev[I] = P;
		}
		return Most;
	}

	/** the budgeted skeletal meshes among a component's tick prerequisites */
	int32 RDL26dBudgetedPrereqs(const USkeletalMeshComponent* C)
	{
		if (!C) return -1;
		int32 N = 0;
		for (const FTickPrerequisite& P : const_cast<USkeletalMeshComponent*>(C)->PrimaryComponentTick.GetPrerequisites())
			if (Cast<USkeletalMeshComponentBudgeted>(P.PrerequisiteObject.Get())) ++N;
		return N;
	}

	/** one body's frame: its window closed once a second of game time has passed */
	void RDL26dFrame(const FString& Key, uint8 Kind, USkeletalMeshComponent* C, const FVector& At, bool bDrawn, bool bHeld, float Dist, double Now,
		const FRDCrowdMember24* M)
	{
		FRDL26dBody& B = GRDL26dBodies.FindOrAdd(Key);
		B.bSeen = true;
		if (B.C.Get() != C || B.Kind != Kind) { B.C = C; B.Kind = Kind; B.Prev.Reset(); B.WinT0 = -1.0; B.PrevClipT = -1.f; }
		const float Bones = Kind == RDL26dKInst ? 0.f : RDL26dBoneMove(B, C);
		if (B.WinT0 < 0.0) { B.WinT0 = Now; B.WinAt = At; B.WinFrames = B.WinDrawn = B.WinHeld = B.WinOwn = B.WinStopped = B.WinTickOn = 0; B.WinBones = B.WinClipAdv = 0.f; B.PrevT = Now; return; }
		++B.WinFrames; if (bDrawn) ++B.WinDrawn; if (bHeld) ++B.WinHeld;
		// (g26g: the body's own mesh drawn, apart from its parts: the allocator and the pose's tick ask that alone)
		if (C && C->IsVisible() && C->GetLastRenderTimeOnScreen() >= (float)Now - FMath::Max(0.1f, (float)(Now - B.PrevT) * 3.5f)) ++B.WinOwn;
		B.PrevT = Now;
		// (q26b: Heaven's and Brokenspire's last gliders played their walk at rate 1, ticked every frame by the budget, drawn, and no bone
		// moved: the clip's own time is read, so a run tells a clip that stood still from a pose that was not refreshed)
		if (UAnimSingleNodeInstance* Si = C ? C->GetSingleNodeInstance() : nullptr)
		{
			const float Ct = Si->GetCurrentTime(), Len = Si->GetLength();
			if (B.PrevClipT >= 0.f) { float Dc = Ct - B.PrevClipT; if (Dc < 0.f && Len > 0.f) Dc += Len; B.WinClipAdv += Dc; }
			B.PrevClipT = Ct;
			if (!Si->IsPlaying()) ++B.WinStopped;
		}
		if (C && C->IsComponentTickEnabled()) ++B.WinTickOn;
		B.WinBones += Bones;
		if (Now - B.WinT0 < 1.0) return;
		const float Moved = (float)FVector::Dist2D(At, B.WinAt);
		FRDL26dTally& T = GRDL26dTally[Kind];
		T.Bodies.Add(Key);
		// (a window counts when the body was drawn in three frames or more and three quarters of them)
		if (B.WinDrawn >= 3 && B.WinDrawn * 4 >= B.WinFrames * 3)
		{
			++T.Windows;
			if (B.WinHeld > 0) ++T.Held;
			if (Moved > 30.f) { ++T.Moving; if (Dist > 3000.f) ++T.FarMoving; }
			if (Moved > 30.f && B.WinBones < 2.f)
			{
				++T.Glides; ++GRDL26dGlideN;
				if (GRDL26dGlides.Num() < 60)
				{
					const USkeletalMeshComponent* Sc = C;
					const UAnimSingleNodeInstance* Si = Sc ? Sc->GetSingleNodeInstance() : nullptr;
					const UAnimationAsset* Clip = Si ? Si->GetAnimationAsset() : nullptr;
					GRDL26dGlides.Add(FString::Printf(TEXT("glide|%s|%s|%.1f|%.0f|%.2f|%.0f|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%s|%.2f|%d|%d|%d|%.2f|%d|%d|%d|%d"), *Key, RDL26dKindName[Kind], Now - GRDL26dT0, Moved, B.WinBones, Dist,
						M ? (int32)M->Band : -1, M ? (int32)M->State : -1, M ? (int32)M->FarRule26 : -1, M && M->bFarAnimOn26 ? 1 : 0,
						Sc && Sc->IsComponentTickEnabled() ? 1 : 0, Sc && Sc->bPauseAnims ? 1 : 0, B.WinDrawn, B.WinFrames, B.WinOwn,
						Sc ? (int32)Sc->VisibilityBasedAnimTickOption : -1,
						// (n26c's Heaven gliders: animated, ticking, drawn, posed every frame by rule, no bone moved: the clip, its rate, the forced
						// level of detail and whether the budget drives it at which rate, so the next run names it)
						Clip ? *Clip->GetName() : TEXT("-"), Si ? Si->GetPlayRate() : -1.f, Sc ? Sc->GetForcedLOD() : -1,
						Sc && Sc->IsUsingExternalTickRateControl() ? 1 : 0, Sc ? (int32)Sc->GetExternalTickRate() : -1,
						B.WinClipAdv, B.WinStopped, Sc ? Sc->GetNumComponentSpaceTransforms() : -1, B.WinTickOn,
						// (t26: the budgeted skeletal meshes it waits on: the allocator ticks a body at its root prerequisite's rate, not its own)
						RDL26dBudgetedPrereqs(Sc)));
				}
			}
		}
		B.WinT0 = Now; B.WinAt = At; B.WinFrames = B.WinDrawn = B.WinHeld = B.WinOwn = B.WinStopped = B.WinTickOn = 0; B.WinBones = B.WinClipAdv = 0.f;
	}

	uint8 RDL26dMemberKind(const FRDCrowdMember24& M)
	{
		if (M.bInst) return RDL26dKInst;
		switch (M.Kind)
		{
		case 1: return RDL26dKShopper; case 2: return RDL26dKPorter; case 3: return RDL26dKLeader; case 4: return RDL26dKTrolley; case 6: return RDL26dKChild;
		case RDWanderKind25: return RDL26dKWanderer;
		default: return RDL26dKCrowd;
		}
	}
}

bool RDFarWalk26On() { return CVarRDFarWalk26.GetValueOnGameThread() != 0; }

bool RDL26dWalking(const FRDCrowdMember24& M)
{
	return (M.State == 0 && M.Line.Num() >= 2 && (M.FadeDir >= 0 || M.Kind != 0)) || M.State == 6;
}

bool RDL26dMovedAside(const FRDCrowdMember24& M, float Now)
{
	// (g26g: or pushed by a cart whatever it was doing: the cart moved held walkers (state 0) and they slid)
	return (M.State != 0 && M.State != 6 && Now < M.AsideUntil) || Now < M.FarMovedUntil26;
}

bool RDL26dWalkerSig(const URDNpcMesh25* C, float& InOutSig, bool& bInOutNever)
{
	if (!C || !RDFarWalk26On()) return false;
	bool bWalk = C->bWalk26;
	// (a body not the crowd's (the townsfolk, the workers): walking when its place moved 20 cm a second or more since the last pass)
	if (!C->GetOwner() || !C->GetOwner()->IsA<ARDCrowd24>())
	{
		const UWorld* W = C->GetWorld();
		const double Now = W ? W->GetTimeSeconds() : 0.0;
		FRDL26dSeen& S = GRDL26dSeen.FindOrAdd(TObjectKey<URDNpcMesh25>(C));
		const FVector At = C->GetComponentLocation();
		if (S.T >= 0.0 && Now - S.T > 0.05) S.bWalk = FVector::Dist2D(At, S.At) / (Now - S.T) > 20.0;
		if (S.T < 0.0 || Now - S.T > 0.05) { S.At = At; S.T = Now; }
		bWalk = S.bWalk;
		if (GRDL26dSeen.Num() > 4000) GRDL26dSeen.Reset();          // (bodies gone with their towns: forgotten now and then)
	}
	if (!bWalk) return false;
	InOutSig = FMath::Max(InOutSig, FMath::Clamp(CVarRDFarWalkSig26.GetValueOnGameThread(), 0.f, 1.f));
	// (a26e: the force-interpolate flag is the allocator's "never throttle", and only its first a.Budget.MaxInterpolatedComponents (16) of
	// those are interpolated; the rest of the far walkers, the least significant (the wanderers down the streets), fell to the throttled
	// bucket, updated once in up to a.Budget.MaxTickRate (10) frames: at the editor's 6.6 frames a second, a second and a half with no new
	// pose, and 15 of 19 gliders were wanderers. While that slowest rate is longer than rd.FarWalkGap26 at the frame rate now, a walking body
	// is never skipped (its lowest level of detail, capped in number past 45 m); at 33 frames a second and more the budget decides)
	if (const UWorld* W = C->GetWorld(); W && GFrameCounter != GRDL26dDtFrame)
	{
		GRDL26dDtFrame = GFrameCounter;
		GRDL26dDt = FMath::Lerp(GRDL26dDt, FMath::Clamp(W->GetDeltaSeconds(), 0.001f, 1.f), 0.3f);
		const float Gap = FMath::Max(CVarRDFarWalkGap26.GetValueOnGameThread(), 0.f);
		const float Slowest = GRDL26dDt * (float)FMath::Max(RDL26dCVarInt(TEXT("a.Budget.MaxTickRate"), 10), 1);
		GRDL26dGapNever = Gap > 0.f && (GRDL26dGapNever ? Slowest > Gap * 0.8f : Slowest > Gap);
	}
	if (GRDL26dGapNever) bInOutNever = true;
	return true;
}

// ================================================================================================ the crowd's side
bool ARDCrowd24::FarWalkHold26(FRDCrowdMember24& M)
{
	if (!RDFarWalk26On()) return false;
	if (M.FarRule26 == 2) return true;          // (on screen past 45 m beyond the cap: it stands until it is among the nearest)
	if (M.FarRule26 != 0) return false;
	// (it began walking since the last band pass)
	if (M.Band < 2 || M.Band > 3) return false;
	if (M.bHidden && !M.bInst) return false;    // (not drawn: it walks on)
	// (past 45 m it waits for the band pass, a quarter second at most: the cap is the pass's (a26e: one animated here at once went past it))
	if (M.Band == 3) return true;
	M.FarRule26 = 1;
	ApplyBand(M, M.Band);
	if (M.Kind != 0) ShopBand24(M);
	return false;
}

void ARDCrowd24::FarWalkPass26()
{
	const bool bOn = RDFarWalk26On();
	const int32 Cap = FMath::Max(CVarRDFarWalkers26.GetValueOnGameThread(), 0);
	const bool bCullOn = RDL26dCVarInt(TEXT("rd.CrowdCull24"), 1) != 0;
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	TArray<uint8> Rules; Rules.SetNumZeroed(Members.Num());
	TArray<TPair<float, int32>> Cand;
	for (int32 I = 0; I < Members.Num(); ++I)
	{
		FRDCrowdMember24& M = Members[I];
		// (a26e: one moved aside by a cart or a step aside while standing moves too: animated, never held (the cart moves it whatever its rule))
		const bool bAside = RDL26dMovedAside(M, Now);
		const bool bWalk = bOn && M.Band <= 3 && (RDL26dWalking(M) || bAside);
		if (URDNpcMesh25* N = Cast<URDNpcMesh25>(M.Body.Get())) N->bWalk26 = bWalk;
		if (!bWalk) continue;
		// (n26c: walkers beyond the cap given "walking on unseen" (3) while the renderer drew their own mesh in 10 frames of 10 and they slid
		// 2.3 m a second, 49 m off: what counts as seen is the cone test or the renderer having drawn it now; a drawn one is held, never slid; in band 2 too, where it
		// decides whether its pose ticks while its body is hidden (q26b's m185: band 2, drawn, its pose ticked only when rendered))
		if (!M.bOnScreen && M.Body && M.Body->IsVisible() && M.Body->GetLastRenderTimeOnScreen() >= Now - 0.3f) M.bOnScreen = true;
		if (M.Band <= 2 || M.Kind == 6 || bAside) { Rules[I] = 1; continue; }
		if (bCullOn && M.bBlocked) { Rules[I] = 3; continue; }          // (behind a building: not drawn)
		// (a26e: kept ahead 10 m once animated: ranked by distance alone, walkers crossing each other's distance swapped between animated and
		// held from pass to pass, and a body held part of a second and moved the rest read as a glider)
		Cand.Add(TPair<float, int32>((M.bOnScreen ? 0.f : 1.0e7f) + M.Dist - (M.FarRule26 == 1 ? 1000.f : 0.f), I));
	}
	Cand.Sort([](const TPair<float, int32>& A, const TPair<float, int32>& B) { return A.Key < B.Key; });
	for (int32 K = 0; K < Cand.Num(); ++K)
	{
		const int32 I = Cand[K].Value;
		Rules[I] = K < Cap ? 1 : Members[I].bOnScreen ? 2 : 3;
	}
	for (int32 I = 0; I < Members.Num(); ++I)
	{
		FRDCrowdMember24& M = Members[I];
		M.FarRule26 = Rules[I];
		// (pushed and let go: the clip it had before the push, unless its own rule has since given it another)
		if (M.PushClip26 >= 0 && Now >= M.FarMovedUntil26)
		{
			if (M.State != 0 && M.State != 6 && M.Clip == (int8)WalkClip24(M)) SetClip(M, M.PushClip26);
			M.PushClip26 = -1;
		}
		if (M.Band > 3) M.bFarAnimOn26 = false;
		else
		{
			const bool bWant = M.FarRule26 == 1 && M.Band >= 2;
			if (bWant != M.bFarAnimOn26)
			{
				ApplyBand(M, M.Band);
				if (M.Kind != 0) ShopBand24(M);
			}
		}
		// (g26g: far walkers animated, ticking and drawn whose legs did not move: the allocator and OnlyTickPoseWhenRendered ask whether the
		// body's own mesh was drawn, and past 30 m a body hidden behind a stand or a parked car with its head, hat or hair (its parts, which
		// follow its pose) drawn over it is not; its pose stood still while the parts moved on. A far walker on screen ticks its pose whatever
		// hides its body; one off screen or behind a building as before)
		if (M.Body)
		{
			const bool bAlways = bOn && M.bFarAnimOn26 && M.bOnScreen && !M.bHidden && !M.bBlocked;
			if (bAlways != M.bTickAlways26)
			{
				M.bTickAlways26 = bAlways;
				M.Body->VisibilityBasedAnimTickOption = bAlways ? EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones : EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
			}
		}
	}
}

void ARDCrowd24::FarWalkMoved26(FRDCrowdMember24& M, float Now)
{
	if (!RDFarWalk26On()) return;
	M.FarMovedUntil26 = Now + 0.8f;
	// (its walk while it is pushed: standing in its idle and slid 2.4 m a second it read as a glider (g26g's m81))
	const uint8 W = WalkClip24(M);
	if (M.Kind != 6 && M.Clip != (int8)W) { if (M.PushClip26 < 0) M.PushClip26 = M.Clip; SetClip(M, (int8)W); }
	// (in a far band animated now, outside the cap (RDL26dMovedAside), not at the next band pass: g26g's held walkers slid until it came)
	if (M.Band >= 2 && M.Band <= 3 && M.FarRule26 != 1 && !(M.bHidden && !M.bInst))
	{
		M.FarRule26 = 1;
		ApplyBand(M, M.Band);
		if (M.Kind != 0) ShopBand24(M);
	}
}

void ARDCrowd24::FarInstFrame26()
{
	if (!RDFarWalk26On()) return;
	const ARDDungeonGenerator* G = Gen.Get();
	if (!G) return;
	TSet<UInstancedStaticMeshComponent*> Touched;
	for (const FRDCrowdMember24& M : Members)
	{
		if (!M.bInst || M.State != 0 || M.FarRule26 == 2 || !Isms.IsValidIndex(M.InstIsm26) || !G->CrowdLooks24.IsValidIndex(M.Look)) continue;
		UInstancedStaticMeshComponent* I = Isms[M.InstIsm26];
		if (!I || M.InstIx26 < 0 || M.InstIx26 >= I->GetInstanceCount()) continue;
		const FRDCrowdLook24& L = G->CrowdLooks24[M.Look];
		I->UpdateInstanceTransform(M.InstIx26, FTransform(FRotator(0.f, M.Yaw + L.MeshYaw, 0.f), M.Pos + FVector(0, 0, L.MeshZ), FVector(L.Scale)), true, false, true);
		Touched.Add(I);
	}
	for (UInstancedStaticMeshComponent* I : Touched) I->MarkRenderStateDirty();
}

void ARDCrowd24::TrackClip26()
{
	// (y26d: the crowd's step comes from the generator's tick (TickCrowd24 through SigStepDt25), once a frame at most: w26's "three steps a
	// frame" was wrong and this guard changes nothing. w26d's 5 of 16 for every near body alike was the camera's move: the record reached back
	// to before it, when those bodies stood in the middle band. The record starts again when a body's band changes)
	if (GFrameCounter == TrackFrame26) return;
	TrackFrame26 = GFrameCounter;
	for (FRDCrowdMember24& M : Members)
	{
		UAnimSingleNodeInstance* Si = M.Body ? M.Body->GetSingleNodeInstance() : nullptr;
		if (!Si || M.bHidden || M.Band > 3 || M.Band != M.AdvBand26) { M.AdvN26 = 0; M.AdvBits26 = 0; M.PrevClipT26 = -1.f; M.AdvBand26 = M.Band; if (!Si || M.bHidden || M.Band > 3) continue; }
		const float Ct = Si->GetCurrentTime();
		if (M.PrevClipT26 >= 0.f)
		{
			M.AdvBits26 = (M.AdvBits26 << 1) | (FMath::Abs(Ct - M.PrevClipT26) > 1.0e-5f ? 1u : 0u);
			M.AdvN26 = (uint8)FMath::Min<int32>(M.AdvN26 + 1, 32);
		}
		M.PrevClipT26 = Ct;
	}
}

float ARDCrowd24::FarWalkRate26() { return FMath::Max(CVarRDFarWalkRate26.GetValueOnGameThread(), 0.f); }

// ================================================================================================ the probe
void RDL26dProbe(ARDDungeonGenerator* G, float Dt)
{
	if (!GRDL26dArmed || !G) return;
	UWorld* W = G->GetWorld();
	if (!W) return;
	const double Now = W->GetTimeSeconds();
	const float NowF = (float)Now;
	const float Within = FMath::Max(0.1f, Dt * 3.5f);
	const APlayerController* PC = UGameplayStatics::GetPlayerController(G, 0);
	const FVector Cam = PC && PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector;
	++GRDL26dFrames; GRDL26dTLast = Now;
	for (TPair<FString, FRDL26dBody>& P : GRDL26dBodies) P.Value.bSeen = false;
	// ---- the square's crowd: its members of every kind (the wanderers among them), their led horses
	if (ARDCrowd24* Cw = G->Crowd24.Get())
	{
		for (const FRDCrowdMember24& M : Cw->Members)
		{
			if (M.FadeDir != 0 || M.Band > 3 || !M.Body) continue;
			const uint8 K = RDL26dMemberKind(M);
			const FString Key = FString::Printf(TEXT("m%d"), M.Id);
			const bool bDrawn = K == RDL26dKInst ? (M.bOnScreen && !M.bBlocked) : RDL26dDrawn(M.Body, NowF, Within);
			const FVector At = K == RDL26dKInst ? M.Pos : M.Body->GetComponentLocation();
			RDL26dFrame(Key, K, M.Body, At, bDrawn, M.FarRule26 == 2, (float)FVector::Dist(Cam, At), Now, &M);
			if (M.Horse && M.Horse->IsVisible())
				RDL26dFrame(FString::Printf(TEXT("h%d"), M.Id), RDL26dKHorse, M.Horse, M.Horse->GetComponentLocation(), RDL26dDrawn(M.Horse, NowF, Within), M.FarRule26 == 2,
					(float)FVector::Dist(Cam, M.Horse->GetComponentLocation()), Now, &M);
		}
	}
	// ---- the townsfolk and the squares' workers
	TSet<const ARDTownsfolk*> Done;
	auto Folk = [&](const ARDTownsfolk* T)
	{
		if (!IsValid(T) || Done.Contains(T)) return;
		Done.Add(T);
		USkeletalMeshComponent* B = T->GetBody24();
		if (!B) return;
		const FVector At = B->GetComponentLocation();
		RDL26dFrame(T->GetName(), RDL26dKFolk, B, At, RDL26dDrawn(B, NowF, Within), false, (float)FVector::Dist(Cam, At), Now, nullptr);
	};
	for (const ARDTownsfolk* T : G->TownPeople) Folk(T);
	for (const ARDTownsfolk* T : G->Work24People) Folk(T);
	// (one gone since: its window forgotten)
	for (auto It = GRDL26dBodies.CreateIterator(); It; ++It) if (!It.Value().bSeen) It.Value().WinT0 = -1.0;
}

bool URDList26dLib::ArmFarAnim26(ARDDungeonGenerator* Gen, bool bOn)
{
	GRDL26dArmed = bOn && Gen != nullptr;
	if (GRDL26dArmed)
	{
		GRDL26dFrames = 0; GRDL26dBodies.Reset(); GRDL26dGlides.Reset(); GRDL26dGlideN = 0;
		for (FRDL26dTally& T : GRDL26dTally) T = FRDL26dTally();
		GRDL26dT0 = GRDL26dTLast = Gen->GetWorld() ? Gen->GetWorld()->GetTimeSeconds() : 0.0;
	}
	UE_LOG(LogRDList26d, Log, TEXT("RDFARWALK26 probe %s (rd.FarWalk26 %d)"), bOn ? TEXT("armed") : TEXT("stopped"), CVarRDFarWalk26.GetValueOnGameThread());
	return GRDL26dArmed;
}

TArray<FString> URDList26dLib::GetFarAnim26(ARDDungeonGenerator* Gen)
{
	TArray<FString> Out;
	int32 Bodies = 0, Windows = 0, Moving = 0, FarMoving = 0;
	for (const FRDL26dTally& T : GRDL26dTally) { Bodies += T.Bodies.Num(); Windows += T.Windows; Moving += T.Moving; FarMoving += T.FarMoving; }
	Out.Add(FString::Printf(TEXT("probe|%d|%d|%.1f|%d|%d|%d|%d|%d|%d|%d"), GRDL26dArmed ? 1 : 0, GRDL26dFrames, GRDL26dTLast - GRDL26dT0, Bodies, Windows, Moving, FarMoving,
		GRDL26dGlideN, CVarRDFarWalk26.GetValueOnGameThread(), CVarRDFarWalkers26.GetValueOnGameThread()));
	for (int32 K = 0; K < RDL26dKNum; ++K)
	{
		const FRDL26dTally& T = GRDL26dTally[K];
		Out.Add(FString::Printf(TEXT("kind|%s|%d|%d|%d|%d|%d|%d"), RDL26dKindName[K], T.Bodies.Num(), T.Windows, T.Moving, T.FarMoving, T.Glides, T.Held));
	}
	Out.Append(GRDL26dGlides);
	return Out;
}

FString URDList26dLib::GetFarWalk26(ARDDungeonGenerator* Gen)
{
	int32 Walking = 0, Anim = 0, Held = 0, Free = 0, B2 = 0, B3 = 0, B3Skin = 0, B3Inst = 0, Drawn = 0, Ticking = 0, B3Capped = 0;
	if (const ARDCrowd24* Cw = Gen ? Gen->Crowd24.Get() : nullptr)
		for (const FRDCrowdMember24& M : Cw->Members)
		{
			// (the capped kinds: band 3, animated, drawn; not a child at play nor one moved aside, which the cap leaves animated)
			const float Now = Cw->GetWorld() ? Cw->GetWorld()->GetTimeSeconds() : 0.f;
			if (M.Band == 3 && M.bFarAnimOn26 && !M.bHidden && M.Kind != 6 && !RDL26dMovedAside(M, Now) && RDL26dWalking(M)) ++B3Capped;
			if (M.Body && !M.bHidden && M.Body->IsVisible()) ++Drawn;
			if (M.Body && M.Body->IsComponentTickEnabled() && !M.Body->bPauseAnims) ++Ticking;
			if (M.Band > 3 || !RDL26dWalking(M)) continue;
			++Walking;
			if (M.FarRule26 == 1) ++Anim; else if (M.FarRule26 == 2) ++Held; else if (M.FarRule26 == 3) ++Free;
			if (M.Band == 2) ++B2;
			if (M.Band == 3) { ++B3; if (M.bInst) ++B3Inst; else if (!M.bHidden && M.bFarAnimOn26) ++B3Skin; }
		}
	return FString::Printf(TEXT("%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d"), CVarRDFarWalk26.GetValueOnGameThread(), CVarRDFarWalkers26.GetValueOnGameThread(),
		Walking, Anim, Held, Free, B2, B3, B3Skin, B3Inst, Drawn, Ticking, B3Capped, GRDL26dGapNever ? 1 : 0);
}
