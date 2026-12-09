// The user's list of 2026-12-05 (docs/improvements24.txt, its plan docs/improvements24_plan.md), PR 5: Heaven's buildings.
//   - "a panel is going through the player": FurnishPlan23 laid a ceiling panel on every other tile of each room, the core's shaft among them, at
//     every storey; the lift's car rose through one at each floor. No panel over a core now (rd.HvLift24: RDList23f.cpp, the market's hall in
//     RDHeaven21.cpp).
//   - "office workers appear with sleeping bags": an office's, a skyscraper's and the research facility's workers slept where they worked (a bed
//     made in the office, else a bedroll at their desks). They go home at night as the list of 2026-12-03b's keepers do (rd.OfficeHome24:
//     RDList23k.cpp's kinds): an apartment's, a house's or the hotel's bed, their offices empty at night; the barracks' soldiers keep their bunks.
//   - "in some of the towers, the player cannot leave the elevator": the tower level's reception desk stood at the lift lobby's north end over
//     lift A's door row when wide, checked against no door, and its planter on the cell the break room's doorway opens onto. Every lift's landing
//     and the cells before its doors (2 m out of the core's face across both door rows) are kept on every floor (rd.TowerLift24): a colliding
//     piece reaching into them is refused (TowerPiece24, each refusal recorded), and the desk is laid at the nearest place that keeps off them.
//   - "the racks are facing the wrong way": the city's datacentre laid two racks a tile facing the tile's middle (a 70 cm gap no one walks), their
//     backs to the kept ways. Every other row of free tiles is an aisle now and a rack tile's racks stand back to back, each front to the aisle it
//     borders (rd.Racks24, RDList23f.cpp); one of 966's machines each by a hash (Heaven.ServerRack24_<n> / Tower.ServerRack24_<n>: the rack's mesh
//     in a blinking material, its units' lights on and off at rates and phases of their own (the material's time and per-instance random, no
//     tick)). rd.RackFront24 1 turns every rack about, should the pictures find the lit face at the mesh's back.
//   - "no way to get from the datacenter floor to the stairs": the core's strips were the two stair strips from the back wall and the lift's in
//     front; on an even storey the landings (the stair strips' tile 0) touched only the shaft's glass, the opening's rails and the flight: no
//     even storey's floor reached its stair (the datacentre falls on any storey). With rd.DcStairs24 the lift's strip stands at the back and the
//     stair strips before it: the second strip's tile 0 opens onto the row before the core (kept now from its tile 0), tile 3 onto it and the
//     lift's strip (FRDCore20::Strip24, RDHeaven20.cpp). CheckCoreReach24 walks each storey's plan from its floor to its landings and logs any
//     not reached (RDCOREREACH24).
#include "RD/RDSection.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDTown.h"
#include "HAL/IConsoleManager.h"
#include "RD/RDPlanBuilder23.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList24e, Log, All);

static TAutoConsoleVariable<int32> CVarRDHvLift24(TEXT("rd.HvLift24"), 1,
	TEXT("The list of 2026-12-05, PR 5: no ceiling panel over a Heaven building's stair and lift core (1), or one on every other tile as before (0); read as a town is built"));
static TAutoConsoleVariable<int32> CVarRDOfficeHome24(TEXT("rd.OfficeHome24"), 1,
	TEXT("The list of 2026-12-05, PR 5: Heaven's office, skyscraper and research workers sleep in a home's or the hotel's bed (1), or at their desks as before (0); read as the town's people are given beds"));
static TAutoConsoleVariable<int32> CVarRDTowerLift24(TEXT("rd.TowerLift24"), 1,
	TEXT("The list of 2026-12-05, PR 5: the tower level's lift landings and the cells before their doors kept clear of furniture (1), or as before (0); read as a tower is built"));
static TAutoConsoleVariable<int32> CVarRDRacks24(TEXT("rd.Racks24"), 1,
	TEXT("The list of 2026-12-05, PR 5: the datacentres' racks in rows facing the aisles, 966's machines by a hash (1), or two a tile facing its middle as before (0); read as a town or tower is built"));
static TAutoConsoleVariable<int32> CVarRDRackFront24(TEXT("rd.RackFront24"), 0,
	TEXT("The list of 2026-12-05, PR 5: 0 the racks' fronts their pieces' +X (948's table: the mesh's +Y), 1 turned about (should the lit face be found at the back)"));
