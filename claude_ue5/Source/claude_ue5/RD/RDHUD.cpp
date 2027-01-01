#include "RD/RDHUD.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDMonster.h"
#include "RD/RDArmour35.h"
#include "RD/RDCombat.h"
#include "RD/RDSection.h"
#include "RD/RDMistward.h"
#include "Engine/Texture2D.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

static const FLinearColor RoomLit(0.80f, 0.69f, 0.50f, 0.95f);
static const FLinearColor RoomDim(0.30f, 0.32f, 0.36f, 0.55f);
static const FLinearColor HallLit(0.58f, 0.52f, 0.42f, 0.95f);
static const FLinearColor HallDim(0.24f, 0.26f, 0.29f, 0.50f);
static const FLinearColor RDCyan(0.43f, 0.88f, 1.0f, 1.f);
static const FLinearColor RDInk(0.92f, 0.86f, 0.72f, 1.f);

/** floor colour of a room in the miniature */
static FLinearColor RDFloor(ERDRoomKind K, bool bCorridor)
{
	if (bCorridor) return FLinearColor(0.33f, 0.31f, 0.29f);
	switch (K)
	{
	case ERDRoomKind::Hall: return FLinearColor(0.62f, 0.55f, 0.42f); case ERDRoomKind::Barracks: return FLinearColor(0.50f, 0.46f, 0.40f);
	case ERDRoomKind::Prison: return FLinearColor(0.38f, 0.40f, 0.45f); case ERDRoomKind::Torture: return FLinearColor(0.47f, 0.30f, 0.28f);
	case ERDRoomKind::Storeroom: return FLinearColor(0.52f, 0.44f, 0.32f); case ERDRoomKind::Armory: return FLinearColor(0.45f, 0.48f, 0.53f);
	case ERDRoomKind::Kitchen: return FLinearColor(0.58f, 0.48f, 0.36f); case ERDRoomKind::Library: return FLinearColor(0.49f, 0.38f, 0.30f);
	case ERDRoomKind::Chapel: return FLinearColor(0.61f, 0.59f, 0.51f); case ERDRoomKind::Crypt: return FLinearColor(0.36f, 0.39f, 0.37f);
	case ERDRoomKind::Treasury: return FLinearColor(0.66f, 0.56f, 0.27f); case ERDRoomKind::GuardRoom: return FLinearColor(0.48f, 0.44f, 0.38f);
	case ERDRoomKind::Forge: return FLinearColor(0.54f, 0.35f, 0.24f);
	// (mistward's special rooms: each its own tint on the map)
	case ERDRoomKind::Shrine: return FLinearColor(0.62f, 0.58f, 0.70f); case ERDRoomKind::HealFountain: return FLinearColor(0.62f, 0.38f, 0.40f);
	case ERDRoomKind::SpeedFountain: return FLinearColor(0.42f, 0.58f, 0.40f); case ERDRoomKind::ManaFountain: return FLinearColor(0.36f, 0.44f, 0.66f);
	case ERDRoomKind::Arena: return FLinearColor(0.60f, 0.40f, 0.24f); case ERDRoomKind::TrapGauntlet: return FLinearColor(0.52f, 0.30f, 0.34f);
	case ERDRoomKind::Vault: return FLinearColor(0.70f, 0.60f, 0.30f); case ERDRoomKind::ThroneRoom: return FLinearColor(0.58f, 0.32f, 0.46f);
	case ERDRoomKind::VehicleHall: return FLinearColor(0.60f, 0.47f, 0.20f);
	default: return FLinearColor(0.40f, 0.38f, 0.35f);
	}
}

static FLinearColor RDShade(const FLinearColor& C, float K, float A = 1.f) { return FLinearColor(C.R * K, C.G * K, C.B * K, A); }

void ARDHUD::Box(const FVector2D& A, const FVector2D& B, const FLinearColor& C)
{
	if (B.X <= A.X || B.Y <= A.Y) return;
	DrawRect(C, A.X, A.Y, B.X - A.X, B.Y - A.Y);
}

void ARDHUD::Frame(const FVector2D& A, const FVector2D& B, const FLinearColor& C, float T)
{
	DrawLine(A.X, A.Y, B.X, A.Y, C, T); DrawLine(B.X, A.Y, B.X, B.Y, C, T);
	DrawLine(B.X, B.Y, A.X, B.Y, C, T); DrawLine(A.X, B.Y, A.X, A.Y, C, T);
}

bool ARDHUD::Board(FName Name, const FVector2D& A, const FVector2D& B, float Sc, float Ext)
{
	const FRDUIArt* Ar = UI.Find(Name);
	if (!Ar) return false;
	// (its frame 1.6 Ext thick on the screen, whatever the picture's size: it reaches 0.6 Ext over what is in it)
	const float Fp = FMath::Max((float)Ar->Border.X * Ar->Texture->GetSizeX(), 1.f);
	return UI.Nine(Name, A - FVector2D(Ext), B + FVector2D(Ext), Ext * 1.6f / Fp);
}

bool ARDHUD::Strip(FName Name, const FVector2D& A, const FVector2D& B, const FLinearColor& Tint)
{
	const FRDUIArt* Ar = UI.Find(Name);
	return Ar && UI.Nine(Name, A, B, (float)(B.Y - A.Y) / FMath::Max((float)Ar->Texture->GetSizeY(), 1.f), Tint);
}

FName ARDHUD::WeaponIcon(int32 I) const
{
	return Gen && Gen->Weapons.IsValidIndex(I) ? Gen->Weapons[I].Icon : NAME_None;
}

FName ARDHUD::ItemIcon(FName Item) const
{
	const int32 Ix = Gen ? Gen->FindItem(Item) : -1;
	// (the list of 2026-12-17, PR 22: a rolled resistance potion its first type's bottle, once its picture is in; else its family's)
	if (Ix >= 0 && Gen->PotionFamily29(Item) >= 0)
		if (const FName Pi29 = Gen->PotionIcon29(Item); !Pi29.IsNone() && UI.Has(Pi29)) return Pi29;
	// (the list of 2026-12-17, PR 23: a rolled ward its first type's rune stone, once its picture is in; else its family's)
	if (Ix >= 0 && Gen->WardFamily29(Item) >= 0)
		if (const FName Wi29 = Gen->WardIcon29(Item); !Wi29.IsNone() && UI.Has(Wi29)) return Wi29;
	return Ix >= 0 ? Gen->Items[Ix].Icon : NAME_None;
}

void ARDHUD::DrawPlayerArrow(const FVector2D& P, float Yaw, float Size)
{
	const float R = FMath::DegreesToRadians(Yaw);
	const FVector2D F(FMath::Cos(R), FMath::Sin(R)), Rt(-F.Y, F.X);
	const FVector2D Tip = P + F * Size, L = P - F * Size * 0.6f + Rt * Size * 0.6f, Rr = P - F * Size * 0.6f - Rt * Size * 0.6f;
	const FLinearColor C(1.f, 0.47f, 0.67f, 1.f);
	// filled by fanning lines, then outlined
	for (float U = 0.f; U <= 1.f; U += 0.08f) DrawLine(Tip.X, Tip.Y, FMath::Lerp(L.X, Rr.X, U), FMath::Lerp(L.Y, Rr.Y, U), C, 2.f);
	DrawLine(Tip.X, Tip.Y, L.X, L.Y, FLinearColor::White, 2.f); DrawLine(Tip.X, Tip.Y, Rr.X, Rr.Y, FLinearColor::White, 2.f);
	DrawLine(L.X, L.Y, Rr.X, Rr.Y, FLinearColor::White, 2.f);
}

void ARDHUD::DrawDungeon(const FVector2D& S0, const FVector2D& S1, TFunctionRef<FVector2D(const FVector2D&)> ToS, float Tp, bool bOnlyDiscovered, bool bLabels, float Sc)
{
	const float TS = Gen->TileSize;
	const float Now = GetWorld()->GetTimeSeconds();
	UFont* Small = GEngine->GetSmallFont();
	// (a screen rectangle from two world corners, clipped to the map's frame)
	auto Rc = [&](const FVector2D& Wa, const FVector2D& Wb, float Grow, const FLinearColor& C)
	{
		const FVector2D A = ToS(Wa), B = ToS(Wb);
		const FVector2D Lo(FMath::Max(FMath::Min(A.X, B.X) - Grow, S0.X), FMath::Max(FMath::Min(A.Y, B.Y) - Grow, S0.Y));
		const FVector2D Hi(FMath::Min(FMath::Max(A.X, B.X) + Grow, S1.X), FMath::Min(FMath::Max(A.Y, B.Y) + Grow, S1.Y));
		Box(Lo, Hi, C);
	};
	auto Dot = [&](const FVector2D& W, float Half, const FLinearColor& C)
	{
		const FVector2D Q = ToS(W);
		Box(FVector2D(FMath::Max(Q.X - Half, S0.X), FMath::Max(Q.Y - Half, S0.Y)), FVector2D(FMath::Min(Q.X + Half, S1.X), FMath::Min(Q.Y + Half, S1.Y)), C);
	};
	auto Shown = [&](const FRDMapRect& R) { return R.bDiscovered || !bOnlyDiscovered; };
	const float Wall = FMath::Clamp(Tp * 0.24f, 1.5f, 7.f);
	// ---- walls: every room and hallway grown by the wall's thickness, under all the floors (so doorways stay open)
	for (const auto& KV : Gen->MapData)
		for (const FRDMapRect& R : KV.Value.Rects)
			if (Shown(R)) Rc(FVector2D(R.Min) * TS, FVector2D(R.Max) * TS, Wall, R.bDiscovered ? FLinearColor(0.10f, 0.09f, 0.08f, 1.f) : FLinearColor(0.09f, 0.10f, 0.12f, 0.8f));
	// ---- floors: hallways first, the rooms over them
	for (int32 Pass = 0; Pass < 2; ++Pass)
		for (const auto& KV : Gen->MapData)
			for (const FRDMapRect& R : KV.Value.Rects)
			{
				if (!Shown(R) || R.bCorridor != (Pass == 0)) continue;
				const FVector2D Wa = FVector2D(R.Min) * TS, Wb = FVector2D(R.Max) * TS;
				if (!R.bDiscovered) { Rc(Wa, Wb, 0.f, R.bCorridor ? FLinearColor(0.16f, 0.17f, 0.19f, 0.9f) : FLinearColor(0.20f, 0.21f, 0.24f, 0.9f)); continue; }
				const FLinearColor F = RDFloor(R.Kind, R.bCorridor);
				Rc(Wa, Wb, 0.f, F);
				// paving joints: one a tile
				if (Tp >= 6.f)
				{
					const FLinearColor J = RDShade(F, 0.72f, 0.55f);
					for (int32 X = R.Min.X + 1; X < R.Max.X; ++X) Rc(FVector2D(X * TS, R.Min.Y * TS), FVector2D(X * TS, R.Max.Y * TS), 0.5f, J);
					for (int32 Y = R.Min.Y + 1; Y < R.Max.Y; ++Y) Rc(FVector2D(R.Min.X * TS, Y * TS), FVector2D(R.Max.X * TS, Y * TS), 0.5f, J);
				}
				if (!R.bCorridor)
				{
					// light falls from the top left: a lit edge under the north and west walls, their shadow by the south and east ones
					const FVector2D A = ToS(Wa), B = ToS(Wb);
					const FVector2D Lo(FMath::Min(A.X, B.X), FMath::Min(A.Y, B.Y)), Hi(FMath::Max(A.X, B.X), FMath::Max(A.Y, B.Y));
					const float E = FMath::Max(1.5f, Wall * 0.6f);
					auto Clip = [&](FVector2D P0, FVector2D P1, const FLinearColor& C) { Box(FVector2D(FMath::Max(P0.X, S0.X), FMath::Max(P0.Y, S0.Y)), FVector2D(FMath::Min(P1.X, S1.X), FMath::Min(P1.Y, S1.Y)), C); };
					Clip(Lo, FVector2D(Hi.X, Lo.Y + E * 1.6f), RDShade(F, 0.55f, 0.75f)); Clip(Lo, FVector2D(Lo.X + E * 1.6f, Hi.Y), RDShade(F, 0.62f, 0.6f));
					Clip(FVector2D(Lo.X, Hi.Y - E), Hi, RDShade(F, 1.35f, 0.55f)); Clip(FVector2D(Hi.X - E, Lo.Y), Hi, RDShade(F, 1.25f, 0.45f));
				}
			}
	// ---- what stands in the rooms she has seen: torches, chests; the doors
	auto Seen = [&](const FRDSectionMap& M, const FVector2D& W, float Pad)
	{
		for (const FRDMapRect& R : M.Rects)
			if (R.bDiscovered && W.X >= R.Min.X * TS - Pad && W.Y >= R.Min.Y * TS - Pad && W.X <= R.Max.X * TS + Pad && W.Y <= R.Max.Y * TS + Pad) return true;
		return false;
	};
	for (const auto& KV : Gen->MapData)
	{
		const FRDSectionMap& M = KV.Value;
		if (Tp >= 4.f)
		{
			int32 I = 0;
			for (const FVector2D& T : M.Torches)
			{
				++I;
				if (!Seen(M, T, 30.f)) continue;
				const float Fl = 0.75f + 0.25f * FMath::Sin(Now * 9.f + I * 1.7f);
				Dot(T, Tp * 0.55f, FLinearColor(1.f, 0.55f, 0.15f, 0.13f * Fl)); Dot(T, Tp * 0.28f, FLinearColor(1.f, 0.62f, 0.2f, 0.22f * Fl));
				Dot(T, FMath::Max(1.2f, Tp * 0.09f), FLinearColor(1.f, 0.85f, 0.45f, 0.95f));
			}
			for (const FVector2D& C : M.Chests)
			{
				if (!Seen(M, C, 0.f)) continue;
				const float H = FMath::Max(1.6f, Tp * 0.17f);
				Dot(C, H + 1.f, FLinearColor(0.16f, 0.10f, 0.05f, 1.f)); Dot(C, H, FLinearColor(0.56f, 0.36f, 0.14f, 1.f)); Dot(C, FMath::Max(0.8f, H * 0.35f), FLinearColor(0.95f, 0.78f, 0.3f, 1.f));
			}
		}
		for (const FVector2D& D : M.Doors)
		{
			if (bOnlyDiscovered && !Seen(M, D, TS)) continue;
			const float H = FMath::Max(2.f, Tp * 0.26f);
			Dot(D, H + 1.f, FLinearColor(0.12f, 0.07f, 0.03f, 1.f)); Dot(D, H, FLinearColor(0.60f, 0.36f, 0.14f, 1.f));
		}
		// a section that was just generated
		const float Age = Now - M.GeneratedTime;
		if (M.GeneratedTime >= 0.f && Age < 4.f)
		{
			const FIntPoint T0 = Gen->SectionMinTile(M.Coord);
			Rc(FVector2D(T0) * TS, FVector2D(T0 + FIntPoint(Gen->SectionTiles)) * TS, 0.f, FLinearColor(RDCyan.R, RDCyan.G, RDCyan.B, 0.22f * (1.f - Age / 4.f)));
		}
	}
	// ---- the rooms' names
	if (bLabels)
		for (const auto& KV : Gen->MapData)
			for (const FRDMapRect& R : KV.Value.Rects)
			{
				if (!R.bDiscovered || R.bCorridor || R.Kind == ERDRoomKind::Junction) continue;
				if (!Gen->IsRoomNamed25(KV.Key, (int32)(&R - KV.Value.Rects.GetData()))) continue;          // (the list of 2026-12-07: once she has been in it)
				const FVector2D A = ToS(FVector2D(R.Min) * TS), B = ToS(FVector2D(R.Max) * TS);
				const FVector2D Lo(FMath::Min(A.X, B.X), FMath::Min(A.Y, B.Y)), Hi(FMath::Max(A.X, B.X), FMath::Max(A.Y, B.Y));
				FString N = Gen->RoomName34(R.Kind);
				float Tw, Th; UI.TextSize(N, Tw, Th, Small, Sc * 0.95f);
				if (Tw >= Hi.X - Lo.X - 6.f) { N = KindCode(R.Kind); UI.TextSize(N, Tw, Th, Small, Sc * 0.95f); }
				if (Tw >= Hi.X - Lo.X - 2.f || Th >= Hi.Y - Lo.Y) continue;
				const FVector2D P((Lo.X + Hi.X - Tw) * 0.5f, (Lo.Y + Hi.Y - Th) * 0.5f);
				Box(P - FVector2D(4.f * Sc, 1.f * Sc), P + FVector2D(Tw + 4.f * Sc, Th + 1.f * Sc), FLinearColor(0.04f, 0.035f, 0.03f, 0.62f));
				UI.Text(N, FLinearColor(1.f, 0.94f, 0.78f), P.X, P.Y, Small, Sc * 0.95f);
			}
}

