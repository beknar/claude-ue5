// The user's list of 2026-12-19 (docs/improvements30.txt; the plan docs/improvements30_plan.md), PR 6: "In Vel Morrath, there is a floating
// block by the bell tower at night" (velmorrath1.png).
//   - GetSupports30: a support graph of the town's pieces in play. Every drawn mesh of the town's section (each instance of its instanced
//     components, each plain component) is a node with its drawn box; a node is on the ground when its box's foot is within
//     rd.Supports30GroundCm of the town's ground under its middle; a node touching (within the gap) a node that is supported is supported.
//     What is left are groups resting on nothing: named by their mesh and component, with their place, foot and the ground under them.
//     Pieces meant to hang free are excused by name (rd.Supports30Excuse) and listed as such. Closed Structures' insides lifted 20 km up
//     (rd.Far30) are counted apart.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDClutter26.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList30d, Log, All);

static TAutoConsoleVariable<float> CVarRDSupports30GroundCm(TEXT("rd.Supports30GroundCm"), 80.f,
	TEXT("The list of 2026-12-19, PR 6: a town piece whose drawn box's foot is within this of the town's ground under its middle stands on the ground (GetSupports30)"));
static TAutoConsoleVariable<FString> CVarRDSupports30Excuse(TEXT("rd.Supports30Excuse"), TEXT("Chandelier,Lantern,Banner,Flag,Rope,Chain"),
	TEXT("The list of 2026-12-19, PR 6: pieces meant to hang free, by a part of their mesh's name (GetSupports30 lists them apart)"));

static TAutoConsoleVariable<int32> CVarRDSupports30(TEXT("rd.Supports30"), 1,
	TEXT("The list of 2026-12-19, PR 6: 1 list 26's chimney stacks on their house's ridge by the roof's own rule (a square house's ridge along its "
		 "door's way); 0 as before (a square house's stack along X, at the ridge's height over the slope). Laid again with the town"));
bool RDSupports30On() { return CVarRDSupports30.GetValueOnGameThread() != 0; }

namespace
{
	struct FRDS30Node
	{
		FBox Box;
		const UStaticMeshComponent* Comp = nullptr;
		int32 Inst = -1;
		bool bGround = false, bSupported = false, bExcused = false;
		bool bLeaf = false;          // (supported, passing it to nothing: an excused hanging piece, a slab over the whole town)
		int32 Group = -1;
	};
	FORCEINLINE FIntPoint RDS30Cell(double X, double Y) { return FIntPoint(FMath::FloorToInt32(X / 400.0), FMath::FloorToInt32(Y / 400.0)); }
}

