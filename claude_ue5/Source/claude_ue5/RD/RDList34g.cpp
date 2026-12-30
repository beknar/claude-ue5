// The user's list of 2026-12-28, PR 16 (docs/improvements34_plan.md): "there should be over 130 kinds of dinosaurs ... they should be found more often": 138 kinds more on the
// dinosaur steppes, beside list 32's thirteen (RDList32c.cpp), which stay as they are.
//   - A second grid of cells (250 m) over list 32's: a cell holds a company or none (DinoChance34), a function of the world's seed alone. Its place is what the land is there:
//     by fresh water, in the woods, in the open; the company is drawn among those of that place (long-necks and duckbills by the water, runners in the ferns, hunters by
//     themselves), each of its parts a herd of one kind of the families it asks for.
//   - A kind's mesh and clips are loaded as a herd of it comes near and let go 20 s after the last one went (soft references: 138 kinds in memory would be some gigabytes).
//   - The ground kinds are monsters as list 32's (their steps through RDList34e.cpp's HerdGo34; whom they fight, how they run: RDList32b.cpp). Hunters go by the nearest herd of
//     either list one time in three.
//   - Pterosaurs: some stand at the shore as monsters, the others circle over it by day; one that is frightened climbs to them. Water birds swim on lakes, ponds and pools
//     (never on a river or the sea) and stand on the shore; dragonflies hover by the water's edge. What flies or swims is drawn only: it cannot be struck.
//   - rd.DinoBodies34 (40) bodies of both lists together stand in the wilds at a time (list 32's own cap, rd.HerdBodies32, holds for its share), rd.DinoAir34 (24) fly and
//     swim; the nearest herds first, one body a tick (0.2 s), none nearer than 45 m (25 m the small ones).
//   - A body she kills stays dead (WildKilled, keys 18 << 40); what it gives besides the harvest: Loot.
//   - rd.Dinos34 0: list 32's thirteen alone.
// PR 15's pools (RDList34h.h) are asked for when that file is there (__has_include): either PR can be merged first. Merged after this one, touch this file before the build.
#include "RD/RDList34g.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDGameInstance.h"
#include "RD/RDMonster.h"
#include "RD/RDSection.h"
#include "RD/RDWild.h"
#if __has_include("RD/RDList34h.h")
#include "RD/RDList34h.h"
#define RDL34G_POOLS 1
#else
#define RDL34G_POOLS 0
#endif
#include "Animation/AnimationAsset.h"
#include "AnimationRuntime.h"
#include "Animation/Skeleton.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/SkinnedAssetCommon.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInterface.h"
#include "Misc/ScopeExit.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList34g, Log, All);

bool RDGait34On();          // (RDList34e.cpp)

namespace
{
	TAutoConsoleVariable<int32> CVarRDDinos34(TEXT("rd.Dinos34"), 1, TEXT("The dinosaur steppes' 138 kinds more and their companies (1), or list 32's thirteen alone (0)"));
	TAutoConsoleVariable<int32> CVarRDDinoBodies34(TEXT("rd.DinoBodies34"), 40, TEXT("The most bodies of both lists' herds in the wilds at a time (at least 16 of them for the new kinds)"));
	TAutoConsoleVariable<int32> CVarRDDinoAir34(TEXT("rd.DinoAir34"), 24, TEXT("The most pterosaurs, water birds and dragonflies flying and swimming at a time"));
	TAutoConsoleVariable<int32> CVarRDLean34(TEXT("rd.Lean34"), 1, TEXT("The dinosaurs lie along the ground's slope when dead, and those on four feet stand along it (0: always level)"));
	constexpr double RDL34gCell = 250.0;
	constexpr int64 RDL34gKeys = 18LL << 40;
	constexpr int32 RDL34gIds = 0x4000000, RDL34gTests = 0x8000000;
	int64 RDL34gKey(int32 Id, int32 N) { return RDL34gKeys + (int64)(uint32)Id * 32 + (N & 31); }
	const FName RDL34gFlyer(TEXT("flyer")), RDL34gBird(TEXT("waterbird")), RDL34gFlit(TEXT("dragonfly")), RDL34gWater(TEXT("water")), RDL34gWoods(TEXT("woods")), RDL34gOpen(TEXT("open"));

	// (the land there with the steppes' pools in it, when there are any)
	void RDL34gSample(const FRDWildWorld& W, double X, double Y, FRDWSample& S)
	{
		W.Sample(X, Y, S, false);
#if RDL34G_POOLS
		RDPool34Apply(W, X, Y, S);
#endif
	}
	bool RDL34gFresh(const FRDWSample& S) { return S.WaterKind >= 2 && S.WaterKind <= 5; }
	bool RDL34gStill(const FRDWSample& S) { return S.WaterKind == 2 || S.WaterKind == 4 || S.WaterKind == 5; }
	bool RDL34gClear(const FRDWSample& S) { return S.WaterKind == 0 && S.Road < 0.1f && S.Field < 0.2f && S.Lava < 0.05f && S.FarmKind != 4; }

	void RDL34gPaths(const FRDDinoKind34& K, TArray<FSoftObjectPath>& Out)
	{
		auto Add = [&](const FSoftObjectPath& P) { if (P.IsValid()) Out.AddUnique(P); };
		Add(K.Mesh.ToSoftObjectPath());
		for (const TSoftObjectPtr<UAnimationAsset>* A : { &K.Idle, &K.Walk, &K.Run, &K.Hit, &K.Death, &K.Roar, &K.Glide, &K.Flap, &K.Swim, &K.Flutter, &K.Hover, &K.Fly }) Add(A->ToSoftObjectPath());
		for (const TSoftObjectPtr<UAnimationAsset>& A : K.Attacks) Add(A.ToSoftObjectPath());
		for (const TSoftObjectPtr<UAnimationAsset>& A : K.Rests) Add(A.ToSoftObjectPath());
	}
	// (its monster's row with its assets in it, once they are loaded)
	bool RDL34gRow(const FRDDinoKind34& K, FRDMonsterDef& D)
	{
		D = K.Row; D.Mesh = K.Mesh.Get(); D.Idle = K.Idle.Get(); D.Walk = K.Walk.Get(); D.Run = K.Run.Get(); D.GetHit = K.Hit.Get(); D.Death = K.Death.Get(); D.RoarClip = K.Roar.Get();
		D.Attacks.Reset(); for (const TSoftObjectPtr<UAnimationAsset>& A : K.Attacks) D.Attacks.Add(A.Get());
		D.Rests.Reset(); for (const TSoftObjectPtr<UAnimationAsset>& A : K.Rests) if (A.Get()) D.Rests.Add(A.Get());
		return D.Mesh && D.Idle && D.Walk;
	}
	float RDL34gReach(const FRDDinoKind34& K, float Most)
	{
		if (K.Way == RDL34gFlit) return 40.f;
		if (K.Way == RDL34gFlyer) return Most;
		return FMath::Clamp(60.f + 0.6f * K.HeightCm, K.Way == RDL34gBird ? 140.f : 60.f, Most);
	}
}

const FRDMonsterDef* ARDDungeonGenerator::MonsterDef34(FName Name) const
{
	if (const FRDMonsterDef* D = Monsters.FindByPredicate([&](const FRDMonsterDef& M) { return M.Name == Name; })) return D;
	const FRDDinoKind34* K = DinoKinds34.FindByPredicate([&](const FRDDinoKind34& X) { return X.Row.Name == Name; });
	return K ? &K->Row : nullptr;
}

FRDDinos34& ARDDungeonGenerator::Dinos34State() const
{
	if (!DinosNow34.IsValid()) DinosNow34 = MakeShared<FRDDinos34>();
	return *DinosNow34;
}

