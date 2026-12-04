// The user's list of 2026-12-03b (docs/improvements23.txt; the plan docs/improvements23_plan.md), PR 3: the cave's way out a recess, on both maps.
//   "in the wilderness caves, the exit of the cave should appear on both the large map and the mini map. in the main screen, the exit
//   should be a depression that goes a few feet and then has darkness at the end of it. This way, it's not just a hole in a wall."
//   The first room's way out (RDCave21.cpp's TickCaveExit21, after the set is laid: the planner is not touched, it would move the start
//   set) is a recess of the cave's own rock: a floor, two side walls, a roof and a back, colliding, with an unlit black card at its back
//   and dark shades over the back half of its walls and roof, so its end reads as darkness. At a capped opening the recess goes into the
//   opening and the kit's cap is pushed back behind it as far as a trace finds free (0.9 to 1.5 m); at a wall the recess is a rock frame
//   standing 1.5 m out of the wall round its hollow. F at its mouth leaves (the castle's way back, 60 cm before the mouth). The maps mark
//   the mouth (an arch, MistMark 24) once the room before it is discovered (RDHUD.cpp GatherPois). rd.CaveExit23 0: the dark disc of before.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDMonster.h"
#include "RD/RDHUD.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Engine/CollisionProfile.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "HAL/IConsoleManager.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList23c, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDCaveExit23(TEXT("rd.CaveExit23"), 1, TEXT("A cave's way out: a recess of the cave's rock with darkness at its end (1), or the flat dark disc of before (0); read when the start set's way out is laid"));
	TAutoConsoleVariable<float> CVarRDCaveExitDepth23(TEXT("rd.CaveExitDepth23"), 150.f, TEXT("The cave's way-out recess's depth (cm) at most; at a capped opening only what a trace finds free, 90 at least"));
}

UStaticMeshComponent* ARDSection::CaveCapNear23(const FVector& At, float Within) const
{
	if (!Generator || !Generator->CaveCap16) return nullptr;
	UStaticMeshComponent* Best = nullptr; float BestD = Within;
	for (USceneComponent* C : CaveComps16)
	{
		UStaticMeshComponent* Sm = Cast<UStaticMeshComponent>(C);
		if (!Sm || Sm->GetStaticMesh() != Generator->CaveCap16) continue;
		const float D = FVector::Dist(Sm->GetComponentLocation(), At);
		if (D < BestD) { BestD = D; Best = Sm; }
	}
	return Best;
}

