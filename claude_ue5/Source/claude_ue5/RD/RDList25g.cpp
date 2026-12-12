// The user's list of 2026-12-07 (docs/improvements25.txt, its plan docs/improvements25_plan.md), PR 9: Heaven's hotel, roofs, streets and kiosks
// (973 spiral, doors, stop, kiosk).
//  - "a sleeping bag in the hotel's lobby; the vendors should not sleep there": the hotel's drunk lay on a bedroll by the bar (NoBed23), anyone
//    of the hotel with no bed had one made in its lobby or a bedroll at its post, and a night keeper with no Sleep clip slept standing at its
//    night home's door (the lobby) or, with no free bed, at its work. In Heaven (rd.HotelSleep25) the hotel's people take a free guest room's
//    bed (any storey: laid in it as every sleeper is) and never a bedroll or a made bed; one with no free bed or no Sleep clip, and a night
//    keeper with neither, fades away where it stands at 21:00 and comes back faded in at its post at half past six (its work shut meanwhile)
//  - "spiral stairs in the hotel to save floor space": the hotel's core is two tiles by two (rd.Spiral25): the lift's shaft and its landing,
//    a spiral stair a storey (Heaven.Spiral25, one 3 m tile, 16 treads a turn) and its landing; its plan's rooms take the eight tiles the
//    switchback flights took (RDPlanBuilder23's CoreA, CoreB)
//  - "every hotel room a door and a room number, the first floor too; every bathroom a door": the upper storeys' doorways were open (only the
//    ground floor's had the town's movers) and the baths' enclosures had none; a leaf (Heaven.DoorLeaf25) in every guest room's, the storage
//    closet's and every bath's doorway that has no town door, opened as she or a townsperson comes near, and each guest room's number on a
//    plate beside its door on the hallway's side (rd.HotelDoors25)
//  - "a housing over stairs and lifts that reach a roof, with a door and a roof": over every core's tiles on its roof, walls, a roof and a door
//    with its leaf on the side toward the roof's open part (rd.RoofHousing25)
//  - "the kiosks a sign of what they sell": over each of Heaven's twelve stands a board of its trade's words on two posts behind it
//    (Heaven.KioskSign25_<KEY>, rd.KioskSigns25)
//  - "stop signs red with STOP on both faces, the post ending at the sign's bottom": Heaven.StopSign25 (rd.StopSign25)
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDTown.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"
#include "CollisionQueryParams.h"
#include "Animation/AnimationAsset.h"
#include "Misc/ScopeExit.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList25g, Log, All);

static TAutoConsoleVariable<int32> CVarRDHotelSleep25(TEXT("rd.HotelSleep25"), 1,
	TEXT("The list of 2026-12-07, PR 9: 1 = in Heaven the hotel's people sleep in a guest room's bed, no bedroll or made bed in the hotel, and a keeper or vendor with no bed (or no Sleep clip) fades away at night; 0 = as before (read as the town's people are given beds)"));
static TAutoConsoleVariable<int32> CVarRDSpiral25(TEXT("rd.Spiral25"), 1,
	TEXT("PR 9: 1 = Heaven's hotel's core two tiles by two with a spiral stair (973 spiral); 0 = the switchback core of three by four (a town built after it changes)"));
static TAutoConsoleVariable<int32> CVarRDHotelDoors25(TEXT("rd.HotelDoors25"), 1,
	TEXT("PR 9: 1 = every hotel room's and bath's doorway a door, the guest rooms' numbers on plates (a town built after it changes); 0 = the open doorways of before"));
static TAutoConsoleVariable<int32> CVarRDRoofHousing25(TEXT("rd.RoofHousing25"), 1,
	TEXT("PR 9: 1 = a housing (walls, a roof, a door) over every stair and lift core on Heaven's roofs (a town built after it changes); 0 = none"));
static TAutoConsoleVariable<int32> CVarRDKioskSigns25(TEXT("rd.KioskSigns25"), 1,
	TEXT("PR 9: 1 = each of Heaven's square's stands a board of its trade's words (973 kiosk; a town built after it changes); 0 = none"));
static TAutoConsoleVariable<int32> CVarRDStopSign25(TEXT("rd.StopSign25"), 1,
	TEXT("PR 9: 1 = Heaven's stop signs the new piece (973 stop: red with STOP both faces, the post to the sign's bottom); 0 = phase 19's (a town built after it changes)"));

bool RDHotelSleep25On() { return CVarRDHotelSleep25.GetValueOnGameThread() != 0; }
bool RDSpiral25On() { return CVarRDSpiral25.GetValueOnGameThread() != 0; }
bool RDHotelDoors25On() { return CVarRDHotelDoors25.GetValueOnGameThread() != 0; }
bool RDRoofHousing25On() { return CVarRDRoofHousing25.GetValueOnGameThread() != 0; }
bool RDKioskSigns25On() { return CVarRDKioskSigns25.GetValueOnGameThread() != 0; }
bool RDStopSign25On() { return CVarRDStopSign25.GetValueOnGameThread() != 0; }

namespace RDL25g
{
	// (973's spiral: change one, change the other)
	constexpr int32 SpTreads = 16;
	constexpr float SpWalkR = 68.f;
	// (RDHeaven20.cpp's floors: a storey's floor's top at 4 + 300 k, the roof's at 26 + 300 N)
	float FloorZ(int32 K) { return 4.f + 300.f * K; }
	float RoofZ(int32 N) { return 26.f + 300.f * N; }
	// (the kiosks' boards by trade (RDList17b.cpp's order; 973's KIOSK and hotel25_signs.py's: change one, change the others)
	const TCHAR* const Kiosk[12] = { TEXT("SPORTS"), TEXT("OUTDOOR"), TEXT("SAFETY"), TEXT("JEWELLER"), TEXT("PHARMACY"), TEXT("FOOD"), TEXT("PRINT"), TEXT("BOOKS"),
		TEXT("HERBS"), TEXT("HARDWARE"), TEXT("ELECTRONICS"), TEXT("NOVELTY") };
	const FIntPoint D4[4] = { FIntPoint(-1, 0), FIntPoint(1, 0), FIntPoint(0, -1), FIntPoint(0, 1) };
	/** a room's number from its plan's name ("room 203": "203") */
	FString Number(const FString& Name)
	{
		int32 Sp;
		return Name.FindLastChar(TEXT(' '), Sp) ? Name.Mid(Sp + 1) : Name;
	}
}

// ================================================================================================ the spiral core
bool ARDSection::SpiralWanted25(int32 BI) const
{
	if (!RDSpiral25On() || !Generator || Generator->TownPlan != 5 || !TownBlds.IsValidIndex(BI) || TownBlds[BI].Kind != TK_Tavern) return false;
	const FRDPiece* P = Generator->Piece(TEXT("Heaven.Spiral25"));
	return P && P->Mesh && CoreWanted20(BI);
}

