// The user's list of 2026-12-28 (docs/improvements34.txt; the plan docs/improvements34_plan.md), PR 15, item 13: "the dinosaur steppes should be more
// lush, looking like these examples ... try to match the pictures in the amount of diverse flora and fauna found in the dinosaur steppes". The pictures
// are a lakeside land of araucarias, redwoods, tree ferns, cycads and palms over ferns, horsetails, reeds and lily pads, with mossed logs, hanging moss,
// mist and water falling from the rocks. All of it behind rd.Steppes34 (0: the steppes as list 32 left them):
//   the pools    still water in the steppes' own hollows: one try in each 320 m cell and a lake in most 1280 m cells, walked down the bare land to a
//                hollow, as large as stays inside its cell and off everything that is there (roads, trails, places, terraces, landmarks, waystones,
//                towns, dry channels, other water), its face 30 cm under the lowest ground round it, so it never runs over. A LATE LAYER: a pure
//                function of the seed and the cell that FRDWildWorld::Sample does not know, so no save, place, road or number of the world changes.
//                Every reader that must see the water is told: the chunks (the drawn ground and water, the collision, the wading and swimming floor,
//                the plants and their water rules, the wet banks), the game's own water and ground (WildWaterZAt, WildGroundZ), the animals, the
//                spots found in play, the decals and the maps close in (RDPool34Apply); RDPool34At and RDPool34Near for the animals' herds
//   the plants   987 steppes appends SourceArt/list34/steppes34.json's entries to the steppes' foliage (FRDWildFoliage::Steppes34 1), each with how
//                far it keeps to the woods or the meadows (Wood34) and to the pools' shores (Shore34); the woods are a slow noise's patches and the
//                galleries round the pools, each pool with one side left open to the view. A chunk's job reads the switch once (StampWildGround28)
//   the falls    a rock outcrop on a lake's highest bank with a spring falling from it (987's rock from blender_numpy/plants34.py, Nature Water FX's
//                fall), near her only
//   the mist     low over the pools and in the woods, thicker at night; the light shafts under the woods by day (the jungle's meshes)
// Measured offline by RDWildProbe -Pools34; its test 888 steppes34.
#include "RD/RDList34h.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWildChunkData.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Async/ParallelFor.h"
#include <atomic>
DEFINE_LOG_CATEGORY_STATIC(LogRDList34h, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDSteppes34(TEXT("rd.Steppes34"), 1,
		TEXT("The list of 2026-12-28, PR 15: the dinosaur steppes lush: pools and lakes in their hollows, woods, reeds, lilies, flowers, falls and mist (1), or as list 32 left them (0). A change drops the chunks round her and makes them again"));
	TAutoConsoleVariable<float> CVarRDSteppes34Density(TEXT("rd.Steppes34Density"), 1.f,
		TEXT("The share of the steppes' new plants laid (0.05 to 1; their cost measured): each plant kept by a draw of its own. The chunks asked after a change take it"));
	TAutoConsoleVariable<int32> CVarRDSteppes34Mist(TEXT("rd.Steppes34Mist"), 1, TEXT("The steppes' low mist over their pools and in their woods, and the light shafts by day (1), or none (0)"));
	TAutoConsoleVariable<int32> CVarRDSteppes34Falls(TEXT("rd.Steppes34Falls"), 1, TEXT("The rock outcrops with a falling spring by the steppes' lakes (1), or none (0)"));

	/** whether the pools are shown now (the flip's state, set on the game thread; the map's and the decals' workers read it) */
	std::atomic<int32> GRDS34hShown{ 0 };

	constexpr double RDS34hPoolCell = 320.0, RDS34hLakeCell = 1280.0;
	constexpr float RDS34hBankM = 24.f;          // (past the water's edge: the bank eased into the land)
	constexpr float RDS34hShoreM = 75.f;         // (the farthest a wood's gallery or an entry's shore range looks for a pool)
	constexpr float RDS34hRockM = 15.f;          // (an outcrop's half width, no plant there)
	const FName RDS34hTag(TEXT("RDSteppes34"));

	float RDS34hSm(float A, float B, float X) { const float T = FMath::Clamp((X - A) / (B - A), 0.f, 1.f); return T * T * (3.f - 2.f * T); }

	/** the water's edge in a pool's own stretched frame, the way (Cx, Sy) (a unit vector there) */
	float RDS34hEdge(const FRDWPool34& P, double Ux, double Uy)
	{
		const float N = FRDWildWorld::Perlin(Ux * 1.6 + (double)(P.Shape % 97u), Uy * 1.6, P.Shape);
		return P.R * (0.72f + 0.45f * FMath::Clamp(0.5f + 0.5f * N, 0.f, 1.f));
	}

	/** (X, Y) from a pool: its distance in the pool's frame and the edge's that way; false past its reach */
	bool RDS34hFrom(const FRDWPool34& P, double X, double Y, float& OutD, float& OutEdge)
	{
		const double Dx = X - P.C.X, Dy = Y - P.C.Y;
		const double U = (Dx * P.Ax + Dy * P.Ay) / P.Sx, V = (-Dx * P.Ay + Dy * P.Ax) / P.Sy;
		const double L = FMath::Sqrt(U * U + V * V);
		OutD = (float)L;
		OutEdge = L > 1e-6 ? RDS34hEdge(P, U / L, V / L) : P.R;
		return true;
	}

	/** the point at F times the edge, Ang in the pool's frame */
	FVector2D RDS34hRim(const FRDWPool34& P, double Ang, double F, double PlusM = 0.0)
	{
		const double Cu = FMath::Cos(Ang), Su = FMath::Sin(Ang);
		const double Rr = RDS34hEdge(P, Cu, Su) * F + PlusM;
		const double U = Cu * Rr * P.Sx, V = Su * Rr * P.Sy;
		return P.C + FVector2D(U * P.Ax - V * P.Ay, U * P.Ay + V * P.Ax);
	}

	bool RDS34hNear(const FRDWPool34& P, double X, double Y, double M)
	{
		const double R = P.Reach + M;
		return FMath::Abs(X - P.C.X) < R && FMath::Abs(Y - P.C.Y) < R;
	}

	/** the ground and water of one pool at a point: its bed inside, its bank eased into the land, a lip over its face all round */
	void RDS34hLayOne(const FRDWPool34& P, double X, double Y, FRDWSample& S)
	{
		if (!RDS34hNear(P, X, Y, 0.0)) return;
		float D, Rr; RDS34hFrom(P, X, Y, D, Rr);
		const float E = D - Rr;
		if (E >= RDS34hBankM) return;
		if (E < 0.f)
		{
			const float T = D / FMath::Max(1.f, Rr);
			S.H = FMath::Min(S.H, P.Level - 0.25f - P.Depth * (1.f - T * T));
		}
		else
		{
			const float Hb = P.Level - 0.25f + E * 0.2f;
			const float Ease = RDS34hSm(4.f, 22.f, E);
			S.H = FMath::Lerp(Hb, S.H, Ease);
			// (the lip: the land between two of the rim's points may lie lower than any of them)
			if (E > 1.5f) S.H = FMath::Max(S.H, FMath::Lerp(P.Level + 0.05f + 0.02f * E, S.H, RDS34hSm(14.f, 22.f, E)));
		}
		if (E < 1.5f && S.H < P.Level)
		{
			S.WaterKind = 4; S.Water = P.Level; S.Canopy = 0.f; S.Field = 0.f; S.FarmKind = 0; S.Snow = 0.f;
		}
		S.Mud = FMath::Max(S.Mud, 0.45f * (1.f - RDS34hSm(0.5f, 5.f, FMath::Abs(E))));
	}

	/** whether the pool can be there: off everything of the world's; the samples of its rim whole steppe, dry and bare */
	bool RDS34hClear(const FRDWildWorld& W, const FRDWPool34& P, int32 Steppe, float Ext)
	{
		// (the rim's own ground: whole steppe, dry, no road, field or terrace)
		for (int32 K = 0; K <= 16; ++K)
		{
			const FVector2D Q = K == 16 ? P.C : RDS34hRim(P, K * UE_DOUBLE_PI / 8.0, 1.12);
			FRDWSample S; W.Sample(Q.X, Q.Y, S, true);
			if (S.Biome != Steppe || S.W1 < 0.8f || S.WaterKind != 0 || S.Road > 0.01f || S.Field > 0.01f || S.Terrace > 0.f || S.Lava > 0.01f || S.Chan > 0.01f) return false;
		}
		// (30 m off every road's bed: the signs, the waystones (12 m off it, their veto asked on the game thread alone) and the travellers' camps)
		if (RDWildPathDist28(W, P.C.X, P.C.Y, Ext + 32.f, false) < Ext + 30.f) return false;
		if (RDWildTrailDist28(W, P.C.X, P.C.Y, Ext + 5.f) < Ext + 4.f) return false;
		double Dt = 0.0; int32 Along = -1;
		if (W.NearestTown(P.C.X, P.C.Y, Dt) >= 0 && Dt < 900.0 + Ext) return false;
		double Dc = 0.0, Al = 0.0; Along = W.NearestChannel(P.C.X, P.C.Y, Dc, Al);
		if (Along >= 0 && Dc < Ext + 20.0) return false;
		if (W.NearWater29(P.C, Ext + 25.0)) return false;
		// (the places: a village's houses reach 80 m, the others' ground 40 and less)
		TArray<FRDWildPlace> Ps;
		const FIntPoint Pc = W.PlaceCellOf(P.C.X, P.C.Y);
		for (int32 I = -1; I <= 1; ++I) for (int32 J = -1; J <= 1; ++J) W.PlacesIn(Pc + FIntPoint(I, J), Ps);
		for (const FRDWildPlace& Q : Ps)
			if (FVector2D::Distance(Q.At, P.C) < Ext + (Q.Kind == TEXT("village") ? 130.0 : 60.0)) return false;
		if (!W.ClearOfPlaces15(P.C, Ext + 45.0, true)) return false;
		{
			TArray<FVector2D> Lm; const double Rl = Ext + 45.0;
			W.LandmarksIn28(FBox2D(P.C - FVector2D(Rl), P.C + FVector2D(Rl)), Lm);
			if (Lm.Num() > 0) return false;
		}
		return true;
	}

	/** a cell's pool (bLake: a lake cell's); R 0: none */
	FRDWPool34 RDS34hMake(const FRDWildWorld& W, FIntPoint Cell, bool bLake, int32 Steppe)
	{
		FRDWPool34 P;
		const double Cs = bLake ? RDS34hLakeCell : RDS34hPoolCell;
		const uint32 Sd = W.Seed + (bLake ? 0x3420u : 0x3410u);
		const FVector2D Lo(Cell.X * Cs, Cell.Y * Cs), Hi = Lo + FVector2D(Cs);
		{
			// (far from any steppe: one question)
			FRDWSample S; W.Sample((Lo.X + Hi.X) * 0.5, (Lo.Y + Hi.Y) * 0.5, S, false);
			if (S.Biome != Steppe && S.Biome2 != Steppe) return P;
		}
		if (FRDWildWorld::Rand01(Cell.X, Cell.Y, Sd) >= (bLake ? 0.75f : 0.72f)) return P;
		// ---- its middle: a point of the cell by its hash, then down the bare land to a hollow
		const double In = bLake ? 0.38 : 0.30, Kp = (bLake ? 0.35 : 0.27) * Cs, StepD = bLake ? 60.0 : 24.0;
		FVector2D C(Lo.X + (In + (1.0 - 2.0 * In) * FRDWildWorld::Rand01(Cell.X, Cell.Y, Sd + 1u)) * Cs, Lo.Y + (In + (1.0 - 2.0 * In) * FRDWildWorld::Rand01(Cell.X, Cell.Y, Sd + 2u)) * Cs);
		float Hc = W.BareHeight(C.X, C.Y);
		for (int32 It = 0; It < 8; ++It)
		{
			FVector2D Best = C; float Hbest = Hc;
			for (int32 K = 0; K < 8; ++K)
			{
				const double A = K * UE_DOUBLE_PI / 4.0;
				const FVector2D Q(FMath::Clamp(C.X + FMath::Cos(A) * StepD, Lo.X + Kp, Hi.X - Kp), FMath::Clamp(C.Y + FMath::Sin(A) * StepD, Lo.Y + Kp, Hi.Y - Kp));
				const float Hq = W.BareHeight(Q.X, Q.Y);
				if (Hq < Hbest) { Hbest = Hq; Best = Q; }
			}
			if (Hbest >= Hc) break;
			C = Best; Hc = Hbest;
		}
		P.C = C; P.bLake = bLake;
		P.Shape = FRDWildWorld::Hash(Cell.X, Cell.Y, Sd + 5u);
		const double Way = FRDWildWorld::Rand01(Cell.X, Cell.Y, Sd + 3u) * UE_DOUBLE_PI;
		P.Ax = (float)FMath::Cos(Way); P.Ay = (float)FMath::Sin(Way);
		P.Sx = 1.f + 0.35f * FRDWildWorld::Rand01(Cell.X, Cell.Y, Sd + 4u); P.Sy = 1.f / P.Sx;
		P.OpenAng = FRDWildWorld::Rand01(Cell.X, Cell.Y, Sd + 6u) * UE_TWO_PI;
		// (as large as fits, from a size its hash picks: not every hollow is filled to its cell's edge)
		static const float LakeR[4] = { 190.f, 150.f, 115.f, 90.f }, PoolR[6] = { 80.f, 64.f, 50.f, 38.f, 28.f, 20.f };
		const int32 Num = bLake ? 4 : 6;
		const double Side = FMath::Min(FMath::Min(C.X - Lo.X, Hi.X - C.X), FMath::Min(C.Y - Lo.Y, Hi.Y - C.Y));
		for (int32 Ir = FMath::Min(Num - 1, (int32)(FRDWildWorld::Rand01(Cell.X, Cell.Y, Sd + 7u) * (bLake ? 2.f : 4.f))); Ir < Num; ++Ir)
		{
			P.R = bLake ? LakeR[Ir] : PoolR[Ir];
			float Ext = 0.f;
			for (int32 K = 0; K < 32; ++K) Ext = FMath::Max(Ext, (float)FVector2D::Distance(RDS34hRim(P, K * UE_DOUBLE_PI / 16.0, 1.0), P.C));
			P.Reach = Ext * 1.03f + RDS34hBankM * P.Sx + 1.f;
			if (P.Reach > Side) continue;
			// (its face 30 cm under the lowest ground round it: it never runs over)
			float Low = 1e9f, High = -1e9f, HighAt = -1e9f; double AngHigh = 0.0;
			for (int32 K = 0; K < 24; ++K)
				for (const double F : { 1.0, 1.12, 1.25 })
				{
					const FVector2D Q = RDS34hRim(P, K * UE_DOUBLE_PI / 12.0, F);
					FRDWSample S; W.Sample(Q.X, Q.Y, S, true);
					Low = FMath::Min(Low, S.H); High = FMath::Max(High, S.H);
					if (F > 1.05 && F < 1.2 && S.H > HighAt) { HighAt = S.H; AngHigh = K * UE_DOUBLE_PI / 12.0; }
				}
			P.Level = Low - 0.3f;
			if (High - Low > (bLake ? 7.f : 3.5f)) continue;
			float Top = W.BareHeight(C.X, C.Y);
			for (int32 K = 0; K < 12; ++K) { const FVector2D Q = RDS34hRim(P, K * UE_DOUBLE_PI / 6.0, 0.5); Top = FMath::Max(Top, W.BareHeight(Q.X, Q.Y)); }
			if (Top - P.Level > 4.f) continue;          // (a mound in the middle: no hollow)
			if (!RDS34hClear(W, P, Steppe, Ext)) continue;
			P.Depth = bLake ? 3.6f : FMath::Clamp(P.R * 0.04f, 1.f, 2.4f);
			if (bLake)
			{
				// (the fall on its highest bank, its foot at the water's edge; the open side looks across at it)
				P.bFall = true;
				P.FallAt = RDS34hRim(P, AngHigh, 1.0, 1.0);
				const FVector2D To = (P.C - P.FallAt).GetSafeNormal();
				P.FallYaw = (float)FMath::RadiansToDegrees(FMath::Atan2(To.Y, To.X));
				P.OpenAng = (float)(FMath::Atan2(FMath::Sin(AngHigh) * P.Sy, FMath::Cos(AngHigh) * P.Sx) + UE_DOUBLE_PI);
			}
			return P;
		}
		P.R = 0.f;
		return P;
	}

	/** an outcrop's ground: whether a point is on it (its rock 30 m wide and 20 deep, its face on the water) */
	bool RDS34hOnRock(const FRDWPool34& P, double X, double Y, float Pad)
	{
		if (!P.bFall) return false;
		const double A = FMath::DegreesToRadians((double)P.FallYaw), Dx = X - P.FallAt.X, Dy = Y - P.FallAt.Y;
		const double Fwd = Dx * FMath::Cos(A) + Dy * FMath::Sin(A), Side = -Dx * FMath::Sin(A) + Dy * FMath::Cos(A);
		return Fwd > -19.0 - Pad && Fwd < 6.0 + Pad && FMath::Abs(Side) < RDS34hRockM + Pad;
	}

	struct FRDS34hSpot { uint64 Key = 0; FVector P = FVector::ZeroVector; double D2 = 0.0; };
	uint64 RDS34hKey(int32 Kind, int32 I, int32 J) { return (uint64(Kind + 1) << 60) ^ (uint64(uint32(I)) << 30) ^ uint64(uint32(J) & 0x3FFFFFFFu); }
}

