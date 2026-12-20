// The user's list of 2026-12-19 (docs/improvements30.txt; the plan docs/improvements30_plan.md), PR 5: every building in the wilds with a
// way in and an inside.
//   - "There are small houses in the forest that are half the scale of the player ... there is no way to get into the house and looks like a
//     facade with no internals": the hermit's hut (poi.json "house|1|0|0.6|...") was laid at 0.6 of the house's table scale (0.48 of the
//     mesh), under FitWildHouse's 0.75, so it got its doors shut by their leaves and no inside (RDWild10.cpp). With rd.Houses30 a house of
//     the wild houses' table laid at under its table scale is laid at it (LayWildPiece): its doors, floor, furniture, lamp and Closed
//     Structures room as a village's; what the place lays round it in a ring (its woodpile) is put past the house's reach.
//   - The scenery's houses (scenery13.json's mill pond, scorched farmstead, trapline cabin, charcoal hearth, grouse butts: "p=house;h=<m>")
//     were laid by height as plain pieces, never through FitWildHouse: shut facades. With rd.Houses30 a part of a house laid so is laid as
//     "wild=1;s=1" (the places' table, its doors and inside), its material kept (the scorched farmstead's burnt). Excused: a part sunk a
//     metre or more (the ash-buried town's houses, under the ash to their eaves by design), listed by the census as such.
//     The house so laid stands where the place's other pieces, uses, people and hazards are not (PR #313's review: at its table's scale
//     it is 11 m high, not 4 to 6.5, and the pieces measured round the small one stood in it, or FitWildHouse took them away): laid once
//     every other part stands, moved out from its part's point along the way from the place's middle until its footprint and 1.5 m round
//     it meet none of them, no water and no slope over 3 m (Houses30Spot); laid by height as before where none is clear within 30 m or the
//     place laid a rise. It is laid with the mesh already drawn: the place's other draws keep their order (its other pieces stand where they
//     stood with the switch at 0). Not a part lifted, stretched, tilted, hidden, far, on the shore or instanced.
//   - rd.Houses30 0: the houses as laid before (and the same draws).
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "HAL/IConsoleManager.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList30c, Log, All);

static TAutoConsoleVariable<int32> CVarRDHouses30(TEXT("rd.Houses30"), 1,
	TEXT("The list of 2026-12-19, PR 5: 1 = a wild house laid under its table scale (the hermit's hut at 0.6) laid at it, with its doors and inside, and the scenery's houses laid by height laid as the places' houses (a part sunk 1 m or more excused); 0 = as before. Chunks made after the change"));

bool RDHouses30On() { return CVarRDHouses30.GetValueOnGameThread() != 0; }

namespace
{
	/** the scenery's uses, people and hazards (x, y, radius in metres) while its parts are laid (RDWildScenery13.cpp sets them) */
	TArray<FVector> GRDH30Keep;
	/** each scenery house laid at its table's scale: how far it was moved (m), and whether a spot was clear */
	TMap<TWeakObjectPtr<const UStaticMeshComponent>, FVector2D> GRDH30Moved;

	/** the boxes (cm, the world's) of a record's pieces: a plain piece's bounds, each instance of an instanced one; Skip left out */
	void RDH30Boxes(const TArray<TWeakObjectPtr<UPrimitiveComponent>>& Comps, const UPrimitiveComponent* Skip, TArray<FBox>& Out)
	{
		for (const TWeakObjectPtr<UPrimitiveComponent>& W : Comps)
		{
			const UPrimitiveComponent* Pc = W.Get();
			if (!Pc || Pc == Skip || !Pc->IsVisible()) continue;
			if (const UInstancedStaticMeshComponent* Ic = Cast<UInstancedStaticMeshComponent>(Pc))
			{
				if (!Ic->GetStaticMesh()) continue;
				const FBox Mb = Ic->GetStaticMesh()->GetBoundingBox();
				for (int32 I = 0; I < Ic->GetInstanceCount(); ++I) { FTransform T; if (Ic->GetInstanceTransform(I, T, true)) Out.Add(Mb.TransformBy(T)); }
			}
			else if (Cast<UStaticMeshComponent>(Pc)) Out.Add(Pc->Bounds.GetBox());
		}
	}

