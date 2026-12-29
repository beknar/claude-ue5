// The list of 2026-12-03 (the second) (docs/improvements23.txt, its plan docs/improvements23_plan.md), PR 8: Heaven's homes, apartments and hotel.
//   - "suburban house layouts ... apartment layouts ... hotel layouts are unnatural": the homes and the hotel are planned on PR 6's framework
//     (RDList23f.cpp: rooms on the town's 300 cm tiles, inner doors the town's movers, the upper storeys' partitions with open doorways).
//   - Houses (house-plan1.jpg; Home23 1, one storey): the garage on the street side with a car in it and the laundry nook, the kitchen with its
//     island, the master bedroom with its bath and walk-in closet, bedrooms 2 and 3 (the second bath in bedroom 2), the open room the entry,
//     the living room and the dining. Rooms are found by a small search over the footprint (every room 2 x 2 tiles or more, each at the place
//     the drawing gives it as near as it fits); rooms that do not fit are left out, the last first.
//   - Apartment buildings (apart-building-8floors.png, apart-building-1unit.png; Home23 2): a corridor the building's length (the stair core
//     and lift at its back end), units both sides mirrored, each the drawing's unit: the living room with the kitchen, the entry and the
//     dining (one room), the bedroom opening off it with the bath and the closet; every storey alike (the ground floor's door column kept).
//     A household a unit of the ground floor (up to rd.AptHouseholds23), each in its unit's beds.
//   - The hotel (architectural-floor-plan-drawing.jpg; TK_Tavern): the lobby by the door with the reception desk (the innkeeper behind it, F at
//     its front serves the hotel), its seats and the bar; guest rooms each with a private bath off a central hallway on every floor, the
//     storage closet at the hallway's far end, the stair and lift.
//   - Finer things are enclosures inside a room: a bath (partitions round a tub, a toilet and a sink), a walk-in closet (shelving), the laundry
//     (a washer and a dryer); every bed is a "Bed" piece (the town's beds), a grown-ups' double bed two sleeping places.
#include "RD/RDSection.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDTown.h"
#include "RD/RDPlanBuilder23.h"
#include "HAL/IConsoleManager.h"
#include "Engine/StaticMesh.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList23g, Log, All);
bool RDHotelToilet27On();          // (the list of 2026-12-11, PR 7: RDList27g.cpp)

static TAutoConsoleVariable<int32> CVarRDAptHouseholds23(TEXT("rd.AptHouseholds23"), 4,
	TEXT("The list of 2026-12-03 (the second), PR 8: the households of a Heaven apartment building, one a ground-floor unit, at most this many (read as a town is built)"));

// ================================================================================================ fitting
namespace
{
	/** a band of rooms beside the corridor: the rooms span [F0, F1) across it and are cut into slots along [S0, S1) (bAlongB: along b) */
	struct FRDP8Seg { bool bAlongB = true; int32 F0 = 0, F1 = 0, S0 = 0, S1 = 0; int32 FirstMin = 0; bool bLastFirst = false; };

	/** a length cut into slots of Min to Max tiles (the first FirstMin or more), as many as fit; the rest left to the corridor */
	TArray<int32> RDP8Slots(int32 Len, int32 Min, int32 Max, int32 FirstMin)
	{
		TArray<int32> O;
		if (Len < FMath::Max(Min, FirstMin)) return O;
		int32 N = 1 + FMath::Max(0, (Len - FMath::Max(Min, FirstMin)) / Min);
		for (; N >= 1; --N)
		{
			O.Init(Min, N);
			O[0] = FMath::Max(Min, FirstMin);
			int32 Left = Len;
			for (const int32 X : O) Left -= X;
			if (Left < 0) continue;
			for (int32 I = 0; Left > 0 && I < 4 * N; ++I) { const int32 J = I % N; if (O[J] < Max) { ++O[J]; --Left; } }
			return O;
		}
		O.Reset();
		return O;
	}

	/** an apartment building's storey (bHotel false) or the hotel's: the corridor (the open room) along the longer side from the core's way in,
	 *  the bands either side cut into units (a living room and a bedroom off it) or guest rooms, the storage closet the slot farthest from the
	 *  way in. Variant 1: units of one room each; variant 2: the bands' last slots left to the corridor */
	bool RDP8Corridor(FRDPlanBuilder23& Pb, bool bHotel, int32 K, int32 Variant, bool bRows, FRDPlanStorey23& Out)
	{
		const int32 D = Pb.D, W = Pb.W, Db = Pb.DoorB;
		const bool bGround = Pb.bEntry;
		TArray<FRDP8Seg> Segs;
		Pb.Desk = FIntPoint(-1, -1);
		if (bRows)
		{
			// (the corridor across the depth at a = Ac: with the core the row of its way in)
			const int32 Ac = Pb.bCore ? Pb.CoreA : FMath::Clamp(D - 3, 1, 3);
			if (Ac >= D - 1 && !Pb.bCore) return false;
			FRDP8Seg Bk; Bk.bAlongB = true; Bk.F0 = 0; Bk.F1 = Ac; Bk.S0 = Pb.bCore ? Pb.CoreB : 0; Bk.S1 = W;
			if (Bk.F1 - Bk.F0 >= 2) Segs.Add(Bk);
			if (D - (Ac + 1) >= 2)
			{
				// (the front band either side of the door's column (the hotel's lobby three columns wide); upstairs one band)
				const int32 Half = bGround ? (bHotel ? 1 : 0) : -1;
				if (Half < 0) { FRDP8Seg Fr; Fr.F0 = Ac + 1; Fr.F1 = D; Fr.S0 = 0; Fr.S1 = W; Segs.Add(Fr); }
				else
				{
					FRDP8Seg L; L.F0 = Ac + 1; L.F1 = D; L.S0 = 0; L.S1 = FMath::Max(0, Db - Half); L.bLastFirst = true;
					FRDP8Seg R; R.F0 = Ac + 1; R.F1 = D; R.S0 = FMath::Min(W, Db + Half + 1); R.S1 = W;
					Segs.Add(L); Segs.Add(R);
				}
			}
			if (bGround && bHotel)
			{
				// (the reception desk beside the way in, on the door's row less one)
				for (const int32 Sd : { 1, -1 }) if (Pb.In(D - 2, Db + Sd) && D - 2 > Ac) { Pb.Desk = FIntPoint(D - 2, Db + Sd); break; }
			}
		}
		else
		{
			// (the corridor along the depth in the door's column, from the core's way in (a 3) to the door)
			const int32 Bc = Db;
			if (Pb.bCore && Bc < 1) return false;
			const int32 A0 = Pb.bCore ? Pb.CoreA + 1 : 0;
			const int32 Lobby = bGround && bHotel ? 2 : 0;
			FRDP8Seg L; L.bAlongB = false; L.F0 = 0; L.F1 = Bc; L.S0 = A0; L.S1 = D - Lobby;
			if (L.F1 - L.F0 >= 2) Segs.Add(L);
			if (Pb.bCore && Bc - Pb.CoreB >= 2) { FRDP8Seg Bl; Bl.bAlongB = true; Bl.F0 = 0; Bl.F1 = Pb.CoreA; Bl.S0 = Pb.CoreB; Bl.S1 = Bc; Segs.Add(Bl); }
			if (W - Bc - 1 >= 2)
			{
				FRDP8Seg R; R.bAlongB = false; R.F0 = Bc + 1; R.F1 = W; R.S0 = 0; R.S1 = D - Lobby;
				R.FirstMin = Pb.bCore && Bc <= Pb.CoreB - 1 ? Pb.CoreA + 1 : 0;
				Segs.Add(R);
			}
			if (bGround && bHotel) for (const int32 Sd : { 1, -1 }) if (Pb.In(D - 2, Bc + Sd)) { Pb.Desk = FIntPoint(D - 2, Bc + Sd); break; }
		}
		Pb.Reset(bHotel ? (bGround ? TEXT("lobby, reception and hallway") : TEXT("hallway")) : TEXT("corridor"), bHotel && bGround ? PR23_Lobby : PR23_Corridor);
		// (the slots, then the closet's: the one farthest from the way in)
		struct FSlot { int32 Seg; int32 S0, S1; };
		TArray<FSlot> Slots;
		for (int32 Si = 0; Si < Segs.Num(); ++Si)
		{
			FRDP8Seg& Sg = Segs[Si];
			const int32 Len = Sg.S1 - Sg.S0;
			TArray<int32> Ws = bHotel ? RDP8Slots(Len, 2, 3, Sg.FirstMin) : (Variant == 1 ? RDP8Slots(Len, 2, 4, Sg.FirstMin) : RDP8Slots(Len, 4, 6, Sg.FirstMin));
			if (Variant == 2 && Ws.Num() > 1) Ws.Pop();
			int32 At = Sg.S0;
			for (const int32 X : Ws) { Slots.Add({ Si, At, At + X }); At += X; }
		}
		int32 Closet = -1;
		if (bHotel && Slots.Num() >= 3)
		{
			const FVector2D Way = Pb.bCore ? FVector2D((float)Pb.CoreA, Pb.CoreB * 0.5f) : FVector2D(D - 1.f, Db);
			float Best = -1.f;
			for (int32 I = 0; I < Slots.Num(); ++I)
			{
				const FRDP8Seg& Sg = Segs[Slots[I].Seg];
				const float Ms = (Slots[I].S0 + Slots[I].S1) * 0.5f, Mf = (Sg.F0 + Sg.F1) * 0.5f;
				const FVector2D C = Sg.bAlongB ? FVector2D(Mf, Ms) : FVector2D(Ms, Mf);
				const float Dd = FVector2D::Distance(C, Way);
				if (Dd > Best) { Best = Dd; Closet = I; }
			}
		}
		int32 Unit = 0, Guest = 0;
		for (int32 I = 0; I < Slots.Num(); ++I)
		{
			const FSlot& Sl = Slots[I];
			const FRDP8Seg& Sg = Segs[Sl.Seg];
			auto AddR = [&](const FString& Nm, uint8 Role, int32 S0, int32 S1, int32 Via) -> int32
			{
				return Sg.bAlongB ? Pb.Add(Nm, Role, Sg.F0, Sg.F1, S0, S1, Via) : Pb.Add(Nm, Role, S0, S1, Sg.F0, Sg.F1, Via);
			};
			if (bHotel)
			{
				if (I == Closet) AddR(TEXT("storage closet"), PR23_Laundry, Sl.S0, Sl.S1, 0);
				else AddR(FString::Printf(TEXT("room %d"), (K + 1) * 100 + 1 + Guest++), PR23_GuestRoom, Sl.S0, Sl.S1, 0);
				continue;
			}
			const int32 Wd = Sl.S1 - Sl.S0;
			++Unit;
			if (Variant == 1 || Wd < 4) { AddR(FString::Printf(TEXT("unit %d%02d"), K + 1, Unit), PR23_Unit, Sl.S0, Sl.S1, 0); continue; }
			// (the living room and the bedroom off it; mirrored slot by slot, the first slot of a band that must reach the corridor's end with the
			// living room last)
			const int32 Bw = Wd >= 6 ? 3 : 2, Lw = Wd - Bw;
			const bool bLivingFirst = (Sg.FirstMin > 0 && Sl.S0 == Sg.S0) ? false : ((Unit % 2) == 1) != Sg.bLastFirst;
			const int32 L0 = bLivingFirst ? Sl.S0 : Sl.S0 + Bw;
			const int32 Li = AddR(FString::Printf(TEXT("unit %d%02d"), K + 1, Unit), PR23_Unit, L0, L0 + Lw, 0);
			if (Li < 0) continue;
			const int32 B0 = bLivingFirst ? Sl.S0 + Lw : Sl.S0;
			AddR(FString::Printf(TEXT("unit %d%02d bedroom"), K + 1, Unit), PR23_Bedroom, B0, B0 + Bw, Li);
		}
		if (Pb.Rooms.Num() < 2) return false;
		if (!Pb.Valid(Out)) return false;
		Out.Name = bHotel ? TEXT("hotel") : (Variant == 1 ? TEXT("apartments (studios)") : TEXT("apartments"));
		return true;
	}

