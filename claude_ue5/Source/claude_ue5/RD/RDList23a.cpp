// The list of 2026-12-03 (the second) (docs/improvements23.txt, its plan docs/improvements23_plan.md), PR 1:
//   - "the chapel before the dungeon entrance has pews that are far larger than any pews": Vel Morrath's cathedral nave was furnished twice
//     (its room is a Chapel: Furnish's chapel laid an altar and rows of pews toward one wall, then the cathedral's own pass laid rows of
//     Cathedral.Pew, scaled by 892 to 4.5 m long and 2.2 times a pew's height, over them: each room's footprints are reset, so nothing
//     refused the second set). Now the chapel furnishing of the nave runs dry (RDSection.cpp: its two candle draws still made, so every
//     later container of the town keeps its place), and this pass lays one set: the pews at the mesh's own size (892 pews), two or three to
//     a row each side of the aisle, all facing an altar at the nave's front (the choir's end), cross aisles at the side doors and two tiles
//     clear along each side wall; recorded in Chapels15 (GetChapelPews15). rd.Pews23 0 lays the two sets of before.
#include "RD/RDSection.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDTown.h"
#include "HAL/IConsoleManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Misc/ScopeExit.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList23a, Log, All);

static TAutoConsoleVariable<int32> CVarRDPews23(TEXT("rd.Pews23"), 1,
	TEXT("The list of 2026-12-03 (the second), PR 1: 1 = the cathedral's nave furnished once, its pews at their own size before an altar at its front (a town built after it changes); 0 = the chapel's and the cathedral's sets of before"));
bool RDPews23() { return CVarRDPews23.GetValueOnGameThread() != 0; }

static const FIntPoint RDL23aDir4[4] = { FIntPoint(-1, 0), FIntPoint(1, 0), FIntPoint(0, -1), FIntPoint(0, 1) };

