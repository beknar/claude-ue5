// The wilderness's places of interest (the user's spec of 2026-11-03: "villages, towns, major cities, camps, lone houses in the
// wilderness, spawn points, ruins, ancient ritual sites, caves, monster lairs"): FRDWildWorld::PlacesIn says where each is and
// what; a chunk lays its places' props when it is made (components of the chunk: they go with it) from the generator's
// WildPieces, taken by prefix ("house1", "house2", ...), each laid out after its kind; spawn points and lairs have monsters of
// their tier (RDMonster's open-ground mode: no tile grid out here).
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "RD/RDMonster.h"
#include "RD/RDSection.h"
#include "RD/RDGameInstance.h"
#include "Components/StaticMeshComponent.h"
#include "ProceduralMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDWildPlace, Log, All);

void ARDDungeonGenerator::WildPiecesOf(const FString& Prefix, TArray<UStaticMesh*>& Out) const
{
	Out.Reset();
	for (const auto& Kv : WildPieces)
		if (Kv.Value && Kv.Key.ToString().StartsWith(Prefix)) Out.Add(Kv.Value);
	Out.Sort([](const UStaticMesh& A, const UStaticMesh& B) { return A.GetName() < B.GetName(); });
}

UStaticMeshComponent* ARDDungeonGenerator::LayWildPiece(ARDWildChunk* C, const FString& Prefix, const FVector2D& At, float Yaw, float Scale, float Sink, bool bCollide, bool bFar, FRandomStream& R, UStaticMesh* Only)
{
	// (Only: a mesh already drawn (the list of 2026-12-19, PR 5: a scenery's house laid last): no draw of R, so the place's other draws keep
	// their order)
	TArray<UStaticMesh*> Ms; if (!Only) WildPiecesOf(Prefix, Ms);
	if (!C || (!Only && Ms.Num() == 0)) return nullptr;
	UStaticMesh* M = Only ? Only : Ms[R.RandRange(0, Ms.Num() - 1)];
	const float* Ks = WildPieceScale.Find(FName(*M->GetName()));
	extern float RDHouses30Scale(const ARDDungeonGenerator*, const UStaticMesh*, float);          // (the list of 2026-12-19, PR 5: RDList30c.cpp)
	const float Sc = RDHouses30Scale(this, M, Scale) * (Ks ? *Ks : 1.f);
	const float Z = WildGroundZ(FVector(At.X * 100.0, At.Y * 100.0, 0.0));
	// (the list of 2026-12-03 (the second), PR 1: never laid with a zero or NaN scale or place)
	if (!RDLaySane23(FVector(At.X * 100.0, At.Y * 100.0, Z - Sink * Sc), FVector(Sc)))
	{
		UE_LOG(LogRDWildPlace, Warning, TEXT("RDWILDPLACE %s not laid at (%.0f, %.0f) m: scale %.3f, ground %.0f"), *M->GetName(), At.X, At.Y, Sc, Z);
		return nullptr;
	}
	UStaticMeshComponent* Sm = NewObject<UStaticMeshComponent>(C);
	Sm->SetStaticMesh(M);
	Sm->SetupAttachment(C->Ground);
	Sm->SetRelativeLocation(FVector(At.X * 100.0, At.Y * 100.0, Z - Sink * Sc) - C->GetActorLocation());
	Sm->SetRelativeRotation(FRotator(0.f, Yaw, 0.f));
	Sm->SetRelativeScale3D(FVector(Sc));
	if (!bCollide) Sm->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (bFar) { Sm->SetCachedMaxDrawDistance(0.f); Sm->bNeverDistanceCull = true; }          // (a landmark: seen from the chunks' whole reach)
	Sm->RegisterComponent();
	C->PlaceProps.Add(Sm);
	// (the list of 2026-12-17, PR 3 (RDList29b.cpp): a big branch or log laid without collision made solid to pawns (rd.Logs29))
	extern void RDLogs29Piece(UStaticMeshComponent*, const FString&, bool);
	RDLogs29Piece(Sm, Prefix, bCollide);
	// (the list of 2026-11-10: a house with its doors and its inside, RDWild10.cpp)
	FitWildHouse(C, Sm, HashCombine(GetTypeHash(FIntPoint(FMath::RoundToInt(At.X), FMath::RoundToInt(At.Y))), 0x4B0Bu));
	return Sm;
}

