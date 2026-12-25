// The user's list of 2026-12-07 (docs/improvements25.txt; the plan docs/improvements25_plan.md), PR 4: the towns' walkers (RDList25d.h has the
// switches and the decision on Detour).
//   - the carts and the led horses: list 24's ox or horse before a cart and the rider's led horse were skinned meshes with no collision, and the
//     cart's own mesh collided only where its piece had collision: she walked through them. Each now carries a box that blocks pawns and nothing
//     else (the camera passes: list 24's lesson, a blocker for her is not one for the camera), placed after the frame's moves; the crowd still
//     steps aside from the cart and keeps its 75 cm clear band by its own rules (they never collided);
//   - the stuck walkers: the crowd's members, the square's figures and the workers on their way never stop at anything (no collision, or a
//     step taken through what stops them), so the walkers that stuck were the townsfolk: each sweeps its capsule (BlockAllDynamic) along its
//     tile path and gives its walk up at the first thing it meets; two whose capsules overlap (put home at one door, out of bed onto one
//     floor, posted side by side) could only move apart along their separating line, so every walk of one through the other was refused,
//     again and again. Now (rd.Avoid25) a walker turns its step round the walkers near it, a sampled reciprocal velocity rule (Detour's
//     crowd's own: candidate velocities scored by their departure from the wanted one and their time to collision with each neighbour,
//     each neighbour taken to do half the avoiding), a candidate taken only onto a walkable tile and clear of what stands; a walker or she in
//     its way is waited for, not given up; and (rd.Unstick25) a walker held more than 2 s (no 25 cm of headway) steps aside to a free tile
//     next to it that the town's path search reaches, passing through the walkers it stood in, and plans its way to its goal again from there;
//   - the "line of identical NPCs that walk to the temple and disappear there": list 24's procession (RDList24h.cpp). Its walkers took their
//     defs from PickDef's best pool, often one robed def (a line of twins); they had no collision; they turned back at the far end with the
//     leader walking back through his own file; and they faded at the chapel's door in full view. Now (rd.Procession25) each walker has a
//     look of its own, the nearest have capsules that block her, every walker keeps 160 cm behind the one before along the way and waits
//     for her when she stands in it, they turn back in their own order (the last out the first in), they are shown inside the door and
//     taken away inside it, and only where she cannot see them (out of her view or behind what blocks sight).
#include "RD/RDList25d.h"
#include "RD/RDList29g.h"
#include "RD/RDCrowd24.h"
#include "RD/RDSquare24.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDTown.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"
#include "CollisionQueryParams.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList25d, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDSolid25(TEXT("rd.Solid25"), 1, TEXT("The squares' carts, their draught animals and the led horses block her (1), or she walks through them (0)"));
	TAutoConsoleVariable<int32> CVarRDAvoid25(TEXT("rd.Avoid25"), 1, TEXT("The townsfolk turn their steps round the walkers near them (1), or walk straight on (0)"));
	TAutoConsoleVariable<int32> CVarRDUnstick25(TEXT("rd.Unstick25"), 1, TEXT("A walker held more than 2 s steps aside and plans its way again; a walker in the way is waited for (1), or the old rule: the walk given up (0)"));
	TAutoConsoleVariable<int32> CVarRDProcession25(TEXT("rd.Procession25"), 1, TEXT("The procession's walkers each a look of their own, solid near her, kept apart, shown and taken away unseen (1), or list 24's (0); taken at the next procession"));

	const FName RDL25dSolidTag(TEXT("RDSolid25"));
	/** neighbours read within this (cm); a time to collision looked at up to this (s); held this long a walker steps aside (s) */
	constexpr float RDL25dReach = 400.f, RDL25dHorizon = 2.5f, RDL25dHeld = 2.f;
	/** the procession: the gap kept along the way (cm), its walk and the catching up (cm/s), a body's height (cm) */
	constexpr float RDL25dGap = 160.f, RDL25dWalk = 75.f, RDL25dCatch = 110.f, RDL25dBody = 175.f;

	/** a neighbour: where, its velocity, its radius; solid (a townsperson, her: its capsule stops this one) or not (the crowd, the figures) */
	struct FRDL25dNb { FVector2D P = FVector2D::ZeroVector, V = FVector2D::ZeroVector; float R = 30.f; bool bSolid = false; };

	FVector2D RDL25dRot(const FVector2D& V, float Deg)
	{
		float S, C; FMath::SinCos(&S, &C, FMath::DegreesToRadians(Deg));
		return FVector2D(V.X * C - V.Y * S, V.X * S + V.Y * C);
	}
	/** the time a point at Dp (from it) closing at Vr (its velocity less the other's) comes within R; the horizon when never */
	float RDL25dTtc(const FVector2D& Dp, const FVector2D& Vr, float R)
	{
		const float A = Vr.SizeSquared(), B = FVector2D::DotProduct(Dp, Vr), C = Dp.SizeSquared() - R * R;
		if (C <= 0.f) return 0.f;
		if (A < 1e-3f || B <= 0.f) return RDL25dHorizon;
		const float Disc = B * B - A * C;
		if (Disc < 0.f) return RDL25dHorizon;
		return FMath::Min((B - FMath::Sqrt(Disc)) / A, RDL25dHorizon);
	}
	/** the carts' speeds while a test holds them, by cart id */
	TMap<int32, float> RDL25dCartSpeeds;
	/** the forced walkers (884 stuck25) and their lane: its ends and how many of its sides are walled */
	TArray<TWeakObjectPtr<ARDTownsfolk>> RDL25dForced;
	FVector RDL25dLaneA = FVector::ZeroVector, RDL25dLaneB = FVector::ZeroVector; int32 RDL25dLaneWalls = -1;
	/** a crowd member's velocity (cm/s on the ground) */
	FVector2D RDL25dMemberV(const FRDCrowdMember24& M, float Now)
	{
		if (M.State != 0 || !M.Line.IsValidIndex(M.Seg + 1) || Now < M.AsideUntil) return FVector2D::ZeroVector;
		FVector D = M.Line[M.Seg + 1] - M.Pos; D.Z = 0.f;
		return FVector2D(D.GetSafeNormal()) * M.Speed;
	}
}

bool RDSolid25On() { return CVarRDSolid25.GetValueOnGameThread() != 0; }
bool RDAvoid25On() { return CVarRDAvoid25.GetValueOnGameThread() != 0; }
bool RDUnstick25On() { return CVarRDUnstick25.GetValueOnGameThread() != 0; }
bool RDProcession25On() { return CVarRDProcession25.GetValueOnGameThread() != 0; }

// ================================================================================================ the carts and the led horses
void RDL25dSolids(ARDCrowd24* C)
{
	if (!C) return;
	ARDDungeonGenerator* G = C->Gen.Get();
	int32 Used = 0;
	auto Box = [&](FName Kind, int32 Id, const FVector& Ctr, const FQuat& Q, const FVector& Ext)
	{
		if (C->Solids25.Num() <= Used)
		{
			UBoxComponent* B = NewObject<UBoxComponent>(C);
			B->SetupAttachment(C->GetRootComponent());
			B->SetMobility(EComponentMobility::Movable);
			B->SetCanEverAffectNavigation(false);
			B->SetGenerateOverlapEvents(false);
			// (pawns only: her capsule stops at it; the camera, the sight traces and the townsfolk's sweeps pass)
			B->SetCollisionObjectType(ECC_WorldDynamic);
			B->SetCollisionResponseToAllChannels(ECR_Ignore);
			B->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
			B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			B->SetHiddenInGame(true);
			B->RegisterComponent();
			B->ComponentTags.Add(RDL25dSolidTag);
			C->Solids25.Add(B);
			C->SolidKinds25.Add(NAME_None); C->SolidIds25.Add(-1);
		}
		UBoxComponent* B = C->Solids25[Used];
		if (!B) return;
		B->SetBoxExtent(Ext, false);
		B->SetWorldLocationAndRotation(Ctr, Q);
		if (B->GetCollisionEnabled() != ECollisionEnabled::QueryOnly) B->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		C->SolidKinds25[Used] = Kind; C->SolidIds25[Used] = Id;
		++Used;
	};
	// (an animal's box: its mesh's own bounds turned and scaled with it, a little narrower than its widest (the legs' and head's reach))
	auto Animal = [&](FName Kind, int32 Id, const USkeletalMeshComponent* A)
	{
		if (!A || !A->IsVisible()) return;
		const USkeletalMesh* Sk = A->GetSkeletalMeshAsset();
		if (!Sk) return;
		const FBoxSphereBounds Bo = Sk->GetImportedBounds();
		const FTransform Xf = A->GetComponentTransform();
		FVector Ext = Bo.BoxExtent * Xf.GetScale3D().GetAbs();
		Ext.X *= 0.9f; Ext.Y *= 0.9f;
		Box(Kind, Id, Xf.TransformPosition(Bo.Origin), Xf.GetRotation(), Ext.ComponentMax(FVector(15.f)));
	};
	if (RDSolid25On() && G && !C->bDormant)
	{
		const FRDPiece* P = G->Piece(TEXT("Town.Cart"));
		const float Hz = P ? FMath::Clamp(P->Size.Z * 0.5f, 40.f, 140.f) : 80.f;
		for (const FRDShopCart24& Ct : C->Carts24)
		{
			if (Ct.bDone || !Ct.Cart) continue;
			// (the cart's box as the crowd's rules read it: its middle, its way's yaw, its half length and width)
			Box(TEXT("cart"), Ct.Id, Ct.Pos + FVector(0.f, 0.f, Hz), FRotator(0.f, Ct.Yaw, 0.f).Quaternion(), FVector(Ct.HalfL, Ct.HalfW, Hz));
			Animal(TEXT("animal"), Ct.Id, Ct.Animal);
		}
		for (const FRDCrowdMember24& M : C->Members)
			if (M.Horse && M.Fade > 0.5f && !M.bHidden) Animal(TEXT("horse"), M.Id, M.Horse);
	}
	for (int32 K = Used; K < C->Solids25.Num(); ++K)
		if (UBoxComponent* B = C->Solids25[K]; B && B->GetCollisionEnabled() != ECollisionEnabled::NoCollision)
		{
			B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			B->SetWorldLocation(FVector(0.f, 0.f, -100000.f));
			C->SolidKinds25[K] = NAME_None; C->SolidIds25[K] = -1;
		}
}

