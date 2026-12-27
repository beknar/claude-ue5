// The user's list of 2026-12-25 (docs/improvements32.txt; the plan docs/improvements32_plan.md), its PR 2: the world's one change.
//   - Two biomes, "dinosaur steppes" and "wasteland", their templates appended last to the table (SourceArt/wilderness/biomes.json, 887
//     data). They take their cells once every other rule has run (AssignBiomes, its fallback too), from open regions that have many cells:
//     the wasteland dry ones, the steppes warm ones, each as two connected regions of 6 and 5 cells (the mean is 10.5 of the 316 land
//     cells a biome), the first the nearer to Brokenspire. Never a town's cell or its named region's second one, Brokenspire's 3 x 3, a
//     coast, or a cell whose biome would keep fewer than RDL32Keep. The rivers' sources and the lakes are asked of the cells as they
//     were (CellBiomeOld32), so each river keeps its number and its draws.
//   - The villages' kinds (FRDWildPlace::Style32): a forge village after Ashenreach, a holy one after Vel Morrath, an arcane one after
//     Kethrys Spire, drawn by the village's cell on a salt of its own, more often near the city it takes after; the three villages nearest
//     Brokenspire whose ground can hold a kind are one of each (PinVillages32). The kind is known before the houses' slots: VillageSlots
//     leaves one or two pads of 26 x 26 m for the landmarks. No village moves by its kind.
//   - rd.Biomes32 is read as the world is made (0: the world before, its save's version too: URDSaveGame::WorldVersionFor32).
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "RD/RDCombat.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList32a, Log, All);

static TAutoConsoleVariable<int32> CVarRDBiomes32(TEXT("rd.Biomes32"), 1,
	TEXT("The dinosaur steppes, the wasteland and the forge, holy and arcane villages in the wilds (1), or the world before them (0); read as the wilds' world is made: start or load a game after setting it"));
int32 RDBiomes32Switch() { return CVarRDBiomes32.GetValueOnAnyThread(); }

namespace
{
	constexpr int32 RDL32Keep = 4;                 // (the fewest cells a biome that gives any keeps)
	constexpr int32 RDL32Region[2] = { 6, 5 };     // (each biome's two regions, cells)
	constexpr int32 RDL32Apart = 5;                // (cells between the two)
	constexpr float RDL32StyleChance = 0.12f;      // (of a village, for each kind)
	constexpr float RDL32NearChance = 0.35f;       // (for the kind of a city within RDL32NearM)
	constexpr double RDL32NearM = 25000.0;
	const TCHAR* RDL32StyleNames[5] = { TEXT("plain"), TEXT("forge"), TEXT("holy"), TEXT("arcane"), TEXT("wasteland") };          // (the last by its land alone: the list of 2026-12-26)
	constexpr int32 RDL32StylePlan[4] = { -1, 2, 1, 4 };          // (the city's plan each takes after: Ashenreach, Vel Morrath, Kethrys Spire)
	int32 RDL32StyleOf(const FString& S)
	{
		const FString K = S.TrimStartAndEnd().ToLower();
		for (int32 I = 1; I < 5; ++I) if (!K.IsEmpty() && (FString(RDL32StyleNames[I]).StartsWith(K) || K.StartsWith(RDL32StyleNames[I]))) return I;
		return K.StartsWith(TEXT("steam")) ? 1 : K.StartsWith(TEXT("rel")) || K.StartsWith(TEXT("temple")) ? 2 : K.StartsWith(TEXT("mag")) ? 3 : K.StartsWith(TEXT("scrap")) || K.StartsWith(TEXT("scav")) ? 4 : 0;
	}
}