/** the cells' pools, worked out once each (behind a lock: the chunks' workers ask them) */
struct FRDWPools34Cache
{
	FCriticalSection Lock;
	TMap<FIntPoint, FRDWPool34> Pool, Lake;
	double Ms = 0.0; int32 Made = 0;
};
TSharedPtr<FRDWPools34Cache> FRDWildWorld::NewPools34Cache() { return MakeShared<FRDWPools34Cache>(); }

namespace
{
	FRDWPool34 RDS34hCell(const FRDWildWorld& W, FIntPoint Cell, bool bLake, int32 Steppe)
	{
		FRDWPools34Cache& Ca = *W.Pools34Cache;
		{ FScopeLock Lk(&Ca.Lock); if (const FRDWPool34* F = (bLake ? Ca.Lake : Ca.Pool).Find(Cell)) return *F; }
		// (made outside the lock: two workers may make the same one, alike)
		const double T0 = FPlatformTime::Seconds();
		const FRDWPool34 P = RDS34hMake(W, Cell, bLake, Steppe);
		FScopeLock Lk(&Ca.Lock);
		Ca.Ms += (FPlatformTime::Seconds() - T0) * 1000.0; ++Ca.Made;
		return (bLake ? Ca.Lake : Ca.Pool).Add(Cell, P);
	}

