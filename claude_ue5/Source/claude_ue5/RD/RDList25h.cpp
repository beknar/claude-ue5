// The user's list of 2026-12-07 (docs/improvements25.txt; the plan docs/improvements25_plan.md), PR 10: the cities' wanderers (see RDList25h.h).
//   "in the cities, there should be 20-30 wanderers walking up and down the main streets that go north, south, east and west. 20-30
//   wanderers going to the north wall and then back to the town square where they disappear when out of sight of the player. 0-30 ... south
//   ... west ... east ... this is so the rest of the town doesn't feel empty. these wanderers should fade away one by one when night comes."
//   - Who: members of the square's crowd (ARDCrowd24) of their own kind (RDWanderKind25): the crowd's looks by city (Heaven's modern bodies
//     in Heaven), bodies and parts from PR 3's pool, PR 2's budgeted bodies, the crowd's bands (near full rate, middle slower, far frozen;
//     never the crowd's instanced copies: those are the square's own), its shadows for the nearest few, its capsules near her, its fade.
//     They are stepped every frame by the generator's town tick (WanderStep25): the crowd's own step comes at the significance manager's
//     interval for the square, and the wanderers walk the whole town.
//   - Where: the main streets out of the square, north (+X), south, east and west: for each way the search over the town's cobbled streets
//     (Heaven: its pavements, off the asphalt) from the square to the farthest street tile that way (a cone of 40 degrees or so), near the wall
//     or the gate, kept to the street's middle (ARDSection::WanderWays25). Lanes are the middle moved aside, every point and every straight
//     step between them tested by one rule (ARDSection::WanderWhy25: the open ground's street tiles, off footprints, stands, spots, posts,
//     places of work and doorways; the square's ground the crowd's own rule): the search and the smoothing never disagree. Out on a lane, back
//     on its mirror (keeping to the right), to a place in the square near the street's mouth.
//   - How many: the main road's two ways (the gate's and the way opposite) 20 to 30 each, the others 0 to 30, drawn from the town's seed;
//     scaled by the Crowd line (the crowd's Low / Medium / High against Medium) and by the hour as the crowd is (none 21:00 to 6:30, rising
//     6:30 to 8:30, falling 19:00 to 21:00).
//   - Out of her sight: a wanderer appears (at a place in the square near its street, or along its lane) and disappears (at its place in the
//     square, back from its walk) only where she cannot see it: outside her view's cone (the picture's width and 12 degrees), or every line
//     from the camera to its head, middle and feet blocked by the world's static things. One that comes back where she can see it walks on,
//     out along its street again.
//   - At night: from 19:00 the number falls and they go one at a time (rd.WanderStep25 s apart, 0.35 s while more than ten too many): one
//     out of her sight first, gone at once; only when none is, at dusk and at night, the farthest she can see fades where it stands (one
//     fading at a time). In the morning they come back one at a time.
//   - Switches: rd.Wander25 0 (or -RDWander=0) none; rd.WanderStep25 the seconds between one coming or going and the next.
#include "RD/RDList25h.h"
#include "RD/RDCrowd24.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDTown.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/ScopeExit.h"
#include "Algo/Reverse.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList25h, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDWander25(TEXT("rd.Wander25"), 1, TEXT("Wanderers on every city's main streets, out to the wall and back to the square (1), or none (0)"));
	TAutoConsoleVariable<float> CVarRDWanderStep25(TEXT("rd.WanderStep25"), 1.f, TEXT("Seconds between one wanderer coming or going and the next (by day; at dusk they fade one at a time)"));
	/** a building's door side (0 -X, 1 +X, 2 -Y, 3 +Y), as the town's plan */
	const FIntPoint RDL25hDoor4[4] = { FIntPoint(-1, 0), FIntPoint(1, 0), FIntPoint(0, -1), FIntPoint(0, 1) };
	/** the wanderers' ways out of the square: north (+X), south, east (+Y), west */
	const FIntPoint RDL25hWays[4] = { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) };
	const TCHAR* RDL25hNames[4] = { TEXT("north"), TEXT("south"), TEXT("east"), TEXT("west") };
	/** the one radius of the street's ground test: the lanes' points, the smoothing's steps, a body's room */
	constexpr float RDL25hR = 30.f;
	constexpr float RDL25hFade = 1.5f;
	/** a body's height for the sight test (cm, at its look's scale 1) */
	constexpr float RDL25hBody = 175.f;
	constexpr int32 RDL25hLog = 4000;
	/** a wanderer goes only once out of her sight this long without a break, watched every frame (R25c: one that walked out of view
	    behind an edge was taken at once, on screen 0.2 s before) */
	constexpr float RDL25hUnseenHold = 1.f;
	constexpr int32 RDL25hUnseenWatch = 32;
	/** whether a wanderer may go now: out of sight (bSeen false) and so for RDL25hUnseenHold; its watch started on the first ask */
	bool RDL25hMayGo(FRDCrowdMember24& M, bool bSeen, float Now)
	{
		if (bSeen) { M.Unseen25 = -1.f; return false; }
		if (M.Unseen25 < 0.f) { M.Unseen25 = Now; return false; }
		return Now - M.Unseen25 >= RDL25hUnseenHold;
	}

	float RDL25hHour(float Hour) { return FMath::Fmod(FMath::Fmod(Hour, 24.f) + 24.f, 24.f); }
	/** the share of the day's number at an hour: the crowd's own curve (RDList24f.cpp's CrowdWant24) */
	float RDL25hDay(float Hour)
	{
		const float H = RDL25hHour(Hour);
		if (H < 6.5f || H >= 21.f) return 0.f;
		if (H < 8.5f) return (H - 6.5f) / 2.f;
		if (H < 19.f) return 1.f;
		return (21.f - H) / 2.f;
	}
	/** dusk and night: a wanderer she can see may fade where it stands */
	bool RDL25hNight(float Hour) { const float H = RDL25hHour(Hour); return H >= 19.f || H < 6.5f; }
	float RDL25hYaw(const FVector& D) { return FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)); }
	float RDL25hLen(const TArray<FVector>& P) { float L = 0.f; for (int32 I = 1; I < P.Num(); ++I) L += FVector::Dist2D(P[I - 1], P[I]); return L; }
}

uint64 FRDWanderSys25::Cycles = 0;
uint32 FRDWanderSys25::Calls = 0;

bool RDWanderOn25()
{
	static bool bRead = false;
	if (!bRead)
	{
		bRead = true;
		int32 V = 1;
		if (FParse::Value(FCommandLine::Get(), TEXT("RDWander="), V)) CVarRDWander25.AsVariable()->Set(V, ECVF_SetByCommandline);
	}
	return CVarRDWander25.GetValueOnGameThread() != 0;
}

int32 RDWanderCap25(const ARDDungeonGenerator* G)
{
	// (four streets of 30 at most, at High's share of Medium)
	const FIntVector C = G ? G->CrowdCounts24 : FIntVector(40, 60, 80);
	const float Hi = (float)FMath::Max(C.Z, 1) / (float)FMath::Max(C.Y, 1);
	return FMath::CeilToInt(120.f * FMath::Max(Hi, 1.f));
}

// ================================================================================================ the streets' ground (the town's section)
uint32 ARDSection::WanderKey25() const
{
	return HashCombine(HashCombine((uint32)TownFeet.Num() + 7u, (uint32)TownSpots.Num()),
		HashCombine((uint32)TownPosts.Num(), HashCombine((uint32)TownWorks.Num(), HashCombine((uint32)TownBlds.Num(), (uint32)N))));
}

void ARDSection::WanderCache25() const
{
	const uint32 Key = WanderKey25();
	if (WanderGridKey25 == Key && WanderGrid25.Num() == N * N) return;
	WanderGridKey25 = Key;
	WanderGrid25.Reset();
	WanderGrid25.SetNum(N * N);
	const float M = Generator ? Generator->TileSize : 300.f;
	const FVector L = GetActorLocation();
	// (each thing listed in every tile within its reach and a margin for the radius asked: a point's test reads its own tile's few)
	auto Add = [&](const FVector2D& C, float Reach, int32 Ref)
	{
		const int32 X0 = FMath::Max(FMath::FloorToInt((C.X - Reach - L.X) / M), 0), X1 = FMath::Min(FMath::FloorToInt((C.X + Reach - L.X) / M), N - 1);
		const int32 Y0 = FMath::Max(FMath::FloorToInt((C.Y - Reach - L.Y) / M), 0), Y1 = FMath::Min(FMath::FloorToInt((C.Y + Reach - L.Y) / M), N - 1);
		for (int32 X = X0; X <= X1; ++X) for (int32 Y = Y0; Y <= Y1; ++Y) WanderGrid25[Y * N + X].Add(Ref);
	};
	constexpr float Pad = 80.f;
	for (int32 I = 0; I < TownFeet.Num(); ++I) Add(TownFeet[I].C, TownFeet[I].H.Size() + Pad, (0 << 24) | I);
	for (int32 I = 0; I < TownSpots.Num(); ++I)
	{
		const FTownSpot& Sp = TownSpots[I];
		const float Reach = Sp.Kind == TS_Stall ? 520.f : Sp.Kind == TS_Fountain ? 420.f : Sp.Kind == TS_Well ? 150.f : Sp.Kind == TS_Circle || Sp.Kind == TS_Rune ? 220.f : 80.f;
		Add(FVector2D(Sp.At.X, Sp.At.Y), Reach + Pad, (1 << 24) | I);
	}
	for (int32 I = 0; I < TownPosts.Num(); ++I) Add(FVector2D(TownPosts[I].At.X, TownPosts[I].At.Y), 90.f + Pad, (2 << 24) | I);
	for (int32 I = 0; I < TownWorks.Num(); ++I) Add(FVector2D(TownWorks[I].At.X, TownWorks[I].At.Y), 90.f + Pad, (3 << 24) | I);
	for (int32 I = 0; I < TownBlds.Num(); ++I)
	{
		const FTownBld& B = TownBlds[I];
		if (B.DoorSide < 0 || B.DoorSide > 3) continue;
		const FVector D = TileWorld(B.DoorTile) + FVector(RDL25hDoor4[B.DoorSide].X, RDL25hDoor4[B.DoorSide].Y, 0.f) * (M * 0.5f);
		Add(FVector2D(D.X, D.Y), 110.f + Pad, (4 << 24) | I);
	}
}

