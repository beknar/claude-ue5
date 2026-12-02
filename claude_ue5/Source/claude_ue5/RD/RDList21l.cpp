// The user's list of 2026-12-01 (docs/improvements21.txt; the plan docs/improvements21_plan.md), PR 6: the towns' life and ground.
//   "in kethrys, the dancing fire VFX are causing the frame rate to drop below 30. pick a different effect that doesn't cause as much
//   slowdown": which effect is measured, not guessed: GetFxCounts21 lists the Niagara components playing in the world by their system's
//   name (how many, how many within 60 m of her), and rd.HideFx21 <part of a name> hides every one whose system's name holds it (empty:
//   none hidden), so a test reads the frame rate with each kind gone in turn.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList21l, Log, All);

namespace
{
	FString RDL21HideFx;
	// (what each effect hidden by it was before: shown again as it was, not shown and played whatever hid it meanwhile (PR #174's review))
	TMap<TWeakObjectPtr<UNiagaraComponent>, uint8> RDL21HideFxWas;
	FAutoConsoleCommand RDL21HideFxCmd(TEXT("rd.HideFx21"), TEXT("rd.HideFx21 <part of a Niagara system's name>: hide every effect playing whose system's name holds it (tests: an effect's cost); with nothing, show them all again"),
		FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& A)
		{
			RDL21HideFx = A.Num() > 0 ? A[0] : FString();
			UE_LOG(LogRDList21l, Display, TEXT("rd.HideFx21: %s"), RDL21HideFx.IsEmpty() ? TEXT("(none hidden)") : *RDL21HideFx);
		}));
}

// (the floating bushes: a wild town's trees, bushes and grass outside its wall are not laid (1) or laid as before (0); read as a town is
// planned (RDTownPlan.cpp))
static TAutoConsoleVariable<int32> CVarRDOutsideGreens21(TEXT("rd.OutsideGreens21"), 1, TEXT("A town in the wilds lays no trees, bushes or grass outside its wall (1: the wilds grow their own there; 0 as before, when they stood on the town's ground over the wilds')"));
bool RDOutsideGreens21Off() { return CVarRDOutsideGreens21.GetValueOnGameThread() != 0; }
// (the sleepers with no bed on a bedroll where they sleep (1), or standing as before (0); read as the town's people are laid)
static TAutoConsoleVariable<int32> CVarRDBedrolls21(TEXT("rd.Bedrolls21"), 1, TEXT("A sleeper with no bed lies on a bedroll where it sleeps (1), or sleeps standing as before (0)"));
bool RDBedrolls21On() { return CVarRDBedrolls21.GetValueOnGameThread() != 0; }
// (the mill's stair to its doorway (1), or the mill as before, its door 143 cm up with no way to it (0); read as a town is built)
static TAutoConsoleVariable<int32> CVarRDMillStair21(TEXT("rd.MillStair21"), 1, TEXT("The mill house's wooden stair up to its doorway (1), or none as before (0)"));
bool RDMillStair21On() { return CVarRDMillStair21.GetValueOnGameThread() != 0; }
// (Kethrys's orbs: lit meshes (1) or the NS_LightOrbs effect as before (0); read as a town is built)
static TAutoConsoleVariable<int32> CVarRDMageOrbs21(TEXT("rd.MageOrbs21"), 1, TEXT("Kethrys Spire's glowing orbs as lit meshes (1), or the NS_LightOrbs effect as before (0)"));
bool RDMageOrbs21On() { return CVarRDMageOrbs21.GetValueOnGameThread() != 0; }

void ARDDungeonGenerator::TickHideFx21()
{
	// (the list of 2026-12-01: "when teleporting to graymourne, the fps drops below the target of 30, but then climbs above after a few
	// minutes. is this the volumetric fog?": in the editor's play Graymourne ran 6 frames a second whatever the fog (884 graymourne21), so
	// the package measures it: -RDFpsLog21=<file> appends "fps|<s>|<frames a second over 5 s>|<town>|<in its walls>|<fog density>" every
	// 5 s; -RDNoVolFog21 turns the volumetric fog off (r.VolumetricFog 0) for a run to compare)
	{
		static FString LogFile; static bool bRead = false; static double T0 = 0.0, Last = 0.0; static int32 Frames = 0;
		if (!bRead)
		{
			bRead = true;
			FParse::Value(FCommandLine::Get(), TEXT("RDFpsLog21="), LogFile);
			if (FParse::Param(FCommandLine::Get(), TEXT("RDNoVolFog21")))
				if (IConsoleVariable* Cv = IConsoleManager::Get().FindConsoleVariable(TEXT("r.VolumetricFog"))) Cv->Set(0, ECVF_SetByCode);
			T0 = Last = FPlatformTime::Seconds();
		}
		if (!LogFile.IsEmpty())
		{
			++Frames;
			const double Now = FPlatformTime::Seconds();
			if (Now - Last >= 5.0)
			{
				float Fog = -1.f;
				for (TActorIterator<AExponentialHeightFog> It(GetWorld()); It; ++It) if (It->GetComponent()) { Fog = It->GetComponent()->FogDensity; break; }
				const FString L = FString::Printf(TEXT("fps|%.0f|%.1f|%s|%d|%.3f\n"), Now - T0, Frames / (Now - Last), *TownName, bInTownWalls ? 1 : 0, Fog);
				FFileHelper::SaveStringToFile(L, *LogFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
				Last = Now; Frames = 0;
			}
		}
	}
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
		if (bHide && !bWas) { RDL21HideFxWas.Add(C, (C->bHiddenInGame ? 1 : 0) | (C->IsPaused() ? 2 : 0)); C->ComponentTags.Add(TEXT("RDHideFx21")); C->SetHiddenInGame(true); C->SetPaused(true); }
		else if (!bHide && bWas)
		{
			const uint8 Was = RDL21HideFxWas.FindRef(C);
			RDL21HideFxWas.Remove(C);
			C->ComponentTags.Remove(TEXT("RDHideFx21")); C->SetHiddenInGame((Was & 1) != 0); C->SetPaused((Was & 2) != 0);
		}
	}
}

FString ARDSection::PointInfo21(const FVector& P) const
{
	const FIntPoint T = WorldToLocal(P);
	// (the drawn ground's height there last: the walking mesh under a plant is no measure of what is seen under it)
	return FString::Printf(TEXT("%d|%.0f|%d|%.0f"), InsideTownBorder(FVector2D(P.X, P.Y)) ? 1 : 0, TownBorderDist(FVector2D(P.X, P.Y)), In(T) ? (int32)Type[Idx(T)] : -1,
		GetActorLocation().Z + TownLiftAt(FVector2D(P.X, P.Y)));
}

FString ARDDungeonGenerator::GetTownPointInfo21(FVector P) const
{
	const ARDSection* S = const_cast<ARDDungeonGenerator*>(this)->GetSection(FIntPoint::ZeroValue);
	return S ? S->PointInfo21(P) : FString(TEXT("none"));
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