	int32 RDS34hSteppe(const FRDWildWorld& W)
	{
		const int32* B = W.BiomeIndex.Find(TEXT("dinosaur steppes"));
		return B && W.bReady && W.Pools34Cache.IsValid() ? *B : -1;
	}
}

int32 RDSteppes34Switch() { return CVarRDSteppes34.GetValueOnAnyThread() != 0 ? 1 : 0; }
float RDSteppes34Density() { return FMath::Clamp(CVarRDSteppes34Density.GetValueOnAnyThread(), 0.05f, 1.f); }

void RDPools34In(const FRDWildWorld& W, const FBox2D& B, TArray<FRDWPool34>& Out)
{
	const int32 Steppe = RDS34hSteppe(W);
	if (Steppe < 0) return;
	TArray<FRDWPool34, TInlineAllocator<4>> Lakes;
	auto Over = [&B](const FRDWPool34& P) { return P.R > 0.f && P.C.X + P.Reach > B.Min.X && P.C.X - P.Reach < B.Max.X && P.C.Y + P.Reach > B.Min.Y && P.C.Y - P.Reach < B.Max.Y; };
	for (int32 I = FMath::FloorToInt(B.Min.X / RDS34hLakeCell); I <= FMath::FloorToInt(B.Max.X / RDS34hLakeCell); ++I)
		for (int32 J = FMath::FloorToInt(B.Min.Y / RDS34hLakeCell); J <= FMath::FloorToInt(B.Max.Y / RDS34hLakeCell); ++J)
		{
			const FRDWPool34 L = RDS34hCell(W, FIntPoint(I, J), true, Steppe);
			if (L.R <= 0.f) continue;
			Lakes.Add(L);
			if (Over(L)) Out.Add(L);
		}
	for (int32 I = FMath::FloorToInt(B.Min.X / RDS34hPoolCell); I <= FMath::FloorToInt(B.Max.X / RDS34hPoolCell); ++I)
		for (int32 J = FMath::FloorToInt(B.Min.Y / RDS34hPoolCell); J <= FMath::FloorToInt(B.Max.Y / RDS34hPoolCell); ++J)
		{
			const FRDWPool34 P = RDS34hCell(W, FIntPoint(I, J), false, Steppe);
			if (!Over(P)) continue;
			// (a pool's cell lies whole in one lake's cell: that lake comes first)
			if (Lakes.ContainsByPredicate([&P](const FRDWPool34& L) { return FVector2D::Distance(L.C, P.C) < L.Reach + P.Reach + 12.0; })) continue;
			Out.Add(P);
		}
}

TSharedPtr<const FRDWPoolsNear34, ESPMode::ThreadSafe> RDPools34ForJob(const FRDWildWorld& W, const FRDWChunkData& D)
{
	if (D.Pools34 == 0) return nullptr;
	// (the scatter decides candidates up to 80 m out of its chunk, each asking for a shore RDS34hShoreM off)
	const double M = 90.0 + RDS34hShoreM, X0 = D.Coord.X * D.ChunkM, Y0 = D.Coord.Y * D.ChunkM;
	TSharedPtr<FRDWPoolsNear34, ESPMode::ThreadSafe> N = MakeShared<FRDWPoolsNear34, ESPMode::ThreadSafe>();
	RDPools34In(W, FBox2D(FVector2D(X0 - M, Y0 - M), FVector2D(X0 + D.ChunkM + M, Y0 + D.ChunkM + M)), N->P);
	if (N->P.Num() == 0) return nullptr;
	return N;
}

void RDPool34Lay(const FRDWPoolsNear34* Near, double X, double Y, FRDWSample& S)
{
	if (Near) for (const FRDWPool34& P : Near->P) RDS34hLayOne(P, X, Y, S);
}

void RDPool34Apply(const FRDWildWorld& W, double X, double Y, FRDWSample& S)
{
	if (GRDS34hShown.load(std::memory_order_relaxed) == 0) return;
	const int32 Steppe = RDS34hSteppe(W);
	if (Steppe < 0 || (S.Biome != Steppe && S.Biome2 != Steppe)) return;
	TArray<FRDWPool34> Ps; RDPools34In(W, FBox2D(FVector2D(X, Y), FVector2D(X, Y)), Ps);
	for (const FRDWPool34& P : Ps) RDS34hLayOne(P, X, Y, S);
}

int32 RDPools34Shown() { return GRDS34hShown.load(std::memory_order_relaxed); }

bool RDPool34Wet(const FRDWildWorld& W, double X, double Y)
{
	if (RDPools34Shown() == 0 || RDS34hSteppe(W) < 0) return false;
	TArray<FRDWPool34> Ps; RDPools34In(W, FBox2D(FVector2D(X, Y), FVector2D(X, Y)), Ps);
	for (const FRDWPool34& P : Ps)
	{
		if (!RDS34hNear(P, X, Y, 0.0)) continue;
		float D, Rr; RDS34hFrom(P, X, Y, D, Rr);
		if (D < Rr + 1.5f) return true;
	}
	return false;
}

float RDPool34Height(const FRDWildWorld& W, double X, double Y)
{
	const float H = W.Height(X, Y);
	if (GRDS34hShown.load(std::memory_order_relaxed) == 0) return H;
	TArray<FRDWPool34> Ps; RDPools34In(W, FBox2D(FVector2D(X, Y), FVector2D(X, Y)), Ps);
	if (Ps.Num() == 0) return H;
	FRDWSample S; S.H = H;
	for (const FRDWPool34& P : Ps) RDS34hLayOne(P, X, Y, S);
	return S.H;
}

