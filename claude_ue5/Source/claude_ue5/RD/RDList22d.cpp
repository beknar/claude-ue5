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

FTransform ARDSection::BankDeskAt22(int32 BI) const
{
	// (the desk across the way in on the side with more room, 1.6 m aside from the door's line and 2.4 m in; its front (the pack's +X after its
	// Adjust) toward the door)
	const FTownBld& B = TownBlds[BI];
	const FVector In_ = -FVector(RDL22dDir4[B.DoorSide].X, RDL22dDir4[B.DoorSide].Y, 0.f);
	const FVector Across(In_.Y, -In_.X, 0.f);
	const FVector At = TileWorld(B.DoorTile) + In_ * 240.f + Across * (ShopSide21(BI) * 160.f);
	return FTransform(FRotator(0.f, (-In_).Rotation().Yaw, 0.f), At);
}

void ARDSection::Clerk22(int32 BI, FTownPost& P)
{
	if (!RDClerks22() || !TownBlds.IsValidIndex(BI)) return;
	const FTownBld& B = TownBlds[BI];
	const FVector In_ = -FVector(RDL22dDir4[B.DoorSide].X, RDL22dDir4[B.DoorSide].Y, 0.f);
	const FVector Across(In_.Y, -In_.X, 0.f);
	const float Side = ShopSide21(BI);
	FVector Counter; float CounterYaw;
	if (B.Kind == TK_Storehouse)
	{
		// (the bank's keeper behind the desk, 1.1 m further in, facing the door)
		const FTransform D = BankDeskAt22(BI);
		Counter = D.GetLocation(); CounterYaw = D.Rotator().Yaw;
		P.At = Counter + In_ * 110.f; P.Yaw = (-In_).Rotation().Yaw;
	}
	else
	{
		// (the shop's clerk where posted (230 cm aside, the checkout at 130), facing the checkout and the shop's floor beyond it)
		Counter = TileWorld(B.DoorTile) + In_ * 260.f + Across * (Side * 130.f); CounterYaw = (-Across * Side).Rotation().Yaw;
		P.Yaw = (-Across * Side).Rotation().Yaw;
	}
	P.bKeepAt22 = true;
	Clerks22.Add(FString::Printf(TEXT("clerk|%d|%s|%.0f|%.0f|%.1f|%.0f|%.0f|%.1f|0"), BI, *TownKindName(B.Kind), P.At.X, P.At.Y, P.Yaw, Counter.X, Counter.Y, CounterYaw));
}

void ARDSection::BankDesk22(int32 BI, int32 RI)
{
	if (!RDClerks22() || !TownBlds.IsValidIndex(BI)) return;
	const FTransform D = BankDeskAt22(BI);
	const FRDPiece* Dp = Generator->Piece(TEXT("Heaven.Reception22"));
	if (!Dp || !Dp->Mesh) { UE_LOG(LogTemp, Warning, TEXT("RDL22 no Heaven.Reception22 (957 bank)")); return; }
	const float Yaw = D.Rotator().Yaw;
	AddPiece(TEXT("Heaven.Reception22"), FTransform(FRotator(0.f, Yaw, 0.f), D.GetLocation()));
	MarkBlocked(D.GetLocation(), Yaw, FVector2D(FMath::Max(Dp->Size.X, 60.f), FMath::Max(Dp->Size.Y, 120.f)));
	// (on its top: the monitor facing the keeper (behind the desk), the keyboard before it, the computer at its end)
	const float Top = Dp->Size.Z;
	const FVector Fw = D.GetRotation().GetForwardVector(), Rt = D.GetRotation().GetRightVector();
	int32 NPut = 1;
	NPut += AddPiece(TEXT("Heaven.Monitor22"), FTransform(FRotator(0.f, Yaw + 180.f, 0.f), D.GetLocation() + Fw * 8.f + FVector(0, 0, Top))) ? 1 : 0;
	NPut += AddPiece(TEXT("Heaven.Keyboard22"), FTransform(FRotator(0.f, Yaw + 180.f, 0.f), D.GetLocation() - Fw * 18.f + FVector(0, 0, Top))) ? 1 : 0;
	NPut += AddPiece(TEXT("Heaven.PcTower22"), FTransform(FRotator(0.f, Yaw + 180.f, 0.f), D.GetLocation() + Rt * (Dp->Size.Y * 0.32f) + FVector(0, 0, Top))) ? 1 : 0;
	for (FString& L : Clerks22) if (L.StartsWith(FString::Printf(TEXT("clerk|%d|"), BI))) L = L.LeftChop(1) + FString::FromInt(NPut);
	// (PR 6's run: the desk is 2 m deep, the keeper 2.5 m from her before it and the stash in the vault at the back: F named nothing. The desk's
	// front serves her storage, as a shop's checkout serves its store)
	FTownSpot Sp; Sp.Kind = TS_Stash; Sp.At = D.GetLocation() + Fw * (Dp->Size.X * 0.5f + 40.f); Sp.Yaw = Yaw + 180.f; Sp.Bld = BI;
	TownSpots.Add(Sp);
}

// ------------------------------------------------------------------------------------------------ item 13: the city shut out
static TAutoConsoleVariable<float> CVarRDCityHush22(TEXT("rd.CityHush22"), 0.15f,
	TEXT("The list of 2026-12-03 (item 13): the share of Heaven's city sound heard inside a building whose doors are all shut (1: all of it, as before)"));

float ARDDungeonGenerator::CityHushTarget22(const FVector& Her, ARDSection* S) const
{
	if (!S) return 1.f;
	// (Closed Structures: in a building's own level (its inside lifted away, its door shut behind her) the city is shut out as behind a shut door)
	if (InBuilding17 >= 0) return FMath::Clamp(CVarRDCityHush22.GetValueOnGameThread(), 0.f, 1.f);
	const int32 BI = S->TownBuildingAt(Her);
	if (BI < 0 || !TownInt16.IsValidIndex(BI) || TownInt16[BI].Doors.Num() == 0) return 1.f;
	for (const int32 D : TownInt16[BI].Doors) if (S->GetDoorOpenAlpha(D) > 0.02f || S->IsTargetOpen(true, D)) return 1.f;
	return FMath::Clamp(CVarRDCityHush22.GetValueOnGameThread(), 0.f, 1.f);
}

