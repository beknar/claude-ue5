// The list of 2026-12-11 (docs/improvements27.txt), PR 4 (docs/improvements27_plan.md): a save keeps the dungeon as it was, and the save
// cards say the tier.
//  - the doors: every set's doors kept with the dungeon (FRDDungeonSave::Doors27) and laid again as they stood when the set is built
//    (OnSetBuilt27), a set unbuilt in play keeping its own until then (NoteSetGone27);
//  - the maps: the sets she had are listed (Built27); as the level opens each one's map is made again from its plan alone (its seed:
//    ARDSection::PlanMap27, as the tiers' census plans a set without building it), its rooms seen marked from the keep, a set or more a
//    frame (Tick27d). Nothing is built for it: a set's plan is a pure function of its place and seed, and its rooms and hallways are
//    what the maps draw; its doors, chests and torches come when it is built, as for a set unloaded;
//  - the table pickups by what and where (the set, the place to 10 cm, the item), not their index; the table food by its set's seed
//    and its place in the set; a save made before them read by its indexes until the set is built again;
//  - her place: a save made in a dungeon's level puts her back where she was, once her set is built;
//  - the tier: each save keeps GrowthTier() (URDSaveGame::Tier27), a save made before it has it read from its own game's tiers; the cards
//    take their name, place and date from the menu line's own fields (a place with a comma was cut at its first ", ").
// Switches: rd.KeepDoors27, rd.KeepMap27, rd.KeepTaken27, rd.KeepPlace27 (1 by default; 0 the rule of before).
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDGameInstance.h"
#include "RD/RDSave.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/StaticMeshComponent.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Engine/World.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList27d, Log, All);

static TAutoConsoleVariable<int32> CVarRDKeepDoors27(TEXT("rd.KeepDoors27"), 1,
	TEXT("The list of 2026-12-11, PR 4: 1 = a kept dungeon's doors are laid again as they stood (a save, a load, a set built again); 0 = every door shut when its set is built, as before"));
static TAutoConsoleVariable<int32> CVarRDKeepMap27(TEXT("rd.KeepMap27"), 1,
	TEXT("The list of 2026-12-11, PR 4: 1 = every set she had is on the maps as the kept dungeon opens (planned from its seed, its rooms seen shown); 0 = a set's map only once it is built, as before"));
static TAutoConsoleVariable<int32> CVarRDKeepTaken27(TEXT("rd.KeepTaken27"), 1,
	TEXT("The list of 2026-12-11, PR 4: 1 = a table's pickups and food taken are kept by what and where (set, place to 10 cm, item); 0 = by their index, as before"));
static TAutoConsoleVariable<int32> CVarRDKeepPlace27(TEXT("rd.KeepPlace27"), 1,
	TEXT("The list of 2026-12-11, PR 4: 1 = a save made in a dungeon is loaded where she was (once her set is built); 0 = at the dungeon's start, as before"));

bool RDKeepDoors27On() { return CVarRDKeepDoors27.GetValueOnGameThread() != 0; }
bool RDKeepMap27On() { return CVarRDKeepMap27.GetValueOnGameThread() != 0; }
bool RDKeepTaken27On() { return CVarRDKeepTaken27.GetValueOnGameThread() != 0; }
bool RDKeepPlace27On() { return CVarRDKeepPlace27.GetValueOnGameThread() != 0; }

namespace
{
	int32 RDL27dTen(double V) { return FMath::RoundToInt(V / 10.0); }

	FString RDL27dFoodKey(int32 Seed, const FVector& Local)
	{
		return FString::Printf(TEXT("F27:%d:%d:%d:%d"), Seed, RDL27dTen(Local.X), RDL27dTen(Local.Y), RDL27dTen(Local.Z));
	}

	FString RDL27dFoodMark(int32 Seed) { return FString::Printf(TEXT("F27M:%d"), Seed); }

