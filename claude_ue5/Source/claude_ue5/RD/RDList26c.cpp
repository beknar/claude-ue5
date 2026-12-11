// The user's list of 2026-12-09 (docs/improvements26.txt; its plan docs/improvements26_plan.md), PR 3: "the shimmering in cities that aren't
// heaven only happens when the torch sconce's light goes through the walls of a thatch wall. make it so that a thatch wall does not let light
// through."
//   Read from the code: a town torch's light is made unshadowed with a flicker of 0.18 (ARDSection::AddTorch), and the door torch of every
//   lived-in building stands 24 cm in from the wall's line (RDTownPlan.cpp's TownShellBuilding) while the thatch kit's walls are 72 cm thick.
//   Three candidates, each behind a switch so 884 thatch26 pictures them in one session:
//   - rd.TorchOut26 (1): a town torch's sconce stands on its wall's own face on its side, as the segment's piece (the one the shell laid there,
//     NoteWall26) measures through its Adjust, its flame and light past it as before; any other light of a shell building whose point lies in
//     a wall's box (or within 10 cm of its inner face) is moved 10 cm clear of the face on its side. Built in: a town built again takes it.
//     0: where they were asked, as before.
//   - rd.TorchShadow26 (1): the town torches' lights cast shadows, by rd.TownLod's near rule (within 18 m of the camera, 20 m to let go;
//     RDList16d.cpp); MegaLights draws them by its rays. 0: none, as before.
//   - rd.TorchFlicker26 (0): a diagnosis: 1 holds the town torches' flicker (each at its base intensity).
//   - rd.Thatch26 (0): round i26a found the thatch's own sparkle (0.0029 to 0.0033 with no torch lit, 0.0093 with TSR off) beside the
//     torch's (0.0004 to 0.0008): 1 gives the town's meshes 974 thatch's MI_Thatch26 for House Forge's MI_Thatch. A candidate kept behind
//     its switch until 884 thatch26 shows it cuts the sparkle.
//   - rd.TorchMega26 (1): how a torch casting its shadow is drawn (round g26f's sparkle): 0 MegaLights' own shadow, as before, 1 out of
//     MegaLights (the renderer's own light and shadow map), 2 MegaLights with virtual shadow maps; applied where rd.TownLod turns the
//     torches' shadows on and off. A torch casting none stays in MegaLights.
// A torch's light is known by its tag (RDTorch26, AddTorch) or, in a build saved before it, by its colour (1, 0.55, 0.24) and flicker (0.18).
// The castle, the cathedral, the foundry, the spire, the research facility and Heaven's buildings are left alone: their walls are not the
// shell's pieces, and Heaven's lamps are steady.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDTown.h"
#include "Components/PointLightComponent.h"
#include "NiagaraComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/ScopeExit.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList26c, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDTorchOut26(TEXT("rd.TorchOut26"), 1,
		TEXT("A town torch on its wall's own face and every building light out of a wall's box (1), or where they were asked as before (0); a town built again takes it"));
	TAutoConsoleVariable<int32> CVarRDTorchShadow26(TEXT("rd.TorchShadow26"), 1,
		TEXT("The town torches' lights cast shadows within 18 m of the camera, by rd.TownLod's rule (1), or none as before (0)"));
	TAutoConsoleVariable<int32> CVarRDTorchFlicker26(TEXT("rd.TorchFlicker26"), 0,
		TEXT("A diagnosis: the town torches' flicker held, each at its base intensity (1), or flickering as before (0)"));
	TAutoConsoleVariable<int32> CVarRDTorchMega26(TEXT("rd.TorchMega26"), 1,
		TEXT("A town torch casting its shadow: through MegaLights with its default (ray-traced) shadows, as before (0); kept out of MegaLights, the renderer's own light and shadow map (1); through MegaLights with virtual shadow maps (2). A torch casting none stays in MegaLights"));
	TAutoConsoleVariable<int32> CVarRDThatch26(TEXT("rd.Thatch26"), 0,
		TEXT("A candidate, not shown to help: the town's thatch in 974 thatch's MI_Thatch26 (its roughness raised where its normal's mips vary, its maps' mips plain) (1), or House Forge's MI_Thatch as before (0)"));
	const TCHAR* RDL26cThatchOld = TEXT("/Game/HouseForge_01/Materials/Primitive/MI_Thatch.MI_Thatch");
	const TCHAR* RDL26cThatchNew = TEXT("/Game/RandomDungeon/Thatch26/MI_Thatch26.MI_Thatch26");          // (974 thatch's folder: round n26e looked in List26 and found nothing)
	const FName RDL26cTorchTag(TEXT("RDTorch26"));
	const FName RDL26cFlickerTag(TEXT("RDFlicker"));
	const FName RDL26cForgeTag(TEXT("RDForge23"));
	const FName RDL26cFlicker18(TEXT("F0.18"));
	constexpr float RDL26cStorey = 300.f;          // (TownShellBuilding's WH)

	uint64 RDL26cKey(int32 BI, int32 Si, int32 K, int32 St)
	{
		return ((uint64)(uint32)BI << 32) | ((uint64)(Si & 0xF) << 28) | ((uint64)(K & 0xFFFFF) << 8) | (uint64)(St & 0xFF);
	}
	const FVector2D RDL26cOut[4] = { FVector2D(1, 0), FVector2D(-1, 0), FVector2D(0, 1), FVector2D(0, -1) };
}