// ================================================================================================ the townsfolk's walk
bool ARDTownsfolk::Steer25(const FVector& L, const FVector& D, FVector& Step, float Dt, float Now)
{
	// ---- its headway: a new walk (no walking frame in the last half second) starts the count again
	if (Now - Walk25T > 0.5f) { Prog25At = L; Prog25T = Now; Held25Max = 0.f; Asides25InRow = 0; Vel25 = FVector::ZeroVector; Avoid25V = FVector::ZeroVector; Why25.Reset(); Stand25T = -1.f; }
	else if (Dt > 1e-4f) { Vel25 = (L - Last25At) / Dt; Vel25.Z = 0.f; Vel25 = Vel25.GetClampedToMaxSize(400.f); }
	Walk25T = Now; Last25At = L;
	if (FVector::Dist2D(L, Prog25At) > 25.f) { Prog25At = L; Prog25T = Now; Why25.Reset(); if (!bAside25 && FVector::Dist2D(L, Aside25At) > 150.f) Asides25InRow = 0; }
	const float Held = Now - Prog25T;
	Held25Max = FMath::Max(Held25Max, Held); Held25Ever = FMath::Max(Held25Ever, Held);
	if (bAside25 && (Path.Num() == 0 || FVector::Dist2D(Path[0], Aside25At) > 5.f || Now - Aside25T > 5.f)) EndAside25();
	if (!Section || !Gen || bWildFarm || bRoadWalker || bPave22) return false;
	// ---- the crowd's members' and the procession's capsules are hers (pawns only): its avoidance walks round them, its sweep passes them.
	// (F25b: the scribe and Brother Kelm, their avoidance turned round a crowd member, were stopped by its capsule step after step (it moves
	// with her) and never got by; rd.Avoid25 0 as before)
	if (Capsule)
	{
		AActor* Cw = RDAvoid25On() ? Cast<AActor>(Gen->Crowd24.Get()) : nullptr;
		AActor* Sq = RDAvoid25On() ? Cast<AActor>(Gen->Square24.Get()) : nullptr;
		if (Ign25Crowd.Get() != Cw) { if (AActor* O = Ign25Crowd.Get()) Capsule->IgnoreActorWhenMoving(O, false); if (Cw) Capsule->IgnoreActorWhenMoving(Cw, true); Ign25Crowd = Cw; }
		if (Ign25Square.Get() != Sq) { if (AActor* O = Ign25Square.Get()) Capsule->IgnoreActorWhenMoving(O, false); if (Sq) Capsule->IgnoreActorWhenMoving(Sq, true); Ign25Square = Sq; }
	}
	// ---- held: aside, its way planned again from there
	if (RDUnstick25On() && Held > RDL25dHeld)
	{
		if (Asides25InRow >= 4 && !bForced25)
		{
			// (four times aside with no headway between: its walk given up, as the old rule gave it up at once)
			UE_LOG(LogRDList25d, Log, TEXT("RDSTUCK25 %s gives its walk up after %d steps aside at (%.0f, %.0f)"), *Title, Asides25InRow, L.X, L.Y);
			EndAside25();
			if (Act != 0) EndWork(); else Path.Reset();
			NextTrip = Now + R.FRandRange(2.f, 4.f); Asides25InRow = 0;
			return true;
		}
		const FString Why = FString::Printf(TEXT("held %.1f s (%s)"), Held, Why25.IsEmpty() ? (Stand25T >= 0.f ? TEXT("its avoidance stood it") : TEXT("no headway")) : *Why25);
		if (StepAside25(Now, Why)) return true;
		Prog25T = Now - RDL25dHeld + 1.f;          // (nowhere to step: tried again in a second)
	}
	if (!RDAvoid25On() || bAside25) return false;
	// ---- the walkers near: the townsfolk, the crowd's members, the square's figures, her (ahead of it, or close behind)
	const float R0 = Capsule ? Capsule->GetScaledCapsuleRadius() : 34.f;
	const FVector2D P0(L.X, L.Y);
	FVector2D Dn(D.X, D.Y);
	const float Dl = Dn.Size();
	if (Dl < 1.f) return false;
	Dn /= Dl;
	const float Sp = FMath::Max(Speed, 30.f);
	const FVector2D Pref = Dn * Sp;
	TArray<FRDL25dNb, TInlineAllocator<24>> Nb;
	TArray<AActor*> NearActors;
	auto Add = [&](const FVector& P, const FVector2D& V, float Rr, bool bSolid) -> bool
	{
		const FVector2D Dp = FVector2D(P.X, P.Y) - P0;
		if (Dp.SizeSquared() > RDL25dReach * RDL25dReach || FMath::Abs(P.Z - L.Z) > 250.f) return false;
		if (FVector2D::DotProduct(Dp, Dn) < -60.f && Dp.Size() > R0 + Rr + 20.f) return false;
		FRDL25dNb N_; N_.P = FVector2D(P.X, P.Y); N_.V = V; N_.R = Rr; N_.bSolid = bSolid;
		Nb.Add(N_);
		return true;
	};
	for (ARDTownsfolk* O : Gen->TownPeople)
	{
		if (!IsValid(O) || O == this || O->IsHidden() || O->bInBed) continue;
		const FVector2D Ov = Now - O->Walk25T < 0.5f ? FVector2D(O->Vel25.X, O->Vel25.Y) : FVector2D::ZeroVector;
		if (Add(O->GetActorLocation(), Ov, O->Capsule ? O->Capsule->GetScaledCapsuleRadius() : 34.f, true)) NearActors.Add(O);
	}
	if (ARDCrowd24* Cw = Gen->Crowd24.Get(); Cw && !Cw->bDormant)
		for (const FRDCrowdMember24& M : Cw->Members)
			if (M.Fade >= 0.3f && !M.bHidden) Add(M.Pos + FVector(0.f, 0.f, 90.f), RDL25dMemberV(M, Now), 30.f, false);
	if (ARDSquare24* Sq = Gen->Square24.Get(); Sq && !Sq->bDormant)
		for (const FRDSqFig24& F : Sq->Figs)
		{
			if (F.bDone || F.Def < 0 || !F.Body || !F.Body->IsVisible()) continue;
			FVector2D V = FVector2D::ZeroVector;
			if (F.Line.Num() > 0) { FVector Dd = F.Line[0] - F.Pos; Dd.Z = 0.f; V = FVector2D(Dd.GetSafeNormal()) * F.Speed; }
			Add(F.Pos + FVector(0.f, 0.f, 90.f), V, 30.f, false);
		}
	// (the clankers (the list of 2026-12-24): a person walked into one from its side (884 k31a))
	if (const ARDWalkers31* Wk = Gen->Walkers31.Get())
		for (const FRDWalker31& W : Wk->Walkers)
			if (W.Cap && !W.bHidden)
			{
				const float Rr = W.Cap->GetScaledCapsuleRadius();
				const FVector2D V = FVector2D(FRotator(0.f, W.Yaw, 0.f).Vector()) * (W.State == 0 ? W.SpeedNow : 0.f);
				if (FVector2D(W.Pos.X, W.Pos.Y).Equals(P0, RDL25dReach + Rr)) Add(FVector(W.Pos.X, W.Pos.Y, L.Z), V, Rr, true);
			}
	if (APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0)) { const FVector Hv = Her->GetVelocity(); Add(Her->GetActorLocation(), FVector2D(Hv.X, Hv.Y), 42.f, true); }
	if (Nb.Num() == 0) { Avoid25V = FVector(Pref, 0.f); Stand25T = -1.f; return false; }
	// ---- the candidates scored as Detour's sampling scores them: away from the wanted velocity, away from the one it has, and the time to the
	// first collision (each neighbour doing half: its velocity against 2 v - v now); walking into one it stands in costs more still
	const FVector2D Vcur(Vel25.X, Vel25.Y);
	auto Score = [&](const FVector2D& Vc, float& OutT) -> float
	{
		float Tmin = RDL25dHorizon, Into = 0.f;
		const FVector2D Va = Vc * 2.f - Vcur;
		for (const FRDL25dNb& N_ : Nb)
		{
			const FVector2D Dp = N_.P - P0;
			const float Rr = R0 + N_.R + 6.f, Dd = Dp.Size();
			if (Dd < Rr) { const float In_ = FVector2D::DotProduct(Vc, Dp / FMath::Max(Dd, 1.f)); if (In_ > 0.f) Into += In_ / Sp; continue; }
			Tmin = FMath::Min(Tmin, RDL25dTtc(Dp, Va - N_.V, Rr));
		}
		OutT = Tmin;
		return 2.f * (Vc - Pref).Size() / Sp + 0.75f * (Vc - Vcur).Size() / Sp + 2.5f / (0.1f + Tmin / RDL25dHorizon) + 3.f * Into;
	};
	float Tp = 0.f;
	const float PrefPen = Score(Pref, Tp);
	const float Free = 0.75f * (Pref - Vcur).Size() / Sp + 2.5f / 1.1f;
	if (Tp >= RDL25dHorizon - 1e-3f && PrefPen <= Free + 1e-3f) { Avoid25V = FVector(Pref, 0.f); Stand25T = -1.f; return false; }          // (no one in its way)
	FVector2D Best = Pref; float BestPen = PrefPen;
	static const float Angles[] = { 0.f, 15.f, -15.f, 30.f, -30.f, 50.f, -50.f, 75.f, -75.f, 105.f, -105.f };
	for (const float A : Angles)
		for (const float Sc : { 1.f, 0.55f, 0.3f })
		{
			if (A == 0.f && Sc == 1.f) continue;          // (the wanted velocity, scored above)
			if (A != 0.f && Sc < 0.5f) continue;          // (slowest only along its way: it slows down rather than wanders)
			const FVector2D Vc = RDL25dRot(Pref, A) * Sc;
			// (only onto ground the town's paths walk)
			const FVector Ahead = L + FVector(Vc.GetSafeNormal() * 60.f, 0.f);
			if (!Section->IsWalkable(Section->WorldToLocal(Ahead))) continue;
			float T_ = 0.f;
			const float Pen = Score(Vc, T_) + (A < 0.f ? 0.05f : 0.f);          // (one side a little dearer: two meeting head on both turn the same way)
			if (Pen < BestPen) { BestPen = Pen; Best = Vc; }
		}
	// (standing still only for something solid close ahead (a townsperson, her): the crowd and the figures are no reason to stop, it slows
	// along its way instead; r25's "held, 0 near" steps aside were walkers stood by the crowd's members)
	// (and only for one that moves: one standing will not get out of its way, and waiting there was for good. F25b's scribe stood behind Gerda,
	// at her goal in the middle of the lane: once stopped, moving again cost more than standing (the change from its velocity) and it stood
	// until each step aside, 8 of them)
	bool bSolidAhead = false;
	for (const FRDL25dNb& N_ : Nb)
		if (N_.bSolid && N_.V.Size() > 15.f && FVector2D::Distance(N_.P, P0) < R0 + N_.R + 60.f && FVector2D::DotProduct(N_.P - P0, Dn) > 0.f) bSolidAhead = true;
	if (bSolidAhead)
	{
		float T_ = 0.f;
		const float Pen = Score(FVector2D::ZeroVector, T_);
		if (Pen < BestPen) { BestPen = Pen; Best = FVector2D::ZeroVector; }
	}
	// ---- eased (a turn, not a twitch), and taken only where nothing stands in it (the walkers near passed: their own rule keeps them apart)
	const FVector2D V2 = FMath::Lerp(FVector2D(Avoid25V.X, Avoid25V.Y), Best, FMath::Min(1.f, Dt * 8.f));
	Avoid25V = FVector(V2, 0.f);
	const float Vs = V2.Size();
	if (Vs < 5.f)
	{
		if (Stand25T < 0.f) Stand25T = Now;
		Why25 = TEXT("its avoidance stood it for a walker or her ahead");
		Step = FVector(0.f, 0.f, Step.Z); ++Turned25; return false;
	}
	Stand25T = -1.f;
	const FVector Dir(V2 / Vs, 0.f);
	FVector NewStep = Dir * FMath::Min(Vs * Dt, Dl + 30.f);
	NewStep.Z = Step.Z;
	if (UWorld* W = GetWorld())
	{
		FCollisionQueryParams Qp(SCENE_QUERY_STAT(RDL25dSteer), false, this);
		Qp.AddIgnoredActors(NearActors);
		if (Gen->Crowd24) Qp.AddIgnoredActor(Gen->Crowd24.Get());
		if (Gen->Square24) Qp.AddIgnoredActor(Gen->Square24.Get());
		FCollisionObjectQueryParams Op; Op.AddObjectTypesToQuery(ECC_WorldStatic); Op.AddObjectTypesToQuery(ECC_WorldDynamic);
		const float Hh = Capsule ? Capsule->GetScaledCapsuleHalfHeight() : 90.f;
		const FVector Up(0.f, 0.f, 14.f);
		FHitResult H;
		if (W->SweepSingleByObjectType(H, L + Up, L + Up + Dir * FMath::Max(NewStep.Size2D(), 45.f), FQuat::Identity, Op, FCollisionShape::MakeCapsule(FMath::Max(R0 - 2.f, 10.f), FMath::Max(Hh - 20.f, 20.f)), Qp) && !H.bStartPenetrating)
			return false;          // (the plain step: its own sweep decides)
	}
	if (FVector2D::DotProduct(V2.GetSafeNormal(), Dn) < 0.995f) ++Turned25;
	Step = NewStep;
	return false;
}

