// The list of 2026-12-14 (docs/improvements28.txt, its plan docs/improvements28_plan.md), PR 4: the world's one change.
//   - The jungles: a biome appended to the table (SourceArt/wilderness/biomes.json, 887 data), taking the hot band's wettest warm cells
//     (AssignBiomes in RDWildWorld.cpp: T over 0.72, M over 0.55 and under the wetlands' 0.78; none in Brokenspire's 3 x 3), a Protos entry
//     so every world has one, their streams (MakeRivers' sources after every other), their lakes as the meadows' were (MakeLakes),
//     wild ground for the places (PlacesIn), the rain and storms 1.6 times as often (RDSky.cpp's WeatherWeights).
//   - The relief by region (FRDWildBiome's SwaleM, ReliefFlat, LocalFlat, DrainM, DrainLenM, DrainW; the defaults are the land as it
//     was): the meadows softer, the savannahs flatter and gently rolling with shallow drainage lines. The swales and drainage lines
//     are one function here (SwaleDrain28), added by LandHeight (walked) and Sample (drawn) alike; the flattening in LandRelief.
//   - The save's WorldVersion 7 (RDSave.h): an older save loads as list 14's did (DropOldWorld: at Brokenspire, with what she carries).
#include "RD/RDWild.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSave.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	FORCEINLINE float RDL28wSmooth(float A, float B, float X) { const float T = FMath::Clamp((X - A) / (B - A), 0.f, 1.f); return T * T * (3.f - 2.f * T); }
}

float FRDWildWorld::SwaleDrain28(int32 B, double X, double Y) const
{
	if (!Biomes.IsValidIndex(B)) return 0.f;
	const FRDWildBiome& Bi = Biomes[B];
	float H = 0.f;
	// (the swales: low rises Swale metres high, SwaleM apart (420 before: the same noise, the same numbers, for every region that
	// leaves it))
	if (Bi.Swale > 0.f) H += Bi.Swale * Fbm(X, Y, 1.0 / FMath::Max(50.0, (double)Bi.SwaleM), 2, Seed + 141u);
	// (the drainage lines: the zero lines of a noise warped by another (so they wander, DrainLenM apart), a shallow trough DrainW of the
	// noise wide (about 30 m at 1100 m apart) with a soft bed, broken by a third noise into stretches of a few kilometres)
	if (Bi.DrainM > 0.f)
	{
		const double L = FMath::Max(100.0, (double)Bi.DrainLenM);
		const double Wx = X + 0.35 * L * Fbm(X, Y, 1.0 / (2.2 * L), 2, Seed + 145u), Wy = Y + 0.35 * L * Fbm(X, Y, 1.0 / (2.2 * L), 2, Seed + 146u);
		const float Ln = FMath::Abs(Perlin(Wx / L, Wy / L, Seed + 147u));
		const float Prof = 1.f - RDL28wSmooth(0.f, FMath::Max(0.01f, Bi.DrainW), Ln);
		if (Prof > 0.f) H -= Bi.DrainM * Prof * RDL28wSmooth(-0.35f, 0.f, Fbm(X, Y, 1.0 / (3.0 * L), 2, Seed + 148u));
	}
	return H;
}

float FRDWildWorld::DrainDepth28(double X, double Y) const
{
	int32 Bi[4]; float W[4]; FVector2D Si[4];
	const int32 N = Blend(X, Y, Bi, W, Si);
	float D = 0.f;
	for (int32 Q = 0; Q < N; ++Q)
		if (Biomes.IsValidIndex(Bi[Q]) && Biomes[Bi[Q]].DrainM > 0.f)
		{
			// (the drainage line's part alone: the whole less the swales')
			const FRDWildBiome& B = Biomes[Bi[Q]];
			const float Sw = B.Swale > 0.f ? B.Swale * Fbm(X, Y, 1.0 / FMath::Max(50.0, (double)B.SwaleM), 2, Seed + 141u) : 0.f;
			D += W[Q] * (Sw - SwaleDrain28(Bi[Q], X, Y));
		}
	return D;
}

// ------------------------------------------------------------------------------------------------ the tests' reads (888 world28)
int32 ARDDungeonGenerator::GetWorldVersion28() const { return WildWorldVersion29(); }          // (the list of 2026-12-17, PR 11's review: 7 for a world made without the marshes' pools)

int32 ARDDungeonGenerator::GetSlotWorldVersion28(const FString& Slot) const
{
	if (!UGameplayStatics::DoesSaveGameExist(Slot, 0)) return -1;
	const URDSaveGame* Sv = Cast<URDSaveGame>(UGameplayStatics::LoadGameFromSlot(Slot, 0));
	return Sv ? Sv->WorldVer : -1;
}

TArray<FString> ARDDungeonGenerator::GetBiomeCells28() const
{
	TArray<FString> Out;
	if (!Wild.IsValid() || !IsWildReady()) return Out;
	const FRDWildWorld& W = *Wild;
	FVector2D Home = FVector2D::ZeroVector;
	for (const FRDWildTown& T : W.Towns) if (T.Style == 0) { Home = T.Site; break; }
	TArray<int32> Count; Count.SetNumZeroed(W.Biomes.Num());
	TArray<double> Near; Near.Init(1e12, W.Biomes.Num());
	TArray<FVector2D> NearAt; NearAt.Init(FVector2D::ZeroVector, W.Biomes.Num());
	int32 Land = 0;
	for (int32 K = 0; K < W.CellBiome.Num(); ++K)
	{
		const FVector2D& S = W.CellSite[K];
		if (W.Continent(S.X, S.Y) < 0.f) continue;
		++Land;
		const int32 B = W.CellBiome[K];
		if (!Count.IsValidIndex(B)) continue;
		++Count[B];
		const double D = FVector2D::Distance(S, Home);
		if (D < Near[B]) { Near[B] = D; NearAt[B] = S; }
	}
	for (int32 B = 0; B < W.Biomes.Num(); ++B)
		Out.Add(FString::Printf(TEXT("%s|%d|%.4f|%.0f|%.0f|%.1f"), *W.Biomes[B].Name, Count[B], Land > 0 ? (float)Count[B] / Land : 0.f, NearAt[B].X, NearAt[B].Y, Count[B] > 0 ? Near[B] / 1000.0 : -1.0));
	// (Brokenspire's cell and every jungle cell, "home|<i>|<j>" and "jungle|<i>|<j>|<site x m>|<y m>": none may be its neighbour)
	Out.Add(FString::Printf(TEXT("home|%d|%d"), (int32)FMath::FloorToInt((Home.X - W.Xs) / W.CellM), (int32)FMath::FloorToInt((Home.Y - W.Yw) / W.CellM)));
	if (const int32* Jb = W.BiomeIndex.Find(TEXT("jungles")))
		for (int32 K = 0; K < W.CellBiome.Num(); ++K)
			if (W.CellBiome[K] == *Jb) Out.Add(FString::Printf(TEXT("jungle|%d|%d|%.0f|%.0f"), K / W.CellsY, K % W.CellsY, W.CellSite[K].X, W.CellSite[K].Y));
	// (the weather's weights where she stands, with the jungles' rule as the sky has it now)
	float Wt[NumRotationWeathers]; WeatherWeights(SkyDryLand, SkyWhiteLand, SkyDustLand, SkyMoorLand, Wt);
	FString S = FString::Printf(TEXT("weights|wet %d"), SkyWetLand28 ? 1 : 0);
	for (int32 K = 0; K < NumRotationWeathers; ++K) S += FString::Printf(TEXT("|%.2f"), Wt[K]);
	Out.Add(S);
	return Out;
}
