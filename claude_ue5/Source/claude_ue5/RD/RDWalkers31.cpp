// The list of 2026-12-24 (docs/improvements31.txt; the plan docs/improvements31_plan.md), PR 10 and PR 15: the walkers of the cities' main streets:
//   "steampunk clankers walking around Ashenreach" and Kethrys Spire's ethereal creatures (see RDWalkers31.h).
//   - Where: the main streets out of the square, the wanderers' own (ARDSection::WanderWays25: a street's middle, from the square to near the wall),
//     each walker a stretch of its own, so no two meet. The stretch is tested at the walker's own radius and height, not the wanderers' 30 cm: the
//     street's ground under its middle and two rings round it, and a box of its size against the world's static things; the place moved aside where the
//     street's middle is not free, the longest free piece kept, straightened with the same test. None on the wagon's way through the square.
//   - A clanker walks to and fro, turning on the spot at the ends; its clip runs at its speed's rate, so a foot on the ground stays there. It gives way:
//     to her, a townsperson, the wagon before it; nobody comes: it turns round and goes the other way (rd.WalkerWait31 s; 5 s for people). The
//     crowd's walkers (no collision of their own) are moved aside round it. A capsule stops her and people; it is never moved into her, and should she
//     be shut in all round by it and what stands there, it lets her through till she is clear.
//   - A creature goes round and round its stretch, passes through everything and is passed through: no collision, not a monster, not a target.
//   - Made and taken only where she cannot see it (her view's cone and 12 degrees, five points of its body, the world's static things between). Farther
//     than rd.WalkerSleep31M it stands still, its pose with it; past 2.5 times that it is not drawn. Out of the ray tracing scene past rd.NpcRT31, as the
//     town's people (the creatures always: a glow, no body). Steam only while a vent blows and she is within rd.WalkerSteam31M.
//   - rd.Walkers31 0: none (at once); rd.City31's bit of the town must be on too.
#include "RD/RDWalkers31.h"
#include "RD/RDCity31.h"
#include "RD/RDCrowd24.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDHorseAnim.h"
#include "RD/RDList25h.h"
#include "RD/RDSection.h"
#include "RD/RDTown.h"
#include "Algo/Reverse.h"
#include "Animation/AnimSequenceBase.h"
#include "AnimationRuntime.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDWalkers31, Log, All);

bool RDCity31On(int32 Plan);

namespace
{
	TAutoConsoleVariable<int32> CVarRDWalkers31(TEXT("rd.Walkers31"), 1,
		TEXT("The list of 2026-12-24: Ashenreach's clankers and Kethrys Spire's creatures of light on the main streets (1), or none (0); the town's bit of rd.City31 must be on"));
	TAutoConsoleVariable<float> CVarRDWalkerSleep31(TEXT("rd.WalkerSleep31M"), 90.f,
		TEXT("The list of 2026-12-24: a clanker or creature farther than this from her stands still (m, 90); past 2.5 times it, not drawn"));
	TAutoConsoleVariable<float> CVarRDWalkerSteam31(TEXT("rd.WalkerSteam31M"), 40.f,
		TEXT("The list of 2026-12-24: the clankers' vents steam only within this of her (m, 40)"));
	TAutoConsoleVariable<float> CVarRDWalkerWait31(TEXT("rd.WalkerWait31"), 8.f,
		TEXT("The list of 2026-12-24: a clanker waits this long for her to leave its way, then turns round (s, 8)"));

	/** her capsule's radius and half height; the time out of her sight before one is taken; a step into walking and out of it (cm/s2) */
	constexpr float RDW31SetOff = 0.35f;            // (s: the walk's blend from standing)
	constexpr float RDW31HerR = 34.f, RDW31HerHH = 88.f, RDW31Hold = 1.f, RDW31Accel = 140.f, RDW31FolkWait = 5.f;
	constexpr int32 RDW31LogMax = 600;

	float RDW31Yaw(const FVector& D) { return FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)); }
	float RDW31Len(const TArray<FVector>& P, bool bLoop)
	{
		float L = 0.f;
		for (int32 I = 1; I < P.Num(); ++I) L += FVector::Dist2D(P[I - 1], P[I]);
		return bLoop && P.Num() > 2 ? L + FVector::Dist2D(P.Last(), P[0]) : L;
	}
	const APawn* RDW31Her(const UObject* Ctx) { const APlayerController* PC = UGameplayStatics::GetPlayerController(Ctx, 0); return PC ? PC->GetPawn() : nullptr; }
	bool RDW31OnTile(const ARDSection* Sec, const FVector& P) { return Sec->TownSquare.Contains(Sec->WorldToLocal(P)); }
}

ARDWalkers31::ARDWalkers31()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

void ARDWalkers31::Init(ARDDungeonGenerator* InGen, ARDSection* InSection, uint32 InSeed)
{
	Gen = InGen; Section = InSection; Seed = InSeed; Key = GroundKey(); KeySince = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
}

float ARDWalkers31::Rand01(FRDWalker31& W, uint32 Salt) const
{
	return (float)(HashCombine(HashCombine(Seed ^ Salt, GetTypeHash(W.Id)), GetTypeHash(++W.Draws * 2654435761u)) % 100003u) / 100003.f;
}

/** what the lanes were made for: the street's ground (its things, posts, places of work) and the wagon's way */
void ARDWalkers31::InitVillage32(ARDDungeonGenerator* InGen, int32 InVillage, int32 InPlan, const TArray<TArray<FVector>>& InLanes, uint32 InSeed)
{
	Gen = InGen; Village32 = InVillage; Plan32 = InPlan; Lanes32 = InLanes; Seed = InSeed; Key = 1u; KeySince = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
}

float ARDWalkers31::GroundAt(const FVector2D& P) const
{
	if (Village32 < 0) return Section->CrowdGroundZ24(P);
	// (a village's paving over the ground: the highest walked thing under its feet within a step of the ground)
	const float G = Gen->WildGroundZ(FVector(P.X, P.Y, 0.0));
	FHitResult H; FCollisionObjectQueryParams Op; Op.AddObjectTypesToQuery(ECC_WorldStatic);
	FCollisionQueryParams Qp(SCENE_QUERY_STAT(RDWalkers32Ground), false, this);
	return GetWorld()->LineTraceSingleByObjectType(H, FVector(P.X, P.Y, G + 45.f), FVector(P.X, P.Y, G - 20.f), Op, Qp) ? (float)FMath::Max(H.ImpactPoint.Z, (double)G) : G;
}

uint32 ARDWalkers31::GroundKey() const
{
	if (Village32 >= 0) return 1u;
	const ARDSection* Sec = Section.Get(); const ARDDungeonGenerator* G = Gen.Get();
	if (!Sec || !G) return 0;
	const ARDCrowd24* C = G->Crowd24;
	return HashCombine(Sec->WanderKey25(), C && C->bMain24 ? HashCombine(GetTypeHash(FMath::RoundToInt(C->MainIn24)), GetTypeHash(FMath::RoundToInt(C->MainOut24))) : 1u);
}

void ARDWalkers31::Note(const TCHAR* Ev, const FRDWalker31& W, bool bSeen)
{
	Events.Add(FString::Printf(TEXT("%d|%.2f|%s|%d|%.0f|%.0f|%.0f|%d"), EventBase + Events.Num(), GetWorld()->GetTimeSeconds(), Ev, W.Id, W.Pos.X, W.Pos.Y, W.Pos.Z, bSeen ? 1 : 0));
	if (Events.Num() > RDW31LogMax) { const int32 Drop = Events.Num() - RDW31LogMax; Events.RemoveAt(0, Drop); EventBase += Drop; }
}