bool ARDTownsfolk::Blocked25(const FHitResult& Hit, float Now)
{
	if (!RDUnstick25On() || !Section || bWildFarm || bRoadWalker) return false;
	const AActor* A = Hit.GetActor();
	const bool bWalker = Cast<ARDTownsfolk>(A) != nullptr || (A && A == UGameplayStatics::GetPlayerPawn(this, 0));
	// (a square's worker on its way steps through what stands (list 24's rule); a walker it waits for)
	if (bWork24 && (Act == 1 || Act == 2) && !bWalker) return false;
	if (Hit.bStartPenetrating)
	{
		// (started inside it: every step into it refused for good: aside at once, through it)
		if (UPrimitiveComponent* Pc = Hit.GetComponent()) Aside25Ignore.AddUnique(Pc);
		Why25 = FString::Printf(TEXT("started inside %s"), A ? *A->GetName() : TEXT("?"));
		Prog25T = FMath::Min(Prog25T, Now - RDL25dHeld - 0.05f);
		Walk25T = Now;
		return true;
	}
	if (bWalker) { Walk25T = Now; Why25 = FString::Printf(TEXT("waiting for %s"), *A->GetName()); return true; }          // (waited for on its way; held 2 s it steps aside)
	return false;
}

void ARDTownsfolk::DoorWait25(float Now)
{
	// (the held clock stopped while a door opens: r25's "held, 0 near" steps aside were walkers at doors)
	if (Now - Walk25T < 0.5f) Prog25T += Now - Walk25T;
	Walk25T = Now; ++DoorWaits25;
}

void ARDTownsfolk::EndAside25()
{
	if (Capsule) for (const TWeakObjectPtr<UPrimitiveComponent>& C : Aside25Ignore) if (UPrimitiveComponent* Pc = C.Get()) Capsule->IgnoreComponentWhenMoving(Pc, false);
	Aside25Ignore.Reset();
	bAside25 = false;
}