bool ARDDungeonGenerator::CaveAlcove23(ARDSection* S, int32 Kind, const FVector& Face, const FVector& OutIn, float HalfW, float H, FVector& Mouth)
{
	ClearCaveAlcove23();
	if (CVarRDCaveExit23.GetValueOnGameThread() == 0 || !S || (Kind != 1 && Kind != 2)) return false;
	UWorld* W = GetWorld();
	static TWeakObjectPtr<UStaticMesh> RDL23Cube;
	if (!RDL23Cube.IsValid()) RDL23Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* Cube = RDL23Cube.Get();
	if (!W || !Cube) return false;
	const FVector X = FVector(OutIn.X, OutIn.Y, 0.f).GetSafeNormal();
	if (X.IsNearlyZero()) return false;
	const FVector Y(-X.Y, X.X, 0.f), Z(0.f, 0.f, 1.f);
	const FQuat Q = FRotationMatrix::MakeFromXZ(X, Z).ToQuat();
	// (the cave's rock: the kit cap's own material (the rooms' and caps' stone), on the cap laid there if any)
	UStaticMeshComponent* Cap = Kind == 1 ? S->CaveCapNear23(Face, 400.f) : nullptr;
	UMaterialInterface* Rock = Cap ? Cap->GetMaterial(0) : nullptr;
	if (!Rock && CaveCap16) Rock = CaveCap16->GetMaterial(0);
	FCollisionQueryParams Qp(SCENE_QUERY_STAT(RDList23cAlcove), true);
	if (APawn* Her = W->GetFirstPlayerController() ? W->GetFirstPlayerController()->GetPawn() : nullptr) Qp.AddIgnoredActor(Her);
	for (const ARDMonster* M : GetMonsters()) if (M) Qp.AddIgnoredActor(M);
	if (Cap) Qp.AddIgnoredComponent(Cap);
	const float MaxDepth = FMath::Clamp(CVarRDCaveExitDepth23.GetValueOnGameThread(), 90.f, 400.f);
	float Depth = MaxDepth, Free = -1.f, Wi = 0.f, Hi = 0.f, Ts = 0.f, Tr = 0.f, Into = 0.f;
	FVector M0;
	if (Kind == 1)
	{
		// (into the opening: the recess as wide and high as most of the cap's arch, its walls and roof thick enough to reach past the
		// opening's rim on every side, so nothing of the void behind the room's wall shows round them)
		Wi = HalfW * 0.8f; Hi = H * 0.72f;
		Ts = FMath::Max(60.f, HalfW - Wi + 40.f); Tr = FMath::Max(60.f, H - Hi + 40.f);
		M0 = Face;
		// (what is free behind the cap: rays along the way out from the mouth, the cap left out; a rock lip met edge on is no end)
		Free = 400.f;
		const FVector Fl(Face.X, Face.Y, Face.Z);
		for (const FVector2D& Rp : { FVector2D(0.f, 100.f), FVector2D(-0.7f * Wi, 100.f), FVector2D(0.7f * Wi, 100.f), FVector2D(0.f, 40.f), FVector2D(0.f, Hi * 0.85f) })
		{
			const FVector A = Fl + Y * Rp.X + Z * Rp.Y - X * 5.f;
			FHitResult Hr;
			if (W->LineTraceSingleByChannel(Hr, A, A + X * 400.f, ECC_Visibility, Qp) && FVector::DotProduct(Hr.ImpactNormal, -X) > 0.3f)
				Free = FMath::Min(Free, Hr.Distance - 5.f);
		}
		const float CapThick = Cap && Cap->GetStaticMesh() ? Cap->GetStaticMesh()->GetBoundingBox().GetSize().X : 0.f;
		Depth = FMath::Clamp(Free - CapThick - 10.f, 90.f, MaxDepth);
	}
	else
	{
		// (at a wall: a rock frame standing out of the wall round a hollow as large as the old disc (2.6 m across, 3 m high), pillars
		// and a lintel a metre thick; its back 40 cm before where the disc stood: the wall's bumps stand up to its unevenness (under 90 cm)
		// before its plane and the disc stood half that and 10 cm before it, so a bump could stand 35 cm before it; the frame's sides and
		// roof run on 1.4 m past the back, into the wall, so no slot shows between the frame and the uneven rock)
		Wi = HalfW * 0.72f; Hi = H * 0.62f; Ts = 100.f; Tr = 100.f; Into = 140.f;
		M0 = Face - X * (Depth + 40.f);
	}
	// (the floor where the recess opens: traced, the room's own (the tile's height is the plan's, the kit's floor is uneven))
	{
		const FVector Tp = M0 - X * (Kind == 1 ? 30.f : 0.f);
		FHitResult Hf;
		if (W->LineTraceSingleByChannel(Hf, Tp + Z * 150.f, Tp - Z * 200.f, ECC_Visibility, Qp)) M0.Z = Hf.ImpactPoint.Z;
	}
	Mouth = M0;
	// ---- the pieces, in the recess's frame (x along the way out from the mouth, y across, z up from its floor)
	int32 NumLaid23 = 0;
	auto Slab = [&](UMaterialInterface* Mat, float X0, float X1, float Y0, float Y1, float Z0, float Z1, bool bCollide, const TCHAR* Tag)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(Cube);
		if (Mat) C->SetMaterial(0, Mat);
		C->SetCollisionProfileName(bCollide ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
		C->SetCastShadow(bCollide);
		C->ComponentTags.Add(FName(TEXT("RDCaveAlcove23"))); C->ComponentTags.Add(FName(Tag));
		C->RegisterComponent();
		const FVector Ctr = M0 + X * ((X0 + X1) * 0.5f) + Y * ((Y0 + Y1) * 0.5f) + Z * ((Z0 + Z1) * 0.5f);
		C->SetWorldTransform(FTransform(Q, Ctr, FVector((X1 - X0) / 100.f, (Y1 - Y0) / 100.f, (Z1 - Z0) / 100.f)));
		CaveAlcoveComps23.Add(C); ++NumLaid23;
		return C;
	};
	const float D = Depth;
	Slab(Rock, 0.f, D + 30.f, -Wi - Ts, Wi + Ts, -40.f, 2.f, true, TEXT("floor"));
	Slab(Rock, 0.f, D + Into, Wi, Wi + Ts, -40.f, Hi + Tr, true, TEXT("wall"));
	Slab(Rock, 0.f, D + Into, -Wi - Ts, -Wi, -40.f, Hi + Tr, true, TEXT("wall"));
	Slab(Rock, 0.f, D + Into, -Wi - Ts, Wi + Ts, Hi, Hi + Tr, true, TEXT("roof"));
	Slab(Rock, D, D + 30.f, -Wi - Ts, Wi + Ts, -40.f, Hi + Tr, true, TEXT("back"));
	// (the darkness at its end: an unlit black card before the back, and the back half of the walls and roof shaded the same, so the
	// recess's rock goes into darkness rather than stopping at a black wall)
	UMaterialInterface* Dark = CaveDarkMaterial15;
	UStaticMeshComponent* Card = Slab(Dark, D - 6.f, D - 1.f, -Wi + 1.f, Wi - 1.f, 2.f, Hi - 1.f, false, TEXT("dark"));
	Slab(Dark, D * 0.55f, D - 1.f, Wi - 3.f, Wi - 1.f, 2.f, Hi - 1.f, false, TEXT("shade"));
	Slab(Dark, D * 0.55f, D - 1.f, -Wi + 1.f, -Wi + 3.f, 2.f, Hi - 1.f, false, TEXT("shade"));
	Slab(Dark, D * 0.55f, D - 1.f, -Wi + 1.f, Wi - 1.f, Hi - 3.f, Hi - 1.f, false, TEXT("shade"));
	CaveExitDark21 = Card;
	// (the cap pushed back behind the recess: a movable copy D further along the way out, the shell's own hidden and let through (a
	// static component cannot be moved once registered in play); put back by ClearCaveAlcove23)
	if (Cap)
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(Cap->GetStaticMesh());
		for (int32 I = 0; I < Cap->GetNumMaterials(); ++I) C->SetMaterial(I, Cap->GetMaterial(I));
		C->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		C->ComponentTags.Add(FName(TEXT("RDCaveAlcove23"))); C->ComponentTags.Add(FName(TEXT("cap")));
		C->RegisterComponent();
		const FTransform T0 = Cap->GetComponentTransform();
		C->SetWorldTransform(FTransform(T0.GetRotation(), T0.GetLocation() + X * D, T0.GetScale3D()));
		CaveAlcoveComps23.Add(C); ++NumLaid23;
		Cap->SetVisibility(false);
		Cap->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		CaveAlcoveCapHidden23 = Cap;
		bCaveAlcoveCapMoved23 = true;
	}
	bCaveAlcove23 = true;
	CaveAlcoveMouth23 = M0; CaveAlcoveBack23 = M0 + X * D;
	CaveAlcoveDepth23 = D; CaveAlcoveFree23 = Free; CaveAlcoveHalfW23 = Wi; CaveAlcoveH23 = Hi;
	UE_LOG(LogRDList23c, Log, TEXT("RDL23C the way out a recess at the first room's %s: mouth (%.0f, %.0f, %.0f), %.0f cm deep (free %.0f), %.0f across, %.0f high, %d pieces, cap %s"),
		Kind == 1 ? TEXT("opening") : TEXT("wall"), M0.X, M0.Y, M0.Z, D, Free, Wi * 2.f, Hi, NumLaid23, bCaveAlcoveCapMoved23 ? TEXT("pushed back") : TEXT("none"));
	return true;
}

