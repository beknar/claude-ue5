// The user's list of 2026-12-07 (docs/improvements25.txt; the plan docs/improvements25_plan.md), PR 11: the cities' fixes and the dungeon.
//   - "some NPCs have transparent heads or are missing their heads entirely" (rd.Heads25): a body of the NPC packs' "_Full_<n>" is cut at the
//     neck where its head is a part of its pack's Separate folder; 953's rule found a part only by its exact name ("_Head", "_Hair"...), so a
//     body whose head is "_Head_01" (the Beggar 04's: the peasant look P21_13 and its dyes) was dealt its hair alone: hair over no face. At
//     play's start every crowd look and townsfolk def whose body stops at its neck with no head part is given its pack's head (the variant's
//     own first, "<stem>_Head_<n>_01", then "_Head", "_Head_01"...); a look that finds none is never drawn in the crowd, and a look given a
//     head loses its far band's pre-posed copies (baked without it). FixHeads25.
//   - "two reflective grey lines that runs through the town square one after the other" (rd.Gutter25): the square's gutter (RDList24j.cpp), a
//     1.2 cm box of 963's M_C24_Color at roughness 0.3 and specular 0.5 laid along the main road's middle line and broken at the well: two
//     lines one after the other that mirror the sky. 1: a matte channel of worn stone near the cobbles' shade (roughness 0.9, specular 0.1) sunk to 0.4 cm over
//     the cobbles; 2: none; 0: as before.
//   - "their dark sides have what look like tiny pin point lights blinking on and off" (rd.Blink25): the project draws its lights through
//     MegaLights (r.MegaLights.EnableForProject), which samples a few lights a pixel and weighs the rare ones up; on a wall in no light's
//     direct reach (a dark side) the rare samples of shadowed lights that come through are single pixels flashing for a frame. 1: those
//     weights clamped (r.MegaLights.MaxShadingWeight 20 -> 6, MaxShadingWeightForHiddenLight 5 -> 2); 2: and a longer history; 3: MegaLights
//     off (a diagnosis for the test: names the cause); 4: Lumen's reflections traced only below roughness 0.25 (the other suspect, for the test);
//     0: as set. Each switch's values are put back as they were when it changes or play ends.
//     Round w25b measured it (884 blink25, a home's sun-away side, the share of blinking pixels per mode, two pans each): at 10:00 mode 0
//     1.14e-4, 1 (the clamp) 0.96e-4, 3 (MegaLights off) 1.53e-4, 4 (Lumen's reflections) 1.10e-4; at 22:00 0.89e-4, 0.89e-4, 0.94e-4,
//     0.69e-4; the brightness the same in every mode (9.0 to 9.5 grey levels by day, 6.2 to 6.5 by night). MegaLights off did not take the
//     blinking away, and no mode cut it below the pans' own spread (1.05e-4 to 1.22e-4 for one mode): the cause is not shown to be either
//     suspect. By list 23's rule what is not shown to help stays behind its switch: the default is 0, as set (no setting changed).
//     The next candidates (the coordinator's, after w25b), each measured the same way: 5 virtual shadow maps' directional rays and samples
//     doubled (r.Shadow.Virtual.SMRT.RayCountDirectional 7 -> 16, SamplesPerRayDirectional 8 -> 16); 6 their dither off
//     (TexelDitherScaleDirectional 2 -> 0); 7 TSR's flickering rejection over 5 frames (r.TSR.ShadingRejection.Flickering 1, its Period 2 -> 5);
//     8 Lumen's screen traces off (r.Lumen.ScreenProbeGather.ScreenTraces 0); 9 the town's pieces' materials given a roughness floor of 0.65
//     and their normal's strength halved, by their own parameters (a probe in play; a stage on copies if it helps).
//   - "when opening the door to the chapel, it is dark inside, but when entering, the room becomes lit up" (rd.DoorLit25): a building's lights
//     burn only while one of its people is awake in it or she stands in it (RDTownGame.cpp's TickTownLights, rd.LitWhenIn); the chapel has
//     nobody living in it. A building whose door is open (or opening) within 10 m of her is lit as hers is, at once, and its interior shown.
//   - "when entering a building and the door opens, the wall next to the door disappears" (rd.SeeExact25): the see-through (RDList10b.cpp)
//     hid a piece whose box a line from her head to the camera, or to where its boom would put the camera, crossed; the door wall's box spans
//     its doorway, so the line through the open door took the wall. A piece with collision is hidden only when that line meets its own faces
//     (the instance's collision traced, complex where it has it); a roof (no collision) by its box as before.
//   - "when you reveal the Tier 2 dungeon, all of the new revealed dungeon rooms have their names on them" (rd.RoomNames25): a room's name
//     (the maps' labels) only once she has been in it (Visited25, kept with the dungeon); a room shown on the map without her visit shows its
//     floor and no name.
//   - "take its teleporter back to Tier 1, and then go back to Brokenspire, when you return to the Tier 1 teleporter, the other teleporter will no
//     longer take you to the Tier 2 teleporter" (rd.KeepPads25): a tier's pad stands in the first set of that tier built in a visit (PlacePad),
//     and its place was not kept with the dungeon (FRDDungeonSave): on her return no tier-2 pad existed until a tier-2 set was built, and then
//     in another set. A slain boss's teleporter (the hall pad's destination, list 24) came back only with its boss laid again in a room picked
//     from where she stood, so the kept "dead" never matched (EncKey22 holds the room) and the hall offered none. The pads' places and each
//     tier boss's room and teleporter are kept ("P25|<tier>", "B25|<tier>" in the keep's EncDead22) and laid again where they were.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDCrowd24.h"
#include "RD/RDSquareLife24.h"
#include "RD/RDTown.h"
#include "RD/RDCombat.h"
#include "RD/RDMistward.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Components/MeshComponent.h"
#include "PhysicsEngine/BodySetup.h"
#include "PhysicsEngine/BodyInstance.h"
#include "ReferenceSkeleton.h"
#include "Misc/PackageName.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList25i, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDHeads25(TEXT("rd.Heads25"), 1, TEXT("The list of 2026-12-07 (PR 11): 1 = a crowd look or townsfolk def whose body stops at its neck with no head part is given its pack's head at play's start (a look that finds none is not drawn); 0 = as before"));
	TAutoConsoleVariable<int32> CVarRDGutter25(TEXT("rd.Gutter25"), 1, TEXT("The list of 2026-12-07 (PR 11): the square's gutter: 1 = a matte channel of worn stone sunk to the cobbles, 2 = none, 0 = as before (a glossy strip); read when the square's clutter is laid"));
	TAutoConsoleVariable<int32> CVarRDBlink25(TEXT("rd.Blink25"), 0, TEXT("The list of 2026-12-07 (PR 11): 0 = as set (the default: no candidate was shown to cut the blinking, round w25b); 1 = MegaLights' rare samples clamped, 2 = and a longer history, 3 = MegaLights off (diagnosis), 4 = Lumen's reflections traced below roughness 0.25 only (diagnosis), 5 = virtual shadow maps' directional rays and samples doubled, 6 = their dither off, 7 = TSR's flickering rejection over 5 frames, 8 = Lumen's screen traces off, 9 = the town's pieces' materials: roughness floored at 0.65, normal halved"));
	TAutoConsoleVariable<int32> CVarRDDoorLit25(TEXT("rd.DoorLit25"), 1, TEXT("The list of 2026-12-07 (PR 11): 1 = a town building whose door is open within 10 m of her is lit and shown as if she stood in it; 0 = as before (dark until she enters)"));
	TAutoConsoleVariable<int32> CVarRDSeeExact25(TEXT("rd.SeeExact25"), 1, TEXT("The list of 2026-12-07 (PR 11): 1 = the see-through hides a piece with collision only when the line to the camera meets its own faces (a doorway lets it through); 0 = by its box, as before"));
	TAutoConsoleVariable<int32> CVarRDRoomNames25(TEXT("rd.RoomNames25"), 1, TEXT("The list of 2026-12-07 (PR 11): 1 = a dungeon room's name on the maps only once she has been in it; 0 = every room shown, as before"));
	TAutoConsoleVariable<int32> CVarRDKeepPads25(TEXT("rd.KeepPads25"), 1, TEXT("The list of 2026-12-07 (PR 11): 1 = a kept dungeon keeps its tiers' pads and its tier bosses' rooms and teleporters (laid again where they were); 0 = as before"));

	constexpr float RDL25iDoorLitCm = 1000.f;

	/** a bone's place in the reference pose, in the mesh's frame (its parents' local poses composed down to it): its height */
	bool RDL25iBoneZ(const USkeletalMesh* M, bool bNeck, float& OutZ)
	{
		if (!M) return false;
		const FReferenceSkeleton& R = M->GetRefSkeleton();
		int32 Found = INDEX_NONE;
		for (int32 I = 0; I < R.GetNum() && Found == INDEX_NONE; ++I)
		{
			const FString N = R.GetBoneName(I).ToString().ToLower();
			if (bNeck ? N.StartsWith(TEXT("neck")) : N == TEXT("head")) Found = I;
		}
		if (Found == INDEX_NONE) return false;
		const TArray<FTransform>& Pose = R.GetRefBonePose();
		FTransform T = FTransform::Identity;
		for (int32 I = Found; I != INDEX_NONE; I = R.GetParentIndex(I)) T = T * Pose[I];
		OutZ = (float)T.GetLocation().Z;
		return true;
	}

	float RDL25iTop(const USkeletalMesh* M) { return M ? (float)M->GetImportedBounds().GetBox().Max.Z : 0.f; }

	/** a body cut at its neck (961's measure: its top within 12 cm over its neck bone; with no neck bone, within 4 cm over its head bone) */
	bool RDL25iHeadless(const USkeletalMesh* M)
	{
		float Z = 0.f;
		if (RDL25iBoneZ(M, true, Z)) return RDL25iTop(M) < Z + 12.f;
		if (RDL25iBoneZ(M, false, Z)) return RDL25iTop(M) < Z + 4.f;
		return false;
	}

	/** a head part by its name: "..._Head", "..._Head_01", "..._Head_02_01" (not "_Headscarf", "_Head_Hair") */
	bool RDL25iHeadName(const FString& N)
	{
		const int32 K = N.Find(TEXT("_Head"), ESearchCase::CaseSensitive, ESearchDir::FromEnd);
		if (K == INDEX_NONE) return false;
		for (const TCHAR C : N.Mid(K + 5)) if (!FChar::IsDigit(C) && C != TEXT('_')) return false;
		return true;
	}

	/** its pack's head for a body cut at its neck: "<dir>/Separate/<stem>_Head..." beside "<dir>/Full/<stem>_Full_<n>", the variant's own first */
	USkeletalMesh* RDL25iFindHead(const USkeletalMesh* Body, FString& OutPath)
	{
		if (!Body) return nullptr;
		const FString Pkg = Body->GetOutermost()->GetName();
		const int32 F = Pkg.Find(TEXT("/Full/"));
		if (F == INDEX_NONE) return nullptr;
		const FString Dir = Pkg.Left(F) + TEXT("/Separate/");
		const FString Name = FPackageName::GetShortName(Pkg);
		const int32 U = Name.Find(TEXT("_Full_"));
		if (U == INDEX_NONE) return nullptr;
		const FString Stem = Name.Left(U), Var = Name.Mid(U + 6);
		TArray<FString> Try = { Stem + TEXT("_Head_") + Var + TEXT("_01"), Stem + TEXT("_Head_") + Var, Stem + TEXT("_Head"), Stem + TEXT("_Head_01") };
		for (int32 K = 1; K <= 9; ++K) { Try.Add(FString::Printf(TEXT("%s_Head_%02d"), *Stem, K)); Try.Add(FString::Printf(TEXT("%s_Head_%02d_01"), *Stem, K)); }
		float Neck = 0.f;
		const bool bNeck = RDL25iBoneZ(Body, true, Neck);
		for (const FString& T : Try)
		{
			const FString P = Dir + T;
			if (!FPackageName::DoesPackageExist(P)) continue;
			USkeletalMesh* M = LoadObject<USkeletalMesh>(nullptr, *(P + TEXT(".") + T), nullptr, LOAD_NoWarn | LOAD_Quiet);
			if (!M) continue;
			// (a head reaches above the neck)
			if (bNeck && RDL25iTop(M) < Neck + 12.f) continue;
			OutPath = P;
			return M;
		}
		return nullptr;
	}

	/** 0 a head drawn (the body's own or a head part), 1 a head part added now, 2 cut at the neck and none found */
	int32 RDL25iFixHead(USkeletalMesh* Body, TArray<TObjectPtr<USkeletalMesh>>& Parts, FString& Said)
	{
		if (!Body || !RDL25iHeadless(Body)) return 0;
		for (const USkeletalMesh* P : Parts) if (P && RDL25iHeadName(P->GetName())) return 0;
		FString Path;
		if (USkeletalMesh* H = RDL25iFindHead(Body, Path)) { Parts.Add(H); Said = Path; return 1; }
		Said = TEXT("no head found");
		return 2;
	}

	bool RDL25iTranslucent(EBlendMode B) { return B == BLEND_Translucent || B == BLEND_Additive || B == BLEND_Modulate || B == BLEND_AlphaComposite || B == BLEND_AlphaHoldout; }

	/** a body's head and its drawing: "<head on: body, part, none>|<shown>|<drawn in the last second>|<slots in a faded copy>|<opaque or masked slots>|<translucent slots>|<parts on the body's pose>" */
	FString RDL25iHeadDrawn(USkeletalMeshComponent* Body, const TArray<USkeletalMeshComponent*>& Parts)
	{
		if (!Body) return TEXT("none|0|0|0|0|0|0");
		USkeletalMeshComponent* Head = nullptr; const TCHAR* On = TEXT("none");
		if (!RDL25iHeadless(Body->GetSkeletalMeshAsset())) { Head = Body; On = TEXT("body"); }
		else for (USkeletalMeshComponent* P : Parts) if (P && P->GetSkeletalMeshAsset() && RDL25iHeadName(P->GetSkeletalMeshAsset()->GetName())) { Head = P; On = TEXT("part"); break; }
		int32 Leader = 1;
		for (const USkeletalMeshComponent* P : Parts) if (P && P->LeaderPoseComponent.Get() != Body) Leader = 0;
		if (!Head) return FString::Printf(TEXT("none|%d|%d|0|0|0|%d"), Body->IsVisible() && !Body->bHiddenInGame ? 1 : 0, Body->WasRecentlyRendered(1.f) ? 1 : 0, Leader);
		int32 Faded = 0, Opaque = 0, Trans = 0;
		for (int32 I = 0; I < Head->GetNumMaterials(); ++I)
		{
			const UMaterialInterface* M = Head->GetMaterial(I);
			if (!M) continue;
			if (M->GetName().StartsWith(TEXT("RDFade24"))) ++Faded;
			if (RDL25iTranslucent(M->GetBlendMode())) ++Trans; else ++Opaque;
		}
		const bool bShown = Head->IsVisible() && !Head->bHiddenInGame && Body->IsVisible() && !Body->bHiddenInGame && !(Body->GetOwner() && Body->GetOwner()->IsHidden());
		return FString::Printf(TEXT("%s|%d|%d|%d|%d|%d|%d"), On, bShown ? 1 : 0, Head->WasRecentlyRendered(1.f) ? 1 : 0, Faded, Opaque, Trans, Leader);
	}

	struct FRDL25iCv { const TCHAR* Name; const TCHAR* Value; };
	const FRDL25iCv RDL25iBlink1[] = { { TEXT("r.MegaLights.MaxShadingWeight"), TEXT("6") }, { TEXT("r.MegaLights.MaxShadingWeightForHiddenLight"), TEXT("2") } };
	const FRDL25iCv RDL25iBlink2[] = { { TEXT("r.MegaLights.MaxShadingWeight"), TEXT("6") }, { TEXT("r.MegaLights.MaxShadingWeightForHiddenLight"), TEXT("2") },
		{ TEXT("r.MegaLights.Temporal.MaxFramesAccumulated"), TEXT("20") }, { TEXT("r.MegaLights.Temporal.NeighborhoodClampScale"), TEXT("1.5") } };
	const FRDL25iCv RDL25iBlink3[] = { { TEXT("r.MegaLights.Allowed"), TEXT("0") } };
	const FRDL25iCv RDL25iBlink4[] = { { TEXT("r.Lumen.Reflections.MaxRoughnessToTrace"), TEXT("0.25") } };
	// (the coordinator's next candidates, after w25b: virtual shadow maps' ray noise and dither on the sides facing away from the sun; TSR's
	// flickering rejection over a longer period; Lumen's screen traces; mode 9 the walls' own specular detail (ApplyBlinkMats25))
	const FRDL25iCv RDL25iBlink5[] = { { TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"), TEXT("16") }, { TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayDirectional"), TEXT("16") } };
	const FRDL25iCv RDL25iBlink6[] = { { TEXT("r.Shadow.Virtual.SMRT.TexelDitherScaleDirectional"), TEXT("0") } };
	const FRDL25iCv RDL25iBlink7[] = { { TEXT("r.TSR.ShadingRejection.Flickering"), TEXT("1") }, { TEXT("r.TSR.ShadingRejection.Flickering.Period"), TEXT("5") } };
	const FRDL25iCv RDL25iBlink8[] = { { TEXT("r.Lumen.ScreenProbeGather.ScreenTraces"), TEXT("0") } };
	/** mode 9: a roughness floor and the normal's strength halved on the town's wall pieces' materials, by their own parameters */
	constexpr float RDL25iRoughFloor = 0.65f, RDL25iNormalScale = 0.5f;

	/** "<a>|<b>|..." as numbers */
	TArray<FString> RDL25iSplit(const FString& S, const TCHAR* By = TEXT("|")) { TArray<FString> P; S.ParseIntoArray(P, By, true); return P; }
}

