// The user's list of 2026-11-22 (docs/improvements16.txt, "the city of heaven"; the plan docs/improvements16_plan.md), its twentieth
// phase, Heaven's storeys:
// - every home, office block and wide trade of two storeys or more gets floors between its storeys, a stair core at a back corner and
//   a lift (a platform she rides) to each floor and the roof;
// - the core: three strips of four tiles from the back wall (the two stair strips, the lift's strip), the flights switching back from
//   strip to strip, a landing tile at each end, the slab above each flight open with rails round it; the lift's shaft at the corner of
//   its strip, glass on its two inner sides, an invisible gate at each floor's entry while the platform is not there;
// - each upper storey furnished as its building's kind (desks and shelves in an office, a flat's bed, sofa, table, kitchen and media
//   wall in a home, shelves and tables in a trade), batched as the building's interior (hidden unless seen, the seventh phase);
// - its own random streams (each building's seed): the plan's streams and what is placed from them are unchanged.
#include "RD/RDDungeonGenerator.h"
#include "HAL/IConsoleManager.h"
#include "RD/RDSection.h"
#include "Misc/ScopeExit.h"
#include "RD/RDTown.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDHeaven20, Log, All);

static const FIntPoint RDH20Dir4[4] = { FIntPoint(-1, 0), FIntPoint(1, 0), FIntPoint(0, -1), FIntPoint(0, 1) };
static const FName RDLiftTag20(TEXT("HeavenLift20"));
static TAutoConsoleVariable<int32> CVarRDStoreys20(TEXT("rd.Storeys20"), 1, TEXT("Heaven's storeys (floors, stair and lift cores, upper storeys' furniture): 1 built, 0 not (tests: the frame rate with and without them; a town built after the change)"));

// (the storeys' surfaces over the section's floor: the ground's Modern.Floor at 2 has its top at 4; a slab at 2 + 300 k, its top at
// 4 + 300 k, its underside at 300 k - 28; the roof at 2 + 300 N, 24 thick)
static float RDH20Floor(int32 K) { return 4.f + 300.f * K; }
static float RDH20Roof(int32 N) { return 26.f + 300.f * N; }
// (the list of 2026-12-01: "in citizens' homes, the floor of the lift shimmers": the platform's top stood at the ground floor's top (4 cm),
// two faces on one plane; drawn 1.5 cm over the floor it stands at (her capsule rides it by its collision, the same lift))
static TAutoConsoleVariable<int32> CVarRDShimmer21(TEXT("rd.Shimmer21"), 1, TEXT("Heaven's shimmer fixes (1): the lift platform 1.5 cm over the floor and the stair's nosing a piece of its own; 0 as before (tests: the probe's reading without them); read as a town is built"));
static float RDH21Lift() { return CVarRDShimmer21.GetValueOnGameThread() ? 1.5f : 0.f; }
#define RDH21PlatformLift RDH21Lift()
// (a landing's doors: each leaf's width shut is half the opening; open, a leaf keeps 8 % of it at its outer edge (slid into the frame))
static constexpr float RDH21DoorH = 215.f;

// ------------------------------------------------------------------------------------------------ the core's place
bool ARDSection::CoreWanted20(int32 BI) const
{
	if (!TownBlds.IsValidIndex(BI) || !Generator) return false;
	const FTownBld& B = TownBlds[BI];
	const int32 Nx = B.DoorSide < 2 ? B.Max.X - B.Min.X : B.Max.Y - B.Min.Y;
	const int32 Ny = B.DoorSide < 2 ? B.Max.Y - B.Min.Y : B.Max.X - B.Min.X;
	// (the list of 2026-12-03 (the second), PR 6: the hotel of three to five storeys too, under rd.Plans23)
	const bool bKind = B.Kind == TK_Home || B.Kind == TK_Office || (B.Kind == TK_Tavern && RDPlans23On()) || (B.Kind != TK_SkyTower && B.Kind != TK_Shop && B.Kind != TK_Research && Ny >= 8);
	return bKind && B.Storeys >= 2 && B.State == 0 && Nx >= 4 && Ny >= 4 && Generator->Piece(TEXT("Heaven.Stair20")) && CVarRDStoreys20.GetValueOnGameThread() != 0;
}

bool ARDSection::HeavenCorePlan20(int32 BI)
{
	const FTownBld& B = TownBlds[BI];
	const float M = Generator->TileSize;
	const int32 Nx = B.DoorSide < 2 ? B.Max.X - B.Min.X : B.Max.Y - B.Min.Y;
	const int32 Ny = B.DoorSide < 2 ? B.Max.Y - B.Min.Y : B.Max.X - B.Min.X;
	if (!CoreWanted20(BI)) return false;
	const float Hx = Nx * M * 0.5f, Hy = Ny * M * 0.5f;
	const int32 DoorCell = B.DoorSide < 2 ? B.DoorTile.Y - B.Min.Y : B.DoorTile.X - B.Min.X;
	const FVector Yw = FRotator(0, TownBldYaw(B), 0).RotateVector(FVector(0, 1, 0));
	const bool bYUp = (B.DoorSide < 2 ? Yw.Y : Yw.X) > 0.f;
	const int32 DoorK = bYUp ? DoorCell : Ny - 1 - DoorCell;
	const float DoorY = (DoorK + 0.5f) * M - Hy;
	// (the back corner away from the door's column first)
	for (const float Sgn : { DoorY >= 0.f ? 1.f : -1.f, DoorY >= 0.f ? -1.f : 1.f })
	{
		FCore20 C; C.Bld = BI; C.N = B.Storeys; C.Sgn = Sgn; C.X0 = -Hx; C.Y0 = Sgn > 0.f ? -Hy : Hy;
		// (the list of 2026-12-05, PR 5: "no way to get from the datacenter floor to the stairs": with the lift's strip at the core's front, an even
		// storey's landings (the stair strips' tile 0) touched only the shaft's glass, the opening's rails and the flight; the lift's strip against
		// the back wall puts the second stair strip's landing beside the row before the core on every storey (rd.DcStairs24, RDList24e.cpp))
		extern bool RDDcStairs24On();
		C.bBack24 = RDDcStairs24On();
		// (the list of 2026-12-07, PR 9: the hotel's spiral core two tiles by two, its lift's strip at the back (rd.Spiral25, RDList25g.cpp))
		if (SpiralWanted25(BI)) { C.bSpiral25 = true; C.bBack24 = true; }
		const int32 Np25 = C.bSpiral25 ? 2 : 3, Nt25 = C.bSpiral25 ? 2 : 4;
		bool bOk = true;
		TArray<FIntPoint> Tiles;
		for (int32 S = 0; S < Np25 && bOk; ++S)
			for (int32 T = 0; T < Nt25 && bOk; ++T)
			{
				const FIntPoint Tl = WorldToLocal(CorePoint20(C, S, T, 0.f));
				if (!In(Tl) || Tl == B.DoorTile || Type[Idx(Tl)] != 1 || !B.Rooms.Contains(Owner[Idx(Tl)])) bOk = false;
				// (no room-to-room doorway through it)
				for (int32 D = 0; D < 4 && bOk; ++D) if (DoorEdges.Contains(EdgeKey(Tl, Tl + RDH20Dir4[D]))) bOk = false;
				Tiles.Add(Tl);
			}
		if (!bOk) continue;
		Cores20.Add(BI, C);
		for (const FIntPoint& Tl : Tiles) CoreTiles20.Add(Tl);
		for (const FIntPoint& Tl : Tiles) Blocked[Idx(Tl)] = 1;          // (the townsfolk's ways keep off it)
		return true;
	}
	return false;
}

