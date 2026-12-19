// The user's list of 2026-12-17 (docs/improvements29.txt; its plan docs/improvements29_plan.md), PR 7: "there is a shimmer on some solid wood
// buildings, which disappears when the player gets close" (Brokenspire, E:\tmp\shimmer1.png; Vel Morrath, shimmer2.png), "the shimmer effect
// appears in any city where the building is lit on the inside, is dark on the outside, and the player is far enough away. this needs to be
// fixed like the thatched buildings were."
//   Read from the code: list 27's far rule (RDList27i.cpp, rd.ThatchFar27 1) keys on the building's style alone: RDL27iThatched asks
//   WallBld26 (a shell building of a style under Heaven's, not the castle or a city's hall) and B.Style == 2, the shell's "Town.Thatch_<part>"
//   pieces (RDTownPlan.cpp's TownPiece), not burned; nothing reads the walls' material. Timber (0), stone (1), the holy city's (4), the forge
//   city's (5) and the mage city's (6) buildings were left out because list 26 and 27's words named thatch and their tests pictured thatch
//   only. So inside every other building a light is unshadowed from 18 m (rd.TownLod's near rule casts only within 18 m, RDList16d.cpp, and
//   only the lights built to cast or the torches, rd.TorchShadow26; the candles, lamps and hearths of AddLight are built without) to the
//   45 m it is drawn: the light passes the walls' thin gaps between their planks and stones, and TSR smears the dots over the frames.
//   rd.Shimmer29 (1, the default): list 27's rule for every building lit inside, from TickTownLod16 after it:
//   - which buildings: 1 every shell style under Heaven's (timber, stone, thatch, holy, forge, mage) and the cities' halls (the cathedral,
//     the foundry, the spire), not burned, not the castle, not a closed building with its record (its inside is drawn only in its level);
//     2 Heaven's modern buildings too (not the skyscrapers or the research tower); 0 list 27's rule exactly (rd.ThatchFar27 over thatch);
//   - which lights: every light of rd.TownLod's gather inside such a building's rectangle (its walls' line, its storeys), not a street lamp
//     and not a forge light list 23 took from shadows (RDForgeTaken23);
//   - drawn as rd.TownLod draws them (45 m, fading from 35 m) while she can see in (the camera in it, a door of it open, a window of it
//     facing the camera); when she cannot, drawn only to rd.Shimmer29ShadowM (4500 cm, the default: the same 45 m, so nothing is cut; a
//     smaller value is the cheaper candidate: off beyond it when she cannot see in, as rd.LitWhenIn keeps a building dark she is not in);
//   - each casting its shadow as far as it is drawn (list 27's 1: 2 m to let go);
//   - a casting light through MegaLights with its own shadow (rd.Shimmer29Mega 0, the default); -1 follows rd.TorchMega26 (list 26's
//     rule: out of MegaLights), 1 the renderer's own light and shadow map, 2 MegaLights with virtual shadow maps.
//   While rd.Shimmer29 is on, rd.ThatchFar27 stands down (its lights given back) and this rule takes the thatched buildings too. What a light
//   was built with (its shadow, draw distance, MegaLights) is read at the gather and given back when the switch goes to 0, the section
//   changes, or rd.TownLod gathers again. The measure is 884 shimmer29 / shimmer29v at 22:00 from 20, 30 and 40 m: the light that leaks
//   through a lit building's walls (leak) and the bright specks the pan leaves (speck), each setting twice, with its frame rate (list 23's
//   sparkle_hf did not tell the fault from the fix). h29j: Brokenspire off leak 1.2, specks 0.71, 24.0 fps; Mega 0 0.3, 0.18, 24.6 fps;
//   out of MegaLights (Mega 1) 0.35, 0.20 at 19.7 fps. Vel Morrath off 10.3, 3.47, 22.0 fps; Mega 0 1.3, 0.07, 22.2 fps; Mega 1 2.6, 2.27
//   at 12.4 fps.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDTown.h"
#include "Components/PointLightComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList29f, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDShimmer29(TEXT("rd.Shimmer29"), 1,
		TEXT("The lights inside the town's buildings seen from far away: list 27's rule (rd.ThatchFar27 over the thatched buildings alone) (0); every building lit inside but Heaven's, its lights casting their shadows as far as they are drawn, through MegaLights as rd.Shimmer29Mega says (1, the default); Heaven's buildings too (2)"));
	TAutoConsoleVariable<float> CVarRDShimmer29ShadowM(TEXT("rd.Shimmer29ShadowM"), 4500.f,
		TEXT("rd.Shimmer29: how far (cm) from the camera a building's inside lights are drawn (and cast) while she cannot see in (no open door, no window toward the camera, the camera outside); 4500 (rd.TownLod's own draw distance) cuts none"));
	TAutoConsoleVariable<int32> CVarRDShimmer29Mega(TEXT("rd.Shimmer29Mega"), 0,
		TEXT("rd.Shimmer29: an inside light casting its shadow drawn as rd.TorchMega26 says (-1); through MegaLights with its own shadow (0, the default: measured the cheapest that fixes it); out of MegaLights (1); MegaLights with virtual shadow maps (2)"));
	const FName RDL29fTag(TEXT("RDShimmer29"));
	const FName RDL29fForgeTaken(TEXT("RDForgeTaken23"));
	constexpr float RDL29fStorey = 300.f;          // (TownShellBuilding's WH)
	constexpr float RDL29fHallTop = 8000.f;        // (a city's hall: its towers' lights, the cathedral's spires)
	constexpr float RDL29fLodDraw = 4500.f, RDL29fLodFade = 1000.f;          // (rd.TownLod's, RDList16d.cpp)
	constexpr float RDL29fCutFade = 300.f;

	bool RDL29fHall(uint8 Kind) { return Kind == TK_Cathedral || Kind == TK_Foundry || Kind == TK_Spire; }

	/** the buildings whose inside lights the rule takes (Mode 1: every style under Heaven's and the cities' halls; 2: Heaven's too) */
	bool RDL29fTakes(const ARDSection* S, int32 BI, int32 Mode)
	{
		if (!S || !S->TownBlds.IsValidIndex(BI) || BI == S->CastleBld) return false;
		const ARDSection::FTownBld& B = S->TownBlds[BI];
		if (B.State == 1 || B.Kind == TK_Castle || B.Kind == TK_Research || B.Kind == TK_SkyTower) return false;
		if (S->HasRecord17(BI)) return false;          // (Closed Structures: its inside lit only in its own level)
		if (B.Style >= 7 && !RDL29fHall(B.Kind)) return Mode >= 2;
		return true;
	}

	bool RDL29fIn(const ARDDungeonGenerator::FShimmerBld29& F, const FVector& P, float Grow)
	{
		const float Z = (float)(P.Z - F.C.Z);
		if (Z < -100.f || Z > F.Top + 150.f) return false;
		const FVector L = FRotator(0, -F.Yaw, 0).RotateVector(P - F.C);
		return FMath::Abs((float)L.X) <= F.Hx + Grow && FMath::Abs((float)L.Y) <= F.Hy + Grow;
	}

	int32 RDL29fMegaMode()
	{
		const int32 M = CVarRDShimmer29Mega.GetValueOnGameThread();
		if (M >= 0) return FMath::Clamp(M, 0, 2);
		static IConsoleVariable* TorchMega = IConsoleManager::Get().FindConsoleVariable(TEXT("rd.TorchMega26"));
		return TorchMega ? FMath::Clamp(TorchMega->GetInt(), 0, 2) : 1;
	}

	/** rd.TorchMega26's rule (RDList26c.cpp) for any light: casting, out of MegaLights (1) or with virtual shadow maps (2); casting none, in */
	void RDL29fMega(UPointLightComponent* L, bool bCasting, int32 Mega)
	{
		const bool bAllow = !(bCasting && Mega == 1);
		const EMegaLightsShadowMethod::Type Method = bCasting && Mega == 2 ? EMegaLightsShadowMethod::VirtualShadowMap : EMegaLightsShadowMethod::Default;
		if ((L->bAllowMegaLights != 0) != bAllow || L->MegaLightsShadowMethod != Method)
		{
			L->bAllowMegaLights = bAllow ? 1 : 0;
			L->MegaLightsShadowMethod = Method;
			L->MarkRenderStateDirty();
		}
	}
}