TArray<FName> ARDDungeonGenerator::RollWildThings(const TArray<FString>& Things, FRandomStream& R) const
{
	// ("Item|min|max|chance"; an item the level lacks is left out)
	TArray<FName> Got;
	for (const FString& T : Things)
	{
		TArray<FString> F; T.ParseIntoArray(F, TEXT("|"), false);
		// (the list of 2026-12-25, PR 11: "@rusty": a rusty weapon of the quality of the land she is in)
		if (F.Num() > 0 && F[0] == TEXT("@rusty") && RustyWeapons32.Num() > 0)
		{
			const APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0);
			const int32 Tier = Her && IsWildReady() ? Wild->TierAt(Her->GetActorLocation().X / 100.0, Her->GetActorLocation().Y / 100.0) : GetGameTier();
			F[0] = SmithBandAt16(RustyWeapons32[R.RandRange(0, RustyWeapons32.Num() - 1)].ToString(), Tier).ToString();
		}
		if (F.Num() < 1 || FindItem(FName(*F[0])) < 0) continue;
		const int32 Lo = F.Num() > 1 ? FCString::Atoi(*F[1]) : 1, Hi = F.Num() > 2 ? FCString::Atoi(*F[2]) : Lo;
		if (R.FRand() > (F.Num() > 3 ? FCString::Atof(*F[3]) : 1.f)) continue;
		for (int32 I = 0, N = R.RandRange(Lo, FMath::Max(Lo, Hi)); I < N; ++I) Got.Add(FName(*F[0]));
	}
	return Got;
}

void ARDDungeonGenerator::WildKindsForTier(int32 Tier, TArray<int32>& Kinds) const
{
	// (kinds of its tier (or the nearest tier below that has any; the rebalance to tier 25: a kind with wild tiers meets her in
	// them), else any kind with a mesh)
	Kinds.Reset();
	for (int32 T = Tier; T >= 1 && Kinds.Num() == 0; --T)
		for (int32 K = 0; K < Monsters.Num(); ++K)
		{
			const FRDMonsterDef& D = Monsters[K];
			if (D.Mesh && (D.WildTierMax > 0 ? (T >= D.WildTierMin && T <= D.WildTierMax) : D.Tier == T)) Kinds.Add(K);
		}
	if (Kinds.Num() == 0) for (int32 K = 0; K < Monsters.Num(); ++K) if (Monsters[K].Mesh) Kinds.Add(K);
}