FVector ARDSection::CorePoint20(const FCore20& C, float Strip, float Tile, float Z) const
{
	// (a strip's (0, 1 the stairs, 2 the lift's) tile's (0 to 3 from the corner) middle; fractions for its edges)
	const FTownBld& B = TownBlds[C.Bld];
	const float M = Generator->TileSize;
	return TownBldPoint(B, C.X0 + (Strip + 0.5f) * M, C.Y0 + C.Sgn * (Tile + 0.5f) * M, Z);
}

bool ARDSection::CoreOpenAt20(int32 BI, int32 Storey, const FVector& W) const
{
	// (the slab at Storey (1 to N, N the roof) is open over the flight that comes up through it and over the lift's shaft)
	const FCore20* C = Cores20.Find(BI);
	if (!C || Storey < 1) return false;
	const FIntPoint T = WorldToLocal(W);
	// (the list of 2026-12-07, PR 9: the spiral core open over its shaft and its spiral only, every storey and the roof)
	if (C->bSpiral25) return T == WorldToLocal(CorePoint20(*C, 0.f, 0.f, 0.f)) || T == WorldToLocal(CorePoint20(*C, 1.f, 0.f, 0.f));
	if (T == WorldToLocal(CorePoint20(*C, C->Strip24(2), 0, 0.f))) return true;
	const float S = C->Strip24((float)((Storey - 1) % 2));
	return T == WorldToLocal(CorePoint20(*C, S, 1, 0.f)) || T == WorldToLocal(CorePoint20(*C, S, 2, 0.f));
}

