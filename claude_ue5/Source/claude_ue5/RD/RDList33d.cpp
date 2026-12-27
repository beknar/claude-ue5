// The user's list of 2026-12-26 (docs/improvements33.txt; the plan docs/improvements33_plan.md), PR 5: the forge windows.
//   "Every forge city, including ashenreach have windows that have the exact same lighting and smoke pattern. vary this pattern for every building,
//   but they should still have the same kind of aesthetic."
//   - List 31's window was one painted picture, its bars, fire and smoke together, laid once over every pane. 986 windows makes M_T33_Window: the bars a mask
//     of their own, and behind them a furnace made from six sheets of fire and smoke by two numbers: the building's (which two sheets, how they lie on each
//     other, how thick its smoke is, how bright and warm it burns, how fast it drifts and swells, how many of its windows are banked low) and the piece's
//     (which part of that furnace is seen there).
//   - The numbers are each instance's custom data 0 and 1; a single mesh's its custom primitive data 0 and 1. They are given once a town is built, to
//     every component whose mesh has the window, by the building the instance stands at (a landmark's: its own); so the kits, the records Closed Structures
//     keeps and the pieces' own components are as they were. A closed building's copy gets the same two numbers, by the same places.
//   - rd.ForgeWindows33 (0: the one picture, the meshes' own material); it can be changed in play.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDWild.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInterface.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList33d, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDForgeWindows33(TEXT("rd.ForgeWindows33"), 1, TEXT("1: each forge building's windows show a furnace of its own; 0: the one picture in every window, as before"),
		FConsoleVariableDelegate::CreateLambda([](IConsoleVariable*) { if (GEngine) for (const FWorldContext& Wc : GEngine->GetWorldContexts()) if (UWorld* W = Wc.World(); W && W->IsGameWorld()) for (TActorIterator<ARDDungeonGenerator> It(W); It; ++It) It->RefreshWindows33(); }));

	uint32 RDL33dMix(uint32 H) { H ^= H >> 16; H *= 0x7feb352du; H ^= H >> 15; H *= 0x846ca68bu; H ^= H >> 16; return H; }
	float RDL33dShare(uint32 H) { return (float)(RDL33dMix(H) % 100003u) / 100003.f; }
	/** a town's buildings one after another a golden step apart: neighbours never take the same sheet or brightness */
	float RDL33dBuilding(uint32 Town, int32 Bld) { return (float)FMath::Frac((double)RDL33dShare(Town) + 0.6180339887 * (Bld + 1)); }
	/** a piece's own share, by its place to 20 cm (a copy lifted straight up has the same) */
	float RDL33dPiece(const FVector& At) { return RDL33dShare(HashCombine(GetTypeHash(FMath::RoundToInt32(At.X / 20.0)), GetTypeHash(FMath::RoundToInt32(At.Y / 20.0)))); }

	/** the slots of a mesh that are the window's */
	TArray<int32, TInlineAllocator<4>> RDL33dSlots(const UStaticMesh* Mesh)
	{
		TArray<int32, TInlineAllocator<4>> Out;
		if (Mesh) for (int32 I = 0; I < Mesh->GetStaticMaterials().Num(); ++I) { const UMaterialInterface* M = Mesh->GetMaterial(I); if (M && M->GetName().Contains(TEXT("window_forge"))) Out.Add(I); }
		return Out;
	}
}

bool ARDDungeonGenerator::DressWindow33(UStaticMeshComponent* C, TFunctionRef<float(const FVector&)> Number33) const
{
	if (!C || !C->GetStaticMesh() || !ForgeWindowMat33) return false;
	const TArray<int32, TInlineAllocator<4>> Sl = RDL33dSlots(C->GetStaticMesh());
	if (Sl.Num() == 0) return false;
	const bool bOn = CVarRDForgeWindows33.GetValueOnGameThread() != 0;
	for (const int32 I : Sl)
	{
		UMaterialInterface* Own = C->GetStaticMesh()->GetMaterial(I); UMaterialInterface* Has = C->GetMaterial(I);
		if (Has != Own && Has != ForgeWindowMat33) return false;          // (a piece in a material of its own)
		if (Has != (bOn ? ForgeWindowMat33.Get() : Own)) C->SetMaterial(I, bOn ? ForgeWindowMat33.Get() : Own);
	}
	if (!bOn) return true;
	if (UInstancedStaticMeshComponent* H = Cast<UInstancedStaticMeshComponent>(C))
	{
		if (H->NumCustomDataFloats < 2) H->SetNumCustomDataFloats(2);
		for (int32 I = 0; I < H->GetInstanceCount(); ++I)
		{
			FTransform T; H->GetInstanceTransform(I, T, true); const FVector At = T.GetLocation();
			const float D[2] = { Number33(At), RDL33dPiece(At) };
			for (int32 K = 0; K < 2; ++K) H->SetCustomDataValue(I, K, D[K], false);
		}
		H->MarkRenderStateDirty();
	}
	else { const FVector At = C->GetComponentLocation(); C->SetCustomPrimitiveDataVector2(0, FVector2D(Number33(At), RDL33dPiece(At))); }
	return true;
}