bool ARDTownsfolk::StepAside25(float Now, const FString& Why)
{
	UWorld* W = GetWorld();
	if (!Section || !Gen || !W || Path.Num() == 0) return false;
	const FVector L = GetActorLocation();
	const FVector Goal = bForced25 ? FVector(Goal25.X, Goal25.Y, L.Z) : Path.Last();
	TArray<TWeakObjectPtr<UPrimitiveComponent>> Pen = Aside25Ignore;          // (what it started inside, from Blocked25)
	if (bAside25) EndAside25();
	// ---- those it stands among (1.5 m), passed through on its way aside
	TArray<AActor*> Near;
	FVector Away = FVector::ZeroVector;
	for (ARDTownsfolk* O : Gen->TownPeople)
	{
		if (!IsValid(O) || O == this || O->IsHidden()) continue;
		const FVector Dd = L - O->GetActorLocation();
		// (away from one walking at it; one standing is passed rather than backed from (F25b: the scribe stepped back from Gerda standing at
		// her goal, away from its own, eight times))
		const bool bMoving = Now - O->Walk25T < 0.5f && O->Vel25.Size2D() > 15.f;
		if (FVector::Dist2D(O->GetActorLocation(), L) < 150.f) { Near.Add(O); Away += FVector(Dd.X, Dd.Y, 0.f).GetSafeNormal() * (bMoving ? 1.f : 0.3f); }
	}
	APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0);
	const bool bHerNear = Her && FVector::Dist2D(Her->GetActorLocation(), L) < 150.f;
	if (bHerNear) { const FVector Dd = L - Her->GetActorLocation(); Away += FVector(Dd.X, Dd.Y, 0.f).GetSafeNormal(); }
	// (the crowd's members and the square's figures near count too: they are what its avoidance turned round)
	int32 NearCrowd = 0, NearFigs = 0;
	if (ARDCrowd24* Cw = Gen->Crowd24.Get(); Cw && !Cw->bDormant)
		for (const FRDCrowdMember24& M : Cw->Members)
			if (M.Fade >= 0.3f && !M.bHidden && FVector::Dist2D(M.Pos, L) < 150.f) { ++NearCrowd; const FVector Dd = L - M.Pos; Away += FVector(Dd.X, Dd.Y, 0.f).GetSafeNormal() * 0.5f; }
	if (ARDSquare24* Sq = Gen->Square24.Get(); Sq && !Sq->bDormant)
		for (const FRDSqFig24& F : Sq->Figs)
			if (!F.bDone && F.Def >= 0 && F.Body && F.Body->IsVisible() && FVector::Dist2D(F.Pos, L) < 150.f) { ++NearFigs; const FVector Dd = L - F.Pos; Away += FVector(Dd.X, Dd.Y, 0.f).GetSafeNormal() * 0.5f; }
	const FString NearSaid = FString::Printf(TEXT("%d townsfolk, %d of the crowd, %d figures%s near"), Near.Num(), NearCrowd, NearFigs, bHerNear ? TEXT(", she") : TEXT(""));
	// ---- nothing near and nothing it started inside: no reason to step aside where she could see it; its way planned again from where it stands
	bool bPen = false; for (const TWeakObjectPtr<UPrimitiveComponent>& Pc : Pen) if (Pc.IsValid()) bPen = true;
	if (Near.Num() == 0 && NearCrowd == 0 && NearFigs == 0 && !bHerNear && !bPen)
	{
		TArray<FVector> P = Section->FindPathWorld(L, Goal);
		if (P.Num() >= 2) P.RemoveAt(0);
		for (FVector& Q : P) Q.Z = L.Z;
		++Replans25; ++Asides25InRow;
		Prog25At = L; Prog25T = Now;
		UE_LOG(LogRDList25d, Log, TEXT("RDSTUCK25 %s %s at (%.0f, %.0f), nothing near: its way planned again where it stands (%d points)"), *Title, *Why, L.X, L.Y, P.Num());
		if (P.Num() == 0) return false;
		Path = MoveTemp(P);
		return true;
	}
	// ---- the places: the tiles round it and points 1.2 m off it, on walkable tiles
	TArray<FVector> Cs;
	const FIntPoint T = Section->WorldToLocal(L);
	for (int32 Dx = -1; Dx <= 1; ++Dx)
		for (int32 Dy = -1; Dy <= 1; ++Dy)
		{
			const FIntPoint Q = T + FIntPoint(Dx, Dy);
			if (!Section->IsWalkable(Q)) continue;
			const FVector Wq = Section->LocalToWorld(Q);
			Cs.Add(FVector(Wq.X, Wq.Y, L.Z));
		}
	for (int32 K = 0; K < 8; ++K)
	{
		const FVector P = L + FRotator(0.f, K * 45.f, 0.f).Vector() * 120.f;
		if (Section->IsWalkable(Section->WorldToLocal(P))) Cs.Add(FVector(P.X, P.Y, L.Z));
	}
	FCollisionQueryParams Qp(SCENE_QUERY_STAT(RDL25dAside), false, this);
	Qp.AddIgnoredActors(Near);
	if (Gen->Crowd24) Qp.AddIgnoredActor(Gen->Crowd24.Get());
	if (Gen->Square24) Qp.AddIgnoredActor(Gen->Square24.Get());
	for (const TWeakObjectPtr<UPrimitiveComponent>& Pc : Pen) if (Pc.IsValid()) Qp.AddIgnoredComponent(Pc.Get());
	FCollisionObjectQueryParams Op; Op.AddObjectTypesToQuery(ECC_WorldStatic); Op.AddObjectTypesToQuery(ECC_WorldDynamic);
	const float R0 = Capsule ? Capsule->GetScaledCapsuleRadius() : 34.f, Hh = Capsule ? Capsule->GetScaledCapsuleHalfHeight() : 90.f;
	const FCollisionShape Sh = FCollisionShape::MakeCapsule(FMath::Max(R0 - 2.f, 10.f), FMath::Max(Hh - 20.f, 20.f));
	const FVector Up(0.f, 0.f, 14.f);
	const FVector ToGoal = FVector(Goal.X - L.X, Goal.Y - L.Y, 0.f).GetSafeNormal();
	struct FRDL25dC { FVector P; float Score; UPrimitiveComponent* Pen; };
	TArray<FRDL25dC> Ok;
	for (const FVector& C : Cs)
	{
		const float Dd = FVector::Dist2D(C, L);
		if (Dd < 60.f || Dd > 460.f) continue;
		// (free: nobody standing there or going there)
		bool bFree = !(Her && FVector::Dist2D(Her->GetActorLocation(), C) < 110.f);
		for (ARDTownsfolk* O : Gen->TownPeople)
		{
			if (!bFree) break;
			if (!IsValid(O) || O == this || O->IsHidden()) continue;
			if (FVector::Dist2D(O->GetActorLocation(), C) < 90.f || (O->bAside25 && FVector::Dist2D(O->Aside25At, C) < 90.f)) bFree = false;
		}
		if (bFree) if (ARDCrowd24* Cw = Gen->Crowd24.Get())
			for (const FRDCrowdMember24& M : Cw->Members) if (M.Fade >= 0.3f && FVector::Dist2D(M.Pos, C) < 75.f) { bFree = false; break; }
		if (!bFree) continue;
		// (its leg clear of what stands; started inside something, the leg out of it taken through it)
		FHitResult H; UPrimitiveComponent* Through = nullptr;
		if (W->SweepSingleByObjectType(H, L + Up, C + Up, FQuat::Identity, Op, Sh, Qp))
		{
			if (!H.bStartPenetrating || FVector::DotProduct((C - L).GetSafeNormal2D(), H.Normal) < 0.2f) continue;
			Through = H.GetComponent();
			FCollisionQueryParams Qp2 = Qp; Qp2.AddIgnoredComponent(Through);
			if (W->SweepSingleByObjectType(H, L + Up, C + Up, FQuat::Identity, Op, Sh, Qp2)) continue;
		}
		const FVector Dir = (C - L).GetSafeNormal2D();
		const FVector Aw = Away.Size2D() > 1.f ? Away.GetSafeNormal2D() : FVector(Away.X, Away.Y, 0.f);
		Ok.Add({ C, (float)(FVector::DotProduct(Dir, Aw) * 1.5 + FVector::DotProduct(Dir, ToGoal) * 0.75 - Dd / 1000.0), Through });
	}
	Ok.Sort([](const FRDL25dC& A, const FRDL25dC& B) { return A.Score > B.Score; });
	// ---- the first a straight way of the town's own search reaches (its tiles joined as its paths join them: one test), and its way on to the goal
	for (int32 K = 0; K < FMath::Min(Ok.Num(), 4); ++K)
	{
		const FVector C = Ok[K].P;
		const TArray<FVector> Leg = Section->FindPathWorld(L, C);
		if (Leg.Num() == 0 || Leg.Num() > 3) continue;
		TArray<FVector> P = Section->FindPathWorld(C, Goal);
		if (P.Num() >= 2) P.RemoveAt(0); else P.Reset();
		for (FVector& Q : P) Q.Z = L.Z;
		if (P.Num() == 0 && Act == 1) EndWork();          // (no way on from there: its work left, as a walk refused)
		Path.Reset(); Path.Add(C); Path.Append(P);
		bAside25 = true; Aside25At = C; Aside25T = Now;
		if (Capsule)
		{
			auto Ignore = [&](UPrimitiveComponent* Pc) { if (Pc) { Capsule->IgnoreComponentWhenMoving(Pc, true); Aside25Ignore.AddUnique(Pc); } };
			for (AActor* O : Near) Ignore(Cast<UPrimitiveComponent>(O->GetRootComponent()));
			for (const TWeakObjectPtr<UPrimitiveComponent>& Pc : Pen) Ignore(Pc.Get());
			Ignore(Ok[K].Pen);
		}
		++Unsticks25; ++Asides25InRow;
		Prog25At = L; Prog25T = Now;
		UE_LOG(LogRDList25d, Log, TEXT("RDSTUCK25 %s %s at (%.0f, %.0f), %s: aside to (%.0f, %.0f), %d points on to its goal%s"), *Title, *Why, L.X, L.Y, *NearSaid, C.X, C.Y, P.Num(),
				Pen.Num() > 0 || Ok[K].Pen ? TEXT(" (started inside something: passed through it)") : TEXT(""));
		return true;
	}
	Aside25Ignore = Pen;
	return false;
}

bool ARDTownsfolk::Forced25Tick(float Now)
{
	const FVector L = GetActorLocation();
	if (Reached25 < 0.f && FVector::Dist2D(L, Goal25) < 80.f)
	{
		Reached25 = Now;
		UE_LOG(LogRDList25d, Log, TEXT("RDSTUCK25 %s reached its goal after %.1f s (held %.1f s at most, %d steps aside)"), *Title, Now - Forced25T, Held25Ever, Unsticks25);
	}
	// (its walk given up by the old rule (rd.Unstick25 0) stays given up: the test sees it; with the rule on, its way planned again)
	if (Reached25 < 0.f && RDUnstick25On() && Section && Now >= Forced25Plan)
	{
		Forced25Plan = Now + 2.f;
		TArray<FVector> P = Section->FindPathWorld(L, Goal25);
		if (P.Num() >= 2) { P.RemoveAt(0); for (FVector& Q : P) Q.Z = L.Z; Path = P; }
		else Path = { FVector(Goal25.X, Goal25.Y, L.Z) };
		return true;
	}
	SetClip(false);
	return true;
}

bool ARDTownsfolk::ForceWalk25(const FVector& To)
{
	if (!Section || !GetWorld()) return false;
	const float Now = GetWorld()->GetTimeSeconds();
	if (Act != 0) EndWork();
	if (bInBed) { bInBed = false; SetActorLocationAndRotation(PreBed, FRotator(0.f, HomeYaw, 0.f)); }
	FaceUntil = -100.f;
	EndAside25();
	const FVector L = GetActorLocation();
	bForced25 = true; Goal25 = FVector(To.X, To.Y, L.Z); Reached25 = -1.f; Forced25T = Now; Forced25Plan = Now + 2.f;
	Held25Ever = 0.f; Held25Max = 0.f; Unsticks25 = 0; Turned25 = 0; Asides25InRow = 0; Walk25T = -100.f;
	TArray<FVector> P = Section->FindPathWorld(L, To);
	if (P.Num() >= 2) { P.RemoveAt(0); for (FVector& Q : P) Q.Z = L.Z; Path = P; }
	else Path = { Goal25 };
	++Walks;
	return true;
}