void ARDHUD::DrawCombat(float Sc)
{
	URDCombatComponent* Cb = Gen->GetPlayerCombat();
	if (!Cb) return;
	UFont* Small = GEngine->GetSmallFont();
	UFont* Medium = GEngine->GetMediumFont();
	const float Now = GetWorld()->GetTimeSeconds();
	const APawn* P = GetOwningPawn();
	const FVector L = P ? P->GetActorLocation() : FVector::ZeroVector;
	const bool bPad = Gen->bCasterControls && Cb->IsUsingGamepad();
	// ---- she was just hurt: the edges of the view flash red
	const float Hurt = Now - Cb->LastHurtTime;
	if (Hurt < 0.5f)
	{
		const FLinearColor C(0.85f, 0.05f, 0.03f, 0.34f * (1.f - Hurt / 0.5f));
		const float E = 46.f * Sc;
		Box(FVector2D(0, 0), FVector2D(Canvas->ClipX, E), C); Box(FVector2D(0, Canvas->ClipY - E), FVector2D(Canvas->ClipX, Canvas->ClipY), C);
		Box(FVector2D(0, E), FVector2D(E, Canvas->ClipY - E), C); Box(FVector2D(Canvas->ClipX - E, E), FVector2D(Canvas->ClipX, Canvas->ClipY - E), C);
	}
	// ---- mistward5: autoplay's line at the top (its time left, what it does, how to take over)
	// (not under the reel of 2026-11-18's caption, which stands where it does and says autoplay plays her)
	if (Gen->IsAutoplaying() && Gen->ReelCaptionTitle.IsEmpty())
	{
		const float Left = Gen->GetAutoplayLeft();
		const FString T = Left >= 0.f ? FString::Printf(TEXT("AUTOPLAY  %d:%02d    %s    any key takes over"), (int32)Left / 60, (int32)Left % 60, *Gen->AutoplayDoing.ToUpper())
		                              : FString::Printf(TEXT("AUTOPLAY    %s    any key takes over"), *Gen->AutoplayDoing.ToUpper());
		float Tw, Th; UI.TextSize(T, Tw, Th, Small, Sc * 1.1f, ERDType::Label);
		const FVector2D A((Canvas->ClipX - Tw) * 0.5f - 14.f * Sc, 14.f * Sc);
		Box(A, A + FVector2D(Tw + 28.f * Sc, Th + 12.f * Sc), FLinearColor(0.02f, 0.03f, 0.05f, 0.7f));
		UI.Text(T, FLinearColor(0.75f, 0.9f, 1.f), A.X + 14.f * Sc, A.Y + 6.f * Sc, Small, Sc * 1.1f, ERDType::Label);
	}
	// ---- a bar over each monster in the fight
	for (const ARDMonster* Mo : Gen->GetMonsters())
	{
		if (!Mo || Mo->IsDead() || (!Mo->IsAggro() && Now - Mo->LastHurtTime > 6.f)) continue;
		if (FVector::Dist2D(Mo->GetActorLocation(), L) > 2400.f) continue;
		const FVector S = Project(Mo->GetActorLocation() + FVector(0, 0, Mo->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 34.f), false);
		if (S.Z <= 0.f || S.X < 0.f || S.Y < 0.f || S.X > Canvas->ClipX || S.Y > Canvas->ClipY) continue;
		const float W = 96.f * Sc, H = 8.f * Sc, F = Mo->GetHealth() / FMath::Max(Mo->GetMaxHealth(), 1.f);
		const FVector2D A(S.X - W * 0.5f, S.Y - H);
		Box(A - FVector2D(2.f), A + FVector2D(W + 2.f, H + 2.f), FLinearColor(0.02f, 0.02f, 0.02f, 0.8f));
		Box(A, A + FVector2D(W * F, H), F > 0.5f ? FLinearColor(0.85f, 0.2f, 0.14f) : FLinearColor(0.95f, 0.45f, 0.1f));
		// (level 5: the gallery's name; cursed, slowed or burning: a mark after it)
		const FString Nm = Mo->Title.IsEmpty() ? Mo->MonsterName.ToString().Replace(TEXT("_"), TEXT(" ")) : Mo->Title;
		FString Marks;
		if (Mo->GetCurseShare() > 0.f || Mo->HasAnyCurse11()) Marks += TEXT("  CURSED");
		if (Mo->IsAfraid()) Marks += TEXT("  AFRAID");
		if (Mo->IsSilenced()) Marks += TEXT("  SILENCED");
		if (Mo->GetSlowShare() > 0.f) Marks += TEXT("  SLOWED");
		if (Mo->IsBurning()) Marks += TEXT("  BURNING");
		// (the list of 2026-12-17, PR 15: its resistance or weakness to each type she has hit it with; none with rd.Resist29 0)
		const FString Rm29 = Mo->ResistMarks29();
		// (mistward5, the user's of 2026-11-01: its name and its bar only, no hit points)
		const FString St35 = Mo->StateWords35();          // (the list of 2026-12-31: poisoned, asleep, paralysed, confused)
		const FString N = Gen->bNameOnlyBars ? Nm.ToUpper() + St35 + Rm29 : FString::Printf(TEXT("%s  %.0f%s%s%s"), *Nm.ToUpper(), Mo->GetHealth(), *Marks, *St35, *Rm29);
		float Tw, Th; UI.TextSize(N, Tw, Th, Small, Sc, ERDType::Label);
		UI.Text(N, RDInk, S.X - Tw * 0.5f, A.Y - Th - 3.f * Sc, Small, Sc, ERDType::Label);
	}
	// ---- the list of 2026-11-11: Mark of the Hunted: its mark drawn over walls (at the screen's edge when it is behind her)
	HuntedMarkDrawn = FVector::ZeroVector;
	if (const ARDMonster* Hm = Gen->GetHuntedMark(); Hm && !Hm->IsDead())
	{
		FVector S = Project(Hm->GetActorLocation() + FVector(0, 0, Hm->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 10.f), false);
		const bool bBehind = S.Z <= 0.f;
		FVector2D Hp(S.X, S.Y);
		if (bBehind) Hp = FVector2D(Canvas->ClipX - Hp.X, Canvas->ClipY - 40.f * Sc);
		Hp.X = FMath::Clamp(Hp.X, 30.f * Sc, Canvas->ClipX - 30.f * Sc); Hp.Y = FMath::Clamp(Hp.Y, 30.f * Sc, Canvas->ClipY - 30.f * Sc);
		HuntedMarkDrawn = FVector(Hp.X, Hp.Y, bBehind ? 2.f : 1.f);
		const float R = 16.f * Sc;
		const FLinearColor Mc(1.f, 0.25f, 0.12f, 0.95f);
		DrawLine(Hp.X - R, Hp.Y, Hp.X, Hp.Y - R, Mc, 2.5f * Sc); DrawLine(Hp.X, Hp.Y - R, Hp.X + R, Hp.Y, Mc, 2.5f * Sc);
		DrawLine(Hp.X + R, Hp.Y, Hp.X, Hp.Y + R, Mc, 2.5f * Sc); DrawLine(Hp.X, Hp.Y + R, Hp.X - R, Hp.Y, Mc, 2.5f * Sc);
		float Tw, Th; UI.TextSize(TEXT("HUNTED"), Tw, Th, Small, Sc * 0.9f, ERDType::Label);
		UI.Text(TEXT("HUNTED"), Mc, Hp.X - Tw * 0.5f, Hp.Y + R + 2.f * Sc, Small, Sc * 0.9f, ERDType::Label);
	}
	// ---- level 5: her allies (green bars, the time they have left)
	for (const ARDMonster* Mo : Gen->GetAllies())
	{
		if (FVector::Dist2D(Mo->GetActorLocation(), L) > 2400.f) continue;
		const FVector S = Project(Mo->GetActorLocation() + FVector(0, 0, Mo->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 34.f), false);
		if (S.Z <= 0.f || S.X < 0.f || S.Y < 0.f || S.X > Canvas->ClipX || S.Y > Canvas->ClipY) continue;
		const float W = 96.f * Sc, H = 8.f * Sc, F = Mo->GetHealth() / FMath::Max(Mo->GetMaxHealth(), 1.f);
		const FVector2D A(S.X - W * 0.5f, S.Y - H);
		Box(A - FVector2D(2.f), A + FVector2D(W + 2.f, H + 2.f), FLinearColor(0.02f, 0.02f, 0.02f, 0.8f));
		Box(A, A + FVector2D(W * F, H), FLinearColor(0.25f, 0.85f, 0.35f));
		const FString Nm = Mo->Title.IsEmpty() ? Mo->MonsterName.ToString().Replace(TEXT("_"), TEXT(" ")) : Mo->Title;
		const FString N = Mo->GetAllyTimeLeft() > 0.f ? FString::Printf(TEXT("ALLY  %s  %.0fs"), *Nm.ToUpper(), FMath::CeilToFloat(Mo->GetAllyTimeLeft())) : FString::Printf(TEXT("ALLY  %s"), *Nm.ToUpper());
		float Tw, Th; UI.TextSize(N, Tw, Th, Small, Sc, ERDType::Label);
		UI.Text(N, FLinearColor(0.6f, 1.f, 0.65f), S.X - Tw * 0.5f, A.Y - Th - 3.f * Sc, Small, Sc, ERDType::Label);
	}
	// ---- the damage numbers float up from where a blow landed
	for (const ARDDungeonGenerator::FHitText& T : Gen->HitTexts)
	{
		const float Age = Now - T.Time;
		if (Age < 0.f || Age > 1.1f) continue;
		const FVector S = Project(T.At + FVector(0, 0, 70.f * Age), false);
		if (S.Z <= 0.f) continue;
		const FString N = FString::Printf(TEXT("%s%.0f"), T.bOnPlayer ? TEXT("-") : TEXT(""), T.Amount);
		const float K = Sc * (T.bOnPlayer ? 1.7f : 1.9f);
		float Tw, Th; UI.TextSize(N, Tw, Th, Medium, K, ERDType::Title);
		const float Al = FMath::Clamp(1.6f - Age * 1.5f, 0.f, 1.f);
		UI.Text(N, FLinearColor(0.f, 0.f, 0.f, Al * 0.8f), S.X - Tw * 0.5f + 2.f, S.Y - Th + 2.f, Medium, K, ERDType::Title);
		// (the list of 2026-12-17, PR 14: a typed hit's number in its type's colour)
		FLinearColor Nc = T.bOnPlayer ? FLinearColor(1.f, 0.25f, 0.2f, Al) : FLinearColor(1.f, 0.9f, 0.35f, Al);
		if (T.Type29 != ERDDamageType::None) { Nc = RDDamageTypeColour(T.Type29); Nc.A = Al; }
		UI.Text(N, Nc, S.X - Tw * 0.5f, S.Y - Th, Medium, K, ERDType::Title);
	}
	// ---- the list of 2026-11-22's caves, phase 13: her breath under a flooded tunnel's water (a bar over the quick bar while it is not
	// full; red and pulsing when it is gone and the water takes her hit points)
	if (Cb->IsUnderWater16() || Cb->GetBreathLeft16() < Cb->GetBreathMax16() - 0.05f)
	{
		const float Bf = FMath::Clamp(Cb->GetBreathLeft16() / FMath::Max(Cb->GetBreathMax16(), 0.1f), 0.f, 1.f);
		const float Bw = 360.f * Sc, Bh2 = 22.f * Sc;
		const FVector2D B0((Canvas->ClipX - Bw) * 0.5f, Canvas->ClipY - 150.f * Sc), B1 = B0 + FVector2D(Bw, Bh2);
		const bool bOut = Bf <= 0.f;
		const float Pulse = bOut ? 0.6f + 0.4f * FMath::Sin(Now * 9.f) : 1.f;
		Box(B0, B1, FLinearColor(0.02f, 0.05f, 0.08f, 0.85f));
		Box(B0 + FVector2D(2.f), FVector2D(B0.X + 2.f + (Bw - 4.f) * Bf, B1.Y - 2.f), FLinearColor(0.35f, 0.75f, 0.95f, 0.95f));
		Frame(B0, B1, bOut ? FLinearColor(1.f, 0.3f, 0.25f, Pulse) : FLinearColor(0.6f, 0.85f, 1.f, 0.9f), 1.5f * Sc);
		const FString Bt = bOut ? FString(TEXT("NO BREATH: GET OUT OF THE WATER")) : FString::Printf(TEXT("BREATH  %.0f s"), FMath::CeilToFloat(Cb->GetBreathLeft16()));
		float Btw, Bth; UI.TextSize(Bt, Btw, Bth, Small, Sc, ERDType::Label);
		UI.Text(Bt, FLinearColor::White, (B0.X + B1.X - Btw) * 0.5f, (B0.Y + B1.Y - Bth) * 0.5f, Small, Sc, ERDType::Label);
	}
	// ---- status panel (bottom right): hit points (and mana), the weapons with their damage, kills
	{
		const bool bDex = Cb->GetMaxMana() <= 0.f && Cb->GetMaxDexEnergy() > 0.f;          // (mistward6: the Rogue's energy in the mana bar's place)
		const bool bMana = Cb->GetMaxMana() > 0.f || bDex;
		// (level 4's painted bars are framed: taller rows; its board reaches beyond the panel, so the panel sits further in)
		const bool bArtBars = UI.Has(TEXT("bar_health"));
		const float Bh = 44.f * Sc;                       // (a painted bar's height)
		const float Mb = bMana ? (bArtBars ? Bh + 2.f * Sc : 30.f * Sc) : 0.f;   // (the mana bar's room)
		const float Hx = bArtBars ? Bh - 30.f * Sc : 0.f;    // (the hit points bar's extra room)
		const float Ext = UI.Has(TEXT("panel_wide")) ? 28.f * Sc : 0.f;
		const float W = 400.f * Sc, H = 176.f * Sc + Mb + Hx, Mg = 24.f * Sc + Ext, Pd = 14.f * Sc;
		const FVector2D A(Canvas->ClipX - Mg - W, Canvas->ClipY - Mg - H), B = A + FVector2D(W, H);
		// what is on her (potions, food): a chip each over the panel, with the seconds left
		{
			float X = B.X;
			const TArray<URDCombatComponent::FEffect>& Ef = Cb->GetEffects();
			for (int32 I = Ef.Num() - 1; I >= 0; --I)
			{
				const URDCombatComponent::FEffect& E = Ef[I];
				const bool bSpeed = E.Kind == ERDItemKind::Speed, bWarm = E.Kind == ERDItemKind::Warmth, bCool = E.Kind == ERDItemKind::Cooling;
				const FString T = URDCombatComponent::EffectWords15(E, Cb->GetMaxHealth(), true);          // (one wording for every reader: PR #109's review)
				const FName Ic = Cb->EffectIcon15(E);
				float Tw, Th; UI.TextSize(T, Tw, Th, Small, Sc, ERDType::Label);
				const float Iw = UI.Has(Ic) ? Th + 14.f * Sc : 0.f;           // (its picture before the text)
				const float Up = Ext * 1.6f;
				const FVector2D C1(X, A.Y - 8.f * Sc - Up), C0(X - Tw - 16.f * Sc - Iw, A.Y - 8.f * Sc - Th - 8.f * Sc - Up);
				// (a warm buff in amber, a cool one in pale blue: not the regeneration's green (PR #109's review))
				Box(C0, C1, bSpeed || bCool ? FLinearColor(0.10f, 0.22f, 0.30f, 0.85f) : bWarm ? FLinearColor(0.30f, 0.18f, 0.06f, 0.85f) : FLinearColor(0.12f, 0.26f, 0.12f, 0.85f));
				Frame(C0, C1, bSpeed ? RDCyan : bCool ? FLinearColor(0.6f, 0.85f, 1.f) : bWarm ? FLinearColor(1.f, 0.7f, 0.3f) : FLinearColor(0.45f, 0.9f, 0.45f), 1.f * Sc);
				if (Iw > 0.f) UI.Fit(Ic, C0 + FVector2D(4.f * Sc, -6.f * Sc), FVector2D(C0.X + Iw, C1.Y + 6.f * Sc));
				UI.Text(T, FLinearColor::White, C0.X + 8.f * Sc + Iw, C0.Y + 4.f * Sc, Small, Sc, ERDType::Label);
				X = C0.X - 8.f * Sc;
			}
			// (level 5: her spells on her, and what the monsters did to her: a chip each, a row above the potions')
			const TArray<FString> Buffs = Cb->GetBuffLines();
			float Bx = B.X;
			const float Up = Ext * 1.6f + (Ef.Num() > 0 ? 40.f * Sc : 0.f);
			for (const FString& Bl : Buffs)
			{
				TArray<FString> Q; Bl.ParseIntoArray(Q, TEXT("|"));
				if (Q.Num() < 3) continue;
				const bool bGood = Q[2] == TEXT("1");
				const FString T = FCString::Atof(*Q[1]) > 0.f ? FString::Printf(TEXT("%s  %.0fs"), *Q[0], FMath::CeilToFloat(FCString::Atof(*Q[1]))) : Q[0];          // (one without a time of its own: none shown)
				float Tw, Th; UI.TextSize(T, Tw, Th, Small, Sc, ERDType::Label);
				const FVector2D C1(Bx, A.Y - 8.f * Sc - Up), C0(Bx - Tw - 16.f * Sc, A.Y - 8.f * Sc - Th - 8.f * Sc - Up);
				Box(C0, C1, bGood ? FLinearColor(0.16f, 0.12f, 0.30f, 0.85f) : FLinearColor(0.32f, 0.08f, 0.08f, 0.85f));
				Frame(C0, C1, bGood ? FLinearColor(0.75f, 0.6f, 1.f) : FLinearColor(1.f, 0.4f, 0.3f), 1.f * Sc);
				UI.Text(T, FLinearColor::White, C0.X + 8.f * Sc, C0.Y + 4.f * Sc, Small, Sc, ERDType::Label);
				Bx = C0.X - 8.f * Sc;
			}
		}
		if (!Board(TEXT("panel_wide"), A, B, Sc, Ext))
		{
			Box(A, B, FLinearColor(0.04f, 0.05f, 0.07f, 0.78f));
			Frame(A, B, FLinearColor(0.75f, 0.65f, 0.45f, 0.9f), 2.f * Sc);
		}
		const float In = Ext > 0.f ? 18.f * Sc : 0.f;      // (clear of the board's corner ornaments)
		UI.Text(Gen->PlayerTitle, RDInk, A.X + Pd + In, A.Y + 9.f * Sc, Small, Sc * 1.1f, ERDType::Title);
		const FString Kl = FString::Printf(TEXT("KILLS  %d"), Cb->Kills);
		float Tw, Th; UI.TextSize(Kl, Tw, Th, Small, Sc * 1.1f, ERDType::Label);
		UI.Text(Kl, RDInk, B.X - Pd - In - Tw, A.Y + 9.f * Sc, Small, Sc * 1.1f, ERDType::Label);
		// (a painted bar: its frame Bh tall, its fill inside; the text goes in its open part)
		auto ArtBar = [&](FName Fr0, FName Fill, float Y0, float F, const FLinearColor& FillTint, const FLinearColor& FrameTint, FVector2D& I0, FVector2D& I1)
		{
			const FRDUIArt* Ar = UI.Find(Fr0);
			const FVector2D F0(A.X + Pd - 6.f * Sc, Y0), F1(B.X - Pd + 6.f * Sc, Y0 + Bh);
			const float Px = Bh / FMath::Max((float)Ar->Texture->GetSizeY(), 1.f);
			UI.Bar(Fr0, Fill, F0, F1, Px, F, FillTint, FrameTint);
			UI.InnerBox(Fr0, F0, F1, Px, I0, I1);
		};
		// hit points
		const float Fr = Cb->GetHealth() / FMath::Max(Cb->GetMaxHealth(), 1.f);
		FVector2D H0(A.X + Pd, A.Y + 36.f * Sc), H1(B.X - Pd, A.Y + 64.f * Sc);
		if (bArtBars)
		{
			// (low: the fill pulses)
			const float Lo = Fr < 0.25f ? 0.75f + 0.25f * FMath::Sin(Now * 8.f) : 1.f;
			ArtBar(TEXT("bar_health"), TEXT("fill_health"), A.Y + 30.f * Sc, Fr, FLinearColor(Lo, Lo, Lo), FLinearColor::White, H0, H1);
		}
		else
		{
			Box(H0, H1, FLinearColor(0.10f, 0.03f, 0.03f, 0.95f));
			const FLinearColor Hc = Fr > 0.5f ? FLinearColor(0.20f, 0.72f, 0.26f) : Fr > 0.25f ? FLinearColor(0.90f, 0.62f, 0.12f) : FLinearColor(0.88f, 0.16f, 0.12f);
			Box(H0 + FVector2D(2.f), FVector2D(H0.X + 2.f + (H1.X - H0.X - 4.f) * Fr, H1.Y - 2.f), Hc);
			Frame(H0, H1, FLinearColor(0.75f, 0.65f, 0.45f, 0.9f), 1.5f * Sc);
		}
		const FString Hp = FString::Printf(TEXT("HP  %.0f / %.0f"), FMath::CeilToFloat(Cb->GetHealth()), Cb->GetMaxHealth());
		UI.TextSize(Hp, Tw, Th, Small, Sc * 1.2f, ERDType::Label);
		if (bArtBars) UI.Text(Hp, FLinearColor(0.f, 0.f, 0.f, 0.8f), (H0.X + H1.X - Tw) * 0.5f + 1.5f * Sc, (H0.Y + H1.Y - Th) * 0.5f + 1.5f * Sc, Small, Sc * 1.2f, ERDType::Label);
		UI.Text(Hp, FLinearColor::White, (H0.X + H1.X - Tw) * 0.5f, (H0.Y + H1.Y - Th) * 0.5f, Small, Sc * 1.2f, ERDType::Label);
		// (mistward6: the Rogue's dexterity energy: amber in the mana bar's frame, lit while she is in stealth; it flashes when a
		// stealth was refused for want of it)
		if (bDex)
		{
			const float Df = Cb->GetDexEnergy() / FMath::Max(Cb->GetMaxDexEnergy(), 1.f);
			FVector2D M0(A.X + Pd, A.Y + 70.f * Sc), M1(B.X - Pd, A.Y + 92.f * Sc);
			const float Flash = FMath::Clamp(1.f - (Now - Cb->NoManaTime) / 0.6f, 0.f, 1.f);
			const bool bHid = Cb->IsStealthed();
			const FLinearColor Fill = bHid ? FLinearColor(0.55f, 0.35f, 0.95f, 0.95f) : FLinearColor(0.95f, 0.66f, 0.16f, 0.95f);
			if (bArtBars && UI.Has(TEXT("bar_mana")))
			{
				ArtBar(TEXT("bar_mana"), TEXT("fill_mana"), A.Y + 30.f * Sc + Bh + 2.f * Sc, 0.f, FLinearColor::White,
				       FLinearColor(1.f, 1.f - 0.7f * Flash, 1.f - 0.75f * Flash), M0, M1);
				Box(M0, FVector2D(M0.X + (M1.X - M0.X) * Df, M1.Y), Fill);
			}
			else
			{
				Box(M0, M1, FLinearColor(0.12f + 0.3f * Flash, 0.08f, 0.03f, 0.95f));
				Box(M0 + FVector2D(2.f), FVector2D(M0.X + 2.f + (M1.X - M0.X - 4.f) * Df, M1.Y - 2.f), Fill);
				Frame(M0, M1, Flash > 0.f ? FLinearColor(1.f, 0.3f, 0.25f) : FLinearColor(0.75f, 0.65f, 0.45f, 0.9f), 1.5f * Sc);
			}
			if (bArtBars && Flash > 0.f) Frame(M0, M1, FLinearColor(1.f, 0.3f, 0.25f, Flash), 2.f * Sc);
			const FString DexT = bHid ? FString::Printf(TEXT("STEALTH  %.0f s"), FMath::CeilToFloat(Cb->GetStealthLeft()))
			                        : FString::Printf(TEXT("DEXTERITY  %.0f / %.0f"), FMath::FloorToFloat(Cb->GetDexEnergy()), Cb->GetMaxDexEnergy());
			UI.TextSize(DexT, Tw, Th, Small, Sc * 1.05f, ERDType::Label);
			if (bArtBars) UI.Text(DexT, FLinearColor(0.f, 0.f, 0.f, 0.8f), (M0.X + M1.X - Tw) * 0.5f + 1.5f * Sc, (M0.Y + M1.Y - Th) * 0.5f + 1.5f * Sc, Small, Sc * 1.05f, ERDType::Label);
			UI.Text(DexT, FLinearColor::White, (M0.X + M1.X - Tw) * 0.5f, (M0.Y + M1.Y - Th) * 0.5f, Small, Sc * 1.05f, ERDType::Label);
		}
		// mana (blue; it flashes when a cast was refused for want of it)
		if (bMana && !bDex)
		{
			const float Mf = Cb->GetMana() / FMath::Max(Cb->GetMaxMana(), 1.f);
			FVector2D M0(A.X + Pd, A.Y + 70.f * Sc), M1(B.X - Pd, A.Y + 92.f * Sc);
			const float Flash = FMath::Clamp(1.f - (Now - Cb->NoManaTime) / 0.6f, 0.f, 1.f);
			if (bArtBars && UI.Has(TEXT("bar_mana")))
				ArtBar(TEXT("bar_mana"), TEXT("fill_mana"), A.Y + 30.f * Sc + Bh + 2.f * Sc, Mf, FLinearColor::White,
				       FLinearColor(1.f, 1.f - 0.7f * Flash, 1.f - 0.75f * Flash), M0, M1);
			else
			{
				Box(M0, M1, FLinearColor(0.03f + 0.3f * Flash, 0.04f, 0.12f, 0.95f));
				Box(M0 + FVector2D(2.f), FVector2D(M0.X + 2.f + (M1.X - M0.X - 4.f) * Mf, M1.Y - 2.f), FLinearColor(0.18f, 0.40f, 0.95f));
				Frame(M0, M1, Flash > 0.f ? FLinearColor(1.f, 0.3f, 0.25f) : FLinearColor(0.75f, 0.65f, 0.45f, 0.9f), 1.5f * Sc);
			}
			if (bArtBars && Flash > 0.f) Frame(M0, M1, FLinearColor(1.f, 0.3f, 0.25f, Flash), 2.f * Sc);
			const FString Mt = FString::Printf(TEXT("MANA  %.0f / %.0f"), FMath::FloorToFloat(Cb->GetMana()), Cb->GetMaxMana());
			UI.TextSize(Mt, Tw, Th, Small, Sc * 1.05f, ERDType::Label);
			if (bArtBars) UI.Text(Mt, FLinearColor(0.f, 0.f, 0.f, 0.8f), (M0.X + M1.X - Tw) * 0.5f + 1.5f * Sc, (M0.Y + M1.Y - Th) * 0.5f + 1.5f * Sc, Small, Sc * 1.05f, ERDType::Label);
			UI.Text(Mt, FLinearColor::White, (M0.X + M1.X - Tw) * 0.5f, (M0.Y + M1.Y - Th) * 0.5f, Small, Sc * 1.05f, ERDType::Label);
		}
		// the weapons (level 5: with the ones she found there may be many: four slots at most, round the one in her hands)
		// (a scroll being read is no weapon of hers, wherever it stands in the list (the PR review's find: weapons gained during
		// its cast come after it))
		TArray<int32> Vis;
		for (int32 Wv = 0; Wv < Gen->Weapons.Num(); ++Wv) if (!Gen->Weapons[Wv].bScroll) Vis.Add(Wv);
		const int32 Total = Vis.Num(), MaxSlots = 3;
		const int32 Num = FMath::Min(Total, MaxSlots);
		const int32 First = Total > MaxSlots ? FMath::Clamp(Vis.IndexOfByKey(Cb->GetWeaponIndex()) - 1, 0, Total - MaxSlots) : 0;
		const float Gp = 8.f * Sc, Sw = Num > 0 ? (W - Pd * 2.f - Gp * (Num - 1)) / Num : 0.f;
		if (Total > MaxSlots)
		{
			const FString Mo = FString::Printf(TEXT("%d of %d weapons  ·  %d before, %d after  (wheel)"), Num, Total, First, Total - First - Num);
			UI.TextSize(Mo, Tw, Th, Small, Sc * 0.9f);
			UI.Text(Mo, FLinearColor(0.72f, 0.70f, 0.66f), B.X - Pd - Tw, A.Y + 76.f * Sc + Mb + Hx + 68.f * Sc, Small, Sc * 0.9f);
		}
		for (int32 J = 0; J < Num; ++J)
		{
			const int32 I = Vis[First + J];
			const FRDWeaponDef& Wp = Gen->Weapons[I];
			const bool bOn = Wp.bAlongside ? Cb->GetAttackIndex() == I : I == Cb->GetWeaponIndex();
			const FVector2D S0(A.X + Pd + J * (Sw + Gp), A.Y + 76.f * Sc + Mb + Hx), S1 = S0 + FVector2D(Sw, 66.f * Sc);
			// (a found weapon: what is left of its durability)
			// (the list of 2026-12-28, PR 13: a gun: what is in it and the shells carried)
			const FString Dur = Wp.Gun34.Magazine > 0 ? Cb->GunLine34(I) : Wp.Durability > 0.f ? FString::Printf(TEXT("%.0f / %.0f"), Cb->GetWeaponWear(I), Wp.Durability) : FString();
			// (painted: the slot's stone and iron, lit when it is the one in use, the weapon's picture on its left)
			const FName Ic = WeaponIcon(I);
			// (the picture only where the name and damage still have room beside it: not in three slots)
			const bool bSlot = UI.Has(TEXT("slot")), bIcon = UI.Has(Ic) && Sw - ((66.f - 8.f) * Sc) - 16.f * Sc >= 80.f * Sc;
			if (bSlot)
			{
				const FRDUIArt* Sa = UI.Find(TEXT("slot"));
				UI.Nine(TEXT("slot"), S0, S1, 18.f * Sc / FMath::Max((float)Sa->Border.X * Sa->Texture->GetSizeX(), 1.f),
				        bOn ? FLinearColor(1.15f, 1.05f, 0.85f) : FLinearColor(0.62f, 0.62f, 0.62f));
				if (bOn) Frame(S0 + FVector2D(1.f), S1 - FVector2D(1.f), FLinearColor(1.f, 0.82f, 0.35f, 0.85f), 2.f * Sc);
			}
			else
			{
				Box(S0, S1, bOn ? FLinearColor(0.36f, 0.27f, 0.10f, 0.95f) : FLinearColor(0.10f, 0.10f, 0.12f, 0.9f));
				Frame(S0, S1, bOn ? FLinearColor(1.f, 0.82f, 0.35f) : FLinearColor(0.40f, 0.38f, 0.34f), (bOn ? 2.5f : 1.f) * Sc);
			}
			const float Iw = bIcon ? (S1.Y - S0.Y) - 8.f * Sc : 0.f;        // (the picture's square)
			if (bIcon) UI.Fit(Ic, S0 + FVector2D(10.f * Sc, 8.f * Sc), FVector2D(S0.X + 6.f * Sc + Iw, S1.Y - 8.f * Sc), bOn ? FLinearColor::White : FLinearColor(0.7f, 0.7f, 0.7f));
			const FLinearColor Tc = bOn ? FLinearColor::White : FLinearColor(0.72f, 0.70f, 0.66f);
			// (its key: the one that draws it, or casts it when it is cast alongside; on the gamepad the button it is used with)
			// (the list of 2026-12-05: with a two-handed sword drawn the Warlock guards on the right mouse button and LB: E casts)
			const bool bGuards = Cb->CanGuard2H24();
			FString Key = Wp.bAlongside ? FString(bGuards ? TEXT("E") : TEXT("RMB / E")) : I < 3 ? FString::Printf(TEXT("%d"), I + 1) : FString(TEXT("wheel"));
			// (a hero who blocks holds LB for it: her spells are RB alone (the PR review's find))
			const bool bLbBlocks = Gen->HeroBlocks() || bGuards;
			if (bPad) Key = (Wp.bAlongside && !bLbBlocks) ? FString(TEXT("LB")) : (Wp.bSpell && Cb->GetAlongsideSpell() < 0 && !bLbBlocks) ? FString(TEXT("LB / RB")) : FString(TEXT("RB"));
			if (bPad && Gen->bRogueControls) Key = bOn ? FString(TEXT("RB")) : FString(TEXT("Y"));      // (the rogue: Y draws it, RB uses it)
			UI.Text(Key, bOn ? FLinearColor(1.f, 0.82f, 0.35f) : Tc, S0.X + 7.f * Sc, S0.Y + 4.f * Sc, Small, Sc, ERDType::Title);
			const FString N = Wp.Shown().ToUpper();
			if (bIcon)
			{
				// (beside the picture: the name, the damage, the mana a cast takes, a line each)
				const float Cx0 = S0.X + Iw + 10.f * Sc, Cx1 = S1.X - 6.f * Sc;
				UI.TextSize(N, Tw, Th, Small, Sc * 1.05f, ERDType::Label);
				UI.Text(N, Tc, (Cx0 + Cx1 - Tw) * 0.5f, S0.Y + 9.f * Sc, Small, Sc * 1.05f, ERDType::Label);
				const ERDDamageType Ty29 = Gen->WeaponType29(I);          // (the list of 2026-12-17, PR 14: its type)
				const FString D = Ty29 != ERDDamageType::None ? FString::Printf(TEXT("%.0f %s damage"), Cb->GetDamageOf(I), RDDamageTypeName(Ty29)) : FString::Printf(TEXT("%.0f damage"), Cb->GetDamageOf(I));
				UI.TextSize(D, Tw, Th, Small, Sc * 0.95f);
				UI.Text(D, bOn ? FLinearColor(1.f, 0.9f, 0.6f) : Tc, (Cx0 + Cx1 - Tw) * 0.5f, S0.Y + 29.f * Sc, Small, Sc * 0.95f);
				if (Wp.ManaCost > 0.f)
				{
					const FString Mc = FString::Printf(TEXT("%.0f mana"), Wp.ManaCost);
					UI.TextSize(Mc, Tw, Th, Small, Sc * 0.95f);
					UI.Text(Mc, FLinearColor(0.55f, 0.7f, 1.f), (Cx0 + Cx1 - Tw) * 0.5f, S0.Y + 45.f * Sc, Small, Sc * 0.95f);
				}
				else if (!Dur.IsEmpty())
				{
					UI.TextSize(Dur, Tw, Th, Small, Sc * 0.95f);
					UI.Text(Dur, Cb->GetWeaponWear(I) < Wp.Durability * 0.2f ? FLinearColor(1.f, 0.45f, 0.3f) : FLinearColor(0.75f, 0.85f, 0.7f), (Cx0 + Cx1 - Tw) * 0.5f, S0.Y + 45.f * Sc, Small, Sc * 0.95f);
				}
				continue;
			}
			// (a name too wide for its slot goes on two lines, split at the space nearest its middle, and is written smaller
			// if a line is still too wide: three slots of a found weapon's long name)
			const float Room = Sw - 10.f * Sc;
			float Kn = Sc * 1.15f;
			UI.TextSize(N, Tw, Th, Small, Kn, ERDType::Label);
			TArray<FString> NL = { N };
			if (Tw > Room)
			{
				int32 Cut = INDEX_NONE;
				for (int32 C = 0; C < N.Len(); ++C) if (N[C] == TEXT(' ') && (Cut == INDEX_NONE || FMath::Abs(C - N.Len() / 2) < FMath::Abs(Cut - N.Len() / 2))) Cut = C;
				if (Cut != INDEX_NONE) NL = { N.Left(Cut), N.Mid(Cut + 1) };
			}
			float Wmax = 0.f;
			for (const FString& Ln : NL) { UI.TextSize(Ln, Tw, Th, Small, Kn, ERDType::Label); Wmax = FMath::Max(Wmax, Tw); }
			if (Wmax > Room) Kn *= FMath::Max(0.55f, Room / Wmax);
			for (int32 Li = 0; Li < NL.Num(); ++Li)
			{
				UI.TextSize(NL[Li], Tw, Th, Small, Kn, ERDType::Label);
				// (two lines start under the key's word: at 13 the Summoner's "wheel" ran into "SUMMON TIER 3")
				UI.Text(NL[Li], Tc, (S0.X + S1.X - Tw) * 0.5f, S0.Y + (NL.Num() > 1 ? 18.f + 13.f * Li : 16.f) * Sc, Small, Kn, ERDType::Label);
			}
			FString D = Wp.ManaCost > 0.f ? FString::Printf(TEXT("%.0f damage  ·  %.0f mana"), Cb->GetDamageOf(I), Wp.ManaCost) : FString::Printf(TEXT("%.0f damage"), Cb->GetDamageOf(I));
			if (!Dur.IsEmpty()) D = Total > 3 ? FString::Printf(TEXT("%.0f  ·  %s"), Cb->GetDamageOf(I), *Dur) : D + TEXT("  ·  ") + Dur;
			float Kd = Sc;
			UI.TextSize(D, Tw, Th, Small, Kd);
			if (Tw > Sw - 8.f * Sc) { Kd *= FMath::Max(0.6f, (Sw - 8.f * Sc) / Tw); UI.TextSize(D, Tw, Th, Small, Kd); }
			UI.Text(D, bOn ? FLinearColor(1.f, 0.9f, 0.6f) : Tc, (S0.X + S1.X - Tw) * 0.5f, S0.Y + (NL.Num() > 1 ? 47.f : 40.f) * Sc, Small, Kd);
		}
		if (!Gen->ControlsHint.IsEmpty()) UI.Text(Gen->ControlsHint, FLinearColor(0.7f, 0.68f, 0.62f), A.X + Pd, B.Y - 26.f * Sc, Small, Sc);
		DrawSummons(Sc, A - FVector2D(0.f, Ext), W, H);
	}
	// ---- the controls (upper left, the magic levels): those of the device in use, and whether she walks or runs
	const TArray<FString>& Lines = bPad ? Gen->ControlsPad : Gen->ControlsKeys;
	// (mistward4: the Options page turns it off)
	bControlsDrawn = Gen->bCasterControls && Lines.Num() > 0 && (!Gen->bOptionsMenu || Gen->IsControlsHintShown());
	if (bControlsDrawn)
	{
		const float Ext = UI.Has(TEXT("panel_wide")) ? 20.f * Sc : 0.f;
		const float In = Ext > 0.f ? 16.f * Sc : 0.f, Dn = Ext > 0.f ? 6.f * Sc : 0.f;      // (level 4: clear of the board's frame and corner ornaments)
		const float Mg = 24.f * Sc + Ext, Pd = 14.f * Sc, Lh = 23.f * Sc, K = Sc * 1.05f;
		const float FpsRoom = Gen->ShowFpsNow() ? 46.f * Sc : 0.f;           // (mistward: the frame rate above it)
		TArray<FString> Keys, Whats;
		float Kw = 0.f, Ww = 0.f, Tw, Th;
		for (const FString& S : Lines)
		{
			FString Kt, Wt;
			if (!S.Split(TEXT("|"), &Kt, &Wt)) { Kt = S; Wt = FString(); }
			Keys.Add(Kt); Whats.Add(Wt);
			UI.TextSize(Kt, Tw, Th, Small, K, ERDType::Label); Kw = FMath::Max(Kw, Tw);
			UI.TextSize(Wt, Tw, Th, Small, K); Ww = FMath::Max(Ww, Tw);
		}
		const FString Title = bPad ? TEXT("CONTROLS  -  GAMEPAD") : TEXT("CONTROLS  -  KEYBOARD & MOUSE");
		const FString Mode = Cb->IsRunMode() ? TEXT("RUNNING") : TEXT("WALKING");
		float Tiw, Mw;
		UI.TextSize(Title, Tiw, Th, Small, Sc * 1.1f, ERDType::Title); UI.TextSize(Mode, Mw, Th, Small, Sc * 1.1f, ERDType::Label);
		const float W = FMath::Max(Kw + 18.f * Sc + Ww, Tiw + 24.f * Sc + Mw) + Pd * 2.f + In * 2.f;
		const FVector2D A(Mg, Mg + FpsRoom), B(Mg + W, Mg + FpsRoom + 40.f * Sc + Lh * Lines.Num() + 8.f * Sc + Dn * 2.f);
		if (!Board(TEXT("panel_wide"), A, B, Sc, Ext))
		{
			Box(A, B, FLinearColor(0.04f, 0.05f, 0.07f, 0.72f));
			Frame(A, B, FLinearColor(0.75f, 0.65f, 0.45f, 0.9f), 2.f * Sc);
		}
		UI.Text(Title, RDInk, A.X + Pd + In, A.Y + 9.f * Sc + Dn, Small, Sc * 1.1f, ERDType::Title);
		UI.Text(Mode, Cb->IsRunMode() ? FLinearColor(1.f, 0.62f, 0.25f) : RDCyan, B.X - Pd - In - Mw, A.Y + 9.f * Sc + Dn, Small, Sc * 1.1f, ERDType::Label);
		for (int32 I = 0; I < Keys.Num(); ++I)
		{
			const float Y = A.Y + 40.f * Sc + Dn * 1.5f + Lh * I;
			UI.Text(Keys[I], FLinearColor(1.f, 0.82f, 0.35f), A.X + Pd + In, Y, Small, K, ERDType::Label);
			UI.Text(Whats[I], FLinearColor(0.86f, 0.84f, 0.78f), A.X + Pd + In + Kw + 18.f * Sc, Y, Small, K);
		}
	}
	// ---- mistward: the frame rate, in the upper left over the controls
	if (Gen->ShowFpsNow())
	{
		const float Mg = 24.f * Sc + (UI.Has(TEXT("panel_wide")) ? 20.f * Sc : 0.f);
		// (the user's of 2026-10-27: plain to see: larger, bright, on a dark plate with a frame)
		const FString F = FString::Printf(TEXT("%.0f FPS  ·  %.1f ms"), Gen->FpsSmoothed, Gen->FpsSmoothed > 0.f ? 1000.f / Gen->FpsSmoothed : 0.f);
		const float K = Sc * 1.5f;
		float Tw0, Th0; UI.TextSize(F, Tw0, Th0, Small, K, ERDType::Label);
		const FVector2D F0(Mg, Mg - 6.f * Sc), F1(Mg + Tw0 + 24.f * Sc, Mg + Th0 + 6.f * Sc);
		Box(F0, F1, FLinearColor(0.01f, 0.01f, 0.015f, 0.85f));
		Frame(F0, F1, FLinearColor(0.75f, 0.65f, 0.45f, 0.9f), 1.5f * Sc);
		const FLinearColor Fc = Gen->FpsSmoothed >= 50.f ? FLinearColor(0.55f, 1.f, 0.6f) : Gen->FpsSmoothed >= 30.f ? FLinearColor(1.f, 0.85f, 0.35f) : FLinearColor(1.f, 0.4f, 0.3f);
		UI.Text(F, Fc, Mg + 12.f * Sc, Mg, Small, K, ERDType::Label);
		FpsBox = FBox2D(F0, F1);
		// (the user's of 2026-12-13: rd.NpcDensityShow, the NPCs round her on a plate beside the frame rate (RDSquareFps.cpp))
		const FString Dn = Gen->NpcDensityHud();
		if (!Dn.IsEmpty())
		{
			float Tw1, Th1; UI.TextSize(Dn, Tw1, Th1, Small, K, ERDType::Label);
			const FVector2D D0(F1.X + 12.f * Sc, F0.Y), D1(D0.X + Tw1 + 24.f * Sc, F1.Y);
			Box(D0, D1, FLinearColor(0.01f, 0.01f, 0.015f, 0.85f));
			Frame(D0, D1, FLinearColor(0.75f, 0.65f, 0.45f, 0.9f), 1.5f * Sc);
			UI.Text(Dn, FLinearColor(0.86f, 0.9f, 1.f), D0.X + 12.f * Sc, Mg, Small, K, ERDType::Label);
		}
	}
	// ---- mistward: the Rogue disarming a trap: how far she has got
	if (Gen->GetDisarmProgress() >= 0.f)
	{
		const float Pr = Gen->GetDisarmProgress(), Bw = 320.f * Sc, Bh = 16.f * Sc;
		const FVector2D A((Canvas->ClipX - Bw) * 0.5f, Canvas->ClipY * 0.66f);
		Box(A - FVector2D(3.f * Sc), A + FVector2D(Bw, Bh) + FVector2D(3.f * Sc), FLinearColor(0.02f, 0.02f, 0.02f, 0.8f));
		Box(A, A + FVector2D(Bw * Pr, Bh), FLinearColor(1.f, 0.75f, 0.25f));
		const FString T = TEXT("DISARMING  -  HOLD STILL");
		float Tw0, Th0; UI.TextSize(T, Tw0, Th0, Small, Sc * 1.1f, ERDType::Label);
		UI.Text(T, FLinearColor(1.f, 0.9f, 0.7f), (Canvas->ClipX - Tw0) * 0.5f, A.Y - Th0 - 6.f * Sc, Small, Sc * 1.1f, ERDType::Label);
	}
	// ---- she is down
	if (Cb->IsDead())
	{
		Box(FVector2D(0, 0), FVector2D(Canvas->ClipX, Canvas->ClipY), FLinearColor(0.10f, 0.f, 0.f, FMath::Clamp((Now - Cb->DeathTime) / 1.2f, 0.f, 0.55f)));
		const FString T = TEXT("YOU HAVE FALLEN");
		float Tw, Th; UI.TextSize(T, Tw, Th, Medium, Sc * 2.6f, ERDType::Title);
		UI.Text(T, FLinearColor(0.95f, 0.2f, 0.15f), (Canvas->ClipX - Tw) * 0.5f, Canvas->ClipY * 0.4f, Medium, Sc * 2.6f, ERDType::Title);
		const FString U = Gen->bDropOnDeath && !Gen->bKeepItemsOnDeath && Gen->LootPiles.ContainsByPredicate([](const ARDLootPile* Lp) { return IsValid(Lp) && Lp->bHers; }) ? TEXT("your things lie where you fell: back to the great hall...") : TEXT("back to the middle of the dungeon...");
		UI.TextSize(U, Tw, Th, Small, Sc * 1.3f);
		UI.Text(U, RDInk, (Canvas->ClipX - Tw) * 0.5f, Canvas->ClipY * 0.4f + 62.f * Sc, Small, Sc * 1.3f);
	}
}

void ARDHUD::DrawSummons(float Sc, const FVector2D& StatusA, float W, float StatusH)
{
	// (mistward4, the user's of 2026-10-31: how many she has summoned and how much hit points they have: a row per summoning
	// (its kind, how many of how many she may lead), a bar per creature with its hit points)
	SummonRows.Reset();
	if (!Gen || !Gen->bSummonPanel) return;
	struct FRow { FName Spell; FString Title; int32 Most = 1; TArray<const ARDMonster*> Ms; };
	TArray<FRow> Rows;
	for (const ARDMonster* Al : Gen->GetAllies())
	{
		if (!IsValid(Al) || Al->IsDead() || Al->SummonSpell.IsNone()) continue;
		FRow* R = Rows.FindByPredicate([Al](const FRow& X) { return X.Spell == Al->SummonSpell; });
		if (!R)
		{
			FRow N; N.Spell = Al->SummonSpell;
			const int32 Si = Gen->FindSpell(Al->SummonSpell);
			// (the kinds standing, not the one she would call next: PR #95's review)
			N.Title = Gen->StandingTitles15(Al->SummonSpell);
			N.Most = Si >= 0 ? FMath::Max(Gen->Spells[Si].Count, 1) : 1;
			R = &Rows[Rows.Add(N)];
		}
		R->Ms.Add(Al);
	}
	if (Rows.Num() == 0) return;
	Rows.Sort([](const FRow& X, const FRow& Y) { return X.Spell.LexicalLess(Y.Spell); });          // (Summon Tier 1 first)
	UFont* Small = GEngine->GetSmallFont();
	const float Ext = UI.Has(TEXT("panel_wide")) ? 28.f * Sc : 0.f, Pd = 14.f * Sc, Rh = 54.f * Sc, Hd = 36.f * Sc;
	const float H = Hd + Rh * Rows.Num() + 6.f * Sc;
	// (the lower left, level with the status panel's foot: above it, the minimap's tier lines ran over its title)
	const float Mg = 24.f * Sc + Ext;
	const FVector2D A(Mg, StatusA.Y + Ext + StatusH - H), B = A + FVector2D(W, H);
	if (!Board(TEXT("panel_wide"), A, B, Sc, Ext))
	{
		Box(A, B, FLinearColor(0.04f, 0.05f, 0.07f, 0.72f));
		Frame(A, B, FLinearColor(0.75f, 0.65f, 0.45f, 0.9f), 2.f * Sc);
	}
	int32 Total = 0; for (const FRow& R : Rows) Total += R.Ms.Num();
	float Tw, Th;
	UI.Text(FString::Printf(TEXT("SUMMONED  %d"), Total), RDInk, A.X + Pd, A.Y + 8.f * Sc, Small, Sc * 1.1f, ERDType::Title);
	const float Bw = (W - Pd * 2.f - 4.f * 6.f * Sc) / 5.f, Bh = 16.f * Sc;
	float Y = A.Y + Hd;
	for (const FRow& R : Rows)
	{
		const FString Nm = FString::Printf(TEXT("%s  %d / %d"), *R.Title.ToUpper(), R.Ms.Num(), R.Most);
		UI.Text(Nm, FLinearColor(0.6f, 1.f, 0.65f), A.X + Pd, Y, Small, Sc, ERDType::Label);
		TArray<FString> Hp;
		for (int32 K = 0; K < R.Ms.Num(); ++K)
		{
			const ARDMonster* M = R.Ms[K];
			const float F = FMath::Clamp(M->GetHealth() / FMath::Max(M->GetMaxHealth(), 1.f), 0.f, 1.f);
			// (five to a row: a summoning leads five at most)
			const FVector2D P0(A.X + Pd + (K % 5) * (Bw + 6.f * Sc), Y + 22.f * Sc), P1 = P0 + FVector2D(Bw, Bh);
			Box(P0 - FVector2D(1.5f * Sc), P1 + FVector2D(1.5f * Sc), FLinearColor(0.02f, 0.02f, 0.02f, 0.85f));
			Box(P0, FVector2D(FMath::Lerp(P0.X, P1.X, F), P1.Y), F > 0.5f ? FLinearColor(0.25f, 0.8f, 0.32f) : F > 0.25f ? FLinearColor(0.9f, 0.75f, 0.2f) : FLinearColor(0.9f, 0.3f, 0.2f));
			const FString T = FString::Printf(TEXT("%.0f"), M->GetHealth());
			UI.TextSize(T, Tw, Th, Small, Sc * 0.85f, ERDType::Label);
			UI.Text(T, FLinearColor(0.f, 0.f, 0.f, 0.85f), (P0.X + P1.X - Tw) * 0.5f + 1.f, (P0.Y + P1.Y - Th) * 0.5f + 1.f, Small, Sc * 0.85f, ERDType::Label);
			UI.Text(T, FLinearColor::White, (P0.X + P1.X - Tw) * 0.5f, (P0.Y + P1.Y - Th) * 0.5f, Small, Sc * 0.85f, ERDType::Label);
			Hp.Add(FString::Printf(TEXT("%.0f/%.0f"), M->GetHealth(), M->GetMaxHealth()));
		}
		SummonRows.Add(FString::Printf(TEXT("%s|%d|%d|%s"), *R.Title, R.Ms.Num(), R.Most, *FString::Join(Hp, TEXT(","))));
		Y += Rh;
	}
}