FString ARDSection::WanderWhy25(const FVector& P, float R, bool bPave) const
{
	const FIntPoint T = WorldToLocal(P);
	if (!In(T) || Type.Num() != N * N || Owner.Num() != N * N) return TEXT("off the town");
	// (the square: the crowd's own ground)
	if (TownSquare.Contains(T)) return CrowdWhy24(P, R);
	// (a body's room: its tile and the tiles its radius reaches each way are the street's open ground (or the square))
	auto TileOk = [&](const FIntPoint& Q, const TCHAR*& Why) -> bool
	{
		if (!In(Q)) { Why = TEXT("off the town"); return false; }
		const int32 I = Idx(Q);
		if (TownSquare.Contains(Q)) return true;
		if (Owner[I] != 1000 || Type[I] != 2) { Why = TEXT("not the open ground"); return false; }
		if (Blocked.IsValidIndex(I) && Blocked[I]) { Why = TEXT("a blocked tile"); return false; }
		if (bPave) { if (!Pave22.IsValidIndex(I) || Pave22[I] == 0) { Why = TEXT("off the pavement"); return false; } }
		else if (!TownRoadMask.IsValidIndex(I) || TownRoadMask[I] != 1) { Why = TEXT("off the streets"); return false; }
		return true;
	};
	if (bPave) MakePave22();
	const TCHAR* Why = nullptr;
	if (!TileOk(T, Why)) return Why;
	for (const FVector2D& O : { FVector2D(R, 0.f), FVector2D(-R, 0.f), FVector2D(0.f, R), FVector2D(0.f, -R) })
	{
		const FIntPoint Q = WorldToLocal(P + FVector(O.X, O.Y, 0.f));
		if (Q != T && !TileOk(Q, Why)) return FString::Printf(TEXT("beside: %s"), Why);
	}
	WanderCache25();
	const FVector2D Qp(P.X, P.Y);
	const float M = Generator ? Generator->TileSize : 300.f;
	for (const int32 Ref : WanderGrid25[Idx(T)])
	{
		const int32 K = Ref >> 24, J = Ref & 0xFFFFFF;
		switch (K)
		{
		case 0:
			if (TownFeet.IsValidIndex(J))
			{
				const FFoot& F = TownFeet[J];
				const FVector2D D = (Qp - F.C).GetRotated(-F.Yaw);
				if (FMath::Abs(D.X) <= F.H.X + R && FMath::Abs(D.Y) <= F.H.Y + R) return FString::Printf(TEXT("a footprint (%s)"), *F.Name.ToString());
			}
			break;
		case 1:
			if (TownSpots.IsValidIndex(J))
			{
				const FTownSpot& Sp = TownSpots[J];
				if (Sp.Kind == TS_Stall)
				{
					// (the stand, its keeper's room behind it and its buyers' ground before it: the work places' rule)
					const FVector2D Dd = (Qp - FVector2D(Sp.At.X, Sp.At.Y)).GetRotated(-Sp.Yaw);
					if (Dd.X <= 330.f + R && Dd.X >= -310.f - R && FMath::Abs(Dd.Y) <= 170.f + R) return TEXT("a stand");
					break;
				}
				const float Need = Sp.Kind == TS_Fountain ? 420.f : Sp.Kind == TS_Well ? 150.f : Sp.Kind == TS_Circle || Sp.Kind == TS_Rune ? 220.f : 80.f;
				if (FVector2D::Distance(Qp, FVector2D(Sp.At.X, Sp.At.Y)) < Need + R) return FString::Printf(TEXT("a spot (%d)"), (int32)Sp.Kind);
			}
			break;
		case 2:
			if (TownPosts.IsValidIndex(J) && FVector2D::Distance(Qp, FVector2D(TownPosts[J].At.X, TownPosts[J].At.Y)) < 90.f + R) return TEXT("a post");
			break;
		case 3:
			if (TownWorks.IsValidIndex(J) && FVector2D::Distance(Qp, FVector2D(TownWorks[J].At.X, TownWorks[J].At.Y)) < 90.f + R) return TEXT("a place of work");
			break;
		case 4:
			if (TownBlds.IsValidIndex(J))
			{
				const FTownBld& B = TownBlds[J];
				const FVector D = TileWorld(B.DoorTile) + FVector(RDL25hDoor4[B.DoorSide].X, RDL25hDoor4[B.DoorSide].Y, 0.f) * (M * 0.5f);
				if (FVector2D::Distance(Qp, FVector2D(D.X, D.Y)) < 110.f + R) return TEXT("a doorway");
			}
			break;
		default: break;
		}
	}
	// (what the town's records do not hold, measured: z25a's wanderer in Heaven stood where a trace down from 60 cm over its feet began
	// inside something, on a point the records called pavement)
	if (WanderSolid25(P, R)) return TEXT("something solid (measured)");
	return FString();
}

bool ARDSection::WanderSolid25(const FVector& P, float R) const
{
	const UWorld* W = GetWorld();
	if (!W) return false;
	const uint32 Key = WanderKey25();
	if (Key != WanderSolidKey25) { WanderSolidKey25 = Key; WanderSolidCells25.Reset(); }
	constexpr float Cell = 50.f;
	const int32 X0 = FMath::FloorToInt((P.X - R) / Cell), X1 = FMath::FloorToInt((P.X + R) / Cell);
	const int32 Y0 = FMath::FloorToInt((P.Y - R) / Cell), Y1 = FMath::FloorToInt((P.Y + R) / Cell);
	for (int32 X = X0; X <= X1; ++X)
		for (int32 Y = Y0; Y <= Y1; ++Y)
		{
			const int64 K = ((int64)X << 32) ^ (int64)(uint32)Y;
			if (const uint8* C = WanderSolidCells25.Find(K)) { if (*C) return true; continue; }
			// (a box over the cell from 50 cm (over kerbs and steps of the pavement) to 170 cm over the town's ground; the world's static
			// things only: the crowd's capsules, the townsfolk and her are not in the way of a lane)
			const FVector2D Cc((X + 0.5f) * Cell, (Y + 0.5f) * Cell);
			const FVector Mid(Cc.X, Cc.Y, CrowdGroundZ24(Cc) + 110.f);
			FCollisionObjectQueryParams Op; Op.AddObjectTypesToQuery(ECC_WorldStatic);
			FCollisionQueryParams Qp(SCENE_QUERY_STAT(RDL25hSolid), false);
			const bool bSolid = W->OverlapAnyTestByObjectType(Mid, FQuat::Identity, Op, FCollisionShape::MakeBox(FVector(Cell * 0.5f, Cell * 0.5f, 60.f)), Qp);
			WanderSolidCells25.Add(K, bSolid ? 1 : 0);
			if (bSolid) return true;
		}
	return false;
}

bool ARDSection::WanderSegFree25(const FVector& A, const FVector& B, float R, bool bPave) const
{
	const float L = FVector::Dist2D(A, B);
	const int32 Ns = FMath::Max(1, FMath::CeilToInt(L / 40.f));
	for (int32 I = 0; I <= Ns; ++I) if (!WanderWhy25(FMath::Lerp(A, B, (float)I / Ns), R, bPave).IsEmpty()) return false;
	return true;
}