void ARDTownsfolk::EndForced25()
{
	bForced25 = false; Reached25 = -1.f;
	EndAside25();
	Path.Reset();
	NextTrip = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
}

// ================================================================================================ the procession
uint32 ARDSquare24::LookKey25(int32 Def) const
{
	const ARDDungeonGenerator* G = Gen.Get();
	if (!G || !G->Townsfolk.IsValidIndex(Def)) return 0;
	const FRDTownsfolkDef& D = G->Townsfolk[Def];
	uint32 H_ = PointerHash(D.Mesh.Get());
	for (const USkeletalMesh* P : D.Parts) H_ = HashCombine(H_, PointerHash(P));
	for (const FRDMatSwap21& Sw : D.MaterialSwaps) H_ = HashCombine(H_, HashCombine(GetTypeHash(Sw.Part * 64 + Sw.Slot), PointerHash(Sw.Material.Get())));
	return H_;
}

TArray<int32> ARDSquare24::ProcessionDefs25(int32 N) const
{
	TArray<int32> Out;
	const ARDDungeonGenerator* G = Gen.Get();
	if (!G || N <= 0) return Out;
	const FString Here = G->bTownHome ? FString() : G->TownName;
	struct FRDL25dDef { int32 I; int32 Score; uint32 H; };
	TArray<FRDL25dDef> Cs;
	for (int32 I = 0; I < G->Townsfolk.Num(); ++I)
	{
		const FRDTownsfolkDef& D = G->Townsfolk[I];
		// (PickDef's own rules: a body with its idle and walk, grown, not a square's stand keeper (their defs are "<City>.Stalls"))
		if (!D.Mesh || !D.Idle || !D.Walk || D.Scale < 0.95f || D.Town.Contains(TEXT("."))) continue;
		const bool bRobed = D.Role == ERDTownRole::Monk || D.Role == ERDTownRole::Priest || D.Role == ERDTownRole::Pilgrim || D.Role == ERDTownRole::Templar;
		const bool bTownOk = D.Town.IsEmpty() || D.Town == Here;
		if (!bRobed && !bTownOk) continue;
		Cs.Add({ I, (bRobed ? 4 : 0) + (bTownOk ? 2 : 0) + (!Here.IsEmpty() && D.Town == Here ? 1 : 0), H(0xA25, (uint32)I) });
	}
	Cs.Sort([](const FRDL25dDef& A, const FRDL25dDef& B) { return A.Score != B.Score ? A.Score > B.Score : A.H < B.H; });
	TSet<uint32> Keys;
	int32 Robed = 0;
	for (const FRDL25dDef& C : Cs)
	{
		// (the robed first; past them the town's own faithful (its other looks) walk with them, so the file keeps its 6 to 10)
		if (Out.Num() >= N) break;
		const uint32 K = LookKey25(C.I);
		if (Keys.Contains(K)) continue;
		Keys.Add(K); Out.Add(C.I);
		if (C.Score >= 4) ++Robed;
	}
	UE_LOG(LogRDList25d, Log, TEXT("RDPROC25 %s: %d walkers of %d asked, each a look of its own (%d robed)"), *CityName, Out.Num(), N, Robed);
	return Out;
}

FVector ARDSquare24::ProcWay25(float S) const
{
	if (S < 0.f) return ProcDepth25 > 1.f ? FMath::Lerp(ProcDoor25, ProcIn25, FMath::Min(-S / ProcDepth25, 1.f)) : ProcDoor25;
	if (Trail.Num() == 0) return ProcDoor25;
	float Acc = 0.f;
	for (int32 K = 1; K < Trail.Num(); ++K)
	{
		const float Sg = FVector::Dist2D(Trail[K - 1], Trail[K]);
		if (Acc + Sg >= S) return FMath::Lerp(Trail[K - 1], Trail[K], (S - Acc) / FMath::Max(Sg, 1.f));
		Acc += Sg;
	}
	return Trail.Last();
}

bool ARDSquare24::Seen25(const FVector& Feet, float Height) const
{
	const UWorld* W = GetWorld();
	if (!W) return false;
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC || !PC->PlayerCameraManager) return true;          // (no camera known: taken as seen)
	const FVector Cam = PC->PlayerCameraManager->GetCameraLocation();
	const FVector Fwd = PC->PlayerCameraManager->GetCameraRotation().Vector();
	// (her view's cone a little wider than the picture's width: a body at the edge counts as seen)
	const float CosHalf = FMath::Cos(FMath::DegreesToRadians(FMath::Min(PC->PlayerCameraManager->GetFOVAngle() * 0.5f + 10.f, 89.f)));
	FCollisionQueryParams Qp(SCENE_QUERY_STAT(RDL25dSeen), false, this);
	if (APawn* Her = PC->GetPawn()) Qp.AddIgnoredActor(Her);
	for (const float Z : { Height * 0.9f, Height * 0.55f, 30.f })
	{
		const FVector P = Feet + FVector(0.f, 0.f, Z);
		const FVector Dv = P - Cam;
		const float Len = Dv.Size();
		if (Len > 150.f && FVector::DotProduct(Dv / Len, Fwd) < CosHalf) continue;
		FHitResult Hh;
		if (!W->LineTraceSingleByChannel(Hh, Cam, P, ECC_Visibility, Qp) || Hh.Distance > Len - 40.f) return true;
	}
	return false;
}

void ARDSquare24::StartProcession25(FRDSqEvent24& E, float DoorYaw, bool bBuilding)
{
	ARDDungeonGenerator* G = Gen.Get(); ARDSection* S = Section.Get();
	const int32 Nw = E.Figs.Num();
	ProcS25.Init(0.f, Nw); ProcSt25.Init(0, Nw);
	ProcDoor25 = E.Door; ProcIn25 = E.Door; ProcDepth25 = 0.f; bProcLeaderOut25 = false; ProcLine25.Reset();
	// (inside its door: the door's tile within the building, else nearer the doorway; no building (the square's edge): the way's start)
	if (bBuilding && G && S)
	{
		const FVector Out = FRotator(0.f, DoorYaw, 0.f).Vector();
		for (const float F_ : { 1.0f, 0.6f })
		{
			const FVector P = E.Door - Out * G->TileSize * F_;
			if (S->IsWalkable(S->WorldToLocal(P)) && S->TownBuildingAt(P) >= 0) { ProcIn25 = FVector(P.X, P.Y, E.Door.Z); ProcDepth25 = G->TileSize * F_; break; }
		}
	}
	// (the building's points a straight, clear walk from the door's point: in, beside, in and beside, two in, two beside; a walker shown or taken
	// away where she cannot see while she looks through the doorway)
	ProcHide25.Reset(); ProcEnter25.Init(0, Nw); ProcLeave25.Init(-1, Nw);
	if (ProcDepth25 > 1.f && G && S)
	{
		const FVector In = (ProcIn25 - ProcDoor25).GetSafeNormal2D(), Side(-In.Y, In.X, 0.f);
		const int32 Bld = S->TownBuildingAt(ProcIn25);
		FCollisionQueryParams Qp(SCENE_QUERY_STAT(RDL25dHide), false, this);
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0)) if (APawn* Her = PC->GetPawn()) Qp.AddIgnoredActor(Her);
		static const FVector2D RDL25dHideAt[] = { {1, 0}, {0, 1}, {0, -1}, {1, 1}, {1, -1}, {2, 0}, {0, 2}, {0, -2}, {2, 1}, {2, -1} };
		for (const FVector2D& O : RDL25dHideAt)
		{
			const FVector P = ProcIn25 + (In * O.X + Side * O.Y) * G->TileSize;
			if (!S->IsWalkable(S->WorldToLocal(P)) || S->TownBuildingAt(P) != Bld) continue;
			bool bClear = true;
			for (const float Z : { 40.f, 100.f, 160.f })
			{
				FHitResult Hh;
				const FVector A = FVector(ProcIn25.X, ProcIn25.Y, E.Door.Z + Z), B = FVector(P.X, P.Y, E.Door.Z + Z);
				if (GetWorld() && GetWorld()->SweepSingleByChannel(Hh, A, B, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(25.f), Qp)) { bClear = false; break; }
			}
			if (bClear) ProcHide25.Add(FVector(P.X, P.Y, E.Door.Z));
		}
	}
	for (int32 K = 0; K < Nw; ++K)
	{
		ProcS25[K] = -ProcDepth25;
		FRDSqFig24* F = Fig(E.Figs[K]);
		if (!F) { ProcSt25[K] = 3; continue; }
		// (all waiting inside the door, not drawn: each shown in its turn where she cannot see it)
		F->Line.Reset(); F->FadeDir = 0; F->Fade = 0.f; F->Tag = TEXT("waiting");
		F->Pos = ProcIn25; F->Yaw = DoorYaw; PlaceFig(*F);
		if (F->Body) F->Body->SetVisibility(false, true);
	}
	Trail.Reset(); Trail.Add(ProcDoor25); TrailLen = 0.f;
	UE_LOG(LogRDList25d, Log, TEXT("RDPROC25 %s: %d walkers inside the door (%.0f cm in, %d points beside it)"), *CityName, Nw, ProcDepth25, ProcHide25.Num());
}