	/** the house (house-plan1.jpg): a search for each room's place, the drawing's place first */
	struct FRDP8Want { const TCHAR* Name; uint8 Role; float Ta, Tb; TArray<FIntPoint> Sizes; };

	bool RDP8HouseOk(FRDPlanBuilder23& Pb)
	{
		TArray<int32> Dist, Prev;
		Pb.Reach(Dist, Prev);
		for (int32 I = 0; I < Pb.D * Pb.W; ++I) if (Pb.Walk(I / Pb.W, I % Pb.W) && Dist[I] < 0) return false;
		for (int32 R = 1; R < Pb.Rooms.Num(); ++R)
		{
			const FRDPlanRoom23& Rm = Pb.Rooms[R];
			bool bDoor = false;
			for (int32 A = Rm.A0; A < Rm.A1 && !bDoor; ++A)
				for (int32 B = Rm.B0; B < Rm.B1 && !bDoor; ++B)
					for (int32 Kd = 0; Kd < 4 && !bDoor; ++Kd)
					{
						const FIntPoint U(A + RDP23Dir4[Kd].X, B + RDP23Dir4[Kd].Y);
						bDoor = Pb.Walk(U.X, U.Y) && Dist[U.X * Pb.W + U.Y] >= 0;
					}
			if (!bDoor) return false;
		}
		return true;
	}

	bool RDP8HouseTry(FRDPlanBuilder23& Pb, const TArray<FRDP8Want>& Ws, int32 I, int32& Budget, int32 MinOpen)
	{
		if (I == Ws.Num())
		{
			int32 Open = 0;
			for (int32 T = 0; T < Pb.D * Pb.W; ++T) if (Pb.Walk(T / Pb.W, T % Pb.W)) ++Open;
			return Open >= MinOpen;
		}
		const FRDP8Want& Wt = Ws[I];
		struct FC { int32 A0, B0, Da, Db; float Score; };
		TArray<FC> Cs;
		for (const FIntPoint& Sz : Wt.Sizes)
			for (int32 A0 = 0; A0 + Sz.X <= Pb.D; ++A0)
				for (int32 B0 = 0; B0 + Sz.Y <= Pb.W; ++B0)
				{
					const float Ca = (A0 + Sz.X * 0.5f) / Pb.D, Cb = (B0 + Sz.Y * 0.5f) / Pb.W;
					// (the drawing's place first; a larger size a little before a smaller one at the same place)
					Cs.Add({ A0, B0, Sz.X, Sz.Y, FMath::Abs(Ca - Wt.Ta) + FMath::Abs(Cb - Wt.Tb) - 0.02f * Sz.X * Sz.Y });
				}
		Cs.Sort([](const FC& X, const FC& Y) { return X.Score < Y.Score; });
		for (const FC& C : Cs)
		{
			if (--Budget < 0) return false;
			const int32 Ri = Pb.Add(Wt.Name, Wt.Role, C.A0, C.A0 + C.Da, C.B0, C.B0 + C.Db);
			if (Ri < 0) continue;
			if (RDP8HouseOk(Pb) && RDP8HouseTry(Pb, Ws, I + 1, Budget, MinOpen)) return true;
			// (taken out again)
			for (int32 A = C.A0; A < C.A0 + C.Da; ++A) for (int32 B = C.B0; B < C.B0 + C.Db; ++B) Pb.G[A * Pb.W + B] = 0;
			Pb.Rooms.Pop();
		}
		return false;
	}

	bool RDP8House(FRDPlanBuilder23& Pb, FRDPlanStorey23& Out)
	{
		const TArray<FIntPoint> S22 = { FIntPoint(2, 2) };
		const TArray<FIntPoint> SBig = { FIntPoint(2, 3), FIntPoint(3, 2), FIntPoint(2, 2) };
		// (house-plan1: the garage at the street's side away from the door, the master bedroom at the back on the door's side, the kitchen at
		// the back's middle, bedrooms 2 and 3 on the garage's side behind it)
		TArray<FRDP8Want> All = {
			{ TEXT("garage"), PR23_Garage, 1.f, 0.f, SBig },
			{ TEXT("master bedroom"), PR23_Bedroom, 0.f, 1.f, SBig },
			{ TEXT("kitchen"), PR23_Kitchen, 0.f, 0.55f, S22 },
			{ TEXT("bedroom 2"), PR23_Bedroom, 0.f, 0.f, S22 },
			{ TEXT("bedroom 3"), PR23_Bedroom, 0.5f, 0.f, S22 } };
		Pb.Desk = FIntPoint(-1, -1);
		// (the fullest first: then bedroom 3, bedroom 2, the kitchen (its units in the open room) left out)
		for (int32 N = All.Num(); N >= 2; --N)
		{
			TArray<FRDP8Want> Ws;
			for (int32 I = 0; I < N; ++I) Ws.Add(All[I]);
			Pb.Reset(TEXT("entry, living room and dining"), PR23_Living);
			int32 Budget = 6000;
			if (!RDP8HouseTry(Pb, Ws, 0, Budget, 5)) continue;
			if (!Pb.Valid(Out)) continue;
			Out.Name = TEXT("house-plan1");
			return true;
		}
		return false;
	}
}

