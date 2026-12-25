// The user's list of 2026-12-09, PR 5: the clutter's foundations (RDClutter26.h; docs/improvements26_plan.md).
#include "RD/RDClutter26.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDTown.h"
#include "RD/RDCrowd24.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Components/DecalComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "ProceduralMeshComponent.h"
#include "PCGComponent.h"
#include "PCGGraph.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Pawn.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "PhysicsEngine/BodySetup.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "CollisionQueryParams.h"
#include "WorldCollision.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDClutter26, Log, All);

// ================================================================================================ switches
static TAutoConsoleVariable<int32> CVarRDClutter26(TEXT("rd.Clutter26"), 1,
	TEXT("The list of 2026-12-09, PR 5: the town's clutter (RDClutter26.cpp) laid by its layers (PRs 6 to 9) and taken away again with 0."), ECVF_Default);
// (0 by default, the PCG gate's rule: in 884 g26a twelve kinds by PCG took 56 s with frames of up to 2.1 s and a kind past its 10 s, against
//  2.7 s and 186 ms by C++; PCG stays the choice to try, behind the switch, until a run shows it under 50 ms a frame)
static TAutoConsoleVariable<int32> CVarRDClutterPcg26(TEXT("rd.ClutterPcg26"), 0,
	TEXT("The clutter's back-end: 1 PCG at run time (a graph a kind, 975 pcg; a kind with no graph, or a graph that fails, laid by C++), 0 the same rules in C++ (the default: PCG measured too slow, 884 clutter26)."), ECVF_Default);
static TAutoConsoleVariable<int32> CVarRDClutterSample26(TEXT("rd.ClutterSample26"), 0,
	TEXT("PR 5's sample: the rule table's sample kinds laid in every town (the test, 884 clutter26)."), ECVF_Default);
static TAutoConsoleVariable<int32> CVarRDClutterFx26(TEXT("rd.ClutterFx26"), 24,
	TEXT("The most clutter effects (smoke, dust, flies, gulls) playing at once, the nearest within 40 m."), ECVF_Default);
static TAutoConsoleVariable<int32> CVarRDClutterDecals26(TEXT("rd.ClutterDecals26"), 400,
	TEXT("The most clutter decals a town (each drawn within 40 m only)."), ECVF_Default);
static TAutoConsoleVariable<int32> CVarRDDecalSurface26(TEXT("rd.DecalSurface26"), 1,
	TEXT("PR 6: a clutter decal laid only where a line along its normal meets a surface within 80 cm, and moved onto it (0: where asked)."), ECVF_Default);
static TAutoConsoleVariable<int32> CVarRDGroundPaint26(TEXT("rd.GroundPaint26"), 1,
	TEXT("The town ground's mud and wetness (M_IV_Ground26's B channel) where the clutter paints it; 0 the old ground."), ECVF_Default);

// (2026-12-23: Graymourne's clutter took one frame of 2.3 s, Brokenspire's 0.6 s: every place asked built a string for every footprint of the
//  town, every zone point measured every lane and door anew, and LayKind read everything laid again at each call. The same questions asked
//  cheaply: what is laid is the same to the bit (884 clutter31))
static TAutoConsoleVariable<int32> CVarRDClutterFast31(TEXT("rd.ClutterFast31"), 1,
	TEXT("The town's clutter laid with its questions asked cheaply (the same clutter); 0 as before 2026-12-23, for comparison."), ECVF_Default);

static TAutoConsoleVariable<float> CVarRDClutterSlice31(TEXT("rd.ClutterSliceMs31"), 6.f,
	TEXT("The milliseconds a frame a town's clutter (its zones and its stands' things) is laid for as the town comes (four times it under the loading cover); 0 all in one frame, as before 2026-12-23."), ECVF_Default);

bool RDClutter26On() { return CVarRDClutter26.GetValueOnGameThread() != 0; }
bool RDClutterPcg26On() { return CVarRDClutterPcg26.GetValueOnGameThread() != 0; }
bool RDClutterSample26On() { return CVarRDClutterSample26.GetValueOnGameThread() != 0; }

namespace
{
	const FIntPoint RDCl26Dir4[4] = { FIntPoint(-1, 0), FIntPoint(1, 0), FIntPoint(0, -1), FIntPoint(0, 1) };          // (ARDSection::FTownBld::DoorSide's order)
	const float RDCl26FxNear = 4000.f, RDCl26FxFar = 4500.f, RDCl26DecalNear = 4000.f, RDCl26SmallCull = 2500.f, RDCl26Cull = 6000.f;
	TWeakObjectPtr<ARDClutter26> GRDCl26Running;

	inline float RDCl26U(uint32 H) { return (float)((H * 2654435761u) >> 8) / 16777216.f; }
	inline uint32 RDCl26H(uint32 A, uint32 B) { return HashCombine(A, B * 0x9E3779B9u + 0x26u); }
	inline float RDCl26Yaw(const FVector& V) { return FMath::RadiansToDegrees(FMath::Atan2(V.Y, V.X)); }
	float RDCl26SegDist(const FVector2D& P, const FVector2D& A, const FVector2D& B)
	{
		const FVector2D Ab = B - A; const double L2 = Ab.SizeSquared();
		const double T = L2 > 1e-4 ? FMath::Clamp(FVector2D::DotProduct(P - A, Ab) / L2, 0.0, 1.0) : 0.0;
		return (float)FVector2D::Distance(P, A + Ab * T);
	}
	// (a place within Margin of a tile's edge moved inward, into the tile it floors to: a solid piece's tile is checked where it is stored,
	//  and a place on the edge read back from its instance's float transform floored to the neighbour (884 r26a: StallSacks and StallCrates
	//  at x -6000, a 300 cm edge, "on a blocked tile", the stand's))
	double RDCl26OffEdge1(double V, double Origin, double M, double Margin)
	{
		const double F = (V - Origin) / M;
		const double In = (F - FMath::FloorToDouble(F)) * M;          // (0 .. M inside the floored tile)
		if (In < Margin) return V + (Margin - In);
		if (M - In < Margin) return V - (Margin - (M - In));
		return V;
	}
	FVector RDCl26OffEdge(const FVector& At, const FVector& Origin, float M, double Margin = 2.0)
	{
		if (M <= 4.0 * Margin) return At;
		return FVector(RDCl26OffEdge1(At.X, Origin.X, M, Margin), RDCl26OffEdge1(At.Y, Origin.Y, M, Margin), At.Z);
	}
}

const TCHAR* RDClutterZoneName26(ERDClutterZone26 Z)
{
	switch (Z)
	{
	case ERDClutterZone26::DockEdge: return TEXT("DockEdge");
	case ERDClutterZone26::WallFoot: return TEXT("WallFoot");
	case ERDClutterZone26::StallSurround: return TEXT("StallSurround");
	case ERDClutterZone26::Doorway: return TEXT("Doorway");
	case ERDClutterZone26::Alley: return TEXT("Alley");
	case ERDClutterZone26::Facade: return TEXT("Facade");
	case ERDClutterZone26::Window: return TEXT("Window");
	case ERDClutterZone26::Square: return TEXT("Square");
	default: return TEXT("Ground");
	}
}

ERDClutterZone26 RDClutterZoneByName26(const FString& Name)
{
	for (int32 I = 0; I < (int32)ERDClutterZone26::Count; ++I)
		if (Name.Equals(RDClutterZoneName26((ERDClutterZone26)I), ESearchCase::IgnoreCase)) return (ERDClutterZone26)I;
	return ERDClutterZone26::Ground;
}

// ================================================================================================ the layers (PRs 6 to 9)
FRDClutterLayer26::FRDClutterLayer26(const TCHAR* InName, int32 InOrder, FFn InFn, FStepFn InStep) : Name(InName), Order(InOrder), Fn(InFn), StepFn(InStep)
{
	All().Add(this);
}

TArray<FRDClutterLayer26*>& FRDClutterLayer26::All()
{
	static TArray<FRDClutterLayer26*> Layers;
	return Layers;
}

// ================================================================================================ the town read (ARDSection)
void ARDSection::Clutter26Zones(TArray<FRDClutterPoint26>& Out) const
{
	if (Type.Num() != N * N || Owner.Num() != N * N) return;
	const float M = TileSize24();
	// (which building stands on each tile)
	TArray<int32> BldAt; BldAt.Init(-1, N * N);
	for (int32 B = 0; B < TownBlds.Num(); ++B)
		for (int32 X = TownBlds[B].Min.X; X < TownBlds[B].Max.X; ++X)
			for (int32 Y = TownBlds[B].Min.Y; Y < TownBlds[B].Max.Y; ++Y)
				if (In(FIntPoint(X, Y))) BldAt[Idx(FIntPoint(X, Y))] = B;
	auto OnPier = [&](const FIntPoint& T) { for (const FIntRect& R : TownPiers) if (R.Contains(T)) return true; return false; };
	auto Add = [&](ERDClutterZone26 Z, const FVector& At, const FVector& OutDir, int32 B)
	{
		FRDClutterPoint26 P; P.Zone = Z; P.At = At; P.Out = OutDir.GetSafeNormal2D(); P.Bld = B;
		P.BldKind = TownBlds.IsValidIndex(B) ? TownBlds[B].Kind : 255;
		Out.Add(P);
	};
	// (points along a tile's edge every 75 cm, the door's own 180 cm left out where Skip)
	auto Edge = [&](ERDClutterZone26 Z, const FVector& Mid, const FVector& Along, const FVector& OutDir, int32 B, float SkipHalf)
	{
		for (int32 K = 0; K < 4; ++K)
		{
			const float O = -M * 0.5f + M * (K + 0.5f) / 4.f;
			if (FMath::Abs(O) < SkipHalf) continue;
			Add(Z, Mid + Along * O, OutDir, B);
		}
	};
	for (int32 X = 0; X < N; ++X)
		for (int32 Y = 0; Y < N; ++Y)
		{
			const FIntPoint T(X, Y);
			if (!IsWalkable(T) || Owner[Idx(T)] != 1000) continue;
			const FVector C = LocalToWorld(T);
			if (TownSquare.Contains(T))
				for (int32 K = 0; K < 4; ++K)
					Add(ERDClutterZone26::Square, C + FVector((K & 1) ? M * 0.25f : -M * 0.25f, (K & 2) ? M * 0.25f : -M * 0.25f, 0.f), FVector(1, 0, 0), -1);
			const bool bPier = OnPier(T);
			for (int32 D = 0; D < 4; ++D)
			{
				const FIntPoint O = T + RDCl26Dir4[D];
				if (!In(O)) continue;
				const FVector Dv(RDCl26Dir4[D].X, RDCl26Dir4[D].Y, 0.f);
				const FVector Along(-Dv.Y, Dv.X, 0.f);
				const FVector Mid = C + Dv * (M * 0.5f);
				// (the harbour's water beyond the edge: a dock's edge, the clutter set back toward the land)
				if (TownHarbour.Area() > 0 && InHarbourWater(O) && !OnPier(O)) { Edge(ERDClutterZone26::DockEdge, Mid, Along, -Dv, -1, 0.f); continue; }
				const int32 B = BldAt[Idx(O)];
				if (B < 0 || bPier) continue;
				const ARDSection::FTownBld& Bd = TownBlds[B];
				const bool bDoorSide = Bd.DoorSide >= 0 && Bd.DoorSide < 4 && RDCl26Dir4[Bd.DoorSide] == FIntPoint(-RDCl26Dir4[D].X, -RDCl26Dir4[D].Y);
				// (the door's tile: a point at each end of its edge, 136 cm off the door's middle (146 cm put the piece 11 cm off the wall's face
				//  at the tile's corner: n26a laid no DoorBits from 246 points; DoorBits stands 60 cm out, its wall_offset 36). The edge's four points every 75 cm with the
				//  door's 120 cm left out kept none (all four within 112 cm: 884 g26a's Doorway 0), and Why keeps anything within 120 cm and the
				//  radius of the door's middle, and 100 cm and the radius of its way's axis, clear)
				if (bDoorSide && O == Bd.DoorTile) { for (const float Sd : { -1.f, 1.f }) Add(ERDClutterZone26::Doorway, Mid + Along * (Sd * (M * 0.5f - 14.f)), -Dv, B); continue; }
				// (a building across the tile too: an alley)
				const FIntPoint Back = T - RDCl26Dir4[D];
				const bool bAlley = In(Back) && BldAt[Idx(Back)] >= 0;
				Edge(bAlley ? ERDClutterZone26::Alley : bDoorSide ? ERDClutterZone26::Facade : ERDClutterZone26::WallFoot, Mid, Along, -Dv, B, 0.f);
			}
		}
	// (the doors whose way out gave no Doorway point, and why: named in the log, so a town whose doors give none says so)
	{
		int32 NDoors = 0, NotIn = 0, NotWalk = 0, NotOpen = 0, NotOurs = 0;
		for (int32 B = 0; B < TownBlds.Num(); ++B)
		{
			const ARDSection::FTownBld& Bd = TownBlds[B];
			if (Bd.DoorSide < 0 || Bd.DoorSide > 3) continue;
			++NDoors;
			const FIntPoint T = Bd.DoorTile + RDCl26Dir4[Bd.DoorSide];
			if (!In(T) || !In(Bd.DoorTile)) ++NotIn;
			else if (!IsWalkable(T)) ++NotWalk;
			else if (Owner[Idx(T)] != 1000) ++NotOpen;
			else if (BldAt[Idx(Bd.DoorTile)] != B) ++NotOurs;
		}
		if (NotIn + NotWalk + NotOpen + NotOurs > 0)
			UE_LOG(LogRDClutter26, Log, TEXT("RDCLUTTER26 doorways: %d doors, %d without a Doorway point (%d off the town, %d before them not walkable, %d not the open ground, %d the door's tile another building's)"),
				NDoors, NotIn + NotWalk + NotOpen + NotOurs, NotIn, NotWalk, NotOpen, NotOurs);
	}
	// (the piers' long sides, the clutter toward the deck's middle)
	for (const FIntRect& R : TownPiers)
	{
		const bool bAlongX = R.Width() >= R.Height();
		const FVector A = LocalToWorld(R.Min) - FVector(M * 0.5f, M * 0.5f, 0.f);
		const FVector Bv = LocalToWorld(R.Max - FIntPoint(1, 1)) + FVector(M * 0.5f, M * 0.5f, 0.f);
		const float Len = bAlongX ? (Bv.X - A.X) : (Bv.Y - A.Y);
		for (float S = 75.f; S < Len - 40.f; S += 75.f)
		{
			if (bAlongX) { Add(ERDClutterZone26::DockEdge, FVector(A.X + S, A.Y, 0.f), FVector(0, 1, 0), -1); Add(ERDClutterZone26::DockEdge, FVector(A.X + S, Bv.Y, 0.f), FVector(0, -1, 0), -1); }
			else { Add(ERDClutterZone26::DockEdge, FVector(A.X, A.Y + S, 0.f), FVector(1, 0, 0), -1); Add(ERDClutterZone26::DockEdge, FVector(Bv.X, A.Y + S, 0.f), FVector(-1, 0, 0), -1); }
		}
	}
	// (behind and beside the square's stands: their front is +X, the keeper's room 310 cm behind, the queue 400 cm before; the back row
	//  130 cm apart, not 150: from a stand at a tile's middle 150 put two of its three points exactly on the tiles' edges (r26a's x -6000))
	for (const ARDSection::FTownSpot& Sp : TownSpots)
	{
		if (Sp.Kind != TS_Stall) continue;
		const FRotator Ry(0.f, Sp.Yaw, 0.f);
		for (int32 K = -1; K <= 1; ++K) Add(ERDClutterZone26::StallSurround, Sp.At + Ry.RotateVector(FVector(-370.f, K * 130.f, 0.f)), Ry.RotateVector(FVector(-1, 0, 0)), Sp.Bld);
		for (int32 Sd = -1; Sd <= 1; Sd += 2)
			for (int32 K = 0; K < 3; ++K) Add(ERDClutterZone26::StallSurround, Sp.At + Ry.RotateVector(FVector(-250.f + K * 150.f, Sd * 230.f, 0.f)), Ry.RotateVector(FVector(0, (float)Sd, 0)), Sp.Bld);
	}
	// (under the windows: on the wall's face, 70 cm under the window's middle (its sill, a guess the kinds can lift))
	for (const FTownWin16& W : TownWindows16)
		Add(ERDClutterZone26::Window, W.At - FVector(0, 0, 70.f), W.Out, W.Bld);
}