// ================================================================================================ heads
void ARDDungeonGenerator::FixHeads25()
{
	HeadlessLooks25.Reset(); HeadsFixed25.Reset();
	if (CVarRDHeads25.GetValueOnGameThread() == 0) return;
	for (int32 I = 0; I < CrowdLooks24.Num(); ++I)
	{
		FRDCrowdLook24& L = CrowdLooks24[I];
		FString Said;
		const int32 R = RDL25iFixHead(L.Mesh, L.Parts, Said);
		if (R == 0) continue;
		if (R == 1) L.Poses.Reset();          // (its far band's copies were baked without the head: it stays skinned far off)
		else HeadlessLooks25.Add(I);
		HeadsFixed25.Add(FString::Printf(TEXT("look|%d|%s|%s|%s"), I, *L.Name.ToString(), R == 1 ? TEXT("head added") : TEXT("left out"), *Said));
	}
	for (int32 I = 0; I < Townsfolk.Num(); ++I)
	{
		FRDTownsfolkDef& D = Townsfolk[I];
		FString Said;
		const int32 R = RDL25iFixHead(D.Mesh, D.Parts, Said);
		if (R == 0) continue;
		HeadsFixed25.Add(FString::Printf(TEXT("def|%d|%s|%s|%s"), I, *D.Name.ToString(), R == 1 ? TEXT("head added") : TEXT("none found"), *Said));
	}
	for (const FString& S : HeadsFixed25) UE_LOG(LogRDList25i, Log, TEXT("RDHEADS25 %s"), *S);
	UE_LOG(LogRDList25i, Log, TEXT("RDHEADS25 %d looks and defs given a head or left out (%d looks with none)"), HeadsFixed25.Num(), HeadlessLooks25.Num());
}