bool ARDSection::FitHomes23(int32 BI, FRDBldPlan23& P) const
{
	if (!Generator || !TownBlds.IsValidIndex(BI)) return false;
	const FTownBld& B = TownBlds[BI];
	if (B.State != 0 || (B.Kind == TK_Home && B.Home23 == 0) || (B.Kind != TK_Home && B.Kind != TK_Tavern)) return false;
	// (the footprint, the door's column and the core's side as FitPlan23 reads them)
	const float M = Generator->TileSize;
	const int32 Nx = B.DoorSide < 2 ? B.Max.X - B.Min.X : B.Max.Y - B.Min.Y;
	const int32 Ny = B.DoorSide < 2 ? B.Max.Y - B.Min.Y : B.Max.X - B.Min.X;
	P = FRDBldPlan23();
	P.D = Nx; P.W = Ny;
	const int32 DoorCell = B.DoorSide < 2 ? B.DoorTile.Y - B.Min.Y : B.DoorTile.X - B.Min.X;
	const FVector Yw = FRotator(0, TownBldYaw(B), 0).RotateVector(FVector(0, 1, 0));
	const bool bYUp = (B.DoorSide < 2 ? Yw.Y : Yw.X) > 0.f;
	const int32 DoorK = bYUp ? DoorCell : Ny - 1 - DoorCell;
	const float DoorY = (DoorK + 0.5f) * M - Ny * M * 0.5f;
	P.bMirror = DoorY < 0.f;
	P.DoorB = P.bMirror ? Ny - 1 - DoorK : DoorK;
	P.bCore = CoreWanted20(BI);
	// (the list of 2026-12-07, PR 9: the hotel's spiral core two tiles by two (rd.Spiral25, RDList25g.cpp))
	if (P.bCore && SpiralWanted25(BI)) { P.CoreA = 2; P.CoreB = 2; }
	FRDPlanBuilder23 Pb; Pb.D = Nx; Pb.W = Ny; Pb.DoorB = P.DoorB; Pb.bCore = P.bCore; Pb.CoreA = P.CoreA; Pb.CoreB = P.CoreB;
	const bool bHouse = B.Kind == TK_Home && B.Home23 == 1;
	const bool bHotel = B.Kind == TK_Tavern;
	if (bHouse)
	{
		Pb.bCore = false; P.bCore = false;
		FRDPlanStorey23 S;
		Pb.bEntry = true;
		if (!RDP8House(Pb, S)) { UE_LOG(LogRDList23g, Warning, TEXT("RDPLAN23 house %d (%d x %d, door %d): no plan fits"), BI, Nx, Ny, P.DoorB); return false; }
		P.Storeys.Add(MoveTemp(S));
		return true;
	}
	// (the apartment building and the hotel: the corridor along the longer side first)
	const int32 Ns = P.bCore ? B.Storeys : 1;
	for (int32 K = 0; K < Ns; ++K)
	{
		FRDPlanStorey23 S;
		Pb.bEntry = K == 0;
		bool bOk = false;
		for (const bool bRows : { Ny >= Nx, Ny < Nx })
		{
			for (int32 V = 0; V < 3 && !bOk; ++V) bOk = RDP8Corridor(Pb, bHotel, K, V, bRows, S);
			if (bOk) break;
		}
		if (!bOk) { UE_LOG(LogRDList23g, Warning, TEXT("RDPLAN23 %s %d (%d x %d, door %d, core %d) storey %d: no plan fits"), *RDTownKindName(B.Kind), BI, Nx, Ny, P.DoorB, P.bCore ? 1 : 0, K); return false; }
		P.Storeys.Add(MoveTemp(S));
	}
	return true;
}

