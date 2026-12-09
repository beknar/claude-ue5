// The user's of 2026-11-29 (docs/improvements19_plan.md, piece 4): the camera in a closed room.
//   - A closed building's level lays a copy of its shell round her while she is isolated in it (the towns' RDBuilding17.cpp, the wilds'
//     RDList19b.cpp); the copy stops the camera, so in a small room the boom was pressed against her back (the first comparison's
//     pictures: her back filled the screen in a Vel Morrath home). The see-through rule (RDList10b.cpp) shrinks the town's pieces between her
//     and the camera, found on each set's grid, and never saw the copy, which stands in the level's actor.
//   - Now the copy's instances are looked at too, by the same test (their box crossed by the line from her head to where the camera is or
//     its boom would put it, standing over her feet), and shrunk as the town's are: the boom goes out through the wall as in Immersive
//     Interiors. Few instances (a building's shell): looked at directly, no grid. rd.SeeCopy19 0: the copy stops the camera as before.
//   - Measured by 884 camera19 (her 1.2 m from a side wall, the boom's path traced): in one of three small Brokenspire homes the copy's wall
//     held the camera 1.18 m from her head where Immersive's stood at 3.25 m (the town's wall seen through); with this, 3.25 in both.
#include "RD/RDDungeonGenerator.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "HAL/IConsoleManager.h"

namespace
{
	TAutoConsoleVariable<int32> CVarRDSeeCopy19(TEXT("rd.SeeCopy19"), 1, TEXT("A closed building's shell copy is seen through between her and the camera (1), or stops the camera (0)"));
}

int32 ARDDungeonGenerator::SeeThroughCopies19(const FVector& Head, const FVector& Feet, const FVector& HerAt, const TArray<FVector>& Ends, float Above)
{
	auto IsCopy = [&](const UInstancedStaticMeshComponent* C)
	{
		for (const TWeakObjectPtr<UInstancedStaticMeshComponent>& W : BuildingShell17) if (W.Get() == C) return true;
		for (const TWeakObjectPtr<UInstancedStaticMeshComponent>& W : WildShell19) if (W.Get() == C) return true;
		return false;
	};
	if (CVarRDSeeCopy19.GetValueOnGameThread() == 0)
	{
		// (turned off while some are shrunk: let them go now, or the line through them keeps them for as long as she looks that way
		// (PR #160's review))
		for (FSeeHidden& H : SeeHidden) if (H.C.IsValid() && IsCopy(H.C.Get())) H.Until = 0.f;
		return 0;
	}
	int32 N = 0;
	auto Look = [&](const TArray<TWeakObjectPtr<UInstancedStaticMeshComponent>>& L)
	{
		for (const TWeakObjectPtr<UInstancedStaticMeshComponent>& W : L)
		{
			UInstancedStaticMeshComponent* C = W.Get();
			if (!C || !C->IsVisible() || !C->GetStaticMesh()) continue;
			const FBox Mb = C->GetStaticMesh()->GetBoundingBox();
			for (int32 I = 0; I < C->GetInstanceCount(); ++I)
			{
				FTransform T;
				if (!C->GetInstanceTransform(I, T, true)) continue;
				const FBox B = Mb.TransformBy(T);
				if (B.Max.Z < Feet.Z + Above) continue;                                      // (what she stands on stays)
				// (judged in the piece's own frame: a farm building stands at any turn, and a turned wall's world box takes in a wedge of
				// the room (PR #160's review); the towns' are square to the axes, the same either way)
				if (Mb.IsInsideXY(T.InverseTransformPosition(HerAt)) && B.Min.Z < Feet.Z + 30.f) continue;          // (a piece round her feet)
				const FVector Lh = T.InverseTransformPosition(Head);
				for (const FVector& E : Ends)
				{
					const FVector Le = T.InverseTransformPosition(E);
					// (the list of 2026-12-07: and its own faces, as the town's pieces (RDList25i.cpp))
					if (FMath::LineBoxIntersection(Mb, Lh, Le, Le - Lh) && SeeBlocks25(C, I, nullptr, -1, Head, E)) { HideSeeThrough(C, I); ++N; break; }
				}
			}
		}
	};
	Look(BuildingShell17);
	Look(WildShell19);
	return N;
}