// ================================================================================================ the lanes
bool ARDWalkers31::Free(const FVector& P, float R, float Low, float High) const
{
	const ARDSection* Sec = Section.Get(); const ARDDungeonGenerator* G = Gen.Get(); const UWorld* Wd = GetWorld();
	if (Village32 >= 0 && G && Wd)
	{
		// (the list of 2026-12-25, PR 13: level enough under it, nothing standing where its body goes)
		const float Z = GroundAt(FVector2D(P));
		for (int32 K = 0; K < 8; ++K) if (FMath::Abs(GroundAt(FVector2D(P) + FVector2D(FMath::Cos(K * UE_PI / 4.f), FMath::Sin(K * UE_PI / 4.f)) * R) - Z) > 10.f + R * 0.15f) return false;
		const float Lo = FMath::Max(Low, 60.f + R * 0.3f);
		FCollisionObjectQueryParams Op; Op.AddObjectTypesToQuery(ECC_WorldStatic); Op.AddObjectTypesToQuery(ECC_WorldDynamic);
		return !Wd->OverlapAnyTestByObjectType(FVector(P.X, P.Y, Z + (Lo + High) * 0.5f), FQuat::Identity, Op, FCollisionShape::MakeBox(FVector(R * 0.9f, R * 0.9f, FMath::Max((High - Lo) * 0.5f, 10.f))), FCollisionQueryParams(SCENE_QUERY_STAT(RDWalkers32Free), false, this));
	}
	if (!Sec || !G || !Wd || RDW31OnTile(Sec, P)) return false;
	// (the street's own rule under its middle and round it: tiles, footprints, spots, posts, doorways; the outer ring 15 cm in, that rule's own
	// radius being 30)
	if (!Sec->WanderWhy25(P, 30.f, false).IsEmpty()) return false;
	const int32 Rings = R > 90.f ? 2 : 1;
	for (int32 Ri = 1; Ri <= Rings; ++Ri)
	{
		const float Rr = FMath::Max(R - 15.f, 20.f) * Ri / Rings;
		for (int32 K = 0; K < 8; ++K)
		{
			const float A = K * UE_PI / 4.f;
			const FVector Q = P + FVector(FMath::Cos(A) * Rr, FMath::Sin(A) * Rr, 0.f);
			if (RDW31OnTile(Sec, Q) || !Sec->WanderWhy25(Q, 30.f, false).IsEmpty()) return false;
		}
	}
	if (const ARDCrowd24* C = G->Crowd24; C && C->bMain24)
	{
		const FVector D = P - C->MainA24;
		const float Al = FVector::DotProduct(D, C->MainDir24), La = FMath::Abs(FVector::DotProduct(D, FVector(-C->MainDir24.Y, C->MainDir24.X, 0.f)));
		if (Al > C->MainIn24 - 250.f - R && Al < C->MainOut24 + 250.f + R && La < 200.f + R) return false;
	}
	// (its own size, from over the kerbs to its top: arches, signs, awnings, the city's set pieces)
	const float Z = Sec->CrowdGroundZ24(FVector2D(P)), Lo = FMath::Max(Low, 55.f);
	FCollisionObjectQueryParams Op; Op.AddObjectTypesToQuery(ECC_WorldStatic);
	FCollisionQueryParams Qp(SCENE_QUERY_STAT(RDWalkers31Free), false);
	return !Wd->OverlapAnyTestByObjectType(FVector(P.X, P.Y, Z + (Lo + High) * 0.5f), FQuat::Identity, Op, FCollisionShape::MakeBox(FVector(R * 0.9f, R * 0.9f, FMath::Max((High - Lo) * 0.5f, 10.f))), Qp);
}

/** W.Lane holds its stretch of the street's middle: made its lane, or false (no 15 m of it free) */
bool ARDWalkers31::MakeLane(FRDWalker31& W) const
{
	const ARDDungeonGenerator* G = Gen.Get(); const ARDSection* Sec = Section.Get();
	if (!G || !Ready32() || !G->WalkerKinds31.IsValidIndex(W.Kind) || W.Lane.Num() < 2) return false;
	const FRDWalkerKind31& K = G->WalkerKinds31[W.Kind];
	const float Sc = K.Scale, Side = K.Loop * Sc, R = K.Radius * Sc + Side, Lo = K.Low * Sc - K.Hover, Hi = K.Height * Sc + K.Hover;
	// ---- a point each 1.5 m of the street's middle, moved aside where it is not free
	TArray<FVector> Fine;
	for (int32 I = 1; I < W.Lane.Num(); ++I)
	{
		const int32 Ns = FMath::Max(1, FMath::RoundToInt(FVector::Dist2D(W.Lane[I - 1], W.Lane[I]) / 150.f));
		for (int32 J = (I == 1 ? 0 : 1); J <= Ns; ++J) Fine.Add(FMath::Lerp(W.Lane[I - 1], W.Lane[I], (float)J / Ns));
	}
	TArray<FVector> Best, Run; float Last = 0.f;
	auto Take = [&]() { if (RDW31Len(Run, false) > RDW31Len(Best, false)) Best = Run; Run.Reset(); };
	for (int32 I = 0; I < Fine.Num(); ++I)
	{
		const FVector T = (Fine[FMath::Min(I + 2, Fine.Num() - 1)] - Fine[FMath::Max(I - 2, 0)]).GetSafeNormal2D(), Rt(-T.Y, T.X, 0.f);
		bool bGot = false;
		// (the last one's own place aside first, then nearer the middle, then out)
		for (const float Of : { Last, 0.f, 50.f, -50.f, 100.f, -100.f, 150.f, -150.f, 200.f, -200.f })
		{
			if (Run.Num() > 0 && FMath::Abs(Of - Last) > 101.f) continue;
			const FVector P = Fine[I] + Rt * Of;
			if (!Free(P, R, Lo, Hi)) continue;
			Run.Add(P); Last = Of; bGot = true;
			break;
		}
		if (!bGot) Take();
	}
	Take();
	if (RDW31Len(Best, false) < 1500.f) return false;
	// ---- straightened: on to the farthest point reached in one straight line, every 50 cm of it free
	auto SegFree = [&](int32 I0, int32 I1)
	{
		const FVector &A = Best[I0], &B = Best[I1];
		// (the points between already on it: each was tested, 1.5 m apart, a body wider than that)
		bool bOn = I1 == I0 + 1 ? FVector::Dist2D(A, B) < 151.f : true;
		for (int32 I = I0 + 1; I < I1 && bOn; ++I) bOn = FMath::PointDistToSegment(FVector(Best[I].X, Best[I].Y, 0.f), FVector(A.X, A.Y, 0.f), FVector(B.X, B.Y, 0.f)) < 4.f;
		if (bOn) return true;
		const int32 Ns = FMath::Max(1, FMath::CeilToInt(FVector::Dist2D(A, B) / 50.f));
		for (int32 I = 0; I <= Ns; ++I) if (!Free(FMath::Lerp(A, B, (float)I / Ns), R, Lo, Hi)) return false;
		return true;
	};
	TArray<FVector> Line; Line.Add(Best[0]);
	for (int32 I = 0; I < Best.Num() - 1;)
	{
		int32 To = I + 1;
		for (const int32 Hop : { 64, 24, 12, 6, 3, 2 }) if (I + Hop < Best.Num() && SegFree(I, I + Hop)) { To = I + Hop; break; }
		// (a step to the next one not free between: the line ends there, the longer side kept)
		if (To == I + 1 && !SegFree(I, To))
		{
			if (RDW31Len(Line, false) >= 1500.f) break;
			Line.Reset();
		}
		Line.Add(Best[To]); I = To;
	}
	if (Line.Num() < 2 || RDW31Len(Line, false) < 1500.f) return false;
	if (Side <= 0.f) { W.Lane = Line; W.bLoop = false; }
	else
	{
		// (round and round: a side's length off both ends, then out on its right, a half circle, back on its left, a half circle: all within
		// what was tested)
		auto Trim = [&]()
		{
			float Cut = Side;
			while (Line.Num() > 2 && FVector::Dist2D(Line.Last(), Line[Line.Num() - 2]) <= Cut) { Cut -= FVector::Dist2D(Line.Last(), Line[Line.Num() - 2]); Line.Pop(); }
			const FVector E = Line[Line.Num() - 2];
			Line.Last() += (E - Line.Last()).GetSafeNormal2D() * Cut;
			Algo::Reverse(Line);
		};
		Trim(); Trim();
		auto Off = [&](int32 I) { const FVector T = (Line[FMath::Min(I + 1, Line.Num() - 1)] - Line[FMath::Max(I - 1, 0)]).GetSafeNormal2D(); return FVector(-T.Y, T.X, 0.f) * Side; };
		TArray<FVector> Lp;
		for (int32 I = 0; I < Line.Num(); ++I) Lp.Add(Line[I] + Off(I));
		for (int32 J = 1; J < 8; ++J) { const FVector O = Off(Line.Num() - 1); const float A = J * UE_PI / 8.f; Lp.Add(Line.Last() + O * FMath::Cos(A) + FVector(O.Y, -O.X, 0.f) * FMath::Sin(A)); }
		for (int32 I = Line.Num() - 1; I >= 0; --I) Lp.Add(Line[I] - Off(I));
		for (int32 J = 1; J < 8; ++J) { const FVector O = -Off(0); const float A = J * UE_PI / 8.f; Lp.Add(Line[0] + O * FMath::Cos(A) + FVector(O.Y, -O.X, 0.f) * FMath::Sin(A)); }
		W.Lane = Lp; W.bLoop = true;
	}
	for (FVector& P : W.Lane) P.Z = GroundAt(FVector2D(P));
	W.LaneLen = RDW31Len(W.Lane, W.bLoop);
	return true;
}

