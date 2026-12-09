// The list of 2026-12-03 (the second) (docs/improvements23.txt, its plan docs/improvements23_plan.md), PR 6: Heaven's floor plans.
//   - "hotel layouts are unnatural ... office layouts ... suburban house layouts ... clinics ... banks ... markets ... apartment layouts ... the
//     gear shop ... the barracks": every ordinary town building was one room the size of its footprint. A Heaven building of a kind with a plan
//     is laid as several rooms on the town's own 300 cm tiles with AddRoomRect and AddEdge, as the castle's and the cathedral's: the town's
//     paths (FindPath), the doors F opens (DoorEdges, each a mover of the town's), the interiors' hide, Closed Structures' records, the far lift,
//     the windows and the hush all read rooms and edges, so they keep working.
//   - The framework: a plan is a list of rooms in the plan's own coordinates (a along the building's depth from its back wall, b across from the
//     side the stair core takes), room 0 the open room (the circulation) under the others; FRDPlanBuilder23 lays rooms on the footprint (each
//     2 x 2 tiles or more), checks that the open room is one walkable piece reached from the door (or from the core's way in, upstairs), finds
//     each room a doorway onto it (or onto the room it opens off: Via), splits a room of two doorways on one side with a partition (the women's
//     and men's restrooms), and keeps the doorways, the ways to them and the core clear of furniture. A kind's fitter tries the plan's variants
//     from the fullest down and keeps the first that holds (rooms that do not fit are left out). PRs 8 and 9 add fitters (RDFit*23) for the
//     homes, apartments, hotel, clinic, bank, market, gear shop and barracks in FitPlan23 and their roles' furnishing in RDFurnishRole23.
//   - Walls between two rooms: partition boxes (Heaven.Wall23, 959 pieces: the engine's cube in plaster) along every tile edge where two rooms
//     meet, merged into runs along each line, a doorway's gap 120 cm wide and 222 cm high with a lintel; laid as the building's interior (Bld16:
//     hidden unless seen, recorded for Closed Structures, lifted with the inside). The ground floor's doorways get the town's own door leaves
//     (TownDoors), the upper storeys' stay open.
//   - Upper storeys have no rooms of the section (one tile grid): their plan is drawn the same way as partitions with open doorways and
//     furnished room by room (FurnishStoreys20 hands them here).
//   - The offices (TK_Office): the ground floor after office-floor1.jpg (the reception and the cubicle area by the door with the lift's core,
//     conference rooms A and B, private offices, the women's and men's restrooms, the break room, the electrical / server closet), the upper
//     storeys office-floor1 or offoce-floor2 (the datacentre with conference rooms and the break room), fitted to the footprint.
//   - Every Heaven footprint changes here (RDTownPlan.cpp: houses, apartment buildings, the hotel, the bank, the market, the clinic, the gear
//     shop, the barracks, the offices); rd.Plans23 0: one room and the footprints of before.
#include "RD/RDSection.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDTown.h"
#include "HAL/IConsoleManager.h"
#include "Engine/StaticMesh.h"
#include "Misc/ScopeExit.h"
#include "RD/RDPlanBuilder23.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList23f, Log, All);

static TAutoConsoleVariable<int32> CVarRDPlans23(TEXT("rd.Plans23"), 1,
	TEXT("The list of 2026-12-03 (the second), PR 6: 1 = Heaven's buildings planned as several rooms after the reference drawings (the offices now; the others by PRs 8-9) and their footprints by kind; 0 = one room each and the footprints of before (a town built after it changes)"));
bool RDPlans23On() { return CVarRDPlans23.GetValueOnGameThread() != 0; }

const TCHAR* RDPlanRoleName23(uint8 Role)
{
	switch (Role)
	{
	case PR23_Open: return TEXT("open"); case PR23_Lobby: return TEXT("lobby"); case PR23_Reception: return TEXT("reception");
	case PR23_Cubicles: return TEXT("cubicles"); case PR23_Conference: return TEXT("conference"); case PR23_Office: return TEXT("office");
	case PR23_Restrooms: return TEXT("restrooms"); case PR23_Break: return TEXT("break"); case PR23_Closet: return TEXT("closet");
	case PR23_Data: return TEXT("datacentre"); case PR23_Garage: return TEXT("garage"); case PR23_Entry: return TEXT("entry");
	case PR23_Living: return TEXT("living"); case PR23_Kitchen: return TEXT("kitchen"); case PR23_Dining: return TEXT("dining");
	case PR23_Bedroom: return TEXT("bedroom"); case PR23_Bath: return TEXT("bath"); case PR23_Laundry: return TEXT("laundry");
	case PR23_Corridor: return TEXT("corridor"); case PR23_Unit: return TEXT("unit"); case PR23_GuestRoom: return TEXT("guestroom");
	case PR23_Exam: return TEXT("exam"); case PR23_Waiting: return TEXT("waiting"); case PR23_Lab: return TEXT("lab");
	case PR23_Vault: return TEXT("vault"); case PR23_Teller: return TEXT("teller"); case PR23_Sales: return TEXT("sales");
	case PR23_Stock: return TEXT("stock"); case PR23_Bay: return TEXT("bay"); case PR23_Parts: return TEXT("parts");
	case PR23_DayRoom: return TEXT("dayroom"); case PR23_Latrine: return TEXT("latrine"); case PR23_Showers: return TEXT("showers");
	case PR23_Dorm: return TEXT("dorm"); default: return TEXT("?");
	}
}

static const FName RDP23Wall(TEXT("Heaven.Wall23"));
// (a partition's thickness; a doorway's half width and its height over the floor (Modern.Doorway's opening: 120 x 224))
static constexpr float RDP23WallT = 12.f;
static constexpr float RDP23DoorHalf = 60.f;
static constexpr float RDP23DoorH = 222.f;

// ================================================================================================ the builder
namespace
{
	/** office-floor1.jpg (the ground floor and an office storey) and offoce-floor2.jpg (bData: the datacentre storey) fitted to the footprint:
	 *  - the far column (b W-2, W-1), from the front: the break room, private offices (the datacentre's conference rooms), conference B the rest;
	 *  - the front's core-side corner: the women's and men's restrooms (one room split), the electrical / server closet behind it, private
	 *    offices on along the core-side wall up to the core's way in;
	 *  - the back between the core and the far column's hall: conference A and private offices on along the back;
	 *  - the open room: the reception by the door, the cubicle area (the datacentre's racks), the core with the lift and stair.
	 *  Variants from the fullest down (far-column offices, conference A, the closet); the first that holds */
	bool RDFitOffice23(FRDPlanBuilder23& Pb, bool bData, FRDPlanStorey23& Out)
	{
		const int32 D = Pb.D, W = Pb.W;
		if (D < 5 || W < 6) return false;
		const int32 Cb = D >= 8 ? 3 : 2;
		const int32 NOffMax = FMath::Max(0, (D - 4) / 2);
		// (the reception desk's tile beside the way in: on the side away from the restrooms' corner first (beside them it took one of their two
		// doorways: measured on every office footprint offline), the other side, or none at all: the last resort)
		const int32 DeskSides[3] = { 1, -1, 0 };
		for (int32 Dk = 0; Dk < (Pb.bEntry ? 3 : 1); ++Dk)
		for (int32 NOff = NOffMax; NOff >= 0; --NOff)
			for (int32 bA = bData ? 0 : 1; bA >= 0; --bA)
				for (int32 bCl = bData ? 0 : 1; bCl >= 0; --bCl)
				{
					Pb.Desk = Pb.bEntry && DeskSides[Dk] != 0 ? FIntPoint(D - 2, Pb.DoorB + DeskSides[Dk]) : FIntPoint(-1, -1);
					Pb.Reset(bData ? TEXT("datacentre") : Pb.bEntry ? TEXT("reception and cubicle area") : TEXT("cubicle area"), bData ? PR23_Data : Pb.bEntry ? PR23_Reception : PR23_Cubicles);
					if (Pb.Add(TEXT("break room"), PR23_Break, D - 2, D, W - 2, W) < 0) continue;
					int32 A1 = D - 2; bool bBad = false;
					for (int32 K = 0; K < NOff && !bBad; ++K)
					{
						if (Pb.Add(bData ? FString::Printf(TEXT("conference room %d"), K + 2) : FString::Printf(TEXT("office %d"), K + 1), bData ? PR23_Conference : PR23_Office, A1 - 2, A1, W - 2, W) < 0) bBad = true;
						else A1 -= 2;
					}
					if (bBad || A1 < 2) continue;
					if (Pb.Add(bData ? FString(TEXT("conference room 1")) : FString(TEXT("conference B")), PR23_Conference, 0, A1, W - 2, W) < 0) continue;
					int32 NextOffice = NOff + 1;
					if (!bData)
					{
						if (Pb.Add(TEXT("restrooms"), PR23_Restrooms, D - 2, D, 0, 2) < 0) continue;
						int32 Ae = D - 2;
						if (bCl && D - 4 >= (Pb.bCore ? 4 : 2) && Pb.Add(TEXT("electrical and server closet"), PR23_Closet, D - 4, D - 2, 0, 2) >= 0) Ae = D - 4;
						for (int32 A = Pb.bCore ? 4 : 0; A + 2 <= Ae; A += 2)
							if (Pb.Add(FString::Printf(TEXT("office %d"), NextOffice), PR23_Office, A, A + 2, 0, 2) >= 0) ++NextOffice;
					}
					// (conference A in the back beside the core, the far column's hall kept open (b W - 3); private offices on along the back)
					const int32 Cb0 = Pb.bCore ? 4 : 0, Hall = W - 3;
					if (bA && Hall - Cb0 >= 2)
					{
						const int32 Wa = FMath::Min(4, Hall - Cb0);
						if (Pb.Add(TEXT("conference A"), PR23_Conference, 0, Cb, Cb0, Cb0 + Wa) >= 0)
							for (int32 B = Cb0 + Wa; B + 2 <= Hall; B += 2)
								if (Pb.Add(FString::Printf(TEXT("office %d"), NextOffice), PR23_Office, 0, 2, B, B + 2) >= 0) ++NextOffice;
					}
					if (!Pb.Has(PR23_Break) || !Pb.Has(PR23_Conference) || (!bData && !Pb.Has(PR23_Restrooms))) continue;
					if (!Pb.Valid(Out)) continue;
					Out.Name = bData ? TEXT("office-floor2") : TEXT("office-floor1");
					return true;
				}
		return false;
	}

