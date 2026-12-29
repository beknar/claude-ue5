// The user's list of 2026-12-17 (docs/improvements29.txt; the plan docs/improvements29_plan.md), PR 13a: lava in the volcanic biomes.
//
// The world's part (FRDWildWorld, behind bLava29: set from rd.Lava29 when the world is made, as bPortSea is; the save's WorldVersion is not
// raised here):
//   - lava rivers: from a cone's flank (a Volcano region's site, 2 to 4) or a point of a caldera's or a lava field's ground (1 or 2), traced
//     down the land in 30 m steps (the lowest of seven ways ahead, with a little inertia), stopping where they would leave the volcanic
//     biomes, come within 40 m of fresh water or the sea, or near a town (3.5 km of a city, a town's eased ground and 600 m more); a river
//     that finds no lower ground ends in a pool. Their own salts (Seed + 29xx) and their own hash (LavaSegHash29): the rivers, lakes, ponds,
//     channels and roads made before or after are drawn as they were;
//   - lava pools: 2 to 4 a volcanic region (and one where a river ends), 7 to 20 m across, on ground rising RDL29lPoolRiseM (3 m) at most
//     across their rim and standing 1 m or more under their bank's line where it ends (RDL29lPoolBankM past the edge), their lava level the
//     lowest of their middle and rim less 0.3 m (dug into the ground), their banks apart, off water and the towns as the rivers;
//   - in Feature, a pool's floor at its level, its bank the ground cut to a line rising RDL29lBankSlope (19 degrees) from the lava's edge as
//     far as the ground stands over it, and a river's shallow trough (0.3 m); in Sample, their shares (off a road's bed, as the gullies' lava)
//     in Lava (the ground's colour and glow, the map, the places' refusals) and apart: LavaRiver29 (drawn as ribbons), LavaSheet29 (the
//     chunk's lava sheet: the gullies and the pools);
//   - the places, structures, points of interest and scenery keep their footprint off the rivers and pools (LavaNear29: the distance to the
//     rivers' segments and the pools' circles, not one sample's share).
// In play (the generator, rd.Lava29 read live):
//   - the rivers' ribbons: on each chunk within rd.Lava29RibbonM of her, a strip of five vertices across every 2 m along each river, each on
//     the chunk's drawn ground (12 cm over it), its alpha the river's share there; built on a worker from a copy of the drawn grid, laid one a
//     tick on pooled procedural mesh components (no collision, no shadow) in LavaFlowMaterial29 (978 volcano's MI_SimpleLavaFlow), the
//     texture's V along the flow;
//   - the lava's lights: up to rd.Lava29Lights point lights (no shadow) at the nearest lava points within 60 m of her, 10 m apart at least;
//   - all of it released when the wilds' chunks are dropped (WildDropAll), with no pawn, and inside a town's walls (off there, as the decals);
//   - the harm: standing in a lava river or pool (their share 0.5 or more under her feet, on the ground, not riding; the cones' gullies burn
//     no one, as before this PR) burns her Lava29BurnShare of her health a
//     second by the area's tier, typed Fire (FRDHitTypeScope29: the type the hit is noted with), through HurtByTrap as every hazard's hurt;
//     within Lava29HeatM of it the heat burns Lava29HeatShare. Counted once each entry (out 2 s before another). A scenery heat hazard that
//     has her already burns alone (no second set). The package's quiet walk (WildTest.AggroWas set) spares her. HurtByTrap takes the
//     type too (PR 15: her resistance to fire);
//   - the monsters out in the wilds keep out of the rivers and pools: a way ahead of lava (1.5 m and 0.7 m) is turned by 15 degree steps up to
//     105, the side last taken first (LavaSteer29); one standing in lava walks out of it the nearest way (RDL29lWayOut: out of a pool away from
//     its middle, across a river away from its line, else the nearest dry point of rings out to 30 m); a wander's point in lava is drawn again
//     (LavaAtCm29); the wilds' monsters are laid out of it (LavaClearCm29, in SpawnWildMonsterAt and SpawnWildMonsters: moved to the nearest
//     dry ground, or not laid). The cones' gullies are not asked.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "RD/RDCombat.h"
#include "RD/RDDamage29.h"
#include "RD/RDMonster.h"
#include "RD/RDProcMesh21.h"
#include "RD/RDLava31.h"
#include "RD/RDList34.h"
#include "RD/RDSection.h"          // (RDLaySane23)
#include "ProceduralMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Async/Async.h"
#include "Containers/Queue.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList29l, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDLava29(TEXT("rd.Lava29"), 1, TEXT("The volcanic biomes' lava rivers and pools (1), their ribbons, lights and harm, the monsters kept out of them; 0: the volcanoes as before (the rivers and pools are made with the world: a world made under 0 has none)"));
	TAutoConsoleVariable<int32> CVarRDLava29Lights(TEXT("rd.Lava29Lights"), 4, TEXT("How many point lights the lava near her lights the ground with (0: its own glow alone)"));
	TAutoConsoleVariable<float> CVarRDLava29RibbonM(TEXT("rd.Lava29RibbonM"), 300.f, TEXT("The lava rivers' ribbons are laid on the chunks within this of her (m)"));

	constexpr float RDL29lPoolBankM = 30.f;          // (a pool's bank reaches this far past its edge at most: AddPool keeps the ground there under its line)
	constexpr float RDL29lBankSlope = 0.35f;         // (a pool's bank: metres up a metre out, 19 degrees)
	constexpr float RDL29lPoolRiseM = 3.f;           // (a pool's ground: the most it rises across its rim)
	constexpr float RDL29lStepM = 30.f;              // (a river's trace step)
	constexpr int32 RDL29lMaxSteps = 160;            // (4.8 km at most)
	constexpr int32 RDL29lMaxRivers = 240;
	constexpr int32 RDL29lMaxPools = 700;
	constexpr float RDL29lLiftCm = 12.f;             // (the ribbon over the drawn ground)
	constexpr float RDL29lLightM = 60.f;

	FORCEINLINE float RDL29lSmooth(float A, float B, float X)
	{
		const float T = FMath::Clamp((X - A) / FMath::Max(B - A, 1e-4f), 0.f, 1.f);
		return T * T * (3.f - 2.f * T);
	}

	FORCEINLINE double RDL29lSegDist(const FVector2D& P, const FVector2D& A, const FVector2D& B, double& T)
	{
		const FVector2D Ab = B - A;
		const double L2 = Ab.SizeSquared();
		T = L2 > 1e-9 ? FMath::Clamp(FVector2D::DotProduct(P - A, Ab) / L2, 0.0, 1.0) : 0.0;
		return FVector2D::Distance(P, A + Ab * T);
	}

	FORCEINLINE bool RDL29lVolcanic(int32 Shape) { return Shape == ERDWShape::Volcano || Shape == ERDWShape::Caldera || Shape == ERDWShape::LavaField; }

	FORCEINLINE FVector2D RDL29lRot(const FVector2D& V, float Deg)
	{
		float S, C; FMath::SinCos(&S, &C, FMath::DegreesToRadians(Deg));
		return FVector2D(V.X * C - V.Y * S, V.X * S + V.Y * C);
	}

	/** the way out of the lava from P (m), for a monster standing in it or one laid there (PR #290's review): out of a pool away from its
	 *  middle, across a river away from its line (either side), the nearest of those points MarginM past the edge that is dry; else the
	 *  nearest dry point of rings every 2 m out to 30 m (16 ways). OutAt that point; false: none */
	bool RDL29lWayOut(const FRDWildWorld& W, const FVector2D& P, float MarginM, FVector2D& OutAt)
	{
		double BestD = 1e18; bool bGot = false;
		auto Take = [&W, &P, &BestD, &bGot, &OutAt, MarginM](const FVector2D& Q)
		{
			const double Dq = FVector2D::Distance(P, Q);
			if (Dq < BestD && !W.LavaAt29(Q.X, Q.Y, MarginM)) { BestD = Dq; OutAt = Q; bGot = true; }
		};
		const FIntPoint Hc(FMath::FloorToInt(P.X / W.HashM), FMath::FloorToInt(P.Y / W.HashM));
		for (auto It = W.LavaPoolHash29.CreateConstKeyIterator(Hc); It; ++It)
		{
			const FRDWildWorld::FLavaPool29& Pl = W.LavaPools29[It.Value()];
			const double Dc = FVector2D::Distance(P, Pl.C);
			if (Dc > Pl.R * 1.2 + MarginM + 1.0) continue;
			const FVector2D Away = Dc > 0.01 ? (P - Pl.C) / Dc : FVector2D(1.0, 0.0);
			Take(Pl.C + Away * (Pl.R * 1.12 + MarginM + 1.5));          // (past its edge's widest, LavaPoolR29)
		}
		for (auto It = W.LavaSegHash29.CreateConstKeyIterator(Hc); It; ++It)
		{
			const uint32 V = It.Value(); const int32 Ri = (int32)(V >> 16), Sg = (int32)(V & 0xFFFFu);
			const FRDWildWorld::FLavaRiver29& Rv = W.LavaRivers29[Ri];
			double T; const double Ds = RDL29lSegDist(P, Rv.P[Sg], Rv.P[Sg + 1], T);
			const float Half = 0.5f * FMath::Lerp(Rv.W[Sg], Rv.W[Sg + 1], (float)T);
			if (Ds > Half + MarginM + 1.0) continue;
			const FVector2D On = FMath::Lerp(Rv.P[Sg], Rv.P[Sg + 1], T);
			const FVector2D Ab = (Rv.P[Sg + 1] - Rv.P[Sg]).GetSafeNormal();
			FVector2D Side = Ds > 0.01 ? (P - On) / Ds : FVector2D(-Ab.Y, Ab.X);
			// (across its line, not along it: off a segment's end the nearest point lies ahead)
			if (FMath::Abs(FVector2D::DotProduct(Side, Ab)) > 0.7) Side = FVector2D(-Ab.Y, Ab.X) * (FVector2D::CrossProduct(Ab, P - On) >= 0.0 ? 1.0 : -1.0);
			const double Off = Half + MarginM + 1.5;
			Take(On + Side * Off); Take(On - Side * Off);
		}
		if (bGot) return true;
		for (double Rr = 2.0; Rr <= 30.0 && !bGot; Rr += 2.0)
			for (int32 K = 0; K < 16; ++K) Take(P + FVector2D(FMath::Cos(K * PI / 8.0), FMath::Sin(K * PI / 8.0)) * Rr);
		return bGot;
	}
}