void ARDHUD::DrawHUD()
{
	Super::DrawHUD();
	TreasureShown15 = false; ContractMarksDrawn15.Reset(); ReclaimSharesDrawn15.Reset(); LoreMarksDrawn29.Reset();          // (set again by the big map's drawing in this frame: closed, it said a picture was drawn (PR #104's review))
	if (!Canvas) return;
	if (!Gen) for (TActorIterator<ARDDungeonGenerator> It(GetWorld()); It; ++It) { Gen = *It; break; }
	if (!Gen) return;
	// (play began without a hero: the menu is being opened, the dungeon is not shown)
	if (Gen->bOpeningMenu) { Box(FVector2D(0, 0), FVector2D(Canvas->ClipX, Canvas->ClipY), FLinearColor::Black); return; }
	ArtDrawn.Reset(); StarsDrawn.Reset(); AnvilsDrawn.Reset(); MiniTierLabels.Reset(); MarksDrawn.Reset(); MapMarks23.Reset(); TierRows26.Reset(); TierBar33.Reset(); SetBorders26.Reset(); FpsBox = FBox2D(FVector2D::ZeroVector, FVector2D::ZeroVector);
	UI.Hud = this; UI.Art = &Gen->UIArt; UI.Drawn = &ArtDrawn; UI.Fonts = &Gen->UIFonts; UI.FontCache = &FontCache;
	APawn* P = GetOwningPawn();
	if (!P) return;
	const float Sc = Canvas->ClipY / 1080.f;
	const FVector L = P->GetActorLocation();
	const float Yaw = P->GetActorRotation().Yaw;
	UFont* Small = GEngine->GetSmallFont();
	UFont* Medium = GEngine->GetMediumFont();
	int32 Disc = 0, All = 0; Gen->GetDiscoveryStats(Disc, All);
	const float Now = GetWorld()->GetTimeSeconds();
	const bool bStyle = Gen->bStylizedMap;
	// (the magic levels on the gamepad: Back opens and closes the map)
	const bool bPadMap = Gen->bCasterControls && Gen->GetPlayerCombat() && Gen->GetPlayerCombat()->IsUsingGamepad();

	// (the tactical big map is an overlay: the game, its panels and prompts go on under it)
	const bool bTac = Gen->bTacticalMaps;
	const bool bBigMap = Gen->bMapOpen && !bTac;
	// (Brokenspire: the townspeople's names under everything else; the town's maps in place of the dungeon's)
	if (Gen->bTown && !Gen->bMapOpen) DrawTownNames(Sc);
	Gen->MapXKind = 0;          // (the list of 2026-11-12: the big map's frame, written by whichever map is drawn this frame)
	if (bTac && Gen->bMapOpen) { if (Gen->IsWildMapShown()) DrawWildMap(Sc, L, Yaw); else if (Gen->bTown) DrawTownMap(Sc, L, Yaw); else DrawTacticalMap(Sc, L, Yaw); }
	if (Gen->bCombat && !bBigMap && !(Gen->bTown && Gen->bMapOpen)) DrawCombat(Sc);
	if (Gen->bCombat && !bBigMap && Gen->Spells.Num() > 0 && !(Gen->bTown && Gen->bMapOpen)) DrawHotbar(Sc);
	if (bTac && !Gen->bMapOpen) { if (Gen->IsWildMapShown()) DrawWildMinimap(Sc, L, Yaw); else if (Gen->bTown) DrawTownMinimap(Sc, L, Yaw); else DrawTacticalMinimap(Sc, L, Yaw); }
	if ((Gen->bTown || Gen->bTownLink) && !Gen->bMapOpen && !Gen->IsTownPanelOpen()) DrawTownTracker(Sc);

	// ---- minimap (top right), north (+X) up: screen right = world +Y, screen up = world +X
	if (!bTac)
	{
		const float Px = MinimapPixels * Sc, Mg = 24.f * Sc;
		const FVector2D S0(Canvas->ClipX - Mg - Px, Mg + 26.f * Sc), S1 = S0 + FVector2D(Px);
		Box(S0 - FVector2D(8.f * Sc, 34.f * Sc), S1 + FVector2D(8.f * Sc, 30.f * Sc), FLinearColor(0.04f, 0.05f, 0.07f, 0.72f));
		Box(S0, S1, FLinearColor(0.02f, 0.02f, 0.03f, 0.85f));
		const float Half = (bStyle ? StylizedMinimapMeters : MinimapMeters) * 50.f;
		// (the map frame: world (Y, -X) is the screen's (x, y))
		const FVector2D WMin(L.Y - Half, -L.X - Half), WMax(L.Y + Half, -L.X + Half);
		const float TS = Gen->TileSize;
		auto ToS = [&](const FVector2D& Wd) { const FVector2D Q(Wd.Y, -Wd.X); return S0 + (Q - WMin) / (WMax - WMin) * (S1 - S0); };
		auto Clip = [&](FVector2D A, FVector2D B, FVector2D& OA, FVector2D& OB)
		{
			const FVector2D Lo(FMath::Min(A.X, B.X), FMath::Min(A.Y, B.Y)), Hi(FMath::Max(A.X, B.X), FMath::Max(A.Y, B.Y));
			OA = FVector2D(FMath::Max(Lo.X, S0.X), FMath::Max(Lo.Y, S0.Y)); OB = FVector2D(FMath::Min(Hi.X, S1.X), FMath::Min(Hi.Y, S1.Y));
			return OB.X > OA.X && OB.Y > OA.Y;
		};
		if (bStyle) DrawDungeon(S0, S1, ToS, Px / (Half * 2.f) * TS, false, false, Sc);
		for (const auto& KV : Gen->MapData)
		{
			const FRDSectionMap& M = KV.Value;
			if (!bStyle)
			{
				for (const FRDMapRect& R : M.Rects)
				{
					FVector2D CA, CB;
					if (!Clip(ToS(FVector2D(R.Min) * TS), ToS(FVector2D(R.Max) * TS), CA, CB)) continue;
					Box(CA, CB, R.bCorridor ? (R.bDiscovered ? HallLit : HallDim) : (R.bDiscovered ? RoomLit : RoomDim));
				}
				for (const FVector2D& D : M.Doors)
				{
					const FVector2D Q = ToS(D);
					if (Q.X > S0.X && Q.Y > S0.Y && Q.X < S1.X && Q.Y < S1.Y) Box(Q - FVector2D(2.f * Sc), Q + FVector2D(2.f * Sc), FLinearColor(0.42f, 0.22f, 0.08f, 1.f));
				}
			}
			const float Age = Now - M.GeneratedTime;
			if (M.GeneratedTime >= 0.f && Age < 4.f)
			{
				const FIntPoint T0 = Gen->SectionMinTile(M.Coord);
				FVector2D CA, CB;
				if (Clip(ToS(FVector2D(T0) * TS), ToS(FVector2D(T0 + FIntPoint(Gen->SectionTiles)) * TS), CA, CB))
				{
					const float Al = 1.f - Age / 4.f;
					if (!bStyle) Box(CA, CB, FLinearColor(RDCyan.R, RDCyan.G, RDCyan.B, 0.22f * Al));
					Frame(CA, CB, FLinearColor(RDCyan.R, RDCyan.G, RDCyan.B, Al), 2.f * Sc);
				}
			}
		}
		for (ARDMonster* Mo : Gen->GetMonsters())
		{
			if (!Mo || Mo->IsDead()) continue;
			const FVector Ml = Mo->GetActorLocation();
			if (FVector::Dist2D(Ml, L) > 2500.f) continue;     // sensed nearby
			const FVector2D Q = ToS(FVector2D(Ml.X, Ml.Y));
			if (Q.X > S0.X + 4.f && Q.Y > S0.Y + 4.f && Q.X < S1.X - 4.f && Q.Y < S1.Y - 4.f)
			{
				const float H = (Mo->IsAggro() ? 4.5f : 3.f) * Sc;
				if (Mo->IsAggro()) Box(Q - FVector2D(H + 2.f * Sc), Q + FVector2D(H + 2.f * Sc), FLinearColor(1.f, 0.9f, 0.3f, 0.9f));
				Box(Q - FVector2D(H), Q + FVector2D(H), FLinearColor(0.95f, 0.15f, 0.12f, 1.f));
			}
		}
		Frame(S0, S1, FLinearColor(0.75f, 0.65f, 0.45f, 0.9f), 2.f * Sc);
		DrawPlayerArrow((S0 + S1) * 0.5f, Yaw - 90.f, 9.f * Sc);
		UI.Text(TEXT("DUNGEON"), RDInk, S0.X, S0.Y - 28.f * Sc, Small, Sc * 1.1f);
		const FString Cnt = FString::Printf(TEXT("%d / %d rooms"), Disc, All);
		float Tw, Th; UI.TextSize(Cnt, Tw, Th, Small, Sc * 1.1f);
		UI.Text(Cnt, RDInk, S1.X - Tw, S0.Y - 28.f * Sc, Small, Sc * 1.1f);
		UI.Text(TEXT("N"), RDInk, (S0.X + S1.X) * 0.5f - 4.f * Sc, S0.Y + 2.f * Sc, Small, Sc);
		UI.Text(bPadMap ? TEXT("Back  map") : TEXT("M  map"), FLinearColor(0.7f, 0.68f, 0.62f), S0.X, S1.Y + 6.f * Sc, Small, Sc);
		// (the list of 2026-12-11, PR 3: the day's hour under it on the right, as the tactical minimap writes it: the levels without
		// tactical maps (the tower level) draw this one, and the first test found nothing drawn there)
		if (URDCombatComponent* Cb27 = Gen->GetPlayerCombat())
		{
			const FString Clock27 = Cb27->GetDungeonClock27();
			Cb27->NoteClockDrawn27(Clock27);
			if (!Clock27.IsEmpty())
			{
				float Cw = 0.f, Ch = 0.f; UI.TextSize(Clock27, Cw, Ch, Small, Sc);
				UI.Text(Clock27, FLinearColor(0.7f, 0.68f, 0.62f), S1.X - Cw, S1.Y + 6.f * Sc, Small, Sc);
			}
		}
	}

	// ---- new section banner
	if (Now - Gen->LastRevealTime < 3.5f)
	{
		const float A = FMath::Clamp(FMath::Min((Now - Gen->LastRevealTime) / 0.3f, (3.5f - (Now - Gen->LastRevealTime)) / 0.8f), 0.f, 1.f);
		const FString T = UI.HasFonts() ? FString(TEXT("NEW DUNGEON SECTION GENERATED")) : FString(TEXT("▲ NEW DUNGEON SECTION GENERATED"));
		float Tw, Th; UI.TextSize(T, Tw, Th, Medium, Sc * 1.4f, ERDType::Title);
		UI.Text(T, FLinearColor(RDCyan.R, RDCyan.G, RDCyan.B, A), (Canvas->ClipX - Tw) * 0.5f, 90.f * Sc, Medium, Sc * 1.4f, ERDType::Title);
	}

	// ---- level 5: a set cleared, a tier opened
	if (!Gen->TierNotice.IsEmpty() && Now - Gen->TierNoticeTime < 4.5f && Now >= Gen->TierNoticeTime)
	{
		const float Ag = Now - Gen->TierNoticeTime;
		const float A = FMath::Clamp(FMath::Min(Ag / 0.3f, (4.5f - Ag) / 0.8f), 0.f, 1.f);
		float Tw, Th; UI.TextSize(Gen->TierNotice, Tw, Th, Medium, Sc * 1.5f, ERDType::Title);
		UI.Text(Gen->TierNotice, FLinearColor(0.f, 0.f, 0.f, 0.8f * A), (Canvas->ClipX - Tw) * 0.5f + 2.f * Sc, 140.f * Sc + 2.f * Sc, Medium, Sc * 1.5f, ERDType::Title);
		UI.Text(Gen->TierNotice, FLinearColor(1.f, 0.82f, 0.35f, A), (Canvas->ClipX - Tw) * 0.5f, 140.f * Sc, Medium, Sc * 1.5f, ERDType::Title);
	}

	// ---- interaction prompt (level 5: or what a sealed passage says)
	const FString What = Gen->DescribeNearest(L);
	const FString SealSays = What.IsEmpty() && !bBigMap ? Gen->DescribeSealNear(L) : FString();
	if (!SealSays.IsEmpty())
	{
		float Tw, Th; UI.TextSize(SealSays, Tw, Th, Medium, Sc * 1.05f);
		const float X = (Canvas->ClipX - Tw) * 0.5f, Y = Canvas->ClipY * 0.72f;
		Box(FVector2D(X - 14.f * Sc, Y - 8.f * Sc), FVector2D(X + Tw + 14.f * Sc, Y + Th + 8.f * Sc), FLinearColor(0.10f, 0.02f, 0.02f, 0.7f));
		UI.Text(SealSays, FLinearColor(1.f, 0.75f, 0.65f), X, Y, Medium, Sc * 1.05f);
	}
	if (!What.IsEmpty() && !bBigMap)
	{
		const URDCombatComponent* Cb = Gen->GetPlayerCombat();
		const FString T = FString::Printf(TEXT("[%s]  %s"), (Gen->bCasterControls && Cb && Cb->IsUsingGamepad()) ? TEXT("X") : TEXT("F"), *What);
		float Tw, Th; UI.TextSize(T, Tw, Th, Medium, Sc * 1.2f);
		const float X = (Canvas->ClipX - Tw) * 0.5f, Y = Canvas->ClipY * 0.72f;
		Box(FVector2D(X - 14.f * Sc, Y - 8.f * Sc), FVector2D(X + Tw + 14.f * Sc, Y + Th + 8.f * Sc), FLinearColor(0.03f, 0.03f, 0.04f, 0.6f));
		UI.Text(T, FLinearColor(0.95f, 0.9f, 0.78f), X, Y, Medium, Sc * 1.2f);
	}

	// ---- random_dungeonmagic_level4: what she found, what the inventory did, the inventory itself
	if (Gen->Heroes.Num() > 0 && Gen->GetPlayerCombat())
	{
		if (!bBigMap) DrawNotices(Sc);
		if (Gen->GetPlayerCombat()->IsInventoryOpen()) DrawInventory(Sc);
		if (Gen->GetPlayerCombat()->IsCraftingOpen()) DrawCrafting(Sc);
		// (not over the inventory or the crafting panel, where its keys do not reach; shut at a death (PR #78's review))
		URDCombatComponent* Cl = Gen->GetPlayerCombat();
		if (Cl->IsMessageLogOpen() && Cl->IsDead()) Cl->SetMessageLogOpen(false);
		if (Cl->IsMessageLogOpen() && !bBigMap && !Cl->IsInventoryOpen() && !Cl->IsCraftingOpen()) DrawMessageLog(Sc);
	}
	// ---- Brokenspire: the town's panel
	if (Gen->IsTownPanelOpen()) DrawTownPanel(Sc);
	else { Gen->TownRowBoxes.Reset(); Gen->TownTabBoxes.Reset(); }
	// ---- the reel of 2026-11-18: its caption at the top, out of the way of the action
	if (!Gen->ReelCaptionTitle.IsEmpty() || !Gen->ReelCaptionLine.IsEmpty()) DrawReelCaption(Sc);
	// ---- level 5: the Escape menu, over everything
	if (Gen->IsMenuOpen()) DrawMenu(Sc);
	else { Gen->MenuRowBoxes.Reset(); Gen->MenuTrackBoxes.Reset(); }

	// ---- full map (M): everything discovered, fitted to the screen, north up
	if (bBigMap)
	{
		Box(FVector2D(0, 0), FVector2D(Canvas->ClipX, Canvas->ClipY), FLinearColor(0.02f, 0.02f, 0.03f, 0.96f));
		const float TS = Gen->TileSize;
		FBox2D Wb(ForceInit);
		Wb += FVector2D(L.Y, -L.X);
		for (const auto& KV : Gen->MapData)
			for (const FRDMapRect& R : KV.Value.Rects)
				if (R.bDiscovered) { Wb += FVector2D(R.Min.Y * TS, -R.Max.X * TS); Wb += FVector2D(R.Max.Y * TS, -R.Min.X * TS); }
		Wb = Wb.ExpandBy(1500.f);
		const FVector2D A0(80.f * Sc, 110.f * Sc), A1(Canvas->ClipX - 80.f * Sc, Canvas->ClipY - 90.f * Sc);
		const float K = FMath::Min((A1.X - A0.X) / Wb.GetSize().X, (A1.Y - A0.Y) / Wb.GetSize().Y);
		const FVector2D Off = (A0 + A1) * 0.5f - Wb.GetCenter() * K;
		auto ToS = [&](const FVector2D& Wd) { return FVector2D(Wd.Y, -Wd.X) * K + Off; };
		if (bStyle) DrawDungeon(A0, A1, ToS, K * TS, true, true, Sc);
		else for (const auto& KV : Gen->MapData)
		{
			const FRDSectionMap& M = KV.Value;
			for (const FRDMapRect& R : M.Rects)
			{
				if (!R.bDiscovered) continue;
				const FVector2D P0 = ToS(FVector2D(R.Min) * TS), P1 = ToS(FVector2D(R.Max) * TS);
				const FVector2D Lo(FMath::Min(P0.X, P1.X), FMath::Min(P0.Y, P1.Y)), Hi(FMath::Max(P0.X, P1.X), FMath::Max(P0.Y, P1.Y));
				Box(Lo, Hi, R.bCorridor ? HallLit : RoomLit);
				if (!R.bCorridor) Frame(Lo, Hi, FLinearColor(0.32f, 0.24f, 0.14f, 0.95f), 1.5f);
				if (!R.bCorridor && R.Kind != ERDRoomKind::Junction && Gen->IsRoomNamed25(KV.Key, (int32)(&R - M.Rects.GetData())))          // (the list of 2026-12-07)
				{
					// full name when it fits, else a short code (legend below)
					FString N = Gen->RoomName34(R.Kind);
					float Tw, Th; UI.TextSize(N, Tw, Th, Small, Sc * 0.9f);
					if (Tw >= Hi.X - Lo.X - 4.f) { N = KindCode(R.Kind); UI.TextSize(N, Tw, Th, Small, Sc * 0.85f); }
					if (Tw < Hi.X - Lo.X - 2.f && Th < Hi.Y - Lo.Y) UI.Text(N, FLinearColor(0.22f, 0.15f, 0.08f), (Lo.X + Hi.X - Tw) * 0.5f, (Lo.Y + Hi.Y - Th) * 0.5f, Small, Sc * 0.85f);
				}
			}
			for (const FVector2D& D : M.Doors)
			{
				bool bShow = false;
				for (const FRDMapRect& R : M.Rects)
					if (R.bDiscovered && !R.bCorridor && D.X >= R.Min.X * TS - TS && D.Y >= R.Min.Y * TS - TS && D.X <= R.Max.X * TS + TS && D.Y <= R.Max.Y * TS + TS) { bShow = true; break; }
				if (bShow) { const FVector2D Q = ToS(D); Box(Q - FVector2D(2.5f * Sc), Q + FVector2D(2.5f * Sc), FLinearColor(0.45f, 0.25f, 0.1f, 1.f)); }
			}
		}
		if (bStyle)
			for (const ARDMonster* Mo : Gen->GetMonsters())
			{
				if (!Mo || Mo->IsDead() || FVector::Dist2D(Mo->GetActorLocation(), L) > 2500.f) continue;
				const FVector2D Q = ToS(FVector2D(Mo->GetActorLocation().X, Mo->GetActorLocation().Y));
				if (Q.X > A0.X && Q.Y > A0.Y && Q.X < A1.X && Q.Y < A1.Y) Box(Q - FVector2D(4.f * Sc), Q + FVector2D(4.f * Sc), FLinearColor(0.95f, 0.15f, 0.12f, 1.f));
			}
		DrawPlayerArrow(ToS(FVector2D(L.X, L.Y)), Yaw - 90.f, 12.f * Sc);
		UI.Text(TEXT("DUNGEON MAP"), RDInk, 80.f * Sc, 40.f * Sc, Medium, Sc * 1.6f);
		const FString Sub = FString::Printf(TEXT("%d rooms discovered of %d generated  ·  %d sections  ·  %s  close"), Disc, All, Gen->MapData.Num(), bPadMap ? TEXT("Back") : TEXT("M"));
		UI.Text(Sub, FLinearColor(0.75f, 0.72f, 0.65f), 82.f * Sc, 78.f * Sc, Small, Sc * 1.1f);
		// legend: room codes
		float Y = Canvas->ClipY - 64.f * Sc, X = 82.f * Sc;
		for (int32 Kd = (int32)ERDRoomKind::Hall; Kd < (int32)ERDRoomKind::Junction; ++Kd)
		{
			const FString E = FString::Printf(TEXT("%s %s"), *KindCode((ERDRoomKind)Kd), *Gen->RoomName34((ERDRoomKind)Kd));
			float Tw, Th; UI.TextSize(E, Tw, Th, Small, Sc);
			if (X + Tw > Canvas->ClipX - 80.f * Sc) { X = 82.f * Sc; Y += 22.f * Sc; }
			if (bStyle) Box(FVector2D(X - 16.f * Sc, Y + 3.f * Sc), FVector2D(X - 4.f * Sc, Y + 15.f * Sc), RDFloor((ERDRoomKind)Kd, false));
			UI.Text(E, FLinearColor(0.75f, 0.72f, 0.65f), X, Y, Small, Sc);
			X += Tw + (bStyle ? 40.f : 24.f) * Sc;
		}
	}
}

// ------------------------------------------------------------------------------------------------ tactical maps
// (generator bTacticalMaps) The minimap: dark monochrome terrain (floors, a lighter line where a wall is) fading out to
// a feathered rim, no frame, and bright markers over it. The big map: an overlay centred on her, north up, that moves
// as she does; only lines (walls and passage borders where a floor tile meets no floor, doorways as bars) over the game,
// and bright shapes for what matters.
static const FLinearColor RDTacRed(1.f, 0.16f, 0.10f, 1.f);
static const FLinearColor RDTacElite(1.f, 0.55f, 0.08f, 1.f);
static const FLinearColor RDTacGold(1.f, 0.82f, 0.22f, 1.f);
static const FLinearColor RDTacExit(0.25f, 0.95f, 1.f, 1.f);
static const FLinearColor RDTacWire(0.30f, 0.95f, 1.f, 1.f);
static const FLinearColor RDTacDoor(1.f, 0.90f, 0.50f, 1.f);
static FLinearColor RDTacA(const FLinearColor& C, float A) { return FLinearColor(C.R, C.G, C.B, C.A * A); }
static constexpr int32 RDEchoPing16 = -16;          // (a mark of its own, under the boss's and the others' kinds (7 on))
static constexpr int32 RDUsurperMark24 = 25;        // (the list of 2026-12-05: a throne room's usurper, MistMark's crown)
static constexpr int32 RDCaveExitMark23 = 24;       // (the list of 2026-12-03b: a cave's way out, MistMark's arch (7 on, above the stations' 20 to 23))

UTexture2D* ARDHUD::GetSoftDisc()
{
	if (SoftDisc) return SoftDisc;
	const int32 N = 64;
	UTexture2D* T = UTexture2D::CreateTransient(N, N, PF_B8G8R8A8);
	if (!T || !T->GetPlatformData() || T->GetPlatformData()->Mips.Num() == 0) return nullptr;
	FTexture2DMipMap& Mip = T->GetPlatformData()->Mips[0];
	uint8* D = static_cast<uint8*>(Mip.BulkData.Lock(LOCK_READ_WRITE));
	for (int32 Y = 0; Y < N; ++Y)
		for (int32 X = 0; X < N; ++X)
		{
			const float R = FVector2D(X + 0.5f - N * 0.5f, Y + 0.5f - N * 0.5f).Size() / (N * 0.5f);
			const float A = FMath::Clamp(1.f - FMath::SmoothStep(0.4f, 1.f, R), 0.f, 1.f);
			uint8* Px = D + (Y * N + X) * 4; Px[0] = Px[1] = Px[2] = 255; Px[3] = (uint8)FMath::RoundToInt(A * 255.f);
		}
	Mip.BulkData.Unlock();
	T->Filter = TF_Bilinear;
	T->UpdateResource();
	SoftDisc = T;
	return T;
}

void ARDHUD::SoftDot(const FVector2D& P, float R, const FLinearColor& C)
{
	if (UTexture2D* T = GetSoftDisc()) DrawTexture(T, P.X - R, P.Y - R, R * 2.f, R * 2.f, 0.f, 0.f, 1.f, 1.f, C, BLEND_Translucent);
}

/** a filled polygon round P: lines fanned from P to every edge, then its outline */
static void RDFan(ARDHUD* H, const FVector2D& P, const TArray<FVector2D>& V, const FLinearColor& C, const FLinearColor& Edge)
{
	for (int32 I = 0; I < V.Num(); ++I)
	{
		const FVector2D A = V[I], B = V[(I + 1) % V.Num()];
		const int32 Steps = FMath::Max(2, FMath::CeilToInt(FVector2D::Distance(A, B) / 1.2f));
		for (int32 K = 0; K <= Steps; ++K) { const FVector2D Q = FMath::Lerp(A, B, K / float(Steps)); H->DrawLine(P.X, P.Y, Q.X, Q.Y, C, 1.6f); }
	}
	for (int32 I = 0; I < V.Num(); ++I) { const FVector2D A = V[I], B = V[(I + 1) % V.Num()]; H->DrawLine(A.X, A.Y, B.X, B.Y, Edge, 1.2f); }
}

void ARDHUD::Star(const FVector2D& P, float R, const FLinearColor& C)
{
	TArray<FVector2D> V;
	for (int32 K = 0; K < 10; ++K) { const float A = -PI * 0.5f + K * PI / 5.f, Rr = (K % 2) ? R * 0.45f : R; V.Add(P + FVector2D(FMath::Cos(A), FMath::Sin(A)) * Rr); }
	RDFan(this, P, V, C, FLinearColor(1.f, 0.97f, 0.8f, C.A));
}

void ARDHUD::SealMark(const FVector2D& P, float R)
{
	// a sealed passage: a red cross on a dark spot
	SoftDot(P, R * 1.7f, FLinearColor(0.f, 0.f, 0.f, 0.55f));
	const FLinearColor C(1.f, 0.22f, 0.16f, 1.f);
	DrawLine(P.X - R, P.Y - R, P.X + R, P.Y + R, C, FMath::Max(R * 0.38f, 1.5f));
	DrawLine(P.X - R, P.Y + R, P.X + R, P.Y - R, C, FMath::Max(R * 0.38f, 1.5f));
}

void ARDHUD::AnvilMark(const FVector2D& P, float R)
{
	// a small anvil: the painted one (map_anvil) on a dark spot, else drawn (horn to the left, its face, waist and foot)
	SoftDot(P, R * 1.5f, FLinearColor(0.f, 0.f, 0.f, 0.5f));
	// (the painted anvil is dark iron: on the dark map it stands on a bright warm disc, a forge's glow)
	SoftDot(P, R * 1.25f, FLinearColor(1.f, 0.62f, 0.25f, 0.95f));
	if (UI.Fit(TEXT("map_anvil"), P - FVector2D(R * 0.95f), P + FVector2D(R * 0.95f))) return;
	static const FVector2D Shape[] = { { -1.0f, -0.32f }, { -0.45f, -0.52f }, { 0.85f, -0.52f }, { 0.85f, -0.14f }, { 0.35f, -0.08f }, { 0.22f, 0.22f },
	                                   { 0.55f, 0.42f }, { 0.55f, 0.58f }, { -0.55f, 0.58f }, { -0.55f, 0.42f }, { -0.22f, 0.22f }, { -0.32f, -0.08f }, { -0.62f, -0.12f } };
	TArray<FVector2D> V;
	for (const FVector2D& Q : Shape) V.Add(P + Q * R);
	RDFan(this, P + FVector2D(0.f, -0.1f * R), V, FLinearColor(0.80f, 0.82f, 0.88f, 1.f), FLinearColor(0.12f, 0.12f, 0.14f, 1.f));
}

void ARDHUD::Diamond(const FVector2D& P, float R, const FLinearColor& C)
{
	RDFan(this, P, { P + FVector2D(0, -R), P + FVector2D(R * 0.75f, 0), P + FVector2D(0, R), P + FVector2D(-R * 0.75f, 0) }, C, FLinearColor(0.85f, 1.f, 1.f, C.A));
}

void ARDHUD::Triangle(const FVector2D& P, float R, const FLinearColor& C)
{
	RDFan(this, P, { P + FVector2D(0, -R), P + FVector2D(R * 0.9f, R * 0.65f), P + FVector2D(-R * 0.9f, R * 0.65f) }, C, FLinearColor(1.f, 0.9f, 0.6f, C.A));
}

bool ARDHUD::IsElite(const ARDMonster* M) const
{
	if (!M || !M->Section || !Gen) return false;
	// (the list of 2026-11-11: hell's elites always; the rest against its tier's at the difficulty it was made at (PR #47's review:
	// at the menu's difficulty now, a change on the Gameplay page marked every monster out, or none))
	if (M->bHellElite) return true;
	const float Avg = Gen->GetMonsterHealth(M->Section->Coord) * M->DiffHealthMul;
	return Avg > 0.f && M->GetMaxHealth() > Avg * 1.25f;
}

void ARDHUD::CacheTiles()
{
	// (the list of 2026-11-11: rd.RevealMap draws every room and hallway made so far as discovered; what she has discovered (the
	// tiers' progress) is not changed)
	const bool bAll = Gen->bMapRevealAll;
	int32 Sig = 17 + Gen->MapData.Num() + (bAll ? 1000003 : 0);
	for (const auto& KV : Gen->MapData)
		for (const FRDMapRect& R : KV.Value.Rects) Sig = Sig * 31 + (R.Min.X * 7 + R.Min.Y * 13 + R.Max.X * 3 + R.Max.Y) * 2 + (R.bDiscovered ? 1 : 0);
	if (Sig == TileSig && Tiles.Num() > 0) return;
	TileSig = Sig; Tiles.Reset();
	for (const auto& KV : Gen->MapData)
		for (const FRDMapRect& R : KV.Value.Rects)
			for (int32 X = R.Min.X; X < R.Max.X; ++X)
				for (int32 Y = R.Min.Y; Y < R.Max.Y; ++Y)
				{
					if (R.Mask.Num() > 0 && !R.HasTile(FIntPoint(X, Y))) continue;      // (mistward: a shaped room's floor only)
					Tiles.FindOrAdd(FIntPoint(X, Y)) |= 1 | (R.bDiscovered || bAll ? 2 : 0) | (R.bCorridor ? 4 : 0);
				}
}

void ARDHUD::GatherPois(TArray<FRDPoi>& Out, const FVector& L, float SenseDistance)
{
	Out.Reset();
	const float TS = Gen->TileSize;
	auto Discovered = [&](const FVector& P) { const uint8* V = Tiles.Find(FIntPoint(FMath::FloorToInt(P.X / TS), FMath::FloorToInt(P.Y / TS))); return V && (*V & 2); };
	for (const ARDMonster* Mo : Gen->GetMonsters())
	{
		if (!Mo || Mo->IsDead() || Mo->IsBuried29() || FVector::Dist2D(Mo->GetActorLocation(), L) > SenseDistance) continue;      // (sensed nearby; PR 21b: not an ambusher hidden)
		Out.Add({ FVector2D(Mo->GetActorLocation()), IsElite(Mo) ? 1 : 0 });
	}
	// (the list of 2026-11-22's caves: the Ring of the Echo's dim pings, beyond the maps' own sensing)
	{
		TArray<FVector2D> Pings; Gen->EchoPings16(L, SenseDistance, Pings);
		for (const FVector2D& Pg : Pings) Out.Add({ Pg, RDEchoPing16 });
		EchoDrawn16 = Pings.Num();
	}
	for (const auto& KV : Gen->Sections)
	{
		const ARDSection* S = KV.Value;
		if (!S) continue;
		for (int32 I = 0; I < S->GetNumContainers(); ++I)
		{
			// (the objectives: chests and trunks not looted yet, open or shut; the barrels, crates and wardrobes that line the
			// storerooms would bury the map in stars)
			const FString Kd = S->GetContainerKind(I);
			if (S->IsContainerLooted(I) || (Kd != TEXT("chest") && Kd != TEXT("trunk"))) continue;
			const FVector P = S->GetContainerLocation(I);
			// (the list of 2026-11-10: or one the ankh's light has shown, seen or not)
			if (Discovered(P) || Gen->IsContainerRevealed(S->Coord, S->ContainerKey(I))) Out.Add({ FVector2D(P), 2 });
		}
		// (level 5: the anvils she has seen, where repair items are made)
		if (Gen->Recipes.Num() > 0)
			for (const FVector& A : S->GetAnvilPoints()) if (Discovered(A)) Out.Add({ FVector2D(A), 6 });
		// (the list of 2026-11-20 (item 6): the ovens, the alchemist's and librarian's tables and the forges she has seen, each its
		// own mark (20 to 23, drawn by MistMark), the town's left to its own map)
		if (Gen->bStationMarks15 && !Gen->bTown)
		{
			for (const FVector& A : S->TownOvens) if (Discovered(A)) Out.Add({ FVector2D(A), 20 });
			for (const FVector& A : S->AlchemistPoints) if (Discovered(A)) Out.Add({ FVector2D(A), 21 });
			for (const FVector& A : S->LibrarianPoints) if (Discovered(A)) Out.Add({ FVector2D(A), 22 });
			for (const FVector& A : S->ForgePoints) if (Discovered(A)) Out.Add({ FVector2D(A), 23 });
		}
		// a hallway end on the section's border that leads where she has not been: the next section is not generated, or
		// nothing of it is discovered (it is generated as she nears it, so "not generated" alone was hardly ever seen)
		const FVector2D Mid = (FVector2D(Gen->SectionMinTile(S->Coord)) + FVector2D(Gen->SectionTiles * 0.5f)) * TS;
		for (const FVector& P : S->GetPortalPoints())
		{
			const FVector2D D = FVector2D(P) - Mid;
			const FIntPoint Next = S->Coord + (FMath::Abs(D.X) > FMath::Abs(D.Y) ? FIntPoint(D.X > 0 ? 1 : -1, 0) : FIntPoint(0, D.Y > 0 ? 1 : -1));
			// (level 5: a passage into a tier not open yet, or past the last one, is sealed)
			if (Gen->GetSealKind(S->Coord, Next) > 0) { if (Discovered(P)) Out.Add({ FVector2D(P), 5 }); continue; }
			const FRDSectionMap* M = Gen->MapData.Find(Next);
			if (!M || !M->Rects.ContainsByPredicate([](const FRDMapRect& R) { return R.bDiscovered; })) Out.Add({ FVector2D(P), 3 });
		}
		// (mistward: the traps she has seen: the Rogue's)
		for (const ARDSection::FTrapInst& T : S->TrapList) if (T.bSeen && T.State == 0) Out.Add({ FVector2D(T.At), 11 });
		// (the list of 2026-11-10: "there should be an indicator on the map if a player walks into a room and there are prisoners
		// in the cells": a cell still holding its prisoner, once its room is discovered (she has been in it))
		for (const ARDSection::FCell& Cl : S->Cells)
			if (Cl.Occupant == 1 && !Cl.bOpened && Cl.Who.IsValid() && Discovered(Cl.Frame.GetLocation())) Out.Add({ FVector2D(Cl.Frame.GetLocation()), 13 });
	}
	// (mistward: what the tiers' openings set waiting (a boss: wherever it is; a guarded ring until its container is opened),
	// her dropped things, the teleporter pads she has seen)
	const URDCombatComponent* Pc_ = Gen->GetPlayerCombat();
	for (const ARDDungeonGenerator::FEncounter& E : Gen->Encounters)
	{
		// (a boss while it lives, wherever it has gone)
		// (the list of 2026-12-05: a throne room's usurper its own mark, a crown)
		if (E.bBoss && E.Live.Num() > 0)
			if (const ARDMonster* M = E.Live[0].Get(); M && !M->IsDead()) Out.Add({ FVector2D(M->GetActorLocation()), (E.bThrone && RDOneBoss24On()) ? RDUsurperMark24 : 7 });
		// (a guarded ring until she has it: its container opened, or the pile it lies in taken up)
		if (!E.Ring.IsNone())
		{
			const bool bHas = Pc_ && Pc_->GetItemCount(E.Ring) > 0;
			if (!bHas && (E.RingKey.Z < 0 || !Gen->IsContainerLooted(E.Section, E.RingKey.Z))) Out.Add({ FVector2D(E.At), 8 });
		}
	}
	for (const ARDLootPile* Lp : Gen->LootPiles) if (IsValid(Lp) && Lp->bHers) Out.Add({ FVector2D(Lp->GetActorLocation()), 9 });
	for (const TPair<int32, FVector>& Pd : Gen->Pads) if (Discovered(Pd.Value) || Pd.Key == 1) Out.Add({ FVector2D(Pd.Value), 10 });
	for (const TPair<int32, FVector>& Bp : Gen->BossPorts) if (Discovered(Bp.Value)) Out.Add({ FVector2D(Bp.Value), 10 });          // (a boss's teleporter)
	// (the list of 2026-12-03b (RDList23c.cpp): a cave's way out, at its mouth, once the room before it is discovered)
	{
		FVector ExAt, ExRoom;
		if (Gen->CaveExitMark23(ExAt, ExRoom) && Discovered(ExRoom)) Out.Add({ FVector2D(ExAt), RDCaveExitMark23 });
	}
	// (mistward4: her allies, wherever they are)
	if (Gen->bAllyMarkers)
		for (const ARDMonster* Al : Gen->GetAllies()) if (IsValid(Al) && !Al->IsDead()) Out.Add({ FVector2D(Al->GetActorLocation()), 12 });
}

void ARDHUD::MistMark(int32 Kind, const FVector2D& S, float Sz)
{
	// (mistward's markers: 7 a boss (a crowned red ring), 8 a guarded ring (a gold ring with a red dot), 9 her things (a gold
	// sack), 10 a teleporter (a blue ring), 11 a trap she has seen (a red X))
	static const FLinearColor BossC(1.f, 0.12f, 0.1f, 1.f), RingC(1.f, 0.84f, 0.3f, 1.f), PadC(0.35f, 0.75f, 1.f, 1.f);
	auto Circle = [&](float R, const FLinearColor& C, float T)
	{
		const int32 N = 16;
		for (int32 I = 0; I < N; ++I)
		{
			const float A0 = 2.f * PI * I / N, A1 = 2.f * PI * (I + 1) / N;
			DrawLine(S.X + FMath::Cos(A0) * R, S.Y + FMath::Sin(A0) * R, S.X + FMath::Cos(A1) * R, S.Y + FMath::Sin(A1) * R, C, T);
		}
	};
	switch (Kind)
	{
	case 7:
		SoftDot(S, Sz * 2.2f, RDTacA(BossC, 0.4f)); Circle(Sz, BossC, Sz * 0.3f);
		Triangle(S - FVector2D(0.f, Sz * 1.35f), Sz * 0.55f, RingC);
		break;
	case 8: SoftDot(S, Sz * 1.8f, RDTacA(RingC, 0.3f)); Circle(Sz * 0.8f, RingC, Sz * 0.28f); SoftDot(S, Sz * 0.35f, BossC); break;
	case 9: SoftDot(S, Sz * 1.8f, RDTacA(RingC, 0.35f)); Box(S - FVector2D(Sz * 0.6f), S + FVector2D(Sz * 0.6f), RingC); Box(S - FVector2D(Sz * 0.25f, Sz * 0.9f), S + FVector2D(Sz * 0.25f, -Sz * 0.55f), RingC); break;
	case 10: SoftDot(S, Sz * 1.9f, RDTacA(PadC, 0.35f)); Circle(Sz, PadC, Sz * 0.25f); Circle(Sz * 0.5f, PadC, Sz * 0.2f); break;
	case 11:
		DrawLine(S.X - Sz * 0.7f, S.Y - Sz * 0.7f, S.X + Sz * 0.7f, S.Y + Sz * 0.7f, BossC, Sz * 0.3f);
		DrawLine(S.X - Sz * 0.7f, S.Y + Sz * 0.7f, S.X + Sz * 0.7f, S.Y - Sz * 0.7f, BossC, Sz * 0.3f);
		break;
	case 13:
	{
		// (the list of 2026-11-10: a prisoner in a cell, a pale figure behind three bars)
		static const FLinearColor PrisC(0.95f, 0.9f, 0.75f, 1.f), BarC(0.55f, 0.6f, 0.7f, 1.f);
		SoftDot(S, Sz * 1.8f, RDTacA(PrisC, 0.3f));
		SoftDot(S - FVector2D(0.f, Sz * 0.45f), Sz * 0.38f, PrisC);
		Box(S + FVector2D(-Sz * 0.32f, -Sz * 0.05f), S + FVector2D(Sz * 0.32f, Sz * 0.75f), PrisC);
		for (const float Bx : { -0.6f, 0.f, 0.6f }) DrawLine(S.X + Sz * Bx, S.Y - Sz * 0.95f, S.X + Sz * Bx, S.Y + Sz * 0.95f, BarC, Sz * 0.2f);
		DrawLine(S.X - Sz * 0.85f, S.Y - Sz * 0.95f, S.X + Sz * 0.85f, S.Y - Sz * 0.95f, BarC, Sz * 0.2f);
		break;
	}
	case RDCaveExitMark23:
	{
		// (the list of 2026-12-03b: a cave's way out, a dark arch in a rim of sandy stone on the exits' cyan glow, a small cyan step
		// rising out of it)
		static const FLinearColor Stone(0.86f, 0.74f, 0.52f, 1.f), Dark(0.02f, 0.02f, 0.025f, 1.f);
		const float R = Sz * 1.35f;
		SoftDot(S, R * 1.6f, RDTacA(RDTacExit, 0.35f));
		TArray<FVector2D> Outer, Inner;
		auto Arch = [&](TArray<FVector2D>& V, float W, float Top, float Foot)
		{
			V.Add(S + FVector2D(-W, Foot));
			for (int32 I = 0; I <= 8; ++I) { const float A = PI + PI * I / 8.f; V.Add(S + FVector2D(FMath::Cos(A) * W, Top + FMath::Sin(A) * W)); }
			V.Add(S + FVector2D(W, Foot));
		};
		Arch(Outer, R * 0.8f, -R * 0.05f, R * 0.75f);
		Arch(Inner, R * 0.48f, R * 0.05f, R * 0.75f);
		RDFan(this, S + FVector2D(0.f, R * 0.2f), Outer, Stone, Stone);
		RDFan(this, S + FVector2D(0.f, R * 0.35f), Inner, Dark, Dark);
		DrawLine(S.X - R * 0.95f, S.Y + R * 0.75f, S.X + R * 0.95f, S.Y + R * 0.75f, Stone, FMath::Max(Sz * 0.22f, 1.f));
		DrawLine(S.X, S.Y + R * 0.55f, S.X, S.Y - R * 0.05f, RDTacExit, FMath::Max(Sz * 0.2f, 1.f));
		Triangle(S - FVector2D(0.f, R * 0.12f), R * 0.22f, RDTacExit);
		break;
	}
	case RDUsurperMark24:
	{
		// (the list of 2026-12-05: the throne room's usurper, a gold crown of three points on a purple glow, a dark band under it)
		static const FLinearColor Purple(0.62f, 0.22f, 0.85f, 1.f), Gold(1.f, 0.8f, 0.25f, 1.f), Band(0.25f, 0.08f, 0.1f, 1.f);
		const float R = Sz * 1.3f;
		SoftDot(S, R * 1.6f, RDTacA(Purple, 0.4f));
		// (each part convex, fanned from its own middle: the band and three points)
		auto Part = [&](std::initializer_list<FVector2D> Q)
		{
			TArray<FVector2D> V; FVector2D Mid(0.f, 0.f);
			for (const FVector2D& X : Q) { V.Add(S + X * R); Mid += X; }
			RDFan(this, S + Mid / (float)Q.size() * R, V, Gold, Gold);
		};
		Part({ { -0.8f, -0.05f }, { 0.8f, -0.05f }, { 0.8f, 0.45f }, { -0.8f, 0.45f } });
		Part({ { -0.8f, -0.05f }, { -0.8f, -0.55f }, { -0.4f, -0.05f } });
		Part({ { -0.4f, -0.05f }, { 0.f, -0.7f }, { 0.4f, -0.05f } });
		Part({ { 0.4f, -0.05f }, { 0.8f, -0.55f }, { 0.8f, -0.05f } });
		DrawLine(S.X - R * 0.85f, S.Y + R * 0.5f, S.X + R * 0.85f, S.Y + R * 0.5f, Band, FMath::Max(Sz * 0.35f, 1.f));
		break;
	}
	case 12:
	{
		// (mistward4: her ally, a green ring with a green middle: the monsters are red dots and orange triangles)
		static const FLinearColor AllyC(0.35f, 1.f, 0.45f, 1.f);
		SoftDot(S, Sz * 1.7f, RDTacA(AllyC, 0.3f)); Circle(Sz * 0.85f, AllyC, Sz * 0.28f); SoftDot(S, Sz * 0.45f, AllyC);
		break;
	}
	case 20: case 21: case 22: case 23:
	{
		// (the list of 2026-11-20 (item 6): the stations, each on a glow of its own colour as the anvil's: 20 an oven (a dome with
		// its fire), 21 the alchemist's table (a flask), 22 the librarian's (an open book), 23 a forge (a flame on its hearth))
		static const FLinearColor Glow[4] = { FLinearColor(1.f, 0.45f, 0.15f, 0.95f), FLinearColor(0.35f, 0.95f, 0.45f, 0.95f), FLinearColor(0.45f, 0.65f, 1.f, 0.95f), FLinearColor(1.f, 0.25f, 0.12f, 0.95f) };
		static const FLinearColor Ink(0.10f, 0.08f, 0.07f, 1.f), Pale(0.95f, 0.92f, 0.85f, 1.f), Fire(1.f, 0.78f, 0.25f, 1.f);
		const float R = Sz * 1.6f;
		SoftDot(S, R * 1.5f, FLinearColor(0.f, 0.f, 0.f, 0.5f));
		SoftDot(S, R * 1.2f, Glow[Kind - 20]);
		auto Poly = [&](std::initializer_list<FVector2D> Q, const FLinearColor& Fill, const FLinearColor& Edge)
		{
			TArray<FVector2D> V; FVector2D Mid(0.f, 0.f);
			for (const FVector2D& X : Q) { V.Add(S + X * R); Mid += X; }
			RDFan(this, S + Mid / (float)Q.size() * R, V, Fill, Edge);
		};
		if (Kind == 20)
		{
			Poly({ { -0.8f, 0.55f }, { -0.8f, 0.05f }, { -0.55f, -0.45f }, { 0.f, -0.65f }, { 0.55f, -0.45f }, { 0.8f, 0.05f }, { 0.8f, 0.55f } }, Ink, Ink);
			Poly({ { -0.35f, 0.55f }, { -0.35f, 0.15f }, { 0.f, -0.08f }, { 0.35f, 0.15f }, { 0.35f, 0.55f } }, Fire, Fire);
		}
		else if (Kind == 21)
		{
			Poly({ { -0.18f, -0.75f }, { 0.18f, -0.75f }, { 0.18f, -0.2f }, { 0.7f, 0.6f }, { -0.7f, 0.6f }, { -0.18f, -0.2f } }, Ink, Ink);
			Poly({ { -0.42f, 0.2f }, { 0.42f, 0.2f }, { 0.58f, 0.48f }, { -0.58f, 0.48f } }, FLinearColor(0.45f, 1.f, 0.55f, 1.f), FLinearColor(0.45f, 1.f, 0.55f, 1.f));
		}
		else if (Kind == 22)
		{
			Poly({ { -0.85f, -0.45f }, { -0.05f, -0.3f }, { -0.05f, 0.6f }, { -0.85f, 0.45f } }, Pale, Ink);
			Poly({ { 0.05f, -0.3f }, { 0.85f, -0.45f }, { 0.85f, 0.45f }, { 0.05f, 0.6f } }, Pale, Ink);
			DrawLine(S.X, S.Y - R * 0.35f, S.X, S.Y + R * 0.62f, Ink, FMath::Max(R * 0.12f, 1.f));
		}
		else
		{
			Poly({ { -0.85f, 0.45f }, { 0.85f, 0.45f }, { 0.7f, 0.75f }, { -0.7f, 0.75f } }, Ink, Ink);
			Poly({ { -0.45f, 0.42f }, { -0.5f, 0.f }, { -0.15f, -0.35f }, { 0.f, -0.8f }, { 0.2f, -0.3f }, { 0.5f, 0.f }, { 0.45f, 0.42f } }, Fire, FLinearColor(0.9f, 0.3f, 0.05f, 1.f));
		}
		break;
	}
	default: break;
	}
}

