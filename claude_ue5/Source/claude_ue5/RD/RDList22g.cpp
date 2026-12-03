// The user's list of 2026-12-03 (docs/improvements22.txt, its plan docs/improvements22_plan.md), PR 9: the villages' work (item 8: "in the
// small towns, the towns folk do not have roles or jobs that they do. they should have their own goal tree with things that they
// accomplish and work at, just like in cities but at a smaller scale"). A terraced village's people (RDList15g.cpp's households) stood at
// one post each all day, on one clip. Now:
//  - its places of work, laid after its pieces and tables (LayVillageWork22): the square's well and cart and places to talk, a woodpile
//    with its chopping block, an anvil by one house, an outdoor bread oven, two benches at the square, two fields beyond the houses (a
//    scarecrow each), a feeding trough and hay, a landing where water lies within 150 m; never on a house's pad (2 m off it, its walls'
//    buttresses), the square's middle kept, each place 2 m from every other, on level dry ground off the roads, inside the village's 86 m
//  - each villager a role by its household and a draw from the village's id (SetVillageRole22): farmer, herder, woodcutter, smith (the
//    anvil's house), baker, water carrier, elder (one house), fisher (where there is water), child; its round the kinds of work of its role
//    (three or more for a grown-up, play and talk for a child), its own range of seconds at each (the cities' TownWorkSeconds, as SetJobs)
//  - its day (TickVillageWork22): to a free place of the next kind of its round, walked over the ground round what stands in the village (a
//    grid of 50 cm cells of the pieces' boxes and the trees' trunks, A*, its corners cut where the line is clear), its clip and prop there
//    (the first of the kind's clips its body has), then the next; stopped short it steps aside and tries again, the sixth time without
//    getting nearer it is put there (counted); home at evening and asleep at night as before (TickWildFarmDay), its way to its door
//    planned round the houses; dormant beyond 250 m as before (TickVillageFolk15).
// rd.VillageWork22 0: the old posts (and no places laid in a village laid while it is 0).
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "RD/RDTown.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Animation/AnimationAsset.h"
#include "Algo/Reverse.h"
#include "ProceduralMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList22g, Log, All);

static TAutoConsoleVariable<int32> CVarRDVillageWork22(TEXT("rd.VillageWork22"), 1,
	TEXT("The list of 2026-12-03 (item 8): 1 = a terraced village's people each have a role and a round of work between the village's places of work; 0 = as before (each at one post)"));
static bool RDL22gOn() { return CVarRDVillageWork22.GetValueOnGameThread() != 0; }

// (the grid's cells, its half size round the village's middle, what a piece's box is grown by (her capsule's 34 cm and a little), how far
// from the middle a place of work may be (metres: inside the palisade of PR 8, about 90 m))
static constexpr float RDL22gCell = 50.f, RDL22gGridR = 9600.f, RDL22gGrow = 40.f, RDL22gReachM = 86.f;

// the kinds of places (Work22's Jobs and Kinds bits), and a stroll when nothing of its round is free
enum : uint8 { RDL22gWell, RDL22gChop, RDL22gAnvil, RDL22gOven, RDL22gField, RDL22gPen, RDL22gBench, RDL22gCart, RDL22gChat, RDL22gFish, RDL22gPlay, RDL22gKinds,
	RDL22gWander = 254, RDL22gEnd = 255 };
static const TCHAR* const GRDL22gKindName[RDL22gKinds] = { TEXT("well"), TEXT("chop"), TEXT("anvil"), TEXT("oven"), TEXT("field"), TEXT("pen"), TEXT("bench"),
	TEXT("cart"), TEXT("chat"), TEXT("fish"), TEXT("play") };
static FString RDL22gKind(uint8 K) { return K < RDL22gKinds ? FString(GRDL22gKindName[K]) : K == RDL22gWander ? FString(TEXT("stroll")) : FString(TEXT("-")); }
/** work, not talk, play or a seat (a grown-up's three kinds a day are of these) */
static bool RDL22gIsWork(uint8 K) { return K < RDL22gKinds && K != RDL22gChat && K != RDL22gPlay && K != RDL22gBench; }

enum : uint8 { RDL22gFarmer, RDL22gHerder, RDL22gWoodcutter, RDL22gSmith, RDL22gBaker, RDL22gWater, RDL22gElder, RDL22gFisher, RDL22gChild, RDL22gRoles };
static const TCHAR* const GRDL22gRoleName[RDL22gRoles] = { TEXT("farmer"), TEXT("herder"), TEXT("woodcutter"), TEXT("smith"), TEXT("baker"), TEXT("water carrier"),
	TEXT("elder"), TEXT("fisher"), TEXT("child") };
// (each role's round, the kinds in turn)
static const uint8 GRDL22gRound[RDL22gRoles][6] = {
	{ RDL22gField, RDL22gWell, RDL22gField, RDL22gPen, RDL22gCart, RDL22gEnd },          // farmer
	{ RDL22gPen, RDL22gField, RDL22gWell, RDL22gPen, RDL22gCart, RDL22gEnd },            // herder
	{ RDL22gChop, RDL22gCart, RDL22gChop, RDL22gOven, RDL22gWell, RDL22gEnd },           // woodcutter
	{ RDL22gAnvil, RDL22gChop, RDL22gAnvil, RDL22gWell, RDL22gCart, RDL22gEnd },         // smith
	{ RDL22gOven, RDL22gWell, RDL22gOven, RDL22gField, RDL22gChat, RDL22gEnd },          // baker
	{ RDL22gWell, RDL22gOven, RDL22gWell, RDL22gPen, RDL22gChat, RDL22gEnd },            // water carrier
	{ RDL22gBench, RDL22gWell, RDL22gChat, RDL22gField, RDL22gCart, RDL22gEnd },         // elder
	{ RDL22gFish, RDL22gCart, RDL22gFish, RDL22gOven, RDL22gWell, RDL22gEnd },           // fisher
	{ RDL22gPlay, RDL22gChat, RDL22gPlay, RDL22gWell, RDL22gEnd, RDL22gEnd } };          // child
// (a grown-up's round with fewer than three kinds of work the village has: filled from these)
static const uint8 GRDL22gFill[] = { RDL22gWell, RDL22gCart, RDL22gField, RDL22gPen, RDL22gOven, RDL22gChop };

// (a kind's clips, the first its body has (the field's, the pen's and the landing's either), and what it holds: the NPC bodies have Stir,
// Crank, Tend, Scatter, SitDrink, SitTalk, CarryIdle and Talk (886's work clips), no Hammer or Forge (the Dwarf smith's alone))
struct FRDL22gClip { const TCHAR* Clip; const TCHAR* Prop; };
static const FRDL22gClip GRDL22gClips[RDL22gKinds][3] = {
	{ { TEXT("Crank"), nullptr }, { TEXT("Talk"), nullptr }, { nullptr, nullptr } },                       // well: the windlass
	{ { TEXT("Hammer"), TEXT("Hammer") }, { TEXT("Stir"), TEXT("Hammer") }, { TEXT("Tend"), nullptr } },  // chop
	{ { TEXT("Hammer"), TEXT("Hammer") }, { TEXT("Forge"), nullptr }, { TEXT("Stir"), TEXT("Hammer") } }, // anvil
	{ { TEXT("Stir"), TEXT("Ladle") }, { TEXT("Tend"), nullptr }, { nullptr, nullptr } },                 // oven
	{ { TEXT("Tend"), nullptr }, { TEXT("Scatter"), TEXT("Bowl") }, { nullptr, nullptr } },               // field
	{ { TEXT("Scatter"), TEXT("Bowl") }, { TEXT("Tend"), nullptr }, { nullptr, nullptr } },               // pen
	{ { TEXT("SitTalk"), nullptr }, { TEXT("SitDrink"), TEXT("Mug") }, { nullptr, nullptr } },            // bench
	{ { TEXT("CarryIdle"), nullptr }, { TEXT("Tend"), nullptr }, { nullptr, nullptr } },                  // cart
	{ { TEXT("Talk"), nullptr }, { nullptr, nullptr }, { nullptr, nullptr } },                            // chat
	{ { TEXT("Tend"), nullptr }, { TEXT("Scatter"), TEXT("Bowl") }, { nullptr, nullptr } },               // fish
	{ { nullptr, nullptr }, { nullptr, nullptr }, { nullptr, nullptr } } };                               // play