FString ARDSection::Clutter26TileWhy(const FVector& P, uint32 Flags) const
{
	const FIntPoint T = WorldToLocal(P);
	if (!In(T) || Type.Num() != N * N) return TEXT("off the town");
	for (const FIntRect& R : TownPiers) if (R.Contains(T)) return (Flags & 2) ? FString() : FString(TEXT("a pier"));
	if (TownHarbour.Area() > 0 && InHarbourWater(T)) return TEXT("the harbour's water");
	if (!IsWalkable(T))
	{
		if (!Blocked.IsValidIndex(Idx(T)) || !Blocked[Idx(T)]) return TEXT("no ground");
		// (a tile blocked for now by list 24's square events or places of work, set out by the hour after the clutter was laid: 884 g26a's
		//  "StallSacks on a blocked tile" behind a stand, at another place in each run)
		if (Event24Blocked.Contains(Idx(T))) return TEXT("a blocked tile (an event's, for now)");
		if (Work24Blocked.Contains(Idx(T))) return TEXT("a blocked tile (a place of work's, for now)");
		return TEXT("a blocked tile");
	}
	if (!Owner.IsValidIndex(Idx(T)) || Owner[Idx(T)] != 1000) return TEXT("not the open ground");
	if (TownBorder.Num() > 2 && !InsideTownBorder(FVector2D(P.X, P.Y))) return TEXT("outside the wall");
	return FString();
}

FString ARDSection::Clutter26FootWhy(const FVector& P, float R) const
{
	const FVector2D Q(P.X, P.Y);
	const bool bFast = CVarRDClutterFast31.GetValueOnGameThread() != 0;
	for (const FFoot& F : TownFeet)
	{
		if (bFast)
		{
			// (out of its circle: no turn, no name asked)
			const double Rr = F.H.X + F.H.Y + 2.0 * R + 1.0;
			if (FVector2D::DistSquared(Q, F.C) > Rr * Rr) continue;
			const FVector2D Df = (Q - F.C).GetRotated(-F.Yaw);
			if (FMath::Abs(Df.X) > F.H.X + R || FMath::Abs(Df.Y) > F.H.Y + R) continue;
		}
		if (F.Name.ToString().StartsWith(TEXT("Clutter26."))) continue;
		const FVector2D D = (Q - F.C).GetRotated(-F.Yaw);
		if (FMath::Abs(D.X) <= F.H.X + R && FMath::Abs(D.Y) <= F.H.Y + R) return FString::Printf(TEXT("a footprint (%s)"), *F.Name.ToString());
	}
	return FString();
}

float ARDSection::Clutter26WaterDist(const FVector& P) const
{
	if (TownHarbour.Area() <= 0 || Type.Num() != N * N) return 1e5f;
	const float M = TileSize24();
	const FIntPoint T = WorldToLocal(P);
	float Best = 1e5f;
	if (CVarRDClutterFast31.GetValueOnGameThread() != 0)
	{
		// (only the harbour's own tiles within the 8 are asked: none for a place far from it)
		const int32 X0 = FMath::Max(T.X - 8, FMath::Max(TownHarbour.Min.X, 0)), X1 = FMath::Min(T.X + 8, FMath::Min(TownHarbour.Max.X, N) - 1);
		const int32 Y0 = FMath::Max(T.Y - 8, FMath::Max(TownHarbour.Min.Y, 0)), Y1 = FMath::Min(T.Y + 8, FMath::Min(TownHarbour.Max.Y, N) - 1);
		float Best2 = 1e10f;
		for (int32 X = X0; X <= X1; ++X)
			for (int32 Y = Y0; Y <= Y1; ++Y)
			{
				const FIntPoint O(X, Y);
				const FVector C = LocalToWorld(O);
				const float Ex = FMath::Max(FMath::Abs(P.X - C.X) - M * 0.5f, 0.f), Ey = FMath::Max(FMath::Abs(P.Y - C.Y) - M * 0.5f, 0.f);
				const float E2 = Ex * Ex + Ey * Ey;
				if (E2 < Best2 && InHarbourWater(O)) Best2 = E2;
			}
		return Best2 < 1e10f ? FMath::Min(Best, FMath::Sqrt(Best2)) : Best;
	}
	for (int32 Dx = -8; Dx <= 8; ++Dx)
		for (int32 Dy = -8; Dy <= 8; ++Dy)
		{
			const FIntPoint O = T + FIntPoint(Dx, Dy);
			if (!In(O) || !InHarbourWater(O)) continue;
			bool bPier = false; for (const FIntRect& R : TownPiers) if (R.Contains(O)) { bPier = true; break; }
			if (bPier) continue;
			const FVector C = LocalToWorld(O);
			const float Ex = FMath::Max(FMath::Abs(P.X - C.X) - M * 0.5f, 0.f), Ey = FMath::Max(FMath::Abs(P.Y - C.Y) - M * 0.5f, 0.f);
			Best = FMath::Min(Best, FMath::Sqrt(Ex * Ex + Ey * Ey));
		}
	return Best;
}

void ARDSection::Clutter26Lanes(TArray<FVector>& A, TArray<FVector>& B, TArray<float>& Half, TArray<uint8>& Kind) const
{
	const float M = TileSize24();
	auto Add = [&](const FVector& P0, const FVector& P1, float H, uint8 K) { A.Add(FVector(P0.X, P0.Y, 0.f)); B.Add(FVector(P1.X, P1.Y, 0.f)); Half.Add(H); Kind.Add(K); };
	// (the straight streets: their middle line, a core 130 cm short of their edges (the square's own rectangle and the wide forecourts left out))
	for (const FIntRect& R : TownRoads)
	{
		const int32 W = R.Width(), H = R.Height();
		if (W <= 0 || H <= 0 || (R.Min == TownSquare.Min && R.Max == TownSquare.Max) || FMath::Min(W, H) > 5) continue;
		const FVector P0 = LocalToWorld(R.Min) - FVector(M * 0.5f, M * 0.5f, 0.f), P1 = LocalToWorld(R.Max - FIntPoint(1, 1)) + FVector(M * 0.5f, M * 0.5f, 0.f);
		if (W <= H) Add(FVector((P0.X + P1.X) * 0.5f, P0.Y, 0.f), FVector((P0.X + P1.X) * 0.5f, P1.Y, 0.f), FMath::Max(W * M * 0.5f - 130.f, 60.f), 0);
		else Add(FVector(P0.X, (P0.Y + P1.Y) * 0.5f, 0.f), FVector(P1.X, (P0.Y + P1.Y) * 0.5f, 0.f), FMath::Max(H * M * 0.5f - 130.f, 60.f), 0);
	}
	// (the earth roads and lanes: their polylines, half their half width the core)
	for (const FTownPath& Pt : TownPaths)
		for (int32 I = 0; I + 1 < Pt.Pts.Num(); ++I)
			Add(FVector(Pt.Pts[I].X, Pt.Pts[I].Y, 0.f), FVector(Pt.Pts[I + 1].X, Pt.Pts[I + 1].Y, 0.f), FMath::Max(Pt.HalfWidth * 0.5f, 60.f), 1);
	// (each door's way out: two tiles straight out of it)
	for (const ARDSection::FTownBld& Bd : TownBlds)
	{
		if (Bd.DoorSide < 0 || Bd.DoorSide > 3) continue;
		const FVector Dv(RDCl26Dir4[Bd.DoorSide].X, RDCl26Dir4[Bd.DoorSide].Y, 0.f);
		const FVector Door = LocalToWorld(Bd.DoorTile) + Dv * (M * 0.5f);
		Add(Door, Door + Dv * (M * 2.f), 90.f, 2);
	}
	// (the piers' middles)
	for (const FIntRect& R : TownPiers)
	{
		const FVector P0 = LocalToWorld(R.Min) - FVector(M * 0.5f, M * 0.5f, 0.f), P1 = LocalToWorld(R.Max - FIntPoint(1, 1)) + FVector(M * 0.5f, M * 0.5f, 0.f);
		if (R.Width() >= R.Height()) Add(FVector(P0.X, (P0.Y + P1.Y) * 0.5f, 0.f), FVector(P1.X, (P0.Y + P1.Y) * 0.5f, 0.f), 90.f, 3);
		else Add(FVector((P0.X + P1.X) * 0.5f, P0.Y, 0.f), FVector((P0.X + P1.X) * 0.5f, P1.Y, 0.f), 90.f, 3);
	}
	// (PR 6: the docks' ways: the ramps' heads, the gangplanks' landings, the piers' roots (4), the quay's way (5); RDClutter26Docks.cpp)
	Clutter26DockLanes(A, B, Half, Kind);
}

void ARDSection::AddClutter26Foot(FName Kind, const FVector& At, float R)
{
	FFoot F; F.C = FVector2D(At.X, At.Y); F.H = FVector2D(R, R); F.Yaw = 0.f; F.bAccess = false;
	F.Name = FName(*(FString(TEXT("Clutter26.")) + Kind.ToString()));
	TownFeet.Add(F);
	CrowdFeetN24 = 0;          // (the crowd's grids read the footprints again)
}

int32 ARDSection::ClearClutter26Feet()
{
	const int32 N0 = TownFeet.RemoveAll([](const FFoot& F) { return F.Name.ToString().StartsWith(TEXT("Clutter26.")); });
	if (N0 > 0) CrowdFeetN24 = 0;
	return N0;
}

// ================================================================================================ ARDClutter26
ARDClutter26::ARDClutter26()
{
	PrimaryActorTick.bCanEverTick = false;
	UBoxComponent* Root = CreateDefaultSubobject<UBoxComponent>(TEXT("Clutter26Root"));
	Root->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Root->SetCanEverAffectNavigation(false);
	Root->SetHiddenInGame(true);
	RootComponent = Root;
}

void ARDClutter26::EndPlay(const EEndPlayReason::Type Reason)
{
	ClearAll();
	if (GRDCl26Running.Get() == this) GRDCl26Running.Reset();
	Super::EndPlay(Reason);
}

ARDClutter26* ARDClutter26::Running26() { return GRDCl26Running.Get(); }

void ARDClutter26::Init(ARDDungeonGenerator* InGen, ARDSection* InSection, uint32 InSeed)
{
	Gen = InGen; Section = InSection; TownSeed = InSeed;
	bModern = InSection && InSection->IsModernTheme26();
	TownName = InGen ? InGen->TownName : FString();
	if (InSection)
	{
		// (the root's box over the town: PCG generates within its actor's bounds)
		const float Half = InSection->TileSize24() * 84.f * 0.5f;
		SetActorLocation(InSection->GetActorLocation());
		if (UBoxComponent* Bx = Cast<UBoxComponent>(RootComponent)) Bx->SetBoxExtent(FVector(Half * 2.f, Half * 2.f, 3000.f));
	}
	GateT = FPlatformTime::Seconds();
	StartBuild31();
}

int32 ARDClutter26::KeyNow31() const
{
	// (PR 7: laid again once the square's crowd stands, its queue places and ways known)
	return ARDDungeonGenerator::CrowdChoice24() * 16 + (Gen.IsValid() && Gen->Crowd24 != nullptr ? 8 : 0) + (RDClutterSample26On() ? 2 : 0) + (RDClutterPcg26On() ? 1 : 0);
}

void ARDClutter26::Build()
{
	StartBuild31();
	FinishBuild31();
}

void ARDClutter26::FinishBuild31()
{
	if (Bld31.bOn) StepBuild31(DBL_MAX);
}

void ARDClutter26::StartBuild31()
{
	ClearAll();
	LaidKey = KeyNow31();
	if (!Section.IsValid() || !Gen.IsValid()) return;
	Points.Reset();
	Bld31.bOn = true;
	Bld31.Started = FPlatformTime::Seconds();
	Bld31.Ls = FRDClutterLayer26::All();
	Bld31.Ls.Sort([](const FRDClutterLayer26& A, const FRDClutterLayer26& B) { return A.Order < B.Order; });
}