// ------------------------------------------------------------------------------------------------ a cell's company
void ARDDungeonGenerator::HerdsOf34(FIntPoint Cell, TArray<FRDDinos34::FHerd>& Out) const
{
	using FHerd = FRDDinos34::FHerd;
	FRDDinos34& St = Dinos34State();
	if (const TArray<FHerd>* Got = St.Cells.Find(Cell)) { Out = *Got; return; }
	Out.Reset(); const FRDWildWorld& W = *Wild;
	auto U = [&](int32 K) { return FRDWildWorld::Rand01(Cell.X, Cell.Y, W.Seed + 34160u + K); };
	FVector2D C((Cell.X + 0.2 + 0.6 * U(0)) * RDL34gCell, (Cell.Y + 0.2 + 0.6 * U(1)) * RDL34gCell);
	const auto Fits = [&]()
	{
		if (DinoKinds34.Num() == 0 || U(2) >= DinoChance34 || C.X < W.Xs + 500.0 || C.Y < W.Yw + 500.0 || C.X > W.Xn - 500.0 || C.Y > W.Ye - 500.0) return false;
		if (W.BiomeName(W.BiomeAt(C.X, C.Y)) != TEXT("dinosaur steppes")) return false;
		double Dt = 1e12; W.NearestTown(C.X, C.Y, Dt); return Dt > 1200.0;
	};
	if (Fits())
	{
		// ---- the place: the nearest fresh water within 125 m of the middle (a pool of PR 15's first), else woods or open ground
		FRDWSample S; RDL34gSample(W, C.X, C.Y, S); FName Place = NAME_None; FVector2D Shore = C, To(1.0, 0.0);
		if (RDL34gClear(S))
			for (float Dq = 25.f; Dq <= 125.f && Place.IsNone(); Dq += 20.f)
				for (int32 K = 0; K < 16 && Place.IsNone(); ++K)
				{
					const FVector2D Dir(FMath::Cos(K * PI / 8.0), FMath::Sin(K * PI / 8.0)); FRDWSample Q; RDL34gSample(W, C.X + Dir.X * Dq, C.Y + Dir.Y * Dq, Q);
					if (!RDL34gFresh(Q)) continue;
					// (back from the water to the last dry ground)
					for (float Bk = Dq; Bk > 0.f; Bk -= 1.5f) { FRDWSample Q2; RDL34gSample(W, C.X + Dir.X * Bk, C.Y + Dir.Y * Bk, Q2); if (Q2.WaterKind == 0) { Shore = C + Dir * Bk; To = Dir; Place = RDL34gWater; break; } }
				}
		if (Place.IsNone() && RDL34gClear(S)) Place = S.Canopy > 0.2f || U(3) < 0.3f ? RDL34gWoods : RDL34gOpen;
		const bool bWater = Place == RDL34gWater;
		// (still water to swim on: the widest round of it out from the shore)
		FVector2D Pond = Shore; float PondR = 0.f, Surface = 0.f;
		if (bWater)
			for (const float Off : { 24.f, 14.f, 8.f, 5.f })
			{
				const FVector2D P = Shore + To * Off; FRDWSample Q; RDL34gSample(W, P.X, P.Y, Q); if (!RDL34gStill(Q)) continue;
				for (const float R : { 20.f, 13.f, 8.f, 4.f })
				{
					if (R <= PondR || R > Off) continue;
					bool bAll = true; for (int32 K = 0; K < 10 && bAll; ++K) { FRDWSample E; RDL34gSample(W, P.X + R * FMath::Cos(K * PI / 5.0), P.Y + R * FMath::Sin(K * PI / 5.0), E); bAll = RDL34gStill(E) && FMath::Abs(E.Water - Q.Water) < 0.05f; }
					if (bAll) { Pond = P; PondR = R; Surface = W.ToZ(Q.Water); break; }
				}
			}
		// ---- the company, among the place's by weight
		const FRDDinoCompany34* Co = nullptr; float Sum = 0.f; for (const FRDDinoCompany34& X : DinoCompanies34) if (X.Place == Place) Sum += X.Weight;
		float Xw = U(4) * Sum; for (const FRDDinoCompany34& X : DinoCompanies34) if (X.Place == Place) { Co = &X; if ((Xw -= X.Weight) <= 0.f) break; }
		TArray<FRDWildPlace> Ps;
		if (Co)
		{
			const double Rr = 250.0; const FIntPoint A = W.PlaceCellOf(C.X - Rr, C.Y - Rr), B = W.PlaceCellOf(C.X + Rr, C.Y + Rr);
			for (int32 I = A.X; I <= B.X; ++I) for (int32 J = A.Y; J <= B.Y; ++J) W.PlacesIn(FIntPoint(I, J), Ps);
		}
		for (int32 Pi = 0; Co && Pi < FMath::Min(Co->Parts.Num(), 4); ++Pi)
		{
			const FRDDinoPart34& Pt = Co->Parts[Pi]; auto V = [&](int32 K) { return U(20 + Pi * 12 + K); };
			if (V(0) >= Pt.Chance) continue;
			// (one kind of its families: by water each by its liking for it, the raptors only the fishers; elsewhere those that live there)
			TArray<TPair<int32, float>, TInlineAllocator<48>> Ks; float Ws = 0.f;
			for (int32 I = 0; I < DinoKinds34.Num(); ++I)
			{
				const FRDDinoKind34& K = DinoKinds34[I]; if (!Pt.Families.Contains(K.Family)) continue;
				static const FName Raptors(TEXT("raptors")), Lizard(TEXT("lizard")), Flyers(TEXT("flyers"));
				if (bWater ? K.Family == Raptors && K.Water < 0.8f : !((Place == RDL34gWoods ? K.bWoods : K.bOpen) || K.Family == Lizard || K.Family == Flyers)) continue;
				const float Wg = bWater ? FMath::Max(K.Water, 0.05f) : 1.f; Ks.Add({ I, Wg }); Ws += Wg;
			}
			if (Ks.Num() == 0) continue;
			FHerd H; float X = V(1) * Ws; for (const auto& K : Ks) { H.Kind = K.Key; if ((X -= K.Value) <= 0.f) break; }
			const FRDDinoKind34& Kd = DinoKinds34[H.Kind]; const bool bGround = Kd.Way != RDL34gFlyer && Kd.Way != RDL34gBird && Kd.Way != RDL34gFlit;
			H.Company = Co->Id; H.Place = Place; H.Phase = V(2) * 2.f * PI; H.Sign = V(3) < 0.5f ? -1.f : 1.f; H.Id = RDL34gIds | (Pi << 24) | ((Cell.X & 0xFFF) << 12) | (Cell.Y & 0xFFF); H.bShore = bWater && !bGround;
			H.ToWater = bWater ? To : FVector2D::ZeroVector; H.Drink = Shore - To * 2.0; H.Pond = Pond; H.PondR = PondR; H.Surface = Surface;
			const float Sh = FMath::Lerp((float)Kd.MinN, Kd.MaxN + 0.99f, V(4)) * Pt.Share; H.N = FMath::Clamp((int32)FMath::Max(Sh, 1.f), 1, 30);
			// ---- its round: on dry, gentle ground; a few places tried, the first where it all fits
			const float Rw = H.bShore ? 5.f : bWater ? FMath::Min(Kd.RoundM, 28.f) : Kd.RoundM; bool bOk = false;
			for (int32 Try = 0; Try < 5 && !bOk; ++Try)
				for (const float Shr : { 1.f, 0.5f, 0.2f })
				{
					const float R = FMath::Max(Rw * Shr, H.bShore ? 3.f : 6.f); const double Ang = V(5) * 2.0 * PI + Try * 1.257; FVector2D P = C;
					if (bWater)
					{
						// (back from the shore by its round; the parts beside each other along it)
						const FVector2D Side(-To.Y, To.X); const double Along = Pt.OffM * (V(6) < 0.5f ? -1.0 : 1.0) * (Try == 0 ? 1.0 : Try == 1 ? -1.0 : Try == 2 ? 0.6 : Try == 3 ? -0.6 : 0.3) + (H.bShore ? (Pi - 1.5) * 9.0 : 0.0);
						P = Shore + Side * Along - To * (R + (H.bShore ? 3.0 : 6.0) + Try * 4.0);
					}
					else P = C + FVector2D(FMath::Cos(Ang), FMath::Sin(Ang)) * (Pt.OffM + Try * 12.0);
					FRDWSample Q0; RDL34gSample(W, P.X, P.Y, Q0); if (!RDL34gClear(Q0) || Q0.Biome != S.Biome) continue;
					float Last = 0.f; bool bDry = true;
					for (int32 K = 0; K <= 10 && bDry; ++K)
					{
						FRDWSample Q; RDL34gSample(W, P.X + R * FMath::Cos(K * PI / 5.0), P.Y + R * FMath::Sin(K * PI / 5.0), Q);
						bDry = Q.WaterKind == 0 && Q.Lava < 0.05f && (K == 0 || FMath::Abs(Q.H - Last) < FMath::Max(R * 0.63f * 0.45f, 1.5f)); Last = Q.H;
					}
					for (const FRDWildPlace& Pl : Ps) if (bDry && FVector2D::Distance(Pl.At, P) < R + 60.0 + (Pl.Kind == TEXT("village") ? 110.0 : 30.0)) bDry = false;
					if (bDry) { H.C = P; H.R = R; bOk = true; break; }
				}
			if (!bOk) continue;
			H.Tier = FMath::Clamp(W.TierAt(H.C.X, H.C.Y), 1, GameTierMax); H.bDrinks = bWater && bGround && V(7) < Kd.DrinkShare; Out.Add(H);
		}
	}
	St.Cells.Add(Cell, Out);
}