bool ARDDungeonGenerator::Shimmer29On() { return CVarRDShimmer29.GetValueOnGameThread() != 0; }

bool ARDDungeonGenerator::ShimmerOwns29(const UPointLightComponent* L)
{
	return L && L->ComponentHasTag(RDL29fTag);
}

bool ARDDungeonGenerator::ShimmerSeeIn29(const ARDSection* S, const FShimmerBld29& F, const FVector& Cam) const
{
	if (!S) return false;
	if (RDL29fIn(F, Cam, 100.f)) return true;          // (the camera in it, rd.InteriorHide's "inside")
	if (DoorLit25.Contains(F.BI)) return true;          // (a door of it open by her, RDList25i.cpp)
	if (TownInteriorsFor16.Get() != S || !TownInt16.IsValidIndex(F.BI)) return false;
	const FTownInterior16& I = TownInt16[F.BI];
	for (const int32 D : I.Doors) if (S->GetDoorOpenAlpha(D) > 0.001f || S->IsTargetOpen(true, D)) return true;
	// (a window of it toward the camera: rd.InteriorHide's window rule without its trace; seen from its outside)
	for (const int32 W : I.Windows)
		if (S->TownWindows16.IsValidIndex(W) && FVector::DotProduct(Cam - S->TownWindows16[W].At, S->TownWindows16[W].Out) > 0.f) return true;
	return false;
}