void ARDSection::WanderWays25(bool bPave, TArray<FRDWanderWay25>& Out) const
{
	Out.Reset();
	for (int32 Di = 0; Di < 4; ++Di) { FRDWanderWay25 W; W.Dir = Di; W.Name = RDL25hNames[Di]; W.Why = TEXT("no town"); Out.Add(W); }
	if (!Generator || TownSquare.Area() <= 0 || Type.Num() != N * N || Owner.Num() != N * N) return;
	if (bPave) MakePave22();
	// (a street's tile: the open ground, not blocked, cobbled (Heaven: its pavement); the square's open tiles)
	auto Street = [&](const FIntPoint& T) -> bool
	{
		if (!In(T)) return false;
		const int32 I = Idx(T);
		if (Owner[I] != 1000 || Type[I] != 2 || (Blocked.IsValidIndex(I) && Blocked[I])) return false;
		if (TownSquare.Contains(T)) return true;
		return bPave ? Pave22.IsValidIndex(I) && Pave22[I] != 0 : TownRoadMask.IsValidIndex(I) && TownRoadMask[I] == 1;
	};
	TSet<FIntPoint> Doorways;
	for (const FTownBld& B : TownBlds) if (B.DoorSide >= 0 && B.DoorSide <= 3) Doorways.Add(B.DoorTile + RDL25hDoor4[B.DoorSide]);
	// (a tile's cost: dearer the more of its neighbours are not street (the search keeps to the street's middle), and before a doorway)
	auto Cost = [&](const FIntPoint& T) -> float
	{
		int32 Off = 0;
		for (int32 Dx = -1; Dx <= 1; ++Dx) for (int32 Dy = -1; Dy <= 1; ++Dy) if ((Dx || Dy) && !Street(T + FIntPoint(Dx, Dy))) ++Off;
		return 1.f + 0.6f * Off + (Doorways.Contains(T) ? 3.f : 0.f);
	};
	TArray<float> Dist; Dist.Init(1e9f, N * N);
	TArray<int32> Prev; Prev.Init(-1, N * N);
	TArray<TPair<float, int32>> Heap;
	auto Less = [](const TPair<float, int32>& A, const TPair<float, int32>& B) { return A.Key < B.Key; };
	for (int32 X = TownSquare.Min.X; X < TownSquare.Max.X; ++X)
		for (int32 Y = TownSquare.Min.Y; Y < TownSquare.Max.Y; ++Y)
		{
			const FIntPoint T(X, Y);
			if (!Street(T)) continue;
			Dist[Idx(T)] = 0.f; Prev[Idx(T)] = Idx(T);
			Heap.HeapPush(TPair<float, int32>(0.f, Idx(T)), Less);
		}
	static const FIntPoint D8[8] = { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1), FIntPoint(1, 1), FIntPoint(1, -1), FIntPoint(-1, 1), FIntPoint(-1, -1) };
	while (Heap.Num() > 0)
	{
		TPair<float, int32> Top;
		Heap.HeapPop(Top, Less);
		if (Top.Key > Dist[Top.Value]) continue;
		const FIntPoint T(Top.Value % N, Top.Value / N);
		for (const FIntPoint& D : D8)
		{
			const FIntPoint Nb = T + D;
			if (!Street(Nb) || TownSquare.Contains(Nb)) continue;
			if (D.X != 0 && D.Y != 0 && (!Street(T + FIntPoint(D.X, 0)) || !Street(T + FIntPoint(0, D.Y)))) continue;          // (no corner cut)
			const float Nd = Top.Key + Cost(Nb) * (D.X != 0 && D.Y != 0 ? 1.4142f : 1.f);
			if (Nd < Dist[Idx(Nb)]) { Dist[Idx(Nb)] = Nd; Prev[Idx(Nb)] = Top.Value; Heap.HeapPush(TPair<float, int32>(Nd, Idx(Nb)), Less); }
		}
	}
	// (the main road: the way toward the gate, and the way opposite it)
	const FVector2D C((TownSquare.Min.X + TownSquare.Max.X) * 0.5f, (TownSquare.Min.Y + TownSquare.Max.Y) * 0.5f);
	int32 MainDi = 0;
	{
		const FIntPoint Gt = WorldToLocal(TownGate);
		const FVector2D Gd(Gt.X + 0.5f - C.X, Gt.Y + 0.5f - C.Y);
		float Bd = -1e9f;
		for (int32 Di = 0; Di < 4; ++Di) { const float Dd = FVector2D::DotProduct(Gd, FVector2D(RDL25hWays[Di].X, RDL25hWays[Di].Y)); if (Dd > Bd) { Bd = Dd; MainDi = Di; } }
		if (TownGate.IsNearlyZero()) MainDi = -1;
	}
	const FIntPoint GateT = WorldToLocal(TownGate);
	for (int32 Di = 0; Di < 4; ++Di)
	{
		FRDWanderWay25& W = Out[Di];
		W.Why.Reset();
		W.bMain = MainDi >= 0 && (Di == MainDi || Di == (MainDi ^ 1));
		const FVector2D D((float)RDL25hWays[Di].X, (float)RDL25hWays[Di].Y);
		const float Ext = (Di < 2 ? TownSquare.Width() : TownSquare.Height()) * 0.5f;
		// (the farthest street tile reached that way, kept near the way's line (a cone of about 40 degrees))
		int32 Best = -1; float Bs = -1e9f;
		for (int32 I = 0; I < N * N; ++I)
		{
			if (Dist[I] >= 1e8f) continue;
			const FIntPoint T(I % N, I / N);
			if (TownSquare.Contains(T)) continue;
			const FVector2D Rel(T.X + 0.5f - C.X, T.Y + 0.5f - C.Y);
			const float Along = FVector2D::DotProduct(Rel, D), Lat = FMath::Abs(FVector2D::CrossProduct(D, Rel));
			if (Along < Ext + 8.f) continue;
			const float Sc = Along - 1.25f * Lat;
			if (Sc > Bs) { Bs = Sc; Best = I; }
		}
		if (Best < 0) { W.Why = TEXT("no street that way"); continue; }
		TArray<FIntPoint> Path;
		for (int32 I = Best, Guard = 0; Guard < N * N; ++Guard)
		{
			const FIntPoint T(I % N, I / N);
			Path.Add(T);
			if (TownSquare.Contains(T) || Prev[I] == I || Prev[I] < 0) break;
			I = Prev[I];
		}
		Algo::Reverse(Path);
		// (near the wall or the gate, not in it: a tile short of the street's end, two by the gate)
		const bool bGate = !TownGate.IsNearlyZero() && FMath::Abs(Path.Last().X - GateT.X) + FMath::Abs(Path.Last().Y - GateT.Y) <= 4;
		for (int32 K = 0; K < (bGate ? 2 : 1) && Path.Num() > 2; ++K) Path.Pop();
		int32 OutTiles = 0; for (const FIntPoint& T : Path) if (!TownSquare.Contains(T)) ++OutTiles;
		if (OutTiles < 6) { W.Why = TEXT("its street is too short"); continue; }
		for (const FIntPoint& T : Path) { const FVector P = TileWorld(T); W.Centre.Add(FVector(P.X, P.Y, CrowdGroundZ24(FVector2D(P)))); }
	}
}

// ================================================================================================ the wanderers (members of the square's crowd)
void ARDCrowd24::WanderReset25()
{
	for (int32 I = Members.Num() - 1; I >= 0; --I) if (Members[I].Kind == RDWanderKind25) RemoveMember(I);
	WanderWays25.Reset();
	WanderInitAt25 = -1; bWanderReady25 = false; bWanderFilled25 = false; bWanderDormant25 = false;
	WanderLive25 = WanderWant25 = WanderFading25 = 0;
	WanderNot25 = TEXT("not made yet");
}

void ARDCrowd24::WanderLog25Add(const TCHAR* Ev, const FRDCrowdMember24& M, bool bSeen)
{
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	WanderEvents25.Add(FString::Printf(TEXT("%d|%.3f|%s|%d|%d|%d|%.0f|%.0f|%.0f|%d|%d"), WanderEventsBase25 + WanderEvents25.Num(), Now, Ev, M.Id, M.Way25, bSeen ? 1 : 0,
		M.Pos.X, M.Pos.Y, M.Pos.Z, WanderLive25, WanderWant25));
	if (WanderEvents25.Num() > RDL25hLog) { const int32 Drop = WanderEvents25.Num() - RDL25hLog; WanderEvents25.RemoveAt(0, Drop); WanderEventsBase25 += Drop; }
}

void ARDCrowd24::WanderRemove25(int32 I, const TCHAR* Ev, bool bSeen)
{
	if (!Members.IsValidIndex(I)) return;
	WanderLog25Add(Ev, Members[I], bSeen);
	++WanderGone25;
	if (bSeen) ++WanderGoneSeen25;
	RemoveMember(I);
}

float ARDCrowd24::WanderHeight25(const FRDCrowdMember24& M) const
{
	const ARDDungeonGenerator* G = Gen.Get();
	return RDL25hBody * (G && G->CrowdLooks24.IsValidIndex(M.Look) ? FMath::Max(G->CrowdLooks24[M.Look].Scale, 0.3f) : 1.f);
}

bool ARDCrowd24::WanderSeen25(const FVector& Feet, float Height) const
{
	const UWorld* W = GetWorld();
	if (!W) return false;
	const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC || !PC->PlayerCameraManager) return true;          // (no camera known: taken as seen)
	const FVector Cam = PC->PlayerCameraManager->GetCameraLocation();
	const FVector Fwd = PC->PlayerCameraManager->GetCameraRotation().Vector();
	// (her view's cone a little wider than the picture's width (the picture's corners are inside it at 16:9): a body at the edge is seen)
	const float CosHalf = FMath::Cos(FMath::DegreesToRadians(FMath::Min(PC->PlayerCameraManager->GetFOVAngle() * 0.5f + 12.f, 89.f)));
	FCollisionQueryParams Qp(SCENE_QUERY_STAT(RDL25hSeen), false, this);
	if (APawn* Her = PC->GetPawn()) Qp.AddIgnoredActor(Her);
	FCollisionObjectQueryParams Op;
	Op.AddObjectTypesToQuery(ECC_WorldStatic);
	for (const float Z : { Height * 0.9f, Height * 0.55f, 30.f })
	{
		const FVector P = Feet + FVector(0.f, 0.f, Z);
		const FVector Dv = P - Cam;
		const float Len = Dv.Size();
		if (Len > 150.f && FVector::DotProduct(Dv / Len, Fwd) < CosHalf) continue;
		FHitResult Hh;
		if (!W->LineTraceSingleByObjectType(Hh, Cam, P, Op, Qp) || Hh.Distance > Len - 40.f) return true;
	}
	return false;
}