bool ARDClutter26::StepBuild31(double Deadline)
{
	// (2026-12-23: the zones and the stands' things were 90 to 160 and 170 to 280 ms of the one frame a town's clutter was laid in. The same
	//  work in the same order, stopped when the frame's share is spent: the zones read, their points' distances, the layers one after another)
	if (!Bld31.bOn) return true;
	FBuild31& B = Bld31;
	const double T0 = FPlatformTime::Seconds();
	auto Over = [&]() { return FPlatformTime::Seconds() >= Deadline; };
	const TCHAR* At = TEXT("zones");
	bool bDone = false;
	if (B.Stage == 0)
	{
		if (ARDSection* S = Section.Get()) S->Clutter26Zones(B.Own);
		B.GatherMs = (FPlatformTime::Seconds() - T0) * 1000.0; B.ZonesMs = B.GatherMs;
		Points.Reserve(B.Own.Num());
		B.Stage = 1;
	}
	if (B.Stage == 1 && !Over())
	{
		const double T1 = FPlatformTime::Seconds();
		while (B.NextPoint < B.Own.Num())
		{
			PointAttrs(B.Own[B.NextPoint]); Points.Add(B.Own[B.NextPoint]); ++B.NextPoint;          // (each keeps its own zone)
			if ((B.NextPoint & 31) == 0 && Over()) break;
		}
		B.ZonesMs += (FPlatformTime::Seconds() - T1) * 1000.0;
		if (B.NextPoint >= B.Own.Num()) { B.Own.Empty(); B.Stage = 2; }
	}
	while (B.Stage == 2 && !Over())
	{
		if (!B.Ls.IsValidIndex(B.Layer)) { B.Stage = 3; break; }
		FRDClutterLayer26* L = B.Ls[B.Layer];
		const double Tl = FPlatformTime::Seconds();
		bool bLaid = true;
		if (L && L->StepFn) bLaid = L->StepFn(*this, Deadline, B.bLayerFirst);
		else if (L && L->Fn) L->Fn(*this);
		B.bLayerFirst = false;
		B.LayerMs += (FPlatformTime::Seconds() - Tl) * 1000.0;
		if (L) At = L->Name;
		if (!bLaid) break;
		if (L) B.LayersMs += FString::Printf(TEXT(", %s %.1f"), L->Name, B.LayerMs);
		++B.Layer; B.bLayerFirst = true; B.LayerMs = 0.0;
	}
	if (B.Stage == 3)
	{
		if (RDClutterSample26On())
			for (const FRDClutterKind26& K : Gen->ClutterKinds26) if (K.bSample && KindHere(K)) RunKind(K.Name, -1);
		bDone = true;
	}
	const double Took = (FPlatformTime::Seconds() - T0) * 1000.0;
	++B.Frames; B.Ms += Took;
	if (Took > B.Longest) { B.Longest = Took; B.LongestAt = At; }
	if (!bDone) return false;
	B.bOn = false;
	BuildLine31 = FString::Printf(TEXT("build31|%.1f|%d|%.1f|%s|%.2f"), B.Ms, B.Frames, B.Longest, *B.LongestAt, FPlatformTime::Seconds() - B.Started);
	TMap<FName, int32> ByKind; for (const FRDClutterLaid26& L : Laid) ByKind.FindOrAdd(L.Kind)++;
	FString S; for (const auto& Kv : ByKind) S += FString::Printf(TEXT(" %s=%d"), *Kv.Key.ToString(), Kv.Value);
	UE_LOG(LogRDClutter26, Log, TEXT("RDCLUTTER26 %s: %d points, %d layers, %d laid (%d queued for PCG), %d decals, %d effects, %d refused, %.1f ms in %d frames over %.1f s, the longest %.1f ms (%s) (the zones %.1f, read in %.1f%s):%s"),
		*TownName, Points.Num(), B.Ls.Num(), Laid.Num(), PcgQueue.Num(), Decals.Num(), Fxs.Num(), Refused, B.Ms, B.Frames, FPlatformTime::Seconds() - B.Started, B.Longest, *B.LongestAt, B.ZonesMs, B.GatherMs, *B.LayersMs, *S);
	return true;
}

void ARDClutter26::ClearAll()
{
	Bld31 = FBuild31();          // (a build under way is let go)
	for (auto& Kv : Hisms) if (Kv.Value) Kv.Value->DestroyComponent();
	Hisms.Empty();
	Laid.Empty();
	LaidCells31.Empty(); LaidKinds31.Empty(); LaidRead31 = 0;
	for (FDecal& D : Decals) if (D.C.IsValid()) D.C->DestroyComponent();
	Decals.Empty();
	for (FFx& F : Fxs) if (F.C.IsValid()) F.C->DestroyComponent();
	Fxs.Empty();
	// (the ground's paint undone, its material put back)
	if (UProceduralMeshComponent* G = GroundMesh.Get())
	{
		if (Painted.Num() > 0)
		{
			int32 Base = 0;
			for (int32 Si = 0; Si < G->GetNumSections(); ++Si)
			{
				FProcMeshSection* Sec = G->GetProcMeshSection(Si);
				if (!Sec) continue;
				for (int32 V = 0; V < Sec->ProcVertexBuffer.Num(); ++V)
					if (const uint8* Was = Painted.Find(Base + V)) Sec->ProcVertexBuffer[V].Color.B = *Was;
				Base += Sec->ProcVertexBuffer.Num();
			}
			G->MarkRenderStateDirty();
		}
		if (GroundMatWas.IsValid()) G->SetMaterial(0, GroundMatWas.Get());
	}
	Painted.Empty(); GroundMatWas.Reset(); bGroundDirty = false;
	if (ARDSection* S = Section.Get()) S->ClearClutter26Feet();
	PcgQueue.Empty();
	if (GRDCl26Running.Get() == this) GRDCl26Running.Reset();
	Refused = 0; Candidates = 0; RefusedWhy.Empty(); RefusedByKind.Empty();
}

int32 ARDClutter26::GatherZones()
{
	Points.Reset();
	if (ARDSection* S = Section.Get())
	{
		TArray<FRDClutterPoint26> Own;
		S->Clutter26Zones(Own);
		AddZone(ERDClutterZone26::Ground, Own);          // (each keeps its own zone)
	}
	return Points.Num();
}

int32 ARDClutter26::AddZone(ERDClutterZone26 Zone, const TArray<FRDClutterPoint26>& Pts)
{
	int32 Added = 0;
	for (FRDClutterPoint26 P : Pts)
	{
		if (Zone != ERDClutterZone26::Ground && P.Zone == ERDClutterZone26::Ground) P.Zone = Zone;
		PointAttrs(P);
		Points.Add(P); ++Added;
	}
	return Added;
}

int32 ARDClutter26::AddZoneSegment(ERDClutterZone26 Zone, const FVector& A, const FVector& B, const FVector& Out, int32 Bld, float Step)
{
	TArray<FRDClutterPoint26> Pts;
	const float L = FVector::Dist2D(A, B);
	const int32 Nn = FMath::Max(1, FMath::FloorToInt(L / FMath::Max(Step, 10.f)));
	for (int32 I = 0; I < Nn; ++I)
	{
		FRDClutterPoint26 P; P.Zone = Zone; P.At = FMath::Lerp(A, B, (I + 0.5f) / Nn); P.Out = Out.GetSafeNormal2D(); P.Bld = Bld;
		Pts.Add(P);
	}
	return AddZone(Zone, Pts);
}

int32 ARDClutter26::AddZonePoints(ERDClutterZone26 Zone, const TArray<FVector>& At, const TArray<FVector>& Out, int32 Bld)
{
	TArray<FRDClutterPoint26> Pts;
	for (int32 I = 0; I < At.Num(); ++I)
	{
		FRDClutterPoint26 P; P.Zone = Zone; P.At = At[I]; P.Out = Out.IsValidIndex(I) ? Out[I].GetSafeNormal2D() : FVector::ForwardVector; P.Bld = Bld;
		Pts.Add(P);
	}
	return AddZone(Zone, Pts);
}

void ARDClutter26::PointAttrs(FRDClutterPoint26& P) const
{
	const ARDSection* S = Section.Get();
	if (!S) return;
	if (S->TownBlds.IsValidIndex(P.Bld)) P.BldKind = S->TownBlds[P.Bld].Kind;
	P.DWater = S->Clutter26WaterDist(P.At);
	// (the lanes' cores, read once a town)
	static TWeakObjectPtr<const ARDSection> LaneOf; static TArray<FVector> La, Lb; static TArray<float> Lh; static TArray<uint8> Lk; static int32 LaneBlds = -1; static TArray<FVector> Doors;
	if (LaneOf.Get() != S || LaneBlds != S->TownBlds.Num()) { La.Reset(); Lb.Reset(); Lh.Reset(); Lk.Reset(); S->Clutter26Lanes(La, Lb, Lh, Lk); LaneOf = S; LaneBlds = S->TownBlds.Num();
		Doors.Reset();
		for (const ARDSection::FTownBld& Bd : S->TownBlds)
			if (Bd.DoorSide >= 0 && Bd.DoorSide <= 3) Doors.Add(S->LocalToWorld(Bd.DoorTile) + FVector(RDCl26Dir4[Bd.DoorSide].X, RDCl26Dir4[Bd.DoorSide].Y, 0.f) * (S->TileSize24() * 0.5f));
	}
	const FVector2D Q(P.At.X, P.At.Y);
	P.DPath = 1e5f;
	const bool bFast = CVarRDClutterFast31.GetValueOnGameThread() != 0;
	for (int32 I = 0; I < La.Num(); ++I)
	{
		if (bFast)
		{
			// (a lane whose box is farther than the best so far cannot be nearer: no root taken)
			const double Need = (double)P.DPath + Lh[I] + 1.0;
			if (Need <= 0.0) continue;
			const double Bx = FMath::Max3(FMath::Min(La[I].X, Lb[I].X) - Q.X, Q.X - FMath::Max(La[I].X, Lb[I].X), 0.0);
			const double By = FMath::Max3(FMath::Min(La[I].Y, Lb[I].Y) - Q.Y, Q.Y - FMath::Max(La[I].Y, Lb[I].Y), 0.0);
			if (Bx * Bx + By * By > Need * Need) continue;
		}
		P.DPath = FMath::Min(P.DPath, RDCl26SegDist(Q, FVector2D(La[I].X, La[I].Y), FVector2D(Lb[I].X, Lb[I].Y)) - Lh[I]);
	}
	P.DStall = 1e5f;
	for (const ARDSection::FTownSpot& Sp : S->TownSpots) if (Sp.Kind == TS_Stall) P.DStall = FMath::Min(P.DStall, (float)FVector::Dist2D(Sp.At, P.At));
	P.DDoor = 1e5f;
	for (const FVector& Door : Doors) P.DDoor = FMath::Min(P.DDoor, (float)FVector::Dist2D(Door, P.At));
	P.Hash = RDCl26H(TownSeed, HashCombine(GetTypeHash(FIntPoint(FMath::RoundToInt(P.At.X / 10.f), FMath::RoundToInt(P.At.Y / 10.f))), (uint32)P.Zone));
}

// ================================================================================================ the rules
const FRDClutterKind26* ARDClutter26::FindKind(FName Kind) const
{
	if (const ARDDungeonGenerator* G = Gen.Get()) for (const FRDClutterKind26& K : G->ClutterKinds26) if (K.Name == Kind) return &K;
	return nullptr;
}

bool ARDClutter26::KindHere(const FRDClutterKind26& K) const
{
	if ((K.Era == 1 && bModern) || (K.Era == 2 && !bModern)) return false;
	if (K.Towns.Num() > 0 && !K.Towns.ContainsByPredicate([&](const FString& T) { return T.Equals(TownName, ESearchCase::IgnoreCase); })) return false;
	return true;
}

uint32 ARDClutter26::ZoneMask(const FRDClutterKind26& K)
{
	uint32 M = 0;
	for (const FName& Z : K.Zones) M |= 1u << (uint32)RDClutterZoneByName26(Z.ToString());
	return M;
}

bool ARDClutter26::PointFor(const FRDClutterKind26& K, const FRDClutterPoint26& P, uint32 Mask) const
{
	if (!(Mask & (1u << (uint32)P.Zone))) return false;
	if (K.BldKinds.Num() > 0 && P.BldKind != 255 && !K.BldKinds.ContainsByPredicate([&](const FString& S) { return S.Equals(RDTownKindName(P.BldKind), ESearchCase::IgnoreCase); })) return false;
	if (!K.bFlat && P.DPath < K.PathClear) return false;
	return true;
}

float ARDClutter26::PointDensity(const FRDClutterKind26& K, const FRDClutterPoint26& P) const
{
	float D = K.Density;
	if (K.WaterNear > 0.f && P.DWater < K.WaterNear) D *= FMath::Lerp(K.WaterBoost, 1.f, FMath::Clamp(P.DWater / K.WaterNear, 0.f, 1.f));
	if (K.PathSoft > 0.f) D *= FMath::Lerp(0.2f, 1.f, FMath::Clamp((P.DPath - K.PathClear) / K.PathSoft, 0.f, 1.f));
	if (K.StallNear > 0.f && P.DStall < K.StallNear) D *= FMath::Lerp(K.StallBoost, 1.f, FMath::Clamp(P.DStall / K.StallNear, 0.f, 1.f));
	if (K.DoorNear > 0.f && P.DDoor < K.DoorNear) D *= FMath::Lerp(K.DoorBoost, 1.f, FMath::Clamp(P.DDoor / K.DoorNear, 0.f, 1.f));
	return FMath::Clamp(D, 0.f, 1.f);
}

FTransform ARDClutter26::PointXf(const FRDClutterKind26& K, const FRDClutterPoint26& P) const
{
	const bool bWall = P.Zone == ERDClutterZone26::WallFoot || P.Zone == ERDClutterZone26::Facade || P.Zone == ERDClutterZone26::Doorway || P.Zone == ERDClutterZone26::Alley
		|| P.Zone == ERDClutterZone26::Window || P.Zone == ERDClutterZone26::DockEdge || P.Zone == ERDClutterZone26::StallSurround;
	FVector At = P.At + (bWall ? P.Out * (K.WallOffset + (K.bOnWall ? 0.f : K.Radius)) : FVector::ZeroVector);
	if (!K.bOnWall) At.Z = 0.f;
	const float Yaw = K.bFaceOut ? RDCl26Yaw(P.Out) : 0.f;
	return FTransform(FRotator(0.f, Yaw, 0.f), At, FVector::OneVector);
}

float ARDClutter26::ShareNow() const
{
	const ARDDungeonGenerator* G = Gen.Get();
	return G ? G->ClutterShareNow24() : 1.f;
}