// ================================================================================================ furnishing
void ARDSection::FurnishHomeRole23(FRDPlanFurn23& Cx, int32 R)
{
	if (!TownBlds.IsValidIndex(Cx.BI) || !Cx.S || !Cx.S->Rooms.IsValidIndex(R)) return;
	const FTownBld& B = TownBlds[Cx.BI];
	if (B.Kind != TK_Home && B.Kind != TK_Tavern) return;
	FRDPlanStorey23& S = *Cx.S;
	const FRDPlanRoom23& Rm = S.Rooms[R];
	const float M = Cx.M;
	const int32 Wd = R * 2;
	FRDHome23& Hm = Homes23.FindOrAdd(Cx.BI);
	if (Cx.K == 0 && R == 0) { Hm.Beds.Reset(); Hm.Lines.Reset(); }
	const bool bHotel = B.Kind == TK_Tavern, bApt = B.Kind == TK_Home && B.Home23 == 2;
	// (its household: a house's one; an apartment's ground-floor unit's, by the order of the units (UnitHouseholds23's); the hotel's guests -1)
	int32 House = bHotel ? -1 : 0;
	if (bApt)
	{
		House = -2;
		const int32 Unit = Rm.Role == PR23_Unit ? R : (Rm.Role == PR23_Bedroom ? Rm.Via : -1);
		if (Cx.K == 0 && Unit > 0)
		{
			int32 H = 0;
			for (int32 I = 1; I < S.Rooms.Num(); ++I) if (S.Rooms[I].Role == PR23_Unit) { if (I == Unit) { House = H; break; } ++H; }
		}
	}
	auto Rec = [&](FName Nm) { Hm.Lines.Add(FString::Printf(TEXT("piece|%d|%d|%s"), Cx.K, R, *Nm.ToString())); };
	auto PutR = [&](FName Nm, float U, float V, float Th, float ZOff = 0.f, bool bFree = false) -> bool
	{
		const bool bOk = Cx.Put(Nm, U, V, Th, Wd, ZOff, bFree);
		if (bOk) Rec(Nm);
		return bOk;
	};
	auto AgainstR = [&](FName Nm, const FIntPoint& T, int32 Sd, float Off, float ZOff = 0.f) -> bool
	{
		const bool bOk = Cx.Against(Nm, T, Sd, Off, ZOff);
		if (bOk) Rec(Nm);
		return bOk;
	};
	auto SizeOf = [&](FName Nm, FVector& Sz) -> bool { const FRDPiece* Pp = Pc(Nm); if (!Pp || (!Pp->Mesh && !Pp->ActorClass)) return false; Sz = Pp->Size; return true; };
	TArray<FIntPoint> Tiles;
	for (int32 A = 0; A < Cx.D; ++A) for (int32 Bb = 0; Bb < Cx.W; ++Bb) if (Cx.WidAt(A, Bb) == Wd) Tiles.Add(FIntPoint(A, Bb));
	// (its doorway tiles and their ways in; the open room's kept tiles)
	TArray<const FRDPlanDoor23*> Ds;
	for (const FRDPlanDoor23& Dr : S.Doors) if (Dr.Ra == R) Ds.Add(&Dr);
	TSet<FIntPoint> DoorT;
	for (const FRDPlanDoor23& Dr : S.Doors) { if (Dr.Ra == R) DoorT.Add(Dr.Ta); if (Dr.Rb == R) DoorT.Add(Dr.Tb); }
	const FIntPoint DIn = Ds.Num() ? Ds[0]->Ta - Ds[0]->Tb : FIntPoint(-1, 0);
	const FVector2D Ctr((Rm.A0 + Rm.A1) * M * 0.5f, (Rm.B0 + Rm.B1) * M * 0.5f);
	auto DirTheta = [](const FIntPoint& Dd) { return Dd.X > 0 ? 0.f : Dd.X < 0 ? 180.f : Dd.Y > 0 ? 90.f : -90.f; };
	auto SideOfDir = [](const FIntPoint& Dd) { return Dd.X < 0 ? 0 : Dd.X > 0 ? 1 : Dd.Y < 0 ? 2 : 3; };
	TSet<FIntPoint> TakenT;          // (tiles an enclosure or a bed took)
	auto FreeTiles = [&]()
	{
		TArray<FIntPoint> O;
		for (const FIntPoint& T : Tiles)
		{
			if (TakenT.Contains(T) || DoorT.Contains(T) || (R == 0 && S.Keep.Contains(T)) || T == S.Desk || (Cx.P->bCore && T.X <= Cx.P->CoreA && T.Y < Cx.P->CoreB)) continue;
			// (the hotel's lobby is the door's end of its open room: the hallway beyond keeps clear)
			if (Rm.Role == PR23_Lobby && (FMath::Abs(T.X - (Cx.D - 1)) > 1 || FMath::Abs(T.Y - Cx.P->DoorB) > 2)) continue;
			O.Add(T);
		}
		return O;
	};
	// ---- an enclosure in a corner of one of the room's tiles: two partitions on its inner sides, a doorway in the one facing along the first
	// wall; Kind 0 a bath (tub, toilet, sink), 1 a walk-in closet (shelving), 2 the laundry (a washer and a dryer)
	auto Enclose = [&](int32 Kind) -> bool
	{
		const float Lu0 = Kind == 0 ? 190.f : Kind == 1 ? 160.f : 125.f, Lv0 = Kind == 0 ? 245.f : Kind == 1 ? 230.f : 200.f;
		static const TCHAR* KindName[3] = { TEXT("bath"), TEXT("closet"), TEXT("laundry") };
		// (the list of 2026-12-11, PR 7 (rd.HotelToilet27, RDList27g.cpp): a hotel's bath takes its toilet first, the sink and the tub only where
		// they then fit. Where no corner takes a toilet at the enclosure's size it is tried again larger (taken from its room: the enclosure is
		// laid before the room's bed and desk), then as a small bath of a toilet and a sink)
		FVector Toi27 = FVector::ZeroVector;
		const bool bToilet27 = Kind == 0 && B.Kind == TK_Tavern && RDHotelToilet27On() && SizeOf(TEXT("Heaven.Toilet23"), Toi27);
		static const float GrowU27[3] = { 0.f, 50.f, -60.f }, GrowV27[3] = { 0.f, 20.f, -75.f }, WayU27[3] = { 85.f, 45.f, 85.f };
		for (int32 Pass27 = 0; Pass27 < (bToilet27 ? 3 : 1); ++Pass27)
		for (const FIntPoint& T : FreeTiles())
			for (const int32 Su : { 0, 1 })
				for (const int32 Sv : { 2, 3 })
				{
					if (!Cx.WallSide(T, Su) || !Cx.WallSide(T, Sv)) continue;
					const FIntPoint Nu = T + RDP23Dir4[Su], Nv = T + RDP23Dir4[Sv];
					const float Gu = Cx.WidAt(Nu.X, Nu.Y) < 0 ? 24.f : 8.f, Gv = Cx.WidAt(Nv.X, Nv.Y) < 0 ? 24.f : 8.f;
					const float S1 = Su == 0 ? 1.f : -1.f, S2 = Sv == 2 ? 1.f : -1.f;
					const float Uf = Su == 0 ? T.X * M + Gu : (T.X + 1) * M - Gu, Vf = Sv == 2 ? T.Y * M + Gv : (T.Y + 1) * M - Gv;
					const float Lu = FMath::Min(Lu0 + GrowU27[Pass27], M - Gu - WayU27[Pass27]), Lv = FMath::Min(Lv0 + GrowV27[Pass27], M - Gv - 12.f);
					auto Pt = [&](float E1, float E2) { return FVector2D(Uf + S1 * E1, Vf + S2 * E2); };
					auto BoxE = [&](float A1, float A2, float B1, float B2) { const FVector2D P0 = Pt(A1, B1), P1 = Pt(A2, B2); return FBox2D(P0.ComponentMin(P1), P0.ComponentMax(P1)); };
					const FBox2D Whole = BoxE(0.f, Lu + 8.f, 0.f, Lv + 8.f);
					if (!Cx.Free(Whole, Wd)) continue;
					// (the fixtures, each in the enclosure's own frame: E1 out from the first wall, E2 out from the second)
					auto Th = [&](int32 Axis, float Sg) { return Axis == 1 ? (S1 * Sg > 0 ? 0.f : 180.f) : (S2 * Sg > 0 ? 90.f : -90.f); };
					auto PutE = [&](FName Nm, float E1, float E2, int32 Axis, float Sg) -> bool { const FVector2D Q = Pt(E1, E2); return PutR(Nm, Q.X, Q.Y, Th(Axis, Sg)); };
					int32 NFix = 0;
					if (bToilet27)
					{
						// (the toilet where a layout puts it, the layouts in turn: beyond a tub along the second wall, beside a tub along the first, in the
						// corner with no tub; the tub and the sink of that layout only after it, where they still fit)
						FVector Tub = FVector::ZeroVector, Snk = FVector::ZeroVector;
						const FVector Toi = Toi27;
						const bool bTub = SizeOf(TEXT("Heaven.Bathtub23"), Tub), bSnk = SizeOf(TEXT("Heaven.Sink23"), Snk);
						const bool bA = bTub && Pass27 < 2 && Tub.Y <= Lu - 6.f && Tub.X <= Lv - 120.f;
						const bool bB = bTub && Pass27 < 2 && Tub.Y <= Lv - 50.f && Tub.X <= Lu - 60.f;
						int32 Lay = -1;
						if (bA && PutE(TEXT("Heaven.Toilet23"), 2.f + Toi.X * 0.5f, Tub.X + 14.f + Toi.Y * 0.5f, 1, 1.f)) Lay = 0;
						else if (bB && PutE(TEXT("Heaven.Toilet23"), Tub.X + 10.f + Toi.Y * 0.5f, 2.f + Toi.X * 0.5f, 2, 1.f)) Lay = 1;
						else if (PutE(TEXT("Heaven.Toilet23"), 2.f + Toi.X * 0.5f, 6.f + Toi.Y * 0.5f, 1, 1.f)) Lay = 2;
						else if (PutE(TEXT("Heaven.Toilet23"), 6.f + Toi.Y * 0.5f, 2.f + Toi.X * 0.5f, 2, 1.f)) Lay = 3;
						if (Lay < 0) continue;
						++NFix;
						bool bTubIn = false, bSnkIn = false;
						if (Lay == 0)
						{
							bTubIn = PutE(TEXT("Heaven.Bathtub23"), 4.f + Tub.Y * 0.5f, 2.f + Tub.X * 0.5f, 2, 1.f);
							const float E2s = Tub.X + 14.f + Toi.Y + 14.f;
							bSnkIn = bSnk && (PutE(TEXT("Heaven.Sink23"), 2.f + Snk.X * 0.5f, E2s + Snk.Y * 0.5f, 1, 1.f) || PutE(TEXT("Heaven.Sink23"), Lu * 0.5f, Lv - 2.f - Snk.X * 0.5f, 2, -1.f));
						}
						else if (Lay == 1)
						{
							bTubIn = PutE(TEXT("Heaven.Bathtub23"), 2.f + Tub.X * 0.5f, 4.f + Tub.Y * 0.5f, 1, 1.f);
							bSnkIn = bSnk && (PutE(TEXT("Heaven.Sink23"), 2.f + Snk.X * 0.5f, Tub.Y + 8.f + Snk.Y * 0.5f, 1, 1.f) || PutE(TEXT("Heaven.Sink23"), Lu * 0.5f + 20.f, Lv - 2.f - Snk.X * 0.5f, 2, -1.f));
						}
						else
						{
							// (the toilet in the corner: the sink beside it along the same wall, else across)
							const float E2s = Lay == 2 ? 6.f + Toi.Y + 14.f : 2.f;
							bSnkIn = bSnk && ((Lay == 2 && PutE(TEXT("Heaven.Sink23"), 2.f + Snk.X * 0.5f, E2s + Snk.Y * 0.5f, 1, 1.f))
								|| PutE(TEXT("Heaven.Sink23"), Lu * 0.5f + 10.f, Lv - 2.f - Snk.X * 0.5f, 2, -1.f));
						}
						NFix += (bTubIn ? 1 : 0) + (bSnkIn ? 1 : 0);
						Hm.Lines.Add(FString::Printf(TEXT("toilet27|%d|%d|%d|%d|%d|%d|%.0f|%.0f"), Cx.K, R, Pass27, Lay, bTubIn ? 1 : 0, bSnkIn ? 1 : 0, Lu, Lv));
					}
					else if (Kind == 0)
					{
						FVector Tub, Toi, Snk;
						float E2 = 4.f;
						// (the tub along the second wall, its back to it; the toilet and the sink against the first wall beyond it)
						const bool bTub = SizeOf(TEXT("Heaven.Bathtub23"), Tub);
						if (bTub && Tub.Y <= Lu - 6.f && Tub.X <= Lv - 120.f && PutE(TEXT("Heaven.Bathtub23"), 4.f + Tub.Y * 0.5f, 2.f + Tub.X * 0.5f, 2, 1.f)) { ++NFix; E2 = Tub.X + 8.f; }
						else if (bTub && Tub.Y <= Lv - 50.f && Tub.X <= Lu - 60.f && PutE(TEXT("Heaven.Bathtub23"), 2.f + Tub.X * 0.5f, 4.f + Tub.Y * 0.5f, 1, 1.f))
						{
							// (a tub longer than the enclosure is deep (884 homes23's first run laid none): along the first wall, the toilet against the
							// second beside it, the sink against the first beyond it)
							++NFix;
							if (SizeOf(TEXT("Heaven.Toilet23"), Toi) && PutE(TEXT("Heaven.Toilet23"), Tub.X + 10.f + Toi.Y * 0.5f, 2.f + Toi.X * 0.5f, 2, 1.f)) ++NFix;
							if (SizeOf(TEXT("Heaven.Sink23"), Snk) && (PutE(TEXT("Heaven.Sink23"), 2.f + Snk.X * 0.5f, Tub.Y + 8.f + Snk.Y * 0.5f, 1, 1.f) || PutE(TEXT("Heaven.Sink23"), Lu * 0.5f + 20.f, Lv - 2.f - Snk.X * 0.5f, 2, -1.f))) ++NFix;
							E2 = -1.f;
						}
						if (E2 >= 0.f)
						{
							if (SizeOf(TEXT("Heaven.Toilet23"), Toi) && PutE(TEXT("Heaven.Toilet23"), 2.f + Toi.X * 0.5f, E2 + Toi.Y * 0.5f + 6.f, 1, 1.f)) { ++NFix; E2 += Toi.Y + 14.f; }
							if (SizeOf(TEXT("Heaven.Sink23"), Snk) && (PutE(TEXT("Heaven.Sink23"), 2.f + Snk.X * 0.5f, E2 + Snk.Y * 0.5f, 1, 1.f) || PutE(TEXT("Heaven.Sink23"), Lu * 0.5f, Lv - 2.f - Snk.X * 0.5f, 2, -1.f))) ++NFix;
						}
						if (NFix == 0) continue;
					}
					else if (Kind == 1)
					{
						FVector Sh;
						for (const FName Nm : { FName(TEXT("Heaven.StorageShelving23")), FName(TEXT("Heaven.Shelving23")) })
						{
							if (!SizeOf(Nm, Sh)) continue;
							if (PutE(Nm, 2.f + Sh.X * 0.5f, 4.f + Sh.Y * 0.5f, 1, 1.f)) ++NFix;
							if (PutE(Nm, Lu - 4.f - Sh.Y * 0.5f, 2.f + Sh.X * 0.5f, 2, 1.f)) ++NFix;
							if (NFix) break;
						}
						if (NFix == 0) continue;
					}
					else
					{
						FVector Wa;
						float E1 = 4.f;
						for (const FName Nm : { FName(TEXT("Heaven.Washer23")), FName(TEXT("Heaven.Dryer23")) })
							if (SizeOf(Nm, Wa) && PutE(Nm, E1 + Wa.Y * 0.5f, 2.f + Wa.X * 0.5f, 2, 1.f)) { ++NFix; E1 += Wa.Y + 4.f; }
						if (NFix == 0 && SizeOf(TEXT("Heaven.CleaningCart23"), Wa) && PutE(TEXT("Heaven.CleaningCart23"), 4.f + Wa.Y * 0.5f, 2.f + Wa.X * 0.5f, 2, 1.f)) ++NFix;
						if (NFix == 0) continue;
					}
					// (the partitions: along E1 = Lu (its doorway near the far end of E2) and along E2 = Lv; a lintel over the doorway)
					auto Wall = [&](const FBox2D& Bx, float Z0, float Z1) { Cx.WallBox(Bx.Min.X, Bx.Max.X, Bx.Min.Y, Bx.Max.Y, Z0, Z1); Cx.Block(Bx); };
					const float G1 = FMath::Max(20.f, Lv - 105.f), G2 = Lv - 15.f;
					const float WZ = Cx.Z, WT = Cx.Top;
					// (each partition reaching 1 cm into the wall it meets: an outer wall's inner face about 20 cm in from the footprint's edge, a
					// partition's 6 cm off its line; no gap and no shared face)
					const float E1s = -(Gu - (Gu > 20.f ? 19.f : 5.f)), E2s = -(Gv - (Gv > 20.f ? 19.f : 5.f));
					Wall(BoxE(Lu, Lu + 8.f, E2s, G1), WZ, WT);
					Wall(BoxE(Lu, Lu + 8.f, G2, Lv + 8.f), WZ, WT);
					{
						const FBox2D Li = BoxE(Lu + 0.5f, Lu + 7.5f, G1, G2);          // (the lintel a hair thinner than the wall: no shared face)
						Cx.WallBox(Li.Min.X, Li.Max.X, Li.Min.Y, Li.Max.Y, WZ + 215.f, WT);
					}
					// (the list of 2026-12-07, PR 9: "every bathroom has a door": the hotel's bath's doorway noted for its leaf (RDList25g.cpp's HotelDoors25):
					// its middle on the partition's line, along the gap, into the bath)
					if (Kind == 0 && B.Kind == TK_Tavern)
					{
						const float Gm = (G1 + G2) * 0.5f;
						const FVector2D Pm = Pt(Lu + 4.f, Gm), Pa = Pt(Lu + 4.f, Gm + 10.f), Pi = Pt(Lu - 6.f, Gm);
						const FVector M3 = PlanPoint23(B, *Cx.P, Pm.X, Pm.Y, Cx.Z);
						NoteBathDoor25(Cx.BI, Cx.K, M3, (PlanPoint23(B, *Cx.P, Pa.X, Pa.Y, Cx.Z) - M3).GetSafeNormal2D(), (PlanPoint23(B, *Cx.P, Pi.X, Pi.Y, Cx.Z) - M3).GetSafeNormal2D(), G2 - G1);
					}
					Wall(BoxE(E1s, Lu + 7.f, Lv + 0.5f, Lv + 7.5f), WZ, WT);
					// (its inside kept off: nothing more of the room is laid in it; its doorway's way kept)
					Cx.Block(BoxE(0.f, Lu, 0.f, Lv));
					Cx.Block(BoxE(Lu + 8.f, Lu + 80.f, G1, G2));
					TakenT.Add(T);
					const FVector2D C2 = Whole.GetCenter();
					const FVector W3 = PlanPoint23(B, *Cx.P, C2.X, C2.Y, Cx.Z);
					Hm.Lines.Add(FString::Printf(TEXT("encl|%d|%d|%s|%.0f|%.0f|%d"), Cx.K, R, KindName[Kind], W3.X, W3.Y, NFix));
					return true;
				}
		return false;
	};
	// ---- a bed, its head against a wall of a free tile: the town's "Bed" (recorded as a town bed); a grown-ups' double bed two sleeping places
	auto BedAt = [&](bool bChild) -> bool
	{
		FVector Bs;
		if (!SizeOf(TEXT("Bed"), Bs)) return false;
		for (const FIntPoint& T : FreeTiles())
			for (int32 Sd = 0; Sd < 4; ++Sd)
			{
				const int32 N0 = TownBeds.Num();
				if (!AgainstR(TEXT("Bed"), T, Sd, 0.f)) continue;
				TakenT.Add(T);
				if (TownBeds.Num() == N0) return true;          // (not a town: no record)
				FTownBed& Bd = TownBeds.Last();
				const FVector Rt = FRotator(0.f, Bd.Yaw + 90.f, 0.f).Vector();
				TArray<FVector> Ats;
				if (!bChild && Bs.Y >= 140.f && !bHotel)
				{
					// (a double bed: a sleeping place each side; the record's own moved to one side, another added on the other)
					const FVector Mid = Bd.At;
					Bd.At = Mid - Rt * (Bs.Y * 0.25f);
					FTownBed B2 = Bd; B2.At = Mid + Rt * (Bs.Y * 0.25f);
					TownBeds.Add(B2);
					Ats = { TownBeds[TownBeds.Num() - 2].At, B2.At };
				}
				else Ats = { Bd.At };
				for (const FVector& A : Ats)
				{
					FRDHomeBed23 Hb; Hb.At = A; Hb.K = Cx.K; Hb.Room = R; Hb.House = House; Hb.bChild = bChild;
					Hm.Beds.Add(Hb);
					Hm.Lines.Add(FString::Printf(TEXT("bed|%d|%d|%d|%d|%.0f|%.0f|%.0f"), Cx.K, R, House, bChild ? 1 : 0, A.X, A.Y, A.Z));
				}
				return true;
			}
		return false;
	};
	// ---- a row of units along the wall farthest from the doorway (the kitchen's, the break room's way)
	auto KitchenRow = [&](int32 MaxUnits) -> int32
	{
		const int32 FarSd = SideOfDir(DIn);
		const FIntPoint Far(DIn.X ? (DIn.X > 0 ? Rm.A1 - 1 : Rm.A0) : (Ds.Num() ? Ds[0]->Ta.X : Rm.A0), DIn.Y ? (DIn.Y > 0 ? Rm.B1 - 1 : Rm.B0) : (Ds.Num() ? Ds[0]->Ta.Y : Rm.B0));
		TArray<FIntPoint> Row;
		for (const FIntPoint& T : Tiles) if (Cx.WallSide(T, FarSd) && ((DIn.X != 0 && T.X == Far.X) || (DIn.Y != 0 && T.Y == Far.Y)) && !TakenT.Contains(T)) Row.Add(T);
		// (the sink and the fridge first: the 2 m units take a tile each, and a kitchen of two tiles' row had no room left for the fridge (884
		// homes23's first run); each unit on the first tile of the row that takes it, the fridge else against any wall of the room)
		const FName Units[3] = { TEXT("Heaven.KitchenSink23"), TEXT("Heaven.Fridge23"), TEXT("Heaven.Kitchen23") };
		int32 Ui = 0;
		TSet<FIntPoint> RowUsed;
		for (int32 U = 0; U < FMath::Min(3, MaxUnits); ++U)
		{
			bool bPut = false;
			for (const FIntPoint& T : Row)
			{
				if (RowUsed.Contains(T)) continue;
				for (const float Off : { 0.f, -0.6f, 0.6f }) if (AgainstR(Units[U], T, FarSd, Off)) { bPut = true; RowUsed.Add(T); break; }
				if (bPut) break;
			}
			if (!bPut && U == 1)
				for (const FIntPoint& T : FreeTiles())
				{
					if (Row.Contains(T)) continue;
					for (int32 Sd = 0; Sd < 4 && !bPut; ++Sd) for (const float Off : { 0.8f, -0.8f }) if (!bPut && AgainstR(Units[U], T, Sd, Off)) bPut = true;
					if (bPut) break;
				}
			Ui += bPut ? 1 : 0;
		}
		for (const FIntPoint& T : Row) TakenT.Add(T);
		return Ui;
	};
	// ---- a table with chairs about it at the nearest of a few places to At
	auto Dining = [&](const FVector2D& At, FName Table, int32 Chairs) -> bool
	{
		FVector Ts;
		if (!SizeOf(Table, Ts)) return false;
		for (const FVector2D& Off : { FVector2D(0.f, 0.f), FVector2D(60.f, 0.f), FVector2D(-60.f, 0.f), FVector2D(0.f, 60.f), FVector2D(0.f, -60.f) })
		{
			const FVector2D Q = At + Off;
			if (!PutR(Table, Q.X, Q.Y, 0.f)) continue;
			for (int32 C = 0; C < Chairs; ++C)
			{
				const float Sg = (C % 2) ? 1.f : -1.f, Uq = Chairs > 2 ? ((C / 2) ? 0.25f : -0.25f) : 0.f;
				PutR(TEXT("Heaven.Chair23"), Q.X + Uq * Ts.X, Q.Y + Sg * (Ts.Y * 0.5f + 32.f), Sg > 0 ? -90.f : 90.f);
			}
			return true;
		}
		return false;
	};
	// ---- a sofa against a wall and its low table before it
	auto Seating = [&](FName Sofa) -> bool
	{
		FVector Ss, Ts;
		if (!SizeOf(Sofa, Ss)) return false;
		for (const FIntPoint& T : FreeTiles())
			for (int32 Sd = 0; Sd < 4; ++Sd)
			{
				if (!AgainstR(Sofa, T, Sd, 0.f)) continue;
				TakenT.Add(T);
				const FIntPoint Inw(-RDP23Dir4[Sd].X, -RDP23Dir4[Sd].Y);
				if (SizeOf(TEXT("Heaven.SofaTable23"), Ts))
				{
					const float Edge = (Sd == 0 ? T.X * M : Sd == 1 ? (T.X + 1) * M : Sd == 2 ? T.Y * M : (T.Y + 1) * M);
					const float Depth = (Cx.WidAt(T.X + RDP23Dir4[Sd].X, T.Y + RDP23Dir4[Sd].Y) < 0 ? 24.f : 10.f) + Ss.X + 40.f + Ts.X * 0.5f;
					const float U = Sd < 2 ? Edge + (Sd == 0 ? Depth : -Depth) : (T.X + 0.5f) * M, V = Sd >= 2 ? Edge + (Sd == 2 ? Depth : -Depth) : (T.Y + 0.5f) * M;
					PutR(TEXT("Heaven.SofaTable23"), U, V, DirTheta(Inw));
				}
				return true;
			}
		return false;
	};
	auto Plant = [&]() { for (const FIntPoint& T : FreeTiles()) for (int32 Sd = 0; Sd < 4; ++Sd) if (AgainstR(TEXT("Heaven.Planter23"), T, Sd, 0.9f)) return; };

	switch (Rm.Role)
	{
	case PR23_Living:
	{
		// (the house's open room: the entry's plant by the door, the living room's sofa toward the front, the dining table toward the kitchen)
		Plant();
		Seating(TEXT("Heaven.SofaBig23")) || Seating(TEXT("Heaven.SofaSmall23"));
		FVector2D DinAt = Ctr;
		for (const FRDPlanRoom23& O : S.Rooms) if (O.Role == PR23_Kitchen)
			for (const FRDPlanDoor23& Dr : S.Doors) if (&S.Rooms[Dr.Ra] == &O) { DinAt = FVector2D((Dr.Tb.X + 0.5f) * M, (Dr.Tb.Y + 0.5f) * M); break; }
		bool bDin = false;
		for (const FIntPoint& T : FreeTiles())
		{
			if (FVector2D::Distance(FVector2D((T.X + 0.5f) * M, (T.Y + 0.5f) * M), DinAt) > 2.5f * M) continue;
			if (Dining(FVector2D((T.X + 0.5f) * M, (T.Y + 0.5f) * M), TEXT("Heaven.LunchTable23"), 4)) { TakenT.Add(T); bDin = true; break; }
		}
		if (!bDin) for (const FIntPoint& T : FreeTiles()) if (Dining(FVector2D((T.X + 0.5f) * M, (T.Y + 0.5f) * M), TEXT("Heaven.LunchTable23"), 4)) { TakenT.Add(T); break; }
		// (no kitchen room: its units along the open room's back)
		bool bKitchen = false;
		for (const FRDPlanRoom23& O : S.Rooms) bKitchen |= O.Role == PR23_Kitchen;
		if (!bKitchen) for (const FIntPoint& T : FreeTiles()) if (Cx.WallSide(T, 0) && AgainstR(TEXT("Heaven.Kitchen23"), T, 0, 0.f)) { AgainstR(TEXT("Heaven.Fridge23"), T, 0, 0.9f); break; }
		break;
	}
	case PR23_Kitchen:
	{
		// (the units along the far wall, the island in the middle with two stools at its side toward the doorway)
		KitchenRow(3);
		FVector Is;
		if (SizeOf(TEXT("Heaven.Kitchen23"), Is))
		{
			const float Th = DirTheta(FIntPoint(-DIn.X, -DIn.Y));
			for (const float Pull : { 0.f, 50.f, -50.f })
			{
				const FVector2D Q = Ctr - FVector2D(DIn.X, DIn.Y) * Pull;
				if (!PutR(TEXT("Heaven.Kitchen23"), Q.X, Q.Y, Th)) continue;
				Rec(TEXT("island"));
				const FVector2D Fw(-DIn.X, -DIn.Y), Ac(-Fw.Y, Fw.X);
				for (const float Sg : { -1.f, 1.f })
				{
					const FVector2D C = Q - Fw * (Is.X * 0.5f + 35.f) + Ac * Sg * (Is.Y * 0.25f);
					PutR(TEXT("Heaven.Chair23"), C.X, C.Y, Th);
				}
				break;
			}
		}
		break;
	}
	case PR23_Garage:
	{
		// (a car along the room's long way, its nose to the street (the front); the laundry nook and a shelf)
		const int32 La = Rm.A1 - Rm.A0, Lb = Rm.B1 - Rm.B0;
		const bool bAlongA = La >= Lb;
		const float Len = (bAlongA ? La : Lb) * M - 80.f, Wid = (bAlongA ? Lb : La) * M - 80.f;
		bool bCar = false;
		// (the list of 2026-12-28, PR 6: at its true size, whichever body fits the garage)
		const bool bTrue34 = TrueCars34(); TArray<FName> Cars34; if (bTrue34) { for (const FRDCar34& Cb : Generator->CarBodies34) if (Cb.Class == TEXT("car")) Cars34.Add(Cb.Piece); }
		for (int32 Kc = 1; Kc <= (Cars34.Num() > 0 ? Cars34.Num() : 5) && !bCar; ++Kc)
		{
			const FName Nm = Cars34.Num() > 0 ? Cars34[(int32)((B.Seed + Kc * 7u) % (uint32)Cars34.Num())] : FName(*FString::Printf(TEXT("Heaven.Car_%d"), (int32)((B.Seed + Kc) % 5u) + 1));
			FVector Cs;
			if (!SizeOf(Nm, Cs)) continue;
			// (Heaven's cars are 4.2 to 5.8 m long as their pieces are scaled for their seated people (954's cars21.json); a 2 x 2 garage's 5.2 m
			// takes a longer one at down to 0.8 of its size (884 homes23's first run: no car fitted))
			const float Sc = FMath::Min(1.f, FMath::Min(Len / Cs.X, (Wid - 60.f) / Cs.Y));
			if (Sc < (Cars34.Num() > 0 ? 0.97f : 0.8f)) continue;
			Cs *= Sc;
			const float Th = bAlongA ? 0.f : (Rm.B1 >= Cx.W ? 90.f : -90.f);
			const FVector2D H = bAlongA ? FVector2D(Cs.X, Cs.Y) * 0.5f : FVector2D(Cs.Y, Cs.X) * 0.5f;
			// (to one side of the garage first: the laundry nook and the shelf the other side)
			const float Side = FMath::Max(0.f, Wid * 0.5f - Cs.Y * 0.5f - 30.f);
			for (const float Sg : { 1.f, -1.f, 0.f })
			{
				const FVector2D Q = Ctr + (bAlongA ? FVector2D(0.f, Sg * Side) : FVector2D(Sg * Side, 0.f));
				const FBox2D Bx(Q - H, Q + H);
				if (!Cx.Free(Bx, Wd)) continue;
				AddPiece(Nm, FTransform(FRotator(0.f, PlanYaw23(B, *Cx.P, Th), 0.f), PlanPoint23(B, *Cx.P, Q.X, Q.Y, Cx.Z), FVector(Sc)));
				Rec(Nm);
				Cx.Block(Bx);          // (the cars have no collision: kept clear by its box)
				Rec(TEXT("car"));
				bCar = true;
				break;
			}
		}
		Enclose(2);
		for (const FIntPoint& T : FreeTiles()) { bool bD = false; for (int32 Sd = 0; Sd < 4 && !bD; ++Sd) bD = AgainstR(TEXT("Heaven.Shelving23"), T, Sd, 0.7f); if (bD) break; }
		break;
	}
	case PR23_Bedroom:
	{
		// (the master bedroom: its bath and walk-in closet, the double bed; bedroom 2 the second bath; the others a bed; an apartment's bedroom
		// its bath and closet, the double bed and a child's bed)
		const bool bMaster = Rm.Name.Contains(TEXT("master"));
		const bool bUnit = Rm.Name.StartsWith(TEXT("unit"));
		if (bMaster || bUnit || Rm.Name == TEXT("bedroom 2")) Enclose(0);
		if (bMaster) Enclose(1);
		BedAt(!(bMaster || bUnit));
		if (bUnit) { BedAt(true); for (const FIntPoint& T : FreeTiles()) { bool bD = false; for (int32 Sd = 0; Sd < 4 && !bD; ++Sd) bD = AgainstR(TEXT("Heaven.Shelving23"), T, Sd, 0.6f); if (bD) break; } }
		for (const FIntPoint& T : FreeTiles()) { bool bD = false; for (int32 Sd = 0; Sd < 4 && !bD; ++Sd) bD = AgainstR(TEXT("Heaven.Drawers23"), T, Sd, -0.7f); if (bD) break; }
		break;
	}
	case PR23_GuestRoom:
	{
		// (a private bath, the bed, a desk and its chair)
		if (!Enclose(0) && RDHotelToilet27On()) UE_LOG(LogRDList23g, Warning, TEXT("RDTOILET27 building %d storey %d %s: no bath fits, not even a small one"), Cx.BI, Cx.K, *Rm.Name);
		BedAt(false);
		for (const FIntPoint& T : FreeTiles())
		{
			bool bD = false;
			for (int32 Sd = 0; Sd < 4 && !bD; ++Sd) if (AgainstR(TEXT("Heaven.Drawers23"), T, Sd, 0.6f)) { bD = true; AgainstR(TEXT("Heaven.Chair23"), T, Sd, -0.4f); }
			if (bD) break;
		}
		break;
	}
	case PR23_Unit:
	{
		// (the apartment's living room: the kitchen's units along the far wall, the dining table, the sofa)
		KitchenRow(3);
		for (const FIntPoint& T : FreeTiles()) if (Dining(FVector2D((T.X + 0.5f) * M, (T.Y + 0.5f) * M), TEXT("Heaven.LunchTable23"), 2)) { TakenT.Add(T); break; }
		Seating(TEXT("Heaven.SofaSmall23"));
		Plant();
		break;
	}
	case PR23_Laundry:
	{
		// (the hotel's storage closet: shelving round it, the linens' washer and dryer, the cleaning cart)
		Enclose(2);
		int32 NShelf = 0;
		for (const FIntPoint& T : FreeTiles()) for (int32 Sd = 0; Sd < 4; ++Sd) if (NShelf < 4 && AgainstR(TEXT("Heaven.StorageShelving23"), T, Sd, 0.f)) ++NShelf;
		for (const FIntPoint& T : FreeTiles()) { bool bD = false; for (int32 Sd = 0; Sd < 4 && !bD; ++Sd) bD = AgainstR(TEXT("Heaven.CleaningCart23"), T, Sd, -0.6f); if (bD) break; }
		break;
	}
	case PR23_Lobby:
	{
		if (Cx.K != 0) break;
		// (the reception desk on the plan's tile beside the way in, its front to the door's row; the innkeeper behind it, kept there; F before
		// it reaches him (FindNearestTalk's 160 cm): his place as near behind it as his body allows)
		if (S.Desk.X >= 0)
		{
			// (884 homes23's first run laid no reception desk at the tile's middle facing the door's row: it is tried facing the way in (the door's
			// column) too, pulled back from it, and the office's plain desk last; the keeper behind whichever it is)
			const float U0 = (S.Desk.X + 0.5f) * M, V0 = (S.Desk.Y + 0.5f) * M;
			const float ToWay = S.Desk.Y > Cx.P->DoorB ? -90.f : 90.f;
			struct FTry { const TCHAR* Nm; float Th; float Back; };
			const FTry Tries[] = { { TEXT("Heaven.Reception23"), ToWay, 0.f }, { TEXT("Heaven.Reception23"), ToWay, 40.f }, { TEXT("Heaven.Reception23"), 0.f, 0.f },
			                       { TEXT("Heaven.Reception23"), 0.f, 50.f }, { TEXT("Heaven.Desk23"), ToWay, 0.f }, { TEXT("Heaven.Desk23"), 0.f, 0.f } };
			bool bDesk = false;
			for (const FTry& Tr : Tries)
			{
				const FRDPiece* Rp = Pc(Tr.Nm);
				if (!Rp) continue;
				const FVector2D F(FMath::Cos(FMath::DegreesToRadians(Tr.Th)), FMath::Sin(FMath::DegreesToRadians(Tr.Th)));
				const float U = U0 - F.X * Tr.Back, V = V0 - F.Y * Tr.Back;
				if (!PutR(Tr.Nm, U, V, Tr.Th)) continue;
				const float Rd = Rp->Size.X;
				PutR(TEXT("Heaven.Monitor23"), U, V, Tr.Th + 180.f, Rp->Size.Z, true);
				const FVector Keeper = PlanPoint23(B, *Cx.P, U - F.X * (Rd * 0.5f + 38.f), V - F.Y * (Rd * 0.5f + 38.f), 0.f);
				const FVector Front = PlanPoint23(B, *Cx.P, U + F.X * (Rd * 0.5f + 40.f), V + F.Y * (Rd * 0.5f + 40.f), 0.f);
				const FVector Desk = PlanPoint23(B, *Cx.P, U, V, 0.f);
				const float KeeperYaw = PlanYaw23(B, *Cx.P, Tr.Th);
				int32 Moved = 0;
				for (FTownPost& Po : TownPosts)
					if (Po.Bld == Cx.BI && Po.Role == ERDTownRole::Innkeeper) { Po.At = FVector(Keeper.X, Keeper.Y, Po.At.Z); Po.Yaw = KeeperYaw; Po.bKeepAt22 = true; ++Moved; }
				// (the reception desk is 2 m deep: from its front she stood 2.8 m from its keeper, out of F's 160 cm (884 homes23's second run). Its
				// front serves the hotel, as the bank's desk's front serves her storage)
				FTownSpot Hs; Hs.Kind = TS_Hotel23; Hs.At = FVector(Front.X, Front.Y, GetActorLocation().Z); Hs.Yaw = KeeperYaw + 180.f; Hs.Bld = Cx.BI;
				TownSpots.Add(Hs);
				Hm.Lines.Add(FString::Printf(TEXT("keeper|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%d|%.0f|%s|%.0f"), Keeper.X, Keeper.Y, Desk.X, Desk.Y, Front.X, Front.Y, Moved, Rd, Tr.Nm, Tr.Th));
				bDesk = true;
				break;
			}
			if (!bDesk)
			{
				const FRDPiece* Rp = Pc(TEXT("Heaven.Reception23"));
				Hm.Lines.Add(FString::Printf(TEXT("nodesk|%d|%d|%.0f|%.0f"), S.Desk.X, S.Desk.Y, Rp ? (float)Rp->Size.X : -1.f, Rp ? (float)Rp->Size.Y : -1.f));
			}
		}
		// (the lobby's seats; the bar against a wall: its spot (TS_Bar), the server's and the talkers' places before it)
		Seating(TEXT("Heaven.SofaSmall23"));
		Plant();
		FVector Bs;
		if (SizeOf(TEXT("TableLong"), Bs))
			for (const FIntPoint& T : FreeTiles())
			{
				int32 Sd = 0;
				for (; Sd < 4; ++Sd) if (AgainstR(TEXT("TableLong"), T, Sd, 0.f)) break;
				if (Sd >= 4) continue;
				TakenT.Add(T);
				const FIntPoint Inw(-RDP23Dir4[Sd].X, -RDP23Dir4[Sd].Y);
				const FVector2D C((T.X + 0.5f) * M, (T.Y + 0.5f) * M);
				const FVector At = PlanPoint23(B, *Cx.P, C.X, C.Y, 0.f), Fr = PlanPoint23(B, *Cx.P, C.X + Inw.X * 130.f, C.Y + Inw.Y * 130.f, 0.f);
				const float FaceIn = PlanYaw23(B, *Cx.P, DirTheta(Inw)), FaceBar = FaceIn + 180.f;
				FTownSpot Sp; Sp.Kind = TS_Bar; Sp.At = At; Sp.Yaw = FaceIn; Sp.Bld = Cx.BI; TownSpots.Add(Sp);
				FTownWork Tk; Tk.Kind = TEXT("CarryIdle"); Tk.At = Fr; Tk.Yaw = FaceBar; Tk.Group = TW_Bar; Tk.Bld = Cx.BI; Tk.Prop = TEXT("Tray"); TownWorks.Add(Tk);
				const FVector Al = FRotator(0.f, FaceIn + 90.f, 0.f).Vector();
				for (const float Sg : { -1.f, 1.f }) { FTownWork Tl; Tl.Kind = TEXT("Talk"); Tl.At = Fr + Al * (Sg * 110.f); Tl.Yaw = FaceBar; Tl.Group = TW_Bar; Tl.Bld = Cx.BI; TownWorks.Add(Tl); }
				// (the tavern's drunk by the bar, its scholar on the lobby's seats)
				for (FTownPost& Po : TownPosts) if (Po.Bld == Cx.BI && Po.Role == ERDTownRole::Drunk) Po.At = FVector(Fr.X, Fr.Y, Po.At.Z);
				Hm.Lines.Add(FString::Printf(TEXT("bar|%.0f|%.0f"), At.X, At.Y));
				break;
			}
		break;
	}
	default: break;          // (the corridor and the hallway: their lights only)
	}
}

