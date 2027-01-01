// The user's list of 2026-11-11 (docs/improvements11.txt), its fourth phase, the farmsteads:
//   - "not all the buildings at a farmhold have interiors nor can the doors be opened. example: Garrick's hold": every building
//     of a farmstead is raised from the town's kit (Town.<style>_<part>: floor, walls, a doorway with its door on its hinge, the
//     roof and gables) over a stone plinth, with its inside by its kind (WildKitBuilding); the open houses' doors on a side wall
//     open too (FitWildHouse, RDWild10.cpp);
//   - "all the farms use the exact same design. have at least 50 different designs for farms, and they should all have interiors.
//     they should have these types of buildings: the farmhouse, the barn, gardens, animals in pens with different configurations
//     for pens and the kinds of animals in them": the designs are data (919, SourceArt/wilderness/farm_designs.json, written by
//     blender_numpy/farm_designs.py): houses, barns, sheds, coops and granaries, gardens of the town's crops, pens of three shapes
//     (one, two side by side, round) and stalls in a barn, with the kinds of the town's farm animals; a farmstead takes one by its id;
//   - "farmholds should have some food in them to loot - none of the containers work": the chests, barrels, crates, wardrobes and
//     gardens open and give food (AddWildBox: a chunk door that is a container; FarmLoot by kind), kept looted in the game.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "RD/RDTown.h"
#include "RD/RDCombat.h"
#include "RD/RDSection.h"
#include "RD/RDGameInstance.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "ProceduralMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDWildFarm11, Log, All);

namespace
{
	// the farm's frame: a point u metres along its way and v across it (metres)
	FVector2D RDWF11At(const FRDWildPlace& P, float U, float V)
	{
		const float A = FMath::DegreesToRadians(P.Yaw);
		const FVector2D Fw(FMath::Cos(A), FMath::Sin(A)), Sd(-Fw.Y, Fw.X);
		return P.At + Fw * U + Sd * V;
	}
	UStaticMesh* RDWF11Cube()
	{
		static TWeakObjectPtr<UStaticMesh> Cube;
		if (!Cube.IsValid()) Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		return Cube.Get();
	}
	/** the key a farm's container n is kept looted under (above the kills' place x 16 + n and the points' negative keys); n is the
	 *  farm's own count of containers as they are made (PR #49's review: a building's index x 8 met the gardens' keys) */
	int64 RDWF11Key(int32 FarmId, int32 N) { return (1LL << 40) + (int64)(uint32)FarmId * 128 + FMath::Clamp(N, 0, 127); }
	/** where a kit building's door stands across its +X wall (cm; a barn's off the stall's half): farm_designs.py's door_front says
	 *  the same */
	float RDWF11DoorY(FName Kind, int32 Ny, float M)
	{
		Ny = FMath::Clamp(Ny, 2, 8);
		const int32 K = Kind == TEXT("barn") ? FMath::Max(0, (Ny - 1) / 2) : Ny / 2;
		return (K + 0.5f) * M - Ny * M * 0.5f;
	}
	/** the design a farmstead takes when the level has none (919 not run): the one layout every farm had before the list of
	 *  2026-11-11, its farmhouse and barn of the kit */
	FRDFarmDesign RDWF11Default()
	{
		FRDFarmDesign D; D.Name = TEXT("default");
		auto Add = [&](const TCHAR* Kind, float U, float V, float Yaw, int32 Nx, int32 Ny, float Hu, float Hv, int32 Shape, const TCHAR* Animals, const TCHAR* Variant)
		{
			FRDFarmPart P; P.Kind = Kind; P.U = U; P.V = V; P.Yaw = Yaw; P.Nx = Nx; P.Ny = Ny; P.Hu = Hu; P.Hv = Hv; P.Shape = Shape; P.Animals = Animals; P.Variant = Variant;
			D.Parts.Add(P);
		};
		Add(TEXT("house"), 0.f, 0.f, 0.f, 3, 4, 0.f, 0.f, 0, TEXT(""), TEXT(""));
		Add(TEXT("barn"), 0.f, 15.f, 0.f, 4, 5, 0.f, 0.f, 0, TEXT("Cow:2"), TEXT(""));
		Add(TEXT("pen"), 1.f, -16.f, 0.f, 0, 0, 7.f, 5.5f, 0, TEXT("Goat:3"), TEXT(""));
		Add(TEXT("pen"), -13.f, 0.5f, 0.f, 0, 0, 2.5f, 3.f, 0, TEXT("Chicken:5"), TEXT(""));
		Add(TEXT("garden"), 13.f, -7.f, 0.f, 0, 0, 3.f, 2.f, 0, TEXT(""), TEXT("14"));
		Add(TEXT("well"), 12.f, 5.f, 0.f, 0, 0, 0.f, 0.f, 0, TEXT(""), TEXT(""));
		Add(TEXT("woodpile"), -3.f, 8.f, 0.f, 0, 0, 0.f, 0.f, 0, TEXT(""), TEXT(""));
		return D;
	}
	/** "Kind:count, Kind:count" */
	TArray<TPair<FString, int32>> RDWF11Animals(const FString& S)
	{
		TArray<TPair<FString, int32>> Out;
		TArray<FString> Parts; S.ParseIntoArray(Parts, TEXT(","), true);
		for (const FString& P : Parts)
		{
			FString K, N;
			if (!P.Split(TEXT(":"), &K, &N)) { K = P; N = TEXT("3"); }
			Out.Add({ K.TrimStartAndEnd(), FMath::Max(1, FCString::Atoi(*N)) });
		}
		return Out;
	}
}

// ================================================================================================ a container in the wilds
bool ARDDungeonGenerator::AddWildBox(ARDWildChunk* C, FName PieceName, const FTransform& At, FName Kind, int64 Key, const FString& Loot, FRDWildFarmRec* Rec, const FVector* FrontAt)
{
	const FRDPiece* P = PieceName.IsNone() ? nullptr : Piece(PieceName);
	if (!C || !C->Ground || (!PieceName.IsNone() && (!P || !P->Mesh))) return false;
	auto Keep = [&](UActorComponent* X) { if (Rec && X) Rec->Comps.Add(X); };
	USceneComponent* Bs = NewObject<USceneComponent>(C);
	Bs->SetMobility(EComponentMobility::Movable);
	Bs->SetupAttachment(C->Ground);
	Bs->RegisterComponent();
	Bs->SetWorldTransform(At);
	Keep(Bs);
	ARDWildChunk::FDoor D;
	D.bBox = true; D.Kind = Kind; D.Key = Key; D.Loot = Loot;
	D.At = FrontAt ? *FrontAt : At.GetLocation();
	D.Out = At.GetRotation().GetForwardVector();
	if (P)
	{
		auto Comp = [&](USceneComponent* Parent, UStaticMesh* M, const FTransform& Rel) -> UStaticMeshComponent*
		{
			UStaticMeshComponent* Sm = NewObject<UStaticMeshComponent>(C);
			Sm->SetMobility(EComponentMobility::Movable);
			Sm->SetStaticMesh(M);
			Sm->SetupAttachment(Parent);
			Sm->SetRelativeTransform(Rel);
			if (P->Material) Sm->SetMaterial(0, P->Material);
			if (!P->bCollision) Sm->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Sm->RegisterComponent();
			C->PlaceProps.Add(Sm);
			Keep(Sm);
			return Sm;
		};
		Comp(Bs, P->Mesh, P->Adjust);
		// (its moving part(s) on a pivot at the hinge (the piece's frame), as the dungeon's containers (ARDSection::AddContainer): a
		// lid lifts about Y at its back, a wardrobe's doors swing out about the up axis)
		const bool bVert = PieceName == TEXT("Wardrobe");
		auto Moving = [&](UStaticMesh* Mesh, const FVector& Hinge, float& Angle, FQuat& Closed) -> USceneComponent*
		{
			if (!Mesh) return nullptr;
			USceneComponent* Hp = NewObject<USceneComponent>(C);
			Hp->SetMobility(EComponentMobility::Movable);
			Hp->SetupAttachment(Bs);
			Hp->SetRelativeTransform(FTransform(Hinge));
			Hp->RegisterComponent();
			Keep(Hp);
			FTransform Rel = P->Adjust; Rel.SetTranslation(FVector::ZeroVector);
			Comp(Hp, Mesh, Rel);
			const FBox B = Mesh->GetBoundingBox().TransformBy(Rel);
			D.Axis = bVert ? FVector::UpVector : FVector::RightVector;
			const FVector Tip = bVert ? FVector(0.f, B.GetCenter().Y, 0.f) : FVector(B.GetCenter().X, 0.f, 0.f);
			Angle = 100.f * RDContainerSign(D.Axis, Tip, bVert ? FVector(1.f, 0.f, 0.f) : FVector::UpVector);
			Closed = Hp->GetRelativeRotation().Quaternion();
			return Hp;
		};
		D.Pivot = Moving(P->Moving, P->Hinge, D.Angle, D.Closed);
		if (P->Moving2) D.Pivot2 = Moving(P->Moving2, P->Hinge2, D.Angle2, D.Closed2);
	}
	// (no moving part (a garden's harvest): its base, never turned: the tick's turn is its own rotation (PR #49's review: it was
	// set to the chunk's axes when opened))
	if (!D.Pivot.IsValid()) { D.Pivot = Bs; D.Closed = Bs->GetRelativeRotation().Quaternion(); D.Angle = D.Angle2 = 0.f; }
	// (looted before, in this game: built open and empty)
	if (const URDGameInstance* GI = URDGameInstance::Of(this); GI && GI->WildKilled.Contains(Key))
	{
		D.Alpha = D.Target = 1.f;
		D.Pivot->SetRelativeRotation(D.Closed * FQuat(D.Axis, FMath::DegreesToRadians(D.Angle)));
		if (USceneComponent* P2 = D.Pivot2.Get()) P2->SetRelativeRotation(D.Closed2 * FQuat(D.Axis, FMath::DegreesToRadians(D.Angle2)));
	}
	C->Doors.Add(D);
	if (Rec) ++Rec->Boxes;
	return true;
}

void ARDDungeonGenerator::OpenWildBox(ARDWildChunk* C, int32 Index)
{
	if (!C || !C->Doors.IsValidIndex(Index) || !PlayerCombat) return;
	ARDWildChunk::FDoor& D = C->Doors[Index];
	if (!D.bBox || D.Target > 0.5f) return;
	D.Target = 1.f;
	URDGameInstance* GI = URDGameInstance::Of(this);
	if (GI && GI->WildKilled.Contains(D.Key)) { PlayerCombat->ShowMessage(TEXT("Empty: nothing inside")); return; }
	if (GI) GI->WildKilled.AddUnique(D.Key);
	MechBoxOpened29(D.Key);          // (the list of 2026-12-17, PR 20: a structure's escape begins as its chest is opened (RDList29q.cpp))
	++WildBoxesOpened;
	// (its things: a roll of its kind's list by its key, never a stream the play draws from; one at least)
	TArray<FString> Lines; D.Loot.ParseIntoArray(Lines, TEXT(";"), true);
	ResolveWildLoot14(Lines, D.At, D.Key);          // (the list of 2026-11-16's sixth phase: "@recipe")
	FRandomStream R((int32)HashCombine(GetTypeHash(D.Key), 0xF00Du ^ (uint32)(IsWildReady() ? Wild->Seed : 0u)));
	TArray<FName> Got = RollWildThings(Lines, R);
	ApplyPlaceLoot29(D.Key, D.At, Lines, Got);          // (the list of 2026-12-17, PR 19: a structure's or ruin's own list, on a stream of its own)
	if (PlaceBoxKind29.Contains(D.Key)) { int32 NoGold = 0; RollRewardAt29(TEXT("place"), D.At, GetTypeHash(D.Key), Got, NoGold); }          // (the list of 2026-12-17, PR 25: a place's chest varied with the new things, RDList29v.cpp)
	AddPlaceItem15(D.At, D.Key, Got);          // (the list of 2026-11-20's twelfth phase: a structure's named item, once)
	if (Got.Num() == 0)
		for (const FString& L : Lines)
		{
			FString Nm, Rest;
			if (!L.Split(TEXT("|"), &Nm, &Rest)) Nm = L;
			// (its "one at least" is never the recipe: that comes only by its chance (PR #83's review))
			if (const int32 Fi = FindItem(FName(*Nm)); Fi >= 0 && Items[Fi].Kind != ERDItemKind::Recipe) { Got.Add(FName(*Nm)); break; }
		}
	// (PR #303's review: the potions' and wards' finds after the box's own "one at least", which they had turned off: an empty roll with a
	// find gave the find alone, and the box's contents changed for every seed)
	AddPotionFinds29(D.At, D.Key, Got);          // (the list of 2026-12-17, PR 22: a resistance potion, a component or a ward's recipe, on a stream of its own)
	AddWraps35(D.At, D.Key, Got);          // (the list of 2026-12-31, PR 5: a wrap's material, on a stream of its own)
	AddWardFinds29(D.At, D.Key, Got);          // (the list of 2026-12-17, PR 23: a rune or glyph, a blank, an essence or a ward's recipe, on a stream of its own)
	if (Got.Num() == 0) { PlayerCombat->ShowMessage(TEXT("Empty: nothing inside")); return; }
	TArray<FName> Order; TMap<FName, int32> N;
	for (const FName& G : Got) { if (!N.Contains(G)) Order.Add(G); N.FindOrAdd(G)++; }
	for (const FName& G : Order) PlayerCombat->AddItem(G, N[G]);
	LastFound = Order[0]; LastFoundList = Order; LastFoundTime = GetWorld()->GetTimeSeconds(); ItemsFound += Order.Num();
	WildBoxThings += Got.Num();
	PlaySoundAt(LastLootSound15 = LootSound15(Got), D.At);          // (the list of 2026-11-20: a thud for gear)
	UE_LOG(LogRDWildFarm11, Log, TEXT("RDWILDBOX %s (%lld): %s"), *D.Kind.ToString(), D.Key, *FString::JoinBy(Got, TEXT(", "), [](const FName& X) { return X.ToString(); }));
}