	/** a footprint L0..L1 (cm, the house's own frame) at P (cm) turned by Yaw, grown by Margin: the boxes and kept points it meets */
	int32 RDH30Hits(const FVector2D& P, float Yaw, const FVector2D& L0, const FVector2D& L1, float Margin, const TArray<FBox>& Boxes, const TArray<FVector>& Keep, int32* KeepHits = nullptr)
	{
		const float Cy = FMath::Cos(FMath::DegreesToRadians(Yaw)), Sy = FMath::Sin(FMath::DegreesToRadians(Yaw));
		auto Loc = [&](double X, double Y) { const double Dx = X - P.X, Dy = Y - P.Y; return FVector2D(Dx * Cy + Dy * Sy, -Dx * Sy + Dy * Cy); };
		int32 N = 0;
		for (const FBox& B : Boxes)
		{
			FVector2D Lo(1e12, 1e12), Hi(-1e12, -1e12);
			for (int32 K = 0; K < 4; ++K) { const FVector2D L = Loc(K & 1 ? B.Max.X : B.Min.X, K & 2 ? B.Max.Y : B.Min.Y); Lo = FVector2D(FMath::Min(Lo.X, L.X), FMath::Min(Lo.Y, L.Y)); Hi = FVector2D(FMath::Max(Hi.X, L.X), FMath::Max(Hi.Y, L.Y)); }
			if (Lo.X < L1.X + Margin && Hi.X > L0.X - Margin && Lo.Y < L1.Y + Margin && Hi.Y > L0.Y - Margin) ++N;
		}
		int32 Nk = 0;
		for (const FVector& Kp : Keep)
		{
			const FVector2D L = Loc(Kp.X * 100.0, Kp.Y * 100.0); const float R = Kp.Z * 100.f + Margin;
			if (L.X > L0.X - R && L.X < L1.X + R && L.Y > L0.Y - R && L.Y < L1.Y + R) ++Nk;
		}
		if (KeepHits) *KeepHits = Nk;
		return N + Nk;
	}
}

void RDHouses30Keep(const TArray<FVector>& Pts) { GRDH30Keep = Pts; }
void RDHouses30Note(const UStaticMeshComponent* Sm, float MovedM, bool bSpot)
{
	for (auto It = GRDH30Moved.CreateIterator(); It; ++It) if (!It.Key().IsValid()) It.RemoveCurrent();
	GRDH30Moved.Add(Sm, FVector2D(MovedM, bSpot ? 1.f : 0.f));
}

namespace
{
	const FRDWildHouse* RDH30House(const ARDDungeonGenerator* G, const UStaticMesh* M)
	{
		if (!G || !M) return nullptr;
		return G->WildHouses.FindByPredicate([M](const FRDWildHouse& X) { return X.Mesh == M; });
	}
}

/** LayWildPiece asks it: the scale a piece is laid at (its table's own scale apart) */
float RDHouses30Scale(const ARDDungeonGenerator* G, const UStaticMesh* M, float Scale)
{
	if (!RDHouses30On() || !G || !G->bWildHouseInsides || Scale >= 1.f || !RDH30House(G, M)) return Scale;
	UE_LOG(LogRDList30c, Verbose, TEXT("RDHOUSES30 %s laid at its table scale, not %.2f"), *M->GetName(), Scale);
	return 1.f;
}

/** RDWildRuin12.cpp's parts ask it: a part of the places' houses laid by height laid as "wild=1;s=1" instead (not one sunk 1 m or more) */
bool RDHouses30Part(const FString& Prefix, float Sink)
{
	return RDHouses30On() && Prefix == TEXT("house") && Sink < 100.f;
}

/** SpawnWildPoi asks it: a ring's radius (m) round the place's point kept past a house laid there */
float RDHouses30Ring(const UStaticMeshComponent* House, const FVector2D& PoiAtM, float RingM)
{
	if (!RDHouses30On() || !House || RingM <= 0.f) return RingM;
	const FBoxSphereBounds B = House->Bounds;
	const float Reach = FVector2D(B.BoxExtent.X, B.BoxExtent.Y).Size() / 100.f + FVector2D(B.Origin.X / 100.f - PoiAtM.X, B.Origin.Y / 100.f - PoiAtM.Y).Size();
	return FMath::Max(RingM, Reach + 1.5f);
}