static bool RDL22gHas(const FRDTownsfolkDef& D, const TCHAR* Clip)
{
	if (!Clip) return false;
	const TObjectPtr<UAnimationAsset>* A = D.WorkClips.Find(FName(Clip));
	return A && *A;
}
static void RDL22gClipFor(const FRDTownsfolkDef& D, uint8 Kind, FRandomStream& Rs, FName& Clip, FName& Prop)
{
	Clip = NAME_None; Prop = NAME_None;
	if (Kind >= RDL22gKinds) return;
	TArray<int32> Have;
	for (int32 I = 0; I < 3; ++I) if (RDL22gHas(D, GRDL22gClips[Kind][I].Clip)) Have.Add(I);
	if (Have.Num() == 0) return;
	const bool bEither = Kind == RDL22gField || Kind == RDL22gPen || Kind == RDL22gFish;
	const int32 I = bEither ? Have[Rs.RandRange(0, Have.Num() - 1)] : Have[0];
	Clip = FName(GRDL22gClips[Kind][I].Clip);
	if (GRDL22gClips[Kind][I].Prop) Prop = FName(GRDL22gClips[Kind][I].Prop);
}

/** a point (metres) on a house's pad grown by Pad metres, or on the square's pad when bSquare */
static bool RDL22gInPad(const FRDWTerraces& T, const FVector2D& Q, float Pad, bool bSquare)
{
	for (const FRDWPad& Pd : T.Pads)
	{
		if (Pd.Kind == 0 && !bSquare) continue;
		const float A = FMath::DegreesToRadians(Pd.Yaw), Ca = FMath::Cos(A), Sa = FMath::Sin(A);
		const FVector2D D = Q - Pd.C;
		const float Lx = D.X * Ca + D.Y * Sa, Ly = -D.X * Sa + D.Y * Ca, G = Pd.Kind == 0 ? 0.f : Pad;
		if (FMath::Abs(Lx) <= Pd.Half.X + G && FMath::Abs(Ly) <= Pd.Half.Y + G) return true;
	}
	return false;
}

/** the chunk's piece whose mesh's name holds Word nearest At (metres), within Within cm */
static const UStaticMeshComponent* RDL22gFindPiece(const ARDWildChunk* C, const FVector2D& At, const TCHAR* Word, float Within)
{
	const UStaticMeshComponent* Best = nullptr; float Bd = Within;
	for (const UStaticMeshComponent* Sm : C->PlaceProps)
	{
		if (!IsValid(Sm) || !Sm->GetStaticMesh() || !Sm->GetStaticMesh()->GetName().Contains(Word)) continue;
		const float D = FVector2D::Distance(FVector2D(Sm->Bounds.Origin), At * 100.f);
		if (D < Bd) { Bd = D; Best = Sm; }
	}
	return Best;
}

// ================================================================================================ the ground walked
/** the village's grid: every solid piece of the chunks round it (its box through its transform, grown by RDL22gGrow) and the trees'
 *  trunks, rocks and bushes over 80 cm; what stands over 1.9 m off the ground (a lamp) or under it is left out */
static void RDL22gBuildGrid(const ARDDungeonGenerator& G, ARDDungeonGenerator::FVillage22& V)
{
	const FVector2D Mc = V.Mid * 100.f;
	const int32 N = FMath::CeilToInt(2.f * RDL22gGridR / RDL22gCell);
	V.GridN = N; V.GridO = Mc - FVector2D(RDL22gGridR, RDL22gGridR);
	V.Block.Reset(); V.Block.SetNumZeroed(N * N);
	auto Mark = [&](const FVector2D& Ctr, const FVector2D& Ax, const FVector2D& Ay, float Hx0, float Hy0)
	{
		const float Hx = Hx0 + RDL22gGrow, Hy = Hy0 + RDL22gGrow;
		const float Ex = FMath::Abs(Ax.X) * Hx + FMath::Abs(Ay.X) * Hy, Ey = FMath::Abs(Ax.Y) * Hx + FMath::Abs(Ay.Y) * Hy;
		const int32 X0 = FMath::Max(0, FMath::FloorToInt((Ctr.X - Ex - V.GridO.X) / RDL22gCell)), X1 = FMath::Min(N - 1, FMath::FloorToInt((Ctr.X + Ex - V.GridO.X) / RDL22gCell));
		const int32 Y0 = FMath::Max(0, FMath::FloorToInt((Ctr.Y - Ey - V.GridO.Y) / RDL22gCell)), Y1 = FMath::Min(N - 1, FMath::FloorToInt((Ctr.Y + Ey - V.GridO.Y) / RDL22gCell));
		for (int32 Y = Y0; Y <= Y1; ++Y)
			for (int32 X = X0; X <= X1; ++X)
			{
				const FVector2D Q = V.GridO + FVector2D((X + 0.5f) * RDL22gCell, (Y + 0.5f) * RDL22gCell) - Ctr;
				if (FMath::Abs(FVector2D::DotProduct(Q, Ax)) <= Hx && FMath::Abs(FVector2D::DotProduct(Q, Ay)) <= Hy) V.Block[Y * N + X] = 1;
			}
	};
	auto MarkBox = [&](const FTransform& T, const FBox& B)
	{
		const FVector Ctr = T.TransformPosition(B.GetCenter());
		const FVector E = B.GetExtent() * T.GetScale3D().GetAbs();
		if (FVector2D::Distance(FVector2D(Ctr), Mc) > RDL22gGridR + E.Size2D()) return;
		const float Gz = G.WildGroundZ(Ctr);
		if (Ctr.Z - E.Z > Gz + 190.f || Ctr.Z + E.Z < Gz + 8.f) return;
		const FVector2D Ax = FVector2D(T.GetRotation().RotateVector(FVector::XAxisVector)).GetSafeNormal(), Ay = FVector2D(T.GetRotation().RotateVector(FVector::YAxisVector)).GetSafeNormal();
		Mark(FVector2D(Ctr), Ax.IsNearlyZero() ? FVector2D(1, 0) : Ax, Ay.IsNearlyZero() ? FVector2D(0, 1) : Ay, E.X, E.Y);
	};
	const FBox Area(FVector(Mc.X - RDL22gGridR, Mc.Y - RDL22gGridR, -1e7), FVector(Mc.X + RDL22gGridR, Mc.Y + RDL22gGridR, 1e7));
	for (const auto& Kv : G.WildChunks)
	{
		const ARDWildChunk* C = Kv.Value;
		if (!IsValid(C) || FVector2D::Distance(FVector2D(C->GetActorLocation()), Mc) > RDL22gGridR + G.WildChunkM * 150.f) continue;
		for (const UStaticMeshComponent* Sm : C->PlaceProps)
		{
			if (!IsValid(Sm) || !Sm->GetStaticMesh() || Sm->GetCollisionEnabled() == ECollisionEnabled::NoCollision) continue;
			const FBox B = Sm->GetStaticMesh()->GetBoundingBox();
			if (const UInstancedStaticMeshComponent* Is = Cast<UInstancedStaticMeshComponent>(Sm))
			{
				for (int32 I = 0, Ni = Is->GetInstanceCount(); I < Ni; ++I) { FTransform It; if (Is->GetInstanceTransform(I, It, true)) MarkBox(It, B); }
			}
			else MarkBox(Sm->GetComponentTransform(), B);
		}
		for (const UHierarchicalInstancedStaticMeshComponent* Hm : C->Foliage)
		{
			if (!IsValid(Hm) || !Hm->GetStaticMesh()) continue;
			const FBox Mb = Hm->GetStaticMesh()->GetBoundingBox();
			for (const int32 I : Hm->GetInstancesOverlappingBox(Area, true))
			{
				FTransform It; if (!Hm->GetInstanceTransform(I, It, true)) continue;
				const FVector S = It.GetScale3D().GetAbs();
				const float H = (float)Mb.GetSize().Z * S.Z;
				if (H < 80.f) continue;
				// (a tree by its trunk (its crown is overhead), a rock or a bush by most of its half width)
				const float Rr = H >= 300.f ? 30.f : (float)FMath::Min(Mb.GetExtent().X * S.X, Mb.GetExtent().Y * S.Y) * 0.7f;
				Mark(FVector2D(It.GetLocation()), FVector2D(1, 0), FVector2D(0, 1), Rr, Rr);
			}
		}
	}
}