bool RDPool34At(const ARDDungeonGenerator* G, FVector2D M, float& OutSurfaceCm)
{
	if (!G || GRDS34hShown.load(std::memory_order_relaxed) == 0 || !G->Wild.IsValid() || !G->Wild->bReady) return false;
	const FRDWildWorld& W = *G->Wild;
	TArray<FRDWPool34> Ps; RDPools34In(W, FBox2D(M, M), Ps);
	if (Ps.Num() == 0) return false;
	FRDWSample S; W.Sample(M.X, M.Y, S, true);
	S.WaterKind = 0; S.Water = -1e9f;
	for (const FRDWPool34& P : Ps) RDS34hLayOne(P, M.X, M.Y, S);
	if (S.WaterKind != 4) return false;
	OutSurfaceCm = W.ToZ(S.Water);
	return true;
}

bool RDPool34Near(const ARDDungeonGenerator* G, FVector2D M, float MaxM, FVector2D& OutMiddle, FVector2D& OutShore, float& OutSurfaceCm)
{
	if (!G || GRDS34hShown.load(std::memory_order_relaxed) == 0 || !G->Wild.IsValid() || !G->Wild->bReady) return false;
	const FRDWildWorld& W = *G->Wild;
	TArray<FRDWPool34> Ps; RDPools34In(W, FBox2D(M - FVector2D(MaxM), M + FVector2D(MaxM)), Ps);
	double Best = MaxM; bool bAny = false;
	for (const FRDWPool34& P : Ps)
	{
		// (the shore's nearest point: along the line to its middle, near enough for a round outline)
		const double Dx = M.X - P.C.X, Dy = M.Y - P.C.Y;
		const double Ang = FMath::Atan2((-Dx * P.Ay + Dy * P.Ax) / P.Sy, (Dx * P.Ax + Dy * P.Ay) / P.Sx);
		const FVector2D Sh = RDS34hRim(P, Ang, 1.0);
		float D, E; RDS34hFrom(P, M.X, M.Y, D, E);
		const double Away = D <= E ? 0.0 : FVector2D::Distance(Sh, M);
		if (Away < Best || (!bAny && Away <= Best)) { Best = Away; bAny = true; OutMiddle = P.C; OutShore = Sh; OutSurfaceCm = W.ToZ(P.Level); }
	}
	return bAny;
}

float RDSteppes34Wood(const FRDWildWorld& W, double X, double Y, const FRDWPoolsNear34* Near)
{
	float Wd = RDS34hSm(0.03f, 0.24f, FRDWildWorld::Fbm(X, Y, 1.0 / 190.0, 3, W.Seed + 0x3431u));
	if (Near)
		for (const FRDWPool34& P : Near->P)
		{
			if (!RDS34hNear(P, X, Y, RDS34hShoreM)) continue;
			float D, Rr; RDS34hFrom(P, X, Y, D, Rr);
			const float E = D - Rr;
			if (E < 0.f || E > RDS34hShoreM) continue;
			// (the gallery along its shore; its open side bare for the view, whatever the noise says, to 45 m off)
			const double Dx = X - P.C.X, Dy = Y - P.C.Y;
			const float Ang = (float)FMath::Atan2(-Dx * P.Ay + Dy * P.Ax, Dx * P.Ax + Dy * P.Ay);
			const float Off = FMath::Abs(FMath::FindDeltaAngleRadians(Ang, P.OpenAng));
			const float Shut = RDS34hSm(0.55f, 0.95f, Off);
			const float Band = RDS34hSm(1.f, 5.f, E) * (1.f - RDS34hSm(26.f, RDS34hShoreM, E));
			Wd = FMath::Max(Wd, Band * 0.95f) * FMath::Lerp(1.f, Shut, 1.f - RDS34hSm(35.f, 70.f, E));
		}
	return FMath::Clamp(Wd, 0.f, 1.f);
}

float RDSteppes34Share(const FRDWildFoliage& F, const FRDWildWorld& W, double X, double Y, const FRDWPoolsNear34* Near)
{
	if (Near) for (const FRDWPool34& P : Near->P) if (P.bFall && F.Kind != TEXT("grass") && RDS34hOnRock(P, X, Y, F.Kind == TEXT("tree") ? 3.f : 0.5f)) return 0.f;
	if (F.Steppes34 == 0) return 1.f;
	float K = 1.f;
	if (F.Shore34.Y > F.Shore34.X)
	{
		// (its distance from a pool's edge, negative over the water: whole in the range, gone 3 m past it)
		float Best = 0.f;
		if (Near)
			for (const FRDWPool34& P : Near->P)
			{
				if (!RDS34hNear(P, X, Y, F.Shore34.Y + 3.0)) continue;
				float D, Rr; RDS34hFrom(P, X, Y, D, Rr);
				const float E = D - Rr;
				Best = FMath::Max(Best, FMath::Min(RDS34hSm((float)F.Shore34.X - 3.f, (float)F.Shore34.X, E), 1.f - RDS34hSm((float)F.Shore34.Y, (float)F.Shore34.Y + 3.f, E)));
			}
		if (Best <= 0.f) return 0.f;
		K *= Best;
	}
	if (F.Wood34 != 0.f)
	{
		const float Wd = RDSteppes34Wood(W, X, Y, Near);
		K *= F.Wood34 > 0.f ? FMath::Lerp(1.f, Wd, FMath::Min(1.f, F.Wood34)) : FMath::Lerp(1.f, 1.f - Wd, FMath::Min(1.f, -F.Wood34));
	}
	return K;
}

// ================================================================================================ in play
struct FRDSteppesRt34
{
	int32 State = -1, Flips = 0;
	double Next = 0.0; FVector2D Last = FVector2D(1e12, 1e12);
	TMap<FString, float> Num; uint32 NumOf = 0;
	TArray<uint64> MistKey, ShaftKey, FallKey;
	float Wood = 0.f; int32 Lakes = 0;
	bool bWarmed = false;
};

namespace
{
	/** the generator's state, made when first asked: what is shown is the switch as it reads then */
	FRDSteppesRt34& RDS34hState(TSharedPtr<FRDSteppesRt34, ESPMode::ThreadSafe>& Rt)
	{
		if (!Rt.IsValid()) Rt = MakeShared<FRDSteppesRt34, ESPMode::ThreadSafe>();
		if (Rt->State < 0) { Rt->State = RDSteppes34Switch(); GRDS34hShown = Rt->State; }
		return *Rt;
	}
}

bool ARDDungeonGenerator::TryFlipSteppes34()
{
	if (!Wild.IsValid() || !Wild->bReady) return true;
	FRDSteppesRt34& R = RDS34hState(SteppesRt34);
	const int32 On = RDSteppes34Switch();
	bSteppesFlipWaits34 = R.State != On;
	if (R.State == On) return true;
	// (as the lava's look: the chunks asked before the change would be half one way: none asked until the last job in flight is back)
	for (const FIntPoint& Ck : WildInFlight) WildStale.Add(Ck);
	if (WildInFlight.Num() > 0 || WildRegridInFlight16 > 0) return false;
	R.State = On; GRDS34hShown = On; ++R.Flips; bSteppesFlipWaits34 = false;
	const int32 Dropped = WildChunks.Num();
	ReleaseSteppes34();
	WildDropAll();
	if (APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0); Her && !IsInTownWalls(Her->GetActorLocation()))
		WildPutHer(Her->GetActorLocation().X / 100.0, Her->GetActorLocation().Y / 100.0);
	UE_LOG(LogRDList34h, Log, TEXT("RDSTEPPES34 %s: %d chunks dropped and those round her made again"), On ? TEXT("lush") : TEXT("as before"), Dropped);
	return true;
}

void ARDDungeonGenerator::StampSteppes34(FRDWChunkData& D)
{
	// (what the chunks are made with is what is shown: the flip's state, not the switch as it reads this moment)
	const int32 On = RDS34hState(SteppesRt34).State;
	D.Pools34 = On; D.Steppes34 = On; D.Steppes34Density = RDSteppes34Density();
}

