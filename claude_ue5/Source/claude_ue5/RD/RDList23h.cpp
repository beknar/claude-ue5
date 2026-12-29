// The list of 2026-12-03 (the second) (docs/improvements23.txt, its plan docs/improvements23_plan.md), PR 9: Heaven's services planned after the
// reference drawings (I:\game assets\3d unity samples\: clinic-floorplan1.png, bank-floorplan1.png, small-market1.png, small-repair-shop1.png,
// barracks1.png), on PR 6's framework (RDList23f.cpp, RDPlanBuilder23.h):
//   - the clinic (TK_Healer): a corridor (and the waiting room by the door) its length, the four exam rooms, the procedure room and an office on
//     one side; the reception (the healer behind the clinic's desk, F at its front heals), a restroom, the storage (off the lab), the lab (the
//     alchemist's table) and the staff break on the other. No beds.
//   - the bank (TK_Storehouse): the lobby, the ATM by the entry, the teller counter (the bank's reception desk, its keeper behind it; F at its front
//     opens her storage), the teller line behind it, the vault (her storage's vault) off the safe deposit, two offices, the manager's, the
//     conference room, the break room, the restrooms.
//   - the market (TK_Store) and the shops (TK_Shop): the sales floor (the checkout by the entry where it stood, its clerk behind it, its spot;
//     ShopFurnish21's rows of gondolas and their stock by the shop's kind), along the back the receiving and stock room, the walk-in cooler, an
//     office, a restroom, the utility room (the market), or the stock room alone (a shop); the dairy coolers along the back rooms' walls, produce
//     along a side wall, a freezer and the deli counter (the market and the grocery).
//   - the gear shop (TK_Smithy): the service bays (the workbench, vice and parts bin, a car on a lift, tool chests, the tyre machine) and the
//     customer lobby by the entry with the service counter (the smith behind it; F at its front, the smith's work); the parts room, the mechanical
//     room, the break room with lockers, the office and the restrooms.
//   - the barracks (TK_Barracks, Heaven's SECURITY): a corridor its length, two-person rooms (two beds, a desk, two lockers), the latrine, the
//     showers, the day room (sofas, a table, a vending machine: no pack has a pool table), the laundry, the entry with the CQ desk and a soldier
//     behind it; its upper storeys (over a stair core) more rooms. One outer door: the town's shell lays one doorway a building.
//   - The drawings' rooms are 10-12 ft (one 300 cm tile) wide, so the services' rooms may be one tile wide (PR 6's Add keeps 2 x 2 for its own).
//   - The layout: a back band of rooms against the back wall, a front band by the door (the lobby's columns in it left open), side bands between,
//     the open room the rest; each kind's units packed into them from the door outward, every frame of the bands' depths tried and the fullest
//     plan kept (rooms that do not fit are left out by their weight).
#include "RD/RDSection.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDTown.h"
#include "RD/RDPlanBuilder23.h"
#include "Engine/StaticMesh.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList23h, Log, All);

bool RDServiceKind23(uint8 InKind)
{
	return InKind == TK_Healer || InKind == TK_Storehouse || InKind == TK_Store || InKind == TK_Shop || InKind == TK_Smithy || InKind == TK_Barracks;
}

// ================================================================================================ the plans
namespace
{
	/** a room of a unit: along the band [S0, S1) from the unit's start (S1 -1: to the unit's end), across it [T0, T1) from the open room (T1 -1:
	 *  the band's depth); Via -1 the open room, else an earlier room of the unit; "#room" a barracks room numbered as it is laid */
	struct FRDSvcRm23 { FString Name; uint8 PlanRole = 0; int32 S0 = 0, S1 = -1, T0 = 0, T1 = -1, Via = -1; };
	/** rooms side by side along a band, W tiles of it (more when it grows into what is left); Seg: the band's segment it wants (-1 any) */
	struct FRDSvcUnit23 { TArray<FRDSvcRm23> Rms; int32 W = 1; bool bGrow = false; int32 Weight = 1; int32 Seg = -1;
		/** its least tiles: in a band one tile deep it takes as many along (a barracks room of two beds: one tile held one, round e23) */
		int32 MinArea = 0; };

	FRDSvcUnit23 RDSvcOne23(const TCHAR* Name, uint8 PlanRole, int32 W, int32 Weight, bool bGrow = false, int32 Seg = -1)
	{
		FRDSvcUnit23 U; FRDSvcRm23 R; R.Name = Name; R.PlanRole = PlanRole;
		U.Rms.Add(R); U.W = W; U.Weight = Weight; U.bGrow = bGrow; U.Seg = Seg;
		return U;
	}

	/** a room of one tile or more (PR 6's Add wants 2 x 2: the drawings' rooms are one tile wide); its index, -1 refused */
	int32 RDSvcAdd23(FRDPlanBuilder23& Pb, const FString& Name, uint8 PlanRole, int32 A0, int32 A1, int32 B0, int32 B1, int32 Via)
	{
		if (A0 < 0 || B0 < 0 || A1 > Pb.D || B1 > Pb.W || A1 <= A0 || B1 <= B0) return -1;
		for (int32 A = A0; A < A1; ++A) for (int32 B = B0; B < B1; ++B) if (Pb.Get(A, B) != 0 || Pb.Reserved(A, B)) return -1;
		FRDPlanRoom23 R; R.Name = Name; R.Role = PlanRole; R.A0 = A0; R.A1 = A1; R.B0 = B0; R.B1 = B1; R.Via = Via;
		const int32 I = Pb.Rooms.Add(R);
		for (int32 A = A0; A < A1; ++A) for (int32 B = B0; B < B1; ++B) Pb.G[A * Pb.W + B] = I;
		return I;
	}

	/** a kind's plan: its open room, its units for the back and the front bands, the frames tried, what it must hold */
	struct FRDSvcCfg23
	{
		FString OpenName; uint8 OpenRole = PR23_Open; FString PlanName;
		TArray<FRDSvcUnit23> BackU, FrontU;
		TArray<int32> Cr0s, Fds, Sides;
		int32 LobbyMin = 1, MinMiddle = 1, NeedDorms = 0, DormBase = 101;
		bool bOuter = false, bDeskEntry = false, bDeskTeller = false;
		TArray<FString> Need;
	};
}