TArray<FString> ARDDungeonGenerator::GetHeads25() const
{
	// (tests: a line a look and a def: "<look|def>|<index>|<name>|<body cut at its neck>|<a head part>|<left out of the crowd>", then what was changed)
	TArray<FString> Out;
	auto HasHead = [](const TArray<TObjectPtr<USkeletalMesh>>& Ps) { for (const USkeletalMesh* P : Ps) if (P && RDL25iHeadName(P->GetName())) return true; return false; };
	for (int32 I = 0; I < CrowdLooks24.Num(); ++I)
		Out.Add(FString::Printf(TEXT("look|%d|%s|%d|%d|%d"), I, *CrowdLooks24[I].Name.ToString(), RDL25iHeadless(CrowdLooks24[I].Mesh) ? 1 : 0, HasHead(CrowdLooks24[I].Parts) ? 1 : 0, HeadlessLooks25.Contains(I) ? 1 : 0));
	for (int32 I = 0; I < Townsfolk.Num(); ++I)
		Out.Add(FString::Printf(TEXT("def|%d|%s|%d|%d|0"), I, *Townsfolk[I].Name.ToString(), RDL25iHeadless(Townsfolk[I].Mesh) ? 1 : 0, HasHead(Townsfolk[I].Parts) ? 1 : 0));
	for (const FString& S : HeadsFixed25) Out.Add(TEXT("fixed|") + S);
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetDrawnHeads25() const
{
	// (tests: "member|<id>|<look>|<fade>|<fading>|<head line>", "folk|<index>|<def>|<hidden>|<head line>" (RDL25iHeadDrawn))
	TArray<FString> Out;
	if (const ARDCrowd24* C = Crowd24.Get())
		for (const FRDCrowdMember24& M : C->Members)
		{
			TArray<USkeletalMeshComponent*> Ps; for (USkeletalMeshComponent* P : M.Parts) Ps.Add(P);
			const FString Look = CrowdLooks24.IsValidIndex(M.Look) ? CrowdLooks24[M.Look].Name.ToString() : FString(TEXT("?"));
			Out.Add(FString::Printf(TEXT("member|%d|%s|%.2f|%d|%s"), M.Id, *Look, M.Fade, (int32)M.FadeDir, *RDL25iHeadDrawn(M.Body, Ps)));
		}
	for (int32 I = 0; I < TownPeople.Num(); ++I)
	{
		ARDTownsfolk* T = TownPeople[I];
		if (!IsValid(T)) continue;
		USkeletalMeshComponent* B = T->GetBody();
		TArray<USkeletalMeshComponent*> Ps;
		TInlineComponentArray<USkeletalMeshComponent*> Cs(T);
		for (USkeletalMeshComponent* C : Cs) if (C && C != B && C->LeaderPoseComponent.Get() == B) Ps.Add(C);
		const FString Dn = Townsfolk.IsValidIndex(T->Def) ? Townsfolk[T->Def].Name.ToString() : FString(TEXT("?"));
		Out.Add(FString::Printf(TEXT("folk|%d|%s|%d|%s"), I, *Dn, T->IsHidden() ? 1 : 0, *RDL25iHeadDrawn(B, Ps)));
	}
	return Out;
}

int32 ARDDungeonGenerator::SpawnCrowdLook25(int32 Look)
{
	ARDCrowd24* C = Crowd24.Get();
	return C && CrowdLooks24.IsValidIndex(Look) ? C->AddLook25(Look) : -1;
}

int32 ARDCrowd24::AddLook25(int32 Look)
{
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	const int32 I = AddMember(Now, false, 0, nullptr, Look);
	return Members.IsValidIndex(I) ? Members[I].Id : -1;
}

// ================================================================================================ the gutter
void RDGutterLook25(UHierarchicalInstancedStaticMeshComponent* C)
{
	const int32 Mode = CVarRDGutter25.GetValueOnGameThread();
	if (!C || Mode == 0) return;
	if (Mode == 2) { C->SetHiddenInGame(true); return; }
	// (a channel of worn stone: matte, its colour near the cobbles' (r25c: dark wet stone at 0.055 stood out more than the glossy strip, 92 grey
	// levels against the road's 139), its top 0.4 cm over them (laid 0.4 cm up, 1.2 cm high: 1.6 before))
	if (UMaterialInterface* M = C->GetMaterial(0))
	{
		UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(M, C, TEXT("RDGutter25"));
		// (t25b: at 0.1 it read 120 against the road's 142, at 0.055 92 against 139: by those two the road's shade is about 0.14)
		Mid->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.14f, 0.125f, 0.11f, 1.f));
		Mid->SetScalarParameterValue(TEXT("Roughness"), 0.9f);
		Mid->SetScalarParameterValue(TEXT("Specular"), 0.1f);
		C->SetMaterial(0, Mid);
	}
	// (r25c: the instances are added in world space, so the component's place moved none of them: each is lowered itself, after it is added)
	const int32 N = C->GetInstanceCount();
	for (int32 I = 0; I < N; ++I)
	{
		FTransform T;
		if (!C->GetInstanceTransform(I, T, true)) continue;
		T.AddToTranslation(FVector(0.f, 0.f, -1.2f));
		C->UpdateInstanceTransform(I, T, true, I == N - 1, true);
	}
}