int32 RDLava29Switch() { return CVarRDLava29.GetValueOnAnyThread(); }

// ================================================================================================ the world's part
float FRDWildWorld::LavaPoolR29(const FLavaPool29& Pl, double X, double Y) const
{
	return Pl.R * (0.82f + 0.3f * (0.5f + 0.5f * Perlin(X / 23.0, Y / 23.0, Pl.Shape)));
}

void FRDWildWorld::LavaShare29(double X, double Y, float& OutRiver, float& OutPool, int32* OutRi, int32* OutSeg) const
{
	OutRiver = 0.f; OutPool = 0.f;
	if (OutRi) { *OutRi = -1; }
	if (OutSeg) { *OutSeg = -1; }
	if (!bLava29 || (LavaRivers29.Num() == 0 && LavaPools29.Num() == 0)) return;
	const FIntPoint Hc(FMath::FloorToInt(X / HashM), FMath::FloorToInt(Y / HashM));
	const FVector2D P(X, Y);
	for (auto It = LavaPoolHash29.CreateConstKeyIterator(Hc); It; ++It)
	{
		const FLavaPool29& Pl = LavaPools29[It.Value()];
		const double D = FVector2D::Distance(P, Pl.C);
		if (D > Pl.R * 1.2 + 2.0) continue;
		const float Rr = LavaPoolR29(Pl, X, Y);
		OutPool = FMath::Max(OutPool, 1.f - RDL29lSmooth(Rr - 1.5f, Rr + 0.5f, (float)D));
	}
	// (the nearest river by its edge: where two meet, the wider one's)
	double Best = 1e18, Bt = 0.0; int32 Bi = -1, Bs = -1;
	for (auto It = LavaSegHash29.CreateConstKeyIterator(Hc); It; ++It)
	{
		const uint32 V = It.Value(); const int32 Ri = (int32)(V >> 16), Sg = (int32)(V & 0xFFFFu);
		const FLavaRiver29& Rv = LavaRivers29[Ri];
		double T; const double D = RDL29lSegDist(P, Rv.P[Sg], Rv.P[Sg + 1], T);
		const double Ex = D - 0.5 * FMath::Lerp(Rv.W[Sg], Rv.W[Sg + 1], (float)T);
		if (Ex < Best) { Best = Ex; Bi = Ri; Bs = Sg; Bt = T; }
	}
	if (Bi < 0) return;
	const FLavaRiver29& Rv = LavaRivers29[Bi];
	const float Half = 0.5f * FMath::Lerp(Rv.W[Bs], Rv.W[Bs + 1], (float)Bt);
	const float Along = FMath::Lerp(Rv.L[Bs], Rv.L[Bs + 1], (float)Bt), Len = Rv.L.Last();
	// (its head eased in over its first 8 m; its foot over its last 10 m unless it runs into a pool)
	const float Ta = RDL29lSmooth(0.f, 8.f, Along) * (Rv.Pool >= 0 ? 1.f : RDL29lSmooth(0.f, 10.f, Len - Along));
	const float D = (float)Best + Half;
	OutRiver = (1.f - RDL29lSmooth(Half - 0.8f, Half + 0.6f, D)) * Ta;
	if (OutRi) { *OutRi = Bi; }
	if (OutSeg) { *OutSeg = Bs; }
}

bool FRDWildWorld::LavaAt29(double X, double Y, float MarginM) const
{
	if (!bLava29 || (LavaRivers29.Num() == 0 && LavaPools29.Num() == 0)) return false;
	const FIntPoint Hc(FMath::FloorToInt(X / HashM), FMath::FloorToInt(Y / HashM));
	const FVector2D P(X, Y);
	for (auto It = LavaPoolHash29.CreateConstKeyIterator(Hc); It; ++It)
	{
		const FLavaPool29& Pl = LavaPools29[It.Value()];
		const double D = FVector2D::Distance(P, Pl.C);
		if (D > Pl.R * 1.2 + MarginM + 1.0) continue;
		if (D < LavaPoolR29(Pl, X, Y) + MarginM) return true;
	}
	for (auto It = LavaSegHash29.CreateConstKeyIterator(Hc); It; ++It)
	{
		const uint32 V = It.Value(); const int32 Ri = (int32)(V >> 16), Sg = (int32)(V & 0xFFFFu);
		const FLavaRiver29& Rv = LavaRivers29[Ri];
		double T; const double D = RDL29lSegDist(P, Rv.P[Sg], Rv.P[Sg + 1], T);
		const float Half = 0.5f * FMath::Lerp(Rv.W[Sg], Rv.W[Sg + 1], (float)T);
		if (D < Half + MarginM)
		{
			const float Along = FMath::Lerp(Rv.L[Sg], Rv.L[Sg + 1], (float)T);
			if (Along > 2.f && (Rv.Pool >= 0 || Rv.L.Last() - Along > 2.f)) return true;
		}
	}
	return false;
}

bool FRDWildWorld::LavaNear29(double X, double Y, double RadiusM) const
{
	// (PR #290's review: a place that spreads was refused by the lava share at its point alone, and laid over a river or pool round it. The
	// distance to every river's segment (its wider end's half width) and every pool's circle (its edge's widest, LavaPoolR29) in the hash's
	// cells the radius reaches: exact, and cheaper than a ring of samples. Pure: the world's own data)
	if (!bLava29 || (LavaRivers29.Num() == 0 && LavaPools29.Num() == 0)) return false;
	const FVector2D P(X, Y);
	const int32 I0 = FMath::FloorToInt((X - RadiusM) / HashM), I1 = FMath::FloorToInt((X + RadiusM) / HashM);
	const int32 J0 = FMath::FloorToInt((Y - RadiusM) / HashM), J1 = FMath::FloorToInt((Y + RadiusM) / HashM);
	for (int32 I = I0; I <= I1; ++I)
		for (int32 J = J0; J <= J1; ++J)
		{
			const FIntPoint Hc(I, J);
			for (auto It = LavaPoolHash29.CreateConstKeyIterator(Hc); It; ++It)
			{
				const FLavaPool29& Pl = LavaPools29[It.Value()];
				if (FVector2D::Distance(P, Pl.C) < Pl.R * 1.12 + RadiusM) return true;
			}
			for (auto It = LavaSegHash29.CreateConstKeyIterator(Hc); It; ++It)
			{
				const uint32 V = It.Value(); const int32 Ri = (int32)(V >> 16), Sg = (int32)(V & 0xFFFFu);
				const FLavaRiver29& Rv = LavaRivers29[Ri];
				double T; const double D = RDL29lSegDist(P, Rv.P[Sg], Rv.P[Sg + 1], T);
				if (D < 0.5 * FMath::Max(Rv.W[Sg], Rv.W[Sg + 1]) + RadiusM) return true;
			}
		}
	return false;
}

float FRDWildWorld::LavaFeature29(double X, double Y, float H, float& OutRiver, float& OutPool) const
{
	OutRiver = 0.f; OutPool = 0.f;
	if (!bLava29 || (LavaRivers29.Num() == 0 && LavaPools29.Num() == 0)) return H;
	const FIntPoint Hc(FMath::FloorToInt(X / HashM), FMath::FloorToInt(Y / HashM));
	const FVector2D P(X, Y);
	for (auto It = LavaPoolHash29.CreateConstKeyIterator(Hc); It; ++It)
	{
		const FLavaPool29& Pl = LavaPools29[It.Value()];
		const double D = FVector2D::Distance(P, Pl.C);
		if (D > Pl.R * 1.2 + RDL29lPoolBankM + 1.0) continue;
		const float Rr = LavaPoolR29(Pl, X, Y);
		if (D < Rr) H = Pl.Level;
		else if (D - Rr < RDL29lPoolBankM)
		{
			// (its bank: the ground cut down to a line rising RDL29lBankSlope a metre from the lava's edge wherever it stands over that line,
			// so the bank reaches as far as the ground it climbs to is high and is nowhere steeper than the line or the ground; let go of over
			// its last 4 m, where AddPool keeps the ground under the line (PR #290's review: eased back to the ground within 12 m whatever the
			// height, a pool's bank on a slope was a wall))
			const float Hb = Pl.Level + (float)(D - Rr) * RDL29lBankSlope;
			if (H > Hb) H = FMath::Lerp(Hb, H, RDL29lSmooth(RDL29lPoolBankM - 4.f, RDL29lPoolBankM, (float)(D - Rr)));
		}
		OutPool = FMath::Max(OutPool, 1.f - RDL29lSmooth(Rr - 1.5f, Rr + 0.5f, (float)D));
	}
	int32 Ri = -1, Sg = -1; float Rs = 0.f, Ps = 0.f;
	LavaShare29(X, Y, Rs, Ps, &Ri, &Sg);
	OutRiver = Rs;
	if (Ri >= 0)
	{
		// (a river's trough: 0.3 m in its middle, out to 3 m past its edge)
		const FLavaRiver29& Rv = LavaRivers29[Ri];
		double T; const double D = RDL29lSegDist(P, Rv.P[Sg], Rv.P[Sg + 1], T);
		const float Half = 0.5f * FMath::Lerp(Rv.W[Sg], Rv.W[Sg + 1], (float)T);
		const float Along = FMath::Lerp(Rv.L[Sg], Rv.L[Sg + 1], (float)T);
		const float Ta = RDL29lSmooth(0.f, 8.f, Along) * (Rv.Pool >= 0 ? 1.f : RDL29lSmooth(0.f, 10.f, Rv.L.Last() - Along));
		if (D < Half + 3.0) H -= 0.3f * Ta * (1.f - RDL29lSmooth(Half * 0.6f, Half + 3.f, (float)D));
	}
	return H;
}