FVector2D ARDDungeonGenerator::HerdPoint34(const FRDDinos34::FHerd& H, double T) const
{
	// (as HerdPoint32's: 35 s of walking, 45 s where it stands; at its own kind's walk when that is under 70 cm a second)
	const double Pace = FMath::Clamp(DinoKinds34[H.Kind].Row.WalkSpeed * 0.0075, 0.15, 0.7), Cy = 80.0, Per = 480.0;
	auto Round = [&](double T1) { const double K = FMath::FloorToDouble(T1 / Cy), F = FMath::Min(T1 - K * Cy, 35.0), A = H.Phase + H.Sign * (K * 35.0 + F) * Pace / FMath::Max((double)H.R, 1.0); return H.C + FVector2D(FMath::Cos(A), FMath::Sin(A)) * (double)H.R; };
	if (H.bDrinks)
	{
		// (five minutes of its round, down to the water, there, and back to its round before the next begins: it never jumps)
		const double Off = H.Id % 480, K = FMath::FloorToDouble((T + Off) / Per), F = (T + Off) - K * Per;
		if (F > 300.0)
		{
			const FVector2D A = Round(K * Per + 300.0 - Off), B = Round((K + 1.0) * Per - Off); const double La = FMath::Max(FVector2D::Distance(A, H.Drink) / (Pace * 1.2), 1.0), Lb = FMath::Max(FVector2D::Distance(B, H.Drink) / (Pace * 1.2), 1.0), Left = Per - F;
			const double Fit = FMath::Min(1.0, 175.0 / (La + Lb));          // (a far shore: walked faster, so both ways fit in)
			if (Left < Lb * Fit) return FMath::Lerp(B, H.Drink, Left / (Lb * Fit));
			return FMath::Lerp(A, H.Drink, FMath::Min((F - 300.0) / (La * Fit), 1.0));
		}
	}
	return Round(T);
}

// ------------------------------------------------------------------------------------------------ what is loaded
bool ARDDungeonGenerator::DinoLoaded34(int32 Kind, bool bNow)
{
	FRDDinos34& St = Dinos34State(); FRDDinos34::FLoad& L = St.Loads.FindOrAdd(Kind); L.Used = GetWorld()->GetTimeSeconds();
	if (L.bBad) return false;
	if (!L.Handle.IsValid())
	{
		TArray<FSoftObjectPath> Ps; RDL34gPaths(DinoKinds34[Kind], Ps);
		if (Ps.Num() > 0) L.Handle = bNow ? UAssetManager::GetStreamableManager().RequestSyncLoad(Ps) : UAssetManager::GetStreamableManager().RequestAsyncLoad(Ps, FStreamableDelegate());
		if (!L.Handle.IsValid()) { L.bBad = true; UE_LOG(LogRDList34g, Warning, TEXT("RDDINO34 %s: nothing to load"), *DinoKinds34[Kind].Row.Name.ToString()); return false; }
	}
	else if (bNow && !L.Handle->HasLoadCompleted()) L.Handle->WaitUntilComplete();
	if (!L.Handle->HasLoadCompleted()) return false;
	if (!DinoKinds34[Kind].Mesh.Get()) { L.bBad = true; UE_LOG(LogRDList34g, Warning, TEXT("RDDINO34 %s: its mesh did not load"), *DinoKinds34[Kind].Row.Name.ToString()); return false; }
	return true;
}

// ------------------------------------------------------------------------------------------------ a body
ARDMonster* ARDDungeonGenerator::LayDinoOne34(const FRDDinos34::FHerd& H, int32 N, const FVector2D& AtM)
{
	const FRDDinoKind34& K = DinoKinds34[H.Kind]; FRDMonsterDef D; if (!RDL34gRow(K, D)) return nullptr;
	const uint32 Hh = FRDWildWorld::Hash(H.Id, 34170 + N, Wild ? Wild->Seed : 0);
	const FVector Ground(AtM.X * 100.0, AtM.Y * 100.0, WildGroundZ(FVector(AtM.X * 100.0, AtM.Y * 100.0, 0.0)));
	const bool bYoung = N > 0 && ((Hh >> 12) % 1000u) / 1000.f < K.Young; const FString Title = bYoung ? FString::Printf(TEXT("Young %s"), *D.Title) : FString();
	ARDMonster* M = SpawnWildMonsterAt(D, Ground, (float)((Hh >> 3) % 360u), (int32)Hh, H.Tier, 1.f, Title); if (!M) return nullptr;
	const float Sc = (bYoung ? K.YoungScale : 1.f) * (0.94f + 0.12f * ((Hh >> 20) % 100u) / 100.f);
	M->Empower(H.Tier, bYoung ? 0.35f : 1.f, bYoung ? 0.4f : 1.f, Sc, Title);
	M->SetWalkScale18(FMath::Sqrt(Sc), Sc);
	M->bPassive18 = K.bPassive; M->HerdId32 = H.Id; if (bYoung) M->bFlees32 = true;
	if (const USkeletalMeshComponent* Mc = M->GetMesh()) { const FBoxSphereBounds B = Mc->CalcBounds(Mc->GetComponentTransform()); M->BodyRadius18 = FMath::Max(M->BodyRadius18, (float)FMath::Min(B.BoxExtent.X, B.BoxExtent.Y) * (K.Way == RDL34gFlyer ? 0.3f : 0.8f)); }
	M->WildLeash = FMath::Max(M->WildLeash, (K.RoundM + 40.f) * 100.f);
	return M;
}