UInstancedStaticMeshComponent* ARDDungeonGenerator::WildFarmInstance(ARDWildChunk* C, FRDWildFarmRec& Rec, UStaticMesh* M, const FTransform& World, bool bCollide, UMaterialInterface* Mat, bool bUnseen)
{
	if (!C || !C->Ground || !M) return nullptr;
	const FString Key = FString::Printf(TEXT("%s|%s|%d|%d"), *M->GetPathName(), Mat ? *Mat->GetPathName() : TEXT("-"), bCollide ? 1 : 0, bUnseen ? 1 : 0);
	UInstancedStaticMeshComponent* Is = Rec.Batch.FindRef(Key).Get();
	if (!Is)
	{
		Is = NewObject<UInstancedStaticMeshComponent>(C);
		Is->SetStaticMesh(M);
		if (Mat) Is->SetMaterial(0, Mat);
		if (!bCollide) Is->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (bUnseen) Is->SetHiddenInGame(true);
		Is->SetupAttachment(C->Ground);
		Is->RegisterComponent();
		Rec.Batch.Add(Key, Is);
		Rec.Comps.Add(Is);
	}
	Is->AddInstance(World, true);
	++Rec.Props;
	return Is;
}

void ARDDungeonGenerator::WildClearRect(ARDWildChunk* C, const FVector& Mid, float Yaw, const FVector2D& Half, FRDWildFarmRec* Rec)
{
	if (!C || !C->Ground) return;
	const FTransform Gt = C->Ground->GetComponentTransform();
	const FVector Lc = Gt.InverseTransformPosition(Mid);
	ARDWildChunk::FClear Cl; Cl.C = FVector2D(Lc.X, Lc.Y); Cl.H = Half; Cl.Yaw = Yaw - Gt.Rotator().Yaw;
	C->Clears.Add(Cl);
	// (the plants already in it taken out; the near grass to come leaves it out (IsClear))
	const float Rr = FMath::Max(Half.X, Half.Y) * 1.5f;
	const FBox Wb(Mid - FVector(Rr, Rr, 3000.f), Mid + FVector(Rr, Rr, 3000.f));
	int32 Cut29 = 0;
	auto Clean = [&](UHierarchicalInstancedStaticMeshComponent* Hm)
	{
		if (!Hm) return;
		TArray<int32> Out;
		for (const int32 I : Hm->GetInstancesOverlappingBox(Wb, true))
		{
			FTransform It; if (!Hm->GetInstanceTransform(I, It, true)) continue;
			if (Cl.Contains(Gt.InverseTransformPosition(It.GetLocation()))) Out.Add(I);
		}
		if (Out.Num() > 0) { Hm->RemoveInstances(Out); Cut29 += Out.Num(); }
	};
	for (UHierarchicalInstancedStaticMeshComponent* Hm : C->Foliage) Clean(Hm);
	for (UHierarchicalInstancedStaticMeshComponent* Hm : C->NearFoliage) Clean(Hm);
	if (Cut29 > 0) WildLogsRefresh29(C);          // (the list of 2026-12-17, PR 3's review: a near chunk's log boxes where its plants are now)
}

