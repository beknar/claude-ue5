// The user's of 2026-11-30: Closed Structures' buildings empty shells, their insides somewhere else.
//   "in closed mode, i will need every single building, when they are built to be entirely empty. they are just shells. nothing is to be
//   inside. also, when the player enters the building, the insides are to be built someplace else entirely, outside of the continent, so
//   that nothing can be seen of the outside, and there is nothing outside. the player teleports to that place, when entering the building."
//   - Every closed building of a town (one she can enter, and the burned and boarded houses: the user's choice; not the castle, the cities'
//     halls or Heaven's skyscrapers, the dungeons' and the tower's ways in) is built as before, every draw in its place, and once the town is
//     built everything inside its walls is lifted 20 km straight up (ARDSection::Far30Up): its containers, inner doors, lights, fires, food,
//     beds, stations, its floor's and storeys' collision, anything of the town's own pieces standing inside, and the places the game keeps
//     for them. Its furnishing is recorded, never drawn in the town (as since 2026-11-26). In the town only its shell stands: its walls,
//     windows, door and roof. Up there, over the clouds, there is nothing round it.
//   - Its people (keepers, residents, sleepers: the user's choice) stand up there while they are within its walls, down in the town outside
//     them: a step through its door takes them up or down (ARDTownsfolk::Tick).
//   - She is put up there as she comes in (F at its door: just inside the door; walking in at a door left open: where she stands) and down
//     where she stands as she leaves (F at the door from inside: outside it; out through the door; onto Heaven's roofs, which are the
//     town's). The level laid up there (RDBuilding17.cpp) holds its furnishing, its floor and storeys drawn, its shell's copy solid (the camera
//     sees through it as through the town's, RDList19c.cpp), every window boarded inside, glass too (the user's choice), a hidden box in each
//     window, and a copy of its door that follows the town's door. She is isolated there: nothing outside it is drawn for her.
//   - The same place on the map: the minimap, the maps, the town's loading, the lit rule, the people's paths and every rule by the building's
//     rectangle go on as they did.
//   rd.Far30 0: the insides in place, as 2026-11-29's isolation (read when a town is built).
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDTown.h"
#include "RD/RDCombat.h"
#include "RD/RDWild.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "ProceduralMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "NiagaraComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList30, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDFar30(TEXT("rd.Far30"), 1, TEXT("Closed Structures: every building an empty shell, its inside 20 km up, she teleported to it (1), or its inside in place (0); read when a town is built"));
}

bool ARDDungeonGenerator::Far30On() { return CVarRDFar30.GetValueOnGameThread() != 0; }

// ================================================================================================ which buildings, where
bool ARDSection::Enterable17(int32 BI) const
{
	return HasRecord17(BI) && Generator && Generator->IsEnterable17(this, BI);
}

bool ARDSection::Empties30(int32 BI) const
{
	if (!BldFar30 || !TownBlds.IsValidIndex(BI) || BI == CastleBld) return false;
	const FTownBld& B = TownBlds[BI];
	if (B.Rooms.Num() == 0) return false;
	switch (B.Kind)
	{
	case TK_Castle: case TK_Cathedral: case TK_Foundry: case TK_SluiceHouse: case TK_Spire: case TK_Research: case TK_SkyTower: return false;
	default: return true;
	}
}

int32 ARDSection::Far30BldAt(const FVector& P, float Inset) const
{
	if (!BldFar30 || !Generator) return -1;
	// (the building by its rooms, as the town finds it (TownBuildingAt); the map from rooms is the quick way, the town's own the sure one: f30f's
	// child Pip stood in its home's shell, which the map did not name)
	const int32 RI = RoomAt(P);
	if (RI < 0) return -1;
	const int32* Bq = Far30RoomBld.Find(RI);
	const int32 Bi = Bq ? *Bq : TownBuildingAt(P);
	if (!TownBlds.IsValidIndex(Bi) || !Empties30(Bi)) return -1;
	const int32* Bp = &Bi;
	const FTownBld& B = TownBlds[*Bp];
	const FVector A = LocalToWorld(B.Min), C = LocalToWorld(B.Max - FIntPoint(1, 1));
	const double H = Generator->TileSize * 0.5 - Inset;
	return P.X > FMath::Min(A.X, C.X) - H && P.X < FMath::Max(A.X, C.X) + H && P.Y > FMath::Min(A.Y, C.Y) - H && P.Y < FMath::Max(A.Y, C.Y) + H ? *Bp : -1;
}

double ARDSection::Far30RoofZ(int32 BI) const
{
	return GetActorLocation().Z + 2.0 + (TownBlds.IsValidIndex(BI) ? TownBlds[BI].Storeys : 2) * 300.0;
}