int32 ARDSection::SpiralFlights25(int32 BI, const FCore20& C)
{
	const FTownBld& B = TownBlds[BI];
	const FVector Along = FRotator(0, TownBldYaw(B), 0).RotateVector(FVector(0, C.Sgn, 0));
	int32 Laid = 0;
	for (int32 K = 0; K < B.Storeys; ++K)
	{
		// (one turn a storey, its way on and off toward the stair's landing (place 1, tile 1); scaled in z to the storey's rise, the roof's 322)
		const float Z0 = RDL25g::FloorZ(K), Rise = (K == B.Storeys - 1 ? RDL25g::RoofZ(B.Storeys) : RDL25g::FloorZ(K + 1)) - Z0;
		AddPiece(TEXT("Heaven.Spiral25"), FTransform(Along.Rotation(), CorePoint20(C, 1.f, 0.f, Z0), FVector(1.f, 1.f, Rise / 300.f)));
		++Laid;
	}
	return Laid;
}

void ARDSection::SpiralLines25(int32 BI, const FCore20& C)
{
	const FTownBld& B = TownBlds[BI];
	const float M = Generator->TileSize;
	const int32 Nx = B.DoorSide < 2 ? B.Max.X - B.Min.X : B.Max.Y - B.Min.Y;
	const float Hx = Nx * M * 0.5f;
	const float Yaw0 = TownBldYaw(B);
	const FVector Along = FRotator(0, Yaw0, 0).RotateVector(FVector(0, C.Sgn, 0)), Across = FRotator(0, Yaw0, 0).RotateVector(FVector(1, 0, 0));
	const FVector Left = FRotator(0, Along.Rotation().Yaw + 90.f, 0).Vector();
	const float RoofZ = RDL25g::RoofZ(B.Storeys);
	// (the slabs probed: over the spiral and the shaft open, over both landings closed)
	for (int32 K = 1; K <= B.Storeys; ++K)
	{
		const float Z = K < B.Storeys ? RDL25g::FloorZ(K) : RoofZ;
		auto Pr = [&](float A, float T, int32 Open) { const FVector P = CorePoint20(C, A, T, Z); Storeys20.Add(FString::Printf(TEXT("probe|%d|%d|%.0f|%.0f|%.0f|%d"), BI, K, P.X, P.Y, P.Z, Open)); };
		Pr(1.f, 0.f, 1); Pr(0.f, 0.f, 1); Pr(0.f, 1.f, 0); Pr(1.f, 1.f, 0);
	}
	{
		const FVector Edge = TownBldPoint(B, Hx - M * 0.5f, C.Y0 + C.Sgn * 1.5f * M, RoofZ);
		Storeys20.Add(FString::Printf(TEXT("roofedge|%d|%.0f|%.0f|%.0f|%.3f|%.3f"), BI, Edge.X, Edge.Y, Edge.Z, Across.X, Across.Y));
		const FVector Dr = TileWorld(B.DoorTile, RDL25g::FloorZ(0)), Fr = CorePoint20(C, 2.f, 1.f, RDL25g::FloorZ(0)), Ln = CorePoint20(C, 0.f, 1.f, RDL25g::FloorZ(0));
		Storeys20.Add(FString::Printf(TEXT("wayin|%d|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f"), BI, Dr.X, Dr.Y, Dr.Z, Fr.X, Fr.Y, Fr.Z, Ln.X, Ln.Y, Ln.Z));
	}
	// (the way up: the lift's landing (route[0]: closed on every storey), the stair's landing, then round each turn at 68 cm from the post over
	// the middle of each tread (its top), the landing at each floor; "spiral25|..." the same points with their storey and tread)
	auto Rp = [&](const FVector& P) { Storeys20.Add(FString::Printf(TEXT("route|%d|%.0f|%.0f|%.0f"), BI, P.X, P.Y, P.Z)); };
	Rp(CorePoint20(C, 0.f, 1.f, RDL25g::FloorZ(0))); Rp(CorePoint20(C, 1.f, 1.f, RDL25g::FloorZ(0)));
	for (int32 K = 0; K < B.Storeys; ++K)
	{
		const float Z0 = RDL25g::FloorZ(K), Rise = (K == B.Storeys - 1 ? RoofZ : RDL25g::FloorZ(K + 1)) - Z0;
		const FVector Ctr = CorePoint20(C, 1.f, 0.f, Z0);
		for (int32 I = 0; I < RDL25g::SpTreads; ++I)
		{
			const float Th = FMath::DegreesToRadians((I + 0.5f) * 360.f / RDL25g::SpTreads);
			const FVector P = Ctr + (Along * FMath::Cos(Th) + Left * FMath::Sin(Th)) * RDL25g::SpWalkR + FVector(0.f, 0.f, (I + 1) * Rise / RDL25g::SpTreads);
			Rp(P);
			Storeys20.Add(FString::Printf(TEXT("spiral25|%d|%d|%d|%.0f|%.0f|%.1f"), BI, K, I, P.X, P.Y, P.Z));
		}
		const FVector L = CorePoint20(C, 1.f, 1.f, Z0 + Rise);
		Rp(L);
		Storeys20.Add(FString::Printf(TEXT("spiral25|%d|%d|%d|%.0f|%.0f|%.1f"), BI, K, RDL25g::SpTreads, L.X, L.Y, L.Z));
	}
}

void ARDSection::CheckSpiralReach25(int32 BI)
{
	// (every storey's floor to the stair's landing (place 1, tile 1) over its plan's open tiles and the core's two landings)
	const FCore20* C = Cores20.Find(BI);
	const FRDBldPlan23* Pp = Plans23.Find(BI);
	if (!C || !TownBlds.IsValidIndex(BI)) return;
	const FTownBld& B = TownBlds[BI];
	const FIntPoint LiftL = WorldToLocal(CorePoint20(*C, 0.f, 1.f, 0.f)), StairL = WorldToLocal(CorePoint20(*C, 1.f, 1.f, 0.f));
	for (int32 K = 0; K < B.Storeys; ++K)
	{
		TSet<FIntPoint> Walk;
		const FRDPlanStorey23* St = Pp && Pp->Storeys.IsValidIndex(K) ? &Pp->Storeys[K] : nullptr;
		if (St)
			for (int32 A = 0; A < Pp->D; ++A)
				for (int32 Bb = 0; Bb < Pp->W; ++Bb)
					if (St->Grid.IsValidIndex(A * Pp->W + Bb) && St->Grid[A * Pp->W + Bb] == 0 && FIntPoint(A, Bb) != St->Desk && !(A < Pp->CoreA && Bb < Pp->CoreB)) Walk.Add(PlanTile23(B, *Pp, A, Bb));
		const int32 NFloor = Walk.Num();
		Walk.Add(LiftL); Walk.Add(StairL);
		TSet<FIntPoint> Seen; TArray<FIntPoint> Q;
		for (const FIntPoint& T : Walk) if (T != LiftL && T != StairL) { Seen.Add(T); Q.Add(T); }
		for (int32 H = 0; H < Q.Num(); ++H)
			for (const FIntPoint& D : RDL25g::D4)
			{
				const FIntPoint Nb = Q[H] + D;
				if (!Walk.Contains(Nb) || Seen.Contains(Nb)) continue;
				Seen.Add(Nb); Q.Add(Nb);
			}
		const bool bOk = Seen.Contains(StairL);
		const FVector W = TileWorld(StairL, RDL25g::FloorZ(K));
		Storeys20.Add(FString::Printf(TEXT("reach24|%d|%s|%d|%d|0|spiral|%d|1|1|%.0f|%.0f|%.0f"), BI, *RDTownKindName(B.Kind), K, B.Storeys, bOk ? 1 : 0, W.X, W.Y, W.Z));
		if (!bOk) UE_LOG(LogRDList25g, Warning, TEXT("RDSPIRAL25 building %d storey %d of %d: the spiral's landing is not reached from its floor (%d open tiles)"), BI, K, B.Storeys, NFloor);
	}
}