/** a flying or swimming body: a component of the generator's, no actor (From: where one that took off stood) */
bool ARDDungeonGenerator::LayDinoAir34(FRDDinos34::FLaid& L, int32 N, const FVector* From, const FVector& Her)
{
	const FRDDinos34::FHerd& H = L.H; const FRDDinoKind34& K = DinoKinds34[H.Kind]; FRDDinos34::FBody& B = L.Bs[N]; const uint32 Hh = FRDWildWorld::Hash(H.Id, 34170 + N, Wild->Seed);
	const float F0 = (Hh % 1000u) / 1000.f, F1 = ((Hh >> 10) % 1000u) / 1000.f; B.Clip = -1; B.Climb = 1.f;
	if (K.Way == RDL34gFlyer)
	{
		const float Big = FMath::Clamp((K.SpanCm - 145.f) / 900.f, 0.f, 1.f); B.R = FMath::Lerp(2500.f, 7000.f, Big) + F0 * FMath::Lerp(2500.f, 4000.f, Big); B.Speed = 500.f + 26.f * FMath::Sqrt(K.SpanCm);
		const FVector2D Cm = H.C + H.ToWater * 15.0; double Top = -1e9; for (int32 I = 0; I < 9; ++I) { const double Ri = I == 8 ? 0.0 : B.R * 0.01; Top = FMath::Max(Top, (double)Wild->Height(Cm.X + Ri * FMath::Cos(I * PI / 4.0), Cm.Y + Ri * FMath::Sin(I * PI / 4.0))); }
		B.C = FVector(Cm.X * 100.0, Cm.Y * 100.0, Wild->ToZ(Top) + 1200.f + F1 * 1500.f + K.SpanCm);
		// (on the side of its circle away from her)
		B.A = FMath::Atan2(B.C.Y - Her.Y, B.C.X - Her.X) + (F1 - 0.5f); B.Beat = 1.f + 5.f * F0; B.At = B.C + FVector(FMath::Cos(B.A), FMath::Sin(B.A), 0.0) * B.R;
		if (From) { B.From = B.At = *From; B.Climb = 0.f; B.ClimbS = FMath::Clamp(FVector::Dist(*From, B.C + FVector(FMath::Cos(B.A), FMath::Sin(B.A), 0.0) * B.R) / B.Speed, 4.0, 14.0); }
	}
	else if (K.Way == RDL34gBird)
	{
		const double Rr = 2.2 * FMath::Sqrt((double)N), Aa = N * 2.39996 + H.Phase; if (Rr + 1.8 > H.PondR || !K.Swim.Get()) return false;
		B.R = 90.f + 40.f * F0; B.Speed = 30.f + 15.f * F1; B.A = F1 * 2.f * PI; B.C = FVector((H.Pond.X + Rr * FMath::Cos(Aa)) * 100.0, (H.Pond.Y + Rr * FMath::Sin(Aa)) * 100.0, H.Surface - K.WaterlineCm * K.Row.Scale); B.At = B.C + FVector(FMath::Cos(B.A), FMath::Sin(B.A), 0.0) * B.R;
	}
	else
	{
		const double Rr = 1.5 * FMath::Sqrt((double)N), Aa = N * 2.39996 + H.Phase; const FVector2D P = (H.bShore ? H.Drink : H.C) + FVector2D(FMath::Cos(Aa), FMath::Sin(Aa)) * Rr;
		B.C = FVector(P.X * 100.0, P.Y * 100.0, 0.0); B.C.Z = FMath::Max((double)WildGroundZ(B.C), H.PondR > 0.f ? (double)H.Surface : -1e12); B.At = B.Goal = B.C + FVector(0, 0, 80.f + 60.f * F0); B.Wait = F1; B.Speed = 320.f;
	}
	USkeletalMeshComponent* C = NewObject<USkeletalMeshComponent>(this); C->SetSkeletalMesh(K.Mesh.Get()); C->SetMobility(EComponentMobility::Movable); C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetupAttachment(GetRootComponent()); C->bVisibleInRayTracing = false; C->SetCastShadow(K.Way != RDL34gFlit); C->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered; C->ComponentTags.Add(TEXT("RDDinoAir34"));
	C->RegisterComponent(); C->SetWorldLocation(B.At); C->SetWorldScale3D(FVector(K.Row.Scale * (0.94f + 0.12f * ((Hh >> 20) % 100u) / 100.f))); B.Air = C; return true;
}

void ARDDungeonGenerator::MoveDinoAir34(float Dt, const FVector& Her)
{
	FRDDinos34& St = Dinos34State(); if (Dt <= 0.f) return;
	for (auto& Kv : St.Laid)
	{
		const FRDDinoKind34& K = DinoKinds34[Kv.Value.H.Kind]; const float Waterline = K.WaterlineCm * K.Row.Scale;
		for (FRDDinos34::FBody& B : Kv.Value.Bs)
		{
			USkeletalMeshComponent* C = B.Air.Get(); if (!C) continue;
			auto Play = [&](int32 Ix, const TSoftObjectPtr<UAnimationAsset>& A) { if (B.Clip != Ix && A.Get()) { B.Clip = Ix; C->PlayAnimation(A.Get(), true); if (Ix != 0) C->SetPosition(St.Rand.FRand() * A.Get()->GetPlayLength(), false); } };
			FVector P = B.At; float Bank = 0.f;
			if (K.Way == RDL34gFlyer)
			{
				B.A = FMath::Fmod(B.A + B.Speed * Dt / B.R, 2.f * PI); P = B.C + FVector(FMath::Cos(B.A) * B.R, FMath::Sin(B.A) * B.R, FMath::Sin(B.A * 2.f + B.R) * 250.f);
				Bank = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan(B.Speed * B.Speed / (980.f * B.R))), 5.f, 35.f);
				if (B.Climb < 1.f) { B.Climb = FMath::Min(1.f, B.Climb + Dt / B.ClimbS); P = FMath::Lerp(B.From, P, FMath::SmoothStep(0.f, 1.f, B.Climb)); Bank *= B.Climb; Play(1, K.Flap); }
				else if (B.Clip < 0) Play(0, K.Glide);
				else if ((B.Beat -= Dt) <= 0.f) { if (B.Clip == 0) { Play(1, K.Flap); B.Beat = K.Flap.Get() ? FMath::Max(0.8f, K.Flap->GetPlayLength() * St.Rand.RandRange(2, 5)) : 1.f; } else { Play(0, K.Glide); B.Beat = St.Rand.FRandRange(3.f, 9.f); } }
			}
			else if (K.Way == RDL34gBird)
			{
				// (she comes near: it beats along the water a while)
				if (FVector::Dist2D(B.At, Her) < 1000.f) B.Fright = 3.f;
				B.Fright = FMath::Max(0.f, B.Fright - Dt); const float V = B.Speed * (B.Fright > 0.f ? 3.f : 1.f);
				B.A = FMath::Fmod(B.A + V * Dt / B.R, 2.f * PI); P = B.C + FVector(FMath::Cos(B.A) * B.R, FMath::Sin(B.A) * B.R, 0.0); P.Z = Kv.Value.H.Surface - Waterline; if (B.Fright > 0.f) Play(1, K.Flutter); else Play(0, K.Swim);
			}
			else
			{
				if (B.Wait > 0.f)
				{
					Play(0, K.Hover);
					if ((B.Wait -= Dt) <= 0.f) { const float A = St.Rand.FRand() * 2.f * PI, R = St.Rand.FRandRange(60.f, 300.f); B.Goal = B.C + FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, 0.0); B.Goal.Z = FMath::Max((double)WildGroundZ(B.Goal), Kv.Value.H.PondR > 0.f ? (double)Kv.Value.H.Surface : -1e12) + St.Rand.FRandRange(45.f, 170.f); }
				}
				else { Play(1, K.Fly); P = FMath::VInterpConstantTo(B.At, B.Goal, Dt, B.Speed); if (P.Equals(B.Goal, 1.0)) B.Wait = St.Rand.FRandRange(0.4f, 1.8f); }
			}
			const FVector Mv = P - B.At;
			// (its head along its way: a circle's by its tangent, else by the way it moved)
			if (K.Way != RDL34gFlit && B.Climb >= 1.f) B.Yaw = FMath::RadiansToDegrees(B.A) + 90.f; else if (Mv.Size2D() > 0.5f) B.Yaw = Mv.Rotation().Yaw;
			B.At = P; C->SetWorldLocationAndRotation(P, FRotator(0.f, B.Yaw, 0.f).Quaternion() * FRotator(0.f, 0.f, Bank).Quaternion() * FRotator(0.f, K.Row.MeshYaw, 0.f).Quaternion());
		}
	}
}

void ARDDungeonGenerator::DropDino34(int32 Id)
{
	FRDDinos34::FLaid* L = DinosNow34.IsValid() ? DinosNow34->Laid.Find(Id) : nullptr; if (!L) return;
	for (FRDDinos34::FBody& B : L->Bs) { if (B.M.IsValid() && !B.M->IsDead()) B.M->Destroy(); if (B.Air.IsValid()) B.Air->DestroyComponent(); }
	DinosNow34->Laid.Remove(Id);
}