// ------------------------------------------------------------------------------------------------ the switches
bool RDIsTorch26(const UPointLightComponent* L)
{
	if (!L) return false;
	if (L->ComponentHasTag(RDL26cTorchTag)) return true;
	// (a build saved before the tag: AddTorch's colour and flicker, never a forge's light (RDList23e.cpp))
	if (!L->ComponentHasTag(RDL26cFlickerTag) || !L->ComponentHasTag(RDL26cFlicker18) || L->ComponentHasTag(RDL26cForgeTag)) return false;
	const FLinearColor C = L->GetLightColor();
	return FMath::Abs(C.R - 1.f) < 0.02f && FMath::Abs(C.G - 0.55f) < 0.015f && FMath::Abs(C.B - 0.24f) < 0.015f;
}

void RDTagTorch26(UPointLightComponent* L)
{
	if (L) L->ComponentTags.AddUnique(RDL26cTorchTag);
}

bool RDTorchShadow26On() { return CVarRDTorchShadow26.GetValueOnGameThread() != 0; }

bool RDTorchFlickerHeld26(const UPointLightComponent* L)
{
	return CVarRDTorchFlicker26.GetValueOnGameThread() != 0 && RDIsTorch26(L);
}

int32 RDTorchStamp26() { return (CVarRDTorchShadow26.GetValueOnGameThread() != 0 ? 1 : 0) + 2 * FMath::Clamp(CVarRDTorchMega26.GetValueOnGameThread(), 0, 2); }

void RDTorchGather26(UPointLightComponent* L, bool& bShadows)
{
	if (!RDIsTorch26(L)) return;
	// (a torch is built without shadows: what it casts is this switch's alone; let go of a shadow the near rule had given it)
	bShadows = RDTorchShadow26On();
	if (!bShadows && L->CastShadows) L->SetCastShadows(false);
	RDTorchMega26(L, L->CastShadows);
}

void RDTorchMega26(UPointLightComponent* L, bool bCasting)
{
	// (round g26f: the shadows cut the light through the thatch to a third and the slow pan's sparkle rose by a third (0.0045 to 0.006 at
	// dusk, the flicker no part of it): MegaLights' shadow is ray-traced from a few samples a pixel and smoothed by TSR over the frames.
	// rd.TorchMega26 takes a casting torch out of MegaLights (the renderer's own light and shadow map) or gives it virtual shadow maps; a
	// torch casting none is no different in or out, and stays in (141 lights out of MegaLights would each cost a pass))
	if (!L || !RDIsTorch26(L)) return;
	const int32 Mega = FMath::Clamp(CVarRDTorchMega26.GetValueOnGameThread(), 0, 2);
	const bool bAllow = !(bCasting && Mega == 1);
	const EMegaLightsShadowMethod::Type Method = bCasting && Mega == 2 ? EMegaLightsShadowMethod::VirtualShadowMap : EMegaLightsShadowMethod::Default;
	if ((L->bAllowMegaLights != 0) != bAllow || L->MegaLightsShadowMethod != Method)
	{
		L->bAllowMegaLights = bAllow ? 1 : 0;
		L->MegaLightsShadowMethod = Method;
		L->MarkRenderStateDirty();
	}
}