FVector ARDCrowd24::WanderAt25(const TArray<FVector>& Lane, float S, int32& After) const
{
	After = Lane.Num() - 1;
	if (Lane.Num() == 0) return FVector::ZeroVector;
	if (S <= 0.f) { After = FMath::Min(1, Lane.Num() - 1); return Lane[0]; }
	for (int32 I = 1; I < Lane.Num(); ++I)
	{
		const float L = FVector::Dist2D(Lane[I - 1], Lane[I]);
		if (S <= L && L > 1.f) { After = I; return FMath::Lerp(Lane[I - 1], Lane[I], S / L); }
		S -= L;
	}
	return Lane.Last();
}

FVector ARDCrowd24::WanderHome25(const FRDWanderWay25& W, FRDCrowdMember24& M)
{
	// (a free tile of the square within 25 m of its street's mouth, drawn; the mouth itself when none)
	const FVector Mouth = W.Lanes.IsValidIndex(M.Lane25) && W.Lanes[M.Lane25].Num() > 0 ? W.Lanes[M.Lane25][0] : W.Centre.Num() > 0 ? W.Centre[0] : M.Pos;
	TArray<int32> Near;
	for (int32 I = 0; I < PFree.Num(); ++I) if (FVector::Dist2D(PFree[I], Mouth) < 2500.f && FVector::Dist2D(PFree[I], Mouth) > 200.f) Near.Add(I);
	if (Near.Num() == 0) return Mouth;
	return PFree[Near[FMath::Min((int32)(Rand01(M, 0x25B0u) * Near.Num()), Near.Num() - 1)]];
}

bool ARDCrowd24::WanderOut25(FRDCrowdMember24& M, float S, bool bFromHome)
{
	const ARDSection* Sec = Section.Get();
	if (!Sec || !WanderWays25.IsValidIndex(M.Way25)) return false;
	const FRDWanderWay25& W = WanderWays25[M.Way25];
	if (W.Lanes.Num() == 0) return false;
	if (!W.Lanes.IsValidIndex(M.Lane25)) M.Lane25 = W.Lanes.Num() / 2;
	const TArray<FVector>& Lane = W.Lanes[M.Lane25];
	TArray<FVector> Line;
	Line.Add(M.Pos);
	int32 From = 1;
	if (bFromHome)
	{
		// (from its place in the square to its lane's start over the square's free ground: the crowd's own way)
		TArray<FVector> Way;
		if (FVector::Dist2D(M.Pos, Lane[0]) >= 30.f)
		{
			if (Sec->CrowdSegFree24(M.Pos, Lane[0], 28.f)) Line.Add(Lane[0]);
			else if (Sec->CrowdTilePath24(M.Pos, Lane[0], Way) && Way.Num() >= 2) for (int32 K = 1; K < Way.Num(); ++K) Line.Add(Way[K]);
			else if (Sec->WanderSegFree25(M.Pos, Lane[0], RDL25hR, bWanderPave25)) Line.Add(Lane[0]);
			else return false;
		}
	}
	else WanderAt25(Lane, S, From);
	for (int32 K = From; K < Lane.Num(); ++K) Line.Add(Lane[K]);
	if (Line.Num() < 2) return false;
	for (FVector& P : Line) P.Z = Sec->CrowdGroundZ24(FVector2D(P));
	M.Line = MoveTemp(Line); M.Seg = 0; M.State = 0; M.Leg25 = 0; M.Goal = 3;
	SetClip(M, 1);
	return true;
}

bool ARDCrowd24::WanderBack25(FRDCrowdMember24& M, float S)
{
	const ARDSection* Sec = Section.Get();
	if (!Sec || !WanderWays25.IsValidIndex(M.Way25)) return false;
	const FRDWanderWay25& W = WanderWays25[M.Way25];
	if (W.Lanes.Num() == 0) return false;
	if (!W.Lanes.IsValidIndex(M.Lane25)) M.Lane25 = W.Lanes.Num() / 2;
	TArray<FVector> Line;
	Line.Add(M.Pos);
	int32 Lb = M.Lane25;
	if (S < 0.f)
	{
		// (from the far end: back on the lane opposite (keeping to the right), stepped across to its end when the street allows)
		const float Mirror = -W.LaneOff[M.Lane25];
		for (int32 K = 0; K < W.LaneOff.Num(); ++K) if (FMath::Abs(W.LaneOff[K] - Mirror) < 1.f) { Lb = K; break; }
		if (Lb != M.Lane25 && !Sec->WanderSegFree25(M.Pos, W.Lanes[Lb].Last(), RDL25hR, bWanderPave25)) Lb = M.Lane25;
		const TArray<FVector>& L = W.Lanes[Lb];
		for (int32 K = L.Num() - 1; K >= 0; --K) if (K < L.Num() - 1 || FVector::Dist2D(L[K], M.Pos) > 30.f) Line.Add(L[K]);
	}
	else
	{
		// (from where it stands on its lane, back toward the square)
		int32 After = 0;
		WanderAt25(W.Lanes[Lb], S, After);
		for (int32 K = After - 1; K >= 0; --K) Line.Add(W.Lanes[Lb][K]);
	}
	M.Lane25 = Lb;
	// (then on to its place in the square near the street's mouth, over the square's free ground)
	const FVector Mouth = Line.Last();
	const FVector Home = WanderHome25(W, M);
	TArray<FVector> Way;
	if (FVector::Dist2D(Mouth, Home) >= 30.f)
	{
		if (Sec->CrowdSegFree24(Mouth, Home, 28.f)) Line.Add(Home);
		else if (Sec->CrowdTilePath24(Mouth, Home, Way) && Way.Num() >= 2) for (int32 K = 1; K < Way.Num(); ++K) Line.Add(Way[K]);
	}
	M.Home25 = Line.Last();
	if (Line.Num() < 2) return false;
	for (FVector& P : Line) P.Z = Sec->CrowdGroundZ24(FVector2D(P));
	M.Line = MoveTemp(Line); M.Seg = 0; M.State = 0; M.Leg25 = 2; M.Goal = 3;
	SetClip(M, 1);
	return true;
}

// ------------------------------------------------------------------------------------------------ the streets made (over a few frames)
void ARDCrowd24::WanderLanes25(FRDWanderWay25& W) const
{
	const ARDSection* S = Section.Get();
	W.Lanes.Reset(); W.LaneLen.Reset(); W.LaneOff.Reset();
	const int32 Nc = W.Centre.Num();
	if (!S || Nc < 4) return;
	// (medieval: across the cobbles (a main street is three tiles, 9 m); Heaven: along its pavement's tile)
	const TArray<float> Offs = bWanderPave25 ? TArray<float>{ -70.f, 0.f, 70.f } : TArray<float>{ -220.f, -110.f, 0.f, 110.f, 220.f };
	for (const float Off : Offs)
	{
		TArray<FVector> Pts;
		bool bBad = false;
		for (int32 I = 0; I < Nc && !bBad; ++I)
		{
			const FVector Tg = (W.Centre[FMath::Min(I + 1, Nc - 1)] - W.Centre[FMath::Max(I - 1, 0)]).GetSafeNormal2D();
			const FVector Side(-Tg.Y, Tg.X, 0.f);
			bool bOk = false; FVector P = W.Centre[I];
			for (const float F : { 1.f, 0.6f, 0.3f, 0.f, -0.3f })
			{
				P = W.Centre[I] + Side * (Off * F);
				if (S->WanderWhy25(P, RDL25hR, bWanderPave25).IsEmpty()) { bOk = true; break; }
			}
			if (!bOk)
			{
				// (the square's own tile not free at its mouth: the lane begins further out; a point out along it not free: the lane ends there)
				if (Pts.Num() == 0 && I < 3) continue;
				if (Pts.Num() < 6) bBad = true;
				break;
			}
			if (Pts.Num() == 0 && !S->TownSquare.Contains(S->WorldToLocal(P)))
			{
				// (its start in the square: the square's free tile nearest the street's mouth with a straight way to it)
				float Bd = 1e9f; int32 Bi = -1;
				for (int32 K = 0; K < PFree.Num(); ++K)
				{
					const float D = FVector::Dist2D(PFree[K], P);
					if (D < Bd && D < 1200.f && S->WanderSegFree25(PFree[K], P, RDL25hR, bWanderPave25)) { Bd = D; Bi = K; }
				}
				if (Bi < 0) { bBad = true; break; }
				Pts.Add(PFree[Bi]);
			}
			Pts.Add(P);
		}
		if (bBad || Pts.Num() < 3) continue;
		// (smoothed: from each point the farthest one ahead (24 at most) a straight way reaches by the same rule; a step it cannot take ends the lane)
		TArray<FVector> Sm;
		Sm.Add(Pts[0]);
		int32 A = 0;
		while (A < Pts.Num() - 1)
		{
			int32 B = FMath::Min(Pts.Num() - 1, A + 24);
			while (B > A + 1 && !S->WanderSegFree25(Pts[A], Pts[B], RDL25hR, bWanderPave25)) --B;
			if (B == A + 1 && !S->WanderSegFree25(Pts[A], Pts[B], RDL25hR, bWanderPave25)) break;
			Sm.Add(Pts[B]);
			A = B;
		}
		const float Len = RDL25hLen(Sm);
		if (Sm.Num() < 2 || Len < 2000.f) continue;
		for (FVector& P : Sm) P.Z = S->CrowdGroundZ24(FVector2D(P));
		W.Lanes.Add(MoveTemp(Sm)); W.LaneLen.Add(Len); W.LaneOff.Add(Off);
	}
	// (a lane cut short by something in the street (a point or a step not free) would turn its walkers back far from the wall: F25b's
	// turned_near_end. Only the lanes that reach within 10 m of the farthest lane's end are kept; the street's walkers take those)
	if (W.Lanes.Num() > 1)
	{
		const FVector End = W.Centre.Last();
		float Best = 1e18f;
		for (const TArray<FVector>& L : W.Lanes) Best = FMath::Min(Best, FVector::Dist2D(L.Last(), End));
		for (int32 K = W.Lanes.Num() - 1; K >= 0; --K)
		{
			if (FVector::Dist2D(W.Lanes[K].Last(), End) <= Best + 1000.f) continue;
			UE_LOG(LogRDList25h, Log, TEXT("RDWANDER25 the %s street's lane at %.0f cm ends %.0f m from its end (the best %.0f m): left out"), *W.Name, W.LaneOff[K],
				FVector::Dist2D(W.Lanes[K].Last(), End) / 100.f, Best / 100.f);
			W.Lanes.RemoveAt(K); W.LaneLen.RemoveAt(K); W.LaneOff.RemoveAt(K);
		}
	}
}