USceneComponent* ARDSection::Far30DoorPivot(int32 D) const { return Doors.IsValidIndex(D) ? Doors[D].Pivot : nullptr; }

UStaticMeshComponent* ARDSection::Far30DoorLeaf(int32 D) const { return Doors.IsValidIndex(D) && Doors[D].Parts.Num() > 0 ? Doors[D].Parts[0] : nullptr; }

int32 ARDSection::Far30MoversIn(TFunctionRef<bool(const FVector&)> In, int32 SkipDoor) const
{
	int32 Nm = 0;
	for (int32 I = 0; I < Doors.Num(); ++I) if (I != SkipDoor && In(Doors[I].Center)) ++Nm;
	for (const FMover& M : Containers) if (In(M.Center)) ++Nm;
	return Nm;
}

// ================================================================================================ the town built: its buildings emptied
void ARDSection::LiftInteriors30()
{
	if (!BldFar30 || !Generator || !Generator->bTown) return;
	// (again after the people are laid (their beds made then): what is up there already is left; every test asks "under half the lift")
	Far30RoomBld.Reset(); Far30Blds = 0;
	for (int32 BI = 0; BI < TownBlds.Num(); ++BI)
		if (Empties30(BI)) { ++Far30Blds; for (const int32 RI : TownBlds[BI].Rooms) Far30RoomBld.Add(RI, BI); }
	const double Up = Far30Up, Half = GetActorLocation().Z + Up * 0.5;
	const FVector UpV(0.0, 0.0, Up);
	// (inside: 20 cm in from its walls' line (a wall's piece, a pillar, a window's box stand on the line; its torch's flame 30 cm in), under its
	// roof's line, not up there already)
	auto Inside = [&](const FVector& P) -> int32
	{
		if (P.Z > Half) return -1;
		const int32 BI = Far30BldAt(P, 20.f);
		return BI >= 0 && P.Z < Far30RoofZ(BI) - 20.0 ? BI : -1;
	};
	// (a light or effect stands up to the room's height (the fill light at RoomHeight - 120, over a single storey's roof line: PR #163's
	// review); the town's pieces keep the roof line (its roof's pieces stand on it))
	const double RoomTop = GetActorLocation().Z + (Generator ? Generator->RoomHeight : 600.0);
	auto InsideC = [&](const FVector& P) -> int32
	{
		if (P.Z > Half) return -1;
		const int32 BI = Far30BldAt(P, 20.f);
		return BI >= 0 && P.Z < FMath::Max(Far30RoofZ(BI), RoomTop) - 20.0 ? BI : -1;
	};
	// (the buildings' own doors stay in their walls)
	TSet<int32> Outer;
	for (const FTownBld& B : TownBlds)
		if (Doors.IsValidIndex(B.Door)) { Outer.Add(B.Door); if (Doors.IsValidIndex(Doors[B.Door].Partner)) Outer.Add(Doors[B.Door].Partner); }
	TSet<const USceneComponent*> Keep;
	for (const int32 D : Outer) if (Doors[D].Pivot) Keep.Add(Doors[D].Pivot);
	int32 Nc = 0, Ni = 0, Nd = 0, Nf = 0;
	// ---- its things: every component on the section's root standing inside (what hangs on one goes with it)
	TInlineComponentArray<USceneComponent*> Cs(this);
	for (USceneComponent* C : Cs)
	{
		if (!C || C == RootComponent || C->GetAttachParent() != RootComponent || Keep.Contains(C) || C->IsA<UInstancedStaticMeshComponent>()) continue;
		if (const UPrimitiveComponent* Pc = Cast<UPrimitiveComponent>(C); Pc && Pc->Bounds.SphereRadius > 2500.f) continue;          // (the town's ground, walk and floor)
		const FVector L = C->GetComponentLocation();
		if (InsideC(L) < 0) continue;
		if (C->Mobility == EComponentMobility::Static) C->SetMobility(EComponentMobility::Movable);
		C->SetWorldLocation(L + UpV, false, nullptr, ETeleportType::TeleportPhysics);
		++Nc;
	}
	// ---- the town's own pieces standing inside (its floor's and storeys' hidden collision is laid up there already, AddPiece)
	TInlineComponentArray<UInstancedStaticMeshComponent*> Is(this);
	for (UInstancedStaticMeshComponent* H : Is)
	{
		if (!H) continue;
		TArray<int32> Ix;
		for (int32 I = 0; I < H->GetInstanceCount(); ++I) { FTransform T; if (H->GetInstanceTransform(I, T, true) && Inside(T.GetLocation()) >= 0) Ix.Add(I); }
		if (Ix.Num() == 0) continue;
		for (const int32 I : Ix) { FTransform T; H->GetInstanceTransform(I, T, true); T.AddToTranslation(UpV); H->UpdateInstanceTransform(I, T, true, false, true); }
		H->MarkRenderStateDirty();
		Ni += Ix.Num();
	}
	// ---- the places the game keeps for them
	auto LiftV = [&](FVector& V) { if (Inside(V) >= 0) { V += UpV; ++Nd; } };
	for (FTownBed& B : TownBeds) LiftV(B.At);
	for (FVector& V : TownOvens) LiftV(V);
	for (FVector& V : ForgePoints) LiftV(V);
	for (FVector& V : AlchemistPoints) LiftV(V);
	for (FVector& V : LibrarianPoints) LiftV(V);
	for (FVector& V : AnvilPoints) LiftV(V);
	for (FRDFirePoint& F : FirePoints) LiftV(F.At);
	for (FTownFood& F : TownFoods) LiftV(F.At);
	for (FVector4& Sp : TownSpits) { const FVector P(Sp.X, Sp.Y, Sp.Z); if (Inside(P) >= 0) { Sp.Z += Up; ++Nd; } }
	for (FTownSpot& Sp : TownSpots) LiftV(Sp.At);
	for (FTownWork& W : TownWorks) LiftV(W.At);
	for (FTownPost& P : TownPosts) LiftV(P.At);
	for (FTownDummy& D : TownDummies) LiftV(D.At);
	for (int32 I = 0; I < Doors.Num(); ++I) if (!Outer.Contains(I)) LiftV(Doors[I].Center);
	for (FMover& M : Containers) LiftV(M.Center);
	for (FLift20& L : Lifts20)
		if (L.Floors.Num() > 0 && L.Floors[0] < Half && Inside(FVector(L.Shaft.X, L.Shaft.Y, L.Floors[0] + 50.f)) >= 0) { for (float& F : L.Floors) F += (float)Up; L.Z += (float)Up; ++Nd; }
	// ---- a floor under each up there (the floor's own pieces stand edge to edge: one box under them all)
	for (int32 BI = 0; BI < TownBlds.Num(); ++BI)
	{
		if (!Empties30(BI)) continue;
		const FName Nm(*FString::Printf(TEXT("RDFar30Floor_%d"), BI));
		if (FindObjectFast<UBoxComponent>(this, Nm)) continue;
		const FTownBld& B = TownBlds[BI];
		const FVector A = LocalToWorld(B.Min), C = LocalToWorld(B.Max - FIntPoint(1, 1));
		UBoxComponent* F = NewObject<UBoxComponent>(this, Nm);
		F->SetupAttachment(RootComponent);
		F->SetBoxExtent(FVector(FMath::Abs(C.X - A.X) * 0.5 + Generator->TileSize * 0.5, FMath::Abs(C.Y - A.Y) * 0.5 + Generator->TileSize * 0.5, 40.0));
		F->SetCollisionProfileName(TEXT("BlockAll"));
		F->SetHiddenInGame(true);
		F->SetCanEverAffectNavigation(false);
		F->RegisterComponent();
		F->SetWorldLocation(FVector((A.X + C.X) * 0.5, (A.Y + C.Y) * 0.5, GetActorLocation().Z + Up + 1.0 - 40.0));
		AddInstanceComponent(F);
		++Nf;
	}
	Far30Comps += Nc; Far30Inst += Ni; Far30Data += Nd; Far30Floors += Nf;
	UE_LOG(LogRDList30, Log, TEXT("RDFAR30 %d buildings emptied: %d things, %d pieces, %d places lifted, %d floors laid"), Far30Blds, Nc, Ni, Nd, Nf);
}