void ARDHUD::DrawTacticalMinimap(float Sc, const FVector& L, float Yaw)
{
	UFont* Small = GEngine->GetSmallFont();
	const float R = MinimapPixels * Sc * 0.5f, Mg = 24.f * Sc;
	// (level 4: a painted ring round it, its open inside the size of the map; the map moves in to make room for it)
	const FRDUIArt* Ra = UI.Find(TEXT("minimap_ring"));
	const float Ring = Ra ? R * 1.03f / FMath::Max((float)(Ra->Inner.Z - Ra->Inner.X), 0.2f) : R;
	const FVector2D C(Canvas->ClipX - Mg - Ring, Mg + (Ra ? 0.f : 14.f * Sc) + Ring);
	const float Half = StylizedMinimapMeters * 50.f, K = R / Half, TS = Gen->TileSize, Tp = TS * K;
	// (the list of 2026-11-26: on whole pixels, as the towns' and the wilds' minimaps)
	const float WallPx = LinePx17(1.4f * Sc);
	const FVector2D Base = MapBase17(TEXT("tactical"), C, FVector2D(L.X, L.Y), K, WallPx);
	auto ToS = [&](const FVector2D& W) { return Base + FVector2D(W.Y, -W.X) * K; };
	auto Fade = [&](const FVector2D& S) { return FMath::Clamp((1.f - FVector2D::Distance(S, C) / R) / 0.38f, 0.f, 1.f); };
	// the feathered backdrop, no frame
	if (UTexture2D* T = GetSoftDisc()) DrawTexture(T, C.X - R * 1.3f, C.Y - R * 1.3f, R * 2.6f, R * 2.6f, 0.f, 0.f, 1.f, 1.f, FLinearColor(0.004f, 0.005f, 0.007f, 0.92f), BLEND_Translucent);
	CacheTiles();
	// (mistward: the dungeon's name over the minimap)
	if (!Gen->DungeonTitle.IsEmpty())
	{
		float Tw0, Th0; UI.TextSize(Gen->DungeonTitle.ToUpper(), Tw0, Th0, Small, Sc * 1.1f, ERDType::Title);
		UI.Text(Gen->DungeonTitle.ToUpper(), FLinearColor(0.f, 0.f, 0.f, 0.8f), C.X - Tw0 * 0.5f + 1.5f * Sc, C.Y - Ring - Th0 - 2.f * Sc + 1.5f * Sc, Small, Sc * 1.1f, ERDType::Title);
		UI.Text(Gen->DungeonTitle.ToUpper(), FLinearColor(1.f, 0.84f, 0.5f, 1.f), C.X - Tw0 * 0.5f, C.Y - Ring - Th0 - 2.f * Sc, Small, Sc * 1.1f, ERDType::Title);
	}
	const float Now = GetWorld()->GetTimeSeconds();
	TSet<FIntPoint> Fresh;           // (sections generated in the last 4 s: their tiles tinted)
	for (const auto& KV : Gen->MapData) if (KV.Value.GeneratedTime >= 0.f && Now - KV.Value.GeneratedTime < 4.f) Fresh.Add(KV.Key);
	const int32 X0 = FMath::FloorToInt((L.X - Half) / TS), X1 = FMath::FloorToInt((L.X + Half) / TS);
	const int32 Y0 = FMath::FloorToInt((L.Y - Half) / TS), Y1 = FMath::FloorToInt((L.Y + Half) / TS);
	const FLinearColor Room(0.15f, 0.16f, 0.17f, 0.95f), Hall(0.115f, 0.12f, 0.13f, 0.95f), Unknown(0.055f, 0.058f, 0.064f, 0.7f), Wall(0.36f, 0.385f, 0.41f, 0.9f);
	for (int32 X = X0; X <= X1; ++X)
		for (int32 Y = Y0; Y <= Y1; ++Y)
		{
			const uint8* V = Tiles.Find(FIntPoint(X, Y));
			if (!V) continue;
			const FVector2D S = ToS(FVector2D((X + 0.5f) * TS, (Y + 0.5f) * TS));
			const float A = Fade(S);
			if (A <= 0.f) continue;
			FLinearColor Col = (*V & 2) ? ((*V & 4) ? Hall : Room) : Unknown;
			if (Fresh.Num() && Fresh.Contains(Gen->WorldToSection(FVector((X + 0.5f) * TS, (Y + 0.5f) * TS, 0.f)))) Col = FLinearColor(0.16f, 0.32f, 0.36f, Col.A);
			Box(S - FVector2D(Tp * 0.5f + 0.5f), S + FVector2D(Tp * 0.5f + 0.5f), RDTacA(Col, A));
			if (!(*V & 2)) continue;
			// a wall where this floor meets no floor (world +X is up on the screen, +Y right)
			const FVector2D W0(X * TS, Y * TS), W1((X + 1) * TS, (Y + 1) * TS);
			auto Edge = [&](const FVector2D& A_, const FVector2D& B_) { const FVector2D P = ToS(A_), Q = ToS(B_); DrawLine(P.X, P.Y, Q.X, Q.Y, RDTacA(Wall, A), WallPx); };
			if (!Tiles.Contains(FIntPoint(X + 1, Y))) Edge(FVector2D(W1.X, W0.Y), FVector2D(W1.X, W1.Y));
			if (!Tiles.Contains(FIntPoint(X - 1, Y))) Edge(FVector2D(W0.X, W0.Y), FVector2D(W0.X, W1.Y));
			if (!Tiles.Contains(FIntPoint(X, Y + 1))) Edge(FVector2D(W0.X, W1.Y), FVector2D(W1.X, W1.Y));
			if (!Tiles.Contains(FIntPoint(X, Y - 1))) Edge(FVector2D(W0.X, W0.Y), FVector2D(W1.X, W0.Y));
		}
	// (the list of 2026-12-09: the sets' borders, faint, hers brighter)
	DrawSetBorders26(TEXT("mini"), ToS, [&](const FVector2D& Q26) { return FVector2D::Distance(Q26, C) > R * 0.98f ? 0.f : Fade(Q26); }, FBox2D(C - FVector2D(R), C + FVector2D(R)), false, Sc, L);
	// the markers, bright over the dark ground
	TArray<FRDPoi> Pois; GatherPois(Pois, L, 2500.f);
	for (const FRDPoi& Pi : Pois)
	{
		const FVector2D S = ToS(Pi.W);
		if (FVector2D::Distance(S, C) > R * 0.94f) continue;
		if (Pi.Kind == 2) { Star(S, 6.5f * Sc, RDTacGold); StarsDrawn.Add(Pi.W); }
		else if (Pi.Kind == 3) Diamond(S, 5.5f * Sc, RDTacExit);
		else if (Pi.Kind == 5) SealMark(S, 5.f * Sc);
		else if (Pi.Kind == 6) { AnvilMark(S, 10.f * Sc); AnvilsDrawn.Add(Pi.W); }
	}
	// (level 5: the tier of each room she has found, small, in its middle)
	if (Gen->MaxTier > 0)
	{
		const FLinearColor TierInk(0.95f, 0.80f, 0.45f, 1.f);
		for (const auto& KV : Gen->MapData)
			for (const FRDMapRect& Rr : KV.Value.Rects)
			{
				if (!Rr.bDiscovered || Rr.bCorridor || Rr.Kind == ERDRoomKind::Junction) continue;
				const FVector2D M = ToS((FVector2D(Rr.Min) + FVector2D(Rr.Max)) * 0.5f * TS);
				const float A = Fade(M);
				if (FVector2D::Distance(M, C) > R * 0.86f || A < 0.3f) continue;
				const FString Tt = FString::Printf(TEXT("T%d"), Gen->TierOf(KV.Key));
				float Tw2, Th2; UI.TextSize(Tt, Tw2, Th2, Small, Sc * 0.95f, ERDType::Label);
				UI.Text(Tt, FLinearColor(0.f, 0.f, 0.f, 0.8f * A), M.X - Tw2 * 0.5f + 1.f * Sc, M.Y - Th2 * 0.5f + 1.f * Sc, Small, Sc * 0.95f, ERDType::Label);
				UI.Text(Tt, FLinearColor(TierInk.R, TierInk.G, TierInk.B, A), M.X - Tw2 * 0.5f, M.Y - Th2 * 0.5f, Small, Sc * 0.95f, ERDType::Label);
				MiniTierLabels.Add(FString::Printf(TEXT("%s|%d"), *ARDDungeonGenerator::KindName(Rr.Kind), Gen->TierOf(KV.Key)));
			}
	}
	for (const FRDPoi& Pi : Pois)
	{
		FVector2D S = ToS(Pi.W);
		// (mistward: a boss or a guarded ring beyond the rim is drawn on it, the way to it)
		if (FVector2D::Distance(S, C) > R * 0.94f)
		{
			if (Pi.Kind != 7 && Pi.Kind != 8) continue;
			S = C + (S - C).GetSafeNormal() * R * 0.86f;
		}
		if (Pi.Kind == 0) { SoftDot(S, 9.f * Sc, RDTacA(RDTacRed, 0.35f)); SoftDot(S, 4.6f * Sc, RDTacRed); }
		else if (Pi.Kind == 1) { SoftDot(S, 11.f * Sc, RDTacA(RDTacElite, 0.35f)); Triangle(S, 7.f * Sc, RDTacElite); }
		else if (Pi.Kind == RDEchoPing16) SoftDot(S, 4.f * Sc, RDTacA(RDTacRed, 0.30f));          // (the Echo's dim ping)
		else if (Pi.Kind >= 7) { MistMark(Pi.Kind, S, 6.f * Sc); MarksDrawn.Add(FVector(Pi.W.X, Pi.W.Y, (float)Pi.Kind)); if (Pi.Kind == RDCaveExitMark23) MapMarks23.Add(FString::Printf(TEXT("mini|%d|%.0f|%.0f"), Pi.Kind, Pi.W.X, Pi.W.Y)); }
	}
	DrawPlayerArrow(C, Yaw - 90.f, 9.f * Sc);
	if (Ra) UI.Fit(TEXT("minimap_ring"), C - FVector2D(Ring), C + FVector2D(Ring));
	int32 Disc = 0, All = 0; Gen->GetDiscoveryStats(Disc, All);
	const FLinearColor Ink(0.75f, 0.77f, 0.8f, 0.85f);
	float Tw = 0.f, Th = 0.f;
	UI.Text(TEXT("N"), Ink, C.X - 4.f * Sc, C.Y - R * 0.98f, Small, Sc, ERDType::Title);
	const bool bPad = Gen->bCasterControls && Gen->GetPlayerCombat() && Gen->GetPlayerCombat()->IsUsingGamepad();
	// (the list of 2026-12-11, PR 3: the day's hour under it, as the towns' and the wilds' minimaps write it (rd.DungeonClock27))
	URDCombatComponent* Cb27 = Gen->GetPlayerCombat();
	const FString Clock27 = Cb27 ? Cb27->GetDungeonClock27() : FString();
	if (Cb27) Cb27->NoteClockDrawn27(Clock27);
	const FString Under = FString::Printf(TEXT("%d / %d rooms%s%s    %s  map"), Disc, All, Clock27.IsEmpty() ? TEXT("") : TEXT("    "), *Clock27, bPad ? TEXT("Back") : TEXT("M"));
	UI.TextSize(Under, Tw, Th, Small, Sc);
	UI.Text(Under, Ink, C.X - Tw * 0.5f, C.Y + (Ra ? Ring + 4.f * Sc : R * 0.96f), Small, Sc);
	if (Gen->MaxTier > 0) DrawTiers(Sc, FVector2D(C.X, C.Y + (Ra ? Ring + 4.f * Sc : R * 0.96f) + Th + 8.f * Sc));
}

void ARDHUD::DrawTiers(float Sc, const FVector2D& At)
{
	const APawn* P = GetOwningPawn();
	if (!P) return;
	UFont* Small = GEngine->GetSmallFont();
	const FIntPoint S = Gen->WorldToSection(P->GetActorLocation());
	TArray<TPair<FString, FLinearColor>> Ls;
	if (RDSetRows26On()) TierRows26Build(Ls, S);          // (the list of 2026-12-09: each row labelled by set and tier, RDList26b.cpp)
	else
	{
		const int32 T = Gen->TierOf(S), Open = Gen->GetOpenTiers();
		FRDSectionProgress Pr;
		const bool bHave = Gen->GetSectionProgress(S, Pr);
		Ls.Add({ FString::Printf(TEXT("TIER %d  ·  SETS CLEARED %d / %d"), T, Gen->GetTierCleared(T), Gen->TierSize(T)), FLinearColor(1.f, 0.82f, 0.35f) });
		if (bHave)
			Ls.Add({ Pr.bCleared ? FString(TEXT("this set of rooms is cleared"))
			                     : FString::Printf(TEXT("rooms %d/%d   chests %d/%d   monsters %d/%d"), Pr.RoomsExplored, Pr.Rooms, Pr.ChestsLooted, Pr.Chests.Num(), Pr.Killed.Num(), Pr.Monsters),
			         Pr.bCleared ? FLinearColor(0.45f, 0.95f, 0.5f) : FLinearColor(0.86f, 0.84f, 0.78f) });
		if (Gen->TierOpenShare < 1.f && Open < Gen->MaxTier)
		{
			// (mistward: the share rule: how far tier Open is toward it, each count against what it needs)
			FIntVector D, A;
			const int32 Pct = FMath::RoundToInt(Gen->TierOpenShare * 100.f);
			if (Gen->GetTierTally(Open, D, A))
			{
				auto Need = [&](int32 All) { return FMath::CeilToInt(All * Gen->TierOpenShare - 1e-3f); };
				Ls.Add({ FString::Printf(TEXT("tier %d opens at %d%% of tier %d"), Open + 1, Pct, Open), FLinearColor(0.7f, 0.72f, 0.75f) });
				Ls.Add({ FString::Printf(TEXT("rooms %d/%d   monsters %d/%d   chests %d/%d"), D.X, Need(A.X), D.Y, Need(A.Y), D.Z, Need(A.Z)), FLinearColor(0.86f, 0.84f, 0.78f) });
			}
			else Ls.Add({ FString::Printf(TEXT("tier %d opens at %d%% of tier %d (counting...)"), Open + 1, Pct, Open), FLinearColor(0.7f, 0.72f, 0.75f) });
		}
		else
		Ls.Add({ Open < Gen->MaxTier ? FString::Printf(TEXT("tier %d opens when all of tier %d is cleared"), Open + 1, Open) : FString::Printf(TEXT("all %d tiers are open"), Gen->MaxTier),
		         FLinearColor(0.7f, 0.72f, 0.75f) });
	}
	float Y = At.Y, Wmax = 0.f, Tw = 0.f, Th = 0.f;
	for (const auto& Lp : Ls) { UI.TextSize(Lp.Key, Tw, Th, Small, Sc, ERDType::Label); Wmax = FMath::Max(Wmax, Tw); }
	// (the list of 2026-12-09: the labelled rows are wider; the panel is kept inside the screen's right edge)
	const float Cx = RDSetRows26On() ? FMath::Min((float)At.X, Canvas->ClipX - 8.f * Sc - 10.f * Sc - Wmax * 0.5f) : At.X;
	Box(FVector2D(Cx - Wmax * 0.5f - 10.f * Sc, Y - 4.f * Sc), FVector2D(Cx + Wmax * 0.5f + 10.f * Sc, Y + (Th + 4.f * Sc) * Ls.Num() + 4.f * Sc), FLinearColor(0.02f, 0.02f, 0.03f, 0.55f));
	for (const auto& Lp : Ls)
	{
		UI.TextSize(Lp.Key, Tw, Th, Small, Sc, ERDType::Label);
		UI.Text(Lp.Key, Lp.Value, Cx - Tw * 0.5f, Y, Small, Sc, ERDType::Label);
		Y += Th + 4.f * Sc;
		TierRows26.Add(Lp.Key);
	}
	TierPanelY33 = DrawTierBar33(Sc, Cx, Y + 4.f * Sc, Wmax);          // (the list of 2026-12-26: RDList33a.cpp)
}

void ARDHUD::DrawPaintedMap(float Sc, const FVector& L, float Yaw)
{
	UFont* Small = GEngine->GetSmallFont(); UFont* Medium = GEngine->GetMediumFont();
	// the map's area in the middle of the view, between the controls (upper left) and her status panel (lower right); the
	// board's frame sits round it
	const FVector2D Cs(Canvas->ClipX * 0.5f, Canvas->ClipY * 0.5f);
	const FVector2D A(Cs.X - 450.f * Sc, 104.f * Sc), B(Cs.X + 450.f * Sc, Canvas->ClipY - 96.f * Sc);
	const FVector2D C = (A + B) * 0.5f, Hf = (B - A) * 0.5f;
	Board(TEXT("panel_wide"), A, B, Sc, 40.f * Sc);
	// the vignette: the minimap's feathered dark disc stretched over the area (the board's leather shows in its corners)
	if (UTexture2D* T = GetSoftDisc()) DrawTexture(T, C.X - Hf.X * 1.12f, C.Y - Hf.Y * 1.12f, Hf.X * 2.24f, Hf.Y * 2.24f, 0.f, 0.f, 1.f, 1.f, FLinearColor(0.004f, 0.005f, 0.007f, 0.9f), BLEND_Translucent);
	// (the list of 2026-11-20 (item 8): zoomed about the view's middle (her mark, or where the arrow keys moved it))
	const float K = (B.Y - A.Y) / (TacticalMapMeters * 100.f) * (Gen->bMapZoom15 ? Gen->MapZoom : 1.f), TS = Gen->TileSize;
	// (its middle: her, or where the arrow keys scrolled it)
	const FVector Vw = L + FVector(Gen->MapPan.X, Gen->MapPan.Y, 0.f);
	MapView = FVector2D(Vw.X, Vw.Y);
	auto ToS = [&](const FVector2D& W) { return C + FVector2D(W.Y - Vw.Y, -(W.X - Vw.X)) * K; };
	Gen->MapXC = C; Gen->MapXVw = FVector2D(Vw.X, Vw.Y); Gen->MapXK = K; Gen->MapXSheet = FBox2D(A, B); Gen->MapXKind = 3;          // (rd.MapTeleport's click)
	// (everything fades out toward the board as the minimap's terrain does toward its rim: by the distance from the middle
	// in shares of the area's half sizes)
	auto Fade = [&](const FVector2D& S) { const FVector2D D = (S - C) / Hf; return FMath::Clamp((1.f - D.Size()) / 0.24f, 0.f, 1.f); };
	auto Inside = [&](const FVector2D& S) { return S.X >= A.X && S.Y >= A.Y && S.X <= B.X && S.Y <= B.Y; };
	CacheTiles();
	const float Now = GetWorld()->GetTimeSeconds();
	TSet<FIntPoint> Fresh;
	for (const auto& KV : Gen->MapData) if (KV.Value.GeneratedTime >= 0.f && Now - KV.Value.GeneratedTime < 4.f) Fresh.Add(KV.Key);
	const float HX = Hf.Y / K + TS, HY = Hf.X / K + TS;          // (world half extents shown: screen up = world X)
	const int32 X0 = FMath::FloorToInt((Vw.X - HX) / TS), X1 = FMath::FloorToInt((Vw.X + HX) / TS);
	const int32 Y0 = FMath::FloorToInt((Vw.Y - HY) / TS), Y1 = FMath::FloorToInt((Vw.Y + HY) / TS);
	// the minimap's terrain: floors dark, hallways darker, what she has not seen darker still; a lit line where a floor
	// she has seen meets no floor
	const FLinearColor Room(0.15f, 0.16f, 0.17f, 0.95f), Hall(0.115f, 0.12f, 0.13f, 0.95f), Unknown(0.055f, 0.058f, 0.064f, 0.7f), Wall(0.36f, 0.385f, 0.41f, 0.9f);
	for (int32 X = X0; X <= X1; ++X)
		for (int32 Y = Y0; Y <= Y1; ++Y)
		{
			const uint8* V = Tiles.Find(FIntPoint(X, Y));
			if (!V) continue;
			const FVector2D S = ToS(FVector2D((X + 0.5f) * TS, (Y + 0.5f) * TS));
			const float Al = Fade(S);
			if (Al <= 0.f) continue;
			FLinearColor Col = (*V & 2) ? ((*V & 4) ? Hall : Room) : Unknown;
			if (Fresh.Num() && Fresh.Contains(Gen->WorldToSection(FVector((X + 0.5f) * TS, (Y + 0.5f) * TS, 0.f)))) Col = FLinearColor(0.16f, 0.32f, 0.36f, Col.A);
			const FVector2D W0(X * TS, Y * TS), W1((X + 1) * TS, (Y + 1) * TS);
			// (on whole pixels, so that neighbouring tiles meet without overlapping: an overlap of see-through tiles draws a grid)
			const FVector2D Qa = ToS(W0), Qb = ToS(W1);
			Box(FVector2D(FMath::RoundToFloat(FMath::Min(Qa.X, Qb.X)), FMath::RoundToFloat(FMath::Min(Qa.Y, Qb.Y))),
			    FVector2D(FMath::RoundToFloat(FMath::Max(Qa.X, Qb.X)), FMath::RoundToFloat(FMath::Max(Qa.Y, Qb.Y))), RDTacA(Col, Al));
			if (!(*V & 2)) continue;
			auto Edge = [&](const FVector2D& A_, const FVector2D& B_) { const FVector2D P = ToS(A_), Q = ToS(B_); DrawLine(P.X, P.Y, Q.X, Q.Y, RDTacA(Wall, Al), 1.6f * Sc); };
			if (!Tiles.Contains(FIntPoint(X + 1, Y))) Edge(FVector2D(W1.X, W0.Y), FVector2D(W1.X, W1.Y));
			if (!Tiles.Contains(FIntPoint(X - 1, Y))) Edge(FVector2D(W0.X, W0.Y), FVector2D(W0.X, W1.Y));
			if (!Tiles.Contains(FIntPoint(X, Y + 1))) Edge(FVector2D(W0.X, W1.Y), FVector2D(W1.X, W1.Y));
			if (!Tiles.Contains(FIntPoint(X, Y - 1))) Edge(FVector2D(W0.X, W0.Y), FVector2D(W1.X, W0.Y));
		}
	// (the list of 2026-12-09: the sets' borders, faint, hers brighter, each labelled with its number and tier)
	DrawSetBorders26(TEXT("painted"), ToS, [&](const FVector2D& Q26) { return Inside(Q26) ? Fade(Q26) : 0.f; }, FBox2D(A, B), true, Sc, L);
	// doorways of the rooms she has found: a warm bar across the gap
	for (const auto& KV : Gen->MapData)
		for (const FVector2D& D : KV.Value.Doors)
		{
			const FVector2D Q = ToS(D);
			const float Al = Fade(Q);
			if (Al <= 0.f) continue;
			const uint8* Va = Tiles.Find(FIntPoint(FMath::FloorToInt((D.X + 30.f) / TS), FMath::FloorToInt((D.Y + 30.f) / TS)));
			const uint8* Vb = Tiles.Find(FIntPoint(FMath::FloorToInt((D.X - 30.f) / TS), FMath::FloorToInt((D.Y - 30.f) / TS)));
			if (!((Va && (*Va & 2)) || (Vb && (*Vb & 2)))) continue;
			const bool bOnX = FMath::Abs(D.X / TS - FMath::RoundToFloat(D.X / TS)) < FMath::Abs(D.Y / TS - FMath::RoundToFloat(D.Y / TS));
			const FVector2D Half = bOnX ? FVector2D(0.f, TS * 0.36f) : FVector2D(TS * 0.36f, 0.f);
			const FVector2D P0 = ToS(D - Half), P1 = ToS(D + Half);
			DrawLine(P0.X, P0.Y, P1.X, P1.Y, RDTacA(RDTacDoor, 0.9f * Al), 2.5f * Sc);
		}
	// the names of the rooms she has found, in the labels' small capitals ("GREAT HALL" is written "Great Hall"), in the
	// middle of each room: on two lines when one is too wide, smaller when that is too, left out when nothing fits; faded
	// out toward the board as the tiles are
	RoomLabels.Reset(); MapTierLabels.Reset();
	{
		const FLinearColor RoomInk(0.90f, 0.82f, 0.62f, 1.f), TierInk(1.f, 0.78f, 0.38f, 1.f);
		for (const auto& KV : Gen->MapData)
			for (const FRDMapRect& R : KV.Value.Rects)
			{
				if (!R.bDiscovered || R.bCorridor || R.Kind == ERDRoomKind::Junction) continue;
				if (!Gen->IsRoomNamed25(KV.Key, (int32)(&R - KV.Value.Rects.GetData()))) continue;          // (the list of 2026-12-07: once she has been in it)
				const FVector2D Pa = ToS(FVector2D(R.Min) * TS), Pb = ToS(FVector2D(R.Max) * TS);
				const FVector2D Lo(FMath::Min(Pa.X, Pb.X), FMath::Min(Pa.Y, Pb.Y)), Hi(FMath::Max(Pa.X, Pb.X), FMath::Max(Pa.Y, Pb.Y)), Mid = (Lo + Hi) * 0.5f;
				const float Al = Fade(Mid);
				if (!Inside(Mid) || Al < 0.25f) continue;
				const FString Name = Gen->RoomName34(R.Kind);
				FString First = Name.ToUpper(), Second;
				const float RoomW = Hi.X - Lo.X - 10.f * Sc, RoomH = Hi.Y - Lo.Y - 6.f * Sc;
				// (level 5: a line under the name with the room's tier, a little smaller)
				const int32 Tier = Gen->MaxTier > 0 ? Gen->TierOf(KV.Key) : 0;
				const FString TierS = Tier > 0 ? FString::Printf(TEXT("TIER %d"), Tier) : FString();
				float Ks = Sc * 1.3f, W1 = 0.f, H1 = 0.f, W2 = 0.f, H2 = 0.f, W3 = 0.f, H3 = 0.f;
				UI.TextSize(First, W1, H1, Small, Ks, ERDType::Label);
				if (W1 > RoomW) First.Split(TEXT(" "), &First, &Second);
				for (int32 Try = 0; Try < 6; ++Try)
				{
					UI.TextSize(First, W1, H1, Small, Ks, ERDType::Label);
					if (!Second.IsEmpty()) UI.TextSize(Second, W2, H2, Small, Ks, ERDType::Label);
					if (Tier > 0) UI.TextSize(TierS, W3, H3, Small, Ks * 0.8f, ERDType::Label);
					if (FMath::Max3(W1, W2, W3) <= RoomW && H1 + H2 + H3 <= RoomH) break;
					Ks *= 0.88f;
				}
				if (FMath::Max3(W1, W2, W3) > RoomW || H1 + H2 + H3 > RoomH) continue;
				const float Lh = H1 * 0.86f, Ty0 = Mid.Y - ((Second.IsEmpty() ? H1 : Lh + H2) + (Tier > 0 ? H3 * 0.9f : 0.f)) * 0.5f;
				auto Line = [&](const FString& S, float Tw, float Y, float K_, const FLinearColor& Ink_)
				{
					UI.Text(S, FLinearColor(0.f, 0.f, 0.f, 0.85f * Al), Mid.X - Tw * 0.5f + 1.5f * Sc, Y + 1.5f * Sc, Small, K_, ERDType::Label);
					UI.Text(S, FLinearColor(Ink_.R, Ink_.G, Ink_.B, Al), Mid.X - Tw * 0.5f, Y, Small, K_, ERDType::Label);
				};
				Line(First, W1, Ty0, Ks, RoomInk);
				if (!Second.IsEmpty()) Line(Second, W2, Ty0 + Lh, Ks, RoomInk);
				if (Tier > 0)
				{
					Line(TierS, W3, Ty0 + (Second.IsEmpty() ? Lh : Lh + H2 * 0.86f), Ks * 0.8f, TierInk);
					MapTierLabels.Add(FString::Printf(TEXT("%s|%d"), *Name, Tier));
				}
				RoomLabels.Add(Name);
			}
	}
	// the markers, bright over the dark ground (as on the minimap, a little larger)
	TArray<FRDPoi> Pois; GatherPois(Pois, L, 2500.f);
	for (const FRDPoi& Pi : Pois)
	{
		const FVector2D S = ToS(Pi.W);
		if (!Inside(S) || Fade(S) < 0.3f) continue;
		if (Pi.Kind == 2) { Star(S, 8.5f * Sc, RDTacGold); StarsDrawn.Add(Pi.W); }
		else if (Pi.Kind == 3) Diamond(S, 7.5f * Sc, RDTacExit);
		else if (Pi.Kind == 5) SealMark(S, 7.f * Sc);
		else if (Pi.Kind == 6) { AnvilMark(S, 13.f * Sc); AnvilsDrawn.Add(Pi.W); }
	}
	for (const FRDPoi& Pi : Pois)
	{
		FVector2D S = ToS(Pi.W);
		if (!Inside(S) || Fade(S) < 0.3f)
		{
			// (mistward: a boss or a guarded ring beyond the board's edge is drawn near it, the way to it)
			if (Pi.Kind != 7 && Pi.Kind != 8) continue;
			const FVector2D D = (S - C) / Hf;
			S = C + (S - C) * (0.7f / FMath::Max(D.Size(), 1e-3f));
		}
		if (Pi.Kind == 0) { SoftDot(S, 11.f * Sc, RDTacA(RDTacRed, 0.35f)); SoftDot(S, 5.5f * Sc, RDTacRed); }
		else if (Pi.Kind == 1) { SoftDot(S, 13.f * Sc, RDTacA(RDTacElite, 0.35f)); Triangle(S, 8.5f * Sc, RDTacElite); }
		else if (Pi.Kind == RDEchoPing16) SoftDot(S, 4.f * Sc, RDTacA(RDTacRed, 0.30f));          // (the Echo's dim ping)
		else if (Pi.Kind >= 7) { MistMark(Pi.Kind, S, 8.f * Sc); MarksDrawn.Add(FVector(Pi.W.X, Pi.W.Y, (float)Pi.Kind)); if (Pi.Kind == RDCaveExitMark23) MapMarks23.Add(FString::Printf(TEXT("painted|%d|%.0f|%.0f"), Pi.Kind, Pi.W.X, Pi.W.Y)); }
	}
	// her arrow where she is (scrolled away from her, it may be out of view)
	MapArrow = ToS(FVector2D(L.X, L.Y)); bMapArrow = Inside(MapArrow) && Fade(MapArrow) > 0.05f;
	if (bMapArrow) DrawPlayerArrow(MapArrow, Yaw - 90.f, 12.f * Sc);
	// the plaque at the top, the compass in the upper right corner, the key in the lower left, the rooms and the key that
	// closes it at the bottom
	const FLinearColor Gold(1.f, 0.84f, 0.45f, 1.f), Ink(0.86f, 0.82f, 0.72f, 0.95f);
	float Tw, Th;
	const FString Title = Gen->DungeonTitle.IsEmpty() ? FString(TEXT("DUNGEON MAP")) : Gen->DungeonTitle.ToUpper();
	UI.TextSize(Title, Tw, Th, Medium, Sc * 1.25f, ERDType::Title);
	const float Ph = 58.f * Sc;
	const FVector2D T0(C.X - Tw * 0.5f - 90.f * Sc, A.Y + 6.f * Sc), T1(C.X + Tw * 0.5f + 90.f * Sc, A.Y + 6.f * Sc + Ph);
	if (const FRDUIArt* Pa = UI.Find(TEXT("banner"))) UI.Nine(TEXT("banner"), T0, T1, Ph / FMath::Max((float)Pa->Texture->GetSizeY(), 1.f));
	UI.Text(Title, FLinearColor(0.f, 0.f, 0.f, 0.8f), C.X - Tw * 0.5f + 2.f * Sc, (T0.Y + T1.Y - Th) * 0.5f + 2.f * Sc, Medium, Sc * 1.25f, ERDType::Title);
	UI.Text(Title, Gold, C.X - Tw * 0.5f, (T0.Y + T1.Y - Th) * 0.5f, Medium, Sc * 1.25f, ERDType::Title);
	const float Cz = 118.f * Sc;
	// (north is up: an N over the compass's gem)
	if (UI.Fit(TEXT("compass"), FVector2D(B.X - 40.f * Sc - Cz, A.Y + 46.f * Sc), FVector2D(B.X - 40.f * Sc, A.Y + 46.f * Sc + Cz)))
	{
		UI.TextSize(TEXT("N"), Tw, Th, Small, Sc * 1.2f, ERDType::Title);
		UI.Text(TEXT("N"), Gold, B.X - 40.f * Sc - Cz * 0.5f - Tw * 0.5f, A.Y + 46.f * Sc - Th - 1.f * Sc, Small, Sc * 1.2f, ERDType::Title);
	}
	{
		// (level 5: a line more, the sealed passages; another, the anvils)
		// (the list of 2026-11-20: a line for each station the map has)
		TArray<TPair<int32, const TCHAR*>> St15;
		if (Gen->bStationMarks15 && !Gen->bTown)
		{
			if (Gen->bDungeonOvens) St15.Add({ 20, TEXT("oven: bake") });          // (where ovens bake: PR #96's review)
			if (Gen->bTables14) St15.Add({ 21, TEXT("alchemist's table: potions") });
			if (Gen->bTables14 && Gen->bLibrarianInDungeon14) St15.Add({ 22, TEXT("librarian's table: scrolls") });
			if (Gen->bForge) St15.Add({ 23, TEXT("forge") });
		}
		float Y = B.Y - ((Gen->MaxTier > 0 ? 189.f : 166.f) + (Gen->Recipes.Num() > 0 ? 23.f : 0.f) + 23.f * St15.Num()) * Sc; const float X = A.X + 44.f * Sc;
		UI.Text(TEXT("KEY"), Gold, X - 6.f * Sc, Y - 30.f * Sc, Small, Sc * 1.05f, ERDType::Label);
		UI.Fit(TEXT("divider"), FVector2D(X - 14.f * Sc, Y - 14.f * Sc), FVector2D(X + 200.f * Sc, Y + 2.f * Sc));
		auto Key = [&](int32 Kind, const TCHAR* What)
		{
			const FVector2D P(X + 6.f * Sc, Y + 8.f * Sc);
			if (Kind == 0) SoftDot(P, 5.5f * Sc, RDTacRed); else if (Kind == 1) Triangle(P, 7.5f * Sc, RDTacElite); else if (Kind == 2) Star(P, 7.5f * Sc, RDTacGold);
			else if (Kind == 3) Diamond(P, 6.5f * Sc, RDTacExit); else if (Kind == 5) SealMark(P, 6.f * Sc); else if (Kind == 6) AnvilMark(P, 9.f * Sc);
			else if (Kind >= 20) MistMark(Kind, P, 5.6f * Sc);
			else DrawLine(P.X - 7.f * Sc, P.Y, P.X + 7.f * Sc, P.Y, RDTacDoor, 2.5f * Sc);
			UI.Text(What, Ink, X + 24.f * Sc, Y, Small, Sc);
			Y += 23.f * Sc;
		};
		Key(0, TEXT("monster")); Key(1, TEXT("elite")); Key(2, TEXT("unlooted chest or trunk")); Key(3, TEXT("unexplored passage")); Key(4, TEXT("door"));
		if (Gen->MaxTier > 0) Key(5, TEXT("sealed passage"));
		if (Gen->Recipes.Num() > 0) Key(6, TEXT("anvil: make repair items"));
		for (const TPair<int32, const TCHAR*>& Kv : St15) Key(Kv.Key, Kv.Value);
		// (mistward: its own markers, a column of their own to the right of the key)
		const bool bPrisonKey = Gen->PrisonerDefs.Num() > 0;
		FVector ExAt23, ExRoom23;
		const bool bExitKey23 = Gen->CaveExitMark23(ExAt23, ExRoom23);          // (the list of 2026-12-03b: a cave's way out)
		const bool bUsurperKey24 = Gen->bBossEncounters && RDOneBoss24On() && Gen->HasUsurper24();          // (the list of 2026-12-05)
		if (Gen->bBossEncounters || Gen->bRingGuards || Gen->bDropOnDeath || Gen->bTeleporters || Gen->Traps.Num() > 0 || Gen->bAllyMarkers || bPrisonKey || bExitKey23)
		{
			// (its lines from the bottom up: 23 a line over the 51 of the rim; 166 for five, as before)
			const int32 Nk = (Gen->bBossEncounters ? 1 : 0) + (Gen->bRingGuards ? 1 : 0) + (Gen->bDropOnDeath ? 1 : 0) + (Gen->bTeleporters || Gen->bBossPorts ? 1 : 0)
				+ (Gen->Traps.Num() > 0 && Gen->HeroFindsTraps() ? 1 : 0) + (Gen->bAllyMarkers ? 1 : 0) + (bPrisonKey ? 1 : 0) + (bExitKey23 ? 1 : 0) + (bUsurperKey24 ? 1 : 0);
			float Y2 = B.Y - (51.f + 23.f * FMath::Max(Nk, 5)) * Sc; const float X2 = X + 250.f * Sc;
			auto Key2 = [&](int32 Kind, const TCHAR* What) { MistMark(Kind, FVector2D(X2 + 6.f * Sc, Y2 + 8.f * Sc), 6.f * Sc); UI.Text(What, Ink, X2 + 24.f * Sc, Y2, Small, Sc); Y2 += 23.f * Sc; };
			if (Gen->bBossEncounters) Key2(7, TEXT("a tier's boss"));
			if (bUsurperKey24) Key2(RDUsurperMark24, TEXT("the usurper"));
			if (Gen->bRingGuards) Key2(8, TEXT("a guarded ring"));
			if (Gen->bDropOnDeath) Key2(9, TEXT("your dropped things"));
			if (Gen->bTeleporters || Gen->bBossPorts) Key2(10, TEXT("teleporter"));
			if (Gen->Traps.Num() > 0 && Gen->HeroFindsTraps()) Key2(11, TEXT("a trap you have seen"));
			if (Gen->bAllyMarkers) Key2(12, TEXT("your ally"));
			if (bPrisonKey) Key2(13, TEXT("a prisoner in a cell"));
			if (bExitKey23) Key2(RDCaveExitMark23, TEXT("the way out"));
		}
	}
	int32 Disc = 0, All = 0; Gen->GetDiscoveryStats(Disc, All);
	const bool bPad = Gen->bCasterControls && Gen->GetPlayerCombat() && Gen->GetPlayerCombat()->IsUsingGamepad();
	const FString Under = FString::Printf(TEXT("%d / %d rooms found      %s  scroll      %s  centre      %s  close"), Disc, All, bPad ? TEXT("D-pad") : TEXT("Arrows"),
	                                      bPad ? TEXT("R3") : TEXT("C"), bPad ? TEXT("Back") : TEXT("M"));
	UI.TextSize(Under, Tw, Th, Small, Sc * 1.1f);
	UI.Text(Under, Ink, C.X - Tw * 0.5f, B.Y - 34.f * Sc, Small, Sc * 1.1f);
}