// ------------------------------------------------------------------------------------------------ the walls measured
void ARDSection::NoteWall26(int32 BI, int32 Si, int32 K, int32 St, FName Nm)
{
	// (a new town's shells start from its first building again: the last town's segments let go)
	if (BI < LastWallBld26) { WallSegs26.Reset(); TorchPushed26 = LightPushed26 = 0; TorchPushMax26 = LightPushMax26 = 0.f; }
	LastWallBld26 = BI;
	WallSegs26.Add(RDL26cKey(BI, Si, K, St), Nm);
}

bool ARDSection::WallDepth26(FName Nm, float& In, float& Out) const
{
	In = Out = 0.f;
	const FRDPiece* P = Pc(Nm);
	if (!P || !P->Mesh) return false;
	// (the wall's frame: its line at x 0, the outside +X (House Forge's pieces as 780 sets them); the mesh's box through its Adjust, as the
	// neon's rule of the list of 2026-11-22 reads Heaven's walls)
	const FBox Bx = P->Mesh->GetBoundingBox().TransformBy(P->Adjust);
	In = FMath::Max(0.f, (float)-Bx.Min.X);
	Out = FMath::Max(0.f, (float)Bx.Max.X);
	return true;
}

bool ARDSection::WallBld26(int32 BI) const
{
	if (!TownBlds.IsValidIndex(BI) || BI == CastleBld) return false;
	const FTownBld& B = TownBlds[BI];
	if (B.Kind == TK_Castle || B.Kind == TK_Cathedral || B.Kind == TK_Foundry || B.Kind == TK_Spire || B.Kind == TK_Research) return false;
	return B.Style < 7;
}

void ARDSection::BldFrame26(int32 BI, FVector& C, float& Yaw, float& Hx, float& Hy, int32& DoorK) const
{
	const FTownBld& B = TownBlds[BI];
	const float M = Generator ? Generator->TileSize : 300.f;
	// (as TownShellBuilding's: depth along the door's way, width across, the door's segment counted along the frame's +Y)
	const int32 Nx = B.DoorSide < 2 ? B.Max.X - B.Min.X : B.Max.Y - B.Min.Y;
	const int32 Ny = B.DoorSide < 2 ? B.Max.Y - B.Min.Y : B.Max.X - B.Min.X;
	Hx = Nx * M * 0.5f; Hy = Ny * M * 0.5f;
	Yaw = TownBldYaw(B);
	C = (TileWorld(B.Min) + TileWorld(B.Max - FIntPoint(1, 1))) * 0.5f;
	const int32 DoorCell = B.DoorSide < 2 ? B.DoorTile.Y - B.Min.Y : B.DoorTile.X - B.Min.X;
	const FVector Yw = FRotator(0, Yaw, 0).RotateVector(FVector(0, 1, 0));
	const bool bYUp = (B.DoorSide < 2 ? Yw.Y : Yw.X) > 0.f;
	DoorK = bYUp ? DoorCell : Ny - 1 - DoorCell;
}

bool ARDSection::InBld26(int32 BI, const FVector& P, float Grow) const
{
	if (!TownBlds.IsValidIndex(BI)) return false;
	FVector C; float Yaw, Hx, Hy; int32 Dk;
	BldFrame26(BI, C, Yaw, Hx, Hy, Dk);
	const FVector L = FRotator(0, -Yaw, 0).RotateVector(P - C);
	return FMath::Abs(L.X) <= Hx + Grow && FMath::Abs(L.Y) <= Hy + Grow;
}

