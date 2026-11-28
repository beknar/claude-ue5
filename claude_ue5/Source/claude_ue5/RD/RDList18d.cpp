// The user's list of 2026-11-27 (docs/improvements18.txt; the plan docs/improvements18_plan.md), its fifth phase: "in the cities, the town
// gate looks the same as all the others. Have at least 20 different designs for the town gates that can be used when the town is generated
// for the first time in a game."
//   - Designs as data (SourceArt/list18/gates18.json, 951 gates): a frame (static parts across the wall's 4 m gap, standing in the length of
//     wall it replaces each side), a leaf (the parts of the one portcullis mover), its lift, its levers' place along the wall, and whether the
//     wall's stretched lintel stands over it (GateDesigns18).
//   - A game's towns take their gates from one permutation of the designs drawn from the game's world seed (GI->WildSeed, new each game): the
//     town of index i in the world's table the i-th, so the six cities' gates are six different designs, the same after every load and
//     whatever order she visits them in; Heaven from the modern designs the same way. rd.Gates18 0: the one gate of before.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDTown.h"
#include "RD/RDGameInstance.h"
#include "HAL/IConsoleManager.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList18d, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDGates18(TEXT("rd.Gates18"), 1, TEXT("The towns' gates of twenty designs, one a town for the game (1), or the one gate of before (0); a town laid after the change"));
}

int32 ARDDungeonGenerator::GateDesign18() const
{
	if (CVarRDGates18.GetValueOnGameThread() == 0 || !bWild || GateDesigns18.Num() == 0) return -1;
	if (GateDesignTest18 >= 0 && GateDesigns18.IsValidIndex(GateDesignTest18)) return GateDesignTest18;
	const bool bModern = TownPlan == 5;
	TArray<int32> Cand;
	for (int32 I = 0; I < GateDesigns18.Num(); ++I) if (GateDesigns18[I].bModern == bModern) Cand.Add(I);
	if (Cand.Num() == 0) return -1;
	// (the world's own seed: a fixed world's, else the game's (PR #150's review: WildSeedFixed was passed by); StartSeed in the editor)
	const URDGameInstance* GI = URDGameInstance::Of(const_cast<ARDDungeonGenerator*>(this));
	const uint32 Ws = WildSeedFixed != 0 ? (uint32)WildSeedFixed : GI && GI->WildSeed != 0 ? (uint32)GI->WildSeed : (uint32)StartSeed;
	FRandomStream R(HashCombine(Ws, 0x6A7Eu + (bModern ? 1u : 0u)));
	for (int32 I = Cand.Num() - 1; I > 0; --I) Cand.Swap(I, R.RandRange(0, I));
	const int32 Ti = bTownHome ? 0 : FMath::Max(0, WildTownIdx);
	return Cand[Ti % Cand.Num()];
}

const FRDGateDesign18* ARDDungeonGenerator::GateDesignOf18() const
{
	const int32 D = GateDesign18();
	return GateDesigns18.IsValidIndex(D) ? &GateDesigns18[D] : nullptr;
}