bool FRDWildWorld::NearWater29(const FVector2D& P, double M) const
{
	if (Continent(P.X, P.Y) < 0.02f) return true;
	const int32 I0 = FMath::FloorToInt(P.X / HashM), J0 = FMath::FloorToInt(P.Y / HashM);
	for (int32 Di = -1; Di <= 1; ++Di)
		for (int32 Dj = -1; Dj <= 1; ++Dj)
		{
			const FIntPoint Hc(I0 + Di, J0 + Dj);
			for (auto It = SegHash.CreateConstKeyIterator(Hc); It; ++It)
			{
				const uint32 V = It.Value();
				if ((V >> 31) != 0) continue;          // (a road: none yet when the lava is made)
				const int32 Ri = (int32)((V >> 16) & 0x7FFF), Sg = (int32)(V & 0xFFFF);
				if (!Rivers.IsValidIndex(Ri) || Sg + 1 >= Rivers[Ri].P.Num()) continue;
				double T; const double D = RDL29lSegDist(P, Rivers[Ri].P[Sg], Rivers[Ri].P[Sg + 1], T);
				if (D - 0.5 * FMath::Lerp(Rivers[Ri].W[Sg], Rivers[Ri].W[Sg + 1], (float)T) < M) return true;
			}
			for (auto It = LakeHash.CreateConstKeyIterator(Hc); It; ++It)
			{
				const FLake& L = Lakes[It.Value()];
				if (FVector2D::Distance(P, L.C) < L.R * 1.15 + M) return true;
			}
			for (auto It = PondHash.CreateConstKeyIterator(Hc); It; ++It)
			{
				const FLake& L = Ponds[It.Value()];
				if (FVector2D::Distance(P, L.C) < L.R * 1.1 + M) return true;
			}
		}
	return false;
}

void FRDWildWorld::MakeLava29()
{
	LavaRivers29.Reset(); LavaPools29.Reset(); LavaSegHash29.Reset(); LavaPoolHash29.Reset(); LavaStats29.Reset();
	if (!bLava29) return;
	const double T0 = FPlatformTime::Seconds();
	int32 NumCells = 0, NoStart = 0, Short = 0, Steep = 0, PoolTries = 0;
	auto Volc = [this](double X, double Y) { const int32 B = BiomeAt(X, Y); return Biomes.IsValidIndex(B) && RDL29lVolcanic((int32)Biomes[B].Shape); };
	auto TownClear = [this](const FVector2D& P)
	{
		for (const FRDWildTown& Tw : Towns)
		{
			const double Keep = Tw.EaseM > 1150.f ? 3500.0 : (double)Tw.EaseM + 600.0;
			if (FVector2D::Distance(P, Tw.Site) < Keep) return false;
		}
		return true;
	};
	// (their banks apart: one pool's bank cut into another's floor would tilt its lava)
	auto PoolClear = [this](const FVector2D& C, float R) { for (const FLavaPool29& Q : LavaPools29) if (FVector2D::Distance(C, Q.C) < R * 1.12 + Q.R * 1.12 + 2.0 * RDL29lPoolBankM) return false; return true; };
	auto AddPool = [&](const FVector2D& C, float R, uint32 Sh) -> int32
	{
		// (its level: the lowest of its middle and 8 points round it just past its edge, less 0.3 m: dug into the ground, never over it. None
		// where that ground rises more than RDL29lPoolRiseM across it, or where the ground at its bank's end (RDL29lPoolBankM past its edge, on
		// both rings its edge wavers between, 12 points each) stands less than 1 m under the bank's line: its bank meets the ground within its
		// reach every way (PR #290's review: a rise of 0.35 m a metre across it was taken, and dug as a pit with walls))
		float Lo = LandHeight(C.X, C.Y, false), Hi = Lo;
		for (int32 K = 0; K < 8; ++K)
		{
			const double A = K * PI / 4.0;
			const float Hk = LandHeight(C.X + FMath::Cos(A) * (R + 4.0), C.Y + FMath::Sin(A) * (R + 4.0), false);
			Lo = FMath::Min(Lo, Hk); Hi = FMath::Max(Hi, Hk);
		}
		if (Hi - Lo > RDL29lPoolRiseM) { ++Steep; return -1; }
		const float Lv = Lo - 0.3f, LvTop = Lv + RDL29lPoolBankM * RDL29lBankSlope - 1.f;
		for (const float Rb : { R * 0.82f + RDL29lPoolBankM, R * 1.12f + RDL29lPoolBankM })
			for (int32 K = 0; K < 12; ++K)
			{
				const double A = K * PI / 6.0;
				if (LandHeight(C.X + FMath::Cos(A) * Rb, C.Y + FMath::Sin(A) * Rb, false) > LvTop) { ++Steep; return -1; }
			}
		FLavaPool29 Pl; Pl.C = C; Pl.R = R; Pl.Level = Lv; Pl.Shape = Sh;
		return LavaPools29.Add(Pl);
	};
	// (down the land from P in RDL29lStepM steps: the lowest of seven ways ahead, a little dearer the more it turns; false when it found no
	// lower ground (it pools there))
	auto Trace = [&](FVector2D P, FVector2D Dir, FLavaRiver29& Rv) -> bool
	{
		Rv.P.Add(P);
		float H0 = LandHeight(P.X, P.Y, false);
		for (int32 St = 0; St < RDL29lMaxSteps; ++St)
		{
			float Bh = 1e9f; FVector2D Bq = P; int32 Bk = 0;
			for (int32 Q = -3; Q <= 3; ++Q)
			{
				const FVector2D Pq = P + RDL29lRot(Dir, Q * 22.f) * RDL29lStepM;
				const float Hq = LandHeight(Pq.X, Pq.Y, false) + 0.12f * FMath::Abs(Q);
				if (Hq < Bh) { Bh = Hq; Bq = Pq; Bk = Q; }
			}
			const float Hn = LandHeight(Bq.X, Bq.Y, false);
			if (Hn > H0 + 0.2f) return false;
			if (!Volc(Bq.X, Bq.Y) || !TownClear(Bq) || NearWater29(Bq, 40.0)) return true;
			Dir = (Dir * 0.4 + (Bq - P).GetSafeNormal() * 0.6).GetSafeNormal();
			if (Dir.IsNearlyZero()) Dir = RDL29lRot(FVector2D(1.0, 0.0), Bk * 22.f);
			P = Bq; H0 = Hn; Rv.P.Add(P);
		}
		return true;
	};
	const int32 Nc = CellBiome.Num();
	for (int32 K = 0; K < Nc && K < CellSite.Num(); ++K)
	{
		if (!Biomes.IsValidIndex(CellBiome[K])) continue;
		const int32 Sh = (int32)Biomes[CellBiome[K]].Shape;
		if (!RDL29lVolcanic(Sh)) continue;
		++NumCells;
		const FVector2D Site = CellSite[K];
		const uint32 S0 = Hash(K, 29, Seed + 2901u);
		// ---- the rivers: from a cone's flank down its slope (2 to 4), or from a point of a caldera's or a lava field's ground (1 or 2)
		const int32 Nr = Sh == ERDWShape::Volcano ? 2 + (int32)(S0 % 3u) : 1 + (int32)((S0 >> 4) % 2u);
		for (int32 Ri = 0; Ri < Nr && LavaRivers29.Num() < RDL29lMaxRivers; ++Ri)
		{
			const float A0 = 2.f * PI * (Ri + 0.7f * Rand01(K, Ri, Seed + 2902u)) / Nr;
			const float R0 = Sh == ERDWShape::Volcano ? 1000.f + 600.f * Rand01(K, Ri, Seed + 2903u) : 600.f + 2200.f * Rand01(K, Ri, Seed + 2903u);
			const FVector2D Out(FMath::Cos(A0), FMath::Sin(A0));
			const FVector2D P0 = Site + Out * R0;
			if (!Volc(P0.X, P0.Y) || !TownClear(P0) || NearWater29(P0, 60.0)) { ++NoStart; continue; }
			FLavaRiver29 Rv;
			const bool bRan = Trace(P0, Out, Rv);
			if (Rv.P.Num() < 6) { ++Short; continue; }
			// (rounded once (Chaikin), its ends kept)
			{
				TArray<FVector2D> Sm; Sm.Add(Rv.P[0]);
				for (int32 I = 0; I + 1 < Rv.P.Num(); ++I) { Sm.Add(Rv.P[I] * 0.75 + Rv.P[I + 1] * 0.25); Sm.Add(Rv.P[I] * 0.25 + Rv.P[I + 1] * 0.75); }
				Sm.Add(Rv.P.Last());
				Rv.P = MoveTemp(Sm);
			}
			float Run = 0.f;
			Rv.L.SetNumUninitialized(Rv.P.Num()); Rv.W.SetNumUninitialized(Rv.P.Num());
			const float Wj = 0.8f * Rand01(K, Ri, Seed + 2904u);
			for (int32 I = 0; I < Rv.P.Num(); ++I)
			{
				if (I > 0) Run += (float)FVector2D::Distance(Rv.P[I - 1], Rv.P[I]);
				Rv.L[I] = Run;
				Rv.W[I] = 2.6f + 4.f * RDL29lSmooth(0.f, 1200.f, Run) + Wj;
				Rv.Box += Rv.P[I];
			}
			// (a river that found no lower ground ends in a pool there)
			if (!bRan)
			{
				const float Rp = 6.f + 6.f * Rand01(K, Ri, Seed + 2905u);
				if (PoolClear(Rv.P.Last(), Rp) && !NearWater29(Rv.P.Last(), Rp + 40.0)) Rv.Pool = AddPool(Rv.P.Last(), Rp, Hash(K, Ri, Seed + 2906u));
			}
			LavaRivers29.Add(MoveTemp(Rv));
		}
		// ---- the pools: 2 to 4 a region, on its flanks (a cone's 1.3 to 5 km out) or its ground (a caldera's, a lava field's: within 3.2 km)
		const int32 Np = 2 + (int32)((S0 >> 8) % 3u);
		int32 Made = 0;
		for (int32 Tr = 0; Tr < Np * 4 && Made < Np && LavaPools29.Num() < RDL29lMaxPools; ++Tr)
		{
			++PoolTries;
			const float A = 2.f * PI * Rand01(K, 100 + Tr, Seed + 2907u);
			const float Dm = Sh == ERDWShape::Volcano ? 1300.f + 3700.f * Rand01(K, 100 + Tr, Seed + 2908u) : 3200.f * Rand01(K, 100 + Tr, Seed + 2908u);
			const float Rp = 7.f + 13.f * Rand01(K, 100 + Tr, Seed + 2909u);
			const FVector2D C = Site + FVector2D(FMath::Cos(A), FMath::Sin(A)) * Dm;
			bool bOk = Volc(C.X, C.Y) && TownClear(C) && PoolClear(C, Rp) && !NearWater29(C, Rp + 50.0);
			for (int32 Q = 0; Q < 4 && bOk; ++Q) bOk = Volc(C.X + FMath::Cos(Q * PI / 2.0) * (Rp + 10.0), C.Y + FMath::Sin(Q * PI / 2.0) * (Rp + 10.0));
			if (!bOk) continue;
			if (AddPool(C, Rp, Hash(K, 100 + Tr, Seed + 2910u)) >= 0) ++Made;
		}
	}
	// ---- the hashes (HashM cells, each grown by what reaches past it: a river's width and its trough, a pool's bank)
	for (int32 R = 0; R < LavaRivers29.Num(); ++R)
	{
		const FLavaRiver29& Rv = LavaRivers29[R];
		for (int32 S = 0; S + 1 < Rv.P.Num() && S < 0xFFFF; ++S)
		{
			const double Pad = FMath::Max(Rv.W[S], Rv.W[S + 1]) + 15.0;
			const FVector2D& A = Rv.P[S]; const FVector2D& B = Rv.P[S + 1];
			const int32 I0 = FMath::FloorToInt((FMath::Min(A.X, B.X) - Pad) / HashM), I1 = FMath::FloorToInt((FMath::Max(A.X, B.X) + Pad) / HashM);
			const int32 J0 = FMath::FloorToInt((FMath::Min(A.Y, B.Y) - Pad) / HashM), J1 = FMath::FloorToInt((FMath::Max(A.Y, B.Y) + Pad) / HashM);
			for (int32 I = I0; I <= I1; ++I) for (int32 J = J0; J <= J1; ++J) LavaSegHash29.Add(FIntPoint(I, J), ((uint32)R << 16) | (uint32)S);
		}
	}
	for (int32 K = 0; K < LavaPools29.Num(); ++K)
	{
		const FLavaPool29& Pl = LavaPools29[K]; const double Pad = Pl.R * 1.2 + RDL29lPoolBankM + 10.0;
		for (int32 I = FMath::FloorToInt((Pl.C.X - Pad) / HashM); I <= FMath::FloorToInt((Pl.C.X + Pad) / HashM); ++I)
			for (int32 J = FMath::FloorToInt((Pl.C.Y - Pad) / HashM); J <= FMath::FloorToInt((Pl.C.Y + Pad) / HashM); ++J) LavaPoolHash29.Add(FIntPoint(I, J), K);
	}
	double Km = 0.0;
	for (const FLavaRiver29& Rv : LavaRivers29) Km += Rv.L.Num() > 0 ? Rv.L.Last() / 1000.0 : 0.0;
	LavaStats29 = FString::Printf(TEXT("cells %d rivers %d (%.1f km) pools %d (no start %d, short %d, steep %d, pool tries %d) %.0f ms"),
		NumCells, LavaRivers29.Num(), Km, LavaPools29.Num(), NoStart, Short, Steep, PoolTries, (FPlatformTime::Seconds() - T0) * 1000.0);
	UE_LOG(LogRDList29l, Log, TEXT("RDLAVA29 world: %s"), *LavaStats29);
}

