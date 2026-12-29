// The user's list of 2026-12-03 (docs/improvements22.txt, its plan docs/improvements22_plan.md), PR 6: Heaven inside.
//  - item 16: "inside stores, the vendor should be standing behind the cash register table": a shop's or store's clerk at its post behind the
//    checkout (its tile holds the checkout: kept there), facing the counter and the shop, with no round of work (RDTownLife.cpp)
//  - item 17: "in the bank, the storage clerk should be standing behind a receptionist desk with a computer on it": the bank's reception desk
//    beside the way in, a monitor, keyboard and computer on it (957 bank's pieces), its keeper behind it facing the door
//  - item 13: the city's sound shut out by a shut door (RDHeaven22.cpp's TickCitySound22)

#include "RD/RDSection.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDTown.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarRDClerks22(TEXT("rd.Clerks22"), 1,
	TEXT("The list of 2026-12-03 (items 16, 17): 1 = Heaven's clerks behind their counters and the bank's keeper behind a reception desk (a town built after it changes); 0 = as before"));
bool RDClerks22() { return CVarRDClerks22.GetValueOnGameThread() != 0; }

static const FIntPoint RDL22dDir4[4] = { FIntPoint(-1, 0), FIntPoint(1, 0), FIntPoint(0, -1), FIntPoint(0, 1) };

/** the test's line: "clerk|<bld>|<kind>|<post x>|<post y>|<yaw>|<counter x>|<counter y>|<counter yaw>|<desk pieces>[|<the bank's desk>]" */
static FString RDL22dLine(int32 BI, const FString& Kind, const FVector& Post, float Yaw, const FVector& Counter, float CounterYaw, int32 NPut)
{
	return FString::Printf(TEXT("clerk|%d|%s|%.0f|%.0f|%.1f|%.0f|%.0f|%.1f|%d"), BI, *Kind, Post.X, Post.Y, Yaw, Counter.X, Counter.Y, CounterYaw, NPut);
}

void ARDSection::Clerk22(int32 BI, FTownPost& P)
{
	if (!RDClerks22() || !TownBlds.IsValidIndex(BI)) return;
	const FTownBld& B = TownBlds[BI];
	const FVector In_ = -FVector(RDL22dDir4[B.DoorSide].X, RDL22dDir4[B.DoorSide].Y, 0.f);
	const FVector Across(In_.Y, -In_.X, 0.f);
	const float Side = ShopSide21(BI);
	if (B.Kind == TK_Storehouse)
	{
		// (the bank's keeper: posted behind its desk once the desk is laid (BankDesk22, in the room's furnishing: the desk goes where the room has
		// room for it); until then (and if it finds none) where the plan put him, moved off furniture as any keeper)
		Clerks22.Add(RDL22dLine(BI, TownKindName(B.Kind), P.At, P.Yaw, FVector::ZeroVector, 0.f, 0));
		return;
	}
	// (the shop's clerk where posted (230 cm aside, the checkout at 130), facing the checkout and the shop's floor beyond it)
	const FVector Counter = TileWorld(B.DoorTile) + In_ * 260.f + Across * (Side * 130.f);
	P.Yaw = (-Across * Side).Rotation().Yaw;
	P.bKeepAt22 = true;
	Clerks22.Add(RDL22dLine(BI, TownKindName(B.Kind), P.At, P.Yaw, Counter, P.Yaw, 0));
}