	ERDRoomKind RDPlanRoomKind23(uint8 Role)
	{
		switch (Role)
		{
		case PR23_Break: case PR23_Kitchen: return ERDRoomKind::Kitchen;
		case PR23_Closet: case PR23_Stock: case PR23_Parts: case PR23_Vault: return ERDRoomKind::Storeroom;
		case PR23_Restrooms: case PR23_Bath: case PR23_Latrine: case PR23_Showers: return ERDRoomKind::GuardRoom;
		case PR23_Bedroom: case PR23_GuestRoom: case PR23_Dorm: return ERDRoomKind::Barracks;
		default: return ERDRoomKind::Library;
		}
	}
}

// ================================================================================================ fitting a building
bool ARDSection::FitPlan23(int32 BI, FRDBldPlan23& P) const
{
	if (!Generator || !TownBlds.IsValidIndex(BI)) return false;
	const FTownBld& B = TownBlds[BI];
	// (PR 6: the offices. PRs 8 and 9 add their fitters here: the houses and apartment buildings (TK_Home by Home23), the hotel (TK_Tavern),
	// the clinic (TK_Healer), the bank (TK_Storehouse), the market and shops (TK_Store, TK_Shop), the gear shop (TK_Smithy), the barracks)
	if (B.Kind == TK_Home || B.Kind == TK_Tavern) return FitHomes23(BI, P);          // (PR 8: RDList23g.cpp)
	if ((B.Kind != TK_Office && !RDServiceKind23(B.Kind)) || B.State != 0) return false;          // (PR 9: Heaven's services, RDList23h.cpp)
	const float M = Generator->TileSize;
	const int32 Nx = B.DoorSide < 2 ? B.Max.X - B.Min.X : B.Max.Y - B.Min.Y;
	const int32 Ny = B.DoorSide < 2 ? B.Max.Y - B.Min.Y : B.Max.X - B.Min.X;
	P = FRDBldPlan23();
	P.D = Nx; P.W = Ny;
	// (the door's column as HeavenCorePlan20 reads it, and the core's side: the back corner away from the door's half (its first choice))
	const int32 DoorCell = B.DoorSide < 2 ? B.DoorTile.Y - B.Min.Y : B.DoorTile.X - B.Min.X;
	const FVector Yw = FRotator(0, TownBldYaw(B), 0).RotateVector(FVector(0, 1, 0));
	const bool bYUp = (B.DoorSide < 2 ? Yw.Y : Yw.X) > 0.f;
	const int32 DoorK = bYUp ? DoorCell : Ny - 1 - DoorCell;
	const float DoorY = (DoorK + 0.5f) * M - Ny * M * 0.5f;
	P.bMirror = DoorY < 0.f;
	P.DoorB = P.bMirror ? Ny - 1 - DoorK : DoorK;
	P.bCore = CoreWanted20(BI);
	FRDPlanBuilder23 Pb; Pb.D = Nx; Pb.W = Ny; Pb.DoorB = P.DoorB; Pb.bCore = P.bCore;
	// (the upper storeys exist only over a core (its slabs): one plan a storey, the datacentre now and then, by the building's own seed)
	const int32 Ns = P.bCore ? B.Storeys : 1;
	for (int32 K = 0; K < Ns; ++K)
	{
		FRDPlanStorey23 S;
		Pb.bEntry = K == 0;
		const bool bData = K > 0 && B.Storeys >= 3 && ((B.Seed >> (3 + K)) & 3u) == 0u;
		if (RDServiceKind23(B.Kind)) { if (!FitService23(BI, P, Pb, S)) return false; }          // (PR 9: Heaven's services, RDList23h.cpp)
		else
		if (!RDFitOffice23(Pb, bData, S) && (!bData || !RDFitOffice23(Pb, false, S))) return false;
		P.Storeys.Add(MoveTemp(S));
	}
	return true;
}

FIntPoint ARDSection::PlanTile23(const FTownBld& B, const FRDBldPlan23& P, int32 A, int32 Bb) const
{
	const float M = Generator->TileSize;
	const int32 J = P.bMirror ? P.W - 1 - Bb : Bb;
	return WorldToLocal(TownBldPoint(B, (A + 0.5f) * M - P.D * M * 0.5f, (J + 0.5f) * M - P.W * M * 0.5f, 0.f));
}

FVector ARDSection::PlanPoint23(const FTownBld& B, const FRDBldPlan23& P, float U, float V, float Z) const
{
	const float M = Generator->TileSize;
	const float Yj = P.bMirror ? P.W * M - V : V;
	return TownBldPoint(B, U - P.D * M * 0.5f, Yj - P.W * M * 0.5f, Z);
}

float ARDSection::PlanYaw23(const FTownBld& B, const FRDBldPlan23& P, float Theta) const
{
	return TownBldYaw(B) + (P.bMirror ? -Theta : Theta);
}