	/** a kept set's doors, "<sx>|<sy>|<i>:<x>:<y>:<target>:<angle>:<by a monster>;..." */
	bool RDL27dParseDoors(const FString& Line, FIntPoint& OutC, TArray<ARDDungeonGenerator::FRDDoorKeep27>& Out)
	{
		TArray<FString> P; Line.ParseIntoArray(P, TEXT("|"), false);
		if (P.Num() < 3) return false;
		OutC = FIntPoint(FCString::Atoi(*P[0]), FCString::Atoi(*P[1]));
		TArray<FString> Es; P[2].ParseIntoArray(Es, TEXT(";"), true);
		for (const FString& E : Es)
		{
			TArray<FString> F; E.ParseIntoArray(F, TEXT(":"), false);
			if (F.Num() < 6) continue;
			ARDDungeonGenerator::FRDDoorKeep27 K;
			K.I = FCString::Atoi(*F[0]); K.C = FVector2D(FCString::Atof(*F[1]), FCString::Atof(*F[2]));
			K.Target = FCString::Atof(*F[3]); K.Angle = FCString::Atof(*F[4]); K.bMonster = FCString::Atoi(*F[5]) != 0;
			Out.Add(K);
		}
		return true;
	}

	FString RDL27dDoorsLine(FIntPoint C, const TArray<ARDDungeonGenerator::FRDDoorKeep27>& Ds)
	{
		FString L = FString::Printf(TEXT("%d|%d|"), C.X, C.Y);
		for (int32 I = 0; I < Ds.Num(); ++I)
		{
			const ARDDungeonGenerator::FRDDoorKeep27& K = Ds[I];
			if (I > 0) L += TEXT(";");
			L += FString::Printf(TEXT("%d:%.0f:%.0f:%.0f:%.1f:%d"), K.I, K.C.X, K.C.Y, K.Target, K.Angle, K.bMonster ? 1 : 0);
		}
		return L;
	}

	/** a built set's doors as the keep holds them (from ARDSection::GetDoorStates27's lines) */
	void RDL27dDoorsOf(const ARDSection* S, TArray<ARDDungeonGenerator::FRDDoorKeep27>& Out)
	{
		Out.Reset();
		for (const FString& L : S->GetDoorStates27())
		{
			TArray<FString> P; L.ParseIntoArray(P, TEXT("|"), false);
			if (P.Num() < 8) continue;
			ARDDungeonGenerator::FRDDoorKeep27 K;
			K.I = FCString::Atoi(*P[0]); K.Target = FCString::Atof(*P[1]) > 0.5f ? 1.f : 0.f; K.Angle = FCString::Atof(*P[3]);
			K.C = FVector2D(FCString::Atof(*P[4]), FCString::Atof(*P[5])); K.bMonster = FCString::Atoi(*P[7]) != 0;
			Out.Add(K);
		}
	}
}

// ------------------------------------------------------------------------------------------------ the table food (RDTown7.cpp)
bool RDFoodTaken27(URDGameInstance* GI, int32 Seed, int32 Index, const FVector& Local)
{
	if (!GI) return false;
	if (GI->FoodTaken.Contains(RDL27dFoodKey(Seed, Local))) return true;
	// (a set whose food was kept by index alone (a save made before it): its indexes, until food is taken there again (the mark), when
	// every food taken in the set is written by its place)
	return !GI->FoodTaken.Contains(RDL27dFoodMark(Seed)) && GI->FoodTaken.Contains(FString::Printf(TEXT("%d:%d"), Seed, Index));
}

void RDFoodTake27(URDGameInstance* GI, int32 Seed, const FVector& Local)
{
	if (!GI) return;
	GI->FoodTaken.AddUnique(RDL27dFoodKey(Seed, Local));
	GI->FoodTaken.AddUnique(RDL27dFoodMark(Seed));
}