/** which walker on which stretch of which street: the biggest first, each to the street with the most room left for one more */
void ARDWalkers31::Plan()
{
	const ARDDungeonGenerator* G = Gen.Get(); const ARDSection* Sec = Section.Get();
	Waiting.Reset(); PlanAt = 0; NoRoom = 0;
	if (Village32 >= 0 && G)
	{
		// (a village's: a walker a lane, the kinds of its city by its seed, none over a man's width and a half to a side)
		TArray<int32> Ks; for (int32 K = 0; K < G->WalkerKinds31.Num(); ++K) if (const FRDWalkerKind31& Kd = G->WalkerKinds31[K]; Kd.Plan == Plan32 && Kd.Mesh && Kd.Walk && (Kd.Radius + Kd.Loop) * Kd.Scale <= 260.f) Ks.Add(K);
		FRandomStream Rs((int32)Seed); for (int32 J = Ks.Num() - 1; J > 0; --J) Ks.Swap(J, Rs.RandRange(0, J));
		for (int32 I = 0; I < Lanes32.Num() && Ks.Num() > 0; ++I) { FRDWalker31 W; W.Id = I + 1; W.Kind = Ks[I % Ks.Num()]; W.Way = I; W.Lane = Lanes32[I]; Waiting.Add(W); }
		UE_LOG(LogRDWalkers31, Log, TEXT("RDWALKERS32 village %d: %d planned of %d kinds"), Village32, Waiting.Num(), Ks.Num());
		return;
	}
	if (!G || !Sec) return;
	TArray<FRDWanderWay25> Ways; Sec->WanderWays25(false, Ways);
	TArray<float> Len; TArray<TArray<int32>> On; On.SetNum(Ways.Num());
	for (const FRDWanderWay25& Wy : Ways) Len.Add(RDW31Len(Wy.Centre, false) * (Wy.bMain ? 1.15f : 1.f));
	TArray<int32> All;
	for (int32 K = 0; K < G->WalkerKinds31.Num(); ++K)
		if (const FRDWalkerKind31& Kd = G->WalkerKinds31[K]; Kd.Plan == G->TownPlan && Kd.Mesh && Kd.Walk) for (int32 J = 0; J < Kd.Count; ++J) All.Add(K);
	All.StableSort([G](int32 A, int32 B) { return G->WalkerKinds31[A].Radius * G->WalkerKinds31[A].Scale > G->WalkerKinds31[B].Radius * G->WalkerKinds31[B].Scale; });
	for (const int32 K : All)
	{
		int32 Wb = -1; float Lb = 2500.f;
		for (int32 I = 0; I < Ways.Num(); ++I) if (const float L = Len[I] / (On[I].Num() + 1); L > Lb) { Lb = L; Wb = I; }
		if (Wb < 0) { ++NoRoom; continue; }
		On[Wb].Add(K);
	}
	// (by turns: a street's stretches mixed by the town's seed, so the biggest is not always the nearest the square)
	int32 Id = 0;
	for (int32 I = 0; I < Ways.Num(); ++I)
	{
		FRandomStream Rs((int32)HashCombine(Seed, GetTypeHash(I * 7919)));
		for (int32 J = On[I].Num() - 1; J > 0; --J) On[I].Swap(J, Rs.RandRange(0, J));
		const TArray<FVector>& C = Ways[I].Centre;
		for (int32 J = 0; J < On[I].Num(); ++J)
		{
			FRDWalker31 W; W.Id = ++Id; W.Kind = On[I][J]; W.Way = I;
			// (a tile's gap and its own size between two stretches)
			const int32 A = J * C.Num() / On[I].Num() + (J > 0 ? 1 : 0), B = (J + 1) * C.Num() / On[I].Num() - (J + 1 < On[I].Num() ? 2 : 1);
			for (int32 T = A; T <= B; ++T) if (C.IsValidIndex(T)) W.Lane.Add(C[T]);
			Waiting.Add(W);
		}
	}
	// (one the new plan has no stretch for goes, unseen)
	for (FRDWalker31& O : Walkers) if (!Waiting.ContainsByPredicate([&O](const FRDWalker31& W) { return W.Id == O.Id; })) O.bLeaving = true;
	UE_LOG(LogRDWalkers31, Log, TEXT("RDWALKERS31 %s: %d planned on %d streets (%d without a street)"), *G->TownName, Waiting.Num(), Ways.Num(), NoRoom);
}

FVector ARDWalkers31::At(const FRDWalker31& W, float InS, FVector* Dir) const
{
	const TArray<FVector>& P = W.Lane; const int32 N = P.Num();
	if (N < 2) return W.Pos;
	float Rest = W.bLoop ? FMath::Fmod(FMath::Fmod(InS, W.LaneLen) + W.LaneLen, W.LaneLen) : FMath::Clamp(InS, 0.f, W.LaneLen);
	const int32 Segs = W.bLoop ? N : N - 1;
	for (int32 I = 0; I < Segs; ++I)
	{
		const FVector &A = P[I], &B = P[(I + 1) % N];
		const float L = FVector::Dist2D(A, B);
		if (Rest <= L || I == Segs - 1)
		{
			if (Dir) *Dir = (B - A).GetSafeNormal2D();
			return FMath::Lerp(A, B, L > 0.1f ? FMath::Min(Rest / L, 1.f) : 0.f);
		}
		Rest -= L;
	}
	return P.Last();
}

// ================================================================================================ made and taken out of her sight
bool ARDWalkers31::Seen(const FVector& Foot, float InHeight, float InRadius) const
{
	const UWorld* Wd = GetWorld();
	const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!Wd || !PC || !PC->PlayerCameraManager) return true;          // (no camera known: taken as seen)
	const FVector Cam = PC->PlayerCameraManager->GetCameraLocation(), Fwd = PC->PlayerCameraManager->GetCameraRotation().Vector();
	const float CosHalf = FMath::Cos(FMath::DegreesToRadians(FMath::Min(PC->PlayerCameraManager->GetFOVAngle() * 0.5f + 12.f, 89.f)));
	FCollisionQueryParams Qp(SCENE_QUERY_STAT(RDWalkers31Seen), false, this);
	if (const APawn* Her = PC->GetPawn()) Qp.AddIgnoredActor(Her);
	FCollisionObjectQueryParams Op; Op.AddObjectTypesToQuery(ECC_WorldStatic);
	const FVector Rt = FVector::CrossProduct(FVector::UpVector, Foot - Cam).GetSafeNormal2D() * InRadius * 0.9f;
	const FVector Pts[5] = { FVector(0, 0, InHeight * 0.95f), FVector(0, 0, InHeight * 0.55f), FVector(0, 0, 30.f), Rt + FVector(0, 0, InHeight * 0.6f), -Rt + FVector(0, 0, InHeight * 0.6f) };
	for (const FVector& Of : Pts)
	{
		const FVector P = Foot + Of, D = P - Cam;
		const float L = D.Size();
		if (L > 300.f && FVector::DotProduct(D / L, Fwd) < CosHalf) continue;
		FHitResult H;
		if (!Wd->LineTraceSingleByObjectType(H, Cam, P, Op, Qp) || H.Distance > L - 40.f) return true;
	}
	return false;
}