bool ARDSection::HeavenPlanRooms23(int32 BI, TFunctionRef<int32(int32, const FIntRect&, ERDRoomKind, FIntPoint)> AddRoom, TFunctionRef<void(FIntPoint, FIntPoint)> AddEdgeF)
{
	if (!Generator || Generator->TownPlan != 5 || !RDPlans23On() || !TownBlds.IsValidIndex(BI)) return false;
	FRDBldPlan23 P;
	if (!FitPlan23(BI, P) || P.Storeys.Num() == 0) return false;
	const FTownBld& B = TownBlds[BI];
	FRDPlanStorey23& S = P.Storeys[0];
	auto LocalRect = [&](const FRDPlanRoom23& Rm)
	{
		const FIntPoint A = PlanTile23(B, P, Rm.A0, Rm.B0), C = PlanTile23(B, P, Rm.A1 - 1, Rm.B1 - 1);
		return FIntRect(A.ComponentMin(C), A.ComponentMax(C) + FIntPoint(1, 1));
	};
	auto SideOf = [](const FIntPoint& D) { return D.X < 0 ? 0 : D.X > 0 ? 1 : D.Y < 0 ? 2 : 3; };
	// (the open room first, over the whole footprint (its lane through the door), the others laid over it: each tile's owner the last room laid)
	for (int32 I = 0; I < S.Rooms.Num(); ++I)
	{
		FRDPlanRoom23& Rm = S.Rooms[I];
		FIntPoint Lane;
		if (I == 0)
		{
			const FIntPoint Mid((B.Min.X + B.Max.X - 1) / 2, (B.Min.Y + B.Max.Y - 1) / 2);
			Lane = B.DoorSide < 2 ? FIntPoint(Mid.X, B.DoorTile.Y) : FIntPoint(B.DoorTile.X, Mid.Y);
		}
		else
		{
			Lane = PlanTile23(B, P, (Rm.A0 + Rm.A1 - 1) / 2, (Rm.B0 + Rm.B1 - 1) / 2);
			for (const FRDPlanDoor23& Dr : S.Doors) if (Dr.Ra == I) { Lane = PlanTile23(B, P, Dr.Ta.X, Dr.Ta.Y); break; }
		}
		// (e23b: a split room (the restrooms) is two of the section's rooms, a half each, its doorway each: as one room the town's path went in by
		// one half's doorway and through the partition to the other's tile)
		const FRDPlanDoor23* D1 = nullptr; const FRDPlanDoor23* D2 = nullptr;
		if (I > 0 && Rm.bSplit) for (const FRDPlanDoor23& Dr : S.Doors) if (Dr.Ra == I) { if (!D1) D1 = &Dr; else if (!D2) D2 = &Dr; }
		if (D1 && D2)
		{
			const bool bAlongB = D1->Ta.X == D2->Ta.X;          // (the halves across b: each its doorway's b; else each its doorway's a)
			FRDPlanRoom23 H1 = Rm, H2 = Rm;
			if (bAlongB) { H1.B0 = D1->Ta.Y; H1.B1 = D1->Ta.Y + 1; H2.B0 = D2->Ta.Y; H2.B1 = D2->Ta.Y + 1; }
			else { H1.A0 = D1->Ta.X; H1.A1 = D1->Ta.X + 1; H2.A0 = D2->Ta.X; H2.A1 = D2->Ta.X + 1; }
			Rm.Section = AddRoom(BI, LocalRect(H1), RDPlanRoomKind23(Rm.Role), PlanTile23(B, P, D1->Ta.X, D1->Ta.Y));
			Rm.Section2 = AddRoom(BI, LocalRect(H2), RDPlanRoomKind23(Rm.Role), PlanTile23(B, P, D2->Ta.X, D2->Ta.Y));
			continue;
		}
		Rm.Section = AddRoom(BI, I == 0 ? FIntRect(B.Min, B.Max) : LocalRect(Rm), RDPlanRoomKind23(Rm.Role), Lane);
	}
	// (the ground floor's kept tiles (its doorways, the ways to them; not the core): no bed nor anything MarkBlocked lays takes them later (e23b:
	// a bed made for a sleeper with none took the hall's last tile before conference B's doorway, the tile nearest a wall)
	for (const FIntPoint& T : S.Keep) if (!(P.bCore && T.X < P.CoreA && T.Y < P.CoreB)) KeptLocal23.Add(PlanTile23(B, P, T.X, T.Y));
	// (its own door first: the building's door is its first edge (TownDoors), then the rooms' doorways)
	const FIntPoint Out = B.DoorTile + RDP23Dir4[B.DoorSide];
	if (Rooms.IsValidIndex(S.Rooms[0].Section)) Rooms[S.Rooms[0].Section].bDoorSide[B.DoorSide] = true;
	AddEdgeF(B.DoorTile, Out);
	for (const FRDPlanDoor23& Dr : S.Doors)
	{
		const FIntPoint Ta = PlanTile23(B, P, Dr.Ta.X, Dr.Ta.Y), Tb = PlanTile23(B, P, Dr.Tb.X, Dr.Tb.Y);
		AddEdgeF(Ta, Tb);
		Swing23Room.Add(EdgeKey(Ta, Tb), Ta);          // (its leaf swings into its room: TownDoors)
		const int32 Sd = SideOf(Tb - Ta);
		if (S.Rooms.IsValidIndex(Dr.Ra))
		{
			// (a split room's half: the one whose tiles hold its doorway)
			const int32 Ri = RoomAtLocal(Ta);
			const int32 Rs = Ri >= 0 && Ri == S.Rooms[Dr.Ra].Section2 ? Ri : S.Rooms[Dr.Ra].Section;
			if (Rooms.IsValidIndex(Rs)) Rooms[Rs].bDoorSide[Sd] = true;
		}
		if (S.Rooms.IsValidIndex(Dr.Rb) && Rooms.IsValidIndex(S.Rooms[Dr.Rb].Section)) Rooms[S.Rooms[Dr.Rb].Section].bDoorSide[Sd ^ 1] = true;
	}
	UE_LOG(LogRDList23f, Verbose, TEXT("RDPLAN23 building %d (%s): %s, %d rooms, %d doorways, %d storeys planned"), BI, *RDTownKindName(B.Kind), *S.Name, S.Rooms.Num(), S.Doors.Num(), P.Storeys.Num());
	Plans23.Add(BI, MoveTemp(P));
	return true;
}