// ================================================================================================ the doors
int32 ARDSection::MakeDoor25g(int32 BI, int32 K, uint8 Kind, const FString& Label, const FVector& Mid, const FVector& Along, const FVector& In, float W, float H)
{
	if (!bBuildStatic || !Generator) return -1;
	UStaticMesh* Mesh = nullptr;
	FTransform Rel;
	if (const FRDPiece* P = Generator->Piece(TEXT("Heaven.DoorLeaf25")); P && P->Mesh)
	{
		// (973's leaf: its hinge at y 0, 118 wide along +Y, 220 high)
		Mesh = P->Mesh;
		Rel = FTransform(FRotator::ZeroRotator, FVector::ZeroVector, FVector(1.f, W / 118.f, H / 220.f));
	}
	else
	{
		Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		Rel = FTransform(FRotator::ZeroRotator, FVector(0.f, W * 0.5f, H * 0.5f), FVector(0.04f, W / 100.f, H / 100.f));
	}
	if (!Mesh) return -1;
	FDoor25g D;
	D.Bld = BI; D.K = K; D.Kind = Kind; D.Label = Label; D.Along = Along.GetSafeNormal2D(); D.In = In.GetSafeNormal2D(); D.W = W; D.H = H;
	// (the leaf's +Y along the doorway: the pivot turned so; it swings into the room)
	D.Yaw0 = D.Along.Rotation().Yaw - 90.f;
	D.Sign = FVector::DotProduct(FRotator(0.f, D.Along.Rotation().Yaw + 90.f, 0.f).Vector(), D.In) > 0.f ? 1.f : -1.f;
	USceneComponent* Pv = NewObject<USceneComponent>(this, NAME_None, RF_Transactional);
	Pv->SetMobility(EComponentMobility::Movable);
	Pv->SetupAttachment(RootComponent);
	Pv->ComponentTags.Add(TEXT("Door25g"));
	Pv->RegisterComponent();
	AddInstanceComponent(Pv);
	Pv->SetWorldLocationAndRotation(Mid - D.Along * (W * 0.5f) + FVector(0.f, 0.f, 1.f), FRotator(0.f, D.Yaw0, 0.f));
	UStaticMeshComponent* L = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transactional);
	L->SetStaticMesh(Mesh);
	L->SetMobility(EComponentMobility::Movable);
	L->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	L->SetCastShadow(false);
	L->SetupAttachment(Pv);
	L->ComponentTags.Add(TEXT("Door25g"));
	L->LDMaxDrawDistance = 4000.f; L->SetCachedMaxDrawDistance(4000.f);
	L->RegisterComponent();
	AddInstanceComponent(L);
	L->SetRelativeTransform(Rel);
	D.Pivot = Pv; D.Leaf = L;
	return Doors25g.Add(D);
}

void ARDSection::ClearDoors25g(int32 BI, uint8 Kind)
{
	// (a replan with static building off keeps what was made; BI -1: every one, of every kind, and the numbers)
	if (!bBuildStatic) return;
	for (int32 I = Doors25g.Num() - 1; I >= 0; --I)
	{
		FDoor25g& D = Doors25g[I];
		if (BI >= 0 && (D.Bld != BI || D.Kind != Kind)) continue;
		if (UStaticMeshComponent* L = D.Leaf.Get()) L->DestroyComponent();
		if (USceneComponent* P = D.Pivot.Get()) P->DestroyComponent();
		Doors25g.RemoveAt(I);
	}
	if (Kind == 1 || BI < 0)
		for (int32 I = Numbers25g.Num() - 1; I >= 0; --I)
			if (BI < 0 || Numbers25g[I].Bld == BI) { if (UTextRenderComponent* T = Numbers25g[I].Text.Get()) T->DestroyComponent(); Numbers25g.RemoveAt(I); }
}

void ARDSection::NoteBathDoor25(int32 BI, int32 K, const FVector& Mid, const FVector& Along, const FVector& In, float W)
{
	FBathDoor25 Nb; Nb.Bld = BI; Nb.K = K; Nb.Mid = Mid; Nb.Along = Along; Nb.In = In; Nb.W = W;
	BathDoors25.Add(Nb);
}