bool ARDDungeonGenerator::Houses30Spot(const UStaticMesh* M, const FVector2D& Want, const FVector2D& O, float Yaw0, float Yaw, const TArray<TWeakObjectPtr<UPrimitiveComponent>>& Comps, FVector2D& Out, float& MovedM) const
{
	if (!M || !Wild) return false;
	const float* Ks = WildPieceScale.Find(FName(*M->GetName()));
	const float S = RDHouses30Scale(this, M, 1.f) * (Ks ? *Ks : 1.f);
	const FBox B = M->GetBoundingBox();
	const FVector2D L0(B.Min.X * S, B.Min.Y * S), L1(B.Max.X * S, B.Max.Y * S);
	TArray<FBox> Boxes; RDH30Boxes(Comps, nullptr, Boxes);
	const float Cy = FMath::Cos(FMath::DegreesToRadians(Yaw)), Sy = FMath::Sin(FMath::DegreesToRadians(Yaw));
	auto Ground = [&](const FVector2D& P)
	{
		// (no water under it; its ground within 3 m over its footprint)
		float Lo = 1e9f, Hi = -1e9f;
		for (int32 I = 0; I < 3; ++I) for (int32 J = 0; J < 3; ++J)
		{
			const FVector2D Lp(FMath::Lerp(L0.X, L1.X, I * 0.5f), FMath::Lerp(L0.Y, L1.Y, J * 0.5f));
			const FVector2D Wp = P + FVector2D(Lp.X * Cy - Lp.Y * Sy, Lp.X * Sy + Lp.Y * Cy);
			FRDWSample Q; Wild->Sample(Wp.X / 100.0, Wp.Y / 100.0, Q, false);
			if (Q.WaterKind != 0) return false;
			const float Z = WildGroundZ(FVector(Wp.X, Wp.Y, 0.0)); Lo = FMath::Min(Lo, Z); Hi = FMath::Max(Hi, Z);
		}
		return Hi - Lo <= 300.f;
	};
	FVector2D Dir = Want - O;
	if (Dir.Size() < 1.0) Dir = FVector2D(-FMath::Cos(FMath::DegreesToRadians(Yaw0)), -FMath::Sin(FMath::DegreesToRadians(Yaw0)));
	Dir.Normalize();
	const FVector2D W0 = Want * 100.0;
	static const int32 Turns[] = { 0, 1, -1, 2, -2, 3, -3, 4, -4, 5, -5, 6 };
	for (float D = 0.f; D <= 3000.f; D += 50.f)
		for (int32 T : Turns)
		{
			if (D == 0.f && T != 0) continue;
			const float A = FMath::DegreesToRadians(T * 30.f);
			const FVector2D Dd(Dir.X * FMath::Cos(A) - Dir.Y * FMath::Sin(A), Dir.X * FMath::Sin(A) + Dir.Y * FMath::Cos(A));
			const FVector2D P = W0 + Dd * D;
			if (RDH30Hits(P, Yaw, L0, L1, 150.f, Boxes, GRDH30Keep) == 0 && Ground(P)) { Out = P / 100.0; MovedM = D / 100.f; return true; }
		}
	return false;
}