// ================================================================================================ its people
int32 ARDTownsfolk::Far30Check(ARDSection* S)
{
	// (by the town's own section, whatever this one holds)
	if (!S || !S->BldFar30) return 0;
	if (Section != S) UE_LOG(LogTemp, Warning, TEXT("RDFAR30 %s holds another section than the town's"), *Title);
	const double Up = ARDSection::Far30Up;
	const FVector L = GetActorLocation();
	const bool bUp = S->IsUp30(L);
	const bool bIn = S->Far30BldAt(bUp ? L - FVector(0.0, 0.0, Up) : L, 20.f) >= 0;
	if (bIn && !bUp)
	{
		if (bHasBed && !S->IsUp30(BedAt) && S->Far30BldAt(BedAt, 20.f) >= 0) BedAt.Z += Up;
		if (!S->IsUp30(PreBed) && S->Far30BldAt(PreBed, 20.f) >= 0) PreBed.Z += Up;
		SetActorLocation(L + FVector(0.0, 0.0, Up));
		return 1;
	}
	if (!bIn && bUp) { SetActorLocation(L - FVector(0.0, 0.0, Up)); return -1; }
	return 0;
}

// ================================================================================================ she, in and out
void ARDDungeonGenerator::TickFar30(ARDSection* S, APawn* Her)
{
	if (!S || !Her) return;
	const double Up = ARDSection::Far30Up;
	// (once a second every townsperson checked against the buildings' walls, whatever placed it (the townsperson's own tick lifts it as it
	// steps; f30e's night found two children in bed on the ground inside their home's shell))
	Far30PeopleT -= GetWorld()->GetDeltaSeconds();
	if (Far30PeopleT <= 0.f)
	{
		Far30PeopleT = 1.f;
		for (ARDTownsfolk* T : TownPeople)
			if (IsValid(T))
				if (const int32 Mv = T->Far30Check(S); Mv != 0)
				{
					++Far30PeopleFixed;
					UE_LOG(LogRDList30, Log, TEXT("RDFAR30 %s (%s) put %s: in bed %d, asleep %d"), *T->Title, *T->GetRoleName(), Mv > 0 ? TEXT("up") : TEXT("down"), T->IsInBed() ? 1 : 0, T->IsSleeping() ? 1 : 0);
				}
	}
	// (the door's copy up there follows the town's door: opened by a resident, it opens)
	if (USceneComponent* Cp = Far30DoorCopy.Get())
		if (const USceneComponent* Gd = Far30DoorOf.Get())
			Cp->SetWorldLocationAndRotation(Gd->GetComponentLocation() + FVector(0.0, 0.0, Up), Gd->GetComponentQuat());
	const FVector L = Her->GetActorLocation();
	const bool bUp = S->IsUp30(L);
	const FVector Lg = bUp ? L - FVector(0.0, 0.0, Up) : L;          // (where she stands in the town)
	// (in: 20 cm within its walls; out: 40 cm past them (PR #163's review: one line both ways loaded and let go its level at every step in
	// the doorway). Its roof (Heaven's) is the building's up there: nothing round it, as everywhere inside (the town's roof is open over the
	// stair and the lift, so being put down on it dropped her into the empty stairwell)
	const int32 Here = S->Far30BldAt(Lg, 20.f);
	auto Move = [&](double Dz) { Her->SetActorLocation(L + FVector(0.0, 0.0, Dz), false, nullptr, ETeleportType::TeleportPhysics); };
	if (PendingBuilding17 >= 0)
	{
		// (walked in, its level on its way: she waits on the ground; out again before it came, it is not wanted)
		if (bBuilding17Walked && S->Far30BldAt(Lg, -40.f) != PendingBuilding17) { UnloadBuilding17(); UE_LOG(LogRDList30, Log, TEXT("RDFAR30 out before its level came")); }
		return;
	}
	if (InBuilding17 >= 0)
	{
		if (S->Far30BldAt(Lg, -40.f) == InBuilding17) { if (!bUp) { Move(Up); ++Far30Ups; } return; }
		// (out: through its door, or onto its roof: down where she stands, its level let go)
		if (bUp) { Move(-Up); ++Far30Downs; }
		UE_LOG(LogRDList30, Log, TEXT("RDFAR30 out of %d where she stood"), InBuilding17);
		UnloadBuilding17();
		return;
	}
	if (Here >= 0 && S->Enterable17(Here) && !(PlayerCombat && PlayerCombat->IsDead()))
	{
		// (walked in at a door left open: its level asked for; she is put up there once it is laid round her (TickBuilding17); one up there
		// already (a load) stays)
		bBuilding17Walked = true;
		if (!EnterBuilding17(Here)) bBuilding17Walked = false;
		return;
	}
	// (up there with no building to be in (a load, a death, a town built again): down where she stands; not while she is in a wild one)
	if (bUp && InWild17 < 0 && PendingWild17 < 0) { Move(-Up); ++Far30Downs; UE_LOG(LogRDList30, Log, TEXT("RDFAR30 up with no building: down")); }
}