// ================================================================================================ households and their beds
void ARDSection::UnitHouseholds23()
{
	TownAptHouseholds23 = 0;
	if (!Generator || Generator->TownPlan != 5) return;
	for (TPair<int32, FRDHome23>& Kv : Homes23) Kv.Value.Spots.Reset();
	const int32 Cap = FMath::Max(0, CVarRDAptHouseholds23.GetValueOnGameThread());
	int32 Removed = 0, Added = 0;
	for (int32 BI = 0; BI < TownBlds.Num(); ++BI)
	{
		const FTownBld& B = TownBlds[BI];
		const FRDBldPlan23* Pp = Plans23.Find(BI);
		if (B.Kind != TK_Home || B.Home23 != 2 || !Pp || Pp->Storeys.Num() == 0) continue;
		// (the plan's residents only: the door's resident and the household's others (PlanHouseholds) taken out, a household a unit put in)
		Removed += TownPosts.RemoveAll([BI](const FTownPost& Po) { return Po.Bld == BI && (Po.Role == ERDTownRole::Townsfolk || Po.Role == ERDTownRole::Child); });
		const FRDPlanStorey23& S = Pp->Storeys[0];
		FRDHome23& Hm = Homes23.FindOrAdd(BI);
		int32 H = 0;
		for (int32 R = 1; R < S.Rooms.Num() && H < Cap; ++R)
		{
			if (S.Rooms[R].Role != PR23_Unit) continue;
			const FRDPlanDoor23* Dr = S.Doors.FindByPredicate([R](const FRDPlanDoor23& X) { return X.Ra == R; });
			if (!Dr) { ++H; continue; }
			// (its spot: the middle of its living room, its people side by side there, staying near it by day. At the corridor's tile before its
			// door (the first run) they stood in every doorway: 884 homes23's walk into each unit was stopped by them)
			// (the second run: the middle of a 2 x 3 living room is beside its doorway, and they stood in the way in again: the room's tile
			// farthest from its doorway)
			const FRDPlanRoom23& Ur = S.Rooms[R];
			FIntPoint FarT(Ur.A0, Ur.B0); int32 FarD = -1;
			for (int32 A = Ur.A0; A < Ur.A1; ++A)
				for (int32 Bb = Ur.B0; Bb < Ur.B1; ++Bb)
				{
					const int32 Dd = FMath::Abs(A - Dr->Ta.X) + FMath::Abs(Bb - Dr->Ta.Y);
					if (Dd > FarD) { FarD = Dd; FarT = FIntPoint(A, Bb); }
				}
			const FVector Spot = TileWorld(PlanTile23(B, *Pp, FarT.X, FarT.Y));
			const FVector Al = FVector(TileWorld(PlanTile23(B, *Pp, Dr->Tb.X, Dr->Tb.Y)) - TileWorld(PlanTile23(B, *Pp, Dr->Ta.X, Dr->Ta.Y))).GetSafeNormal2D();
			const FVector Ac(-Al.Y, Al.X, 0.f);
			while (Hm.Spots.Num() < H) Hm.Spots.Add(FVector(1e9f));
			Hm.Spots.Add(Spot);
			FRandomStream Rh((int32)HashCombine(B.Seed, 0x23A0u + (uint32)H));
			auto Post = [&](ERDTownRole Ro, float Off, int32 Ix, float Wander)
			{
				FTownPost Po; Po.Role = Ro; Po.At = Spot + Ac * Off; Po.Bld = BI; Po.Wander = Wander; Po.Index = Ix; Po.Yaw = Al.Rotation().Yaw;
				TownPosts.Add(Po); ++Added;
			};
			Post(ERDTownRole::Townsfolk, -55.f, 23000 + BI * 16 + H * 3, 120.f);
			if (Rh.FRand() < Generator->HomeSecondShare) Post(ERDTownRole::Townsfolk, 55.f, 23001 + BI * 16 + H * 3, 120.f);
			if (Rh.FRand() < Generator->HomeChildShare) Post(ERDTownRole::Child, 0.f, 23002 + BI * 16 + H * 3, 120.f);
			++H; ++TownAptHouseholds23;
		}
	}
	UE_LOG(LogRDList23g, Log, TEXT("RDPLAN23 apartment households: %d (%d posts put, %d of before taken out)"), TownAptHouseholds23, Added, Removed);
}