// ================================================================================================ in play: the ribbons, the lights, the harm
/** the lava's state in play: the ribbons' records by chunk, their jobs, the harm's counts */
struct FRDLavaRt29
{
	struct FRec { TWeakObjectPtr<UProceduralMeshComponent> Comp; uint64 Key = 0, Want = 0; bool bPending = false; int32 Tris = 0; };
	struct FJob
	{
		FIntPoint Coord = FIntPoint::ZeroValue; uint64 Key = 0; FVector Org = FVector::ZeroVector;
		double X0 = 0.0, Y0 = 0.0, ChunkM = 250.0, StCm = 200.0;
		TArray<int32> Ix; int32 M = 0; TArray<float> Z;
		TArray<FVector> V; TArray<int32> T; TArray<FVector> Nr; TArray<FVector2D> UV; TArray<FColor> Col; TArray<FProcMeshTangent> Tan;
		int32 Rivers = 0; double Ms = 0.0;
		int32 Bad = 0;          // (vertices not finite: the ribbon is not laid)
	};
	TMap<FIntPoint, FRec> Recs;
	TArray<TWeakObjectPtr<UProceduralMeshComponent>> Free;
	TQueue<TSharedPtr<FJob, ESPMode::ThreadSafe>, EQueueMode::Mpsc> Done;
	int32 InFlight = 0, Built = 0;
	float Timer = 0.f, LightTimer = 0.f, HarmTimer = 0.f;
	bool bWarned = false;
	int32 LightsOn = 0;
	bool bWarnedBad = false;          // (run h29c's crash: a ribbon or a light refused for a place not finite, logged once)
	int32 Refused = 0;
	// (the harm: her state now (0 out, 1 near, 2 in), when she was last in or near, the entries, the hurts and the last one)
	int32 State = 0, Entries = 0, Burns = 0, Heats = 0, Spared = 0, ScenOnly = 0;
	bool bEntered = false;
	float LastInAt = -1000.f, NextHurtAt = 0.f, LastHp = 0.f, LastShare = 0.f;
	ERDDamageType LastType = ERDDamageType::None;
};

namespace
{
	/** the drawn surface's height (cm, relative to the chunk's corner) at a local point of the job's grid, clamped into the chunk */
	float RDL29lDrawnZ(const FRDLavaRt29::FJob& J, double Lx, double Ly)
	{
		const int32 M = J.M;
		const double Ext = J.Ix.Last() * J.StCm;
		Lx = FMath::Clamp(Lx, 0.0, Ext); Ly = FMath::Clamp(Ly, 0.0, Ext);
		auto Cell = [&J, M](double L, int32& A, double& F)
		{
			const double G = L / J.StCm;
			A = 0; while (A + 2 < M && J.Ix[A + 1] <= G) ++A;
			F = FMath::Clamp((G - J.Ix[A]) / FMath::Max(1, J.Ix[A + 1] - J.Ix[A]), 0.0, 1.0);
		};
		int32 A, B; double Fa, Fb; Cell(Lx, A, Fa); Cell(Ly, B, Fb);
		auto Pz = [&J, M](int32 a, int32 b) { return (double)J.Z[a * M + b]; };
		const double Z00 = Pz(A, B), Z10 = Pz(A + 1, B), Z01 = Pz(A, B + 1), Z11 = Pz(A + 1, B + 1);
		return Fa + Fb <= 1.0 ? (float)(Z00 + (Z10 - Z00) * Fa + (Z01 - Z00) * Fb) : (float)(Z11 + (Z01 - Z11) * (1.0 - Fa) + (Z10 - Z11) * (1.0 - Fb));
	}

