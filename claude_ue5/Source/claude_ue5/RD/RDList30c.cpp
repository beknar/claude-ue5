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
//   - rd.Houses30 0: the houses as laid before (and the same draws).
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList30c, Log, All);

static TAutoConsoleVariable<int32> CVarRDHouses30(TEXT("rd.Houses30"), 1,
	TEXT("The list of 2026-12-19, PR 5: 1 = a wild house laid under its table scale (the hermit's hut at 0.6) laid at it, with its doors and inside, and the scenery's houses laid by height laid as the places' houses (a part sunk 1 m or more excused); 0 = as before. Chunks made after the change"));

bool RDHouses30On() { return CVarRDHouses30.GetValueOnGameThread() != 0; }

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

TArray<FString> ARDDungeonGenerator::GetHouses30Lines(float X, float Y, float RadiusM) const
{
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
			Out.Add(FString::Printf(TEXT("piece|%s|%.0f|%.0f|%.0f|%.3f|%d|%d|%.0f|%.0f|%.0f|%.0f|%.1f|%.0f"), *Sm->GetStaticMesh()->GetName(), L.X, L.Y, L.Z, Sc,
				Rec ? 1 : 0, Rec ? Rec->Doors : 0, DoorH, Rec ? Rec->FloorZ : 0.f, Rec ? Rec->H.X : 0.f, Rec ? Rec->H.Y : 0.f, Sm->GetComponentRotation().Yaw, Ground - L.Z));
		}
	}
	return Out;
}