void ARDDungeonGenerator::SpawnWildPlaces(ARDWildChunk* C, const TArray<FRDWildPlace>& Places)
{
	if (!C || !IsWildReady()) return;
	for (const FRDWildPlace& P : Places)
	{
		// (the farms' farmsteads: RDWildFarm.cpp)
		// (one a frame, after the chunk's own steps: a farmstead is some 30 pieces, 10 animals and 4 people (PR #30's review))
		if (P.Kind == TEXT("farmstead")) { WildFarmQueue.Add({ C, P }); continue; }
		if (P.Poi >= 0) { SpawnWildPoi(C, P); continue; }
		if (P.Scenery >= 0) { LayWildScenery(C, P); continue; }          // (the list of 2026-11-14: the biomes' scenery, RDWildScenery13.cpp)          // (the seventh phase's small points of interest: RDWildPoi.cpp)
		// (the list of 2026-11-12's fifth phase: a structure, RDWildSite12.cpp; its guards, as a ruin's)
		if (P.Site >= 0)
		{
			LayWildSite(C, P);
			LayWildTables14(C, P);          // (the list of 2026-11-16: a witch's hut's or a shrine's table, after its pieces)
			if (WildSiteKinds.IsValidIndex(P.Site) && WildSiteKinds[P.Site].Guards > 0) SpawnWildMonsters(C, P);
			continue;
		}
		FRandomStream R((int32)FRDWildWorld::Hash(P.Id, 77, Wild->Seed));
		const int32 Props29 = C->PlaceProps.Num(), Houses29 = C->Houses.Num();          // (the list of 2026-12-17, PR 13b: what this place lays, for BurnWildPlace29)
		const FVector O = C->GetActorLocation();
		int32 Laid = 0;
		// one prop: a piece of the kind (by prefix), at a point (world metres), turned, sunk, scaled
		auto Put = [&](const FString& Prefix, const FVector2D& At, float Yaw, float Scale = 1.f, float Sink = 10.f, bool bCollide = true) -> UStaticMeshComponent*
		{
			UStaticMeshComponent* Sm = LayWildPiece(C, Prefix, At, Yaw, Scale, Sink, bCollide, false, R);
			if (Sm) ++Laid;
			return Sm;
		};
		auto Ring = [&](int32 N, float Rr, float Jit, TFunctionRef<void(const FVector2D&, float)> Each)
		{
			const float A0 = R.FRandRange(0.f, 360.f);
			for (int32 I = 0; I < N; ++I)
			{
				const float A = FMath::DegreesToRadians(A0 + I * 360.f / N + R.FRandRange(-Jit, Jit));
				const FVector2D At = P.At + FVector2D(FMath::Cos(A), FMath::Sin(A)) * (Rr + R.FRandRange(-1.5f, 1.5f));
				Each(At, FMath::RadiansToDegrees(A) + 180.f);      // (facing the middle)
			}
		};
		if (P.Quest == TEXT("wolves"))
		{
			// (the captain's "Wolves on the Mill Road": a den beside the road, the sheep's bones round it, a broken fence)
			Put(TEXT("skeleton"), P.At, P.Yaw, 0.8f, 5.f, false);
			Ring(R.RandRange(5, 7), 6.f, 25.f, [&](const FVector2D& At, float Yaw) { Put(TEXT("bones"), At, Yaw + R.FRandRange(0.f, 360.f), 1.f, 2.f, false); });
			Ring(10, 3.f, 10.f, [&](const FVector2D& At, float Yaw) { Put(TEXT("branch"), At, Yaw + 90.f + R.FRandRange(-20.f, 20.f), 1.f, 3.f, false); });
			const FVector2D Fw(FMath::Cos(FMath::DegreesToRadians(P.Yaw)), FMath::Sin(FMath::DegreesToRadians(P.Yaw))), Sd(-Fw.Y, Fw.X);
			Put(TEXT("fence"), P.At + Fw * 14.f + Sd * 3.f, P.Yaw + 90.f + R.FRandRange(-10.f, 10.f), 1.f, 5.f);
			Put(TEXT("fence"), P.At + Fw * 13.f - Sd * 4.f, P.Yaw + 70.f + R.FRandRange(-10.f, 10.f), 1.f, 25.f);
			Put(TEXT("hay"), P.At + Fw * 10.f + Sd * 8.f, P.Yaw, 1.f, 5.f);
		}
		else if (P.Quest == TEXT("patrol") || P.Kind == TEXT("lookout"))          // (the list of 2026-11-20's tenth phase: a region's lookout is the same tower)
		{
			// (the captain's "The Lost Patrol": a ruined watchtower, Brokenspire's round tower's quarters (Castle Forge, 882's
			// Town.TowerRing*: their origin the ring's middle) two storeys whole and a third broken, its fallen stones; the five
			// of the watch lie before its doorway, which faces the road)
			float Z0 = WildGroundZ(FVector(P.At.X * 100.0, P.At.Y * 100.0, 0.0)) - 40.f;
			// (the list of 2026-11-10: walked into: it stands on the highest ground under its ring, its doorway's sill at its floor (sunk 40 cm
			// on a slope, the doorway opened a metre over the ground and the floor stood over its sill); a footing and steps where the
			// ground falls (FitWildTower))
			if (bWildHouseInsides)
			{
				float Gm = Z0 + 40.f;
				for (int32 K = 0; K < 8; ++K) for (const float Rr : { 200.f, 320.f }) Gm = FMath::Max(Gm, WildGroundZ(FVector(P.At.X * 100.0, P.At.Y * 100.0, 0.0) + FRotator(0, 45.f * K, 0).RotateVector(FVector(Rr, 0, 0))));
				Z0 = Gm + 2.f;
			}
			const FRDPiece* Rp = Piece(TEXT("Town.TowerRingE"));
			const float Hs = Rp ? FMath::Max((float)Rp->Size.Z - 14.f, 100.f) : 300.f;
			auto Quarter = [&](TCHAR V, float Yaw, float Z)
			{
				const FRDPiece* Q = Piece(FName(*FString::Printf(TEXT("Town.TowerRing%c"), V)));
				if (!Q) Q = Rp;
				if (!Q || !Q->Mesh) return;
				const FTransform T = Q->Adjust * FTransform(FRotator(0.f, Yaw, 0.f), FVector(P.At.X * 100.0, P.At.Y * 100.0, Z) - O);
				UStaticMeshComponent* Sm = NewObject<UStaticMeshComponent>(C);
				Sm->SetStaticMesh(Q->Mesh);
				Sm->SetupAttachment(C->Ground);
				Sm->SetRelativeTransform(T);
				// (the list of 2026-11-10: walked into and climbed: its quarters' own collision closed its doorway's foot; hidden boxes
				// round its ring instead (FitWildTower))
				if (bWildHouseInsides) Sm->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				Sm->RegisterComponent();
				C->PlaceProps.Add(Sm);
				++Laid;
			};
			// (the doorway quarter's middle on the way to the road: a quarter spans its yaw to its yaw + 90)
			const float Y0 = P.Yaw - 45.f;
			// (the quarters by what they are, pictured (2026-11-10): A plain, B the doorway, C a window, D a small window, E a cross slit;
			// 882's note had them in another order and D, a small window, stood as the doorway)
			static const TCHAR Low[4] = { TEXT('B'), TEXT('A'), TEXT('E'), TEXT('A') };
			static const TCHAR Mid[4] = { TEXT('D'), TEXT('A'), TEXT('C'), TEXT('E') };
			for (int32 K = 0; K < 4; ++K) Quarter(Low[K], Y0 + 90.f * K, Z0);
			// (the list of 2026-11-20's tenth phase: a region's lookout is whole and four storeys high, its top open behind a parapet; the Old
			// Watchtower two and a broken third)
			const bool bLookout = P.Kind == TEXT("lookout");
			const int32 Storeys = bLookout ? 4 : 2;
			for (int32 St = 1; St < Storeys; ++St) for (int32 K = 0; K < 4; ++K) Quarter(Mid[(K + St - 1) % 4], Y0 + 90.f * K, Z0 + St * Hs);
			const int32 Kept = R.RandRange(0, 3);
			if (!bLookout)
			{
				Quarter(TEXT('E'), Y0 + 90.f * Kept, Z0 + 2.f * Hs);
				Quarter(TEXT('A'), Y0 + 90.f * ((Kept + 1) % 4), Z0 + 2.f * Hs);
			}
			if (bWildHouseInsides) FitWildTower(C, FVector(P.At.X * 100.0, P.At.Y * 100.0, 0.0), Z0, Hs, P.Yaw, bLookout ? -1e6f : Y0 + 90.f * Kept, Storeys);
			if (bLookout) NoteLookoutTop15(P, FVector(P.At.X * 100.0, P.At.Y * 100.0, 0.0), Z0 + Storeys * Hs);
			// (its ground cleared of trees and plants 7 m round (PR #102's review: in a forest a trunk could stand through its stair or its open top))
			if (bLookout) WildClearRect(C, FVector(P.At.X * 100.0, P.At.Y * 100.0, Z0), 0.f, FVector2D(700.f, 700.f));
			for (int32 I = 0; I < 3; ++I)
			{
				const float A = FMath::DegreesToRadians(P.Yaw + 120.f + 60.f * I + R.FRandRange(-15.f, 15.f)), D = R.FRandRange(8.f, 12.f);
				Put(TEXT("ruin"), P.At + FVector2D(FMath::Cos(A), FMath::Sin(A)) * D, R.FRandRange(0.f, 360.f), 0.45f, 20.f);
			}
			const FVector2D Rm = WildQuestRemainsAt(P), Fw(FMath::Cos(FMath::DegreesToRadians(P.Yaw)), FMath::Sin(FMath::DegreesToRadians(P.Yaw))), Sd(-Fw.Y, Fw.X);
			for (int32 I = 0; I < 5 && P.Quest == TEXT("patrol"); ++I)          // (the patrol's dead: the Old Watchtower's only)
				Put(TEXT("bones"), Rm + Sd * ((I - 2) * 1.6f + R.FRandRange(-0.3f, 0.3f)) + Fw * R.FRandRange(-1.2f, 1.2f), P.Yaw + R.FRandRange(-60.f, 60.f) + (I % 2 ? 180.f : 0.f), 1.f, 2.f, false);
		}
		else if (P.Kind == TEXT("village") && Wild->bTerraces15)
		{
			// (the list of 2026-11-20's seventh phase: its houses on their pads (the world's own layout, its terraces cut under them), the
			// well, hay and cart on its square, its retaining walls)
			const TSharedPtr<const FRDWTerraces> T = Wild->TerracesAt(P.At.X, P.At.Y);
			if (T.IsValid() && T->VillageId == P.Id && P.Style32 > 0 && LayVillage32(C, P, *T)) {}          // (the list of 2026-12-25, PR 13: a forge, holy or arcane village with its own pieces, RDList32e.cpp)
			else if (T.IsValid() && T->VillageId == P.Id)
			{
				int32 HouseK = 0;
				for (const FRDWPad& Pd : T->Pads)
				{
					if (Pd.Kind != 1) continue;
					const int32 H0 = C->Houses.Num();
					Put(TEXT("house"), Pd.C, Pd.Yaw, 1.f, 25.f);
					// (the list of 2026-11-20's eighth phase: its household)
					// (queued: laid one a frame after the village's pieces and walls (PR #100's review), found again by its room's middle)
					if (bVillageFolk15 && C->Houses.Num() > H0) VillageHouseQueue15.Add({ C, P, HouseK, C->Houses.Last().RoomC15 });
					++HouseK;
				}
				Put(TEXT("well"), P.At, R.FRandRange(0.f, 360.f));
				Ring(3, 9.f, 25.f, [&](const FVector2D& At, float Yaw) { Put(TEXT("hay"), At, Yaw + R.FRandRange(-40.f, 40.f), 1.f, 5.f); });
				Put(TEXT("cart"), P.At + FVector2D(6.f, -5.f), R.FRandRange(0.f, 360.f));
				LayTerraceWalls15(C, *T);
				LayPalisade22(C, P, *T);          // (the list of 2026-12-03 (item 8): its palisade, gates and militia, RDList22f.cpp)
			}
		}
		else if (P.Kind == TEXT("village"))
		{
			// (the houses with their insides are laid at their doors' height for her: larger, so the ring is wider (the same draws))
			// (the draws in the order the old one call made them (MSVC evaluates arguments right to left: the radius first), so every
			// village keeps its layout (PR #43's review))
			const float Rh = R.FRandRange(18.f, 26.f) * (bWildHouseInsides ? 1.3f : 1.f); const int32 Nh = R.RandRange(4, 7);
			Ring(Nh, Rh, 14.f, [&](const FVector2D& At, float Yaw) { Put(TEXT("house"), At, Yaw, 1.f, 25.f); });
			Put(TEXT("well"), P.At, R.FRandRange(0.f, 360.f));
			Ring(3, 9.f, 25.f, [&](const FVector2D& At, float Yaw) { Put(TEXT("hay"), At, Yaw + R.FRandRange(-40.f, 40.f), 1.f, 5.f); });
			Put(TEXT("cart"), P.At + FVector2D(6.f, -5.f), R.FRandRange(0.f, 360.f));
		}
		else if (P.Kind == TEXT("camp"))
		{
			Ring(R.RandRange(2, 4), 7.f, 20.f, [&](const FVector2D& At, float Yaw) { Put(TEXT("tent"), At, Yaw, 1.f, 5.f); });
			if (UStaticMeshComponent* F = Put(TEXT("campfire"), P.At, 0.f, 1.f, 2.f, false))
				if (WildFireFx) UNiagaraFunctionLibrary::SpawnSystemAttached(WildFireFx, F, NAME_None, FVector(0, 0, 25.f), FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, true);
			Ring(3, 3.2f, 15.f, [&](const FVector2D& At, float Yaw) { Put(TEXT("log"), At, Yaw + 90.f, 1.f, 3.f); });
		}
		else if (P.Kind == TEXT("house"))
		{
			Put(TEXT("house"), P.At, P.Yaw, 1.f, 25.f);
			Put(TEXT("fence"), P.At + FVector2D(9.f, 0.f), P.Yaw + 90.f, 1.f, 5.f);
			Put(TEXT("fence"), P.At + FVector2D(-9.f, 3.f), P.Yaw + 90.f, 1.f, 5.f);
			Put(TEXT("hay"), P.At + FVector2D(4.f, 9.f), P.Yaw, 1.f, 5.f);
		}
		else if (P.Kind == TEXT("spawn"))
		{
			Put(TEXT("totem"), P.At, P.Yaw, 1.f, 10.f);
			Ring(6, 5.f, 20.f, [&](const FVector2D& At, float Yaw) { Put(TEXT("bones"), At, Yaw + R.FRandRange(0.f, 360.f), 1.f, 2.f, false); });
		}
		else if (P.Kind == TEXT("ruins") && WildRuinKindOf(P) >= 0)
		{
			// (the list of 2026-11-12: one of the twenty kinds of ruins, RDWildRuin12.cpp)
			LayWildRuin(C, P, WildRuinKinds[WildRuinKindOf(P)]);
		}
		else if (P.Kind == TEXT("ruins"))
		{
			for (int32 I = 0, N = R.RandRange(4, 7); I < N; ++I)
			{
				const float A = R.FRandRange(0.f, 2.f * PI), D = R.FRandRange(2.f, 13.f);
				Put(TEXT("ruin"), P.At + FVector2D(FMath::Cos(A), FMath::Sin(A)) * D, P.Yaw + 90.f * R.RandRange(0, 3) + R.FRandRange(-8.f, 8.f), 1.f, 30.f);
			}
		}
		else if (P.Kind == TEXT("ritual"))
		{
			Ring(R.RandRange(7, 9), 7.5f, 4.f, [&](const FVector2D& At, float Yaw) { Put(TEXT("stone"), At, Yaw, R.FRandRange(0.9f, 1.15f), 20.f); });
			Put(TEXT("altar"), P.At, P.Yaw, 1.f, 8.f);
		}
		else if (P.Kind == TEXT("cave"))
		{
			Put(TEXT("cave"), P.At, P.Yaw, 1.f, 60.f);
			Ring(4, 9.f, 30.f, [&](const FVector2D& At, float Yaw) { Put(TEXT("rock"), At, Yaw + R.FRandRange(0.f, 360.f), R.FRandRange(0.7f, 1.3f), 40.f); });
		}
		else if (P.Kind == TEXT("lair"))
		{
			Put(TEXT("skeleton"), P.At, P.Yaw, 1.f, 5.f, false);
			Ring(R.RandRange(6, 9), 6.f, 25.f, [&](const FVector2D& At, float Yaw) { Put(TEXT("bones"), At, Yaw + R.FRandRange(0.f, 360.f), 1.f, 2.f, false); });
			Ring(10, 3.f, 10.f, [&](const FVector2D& At, float Yaw) { Put(TEXT("branch"), At, Yaw + 90.f + R.FRandRange(-20.f, 20.f), 1.f, 3.f, false); });
			// (the list of 2026-11-12's fourth phase: hidden behind something, RDWildLair12.cpp; after the den's draws, its own stream)
			if (const int32 Lc = WildLairCoverOf(P); Lc >= 0) LayWildLair(C, P, WildLairCovers[Lc]);
		}
		// (the list of 2026-11-16's fifth phase: a village's, a camp's or a ruined abbey's tables, after its pieces, from its own hash)
		LayWildTables14(C, P);
		if (P.Kind == TEXT("village")) LayVillageWork22(C, P);          // (the list of 2026-12-03: its places of work, after its tables, RDList22g.cpp)
		// (the caldera's hot springs steam: their places are the world's ponds of kind 6, laid by the chunk's water)
		const int32 RuinK = P.Kind == TEXT("ruins") ? WildRuinKindOf(P) : -1;
		if (P.Kind == TEXT("spawn") || P.Kind == TEXT("lair") || !P.Quest.IsEmpty() || (RuinK >= 0 && WildRuinKinds[RuinK].Guards > 0)) SpawnWildMonsters(C, P);
		if (HallowedKinds.Num() > 0) LayHallowedStone(C, P);          // (the sixth phase: the Angel Tokens' stone)
		BurnWildPlace29(C, P, Props29, Houses29);          // (the list of 2026-12-17, PR 13b: in the volcanic biomes charred, beams strewn, some houses burning (RDList29x.cpp))
		UE_LOG(LogRDWildPlace, Verbose, TEXT("RDWILD %s (%s): %d props"), *P.Name, *P.Kind, Laid);
	}
}