int32 ARDSection::CathedralNave23(int32 BI, const FVector& In_)
{
	if (!Generator || !TownBlds.IsValidIndex(BI) || TownBlds[BI].Rooms.Num() < 3) return 0;
	const FTownBld& B = TownBlds[BI];
	const int32 RN = B.Rooms[1];
	if (!Rooms.IsValidIndex(RN)) return 0;
	const FRoom& Nv = Rooms[RN];
	const float S = Generator->TileSize;
	const FVector Along(In_.Y, -In_.X, 0.f);
	const FVector L0 = TileWorld(Nv.Lane);
	// (the nave's tile middles along the way in (A: from the door's end to the choir's) and across it (W))
	float A0 = MAX_flt, A1 = -MAX_flt, W0 = MAX_flt, W1 = -MAX_flt;
	for (const FIntPoint& Cn : { Nv.Min, Nv.Max - FIntPoint(1, 1) })
	{
		const FVector D = TileWorld(Cn) - L0;
		const float A = FVector::DotProduct(D, In_), W = FVector::DotProduct(D, Along);
		A0 = FMath::Min(A0, A); A1 = FMath::Max(A1, A); W0 = FMath::Min(W0, W); W1 = FMath::Max(W1, W);
	}
	FChapel15 Ch; Ch.Room = RN;
	FurnRoom = RN;
	ON_SCOPE_EXIT { FurnRoom = -1; };
	// ---- the altar at the nave's front: on the aisle a tile before the choir's wall, its front to the door; the tile row between it and the
	// wall (the choir's door) and the row before it are kept clear, so the way to the choir goes round it
	const FVector Altar = L0 + In_ * (A1 - S);
	const float AltarYaw = (-In_).Rotation().Yaw;
	if (const FRDPiece* Al = Pc(TEXT("Altar")))
	{
		if (AddPieceAt(TEXT("Altar"), Altar, AltarYaw))
		{
			MarkBlocked(Altar, AltarYaw, FVector2D(Al->Size.X, Al->Size.Y), true);
			for (int32 K = -1; K <= 1; K += 2)
			{
				// (the chapel's candles on it, at a fixed turn: no draw from the plan's stream)
				const FVector Cp = Altar + Along * (K * 50.f) + FVector(0, 0, Al->Size.Z);
				AddPieceAt(TEXT("Candles"), Cp, AltarYaw + K * 35.f, 1.f, true);
				AddEffect(TEXT("CandleFire"), Cp + FVector(0, 0, 18), 1.f);
				AddLight(Cp + FVector(0, 0, 45), FLinearColor(1.f, 0.62f, 0.32f), 30.f, 700.f, false, 0.12f);
			}
		}
	}
	Ch.Altar = Altar;
	// ---- the pews: rows across the nave either side of the aisle, all facing the altar (the piece's front, its seat, +X: 892)
	const FRDPiece* Pp = Pc(TEXT("Cathedral.Pew"));
	int32 Pews = 0;
	if (Pp)
	{
		const float Dep = FMath::Max((float)Pp->Size.X, 30.f), Len = FMath::Max((float)Pp->Size.Y, 60.f);
		const float Pitch = FMath::Max(Dep + 50.f, 95.f);          // (a pew and the knee room before the next)
		const float Aisle = S * 0.5f + 30.f;                         // (the aisle's lane tile and LaneFree's margin)
		// (two tiles kept clear along each side wall: the way to the side aisles' doors)
		const float Reach = FMath::Min(-W0, W1) - 1.5f * S - 15.f;
		const int32 Per = FMath::Clamp(FMath::FloorToInt((Reach - Aisle + 10.f) / (Len + 10.f)), 0, 3);
		// (the first row clear of the door's row; the last clear of the two rows before the altar's)
		const float AFirst = A0 + S * 0.5f + Dep * 0.5f + 20.f, ALast = A1 - S * 2.5f - Dep * 0.5f - 20.f;
		// (a cross aisle at each door in a side wall: the door's tile row free across the nave)
		TArray<float> CrossA;
		for (int32 X = Nv.Min.X; X < Nv.Max.X; ++X)
			for (int32 Y = Nv.Min.Y; Y < Nv.Max.Y; ++Y)
				for (int32 Side = 0; Side < 4; ++Side)
				{
					const FIntPoint T(X, Y), Nb = T + RDL23aDir4[Side];
					if (In(Nb) && Owner[Idx(Nb)] == RN) continue;
					if (!DoorEdges.Contains(EdgeKey(T, Nb))) continue;
					const FVector D = TileWorld(T) - L0;
					if (FMath::Abs(FVector::DotProduct(D, Along)) < S) continue;          // (the aisle's own doors, front and back)
					CrossA.Add(FVector::DotProduct(D, In_));
				}
		const float PewYaw = In_.Rotation().Yaw;
		for (float A = AFirst; A <= ALast + 1.f; A += Pitch)
		{
			if (CrossA.ContainsByPredicate([&](float Ca) { return FMath::Abs(A - Ca) < S * 0.5f + Dep * 0.5f + 20.f; })) continue;
			for (const float Sd : { -1.f, 1.f })
				for (int32 K = 0; K < Per; ++K)
				{
					const float Lat = Aisle + Len * 0.5f + K * (Len + 10.f);
					const FVector P = L0 + In_ * A + Along * (Sd * Lat);
					if (!AddPieceAt(TEXT("Cathedral.Pew"), P, PewYaw)) continue;
					MarkBlocked(P, PewYaw, FVector2D(Dep, Len), false);
					Ch.Pews.Add(FTransform(FRotator(0.f, PewYaw, 0.f), P));
					++Pews;
				}
		}
		UE_LOG(LogRDList23a, Log, TEXT("RDPEWS23 the cathedral's nave: %d pews (%.0f x %.0f cm, %d a row a side, rows every %.0f cm, %d cross aisles), the altar at (%.0f, %.0f)"),
			Pews, Len, Dep, Per, Pitch, CrossA.Num(), Altar.X, Altar.Y);
	}
	Chapels15.Add(Ch);
	return Pews;
}