void ARDSection::HotelDoors25(int32 BI)
{
	ON_SCOPE_EXIT { BathDoors25.RemoveAll([BI](const FBathDoor25& Bn) { return Bn.Bld == BI; }); };
	if (!Generator || Generator->TownPlan != 5 || !TownBlds.IsValidIndex(BI) || TownBlds[BI].Kind != TK_Tavern) return;
	const FRDBldPlan23* Pp = Plans23.Find(BI);
	ClearDoors25g(BI, 1); ClearDoors25g(BI, 2);
	if (bBuildStatic) HotelTownLocks27.RemoveAll([BI](const FHotelTownLock27& L) { return L.Bld == BI; });          // (the list of 2026-12-11, PR 7)
	if (!Pp || !RDHotelDoors25On() || !bBuildStatic) return;
	const FTownBld& B = TownBlds[BI];
	const float M = Generator->TileSize;
	int32 Leaves = 0, Town = 0, Plates = 0, Baths = 0;
	for (int32 K = 0; K < Pp->Storeys.Num(); ++K)
	{
		const FRDPlanStorey23& S = Pp->Storeys[K];
		const float Z = 4.f + 300.f * K;
		for (const FRDPlanDoor23& Dr : S.Doors)
		{
			if (!S.Rooms.IsValidIndex(Dr.Ra)) continue;
			const FRDPlanRoom23& Rm = S.Rooms[Dr.Ra];
			if (Rm.Role != PR23_GuestRoom && Rm.Role != PR23_Laundry) continue;
			const FVector Mid = PlanPoint23(B, *Pp, (Dr.Ta.X + Dr.Tb.X + 1) * M * 0.5f, (Dr.Ta.Y + Dr.Tb.Y + 1) * M * 0.5f, Z);
			const FVector Ca = PlanPoint23(B, *Pp, (Dr.Ta.X + 0.5f) * M, (Dr.Ta.Y + 0.5f) * M, Z), Cb = PlanPoint23(B, *Pp, (Dr.Tb.X + 0.5f) * M, (Dr.Tb.Y + 0.5f) * M, Z);
			const FVector In = (Ca - Cb).GetSafeNormal2D(), Along(-In.Y, In.X, 0.f);
			// (the ground floor's doorways have the town's own leaves (TownDoors), where the plan's edge took one)
			bool bTown = false;
			int32 TownDi = -1;
			if (K == 0) if (const int32* Di = DoorEdges.Find(EdgeKey(PlanTile23(B, *Pp, Dr.Ta.X, Dr.Ta.Y), PlanTile23(B, *Pp, Dr.Tb.X, Dr.Tb.Y)))) { bTown = Doors.IsValidIndex(*Di); TownDi = *Di; }
			// (the list of 2026-12-11, PR 7: a guest room's doorway noted with its lock (RDList27g.cpp))
			if (bTown) { ++Town; if (Rm.Role == PR23_GuestRoom) NoteHotelLock27(BI, K, Rm.Name, -1, TownDi, Mid, In); }
			else if (const int32 Di25 = MakeDoor25g(BI, K, 1, Rm.Name, Mid, Along, In, 118.f, 220.f); Di25 >= 0) { ++Leaves; if (Rm.Role == PR23_GuestRoom) NoteHotelLock27(BI, K, Rm.Name, Di25, -1, Mid, In); }
			if (Rm.Role != PR23_GuestRoom) continue;
			// (its number on a plate beside the door on the hallway's side, on the latch's side 80 cm from the doorway's middle, 150 cm up; the
			// partition's face 6 cm off its line)
			const FVector Out = -In;
			const FVector At = Mid + Out * 6.5f + Along * 80.f + FVector(0.f, 0.f, 150.f);
			if (Generator->Piece(TEXT("Heaven.NumberPlate25"))) { AddPiece(TEXT("Heaven.NumberPlate25"), FTransform(Out.Rotation(), At), true); ++Plates; }
			UTextRenderComponent* Tx = NewObject<UTextRenderComponent>(this, NAME_None, RF_Transactional);
			Tx->SetupAttachment(RootComponent);
			Tx->SetMobility(EComponentMobility::Movable);
			Tx->SetText(FText::FromString(RDL25g::Number(Rm.Name)));
			Tx->SetHorizontalAlignment(EHTA_Center);
			Tx->SetVerticalAlignment(EVRTA_TextCenter);
			Tx->SetWorldSize(9.f);
			Tx->SetTextRenderColor(FColor(236, 226, 196));
			Tx->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Tx->ComponentTags.Add(TEXT("Door25g"));
			Tx->LDMaxDrawDistance = 2000.f; Tx->SetCachedMaxDrawDistance(2000.f);
			Tx->SetWorldTransform(FTransform(Out.Rotation(), At + Out * 1.5f));
			Tx->RegisterComponent();
			AddInstanceComponent(Tx);
			FNumber25 Nb; Nb.Bld = BI; Nb.K = K; Nb.Label = RDL25g::Number(Rm.Name); Nb.Text = Tx; Nb.Room = Dr.Ra;
			Numbers25g.Add(Nb);
		}
	}
	// (the baths' enclosures, noted as they were laid (RDList23g.cpp's Enclose): a leaf in each one's doorway, 212 high under its lintel)
	for (const FBathDoor25& Bn : BathDoors25)
		if (Bn.Bld == BI && MakeDoor25g(BI, Bn.K, 2, TEXT("bath"), Bn.Mid, Bn.Along, Bn.In, Bn.W - 2.f, 212.f) >= 0) ++Baths;
	Lines25g.Add(FString::Printf(TEXT("hotel25|%d|%d|%d|%d|%d|%d|%d"), BI, B.Storeys, Cores20.Contains(BI) && Cores20[BI].bSpiral25 ? 1 : 0, Leaves, Town, Plates, Baths));
}