	/** a chunk's lava ribbons (a worker's): every river crossing it, five vertices across every 2 m along, on the drawn ground; quads where
	 *  the river's share (Sample's: off a road's bed) is 0.15 or more at either end */
	void RDL29lBuildRibbon(const FRDWildWorld& W, FRDLavaRt29::FJob& J)
	{
		const double T0 = FPlatformTime::Seconds();
		const FBox2D Box(FVector2D(J.X0, J.Y0), FVector2D(J.X0 + J.ChunkM, J.Y0 + J.ChunkM));
		const FBox2D Near = Box.ExpandBy(12.0);
		TSet<int32> Seen;
		for (int32 I = FMath::FloorToInt(Near.Min.X / W.HashM); I <= FMath::FloorToInt(Near.Max.X / W.HashM); ++I)
			for (int32 Jc = FMath::FloorToInt(Near.Min.Y / W.HashM); Jc <= FMath::FloorToInt(Near.Max.Y / W.HashM); ++Jc)
				for (auto It = W.LavaSegHash29.CreateConstKeyIterator(FIntPoint(I, Jc)); It; ++It) Seen.Add((int32)(It.Value() >> 16));
		constexpr int32 Across = 5;
		for (const int32 Ri : Seen)
		{
			const FRDWildWorld::FLavaRiver29& Rv = W.LavaRivers29[Ri];
			if (!Rv.Box.ExpandBy(12.0).Intersect(Box) || Rv.P.Num() < 2) continue;
			bool bAny = false;
			// (the samples along it, every 2 m or less, on the segments near the chunk; a run broken where a segment is far)
			TArray<FVector2D> Sp; TArray<float> Sl, Sw; TArray<bool> Brk;
			for (int32 S = 0; S + 1 < Rv.P.Num(); ++S)
			{
				FBox2D Sb(ForceInit); Sb += Rv.P[S]; Sb += Rv.P[S + 1];
				if (!Sb.ExpandBy(FMath::Max(Rv.W[S], Rv.W[S + 1]) + 2.0).Intersect(Near)) { if (Brk.Num() > 0) Brk.Last() = true; continue; }
				const double Ln = FVector2D::Distance(Rv.P[S], Rv.P[S + 1]);
				const int32 N = FMath::Max(1, FMath::CeilToInt(Ln / 2.0));
				for (int32 K = 0; K <= N; ++K)
				{
					if (K == 0 && Sp.Num() > 0 && !Brk.Last()) continue;          // (the shared point once)
					const double F = (double)K / N;
					Sp.Add(FMath::Lerp(Rv.P[S], Rv.P[S + 1], F)); Sl.Add(FMath::Lerp(Rv.L[S], Rv.L[S + 1], (float)F)); Sw.Add(FMath::Lerp(Rv.W[S], Rv.W[S + 1], (float)F)); Brk.Add(false);
				}
			}
			if (Sp.Num() < 2) continue;
			// (each sample's five vertices, its alpha the river's share at its middle)
			TArray<int32> Base; Base.SetNumUninitialized(Sp.Num());
			TArray<float> Al; Al.SetNumUninitialized(Sp.Num());
			for (int32 K = 0; K < Sp.Num(); ++K)
			{
				const FVector2D Dv = (Sp[FMath::Min(K + 1, Sp.Num() - 1)] - Sp[FMath::Max(K - 1, 0)]).GetSafeNormal();
				const FVector2D Nv(-Dv.Y, Dv.X);
				FRDWSample S; W.Sample(Sp[K].X, Sp[K].Y, S, false);
				Al[K] = FMath::Clamp(S.LavaRiver29, 0.f, 1.f);
				const float HalfR = Sw[K] * 0.5f + 0.3f;
				Base[K] = J.V.Num();
				for (int32 U = 0; U < Across; ++U)
				{
					const float Uf = -1.f + 2.f * U / (Across - 1);
					const FVector2D Pw = Sp[K] + Nv * (Uf * HalfR);
					const double Lx = (Pw.X - J.X0) * 100.0, Ly = (Pw.Y - J.Y0) * 100.0;
					J.V.Add(FVector(Lx, Ly, RDL29lDrawnZ(J, Lx, Ly) + RDL29lLiftCm));
					J.Nr.Add(FVector::UpVector);
					J.UV.Add(FVector2D(0.5f + 0.5f * Uf, Sl[K] / 6.f));
					J.Col.Add(FColor(255, 255, 255, (uint8)FMath::Clamp(FMath::RoundToInt(Al[K] * 255.f), 0, 255)));
					J.Tan.Add(FProcMeshTangent(FVector(Dv.X, Dv.Y, 0.0), false));
				}
			}
			for (int32 K = 0; K + 1 < Sp.Num(); ++K)
			{
				if (Brk[K]) continue;
				if (Al[K] < 0.15f && Al[K + 1] < 0.15f) continue;
				if (!Box.ExpandBy(2.0).IsInside(Sp[K]) && !Box.ExpandBy(2.0).IsInside(Sp[K + 1])) continue;
				bAny = true;
				for (int32 U = 0; U + 1 < Across; ++U)
				{
					// (a, b along her left at sample K; c, d at K + 1: cross(b - a, c - a) down from above, the engine's front)
					const int32 A = Base[K] + U, B = Base[K] + U + 1, C = Base[K + 1] + U, D = Base[K + 1] + U + 1;
					J.T.Add(A); J.T.Add(B); J.T.Add(C);
					J.T.Add(B); J.T.Add(D); J.T.Add(C);
				}
			}
			if (bAny) ++J.Rivers;
		}
		for (const FVector& V : J.V) if (V.ContainsNaN() || FMath::Abs(V.Z) > 1e8) ++J.Bad;
		J.Ms = (FPlatformTime::Seconds() - T0) * 1000.0;
	}

	uint64 RDL29lChunkKey(const ARDWildChunk* C)
	{
		const FProcMeshSection* S = C && C->Ground ? C->Ground->GetProcMeshSection(0) : nullptr;
		uint64 K = (uint64)(uint32)C->Ticket16;
		K = K * 1000003ull ^ (uint64)(uint32)C->DrawEvery16;
		K = K * 1000003ull ^ (uint64)(S ? S->ProcVertexBuffer.Num() : 0);
		K = K * 1000003ull ^ (uint64)(UPTRINT)(S ? S->ProcVertexBuffer.GetData() : nullptr);
		return K == 0 ? 1 : K;
	}
}

void ARDDungeonGenerator::ReleaseWildLava29()
{
	ReleaseWildLavaLook31();          // (the list of 2026-12-24, PR 4: the look's surfaces go wherever these do)
	if (WildLavaRt29.IsValid())
	{
		FRDLavaRt29& R = *WildLavaRt29;
		for (auto& Kv : R.Recs)
			if (UProceduralMeshComponent* P = Kv.Value.Comp.Get()) { P->ClearAllMeshSections(); P->SetVisibility(false); R.Free.Add(P); }
		R.Recs.Reset();
		R.LightsOn = 0;
	}
	for (UPointLightComponent* Lt : WildLavaLights29) if (Lt && Lt->IsVisible()) Lt->SetVisibility(false);
}

