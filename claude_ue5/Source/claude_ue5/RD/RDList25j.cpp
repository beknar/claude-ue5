// The user's list of 2026-12-07 (docs/improvements25.txt; the plan docs/improvements25_plan.md), PR 5: the squares' animals made in Blender.
//   "model several different pigeon variants in blender, then texture them, rig and animate them, then import them into the game", the same
//   for dogs and for cats. pipeline/blender_numpy/animals25.py makes them (three pigeons' coats, four dogs' breeds, three cats' coats; their
//   clips in place), 969 pigeons,dogs,cats imports them onto brokenspire's generator (SquareAnimals25). ARDSquareLife24 (RDList24j.cpp) makes
//   its pigeons, dog and cats from them in place of list 24's stand-ins (the hen tinted grey-blue, the wolf made small, the squirrel), a kind's
//   coats in turn from a hash of the town's seed (rd.Animals25Shift moves the turn on: a test sees every coat); the pigeons take off (TakeOff
//   once, then Fly through the flight's arc), the dog sits now and then after a sniff and runs off (Flee) when she runs at it, the cats sit on
//   the crates and barrels or stand. rd.Animals25 0: the stand-ins again (the square's animals made anew).
#include "RD/RDSquareLife24.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/AnimationAsset.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInterface.h"
#include "HAL/IConsoleManager.h"

namespace
{
	TAutoConsoleVariable<int32> CVarRDAnimals25(TEXT("rd.Animals25"), 1,
		TEXT("The squares' pigeons, dog and cats made in Blender (1: SquareAnimals25), or list 24's stand-ins (0); the square's animals are made anew"));
	TAutoConsoleVariable<int32> CVarRDAnimals25Shift(TEXT("rd.Animals25Shift"), 0,
		TEXT("The square animals' coats taken in turn from this many on (tests: every coat seen over rebuilds)"));
}

bool RDAnimals25On() { return CVarRDAnimals25.GetValueOnGameThread() != 0; }
int32 RDAnimals25Shift() { return CVarRDAnimals25Shift.GetValueOnGameThread(); }

int32 ARDSquareLife24::Animals25KeyNow() { return (RDAnimals25On() ? 1 : 0) + 2 * FMath::Max(RDAnimals25Shift(), 0); }

TArray<int32> ARDSquareLife24::Defs25(int32 Kind) const
{
	TArray<int32> Out;
	const ARDDungeonGenerator* G = Gen.Get();
	if (!G || !RDAnimals25On()) return Out;
	for (int32 I = 0; I < G->SquareAnimals25.Num(); ++I)
	{
		const FRDSquareAnimal25& D = G->SquareAnimals25[I];
		if (D.Kind == Kind && D.Mesh && D.Idle) Out.Add(I);
	}
	return Out;
}

int32 ARDSquareLife24::PickDef25(const TArray<int32>& Defs, int32 Nth) const
{
	if (Defs.Num() == 0) return -1;
	const uint32 Base = HashCombine(TownSeed ^ 0xA2525u, (uint32)Defs[0] * 2654435761u);
	const int32 K = (int32)((Base + (uint32)FMath::Max(Nth, 0) + (uint32)FMath::Max(RDAnimals25Shift(), 0)) % (uint32)Defs.Num());
	return Defs[K];
}

void ARDSquareLife24::Apply25(FRDSquareAnimal24& A, int32 Def)
{
	const ARDDungeonGenerator* G = Gen.Get();
	if (!G || !G->SquareAnimals25.IsValidIndex(Def) || !A.Body) return;
	const FRDSquareAnimal25& D = G->SquareAnimals25[Def];
	A.Def25 = Def;
	A.Sit = D.Sit; A.Flee = D.Flee; A.TakeOff = D.TakeOff; A.Fly = D.Fly;
	if (!A.Run) A.Run = D.Run;
	// (its coat on every slot; none: the mesh's own, not the stand-in pigeon's grey-blue)
	A.Body->EmptyOverrideMaterials();
	if (D.Material) for (int32 K = 0; K < A.Body->GetNumMaterials(); ++K) A.Body->SetMaterial(K, D.Material);
	A.Body->ComponentTags.AddUnique(FName(*FString::Printf(TEXT("RDAnimal25.%s"), *D.Name.ToString())));
}

TArray<FString> ARDSquareLife24::Animal25Lines() const
{
	TArray<FString> Out;
	const ARDDungeonGenerator* G = Gen.Get(); const ARDSection* S = Section.Get();
	for (int32 I = 0; I < Animals.Num(); ++I)
	{
		const FRDSquareAnimal24& A = Animals[I];
		const FRDSquareAnimal25* D = G && G->SquareAnimals25.IsValidIndex(A.Def25) ? &G->SquareAnimals25[A.Def25] : nullptr;
		// (the ground under it: its own height but in a flight (state 3), whose arc is over the ground there)
		const float Ground = A.State == 3 && S ? S->CrowdGroundZ24(FVector2D(A.Pos)) : A.Pos.Z;
		FString Feet;
		if (D && A.Body)
			for (const FName& F : D->Feet)
			{
				if (A.Body->GetBoneIndex(F) == INDEX_NONE) continue;
				const float Dz = A.Body->GetSocketLocation(F).Z - Ground - D->FootZ * A.Scale;
				Feet += FString::Printf(TEXT("%s%s:%.2f"), Feet.IsEmpty() ? TEXT("") : TEXT(","), *F.ToString(), Dz);
			}
		const float Pos = A.Body ? A.Body->GetPosition() : -1.f;
		// (drawn in the last half second: a body ticks its clip only where it is drawn (OnlyTickPoseWhenRendered), so a test reads clips there)
		const bool bDrawn = A.Body && A.Body->IsVisible() && A.Body->WasRecentlyRendered(0.5f);
		Out.Add(FString::Printf(TEXT("%d|%d|%d|%s|%s|%.3f|%d|%s|%.0f|%.0f|%.0f|%.1f|%.0f|%d"), I, A.Kind, A.State, D ? *D->Name.ToString() : TEXT("-"),
			A.Playing ? *A.Playing->GetName() : TEXT("-"), Pos, A.Scatters, Feet.IsEmpty() ? TEXT("-") : *Feet, A.Pos.X, A.Pos.Y, A.Pos.Z, Ground, A.PeakRise, bDrawn ? 1 : 0));
	}
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetAnimals25Lines() const
{
	return SquareLife24 ? SquareLife24->Animal25Lines() : TArray<FString>();
}