void ARDDungeonGenerator::ClearCaveAlcove23()
{
	for (const TWeakObjectPtr<UStaticMeshComponent>& C : CaveAlcoveComps23) if (UStaticMeshComponent* Cp = C.Get()) Cp->DestroyComponent();
	CaveAlcoveComps23.Reset();
	if (UStaticMeshComponent* Cap = CaveAlcoveCapHidden23.Get())
	{
		Cap->SetVisibility(true);
		Cap->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	}
	CaveAlcoveCapHidden23.Reset();
	bCaveAlcove23 = false; bCaveAlcoveCapMoved23 = false;
	CaveAlcoveMouth23 = CaveAlcoveBack23 = FVector::ZeroVector;
	CaveAlcoveDepth23 = 0.f; CaveAlcoveFree23 = -1.f; CaveAlcoveHalfW23 = CaveAlcoveH23 = 0.f;
}

bool ARDDungeonGenerator::CaveExitMark23(FVector& At, FVector& Room) const
{
	if (!bCave16 || !bTownLink || bTown || !bCaveExitDone21 || CaveExitAt21.IsZero() || CaveExitKind21 == 0) return false;
	At = CaveExitAt21; Room = CastleWayBack;
	return true;
}

FString ARDDungeonGenerator::GetCaveAlcove23() const
{
	return FString::Printf(TEXT("%d|%d|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%.3f|%.3f|%.0f|%.0f|%.0f|%.0f|%d|%d"), bCaveAlcove23 ? 1 : 0, CaveExitKind21,
		CaveAlcoveMouth23.X, CaveAlcoveMouth23.Y, CaveAlcoveMouth23.Z, CaveAlcoveBack23.X, CaveAlcoveBack23.Y, CaveAlcoveBack23.Z, CaveExitOut21.X, CaveExitOut21.Y,
		CaveAlcoveDepth23, CaveAlcoveHalfW23, CaveAlcoveH23, CaveAlcoveFree23, bCaveAlcoveCapMoved23 ? 1 : 0, CaveAlcoveComps23.Num());
}

int32 ARDDungeonGenerator::DebugForgetRoom23(FVector At)
{
	const FIntPoint T = WorldToTile(At);
	FRDSectionMap* M = MapData.Find(WorldToSection(At));
	if (!M) return 0;
	int32 N = 0;
	for (FRDMapRect& R : M->Rects)
	{
		const bool bHas = R.Mask.Num() > 0 ? R.HasTile(T) : (T.X >= R.Min.X && T.Y >= R.Min.Y && T.X < R.Max.X && T.Y < R.Max.Y);
		if (bHas && R.bDiscovered) { R.bDiscovered = false; ++N; }
	}
	return N;
}

TArray<FString> ARDHUD::GetMapPois23(int32 Kind)
{
	TArray<FString> Out;
	const APawn* P = GetOwningPawn();
	if (!Gen || !P) return Out;
	CacheTiles();
	TArray<FRDPoi> Pois; GatherPois(Pois, P->GetActorLocation(), 2500.f);
	for (const FRDPoi& Pi : Pois) if (Pi.Kind == Kind) Out.Add(FString::Printf(TEXT("%.0f|%.0f"), Pi.W.X, Pi.W.Y));
	return Out;
}