float ARDSection::WindowBuilding33(const FVector& At, int32* Which) const
{
	// (the building whose ground is nearest; past a metre and a half off every one, the landmark nearest)
	const double Ht = (Generator ? Generator->TileSize : 300.0) * 0.5;
	int32 Best = -1; double Bd = 1e18;
	for (int32 I = 0; I < TownBlds.Num(); ++I)
	{
		const FTownBld& B = TownBlds[I];
		const FVector Lo = TileWorld(B.Min), Hi = TileWorld(B.Max - FIntPoint(1, 1));          // (its corner tiles' middles)
		const double Dx = FMath::Max3(Lo.X - Ht - At.X, At.X - Hi.X - Ht, 0.0), Dy = FMath::Max3(Lo.Y - Ht - At.Y, At.Y - Hi.Y - Ht, 0.0), D = Dx * Dx + Dy * Dy;
		if (D < Bd) { Bd = D; Best = I; }
	}
	if (Bd > 150.0 * 150.0)
	{
		double Sd = 1e18; int32 S = -1;
		for (int32 I = 0; I < CitySets31Laid.Num(); ++I) { const double D = FVector::DistSquared2D(CitySets31Laid[I].At, At); if (D < Sd) { Sd = D; S = I; } }
		if (S >= 0) Best = 10000 + S;
	}
	if (Which) *Which = Best;
	return RDL33dBuilding((uint32)Seed, Best);
}

int32 ARDSection::DressWindows33()
{
	if (!Generator || !Generator->ForgeWindowMat33 || !Generator->bTown) return 0;
	const double T0 = FPlatformTime::Seconds(); int32 Nc = 0, Ni = 0;
	TArray<UStaticMeshComponent*> Cs; GetComponents(Cs);
	for (UStaticMeshComponent* C : Cs)
		if (Generator->DressWindow33(C, [this](const FVector& At) { return WindowBuilding33(At); })) { ++Nc; const UInstancedStaticMeshComponent* H = Cast<UInstancedStaticMeshComponent>(C); Ni += H ? H->GetInstanceCount() : 1; }
	if (Nc) UE_LOG(LogRDList33d, Log, TEXT("RDWINDOWS33 town plan %d: %d components, %d pieces with a forge's windows, %.1f ms"), Generator->TownPlan, Nc, Ni, (FPlatformTime::Seconds() - T0) * 1000.0);
	return Ni;
}

void ARDDungeonGenerator::DressBuildingWindows33(AActor* A, const ARDSection* S) const
{
	if (!A || !S || !ForgeWindowMat33) return;
	TArray<UStaticMeshComponent*> Cs; A->GetComponents(Cs);
	for (UStaticMeshComponent* C : Cs) DressWindow33(C, [&](const FVector& At) { return S->WindowBuilding33(FVector(At.X, At.Y, S->GetActorLocation().Z)); });
}