void ARDDungeonGenerator::LayFar30(ARDSection* S, int32 BI, AActor* A, USceneComponent* Root, double Up)
{
	Far30Colliders = 0; Far30DoorCopy = nullptr; Far30DoorOf = nullptr;
	if (!S || !A || !Root || !S->TownBlds.IsValidIndex(BI)) return;
	const FVector UpV(0.0, 0.0, Up);
	// (a hidden box over each window's piece, as the town's: nobody climbs out of a window into nothing)
	for (const ARDSection::FTownWin16& Wn : S->TownWindows16)
	{
		if (Wn.Bld != BI) continue;
		const FRDPiece* P = Piece(Wn.Piece);
		if (!P || !P->Mesh) continue;
		const FBox Bx = P->Mesh->GetBoundingBox();
		const FTransform W = P->Adjust * Wn.Xf;
		UBoxComponent* Bc = NewObject<UBoxComponent>(A);
		Bc->SetupAttachment(Root);
		Bc->SetBoxExtent(Bx.GetExtent() * W.GetScale3D().GetAbs());
		Bc->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Bc->SetCollisionResponseToAllChannels(ECR_Block);
		Bc->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		Bc->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
		Bc->SetHiddenInGame(true);
		Bc->SetWorldTransform(FTransform(W.GetRotation(), W.TransformPosition(Bx.GetCenter()) + UpV));
		Bc->RegisterComponent();
		A->AddInstanceComponent(Bc);
		++Far30Colliders;
	}
	// (its door: a copy of the town's leaf, solid, turned as the town's is each tick (TickFar30))
	const ARDSection::FTownBld& B = S->TownBlds[BI];
	USceneComponent* GPv = S->Far30DoorPivot(B.Door);
	UStaticMeshComponent* GLf = S->Far30DoorLeaf(B.Door);
	if (!GPv || !GLf || !GLf->GetStaticMesh()) return;
	USceneComponent* Pv = NewObject<USceneComponent>(A);
	Pv->SetMobility(EComponentMobility::Movable);
	Pv->SetupAttachment(Root);
	Pv->RegisterComponent();
	Pv->SetWorldLocationAndRotation(GPv->GetComponentLocation() + UpV, GPv->GetComponentQuat());
	A->AddInstanceComponent(Pv);
	UStaticMeshComponent* Lf = NewObject<UStaticMeshComponent>(A);
	Lf->SetMobility(EComponentMobility::Movable);
	Lf->SetStaticMesh(GLf->GetStaticMesh());
	for (int32 Sl = 0; Sl < GLf->GetNumMaterials(); ++Sl) Lf->SetMaterial(Sl, GLf->GetMaterial(Sl));
	Lf->SetupAttachment(Pv);
	Lf->SetRelativeTransform(GLf->GetRelativeTransform());
	Lf->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Lf->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Lf->RegisterComponent();
	A->AddInstanceComponent(Lf);
	Far30DoorCopy = Pv; Far30DoorOf = GPv;
}

