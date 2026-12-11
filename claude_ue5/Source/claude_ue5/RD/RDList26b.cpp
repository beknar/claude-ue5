// The user's list of 2026-12-09 (docs/improvements26.txt; the plan docs/improvements26_plan.md), PR 2: the sets made plain.
//   "the sets of rooms in Tiers after the first one are not clear. draw the set borders and label the HUD rows. for example, for set 2, the
//   row for the current should be labeled with a number and the Tier number, and the row for the total number of rooms/monsters/chests
//   should be labeled as Total Tier. Also draw the set borders faintly on the big map and the minimap, and highlight the set the player is in."
//   - Each set has a number within its tier, clockwise from the north-west corner of its ring (north the maps' up, world +X): tier 2's sets
//     1 to 8, tier 3's 1 to 16; tier 1's start set is set 1 (ARDDungeonGenerator::SetNumberOf).
//   - The tier panel under the minimap: "TIER 2  ·  SETS CLEARED 3 / 8", "Set 5  ·  Tier 2: rooms 4/9  ·  chests 2/6  ·  monsters 7/12" (or
//     "Set 5  ·  Tier 2: cleared"), "tier 3 opens at 50% of tier 2", "Total Tier 2: rooms 21/40  ·  chests 15/30  ·  monsters 33/64": both
//     counting rows in one order (rooms, chests, monsters). rd.SetRows26 0: the rows of before.
//   - The maps: every set she has found a room of outlined faintly (a thin line: her tier's sets 25 % white, another tier's in that tier's
//     ink, so the rings read as rings), hers brighter on a faint fill, each labelled "Set n  ·  Tier t" at its visible top left on the big
//     map. The flash of a set just built stays (RDHUD.cpp). rd.SetBorders26 0: none.
#include "RD/RDHUD.h"
#include "RD/RDDungeonGenerator.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "HAL/IConsoleManager.h"

namespace
{
	TAutoConsoleVariable<int32> CVarRDSetBorders26(TEXT("rd.SetBorders26"), 1, TEXT("The dungeon's maps outline every set of rooms she has found a room of, hers brighter on a faint fill, the big map labelling each \"Set n · Tier t\" (1), or draw no set's border but a set just built (0)"));
	TAutoConsoleVariable<int32> CVarRDSetRows26(TEXT("rd.SetRows26"), 1, TEXT("The tier panel's rows labelled by set and tier (\"Set 5 · Tier 2: ...\", \"Total Tier 2: ...\", rooms, chests, monsters in that order) (1), or the rows of before (0)"));

	/** a tier's ink on the maps (her tier's sets are drawn white): tier 1 gold, 2 blue, 3 green, 4 coral, 5 violet, then round again */
	FLinearColor RDL26bTierInk(int32 Tier)
	{
		static const FLinearColor Inks[5] = { FLinearColor(1.f, 0.84f, 0.45f), FLinearColor(0.50f, 0.78f, 1.f), FLinearColor(0.66f, 1.f, 0.52f),
		                                      FLinearColor(1.f, 0.56f, 0.46f), FLinearColor(0.84f, 0.62f, 1.f) };
		return Inks[(FMath::Max(Tier, 1) - 1) % 5];
	}
	/** an edge of a set's outline, in tiles, its style from the set that owns it (her set over her tier's over another tier's; of two other
	 *  tiers' sets, the inner tier's) */
	struct FRDL26bEdge
	{
		FIntPoint A, B;
		int32 Rank = 0, Tier = 0;
		FLinearColor C = FLinearColor::White;
		float Px = 1.f;
		int32 Drawn = 0;
	};
	/** the outline's pieces along an edge and the fill's squares, in tiles (84-tile sets: 14 of each) */
	constexpr int32 RDL26bStep = 6;
}

bool RDSetBorders26On() { return CVarRDSetBorders26.GetValueOnGameThread() != 0; }
bool RDSetRows26On() { return CVarRDSetRows26.GetValueOnGameThread() != 0; }