void ARDHUD::DrawTacticalMap(float Sc, const FVector& L, float Yaw)
{
	// (level 4: in the minimap's painted style)
	if (UI.Has(TEXT("panel_wide"))) { DrawPaintedMap(Sc, L, Yaw); return; }
	UFont* Small = GEngine->GetSmallFont(); UFont* Medium = GEngine->GetMediumFont();
	const FVector2D C(Canvas->ClipX * 0.5f, Canvas->ClipY * 0.5f);
	const float K = Canvas->ClipY / (TacticalMapMeters * 100.f) * (Gen->bMapZoom15 ? Gen->MapZoom : 1.f), TS = Gen->TileSize;
	const FVector Vw = L + FVector(Gen->MapPan.X, Gen->MapPan.Y, 0.f);       // (her, or where the arrow keys scrolled it)
	MapView = FVector2D(Vw.X, Vw.Y);
	auto ToS = [&](const FVector2D& W) { return C + FVector2D(W.Y - Vw.Y, -(W.X - Vw.X)) * K; };
	Gen->MapXC = C; Gen->MapXVw = FVector2D(Vw.X, Vw.Y); Gen->MapXK = K; Gen->MapXSheet = FBox2D(FVector2D(0, 0), FVector2D(Canvas->ClipX, Canvas->ClipY)); Gen->MapXKind = 3;
	// a light veil only: the game shows through
	Box(FVector2D(0, 0), FVector2D(Canvas->ClipX, Canvas->ClipY), FLinearColor(0.f, 0.012f, 0.02f, 0.28f));
	CacheTiles();
	const float HX = C.Y / K + TS, HY = C.X / K + TS;          // (world half extents shown: screen up = world X)
	const int32 X0 = FMath::FloorToInt((Vw.X - HX) / TS), X1 = FMath::FloorToInt((Vw.X + HX) / TS);
	const int32 Y0 = FMath::FloorToInt((Vw.Y - HY) / TS), Y1 = FMath::FloorToInt((Vw.Y + HY) / TS);
	// the wireframe: where a discovered floor tile meets no floor, joined into runs along each grid line
	TMap<int32, TArray<int32>> AlongY, AlongX;      // (lines of constant world X, running along Y; lines of constant Y, along X)
	for (int32 X = X0; X <= X1; ++X)
		for (int32 Y = Y0; Y <= Y1; ++Y)
		{
			const uint8* V = Tiles.Find(FIntPoint(X, Y));
			if (!V || !(*V & 2)) continue;
			if (!Tiles.Contains(FIntPoint(X + 1, Y))) AlongY.FindOrAdd(X + 1).Add(Y);
			if (!Tiles.Contains(FIntPoint(X - 1, Y))) AlongY.FindOrAdd(X).Add(Y);
			if (!Tiles.Contains(FIntPoint(X, Y + 1))) AlongX.FindOrAdd(Y + 1).Add(X);
			if (!Tiles.Contains(FIntPoint(X, Y - 1))) AlongX.FindOrAdd(Y).Add(X);
		}
	auto Wire = [&](const FVector2D& A, const FVector2D& B)
	{
		const FVector2D P = ToS(A), Q = ToS(B);
		DrawLine(P.X, P.Y, Q.X, Q.Y, RDTacA(RDTacWire, 0.12f), 6.f * Sc);       // (glow)
		DrawLine(P.X, P.Y, Q.X, Q.Y, RDTacA(RDTacWire, 0.95f), 1.7f * Sc);
	};
	auto Runs = [&](TMap<int32, TArray<int32>>& Lines, bool bAlongY)
	{
		for (auto& KV : Lines)
		{
			TArray<int32>& Ts = KV.Value; Ts.Sort();
			int32 Start = Ts[0], Prev = Ts[0];
			for (int32 I = 1; I <= Ts.Num(); ++I)
			{
				if (I < Ts.Num() && Ts[I] == Prev + 1) { Prev = Ts[I]; continue; }
				if (I < Ts.Num() && Ts[I] == Prev) continue;
				const float Line = KV.Key * TS, A = Start * TS, B = (Prev + 1) * TS;
				if (bAlongY) Wire(FVector2D(Line, A), FVector2D(Line, B)); else Wire(FVector2D(A, Line), FVector2D(B, Line));
				if (I < Ts.Num()) { Start = Prev = Ts[I]; }
			}
		}
	};
	Runs(AlongY, true); Runs(AlongX, false);
	// (the list of 2026-12-09: the sets' borders, faint, hers brighter, each labelled with its number and tier)
	{
		const FBox2D Scr(FVector2D(0, 0), FVector2D(Canvas->ClipX, Canvas->ClipY));
		DrawSetBorders26(TEXT("tactical"), ToS, [&](const FVector2D& Q26) { return Scr.IsInside(Q26) ? 1.f : 0.f; }, Scr, true, Sc, L);
	}
	// doorways: a bright bar across the gap in the wall (a door stands on a grid line: the bar runs along it)
	for (const auto& KV : Gen->MapData)
		for (const FVector2D& D : KV.Value.Doors)
		{
			const FVector2D Q = ToS(D);
			if (Q.X < -20.f || Q.Y < -20.f || Q.X > Canvas->ClipX + 20.f || Q.Y > Canvas->ClipY + 20.f) continue;
			const uint8* Va = Tiles.Find(FIntPoint(FMath::FloorToInt((D.X + 30.f) / TS), FMath::FloorToInt((D.Y + 30.f) / TS)));
			const uint8* Vb = Tiles.Find(FIntPoint(FMath::FloorToInt((D.X - 30.f) / TS), FMath::FloorToInt((D.Y - 30.f) / TS)));
			if (!((Va && (*Va & 2)) || (Vb && (*Vb & 2)))) continue;          // (doors of rooms she has found)
			const bool bOnX = FMath::Abs(D.X / TS - FMath::RoundToFloat(D.X / TS)) < FMath::Abs(D.Y / TS - FMath::RoundToFloat(D.Y / TS));
			const FVector2D Half = bOnX ? FVector2D(0.f, TS * 0.36f) : FVector2D(TS * 0.36f, 0.f);
			const FVector2D P0 = ToS(D - Half), P1 = ToS(D + Half);
			DrawLine(P0.X, P0.Y, P1.X, P1.Y, RDTacA(RDTacDoor, 0.25f), 7.f * Sc);
			DrawLine(P0.X, P0.Y, P1.X, P1.Y, RDTacDoor, 3.f * Sc);
		}
	// what matters, as bright shapes
	TArray<FRDPoi> Pois; GatherPois(Pois, L, 2500.f);
	for (const FRDPoi& Pi : Pois)
	{
		const FVector2D S = ToS(Pi.W);
		if (S.X < 0.f || S.Y < 0.f || S.X > Canvas->ClipX || S.Y > Canvas->ClipY) continue;
		if (Pi.Kind == 0) { SoftDot(S, 13.f * Sc, RDTacA(RDTacRed, 0.35f)); SoftDot(S, 6.5f * Sc, RDTacRed); }
		else if (Pi.Kind == 1) { SoftDot(S, 16.f * Sc, RDTacA(RDTacElite, 0.35f)); Triangle(S, 10.f * Sc, RDTacElite); }
		else if (Pi.Kind == 2) { Star(S, 10.f * Sc, RDTacGold); StarsDrawn.Add(Pi.W); }
		else if (Pi.Kind == 5) SealMark(S, 8.f * Sc);
		else if (Pi.Kind == RDEchoPing16) SoftDot(S, 4.f * Sc, RDTacA(RDTacRed, 0.30f));          // (the Echo's dim ping)
		else if (Pi.Kind >= 7) { MistMark(Pi.Kind, S, 9.f * Sc); MarksDrawn.Add(FVector(Pi.W.X, Pi.W.Y, (float)Pi.Kind)); if (Pi.Kind == RDCaveExitMark23) MapMarks23.Add(FString::Printf(TEXT("tactical|%d|%.0f|%.0f"), Pi.Kind, Pi.W.X, Pi.W.Y)); }
		else Diamond(S, 9.f * Sc, RDTacExit);
	}
	MapArrow = ToS(FVector2D(L.X, L.Y));
	bMapArrow = MapArrow.X >= 0.f && MapArrow.Y >= 0.f && MapArrow.X <= Canvas->ClipX && MapArrow.Y <= Canvas->ClipY;
	if (bMapArrow) DrawPlayerArrow(MapArrow, Yaw - 90.f, 13.f * Sc);
	// title, compass and key
	const bool bPad = Gen->bCasterControls && Gen->GetPlayerCombat() && Gen->GetPlayerCombat()->IsUsingGamepad();
	float Tw, Th;
	const FString Title = TEXT("MAP");
	UI.TextSize(Title, Tw, Th, Medium, Sc * 1.3f);
	UI.Text(Title, RDTacA(RDTacWire, 0.95f), C.X - Tw * 0.5f, 30.f * Sc, Medium, Sc * 1.3f);
	const FString Sub = FString::Printf(TEXT("N up   ·   %s  scroll   ·   %s  centre   ·   %s  close"), bPad ? TEXT("D-pad") : TEXT("Arrows"), bPad ? TEXT("R3") : TEXT("C"), bPad ? TEXT("Back") : TEXT("M"));
	UI.TextSize(Sub, Tw, Th, Small, Sc);
	UI.Text(Sub, FLinearColor(0.8f, 0.92f, 0.95f, 0.85f), C.X - Tw * 0.5f, 30.f * Sc + 36.f * Sc, Small, Sc);
	float Y = Canvas->ClipY - 150.f * Sc; const float X = 40.f * Sc;
	auto Key = [&](int32 Kind, const TCHAR* What)
	{
		const FVector2D P(X, Y + 8.f * Sc);
		if (Kind == 0) SoftDot(P, 6.f * Sc, RDTacRed); else if (Kind == 1) Triangle(P, 8.f * Sc, RDTacElite); else if (Kind == 2) Star(P, 8.f * Sc, RDTacGold);
		else if (Kind == 3) Diamond(P, 7.f * Sc, RDTacExit); else if (Kind == 5) SealMark(P, 7.f * Sc); else DrawLine(P.X - 8.f * Sc, P.Y, P.X + 8.f * Sc, P.Y, RDTacDoor, 3.f * Sc);
		UI.Text(What, FLinearColor(0.85f, 0.92f, 0.95f, 0.9f), X + 18.f * Sc, Y, Small, Sc);
		Y += 24.f * Sc;
	};
	if (Gen->MaxTier > 0) Y -= 24.f * Sc;
	Key(0, TEXT("monster")); Key(1, TEXT("elite")); Key(2, TEXT("unlooted chest or trunk")); Key(3, TEXT("unexplored passage")); Key(4, TEXT("door"));
	if (Gen->MaxTier > 0) Key(5, TEXT("sealed passage"));
}

FString ARDHUD::KindCode(ERDRoomKind K)
{
	switch (K)
	{
	case ERDRoomKind::Hall: return TEXT("H"); case ERDRoomKind::Barracks: return TEXT("Ba"); case ERDRoomKind::Prison: return TEXT("P");
	case ERDRoomKind::Torture: return TEXT("To"); case ERDRoomKind::Storeroom: return TEXT("St"); case ERDRoomKind::Armory: return TEXT("Ar");
	case ERDRoomKind::Kitchen: return TEXT("K"); case ERDRoomKind::Library: return TEXT("L"); case ERDRoomKind::Chapel: return TEXT("Ch");
	case ERDRoomKind::Crypt: return TEXT("Cr"); case ERDRoomKind::Treasury: return TEXT("Tr"); case ERDRoomKind::GuardRoom: return TEXT("G");
	case ERDRoomKind::Forge: return TEXT("F"); default: return TEXT("");
	}
}

// ------------------------------------------------------------------------------------------------ random_dungeonmagic_level4
int32 ARDHUD::BreakdownCount(const FString& Ref) const
{
	const URDCombatComponent* Cb = Gen ? Gen->GetPlayerCombat() : nullptr;
	if (!Cb || Ref.Len() < 2) return 0;
	if (Ref.StartsWith(TEXT("w")))
	{
		// (copies of a found weapon among hers)
		const int32 I = FCString::Atoi(*Ref.Mid(1));
		if (!Gen->Weapons.IsValidIndex(I)) return 0;
		const FName It = Gen->Weapons[I].Item;
		int32 N = 0;
		for (const FRDWeaponDef& W : Gen->Weapons) if (W.Item == It) ++N;
		return N;
	}
	return Cb->GetItemCount(FName(*Ref.Mid(1)));
}

FString ARDHUD::DescribeItem(const FRDItemDef& It) const
{
	const URDCombatComponent* Cb = Gen ? Gen->GetPlayerCombat() : nullptr;
	const float Hp = Cb ? Cb->GetMaxHealth() : 100.f, Mp = Cb ? Cb->GetMaxMana() : 0.f;
	// (the list of 2026-11-16's sixth phase: an advanced potion's or meal's buff besides)
	const FString Buff = It.BuffKind.IsNone() || It.BuffAmount <= 0.f ? FString()
		: FString::Printf(TEXT("  Then for %.0f s: %s."), It.BuffSeconds, *URDCombatComponent::BuffWords15(It.BuffKind, It.BuffAmount, Hp));          // (one wording for every reader: PR #109's review)
	switch (It.Kind)
	{
	case ERDItemKind::Healing:
		// (the list of 2026-11-22's caves: a brew, an oil or a socket stone that heals nothing says what it is and does)
		if (It.Amount <= 0.f) return (It.Looks.IsEmpty() ? FString() : It.Looks.Left(1).ToUpper() + It.Looks.Mid(1)) + Buff;
		return FString::Printf(TEXT("Restores %.0f%% of your hit points  (%.0f HP)"), It.Amount * 100.f, It.Amount * Hp) + Buff;
	case ERDItemKind::Mana: return Mp > 0.f ? FString::Printf(TEXT("Restores %.0f%% of your mana  (%.0f)"), It.Amount * 100.f, It.Amount * Mp) : FString(TEXT("No use to you: you have no mana"));
	case ERDItemKind::Speed: return FString::Printf(TEXT("You move %.0f%% faster for %.0f seconds"), It.Amount * 100.f, It.Seconds) + Buff;
	case ERDItemKind::Food: return FString::Printf(TEXT("Restores %.0f%% of your hit points a second for %.0f s  (%.1f HP/s)"), It.Amount * 100.f, It.Seconds, It.Amount * Hp) + Buff;
	case ERDItemKind::Poison35: case ERDItemKind::Trap35:          // (the list of 2026-12-31: what it does, in her numbers now)
		return (It.Looks.IsEmpty() ? FString() : It.Looks.Left(1).ToUpper() + It.Looks.Mid(1) + TEXT("  ")) + (Cb ? Cb->ThingWords35(It) : FString());
	case ERDItemKind::Recipe:
	{
		// (a recipe found: what it teaches, where that is made and what it takes)
		if (!Gen) return TEXT("A recipe");
		const FRDRecipe* Rc = Gen->Recipes.FindByPredicate([&It](const FRDRecipe& R) { return R.Item == It.Teaches; });
		const FName St = Rc ? Gen->RecipeStation(*Rc) : NAME_None;
		TArray<FString> Ps; if (Rc) for (const FRDRecipePart& Pt : Rc->Parts) Ps.Add(FString::Printf(TEXT("%d %s"), Pt.Count, *Pt.Label));
		FString S = FString::Printf(TEXT("A recipe: read it (use it) to learn to make the %s at %s"), *It.Teaches.ToString().ToLower(), *ARDDungeonGenerator::StationPlace14(St));
		if (Ps.Num() > 0) S += TEXT(" from ") + FString::Join(Ps, TEXT(", "));
		S += TEXT(".  The recipe is used up.");
		if (Gen->KnowsRecipe14(It.Teaches)) S += TEXT("  You know it already.");
		const int32 Ti = Gen->FindItem(It.Teaches);
		if (Ti >= 0) S += TEXT("  The ") + It.Teaches.ToString().ToLower() + TEXT(": ") + DescribeItem(Gen->Items[Ti]);
		return S;
	}
	case ERDItemKind::Armour:
	{
		static const TCHAR* WeightName[3] = { TEXT("Light"), TEXT("Medium"), TEXT("Heavy") };
		FString S = FString::Printf(TEXT("%s armour"), WeightName[(int32)It.ArmourWeight]);
		if (!It.ArmourType.IsEmpty()) S += FString::Printf(TEXT(" (%s)"), *It.ArmourType);
		S += TEXT(".  ");
		if (!It.Looks.IsEmpty()) S += It.Looks.Left(1).ToUpper() + It.Looks.Mid(1) + TEXT(".  ");
		const bool bSlows = !RDArmourCost35On();          // (the user's of 2027-01-01: armour slows nobody; its cost is said instead (RDList35d.cpp))
		if (It.DamageRating > 0) S += bSlows ? FString::Printf(TEXT("Damage reduction %d / 10, speed %d / 10.  "), It.DamageRating, It.SpeedRating) : FString::Printf(TEXT("Damage reduction %d / 10.  "), It.DamageRating);
		S += FString::Printf(TEXT("Worn, each blow on you takes %.0f%% less"), It.Amount * 100.f);
		S += It.Slower > 0.f && bSlows ? FString::Printf(TEXT(" and you move %.0f%% slower."), It.Slower * 100.f) : FString(TEXT("."));
		S += RDArmourCostWords35(It, false);
		if (Cb) S += Cb->ArmourWords35(It);          // (the list of 2026-12-31: a wrap's own gifts)
		if (Gen) S += Gen->ArmourResistWords29(It.Name);          // (the list of 2026-12-17, PR 15: its resistances by type)
		if (It.Durability > 0.f)
		{
			const float Left = Cb ? Cb->GetArmourWear(It.Name) : It.Durability;
			S += FString::Printf(TEXT("  Durability %.0f / %.0f: each blow that reaches you takes 1 off; at 0 it takes off half as much."), Left, It.Durability);
			if (Left <= 0.f) S += TEXT("  It is worn out: mend it with a repair item.");
		}
		const FString No = Gen ? Gen->ArmourRefusal(It, It.Name.ToString().ToLower()) : FString();
		if (!No.IsEmpty()) S += TEXT("  ") + No + TEXT(".");
		return S;
	}
	case ERDItemKind::Repair:
		// (the list of 2026-11-22's caves: a patch or chitin mends one weight of armour only)
		if (const FString W = It.ArmourType.ToLower(); W == TEXT("light") || W == TEXT("medium") || W == TEXT("heavy"))
			return FString::Printf(TEXT("Mends %.0f%% of a set of %s armour's full durability, up to full (no other armour, no weapon).  Enter, then choose what it mends."), It.Amount * 100.f, *W);
		return FString::Printf(TEXT("Mends %.0f%% of a set of armour's or a found weapon's full durability, up to full.  Enter, then choose what it mends."), It.Amount * 100.f);
	case ERDItemKind::Component:
	{
		// (the things an anvil makes with it; mistward, the list of 2026-10-30: a monster's part makes potions and scrolls, and
		// the recipes listed are those the anvil offers her now)
		TArray<FString> Uses;
		const bool bHv = Gen && Gen->bHarvest;
		bool bOven = false;
		TSet<FName> Where;          // (the list of 2026-11-16: the stations that make what it goes into (PR #81's review))
		if (Gen)
			for (const FRDRecipe& Rc : Gen->Recipes)
				if (Rc.Parts.ContainsByPredicate([&It](const FRDRecipePart& Pt) { return Pt.AnyOf.Contains(It.Name); }) && Gen->RecipeRefusal(Rc).IsEmpty()) { Uses.Add(Rc.Item.ToString().ToLower()); Where.Add(Gen->RecipeStation(Rc)); bOven |= Rc.Station == TEXT("Oven"); }
		// (the list of 2026-11-04: a garden's crops are baked at a kitchen's oven)
		FString S;
		if (bOven) S = TEXT("An ingredient from a garden: a kitchen's bread oven bakes food from it (F at an oven).");
		else if (Gen && Gen->bTables14)
		{
			// (the list of 2026-11-16: the stations that make what it goes into, by name)
			TArray<FString> W;
			if (Where.Contains(NAME_None)) W.Add(TEXT("an anvil"));
			if (Where.Contains(FName(TEXT("Alchemist")))) W.Add(TEXT("an alchemist's table (potions)"));
			if (Where.Contains(FName(TEXT("Librarian")))) W.Add(TEXT("a librarian's table (scrolls)"));
			if (Where.Contains(FName(TEXT("Forge")))) W.Add(TEXT("a forge"));
			S = W.Num() == 0 ? FString(TEXT("A crafting material."))
			    : FString::Printf(TEXT("A crafting material: made into things at %s (F there)."), *FString::Join(W, TEXT(", ")));
		}
		else S = bHv ? TEXT("A crafting material: an anvil makes potions, scrolls and repair items from it (F at an anvil; anvils are on the maps).")
		             : TEXT("A crafting material: an anvil makes repair items from it (F at an anvil; anvils are on the maps).");
		if (Uses.Num() > 8) { const int32 More = Uses.Num() - 8; Uses.SetNum(8); Uses.Add(FString::Printf(TEXT("%d more"), More)); }
		if (Uses.Num() > 0) S += TEXT("  It goes into: ") + FString::Join(Uses, TEXT(", ")) + TEXT(".");
		return S;
	}
	case ERDItemKind::Scroll:
	{
		const int32 Si = Gen ? Gen->FindSpell(It.Spell) : -1;
		if (Si < 0) return TEXT("A scroll");
		const FRDSpellDef& Sp = Gen->Spells[Si];
		FString S = FString::Printf(TEXT("Read, it casts %s (%s, tier %d) once at no mana: %s."), *Sp.Name.ToString(), RDSpellTypeName(Sp.Type), Sp.Tier, *(Sp.Effect + ARDDungeonGenerator::GroupWords35(Sp)));
		if (Sp.Cooldown > 0.f) S += FString::Printf(TEXT("  Its cooldown is the spell's (%.0f s)."), Sp.Cooldown);
		S += Gen->CardWords29(It);          // (the list of 2026-12-17, PR 16: its hurt's type)
		S += TEXT("  The scroll is used up.");
		if (!Gen->HeroReadsScroll(Sp.Type)) S += FString::Printf(TEXT("  The %s cannot read it."), *Gen->PlayerTitle.ToLower());
		return S;
	}
	case ERDItemKind::Ring:
	{
		if (It.RingKind >= ERDRingKind::Echo) return Cb ? Cb->CharmWords16(It) : FString();          // (the caves' Echo, lucky stone, charms)
		static const TCHAR* What[3] = { TEXT("mana"), TEXT("hit points"), TEXT("ranged weapons' damage") };
		static const TCHAR* Who[3] = { TEXT("spellcasters"), TEXT("the Warrior, the Warlock and the Martial Artist"), TEXT("the Rogue and the Martial Artist") };
		// (the Martial Artist's Dexterity ring: her fists and knives, never her chi attacks)
		const bool bMartialDex = It.RingKind == ERDRingKind::Dexterity && Gen && Gen->DexterityBoosts(TEXT("unarmed"));
		FString S = FString::Printf(TEXT("+%.0f%% %s while you wear it (%s; one ring of each kind at a time, rings of a kind do not add up)."),
			It.Amount * 100.f, bMartialDex ? TEXT("damage with your punches, kicks, knives and daggers (not your chi attacks)") : What[(int32)It.RingKind], Who[(int32)It.RingKind]);
		if (Cb) S += Cb->DexWords35(It);          // (the list of 2026-12-31)
		if (Gen && !Gen->HeroWearsRing(It.RingKind)) S += FString::Printf(TEXT("  The %s cannot wear it."), *Gen->PlayerTitle.ToLower());
		return S;
	}
	case ERDItemKind::Tome:
	{
		// (the list of 2026-11-12: a Rogue's manual says its art)
		if (const FRDSecondaryDef* Ad = Gen ? Gen->FindSecondary(It.Spell) : nullptr; Ad && Ad->Slot > 0)
			return FString::Printf(TEXT("A rogue's manual: teaches %s: %s.  %.0f dexterity, every %.0f s."), *Ad->Title, *Ad->Text, Ad->Dex, Ad->Cooldowns.Num() > 0 ? Ad->Cooldowns[0] : 0.f);
		const int32 Si = Gen ? Gen->FindSpell(It.Spell) : -1;
		if (Si < 0) return TEXT("A spell tome");
		const FRDSpellDef& Sp = Gen->Spells[Si];
		FString S = FString::Printf(TEXT("Teaches %s (%s): %s.  %.0f mana"), *Sp.Name.ToString(), RDSpellTypeName(Sp.Type), *(Sp.Effect + ARDDungeonGenerator::GroupWords35(Sp)), Sp.Mana);
		if (Sp.DamageType != ERDDamageType::None) S += FString::Printf(TEXT(", %s damage"), RDDamageTypeName(Sp.DamageType));          // (the list of 2026-12-17, PR 14)
		if (Sp.Cooldown > 0.f) S += FString::Printf(TEXT(", cooldown %.0f s"), Sp.Cooldown);
		S += TEXT(".");
		if (Gen && !Gen->HeroCanLearnSpell(Sp))
			S += Gen->HeroLearns(Sp.Type) && Sp.OnlyHeroes.Num() > 0
				? FString::Printf(TEXT("  Only the %s learns it."), *Sp.OnlyHeroes[0].ToString().ToLower())
				: FString::Printf(TEXT("  The %s cannot learn it."), *Gen->PlayerTitle.ToLower());
		// (the user's of 2026-10-28: the Mage's pool grows with Null Sanctum and Apocalypse)
		else if (const FRDHeroDef* H = Gen ? Gen->FindHero(Gen->CurrentHero) : nullptr)
			if (const float* Pool = H->TomeMana.Find(Sp.Name)) S += FString::Printf(TEXT("  Learning it raises your mana pool to %.0f."), *Pool);
		return S;
	}
	case ERDItemKind::Weapon:
	{
		// (level 5: Looks holds its type and ratings)
		const bool bFits = Gen && It.WeaponFits.ContainsByPredicate([this](const FRDWeaponFit& F) { return F.Hero == Gen->CurrentHero; });
		FString S = It.Looks.IsEmpty() ? FString() : It.Looks.Left(1).ToUpper() + It.Looks.Mid(1) + TEXT(".  ");
		S += FString::Printf(TEXT("Durability %.0f."), It.Amount);
		if (Gen) S += Gen->CardWords29(It);          // (the list of 2026-12-17, PR 16: its blow's number and type)
		if (!bFits) S += FString::Printf(TEXT("  The %s cannot wield it."), Gen ? *Gen->PlayerTitle.ToLower() : TEXT("hero"));
		return S;
	}
	case ERDItemKind::Shield:
	{
		// (mistward: the table's ratings, what it does in her hand, how much it can take)
		const bool bFits = Gen && It.WeaponFits.ContainsByPredicate([this](const FRDWeaponFit& F) { return F.Hero == Gen->CurrentHero; });
		FString S = It.Looks.IsEmpty() ? FString() : It.Looks.Left(1).ToUpper() + It.Looks.Mid(1) + TEXT(".  ");
		S += FString::Printf(TEXT("Damage reduction %d / 10, speed %d / 10.  In your left hand with a one-handed weapon each blow takes %.0f%% less"), It.DamageRating, It.SpeedRating, It.Amount * 100.f);
		S += It.Slower > 0.f ? FString::Printf(TEXT(" and you move %.0f%% slower."), It.Slower * 100.f) : FString(TEXT("."));
		const float Left = Cb ? Cb->GetShieldWear(It.Name) : It.Durability;
		S += FString::Printf(TEXT("  Durability %.0f / %.0f: it loses what it takes from each blow, and at 0 it breaks."), Left, It.Durability);
		if (!bFits) S += FString::Printf(TEXT("  The %s carries no shield."), Gen ? *Gen->PlayerTitle.ToLower() : TEXT("hero"));
		return S;
	}
	case ERDItemKind::Torch:
		return Cb && Cb->GetLightLeft15(It.Name) >= 0.f
			? FString::Printf(TEXT("Made at an anvil.  Lit, it is carried in your left hand and lights your way (your shield, or your second blade, waits meanwhile).  Burns %.0f of %.0f s more; a repair item restores it."), Cb->GetLightLeft15(It.Name), It.Durability)
			: FString(TEXT("Made at an anvil.  Lit, it is carried in your left hand and lights your way (your shield, or your second blade, waits meanwhile)."));
	case ERDItemKind::Light:
	{
		// (one sentence, its traps' clause by the switch (PR #97's review: two copies drift))
		FString S = FString::Printf(TEXT("Found on tier 2's monsters and in its chests.  Raised in your left hand it lights your way, and within %.0f m it shows %sthe chests and trunks not yet looted (on your map).  Your shield waits meanwhile."),
			Gen ? Gen->AnkhRevealRange / 100.f : 10.f, Gen && Gen->bAnkhChestsOnly15 ? TEXT("") : TEXT("the traps (outlined) and "));
		const float Left = Cb ? Cb->GetLightLeft15(It.Name) : -1.f;
		if (Left >= 0.f) S += FString::Printf(TEXT("  Burns %.0f of %.0f s more while raised; a repair item restores it."), Left, It.Durability);
		return S;
	}
	case ERDItemKind::Teleport:
		return FString::Printf(TEXT("Found on the teleporter of tier %d.  Used, it carries you to the first tier's teleporter in the great hall; that teleporter takes you back to tier %d's while you hold this ring."), It.TeleportTier, It.TeleportTier);
	case ERDItemKind::Slash:
	{
		// (the third list: a boss's slash: its numbers, and who can put it on a weapon)
		const int32 Si = Gen ? Gen->FindSlash(It.Name) : -1;
		if (Si < 0) return TEXT("A weapon's slash");
		const FRDSlashDef& S = Gen->Slashes[Si];
		FString T = FString::Printf(TEXT("Tier %d slash.  On a weapon, every hit does %.0f more (%s) and: %s.  Enter, then choose the weapon; T (X) takes it off a weapon again."),
			S.Tier, S.Bonus, *S.Type.ToLower(), *S.Text);
		if (Gen && !Gen->HeroSlashes()) T += FString::Printf(TEXT("  Only the Warrior's weapons take it."));
		return T;
	}
	case ERDItemKind::Key:
		return TEXT("The key of a vault of these rooms: F at the vault's door opens it (the key is used up).  Its chests hold things of the tier beyond.");
	}
	return FString();
}

void ARDHUD::DrawNotices(float Sc)
{
	const URDCombatComponent* Cb = Gen->GetPlayerCombat();
	UFont* Small = GEngine->GetSmallFont();
	UFont* Medium = GEngine->GetMediumFont();
	const float Now = GetWorld()->GetTimeSeconds();
	const bool bPad = Cb->IsUsingGamepad();
	// what she just found: a moment under the middle of the view
	const float Fa = Now - Gen->LastFoundTime;
	if (Fa >= 0.f && Fa < 3.2f && !Gen->LastFound.IsNone())
	{
		const float Al = FMath::Clamp(FMath::Min(Fa / 0.25f, (3.2f - Fa) / 0.6f), 0.f, 1.f);
		// (level 5: a container may hold up to six things: the first by name, the others counted)
		const int32 More = FMath::Max(Gen->LastFoundList.Num() - 1, 0);
		const FString N = Gen->ItemShown29(Gen->LastFound.ToString()) + (More > 0 ? FString::Printf(TEXT("  and %d more"), More) : FString());          // (a resistance potion by its words: PR 22)
		const FString Hint = bPad ? TEXT("Start  inventory") : TEXT("I  inventory");
		float Nw, Nh, Lw, Lh, Hw, Hh;
		UI.TextSize(N, Nw, Nh, Medium, Sc * 1.35f, ERDType::Title); UI.TextSize(TEXT("FOUND"), Lw, Lh, Small, Sc * 1.1f, ERDType::Label); UI.TextSize(Hint, Hw, Hh, Small, Sc);
		// (level 4: on the painted plaque, with the item's picture on its left)
		const FName Ic = ItemIcon(Gen->LastFound);
		const bool bPlaque = UI.Has(TEXT("banner"));
		const float Ih = UI.Has(Ic) ? Lh + Nh + Hh + 26.f * Sc : 0.f;
		const FRDUIArt* Pa = UI.Find(TEXT("banner"));
		const float Bh = Lh + Nh + Hh + 32.f * Sc + 28.f * Sc;                     // (the plaque's height)
		const float Ppx = Pa ? Bh / FMath::Max((float)Pa->Texture->GetSizeY(), 1.f) : 0.f;
		const float Ends = Pa ? (float)Pa->Border.X * Pa->Texture->GetSizeX() * Ppx : 0.f;   // (its iron end caps)
		const float Y = Canvas->ClipY * 0.60f, Tw0 = FMath::Max(Nw, FMath::Max(Lw, Hw)), Bw = Tw0 + 48.f * Sc + Ih + Ends * 2.f;
		const FVector2D A((Canvas->ClipX - Bw) * 0.5f, Y - 10.f * Sc), B((Canvas->ClipX + Bw) * 0.5f, Y + Lh + Nh + Hh + 22.f * Sc);
		if (bPlaque)
			UI.Nine(TEXT("banner"), A - FVector2D(0.f, 14.f * Sc), B + FVector2D(0.f, 14.f * Sc), Ppx, FLinearColor(1.f, 1.f, 1.f, Al));
		else
		{
			Box(A, B, FLinearColor(0.05f, 0.04f, 0.02f, 0.78f * Al));
			Frame(A, B, FLinearColor(1.f, 0.82f, 0.3f, 0.95f * Al), 2.f * Sc);
		}
		const float Cx = (A.X + B.X + Ih) * 0.5f;          // (the text's middle: right of the picture)
		if (Ih > 0.f) UI.Fit(Ic, FVector2D(A.X + Ends + 12.f * Sc, A.Y + 2.f * Sc), FVector2D(A.X + Ends + 12.f * Sc + Ih - 8.f * Sc, B.Y - 2.f * Sc), FLinearColor(1.f, 1.f, 1.f, Al));
		UI.Text(TEXT("FOUND"), FLinearColor(1.f, 0.82f, 0.3f, Al), Cx - Lw * 0.5f, Y, Small, Sc * 1.1f, ERDType::Label);
		UI.Text(N, FLinearColor(1.f, 0.97f, 0.88f, Al), Cx - Nw * 0.5f, Y + Lh + 4.f * Sc, Medium, Sc * 1.35f, ERDType::Title);
		UI.Text(Hint, FLinearColor(0.75f, 0.72f, 0.65f, Al), Cx - Hw * 0.5f, Y + Lh + Nh + 10.f * Sc, Small, Sc);
	}
	// what the inventory did, or a cast refused (not over the open inventory or crafting panel: they show it themselves)
	const float Ma = Now - Cb->MessageTime;
	if (!Cb->IsInventoryOpen() && !Cb->IsCraftingOpen() && Ma >= 0.f && Ma < 2.6f && !Cb->Message.IsEmpty())
	{
		const float Al = FMath::Clamp((2.6f - Ma) / 0.5f, 0.f, 1.f);
		float Tw, Th; UI.TextSize(Cb->Message, Tw, Th, Small, Sc * 1.3f);
		const float X = (Canvas->ClipX - Tw) * 0.5f, Y = Canvas->ClipY * 0.30f;
		if (const FRDUIArt* Pa = UI.Find(TEXT("banner")))
		{
			const float Bh = Th + 40.f * Sc, Px = Bh / FMath::Max((float)Pa->Texture->GetSizeY(), 1.f);
			const float Ends = (float)Pa->Border.X * Pa->Texture->GetSizeX() * Px + 14.f * Sc;
			UI.Nine(TEXT("banner"), FVector2D(X - Ends, Y - 20.f * Sc), FVector2D(X + Tw + Ends, Y + Th + 20.f * Sc), Px, FLinearColor(1.f, 1.f, 1.f, Al));
		}
		else Box(FVector2D(X - 14.f * Sc, Y - 7.f * Sc), FVector2D(X + Tw + 14.f * Sc, Y + Th + 7.f * Sc), FLinearColor(0.03f, 0.03f, 0.04f, 0.65f * Al));
		UI.Text(Cb->Message, FLinearColor(0.95f, 0.92f, 0.82f, Al), X, Y, Small, Sc * 1.3f);
	}
}

void ARDHUD::DrawReelCaption(float Sc)
{
	// (a dark band at the top middle, between the controls' panel and the minimap: the title in gold, the line under it; a line
	// too wide for the band is cut at a word into two)
	UFont* Small = GEngine->GetSmallFont();
	const float Ts = Sc * 1.15f, Ls = Sc * 1.25f, MaxW = FMath::Min(Canvas->ClipX * 0.50f, 1000.f * Sc);
	TArray<FString> Lines;
	{
		TArray<FString> Words; Gen->ReelCaptionLine.ParseIntoArray(Words, TEXT(" "));
		FString Cur;
		for (const FString& W : Words)
		{
			const FString Try = Cur.IsEmpty() ? W : Cur + TEXT(" ") + W;
			float Tw, Th; UI.TextSize(Try, Tw, Th, Small, Ls);
			if (Tw > MaxW && !Cur.IsEmpty()) { Lines.Add(Cur); Cur = W; } else Cur = Try;
		}
		if (!Cur.IsEmpty()) Lines.Add(Cur);
	}
	float Tw0 = 0.f, Th0 = 0.f; UI.TextSize(Gen->ReelCaptionTitle, Tw0, Th0, Small, Ts, ERDType::Label);
	float W = Tw0, H = Gen->ReelCaptionTitle.IsEmpty() ? 0.f : Th0 + 4.f * Sc;
	TArray<float> Lh;
	for (const FString& Ln : Lines) { float Tw, Th; UI.TextSize(Ln, Tw, Th, Small, Ls); W = FMath::Max(W, Tw); Lh.Add(Th); H += Th + 2.f * Sc; }
	const float Pad = 16.f * Sc, Y0 = 14.f * Sc;
	const FVector2D A((Canvas->ClipX - W) * 0.5f - Pad, Y0), B((Canvas->ClipX + W) * 0.5f + Pad, Y0 + H + Pad * 1.2f);
	Box(A, B, FLinearColor(0.03f, 0.03f, 0.035f, 0.62f));
	Frame(A, B, FLinearColor(0.85f, 0.70f, 0.38f, 0.75f), 1.5f * Sc);
	float Y = Y0 + Pad * 0.6f;
	if (!Gen->ReelCaptionTitle.IsEmpty())
	{
		UI.Text(Gen->ReelCaptionTitle, FLinearColor(1.f, 0.82f, 0.38f), (Canvas->ClipX - Tw0) * 0.5f, Y, Small, Ts, ERDType::Label);
		Y += Th0 + 4.f * Sc;
	}
	for (int32 I = 0; I < Lines.Num(); ++I)
	{
		float Tw, Th; UI.TextSize(Lines[I], Tw, Th, Small, Ls);
		UI.Text(Lines[I], FLinearColor(0.96f, 0.93f, 0.85f), (Canvas->ClipX - Tw) * 0.5f, Y, Small, Ls);
		Y += Lh[I] + 2.f * Sc;
	}
}