// ------------------------------------------------------------------------------------------------ round her
void ARDDungeonGenerator::TickDinos34(float Dt, const FVector& Her)
{
	if (!bWild || DinoKinds34.Num() == 0 || !IsWildReady() || !Wild.IsValid()) return;
	FRDDinos34& St = Dinos34State(); const double T0 = FPlatformTime::Seconds();
	ON_SCOPE_EXIT { const double Ms = (FPlatformTime::Seconds() - T0) * 1000.0; St.MsSum += Ms; ++St.MsN; St.MsMost = FMath::Max(St.MsMost, Ms); };
	if (CVarRDDinos34.GetValueOnGameThread() == 0)
	{
		TArray<int32> Ids; St.Laid.GetKeys(Ids); for (const int32 Id : Ids) DropDino34(Id);
		for (auto& Kv : St.Loads) if (Kv.Value.Handle.IsValid()) Kv.Value.Handle->ReleaseHandle();
		St.Loads.Reset(); return;
	}
	MoveDinoAir34(Dt, Her);
	if ((St.Look -= Dt) > 0.f) return;
	St.Look = 0.2f;
	const FVector2D H2(Her.X / 100.0, Her.Y / 100.0); const double Now = GetWorld()->GetTimeSeconds(); const bool bDay = DayLight > 0.3f;
	const FIntPoint C0(FMath::FloorToInt32(H2.X / RDL34gCell), FMath::FloorToInt32(H2.Y / RDL34gCell));
	if (St.Cells.Num() > 3000) St.Cells.Reset();
	// ---- the bodies there are, of both lists
	int32 Bodies = 0, Theirs = 0, Air = 0;
	for (const auto& Kv : St.Laid) for (const FRDDinos34::FBody& B : Kv.Value.Bs) { if (B.M.IsValid() && !B.M->IsDead()) ++Bodies; if (B.Air.IsValid()) ++Air; }
	for (const auto& Kv : Herds32) for (const TWeakObjectPtr<ARDMonster>& M : Kv.Value.Ms) if (M.IsValid() && !M->IsDead()) ++Theirs;
	const int32 Most = FMath::Max(CVarRDDinoBodies34.GetValueOnGameThread() - Theirs, 16), MostAir = CVarRDDinoAir34.GetValueOnGameThread();
	// ---- the herds near her, the nearest first
	struct FNear { double D; FRDDinos34::FHerd H; FVector2D P; }; TArray<FNear> Ns; bool bAsked = false;
	auto Note = [&](const FRDDinos34::FHerd& H) { const FVector2D P = HerdPoint34(H, Now); Ns.Add({ FVector2D::Distance(P, H2), H, P }); };
	for (int32 I = -1; I <= 1; ++I) for (int32 J = -1; J <= 1; ++J)
	{
		// (one cell drawn a tick: each asks the world some hundred points)
		const FIntPoint Cl = C0 + FIntPoint(I, J); const bool bKnown = St.Cells.Contains(Cl); if (!bKnown && bAsked) continue; bAsked |= !bKnown;
		TArray<FRDDinos34::FHerd> Hs; HerdsOf34(Cl, Hs); for (const FRDDinos34::FHerd& H : Hs) Note(H);
	}
	for (const auto& Kv : St.Laid) if (Kv.Key >= RDL34gTests) Note(Kv.Value.H);
	Ns.Sort([](const FNear& A, const FNear& B) { return A.D < B.D; });
	TSet<int32> Keep; bool bLaid = false; double WantD = -1.0;
	const URDGameInstance* GI = URDGameInstance::Of(this);
	for (const FNear& N : Ns)
	{
		const FRDDinoKind34& Kd = DinoKinds34[N.H.Kind]; const float Reach = RDL34gReach(Kd, DinoReachM34); FRDDinos34::FLaid* L = St.Laid.Find(N.H.Id); const bool bTest = N.H.Id >= RDL34gTests;
		if (!bTest && N.D > Reach + (L ? 80.f : 60.f)) continue;
		const bool bReady = DinoLoaded34(N.H.Kind, false);          // (asked for 60 m before it is laid)
		if (L) Keep.Add(N.H.Id);
		if (!bReady || (!L && N.D > Reach)) continue;
		if (!L)
		{
			// (a herd is begun only where there is room for some of it: a body or two of a far one came and went)
			if (Kd.Way != RDL34gFlit && Most - Bodies < FMath::Min(N.H.N, 3)) { if (WantD < 0.0) WantD = N.D; continue; }
			FRDDinos34::FLaid Nl; Nl.H = N.H; Nl.Bs.SetNum(N.H.N); Nl.Down.Init(false, N.H.N); for (int32 K = 0; K < N.H.N; ++K) Nl.Down[K] = St.Down.Contains(RDL34gKey(N.H.Id, K)) || (GI && GI->WildKilled.Contains(RDL34gKey(N.H.Id, K)));
			L = &St.Laid.Add(N.H.Id, MoveTemp(Nl)); Keep.Add(N.H.Id);
		}
		L->D = N.D; FVector2D P = N.P;
		// ---- a hunter's round: by the nearest herd of either list, one time in three
		const bool bStalks = Kd.bHunter && Kd.Way != RDL34gFlyer && ((int64)(Now / 120.0) + N.H.Id) % 3 == 0;
		if (bStalks)
		{
			double Bd = 220.0; for (const FNear& O : Ns) if (DinoKinds34[O.H.Kind].bPassive && St.Laid.Contains(O.H.Id)) { const double D = FVector2D::Distance(O.P, N.P); if (D < Bd) { Bd = D; P = O.P; } }
			for (const auto& Kv : Herds32) if (HerdKinds32.IsValidIndex(Kv.Value.H.Kind) && HerdKinds32[Kv.Value.H.Kind].bPassive) { const FVector2D O = HerdPoint32(Kv.Value.H, Now); const double D = FVector2D::Distance(O, N.P); if (D < Bd) { Bd = D; P = O; } }
		}
		const FVector2D Dr = (HerdPoint34(L->H, Now + 1.0) - HerdPoint34(L->H, Now)) * 100.0; const double Sp = Kd.SpreadM, Near = bTest ? 0.0 : Kd.Way == RDL34gFlit ? 12.0 : Kd.HeightCm < 100.f ? 25.0 : 45.0;
		for (int32 K = 0; K < L->H.N; ++K)
		{
			// (its own place in it: a sunflower's; on a shore those that would stand in the water on the land's side)
			const double Rr = K == 0 ? 0.0 : Sp * FMath::Sqrt((double)K), Aa = K * 2.39996 + N.H.Phase; FVector2D Of = FVector2D(FMath::Cos(Aa), FMath::Sin(Aa)) * Rr;
			if (L->H.bShore || (L->H.bDrinks && FVector2D::Distance(P, L->H.Drink) < Rr + 4.0)) { const double In = FVector2D::DotProduct(Of, L->H.ToWater); if (In > 0.0) Of -= L->H.ToWater * (2.0 * In); }
			const FVector2D Q = P + Of; FRDDinos34::FBody& B = L->Bs[K]; ARDMonster* M = B.M.Get();
			// (which fly or swim: by its own hash; a pterosaur's by day alone)
			const uint32 Ha = FRDWildWorld::Hash(L->H.Id, 34190 + K, Wild->Seed) % 100u;
			const bool bAirs = Kd.Way == RDL34gFlit ? bDay : Kd.Way == RDL34gFlyer ? bDay && (B.bTook || Ha >= 40u) : Kd.Way == RDL34gBird ? Kd.WaterlineCm > 0.f && L->H.PondR >= 4.f && Ha < 75u : false;
			if (B.Air.IsValid())
			{
				if (!bAirs) { B.Air->DestroyComponent(); B.Air.Reset(); B.bTook = false; --Air; }
				continue;
			}
			if (!M)
			{
				if (L->Down[K] || bLaid || L->Gone.Contains(K) || (Kd.Way == RDL34gFlit && !bAirs)) continue;
				if (bAirs)
				{
					if (Air >= MostAir || (Kd.Way != RDL34gFlyer && FVector2D::Distance(Q, H2) < Near)) continue;
					if (LayDinoAir34(*L, K, nullptr, Her)) { bLaid = true; ++Air; ++St.LaidEver; St.Seen.Add(L->H.Kind); continue; }
					if (Kd.Way != RDL34gBird) { L->Gone.Add(K); continue; }          // (no room on the water: it stands on the shore)
				}
				if (Bodies >= Most) { if (WantD < 0.0) WantD = N.D; continue; }
				if (FVector2D::Distance(Q, H2) < Near) continue;
				FRDWSample S; RDL34gSample(*Wild, Q.X, Q.Y, S); if (S.WaterKind != 0 || S.Lava > 0.05f) { L->Gone.Add(K); continue; }
				M = LayDinoOne34(L->H, K, Q); if (!M) { L->Gone.Add(K); continue; }
				B.M = M; bLaid = true; ++Bodies; ++St.LaidEver; St.Seen.Add(L->H.Kind);
			}
			if (M->IsDead()) continue;
			// ---- a pterosaur that is frightened, or has her within 14 m, takes off (the great one fights)
			if (Kd.Way == RDL34gFlyer && M->bFlees32 && bDay && Kd.Flap.Get() && (Now < M->FleeUntil32 || FVector::Dist2D(M->GetActorLocation(), Her) < 1400.f))
			{
				const FVector From = M->GetActorLocation() - FVector(0, 0, M->GetSimpleCollisionHalfHeight());
				if (LayDinoAir34(*L, K, &From, Her)) { M->Destroy(); B.M.Reset(); B.bTook = true; ++Air; --Bodies; }
				continue;
			}
			if (M->IsAggro()) continue;
			// ---- toward its place in the herd, at the herd's pace and its own (the list's PR 8)
			const double D = FVector2D::Distance(FVector2D(M->GetActorLocation()) / 100.0, Q); const bool bFar = D > FMath::Max(Sp * 0.6, Kd.HeightCm < 100.f ? 2.0 : 4.0);
			M->HomeAt = FVector(Q.X * 100.0, Q.Y * 100.0, WildGroundZ(FVector(Q.X * 100.0, Q.Y * 100.0, 0.0)) + 100.f);
			if (!RDGait34On()) { M->HerdSpeed34 = 0.f; if (bFar) M->WalkTo15(M->HomeAt); }
			else M->HerdGo34(M->HomeAt, bStalks ? FVector::ZeroVector : FVector(Dr.X, Dr.Y, 0.0), bFar);
		}
	}
	// ---- the full number stands and a nearer herd waits: the farthest one goes (when it is well behind it and out in the distance)
	if (WantD >= 0.0 && Bodies >= Most - 2)
	{
		int32 Far = -1; double Fd = FMath::Max(WantD + 60.0, 120.0);
		for (const auto& Kv : St.Laid)
		{
			if (Kv.Key >= RDL34gTests || !Keep.Contains(Kv.Key) || Kv.Value.D <= Fd) continue;
			bool bBusy = false, bAny = false; for (const FRDDinos34::FBody& B : Kv.Value.Bs) if (B.M.IsValid() && !B.M->IsDead()) { bAny = true; bBusy |= B.M->IsAggro(); }
			if (bAny && !bBusy) { Far = Kv.Key; Fd = Kv.Value.D; }
		}
		if (Far >= 0) DropDino34(Far);
	}
	// ---- those left behind, unless they are after somebody
	TArray<int32> Go;
	for (const auto& Kv : St.Laid)
	{
		if (Keep.Contains(Kv.Key)) continue;
		bool bBusy = false; for (const FRDDinos34::FBody& B : Kv.Value.Bs) if (B.M.IsValid() && !B.M->IsDead() && B.M->IsAggro() && FVector::Dist2D(B.M->GetActorLocation(), Her) < 60000.f) bBusy = true;
		if (!bBusy) Go.Add(Kv.Key); else DinoLoaded34(Kv.Value.H.Kind, false);
	}
	for (const int32 Id : Go) DropDino34(Id);
	// ---- a kind nobody has asked for in 20 s let go (the engine's next collection frees it)
	for (auto It = St.Loads.CreateIterator(); It; ++It) if (!It.Value().bBad && Now - It.Value().Used > 20.0) { if (It.Value().Handle.IsValid()) It.Value().Handle->ReleaseHandle(); It.RemoveCurrent(); }
}

