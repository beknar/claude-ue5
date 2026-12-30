// The list of 2026-12-14, round r12c: the renderer's InverseFast ensure (a non-invertible matrix, 10 to 348 times a run) and Lumen's
// mesh cards' assertion on a primitive's box (WorldOBB.Extent), which ended the forest test twice. The chunks' own instances were checked
// (RDWILDSANE28 found none), so every primitive of the game's world is: its transform (not finite, a scale near 0, a rotation not unit),
// its bounds (not finite or past 1e8 cm), each instance of an instanced mesh (its matrix's determinant near 0 or not finite) and a decal's
// size. Each offender is logged once (RDDEGEN28) with its class, owner, mesh and what was wrong, so the code that laid it is named.
// rd.Degen28 the seconds between scans (0, the default: none; round r12d found the blood's hidden drops with it).

#include "CoreMinimal.h"
#include "RDWild.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/DecalComponent.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"
#include "Containers/Ticker.h"
#include "Misc/DelayedAutoRegister.h"
#include "UObject/UObjectIterator.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDDegen28, Log, All);

// The list of 2026-12-28: the lines "InverseFast(), trying to invert a non-invertible matrix" in the wilds, and the check they ended in now and then (LumenMeshCards.cpp's
// WorldOBB, which stops the editor and a Development game), were the wilds' plants: a chunk's group was registered empty and given its plants in parts over frames, and the
// renderer's distance fields read places of it that were not there yet. A group is registered when all its plants are in it (888 matrix34, three far places: 36 and 10 lines
// the old way, 0 this way).
static TAutoConsoleVariable<int32> CVarRDPlantsFull34(TEXT("rd.PlantsFull34"), 1, TEXT("The wilds' plant groups registered once a chunk's plants are all in them (1), or empty and filled after, as before (0)"));
void RDPlantsHold34(UHierarchicalInstancedStaticMeshComponent* H)
{
	if (!H) return;
	if (CVarRDPlantsFull34.GetValueOnGameThread() > 0) H->bAutoRebuildTreeOnInstanceChanges = false; else H->RegisterComponent();
}
void RDPlantsDone34(const TArray<TObjectPtr<UHierarchicalInstancedStaticMeshComponent>>& Hs)
{
	for (UHierarchicalInstancedStaticMeshComponent* H : Hs)
		if (IsValid(H) && !H->bAutoRebuildTreeOnInstanceChanges)
		{
			H->bAutoRebuildTreeOnInstanceChanges = true; if (!H->IsRegistered()) H->RegisterComponent();
			H->BuildTreeIfOutdated(true, false);
		}
}

static TAutoConsoleVariable<float> CVarRDDegen28(TEXT("rd.Degen28"),
0.0f,
	TEXT("seconds between scans of the game world's primitives for a degenerate transform, bounds or instance (RDDEGEN28 in the log); 0 none"));

namespace
{
	TSet<FString> RDDegen28Seen;
	int32 RDDegen28Logged = 0;

	bool RDDegen28BadXf(const FTransform& T, FString& Why)
	{
		if (T.ContainsNaN() || !T.IsValid()) { Why = TEXT("transform not finite"); return true; }
		const FVector S = T.GetScale3D();
		if (S.GetAbsMin() < 1e-4) { Why = FString::Printf(TEXT("scale %s"), *S.ToString()); return true; }
		if (FMath::Abs(T.GetRotation().Size() - 1.0) > 1e-3) { Why = FString::Printf(TEXT("rotation size %.4f"), T.GetRotation().Size()); return true; }
		return false;
	}

	void RDDegen28Log(const UPrimitiveComponent* C, int32 Inst, const FString& Why)
	{
		const FString Key = FString::Printf(TEXT("%s#%d"), *C->GetPathName(), Inst);
		if (RDDegen28Seen.Contains(Key)) return;
		RDDegen28Seen.Add(Key);
		if (++RDDegen28Logged > 400) return;
		const UStaticMeshComponent* Sm = Cast<UStaticMeshComponent>(C);
		const AActor* Ow = C->GetOwner();
		UE_LOG(LogRDDegen28, Warning, TEXT("RDDEGEN28 %s %s owner %s (%s) mesh %s tags [%s] instance %d: %s at %s"),
			*C->GetClass()->GetName(), *C->GetName(), Ow ? *Ow->GetName() : TEXT("-"), Ow ? *Ow->GetClass()->GetName() : TEXT("-"),
			Sm && Sm->GetStaticMesh() ? *Sm->GetStaticMesh()->GetName() : TEXT("-"),
			*FString::JoinBy(C->ComponentTags, TEXT(","), [](const FName& N) { return N.ToString(); }), Inst, *Why,
			*C->GetComponentLocation().ToCompactString());
	}