void ARDDungeonGenerator::TickWildLava29(float Dt, const FVector2D& Her)
{
	if (!WildLavaRt29.IsValid()) WildLavaRt29 = MakeShared<FRDLavaRt29, ESPMode::ThreadSafe>();
	FRDLavaRt29& R = *WildLavaRt29;
	// (off inside a town's walls, as the decals (PR #290's review: the lights and ribbons stayed on wherever the wilds stopped ticking; they are
	// also released by WildDropAll and with no pawn, RDWildGame.cpp))
	const bool bOn = CVarRDLava29.GetValueOnGameThread() != 0 && !bInTownWalls && Wild.IsValid() && Wild->bReady && Wild->bLava29 && (Wild->LavaRivers29.Num() > 0 || Wild->LavaPools29.Num() > 0);
	auto Release = [&R](FRDLavaRt29::FRec& Rc)
	{
		if (UProceduralMeshComponent* P = Rc.Comp.Get()) { P->ClearAllMeshSections(); P->SetVisibility(false); R.Free.Add(P); }
		Rc.Comp = nullptr; Rc.Tris = 0;
	};
	// ---- the built ribbons laid: one a tick
	{
		TSharedPtr<FRDLavaRt29::FJob, ESPMode::ThreadSafe> J;
		while (R.Done.Dequeue(J))
		{
			R.InFlight = FMath::Max(0, R.InFlight - 1);
			FRDLavaRt29::FRec* Rc = R.Recs.Find(J->Coord);
			if (!Rc) continue;
			Rc->bPending = false;
			if (!bOn || Rc->Want != J->Key) continue;
			{
				TObjectPtr<ARDWildChunk>* Cp = WildChunks.Find(J->Coord);
				const ARDWildChunk* Cc = Cp ? Cp->Get() : nullptr;
				if (!IsValid(Cc) || Cc->bMaking) continue;
			}
			++R.Built;
			Rc->Key = J->Key;
			if (J->Bad > 0 || !RDLaySane23(J->Org, FVector::OneVector))
			{
				++R.Refused;
				if (!R.bWarnedBad)
				{
					R.bWarnedBad = true;
					UE_LOG(LogRDList29l, Warning, TEXT("RDLAVA29 refused the ribbon of chunk (%d, %d): %d of %d vertices not finite, its place (%f, %f, %f)"),
						J->Coord.X, J->Coord.Y, J->Bad, J->V.Num(), J->Org.X, J->Org.Y, J->Org.Z);
				}
				Release(*Rc); break;
			}
			if (J->T.Num() == 0) { Release(*Rc); break; }
			UProceduralMeshComponent* P = Rc->Comp.Get();
			while (!P && R.Free.Num() > 0) P = R.Free.Pop().Get();
			if (!P)
			{
				P = RDNewProcMesh21(this);
				P->SetUsingAbsoluteLocation(true); P->SetUsingAbsoluteRotation(true); P->SetUsingAbsoluteScale(true);
				P->SetCollisionEnabled(ECollisionEnabled::NoCollision); P->SetCollisionProfileName(TEXT("NoCollision"));
				P->SetCastShadow(false); P->SetCanEverAffectNavigation(false); P->bUseAsyncCooking = true;
				P->SetMobility(EComponentMobility::Movable);
				P->RegisterComponent();
				WildLavaRibbons29.Add(P);
			}
			P->SetWorldLocationAndRotation(J->Org, FRotator::ZeroRotator);
			P->CreateMeshSection(0, J->V, J->T, J->Nr, J->UV, J->Col, J->Tan, false);
			if (UMaterialInterface* Mi = LavaFlowMaterial29 ? LavaFlowMaterial29.Get() : WildLavaMaterial.Get()) P->SetMaterial(0, Mi);
			P->SetVisibility(true);
			Rc->Comp = P; Rc->Tris = J->T.Num() / 3;
			break;
		}
	}
	if (!bOn)
	{
		if (R.Recs.Num() > 0 || R.LightsOn > 0) ReleaseWildLava29();
		R.State = 0;
		return;
	}
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	const FRDWildWorld& W = *Wild;
	// ---- the ribbons (four times a second): the records of chunks gone, made again or far let go; a job for each near chunk whose drawn
	// ground changed (two in flight at most)
	R.Timer -= Dt;
	if (R.Timer <= 0.f)
	{
		R.Timer = 0.25f;
		if (!LavaFlowMaterial29 && !WildLavaMaterial)
		{
			if (!R.bWarned) { R.bWarned = true; UE_LOG(LogRDList29l, Warning, TEXT("RDLAVA29 no LavaFlowMaterial29 nor WildLavaMaterial on the generator (978 volcano): the lava rivers' ribbons are not drawn")); }
		}
		else
		{
			// (the list of 2026-12-24, PR 4: with the look on the rivers are its surface's, no ribbon)
			const bool bLook31 = WildLavaLookOn31();
			const double Reach = bLook31 ? -1.0 : FMath::Max(50.0, (double)CVarRDLava29RibbonM.GetValueOnGameThread()), Keep = bLook31 ? -1.0 : Reach + 25.0;
			for (auto It = R.Recs.CreateIterator(); It; ++It)
			{
				TObjectPtr<ARDWildChunk>* Cp = WildChunks.Find(It->Key);
				const ARDWildChunk* C = Cp ? Cp->Get() : nullptr;
				if (!IsValid(C) || C->bMaking || WildChunkNearM16(It->Key, Her) > Keep) { Release(It->Value); It.RemoveCurrent(); }
			}
			TArray<TPair<double, ARDWildChunk*>> Want;
			for (auto& Kv : WildChunks)
			{
				ARDWildChunk* C = Kv.Value;
				if (!IsValid(C) || C->bMaking || !C->Ground) continue;
				const double D = WildChunkNearM16(Kv.Key, Her);
				if (D > (R.Recs.Contains(Kv.Key) ? Keep : Reach)) continue;
				// (only a chunk a river's hash reaches)
				const double X0 = Kv.Key.X * (double)WildChunkM, Y0 = Kv.Key.Y * (double)WildChunkM;
				bool bRiver = false;
				for (int32 I = FMath::FloorToInt((X0 - 12.0) / W.HashM); I <= FMath::FloorToInt((X0 + WildChunkM + 12.0) / W.HashM) && !bRiver; ++I)
					for (int32 Jc = FMath::FloorToInt((Y0 - 12.0) / W.HashM); Jc <= FMath::FloorToInt((Y0 + WildChunkM + 12.0) / W.HashM) && !bRiver; ++Jc)
						bRiver = W.LavaSegHash29.Contains(FIntPoint(I, Jc));
				if (!bRiver) continue;
				Want.Add(TPair<double, ARDWildChunk*>(D, C));
			}
			Want.Sort([](const TPair<double, ARDWildChunk*>& A, const TPair<double, ARDWildChunk*>& B) { return A.Key < B.Key; });
			const int32 Nv = FMath::RoundToInt(WildChunkM / WildStepM) + 1;
			for (const TPair<double, ARDWildChunk*>& Wc : Want)
			{
				ARDWildChunk* C = Wc.Value;
				FRDLavaRt29::FRec& Rc = R.Recs.FindOrAdd(C->Coord);
				const uint64 K = RDL29lChunkKey(C);
				Rc.Want = K;
				if (Rc.Key == K || Rc.bPending || R.InFlight >= 2) continue;
				const FProcMeshSection* S = C->Ground->GetProcMeshSection(0);
				if (!S) continue;
				TSharedPtr<FRDLavaRt29::FJob, ESPMode::ThreadSafe> J = MakeShared<FRDLavaRt29::FJob, ESPMode::ThreadSafe>();
				const int32 Ev = FMath::Max(1, C->DrawEvery16);
				for (int32 I = 0; I < Nv; I += Ev) J->Ix.Add(I);
				if (J->Ix.Last() != Nv - 1) J->Ix.Add(Nv - 1);
				J->M = J->Ix.Num();
				const int32 Mm = J->M * J->M;
				if (S->ProcVertexBuffer.Num() < Mm) continue;
				J->Z.SetNumUninitialized(Mm);
				for (int32 I = 0; I < Mm; ++I) J->Z[I] = (float)S->ProcVertexBuffer[I].Position.Z;
				J->Coord = C->Coord; J->Key = K;
				J->Org = C->GetActorLocation();
				J->X0 = J->Org.X / 100.0; J->Y0 = J->Org.Y / 100.0; J->ChunkM = WildChunkM; J->StCm = WildStepM * 100.0;
				Rc.bPending = true; ++R.InFlight;
				TSharedPtr<FRDWildWorld, ESPMode::ThreadSafe> Wp = Wild;
				TSharedPtr<FRDLavaRt29, ESPMode::ThreadSafe> Rt = WildLavaRt29;
				Async(EAsyncExecution::ThreadPool, [Wp, Rt, J]() { RDL29lBuildRibbon(*Wp, *J); Rt->Done.Enqueue(J); });
			}
		}
	}
	// ---- the lights (twice a second): at the nearest lava points within RDL29lLightM of her, 10 m apart at least
	R.LightTimer -= Dt;
	if (R.LightTimer <= 0.f)
	{
		R.LightTimer = 0.5f;
		const int32 Want = FMath::Clamp(CVarRDLava29Lights.GetValueOnGameThread(), 0, 16);
		TArray<TPair<double, FVector2D>> Pts;
		if (Want > 0)
		{
			const int32 I0 = FMath::FloorToInt(Her.X / W.HashM), J0 = FMath::FloorToInt(Her.Y / W.HashM);
			TSet<int32> SeenP; TSet<uint32> SeenS;
			for (int32 Di = -1; Di <= 1; ++Di)
				for (int32 Dj = -1; Dj <= 1; ++Dj)
				{
					const FIntPoint Hc(I0 + Di, J0 + Dj);
					for (auto It = W.LavaPoolHash29.CreateConstKeyIterator(Hc); It; ++It)
					{
						if (SeenP.Contains(It.Value())) continue;
						SeenP.Add(It.Value());
						const FRDWildWorld::FLavaPool29& Pl = W.LavaPools29[It.Value()];
						const double D = FVector2D::Distance(Her, Pl.C) - Pl.R;
						if (D < RDL29lLightM) Pts.Add(TPair<double, FVector2D>(FMath::Max(0.0, D), Pl.C));
					}
					for (auto It = W.LavaSegHash29.CreateConstKeyIterator(Hc); It; ++It)
					{
						if (SeenS.Contains(It.Value())) continue;
						SeenS.Add(It.Value());
						const int32 Ri = (int32)(It.Value() >> 16), Sg = (int32)(It.Value() & 0xFFFFu);
						if (!W.LavaRivers29.IsValidIndex(Ri) || !W.LavaRivers29[Ri].P.IsValidIndex(Sg + 1)) continue;
						const FRDWildWorld::FLavaRiver29& Rv = W.LavaRivers29[Ri];
						double T; const double D = RDL29lSegDist(Her, Rv.P[Sg], Rv.P[Sg + 1], T);
						if (D < RDL29lLightM) Pts.Add(TPair<double, FVector2D>(D, FMath::Lerp(Rv.P[Sg], Rv.P[Sg + 1], T)));
					}
				}
			Pts.Sort([](const TPair<double, FVector2D>& A, const TPair<double, FVector2D>& B) { return A.Key < B.Key; });
		}
		TArray<FVector2D> Pick;
		for (const TPair<double, FVector2D>& Pp : Pts)
		{
			if (Pick.Num() >= Want) break;
			bool bFar = true;
			for (const FVector2D& Q : Pick) if (FVector2D::Distance(Q, Pp.Value) < 10.0) { bFar = false; break; }
			if (bFar) Pick.Add(Pp.Value);
		}
		while (WildLavaLights29.Num() < Pick.Num())
		{
			UPointLightComponent* Lt = NewObject<UPointLightComponent>(this);
			Lt->SetMobility(EComponentMobility::Movable);
			Lt->SetUsingAbsoluteLocation(true); Lt->SetUsingAbsoluteRotation(true);
			Lt->SetCastShadows(false);
			Lt->SetIntensityUnits(ELightUnits::Candelas);
			Lt->RegisterComponent();
			WildLavaLights29.Add(Lt);
		}
		R.LightsOn = 0;
		for (int32 I = 0; I < WildLavaLights29.Num(); ++I)
		{
			UPointLightComponent* Lt = WildLavaLights29[I];
			if (!Lt) continue;
			if (I < Pick.Num())
			{
				const FVector2D& Q = Pick[I];
				const FVector Lp(Q.X * 100.0, Q.Y * 100.0, W.ToZ(W.Height(Q.X, Q.Y)) + 120.f);
				if (!RDLaySane23(Lp, FVector::OneVector))
				{
					++R.Refused;
					if (!R.bWarnedBad) { R.bWarnedBad = true; UE_LOG(LogRDList29l, Warning, TEXT("RDLAVA29 refused a light at (%f, %f, %f) cm: not finite or out of the world"), Lp.X, Lp.Y, Lp.Z); }
					if (Lt->IsVisible()) Lt->SetVisibility(false);
					continue;
				}
				Lt->SetWorldLocation(Lp);
				Lt->SetIntensity(Lava29LightCd); Lt->SetSpecularScale(WildLavaLookOn31() ? 0.f : 1.f);          // (its own reflection was a star on the lava: w31b)
		 Lt->SetLightColor(Lava29LightColour); Lt->SetAttenuationRadius(Lava29LightReachCm);
				if (!Lt->IsVisible()) Lt->SetVisibility(true);
				++R.LightsOn;
			}
			else if (Lt->IsVisible()) Lt->SetVisibility(false);
		}
	}
	// ---- the harm (four times a second)
	R.HarmTimer -= Dt;
	if (R.HarmTimer > 0.f) return;
	R.HarmTimer = 0.25f;
	const ACharacter* Ch = Cast<ACharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Ch || !PlayerCombat || PlayerCombat->IsDead()) { R.State = 0; return; }
	const FVector L = Ch->GetActorLocation();
	const float Feet = L.Z - Ch->GetSimpleCollisionHalfHeight();
	FRDWSample S; W.Sample(L.X / 100.0, L.Y / 100.0, S, false);
	const bool bByEdge34 = RDLavaHurt34() && WildLavaLookOn31();
	const bool bOnGround = Feet - W.ToZ(S.H) < 60.f && !(bByEdge34 ? bSwimming : IsRidingOrSwimming());
	int32 St = 0;
	// (the list of 2026-12-28: "the lava river, gully and pool do not hurt the character": by the edge of what is drawn, every kind)
	if (bOnGround && bByEdge34)
	{
		FRDWLavaAt31 La;
		// (a road's bed is kept out of what is drawn (RDList31c.cpp): she crosses a river on it unhurt)
		const float E = FMath::Max(RDWildLavaEdgeAt31(W, L.X / 100.0, L.Y / 100.0, &La), (S.Road - 0.05f) * 25.f);
		if (La.Kind != 0) St = E <= 0.f ? 2 : E < Lava29HeatM ? 1 : 0;
	}
	else if (bOnGround)
	{
		// (the rivers' and pools' shares alone (PR #290's review): the cones' gullies' lava sheet, which burned no one before this PR and which
		// the monsters are not kept out of, burns no one still)
		if (FMath::Max(S.LavaRiver29, S.LavaPool29) >= 0.5f) St = 2;
		else
		{
			const bool bVolcanic = (W.Biomes.IsValidIndex(S.Biome) && RDL29lVolcanic((int32)W.Biomes[S.Biome].Shape)) || (W.Biomes.IsValidIndex(S.Biome2) && RDL29lVolcanic((int32)W.Biomes[S.Biome2].Shape));
			if (bVolcanic || S.LavaRiver29 > 0.f || S.LavaPool29 > 0.f)
				for (int32 K = 0; K < 8 && St == 0; ++K)
				{
					const double A = K * PI / 4.0;
					FRDWSample Q; W.Sample(L.X / 100.0 + FMath::Cos(A) * Lava29HeatM, L.Y / 100.0 + FMath::Sin(A) * Lava29HeatM, Q, false);
					if (FMath::Max(Q.LavaRiver29, Q.LavaPool29) >= 0.5f) St = 1;
				}
		}
	}
	R.State = St;
	if (St == 0)
	{
		// (an entry is one when she has been out of it 2 s)
		if (R.bEntered && Now - R.LastInAt > 2.f) R.bEntered = false;
		return;
	}
	R.LastInAt = Now;
	if (!R.bEntered) { R.bEntered = true; ++R.Entries; R.NextHurtAt = 0.f; }
	if (Now < R.NextHurtAt) return;
	R.NextHurtAt = Now + 1.f;
	// (the package's quiet walk spares her, as the cold, the heat and the lightning do)
	if (WildTest.AggroWas >= 0.f) { ++R.Spared; return; }
	// (a scenery heat hazard that has her burns alone: no second set)
	for (const FSceneryHazard& Hz : WildSceneryHazards)
		if (Hz.Kind == FName(TEXT("heat")) && Hz.Chunk.IsValid() && FVector::Dist2D(Hz.At, L) < Hz.R && FMath::Abs(Feet - Hz.At.Z) < 250.f) { ++R.ScenOnly; return; }
	const int32 Tier = FMath::Clamp(W.TierAt(L.X / 100.0, L.Y / 100.0), 1, 30);
	const TArray<float>& Tab = St == 2 ? Lava29BurnShare : Lava29HeatShare;
	const float Share = Tab.Num() > 0 ? FMath::Max(0.f, Tab[FMath::Clamp((Tier - 1) / 5, 0, Tab.Num() - 1)]) : 0.f;
	if (Share <= 0.f) return;
	const float H0 = PlayerCombat->GetHealth();
	{
		FRDHitTypeScope29 Ts(HitType29, ERDDamageType::Fire);
		const ERDDamageType Ty = HitTypeOn29(nullptr);
		PlayerCombat->IncomingType29 = Ty; PlayerCombat->LastHitType29 = Ty;
		if (Ty != ERDDamageType::None) ++PlayerCombat->TypedHits29;
		NoteHitType29(TEXT("her"), Ty, PlayerCombat->GetMaxHealth() * Share);
		R.LastType = Ty;
		PlayerCombat->HurtByTrap(Share, 0.f, 0.f, St == 2 ? FString(TEXT("The lava burns you")) : FString(TEXT("The heat off the lava scorches you")), ERDDamageType::Fire);
	}
	R.LastHp = H0 - PlayerCombat->GetHealth(); R.LastShare = Share;
	if (St == 2) ++R.Burns; else ++R.Heats;
	UE_LOG(LogRDList29l, Log, TEXT("RDLAVA29 %s tier %d share %.3f hp %.1f type %s"), St == 2 ? TEXT("burn") : TEXT("heat"), Tier, Share, R.LastHp, RDDamageTypeName(R.LastType));
}