// ================================================================================================ a building of the town's kit
void ARDDungeonGenerator::WildKitBuilding(ARDWildChunk* C, const FRDWildPlace& P, const FRDFarmPart& Pt, int32 PartIx, FRDWildFarmRec& Rec)
{
	if (!C || !C->Ground) return;
	FRandomStream R((int32)FRDWildWorld::Hash(P.Id, 500 + PartIx, Wild->Seed));
	const float M = TileSize, WH = 300.f;
	static const TCHAR* Styles[] = { TEXT("Timber"), TEXT("Stone"), TEXT("Thatch") };
	const FString St = Styles[FMath::Clamp(Pt.Style, 0, 2)];
	auto Pn = [&](const TCHAR* Part) { return FName(*FString::Printf(TEXT("Town.%s_%s"), *St, Part)); };
	const FName Kind = Pt.Kind;
	const int32 Nx = FMath::Clamp(Pt.Nx, 2, 6), Ny = FMath::Clamp(Pt.Ny, 2, 8);
	const float Hx = Nx * M * 0.5f, Hy = Ny * M * 0.5f;
	const float Yaw = P.Yaw + Pt.Yaw;
	const FVector2D C2 = RDWF11At(P, Pt.U, Pt.V);
	const FRotator Rot(0.f, Yaw, 0.f);
	// ---- the ground: the floor over its highest point under the walls, the plinth down to its lowest a little round them
	float Gmax = -1e9f, Gmin = 1e9f;
	for (int32 I = 0; I <= 4; ++I)
		for (int32 J = 0; J <= 4; ++J)
		{
			const FVector In = FVector(C2.X * 100.0, C2.Y * 100.0, 0.0) + Rot.RotateVector(FVector(-Hx + 2.f * Hx * I / 4.f, -Hy + 2.f * Hy * J / 4.f, 0.f));
			const FVector Ou = FVector(C2.X * 100.0, C2.Y * 100.0, 0.0) + Rot.RotateVector(FVector((-Hx - 60.f) + 2.f * (Hx + 60.f) * I / 4.f, (-Hy - 60.f) + 2.f * (Hy + 60.f) * J / 4.f, 0.f));
			Gmax = FMath::Max(Gmax, WildGroundZ(In));
			Gmin = FMath::Min(Gmin, WildGroundZ(Ou));
		}
	const float Base = Gmax + 4.f;
	const FVector O(C2.X * 100.0, C2.Y * 100.0, Base);
	auto At = [&](float X, float Y, float Z) { return O + Rot.RotateVector(FVector(X, Y, 0.f)) + FVector(0.f, 0.f, Z); };
	auto Keep = [&](UActorComponent* X) { if (X) Rec.Comps.Add(X); };
	// (every piece an instance of the farm's batch of its mesh: PR #49's review)
	auto Mesh = [&](UStaticMesh* Ms, const FTransform& W, bool bCollide, UMaterialInterface* Mat, bool bUnseen = false) -> bool
	{
		if (!Ms) return false;
		WildFarmInstance(C, Rec, Ms, W, bCollide, Mat, bUnseen);
		return true;
	};
	// (the list of 2026-12-17, PR 4: its walls, gables and doorways stop a lock's sound (their batches tagged, RDList29c.cpp); its floor, roof,
	// pillars and furniture do not)
	const FName WallPn29[] = { Pn(TEXT("Wall")), Pn(TEXT("WallWindow")), Pn(TEXT("Doorway")), Pn(TEXT("GableNeg")), Pn(TEXT("GablePos")) };
	auto Put = [&](FName Name, const FTransform& T) -> bool
	{
		const FRDPiece* Pc = Piece(Name);
		if (!Pc || !Pc->Mesh) return false;
		UInstancedStaticMeshComponent* Is29 = WildFarmInstance(C, Rec, Pc->Mesh, Pc->Adjust * T, Pc->bCollision, Pc->Material);
		for (const FName& Wn : WallPn29) if (Is29 && Name == Wn) { Is29->ComponentTags.AddUnique(TEXT("RDWall29")); break; }
		return true;
	};
	// (the user's of 2026-11-29, piece 3: the farm's batches as the building begins, its shell the instances added up to its furniture)
	TMap<FString, int32> Snap19;
	for (const TPair<FString, TWeakObjectPtr<UInstancedStaticMeshComponent>>& Kv : Rec.Batch) if (const UInstancedStaticMeshComponent* Is = Kv.Value.Get()) Snap19.Add(Kv.Key, Is->GetInstanceCount());
	// (a hidden box over a piece's whole bounds: a window's sill stands out of the wall where its collision does not reach)
	auto BoundsCollider = [&](FName Name, const FTransform& T)
	{
		const FRDPiece* Pc = Piece(Name);
		if (!Pc || !Pc->Mesh) return;
		const FTransform L = Pc->Adjust * T;
		const FBox B = Pc->Mesh->GetBoundingBox();
		// (the list of 2026-12-17, PR 4: a window wall's collider is its wall to a lock's sound, RDList29c.cpp)
		if (UInstancedStaticMeshComponent* Is29 = WildFarmInstance(C, Rec, RDWF11Cube(), FTransform(L.GetRotation(), L.TransformPosition(B.GetCenter()), B.GetSize() * L.GetScale3D() / 100.f), true, nullptr, true))
			Is29->ComponentTags.AddUnique(TEXT("RDWall29"));
	};
	// a wall piece: its middle on the wall's line, its outside +X
	auto WallT = [&](const FVector2D& Pl, const FVector2D& Out, float Z)
	{
		return FTransform(FRotator(0.f, Yaw + FMath::RadiansToDegrees(FMath::Atan2(Out.Y, Out.X)), 0.f), At(Pl.X, Pl.Y, Z));
	};
	const int32 Box0 = Rec.Boxes;
	int32 Furniture = 0;
	TArray<FTransform> Win17;          // (the list of 2026-11-26's eighth phase: its windows, for Closed Structures' panes)
	TArray<TPair<FName, FTransform>> Win18;          // (the list of 2026-11-27: its window pieces, for their boards)
	// ---- the plinth: stone under the whole floor, from the floor down to the ground's lowest (the floor's collision)
	{
		const float Z0 = Gmin - 30.f;
		Mesh(RDWF11Cube(), FTransform(Rot, FVector(O.X, O.Y, (Base + Z0) * 0.5f), FVector((2.f * Hx + 10.f) / 100.f, (2.f * Hy + 10.f) / 100.f, (Base - Z0) / 100.f)), true, WildPlinthMaterial);
	}
	// ---- the floor
	for (int32 I = 0; I < Nx; ++I)
		for (int32 J = 0; J < Ny; ++J)
			Put(Pn(TEXT("Floor")), FTransform(FRotator(0.f, Yaw + 90.f * R.RandRange(0, 3), 0.f), At((I + 0.5f) * M - Hx, (J + 0.5f) * M - Hy, 2.f)));
	// ---- the walls: the doorway in the +X wall (on a barn, off the stall's half), windows in a house's
	const int32 DoorK = Kind == TEXT("barn") ? FMath::Max(0, (Ny - 1) / 2) : Ny / 2;
	const float DoorY = RDWF11DoorY(Kind, Ny, M);
	const bool bWindows = Kind == TEXT("house");
	struct FSide { FVector2D Out; int32 N; };
	const FSide Sides[4] = { { FVector2D(1, 0), Ny }, { FVector2D(-1, 0), Ny }, { FVector2D(0, 1), Nx }, { FVector2D(0, -1), Nx } };
	for (int32 Si = 0; Si < 4; ++Si)
		for (int32 K = 0; K < Sides[Si].N; ++K)
		{
			const FSide& Sd = Sides[Si];
			const FVector2D Pl = Si < 2 ? FVector2D(Sd.Out.X * Hx, (K + 0.5f) * M - Hy) : FVector2D((K + 0.5f) * M - Hx, Sd.Out.Y * Hy);
			const bool bDoor = Si == 0 && K == DoorK;
			FName Nm = bDoor ? Pn(TEXT("Doorway")) : Pn(TEXT("Wall"));
			if (!bDoor && bWindows && R.FRand() < (Si == 0 ? 0.5f : 0.35f)) Nm = Pn(TEXT("WallWindow"));
			const FTransform T = WallT(Pl, Sd.Out, 2.f);
			Put(Nm, T);
			if (!bDoor && Nm != Pn(TEXT("Wall"))) { BoundsCollider(Nm, T); Win17.Add(WallT(Pl, Sd.Out, 152.f)); Win18.Emplace(Nm, T); }
		}
	for (int32 Cx = -1; Cx <= 1; Cx += 2)
		for (int32 Cy = -1; Cy <= 1; Cy += 2)
			Put(Pn(TEXT("Pillar")), FTransform(Rot, At(Cx * Hx, Cy * Hy, 2.f)));
	// ---- the roof: a gable along the longer side (the town's)
	{
		// (the list of 2026-12-17, PR 3 (RDList29b.cpp, rd.Croft29): brought down onto the style's wall's measured top where it stood over it)
		extern float RDCroft29Top(const ARDDungeonGenerator*, const FString&, float);
		extern float RDCroft29WallScaleZ(const ARDDungeonGenerator*, const FString&, float);
		const float Top = RDCroft29Top(this, St, 2.f + WH);
		const float FillZ29 = RDCroft29WallScaleZ(this, St, M);
		const bool bRidgeY = Ny >= Nx;
		const FVector2D A = bRidgeY ? FVector2D(0, 1) : FVector2D(1, 0), Cc = bRidgeY ? FVector2D(1, 0) : FVector2D(0, 1);
		const int32 NAlong = bRidgeY ? Ny : Nx, Span = bRidgeY ? Nx : Ny;
		const float HAlong = NAlong * M * 0.5f, HAcross = Span * M * 0.5f;
		for (int32 Al = 0; Al < NAlong; ++Al)
			for (int32 Ac = 0; Ac < Span; ++Ac)
			{
				const bool bLow = Ac < Span / 2;
				const int32 Level = bLow ? Ac : Span - 1 - Ac;
				const FVector2D Out = Cc * (bLow ? -1.f : 1.f);
				const FVector2D Pl = A * ((Al + 0.5f) * M - HAlong) + Cc * ((Ac + 0.5f) * M - HAcross);
				const FTransform T = WallT(Pl, Out, Top + Level * M);
				if (Span % 2 == 1 && Ac == Span / 2) { Put(Pn(TEXT("Roof")), WallT(Pl, Cc * -1.f, Top + Level * M)); Put(Pn(TEXT("Roof")), WallT(Pl, Cc, Top + Level * M)); continue; }
				Put(Pn(TEXT("Roof")), T);
				if (Level == 0) Put(Pn(TEXT("RoofTrim")), T);
				const FVector2D Yp(-Out.Y, Out.X);
				const float Dy = FVector2D::DotProduct(Yp, A);
				if (Al == NAlong - 1) Put(Pn(Dy > 0.f ? TEXT("RoofEndL") : TEXT("RoofEndR")), T);
				if (Al == 0) Put(Pn(Dy > 0.f ? TEXT("RoofEndR") : TEXT("RoofEndL")), T);
			}
		for (int32 End = 0; End < 2; ++End)
		{
			const FVector2D Out = A * (End == 0 ? -1.f : 1.f);
			const FVector2D Yp(-Out.Y, Out.X);
			const FVector2D P0 = A * ((End == 0 ? 0 : NAlong) * M - HAlong);
			for (int32 Lv = 0; Lv < Span / 2; ++Lv)
			{
				const float Half = (Span * 0.5f - Lv) * M;
				Put(Pn(TEXT("GableNeg")), WallT(P0 + Yp * (-Half + M * 0.5f), Out, Top + Lv * M));
				Put(Pn(TEXT("GablePos")), WallT(P0 + Yp * (Half - M * 0.5f), Out, Top + Lv * M));
				for (float Yv = -Half + M; Yv < Half - M + 1.f; Yv += M)
				{
					// (PR 3: a wall shorter than the gable's storey stretched to it (rd.Croft29), 1 as before)
					FTransform Tf = WallT(P0 + Yp * Yv, Out, Top + Lv * M);
					Tf.SetScale3D(FVector(1.f, 1.f, FillZ29));
					Put(Pn(TEXT("Wall")), Tf);
				}
			}
		}
	}
	// ---- its door: the kit's leaf on its hinge (the town's AddTownDoor: the leaf spans +Y from its pivot, the pivot turned half
	// round so its +X points into the building), a chunk door F opens
	const FVector Outw = Rot.RotateVector(FVector(1.f, 0.f, 0.f));
	const FVector DoorMid = At(Hx, DoorY, 0.f);
	if (const FRDPiece* Dp = Piece(Pn(TEXT("Door"))); Dp && Dp->Mesh)
	{
		const FVector HingeW = DoorMid + FVector(0.f, 0.f, 2.f) + Rot.RotateVector(FVector(Dp->Hinge.X, Dp->Hinge.Y, 0.f)) + FVector(0.f, 0.f, Dp->Hinge.Z);
		USceneComponent* Bd = NewObject<USceneComponent>(C);
		Bd->SetMobility(EComponentMobility::Movable);
		Bd->SetupAttachment(C->Ground);
		Bd->RegisterComponent();
		Bd->SetWorldTransform(FTransform(FRotator(0.f, Yaw + 180.f, 0.f), HingeW));
		USceneComponent* Pv = NewObject<USceneComponent>(C);
		Pv->SetMobility(EComponentMobility::Movable);
		Pv->SetupAttachment(Bd);
		Pv->RegisterComponent();
		UStaticMeshComponent* Leaf = NewObject<UStaticMeshComponent>(C);
		Leaf->SetMobility(EComponentMobility::Movable);
		// (the list of 2026-12-03, PR #185's review: the wilds' houses take the town's painted door ("<piece>.D22", its mesh and fit) as the town's do)
		extern bool RDDoorMat22();
		const FRDPiece* Dl = Dp;
		if (RDDoorMat22()) if (const FRDPiece* Ps = Piece(FName(*(Pn(TEXT("Door")).ToString() + TEXT(".D22"))))) if (Ps->Mesh) Dl = Ps;
		Leaf->SetStaticMesh(Dl->Mesh);
		Leaf->SetupAttachment(Pv);
		Leaf->SetRelativeTransform(Dl->Adjust);
		if (Dp->Material) Leaf->SetMaterial(0, Dp->Material);
		Leaf->ComponentTags.Add(TEXT("RDWall29"));          // (the list of 2026-12-17, PR 4: a shut door stops a lock's sound, RDList29c.cpp)
		Leaf->RegisterComponent();
		C->PlaceProps.Add(Leaf);
		Keep(Bd); Keep(Pv); Keep(Leaf);
		ARDWildChunk::FDoor Dr;
		Dr.Pivot = Pv; Dr.At = DoorMid; Dr.Out = Outw;
		// (in the pivot's frame the leaf runs +Y and the outside is -X: the quarter turn that lays it along the outward way)
		Dr.OutYaw = FVector::DotProduct(FRotator(0.f, 90.f, 0.f).RotateVector(FVector(0.f, 1.f, 0.f)), FVector(-1.f, 0.f, 0.f)) > 0.f ? 90.f : -90.f;
		Dr.OpenYaw = Dr.OutYaw;
		C->Doors.Add(Dr);
	}
	// (steps before the door where the ground outside lies lower than the sill)
	{
		const float Drop = Base - WildGroundZ(DoorMid + Outw * 70.f);
		// (the list of 2026-11-20 (item 29): down 26 cm a step until the ground, as the houses' (RDWild10.cpp))
		if (Drop > 30.f)
			for (int32 K = 0; K < 24; ++K)
			{
				const float Depth = 42.f;
				const FVector W = DoorMid + Outw * (Depth * (K + 0.5f) + 8.f);
				const float G = WildGroundZ(W), Top = Base - 26.f * K;
				if (K > 0 && Top <= G + 15.f) break;
				const float Z0 = G - 20.f;
				const FTransform St29(Rot, FVector(W.X, W.Y, (Top + Z0) * 0.5f), FVector(Depth / 100.f, 2.f, FMath::Max(Top - Z0, 5.f) / 100.f));
				if (Mesh(RDWF11Cube(), St29, true, WildPlinthMaterial)) NoteWildStep29(C, St29, RDWF11Cube());          // (the list of 2026-12-17, PR 4: each step recorded, RDList29c.cpp)
			}
	}
	// ---- its inside, by its kind (the room inside the walls; the door's wall +X, the back wall -X; a piece's front is its +X)
	const FVector2D Mn(-Hx + 30.f, -Hy + 30.f), Mx(Hx - 30.f, Hy - 30.f);
	// (the list of 2026-11-26's eighth phase: what its inside adds to the farm's batches is recorded, taken out in Closed Structures)
	const int32 Ri17 = BeginWildRoom17(C, O, Yaw, Mn, Mx, Base + 2.f, Kind.ToString(), Rec.Id);
	RecordWildShell19(Ri17, Rec.Batch, Snap19);
	TMap<FString, int32> Snap17;
	for (const TPair<FString, TWeakObjectPtr<UInstancedStaticMeshComponent>>& Kv : Rec.Batch) if (const UInstancedStaticMeshComponent* Is = Kv.Value.Get()) Snap17.Add(Kv.Key, Is->GetInstanceCount());
	const float Wd = Mx.X - Mn.X;
	auto PutAt = [&](FName Name, float X, float Y, float YawL) -> bool
	{
		const FRDPiece* Pc = Piece(Name);
		if (!Pc || !Pc->Mesh) return false;
		if (Mesh(Pc->Mesh, Pc->Adjust * FTransform(FRotator(0.f, Yaw + YawL, 0.f), At(X, Y, 2.f)), Pc->bCollision, Pc->Material)) { ++Furniture; return true; }
		return false;
	};
	auto WildPiece = [&](const FString& Prefix, float X, float Y, float YawL, float Sink) -> bool
	{
		TArray<UStaticMesh*> Ms; WildPiecesOf(Prefix, Ms);
		if (Ms.Num() == 0) return false;
		UStaticMesh* Ms0 = Ms[R.RandRange(0, Ms.Num() - 1)];
		const float* Ks = WildPieceScale.Find(FName(*Ms0->GetName()));
		const float Sc = Ks ? *Ks : 1.f;
		const FQuat Q = FRotator(0.f, Yaw + YawL, 0.f).Quaternion();
		const FBox B = Ms0->GetBoundingBox();
		const FVector Off = Q.RotateVector(FVector(B.GetCenter().X, B.GetCenter().Y, 0.0) * Sc) + FVector(0.0, 0.0, B.Min.Z * Sc);
		if (Mesh(Ms0, FTransform(Q, At(X, Y, 2.f - Sink * Sc) - Off, FVector(Sc)), true, nullptr)) { ++Furniture; return true; }
		return false;
	};
	auto PutBox = [&](FName Name, float X, float Y, float YawL, const TCHAR* LootKind) -> bool
	{
		const FRDPiece* Pc = Piece(Name);
		if (!Pc || !Pc->Mesh) return false;
		const FString* L = FarmLoot.Find(FName(LootKind));
		const FName Kn = Name == TEXT("Wardrobe") ? FName(TEXT("wardrobe")) : Name == TEXT("Chest") ? FName(TEXT("chest")) : Name == TEXT("Barrel") ? FName(TEXT("barrel")) : FName(TEXT("crate"));
		if (AddWildBox(C, Name, FTransform(FRotator(0.f, Yaw + YawL, 0.f), At(X, Y, 1.f)), Kn, RDWF11Key(P.Id, Rec.Boxes), L ? *L : FString(), &Rec)) { ++Furniture; return true; }
		return false;
	};
	auto Lamp = [&](float Candelas)
	{
		UPointLightComponent* Lt = NewObject<UPointLightComponent>(C);
		Lt->SetupAttachment(C->Ground);
		Lt->SetIntensityUnits(ELightUnits::Candelas);
		Lt->SetIntensity(Candelas);
		Lt->SetAttenuationRadius(FMath::Max(Hx, Hy) * 1.6f);
		Lt->SetLightColor(FLinearColor(1.f, 0.72f, 0.45f));
		Lt->SetCastShadows(false);
		Lt->RegisterComponent();
		Lt->SetWorldLocation(At(0.f, 0.f, 260.f));
		if (!TakeWildLamp17(Ri17, Lt)) Keep(Lt);
	};
	if (Kind == TEXT("house"))
	{
		Rec.HouseFloor14 = Base + 2.f;          // (the list of 2026-11-16: the family's place inside, at evening (PR #84's review: set only with a bed piece))
		if (const FRDPiece* Fp = Piece(TEXT("Fireplace")))
		{
			PutAt(TEXT("Fireplace"), Mn.X + Fp->Size.X * 0.5f + 2.f, 0.f, 0.f);
			if (bHearth15 && HearthFx15) { if (UNiagaraComponent* Fx = SpawnHearth15(C->Ground, At(Mn.X + 45.f, 0.f, 0.f))) Keep(Fx); }          // (the list of 2026-11-20)
			else if (WildFireFx)
				if (UNiagaraComponent* Fx = UNiagaraFunctionLibrary::SpawnSystemAttached(WildFireFx, C->Ground, NAME_None, At(Mn.X + 45.f, 0.f, 22.f) - C->Ground->GetComponentLocation(), FRotator::ZeroRotator, FVector(0.7f), EAttachLocation::KeepRelativeOffset, true, ENCPoolMethod::None))
					Keep(Fx);
			if (bWildHearthSound15) C->HearthPoints15.Add(At(Mn.X + 45.f, 0.f, 22.f));          // (the list of 2026-11-20: heard crackling)
		}
		float BedY = Mx.Y - 70.f;
		if (const FRDPiece* Bp = Piece(TEXT("Bed")))
		{
			BedY = Mx.Y - Bp->Size.Y * 0.5f - 20.f;
			if (PutAt(TEXT("Bed"), Mn.X + Bp->Size.X * 0.5f + 6.f, BedY, 0.f)) Rec.Beds14.Add(FTransform(FRotator(0.f, Yaw, 0.f), At(Mn.X + Bp->Size.X * 0.5f + 6.f, BedY, 2.f)));
			if (const FRDPiece* Cp = Piece(TEXT("Chest"))) PutBox(TEXT("Chest"), Mn.X + Bp->Size.X + 14.f + Cp->Size.X * 0.5f, BedY, 0.f, TEXT("chest"));
		}
		const float TableY = Mn.Y + (Mx.Y - Mn.Y) * 0.3f;
		PutAt(TEXT("TableLong"), Mn.X + Wd * 0.55f, TableY, 0.f);
		if (const FRDPiece* Tp = Piece(TEXT("TableLong")))
			for (const float Sd : { -1.f, 1.f }) PutAt(TEXT("Bench"), Mn.X + Wd * 0.55f + Sd * (Tp->Size.X * 0.5f + 30.f), TableY, 0.f);
		PutBox(TEXT("Barrel"), Mn.X + 45.f, Mn.Y + 45.f, R.FRandRange(0.f, 360.f), TEXT("barrel"));
		PutBox(TEXT("Crate"), Mn.X + 45.f, Mn.Y + 125.f, 0.f, TEXT("crate"));
		if (Hy >= 450.f) PutBox(TEXT("Wardrobe"), Mn.X + Wd * 0.62f, Mx.Y - 32.f, -90.f, TEXT("wardrobe"));
		// (the list of 2026-11-16's fifth phase, item 15: "ovens to craft food should be available at farms": the kit's bread oven
		// (the towns' kitchens') at 0.65, against a wall clear of the furniture (an overlap test) and of the door's swing, its front to
		// the room; else outside behind the back wall, its front away from the house. F bakes there as at a town's oven)
		if (bTables14)
			if (const FRDPiece* Op = Piece(TEXT("BreadOven")); Op && Op->Mesh)
			{
				const float Os = 0.65f, Od = (float)Op->Size.X * Os, Ow = (float)Op->Size.Y * Os, Oh = (float)Op->Size.Z * Os;
				struct FOv { float X, Y, YawL; bool bOut; };
				const FOv Tries[] = { { Mx.X - Ow * 0.5f - 15.f, Mn.Y + Od * 0.5f + 8.f, 90.f, false }, { (Mn.X + Mx.X) * 0.5f, Mn.Y + Od * 0.5f + 8.f, 90.f, false },
				                      { Mn.X + Ow * 0.5f + 150.f, Mn.Y + Od * 0.5f + 8.f, 90.f, false }, { (Mn.X + Mx.X) * 0.5f, Mx.Y - Od * 0.5f - 8.f, -90.f, false },
				                      { Mx.X - Ow * 0.5f - 15.f, Mx.Y - Od * 0.5f - 8.f, -90.f, false }, { -Hx - Od * 0.5f - 70.f, 0.f, 180.f, true },
				                      { -Hx - Od * 0.5f - 70.f, Hy * 0.5f, 180.f, true }, { -Hx - Od * 0.5f - 70.f, -Hy * 0.5f, 180.f, true } };
				bool bOven = false;
				for (const FOv& T : Tries)
				{
					// (not in the doorway's swing: within 2.5 m of the door's wall and the door's width and a half of its middle)
					if (!T.bOut && T.X > Mx.X - 260.f && FMath::Abs(T.Y - DoorY) < 250.f) continue;
					const float Y2 = Yaw + T.YawL;
					FVector L = At(T.X, T.Y, 0.f);
					float Zl = L.Z, Zh = L.Z;
					if (T.bOut)
					{
						// (outside: on the ground there, level enough (one rule with the tables')
						if (!WildFootLevel14(L, Y2, Od * 0.5f, Ow * 0.5f, 25.f, Zl, Zh)) continue;
						L.Z = (Zl + Zh) * 0.5f;
					}
					if (!WildSpotFree14(C, FVector(L.X, L.Y, Zl + 30.f + (Oh - 40.f) * 0.5f), Y2, FVector(Od * 0.5f - 3.f, Ow * 0.5f - 3.f, (Oh - 40.f) * 0.5f))) continue;
					UInstancedStaticMeshComponent* Oc = WildFarmInstance(C, Rec, Op->Mesh, Op->Adjust * FTransform(FRotator(0.f, Y2, 0.f), L, FVector(Os)), Op->bCollision, Op->Material);
					if (!Oc) continue;
					// (outside, no grass through it nor where she stands (PR #82's review: the house's clear stops at its walls))
					if (T.bOut) WildClearRect(C, L, Y2, FVector2D(Od * 0.5f + 110.f, Ow * 0.5f + 30.f), &Rec);
					ARDWildChunk::FStation14 Ov; Ov.At = L; Ov.Yaw = Y2; Ov.Kind = FName(TEXT("Oven")); Ov.Owner = Rec.Id; Ov.Comp = Oc;
					C->Stations14.Add(Ov);
					++Furniture; bOven = true;
					break;
				}
				if (!bOven) UE_LOG(LogRDWildFarm11, Warning, TEXT("RDWILDTABLES14 no room for a farmhouse's oven (farm %d)"), Rec.Id);
				}
				// (the list of 2026-11-16's seventh phase: "the NPCs at farms should sleep at night": a bed for each of the family where the room
				// has one free (after everything else of the house, an overlap test), its head to a wall, its foot to the room)
				if (bTables14)
					if (const FRDPiece* Bp = Piece(TEXT("Bed")); Bp && Bp->Mesh)
					{
						const float Bx = (float)Bp->Size.X, By = (float)Bp->Size.Y, Bz = (float)Bp->Size.Z;
						struct FBd { float X, Y, YawL; };
						// (every place along the four walls, 30 cm apart, its head to the wall: the back wall's first, then the sides', then the door's
						// wall away from the door (the first run's six places left 10 of the 60 designs a bed short))
						// (from the walls' own inner faces: the thatch kit's walls are 72 cm thick (the timber's 35), so 30 cm in from the wall's line
						// a bed stood in the wall, every try was refused, and the six thatched designs had one bed)
						const FRDPiece* Wp = Piece(Pn(TEXT("Wall")));
						const float In = FMath::Max(30.f, Wp ? (float)Wp->Size.X * 0.5f : 30.f) + 8.f;
						const float X0 = -Hx + In, X1 = Hx - In, Y0r = -Hy + In, Y1r = Hy - In;
						TArray<FBd> Tries;
						for (float Y = Y1r - By * 0.5f - 4.f; Y >= Y0r + By * 0.5f + 4.f; Y -= 30.f) Tries.Add({ X0 + Bx * 0.5f, Y, 0.f });
						for (float X = X0 + By * 0.5f + 4.f; X <= X1 - By * 0.5f - 4.f; X += 30.f) { Tries.Add({ X, Y1r - Bx * 0.5f, -90.f }); Tries.Add({ X, Y0r + Bx * 0.5f, 90.f }); }
						for (float Y = Y1r - By * 0.5f - 4.f; Y >= Y0r + By * 0.5f + 4.f; Y -= 30.f) Tries.Add({ X1 - Bx * 0.5f, Y, 180.f });
						for (const FBd& T : Tries)
						{
							if (Rec.Beds14.Num() >= 4) break;
							if (T.X > Mx.X - Bx - 60.f && FMath::Abs(T.Y - DoorY) < By * 0.5f + 170.f) continue;          // (not in the doorway's way or its leaf's swing)
							const float Y2 = Yaw + T.YawL;
							const FVector L = At(T.X, T.Y, 2.f);
							// (clear of everything of the house and of the beds laid before it: the box from 30 cm over the floor's line (a stone floor stands
							// thicker than the timber's, and a box from 15 cm met it in six of the 60 designs))
							if (!WildSpotFree14(C, L + FVector(0, 0, 30.f + (Bz - 40.f) * 0.5f), Y2, FVector(Bx * 0.5f - 3.f, By * 0.5f - 3.f, (Bz - 40.f) * 0.5f))) continue;
							if (!WildFarmInstance(C, Rec, Bp->Mesh, Bp->Adjust * FTransform(FRotator(0.f, Y2, 0.f), L), Bp->bCollision, Bp->Material)) continue;
							Rec.Beds14.Add(FTransform(FRotator(0.f, Y2, 0.f), L));
							++Furniture;
						}
					}
		Lamp(30.f);
	}
	else
	{
		// (a barn, a shed, a coop, a granary: hay along the back wall, its stores by the front corners, a lamp)
		const TCHAR* LootKind = Kind == TEXT("barn") ? TEXT("barn") : Kind == TEXT("granary") ? TEXT("granary") : Kind == TEXT("coop") ? TEXT("coop") : TEXT("shed");
		// (five things at least in each: the stores at the front and back corners of its -Y side, hay (sacks of it in a granary))
		// (a barn's hay along its back wall; a small building's in its back +Y corner, the middle kept free to walk (the first test
		// stood her on a coop's hay, 44 cm up))
		const bool bBarn = Kind == TEXT("barn");
		const int32 NHay = bBarn ? FMath::Max(1, Ny / 2) : 1;
		for (int32 K = 0; K < NHay; ++K)
			WildPiece(TEXT("hay"), Mn.X + 70.f, bBarn ? Mn.Y + 230.f + (K + 0.5f) * (Mx.Y - Mn.Y - 230.f) / NHay : Mx.Y - 80.f, R.FRandRange(0.f, 360.f), 5.f);
		PutBox(TEXT("Crate"), Mx.X - 60.f, Mn.Y + 50.f, 180.f, LootKind);
		PutBox(TEXT("Barrel"), Mx.X - 60.f, Mn.Y + 130.f, R.FRandRange(0.f, 360.f), LootKind);
		PutBox(TEXT("Barrel"), Mn.X + 55.f, Mn.Y + 55.f, R.FRandRange(0.f, 360.f), LootKind);
		PutBox(TEXT("Crate"), Mn.X + 55.f, Mn.Y + 140.f, 0.f, LootKind);
		if (Kind == TEXT("shed")) WildPiece(TEXT("woodpile"), Mn.X + 60.f, (Mn.Y + Mx.Y) * 0.5f, 90.f, 3.f);
		// (a trough by a barn's side wall; the yard's cart, scaled for the yard, filled a barn and held its hay up)
		else if (bBarn) WildPiece(TEXT("trough"), (Mn.X + Mx.X) * 0.5f, Mn.Y + 70.f, 0.f, 5.f);
		Lamp(Kind == TEXT("barn") ? 22.f : 14.f);
	}
	{
		const FRDPiece* Op17 = Piece(TEXT("BreadOven"));
		const FRDPiece* Fp17 = Piece(TEXT("Fireplace"));
		TArray<const UStaticMesh*> Keep17;
		if (Op17 && Op17->Mesh) Keep17.Add(Op17->Mesh);
		if (Fp17 && Fp17->Mesh) Keep17.Add(Fp17->Mesh);
		TakeWildBatch17(Ri17, Rec.Batch, Snap17, Keep17);
		RecordWildShell19(Ri17, Rec.Batch, Snap17, &Keep17);          // (the oven and fireplace stay the farm's: drawn in its copy too)
		if (Windows18On()) AddWildBoards18(Ri17, Win18, nullptr, &Rec.Comps); else AddWildPanes17(Ri17, Win17, &Rec.Comps);
	}
	// (what it lays from here (a barn's stall fence) is its shell too: PR #159's review)
	TMap<FString, int32> Snap19b;
	for (const TPair<FString, TWeakObjectPtr<UInstancedStaticMeshComponent>>& Kv : Rec.Batch) if (const UInstancedStaticMeshComponent* Is = Kv.Value.Get()) Snap19b.Add(Kv.Key, Is->GetInstanceCount());
	// ---- animals inside (a barn's stalls, a coop's hens): a fence across the far half, its gate by the front; the floor's height
	// for their ground
	const TArray<TPair<FString, int32>> In = RDWF11Animals(Pt.Animals);
	if (In.Num() > 0)
	{
		const float Ys = Kind == TEXT("barn") ? FMath::Max(DoorY + 110.f, 0.f) : Mn.Y;      // (the stall's near side, off the doorway)
		const float Xg = Mx.X - 140.f;                                                       // (its front fence, the way in kept before it)
		// (a coop's hens in the back two fifths of it, the middle free to walk (PR #49's review: their area held the middle, where
		// the test walks and a hen now stops her))
		const float Xb = Kind == TEXT("barn") ? Xg - 20.f : Mn.X + (Mx.X - Mn.X) * 0.4f;
		const FVector2D SMin(Mn.X + 20.f, Ys + 20.f), SMax(Xb, Mx.Y - 20.f);
		if (SMax.X - SMin.X > 120.f && SMax.Y - SMin.Y > 120.f)
		{
			TArray<UStaticMesh*> Fm; WildPiecesOf(TEXT("paddock"), Fm);
			if (Fm.Num() == 0) WildPiecesOf(TEXT("fence"), Fm);
			UStaticMesh* F = Fm.Num() > 0 ? Fm[0] : nullptr;
			auto Line = [&](const FVector2D& A, const FVector2D& B)
			{
				if (!F) return;
				const double Len = FVector2D::Distance(A, B);
				const FBox Bx = F->GetBoundingBox();
				const bool bAlongY = Bx.GetSize().Y > Bx.GetSize().X;
				const float* Ks = WildPieceScale.Find(FName(*F->GetName()));
				const float Sc = (Ks ? *Ks : 1.f) * 0.8f;
				const double Piece_ = FMath::Max((bAlongY ? Bx.GetSize().Y : Bx.GetSize().X) * Sc, 50.0);
				const int32 N = FMath::Max(1, FMath::RoundToInt(Len / Piece_));
				const FVector2D Dir = (B - A).GetSafeNormal();
				const float Yl = FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X)) - (bAlongY ? 90.f : 0.f);
				const FVector Sc3 = bAlongY ? FVector(Sc, Sc * Len / (N * Piece_), Sc) : FVector(Sc * Len / (N * Piece_), Sc, Sc);
				const FQuat Q = FRotator(0.f, Yaw + Yl, 0.f).Quaternion();
				for (int32 K = 0; K < N; ++K)
				{
					const FVector2D Cp = A + Dir * ((K + 0.5) * Len / N);
					const FVector Off = Q.RotateVector(FVector(Bx.GetCenter().X, Bx.GetCenter().Y, 0.0) * Sc3) + FVector(0.0, 0.0, Bx.Min.Z * Sc3.Z);
					Mesh(F, FTransform(Q, At((float)Cp.X, (float)Cp.Y, 2.f) - Off, Sc3), true, nullptr);
				}
			};
			// (a barn's stall fenced off, its gate's gap of 1.3 m; a coop's hens keep to its back without a fence across its small
			// room (the first test's walk to a coop's middle met its fence))
			if (Kind == TEXT("barn"))
			{
				const float Gm = (Ys + Mx.Y) * 0.5f;
				Line(FVector2D(Mn.X, Ys), FVector2D(Xg, Ys));
				Line(FVector2D(Xg, Ys), FVector2D(Xg, Gm - 65.f)); Line(FVector2D(Xg, Gm + 65.f), FVector2D(Xg, Mx.Y));
				RecordWildShell19(Ri17, Rec.Batch, Snap19b);
			}
			const FVector2D Ctr = (SMin + SMax) * 0.5f, Half = (SMax - SMin) * 0.5f;
			const FVector PenAt = At(Ctr.X, Ctr.Y, 2.f);
			int32 Ai = -1;
			for (const TPair<FString, int32>& A : In)
			{
				++Ai;
				int32 Kd = -1;
				for (int32 K = 0; K < TownAnimals.Num(); ++K) if (TownAnimals[K].Mesh && TownAnimals[K].Name.ToString().Equals(A.Key, ESearchCase::IgnoreCase)) { Kd = K; break; }
				if (Kd < 0) continue;
				const FVector2D H = (Half - FVector2D(TownAnimals[Kd].HalfSize.X, TownAnimals[Kd].HalfSize.X)).ComponentMax(FVector2D(5.f, 5.f));
				FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				for (int32 K = 0, Nn = FMath::Min(A.Value, WildFarmAnimalsMax); K < Nn; ++K)
				{
					const FVector Av = PenAt + Rot.RotateVector(FVector(R.FRandRange(-H.X, H.X), R.FRandRange(-H.Y, H.Y), 0.f));
					const FRotator Yr(0.f, R.FRandRange(0.f, 360.f), 0.f);
					// (a stall's place: past the yard's (2048), its building's part and its kind's place in the stall)
					const int64 Key = FarmAnimalKey14(Rec, 2048 + PartIx * 8 + Ai, K);
					if (IsFarmAnimalKilled14(Key)) continue;          // (the list of 2026-11-16: killed in this game)
					ARDTownAnimal* An = GetWorld()->SpawnActor<ARDTownAnimal>(ARDTownAnimal::StaticClass(), FTransform(Yr, Av), Sp);
					if (!An) continue;
					An->FarmKey14 = Key;
					// (its ground the floor's height: a flat grid)
					An->bWildGround = true; An->PenYaw = Yaw;
					An->GroundGrid.Init(Base + 2.f, 4); An->GroundO = FVector2D(PenAt.X - 1000.f, PenAt.Y - 1000.f); An->GroundStep = 2000.f; An->GroundN = 2;
					An->Init(this, Kd, -1, PenAt, Half, HashCombine((uint32)P.Id, (uint32)(PartIx * 97 + K) * 2654435761u));
					C->Props.Add(An);
					Rec.Animals.Add(An);
					Rec.AnimalPens.Add(FVector4(PenAt.X, PenAt.Y, Half.X, Half.Y)); Rec.AnimalPenYaws.Add(Yaw);          // (the building's turn)
				}
			}
		}
	}
	// ---- its record: a house of the chunk (the houses' lines), its ground kept clear of plants
	ARDWildChunk::FHouse Hs; Hs.C = O; Hs.H = FVector2D(Hx - 30.f, Hy - 30.f); Hs.Yaw = Yaw; Hs.Doors = 1; Hs.Furniture = Furniture; Hs.bLit = true; Hs.FloorZ = Base + 2.f;
	Hs.Of = FString::Printf(TEXT("kit:%s"), *Kind.ToString());
	C->Houses.Add(Hs);
	WildClearRect(C, O, Yaw, FVector2D(Hx + 40.f, Hy + 40.f), &Rec);
	++Rec.Buildings;
	WildFarmBldLines.Add(FString::Printf(TEXT("fbld|%d|%s|%.0f|%.0f|%.0f|%d|%d|%.1f|%.0f|%.0f|%d|%d"), P.Id, *Kind.ToString(), O.X, O.Y, Base + 2.f, Nx, Ny, Yaw, DoorMid.X, DoorMid.Y, Furniture, Rec.Boxes - Box0));
}