static TArray<float> GRDL22gCost;
static TArray<int32> GRDL22gFrom;
struct FRDL22gOpen { float F = 0.f; int32 I = 0; };

/** a way from A to B (cm) over the village's grid round what stands there: the cells' A* (diagonals only past two free sides), its corners
 *  cut where the line between two of its points crosses no blocked cell; its last point B when B's cell is free, else the free cell nearest
 *  it (the rest is glided). False: no grid, or no way within its cells */
static bool RDL22gPath(const ARDDungeonGenerator::FVillage22& V, const FVector& A, const FVector& B, TArray<FVector>& Out)
{
	Out.Reset();
	const int32 N = V.GridN;
	if (N <= 0 || V.Block.Num() != N * N) return false;
	auto CellOf = [&](const FVector& P) { return FIntPoint(FMath::FloorToInt((P.X - V.GridO.X) / RDL22gCell), FMath::FloorToInt((P.Y - V.GridO.Y) / RDL22gCell)); };
	auto Free = [&](const FIntPoint& C) { return C.X >= 0 && C.Y >= 0 && C.X < N && C.Y < N && V.Block[C.Y * N + C.X] == 0; };
	auto MidOf = [&](int32 I) { return FVector(V.GridO.X + (I % N + 0.5f) * RDL22gCell, V.GridO.Y + (I / N + 0.5f) * RDL22gCell, 0.f); };
	auto Nearest = [&](const FIntPoint& C, FIntPoint& Got) -> bool
	{
		if (Free(C)) { Got = C; return true; }
		for (int32 Rr = 1; Rr <= 10; ++Rr)
		{
			int32 Bd = MAX_int32;
			for (int32 Dy = -Rr; Dy <= Rr; ++Dy)
				for (int32 Dx = -Rr; Dx <= Rr; ++Dx)
					if (FMath::Max(FMath::Abs(Dx), FMath::Abs(Dy)) == Rr && Free(C + FIntPoint(Dx, Dy)) && Dx * Dx + Dy * Dy < Bd) { Bd = Dx * Dx + Dy * Dy; Got = C + FIntPoint(Dx, Dy); }
			if (Bd != MAX_int32) return true;
		}
		return false;
	};
	FIntPoint S, G;
	if (!Nearest(CellOf(A), S) || !Nearest(CellOf(B), G)) return false;
	const int32 Si = S.Y * N + S.X, Gi = G.Y * N + G.X;
	TArray<int32> Cells;
	if (Si != Gi)
	{
		GRDL22gCost.Init(MAX_flt, N * N); GRDL22gFrom.Init(-1, N * N);
		TArray<FRDL22gOpen> Open;
		auto Pred = [](const FRDL22gOpen& X, const FRDL22gOpen& Y) { return X.F < Y.F; };
		auto H = [&](int32 I) { const float Dx = (float)FMath::Abs(I % N - G.X), Dy = (float)FMath::Abs(I / N - G.Y); return FMath::Max(Dx, Dy) + 0.4142f * FMath::Min(Dx, Dy); };
		GRDL22gCost[Si] = 0.f;
		Open.HeapPush(FRDL22gOpen{ H(Si), Si }, Pred);
		static const int32 Dx8[8] = { 1, -1, 0, 0, 1, 1, -1, -1 }, Dy8[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
		int32 Expanded = 0; bool bGot = false;
		while (Open.Num() > 0 && Expanded < 90000)
		{
			FRDL22gOpen Cur; Open.HeapPop(Cur, Pred, EAllowShrinking::No);
			const float Gc = GRDL22gCost[Cur.I];
			if (Cur.F > Gc + H(Cur.I) + 1e-3f) continue;          // (a stale entry)
			if (Cur.I == Gi) { bGot = true; break; }
			++Expanded;
			const int32 X = Cur.I % N, Y = Cur.I / N;
			for (int32 K = 0; K < 8; ++K)
			{
				const FIntPoint Q(X + Dx8[K], Y + Dy8[K]);
				if (!Free(Q)) continue;
				if (K >= 4 && (!Free(FIntPoint(X + Dx8[K], Y)) || !Free(FIntPoint(X, Y + Dy8[K])))) continue;
				const int32 Qi = Q.Y * N + Q.X;
				const float Ng = Gc + (K >= 4 ? 1.4142f : 1.f);
				if (Ng >= GRDL22gCost[Qi]) continue;
				GRDL22gCost[Qi] = Ng; GRDL22gFrom[Qi] = Cur.I;
				Open.HeapPush(FRDL22gOpen{ Ng + H(Qi), Qi }, Pred);
			}
		}
		if (!bGot) return false;
		for (int32 I = Gi; I != -1 && I != Si; I = GRDL22gFrom[I]) Cells.Add(I);
		Algo::Reverse(Cells);
	}
	// (the corners cut: from each point on to the farthest the line reaches clear)
	TArray<FVector> Pts; Pts.Add(FVector(A.X, A.Y, 0.f));
	for (const int32 I : Cells) Pts.Add(MidOf(I));
	if (Free(CellOf(B))) { if (Cells.Num() > 0) Pts.Last() = FVector(B.X, B.Y, 0.f); else Pts.Add(FVector(B.X, B.Y, 0.f)); }
	else if (Cells.Num() == 0) Pts.Add(MidOf(Gi));
	auto Clear = [&](const FVector& P, const FVector& Q)
	{
		const int32 Ns = FMath::Max(1, FMath::CeilToInt(FVector::Dist2D(P, Q) / (RDL22gCell * 0.4f)));
		for (int32 I = 1; I < Ns; ++I) if (!Free(CellOf(FMath::Lerp(P, Q, (float)I / Ns)))) return false;
		return true;
	};
	int32 At = 0;
	while (At < Pts.Num() - 1)
	{
		int32 Nx = At + 1;
		while (Nx + 1 < Pts.Num() && Clear(Pts[At], Pts[Nx + 1])) ++Nx;
		Out.Add(Pts[Nx]);
		At = Nx;
	}
	return Out.Num() > 0;
}

// ================================================================================================ the places of work
void ARDDungeonGenerator::LayVillageWork22(ARDWildChunk* C, const FRDWildPlace& P)
{
	if (!RDL22gOn() || !bVillageFolk15 || !C || !C->Ground || !Wild.IsValid() || !Wild->bTerraces15) return;
	const TSharedPtr<const FRDWTerraces> Tr = Wild->TerracesAt(P.At.X, P.At.Y);
	if (!Tr.IsValid() || Tr->VillageId != P.Id) return;
	FVillage22& V = Villages22.Add(P.Id, FVillage22());
	V.Name = P.Name; V.Mid = P.At; V.Chunk = C;
	// (its own stream: the village's other draws and its tables' places are unchanged)
	FRandomStream R((int32)FRDWildWorld::Hash(P.Id, 2201, Wild->Seed));
	const FVector O = C->GetActorLocation();
	const FVector2D Mc = P.At;
	TArray<int32> HousePads;
	for (int32 I = 0; I < Tr->Pads.Num(); ++I) if (Tr->Pads[I].Kind == 1) HousePads.Add(I);
	V.Houses = HousePads.Num();
	int32 Laid = 0;
	auto YawOf = [](const FVector2D& D) { return FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)); };
	auto Dir = [](float Yaw) { return FVector2D(FMath::Cos(FMath::DegreesToRadians(Yaw)), FMath::Sin(FMath::DegreesToRadians(Yaw))); };
	// (a footprint (its middle Q in metres, its half sizes in cm): its corners 2 m off every house's pad (the long sides' buttresses reach
	// 1.5 m out) and off the square when bOffSquare, dry ground off the roads, level within 30 cm, nothing of the chunk within a metre
	// round it; Zm the ground's middle height under it)
	auto Fits = [&](const FVector2D& Q, float Yaw, float Hx, float Hy, float Hz, bool bOffSquare, float& Zm) -> bool
	{
		if (FVector2D::Distance(Q, Mc) > RDL22gReachM) return false;
		const FVector2D Ux = Dir(Yaw), Uy(-Ux.Y, Ux.X);
		for (const FVector2D& Cn : { FVector2D(0, 0), FVector2D(1, 1), FVector2D(-1, 1), FVector2D(1, -1), FVector2D(-1, -1) })
			if (RDL22gInPad(*Tr, Q + (Ux * (Cn.X * Hx) + Uy * (Cn.Y * Hy)) / 100.f, 2.f, bOffSquare)) return false;
		FRDWSample S; Wild->Sample(Q.X, Q.Y, S, false);
		if (S.Water > -1e8f || S.Road > 0.1f || S.Lava > 0.1f) return false;
		const FVector Mid(Q.X * 100.0, Q.Y * 100.0, 0.0);
		float Zmin, Zmax;
		if (!WildFootLevel14(Mid, Yaw, Hx, Hy, 30.f, Zmin, Zmax)) return false;
		if (!WildSpotFree14(C, FVector(Mid.X, Mid.Y, Zmin + 4.f + Hz), Yaw, FVector(Hx + 100.f, Hy + 100.f, Hz))) return false;
		Zm = (Zmin + Zmax) * 0.5f;
		return true;
	};
	// (where one stands to work: off the pads, 2 m from every other such place, nothing standing there (a seat's is in its bench))
	auto SpotOk = [&](const FVector2D& Q, bool bSeat) -> bool
	{
		if (FVector2D::Distance(Q, Mc) > RDL22gReachM + 2.f || RDL22gInPad(*Tr, Q, 0.6f, false)) return false;
		for (const FVillageSpot22& S : V.Spots) if (FVector2D::Distance(FVector2D(S.At) / 100.f, Q) < 2.f) return false;
		const FVector W(Q.X * 100.0, Q.Y * 100.0, 0.0);
		return bSeat || WildSpotFree14(C, FVector(W.X, W.Y, WildGroundZ(W) + 100.f), 0.f, FVector(28.f, 28.f, 60.f));
	};
	auto AddSpot = [&](uint8 Kind, const FVector2D& Q, float Yaw, bool bSeat = false) -> bool
	{
		if (!SpotOk(Q, bSeat)) return false;
		FVillageSpot22 S; S.Kind = Kind; S.Yaw = Yaw;
		S.At = FVector(Q.X * 100.0, Q.Y * 100.0, WildGroundZ(FVector(Q.X * 100.0, Q.Y * 100.0, 0.0)));
		V.Spots.Add(S);
		return true;
	};
	// (a piece of the generator's table (the castle's furniture) by its Adjust, at Scale; the grass cleared round it)
	auto LayPiece = [&](const FRDPiece* Pc, const FVector2D& Q, float Yaw, float Scale, float Zm)
	{
		const FVector Loc(Q.X * 100.0, Q.Y * 100.0, Zm);
		UStaticMeshComponent* Sm = NewObject<UStaticMeshComponent>(C);
		Sm->SetStaticMesh(Pc->Mesh);
		Sm->SetupAttachment(C->Ground);
		Sm->SetRelativeTransform(Pc->Adjust * FTransform(FRotator(0.f, Yaw, 0.f), Loc - O, FVector(Scale)));
		if (Pc->Material) Sm->SetMaterial(0, Pc->Material);
		if (!Pc->bCollision) Sm->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Sm->RegisterComponent();
		C->PlaceProps.Add(Sm);
		WildClearRect(C, Loc, Yaw, FVector2D(Pc->Size.X, Pc->Size.Y) * (0.5f * Scale) + FVector2D(60.f, 60.f), nullptr);
		++Laid;
	};
	// (a piece of the places' table (one of its kind's meshes, at its table scale), by its box: its middle on the point, its foot 3 cm in)
	struct FKindMesh { UStaticMesh* M = nullptr; float Sc = 1.f; FVector Half = FVector(50.f); };
	auto PickKind = [&](const TCHAR* Prefix, FKindMesh& K) -> bool
	{
		TArray<UStaticMesh*> Ms; WildPiecesOf(Prefix, Ms);
		if (Ms.Num() == 0) return false;
		K.M = Ms[R.RandRange(0, Ms.Num() - 1)];
		const float* Ks = WildPieceScale.Find(FName(*K.M->GetName()));
		K.Sc = Ks ? *Ks : 1.f;
		K.Half = K.M->GetBoundingBox().GetExtent() * K.Sc;
		return true;
	};
	auto LayKind = [&](const FKindMesh& K, const FVector2D& Q, float Yaw, float Zm)
	{
		const FQuat Qr = FRotator(0.f, Yaw, 0.f).Quaternion();
		const FBox B = K.M->GetBoundingBox();
		const FVector Off = Qr.RotateVector(FVector(B.GetCenter().X, B.GetCenter().Y, 0.0) * K.Sc) + FVector(0.0, 0.0, B.Min.Z * K.Sc);
		UStaticMeshComponent* Sm = NewObject<UStaticMeshComponent>(C);
		Sm->SetStaticMesh(K.M);
		Sm->SetupAttachment(C->Ground);
		Sm->SetRelativeTransform(FTransform(Qr, FVector(Q.X * 100.0, Q.Y * 100.0, Zm - 3.f) - Off - O, FVector(K.Sc)));
		Sm->RegisterComponent();
		C->PlaceProps.Add(Sm);
		WildClearRect(C, FVector(Q.X * 100.0, Q.Y * 100.0, Zm), Yaw, FVector2D(K.Half.X, K.Half.Y) + FVector2D(60.f, 60.f), nullptr);
		++Laid;
	};
	// (tries on rings round the middle, Rmin to Rmax metres, from an angle of the village's own: the point and the way to the middle)
	auto Ring = [&](float Rmin, float Rmax, TFunctionRef<bool(const FVector2D&, const FVector2D&)> Try) -> bool
	{
		const float A0 = R.FRandRange(0.f, 360.f);
		for (int32 Ri = 0; Ri < 6; ++Ri)
			for (int32 I = 0; I < 24; ++I)
			{
				const FVector2D U = Dir(A0 + I * 15.f + Ri * 7.5f);
				if (Try(Mc + U * FMath::Lerp(Rmin, Rmax, Ri / 5.f), -U)) return true;
			}
		return false;
	};

	// ---- the well (the square's, at its middle): two places at it, either side, facing it
	float WellR = 150.f;
	if (const UStaticMeshComponent* Wl = RDL22gFindPiece(C, Mc, TEXT("Well"), 400.f))
	{
		WellR = FMath::Max(Wl->Bounds.BoxExtent.X, Wl->Bounds.BoxExtent.Y);
		const FVector2D Wc = FVector2D(Wl->Bounds.Origin) / 100.f;
		const float A0 = R.FRandRange(0.f, 360.f);
		int32 Got = 0;
		for (const float Da : { 0.f, 180.f, 90.f, 270.f, 45.f, 225.f })
			if (Got < 2 && AddSpot(RDL22gWell, Wc + Dir(A0 + Da) * ((WellR + 45.f) / 100.f), A0 + Da + 180.f)) ++Got;
	}
	// ---- the square's cart: a place at its side toward the middle, another round it
	if (const UStaticMeshComponent* Ct = RDL22gFindPiece(C, Mc + FVector2D(6.f, -5.f), TEXT("Wagon"), 400.f))
	{
		const FVector2D Cc = FVector2D(Ct->Bounds.Origin) / 100.f;
		const FVector E = Ct->Bounds.BoxExtent;
		const float A0 = YawOf(Mc - Cc);
		int32 Got = 0;
		for (const float Da : { 0.f, 90.f, -90.f, 180.f })
		{
			const FVector2D U = Dir(A0 + Da);
			if (Got < 2 && AddSpot(RDL22gCart, Cc + U * ((FMath::Abs(U.X) * E.X + FMath::Abs(U.Y) * E.Y + 55.f) / 100.f), A0 + Da + 180.f)) ++Got;
		}
	}
	// ---- places to talk round the square, clear of the well, facing its middle
	{
		const float A0 = R.FRandRange(0.f, 360.f);
		int32 Got = 0;
		for (int32 I = 0; I < 16 && Got < 6; ++I)
		{
			const float Rr = FMath::Max(WellR / 100.f + 1.6f, 5.f) + (I % 3) * 0.8f;
			const FVector2D U = Dir(A0 + I * 47.f);
			if (AddSpot(RDL22gChat, Mc + U * Rr, YawOf(-U))) ++Got;
		}
	}
	// ---- two benches at the square's edge (10 to 11.5 m out), facing its middle: a seat each
	if (const FRDPiece* Bp = Piece(TEXT("Bench")); Bp && Bp->Mesh)
	{
		const float* Rs = TownWorkReach.Find(TEXT("SitDrink"));
		const bool bLongX = Bp->Size.X >= Bp->Size.Y;
		int32 Got = 0;
		for (int32 K = 0; K < 2; ++K)
			Ring(10.f, 11.5f, [&](const FVector2D& Q, const FVector2D& In) -> bool
			{
				if (Got > K) return true;
				const float Yaw = YawOf(In) - (bLongX ? 90.f : 0.f);
				float Zm;
				const FVector2D Seat = Q + In * ((Rs ? *Rs : 0.f) / 100.f);
				if (!Fits(Q, Yaw, (float)Bp->Size.X * 0.5f, (float)Bp->Size.Y * 0.5f, (float)Bp->Size.Z * 0.5f, false, Zm) || !SpotOk(Seat, true)) return false;
				LayPiece(Bp, Q, Yaw, 1.f, Zm);
				AddSpot(RDL22gBench, Seat, YawOf(In), true);
				++Got;
				return true;
			});
	}
	// ---- the woodpile and its chopping block between the square and the houses (15 to 26 m out): the block toward the middle, the
	// woodcutter on its far side from the pile; a second place at the pile's side, stacking
	{
		FKindMesh Wp, Bk;
		if (PickKind(TEXT("woodpile"), Wp) && PickKind(TEXT("log"), Bk))
			Ring(15.f, 26.f, [&](const FVector2D& Q, const FVector2D& In) -> bool
			{
				// (both turned to the middle: their X along In, their depth that way their half X)
				const float Yaw = YawOf(In);
				const FVector2D Qb = Q + In * ((Wp.Half.X + Bk.Half.X + 70.f) / 100.f), Sp = Qb + In * ((Bk.Half.X + 60.f) / 100.f);
				float Zw, Zb;
				if (!Fits(Q, Yaw, Wp.Half.X, Wp.Half.Y, Wp.Half.Z, true, Zw) || !Fits(Qb, Yaw, Bk.Half.X, Bk.Half.Y, Bk.Half.Z, true, Zb) || !SpotOk(Sp, false)) return false;
				LayKind(Wp, Q, Yaw, Zw); LayKind(Bk, Qb, Yaw, Zb);
				AddSpot(RDL22gChop, Sp, YawOf(-In));
				const FVector2D Sd(-In.Y, In.X);
				AddSpot(RDL22gChop, Q + Sd * ((Wp.Half.Y + 60.f) / 100.f), YawOf(-Sd));
				return true;
			});
	}
	// ---- the outdoor bread oven (the kit's, at 0.8), its mouth (+X) to the middle, the baker before it
	if (const FRDPiece* Op = Piece(TEXT("BreadOven")); Op && Op->Mesh)
	{
		const float Os = 0.8f;
		Ring(15.f, 26.f, [&](const FVector2D& Q, const FVector2D& In) -> bool
		{
			const float Yaw = YawOf(In);
			const FVector2D Sp = Q + In * (((float)Op->Size.X * Os * 0.5f + 60.f) / 100.f);
			float Zm;
			if (!Fits(Q, Yaw, (float)Op->Size.X * Os * 0.5f, (float)Op->Size.Y * Os * 0.5f, (float)Op->Size.Z * Os * 0.5f, true, Zm) || !SpotOk(Sp, false)) return false;
			LayPiece(Op, Q, Yaw, Os, Zm);
			AddSpot(RDL22gOven, Sp, YawOf(-In));
			return true;
		});
	}
	// ---- the anvil by one house: before its front door's side (the pad's +X, toward the square), off its pad, the smith between it and
	// the house's way, facing it
	if (const FRDPiece* Ap = Piece(TEXT("Anvil")); Ap && Ap->Mesh && HousePads.Num() > 0)
	{
		const float* Rh = TownWorkReach.Find(TEXT("Hammer"));
		const int32 H0 = R.RandRange(0, HousePads.Num() - 1);
		for (int32 Hk = 0; Hk < HousePads.Num() && V.SmithHouse < 0; ++Hk)
		{
			const int32 Hi = (H0 + Hk) % HousePads.Num();
			const FRDWPad& Pd = Tr->Pads[HousePads[Hi]];
			const FVector2D Ax = Dir(Pd.Yaw), Ay(-Ax.Y, Ax.X);
			for (const float Dd : { 3.5f, 5.f, 6.5f })
			{
				for (const float Ss : { 5.f, -5.f, 8.f, -8.f })
				{
					const FVector2D Q = Pd.C + Ax * (Pd.Half.X + Dd) + Ay * Ss, Sp = Q - Ax * ((Rh ? *Rh : 85.f) / 100.f);
					const float Yaw = Pd.Yaw + R.FRandRange(-20.f, 20.f);
					float Zm;
					if (!Fits(Q, Yaw, (float)Ap->Size.X * 0.5f, (float)Ap->Size.Y * 0.5f, (float)Ap->Size.Z * 0.5f, true, Zm) || !SpotOk(Sp, false)) continue;
					LayPiece(Ap, Q, Yaw, 1.f, Zm);
					AddSpot(RDL22gAnvil, Sp, YawOf(Ax));
					V.SmithHouse = Hi;
					break;
				}
				if (V.SmithHouse >= 0) break;
			}
		}
	}
	// ---- two fields beyond the houses (70 to 84 m out, 15 m apart): a scarecrow at each, four places round it along its rows
	{
		TArray<FVector2D> Plots;
		for (int32 K = 0; K < 2; ++K)
		{
			FKindMesh Sc;
			if (!PickKind(TEXT("scarecrow"), Sc)) break;
			Ring(70.f, 84.f, [&](const FVector2D& Q, const FVector2D& In) -> bool
			{
				for (const FVector2D& Pq : Plots) if (FVector2D::Distance(Pq, Q) < 15.f) return false;
				const float Yaw = YawOf(In);
				float Zm;
				if (!Fits(Q, Yaw, Sc.Half.X, Sc.Half.Y, Sc.Half.Z, true, Zm)) return false;
				const FVector2D Ux = In, Uy(-In.Y, In.X);
				TArray<FVector2D> Sps;
				for (const FVector2D& Cn : { FVector2D(1, 1), FVector2D(-1, 1), FVector2D(1, -1), FVector2D(-1, -1) })
				{
					const FVector2D Sp = Q + (Ux * Cn.X + Uy * Cn.Y) * 2.4f;
					FRDWSample S; Wild->Sample(Sp.X, Sp.Y, S, false);
					if (S.Water < -1e8f && SpotOk(Sp, false)) Sps.Add(Sp);
				}
				if (Sps.Num() < 2) return false;
				LayKind(Sc, Q, Yaw + 180.f, Zm);
				for (const FVector2D& Sp : Sps) AddSpot(RDL22gField, Sp, YawOf(Q - Sp));
				Plots.Add(Q);
				return true;
			});
		}
	}
	// ---- the pen: a feeding trough and a pile of hay 3 m from it beyond the houses (66 to 84 m out), a place before each
	{
		FKindMesh Tg, Hy;
		if (PickKind(TEXT("trough"), Tg) && PickKind(TEXT("hay"), Hy))
			Ring(66.f, 84.f, [&](const FVector2D& Q, const FVector2D& In) -> bool
			{
				const float Yaw = YawOf(In);
				const FVector2D Sd(-In.Y, In.X), Qh = Q + Sd * 3.f;
				// (the trough turned a quarter: its Y along In; the hay turned to the middle: its X along In)
				const FVector2D St = Q + In * ((Tg.Half.Y + 55.f) / 100.f), Sh = Qh + In * ((Hy.Half.X + 55.f) / 100.f);
				float Zt, Zh;
				if (!Fits(Q, Yaw + 90.f, Tg.Half.X, Tg.Half.Y, Tg.Half.Z, true, Zt) || !Fits(Qh, Yaw, Hy.Half.X, Hy.Half.Y, Hy.Half.Z, true, Zh) || !SpotOk(St, false)) return false;
				LayKind(Tg, Q, Yaw + 90.f, Zt); LayKind(Hy, Qh, Yaw, Zh);
				AddSpot(RDL22gPen, St, YawOf(-In));
				AddSpot(RDL22gPen, Sh, YawOf(-In));
				return true;
			});
	}
	// ---- the water within 150 m (no hot spring): the landing on its shore when the shore is inside the village's reach, else at the
	// village's edge on the way to it (the nets mended there)
	{
		const float A0 = R.FRandRange(0.f, 360.f);
		for (int32 I = 0; I < 16 && !V.bWater; ++I)
		{
			const FVector2D U = Dir(A0 + I * 22.5f);
			FVector2D Last = Mc; bool bDry = false;
			for (float D = 20.f; D <= 150.f; D += 5.f)
			{
				const FVector2D Q = Mc + U * D;
				FRDWSample S; Wild->Sample(Q.X, Q.Y, S, false);
				const bool bWet = S.WaterKind != 0 && S.WaterKind != 6 && S.Water > S.H + 0.2f;
				if (!bWet) { Last = Q; bDry = true; continue; }
				if (!bDry) break;
				const FVector2D Sp = FVector2D::Distance(Last, Mc) <= RDL22gReachM ? Last : Mc + U * (RDL22gReachM - 1.f);
				V.bWater = AddSpot(RDL22gFish, Sp, YawOf(U));
				break;
			}
		}
	}
	// (the elder's house: one other than the smith's)
	if (HousePads.Num() > 1)
	{
		V.ElderHouse = (int32)(FRDWildWorld::Hash(P.Id, 2202, Wild->Seed) % (uint32)HousePads.Num());
		if (V.ElderHouse == V.SmithHouse) V.ElderHouse = (V.ElderHouse + 1) % HousePads.Num();
	}
	TArray<int32> Per; Per.SetNumZeroed(RDL22gKinds);
	for (const FVillageSpot22& S : V.Spots) ++Per[S.Kind];
	UE_LOG(LogRDList22g, Log, TEXT("RDVILLAGEWORK22 %s: %d places (well %d, chop %d, anvil %d, oven %d, field %d, pen %d, bench %d, cart %d, chat %d, fish %d), %d pieces, smith's house %d, elder's %d"),
		*P.Name, V.Spots.Num(), Per[RDL22gWell], Per[RDL22gChop], Per[RDL22gAnvil], Per[RDL22gOven], Per[RDL22gField], Per[RDL22gPen], Per[RDL22gBench], Per[RDL22gCart], Per[RDL22gChat], Per[RDL22gFish],
		Laid, V.SmithHouse, V.ElderHouse);
}