ARDSection* ARDDungeonGenerator::EnsureWildSection()
{
	if (WildSection) return WildSection;
	FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	WildSection = GetWorld()->SpawnActor<ARDSection>(ARDSection::StaticClass(), FTransform(FVector(0, 0, -100000.f)), Sp);
	if (WildSection) { WildSection->Generator = this; WildSection->Coord = FIntPoint(1 << 16, 1 << 16); }
	return WildSection;
}

void ARDDungeonGenerator::SpawnWildMonsters(ARDWildChunk* C, const FRDWildPlace& P)
{
	if (!bCombat || Monsters.Num() == 0) return;
	ARDSection* Ws = EnsureWildSection();
	if (!Ws) return;
	// kinds of its tier (WildKindsForTier: the director's too)
	TArray<int32> Kinds; WildKindsForTier(P.Tier, Kinds);
	if (Kinds.Num() == 0) return;
	// (destroyed ones out of the list: the chunks' monsters go with their chunks, and GetMonsters walks it)
	Ws->SpawnedMonsters.RemoveAll([](const TObjectPtr<ARDMonster>& M) { return !IsValid(M); });
	URDGameInstance* GI = URDGameInstance::Of(this);
	FRandomStream R((int32)FRDWildWorld::Hash(P.Id, 91, Wild->Seed));
	const bool bLair = P.Kind == TEXT("lair") && P.Quest.IsEmpty();
	int32 KindPick = 0;
	int32 N = WildPlaceDraws15(P, R, Kinds.Num(), KindPick);          // (its kind's and number's draws and every rule on the number: one function, the camps' "cleared" too)
	int32 Kind = Kinds[KindPick];
	// (the list of 2026-12-17, PR 21a: one of the wilds' own kinds where one fits the place (RDList29r.cpp); a quest's pack is its own)
	if (P.Quest.IsEmpty()) Kind = WildFoeSwap29(Kind, P.At, P.Tier, (uint32)P.Id, &P, TEXT("place"));
	// (the captain's quests: the den's pack of ripper dogs, the nearest the castle's monsters come to wolves, at tier 1's
	// strength; the watchtower's three of what killed the patrol)
	if (!P.Quest.IsEmpty())
	{
		if (P.Quest == TEXT("wolves"))
		{
			// (by name: the ripper dogs, else any wolf, hound or dog; with none the place's own kind, said in the log (PR #25's
			// review: a level without them would have sent another kind silently). Case kept: "Werewolf" or "Hellhound" is not
			// a pack (PR #26's review); the warning once a play (the generator's, not a static: one outlives play sessions), not at
			// every making of the den's chunk)
			// (PR #26's second review: a word inside a longer name ("Dogman", "WolfRider") is not a pack; the word must end the
			// name's own last word (a "Dire Wolf", a "HellDog"), and of those the weakest is taken, not the table's first)
			auto LastWordIs = [](const FString& Name, const TCHAR* Want)
			{
				int32 E = Name.Len();
				while (E > 0 && !FChar::IsAlpha(Name[E - 1])) --E;
				const int32 L = FCString::Strlen(Want);
				return E >= L && FCString::Strncmp(*Name + E - L, Want, L) == 0;
			};
			int32 Found = -1;
			for (const TCHAR* Want : { TEXT("Ripper"), TEXT("Wolf"), TEXT("Hound"), TEXT("Dog") })
			{
				for (int32 K = 0; K < Monsters.Num(); ++K)
				{
					const FString Nm = Monsters[K].Name.ToString();
					const bool bMatch = FCString::Strcmp(Want, TEXT("Ripper")) == 0 ? Nm.Contains(Want, ESearchCase::CaseSensitive) : LastWordIs(Nm, Want);
					if (Monsters[K].Mesh && bMatch && (Found < 0 || Monsters[K].HealthFactor < Monsters[Found].HealthFactor)) Found = K;
				}
				if (Found >= 0) break;
			}
			if (Found >= 0) Kind = Found;
			else if (!bWildWolvesWarned) { bWildWolvesWarned = true; UE_LOG(LogRDWildPlace, Warning, TEXT("RDWILD %s: no ripper dog, wolf, hound or dog among the monsters: its pack is %s"), *P.Name, *Monsters[Kind].Name.ToString()); }
		}
	}
	// (the list of 2026-12-25, PR 8 and 9: a scenery place with keepers of its own (a raiders' fort): any of them each)
	TArray<int32> Own32;
	if (P.Scenery >= 0 && WildSceneryKinds.IsValidIndex(P.Scenery) && !WildSceneryKinds[P.Scenery].Keepers.IsEmpty())
	{
		TArray<FString> Who32; WildSceneryKinds[P.Scenery].Keepers.ParseIntoArray(Who32, TEXT("+"), true);
		for (int32 Ki = 0; Ki < Monsters.Num(); ++Ki) if (Monsters[Ki].Mesh && Who32.ContainsByPredicate([&](const FString& Wn) { return Monsters[Ki].Name.ToString().StartsWith(Wn); })) Own32.Add(Ki);
	}
	// (a hidden lair's: inside its cover's circle, wandering there, out by its opening (the list of 2026-11-12's fourth phase))
	const FRuinLaid* Cover = bLair ? WildLairsLaid.FindByPredicate([&](const FRuinLaid& X) { return X.Id == P.Id; }) : nullptr;
	const float HideCm = Cover && WildLairCovers.IsValidIndex(Cover->Kind) ? WildLairCovers[Cover->Kind].HideR * 100.f : 0.f;
	const bool bFort33 = WildSceneryKinds.IsValidIndex(P.Scenery) && WildSceneryKinds[P.Scenery].Posts33.Num() > 0;          // (the list of 2026-12-26: its raiders at their posts, RDList33e.cpp; 16 keys a place)
	for (int32 I = 0; I < (bFort33 ? FMath::Min(N, 16) : N); ++I)
	{
		FFortPost33 Post33; const bool bPost33 = bFort33 && FortPost33(P, I % WildSceneryKinds[P.Scenery].Posts33.Num(), Post33);
		const FRDMonsterDef& Def = Monsters[bPost33 ? Post33.Def : Own32.Num() > 0 ? Own32[FRDWildWorld::Hash(P.Id, 3280 + I, Wild->Seed) % (uint32)Own32.Num()] : Kind];
		// (the draws in their old order, A, D, Yaw: every place's monsters stand where they did)
		const float A = R.FRandRange(0.f, 2.f * PI);
		float D = R.FRandRange(300.f, 900.f);
		float Yaw = R.FRandRange(0.f, 360.f);
		if (HideCm > 0.f) D = D / 900.f * HideCm * 0.6f;
		// (one killed stays dead: its draws are made first, so the others keep their places)
		const int64 Key = (int64)P.Id * 16 + I;
		if (GI && GI->WildKilled.Contains(Key)) continue;
		// (round its place, or a hidden lair's den, which may have moved off a slope)
		const FVector2D Base = Cover ? Cover->At : P.At;
		FVector At(Base.X * 100.0 + FMath::Cos(A) * D, Base.Y * 100.0 + FMath::Sin(A) * D, 0.0);
		At.Z = WildGroundZ(At) + Def.CapsuleHalfHeight + 10.f;
		// (a ruin's guards off its pieces: drawn where the castle's keep or the rock-cut temple's cliff stands they were spawned
		// inside it (PR #56's review). Rings round its middle after the draws, so the place's stream is unchanged)
		// (the list of 2026-11-27's sixth phase: a guarded cache's guards off its design's pieces (the wrecked house's walls))
		if (const FRuinLaid* Rl = P.Kind == TEXT("ruins") ? WildRuinsLaid.FindByPredicate([&](const FRuinLaid& X) { return X.Id == P.Id; })
			: P.Site >= 0 ? WildSitesLaid.FindByPredicate([&](const FRuinLaid& X) { return X.Id == P.Id; })
			: P.Poi >= 0 ? WildTentsLaid18.FindByPredicate([&](const FRuinLaid& X) { return X.Id == P.Id; }) : nullptr)
			for (int32 K = 0; K < 36 && WildRuinInPiece(*Rl, At, Def.CapsuleRadius + 40.f, Def.CapsuleHalfHeight); ++K)
			{
				const float A2 = A + K * (2.f * PI / 12.f), D2 = (4.f + 4.f * (K / 12)) * 100.f;
				At = FVector(Rl->At.X * 100.0 + FMath::Cos(A2) * D2, Rl->At.Y * 100.0 + FMath::Sin(A2) * D2, 0.0);
				At.Z = WildGroundZ(At) + Def.CapsuleHalfHeight + 10.f;
			}
		// (a lair's off its cover's pieces the same way, nearer its middle)
		if (Cover)
			for (int32 K = 0; K < 24 && WildRuinInPiece(*Cover, At, Def.CapsuleRadius + 30.f, Def.CapsuleHalfHeight); ++K)
			{
				const float A2 = A + K * (2.f * PI / 8.f), D2 = HideCm * (0.15f + 0.15f * (K / 8));
				At = FVector(Cover->At.X * 100.0 + FMath::Cos(A2) * D2, Cover->At.Y * 100.0 + FMath::Sin(A2) * D2, 0.0);
				At.Z = WildGroundZ(At) + Def.CapsuleHalfHeight + 10.f;
			}
		if (bPost33) { At = Post33.At + FVector(0, 0, Def.CapsuleHalfHeight + 4.f); Yaw = Post33.Yaw; }
		// (the list of 2026-12-17, PR 13a (PR #290's review): never in a lava river or pool: moved to the nearest dry ground, or not laid)
		if (LavaAtCm29(At, 100.f))
		{
			if (!LavaClearCm29(At, 100.f)) continue;
			At.Z = WildGroundZ(FVector(At.X, At.Y, 0.0)) + Def.CapsuleHalfHeight + 10.f;
		}
		FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		ARDMonster* M = GetWorld()->SpawnActor<ARDMonster>(ARDMonster::StaticClass(), FTransform(FRotator(0, Yaw, 0), At), Sp);
		if (!M) continue;
		M->SpawnIndex = -1;
		M->bOpenGround = true; M->HomeAt = At; M->WildKey = Key;
		if (Cover && HideCm > 0.f)
		{
			M->HomeAt = FVector(Cover->At.X * 100.0, Cover->At.Y * 100.0, At.Z);
			M->CoverR = HideCm;
			M->CoverOutR = Cover->OutR * 100.f;
			M->CoverExit = FVector(Cover->Exit.X * 100.0, Cover->Exit.Y * 100.0, WildGroundZ(FVector(Cover->Exit.X * 100.0, Cover->Exit.Y * 100.0, 0.0)) + Def.CapsuleHalfHeight);
		}
		M->Setup(Ws, Def, (int32)FRDWildWorld::Hash(P.Id, 100 + I, Wild->Seed));
		M->Empower(P.Tier, bLair ? 1.35f : 1.f, bLair ? 1.2f : 1.f, 1.f, bLair ? FString::Printf(TEXT("%s"), *P.Name) : P.Quest == TEXT("wolves") ? FString(TEXT("Mill Road Wolf")) : FString());
		if (bPost33)
		{
			// (its chief by name, the harder to kill; each keeps to the yard or to its post)
			if (!Post33.Named.IsEmpty()) M->Empower(P.Tier, Post33.Health, 1.25f, 1.08f, Post33.Named);
			const FFort33* Ft = Forts33.FindByPredicate([&](const FFort33& X) { return X.Id == P.Id; });
			M->TakePost33(P.At, Ft ? Ft->Out : At, Ft ? Ft->R : 27.f, Post33.bHold && I < WildSceneryKinds[P.Scenery].Posts33.Num());
		}
		Ws->SpawnedMonsters.Add(M);
		C->Props.Add(M);
		++WildMonstersSpawned;
	}
}