// ================================================================================================ the monsters
bool ARDDungeonGenerator::LavaAtCm29(const FVector& At, float MarginCm) const
{
	if (CVarRDLava29.GetValueOnGameThread() == 0 || !Wild.IsValid() || !Wild->bReady || !Wild->bLava29) return false;
	return Wild->LavaAt29(At.X / 100.0, At.Y / 100.0, MarginCm / 100.f);
}

bool ARDDungeonGenerator::LavaClearCm29(FVector& At, float MarginCm) const
{
	// (a wild monster's spot (PR #290's review): out of a river or pool to the nearest dry ground (its X and Y moved; its height is the caller's
	// to find again); false: none within 30 m, not laid)
	if (!LavaAtCm29(At, MarginCm)) return true;
	FVector2D OutAt29;
	if (!RDL29lWayOut(*Wild, FVector2D(At.X / 100.0, At.Y / 100.0), MarginCm / 100.f, OutAt29)) return false;
	At.X = OutAt29.X * 100.0; At.Y = OutAt29.Y * 100.0;
	return true;
}

FVector ARDDungeonGenerator::LavaSteer29(ARDMonster* M, const FVector& L, const FVector& Dir) const
{
	if (!M || Dir.IsNearlyZero() || CVarRDLava29.GetValueOnGameThread() == 0 || !Wild.IsValid() || !Wild->bReady || !Wild->bLava29) return Dir;
	const FRDWildWorld& W = *Wild;
	if (W.LavaRivers29.Num() == 0 && W.LavaPools29.Num() == 0) return Dir;
	// (standing in a river or pool already (pushed in, laid there before this): out of it the nearest way. Every way ahead is lava there, and
	// it walked backwards the way it came (PR #290's review))
	if (W.LavaAt29(L.X / 100.0, L.Y / 100.0, 0.f))
	{
		const FVector2D Here29(L.X / 100.0, L.Y / 100.0);
		FVector2D OutAt29;
		if (RDL29lWayOut(W, Here29, 0.8f, OutAt29))
		{
			const FVector2D Wy = (OutAt29 - Here29).GetSafeNormal();
			if (!Wy.IsNearlyZero()) { ++M->LavaOuts29; return FVector(Wy.X, Wy.Y, 0.0); }
		}
	}
	auto Bad = [&W, &L](const FVector& D2)
	{
		const FVector A = L + D2 * 150.f, B = L + D2 * 70.f;
		return W.LavaAt29(A.X / 100.0, A.Y / 100.0, 0.8f) || W.LavaAt29(B.X / 100.0, B.Y / 100.0, 0.8f);
	};
	if (!Bad(Dir))
	{
		if (M->LavaSide29 != 0 && !W.LavaAt29(L.X / 100.0, L.Y / 100.0, 4.f)) M->LavaSide29 = 0;
		return Dir;
	}
	// (the side it last took first, all the way round to 105 degrees, then the other; its first side from its own address)
	const int32 First = M->LavaSide29 != 0 ? M->LavaSide29 : ((((UPTRINT)M >> 4) & 1) ? 1 : -1);
	for (int32 Sg = 0; Sg < 2; ++Sg)
	{
		const int32 Sd = Sg == 0 ? First : -First;
		for (int32 K = 1; K <= 7; ++K)
		{
			const FVector D2 = Dir.RotateAngleAxis(15.f * K * Sd, FVector::UpVector);
			if (!Bad(D2)) { M->LavaSide29 = Sd; ++M->LavaTurns29; return D2; }
		}
	}
	// (lava all round ahead: back the way it came)
	++M->LavaTurns29;
	return FVector(-Dir.X, -Dir.Y, Dir.Z);
}

// ================================================================================================ the tests' hooks
FString ARDDungeonGenerator::GetLava29At(float Xm, float Ym) const
{
	if (!Wild.IsValid() || !Wild->bReady) return TEXT("none");
	FRDWSample S; Wild->Sample(Xm, Ym, S, false);
	const bool bIn = Wild->bLava29 && Wild->LavaAt29(Xm, Ym, 0.f);
	return FString::Printf(TEXT("%.3f|%.3f|%.3f|%.3f|%.1f|%d"), S.Lava, S.LavaRiver29, S.LavaPool29, S.Sheet29(), Wild->ToZ(Wild->Height(Xm, Ym)), bIn ? 1 : 0);
}

