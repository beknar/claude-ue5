// The list of 2026-12-05 (docs/improvements24.txt, its plan docs/improvements24_plan.md), PR 4: the faces indoors.
//   - "some of the lighting inside the buildings is causing the faces and fronts of NPCs to look washed out and details are being whitened":
//     a town's lights inside its buildings (a candle's or desk lamp's 45 cm over its table, the rooms' fills, the chandeliers', the wall
//     lamps') light the townsfolk's faces from close by and at a head's height, and their specular highlight (the engine's 1) whitens a face.
//   - In play, once a town's section is built or activated (every town: Brokenspire and the wild cities; the dungeons are left as they are),
//     every light of the section that stands in a building (TownBuildingAt) takes rd.FaceSpec24 (0.4) as its SpecularScale, and one that hangs
//     under 230 cm over what is below it (a trace down) is lifted to 30 cm under what is over it (a trace up, 6 m at most; none met: left).
//     Each light's own height and specular are kept, so rd.Faces24 0 puts them back at once (the test's with and without) and 1 lays them again.
//   - The townsfolk's materials are the packs' (not changed here: their specular is the test's to read, through the face's picture).
#include "RD/RDSection.h"
#include "RD/RDDungeonGenerator.h"
#include "Components/PointLightComponent.h"
#include "HAL/IConsoleManager.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList24d, Log, All);

static TAutoConsoleVariable<int32> CVarRDFaces24(TEXT("rd.Faces24"), 1,
	TEXT("The list of 2026-12-05, PR 4: 1 = a town's lights inside its buildings with a lower specular (rd.FaceSpec24) and the low ones lifted toward the ceiling; 0 = as before (applied at once to every town section in play)"));
static TAutoConsoleVariable<float> CVarRDFaceSpec24(TEXT("rd.FaceSpec24"), 0.4f,
	TEXT("PR 4: the specular scale of a town's lights inside its buildings while rd.Faces24 is 1 (0 to 1)"));

namespace
{
	/** a light's own height and specular, kept the first time it is seen, and the height it is lifted to */
	struct FRDFace24Light { float Z = 0.f; float Spec = 1.f; float LiftZ = 0.f; };
	TMap<TWeakObjectPtr<UPointLightComponent>, FRDFace24Light> GRDFace24Lights;

	void RDFaces24Changed(IConsoleVariable*)
	{
		if (!GEngine) return;
		for (const FWorldContext& Ctx : GEngine->GetWorldContexts())
		{
			UWorld* W = Ctx.World();
			if (!W || !W->IsGameWorld()) continue;
			for (TActorIterator<ARDSection> It(W); It; ++It) It->ApplyFaces24();
		}
	}

	struct FRDFaces24Hook
	{
		FRDFaces24Hook()
		{
			CVarRDFaces24->SetOnChangedCallback(FConsoleVariableDelegate::CreateStatic(&RDFaces24Changed));
			CVarRDFaceSpec24->SetOnChangedCallback(FConsoleVariableDelegate::CreateStatic(&RDFaces24Changed));
		}
	};
	FRDFaces24Hook GRDFaces24Hook;
}

void ARDSection::ApplyFaces24()
{
	UWorld* W = GetWorld();
	if (!Generator || !Generator->bTown || !W || !W->IsGameWorld()) return;
	// (the lights of sections gone: their keys let go)
	for (auto It = GRDFace24Lights.CreateIterator(); It; ++It) if (!It.Key().IsValid()) It.RemoveCurrent();
	const bool bOn = CVarRDFaces24.GetValueOnGameThread() != 0;
	const float Spec = FMath::Clamp(CVarRDFaceSpec24.GetValueOnGameThread(), 0.f, 1.f);
	TArray<UPointLightComponent*> Ls; GetComponents(Ls);
	FCollisionQueryParams Q(SCENE_QUERY_STAT(RDFaces24), true);
	int32 NIn = 0, NLift = 0, NNew = 0;
	for (UPointLightComponent* L : Ls)
	{
		if (!L) continue;
		FRDFace24Light* O = GRDFace24Lights.Find(L);
		if (!O)
		{
			const FVector P = L->GetComponentLocation();
			if (TownBuildingAt(P) < 0) continue;          // (outdoors: the street's lamps, the square's fires)
			FRDFace24Light Nw; Nw.Z = P.Z; Nw.Spec = L->SpecularScale; Nw.LiftZ = P.Z;
			FHitResult Dn, Up;
			if (W->LineTraceSingleByChannel(Dn, P, P - FVector(0, 0, 400.f), ECC_Visibility, Q) && P.Z - Dn.ImpactPoint.Z < 230.f
				&& W->LineTraceSingleByChannel(Up, P + FVector(0, 0, 2.f), P + FVector(0, 0, 600.f), ECC_Visibility, Q) && Up.ImpactPoint.Z - 30.f > P.Z + 10.f)
				Nw.LiftZ = Up.ImpactPoint.Z - 30.f;
			O = &GRDFace24Lights.Add(L, Nw);
			++NNew;
		}
		++NIn;
		if (O->LiftZ > O->Z + 1.f) ++NLift;
		const FVector P = L->GetComponentLocation();
		L->SetWorldLocation(FVector(P.X, P.Y, bOn ? O->LiftZ : O->Z));
		L->SetSpecularScale(bOn ? Spec : O->Spec);
	}
	UE_LOG(LogRDList24d, Log, TEXT("RDFACES24 section (%d,%d): %d lights indoors (%d new), %d lifted, %s (specular %.2f)"), Coord.X, Coord.Y, NIn, NNew, NLift,
		bOn ? TEXT("on") : TEXT("off"), bOn ? Spec : -1.f);
}