// ================================================================================================ the villagers' roles
void ARDDungeonGenerator::SetVillageRole22(ARDTownsfolk* T, const FRDWildPlace& P, int32 HouseK, int32 K, int32 Body)
{
	FVillage22* V = Villages22.Find(P.Id);
	if (!T || !V || !RDL22gOn() || !Wild.IsValid() || T->IsWildDead14() || !Townsfolk.IsValidIndex(T->Def)) return;
	FRDVillageWork22& W = T->Work22;
	const uint32 Hv = FRDWildWorld::Hash(P.Id, 2210, Wild->Seed), Hk = FRDWildWorld::Hash(P.Id, 2220 + HouseK * 8 + K, Wild->Seed);
	W.Rs.Initialize((int32)Hk);
	auto Has = [&](uint8 Kind) { return V->Spots.ContainsByPredicate([Kind](const FVillageSpot22& S) { return S.Kind == Kind; }); };
	// (the household's trade by its house: the anvil's house the smith's, one house the elder's, the others from the village's draw; the
	// woman of the house another trade, the rest of the grown-ups their own draw; the children play)
	TArray<uint8> Pool = { RDL22gFarmer, RDL22gHerder, RDL22gWoodcutter, RDL22gBaker, RDL22gWater };
	if (Has(RDL22gFish)) Pool.Add(RDL22gFisher);
	uint8 Role = RDL22gChild;
	if (Body != 2)
	{
		const uint8 House = HouseK == V->SmithHouse ? (uint8)RDL22gSmith : HouseK == V->ElderHouse ? (uint8)RDL22gElder : Pool[(Hv + (uint32)HouseK) % (uint32)Pool.Num()];
		if (K == 0) Role = House;
		else if (K == 1)
		{
			static const uint8 Wf[4] = { RDL22gBaker, RDL22gWater, RDL22gFarmer, RDL22gHerder };
			const uint32 I = (Hv >> 4) + (uint32)HouseK;
			Role = Wf[I % 4u];
			if (Role == House) Role = Wf[(I + 1u) % 4u];
		}
		else Role = Pool[(Hk >> 3) % (uint32)Pool.Num()];
	}
	// (its round: its role's kinds the village has (a bench only for a body with a seated clip); a grown-up's filled to three kinds of work)
	const FRDTownsfolkDef& D = Townsfolk[T->Def];
	auto Usable = [&](uint8 Kind) { return Kind == RDL22gPlay || (Has(Kind) && (Kind != RDL22gBench || RDL22gHas(D, TEXT("SitTalk")) || RDL22gHas(D, TEXT("SitDrink")))); };
	W.Jobs.Reset();
	for (const uint8 Kd : GRDL22gRound[Role]) if (Kd != RDL22gEnd && Usable(Kd)) W.Jobs.Add(Kd);
	if (Role != RDL22gChild)
	{
		auto WorkKinds = [&]() { TSet<uint8> S; for (const uint8 J : W.Jobs) if (RDL22gIsWork(J)) S.Add(J); return S.Num(); };
		for (const uint8 Kd : GRDL22gFill)
		{
			if (WorkKinds() >= 3) break;
			if (Usable(Kd) && !W.Jobs.Contains(Kd)) W.Jobs.Add(Kd);
		}
	}
	if (W.Jobs.Num() == 0) return;
	W.Role = Role; W.Village = P.Id; W.bHas = true;
	// (its own range of seconds at a place, as a city's townsperson's (SetJobs): its least from TownWorkSeconds, its most 1.6 to 2.4 times)
	W.Min = W.Rs.FRandRange(TownWorkSeconds.X, FMath::Max(TownWorkSeconds.X, TownWorkSeconds.Y * 0.6f));
	W.Max = W.Min * W.Rs.FRandRange(1.6f, 2.4f);
	W.JobI = W.Rs.RandRange(0, W.Jobs.Num() - 1) - 1;
	W.OldPost = T->Post; W.OldYaw = T->HomeYaw; W.OldWork = T->StandWork; W.OldProp = T->StandProp; W.Speed0 = T->Speed;
	W.bOn = true; W.State = 0; W.NextAt = (GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f) + W.Rs.FRandRange(0.5f, 6.f);
	// (its calling in its title: "talk to the smith of Hawkby")
	const bool bThe = Role == RDL22gSmith || Role == RDL22gElder;
	T->SetTitle(FString::Printf(TEXT("%s %s of %s"), bThe ? TEXT("the") : TEXT("a"), GRDL22gRoleName[Role], *P.Name));
}