void ARDSquare24::TickProcession25(FRDSqEvent24& E, float Dt)
{
	ARDDungeonGenerator* G = Gen.Get(); ARDSection* S = Section.Get();
	if (!G || !S) return;
	const float T = Now();
	const int32 Nw = E.Figs.Num();
	RDSmooth29ProcBegin(this, ProcS25, Dt);          // (the list of 2026-12-17, PR 8: the distances before this frame's steps)
	auto Caps = [&](bool bOff)
	{
		// (the capsules on the drawn walkers nearest her: her capsule stops at them; nothing else does)
		TArray<TPair<float, int32>> Near;
		if (!bOff)
			for (int32 K = 0; K < Nw; ++K)
			{
				const FRDSqFig24* F = (ProcSt25[K] == 1 || ProcSt25[K] == 2) ? Fig(E.Figs[K]) : nullptr;
				if (!F || !F->Body || !F->Body->IsVisible() || F->Fade < 0.5f) continue;
				const float D = FVector::Dist2D(F->Pos, HerAt);
				if (D < 600.f) Near.Add(TPair<float, int32>(D, K));
			}
		Near.Sort([](const TPair<float, int32>& A, const TPair<float, int32>& B) { return A.Key < B.Key; });
		while (!bOff && ProcCaps25.Num() < 4)
		{
			UCapsuleComponent* C = NewObject<UCapsuleComponent>(this);
			C->InitCapsuleSize(30.f, 88.f);
			C->SetupAttachment(RootComponent);
			C->SetCanEverAffectNavigation(false);
			C->SetCollisionObjectType(ECC_WorldDynamic);
			C->SetCollisionResponseToAllChannels(ECR_Ignore);
			C->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
			C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			C->SetHiddenInGame(true);
			C->RegisterComponent();
			C->SetWorldLocation(FVector(0.f, 0.f, -100000.f));
			ProcCaps25.Add(C);
		}
		for (int32 C = 0; C < ProcCaps25.Num(); ++C)
		{
			UCapsuleComponent* Cp = ProcCaps25[C];
			if (!Cp) continue;
			if (C < Near.Num())
			{
				const FRDSqFig24* F = Fig(E.Figs[Near[C].Value]);
				Cp->SetWorldLocation(F->Pos + FVector(0.f, 0.f, 88.f * F->Scale));
				if (Cp->GetCollisionEnabled() != ECollisionEnabled::QueryOnly) Cp->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
			}
			else if (Cp->GetCollisionEnabled() != ECollisionEnabled::NoCollision) { Cp->SetCollisionEnabled(ECollisionEnabled::NoCollision); Cp->SetWorldLocation(FVector(0.f, 0.f, -100000.f)); }
		}
	};
	auto Finish = [&](const TCHAR* Why)
	{
		Caps(true);
		EndEvent(E, Why);
	};
	// ---- the last end: 700 s on, whoever is left taken away (said if she saw it)
	if (T - E.Start > 700.f)
	{
		for (int32 K = 0; K < Nw; ++K)
			if (FRDSqFig24* F = Fig(E.Figs[K]))
			{
				if (F->Body && F->Body->IsVisible() && Seen25(F->Pos, RDL25dBody * F->Scale)) ++ProcVanishedSeen25;
				GoneFig(*F); ProcSt25[K] = 3;
			}
		Finish(TEXT("out of time"));
		return;
	}
	auto TurnBack = [&]()
	{
		E.State = 3; E.StateAt = T;
		for (int32 K = 0; K < Nw; ++K)
			if (ProcSt25[K] == 0) { if (FRDSqFig24* F = Fig(E.Figs[K])) GoneFig(*F); ProcSt25[K] = 3; }          // (never out: gone inside, unseen)
		if (FRDSqFig24* L0 = Fig(E.Figs[0])) { L0->Line.Reset(); ProcLine25.Reset(); }
	};
	if (T - E.Start > 400.f && E.State < 3) TurnBack();
	// ---- the leader's way, recorded as he walks it out
	FRDSqFig24* L0 = Nw > 0 ? Fig(E.Figs[0]) : nullptr;
	if (L0 && bProcLeaderOut25 && E.State == 0 && (Trail.Num() == 0 || FVector::Dist2D(Trail.Last(), L0->Pos) > 20.f))
	{
		if (Trail.Num()) TrailLen += FVector::Dist2D(Trail.Last(), L0->Pos);
		Trail.Add(L0->Pos);
	}
	const bool bBack = E.State >= 3;
	// (her in a walker's way: within 1.15 m, not behind it)
	auto HerIn = [&](const FRDSqFig24& F, const FVector& Dir)
	{
		FVector D = HerAt - F.Pos; const float Dz = D.Z; D.Z = 0.f;
		return D.Size() < 115.f && FMath::Abs(Dz) < 250.f && FVector::DotProduct(D.GetSafeNormal(), Dir) > -0.2f;
	};
	auto DirAt = [&](float Sv, float Sgn) { FVector D = ProcWay25(Sv + Sgn * 30.f) - ProcWay25(Sv); D.Z = 0.f; return D.GetSafeNormal(); };
	// (a door in its way through the doorway opened, as the townsfolk open it; still opening: it waits)
	auto DoorWait = [&](const FRDSqFig24& F, float Sv, const FVector& Dir)
	{
		if (ProcDepth25 <= 1.f || Sv < -ProcDepth25 - 10.f || Sv > 100.f || Dir.IsNearlyZero()) return false;
		return S->OpenDoorAhead(F.Pos, Dir, 160.f, true) == 0;
	};
	auto MoveTo = [&](FRDSqFig24& F, const FVector& To, int32 K)
	{
		const float D = FVector::Dist2D(To, F.Pos);
		// (the list of 2026-12-17, PR 8 (rd.Smooth29): it walks while its distance moves and stands once it stops, whatever its step of the
		// frame; a step under 3 cm (75 cm/s at 25 frames a second or more) had turned it to its stand clip and the next frame's step started its
		// walk clip again from its start)
		if (RDSmooth29On())
		{
			float V = 0.f;
			const bool bWalk = RDSmooth29ProcWalking(this, K, ProcS25[K], Dt, V);
			if (bWalk ? D > 0.5f : D > 30.f) { F.Line = { Ground(To) }; F.Speed = FMath::Clamp(FMath::Max(D / FMath::Max(Dt, 1e-3f), V), 20.f, 140.f); F.MoveClip = TEXT("Walk"); }
			else F.Line.Reset();
			return;
		}
		if (D > 3.f) { F.Line = { Ground(To) }; F.Speed = FMath::Clamp(D / FMath::Max(Dt, 1e-3f), 20.f, 140.f); F.MoveClip = TEXT("Walk"); }
		else F.Line.Reset();
	};
	auto Reveal = [&](FRDSqFig24& F, int32 K)
	{
		// (at the door's point, else at the nearest of the building's points beside it she cannot see, from where it first walks to the door's
		// point: looked at through the open doorway the door's point never came free, and only the leader came out (R25a))
		FVector At = ProcIn25;
		if (Seen25(ProcIn25, RDL25dBody * F.Scale))
		{
			const FVector* Hid = ProcHide25.FindByPredicate([&](const FVector& P) { return !Seen25(P, RDL25dBody * F.Scale); });
			if (!Hid) { ++ProcShownSeen25; return false; }
			At = *Hid; ++ProcShownAside25;
			if (ProcEnter25.IsValidIndex(K)) ProcEnter25[K] = 1;
		}
		F.Tag = K == 0 ? FName(TEXT("leader")) : FName(TEXT("walker"));
		F.Pos = Ground(At); F.Yaw = (ProcIn25 - At).IsNearlyZero() ? F.Yaw : (ProcIn25 - At).Rotation().Yaw; PlaceFig(F);
		if (F.Body) F.Body->SetVisibility(true, true);
		FadeFig(F, 1);
		ProcSt25[K] = 1; ProcS25[K] = -ProcDepth25;
		return true;
	};
	if (!bBack)
	{
		// ---- out: the leader through the door and on to the far side; each behind the one before by the gap along his way
		for (int32 K = 0; K < Nw; ++K)
		{
			FRDSqFig24* F = Fig(E.Figs[K]);
			if (!F) { ProcSt25[K] = 3; continue; }
			if (ProcSt25[K] == 0)
			{
				const bool bTurn = K == 0 || (ProcSt25[K - 1] == 1 && ProcS25[K - 1] - RDL25dGap > -ProcDepth25 + 5.f);
				if (bTurn && !bProcHold25) Reveal(*F, K);
				continue;
			}
			if (ProcSt25[K] != 1) continue;
			// (shown beside the door's point: first a walk to it, its way not begun)
			if (ProcEnter25.IsValidIndex(K) && ProcEnter25[K])
			{
				if (bProcHold25) { F->Line.Reset(); continue; }
				if (FVector::Dist2D(F->Pos, ProcIn25) < 20.f) { ProcEnter25[K] = 0; F->Line.Reset(); }
				else { F->Line = { Ground(ProcIn25) }; F->Speed = RDL25dWalk; F->MoveClip = TEXT("Walk"); continue; }
			}
			if (K == 0)
			{
				if (!bProcLeaderOut25)
				{
					const FVector Dir = DirAt(ProcS25[0], 1.f);
					const bool bHeld = bProcHold25 || HerIn(*F, Dir) || DoorWait(*F, ProcS25[0], Dir);
					if (bHeld) { ++ProcHolds25; F->Line.Reset(); continue; }
					ProcS25[0] = FMath::Min(ProcS25[0] + RDL25dWalk * Dt, 0.f);
					MoveTo(*F, ProcWay25(ProcS25[0]), 0);
					if (ProcS25[0] >= 0.f && FVector::Dist2D(F->Pos, ProcDoor25) < 40.f)
					{
						bProcLeaderOut25 = true;
						WalkFig(*F, E.At, RDL25dWalk, TEXT("Walk"));
						Trail.Reset(); Trail.Add(ProcDoor25); TrailLen = 0.f;
					}
					continue;
				}
				// (the list of 2026-12-17, PR 8 (rd.Smooth29): his way since the trail's last point counted too; the trail alone grew in steps of
				// 20 cm, and every walker behind caught up and stood four times a second)
				ProcS25[0] = RDSmooth29LeaderS(TrailLen, Trail.Num() ? Trail.Last() : F->Pos, F->Pos);
				// (held for her: his way kept aside, he stands; given back once she has gone)
				const FVector Dir = F->Line.Num() > 0 ? (F->Line[0] - F->Pos).GetSafeNormal2D() : (ProcLine25.Num() > 0 ? (ProcLine25[0] - F->Pos).GetSafeNormal2D() : FVector::ZeroVector);
				const bool bHeld = bProcHold25 || (!Dir.IsNearlyZero() && HerIn(*F, Dir));
				if (bHeld && F->Line.Num() > 0) { ProcLine25 = F->Line; F->Line.Reset(); }
				else if (!bHeld && ProcLine25.Num() > 0) { F->Line = MoveTemp(ProcLine25); ProcLine25.Reset(); F->Speed = RDL25dWalk; F->MoveClip = TEXT("Walk"); }
				if (bHeld) ++ProcHolds25;
				if (E.State == 0 && !bHeld && F->Line.Num() == 0 && ProcLine25.Num() == 0)
				{
					E.State = 1; E.StateAt = T; F->StandClip = TEXT("Idle");
					const TArray<FString> Ls = G->EventLinesOf24(TEXT("hymn"));
					if (Ls.Num()) SayFig(*F, Ls[(int32)(H(0x9D, (uint32)G->GetTownDay()) % (uint32)Ls.Num())], 8.f);
				}
				continue;
			}
			// (a follower: up to the gap behind the one before, never past it)
			const float Want = ProcS25[K - 1] - RDL25dGap;
			const FVector Dir = DirAt(ProcS25[K], 1.f);
			const bool bHeld = bProcHold25 || HerIn(*F, Dir) || DoorWait(*F, ProcS25[K], Dir);
			if (bHeld) { ++ProcHolds25; RDSmooth29ProcHeld(this, K); }
			// (the list of 2026-12-17, PR 8 (rd.Smooth29): the one before's speed kept and the gap's error eased, not caught up at 110 cm/s and stood)
			else if (RDSmooth29On()) ProcS25[K] = RDSmooth29ProcFollow(this, K, ProcS25[K], ProcS25[K - 1], RDL25dGap, RDL25dCatch, Dt);
			else if (Want > ProcS25[K]) ProcS25[K] = FMath::Min(ProcS25[K] + RDL25dCatch * Dt, Want);
			MoveTo(*F, ProcWay25(ProcS25[K]), K);
		}
		if (E.State == 1 && T - E.StateAt > 15.f) TurnBack();          // (a while across the square, then back the way they came)
	}
	else
	{
		// ---- back: the last out the first in, each kept the gap from the one before it on the way back (no one walks through another)
		int32 Next = -1;
		for (int32 K = Nw - 1; K >= 0; --K)
		{
			FRDSqFig24* F = Fig(E.Figs[K]);
			if (!F) { ProcSt25[K] = 3; continue; }
			if (ProcSt25[K] == 2)
			{
				// (at its way's end inside the door: taken away only where she cannot see it)
				if (!Seen25(F->Pos, RDL25dBody * F->Scale))
				{
					if (ProcLeave25.IsValidIndex(K) && ProcLeave25[K] >= 0) ++ProcGoneAside25;
					GoneFig(*F); ProcSt25[K] = 3; ++ProcVanished25;
					continue;
				}
				// (seen there, through the open doorway: on to the building's nearest point beside it she cannot see, taken away there)
				if (ProcLeave25.IsValidIndex(K))
				{
					int32& Lv = ProcLeave25[K];
					if (!ProcHide25.IsValidIndex(Lv) || Seen25(ProcHide25[Lv], RDL25dBody * F->Scale))
						Lv = ProcHide25.IndexOfByPredicate([&](const FVector& P) { return !Seen25(P, RDL25dBody * F->Scale); });
					if (ProcHide25.IsValidIndex(Lv) && FVector::Dist2D(F->Pos, ProcHide25[Lv]) > 15.f)
					{
						F->Line = { Ground(ProcHide25[Lv]) }; F->Speed = RDL25dWalk; F->MoveClip = TEXT("Walk");
					}
				}
				Next = K;
				continue;
			}
			if (ProcSt25[K] != 1) continue;
			const float Floor = Next >= 0 ? ProcS25[Next] + RDL25dGap : -ProcDepth25;
			const FVector Dir = DirAt(ProcS25[K], -1.f);
			const bool bHeld = bProcHold25 || HerIn(*F, Dir) || DoorWait(*F, ProcS25[K], Dir);
			if (bHeld) ++ProcHolds25;
			else if (ProcS25[K] > Floor) ProcS25[K] = FMath::Max(ProcS25[K] - RDL25dWalk * Dt, Floor);
			MoveTo(*F, ProcWay25(ProcS25[K]), K);
			// (PR #281's review: with rd.Smooth29 a standing walker keeps its line only past 30 cm (MoveTo), so one that stopped 20 to 30 cm short
			// of the end never came within 20 and stood in the doorway; its end is the stand margin then)
			if (ProcS25[K] <= -ProcDepth25 + 1.f && FVector::Dist2D(F->Pos, ProcWay25(-ProcDepth25)) < (RDSmooth29On() ? 32.f : 20.f)) { ProcSt25[K] = 2; F->Line.Reset(); }
			Next = K;
		}
	}
	// ---- the nearest two apart (tests: the event's MinGap), the capsules, the end
	bool bAny = false;
	for (int32 K = 0; K < Nw; ++K)
	{
		if (ProcSt25[K] != 3) bAny = true;
		if (K == 0 || (ProcSt25[K] != 1 && ProcSt25[K] != 2) || (ProcSt25[K - 1] != 1 && ProcSt25[K - 1] != 2)) continue;
		const FRDSqFig24* A = Fig(E.Figs[K]); const FRDSqFig24* B = Fig(E.Figs[K - 1]);
		if (A && B) E.MinGap = FMath::Min(E.MinGap, FVector::Dist2D(A->Pos, B->Pos));
	}
	if (!bAny) { Finish(TEXT("back in the chapel")); return; }
	Caps(false);
}