TArray<FString> ARDDungeonGenerator::GetSupports30(float GapCm, int32 MaxLines) const
{
	TArray<FString> Out;
	const ARDSection* S = GetSection(FIntPoint::ZeroValue);
	if (!S) { Out.Add(TEXT("error|no town section")); return Out; }
	const double Base = S->GetActorLocation().Z;
	const float GroundTol = CVarRDSupports30GroundCm.GetValueOnGameThread();
	TArray<FString> Excuse; CVarRDSupports30Excuse.GetValueOnGameThread().ParseIntoArray(Excuse, TEXT(","), true);
	TArray<FRDS30Node> N;
	int32 Far = 0;
	// (the town's section and list 26's clutter (its chimneys, ivy, planks: an actor of its own, laid over the section's pieces))
	TInlineComponentArray<UStaticMeshComponent*> Comps(S);
	if (Clutter26) { TInlineComponentArray<UStaticMeshComponent*> Cc(Clutter26.Get()); Comps.Append(Cc); }
	auto Add = [&](const UStaticMeshComponent* C, int32 I, const FBox& B)
	{
		if (!B.IsValid || B.GetSize().GetMax() < 2.0 || B.GetSize().ContainsNaN()) return;
		if (B.Min.Z > Base + 500000.0) { ++Far; return; }          // (Closed Structures' insides, 20 km up)
		FRDS30Node X; X.Box = B; X.Comp = C; X.Inst = I;
		const FString Mn = C->GetStaticMesh() ? C->GetStaticMesh()->GetName() : FString();
		for (const FString& E : Excuse) if (Mn.Contains(E)) { X.bExcused = true; break; }
		const FVector Ctr = B.GetCenter();
		X.bGround = B.Min.Z <= Base + S->GetTownLiftAt(Ctr) + GroundTol;
		N.Add(X);
	};
	for (const UStaticMeshComponent* C : Comps)
	{
		if (!C || !C->GetStaticMesh() || !C->IsVisible() || C->bHiddenInGame) continue;
		const FBox Mb = C->GetStaticMesh()->GetBoundingBox();
		if (const UInstancedStaticMeshComponent* I = Cast<UInstancedStaticMeshComponent>(C))
		{
			for (int32 K = 0; K < I->GetInstanceCount(); ++K)
			{
				FTransform T; if (!I->GetInstanceTransform(K, T, true)) continue;
				if (T.GetScale3D().GetAbsMin() < 1e-3) continue;          // (hidden by a zero scale)
				Add(C, K, Mb.TransformBy(T));
			}
		}
		else Add(C, -1, C->Bounds.GetBox());
	}
	// ---- the grid, then the supported grown from the ground (and the excused hanging pieces treated as held)
	TMap<FIntPoint, TArray<int32>> Grid;
	for (int32 I = 0; I < N.Num(); ++I)
	{
		const FIntPoint A = RDS30Cell(N[I].Box.Min.X - GapCm, N[I].Box.Min.Y - GapCm), B = RDS30Cell(N[I].Box.Max.X + GapCm, N[I].Box.Max.Y + GapCm);
		// (a box over more than 4096 cells (Heaven's dome, the town's ground): left out of the grid, so it supports nothing (its box would
		// touch every piece in the town); itself counted as on the ground)
		if ((int64)(B.X - A.X + 1) * (B.Y - A.Y + 1) > 4096) { N[I].bGround = true; N[I].bLeaf = true; continue; }
		for (int32 X = A.X; X <= B.X; ++X) for (int32 Y = A.Y; Y <= B.Y; ++Y) Grid.FindOrAdd(FIntPoint(X, Y)).Add(I);
	}
	auto Touching = [&](int32 I, TFunctionRef<void(int32)> Fn)
	{
		const FBox Ei = N[I].Box.ExpandBy(GapCm);
		const FIntPoint A = RDS30Cell(Ei.Min.X, Ei.Min.Y), B = RDS30Cell(Ei.Max.X, Ei.Max.Y);
		for (int32 X = A.X; X <= B.X; ++X) for (int32 Y = A.Y; Y <= B.Y; ++Y)
			if (const TArray<int32>* L = Grid.Find(FIntPoint(X, Y))) for (const int32 J : *L) if (J != I && Ei.Intersect(N[J].Box)) Fn(J);
	};
	TArray<int32> Q;
	// (an excused hanging piece is supported but holds nothing up: a sack touching a lantern is not held by it (PR #314's review))
	for (FRDS30Node& X : N) if (X.bExcused) X.bLeaf = true;
	for (int32 I = 0; I < N.Num(); ++I) if (N[I].bGround || N[I].bExcused) { N[I].bSupported = true; if (!N[I].bLeaf) Q.Add(I); }
	while (Q.Num()) { const int32 I = Q.Pop(EAllowShrinking::No); Touching(I, [&](int32 J) { if (!N[J].bSupported) { N[J].bSupported = true; if (!N[J].bLeaf) Q.Add(J); } }); }
	// ---- the unsupported in groups touching each other
	int32 Groups = 0; TArray<int32> GroupSize;
	for (int32 I = 0; I < N.Num(); ++I)
	{
		if (N[I].bSupported || N[I].Group >= 0) continue;
		const int32 G = Groups++; GroupSize.Add(0); N[I].Group = G; Q.Add(I);
		while (Q.Num()) { const int32 K = Q.Pop(EAllowShrinking::No); ++GroupSize[G]; Touching(K, [&](int32 J) { if (!N[J].bSupported && N[J].Group < 0) { N[J].Group = G; Q.Add(J); } }); }
	}
	int32 NG = 0, NS = 0, NU = 0, NE = 0;
	for (const FRDS30Node& X : N) { NG += X.bGround; NS += X.bSupported; NU += !X.bSupported; NE += X.bExcused; }
	Out.Add(FString::Printf(TEXT("sum|%d|%d|%d|%d|%d|%d|%d|%.0f"), N.Num(), NG, NS, NU, Groups, NE, Far, Base));
	TArray<int32> Order; for (int32 I = 0; I < N.Num(); ++I) if (!N[I].bSupported) Order.Add(I);
	Order.Sort([&](int32 A, int32 B) { return GroupSize[N[A].Group] != GroupSize[N[B].Group] ? GroupSize[N[A].Group] > GroupSize[N[B].Group] : N[A].Group < N[B].Group; });
	UWorld* W = GetWorld();
	int32 Lines = 0;
	for (const int32 I : Order)
	{
		if (Lines++ >= MaxLines) break;
		const FRDS30Node& X = N[I];
		const FVector C = X.Box.GetCenter(), Sz = X.Box.GetSize();
		const float Ground = Base + S->GetTownLiftAt(C);
		// (what stands under its middle: a trace down from its foot)
		FString Below = TEXT("-"); float BelowZ = -1e9f;
		if (W)
		{
			FHitResult H; FCollisionQueryParams Qp(TEXT("RDSupports30"), true);
			if (W->LineTraceSingleByChannel(H, FVector(C.X, C.Y, X.Box.Min.Z - 1.0), FVector(C.X, C.Y, X.Box.Min.Z - 5000.0), ECC_Visibility, Qp))
			{ BelowZ = H.ImpactPoint.Z; Below = H.GetComponent() ? H.GetComponent()->GetName() : TEXT("?"); }
		}
		Out.Add(FString::Printf(TEXT("uns|%d|%d|%s|%s|%d|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%s|%.0f"), X.Group, GroupSize[X.Group], *X.Comp->GetName(),
			X.Comp->GetStaticMesh() ? *X.Comp->GetStaticMesh()->GetName() : TEXT("-"), X.Inst, C.X, C.Y, C.Z, X.Box.Min.Z, Ground, Sz.X, Sz.Y, Sz.Z, *Below, BelowZ));
	}
	int32 Ex = 0;
	for (const FRDS30Node& X : N)
	{
		if (!X.bExcused || Ex++ >= MaxLines) continue;
		const FVector C = X.Box.GetCenter();
		Out.Add(FString::Printf(TEXT("exc|%s|%s|%d|%.0f|%.0f|%.0f"), *X.Comp->GetName(), X.Comp->GetStaticMesh() ? *X.Comp->GetStaticMesh()->GetName() : TEXT("-"), X.Inst, C.X, C.Y, C.Z));
	}
	UE_LOG(LogRDList30d, Log, TEXT("RDSUPPORTS30 %s: %d nodes, %d on the ground, %d unsupported in %d groups, %d excused, %d far"), *TownName, N.Num(), NG, NU, Groups, NE, Far);
	return Out;
}