void ARDDungeonGenerator::ReleaseSteppes34()
{
	if (!SteppesRt34.IsValid()) return;
	FRDSteppesRt34& R = *SteppesRt34;
	for (UNiagaraComponent* Nc : SteppesMistPool34) if (Nc) { Nc->Deactivate(); Nc->SetVisibility(false); }
	for (UStaticMeshComponent* Mc : SteppesShaftPool34) if (Mc) Mc->SetVisibility(false);
	for (UStaticMeshComponent* Mc : SteppesRocks34) if (Mc) { Mc->SetVisibility(false); Mc->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
	for (UNiagaraComponent* Nc : SteppesFalls34) if (Nc) { Nc->Deactivate(); Nc->SetVisibility(false); }
	for (uint64& K : R.MistKey) K = 0;
	for (uint64& K : R.ShaftKey) K = 0;
	for (uint64& K : R.FallKey) K = 0;
}

void ARDDungeonGenerator::TickSteppes34(float Dt, const FVector2D& Her)
{
	UWorld* World = GetWorld();
	if (!World || !Wild.IsValid() || !Wild->bReady || !SteppesRt34.IsValid()) return;
	FRDSteppesRt34& R = *SteppesRt34;
	auto AnyLaid = [&R]()
	{
		auto Of = [](const TArray<uint64>& A) { return A.ContainsByPredicate([](uint64 K) { return K != 0; }); };
		return Of(R.MistKey) || Of(R.ShaftKey) || Of(R.FallKey);
	};
	const FRDWildWorld& W = *Wild;
	const int32 Steppe = RDS34hSteppe(W);
	if (R.State != 1 || Steppe < 0 || bInTownWalls) { if (AnyLaid()) ReleaseSteppes34(); return; }
	const double Now = World->GetRealTimeSeconds();
	if (Now < R.Next && FVector2D::DistSquared(Her, R.Last) < 64.0) return;
	R.Next = Now + 0.7; R.Last = Her;
	{
		FRDWSample Here; W.Sample(Her.X, Her.Y, Here, false);
		// (out of the steppes and 400 m past them nothing is asked)
		bool bNearS = Here.Biome == Steppe || Here.Biome2 == Steppe;
		for (int32 K = 0; K < 4 && !bNearS; ++K)
		{
			FRDWSample Sq; W.Sample(Her.X + (K == 0 ? 400.0 : K == 1 ? -400.0 : 0.0), Her.Y + (K == 2 ? 400.0 : K == 3 ? -400.0 : 0.0), Sq, false);
			bNearS = Sq.Biome == Steppe;
		}
		if (!bNearS) { if (AnyLaid()) ReleaseSteppes34(); return; }
	}
	{
		uint32 Hn = 1;
		for (const FString& L : SteppesFx34) Hn = HashCombineFast(Hn, GetTypeHash(L));
		if (Hn != R.NumOf)
		{
			R.NumOf = Hn; R.Num.Reset();
			for (const FString& L : SteppesFx34) { FString K, V; if (L.Split(TEXT("="), &K, &V)) R.Num.Add(K.TrimStartAndEnd(), FCString::Atof(*V.TrimStartAndEnd())); }
		}
	}
	auto NumOf = [&R](const TCHAR* K, float Def) { const float* F = R.Num.Find(K); return F ? *F : Def; };
	UNiagaraSystem* Mist = SteppesMist34 ? SteppesMist34.Get() : JungleMist28.Get();
#if WITH_EDITORONLY_DATA
	// (in the editor a pack's effect shows nothing while it compiles)
	if (!R.bWarmed) { R.bWarmed = true; if (Mist) Mist->RequestCompile(false); if (SteppesFall34) SteppesFall34->RequestCompile(false); if (SteppesFoam34) SteppesFoam34->RequestCompile(false); }
#endif
	const float Night = 1.f - FMath::Clamp(DayLight, 0.f, 1.f);
	USceneComponent* Root = GetRootComponent();
	const uint32 Sd = W.Seed;
	const double MistReach = FMath::Clamp(NumOf(TEXT("mist_reach_m"), 90.f), 10.f, 200.f), ShaftReach = FMath::Clamp(NumOf(TEXT("shaft_reach_m"), 55.f), 10.f, 150.f);
	const double FallReach = FMath::Clamp(NumOf(TEXT("fall_reach_m"), 700.f), 100.f, 1500.f);
	FRDWPoolsNear34 Near;
	{ const double Rn = FMath::Max(MistReach, ShaftReach) + RDS34hShoreM; RDPools34In(W, FBox2D(Her - FVector2D(Rn), Her + FVector2D(Rn)), Near.P); }
	R.Wood = RDSteppes34Wood(W, Her.X, Her.Y, &Near);

	// ---- the spots a pool of components should stand at: those kept stay, the rest are let go and laid at the new ones
	auto Trim = [](TArray<FRDS34hSpot>& A, int32 Max)
	{
		A.Sort([](const FRDS34hSpot& P, const FRDS34hSpot& Q) { return P.D2 < Q.D2; });
		if (A.Num() > Max) A.SetNum(Max);
	};

	// ---- the mist: over the pools' water and shores, and in the woods; thicker at night and in the early light
	{
		TArray<FRDS34hSpot> Want;
		if (Mist && CVarRDSteppes34Mist.GetValueOnGameThread() != 0)
		{
			const double Cell = FMath::Max(8.f, NumOf(TEXT("mist_cell_m"), 30.f));
			const float Day = NumOf(TEXT("mist_chance_day"), 0.22f), Dark = NumOf(TEXT("mist_chance_night"), 0.7f), Zm = NumOf(TEXT("mist_z_m"), 0.3f);
			for (int32 I = FMath::FloorToInt((Her.X - MistReach) / Cell); I <= FMath::FloorToInt((Her.X + MistReach) / Cell); ++I)
				for (int32 J = FMath::FloorToInt((Her.Y - MistReach) / Cell); J <= FMath::FloorToInt((Her.Y + MistReach) / Cell); ++J)
				{
					const double X = (I + 0.15 + 0.7 * FRDWildWorld::Rand01(I, J, Sd + 0x34A1u)) * Cell, Y = (J + 0.15 + 0.7 * FRDWildWorld::Rand01(I, J, Sd + 0x34A2u)) * Cell;
					const double D2 = FMath::Square(X - Her.X) + FMath::Square(Y - Her.Y);
					if (D2 > MistReach * MistReach) continue;
					FRDWSample S; W.Sample(X, Y, S, false);
					if (S.Biome != Steppe || S.Road > 0.3f || S.Terrace > 0.f || S.Field > 0.3f) continue;
					RDPool34Lay(&Near, X, Y, S);
					const float Share = S.WaterKind != 0 && S.WaterKind != 1 ? 1.5f : RDSteppes34Wood(W, X, Y, &Near);
					if (FRDWildWorld::Rand01(I, J, Sd + 0x34A3u) >= FMath::Lerp(Day, Dark, Night) * Share) continue;
					FRDS34hSpot Sp; Sp.Key = RDS34hKey(0, I, J); Sp.D2 = D2;
					Sp.P = FVector(X * 100.0, Y * 100.0, W.ToZ(S.WaterKind != 0 ? FMath::Max(S.H, S.Water) : S.H) + Zm * 100.f);
					Want.Add(Sp);
				}
			Trim(Want, FMath::Clamp(FMath::RoundToInt(NumOf(TEXT("mist_max"), 12.f)), 0, 64));
		}
		for (int32 I = 0; I < R.MistKey.Num(); ++I)
			if (R.MistKey[I] != 0 && !Want.ContainsByPredicate([&](const FRDS34hSpot& Q) { return Q.Key == R.MistKey[I]; }))
			{
				R.MistKey[I] = 0;
				if (UNiagaraComponent* Nc = SteppesMistPool34.IsValidIndex(I) ? SteppesMistPool34[I].Get() : nullptr) { Nc->Deactivate(); Nc->SetVisibility(false); }
			}
		for (const FRDS34hSpot& Q : Want)
		{
			if (R.MistKey.Contains(Q.Key)) continue;
			int32 Free = R.MistKey.IndexOfByKey(0);
			if (Free == INDEX_NONE)
			{
				UNiagaraComponent* Nn = NewObject<UNiagaraComponent>(this, NAME_None, RF_Transient);
				if (Root) Nn->SetupAttachment(Root);
				Nn->SetUsingAbsoluteLocation(true); Nn->SetUsingAbsoluteRotation(true); Nn->SetUsingAbsoluteScale(true);
				Nn->SetAutoActivate(false); Nn->SetAsset(Mist); Nn->ComponentTags.Add(RDS34hTag); Nn->RegisterComponent();
				SteppesMistPool34.Add(Nn); Free = R.MistKey.Add(0);
			}
			UNiagaraComponent* Nc = SteppesMistPool34[Free];
			if (!Nc) continue;
			Nc->SetWorldLocationAndRotation(Q.P, FRotator(0.f, FRDWildWorld::Rand01((int32)(Q.Key & 0xFFFF), (int32)(Q.Key >> 30 & 0xFFFF), Sd + 0x34A4u) * 360.f, 0.f));
			Nc->SetWorldScale3D(FVector(NumOf(TEXT("mist_scale"), 2.5f)));
			Nc->SetVisibility(true); Nc->Activate(true);
			R.MistKey[Free] = Q.Key;
		}
	}

	// ---- the shafts: deep in the woods, by day, dry, each leaning to the sun (the jungle's mesh and material)
	{
		TArray<FRDS34hSpot> Want;
		const FVector Up = DaySun ? -DaySun->GetForwardVector() : FVector::UpVector;
		if (JungleShaftMesh28 && CVarRDSteppes34Mist.GetValueOnGameThread() != 0 && DayLight >= NumOf(TEXT("shaft_min_day"), 0.45f) && SkyRain < 0.3f && Up.Z >= NumOf(TEXT("shaft_min_sun_z"), 0.25f))
		{
			const double Cell = FMath::Max(6.f, NumOf(TEXT("shaft_cell_m"), 22.f));
			for (int32 I = FMath::FloorToInt((Her.X - ShaftReach) / Cell); I <= FMath::FloorToInt((Her.X + ShaftReach) / Cell); ++I)
				for (int32 J = FMath::FloorToInt((Her.Y - ShaftReach) / Cell); J <= FMath::FloorToInt((Her.Y + ShaftReach) / Cell); ++J)
				{
					if (FRDWildWorld::Rand01(I, J, Sd + 0x34B3u) >= NumOf(TEXT("shaft_chance"), 0.3f)) continue;
					const double X = (I + 0.2 + 0.6 * FRDWildWorld::Rand01(I, J, Sd + 0x34B1u)) * Cell, Y = (J + 0.2 + 0.6 * FRDWildWorld::Rand01(I, J, Sd + 0x34B2u)) * Cell;
					const double D2 = FMath::Square(X - Her.X) + FMath::Square(Y - Her.Y);
					if (D2 > ShaftReach * ShaftReach || RDSteppes34Wood(W, X, Y, &Near) < 0.7f) continue;
					FRDWSample S; W.Sample(X, Y, S, false);
					if (S.Biome != Steppe || S.Road > 0.1f || S.Terrace > 0.f) continue;
					RDPool34Lay(&Near, X, Y, S);
					if (S.WaterKind != 0) continue;
					FRDS34hSpot Sp; Sp.Key = RDS34hKey(1, I, J); Sp.D2 = D2; Sp.P = FVector(X * 100.0, Y * 100.0, W.ToZ(S.H));
					Want.Add(Sp);
				}
			Trim(Want, FMath::Clamp(FMath::RoundToInt(NumOf(TEXT("shaft_max"), 8.f)), 0, 64));
		}
		for (int32 I = 0; I < R.ShaftKey.Num(); ++I)
			if (R.ShaftKey[I] != 0 && !Want.ContainsByPredicate([&](const FRDS34hSpot& Q) { return Q.Key == R.ShaftKey[I]; }))
			{
				R.ShaftKey[I] = 0;
				if (UStaticMeshComponent* Mc = SteppesShaftPool34.IsValidIndex(I) ? SteppesShaftPool34[I].Get() : nullptr) Mc->SetVisibility(false);
			}
		if (Want.Num() > 0)
		{
			const FBox Bb = JungleShaftMesh28->GetBoundingBox();
			const float Sc = NumOf(TEXT("shaft_height_m"), 20.f) * 100.f / FMath::Max(1.f, (float)(Bb.Max.Z - Bb.Min.Z));
			const FQuat Q0 = FRotationMatrix::MakeFromZ(Up.GetSafeNormal()).ToQuat();
			for (const FRDS34hSpot& Q : Want)
			{
				int32 Slot = R.ShaftKey.IndexOfByKey(Q.Key);
				if (Slot == INDEX_NONE) Slot = R.ShaftKey.IndexOfByKey(0);
				if (Slot == INDEX_NONE)
				{
					UStaticMeshComponent* Mn = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient);
					if (Root) Mn->SetupAttachment(Root);
					Mn->SetUsingAbsoluteLocation(true); Mn->SetUsingAbsoluteRotation(true); Mn->SetUsingAbsoluteScale(true);
					Mn->SetCollisionEnabled(ECollisionEnabled::NoCollision); Mn->SetCastShadow(false); Mn->bReceivesDecals = false;
					Mn->ComponentTags.Add(RDS34hTag); Mn->SetStaticMesh(JungleShaftMesh28);
					if (JungleShaftMaterial28) for (int32 Im = 0; Im < Mn->GetNumMaterials(); ++Im) Mn->SetMaterial(Im, JungleShaftMaterial28);
					Mn->RegisterComponent();
					SteppesShaftPool34.Add(Mn); Slot = R.ShaftKey.Add(0);
				}
				UStaticMeshComponent* Mc = SteppesShaftPool34[Slot];
				if (!Mc) continue;
				Mc->SetWorldLocationAndRotation(Q.P - Q0.RotateVector(FVector(0.0, 0.0, Bb.Min.Z * Sc)), Q0);
				Mc->SetWorldScale3D(FVector(Sc)); Mc->SetVisibility(true);
				R.ShaftKey[Slot] = Q.Key;
			}
		}
	}

	// ---- the falls: each lake near her its outcrop (the rock's front is +X, its foot at z 0) and the water from its notch
	{
		TArray<FRDS34hSpot> Want; TArray<FRDWPool34> Lk;
		if (SteppesRock34 && CVarRDSteppes34Falls.GetValueOnGameThread() != 0)
		{
			TArray<FRDWPool34> All; RDPools34In(W, FBox2D(Her - FVector2D(FallReach), Her + FVector2D(FallReach)), All);
			for (const FRDWPool34& P : All)
			{
				if (!P.bFall || IsInLoadedTown(FVector(P.FallAt.X * 100.0, P.FallAt.Y * 100.0, 0.0))) continue;
				const double D2 = FVector2D::DistSquared(P.FallAt, Her);
				if (D2 > FallReach * FallReach) continue;
				FRDS34hSpot Sp; Sp.Key = RDS34hKey(2, FMath::FloorToInt(P.C.X / RDS34hLakeCell), FMath::FloorToInt(P.C.Y / RDS34hLakeCell)); Sp.D2 = D2;
				Sp.P = FVector(P.FallAt.X * 100.0, P.FallAt.Y * 100.0, W.ToZ(P.Level)); Want.Add(Sp); Lk.Add(P);
			}
		}
		R.Lakes = Want.Num();
		for (int32 I = 0; I < R.FallKey.Num(); ++I)
			if (R.FallKey[I] != 0 && !Want.ContainsByPredicate([&](const FRDS34hSpot& Q) { return Q.Key == R.FallKey[I]; }))
			{
				R.FallKey[I] = 0;
				if (SteppesRocks34.IsValidIndex(I) && SteppesRocks34[I]) { SteppesRocks34[I]->SetVisibility(false); SteppesRocks34[I]->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
				for (int32 K = 0; K < 2; ++K) if (SteppesFalls34.IsValidIndex(I * 2 + K) && SteppesFalls34[I * 2 + K]) { SteppesFalls34[I * 2 + K]->Deactivate(); SteppesFalls34[I * 2 + K]->SetVisibility(false); }
			}
		for (int32 Q = 0; Q < Want.Num(); ++Q)
		{
			if (R.FallKey.Contains(Want[Q].Key)) continue;
			int32 Slot = R.FallKey.IndexOfByKey(0);
			if (Slot == INDEX_NONE)
			{
				UStaticMeshComponent* Mn = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient);
				if (Root) Mn->SetupAttachment(Root);
				Mn->SetUsingAbsoluteLocation(true); Mn->SetUsingAbsoluteRotation(true); Mn->SetUsingAbsoluteScale(true);
				Mn->SetStaticMesh(SteppesRock34); Mn->SetCollisionProfileName(TEXT("BlockAll")); Mn->SetCanEverAffectNavigation(false);
				Mn->ComponentTags.Add(RDS34hTag); Mn->RegisterComponent();
				SteppesRocks34.Add(Mn); Slot = R.FallKey.Add(0);
				for (int32 K = 0; K < 2; ++K)
				{
					UNiagaraSystem* Sy = K == 0 ? SteppesFall34.Get() : SteppesFoam34.Get();
					UNiagaraComponent* Nn = nullptr;
					if (Sy)
					{
						Nn = NewObject<UNiagaraComponent>(this, NAME_None, RF_Transient);
						if (Root) Nn->SetupAttachment(Root);
						Nn->SetUsingAbsoluteLocation(true); Nn->SetUsingAbsoluteRotation(true); Nn->SetUsingAbsoluteScale(true);
						Nn->SetAutoActivate(false); Nn->SetAsset(Sy); Nn->ComponentTags.Add(RDS34hTag); Nn->RegisterComponent();
					}
					SteppesFalls34.Add(Nn);
				}
			}
			const FRDWPool34& P = Lk[Q];
			const FRotator Rt(0.f, P.FallYaw, 0.f);
			const FQuat Qt = Rt.Quaternion();
			if (UStaticMeshComponent* Mc = SteppesRocks34[Slot])
			{
				Mc->SetWorldLocationAndRotation(Want[Q].P, Rt); Mc->SetVisibility(true); Mc->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			}
			// (the fall hangs from the rock's lip (SteppesLip34, cm in its frame) or stands at its foot, as the system is made: fall_from_top; the foam
			// where it meets the water)
			if (UNiagaraComponent* Nc = SteppesFalls34[Slot * 2])
			{
				const FVector At = NumOf(TEXT("fall_from_top"), 0.f) > 0.5f ? SteppesLip34 : FVector(SteppesLip34.X, SteppesLip34.Y, 3.0);
				Nc->SetWorldLocationAndRotation(Want[Q].P + Qt.RotateVector(At), Rt + FRotator(0.f, NumOf(TEXT("fall_yaw"), 0.f), 0.f));
				Nc->SetWorldScale3D(FVector(NumOf(TEXT("fall_scale"), 1.f))); Nc->SetVisibility(true); Nc->Activate(true);
			}
			if (UNiagaraComponent* Nc = SteppesFalls34[Slot * 2 + 1])
			{
				Nc->SetWorldLocationAndRotation(Want[Q].P + Qt.RotateVector(FVector(SteppesLip34.X + 60.0, SteppesLip34.Y, 3.0)), Rt);
				Nc->SetWorldScale3D(FVector(NumOf(TEXT("foam_scale"), 1.f))); Nc->SetVisibility(true); Nc->Activate(true);
			}
			R.FallKey[Slot] = Want[Q].Key;
		}
	}
}