bool ARDCrowd24::WanderInit25(float Now)
{
	ARDDungeonGenerator* G = Gen.Get(); ARDSection* S = Section.Get();
	if (!G || !S) return false;
	if (WanderInitAt25 < 0)
	{
		// (a moment after the town: the places of work and the square's things are laid in play after it is built)
		if (Now - BornAt < 2.f) { WanderNot25 = TEXT("waiting for the town"); return false; }
		bWanderPave25 = G->TownPlan == 5;
		S->WanderWays25(bWanderPave25, WanderWays25);
		WanderKey25 = S->WanderKey25();
		WanderInitAt25 = 0;
		WanderNot25 = TEXT("making the lanes");
		return false;
	}
	if (WanderInitAt25 < WanderWays25.Num())
	{
		FRDWanderWay25& W = WanderWays25[WanderInitAt25];
		const double T0 = FPlatformTime::Seconds();
		WanderLanes25(W);
		if (W.Lanes.Num() == 0 && W.Why.IsEmpty()) W.Why = TEXT("no lane free");
		// (its number by day at Medium, from the town's seed: the main road's ways 20 to 30, the others 0 to 30)
		const uint32 H = HashCombine(TownSeed, 0x25A00u + (uint32)W.Dir);
		W.Base = W.Lanes.Num() == 0 ? 0 : W.bMain ? 20 + (int32)(H % 11u) : (int32)(H % 31u);
		UE_LOG(LogRDList25h, Log, TEXT("RDWANDER25 %s: the %s street%s, %d points, %d lanes (%.0f m), %d by day at Medium%s%s (%.1f ms)"), *City, *W.Name, W.bMain ? TEXT(" (the main road)") : TEXT(""),
			W.Centre.Num(), W.Lanes.Num(), W.LaneLen.Num() > 0 ? W.LaneLen[0] / 100.f : 0.f, W.Base, W.Why.IsEmpty() ? TEXT("") : TEXT(": "), *W.Why, (FPlatformTime::Seconds() - T0) * 1000.0);
		++WanderInitAt25;
		if (WanderInitAt25 < WanderWays25.Num() && !bWanderReady25) return false;
		if (WanderInitAt25 < WanderWays25.Num()) return true;          // (the lanes made again while they walk: one street a frame)
	}
	if (!bWanderReady25)
	{
		bWanderReady25 = true;
		WanderBorn25 = Now; bWanderFilled25 = false;
	}
	// (the square's middle and the streets' reach from it: the wanderers sleep when she is farther than all of it)
	WanderMid25 = FVector::ZeroVector;
	for (const FVector& P : PFree) WanderMid25 += P;
	WanderMid25 = PFree.Num() > 0 ? WanderMid25 / PFree.Num() : S->GetActorLocation();
	WanderReach25 = 0.f;
	int32 Base = 0;
	for (const FRDWanderWay25& W : WanderWays25) { Base += W.Base; for (const TArray<FVector>& L : W.Lanes) for (const FVector& P : L) WanderReach25 = FMath::Max(WanderReach25, (float)FVector::Dist2D(P, WanderMid25)); }
	WanderNot25 = Base > 0 ? FString() : FString(TEXT("no street"));
	return true;
}

// ------------------------------------------------------------------------------------------------ a wanderer made (out of her sight)
int32 ARDCrowd24::WanderSpawn25(int32 Way, float Now, bool bAnywhere)
{
	ARDSection* S = Section.Get();
	if (!S || !WanderWays25.IsValidIndex(Way) || WanderWays25[Way].Lanes.Num() == 0) return -1;
	const FRDWanderWay25& W = WanderWays25[Way];
	// (a draw of its own: the next member's number, the comings and the failures so far and the moment (a draw from the same numbers would
	// fail the same way for ever))
	FRDCrowdMember24 D;
	D.Id = (int32)(HashCombine(HashCombine((uint32)Made, (uint32)WanderAppeared25 * 40503u), HashCombine((uint32)WanderAddFails25, (uint32)(Now * 10.f))) & 0x7FFFFFFF);
	for (int32 Try = 0; Try < 8; ++Try)
	{
		const int32 Lane = FMath::Min((int32)(Rand01(D, 0x25C0u) * W.Lanes.Num()), W.Lanes.Num() - 1);
		const TArray<FVector>& L = W.Lanes[Lane];
		// (by day it comes from the square, near its street's mouth; a load, or a place she can see there: anywhere along its lane)
		const bool bHome = !bAnywhere && Try < 4;
		float At = 0.f; FVector P;
		if (bHome)
		{
			TArray<int32> Near;
			for (int32 I = 0; I < PFree.Num(); ++I) if (FVector::Dist2D(PFree[I], L[0]) < 2500.f) Near.Add(I);
			P = Near.Num() > 0 ? PFree[Near[FMath::Min((int32)(Rand01(D, 0x25C1u) * Near.Num()), Near.Num() - 1)]] : L[0];
		}
		else { At = Rand01(D, 0x25C2u) * W.LaneLen[Lane]; int32 After = 0; P = WanderAt25(L, At, After); }
		P.Z = S->CrowdGroundZ24(FVector2D(P));
		if (ShopOnCartWay24(P) || (!S->WanderWhy25(P, RDL25hR, bWanderPave25).IsEmpty() && !S->CrowdFree24(P, 28.f))) continue;
		bool bNear = false;
		for (const FRDCrowdMember24& O : Members) if (FVector::Dist2D(O.Pos, P) < 80.f) { bNear = true; break; }
		if (bNear || WanderSeen25(P, RDL25hBody * 1.15f)) continue;
		const int32 Ix = AddMember(Now, false, RDWanderKind25, &P);
		if (Ix < 0) continue;
		FRDCrowdMember24& M = Members[Ix];
		// (seen at its own height after all: never drawn, taken back in the frame it was made)
		if (WanderSeen25(M.Pos, WanderHeight25(M))) { RemoveMember(Ix); continue; }
		M.Way25 = Way; M.Lane25 = Lane; M.Born25 = Now; M.Trips25 = 0;
		// (there at once: nobody saw it come)
		M.Fade = 1.f; M.FadeDir = 0; RestoreLook(M);
		bool bTrip = false;
		if (bHome) bTrip = WanderOut25(M, 0.f, true);
		else if (Rand01(M, 0x25C3u) < 0.5f) bTrip = WanderOut25(M, At, false);
		else bTrip = WanderBack25(M, At);
		if (!bTrip) { RemoveMember(Ix); continue; }
		// (nor where it would step into her sight at once: the points of its way within its next 3 m out of her sight too. B25a: one made
		// behind an edge of the square's things walked into her view before the next reading, 0.2 s later)
		{
			bool bSoon = false;
			float Left = 300.f; FVector A = M.Pos;
			for (int32 K = 1; K < M.Line.Num() && Left > 0.f && !bSoon; ++K)
			{
				const float SegL = FVector::Dist2D(A, M.Line[K]);
				for (float Dd = 75.f; Dd <= FMath::Min(SegL, Left) + 1.f && !bSoon; Dd += 75.f)
				{
					const FVector Q = FMath::Lerp(A, M.Line[K], FMath::Min(Dd / FMath::Max(SegL, 1.f), 1.f));
					bSoon = WanderSeen25(FVector(Q.X, Q.Y, S->CrowdGroundZ24(FVector2D(Q))), WanderHeight25(M));
				}
				Left -= SegL; A = M.Line[K];
			}
			if (bSoon) { RemoveMember(Ix); continue; }
		}
		if (M.Line.Num() >= 2) { M.Yaw = RDL25hYaw(M.Line[1] - M.Line[0]); M.FaceYaw = M.Yaw; }
		PlaceBody(M);
		++WanderAppeared25;
		WanderLog25Add(TEXT("in"), M, false);
		return Ix;
	}
	return -1;
}