// ================================================================================================ the tests
FString ARDDungeonGenerator::GetFar30() const
{
	const ARDSection* S = GetSection(FIntPoint::ZeroValue);
	const APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0);
	const bool bUp = S && Her && S->IsUp30(Her->GetActorLocation());
	return FString::Printf(TEXT("%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d"), S && S->BldFar30 ? 1 : 0, bUp ? 1 : 0, InBuilding17, S ? S->Far30Comps : 0, S ? S->Far30Inst : 0,
		S ? S->Far30Data : 0, S ? S->Far30Floors : 0, S ? S->Far30Blds : 0, Far30Ups, Far30Downs, Far30Colliders, Far30DoorCopy.IsValid() ? 1 : 0);
}

FString ARDDungeonGenerator::GetTownInside30(int32 BI) const
{
	// (what stands within a building's walls in the town, 20 cm in from them and under its roof's line, not up there: its own outer door
	// (in its wall) and the town's ground, walk and floor left out)
	const ARDSection* S = GetSection(FIntPoint::ZeroValue);
	if (!S || !S->TownBlds.IsValidIndex(BI)) return FString(TEXT("-1|-1|-1|-1|-1|-1"));
	const ARDSection::FTownBld& B = S->TownBlds[BI];
	const FVector A = S->LocalToWorld(B.Min), C = S->LocalToWorld(B.Max - FIntPoint(1, 1));
	const double H = TileSize * 0.5 - 20.0, Z0 = S->GetActorLocation().Z, Top = Z0 + 2.0 + B.Storeys * 300.0 - 20.0;
	auto In = [&](const FVector& P) { return P.X > FMath::Min(A.X, C.X) - H && P.X < FMath::Max(A.X, C.X) + H && P.Y > FMath::Min(A.Y, C.Y) - H && P.Y < FMath::Max(A.Y, C.Y) + H && P.Z < Top && P.Z > Z0 - 500.0; };
	const USceneComponent* DoorPv = S->Far30DoorPivot(B.Door);
	int32 Nc = 0, Nl = 0, Ne = 0, Nm = 0, Ni = 0, Np = 0;
	TInlineComponentArray<USceneComponent*> Cs(S);
	for (const USceneComponent* Cp : Cs)
	{
		if (!Cp || Cp == S->GetRootComponent() || Cp->IsA<UInstancedStaticMeshComponent>() || Cp == DoorPv) continue;
		if (DoorPv && Cp->IsAttachedTo(DoorPv)) continue;
		if (const UPrimitiveComponent* Pc = Cast<UPrimitiveComponent>(Cp); Pc && Pc->Bounds.SphereRadius > 2500.f) continue;
		if (!In(Cp->GetComponentLocation())) continue;
		++Nc;
		if (Cp->IsA<UPointLightComponent>()) ++Nl;
		if (Cp->IsA<UNiagaraComponent>()) ++Ne;
	}
	Nm = S->Far30MoversIn(In, B.Door);
	TInlineComponentArray<UInstancedStaticMeshComponent*> Is(S);
	for (const UInstancedStaticMeshComponent* Hm : Is)
		for (int32 I = 0; Hm && I < Hm->GetInstanceCount(); ++I) { FTransform T; if (Hm->GetInstanceTransform(I, T, true) && In(T.GetLocation())) ++Ni; }
	for (const ARDTownsfolk* T : TownPeople) if (IsValid(T) && In(T->GetActorLocation())) ++Np;
	return FString::Printf(TEXT("%d|%d|%d|%d|%d|%d"), Nc, Nl, Ne, Nm, Ni, Np);
}