void ARDSection::BankDesk22(int32 BI, int32 RI)
{
	if (!RDClerks22() || !TownBlds.IsValidIndex(BI) || !Rooms.IsValidIndex(RI)) return;
	const FName DeskName(TEXT("Heaven.Reception22"));
	const FRDPiece* Dp = Pc(DeskName);
	if (!Dp || !Dp->Mesh) { UE_LOG(LogTemp, Warning, TEXT("RDL22 no Heaven.Reception22 (957 bank)")); return; }
	const FTownBld& B = TownBlds[BI];
	const FRoom& Rm = Rooms[RI];
	const float M = Generator->TileSize;
	const FVector In_ = -FVector(RDL22dDir4[B.DoorSide].X, RDL22dDir4[B.DoorSide].Y, 0.f);
	const FVector Across(In_.Y, -In_.X, 0.f);
	const FVector DoorW = TileWorld(B.DoorTile);
	// (its front (the pack's +X after its Adjust) toward the door)
	const float Yaw = (-In_).Rotation().Yaw;
	// (PR 6's review: laid among the room's footprints (FurnRoom: a piece that would stand in another is refused), never on the door's lane (the
	// tile row from the door in: MarkBlocked never blocks a room's lane tiles, so a desk on it stood in every path to the vault), off the cross
	// lane where the room allows it; the keeper's place behind it and hers before it on the room's floor and clear of furniture too)
	FurnRoom = RI;
	ON_SCOPE_EXIT { FurnRoom = -1; };
	// (the footprint measured on the mesh through its Adjust (FootOf): its middle's offset from the piece's origin, its depth and width)
	FVector Fc0; FVector2D Sz; float Front0;
	FootOf(Dp, FTransform(FRotator(0.f, Yaw, 0.f), FVector::ZeroVector), Fc0, Sz, Front0);
	const FVector Mo(Fc0.X, Fc0.Y, 0.f);
	const float HalfD = Sz.X * 0.5f, HalfW = Sz.Y * 0.5f;
	const FVector2D KeeperSz(80.f, 80.f);          // (his body (34 cm) and a little room)
	const FVector2D WaySz(100.f, FMath::Min(Sz.Y, 120.f));          // (where she stands before it)
	const float DoorAc = FVector::DotProduct(DoorW, Across), CrossIn = FVector::DotProduct(TileWorld(Rm.Lane), In_);
	const float Strip = M * 0.5f;
	bool bPut = false; bool bOnCross = false;
	FVector At = FVector::ZeroVector, Fc = FVector::ZeroVector, Keeper = FVector::ZeroVector;
	for (int32 Pass = 0; Pass < 2 && !bPut; ++Pass)
		for (const float Sd : { ShopSide21(BI), -ShopSide21(BI) })
		{
			if (bPut) break;
			for (const float FrontIn : { 100.f, 250.f, 400.f, 550.f })
			{
				if (bPut) break;
				for (const float Ex : { 0.f, 150.f, 300.f })
				{
					// (its near side 10 cm (and more) off the door's lane strip, its front FrontIn cm in from the door's tile)
					const FVector C = DoorW + In_ * (FrontIn + HalfD) + Across * (Sd * (Strip + 10.f + Ex + HalfW));
					const float Ac = FVector::DotProduct(C, Across) - DoorAc;
					if (FMath::Abs(Ac) - HalfW < Strip + 5.f) continue;          // (never across the door's line)
					const float Ci = FVector::DotProduct(C, In_) - CrossIn;
					const bool bCross = FMath::Abs(Ci) - HalfD < Strip + 5.f;
					if (Pass == 0 && bCross) continue;          // (off the cross lane first)
					const FVector K = C + In_ * (HalfD + 50.f), W = C - In_ * (HalfD + WaySz.X * 0.5f + 5.f);
					if (!OnRoomFloor(C, Yaw, Sz, RI) || !FootFree(C, Yaw, Sz, false)) continue;
					if (!OnRoomFloor(K, Yaw, KeeperSz, RI) || !FootFree(K, Yaw, KeeperSz, false)) continue;
					if (!OnRoomFloor(W, Yaw, WaySz, RI) || !FootFree(W, Yaw, WaySz, true)) continue;
					const FVector A = C - Mo;
					if (!AddPieceAt(DeskName, A, Yaw)) continue;
					if (!Generator->bTidyFurniture) AddFoot(C, Yaw, Sz, false, DeskName);          // (AddPiece adds it only under bTidyFurniture)
					AddFoot(K, Yaw, KeeperSz, false, TEXT("Keeper22"));
					AddFoot(W, Yaw, WaySz, true, TEXT("Desk22Way"));
					At = A; Fc = C; Keeper = K; bPut = true; bOnCross = bCross;
					break;
				}
			}
		}
	if (!bPut) { UE_LOG(LogTemp, Warning, TEXT("RDL22 no room for the bank's desk in building %d"), BI); return; }
	// (its whole box blocks the tiles it stands on, a lane's too (it keeps off the door's; a cross lane's tiles under it are blocked, so paths go round))
	MarkBlocked(Fc, Yaw, Sz, true);
	// (on its top: the monitor facing the keeper (behind the desk), the keyboard before it, the computer at its end)
	const float Top = Dp->Size.Z;
	const FQuat Q = FRotator(0.f, Yaw, 0.f).Quaternion();
	const FVector Fw = Q.GetForwardVector(), Rt = Q.GetRightVector();
	int32 NPut = 1;
	NPut += AddPiece(TEXT("Heaven.Monitor22"), FTransform(FRotator(0.f, Yaw + 180.f, 0.f), At + Fw * 8.f + FVector(0, 0, Top))) ? 1 : 0;
	NPut += AddPiece(TEXT("Heaven.Keyboard22"), FTransform(FRotator(0.f, Yaw + 180.f, 0.f), At - Fw * 18.f + FVector(0, 0, Top))) ? 1 : 0;
	// (the list of 2026-12-28, PR 3: the computer's 80 cm tower stands on the floor at the desk's end, as the towers' offices have it)
	if (RDRest34On()) NPut += PcOnFloor34(TEXT("Heaven.PcTower22"), At, Fw, Rt, (float)Dp->Size.X * 0.5f, (float)Dp->Size.Y * 0.5f, Yaw + 180.f) ? 1 : 0;
	else NPut += AddPiece(TEXT("Heaven.PcTower22"), FTransform(FRotator(0.f, Yaw + 180.f, 0.f), At + Rt * (Dp->Size.Y * 0.32f) + FVector(0, 0, Top))) ? 1 : 0;
	// (its keeper behind it: its measured half depth and 50 cm behind its middle (his 34 cm body clear of it), facing the door's wall; kept there)
	const float KeeperYaw = (-In_).Rotation().Yaw;
	for (FTownPost& P : TownPosts)
		if (P.Bld == BI && P.Role == ERDTownRole::Keeper) { P.At = FVector(Keeper.X, Keeper.Y, P.At.Z); P.Yaw = KeeperYaw; P.bKeepAt22 = true; }
	// (PR 6's run: the keeper 2.5 m from her before it and the stash in the vault at the back: F named nothing. The desk's front serves her
	// storage, as a shop's checkout serves its store)
	FTownSpot Sp; Sp.Kind = TS_Stash; Sp.At = Fc + Fw * (HalfD + 40.f); Sp.Yaw = Yaw + 180.f; Sp.Bld = BI;
	TownSpots.Add(Sp);
	// (the test's line: the desk's measured footprint, the way in and the door's tile, the desk's mesh)
	const FString Line = RDL22dLine(BI, TownKindName(B.Kind), Keeper, KeeperYaw, At, Yaw, NPut)
		+ FString::Printf(TEXT("|%.0f|%.0f|%.0f|%.0f|%.3f|%.3f|%.0f|%.0f|%s|%d"), Fc.X, Fc.Y, Sz.X, Sz.Y, In_.X, In_.Y, DoorW.X, DoorW.Y, *Dp->Mesh->GetName(), bOnCross ? 1 : 0);
	bool bHad = false;
	for (FString& L : Clerks22) if (L.StartsWith(FString::Printf(TEXT("clerk|%d|"), BI))) { L = Line; bHad = true; }
	if (!bHad) Clerks22.Add(Line);
}