// ------------------------------------------------------------------------------------------------ the floors, stairs, rails and lift
void ARDSection::HeavenStoreys20(int32 BI)
{
	if (!HeavenCorePlan20(BI)) return;
	FTownBld& B = TownBlds[BI];
	const FCore20& C = Cores20[BI];
	const float M = Generator->TileSize;
	const int32 Nx = B.DoorSide < 2 ? B.Max.X - B.Min.X : B.Max.Y - B.Min.Y;
	const int32 Ny = B.DoorSide < 2 ? B.Max.Y - B.Min.Y : B.Max.X - B.Min.X;
	const float Hx = Nx * M * 0.5f, Hy = Ny * M * 0.5f;
	const float Yaw0 = TownBldYaw(B);
	const FVector Along = FRotator(0, Yaw0, 0).RotateVector(FVector(0, C.Sgn, 0)), Across = FRotator(0, Yaw0, 0).RotateVector(FVector(1, 0, 0));
	int32 Slabs = 0, Flights = 0, Rails = 0;
	// ---- the floors between the storeys, open over the core's flight and shaft
	for (int32 K = 1; K < B.Storeys; ++K)
		for (int32 I = 0; I < Nx; ++I)
			for (int32 J = 0; J < Ny; ++J)
			{
				const FVector P = TownBldPoint(B, (I + 0.5f) * M - Hx, (J + 0.5f) * M - Hy, 2.f + 300.f * K);
				if (CoreOpenAt20(BI, K, P)) continue;
				AddPiece(HvFloorPiece23(BI, K, I, J, TownPiece(B, TEXT("Floor"))), FTransform(FRotator(0, Yaw0, 0), P));          // (PR 7: the floor by its room, RDList23i.cpp)
				++Slabs;
			}
	// ---- the flights: flight k from storey k's floor up to k + 1's (the last to the roof); even ones up strip 0 toward the far tile,
	// odd ones up strip 1 back toward the corner
	// (the list of 2026-12-07, PR 9: the spiral core's a spiral a storey and no rails: RDList25g.cpp)
	if (C.bSpiral25) Flights += SpiralFlights25(BI, C);
	for (int32 K = 0; K < (C.bSpiral25 ? 0 : B.Storeys); ++K)
	{
		const int32 S = K % 2;
		const bool bOut = S == 0;
		const float Sa = C.Strip24((float)S);          // (the strip's place from the back wall: PR 5 of the list of 2026-12-05)
		const float Z0 = RDH20Floor(K), Rise = (K == B.Storeys - 1 ? RDH20Roof(B.Storeys) : RDH20Floor(K + 1)) - Z0;
		const FVector Low = CorePoint20(C, Sa, bOut ? 0.5f : 2.5f, Z0);
		const FVector Way = bOut ? Along : -Along;
		// (the list of 2026-12-01: the stair whose nosing stands proud on the step's front only (954 heaven), where it is made)
		AddPiece(Generator->Piece(TEXT("Heaven.Stair21")) && CVarRDShimmer21.GetValueOnGameThread() ? FName(TEXT("Heaven.Stair21")) : FName(TEXT("Heaven.Stair20")), FTransform(Way.Rotation(), Low, FVector(1.f, 1.f, Rise / 300.f)));
		++Flights;
		// (rails round the opening the flight comes up through: along both its long sides (none on the back wall's) and across its low end)
		const float Top = Z0 + Rise;
		// (a rail runs along its own Y: turned a quarter from the way it runs along; set on the floor the flight comes up to)
		auto Rail = [&](const FVector& At, const FVector& Dir) { AddPiece(TEXT("Heaven.Rail20"), FTransform(FRotator(0, Dir.Rotation().Yaw + 90.f, 0), At + FVector(0, 0, Rise))); ++Rails; };
		for (int32 T = 1; T <= 2; ++T)
		{
			const FVector Mid = CorePoint20(C, Sa, T, Z0);
			if (S == 1) Rail(Mid + Across * (M * 0.5f), Along);          // (strip 1's side toward the lift's strip; with the lift at the back, toward the row before the core)
			Rail(Mid + Across * (S == 0 ? M * 0.5f : -M * 0.5f), Along);          // (between the two stair strips)
			if (S == 0 && C.bBack24) Rail(Mid - Across * (M * 0.5f), Along);          // (PR 5: strip 0's side toward the lift's strip at the back)
		}
		Rail(CorePoint20(C, Sa, bOut ? 0.5f : 2.5f, Z0), Across);
	}
	// ---- the lift: its shaft at the corner of its strip, glass on its two inner sides storey by storey, its platform, a gate at each
	// floor's entry (toward its strip's next tile)
	const FVector Shaft = CorePoint20(C, C.Strip24(2), 0, 0.f);
	const FVector Entry = Shaft + Along * (M * 0.5f);
	const float RoofZ = RDH20Roof(B.Storeys);
	for (int32 K = 0; K <= B.Storeys; ++K)
	{
		const float Z = K < B.Storeys ? RDH20Floor(K) : RoofZ;
		const float Hh = K < B.Storeys ? 300.f : 120.f;
		for (const FVector& Side : { -Across, Across })
		{
			// (PR 5: with the shaft against the back wall its -Across side is that wall: no glass in it under the roof)
			if (C.bBack24 && K < B.Storeys && Side.Equals(-Across)) continue;
			AddPiece(TEXT("Heaven.LiftWall20"), FTransform(Side.Rotation(), Shaft + Side * (M * 0.5f) + FVector(0, 0, Z), FVector(1.f, 1.f, Hh / 300.f)));
		}
		if (K == B.Storeys) AddPiece(TEXT("Heaven.LiftWall20"), FTransform(Along.Rotation(), Shaft - Along * (M * 0.5f) + FVector(0, 0, Z), FVector(1.f, 1.f, Hh / 300.f)));
		// (the list of 2026-12-01: "there should be double doors that slide open": over each landing's doors a steel header to the slab)
		if (K < B.Storeys && Generator->Piece(TEXT("Heaven.LiftDoor21")))
		{
			const FVector DirY = FVector::CrossProduct(FVector::UpVector, Along);
			const float Wd = M - 20.f, Hd = 300.f - 30.f - RDH21DoorH;
			AddPiece(TEXT("Heaven.LiftDoor21"), FTransform(Along.Rotation(), Entry + Along * 12.f - DirY * (Wd * 0.5f) + FVector(0, 0, Z + RDH21DoorH), FVector(1.f, Wd / 100.f, Hd / 100.f)));
		}
	}
	if (bBuildStatic)
	{
		FLift20 L; L.Bld = BI; L.Shaft = Shaft; L.Entry = Along;
		for (int32 K = 0; K < B.Storeys; ++K) L.Floors.Add(GetActorLocation().Z + RDH20Floor(K));
		L.Floors.Add(GetActorLocation().Z + RoofZ);
		L.Z = L.Floors[0];
		if (const FRDPiece* Pp = Generator->Piece(TEXT("Heaven.LiftPlatform20")); Pp && Pp->Mesh)
		{
			UStaticMeshComponent* P = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transactional);
			if (P)
			{
				P->SetMobility(EComponentMobility::Movable);
				P->SetStaticMesh(Pp->Mesh);
				P->SetupAttachment(RootComponent);
				P->SetCollisionProfileName(TEXT("BlockAllDynamic"));
				P->SetCastShadow(false);
				P->RegisterComponent();
				AddInstanceComponent(P);
				if (Pp->Material) P->SetMaterial(0, Pp->Material);
				P->ComponentTags.Add(RDLiftTag20); P->ComponentTags.Add(FName(*FString::Printf(TEXT("Lift20_%d"), BI)));
				P->SetWorldLocationAndRotation(FVector(Shaft.X, Shaft.Y, L.Z + RDH21PlatformLift), FRotator(0, Yaw0, 0));
				P->SetCanEverAffectNavigation(false);
				L.Platform = P;
			}
		}
		for (int32 K = 0; K < L.Floors.Num(); ++K)
		{
			UBoxComponent* G = NewObject<UBoxComponent>(this, NAME_None, RF_Transactional);
			G->SetupAttachment(RootComponent);
			G->SetBoxExtent(FVector(6.f, M * 0.5f - 10.f, 130.f));
			G->SetCollisionProfileName(TEXT("BlockAll"));
			G->SetHiddenInGame(true);
			G->ComponentTags.Add(RDLiftTag20); G->ComponentTags.Add(FName(*FString::Printf(TEXT("Lift20_%d"), BI)));
			G->RegisterComponent();
			G->SetWorldLocationAndRotation(FVector(Entry.X, Entry.Y, L.Floors[K] + 132.f), Along.Rotation());
			AddInstanceComponent(G);
			L.Gates.Add(G);
		}
		LiftDoors20(L, BI, Entry, Along, true);
		Lifts20.Add(L);
		UpdateLiftGates20(Lifts20.Last());
		MakeLiftCar20(Lifts20.Last(), BI);          // (the list of 2026-12-03, item 12: its car)
	}
	else
	{
		// (a replan with static building off (RestartPlay): the platform and gates built before, found again by their building's tag)
		FLift20 L; L.Bld = BI; L.Shaft = Shaft; L.Entry = Along;
		for (int32 K = 0; K < B.Storeys; ++K) L.Floors.Add(GetActorLocation().Z + RDH20Floor(K));
		L.Floors.Add(GetActorLocation().Z + RoofZ);
		const FName Tg(*FString::Printf(TEXT("Lift20_%d"), BI));
		for (UActorComponent* Cp : GetComponentsByTag(UPrimitiveComponent::StaticClass(), Tg))
		{
			if (UStaticMeshComponent* Sm = Cast<UStaticMeshComponent>(Cp)) L.Platform = Sm;
			else if (UPrimitiveComponent* Pc = Cast<UPrimitiveComponent>(Cp)) L.Gates.Add(Pc);
		}
		L.Gates.Sort([](const TWeakObjectPtr<UPrimitiveComponent>& A, const TWeakObjectPtr<UPrimitiveComponent>& Bb) { return A.Get() && Bb.Get() && A->GetComponentLocation().Z < Bb->GetComponentLocation().Z; });
		// (a restart puts it back at the street, as the rest of the town at its start)
		L.Z = L.Floors[0]; L.At = L.Target = 0;
		if (UStaticMeshComponent* P = L.Platform.Get()) P->SetWorldLocation(FVector(Shaft.X, Shaft.Y, L.Z + RDH21PlatformLift));
		else UE_LOG(LogRDHeaven20, Warning, TEXT("RDHEAVEN20 lift %d: no platform found again"), BI);
		LiftDoors20(L, BI, Entry, Along, false);
		Lifts20.Add(L);
		UpdateLiftGates20(Lifts20.Last());
		MakeLiftCar20(Lifts20.Last(), BI);          // (the list of 2026-12-03, item 12: its car, made again)
	}
	Storeys20.Add(FString::Printf(TEXT("core|%d|%s|%d|%.0f|%.0f|%d|%d|%d"), BI, *TownKindName(B.Kind), B.Storeys, Shaft.X, Shaft.Y, Slabs, Flights, Rails));
	if (C.bSpiral25) { SpiralLines25(BI, C); return; }          // (the list of 2026-12-07, PR 9: the spiral core's probes and ways, RDList25g.cpp)
	// (the slabs probed for the tests: over the flight coming up (open), over the shaft (open), the lift strip's far tile and the tile in
	// front of it (closed); the roof's front edge tile and its way out; the way in from the door to the core)
	for (int32 K = 1; K <= B.Storeys; ++K)
	{
		const float Z = K < B.Storeys ? RDH20Floor(K) : RoofZ;
		auto Pr = [&](float S, float T, int32 Open) { const FVector P = CorePoint20(C, C.Strip24(S), T, Z); Storeys20.Add(FString::Printf(TEXT("probe|%d|%d|%.0f|%.0f|%.0f|%d"), BI, K, P.X, P.Y, P.Z, Open)); };
		Pr((K - 1) % 2, 1.f, 1); Pr(2.f, 0.f, 1); Pr(2.f, 2.f, 0); Pr(3.f, 2.f, 0);
	}
	{
		const FVector Edge = TownBldPoint(B, Hx - M * 0.5f, C.Y0 + C.Sgn * 2.5f * M, RoofZ);
		Storeys20.Add(FString::Printf(TEXT("roofedge|%d|%.0f|%.0f|%.0f|%.3f|%.3f"), BI, Edge.X, Edge.Y, Edge.Z, Across.X, Across.Y));
		// (PR 5: with the lift at the back, "into the core" is the second stair strip's tile 3: its floor on the ground and on storey 1 alike)
		const FVector Dr = TileWorld(B.DoorTile, RDH20Floor(0)), Fr = CorePoint20(C, 3.f, 2.f, RDH20Floor(0)), Ln = C.bBack24 ? CorePoint20(C, 2.f, 3.f, RDH20Floor(0)) : CorePoint20(C, 2.f, 2.f, RDH20Floor(0));
		Storeys20.Add(FString::Printf(TEXT("wayin|%d|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f"), BI, Dr.X, Dr.Y, Dr.Z, Fr.X, Fr.Y, Fr.Z, Ln.X, Ln.Y, Ln.Z));
	}
	// (the way up for the tests: in at the lift's strip, round to the first flight's foot, and up flight by flight to the roof)
	// (by the strips' roles; Rp by their places from the back wall)
	auto Rp = [&](float A, float T, float Z) { const FVector P = CorePoint20(C, A, T, Z); Storeys20.Add(FString::Printf(TEXT("route|%d|%.0f|%.0f|%.0f"), BI, P.X, P.Y, P.Z)); };
	auto Rt = [&](float S, float T, float Z) { Rp(C.Strip24(S), T, Z); };
	if (C.bBack24)
	{
		// (PR 5: the lift's strip at the back: from its far tile along it to tile 3, across under the first landing to the second stair strip,
		// down it (the ground has no flight there) to tile 0 and across to the first flight's foot)
		Rp(0.f, 2.f, RDH20Floor(0)); Rp(0.f, 3.f, RDH20Floor(0)); Rp(1.f, 3.f, RDH20Floor(0)); Rp(2.f, 3.f, RDH20Floor(0)); Rp(2.f, 0.f, RDH20Floor(0)); Rp(1.f, 0.f, RDH20Floor(0));
	}
	else { Rt(2.f, 2.f, RDH20Floor(0)); Rt(1.f, 1.f, RDH20Floor(0)); Rt(1.f, 0.f, RDH20Floor(0)); Rt(0.f, 0.f, RDH20Floor(0)); }
	for (int32 K = 0; K < B.Storeys; ++K)
	{
		const bool bOut = K % 2 == 0;
		const float Zt = K == B.Storeys - 1 ? RDH20Roof(B.Storeys) : RDH20Floor(K + 1);
		Rt(bOut ? 0.f : 1.f, bOut ? 3.f : 0.f, Zt);          // (the flight's top: its landing)
		if (K < B.Storeys - 1) Rt(bOut ? 1.f : 0.f, bOut ? 3.f : 0.f, Zt);          // (across to the next flight's foot)
	}
}