// ================================================================================================ a storey laid: partitions, furniture, lights
void ARDSection::FurnishPlan23(int32 BI, int32 K)
{
	FRDBldPlan23* Pp = Plans23.Find(BI);
	if (!Pp || !Pp->Storeys.IsValidIndex(K) || !TownBlds.IsValidIndex(BI)) return;
	FRDBldPlan23& P = *Pp;
	FRDPlanStorey23& S = P.Storeys[K];
	const FTownBld& B = TownBlds[BI];
	const float M = Generator->TileSize;
	const int32 D = P.D, W = P.W;
	// (the floor's top (RDHeaven20's RDH20Floor) and the ceiling: the next slab's underside, or the roof's)
	const float Z = 4.f + 300.f * K;
	const float Top = K >= B.Storeys - 1 ? 2.f + 300.f * B.Storeys - 1.f : 300.f * (K + 1) - 29.f;
	const float Yaw0 = TownBldYaw(B);
	const int32 FurnWas = FurnRoom;
	FurnRoom = -1;          // (the plan places its own pieces clear of each other and of the walls: no room footprints' refusal)
	ON_SCOPE_EXIT { FurnRoom = FurnWas; };
	if (K == 0) Feet.Reset();
	S.Walls = 0; S.Pieces = 0; S.Unblocked = 0;
	auto RoomAtP = [&](int32 A, int32 Bb) { return A >= 0 && Bb >= 0 && A < D && Bb < W ? S.Grid[A * W + Bb] : -1; };
	// ---- the walls' ids: a room's own, the second half of a split room its own too (the partition between its two doorways)
	TArray<int32> Wid; Wid.SetNum(D * W);
	for (int32 I = 0; I < D * W; ++I) Wid[I] = S.Grid[I] * 2;
	TArray<int32> SplitDoors;
	for (int32 R = 1; R < S.Rooms.Num(); ++R)
	{
		const FRDPlanRoom23& Rm = S.Rooms[R];
		if (!Rm.bSplit) continue;
		TArray<const FRDPlanDoor23*> Ds;
		for (const FRDPlanDoor23& Dr : S.Doors) if (Dr.Ra == R) Ds.Add(&Dr);
		if (Ds.Num() != 2) continue;
		// (the axis along the doorways' side: the two doorway tiles differ on it; the second's half takes the tiles at its coordinate)
		const bool bAlongB = Ds[0]->Ta.X == Ds[1]->Ta.X;
		for (int32 A = Rm.A0; A < Rm.A1; ++A)
			for (int32 Bb = Rm.B0; Bb < Rm.B1; ++Bb)
				if ((bAlongB ? Bb : A) == (bAlongB ? Ds[1]->Ta.Y : Ds[1]->Ta.X)) Wid[A * W + Bb] = R * 2 + 1;
	}
	auto WidAt = [&](int32 A, int32 Bb) { return A >= 0 && Bb >= 0 && A < D && Bb < W ? Wid[A * W + Bb] : -1; };
	auto IsDoorEdge = [&](const FIntPoint& X, const FIntPoint& Y)
	{
		for (const FRDPlanDoor23& Dr : S.Doors) if ((Dr.Ta == X && Dr.Tb == Y) || (Dr.Ta == Y && Dr.Tb == X)) return true;
		return false;
	};
	// ---- the partitions: on every tile edge where two rooms (or two halves) meet, merged into runs along each line; a doorway's gap and lintel
	auto WallBox = [&](float U0, float U1, float V0, float V1, float Z0, float Z1)
	{
		if (U1 - U0 < 1.f || V1 - V0 < 1.f || Z1 - Z0 < 1.f) return;
		const FVector C = PlanPoint23(B, P, (U0 + U1) * 0.5f, (V0 + V1) * 0.5f, Z0);
		AddPiece(HvWallPiece23(BI, RDP23Wall), FTransform(FRotator(0, Yaw0, 0), C, FVector((U1 - U0) / 100.f, (V1 - V0) / 100.f, (Z1 - Z0) / 100.f)));          // (PR 7: in the building's paint, RDList23i.cpp)
		++S.Walls;
	};
	const float Ht = RDP23WallT * 0.5f, Ext = Ht - 1.f;          // (a run's end reaches 1 cm short of the far face of the wall it meets: no shared face)
	for (int32 Axis = 0; Axis < 2; ++Axis)
	{
		// (Axis 0: the lines across a (u = L * M), segments along b; Axis 1: the lines across b (v = L * M), segments along a)
		const int32 NL = Axis == 0 ? D : W, NS = Axis == 0 ? W : D;
		for (int32 L = 1; L < NL; ++L)
		{
			float RunS = 0.f; bool bRun = false, bRunGap = false;
			auto Close = [&](float E, bool bEndGap)
			{
				if (!bRun) return;
				const float S0 = RunS - (bRunGap ? 0.f : Ext), S1 = E + (bEndGap ? 0.f : Ext);
				const float Lc = L * M;
				if (Axis == 0) WallBox(Lc - Ht, Lc + Ht, S0, S1, Z, Top); else WallBox(S0, S1, Lc - Ht, Lc + Ht, Z, Top);
				bRun = false;
			};
			for (int32 Sg = 0; Sg < NS; ++Sg)
			{
				const FIntPoint X = Axis == 0 ? FIntPoint(L - 1, Sg) : FIntPoint(Sg, L - 1), Y = Axis == 0 ? FIntPoint(L, Sg) : FIntPoint(Sg, L);
				const bool bWall = WidAt(X.X, X.Y) != WidAt(Y.X, Y.Y);
				const float S0 = Sg * M;
				if (!bWall) { Close(S0, false); continue; }
				if (!IsDoorEdge(X, Y)) { if (!bRun) { bRun = true; RunS = S0; bRunGap = false; } continue; }
				// (a doorway: the run up to its gap, a lintel over it, a run from its far side)
				if (!bRun) { bRun = true; RunS = S0; bRunGap = false; }
				const float G0 = S0 + M * 0.5f - RDP23DoorHalf, G1 = S0 + M * 0.5f + RDP23DoorHalf;
				Close(G0, true);
				const float Lc = L * M, Th = Ht - 0.5f;          // (the lintel a hair thinner than the wall: its faces never on the runs')
				if (Axis == 0) WallBox(Lc - Th, Lc + Th, G0 - Ext, G1 + Ext, Z + RDP23DoorH, Top); else WallBox(G0 - Ext, G1 + Ext, Lc - Th, Lc + Th, Z + RDP23DoorH, Top);
				bRun = true; RunS = G1; bRunGap = true;
			}
			Close(NS * M, false);
		}
	}
	// ---- the furniture: each piece's box in the plan's cm (u, v), clear of the others, of the walls, of the doorways and the ways kept
	TArray<FBox2D> Used;
	TArray<FBox2D> Zones;
	for (const FRDPlanDoor23& Dr : S.Doors)
	{
		// (a doorway's zone: 150 cm across its middle and 165 cm into either room)
		const FVector2D Mid((Dr.Ta.X + Dr.Tb.X + 1) * M * 0.5f, (Dr.Ta.Y + Dr.Tb.Y + 1) * M * 0.5f);
		const bool bAlongU = Dr.Ta.X != Dr.Tb.X;
		const FVector2D H = bAlongU ? FVector2D(165.f, 75.f) : FVector2D(75.f, 165.f);
		Zones.Add(FBox2D(Mid - H, Mid + H));
	}
	if (K == 0)
	{
		// (the building's own door: its zone inside)
		const FVector2D Mid((D - 0.5f) * M + M * 0.5f, (P.DoorB + 0.5f) * M);
		Zones.Add(FBox2D(Mid - FVector2D(200.f, 75.f), Mid + FVector2D(10.f, 75.f)));
	}
	// (the open room's kept tiles: its ways; a room's own doorway tile is kept by the doorway's zone alone, so its sink or shelf may stand beside it)
	for (const FIntPoint& T : S.Keep)
		if (RoomAtP(T.X, T.Y) == 0) Zones.Add(FBox2D(FVector2D(T.X * M + 15.f, T.Y * M + 15.f), FVector2D((T.X + 1) * M - 15.f, (T.Y + 1) * M - 15.f)));
	auto SizeOf = [&](FName Nm, float Theta, FVector& Sz) -> bool
	{
		const FRDPiece* Pc_ = Pc(Nm);
		if (!Pc_ || (!Pc_->Mesh && !Pc_->ActorClass)) return false;
		Sz = Pc_->Size;
		return true;
	};
	auto Half = [](const FVector& Sz, float Theta)
	{
		const int32 Q = ((FMath::RoundToInt(Theta / 90.f) % 4) + 4) % 4;
		return Q % 2 == 0 ? FVector2D(Sz.X * 0.5f, Sz.Y * 0.5f) : FVector2D(Sz.Y * 0.5f, Sz.X * 0.5f);
	};
	// (inside its room (or half): the box less 12 cm round lies on tiles of that wall id, 22 cm in from the footprint's edge)
	// (PR 8: the piece's own box, not one grown by 12 cm: grown, every piece Against() lays was refused (24 cm off an outer wall's line its grown
	// box stood 12 cm from the edge; 10 cm off a partition it reached into the next room's tile))
	auto Inside = [&](const FBox2D& Bx, int32 Wd)
	{
		const FBox2D E(Bx.Min + FVector2D(1.f), Bx.Max - FVector2D(1.f));
		if (Bx.Min.X < 22.f || Bx.Min.Y < 22.f || Bx.Max.X > D * M - 22.f || Bx.Max.Y > W * M - 22.f) return false;
		const int32 A0 = FMath::FloorToInt(E.Min.X / M), A1 = FMath::FloorToInt((E.Max.X - 0.01f) / M), B0 = FMath::FloorToInt(E.Min.Y / M), B1 = FMath::FloorToInt((E.Max.Y - 0.01f) / M);
		for (int32 A = A0; A <= A1; ++A) for (int32 Bb = B0; Bb <= B1; ++Bb) if (WidAt(A, Bb) != Wd) return false;
		return true;
	};
	const int32 PiecesBefore = S.Pieces;
	// (a piece at (U, V) turned Theta (its front +X along the plan's (cos, sin)), ZOff over the floor; checked unless bFree)
	auto Put = [&](FName Nm, float U, float V, float Theta, int32 Wd, float ZOff = 0.f, bool bFree = false) -> bool
	{
		FVector Sz;
		if (!SizeOf(Nm, Theta, Sz)) return false;
		const FRDPiece* Pc_ = Pc(Nm);
		const bool bCol = Pc_->bCollision;
		const FVector2D H = Half(Sz, Theta);
		const FBox2D Bx(FVector2D(U, V) - H, FVector2D(U, V) + H);
		if (!bFree)
		{
			if (!Inside(Bx, Wd)) return false;
			if (bCol)
			{
				const FBox2D Sh(Bx.Min + FVector2D(1.f), Bx.Max - FVector2D(1.f));
				for (const FBox2D& Zb : Zones) if (Sh.Intersect(Zb)) return false;
				for (const FBox2D& Ub : Used) if (Sh.Intersect(Ub)) return false;
			}
		}
		const FVector At = PlanPoint23(B, P, U, V, Z + ZOff);
		const float Yaw = PlanYaw23(B, P, Theta);
		AddPiece(Nm, FTransform(FRotator(0, Yaw, 0), At));
		++S.Pieces;
		if (bCol && ZOff < 30.f)
		{
			Used.Add(Bx);
			if (K == 0)
			{
				// (the ground floor: the town's paths keep off it (its tiles under it but the kept ones), later pieces off its footprint)
				const FBox2D Sh(Bx.Min + FVector2D(15.f), Bx.Max - FVector2D(15.f));
				if (Sh.Min.X < Sh.Max.X && Sh.Min.Y < Sh.Max.Y)
					for (int32 A = FMath::FloorToInt(Sh.Min.X / M); A <= FMath::FloorToInt(Sh.Max.X / M); ++A)
						for (int32 Bb = FMath::FloorToInt(Sh.Min.Y / M); Bb <= FMath::FloorToInt(Sh.Max.Y / M); ++Bb)
						{
							if (S.Keep.Contains(FIntPoint(A, Bb)) || A < 0 || Bb < 0 || A >= D || Bb >= W) continue;
							const FIntPoint Lt = PlanTile23(B, P, A, Bb);
							if (In(Lt)) Blocked[Idx(Lt)] = 1;
						}
				AddFoot(At, Yaw, FVector2D(Sz.X, Sz.Y), false, Nm);
			}
		}
		return true;
	};
	// (a tile's side is a wall of its room: the next tile another wall id or outside, not a doorway)
	auto WallSide = [&](const FIntPoint& T, int32 Sd)
	{
		const FIntPoint N = T + RDP23Dir4[Sd];
		return WidAt(N.X, N.Y) != WidAt(T.X, T.Y) && !IsDoorEdge(T, N);
	};
	// (a piece's back to the wall on side Sd of tile T, at Off (-1 to 1) along the wall)
	auto Against = [&](FName Nm, const FIntPoint& T, int32 Sd, float Off, float ZOff = 0.f) -> bool
	{
		FVector Sz;
		if (!SizeOf(Nm, 0.f, Sz) || !WallSide(T, Sd)) return false;
		const FIntPoint N = T + RDP23Dir4[Sd];
		const float Gap = (WidAt(N.X, N.Y) < 0 ? 24.f : Ht + 4.f) + Sz.X * 0.5f;
		const float Theta = Sd == 0 ? 0.f : Sd == 1 ? 180.f : Sd == 2 ? 90.f : -90.f;
		const float Cu = (T.X + 0.5f) * M, Cv = (T.Y + 0.5f) * M;
		const float Room_ = FMath::Max(0.f, M * 0.5f - Sz.Y * 0.5f - 14.f);
		float U = Cu, V = Cv;
		if (Sd < 2) { U = (Sd == 0 ? T.X * M + Gap : (T.X + 1) * M - Gap); V = Cv + Off * Room_; }
		else { V = (Sd == 2 ? T.Y * M + Gap : (T.Y + 1) * M - Gap); U = Cu + Off * Room_; }
		return Put(Nm, U, V, Theta, WidAt(T.X, T.Y), ZOff);
	};
	auto TilesOf = [&](int32 Wd) { TArray<FIntPoint> O; for (int32 A = 0; A < D; ++A) for (int32 Bb = 0; Bb < W; ++Bb) if (WidAt(A, Bb) == Wd) O.Add(FIntPoint(A, Bb)); return O; };
	auto DirTheta = [](const FIntPoint& Dd) { return Dd.X > 0 ? 0.f : Dd.X < 0 ? 180.f : Dd.Y > 0 ? 90.f : -90.f; };
	auto SideOfDir = [](const FIntPoint& Dd) { return Dd.X < 0 ? 0 : Dd.X > 0 ? 1 : Dd.Y < 0 ? 2 : 3; };
	// (the furniture tiles of the open room: its own tiles less the kept ones and the core)
	auto FreeOpen = [&]()
	{
		TArray<FIntPoint> O;
		for (int32 A = 0; A < D; ++A) for (int32 Bb = 0; Bb < W; ++Bb)
			if (RoomAtP(A, Bb) == 0 && !S.Keep.Contains(FIntPoint(A, Bb)) && !(P.bCore && A < P.CoreA && Bb < P.CoreB) && FIntPoint(A, Bb) != S.Desk) O.Add(FIntPoint(A, Bb));
		return O;
	};
	const FVector DeskSz = Pc(TEXT("Heaven.Desk23")) ? Pc(TEXT("Heaven.Desk23"))->Size : FVector(100.f, 180.f, 75.f);
	// (a desk with its chair, screen, keyboard and computer, the one sitting at it facing Theta's way)
	auto Desk = [&](float U, float V, float Theta, int32 Wd, bool bPanel) -> bool
	{
		const FVector2D F(FMath::Cos(FMath::DegreesToRadians(Theta)), FMath::Sin(FMath::DegreesToRadians(Theta)));
		const FVector2D Sd(-F.Y, F.X);
		if (!Put(TEXT("Heaven.Desk23"), U, V, Theta, Wd)) return false;
		const float Dz = DeskSz.Z;
		Put(TEXT("Heaven.OfficeChair23"), U - F.X * (DeskSz.X * 0.5f + 40.f), V - F.Y * (DeskSz.X * 0.5f + 40.f), Theta, Wd);
		Put(TEXT("Heaven.Monitor23"), U + F.X * 20.f, V + F.Y * 20.f, Theta + 180.f, Wd, Dz, true);
		Put(TEXT("Heaven.Keyboard23"), U - F.X * 18.f, V - F.Y * 18.f, Theta + 180.f, Wd, Dz, true);
		Put(TEXT("Heaven.PcTower23"), U + F.X * 10.f + Sd.X * (DeskSz.Y * 0.5f + 25.f), V + F.Y * 10.f + Sd.Y * (DeskSz.Y * 0.5f + 25.f), Theta, Wd);
		if (bPanel) Put(TEXT("Heaven.Partition23"), U + F.X * (DeskSz.X * 0.5f + 12.f), V + F.Y * (DeskSz.X * 0.5f + 12.f), Theta, Wd);
		return true;
	};
	// ---- PR 8: the tools handed to the homes' and hotel's furnishing (RDList23g.cpp)
	auto Free8 = [&](const FBox2D& Bx, int32 Wd) -> bool
	{
		if (!Inside(Bx, Wd)) return false;
		const FBox2D Sh(Bx.Min + FVector2D(1.f), Bx.Max - FVector2D(1.f));
		for (const FBox2D& Zb : Zones) if (Sh.Intersect(Zb)) return false;
		for (const FBox2D& Ub : Used) if (Sh.Intersect(Ub)) return false;
		return true;
	};
	auto Block8 = [&](const FBox2D& Bx)
	{
		Used.Add(Bx);
		if (K != 0) return;
		const FBox2D Sh(Bx.Min + FVector2D(15.f), Bx.Max - FVector2D(15.f));
		if (Sh.Min.X >= Sh.Max.X || Sh.Min.Y >= Sh.Max.Y) return;
		for (int32 A = FMath::FloorToInt(Sh.Min.X / M); A <= FMath::FloorToInt(Sh.Max.X / M); ++A)
			for (int32 Bb = FMath::FloorToInt(Sh.Min.Y / M); Bb <= FMath::FloorToInt(Sh.Max.Y / M); ++Bb)
			{
				if (S.Keep.Contains(FIntPoint(A, Bb)) || A < 0 || Bb < 0 || A >= D || Bb >= W) continue;
				const FIntPoint Lt = PlanTile23(B, P, A, Bb);
				if (In(Lt)) Blocked[Idx(Lt)] = 1;
			}
		const FVector2D C2 = Bx.GetCenter();
		AddFoot(PlanPoint23(B, P, C2.X, C2.Y, Z), Yaw0, Bx.GetSize(), false, TEXT("Enclosure23"));
	};
	FRDPlanFurn23 Cx8{ BI, K, Z, Top, M, D, W, &P, &S, Put, Against, WidAt, WallSide, Free8, Block8, WallBox };
	// ---- PR 8 end
	// (PR 9: these helpers as Heaven's services' furnishing sees them (RDList23h.cpp))
	auto WidAt23 = [&](int32 A, int32 Bb) { return WidAt(A, Bb); };
	const FRDPlanKit23 Kit23{ Put, Against, WallSide, TilesOf, Desk, Inside, WidAt23, Used, Zones };
	int32 Reception = 0, Pods = 0;
	for (int32 R = 0; R < S.Rooms.Num(); ++R)
	{
		const FRDPlanRoom23& Rm = S.Rooms[R];
		const int32 Wd = R * 2;
		TArray<const FRDPlanDoor23*> Ds;
		for (const FRDPlanDoor23& Dr : S.Doors) if (Dr.Ra == R) Ds.Add(&Dr);
		const FVector2D Ctr((Rm.A0 + Rm.A1) * M * 0.5f, (Rm.B0 + Rm.B1) * M * 0.5f);
		// (its first doorway's way in: from the doorway's tile into the room)
		const FIntPoint DIn = Ds.Num() ? Ds[0]->Ta - Ds[0]->Tb : FIntPoint(-1, 0);
		const FIntPoint Far = Ds.Num() ? FIntPoint(DIn.X ? (DIn.X > 0 ? Rm.A1 - 1 : Rm.A0) : Ds[0]->Ta.X, DIn.Y ? (DIn.Y > 0 ? Rm.B1 - 1 : Rm.B0) : Ds[0]->Ta.Y) : FIntPoint(Rm.A0, Rm.B0);
		switch (Rm.Role)
		{
		case PR23_Reception: case PR23_Cubicles: case PR23_Open: case PR23_Data:
		{
			// (the reception: its desk on a tile beside the way in, facing the door, its chair behind; a sofa by the front wall the other side)
			if (Rm.Role == PR23_Reception && K == 0)
			{
				// (the plan's own tile for it (its ways go round it), else a tile by the way in that no way takes)
				TArray<FIntPoint> Cands;
				if (S.Desk.X >= 0) Cands.Add(S.Desk);
				Cands.Append({ FIntPoint(D - 2, P.DoorB - 1), FIntPoint(D - 2, P.DoorB + 1), FIntPoint(D - 3, P.DoorB - 1), FIntPoint(D - 3, P.DoorB + 1) });
				for (const FIntPoint& T : Cands)
				{
					if (RoomAtP(T.X, T.Y) != 0 || S.Keep.Contains(T)) continue;
					const float U = (T.X + 0.5f) * M, V = (T.Y + 0.5f) * M;
					if (!Put(TEXT("Heaven.Reception23"), U, V, 0.f, Wd)) continue;
					const FRDPiece* Rp = Pc(TEXT("Heaven.Reception23"));
					const float Rd = Rp ? (float)Rp->Size.X : 90.f;
					Put(TEXT("Heaven.OfficeChair23"), U - Rd * 0.5f - 45.f, V, 0.f, Wd);
					Put(TEXT("Heaven.Monitor23"), U, V, 180.f, Wd, Rp ? (float)Rp->Size.Z : 100.f, true);
					++Reception;
					// (the waiting sofa against the front wall on the door's other side)
					const FIntPoint O(D - 1, P.DoorB + (T.Y < P.DoorB ? 1 : -1) * 2);
					if (RoomAtP(O.X, O.Y) == 0 && !S.Keep.Contains(O)) { Against(TEXT("Heaven.SofaSmall23"), O, 1, 0.f); Against(TEXT("Heaven.Planter23"), O, 1, 1.f); }
					break;
				}
			}
			// (the cubicles: a pod a tile, rows facing alternately, a panel behind each desk; the datacentre: two racks a tile and an aisle)
			// (the list of 2026-12-05, PR 5: "the racks are facing the wrong way": two a tile faced the tile's own middle, a gap too narrow to walk,
			// their backs to the walkways. Under rd.Racks24 every other row of free tiles is an aisle; a rack tile's racks stand back to back, each
			// front to the aisle (or kept way) it borders, one of 966's machines each by a hash (RDList24e.cpp))
			extern bool RDRacks24On(); extern bool RDRackFlip24();
			if (Rm.Role == PR23_Data && RDRacks24On())
			{
				const TArray<FIntPoint> Free24 = FreeOpen();
				const TSet<FIntPoint> FreeSet(Free24);
				auto IsCoreT = [&](const FIntPoint& T) { return P.bCore && T.X >= 0 && T.X < P.CoreA && T.Y >= 0 && T.Y < P.CoreB; };
				// (the rows of racks across b, of parity Par; the other rows aisles: the parity whose rack tiles border the most aisles)
				auto RackT = [&](const FIntPoint& T, int32 Par) { return FreeSet.Contains(T) && ((T.Y % 2) + 2) % 2 == Par; };
				auto Aisle = [&](const FIntPoint& T, int32 Par)
				{
					if (RoomAtP(T.X, T.Y) != 0 || IsCoreT(T) || T == S.Desk) return false;
					return S.Keep.Contains(T) || (FreeSet.Contains(T) && !RackT(T, Par));
				};
				int32 Par = 0, BestN = -1;
				for (int32 Pq = 0; Pq < 2; ++Pq)
				{
					int32 N_ = 0;
					for (const FIntPoint& T : Free24) if (RackT(T, Pq)) for (const int32 Sg : { -1, 1 }) N_ += Aisle(T + FIntPoint(0, Sg), Pq) ? 1 : 0;
					if (N_ > BestN) { BestN = N_; Par = Pq; }
				}
				const float Flip = RDRackFlip24() ? 180.f : 0.f;
				for (const FIntPoint& T : Free24)
				{
					if (!RackT(T, Par)) continue;
					const float U = (T.X + 0.5f) * M, V = (T.Y + 0.5f) * M;
					int32 N_ = 0;
					// (each side across b that borders an aisle: a rack there facing it; else along a)
					for (int32 Ax = 0; Ax < 2 && N_ == 0; ++Ax)
						for (const int32 Sg : { -1, 1 })
						{
							const FIntPoint Dd = Ax == 0 ? FIntPoint(0, Sg) : FIntPoint(Sg, 0);
							const FIntPoint An = T + Dd;
							if (!Aisle(An, Par)) continue;
							const float Ur = U + Dd.X * 85.f, Vr = V + Dd.Y * 85.f;
							const float Theta = DirTheta(Dd);
							// (the list of 2026-12-07, PR 7: under rd.Racks25 the row's hash stepped one slot a rack along it, RDList25k.cpp)
							extern bool RDRacks25On(); extern uint32 RDRackHash25(uint32 RowHash, int32 Along);
							const uint32 HRk = RDRacks25On()
								? RDRackHash25(HashCombine(HashCombine(GetTypeHash(BI), GetTypeHash(K)), HashCombine(GetTypeHash(Ax == 0 ? T.Y : T.X), GetTypeHash(Sg * 2 + Ax))), Ax == 0 ? T.X : T.Y)
								: HashCombine(HashCombine(GetTypeHash(BI), GetTypeHash(K)), HashCombine(GetTypeHash(T), GetTypeHash(Sg * 2 + Ax)));
							const FName Rk = RackPiece24(HRk);
							if (!Put(Rk, Ur, Vr, Theta + Flip, Wd)) continue;
							++N_;
							const FVector Wc = PlanPoint23(B, P, Ur, Vr, Z), Wa = PlanPoint23(B, P, (An.X + 0.5f) * M, (An.Y + 0.5f) * M, Z);
							const FVector Fw = FRotator(0, PlanYaw23(B, P, Theta), 0).Vector();
							Storeys20.Add(FString::Printf(TEXT("rack24|%d|%d|%.0f|%.0f|%.0f|%.3f|%.3f|%s|%.0f|%.0f|%d"), BI, K, Wc.X, Wc.Y, Wc.Z, Fw.X, Fw.Y, *Rk.ToString(), Wa.X, Wa.Y, RDRackFlip24() ? 1 : 0));
						}
					if (N_ == 0) for (int32 Sd = 0; Sd < 4; ++Sd) if (Against(TEXT("Heaven.Chiller23"), T, Sd, 0.f)) break;
					Pods += N_;
				}
			}
			else
			for (const FIntPoint& T : FreeOpen())
			{
				const float U = (T.X + 0.5f) * M, V = (T.Y + 0.5f) * M;
				if (Rm.Role == PR23_Data)
				{
					int32 N_ = 0;
					for (const float Sg : { -1.f, 1.f }) N_ += Put(TEXT("Heaven.ServerRack23"), U, V + Sg * 85.f, Sg > 0 ? -90.f : 90.f, Wd) ? 1 : 0;
					if (N_ == 0) for (int32 Sd = 0; Sd < 4; ++Sd) if (Against(TEXT("Heaven.Chiller23"), T, Sd, 0.f)) break;
					Pods += N_;
				}
				else
				{
					const float Theta = (T.X % 2 == 0) ? 180.f : 0.f;
					if (Desk(U + (Theta > 90.f ? 30.f : -30.f), V, Theta, Wd, true)) ++Pods;
					else if (Desk(U, V, Theta, Wd, false)) ++Pods;
				}
			}
			break;
		}
		case PR23_Office:
		{
			// (the desk in the middle pulled back from the doorway, facing it; a shelf against the far wall, a plant in a corner)
			const float Theta = DirTheta(FIntPoint(-DIn.X, -DIn.Y));
			const FVector2D Bk(-DIn.X, -DIn.Y);
			for (const float Pull : { 40.f, 0.f, 90.f })
				if (Desk(Ctr.X - Bk.X * Pull, Ctr.Y - Bk.Y * Pull, Theta, Wd, false)) break;
			const int32 FarSd = SideOfDir(DIn);
			if (!Against(TEXT("Heaven.Shelving23"), Far, FarSd, 0.6f)) Against(TEXT("Heaven.Drawers23"), Far, FarSd, -0.6f);
			for (const FIntPoint& T : TilesOf(Wd)) { bool bDone = false; for (int32 Sd = 0; Sd < 4 && !bDone; ++Sd) bDone = Against(TEXT("Heaven.Planter23"), T, Sd, 1.f); if (bDone) break; }
			break;
		}
		case PR23_Conference:
		{
			// (the board table along the room's long way, pulled back from the doorway, chairs both sides, a whiteboard on an inner wall)
			const bool bLongU = Rm.A1 - Rm.A0 >= Rm.B1 - Rm.B0;
			const float Theta = bLongU ? 0.f : 90.f;
			FVector Ts;
			const bool bBoard = SizeOf(TEXT("Heaven.BoardTable23"), Theta, Ts) && Ts.X <= ((bLongU ? Rm.A1 - Rm.A0 : Rm.B1 - Rm.B0) * M - 180.f);
			const FName Tb = bBoard ? FName(TEXT("Heaven.BoardTable23")) : FName(TEXT("Heaven.LunchTable23"));
			SizeOf(Tb, Theta, Ts);
			FVector2D At = Ctr;
			bool bTable = false;
			for (const float Pull : { 70.f, 0.f, 140.f })
			{
				At = Ctr - FVector2D(DIn.X, DIn.Y) * -Pull;
				if (Put(Tb, At.X, At.Y, Theta, Wd)) { bTable = true; break; }
			}
			if (bTable)
			{
				const FVector2D Al = bLongU ? FVector2D(1, 0) : FVector2D(0, 1), Ac(-Al.Y, Al.X);
				const int32 Per = FMath::Max(2, FMath::FloorToInt(Ts.X / 90.f));
				for (int32 Q = 0; Q < Per; ++Q)
				{
					const float Uq = ((Q + 0.5f) / Per - 0.5f) * Ts.X;
					for (const float Sg : { -1.f, 1.f })
					{
						const FVector2D Cp = At + Al * Uq + Ac * Sg * (Ts.Y * 0.5f + 32.f);
						Put(TEXT("Heaven.Chair23"), Cp.X, Cp.Y, FMath::RadiansToDegrees(FMath::Atan2(-Ac.Y * Sg, -Ac.X * Sg)), Wd);
					}
				}
			}
			bool bWb = false;
			for (const FIntPoint& T : TilesOf(Wd)) { for (int32 Sd = 0; Sd < 4 && !bWb; ++Sd) if (RDP23Dir4[Sd] != FIntPoint(-DIn.X, -DIn.Y)) bWb = Against(TEXT("Heaven.Whiteboard23"), T, Sd, 0.f); if (bWb) break; }
			break;
		}
		case PR23_Restrooms:
		{
			// (each half (or the room): toilets in stalls against the wall farthest from its doorway, a sink and a towel dispenser by the doorway's
			// tile on a side wall, a bin)
			const int32 Halves = Rm.bSplit ? 2 : 1;
			for (int32 Hf = 0; Hf < Halves; ++Hf)
			{
				const FRDPlanDoor23* Dr = Ds.IsValidIndex(Hf) ? Ds[Hf] : nullptr;
				if (!Dr) break;
				const int32 Wh = WidAt(Dr->Ta.X, Dr->Ta.Y);
				const FIntPoint In_ = Dr->Ta - Dr->Tb;
				// (the half's far tile along the way in)
				FIntPoint Ft = Dr->Ta;
				while (WidAt(Ft.X + In_.X, Ft.Y + In_.Y) == Wh) Ft += In_;
				const int32 FarSd = SideOfDir(In_);
				for (const float Off : { -0.55f, 0.55f }) Against(TEXT("Heaven.Toilet23"), Ft, FarSd, Off);
				// (the stalls' panels: out from the far wall between and beside the toilets)
				{
					const FVector2D Fc((Ft.X + 0.5f) * M, (Ft.Y + 0.5f) * M), Inw(-In_.X, -In_.Y), Al(-Inw.Y, Inw.X);
					const FVector2D Wall = Fc + FVector2D(In_.X, In_.Y) * (M * 0.5f - 75.f);
					const float Pt = DirTheta(FIntPoint(FMath::RoundToInt(Al.X), FMath::RoundToInt(Al.Y)));          // (a panel runs along its own Y: turned so that it runs out from the wall)
					for (const float Q : { 0.f, -1.f, 1.f })
					{
						const FVector2D Pq = Wall + Al * (Q * 118.f);
						Put(TEXT("Heaven.Partition23"), Pq.X, Pq.Y, Pt, Wh);
					}
				}
				for (const int32 Sd : { 0, 1, 2, 3 })
				{
					if (RDP23Dir4[Sd] == In_ || RDP23Dir4[Sd] == FIntPoint(-In_.X, -In_.Y)) continue;
					if (Against(TEXT("Heaven.Sink23"), Dr->Ta, Sd, 0.f)) { Against(TEXT("Heaven.TowelDispenser23"), Dr->Ta, Sd, 0.9f, 0.f); break; }
				}
				for (int32 Sd = 0; Sd < 4; ++Sd) if (Against(TEXT("Heaven.Bin23"), Ft, Sd, -0.95f)) break;
			}
			break;
		}
		case PR23_Break:
		{
			// (the kitchen's units, its sink and the fridge along the wall farthest from the doorway; a table with four chairs)
			const int32 FarSd = SideOfDir(DIn);
			TArray<FIntPoint> Row;
			for (const FIntPoint& T : TilesOf(Wd)) if (WallSide(T, FarSd) && ((DIn.X != 0 && T.X == Far.X) || (DIn.Y != 0 && T.Y == Far.Y))) Row.Add(T);
			const FName Units[3] = { TEXT("Heaven.Kitchen23"), TEXT("Heaven.KitchenSink23"), TEXT("Heaven.Fridge23") };
			int32 Ui = 0;
			for (const FIntPoint& T : Row) for (const float Off : { -0.6f, 0.6f }) if (Ui < 3 && Against(Units[Ui], T, FarSd, Off)) ++Ui;
			FVector Ls;
			if (SizeOf(TEXT("Heaven.LunchTable23"), 0.f, Ls))
				for (const float Pull : { -40.f, 0.f, 60.f })
				{
					const FVector2D At = Ctr + FVector2D(DIn.X, DIn.Y) * Pull;
					if (!Put(TEXT("Heaven.LunchTable23"), At.X, At.Y, 0.f, Wd)) continue;
					for (const float Sg : { -1.f, 1.f }) for (const float Uq : { -0.25f, 0.25f })
						Put(TEXT("Heaven.Chair23"), At.X + Uq * Ls.X, At.Y + Sg * (Ls.Y * 0.5f + 32.f), Sg > 0 ? -90.f : 90.f, Wd);
					break;
				}
			Against(TEXT("Heaven.WaterDispenser23"), Far, FarSd, -0.95f);
			break;
		}
		case PR23_Closet:
		{
			// (the electrical and server closet: racks and shelving along its walls)
			int32 N_ = 0;
			for (const FIntPoint& T : TilesOf(Wd))
				for (int32 Sd = 0; Sd < 4; ++Sd)
					if (Against(N_ % 2 ? TEXT("Heaven.StorageShelving23") : TEXT("Heaven.ServerRack23"), T, Sd, 0.f)) { ++N_; break; }
			break;
		}
		default:          // (PR 8: the homes' and hotel's roles, RDList23g.cpp; PR 9: Heaven's services' rooms, RDList23h.cpp)
			if (TownBlds[BI].Kind == TK_Home || TownBlds[BI].Kind == TK_Tavern) FurnishHomeRole23(Cx8, R); else FurnishService23(BI, K, R, Kit23);
			break;
		}
		// ---- the room's light: the ceiling's panels every other tile; on the ground floor a steady white light a room (the open room one per
		// four of its tiles), the storeys over it lit through their windows by the panels as before
		// (the list of 2026-12-05, PR 5: "a panel is going through the player": none over the core (the lift's shaft its car rides up through,
		// the stair's openings; rd.HvLift24, RDList24e.cpp))
		extern bool RDHvLift24On();
		const bool bNoCorePanel24 = RDHvLift24On() && P.bCore;
		for (const FIntPoint& T : TilesOf(Wd))
		{
			if (bNoCorePanel24 && ((T.X < P.CoreA && T.Y < P.CoreB) || InCore20(PlanPoint23(B, P, (T.X + 0.5f) * M, (T.Y + 0.5f) * M, 0.f)))) continue;
			if ((T.X + T.Y) % 2 == 0) AddPiece(TEXT("Heaven.CeilingPanel20"), FTransform(FRotator(0, Yaw0, 0), PlanPoint23(B, P, (T.X + 0.5f) * M, (T.Y + 0.5f) * M, HvPanelZ25(BI, K, 300.f * K + 268.f))), true);          // (the list of 2026-12-07, PR 8: under the ceiling's face)
		}
		if (K == 0)
		{
			if (R == 0)
			{
				// (the open room: a light about every third tile each way, at a corner of open tiles)
				for (int32 A = 1; A < D; A += 3) for (int32 Bb = 1; Bb < W; Bb += 3)
					if (RoomAtP(A, Bb) == 0 && RoomAtP(A - 1, Bb - 1) == 0) AddLight(PlanPoint23(B, P, A * M, Bb * M, 250.f), FLinearColor(0.96f, 0.97f, 1.f), 80.f, 800.f, false, 0.f);
			}
			else AddLight(PlanPoint23(B, P, Ctr.X, Ctr.Y, 250.f), FLinearColor(0.96f, 0.97f, 1.f), 60.f, 650.f, false, 0.f);
		}
		if (Rm.bSplit)
		{
			// (the restrooms' second half: its own ceiling panels were laid by the first loop only over this half's id: lay the other's)
			for (const FIntPoint& T : TilesOf(Wd + 1))
				if ((T.X + T.Y) % 2 == 0) AddPiece(TEXT("Heaven.CeilingPanel20"), FTransform(FRotator(0, Yaw0, 0), PlanPoint23(B, P, (T.X + 0.5f) * M, (T.Y + 0.5f) * M, HvPanelZ25(BI, K, 300.f * K + 268.f))), true);          // (the list of 2026-12-07, PR 8: under the ceiling's face)
		}
	}
	// (the ground floor's kept tiles (its doorways, the ways to them) walkable whatever laid before marked them: never the core's)
	if (K == 0)
		for (const FIntPoint& T : S.Keep)
		{
			if (P.bCore && T.X < P.CoreA && T.Y < P.CoreB) continue;
			const FIntPoint Lt = PlanTile23(B, P, T.X, T.Y);
			if (In(Lt) && Blocked[Idx(Lt)]) { Blocked[Idx(Lt)] = 0; ++S.Unblocked; }
		}
	UE_LOG(LogRDList23f, Verbose, TEXT("RDPLAN23 building %d storey %d (%s): %d walls, %d pieces (%d pods, %d reception)"), BI, K, *S.Name, S.Walls, S.Pieces - PiecesBefore, Pods, Reception);
}