TArray<FString> ARDSquare24::ProcLines25() const
{
	TArray<FString> Out;
	const FRDSqEvent24* E = nullptr;
	for (const FRDSqEvent24& Ev : Events) if (Ev.Kind == TEXT("procession")) E = &Ev;
	const ARDDungeonGenerator* G = Gen.Get();
	Out.Add(FString::Printf(TEXT("proc|%d|%.0f|%.0f|%.0f|%.0f|%d|%d|%d|%d|%d|%.0f|%d|%d|%d"), E ? (E->End >= 0.f ? -1 : E->State) : -2, ProcDoor25.X, ProcDoor25.Y, ProcIn25.X, ProcIn25.Y,
		ProcHolds25, ProcVanished25, ProcVanishedSeen25, ProcShownSeen25, RDProcession25On() ? 1 : 0, ProcDepth25, ProcHide25.Num(), ProcShownAside25, ProcGoneAside25));
	if (!E || ProcS25.Num() != E->Figs.Num()) return Out;
	for (int32 K = 0; K < E->Figs.Num(); ++K)
	{
		const FRDSqFig24* F = Figs.IsValidIndex(E->Figs[K]) && !Figs[E->Figs[K]].bDone ? &Figs[E->Figs[K]] : nullptr;
		bool bCap = false;
		if (F) for (const UCapsuleComponent* C : ProcCaps25)
			if (C && C->GetCollisionEnabled() != ECollisionEnabled::NoCollision && FVector::Dist2D(C->GetComponentLocation(), F->Pos) < 10.f) bCap = true;
		const bool bDrawn = F && F->Body && F->Body->IsVisible();
		Out.Add(FString::Printf(TEXT("pw|%d|%d|%d|%.0f|%.0f|%.0f|%.0f|%.2f|%d|%d|%u|%s|%d"), K, F ? F->Id : -1, (int32)ProcSt25[K], ProcS25[K],
			F ? F->Pos.X : 0.f, F ? F->Pos.Y : 0.f, F ? F->Pos.Z : 0.f, F ? F->Fade : 0.f, bDrawn ? 1 : 0, bDrawn && Seen25(F->Pos, RDL25dBody * F->Scale) ? 1 : 0,
			F ? LookKey25(F->Def) : 0u, F && G && G->Townsfolk.IsValidIndex(F->Def) ? *G->Townsfolk[F->Def].Name.ToString() : TEXT("-"), bCap ? 1 : 0));
	}
	return Out;
}