bool ARDSection::InCore20(const FVector& P) const
{
	return CoreTiles20.Num() > 0 && CoreTiles20.Contains(WorldToLocal(P));
}

// ------------------------------------------------------------------------------------------------ the core kept free on the ground floor
void ARDSection::AddCoreFeet20(int32 RI)
{
	for (const TPair<int32, FCore20>& Kv : Cores20)
	{
		const FTownBld& B = TownBlds[Kv.Key];
		if (!B.Rooms.Contains(RI)) continue;
		// (the list of 2026-12-07, PR 9: the spiral core two tiles by two, its way the row of two before it)
		if (Kv.Value.bSpiral25)
		{
			AddFoot(CorePoint20(Kv.Value, 0.5f, 0.5f, 0.f), TownBldYaw(B), FVector2D(2.f * Generator->TileSize, 2.f * Generator->TileSize), false, TEXT("Core20"));
			AddFoot(CorePoint20(Kv.Value, 2.f, 0.5f, 0.f), TownBldYaw(B), FVector2D(Generator->TileSize, 2.f * Generator->TileSize), true, TEXT("Core20Way"));
			continue;
		}
		const FVector Ctr = CorePoint20(Kv.Value, 1.f, 1.5f, 0.f);
		AddFoot(Ctr, TownBldYaw(B), FVector2D(3.f * Generator->TileSize, 4.f * Generator->TileSize), false, TEXT("Core20"));
		// (the way into it: the row before the lift's strip, beside its three floor tiles, kept clear of furniture (PR #127's review))
		// (the list of 2026-12-05, PR 5: with the lift at the back, the whole row: an even storey's landing opens onto its tile 0)
		if (Kv.Value.bBack24) AddFoot(CorePoint20(Kv.Value, 3.f, 1.5f, 0.f), TownBldYaw(B), FVector2D(Generator->TileSize, 4.f * Generator->TileSize), true, TEXT("Core20Way"));
		else AddFoot(CorePoint20(Kv.Value, 3.f, 2.f, 0.f), TownBldYaw(B), FVector2D(Generator->TileSize, 3.f * Generator->TileSize), true, TEXT("Core20Way"));
	}
}