// ================================================================================================ for the tests
TArray<FString> ARDSection::GetBldRooms23(int32 BI) const
{
	TArray<FString> Out;
	const FRDBldPlan23* Pp = Plans23.Find(BI);
	if (!Pp || !TownBlds.IsValidIndex(BI) || !Generator) { Out.Add(TEXT("none")); return Out; }
	const FRDBldPlan23& P = *Pp;
	const FTownBld& B = TownBlds[BI];
	const float M = Generator->TileSize;
	Out.Add(FString::Printf(TEXT("plan|%d|%s|%d|%d|%d|%d|%d|%d"), BI, *RDTownKindName(B.Kind), B.Storeys, P.D, P.W, P.DoorB, P.bMirror ? 1 : 0, P.bCore ? 1 : 0));
	{
		const FIntPoint Out_ = B.DoorTile + RDP23Dir4[B.DoorSide];
		const FVector A = TileWorld(B.DoorTile), C = TileWorld(Out_);
		const int32* Di = DoorEdges.Find(EdgeKey(B.DoorTile, Out_));
		Out.Add(FString::Printf(TEXT("outer|%.0f|%.0f|%.0f|%.0f|%d"), A.X, A.Y, C.X, C.Y, Di ? *Di : -1));
	}
	for (int32 K = 0; K < P.Storeys.Num(); ++K)
	{
		const FRDPlanStorey23& S = P.Storeys[K];
		const float Z = 4.f + 300.f * K;
		auto W_ = [&](int32 A, int32 Bb) { return TileWorld(PlanTile23(B, P, A, Bb), Z); };
		int32 NWall = 0;
		TArray<FString> Walls;
		for (int32 A = 0; A < P.D; ++A)
			for (int32 Bb = 0; Bb < P.W; ++Bb)
				for (const FIntPoint& Dd : { FIntPoint(1, 0), FIntPoint(0, 1) })
				{
					const FIntPoint T2(A + Dd.X, Bb + Dd.Y);
					if (T2.X >= P.D || T2.Y >= P.W) continue;
					const int32 Ra = S.Grid[A * P.W + Bb], Rb = S.Grid[T2.X * P.W + T2.Y];
					if (Ra == Rb) continue;
					bool bDoor = false;
					for (const FRDPlanDoor23& Dr : S.Doors) if ((Dr.Ta == FIntPoint(A, Bb) && Dr.Tb == T2) || (Dr.Tb == FIntPoint(A, Bb) && Dr.Ta == T2)) bDoor = true;
					if (bDoor) continue;
					const FVector Pa = W_(A, Bb), Pb_ = W_(T2.X, T2.Y);
					Walls.Add(FString::Printf(TEXT("wall|%d|%d|%d|%.0f|%.0f|%.0f|%.0f|%.0f"), K, Ra, Rb, Pa.X, Pa.Y, Pb_.X, Pb_.Y, Pa.Z));
					++NWall;
				}
		Out.Add(FString::Printf(TEXT("storey|%d|%s|%d|%d|%d|%d|%.0f"), K, *S.Name, S.Rooms.Num(), S.Doors.Num(), S.Walls, S.Pieces, GetActorLocation().Z + Z));
		for (int32 R = 0; R < S.Rooms.Num(); ++R)
		{
			const FRDPlanRoom23& Rm = S.Rooms[R];
			int32 Tiles = 0; FVector Sum = FVector::ZeroVector;
			for (int32 A = 0; A < P.D; ++A) for (int32 Bb = 0; Bb < P.W; ++Bb) if (S.Grid[A * P.W + Bb] == R) { ++Tiles; Sum += W_(A, Bb); }
			const FVector C = Tiles ? Sum / Tiles : FVector::ZeroVector;
			FVector In_ = R == 0 ? W_(P.D - 2, P.DoorB) : C;
			for (const FRDPlanDoor23& Dr : S.Doors) if (Dr.Ra == R) { In_ = W_(Dr.Ta.X, Dr.Ta.Y); break; }
			Out.Add(FString::Printf(TEXT("room|%d|%d|%d|%s|%s|%d|%d|%d|%d|%d|%.0f|%.0f|%.0f|%.0f|%d"), K, R, K == 0 ? Rm.Section : -1, *Rm.Name, RDPlanRoleName23(Rm.Role),
				Rm.A0, Rm.A1, Rm.B0, Rm.B1, Tiles, C.X, C.Y, In_.X, In_.Y, Rm.bSplit ? 1 : 0));
		}
		for (const FRDPlanDoor23& Dr : S.Doors)
		{
			const FVector Pa = W_(Dr.Ta.X, Dr.Ta.Y), Pb_ = W_(Dr.Tb.X, Dr.Tb.Y);
			int32 Di = -1;
			if (K == 0) if (const int32* F = DoorEdges.Find(EdgeKey(PlanTile23(B, P, Dr.Ta.X, Dr.Ta.Y), PlanTile23(B, P, Dr.Tb.X, Dr.Tb.Y)))) Di = *F;
			Out.Add(FString::Printf(TEXT("door|%d|%d|%d|%.0f|%.0f|%.0f|%.0f|%d"), K, Dr.Ra, Dr.Rb, Pa.X, Pa.Y, Pb_.X, Pb_.Y, Di));
		}
		Out.Append(Walls);
		// (the ground floor's kept tiles as the town's paths see them now: "keep|<a>|<b>|<x>|<y>|<blocked>|<owner>|<core>", then
		// "unblocked|<n>" (kept tiles some earlier laying had blocked, freed by FurnishPlan23))
		if (K == 0)
		{
			for (const FIntPoint& T : S.Keep)
			{
				const FIntPoint Lt = PlanTile23(B, P, T.X, T.Y);
				const FVector Pw = TileWorld(Lt, Z);
				Out.Add(FString::Printf(TEXT("keep|%d|%d|%.0f|%.0f|%d|%d|%d"), T.X, T.Y, Pw.X, Pw.Y, In(Lt) && Blocked[Idx(Lt)] ? 1 : 0, In(Lt) ? (int32)Owner[Idx(Lt)] : -1,
					P.bCore && T.X < P.CoreA && T.Y < P.CoreB ? 1 : 0));
			}
			Out.Add(FString::Printf(TEXT("unblocked|%d"), S.Unblocked));
		}
	}
	return Out;
}