TArray<FString> ARDDungeonGenerator::GetGutter25() const
{
	// (tests: "mat|<mode>|<roughness>|<specular>|<hidden>", then each piece "<x>|<y>|<top z>|<ground z under it (-1e9 none)>")
	TArray<FString> Out;
	const ARDSquareLife24* L = SquareLife24.Get();
	if (!L) return Out;
	for (const TPair<FName, TObjectPtr<UHierarchicalInstancedStaticMeshComponent>>& Kv : L->Hisms)
	{
		const UHierarchicalInstancedStaticMeshComponent* C = Kv.Value;
		if (!C || !Kv.Key.ToString().Contains(TEXT(".Gutter"))) continue;
		float Ro = -1.f, Sp = -1.f;
		if (const UMaterialInterface* M = C->GetMaterial(0))
		{
			M->GetScalarParameterValue(FHashedMaterialParameterInfo(FName(TEXT("Roughness"))), Ro);
			M->GetScalarParameterValue(FHashedMaterialParameterInfo(FName(TEXT("Specular"))), Sp);
		}
		Out.Add(FString::Printf(TEXT("mat|%d|%.3f|%.3f|%d"), CVarRDGutter25.GetValueOnGameThread(), Ro, Sp, C->bHiddenInGame ? 1 : 0));
		const FBox Mb = C->GetStaticMesh() ? C->GetStaticMesh()->GetBoundingBox() : FBox(FVector::ZeroVector, FVector::ZeroVector);
		FCollisionQueryParams Q(SCENE_QUERY_STAT(RDGutter25), false, L);
		if (const APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0)) Q.AddIgnoredActor(Her);
		for (int32 I = 0; I < C->GetInstanceCount(); ++I)
		{
			FTransform T;
			if (!C->GetInstanceTransform(I, T, true)) continue;
			const FBox B = Mb.TransformBy(T);
			const FVector P = B.GetCenter();
			FHitResult H;
			const float G = GetWorld()->LineTraceSingleByChannel(H, FVector(P.X, P.Y, B.Max.Z + 60.f), FVector(P.X, P.Y, B.Max.Z - 200.f), ECC_Visibility, Q) ? (float)H.ImpactPoint.Z : -1e9f;
			Out.Add(FString::Printf(TEXT("%.1f|%.1f|%.2f|%.2f"), P.X, P.Y, B.Max.Z, G));
		}
	}
	return Out;
}

