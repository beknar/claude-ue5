// The user's list of 2026-12-11 (docs/improvements27.txt; its plan docs/improvements27_plan.md), PR 9: "a thatched house at night with
// light inside shows light through and shimmers only from far away; up close it stops".
//   Read from the code: a town torch casts its shadow only within 18 m of the camera (rd.TownLod's near rule, RDList16d.cpp; list 26's
//   rd.TorchShadow26), and every town light is drawn to 45 m, fading from 35 m. Between about 20 and 45 m a torch inside a thatched
//   building is an unshadowed light inside a 72 cm thatch wall, and the building's other lights are unshadowed unless built to cast. List 26
//   measured the shadow cutting the leak from 8.65 to 0.8 near (884 thatch26); no picture at 20 to 45 m has shown the far case yet.
//   Two candidates, behind rd.ThatchFar27, for the lights of the thatched town buildings only (the shell buildings of style 2,
//   "Town.Thatch_<part>", not burned): 884 thatch27 pictures and pans each from 10, 20, 30 and 40 m.
//   - 1: they cast their shadows as far as they are drawn (rd.TownLod's 45 m; a torch through rd.TorchMega26's method as near);
//   - 2: their light is held inside: drawn only within rd.ThatchHeldM27 (18 m) of the camera, fading over its last 3 m, unless the camera
//     is in the building (rd.InteriorHide's own rule then shows or hides the interior as before); seen from farther the building shows only
//     what glows of itself (its flames, its emissive pieces) through its windows;
//   - 0 (the default until the test shows one works): as before.
// What a light was built with is read from rd.TownLod's gather (FTownLight16) and given back when the switch goes to 0, the section changes,
// or rd.TownLod gathers again. Heaven, the castle, the cathedral, the foundry, the spire and the research facility are never thatched.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDTown.h"
#include "Components/PointLightComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList27i, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDThatchFar27(TEXT("rd.ThatchFar27"), 1,
		TEXT("The thatched town buildings' lights seen from far away: as before (0); casting their shadows as far as they are drawn (1, the default: round a27e showed it cutting the leak at 20 to 40 m, and the cheaper of the two); held inside, drawn only within rd.ThatchHeldM27 of the camera unless it is in the building (2)"));
	TAutoConsoleVariable<float> CVarRDThatchHeldM27(TEXT("rd.ThatchHeldM27"), 1800.f,
		TEXT("rd.ThatchFar27 2: how far (cm) from the camera a thatched building's own light is drawn (fading over its last 300 cm)"));
	const FName RDL27iTag(TEXT("RDThatchFar27"));
	constexpr float RDL27iStorey = 300.f;          // (TownShellBuilding's WH)
	constexpr float RDL27iLodDraw = 4500.f, RDL27iLodFade = 1000.f;          // (rd.TownLod's, RDList16d.cpp)
	constexpr float RDL27iHeldFade = 300.f;

	struct FRDL27iBld { int32 BI = -1; FVector C = FVector::ZeroVector; float Yaw = 0.f, Hx = 0.f, Hy = 0.f, Top = 0.f; };

	bool RDL27iThatched(const ARDSection* S, int32 BI)
	{
		if (!S || !S->TownBlds.IsValidIndex(BI) || !S->WallBld26(BI)) return false;
		const ARDSection::FTownBld& B = S->TownBlds[BI];
		return B.Style == 2 && B.State != 1;
	}

	bool RDL27iIn(const FRDL27iBld& F, const FVector& P, float Grow)
	{
		const float Z = (float)(P.Z - F.C.Z);
		if (Z < -100.f || Z > F.Top + 150.f) return false;
		const FVector L = FRotator(0, -F.Yaw, 0).RotateVector(P - F.C);
		return FMath::Abs((float)L.X) <= F.Hx + Grow && FMath::Abs((float)L.Y) <= F.Hy + Grow;
	}
}

bool RDThatchFarOwns27(const UPointLightComponent* L)
{
	return L && L->ComponentHasTag(RDL27iTag);
}