// ================================================================================================ the roofs' housings
void ARDSection::RoofHousing25(int32 BI)
{
	ClearDoors25g(BI, 3);
	const FCore20* Cp = Cores20.Find(BI);
	if (!RDRoofHousing25On() || !Cp || !Generator || !TownBlds.IsValidIndex(BI)) return;
	const FCore20& C = *Cp;
	const FTownBld& B = TownBlds[BI];
	const float M = Generator->TileSize;
	const int32 Ns = B.Storeys;
	const float RZ = RDL25g::RoofZ(Ns);
	const float Yaw0 = TownBldYaw(B);
	const FVector Along = FRotator(0, Yaw0, 0).RotateVector(FVector(0, C.Sgn, 0)), Across = FRotator(0, Yaw0, 0).RotateVector(FVector(1, 0, 0));
	const int32 Np = C.bSpiral25 ? 2 : 3, Nt = C.bSpiral25 ? 2 : 4;
	// (the stair's landing on the roof and the door's tile on the side toward the row before the core (the last place, +Across): the spiral's
	// landing tile 1; a switchback's last flight's landing (tile 3 going out, tile 0 coming back) where the lift's strip is at the back; tile 3
	// with the lift's strip at the front (its shaft at tile 0 there))
	const int32 S = (Ns - 1) % 2;
	const FIntPoint StairT = C.bSpiral25 ? FIntPoint(1, 1) : FIntPoint(FMath::RoundToInt(C.Strip24((float)S)), S == 0 ? 3 : 0);
	const int32 Td = C.bSpiral25 ? 1 : (C.bBack24 ? StairT.Y : 3);
	const FIntPoint LiftT(FMath::RoundToInt(C.Strip24(2.f)), 1), ShaftT(LiftT.X, 0);
	// (a point of the core's frame in tiles from its corner (a across from the back wall, t along from the side wall), world)
	auto Pt = [&](float A, float T, float Z) { return CorePoint20(C, A - 0.5f, T - 0.5f, Z); };
	const FName Wall = HvWallPiece23(BI, TEXT("Heaven.Wall23"));
	int32 Boxes = 0;
	auto Box = [&](float A0, float A1, float T0, float T1, float Z0, float Z1)
	{
		const FVector Cb = Pt((A0 + A1) * 0.5f, (T0 + T1) * 0.5f, Z0);
		AddPiece(Wall, FTransform(FRotator(0, Yaw0, 0), Cb, FVector(FMath::Abs(A1 - A0) * M / 100.f, FMath::Abs(T1 - T0) * M / 100.f, (Z1 - Z0) / 100.f)));
		++Boxes;
	};
	const float Th = 6.f / M, Top = RZ + 279.5f;
	// (the walls on the core's four lines, 12 cm thick, to 279.5 over the roof (the roof slab's underside at 280, no shared face); a doorway 120
	// wide in the front wall with its lintel over 222)
	Box(-Th, Th, 0.f, (float)Nt, RZ, Top);
	Box(0.f, (float)Np, -Th, Th, RZ, Top);
	Box(0.f, (float)Np, Nt - Th, Nt + Th, RZ, Top);
	const float G0 = Td + 0.5f - 60.f / M, G1 = Td + 0.5f + 60.f / M;
	if (G0 > 0.f) Box(Np - Th, Np + Th, 0.f, G0, RZ, Top);
	if (G1 < Nt) Box(Np - Th, Np + Th, G1, (float)Nt, RZ, Top);
	Box(Np - Th + 0.002f, Np + Th - 0.002f, G0, G1, RZ + 222.f, Top);
	// (the roof: 16 cm, over the walls by 5 cm each way)
	Box(-Th - 5.f / M, Np + Th + 5.f / M, -Th - 5.f / M, Nt + Th + 5.f / M, RZ + 280.f, RZ + 296.f);
	// (a ceiling panel under it, its top 2.5 cm under the roof's underside)
	if (Generator->Piece(TEXT("Heaven.CeilingPanel20"))) AddPiece(TEXT("Heaven.CeilingPanel20"), FTransform(FRotator(0, Yaw0, 0), Pt(Np * 0.5f, Nt * 0.5f, RZ + 277.5f)), true);
	// (the door: its middle on the front wall's line, swinging in)
	const FVector Mid = Pt((float)Np, Td + 0.5f, RZ);
	const int32 Di = MakeDoor25g(BI, Ns, 3, C.bSpiral25 ? TEXT("roof spiral") : TEXT("roof"), Mid, Along, -Across, 118.f, 220.f);
	Lines25g.Add(FString::Printf(TEXT("housing25|%d|%d|%d|%d|%d|%d|%.0f|%.0f|%.0f|%.3f|%.3f|%.0f|%.0f|%d|%s"), BI, C.bSpiral25 ? 1 : 0, Np, Nt, Td, Di, Mid.X, Mid.Y, Mid.Z, -Across.X, -Across.Y,
		RZ + GetActorLocation().Z, RZ + 280.f + GetActorLocation().Z, Boxes, *RDTownKindName(B.Kind)));
	// (the ways for the tests: from the stair's landing and from the lift's landing over the roof's closed core tiles to the door's tile, its
	// doorway, and 150 cm out on the roof)
	auto Walkable = [&](const FIntPoint& T)
	{
		if (T.X < 0 || T.Y < 0 || T.X >= Np || T.Y >= Nt || T == ShaftT) return false;
		return !CoreOpenAt20(BI, Ns, CorePoint20(C, (float)T.X, (float)T.Y, 0.f));
	};
	const FIntPoint DoorT(Np - 1, Td);
	for (int32 From = 0; From < 2; ++From)
	{
		const FIntPoint St = From == 0 ? StairT : LiftT;
		TMap<FIntPoint, FIntPoint> Prev; TArray<FIntPoint> Q;
		if (Walkable(St)) { Prev.Add(St, St); Q.Add(St); }
		for (int32 H = 0; H < Q.Num(); ++H)
			for (const FIntPoint& D : RDL25g::D4)
			{
				const FIntPoint Nb = Q[H] + D;
				if (!Walkable(Nb) || Prev.Contains(Nb)) continue;
				Prev.Add(Nb, Q[H]); Q.Add(Nb);
			}
		TArray<FVector> Way;
		if (Prev.Contains(DoorT))
		{
			for (FIntPoint T = DoorT; ; T = Prev[T]) { Way.Insert(CorePoint20(C, (float)T.X, (float)T.Y, RZ), 0); if (T == St) break; }
			Way.Add(Mid); Way.Add(Mid + Across * 150.f);
		}
		for (int32 J = 0; J < Way.Num(); ++J) Lines25g.Add(FString::Printf(TEXT("hway25|%d|%d|%d|%.0f|%.0f|%.0f"), BI, From, J, Way[J].X, Way[J].Y, Way[J].Z));
		if (Way.Num() == 0) UE_LOG(LogRDList25g, Warning, TEXT("RDHOUSING25 building %d: no way over the roof's core from the %s to its door"), BI, From == 0 ? TEXT("stair") : TEXT("lift"));
	}
}

// ================================================================================================ the kiosks' boards
void ARDSection::KioskSign25(const FTownSpot& Sp, const FRDStallDesign18& Ds)
{
	if (!RDKioskSigns25On() || !Generator || Generator->TownPlan != 5) return;
	const int32 Trade = Sp.Bld & 15;
	if (Sp.Bld < 0 || Trade >= 12) return;
	const FName Nm(*FString::Printf(TEXT("Heaven.KioskSign25_%s"), RDL25g::Kiosk[Trade]));
	const FRDPiece* Sg = Generator->Piece(Nm);
	if (!Sg || !Sg->Mesh) { Lines25g.Add(FString::Printf(TEXT("kiosk25|%.0f|%.0f|%.1f|%d|%s|0|0|0|0|0|0"), Sp.At.X, Sp.At.Y, Sp.Yaw, Trade, RDL25g::Kiosk[Trade])); return; }
	// (the design's box in the stand's frame (its counter +X): each part's mesh's box through its Adjust and its place)
	FBox Bx(ForceInit);
	for (int32 K = 0; K < Ds.Parts.Num(); ++K)
	{
		const FRDPiece* P = Generator->Piece(Ds.Parts[K]);
		if (!P) continue;
		const FTransform Xf = Ds.PartXf.IsValidIndex(K) ? Ds.PartXf[K] : FTransform::Identity;
		if (P->Mesh) Bx += P->Mesh->GetBoundingBox().TransformBy(P->Adjust * Xf);
		else Bx += FBox(FVector(-P->Size.X * 0.5f, -P->Size.Y * 0.5f, 0.f), FVector(P->Size.X * 0.5f, P->Size.Y * 0.5f, P->Size.Z)).TransformBy(Xf);
	}
	if (!Bx.IsValid) Bx = FBox(FVector(-130.f, -130.f, 0.f), FVector(130.f, 130.f, 220.f));
	// (behind the stand (and its keeper: the stands' 2.6 m square's back at -130), over everything the design has and over a head (205 cm), on
	// two posts from the ground; facing the counter's side, its words on both faces)
	const float BackX = FMath::Min((float)Bx.Min.X, -130.f) - 10.f;
	// (seen over the stand: the board's foot over the line from an eye 165 cm up 5 m before the stand's middle across the design's top at its
	// front. Only 12 cm over its top, behind a roofed kiosk (250 cm, its front about 130 cm before the middle), the roof hid it from 6 m (884
	// r25e's kiosk25: the BOOKS board read flat, a step of 0.84))
	const float FrontX = FMath::Clamp((float)Bx.Max.X, -100.f, 260.f), DesTop = (float)Bx.Max.Z;
	const float OverZ = DesTop > 165.f ? (DesTop - 165.f) / FMath::Max(500.f - FrontX, 120.f) * (FrontX - BackX) : 0.f;
	const float Zb = FMath::Max(DesTop + 12.f + OverZ, 205.f);
	const FTransform St(FRotator(0, Sp.Yaw, 0), Sp.At);
	AddPiece(Nm, FTransform(FRotator::ZeroRotator, FVector(BackX, 0.f, Zb)) * St, true);
	if (Generator->Piece(TEXT("Heaven.KioskPost25")))
		for (const float Y : { -70.f, 70.f }) AddPiece(TEXT("Heaven.KioskPost25"), FTransform(FRotator::ZeroRotator, FVector(BackX, Y, 0.f), FVector(1.f, 1.f, (Zb - 1.f) / 100.f)) * St, true);
	const FVector At = St.TransformPosition(FVector(BackX, 0.f, Zb));
	Lines25g.Add(FString::Printf(TEXT("kiosk25|%.0f|%.0f|%.1f|%d|%s|1|%.0f|%.0f|%.0f|%.0f|%.0f"), Sp.At.X, Sp.At.Y, Sp.Yaw, Trade, RDL25g::Kiosk[Trade], At.X, At.Y, At.Z, Bx.Max.Z, Bx.Min.X));
}