FString ARDClutter26::Why(const FVector& P, float R, uint32 Flags) const
{
	const ARDSection* S = Section.Get();
	if (!S) return TEXT("no town");
	FString W = S->Clutter26TileWhy(P, Flags);
	if (!W.IsEmpty()) return W;
	W = S->Clutter26FootWhy(P, R);
	if (!W.IsEmpty()) return W;
	const FVector2D Q(P.X, P.Y);
	const float M = S->TileSize24();
	for (const ARDSection::FTownSpot& Sp : S->TownSpots)
	{
		const float D = FVector::Dist2D(Sp.At, P);
		if (D > 1200.f) continue;
		if (Sp.Kind == TS_Stall)
		{
			const FVector2D Dd = (Q - FVector2D(Sp.At.X, Sp.At.Y)).GetRotated(-Sp.Yaw);
			if (Dd.X <= 400.f + R && Dd.X >= -310.f - R && FMath::Abs(Dd.Y) <= 170.f + R) return TEXT("a stand or its front");
			continue;
		}
		const float Need = Sp.Kind == TS_Fountain ? 600.f : Sp.Kind == TS_Well ? 300.f : (Sp.Kind == TS_Circle || Sp.Kind == TS_Rune) ? 220.f : 80.f;
		if (D < Need + R) return FString::Printf(TEXT("a spot (%s)"), *RDTownSpotName(Sp.Kind));
	}
	for (const auto& Po : S->TownPosts) if (FVector::Dist2D(Po.At, P) < 90.f + R) return TEXT("a post");
	for (const auto& Wk : S->TownWorks) if (FVector::Dist2D(Wk.At, P) < 100.f + R) return FString::Printf(TEXT("a place of work (%s)"), *Wk.Kind.ToString());
	const FIntPoint T = S->WorldToLocal(P);
	for (const ARDSection::FTownBld& Bd : S->TownBlds)
	{
		if (Bd.DoorSide < 0 || Bd.DoorSide > 3) continue;
		const FIntPoint Od = RDCl26Dir4[Bd.DoorSide];
		const FVector Door = S->LocalToWorld(Bd.DoorTile) + FVector(Od.X, Od.Y, 0.f) * (M * 0.5f);
		const float Dd = FVector::Dist2D(Door, P);
		if (Dd > 900.f) continue;
		// (a door's way: the tile before it for anything solid, 120 cm round its middle for anything)
		if (!(Flags & 1) && T == Bd.DoorTile + Od && FVector::DotProduct(P - Door, FVector(Od.X, Od.Y, 0.f)) < 250.f && FMath::Abs(FVector::DotProduct(P - Door, FVector(-Od.Y, Od.X, 0.f))) < 100.f + R) return TEXT("before a door");
		if (Dd < 120.f + R) return TEXT("beside a door");
	}
	return FString();
}

int32 ARDClutter26::RunKind(FName Kind, int32 Backend, uint32 Mask, int32 Max)
{
	const FRDClutterKind26* K = FindKind(Kind);
	if (!K) { UE_LOG(LogRDClutter26, Warning, TEXT("RDCLUTTER26 no kind %s"), *Kind.ToString()); return 0; }
	if (!KindHere(*K)) return 0;
	if (Mask == 0) Mask = ZoneMask(*K);
	if (Max < 0) Max = K->Max;
	const bool bPcg = Backend < 0 ? RDClutterPcg26On() : Backend == 1;
	if (bPcg)
	{
		if (!K->Graph)
		{
			const int32 Nn = RunCpp(*K, Mask, Max);
			if (Runs.Num() > 0) Runs.Last().Fallback = TEXT("no graph (975 pcg)");
			return Nn;
		}
		FPcgJob J; J.Kind = Kind; J.Mask = Mask; J.Max = Max; J.Asked = FPlatformTime::Seconds();
		PcgQueue.Add(J);
		return 0;
	}
	return RunCpp(*K, Mask, Max);
}

int32 ARDClutter26::RunCpp(const FRDClutterKind26& K, uint32 Mask, int32 Max)
{
	const double T0 = FPlatformTime::Seconds();
	FRun Run; Run.Kind = K.Name; Run.Backend = 0;
	const uint32 Kh = KindHash(K.Name);
	struct FC { int32 I; float Score; };
	TArray<FC> Kept;
	// (the points dropped before the lay counted by kind and reason too (p26a: DoorBits 250 points, 0 kept, no reason said))
	auto Drop = [&](const TCHAR* Why) { RefusedByKind.FindOrAdd(K.Name.ToString() + TEXT("|") + Why)++; };
	float MaxD = 0.f;
	for (int32 I = 0; I < Points.Num(); ++I)
	{
		const FRDClutterPoint26& P = Points[I];
		if (!PointFor(K, P, Mask))
		{
			if (Mask & (1u << (uint32)P.Zone))
			{
				if (!K.bFlat && P.DPath < K.PathClear) Drop(TEXT("pre: within path_clear of a lane"));
				else Drop(TEXT("pre: its building's kind"));
			}
			continue;
		}
		++Run.Points;
		// (PCG's attribute noise times the density, then the density filter at the threshold)
		const float Dn = PointDensity(K, P);
		MaxD = FMath::Max(MaxD, Dn);
		const float U = RDCl26U(RDCl26H(Kh, P.Hash));
		const float Score = Dn * U;
		if (Score >= K.Threshold && Score > 0.f) { Kept.Add({ I, Score }); continue; }
		if (Dn < K.Threshold) Drop(TEXT("pre: density under the threshold"));
		else Drop(TEXT("pre: the noise under the threshold"));
	}
	if (Run.Points > 0 && MaxD < K.Threshold)
		UE_LOG(LogRDClutter26, Warning, TEXT("RDCLUTTER26 %s: the densest of its %d points is %.3f, under its threshold %.3f: none can be kept"), *K.Name.ToString(), Run.Points, MaxD, K.Threshold);
	Run.Kept = Kept.Num();
	// (self-pruning: the higher first, none within Prune of one kept)
	Kept.Sort([](const FC& A, const FC& B) { return A.Score > B.Score; });
	TArray<FVector> Taken; TArray<FRDClutterLayIn26> In;
	for (const FC& C : Kept)
	{
		const FRDClutterPoint26& P = Points[C.I];
		bool bNear = false;
		for (const FVector& T : Taken) if (FVector::DistSquared2D(T, P.At) < FMath::Square(K.Prune)) { bNear = true; break; }
		if (bNear) { Drop(TEXT("pre: pruned within prune of one kept")); continue; }
		Taken.Add(P.At);
		// (the turn and scale jitter, as PCG's transform node)
		const uint32 H = RDCl26H(Kh ^ 0x7A11u, P.Hash);
		FTransform Xf = PointXf(K, P);
		const float Yaw = Xf.Rotator().Yaw + (RDCl26U(H) - 0.5f) * 2.f * K.YawJitter;
		const float Sc = FMath::Lerp(K.Scale.X, K.Scale.Y, RDCl26U(H ^ 0x51CAu));
		Xf.SetRotation(FRotator(0.f, Yaw, 0.f).Quaternion()); Xf.SetScale3D(FVector(Sc));
		FRDClutterLayIn26 L; L.Xf = Xf; L.Hash = P.Hash; L.DWater = P.DWater; L.Zone = P.Zone; L.Bld = P.Bld;
		In.Add(L);
	}
	Run.Pruned = In.Num();
	Run.Laid = LayKind(K, In, 0, Max);
	Run.Ms = (FPlatformTime::Seconds() - T0) * 1000.0; Run.Frames = 1; Run.MaxFrameMs = Run.Ms;
	Runs.Add(Run);
	return Run.Laid;
}

int32 ARDClutter26::LayKind(const FRDClutterKind26& K, const TArray<FRDClutterLayIn26>& In, uint8 Backend, int32 Max)
{
	ARDSection* S = Section.Get();
	ARDDungeonGenerator* G = Gen.Get();
	UWorld* W = GetWorld();
	if (!S || !G || !W) return 0;
	const float Share = ShareNow();
	const bool bFast = CVarRDClutterFast31.GetValueOnGameThread() != 0;
	int32 Have = 0;
	// (what is laid already, by 4 m cells, for the apart rule: kept with Laid (rd.ClutterFast31), CellsNow this call's own places)
	TMap<FIntPoint, TArray<int32>> CellsNow;
	auto CellOf = [](const FVector& P) { return FIntPoint(FMath::FloorToInt(P.X / 400.f), FMath::FloorToInt(P.Y / 400.f)); };
	if (bFast) { ReadLaid31(); Have = LaidKinds31.FindRef(K.Name); }
	else
	{
		for (const FRDClutterLaid26& L : Laid) if (L.Kind == K.Name && !L.Piece.ToString().StartsWith(TEXT("pile:"))) ++Have;
		for (int32 I = 0; I < Laid.Num(); ++I) if (Laid[I].R > 0.f) CellsNow.FindOrAdd(CellOf(Laid[I].At)).Add(I);
	}
	auto Refuse = [&](const TCHAR* Why) { ++Refused; RefusedWhy.FindOrAdd(FName(Why))++; RefusedByKind.FindOrAdd(K.Name.ToString() + TEXT("|") + Why)++; };
	FCollisionQueryParams Qp(SCENE_QUERY_STAT(RDClutter26), false, this);
	FCollisionObjectQueryParams Op; Op.AddObjectTypesToQuery(ECC_WorldStatic);
	const uint32 Kh = KindHash(K.Name);
	int32 Made = 0;
	for (const FRDClutterLayIn26& L : In)
	{
		if (Max > 0 && Have + Made >= Max) break;
		++Candidates;
		// (the Crowd line's share, by a hash of its own: the same places kept at every share, more of them at a higher)
		if (RDCl26U(RDCl26H(Kh ^ 0x5A26u, L.Hash)) >= Share) { Refuse(TEXT("the share")); continue; }
		FVector At = L.Xf.GetLocation();
		// (a solid piece's tile is decided where it will be stored: off a tile's edge by 2 cm, into the tile its place floors to, before Why
		//  checks that tile; the stored transform below takes this At)
		if (K.bSolid && !K.bFlat && !K.bOnWall) At = RDCl26OffEdge(At, S->GetActorLocation(), S->TileSize24());
		if (!K.bOnWall) At.Z = S->CrowdGroundZ24(FVector2D(At.X, At.Y));
		const float Sc = FMath::Max((float)L.Xf.GetScale3D().X, 0.01f);
		// (a pile now and then in its stead: its radius the pile's)
		const FRDClutterPile26* Pile = nullptr;
		if (K.PileChance > 0.f && K.Piles.Num() > 0 && RDCl26U(RDCl26H(Kh ^ 0x9113u, L.Hash)) < K.PileChance)
		{
			TArray<const FRDClutterPile26*> Can;
			for (const FRDClutterPile26& Pd : G->ClutterPiles26)
				for (const FName& Want : K.Piles)
				{
					const FString Ws = Want.ToString();
					if (Ws.EndsWith(TEXT("*")) ? Pd.Id.ToString().StartsWith(Ws.LeftChop(1)) : Pd.Id == Want) { Can.Add(&Pd); break; }
				}
			if (Can.Num() > 0) Pile = Can[RDCl26H(Kh ^ 0x1D3u, L.Hash) % (uint32)Can.Num()];
		}
		// (the list of 2026-12-24: its whole circle off the harbour's water, or its kind's single piece in its stead)
		if (Pile && K.Pieces.Num() > 0 && RDPileFoot31On())
			for (int32 Qi = 0; Qi < 12; ++Qi)
			{
				const float An = Qi * (UE_TWO_PI / 12.f);
				if (S->IsHarbourWaterTile(S->WorldToLocal(At + FVector(FMath::Cos(An), FMath::Sin(An), 0.f) * (Pile->Radius - 10.f)))) { Pile = nullptr; break; }
			}
		const float R = Pile ? Pile->Radius : K.Radius * Sc;
		// (and a single piece's own circle)
		if (!Pile && !K.bFlat && !K.bOnWall && RDPileFoot31On())
		{
			bool bWet = false;
			for (int32 Qi = 0; Qi < 8 && !bWet; ++Qi)
			{
				const float An = Qi * (UE_TWO_PI / 8.f);
				bWet = S->IsHarbourWaterTile(S->WorldToLocal(At + FVector(FMath::Cos(An), FMath::Sin(An), 0.f) * (R * 0.8f)));
			}
			if (bWet) { Refuse(TEXT("over the water")); continue; }
		}
		const uint32 Flags = (K.bFlat ? 1u : 0u) | (L.Zone == ERDClutterZone26::DockEdge ? 2u : 0u) | (K.bOnWall ? 4u : 0u);
		const FString Wy = Why(At, K.bFlat ? R * 0.3f : R, Flags);
		if (!Wy.IsEmpty()) { Refuse(*Wy.Left(40)); continue; }
		// (apart from what the clutter laid)
		bool bNear = false;
		const FIntPoint C0 = CellOf(At);
		for (int32 Dx = -1; Dx <= 1 && !bNear; ++Dx)
			for (int32 Dy = -1; Dy <= 1 && !bNear; ++Dy)
			{
				if (const TArray<int32>* Ci = CellsNow.Find(C0 + FIntPoint(Dx, Dy)))
					for (int32 I : *Ci) if (FVector::Dist2D(Laid[I].At, At) < Laid[I].R + R + K.Gap) { bNear = true; break; }
				if (bNear || !bFast) continue;
				if (const TArray<int32>* Ci = LaidCells31.Find(C0 + FIntPoint(Dx, Dy)))
					for (int32 I : *Ci) if (FVector::Dist2D(Laid[I].At, At) < Laid[I].R + R + K.Gap) { bNear = true; break; }
			}
		if (bNear && !K.bFlat) { Refuse(TEXT("apart")); continue; }
		// (clear of what the world has built there: walls, the town's own things, list 24's clutter)
		if (K.bSolid && !K.bFlat && !K.bOnWall)
		{
			const FVector Half(R * 0.8f, R * 0.8f, FMath::Max(R - 6.f, 5.f));
			if (W->OverlapAnyTestByObjectType(At + FVector(0, 0, Half.Z + 8.f), FQuat::Identity, Op, FCollisionShape::MakeBox(Half), Qp)) { Refuse(TEXT("something stands there")); continue; }
		}
		// (its look: the tint's blend, brightness, wear; wet near the water)
		const uint32 Hd = RDCl26H(Kh ^ 0xDA7Au, L.Hash);
		const float Wet = (K.WetNear > 0.f && L.DWater < K.WetNear) ? FMath::Max(K.WetBase, 1.f - L.DWater / K.WetNear) : K.WetBase;
		const FVector4f Data(FMath::Lerp(K.Tint.X, K.Tint.Y, RDCl26U(Hd)), FMath::Lerp(K.Bright.X, K.Bright.Y, RDCl26U(Hd ^ 0xB1u)),
			FMath::Lerp(K.Wear.X, K.Wear.Y, RDCl26U(Hd ^ 0xE4u)), FMath::Clamp(Wet, 0.f, 1.f));
		const FTransform Xf(L.Xf.GetRotation(), At, FVector(Sc));
		float Top = 0.f;
		if (Pile) { if (LayPile(Pile->Id, Xf, Data, K.Name, L.Zone) <= 0) { Refuse(TEXT("no pile")); continue; } Top = Pile->Height; }
		else if (K.Pieces.Num() > 0)
		{
			const FName Pc = K.Pieces[RDCl26H(Kh ^ 0x91ECu, L.Hash) % (uint32)K.Pieces.Num()];
			FRDClutterLaid26 Rec; Rec.Kind = K.Name; Rec.Piece = Pc; Rec.At = At; Rec.Yaw = Xf.Rotator().Yaw; Rec.R = K.bFlat ? 0.f : R;
			Rec.bSolid = K.bSolid; Rec.bSmall = K.bSmall; Rec.Backend = Backend; Rec.Data = Data; Rec.Zone = L.Zone;
			if (const FRDPiece* P = G->Piece(Pc)) { Top = P->Size.Z * Sc; Rec.Top = Top; }
			if (LayInstance(Pc, Xf, Data, Rec) < 0) { Refuse(TEXT("no piece")); continue; }
		}
		else
		{
			// (a mark only: a decal, an effect or the ground's paint at the place)
			FRDClutterLaid26 Rec; Rec.Kind = K.Name; Rec.Piece = FName(TEXT("mark")); Rec.At = At; Rec.R = 0.f; Rec.Backend = Backend; Rec.Data = Data; Rec.Zone = L.Zone;
			Laid.Add(Rec);
		}
		if (!K.Decal.IsNone() && RDCl26U(RDCl26H(Kh ^ 0xDECu, L.Hash)) < K.DecalChance)
		{
			const FRDClutterDecal26* Dd = G->ClutterDecals26.FindByPredicate([&](const FRDClutterDecal26& X) { return X.Name == K.Decal; });
			const float Size = Dd ? FMath::Lerp(Dd->Size.X, Dd->Size.Y, RDCl26U(Hd ^ 0x5123u)) : 200.f;
			if (Dd && Dd->bWall && L.Zone != ERDClutterZone26::Square) AddDecal(K.Decal, L.Xf.GetLocation() - L.Xf.GetRotation().GetForwardVector() * (K.WallOffset + K.Radius) + FVector(0, 0, At.Z + Size * 0.5f), L.Xf.GetRotation().GetForwardVector(), Size, RDCl26U(Hd ^ 0x77u) * 360.f);
			else AddDecal(K.Decal, At, FVector::UpVector, Size, RDCl26U(Hd ^ 0x77u) * 360.f);
		}
		if (!K.Fx.IsNone() && RDCl26U(RDCl26H(Kh ^ 0xF0Fu, L.Hash)) < K.FxChance) AddFx(K.Fx, At + FVector(0, 0, Top));
		if (K.Paint > 0.f) AddGroundPaint(At, K.Paint, K.PaintStrength);
		if (K.bSolid && !K.bFlat && !K.bOnWall) S->AddClutter26Foot(K.Name, At, R);
		if (!K.bFlat && R > 0.f) CellsNow.FindOrAdd(CellOf(At)).Add(Laid.Num() - 1);
		++Made;
	}
	return Made;
}