// ================================================================================================ the blinking pin-points
void ARDDungeonGenerator::ApplyBlink25(int32 Mode)
{
	// (every value this rule set before put back as it was, then the mode's)
	for (const TPair<FString, FString>& Kv : Blink25Was)
		if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(*Kv.Key)) V->Set(*Kv.Value, ECVF_SetByCode);
	Blink25Was.Reset(); Blink25Missing.Reset();
	TArrayView<const FRDL25iCv> Set;
	if (Mode == 1) Set = MakeArrayView(RDL25iBlink1); else if (Mode == 2) Set = MakeArrayView(RDL25iBlink2); else if (Mode == 3) Set = MakeArrayView(RDL25iBlink3); else if (Mode == 4) Set = MakeArrayView(RDL25iBlink4);
	else if (Mode == 5) Set = MakeArrayView(RDL25iBlink5); else if (Mode == 6) Set = MakeArrayView(RDL25iBlink6); else if (Mode == 7) Set = MakeArrayView(RDL25iBlink7); else if (Mode == 8) Set = MakeArrayView(RDL25iBlink8);
	ApplyBlinkMats25(Mode == 9);
	for (const FRDL25iCv& C : Set)
	{
		IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(C.Name);
		if (!V) { Blink25Missing.Add(C.Name); continue; }
		Blink25Was.Add(C.Name, V->GetString());
		V->Set(C.Value, ECVF_SetByCode);
	}
	Blink25Applied = Mode;
	UE_LOG(LogRDList25i, Log, TEXT("RDBLINK25 mode %d: %d set, %d missing"), Mode, Blink25Was.Num(), Blink25Missing.Num());
}

FString ARDDungeonGenerator::GetBlink25() const
{
	// (tests: "<mode applied>|<name>=<value now>(was <value>);..."|<missing>)
	FString S = FString::Printf(TEXT("%d|"), Blink25Applied);
	for (const TPair<FString, FString>& Kv : Blink25Was)
	{
		const IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(*Kv.Key);
		S += FString::Printf(TEXT("%s=%s(was %s);"), *Kv.Key, V ? *V->GetString() : TEXT("?"), *Kv.Value);
	}
	// (mode 9: "|mats <slots changed>/<materials>/<pieces' components> <params changed>")
	return S + TEXT("|") + FString::Join(Blink25Missing, TEXT(",")) + FString::Printf(TEXT("|mats %d/%d/%d %s"), BlinkMats25.Num(), BlinkMids25.Num(), BlinkMatComps25,
		*FString::Join(BlinkMatParams25.Array(), TEXT(",")));
}

void ARDDungeonGenerator::ApplyBlinkMats25(bool bOn)
{
	// (put back what an earlier mode 9 changed)
	for (const FBlinkMat25& B : BlinkMats25) if (UMeshComponent* C = B.C.Get()) C->SetMaterial(B.Slot, B.Was.Get());
	BlinkMats25.Reset(); BlinkMids25.Reset(); BlinkMatParams25.Reset(); BlinkMatComps25 = 0;
	ARDSection* S = bOn && bTown ? GetSection(FIntPoint::ZeroValue) : nullptr;
	if (!S) return;
	// (the town's built pieces (its walls, roofs, doorways: its instanced components, not the grass or what fades with distance), each slot's
	// material read by its own parameters: a "rough..." scalar floored at 0.65, a "normal ... strength / intensity / power / scale / amount"
	// scalar halved; one dynamic copy a material, shared by every piece that wears it)
	TArray<UInstancedStaticMeshComponent*> Cs; S->GetComponents<UInstancedStaticMeshComponent>(Cs);
	for (UInstancedStaticMeshComponent* C : Cs)
	{
		if (!C || !C->GetStaticMesh() || C->InstanceEndCullDistance > 0 || C->ComponentHasTag(TEXT("RDSeeProxy"))) continue;
		bool bAny = false;
		for (int32 I = 0; I < C->GetNumMaterials(); ++I)
		{
			UMaterialInterface* M = C->GetMaterial(I);
			if (!M) continue;
			UMaterialInstanceDynamic** Have = BlinkMids25.Find(M);
			UMaterialInstanceDynamic* Mid = Have ? *Have : nullptr;
			if (!Have)
			{
				TArray<FMaterialParameterInfo> Infos; TArray<FGuid> Ids;
				M->GetAllScalarParameterInfo(Infos, Ids);
				TArray<TPair<FName, float>> Sets;
				for (const FMaterialParameterInfo& P : Infos)
				{
					const FString N = P.Name.ToString().ToLower();
					float V = 0.f;
					if (!M->GetScalarParameterValue(FHashedMaterialParameterInfo(P), V)) continue;
					if (N.Contains(TEXT("rough")) && V < RDL25iRoughFloor) Sets.Add({ P.Name, RDL25iRoughFloor });
					else if (N.Contains(TEXT("normal")) && (N.Contains(TEXT("strength")) || N.Contains(TEXT("intensity")) || N.Contains(TEXT("power")) || N.Contains(TEXT("scale")) || N.Contains(TEXT("amount"))))
						Sets.Add({ P.Name, V * RDL25iNormalScale });
				}
				if (Sets.Num() > 0)
				{
					Mid = UMaterialInstanceDynamic::Create(M, this);
					for (const TPair<FName, float>& St : Sets) { Mid->SetScalarParameterValue(St.Key, St.Value); if (BlinkMatParams25.Num() < 24) BlinkMatParams25.Add(St.Key.ToString()); }
				}
				BlinkMids25.Add(M, Mid);
			}
			if (!Mid) continue;
			BlinkMats25.Add({ C, I, M });
			C->SetMaterial(I, Mid);
			bAny = true;
		}
		if (bAny) ++BlinkMatComps25;
	}
	UE_LOG(LogRDList25i, Log, TEXT("RDBLINK25 mode 9: %d slots on %d components, %d materials read (%s)"), BlinkMats25.Num(), BlinkMatComps25, BlinkMids25.Num(), *FString::Join(BlinkMatParams25.Array(), TEXT(", ")));
}