int32 ARDSection::OuterDoorOpen22(int32 BI) const
{
	// (the building's own doors in its walls, its door and the door's partner leaf, as RDList30.cpp's: an inner door between two rooms of one
	// building lets nothing of the street in)
	if (!TownBlds.IsValidIndex(BI) || !Doors.IsValidIndex(TownBlds[BI].Door)) return -1;
	const int32 D = TownBlds[BI].Door;
	for (const int32 Di : { D, Doors[D].Partner })
		if (Doors.IsValidIndex(Di) && (GetDoorOpenAlpha(Di) > 0.02f || IsTargetOpen(true, Di))) return 1;
	return 0;
}

// ------------------------------------------------------------------------------------------------ item 13: the city shut out
static TAutoConsoleVariable<float> CVarRDCityHush22(TEXT("rd.CityHush22"), 0.15f,
	TEXT("The list of 2026-12-03 (item 13): the share of Heaven's city sound heard inside a building whose doors are all shut (1: all of it, as before)"));

static float RDCityHushMin22() { return FMath::Clamp(CVarRDCityHush22.GetValueOnGameThread(), 0.f, 1.f); }
/** the hush's steady rate a second: the whole way from 1 to rd.CityHush22 in 1.5 s (RDHeaven22.cpp's TickCitySound22) */
// (PR 6's run: a rate from the share slowed to nothing with rd.CityHush22 1 (the old rule): the hush came back from 0.15 at 0.03 a second.
// The default's whole way, 1 to 0.15, in 1.5 s whatever the share)
float RDCityHushMin22Rate() { return 0.85f / 1.5f; }

float ARDDungeonGenerator::CityHushTarget22(const FVector& Her, ARDSection* S) const
{
	if (!S) return 1.f;
	// (Closed Structures: in a building's own level (its inside lifted away, its door shut behind her) the city is shut out as behind a shut door)
	if (InBuilding17 >= 0) return RDCityHushMin22();
	// (PR 6's review: only the building's outer door counts (an open inner door brought the whole city back), read from the section's own
	// doors now, not from a list gathered once a section)
	const int32 BI = S->TownBuildingAt(Her);
	const float Door = S->OuterDoorOpen22(BI) == 0 ? RDCityHushMin22() : 1.f;
	// (the list of 2026-12-11, PR 7: the storey she stands on, whatever the door (RDList27g.cpp, rd.HushUp27))
	return FMath::Min(Door, HushUp27(Her, S, RDCityHushMin22()));
}