void ARDClutter26::ReadLaid31()
{
	if (LaidRead31 > Laid.Num()) { LaidCells31.Empty(); LaidKinds31.Empty(); LaidRead31 = 0; }
	for (; LaidRead31 < Laid.Num(); ++LaidRead31)
	{
		const FRDClutterLaid26& L = Laid[LaidRead31];
		if (L.R > 0.f) LaidCells31.FindOrAdd(FIntPoint(FMath::FloorToInt(L.At.X / 400.f), FMath::FloorToInt(L.At.Y / 400.f))).Add(LaidRead31);
		if (!L.Piece.ToString().StartsWith(TEXT("pile:"))) LaidKinds31.FindOrAdd(L.Kind)++;
	}
}

int32 ARDClutter26::LayInstance(FName Piece, const FTransform& Xf, const FVector4f& Data, const FRDClutterLaid26& Rec)
{
	ARDDungeonGenerator* G = Gen.Get();
	const FRDPiece* P = G ? G->Piece(Piece) : nullptr;
	if (!P || !P->Mesh) return -1;
	const FTransform World = P->Adjust * Xf;
	if (!RDLaySane23(World.GetLocation(), World.GetScale3D())) return -1;
	TObjectPtr<UHierarchicalInstancedStaticMeshComponent>* Found = Hisms.Find(Piece);
	UHierarchicalInstancedStaticMeshComponent* C = Found ? Found->Get() : nullptr;
	if (!C)
	{
		C = NewObject<UHierarchicalInstancedStaticMeshComponent>(this);
		C->SetStaticMesh(P->Mesh);
		// (the pack's materials swapped for 975 kit's copies with MF_Clutter26, slot by slot; the piece's own on slot 0 first)
		for (int32 Si = 0; Si < P->Mesh->GetStaticMaterials().Num(); ++Si)
		{
			UMaterialInterface* Mi = P->Mesh->GetMaterial(Si);
			if (const TObjectPtr<UMaterialInterface>* Cp = Mi ? G->ClutterMats26.Find(Mi) : nullptr) if (*Cp) C->SetMaterial(Si, *Cp);
		}
		if (P->Material) C->SetMaterial(0, P->Material);
		C->SetMobility(EComponentMobility::Movable);
		C->SetupAttachment(RootComponent);
		C->SetCanEverAffectNavigation(false);
		C->ComponentTags.Add(FName(TEXT("RDClutter26")));
		C->NumCustomDataFloats = 4;
		// (small pieces cast no shadow and fade out from 25 m; the others from 60 m)
		if (Rec.bSmall) C->SetCastShadow(false);
		const float Cull = P->CullDistance > 0.f ? P->CullDistance : Rec.bSmall ? RDCl26SmallCull : RDCl26Cull;
		C->SetCullDistances((int32)(Cull * 0.8f), (int32)Cull);
		if (Rec.bSolid && P->bCollision && !Rec.bSmall)
		{
			C->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			C->SetCollisionObjectType(ECC_WorldStatic);
			C->SetCollisionResponseToAllChannels(ECR_Block);
			C->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		}
		else C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->RegisterComponent();
		Hisms.Add(Piece, C);
	}
	const int32 I = C->AddInstance(World, true);
	if (I < 0) return -1;
	C->SetCustomDataValue(I, 0, Data.X, false);
	C->SetCustomDataValue(I, 1, Data.Y, false);
	C->SetCustomDataValue(I, 2, Data.Z, false);
	C->SetCustomDataValue(I, 3, Data.W, true);
	Laid.Add(Rec);
	return I;
}

int32 ARDClutter26::LayPile(FName Design, const FTransform& At, const FVector4f& Data, FName Kind, ERDClutterZone26 Zone)
{
	ARDDungeonGenerator* G = Gen.Get();
	const FRDClutterPile26* Pd = G ? G->ClutterPiles26.FindByPredicate([&](const FRDClutterPile26& X) { return X.Id == Design; }) : nullptr;
	if (!Pd) return 0;
	int32 Nn = 0;
	const FTransform Base(At.GetRotation(), At.GetLocation(), FVector::OneVector);
	for (int32 I = 0; I < Pd->Pieces.Num() && I < Pd->Xf.Num(); ++I)
	{
		const FTransform Xf = Pd->Xf[I] * Base;
		FRDClutterLaid26 Rec; Rec.Kind = Kind.IsNone() ? Pd->Kind : Kind; Rec.Piece = Pd->Pieces[I]; Rec.At = Xf.GetLocation(); Rec.Yaw = Xf.Rotator().Yaw;
		Rec.R = 0.f; Rec.bSolid = true; Rec.Backend = 2; Rec.Zone = Zone; Rec.Data = Data; Rec.Data.Z = FMath::Clamp(Data.Z + 0.1f * ((I % 3) - 1), 0.f, 1.f);
		if (LayInstance(Pd->Pieces[I], Xf, Rec.Data, Rec) >= 0) ++Nn;
	}
	// (the pile's own record, its footprint for the apart rule)
	FRDClutterLaid26 Rec; Rec.Kind = Kind.IsNone() ? Pd->Kind : Kind; Rec.Piece = FName(*(FString(TEXT("pile:")) + Design.ToString())); Rec.At = At.GetLocation();
	Rec.Yaw = At.Rotator().Yaw; Rec.R = Pd->Radius; Rec.Top = Pd->Height; Rec.bSolid = true; Rec.Backend = 2; Rec.Data = Data; Rec.Zone = Zone;          // (its point's zone: left Ground, a dock's pile on a pier was refused by the recheck ("a pier": PR 6's 13 rule_bad))
	Laid.Add(Rec);
	return Nn;
}

int32 ARDClutter26::AddDecal(FName Decal, const FVector& At, const FVector& Normal, float Size, float Yaw)
{
	ARDDungeonGenerator* G = Gen.Get();
	const FRDClutterDecal26* Dd = G ? G->ClutterDecals26.FindByPredicate([&](const FRDClutterDecal26& X) { return X.Name == Decal; }) : nullptr;
	if (!Dd || !Dd->Material || Decals.Num() >= CVarRDClutterDecals26.GetValueOnGameThread()) return -1;
	const FVector Nrm = Normal.GetSafeNormal().IsNearlyZero() ? FVector::UpVector : Normal.GetSafeNormal();
	if (!RDLaySane23(At, FVector(Size))) return -1;
	// (PR 6, w26e: 41 of 400 decals in Graymourne met no surface along their own normal within their depth (the test's trace). A decal is laid
	// only where a line along its normal meets a surface within 80 cm of its place, and is moved onto it: the first surface from 80 cm out, or,
	// when that is more than half the decal's depth out (a table or a cart over the ground), the first from there. The clutter's own instances and
	// her pawn are no surface: a decal goes on the ground or wall under them. rd.DecalSurface26 0: laid where asked, as before)
	FVector On = At;
	if (CVarRDDecalSurface26.GetValueOnGameThread() != 0)
	{
		UWorld* W = GetWorld();
		if (!W) return -1;
		FCollisionQueryParams Qp(SCENE_QUERY_STAT(RDClutter26Decal), true, this);
		if (APawn* Pw = UGameplayStatics::GetPlayerPawn(W, 0)) Qp.AddIgnoredActor(Pw);
		const float Hd = Dd->Depth * 0.5f + 5.f, Reach = FMath::Max(80.f, Hd);
		FHitResult Hit;
		// (2026-12-23, 884 clutter31: a line begun inside a box or a passer-by "hit" at its own start, and the mud lay 35 to 45 cm in the air at a
		//  different place each time: what the line starts in, and everyone who walks, is no surface)
		auto Surface = [&](const FVector& A, const FVector& B) -> bool
		{
			for (int32 I = 0; I < 8; ++I)
			{
				if (!W->LineTraceSingleByChannel(Hit, A, B, ECC_Visibility, Qp)) return false;
				UPrimitiveComponent* Hc = Hit.GetComponent();
				if (!Hc || (!Hit.bStartPenetrating && !Hc->IsA<USkeletalMeshComponent>() && !Cast<APawn>(Hit.GetActor()))) return true;
				Qp.AddIgnoredComponent(Hc);
			}
			return false;
		};
		bool bHit = Surface(At + Nrm * Reach, At - Nrm * Reach);
		if (bHit && FVector::DotProduct(Hit.ImpactPoint - At, Nrm) > Hd) bHit = Surface(At + Nrm * Hd, At - Nrm * Reach);
		if (!bHit) { ++Refused; RefusedWhy.FindOrAdd(FName(TEXT("a decal: no surface")))++; return -1; }
		On = Hit.ImpactPoint;
	}
	UDecalComponent* C = NewObject<UDecalComponent>(this);
	C->SetDecalMaterial(Dd->Material);
	// (the decal's box: X along its projection into the surface, half its depth; Y and Z half its size across, Y its length)
	C->DecalSize = FVector(Dd->Depth * 0.5f, Size * 0.5f * FMath::Max(Dd->Aspect, 0.1f), Size * 0.5f);
	const FQuat Q = FQuat(-Nrm, FMath::DegreesToRadians(Yaw)) * FRotationMatrix::MakeFromX(-Nrm).ToQuat();
	C->SetupAttachment(RootComponent);
	C->SetWorldLocationAndRotation(On, Q);
	C->SetFadeScreenSize(0.003f);
	C->SortOrder = 26;
	C->ComponentTags.Add(FName(TEXT("RDClutter26")));
	C->SetVisibility(false);
	C->RegisterComponent();
	FDecal D; D.Name = Decal; D.C = C; D.At = On; D.Normal = Nrm; D.Size = Size; D.Depth = Dd->Depth;
	Decals.Add(D);
	SlowAt = 0.0;          // (shown at the next pass if near)
	return Decals.Num() - 1;
}

int32 ARDClutter26::AddGroundPaint(const FVector& Center, float Radius, float Strength)
{
	ARDSection* S = Section.Get();
	if (!S || Radius <= 0.f || !CVarRDGroundPaint26.GetValueOnGameThread()) return 0;
	UProceduralMeshComponent* G = GroundMesh.Get();
	if (!G)
	{
		TArray<UProceduralMeshComponent*> Pm; S->GetComponents(Pm);
		for (UProceduralMeshComponent* C : Pm) if (C && C->GetName().StartsWith(TEXT("TownGround"))) { G = C; break; }
		if (!G) return 0;
		GroundMesh = G;
	}
	const FTransform Ct = G->GetComponentTransform();
	const FVector L = Ct.InverseTransformPosition(Center);
	const float Rl = Radius / FMath::Max((float)Ct.GetScale3D().X, 0.01f);
	int32 Base = 0, Nn = 0;
	for (int32 Si = 0; Si < G->GetNumSections(); ++Si)
	{
		FProcMeshSection* Sec = G->GetProcMeshSection(Si);
		if (!Sec) continue;
		for (int32 V = 0; V < Sec->ProcVertexBuffer.Num(); ++V)
		{
			FProcMeshVertex& Pv = Sec->ProcVertexBuffer[V];
			const float D = FVector::Dist2D(Pv.Position, L);
			if (D >= Rl) continue;
			// (a soft edge: full in the inner half, easing out to the rim)
			const float A = FMath::Clamp(Strength, 0.f, 1.f) * FMath::SmoothStep(0.f, 1.f, FMath::Clamp((Rl - D) / (Rl * 0.5f), 0.f, 1.f));
			const uint8 Want = (uint8)FMath::Clamp(FMath::RoundToInt(A * 255.f), 0, 255);
			if (Want <= Pv.Color.B) continue;
			if (!Painted.Contains(Base + V)) Painted.Add(Base + V, Pv.Color.B);
			Pv.Color.B = Want; ++Nn;
		}
		Base += Sec->ProcVertexBuffer.Num();
	}
	if (Nn > 0)
	{
		bGroundDirty = true;
		if (const ARDDungeonGenerator* Gn = Gen.Get(); Gn && Gn->TownGroundMat26 && !GroundMatWas.IsValid())
		{
			GroundMatWas = G->GetMaterial(0);
			G->SetMaterial(0, Gn->TownGroundMud31());
		}
	}
	return Nn;
}

void ARDClutter26::FlushGround()
{
	if (!bGroundDirty) return;
	bGroundDirty = false;
	if (UProceduralMeshComponent* G = GroundMesh.Get()) G->MarkRenderStateDirty();          // (the proxy made again from the sections; the collision untouched: it has none)
}