// ================================================================================================ the cells
void FRDWildWorld::TakeCells32()
{
	struct FKind { const TCHAR* Name; TArray<const TCHAR*> From; float T, M, Tw, Mw, Tlo, Thi, Mlo, Mhi; };
	const FKind Kinds[2] = {
		{ TEXT("wasteland"), { TEXT("plains"), TEXT("hills"), TEXT("savannahs"), TEXT("cold steppes"), TEXT("grasslands"), TEXT("highland moorland") }, 0.65f, 0.15f, 0.7f, 1.6f, 0.36f, 1.01f, -0.01f, 0.45f },
		{ TEXT("dinosaur steppes"), { TEXT("plains"), TEXT("hills"), TEXT("savannahs"), TEXT("grasslands"), TEXT("meadows") }, 0.85f, 0.48f, 1.3f, 1.f, 0.55f, 1.01f, 0.25f, 0.8f } };
	const int32 N = CellBiome.Num();
	TBitArray<> Kept(false, N);
	FIntPoint Home(-100, -100);
	for (const FRDWildTown& T : Towns)
	{
		const int32 I = FMath::FloorToInt((T.Site.X - Xs) / CellM), J = FMath::FloorToInt((T.Site.Y - Yw) / CellM);
		const int32 Rk = T.Style == 0 ? 1 : 0;
		if (T.Style == 0) Home = FIntPoint(I, J);
		for (int32 Di = -Rk; Di <= Rk; ++Di)
			for (int32 Dj = -Rk; Dj <= Rk; ++Dj)
				if (I + Di >= 0 && I + Di < CellsX && J + Dj >= 0 && J + Dj < CellsY) Kept[(I + Di) * CellsY + J + Dj] = true;
		if (!T.Biome.IsEmpty() && I >= 0 && I + 1 < CellsX && J >= 0 && J < CellsY) Kept[(I + 1) * CellsY + J] = true;
	}
	TArray<int32> Count; Count.SetNumZeroed(Biomes.Num());
	for (int32 K = 0; K < N; ++K) if (Count.IsValidIndex(CellBiome[K]) && Continent(CellSite[K].X, CellSite[K].Y) >= 0.f) ++Count[CellBiome[K]];
	for (const FKind& Kd : Kinds)
	{
		const int32* Bi = BiomeIndex.Find(Kd.Name);
		if (!Bi) continue;
		TSet<int32> From; for (const TCHAR* F : Kd.From) if (const int32* Fi = BiomeIndex.Find(F)) From.Add(*Fi);
		TArray<float> Score; Score.Init(1e9f, N);
		for (int32 K = 0; K < N; ++K)
		{
			const FVector2D& S = CellSite[K];
			if (Kept[K] || !From.Contains(CellBiome[K]) || Continent(S.X, S.Y) < 0.1f) continue;
			float T, M; Climate(S.X, S.Y, T, M);
			if (T < Kd.Tlo || T > Kd.Thi || M < Kd.Mlo || M > Kd.Mhi) continue;
			Score[K] = FMath::Abs(T - Kd.T) * Kd.Tw + FMath::Abs(M - Kd.M) * Kd.Mw;
		}
		TArray<int32> All;
		for (int32 Rg = 0; Rg < 2; ++Rg)
		{
			// (a region grown from each cell that could start it: the best next neighbour each time, one that touches more of it first; the
			// best region by its cells' mean score, the first one near Brokenspire, the second well apart from it)
			const int32 Want = RDL32Region[Rg];
			TArray<int32> Best; float BestS = 1e9f;
			for (int32 K0 = 0; K0 < N; ++K0)
			{
				if (Score[K0] > 1e8f) continue;
				auto Far = [&](int32 K) { for (int32 Q : All) if (FMath::Max(FMath::Abs(K / CellsY - Q / CellsY), FMath::Abs(K % CellsY - Q % CellsY)) < RDL32Apart) return false; return true; };
				if (!Far(K0)) continue;
				TArray<int32> Reg; TArray<int32> Left = Count;
				auto Can = [&](int32 K) { return Score[K] < 1e8f && !Reg.Contains(K) && Left[CellBiome[K]] > RDL32Keep && Far(K); };
				if (!Can(K0)) continue;
				Reg.Add(K0); --Left[CellBiome[K0]];
				float Sum = Score[K0];
				while (Reg.Num() < Want)
				{
					int32 Nx = -1; float Ns = 1e9f;
					for (int32 Q : Reg)
						for (int32 Di = -1; Di <= 1; ++Di)
							for (int32 Dj = -1; Dj <= 1; ++Dj)
							{
								if ((Di != 0) == (Dj != 0)) continue;          // (by a side, not a corner)
								const int32 I = Q / CellsY + Di, J = Q % CellsY + Dj;
								if (I < 0 || J < 0 || I >= CellsX || J >= CellsY) continue;
								const int32 K = I * CellsY + J;
								if (!Can(K)) continue;
								int32 Touch = 0; for (int32 O : Reg) if (FMath::Abs(O / CellsY - I) <= 1 && FMath::Abs(O % CellsY - J) <= 1) ++Touch;
								const float Sc = Score[K] - 0.12f * Touch;
								if (Sc < Ns) { Ns = Sc; Nx = K; }
							}
					if (Nx < 0) break;
					Reg.Add(Nx); --Left[CellBiome[Nx]]; Sum += Score[Nx];
				}
				const double Dh = FVector2D::Distance(FVector2D(K0 / CellsY, K0 % CellsY), FVector2D(Home));
				const float Sc = Sum / Reg.Num() + 0.5f * (Want - Reg.Num()) + (Rg == 0 ? 0.05f * (float)Dh : 0.f);
				if (Sc < BestS) { BestS = Sc; Best = MoveTemp(Reg); }
			}
			for (int32 K : Best) { --Count[CellBiome[K]]; ++Count[*Bi]; CellBiome[K] = *Bi; Score[K] = 1e9f; All.Add(K); }
		}
		UE_LOG(LogRDList32a, Log, TEXT("RDWORLD32 %s: %d cells"), Kd.Name, All.Num());
	}
}