// ================================================================================================ the wilds' buildings (the same, for a wild house or farm building)
int32 ARDTownsfolk::Lift30(double Up, TFunctionRef<bool(const FVector&)> In)
{
	// (its place inside, its bed, and where it stands while indoors or in bed: those within the building's walls at the ground's height)
	const double Half = Up * 0.5;
	int32 Nl = 0;
	if (WildIn.Z < Half && In(WildIn)) { WildIn.Z += Up; ++Nl; }
	if (bHasBed && BedAt.Z < Half && In(BedAt)) { BedAt.Z += Up; ++Nl; }
	if (bInBed && PreBed.Z < Half && In(PreBed)) { PreBed.Z += Up; ++Nl; }
	const FVector L = GetActorLocation();
	if ((bWildIndoors || bInBed) && L.Z < Half && In(L)) { SetActorLocation(L + FVector(0.0, 0.0, Up)); ++Nl; }
	return Nl;
}

void ARDDungeonGenerator::LiftWild30(int32 Ri)
{
	if (!WildBlds17.IsValidIndex(Ri)) return;
	FWildBld17& B = WildBlds17[Ri];
	ARDWildChunk* C = B.C.Get();
	if (!C || !B.bClosed || !B.bFar30 || !C->Ground) return;
	const double Up = ARDSection::Far30Up, Half = Up * 0.5;
	const FVector UpV(0.0, 0.0, Up);
	// (inside: 20 cm in from its walls, turned with it; from just under its floor to 2.5 m over it (its roof and gables stay); not up there)
	auto In = [&](const FVector& P) { return P.Z < Half && WildInsideXY19(Ri, P, -20.f) && P.Z > B.Floor - 150.f && P.Z < B.Floor + 250.f; };
	// (its walls stay: a village house's own mesh, the doors in them)
	TSet<const USceneComponent*> Keep;
	if (const UStaticMeshComponent* Hs = B.House30.Get()) Keep.Add(Hs);
	for (const ARDWildChunk::FDoor& D : C->Doors) if (!D.bBox && D.Pivot.IsValid() && WildInsideXY19(Ri, D.At, 80.f)) Keep.Add(D.Pivot.Get());
	int32 Nl = 0;
	TInlineComponentArray<USceneComponent*> Cs(C);
	for (USceneComponent* Cp : Cs)
	{
		if (!Cp || Cp == C->GetRootComponent() || Cp == C->Ground || Keep.Contains(Cp) || Cp->IsA<UInstancedStaticMeshComponent>()) continue;
		const USceneComponent* Par = Cp->GetAttachParent();
		if (Par != C->Ground && Par != C->GetRootComponent()) continue;
		if (const UPrimitiveComponent* Pc = Cast<UPrimitiveComponent>(Cp); Pc && Pc->Bounds.SphereRadius > 1500.f) continue;
		const FVector L = Cp->GetComponentLocation();
		if (!In(L)) continue;
		if (Cp->Mobility == EComponentMobility::Static) Cp->SetMobility(EComponentMobility::Movable);
		Cp->SetWorldLocation(L + UpV, false, nullptr, ETeleportType::TeleportPhysics);
		++Nl;
	}
	// (the chunk's and its farm's pieces standing inside: its floor, the oven and fireplace a farm building keeps in its farm's batches)
	TSet<const UInstancedStaticMeshComponent*> Plants;
	for (const TObjectPtr<UHierarchicalInstancedStaticMeshComponent>& F : C->Foliage) Plants.Add(F.Get());
	for (const TObjectPtr<UHierarchicalInstancedStaticMeshComponent>& F : C->NearFoliage) Plants.Add(F.Get());
	TInlineComponentArray<UInstancedStaticMeshComponent*> Is(C);
	for (UInstancedStaticMeshComponent* H : Is)
	{
		if (!H || Plants.Contains(H)) continue;
		TArray<int32> Ix;
		for (int32 I = 0; I < H->GetInstanceCount(); ++I) { FTransform T; if (H->GetInstanceTransform(I, T, true) && In(T.GetLocation())) Ix.Add(I); }
		for (const int32 I : Ix) { FTransform T; H->GetInstanceTransform(I, T, true); T.AddToTranslation(UpV); H->UpdateInstanceTransform(I, T, true, false, true); }
		if (Ix.Num() > 0) { H->MarkRenderStateDirty(); Nl += Ix.Num(); }
	}
	// (the places kept for them: its containers, hearths, beds and way in, stations; its people's places)
	for (ARDWildChunk::FDoor& D : C->Doors) if (D.bBox && In(D.At)) { D.At += UpV; ++Nl; }
	for (FVector& P : C->HearthPoints15) if (In(P)) { P += UpV; ++Nl; }
	for (ARDWildChunk::FHouse& Hs : C->Houses)
	{
		if (In(Hs.DoorIn15)) { Hs.DoorIn15 += UpV; ++Nl; }
		for (FTransform& T : Hs.Beds15) if (In(T.GetLocation())) { T.AddToTranslation(UpV); ++Nl; }
	}
	for (ARDWildChunk::FStation14& St : C->Stations14) if (In(St.At)) { St.At += UpV; ++Nl; }
	for (ARDTownsfolk* T : WildPeople14()) if (IsValid(T)) Nl += T->Lift30(Up, In);
	B.Lifted30 += Nl;
	UE_LOG(LogRDList30, Log, TEXT("RDFAR30 the wilds' %s %d (pass %d): %d lifted"), *B.Kind, Ri, B.Lift30Pass + 1, Nl);
}