void ARDHUD::DrawInventory(float Sc)
{
	URDCombatComponent* Cb = Gen->GetPlayerCombat();
	UFont* Small = GEngine->GetSmallFont();
	UFont* Medium = GEngine->GetMediumFont();
	const bool bPad = Cb->IsUsingGamepad();
	// (level 5: choosing what a repair item mends: its list in place of the inventory's)
	const bool bRepair = Cb->IsPickingRepair();
	// (the third list: choosing the weapon a slash goes on; the inventory in tabs)
	const bool bSlashPick = !bRepair && Cb->IsPickingSlash();
	// (the sixth phase: choosing what an Angel Token raises)
	const bool bRankPick = !bRepair && !bSlashPick && Cb->IsPickingRank();
	const bool bTabs = Gen->bInventoryTabs && !bRepair && !bSlashPick && !bRankPick;
	const TArray<FString> Lines = bRepair ? Cb->GetRepairLines() : bSlashPick ? Cb->GetSlashLines() : bRankPick ? Cb->GetRankLines() : Cb->GetInventoryLines();
	const int32 Cur = bRepair ? Cb->GetRepairCursor() : bSlashPick ? Cb->GetSlashCursor() : bRankPick ? Cb->GetRankCursor() : Cb->GetInventoryCursor();
	auto SecTitle = [this](const FString& Name) { const FRDSecondaryDef* D = Gen->FindSecondary(FName(*Name)); return D ? D->Title : Name; };
	const FLinearColor Gold(1.f, 0.82f, 0.35f), Dim(0.70f, 0.68f, 0.62f), Line(0.75f, 0.65f, 0.45f, 0.9f), Worn(1.f, 0.45f, 0.35f);
	// the game stands still under it
	Box(FVector2D(0, 0), FVector2D(Canvas->ClipX, Canvas->ClipY), FLinearColor(0.f, 0.f, 0.01f, 0.55f));
	// the list's sections in order: each line's kind (its first field), the heading over it, shown empty or not
	struct FSec { FString Kind; FString Head; bool bAlways; };
	TArray<FSec> Secs;
	if (bRepair)
	{
		const int32 Ri = Gen->FindItem(Cb->GetRepairItem());
		Secs.Add({ TEXT("armour"), FString::Printf(TEXT("MEND WITH THE %s  (+%.0f%%)"), *Cb->GetRepairItem().ToString().ToUpper(), Ri >= 0 ? Gen->Items[Ri].Amount * 100.f : 0.f), false });
		Secs.Add({ TEXT("weapon"), TEXT("WEAPONS YOU FOUND"), false });
	}
	else if (bSlashPick) Secs.Add({ TEXT("weapon"), FString::Printf(TEXT("PUT THE %s ON"), *Cb->GetSlashItem().ToString().ToUpper()), true });
	else if (bRankPick)
	{
		if (Cb->GetRankSpellFor().IsNone()) Secs.Add({ TEXT("rank"), FString::Printf(TEXT("RAISE AN ABILITY WITH THE %s  (%d)"), *Cb->GetRankItem().ToString().ToUpper(), Cb->GetItemCount(Cb->GetRankItem())), true });
		else Secs.Add({ TEXT("spell"), FString::Printf(TEXT("THE SPELL %s BOOSTS"), *SecTitle(Cb->GetRankSpellFor().ToString()).ToUpper()), true });
	}
	else if (bTabs)
	{
		// (one tab's sections; its first is shown empty or not)
		switch (Cb->GetInventoryTab())
		{
		case 0: Secs.Add({ TEXT("weapon"), TEXT("WEAPONS AND SPELLS"), true }); Secs.Add({ TEXT("ability"), TEXT("ABILITIES  (ON THE QUICK BAR IF YOU PUT THEM THERE)"), false }); Secs.Add({ TEXT("passive"), TEXT("ABILITIES ALWAYS ON"), false }); Secs.Add({ TEXT("carried"),FString::Printf(TEXT("WEAPONS THE %s CANNOT WIELD"), *Gen->PlayerTitle.ToUpper()), false }); break;
		case 1: Secs.Add({ TEXT("armour"), TEXT("ARMOUR"), true }); Secs.Add({ TEXT("helmet"), TEXT("HELMET"), false }); Secs.Add({ TEXT("shield"), TEXT("SHIELDS"), false }); Secs.Add({ TEXT("torch"), TEXT("TORCH"), false }); break;
		case 2: Secs.Add({ TEXT("item"), TEXT("POTIONS AND FOOD"), true }); break;
		case 3: Secs.Add({ TEXT("component"), TEXT("MATERIALS"), true }); Secs.Add({ TEXT("repair"), TEXT("REPAIR ITEMS"), false }); Secs.Add({ TEXT("recipe"), TEXT("RECIPES  (READ ONE TO LEARN IT)"), false }); Secs.Add({ TEXT("book"), TEXT("BOOKS  (READ ONE: IT MARKS A PLACE ON YOUR MAP)"), false }); break;
		default: Secs.Add({ TEXT("slash"), TEXT("SLASHES"), true }); Secs.Add({ TEXT("scroll"), TEXT("SCROLLS  (CAST ONCE, NO MANA)"), false }); Secs.Add({ TEXT("ring"), TEXT("RINGS"), false }); Secs.Add({ TEXT("key"), TEXT("KEYS"), false }); Secs.Add({ TEXT("token"), TEXT("ANGEL TOKENS  (EACH RAISES AN ABILITY A RANK)"), false });
			Secs.Add({ TEXT("teleport"), TEXT("TELEPORT RINGS"), false }); Secs.Add({ TEXT("tome"), FString::Printf(TEXT("TOMES THE %s CANNOT LEARN"), *Gen->PlayerTitle.ToUpper()), false }); break;
		}
	}
	else
	{
		Secs.Add({ TEXT("weapon"), TEXT("WEAPONS AND SPELLS"), true });
		Secs.Add({ TEXT("ability"), TEXT("ABILITIES"), false });
		Secs.Add({ TEXT("passive"), TEXT("ABILITIES ALWAYS ON"), false });
		Secs.Add({ TEXT("token"), TEXT("ANGEL TOKENS"), false });
		Secs.Add({ TEXT("item"), TEXT("POTIONS AND FOOD"), true });
		Secs.Add({ TEXT("repair"), TEXT("REPAIR ITEMS"), false });
		Secs.Add({ TEXT("armour"), TEXT("ARMOUR"), false });
		Secs.Add({ TEXT("shield"), TEXT("SHIELDS"), false });                 // (mistward)
		Secs.Add({ TEXT("torch"), TEXT("TORCH"), false });
		Secs.Add({ TEXT("teleport"), TEXT("TELEPORT RINGS"), false });
		Secs.Add({ TEXT("ring"), TEXT("RINGS"), false });
		Secs.Add({ TEXT("scroll"), TEXT("SCROLLS"), false });
		Secs.Add({ TEXT("tome"), FString::Printf(TEXT("TOMES THE %s CANNOT LEARN"), *Gen->PlayerTitle.ToUpper()), false });
		Secs.Add({ TEXT("component"), TEXT("MATERIALS"), false });
		Secs.Add({ TEXT("recipe"), TEXT("RECIPES"), false });
		Secs.Add({ TEXT("book"), TEXT("BOOKS"), false });          // (the list of 2026-12-17, PR 24: books)
		Secs.Add({ TEXT("carried"), FString::Printf(TEXT("WEAPONS THE %s CANNOT WIELD"), *Gen->PlayerTitle.ToUpper()), false });
	}
	TArray<int32> SecOf; TArray<int32> SecCount; SecCount.Init(0, Secs.Num());
	for (const FString& L : Lines)
	{
		int32 K = Secs.IndexOfByPredicate([&L](const FSec& S) { return L.StartsWith(S.Kind + TEXT("|")); });
		if (K < 0) K = 0;
		SecOf.Add(K); ++SecCount[K];
	}
	const float Rh = 34.f * Sc, W = 1000.f * Sc, Pd = 22.f * Sc, HeadH = 58.f * Sc;
	// (the always-shown sections with nothing in them each take a row: "nothing yet"; the third list's tab strip takes room)
	float EmptyRows = 0.f;
	for (int32 K = 0; K < Secs.Num(); ++K) if (Secs[K].bAlways && SecCount[K] == 0) EmptyRows += Rh;
	const float TabH = bTabs ? 46.f * Sc : 0.f;
	// (a long list: only the rows that fit on the screen, scrolled with the cursor; a heading only over rows shown)
	auto Heads = [&](int32 F0, int32 F1)
	{
		int32 N = 0;
		for (int32 K = 0; K < Secs.Num(); ++K)
		{
			bool bShown = Secs[K].bAlways && SecCount[K] == 0;
			for (int32 I = F0; I < F1 && !bShown; ++I) bShown = SecOf[I] == K;
			N += bShown ? 1 : 0;
		}
		return N;
	};
	const float Room = Canvas->ClipY - 80.f * Sc - 150.f * Sc - 30.f * Sc - TabH;
	int32 Fit = Lines.Num(), First = 0;
	for (int32 Pass = 0; Pass < 3; ++Pass)
	{
		const int32 Nh = Heads(First, First + Fit);
		const float Empty = EmptyRows;
		if (HeadH * Nh + Empty + Rh * Lines.Num() <= Room) { Fit = Lines.Num(); First = 0; break; }
		Fit = FMath::Clamp(FMath::FloorToInt32((Room - HeadH * Nh - Empty) / Rh), 4, Lines.Num());
		// (mistward: the wheel scrolled it: from the row it scrolled to, wherever the cursor is)
		First = FMath::Clamp(Cb->ListScroll >= 0 ? Cb->ListScroll : Cur - Fit / 2, 0, FMath::Max(0, Lines.Num() - Fit));
	}
	auto Shown = [&](int32 I) { return I >= First && I < First + Fit; };
	// (the rows where they are drawn, for the pointer)
	Cb->ListRows.Reset(); Cb->ListFirst = First; Cb->ListFit = Fit; Cb->ListCount = Lines.Num();
	const int32 NhShown = Heads(First, First + Fit);
	const float ListH = 46.f * Sc + HeadH * NhShown + Rh * Fit + (Fit < Lines.Num() ? 30.f * Sc : 0.f) + EmptyRows + TabH;
	const float H = FMath::Max(ListH, (UI.Has(TEXT("slot")) ? 400.f : 330.f) * Sc) + 150.f * Sc;     // (the picture of the chosen one takes room)
	const FVector2D A((Canvas->ClipX - W) * 0.5f, FMath::Max(40.f * Sc, (Canvas->ClipY - H) * 0.5f)), B = A + FVector2D(W, H);
	// (level 4: the painted board, a divider under each heading, a picture in each row, a lit plate under the chosen row)
	if (!Board(TEXT("panel_wide"), A, B, Sc, 44.f * Sc))
	{
		Box(A, B, FLinearColor(0.035f, 0.04f, 0.055f, 0.94f));
		Frame(A, B, Line, 2.f * Sc);
	}
	const bool bDivider = UI.Has(TEXT("divider")), bPlate = UI.Has(TEXT("button"));
	const float Tin = UI.Has(TEXT("panel_wide")) ? 24.f * Sc : 0.f;      // (the title row clear of the board's corner ornaments)
	UI.Text(bRepair ? TEXT("REPAIR") : bSlashPick ? TEXT("SLASH") : TEXT("INVENTORY"), RDInk, A.X + Pd + Tin, A.Y + 16.f * Sc, Medium, Sc * 1.5f, ERDType::Title);
	// (the third list: the tabs, Q / E or LB / RB between them, a click on one)
	Cb->TabBoxes.Reset();
	if (bTabs)
	{
		static const TCHAR* TabNames[5] = { TEXT("WEAPONS"), TEXT("ARMOUR"), TEXT("POTIONS / FOOD"), TEXT("CRAFTING"), TEXT("MAGIC") };
		const TArray<FString> All = Cb->GetAllInventoryLines();
		int32 PerTab[5] = { 0, 0, 0, 0, 0 };
		for (const FString& L : All) ++PerTab[FMath::Clamp(URDCombatComponent::TabOfLine(L), 0, 4)];
		const float Tx0 = A.X + Pd + Tin, Ty = A.Y + 64.f * Sc, Tw0 = (W - 2.f * (Pd + Tin)) / 5.f, Th0 = 34.f * Sc;
		for (int32 T = 0; T < 5; ++T)
		{
			const FVector2D T0(Tx0 + T * Tw0 + 3.f * Sc, Ty), T1(Tx0 + (T + 1) * Tw0 - 3.f * Sc, Ty + Th0);
			const bool bOn = T == Cb->GetInventoryTab();
			if (bOn && bPlate) UI.Nine(TEXT("button"), T0, T1, Th0 / FMath::Max((float)UI.Find(TEXT("button"))->Texture->GetSizeY(), 1.f), FLinearColor(1.25f, 1.05f, 0.7f));
			else Box(T0, T1, bOn ? FLinearColor(0.36f, 0.27f, 0.10f, 0.95f) : FLinearColor(0.08f, 0.07f, 0.06f, 0.85f));
			Frame(T0, T1, bOn ? Gold : FLinearColor(0.55f, 0.48f, 0.34f, 0.8f), (bOn ? 2.f : 1.f) * Sc);
			const FString Lb = FString::Printf(TEXT("%s  %d"), TabNames[T], PerTab[T]);
			float Lw, Lh; UI.TextSize(Lb, Lw, Lh, Small, Sc * 0.95f, ERDType::Label);
			UI.Text(Lb, bOn ? FLinearColor::White : Dim, (T0.X + T1.X - Lw) * 0.5f, T0.Y + (Th0 - Lh) * 0.5f, Small, Sc * 0.95f, ERDType::Label);
			Cb->TabBoxes.Add(FBox2D(T0, T1));
		}
	}
	float Tw, Th;
	UI.TextSize(Gen->PlayerTitle, Tw, Th, Small, Sc * 1.2f, ERDType::Title);
	UI.Text(Gen->PlayerTitle, Gold, B.X - Pd - Tin - Tw, A.Y + 18.f * Sc, Small, Sc * 1.2f, ERDType::Title);
	if (Cb->bInventoryPausesGame) { float Pw, Ph; UI.TextSize(TEXT("the game is paused"), Pw, Ph, Small, Sc * 0.95f); UI.Text(TEXT("the game is paused"), Dim, B.X - Pd - Tin - Pw, A.Y + 42.f * Sc, Small, Sc * 0.95f); }
	// (the list of 2026-11-10: her purse, left of her hero's title, wherever gold is kept (the towns and every dungeon of the game))
	if (Gen->bTown || Gen->bTownLink)
	{
		// (the list of 2026-11-12: "amount of gold should show up in the inventory screen": larger, the purse's coins beside it
		// (icon_gold, 923 icons: the picture had never been made))
		const FString Gd = FString::Printf(TEXT("GOLD  %d"), Gen->GetGold());
		float Gw, Gh; UI.TextSize(Gd, Gw, Gh, Small, Sc * 1.5f, ERDType::Title);
		const float Gx = B.X - Pd - Tin - Tw - 40.f * Sc - Gw;
		if (UI.Has(TEXT("icon_gold"))) UI.Fit(TEXT("icon_gold"), FVector2D(Gx - 46.f * Sc, A.Y + 8.f * Sc), FVector2D(Gx - 6.f * Sc, A.Y + 48.f * Sc));
		UI.Text(Gd, FLinearColor(1.f, 0.86f, 0.3f), Gx, A.Y + 14.f * Sc, Small, Sc * 1.5f, ERDType::Title);
	}
	// ---- the list (left)
	const float Lx = A.X + Pd, Lw = W * 0.5f - Pd;
	float Y = A.Y + 76.f * Sc + TabH;
	auto Header = [&](const FString& T)
	{
		UI.Text(T, Dim, Lx, Y, Small, Sc * 1.05f, ERDType::Label); Y += 26.f * Sc;
		if (bDivider) UI.Fit(TEXT("divider"), FVector2D(Lx - 8.f * Sc, Y - 18.f * Sc), FVector2D(Lx + Lw + 8.f * Sc, Y + 12.f * Sc));
		else Box(FVector2D(Lx, Y - 4.f * Sc), FVector2D(Lx + Lw, Y - 3.f * Sc), FLinearColor(0.75f, 0.65f, 0.45f, 0.4f));
		Y += 4.f * Sc;
	};
	// (the list of 2026-12-05, PR 2: an item's quick slot after its tag, as a weapon's ("   [3]"); set for each row below)
	FString RowExtra24;
	// (the list of 2026-12-17, PR 22: a mixed potion's other types, drawn as small badges of their colours on its picture)
	TArray<ERDDamageType> RowBadges29;
	auto Row = [&](int32 I, const FString& Name, const FString& Tag0, const FLinearColor& TagC, FName Icon)
	{
		if (!Shown(I)) return;
		const FString Tag = RowExtra24.IsEmpty() ? Tag0 : (Tag0.IsEmpty() ? RowExtra24.TrimStart() : Tag0 + RowExtra24);
		const bool bOn = I == Cur;
		const FVector2D R0(Lx, Y), R1(Lx + Lw, Y + Rh - 4.f * Sc);
		Cb->ListRows.Add({ I, FBox2D(R0, FVector2D(R1.X, Y + Rh)) });
		if (bOn)
		{
			const FRDUIArt* Pl = UI.Find(TEXT("button"));
			if (bPlate) UI.Nine(TEXT("button"), R0 - FVector2D(4.f * Sc), R1 + FVector2D(4.f * Sc), (Rh + 4.f * Sc) / FMath::Max((float)Pl->Texture->GetSizeY(), 1.f), FLinearColor(1.25f, 1.05f, 0.7f));
			else Box(R0, R1, FLinearColor(0.36f, 0.27f, 0.10f, 0.95f));
			Frame(R0, R1, Gold, 2.f * Sc);
		}
		float Ix = 0.f;
		if (UI.Has(Icon)) { Ix = Rh; UI.Fit(Icon, FVector2D(R0.X + 8.f * Sc, R0.Y - 2.f * Sc), FVector2D(R0.X + 4.f * Sc + Rh, R1.Y + 2.f * Sc)); }
		if (Ix > 0.f)
			for (int32 Bd29 = 0; Bd29 < RowBadges29.Num(); ++Bd29)
			{
				const float Bz29 = 9.f * Sc;
				const FVector2D Bp29(R0.X + 4.f * Sc + Rh - (Bz29 + 2.f * Sc) * (Bd29 + 1), R1.Y - Bz29 - 2.f * Sc);
				Box(Bp29, Bp29 + FVector2D(Bz29, Bz29), RDDamageTypeColour(RowBadges29[Bd29]));
				Frame(Bp29, Bp29 + FVector2D(Bz29, Bz29), FLinearColor::Black, 1.f * Sc);
			}
		float Gw = 0.f, Gh = 0.f;
		if (!Tag.IsEmpty()) UI.TextSize(Tag, Gw, Gh, Small, Sc, ERDType::Label);
		// (a name too long beside its tag is drawn smaller)
		float Nw, Nh, Nk = Sc * 1.15f;
		UI.TextSize(Name, Nw, Nh, Small, Nk);
		const float Avail = Lw - 24.f * Sc - Ix - (Gw > 0.f ? Gw + 14.f * Sc : 0.f);
		if (Nw > Avail && Nw > 0.f) Nk *= FMath::Max(Avail / Nw, 0.7f);
		UI.Text(Name, bOn ? FLinearColor::White : FLinearColor(0.86f, 0.84f, 0.78f), R0.X + 12.f * Sc + Ix, R0.Y + 6.f * Sc, Small, Nk);
		if (!Tag.IsEmpty()) UI.Text(Tag, TagC, R1.X - 12.f * Sc - Gw, R0.Y + 8.f * Sc, Small, Sc, ERDType::Label);
		Y += Rh;
	};
	int32 LastSec = -1;
	auto Open = [&](int32 K)
	{
		// (the headings from the last one drawn up to this section: the always-shown empty ones between say so)
		for (int32 J = LastSec + 1; J <= K; ++J)
		{
			const bool bRows = SecCount[J] > 0;
			if (!bRows && !Secs[J].bAlways) continue;
			if (bRows && J < K) continue;           // (a section with rows gets its heading with its first row shown)
			if (LastSec >= 0 || J > 0) Y += 12.f * Sc;
			Header(Secs[J].Head);
			if (!bRows) { UI.Text(TEXT("nothing yet: the chests, trunks and barrels hold some"), Dim, Lx + 12.f * Sc, Y + 6.f * Sc, Small, Sc); Y += Rh; }
		}
		LastSec = K;
	};
	for (int32 I = 0; I < Lines.Num(); ++I)
	{
		if (!Shown(I)) continue;
		if (SecOf[I] != LastSec) Open(SecOf[I]);
		TArray<FString> P; Lines[I].ParseIntoArray(P, TEXT("|"));
		const FString& Kd = P.Num() > 0 ? P[0] : FString();
		RowExtra24.Reset();
		RowBadges29.Reset();
		if ((Kd == TEXT("item") || Kd == TEXT("component")) && P.Num() >= 2) RowBadges29 = Gen->PotionBadges29(FName(*P[1]));          // (PR 23: a ward's too)
		if (!bRepair && !bRankPick && !bSlashPick && Gen->bQuickSlots && P.Num() >= 2 && (Kd == TEXT("item") || Kd == TEXT("shield") || Kd == TEXT("torch") || Kd == TEXT("armour") || Kd == TEXT("scroll")))
			if (const int32 Qs24 = Cb->QuickSlotOfItem24(FName(*P[1])); Qs24 >= 0) RowExtra24 = FString::Printf(TEXT("   [%s]"), *URDCombatComponent::SlotLabel(Qs24));
		if (bRepair)
		{
			// "armour|<set>|<left>|<full>|<after>", "weapon|<index>|<name>|<left>|<full>|<after>"
			const bool bArm = Kd == TEXT("armour");
			if (P.Num() < (bArm ? 5 : 6)) continue;
			const FString Nm = bArm ? P[1] : P[2];
			const float Left = FCString::Atof(*P[bArm ? 2 : 3]), Full = FCString::Atof(*P[bArm ? 3 : 4]), After = FCString::Atof(*P[bArm ? 4 : 5]);
			const FString Tag = Left >= Full ? FString::Printf(TEXT("%.0f / %.0f  WHOLE"), Left, Full) : FString::Printf(TEXT("%.0f  TO  %.0f / %.0f"), Left, After, Full);
			Row(I, Nm, Tag, Left >= Full ? Dim : Gold, bArm ? ItemIcon(FName(*Nm)) : WeaponIcon(FCString::Atoi(*P[1])));
			continue;
		}
		if (bRankPick)
		{
			// (the sixth phase: "rank|<name>|<title>|<rank>|<max>|<next>", "spell|<name>|<boosted by>")
			if (Kd == TEXT("rank") && P.Num() >= 5)
			{
				const int32 Rk = FCString::Atoi(*P[3]), Mx = FCString::Atoi(*P[4]);
				Row(I, P[2], Rk >= Mx ? FString::Printf(TEXT("RANK %d  LAST"), Rk) : Rk == 0 ? FString(TEXT("NOT LEARNED")) : FString::Printf(TEXT("RANK %d / %d"), Rk, Mx), Rk >= Mx ? Dim : Rk > 0 ? RDCyan : Gold, FName(*(TEXT("ability_") + P[1].ToLower())));
			}
			else if (Kd == TEXT("spell") && P.Num() >= 2) Row(I, P[1], P.Num() >= 3 && !P[2].IsEmpty() && P[2] != TEXT("None") ? FString::Printf(TEXT("BOOSTED BY %s"), *SecTitle(P[2]).ToUpper()) : FString(), P.Num() >= 3 && !P[2].IsEmpty() && P[2] != TEXT("None") ? Dim : Gold, NAME_None);
			continue;
		}
		if (bSlashPick)
		{
			// (the third list: "weapon|<index>|<name>|<slash on it>")
			if (P.Num() < 3) continue;
			const int32 Wi = FCString::Atoi(*P[1]);
			Row(I, P[2], P.Num() >= 4 && !P[3].IsEmpty() ? FString::Printf(TEXT("HAS %s"), *P[3].ToUpper()) : FString(TEXT("NO SLASH")), P.Num() >= 4 && !P[3].IsEmpty() ? RDCyan : Dim, WeaponIcon(Wi));
			continue;
		}
		if (Kd == TEXT("weapon"))
		{
			// (the third list's lines name their weapon: "weapon|<name>|<left>|<full>|<index>|<count>|<slash>")
			const int32 Wi = P.Num() >= 5 ? FCString::Atoi(*P[4]) : I;
			if (!Gen->Weapons.IsValidIndex(Wi)) continue;
			const FRDWeaponDef& Wp = Gen->Weapons[Wi];
			FString Tag = Wp.bAlongside ? TEXT("ALWAYS AT HAND") : Wi == Cb->GetWeaponIndex() ? TEXT("IN YOUR HANDS") : TEXT("");
			// (level 5: a found weapon's durability left)
			if (Wp.Durability > 0.f) Tag = (Tag.IsEmpty() ? FString() : Tag + TEXT("   ")) + FString::Printf(TEXT("%.0f / %.0f"), Cb->GetWeaponWear(Wi), Wp.Durability);
			if (P.Num() >= 6 && FCString::Atoi(*P[5]) > 1) Tag += FString::Printf(TEXT("   x %s"), *P[5]);
			// (its quick slot's number, its slash)
			if (Gen->bQuickSlots && !Wp.bAlongside) { const int32 Qs = Cb->GetQuickSlots().IndexOfByKey(Wp.Name); Tag += Qs != INDEX_NONE ? FString::Printf(TEXT("   [%s]"), *URDCombatComponent::SlotLabel(Qs)) : FString(TEXT("   OFF THE BAR")); }
			Tag += Cb->WardWeaponTag29(Wi);          // (the list of 2026-12-17, PR 23: its ward and its roll)
			const FString Nm = !Wp.Slash.IsNone() ? FString::Printf(TEXT("%s  +  %s"), *Wp.Shown(), *Wp.Slash.ToString()) : Wp.Shown();
			Row(I, Nm, Tag, Wp.bAlongside ? RDCyan : Gold, Wp.Icon);
		}
		else if (Kd == TEXT("ability") && P.Num() >= 3)
		{
			// (the quick bar's abilities: "ability|<name>|<slot or -1>")
			const int32 Qs = FCString::Atoi(*P[2]);
			// (the sixth phase's: its title and rank)
			const int32 Rk = Cb->GetSecondaryRank(FName(*P[1]));
			FString Tag = Qs >= 0 ? FString::Printf(TEXT("[%s]"), *URDCombatComponent::SlotLabel(Qs)) : FString(TEXT("OFF THE BAR"));
			if (Rk > 0) Tag = FString::Printf(TEXT("RANK %d   "), Rk) + Tag;
			Row(I, SecTitle(P[1]), Tag, Qs >= 0 ? Gold : Dim, FName(*(TEXT("ability_") + P[1].ToLower())));
		}
		else if (Kd == TEXT("passive") && P.Num() >= 3) Row(I, SecTitle(P[1]), FString::Printf(TEXT("RANK %s"), *P[2]), RDCyan, FName(*(TEXT("ability_") + P[1].ToLower())));
		else if (Kd == TEXT("helmet") && P.Num() >= 2) Row(I, P.Num() >= 3 ? FString::Printf(TEXT("Helmet of the %s"), *P[2]) : FString(TEXT("Helmet")), P[1] == TEXT("1") ? TEXT("HIDDEN") : TEXT("SHOWN"), P[1] == TEXT("1") ? Dim : RDCyan, NAME_None);
		else if ((Kd == TEXT("slash") || Kd == TEXT("key")) && P.Num() >= 3) Row(I, P[1], FString::Printf(TEXT("x %s"), *P[2]), Kd == TEXT("slash") ? RDCyan : Gold, ItemIcon(FName(*P[1])));
		else if (Kd == TEXT("armour") && P.Num() >= 3)
		{
			// (level 5: WORN on the set she has on; what is left of its durability)
			const float Left = P.Num() >= 5 ? FCString::Atof(*P[3]) : 0.f, Full = P.Num() >= 5 ? FCString::Atof(*P[4]) : 0.f;
			FString Tag = P[2] == TEXT("1") ? TEXT("WORN") : TEXT("");
			if (Full > 0.f) Tag = (Tag.IsEmpty() ? FString() : Tag + TEXT("   ")) + (Left <= 0.f ? FString(TEXT("WORN OUT")) : FString::Printf(TEXT("%.0f / %.0f"), Left, Full));
			if (P.Num() >= 6) Tag += FString::Printf(TEXT("   x %s"), *P[5]);          // (mistward: copies of it)
			Tag += Cb->WardTag29(FName(*P[1]), false);          // (the list of 2026-12-17, PR 23: its ward and its roll)
			Row(I, P[1], Tag, Full > 0.f && Left <= 0.f ? Worn : RDCyan, ItemIcon(FName(*P[1])));
		}
		else if (Kd == TEXT("shield") && P.Num() >= 6)
		{
			// (mistward: IN HAND when it is on her arm with a one-handed weapon, SLUNG when worn but not usable now)
			const bool bWorn = P[2] == TEXT("1");
			FString Tag = bWorn ? (Cb->IsShieldInHand() ? TEXT("IN HAND") : TEXT("SLUNG")) : TEXT("");
			Tag = (Tag.IsEmpty() ? FString() : Tag + TEXT("   ")) + FString::Printf(TEXT("%.0f / %.0f"), FCString::Atof(*P[3]), FCString::Atof(*P[4]));
			if (P[5] != TEXT("1")) Tag += FString::Printf(TEXT("   x %s"), *P[5]);
			Row(I, P[1], Tag, RDCyan, ItemIcon(FName(*P[1])));
		}
		else if (Kd == TEXT("torch") && P.Num() >= 4) Row(I, P[1], P[2] == TEXT("1") ? FString(TEXT("LIT")) : FString::Printf(TEXT("x %s"), *P[3]), P[2] == TEXT("1") ? FLinearColor(1.f, 0.6f, 0.25f) : Gold, ItemIcon(FName(*P[1])));
		else if (Kd == TEXT("teleport") && P.Num() >= 3) Row(I, P[1], FString::Printf(TEXT("TIER %s"), *P[2]), RDCyan, ItemIcon(FName(*P[1])));
		else if (Kd == TEXT("ring") && P.Num() >= 4)
		{
			// (level 5: WORN on the one of its kind she has on)
			const FString Tag = P[2] == TEXT("1") ? FString(TEXT("WORN")) : (P[3] != TEXT("1") ? FString::Printf(TEXT("x %s"), *P[3]) : FString());
			Row(I, P[1], Tag, RDCyan, ItemIcon(FName(*P[1])));
		}
		// (mistward: a scroll her hero cannot read is dim, with no use)
		else if (Kd == TEXT("scroll") && P.Num() >= 4) Row(I, P[1], FString::Printf(TEXT("x %s"), *P[2]) + (P[3] == TEXT("1") ? FString() : FString(TEXT("   CANNOT READ"))), P[3] == TEXT("1") ? RDCyan : Dim, ItemIcon(FName(*P[1])));
		else if (Kd == TEXT("book") && P.Num() >= 4) Row(I, Gen->ItemShown29(P[1]), P[3] == TEXT("1") ? FString(TEXT("READ")) : FString(TEXT("NEW")), P[3] == TEXT("1") ? Dim : Gold, ItemIcon(FName(*P[1])));          // (the list of 2026-12-17, PR 24: a book, its title)
		else if (P.Num() >= 3) Row(I, Gen->ItemShown29(P[1]), FString::Printf(TEXT("x %s"), *P[2]), (Kd == TEXT("carried") || Kd == TEXT("component") || Kd == TEXT("tome")) ? Dim : Gold, ItemIcon(FName(*P[1])));
	}
	if (Lines.Num() == 0 || LastSec < Secs.Num() - 1) Open(Secs.Num() - 1);       // (the empty always-shown sections after the last row)
	if (Fit < Lines.Num())
	{
		const FString More = FString::Printf(TEXT("%d more above,  %d more below"), First, Lines.Num() - First - Fit);
		UI.Text(More, Dim, Lx + 12.f * Sc, Y + 6.f * Sc, Small, Sc * 0.95f);
		Y += 30.f * Sc;
	}
	// ---- the one under the cursor (right): what it does; then hers
	const float Rx = A.X + W * 0.5f + Pd, Rw = W * 0.5f - Pd * 2.f;
	float Ry = A.Y + 76.f * Sc + TabH;
	Box(FVector2D(Rx - Pd * 0.5f, Ry), FVector2D(Rx - Pd * 0.5f + 1.f, B.Y - 110.f * Sc), FLinearColor(0.75f, 0.65f, 0.45f, 0.4f));
	TArray<FString> Sel;
	if (Lines.IsValidIndex(Cur)) Lines[Cur].ParseIntoArray(Sel, TEXT("|"));
	auto Para = [&](const FString& T, const FLinearColor& C, float K)
	{
		// (wrapped at the column's width, word by word)
		TArray<FString> Words; T.ParseIntoArray(Words, TEXT(" "));
		FString Cur2;
		for (const FString& Wd : Words)
		{
			const FString Try = Cur2.IsEmpty() ? Wd : Cur2 + TEXT(" ") + Wd;
			UI.TextSize(Try, Tw, Th, Small, K);
			if (Tw > Rw && !Cur2.IsEmpty()) { UI.Text(Cur2, C, Rx, Ry, Small, K); Ry += Th + 4.f * Sc; Cur2 = Wd; }
			else Cur2 = Try;
		}
		if (!Cur2.IsEmpty()) { UI.TextSize(Cur2, Tw, Th, Small, K); UI.Text(Cur2, C, Rx, Ry, Small, K); Ry += Th + 4.f * Sc; }
	};
	auto Picture = [&](FName Ic, const FString& Title)
	{
		// (level 4: its picture large, in a slot, beside its name)
		if (UI.Has(Ic))
		{
			const float Sz = 104.f * Sc;
			UI.Fit(TEXT("slot"), FVector2D(Rx, Ry), FVector2D(Rx + Sz, Ry + Sz));
			UI.Fit(Ic, FVector2D(Rx + 16.f * Sc, Ry + 14.f * Sc), FVector2D(Rx + Sz - 16.f * Sc, Ry + Sz - 14.f * Sc));
			float Nw, Nh, Nk = Sc * 1.15f;
			UI.TextSize(Title.ToUpper(), Nw, Nh, Medium, Nk, ERDType::Title);
			if (Nw > Rw - Sz - 20.f * Sc) Nk *= FMath::Max((Rw - Sz - 20.f * Sc) / Nw, 0.6f);
			UI.Text(Title.ToUpper(), FLinearColor::White, Rx + Sz + 16.f * Sc, Ry + Sz * 0.5f - 16.f * Sc, Medium, Nk, ERDType::Title);
			Ry += Sz + 12.f * Sc;
		}
		else { UI.Text(Title.ToUpper(), FLinearColor::White, Rx, Ry, Medium, Sc * 1.15f, ERDType::Title); Ry += 40.f * Sc; }
	};
	if (bRepair && Sel.Num() >= 5)
	{
		const bool bArm = Sel[0] == TEXT("armour");
		const FString Nm = bArm ? Sel[1] : (Sel.Num() >= 6 ? Sel[2] : FString());
		const float Left = FCString::Atof(*Sel[bArm ? 2 : 3]), Full = FCString::Atof(*Sel[bArm ? 3 : 4]), After = Sel.Num() > (bArm ? 4 : 5) ? FCString::Atof(*Sel[bArm ? 4 : 5]) : Left;
		Picture(bArm ? ItemIcon(FName(*Nm)) : WeaponIcon(FCString::Atoi(*Sel[1])), Nm);
		Para(FString::Printf(TEXT("Durability now %.0f / %.0f"), Left, Full), RDInk, Sc * 1.1f);
		if (Left >= Full) Para(TEXT("It is whole: nothing to mend"), Dim, Sc * 1.05f);
		else
		{
			Para(FString::Printf(TEXT("The %s gives it back %.0f:  %.0f / %.0f after"), *Cb->GetRepairItem().ToString().ToLower(), After - Left, After, Full), FLinearColor(0.6f, 0.95f, 0.6f), Sc * 1.1f);
			if (bArm && Left <= 0.f) Para(TEXT("Worn out now: mended, it takes off its whole share again"), RDCyan, Sc * 1.05f);
		}
		Ry += 6.f * Sc;
		Para(FString::Printf(TEXT("%s  mend it      %s  back"), bPad ? TEXT("A") : TEXT("Enter"), bPad ? TEXT("B") : TEXT("Backspace")), Gold, Sc * 1.05f);
		Para(FString::Printf(TEXT("%d %s left"), Cb->GetItemCount(Cb->GetRepairItem()), *Cb->GetRepairItem().ToString().ToLower()), Dim, Sc);
	}
	else if (bRankPick && Sel.Num() >= 2)
	{
		// (the sixth phase: what the token's rank would give)
		if (Sel[0] == TEXT("rank") && Sel.Num() >= 6)
		{
			Picture(FName(*(TEXT("ability_") + Sel[1].ToLower())), Sel[2]);
			const int32 Rk = FCString::Atoi(*Sel[3]);
			for (const FString& Ln : Cb->GetSecondaryLines())
				if (Ln.StartsWith(Sel[1] + TEXT("|")) && Rk > 0) { TArray<FString> Q; Ln.ParseIntoArray(Q, TEXT("|"), false); if (Q.Num() >= 6) Para(FString::Printf(TEXT("Now (rank %d):  %s"), Rk, *Q[5]), RDInk, Sc * 1.05f); }
			Para(Rk >= FCString::Atoi(*Sel[4]) ? FString(TEXT("At its last rank")) : FString::Printf(TEXT("Rank %d:  %s"), Rk + 1, *Sel[5]), FLinearColor(0.6f, 0.95f, 0.6f), Sc * 1.1f);
		}
		else Picture(NAME_None, Sel[1]);
		Ry += 6.f * Sc;
		Para(FString::Printf(TEXT("%s  raise it      %s  back"), bPad ? TEXT("A") : TEXT("Enter"), bPad ? TEXT("B") : TEXT("Backspace")), Gold, Sc * 1.05f);
	}
	else if (bSlashPick && Sel.Num() >= 3)
	{
		// (the third list: the weapon chosen, the slash it gets, the one it would give back)
		const int32 Wi = FCString::Atoi(*Sel[1]);
		Picture(WeaponIcon(Wi), Sel[2]);
		const int32 Si = Gen->FindSlash(Cb->GetSlashItem());
		if (Si >= 0)
		{
			const FRDSlashDef& S = Gen->Slashes[Si];
			Para(FString::Printf(TEXT("The %s:  +%.0f %s on every hit;  %s"), *S.Name.ToString(), S.Bonus, *S.Type.ToLower(), *S.Text), RDInk, Sc * 1.05f);
		}
		if (Sel.Num() >= 4 && !Sel[3].IsEmpty()) Para(FString::Printf(TEXT("The %s on it now goes back into your pack"), *Sel[3].ToLower()), Dim, Sc);
		Ry += 6.f * Sc;
		Para(FString::Printf(TEXT("%s  put it on      %s  back"), bPad ? TEXT("A") : TEXT("Enter"), bPad ? TEXT("B") : TEXT("Backspace")), Gold, Sc * 1.05f);
	}
	else if (!bRepair && Sel.Num() >= 2)
	{
		// (the third list's weapon lines name their weapon's index)
		const int32 Wi = Sel[0] == TEXT("weapon") && Sel.Num() >= 5 ? FCString::Atoi(*Sel[4]) : Cur;
		Picture(Sel[0] == TEXT("weapon") ? WeaponIcon(Wi) : Sel[0] == TEXT("helmet") ? NAME_None : Sel[0] == TEXT("ability") ? FName(*(TEXT("ability_") + Sel[1].ToLower())) : ItemIcon(FName(*Sel[1])),
			Sel[0] == TEXT("helmet") ? FString(TEXT("Helmet")) : Gen->ItemShown29(Sel[1]));
		if ((Sel[0] == TEXT("ability") || Sel[0] == TEXT("passive")) && Gen->FindSecondary(FName(*Sel[1])))
		{
			// (the sixth phase: what it does at her rank and the next, its use)
			for (const FString& Ln : Cb->GetSecondaryLines())
				if (Ln.StartsWith(Sel[1] + TEXT("|")))
				{
					TArray<FString> Q; Ln.ParseIntoArray(Q, TEXT("|"), false);
					if (Q.Num() < 8) continue;
					Para(FString::Printf(TEXT("%s, rank %s / %s:  %s"), *Q[1], *Q[3], *Q[4], *Q[5]), RDInk, Sc * 1.05f);
					if (!Q[7].IsEmpty() && Q[7] != TEXT("None")) Para(FString::Printf(TEXT("Its spell: %s"), *Q[7]), RDCyan, Sc);
					if (!Q[6].IsEmpty()) Para(FString::Printf(TEXT("Next rank:  %s  (an Angel Token)"), *Q[6]), Dim, Sc);
				}
			if (Sel[0] == TEXT("ability"))
			{
				const int32 Qs = Sel.Num() >= 3 ? FCString::Atoi(*Sel[2]) : -1;
				Ry += 6.f * Sc;
				Para(Qs >= 0 ? FString::Printf(TEXT("In quick slot %s: its number makes it; on the D-pad it is made ready and the attack button makes it"), *URDCombatComponent::SlotLabel(Qs)) : FString(TEXT("Off the quick bar: 1-0 puts it on")), Gold, Sc * 1.05f);
				if (Qs >= 0 && RDQuickBar24()) Para(bPad ? FString::Printf(TEXT("%s  takes it off the bar"), RDQuickOffPad27()) : FString(TEXT("Delete or Backspace  takes it off the bar")), Dim, Sc);
			}
		}
		else if (Sel[0] == TEXT("token"))
		{
			Para(TEXT("Used: choose one of your hero's secondary abilities; it rises a rank (six ranks; the first learns it)"), RDInk, Sc * 1.05f);
			Para(TEXT("Made at an anvil from 3 Seraph Feathers (the wilderness's monsters) and a Hallowed Stone (its old shrines)"), Dim, Sc);
		}
		else if (Sel[0] == TEXT("ability"))
		{
			// (the quick bar's abilities (the user's of 2026-10-29): what it does, its own key, its slot)
			Para(Sel[1] == TEXT("Dash") ? TEXT("A dash at the monster ahead (up to 5 m, stopping short of it) and a strike with what you hold")
			                            : TEXT("A dodge: a roll out of the way; blows miss you while you roll"), RDInk, Sc * 1.05f);
			Para(Sel[1] == TEXT("Dash") ? (bPad ? TEXT("RT makes it anywhere") : TEXT("V or the right mouse button makes it anywhere")) : TEXT("B makes it anywhere"), Dim, Sc);
			Ry += 6.f * Sc;
			const int32 Qs = Sel.Num() >= 3 ? FCString::Atoi(*Sel[2]) : -1;
			const FString YSlot = URDCombatComponent::SlotLabel(Cb->GetAssignSlot());
			Para(Qs >= 0 ? FString::Printf(TEXT("In quick slot %s: its number makes it; on the D-pad it is made ready and the attack button makes it"), *URDCombatComponent::SlotLabel(Qs))
			             : FString(TEXT("Off the quick bar")), Gold, Sc * 1.05f);
			Para(Qs >= 0 ? FString::Printf(TEXT("1-0 (Y: slot %s, D-pad left / right) moves it, its own slot takes it off the bar"), *YSlot) : FString::Printf(TEXT("1-0 puts it on the bar (Y: slot %s, D-pad left / right)"), *YSlot), Dim, Sc);
			if (Qs >= 0 && RDQuickBar24()) Para(bPad ? FString::Printf(TEXT("%s  takes it off the bar"), RDQuickOffPad27()) : FString(TEXT("Delete or Backspace  takes it off the bar")), Dim, Sc);
		}
		else if (Sel[0] == TEXT("helmet"))
		{
			Para(TEXT("The worn set's helmet: shown or hidden (its share of the blows stays the same)"), RDInk, Sc * 1.05f);
			Ry += 6.f * Sc;
			Para(FString::Printf(TEXT("%s  %s it      H  the same anywhere"), bPad ? TEXT("A") : TEXT("Enter"), Sel[1] == TEXT("1") ? TEXT("show") : TEXT("hide")), Gold, Sc * 1.05f);
		}
		else if (Sel[0] == TEXT("weapon") && Gen->Weapons.IsValidIndex(Wi))
		{
			const FRDWeaponDef& Wp = Gen->Weapons[Wi];
			const bool bRanged = Wp.bSpell && Wp.BoltMesh, bMagic = Wp.bSpell && !Wp.BoltMesh;
			// (her whole bonus on it: the Martial Artist's knives, a Dexterity ring on her fists, the Rogue's ring on bolts)
			const float Bonus = Cb->GetBonusOf(Wi);
			// (level 5: a spell of the table: its line, its type, its cooldown and how long it lasts)
			const FRDSpellDef* Sp = Gen->Spells.IsValidIndex(Wp.SpellIndex) ? &Gen->Spells[Wp.SpellIndex] : nullptr;
			if (Sp)
			{
				static const TCHAR* TypeName[4] = { TEXT("Offense"), TEXT("Protection"), TEXT("Curse"), TEXT("Summoning") };
				Para(FString::Printf(TEXT("%s spell:  %s"), TypeName[(int32)Sp->Type], *(Sp->Effect + ARDDungeonGenerator::GroupWords35(*Sp))), RDInk, Sc * 1.05f);
				FString Num;
				if (Sp->Cooldown > 0.f) Num += FString::Printf(TEXT("cooldown %.0f s"), Sp->Cooldown);
				if (Sp->Duration > 0.f) Num += (Num.IsEmpty() ? FString() : FString(TEXT("  ·  "))) + FString::Printf(TEXT("lasts %.0f s"), Sp->Duration);
				if (!Num.IsEmpty()) Para(Num, Dim, Sc * 1.0f);
				if (Cb->GetCooldownLeft(Wi) > 0.f) Para(FString::Printf(TEXT("Ready in %.0f s"), FMath::CeilToFloat(Cb->GetCooldownLeft(Wi))), FLinearColor(1.f, 0.6f, 0.4f), Sc);
			}
			else
			if (Wp.Gun34.Magazine > 0) Para(Cb->GunWords34(Wi), RDInk, Sc * 1.05f);          // (the list of 2026-12-28, PR 13)
			else
			Para(bMagic ? TEXT("A spell: a bolt flies after the monster you face") : bRanged ? TEXT("A ranged weapon: its bolts fly straight at the monster you face") : TEXT("A melee weapon"), Dim, Sc * 1.05f);
			// (level 5: a found weapon's type, its ratings out of 10, what is left of it)
			if (Wp.SpeedRating > 0)
			{
				Para(FString::Printf(TEXT("%s%s  ·  speed %d / 10  ·  damage %d / 10"), *Wp.WeaponType.Left(1).ToUpper(), *Wp.WeaponType.Mid(1), Wp.SpeedRating, Wp.DamageRating), RDInk, Sc * 1.05f);
				// (a weapon her hero starts with never breaks: the third list's "these they always have")
				if (Wp.Durability <= 0.f) Para(TEXT("Yours for good: it never breaks, and it stays with you when you fall"), FLinearColor(0.75f, 0.85f, 0.7f), Sc * 1.05f);
				else Para(FString::Printf(TEXT("Durability %.0f / %.0f: a hit takes 1 off, at 0 it breaks; a repair item mends it"), Cb->GetWeaponWear(Wi), Wp.Durability), FLinearColor(0.75f, 0.85f, 0.7f), Sc * 1.05f);
			}
			const ERDDamageType Ty29 = Gen->WeaponType29(Wi);          // (the list of 2026-12-17, PR 14: "12 Fire damage")
			Para(FString::Printf(TEXT("%.0f %sdamage%s"), Cb->GetDamageOf(Wi), Ty29 != ERDDamageType::None ? *FString::Printf(TEXT("%s "), RDDamageTypeName(Ty29)) : TEXT(""), Bonus > 0.f ? *FString::Printf(TEXT("  (%.0f, +%.0f%% your %s bonus)"), Wp.Damage, Bonus * 100.f, bRanged ? TEXT("ranged") : TEXT("melee")) : TEXT("")), RDInk, Sc * 1.1f);
			if (Sp && Wp.BoltRange > 0.f) Para(FString::Printf(TEXT("A chi attack: its force strikes the monster you face up to %.0f m away; the blast hurts others within %.1f m, half as much"), Wp.BoltRange / 100.f, Sp->Splash / 100.f), Dim, Sc * 1.0f);
			if (Wp.ManaCost > 0.f) Para(Wp.ManaShare > 0.f ? FString::Printf(TEXT("%.0f mana a cast (%.0f%% of your mana)"), Wp.ManaCost, Wp.ManaShare * 100.f) : FString::Printf(TEXT("%.0f mana a cast"), Wp.ManaCost), FLinearColor(0.55f, 0.7f, 1.f), Sc * 1.1f);
			// (mistward, the Summoner: who answers, how many she leads)
			if (Sp && Sp->Kind == ERDSpellKind::Summon)
			{
				const FName Chosen = Cb->GetSummonKind15(Sp->Name);
				const int32 Mk = Gen->Monsters.IndexOfByPredicate([Chosen](const FRDMonsterDef& D) { return D.Name == Chosen; });
				const FString Who = Gen->SummonTitleOf(*Sp);
				const TArray<FName> Here15 = Cb->GetSummonKindsHere15(Sp->Name);
				if (Here15.Num() > 1)
				{
					TArray<FString> Ks; for (const FName& K : Here15) Ks.Add(Gen->KindTitle15(K));
					Para(FString::Printf(TEXT("Its kinds: %s"), *FString::Join(Ks, TEXT(", "))), Dim, Sc * 1.0f);
				}
				Para(FString::Printf(TEXT("Calls %s (as strong as a tier %d monster) to fight at your side until it falls; you lead %d at most, %d now (at your most, a cast takes the place of the most hurt)"),
					*Who, Mk >= 0 ? FMath::Max(Gen->Monsters[Mk].Tier, 1) : 1, FMath::Max(Sp->Count, 1), Gen->CountSummoned(Sp->Name)), RDCyan, Sc * 1.0f);
			}
			Ry += 6.f * Sc;
			// (the list of 2026-11-20: in her hands, a summoning of several kinds steps to the next (item 18), a found weapon is put away
			// for her bare hands (item 13))
			const int32 NKinds15 = Sp && Sp->Kind == ERDSpellKind::Summon ? Cb->GetSummonKindsHere15(Sp->Name).Num() : 0;
			const bool bKinds15 = NKinds15 > 1;
			const bool bAway15 = Wp.Mesh && Cb->GetUnarmedIndex15() >= 0;
			const FString InHands = bKinds15 ? FString::Printf(TEXT("In your hands   %s  call the next of its %d kinds"), bPad ? TEXT("A") : TEXT("Enter"), NKinds15)
				: bAway15 ? FString::Printf(TEXT("In your hands   %s  put it away"), bPad ? TEXT("A") : TEXT("Enter")) : FString(TEXT("In your hands"));
			Para(Wp.bAlongside ? TEXT("Cast with RMB or E (LB) while your weapon stays drawn") : Wi == Cb->GetWeaponIndex() ? InHands : (bPad ? TEXT("A  wield it") : TEXT("Enter  wield it")), Gold, Sc * 1.05f);
			// (the third list: its slash, its quick slot)
			if (const FRDSlashDef* Sl = Cb->SlashOf(Wi)) Para(FString::Printf(TEXT("%s:  +%.0f %s on every hit;  %s   (T / X takes it off)"), *Sl->Name.ToString(), Sl->Bonus, *Sl->Type.ToLower(), *Sl->Text), RDCyan, Sc * 1.05f);
			// (the caves' sockets: a weapon's own (PR #118's review: shown only for armour))
			if (const FString Sw = Cb->SocketWords16(Cb->WeaponGear16(Wi), true); !Sw.IsEmpty()) Para(Sw.TrimStart(), RDInk, Sc);
			if (const FString Ww29 = Cb->WardWeaponWords29(Wi); !Ww29.IsEmpty()) Para(Ww29.TrimStart(), RDInk, Sc);          // (the list of 2026-12-17, PR 23: its ward slot)
			if (Gen->bQuickSlots && !Wp.bAlongside)
			{
				const int32 Qs = Cb->GetQuickSlots().IndexOfByKey(Wp.Name);
				const FString YSlot = URDCombatComponent::SlotLabel(Cb->GetAssignSlot());
				Para(Qs != INDEX_NONE ? FString::Printf(TEXT("In quick slot %s  ·  1-0 (Y: slot %s, D-pad left / right) moves it, its own slot takes it off the bar"), *URDCombatComponent::SlotLabel(Qs), *YSlot)
				                      : FString::Printf(TEXT("Off the quick bar  ·  1-0 puts it on (Y: slot %s)"), *YSlot), Dim, Sc);
				// (the list of 2026-12-05, PR 2: the remove key; on the bar it is not broken down at an anvil)
				if (Qs != INDEX_NONE && RDQuickBar24())
					Para(FString::Printf(TEXT("%s  takes it off the bar  \u00B7  on the bar it is not broken down at an anvil"), bPad ? RDQuickOffPad27() : TEXT("Delete or Backspace")), Dim, Sc);
			}
		}
		else
		{
			const int32 Ix = Gen->FindItem(FName(*Sel[1]));
			// (the list of 2026-12-17, PR 22: a rolled resistance potion's types and shares)
			if (Ix >= 0 && Gen->PotionFamily29(FName(*Sel[1])) >= 0) Para(Gen->PotionWords29(FName(*Sel[1])), RDInk, Sc * 1.1f);
			else if (Ix >= 0 && Gen->WardFamily29(FName(*Sel[1])) >= 0) Para(Gen->WardWords29(FName(*Sel[1])), RDInk, Sc * 1.1f);          // (the list of 2026-12-17, PR 23: a ward's types and shares)
			else if (Ix >= 0 && Gen->IsBook29(FName(*Sel[1]))) Para(Gen->LorePage29(FName(*Sel[1])), RDInk, Sc * 1.1f);          // (the list of 2026-12-17, PR 24: a book's pages)
			else if (Ix >= 0) Para(DescribeItem(Gen->Items[Ix]) + (Gen->GetPlayerCombat() ? Gen->GetPlayerCombat()->SocketWords16(Gen->Items[Ix].Name) + Gen->GetPlayerCombat()->WardItemWords29(Gen->Items[Ix].Name) : FString()), RDInk, Sc * 1.1f);          // (the caves' sockets; PR 23's ward slot)
			Ry += 6.f * Sc;
			const FString Use = bPad ? TEXT("A") : TEXT("Enter");
			if (Sel[0] == TEXT("item")) Para(Use + TEXT("  use it"), Gold, Sc * 1.05f);
			else if (Sel[0] == TEXT("scroll") && Sel.Num() >= 4 && Sel[3] == TEXT("1")) Para(Use + TEXT("  read it: the spell is cast, no mana"), Gold, Sc * 1.05f);
			else if (Sel[0] == TEXT("repair")) Para(Use + TEXT("  choose what it mends"), Gold, Sc * 1.05f);
			else if (Sel[0] == TEXT("armour") || Sel[0] == TEXT("ring")) Para(Use + (Sel.Num() >= 3 && Sel[2] == TEXT("1") ? TEXT("  take it off") : TEXT("  put it on")), Gold, Sc * 1.05f);
			else if (Sel[0] == TEXT("shield")) Para(Use + (Sel.Num() >= 3 && Sel[2] == TEXT("1") ? TEXT("  put it away") : TEXT("  take it up (left hand)")), Gold, Sc * 1.05f);
			else if (Sel[0] == TEXT("torch")) Para(Use + (Sel.Num() >= 3 && Sel[2] == TEXT("1") ? TEXT("  put it out") : TEXT("  light it (left hand)")), Gold, Sc * 1.05f);
			else if (Sel[0] == TEXT("teleport")) Para(Use + TEXT("  go to the first tier's teleporter"), Gold, Sc * 1.05f);
			else if (Sel[0] == TEXT("slash")) Para(Use + TEXT("  choose the weapon it goes on"), Gold, Sc * 1.05f);
			// (the list of 2026-12-05, PR 2: its quick slot, the remove key; on the bar its last copy is not broken down at an anvil)
			if (Gen->bQuickSlots && RDQuickBar24())
			{
				const int32 Qs24 = Cb->QuickSlotOfItem24(FName(*Sel[1]));
				if (Qs24 >= 0)
					Para(FString::Printf(TEXT("In quick slot %s  \u00B7  %s  takes it off the bar  \u00B7  on the bar it is not broken down at an anvil"), *URDCombatComponent::SlotLabel(Qs24), bPad ? RDQuickOffPad27() : TEXT("Delete or Backspace")), Dim, Sc);
				else if (Cb->IsQuickableItem(FName(*Sel[1])))
					Para(FString::Printf(TEXT("Off the quick bar  ·  1-0 puts it on (Y: slot %s)"), *URDCombatComponent::SlotLabel(Cb->GetAssignSlot())), Dim, Sc);
			}
		}
	}
	// her state
	Ry = FMath::Max(Ry + 18.f * Sc, A.Y + 250.f * Sc);
	Para(FString::Printf(TEXT("Hit points  %.0f / %.0f"), FMath::CeilToFloat(Cb->GetHealth()), Cb->GetMaxHealth()), FLinearColor(0.5f, 0.9f, 0.55f), Sc * 1.05f);
	if (Cb->GetMaxMana() > 0.f) Para(FString::Printf(TEXT("Mana  %.0f / %.0f"), FMath::FloorToFloat(Cb->GetMana()), Cb->GetMaxMana()), FLinearColor(0.55f, 0.7f, 1.f), Sc * 1.05f);
	if (!Cb->GetWornArmour().IsNone())
	{
		const FName Wa = Cb->GetWornArmour();
		FString S = FString::Printf(TEXT("Armour  %s,  blows %.0f%% less"), *Wa.ToString(), Cb->GetArmour() * 100.f);
		if (Cb->GetArmourSlow() > 0.f) S += FString::Printf(TEXT(",  %.0f%% slower"), Cb->GetArmourSlow() * 100.f);
		if (Gen) if (const int32 WaIx = Gen->FindItem(Wa); WaIx >= 0) S += RDArmourCostWords35(Gen->Items[WaIx], true);
		if (Cb->GetArmourDurability(Wa) > 0.f) S += FString::Printf(TEXT(",  durability %.0f / %.0f"), Cb->GetArmourWear(Wa), Cb->GetArmourDurability(Wa));
		Para(S, RDCyan, Sc * 1.05f);
	}
	// (mistward: her shield)
	if (!Cb->GetWornShield().IsNone())
	{
		const FName Ws = Cb->GetWornShield();
		const int32 Si = Gen->FindItem(Ws);
		Para(Cb->IsShieldInHand() ? FString::Printf(TEXT("Shield  %s,  blows %.0f%% less,  durability %.0f / %.0f"), *Ws.ToString(), Cb->GetShieldShare() * 100.f, Cb->GetShieldWear(Ws), Si >= 0 ? Gen->Items[Si].Durability : 0.f)
		                          : FString::Printf(TEXT("Shield  %s,  slung (it takes nothing with this weapon%s)"), *Ws.ToString(), Cb->IsTorchHeld() ? TEXT(" or the torch") : TEXT("")), RDCyan, Sc * 1.05f);
	}
	for (const URDCombatComponent::FEffect& E : Cb->GetEffects())
		Para(URDCombatComponent::EffectWords15(E, Cb->GetMaxHealth(), false), RDCyan, Sc);
	// ---- the keys, and what was done last
	const float Fy = B.Y - 92.f * Sc;
	if (bDivider) UI.Fit(TEXT("divider"), FVector2D(A.X + Pd, Fy - 20.f * Sc), FVector2D(B.X - Pd, Fy + 20.f * Sc));
	else Box(FVector2D(A.X + Pd, Fy), FVector2D(B.X - Pd, Fy + 1.f), FLinearColor(0.75f, 0.65f, 0.45f, 0.4f));
	if (Cb->MessageTime > -50.f && !Cb->Message.IsEmpty()) UI.Text(Cb->Message, FLinearColor(1.f, 0.93f, 0.75f), A.X + Pd + Tin, Fy + 14.f * Sc, Small, Sc * 1.15f);
	const bool bMouse = Gen->bMouseUI;
	// (the third list's keys: the tabs, the quick slots, a slash taken off)
	if (bTabs)
	{
		// (the list of 2026-12-05, PR 2: the remove key, R3 or Delete / Backspace)
		const bool bOff24 = Gen->bQuickSlots && RDQuickBar24();
		const FString K3 = bPad ? FString::Printf(TEXT("LB RB  tabs      Y  into quick slot %d (D-pad left / right another)%s      X  take its slash off      A  use      B  close"), (Cb->GetAssignSlot() + 1) % 10,
		                              bOff24 ? *FString::Printf(TEXT("      %s  off the bar"), RDQuickOffPad27()) : TEXT(""))
		                        : FString::Printf(TEXT("Q E or click  tabs      1-0%s  quick slot%s      T  take its slash off      Enter%s  use      %s  scroll      I or Tab  close"),
		                              bMouse ? TEXT(" or right click") : TEXT(""), bOff24 ? TEXT("      Del / Backspace  off the bar") : TEXT(""), bMouse ? TEXT(" or click") : TEXT(""), bMouse ? TEXT("wheel") : TEXT("W S"));
		UI.Text(K3, Dim, A.X + Pd + Tin, Fy + 50.f * Sc, Small, Sc * 1.0f);
		return;
	}
	if (bSlashPick)
	{
		UI.Text(bPad ? TEXT("D-pad / left stick  select      A  put it on      B  back      Start  close") : TEXT("W S / pointer  select      Enter or click  put it on      Backspace  back      Tab  close"),
			Dim, A.X + Pd + Tin, Fy + 50.f * Sc, Small, Sc * 1.05f);
		return;
	}
	const FString Keys = bRepair ? (bPad ? TEXT("D-pad / left stick  select      A  mend it      B  back      Start  close")
	                                     : bMouse ? TEXT("W S / pointer  select     Enter or click  mend it     wheel  scroll     Backspace  back     Tab  close")
	                                              : TEXT("W S / arrows / wheel  select      Enter or E  mend it      Backspace  back      I or Tab  close"))
	                             : (bPad ? TEXT("D-pad / left stick  select      A  wield or use      Start or B  close")
	                                     : bMouse ? TEXT("W S / pointer  select      Enter or click  wield or use      wheel  scroll      I or Tab  close")
	                                              : TEXT("W S / arrows / wheel  select      Enter or E  wield or use      I or Tab  close"));
	// (the list of 2026-12-05, PR 2: the remove key where the bar is and there are no tabs)
	const FString Keys24 = !bRepair && Gen->bQuickSlots && RDQuickBar24() ? Keys + (bPad ? FString::Printf(TEXT("      %s  off the bar"), RDQuickOffPad27()) : FString(TEXT("      Del / Backspace  off the bar"))) : Keys;
	UI.Text(Keys24, Dim, A.X + Pd + Tin, Fy + 50.f * Sc, Small, Sc * 1.05f);
}