// ================================================================================================ the villages' kinds
int32 FRDWildWorld::VillageStyle32(FIntPoint Cell, const FRDWildPlace& V) const
{
	if (!bBiomes32) return 0;
	if (const int32* P = StylePins32.Find(Cell)) return *P;
	const float R = Rand01(Cell.X, Cell.Y, Seed + 3202u);
	float C[4] = { 0.f, RDL32StyleChance, RDL32StyleChance, RDL32StyleChance };
	for (const FRDWildTown& T : Towns)
		for (int32 S = 1; S < 4; ++S)
			if (T.Plan == RDL32StylePlan[S] && FVector2D::Distance(T.Site, V.At) < RDL32NearM) C[S] = RDL32NearChance;
	float Sum = 0.f;
	for (int32 S = 1; S < 4; ++S) { Sum += C[S]; if (R < Sum) return S; }
	return 0;
}

void FRDWildWorld::PinVillages32()
{
	// (the cells by their distance from Brokenspire, each made as the places are (its village's ground asked for each kind not yet given); then
	// everything kept of them dropped, so MakeMinorRoads makes them anew with the pins)
	StylePins32.Reset();
	if (!bBiomes32 || !bTerraces15 || Towns.Num() == 0) return;
	const FIntPoint C0 = PlaceCellOf(Towns[0].Site.X, Towns[0].Site.Y);
	TArray<FIntPoint> Cells;
	for (int32 I = -9; I <= 9; ++I) for (int32 J = -9; J <= 9; ++J) if (I || J) Cells.Add(C0 + FIntPoint(I, J));
	Cells.Sort([C0](const FIntPoint& A, const FIntPoint& B) { const int32 Da = (A - C0).SizeSquared(), Db = (B - C0).SizeSquared(); return Da != Db ? Da < Db : A.X != B.X ? A.X < B.X : A.Y < B.Y; });
	TArray<int32> Give; const int32 G0 = (int32)(Hash(3, 3203, Seed) % 3u);
	for (int32 Q = 0; Q < 3; ++Q) Give.Add(1 + (G0 + Q) % 3);
	for (const FIntPoint& C : Cells)
	{
		if (Give.Num() == 0) break;
		TArray<FRDWildPlace> Ps; PlacesInCell(C, Ps);
		for (FRDWildPlace& P : Ps)
		{
			if (P.Kind != TEXT("village")) continue;
			P.Style32 = Give[0];
			const FRDWNoTerrace G; TArray<FRDWPad> Pads;
			if (VillageSlots(P, &Pads) >= VillageHousesMin && Pads.ContainsByPredicate([](const FRDWPad& Pd) { return Pd.Kind == 2; })) { StylePins32.Add(C, Give[0]); Give.RemoveAt(0); }
			break;
		}
	}
	{ FScopeLock Lk(&PlaceCache2->Lock); PlaceCache2->Cells.Reset(); }
	{ FScopeLock Lk(&TerraceCache->Lock); TerraceCache->Cells.Reset(); }
	++TerraceGen;
	UE_LOG(LogRDList32a, Log, TEXT("RDWORLD32 %d village kinds given near Brokenspire"), StylePins32.Num());
}