void ARDDungeonGenerator::ThatchFar27(ARDSection* S, const FVector& Cam, bool bLodOn)
{
	const int32 Mode = Shimmer29On() ? 0 : FMath::Clamp(CVarRDThatchFar27.GetValueOnGameThread(), 0, 2);          // (the list of 2026-12-17, PR 7: rd.Shimmer29 takes the thatch with the rest, RDList29f.cpp)
	const int32 Seen = TownLights16.Num() * 8 + (TownLodTorch26 & 7);
	const bool bRegather = S != ThatchFarFor27.Get() || Seen != ThatchFarSeen27;
	if (bRegather || Mode != ThatchFarApplied27)
	{
		// ---- let go: each light given back what rd.TownLod would have it with (a light built to cast is put back to the near rule's
		// hands: its next pass sets its shadow by the camera's distance)
		for (const FThatchLight27& T : ThatchLights27)
		{
			UPointLightComponent* L = T.L.Get();
			if (!L) continue;
			L->ComponentTags.Remove(RDL27iTag);
			bool bDirty = false;
			if (ThatchFarApplied27 == 1)
			{
				const bool bBack = bLodOn ? (T.bShadow0 && L->CastShadows) : T.bShadow0;
				if (L->CastShadows != bBack) L->SetCastShadows(bBack);
				if (T.bTorch) RDTorchMega26(L, L->CastShadows);
			}
			if (ThatchFarApplied27 == 2)
			{
				const float Dr = bLodOn ? RDL27iLodDraw : T.Draw0, Fd = bLodOn ? RDL27iLodFade : T.Fade0;
				if (L->MaxDrawDistance != Dr || L->MaxDistanceFadeRange != Fd) { L->MaxDrawDistance = Dr; L->MaxDistanceFadeRange = Fd; bDirty = true; }
			}
			if (bDirty) L->MarkRenderStateDirty();
		}
		ThatchFarApplied27 = 0;
		ThatchFarCasting27 = ThatchFarHeld27 = 0;
		if (bRegather)
		{
			// ---- gathered: every light of rd.TownLod's gather inside a thatched building's rectangle (its own walls' line, its storeys)
			ThatchLights27.Reset(); ThatchFarBlds27 = 0;
			ThatchFarFor27 = S; ThatchFarSeen27 = Seen;
			if (S && !S->IsBuilding())
			{
				TArray<FRDL27iBld> Fs;
				for (int32 BI = 0; BI < S->TownBlds.Num(); ++BI)
				{
					if (!RDL27iThatched(S, BI)) continue;
					FRDL27iBld F; F.BI = BI; int32 Dk = 0;
					S->BldFrame26(BI, F.C, F.Yaw, F.Hx, F.Hy, Dk);
					F.Top = S->TownBlds[BI].Storeys * RDL27iStorey;
					Fs.Add(F);
				}
				TSet<int32> Lit;
				for (const FTownLight16& Tl : TownLights16)
				{
					UPointLightComponent* L = Tl.L.Get();
					if (!L || Tl.bLamp) continue;
					const FVector P = L->GetComponentLocation();
					for (const FRDL27iBld& F : Fs)
					{
						if (!RDL27iIn(F, P, 0.f)) continue;
						FThatchLight27 T; T.L = L; T.Bld = F.BI; T.bTorch = RDIsTorch26(L); T.bShadow0 = Tl.bShadows; T.Draw0 = Tl.Draw0; T.Fade0 = Tl.Fade0;
						ThatchLights27.Add(T); Lit.Add(F.BI);
						break;
					}
				}
				ThatchFarBlds27 = Lit.Num();
				int32 Torches = 0; for (const FThatchLight27& T : ThatchLights27) if (T.bTorch) ++Torches;
				UE_LOG(LogRDList27i, Log, TEXT("RDTHATCH27 gathered: %d thatched buildings, %d with lights, %d lights (%d torches) of %d"), Fs.Num(), ThatchFarBlds27, ThatchLights27.Num(), Torches, TownLights16.Num());
			}
		}
	}
	if (Mode == 0 || !S) { ThatchFarApplied27 = 0; return; }
	ThatchFarApplied27 = Mode;
	int32 Casting = 0, Held = 0;
	if (Mode == 1)
	{
		// ---- 1: the shadow as far as the light is drawn (20 cm, as the near rule's 2 m, to let go: no flicker on the line)
		for (const FThatchLight27& T : ThatchLights27)
		{
			UPointLightComponent* L = T.L.Get();
			if (!L) continue;
			L->ComponentTags.AddUnique(RDL27iTag);          // (rd.TownLod's near rule leaves it alone while tagged)
			const float Draw = L->MaxDrawDistance > 0.f ? L->MaxDrawDistance : RDL27iLodDraw;
			const float D = FVector::Dist(L->GetComponentLocation(), Cam);
			const bool bWant = D < Draw + (L->CastShadows ? 200.f : 0.f);
			if (bWant != L->CastShadows) L->SetCastShadows(bWant);
			if (T.bTorch) RDTorchMega26(L, bWant);
			if (bWant) ++Casting;
		}
	}
	else
	{
		// ---- 2: held inside: drawn within rd.ThatchHeldM27 of the camera unless the camera is in the building (100 cm grown, as
		// rd.InteriorHide's "inside")
		const float HeldM = FMath::Max(400.f, CVarRDThatchHeldM27.GetValueOnGameThread());
		TMap<int32, bool> CamIn;
		for (const FThatchLight27& T : ThatchLights27)
		{
			UPointLightComponent* L = T.L.Get();
			if (!L) continue;
			bool* In = CamIn.Find(T.Bld);
			if (!In)
			{
				FRDL27iBld F; F.BI = T.Bld; int32 Dk = 0;
				S->BldFrame26(T.Bld, F.C, F.Yaw, F.Hx, F.Hy, Dk);
				F.Top = S->TownBlds[T.Bld].Storeys * RDL27iStorey;
				In = &CamIn.Add(T.Bld, RDL27iIn(F, Cam, 100.f));
			}
			const float Dr = *In ? (bLodOn ? RDL27iLodDraw : T.Draw0) : HeldM;
			const float Fd = *In ? (bLodOn ? RDL27iLodFade : T.Fade0) : FMath::Min(RDL27iHeldFade, HeldM * 0.5f);
			if (L->MaxDrawDistance != Dr || L->MaxDistanceFadeRange != Fd) { L->MaxDrawDistance = Dr; L->MaxDistanceFadeRange = Fd; L->MarkRenderStateDirty(); }
			if (!*In) ++Held;
		}
	}
	ThatchFarCasting27 = Casting; ThatchFarHeld27 = Held;
}

