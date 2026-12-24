// The user's list of 2026-12-24 (docs/improvements31.txt; the plan docs/improvements31_plan.md), PR 2: the docks' floating things, the
// invisible beggars and the see-through shelters.
//   - rd.PileFoot31: a pile whose circle reaches over the harbour's water is laid as its kind's single piece instead (list 26 asked the
//     water of its middle alone: a 3 m pile 2.35 m from the quay's edge hung over it).
//   - The piles' settle (ARDPileSettle26, RDClutter26.cpp): a body that will not simulate (its mesh's collision is complex as simple) is
//     carried by a box; a piece whose box touches neither the floor nor a piece that rests is named ("hung") in piles26.json.
//   - rd.NightGone31: a person gone for the night (faded out and hidden: Work24Away 3, Fade25State 3) stays hidden. The distance rule
//     (SetHidden16) had shown it again as she came near, every slot still faded to nothing.
//   - GetNight31Lines / GetFaded31Lines: the tests' census of the people and of every drawn body with a faded slot.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDTown.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Camera/PlayerCameraManager.h"
#include "Materials/MaterialInstanceDynamic.h"

static TAutoConsoleVariable<int32> CVarRDPileFoot31(TEXT("rd.PileFoot31"), 1,
	TEXT("The list of 2026-12-24: a pile of clutter reaching over the harbour's water laid as its kind's single piece (1), or judged by its middle alone as before (0); read as the clutter is laid"));
static TAutoConsoleVariable<int32> CVarRDNightGone31(TEXT("rd.NightGone31"), 1,
	TEXT("The list of 2026-12-24: a person gone for the night stays hidden whatever the distance (1), or is shown again, faded to nothing, as she comes near, as before (0)"));

bool RDPileFoot31On() { return CVarRDPileFoot31.GetValueOnGameThread() != 0; }

bool ARDTownsfolk::GoneForNight31() const
{
	return CVarRDNightGone31.GetValueOnGameThread() != 0 && (Work24Away == 3 || Fade25State == 3);
}

namespace
{
	/** the least Fade of a component's slots drawn in a faded copy (2: none is), and how many of its slots are */
	float RDL31aFade(const USkeletalMeshComponent* C, int32& Slots)
	{
		float Least = 2.f; Slots = 0;
		static const FName Fade(TEXT("Fade"));
		for (int32 I = 0; C && I < C->GetNumMaterials(); ++I)
			if (const UMaterialInstanceDynamic* M = Cast<UMaterialInstanceDynamic>(C->GetMaterial(I)))
				if (M->GetName().StartsWith(TEXT("RDFade24")))
				{
					float F = 1.f;
					if (M->GetScalarParameterValue(FHashedMaterialParameterInfo(Fade), F)) { Least = FMath::Min(Least, F); ++Slots; }
				}
		return Least;
	}
}

TArray<FString> ARDDungeonGenerator::GetNight31Lines() const
{
	TArray<FString> Out;
	UWorld* W = GetWorld();
	const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	const FVector Cam = PC && PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector;
	const ARDSection* S = GetSection(FIntPoint::ZeroValue);
	for (TActorIterator<ARDTownsfolk> It(W); It; ++It)
	{
		const ARDTownsfolk* T = *It;
		if (!IsValid(T)) continue;
		const FVector L = T->GetActorLocation();
		const USkeletalMeshComponent* B = T->GetBody();
		int32 Slots = 0; const float F = RDL31aFade(B, Slots);
		Out.Add(FString::Printf(TEXT("night|%s|%s|%s|%d|%d|%d|%d|%d|%.2f|%d|%d|%.0f|%.0f|%.0f|%.0f|%d|%s"), *T->GetName(), *T->GetRoleName(), *T->Title,
			T->bWork24 ? 1 : 0, T->bWork24Homeless ? 1 : 0, T->Work24Away, T->Fade25State, T->IsHidden() ? 1 : 0, F, Slots, T->GetActorEnableCollision() ? 1 : 0,
			L.X, L.Y, L.Z, FVector::Dist(L, Cam), S ? S->TownBuildingAt(L) : -1, B && B->GetSkeletalMeshAsset() ? *B->GetSkeletalMeshAsset()->GetName() : TEXT("none")));
	}
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetFaded31Lines() const
{
	TArray<FString> Out;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		const AActor* A = *It;
		if (!IsValid(A) || A->IsHidden()) continue;
		TInlineComponentArray<USkeletalMeshComponent*> Cs(A);
		for (const USkeletalMeshComponent* C : Cs)
		{
			if (!C || !C->IsRegistered() || !C->IsVisible() || C->bHiddenInGame) continue;
			int32 Slots = 0; const float F = RDL31aFade(C, Slots);
			if (Slots == 0 || F > 0.99f) continue;
			const FVector L = C->GetComponentLocation();
			Out.Add(FString::Printf(TEXT("faded|%s|%s|%s|%.2f|%d|%d|%.0f|%.0f|%.0f"), *A->GetClass()->GetName(), *A->GetName(),
				C->GetSkeletalMeshAsset() ? *C->GetSkeletalMeshAsset()->GetName() : TEXT("none"), F, Slots, C->GetNumMaterials(), L.X, L.Y, L.Z));
		}
	}
	return Out;
}