// ================================================================================================ the console and the tests
FString ARDDungeonGenerator::ConsoleGoToVillage32(const FString& Kind)
{
	if (!bWild || !Wild || !IsWildReady()) return TEXT("no|rd.GoToVillage: the villages are the wilds' (rd.GoTo brokenspire first)");
	const int32 St = RDL32StyleOf(Kind);
	if (St == 0 && !Kind.TrimStartAndEnd().IsEmpty()) return TEXT("no|rd.GoToVillage [forge|holy|arcane|wasteland]");
	APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Her) return TEXT("no|rd.GoToVillage: no hero to move");
	const FVector2D From(Her->GetActorLocation().X / 100.0, Her->GetActorLocation().Y / 100.0);
	const FIntPoint C0 = Wild->PlaceCellOf(From.X, From.Y);
	TArray<TPair<double, FRDWildPlace>> Vs;
	for (int32 R = 0; R <= 80; ++R)
	{
		// (a ring farther than the nearest few found adds none nearer)
		if (Vs.Num() >= 4 && (R - 1) * FRDWildWorld::PlaceCellM > Vs.Last().Key) break;
		for (int32 I = -R; I <= R; ++I)
			for (int32 J = -R; J <= R; ++J)
			{
				if (FMath::Max(FMath::Abs(I), FMath::Abs(J)) != R) continue;
				TArray<FRDWildPlace> Ps; Wild->PlacesIn(C0 + FIntPoint(I, J), Ps);
				for (const FRDWildPlace& P : Ps) if (P.Kind == TEXT("village") && (St == 0 || P.Style32 == St)) Vs.Add({ FVector2D::Distance(P.At, From), P });
			}
		Vs.Sort([](const TPair<double, FRDWildPlace>& A, const TPair<double, FRDWildPlace>& B) { return A.Key < B.Key; });
	}
	for (int32 Q = 0; Q < FMath::Min(Vs.Num(), 6); ++Q)
	{
		const FRDWildPlace& P = Vs[Q].Value;
		// (the square's edge, not its well)
		const double A = FMath::DegreesToRadians((double)P.Yaw + 25.0);
		FVector2D At = P.At + FVector2D(FMath::Cos(A), FMath::Sin(A)) * 10.0;
		if (!WildPutDownNear(At)) continue;
		ShowCover16(TEXT("teleport"));
		return FString::Printf(TEXT("ok|%s|%s|%.0f|%.0f|%.2f|%d"), RDL32StyleNames[FMath::Clamp(P.Style32, 0, 4)], *P.Name, P.At.X, P.At.Y, Vs[Q].Key / 1000.0, P.Id);
	}
	return TEXT("no|rd.GoToVillage: none of that kind to stand in found");
}