// ================================================================================================ the tests' reads
TArray<FString> ARDDungeonGenerator::GetPools34(float Xm, float Ym, float RadiusM) const
{
	TArray<FString> Out;
	if (!Wild.IsValid() || !IsWildReady()) return Out;
	TArray<FRDWPool34> Ps; const FVector2D M(Xm, Ym);
	RDPools34In(*Wild, FBox2D(M - FVector2D(RadiusM), M + FVector2D(RadiusM)), Ps);
	Ps.Sort([&M](const FRDWPool34& A, const FRDWPool34& B) { return FVector2D::DistSquared(A.C, M) < FVector2D::DistSquared(B.C, M); });
	for (const FRDWPool34& P : Ps)
	{
		if (FVector2D::Distance(P.C, M) > RadiusM + P.Reach) continue;
		// (a stand on the open side, 7 m off the water, and the way to the middle)
		const FVector2D St = RDS34hRim(P, FMath::Atan2(FMath::Sin((double)P.OpenAng) / P.Sy, FMath::Cos((double)P.OpenAng) / P.Sx), 1.0, 7.0);
		Out.Add(FString::Printf(TEXT("%s|%.1f|%.1f|%.1f|%.1f|%.2f|%.1f|%.1f|%.1f|%d|%.1f|%.1f|%.1f"), P.bLake ? TEXT("lake") : TEXT("pool"), P.C.X, P.C.Y, P.R, Wild->ToZ(P.Level), P.Depth, P.Reach, St.X, St.Y,
			P.bFall ? 1 : 0, P.FallAt.X, P.FallAt.Y, P.FallYaw));
	}
	return Out;
}