int32 ARDSection::HouseholdBed23(int32 Hb, const FVector& Post, bool bChild) const
{
	const FRDHome23* Hm = Homes23.Find(Hb);
	if (!Hm || Hm->Beds.Num() == 0 || !Plans23.Contains(Hb)) return -1;
	// (its household: the one whose spot is nearest its post (an apartment's), else the house's)
	int32 House = 0;
	if (Hm->Spots.Num())
	{
		float Best = 1200.f; House = -1;          // (a post on furniture is moved to its room's nearest free tile: up to two tiles off its spot)
		for (int32 I = 0; I < Hm->Spots.Num(); ++I) { const float Dd = FVector::Dist2D(Hm->Spots[I], Post); if (Dd < Best) { Best = Dd; House = I; } }
		if (House < 0) return -1;
	}
	for (int32 Pass = 0; Pass < 2; ++Pass)
		for (const FRDHomeBed23& Hb2 : Hm->Beds)
		{
			if (Hb2.House != House || (Hb2.bChild != bChild) == (Pass == 0)) continue;
			const int32 I = TownBeds.IndexOfByPredicate([&](const FTownBed& Bd) { return Bd.Bld == Hb && Bd.Taken < 0 && FVector::Dist(Bd.At, Hb2.At) < 2.f; });
			if (I >= 0) return I;
		}
	return -1;
}

bool ARDSection::NoBed23(int32 Hb, ERDTownRole TownRl) const
{
	return TownRl == ERDTownRole::Drunk && TownBlds.IsValidIndex(Hb) && TownBlds[Hb].Kind == TK_Tavern && Plans23.Contains(Hb);
}

TArray<FString> ARDSection::GetHomes23(int32 BI) const
{
	TArray<FString> Out;
	const FRDHome23* Hm = Homes23.Find(BI);
	if (!Hm || !Plans23.Contains(BI)) { Out.Add(TEXT("none")); return Out; }
	Out.Append(Hm->Lines);
	for (int32 I = 0; I < Hm->Spots.Num(); ++I) Out.Add(FString::Printf(TEXT("household|%d|%.0f|%.0f"), I, Hm->Spots[I].X, Hm->Spots[I].Y));
	return Out;
}