// ================================================================================================ the structures' houses (a test's)
TArray<FString> ARDDungeonGenerator::GetWildSiteBoxes23(int32 Id) const
{
	// (the waystation, the trapper's cabin, the abandoned village and the witch's hut lay their houses at the wild houses' own scale now
	// (sites12.json s=1: the house part's 0.8 times the table's 0.8 had given 0.64, under FitWildHouse's 0.75, no door or inside); the
	// test reads every piece's box against the house's)
	TArray<FString> Out;
	const FRuinLaid* X = WildSitesLaid.FindByPredicate([&](const FRuinLaid& R) { return R.Id == Id; });
	if (!X) return Out;
	auto Line = [&](const UStaticMesh* M, const FTransform& T, bool bCol)
	{
		if (!M) return;
		const FBox Lb = M->GetBoundingBox();
		const FVector C = T.TransformPosition(Lb.GetCenter()), H = Lb.GetExtent() * T.GetScale3D().GetAbs();
		const FRotator Ro = T.Rotator();
		const bool bHouse = WildHouses.ContainsByPredicate([&](const FRDWildHouse& Hs) { return Hs.Mesh == M; });
		Out.Add(FString::Printf(TEXT("%s|%s|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%.1f|%.1f|%.1f|%d"), bHouse ? TEXT("house") : TEXT("piece"), *M->GetName(),
			C.X, C.Y, C.Z, H.X, H.Y, H.Z, Ro.Yaw, Ro.Pitch, Ro.Roll, bCol ? 1 : 0));
	};
	for (const TWeakObjectPtr<UPrimitiveComponent>& W : X->Comps)
	{
		const UStaticMeshComponent* Sm = Cast<UStaticMeshComponent>(W.Get());
		if (!Sm) continue;
		const bool bCol = Sm->GetCollisionEnabled() == ECollisionEnabled::QueryAndPhysics;
		if (const UInstancedStaticMeshComponent* Ic = Cast<UInstancedStaticMeshComponent>(Sm))
		{
			for (int32 I = 0; I < Ic->GetInstanceCount(); ++I)
			{
				FTransform T;
				if (Ic->GetInstanceTransform(I, T, true)) Line(Ic->GetStaticMesh(), T, bCol);
			}
			continue;
		}
		Line(Sm->GetStaticMesh(), Sm->GetComponentTransform(), bCol);
	}
	return Out;
}

FVector2D ARDDungeonGenerator::OffHouses23(const FRuinLaid& Rec, const FVector2D& From, const FVector2D& At) const
{
	struct FBx { FVector2D C; float Yaw; FVector2D H; };
	TArray<FBx> Hs;
	for (const TWeakObjectPtr<UPrimitiveComponent>& W : Rec.Comps)
	{
		const UStaticMeshComponent* Sm = Cast<UStaticMeshComponent>(W.Get());
		const UStaticMesh* M = Sm ? Sm->GetStaticMesh() : nullptr;
		if (!M || Cast<UInstancedStaticMeshComponent>(Sm) || !WildHouses.ContainsByPredicate([&](const FRDWildHouse& X) { return X.Mesh == M; })) continue;
		const FTransform T = Sm->GetComponentTransform();
		const FBox Lb = M->GetBoundingBox();
		const FVector C = T.TransformPosition(Lb.GetCenter()), H = Lb.GetExtent() * T.GetScale3D().GetAbs();
		Hs.Add({ FVector2D(C.X, C.Y) / 100.0, (float)T.Rotator().Yaw, FVector2D(H.X, H.Y) / 100.0 + FVector2D(1.5f, 1.5f) });
	}
	auto Inside = [&](const FVector2D& Q)
	{
		for (const FBx& B : Hs)
		{
			const FVector2D L = (Q - B.C).GetRotated(-B.Yaw);
			if (FMath::Abs(L.X) < B.H.X && FMath::Abs(L.Y) < B.H.Y) return true;
		}
		return false;
	};
	if (Hs.Num() == 0 || !Inside(At)) return At;
	const FVector2D D = (At - From).GetSafeNormal();
	if (D.IsNearlyZero()) return At;
	FVector2D Q = At;
	for (int32 K = 0; K < 80 && Inside(Q); ++K) Q += D * 0.5f;          // (40 m at most: past the widest house)
	return Q;
}
