// The list of 2026-12-03 (the second) (docs/improvements23_plan.md), PR 6's plan builder (moved here from RDList23f.cpp unchanged, so that
// the fitters of PRs 8 and 9 in their own files (RDList23g.cpp, ...) build their plans with it).
#pragma once

#include "CoreMinimal.h"
#include "RD/RDSection.h"

static const FIntPoint RDP23Dir4[4] = { FIntPoint(-1, 0), FIntPoint(1, 0), FIntPoint(0, -1), FIntPoint(0, 1) };
/** the list of 2026-12-05, PR 5 (RDList24e.cpp): the lift's strip at the core's back (rd.DcStairs24), its stair's even landings opening onto the
 *  row before the core at its tile 0: that tile kept as the core's way too */
extern bool RDDcStairs24On();

/** a storey's plan laid on a footprint of D x W tiles (see FRDPlanRoom23 for its coordinates) */
struct FRDPlanBuilder23
{
	int32 D = 0, W = 0, DoorB = 0;
	bool bCore = false, bEntry = false;
	/** the row before the core kept from its tile 0 (PR 5 of 2026-12-05), else from its tile 1 as before */
	bool bWay0 = RDDcStairs24On();
	/** the list of 2026-12-07, PR 9: the core's size in tiles (a 0 to CoreA - 1, b 0 to CoreB - 1; its way in the row a = CoreA): 3 x 4, the hotel's
	 *  spiral core 2 x 2 */
	int32 CoreA = 3, CoreB = 4;
	/** a tile of the open room held for a fixture (the reception desk): no room takes it, no way goes through it */
	FIntPoint Desk = FIntPoint(-1, -1);
	TArray<int32> G;
	TArray<FRDPlanRoom23> Rooms;