int32 ARDDungeonGenerator::WildPlaceDraws15(const FRDWildPlace& P, FRandomStream& R, int32 KindsNum, int32& KindPick) const
{
	// (a place's monsters: the kind's draw (one whatever its range), then the number; a ruin's, structure's or scenery's guardians by their
	// kind, hell's quarter more after the draws (the kills are kept by number, so the extra ones come last), a quest's its own. The spawner
	// and the camps' "cleared" (PR #106's review: a hand copy had left out the difficulty) read it alike)
	const bool bLair = P.Kind == TEXT("lair") && P.Quest.IsEmpty();
	KindPick = R.RandRange(0, FMath::Max(KindsNum, 1) - 1);
	int32 N = bLair ? R.RandRange(3, 5) : R.RandRange(2, 3);
	if (const int32 Rk = P.Kind == TEXT("ruins") && P.Quest.IsEmpty() ? WildRuinKindOf(P) : -1; Rk >= 0) N = WildRuinKinds[Rk].Guards;
	if (WildSiteKinds.IsValidIndex(P.Site)) N = WildSiteKinds[P.Site].Guards;
	if (WildSceneryKinds.IsValidIndex(P.Scenery)) N = WildSceneryKinds[P.Scenery].Guards;
	N = DifficultyCount(N);
	if (!P.Quest.IsEmpty()) N = WildQuestMonsters(P);
	return N;
}

int32 ARDDungeonGenerator::WildPlaceMonsterCount15(const FRDWildPlace& P) const
{
	FRandomStream R((int32)FRDWildWorld::Hash(P.Id, 91, Wild->Seed));
	int32 K = 0;
	return WildPlaceDraws15(P, R, 1, K);
}