// ------------------------------------------------------------------------------------------------ the upper storeys furnished
void ARDSection::FurnishStoreys20(int32 BI)
{
	const FCore20* C = Cores20.Find(BI);
	if (!C) return;
	const FTownBld& B = TownBlds[BI];
	// (the list of 2026-12-03 (the second), PR 6: a planned building's upper storeys are its plan's rooms, partitions and furniture (RDList23f.cpp))
	if (Plans23.Contains(BI))
	{
		int32 Placed = 0, Tiles = 0;
		for (int32 K = 1; K < B.Storeys; ++K)
		{
			FurnishPlan23(BI, K);
			if (const FRDBldPlan23* Pp = Plans23.Find(BI); Pp && Pp->Storeys.IsValidIndex(K)) { Placed += Pp->Storeys[K].Pieces; Tiles += Pp->D * Pp->W - 12; }
		}
		Storeys20.Add(FString::Printf(TEXT("furnished|%d|%d|%d"), BI, Placed, Tiles));
		CheckCoreReach24(BI);          // (the list of 2026-12-05, PR 5: each storey's floor to its stair's landings, RDList24e.cpp)
		return;
	}
	FRandomStream R((int32)(B.Seed ^ 0x570E7u));
	const float M = Generator->TileSize;
	const int32 Nx = B.DoorSide < 2 ? B.Max.X - B.Min.X : B.Max.Y - B.Min.Y;
	const int32 Ny = B.DoorSide < 2 ? B.Max.Y - B.Min.Y : B.Max.X - B.Min.X;
	const float Hx = Nx * M * 0.5f, Hy = Ny * M * 0.5f;
	const float Yaw0 = TownBldYaw(B);
	TSet<FIntPoint> CoreT;
	for (int32 S = 0; S < 3; ++S) for (int32 T = 0; T < 4; ++T) CoreT.Add(WorldToLocal(CorePoint20(*C, S, T, 0.f)));
	// (the core's way out on every storey: the row before the lift's strip's three floor tiles left bare (PR #127's review))
	for (int32 T = C->bBack24 ? 0 : 1; T < 4; ++T) CoreT.Add(WorldToLocal(CorePoint20(*C, 3, T, 0.f)));          // (PR 5 of 2026-12-05: the whole row with the lift at the back)
	int32 Placed = 0, Tiles = 0;
	for (int32 K = 1; K < B.Storeys; ++K)
	{
		const float Z = RDH20Floor(K);
		for (int32 I = 0; I < Nx; ++I)
			for (int32 J = 0; J < Ny; ++J)
			{
				const float X = (I + 0.5f) * M - Hx, Y = (J + 0.5f) * M - Hy;
				const FVector P = TownBldPoint(B, X, Y, Z);
				const FIntPoint T = WorldToLocal(P);
				if (CoreT.Contains(T)) continue;
				++Tiles;
				// (a ceiling light on every other tile: the storey seen lit through its windows)
				// (the list of 2026-12-07, PR 8: under the ceiling's face itself: the top storey's is the roof's, 30 cm higher; RDList25f.cpp)
				if ((I + J) % 2 == 0) AddPiece(TEXT("Heaven.CeilingPanel20"), FTransform(FRotator(0, Yaw0, 0), TownBldPoint(B, X, Y, HvPanelZ25(BI, K, 300.f * K + 272.f - 4.f))), true);
				// (the edge tiles: something against the wall, facing in; the inner ones: something free-standing; one tile in three left clear)
				const bool bEdgeX = I == 0 || I == Nx - 1, bEdgeY = J == 0 || J == Ny - 1;
				const float U = R.FRand(), V = R.FRand();
				if (U < 0.33f) continue;
				// (a wall's piece's back to that wall: its front +X turned inward)
				const float InYaw = bEdgeX ? (I == 0 ? 0.f : 180.f) : bEdgeY ? (J == 0 ? 90.f : -90.f) : 90.f * R.RandRange(0, 3);
				const float Yaw = Yaw0 + InYaw;
				const FVector Back = FRotator(0, Yaw, 0).RotateVector(FVector(-1, 0, 0));
				FName Nm;
				if (bEdgeX || bEdgeY)
				{
					if (B.Kind == TK_Office) Nm = V < 0.5f ? FName(TEXT("Heaven.Bookshelf2")) : V < 0.8f ? FName(TEXT("Heaven.ShelfRack")) : FName(TEXT("Heaven.CandleStand"));
					// (a flat's bed under the town's own name: a town bed its residents are given (the cores took ground-floor room: 57 sleepers
					// in bed fell to 49); they are laid in it from where they stand, upstairs as down)
					else if (B.Kind == TK_Home) Nm = V < 0.3f ? FName(TEXT("Bed")) : V < 0.5f ? FName(TEXT("Heaven.Fireplace")) : V < 0.65f ? FName(TEXT("Heaven.PrepTable")) : V < 0.8f ? FName(TEXT("Heaven.BreadOven")) : FName(TEXT("Heaven.Bookshelf2"));
					else Nm = V < 0.6f ? FName(TEXT("Heaven.ShelfRack")) : FName(TEXT("Heaven.Bookshelf2"));
					const FRDPiece* Pp = Pc(Nm);
					const float Off = Pp ? M * 0.5f - Pp->Size.X * 0.5f - 25.f : 0.f;
					AddPiece(Nm, FTransform(FRotator(0, Yaw, 0), P + Back * Off));
				}
				else
				{
					if (B.Kind == TK_Office) { AddPiece(TEXT("Heaven.Desk"), FTransform(FRotator(0, Yaw, 0), P)); AddPiece(TEXT("Heaven.Chair"), FTransform(FRotator(0, Yaw + 180.f, 0), P - FRotator(0, Yaw, 0).RotateVector(FVector(95.f, 0, 0)))); }
					else if (B.Kind == TK_Home) { if (V < 0.5f) { AddPiece(TEXT("Heaven.TableSmall"), FTransform(FRotator(0, Yaw, 0), P)); AddPiece(TEXT("Heaven.Bench"), FTransform(FRotator(0, Yaw + 180.f, 0), P + FRotator(0, Yaw, 0).RotateVector(FVector(-95.f, 0, 0)))); } else AddPiece(TEXT("Heaven.TableLong"), FTransform(FRotator(0, Yaw, 0), P)); }
					else AddPiece(TEXT("Heaven.TableLong"), FTransform(FRotator(0, Yaw, 0), P));
				}
				++Placed;
			}
	}
	Storeys20.Add(FString::Printf(TEXT("furnished|%d|%d|%d"), BI, Placed, Tiles));
	CheckCoreReach24(BI);
}