TArray<FString> ARDDungeonGenerator::GetThatchFar27(int32 Bld) const
{
	TArray<FString> Out;
	int32 Torches = 0, Casting = 0, Held = 0;
	for (const FThatchLight27& T : ThatchLights27)
		if (const UPointLightComponent* L = T.L.Get())
		{
			if (T.bTorch) ++Torches;
			if (L->CastShadows) ++Casting;
		}
	Held = ThatchFarHeld27;
	Out.Add(FString::Printf(TEXT("thatchfar27|%d|%d|%d|%d|%d|%d|%d"), CVarRDThatchFar27.GetValueOnGameThread(), ThatchFarApplied27, ThatchFarBlds27, ThatchLights27.Num(), Torches, Casting, Held));
	const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	const FVector Cam = PC && PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector;
	for (const FThatchLight27& T : ThatchLights27)
	{
		const UPointLightComponent* L = T.L.Get();
		if (!L || (Bld >= 0 && T.Bld != Bld)) continue;
		const FVector P = L->GetComponentLocation();
		Out.Add(FString::Printf(TEXT("tl27|%d|%d|%.0f|%.0f|%.0f|%.0f|%d|%.0f|%.0f|%d|%d|%d"), T.Bld, T.bTorch ? 1 : 0, P.X, P.Y, P.Z, FVector::Dist(P, Cam),
			L->CastShadows ? 1 : 0, L->MaxDrawDistance, L->MaxDistanceFadeRange, L->IsVisible() ? 1 : 0, L->bHiddenInGame ? 1 : 0, T.bShadow0 ? 1 : 0));
	}
	return Out;
}

bool ARDDungeonGenerator::HasConsoleVar27(const FString& Name) const
{
	return IConsoleManager::Get().FindConsoleVariable(*Name) != nullptr;
}