	void Reset(const TCHAR* OpenName, uint8 OpenRole)
	{
		G.Init(0, D * W); Rooms.Reset();
		FRDPlanRoom23 O; O.Name = OpenName; O.Role = OpenRole; O.A1 = D; O.B1 = W;
		Rooms.Add(O);
	}
	bool In(int32 A, int32 B) const { return A >= 0 && B >= 0 && A < D && B < W; }
	int32 Get(int32 A, int32 B) const { return In(A, B) ? G[A * W + B] : -1; }
	bool IsCore(int32 A, int32 B) const { return bCore && A >= 0 && A < CoreA && B >= 0 && B < CoreB; }
	bool IsWay(int32 A, int32 B) const { return bCore && A == CoreA && B >= (bWay0 ? 0 : 1) && B < CoreB; }
	bool Reserved(int32 A, int32 B) const { return IsCore(A, B) || IsWay(A, B) || (bEntry && B == DoorB && A >= D - 2) || FIntPoint(A, B) == Desk; }
	bool Walk(int32 A, int32 B) const { return Get(A, B) == 0 && !IsCore(A, B) && FIntPoint(A, B) != Desk; }
	bool Has(uint8 Role) const { for (const FRDPlanRoom23& R : Rooms) if (R.Role == Role) return true; return false; }
	/** a room on the free tiles of [A0, A1) x [B0, B1), 2 x 2 or more; its index, -1 refused */
	int32 Add(const FString& Name, uint8 Role, int32 A0, int32 A1, int32 B0, int32 B1, int32 Via = 0)
	{
		if (A0 < 0 || B0 < 0 || A1 > D || B1 > W || A1 - A0 < 2 || B1 - B0 < 2) return -1;
		for (int32 A = A0; A < A1; ++A) for (int32 B = B0; B < B1; ++B) if (Get(A, B) != 0 || Reserved(A, B)) return -1;
		FRDPlanRoom23 R; R.Name = Name; R.Role = Role; R.A0 = A0; R.A1 = A1; R.B0 = B0; R.B1 = B1; R.Via = Via;
		const int32 I = Rooms.Add(R);
		for (int32 A = A0; A < A1; ++A) for (int32 B = B0; B < B1; ++B) G[A * W + B] = I;
		return I;
	}
	/** the walkable open tiles reached from the door (or the core's way in, or any), their step count and the tile they came from */
	void Reach(TArray<int32>& Dist, TArray<int32>& Prev) const
	{
		Dist.Init(-1, D * W); Prev.Init(-1, D * W);
		TArray<FIntPoint> Q;
		auto Seed = [&](int32 A, int32 B) { if (Walk(A, B) && Dist[A * W + B] < 0) { Dist[A * W + B] = 0; Q.Add(FIntPoint(A, B)); } };
		if (bEntry) Seed(D - 1, DoorB);
		else if (bCore) for (int32 B = bWay0 ? 0 : 1; B < CoreB; ++B) Seed(CoreA, B);
		if (Q.Num() == 0) for (int32 I = 0; I < D * W && Q.Num() == 0; ++I) Seed(I / W, I % W);
		for (int32 H = 0; H < Q.Num(); ++H)
			for (int32 K = 0; K < 4; ++K)
			{
				const FIntPoint N = Q[H] + RDP23Dir4[K];
				if (!Walk(N.X, N.Y) || Dist[N.X * W + N.Y] >= 0) continue;
				Dist[N.X * W + N.Y] = Dist[Q[H].X * W + Q[H].Y] + 1; Prev[N.X * W + N.Y] = Q[H].X * W + Q[H].Y; Q.Add(N);
			}
	}
	/** the plan holds: the open room one walkable piece reached from its way in, every room a doorway (two on one side for a split room),
	 *  the doorways and the ways to them kept */
	bool Valid(FRDPlanStorey23& Out)
	{
		TArray<int32> Dist, Prev;
		// (PR 5 of 2026-12-05: a fixture's tile on the row before the core would shut an even storey's landing in)
		if (bCore && bWay0 && Desk == FIntPoint(CoreA, 0)) return false;
		Reach(Dist, Prev);
		for (int32 I = 0; I < D * W; ++I) if (Walk(I / W, I % W) && Dist[I] < 0) return false;
		TArray<FRDPlanDoor23> Doors;
		for (int32 R = 1; R < Rooms.Num(); ++R)
		{
			FRDPlanRoom23& Rm = Rooms[R];
			// (its candidate doorways: a tile of it beside a walkable open tile that is reached (or a tile of the room it opens off), by side)
			TArray<TPair<FIntPoint, FIntPoint>> Side[4];
			for (int32 A = Rm.A0; A < Rm.A1; ++A)
				for (int32 B = Rm.B0; B < Rm.B1; ++B)
					for (int32 K = 0; K < 4; ++K)
					{
						const FIntPoint U(A + RDP23Dir4[K].X, B + RDP23Dir4[K].Y);
						const bool bOk = Rm.Via == 0 ? (Walk(U.X, U.Y) && Dist[U.X * W + U.Y] >= 0) : Get(U.X, U.Y) == Rm.Via;
						if (bOk) Side[K].Add(TPair<FIntPoint, FIntPoint>(FIntPoint(A, B), U));
					}
			int32 Best = -1;
			for (int32 K = 0; K < 4; ++K) if (Side[K].Num() > 0 && (Best < 0 || Side[K].Num() > Side[Best].Num())) Best = K;
			if (Best < 0) return false;
			TArray<TPair<FIntPoint, FIntPoint>>& Cs = Side[Best];
			Cs.Sort([](const TPair<FIntPoint, FIntPoint>& X, const TPair<FIntPoint, FIntPoint>& Y) { return X.Key.X != Y.Key.X ? X.Key.X < Y.Key.X : X.Key.Y < Y.Key.Y; });
			// (the restrooms: a room of two tiles along its doorways' side with both of them open to it takes a doorway each and a partition
			// between them)
			const bool bAlongB = Best < 2;
			const int32 Along = bAlongB ? Rm.B1 - Rm.B0 : Rm.A1 - Rm.A0;
			Rm.bSplit = Rm.Role == PR23_Restrooms && Along == 2 && Cs.Num() == 2;
			if (Rm.bSplit) for (const TPair<FIntPoint, FIntPoint>& C : Cs) { FRDPlanDoor23 Dr; Dr.Ra = R; Dr.Rb = Rm.Via; Dr.Ta = C.Key; Dr.Tb = C.Value; Doors.Add(Dr); }
			else
			{
				const TPair<FIntPoint, FIntPoint>& C = Cs[(Cs.Num() - 1) / 2];
				FRDPlanDoor23 Dr; Dr.Ra = R; Dr.Rb = Rm.Via; Dr.Ta = C.Key; Dr.Tb = C.Value; Doors.Add(Dr);
			}
		}
		// (kept clear: each doorway's two tiles, the way in, the core and its way, and the open room's shortest ways from its way in to every
		// doorway onto it and to the core)
		TSet<FIntPoint> Keep;
		auto KeepWay = [&](const FIntPoint& T)
		{
			if (!In(T.X, T.Y)) return;
			for (int32 I = T.X * W + T.Y, N = 0; I >= 0 && N < D * W; I = Prev[I], ++N) Keep.Add(FIntPoint(I / W, I % W));
		};
		for (const FRDPlanDoor23& Dr : Doors) { Keep.Add(Dr.Ta); Keep.Add(Dr.Tb); if (Dr.Rb == 0) KeepWay(Dr.Tb); }
		if (bEntry) { Keep.Add(FIntPoint(D - 1, DoorB)); Keep.Add(FIntPoint(D - 2, DoorB)); }
		if (bCore) { for (int32 A = 0; A <= CoreA; ++A) for (int32 B = 0; B < CoreB; ++B) if (IsCore(A, B) || IsWay(A, B)) Keep.Add(FIntPoint(A, B)); KeepWay(FIntPoint(CoreA, CoreB / 2)); }
		Out.Rooms = Rooms; Out.Doors = Doors; Out.Keep = Keep; Out.Grid = G; Out.Desk = Desk;
		return true;
	}
};