// ------------------------------------------------------------------------------------------------ at a line's end, and standing
void ARDCrowd24::WanderArrive25(FRDCrowdMember24& M, float Now)
{
	M.Line.Reset(); M.Seg = 0;
	SetClip(M, 0);
	M.State = 3;
	if (M.Leg25 == 0)
	{
		// (at the far end: a look round, then back)
		M.Leg25 = 1;
		M.Until = Now + FMath::Lerp(1.f, 4.f, Rand01(M, 0x25D0u));
		M.FaceYaw = M.Yaw + 180.f;
	}
	else if (M.Leg25 == 2) { M.Leg25 = 3; M.Until = Now + FMath::Lerp(0.5f, 2.f, Rand01(M, 0x25D1u)); }
	else M.Until = Now + 1.f;
}

void ARDCrowd24::WanderNext25(FRDCrowdMember24& M, float Now)
{
	if (M.Leg25 == 1)
	{
		if (WanderBack25(M, -1.f)) { ++M.Trips25; WanderLog25Add(TEXT("turn"), M, false); }
		else M.Until = Now + 2.f;
	}
	else if (M.Leg25 == 0) { if (!WanderOut25(M, 0.f, true)) M.Until = Now + 2.f; }
	else M.Until = Now + 1.f;
}

// ------------------------------------------------------------------------------------------------ every frame
void ARDCrowd24::WanderStep25(float Dt)
{
	const uint64 C0 = FPlatformTime::Cycles64();
	ON_SCOPE_EXIT
	{
		const uint64 C = FPlatformTime::Cycles64() - C0;
		FRDWanderSys25::Cycles += C; ++FRDWanderSys25::Calls;
		WanderMsAcc25 += FPlatformTime::ToMilliseconds64(C); ++WanderMsN25;
	};
	ARDDungeonGenerator* G = Gen.Get(); ARDSection* S = Section.Get(); UWorld* W = GetWorld();
	if (!G || !S || !W) return;
	++WanderSteps25;
	const float Now = W->GetTimeSeconds();
	if (Now - WanderMsAt25 >= 1.f) { WanderMs25 = WanderMsN25 > 0 ? WanderMsAcc25 / WanderMsN25 : 0.0; WanderMsAcc25 = 0.0; WanderMsN25 = 0; WanderMsAt25 = Now; }
	if (!RDWanderOn25())
	{
		if (WanderInitAt25 >= 0 || WanderLive25 > 0) { WanderReset25(); UE_LOG(LogRDList25h, Log, TEXT("RDWANDER25 %s: rd.Wander25 0, every wanderer gone"), *City); }
		WanderNot25 = TEXT("rd.Wander25 0");
		return;
	}
	if (!bWanderReady25 || WanderInitAt25 < WanderWays25.Num()) { if (!WanderInit25(Now)) return; }
	// ---- the fades, the walks, the bodies placed
	WanderFading25 = 0;
	for (int32 I = Members.Num() - 1; I >= 0; --I)
	{
		FRDCrowdMember24& M = Members[I];
		if (M.Kind != RDWanderKind25) continue;
		if (M.FadeDir != 0)
		{
			M.Fade = FMath::Clamp(M.Fade + M.FadeDir * Dt / RDL25hFade, 0.f, 1.f);
			if (M.FadeDir < 0) ++WanderFading25;
			if (M.bFadeMats)
			{
				TArray<USkeletalMeshComponent*> Ps; for (USkeletalMeshComponent* P : M.Parts) Ps.Add(P);
				RDFadeBody24(G->FadeMasters24, M.Body, Ps, M.Fade);
			}
			if (M.FadeDir > 0 && M.Fade >= 1.f) { M.FadeDir = 0; RestoreLook(M); }
			else if (M.FadeDir < 0 && M.Fade <= 0.f) { WanderLog25Add(TEXT("gone"), M, false); RemoveMember(I); continue; }
		}
		if (bWanderDormant25) continue;
		// (the list of 2026-12-09, PR 4: a walker on screen past 45 m beyond rd.FarWalkers26 holds still rather than slide (RDList26d.cpp))
		if (M.State == 0 && M.Line.Num() >= 2 && M.FadeDir >= 0 && Now >= M.AsideUntil && !FarWalkHold26(M))
		{
			const FVector To = M.Line[FMath::Min(M.Seg + 1, M.Line.Num() - 1)];
			FVector D = To - M.Pos; D.Z = 0.f;
			const float Len = D.Size(), Step = M.Speed * Dt;
			const FVector Next = Step >= Len || Len < 1.f ? FVector(To.X, To.Y, M.Pos.Z) : M.Pos + D / Len * Step;
			// (a cart's way ahead (the main road through the square): it waits at its edge; the cart's own push moves one already on it)
			if (ShopOnCartWay24(Next) && !ShopOnCartWay24(M.Pos)) M.AsideUntil = Now + 0.3f;
			else
			{
				M.Pos = Next;
				if (Step >= Len || Len < 1.f) { if (++M.Seg >= M.Line.Num() - 1) WanderArrive25(M, Now); }
				else M.Yaw = FMath::FixedTurn(M.Yaw, RDL25hYaw(D), 300.f * Dt);
				M.Pos.Z = S->CrowdGroundZ24(FVector2D(M.Pos));
			}
		}
		else if (M.State != 0) M.Yaw = FMath::FixedTurn(M.Yaw, M.FaceYaw, 180.f * Dt);
		if (M.Band <= 2 || !M.bHidden) PlaceBody(M);
		if (M.Capsule >= 0 && Capsules.IsValidIndex(M.Capsule)) Capsules[M.Capsule]->SetWorldLocation(M.Pos + FVector(0, 0, 85.f));
	}
	// (those waiting to go out of her sight: watched every frame, so one seen even a moment starts its wait again)
	if (!bWanderDormant25)
	{
		int32 Watched = 0;
		for (FRDCrowdMember24& M : Members)
		{
			if (M.Kind != RDWanderKind25 || M.Unseen25 < 0.f) continue;
			if (++Watched > RDL25hUnseenWatch) { M.Unseen25 = -1.f; continue; }          // (past the watch's cap: asked again from the start)
			if (WanderSeen25(M.Pos, WanderHeight25(M))) M.Unseen25 = -1.f;
		}
	}
	WanderPassClock25 -= Dt;
	if (WanderPassClock25 <= 0.f) { WanderPassClock25 = 0.2f; WanderPass25(Now); }
	// (the bands: the crowd's pass, run here too while the crowd's own step is slowed by the significance manager)
	if (BandAt25 < 0.f || Now - BandAt25 > 0.3f) BandPass(Now);
}