// ================================================================================================ a farmstead of a design
void ARDDungeonGenerator::SpawnWildFarm11(ARDWildChunk* C, const FRDWildPlace& P, int32 Design)
{
	ReadFarmKilled14(P.Id);          // (the list of 2026-11-16: its animals killed in this game, read once)
	if (!C || !IsWildReady()) return;
	// (no designs on the level: the default, the one layout every farm had)
	static const FRDFarmDesign Fallback = RDWF11Default();
	const FRDFarmDesign& Dz = FarmDesigns.IsValidIndex(Design) ? FarmDesigns[Design] : Fallback;
	FRandomStream R((int32)FRDWildWorld::Hash(P.Id, 78, Wild->Seed));
	const FVector O = C->GetActorLocation();
	// (the buildings' lines of farms gone with their chunks, and of this one built before, dropped)
	{
		TSet<int32> Alive;
		for (const FRDWildFarmRec& F : WildFarms) if (F.Chunk.IsValid() && F.Id != P.Id) Alive.Add(F.Id);
		WildFarmBldLines.RemoveAll([&](const FString& L) { TArray<FString> F; L.ParseIntoArray(F, TEXT("|")); return F.Num() < 2 || !Alive.Contains(FCString::Atoi(*F[1])); });
		WildFarmPieces28.RemoveAll([&](const FRDFarmPiece28& F) { return !Alive.Contains(F.Farm); });          // (PR 9's records, as the lines)
	}
	// (the list of 2026-12-14's PR 9 (RDList28g.cpp): rd.Farms28 read once for the farm; its fences counted as laid, its layout gathered;
	// nothing of it draws from R, so with the switch 0 every draw and piece is as before)
	const bool bF28 = WildFarms28On();
	if (bF28 && !WildFarmyard28Set.IsValid()) RefreshWildFarms28();
	int32 Fence28N = 0;
	FRDFarmLayout28 L28;
	FRDWildFarmRec Rec; Rec.Id = P.Id; Rec.Name = P.Name; Rec.At = P.At; Rec.Yaw = P.Yaw; Rec.Chunk = C; Rec.Design = Design;
	Rec.Door0 = C->Doors.Num(); Rec.House0 = C->Houses.Num(); Rec.Clear0 = C->Clears.Num();
	Rec.Step0_29 = C->Steps29.Num(); Rec.Stair0_29 = C->Stairs29.Num();          // (the list of 2026-12-17, PR 4: its steps and flights, RDList29c.cpp)
	auto Keep = [&](UActorComponent* X) { if (X) Rec.Comps.Add(X); };
	auto ScaleOf = [&](const UStaticMesh* M) { const float* Ks = WildPieceScale.Find(FName(*M->GetName())); return Ks ? *Ks : 1.f; };
	// (a piece at a transform relative to the chunk's corner: an instance of the farm's batch of its mesh)
	auto Comp = [&](UStaticMesh* M, const FTransform& T, bool bCollide) -> bool
	{
		if (!M) return false;
		WildFarmInstance(C, Rec, M, FTransform(T.GetRotation(), T.GetTranslation() + O, T.GetScale3D()), bCollide, nullptr);
		return true;
	};
	auto Pick = [&](const FString& Prefix, const FString& Or) -> UStaticMesh*
	{
		TArray<UStaticMesh*> Ms; WildPiecesOf(Prefix, Ms);
		if (Ms.Num() == 0 && !Or.IsEmpty()) WildPiecesOf(Or, Ms);
		return Ms.Num() > 0 ? Ms[R.RandRange(0, Ms.Num() - 1)] : nullptr;
	};
	// one piece at a point of the farm's frame (metres): its box's middle and bottom on the point, sunk (cm at its scale)
	// (the list of 2026-12-17, PR 3 (RDList29b.cpp, rd.Croft29): a pile (hay, a woodpile, a trough) on the lowest ground under its footprint)
	bool bLowest29 = false;
	auto PutMesh = [&](UStaticMesh* M, float U, float V, float Yaw, float Sink = 10.f, bool bCollide = true) -> bool
	{
		if (!M) return false;
		const float Sc = ScaleOf(M);
		const FVector2D At = RDWF11At(P, U, V);
		extern float RDCroft29YardZ(const ARDDungeonGenerator*, const UStaticMesh*, const FVector2D&, float, float, float);
		const float Z0 = WildGroundZ(FVector(At.X * 100.0, At.Y * 100.0, 0.0));
		const float Z = bLowest29 ? RDCroft29YardZ(this, M, At, P.Yaw + Yaw, Sc, Z0) : Z0;
		const FQuat Q = FRotator(0.f, P.Yaw + Yaw, 0.f).Quaternion();
		const FVector Mid = M->GetBoundingBox().GetCenter();
		const FVector Off = Q.RotateVector(FVector(Mid.X, Mid.Y, 0.0) * Sc) + FVector(0.0, 0.0, M->GetBoundingBox().Min.Z * Sc);
		return Comp(M, FTransform(Q, FVector(At.X * 100.0, At.Y * 100.0, Z - Sink * Sc) - Off - O, FVector(Sc)), bCollide);
	};
	// a fence from A to B (the farm's frame, metres) of one mesh, end to end, stretched a little to fill it
	auto Fence = [&](const FVector2D& A, const FVector2D& B, UStaticMesh* M, float ScMul = 1.f)
	{
		if (!M) return;
		const FVector2D Wa = RDWF11At(P, A.X, A.Y), Wb = RDWF11At(P, B.X, B.Y);
		const double Len = FVector2D::Distance(Wa, Wb) * 100.0;
		if (Len < 30.0) return;
		const FBox Bx = M->GetBoundingBox();
		const FVector Ext = Bx.GetSize(), Mid = Bx.GetCenter();
		const bool bAlongY = Ext.Y > Ext.X;
		const float Sc = ScaleOf(M) * ScMul;
		const double Piece_ = FMath::Max((bAlongY ? Ext.Y : Ext.X) * Sc, 50.0);
		const int32 N = FMath::Max(1, FMath::RoundToInt(Len / Piece_));
		const double Stretch = Len / (N * Piece_);
		const FVector2D Dir = (Wb - Wa).GetSafeNormal();
		const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X)) - (bAlongY ? 90.f : 0.f);
		const FVector Sc3 = bAlongY ? FVector(Sc, Sc * Stretch, Sc) : FVector(Sc * Stretch, Sc, Sc);
		const FQuat Q = FRotator(0.f, Yaw, 0.f).Quaternion();
		const int32 Fn = Fence28N++;
		// (PR 9: each piece recorded for the tests, whole or not (with rd.Farms28 0 every piece whole, laid as before))
		auto Record28 = [&](UInstancedStaticMeshComponent* Is, uint8 State, const FVector& AtW)
		{
			FRDFarmPiece28 Fp; Fp.Farm = P.Id; Fp.Use = FName(TEXT("fence")); Fp.Design = M->GetFName();
			Fp.Comp = Is; Fp.Index = Is ? Is->GetInstanceCount() - 1 : -1; Fp.State = State; Fp.At = AtW; Fp.RadiusM = (float)(Piece_ / 200.0);
			WildFarmPieces28.Add(MoveTemp(Fp));
		};
		for (int32 K = 0; K < N; ++K)
		{
			const FVector2D Cp = Wa + Dir * ((K + 0.5) * Len / N / 100.0);
			const float Z = WildGroundZ(FVector(Cp.X * 100.0, Cp.Y * 100.0, 0.0));
			const FVector Off = Q.RotateVector(FVector(Mid.X, Mid.Y, 0.0) * Sc3) + FVector(0.0, 0.0, Bx.Min.Z * Sc3.Z);
			const FVector AtW(Cp.X * 100.0, Cp.Y * 100.0, Z);
			float Lean = 0.f;
			const int32 St28 = bF28 ? WildFence28(P.Id, Fn, K, ScMul < 0.95f, Lean) : 0;
			if (St28 == 0)
			{
				// (as Comp lays it, the same sums in the same order: the chunk's corner taken off and added back, the batch of its mesh)
				const FTransform T0(Q, FVector(Cp.X * 100.0, Cp.Y * 100.0, Z - 8.f * Sc) - Off - O, Sc3);
				Record28(WildFarmInstance(C, Rec, M, FTransform(T0.GetRotation(), T0.GetTranslation() + O, T0.GetScale3D()), true, nullptr), 0, AtW);
				continue;
			}
			if (St28 == 3) { Record28(nullptr, 3, AtW); continue; }          // (a section gone: its gap)
			// (leaning or fallen: turned about the line along its foot (its box's bottom middle), that line kept on the ground; a fallen one
			// lies beside its line on the lower of the ground there and where its top falls, lifted by half its depth, with no collision)
			const FVector Ax(Dir.X, Dir.Y, 0.0);
			const FQuat Q2 = FQuat(Ax, FMath::DegreesToRadians(Lean)) * Q;
			const FVector Foot = Q2.RotateVector(FVector(Mid.X, Mid.Y, Bx.Min.Z) * Sc3);
			FVector Target(Cp.X * 100.0, Cp.Y * 100.0, Z - 8.f * Sc);
			if (St28 == 2)
			{
				const FVector Up = Q2.RotateVector(FVector::UpVector);
				const double Hh = Ext.Z * Sc3.Z * 0.5;
				const float Zf = WildGroundZ(FVector(Target.X + Up.X * Hh, Target.Y + Up.Y * Hh, 0.0));
				const double Depth = (bAlongY ? Ext.X * Sc3.X : Ext.Y * Sc3.Y);
				Target.Z = FMath::Min(Z, Zf) + Depth * 0.5 * FMath::Abs(FMath::Sin(FMath::DegreesToRadians(Lean))) - 2.0;
			}
			UInstancedStaticMeshComponent* Is = WildFarmInstance(C, Rec, M, FTransform(Q2, Target - Foot, Sc3), St28 == 1, nullptr);
			Record28(Is, (uint8)St28, AtW);
		}
	};
	// (the side of a rectangle that faces the farm's middle: its gate's; 0 -U, 1 +U, 2 -V, 3 +V)
	auto GateSide = [](float U, float V) { return FMath::Abs(U) > FMath::Abs(V) ? (U > 0.f ? 0 : 1) : (V > 0.f ? 2 : 3); };
	// a fenced rectangle (middle u, v; half sizes, metres); the sides in Mask drawn, a gate's gap in the side Gate
	auto PenRect = [&](float U, float V, float Hu, float Hv, float Gap, int32 Gate, uint32 Mask, UStaticMesh* M, float ScMul = 1.f)
	{
		const FVector2D A(U - Hu, V - Hv), B(U + Hu, V - Hv), Cc(U + Hu, V + Hv), D(U - Hu, V + Hv);
		const FVector2D Ends[4][2] = { { A, D }, { B, Cc }, { A, B }, { D, Cc } };
		for (int32 S = 0; S < 4; ++S)
		{
			if (!(Mask & (1u << S))) continue;
			const FVector2D S0 = Ends[S][0], S1 = Ends[S][1];
			if (S == Gate)
			{
				const FVector2D Mm = (S0 + S1) * 0.5f, Dd = (S1 - S0).GetSafeNormal();
				Fence(S0, Mm - Dd * (Gap * 0.5f), M, ScMul); Fence(Mm + Dd * (Gap * 0.5f), S1, M, ScMul);
				++Rec.FenceGap;
			}
			else Fence(S0, S1, M, ScMul);
		}
	};
	// a round pen: ten segments, the one facing the farm's middle its gate
	auto PenRound = [&](float U, float V, float Rr, UStaticMesh* M)
	{
		const float Face = FMath::RadiansToDegrees(FMath::Atan2(-V, -U));
		for (int32 K = 0; K < 10; ++K)
		{
			const float A0 = Face + 18.f + 36.f * K, A1 = A0 + 36.f;
			if (K == 9) { ++Rec.FenceGap; continue; }
			Fence(FVector2D(U + Rr * FMath::Cos(FMath::DegreesToRadians(A0)), V + Rr * FMath::Sin(FMath::DegreesToRadians(A0))),
			      FVector2D(U + Rr * FMath::Cos(FMath::DegreesToRadians(A1)), V + Rr * FMath::Sin(FMath::DegreesToRadians(A1))), M);
		}
	};
	// animals of one kind in a rectangle (the farm's frame), on the ground under it (a height grid taken once)
	auto Animals = [&](const FString& KindName, int32 Count, float U, float V, float Hu, float Hv, uint32 Salt)
	{
		int32 Kd = -1;
		for (int32 K = 0; K < TownAnimals.Num(); ++K) if (TownAnimals[K].Mesh && TownAnimals[K].Name.ToString().Equals(KindName, ESearchCase::IgnoreCase)) { Kd = K; break; }
		if (Kd < 0) return;
		const FRDTownAnimalDef& D = TownAnimals[Kd];
		const int32 N = FMath::Clamp(Count, 1, WildFarmAnimalsMax);
		const FVector2D Mid = RDWF11At(P, U, V);
		const FVector PenAt(Mid.X * 100.0, Mid.Y * 100.0, WildGroundZ(FVector(Mid.X * 100.0, Mid.Y * 100.0, 0.0)));
		const FVector2D Half(Hu * 100.f - 40.f, Hv * 100.f - 40.f);
		const FVector2D H = (Half - FVector2D(D.HalfSize.X, D.HalfSize.X)).ComponentMax(FVector2D(5.f, 5.f));
		if (Rec.PenHalf.IsZero()) { Rec.PenAt = PenAt; Rec.PenHalf = Half; Rec.PenYaw = P.Yaw; }
		const float Rg = FMath::Sqrt(FMath::Square(Hu) + FMath::Square(Hv)) * 100.f + 100.f;
		constexpr int32 Gn = 6;
		TArray<float> Grid; Grid.SetNumUninitialized(Gn * Gn);
		const FVector2D G0(PenAt.X - Rg, PenAt.Y - Rg); const float Gs = 2.f * Rg / (Gn - 1);
		for (int32 I = 0; I < Gn; ++I) for (int32 J = 0; J < Gn; ++J) Grid[I * Gn + J] = WildGroundZ(FVector(G0.X + I * Gs, G0.Y + J * Gs, 0.0));
		FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		for (int32 K = 0; K < N; ++K)
		{
			FVector At = PenAt + FRotator(0.f, P.Yaw, 0.f).RotateVector(FVector(R.FRandRange(-H.X, H.X), R.FRandRange(-H.Y, H.Y), 0.f));
			At.Z = WildGroundZ(At);
			// (its yaw drawn as before, after its place; then, killed in this game, it is not laid (the list of 2026-11-16: its draws made,
			// so the others keep their places); its key from its pen's place in the farm (the pen's salt) and its index in the pen, so that
			// no other pen's or kind's absence moves it (PR #85's review: a running count did))
			const FRotator Yr(0.f, R.FRandRange(0.f, 360.f), 0.f);
			const int64 Key = FarmAnimalKey14(Rec, (int32)(Salt - 11u), K);
			if (IsFarmAnimalKilled14(Key)) continue;
			ARDTownAnimal* A = GetWorld()->SpawnActor<ARDTownAnimal>(ARDTownAnimal::StaticClass(), FTransform(Yr, At), Sp);
			if (!A) continue;
			A->FarmKey14 = Key;
			A->bWildGround = true; A->PenYaw = P.Yaw;
			A->GroundGrid = Grid; A->GroundO = G0; A->GroundStep = Gs; A->GroundN = Gn;
			A->Init(this, Kd, -1, PenAt, Half, HashCombine((uint32)P.Id, Salt + (uint32)K * 2654435761u));
			C->Props.Add(A);
			Rec.Animals.Add(A);
			Rec.AnimalPens.Add(FVector4(PenAt.X, PenAt.Y, Half.X, Half.Y)); Rec.AnimalPenYaws.Add(P.Yaw);
		}
	};
	// ---- the parts, in the design's order
	FVector2D PenGate = FVector2D(1e9f, 1e9f), WellAt = PenGate, HouseDoor = PenGate, BarnDoor = PenGate;
	FVector HouseDoorPt = FVector::ZeroVector, HouseInPt = FVector::ZeroVector, HouseOut14 = FVector::ForwardVector;
	float PenGateYaw = 0.f;
	for (int32 Pi = 0; Pi < Dz.Parts.Num(); ++Pi)
	{
		const FRDFarmPart& Pt = Dz.Parts[Pi];
		const FString K = Pt.Kind.ToString();
		if (K == TEXT("house") || K == TEXT("barn") || K == TEXT("shed") || K == TEXT("coop") || K == TEXT("granary"))
		{
			const int32 Steps0_29 = C->Steps29.Num();          // (the list of 2026-12-17, PR 4: this building's own steps from here, RDList29c.cpp)
			WildKitBuilding(C, P, Pt, Pi, Rec);
			// (where its door is, for the family's places: 1.8 m before the +X wall, at the door's place across it (PR #49's review))
			const float Hx = FMath::Clamp(Pt.Nx, 2, 6) * TileSize * 0.5f / 100.f, Dy = RDWF11DoorY(Pt.Kind, Pt.Ny, TileSize) / 100.f;
			const FVector2D Fw(FMath::Cos(FMath::DegreesToRadians(Pt.Yaw)), FMath::Sin(FMath::DegreesToRadians(Pt.Yaw))), Sd(-Fw.Y, Fw.X);
			const FVector2D Door = FVector2D(Pt.U, Pt.V) + Fw * (Hx + 1.8f) + Sd * Dy;
			// (PR 9: its footprint, kind and door for the troughs, manure and groups)
			L28.Blds.Add(FVector4(Pt.U, Pt.V, Hx, FMath::Clamp(Pt.Ny, 2, 6) * TileSize * 0.5f / 100.f)); L28.BldYaw.Add(Pt.Yaw); L28.BldKind.Add(Pt.Kind); L28.Doors.Add(Door);
			if (K == TEXT("house") && HouseDoor.X > 1e8f)
			{
				HouseDoor = Door;
				// (outside its door on the ground, and inside it on the floor (2 m in), for the family's evening)
				const FVector2D Dw = RDWF11At(P, Door.X, Door.Y), Iw = RDWF11At(P, Door.X - Fw.X * 3.8f, Door.Y - Fw.Y * 3.8f);
				HouseDoorPt = FVector(Dw.X * 100.0, Dw.Y * 100.0, WildGroundZ(FVector(Dw.X * 100.0, Dw.Y * 100.0, 0.0)));
				HouseInPt = FVector(Iw.X * 100.0, Iw.Y * 100.0, Rec.HouseFloor14);
				HouseOut14 = FVector(Fw.X, Fw.Y, 0.f);
				{ const FVector2D Ow29 = RDWF11At(P, Door.X, Door.Y) - RDWF11At(P, Door.X - Fw.X, Door.Y - Fw.Y); HouseDoorPt = WildStairFoot29(C, HouseDoorPt, FVector(Ow29.X, Ow29.Y, 0.f), Steps0_29); }          // (the list of 2026-12-17, PR 4: past its flight's foot (the way out turned by the farm's yaw), RDList29c.cpp)
			}
			if (K == TEXT("barn") && BarnDoor.X > 1e8f) BarnDoor = Door;
		}
		else if (K == TEXT("pen"))
		{
			UStaticMesh* M = Pick(TEXT("paddock"), TEXT("fence"));
			const TArray<TPair<FString, int32>> Ak = RDWF11Animals(Pt.Animals);
			// (PR 9: the pen for its trough and manure: a round one's half v < 0, its gate facing the middle; a double one's side + 4:
			// a gate in each half's side, at U -/+ Hu/2 (PR #270's review: recorded at the middle, the real gates 3 m from it))
			{
				const int32 G28 = GateSide(Pt.U, Pt.V);
				const bool bDouble28 = Pt.Shape == 1 && Ak.Num() >= 2;
				L28.Pens.Add(FVector4(Pt.U, Pt.V, Pt.Hu, Pt.Shape == 2 ? -1.f : Pt.Hv));
				L28.PenGate.Add(Pt.Shape == 2 ? -1 : bDouble28 ? 4 + (G28 < 2 ? 2 + (Pt.V > 0.f ? 0 : 1) : G28) : G28);
			}
			if (Pt.Shape == 2)
			{
				// (round: the animals in the square inside it)
				PenRound(Pt.U, Pt.V, Pt.Hu, M);
				for (int32 J = 0; J < Ak.Num(); ++J) Animals(Ak[J].Key, Ak[J].Value, Pt.U, Pt.V, Pt.Hu * 0.68f, Pt.Hu * 0.68f, 11u + 31u * Pi + J);
			}
			else if (Pt.Shape == 1 && Ak.Num() >= 2)
			{
				// (two side by side along U, each its kind and its own gate; their middle fence once)
				const int32 G = GateSide(Pt.U, Pt.V);
				const int32 Gd = G < 2 ? 2 + (Pt.V > 0.f ? 0 : 1) : G;      // (a gate in each half's side toward the middle)
				PenRect(Pt.U - Pt.Hu * 0.5f, Pt.V, Pt.Hu * 0.5f, Pt.Hv, 2.2f, Gd, 0xF, M);
				PenRect(Pt.U + Pt.Hu * 0.5f, Pt.V, Pt.Hu * 0.5f, Pt.Hv, 2.2f, Gd, 0xF & ~1u, M);
				Animals(Ak[0].Key, Ak[0].Value, Pt.U - Pt.Hu * 0.5f, Pt.V, Pt.Hu * 0.5f, Pt.Hv, 11u + 31u * Pi);
				Animals(Ak[1].Key, Ak[1].Value, Pt.U + Pt.Hu * 0.5f, Pt.V, Pt.Hu * 0.5f, Pt.Hv, 12u + 31u * Pi);
			}
			else
			{
				PenRect(Pt.U, Pt.V, Pt.Hu, Pt.Hv, 2.4f, GateSide(Pt.U, Pt.V), 0xF, M);
				for (int32 J = 0; J < Ak.Num(); ++J) Animals(Ak[J].Key, Ak[J].Value, Pt.U, Pt.V, Pt.Hu, Pt.Hv, 11u + 31u * Pi + J);
			}
			if (PenGate.X > 1e8f)
			{
				// (outside the gate the pen has: a round one's facing the middle, a double one's on its first half's side (PR #49's
				// review: the farmwife stood at a closed end), a single one's on its side toward the middle)
				const float Rr = Pt.Shape == 2 ? Pt.Hu : 0.f;
				const bool bDouble = Pt.Shape == 1 && Ak.Num() >= 2;
				const int32 G0 = GateSide(Pt.U, Pt.V);
				const int32 G = bDouble ? (G0 < 2 ? 2 + (Pt.V > 0.f ? 0 : 1) : G0) : G0;
				const FVector2D Mid(bDouble ? Pt.U - Pt.Hu * 0.5f : Pt.U, Pt.V);
				const float Hu = bDouble ? Pt.Hu * 0.5f : Pt.Hu;
				const FVector2D Gp = Pt.Shape == 2 ? FVector2D(Pt.U, Pt.V) - FVector2D(Pt.U, Pt.V).GetSafeNormal() * (Rr + 1.1f)
					: Mid + (G == 0 ? FVector2D(-Hu - 1.1f, 0.f) : G == 1 ? FVector2D(Hu + 1.1f, 0.f) : G == 2 ? FVector2D(0.f, -Pt.Hv - 1.1f) : FVector2D(0.f, Pt.Hv + 1.1f));
				PenGate = Gp; PenGateYaw = FMath::RadiansToDegrees(FMath::Atan2(Mid.Y - Gp.Y, Mid.X - Gp.X));
			}
		}
		else if (K == TEXT("garden"))
		{
			// (a low fence round beds of the town's crops (Town.CropN), its harvest by the gate (F))
			UStaticMesh* M = Pick(TEXT("paddock"), TEXT("fence"));
			const int32 G = GateSide(Pt.U, Pt.V);
			L28.Pens.Add(FVector4(Pt.U, Pt.V, Pt.Hu, Pt.Hv)); L28.PenGate.Add(-2 - G);          // (PR 9: a garden, no trough; its gate's side)
			PenRect(Pt.U, Pt.V, Pt.Hu, Pt.Hv, 1.4f, G, 0xF, M, 0.7f);
			TArray<int32> Crops;
			for (const TCHAR Ch : Pt.Variant) if (Ch >= TEXT('1') && Ch <= TEXT('6')) Crops.AddUnique(Ch - TEXT('1'));
			if (Crops.Num() == 0) Crops.Add(0);
			FString Loot;
			const float Rows = FMath::Max(1, FMath::FloorToInt((Pt.Hv * 2.f - 0.8f) / 0.8f));
			for (int32 Ci = 0; Ci < Crops.Num(); ++Ci)
			{
				const FRDPiece* Cp = Piece(FName(*FString::Printf(TEXT("Town.Crop%d"), Crops[Ci] + 1)));
				if (!Cp || !Cp->Mesh) continue;
				UInstancedStaticMeshComponent* Is = NewObject<UInstancedStaticMeshComponent>(C);
				Is->SetStaticMesh(Cp->Mesh);
				if (Cp->Material) Is->SetMaterial(0, Cp->Material);
				Is->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				Is->SetupAttachment(C->Ground);
				Is->RegisterComponent();
				Keep(Is);
				// (its rows: the bed's rows shared out among the crops)
				for (int32 Rw = 0; Rw < (int32)Rows; ++Rw)
				{
					if (Rw % Crops.Num() != Ci) continue;
					const float Vr = Pt.V - Pt.Hv + 0.6f + Rw * 0.8f;
					for (float Ur = Pt.U - Pt.Hu + 0.6f; Ur < Pt.U + Pt.Hu - 0.5f; Ur += 0.6f)
					{
						const FVector2D W = RDWF11At(P, Ur, Vr);
						const FVector Wp(W.X * 100.0, W.Y * 100.0, WildGroundZ(FVector(W.X * 100.0, W.Y * 100.0, 0.0)));
						Is->AddInstance(Cp->Adjust * FTransform(FRotator(0.f, R.FRandRange(0.f, 360.f), 0.f), Wp), true);
					}
				}
				if (TownCropItems.IsValidIndex(Crops[Ci]) && !TownCropItems[Crops[Ci]].IsNone())
					Loot += FString::Printf(TEXT("%s%s|2|3|1"), Loot.IsEmpty() ? TEXT("") : TEXT(";"), *TownCropItems[Crops[Ci]].ToString());
			}
			const FVector2D Mid = RDWF11At(P, Pt.U, Pt.V);
			WildClearRect(C, FVector(Mid.X * 100.0, Mid.Y * 100.0, WildGroundZ(FVector(Mid.X * 100.0, Mid.Y * 100.0, 0.0))), P.Yaw, FVector2D(Pt.Hu * 100.f, Pt.Hv * 100.f), &Rec);
			// (the harvest: F by the gate, outside it)
			const FVector2D Gp = FVector2D(Pt.U, Pt.V) + (G == 0 ? FVector2D(-Pt.Hu - 0.7f, 0.f) : G == 1 ? FVector2D(Pt.Hu + 0.7f, 0.f) : G == 2 ? FVector2D(0.f, -Pt.Hv - 0.7f) : FVector2D(0.f, Pt.Hv + 0.7f));
			const FVector2D Gw = RDWF11At(P, Gp.X, Gp.Y);
			const FVector GateW(Gw.X * 100.0, Gw.Y * 100.0, WildGroundZ(FVector(Gw.X * 100.0, Gw.Y * 100.0, 0.0)) + 40.f);
			AddWildBox(C, NAME_None, FTransform(FRotator(0.f, P.Yaw, 0.f), GateW), FName(TEXT("garden")), RDWF11Key(P.Id, Rec.Boxes), Loot, &Rec, &GateW);
		}
		else
		{
			// (a yard thing: the wild pieces of its name)
			const FString Or = K == TEXT("trough") ? FString(TEXT("hay")) : K == TEXT("woodpile") ? FString(TEXT("log")) : FString();
			const float Sink = K == TEXT("scarecrow") ? 15.f : K == TEXT("woodpile") ? 3.f : K == TEXT("trough") || K == TEXT("hay") ? 5.f : 10.f;
			L28.Things.Add(FVector(Pt.U, Pt.V, K == TEXT("cart") ? 2.6f : 1.6f));          // (PR 9: kept clear of the groups)
			bLowest29 = K == TEXT("hay") || K == TEXT("woodpile") || K == TEXT("trough");
			const bool bPut = PutMesh(Pick(K, Or), Pt.U, Pt.V, Pt.Yaw, Sink);
			bLowest29 = false;
			if (bPut && K == TEXT("well")) WellAt = FVector2D(Pt.U, Pt.V);
		}
	}
	// (PR 9, RDList28g.cpp: the troughs and manure by the pens and barns, the farmyard groups at the yard's edge and the field gates; their
	// clears among the farm's own)
	if (bF28) LayWildFarm28(C, P, Rec, L28);
	Rec.Door1 = C->Doors.Num(); Rec.House1 = C->Houses.Num(); Rec.Clear1 = C->Clears.Num();
	Rec.Step1_29 = C->Steps29.Num(); Rec.Stair1_29 = C->Stairs29.Num();
	// ---- the family (the old layout's): the farmer at a sown plot's edge, the farmwife at the first pen's gate, a farmhand before
	// the barn's door, a child by the well (or the house's door)
	TArray<int32> Men, Women, Kids;
	WildBodyPools15(Men, Women, Kids);
	FVector2D TendAt = RDWF11At(P, 36.f, 0.f); float TendYaw = P.Yaw;
	{
		const float Fw0 = Wild->FarmWeight(P.At.X, P.At.Y);
		for (int32 K = 0; K < 8; ++K)
		{
			const float A = FMath::DegreesToRadians(P.Yaw + 45.f * K);
			const FVector2D Dd(FMath::Cos(A), FMath::Sin(A));
			FRDWFarm Fm; Wild->FarmAt(P.At.X + Dd.X * 38.0, P.At.Y + Dd.Y * 38.0, Fw0, Fm);
			if (Fm.Kind == 2 && Fm.Crop >= 0 && Fm.Field > 0.6f) { TendAt = P.At + Dd * 35.5f; TendYaw = FMath::RadiansToDegrees(A); break; }
		}
	}
	auto Facing = [&](const FVector2D& From, const FVector2D& To) { return FMath::RadiansToDegrees(FMath::Atan2(To.Y - From.Y, To.X - From.X)); };
	const FVector2D Yard = RDWF11At(P, 0.f, 0.f);
	auto Local = [&](const FVector2D& UV, const FVector2D& Or) { return UV.X > 1e8f ? Or : RDWF11At(P, UV.X, UV.Y); };
	const FVector2D WifeAt = Local(PenGate, RDWF11At(P, -6.f, -6.f));
	const FVector2D HandAt = Local(BarnDoor, RDWF11At(P, 6.f, 6.f));
	const FVector2D KidAt = WellAt.X < 1e8f ? RDWF11At(P, WellAt.X + 1.4f, WellAt.Y + 1.2f) : Local(HouseDoor + FVector2D(1.5f, 1.5f), RDWF11At(P, 4.f, -4.f));
	struct FWho { const TCHAR* Role; int32 Body; FVector2D At; float Yaw; const TCHAR* Work; const TCHAR* Prop; };
	const FWho Family[] = {
		{ TEXT("farmer"), 0, TendAt, TendYaw, TEXT("Tend"), nullptr },
		{ TEXT("farmwife"), 1, WifeAt, PenGate.X < 1e8f ? P.Yaw + PenGateYaw : Facing(WifeAt, Yard), TEXT("Scatter"), TEXT("Bowl") },
		{ TEXT("farmhand"), 0, HandAt, Facing(HandAt, Yard), TEXT("Talk"), nullptr },
		{ TEXT("child"), 2, KidAt, Facing(KidAt, Yard), nullptr, nullptr } };
	const bool bHand = R.FRand() < 0.67f, bKid = R.FRand() < 0.5f;
	FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	for (int32 K = 0; K < UE_ARRAY_COUNT(Family); ++K)
	{
		const FWho& Wh = Family[K];
		if ((K == 2 && !bHand) || (K == 3 && !bKid)) continue;
		const TArray<int32>& Pool = Wh.Body == 2 ? Kids : Wh.Body == 1 ? Women : Men;
		if (Pool.Num() == 0) continue;
		const int32 D = Pool[(int32)(FRDWildWorld::Hash(P.Id, 300 + K, Wild->Seed) % (uint32)Pool.Num())];
		const FVector At(Wh.At.X * 100.0, Wh.At.Y * 100.0, WildGroundZ(FVector(Wh.At.X * 100.0, Wh.At.Y * 100.0, 0.0)) + 92.f);
		ARDTownsfolk* T = GetWorld()->SpawnActor<ARDTownsfolk>(ARDTownsfolk::StaticClass(), FTransform(FRotator(0, Wh.Yaw, 0), At), Sp);
		if (!T) continue;
		T->Init(this, nullptr, D, At, Wh.Yaw, 0.f, HashCombine((uint32)P.Id, (uint32)K * 7919u));
		T->SetTitle(FString::Printf(TEXT("%s of %s"), Wh.Role, *P.Name));
		// (the list of 2026-11-16's seventh phase: home in the farmhouse at night, its own bed if there is one)
		if (bTables14 && HouseDoor.X < 1e8f) SetWildFarmFolkHome14(T, Rec, HouseDoorPt, HouseInPt, Rec.Folk.Num());
		if (Wh.Work) T->SetStandWork(Wh.Work, Wh.Prop ? FName(Wh.Prop) : NAME_None);
		for (const FString& L : WildFarmLines)
		{
			FString Who, Line;
			if (!L.Split(TEXT("|"), &Who, &Line)) continue;
			if (Who == Wh.Role || Who == TEXT("any")) T->OwnLines.Add(Line.Replace(TEXT("{farm}"), *P.Name));
		}
		C->Props.Add(T);
		Rec.Folk.Add(T);
		KeepWildFolk14(T, WildFolkKey14(0, P.Id, K));          // (the list of 2026-11-16's eighth phase: killed in this game, it lies dead)
	}
	WildFarms.RemoveAll([](const FRDWildFarmRec& F) { return !F.Chunk.IsValid(); });
	WildFarms.RemoveAll([&](const FRDWildFarmRec& F) { return F.Id == P.Id; });
	UE_LOG(LogRDWildFarm11, Log, TEXT("RDWILD farmstead %s (%d) design %d (%s): %d buildings, %d containers, %d props, %d animals, %d folk"), *P.Name, P.Id, Design, *Dz.Name.ToString(),
		Rec.Buildings, Rec.Boxes, Rec.Props, Rec.Animals.Num(), Rec.Folk.Num());
	WildFarms.Add(MoveTemp(Rec));
}