FString ARDDungeonGenerator::GetLava29Lines(float Xm, float Ym, float Rm) const
{
	const int32 Sw = CVarRDLava29.GetValueOnGameThread();
	if (!Wild.IsValid() || !Wild->bReady) return FString::Printf(TEXT("%d|0|0|0|0|0|0|0|0|0|0|none|0|0|0|None|0|0|0|0|none|not ready"), Sw);
	const FRDWildWorld& W = *Wild;
	const FVector2D P(Xm, Ym);
	double RiverM = 0.0, PoolA = 0.0; int32 PoolsN = 0, RiversN = 0;
	for (const FRDWildWorld::FLavaRiver29& Rv : W.LavaRivers29)
	{
		if (!Rv.Box.ExpandBy(Rm).IsInside(P)) continue;
		bool bNear = false;
		for (int32 S = 0; S + 1 < Rv.P.Num(); ++S)
		{
			const double Ln = FVector2D::Distance(Rv.P[S], Rv.P[S + 1]);
			const int32 N = FMath::Max(1, FMath::CeilToInt(Ln / 2.0));
			for (int32 K = 0; K < N; ++K)
				if (FVector2D::Distance(P, FMath::Lerp(Rv.P[S], Rv.P[S + 1], (double)K / N)) <= Rm) { RiverM += Ln / N; bNear = true; }
		}
		if (bNear) ++RiversN;
	}
	for (const FRDWildWorld::FLavaPool29& Pl : W.LavaPools29)
		if (FVector2D::Distance(P, Pl.C) <= Rm) { ++PoolsN; PoolA += PI * Pl.R * Pl.R; }
	int32 Shown = 0, Tris = 0, Lights = 0, St = 0, Ent = 0, Burns = 0, Heats = 0, Spared = 0;
	float LastHp = 0.f, LastShare = 0.f; ERDDamageType Ty = ERDDamageType::None;
	if (WildLavaRt29.IsValid())
	{
		const FRDLavaRt29& R = *WildLavaRt29;
		for (const auto& Kv : R.Recs) if (Kv.Value.Comp.IsValid() && Kv.Value.Tris > 0) { ++Shown; Tris += Kv.Value.Tris; }
		Lights = R.LightsOn; St = R.State; Ent = R.Entries; Burns = R.Burns; Heats = R.Heats; Spared = R.Spared + R.ScenOnly;
		LastHp = R.LastHp; LastShare = R.LastShare; Ty = R.LastType;
	}
	int32 Turns = 0;
	if (UWorld* Wo = GetWorld())
	{
		TArray<AActor*> Ms; UGameplayStatics::GetAllActorsOfClass(Wo, ARDMonster::StaticClass(), Ms);
		for (AActor* A : Ms) if (const ARDMonster* Mo = Cast<ARDMonster>(A)) Turns += Mo->LavaTurns29;
	}
	static const TCHAR* const States[3] = { TEXT("out"), TEXT("near"), TEXT("in") };
	const UMaterialInterface* Fm = LavaFlowMaterial29 ? LavaFlowMaterial29.Get() : nullptr;
	return FString::Printf(TEXT("%d|%d|%d|%d|%.1f|%.1f|%d|%d|%d|%d|%d|%s|%d|%.2f|%.4f|%s|%d|%d|%d|%d|%s|%s"), Sw, W.bLava29 ? 1 : 0, W.LavaRivers29.Num(), W.LavaPools29.Num(),
		RiverM, PoolA, PoolsN, RiversN, Shown, Tris, Lights, States[FMath::Clamp(St, 0, 2)], Ent, LastHp, LastShare, RDDamageTypeName(Ty), Burns, Heats, Spared, Turns,
		Fm ? *Fm->GetPathName() : TEXT("none"), *W.LavaStats29);
}

FString ARDDungeonGenerator::GetLava29Pools(float Xm, float Ym, float MaxKm, int32 N) const
{
	if (!Wild.IsValid() || !Wild->bReady) return TEXT("0");
	const FRDWildWorld& W = *Wild;
	const FVector2D P(Xm, Ym);
	TArray<TPair<double, int32>> Near;
	for (int32 I = 0; I < W.LavaPools29.Num(); ++I)
	{
		const double D = FVector2D::Distance(P, W.LavaPools29[I].C);
		if (D <= MaxKm * 1000.0) Near.Add(TPair<double, int32>(D, I));
	}
	Near.Sort([](const TPair<double, int32>& A, const TPair<double, int32>& B) { return A.Key < B.Key; });
	FString Out = FString::Printf(TEXT("%d"), Near.Num());
	for (int32 K = 0; K < Near.Num() && K < FMath::Max(N, 0); ++K)
	{
		const FRDWildWorld::FLavaPool29& Pl = W.LavaPools29[Near[K].Value];
		Out += FString::Printf(TEXT(";%.2f|%.2f|%.2f|%.2f|%d"), Pl.C.X, Pl.C.Y, Pl.R, Pl.Level, Near[K].Value);
	}
	return Out;
}

FString ARDDungeonGenerator::FindLava29(float Xm, float Ym, float MaxKm) const
{
	if (!Wild.IsValid() || !Wild->bReady) return TEXT("none|world not ready");
	const FRDWildWorld& W = *Wild;
	if (!W.bLava29) return TEXT("none|the world was made with rd.Lava29 0");
	const FVector2D P(Xm, Ym);
	const double Max = MaxKm * 1000.0;
	// (candidates: each pool's middle, each river's points every 20 m past its first 30 m; the nearest 200)
	struct FCand { double D; bool bPool; int32 I; FVector2D At; FVector2D Along; float Half; };
	TArray<FCand> Cs;
	for (int32 I = 0; I < W.LavaPools29.Num(); ++I)
	{
		const double D = FVector2D::Distance(P, W.LavaPools29[I].C);
		if (D <= Max) Cs.Add({ D, true, I, W.LavaPools29[I].C, FVector2D(1.0, 0.0), W.LavaPools29[I].R });
	}
	for (int32 I = 0; I < W.LavaRivers29.Num(); ++I)
	{
		const FRDWildWorld::FLavaRiver29& Rv = W.LavaRivers29[I];
		if (FVector2D::Distance(P, Rv.Box.GetCenter()) > Max + Rv.Box.GetExtent().Size()) continue;
		float Next = 30.f;
		for (int32 S = 0; S + 1 < Rv.P.Num(); ++S)
		{
			if (Rv.L[S + 1] < Next) continue;
			const float F = FMath::Clamp((Next - Rv.L[S]) / FMath::Max(Rv.L[S + 1] - Rv.L[S], 0.01f), 0.f, 1.f);
			const FVector2D At = FMath::Lerp(Rv.P[S], Rv.P[S + 1], (double)F);
			Next += 20.f;
			if (Rv.L.Last() - Rv.L[S] < 15.f) break;
			const double D = FVector2D::Distance(P, At);
			if (D <= Max) Cs.Add({ D, false, I, At, (Rv.P[S + 1] - Rv.P[S]).GetSafeNormal(), 0.5f * FMath::Lerp(Rv.W[S], Rv.W[S + 1], F) });
		}
	}
	if (Cs.Num() == 0) return FString::Printf(TEXT("none|no lava within %.0f km (%s)"), MaxKm, *W.LavaStats29);
	Cs.Sort([](const FCand& A, const FCand& B) { return A.D < B.D; });
	auto Dry = [&W](const FVector2D& Q) -> bool
	{
		FRDWSample S; W.Sample(Q.X, Q.Y, S, false);
		if (S.WaterKind != 0 || S.Lava > 0.05f || S.Road > 0.3f) return false;
		const float H = W.Height(Q.X, Q.Y);
		for (int32 K = 0; K < 4; ++K)
		{
			const double A = K * PI / 2.0;
			if (FMath::Abs(W.Height(Q.X + FMath::Cos(A) * 2.0, Q.Y + FMath::Sin(A) * 2.0) - H) > 0.5f) return false;          // (14 degrees)
		}
		return true;
	};
	int32 Tried = 0;
	for (const FCand& C : Cs)
	{
		if (++Tried > 200) break;
		// (the ways out of it to stand: round a pool, either side of a river)
		TArray<FVector2D> Ways;
		if (C.bPool) for (int32 K = 0; K < 12; ++K) Ways.Add(FVector2D(FMath::Cos(K * PI / 6.0), FMath::Sin(K * PI / 6.0)));
		else { Ways.Add(FVector2D(-C.Along.Y, C.Along.X)); Ways.Add(FVector2D(C.Along.Y, -C.Along.X)); }
		for (const FVector2D& Wy : Ways)
			for (const float Off : { 4.f, 7.f, 10.f, 12.f })
			{
				const FVector2D Stand = C.At + Wy * (C.Half * (C.bPool ? 1.15f : 1.f) + Off);
				if (!Dry(Stand)) continue;
				const FVector2D Beyond = C.At - Wy * (C.Half * (C.bPool ? 1.15f : 1.f) + 10.f);
				if (!Dry(Beyond)) continue;
				return FString::Printf(TEXT("ok|%s|%d|%.2f|%.2f|%.2f|%.2f|%.2f|%.2f|%.2f|%.2f|%.2f"), C.bPool ? TEXT("pool") : TEXT("river"), C.I, C.At.X, C.At.Y,
					Stand.X, Stand.Y, C.Half, C.At.X, C.At.Y, Beyond.X, Beyond.Y);
			}
	}
	return FString::Printf(TEXT("none|%d lava places within %.0f km, none with dry, gentle ground on both sides"), Cs.Num(), MaxKm);
}