// ================================================================================================ a building lit from its open door
bool ARDDungeonGenerator::DoorLitChanged25()
{
	TSet<int32> Lit;
	ARDSection* S = bTown ? GetSection(FIntPoint::ZeroValue) : nullptr;
	const APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0);
	if (CVarRDDoorLit25.GetValueOnGameThread() != 0 && S && Her && !S->IsBuilding())
	{
		const FVector L = Her->GetActorLocation();
		const bool bInt = TownInteriorsFor16.Get() == S;
		for (int32 D = 0; D < S->GetNumDoors(); ++D)
		{
			const FVector P = S->GetDoorLocation(D);
			if (FVector::Dist2D(P, L) > RDL25iDoorLitCm || FMath::Abs(P.Z - L.Z) > 400.f) continue;
			if (S->GetDoorOpenAlpha(D) <= 0.001f && !S->IsTargetOpen(true, D)) continue;
			// (its building: the interior rule's own list of its doors, else the first building beside it as that rule finds it)
			int32 BI = -1;
			if (bInt) for (int32 K = 0; K < TownInt16.Num() && BI < 0; ++K) if (TownInt16[K].Doors.Contains(D)) BI = K;
			if (BI < 0) for (const FVector Off : { FVector(80, 0, 0), FVector(-80, 0, 0), FVector(0, 80, 0), FVector(0, -80, 0) }) { BI = S->TownBuildingAt(P + Off); if (BI >= 0) break; }
			if (BI >= 0) Lit.Add(BI);
		}
	}
	if (Lit.Num() == DoorLit25.Num() && Lit.Includes(DoorLit25)) return false;
	DoorLit25 = MoveTemp(Lit);
	return true;
}

// ================================================================================================ the see-through by the pieces' own faces
bool ARDDungeonGenerator::SeeBlocks25(UInstancedStaticMeshComponent* C, int32 I, UInstancedStaticMeshComponent* Proxy, int32 ProxyI, const FVector& A, const FVector& B) const
{
	if (CVarRDSeeExact25.GetValueOnGameThread() == 0) return true;
	// (a hidden piece is shrunk: its full-size collision is its copy's (the proxy's instance))
	UInstancedStaticMeshComponent* Src = (Proxy && ProxyI >= 0) ? Proxy : C;
	const int32 Ix = (Proxy && ProxyI >= 0) ? ProxyI : I;
	// (a roof has no collision: its box is all there is to judge by)
	if (!Src || Src->GetCollisionEnabled() == ECollisionEnabled::NoCollision) return true;
	const FBodyInstance* Bi = Src->GetBodyInstance(NAME_None, true, Ix);
	if (!Bi || !Bi->IsValidBodyInstance()) return true;
	const UBodySetup* Bs = Src->GetStaticMesh() ? Src->GetStaticMesh()->GetBodySetup() : nullptr;
	const bool bComplex = Bs && Bs->CollisionTraceFlag != CTF_UseSimpleAsComplex && Bs->TriMeshGeometries.Num() > 0;
	FHitResult H;
	return Bi->LineTrace(H, A, B, bComplex);
}

TArray<FString> ARDDungeonGenerator::GetSeeHidden25() const
{
	// (tests: each piece the see-through hides now, "<mesh>|<x>|<y>|<z>|<its faces meet the line from her head to the camera>|<its box does>|<to the
	// boom's end: faces>|<box>", then "skipped|<pieces whose box the line crossed and faces did not, since play began>")
	TArray<FString> Out;
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	const ACharacter* Her = PC ? Cast<ACharacter>(PC->GetPawn()) : nullptr;
	if (!Her) return Out;
	const float Hh = Her->GetSimpleCollisionHalfHeight();
	const FVector Head = Her->GetActorLocation() + FVector(0, 0, Hh * 0.7f);
	const FVector Cam = PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : Head;
	FVector Boom = Cam;
	if (const USpringArmComponent* Bm = Her->FindComponentByClass<USpringArmComponent>())
	{
		const FRotator Rt = Bm->GetTargetRotation();
		Boom = Bm->GetComponentLocation() + Bm->TargetOffset - Rt.Vector() * Bm->TargetArmLength + FRotationMatrix(Rt).TransformVector(Bm->SocketOffset);
	}
	for (const FSeeHidden& H : SeeHidden)
	{
		if (!H.C.IsValid() || !H.C->GetStaticMesh()) continue;
		const FBox Bx = H.C->GetStaticMesh()->GetBoundingBox().TransformBy(H.T);
		auto Faces = [&](const FVector& E) { return H.Proxy.IsValid() ? SeeBlocks25(H.C.Get(), H.I, H.Proxy.Get(), H.ProxyI, Head, E) : true; };
		Out.Add(FString::Printf(TEXT("%s|%.1f|%.1f|%.1f|%d|%d|%d|%d"), *H.C->GetStaticMesh()->GetName(), H.T.GetLocation().X, H.T.GetLocation().Y, H.T.GetLocation().Z,
			Faces(Cam) ? 1 : 0, FMath::LineBoxIntersection(Bx, Head, Cam, Cam - Head) ? 1 : 0, Faces(Boom) ? 1 : 0, FMath::LineBoxIntersection(Bx, Head, Boom, Boom - Head) ? 1 : 0));
	}
	Out.Add(FString::Printf(TEXT("skipped|%d"), SeeSkipped25));
	return Out;
}