// ================================================================================================ their day
void ARDDungeonGenerator::TickVillageWork22()
{
	UWorld* Wd = GetWorld();
	if (!Wd) return;
	const float Now = Wd->GetTimeSeconds();
	const bool bOn = RDL22gOn();
	for (auto It = Villages22.CreateIterator(); It; ++It) if (!It->Value.Chunk.IsValid()) It.RemoveCurrent();
	// (a village's ground read again every 30 s (the chunks round it come and go, their trees with them): one village a frame)
	for (auto& Kv : Villages22)
		if (Kv.Value.GridN == 0 || Now - Kv.Value.GridAt > 30.f || Now < Kv.Value.GridAt) { RDL22gBuildGrid(*this, Kv.Value); Kv.Value.GridAt = Now; break; }
	auto GroundAt = [&](const FVector& Q) { return FVector(Q.X, Q.Y, WildGroundZ(FVector(Q.X, Q.Y, 0.0)) + 94.f); };
	// (its place let go, its prop and clip put down, its own walking speed)
	auto EndJob = [&](ARDTownsfolk* T, FVillage22* V, bool bClip)
	{
		FRDVillageWork22& W = T->Work22;
		if (V && V->Spots.IsValidIndex(W.Spot) && V->Spots[W.Spot].By.Get() == T) V->Spots[W.Spot].By.Reset();
		W.Spot = -1; W.HopsLeft = 0;
		T->StandWork = NAME_None; T->StandProp = NAME_None;
		if (W.Speed0 > 0.f) T->Speed = W.Speed0;
		if (!bClip) return;
		T->SetProp(NAME_None);
		if (T->Act == 2) T->Act = 0;
		T->SetClip(T->Path.Num() > 0);
	};
	// (a way to a point round what stands in the village (RDL22gPath), else straight)
	auto Go = [&](ARDTownsfolk* T, FVillage22& V, const FVector& To)
	{
		TArray<FVector> Pts;
		if (!RDL22gPath(V, T->GetActorLocation(), To, Pts)) { Pts.Reset(); Pts.Add(To); }
		for (FVector& Q : Pts) Q = GroundAt(Q);
		T->Path = Pts; T->Act = 0; ++T->Walks;
		T->Work22.To = FVector(To.X, To.Y, 0.f); T->Work22.State = 1;
	};
	// (a free point of the grid About (cm) within Rmin..Rmax cm)
	auto FreeNear = [&](FVillage22& V, FRandomStream& Rs, const FVector& About, float Rmin, float Rmax, FVector& Got) -> bool
	{
		for (int32 Tr = 0; Tr < 10; ++Tr)
		{
			const FVector Q = About + FRotator(0.f, Rs.FRandRange(0.f, 360.f), 0.f).RotateVector(FVector(Rs.FRandRange(Rmin, Rmax), 0.f, 0.f));
			const int32 X = FMath::FloorToInt((Q.X - V.GridO.X) / RDL22gCell), Y = FMath::FloorToInt((Q.Y - V.GridO.Y) / RDL22gCell);
			if (V.GridN <= 0 || X < 0 || Y < 0 || X >= V.GridN || Y >= V.GridN || V.Block[Y * V.GridN + X] != 0) continue;
			if (FVector2D::Distance(FVector2D(Q) / 100.f, V.Mid) > RDL22gReachM) continue;
			Got = FVector(Q.X, Q.Y, 0.f); return true;
		}
		return false;
	};
	auto Start = [&](FRDVillageWork22& W, uint8 Kind, int32 J)
	{
		W.Job = Kind; W.JobI = J; W.BestD = 1e9f; W.Tries = 0; W.bFirst = true;
	};
	// (the next of its round with a free place (its own last one passed by), there by its way)
	auto NextJob = [&](ARDTownsfolk* T, FVillage22& V) -> bool
	{
		FRDVillageWork22& W = T->Work22;
		const FVector L = T->GetActorLocation();
		const int32 Nj = W.Jobs.Num();
		T->StandWork = NAME_None; T->StandProp = NAME_None; T->SetProp(NAME_None);
		for (int32 K = 1; K <= Nj; ++K)
		{
			const int32 J = (W.JobI + K) % Nj;
			const uint8 Kind = W.Jobs[J];
			if (Kind == RDL22gPlay)
			{
				// (play: running about a point near the square, a few short runs with a breath between)
				FVector C0, Hop;
				if (!FreeNear(V, W.Rs, FVector(V.Mid.X * 100.0, V.Mid.Y * 100.0, 0.0), 600.f, 1600.f, C0) || !FreeNear(V, W.Rs, C0, 200.f, 500.f, Hop)) continue;
				Start(W, Kind, J); W.Spot = -1; W.PlayAt = C0; W.HopsLeft = W.Rs.RandRange(3, 6); W.Clip = NAME_None; W.Prop = NAME_None; W.Yaw = W.Rs.FRandRange(0.f, 360.f);
				if (W.Speed0 > 0.f) T->Speed = W.Speed0 * 1.35f;
				Go(T, V, Hop);
				return true;
			}
			TArray<int32> Free;
			for (int32 S = 0; S < V.Spots.Num(); ++S)
			{
				const FVillageSpot22& Sp = V.Spots[S];
				const ARDTownsfolk* By = Sp.By.Get();
				if (Sp.Kind == Kind && (!By || By == T || By->IsWildDead14()) && FVector::Dist2D(Sp.At, L) > 150.f) Free.Add(S);
			}
			if (Free.Num() == 0) continue;
			const int32 S = Free[W.Rs.RandRange(0, Free.Num() - 1)];
			V.Spots[S].By = T;
			Start(W, Kind, J); W.Spot = S; W.Yaw = V.Spots[S].Yaw;
			RDL22gClipFor(Townsfolk[T->Def], Kind, W.Rs, W.Clip, W.Prop);
			Go(T, V, V.Spots[S].At);
			return true;
		}
		// (nothing of its round free: a stroll a few metres off, then it looks again)
		FVector To;
		if (!FreeNear(V, W.Rs, L, 400.f, 1000.f, To)) return false;
		Start(W, RDL22gWander, W.JobI); W.Spot = -1; W.Clip = NAME_None; W.Prop = NAME_None; W.Yaw = W.Rs.FRandRange(0.f, 360.f);
		Go(T, V, To);
		return true;
	};
	// (there: its clip, its prop, its time (a run of play a breath))
	auto Begin = [&](ARDTownsfolk* T, float At)
	{
		FRDVillageWork22& W = T->Work22;
		W.State = 2; ++W.Reached; W.Tries = 0; W.BestD = 1e9f;
		T->Post = FVector(W.To.X, W.To.Y, WildGroundZ(FVector(W.To.X, W.To.Y, 0.0)) + 92.f);
		T->HomeYaw = W.Yaw;
		if (W.Job == RDL22gPlay) { ++W.Hops; W.Until = At + W.Rs.FRandRange(0.8f, 3.f); }
		else if (W.Job == RDL22gWander) W.Until = At + W.Rs.FRandRange(3.f, 6.f);
		else { T->StandWork = W.Clip; T->StandProp = W.Prop; W.Until = At + W.Rs.FRandRange(W.Min, W.Max); }
		if (W.bFirst && W.Job < RDL22gKinds) { ++W.Done; W.Kinds |= 1u << W.Job; }
		W.bFirst = false;
	};
	for (const TWeakObjectPtr<ARDTownsfolk>& Wk : WildVillageFolk15)
	{
		ARDTownsfolk* T = Wk.Get();
		if (!IsValid(T) || !T->Work22.bHas) continue;
		FRDVillageWork22& W = T->Work22;
		FVillage22* V = Villages22.Find(W.Village);
		// (switched off (or its village gone): back to its old post, its old work)
		if (!bOn || !V)
		{
			if (W.bOn)
			{
				EndJob(T, V, true);
				W.bOn = false; W.State = 0;
				T->Post = W.OldPost; T->HomeYaw = W.OldYaw; T->StandWork = W.OldWork; T->StandProp = W.OldProp;
				if (!T->bWentHome && !T->bWildIndoors) { T->Path.Reset(); T->Act = 0; }
			}
			continue;
		}
		if (!W.bOn) { W.bOn = true; W.State = 0; W.NextAt = Now; }
		if (T->IsWildDead14()) { if (W.Spot >= 0) EndJob(T, V, false); continue; }
		if (!T->IsActorTickEnabled() || Now < W.NextAt) continue;          // (dormant beyond 250 m)
		W.NextAt = Now + 0.25f;
		// (struck, running, turned on her: its place let go, its round taken up again after; spoken to: its work waits)
		if (T->IsWildFleeing14() || T->IsWildHostile14())
		{
			if (W.State == 1 || W.State == 2) { EndJob(T, V, false); W.State = 0; }
			W.NextAt = Now + 2.f;
			continue;
		}
		if (Now < T->FaceUntil) { if (W.State == 2) W.Until += 0.25f; continue; }
		// (home at evening, asleep at night: TickWildFarmDay's; its way to its door round the houses)
		if (T->bWentHome || T->bWildIndoors || T->bInBed)
		{
			if (W.State != 3)
			{
				EndJob(T, V, true);
				W.State = 3; W.Tries = 0;
				if (!T->bWildIndoors) { TArray<FVector> Pts; if (RDL22gPath(*V, T->GetActorLocation(), T->WildDoorOut, Pts)) { for (FVector& Q : Pts) Q = GroundAt(Q); T->Path = Pts; T->Act = 0; } }
			}
			else if (!T->bWildIndoors && T->Path.Num() == 0 && FVector::Dist2D(T->GetActorLocation(), T->WildDoorOut) > 150.f && W.Tries < 3)
			{
				++W.Tries; W.NextAt = Now + 1.f;
				TArray<FVector> Pts; if (RDL22gPath(*V, T->GetActorLocation(), T->WildDoorOut, Pts)) { for (FVector& Q : Pts) Q = GroundAt(Q); T->Path = Pts; T->Act = 0; }
			}
			continue;
		}
		if (W.State == 3) { W.State = 0; W.NextAt = Now + W.Rs.FRandRange(0.5f, 4.f); continue; }          // (the morning)
		const FVector L = T->GetActorLocation();
		switch (W.State)
		{
		case 0:
			if (!NextJob(T, *V)) W.NextAt = Now + 3.f;
			break;
		case 1:
		{
			if (T->Path.Num() > 0 || T->Act == 2) break;          // (on its way, or gliding its last steps)
			const float D = FVector::Dist2D(L, W.To);
			if (D < 10.f) { Begin(T, Now); break; }
			// (its way's end beside its place (a seat in its bench, a place by a piece's grown box): the last steps glided, as a city's)
			if (D < 170.f) { T->GlideTo = FVector(W.To.X, W.To.Y, L.Z); T->Act = 2; break; }
			// (stopped short (another villager, a piece the grid did not hold): a step aside and the way again; the sixth time without
			// getting nearer, put there)
			++W.Blocks;
			if (D < W.BestD - 50.f) { W.BestD = D; W.Tries = 0; } else ++W.Tries;
			if (W.Tries >= 6)
			{
				T->SetActorLocation(FVector(W.To.X, W.To.Y, WildGroundZ(FVector(W.To.X, W.To.Y, 0.0)) + 92.f));
				++W.Puts; Begin(T, Now);
				break;
			}
			const FVector To = W.To, Dv = (To - L).GetSafeNormal2D(), Side(-Dv.Y, Dv.X, 0.f);
			Go(T, *V, To);
			const FVector Sd = L + Side * ((W.Tries % 2) ? 150.f : -150.f);
			const int32 X = FMath::FloorToInt((Sd.X - V->GridO.X) / RDL22gCell), Y = FMath::FloorToInt((Sd.Y - V->GridO.Y) / RDL22gCell);
			if (V->GridN > 0 && X >= 0 && Y >= 0 && X < V->GridN && Y < V->GridN && V->Block[Y * V->GridN + X] == 0)
			{
				TArray<FVector> Pts;
				if (RDL22gPath(*V, Sd, To, Pts)) { for (FVector& Q : Pts) Q = GroundAt(Q); T->Path = Pts; }
				T->Path.Insert(GroundAt(Sd), 0);
			}
			W.NextAt = Now + 0.6f;
			break;
		}
		case 2:
			if (Now < W.Until) break;
			if (W.Job == RDL22gPlay && W.HopsLeft > 0)
			{
				FVector Hop;
				--W.HopsLeft;
				if (FreeNear(*V, W.Rs, W.PlayAt, 200.f, 500.f, Hop) && FVector::Dist2D(Hop, L) > 200.f) { W.Yaw = W.Rs.FRandRange(0.f, 360.f); W.Tries = 0; W.BestD = 1e9f; Go(T, *V, Hop); break; }
			}
			EndJob(T, V, true);
			W.State = 0; W.NextAt = Now + W.Rs.FRandRange(0.3f, 1.5f);
			break;
		default:
			W.State = 0;
			break;
		}
	}
}