// ================================================================================================ tests
int32 ARDDungeonGenerator::SpawnFarmDesignAt(int32 Design, float Xm, float Ym, float Yaw)
{
	if (!IsWildReady() || !FarmDesigns.IsValidIndex(Design)) return 0;
	// (the loaded chunk the point is in)
	ARDWildChunk* C = nullptr;
	for (const auto& Kv : WildChunks)
	{
		ARDWildChunk* K = Kv.Value;
		if (!IsValid(K) || K->bMaking) continue;
		const FVector L = K->GetActorLocation();
		if (Xm * 100.f >= L.X && Xm * 100.f < L.X + WildChunkM * 100.f && Ym * 100.f >= L.Y && Ym * 100.f < L.Y + WildChunkM * 100.f) { C = K; break; }
	}
	if (!C) return 0;
	FRDWildPlace P; P.Id = FRDWildWorld::FarmIdBase + 0x0FFFFF - Design; P.Kind = TEXT("farmstead"); P.Name = FString::Printf(TEXT("Test Farm %d"), Design);
	P.At = FVector2D(Xm, Ym); P.Yaw = Yaw;
	RemoveWildFarm(P.Id);
	SpawnWildFarm11(C, P, Design);
	return P.Id;
}

bool ARDDungeonGenerator::RemoveWildFarm(int32 Id)
{
	const int32 I = WildFarms.IndexOfByPredicate([&](const FRDWildFarmRec& F) { return F.Id == Id; });
	if (I < 0) return false;
	FRDWildFarmRec& F = WildFarms[I];
	// (the list of 2026-11-26's eighth phase: its buildings' records go with it (PR #144's review: a removed design left a room to walk into))
	for (int32 K = WildBlds17.Num() - 1; K >= 0; --K) if (WildBlds17[K].Farm == Id) RemoveWildRoom17(K);
	if (ARDWildChunk* C = F.Chunk.Get(); IsValid(C))
	{
		// (its ranges in the chunk's lists, last first: they were added together, nothing of another farm between them)
		if (F.Clear1 <= C->Clears.Num() && F.Clear0 < F.Clear1) C->Clears.RemoveAt(F.Clear0, F.Clear1 - F.Clear0);
		if (F.House1 <= C->Houses.Num() && F.House0 < F.House1) C->Houses.RemoveAt(F.House0, F.House1 - F.House0);
		if (F.Door1 <= C->Doors.Num() && F.Door0 < F.Door1) C->Doors.RemoveAt(F.Door0, F.Door1 - F.Door0);
		// (the list of 2026-12-17, PR 4: its step cubes and flights (PR #288's review: left, a design laid after it at the same spot found them))
		if (F.Step1_29 <= C->Steps29.Num() && F.Step0_29 < F.Step1_29) C->Steps29.RemoveAt(F.Step0_29, F.Step1_29 - F.Step0_29);
		if (F.Stair1_29 <= C->Stairs29.Num() && F.Stair0_29 < F.Stair1_29) C->Stairs29.RemoveAt(F.Stair0_29, F.Stair1_29 - F.Stair0_29);
		// (the ranges of the chunk's other farms after it move down with what was taken out (PR #49's review))
		for (FRDWildFarmRec& O : WildFarms)
		{
			if (&O == &F || O.Chunk.Get() != C) continue;
			auto Shift = [](int32& A, int32& B, int32 A0, int32 B0) { const int32 N = B0 - A0; if (N > 0 && A >= B0) { A -= N; B -= N; } };
			Shift(O.Clear0, O.Clear1, F.Clear0, F.Clear1); Shift(O.House0, O.House1, F.House0, F.House1); Shift(O.Door0, O.Door1, F.Door0, F.Door1);
			Shift(O.Step0_29, O.Step1_29, F.Step0_29, F.Step1_29); Shift(O.Stair0_29, O.Stair1_29, F.Stair0_29, F.Stair1_29);
		}
		// (the list of 2026-11-20: its hearth's crackle goes with its fire (PR #98's review))
		for (const TWeakObjectPtr<UActorComponent>& W : F.Comps)
			if (const UNiagaraComponent* N = Cast<UNiagaraComponent>(W.Get())) { const FVector L = N->GetComponentLocation(); C->HearthPoints15.RemoveAll([&L](const FVector& H) { return FVector::Dist2D(H, L) < 60.f; }); }
		extern void RDDestroyPiece29(UActorComponent*);          // (the list of 2026-12-17, PR 3's review: a piece with its hidden box)
		for (const TWeakObjectPtr<UActorComponent>& W : F.Comps) if (UActorComponent* X = W.Get()) RDDestroyPiece29(X);
		C->Stations14.RemoveAll([&F](const ARDWildChunk::FStation14& S) { return S.Owner == F.Id; });          // (its oven)
		C->PlaceProps.RemoveAll([](const TObjectPtr<UStaticMeshComponent>& S) { return !IsValid(S) || S->IsBeingDestroyed(); });
		for (const TWeakObjectPtr<ARDTownAnimal>& A : F.Animals) if (A.IsValid()) { C->Props.Remove(A.Get()); A->Destroy(); }
		for (const TWeakObjectPtr<ARDTownsfolk>& T : F.Folk) if (T.IsValid()) { C->Props.Remove(T.Get()); T->Destroy(); }
	}
	const FString Pre = FString::Printf(TEXT("fbld|%d|"), Id);
	WildFarmBldLines.RemoveAll([&](const FString& L) { return L.StartsWith(Pre); });
	WildFarms.RemoveAt(I);
	return true;
}

TArray<FString> ARDDungeonGenerator::GetWildBoxLines() const
{
	TArray<FString> Out;
	const URDGameInstance* GI = URDGameInstance::Of(this);
	for (const auto& Kv : WildChunks)
	{
		const ARDWildChunk* C = Kv.Value;
		if (!IsValid(C)) continue;
		for (const ARDWildChunk::FDoor& D : C->Doors)
			if (D.bBox) Out.Add(FString::Printf(TEXT("box|%s|%.0f|%.0f|%.0f|%.2f|%d|%lld|%d"), *D.Kind.ToString(), D.At.X, D.At.Y, D.At.Z, D.Alpha, IsWildKeyKept14(D.Key) ? 1 : 0, D.Key,
				IsWildBoxLocked14(D.Kind, D.Key) ? 1 : 0));          // (the ninth phase: locked)
	}
	for (const FRDWildFarmRec& F : WildFarms) if (F.Chunk.IsValid()) Out.Add(FString::Printf(TEXT("farm11|%d|%d|%d|%d"), F.Id, F.Design, F.Buildings, F.Boxes));
	for (const FString& L : WildFarmBldLines) Out.Add(L);
	return Out;
}