TArray<FString> ARDDungeonGenerator::GetHouses30Lines(float X, float Y, float RadiusM) const
{
	// (PR #313's review) "...|<moved m>|<spot 1, by height 0, -1 not a scenery's>|<pieces of its place it meets>|<uses it covers>" at the
	// end of each piece's line; "place|<id>|<name>|<pieces>|<sum x>|<sum y>" for each scenery within the radius: its pieces other than
	// its houses (instances each), their places summed (cm), to compare with the switch at 0
	// "piece|<mesh>|<x>|<y>|<z>|<scale>|<inside 0/1>|<doors>|<door height cm>|<floor z>|<room hx>|<hy>|<yaw>|<sunk cm>" for every laid
	// component of the places' house pieces within the radius; "house|..." the house records themselves (GetWildHouseLines' line)
	TArray<FString> Out;
	TArray<UStaticMesh*> Ms; WildPiecesOf(TEXT("house"), Ms);
	for (const FRDWildHouse& H : WildHouses) if (H.Mesh) Ms.AddUnique(H.Mesh);
	const FVector2D C0(X * 100.0, Y * 100.0);
	for (const auto& Kv : WildChunks)
	{
		const ARDWildChunk* C = Kv.Value;
		if (!IsValid(C)) continue;
		for (const UStaticMeshComponent* Sm : C->PlaceProps)
		{
			if (!IsValid(Sm) || !Sm->GetStaticMesh() || !Ms.Contains(Sm->GetStaticMesh())) continue;
			const FVector L = Sm->GetComponentLocation();
			if (FVector2D::Distance(FVector2D(L.X, L.Y), C0) > RadiusM * 100.f) continue;
			const FRDWildHouse* Hd = RDH30House(this, Sm->GetStaticMesh());
			const float Sc = Sm->GetComponentScale().X;
			float DoorH = 0.f;
			if (Hd) for (const FRDWildHouseDoor& D : Hd->Doors) if (D.Leaf) DoorH = FMath::Max(DoorH, D.Leaf->GetBoundingBox().GetSize().Z * Sc);
			const ARDWildChunk::FHouse* Rec = C->Houses.FindByPredicate([&](const ARDWildChunk::FHouse& H)
				{ return H.Of == Sm->GetStaticMesh()->GetName() && FVector2D::Distance(FVector2D(H.C.X, H.C.Y), FVector2D(L.X, L.Y)) < 50.f; });
			const float Ground = WildGroundZ(L);
			// (the pieces of its own place it meets, measured on their boxes against its mesh's footprint, and the place's uses inside it)
			int32 Hits = -1, UsesIn = 0;
			for (const FRuinLaid& X0 : WildSceneryLaid)
			{
				if (!X0.Comps.ContainsByPredicate([Sm](const TWeakObjectPtr<UPrimitiveComponent>& W) { return W.Get() == Sm; })) continue;
				TArray<FBox> Bx; RDH30Boxes(X0.Comps, Sm, Bx);
				const FBox Mb = Sm->GetStaticMesh()->GetBoundingBox();
				TArray<FVector> Us;
				for (const FSceneryUse& U : WildSceneryUses) if (U.Id == X0.Id) Us.Add(FVector(U.At.X / 100.0, U.At.Y / 100.0, 0.0));
				Hits = RDH30Hits(FVector2D(L.X, L.Y), Sm->GetComponentRotation().Yaw, FVector2D(Mb.Min.X, Mb.Min.Y) * Sc, FVector2D(Mb.Max.X, Mb.Max.Y) * Sc, 0.f, Bx, Us, &UsesIn);
				Hits -= UsesIn;
			}
			const FVector2D* Mv = GRDH30Moved.Find(Sm);
			Out.Add(FString::Printf(TEXT("piece|%s|%.0f|%.0f|%.0f|%.3f|%d|%d|%.0f|%.0f|%.0f|%.0f|%.1f|%.0f|%.1f|%d|%d|%d"), *Sm->GetStaticMesh()->GetName(), L.X, L.Y, L.Z, Sc,
				Rec ? 1 : 0, Rec ? Rec->Doors : 0, DoorH, Rec ? Rec->FloorZ : 0.f, Rec ? Rec->H.X : 0.f, Rec ? Rec->H.Y : 0.f, Sm->GetComponentRotation().Yaw, Ground - L.Z,
				Mv ? Mv->X : 0.f, Mv ? (int32)Mv->Y : -1, Hits, UsesIn));
		}
	}
	for (const FRuinLaid& X0 : WildSceneryLaid)
	{
		if (FVector2D::Distance(X0.At, FVector2D(X, Y)) > RadiusM) continue;
		int32 N = 0; double Sx = 0.0, Sy = 0.0;
		for (const TWeakObjectPtr<UPrimitiveComponent>& W : X0.Comps)
		{
			const UPrimitiveComponent* Pc = W.Get();
			const UStaticMeshComponent* Sc0 = Cast<UStaticMeshComponent>(Pc);
			if (!Pc || (Sc0 && Ms.Contains(Sc0->GetStaticMesh()))) continue;
			if (const UInstancedStaticMeshComponent* Ic = Cast<UInstancedStaticMeshComponent>(Pc))
			{
				for (int32 I = 0; I < Ic->GetInstanceCount(); ++I) { FTransform T; if (Ic->GetInstanceTransform(I, T, true)) { ++N; Sx += T.GetLocation().X; Sy += T.GetLocation().Y; } }
				continue;
			}
			++N; Sx += Pc->GetComponentLocation().X; Sy += Pc->GetComponentLocation().Y;
		}
		Out.Add(FString::Printf(TEXT("place|%d|%s|%d|%.0f|%.0f"), X0.Id, *X0.Name, N, Sx, Sy));
	}
	return Out;
}