void ARDDungeonGenerator::LayWild30(int32 Ri, AActor* A, USceneComponent* Root, double Up)
{
	// (a village house's own mesh copied up there, solid: its walls and roof; the doors in its walls copied, each following its leaf)
	WildDoorCopies30.Reset();
	if (!WildBlds17.IsValidIndex(Ri) || !A || !Root) return;
	FWildBld17& B = WildBlds17[Ri];
	const FVector UpV(0.0, 0.0, Up);
	if (const UStaticMeshComponent* Hs = B.House30.Get(); Hs && Hs->GetStaticMesh())
	{
		UStaticMeshComponent* Cp = NewObject<UStaticMeshComponent>(A);
		Cp->SetStaticMesh(Hs->GetStaticMesh());
		for (int32 Sl = 0; Sl < Hs->GetNumMaterials(); ++Sl) Cp->SetMaterial(Sl, Hs->GetMaterial(Sl));
		Cp->SetupAttachment(Root);
		Cp->SetCollisionProfileName(Hs->GetCollisionProfileName());
		Cp->ComponentTags.Add(TEXT("RDHouse30"));
		Cp->RegisterComponent();
		Cp->SetWorldTransform(Hs->GetComponentTransform() * FTransform(UpV));
		A->AddInstanceComponent(Cp);
	}
	const ARDWildChunk* C = B.C.Get();
	if (!C) return;
	for (const ARDWildChunk::FDoor& D : C->Doors)
	{
		USceneComponent* G = D.Pivot.Get();
		if (D.bBox || !G || !WildInsideXY19(Ri, D.At, 80.f)) continue;
		USceneComponent* Pv = NewObject<USceneComponent>(A);
		Pv->SetupAttachment(Root);
		Pv->RegisterComponent();
		Pv->SetWorldLocationAndRotation(G->GetComponentLocation() + UpV, G->GetComponentQuat());
		A->AddInstanceComponent(Pv);
		for (USceneComponent* Ch : G->GetAttachChildren())
		{
			const UStaticMeshComponent* Sm = Cast<UStaticMeshComponent>(Ch);
			if (!Sm || !Sm->GetStaticMesh()) continue;
			UStaticMeshComponent* Lf = NewObject<UStaticMeshComponent>(A);
			Lf->SetStaticMesh(Sm->GetStaticMesh());
			for (int32 Sl = 0; Sl < Sm->GetNumMaterials(); ++Sl) Lf->SetMaterial(Sl, Sm->GetMaterial(Sl));
			Lf->SetupAttachment(Pv);
			Lf->SetRelativeTransform(Sm->GetRelativeTransform());
			Lf->SetCollisionProfileName(TEXT("BlockAllDynamic"));
			Lf->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
			Lf->ComponentTags.Add(TEXT("RDWall29"));          // (the list of 2026-12-17, PR 4: a shut door stops a lock's sound up there too, RDList29c.cpp)
			Lf->RegisterComponent();
			A->AddInstanceComponent(Lf);
		}
		WildDoorCopies30.Add(TPair<TWeakObjectPtr<USceneComponent>, TWeakObjectPtr<USceneComponent>>(Pv, G));
	}
}