int32 ARDDungeonGenerator::SetNumberOf(FIntPoint S) const
{
	// ring K: its north side (X = K) west to east, its east side (Y = K) north to south, its south side (X = -K) east to west, its west side
	// (Y = -K) south to north, the north-west corner (K, -K) first
	const int32 K = FMath::Max(FMath::Abs(S.X), FMath::Abs(S.Y));
	if (K == 0) return 1;
	if (S.X == K) return S.Y + K + 1;                       // 1 .. 2K+1
	if (S.Y == K) return 2 * K + 1 + (K - S.X);             // 2K+2 .. 4K+1
	if (S.X == -K) return 4 * K + 1 + (K - S.Y);            // 4K+2 .. 6K+1
	return 6 * K + 1 + (S.X + K);                           // 6K+2 .. 8K
}

void ARDHUD::TierRows26Build(TArray<TPair<FString, FLinearColor>>& Ls, const FIntPoint& S)
{
	const int32 T = Gen->TierOf(S), Open = Gen->GetOpenTiers(), N = Gen->SetNumberOf(S);
	const FLinearColor Gold(1.f, 0.82f, 0.35f), Body(0.86f, 0.84f, 0.78f), Grey(0.7f, 0.72f, 0.75f), Green(0.45f, 0.95f, 0.5f);
	Ls.Add({ FString::Printf(TEXT("TIER %d  ·  SETS CLEARED %d / %d"), T, Gen->GetTierCleared(T), Gen->TierSize(T)), Gold });
	FRDSectionProgress Pr;
	if (Gen->GetSectionProgress(S, Pr))
	{
		if (Pr.bCleared) Ls.Add({ FString::Printf(TEXT("Set %d  ·  Tier %d: cleared"), N, T), Green });
		else Ls.Add({ FString::Printf(TEXT("Set %d  ·  Tier %d: rooms %d/%d  ·  chests %d/%d  ·  monsters %d/%d"), N, T, Pr.RoomsExplored, Pr.Rooms,
		                              Pr.ChestsLooted, Pr.Chests.Num(), FMath::Min(Pr.Killed.Num(), Pr.Monsters), Pr.Monsters), Body });
	}
	if (Gen->TierOpenShare < 1.f && Open < Gen->MaxTier)
	{
		// (mistward: the share rule: the next tier's share, then the open tier's whole tally, in the set row's order)
		const int32 Pct = FMath::RoundToInt(Gen->TierOpenShare * 100.f);
		FIntVector D, A;          // (rooms, monsters, chests)
		if (Gen->GetTierTally(Open, D, A))
		{
			Ls.Add({ FString::Printf(TEXT("tier %d opens at %d%% of tier %d"), Open + 1, Pct, Open), Grey });
			Ls.Add({ FString::Printf(TEXT("Total Tier %d: rooms %d/%d  ·  chests %d/%d  ·  monsters %d/%d"), Open, D.X, A.X, D.Z, A.Z, D.Y, A.Y), Body });
		}
		else Ls.Add({ FString::Printf(TEXT("tier %d opens at %d%% of tier %d (counting...)"), Open + 1, Pct, Open), Grey });
	}
	else if (Open < Gen->MaxTier)
		Ls.Add({ Gen->TierSize(Open) <= 1 ? FString::Printf(TEXT("tier %d opens when the set of tier %d is cleared"), Open + 1, Open)
		                                  : FString::Printf(TEXT("tier %d opens when all %d sets of tier %d are cleared"), Open + 1, Gen->TierSize(Open), Open), Grey });
	else Ls.Add({ FString::Printf(TEXT("all %d tiers are open"), Gen->MaxTier), Grey });
}

