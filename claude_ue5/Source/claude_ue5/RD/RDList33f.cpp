// The user's list of 2026-12-26 (docs/improvements33.txt; the plan docs/improvements33_plan.md), PR 7: the wasteland's villages.
//   "add a wasteland village type that should be marked on the map and a way to teleport to them via the console."
//   - A plain village whose ground is wasteland is of the fourth kind (FRDWildPlace::Style32 4). It is given once the village's pads are placed as a plain
//     one's, so no ground, road or save changes; the forge, holy and arcane villages that stand in the wasteland stay what they are.
//   - Its pieces are the scrap kit's (KitPieces33: 986 villages): homes in containers, stacked cars, a bus, a ruin and one in an aircraft's hull on the old
//     pads, a water tower and a wind pump over the square, a hand pump, fire barrels, lamps on a string, solar panels, a stall; its wall and gate of car
//     doors and roofing iron; its people and guards the wasteland's.
//   - rd.GoToVillage wasteland; its own symbol on the maps. rd.Village33 (read as the wilds' world is made; 0: plain villages there).
#include "RD/RDDungeonGenerator.h"
#include "RD/RDTown.h"
#include "RD/RDWild.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList33f, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDVillage33(TEXT("rd.Village33"), 1, TEXT("1: the plain villages of the wasteland built of scrap, their own kind; 0: plain villages (read as the wilds' world is made)"));
	FVector2D RDL33fDir(float Deg) { return FVector2D(FMath::Cos(FMath::DegreesToRadians(Deg)), FMath::Sin(FMath::DegreesToRadians(Deg))); }
}

int32 RDVillage33Switch() { return CVarRDVillage33.GetValueOnGameThread(); }

const FRDVillagePiece32* ARDDungeonGenerator::VillagePiece33(const TCHAR* Name) const
{
	if (CVarRDVillage33.GetValueOnGameThread() == 0) return nullptr;          // (a plain village, if the switch is turned while the world stands)
	// (the names the kinds' code asks by, in the scrap kit's words)
	const FString N(Name);
	return KitPiece33(N == TEXT("Wall") ? FString(TEXT("VillageWall")) : N == TEXT("House1") ? FString(TEXT("House_Container")) : N);
}

bool ARDDungeonGenerator::LayVillage33(ARDWildChunk* C, const FRDWildPlace& P, const FRDWTerraces& T)
{
	if (!C || !C->Ground || !Wild.IsValid() || !VillageOn32(4)) return false;
	Villages32.RemoveAll([&](const FVillage32& V) { return V.Id == P.Id || !V.Chunk.IsValid(); });
	FVillage32 V; V.Id = P.Id; V.Style = 4; V.Name = P.Name; V.MidM = P.At; V.Chunk = C;
	const uint32 H0 = FRDWildWorld::Hash(P.Id, 3310, Wild->Seed);
	auto Lay = [&](const TCHAR* Name, const FVector2D& At, float Yaw, bool bFar = false) -> UStaticMeshComponent*
	{
		UStaticMeshComponent* Sm = LayKit33(C, Name, At, Yaw, 0.f, bFar);
		if (Sm) { V.Pieces.Add(Sm); V.What.Add(Name); }
		return Sm;
	};
	// ---- its houses on the plain pads, their fronts to the square: one in an aircraft's hull, the others in turn
	static const TCHAR* const Homes[4] = { TEXT("House_Container"), TEXT("House_Cars"), TEXT("House_Ruin"), TEXT("House_Bus") };
	TArray<const FRDWPad*> Hpads; const FRDWPad* Sq = nullptr;
	for (const FRDWPad& Pd : T.Pads) { if (Pd.Kind == 1) Hpads.Add(&Pd); else if (Pd.Kind == 0) Sq = &Pd; }
	const int32 Plane = Hpads.Num() > 0 ? (int32)((H0 >> 9) % (uint32)Hpads.Num()) : -1; int32 Turn = (int32)(H0 % 4u), HouseK = 0;
	for (const FRDWPad* Pd : Hpads)
	{
		const int32 Hn = C->Houses.Num();
		Lay(HouseK == Plane ? TEXT("House_Plane") : Homes[Turn++ % 4], Pd->C, Pd->Yaw);
		if (bVillageFolk15 && C->Houses.Num() > Hn) VillageHouseQueue15.Add({ C, P, HouseK, C->Houses.Last().RoomC15 });
		++HouseK;
	}
	// ---- the square: its ground bare, the water tower over it, the hand pump under it where the well was, the stall where the cart was
	const float Rq = Sq ? (float)FMath::Min(Sq->Half.X, Sq->Half.Y) : 10.f, A0 = (float)((H0 >> 4) % 360u);
	WildClearRect(C, FVector(P.At.X * 100.0, P.At.Y * 100.0, WildGroundZ(FVector(P.At.X * 100.0, P.At.Y * 100.0, 0.0))), 0.f, FVector2D(Rq * 100.f, Rq * 100.f));
	Lay(TEXT("WaterTower"), P.At, A0, true);
	Lay(TEXT("HandPump"), P.At + RDL33fDir(A0 + 200.f) * 5.f, A0 + 200.f);
	Lay(TEXT("ScrapStall"), P.At + FVector2D(6.f, -5.f), 140.f);
	Lay(TEXT("RadioMast"), P.At + RDL33fDir(A0 + 95.f) * (Rq - 1.5f), A0 + 95.f, true);
	Lay(TEXT("SolarPanels"), P.At + RDL33fDir(A0 + 150.f) * (Rq - 1.8f), A0 + 150.f);
	for (int32 I = 0; I < 2; ++I) Lay(TEXT("FireBarrels"), P.At + RDL33fDir(A0 + 30.f + I * 215.f) * (Rq * 0.62f), A0 + I * 90.f);
	for (int32 I = 0; I < 2; ++I) Lay(TEXT("LampString"), P.At + RDL33fDir(A0 + 60.f + I * 180.f) * (Rq * 0.8f), A0 + 150.f + I * 180.f);
	for (int32 I = 0; I < 2; ++I) Lay(TEXT("Bench"), P.At + RDL33fDir(A0 + 5.f + I * 165.f) * (Rq * 0.72f), A0 + 185.f + I * 165.f);
	LayTerraceWalls15(C, T);
	LayPalisade22(C, P, T);
	UE_LOG(LogRDList33f, Log, TEXT("RDVILLAGE33 %s: %d houses (%d with a room), %d pieces"), *P.Name, HouseK, C->Houses.Num(), V.Pieces.Num());
	Villages32.Add(MoveTemp(V));
	return true;
}