int32 ARDSection::WallBldAt26(const FVector& P, float Grow) const
{
	int32 Best = -1; float BestOut = Grow;
	for (int32 BI = 0; BI < TownBlds.Num(); ++BI)
	{
		if (!WallBld26(BI)) continue;
		FVector C; float Yaw, Hx, Hy; int32 Dk;
		BldFrame26(BI, C, Yaw, Hx, Hy, Dk);
		const float Z = (float)(P.Z - C.Z);
		if (Z < -100.f || Z > TownBlds[BI].Storeys * RDL26cStorey + 150.f) continue;
		const FVector L = FRotator(0, -Yaw, 0).RotateVector(P - C);
		const float O = FMath::Max(FMath::Abs((float)L.X) - Hx, FMath::Abs((float)L.Y) - Hy);
		if (O <= BestOut) { BestOut = O; Best = BI; }
	}
	return Best;
}

bool ARDSection::WallAt26(int32 BI, const FVector& P, int32& Side, float& DepthIn, float& In, float& Out) const
{
	Side = -1; DepthIn = 0.f; In = Out = 0.f;
	if (!WallBld26(BI)) return false;
	const FTownBld& B = TownBlds[BI];
	const float M = Generator ? Generator->TileSize : 300.f;
	FVector C; float Yaw, Hx, Hy; int32 Dk;
	BldFrame26(BI, C, Yaw, Hx, Hy, Dk);
	const FVector L = FRotator(0, -Yaw, 0).RotateVector(P - C);
	float BestAbs = 150.f; int32 K = 0;
	for (int32 Si = 0; Si < 4; ++Si)
	{
		const bool bX = Si < 2;
		const float A = bX ? (float)L.X * RDL26cOut[Si].X : (float)L.Y * RDL26cOut[Si].Y;
		const float Line = bX ? Hx : Hy, Bv = bX ? (float)L.Y : (float)L.X, Half = bX ? Hy : Hx;
		if (FMath::Abs(Bv) > Half + 5.f) continue;
		const float D = Line - A;
		if (FMath::Abs(D) < BestAbs)
		{
			BestAbs = FMath::Abs(D); Side = Si; DepthIn = D;
			const int32 Nseg = FMath::Max(1, FMath::RoundToInt(2.f * Half / M));
			K = FMath::Clamp(FMath::FloorToInt((Bv + Half) / M), 0, Nseg - 1);
		}
	}
	if (Side < 0) return false;
	const int32 St = FMath::Clamp(FMath::FloorToInt(((float)(P.Z - C.Z) - 2.f) / RDL26cStorey), 0, FMath::Max(0, B.Storeys - 1));
	const FName* Nm = WallSegs26.Find(RDL26cKey(BI, Side, K, St));
	if (!WallDepth26(Nm ? *Nm : TownPiece(B, TEXT("Wall")), In, Out)) return false;
	return true;
}

FVector ARDSection::SideOut26(int32 BI, int32 Side) const
{
	if (!TownBlds.IsValidIndex(BI) || Side < 0 || Side > 3) return FVector::ZeroVector;
	return FRotator(0, TownBldYaw(TownBlds[BI]), 0).RotateVector(FVector(RDL26cOut[Side].X, RDL26cOut[Side].Y, 0));
}

FVector ARDSection::TorchWallPoint26(const FVector& WallPoint, float InYaw)
{
	if (!Generator || !Generator->bTown || CVarRDTorchOut26.GetValueOnGameThread() == 0) return WallPoint;
	const FVector Fw = FRotator(0, InYaw, 0).RotateVector(FVector(1, 0, 0));
	// (the building it lights: a point 40 cm before the sconce, on its side of the wall)
	const int32 BI = WallBldAt26(WallPoint + Fw * 40.f, 60.f);
	if (BI < 0) return WallPoint;
	int32 Side; float D, In, Out;
	if (!WallAt26(BI, WallPoint, Side, D, In, Out)) return WallPoint;
	const FVector Ow = SideOut26(BI, Side);
	const float Facing = (float)FVector::DotProduct(Ow, Fw);
	// (a sconce facing in stands on the inner face, one facing out on the outer; a wall not across its way is not its wall)
	float Depth, Need;
	if (Facing < -0.7f) { Depth = D; Need = In + 2.f; }
	else if (Facing > 0.7f) { Depth = -D; Need = Out + 2.f; }
	else return WallPoint;
	const float Push = Need - Depth;
	if (Push <= 0.f) return WallPoint;
	if (bBuildStatic) { ++TorchPushed26; TorchPushMax26 = FMath::Max(TorchPushMax26, Push); }
	return WallPoint + Fw * Push;
}