void ARDWalkers31::Spawn(FRDWalker31& W)
{
	const FRDWalkerKind31& K = Gen->WalkerKinds31[W.Kind];
	const float Now = GetWorld()->GetTimeSeconds();
	USkeletalMeshComponent* B = NewObject<USkeletalMeshComponent>(this);
	B->SetupAttachment(GetRootComponent());
	B->SetSkeletalMeshAsset(K.Mesh);
	B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	B->SetCanEverAffectNavigation(false);
	B->SetGenerateOverlapEvents(false);
	B->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	B->bEnableUpdateRateOptimizations = true;
	B->SetCastShadow(K.bSolid);          // (a creature is a glow: no shadow)
	B->bVisibleInRayTracing = false;
	B->SetRelativeScale3D(FVector(K.Scale));
	B->ComponentTags.Add(TEXT("RDWalker31"));
	B->RegisterComponent();
	B->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	B->SetAnimInstanceClass(URDHorseAnimInstance::StaticClass());
	// (its pose after its step: the generator steps it; posed before it, its clip went on a frame behind at every change of its speed, and its planted foot slid (884 k31g))
	if (Gen.IsValid()) B->AddTickPrerequisiteActor(Gen.Get());
	W.Body = B;
	if (K.bSolid)
	{
		// (upright walls from the ground to its top, not a ball's underside: the round ends lie under the ground and over it)
		UCapsuleComponent* C = NewObject<UCapsuleComponent>(this);
		C->InitCapsuleSize(K.Radius * K.Scale, K.Height * K.Scale * 0.5f + K.Radius * K.Scale);
		C->SetupAttachment(GetRootComponent());
		C->SetMobility(EComponentMobility::Movable);
		C->SetCollisionObjectType(ECC_WorldDynamic);
		C->SetCollisionResponseToAllChannels(ECR_Ignore);
		C->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
		C->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		C->CanCharacterStepUpOn = ECB_No;
		C->SetCanEverAffectNavigation(false);
		C->SetGenerateOverlapEvents(false);
		C->SetHiddenInGame(true);
		C->ComponentTags.Add(TEXT("RDWalker31"));
		C->RegisterComponent();
		W.Cap = C;
	}
	if (K.Candelas > 0.f)
	{
		UPointLightComponent* L = NewObject<UPointLightComponent>(this);
		L->SetupAttachment(GetRootComponent());
		L->SetMobility(EComponentMobility::Movable);
		L->IntensityUnits = ELightUnits::Candelas;
		L->Intensity = K.Candelas; L->LightColor = K.LightColor.ToFColor(true); L->AttenuationRadius = 600.f;
		L->CastShadows = false; L->SpecularScale = 0.1f; L->MaxDrawDistance = 3500.f; L->MaxDistanceFadeRange = 800.f;
		L->RegisterComponent();
		W.Light = L;
	}
	W.Phase = Rand01(W, 0x11u); W.State = 0; W.Since = Now; W.SpeedNow = 0.f; W.StillSince = -1.f; W.Unseen = -1.f;
	W.RestAt = Now + FMath::Lerp((float)K.RestEvery.X, (float)K.RestEvery.Y, Rand01(W, 0x12u)) * (0.3f + 0.7f * Rand01(W, 0x13u));
	Place(W, Now);
	Clip(W, K.Walk, true, K.bSolid ? 0.f : 1.f, 0.f, W.Phase * K.Walk->GetPlayLength());
}

void ARDWalkers31::Remove(int32 I, bool bSeen, const TCHAR* Ev)
{
	FRDWalker31& W = Walkers[I];
	Note(Ev, W, bSeen); ++Gone; if (bSeen) ++GoneSeen;
	for (UNiagaraComponent* N : W.Steam) if (N) N->DestroyComponent();
	if (W.Light) W.Light->DestroyComponent();
	if (W.Cap) W.Cap->DestroyComponent();
	if (W.Body) W.Body->DestroyComponent();
	Walkers.RemoveAt(I);
}

void ARDWalkers31::Clear()
{
	while (Walkers.Num() > 0) Remove(Walkers.Num() - 1, false, TEXT("cleared"));
	Waiting.Reset();
}

// ================================================================================================ a walker's frame
void ARDWalkers31::Clip(FRDWalker31& W, UAnimSequenceBase* A, bool bLoops, float Rate, float Blend, float Start) const
{
	if (URDHorseAnimInstance* An = W.Body && A ? Cast<URDHorseAnimInstance>(W.Body->GetAnimInstance()) : nullptr) An->PlayClip(A, bLoops, Rate, Blend, Start);
}

float ARDWalkers31::ToPass(const FRDWalker31& W, float& Half) const
{
	const FRDWalkerKind31& K = Gen->WalkerKinds31[W.Kind];
	const URDHorseAnimInstance* An = W.Body ? Cast<URDHorseAnimInstance>(W.Body->GetAnimInstance()) : nullptr;
	Half = 0.f;
	if (!An || K.Planted <= 0.f || !K.Walk || An->GetClip() != K.Walk.Get()) return 0.f;
	Half = 0.5f * K.Walk->GetPlayLength() * K.ClipSpeed * K.Scale;
	const float X = FMath::Frac((K.Planted * 0.5f - An->GetPhase()) * 2.f + 2.f) * Half;
	return X > Half - 1.5f ? 0.f : X;          // (a hair past it: there)
}

void ARDWalkers31::Place(FRDWalker31& W, float Now) const
{
	const FRDWalkerKind31& K = Gen->WalkerKinds31[W.Kind];
	const float Up = K.Hover > 0.f ? K.Hover * FMath::Sin((Now / FMath::Max(K.HoverSecs, 0.5f) + W.Phase) * 2.f * UE_PI) : 0.f;
	W.Pos.Z = GroundAt(FVector2D(W.Pos));
	W.Body->SetWorldLocationAndRotation(W.Pos + FVector(0.f, 0.f, Up), FRotator(0.f, W.Yaw, 0.f));
	if (W.Cap) W.Cap->SetWorldLocation(W.Pos + FVector(0.f, 0.f, K.Height * K.Scale * 0.5f));
	if (W.Light) W.Light->SetWorldLocation(W.Pos + FVector(0.f, 0.f, K.LightZ * K.Scale + Up));
}