// ------------------------------------------------------------------------------------------------ the lift at play
void ARDSection::UpdateLiftGates20(FLift20& L)
{
	// (a floor's gate shut unless the platform stands there)
	for (int32 K = 0; K < L.Gates.Num(); ++K)
		if (UPrimitiveComponent* G = L.Gates[K].Get())
		{
			// (PR #173's review: shut from the moment another floor is chosen, while the doors close (she walked in through them))
			const bool bOpen = !L.bMoving && L.At == K && L.Target == L.At && !L.bIdleShut22;
			G->SetCollisionEnabled(bOpen ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
		}
}

void ARDSection::TickLifts20(float Dt)
{
	const APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0);
	const float Shut22 = Generator ? Generator->LiftShut22() : 0.f;
	for (FLift20& L : Lifts20)
	{
		// (the list of 2026-12-01: a landing's doors open while the car stands there, shut while it moves or stands elsewhere)
		// (the list of 2026-12-03, item 18: and shut once it has stood open Shut22 seconds with nobody in its doorway)
		for (int32 K = 0; K < L.DoorAlpha.Num(); ++K)
		{
			// (sent elsewhere, they shut first; the car leaves once they are shut (lift21: it left with the street's 65 % open))
			const float Want = (!L.bMoving && L.At == K && L.Target == L.At && !L.bIdleShut22 && FMath::Abs(L.Z - L.Floors[K]) < 1.f) ? 1.f : 0.f;
			if (L.DoorAlpha[K] == Want) continue;
			L.DoorAlpha[K] = FMath::FInterpConstantTo(L.DoorAlpha[K], Want, Dt, 1.6f);
			PlaceLiftDoors20(L, K);
		}
		// (PR 5's review: the car's own leaves: the landing's alpha where it has landing doors; at a floor with none (the roof) eased on their
		// own, and the car leaves only once they are shut (they had snapped shut in one frame as it left))
		{
			const bool bWc = !L.bMoving && L.Target == L.At && !L.bIdleShut22 && L.Floors.IsValidIndex(L.At) && FMath::Abs(L.Z - L.Floors[L.At]) < 1.f;
			if (L.DoorAlpha.IsValidIndex(L.At)) L.Car22.OpenAlpha = L.DoorAlpha[L.At];
			else if (L.Car22.Parts.Num() == 0) L.Car22.OpenAlpha = bWc ? 1.f : 0.f;          // (no car: as before, nothing to wait for)
			else L.Car22.OpenAlpha = FMath::FInterpConstantTo(L.Car22.OpenAlpha, bWc ? 1.f : 0.f, Dt, 1.6f);
		}
		{
			const bool bOpenNow = !L.bMoving && L.Target == L.At && !L.bIdleShut22 && L.Car22.OpenAlpha >= 0.99f;
			if (!bOpenNow || Shut22 <= 0.f) L.OpenFor22 = 0.f;          // (never shut by itself: nothing counted, so a time set later starts from 0)
			else
			{
				L.OpenFor22 += Dt;
				// (someone in its doorway (her, within 1.3 m of its entry at that floor) keeps it open; and inside the car (PR 5's review: she was
				// shut in at her own floor, the gate colliding and the panel's own floor refused): within the shaft's glass at the car's height)
				const float Fz = L.Floors.IsValidIndex(L.At) ? L.Floors[L.At] : L.Z;
				const FVector Door = L.Shaft + L.Entry * (Generator->TileSize * 0.5f) + FVector(0, 0, Fz);
				if (Her)
				{
					const FVector P = Her->GetActorLocation(), D = P - L.Shaft;
					const FVector Ax = FVector::CrossProduct(FVector::UpVector, L.Entry).GetSafeNormal();
					const bool bDoorway = FVector::Dist2D(P, Door) < 130.f && FMath::Abs(P.Z - Fz - 92.f) < 120.f;
					const bool bInside = FMath::Abs(FVector::DotProduct(D, L.Entry.GetSafeNormal2D())) < 140.f && FMath::Abs(FVector::DotProduct(D, Ax)) < 140.f && FMath::Abs(P.Z - L.Z - 92.f) < 120.f;
					if (bDoorway || bInside) L.OpenFor22 = 0.f;
				}
				if (Shut22 > 0.f && L.OpenFor22 > Shut22) { L.bIdleShut22 = true; L.OpenFor22 = 0.f; UpdateLiftGates20(L); }
			}
		}
		// (PR 5's review: each car ~18 components and a movable light: shown within 40 m of her only)
		if (Her) RDShowLiftCar22(L.Car22, FVector::Dist(Her->GetActorLocation(), FVector(L.Shaft.X, L.Shaft.Y, L.Z + 120.f)) < 4000.f);
		// (the car placed after the platform has moved, in the same tick (placed before it, it trailed the platform by a frame: 14 cm at the
		// editor's 18 frames a second))
		ON_SCOPE_EXIT
		{
			RDPlaceLiftCar22(L.Car22, L.Z, L.bMoving ? 0.f : L.Car22.OpenAlpha, (L.bMoving || L.Target != L.At) ? L.Target : -1);
		};
		if (!L.Floors.IsValidIndex(L.Target)) continue;
		const float Want = L.Floors[L.Target];
		if (FMath::Abs(L.Z - Want) < 0.5f) { if (L.bMoving) { L.bMoving = false; L.At = L.Target; L.Z = Want; L.bIdleShut22 = false; L.OpenFor22 = 0.f; UpdateLiftGates20(L); } continue; }
		if (!L.bMoving)
		{
			bool bShut = L.Car22.OpenAlpha <= 0.01f;
			for (const float A : L.DoorAlpha) bShut = bShut && A <= 0.01f;
			if (!bShut) continue;
			L.bMoving = true; UpdateLiftGates20(L);
		}
		L.Z = FMath::FInterpConstantTo(L.Z, Want, Dt, Generator->LiftSpeed20);
		if (UStaticMeshComponent* P = L.Platform.Get()) P->SetWorldLocation(FVector(L.Shaft.X, L.Shaft.Y, L.Z + RDH21PlatformLift));
	}
}

int32 ARDSection::LiftNear20(const FVector& From, int32& OutFloor, bool& bOnIt) const
{
	// (on its platform: within its square and a body's height over it; at its door: before its entry, at a floor's height)
	OutFloor = -1; bOnIt = false;
	for (int32 I = 0; I < Lifts20.Num(); ++I)
	{
		const FLift20& L = Lifts20[I];
		const FVector D = From - L.Shaft;
		// (on it: within its square (125 cm half) less her body (40), so her capsule is clear of the floors' gates (150 cm out) as it rides
		// (PR #127's review: at 160 F rode it from the landing and shut the gate in her))
		if (FMath::Abs(D.X) < 85.f && FMath::Abs(D.Y) < 85.f && FMath::Abs(From.Z - L.Z - 92.f) < 80.f) { bOnIt = true; OutFloor = L.At; return I; }
		const FVector E = L.Shaft + L.Entry * 300.f;
		if (FVector::Dist2D(From, E) < 220.f)
			for (int32 K = 0; K < L.Floors.Num(); ++K) if (FMath::Abs(From.Z - L.Floors[K] - 92.f) < 80.f) { OutFloor = K; return I; }
	}
	return -1;
}

FString ARDSection::LiftFloorName20(const FLift20& L, int32 K) const
{
	return K == 0 ? FString(TEXT("the street")) : K == L.Floors.Num() - 1 ? FString(TEXT("the roof")) : FString::Printf(TEXT("floor %d"), K);
}