// ------------------------------------------------------------------------------------------------ the set's side
TArray<FString> ARDSection::GetDoorStates27() const
{
	TArray<FString> Out;
	for (int32 I = 0; I < Doors.Num(); ++I)
	{
		const FMover& M = Doors[I];
		if (M.bCell || M.bLift || M.Kind == TEXT("lever") || !M.Pivot) continue;
		// (the angle the leaf stands at, measured on its pivot: what the test compares, not the number that drives it)
		const FQuat Q = M.Closed.Inverse() * M.Pivot->GetRelativeRotation().Quaternion();
		FVector Ax; float Ang; Q.ToAxisAndAngle(Ax, Ang);
		float Deg = FMath::RadiansToDegrees(Ang);
		if (Deg > 180.f) Deg -= 360.f;
		if (FVector::DotProduct(Ax, M.Axis) < 0.f) Deg = -Deg;
		Out.Add(FString::Printf(TEXT("%d|%.2f|%.3f|%.1f|%.0f|%.0f|%.0f|%d|%.1f"), I, M.Target, M.Alpha, M.OpenAngle, M.Center.X, M.Center.Y, M.Center.Z, M.bByMonster ? 1 : 0, Deg));
	}
	return Out;
}

bool ARDSection::SetDoorState27(int32 I, const FVector2D& Center, float Target, float Angle, bool bByMonster)
{
	if (!Doors.IsValidIndex(I)) return false;
	FMover& M = Doors[I];
	if (M.bCell || M.bLift || M.Kind == TEXT("lever") || !M.Pivot) return false;
	if (FVector2D::Distance(FVector2D(M.Center.X, M.Center.Y), Center) > 30.f) return false;          // (another door: the plan is not the one kept)
	M.Target = Target > 0.5f ? 1.f : 0.f; M.Alpha = M.Target;
	M.OpenAngle = Angle; M.bByMonster = bByMonster && M.Target > 0.5f; M.MonsterCloseTimer = 0.f;
	// (laid at once, as the tick's swing would leave it: its turn, and its leaves passable while open)
	M.Pivot->SetRelativeRotation(M.Closed * FQuat(M.Axis, FMath::DegreesToRadians(M.OpenAngle * M.Alpha)));
	const bool bShut = M.Alpha < 0.02f;
	for (UStaticMeshComponent* C : M.Parts) if (C) C->SetCollisionEnabled(bShut ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	return true;
}

bool ARDSection::PlanMap27(ARDDungeonGenerator* InGenerator, FIntPoint InCoord, int32 InSeed, FRDSectionMap& Out)
{
	if (!InGenerator) return false;
	// (as Census: a set of nobody's world, planned from its seed, nothing built; its shell's draws taken so its plan is the built one's)
	ARDSection* S = NewObject<ARDSection>(GetTransientPackage());
	S->Generator = InGenerator; S->Coord = InCoord; S->Seed = InSeed; S->bEditorBuilt = false;
	S->bCensus = true; S->bBuildStatic = false; S->bBuildInteractive = false; S->CensusChests = 0;
	const FIntPoint T0 = InGenerator->SectionMinTile(InCoord);
	if (USceneComponent* Rt = S->GetRootComponent()) Rt->SetRelativeLocation(FVector(T0.X * InGenerator->TileSize, T0.Y * InGenerator->TileSize, InGenerator->SectionFloorZ(InCoord)));
	S->Theme = InGenerator->ThemeOf(InCoord);
	FRandomStream R(InSeed);
	S->Plan(R);
	S->ShellPrepare(R);
	Out = S->BuildMapData();
	S->MarkAsGarbage();
	return Out.Rects.Num() > 0;
}

TArray<FString> ARDSection::GetTableFood27() const
{
	TArray<FString> Out;
	for (int32 I = 0; I < TownFoods.Num(); ++I)
	{
		const FTownFood& F = TownFoods[I];
		int32 Drawn = 0;
		for (const TWeakObjectPtr<UStaticMeshComponent>& C : F.Comps) if (const UStaticMeshComponent* Cp = C.Get(); Cp && Cp->IsVisible()) ++Drawn;
		FString Items;
		for (const FName& It27 : F.Items) { if (!Items.IsEmpty()) Items += TEXT(","); Items += It27.ToString(); }
		Out.Add(FString::Printf(TEXT("%d|%.0f|%.0f|%.0f|%d|%d|%s"), I, F.At.X, F.At.Y, F.At.Z, F.bTaken ? 1 : 0, Drawn, *Items));
	}
	return Out;
}

// ------------------------------------------------------------------------------------------------ the keep
void ARDDungeonGenerator::ResetSave27()
{
	TakenPickups27.Reset(); LegacyPickupSets27.Reset(); DoorsKeep27.Reset(); MapPlan27.Reset();
	MapPlanned27 = DoorsLaid27 = DoorsMissed27 = 0; MapPlanMs27 = 0.0;
	bPlacePending27 = false; PlaceWait27 = 0.f; PlaceState27 = TEXT("none");
}

void ARDDungeonGenerator::Keep27(FRDDungeonSave& D) const
{
	// (the doors: the sets built now as they stand, the others as they were kept)
	D.Doors27.Reset();
	TSet<FIntPoint> Done;
	TArray<FRDDoorKeep27> Ds;
	for (const auto& KV : Sections)
	{
		const ARDSection* S = KV.Value;
		if (!S || S->IsBuilding()) continue;
		RDL27dDoorsOf(S, Ds);
		Done.Add(KV.Key);
		if (Ds.Num() > 0) D.Doors27.Add(RDL27dDoorsLine(KV.Key, Ds));
	}
	for (const TPair<FIntPoint, TArray<FRDDoorKeep27>>& K : DoorsKeep27)
		if (!Done.Contains(K.Key) && K.Value.Num() > 0) D.Doors27.Add(RDL27dDoorsLine(K.Key, K.Value));
	// (the sets on her maps: every one she had built (its map kept after it is unbuilt), those still waiting to be planned)
	TSet<FIntPoint> Sets;
	for (const TPair<FIntPoint, FRDSectionMap>& M : MapData) Sets.Add(M.Key);
	for (const FIntPoint& C : MapPlan27) Sets.Add(C);
	D.Built27 = Sets.Array();
	// (the table pickups by their keys; the index keys are kept too (Pickups22), for a game played with rd.KeepTaken27 0)
	D.Pickups27 = TakenPickups27.Array();
}

void ARDDungeonGenerator::RestoreKeep27(const FRDDungeonSave& D)
{
	ResetSave27();
	for (const FString& L : D.Doors27)
	{
		FIntPoint C; TArray<FRDDoorKeep27> Ds;
		if (RDL27dParseDoors(L, C, Ds) && Ds.Num() > 0) DoorsKeep27.Add(C, MoveTemp(Ds));
	}
	for (const FString& K : D.Pickups27) TakenPickups27.Add(K);
	// (a set with pickups taken by index and none by key: a save made before the keys; read by index until the set is built again)
	TSet<FIntPoint> Keyed;
	for (const FString& K : D.Pickups27)
	{
		TArray<FString> P; K.ParseIntoArray(P, TEXT("|"), false);
		if (P.Num() >= 2) Keyed.Add(FIntPoint(FCString::Atoi(*P[0]), FCString::Atoi(*P[1])));
	}
	for (const FIntVector& K : D.Pickups22) if (!Keyed.Contains(FIntPoint(K.X, K.Y))) LegacyPickupSets27.Add(FIntPoint(K.X, K.Y));
	// (the sets whose maps she had: those listed, and in a save made before the list every set she had recorded or seen rooms in)
	TSet<FIntPoint> Sets;
	for (const FIntPoint& C : D.Built27) Sets.Add(C);
	for (const FRDSectionProgress& P : D.Progress22) Sets.Add(P.Coord);
	for (const FIntVector& K : D.Seen22) Sets.Add(FIntPoint(K.X, K.Y));
	if (RDKeepMap27On()) MapPlan27 = Sets.Array();
	// (nearest the start first: the maps fill outward)
	MapPlan27.Sort([](const FIntPoint& A, const FIntPoint& B) { return FMath::Max(FMath::Abs(A.X), FMath::Abs(A.Y)) < FMath::Max(FMath::Abs(B.X), FMath::Abs(B.Y)); });
	UE_LOG(LogRDList27d, Log, TEXT("RDL27D keep laid: %d sets' doors, %d pickups by key, %d sets by index, %d maps to plan"), DoorsKeep27.Num(), TakenPickups27.Num(), LegacyPickupSets27.Num(), MapPlan27.Num());
}

void ARDDungeonGenerator::OnSetBuilt27(ARDSection* S)
{
	if (!S || bTown || bTower24 || !bTownLink) return;
	LegacyPickupSets27.Remove(S->Coord);          // (its pickups were read by index as it was built: their keys are taken now)
	TArray<FRDDoorKeep27> Ds;
	if (!DoorsKeep27.RemoveAndCopyValue(S->Coord, Ds) || !RDKeepDoors27On()) return;
	int32 Laid = 0, Missed = 0;
	for (const FRDDoorKeep27& K : Ds)
		if (S->SetDoorState27(K.I, K.C, K.Target, K.Angle, K.bMonster)) ++Laid; else ++Missed;
	DoorsLaid27 += Laid; DoorsMissed27 += Missed;
	UE_LOG(LogRDList27d, Log, TEXT("RDL27D (%d,%d) doors laid as kept: %d (%d not found)"), S->Coord.X, S->Coord.Y, Laid, Missed);
}

void ARDDungeonGenerator::NoteSetGone27(const ARDSection* S)
{
	if (!S || bTown || bTower24 || !bTownLink || S->IsBuilding()) return;
	TArray<FRDDoorKeep27> Ds;
	RDL27dDoorsOf(S, Ds);
	if (Ds.Num() > 0) DoorsKeep27.Add(S->Coord, MoveTemp(Ds));
}

// ------------------------------------------------------------------------------------------------ the table pickups
FString ARDDungeonGenerator::PickupKey27(FIntPoint Coord, const FVector& At, FName Item)
{
	return FString::Printf(TEXT("%d|%d|%d|%d|%d|%s"), Coord.X, Coord.Y, RDL27dTen(At.X), RDL27dTen(At.Y), RDL27dTen(At.Z), *Item.ToString());
}

bool ARDDungeonGenerator::PickupTaken27(const ARDSection* S, int32 Index) const
{
	if (!S || !S->Pickups.IsValidIndex(Index)) return false;
	const bool bByIndex = TakenPickups.Contains(FIntVector(S->Coord.X, S->Coord.Y, Index));
	if (!RDKeepTaken27On()) return bByIndex;
	return TakenPickups27.Contains(PickupKey27(S->Coord, S->Pickups[Index].At, S->Pickups[Index].Item)) || (bByIndex && LegacyPickupSets27.Contains(S->Coord));
}

bool ARDDungeonGenerator::PickupTakenAt27(FIntPoint Coord, int32 Index, const FVector& At, FName Item)
{
	const bool bByIndex = TakenPickups.Contains(FIntVector(Coord.X, Coord.Y, Index));
	if (!RDKeepTaken27On()) return bByIndex;
	const FString K = PickupKey27(Coord, At, Item);
	if (TakenPickups27.Contains(K)) return true;
	// (a save made before the keys: taken by its index, its key written now)
	if (bByIndex && LegacyPickupSets27.Contains(Coord)) { TakenPickups27.Add(K); return true; }
	return false;
}

void ARDDungeonGenerator::TakePickup27(const ARDSection* S, int32 Index)
{
	if (S && S->Pickups.IsValidIndex(Index)) TakenPickups27.Add(PickupKey27(S->Coord, S->Pickups[Index].At, S->Pickups[Index].Item));
}

// ------------------------------------------------------------------------------------------------ the tick: the maps, her place
void ARDDungeonGenerator::Tick27d(float Dt)
{
	UWorld* W = GetWorld();
	if (!W || !W->IsGameWorld() || bMenuOnly20) return;
	// (the maps: the kept sets planned from their seeds, a few milliseconds a frame)
	if (MapPlan27.Num() > 0)
	{
		const double T0 = FPlatformTime::Seconds();
		while (MapPlan27.Num() > 0 && (FPlatformTime::Seconds() - T0) * 1000.0 < 6.0)
		{
			const FIntPoint C = MapPlan27[0]; MapPlan27.RemoveAt(0);
			if (MapData.Contains(C) || IsSectionGenerated(C)) continue;
			FRDSectionMap M;
			if (!ARDSection::PlanMap27(this, C, SectionSeed(C), M)) continue;
			if (const TArray<int32>* Seen = SeenKeep22.Find(C))
				for (const int32 I : *Seen) if (M.Rects.IsValidIndex(I)) M.Rects[I].bDiscovered = true;
			M.GeneratedTime = -1.f;          // (no reveal: it was there before)
			MapData.Add(C, M);
			++MapPlanned27;
		}
		MapPlanMs27 += (FPlatformTime::Seconds() - T0) * 1000.0;
		if (MapPlan27.Num() == 0) UE_LOG(LogRDList27d, Log, TEXT("RDL27D maps planned: %d sets, %.1f ms in all"), MapPlanned27, MapPlanMs27);
	}
	// (her place after a load: once)
	if (URDGameInstance* GI = URDGameInstance::Of(this); GI && GI->bDungeonPlace27)
	{
		GI->bDungeonPlace27 = false;
		if (!bDungeonRestored22) PlaceState27 = TEXT("no keep");          // (a dungeon not kept is a new layout: her old place may be a wall)
		else { bPlacePending27 = true; PlaceAt27 = GI->DungeonPlaceAt27; PlaceYaw27 = GI->DungeonPlaceYaw27; PlaceWait27 = 0.f; PlaceState27 = TEXT("waiting"); }
	}
	APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0);
	auto PutHer = [&]()
	{
		Her->SetActorLocation(PlaceAt27 + FVector(0, 0, 20.f), false, nullptr, ETeleportType::TeleportPhysics);
		Her->SetActorRotation(FRotator(0.f, PlaceYaw27, 0.f));
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0)) PC->SetControlRotation(FRotator(PC->GetControlRotation().Pitch, PlaceYaw27, 0.f));
		if (ACharacter* Ch = Cast<ACharacter>(Her)) Ch->GetCharacterMovement()->StopMovementImmediately();
	};
	if (bPlacePending27 && Her)
	{
		const ARDSection* S0 = GetSection(FIntPoint::ZeroValue);
		if (!S0 || S0->IsBuilding()) return;          // (the start set first: the level's own arrival is done with)
		const FIntPoint S = WorldToSection(PlaceAt27);
		if (!IsSectionAllowed(S))
		{
			// (its tier not open yet: the tiers come back with the level; given up after a while, she stays at the start)
			PlaceWait27 += Dt;
			if (PlaceWait27 > 10.f) { bPlacePending27 = false; PlaceState27 = TEXT("refused"); UE_LOG(LogRDList27d, Warning, TEXT("RDL27D her place (%d,%d) not allowed: left at the start"), S.X, S.Y); }
			return;
		}
		if (!IsSectionGenerated(S)) GenerateSectionNow(S);
		const ARDSection* Hs = GetSection(S);
		if (!Hs || Hs->IsBuilding()) return;
		PutHer();
		bPlacePending27 = false; PlaceWait27 = 1.5f; PlaceState27 = TEXT("placed");
		UE_LOG(LogRDList27d, Log, TEXT("RDL27D she is back where she saved: (%.0f, %.0f, %.0f) in (%d,%d)"), PlaceAt27.X, PlaceAt27.Y, PlaceAt27.Z, S.X, S.Y);
		return;
	}
	// (a while after: anything of the level's arrival that moved her after puts her back once)
	if (PlaceWait27 > 0.f && Her && PlaceState27 == TEXT("placed"))
	{
		PlaceWait27 -= Dt;
		if (FVector::Dist(Her->GetActorLocation(), PlaceAt27) > 500.f) { PutHer(); PlaceState27 = TEXT("placed again"); PlaceWait27 = 0.f; UE_LOG(LogRDList27d, Log, TEXT("RDL27D she was moved after her place: put back")); }
	}
}