void ARDDungeonGenerator::DressVillageWindow33(UStaticMeshComponent* C) const
{
	// (a village's pieces a golden step apart in the order they are laid, as a town's buildings: by the hash of their places two of one house could come out
	// nearly the same (0.900 and 0.883 in the test's first village); a piece dressed again (the switch) keeps its number)
	if (!C || !C->GetStaticMesh() || RDL33dSlots(C->GetStaticMesh()).Num() == 0) return;
	const TArray<float>& Has = C->GetCustomPrimitiveData().Data; float N = Has.Num() >= 2 ? Has[0] : -1.f;
	if (N < 0.f)
	{
		int32 Before = 0; uint32 Village = 0x33u;
		if (const AActor* A = C->GetOwner())
		{
			const FVector L = A->GetActorLocation(); Village ^= HashCombine(GetTypeHash(FMath::RoundToInt32(L.X / 100.0)), GetTypeHash(FMath::RoundToInt32(L.Y / 100.0)));
			TArray<UStaticMeshComponent*> Cs; A->GetComponents(Cs);
			for (const UStaticMeshComponent* O : Cs) if (O != C && O->ComponentHasTag(TEXT("RDVillage32")) && O->GetCustomPrimitiveData().Data.Num() >= 2) ++Before;
		}
		N = RDL33dBuilding(Village, Before);
	}
	DressWindow33(C, [N](const FVector&) { return N; });
}

void ARDDungeonGenerator::RefreshWindows33()
{
	for (TActorIterator<ARDSection> It(GetWorld()); It; ++It) It->DressWindows33();
	for (TActorIterator<ARDWildChunk> It(GetWorld()); It; ++It) { TArray<UStaticMeshComponent*> Cs; It->GetComponents(Cs); for (UStaticMeshComponent* C : Cs) if (C->ComponentHasTag(TEXT("RDVillage32"))) DressVillageWindow33(C); }
	if (BuildingActor17) if (const ARDSection* S = GetSection(FIntPoint(0, 0))) DressBuildingWindows33(BuildingActor17.Get(), S);
}

TArray<FString> ARDDungeonGenerator::GetWindows33(int32 Most) const
{
	// "building|number|piece's share|x|y|z|yaw|mesh|kind|has its material": the pieces with the window, for the tests
	TArray<FString> Out;
	auto Add = [&](const UStaticMeshComponent* C, const ARDSection* S)
	{
		const TArray<int32, TInlineAllocator<4>> Sl = RDL33dSlots(C->GetStaticMesh()); if (Sl.Num() == 0) return;
		const UInstancedStaticMeshComponent* H = Cast<UInstancedStaticMeshComponent>(C); const int32 N = H ? H->GetInstanceCount() : 1; const int32 Mine = C->GetMaterial(Sl[0]) == ForgeWindowMat33 ? 1 : 0;
		for (int32 I = 0; I < N && Out.Num() < Most; ++I)
		{
			FTransform T = C->GetComponentTransform(); if (H) H->GetInstanceTransform(I, T, true);
			float A = -1.f, B = -1.f; if (H && H->NumCustomDataFloats >= 2 && H->PerInstanceSMCustomData.IsValidIndex(I * H->NumCustomDataFloats + 1)) { A = H->PerInstanceSMCustomData[I * H->NumCustomDataFloats]; B = H->PerInstanceSMCustomData[I * H->NumCustomDataFloats + 1]; }
			else if (!H && C->GetCustomPrimitiveData().Data.Num() >= 2) { A = C->GetCustomPrimitiveData().Data[0]; B = C->GetCustomPrimitiveData().Data[1]; }
			int32 W = -1; if (S) S->WindowBuilding33(T.GetLocation(), &W);
			Out.Add(FString::Printf(TEXT("%d|%.4f|%.4f|%.0f|%.0f|%.0f|%.1f|%s|%s|%d"), W, A, B, T.GetLocation().X, T.GetLocation().Y, T.GetLocation().Z, T.Rotator().Yaw, *C->GetStaticMesh()->GetName(), S ? TEXT("town") : TEXT("village"), Mine));
		}
	};
	for (TActorIterator<ARDSection> It(GetWorld()); It; ++It) { TArray<UStaticMeshComponent*> Cs; It->GetComponents(Cs); for (const UStaticMeshComponent* C : Cs) if (C->GetStaticMesh()) Add(C, *It); }
	for (TActorIterator<ARDWildChunk> It(GetWorld()); It; ++It) { TArray<UStaticMeshComponent*> Cs; It->GetComponents(Cs); for (const UStaticMeshComponent* C : Cs) if (C->GetStaticMesh() && C->ComponentHasTag(TEXT("RDVillage32"))) Add(C, nullptr); }
	return Out;
}