	void RDDegen28Scan(const UWorld* Game)
	{
		// (PR #273's review: each play session logs its own offenders)
		static TWeakObjectPtr<const UWorld> Last;
		if (Last.Get() != Game) { Last = Game; RDDegen28Seen.Reset(); RDDegen28Logged = 0; }
		int32 Comps = 0, Insts = 0;
		const double T0 = FPlatformTime::Seconds();
		for (TObjectIterator<UPrimitiveComponent> It; It; ++It)
		{
			UPrimitiveComponent* C = *It;
			if (!IsValid(C) || !C->IsRegistered()) continue;
			UWorld* W = C->GetWorld();
			if (!W || !W->IsGameWorld()) continue;
			++Comps;
			FString Why;
			if (RDDegen28BadXf(C->GetComponentTransform(), Why)) { RDDegen28Log(C, -1, Why); continue; }
			const FBoxSphereBounds& B = C->Bounds;
			if (B.Origin.ContainsNaN() || B.BoxExtent.ContainsNaN() || !FMath::IsFinite(B.SphereRadius) || B.BoxExtent.GetMax() > 1e8)
			{
				RDDegen28Log(C, -1, FString::Printf(TEXT("bounds %s r %.1f"), *B.BoxExtent.ToString(), B.SphereRadius)); continue;
			}
			if (const UDecalComponent* D = Cast<UDecalComponent>(C))
			{
				if (D->DecalSize.GetAbsMin() < 1e-3) RDDegen28Log(C, -1, FString::Printf(TEXT("decal size %s"), *D->DecalSize.ToString()));
				continue;
			}
			if (const UInstancedStaticMeshComponent* I = Cast<UInstancedStaticMeshComponent>(C))
			{
				const int32 N = I->PerInstanceSMData.Num();
				Insts += N;
				for (int32 K = 0; K < N; ++K)
				{
					const FMatrix& M = I->PerInstanceSMData[K].Transform;
					const double Det = M.Determinant();
					if (!FMath::IsFinite(Det) || FMath::Abs(Det) < 1e-12 || M.ContainsNaN())
						RDDegen28Log(C, K, FString::Printf(TEXT("instance determinant %g scale %s"), Det, *M.GetScaleVector().ToString()));
				}
			}
		}
		const double Ms = (FPlatformTime::Seconds() - T0) * 1000.0;
		static double LastSaid = 0.0;
		if (FPlatformTime::Seconds() - LastSaid > 60.0)
		{
			LastSaid = FPlatformTime::Seconds();
			UE_LOG(LogRDDegen28, Log, TEXT("RDDEGEN28 scan: %d components, %d instances, %.1f ms, %d offenders so far"), Comps, Insts, Ms, RDDegen28Seen.Num());
		}
	}

	struct FRDDegen28Ticker
	{
		FTSTicker::FDelegateHandle H;
		double Next = 0.0;
		FRDDegen28Ticker()
		{
			H = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([this](float)
			{
				const float Every = CVarRDDegen28.GetValueOnGameThread();
				if (Every <= 0.0f || !GEngine) return true;
				const double Now = FPlatformTime::Seconds();
				if (Now < Next) return true;
				Next = Now + Every;
				const UWorld* Game = nullptr;
				for (const FWorldContext& Wc : GEngine->GetWorldContexts()) if (Wc.World() && Wc.World()->IsGameWorld()) Game = Wc.World();
				if (Game) RDDegen28Scan(Game);
				return true;
			}));
		}
	};
	FRDDegen28Ticker* RDDegen28TickerPtr = nullptr;
	FDelayedAutoRegisterHelper RDDegen28Reg(EDelayedRegisterRunPhase::EndOfEngineInit, []() { RDDegen28TickerPtr = new FRDDegen28Ticker(); });
}