static TAutoConsoleVariable<int32> CVarRDDcStairs24(TEXT("rd.DcStairs24"), 1,
	TEXT("The list of 2026-12-05, PR 5: Heaven's cores with the lift's strip at the back, every storey's floor reaching its stair (1), or the lift in front as before (0, the even storeys' landings shut off); read as a town is built"));

bool RDHvLift24On() { return CVarRDHvLift24.GetValueOnGameThread() != 0; }
bool RDOfficeHome24On() { return CVarRDOfficeHome24.GetValueOnGameThread() != 0; }
bool RDTowerLift24On() { return CVarRDTowerLift24.GetValueOnGameThread() != 0; }
bool RDRacks24On() { return CVarRDRacks24.GetValueOnGameThread() != 0; }
bool RDRackFlip24() { return CVarRDRackFront24.GetValueOnGameThread() != 0; }
bool RDDcStairs24On() { return CVarRDDcStairs24.GetValueOnGameThread() != 0; }

static const int32 RDL24eRackKinds = 8;

// ================================================================================================ the racks' machines
FName ARDSection::RackPiece24(uint32 H) const
{
	// (the list of 2026-12-07, PR 7: racks25.py's designs first under rd.Racks25 (RDList25k.cpp))
	extern FName RDRackPick25(const TCHAR* Prefix, uint32 H, TFunctionRef<bool(FName)> Has);
	const FName R25 = RDRackPick25(TEXT("Heaven.ServerRack25_"), H, [this](FName Nm) { const FRDPiece* P = Pc(Nm); return P && P->Mesh; });
	if (!R25.IsNone()) return R25;
	TArray<FName, TInlineAllocator<RDL24eRackKinds>> Have;
	for (int32 I = 0; I < RDL24eRackKinds; ++I)
	{
		const FName Nm(*FString::Printf(TEXT("Heaven.ServerRack24_%d"), I));
		if (const FRDPiece* P = Pc(Nm); P && P->Mesh) Have.Add(Nm);
	}
	return Have.Num() ? Have[H % (uint32)Have.Num()] : FName(TEXT("Heaven.ServerRack23"));
}

FName ARDDungeonGenerator::TowerRackPiece24(uint32 H) const
{
	extern FName RDRackPick25(const TCHAR* Prefix, uint32 H, TFunctionRef<bool(FName)> Has);
	const FName R25 = RDRackPick25(TEXT("Tower.ServerRack25_"), H, [this](FName Nm) { const FRDPiece* P = TowerPieces24.Find(Nm); return P && P->Mesh; });
	if (!R25.IsNone()) return R25;
	TArray<FName, TInlineAllocator<RDL24eRackKinds>> Have;
	for (int32 I = 0; I < RDL24eRackKinds; ++I)
	{
		const FName Nm(*FString::Printf(TEXT("Tower.ServerRack24_%d"), I));
		if (const FRDPiece* P = TowerPieces24.Find(Nm); P && P->Mesh) Have.Add(Nm);
	}
	return Have.Num() ? Have[H % (uint32)Have.Num()] : FName(TEXT("Tower.ServerRack"));
}

// ================================================================================================ the tower's lifts kept clear
/** the cells kept before the lifts' doors: from the core's east face (the lifts' doors, BuildTower24's lifts) 2 m out, across both door rows
 *  (C0 + 1 the express's, C0 + 2 lift A's); the cells' edges as TowerCell24 lays them (cell I's middle at (I + 0.5) C - W / 2) */
static FBox2D RDL24eTowerKeep(int32 N, float C, float Depth)
{
	const int32 C0 = N / 2 - 2, C1 = N / 2 + 1;
	const float W = N * C;
	auto Edge = [&](float I) { return (I + 1.f) * C - W * 0.5f; };          // (TowerCell24(I + 0.5)'s coordinate)
	const float X0 = Edge((float)C1);
	return FBox2D(FVector2D(X0 - 5.f, Edge((float)C0)), FVector2D(X0 + Depth, Edge((float)(C0 + 2))));
}

bool ARDDungeonGenerator::TowerLiftKept24(FName Name, const FVector& At, float Yaw, float Sxy) const
{
	if (!RDTowerLift24On()) return false;
	const FRDPiece* P = TowerPieces24.Find(Name);
	if (!P) return false;
	const FBox2D Keep = RDL24eTowerKeep(TowerCells24, TowerCellSize24, TowerKeepDepth24);
	const FVector Fw = FRotator(0.f, Yaw, 0.f).Vector();
	const FVector2D H(FMath::Abs(Fw.X) * P->Size.X + FMath::Abs(Fw.Y) * P->Size.Y, FMath::Abs(Fw.Y) * P->Size.X + FMath::Abs(Fw.X) * P->Size.Y);
	const FVector2D Half = H * (0.5f * Sxy) - FVector2D(2.f);
	const FBox2D Foot(FVector2D(At.X, At.Y) - Half, FVector2D(At.X, At.Y) + Half);
	return Foot.Intersect(Keep);
}