int32 ARDClutter26::AddFx(FName Fx, const FVector& At, USceneComponent* Attach)
{
	ARDDungeonGenerator* G = Gen.Get();
	const FRDClutterFx26* Fd = G ? G->ClutterFx26.FindByPredicate([&](const FRDClutterFx26& X) { return X.Name == Fx; }) : nullptr;
	if (!Fd || !G->Effects.Contains(Fd->Effect)) return -1;
	FFx F; F.Name = Fx; F.Effect = Fd->Effect; F.At = At + Fd->Offset; F.Attach = Attach; F.Scale = Fd->Scale; F.When = Fd->When;
	Fxs.Add(F);
	SlowAt = 0.0;
	return Fxs.Num() - 1;
}

// ================================================================================================ a frame
void ARDClutter26::Step(float Dt)
{
	const double Now = FPlatformTime::Seconds();
	if (KeyNow31() != LaidKey && PcgQueue.Num() == 0 && GateStage == 0) StartBuild31();
	if (Bld31.bOn)
	{
		const float Ms = CVarRDClutterSlice31.GetValueOnGameThread();
		StepBuild31(Ms <= 0.f ? DBL_MAX : Now + (Gen.IsValid() && Gen->IsCoverUp16() ? 4.0 : 1.0) * Ms / 1000.0);
	}
	StepPcg();
	if (Now >= SlowAt) { SlowAt = Now + 0.5; StepDistances(); }
	if (!Bld31.bOn) FlushGround();          // (the ground's mesh sent again once, when the marks are all painted)
	if (!Bld31.bOn) StepGate();
	LastStepReal = Now;
}

void ARDClutter26::StepPcg()
{
	if (PcgQueue.Num() == 0) return;
	const double Now = FPlatformTime::Seconds();
	FPcgJob& J = PcgQueue[0];
	const FRDClutterKind26* K = FindKind(J.Kind);
	auto Fallback = [&](const FString& Why)
	{
		UE_LOG(LogRDClutter26, Warning, TEXT("RDCLUTTER26 pcg %s fell back to C++: %s"), *J.Kind.ToString(), *Why);
		const FPcgJob Jc = J;
		PcgQueue.RemoveAt(0);
		if (GRDCl26Running.Get() == this) GRDCl26Running.Reset();
		if (K)
		{
			// (what PCG laid before it failed taken back, so the kind is laid once)
			if (Jc.Laid > 0) { UE_LOG(LogRDClutter26, Warning, TEXT("RDCLUTTER26 pcg %s had laid %d before failing: kept"), *Jc.Kind.ToString(), Jc.Laid); }
			else { RunCpp(*K, Jc.Mask, Jc.Max); if (Runs.Num() > 0) Runs.Last().Fallback = Why; }
		}
	};
	if (!K || !K->Graph) { Fallback(TEXT("no graph")); return; }
	if (!J.bStarted)
	{
		if (GRDCl26Running.IsValid() && GRDCl26Running.Get() != this) return;          // (another town's job: one at a time)
		if (!Pcg)
		{
			Pcg = NewObject<UPCGComponent>(this, TEXT("Clutter26Pcg"));
			Pcg->GenerationTrigger = EPCGComponentGenerationTrigger::GenerateOnDemand;
			Pcg->bIsComponentPartitioned = false;
			Pcg->RegisterComponent();
		}
		Pcg->Seed = (int32)(KindHash(J.Kind) & 0x7fffffffu);
		Pcg->SetGraph(K->Graph.Get());
		GRDCl26Running = this;
		J.bStarted = true; J.Started = Now; J.Laid = -1;
		Pcg->GenerateLocal(true);
		return;
	}
	++J.Frames;
	if (LastStepReal > 0.0) J.MaxFrameMs = FMath::Max(J.MaxFrameMs, (Now - LastStepReal) * 1000.0);
	const bool bGen = Pcg && Pcg->IsGenerating();
	if (J.Laid >= 0 && !bGen)
	{
		FRun R; R.Kind = J.Kind; R.Backend = 1; R.Points = J.Points; R.Kept = -1; R.Pruned = -1; R.Laid = J.Laid;
		R.Ms = (Now - J.Started) * 1000.0; R.Frames = J.Frames; R.MaxFrameMs = J.MaxFrameMs;          // (its own time: from the asking, each job held the queue's before it, and g26a's 24 runs summed 556 s for 56)
		Runs.Add(R);
		PcgQueue.RemoveAt(0);
		if (GRDCl26Running.Get() == this) GRDCl26Running.Reset();
		return;
	}
	if (Now - J.Started > 10.0) { if (Pcg) Pcg->CancelGeneration(); Fallback(TEXT("10 s and not done")); return; }
	if (!bGen && J.Frames > 3 && J.Laid < 0) Fallback(TEXT("the graph ended and its spawn node never ran"));
}

void ARDClutter26::PcgPoints(TArray<FRDClutterPoint26>& Out, TArray<float>& Density, FName& OutKind) const
{
	OutKind = PcgKindNow();
	if (PcgQueue.Num() == 0) return;
	const FPcgJob& J = PcgQueue[0];
	const FRDClutterKind26* K = FindKind(J.Kind);
	if (!K) return;
	for (const FRDClutterPoint26& P : Points)
	{
		if (!PointFor(*K, P, J.Mask)) continue;
		Out.Add(P); Density.Add(PointDensity(*K, P));
	}
	const_cast<FPcgJob&>(J).Points = Out.Num();
}

int32 ARDClutter26::PcgLay(FName Kind, const TArray<FRDClutterLayIn26>& In)
{
	const FRDClutterKind26* K = FindKind(Kind);
	if (!K || PcgQueue.Num() == 0) return 0;
	// (PCG's transform node turns about the point's own turn and scales it: the turn kept upright, the scale uniform)
	TArray<FRDClutterLayIn26> Up = In;
	for (FRDClutterLayIn26& L : Up)
	{
		const FRotator Rr = L.Xf.Rotator();
		L.Xf.SetRotation(FRotator(0.f, Rr.Yaw, 0.f).Quaternion());
		const float Sc = FMath::Clamp((float)L.Xf.GetScale3D().X, FMath::Min(K->Scale.X, K->Scale.Y), FMath::Max(K->Scale.X, K->Scale.Y));
		L.Xf.SetScale3D(FVector(Sc));
	}
	const int32 Nn = LayKind(*K, Up, 1, PcgQueue[0].Max);
	PcgQueue[0].Laid = FMath::Max(PcgQueue[0].Laid, 0) + Nn;
	return Nn;
}

void ARDClutter26::StepDistances()
{
	const APawn* Pw = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Pw) return;
	const FVector Me = Pw->GetActorLocation();
	for (FDecal& D : Decals)
	{
		const bool bShow = FVector::DistSquared(D.At, Me) < FMath::Square(RDCl26DecalNear);
		if (bShow != D.bShown && D.C.IsValid()) { D.C->SetVisibility(bShow); D.bShown = bShow; }
	}
	// (the effects: the nearest within 40 m up to the cap, let go past 45 m or past the cap; by day or night where asked)
	const ARDDungeonGenerator* G = Gen.Get();
	const float Hour = G ? G->GetTownHour() : 12.f;
	const bool bDay = Hour < 0.f || (Hour >= 6.f && Hour < 20.f);
	TArray<int32> Order; Order.Reserve(Fxs.Num());
	for (int32 I = 0; I < Fxs.Num(); ++I) Order.Add(I);
	Order.Sort([&](int32 A, int32 B) { return FVector::DistSquared(Fxs[A].At, Me) < FVector::DistSquared(Fxs[B].At, Me); });
	const int32 Cap = FMath::Max(0, CVarRDClutterFx26.GetValueOnGameThread());
	int32 On = 0;
	for (int32 I : Order)
	{
		FFx& F = Fxs[I];
		const float D = FVector::Dist(F.At, Me);
		const bool bTime = F.When == 0 || (F.When == 1 && bDay) || (F.When == 2 && !bDay);
		const bool bWant = bTime && On < Cap && (D < RDCl26FxNear || (F.bActive && D < RDCl26FxFar));
		if (bWant)
		{
			if (!F.bActive)
			{
				UNiagaraComponent* C = F.C.Get();
				if (!C && G)
				{
					const TObjectPtr<UNiagaraSystem>* Sys = G->Effects.Find(F.Effect);
					if (!Sys || !*Sys) continue;          // (no system: it takes no place under the cap)
					C = NewObject<UNiagaraComponent>(this);
					C->SetAsset(*Sys);
					if (USceneComponent* At = F.Attach.Get()) { C->SetupAttachment(At); C->SetWorldLocation(F.At); }
					else { C->SetupAttachment(RootComponent); C->SetWorldLocation(F.At); }
					C->SetWorldScale3D(FVector(F.Scale));
					C->SetAutoActivate(false);
					C->ComponentTags.Add(FName(TEXT("RDClutter26")));
					C->RegisterComponent();
					F.C = C;
				}
				if (C) { C->Activate(true); F.bActive = true; }
			}
			if (F.bActive) ++On;
		}
		else if (F.bActive)
		{
			if (UNiagaraComponent* C = F.C.Get()) C->Deactivate();
			F.bActive = false;
		}
	}
}

// ================================================================================================ the PCG gate of a packaged game
void ARDClutter26::StepGate()
{
	static const bool bGate = FParse::Param(FCommandLine::Get(), TEXT("RDClutter26Gate"));
	if (!bGate || GateStage >= 4) return;
	ARDDungeonGenerator* G = Gen.Get();
	if (!G) return;
	const double Now = FPlatformTime::Seconds();
	auto Sample = [&](int32 Backend)
	{
		ClearAll(); GatherZones();
		for (const FRDClutterKind26& K : G->ClutterKinds26) if (K.bSample && KindHere(K)) RunKind(K.Name, Backend);
	};
	auto Report = [&](const TCHAR* Which, int32 From, double Ms)
	{
		int32 Kinds = 0, LaidN = 0, Fb = 0, MaxFrames = 0; double MaxFrame = 0.0; FString Why;
		for (int32 I = From; I < Runs.Num(); ++I)
		{
			++Kinds; LaidN += Runs[I].Laid; MaxFrame = FMath::Max(MaxFrame, Runs[I].MaxFrameMs); MaxFrames = FMath::Max(MaxFrames, Runs[I].Frames);
			if (!Runs[I].Fallback.IsEmpty()) { ++Fb; Why += FString::Printf(TEXT(" %s:%s"), *Runs[I].Kind.ToString(), *Runs[I].Fallback); }
		}
		UE_LOG(LogRDClutter26, Log, TEXT("RDCLUTTER26 gate %s town=%s kinds=%d laid=%d ms=%.1f maxframe=%.1f frames=%d fallbacks=%d%s"),
			Which, *TownName, Kinds, LaidN, Ms, MaxFrame, MaxFrames, Fb, *Why);
		return TTuple<int32, int32, double>(LaidN, Fb, MaxFrame);
	};
	static int32 From = 0; static double Started = 0.0; static TTuple<int32, int32, double> PcgRes;
	switch (GateStage)
	{
	case 0:
		if (Now - GateT < 8.0 || !UGameplayStatics::GetPlayerPawn(this, 0)) return;
		From = Runs.Num(); Started = Now; Sample(1); GateStage = 1;
		UE_LOG(LogRDClutter26, Log, TEXT("RDCLUTTER26 gate start town=%s points=%d queued=%d"), *TownName, Points.Num(), PcgQueue.Num());
		return;
	case 1:
		if (IsBusy() && Now - Started < 120.0) return;
		PcgRes = Report(TEXT("pcg"), From, (Now - Started) * 1000.0);
		GateStage = 2; GateT = Now;
		return;
	case 2:
	{
		if (Now - GateT < 1.0) return;
		From = Runs.Num(); Started = FPlatformTime::Seconds(); Sample(0);
		const TTuple<int32, int32, double> CppRes = Report(TEXT("cpp"), From, (FPlatformTime::Seconds() - Started) * 1000.0);
		const bool bOk = PcgRes.Get<0>() > 0 && PcgRes.Get<1>() == 0 && PcgRes.Get<2>() <= 50.0;
		UE_LOG(LogRDClutter26, Log, TEXT("RDCLUTTER26 gate verdict pcg=%s (pcg laid %d, cpp laid %d, pcg fallbacks %d, pcg longest frame %.1f ms against 50)"),
			bOk ? TEXT("ok") : TEXT("fail"), PcgRes.Get<0>(), CppRes.Get<0>(), PcgRes.Get<1>(), PcgRes.Get<2>());
		GateStage = 4;
		return;
	}
	default: return;
	}
}

// ================================================================================================ the tests' lines
int32 ARDClutter26::ZoneCount(ERDClutterZone26 Z) const
{
	int32 Nn = 0; for (const FRDClutterPoint26& P : Points) if (P.Zone == Z) ++Nn; return Nn;
}

FString ARDClutter26::State() const
{
	return FString::Printf(TEXT("state|%s|%d|%d|%d|%d|%d|%d|%.2f|%d"), *TownName, Points.Num(), Laid.Num(), Hisms.Num(), Decals.Num(), Fxs.Num(), PcgQueue.Num(), ShareNow(), Refused);
}