// ================================================================================================ the stop signs
bool ARDSection::StopSign25(const FVector& P, float Yaw)
{
	if (!RDStopSign25On() || !Generator || !Generator->Piece(TEXT("Heaven.StopSign25"))) return false;
	AddPieceAt(TEXT("Heaven.StopSign25"), P, Yaw);
	Lines25g.Add(FString::Printf(TEXT("stop25|%.0f|%.0f|%.0f|%.1f"), P.X, P.Y, P.Z, Yaw));
	return true;
}

// ================================================================================================ the doors at play
void ARDSection::TickDoors25(float Dt, const FVector& Her, const TArray<FVector>& Folk)
{
	for (FDoor25g& D : Doors25g)
	{
		USceneComponent* Pv = D.Pivot.Get();
		if (!Pv) continue;
		// (where it is now: its pivot is lifted with a Closed Structures building's inside)
		const FVector Mid = Pv->GetComponentLocation() - FVector(0.f, 0.f, 1.f) + D.Along * (D.W * 0.5f);
		const float Dh = FVector::Dist2D(Her, Mid);
		// (the list of 2026-12-11, PR 7 (RDList27g.cpp): a guest room's locked door does not open for her from the hallway (from inside it does);
		// a broken one stands open)
		const uint8 Lock27 = D.Lock27.IsEmpty() ? 1 : HotelLockState27(D.Lock27);
		const bool bHerShut27 = Lock27 == 0 && FVector::DotProduct(FVector(Her.X - Mid.X, Her.Y - Mid.Y, 0.f), D.In) < 10.f;
		bool bNear = !bHerShut27 && Dh < 230.f && FMath::Abs(Her.Z - Mid.Z - 92.f) < 160.f;
		if (!bNear && Dh < 2500.f)
			for (const FVector& F : Folk) if (FVector::Dist2D(F, Mid) < 170.f && FMath::Abs(F.Z - Mid.Z - 92.f) < 160.f) { bNear = true; break; }
		if (bNear || Lock27 == 2) D.Hold = 1.5f; else D.Hold = FMath::Max(0.f, D.Hold - Dt);
		float Want = D.Hold > 0.f ? 1.f : 0.f;
		if (Doors25gForce >= 0) Want = Doors25gForce > 0 ? 1.f : 0.f;
		if (D.Alpha == Want) continue;
		D.Alpha = Doors25gForce >= 0 ? Want : FMath::FInterpConstantTo(D.Alpha, Want, Dt, 1.8f);
		const float E = D.Alpha * D.Alpha * (3.f - 2.f * D.Alpha);
		Pv->SetWorldRotation(FRotator(0.f, D.Yaw0 + D.Sign * 90.f * E, 0.f));
	}
}

void ARDDungeonGenerator::TickHotel25(float Dt)
{
	TickHotelLocks27();          // (the list of 2026-12-11, PR 7: a pick or a cast at a guest room's lock (RDList27g.cpp))
	ARDSection* S = GetSection(FIntPoint::ZeroValue);
	if (!S || S->IsBuilding() || S->Doors25g.Num() == 0) return;
	const APawn* Pw = UGameplayStatics::GetPlayerPawn(this, 0);
	const FVector Her = Pw ? Pw->GetActorLocation() : FVector(1e9f);
	// (the townspeople within 30 m of her: a door only opens for them where she may see it)
	TArray<FVector> Folk;
	for (const ARDTownsfolk* T : TownPeople)
		if (IsValid(T) && !T->IsHidden() && FVector::Dist2D(T->GetActorLocation(), Her) < 3000.f) Folk.Add(T->GetActorLocation());
	S->TickDoors25(Dt, Her, Folk);
}

void ARDDungeonGenerator::SetDoors25g(int32 Force)
{
	if (ARDSection* S = GetSection(FIntPoint::ZeroValue)) S->Doors25gForce = Force;
}

// ================================================================================================ the hotel's sleepers
bool ARDSection::HotelSleep25(int32 Hb) const
{
	return RDHotelSleep25On() && Generator && Generator->TownPlan == 5 && TownBlds.IsValidIndex(Hb) && TownBlds[Hb].Kind == TK_Tavern && Plans23.Contains(Hb);
}

int32 ARDSection::HotelRoomAt25(const FVector& W, int32* OutStorey, int32* OutBld) const
{
	// (the plan's room under a point of a planned hotel (its storey by its height), -1 none; the room's role through the plan)
	if (OutStorey) *OutStorey = -1;
	if (OutBld) *OutBld = -1;
	const FIntPoint T = WorldToLocal(W);
	for (const TPair<int32, FRDBldPlan23>& Kv : Plans23)
	{
		if (!TownBlds.IsValidIndex(Kv.Key) || TownBlds[Kv.Key].Kind != TK_Tavern) continue;
		const FRDBldPlan23& P = Kv.Value;
		const FTownBld& B = TownBlds[Kv.Key];
		const int32 K = FMath::Clamp(FMath::FloorToInt((W.Z - GetActorLocation().Z + 40.f) / 300.f), 0, FMath::Max(0, P.Storeys.Num() - 1));
		for (int32 A = 0; A < P.D; ++A)
			for (int32 Bb = 0; Bb < P.W; ++Bb)
			{
				if (PlanTile23(B, P, A, Bb) != T || !P.Storeys.IsValidIndex(K)) continue;
				if (OutStorey) *OutStorey = K;
				if (OutBld) *OutBld = Kv.Key;
				const FRDPlanStorey23& S = P.Storeys[K];
				return S.Grid.IsValidIndex(A * P.W + Bb) ? S.Grid[A * P.W + Bb] : -1;
			}
	}
	return -1;
}