// ================================================================================================ tests
TArray<FString> ARDDungeonGenerator::GetVillageWork22(const FString& Village) const
{
	// ("actor|title|role|state|job|spot|to x|to y|jobs done|kinds done (comma)|reached|put there|stopped short|play runs|least s|most s|x|y|z|
	// asleep|indoors|dormant|clip|its round (comma)|s left")
	TArray<FString> Out;
	const UWorld* Wd = GetWorld();
	const float Now = Wd ? Wd->GetTimeSeconds() : 0.f;
	static const TCHAR* States[] = { TEXT("between"), TEXT("going"), TEXT("working"), TEXT("home") };
	for (const TWeakObjectPtr<ARDTownsfolk>& Wk : WildVillageFolk15)
	{
		const ARDTownsfolk* T = Wk.Get();
		if (!T || !T->Work22.bHas) continue;
		const FRDVillageWork22& W = T->Work22;
		const FVillage22* V = Villages22.Find(W.Village);
		if (!V || V->Name != Village) continue;
		TArray<FString> Kd, Jb;
		for (int32 K = 0; K < RDL22gKinds; ++K) if (W.Kinds & (1u << K)) Kd.Add(FString(GRDL22gKindName[K]));
		for (const uint8 J : W.Jobs) Jb.Add(RDL22gKind(J));
		const FVector L = T->GetActorLocation();
		Out.Add(FString::Printf(TEXT("%s|%s|%s|%s|%s|%d|%.0f|%.0f|%d|%s|%d|%d|%d|%d|%.1f|%.1f|%.0f|%.0f|%.0f|%d|%d|%d|%s|%s|%.1f"), *T->GetName(), *T->Title,
			W.Role < RDL22gRoles ? GRDL22gRoleName[W.Role] : TEXT("?"), W.bOn ? States[FMath::Min<int32>(W.State, 3)] : TEXT("off"), *RDL22gKind(W.Job), W.Spot, W.To.X, W.To.Y,
			W.Done, *FString::Join(Kd, TEXT(",")), W.Reached, W.Puts, W.Blocks, W.Hops, W.Min, W.Max, L.X, L.Y, L.Z, T->IsSleeping() ? 1 : 0, T->IsWildIndoors() ? 1 : 0,
			T->IsActorTickEnabled() ? 0 : 1, *T->GetClipName(), *FString::Join(Jb, TEXT(",")), W.State == 2 ? FMath::Max(0.f, W.Until - Now) : 0.f));
	}
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetVillageSpots22(const FString& Village) const
{
	// ("kind|x|y|z|yaw|taken by (its actor, - for none)", then "grid|cells|blocked|built at s")
	TArray<FString> Out;
	for (const auto& Kv : Villages22)
	{
		const FVillage22& V = Kv.Value;
		if (V.Name != Village) continue;
		for (const FVillageSpot22& S : V.Spots)
			Out.Add(FString::Printf(TEXT("%s|%.0f|%.0f|%.0f|%.1f|%s"), *RDL22gKind(S.Kind), S.At.X, S.At.Y, S.At.Z, S.Yaw, S.By.IsValid() ? *S.By->GetName() : TEXT("-")));
		int32 Blocked = 0;
		for (const uint8 B : V.Block) Blocked += B;
		Out.Add(FString::Printf(TEXT("grid|%d|%d|%.1f|%d|%d"), V.Block.Num(), Blocked, V.GridAt, V.SmithHouse, V.ElderHouse));
		break;
	}
	return Out;
}