bool ARDDungeonGenerator::OnDinoKilled34(ARDMonster* M, bool bHers)
{
	if (!M || M->HerdId32 < RDL34gIds || !DinosNow34.IsValid()) return false;
	WildRoamers.AddUnique(M);          // (its body gone once she is 250 m off)
	FRDDinos34::FLaid* L = DinosNow34->Laid.Find(M->HerdId32); if (!L) return false;
	const int32 N = L->Bs.IndexOfByPredicate([&](const FRDDinos34::FBody& B) { return B.M.Get() == M; }); if (N < 0) return false;
	L->Down[N] = true; const int32 Id = L->H.Id; const int64 Key = RDL34gKey(Id, N);
	if (!bHers) { DinosNow34->Down.Add(Key); return true; }
	if (URDGameInstance* GI = URDGameInstance::Of(this); GI && Id < RDL34gTests) GI->WildKilled.AddUnique(Key);
	TArray<FName> Got; const TArray<FString>& Lt = DinoKinds34[L->H.Kind].Loot;
	for (int32 I = 0; I < Lt.Num(); ++I)
	{
		FString It, Ch; if (!Lt[I].Split(TEXT("|"), &It, &Ch)) { It = Lt[I]; Ch = TEXT("1"); }
		if (FindItem(FName(*It)) >= 0 && FRDWildWorld::Rand01(Id, N * 16 + I, 34180u) < FCString::Atof(*Ch)) Got.Add(FName(*It));
	}
	if (Got.Num() > 0) DropHarvest(M->GetActorLocation(), Got, FMath::Max(M->Tier, 1));
	return true;
}

ARDMonster* ARDDungeonGenerator::DinoShaker34(const FVector& Her, float& BestD) const
{
	ARDMonster* Best = nullptr; if (!DinosNow34.IsValid()) return Best;
	for (const auto& Kv : DinosNow34->Laid)
		if (DinoKinds34[Kv.Value.H.Kind].bShakes)
			for (const FRDDinos34::FBody& B : Kv.Value.Bs)
				if (ARDMonster* M = B.M.Get(); M && !M->IsDead() && M->GetVelocity().Size2D() > 30.f) { const float D = FVector::Dist2D(M->GetActorLocation(), Her); if (D < BestD) { BestD = D; Best = M; } }
	return Best;
}