void ARDDungeonGenerator::Shimmer29(ARDSection* S, const FVector& Cam, bool bLodOn)
{
	const int32 Mode = FMath::Clamp(CVarRDShimmer29.GetValueOnGameThread(), 0, 2);
	const int32 Seen = TownLights16.Num() * 8 + (TownLodTorch26 & 7);
	const bool bRegather = S != ShimmerFor29.Get() || Seen != ShimmerSeen29 || Mode != ShimmerSet29;
	if (bRegather || Mode != ShimmerApplied29)
	{
		// ---- let go: each light given back what rd.TownLod (and the torch rule) would have it with; a thatched light rd.ThatchFar27 has taken
		// again keeps the shadow its rule set
		if (ShimmerApplied29 != 0)
			for (FShimmerLight29& T : ShimmerLights29)
			{
				UPointLightComponent* L = T.L.Get();
				if (!L) continue;
				L->ComponentTags.Remove(RDL29fTag);
				if (!RDThatchFarOwns27(L))
				{
					const bool bBack = bLodOn ? (T.bShadow0 && L->CastShadows) : T.bShadow0;
					if (L->CastShadows != bBack) L->SetCastShadows(bBack);
				}
				bool bDirty = false;
				const float Dr = bLodOn ? RDL29fLodDraw : T.Draw0, Fd = bLodOn ? RDL29fLodFade : T.Fade0;
				if (L->MaxDrawDistance != Dr || L->MaxDistanceFadeRange != Fd) { L->MaxDrawDistance = Dr; L->MaxDistanceFadeRange = Fd; bDirty = true; }
				T.bCut = false;
				if (T.bTorch) RDTorchMega26(L, L->CastShadows);
				else if ((L->bAllowMegaLights != 0) != T.bMega0 || (uint8)L->MegaLightsShadowMethod != T.Method0)
				{
					L->bAllowMegaLights = T.bMega0 ? 1 : 0;
					L->MegaLightsShadowMethod = (EMegaLightsShadowMethod::Type)T.Method0;
					bDirty = true;
				}
				if (bDirty) L->MarkRenderStateDirty();
			}
		ShimmerApplied29 = 0;
		ShimmerCasting29 = ShimmerCut29 = ShimmerOutMega29 = 0;
		if (bRegather) { ShimmerLights29.Reset(); ShimmerBlds29.Reset(); ShimmerFor29 = nullptr; ShimmerSeen29 = -1; ShimmerSet29 = 0; }
	}
	if (Mode == 0 || !S || S->IsBuilding()) return;
	if (bRegather)
	{
		// ---- gathered: every light of rd.TownLod's gather inside a taken building's rectangle (its own walls' line, its storeys)
		ShimmerFor29 = S; ShimmerSeen29 = Seen; ShimmerSet29 = Mode;
		TArray<FShimmerBld29> Fs;
		for (int32 BI = 0; BI < S->TownBlds.Num(); ++BI)
		{
			if (!RDL29fTakes(S, BI, Mode)) continue;
			FShimmerBld29 F; F.BI = BI; int32 Dk = 0;
			S->BldFrame26(BI, F.C, F.Yaw, F.Hx, F.Hy, Dk);
			const ARDSection::FTownBld& B = S->TownBlds[BI];
			F.Top = RDL29fHall(B.Kind) ? RDL29fHallTop : FMath::Max(1, B.Storeys) * RDL29fStorey;
			Fs.Add(F);
		}
		TMap<int32, int32> FiOf;          // (a building's place in ShimmerBlds29)
		int32 Torches = 0;
		for (const FTownLight16& Tl : TownLights16)
		{
			UPointLightComponent* L = Tl.L.Get();
			if (!L || Tl.bLamp || L->ComponentHasTag(RDL29fForgeTaken)) continue;
			const FVector P = L->GetComponentLocation();
			for (const FShimmerBld29& F : Fs)
			{
				if (!RDL29fIn(F, P, 0.f)) continue;
				int32* Fi = FiOf.Find(F.BI);
				if (!Fi) Fi = &FiOf.Add(F.BI, ShimmerBlds29.Add(F));
				++ShimmerBlds29[*Fi].Lights;
				FShimmerLight29 T; T.L = L; T.Fi = *Fi; T.bTorch = RDIsTorch26(L); T.bShadow0 = Tl.bShadows; T.Draw0 = Tl.Draw0; T.Fade0 = Tl.Fade0;
				T.bMega0 = L->bAllowMegaLights != 0; T.Method0 = (uint8)L->MegaLightsShadowMethod;
				ShimmerLights29.Add(T);
				if (T.bTorch) ++Torches;
				break;
			}
		}
		UE_LOG(LogRDList29f, Log, TEXT("RDSHIMMER29 gathered (mode %d): %d buildings taken, %d with lights, %d lights (%d torches) of %d"), Mode, Fs.Num(), ShimmerBlds29.Num(), ShimmerLights29.Num(), Torches, TownLights16.Num());
	}
	ShimmerApplied29 = Mode;
	// ---- applied (four times a second, with rd.TownLod): seen in or not, by building; each light drawn and casting by it
	const float ShadowM = FMath::Max(500.f, CVarRDShimmer29ShadowM.GetValueOnGameThread());
	const int32 Mega = RDL29fMegaMode();
	for (FShimmerBld29& F : ShimmerBlds29) F.bSeen = ShimmerSeeIn29(S, F, Cam);
	int32 Casting = 0, Cut = 0, OutMega = 0;
	for (FShimmerLight29& T : ShimmerLights29)
	{
		UPointLightComponent* L = T.L.Get();
		if (!L) continue;
		L->ComponentTags.AddUnique(RDL29fTag);          // (rd.TownLod's near rule leaves it alone while tagged)
		const float DLod = bLodOn ? RDL29fLodDraw : T.Draw0, FLod = bLodOn ? RDL29fLodFade : T.Fade0;
		// (a draw distance of 0 is unlimited: with rd.TownLod off a light built with none is read at rd.TownLod's 45 m for its shadow and
		// the cut, as list 27's rule reads it (the review of PR #286: read as 0, it never cast and was never cut))
		const float DEff = DLod > 0.f ? DLod : RDL29fLodDraw;
		const bool bSeenIn = ShimmerBlds29.IsValidIndex(T.Fi) && ShimmerBlds29[T.Fi].bSeen;
		T.bCut = !bSeenIn && ShadowM < DEff;
		const float Dr = T.bCut ? ShadowM : DLod, Fd = T.bCut ? FMath::Min(RDL29fCutFade, ShadowM * 0.5f) : FLod;
		if (L->MaxDrawDistance != Dr || L->MaxDistanceFadeRange != Fd) { L->MaxDrawDistance = Dr; L->MaxDistanceFadeRange = Fd; L->MarkRenderStateDirty(); }
		// (the shadow as far as the light is drawn, 2 m to let go: no flicker on the line (list 27's 1))
		const float D = FVector::Dist(L->GetComponentLocation(), Cam);
		const bool bWant = D < (Dr > 0.f ? Dr : DEff) + (L->CastShadows ? 200.f : 0.f);
		if (bWant != L->CastShadows) L->SetCastShadows(bWant);
		RDL29fMega(L, bWant, Mega);
		if (bWant) ++Casting;
		if (T.bCut) ++Cut;
		if (!L->bAllowMegaLights) ++OutMega;
	}
	ShimmerCasting29 = Casting; ShimmerCut29 = Cut; ShimmerOutMega29 = OutMega;
}

