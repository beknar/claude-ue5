// The user's list of 2026-12-01 (docs/improvements21.txt; the plan docs/improvements21_plan.md), PR 6: the towns' life and ground.
//   "in kethrys, the dancing fire VFX are causing the frame rate to drop below 30. pick a different effect that doesn't cause as much
//   slowdown": which effect is measured, not guessed: GetFxCounts21 lists the Niagara components playing in the world by their system's
//   name (how many, how many within 60 m of her), and rd.HideFx21 <part of a name> hides every one whose system's name holds it (empty:
//   none hidden), so a test reads the frame rate with each kind gone in turn.
#include "RD/RDDungeonGenerator.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList21l, Log, All);

namespace
{
	FString RDL21HideFx;
	FAutoConsoleCommand RDL21HideFxCmd(TEXT("rd.HideFx21"), TEXT("rd.HideFx21 <part of a Niagara system's name>: hide every effect playing whose system's name holds it (tests: an effect's cost); with nothing, show them all again"),
		FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A)
		{
			RDL21HideFx = A.Num() > 0 ? A[0] : FString();
			UE_LOG(LogRDList21l, Display, TEXT("rd.HideFx21: %s"), RDL21HideFx.IsEmpty() ? TEXT("(none hidden)") : *RDL21HideFx);
		}));
}

void ARDDungeonGenerator::TickHideFx21()
{
	// (four times a second: the effects a town lays as it streams come and go)
	HideFxT21 -= GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.f;
	if (HideFxT21 > 0.f && RDL21HideFx == HideFxWas21) return;
	HideFxT21 = 0.25f;
	const bool bChanged = RDL21HideFx != HideFxWas21;
	HideFxWas21 = RDL21HideFx;
	if (RDL21HideFx.IsEmpty() && !bChanged) return;
	for (TObjectIterator<UNiagaraComponent> It; It; ++It)
	{
		UNiagaraComponent* C = *It;
		if (!C || C->GetWorld() != GetWorld() || !C->GetAsset()) continue;
		const bool bHide = !RDL21HideFx.IsEmpty() && C->GetAsset()->GetName().Contains(RDL21HideFx);
		const bool bWas = C->ComponentTags.Contains(TEXT("RDHideFx21"));
		if (bHide && !bWas) { C->ComponentTags.Add(TEXT("RDHideFx21")); C->SetHiddenInGame(true); C->SetPaused(true); }
		else if (!bHide && bWas) { C->ComponentTags.Remove(TEXT("RDHideFx21")); C->SetHiddenInGame(false); C->SetPaused(false); }
	}
}

TArray<FString> ARDDungeonGenerator::GetFxCounts21() const
{
	// (tests: "fx|<system>|<components>|<within 60 m of her>|<active>")
	TMap<FString, FIntVector> N;
	const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0);
	const FVector Her = P ? P->GetActorLocation() : FVector::ZeroVector;
	for (TObjectIterator<UNiagaraComponent> It; It; ++It)
	{
		const UNiagaraComponent* C = *It;
		if (!C || C->GetWorld() != GetWorld() || !C->GetAsset() || !C->IsRegistered()) continue;
		FIntVector& V = N.FindOrAdd(C->GetAsset()->GetName());
		++V.X;
		if (FVector::Dist(C->GetComponentLocation(), Her) < 6000.f) ++V.Y;
		if (C->IsActive()) ++V.Z;
	}
	TArray<FString> Out;
	for (const auto& Kv : N) Out.Add(FString::Printf(TEXT("fx|%s|%d|%d|%d"), *Kv.Key, Kv.Value.X, Kv.Value.Y, Kv.Value.Z));
	Out.Sort();
	return Out;
}