// ------------------------------------------------------------------------------------------------ the cards and the tier
int32 ARDDungeonGenerator::GetSaveTier27(const FString& Slot) const
{
	const FString Info = GetSaveInfo(Slot);
	if (Info.IsEmpty()) return 0;
	TArray<FString> P; Info.ParseIntoArray(P, TEXT("|"), false);
	if (P.Num() >= 7 && FCString::Atoi(*P[6]) > 0) return FCString::Atoi(*P[6]);
	if (const TPair<FString, int32>* C = SaveTierCache27.Find(Slot); C && C->Key == Info) return C->Value;
	// (a save made before the tier was kept: read from its own game, as GameGlobalTier reads the game's (the chain's tiers opened))
	int32 T = 0;
	if (const URDSaveGame* Sv = Cast<URDSaveGame>(UGameplayStatics::LoadGameFromSlot(Slot, 0)); Sv && Sv->Game.Num() > 0)
	{
		URDGameInstance* G = NewObject<URDGameInstance>(GetTransientPackage());
		FMemoryReader R(Sv->Game, true);
		FObjectAndNameAsStringProxyArchive Ar(R, true); Ar.ArIsSaveGame = true; Ar.ArNoDelta = true;
		G->Serialize(Ar);
		if (!R.IsError())
		{
			T = 1;
			const TArray<FRDChainLink>& Ch = Chain();
			for (const FRDChainLink& L : Ch)
			{
				const FRDDungeonSave* Ds = L.Key.IsEmpty() ? nullptr : G->Dungeons.Find(L.Key);
				if (L.Key.IsEmpty()) { for (const int32 O : G->CastleTiers) T = FMath::Max(T, MapTier(O, L.TierBase, L.TierCap)); }
				else if (Ds)
				{
					for (const int32 O : Ds->Tiers) T = FMath::Max(T, MapTier(O, L.TierBase, L.TierCap));
					for (const int32 O : Ds->Tiers22) T = FMath::Max(T, MapTier(O, L.TierBase, L.TierCap));
				}
			}
			if (Ch.Num() == 0)
			{
				for (const int32 O : G->CastleTiers) T = FMath::Max(T, O);
				for (const TPair<FString, FRDDungeonSave>& D : G->Dungeons) for (const int32 O : D.Value.Tiers) T = FMath::Max(T, O);
			}
		}
		G->MarkAsGarbage();
	}
	SaveTierCache27.Add(Slot, TPair<FString, int32>(Info, T));
	return T;
}