bool ARDDungeonGenerator::HotelBed25(ARDSection* S, ARDTownsfolk* T, int32 Who)
{
	if (!S || !T || !GetWorld()) return false;
	const int32 Hb = T->GetHomeBuilding();
	const FRDHome23* Hm = S->Homes23.Find(Hb);
	if (!Hm) return false;
	// (a free guest room's bed of the hotel (PR 8's beds, recorded by room), the ground floor's first, the nearest its post)
	int32 Best = -1; double BestK = 1e30;
	for (const FRDHomeBed23& Hbd : Hm->Beds)
	{
		const int32 I = S->TownBeds.IndexOfByPredicate([&](const ARDSection::FTownBed& Bd) { return Bd.Bld == Hb && Bd.Taken < 0 && !Bd.bMade && FVector::Dist(Bd.At, Hbd.At) < 2.f; });
		if (I < 0) continue;
		const double Key = Hbd.K * 1e8 + FVector::Dist2D(Hbd.At, T->Post);
		if (Key < BestK) { BestK = Key; Best = I; }
	}
	if (Best < 0) return false;
	ARDSection::FTownBed& Bd = S->TownBeds[Best];
	Bd.Taken = Who;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(RDHotelBed25), true);
	for (ARDTownsfolk* P : TownPeople) if (IsValid(P)) Q.AddIgnoredActor(P);
	FHitResult Hit;
	float Top = Bd.At.Z + 55.f;
	const bool bRec = S->HasRecord17(Bd.Bld);
	if (GetWorld()->LineTraceSingleByChannel(Hit, Bd.At + FVector(0, 0, 200.f), Bd.At - FVector(0, 0, 20.f), ECC_Visibility, Q) && (!bRec || Hit.ImpactPoint.Z > Bd.At.Z + 20.f)) Top = Hit.ImpactPoint.Z;
	// (the drunk pack's lying clip lies 18 cm higher than the townsfolk's own: AssignTownBeds' rule)
	if (Townsfolk.IsValidIndex(T->Def))
		if (const TObjectPtr<UAnimationAsset>* Sl = Townsfolk[T->Def].WorkClips.Find(TEXT("Sleep")); Sl && *Sl && (*Sl)->GetPathName().Contains(TEXT("Drunk_Man_Animations"))) Top -= 18.f;
	const FVector Lie = Bd.At + FRotator(0.f, Bd.Yaw, 0.f).Vector() * 15.f;
	T->SetBed(FVector(Lie.X, Lie.Y, Top), Bd.Yaw);
	T->bFade25 = false;
	return true;
}

bool ARDTownsfolk::TickFade25(float Now, float Dt)
{
	if (!bFade25 || !Gen || !Gen->bDayNight || !Section) return false;
	const float H = Gen->GetTownHour();
	const bool bNight = H >= 21.f || H < 6.5f;
	auto Fade = [&](float F)
	{
		Work24Fade = F;
		TInlineComponentArray<USkeletalMeshComponent*> Cs(this);
		if (Work24Mats.Num() == 0)
			for (USkeletalMeshComponent* C : Cs) for (int32 I = 0; I < C->GetNumMaterials(); ++I)
				Work24Mats.Emplace(TWeakObjectPtr<UMeshComponent>(C), TPair<int32, TWeakObjectPtr<UMaterialInterface>>(I, C->GetMaterial(I)));
		TArray<USkeletalMeshComponent*> Parts;
		for (USkeletalMeshComponent* C : Cs) if (C != Body) Parts.Add(C);
		RDFadeBody24(Gen->FadeMasters24, Body, Parts, F);
	};
	switch (Fade25State)
	{
	case 0:
		if (!bNight) return false;
		// (21:00: its work left, its way given up, faded out where it stands; a keeper's work shut until it is back)
		if (Act != 0) EndWork();
		Path.Reset();
		if (bInBed) { bInBed = false; SetActorLocation(PreBed); }
		bSleeping = false; SetClip(false);
		if (bNightKeeper23) { bAway23 = true; bNightWant23 = true; }
		Fade25State = 2; ++Fades25;
		return true;
	case 2:
		Fade(FMath::Max(0.f, Work24Fade - Dt / 1.5f));
		if (Work24Fade <= 0.f) { SetActorHiddenInGame(true); SetActorEnableCollision(false); Fade25State = 3; }
		return true;
	case 3:
		if (bNight) return true;
		// (half past six: back at its post, faded in)
		SetActorLocation(FVector(Post.X, Post.Y, GetActorLocation().Z));
		SetActorRotation(FRotator(0.f, HomeYaw, 0.f));
		SetActorHiddenInGame(false); SetActorEnableCollision(true);
		Fade(0.f); Fade25State = 4;
		return true;
	case 4:
		Fade(FMath::Min(1.f, Work24Fade + Dt / 1.5f));
		SetClip(false);
		if (Work24Fade >= 1.f)
		{
			for (const auto& Kv : Work24Mats) if (UMeshComponent* C = Kv.Key.Get()) C->SetMaterial(Kv.Value.Key, Kv.Value.Value.Get());
			Work24Mats.Reset(); Work24Fade = 1.f;
			Fade25State = 0; Act = 0; NextTrip = Now;
			if (bNightKeeper23) { bAway23 = false; bNightWant23 = false; BackHow23 = 3; BackDist23 = 0.f; }
		}
		return true;
	default:
		Fade25State = 0;
		return false;
	}
}

// ================================================================================================ for the tests
void ARDSection::HotelLines25(TArray<FString>& Out) const
{
	// (every planned hotel's rooms and doorways on every storey: its room's role, the doorway's middle and its way in, the town's leaf there if
	// any (its index in Doors and where its leaf stands))
	if (!Generator) return;
	const float M = Generator->TileSize;
	for (const TPair<int32, FRDBldPlan23>& Kv : Plans23)
	{
		if (!TownBlds.IsValidIndex(Kv.Key) || TownBlds[Kv.Key].Kind != TK_Tavern) continue;
		const FRDBldPlan23& P = Kv.Value;
		const FTownBld& B = TownBlds[Kv.Key];
		Out.Add(FString::Printf(TEXT("hotelplan25|%d|%d|%d|%d|%d|%d|%d|%d"), Kv.Key, P.D, P.W, P.Storeys.Num(), P.bCore ? 1 : 0, P.CoreA, P.CoreB, B.Storeys));
		for (int32 K = 0; K < P.Storeys.Num(); ++K)
		{
			const FRDPlanStorey23& St = P.Storeys[K];
			int32 Guests = 0;
			for (const FRDPlanRoom23& Rm : St.Rooms) if (Rm.Role == PR23_GuestRoom) ++Guests;
			Out.Add(FString::Printf(TEXT("hstorey25|%d|%d|%d|%d|%d"), Kv.Key, K, St.Rooms.Num(), St.Doors.Num(), Guests));
			for (const FRDPlanDoor23& Dr : St.Doors)
			{
				if (!St.Rooms.IsValidIndex(Dr.Ra)) continue;
				const FRDPlanRoom23& Rm = St.Rooms[Dr.Ra];
				const float Z = 4.f + 300.f * K;
				const FVector Mid = PlanPoint23(B, P, (Dr.Ta.X + Dr.Tb.X + 1) * M * 0.5f, (Dr.Ta.Y + Dr.Tb.Y + 1) * M * 0.5f, Z);
				const FVector Ca = PlanPoint23(B, P, (Dr.Ta.X + 0.5f) * M, (Dr.Ta.Y + 0.5f) * M, Z), Cb = PlanPoint23(B, P, (Dr.Tb.X + 0.5f) * M, (Dr.Tb.Y + 0.5f) * M, Z);
				const FVector In = (Ca - Cb).GetSafeNormal2D();
				int32 Town = -1; FVector Tl = FVector::ZeroVector;
				if (K == 0)
					if (const int32* Di = DoorEdges.Find(EdgeKey(PlanTile23(B, P, Dr.Ta.X, Dr.Ta.Y), PlanTile23(B, P, Dr.Tb.X, Dr.Tb.Y))); Di && Doors.IsValidIndex(*Di))
					{
						Town = *Di;
						if (Doors[*Di].Parts.Num() > 0 && Doors[*Di].Parts[0]) Tl = Doors[*Di].Parts[0]->Bounds.Origin;
					}
				Out.Add(FString::Printf(TEXT("hroom25|%d|%d|%d|%s|%s|%.0f|%.0f|%.0f|%.3f|%.3f|%d|%.0f|%.0f|%.0f"), Kv.Key, K, Dr.Ra, *Rm.Name, RDPlanRoleName23(Rm.Role), Mid.X, Mid.Y, Mid.Z,
					In.X, In.Y, Town, Tl.X, Tl.Y, Tl.Z));
			}
		}
	}
}