/** what is in a solid walker's way as it goes to Next along Dir ("" nothing) */
FString ARDWalkers31::Ahead(const FRDWalker31& W, const FVector& Dir, const FVector& Next) const
{
	const ARDDungeonGenerator* G = Gen.Get();
	const FRDWalkerKind31& K = G->WalkerKinds31[W.Kind];
	const float R = K.Radius * K.Scale;
	const FVector Rt(-Dir.Y, Dir.X, 0.f);
	auto InWay = [&](const FVector& P, float Bd, float Reach)
	{
		const FVector D = P - W.Pos; const float Al = FVector::DotProduct(D, Dir), La = FMath::Abs(FVector::DotProduct(D, Rt));
		return FMath::Abs(D.Z) < 400.f && Al > 0.f && Al < R + Bd + Reach && La < R + Bd + 12.f;
	};
	if (const APawn* Her = RDW31Her(this))
	{
		const FVector H = Her->GetActorLocation();
		if (InWay(H, RDW31HerR, 90.f)) return TEXT("her");
		// (beside it: never a step nearer than touching)
		const float D0 = FVector::Dist2D(H, W.Pos), D1 = FVector::Dist2D(H, Next);
		if (FMath::Abs(H.Z - W.Pos.Z) < 400.f && D1 < R + RDW31HerR + 3.f && D1 < D0) return TEXT("her");
	}
	if (Village32 >= 0) for (const TWeakObjectPtr<ARDTownsfolk>& Tw : G->WildVillageFolk15) if (const ARDTownsfolk* T = Tw.Get(); T && !T->IsHidden() && !T->IsWildDead14() && InWay(T->GetActorLocation(), 34.f, 70.f)) return TEXT("a villager");
	if (Village32 < 0) for (const ARDTownsfolk* T : G->TownPeople)
		if (IsValid(T) && !T->IsHidden() && InWay(T->GetActorLocation(), 34.f, 70.f)) return TEXT("a townsperson");
	if (const ARDCrowd24* C = Village32 >= 0 ? nullptr : G->Crowd24.Get())
		for (const FRDShopCart24& Ct : C->Carts24)
		{
			if (Ct.bDone) continue;
			// (its whole rig, from its tail to 3 m before its animals)
			const FVector D = W.Pos + Dir * 100.f - Ct.Pos;
			const float Al = FVector::DotProduct(D, Ct.Dir), La = FMath::Abs(FVector::DotProduct(D, FVector(-Ct.Dir.Y, Ct.Dir.X, 0.f)));
			const float Dx = FMath::Max3(-Ct.HalfL - Al, Al - Ct.Front - 300.f, 0.f), Dy = FMath::Max(La - Ct.HalfW, 0.f);
			if (Dx * Dx + Dy * Dy < FMath::Square(R + 60.f) && FVector::DotProduct(Ct.Pos + Ct.Dir * Ct.Front * 0.5f - W.Pos, Dir) > 0.f) return TEXT("the wagon");
		}
	return FString();
}

/** the crowd's people (no collision of their own) moved round it, where the ground lets them */
void ARDWalkers31::MoveAside(const FRDWalker31& W, float Dt) const
{
	ARDCrowd24* C = Gen->Crowd24; const ARDSection* Sec = Section.Get();
	if (!C || !Sec) return;
	const FRDWalkerKind31& K = Gen->WalkerKinds31[W.Kind];
	const float R = K.Radius * K.Scale, In = R + 30.f, Out = R + 120.f, Now = GetWorld()->GetTimeSeconds();
	for (FRDCrowdMember24& M : C->Members)
	{
		if (M.Fade < 0.05f || M.Kind == 3 || M.Kind == 4 || FMath::Abs(M.Pos.X - W.Pos.X) > Out || FMath::Abs(M.Pos.Y - W.Pos.Y) > Out) continue;
		FVector D = M.Pos - W.Pos; D.Z = 0.f;
		const float L = D.Size();
		if (L >= Out) continue;
		D = L > 1.f ? D / L : FVector(1.f, 0.f, 0.f);
		// (one coming at it: sideways to its own way, the side it is on (dead ahead: its right); one touching: straight out)
		const FVector Go = FRotator(0.f, M.Yaw, 0.f).Vector(), Sd(-Go.Y, Go.X, 0.f);
		const float Facing = FVector::DotProduct(Go, -D), Lat = FVector::DotProduct(D, Sd);
		const FVector Side = Sd * (Lat < -4.f ? -1.f : 1.f);
		FVector Mv = FVector::ZeroVector;
		if (L < In) Mv = (D + Side * (M.State == 0 ? 0.8f : 0.f)).GetSafeNormal() * FMath::Min(In - L + 2.f, 320.f * Dt);
		else if (M.State == 0 && Facing > 0.2f) Mv = Side * 150.f * Dt * FMath::Min(1.f, (Out - L) / 60.f + 0.3f);
		if (Mv.IsNearlyZero()) continue;
		for (const FVector& To : { M.Pos + Mv, M.Pos + D * Mv.Size(), M.Pos - Side * Mv.Size() })
		{
			if (!Sec->WanderWhy25(To, 20.f, false).IsEmpty()) continue;
			M.Pos = FVector(To.X, To.Y, Sec->CrowdGroundZ24(FVector2D(To)));
			M.FarMovedUntil26 = FMath::Max(M.FarMovedUntil26, Now + 0.3f);
			break;
		}
	}
}

/** she touches it with no way out in any direction: it lets her through till she is clear of it */
void ARDWalkers31::Give(FRDWalker31& W, const FVector& Her, float Now)
{
	const FRDWalkerKind31& K = Gen->WalkerKinds31[W.Kind];
	const float R = K.Radius * K.Scale, D = FVector::Dist2D(Her, W.Pos);
	const bool bLevel = FMath::Abs(Her.Z - W.Pos.Z) < K.Height * K.Scale + 200.f;
	if (W.bThrough)
	{
		if (D > R + RDW31HerR + 25.f || !bLevel) { W.bThrough = false; W.Cap->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block); }
		return;
	}
	if (!bLevel || D > R + RDW31HerR + 20.f || Now < W.PinAt) return;
	W.PinAt = Now + 0.3f;
	bool bShut = D < R + RDW31HerR - 6.f;          // (in it: put there by something else)
	if (!bShut)
	{
		FCollisionQueryParams Qp(SCENE_QUERY_STAT(RDWalkers31Pin), false);
		if (const APawn* P = RDW31Her(this)) Qp.AddIgnoredActor(P);
		const FCollisionShape Sh = FCollisionShape::MakeCapsule(28.f, 50.f);
		bShut = true;
		for (int32 I = 0; I < 12 && bShut; ++I)
		{
			const FVector Dv = FRotator(0.f, I * 30.f, 0.f).Vector();
			FHitResult H;
			const FVector A = Her + FVector(0.f, 0.f, 10.f);
			if (!GetWorld()->SweepSingleByChannel(H, A, A + Dv * 110.f, FQuat::Identity, ECC_Pawn, Sh, Qp)) bShut = false;
		}
	}
	if (!bShut) return;
	W.bThrough = true; ++Through; Note(TEXT("through"), W, true);
	W.Cap->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
}