float ARDSection::LiftDist20(const FVector& From) const
{
	int32 F; bool bOn;
	const int32 I = LiftNear20(From, F, bOn);
	if (I < 0) return 1e9f;
	const FLift20& L = Lifts20[I];
	return bOn ? FVector::Dist2D(From, L.Shaft) : FVector::Dist2D(From, L.Shaft + L.Entry * 300.f);
}

FString ARDSection::LiftDescribe20(const FVector& From, float NearerThan) const
{
	int32 F; bool bOn;
	const int32 I = LiftNear20(From, F, bOn);
	if (I < 0 || LiftDist20(From) >= NearerThan) return FString();          // (a door or container nearer takes F (PR #127's review))
	const FLift20& L = Lifts20[I];
	if (L.bMoving) return TEXT("the lift is moving");
	if (bOn) return TEXT("choose a floor");          // (the list of 2026-12-01: up or down, by the lift's panel)
	if (L.At == F && L.bIdleShut22) return TEXT("open the lift's doors");          // (the list of 2026-12-03: it shut itself)
	return L.At == F ? FString(TEXT("the lift is here: step on")) : FString(TEXT("call the lift"));
}

FString ARDSection::LiftUse20(const FVector& From, float NearerThan)
{
	int32 F; bool bOn;
	const int32 I = LiftNear20(From, F, bOn);
	if (I < 0 || LiftDist20(From) >= NearerThan) return FString();
	FLift20& L = Lifts20[I];
	if (L.bMoving) return TEXT("lift moving");
	if (bOn) return TEXT("lift panel");          // (the generator opens the lift's panel: LiftPanel20, LiftGo20)
	if (L.At == F) { L.Target = L.At; L.bIdleShut22 = false; L.OpenFor22 = 0.f; UpdateLiftGates20(L); return TEXT("lift here"); }          // (called back while its doors close: they open again; shut by themselves, they open)
	L.Target = F; UpdateLiftGates20(L);
	UE_LOG(LogRDHeaven20, Log, TEXT("RDHEAVEN20 lift %d called to floor %d (from %d)"), L.Bld, F, L.At);
	return TEXT("lift called");
}

TArray<FString> ARDSection::GetStoreys20() const
{
	// (for the tests: the cores, routes and furnishing, then "lift|<i>|<building>|<x>|<y>|<floors>|<at>|<target>|<z>|<moving>|<gates shut>"
	// and "liftfloor|<i>|<k>|<z>")
	TArray<FString> Out = Storeys20;
	for (int32 I = 0; I < Lifts20.Num(); ++I)
	{
		const FLift20& L = Lifts20[I];
		int32 Shut = 0;
		for (const TWeakObjectPtr<UPrimitiveComponent>& G : L.Gates) if (const UPrimitiveComponent* Gp = G.Get(); Gp && Gp->GetCollisionEnabled() != ECollisionEnabled::NoCollision) ++Shut;
		Out.Add(FString::Printf(TEXT("lift|%d|%d|%.0f|%.0f|%d|%d|%d|%.1f|%d|%d|%d"), I, L.Bld, L.Shaft.X, L.Shaft.Y, L.Floors.Num(), L.At, L.Target, L.Z, L.bMoving ? 1 : 0, Shut, L.Platform.IsValid() ? 1 : 0));
		for (int32 K = 0; K < L.Floors.Num(); ++K) Out.Add(FString::Printf(TEXT("liftfloor|%d|%d|%.0f"), I, K, L.Floors[K]));
	}
	return Out;
}

void ARDDungeonGenerator::TickLifts20(float Dt)
{
	if (TownPlan != 5) return;
	if (ARDSection* S = GetSection(FIntPoint::ZeroValue); S && !S->IsBuilding()) S->TickLifts20(Dt);
}

// ------------------------------------------------------------------------------------------------ the list of 2026-12-01: doors and the panel
void ARDSection::LiftDoors20(FLift20& L, int32 BI, const FVector& Entry, const FVector& Along, bool bMake)
{
	// (two leaves a landing, at the entry's line a hand's width out of the gate; made with the static build, found again by their tag)
	const FRDPiece* Dp = Generator->Piece(TEXT("Heaven.LiftDoor21"));
	if (!Dp || !Dp->Mesh) return;
	L.Across = FVector::CrossProduct(FVector::UpVector, Along).GetSafeNormal();
	L.DoorW = (Generator->TileSize - 20.f) * 0.5f;
	const FVector EntryAt = Entry + Along * 12.f;
	const FName Tg(*FString::Printf(TEXT("Lift20Door_%d"), BI));
	TArray<UStaticMeshComponent*> Found;
	if (!bMake) for (UActorComponent* Cp : GetComponentsByTag(UStaticMeshComponent::StaticClass(), Tg)) if (UStaticMeshComponent* Sm = Cast<UStaticMeshComponent>(Cp)) Found.Add(Sm);
	Found.Sort([](const UStaticMeshComponent& A, const UStaticMeshComponent& B) { return A.ComponentTags.Num() > 2 && B.ComponentTags.Num() > 2 ? A.ComponentTags[2].LexicalLess(B.ComponentTags[2]) : &A < &B; });
	L.Doors.Reset(); L.DoorAlpha.Reset();
	for (int32 K = 0; K < L.Floors.Num() - 1; ++K)
	{
		for (int32 Sd = 0; Sd < 2; ++Sd)
		{
			const FName Key(*FString::Printf(TEXT("D%02d_%d"), K, Sd));
			UStaticMeshComponent* Leaf = nullptr;
			if (!bMake) { for (UStaticMeshComponent* F : Found) if (F->ComponentHasTag(Key)) { Leaf = F; break; } }
			else
			{
				Leaf = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transactional);
				Leaf->SetMobility(EComponentMobility::Movable);
				Leaf->SetStaticMesh(Dp->Mesh);
				Leaf->SetupAttachment(RootComponent);
				Leaf->SetCollisionEnabled(ECollisionEnabled::NoCollision);          // (the gate's box stops her: the leaves are its look)
				Leaf->SetCastShadow(false);
				Leaf->ComponentTags.Add(RDLiftTag20); Leaf->ComponentTags.Add(Tg); Leaf->ComponentTags.Add(Key);
				Leaf->RegisterComponent();
				AddInstanceComponent(Leaf);
			}
			L.Doors.Add(Leaf);
		}
		L.DoorAlpha.Add(L.At == K ? 1.f : 0.f);
	}
	L.Entry = Along;          // (kept as before: the way out of the shaft)
	LiftDoorAt20.Add(L.Bld, EntryAt);
	for (int32 K = 0; K < L.DoorAlpha.Num(); ++K) PlaceLiftDoors20(L, K);
}