TArray<FString> ARDDungeonGenerator::GetHotel25() const
{
	TArray<FString> Out;
	const ARDSection* S = GetSection(FIntPoint::ZeroValue);
	if (!S) return Out;
	Out.Append(S->Lines25g);
	Out.Add(FString::Printf(TEXT("switches25|%d|%d|%d|%d|%d|%d"), RDHotelSleep25On() ? 1 : 0, RDSpiral25On() ? 1 : 0, RDHotelDoors25On() ? 1 : 0, RDRoofHousing25On() ? 1 : 0,
		RDKioskSigns25On() ? 1 : 0, RDStopSign25On() ? 1 : 0));
	// (the cores: whether a spiral)
	for (const TPair<int32, ARDSection::FCore20>& Kv : S->Cores20)
		Out.Add(FString::Printf(TEXT("core25|%d|%s|%d|%d"), Kv.Key, S->TownBlds.IsValidIndex(Kv.Key) ? *RDTownKindName(S->TownBlds[Kv.Key].Kind) : TEXT("-"), Kv.Value.bSpiral25 ? 1 : 0,
			S->TownBlds.IsValidIndex(Kv.Key) ? S->TownBlds[Kv.Key].Storeys : 0));
	// (every leaf: where it is now (the leaf's box as drawn), the doorway's middle, the way in)
	for (int32 I = 0; I < S->Doors25g.Num(); ++I)
	{
		const ARDSection::FDoor25g& D = S->Doors25g[I];
		const USceneComponent* Pv = D.Pivot.Get();
		const UStaticMeshComponent* L = D.Leaf.Get();
		const FVector Mid = Pv ? Pv->GetComponentLocation() - FVector(0.f, 0.f, 1.f) + D.Along * (D.W * 0.5f) : FVector::ZeroVector;
		const FBoxSphereBounds Lb = L ? L->Bounds : FBoxSphereBounds(ForceInit);
		Out.Add(FString::Printf(TEXT("door25g|%d|%d|%d|%d|%s|%.0f|%.0f|%.0f|%.3f|%.3f|%.3f|%.3f|%.0f|%.0f|%.2f|%.0f|%.0f|%.0f|%.0f|%.0f|%d"), I, D.Bld, D.K, D.Kind, *D.Label, Mid.X, Mid.Y, Mid.Z,
			D.Along.X, D.Along.Y, D.In.X, D.In.Y, D.W, D.H, D.Alpha, Lb.Origin.X, Lb.Origin.Y, Lb.Origin.Z, Lb.BoxExtent.X, Lb.BoxExtent.Y, L && L->IsVisible() ? 1 : 0));
	}
	// (each guest room's number: its text component's place and text)
	for (const ARDSection::FNumber25& Nb : S->Numbers25g)
	{
		const UTextRenderComponent* T = Nb.Text.Get();
		const FVector P = T ? T->GetComponentLocation() : FVector::ZeroVector;
		const FVector F = T ? T->GetForwardVector() : FVector::ZeroVector;
		Out.Add(FString::Printf(TEXT("num25|%d|%d|%d|%s|%.0f|%.0f|%.0f|%.3f|%.3f|%s"), Nb.Bld, Nb.K, Nb.Room, *Nb.Label, P.X, P.Y, P.Z, F.X, F.Y, T ? *T->Text.ToString() : TEXT("-")));
	}
	S->HotelLines25(Out);
	// (the hotel's people and every sleeper in a hotel: where they are and lie, whether the room under them is the open room (0: the lobby on the
	// ground floor), asleep, in bed, hidden, fading)
	for (int32 I = 0; I < TownPeople.Num(); ++I)
	{
		const ARDTownsfolk* T = TownPeople[I];
		if (!IsValid(T)) continue;
		const FVector L = T->GetActorLocation(), Bd = T->GetBedAt();
		int32 K = -1, Hb = -1, Kb = -1, Hb2 = -1;
		const int32 RoomL = S->HotelRoomAt25(FVector(L.X, L.Y, L.Z - 92.f), &K, &Hb);
		const int32 RoomB = T->HasBed() ? S->HotelRoomAt25(Bd, &Kb, &Hb2) : -1;
		const bool bHotelPerson = S->TownBlds.IsValidIndex(T->GetHomeBuilding()) && S->TownBlds[T->GetHomeBuilding()].Kind == TK_Tavern;
		if (Hb < 0 && Hb2 < 0 && !bHotelPerson && T->NightBld23 < 0 && !T->bFade25) continue;
		Out.Add(FString::Printf(TEXT("folk25g|%d|%s|%s|%d|%d|%d|%d|%d|%d|%d|%d|%.0f|%.0f|%.0f|%d|%d|%d|%d|%d|%d|%d|%.0f|%.0f|%.0f|%d|%d"), I, *T->GetRoleName(), *T->Title.Replace(TEXT("|"), TEXT("/")),
			T->GetHomeBuilding(), T->NightBld23, T->Stall17, T->IsSleeping() ? 1 : 0, T->IsInBed() ? 1 : 0, T->IsHidden() ? 1 : 0, T->bFade25 ? 1 : 0, T->Fade25State,
			L.X, L.Y, L.Z, Hb, K, RoomL, T->HasBed() ? 1 : 0, Hb2, Kb, RoomB, Bd.X, Bd.Y, Bd.Z, T->bNightKeeper23 ? 1 : 0, T->bAway23 ? 1 : 0));
	}
	// (the beds and bedrolls in a hotel: made in play or not, taken, the room under them)
	for (int32 Bi = 0; Bi < S->TownBeds.Num(); ++Bi)
	{
		const ARDSection::FTownBed& Bd = S->TownBeds[Bi];
		int32 K = -1, Hb = -1;
		const int32 Room = S->HotelRoomAt25(Bd.At, &K, &Hb);
		const bool bOf = S->TownBlds.IsValidIndex(Bd.Bld) && S->TownBlds[Bd.Bld].Kind == TK_Tavern;
		if (Hb < 0 && !bOf) continue;
		Out.Add(FString::Printf(TEXT("hbed25|%d|%d|%d|%d|%d|%d|%d|%.0f|%.0f|%.0f"), Bi, Bd.Bld, Bd.bMade ? 1 : 0, Bd.Taken, Hb, K, Room, Bd.At.X, Bd.At.Y, Bd.At.Z));
	}
	return Out;
}