bool ARDSection::FitService23(int32 BI, const FRDBldPlan23& P, FRDPlanBuilder23& Pb, FRDPlanStorey23& OutS) const
{
	if (!Generator || !TownBlds.IsValidIndex(BI)) return false;
	const FTownBld& B = TownBlds[BI];
	const int32 D = Pb.D, W = Pb.W, Db = Pb.DoorB;
	const bool bEntry = Pb.bEntry;
	if (D < 3 || W < 3) return false;
	// (the counter's side of the door: the side with more room across, as ShopSide21 reads it (its tie: the side along its "across"))
	int32 Sd = (W - 1 - Db) > Db ? 1 : (W - 1 - Db) < Db ? -1 : 0;
	if (Sd == 0)
	{
		const FVector InW = -FVector(RDP23Dir4[B.DoorSide].X, RDP23Dir4[B.DoorSide].Y, 0.f);
		const FVector Ac(InW.Y, -InW.X, 0.f);
		const FVector Bw = PlanPoint23(B, P, 0.f, 1.f, 0.f) - PlanPoint23(B, P, 0.f, 0.f, 0.f);
		Sd = FVector::DotProduct(Bw, Ac) > 0.f ? 1 : -1;
	}
	FRDSvcCfg23 C;
	switch (B.Kind)
	{
	case TK_Healer:
	{
		C.OpenName = TEXT("corridor and waiting"); C.OpenRole = PR23_Waiting; C.PlanName = TEXT("clinic-floorplan1");
		for (int32 K = 1; K <= 4; ++K) C.BackU.Add(RDSvcOne23(*FString::Printf(TEXT("exam room %d"), K), PR23_Exam, 1, 20));
		C.BackU.Add(RDSvcOne23(TEXT("procedure room"), PR23_Exam, 1, 10));
		C.BackU.Add(RDSvcOne23(TEXT("office"), PR23_Office, 1, 8, true));
		C.FrontU.Add(RDSvcOne23(TEXT("reception"), PR23_Entry, 1, 40));
		FRDSvcUnit23 Lab; Lab.W = 2; Lab.Weight = 40;
		Lab.Rms = { { TEXT("lab"), PR23_Lab, 1, 2, 0, -1, -1 }, { TEXT("restroom"), PR23_Restrooms, 0, 1, 0, 1, -1 }, { TEXT("storage"), PR23_Stock, 0, 1, 1, -1, 0 } };
		C.FrontU.Add(Lab);
		C.FrontU.Add(RDSvcOne23(TEXT("staff break"), PR23_Break, 1, 15, true));
		C.Cr0s = { 1, 2 }; C.Fds = { 2, 1, 3 }; C.Sides = { 0, 1 }; C.LobbyMin = 2;
		C.Need = { TEXT("exam room 1"), TEXT("exam room 2"), TEXT("reception"), TEXT("lab"), TEXT("restroom") };
		break;
	}
	case TK_Storehouse:
	{
		C.OpenName = TEXT("lobby and teller line"); C.OpenRole = PR23_Lobby; C.PlanName = TEXT("bank-floorplan1");
		// (the teller line behind the counter, beside the door's column on the counter's side: the back band's first segment that way)
		C.BackU.Add(RDSvcOne23(TEXT("teller line"), PR23_Teller, 2, 60, false, Sd > 0 ? 0 : 1));
		FRDSvcUnit23 Vt; Vt.W = 2; Vt.Weight = 50;
		Vt.Rms = { { TEXT("safe deposit"), PR23_Stock, 0, 1, 0, -1, -1 }, { TEXT("vault"), PR23_Vault, 1, 2, 0, -1, 0 } };
		C.BackU.Add(Vt);
		C.BackU.Add(RDSvcOne23(TEXT("break room"), PR23_Break, 1, 12));
		C.BackU.Add(RDSvcOne23(TEXT("restrooms"), PR23_Restrooms, 1, 12, true));
		C.FrontU.Add(RDSvcOne23(TEXT("manager's office"), PR23_Office, 1, 10));
		C.FrontU.Add(RDSvcOne23(TEXT("office 1"), PR23_Office, 1, 8));
		C.FrontU.Add(RDSvcOne23(TEXT("conference room"), PR23_Conference, 1, 8, true));
		C.FrontU.Add(RDSvcOne23(TEXT("office 2"), PR23_Office, 1, 6));
		// (the vault two tiles deep: the vault's door at its back wall, the way to it straight down its room)
		C.Cr0s = { 2 }; C.Fds = { 2, 1 }; C.Sides = { 0, 1 }; C.LobbyMin = 3; C.bDeskTeller = true;
		C.Need = { TEXT("teller line"), TEXT("vault"), TEXT("safe deposit") };
		break;
	}
	case TK_Store: case TK_Shop:
	{
		C.OpenName = TEXT("sales floor"); C.OpenRole = PR23_Sales; C.PlanName = TEXT("small-market1");
		if (B.Kind == TK_Store)
		{
			C.BackU.Add(RDSvcOne23(TEXT("receiving and stock"), PR23_Stock, 2, 30, true));
			C.BackU.Add(RDSvcOne23(TEXT("walk-in cooler"), PR23_Stock, 1, 15));
			C.BackU.Add(RDSvcOne23(TEXT("office"), PR23_Office, 1, 12));
			C.BackU.Add(RDSvcOne23(TEXT("restroom"), PR23_Restrooms, 1, 12));
			C.BackU.Add(RDSvcOne23(TEXT("utility room"), PR23_Stock, 1, 6));
			C.Need = { TEXT("receiving and stock") };
		}
		else
		{
			C.BackU.Add(RDSvcOne23(TEXT("stock room"), PR23_Stock, 2, 30));
			C.Need = { TEXT("stock room") };
		}
		C.Cr0s = { 1 }; C.Fds = { 0 }; C.Sides = { 0 }; C.MinMiddle = 2; C.bOuter = true; C.bDeskEntry = true;
		break;
	}
	case TK_Smithy:
	{
		C.OpenName = TEXT("service bays and customer lobby"); C.OpenRole = PR23_Bay; C.PlanName = TEXT("small-repair-shop1");
		C.BackU.Add(RDSvcOne23(TEXT("parts room"), PR23_Parts, 1, 20, true));
		C.BackU.Add(RDSvcOne23(TEXT("mechanical room"), PR23_Stock, 1, 10));
		C.BackU.Add(RDSvcOne23(TEXT("break room and lockers"), PR23_DayRoom, 1, 12));
		C.FrontU.Add(RDSvcOne23(TEXT("office"), PR23_Office, 1, 10));
		C.FrontU.Add(RDSvcOne23(TEXT("restrooms"), PR23_Restrooms, 1, 12));
		C.Cr0s = { 1 }; C.Fds = { 1, 0 }; C.Sides = { 0, 1 }; C.LobbyMin = 3; C.MinMiddle = 2; C.bDeskEntry = true;
		C.Need = { TEXT("parts room") };
		break;
	}
	case TK_Barracks:
	{
		C.OpenName = TEXT("corridor"); C.OpenRole = PR23_Corridor; C.PlanName = TEXT("barracks1");
		C.BackU.Add(RDSvcOne23(TEXT("latrine"), PR23_Latrine, 1, 25));
		C.BackU.Add(RDSvcOne23(TEXT("showers"), PR23_Showers, 1, 25));
		for (int32 K = 0; K < 8; ++K) { C.BackU.Add(RDSvcOne23(TEXT("#room"), PR23_Dorm, 1, 10)); C.BackU.Last().MinArea = 2; }
		if (bEntry)
		{
			C.FrontU.Add(RDSvcOne23(TEXT("day room"), PR23_DayRoom, 2, 25));
			C.FrontU.Add(RDSvcOne23(TEXT("laundry"), PR23_Laundry, 1, 20));
			C.Need = { TEXT("latrine"), TEXT("showers"), TEXT("day room"), TEXT("laundry") };
			C.bDeskEntry = true;
		}
		else C.DormBase = 201;
		for (int32 K = 0; K < 8; ++K) { C.FrontU.Add(RDSvcOne23(TEXT("#room"), PR23_Dorm, 1, 10)); C.FrontU.Last().MinArea = 2; }
		C.NeedDorms = 2;
		C.Cr0s = { 2, 3 }; C.Fds = { 2, 3, 1 }; C.Sides = { 0, 1 }; C.LobbyMin = 2;
		break;
	}
	default: return false;
	}

	// ---- one frame tried: its plan's score (the weights of the units laid, less a little for deep rooms and side bands), -1 none
	auto Try = [&](int32 Cr0, int32 Fd, int32 Cl, int32 Crr, FRDPlanStorey23& TOut) -> int32
	{
		const int32 Cr1 = D - Fd;
		if (Cr0 < 0 || Fd < 0 || Cr1 - Cr0 < C.MinMiddle || W - Cl - Crr < 1) return -1;
		FIntPoint DeskT(-1, -1);
		if (C.bDeskEntry && bEntry) DeskT = FIntPoint(D - 2, Db + Sd);
		if (C.bDeskTeller) DeskT = FIntPoint(Cr0, Db + Sd);
		if (DeskT.X >= 0)
		{
			if (DeskT.Y < 0 || DeskT.Y >= W || DeskT.X < 0) return -1;
			if (DeskT.X >= Cr0 && DeskT.X < Cr1 && (DeskT.Y < Cl || DeskT.Y >= W - Crr)) return -1;
		}
		Pb.Desk = DeskT;
		Pb.Reset(*C.OpenName, C.OpenRole);
		// (the lobby's columns of the front band: the door's, the desk's, grown to the kind's least)
		int32 L0 = Db, L1 = Db + 1;
		if (Fd > 0 && bEntry)
		{
			if (DeskT.X >= Cr1) { L0 = FMath::Min(L0, DeskT.Y); L1 = FMath::Max(L1, DeskT.Y + 1); }
			while (L1 - L0 < C.LobbyMin)
			{
				if ((L1 - L0) % 2 == 1 && L1 < W) ++L1;
				else if (L0 > 0) --L0;
				else if (L1 < W) ++L1;
				else break;
			}
		}
		// (the segments: each a run of a band, filled from one end; 0 back, 1 front, 2 left, 3 right)
		struct FSeg { int32 Band = 0, Lo = 0, Hi = 0, Dir = 1, Taken = 0; TArray<int32> Us, Ws; };
		TArray<FSeg> Segs;
		auto AddSeg = [&](int32 Band, int32 Lo, int32 Hi, int32 Dir) { if (Hi <= Lo) return; FSeg Sg; Sg.Band = Band; Sg.Lo = Lo; Sg.Hi = Hi; Sg.Dir = Dir; Segs.Add(Sg); };
		const int32 Sb0 = Pb.bCore ? 4 : 0;
		if (Cr0 > 0)
		{
			if (C.bOuter) AddSeg(0, Sb0, W, Db * 2 >= W ? 1 : -1);
			else
			{
				const int32 Sp = FMath::Clamp(Db, Sb0, W);
				// (two segments from the door's column outward: placed apart so that a unit's Seg names its side)
				FSeg A; A.Band = 0; A.Lo = Sp; A.Hi = W; A.Dir = 1; Segs.Add(A);
				FSeg Bq; Bq.Band = 0; Bq.Lo = Sb0; Bq.Hi = Sp; Bq.Dir = -1; Segs.Add(Bq);
			}
		}
		const int32 BackEnd = Segs.Num();
		if (Fd > 0)
		{
			if (bEntry) { AddSeg(1, L1, W, 1); AddSeg(1, 0, L0, -1); }
			else AddSeg(1, 0, W, 1);
		}
		const int32 FrontEnd = Segs.Num();
		// (a side band leaves the open room's first and last rows free: the back and front bands' corner rooms open onto them (the integrated
		// build's clinic, 7 deep and 4 wide, found no plan: its corner exam room and staff break were shut in by the side rooms))
		if (Cl > 0) AddSeg(2, Pb.bCore ? FMath::Max(Cr0 + 1, 4) : Cr0 + 1, Cr1 - 1, -1);
		if (Crr > 0) AddSeg(3, (Pb.bCore && W - Crr <= 3) ? FMath::Max(Cr0 + 1, 4) : Cr0 + 1, Cr1 - 1, -1);
		auto DepthOf = [&](int32 Band) { return Band == 0 ? Cr0 : Band == 1 ? Fd : Band == 2 ? Cl : Crr; };
		// (the units: the back's, then the front's, as one list)
		TArray<const FRDSvcUnit23*> All;
		for (const FRDSvcUnit23& U : C.BackU) All.Add(&U);
		const int32 NBack = All.Num();
		for (const FRDSvcUnit23& U : C.FrontU) All.Add(&U);
		auto Pack = [&](int32 Ui, int32 S0, int32 S1) -> bool
		{
			const FRDSvcUnit23& U = *All[Ui];
			auto FreeOf = [&](int32 I) { return Segs[I].Hi - Segs[I].Lo - Segs[I].Taken; };
			int32 Pick = -1;
			// (its width in a segment: its own, or more where its band is too shallow for its least tiles)
			auto NeedIn = [&](int32 I) { const int32 Dp = FMath::Max(1, DepthOf(Segs[I].Band)); return FMath::Max(U.W, (U.MinArea + Dp - 1) / Dp); };
			if (U.Seg >= 0 && S0 + U.Seg < S1 && FreeOf(S0 + U.Seg) >= NeedIn(S0 + U.Seg)) Pick = S0 + U.Seg;
			if (Pick < 0)
			{
				// (else the segment with the most room left)
				int32 BestFree = -1;
				for (int32 J = S0; J < S1; ++J) { const int32 Fr = FreeOf(J); if (Fr >= NeedIn(J) && Fr > BestFree) { BestFree = Fr; Pick = J; } }
			}
			if (Pick < 0) return false;
			const int32 Wn = NeedIn(Pick); Segs[Pick].Us.Add(Ui); Segs[Pick].Ws.Add(Wn); Segs[Pick].Taken += Wn;
			return true;
		};
		TArray<int32> Over;
		for (int32 Ui = 0; Ui < All.Num(); ++Ui)
		{
			const bool bBackU = Ui < NBack;
			if (!Pack(Ui, bBackU ? 0 : BackEnd, bBackU ? BackEnd : FrontEnd)) Over.Add(Ui);
		}
		for (const int32 Ui : Over) if (!Pack(Ui, FrontEnd, Segs.Num())) Pack(Ui, 0, FrontEnd);
		// ---- the rooms laid: each segment's units in turn from its start, the last growing one taking what is left
		int32 Score = -(Cl + Crr);
		int32 DormNo = C.DormBase, Dorms = 0;
		auto ToAB = [&](int32 Band, int32 S, int32 T)
		{
			switch (Band)
			{
			case 0: return FIntPoint(Cr0 - 1 - T, S);
			case 1: return FIntPoint(Cr1 + T, S);
			case 2: return FIntPoint(S, Cl - 1 - T);
			default: return FIntPoint(S, W - Crr + T);
			}
		};
		for (const FSeg& Sg : Segs)
		{
			int32 GrowI = -1;
			for (int32 I = 0; I < Sg.Us.Num(); ++I) if (All[Sg.Us[I]]->bGrow) GrowI = I;
			const int32 Extra = Sg.Hi - Sg.Lo - Sg.Taken;
			const int32 Dep = DepthOf(Sg.Band);
			int32 Pos = Sg.Dir > 0 ? Sg.Lo : Sg.Hi;
			for (int32 I = 0; I < Sg.Us.Num(); ++I)
			{
				const FRDSvcUnit23& U = *All[Sg.Us[I]];
				const int32 Wu = Sg.Ws[I] + (I == GrowI ? Extra : 0);
				const int32 S0u = Sg.Dir > 0 ? Pos : Pos - Wu;
				Pos += Sg.Dir > 0 ? Wu : -Wu;
				TArray<int32> GotI; GotI.Init(-1, U.Rms.Num());
				for (int32 J = 0; J < U.Rms.Num(); ++J)
				{
					const FRDSvcRm23& Rr = U.Rms[J];
					const int32 Sa = S0u + Rr.S0, Sz_ = Rr.S1 < 0 ? S0u + Wu : S0u + Rr.S1;
					const int32 T0 = Rr.T0, T1 = Rr.T1 < 0 ? Dep : FMath::Min(Rr.T1, Dep);
					if (Sz_ <= Sa || T1 <= T0) continue;
					int32 Via = 0;
					if (Rr.Via >= 0) { if (!GotI.IsValidIndex(Rr.Via) || GotI[Rr.Via] < 0) continue; Via = GotI[Rr.Via]; }
					const FIntPoint Pa = ToAB(Sg.Band, Sa, T0), Pz = ToAB(Sg.Band, Sz_ - 1, T1 - 1);
					const FIntPoint Mn = Pa.ComponentMin(Pz), Mx = Pa.ComponentMax(Pz);
					const bool bDorm = Rr.Name == TEXT("#room");
					const FString Nm = bDorm ? FString::Printf(TEXT("room %d"), DormNo) : Rr.Name;
					GotI[J] = RDSvcAdd23(Pb, Nm, Rr.PlanRole, Mn.X, Mx.X + 1, Mn.Y, Mx.Y + 1, Via);
					if (GotI[J] >= 0)
					{
						if (bDorm) { ++DormNo; ++Dorms; }
						if (T1 - T0 >= 4) Score -= 4;          // (a room deeper than the drawings' 12 m)
					}
				}
				if (GotI.Num() && GotI[0] >= 0) Score += U.Weight;
			}
		}
		for (const FString& Nd : C.Need) if (!Pb.Rooms.ContainsByPredicate([&Nd](const FRDPlanRoom23& R_) { return R_.Name == Nd; })) return -1;
		if (Dorms < C.NeedDorms) return -1;
		if (!Pb.Valid(TOut)) return -1;
		return Score;
	};
	int32 BestScore = -1;
	FRDPlanStorey23 BestS;
	FString BestF;
	for (const int32 Cr0 : C.Cr0s)
		for (const int32 Fd : C.Fds)
			for (const int32 Cl : C.Sides)
				for (const int32 Crr : C.Sides)
				{
					FRDPlanStorey23 T;
					const int32 Sc = Try(Cr0, Fd, Cl, Crr, T);
					if (Sc > BestScore) { BestScore = Sc; BestS = MoveTemp(T); BestF = FString::Printf(TEXT("back %d, front %d, sides %d %d"), Cr0, Fd, Cl, Crr); }
				}
	if (BestScore < 0)
	{
		UE_LOG(LogRDList23h, Warning, TEXT("RDSVC23 building %d (%s, %d x %d, door %d): no plan fits"), BI, *RDTownKindName(B.Kind), D, W, Db);
		return false;
	}
	OutS = MoveTemp(BestS);
	OutS.Name = C.PlanName;
	UE_LOG(LogRDList23h, Verbose, TEXT("RDSVC23 building %d (%s, %d x %d): %d rooms (%s), score %d"), BI, *RDTownKindName(B.Kind), D, W, OutS.Rooms.Num(), *BestF, BestScore);
	return true;
}