// ------------------------------------------------------------------------------------------------ five times a second: the numbers, comings and goings
void ARDCrowd24::WanderPass25(float Now)
{
	ARDDungeonGenerator* G = Gen.Get(); ARDSection* S = Section.Get();
	if (!G || !S) return;
	++WanderPasses25;
	const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	const APawn* Her = PC ? PC->GetPawn() : nullptr;
	const FVector Cam = PC && PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : WanderMid25;
	const FVector HerAt = Her ? Her->GetActorLocation() : Cam;
	// ---- asleep while she is beyond every street (the wilds round the city, a closed building's level 20 km up)
	const bool bFar = FVector::Dist2D(HerAt, WanderMid25) > WanderReach25 + 6000.f || FMath::Abs(HerAt.Z - WanderMid25.Z) > 5000.f;
	if (bFar != bWanderDormant25)
	{
		bWanderDormant25 = bFar;
		UE_LOG(LogRDList25h, Log, TEXT("RDWANDER25 %s %s (%.0f m from the square, the streets reach %.0f m)"), *City, bFar ? TEXT("dormant") : TEXT("awake"), FVector::Dist2D(HerAt, WanderMid25) / 100.f, WanderReach25 / 100.f);
	}
	// ---- what stands on the streets changed (the places of work and the square's things are laid in play): the lanes made again, one a frame
	if (Now >= WanderKeyAt25)
	{
		WanderKeyAt25 = Now + 2.f;
		const uint32 K = S->WanderKey25();
		if (K != WanderKey25 && WanderInitAt25 >= WanderWays25.Num()) { WanderKey25 = K; WanderInitAt25 = 0; UE_LOG(LogRDList25h, Log, TEXT("RDWANDER25 %s: the streets' ground changed, the lanes made again"), *City); }
	}
	// ---- the numbers: each street's by day, the Crowd line's share of Medium, the hour's share
	const float Hour = G->CrowdHour24();
	const float Day = RDL25hDay(Hour);
	const bool bNight = RDL25hNight(Hour);
	const FIntVector Cc = G->CrowdCounts24;
	const int32 Ch = ARDDungeonGenerator::CrowdChoice24();
	WanderScale25 = (float)FMath::Max(Ch == 0 ? Cc.X : Ch == 1 ? Cc.Y : Cc.Z, 0) / (float)FMath::Max(Cc.Y, 1);
	TArray<int32> Live; Live.Init(0, WanderWays25.Num());
	int32 WantAll = 0, LiveAll = 0;
	for (FRDWanderWay25& W : WanderWays25) { W.Want = W.Lanes.Num() > 0 ? FMath::RoundToInt(W.Base * WanderScale25 * Day * G->GetSquareOthersShare()) : 0; WantAll += W.Want; }
	for (const FRDCrowdMember24& M : Members) if (M.Kind == RDWanderKind25 && M.FadeDir >= 0 && Live.IsValidIndex(M.Way25)) { ++Live[M.Way25]; ++LiveAll; }
	WanderWant25 = WantAll; WanderLive25 = LiveAll;
	if (!bWanderFilled25 && (LiveAll >= WantAll || Now - WanderBorn25 > 30.f)) bWanderFilled25 = true;
	const float Step = FMath::Max(CVarRDWanderStep25.GetValueOnGameThread(), 0.05f);
	// ---- going: one at a time, out of her sight first
	for (int32 Leaves = 0; LiveAll > WantAll && Leaves < (bWanderDormant25 ? 4 : 1) && (bWanderDormant25 || Now >= WanderLeaveAt25); ++Leaves)
	{
		int32 Wb = -1, Over = 0;
		for (int32 K = 0; K < WanderWays25.Num(); ++K) if (Live[K] - WanderWays25[K].Want > Over) { Over = Live[K] - WanderWays25[K].Want; Wb = K; }
		if (Wb < 0) break;
		// (its members from the farthest from her camera: the first she cannot see goes at once; none: at dusk and at night the farthest she
		// can see fades where it stands, when no other is fading)
		TArray<TPair<float, int32>> C;
		for (int32 I = 0; I < Members.Num(); ++I)
		{
			const FRDCrowdMember24& M = Members[I];
			if (M.Kind == RDWanderKind25 && M.FadeDir >= 0 && M.Way25 == Wb) C.Add(TPair<float, int32>(FVector::Dist(M.Pos, Cam), I));
		}
		C.Sort([](const TPair<float, int32>& A, const TPair<float, int32>& B) { return A.Key > B.Key; });
		// (one out of her sight goes only once it has been so for RDL25hUnseenHold, watched every frame: one waiting holds the fade back)
		int32 Unseen = -1; bool bWaiting = false;
		for (int32 K = 0; K < C.Num() && K < 16 && Unseen < 0; ++K)
		{
			FRDCrowdMember24& Mk = Members[C[K].Value];
			if (bWanderDormant25) { Unseen = C[K].Value; break; }
			if (RDL25hMayGo(Mk, WanderSeen25(Mk.Pos, WanderHeight25(Mk)), Now)) Unseen = C[K].Value;
			else if (Mk.Unseen25 >= 0.f) bWaiting = true;
		}
		if (Unseen >= 0) WanderRemove25(Unseen, TEXT("out"), false);
		else if (bWaiting) break;
		else if (bNight && WanderFading25 == 0 && C.Num() > 0)
		{
			FRDCrowdMember24& M = Members[C[0].Value];
			M.FadeDir = -1;
			if (M.State == 0) { M.State = 3; M.Line.Reset(); M.Seg = 0; SetClip(M, 0); }
			M.Until = Now + 1e6f;
			TArray<USkeletalMeshComponent*> Ps; for (USkeletalMeshComponent* P : M.Parts) Ps.Add(P);
			M.bFadeMats = RDFadeBody24(G->FadeMasters24, M.Body, Ps, M.Fade) > 0;
			if (!M.bFadeMats) M.Fade = 0.f;          // (no faded copies of its look: gone in the next frame)
			++WanderNightFades25; ++WanderFading25;
			WanderLog25Add(TEXT("fade"), M, true);
		}
		else break;
		--Live[Wb]; --LiveAll;
		WanderLeaveAt25 = Now + (LiveAll - WantAll > 10 ? FMath::Min(Step, 0.35f) : Step);
	}
	WanderLive25 = LiveAll;
	// ---- coming: one at a time (a load by day, or her away: two every 0.1 s until the number is first reached); none at dusk and at night
	if (!bNight && LiveAll < WantAll && (bWanderDormant25 || Now >= WanderComeAt25))
	{
		const bool bFill = !bWanderFilled25 || bWanderDormant25;
		// (the streets short of their number, the shortest first: one she sees all of (a straight street she looks down) is passed over for
		// the next; u25c's square looking down the north street tried only it, failed every second and the others stayed short)
		TArray<TPair<int32, int32>> Short;
		for (int32 J = 0; J < WanderWays25.Num(); ++J) if (WanderWays25[J].Want - Live[J] > 0) Short.Add(TPair<int32, int32>(WanderWays25[J].Want - Live[J], J));
		Short.Sort([](const TPair<int32, int32>& A, const TPair<int32, int32>& B) { return A.Key > B.Key; });
		int32 Made_ = 0;
		for (const TPair<int32, int32>& Sh : Short)
		{
			if (Made_ >= (bFill ? 2 : 1) || LiveAll >= WantAll) break;
			for (int32 K = 0; K < (bFill ? 2 : 1) && Made_ < (bFill ? 2 : 1) && Live[Sh.Value] < WanderWays25[Sh.Value].Want; ++K)
			{
				if (WanderSpawn25(Sh.Value, Now, bFill) >= 0) { ++Live[Sh.Value]; ++LiveAll; ++Made_; }
				else { ++WanderAddFails25; break; }
			}
		}
		WanderComeAt25 = Now + (bFill ? 0.1f : Step);
	}
	WanderLive25 = LiveAll;
	if (bWanderDormant25) return;
	// ---- those whose time standing is up: back from the far end; at their place in the square gone (unseen) or out again (seen)
	int32 Lines = 0;
	for (int32 I = Members.Num() - 1; I >= 0 && Lines < 8; --I)
	{
		FRDCrowdMember24& M = Members[I];
		if (M.Kind != RDWanderKind25 || M.FadeDir < 0 || M.State != 3 || Now < M.Until) continue;
		++Lines;
		if (M.Leg25 == 3)
		{
			// (by day one that goes is replaced; at dusk and at night, and while there are too many, its going is the next one-at-a-time step)
			const bool bSeen = WanderSeen25(M.Pos, WanderHeight25(M));
			const bool bStepped = bNight || LiveAll > WantAll;
			if (!bSeen && !RDL25hMayGo(M, false, Now)) { M.Until = Now + 0.2f; continue; }          // (out of sight not long enough yet)
			if (bSeen) M.Unseen25 = -1.f;
			if (!bSeen && (!bStepped || Now >= WanderLeaveAt25))
			{
				if (bStepped) WanderLeaveAt25 = Now + (LiveAll - WantAll > 10 ? FMath::Min(Step, 0.35f) : Step);
				WanderRemove25(I, TEXT("out"), false);
				--LiveAll; WanderLive25 = LiveAll;
				continue;
			}
			if (!bSeen) { M.Until = Now + 0.5f; continue; }          // (unseen, its going not due yet: it waits)
			WanderLog25Add(TEXT("on"), M, true);
			if (!WanderOut25(M, 0.f, true)) M.Until = Now + 2.f;
			continue;
		}
		WanderNext25(M, Now);
	}
}

// ------------------------------------------------------------------------------------------------ a crowd made again: the wanderers taken over
namespace
{
	/** what a crowd made again takes over (the old one's wanderers without their components, its streets, counts and clocks) */
	struct FRDL25hKeep
	{
		TWeakObjectPtr<ARDSection> Section;
		double RealAt = -1.0;
		TArray<FRDCrowdMember24> Members;
		TArray<FRDWanderWay25> Ways;
		bool bPave = false, bFilled = false, bDormant = false;
		uint32 Key = 0;
		float Born = 0.f, LeaveAt = 0.f, ComeAt = 0.f, KeyAt = 0.f, Reach = 0.f;
		FVector Mid = FVector::ZeroVector;
		int32 Appeared = 0, Gone = 0, GoneSeen = 0, AppearedSeen = 0, NightFades = 0, AddFails = 0, Steps = 0, Passes = 0, EventsBase = 0, InitAt = 0;
		TArray<FString> Events;
	};
	TMap<TObjectKey<ARDDungeonGenerator>, FRDL25hKeep> GRDL25hKeeps;
}

void ARDCrowd24::WanderKeep25()
{
	ARDDungeonGenerator* G = Gen.Get();
	if (!G || !GetWorld()) return;
	FRDL25hKeep K;
	K.Section = Section; K.RealAt = GetWorld()->GetRealTimeSeconds();
	for (const FRDCrowdMember24& M : Members)
	{
		if (M.Kind != RDWanderKind25) continue;
		FRDCrowdMember24 C = M;
		// (no component kept: the old crowd gives them back to the pool, the new one takes them again)
		C.Body = nullptr; C.Parts.Reset(); C.Held = nullptr; C.Horse = nullptr; C.Rope = nullptr; C.Trolley = nullptr; C.Crate = nullptr; C.Text = nullptr;
		C.Capsule = -1;
		K.Members.Add(MoveTemp(C));
	}
	K.Ways = WanderWays25; K.bPave = bWanderPave25; K.bFilled = bWanderFilled25; K.bDormant = bWanderDormant25; K.Key = WanderKey25;
	K.Born = WanderBorn25; K.LeaveAt = WanderLeaveAt25; K.ComeAt = WanderComeAt25; K.KeyAt = WanderKeyAt25; K.Reach = WanderReach25; K.Mid = WanderMid25;
	K.Appeared = WanderAppeared25; K.Gone = WanderGone25; K.GoneSeen = WanderGoneSeen25; K.AppearedSeen = WanderAppearedSeen25; K.NightFades = WanderNightFades25;
	K.AddFails = WanderAddFails25; K.Steps = WanderSteps25; K.Passes = WanderPasses25; K.EventsBase = WanderEventsBase25; K.Events = WanderEvents25;
	// (streets never finished are made by the new crowd; streets being made again (their ground changed: the square's clutter laid again) are
	// taken as they stand and the new crowd goes on with them. u25c: the crowd was made again while its lanes were being made again, the
	// streets were dropped and the wanderers kept with them (86 gone at once, 23 standing a minute later))
	if (!bWanderReady25) K.Ways.Reset();
	K.InitAt = WanderInitAt25;
	GRDL25hKeeps.Add(G, MoveTemp(K));
	// (their bodies back to the pool now, their going not counted: the old crowd's Clear then finds none)
	for (int32 I = Members.Num() - 1; I >= 0; --I) if (Members[I].Kind == RDWanderKind25) RemoveMember(I);
}