void ARDWalkers31::StepOne(FRDWalker31& W, float Dt, float Now)
{
	const FRDWalkerKind31& K = Gen->WalkerKinds31[W.Kind];
	auto Stand = [&](float Secs) { W.State = 2; W.Since = Now; W.Until = Now + Secs; W.SpeedNow = 0.f; Clip(W, K.Idle ? K.Idle.Get() : K.Walk.Get(), true, 1.f, 0.45f, K.Idle ? 0.f : -1.f); };
	auto TurnRound = [&]()
	{
		W.Sign = -W.Sign; ++W.Turns;
		FVector D; At(W, W.S, &D); D *= W.Sign;
		W.WantYaw = RDW31Yaw(D);
		const float Dl = FMath::FindDeltaAngleDegrees(W.Yaw, W.WantYaw);
		W.TurnSide = FMath::Abs(Dl) > 150.f ? (Rand01(W, 0x21u) < 0.5f ? -1.f : 1.f) : FMath::Sign(Dl);
		W.State = 1; W.Since = Now; W.SpeedNow = 0.f;
		// (in Unreal's frame a turn to the left lowers the yaw)
		UAnimSequenceBase* A = W.TurnSide < 0.f ? K.TurnL.Get() : K.TurnR.Get();
		Clip(W, A ? A : K.Idle ? K.Idle.Get() : K.Walk.Get(), true, 1.f, 0.35f, 0.f);
	};
	if (W.State == 1)
	{
		const float Turn = K.TurnDegS * Dt;
		const float Raw = FMath::FindDeltaAngleDegrees(W.Yaw, W.WantYaw);
		// (the way round it chose, not the shorter: 180 degrees either way)
		const float Left = W.TurnSide < 0.f ? (Raw > 1.f ? 360.f - Raw : -Raw) : (Raw < -1.f ? 360.f + Raw : Raw);
		W.StillSince = -1.f; W.Why = TEXT("turning");
		if (Left <= Turn + 0.05f) { W.Yaw = W.WantYaw; Stand(0.4f); W.Why.Reset(); }
		else W.Yaw = FRotator::NormalizeAxis(W.Yaw + W.TurnSide * Turn);
		return;
	}
	if (W.State == 3)
	{
		W.StillSince = -1.f; W.Why = TEXT("venting");
		if (Now - W.Since < K.Vent->GetPlayLength() - 0.3f) return;
		W.Why.Reset(); Stand(0.6f);
		W.RestAt = Now + FMath::Lerp((float)K.RestEvery.X, (float)K.RestEvery.Y, Rand01(W, 0x22u));
	}
	FVector D; At(W, W.S, &D); D *= W.Sign;
	const FVector Next = W.Pos + D * FMath::Max(K.Speed * Dt, 2.f);
	const FString Hold = W.bLeaving ? FString(TEXT("its street changed")) : K.bSolid ? Ahead(W, D, Next) : FString();
	if (W.State == 2)
	{
		if (Hold.IsEmpty() && Now >= W.Until)
		{
			W.State = 0; W.Since = Now; W.Why.Reset(); W.StillSince = -1.f;
			// (from the pose with one foot under it, as it stands: its other foot goes on over the ground)
			Clip(W, K.Walk, true, K.bSolid ? 0.f : 1.f, RDW31SetOff, K.Planted > 0.f ? K.Planted * 0.5f * K.Walk->GetPlayLength() : K.Idle ? 0.f : -1.f);
			return;
		}
		W.Why = Hold.IsEmpty() ? (W.Why.IsEmpty() || W.Why == TEXT("resting") ? W.Why : FString()) : Hold;
		if (Hold.IsEmpty()) { W.StillSince = -1.f; return; }
		if (W.StillSince < 0.f) W.StillSince = Now;
		const float Still = Now - W.StillSince;
		if (Hold != TEXT("her") && !W.bLeaving) W.LongestHeld = FMath::Max(W.LongestHeld, Still);
		// (nobody makes room: the other way, if there is any of its lane behind it)
		if (!W.bLeaving && Still > (Hold == TEXT("her") ? FMath::Max(CVarRDWalkerWait31.GetValueOnGameThread(), 1.f) : RDW31FolkWait) && (W.Sign > 0.f ? W.S : W.LaneLen - W.S) > 100.f) { W.StillSince = -1.f; TurnRound(); }
		return;
	}
	// (setting off, a planted walker stands until its walk has blended in: moved during the blend, its planted foot went 6 to 8 cm along (884 k31f))
	if (K.bSolid && Now - W.Since < RDW31SetOff)
	{
		W.SpeedNow = 0.f; W.Why.Reset(); W.StillSince = -1.f;
		if (URDHorseAnimInstance* An = W.Body ? Cast<URDHorseAnimInstance>(W.Body->GetAnimInstance()) : nullptr) An->SetClipRate(0.f);
		return;
	}
	// ---- walking: eased into it and out of it (a stop in 40 cm or so), the clip at the speed's own rate
	const float Left = W.bLoop ? 1e6f : (W.Sign > 0.f ? W.LaneLen - W.S : W.S);
	const bool bRest = Now >= W.RestAt && K.RestEvery.X > 0.f && Left > 200.f && (K.Vent || K.Idle);
	// (it stops where one foot is under it (ToPass): for a rest or its lane's end always, for someone in its way if that is within 45 cm)
	float Half = 0.f, Pass = ToPass(W, Half);
	// (too near to stop at from its full walk: the next one. Not once it slows for this one: at 8 frames a second each step of the slowing had
	// read as too near, and it walked on past every one (884 k31c, k31e: a vent asked for and never taken))
	if (Half > 0.f && Pass > 0.f && W.SpeedNow > 0.9f * K.Speed && Pass < 0.6f * FMath::Square(W.SpeedNow) / (4.f * RDW31Accel)) Pass += Half;
	const bool bEnd = Left < 1.f || (Half > 0.f && Left - Pass < Half);
	const bool bStop = !Hold.IsEmpty() || bRest || bEnd;
	const bool bOn = Half > 0.f && bStop && Pass > 0.f && Pass <= Left && (Hold.IsEmpty() || Pass < 45.f);
	const float Vmax = bOn ? FMath::Min(K.Speed, FMath::Sqrt(4.f * RDW31Accel * Pass) + 4.f) : bStop ? 0.f : FMath::Min(K.Speed, FMath::Sqrt(2.f * RDW31Accel * FMath::Max(Left, 0.5f)) + 4.f);
	W.SpeedNow = Vmax > W.SpeedNow ? FMath::Min(Vmax, W.SpeedNow + RDW31Accel * Dt) : FMath::Max(Vmax, W.SpeedNow - RDW31Accel * 2.f * Dt);
	if (bOn) W.SpeedNow = FMath::Min(W.SpeedNow, Pass / FMath::Max(Dt, 1.e-3f));
	// (she is touching: not a hair nearer, whatever its speed)
	if (Hold == TEXT("her")) if (const APawn* Her = RDW31Her(this)) if (FVector::Dist2D(Her->GetActorLocation(), W.Pos) < K.Radius * K.Scale + RDW31HerR + 12.f) W.SpeedNow = 0.f;
	if (W.SpeedNow > 0.f)
	{
		W.S += W.Sign * W.SpeedNow * Dt;
		W.S = W.bLoop ? FMath::Fmod(W.S + W.LaneLen, W.LaneLen) : FMath::Clamp(W.S, 0.f, W.LaneLen);
		// (its way eased over a metre or so ahead: a bend is walked round, not snapped to)
		const FVector P = At(W, W.S), Fw = At(W, W.S + W.Sign * 90.f), Bk = At(W, W.S - W.Sign * 60.f);
		W.Pos = FVector(P.X, P.Y, W.Pos.Z);
		if (FVector::DistSquared2D(Fw, Bk) > 400.f) W.Yaw = FMath::FixedTurn(W.Yaw, RDW31Yaw(Fw - Bk), (K.bSolid ? 35.f : 170.f) * Dt);
	}
	if (URDHorseAnimInstance* An = W.Body ? Cast<URDHorseAnimInstance>(W.Body->GetAnimInstance()) : nullptr)
		An->SetClipRate(W.bLoop && !K.Idle ? 1.f : W.SpeedNow / FMath::Max(K.ClipSpeed * K.Scale, 1.f));
	W.Why.Reset(); W.StillSince = -1.f;
	if (!bStop || W.SpeedNow > 0.f) return;
	if (bEnd && Hold.IsEmpty()) { TurnRound(); return; }
	if (bRest && Hold.IsEmpty())
	{
		if (K.Vent) { W.State = 3; W.Since = Now; ++W.Vents; Clip(W, K.Vent, false, 1.f, 0.35f, 0.f); return; }
		const float Secs = 5.f + 7.f * Rand01(W, 0x23u);
		Stand(Secs); W.Why = TEXT("resting"); W.RestAt = Now + Secs + FMath::Lerp((float)K.RestEvery.X, (float)K.RestEvery.Y, Rand01(W, 0x24u));
		return;
	}
	Stand(0.8f); W.Why = Hold; W.StillSince = Now;
}