FString ARDDungeonGenerator::SaveCardLine27(const FString& What, const FString& Slot, bool bNoneWord) const
{
	TArray<FString> P; GetSaveInfo(Slot).ParseIntoArray(P, TEXT("|"), false);
	if (P.Num() < 4) return bNoneWord ? FString::Printf(TEXT("button|%s: none"), *What) : FString::Printf(TEXT("button|%s"), *What);
	const int32 Tier = GetSaveTier27(Slot);
	const FString HeroT = Tier > 0 ? FString::Printf(TEXT("%s, Tier %d"), *P[3], Tier) : P[3];
	const FString Name = What.Replace(TEXT("|"), TEXT(" "));
	return FString::Printf(TEXT("button|%s: %s, %s (%s)|%s|%s|%s|%s|%d"), *Name, *P[2], *P[0], *HeroT, *Name, *P[2], *P[0], *P[3], Tier);
}

void ARDDungeonGenerator::MenuCardParts27(const FString& Line, FString& Name, FString& Where, FString& When)
{
	TArray<FString> P; Line.ParseIntoArray(P, TEXT("|"), false);
	if (P.Num() >= 7)
	{
		// (by field: a place with a comma stays whole)
		const int32 Tier = FCString::Atoi(*P[6]);
		Name = P[2]; Where = P[3];
		When = Tier > 0 ? FString::Printf(TEXT("%s (%s, Tier %d)"), *P[4], *P[5], Tier) : FString::Printf(TEXT("%s (%s)"), *P[4], *P[5]);
		return;
	}
	// (a line of no fields ("<name>: none", a drop-down's plain name): as before)
	const FString Label = P.Num() >= 2 ? P[1] : FString();
	FString Rest;
	Name = Label; Where.Reset(); When.Reset();
	if (Label.Split(TEXT(": "), &Name, &Rest)) { Where = Rest; Rest.Split(TEXT(", "), &Where, &When); }
}