FVector ARDSection::LightClearOfWall26(const FVector& L)
{
	if (!Generator || !Generator->bTown || CVarRDTorchOut26.GetValueOnGameThread() == 0) return L;
	const int32 BI = WallBldAt26(L, 120.f);
	if (BI < 0) return L;
	int32 Side; float D, In, Out;
	if (!WallAt26(BI, L, Side, D, In, Out)) return L;
	// (in the wall's box, or within 10 cm of its inner face: 10 cm clear of the face on its own side of the line)
	if (D <= -Out || D >= In + 10.f) return L;
	const FVector Ow = SideOut26(BI, Side);
	const float Move = D >= 0.f ? (In + 10.f - D) : (Out + 10.f + D);
	if (bBuildStatic) { ++LightPushed26; LightPushMax26 = FMath::Max(LightPushMax26, Move); }
	return D >= 0.f ? L - Ow * Move : L + Ow * Move;
}

// ------------------------------------------------------------------------------------------------ the tests' reads
TArray<FString> ARDSection::GetBldWalls26() const
{
	TArray<FString> Out;
	const float M = Generator ? Generator->TileSize : 300.f;
	for (int32 BI = 0; BI < TownBlds.Num(); ++BI)
	{
		if (!WallBld26(BI)) continue;
		const FTownBld& B = TownBlds[BI];
		FVector C; float Yaw, Hx, Hy; int32 Dk;
		BldFrame26(BI, C, Yaw, Hx, Hy, Dk);
		float Wi = 0.f, Wo = 0.f, Di = 0.f, Do = 0.f;
		WallDepth26(TownPiece(B, TEXT("Wall")), Wi, Wo);
		WallDepth26(TownPiece(B, TEXT("Doorway")), Di, Do);
		// (the door wall's outer face beside the door torch (115 cm aside of the doorway's middle, TownShellBuilding), away from the door's
		// leaf (107 cm wide): from 175 to 65 cm aside, 120 to 300 cm up, 1 cm out of the face)
		const float Dc = (Dk + 0.5f) * M - Hy, Fx = Hx + Do + 1.f;
		const FRotator R(0, Yaw, 0);
		const FVector P0 = C + R.RotateVector(FVector(Fx, Dc - 175.f, 0)), P1 = C + R.RotateVector(FVector(Fx, Dc - 65.f, 0));
		const FVector Nw = R.RotateVector(FVector(1, 0, 0)), Dw = C + R.RotateVector(FVector(Hx, Dc, 0));
		Out.Add(FString::Printf(TEXT("%d|%d|%s|%d|%d|%.1f|%.1f|%.1f|%.1f|%.0f|%.0f|%.0f|%.1f|%.0f|%.0f|%d|%.1f|%.1f|%.1f|%.1f|%.1f|%.1f|%.4f|%.4f|%.1f|%.1f"),
			BI, (int32)B.Style, *RDTownKindName(B.Kind), (int32)B.State, B.bBoarded ? 1 : 0, Wi, Wo, Di, Do, C.X, C.Y, C.Z, Yaw, Hx, Hy, Dk,
			P0.X, P0.Y, P1.X, P1.Y, C.Z + 120.f, C.Z + 300.f, Nw.X, Nw.Y, Dw.X, Dw.Y));
	}
	return Out;
}