/** its sleep, its drawing, the ray tracing scene, its shadow, its steam, by its distance (five times a second; the steam's by the clip) */
void ARDWalkers31::Bands(FRDWalker31& W, const FVector& Cam, float Now)
{
	const FRDWalkerKind31& K = Gen->WalkerKinds31[W.Kind];
	W.Dist = FVector::Dist(Cam, W.Pos);
	const float Sleep = FMath::Max(CVarRDWalkerSleep31.GetValueOnGameThread(), 10.f) * 100.f;
	const bool bSl = W.Dist > (W.bAsleep ? Sleep - 500.f : Sleep), bHd = W.Dist > (W.bHidden ? Sleep * 2.5f - 1000.f : Sleep * 2.5f);
	if (bSl != W.bAsleep)
	{
		W.bAsleep = bSl;
		W.Body->bPauseAnims = bSl; W.Body->SetComponentTickEnabled(!bSl);
		if (bSl) W.SpeedNow = 0.f;
	}
	// (every frame's pose within 30 m: with the engine's rate by its size on the screen a pose held some frames carried its planted feet along (72 cm, 884 k31c))
	const bool bUro = W.Dist > (W.Body->bEnableUpdateRateOptimizations ? 2700.f : 3000.f);
	if (W.Body->bEnableUpdateRateOptimizations != bUro) W.Body->bEnableUpdateRateOptimizations = bUro;
	if (bHd != W.bHidden) { W.bHidden = bHd; W.Body->SetVisibility(!bHd); if (W.Light) W.Light->SetVisibility(!bHd); }
	static IConsoleVariable* Rt = IConsoleManager::Get().FindConsoleVariable(TEXT("rd.NpcRT31"));
	const float RtCm = Rt ? Rt->GetFloat() * 100.f : 1200.f;
	const bool bRt = K.bSolid && (RtCm <= 0.f || W.Dist < RtCm || (W.Body->bVisibleInRayTracing && W.Dist < RtCm + 200.f));
	if (W.Body->bVisibleInRayTracing != bRt) W.Body->SetVisibleInRayTracing(bRt);
	const bool bSh = K.bSolid && W.Dist < (W.Body->CastShadow ? 4500.f : 4000.f);
	if ((W.Body->CastShadow != 0) != bSh) W.Body->SetCastShadow(bSh);
	// ---- the vents' steam
	const float In = Now - W.Since;
	const bool bSteam = W.State == 3 && !W.bAsleep && K.SteamFx && In >= K.VentFrom && In < K.VentTo && W.Dist < CVarRDWalkerSteam31.GetValueOnGameThread() * 100.f;
	if (bSteam && W.Steam.Num() == 0)
		for (const FName& Bn : K.VentBones)
		{
			if (W.Body->GetBoneIndex(Bn) == INDEX_NONE) continue;
			UNiagaraComponent* N = NewObject<UNiagaraComponent>(this, NAME_None, RF_Transient);
			N->SetAsset(K.SteamFx); N->bAutoActivate = false; N->SetupAttachment(W.Body, Bn);
			N->SetUsingAbsoluteRotation(true); N->SetUsingAbsoluteScale(true); N->SetRelativeScale3D(FVector(K.SteamScale * K.Scale));
			N->SetCastShadow(false); N->ComponentTags.Add(TEXT("RDWalker31Steam")); N->RegisterComponent();
			W.Steam.Add(N);
		}
	for (UNiagaraComponent* N : W.Steam) if (N && N->IsActive() != bSteam) { if (bSteam) N->Activate(true); else N->Deactivate(); }
}

void ARDWalkers31::Step(float Dt)
{
	const uint64 T0 = FPlatformTime::Cycles64();
	ARDDungeonGenerator* G = Gen.Get(); const ARDSection* Sec = Section.Get(); const UWorld* Wd = GetWorld();
	if (!G || !Ready32() || !Wd || Dt <= 0.f) return;
	Dt = FMath::Min(Dt, 0.25f); ++Steps;
	const float Now = Wd->GetTimeSeconds();
	const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	const APawn* Her = PC ? PC->GetPawn() : nullptr;
	const FVector HerAt = Her ? Her->GetActorLocation() : FVector(1e8f), Cam = PC && PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : HerAt;
	// ---- the streets' ground: what is laid on it in play (stands, places of work, clutter) changes it; the lanes made once it has held 3 s
	if (Now >= KeyAt)
	{
		KeyAt = Now + 1.f;
		if (const uint32 Kn = GroundKey(); Kn != Key) { Key = Kn; KeySince = Now; bPlanned = false; }
	}
	if (!bPlanned && Now - KeySince > 3.f)
	{
		bPlanned = true;
		if (Key != PlannedKey) { PlannedKey = Key; Plan(); }
	}
	// (a lane a frame)
	if (bPlanned && PlanAt >= 0)
	{
		if (Waiting.IsValidIndex(PlanAt))
		{
			FRDWalker31& W = Waiting[PlanAt];
			// (one already walking that stretch keeps on if its new lane is where it stands, else goes once she cannot see it)
			const int32 Old = Walkers.IndexOfByPredicate([&](const FRDWalker31& O) { return O.Id == W.Id && !O.bLeaving; });
			const double L0 = FPlatformTime::Seconds();
			const bool bLane = MakeLane(W);
			UE_LOG(LogRDWalkers31, Log, TEXT("RDWALKERS31 lane %d (%s, street %d): %.0f m in %.1f ms"), W.Id, *G->WalkerKinds31[W.Kind].Name.ToString(), W.Way, bLane ? W.LaneLen / 100.f : 0.f, (FPlatformTime::Seconds() - L0) * 1000.0);
			if (!bLane)
			{
				++NoRoom; if (Old != INDEX_NONE) Walkers[Old].bLeaving = true;
				Waiting.RemoveAt(PlanAt);
			}
			else if (Old != INDEX_NONE)
			{
				FRDWalker31& O = Walkers[Old]; float Bs = 0.f, Bd = 1e9f;
				for (float X = 0.f; X <= W.LaneLen; X += 10.f) if (const float Dd = FVector::Dist2D(At(W, X), O.Pos); Dd < Bd) { Bd = Dd; Bs = X; }
				if (O.Kind == W.Kind && Bd < 12.f) { O.Lane = W.Lane; O.LaneLen = W.LaneLen; O.bLoop = W.bLoop; O.S = Bs; Waiting.RemoveAt(PlanAt); }
				else { O.bLeaving = true; ++PlanAt; }
			}
			else ++PlanAt;
		}
		else PlanAt = -1;
	}
	const bool bPass = Now >= PassAt;
	if (bPass) PassAt = Now + 0.2f;
	// ---- made: one a pass, somewhere on its lane she cannot see, nor its next 3 m
	if (bPass && PlanAt < 0)
		for (int32 I = 0; I < Waiting.Num(); ++I)
		{
			FRDWalker31& W = Waiting[I];
			if (Now < W.Until || Walkers.ContainsByPredicate([&](const FRDWalker31& O) { return O.Id == W.Id; })) continue;
			W.Until = Now + 0.6f;
			const FRDWalkerKind31& K = G->WalkerKinds31[W.Kind];
			W.S = Rand01(W, 0x31u) * W.LaneLen; W.Sign = W.bLoop || Rand01(W, 0x32u) < 0.5f ? 1.f : -1.f;
			FVector D; W.Pos = At(W, W.S, &D);
			const float H = K.Height * K.Scale, R = K.Radius * K.Scale;
			if (FVector::Dist2D(W.Pos, HerAt) < 1500.f || Seen(W.Pos, H, R) || Seen(At(W, W.S + W.Sign * 300.f), H, R)) break;
			// (a solid one never on a townsperson)
			if (K.bSolid && G->TownPeople.ContainsByPredicate([&](const ARDTownsfolk* T) { return IsValid(T) && FVector::Dist2D(T->GetActorLocation(), W.Pos) < R + 80.f; })) break;
			FRDWalker31 New = W; New.Until = 0.f; New.Yaw = RDW31Yaw(D * W.Sign);
			Waiting.RemoveAt(I);
			Spawn(New); ++Made; Note(TEXT("made"), New, false);
			Walkers.Add(MoveTemp(New));
			break;
		}
	// ---- each one's frame
	for (int32 I = Walkers.Num() - 1; I >= 0; --I)
	{
		FRDWalker31& W = Walkers[I];
		if (!W.Body) { Walkers.RemoveAt(I); continue; }
		const FRDWalkerKind31& K = G->WalkerKinds31[W.Kind];
		if (bPass || W.State == 3) Bands(W, Cam, Now);
		if (W.bLeaving)
		{
			if (Seen(W.Pos, K.Height * K.Scale, K.Radius * K.Scale)) W.Unseen = -1.f;
			else if (W.Unseen < 0.f) W.Unseen = Now;
			else if (Now - W.Unseen > RDW31Hold) { Remove(I, false, TEXT("gone")); continue; }
		}
		if (W.bAsleep) { W.StillSince = -1.f; W.Since += Dt; continue; }
		StepOne(W, Dt, Now);
		Place(W, Now);
		if (W.Cap)
		{
			MoveAside(W, Dt);
			if (Her) Give(W, HerAt, Now);
		}
	}
	Ms = FMath::Lerp(Ms, (float)FPlatformTime::ToMilliseconds64(FPlatformTime::Cycles64() - T0), 0.05f);
}