void ARDCrowd24::WanderAdopt25()
{
	ARDDungeonGenerator* G = Gen.Get(); ARDSection* S = Section.Get(); UWorld* W = GetWorld();
	if (!G || !S || !W) return;
	FRDL25hKeep K;
	if (!GRDL25hKeeps.RemoveAndCopyValue(G, K)) return;
	// (only the crowd it replaces this moment, on the same town: a keep left from before (the crowd not made at once) is dropped)
	if (K.Section.Get() != S || W->GetRealTimeSeconds() - K.RealAt > 0.5) return;
	const float Now = W->GetTimeSeconds();
	WanderEvents25 = MoveTemp(K.Events); WanderEventsBase25 = K.EventsBase;
	WanderAppeared25 = K.Appeared; WanderGone25 = K.Gone; WanderGoneSeen25 = K.GoneSeen; WanderAppearedSeen25 = K.AppearedSeen; WanderNightFades25 = K.NightFades;
	WanderAddFails25 = K.AddFails; WanderSteps25 = K.Steps; WanderPasses25 = K.Passes;
	if (K.Ways.Num() == 0) return;          // (its streets were not made yet: this crowd makes them)
	WanderWays25 = MoveTemp(K.Ways); bWanderPave25 = K.bPave; bWanderFilled25 = K.bFilled; bWanderDormant25 = K.bDormant; WanderKey25 = K.Key;
	WanderBorn25 = K.Born; WanderLeaveAt25 = K.LeaveAt; WanderComeAt25 = K.ComeAt; WanderKeyAt25 = K.KeyAt; WanderReach25 = K.Reach; WanderMid25 = K.Mid;
	WanderInitAt25 = FMath::Clamp(K.InitAt, 0, WanderWays25.Num()); bWanderReady25 = true; WanderNot25.Reset();
	// (the new crowd's own members numbered after the wanderers it takes over: its numbers began at 0 again, and u25c's Heaven read 17 of the
	// crowd's numbers among the wanderers')
	for (const FRDCrowdMember24& O : K.Members) Made = FMath::Max(Made, O.Id + 1);
	int32 Lost = 0;
	for (const FRDCrowdMember24& O : K.Members)
	{
		// (made where it stood, in its own look, with its number: the same member to her and to the tests)
		const int32 Ix = AddMember(Now, false, RDWanderKind25, &O.Pos, O.Look);
		if (Ix < 0) { ++Lost; continue; }
		FRDCrowdMember24& M = Members[Ix];
		USkeletalMeshComponent* Body = M.Body;
		const TArray<TObjectPtr<USkeletalMeshComponent>> Parts = M.Parts;
		const int8 Clip = M.Clip;
		M = O;
		M.Body = Body; M.Parts = Parts; M.Clip = Clip; M.Capsule = -1; M.Band = 255; M.bHidden = false; M.bShadow = false; M.bInst = false;
		RestoreLook(M);
		if (M.FadeDir != 0)
		{
			TArray<USkeletalMeshComponent*> Ps; for (USkeletalMeshComponent* P : M.Parts) Ps.Add(P);
			M.bFadeMats = RDFadeBody24(G->FadeMasters24, M.Body, Ps, M.Fade) > 0;
			if (!M.bFadeMats) M.Fade = M.FadeDir > 0 ? 1.f : 0.f;
		}
		SetClip(M, M.State == 0 && M.FadeDir >= 0 ? 1 : 0);
		PlaceBody(M);
		ApplyBand(M, 0);
	}
	BandPass(Now);
	UE_LOG(LogRDList25h, Log, TEXT("RDWANDER25 %s: the crowd made again, %d wanderers taken over (%d not placed)"), *City, K.Members.Num() - Lost, Lost);
}

// ------------------------------------------------------------------------------------------------ the tests
FString ARDCrowd24::WanderState25() const
{
	const float Hour = Gen.IsValid() ? Gen->CrowdHour24() : -1.f;
	return FString::Printf(TEXT("%d|%d|%d|%d|%d|%d|%d|%.4f|%d|%d|%d|%d|%d|%.2f|%.3f|%d|%d|%d|%u|%d|%d|%s"), RDWanderOn25() ? 1 : 0, WanderWays25.Num(), WanderWant25, WanderLive25,
		WanderFading25, bWanderDormant25 ? 1 : 0, bWanderFilled25 ? 1 : 0, WanderMs25, WanderAppeared25, WanderGone25, WanderGoneSeen25, WanderAppearedSeen25, WanderNightFades25,
		Hour, WanderScale25, WanderAddFails25, WanderEventsBase25 + WanderEvents25.Num(), bWanderReady25 && WanderInitAt25 >= WanderWays25.Num() ? 1 : 0, WanderKey25,
		WanderSteps25, WanderPasses25, WanderNot25.IsEmpty() ? TEXT("made") : *WanderNot25);
}

TArray<FString> ARDCrowd24::WanderLines25() const
{
	TArray<FString> Out;
	TArray<int32> Live; Live.Init(0, WanderWays25.Num());
	for (const FRDCrowdMember24& M : Members) if (M.Kind == RDWanderKind25 && M.FadeDir >= 0 && Live.IsValidIndex(M.Way25)) ++Live[M.Way25];
	for (int32 I = 0; I < WanderWays25.Num(); ++I)
	{
		const FRDWanderWay25& W = WanderWays25[I];
		const FVector A = W.Centre.Num() > 0 ? W.Centre[0] : FVector::ZeroVector, B = W.Centre.Num() > 0 ? W.Centre.Last() : FVector::ZeroVector;
		Out.Add(FString::Printf(TEXT("way|%d|%s|%d|%d|%d|%d|%d|%.0f|%.0f|%.0f|%.0f|%.0f|%s"), I, *W.Name, W.bMain ? 1 : 0, W.Base, W.Want, Live[I], W.Lanes.Num(),
			W.LaneLen.Num() > 0 ? W.LaneLen[W.LaneLen.Num() / 2] : 0.f, A.X, A.Y, B.X, B.Y, W.Why.IsEmpty() ? TEXT("-") : *W.Why));
	}
	const ARDDungeonGenerator* G = Gen.Get();
	for (const FRDCrowdMember24& M : Members)
	{
		if (M.Kind != RDWanderKind25) continue;
		const FString Look = G && G->CrowdLooks24.IsValidIndex(M.Look) ? G->CrowdLooks24[M.Look].Name.ToString() : FString(TEXT("?"));
		Out.Add(FString::Printf(TEXT("m|%d|%d|%d|%d|%d|%.0f|%.0f|%.0f|%.2f|%d|%d|%d|%d|%.1f|%d|%d|%s"), M.Id, M.Way25, M.Lane25, (int32)M.Leg25, (int32)M.State, M.Pos.X, M.Pos.Y, M.Pos.Z,
			M.Fade, (int32)M.FadeDir, (int32)M.Band, M.bHidden ? 1 : 0, M.Trips25, M.Yaw, M.Line.Num(), M.Seg, *Look));
	}
	return Out;
}

TArray<FString> ARDCrowd24::WanderLog25(int32 From) const
{
	TArray<FString> Out;
	for (int32 I = FMath::Max(From - WanderEventsBase25, 0); I < WanderEvents25.Num(); ++I) Out.Add(WanderEvents25[I]);
	return Out;
}

// ================================================================================================ the generator's side (tests)
FString ARDDungeonGenerator::GetWanderState25() const
{
	if (const ARDCrowd24* C = Crowd24.Get()) return C->WanderState25();
	return FString::Printf(TEXT("%d|0|0|0|0|0|0|0.0000|0|0|0|0|0|%.2f|1.000|0|0|0|0|0|0|no crowd"), RDWanderOn25() ? 1 : 0, CrowdHour24());
}

TArray<FString> ARDDungeonGenerator::GetWanderLines25() const
{
	if (const ARDCrowd24* C = Crowd24.Get()) return C->WanderLines25();
	return TArray<FString>();
}

TArray<FString> ARDDungeonGenerator::GetWanderLog25(int32 From) const
{
	if (const ARDCrowd24* C = Crowd24.Get()) return C->WanderLog25(From);
	return TArray<FString>();
}

TArray<FVector> ARDDungeonGenerator::GetWanderWay25(int32 Way, int32 Lane) const
{
	const ARDCrowd24* C = Crowd24.Get();
	if (!C || !C->WanderWays25.IsValidIndex(Way)) return TArray<FVector>();
	const FRDWanderWay25& W = C->WanderWays25[Way];
	if (Lane < 0) return W.Centre;
	return W.Lanes.IsValidIndex(Lane) ? W.Lanes[Lane] : TArray<FVector>();
}

FString ARDDungeonGenerator::WanderPointWhy25(FVector At, float R) const
{
	const ARDSection* S = GetSection(FIntPoint::ZeroValue);
	if (!S) return TEXT("no town");
	const bool bPave = Crowd24 ? Crowd24->bWanderPave25 : TownPlan == 5;
	return S->WanderWhy25(At, R, bPave);
}

void ARDDungeonGenerator::RebuildWander25()
{
	if (Crowd24) Crowd24->WanderReset25();
}