FString ARDDungeonGenerator::GetGate18() const
{
	// (tests: "<design index>|<id>|<frame parts>|<leaf parts>|<lift>|<wall cut>|<lintel>|<lever y>|<town index>|<world seed>")
	const int32 D = GateDesign18();
	const URDGameInstance* GI = URDGameInstance::Of(const_cast<ARDDungeonGenerator*>(this));
	if (!GateDesigns18.IsValidIndex(D)) return FString::Printf(TEXT("-1|-|0|0|0|0|0|0|%d|%d"), bTownHome ? 0 : WildTownIdx, GI ? GI->WildSeed : 0);
	const FRDGateDesign18& G = GateDesigns18[D];
	// (then "|<x>|<y>|<yaw>": the gate's frame on its wall, the town's own gate place when it has none; then "|<frame laid>|<leaf laid>": the designs
	// the town's wall and leaf were really laid for (PR #150's review: the cities' checks had read only this formula))
	FTransform Gw;
	const ARDSection* S = const_cast<ARDDungeonGenerator*>(this)->GetSection(FIntPoint::ZeroValue);
	const bool bGw = S && S->GateWallXf18(Gw);
	return FString::Printf(TEXT("%d|%s|%d|%d|%.0f|%.0f|%d|%.0f|%d|%d|%.1f|%.1f|%.2f"), D, *G.Id.ToString(), G.Frame.Num(), G.Leaf.Num(), G.Lift, G.WallCut, G.bLintel ? 1 : 0, G.LeverY,
		bTownHome ? 0 : WildTownIdx, GI ? GI->WildSeed : 0, bGw ? Gw.GetLocation().X : (S ? S->TownGate.X : 0.f), bGw ? Gw.GetLocation().Y : (S ? S->TownGate.Y : 0.f),
		bGw ? Gw.Rotator().Yaw : (S ? S->TownGateOut.Rotation().Yaw : 0.f)) + FString::Printf(TEXT("|%d|%d"), S ? S->GateLaid18 : -2, S ? S->LeafLaid18 : -2);
}

bool ARDSection::GateWallXf18(FTransform& Out) const
{
	// (g18c: the gate's frame on its wall: TownGate is a tile's point up to 1.2 m off the wall's line and TownGateOut one of the four ways,
	// while the wall's stretch through the gate can lie at an angle; the gap is cut along the wall about TownGate's foot on it, so a frame
	// and leaf laid at TownGate along TownGateOut stood skewed in the gap and left a slit beside one end (the gate of before too). The foot
	// on the wall, its way out the wall's outward normal, as the wall loop finds the gate's edge)
	if (TownBorder.Num() < 3 || TownGate.IsNearlyZero()) return false;
	FVector2D Mid2 = FVector2D::ZeroVector;
	for (const FVector2D& P : TownBorder) Mid2 += P;
	Mid2 /= TownBorder.Num();
	for (int32 I = 0, J = TownBorder.Num() - 1; I < TownBorder.Num(); J = I++)
	{
		const FVector2D A = TownBorder[J], B = TownBorder[I];
		const float Le = FVector2D::Distance(A, B);
		if (Le < 10.f) continue;
		const FVector2D Dir = (B - A) / Le;
		FVector2D Nin(-Dir.Y, Dir.X);
		if (FVector2D::DotProduct(Mid2 - (A + B) * 0.5f, Nin) < 0.f) Nin = -Nin;
		const double Dg = FMath::PointDistToSegment(FVector(TownGate.X, TownGate.Y, 0), FVector(A, 0.f), FVector(B, 0.f));
		const double Tg = FVector2D::DotProduct(FVector2D(TownGate.X, TownGate.Y) - A, Dir);
		// (the wall loop's own rule, the design's cut in it (PR #150's review: 202 here against up to 502 there))
		const FRDGateDesign18* Gd = Generator && Generator->bWild ? Generator->GateDesignOf18() : nullptr;
		const double GCut = 202.0 + (Gd ? FMath::Max(0.f, Gd->WallCut) : 0.f);
		if (Dg >= 120.0 || Tg <= GCut || Tg >= Le - GCut) continue;
		const FVector2D Foot = A + Dir * (float)Tg;
		Out = FTransform(FRotator(0.f, FMath::RadiansToDegrees(FMath::Atan2(-Nin.Y, -Nin.X)), 0.f), FVector(Foot.X, Foot.Y, TownGate.Z));
		return true;
	}
	return false;
}

void ARDSection::LayGateFrame18(const FTransform& GateT)
{
	// (the design's frame across the gap, in the gate's frame (its way out +X, along the wall Y): static pieces, laid with the wall)
	const FRDGateDesign18* D = Generator ? Generator->GateDesignOf18() : nullptr;
	if (!D) return;
	for (int32 K = 0; K < D->Frame.Num(); ++K) AddPiece(D->Frame[K], (D->FrameXf.IsValidIndex(K) ? D->FrameXf[K] : FTransform::Identity) * GateT);
}