TArray<FString> ARDSection::GetTorches26() const
{
	TArray<FString> Out;
	TInlineComponentArray<UPointLightComponent*> Ls(this);
	for (const UPointLightComponent* L : Ls)
	{
		if (!RDIsTorch26(L)) continue;
		const FVector P = L->GetComponentLocation();
		const int32 BI = WallBldAt26(P, 120.f);
		int32 Side = -1; float D = 0.f, In = 0.f, Ou = 0.f;
		const bool bWall = BI >= 0 && WallAt26(BI, P, Side, D, In, Ou);
		Out.Add(FString::Printf(TEXT("%.1f|%.1f|%.1f|%d|%d|%.1f|%.1f|%.1f|%d|%d|%.1f|%d|%d|%d|%d"), P.X, P.Y, P.Z, BI, BI >= 0 ? (int32)TownBlds[BI].Style : -1,
			bWall ? D : 999.f, In, Ou, bWall && D > -Ou && D < In ? 1 : 0, L->CastShadows ? 1 : 0, L->Intensity, L->IsVisible() ? 1 : 0,
			L->ComponentHasTag(RDL26cTorchTag) ? 1 : 0, L->bAllowMegaLights ? 1 : 0, (int32)L->MegaLightsShadowMethod));
	}
	return Out;
}

FString ARDSection::GetThatch26() const
{
	int32 Torches = 0, TorchIn = 0, OtherIn = 0;
	TInlineComponentArray<UPointLightComponent*> Ls(this);
	for (const UPointLightComponent* L : Ls)
	{
		if (!L) continue;
		const FVector P = L->GetComponentLocation();
		const int32 BI = WallBldAt26(P, 120.f);
		int32 Side = -1; float D = 0.f, In = 0.f, Ou = 0.f;
		const bool bIn = BI >= 0 && WallAt26(BI, P, Side, D, In, Ou) && D > -Ou && D < In;
		if (RDIsTorch26(L)) { ++Torches; if (bIn) ++TorchIn; }
		else if (bIn) ++OtherIn;
	}
	return FString::Printf(TEXT("thatch26|%d|%d|%d|%d|%.1f|%d|%.1f|%d|%d|%d|%d"), CVarRDTorchOut26.GetValueOnGameThread(), CVarRDTorchShadow26.GetValueOnGameThread(),
		CVarRDTorchFlicker26.GetValueOnGameThread(), TorchPushed26, TorchPushMax26, LightPushed26, LightPushMax26, Torches, TorchIn, OtherIn, CVarRDTorchMega26.GetValueOnGameThread());
}

// ------------------------------------------------------------------------------------------------ a test's building lit or dark
void ARDDungeonGenerator::SetThatchLit26(int32 Bld, int32 Mode)
{
	ThatchBld26 = Bld; ThatchMode26 = Mode < 0 ? -1 : (Mode > 0 ? 1 : 0);
	ThatchComps26.Reset(); ThatchFor26 = nullptr;
	// (let go: the lit rule gathers its buildings again and sets each as it wants)
	if (ThatchMode26 < 0) TownLightsFor = nullptr;
}

void ARDDungeonGenerator::ThatchForce26()
{
	if (ThatchMode26 < 0) return;
	ARDSection* S = GetSection(FIntPoint::ZeroValue);
	if (!S || S->IsBuilding() || !S->TownBlds.IsValidIndex(ThatchBld26)) return;
	if (ThatchFor26.Get() != S || ThatchComps26.Num() == 0)
	{
		ThatchFor26 = S; ThatchComps26.Reset();
		TInlineComponentArray<USceneComponent*> Cs(S);
		for (USceneComponent* C : Cs)
			if (C && (C->IsA<UPointLightComponent>() || C->IsA<UNiagaraComponent>()) && S->InBld26(ThatchBld26, C->GetComponentLocation(), 100.f)) ThatchComps26.Add(C);
		UE_LOG(LogRDList26c, Log, TEXT("RDTHATCH26 building %d: %d lights and flames forced %s"), ThatchBld26, ThatchComps26.Num(), ThatchMode26 ? TEXT("on") : TEXT("off"));
	}
	const bool bOn = ThatchMode26 == 1;
	for (const TWeakObjectPtr<USceneComponent>& W : ThatchComps26)
	{
		USceneComponent* C = W.Get();
		if (!C || C->IsVisible() == bOn) continue;
		C->SetVisibility(bOn);
		if (UNiagaraComponent* Nc = Cast<UNiagaraComponent>(C)) { if (bOn) Nc->Activate(true); else Nc->DeactivateImmediate(); }
	}
}

