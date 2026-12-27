// The Escape menu's pages drawn (moved out of ARDHUD for the list of 2026-11-30's PR 3: the hero screen draws the same pages through a
// menu-only generator, RDHeroMenu20.cpp). Whatever HUD draws them gives its canvas and its painted interface.
#include "RD/RDHUD.h"
#include "RD/RDDungeonGenerator.h"
#include "GameFramework/HUD.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"

static const FLinearColor RDMenuInk20(0.92f, 0.86f, 0.72f, 1.f);          // (RDHUD.cpp's RDMenuInk20, named apart for the unity build (PR #168's review))

static void RDMenuDrawGrid20(AHUD* Hud, UCanvas* Canvas, FRDUIDraw& UI, ARDDungeonGenerator* Gen, float Sc, const TArray<FString>& Lines)
{
	auto Box = [Hud](const FVector2D& A, const FVector2D& B, const FLinearColor& C) { if (B.X > A.X && B.Y > A.Y) Hud->DrawRect(C, A.X, A.Y, B.X - A.X, B.Y - A.Y); };
	auto Frame = [Hud](const FVector2D& A, const FVector2D& B, const FLinearColor& C, float T)
	{
		Hud->DrawLine(A.X, A.Y, B.X, A.Y, C, T); Hud->DrawLine(B.X, A.Y, B.X, B.Y, C, T);
		Hud->DrawLine(B.X, B.Y, A.X, B.Y, C, T); Hud->DrawLine(A.X, B.Y, A.X, A.Y, C, T);
	};
	auto Board = [&UI](FName Name, const FVector2D& A, const FVector2D& B, float Sc_, float Ext)
	{
		const FRDUIArt* Ar = UI.Find(Name);
		if (!Ar) return false;
		const float Fp = FMath::Max((float)Ar->Border.X * Ar->Texture->GetSizeX(), 1.f);
		return UI.Nine(Name, A - FVector2D(Ext), B + FVector2D(Ext), Ext * 1.6f / Fp);
	};
	// the list of 2026-11-12 ("in the ESC save menu, you should be able to use the mouse to pick from a screen of choices instead
	// of scrolling choices"): the Load page's saves and the saves to save over as cards, three a row, every one on the screen at
	// once; a card under the pointer is chosen, a click picks it; Back under them. A card: the save's name, then where and when
	UFont* Small = GEngine->GetSmallFont(); UFont* Medium = GEngine->GetMediumFont();
	const FLinearColor Gold(1.f, 0.82f, 0.35f), Dim(0.70f, 0.68f, 0.62f), Pale(0.86f, 0.84f, 0.78f);
	const int32 Cols = ARDDungeonGenerator::RDMenuGridCols;
	const int32 Cards = FMath::Max(Lines.Num() - 1, 0), Rows = FMath::Max(1, (Cards + Cols - 1) / Cols);
	const float Pd = 34.f * Sc, Gap = 14.f * Sc, Ch = 96.f * Sc, Bh = 52.f * Sc;
	const float W = FMath::Min(1180.f * Sc, Canvas->ClipX - 40.f * Sc), Cw = (W - Pd * 2.f - Gap * (Cols - 1)) / Cols;
	const float H = 110.f * Sc + Rows * (Ch + Gap) + 24.f * Sc + Bh + 74.f * Sc;
	const FVector2D A((Canvas->ClipX - W) * 0.5f, FMath::Max(10.f * Sc, (Canvas->ClipY - H) * 0.5f)), B = A + FVector2D(W, H);
	if (!Board(TEXT("panel_wide"), A, B, Sc, 44.f * Sc)) { Box(A, B, FLinearColor(0.035f, 0.04f, 0.055f, 0.95f)); Frame(A, B, FLinearColor(0.75f, 0.65f, 0.45f, 0.9f), 2.f * Sc); }
	const TCHAR* Head = Gen->GetMenuPage() == 2 ? TEXT("LOAD A GAME") : TEXT("SAVE OVER WHICH SAVE?");
	float Tw, Th;
	UI.TextSize(Head, Tw, Th, Medium, Sc * 1.6f, ERDType::Title);
	UI.Text(Head, RDMenuInk20, (A.X + B.X - Tw) * 0.5f, A.Y + 22.f * Sc, Medium, Sc * 1.6f, ERDType::Title);
	Gen->MenuRowBoxes.Reset(); Gen->MenuTrackBoxes.Reset();
	const bool bPlate = UI.Has(TEXT("button"));
	auto Plate = [&](const FVector2D& R0, const FVector2D& R1, bool bOn)
	{
		if (bOn && bPlate) { const FRDUIArt* Pl = UI.Find(TEXT("button")); UI.Nine(TEXT("button"), R0 - FVector2D(4.f * Sc), R1 + FVector2D(4.f * Sc), (R1.Y - R0.Y + 8.f * Sc) / FMath::Max((float)Pl->Texture->GetSizeY(), 1.f), FLinearColor(1.25f, 1.05f, 0.7f)); }
		else Box(R0, R1, bOn ? FLinearColor(0.36f, 0.27f, 0.10f, 0.95f) : FLinearColor(0.06f, 0.055f, 0.05f, 0.88f));
		Frame(R0, R1, bOn ? Gold : FLinearColor(0.55f, 0.48f, 0.34f, 0.85f), (bOn ? 2.f : 1.f) * Sc);
	};
	// (a line fitted to a width: cut with an ellipsis)
	auto Fit = [&](const FString& S, float MaxW, float Scale, ERDType Ty)
	{
		// (the longest start of it that fits with "...", found by halving: PR #54's review, a letter at a time every frame was dozens
		// of measures a line)
		float W1, H1; UI.TextSize(S, W1, H1, Small, Scale, Ty);
		if (W1 <= MaxW) return S;
		int32 Lo = 1, Hi = S.Len() - 1;
		while (Lo < Hi)
		{
			const int32 Md = (Lo + Hi + 1) / 2;
			UI.TextSize(S.Left(Md) + TEXT("..."), W1, H1, Small, Scale, Ty);
			if (W1 <= MaxW) Lo = Md; else Hi = Md - 1;
		}
		return S.Left(Lo) + TEXT("...");
	};
	for (int32 I = 0; I < Lines.Num(); ++I)
	{
		TArray<FString> P; Lines[I].ParseIntoArray(P, TEXT("|"));
		const FString Label = P.Num() >= 2 ? P[1] : FString();
		const bool bOn = I == Gen->GetMenuCursor();
		if (I < Cards)
		{
			const int32 Cx = I % Cols, Cy = I / Cols;
			const FVector2D R0(A.X + Pd + Cx * (Cw + Gap), A.Y + 104.f * Sc + Cy * (Ch + Gap)), R1 = R0 + FVector2D(Cw, Ch);
			Gen->MenuRowBoxes.Add(FBox2D(R0, R1)); Gen->MenuTrackBoxes.Add(FBox2D(ForceInit));
			Plate(R0, R1, bOn);
			// (the name big, where and when under it: the list of 2026-12-11, PR 4 takes them from the line's own fields, so a place with a
			// comma ("the wilds: Forest, 3 km from Brokenspire") is no longer cut at its first ", ")
			FString Name, Where, When;
			ARDDungeonGenerator::MenuCardParts27(Lines[I], Name, Where, When);
			const float Tx = R0.X + 14.f * Sc, MaxW = Cw - 28.f * Sc;
			UI.Text(Fit(Name, MaxW, Sc * 1.2f, ERDType::Title), bOn ? FLinearColor::White : Gold, Tx, R0.Y + 12.f * Sc, Small, Sc * 1.2f, ERDType::Title);
			if (!Where.IsEmpty()) UI.Text(Fit(Where, MaxW, Sc, ERDType::Text), bOn ? FLinearColor::White : Pale, Tx, R0.Y + 44.f * Sc, Small, Sc);
			if (!When.IsEmpty()) UI.Text(Fit(When, MaxW, Sc * 0.95f, ERDType::Text), Dim, Tx, R0.Y + 68.f * Sc, Small, Sc * 0.95f);
		}
		else
		{
			// Back, under the cards
			const float Y = A.Y + 104.f * Sc + Rows * (Ch + Gap) + 10.f * Sc;
			const FVector2D R0((A.X + B.X) * 0.5f - 160.f * Sc, Y), R1((A.X + B.X) * 0.5f + 160.f * Sc, Y + Bh);
			Gen->MenuRowBoxes.Add(FBox2D(R0, R1)); Gen->MenuTrackBoxes.Add(FBox2D(ForceInit));
			Plate(R0, R1, bOn);
			const FString T = Label.ToUpper();
			UI.TextSize(T, Tw, Th, Small, Sc * 1.3f, ERDType::Title);
			UI.Text(T, bOn ? FLinearColor::White : Pale, (R0.X + R1.X - Tw) * 0.5f, R0.Y + 10.f * Sc, Small, Sc * 1.3f, ERDType::Title);
		}
	}
	const FString Keys = Gen->GetMenuPage() == 2 ? FString(TEXT("click a save to load it      arrows  choose      Enter  load      Esc  back"))
	                                             : FString(TEXT("click the save to save over      arrows  choose      Enter  this one      Esc  back to the Save page"));
	UI.TextSize(Keys, Tw, Th, Small, Sc);
	UI.Text(Keys, Dim, (A.X + B.X - Tw) * 0.5f, B.Y - 48.f * Sc, Small, Sc);
	if (UI.Drawn) UI.Drawn->AddUnique(TEXT("menu_grid"));
}