// ================================================================================================ the rooms' names
void ARDDungeonGenerator::NoteVisited25(const FVector& L)
{
	const FIntPoint T = WorldToTile(L), S = WorldToSection(L);
	const FRDSectionMap* M = MapData.Find(S);
	if (!M) return;
	for (int32 I = 0; I < M->Rects.Num(); ++I)
	{
		const FRDMapRect& R = M->Rects[I];
		if (R.bCorridor) continue;
		const bool bIn = R.Mask.Num() > 0 ? R.HasTile(T) : (T.X >= R.Min.X && T.Y >= R.Min.Y && T.X < R.Max.X && T.Y < R.Max.Y);
		if (bIn) Visited25.Add(FIntVector(S.X, S.Y, I));
	}
}

bool ARDDungeonGenerator::IsRoomNamed25(FIntPoint S, int32 Rect) const
{
	// (a dungeon's rooms only: a town's buildings are named by its own maps)
	return bTown || CVarRDRoomNames25.GetValueOnGameThread() == 0 || Visited25.Contains(FIntVector(S.X, S.Y, Rect));
}

TArray<FString> ARDDungeonGenerator::GetRoomNames25() const
{
	// (tests: a room a line, "<sx>|<sy>|<rect>|<kind>|<tier>|<discovered>|<visited>|<named on the maps>")
	TArray<FString> Out;
	for (const TPair<FIntPoint, FRDSectionMap>& Kv : MapData)
		for (int32 I = 0; I < Kv.Value.Rects.Num(); ++I)
		{
			const FRDMapRect& R = Kv.Value.Rects[I];
			if (R.bCorridor || R.Kind == ERDRoomKind::Junction) continue;
			const bool bV = Visited25.Contains(FIntVector(Kv.Key.X, Kv.Key.Y, I));
			Out.Add(FString::Printf(TEXT("%d|%d|%d|%s|%d|%d|%d|%d"), Kv.Key.X, Kv.Key.Y, I, *KindName(R.Kind), MaxTier > 0 ? TierOf(Kv.Key) : 0, R.bDiscovered ? 1 : 0, bV ? 1 : 0,
				(R.bDiscovered && IsRoomNamed25(Kv.Key, I)) ? 1 : 0));
		}
	return Out;
}

// ================================================================================================ the pads and the bosses kept
void ARDDungeonGenerator::Keep25(TMap<FString, FString>& Out) const
{
	if (CVarRDKeepPads25.GetValueOnGameThread() == 0) return;
	// (the tiers' pads: the set each stands in and its place)
	for (const TPair<int32, FVector>& P : Pads)
		if (const FIntPoint* Sc = PadSections.Find(P.Key))
			Out.Add(FString::Printf(TEXT("P25|%d"), P.Key), FString::Printf(TEXT("%d|%d|%.1f|%.1f|%.1f"), Sc->X, Sc->Y, P.Value.X, P.Value.Y, P.Value.Z));
	// (each tier's boss: his room and his teleporter's place)
	for (const FEncounter& E : Encounters)
	{
		if (!E.bBoss || E.bThrone || E.bFinal) continue;
		const FVector* Bp = BossPorts.Find(E.Tier);
		Out.Add(FString::Printf(TEXT("B25|%d"), E.Tier), FString::Printf(TEXT("%d|%d|%d|%d|%.1f|%.1f|%.1f"), E.Section.X, E.Section.Y, E.Room, Bp ? 1 : 0,
			Bp ? Bp->X : 0.0, Bp ? Bp->Y : 0.0, Bp ? Bp->Z : 0.0));
	}
	// (kept from before and not laid again in this visit (his set never built): carried as they were, with his dead)
	for (const TPair<FString, FString>& K : EncDeadKeep22)
	{
		if (!(K.Key.StartsWith(TEXT("B25|")) || K.Key.StartsWith(TEXT("P25|"))) || Out.Contains(K.Key)) continue;
		Out.Add(K.Key, K.Value);
		if (!K.Key.StartsWith(TEXT("B25|"))) continue;
		const TArray<FString> V = RDL25iSplit(K.Value);
		if (V.Num() < 3) continue;
		const FString Ek = FString::Printf(TEXT("%d|1|0|0|%s|%s|%s"), FCString::Atoi(*K.Key.Mid(4)), *V[0], *V[1], *V[2]);
		if (const FString* Bits = EncDeadKeep22.Find(Ek); Bits && !Out.Contains(Ek)) Out.Add(Ek, *Bits);
	}
	// (the rooms she has been in)
	TMap<FIntPoint, FString> Vs;
	for (const FIntVector& K : Visited25) Vs.FindOrAdd(FIntPoint(K.X, K.Y)) += FString::Printf(TEXT("%d,"), K.Z);
	for (const TPair<FIntPoint, FString>& K : Vs) Out.Add(FString::Printf(TEXT("V25|%d|%d"), K.Key.X, K.Key.Y), K.Value);
}