// ------------------------------------------------------------------------------------------------ tests
TArray<FString> ARDDungeonGenerator::GetMenuCards27() const
{
	TArray<FString> Out;
	for (const FString& L : GetMenuLines())
	{
		if (!L.StartsWith(TEXT("button|"))) continue;
		FString N, Wh, Wn;
		MenuCardParts27(L, N, Wh, Wn);
		Out.Add(FString::Printf(TEXT("%s|%s|%s"), *N, *Wh, *Wn));
	}
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetDoors27() const
{
	TArray<FString> Out;
	for (const auto& KV : Sections)
		if (const ARDSection* S = KV.Value; S && !S->IsBuilding())
			for (const FString& L : S->GetDoorStates27())
			{
				TArray<FString> P; L.ParseIntoArray(P, TEXT("|"), false);
				if (P.Num() < 9) continue;
				// "<sx>|<sy>|<i>|<target>|<alpha>|<angle measured>|<x>|<y>|<by a monster>"
				Out.Add(FString::Printf(TEXT("%d|%d|%s|%s|%s|%s|%s|%s|%s"), KV.Key.X, KV.Key.Y, *P[0], *P[1], *P[2], *P[8], *P[4], *P[5], *P[7]));
			}
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetMapSeen27() const
{
	TArray<FString> Out;
	for (const TPair<FIntPoint, FRDSectionMap>& M : MapData)
	{
		FString List; int32 N = 0;
		for (int32 I = 0; I < M.Value.Rects.Num(); ++I)
			if (M.Value.Rects[I].bDiscovered) { if (N++ > 0) List += TEXT(","); List += FString::FromInt(I); }
		Out.Add(FString::Printf(TEXT("%d|%d|%d|%d|%d|%s"), M.Key.X, M.Key.Y, IsSectionGenerated(M.Key) ? 1 : 0, M.Value.Rects.Num(), N, *List));
	}
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetTableFood27() const
{
	TArray<FString> Out;
	for (const auto& KV : Sections)
		if (const ARDSection* S = KV.Value; S && !S->IsBuilding())
			for (const FString& L : S->GetTableFood27()) Out.Add(FString::Printf(TEXT("%d|%d|%s"), KV.Key.X, KV.Key.Y, *L));
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetSave27() const
{
	TArray<FString> Out;
	Out.Add(FString::Printf(TEXT("maps|%d|%d|%.1f"), MapPlanned27, MapPlan27.Num(), MapPlanMs27));
	Out.Add(FString::Printf(TEXT("place|%s|%.0f|%.0f|%.0f"), *PlaceState27, PlaceAt27.X, PlaceAt27.Y, PlaceAt27.Z));
	Out.Add(FString::Printf(TEXT("doors|%d|%d|%d"), DoorsKeep27.Num(), DoorsLaid27, DoorsMissed27));
	Out.Add(FString::Printf(TEXT("taken|%d|%d"), TakenPickups27.Num(), LegacyPickupSets27.Num()));
	Out.Add(FString::Printf(TEXT("switches|%d|%d|%d|%d"), RDKeepDoors27On() ? 1 : 0, RDKeepMap27On() ? 1 : 0, RDKeepTaken27On() ? 1 : 0, RDKeepPlace27On() ? 1 : 0));
	return Out;
}