TArray<FString> ARDClutter26::Lines() const
{
	TArray<FString> Out;
	if (!BuildLine31.IsEmpty()) Out.Add(BuildLine31);
	Out.Add(State());
	for (int32 Z = 0; Z < (int32)ERDClutterZone26::Count; ++Z) Out.Add(FString::Printf(TEXT("zone|%s|%d"), RDClutterZoneName26((ERDClutterZone26)Z), ZoneCount((ERDClutterZone26)Z)));
	for (const FRDClutterLaid26& L : Laid)
		Out.Add(FString::Printf(TEXT("inst|%s|%s|%.0f|%.0f|%.0f|%.0f|%.0f|%d|%d|%.3f|%.3f|%.3f|%.3f|%s|%.0f|%d"), *L.Kind.ToString(), *L.Piece.ToString(), L.At.X, L.At.Y, L.At.Z, L.Yaw, L.R,
			L.bSolid ? 1 : 0, (int32)L.Backend, L.Data.X, L.Data.Y, L.Data.Z, L.Data.W, RDClutterZoneName26(L.Zone), L.Top, L.bSmall ? 1 : 0));
	for (const auto& Kv : Hisms)
	{
		const UHierarchicalInstancedStaticMeshComponent* C = Kv.Value.Get();
		if (!C) continue;
		// (the custom data read back from the component itself: its first instance's four)
		FString Cd;
		if (C->PerInstanceSMCustomData.Num() >= 4) Cd = FString::Printf(TEXT("%.3f,%.3f,%.3f,%.3f"), C->PerInstanceSMCustomData[0], C->PerInstanceSMCustomData[1], C->PerInstanceSMCustomData[2], C->PerInstanceSMCustomData[3]);
		Out.Add(FString::Printf(TEXT("hism|%s|%d|%d|%d|%d|%d|%s"), *Kv.Key.ToString(), C->GetInstanceCount(), C->InstanceEndCullDistance, C->CastShadow ? 1 : 0,
			C->GetCollisionEnabled() != ECollisionEnabled::NoCollision ? 1 : 0, C->NumCustomDataFloats, *Cd));
	}
	for (const FDecal& D : Decals)
		Out.Add(FString::Printf(TEXT("decal|%s|%.0f|%.0f|%.0f|%.2f|%.2f|%.2f|%.0f|%.0f|%d"), *D.Name.ToString(), D.At.X, D.At.Y, D.At.Z, D.Normal.X, D.Normal.Y, D.Normal.Z, D.Size, D.Depth, D.bShown ? 1 : 0));
	// (an effect: its place, active, when it plays (0 always, 1 by day, 2 by night), whether its system is there: a test can tell what should play)
	for (const FFx& F : Fxs)
	{
		const TObjectPtr<UNiagaraSystem>* Sys = Gen.IsValid() ? Gen->Effects.Find(F.Effect) : nullptr;
		Out.Add(FString::Printf(TEXT("fx|%s|%.0f|%.0f|%.0f|%d|%d|%d"), *F.Name.ToString(), F.At.X, F.At.Y, F.At.Z, F.bActive ? 1 : 0, (int32)F.When, (Sys && *Sys) ? 1 : 0));
	}
	for (const FRun& R : Runs)
		Out.Add(FString::Printf(TEXT("run|%s|%d|%d|%d|%d|%d|%.2f|%d|%.2f|%s"), *R.Kind.ToString(), (int32)R.Backend, R.Points, R.Kept, R.Pruned, R.Laid, R.Ms, R.Frames, R.MaxFrameMs, *R.Fallback));
	for (const auto& Kv : RefusedWhy) Out.Add(FString::Printf(TEXT("refused|%s|%d"), *Kv.Key.ToString(), Kv.Value));
	for (const auto& Kv : RefusedByKind) Out.Add(FString::Printf(TEXT("refusedk|%s|%d"), *Kv.Key, Kv.Value));
	Out.Add(FString::Printf(TEXT("paint|%d|%d"), Painted.Num(), GroundMatWas.IsValid() ? 1 : 0));
	return Out;
}

// ================================================================================================ the generator's side
void ARDDungeonGenerator::TickClutter26(float Dt)
{
	ARDSection* S = GetSection(FIntPoint::ZeroValue);
	const bool bWant = RDClutter26On() && bTown && S && !S->IsBuilding() && S->TownBlds.Num() > 0 && GetWorld() && GetWorld()->IsGameWorld();
	if (Clutter26 && (!bWant || Clutter26->Section.Get() != S))
	{
		UE_LOG(LogRDClutter26, Log, TEXT("RDCLUTTER26 taken away (%s): %d laid"), !bWant ? TEXT("off, or no town") : TEXT("another town"), Clutter26->Laid.Num());
		Clutter26->ClearAll(); Clutter26->Destroy(); Clutter26 = nullptr;
	}
	if (Clutter26) { Clutter26->Step(Dt); return; }
	if (!bWant) return;
	FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ARDClutter26* C = GetWorld()->SpawnActor<ARDClutter26>(ARDClutter26::StaticClass(), FTransform::Identity, Sp);
	if (!C) return;
	Clutter26 = C;
	// (its draws: the town's own seed and name, never the plan's or the section's streams (list 24's rule))
	C->Init(this, S, HashCombine((uint32)S->Seed * 2654435761u, GetTypeHash(TownName)) ^ 0xC126u);
}

int32 ARDDungeonGenerator::RunClutter26(int32 Backend, const FString& Kinds, bool bClear)
{
	TickClutter26(0.f);
	ARDClutter26* C = Clutter26.Get();
	if (!C) return -1;
	C->FinishBuild31();
	if (bClear) { C->ClearAll(); C->GatherZones(); }
	TArray<FString> Ks; Kinds.ParseIntoArray(Ks, TEXT(","), true);
	int32 Nn = 0;
	for (const FRDClutterKind26& K : ClutterKinds26)
	{
		const bool bAsk = Ks.Num() == 0 ? K.bSample : Ks.Contains(K.Name.ToString());
		if (bAsk) Nn += C->RunKind(K.Name, Backend);
	}
	return Nn;
}

bool ARDDungeonGenerator::IsClutter26Busy() const { return Clutter26 && Clutter26->IsBusy(); }

int32 ARDDungeonGenerator::RebuildClutter26()
{
	if (Clutter26) { Clutter26->ClearAll(); Clutter26->Destroy(); Clutter26 = nullptr; }
	TickClutter26(0.f);
	if (Clutter26) Clutter26->FinishBuild31();
	return Clutter26 ? Clutter26->Laid.Num() : -1;
}

TArray<FString> ARDDungeonGenerator::GetClutter26Lines() const
{
	return Clutter26 ? Clutter26->Lines() : TArray<FString>();
}

FString ARDDungeonGenerator::Clutter26PointWhy(FVector At, float R, int32 Flags) const
{
	return Clutter26 ? Clutter26->Why(At, R, (uint32)Flags) : FString(TEXT("no clutter"));
}

TArray<FString> ARDDungeonGenerator::GetClutter26Lanes() const
{
	TArray<FString> Out;
	const ARDSection* S = GetSection(FIntPoint::ZeroValue);
	if (!S) return Out;
	TArray<FVector> A, B; TArray<float> H; TArray<uint8> K;
	S->Clutter26Lanes(A, B, H, K);
	for (int32 I = 0; I < A.Num(); ++I) Out.Add(FString::Printf(TEXT("lane|%d|%.0f|%.0f|%.0f|%.0f|%.0f"), (int32)K[I], A[I].X, A[I].Y, B[I].X, B[I].Y, H[I]));
	// (the stands' fronts: the queue's box before each, as segments across)
	for (const ARDSection::FTownSpot& Sp : S->TownSpots)
	{
		if (Sp.Kind != TS_Stall) continue;
		const FRotator Ry(0.f, Sp.Yaw, 0.f);
		const FVector P0 = Sp.At + Ry.RotateVector(FVector(0.f, 0.f, 0.f)), P1 = Sp.At + Ry.RotateVector(FVector(400.f, 0.f, 0.f));
		Out.Add(FString::Printf(TEXT("lane|6|%.0f|%.0f|%.0f|%.0f|170"), P0.X, P0.Y, P1.X, P1.Y));
	}
	return Out;
}

int32 ARDDungeonGenerator::Clutter26Paint(FVector At, float Radius, float Strength)
{
	TickClutter26(0.f);
	if (Clutter26) Clutter26->FinishBuild31();
	return Clutter26 ? Clutter26->AddGroundPaint(At, Radius, Strength) : -1;
}

int32 ARDDungeonGenerator::Clutter26Decal(FName Decal, FVector At, FVector Normal, float Size)
{
	TickClutter26(0.f);
	if (Clutter26) Clutter26->FinishBuild31();
	return Clutter26 ? Clutter26->AddDecal(Decal, At, Normal, Size, 0.f) : -1;
}

int32 ARDDungeonGenerator::Clutter26Fx(FName Fx, FVector At)
{
	TickClutter26(0.f);
	if (Clutter26) Clutter26->FinishBuild31();
	return Clutter26 ? Clutter26->AddFx(Fx, At) : -1;
}

bool ARDDungeonGenerator::StartPiles26(const FString& SpecPath, const FString& OutPath)
{
	UWorld* W = GetWorld();
	if (!W || !W->IsGameWorld()) return false;
	if (PileSettle26) { PileSettle26->Destroy(); PileSettle26 = nullptr; }
	const APawn* Pw = UGameplayStatics::GetPlayerPawn(this, 0);
	FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	PileSettle26 = W->SpawnActor<ARDPileSettle26>(ARDPileSettle26::StaticClass(), FTransform::Identity, Sp);
	return PileSettle26 && PileSettle26->Start(this, SpecPath, OutPath, Pw ? Pw->GetActorLocation() : FVector::ZeroVector);
}

FString ARDDungeonGenerator::GetPiles26State() const
{
	return PileSettle26 ? PileSettle26->StateLine() : FString(TEXT("piles|none"));
}

// ================================================================================================ the piles settled by Chaos
ARDPileSettle26::ARDPileSettle26()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Piles26Root"));
}

bool ARDPileSettle26::Start(ARDDungeonGenerator* InGen, const FString& SpecPath, const FString& OutPath, const FVector& Near)
{
	Gen = InGen; Out = FPaths::IsRelative(OutPath) ? FPaths::Combine(FPaths::ProjectDir(), OutPath) : OutPath;
	const FString Spec = FPaths::IsRelative(SpecPath) ? FPaths::Combine(FPaths::ProjectDir(), SpecPath) : SpecPath;
	FString Text;
	if (!FFileHelper::LoadFileToString(Text, *Spec)) { State = 3; Error = TEXT("no spec ") + Spec; return false; }
	TSharedPtr<FJsonObject> Root;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root.IsValid()) { State = 3; Error = TEXT("the spec is no json"); return false; }
	MaxSec = Root->HasField(TEXT("max_sec")) ? (float)Root->GetNumberField(TEXT("max_sec")) : 25.f;
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	const TArray<TSharedPtr<FJsonValue>>* Ds = nullptr;
	if (!Root->TryGetArrayField(TEXT("designs"), Ds) || !Ds || !Cube) { State = 3; Error = TEXT("no designs or no cube"); return false; }
	if (Root->HasField(TEXT("still_cm"))) StillCm = (float)Root->GetNumberField(TEXT("still_cm"));
	if (Root->HasField(TEXT("still_deg"))) StillDeg = (float)Root->GetNumberField(TEXT("still_deg"));
	if (Root->HasField(TEXT("damp_from"))) DampFrom = (float)Root->GetNumberField(TEXT("damp_from"));
	// (wood on packed earth: friction 1, no bounce, on the floor, the rim and every piece; the engine's default is 0.7 and bounces 0.3)
	Grip = NewObject<UPhysicalMaterial>(this);
	Grip->Friction = 1.0f; Grip->StaticFriction = 1.1f; Grip->Restitution = 0.f;
	Grip->FrictionCombineMode = EFrictionCombineMode::Max; Grip->bOverrideFrictionCombineMode = true;
	Grip->RestitutionCombineMode = EFrictionCombineMode::Min; Grip->bOverrideRestitutionCombineMode = true;
	// (2.5 km over her, each design on a 16 m floor of its own, 20 m apart)
	const FVector Base = Near + FVector(0.f, 0.f, 250000.f);
	for (int32 Di = 0; Di < Ds->Num(); ++Di)
	{
		const TSharedPtr<FJsonObject> D = (*Ds)[Di]->AsObject();
		if (!D) continue;
		FDesign Dg; Dg.Id = FName(*D->GetStringField(TEXT("id"))); Dg.Kind = FName(*D->GetStringField(TEXT("kind")));
		Dg.Origin = Base + FVector((Di % 6) * 2000.f, (Di / 6) * 2000.f, 0.f);
		Dg.Floor = NewObject<UStaticMeshComponent>(this);
		Dg.Floor->SetStaticMesh(Cube);
		Dg.Floor->SetupAttachment(RootComponent);
		Dg.Floor->SetWorldLocation(Dg.Origin - FVector(0, 0, 50.f));          // (the cube's top at the origin)
		Dg.Floor->SetWorldScale3D(FVector(16.f, 16.f, 1.f));
		Dg.Floor->SetCollisionProfileName(TEXT("BlockAll"));
		Dg.Floor->SetPhysMaterialOverride(Grip);
		Dg.Floor->RegisterComponent();
		// (a 1 m rim round the floor: a rope coil or a log rolled off it and its design was short; a 50 cm rim was climbed)
		for (int32 Ri = 0; Ri < 4; ++Ri)
		{
			UStaticMeshComponent* Rim = NewObject<UStaticMeshComponent>(this);
			Rim->SetStaticMesh(Cube);
			Rim->SetupAttachment(RootComponent);
			const bool bX = Ri < 2; const float Sg = (Ri % 2) ? 1.f : -1.f;
			Rim->SetWorldLocation(Dg.Origin + (bX ? FVector(Sg * 810.f, 0.f, 50.f) : FVector(0.f, Sg * 810.f, 50.f)));
			Rim->SetWorldScale3D(bX ? FVector(0.2f, 16.4f, 1.f) : FVector(16.4f, 0.2f, 1.f));
			Rim->SetCollisionProfileName(TEXT("BlockAll"));
			Rim->SetPhysMaterialOverride(Grip);
			Rim->RegisterComponent();
		}
		const TArray<TSharedPtr<FJsonValue>>* Ps = nullptr;
		if (D->TryGetArrayField(TEXT("pieces"), Ps) && Ps)
			for (const TSharedPtr<FJsonValue>& Pv : *Ps)
			{
				const TSharedPtr<FJsonObject> P = Pv->AsObject();
				if (!P) continue;
				const FName Pc(*P->GetStringField(TEXT("piece")));
				const FRDPiece* Rp = InGen ? InGen->Piece(Pc) : nullptr;
				if (!Rp || !Rp->Mesh) { UE_LOG(LogRDClutter26, Warning, TEXT("RDCLUTTER26 piles: %s has no piece %s"), *Dg.Id.ToString(), *Pc.ToString()); continue; }
				auto Num3 = [&](const TCHAR* F, const FVector& Def) { const TArray<TSharedPtr<FJsonValue>>* A = nullptr; return (P->TryGetArrayField(F, A) && A && A->Num() >= 3) ? FVector((*A)[0]->AsNumber(), (*A)[1]->AsNumber(), (*A)[2]->AsNumber()) : Def; };
				const FVector At = Num3(TEXT("at"), FVector::ZeroVector);
				const FVector Rot = Num3(TEXT("rot"), FVector::ZeroVector);          // (pitch, yaw, roll)
				const float Sc = P->HasField(TEXT("scale")) ? (float)P->GetNumberField(TEXT("scale")) : 1.f;
				const FTransform Drop(FRotator(Rot.X, Rot.Y, Rot.Z), Dg.Origin + At, FVector(Sc));
				const FTransform World = Rp->Adjust * Drop;
				FPiece Pi; Pi.Piece = Pc; Pi.Adjust = Rp->Adjust;
				UStaticMeshComponent* Mc = NewObject<UStaticMeshComponent>(this);
				Mc->SetStaticMesh(Rp->Mesh);
				const UBodySetup* Bs = Rp->Mesh->GetBodySetup();
				// (the list of 2026-12-24: a mesh whose complex collision stands for its simple one never simulates: its piece hung where it was
				//  dropped from (CrateA, Sacks, LogA and the net on poles: 1.3 to 3.5 m up, baked so by list 26))
				const bool bSimple = Bs && Bs->AggGeom.GetElementCount() > 0 && Bs->GetCollisionTraceFlag() != CTF_UseComplexAsSimple;
				Pi.bBoxed31 = !bSimple;
				if (bSimple)
				{
					Mc->SetupAttachment(RootComponent);
					Mc->SetWorldTransform(World);
					Mc->SetCollisionProfileName(TEXT("PhysicsActor"));
					Mc->RegisterComponent();
					Pi.Body = Mc;
				}
				else
				{
					// (no simple collision: a box of its bounds carries it)
					const FBox Bb = Rp->Mesh->GetBoundingBox();
					UBoxComponent* Bx = NewObject<UBoxComponent>(this);
					Bx->SetupAttachment(RootComponent);
					Bx->SetBoxExtent(Bb.GetExtent() * World.GetScale3D().GetAbs());
					Bx->SetWorldLocationAndRotation(World.TransformPosition(Bb.GetCenter()), World.GetRotation());
					Bx->SetCollisionProfileName(TEXT("PhysicsActor"));
					Bx->RegisterComponent();
					Mc->SetupAttachment(Bx);
					Mc->SetWorldTransform(World);
					Mc->SetCollisionEnabled(ECollisionEnabled::NoCollision);
					Mc->RegisterComponent();
					Pi.Body = Bx;
				}
				Pi.Mesh = Mc;
				Pi.Body->SetPhysMaterialOverride(Grip);
				Pi.Body->SetLinearDamping(0.4f);
				Pi.Body->SetAngularDamping(0.8f);
				Pi.Body->SetSimulatePhysics(true);
				if (!Pi.Body->IsSimulatingPhysics())
					UE_LOG(LogRDClutter26, Warning, TEXT("RDCLUTTER26 piles: %s %s does not simulate (%s)"), *Dg.Id.ToString(), *Pc.ToString(), *Rp->Mesh->GetName());
				Pi.PrevAt = World.GetLocation(); Pi.PrevQ = World.GetRotation();
				Dg.Pieces.Add(Pi);
			}
		Designs.Add(Dg);
	}
	T0 = FPlatformTime::Seconds(); QuietSince = -1.0; WinT0 = -1.0; Windows = 0; DampStage = 0; MaxMoved = MaxTurned = -1.f; State = 1;
	UE_LOG(LogRDClutter26, Log, TEXT("RDCLUTTER26 piles: %d designs dropped over %s"), Designs.Num(), *Base.ToString());
	return Designs.Num() > 0;
}

