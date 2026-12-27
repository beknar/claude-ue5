// The user's list of 2026-12-26 (docs/improvements33.txt; the plan docs/improvements33_plan.md), PR 2: the Gameplay page and the tier bar.
//   "put a bar that shows how close you are to opening the next section of the dungeon under the Tier indicator on the HUD"
//   "the options and gameplay menus appear to be exactly the same. look up what's supposed to be on the gameplay menu, which includes a
//   difficulty slider."
//   - The page itself is RDDungeonGenerator.cpp's (MenuItems, GetMenuLines), drawn by RDMenuDraw20.cpp; its words about the difficulty here.
//   - The bar is filled by the rule that opens the tier (IsTierOpen), not by a number that stands for it: with the share rule each of the
//     three counts (rooms, monsters, chests) against what it needs, no further than that, and their mean; with the older rule each set of
//     the tier by its own rooms, monsters and chests. It is full only once the tier opens. rd.TierBar33 0: no bar.
#include "RD/RDHUD.h"
#include "RD/RDDungeonGenerator.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "HAL/IConsoleManager.h"

namespace
{
	TAutoConsoleVariable<int32> CVarRDTierBar33(TEXT("rd.TierBar33"), 1, TEXT("Under the tier panel, a bar of how near the next tier of the dungeon is to opening and what is still to do (1), or none (0)"));

	/** a share kept under 1 until the thing itself says it is done */
	float RDL33aUnder(float V) { return FMath::Clamp(V, 0.f, 0.995f); }

	FString RDL33aCount(int32 N, const TCHAR* One, const TCHAR* Many) { return FString::Printf(TEXT("%d %s"), N, N == 1 ? One : Many); }
}

FString ARDDungeonGenerator::DifficultyWords33(int32 D)
{
	switch (FMath::Clamp(D, 0, NumDifficulties - 1))
	{
	case 0: return TEXT("Monsters have 0.6 times the health and damage.");
	case 1: return TEXT("Monsters as they were made: the game's own balance.");
	case 2: return TEXT("Monsters have 1.5 times the health and damage.");
	default: return TEXT("2.5 times the health and damage, a quarter more monsters, one in five an elite.");
	}
}

FString ARDDungeonGenerator::GetMenuTrack33(int32 Line) const
{
	if (!MenuTrackBoxes.IsValidIndex(Line) || !MenuTrackBoxes[Line].bIsValid) return FString();
	const FBox2D& T = MenuTrackBoxes[Line];
	return FString::Printf(TEXT("%.1f|%.1f|%.1f|%.1f"), T.Min.X, T.Min.Y, T.Max.X, T.Max.Y);
}

float ARDDungeonGenerator::GetTierBar33(FString& Head, FString& Left) const
{
	Head.Reset(); Left.Reset();
	if (CVarRDTierBar33.GetValueOnGameThread() == 0 || MaxTier <= 0 || bTown || bTower24) return -1.f;
	const int32 Open = GetOpenTiers();
	if (Open >= MaxTier) return -1.f;          // (the panel's own row says that all are open)
	float Share = 0.f;
	int32 LeftR = 0, LeftM = 0, LeftC = 0, Sets = 0;
	if (TierOpenShare < 1.f)
	{
		FIntVector D, A;          // (rooms, monsters, chests)
		if (!GetTierTally(Open, D, A)) { Head = FString::Printf(TEXT("Tier %d: counting..."), Open + 1); return 0.f; }
		auto One = [this](int32 Done, int32 All, int32& Missing)
		{
			const int32 Need = FMath::CeilToInt(All * TierOpenShare - 1e-3f);          // (IsTierOpen's own)
			Missing = FMath::Max(Need - Done, 0);
			return Need <= 0 ? 1.f : (float)FMath::Clamp(Done, 0, Need) / Need;
		};
		const float R = One(D.X, A.X, LeftR), M = One(D.Y, A.Y, LeftM), C = One(D.Z, A.Z, LeftC);
		Share = (R + M + C) / 3.f;
	}
	else
	{
		// (every set of the tier cleared: each set by its own three counts, one not reached yet empty)
		const int32 Size = FMath::Max(TierSize(Open), 1);
		for (const auto& KV : Progress)
		{
			if (TierOf(KV.Key) != Open) continue;
			const FRDSectionProgress& P = KV.Value;
			if (P.bCleared) { Share += 1.f; continue; }
			auto One = [](int32 Done, int32 All, int32& Missing) { Missing += FMath::Max(All - Done, 0); return All <= 0 ? 1.f : (float)FMath::Clamp(Done, 0, All) / All; };
			Share += RDL33aUnder((One(P.RoomsExplored, P.Rooms, LeftR) + One(P.Killed.Num(), P.Monsters, LeftM) + One(P.ChestsLooted, P.Chests.Num(), LeftC)) / 3.f);
		}
		Sets = Size - GetTierCleared(Open);
		Share /= Size;
	}
	if (!IsTierOpen(Open + 1)) Share = RDL33aUnder(Share);
	Head = FString::Printf(TEXT("Tier %d opens: %d%%"), Open + 1, FMath::FloorToInt(Share * 100.f));
	TArray<FString> W;
	if (Sets > 1) W.Add(RDL33aCount(Sets, TEXT("set"), TEXT("sets")));
	else
	{
		if (LeftR > 0) W.Add(RDL33aCount(LeftR, TEXT("room"), TEXT("rooms")));
		if (LeftC > 0) W.Add(RDL33aCount(LeftC, TEXT("chest"), TEXT("chests")));
		if (LeftM > 0) W.Add(RDL33aCount(LeftM, TEXT("monster"), TEXT("monsters")));
	}
	if (W.Num() > 0) Left = FString::Join(W, TEXT(", ")) + TEXT(" to go");
	return Share;
}