TArray<FString> ARDDungeonGenerator::GetShimmer29(int32 Bld) const
{
	TArray<FString> Out;
	int32 Torches = 0;
	for (const FShimmerLight29& T : ShimmerLights29) if (T.bTorch && T.L.IsValid()) ++Torches;
	Out.Add(FString::Printf(TEXT("shimmer29|%d|%d|%d|%d|%d|%d|%d|%d|%.0f|%d"), CVarRDShimmer29.GetValueOnGameThread(), ShimmerApplied29, ShimmerBlds29.Num(), ShimmerLights29.Num(), Torches,
		ShimmerCasting29, ShimmerCut29, ShimmerOutMega29, CVarRDShimmer29ShadowM.GetValueOnGameThread(), RDL29fMegaMode()));
	const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	const FVector Cam = PC && PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector;
	const ARDSection* S = ShimmerFor29.Get();
	for (const FShimmerLight29& T : ShimmerLights29)
	{
		const UPointLightComponent* L = T.L.Get();
		if (!L || !ShimmerBlds29.IsValidIndex(T.Fi)) continue;
		const FShimmerBld29& F = ShimmerBlds29[T.Fi];
		if (Bld >= 0 && F.BI != Bld) continue;
		const int32 Style = S && S->TownBlds.IsValidIndex(F.BI) ? (int32)S->TownBlds[F.BI].Style : -1;
		const FVector P = L->GetComponentLocation();
		Out.Add(FString::Printf(TEXT("sl29|%d|%d|%.0f|%.0f|%.0f|%.0f|%d|%.0f|%.0f|%d|%d|%d|%d|%d|%d|%d"), F.BI, T.bTorch ? 1 : 0, P.X, P.Y, P.Z, FVector::Dist(P, Cam),
			L->CastShadows ? 1 : 0, L->MaxDrawDistance, L->MaxDistanceFadeRange, L->IsVisible() ? 1 : 0, L->bHiddenInGame ? 1 : 0, T.bShadow0 ? 1 : 0,
			L->bAllowMegaLights ? 1 : 0, (int32)L->MegaLightsShadowMethod, F.bSeen ? 1 : 0, Style));
	}
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetShimmerBlds29() const
{
	TArray<FString> Out;
	const ARDSection* S = ShimmerFor29.Get();
	if (!S) return Out;
	for (const FShimmerBld29& F : ShimmerBlds29)
	{
		if (!S->TownBlds.IsValidIndex(F.BI)) continue;
		const ARDSection::FTownBld& B = S->TownBlds[F.BI];
		Out.Add(FString::Printf(TEXT("sb29|%d|%d|%s|%d|%d|%d|%d|%.0f|%.0f|%.0f|%.1f|%.0f|%.0f|%.0f|%d|%d|%s"), F.BI, (int32)B.Style, *RDTownKindName(B.Kind), (int32)B.State, B.bBoarded ? 1 : 0,
			F.Lights, F.bSeen ? 1 : 0, F.C.X, F.C.Y, F.C.Z, F.Yaw, F.Hx, F.Hy, F.Top, B.Storeys, (int32)B.Store17, *B.Label.Replace(TEXT("|"), TEXT("/"))));
	}
	return Out;
}