void ARDHUD::DrawSetBorders26(const TCHAR* Map, TFunctionRef<FVector2D(const FVector2D&)> ToS, TFunctionRef<float(const FVector2D&)> Fade, const FBox2D& Area,
	bool bLabels, float Sc, const FVector& L)
{
	if (!RDSetBorders26On() || !Gen || Gen->MaxTier <= 0 || Gen->bTown || !Canvas) return;
	const float TS = Gen->TileSize;
	const int32 N = Gen->SectionTiles;
	if (N <= 0) return;
	const FIntPoint Hs = Gen->WorldToSection(L);
	const int32 HerTier = Gen->TierOf(Hs);
	// the sets: every one with a room she has found, and hers
	TArray<FIntPoint> Sets;
	for (const auto& KV : Gen->MapData)
	{
		bool bFound = KV.Key == Hs;
		for (const FRDMapRect& R : KV.Value.Rects) if (R.bDiscovered && !R.bCorridor) { bFound = true; break; }
		if (bFound) Sets.Add(KV.Key);
	}
	if (!Sets.Contains(Hs)) Sets.Add(Hs);
	auto Style = [&](const FIntPoint& S, int32& Rank, FLinearColor& C, float& Px)
	{
		const int32 T = Gen->TierOf(S);
		if (S == Hs) { Rank = 3; C = FLinearColor(1.f, 1.f, 1.f, 0.7f); Px = LinePx17(2.f * Sc); }
		else if (T == HerTier) { Rank = 2; C = FLinearColor(1.f, 1.f, 1.f, 0.25f); Px = LinePx17(1.f * Sc); }
		else { Rank = 1; const FLinearColor I = RDL26bTierInk(T); C = FLinearColor(I.R, I.G, I.B, 0.35f); Px = LinePx17(1.f * Sc); }
	};
	auto Key = [](const FIntPoint& A, const FIntPoint& B)
	{
		const bool bSwap = A.X > B.X || (A.X == B.X && A.Y > B.Y);
		const FIntPoint P = bSwap ? B : A, Q = bSwap ? A : B;
		return FString::Printf(TEXT("%d,%d,%d,%d"), P.X, P.Y, Q.X, Q.Y);
	};
	// (each set's corners in tiles: north is +X; NW (X max, Y min), NE, SE, SW)
	auto Corners = [&](const FIntPoint& S, FIntPoint Cn[4])
	{
		const FIntPoint T0 = Gen->SectionMinTile(S);
		Cn[0] = FIntPoint(T0.X + N, T0.Y); Cn[1] = FIntPoint(T0.X + N, T0.Y + N); Cn[2] = FIntPoint(T0.X, T0.Y + N); Cn[3] = T0;
	};
	TMap<FString, FRDL26bEdge> Edges;
	for (const FIntPoint& S : Sets)
	{
		int32 Rank; FLinearColor C; float Px; Style(S, Rank, C, Px);
		const int32 T = Gen->TierOf(S);
		FIntPoint Cn[4]; Corners(S, Cn);
		for (int32 E = 0; E < 4; ++E)
		{
			FRDL26bEdge& Ed = Edges.FindOrAdd(Key(Cn[E], Cn[(E + 1) % 4]));
			if (Ed.Rank == 0) { Ed.A = Cn[E]; Ed.B = Cn[(E + 1) % 4]; }
			if (Rank > Ed.Rank || (Rank == Ed.Rank && Rank == 1 && T < Ed.Tier)) { Ed.Rank = Rank; Ed.Tier = T; Ed.C = C; Ed.Px = Px; }
		}
	}
	// her set's faint fill, in squares on whole pixels (squares side by side meet without overlapping), each faded where it lies
	int32 FillDrawn = 0;
	{
		const FIntPoint T0 = Gen->SectionMinTile(Hs);
		for (int32 I = 0; I < N; I += RDL26bStep)
			for (int32 J = 0; J < N; J += RDL26bStep)
			{
				const FVector2D W0 = FVector2D(FIntPoint(T0.X + I, T0.Y + J)) * TS, W1 = FVector2D(FIntPoint(T0.X + FMath::Min(I + RDL26bStep, N), T0.Y + FMath::Min(J + RDL26bStep, N))) * TS;
				const FVector2D Pa = ToS(W0), Pb = ToS(W1);
				const float Al = Fade((Pa + Pb) * 0.5f);
				if (Al <= 0.02f) continue;
				Box(FVector2D(FMath::RoundToFloat(FMath::Min(Pa.X, Pb.X)), FMath::RoundToFloat(FMath::Min(Pa.Y, Pb.Y))),
				    FVector2D(FMath::RoundToFloat(FMath::Max(Pa.X, Pb.X)), FMath::RoundToFloat(FMath::Max(Pa.Y, Pb.Y))), FLinearColor(1.f, 1.f, 1.f, 0.06f * Al));
				++FillDrawn;
			}
	}
	// the outlines: each edge once, in pieces, each piece faded where it lies (the minimap's rim, the board's vignette)
	for (auto& KV : Edges)
	{
		FRDL26bEdge& Ed = KV.Value;
		const FIntPoint D = Ed.B - Ed.A;
		const int32 Len = FMath::Max(FMath::Abs(D.X), FMath::Abs(D.Y));
		const FIntPoint U(FMath::Sign(D.X), FMath::Sign(D.Y));
		for (int32 I = 0; I < Len; I += RDL26bStep)
		{
			const FVector2D Wa = FVector2D(Ed.A + U * I) * TS, Wb = FVector2D(Ed.A + U * FMath::Min(I + RDL26bStep, Len)) * TS;
			const FVector2D P = ToS(Wa), Q = ToS(Wb);
			const float Al = Fade((P + Q) * 0.5f);
			if (Al <= 0.02f) continue;
			DrawLine(P.X, P.Y, Q.X, Q.Y, FLinearColor(Ed.C.R, Ed.C.G, Ed.C.B, Ed.C.A * Al), Ed.Px);
			++Ed.Drawn;
		}
	}
	SetBorders26.Add(FString::Printf(TEXT("%s|fill|%d"), Map, FillDrawn));
	// each set: what of its outline was drawn, and its label on the big map
	UFont* Small = GEngine ? GEngine->GetSmallFont() : nullptr;
	for (const FIntPoint& S : Sets)
	{
		int32 Rank; FLinearColor C; float Px; Style(S, Rank, C, Px);
		const int32 T = Gen->TierOf(S), Num = Gen->SetNumberOf(S);
		FIntPoint Cn[4]; Corners(S, Cn);
		int32 Pieces = 0;
		for (int32 E = 0; E < 4; ++E) if (const FRDL26bEdge* Ed = Edges.Find(Key(Cn[E], Cn[(E + 1) % 4]))) Pieces += Ed->Drawn;
		bool bLabel = false;
		if (bLabels && Small && Pieces > 0)
		{
			const FString Lb = FString::Printf(TEXT("Set %d  ·  Tier %d"), Num, T);
			const float K = Sc * 1.05f;
			float Tw = 0.f, Th = 0.f; UI.TextSize(Lb, Tw, Th, Small, K, ERDType::Label);
			const FVector2D Pa = ToS(FVector2D(Cn[0]) * TS), Pb = ToS(FVector2D(Cn[2]) * TS);
			const FVector2D Lo(FMath::Max(FMath::Min(Pa.X, Pb.X), Area.Min.X), FMath::Max(FMath::Min(Pa.Y, Pb.Y), Area.Min.Y));
			const FVector2D Hi(FMath::Min(FMath::Max(Pa.X, Pb.X), Area.Max.X), FMath::Min(FMath::Max(Pa.Y, Pb.Y), Area.Max.Y));
			const float Pad = 6.f * Sc;
			if (Hi.X - Lo.X > Tw + 2.f * Pad && Hi.Y - Lo.Y > Th + 2.f * Pad)
			{
				// (its corner, slid toward the set's middle until it stands where the map is drawn)
				const FVector2D Mid = (Lo + Hi) * 0.5f - FVector2D(Tw, Th) * 0.5f;
				FVector2D At = Lo + FVector2D(Pad);
				float Al = Fade(At + FVector2D(Tw, Th) * 0.5f);
				for (int32 Try = 0; Try < 6 && Al < 0.5f; ++Try) { At += (Mid - At) * 0.3f; Al = Fade(At + FVector2D(Tw, Th) * 0.5f); }
				if (Al >= 0.3f)
				{
					const FLinearColor Ink = Rank == 3 ? FLinearColor(1.f, 0.84f, 0.45f, Al) : Rank == 2 ? FLinearColor(0.9f, 0.9f, 0.88f, 0.75f * Al)
					                                   : FLinearColor(C.R, C.G, C.B, 0.85f * Al);
					UI.Text(Lb, FLinearColor(0.f, 0.f, 0.f, 0.8f * Al), At.X + 1.5f * Sc, At.Y + 1.5f * Sc, Small, K, ERDType::Label);
					UI.Text(Lb, Ink, At.X, At.Y, Small, K, ERDType::Label);
					bLabel = true;
				}
			}
		}
		SetBorders26.Add(FString::Printf(TEXT("%s|%d|%d|%d|%d|%d|%d|%d|%.2f|%.2f|%.2f|%.2f"), Map, S.X, S.Y, T, Num, S == Hs ? 1 : 0, Pieces, bLabel ? 1 : 0, C.R, C.G, C.B, C.A));
	}
}