// ================================================================================================ the tests
TArray<FString> ARDDungeonGenerator::GetDinos34(float Xm, float Ym, float HalfM) const
{
	// "id|kind|family|way|company|place|tier|n|round's middle x|y|round|now x|y|pond's radius|drinks|each body: x:y:cm/s:dead:aggro;...|how many fly or swim"
	TArray<FString> Out; if (!IsWildReady() || !Wild.IsValid() || CVarRDDinos34.GetValueOnGameThread() == 0) return Out;
	const double Now = GetWorld()->GetTimeSeconds(); const FRDDinos34& St = Dinos34State();
	auto Say = [&](const FRDDinos34::FHerd& H)
	{
		const FRDDinos34::FLaid* L = St.Laid.Find(H.Id); const FVector2D P = HerdPoint34(H, Now); const FRDDinoKind34& K = DinoKinds34[H.Kind]; FString Ms; int32 Na = 0;
		if (L) for (const FRDDinos34::FBody& B : L->Bs) { if (B.Air.IsValid()) ++Na; if (const ARDMonster* M = B.M.Get()) Ms += FString::Printf(TEXT("%s%.0f:%.0f:%.0f:%d:%d"), Ms.IsEmpty() ? TEXT("") : TEXT(";"), M->GetActorLocation().X, M->GetActorLocation().Y, M->GetVelocity().Size2D(), M->IsDead() ? 1 : 0, M->IsAggro() ? 1 : 0); }
		Out.Add(FString::Printf(TEXT("%d|%s|%s|%s|%s|%s|%d|%d|%.1f|%.1f|%.1f|%.1f|%.1f|%.1f|%d|%s|%d"), H.Id, *K.Row.Name.ToString(), *K.Family.ToString(), *K.Way.ToString(), *H.Company.ToString(), *H.Place.ToString(), H.Tier, H.N, H.C.X, H.C.Y, H.R, P.X, P.Y, H.PondR, H.bDrinks ? 1 : 0, Ms.IsEmpty() ? TEXT("-") : *Ms, Na));
	};
	const FIntPoint A(FMath::FloorToInt32((Xm - HalfM) / RDL34gCell), FMath::FloorToInt32((Ym - HalfM) / RDL34gCell)), B(FMath::FloorToInt32((Xm + HalfM) / RDL34gCell), FMath::FloorToInt32((Ym + HalfM) / RDL34gCell));
	for (int32 I = A.X; I <= B.X; ++I) for (int32 J = A.Y; J <= B.Y; ++J) { TArray<FRDDinos34::FHerd> Hs; HerdsOf34(FIntPoint(I, J), Hs); for (const FRDDinos34::FHerd& H : Hs) Say(H); }
	for (const auto& Kv : St.Laid) if (Kv.Key >= RDL34gTests) Say(Kv.Value.H);
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetDinoAir34() const
{
	// "herd|kind|way|x|y|z|over the ground cm|over the pond's face cm|its waterline|clip|climbing"
	TArray<FString> Out; if (!DinosNow34.IsValid()) return Out;
	for (const auto& Kv : DinosNow34->Laid)
	{
		const FRDDinoKind34& K = DinoKinds34[Kv.Value.H.Kind];
		for (const FRDDinos34::FBody& B : Kv.Value.Bs)
			if (const USkeletalMeshComponent* C = B.Air.Get())
			{
				const FVector P = C->GetComponentLocation(); const TSoftObjectPtr<UAnimationAsset>& A = K.Way == RDL34gFlyer ? (B.Clip == 1 ? K.Flap : K.Glide) : K.Way == RDL34gBird ? (B.Clip == 1 ? K.Flutter : K.Swim) : B.Clip == 1 ? K.Fly : K.Hover;
				Out.Add(FString::Printf(TEXT("%d|%s|%s|%.0f|%.0f|%.1f|%.1f|%.1f|%.1f|%s|%d"), Kv.Key, *K.Row.Name.ToString(), *K.Way.ToString(), P.X, P.Y, P.Z, P.Z - WildGroundZ(P), P.Z - Kv.Value.H.Surface, K.WaterlineCm * K.Row.Scale, *A.GetAssetName(), B.Climb < 1.f ? 1 : 0));
			}
	}
	return Out;
}

FString ARDDungeonGenerator::GetDinoState34(bool bReset)
{
	// "kinds|companies|loaded|bad|herds laid|bodies|flying and swimming|list 32's bodies|laid since the start|kinds laid since|a tick ms|the most ms"
	FRDDinos34& St = Dinos34State(); int32 Bodies = 0, Air = 0, Theirs = 0, Bad = 0, Ok = 0;
	for (const auto& Kv : St.Laid) for (const FRDDinos34::FBody& B : Kv.Value.Bs) { if (B.M.IsValid() && !B.M->IsDead()) ++Bodies; if (B.Air.IsValid()) ++Air; }
	for (const auto& Kv : Herds32) for (const TWeakObjectPtr<ARDMonster>& M : Kv.Value.Ms) if (M.IsValid() && !M->IsDead()) ++Theirs;
	for (const auto& Kv : St.Loads) if (Kv.Value.bBad) ++Bad; else if (Kv.Value.Handle.IsValid() && Kv.Value.Handle->HasLoadCompleted()) ++Ok;
	const FString S = FString::Printf(TEXT("%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%.4f|%.3f"), DinoKinds34.Num(), DinoCompanies34.Num(), Ok, Bad, St.Laid.Num(), Bodies, Air, Theirs, St.LaidEver, St.Seen.Num(), St.MsN > 0 ? St.MsSum / St.MsN : 0.0, St.MsMost);
	if (bReset) { St.MsSum = St.MsMost = 0.0; St.MsN = 0; St.LaidEver = 0; St.Seen.Reset(); }
	return S;
}

FString ARDDungeonGenerator::CheckDino34(FName Kind)
{
	// (the table's row against its assets, loaded now: "kind|family|way|levels of detail|bones|materials|clips|what is wrong, -")
	const int32 Ix = DinoKinds34.IndexOfByPredicate([&](const FRDDinoKind34& X) { return X.Row.Name == Kind; }); if (Ix < 0) return FString();
	const FRDDinoKind34& K = DinoKinds34[Ix]; const bool bIn = DinoLoaded34(Ix, true); const USkeletalMesh* M = K.Mesh.Get(); TArray<FString> Bad; int32 Nc = 0;
	if (!bIn || !M) Bad.Add(TEXT("no mesh"));
	auto Clip = [&](const TCHAR* What, const TSoftObjectPtr<UAnimationAsset>& A, bool bMust) { if (A.IsNull()) { if (bMust) Bad.Add(FString(TEXT("no ")) + What); return; } const UAnimationAsset* C = A.Get(); if (!C) Bad.Add(FString(TEXT("not loaded ")) + What); else { ++Nc; if (C->GetPlayLength() < 0.1f) Bad.Add(FString(TEXT("empty ")) + What); if (M && C->GetSkeleton() != M->GetSkeleton()) Bad.Add(FString(TEXT("another skeleton ")) + What); } };
	const bool bFlit = K.Way == RDL34gFlit, bFlyer = K.Way == RDL34gFlyer, bSwims = K.WaterlineCm > 0.f;
	Clip(TEXT("Idle"), K.Idle, !bFlit); Clip(TEXT("Walk"), K.Walk, !bFlit); Clip(TEXT("Run"), K.Run, K.Row.RunSpeed > 0.f && K.Way != RDL34gFlit && !K.Run.IsNull()); Clip(TEXT("Hit"), K.Hit, !bFlit); Clip(TEXT("Death"), K.Death, true); Clip(TEXT("Roar"), K.Roar, false);
	Clip(TEXT("Glide"), K.Glide, bFlyer); Clip(TEXT("Flap"), K.Flap, bFlyer); Clip(TEXT("Swim"), K.Swim, bSwims); Clip(TEXT("Flutter"), K.Flutter, bSwims); Clip(TEXT("Hover"), K.Hover, bFlit); Clip(TEXT("Fly"), K.Fly, bFlit);
	for (const TSoftObjectPtr<UAnimationAsset>& A : K.Attacks) Clip(TEXT("Attack"), A, true);
	for (const TSoftObjectPtr<UAnimationAsset>& A : K.Rests) Clip(TEXT("Rest"), A, true);
	if (K.Attacks.Num() != K.Row.HitTimes.Num() || (!bFlit && K.Attacks.Num() == 0)) Bad.Add(TEXT("blows without their times"));
	for (int32 I = 0; I < K.Attacks.Num(); ++I) if (const UAnimationAsset* A = K.Attacks[I].Get(); A && K.Row.HitTimes.IsValidIndex(I) && K.Row.HitTimes[I] >= A->GetPlayLength()) Bad.Add(TEXT("a blow lands after its clip"));
	if (M) for (const FName& B : K.Row.BodyBones) if (M->GetRefSkeleton().FindBoneIndex(B) == INDEX_NONE) Bad.Add(FString(TEXT("no bone ")) + B.ToString());
	if (M && M->GetLODNum() < 3) Bad.Add(TEXT("no levels of detail"));
	if (M) for (const FSkeletalMaterial& Mt : M->GetMaterials()) if (!Mt.MaterialInterface) Bad.Add(TEXT("a slot without a material"));
	for (const FString& Ln : K.Loot) { FString It, Ch; if (!Ln.Split(TEXT("|"), &It, &Ch)) It = Ln; if (FindItem(FName(*It)) < 0) Bad.Add(FString(TEXT("no item ")) + It); }
	return FString::Printf(TEXT("%s|%s|%s|%d|%d|%d|%d|%s"), *Kind.ToString(), *K.Family.ToString(), *K.Way.ToString(), M ? M->GetLODNum() : 0, M ? M->GetRefSkeleton().GetNum() : 0, M ? M->GetMaterials().Num() : 0, Nc, Bad.Num() ? *FString::Join(Bad, TEXT(", ")) : TEXT("-"));
}

ARDMonster* ARDDungeonGenerator::SpawnTestDino34(FName Kind, float Xm, float Ym, int32 Tier, float Yaw)
{
	const int32 Ix = DinoKinds34.IndexOfByPredicate([&](const FRDDinoKind34& X) { return X.Row.Name == Kind; }); FRDMonsterDef D;
	if (Ix < 0 || !DinoLoaded34(Ix, true) || !RDL34gRow(DinoKinds34[Ix], D)) return nullptr;
	const FVector G(Xm * 100.0, Ym * 100.0, WildGroundZ(FVector(Xm * 100.0, Ym * 100.0, 0.0)));
	ARDMonster* M = SpawnWildMonsterAt(D, G, Yaw, 3416, FMath::Clamp(Tier, 1, GameTierMax), 1.f, FString()); if (M) M->bPassive18 = DinoKinds34[Ix].bPassive; return M;
}

int32 ARDDungeonGenerator::LayTestDinos34(FName Kind, float Xm, float Ym, int32 N, int32 Tier)
{
	// (a herd of the kind there, its bodies laid one a tick however near she is; by the water nearest within 60 m when it swims)
	const int32 Ix = DinoKinds34.IndexOfByPredicate([&](const FRDDinoKind34& X) { return X.Row.Name == Kind; }); if (Ix < 0 || !Wild.IsValid() || !DinoLoaded34(Ix, true)) return -1;
	FRDDinos34& St = Dinos34State(); FRDDinos34::FLaid L; FRDDinos34::FHerd& H = L.H; H.Kind = Ix; H.R = 6.f; H.C = FVector2D(Xm - 6.0, Ym); H.N = FMath::Clamp(N, 1, 30); H.Tier = FMath::Clamp(Tier, 1, GameTierMax); H.Company = TEXT("Test"); H.Place = RDL34gOpen; H.Id = RDL34gTests + St.Tests++; H.Drink = H.C;
	if (DinoKinds34[Ix].WaterlineCm > 0.f)
		for (float Dq = 0.f; Dq <= 60.f && H.PondR <= 0.f; Dq += 4.f) for (int32 K = 0; K < 16 && H.PondR <= 0.f; ++K)
		{
			const FVector2D P(Xm + Dq * FMath::Cos(K * PI / 8.0), Ym + Dq * FMath::Sin(K * PI / 8.0)); FRDWSample Q; RDL34gSample(*Wild, P.X, P.Y, Q); if (!RDL34gStill(Q)) continue;
			bool bAll = true; for (int32 J = 0; J < 8 && bAll; ++J) { FRDWSample E; RDL34gSample(*Wild, P.X + 5.0 * FMath::Cos(J * PI / 4.0), P.Y + 5.0 * FMath::Sin(J * PI / 4.0), E); bAll = RDL34gStill(E); }
			if (bAll) { H.Pond = P; H.PondR = 5.f; H.Surface = Wild->ToZ(Q.Water); H.Place = RDL34gWater; }
		}
	L.Bs.SetNum(H.N); L.Down.Init(false, H.N); const int32 Id = H.Id; St.Laid.Add(Id, MoveTemp(L)); return Id;
}

void ARDDungeonGenerator::ClearTestDinos34()
{
	if (!DinosNow34.IsValid()) return;
	TArray<int32> Ids; DinosNow34->Laid.GetKeys(Ids); for (const int32 Id : Ids) if (Id >= RDL34gTests) DropDino34(Id);
}

// ------------------------------------------------------------------------------------------------ a long body on a slope
/** a body 15 m long laid level on a slope has its head or its tail in the air (d16a's picture of the dead Shantungosaurus): the ground's rise from half its length behind it to
 *  half its length before it, and from side to side, asked every 0.25 s (every 0.1 s as it falls), its mesh turned toward it. One on two feet stands upright and lies along it. */
void ARDMonster::TickLean34(float Dt)
{
	ARDDungeonGenerator* G = Section ? Section->Generator.Get() : nullptr; USkeletalMeshComponent* M = GetMesh();
	if (!G || !M || !M->GetSkeletalMeshAsset()) return;
	const bool bFirst = LeanHalf34 < 0.f;          // (as it is laid it stands along the slope at once)
	if (bFirst)
	{
		const FBoxSphereBounds B = M->GetSkeletalMeshAsset()->GetBounds(); const float Sc = M->GetComponentScale().X;
		LeanHalf34 = FMath::Clamp(0.45f * (float)FMath::Max(B.BoxExtent.X, B.BoxExtent.Y) * Sc, 40.f, 700.f); LeanBase34 = M->GetRelativeRotation().Quaternion();
		const FReferenceSkeleton& Rs = M->GetSkeletalMeshAsset()->GetRefSkeleton(); const int32 Hand = Rs.FindBoneIndex(TEXT("hand_l"));
		const int32 Foot = Rs.FindBoneIndex(TEXT("foot_l"));
		bFourFeet34 = Hand != INDEX_NONE && Foot != INDEX_NONE && FAnimationRuntime::GetComponentSpaceTransformRefPose(Rs, Hand).GetLocation().Z < 0.24 * B.BoxExtent.Z;
		if (bFourFeet34)
		{
			// (where its feet are along its body: alive it stands on them, whatever its neck and tail reach over: d16l's Brachiosaurus had a foot 36 cm in the ground)
			FeetFore34 = LeanBase34.RotateVector(FAnimationRuntime::GetComponentSpaceTransformRefPose(Rs, Hand).GetLocation() * Sc).X; FeetHind34 = LeanBase34.RotateVector(FAnimationRuntime::GetComponentSpaceTransformRefPose(Rs, Foot).GetLocation() * Sc).X;
			bFourFeet34 = FeetFore34 - FeetHind34 > 15.f;
		}
	}
	if ((LeanNext34 -= Dt) <= 0.f)
	{
		LeanNext34 = bDead ? 0.1f : 0.25f; LeanTo34 = FVector2f::ZeroVector;
		if (CVarRDLean34.GetValueOnGameThread() != 0 && (bDead || (bFourFeet34 && M->WasRecentlyRendered(0.5f))))
		{
			const FVector L = GetActorLocation(), F = GetActorForwardVector().GetSafeNormal2D(), S(-F.Y, F.X, 0.f); const float W = 0.45f * LeanHalf34;
			const float Fore = bDead ? LeanHalf34 : FeetFore34, Hind = bDead ? -LeanHalf34 : FeetHind34;
			const float Up = G->WildGroundZ(L + F * Fore) - G->WildGroundZ(L + F * Hind), Rt = G->WildGroundZ(L + S * W) - G->WildGroundZ(L - S * W);
			LeanTo34 = FVector2f(FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Up, Fore - Hind)), -28.f, 28.f), FMath::Clamp(-FMath::RadiansToDegrees(FMath::Atan2(Rt, 2.f * W)), -28.f, 28.f));
			if (!bDead) LeanTo34.Y *= 0.5f;          // (alive it stands half against a slope to its side)
		}
	}
	if (bFirst) Lean34 = LeanTo34;
	const FVector2f Was = bFirst ? FVector2f::ZeroVector : Lean34; Lean34 += (LeanTo34 - Lean34) * FMath::Clamp(Dt * (bDead ? 6.f : 2.5f), 0.f, 1.f);
	if ((Lean34 - LeanTo34).Size() < 0.05f) Lean34 = LeanTo34;
	if (Lean34 != Was) M->SetRelativeRotation(FRotator(Lean34.X, 0.f, Lean34.Y).Quaternion() * LeanBase34);
}