FString ARDDungeonGenerator::GetPool34At(float Xm, float Ym) const
{
	float Z = 0.f; const bool bIn = RDPool34At(this, FVector2D(Xm, Ym), Z);
	FVector2D Mid = FVector2D::ZeroVector, Sh = FVector2D::ZeroVector; float Zn = 0.f;
	const bool bNear = RDPool34Near(this, FVector2D(Xm, Ym), 600.f, Mid, Sh, Zn);
	return FString::Printf(TEXT("%d|%.1f|%d|%.1f|%.1f|%.1f|%.1f|%.1f"), bIn ? 1 : 0, Z, bNear ? 1 : 0, Mid.X, Mid.Y, Sh.X, Sh.Y, Zn);
}

float ARDDungeonGenerator::GetWood34(float Xm, float Ym) const
{
	if (!Wild.IsValid() || !IsWildReady()) return -1.f;
	FRDWPoolsNear34 Near; RDPools34In(*Wild, FBox2D(FVector2D(Xm, Ym) - FVector2D(RDS34hShoreM), FVector2D(Xm, Ym) + FVector2D(RDS34hShoreM)), Near.P);
	return RDSteppes34Wood(*Wild, Xm, Ym, &Near);
}

FString ARDDungeonGenerator::GetSteppes34Info() const
{
	const FRDSteppesRt34* R = SteppesRt34.Get();
	auto Live = [](const TArray<uint64>& A) { int32 C = 0; for (const uint64 K : A) if (K != 0) ++C; return C; };
	int32 Ent = 0, Kinds = 0;
	for (const FRDWildBiome& B : WildBiomes)
	{
		if (!B.Name.Equals(TEXT("dinosaur steppes"), ESearchCase::IgnoreCase)) continue;
		TSet<const UStaticMesh*> Ms;
		for (const FRDWildFoliage& F : B.Foliage) { if (F.Steppes34 == 1) ++Ent; if (F.Mesh) Ms.Add(F.Mesh.Get()); }
		Kinds = Ms.Num();
	}
	int32 Made = 0; double Ms34 = 0.0;
	if (Wild.IsValid() && Wild->Pools34Cache.IsValid()) { FScopeLock Lk(&Wild->Pools34Cache->Lock); Made = Wild->Pools34Cache->Made; Ms34 = Wild->Pools34Cache->Ms; }
	return FString::Printf(TEXT("%d|%d|%.2f|%d|%d|%d|%d|%d|%.2f|%d|%.3f|%s"), RDSteppes34Switch(), R ? R->State : -1, RDSteppes34Density(), Ent, Kinds, R ? Live(R->MistKey) : 0, R ? Live(R->ShaftKey) : 0,
		R ? Live(R->FallKey) : 0, R ? R->Wood : 0.f, Made, Made > 0 ? Ms34 / Made : 0.0, SteppesRock34 ? *SteppesRock34->GetName() : TEXT("-"));
}