// ================================================================================================ the generator's side
void ARDDungeonGenerator::TickWalkers31(float Dt)
{
	ARDSection* S = GetSection(FIntPoint::ZeroValue);
	const bool bWant = CVarRDWalkers31.GetValueOnGameThread() != 0 && RDCity31On(TownPlan) && bTown && S && !S->IsBuilding() && S->TownSquare.Area() > 0
		&& WalkerKinds31.ContainsByPredicate([this](const FRDWalkerKind31& K) { return K.Plan == TownPlan && K.Mesh && K.Walk; });
	if (Walkers31 && (!bWant || Walkers31->Section.Get() != S))
	{
		UE_LOG(LogRDWalkers31, Log, TEXT("RDWALKERS31 taken away (%s): %d"), bWant ? TEXT("another town") : TEXT("off, or no town"), Walkers31->Walkers.Num());
		Walkers31->Clear(); Walkers31->Destroy(); Walkers31 = nullptr;
	}
	if (!bWant || !GetWorld()) return;
	if (!Walkers31)
	{
		FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; Sp.ObjectFlags |= RF_Transient;
		Walkers31 = GetWorld()->SpawnActor<ARDWalkers31>(ARDWalkers31::StaticClass(), FTransform::Identity, Sp);
		if (!Walkers31) return;
		Walkers31->Init(this, S, HashCombine((uint32)S->Seed * 2654435761u, GetTypeHash(TownName)) ^ 0x31A7u);
	}
	Walkers31->Step(Dt);
}

// ================================================================================================ the tests
FString ARDWalkers31::StateLine() const
{
	return FString::Printf(TEXT("%d|%d|%d|%d|%d|%d|%d|%d|%.4f|%d|%llu"), bPlanned && PlanAt < 0 ? 1 : 0, Walkers.Num(), Waiting.Num(), Made, Gone, GoneSeen, Through, NoRoom, Ms, EventBase + Events.Num(), Steps);
}

TArray<FString> ARDWalkers31::Lines() const
{
	static const TCHAR* Names[4] = { TEXT("walk"), TEXT("turn"), TEXT("stand"), TEXT("vent") };
	TArray<FString> Out;
	const ARDDungeonGenerator* G = Gen.Get(); const ARDSection* Sec = Section.Get();
	if (!G || !Ready32()) return Out;
	const float Now = GetWorld()->GetTimeSeconds();
	for (const FRDWalker31& W : Walkers)
	{
		if (!W.Body || !G->WalkerKinds31.IsValidIndex(W.Kind)) continue;
		const FRDWalkerKind31& K = G->WalkerKinds31[W.Kind];
		const URDHorseAnimInstance* An = Cast<URDHorseAnimInstance>(W.Body->GetAnimInstance());
		// (each foot's sole in the world: its place in the mesh as built, carried by its bone's pose now; its height over the ground under it)
		FString Feet;
		for (int32 F = 0; F < K.FootBones.Num() && F < K.FootSoles.Num(); ++F)
		{
			const int32 Bi = W.Body->GetBoneIndex(K.FootBones[F]);
			if (Bi == INDEX_NONE || !K.Mesh) continue;
			const FTransform Rest = FAnimationRuntime::GetComponentSpaceTransformRefPose(K.Mesh->GetRefSkeleton(), Bi);
			const FVector P = W.Body->GetBoneTransform(Bi).TransformPosition(Rest.InverseTransformPosition(K.FootSoles[F]));
			Feet += FString::Printf(TEXT("%s%.2f,%.2f,%.2f"), Feet.IsEmpty() ? TEXT("") : TEXT(";"), P.X, P.Y, P.Z - GroundAt(FVector2D(P)));
		}
		int32 Blowing = 0; for (const UNiagaraComponent* N : W.Steam) if (N && N->IsActive()) ++Blowing;
		Out.Add(FString::Printf(TEXT("%d|%s|%.2f|%.2f|%.2f|%.2f|%s|%s|%.3f|%.2f|%s|%d|%d|%d|%d|%d|%d|%s|%.2f|%.2f|%.0f|%.0f|%.0f|%.0f|%d|%d|%d|%d"), W.Id, *K.Name.ToString(), W.Pos.X, W.Pos.Y, W.Pos.Z, W.Yaw, Names[FMath::Min<int32>(W.State, 3)],
			An ? *GetNameSafe(An->GetClip()) : TEXT("-"), An ? An->GetClipRate() : 0.f, W.SpeedNow, Feet.IsEmpty() ? TEXT("-") : *Feet, W.Cap ? 1 : 0, W.bAsleep ? 1 : 0, W.bHidden ? 1 : 0, W.Body->bVisibleInRayTracing ? 1 : 0, Blowing,
			W.Body->WasRecentlyRendered(0.3f) ? 1 : 0, W.Why.IsEmpty() ? TEXT("-") : *W.Why, W.StillSince >= 0.f ? Now - W.StillSince : 0.f, W.LongestHeld, W.S, W.LaneLen, K.Radius * K.Scale, K.Height * K.Scale, W.Way, W.Turns, W.Vents, W.bThrough ? 1 : 0));
	}
	return Out;
}

bool ARDWalkers31::Put(int32 Id, float Share)
{
	FRDWalker31* W = Walkers.FindByPredicate([Id](const FRDWalker31& O) { return O.Id == Id; });
	if (!W || !W->Body || !Ready32()) return false;
	FVector D; W->S = FMath::Clamp(Share, 0.f, 1.f) * W->LaneLen; W->Pos = At(*W, W->S, &D); W->Yaw = RDW31Yaw(D * W->Sign);
	W->State = 2; W->Until = 0.f; W->SpeedNow = 0.f; W->StillSince = -1.f; W->Why.Reset();
	if (const FRDWalkerKind31& K = Gen->WalkerKinds31[W->Kind]; K.Idle) Clip(*W, K.Idle, true, 1.f, 0.f, 0.f);
	Place(*W, GetWorld()->GetTimeSeconds());
	return true;
}

bool ARDWalkers31::ForceVent(int32 Id)
{
	FRDWalker31* W = Walkers.FindByPredicate([Id](const FRDWalker31& O) { return O.Id == Id; });
	if (!W) return false;
	W->RestAt = 0.f;
	return true;
}

TArray<FString> ARDDungeonGenerator::GetWalkers31Lines() const { return Walkers31 ? Walkers31->Lines() : TArray<FString>(); }

FString ARDDungeonGenerator::GetWalkers31State() const
{
	int32 Want31 = 0; for (const FRDWalkerKind31& K : WalkerKinds31) if (K.Plan == TownPlan && K.Mesh && K.Walk) Want31 += K.Count;
	return FString::Printf(TEXT("%d|%d|%d|%s"), CVarRDWalkers31.GetValueOnGameThread() != 0 && RDCity31On(TownPlan) ? 1 : 0, TownPlan, Want31, Walkers31 ? *Walkers31->StateLine() : TEXT("0|0|0|0|0|0|0|0|0|0|0"));
}

TArray<FString> ARDDungeonGenerator::GetWalkers31Log(int32 From) const
{
	TArray<FString> Out;
	if (Walkers31) for (int32 I = FMath::Max(0, From - Walkers31->EventBase); I < Walkers31->Events.Num(); ++I) Out.Add(Walkers31->Events[I]);
	return Out;
}

TArray<FVector> ARDDungeonGenerator::GetWalkerLane31(int32 Id) const
{
	const FRDWalker31* W = Walkers31 ? Walkers31->Walkers.FindByPredicate([Id](const FRDWalker31& O) { return O.Id == Id; }) : nullptr;
	return W ? W->Lane : TArray<FVector>();
}

bool ARDDungeonGenerator::PutWalker31(int32 Id, float Share) { return Walkers31 && Walkers31->Put(Id, Share); }
bool ARDDungeonGenerator::VentWalker31(int32 Id) { return Walkers31 && Walkers31->ForceVent(Id); }