FString ARDDungeonGenerator::GetThatchLit26() const
{
	int32 Shown = 0;
	for (const TWeakObjectPtr<USceneComponent>& W : ThatchComps26) if (W.IsValid() && W->IsVisible()) ++Shown;
	return FString::Printf(TEXT("%d|%d|%d|%d"), ThatchBld26, ThatchMode26, ThatchComps26.Num(), Shown);
}

// ------------------------------------------------------------------------------------------------ the thatch's own material (round i26a)
void ARDDungeonGenerator::ThatchMat26(ARDSection* S)
{
	if (!S || S->IsBuilding()) return;
	const int32 Want = CVarRDThatch26.GetValueOnGameThread() != 0 ? 1 : 0;
	const double Now = FPlatformTime::Seconds();
	if (ThatchMatFor26.Get() == S && ThatchMatMode26 == Want && Now < ThatchMatNext26) return;
	ThatchMatNext26 = Now + 2.0;
	// (each looked for once a session: round n26e's search for a missing instance every 2 s was the only difference between its "mat1"
	// readings and its "mat0" ones, and they sparkled 1.4 to 2.1 times as much)
	if (!bThatchTried26)
	{
		bThatchTried26 = true;
		ThatchOld26 = LoadObject<UMaterialInterface>(nullptr, RDL26cThatchOld);
		ThatchNew26 = LoadObject<UMaterialInterface>(nullptr, RDL26cThatchNew);
	}
	TInlineComponentArray<UStaticMeshComponent*> Ms(S);
	// (the same section, the same switch and as many meshes as the last pass: nothing new to change)
	if (ThatchMatFor26.Get() == S && ThatchMatMode26 == Want && ThatchMatComps26 == Ms.Num()) return;
	ThatchMatFor26 = S; ThatchMatMode26 = Want; ThatchMatComps26 = Ms.Num();
	const bool bFound = ThatchOld26 && ThatchNew26;
	int32 Changed = 0, NOld = 0, NNew = 0, NDyn = 0;
	UMaterialInterface* From = Want ? ThatchOld26.Get() : ThatchNew26.Get();
	UMaterialInterface* To = Want ? ThatchNew26.Get() : ThatchOld26.Get();
	for (UStaticMeshComponent* M : Ms)
	{
		if (!M) continue;
		bool bAny = false;
		for (int32 I = 0; I < M->GetNumMaterials(); ++I)
		{
			UMaterialInterface* Mi = M->GetMaterial(I);
			if (bFound && Mi == From) { M->SetMaterial(I, To); Mi = To; bAny = true; }
			if (!Mi) continue;
			if (Mi == ThatchOld26.Get()) ++NOld;
			else if (Mi == ThatchNew26.Get()) ++NNew;
			else if (const UMaterialInstanceDynamic* D = Cast<UMaterialInstanceDynamic>(Mi))
				if (D->Parent && (D->Parent == ThatchOld26.Get() || D->Parent == ThatchNew26.Get())) ++NDyn;
		}
		if (bAny) ++Changed;
	}
	ThatchMatState26 = FString::Printf(TEXT("%d|%d|%d|%d|%d|%d"), Want, bFound ? 1 : 0, Changed, NOld, NNew, NDyn);
}

FString ARDDungeonGenerator::GetThatchMat26() const
{
	return ThatchMatState26.IsEmpty() ? FString::Printf(TEXT("%d|-1|0|0|0|0"), CVarRDThatch26.GetValueOnGameThread()) : ThatchMatState26;
}