void ARDDungeonGenerator::RestoreKeep25()
{
	KeptBoss25.Reset();
	if (CVarRDKeepPads25.GetValueOnGameThread() == 0) return;
	bool bAnyV = false;
	int32 NPads = 0, NBoss = 0;
	for (const TPair<FString, FString>& K : EncDeadKeep22)
	{
		const TArray<FString> V = RDL25iSplit(K.Value);
		if (K.Key.StartsWith(TEXT("P25|")) && V.Num() >= 5)
		{
			const int32 T = FCString::Atoi(*K.Key.Mid(4));
			if (PadSections.Contains(T)) continue;
			PadSections.Add(T, FIntPoint(FCString::Atoi(*V[0]), FCString::Atoi(*V[1])));
			Pads.Add(T, FVector(FCString::Atof(*V[2]), FCString::Atof(*V[3]), FCString::Atof(*V[4])));
			++NPads;
		}
		else if (K.Key.StartsWith(TEXT("B25|")) && V.Num() >= 7)
		{
			const int32 T = FCString::Atoi(*K.Key.Mid(4));
			KeptBoss25.AddUnique(T); ++NBoss;
			if (FCString::Atoi(*V[3]) != 0 && !BossPorts.Contains(T)) BossPorts.Add(T, FVector(FCString::Atof(*V[4]), FCString::Atof(*V[5]), FCString::Atof(*V[6])));
		}
		else if (K.Key.StartsWith(TEXT("V25|")))
		{
			bAnyV = true;
			const TArray<FString> C = RDL25iSplit(K.Key.Mid(4));
			if (C.Num() < 2) continue;
			for (const FString& R : RDL25iSplit(K.Value, TEXT(","))) Visited25.Add(FIntVector(FCString::Atoi(*C[0]), FCString::Atoi(*C[1]), FCString::Atoi(*R)));
		}
	}
	// (a keep from before this rule: the rooms she had seen were rooms she had been in)
	if (!bAnyV) for (const TPair<FIntPoint, TArray<int32>>& K : SeenKeep22) for (const int32 R : K.Value) Visited25.Add(FIntVector(K.Key.X, K.Key.Y, R));
	UE_LOG(LogRDList25i, Log, TEXT("RDKEEP25 laid again: %d pads, %d tier bosses, %d rooms been in%s"), NPads, NBoss, Visited25.Num(), bAnyV ? TEXT("") : TEXT(" (from the rooms seen)"));
}

bool ARDDungeonGenerator::KeptBossAt25(int32 Tier, FIntPoint& OutSection, int32& OutRoom) const
{
	if (CVarRDKeepPads25.GetValueOnGameThread() == 0) return false;
	const FString* V = EncDeadKeep22.Find(FString::Printf(TEXT("B25|%d"), Tier));
	if (!V) return false;
	const TArray<FString> P = RDL25iSplit(*V);
	if (P.Num() < 3) return false;
	OutSection = FIntPoint(FCString::Atoi(*P[0]), FCString::Atoi(*P[1])); OutRoom = FCString::Atoi(*P[2]);
	return true;
}

int32 ARDDungeonGenerator::KeptBossRoom25(int32 Tier, ARDSection*& OutS, int32& OutRoom)
{
	FIntPoint Sc;
	if (!KeptBossAt25(Tier, Sc, OutRoom)) return 0;
	ARDSection* S = GetSection(Sc);
	if (!S || S->IsBuilding() || OutRoom < 0 || OutRoom >= S->GetNumRooms()) { OutS = nullptr; return 2; }
	OutS = S;
	return 1;
}

bool ARDDungeonGenerator::KeptBossDead25(int32 Tier) const
{
	FIntPoint Sc; int32 Room = -1;
	if (!KeptBossAt25(Tier, Sc, Room)) return false;
	const FString* Bits = EncDeadKeep22.Find(FString::Printf(TEXT("%d|1|0|0|%d|%d|%d"), Tier, Sc.X, Sc.Y, Room));
	return Bits && Bits->Len() > 0 && (*Bits)[0] == TCHAR('1');
}

TArray<FString> ARDDungeonGenerator::GetKeep25() const
{
	// (tests: what the keep holds of this rule's ("P25|...", "B25|...", "V25|..." = value), the pads now ("pad|<tier>|<sx>|<sy>|<x>|<y>|<z>|<actor>"),
	// the bosses' teleporters ("bossport|<tier>|<x>|<y>|<z>|<actor>|<slain>"), the kept bosses waiting to be laid ("waiting|<tier>"))
	TArray<FString> Out;
	for (const TPair<FString, FString>& K : EncDeadKeep22)
		if (K.Key.StartsWith(TEXT("P25|")) || K.Key.StartsWith(TEXT("B25|")) || K.Key.StartsWith(TEXT("V25|"))) Out.Add(K.Key + TEXT("=") + K.Value);
	for (const TPair<int32, FVector>& P : Pads)
	{
		const FIntPoint* Sc = PadSections.Find(P.Key);
		const TObjectPtr<ARDTeleporter>* A = PadActors.Find(P.Key);
		Out.Add(FString::Printf(TEXT("pad|%d|%d|%d|%.1f|%.1f|%.1f|%d"), P.Key, Sc ? Sc->X : 0, Sc ? Sc->Y : 0, P.Value.X, P.Value.Y, P.Value.Z, (A && IsValid(*A)) ? 1 : 0));
	}
	for (const TPair<int32, FVector>& P : BossPorts)
	{
		const TObjectPtr<ARDTeleporter>* A = BossPortActors.Find(P.Key);
		Out.Add(FString::Printf(TEXT("bossport|%d|%.1f|%.1f|%.1f|%d|%d"), P.Key, P.Value.X, P.Value.Y, P.Value.Z, (A && IsValid(*A)) ? 1 : 0, IsTierBossSlain24(P.Key) ? 1 : 0));
	}
	for (const int32 T : KeptBoss25) Out.Add(FString::Printf(TEXT("waiting|%d"), T));
	return Out;
}

// ================================================================================================ the frame
void ARDDungeonGenerator::Tick25i(float Dt)
{
	Tick25iT -= Dt;
	if (Tick25iT > 0.f) return;
	Tick25iT = 1.f;
	// (the blink's switch: applied as it changes)
	if (const int32 Want = CVarRDBlink25.GetValueOnGameThread(); Want != Blink25Applied) ApplyBlink25(Want);
	// (a kept tier boss whose set is built now: laid again in his room, his dead as kept, his teleporter beside him)
	for (int32 K = KeptBoss25.Num() - 1; K >= 0; --K)
	{
		const int32 T = KeptBoss25[K];
		if (HasTierBoss24(T)) { KeptBoss25.RemoveAt(K); continue; }
		if (!TiersOpened.Contains(T)) continue;
		ARDSection* S = nullptr; int32 Room = -1;
		if (KeptBossRoom25(T, S, Room) == 1) PlaceBoss(T);
	}
}

void ARDDungeonGenerator::EndPlay25i()
{
	if (Blink25Applied > 0 || Blink25Was.Num() > 0) ApplyBlink25(0);
	Blink25Applied = -1;
}