void RDMenuDraw20(AHUD* Hud, UCanvas* Canvas, FRDUIDraw& UI, ARDDungeonGenerator* Gen, float Sc)
{
	auto Box = [Hud](const FVector2D& A, const FVector2D& B, const FLinearColor& C) { if (B.X > A.X && B.Y > A.Y) Hud->DrawRect(C, A.X, A.Y, B.X - A.X, B.Y - A.Y); };
	auto Frame = [Hud](const FVector2D& A, const FVector2D& B, const FLinearColor& C, float T)
	{
		Hud->DrawLine(A.X, A.Y, B.X, A.Y, C, T); Hud->DrawLine(B.X, A.Y, B.X, B.Y, C, T);
		Hud->DrawLine(B.X, B.Y, A.X, B.Y, C, T); Hud->DrawLine(A.X, B.Y, A.X, A.Y, C, T);
	};
	auto Board = [&UI](FName Name, const FVector2D& A, const FVector2D& B, float Sc_, float Ext)
	{
		const FRDUIArt* Ar = UI.Find(Name);
		if (!Ar) return false;
		const float Fp = FMath::Max((float)Ar->Border.X * Ar->Texture->GetSizeX(), 1.f);
		return UI.Nine(Name, A - FVector2D(Ext), B + FVector2D(Ext), Ext * 1.6f / Fp);
	};
	UFont* Small = GEngine->GetSmallFont();
	UFont* Medium = GEngine->GetMediumFont();
	const FLinearColor Gold(1.f, 0.82f, 0.35f), Dim(0.70f, 0.68f, 0.62f);
	Box(FVector2D(0, 0), FVector2D(Canvas->ClipX, Canvas->ClipY), FLinearColor(0.f, 0.f, 0.01f, 0.62f));
	const TArray<FString> Lines = Gen->GetMenuLines();
	if (Gen->IsMenuGridPage()) { RDMenuDrawGrid20(Hud, Canvas, UI, Gen, Sc, Lines); return; }
	const float W = 760.f * Sc, Rh = 58.f * Sc, Pd = 34.f * Sc;
	// (a gap where one kind of line gives way to another: the sliders, the choices, the buttons)
	auto KindOf = [&Lines](int32 I) { FString K, Rest; Lines[I].Split(TEXT("|"), &K, &Rest); return K; };
	int32 Gaps = 0;
	for (int32 I = 1; I < Lines.Num(); ++I) if (KindOf(I) != KindOf(I - 1)) ++Gaps;
	const float H = 120.f * Sc + Rh * Lines.Num() + 26.f * Sc * Gaps + 70.f * Sc;
	const FVector2D A((Canvas->ClipX - W) * 0.5f, (Canvas->ClipY - H) * 0.5f), B = A + FVector2D(W, H);
	if (!Board(TEXT("panel_wide"), A, B, Sc, 44.f * Sc))
	{
		Box(A, B, FLinearColor(0.035f, 0.04f, 0.055f, 0.95f));
		Frame(A, B, FLinearColor(0.75f, 0.65f, 0.45f, 0.9f), 2.f * Sc);
	}
	float Tw, Th;
	const TCHAR* Head = Gen->GetMenuPage() == 1 ? TEXT("OPTIONS") : Gen->GetMenuPage() == 5 ? TEXT("GAMEPLAY") : Gen->GetMenuPage() == 2 ? TEXT("LOAD A GAME") : Gen->GetMenuPage() == 3 ? TEXT("SAVE THE GAME") : Gen->GetMenuPage() == 4 ? TEXT("SAVE OVER WHICH SAVE?") : Gen->bMenuOnly20 ? TEXT("MENU") : TEXT("PAUSED");
	UI.TextSize(Head, Tw, Th, Medium, Sc * 1.6f, ERDType::Title);
	UI.Text(Head, RDMenuInk20, (A.X + B.X - Tw) * 0.5f, A.Y + 22.f * Sc, Medium, Sc * 1.6f, ERDType::Title);
	Gen->MenuRowBoxes.Reset(); Gen->MenuTrackBoxes.Reset();
	const bool bPlate = UI.Has(TEXT("button"));
	float Y = A.Y + 100.f * Sc;
	for (int32 I = 0; I < Lines.Num(); ++I)
	{
		TArray<FString> P; Lines[I].ParseIntoArray(P, TEXT("|"));
		if (P.Num() < 2) continue;
		const bool bOn = I == Gen->GetMenuCursor();
		if (I > 0 && KindOf(I) != KindOf(I - 1)) Y += 26.f * Sc;           // (the buttons below the sliders)
		const FVector2D R0(A.X + Pd, Y), R1(B.X - Pd, Y + Rh - 10.f * Sc);
		Gen->MenuRowBoxes.Add(FBox2D(R0, R1));
		if (bOn)
		{
			const FRDUIArt* Pl = UI.Find(TEXT("button"));
			if (bPlate) UI.Nine(TEXT("button"), R0 - FVector2D(4.f * Sc), R1 + FVector2D(4.f * Sc), (R1.Y - R0.Y + 8.f * Sc) / FMath::Max((float)Pl->Texture->GetSizeY(), 1.f), FLinearColor(1.25f, 1.05f, 0.7f));
			else Box(R0, R1, FLinearColor(0.36f, 0.27f, 0.10f, 0.95f));
			Frame(R0, R1, Gold, 2.f * Sc);
		}
		if (P[0] == TEXT("volume") && P.Num() >= 3)
		{
			// a slider: its label, the track, the knob, the value
			const float V = FCString::Atof(*P[2]);
			UI.Text(P[1], bOn ? FLinearColor::White : FLinearColor(0.86f, 0.84f, 0.78f), R0.X + 14.f * Sc, R0.Y + 12.f * Sc, Small, Sc * 1.2f);
			const FVector2D T0(R0.X + 300.f * Sc, (R0.Y + R1.Y) * 0.5f - 4.f * Sc), T1(R1.X - 90.f * Sc, (R0.Y + R1.Y) * 0.5f + 4.f * Sc);
			Gen->MenuTrackBoxes.Add(FBox2D(T0, T1));
			Box(T0, T1, FLinearColor(0.08f, 0.08f, 0.10f, 0.95f));
			Box(T0, FVector2D(FMath::Lerp(T0.X, T1.X, V), T1.Y), FLinearColor(0.85f, 0.62f, 0.25f));
			Frame(T0, T1, FLinearColor(0.75f, 0.65f, 0.45f, 0.9f), 1.f * Sc);
			const float Kx = FMath::Lerp(T0.X, T1.X, V);
			Box(FVector2D(Kx - 7.f * Sc, T0.Y - 9.f * Sc), FVector2D(Kx + 7.f * Sc, T1.Y + 9.f * Sc), bOn ? Gold : FLinearColor(0.85f, 0.82f, 0.75f));
			const FString Pc = FString::Printf(TEXT("%.0f%%"), V * 100.f);
			UI.TextSize(Pc, Tw, Th, Small, Sc * 1.15f, ERDType::Label);
			UI.Text(Pc, bOn ? Gold : Dim, R1.X - 14.f * Sc - Tw, R0.Y + 13.f * Sc, Small, Sc * 1.15f, ERDType::Label);
		}
		else if (P[0] == TEXT("slider") && P.Num() >= 5)
		{
			// (the list of 2026-12-26, PR 2: a slider of a few stops: its label, the track with a tick at each stop, the knob on the one chosen,
			// that one's name; the track's box from its first stop to its last)
			const int32 Stops = FMath::Max(FCString::Atoi(*P[4]), 2), At = FMath::Clamp(FCString::Atoi(*P[3]), 0, Stops - 1);
			const float V = (float)At / (Stops - 1);
			UI.Text(P[1], bOn ? FLinearColor::White : FLinearColor(0.86f, 0.84f, 0.78f), R0.X + 14.f * Sc, R0.Y + 12.f * Sc, Small, Sc * 1.2f);
			const FVector2D T0(R0.X + 240.f * Sc, (R0.Y + R1.Y) * 0.5f - 4.f * Sc), T1(R1.X - 150.f * Sc, (R0.Y + R1.Y) * 0.5f + 4.f * Sc);
			Gen->MenuTrackBoxes.Add(FBox2D(T0, T1));
			Box(T0, T1, FLinearColor(0.08f, 0.08f, 0.10f, 0.95f));
			Box(T0, FVector2D(FMath::Lerp(T0.X, T1.X, V), T1.Y), FLinearColor(0.85f, 0.62f, 0.25f));
			Frame(T0, T1, FLinearColor(0.75f, 0.65f, 0.45f, 0.9f), 1.f * Sc);
			for (int32 K = 0; K < Stops; ++K)
			{
				const float X = FMath::Lerp(T0.X, T1.X, (float)K / (Stops - 1));
				Box(FVector2D(X - 1.5f * Sc, T0.Y - 5.f * Sc), FVector2D(X + 1.5f * Sc, T1.Y + 5.f * Sc), FLinearColor(0.75f, 0.65f, 0.45f, 0.9f));
			}
			const float Kx = FMath::Lerp(T0.X, T1.X, V);
			Box(FVector2D(Kx - 7.f * Sc, T0.Y - 9.f * Sc), FVector2D(Kx + 7.f * Sc, T1.Y + 9.f * Sc), bOn ? Gold : FLinearColor(0.85f, 0.82f, 0.75f));
			UI.TextSize(P[2], Tw, Th, Small, Sc * 1.15f, ERDType::Label);
			UI.Text(P[2], bOn ? Gold : Dim, R1.X - 14.f * Sc - Tw, R0.Y + 13.f * Sc, Small, Sc * 1.15f, ERDType::Label);
		}
		else if (P[0] == TEXT("text") && P.Num() >= 2)
		{
			// (the list of 2026-11-04: "there is no way to name your own save": the name typed, a caret after it)
			Gen->MenuTrackBoxes.Add(FBox2D(ForceInit));
			UI.Text(P[1], bOn ? FLinearColor::White : FLinearColor(0.86f, 0.84f, 0.78f), R0.X + 14.f * Sc, R0.Y + 12.f * Sc, Small, Sc * 1.2f);
			const FVector2D F0(R0.X + 220.f * Sc, R0.Y + 5.f * Sc), F1(R1.X - 12.f * Sc, R1.Y - 5.f * Sc);
			Box(F0, F1, FLinearColor(0.04f, 0.04f, 0.05f, 0.95f));
			Frame(F0, F1, bOn ? Gold : FLinearColor(0.6f, 0.55f, 0.42f, 0.9f), 1.f * Sc);
			const FString V = P.Num() >= 3 ? P[2] : FString();
			const bool bCaret = bOn && FMath::Fmod((float)FPlatformTime::Seconds(), 1.f) < 0.55f;
			UI.Text(V + (bCaret ? TEXT("|") : TEXT("")), bOn ? FLinearColor::White : Dim, F0.X + 10.f * Sc, R0.Y + 12.f * Sc, Small, Sc * 1.2f);
		}
		else if (P[0] == TEXT("note"))
		{
			// (the list of 2026-11-26: a line of words about the choice above it)
			Gen->MenuTrackBoxes.Add(FBox2D(ForceInit));
			// (fitted to the row (PR #142's review: measured nowhere, the words could run past the board))
			float Nw, Nh; UI.TextSize(P[1], Nw, Nh, Small, Sc);
			const float Ns = Sc * FMath::Min(1.f, (R1.X - R0.X - 40.f * Sc) / FMath::Max(Nw, 1.f));
			UI.Text(P[1], FLinearColor(0.70f, 0.68f, 0.62f), R0.X + 24.f * Sc, R0.Y + 14.f * Sc, Small, Ns);
		}
		else if (P[0] == TEXT("choice") && P.Num() >= 3)
		{
			// (mistward4: a choice: its label, and its value between arrows (A D or a click change it))
			Gen->MenuTrackBoxes.Add(FBox2D(ForceInit));
			UI.Text(P[1], bOn ? FLinearColor::White : FLinearColor(0.86f, 0.84f, 0.78f), R0.X + 14.f * Sc, R0.Y + 12.f * Sc, Small, Sc * 1.2f);
			const FString V = FString::Printf(TEXT("<  %s  >"), *P[2]);
			UI.TextSize(V, Tw, Th, Small, Sc * 1.15f, ERDType::Label);
			UI.Text(V, bOn ? Gold : Dim, R1.X - 14.f * Sc - Tw, R0.Y + 13.f * Sc, Small, Sc * 1.15f, ERDType::Label);
		}
		else
		{
			Gen->MenuTrackBoxes.Add(FBox2D(ForceInit));
			const FString T = P[1].ToUpper();
			UI.TextSize(T, Tw, Th, Small, Sc * 1.3f, ERDType::Title);
			UI.Text(T, bOn ? FLinearColor::White : FLinearColor(0.86f, 0.84f, 0.78f), (R0.X + R1.X - Tw) * 0.5f, R0.Y + 11.f * Sc, Small, Sc * 1.3f, ERDType::Title);
		}
		Y += Rh;
	}
	const FString Keys = !Gen->bOptionsMenu ? FString(TEXT("W S  choose      A D  volume      Enter  press      mouse  click or drag      Esc  back to the game"))
	                   : Gen->GetMenuPage() == 3 ? FString(TEXT("type the save's name      Backspace  delete      Up Down  choose      click Save over (or Left Right)  your saves      Enter  save      Esc  back"))
	                   : Gen->GetMenuPage() == 4 ? FString(TEXT("W S  choose      Enter  this one      Esc  back to the Save page"))
	                   : Gen->GetMenuPage() == 1 ? FString(TEXT("W S  choose      A D  change      Enter  press      mouse  click or drag      Esc  back"))
	                   : Gen->GetMenuPage() == 5 ? FString(TEXT("W S  choose      A D  change      Esc  back          (the difficulty: the monsters met from now on)"))
	                                             : Gen->bMenuOnly20 ? FString(TEXT("W S  choose      Enter  press      mouse  click      Esc  back"))
		                                             : FString(TEXT("W S  choose      Enter  press      mouse  click      Esc  back to the game"));
	UI.TextSize(Keys, Tw, Th, Small, Sc);
	UI.Text(Keys, Dim, (A.X + B.X - Tw) * 0.5f, B.Y - 48.f * Sc, Small, Sc);
}