TArray<FString> ARDDungeonGenerator::GetSteppes34Plants(float Xm, float Ym, float RadiusM) const
{
	// (the instances as laid, by mesh, with how high each stands over the drawn ground's own model with the pools)
	TArray<FString> Out;
	if (!Wild.IsValid() || !IsWildReady()) return Out;
	struct FAcc { int32 Num = 0, InWater = 0, OnRoad = 0; float MaxUp = -1e9f, MinUp = 1e9f; FString Kind; bool bNew = false, bOver = false; };
	TMap<const UStaticMesh*, FAcc> Acc; TMap<const UStaticMesh*, const FRDWildFoliage*> Of;
	for (const FRDWildBiome& B : WildBiomes)
		if (B.Name.Equals(TEXT("dinosaur steppes"), ESearchCase::IgnoreCase))
			for (const FRDWildFoliage& F : B.Foliage) if (F.Mesh && (!Of.Contains(F.Mesh.Get()) || F.Steppes34 == 1)) Of.Add(F.Mesh.Get(), &F);
	const FVector2D M(Xm, Ym);
	FRDWPoolsNear34 Near;
	if (SteppesRt34.IsValid() && SteppesRt34->State == 1) RDPools34In(*Wild, FBox2D(M - FVector2D(RadiusM), M + FVector2D(RadiusM)), Near.P);
	for (const auto& Kv : WildChunks)
	{
		const ARDWildChunk* Ck = Kv.Value;
		if (!IsValid(Ck)) continue;
		TInlineComponentArray<UHierarchicalInstancedStaticMeshComponent*> Hs; Ck->GetComponents(Hs);
		for (const UHierarchicalInstancedStaticMeshComponent* Hc : Hs)
		{
			const FRDWildFoliage* const* Fp = Hc->GetStaticMesh() ? Of.Find(Hc->GetStaticMesh()) : nullptr;
			if (!Fp) continue;
			FAcc& A = Acc.FindOrAdd(Hc->GetStaticMesh());
			A.Kind = (*Fp)->Kind; A.bNew = (*Fp)->Steppes34 == 1; A.bOver = (*Fp)->NearWater < 0.f || (*Fp)->bWade34;
			for (int32 K = 0; K < Hc->GetInstanceCount(); ++K)
			{
				FTransform X; Hc->GetInstanceTransform(K, X, true);
				const FVector L = X.GetLocation();
				if (FVector2D::Distance(FVector2D(L.X, L.Y) / 100.0, M) > RadiusM) continue;
				++A.Num;
				FRDWSample S; Wild->Sample(L.X / 100.0, L.Y / 100.0, S, true); RDPool34Lay(&Near, L.X / 100.0, L.Y / 100.0, S);
				if (S.WaterKind != 0 && S.Water - S.H > 0.2f) ++A.InWater;
				if (S.Road > 0.3f) ++A.OnRoad;
				const float Up = (float)(L.Z - Wild->ToZ((*Fp)->NearWater < 0.f && S.WaterKind != 0 ? S.Water : S.H));
				A.MaxUp = FMath::Max(A.MaxUp, Up); A.MinUp = FMath::Min(A.MinUp, Up);
			}
		}
	}
	for (const auto& Kv : Acc) if (Kv.Value.Num > 0)
		Out.Add(FString::Printf(TEXT("%s|%s|%d|%d|%d|%d|%.0f|%.0f|%d"), *Kv.Key->GetName(), *Kv.Value.Kind, Kv.Value.bNew ? 1 : 0, Kv.Value.Num, Kv.Value.InWater, Kv.Value.OnRoad, Kv.Value.MinUp, Kv.Value.MaxUp, Kv.Value.bOver ? 1 : 0));
	return Out;
}

// ================================================================================================ offline (RDWildProbe -Pools34)
bool RDPools34Probe(const FRDWildWorld& W, FString& Txt)
{
	const int32 Steppe = RDS34hSteppe(W);
	if (Steppe < 0) { Txt += TEXT("no dinosaur steppes in this world\n"); return false; }
	int32 Pools = 0, Lakes = 0, Dry = 0, Bad = 0, Hang = 0; double Km2 = 0.0, WaterM2 = 0.0, SeenN = 0.0, SeenAll = 0.0;
	const double T0 = FPlatformTime::Seconds();
	for (int32 K = 0; K < W.CellBiome.Num(); ++K)
	{
		if (W.CellBiome[K] != Steppe) continue;
		const FVector2D At = W.CellSite[K]; constexpr double Half = 1500.0;
		TArray<FRDWPool34> Ps; RDPools34In(W, FBox2D(At - FVector2D(Half), At + FVector2D(Half)), Ps);
		int32 Np = 0, Nl = 0; for (const FRDWPool34& P : Ps) if (P.bLake) ++Nl; else ++Np;
		// (every 10 m: the steppe's own ground, the water, and the nearest shore)
		constexpr int32 Ng = 301; TArray<uint8> G; G.SetNumZeroed(Ng * Ng); FRDWPoolsNear34 Near; Near.P = Ps;
		TArray<int32> RowBad; RowBad.SetNumZeroed(Ng);
		ParallelFor(Ng, [&](int32 I)
		{
			for (int32 J = 0; J < Ng; ++J)
			{
				const double X = At.X - Half + I * 10.0, Y = At.Y - Half + J * 10.0;
				FRDWSample S; W.Sample(X, Y, S, true);
				if (S.Biome != Steppe) continue;
				uint8 V = 1;
				const bool bWas = S.WaterKind != 0; const float Rd = S.Road, Te = S.Terrace;
				RDPool34Lay(&Near, X, Y, S);
				if (S.WaterKind != 0) V |= 2;
				if (S.WaterKind != 0 && !bWas && (Rd > 0.01f || Te > 0.f)) ++RowBad[I];
				G[I * Ng + J] = V;
			}
		});
		for (const int32 B : RowBad) Bad += B;
		int32 Land = 0, Wet = 0; for (const uint8 V : G) { if (V & 1) ++Land; if (V & 2) ++Wet; }
		// (water within 150 m of a point of the steppe, every 100 m)
		int32 Asked = 0, Seen = 0;
		for (int32 I = 15; I < Ng - 15; I += 10) for (int32 J = 15; J < Ng - 15; J += 10)
		{
			if (!(G[I * Ng + J] & 1)) continue;
			++Asked; bool bS = false;
			for (int32 A = -15; A <= 15 && !bS; A += 2) for (int32 B = -15; B <= 15 && !bS; B += 2) bS = A * A + B * B <= 225 && (G[(I + A) * Ng + J + B] & 2);
			if (bS) ++Seen;
		}
		// (each pool's rim: the ground 1.5 to 10 m past its edge over its face all round: nothing hangs)
		for (const FRDWPool34& P : Ps)
			for (int32 A = 0; A < 90; ++A) for (const double Pl : { 2.0, 5.0, 10.0 })
			{
				const FVector2D Q = RDS34hRim(P, A * UE_DOUBLE_PI / 45.0, 1.0, Pl);
				FRDWSample S; W.Sample(Q.X, Q.Y, S, true); RDPool34Lay(&Near, Q.X, Q.Y, S);
				if (S.H < P.Level) ++Hang;
			}
		Pools += Np; Lakes += Nl; if (Np + Nl == 0) ++Dry;
		Km2 += Land * 1e-4; WaterM2 += Wet * 100.0; SeenN += Seen; SeenAll += Asked;
		Txt += FString::Printf(TEXT("cell|%.0f|%.0f|%d pools|%d lakes|%.2f km2 of steppe|%.1f %% water|water within 150 m of %.0f %%\n"), At.X, At.Y, Np, Nl, Land * 1e-4, 100.0 * Wet / FMath::Max(1, Land), 100.0 * Seen / FMath::Max(1, Asked));
	}
	const FRDWPools34Cache& Ca = *W.Pools34Cache;
	Txt += FString::Printf(TEXT("all|%d pools|%d lakes|%.1f km2|%.2f a km2|%.2f %% water|water within 150 m of %.1f %%|%d cells dry|%d points on a road or terrace|%d rim points under the face|%.2f ms a cell|%.1f s\n"), Pools, Lakes, Km2,
		(Pools + Lakes) / FMath::Max(0.01, Km2), 100.0 * WaterM2 / FMath::Max(1.0, Km2 * 1e6), 100.0 * SeenN / FMath::Max(1.0, SeenAll), Dry, Bad, Hang, Ca.Made > 0 ? Ca.Ms / Ca.Made : 0.0, FPlatformTime::Seconds() - T0);
	return Bad == 0 && Hang == 0;
}