void ARDHUD::DrawCrafting(float Sc)
{
	// the anvil's panel: the recipes on the left (CAN MAKE on those she has everything for), the chosen one on the right:
	// its picture, what it mends, and each part with what she carries of it against what it takes
	URDCombatComponent* Cb = Gen->GetPlayerCombat();
	UFont* Small = GEngine->GetSmallFont();
	UFont* Medium = GEngine->GetMediumFont();
	const bool bPad = Cb->IsUsingGamepad();
	const TArray<FString> Lines = Cb->GetCraftLines();
	const int32 Cur = Cb->GetCraftCursor();
	const FLinearColor Gold(1.f, 0.82f, 0.35f), Dim(0.70f, 0.68f, 0.62f), Have(0.55f, 0.95f, 0.55f), Lack(1.f, 0.5f, 0.4f);
	Box(FVector2D(0, 0), FVector2D(Canvas->ClipX, Canvas->ClipY), FLinearColor(0.f, 0.f, 0.01f, 0.55f));
	const float Rh = 40.f * Sc, W = 1000.f * Sc, Pd = 22.f * Sc, H = 700.f * Sc;
	const FVector2D A((Canvas->ClipX - W) * 0.5f, FMath::Max(40.f * Sc, (Canvas->ClipY - H) * 0.5f)), B = A + FVector2D(W, H);
	if (!Board(TEXT("panel_wide"), A, B, Sc, 44.f * Sc))
	{
		Box(A, B, FLinearColor(0.035f, 0.04f, 0.055f, 0.94f));
		Frame(A, B, FLinearColor(0.75f, 0.65f, 0.45f, 0.9f), 2.f * Sc);
	}
	const bool bDivider = UI.Has(TEXT("divider")), bPlate = UI.Has(TEXT("button"));
	const float Tin = UI.Has(TEXT("panel_wide")) ? 24.f * Sc : 0.f;
	const bool bOven = Cb->GetCraftStation() == TEXT("Oven"), bForge = Cb->GetCraftStation() == TEXT("Forge");
	const bool bAlch = Cb->GetCraftStation() == TEXT("Alchemist"), bLib = Cb->GetCraftStation() == TEXT("Librarian");
	UI.Text(bOven ? TEXT("THE OVEN") : bForge ? TEXT("THE FORGE") : bAlch ? TEXT("THE ALCHEMIST'S TABLE") : bLib ? TEXT("THE LIBRARIAN'S TABLE") : TEXT("THE ANVIL"), RDInk, A.X + Pd + Tin, A.Y + 16.f * Sc, Medium, Sc * 1.5f, ERDType::Title);
	float Tw, Th;
	const FString Sub = bOven ? TEXT("bake food from its ingredients") : bForge ? TEXT("forge again the plain arms and armour you have found")
	                  : bAlch ? TEXT("brew potions from what you have gathered") : bLib ? TEXT("write scrolls of the spells you know")
	                          : TEXT("make repair items  ·  mend what is worn  ·  break down the weapons you found");
	UI.TextSize(Sub, Tw, Th, Small, Sc * 1.05f);
	UI.Text(Sub, Gold, B.X - Pd - Tin - Tw, A.Y + 22.f * Sc, Small, Sc * 1.05f);
	if (Cb->bInventoryPausesGame) { float Pw, Ph; UI.TextSize(TEXT("the game is paused"), Pw, Ph, Small, Sc * 0.95f); UI.Text(TEXT("the game is paused"), Dim, B.X - Pd - Tin - Pw, A.Y + 46.f * Sc, Small, Sc * 0.95f); }
	const float Lx = A.X + Pd, Lw = W * 0.42f - Pd;
	float Y = A.Y + 80.f * Sc;
	TArray<TArray<FString>> Parsed;
	// (the list of 2026-11-10: the recipes under a heading for each group, repair items first and apart from the rest; then what
	// she can mend, then what she can break down)
	FString RecipeGroup;
	auto GroupHead = [&](const FString& G)
	{
		const TCHAR* Hd = G == TEXT("1repair") ? TEXT("REPAIR ITEMS  (THEY MEND WHAT YOU WEAR AND WIELD)") : G == TEXT("2potion") ? TEXT("POTIONS") : G == TEXT("2poison") ? TEXT("POISONS") : G == TEXT("5trap") ? TEXT("TRAPS")
			: G == TEXT("3scroll") ? TEXT("SCROLLS") : G == TEXT("4food") ? TEXT("FOOD")
		               : G == TEXT("6arms") ? TEXT("WEAPONS AND SHIELDS") : G == TEXT("7armour") ? TEXT("ARMOUR") : TEXT("OTHER THINGS");
		if (!RecipeGroup.IsEmpty()) Y += 8.f * Sc;
		RecipeGroup = G;
		UI.Text(Hd, Dim, Lx, Y, Small, Sc * 1.05f, ERDType::Label); Y += 26.f * Sc;
		if (bDivider) UI.Fit(TEXT("divider"), FVector2D(Lx - 8.f * Sc, Y - 18.f * Sc), FVector2D(Lx + Lw + 8.f * Sc, Y + 12.f * Sc));
		Y += 4.f * Sc;
	};
	// (level 5: the weapons to break down follow the recipes; a long list scrolls with the cursor; the headings take some rows)
	// (PR #38's review: every heading the list will draw (each recipe group, MEND, BREAK DOWN: about 38 px each) taken off its rows)
	TSet<FString> HeadKinds;
	for (const FString& Ln : Lines)
	{
		if (Ln.StartsWith(TEXT("recipe|"))) { int32 Bar = 0; Ln.FindLastChar(TEXT('|'), Bar); HeadKinds.Add(Ln.Mid(Bar + 1)); }
		else if (Ln.StartsWith(TEXT("mend|"))) HeadKinds.Add(TEXT("mend"));
		else if (Ln.StartsWith(TEXT("breakdown|"))) HeadKinds.Add(TEXT("breakdown"));
	}
	const float HeadsH = HeadKinds.Num() * 38.f * Sc;
	const int32 Fit = FMath::Max(4, FMath::FloorToInt32((H - 80.f * Sc - 30.f * Sc - 40.f * Sc - 120.f * Sc - HeadsH) / Rh));
	const int32 First = Lines.Num() > Fit ? FMath::Clamp(Cur - Fit / 2, 0, Lines.Num() - Fit) : 0;
	bool bBreakHead = false, bMendHead = false;
	for (int32 I = 0; I < Lines.Num(); ++I)
	{
		TArray<FString> P; Lines[I].ParseIntoArray(P, TEXT("|"), false);
		Parsed.Add(P);
		if (P.Num() < 3 || I < First || I >= First + Fit) continue;
		if (P[0] == TEXT("mend") && P.Num() >= 7)
		{
			// (the list of 2026-11-10: worn gear mended for half its materials)
			if (!bMendHead)
			{
				bMendHead = true;
				Y += 8.f * Sc;
				UI.Text(TEXT("MEND  (HALF THE MATERIALS)"), Dim, Lx, Y, Small, Sc * 1.05f, ERDType::Label); Y += 26.f * Sc;
				if (bDivider) UI.Fit(TEXT("divider"), FVector2D(Lx - 8.f * Sc, Y - 18.f * Sc), FVector2D(Lx + Lw + 8.f * Sc, Y + 12.f * Sc));
				Y += 4.f * Sc;
			}
			const bool bOn = I == Cur, bCan = P[3] == TEXT("1");
			const FVector2D R0(Lx, Y), R1(Lx + Lw, Y + Rh - 4.f * Sc);
			if (bOn)
			{
				const FRDUIArt* Pl = UI.Find(TEXT("button"));
				if (bPlate) UI.Nine(TEXT("button"), R0 - FVector2D(4.f * Sc), R1 + FVector2D(4.f * Sc), (Rh + 4.f * Sc) / FMath::Max((float)Pl->Texture->GetSizeY(), 1.f), FLinearColor(1.25f, 1.05f, 0.7f));
				else Box(R0, R1, FLinearColor(0.36f, 0.27f, 0.10f, 0.95f));
				Frame(R0, R1, Gold, 2.f * Sc);
			}
			float Ix = 0.f;
			const FName Ic = P[2].StartsWith(TEXT("w")) ? WeaponIcon(FCString::Atoi(*P[2].Mid(1))) : ItemIcon(FName(*P[2].Mid(1)));
			if (UI.Has(Ic)) { Ix = Rh; UI.Fit(Ic, FVector2D(R0.X + 8.f * Sc, R0.Y - 2.f * Sc), FVector2D(R0.X + 4.f * Sc + Rh, R1.Y + 2.f * Sc)); }
			float Nw, Nh, Nk = Sc * 1.1f;
			UI.TextSize(P[1], Nw, Nh, Small, Nk);
			if (Nw > Lw - Ix - 150.f * Sc) Nk *= FMath::Max((Lw - Ix - 150.f * Sc) / Nw, 0.7f);
			UI.Text(P[1], bOn ? FLinearColor::White : FLinearColor(0.86f, 0.84f, 0.78f), R0.X + 12.f * Sc + Ix, R0.Y + 8.f * Sc, Small, Nk);
			const FString Tag = FString::Printf(TEXT("%s / %s"), *P[5], *P[6]);
			UI.TextSize(Tag, Tw, Th, Small, Sc, ERDType::Label);
			UI.Text(Tag, bCan ? Have : Dim, R1.X - 12.f * Sc - Tw, R0.Y + 10.f * Sc, Small, Sc, ERDType::Label);
			Y += Rh;
			continue;
		}
		if (P[0] == TEXT("breakdown"))
		{
			if (!bBreakHead)
			{
				bBreakHead = true;
				Y += 8.f * Sc;
				UI.Text(TEXT("BREAK DOWN"), Dim, Lx, Y, Small, Sc * 1.05f, ERDType::Label); Y += 26.f * Sc;
				if (bDivider) UI.Fit(TEXT("divider"), FVector2D(Lx - 8.f * Sc, Y - 18.f * Sc), FVector2D(Lx + Lw + 8.f * Sc, Y + 12.f * Sc));
				Y += 4.f * Sc;
			}
			const bool bOn = I == Cur, bDrawn = P.Num() > 3 && P[3] == TEXT("1");
			const FVector2D R0(Lx, Y), R1(Lx + Lw, Y + Rh - 4.f * Sc);
			if (bOn)
			{
				const FRDUIArt* Pl = UI.Find(TEXT("button"));
				if (bPlate) UI.Nine(TEXT("button"), R0 - FVector2D(4.f * Sc), R1 + FVector2D(4.f * Sc), (Rh + 4.f * Sc) / FMath::Max((float)Pl->Texture->GetSizeY(), 1.f), FLinearColor(1.25f, 1.05f, 0.7f));
				else Box(R0, R1, FLinearColor(0.36f, 0.27f, 0.10f, 0.95f));
				Frame(R0, R1, Gold, 2.f * Sc);
			}
			float Ix = 0.f;
			const FName Ic = P[2].StartsWith(TEXT("w")) ? WeaponIcon(FCString::Atoi(*P[2].Mid(1))) : ItemIcon(FName(*P[2].Mid(1)));
			if (UI.Has(Ic)) { Ix = Rh; UI.Fit(Ic, FVector2D(R0.X + 8.f * Sc, R0.Y - 2.f * Sc), FVector2D(R0.X + 4.f * Sc + Rh, R1.Y + 2.f * Sc)); }
			float Nw, Nh, Nk = Sc * 1.1f;
			UI.TextSize(P[1], Nw, Nh, Small, Nk);
			if (Nw > Lw - Ix - 150.f * Sc) Nk *= FMath::Max((Lw - Ix - 150.f * Sc) / Nw, 0.7f);
			UI.Text(P[1], bOn ? FLinearColor::White : FLinearColor(0.86f, 0.84f, 0.78f), R0.X + 12.f * Sc + Ix, R0.Y + 8.f * Sc, Small, Nk);
			// (the list of 2026-12-05, PR 2: "they should show that they're in the quickbar in the anvil menu": the copy on the bar)
			const int32 Bar24 = Cb->GetCraftBarSlot24(P[2]);
			// (the list of 2026-12-09, PR 1: a weapon with a slash on it is kept until the slash comes off)
			const FString Slash26 = Cb->GetCraftSlash26(P[2]);
			FString Tag = bDrawn ? FString(TEXT("IN YOUR HANDS")) : Bar24 >= 0 ? FString::Printf(TEXT("ON THE QUICK BAR (slot %s)"), *URDCombatComponent::SlotLabel(Bar24))
				: !Slash26.IsEmpty() ? FString(TEXT("SLASH ON: TAKE IT OFF FIRST")) : FString(TEXT("BREAK DOWN"));
			// (the third list: how many of it she has)
			if (Gen->bInventoryTabs) Tag += FString::Printf(TEXT("   x %d"), BreakdownCount(P[2]));
			UI.TextSize(Tag, Tw, Th, Small, Sc, ERDType::Label);
			UI.Text(Tag, bDrawn || Bar24 >= 0 || !Slash26.IsEmpty() ? Dim : Gold, R1.X - 12.f * Sc - Tw, R0.Y + 10.f * Sc, Small, Sc, ERDType::Label);
			Y += Rh;
			continue;
		}
		if (P[0] == TEXT("recipe")) { const FString G = P.Num() >= 5 ? P[4] : FString(TEXT("5other")); if (G != RecipeGroup) GroupHead(G); }
		const bool bOn = I == Cur, bCan = P[2] == TEXT("1");
		const FVector2D R0(Lx, Y), R1(Lx + Lw, Y + Rh - 4.f * Sc);
		if (bOn)
		{
			const FRDUIArt* Pl = UI.Find(TEXT("button"));
			if (bPlate) UI.Nine(TEXT("button"), R0 - FVector2D(4.f * Sc), R1 + FVector2D(4.f * Sc), (Rh + 4.f * Sc) / FMath::Max((float)Pl->Texture->GetSizeY(), 1.f), FLinearColor(1.25f, 1.05f, 0.7f));
			else Box(R0, R1, FLinearColor(0.36f, 0.27f, 0.10f, 0.95f));
			Frame(R0, R1, Gold, 2.f * Sc);
		}
		float Ix = 0.f;
		const FName Ic = ItemIcon(FName(*P[1]));
		if (UI.Has(Ic)) { Ix = Rh; UI.Fit(Ic, FVector2D(R0.X + 8.f * Sc, R0.Y - 2.f * Sc), FVector2D(R0.X + 4.f * Sc + Rh, R1.Y + 2.f * Sc)); }
		UI.Text(P[1], bOn ? FLinearColor::White : FLinearColor(0.86f, 0.84f, 0.78f), R0.X + 12.f * Sc + Ix, R0.Y + 8.f * Sc, Small, Sc * 1.15f);
		const FString Tag = bCan ? TEXT("CAN MAKE") : FString::Printf(TEXT("x %d"), Cb->GetItemCount(FName(*P[1])));
		UI.TextSize(Tag, Tw, Th, Small, Sc, ERDType::Label);
		UI.Text(Tag, bCan ? Have : Dim, R1.X - 12.f * Sc - Tw, R0.Y + 10.f * Sc, Small, Sc, ERDType::Label);
		Y += Rh;
	}
	// ---- the chosen recipe
	const float Rx = A.X + W * 0.42f + Pd, Rw = W * 0.58f - Pd * 2.f;
	float Ry = A.Y + 80.f * Sc;
	Box(FVector2D(Rx - Pd * 0.5f, Ry), FVector2D(Rx - Pd * 0.5f + 1.f, B.Y - 110.f * Sc), FLinearColor(0.75f, 0.65f, 0.45f, 0.4f));
	if (Lines.Num() > Fit)
		UI.Text(FString::Printf(TEXT("%d more above,  %d more below"), First, Lines.Num() - First - Fit), Dim, Lx + 12.f * Sc, Y + 6.f * Sc, Small, Sc * 0.95f);
	if (Parsed.IsValidIndex(Cur) && Parsed[Cur].Num() >= 7 && Parsed[Cur][0] == TEXT("mend"))
	{
		// (the list of 2026-11-10: a worn thing to mend: its durability, what mending it takes against what she has)
		const TArray<FString>& P = Parsed[Cur];
		const FName Ic = P[2].StartsWith(TEXT("w")) ? WeaponIcon(FCString::Atoi(*P[2].Mid(1))) : ItemIcon(FName(*P[2].Mid(1)));
		const float Sz = 104.f * Sc;
		if (UI.Has(Ic)) { UI.Fit(TEXT("slot"), FVector2D(Rx, Ry), FVector2D(Rx + Sz, Ry + Sz)); UI.Fit(Ic, FVector2D(Rx + 16.f * Sc, Ry + 14.f * Sc), FVector2D(Rx + Sz - 16.f * Sc, Ry + Sz - 14.f * Sc)); }
		UI.Text(P[1].ToUpper(), FLinearColor::White, Rx + (UI.Has(Ic) ? Sz + 16.f * Sc : 0.f), Ry + Sz * 0.5f - 16.f * Sc, Medium, Sc * 1.05f, ERDType::Title);
		Ry += Sz + 12.f * Sc;
		UI.Text(FString::Printf(TEXT("Durability %s of %s: mended to full for half of what it breaks down into"), *P[5], *P[6]), RDInk, Rx, Ry, Small, Sc * 1.05f); Ry += 30.f * Sc;
		UI.Text(TEXT("IT TAKES"), Dim, Rx, Ry, Small, Sc, ERDType::Label); Ry += 24.f * Sc;
		TArray<FString> Parts; P[4].ParseIntoArray(Parts, TEXT(";"));
		const float Cw = Rw * 0.5f;
		for (int32 K = 0; K < Parts.Num(); ++K)
		{
			TArray<FString> Q; Parts[K].ParseIntoArray(Q, TEXT(":"), false);
			if (Q.Num() < 3) continue;
			const int32 Hv = FCString::Atoi(*Q[1]), Nd = FCString::Atoi(*Q[2]);
			const float Px = Rx + (K % 2) * Cw, Py = Ry + (K / 2) * 27.f * Sc;
			UI.Text(Q[0], FLinearColor(0.86f, 0.84f, 0.78f), Px, Py, Small, Sc);
			const FString N = FString::Printf(TEXT("%d / %d"), Hv, Nd);
			UI.TextSize(N, Tw, Th, Small, Sc, ERDType::Label);
			UI.Text(N, Hv >= Nd ? Have : Lack, Px + Cw - 16.f * Sc - Tw, Py + 1.f * Sc, Small, Sc, ERDType::Label);
		}
		Ry += ((Parts.Num() + 1) / 2) * 27.f * Sc + 14.f * Sc;
		UI.Text(P[3] == TEXT("1") ? (bPad ? TEXT("A  mend it") : TEXT("Enter  mend it")) : TEXT("You lack some of what it takes: breaking things down gives materials"),
		        P[3] == TEXT("1") ? Gold : Dim, Rx, Ry, Small, Sc * 1.05f);
	}
	else if (Parsed.IsValidIndex(Cur) && Parsed[Cur].Num() >= 5 && Parsed[Cur][0] == TEXT("breakdown"))
	{
		// (level 5: a weapon to break down: what it gives, against what she carries)
		const TArray<FString>& P = Parsed[Cur];
		const FName Ic = P[2].StartsWith(TEXT("w")) ? WeaponIcon(FCString::Atoi(*P[2].Mid(1))) : ItemIcon(FName(*P[2].Mid(1)));
		if (UI.Has(Ic))
		{
			const float Sz = 104.f * Sc;
			UI.Fit(TEXT("slot"), FVector2D(Rx, Ry), FVector2D(Rx + Sz, Ry + Sz));
			UI.Fit(Ic, FVector2D(Rx + 16.f * Sc, Ry + 14.f * Sc), FVector2D(Rx + Sz - 16.f * Sc, Ry + Sz - 14.f * Sc));
			float Nw, Nh, Nk = Sc * 1.1f;
			UI.TextSize(P[1].ToUpper(), Nw, Nh, Medium, Nk, ERDType::Title);
			if (Nw > Rw - Sz - 20.f * Sc) Nk *= FMath::Max((Rw - Sz - 20.f * Sc) / Nw, 0.55f);
			UI.Text(P[1].ToUpper(), FLinearColor::White, Rx + Sz + 16.f * Sc, Ry + Sz * 0.5f - 16.f * Sc, Medium, Nk, ERDType::Title);
			Ry += Sz + 12.f * Sc;
		}
		else { UI.Text(P[1].ToUpper(), FLinearColor::White, Rx, Ry, Medium, Sc * 1.1f, ERDType::Title); Ry += 40.f * Sc; }
		if (Gen->bInventoryTabs)
		{
			// (the third list: how many of it are left to break down)
			const int32 Left = BreakdownCount(P[2]);
			UI.Text(FString::Printf(TEXT("You have %d of it%s"), Left, Left > 1 ? TEXT(": one is broken down at a time") : TEXT("")), RDInk, Rx, Ry, Small, Sc * 1.05f); Ry += 30.f * Sc;
		}
		UI.Text(TEXT("IT BREAKS DOWN INTO"), Dim, Rx, Ry, Small, Sc, ERDType::Label); Ry += 24.f * Sc;
		TArray<FString> Gives; P[4].ParseIntoArray(Gives, TEXT(";"));
		for (const FString& G : Gives)
		{
			FString Nm, Ct;
			if (!G.Split(TEXT(":"), &Nm, &Ct)) continue;
			UI.Text(FString::Printf(TEXT("%s  x %s"), *Nm, *Ct), FLinearColor(0.86f, 0.84f, 0.78f), Rx, Ry, Small, Sc);
			const FString Hv = FString::Printf(TEXT("you have %d"), Cb->GetItemCount(FName(*Nm)));
			UI.TextSize(Hv, Tw, Th, Small, Sc * 0.95f);
			UI.Text(Hv, Dim, Rx + Rw - 16.f * Sc - Tw, Ry + 1.f * Sc, Small, Sc * 0.95f);
			Ry += 27.f * Sc;
		}
		Ry += 12.f * Sc;
		const bool bDrawn = P[3] == TEXT("1");
		// (the list of 2026-12-05, PR 2: the copy on the quick bar is not broken down: take it off the bar first)
		const int32 Bar24 = Cb->GetCraftBarSlot24(P[2]), BarAny24 = Cb->GetCraftBarSlotAny24(P[2]);
		const bool bBar24 = !bDrawn && Bar24 >= 0;
		const FString Slash26 = Cb->GetCraftSlash26(P[2]);          // (the list of 2026-12-09, PR 1)
		const bool bSlash26 = !bDrawn && !bBar24 && !Slash26.IsEmpty();
		UI.Text(bDrawn ? FString(TEXT("It is in your hands: draw another weapon first"))
		        : bBar24 ? FString::Printf(TEXT("It is on the quick bar (slot %s): take it off the bar first (%s in the inventory)"), *URDCombatComponent::SlotLabel(Bar24), bPad ? RDQuickOffPad27() : TEXT("Delete or Backspace"))
		        : bSlash26 ? FString::Printf(TEXT("The %s is on it: take the slash off first (%s on it in the inventory)"), *Slash26.ToLower(), bPad ? TEXT("X") : TEXT("T"))
		        : FString(bPad ? TEXT("A  break it down (it is gone)") : TEXT("Enter  break it down (it is gone)")),
		        bDrawn || bBar24 || bSlash26 ? Dim : Gold, Rx, Ry, Small, Sc * 1.05f);
		if (!bDrawn && !bBar24 && BarAny24 >= 0)
		{
			// (a stack with spares: the spares break down, the last one is the bar's)
			Ry += 28.f * Sc;
			UI.Text(FString::Printf(TEXT("The last one stays: it is on the quick bar (slot %s)"), *URDCombatComponent::SlotLabel(BarAny24)), Dim, Rx, Ry, Small, Sc * 1.05f);
		}
		// (the list of 2026-11-10: the whole stack with the button held)
		if (!bDrawn && !bBar24 && Gen->bInventoryTabs && BreakdownCount(P[2]) > 1)
			UI.Text(bPad ? TEXT("Hold A  break down every one") : TEXT("Hold Enter  break down every one"), Gold, Rx, Ry + 28.f * Sc, Small, Sc * 1.05f);
	}
	else if (Parsed.IsValidIndex(Cur) && Parsed[Cur].Num() >= 3)
	{
		const TArray<FString>& P = Parsed[Cur];
		const FName Item(*P[1]);
		const FName Ic = ItemIcon(Item);
		if (UI.Has(Ic))
		{
			const float Sz = 104.f * Sc;
			UI.Fit(TEXT("slot"), FVector2D(Rx, Ry), FVector2D(Rx + Sz, Ry + Sz));
			UI.Fit(Ic, FVector2D(Rx + 16.f * Sc, Ry + 14.f * Sc), FVector2D(Rx + Sz - 16.f * Sc, Ry + Sz - 14.f * Sc));
			UI.Text(P[1].ToUpper(), FLinearColor::White, Rx + Sz + 16.f * Sc, Ry + Sz * 0.5f - 16.f * Sc, Medium, Sc * 1.15f, ERDType::Title);
			Ry += Sz + 12.f * Sc;
		}
		else { UI.Text(P[1].ToUpper(), FLinearColor::White, Rx, Ry, Medium, Sc * 1.15f, ERDType::Title); Ry += 40.f * Sc; }
		const int32 Ix = Gen->FindItem(Item);
		// (what it is: a repair item's mending, anything else the inventory's own words, wrapped at the column (the list of
		// 2026-11-16's fifth phase: every recipe had read "Mends ...", level 5's when its recipes were all repair items))
		if (Ix >= 0)
		{
			// (wrapped once for each recipe and width, not every frame, and kept to four lines (PR #81's review): a scroll's words
			// ran on past the parts)
			const FString Key = FString::Printf(TEXT("%s|%.0f|%.3f"), *Item.ToString(), Rw, Sc);
			if (Key != CraftWhatKey)
			{
				CraftWhatKey = Key; CraftWhatLines.Reset();
				const FRDItemDef& It = Gen->Items[Ix];
				const FString OnlyW16 = It.ArmourType.ToLower();
				const bool bOnly = OnlyW16 == TEXT("light") || OnlyW16 == TEXT("medium") || OnlyW16 == TEXT("heavy");          // (the caves' patch and chitin (PR #117's review))
				const FString What = It.Kind == ERDItemKind::Repair ? (bOnly ? FString::Printf(TEXT("Mends %.0f%% of a set of %s armour's durability"), It.Amount * 100.f, *OnlyW16)
				                                                           : FString::Printf(TEXT("Mends %.0f%% of a set of armour's or a found weapon's durability"), It.Amount * 100.f)) : DescribeItem(It);
				TArray<FString> Words; What.ParseIntoArray(Words, TEXT(" "));
				FString Ln;
				for (const FString& Wd : Words)
				{
					const FString Try = Ln.IsEmpty() ? Wd : Ln + TEXT(" ") + Wd;
					UI.TextSize(Try, Tw, Th, Small, Sc * 1.05f);
					if (Tw > Rw && !Ln.IsEmpty()) { CraftWhatLines.Add(Ln); Ln = Wd; }
					else Ln = Try;
				}
				if (!Ln.IsEmpty()) CraftWhatLines.Add(Ln);
				if (CraftWhatLines.Num() > 4) { CraftWhatLines.SetNum(4); CraftWhatLines[3] += TEXT(" ..."); }
			}
			for (int32 K = 0; K < CraftWhatLines.Num(); ++K)
			{
				UI.TextSize(CraftWhatLines[K], Tw, Th, Small, Sc * 1.05f);
				UI.Text(CraftWhatLines[K], RDInk, Rx, Ry, Small, Sc * 1.05f);
				Ry += K + 1 < CraftWhatLines.Num() ? Th + 4.f * Sc : 30.f * Sc;
			}
		}
		UI.Text(TEXT("IT TAKES"), Dim, Rx, Ry, Small, Sc, ERDType::Label); Ry += 24.f * Sc;
		TArray<FString> Parts; if (P.Num() >= 4) P[3].ParseIntoArray(Parts, TEXT(";"));
		// (two columns of parts: label, what she has / what it takes, green when she has enough)
		const float Cw = Rw * 0.5f;
		for (int32 K = 0; K < Parts.Num(); ++K)
		{
			TArray<FString> Q; Parts[K].ParseIntoArray(Q, TEXT(":"), false);
			if (Q.Num() < 3) continue;
			const int32 Hv = FCString::Atoi(*Q[1]), Nd = FCString::Atoi(*Q[2]);
			const float Px = Rx + (K % 2) * Cw, Py = Ry + (K / 2) * 27.f * Sc;
			UI.Text(Q[0], FLinearColor(0.86f, 0.84f, 0.78f), Px, Py, Small, Sc * 1.0f);
			const FString N = FString::Printf(TEXT("%d / %d"), Hv, Nd);
			UI.TextSize(N, Tw, Th, Small, Sc, ERDType::Label);
			UI.Text(N, Hv >= Nd ? Have : Lack, Px + Cw - 16.f * Sc - Tw, Py + 1.f * Sc, Small, Sc, ERDType::Label);
		}
		Ry += ((Parts.Num() + 1) / 2) * 27.f * Sc + 14.f * Sc;
		UI.Text(P[2] == TEXT("1") ? (bPad ? TEXT("A  make it") : TEXT("Enter  make it")) : TEXT("You lack some of what it takes: the containers hold materials"),
		        P[2] == TEXT("1") ? Gold : Dim, Rx, Ry, Small, Sc * 1.05f);
	}
	const float Fy = B.Y - 92.f * Sc;
	if (bDivider) UI.Fit(TEXT("divider"), FVector2D(A.X + Pd, Fy - 20.f * Sc), FVector2D(B.X - Pd, Fy + 20.f * Sc));
	if (Cb->MessageTime > -50.f && !Cb->Message.IsEmpty()) UI.Text(Cb->Message, FLinearColor(1.f, 0.93f, 0.75f), A.X + Pd + Tin, Fy + 14.f * Sc, Small, Sc * 1.15f);
	const FString Keys = bPad ? TEXT("D-pad / left stick  select      A  make, mend, break down (held: the whole stack)      B or X  close")
	                          : TEXT("W S / arrows / wheel  select      Enter or E  make, mend, break down (held: the whole stack)      F, Backspace or Tab  close");
	UI.Text(Keys, Dim, A.X + Pd + Tin, Fy + 50.f * Sc, Small, Sc * 1.05f);
}