TArray<FString> ARDDungeonGenerator::GetWorld32() const
{
	TArray<FString> Out;
	Out.Add(FString::Printf(TEXT("switch|%d|%d|%d"), RDBiomes32Switch(), WildBiomes32Made, WildWorldVersion29()));
	if (!Wild.IsValid() || !IsWildReady()) return Out;
	const FRDWildWorld& W = *Wild;
	for (int32 K = 0; K < W.CellBiome.Num(); ++K)
		if (W.CellBiomeOld32.IsValidIndex(K) && W.CellBiomeOld32[K] != W.CellBiome[K])
		{
			const FVector2D& S = W.CellSite[K]; float T, M; W.Climate(S.X, S.Y, T, M);
			Out.Add(FString::Printf(TEXT("cell|%s|%d|%d|%s|%.0f|%.0f|%.2f|%.2f"), *W.BiomeName(W.CellBiome[K]), K / W.CellsY, K % W.CellsY, *W.BiomeName(W.CellBiomeOld32[K]), S.X, S.Y, T, M));
		}
	for (const TPair<FIntPoint, int32>& P : W.StylePins32) Out.Add(FString::Printf(TEXT("pin|%s|%d|%d"), RDL32StyleNames[FMath::Clamp(P.Value, 0, 3)], P.Key.X, P.Key.Y));
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetVillages32(double Xm, double Ym, double Rm) const
{
	TArray<FString> Out;
	if (!Wild.IsValid() || !IsWildReady()) return Out;
	const FIntPoint A = Wild->PlaceCellOf(Xm - Rm, Ym - Rm), B = Wild->PlaceCellOf(Xm + Rm, Ym + Rm);
	for (int32 I = A.X; I <= B.X; ++I)
		for (int32 J = A.Y; J <= B.Y; ++J)
		{
			TArray<FRDWildPlace> Ps; Wild->PlacesIn(FIntPoint(I, J), Ps);
			for (const FRDWildPlace& P : Ps)
			{
				if (P.Kind != TEXT("village") || FVector2D::Distance(P.At, FVector2D(Xm, Ym)) > Rm) continue;
				int32 Nh = 0, Nl = 0;
				if (const TSharedPtr<const FRDWTerraces> T = Wild->TerracesAt(P.At.X, P.At.Y)) for (const FRDWPad& Pd : T->Pads) { Nh += Pd.Kind == 1; Nl += Pd.Kind == 2; }
				Out.Add(FString::Printf(TEXT("village|%d|%s|%s|%.0f|%.0f|%d|%d|%d|%s"), P.Id, RDL32StyleNames[FMath::Clamp(P.Style32, 0, 4)], *P.Name, P.At.X, P.At.Y, Nh, Nl, P.Tier, *Wild->BiomeName(P.Biome)));
			}
		}
	return Out;
}

namespace
{
	FAutoConsoleCommandWithWorldArgsAndOutputDevice GRDGoToVillage32Cmd(TEXT("rd.GoToVillage"),
		TEXT("For testing: to the nearest village of the wilds: rd.GoToVillage [forge|holy|arcane|wasteland] (steampunk after Ashenreach, holy after Vel Morrath, arcane after Kethrys Spire, the wasteland's built of scrap; none: any)"),
		FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar)
		{
			ARDDungeonGenerator* G = nullptr;
			if (World) for (TActorIterator<ARDDungeonGenerator> It(World); It; ++It) { G = *It; break; }
			if (!G) { Ar.Log(TEXT("rd.GoToVillage: no generator in this world")); return; }
			const FString R = G->ConsoleGoToVillage32(FString::Join(Args, TEXT(" ")));
			TArray<FString> P; R.ParseIntoArray(P, TEXT("|"), false);
			const FString Say = P.Num() >= 6 && P[0] == TEXT("ok") ? FString::Printf(TEXT("rd.GoToVillage: to %s, a %s village, %s km away"), *P[2], *P[1], *P[5]) : P.Num() > 1 ? P[1] : R;
			Ar.Log(Say);
			UE_LOG(LogRDList32a, Display, TEXT("%s"), *Say);
			if (G->GetPlayerCombat()) G->GetPlayerCombat()->ShowMessage(Say);
		}));
}