void ARDDungeonGenerator::LayVillageResidents33(ARDWildChunk* C, const FRDWildPlace& P)
{
	// (the three who are always on the square: the trader at the stall, the mechanic under the wind pump, the old one by a fire)
	FVillage32* V = Villages32.FindByPredicate([&](const FVillage32& X) { return X.Id == P.Id; });
	if (!V || !C || !GetWorld()) return;
	static const TCHAR* const Def[3] = { TEXT("WasteFolk32_1"), TEXT("WasteFolk32_2"), TEXT("WasteFolk32_3") };
	static const TCHAR* const Title[3] = { TEXT("the trader"), TEXT("the mechanic"), TEXT("the oldest") };
	static const TCHAR* const Near[3] = { TEXT("ScrapStall"), TEXT("RadioMast"), TEXT("FireBarrels") };
	FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	for (int32 K = 0; K < 3; ++K)
	{
		const int32 D = Townsfolk.IndexOfByPredicate([&](const FRDTownsfolkDef& X) { return X.Mesh && X.Name == FName(Def[K]); }), I = V->What.IndexOfByKey(FString(Near[K]));
		if (D < 0 || I < 0 || !V->Pieces[I].IsValid()) continue;
		const FVector2D Pc = FVector2D(V->Pieces[I]->Bounds.Origin) / 100.0, In = (P.At - Pc).GetSafeNormal();
		for (int32 Tr = 0; Tr < 24; ++Tr)
		{
			const FVector2D Q = Pc + RDL33fDir((float)FMath::RadiansToDegrees(FMath::Atan2(In.Y, In.X)) + (Tr % 2 ? 1.f : -1.f) * (Tr / 2) * 14.f) * (1.8 + 0.12 * Tr); const float Gz = WildGroundZ(FVector(Q.X * 100.0, Q.Y * 100.0, 0.0));
			if (!WildSpotFree14(C, FVector(Q.X * 100.0, Q.Y * 100.0, Gz + 100.f), 0.f, FVector(35.f, 35.f, 70.f))) continue;
			const FVector W(Q.X * 100.0, Q.Y * 100.0, Gz + 92.f); const float Yaw = (float)FMath::RadiansToDegrees(FMath::Atan2(P.At.Y - Q.Y, P.At.X - Q.X));
			if (ARDTownsfolk* Tf = GetWorld()->SpawnActor<ARDTownsfolk>(ARDTownsfolk::StaticClass(), FTransform(FRotator(0.f, Yaw, 0.f), W), Sp))
			{
				Tf->Init(this, nullptr, D, W, Yaw, 0.f, HashCombine((uint32)P.Id, (uint32)(15 * 8 + K) * 7919u + 33u));
				Tf->SetTitle(FString::Printf(TEXT("%s of %s"), Title[K], *P.Name));
				const FString Pre = FString::Printf(TEXT("%d|"), K);
				for (const FString& L : WasteKeeperLines33) if (L.StartsWith(Pre)) Tf->OwnLines.Add(L.Mid(Pre.Len()).Replace(TEXT("{village}"), *P.Name));
				Tf->Tags.Add(FName(*FString::Printf(TEXT("RDVillage32|%d|%d"), P.Id, K)));
				C->Props.Add(Tf); WildVillageFolk15.Add(Tf); V->Residents.Add(Tf);
				KeepWildFolk14(Tf, WildFolkKey14(3, ((int64)P.Id << 4) | 15, K));
			}
			break;
		}
	}
}