void ARDPileSettle26::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (State != 1) return;
	const double Now = FPlatformTime::Seconds();
	const UWorld* W = GetWorld();
	const double Gt = W ? W->GetTimeSeconds() : Now;
	if (GT0 < 0.0) { GT0 = Gt; WinT0 = Gt; }
	// (a piece is measured where it is drawn: its mesh's transform, the one written; what fell off is left out, as Finish leaves it out)
	auto OnFloor = [](const FDesign& D, const FVector& L) { return L.Z > D.Origin.Z - 50.f && FVector::Dist2D(L, D.Origin) <= 830.f; };
	// (from DampFrom s of game time the bodies' damping is raised, three times and no more: Chaos has no rolling resistance and a log or a coil
	//  rolled on for 25 s. Set every frame (m26a), it was asked of every body each tick for nothing. It only slows: under gravity a tipping
	//  piece still turns tens of degrees a second, far over the 0.5 degrees a second it must stay under)
	const int32 Stage = (Gt - GT0) >= DampFrom + 8.f ? 3 : (Gt - GT0) >= DampFrom + 4.f ? 2 : (Gt - GT0) >= DampFrom ? 1 : 0;
	if (Stage > DampStage)
	{
		DampStage = Stage;
		for (FDesign& D : Designs)
			for (FPiece& P : D.Pieces)
				if (P.Body && P.Body->IsSimulatingPhysics())
				{
					P.Body->SetLinearDamping(Stage == 1 ? 3.f : Stage == 2 ? 6.f : 15.f);          // (the third, the list of 2026-12-24: a rope pile crept 0.8 cm a second at 25 s)
					P.Body->SetAngularDamping(Stage == 1 ? 12.f : Stage == 2 ? 30.f : 80.f);
				}
	}
	// (every second of game time: each piece's move and turn since the last. Each design is taken on its own: once its pieces moved under
	//  StillCm and turned under StillDeg in a second, its bodies stop simulating where they lie and that second's measure is its record.
	//  m26a waited for all 27 to be still in one same second, and at 25 s two were not (sacks_c 0.67 cm, logs_d 1.24 degrees) while
	//  each had been still before: 27 piles' small settling seldom stops in the same second)
	bool bWindow = false;
	if (Gt - WinT0 >= 1.0)
	{
		bWindow = true; ++Windows; WinT0 = Gt;
		for (FDesign& D : Designs)
		{
			if (D.bFrozen) continue;
			D.Moved = 0.f; D.Turned = 0.f;
			for (FPiece& P : D.Pieces)
			{
				if (!P.Mesh) continue;
				const FTransform Wt = P.Mesh->GetComponentTransform();
				P.Moved = (float)FVector::Dist(Wt.GetLocation(), P.PrevAt);
				P.Turned = FMath::RadiansToDegrees((float)Wt.GetRotation().AngularDistance(P.PrevQ));
				P.PrevAt = Wt.GetLocation(); P.PrevQ = Wt.GetRotation();
				if (!OnFloor(D, Wt.GetLocation())) continue;
				D.Moved = FMath::Max(D.Moved, P.Moved); D.Turned = FMath::Max(D.Turned, P.Turned);
			}
			if (Windows >= 2 && D.Moved < StillCm && D.Turned < StillDeg)
			{
				D.bFrozen = true; D.FrozenAt = Gt - GT0;
				for (FPiece& P : D.Pieces) if (P.Body && P.Body->IsSimulatingPhysics()) P.Body->SetSimulatePhysics(false);
			}
		}
		MaxMoved = 0.f; MaxTurned = 0.f;
		for (const FDesign& D : Designs) { MaxMoved = FMath::Max(MaxMoved, D.Moved); MaxTurned = FMath::Max(MaxTurned, D.Turned); }
	}
	const bool bStill = bWindow && !Designs.ContainsByPredicate([](const FDesign& D) { return !D.bFrozen; });
	if (bStill || Now - T0 > MaxSec)
	{
		bTimedOut = !bStill;
		if (bTimedOut)   // (which pieces of the designs not yet still kept moving in the last second: named in the log)
		{
			int32 Named = 0;
			for (const FDesign& D : Designs)
				for (const FPiece& P : D.Pieces)
					if (!D.bFrozen && P.Mesh && Named < 16 && (P.Moved >= StillCm || P.Turned >= StillDeg) && OnFloor(D, P.Mesh->GetComponentLocation()))
					{
						const FVector L = P.Mesh->GetComponentLocation() - D.Origin;
						UE_LOG(LogRDClutter26, Warning, TEXT("RDCLUTTER26 piles: still moving at %.0f s: %s %s at (%.0f, %.0f, %.0f) moved %.2f cm, turned %.2f deg in the last second"), MaxSec, *D.Id.ToString(), *P.Piece.ToString(), L.X, L.Y, L.Z, P.Moved, P.Turned);
						++Named;
					}
		}
		Finish();
	}
}

void ARDPileSettle26::Finish()
{
	TArray<TSharedPtr<FJsonValue>> Arr;
	Dropped = 0; Written = 0;
	for (FDesign& D : Designs)
	{
		// (what fell off the floor is left out; the rest set about its middle, its lowest point on the ground)
		TArray<TPair<FName, FTransform>> Keep; TArray<FBox> Boxes; TArray<TSharedPtr<FJsonValue>> Hung; int32 Boxed = 0;
		for (FPiece& P : D.Pieces)
		{
			if (!P.Mesh) continue;
			const FTransform Wt = P.Mesh->GetComponentTransform();
			if (Wt.GetLocation().Z < D.Origin.Z - 50.f || FVector::Dist2D(Wt.GetLocation(), D.Origin) > 830.f) { ++Dropped; continue; }   // (past the rim at 810 cm, or under the floor)
			Keep.Add(TPair<FName, FTransform>(P.Piece, P.Adjust.Inverse() * FTransform(Wt.GetRotation(), Wt.GetLocation() - D.Origin, Wt.GetScale3D())));
			Boxes.Add(P.Mesh->Bounds.GetBox().ShiftBy(-D.Origin));
			if (P.bBoxed31) ++Boxed;
		}
		if (Keep.Num() == 0) continue;
		// (the list of 2026-12-24: a piece resting on nothing: its box touches (within 5 cm) neither the floor nor a piece that rests)
		{
			TArray<bool> Rests; Rests.Init(false, Boxes.Num());
			for (int32 I = 0; I < Boxes.Num(); ++I) Rests[I] = Boxes[I].Min.Z < 8.f;
			for (bool bMore = true; bMore;)
			{
				bMore = false;
				for (int32 I = 0; I < Boxes.Num(); ++I)
					for (int32 J = 0; J < Boxes.Num() && !Rests[I]; ++J)
						if (I != J && Rests[J] && Boxes[I].ExpandBy(5.f).Intersect(Boxes[J])) { Rests[I] = true; bMore = true; }
			}
			for (int32 I = 0; I < Boxes.Num(); ++I) if (!Rests[I]) Hung.Add(MakeShared<FJsonValueString>(Keep[I].Key.ToString()));
		}
		FBox All(ForceInit); for (const FBox& B : Boxes) All += B;
		const FVector Shift(-All.GetCenter().X, -All.GetCenter().Y, -FMath::Max((float)All.Min.Z, 0.f));
		TSharedPtr<FJsonObject> O = MakeShared<FJsonObject>();
		O->SetStringField(TEXT("id"), D.Id.ToString()); O->SetStringField(TEXT("kind"), D.Kind.ToString());
		O->SetNumberField(TEXT("moved_cm"), FMath::RoundToFloat(D.Moved * 1000.f) / 1000.f); O->SetNumberField(TEXT("turned_deg"), FMath::RoundToFloat(D.Turned * 1000.f) / 1000.f);
		O->SetArrayField(TEXT("hung"), Hung); O->SetNumberField(TEXT("boxed"), Boxed);
		O->SetBoolField(TEXT("still"), D.bFrozen); O->SetNumberField(TEXT("still_at_s"), FMath::RoundToFloat(D.FrozenAt * 10.f) / 10.f);          // (its record's second: the move and turn above)
		O->SetNumberField(TEXT("radius"), FMath::RoundToFloat(FMath::Max(All.GetExtent().X, All.GetExtent().Y) + 10.f));
		O->SetNumberField(TEXT("height"), FMath::RoundToFloat(All.Max.Z + Shift.Z));
		TArray<TSharedPtr<FJsonValue>> Ps;
		for (const auto& Kp : Keep)
		{
			// (the piece frame's transform before its Adjust, moved with the pile's middle)
			FTransform Xf = Kp.Value; Xf.AddToTranslation(Shift);
			TSharedPtr<FJsonObject> Pj = MakeShared<FJsonObject>();
			Pj->SetStringField(TEXT("piece"), Kp.Key.ToString());
			auto V3 = [](const FVector& V) { TArray<TSharedPtr<FJsonValue>> A; A.Add(MakeShared<FJsonValueNumber>(FMath::RoundToFloat(V.X * 100.f) / 100.f)); A.Add(MakeShared<FJsonValueNumber>(FMath::RoundToFloat(V.Y * 100.f) / 100.f)); A.Add(MakeShared<FJsonValueNumber>(FMath::RoundToFloat(V.Z * 100.f) / 100.f)); return A; };
			const FRotator R = Xf.Rotator();
			Pj->SetArrayField(TEXT("loc"), V3(Xf.GetLocation()));
			Pj->SetArrayField(TEXT("rot"), V3(FVector(R.Pitch, R.Yaw, R.Roll)));          // (pitch, yaw, roll)
			Pj->SetArrayField(TEXT("scale"), V3(Xf.GetScale3D()));
			Ps.Add(MakeShared<FJsonValueObject>(Pj));
			++Written;
		}
		O->SetArrayField(TEXT("pieces"), Ps);
		Arr.Add(MakeShared<FJsonValueObject>(O));
	}
	TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
	Root->SetArrayField(TEXT("designs"), Arr);
	Root->SetBoolField(TEXT("timed_out"), bTimedOut);
	Root->SetNumberField(TEXT("moved_last_s_cm"), FMath::RoundToFloat(MaxMoved * 1000.f) / 1000.f);          // (-1: no whole second measured)
	Root->SetNumberField(TEXT("turned_last_s_deg"), FMath::RoundToFloat(MaxTurned * 1000.f) / 1000.f);
	Root->SetNumberField(TEXT("still_cm"), StillCm); Root->SetNumberField(TEXT("still_deg"), StillDeg);
	Root->SetNumberField(TEXT("windows"), Windows);
	Root->SetNumberField(TEXT("dropped"), Dropped);
	Root->SetNumberField(TEXT("seconds"), FPlatformTime::Seconds() - T0);
	FString Text;
	const TSharedRef<TJsonWriter<>> Wr = TJsonWriterFactory<>::Create(&Text);
	FJsonSerializer::Serialize(Root.ToSharedRef(), Wr);
	const bool bOk = FFileHelper::SaveStringToFile(Text, *Out, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	State = bOk ? 2 : 3;
	if (!bOk) Error = TEXT("could not write ") + Out;
	UE_LOG(LogRDClutter26, Log, TEXT("RDCLUTTER26 piles: %d designs, %d pieces written, %d fell off, %.1f s%s -> %s"), Arr.Num(), Written, Dropped, FPlatformTime::Seconds() - T0, bTimedOut ? TEXT(" (timed out)") : TEXT(""), *Out);
	for (FDesign& D : Designs) { for (FPiece& P : D.Pieces) { if (P.Body) P.Body->DestroyComponent(); if (P.Mesh) P.Mesh->DestroyComponent(); } if (D.Floor) D.Floor->DestroyComponent(); }
	Designs.Empty();
}

FString ARDPileSettle26::StateLine() const
{
	static const TCHAR* Names[] = { TEXT("idle"), TEXT("settling"), TEXT("written"), TEXT("failed") };
	return FString::Printf(TEXT("piles|%s|%d|%d|%d|%.1f|%s"), Names[FMath::Clamp(State, 0, 3)], Designs.Num(), Written, Dropped, State == 1 ? FPlatformTime::Seconds() - T0 : 0.0, *Error);
}