bool ARDSection::ServicePlanned23(int32 BI) const
{
	return TownBlds.IsValidIndex(BI) && Plans23.Contains(BI) && RDServiceKind23(TownBlds[BI].Kind);
}

// ================================================================================================ the rooms furnished
void ARDSection::FurnishService23(int32 BI, int32 K, int32 R, const FRDPlanKit23& Kit)
{
	if (!Generator || !TownBlds.IsValidIndex(BI) || !RDServiceKind23(TownBlds[BI].Kind)) return;
	FRDBldPlan23* Pp = Plans23.Find(BI);
	if (!Pp || !Pp->Storeys.IsValidIndex(K) || !Pp->Storeys[K].Rooms.IsValidIndex(R)) return;
	FRDBldPlan23& P = *Pp;
	FRDPlanStorey23& S = P.Storeys[K];
	const FTownBld& B = TownBlds[BI];
	const FRDPlanRoom23& Rm = S.Rooms[R];
	const float M = Generator->TileSize;
	const int32 D = P.D, W = P.W, Db = P.DoorB;
	const float Z = 4.f + 300.f * K;
	const int32 Wd = R * 2;
	if (K == 0 && R == 0)
	{
		const FString P0 = FString::Printf(TEXT("p|%d|"), BI), C0 = FString::Printf(TEXT("counter|%d|"), BI);
		Services23.RemoveAll([&](const FString& L) { return L.StartsWith(P0) || L.StartsWith(C0); });
	}
	auto PlanW = [&](float U, float V) { return PlanPoint23(B, P, U, V, Z); };
	auto Log = [&](FName Nm, const TCHAR* How, float U, float V)
	{
		const FVector Lw = PlanW(U, V);
		Services23.Add(FString::Printf(TEXT("p|%d|%d|%d|%s|%s|%.0f|%.0f"), BI, K, R, *Nm.ToString(), How, Lw.X, Lw.Y));
	};
	auto PutL = [&](FName Nm, float U, float V, float Theta, float ZOff = 0.f, bool bFree = false) -> bool
	{
		if (!Kit.Put(Nm, U, V, Theta, Wd, ZOff, bFree)) return false;
		Log(Nm, ZOff > 1.f ? TEXT("on") : TEXT("put"), U, V);
		return true;
	};
	auto TileC = [&](const FIntPoint& T) { return FVector2D((T.X + 0.5f) * M, (T.Y + 0.5f) * M); };
	// (the tiles a piece blocks for the town's paths (the ground floor only): those it stands on by 60 cm or more each way (less its 15 cm),
	// never a kept way's (the integrated build's bank: its 311 cm teller desk blocked the lobby's only row beside its tile, and the break room,
	// the safe deposit and the vault had no path))
	auto BlockPlan = [&](const FVector2D& Cu, const FVector2D& H)
	{
		if (K != 0) return;
		const FBox2D Bx(Cu - H + FVector2D(15.f), Cu + H - FVector2D(15.f));
		if (Bx.Min.X >= Bx.Max.X || Bx.Min.Y >= Bx.Max.Y) return;
		for (int32 A = FMath::Max(0, FMath::FloorToInt(Bx.Min.X / M)); A <= FMath::Min(D - 1, FMath::FloorToInt(Bx.Max.X / M)); ++A)
			for (int32 Bb = FMath::Max(0, FMath::FloorToInt(Bx.Min.Y / M)); Bb <= FMath::Min(W - 1, FMath::FloorToInt(Bx.Max.Y / M)); ++Bb)
			{
				if (S.Keep.Contains(FIntPoint(A, Bb))) continue;
				const float Ou = FMath::Min(Bx.Max.X, (A + 1) * M) - FMath::Max(Bx.Min.X, A * M), Ov = FMath::Min(Bx.Max.Y, (Bb + 1) * M) - FMath::Max(Bx.Min.Y, Bb * M);
				if (Ou < 60.f || Ov < 60.f) continue;
				const FIntPoint Lt = PlanTile23(B, P, A, Bb);
				if (In(Lt)) Blocked[Idx(Lt)] = 1;
			}
	};
	if (K == 0 && R == 0)
	{
		// (the plan's desk tile (a clerk's, a counter's) blocked for the town's paths: the plan's ways go round it, the town's walked through its
		// keeper (the integrated build's shop 30: her body stopped 6 m short of the stock room); every kept way and doorway an access footprint,
		// so that no bed is made on it (AddTownBed reads the footprints: the keepers' beds stood in the shops' and the gear shop's ways))
		if (S.Desk.X >= 0) { const FIntPoint Lt = PlanTile23(B, P, S.Desk.X, S.Desk.Y); if (In(Lt)) Blocked[Idx(Lt)] = 1; }
		for (const FIntPoint& T : S.Keep)
			AddFoot(PlanW(TileC(T).X, TileC(T).Y), PlanYaw23(B, P, 0.f), FVector2D(M - 20.f, M - 20.f), true, TEXT("Keep23"));
	}
	// (the room's doorway: its tile in the room and the way into it)
	const FRDPlanDoor23* Dr0 = nullptr;
	for (const FRDPlanDoor23& Dr : S.Doors) if (Dr.Ra == R) { Dr0 = &Dr; break; }
	const FIntPoint DoorT = Dr0 ? Dr0->Ta : FIntPoint(D - 1, Db);
	const FIntPoint DIn = Dr0 ? Dr0->Ta - Dr0->Tb : FIntPoint(-1, 0);
	const TArray<FIntPoint> Tiles = Kit.TilesOf(Wd);
	if (Tiles.Num() == 0) return;
	// (its wall slots: a tile's side that is a wall of the room, the farthest from its doorway first; the open room's off its kept ways)
	TArray<TPair<FIntPoint, int32>> Slots;
	for (const FIntPoint& T : Tiles)
	{
		if (R == 0 && (S.Keep.Contains(T) || T == S.Desk)) continue;
		for (int32 Sd = 0; Sd < 4; ++Sd) if (Kit.WallSide(T, Sd)) Slots.Add(TPair<FIntPoint, int32>(T, Sd));
	}
	const FVector2D DoorC = TileC(DoorT);
	Slots.Sort([&](const TPair<FIntPoint, int32>& X, const TPair<FIntPoint, int32>& Y)
	{
		const float Dx = FVector2D::DistSquared(TileC(X.Key) + FVector2D(RDP23Dir4[X.Value].X, RDP23Dir4[X.Value].Y) * 100.f, DoorC);
		const float Dy = FVector2D::DistSquared(TileC(Y.Key) + FVector2D(RDP23Dir4[Y.Value].X, RDP23Dir4[Y.Value].Y) * 100.f, DoorC);
		return Dx > Dy;
	});
	// (a piece's back to a wall: up to N of them on the slots far from the doorway first (or near), at the offsets along each wall given)
	TArray<FVector2D> LastAt;
	auto WallPos = [&](FName Nm, const FIntPoint& T, int32 Sd, float Off, float& U, float& V, float& Theta) -> bool
	{
		const FRDPiece* Pc_ = Pc(Nm);
		if (!Pc_ || !Kit.WallSide(T, Sd)) return false;
		const FIntPoint N = T + RDP23Dir4[Sd];
		const float Gap = (Kit.WidAt(N.X, N.Y) < 0 ? 24.f : 10.f) + Pc_->Size.X * 0.5f;
		Theta = Sd == 0 ? 0.f : Sd == 1 ? 180.f : Sd == 2 ? 90.f : -90.f;
		const FVector2D Cc = TileC(T);
		const float Span = FMath::Max(0.f, M * 0.5f - (float)Pc_->Size.Y * 0.5f - 14.f);
		if (Sd < 2) { U = Sd == 0 ? T.X * M + Gap : (T.X + 1) * M - Gap; V = Cc.Y + Off * Span; }
		else { V = Sd == 2 ? T.Y * M + Gap : (T.Y + 1) * M - Gap; U = Cc.X + Off * Span; }
		return true;
	};
	auto OnWalls = [&](FName Nm, int32 N, bool bNear, std::initializer_list<float> Offs) -> int32
	{
		int32 Got = 0;
		LastAt.Reset();
		for (int32 I = 0; I < Slots.Num() && Got < N; ++I)
		{
			const TPair<FIntPoint, int32>& Sl = Slots[bNear ? Slots.Num() - 1 - I : I];
			for (const float Off : Offs)
			{
				if (Got >= N) break;
				float U, V, Th;
				if (!WallPos(Nm, Sl.Key, Sl.Value, Off, U, V, Th)) break;
				if (Kit.Against(Nm, Sl.Key, Sl.Value, Off, 0.f)) { Log(Nm, TEXT("against"), U, V); LastAt.Add(FVector2D(U, V)); ++Got; }
			}
		}
		return Got;
	};
	// (a container's back to a wall, where it is free: its box inside the room, off the doorways and the other pieces)
	auto HalfOf = [&](FName Nm, float Theta, FVector2D& H) -> bool
	{
		const FRDPiece* Pc_ = Pc(Nm);
		if (!Pc_) return false;
		const int32 Q = ((FMath::RoundToInt(Theta / 90.f) % 4) + 4) % 4;
		H = Q % 2 == 0 ? FVector2D(Pc_->Size.X * 0.5f, Pc_->Size.Y * 0.5f) : FVector2D(Pc_->Size.Y * 0.5f, Pc_->Size.X * 0.5f);
		return true;
	};
	auto FreeAt = [&](FName Nm, float U, float V, float Theta, bool bZones) -> bool
	{
		FVector2D H;
		if (!HalfOf(Nm, Theta, H)) return false;
		const FBox2D Bx(FVector2D(U, V) - H, FVector2D(U, V) + H);
		if (!Kit.Inside(Bx, Wd)) return false;
		const FBox2D Sh(Bx.Min + FVector2D(1.f), Bx.Max - FVector2D(1.f));
		if (bZones) for (const FBox2D& Zb : Kit.Zones) if (Sh.Intersect(Zb)) return false;
		for (const FBox2D& Ub : Kit.Used) if (Sh.Intersect(Ub)) return false;
		return true;
	};
	auto WallBox = [&](FName Nm, const TCHAR* BoxKind, int32 N, bool bNear, std::initializer_list<float> Offs) -> int32
	{
		int32 Got = 0;
		for (int32 I = 0; I < Slots.Num() && Got < N; ++I)
		{
			const TPair<FIntPoint, int32>& Sl = Slots[bNear ? Slots.Num() - 1 - I : I];
			for (const float Off : Offs)
			{
				if (Got >= N) break;
				float U, V, Th;
				if (!WallPos(Nm, Sl.Key, Sl.Value, Off, U, V, Th) || !FreeAt(Nm, U, V, Th, true)) continue;
				const int32 C0 = Containers.Num();
				// (AddContainer blocks the tiles it touches by its own rule: the plan's kept ways put back as they were)
				TArray<TPair<int32, uint8>> KeptWas;
				if (K == 0) for (const FIntPoint& T : S.Keep) { const FIntPoint Lt = PlanTile23(B, P, T.X, T.Y); if (In(Lt)) KeptWas.Add(TPair<int32, uint8>(Idx(Lt), Blocked[Idx(Lt)])); }
				const bool bLaid = AddContainer(Nm, PlanW(U, V), PlanYaw23(B, P, Th), BoxKind);
				for (const TPair<int32, uint8>& Kw : KeptWas) Blocked[Kw.Key] = Kw.Value;
				if (!bLaid) continue;
				FVector2D H; HalfOf(Nm, Th, H);
				Kit.Used.Add(FBox2D(FVector2D(U, V) - H, FVector2D(U, V) + H));
				Log(Nm, Containers.Num() > C0 ? TEXT("container") : TEXT("box"), U, V);
				++Got;
			}
		}
		return Got;
	};
	// (a counter: its front (+X) toward Theta, its measured middle at (U, V) (the mesh's box through its Adjust, as BankDesk22's); laid where
	// asked (the plan holds its place); its keeper's place 50 cm behind it, hers 40 cm before it)
	struct FSvcCounter { bool bOk = false; FVector At = FVector::ZeroVector, Fc = FVector::ZeroVector, KeeperAt = FVector::ZeroVector, SpotAt = FVector::ZeroVector; float Yaw = 0.f; FVector2D Sz = FVector2D::ZeroVector; };
	auto Counter = [&](FName Nm, float U, float V, float Theta) -> FSvcCounter
	{
		FSvcCounter Ct;
		const FRDPiece* Dp = Pc(Nm);
		if (!Dp || !Dp->Mesh) { UE_LOG(LogRDList23h, Warning, TEXT("RDSVC23 no %s"), *Nm.ToString()); return Ct; }
		const float Yaw = PlanYaw23(B, P, Theta);
		FVector Fc0; FVector2D Sz; float Front0;
		FootOf(Dp, FTransform(FRotator(0.f, Yaw, 0.f), FVector::ZeroVector), Fc0, Sz, Front0);
		const FVector Mid = PlanW(U, V);
		const FVector At = Mid - FVector(Fc0.X, Fc0.Y, 0.f);
		if (!AddPiece(Nm, FTransform(FRotator(0.f, Yaw, 0.f), At))) return Ct;
		if (K == 0) AddFoot(Mid, Yaw, Sz, false, Nm);
		FVector2D H; const int32 Q = ((FMath::RoundToInt(Theta / 90.f) % 4) + 4) % 4;
		H = Q % 2 == 0 ? Sz * 0.5f : FVector2D(Sz.Y, Sz.X) * 0.5f;
		Kit.Used.Add(FBox2D(FVector2D(U, V) - H, FVector2D(U, V) + H));
		BlockPlan(FVector2D(U, V), H);
		const FVector Fw = FRotator(0.f, Yaw, 0.f).Vector();
		Ct.bOk = true; Ct.At = At; Ct.Fc = Mid; Ct.Yaw = Yaw; Ct.Sz = Sz;
		Ct.KeeperAt = Mid - Fw * (Sz.X * 0.5f + 50.f);
		Ct.SpotAt = Mid + Fw * (Sz.X * 0.5f + 40.f);
		Log(Nm, TEXT("counter"), U, V);
		return Ct;
	};
	auto PostAt = [&](ERDTownRole Who, int32 Nth, const FVector& At, float Yaw) -> bool
	{
		int32 N = 0;
		for (FTownPost& Po : TownPosts)
			if (Po.Bld == BI && Po.Role == Who && N++ == Nth) { Po.At = FVector(At.X, At.Y, Po.At.Z); Po.Yaw = Yaw; Po.bKeepAt22 = true; return true; }
		return false;
	};
	auto SpotAdd = [&](uint8 SpKind, const FVector& At, float Yaw, bool bFirst = false)
	{
		FTownSpot Sp; Sp.Kind = SpKind; Sp.At = At; Sp.Yaw = Yaw; Sp.Bld = BI;
		int32 At0 = -1;
		if (bFirst) At0 = TownSpots.IndexOfByPredicate([&](const FTownSpot& X) { return X.Kind == SpKind && X.Bld == BI; });
		if (At0 >= 0) TownSpots.Insert(Sp, At0); else TownSpots.Add(Sp);
	};
	auto CounterLine = [&](const TCHAR* What, const FSvcCounter& Ct, FName Nm)
	{
		Services23.Add(FString::Printf(TEXT("counter|%d|%s|%s|%.0f|%.0f|%.0f|%.0f|%.0f|%.1f|%s|%d"), BI, *RDTownKindName(B.Kind), What, Ct.SpotAt.X, Ct.SpotAt.Y, Ct.SpotAt.Z,
			Ct.KeeperAt.X, Ct.KeeperAt.Y, Ct.Yaw, *Nm.ToString(), R));
	};
	// (the entry's counter on the plan's desk tile: its front toward the front wall, near the tile's front edge, its keeper behind it on the tile)
	auto EntryCounter = [&](FName Nm, ERDTownRole Who, uint8 SpKind, const TCHAR* What) -> FSvcCounter
	{
		FSvcCounter Ct;
		if (K != 0 || S.Desk.X < 0) return Ct;
		const FRDPiece* Dp = Pc(Nm);
		const float HalfD = Dp ? (float)Dp->Size.X * 0.5f : 40.f;
		Ct = Counter(Nm, (S.Desk.X + 1) * M - 20.f - HalfD, (S.Desk.Y + 0.5f) * M, 0.f);
		if (!Ct.bOk) return Ct;
		PostAt(Who, 0, Ct.KeeperAt, Ct.Yaw);
		if (SpKind != 0xFF) SpotAdd(SpKind, Ct.SpotAt, Ct.Yaw + 180.f);
		CounterLine(What, Ct, Nm);
		return Ct;
	};
	// (a counter inside a room, before its doorway: 120 cm in from the doorway's wall, facing it; its keeper behind it)
	auto RoomCounter = [&](FName Nm, ERDTownRole Who, uint8 SpKind, const TCHAR* What) -> FSvcCounter
	{
		FSvcCounter Ct;
		if (!Dr0) return Ct;
		const FRDPiece* Dp = Pc(Nm);
		const float HalfD = Dp ? (float)Dp->Size.X * 0.5f : 40.f;
		const FVector2D In2(DIn.X, DIn.Y);
		const FVector2D WallMid = TileC(DoorT) - In2 * (M * 0.5f);
		const FVector2D Cc = WallMid + In2 * (120.f + HalfD);
		const float Theta = DIn.X > 0 ? 180.f : DIn.X < 0 ? 0.f : DIn.Y > 0 ? -90.f : 90.f;          // (facing the doorway: against the way in)
		Ct = Counter(Nm, Cc.X, Cc.Y, Theta);
		if (!Ct.bOk) return Ct;
		PostAt(Who, 0, Ct.KeeperAt, Ct.Yaw);
		if (SpKind != 0xFF) SpotAdd(SpKind, Ct.SpotAt, Ct.Yaw + 180.f);
		CounterLine(What, Ct, Nm);
		return Ct;
	};
	auto Work = [&](const TCHAR* WKind, const FVector& At, float Yaw, const TCHAR* Prop)
	{
		FTownWork Wk; Wk.Kind = WKind; Wk.At = At; Wk.Yaw = Yaw; Wk.Group = TW_Smithy; Wk.Bld = BI; Wk.Prop = Prop ? FName(Prop) : NAME_None;
		TownWorks.Add(Wk);
	};
	const FVector2D RCtr((Rm.A0 + Rm.A1) * M * 0.5f, (Rm.B0 + Rm.B1) * M * 0.5f);
	// (a table with chairs round it at the room's middle (pulled toward its far side), and the chairs)
	auto TableChairs = [&](FName Tb, int32 Chairs) -> bool
	{
		const FRDPiece* Tp = Pc(Tb);
		if (!Tp) return false;
		for (const float Pull : { 40.f, 0.f, 100.f, -60.f })
		{
			const FVector2D At = RCtr - FVector2D(DIn.X, DIn.Y) * -Pull;
			if (!PutL(Tb, At.X, At.Y, 0.f)) continue;
			for (int32 Q = 0; Q < Chairs; ++Q)
			{
				const float Sg = Q % 2 ? 1.f : -1.f, Uq = Chairs > 2 ? (Q < 2 ? -0.25f : 0.25f) : 0.f;
				PutL(TEXT("Heaven.Chair23"), At.X + Uq * Tp->Size.X, At.Y + Sg * (Tp->Size.Y * 0.5f + 32.f), Sg > 0 ? -90.f : 90.f);
			}
			return true;
		}
		return false;
	};
	const FString& RName = Rm.Name;
	switch (B.Kind)
	{
	// ---------------------------------------------------------------- the clinic
	case TK_Healer:
		if (R == 0)
		{
			// (the waiting room by the door: chairs along its walls, a bench, a plant, the water)
			OnWalls(TEXT("Heaven.Svc23.WaitBench"), 2, true, { 0.f });
			OnWalls(TEXT("Heaven.Chair23"), 6, true, { -0.6f, 0.f, 0.6f });
			OnWalls(TEXT("Heaven.WaterDispenser23"), 1, true, { 0.9f });
			OnWalls(TEXT("Heaven.Planter23"), 1, false, { 1.f });
		}
		else if (RName == TEXT("reception"))
		{
			// (the clinic's desk (Heaven.Fountain, 946's) facing the doorway, the healer behind it, F at its front heals)
			const FSvcCounter Ct = RoomCounter(TEXT("Fountain"), ERDTownRole::Healer, TS_Basin, TEXT("healer"));
			if (!Ct.bOk) UE_LOG(LogRDList23h, Warning, TEXT("RDSVC23 no clinic desk in building %d"), BI);
			OnWalls(TEXT("Heaven.Drawers23"), 1, false, { 0.8f });
			OnWalls(TEXT("Heaven.Printer23"), 1, false, { -0.8f });
		}
		else if (Rm.Role == PR23_Exam)
		{
			const bool bProc = RName.StartsWith(TEXT("procedure"));
			// (the exam table: its head to the far wall (the procedure room's in its middle), a sink by the door, a chair, the cabinet)
			if (!bProc || !PutL(TEXT("Heaven.Svc23.ExamTable"), RCtr.X, RCtr.Y, (Rm.A1 - Rm.A0) >= (Rm.B1 - Rm.B0) ? 0.f : 90.f))
				OnWalls(TEXT("Heaven.Svc23.ExamTable"), 1, false, { 0.f, -0.5f, 0.5f });
			OnWalls(TEXT("Heaven.Svc23.MedCabinet"), 1, false, { 0.9f, -0.9f });
			OnWalls(TEXT("Heaven.Sink23"), 1, true, { 0.f, 0.8f, -0.8f });
			OnWalls(TEXT("Heaven.Chair23"), 1, true, { -0.8f, 0.8f });
			if (bProc) OnWalls(TEXT("Heaven.CleaningCart23"), 1, false, { -0.8f, 0.8f });
		}
		else if (Rm.Role == PR23_Lab)
		{
			// (the lab: the alchemist's table (TownTables14's, laid here: the clinic's tables are its plan's), the lab bench and its microscope)
			if (K == 0 && Generator->bTables14 && Generator->AlchemistPiece != NAME_None) OnWalls(Generator->AlchemistPiece, 1, false, { 0.f, 0.6f, -0.6f });
			if (OnWalls(TEXT("Heaven.Svc23.LabTable"), 1, false, { 0.f, 0.6f, -0.6f }) && LastAt.Num())
			{
				const FRDPiece* Lt = Pc(TEXT("Heaven.Svc23.LabTable"));
				if (Lt) PutL(TEXT("Heaven.Svc23.Microscope"), LastAt[0].X, LastAt[0].Y, 0.f, (float)Lt->Size.Z, true);
			}
			OnWalls(TEXT("Heaven.Sink23"), 1, true, { 0.f, 0.8f });
			OnWalls(TEXT("Heaven.Svc23.MedCabinet"), 1, false, { 0.9f, -0.9f });
		}
		else if (RName == TEXT("storage"))
		{
			OnWalls(TEXT("Heaven.StorageShelving23"), 3, false, { 0.f, 0.6f, -0.6f });
			WallBox(TEXT("Barrel2"), TEXT("barrel"), 1, true, { 0.8f, -0.8f });
		}
		break;
	// ---------------------------------------------------------------- the bank
	case TK_Storehouse:
		if (R == 0)
		{
			// (the teller counter on the plan's desk tile before the teller line: the bank's reception desk (957 bank's) with its monitor, keyboard and
			// computer, its keeper behind it, F at its front opens her storage (BankDesk22's service, at the counter now))
			const FRDPiece* Dp = Pc(TEXT("Heaven.Reception22"));
			if (Dp && Dp->Mesh && S.Desk.X >= 0 && K == 0)
			{
				const float HalfD = (float)Dp->Size.X * 0.5f, HalfW = (float)Dp->Size.Y * 0.5f;
				const float Away = FMath::Sign((float)(S.Desk.Y - Db));
				// (its near end 165 cm or more off the door's line)
				const float Shift = Away * FMath::Max(0.f, HalfW - 135.f);
				const FSvcCounter Ct = Counter(TEXT("Heaven.Reception22"), (S.Desk.X + 1) * M - 20.f - HalfD, (S.Desk.Y + 0.5f) * M + Shift, 0.f);
				if (Ct.bOk)
				{
					const float Top = Dp->Size.Z;
					const FQuat Q = FRotator(0.f, Ct.Yaw, 0.f).Quaternion();
					const FVector Fw = Q.GetForwardVector(), Rt = Q.GetRightVector();
					int32 NPut = 1;
					NPut += AddPiece(TEXT("Heaven.Monitor22"), FTransform(FRotator(0.f, Ct.Yaw + 180.f, 0.f), Ct.At + Fw * 8.f + FVector(0, 0, Top))) ? 1 : 0;
					NPut += AddPiece(TEXT("Heaven.Keyboard22"), FTransform(FRotator(0.f, Ct.Yaw + 180.f, 0.f), Ct.At - Fw * 18.f + FVector(0, 0, Top))) ? 1 : 0;
					// (the list of 2026-12-28, PR 3: the computer's 80 cm tower stands on the floor at the desk's end, as the towers' offices have it)
					if (RDRest34On()) NPut += PcOnFloor34(TEXT("Heaven.PcTower22"), Ct.At, Fw, Rt, HalfD, HalfW, Ct.Yaw + 180.f) ? 1 : 0;
					else NPut += AddPiece(TEXT("Heaven.PcTower22"), FTransform(FRotator(0.f, Ct.Yaw + 180.f, 0.f), Ct.At + Rt * (Dp->Size.Y * 0.32f) + FVector(0, 0, Top))) ? 1 : 0;
					PostAt(ERDTownRole::Keeper, 0, Ct.KeeperAt, Ct.Yaw);
					SpotAdd(TS_Stash, Ct.SpotAt, Ct.Yaw + 180.f);
					CounterLine(TEXT("stash"), Ct, TEXT("Heaven.Reception22"));
					// (bank22's line, as BankDesk22 wrote it: the desk's measured footprint, the way in, the door's tile, its mesh)
					const FVector InW = -FVector(RDP23Dir4[B.DoorSide].X, RDP23Dir4[B.DoorSide].Y, 0.f);
					const FVector DoorW = TileWorld(B.DoorTile);
					const FString Line = FString::Printf(TEXT("clerk|%d|%s|%.0f|%.0f|%.1f|%.0f|%.0f|%.1f|%d"), BI, *TownKindName(B.Kind), Ct.KeeperAt.X, Ct.KeeperAt.Y, Ct.Yaw, Ct.At.X, Ct.At.Y, Ct.Yaw, NPut)
						+ FString::Printf(TEXT("|%.0f|%.0f|%.0f|%.0f|%.3f|%.3f|%.0f|%.0f|%s|%d"), Ct.Fc.X, Ct.Fc.Y, Ct.Sz.X, Ct.Sz.Y, InW.X, InW.Y, DoorW.X, DoorW.Y, *Dp->Mesh->GetName(), 0);
					bool bHad = false;
					for (FString& L : Clerks22) if (L.StartsWith(FString::Printf(TEXT("clerk|%d|"), BI))) { L = Line; bHad = true; }
					if (!bHad) Clerks22.Add(Line);
				}
			}
			// (the ATM by the entry, against the front wall beside the door; the waiting sofas and a plant along the lobby's walls)
			if (K == 0)
				for (const int32 Dx : { -1, 1, -2, 2 })
				{
					const FIntPoint T(D - 1, Db + Dx);
					if (T.Y < 0 || T.Y >= W || Kit.WidAt(T.X, T.Y) != 0 || S.Keep.Contains(T) || T == S.Desk) continue;
					float U, V, Th;
					if (WallPos(TEXT("Heaven.Svc23.ATM"), T, 1, Dx < 0 ? 0.6f : -0.6f, U, V, Th) && Kit.Against(TEXT("Heaven.Svc23.ATM"), T, 1, Dx < 0 ? 0.6f : -0.6f, 0.f)) { Log(TEXT("Heaven.Svc23.ATM"), TEXT("against"), U, V); break; }
				}
			OnWalls(TEXT("Heaven.SofaSmall23"), 2, true, { 0.f });
			OnWalls(TEXT("Heaven.Planter23"), 2, false, { 1.f, -1.f });
		}
		else if (Rm.Role == PR23_Teller)
		{
			// (the teller line behind the counter: the tellers' desks and their printer)
			const float Theta = DIn.X > 0 ? 180.f : DIn.X < 0 ? 0.f : DIn.Y > 0 ? -90.f : 90.f;
			for (const float Pull : { 60.f, 0.f, 120.f })
				if (Kit.Desk(RCtr.X + DIn.X * Pull, RCtr.Y + DIn.Y * Pull, Theta, Wd, false)) { Log(TEXT("Heaven.Desk23"), TEXT("put"), RCtr.X, RCtr.Y); break; }
			OnWalls(TEXT("Heaven.Printer23"), 1, false, { 0.8f, -0.8f });
			OnWalls(TEXT("Heaven.Archive23"), 1, false, { 0.f });
		}
		else if (Rm.Role == PR23_Vault)
		{
			// (the vault's door against the back wall (Town.StashChest, 946's: its plate 55 cm behind its point), her storage's spot at its point, the
			// first of the bank's; a safe)
			bool bPut = false;
			for (const FIntPoint& T : Tiles)
			{
				if (T.X != 0 || !Kit.WallSide(T, 0)) continue;
				const float U = 90.f, V = (T.Y + 0.5f) * M;
				if (!PutL(TEXT("Town.StashChest"), U, V, 0.f, 0.f, true)) continue;
				SpotAdd(TS_Stash, PlanW(U, V), PlanYaw23(B, P, 0.f), true);
				Services23.Add(FString::Printf(TEXT("counter|%d|%s|vault|%.0f|%.0f|%.0f|0|0|0|Town.StashChest|%d"), BI, *RDTownKindName(B.Kind), PlanW(U, V).X, PlanW(U, V).Y, PlanW(U, V).Z, R));
				bPut = true; break;
			}
			if (!bPut) UE_LOG(LogRDList23h, Warning, TEXT("RDSVC23 no room for the bank's vault in building %d"), BI);
			WallBox(TEXT("Chest"), TEXT("chest"), 1, true, { 0.7f, -0.7f });
		}
		else if (RName == TEXT("safe deposit"))
		{
			OnWalls(TEXT("Heaven.Archive23"), 3, false, { 0.f, 0.6f, -0.6f });
			OnWalls(TEXT("Heaven.Drawers23"), 1, true, { 0.8f, -0.8f });
		}
		break;
	// ---------------------------------------------------------------- the market and the shops
	case TK_Store: case TK_Shop:
		if (R == 0 && K == 0)
		{
			const int32 SKind = ShopKind21(BI);
			const bool bGrocery = B.Kind == TK_Store || SKind == 0;
			// ---- the checkout where ShopFurnish21 laid it (the clerk's post and his counter (Clerk22) are read from the same place)
			const FVector In_ = -FVector(RDP23Dir4[B.DoorSide].X, RDP23Dir4[B.DoorSide].Y, 0.f);
			const FVector Across(In_.Y, -In_.X, 0.f);
			const float Side = ShopSide21(BI);
			const FVector DoorWall = TileWorld(B.DoorTile) - In_ * (M * 0.5f);
			const FVector Inside = TileWorld(B.DoorTile) + In_ * 260.f;
			const FVector Ck = Inside + Across * (Side * 130.f);
			const float CkYaw = In_.Rotation().Yaw + (Side > 0.f ? 180.f : 0.f);
			AddPiece(TEXT("Heaven.Checkout21"), FTransform(FRotator(0, CkYaw, 0), Ck));
			{
				// (its box in the plan: 260 cm in from the door's tile's middle, 130 aside toward the clerk's side)
				const FVector Bw = PlanPoint23(B, P, 0.f, 1.f, 0.f) - PlanPoint23(B, P, 0.f, 0.f, 0.f);
				const float SideB = FVector::DotProduct(Bw, Across * Side) > 0.f ? 1.f : -1.f;
				const FVector2D Cp((D - 0.5f) * M - 260.f, (Db + 0.5f) * M + SideB * 130.f);
				Kit.Used.Add(FBox2D(Cp - FVector2D(90.f, 35.f), Cp + FVector2D(90.f, 35.f)));
				BlockPlan(Cp, FVector2D(90.f, 35.f));          // (the door's column beside it kept: ShopFurnish21's MarkBlocked left it as the room's lane)
				Log(TEXT("Heaven.Checkout21"), TEXT("counter"), Cp.X, Cp.Y);
			}
			SpotAdd(TS_Counter, Ck, (-In_).Rotation().Yaw);
			{
				FSvcCounter Ct; Ct.SpotAt = Ck; Ct.KeeperAt = Inside + Across * (Side * 230.f); Ct.Yaw = CkYaw;
				CounterLine(TEXT("store"), Ct, TEXT("Heaven.Checkout21"));
			}
			// ---- the gondolas in rows across the sales floor, 6.45 m in from the door's wall and every 2.7 m (ShopFurnish21's rows), each where the
			// plan leaves the floor free (the back rooms, the ways to their doors)
			int32 Gondolas = 0, Row = 0;
			const float Depth = D * M;
			for (float Dd = 645.f; Dd + 45.f <= Depth - 120.f; Dd += 270.f, ++Row)
			{
				const float U = Depth - Dd;
				const float A0 = 210.f, A1 = W * M - 210.f;
				const int32 NSlots = FMath::Max(0, FMath::FloorToInt((A1 - A0) / 125.f) + 1);
				for (int32 Q = 0; Q < NSlots; ++Q)
				{
					if (NSlots >= 5 && Q == NSlots / 2) continue;          // (a cross aisle half way along a long row)
					const float V = A0 + Q * 125.f + ((A1 - A0) - (NSlots - 1) * 125.f) * 0.5f;
					const int32 Gk = SKind >= 0 ? GondolaOf17(SKind) : (Row + Q) % 3;
					extern FName RDGondolaPiece27(const ARDDungeonGenerator* G, int32 Kind, int32 Pick);          // (the list of 2026-12-11, PR 6: RDList27f.cpp)
					if (PutL(RDGondolaPiece27(Generator, Gk, BI + Row * 2 + Q), U, V, 0.f)) ++Gondolas;
				}
			}
			// ---- the grocery's: dairy coolers along the back rooms' walls, produce along a side wall, a freezer, the deli counter
			if (bGrocery)
			{
				int32 Cool = 0;
				for (const TPair<FIntPoint, int32>& Sl : Slots)
				{
					if (Sl.Value != 0 || Kit.WidAt(Sl.Key.X - 1, Sl.Key.Y) < 0 || Cool >= 6) continue;
					for (const float Off : { -0.55f, 0.55f })
					{
						float U, V, Th;
						if (WallPos(TEXT("Heaven.Svc23.Cooler"), Sl.Key, 0, Off, U, V, Th) && Kit.Against(TEXT("Heaven.Svc23.Cooler"), Sl.Key, 0, Off, 0.f)) { Log(TEXT("Heaven.Svc23.Cooler"), TEXT("against"), U, V); ++Cool; }
					}
				}
				// (produce on the side wall away from the checkout, the freezer and the deli on the other)
				const FVector Bw = PlanPoint23(B, P, 0.f, 1.f, 0.f) - PlanPoint23(B, P, 0.f, 0.f, 0.f);
				const int32 CkSd = FVector::DotProduct(Bw, Across * Side) > 0.f ? 3 : 2;
				const int32 FarSd = CkSd == 3 ? 2 : 3;
				int32 Prod = 0, Frz = 0; bool bDeli = false;
				for (const TPair<FIntPoint, int32>& Sl : Slots)
				{
					if (Kit.WidAt(Sl.Key.X + RDP23Dir4[Sl.Value].X, Sl.Key.Y + RDP23Dir4[Sl.Value].Y) >= 0) continue;          // (an outer wall)
					if (Sl.Value == FarSd && Prod < 3)
					{
						float U, V, Th;
						if (WallPos(TEXT("Heaven.Svc23.Produce"), Sl.Key, Sl.Value, 0.f, U, V, Th) && Kit.Against(TEXT("Heaven.Svc23.Produce"), Sl.Key, Sl.Value, 0.f, 0.f)) { Log(TEXT("Heaven.Svc23.Produce"), TEXT("against"), U, V); ++Prod; }
					}
					else if (Sl.Value == CkSd && Sl.Key.X < D - 3)
					{
						float U, V, Th;
						if (!bDeli && WallPos(TEXT("Heaven.Svc23.Cooler"), Sl.Key, Sl.Value, 0.f, U, V, Th) && Kit.Against(TEXT("Heaven.Svc23.Cooler"), Sl.Key, Sl.Value, 0.f, 0.f))
						{
							// (the deli: its case against the wall, its counter before it with the till on it)
							Log(TEXT("Heaven.Svc23.Cooler"), TEXT("against"), U, V);
							const FRDPiece* Cp_ = Pc(TEXT("Heaven.Svc23.Cooler"));
							const FRDPiece* Dc = Pc(TEXT("Heaven.Svc23.Counter"));
							if (Cp_ && Dc)
							{
								const FVector2D Fw(FMath::Cos(FMath::DegreesToRadians(Th)), FMath::Sin(FMath::DegreesToRadians(Th)));
								const FVector2D Cc = FVector2D(U, V) + Fw * (Cp_->Size.X * 0.5f + 110.f + Dc->Size.X * 0.5f);
								// (its front toward the floor, the server's side toward the case)
								if (PutL(TEXT("Heaven.Svc23.Counter"), Cc.X, Cc.Y, Th))
								{
									Services23.Add(FString::Printf(TEXT("p|%d|%d|%d|deli|deli|%.0f|%.0f"), BI, K, R, PlanW(Cc.X, Cc.Y).X, PlanW(Cc.X, Cc.Y).Y));
									PutL(TEXT("Heaven.Svc23.CashMonitor"), Cc.X, Cc.Y, Th + 180.f, (float)Dc->Size.Z, true);
								}
							}
							bDeli = true;
						}
						else if (bDeli && Frz < 1 && WallPos(TEXT("Heaven.Svc23.Freezer"), Sl.Key, Sl.Value, 0.f, U, V, Th) && Kit.Against(TEXT("Heaven.Svc23.Freezer"), Sl.Key, Sl.Value, 0.f, 0.f)) { Log(TEXT("Heaven.Svc23.Freezer"), TEXT("against"), U, V); ++Frz; }
					}
				}
				if (Frz == 0) OnWalls(TEXT("Heaven.Svc23.Freezer"), 1, false, { 0.f });
			}
			// (the test's line, as ShopFurnish21's: its rectangle, the clerk's and the customer's places, the door's wall, the way in, the rows' turn)
			const FVector C0 = TileWorld(B.Min) - FVector(M * 0.5f, M * 0.5f, 0.f), C1 = TileWorld(B.Max - FIntPoint(1, 1)) + FVector(M * 0.5f, M * 0.5f, 0.f);
			const float GyYaw = PlanYaw23(B, P, 0.f);
			Shops21.Add(FString::Printf(TEXT("shop|%d|%d|%d|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f"), BI, SKind, Gondolas, Ck.X, Ck.Y, C0.X, C0.Y, C1.X, C1.Y,
				(Inside + Across * (Side * 230.f)).X, (Inside + Across * (Side * 230.f)).Y, (Ck - Across * (Side * 140.f)).X, (Ck - Across * (Side * 140.f)).Y));
			Shops21.Last() += FString::Printf(TEXT("|%.0f|%.0f|%.3f|%.3f|%.1f"), DoorWall.X, DoorWall.Y, In_.X, In_.Y, GyYaw);
		}
		else if (RName == TEXT("walk-in cooler"))
		{
			OnWalls(TEXT("Heaven.Fridge23"), 2, false, { 0.f, 0.6f, -0.6f });
			OnWalls(TEXT("Heaven.StorageShelving23"), 1, true, { 0.6f, -0.6f });
		}
		else if (RName == TEXT("utility room"))
		{
			OnWalls(TEXT("Heaven.CleaningCart23"), 1, false, { 0.f });
			OnWalls(TEXT("Heaven.Sink23"), 1, true, { 0.6f, -0.6f });
			OnWalls(TEXT("Heaven.StorageShelving23"), 1, false, { 0.6f, -0.6f });
		}
		else if (Rm.Role == PR23_Stock)
		{
			// (receiving and stock, a shop's stock room: shelving along its walls, a crate)
			OnWalls(TEXT("Heaven.StorageShelving23"), 4, false, { 0.f, 0.6f, -0.6f });
			WallBox(TEXT("Crate"), TEXT("crate"), 1, true, { 0.7f, -0.7f });
		}
		break;
	// ---------------------------------------------------------------- the gear shop
	case TK_Smithy:
		if (R == 0 && K == 0)
		{
			// (the customer lobby's service counter on the plan's desk tile, the smith behind it, F at its front: the smith's work)
			const FSvcCounter Ct = EntryCounter(TEXT("Heaven.Reception23"), ERDTownRole::Smith, TS_Smith, TEXT("smith"));
			if (Ct.bOk)
			{
				if (const FRDPiece* Rp = Pc(TEXT("Heaven.Reception23")))
					AddPiece(TEXT("Heaven.Monitor23"), FTransform(FRotator(0.f, Ct.Yaw + 180.f, 0.f), Ct.At + FVector(0, 0, Rp->Size.Z)));
				Work(TEXT("Talk"), Ct.KeeperAt, Ct.Yaw, nullptr);
			}
			OnWalls(TEXT("Heaven.Chair23"), 2, true, { -0.5f, 0.5f });
			// (the bays: a car on a lift where two free tiles lie side by side, up to two)
			int32 Lifts = 0;
			const FRDPiece* Lp = Pc(TEXT("Heaven.Svc23.CarLift"));
			auto OpenT = [&](const FIntPoint& T) { return Kit.WidAt(T.X, T.Y) == 0 && !S.Keep.Contains(T) && T != S.Desk; };
			for (int32 A = 0; A + 1 < D && Lifts < 2 && Lp; ++A)
			{
				bool bRow = false;
				for (int32 Bb = 0; Bb < W && !bRow; ++Bb)
				{
					if (!OpenT(FIntPoint(A, Bb)) || !OpenT(FIntPoint(A + 1, Bb))) continue;
					const float U = (A + 1) * M, V = (Bb + 0.5f) * M;
					if (!PutL(TEXT("Heaven.Svc23.CarLift"), U, V, 0.f)) continue;
					PutL(TEXT("Heaven.Svc23.WorkCar"), U, V, 0.f, 45.f, true);
					++Lifts; bRow = true;
				}
				if (bRow) ++A;
			}
			// (the bench, the vice and the parts bin (946's: the gear shop's own), tool chests, the tyre machine, against the bays' walls)
			FVector2D Bench(-1.f, -1.f), Vice(-1.f, -1.f);
			if (OnWalls(TEXT("Forge"), 1, false, { 0.f, 0.6f, -0.6f }) && LastAt.Num()) Bench = LastAt[0];
			if (OnWalls(TEXT("Anvil"), 1, false, { 0.f, 0.6f, -0.6f }) && LastAt.Num()) Vice = LastAt[0];
			OnWalls(TEXT("QuenchTub"), 1, false, { 0.6f, -0.6f, 0.f });
			OnWalls(TEXT("Heaven.Svc23.ToolChest"), 2, false, { -0.6f, 0.6f });
			OnWalls(TEXT("Heaven.Svc23.TireMachine"), 1, false, { 0.f, 0.6f });
			// (the smith's round: at the vice, at the bench, by his counter)
			const float* RHam = Generator->TownWorkReach.Find(TEXT("Hammer"));
			const FVector Mid = PlanW(RCtr.X, RCtr.Y);
			if (Vice.X >= 0.f) { const FVector Av = PlanW(Vice.X, Vice.Y), Tc = (Mid - Av).GetSafeNormal2D(); Work(TEXT("Hammer"), Av + Tc * (RHam ? *RHam : 85.f), (-Tc).Rotation().Yaw, TEXT("Hammer")); }
			if (Bench.X >= 0.f) { const FVector Bv = PlanW(Bench.X, Bench.Y), Tc = (Mid - Bv).GetSafeNormal2D(); Work(TEXT("Forge"), Bv + Tc * 130.f, (-Tc).Rotation().Yaw, nullptr); }
		}
		else if (Rm.Role == PR23_Parts)
		{
			OnWalls(TEXT("Heaven.StorageShelving23"), 3, false, { 0.f, 0.6f, -0.6f });
			OnWalls(TEXT("Heaven.Svc23.ToolChest"), 1, true, { 0.7f, -0.7f });
			WallBox(TEXT("Crate"), TEXT("crate"), 1, true, { -0.7f, 0.7f });
		}
		else if (RName == TEXT("mechanical room"))
		{
			OnWalls(TEXT("Heaven.Svc23.Compressor"), 1, false, { 0.f, 0.6f });
			OnWalls(TEXT("Heaven.ServerRack23"), 1, false, { -0.6f, 0.6f });
			OnWalls(TEXT("Heaven.Chiller23"), 1, true, { 0.f });
		}
		else if (Rm.Role == PR23_DayRoom)
		{
			// (the break room with its lockers: the kitchen's units and fridge at its far wall, a table, the lockers by the door)
			OnWalls(TEXT("Heaven.Kitchen23"), 1, false, { 0.f });
			OnWalls(TEXT("Heaven.Fridge23"), 1, false, { 0.7f, -0.7f });
			TableChairs(TEXT("Heaven.LunchTable23"), 2);
			WallBox(TEXT("Wardrobe"), TEXT("wardrobe"), 2, true, { -0.6f, 0.6f, 0.f });
		}
		break;
	// ---------------------------------------------------------------- the barracks
	case TK_Barracks:
		if (R == 0 && K == 0)
		{
			// (the entry's CQ desk on the plan's desk tile, a soldier behind it: no service, the soldiers' own)
			const FSvcCounter Ct = EntryCounter(TEXT("Heaven.Reception23"), ERDTownRole::Soldier, 0xFF, TEXT("cq"));
			if (Ct.bOk) if (const FRDPiece* Rp = Pc(TEXT("Heaven.Reception23"))) AddPiece(TEXT("Heaven.Monitor23"), FTransform(FRotator(0.f, Ct.Yaw + 180.f, 0.f), Ct.At + FVector(0, 0, Rp->Size.Z)));
			OnWalls(TEXT("Heaven.Svc23.Vending"), 1, true, { 0.f });
		}
		else if (Rm.Role == PR23_Dorm)
		{
			// (two single beds side by side, heads to the far wall; a desk; two lockers by the door. The town's bed is a double (Heaven.Bed,
			// 908's): the integrated build's rooms of 3 m held one each. The single bed (959 pieces9's Heaven.Svc23.Bed) is recorded among the
			// town's beds as AddPiece records a "Bed"; the double where it is missing)
			const bool bSingle = Pc(TEXT("Heaven.Svc23.Bed")) != nullptr;
			const FName BedNm = bSingle ? FName(TEXT("Heaven.Svc23.Bed")) : FName(TEXT("Bed"));
			int32 Beds = 0;
			for (int32 I = 0; I < Slots.Num() && Beds < 2; ++I)
			{
				const TPair<FIntPoint, int32>& Sl = Slots[I];
				for (const float Off : { -0.9f, 0.9f })
				{
					if (Beds >= 2) break;
					float U, V, Th;
					if (!WallPos(BedNm, Sl.Key, Sl.Value, Off, U, V, Th) || !Kit.Against(BedNm, Sl.Key, Sl.Value, Off, 0.f)) continue;
					Log(BedNm, TEXT("against"), U, V); ++Beds;          // (by the piece laid: the test tells the single from the double)
					if (bSingle && Generator->bTown) { FTownBed Bd; Bd.At = PlanW(U, V); Bd.Yaw = PlanYaw23(B, P, Th); Bd.Bld = BI; TownBeds.Add(Bd); }
				}
			}
			OnWalls(TEXT("Heaven.Desk23"), 1, false, { 0.f, 0.6f, -0.6f });
			WallBox(TEXT("Wardrobe"), TEXT("wardrobe"), 2, true, { -0.6f, 0.6f, 0.f });
		}
		else if (Rm.Role == PR23_Latrine)
		{
			OnWalls(TEXT("Heaven.Toilet23"), 3, false, { -0.6f, 0.f, 0.6f });
			OnWalls(TEXT("Heaven.Sink23"), 2, true, { -0.6f, 0.6f, 0.f });
			OnWalls(TEXT("Heaven.TowelDispenser23"), 1, true, { 0.9f });
		}
		else if (Rm.Role == PR23_Showers)
		{
			OnWalls(TEXT("Heaven.Svc23.Shower"), 3, false, { -0.6f, 0.f, 0.6f });
			OnWalls(TEXT("Heaven.Bin23"), 1, true, { 0.9f });
		}
		else if (Rm.Role == PR23_DayRoom)
		{
			// (no pack has a pool table: sofas, a table with chairs, the vending machine)
			OnWalls(TEXT("Heaven.SofaBig23"), 1, false, { 0.f });
			TableChairs(TEXT("Heaven.LunchTable23"), 4);
			OnWalls(TEXT("Heaven.Svc23.Vending"), 1, true, { 0.7f, -0.7f });
			OnWalls(TEXT("Heaven.SofaSmall23"), 1, true, { 0.f });
			// (the two soldiers not at the CQ desk: in the day room, on its free floor (posted at the building's middle they stood in the one-tile
			// corridor: round e23's walks to rooms 108 and 112 stopped against them 5 and 8 m short))
			if (K == 0)
			{
				int32 Nth = 1;
				for (const FIntPoint& T : Tiles)
				{
					if (Nth > 2) break;
					if (T == DoorT) continue;
					for (const FVector2D& Of : { FVector2D(0.f, 0.f), FVector2D(80.f, 80.f), FVector2D(-80.f, -80.f), FVector2D(80.f, -80.f), FVector2D(-80.f, 80.f) })
					{
						const FVector2D Q = TileC(T) + Of;
						const FBox2D Bx(Q - FVector2D(45.f), Q + FVector2D(45.f));
						if (!Kit.Inside(Bx, Wd) || Kit.Used.ContainsByPredicate([&](const FBox2D& Ub) { return Ub.Intersect(Bx); })) continue;
						if (PostAt(ERDTownRole::Soldier, Nth, PlanW(Q.X, Q.Y), PlanYaw23(B, P, 0.f))) { Kit.Used.Add(Bx); Log(TEXT("Soldier"), TEXT("post"), Q.X, Q.Y); }
						++Nth; break;
					}
				}
			}
		}
		else if (Rm.Role == PR23_Laundry)
		{
			OnWalls(TEXT("Heaven.Svc23.Dryer"), 4, false, { -0.55f, 0.55f });
			OnWalls(TEXT("Heaven.LunchTable23"), 1, true, { 0.f });
		}
		break;
	default: break;
	}
}