void ARDSection::PlaceLiftDoors20(FLift20& L, int32 K)
{
	const FVector* At = LiftDoorAt20.Find(L.Bld);
	if (!At || !L.Floors.IsValidIndex(K)) return;
	const float A = L.DoorAlpha.IsValidIndex(K) ? L.DoorAlpha[K] : 0.f;
	const float Wv = L.DoorW * (1.f - 0.92f * A);          // (each leaf's width as it slides into its side of the frame)
	const FRotator R = FRotationMatrix::MakeFromXZ(L.Entry, FVector::UpVector).Rotator();
	for (int32 Sd = 0; Sd < 2; ++Sd)
	{
		UStaticMeshComponent* Leaf = L.Doors.IsValidIndex(K * 2 + Sd) ? L.Doors[K * 2 + Sd].Get() : nullptr;
		if (!Leaf) continue;
		// (the -Across leaf from the frame's -edge inward, the +Across one from its +edge inward: the mesh runs along its +Y from 0)
		const float Y0 = Sd == 0 ? -L.DoorW : L.DoorW - Wv;
		Leaf->SetWorldTransform(FTransform(R, *At + L.Across * Y0 + FVector(0, 0, L.Floors[K]), FVector(1.f, FMath::Max(Wv, 1.f) / 100.f, RDH21DoorH / 100.f)));
	}
}

int32 ARDSection::LiftOn20(const FVector& From) const
{
	int32 F; bool bOn;
	const int32 I = LiftNear20(From, F, bOn);
	return I >= 0 && bOn ? I : -1;
}

bool ARDSection::LiftPanel20(int32 I, TArray<FString>& Names, int32& At) const
{
	if (!Lifts20.IsValidIndex(I)) return false;
	const FLift20& L = Lifts20[I];
	Names.Reset();
	for (int32 K = 0; K < L.Floors.Num(); ++K) Names.Add(LiftFloorName20(L, K));
	At = L.At;
	return true;
}

bool ARDSection::LiftGo20(int32 I, int32 K)
{
	if (!Lifts20.IsValidIndex(I)) return false;
	FLift20& L = Lifts20[I];
	if (L.bMoving || !L.Floors.IsValidIndex(K)) return false;
	// (the list of 2026-12-03: its own floor chosen inside a car that shut itself opens its doors)
	if (K == L.At) { if (!L.bIdleShut22) return false; L.bIdleShut22 = false; L.OpenFor22 = 0.f; UpdateLiftGates20(L); return true; }
	L.Target = K;
	UpdateLiftGates20(L);
	UE_LOG(LogRDHeaven20, Log, TEXT("RDHEAVEN20 lift %d: %s from %d to %d"), L.Bld, K > L.At ? TEXT("up") : TEXT("down"), L.At, K);
	return true;
}

TArray<FString> ARDSection::GetLiftDoors21() const
{
	TArray<FString> Out;
	for (int32 I = 0; I < Lifts20.Num(); ++I)
	{
		const FLift20& L = Lifts20[I];
		for (int32 K = 0; K < L.DoorAlpha.Num(); ++K)
		{
			const UStaticMeshComponent* A = L.Doors.IsValidIndex(K * 2) ? L.Doors[K * 2].Get() : nullptr;
			const UStaticMeshComponent* B = L.Doors.IsValidIndex(K * 2 + 1) ? L.Doors[K * 2 + 1].Get() : nullptr;
			const FBox Ba = A ? A->Bounds.GetBox() : FBox(ForceInit), Bb = B ? B->Bounds.GetBox() : FBox(ForceInit);
			// (the gap between the two leaves along the frame: 0 shut, nearly the opening open)
			const float Gap = (A && B) ? FMath::Abs(FVector::DotProduct(Bb.GetCenter() - Ba.GetCenter(), L.Across)) - (FVector::DotProduct(Ba.GetExtent(), L.Across.GetAbs()) + FVector::DotProduct(Bb.GetExtent(), L.Across.GetAbs())) : -1.f;
			Out.Add(FString::Printf(TEXT("liftdoor|%d|%d|%.2f|%.0f|%d|%d|%.0f|%.0f|%.0f"), I, K, L.DoorAlpha[K], Gap, A ? 1 : 0, B ? 1 : 0, Ba.GetCenter().X, Ba.GetCenter().Y, Ba.GetCenter().Z));
		}
	}
	return Out;
}

// ------------------------------------------------------------------------------------------------ the list of 2026-12-03: the car (items 12, 18)
void ARDSection::MakeLiftCar20(FLift20& L, int32 BI)
{
	// (a replan with static building off finds the old car by its tag: taken away and made again)
	const FName Tg(*FString::Printf(TEXT("LiftCar22_%d"), BI));
	TArray<UActorComponent*> Old = GetComponentsByTag(USceneComponent::StaticClass(), Tg);
	for (UActorComponent* C : Old) if (C) C->DestroyComponent();
	L.Car22 = FRDLiftCar22();
	if (!Generator || !Generator->LiftBox22) return;
	// (its inside a little within the platform's square and the shaft's glass (the glass at 150 cm, the platform 125): walls at 128 cm, its
	// ceiling 245 cm over its floor (the next floor's slab at 270))
	RDMakeLiftCar22(this, Generator->LiftBox22, Generator->LiftCarMatList22(), FVector(L.Shaft.X, L.Shaft.Y, 0.f), L.Entry, 128.f, 245.f, L.Floors.Num(), Tg, L.Car22);
	L.Car22.OpenAlpha = L.DoorAlpha.IsValidIndex(L.At) ? L.DoorAlpha[L.At] : 0.f;
	RDPlaceLiftCar22(L.Car22, L.Z, L.Car22.OpenAlpha, -1);
}

TArray<FString> ARDSection::GetLiftCars22() const
{
	TArray<FString> Out;
	for (int32 I = 0; I < Lifts20.Num(); ++I)
	{
		const FLift20& L = Lifts20[I];
		// (then the gate at its floor colliding (PR 5's review: every floor's gates were counted), and whether that floor has landing doors)
		const UPrimitiveComponent* Ga = L.Gates.IsValidIndex(L.At) ? L.Gates[L.At].Get() : nullptr;
		Out.Add(FString::Printf(TEXT("lift|%d|%d|%d|%d|%d|%d|%.1f|%.2f|%d|%d"), I, L.Bld, L.At, L.Target, L.bMoving ? 1 : 0, L.bIdleShut22 ? 1 : 0, L.OpenFor22,
			L.DoorAlpha.IsValidIndex(L.At) ? L.DoorAlpha[L.At] : L.Car22.OpenAlpha,          // (a floor with no landing doors: the car's own)
			Ga ? (Ga->GetCollisionEnabled() != ECollisionEnabled::NoCollision ? 1 : 0) : -1, L.DoorAlpha.IsValidIndex(L.At) ? 1 : 0));
		Out.Add(RDLiftCarLine22(L.Car22));
	}
	return Out;
}

