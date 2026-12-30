// The wilderness's ground measured without a game or a GPU: see RDWildProbe.h.
#include "RD/RDWildProbe.h"
#include "RD/RDWild.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWildChunkData.h"
#include "RD/RDList34h.h"
#include "Engine/World.h"
#include "Engine/Level.h"
#include "UObject/Package.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/Parse.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Async/ParallelFor.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDWildProbe, Log, All);

URDWildProbeCommandlet::URDWildProbeCommandlet()
{
	IsClient = false; IsEditor = true; IsServer = false; LogToConsole = true;
}

namespace
{
	template <typename T> bool RDProbeWrite(const FString& Path, const TArray<T>& A)
	{
		return FFileHelper::SaveArrayToFile(TArrayView<const uint8>((const uint8*)A.GetData(), A.Num() * sizeof(T)), *Path);
	}
}

int32 URDWildProbeCommandlet::Main(const FString& Params)
{
	uint32 Seed = 0; double X = 0.0, Y = 0.0, Half = 2000.0, Step = 4.0;
	FString Out, Points, Map = TEXT("/Game/RandomDungeon/Maps/brokenspire");
	FParse::Value(*Params, TEXT("Seed="), Seed);
	FParse::Value(*Params, TEXT("X="), X); FParse::Value(*Params, TEXT("Y="), Y);
	FParse::Value(*Params, TEXT("Half="), Half); FParse::Value(*Params, TEXT("Step="), Step);
	FParse::Value(*Params, TEXT("Out="), Out); FParse::Value(*Params, TEXT("Points="), Points, false); FParse::Value(*Params, TEXT("Map="), Map);
	if (Out.IsEmpty() || Step <= 0.0) { UE_LOG(LogRDWildProbe, Error, TEXT("RDWILDPROBE needs -Out=<dir> and a Step over 0")); return 1; }
	IFileManager::Get().MakeDirectory(*Out, true);

	// (the level's biome table, as the game's generator has it)
	UPackage* Pkg = LoadPackage(nullptr, *Map, LOAD_None);
	UWorld* World = Pkg ? UWorld::FindWorldInPackage(Pkg) : nullptr;
	ARDDungeonGenerator* Gen = nullptr;
	if (World && World->PersistentLevel)
		for (AActor* A : World->PersistentLevel->Actors) if (ARDDungeonGenerator* G = Cast<ARDDungeonGenerator>(A)) { Gen = G; break; }
	if (!Gen || Gen->WildBiomes.Num() == 0) { UE_LOG(LogRDWildProbe, Error, TEXT("RDWILDPROBE no generator with a biome table in %s"), *Map); return 1; }
	if (Seed == 0) Seed = (uint32)(Gen->WildSeedFixed != 0 ? Gen->WildSeedFixed : Gen->StartSeed);

	FRDWildWorld W;
	W.bPortSea = Gen->bPortWaterOpen && !FParse::Param(*Params, TEXT("NoPortSea"));   // (the level's own world: the port's open sea, the list of 2026-11-11; -NoPortSea: as before it)
	W.ChannelRules = Gen->WildChannelRules;
	W.bTerraces15 = Gen->bVillageTerraces15; W.bTerraceGroundOff = FParse::Param(*Params, TEXT("NoTerraces"));          // (the list of 2026-11-20; -NoTerraces: as before it)          // (the list of 2026-11-14: the dry channels cut into the land, as the game's)
	// (the list of 2026-12-14, PR 4; -NoWorld28: the world as it was before it (WorldVersion 6), from the same level: the jungles' template
	// taken off the table's end (every rule of the PR keys on it), the meadows' and savannahs' relief and the savannahs' dry riverbeds
	// as they were, every region's new relief fields at their defaults; to diff the places and seams against)
	TArray<FRDWildBiome> Table = Gen->WildBiomes;
	if (FParse::Param(*Params, TEXT("NoWorld28")))
	{
		Table.RemoveAll([](const FRDWildBiome& B) { return B.Name == TEXT("dinosaur steppes") || B.Name == TEXT("wasteland"); });          // (the list of 2026-12-25's, after them)
		const int32 Jb = Table.IndexOfByPredicate([](const FRDWildBiome& B) { return B.Name == TEXT("jungles"); });
		if (Jb >= 0 && Jb != Table.Num() - 1) UE_LOG(LogRDWildProbe, Warning, TEXT("RDWILDPROBE the jungles are not the table's last (%d of %d): the world before is not the old one"), Jb, Table.Num());
		if (Jb >= 0) Table.RemoveAt(Jb);
		for (FRDWildBiome& B : Table)
		{
			B.SwaleM = 420.f; B.ReliefFlat = 0.f; B.LocalFlat = 0.f; B.DrainM = 0.f;
			if (B.Name == TEXT("meadows")) { B.Base = 90.f; B.Amp = 26.f; B.Swale = 0.f; }
			if (B.Name == TEXT("savannahs")) { B.Base = 220.f; B.Amp = 40.f; B.Swale = 3.f; }
		}
		for (FString& R : W.ChannelRules)
			if (R.StartsWith(TEXT("biomes=savannahs;")) && R.Contains(TEXT("name=dry riverbed"))) R = TEXT("biomes=savannahs;n=2;len=900-2200;w=14-24;d=1.4-2.4;wall=0.3;turn=9;name=dry riverbed");
		UE_LOG(LogRDWildProbe, Display, TEXT("RDWILDPROBE -NoWorld28: the world before the list of 2026-12-14's PR 4 (%d biomes)"), Table.Num());
	}
	// (the list of 2026-12-17, PR 11 (RDList29j.cpp): the marshes' pools, as rd.Marsh29's default; -NoWorld29: the world before it (WorldVersion 7))
	W.bMarsh29 = !FParse::Param(*Params, TEXT("NoWorld29"));
	// (the list of 2026-12-25, PR 2: the two biomes and the village kinds, as rd.Biomes32's default; -NoWorld32: the world before them (8))
	W.bBiomes32 = !FParse::Param(*Params, TEXT("NoWorld32")) && !FParse::Param(*Params, TEXT("NoWorld28")) && !FParse::Param(*Params, TEXT("NoWorld29"));
	W.bForts33 = W.bVillages33 = !FParse::Param(*Params, TEXT("NoWorld33"));          // (the list of 2026-12-26)
	W.bLava29 = !FParse::Param(*Params, TEXT("NoWorld28")) && !FParse::Param(*Params, TEXT("NoWorld29"));          // (the lava rivers and pools, as the game's world has them; the probe had left them out)
	RDWildLandmarks28Set(W, Gen->WildLandmarkBiomes, Gen->RegionLandmarkLines15);          // (the list of 2026-12-14, PR 10: the landmarks' sites the world's own)
	W.Init(Seed, Table);
	UE_LOG(LogRDWildProbe, Display, TEXT("RDWILDPROBE the world made: seed %u, %d biomes, %d towns, %d roads, %d channels, %d crossroads, %.2f s"), Seed, W.Biomes.Num(), W.Towns.Num(), W.Roads.Num(), W.Channels.Num(), W.Crossroads.Num(), W.InitSeconds);
	for (const FVector2D& Q : W.Crossroads) UE_LOG(LogRDWildProbe, Display, TEXT("RDWILDPROBE crossroads at (%.0f, %.0f)"), Q.X, Q.Y);

	// (the grid)
	const int32 N = FMath::FloorToInt(2.0 * Half / Step) + 1;
	const double X0 = X - Half, Y0 = Y - Half;
	TArray<float> H, Water, W1, Hd; TArray<uint8> B, B2, Col, Fk, Crop;
	H.SetNumZeroed(N * N); Water.SetNumZeroed(N * N); W1.SetNumZeroed(N * N); B.SetNumZeroed(N * N); B2.SetNumZeroed(N * N);
	// (the list of 2026-11-08b: the ground's colour as the drawn ground has it (sRGB), the farms' kind and crop there, and how far
	// the walked height (Height) is from the drawn one (Sample: the ridges are added in both))
	Col.SetNumZeroed(N * N * 3); Fk.SetNumZeroed(N * N); Crop.SetNumZeroed(N * N); Hd.SetNumZeroed(N * N);
	const bool bHeights = FParse::Param(*Params, TEXT("Heights"));
	const double T0 = FPlatformTime::Seconds();
	ParallelFor(N, [&](int32 I)
	{
		for (int32 J = 0; J < N; ++J)
		{
			FRDWSample S;
			const double Px = X0 + I * Step, Py = Y0 + J * Step;
			W.Sample(Px, Py, S, true, (float)Step);
			const int32 K = I * N + J;
			H[K] = S.H; Water[K] = S.Water; W1[K] = S.W1; B[K] = (uint8)FMath::Clamp(S.Biome, 0, 255); B2[K] = (uint8)FMath::Clamp(S.Biome2, 0, 255);
			const FColor C = S.Color.ToFColor(true);
			Col[K * 3] = C.R; Col[K * 3 + 1] = C.G; Col[K * 3 + 2] = C.B;
			Fk[K] = S.FarmKind; Crop[K] = (uint8)(S.FieldCrop + 1);
			if (bHeights) Hd[K] = W.Height(Px, Py) - S.H;
		}
	});
	UE_LOG(LogRDWildProbe, Display, TEXT("RDWILDPROBE %d x %d samples, %.1f s"), N, N, FPlatformTime::Seconds() - T0);
	bool bOk = RDProbeWrite(Out / TEXT("h.bin"), H) && RDProbeWrite(Out / TEXT("water.bin"), Water) && RDProbeWrite(Out / TEXT("w1.bin"), W1)
		&& RDProbeWrite(Out / TEXT("b.bin"), B) && RDProbeWrite(Out / TEXT("b2.bin"), B2) && RDProbeWrite(Out / TEXT("col.bin"), Col)
		&& RDProbeWrite(Out / TEXT("farm.bin"), Fk) && RDProbeWrite(Out / TEXT("crop.bin"), Crop);
	if (bHeights) bOk &= RDProbeWrite(Out / TEXT("hdiff.bin"), Hd);

	FString Info = FString::Printf(TEXT("seed|%u\nmap|%s\ngrid|%d|%.3f|%.3f|%.3f\nbaseh|%.3f\n"), Seed, *Map, N, X0, Y0, Step, W.BaseH);
	for (int32 Q = 0; Q < W.Biomes.Num(); ++Q)
		Info += FString::Printf(TEXT("biome|%d|%s|%d|%.1f|%.1f\n"), Q, *W.Biomes[Q].Name, W.Biomes[Q].Shape, W.Biomes[Q].Base, W.Biomes[Q].Amp);
	for (const FRDWildTown& T : W.Towns) Info += FString::Printf(TEXT("town|%s|%.1f|%.1f|%.2f\n"), *T.Name, T.Site.X, T.Site.Y, T.H);
	{
		TArray<FRDWildPlace> Fs; W.FarmsteadsIn(X0, Y0, X0 + 2.0 * Half, Y0 + 2.0 * Half, Fs);
		for (const FRDWildPlace& P : Fs) Info += FString::Printf(TEXT("farmstead|%d|%s|%.1f|%.1f|%.1f\n"), P.Id, *P.Name, P.At.X, P.At.Y, P.Yaw);
	}
	if (W.FarmsBiome >= 0) for (const FRDWildCrop& Cr : W.Biomes[W.FarmsBiome].Crops) Info += FString::Printf(TEXT("crop|%s|%.1f\n"), *Cr.Name, Cr.Weight);
	// (the list of 2026-11-20: the villages' pads in the window, "pad|<village>|kind|x|y|yaw|halfx|halfy|h" (metres); with -NoTerraces
	// the pads the village would have, read from the same layout, so a run without can be compared with one with)
	{
		const int32 C0x = W.PlaceCellOf(X0, Y0).X, C0y = W.PlaceCellOf(X0, Y0).Y, C1x = W.PlaceCellOf(X0 + 2.0 * Half, Y0 + 2.0 * Half).X, C1y = W.PlaceCellOf(X0 + 2.0 * Half, Y0 + 2.0 * Half).Y;
		for (int32 Ci = C0x; Ci <= C1x; ++Ci)
			for (int32 Cj = C0y; Cj <= C1y; ++Cj)
			{
				TArray<FRDWildPlace> Ps; W.PlacesIn(FIntPoint(Ci, Cj), Ps);
				for (const FRDWildPlace& P : Ps)
				{
					if (P.Kind != TEXT("village")) continue;
					TArray<FRDWPad> Pads; if (const TSharedPtr<const FRDWTerraces> Tt = W.TerracesAt(P.At.X, P.At.Y)) Pads = Tt->Pads; else W.VillageSlots(P, &Pads);
					Info += FString::Printf(TEXT("village|%d|%s|%.1f|%.1f|%d\n"), P.Id, *P.Name, P.At.X, P.At.Y, Pads.Num() - 1);
					for (const FRDWPad& Pd : Pads) Info += FString::Printf(TEXT("pad|%d|%d|%.2f|%.2f|%.2f|%.1f|%.1f|%.2f\n"), P.Id, Pd.Kind, Pd.C.X, Pd.C.Y, Pd.Yaw, Pd.Half.X, Pd.Half.Y, Pd.H != 0.f ? Pd.H : W.NaturalHeight(Pd.C.X, Pd.C.Y));
				}
			}
	}
	bOk &= FFileHelper::SaveStringToFile(Info, *(Out / TEXT("info.txt")));

	// (-Places: every place of the continent as the game makes them, cell by cell (PlacesIn: the towns, the quests' places, the
	// villages, camps, houses, spawn points, ruins, ritual sites, caves and lairs), counted by kind and listed)
	if (FParse::Param(*Params, TEXT("Places")))
	{
		TMap<FString, int32> Count; FString Txt;
		const int32 Cx = FMath::CeilToInt((W.Xn - W.Xs) / FRDWildWorld::PlaceCellM), Cy = FMath::CeilToInt((W.Ye - W.Yw) / FRDWildWorld::PlaceCellM);
		for (int32 I = 0; I < Cx; ++I)
			for (int32 J = 0; J < Cy; ++J)
			{
				TArray<FRDWildPlace> Ps; W.PlacesIn(FIntPoint(I, J), Ps);
				for (const FRDWildPlace& P : Ps)
				{
					++Count.FindOrAdd(P.Kind);
					Txt += FString::Printf(TEXT("place|%s|%s|%.1f|%.1f|%d|%s|%d\n"), *P.Kind, *P.Name, P.At.X, P.At.Y, P.Tier, *W.BiomeName(P.Biome), P.Style32);
					if (P.Style32 > 0) ++Count.FindOrAdd(FString::Printf(TEXT("village kind %d"), P.Style32));
				}
			}
		FString Head = FString::Printf(TEXT("seed|%u\ncells|%d|%d\n"), Seed, Cx, Cy);
		Count.KeySort(TLess<FString>());
		for (const TPair<FString, int32>& C : Count) { Head += FString::Printf(TEXT("count|%s|%d\n"), *C.Key, C.Value); UE_LOG(LogRDWildProbe, Display, TEXT("RDWILDPROBE places %s %d"), *C.Key, C.Value); }
		bOk &= FFileHelper::SaveStringToFile(Head + Txt, *(Out / TEXT("places.txt")));
		{ extern int32 GRDW15Refused[3]; extern int32 GRDW15SlotHist[16]; UE_LOG(LogRDWildProbe, Display, TEXT("RDWILDPROBE villages refused: road %d, square %d, slope %d"), GRDW15Refused[0], GRDW15Refused[1], GRDW15Refused[2]);
		FString Hs; for (int32 Q = 0; Q < 16; ++Q) Hs += FString::Printf(TEXT(" %d"), GRDW15SlotHist[Q]); UE_LOG(LogRDWildProbe, Display, TEXT("RDWILDPROBE slots buildable 0..15:%s"), *Hs); }
	}

	// (the list of 2026-12-14, PR 4; -Biomes28: the regions' cells by biome (count, share of the land's cells, the nearest to
	// Brokenspire), every jungle cell, and for each biome of -SlopeBiomes= (meadows,savannahs,jungles,grasslands) the walked ground's
	// slopes (Height, 4 m apart, central differences) over -SlopeSquares= (12) squares of 1 km round its cells' sites (the region's
	// middles, the cells drawn by a hash; none within 3 km of a town): a histogram by 5 degrees where the biome's weight is 0.9 or more
	// ("pure") and 0.5 or more ("dom"); with the drainage lines' depth (DrainDepth28) over the same squares. Into biomes28.txt)
	if (FParse::Param(*Params, TEXT("Biomes32")))
	{
		// (the list of 2026-12-25, PR 2: every cell before and after the two took theirs, and the roads' points, to diff with -NoWorld32)
		FString Txt32;
		for (int32 K = 0; K < W.CellBiome.Num(); ++K)
		{
			const FVector2D& S = W.CellSite[K]; float T, M; W.Climate(S.X, S.Y, T, M);
			if (W.Continent(S.X, S.Y) >= 0.f) Txt32 += FString::Printf(TEXT("cell|%d|%d|%s|%s|%.0f|%.0f|%.2f|%.2f\n"), K / W.CellsY, K % W.CellsY, *W.BiomeName(W.CellBiome[K]), *W.BiomeName(W.CellBiomeOld32[K]), S.X, S.Y, T, M);
		}
		for (const TPair<FIntPoint, int32>& P : W.StylePins32) Txt32 += FString::Printf(TEXT("pin|%d|%d|%d\n"), P.Value, P.Key.X, P.Key.Y);
		for (int32 Ri = 0; Ri < W.Roads.Num(); ++Ri) if (!W.Roads[Ri].bMinor) for (int32 Q = 0; Q < W.Roads[Ri].P.Num(); Q += 4) Txt32 += FString::Printf(TEXT("road|%d|%.0f|%.0f\n"), Ri, W.Roads[Ri].P[Q].X, W.Roads[Ri].P[Q].Y);
		for (int32 Ri = 0; Ri < W.Rivers.Num(); ++Ri) for (int32 Q = 0; Q < W.Rivers[Ri].P.Num(); Q += 8) Txt32 += FString::Printf(TEXT("river|%d|%.0f|%.0f\n"), Ri, W.Rivers[Ri].P[Q].X, W.Rivers[Ri].P[Q].Y);
		for (const FRDWildWorld::FLake& L : W.Lakes) Txt32 += FString::Printf(TEXT("lake|%.0f|%.0f|%.0f\n"), L.C.X, L.C.Y, L.R);
		bOk &= FFileHelper::SaveStringToFile(Txt32, *(Out / TEXT("world32.txt")));
	}
	if (FParse::Param(*Params, TEXT("Biomes28")))
	{
		FString Txt, SlopeList = TEXT("meadows,savannahs,jungles,grasslands");
		int32 Squares = 12; FParse::Value(*Params, TEXT("SlopeSquares="), Squares); FParse::Value(*Params, TEXT("SlopeBiomes="), SlopeList, false);
		FVector2D Home = FVector2D::ZeroVector; for (const FRDWildTown& T : W.Towns) if (T.Style == 0) { Home = T.Site; break; }
		TArray<int32> Count; Count.SetNumZeroed(W.Biomes.Num()); int32 Land = 0;
		TArray<double> Near; Near.Init(1e12, W.Biomes.Num());
		const int32* Jb = W.BiomeIndex.Find(TEXT("jungles"));
		for (int32 K = 0; K < W.CellBiome.Num(); ++K)
		{
			const FVector2D& S = W.CellSite[K];
			if (W.Continent(S.X, S.Y) < 0.f) continue;
			++Land;
			const int32 Bk = W.CellBiome[K];
			if (!Count.IsValidIndex(Bk)) continue;
			++Count[Bk]; Near[Bk] = FMath::Min(Near[Bk], FVector2D::Distance(S, Home));
			if (Jb && Bk == *Jb) Txt += FString::Printf(TEXT("jungle|%d|%d|%.0f|%.0f|%.1f\n"), K / W.CellsY, K % W.CellsY, S.X, S.Y, FVector2D::Distance(S, Home) / 1000.0);
		}
		for (int32 Bk = 0; Bk < W.Biomes.Num(); ++Bk)
		{
			Txt += FString::Printf(TEXT("cells|%s|%d|%.4f|%.1f\n"), *W.Biomes[Bk].Name, Count[Bk], Land > 0 ? (float)Count[Bk] / Land : 0.f, Count[Bk] > 0 ? Near[Bk] / 1000.0 : -1.0);
			UE_LOG(LogRDWildProbe, Display, TEXT("RDWILDPROBE cells %s %d (%.1f %% of %d land cells), nearest %.1f km from Brokenspire"), *W.Biomes[Bk].Name, Count[Bk], Land > 0 ? 100.f * Count[Bk] / Land : 0.f, Land, Count[Bk] > 0 ? Near[Bk] / 1000.0 : -1.0);
		}
		TArray<FString> Names; SlopeList.ParseIntoArray(Names, TEXT(","), true);
		for (FString& Bn : Names)
		{
			Bn.TrimStartAndEndInline();
			const int32* Bi = W.BiomeIndex.Find(Bn);
			if (!Bi) { UE_LOG(LogRDWildProbe, Display, TEXT("RDWILDPROBE slope %s: no such biome"), *Bn); continue; }
			TArray<TPair<uint32, FVector2D>> Sites;
			for (int32 K = 0; K < W.CellBiome.Num(); ++K)
			{
				if (W.CellBiome[K] != *Bi) continue;
				const FVector2D& S = W.CellSite[K];
				double Dt; W.NearestTown(S.X, S.Y, Dt);
				if (Dt < 3000.0 || W.Continent(S.X, S.Y) < 0.05f) continue;
				Sites.Add(TPair<uint32, FVector2D>(FRDWildWorld::Hash(K, 28, Seed + 2804u), S));
			}
			Sites.Sort([](const TPair<uint32, FVector2D>& A, const TPair<uint32, FVector2D>& B) { return A.Key < B.Key; });
			if (Sites.Num() > Squares) Sites.SetNum(Squares);
			const double Sq = 4.0; const int32 Ng = 251;          // (1 km at 4 m)
			TArray<int64> HistP, HistD; HistP.SetNumZeroed(8); HistD.SetNumZeroed(8);
			TArray<float> AllP; float MaxP = 0.f, MaxD = 0.f; int64 Steep = 0, NDom = 0;
			int64 DrainN = 0, DrainIn = 0; double DrainSum = 0.0; float DrainMax = 0.f;
			for (const TPair<uint32, FVector2D>& St : Sites)
			{
				const double Ox = St.Value.X - Sq * (Ng - 1) * 0.5, Oy = St.Value.Y - Sq * (Ng - 1) * 0.5;
				TArray<float> Hg, Wg, Dg; Hg.SetNumZeroed(Ng * Ng); Wg.SetNumZeroed(Ng * Ng); Dg.SetNumZeroed(Ng * Ng);
				ParallelFor(Ng, [&](int32 I)
				{
					for (int32 J = 0; J < Ng; ++J)
					{
						const double Px = Ox + I * Sq, Py = Oy + J * Sq;
						Hg[I * Ng + J] = W.Height(Px, Py);
						int32 Bb[4]; float Ww[4]; FVector2D Ss[4];
						const int32 M = W.Blend(Px, Py, Bb, Ww, Ss);
						float Wb = 0.f; for (int32 Q = 0; Q < M; ++Q) if (Bb[Q] == *Bi) Wb += Ww[Q];
						Wg[I * Ng + J] = Wb;
						Dg[I * Ng + J] = W.DrainDepth28(Px, Py);
					}
				});
				for (int32 I = 1; I + 1 < Ng; ++I)
					for (int32 J = 1; J + 1 < Ng; ++J)
					{
						const int32 K = I * Ng + J;
						const float Wb = Wg[K];
						if (Wb < 0.5f) continue;
						const float Dx = (Hg[K + Ng] - Hg[K - Ng]) / (2.f * Sq), Dy = (Hg[K + 1] - Hg[K - 1]) / (2.f * Sq);
						const float Deg = FMath::RadiansToDegrees(FMath::Atan(FMath::Sqrt(Dx * Dx + Dy * Dy)));
						const int32 Bin = FMath::Clamp(FMath::FloorToInt(Deg / 5.f), 0, 7);
						++HistD[Bin]; ++NDom; MaxD = FMath::Max(MaxD, Deg); if (Deg > 25.f) ++Steep;
						if (Wb >= 0.9f) { ++HistP[Bin]; AllP.Add(Deg); MaxP = FMath::Max(MaxP, Deg); }
						++DrainN; if (Dg[K] > 0.3f) { ++DrainIn; DrainSum += Dg[K]; } DrainMax = FMath::Max(DrainMax, Dg[K]);
					}
			}
			AllP.Sort();
			auto Pct = [&](float P) { return AllP.Num() ? AllP[FMath::Clamp((int32)(P * AllP.Num()), 0, AllP.Num() - 1)] : -1.f; };
			auto Hist = [](const TArray<int64>& H) { int64 T = 0; for (int64 X : H) T += X; FString S; for (int32 Q = 0; Q < 8; ++Q) S += FString::Printf(TEXT("|%.2f"), T > 0 ? 100.0 * H[Q] / T : 0.0); return S; };
			Txt += FString::Printf(TEXT("slope|%s|squares %d|pure %d|p50 %.1f|p90 %.1f|p99 %.1f|max %.1f%s\n"), *Bn, Sites.Num(), AllP.Num(), Pct(0.5f), Pct(0.9f), Pct(0.99f), MaxP, *Hist(HistP));
			Txt += FString::Printf(TEXT("slopedom|%s|n %lld|over25 %.3f|max %.1f%s\n"), *Bn, NDom, NDom > 0 ? 100.0 * Steep / NDom : 0.0, MaxD, *Hist(HistD));
			Txt += FString::Printf(TEXT("drain|%s|n %lld|deeper than 0.3 m %.2f %%|mean there %.2f m|max %.2f m\n"), *Bn, DrainN, DrainN > 0 ? 100.0 * DrainIn / DrainN : 0.0, DrainIn > 0 ? DrainSum / DrainIn : 0.0, DrainMax);
			UE_LOG(LogRDWildProbe, Display, TEXT("RDWILDPROBE slope %s (%d squares): pure p50 %.1f p90 %.1f p99 %.1f max %.1f deg; where it rules, %.3f %% over 25 deg (max %.1f); drainage lines deeper than 0.3 m on %.2f %% (max %.2f m)"),
				*Bn, Sites.Num(), Pct(0.5f), Pct(0.9f), Pct(0.99f), MaxP, NDom > 0 ? 100.0 * Steep / NDom : 0.0, MaxD, DrainN > 0 ? 100.0 * DrainIn / DrainN : 0.0, DrainMax);
		}
		bOk &= FFileHelper::SaveStringToFile(Txt, *(Out / TEXT("biomes28.txt")));
	}

	// (the points: what each is made of)
	if (!Points.IsEmpty())
	{
		FString Txt;
		TArray<FString> Ps; Points.ParseIntoArray(Ps, TEXT(";"));
		for (const FString& P : Ps)
		{
			FString Sx, Sy; if (!P.Split(TEXT(","), &Sx, &Sy)) continue;
			const double Px = FCString::Atod(*Sx), Py = FCString::Atod(*Sy);
			int32 Bi[4]; float Wt[4]; FVector2D Si[4];
			const int32 M = W.Blend(Px, Py, Bi, Wt, Si);
			FRDWSample S; W.Sample(Px, Py, S, true, 2.f);
			Txt += FString::Printf(TEXT("point|%.2f|%.2f|base %.3f|height %.3f|sample %.3f|natural %.3f|road %.3f|terrace %.2f|continent %.4f|regions %d"), Px, Py, W.BaseHeight(Px, Py), W.Height(Px, Py), S.H, W.NaturalHeight(Px, Py), S.Road, S.Terrace, W.Continent(Px, Py), M);
			for (int32 Q = 0; Q < M; ++Q) Txt += FString::Printf(TEXT("|%s %.4f at (%.0f, %.0f)"), *W.BiomeName(Bi[Q]), Wt[Q], Si[Q].X, Si[Q].Y);
			Txt += TEXT("\n");
		}
		bOk &= FFileHelper::SaveStringToFile(Txt, *(Out / TEXT("points.txt")));
	}
	// (the list of 2026-12-14's PR 2, -Layers28[=<biome>,<biome>...]: the scatter's rules (the level's layers28 rules on its biome table)
	// measured on a 2 km square of each biome (-Layers28Half=, 1000 m), the plants' footprints taken from their meshes as the game does,
	// into layers28.txt; PR 3: an entry with a neighbourhood rule's statistics ("neigh|" lines: the curvature, the water, the trees, the paths,
	// the least distance, the edge, each measured by the world's own functions) and the chunks made again in the reverse order ("order|"))
	if (FParse::Param(*Params, TEXT("Layers28")) || FCString::Strifind(*Params, TEXT("-Layers28=")))
	{
		FString Which = TEXT("meadows,grasslands,plains,savannahs,pine forests");
		FParse::Value(*Params, TEXT("Layers28="), Which, false);
		double Lh = 1000.0; FParse::Value(*Params, TEXT("Layers28Half="), Lh);
		TArray<FString> Want; Which.ParseIntoArray(Want, TEXT(","));
		TArray<FRDWildBiome> Bs = Table;          // (the table W was made from: -NoWorld28's world before PR 4 too)
		for (FRDWildBiome& Bm : Bs) for (FRDWildFoliage& Fo : Bm.Foliage)
			if (Fo.Mesh) { const FBoxSphereBounds Bd = Fo.Mesh->GetBounds(); Fo.Radius18 = FMath::Max(Bd.BoxExtent.X, Bd.BoxExtent.Y); Fo.Height18 = 2.f * Bd.BoxExtent.Z; }
		// (the chunks' own world: its foliage with the footprints; the ground is the same as W's)
		FRDWildWorld W28;
		W28.bPortSea = W.bPortSea; W28.ChannelRules = W.ChannelRules; W28.bTerraces15 = W.bTerraces15; W28.bTerraceGroundOff = W.bTerraceGroundOff;
		// (the places, structures and scenery as the game's StartWild gives them: their clears take plants away)
		W28.PoiKinds = Gen->WildPoiKinds; W28.PoiFill = Gen->WildPoiFill; W28.SiteKinds = Gen->WildSiteKinds; W28.SiteFill = Gen->WildSiteFill;
		W28.SceneryKinds = Gen->WildSceneryKinds; W28.SceneryFill = Gen->WildSceneryFill;
		W28.LandmarkBiomes28 = W.LandmarkBiomes28; W28.RegionLmBiomes28 = W.RegionLmBiomes28;          // (PR 10)
		W28.Init(Seed, Bs);
		FString Txt = FString::Printf(TEXT("seed|%u\nmap|%s\n"), Seed, *Map);
		const double T1 = FPlatformTime::Seconds();
		// (-Layers28Trails: B's, C's and the reverse order's chunks with PR 5's trails, as the game's are with rd.Trails28 1, and the
		// paths statistic with them; without it none, as before PR 5)
		const int32 Tr28 = FParse::Param(*Params, TEXT("Layers28Trails")) ? 1 : 0;
		Txt += FString::Printf(TEXT("trails28|%d\n"), Tr28);
		// (PR 10: -Layers28Gates=<n>, rd.Grass28 bit 1 and rd.Meadows28 bit 2: C made with those switches on and their groups)
		int32 Gt28 = 0; FParse::Value(*Params, TEXT("Layers28Gates="), Gt28);
		Txt += FString::Printf(TEXT("gates28|%d\n"), Gt28);
		const bool bFo28 = FParse::Param(*Params, TEXT("Layers28Forests"));          // (PR 11: C made with the forests' table)
		Txt += FString::Printf(TEXT("forests28|%d\n"), bFo28 ? 1 : 0);
		RDWildLayers28Probe(W28, Bs, Want, X, Y, Lh, Gen->WildChunkM, Gen->WildStepM, Txt, Tr28, (uint32)Gt28, &Gen->WildGroups28, bFo28);
		UE_LOG(LogRDWildProbe, Display, TEXT("RDWILDPROBE layers28: %d biomes, %.1f s"), Want.Num(), FPlatformTime::Seconds() - T1);
		bOk &= FFileHelper::SaveStringToFile(Txt, *(Out / TEXT("layers28.txt")));
	}
	// (the list of 2026-12-14's PR 5, -Trails28[=<biome>,<biome>...]: the trails (RDList28c.cpp) on a square of each biome (-Trails28Half=,
	// 1500 m) round its region's site nearest the point: their kinds and lengths, their share of the biome's ground, and what they cross
	// (fields, roads, water, terraces, yards: each should be 0), into trails28.txt; the world given the places, structures, scenery and
	// points of interest as the game's StartWild gives them (the trails keep off them))
	if (FParse::Param(*Params, TEXT("Trails28")) || FCString::Strifind(*Params, TEXT("-Trails28=")))
	{
		FString Which = TEXT("farms,grasslands,plains,meadows,savannahs,jungles,pine forests,boreal pine forest,taigas,temperate autumn forests,temperate aspen");
		FParse::Value(*Params, TEXT("Trails28="), Which, false);
		double Th = 1500.0; FParse::Value(*Params, TEXT("Trails28Half="), Th);
		TArray<FString> Want; Which.ParseIntoArray(Want, TEXT(","));
		FRDWildWorld W5;
		W5.bPortSea = W.bPortSea; W5.ChannelRules = W.ChannelRules; W5.bTerraces15 = W.bTerraces15; W5.bTerraceGroundOff = W.bTerraceGroundOff;
		W5.PoiKinds = Gen->WildPoiKinds; W5.PoiFill = Gen->WildPoiFill; W5.SiteKinds = Gen->WildSiteKinds; W5.SiteFill = Gen->WildSiteFill;
		W5.SceneryKinds = Gen->WildSceneryKinds; W5.SceneryFill = Gen->WildSceneryFill;
		W5.LandmarkBiomes28 = W.LandmarkBiomes28; W5.RegionLmBiomes28 = W.RegionLmBiomes28;          // (PR 10)
		W5.Init(Seed, Table);
		FString Txt = FString::Printf(TEXT("seed|%u\nmap|%s\n"), Seed, *Map);
		const double T1 = FPlatformTime::Seconds();
		RDWildTrails28Probe(W5, Want, X, Y, Th, Txt);
		UE_LOG(LogRDWildProbe, Display, TEXT("RDWILDPROBE trails28: %d biomes, %.1f s"), Want.Num(), FPlatformTime::Seconds() - T1);
		bOk &= FFileHelper::SaveStringToFile(Txt, *(Out / TEXT("trails28.txt")));
	}
	// (the list of 2026-12-14's PR 13, -Jungle28: the jungle dressed (RDList28k.cpp) on a square round a jungle point nearest the point
	// (-Jungle28Half=, 500 m): its chunks with rd.Jungle28 0 against a world of the table without the PR (each with rd.WildLayers28 0 and
	// 1: "off_is_pr4|layers0 1|layers1 1" or the switch's 0 is not PR 4's jungle), and with 1 the dressing's layers a hectare by the
	// ground's classes (near water, steep (-Jungle28Steep=, 25 degrees), the rest), into jungle28.txt; FAILED when 0 is not PR 4's)
	if (FParse::Param(*Params, TEXT("Jungle28")))
	{
		double Jh = 500.0; FParse::Value(*Params, TEXT("Jungle28Half="), Jh);
		float Steep = 25.f; FParse::Value(*Params, TEXT("Jungle28Steep="), Steep);
		TArray<FRDWildBiome> Bs = Table;
		for (FRDWildBiome& Bm : Bs) for (FRDWildFoliage& Fo : Bm.Foliage)
			if (Fo.Mesh) { const FBoxSphereBounds Bd = Fo.Mesh->GetBounds(); Fo.Radius18 = FMath::Max(Bd.BoxExtent.X, Bd.BoxExtent.Y); Fo.Height18 = 2.f * Bd.BoxExtent.Z; }
		TArray<FRDWildBiome> Bo = Bs;
		int32 Nd = 0, Ns = 0;
		RDWildJungle28OldTable(Bo, Nd, Ns);
		FRDWildWorld Wn, Wo;
		for (FRDWildWorld* Wp : { &Wn, &Wo })
		{
			Wp->bPortSea = W.bPortSea; Wp->ChannelRules = W.ChannelRules; Wp->bTerraces15 = W.bTerraces15; Wp->bTerraceGroundOff = W.bTerraceGroundOff;
			Wp->PoiKinds = Gen->WildPoiKinds; Wp->PoiFill = Gen->WildPoiFill; Wp->SiteKinds = Gen->WildSiteKinds; Wp->SiteFill = Gen->WildSiteFill;
			Wp->SceneryKinds = Gen->WildSceneryKinds; Wp->SceneryFill = Gen->WildSceneryFill;
		}
		Wn.Init(Seed, Bs);
		Wo.Init(Seed, Bo);
		FString Txt = FString::Printf(TEXT("seed|%u\nmap|%s\ntable|%d dressed|%d stand-ins\n"), Seed, *Map, Nd, Ns);
		const double T1 = FPlatformTime::Seconds();
		const bool bSame = RDWildJungle28Probe(Wn, Wo, X, Y, Jh, Gen->WildChunkM, Gen->WildStepM, Steep, Txt);
		UE_LOG(LogRDWildProbe, Display, TEXT("RDWILDPROBE jungle28: off is PR 4's %s, %.1f s"), bSame ? TEXT("yes") : TEXT("NO"), FPlatformTime::Seconds() - T1);
		bOk &= bSame;
		bOk &= FFileHelper::SaveStringToFile(Txt, *(Out / TEXT("jungle28.txt")));
	}
	// (the list of 2026-12-14's PR 12, -Savannah28: the savannahs (RDList28j.cpp) on a square of the biome (-Savannah28Half=, 600 m) round its
	// first point from (X, Y): rd.Savannah28 0 against the table without PR 12 (the same instances), 1 against 1 in the reverse order, the
	// acacias' spacing and ground, the shrubs' and rocks' distance to the trees and trails against a random scatter's, into savannah28.txt;
	// the plants' footprints and the places, structures and scenery as the game's StartWild gives them, the trails as rd.Trails28 1's)
	if (FParse::Param(*Params, TEXT("Savannah28")))
	{
		double Sh = 600.0; FParse::Value(*Params, TEXT("Savannah28Half="), Sh);
		TArray<FRDWildBiome> Bs = Table;
		for (FRDWildBiome& Bm : Bs) for (FRDWildFoliage& Fo : Bm.Foliage)
			if (Fo.Mesh) { const FBoxSphereBounds Bd = Fo.Mesh->GetBounds(); Fo.Radius18 = FMath::Max(Bd.BoxExtent.X, Bd.BoxExtent.Y); Fo.Height18 = 2.f * Bd.BoxExtent.Z; }
		const TArray<FRDWildBiome> Bs0 = RDWildSavannah28Strip(Bs);
		FRDWildWorld Ws, Ws0;
		for (FRDWildWorld* Wp : { &Ws, &Ws0 })
		{
			Wp->bPortSea = W.bPortSea; Wp->ChannelRules = W.ChannelRules; Wp->bTerraces15 = W.bTerraces15; Wp->bTerraceGroundOff = W.bTerraceGroundOff;
			Wp->PoiKinds = Gen->WildPoiKinds; Wp->PoiFill = Gen->WildPoiFill; Wp->SiteKinds = Gen->WildSiteKinds; Wp->SiteFill = Gen->WildSiteFill;
			Wp->SceneryKinds = Gen->WildSceneryKinds; Wp->SceneryFill = Gen->WildSceneryFill;
		}
		Ws.Init(Seed, Bs); Ws0.Init(Seed, Bs0);
		FString Txt = FString::Printf(TEXT("seed|%u\nmap|%s\n"), Seed, *Map);
		const double T1 = FPlatformTime::Seconds();
		bOk &= RDWildSavannah28Probe(Ws, Ws0, Bs, Bs0, X, Y, Sh, Gen->WildChunkM, Gen->WildStepM, Txt);
		UE_LOG(LogRDWildProbe, Display, TEXT("RDWILDPROBE savannah28: %.1f s"), FPlatformTime::Seconds() - T1);
		bOk &= FFileHelper::SaveStringToFile(Txt, *(Out / TEXT("savannah28.txt")));
	}
	// (the list of 2026-12-17's PR 11, -Marsh29: the marsh cells' water (RDList29j.cpp): -Marsh29Squares= squares (8) of -Marsh29Half= (150 m) round
	// each marsh biome's cells' sites, sampled every -Marsh29Step= (3 m), in the world with the pools and the world made without them (as
	// before it, WorldVersion 7: its rivers and roads too), into marsh29.txt)
	if (FParse::Param(*Params, TEXT("Marsh29")))
	{
		int32 Sq29 = 8; double Half29 = 150.0, Step29 = 3.0;
		FParse::Value(*Params, TEXT("Marsh29Squares="), Sq29); FParse::Value(*Params, TEXT("Marsh29Half="), Half29); FParse::Value(*Params, TEXT("Marsh29Step="), Step29);
		FRDWildWorld Wm, Wm0;
		for (FRDWildWorld* Wp : { &Wm, &Wm0 })
		{
			Wp->bPortSea = W.bPortSea; Wp->ChannelRules = W.ChannelRules; Wp->bTerraces15 = W.bTerraces15; Wp->bTerraceGroundOff = W.bTerraceGroundOff;
			Wp->PoiKinds = Gen->WildPoiKinds; Wp->PoiFill = Gen->WildPoiFill; Wp->SiteKinds = Gen->WildSiteKinds; Wp->SiteFill = Gen->WildSiteFill;
			Wp->SceneryKinds = Gen->WildSceneryKinds; Wp->SceneryFill = Gen->WildSceneryFill;
			RDWildLandmarks28Set(*Wp, Gen->WildLandmarkBiomes, Gen->RegionLandmarkLines15);
		}
		Wm.bMarsh29 = true; Wm0.bMarsh29 = false;
		Wm.Init(Seed, Table); Wm0.Init(Seed, Table);
		FString Txt = FString::Printf(TEXT("seed|%u\nmap|%s\n"), Seed, *Map);
		const double T1 = FPlatformTime::Seconds();
		bOk &= RDWildMarsh29Probe(Wm, Wm0, Sq29, Half29, Step29, Txt);
		UE_LOG(LogRDWildProbe, Display, TEXT("RDWILDPROBE marsh29: %.1f s"), FPlatformTime::Seconds() - T1);
		bOk &= FFileHelper::SaveStringToFile(Txt, *(Out / TEXT("marsh29.txt")));
	}
	// (the list of 2026-12-24, -Wrecks31: the shipwrecks of the world, each with its way from the port, as they are and as they were drawn before, wrecks31.txt)
	if (FParse::Param(*Params, TEXT("Wrecks31")))
	{
		FString Txt;
		for (int32 Old = 0; Old < 2; ++Old)
		{
			FRDWildWorld Wr;
			Wr.bPortSea = W.bPortSea; Wr.ChannelRules = W.ChannelRules; Wr.bTerraces15 = W.bTerraces15; Wr.bMarsh29 = W.bMarsh29;
			Wr.PoiKinds = Gen->WildPoiKinds; Wr.PoiFill = Gen->WildPoiFill; Wr.SiteKinds = Gen->WildSiteKinds; Wr.SiteFill = Gen->WildSiteFill;
			Wr.SceneryKinds = Gen->WildSceneryKinds; Wr.SceneryFill = Gen->WildSceneryFill;
			RDWildLandmarks28Set(Wr, Gen->WildLandmarkBiomes, Gen->RegionLandmarkLines15);
			if (Old) Wr.WreckCoastM31 = 0.0;
			Wr.Init(Seed, Table);
			const FRDWildTown* Port = Wr.Towns.FindByPredicate([](const FRDWildTown& T) { return T.Plan == 3; });
			TArray<double> Km; int32 All = 0; const double T31 = FPlatformTime::Seconds();
			const int32 Nx = FMath::CeilToInt((Wr.Xn - Wr.Xs) / FRDWildWorld::SiteCellM), Ny = FMath::CeilToInt((Wr.Ye - Wr.Yw) / FRDWildWorld::SiteCellM);
			TArray<TArray<FRDWildPlace>> Rows; Rows.SetNum(Nx);
			ParallelFor(Nx, [&](int32 I) { for (int32 J = 0; J < Ny; ++J) Wr.SitesIn(FIntPoint(I, J), Rows[I]); });
			for (const TArray<FRDWildPlace>& Rw : Rows)
				for (const FRDWildPlace& P : Rw)
				{
					++All;
					Txt += FString::Printf(TEXT("%s|%d|%s|%.0f|%.0f\n"), Old ? TEXT("before") : TEXT("site"), P.Id, *Wr.SiteKinds[P.Site].Name.ToString(), P.At.X, P.At.Y);
					if (Port && Wr.SiteKinds[P.Site].Name == TEXT("shipwreck")) Km.Add(FVector2D::Distance(P.At, Port->Site) / 1000.0);
				}
			Km.Sort(); FString Ks; for (const double D : Km) Ks += FString::Printf(TEXT(" %.1f"), D);
			UE_LOG(LogRDWildProbe, Display, TEXT("RDWILDPROBE wrecks31 %s: %d of %d structures, km from the port:%s (%.1f s)"), Old ? TEXT("before") : TEXT("now"), Km.Num(), All, *Ks, FPlatformTime::Seconds() - T31);
		}
		bOk &= FFileHelper::SaveStringToFile(Txt, *(Out / TEXT("wrecks31.txt")));
	}
	// (the list of 2026-12-26, PR 6, -Forts33: how many of the cells that draw a small fort or camp take the big one, by the search's numbers (its tries, how much farther
	// from the other places, how much fall), and what refused the rest's spots; forts33.txt)
	if (FParse::Param(*Params, TEXT("Forts33")))
	{
		// (a world of its own with the places' kinds, which the grid's has not)
		FRDWildWorld Wf;
		Wf.bPortSea = W.bPortSea; Wf.ChannelRules = W.ChannelRules; Wf.bTerraces15 = W.bTerraces15; Wf.bMarsh29 = W.bMarsh29; Wf.bBiomes32 = W.bBiomes32; Wf.bLava29 = W.bLava29; Wf.bForts33 = Wf.bVillages33 = true;
		Wf.PoiKinds = Gen->WildPoiKinds; Wf.PoiFill = Gen->WildPoiFill; Wf.SiteKinds = Gen->WildSiteKinds; Wf.SiteFill = Gen->WildSiteFill;
		Wf.SceneryKinds = Gen->WildSceneryKinds; Wf.SceneryFill = Gen->WildSceneryFill;
		RDWildLandmarks28Set(Wf, Gen->WildLandmarkBiomes, Gen->RegionLandmarkLines15);
		Wf.Init(Seed, Table);
		TSet<FString> Fine33; for (const FRDWildSceneryKind& K : Wf.SceneryKinds) if (!K.Big33.IsEmpty()) { Fine33.Add(K.Big33); Fine33.Add(K.Name.ToString()); }
		FString Txt; struct FTry { int32 Tries; float Clear, Rise; };
		const int32 Nx = FMath::CeilToInt((Wf.Xn - Wf.Xs) / FRDWildWorld::SceneryCellM), Ny = FMath::CeilToInt((Wf.Ye - Wf.Yw) / FRDWildWorld::SceneryCellM);
		TArray<FIntPoint> Cells;
		for (const FTry& Q : { FTry{ 160, 22.f, 1.f }, FTry{ 400, 22.f, 1.f }, FTry{ 160, 22.f, 1.4f }, FTry{ 160, 22.f, 2.f } })
		{
			Wf.BigTries33 = Q.Tries; Wf.BigClear33 = Q.Clear; Wf.BigRiseX33 = Q.Rise; Wf.BigWhy33.Init(0, 5);
			TMap<FString, int32> Num; const double T33 = FPlatformTime::Seconds(); TArray<FIntPoint> Got;
			auto One = [&](const FIntPoint& C)
			{
				TArray<FRDWildPlace> Ps; Wf.SceneryInCell(C, Ps);
				for (const FRDWildPlace& P : Ps) if (Wf.SceneryKinds.IsValidIndex(P.Scenery)) { const FString Nm = Wf.SceneryKinds[P.Scenery].Name.ToString(); if (Fine33.Contains(Nm)) { ++Num.FindOrAdd(Nm); Got.Add(C); } }
			};
			if (Cells.Num() == 0)
			{
				// (the first time every cell of the wasteland's regions; then those that drew one)
				for (int32 I = 0; I < Nx && Got.Num() < 240; ++I) for (int32 J = 0; J < Ny && Got.Num() < 240; ++J)
					if (Wf.BiomeName(Wf.BiomeAt(Wf.Xs + (I + 0.5) * FRDWildWorld::SceneryCellM, Wf.Yw + (J + 0.5) * FRDWildWorld::SceneryCellM)) == TEXT("wasteland")) One(FIntPoint(I, J));
				Cells = Got;
			}
			else for (const FIntPoint& C : Cells) One(C);
			FString L = FString::Printf(TEXT("tries %d clear %.0f rise x%.1f:"), Q.Tries, Q.Clear, Q.Rise);
			for (const TPair<FString, int32>& Nk : Num) L += FString::Printf(TEXT(" %s %d"), *Nk.Key, Nk.Value);
			L += FString::Printf(TEXT(" | refused: ground %d town %d slope %d places %d; taken %d | %d cells, %.1f s"), Wf.BigWhy33[0], Wf.BigWhy33[1], Wf.BigWhy33[2], Wf.BigWhy33[3], Wf.BigWhy33[4], Cells.Num(), FPlatformTime::Seconds() - T33);
			UE_LOG(LogRDWildProbe, Display, TEXT("RDWILDPROBE forts33 %s"), *L); Txt += L + TEXT("\n");
		}
		bOk &= FFileHelper::SaveStringToFile(Txt, *(Out / TEXT("forts33.txt")));
	}
	// (the list of 2026-12-28, PR 15, -Pools34: the dinosaur steppes' pools and lakes in each of their cells, off the places a world with all its kinds
	// has, and whether any stands on a road or runs over; pools34.txt)
	if (FParse::Param(*Params, TEXT("Pools34")))
	{
		FRDWildWorld Wp;
		Wp.bPortSea = W.bPortSea; Wp.ChannelRules = W.ChannelRules; Wp.bTerraces15 = W.bTerraces15; Wp.bMarsh29 = W.bMarsh29; Wp.bBiomes32 = W.bBiomes32; Wp.bLava29 = W.bLava29; Wp.bForts33 = Wp.bVillages33 = true;
		Wp.PoiKinds = Gen->WildPoiKinds; Wp.PoiFill = Gen->WildPoiFill; Wp.SiteKinds = Gen->WildSiteKinds; Wp.SiteFill = Gen->WildSiteFill;
		Wp.SceneryKinds = Gen->WildSceneryKinds; Wp.SceneryFill = Gen->WildSceneryFill;
		RDWildLandmarks28Set(Wp, Gen->WildLandmarkBiomes, Gen->RegionLandmarkLines15);
		Wp.Init(Seed, Table);
		FString Txt; const bool bGood34 = RDPools34Probe(Wp, Txt);
		UE_LOG(LogRDWildProbe, Display, TEXT("RDWILDPROBE pools34 %s\n%s"), bGood34 ? TEXT("ok") : TEXT("BAD"), *Txt);
		bOk &= bGood34 && FFileHelper::SaveStringToFile(Txt, *(Out / TEXT("pools34.txt")));
	}
	// (the list of 2026-12-14's PR 6, -Ground28Find=<layer>,<x>,<y>[;<layer>,<x>,<y>...]: 888 ground28's finder at each point (a layer's
	// edge, a point well on it), why the points off it were refused, the jungles' share round it, into ground28find.txt)
	{
		FString Fs;
		if (FParse::Value(*Params, TEXT("Ground28Find="), Fs, false))
		{
			FRDWildWorld W6;
			W6.bPortSea = W.bPortSea; W6.ChannelRules = W.ChannelRules; W6.bTerraces15 = W.bTerraces15; W6.bTerraceGroundOff = W.bTerraceGroundOff;
			W6.PoiKinds = Gen->WildPoiKinds; W6.PoiFill = Gen->WildPoiFill; W6.SiteKinds = Gen->WildSiteKinds; W6.SiteFill = Gen->WildSiteFill;
			W6.SceneryKinds = Gen->WildSceneryKinds; W6.SceneryFill = Gen->WildSceneryFill;
			W6.Init(Seed, Table);
			FString Txt = FString::Printf(TEXT("seed|%u\n"), Seed);
			TArray<FString> Asks; Fs.ParseIntoArray(Asks, TEXT(";"));
			for (const FString& A : Asks)
			{
				TArray<FString> P; A.ParseIntoArray(P, TEXT(","));
				if (P.Num() < 3) continue;
				RDWildGround28FindProbe(W6, FCString::Atoi(*P[0]), FCString::Atod(*P[1]), FCString::Atod(*P[2]), 320.0, Txt);
			}
			bOk &= FFileHelper::SaveStringToFile(Txt, *(Out / TEXT("ground28find.txt")));
		}
	}
	UE_LOG(LogRDWildProbe, Display, TEXT("RDWILDPROBE written to %s: %s"), *Out, bOk ? TEXT("ok") : TEXT("FAILED"));
	return bOk ? 0 : 1;
}