TArray<FString> ARDDungeonGenerator::GetTowerKeep24() const
{
	TArray<FString> Out;
	int32 Refused = 0;
	for (const FString& L : TowerKeep24) if (L.StartsWith(TEXT("refused24|"))) ++Refused;
	Out.Add(FString::Printf(TEXT("keep24|%d|%d"), RDTowerLift24On() ? 1 : 0, Refused));
	const FBox2D K = RDL24eTowerKeep(TowerCells24, TowerCellSize24, TowerKeepDepth24);
	Out.Add(FString::Printf(TEXT("box24|%.0f|%.0f|%.0f|%.0f"), K.Min.X, K.Min.Y, K.Max.X, K.Max.Y));
	Out.Append(TowerKeep24);
	Out.Append(TowerRacks24);
	return Out;
}

// ================================================================================================ every storey's floor to its stair
void ARDSection::CheckCoreReach24(int32 BI)
{
	const FCore20* C = Cores20.Find(BI);
	if (!C || !TownBlds.IsValidIndex(BI) || !Generator) return;
	if (C->bSpiral25) { CheckSpiralReach25(BI); return; }          // (the list of 2026-12-07, PR 9: the hotel's spiral core, RDList25g.cpp)
	const FTownBld& B = TownBlds[BI];
	const float M = Generator->TileSize;
	const int32 Nx = B.DoorSide < 2 ? B.Max.X - B.Min.X : B.Max.Y - B.Min.Y;
	const int32 Ny = B.DoorSide < 2 ? B.Max.Y - B.Min.Y : B.Max.X - B.Min.X;
	const float Hx = Nx * M * 0.5f, Hy = Ny * M * 0.5f;
	const FRDBldPlan23* Pp = Plans23.Find(BI);
	auto CoreT = [&](float A, float T) { return WorldToLocal(CorePoint20(*C, A, T, 0.f)); };
	// (the core's tiles by their place: a from the back wall (0 to 2), b from its corner (0 to 3))
	TMap<FIntPoint, FIntPoint> CoreAt;
	for (int32 A = 0; A < 3; ++A) for (int32 T = 0; T < 4; ++T) CoreAt.Add(CoreT((float)A, (float)T), FIntPoint(A, T));
	const int32 Ls = FMath::RoundToInt(C->Strip24(2.f)), S0 = FMath::RoundToInt(C->Strip24(0.f));
	const FIntPoint WayL = CoreT(3.f, 2.f);
	int32 Bad = 0;
	for (int32 K = 0; K < B.Storeys; ++K)
	{
		// ---- the storey's walkable tiles: its open room's (a plan's) or every tile of the footprint (no plan), less the core; the core's floor tiles
		TSet<FIntPoint> Walk, Floor;
		const FRDPlanStorey23* St = Pp && Pp->Storeys.IsValidIndex(K) ? &Pp->Storeys[K] : nullptr;
		bool bData = false;
		if (St)
		{
			for (const FRDPlanRoom23& Rm : St->Rooms) if (Rm.Role == PR23_Data) bData = true;
			for (int32 A = 0; A < Pp->D; ++A)
				for (int32 Bb = 0; Bb < Pp->W; ++Bb)
				{
					if (!St->Grid.IsValidIndex(A * Pp->W + Bb) || St->Grid[A * Pp->W + Bb] != 0 || FIntPoint(A, Bb) == St->Desk) continue;
					const FIntPoint L = PlanTile23(B, *Pp, A, Bb);
					if (!CoreAt.Contains(L)) { Walk.Add(L); Floor.Add(L); }
				}
		}
		else
			for (int32 I = 0; I < Nx; ++I)
				for (int32 J = 0; J < Ny; ++J)
				{
					const FIntPoint L = WorldToLocal(TownBldPoint(B, (I + 0.5f) * M - Hx, (J + 0.5f) * M - Hy, 0.f));
					if (!CoreAt.Contains(L)) { Walk.Add(L); Floor.Add(L); }
				}
		for (const TPair<FIntPoint, FIntPoint>& Kv : CoreAt)
		{
			const int32 A = Kv.Value.X, T = Kv.Value.Y;
			bool bW;
			if (A == Ls) bW = T > 0;          // (the shaft at tile 0, the lift's strip's floor beyond it)
			else
			{
				// (a stair strip: its middle two tiles the flight going up from this storey or the opening the one below comes up through)
				const int32 S = A == S0 ? 0 : 1;
				const bool bMid = T == 1 || T == 2;
				const bool bFlight = S == K % 2;
				const bool bOpening = K >= 1 && S == (K - 1) % 2;
				bW = !(bMid && (bFlight || bOpening));
			}
			if (bW) Walk.Add(Kv.Key);
		}
		// ---- reached from the floor (every tile of it at once), and the way from the row before the core (its tile 2) for the walk
		auto Bfs = [&](const TArray<FIntPoint>& Seeds, TMap<FIntPoint, FIntPoint>& Prev)
		{
			TArray<FIntPoint> Q;
			for (const FIntPoint& Sd : Seeds) if (Walk.Contains(Sd) && !Prev.Contains(Sd)) { Prev.Add(Sd, Sd); Q.Add(Sd); }
			static const FIntPoint D4[4] = { FIntPoint(-1, 0), FIntPoint(1, 0), FIntPoint(0, -1), FIntPoint(0, 1) };
			for (int32 H = 0; H < Q.Num(); ++H)
				for (const FIntPoint& D : D4)
				{
					const FIntPoint Nb = Q[H] + D;
					if (!Walk.Contains(Nb) || Prev.Contains(Nb)) continue;
					Prev.Add(Nb, Q[H]); Q.Add(Nb);
				}
		};
		TMap<FIntPoint, FIntPoint> All, FromWay;
		Bfs(Floor.Array(), All);
		Bfs({ WayL }, FromWay);
		const float Zw = GetActorLocation().Z + 4.f + 300.f * K;
		auto Land = [&](const TCHAR* What, int32 S, int32 T)
		{
			const float A = C->Strip24((float)S);
			const FIntPoint L = CoreT(A, (float)T);
			const bool bOk = All.Contains(L);
			const FVector W = TileWorld(L, 4.f + 300.f * K);
			Storeys20.Add(FString::Printf(TEXT("reach24|%d|%s|%d|%d|%d|%s|%d|%d|%d|%.0f|%.0f|%.0f"), BI, *RDTownKindName(B.Kind), K, B.Storeys, bData ? 1 : 0, What, bOk ? 1 : 0,
				FMath::RoundToInt(A), T, W.X, W.Y, Zw));
			if (!bOk)
			{
				++Bad;
				UE_LOG(LogRDList24e, Warning, TEXT("RDCOREREACH24 building %d (%s%s) storey %d of %d: its stair's %s landing (strip at %d, tile %d) is not reached from its floor"),
					BI, *RDTownKindName(B.Kind), bData ? TEXT(", datacentre") : TEXT(""), K, B.Storeys, What, FMath::RoundToInt(A), T);
			}
			// (the way to it from the row before the core, tile by tile, for the test's walk)
			if (FromWay.Contains(L))
			{
				TArray<FIntPoint> Way;
				FIntPoint Q = L;
				for (int32 Guard = 0; Guard < 400; ++Guard)
				{
					Way.Insert(Q, 0);
					const FIntPoint Pq = FromWay[Q];
					if (Pq == Q) break;
					Q = Pq;
				}
				for (int32 I = 0; I < Way.Num(); ++I)
				{
					const FVector P = TileWorld(Way[I], 0.f);
					Storeys20.Add(FString::Printf(TEXT("reachpt24|%d|%d|%s|%d|%.0f|%.0f|%.0f"), BI, K, What, I, P.X, P.Y, Zw));
				}
			}
		};
		if (K >= 1) { const int32 S = (K - 1) % 2; Land(TEXT("arrival"), S, S == 0 ? 3 : 0); }
		{ const int32 S = K % 2; Land(TEXT("foot"), S, S == 0 ? 0 : 3); }
	}
	if (Bad == 0) UE_LOG(LogRDList24e, Verbose, TEXT("RDCOREREACH24 building %d (%s): every storey's landings reached (%d storeys, lift at the %s)"), BI, *RDTownKindName(B.Kind), B.Storeys, C->bBack24 ? TEXT("back") : TEXT("front"));
}