FString ARDDungeonGenerator::GetWildFar30(int32 Ri) const
{
	const APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0);
	const bool bUp = Her && Her->GetActorLocation().Z > ARDSection::Far30Up * 0.5;
	if (!WildBlds17.IsValidIndex(Ri)) return FString::Printf(TEXT("0|0|0|%d|%d|%d|%d|%d"), bUp ? 1 : 0, InWild17, Wild30Ups, Wild30Downs, WildDoorCopies30.Num());
	const FWildBld17& B = WildBlds17[Ri];
	return FString::Printf(TEXT("%d|%d|%d|%d|%d|%d|%d|%d"), B.bFar30 ? 1 : 0, B.Lifted30, B.Lift30Pass, bUp ? 1 : 0, InWild17, Wild30Ups, Wild30Downs, WildDoorCopies30.Num());
}

FString ARDDungeonGenerator::GetWildInside30(int32 Ri) const
{
	// (what stands within its walls at the ground's height (20 cm in, from under its floor to 2.5 m over it): its own doors and a village
	// house's own mesh left out)
	if (!WildBlds17.IsValidIndex(Ri)) return FString(TEXT("-1|-1|-1|-1|-1|-1"));
	const FWildBld17& B = WildBlds17[Ri];
	const ARDWildChunk* C = B.C.Get();
	if (!C) return FString(TEXT("-1|-1|-1|-1|-1|-1"));
	auto In = [&](const FVector& P) { return WildInsideXY19(Ri, P, -20.f) && P.Z > B.Floor - 150.f && P.Z < B.Floor + 250.f; };
	TSet<const USceneComponent*> Keep;
	if (const UStaticMeshComponent* Hs = B.House30.Get()) Keep.Add(Hs);
	for (const ARDWildChunk::FDoor& D : C->Doors) if (!D.bBox && D.Pivot.IsValid() && WildInsideXY19(Ri, D.At, 80.f)) Keep.Add(D.Pivot.Get());
	int32 Nc = 0, Nlt = 0, Ne = 0, Nb = 0, Ni = 0, Np = 0;
	TInlineComponentArray<USceneComponent*> Cs(C);
	for (const USceneComponent* Cp : Cs)
	{
		if (!Cp || Cp == C->GetRootComponent() || Cp == C->Ground || Keep.Contains(Cp) || Cp->IsA<UInstancedStaticMeshComponent>()) continue;
		bool bKept = false; for (const USceneComponent* K : Keep) if (K && Cp->IsAttachedTo(K)) bKept = true;
		if (bKept) continue;
		if (const UPrimitiveComponent* Pc = Cast<UPrimitiveComponent>(Cp); Pc && Pc->Bounds.SphereRadius > 1500.f) continue;
		if (!In(Cp->GetComponentLocation())) continue;
		++Nc;
		if (Cp->IsA<UPointLightComponent>()) ++Nlt;
		if (Cp->IsA<UNiagaraComponent>()) ++Ne;
	}
	for (const ARDWildChunk::FDoor& D : C->Doors) if (D.bBox && In(D.At)) ++Nb;
	TSet<const UInstancedStaticMeshComponent*> Plants;
	for (const TObjectPtr<UHierarchicalInstancedStaticMeshComponent>& F : C->Foliage) Plants.Add(F.Get());
	for (const TObjectPtr<UHierarchicalInstancedStaticMeshComponent>& F : C->NearFoliage) Plants.Add(F.Get());
	TInlineComponentArray<UInstancedStaticMeshComponent*> Is(C);
	for (const UInstancedStaticMeshComponent* H : Is)
		for (int32 I = 0; H && !Plants.Contains(H) && I < H->GetInstanceCount(); ++I) { FTransform T; if (H->GetInstanceTransform(I, T, true) && In(T.GetLocation())) ++Ni; }
	for (const ARDTownsfolk* T : WildPeople14()) if (IsValid(T) && In(T->GetActorLocation())) ++Np;
	return FString::Printf(TEXT("%d|%d|%d|%d|%d|%d"), Nc, Nlt, Ne, Nb, Ni, Np);
}