// ================================================================================================ the tests' side
TArray<FString> URDList25dLib::GetSolids25(ARDDungeonGenerator* Gen)
{
	TArray<FString> Out;
	const ARDCrowd24* C = Gen ? Gen->Crowd24.Get() : nullptr;
	if (!C) { Out.Add(FString::Printf(TEXT("none|%d"), RDSolid25On() ? 1 : 0)); return Out; }
	for (int32 K = 0; K < C->Solids25.Num(); ++K)
	{
		const UBoxComponent* B = C->Solids25[K];
		if (!B || !C->SolidKinds25.IsValidIndex(K)) continue;
		const bool bOn = B->GetCollisionEnabled() != ECollisionEnabled::NoCollision;
		if (!bOn) continue;
		const FVector P = B->GetComponentLocation(), X = B->GetScaledBoxExtent();
		Out.Add(FString::Printf(TEXT("solid|%s|%d|%.0f|%.0f|%.0f|%.1f|%.0f|%.0f|%.0f|%d|%d|%d"), *C->SolidKinds25[K].ToString(), C->SolidIds25[K], P.X, P.Y, P.Z, B->GetComponentRotation().Yaw,
			X.X, X.Y, X.Z, bOn ? 1 : 0, (int32)B->GetCollisionResponseToChannel(ECC_Camera), (int32)B->GetCollisionResponseToChannel(ECC_Pawn)));
	}
	return Out;
}

int32 URDList25dLib::HoldPassers25(ARDDungeonGenerator* Gen, bool bHold)
{
	ARDCrowd24* C = Gen ? Gen->Crowd24.Get() : nullptr;
	if (!C || !C->GetWorld()) return 0;
	const float Now = C->GetWorld()->GetTimeSeconds();
	int32 N_ = 0;
	for (FRDShopCart24& Ct : C->Carts24)
	{
		if (bHold) { if (!RDL25dCartSpeeds.Contains(Ct.Id)) RDL25dCartSpeeds.Add(Ct.Id, Ct.Speed); Ct.Speed = 0.f; ++N_; }
		else if (const float* Sv = RDL25dCartSpeeds.Find(Ct.Id)) { Ct.Speed = *Sv; ++N_; }
	}
	if (!bHold) RDL25dCartSpeeds.Reset();
	for (FRDCrowdMember24& M : C->Members)
		if (M.Kind == 3) { M.AsideUntil = bHold ? Now + 1e5f : 0.f; ++N_; }
	return N_;
}

FString URDList25dLib::ForceStuck25(ARDDungeonGenerator* Gen, FVector Near, int32 N)
{
	ARDSection* S = Gen ? Gen->GetSection(FIntPoint::ZeroValue) : nullptr;
	if (!S || !Gen->GetWorld()) return TEXT("no town section");
	ReleaseStuck25(Gen);
	N = FMath::Clamp(N, 2, 3);
	// ---- a lane: seven walkable tiles of open ground in a line, joined as the paths join them, the most of its sides walled, near Near
	const FIntRect Sq = S->TownSquare;
	const int32 Ext = 30;
	FIntPoint BestT(-1, -1); FIntPoint BestAx(1, 0); int32 BestWalls = -1; float BestD = MAX_flt;
	for (int32 X = Sq.Min.X - Ext; X < Sq.Max.X + Ext; ++X)
		for (int32 Y = Sq.Min.Y - Ext; Y < Sq.Max.Y + Ext; ++Y)
			for (const FIntPoint Ax : { FIntPoint(1, 0), FIntPoint(0, 1) })
			{
				const FIntPoint T(X, Y), Sd(Ax.Y, Ax.X);
				bool bOk = true; int32 Walls = 0;
				for (int32 K = -3; K <= 3 && bOk; ++K)
				{
					const FIntPoint Q = T + Ax * K;
					const FVector W = S->LocalToWorld(Q);
					if (!S->IsWalkable(Q) || S->TownBuildingAt(W) >= 0 || !S->InsideTownBorder(FVector2D(W.X, W.Y))) bOk = false;
					if (FMath::Abs(K) <= 2) Walls += (!S->IsWalkable(Q + Sd) ? 1 : 0) + (!S->IsWalkable(Q - Sd) ? 1 : 0);
				}
				if (!bOk) continue;
				const float D = FVector::Dist2D(S->LocalToWorld(T), Near);
				if (Walls > BestWalls || (Walls == BestWalls && D < BestD)) { BestWalls = Walls; BestD = D; BestT = T; BestAx = Ax; }
			}
	if (BestWalls < 0) return TEXT("no lane of seven walkable tiles of open ground");
	const FVector Pm3 = S->LocalToWorld(BestT - BestAx * 3), Pm2 = S->LocalToWorld(BestT - BestAx * 2), Pp2 = S->LocalToWorld(BestT + BestAx * 2), Pp3 = S->LocalToWorld(BestT + BestAx * 3);
	{
		const TArray<FVector> Way = S->FindPathWorld(Pm3, Pp3);
		if (Way.Num() == 0 || Way.Num() > 9) return FString::Printf(TEXT("the lane's ends not joined straight (%d points)"), Way.Num());
	}
	RDL25dLaneA = Pm2; RDL25dLaneB = Pp2; RDL25dLaneWalls = BestWalls;
	// ---- the walkers: the town's people awake in its streets, the nearest the lane first
	TArray<TPair<float, ARDTownsfolk*>> Cs;
	for (ARDTownsfolk* T : Gen->TownPeople)
	{
		if (!IsValid(T) || T->IsHidden() || T->IsSleeping() || T->IsInBed() || T->bRoadWalker || T->bPave22 || T->bMilitia22 || T->IsFighting()) continue;
		if (T->TownRole == ERDTownRole::Preacher || T->Work24Away != 0) continue;
		if (FVector::Dist2D(T->GetActorLocation(), S->LocalToWorld(BestT)) > 20000.f) continue;
		Cs.Add(TPair<float, ARDTownsfolk*>(FVector::Dist2D(T->GetActorLocation(), S->LocalToWorld(BestT)), T));
	}
	if (Cs.Num() < N) return FString::Printf(TEXT("only %d townsfolk to force"), Cs.Num());
	Cs.Sort([](const TPair<float, ARDTownsfolk*>& A, const TPair<float, ARDTownsfolk*>& B) { return A.Key < B.Key; });
	// (A at one end and B at the other walk into each other; C started 25 cm inside B on A's side, walking out past B's back)
	const FVector Ax3 = FVector((float)BestAx.X, (float)BestAx.Y, 0.f);
	const FVector Starts[3] = { Pm2, Pp2, Pp2 - Ax3 * 25.f };
	const FVector Goals[3] = { Pp2, Pm2, Pp3 };
	for (int32 K = 0; K < N; ++K)
	{
		ARDTownsfolk* T = Cs[K].Value;
		const FVector L = T->GetActorLocation();
		T->SetActorLocation(FVector(Starts[K].X, Starts[K].Y, L.Z), false, nullptr, ETeleportType::TeleportPhysics);
		T->SetActorRotation(FRotator(0.f, (Goals[K] - Starts[K]).Rotation().Yaw, 0.f));
		T->ForceWalk25(Goals[K]);
		RDL25dForced.Add(T);
	}
	UE_LOG(LogRDList25d, Log, TEXT("RDSTUCK25 forced %d walkers into a lane at (%.0f, %.0f) along (%d, %d), %d of its 10 sides walled"), N, S->LocalToWorld(BestT).X, S->LocalToWorld(BestT).Y,
		BestAx.X, BestAx.Y, BestWalls);
	return FString();
}

int32 URDList25dLib::ReleaseStuck25(ARDDungeonGenerator* Gen)
{
	int32 N_ = 0;
	for (const TWeakObjectPtr<ARDTownsfolk>& T : RDL25dForced) if (ARDTownsfolk* P = T.Get()) { P->EndForced25(); ++N_; }
	RDL25dForced.Reset();
	return N_;
}

TArray<FString> URDList25dLib::GetWalkers25(ARDDungeonGenerator* Gen, bool bAll)
{
	TArray<FString> Out;
	if (!Gen || !Gen->GetWorld()) return Out;
	const float Now = Gen->GetWorld()->GetTimeSeconds();
	for (int32 I = 0; I < Gen->TownPeople.Num(); ++I)
	{
		const ARDTownsfolk* T = Gen->TownPeople[I];
		if (!IsValid(T) || !(T->bForced25 || (bAll && T->PathNum25() > 0))) continue;
		const FVector L = T->GetActorLocation();
		Out.Add(FString::Printf(TEXT("walker|%d|%s|%.0f|%.0f|%.0f|%.0f|%.2f|%.2f|%.2f|%.2f|%d|%d|%d|%d"), I, *T->Title.Replace(TEXT("|"), TEXT("/")), L.X, L.Y, T->Goal25.X, T->Goal25.Y,
			T->Reached25 >= 0.f ? T->Reached25 - T->Forced25T : -1.f, T->Forced25T, T->Held25Now(Now), T->Held25Ever, T->Unsticks25, T->Turned25, T->PathNum25(), T->bForced25 ? 1 : 0));
	}
	Out.Add(FString::Printf(TEXT("lane|%.0f|%.0f|%.0f|%.0f|%d"), RDL25dLaneA.X, RDL25dLaneA.Y, RDL25dLaneB.X, RDL25dLaneB.Y, RDL25dLaneWalls));
	return Out;
}

TArray<FString> URDList25dLib::GetProcession25(ARDDungeonGenerator* Gen)
{
	const ARDSquare24* Q = Gen ? Gen->Square24.Get() : nullptr;
	if (!Q) return { TEXT("proc|-3") };
	return Q->ProcLines25();
}

bool URDList25dLib::HoldProcession25(ARDDungeonGenerator* Gen, bool bHold)
{
	ARDSquare24* Q = Gen ? Gen->Square24.Get() : nullptr;
	if (!Q) return false;
	Q->bProcHold25 = bHold;
	return true;
}