float ARDHUD::DrawTierBar33(float Sc, float Cx, float Y, float Wmin)
{
	TierBar33.Reset();
	FString Head, Left;
	const float V = Gen ? Gen->GetTierBar33(Head, Left) : -1.f;
	if (V < 0.f || !Canvas) return Y;
	UFont* Small = GEngine->GetSmallFont();
	float Hw = 0.f, Hh = 0.f, Lw = 0.f, Lh = 0.f;
	UI.TextSize(Head, Hw, Hh, Small, Sc, ERDType::Label);
	if (!Left.IsEmpty()) UI.TextSize(Left, Lw, Lh, Small, Sc, ERDType::Label);
	// (as wide as the panel over it, kept on the screen)
	const float W = FMath::Max3(Wmin, FMath::Max(Hw, Lw), 210.f * Sc), Bh = 11.f * Sc, Pd = 10.f * Sc;
	const float X = FMath::Min(Cx, Canvas->ClipX - 8.f * Sc - Pd - W * 0.5f);
	const float H = Hh + 4.f * Sc + Bh + (Left.IsEmpty() ? 0.f : 4.f * Sc + Lh) + 8.f * Sc;
	Box(FVector2D(X - W * 0.5f - Pd, Y), FVector2D(X + W * 0.5f + Pd, Y + H), FLinearColor(0.02f, 0.02f, 0.03f, 0.55f));
	float Yy = Y + 2.f * Sc;
	UI.Text(Head, FLinearColor(1.f, 0.82f, 0.35f), X - Hw * 0.5f, Yy, Small, Sc, ERDType::Label);
	Yy += Hh + 4.f * Sc;
	const FVector2D A(FMath::RoundToFloat(X - W * 0.5f), FMath::RoundToFloat(Yy)), B(FMath::RoundToFloat(X + W * 0.5f), FMath::RoundToFloat(Yy + Bh));
	Box(A - FVector2D(1.f), B + FVector2D(1.f), FLinearColor(0.75f, 0.65f, 0.45f, 0.9f));
	Box(A, B, FLinearColor(0.05f, 0.05f, 0.06f, 1.f));
	const float Fx = FMath::Lerp((float)A.X, (float)B.X, V);
	if (V > 0.f) Box(A, FVector2D(Fx, B.Y), FLinearColor(0.85f, 0.62f, 0.25f, 1.f));
	Yy += Bh + 4.f * Sc;
	if (!Left.IsEmpty()) UI.Text(Left, FLinearColor(0.86f, 0.84f, 0.78f), X - Lw * 0.5f, Yy, Small, Sc, ERDType::Label);
	// (for the test: the share, the track and where its fill ends, on the screen; the words)
	TierBar33 = FString::Printf(TEXT("%.4f|%.0f|%.0f|%.0f|%.0f|%.1f|%s|%s"), V, A.X, A.Y, B.X, B.Y, Fx, *Head, *Left);
	return Y + H;
}