TArray<FString> ARDSection::GetPlans23() const
{
	TArray<FString> Out;
	int32 Homes = 0, Houses = 0, Apts = 0, Offices = 0, Hotels = 0;
	for (const FTownBld& B : TownBlds)
	{
		if (B.Kind == TK_Home) { ++Homes; Houses += B.Home23 == 1 ? 1 : 0; Apts += B.Home23 == 2 ? 1 : 0; }
		Offices += B.Kind == TK_Office ? 1 : 0; Hotels += B.Kind == TK_Tavern ? 1 : 0;
	}
	Out.Add(FString::Printf(TEXT("plans23|%d|%d|%d|%d|%d|%d|%d|%d|%d"), RDPlans23On() ? 1 : 0, TownBlds.Num(), Plans23.Num(), Homes, Houses, Apts, TownBeds.Num(), Offices, Hotels));
	for (int32 BI = 0; BI < TownBlds.Num(); ++BI)
	{
		const FTownBld& B = TownBlds[BI];
		const int32 Nx = B.DoorSide < 2 ? B.Max.X - B.Min.X : B.Max.Y - B.Min.Y;
		const int32 Ny = B.DoorSide < 2 ? B.Max.Y - B.Min.Y : B.Max.X - B.Min.X;
		Out.Add(FString::Printf(TEXT("foot|%d|%s|%d|%d|%d|%d|%d"), BI, *RDTownKindName(B.Kind), B.Home23, Nx, Ny, B.Storeys, B.State));
		if (const FRDBldPlan23* Pp = Plans23.Find(BI))
			Out.Add(FString::Printf(TEXT("bld|%d|%s|%d|%d|%d|%d|%d|%d"), BI, *RDTownKindName(B.Kind), B.Home23, B.Storeys, Nx, Ny,
				Pp->Storeys.Num() ? Pp->Storeys[0].Rooms.Num() : 0, Pp->Storeys.Num() ? Pp->Storeys[0].Doors.Num() : 0));
	}
	return Out;
}