// ------------------------------------------------------------------------------------------------ level 5: the bar, the menu
void ARDHUD::DrawHotbar(float Sc)
{
	URDCombatComponent* Cb = Gen->GetPlayerCombat();
	if (!Cb || Cb->IsInventoryOpen() || Cb->IsCraftingOpen()) return;
	UFont* Small = GEngine->GetSmallFont();
	// (the third list: the ten quick slots, empty ones too, each drawing what she put there)
	const bool bQuick = Gen->bQuickSlots;
	// (a spell cast alongside the drawn weapon takes no quick slot: it stands after the ten, its key E, its cooldown and mana
	// shown as before (the PR review's find: the Warlock's fire had gone from the bar))
	TArray<int32> Along;
	if (bQuick) for (int32 I = 0; I < Gen->Weapons.Num(); ++I) if (Gen->Weapons[I].bAlongside) Along.Add(I);
	// (the quick bar: ten of its slots in sight, scrolled so the chosen one is among them (the user's of 2026-10-29: past the
	// tenth the D-pad goes on and the pictures follow it); how many more each way at its ends)
	const TArray<FName> Qs = bQuick ? Cb->GetQuickSlots() : TArray<FName>();
	const int32 QFirst = bQuick ? FMath::Clamp(Cb->GetQuickFirst(), 0, FMath::Max(0, Qs.Num() - 10)) : 0;
	const int32 N = bQuick ? 10 + Along.Num() : FMath::Min(Gen->Weapons.Num(), 10);
	if (N <= 0) return;
	const float S = 64.f * Sc, Gp = 8.f * Sc, W = N * S + (N - 1) * Gp;
	const float X0 = (Canvas->ClipX - W) * 0.5f, Y0 = Canvas->ClipY - S - 26.f * Sc;
	const bool bSlot = UI.Has(TEXT("slot"));
	float Tw, Th;
	if (bQuick && Qs.Num() > 10)
	{
		const int32 Before = QFirst, After = Qs.Num() - QFirst - 10;
		const FLinearColor Mc(1.f, 0.82f, 0.35f);
		if (Before > 0) { const FString T = FString::Printf(TEXT("< %d"), Before); UI.TextSize(T, Tw, Th, Small, Sc * 1.2f, ERDType::Title); UI.Text(T, Mc, X0 - Tw - 10.f * Sc, Y0 + (S - Th) * 0.5f, Small, Sc * 1.2f, ERDType::Title); }
		if (After > 0) { const FString T = FString::Printf(TEXT("%d >"), After); UI.TextSize(T, Tw, Th, Small, Sc * 1.2f, ERDType::Title); UI.Text(T, Mc, X0 + W + 10.f * Sc, Y0 + (S - Th) * 0.5f, Small, Sc * 1.2f, ERDType::Title); }          // (after the whole bar: the alongside slots too)
	}
	for (int32 Si = 0; Si < N; ++Si)
	{
		const int32 Q = bQuick && Si < 10 ? QFirst + Si : -1;          // (the bar's slot drawn here)
		const int32 I = bQuick ? (Si < 10 ? Cb->WeaponOfSlot(Q) : Along[Si - 10]) : Si;
		const FName QAb = Q >= 0 && Qs.IsValidIndex(Q) && URDCombatComponent::IsAbility(Qs[Q]) ? Qs[Q] : NAME_None;
		if (!QAb.IsNone())
		{
			// (an ability on the bar: its picture, lit while made ready)
			const FVector2D A(X0 + Si * (S + Gp), Y0), B = A + FVector2D(S);
			const bool bOn = Cb->GetReadyAbility() == QAb;
			if (bSlot) { const FRDUIArt* Sa = UI.Find(TEXT("slot")); UI.Nine(TEXT("slot"), A, B, 12.f * Sc / FMath::Max((float)Sa->Border.X * Sa->Texture->GetSizeX(), 1.f), bOn ? FLinearColor(1.15f, 1.05f, 0.85f) : FLinearColor(0.62f, 0.62f, 0.62f)); }
			else Box(A, B, FLinearColor(0.06f, 0.06f, 0.08f, 0.85f));
			const FString Nm = QAb.ToString().Mid(1);
			const FName Ic(*(TEXT("ability_") + Nm.ToLower()));
			const FLinearColor Tint = bOn ? FLinearColor::White : FLinearColor(0.75f, 0.75f, 0.75f);
			if (UI.Has(Ic)) UI.Fit(Ic, A + FVector2D(8.f * Sc), B - FVector2D(8.f * Sc), Tint);
			else { UI.TextSize(Nm.Left(2).ToUpper(), Tw, Th, Small, Sc * 1.4f, ERDType::Title); UI.Text(Nm.Left(2).ToUpper(), Tint, (A.X + B.X - Tw) * 0.5f, (A.Y + B.Y - Th) * 0.5f, Small, Sc * 1.4f, ERDType::Title); }
			// (the sixth phase's: its cooldown as a weapon's, a green frame while it is on her)
			const FName SecN(*Nm);
			if (Gen->FindSecondary(SecN))
			{
				const float Cd = Cb->GetSecondaryCooldownLeft(SecN), Full = Cb->SecondaryValue(SecN, 3);
				if (Cd > 0.f && Full > 0.f)
				{
					Box(A, FVector2D(B.X, A.Y + (B.Y - A.Y) * FMath::Clamp(Cd / Full, 0.f, 1.f)), FLinearColor(0.f, 0.f, 0.f, 0.62f));
					const FString T = FString::Printf(TEXT("%.0f"), FMath::CeilToFloat(Cd));
					UI.TextSize(T, Tw, Th, Small, Sc * 1.3f, ERDType::Title);
					UI.Text(T, FLinearColor(1.f, 0.9f, 0.6f), (A.X + B.X - Tw) * 0.5f, (A.Y + B.Y - Th) * 0.5f, Small, Sc * 1.3f, ERDType::Title);
				}
				if (Cb->IsSecondaryOn(SecN)) Frame(A + FVector2D(3.f), B - FVector2D(3.f), FLinearColor(0.5f, 1.f, 0.55f, 0.95f), 2.f * Sc);
			}
			if (bOn) Frame(A + FVector2D(1.f), B - FVector2D(1.f), FLinearColor(0.55f, 0.85f, 1.f, 0.95f), 2.5f * Sc);
			UI.Text(URDCombatComponent::SlotLabel(Q), Q < 10 ? FLinearColor(1.f, 0.82f, 0.35f) : FLinearColor(0.6f, 0.55f, 0.4f), A.X + 5.f * Sc, A.Y + 2.f * Sc, Small, Sc * 0.95f, ERDType::Title);
			continue;
		}
		// (the list of 2026-11-10: an item on the bar: its picture, how many she has (dim at none), a frame while it is in her hand)
		const FName QIt = Q >= 0 && Qs.IsValidIndex(Q) && URDCombatComponent::IsQuickItem(Qs[Q]) ? URDCombatComponent::QuickItemOf(Qs[Q]) : NAME_None;
		if (!QIt.IsNone())
		{
			const FVector2D A(X0 + Si * (S + Gp), Y0), B = A + FVector2D(S);
			const int32 Cnt = Cb->GetItemCount(QIt);
			const bool bReady = Cb->GetReadyAbility() == Qs[Q];
			// (the list of 2026-12-01: a set of armour on the bar is held while she wears it, and shows no count (she carries one))
			const bool bHeld = (Cb->IsTorchHeld() && Cb->GetTorchItem() == QIt) || Cb->GetWornShield() == QIt || Cb->GetWornArmour() == QIt;
			const int32 QIx = Gen->FindItem(QIt);
			const bool bArmourQ = QIx >= 0 && Gen->Items[QIx].Kind == ERDItemKind::Armour;
			if (bSlot) { const FRDUIArt* Sa = UI.Find(TEXT("slot")); UI.Nine(TEXT("slot"), A, B, 12.f * Sc / FMath::Max((float)Sa->Border.X * Sa->Texture->GetSizeX(), 1.f), bReady || bHeld ? FLinearColor(1.15f, 1.05f, 0.85f) : FLinearColor(0.62f, 0.62f, 0.62f)); }
			else Box(A, B, FLinearColor(0.06f, 0.06f, 0.08f, 0.85f));
			const FName Ic = ItemIcon(QIt);
			const FLinearColor Tint = Cnt <= 0 ? FLinearColor(0.35f, 0.35f, 0.35f) : (bReady || bHeld ? FLinearColor::White : FLinearColor(0.8f, 0.8f, 0.8f));
			if (UI.Has(Ic)) UI.Fit(Ic, A + FVector2D(8.f * Sc), B - FVector2D(8.f * Sc), Tint);
			else
			{
				TArray<FString> Ws; QIt.ToString().ParseIntoArray(Ws, TEXT(" "));
				FString Ab; for (const FString& Wd : Ws) if (Wd.Len() > 0 && Ab.Len() < 3) Ab += Wd.Left(1).ToUpper();
				UI.TextSize(Ab, Tw, Th, Small, Sc * 1.4f, ERDType::Title);
				UI.Text(Ab, Tint, (A.X + B.X - Tw) * 0.5f, (A.Y + B.Y - Th) * 0.5f, Small, Sc * 1.4f, ERDType::Title);
			}
			if (!bArmourQ || Cnt <= 0)
			{
				const FString Ct = FString::Printf(TEXT("%d"), Cnt);
				UI.TextSize(Ct, Tw, Th, Small, Sc * 0.9f);
				UI.Text(Ct, Cnt <= 0 ? FLinearColor(1.f, 0.4f, 0.35f) : FLinearColor(0.95f, 0.92f, 0.8f), B.X - Tw - 5.f * Sc, B.Y - Th - 2.f * Sc, Small, Sc * 0.9f);
			}
			if (bHeld) Frame(A + FVector2D(3.f), B - FVector2D(3.f), FLinearColor(1.f, 0.6f, 0.25f, 0.95f), 2.f * Sc);
			if (bReady) Frame(A + FVector2D(1.f), B - FVector2D(1.f), FLinearColor(0.55f, 0.85f, 1.f, 0.95f), 2.5f * Sc);
			UI.Text(URDCombatComponent::SlotLabel(Q), Q < 10 ? FLinearColor(1.f, 0.82f, 0.35f) : FLinearColor(0.6f, 0.55f, 0.4f), A.X + 5.f * Sc, A.Y + 2.f * Sc, Small, Sc * 0.95f, ERDType::Title);
			continue;
		}
		if (!Gen->Weapons.IsValidIndex(I))
		{
			// (an empty quick slot: dim, its number)
			const FVector2D A(X0 + Si * (S + Gp), Y0), B = A + FVector2D(S);
			if (bSlot) { const FRDUIArt* Sa = UI.Find(TEXT("slot")); UI.Nine(TEXT("slot"), A, B, 12.f * Sc / FMath::Max((float)Sa->Border.X * Sa->Texture->GetSizeX(), 1.f), FLinearColor(0.35f, 0.35f, 0.35f)); }
			else Box(A, B, FLinearColor(0.04f, 0.04f, 0.05f, 0.6f));
			UI.Text(bQuick ? URDCombatComponent::SlotLabel(Q) : FString::Printf(TEXT("%d"), (Si + 1) % 10), FLinearColor(0.6f, 0.55f, 0.4f), A.X + 5.f * Sc, A.Y + 2.f * Sc, Small, Sc * 0.95f, ERDType::Title);
			continue;
		}
		const FRDWeaponDef& Wp = Gen->Weapons[I];
		const bool bOn = Wp.bAlongside ? Cb->GetAttackIndex() == I : I == Cb->GetWeaponIndex() && Cb->GetReadyAbility().IsNone();
		const bool bChosen24 = Q >= 0 && Q == Cb->GetQuickChosen24();          // (the list of 2026-12-05: the D-pad's choice, not yet drawn)
		const FVector2D A(X0 + Si * (S + Gp), Y0), B = A + FVector2D(S);
		const float Cd = Cb->GetCooldownLeft(I);
		const bool bNoMana = Wp.ManaCost > 0.f && Cb->GetMana() < Wp.ManaCost;
		if (bSlot)
		{
			const FRDUIArt* Sa = UI.Find(TEXT("slot"));
			UI.Nine(TEXT("slot"), A, B, 12.f * Sc / FMath::Max((float)Sa->Border.X * Sa->Texture->GetSizeX(), 1.f), bOn ? FLinearColor(1.15f, 1.05f, 0.85f) : FLinearColor(0.62f, 0.62f, 0.62f));
		}
		else Box(A, B, FLinearColor(0.06f, 0.06f, 0.08f, 0.85f));
		const FName Ic = WeaponIcon(I);
		const FLinearColor Tint = bNoMana ? FLinearColor(1.f, 0.45f, 0.4f) : (bOn ? FLinearColor::White : FLinearColor(0.75f, 0.75f, 0.75f));
		if (UI.Has(Ic)) UI.Fit(Ic, A + FVector2D(8.f * Sc), B - FVector2D(8.f * Sc), Tint);
		else
		{
			// (no picture: the first letters of its name)
			TArray<FString> Ws; Wp.Shown().ParseIntoArray(Ws, TEXT(" "));
			FString Ab; for (const FString& Wd : Ws) if (Wd.Len() > 0 && Ab.Len() < 3) Ab += Wd.Left(1).ToUpper();
			UI.TextSize(Ab, Tw, Th, Small, Sc * 1.4f, ERDType::Title);
			UI.Text(Ab, Tint, (A.X + B.X - Tw) * 0.5f, (A.Y + B.Y - Th) * 0.5f, Small, Sc * 1.4f, ERDType::Title);
		}
		// (a cooldown: the slot darkened from the top by the share still to wait, and the seconds)
		if (Cd > 0.f && Wp.Cooldown > 0.f)
		{
			const float F = FMath::Clamp(Cd / Wp.Cooldown, 0.f, 1.f);
			Box(A, FVector2D(B.X, A.Y + (B.Y - A.Y) * F), FLinearColor(0.f, 0.f, 0.f, 0.62f));
			const FString T = FString::Printf(TEXT("%.0f"), FMath::CeilToFloat(Cd));
			UI.TextSize(T, Tw, Th, Small, Sc * 1.3f, ERDType::Title);
			UI.Text(T, FLinearColor(1.f, 0.9f, 0.6f), (A.X + B.X - Tw) * 0.5f, (A.Y + B.Y - Th) * 0.5f, Small, Sc * 1.3f, ERDType::Title);
		}
		if (bOn) Frame(A + FVector2D(1.f), B - FVector2D(1.f), FLinearColor(1.f, 0.82f, 0.35f, 0.95f), 2.5f * Sc);
		if (bChosen24)
		{
			// (a blue frame and a mark over the slot: chosen, the attack button draws it; the gold frame stays on the one in her hands)
			Frame(A - FVector2D(3.f * Sc), B + FVector2D(3.f * Sc), FLinearColor(0.55f, 0.85f, 1.f, 0.95f), 3.f * Sc);
			Box(FVector2D((A.X + B.X) * 0.5f - 7.f * Sc, A.Y - 12.f * Sc), FVector2D((A.X + B.X) * 0.5f + 7.f * Sc, A.Y - 6.f * Sc), FLinearColor(0.55f, 0.85f, 1.f, 0.95f));
		}
		const FString Key = Wp.bAlongside ? FString(TEXT("E")) : bQuick ? URDCombatComponent::SlotLabel(Q) : FString::Printf(TEXT("%d"), (Si + 1) % 10);
		UI.Text(Key, bQuick && Q >= 10 ? FLinearColor(0.6f, 0.55f, 0.4f) : FLinearColor(1.f, 0.82f, 0.35f), A.X + 5.f * Sc, A.Y + 2.f * Sc, Small, Sc * 0.95f, ERDType::Title);
		// (the third list: a weapon with a slash on it: a band of the slash's colour along the slot's foot)
		if (const FRDSlashDef* Sl = Cb->SlashOf(I)) Box(FVector2D(A.X + 6.f * Sc, B.Y - 7.f * Sc), FVector2D(B.X - 6.f * Sc, B.Y - 3.f * Sc), FLinearColor(Sl->Color.R, Sl->Color.G, Sl->Color.B, 0.95f));
		// (the list of 2026-11-10: a found weapon's durability left, a red bar over the foot on a dark track)
		if (Wp.Durability > 0.f)
		{
			const float F = FMath::Clamp(Cb->GetWeaponWear(I) / Wp.Durability, 0.f, 1.f);
			const float Bx0 = A.X + 6.f * Sc, Bx1 = B.X - 6.f * Sc, By0 = B.Y - 12.f * Sc, By1 = B.Y - 8.f * Sc;
			Box(FVector2D(Bx0, By0), FVector2D(Bx1, By1), FLinearColor(0.08f, 0.02f, 0.02f, 0.85f));
			if (F > 0.f) Box(FVector2D(Bx0, By0), FVector2D(Bx0 + (Bx1 - Bx0) * F, By1), FLinearColor(0.85f, 0.08f, 0.06f, 0.95f));
		}
		if (Wp.ManaCost > 0.f)
		{
			const FString Mc = FString::Printf(TEXT("%.0f"), Wp.ManaCost);
			UI.TextSize(Mc, Tw, Th, Small, Sc * 0.85f);
			UI.Text(Mc, bNoMana ? FLinearColor(1.f, 0.4f, 0.35f) : FLinearColor(0.6f, 0.75f, 1.f), B.X - Tw - 5.f * Sc, B.Y - Th - 2.f * Sc, Small, Sc * 0.85f);
		}
	}
	// (the list of 2026-12-11, PR 3: the slot the right trigger is held on fills from its foot; full, it comes off the bar)
	if (const int32 Hq27 = bQuick ? Cb->GetQuickRtSlot27() : -1; Hq27 >= QFirst && Hq27 < QFirst + 10)
	{
		const float F27 = Cb->GetQuickRtHold27();
		const FVector2D A(X0 + (Hq27 - QFirst) * (S + Gp), Y0), B = A + FVector2D(S);
		Box(FVector2D(A.X, B.Y - (B.Y - A.Y) * F27), B, FLinearColor(0.95f, 0.3f, 0.22f, 0.5f));
		Frame(A - FVector2D(3.f * Sc), B + FVector2D(3.f * Sc), FLinearColor(0.95f, 0.35f, 0.25f, 0.95f), 3.f * Sc);
		const FString T = TEXT("HOLD RT  \u00B7  OFF THE BAR");
		UI.TextSize(T, Tw, Th, Small, Sc * 1.05f, ERDType::Label);
		UI.Text(T, FLinearColor(1.f, 0.55f, 0.45f), (Canvas->ClipX - Tw) * 0.5f, Y0 - 2.f * Th - 8.f * Sc, Small, Sc * 1.05f, ERDType::Label);
	}
	// (the one in her hands, by name over the bar; how many more the wheel reaches)
	// (the list of 2026-12-11, PR 3: on the pad, a slot chosen: the held right trigger takes it off the bar)
	const TCHAR* RtHint27 = bQuick && Cb->IsUsingGamepad() && RDQuickRT27() && Cb->GetQuickChosen24() >= 0 ? TEXT("  \u00B7  RT HELD: OFF THE BAR") : TEXT("");
	if (const int32 Ch24 = bQuick ? Cb->GetQuickChosen24() : -1; Ch24 >= 0 && Cb->WeaponOfSlot(Ch24) >= 0 && Cb->GetReadyAbility().IsNone())
	{
		// (the list of 2026-12-05, PR 2: a weapon chosen on the D-pad, not yet drawn)
		const FString T = FString::Printf(TEXT("%s CHOSEN  \u00B7  THE ATTACK BUTTON DRAWS IT%s"), *Gen->Weapons[Cb->WeaponOfSlot(Ch24)].Shown().ToUpper(), RtHint27);
		UI.TextSize(T, Tw, Th, Small, Sc * 1.05f, ERDType::Label);
		UI.Text(T, FLinearColor(0.6f, 0.88f, 1.f), (Canvas->ClipX - Tw) * 0.5f, Y0 - Th - 4.f * Sc, Small, Sc * 1.05f, ERDType::Label);
	}
	else if (!Cb->GetReadyAbility().IsNone())
	{
		// (an ability made ready on the D-pad)
		const FString T = FString::Printf(TEXT("%s READY  \u00B7  THE ATTACK BUTTON MAKES IT%s"), *Cb->GetReadyAbility().ToString().Mid(1).ToUpper(), RtHint27);
		UI.TextSize(T, Tw, Th, Small, Sc * 1.05f, ERDType::Label);
		UI.Text(T, FLinearColor(0.6f, 0.88f, 1.f), (Canvas->ClipX - Tw) * 0.5f, Y0 - Th - 4.f * Sc, Small, Sc * 1.05f, ERDType::Label);
	}
	else if (Gen->Weapons.IsValidIndex(Cb->GetWeaponIndex()))
	{
		FString T = Gen->Weapons[Cb->GetWeaponIndex()].Shown().ToUpper();
		// (the bar longer than ten: where the chosen one is on it)
		if (bQuick && Qs.Num() > 10) { const int32 C = Cb->GetQuickCursor(); if (C >= 0) T += FString::Printf(TEXT("    (slot %s of %d: the D-pad)"), *URDCombatComponent::SlotLabel(C), Qs.Num()); }
		else if (!bQuick && Gen->Weapons.Num() > 10) T += FString::Printf(TEXT("    (%d more: the wheel)"), Gen->Weapons.Num() - 10);
		UI.TextSize(T, Tw, Th, Small, Sc * 1.05f, ERDType::Label);
		UI.Text(T, RDInk, (Canvas->ClipX - Tw) * 0.5f, Y0 - Th - 4.f * Sc, Small, Sc * 1.05f, ERDType::Label);
	}
}

void ARDHUD::DrawMenu(float Sc)
{
	// (the pages are drawn by RDMenuDraw20.cpp, shared with the hero screen)
	RDMenuDraw20(this, Canvas, UI, Gen, Sc);
}

