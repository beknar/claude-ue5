// The user's list of 2026-12-03 (docs/improvements22.txt, its plan docs/improvements22_plan.md), PR 1: her state and input.
//  - item 2: slot one of the quick bar is her first weapon's for good (FirstQuickWeapon22; the refusal in AssignQuickEntry)
//  - item 5: a found weapon is not put on the quick bar by itself (FillQuickSlots)
//  - item 11: A (or Space) used in a menu, a panel, the inventory or a map makes no jump (UpdateJumpGuard22)
// (item 1, her state through a teleporter that changes level, is RDCarry.cpp's GatherState / RestoreState)

#include "RD/RDList22.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDCombat.h"
#include "RD/RDGameInstance.h"
#include "RD/RDWild.h"
#include "RD/RDSection.h"
#include "RD/RDMonster.h"
#include "Engine/StaticMesh.h"
#include "Engine/CollisionProfile.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Engine/LocalPlayer.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList22, Log, All);

static TAutoConsoleVariable<int32> CVarRDSlotOne22(TEXT("rd.SlotOne22"), 1,
	TEXT("The list of 2026-12-03 (item 2): 1 = quick slot one always holds her first weapon (anything else put there is refused); 0 = as before"));
static TAutoConsoleVariable<int32> CVarRDFoundAuto22(TEXT("rd.FoundAuto22"), 0,
	TEXT("The list of 2026-12-03 (item 5): 0 = a found weapon goes on the quick bar only when she puts it there; 1 = as before (the first empty slot)"));
static TAutoConsoleVariable<int32> CVarRDJumpGuard22(TEXT("rd.JumpGuard22"), 1,
	TEXT("The list of 2026-12-03 (item 11): 1 = A and Space make no jump while a menu, panel, the inventory or a map is open, nor until let go after it shuts; 0 = as before"));

bool RDSlotOne22() { return CVarRDSlotOne22.GetValueOnGameThread() != 0; }
bool RDFoundAuto22() { return CVarRDFoundAuto22.GetValueOnGameThread() != 0; }

FName URDCombatComponent::FirstQuickWeapon22() const
{
	// (her first weapon as her hero has it: the first of her weapons that takes a slot (not cast alongside, not a scroll's), and
	// not a found one (a found weapon is never first: her hero's own come first in the list))
	if (!Generator || !RDSlotOne22()) return NAME_None;
	for (const FRDWeaponDef& W : Generator->Weapons)
		if (!W.bAlongside && !W.bScroll && W.Item.IsNone()) return W.Name;
	return NAME_None;
}

void ARDDungeonGenerator::UpdateJumpGuard22(APlayerController* PC, bool bPausedNow)
{
	if (!PC || !PC->GetLocalPlayer()) return;
	const bool bOn = CVarRDJumpGuard22.GetValueOnGameThread() != 0;
	// (open: the Escape menu, a town's panel (the stores, the lifts' floors...), the inventory, the crafting panel, the message log,
	// the big map, or anything else that paused the game)
	const bool bOpen = bOn && (bPausedNow || bMenuOpen || IsTownPanelOpen() || bMapOpen
		|| (PlayerCombat && (PlayerCombat->IsInventoryOpen() || PlayerCombat->IsCraftingOpen() || PlayerCombat->IsMessageLogOpen())));
	// (held on after it shuts while A or Space is still down: the press that chose is not a jump when the game takes the keys again)
	const bool bHeld = PC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom) || PC->IsInputKeyDown(EKeys::SpaceBar);
	const bool bWant = bOpen || (bJumpGuard22 && bOn && bHeld);
	if (bWant == bJumpGuard22) return;
	UEnhancedInputLocalPlayerSubsystem* EI = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer());
	if (!EI) return;
	if (!JumpGuardAction22)
	{
		// (an action that consumes its keys: the game's jump under it does not see them; the menus read the keys from the controller)
		JumpGuardAction22 = NewObject<UInputAction>(this, TEXT("IA_RD_JumpGuard22")); JumpGuardAction22->bConsumeInput = true;
	}
	if (!JumpGuardContext22)
	{
		JumpGuardContext22 = NewObject<UInputMappingContext>(this, TEXT("IMC_RD_JumpGuard22"));
		for (const FKey& K : { EKeys::Gamepad_FaceButton_Bottom, EKeys::SpaceBar }) JumpGuardContext22->MapKey(JumpGuardAction22, K);
	}
	if (bWant)
	{
		EI->AddMappingContext(JumpGuardContext22, 1000);
		++JumpGuardsMade22;
		// (a held jump's rise is let go (a jump already begun is not taken back: the panels that pause the game keep it from beginning))
		if (ACharacter* Ch = Cast<ACharacter>(PC->GetPawn())) Ch->StopJumping();
	}
	else
	{
		EI->RemoveMappingContext(JumpGuardContext22);
		if (ACharacter* Ch = Cast<ACharacter>(PC->GetPawn())) Ch->StopJumping();
	}
	bJumpGuard22 = bWant;
	UE_LOG(LogRDList22, Verbose, TEXT("RDL22 jump guard %s"), bWant ? TEXT("on") : TEXT("off"));
}

// ================================================================================================ PR 2: the maps (items 3, 4, 6, 9)
static TAutoConsoleVariable<int32> CVarRDMapZoomKeep22(TEXT("rd.MapZoomKeep22"), 1,
	TEXT("The list of 2026-12-03 (item 6): 1 = a map opened again keeps the zoom it had (C / R3 brings back the first); 0 = as before"));
static TAutoConsoleVariable<int32> CVarRDMapLook22(TEXT("rd.MapLook22"), 1,
	TEXT("The list of 2026-12-03 (item 3): 1 = her view takes no look input while a map is open; 0 = as before"));
static TAutoConsoleVariable<int32> CVarRDTowersFound22(TEXT("rd.TowersFound22"), 1,
	TEXT("The list of 2026-12-03 (item 9): 1 = a landmark tower she reaches is marked on her maps for good; 0 = none marked"));

bool ARDDungeonGenerator::MapZoomKeep22() { return CVarRDMapZoomKeep22.GetValueOnGameThread() != 0; }
static TAutoConsoleVariable<int32> CVarRDMapKeyLast22(TEXT("rd.MapKeyLast22"), 1,
	TEXT("The list of 2026-12-03 (item 4): 1 = the town map's key is drawn over the dark margins of a zoomed or moved map; 0 = under them, as before"));
bool RDMapKeyLast22() { return CVarRDMapKeyLast22.GetValueOnGameThread() != 0; }

void ARDDungeonGenerator::UpdateMapLook22(APlayerController* PC, bool bOpen)
{
	if (!PC) return;
	const bool bWant = bOpen && CVarRDMapLook22.GetValueOnGameThread() != 0;
	if (bWant == bMapLookIgnored22) return;
	// (the controller counts the calls: one on, one off)
	PC->SetIgnoreLookInput(bWant);
	bMapLookIgnored22 = bWant;
}

void ARDDungeonGenerator::NoteTowerReached22(const FVector2D& HerM)
{
	if (CVarRDTowersFound22.GetValueOnGameThread() == 0 || !bWild || !Wild) return;
	if (FVector2D::Distance(HerM, WildLandmarkAt) > 300.0) return;
	URDGameInstance* GI = URDGameInstance::Of(this);
	if (!GI) return;
	const FIntPoint Cell(FMath::FloorToInt(WildLandmarkAt.X / WildLandmarkCellM), FMath::FloorToInt(WildLandmarkAt.Y / WildLandmarkCellM));
	if (GI->TowersFound22.Contains(Cell)) return;
	FVector2D S; if (!WildTowerSite13(Cell.X, Cell.Y, S) || FVector2D::Distance(S, WildLandmarkAt) > 1.0) return;
	GI->TowersFound22.Add(Cell);
	if (PlayerCombat) PlayerCombat->ShowMessage(TEXT("Discovered: the Broken Tower. It is on your map now"));
	UE_LOG(LogRDList22, Log, TEXT("RDL22 tower found at (%d, %d): %.0f, %.0f m"), Cell.X, Cell.Y, S.X, S.Y);
	WildAutosave(TEXT("tower"));
}

void ARDDungeonGenerator::DrawTowersFound22(TFunctionRef<void(const FVector2D&, const FString&)> Draw) const
{
	const URDGameInstance* GI = URDGameInstance::Of(this);
	if (!GI || !bWild || !Wild || CVarRDTowersFound22.GetValueOnGameThread() == 0) return;
	for (const FIntPoint& C : GI->TowersFound22) { FVector2D S; if (WildTowerSite13(C.X, C.Y, S)) Draw(S, TEXT("Broken Tower")); }
}

TArray<FString> ARDDungeonGenerator::GetTowersFound22() const
{
	TArray<FString> Out;
	const URDGameInstance* GI = URDGameInstance::Of(this);
	if (!GI) return Out;
	for (const FIntPoint& C : GI->TowersFound22)
	{
		FVector2D S = FVector2D::ZeroVector; const bool bOk = bWild && Wild && WildTowerSite13(C.X, C.Y, S);
		Out.Add(FString::Printf(TEXT("%d|%d|%.0f|%.0f|%d"), C.X, C.Y, S.X, S.Y, bOk ? 1 : 0));
	}
	return Out;
}

void ARDDungeonGenerator::ForgetTowersFound22()
{
	if (URDGameInstance* GI = URDGameInstance::Of(this)) GI->TowersFound22.Reset();
}
// ================================================================================================ PR 3: a dungeon kept (item 7)
static TAutoConsoleVariable<int32> CVarRDKeepDungeon22(TEXT("rd.KeepDungeon22"), 1,
	TEXT("The list of 2026-12-03 (item 7): 1 = a dungeon left for the town comes back as she left it (its seed, looted, seen, killed, sprung); 0 = new each visit, as before (and what was kept is forgotten as she leaves)"));

static FString RDL22KeepKey(const FString& DungeonKey) { return DungeonKey.IsEmpty() ? FString(TEXT("@castle")) : DungeonKey; }

/** (PR #184's review: the corpses kept in a dungeon, at most; the sets farthest from where she left lose theirs first (their kills stay)) */
static constexpr int32 RDL22MaxCorpses = 240;

static void RDL22Forget(FRDDungeonSave& D)
{
	D.Seed22 = 0; D.Looted22.Reset(); D.Seen22.Reset(); D.Progress22.Reset(); D.Cells22.Reset(); D.Pickups22.Reset(); D.Fixtures22.Reset();
	D.Arenas22.Reset(); D.Vaults22.Reset(); D.Shelves22.Reset(); D.Rubble22.Reset(); D.Ankh22.Reset(); D.Spent22.Reset(); D.SpentHow22.Reset(); D.PadRings22.Reset();
	D.Tiers22.Reset(); D.EncDead22.Reset();
	D.Doors27.Reset(); D.Built27.Reset(); D.Pickups27.Reset();          // (the list of 2026-12-11, PR 4)
}

FString ARDDungeonGenerator::EncKey22(const FEncounter& E)
{
	return FString::Printf(TEXT("%d|%d|%d|%d|%d|%d|%d"), E.Tier, E.bBoss ? 1 : 0, E.bThrone ? 1 : 0, E.bFinal ? 1 : 0, E.Section.X, E.Section.Y, E.Room);
}

void ARDDungeonGenerator::ApplyKeptEncounter22(FEncounter& E) const
{
	const FString* Bits = EncDeadKeep22.Find(EncKey22(E));
	if (!Bits) return;
	for (int32 I = 0; I < E.Dead.Num() && I < Bits->Len(); ++I) if ((*Bits)[I] == TCHAR('1')) E.Dead[I] = true;
}

static void RDL22Counts(const TArray<FRDSectionProgress>& Ps, int32& OutKilled, int32& OutCorpses)
{
	OutKilled = OutCorpses = 0;
	for (const FRDSectionProgress& P : Ps) { OutKilled += P.Killed.Num(); OutCorpses += P.Corpses.Num(); }
}

void ARDDungeonGenerator::KeepDungeon22()
{
	URDGameInstance* GI = URDGameInstance::Of(this);
	if (!GI || bTown || bTower24 || !bTownLink) return;
	// (PR #184's review: with the rule off, what an earlier visit kept is forgotten, or it would come back once the rule is on again)
	if (CVarRDKeepDungeon22.GetValueOnGameThread() == 0) { if (FRDDungeonSave* Old = GI->Dungeons.Find(RDL22KeepKey(DungeonKey))) RDL22Forget(*Old); return; }
	FRDDungeonSave& D = GI->Dungeons.FindOrAdd(RDL22KeepKey(DungeonKey));
	D.Seed22 = SessionSeed;
	D.Looted22 = LootedContainers.Array();
	D.Seen22.Reset();
	for (const TPair<FIntPoint, FRDSectionMap>& M : MapData)
		for (int32 I = 0; I < M.Value.Rects.Num(); ++I) if (M.Value.Rects[I].bDiscovered) D.Seen22.Add(FIntVector(M.Key.X, M.Key.Y, I));
	// (sets not built now but seen before, still waiting in the keep: kept as they were)
	for (const TPair<FIntPoint, TArray<int32>>& K : SeenKeep22)
		if (!MapData.Contains(K.Key)) for (const int32 I : K.Value) D.Seen22.Add(FIntVector(K.Key.X, K.Key.Y, I));
	// (PR #184's review: each set's whole progress (what it holds, what is done, cleared), so a kept set is no set "to do" in the tiers'
	// tally and a cleared one is not cleared again (its notice and sound) when it is built again)
	D.Progress22.Reset();
	for (const TPair<FIntPoint, FRDSectionProgress>& P : Progress) { FRDSectionProgress Kp = P.Value; Kp.Coord = P.Key; D.Progress22.Add(MoveTemp(Kp)); }
	int32 KKilled = 0, KCorpses = 0;
	RDL22Counts(D.Progress22, KKilled, KCorpses);
	if (KCorpses > RDL22MaxCorpses)
	{
		const AActor* KWho = GetTrackedActor();
		const FIntPoint KHere = KWho ? WorldToSection(KWho->GetActorLocation()) : FIntPoint::ZeroValue;
		auto Far = [&KHere](const FIntPoint& C) { return FMath::Max(FMath::Abs(C.X - KHere.X), FMath::Abs(C.Y - KHere.Y)); };
		TArray<int32> KOrder;
		for (int32 I = 0; I < D.Progress22.Num(); ++I) KOrder.Add(I);
		KOrder.StableSort([&](const int32 A, const int32 B) { return Far(D.Progress22[A].Coord) > Far(D.Progress22[B].Coord); });
		for (const int32 I : KOrder)
		{
			if (KCorpses <= RDL22MaxCorpses) break;
			KCorpses -= D.Progress22[I].Corpses.Num();
			D.Progress22[I].Corpses.Reset();
		}
	}
	D.Cells22 = CellsOpened.Array(); D.Pickups22 = TakenPickups.Array(); D.Fixtures22 = UsedFixtures.Array(); D.Arenas22 = ArenasWon.Array();
	D.Vaults22 = VaultsOpened.Array(); D.Shelves22 = ShelvesSearched.Array(); D.Rubble22 = RubbleCleared16.Array(); D.Ankh22 = AnkhRevealed.Array();
	D.Spent22.Reset(); D.SpentHow22.Reset();
	for (const TPair<FIntVector, uint8>& T : SpentTraps) { D.Spent22.Add(T.Key); D.SpentHow22.Add(T.Value); }
	D.PadRings22 = PadRingsTaken;
	D.Tiers22 = TiersOpened;
	D.EncDead22.Reset();
	for (const FEncounter& E : Encounters)
	{
		FString Bits;
		for (const bool B : E.Dead) Bits.AppendChar(B ? TCHAR('1') : TCHAR('0'));
		D.EncDead22.Add(EncKey22(E), Bits);
	}
	Keep25(D.EncDead22);          // (the list of 2026-12-07: the tiers' pads, the tier bosses' rooms and teleporters, the rooms she has been in: RDList25i.cpp)
	Keep27(D);          // (the list of 2026-12-11, PR 4: the doors, the sets on her maps, the table pickups by their keys: RDList27d.cpp)
	UE_LOG(LogRDList22, Log, TEXT("RDL22 dungeon %s kept: seed %d, %d looted, %d seen, %d sets, %d killed, %d corpses, %d traps"), *RDL22KeepKey(DungeonKey), D.Seed22,
		D.Looted22.Num(), D.Seen22.Num(), D.Progress22.Num(), KKilled, KCorpses, D.Spent22.Num());
}

void ARDDungeonGenerator::RestoreDungeon22()
{
	bDungeonRestored22 = false;
	SeenKeep22.Reset(); TiersQuiet22.Reset(); EncDeadKeep22.Reset();
	URDGameInstance* GI = URDGameInstance::Of(this);
	if (!GI || CVarRDKeepDungeon22.GetValueOnGameThread() == 0) return;
	// (a new game, or a hero switched: BeginTownPlay's NewGame empties Dungeons after this; nothing to lay then)
	if (GI->GameHero != CurrentHero || GI->GamesStarted == 0) return;
	const FRDDungeonSave* D = GI->Dungeons.Find(RDL22KeepKey(DungeonKey));
	if (!D || D->Seed22 == 0) return;
	SessionSeed = D->Seed22;
	for (const FIntVector& K : D->Looted22) LootedContainers.Add(K);
	for (const FIntVector& K : D->Seen22) SeenKeep22.FindOrAdd(FIntPoint(K.X, K.Y)).AddUnique(K.Z);
	// (the whole progress of each set: RecordSection takes a set with its counts as one generated before, and UpdateProgress does not
	// clear a cleared set again)
	for (const FRDSectionProgress& P : D->Progress22) Progress.Add(P.Coord, P);
	for (const FIntVector& K : D->Cells22) CellsOpened.Add(K);
	for (const FIntVector& K : D->Pickups22) TakenPickups.Add(K);
	for (const FIntVector& K : D->Fixtures22) UsedFixtures.Add(K);
	for (const FIntVector& K : D->Arenas22) ArenasWon.Add(K);
	for (const FIntVector& K : D->Vaults22) VaultsOpened.Add(K);
	for (const FIntVector& K : D->Shelves22) ShelvesSearched.Add(K);
	for (const FIntVector& K : D->Rubble22) RubbleCleared16.Add(K);
	for (const FIntVector& K : D->Ankh22) AnkhRevealed.Add(K);
	for (int32 I = 0; I < D->Spent22.Num() && I < D->SpentHow22.Num(); ++I) SpentTraps.Add(D->Spent22[I], D->SpentHow22[I]);
	for (const int32 R : D->PadRings22) PadRingsTaken.AddUnique(R);
	TiersQuiet22.Reset(); for (const int32 T : D->Tiers22) TiersQuiet22.Add(T);
	EncDeadKeep22 = D->EncDead22;
	bDungeonRestored22 = true;
	RestoreKeep25();          // (the list of 2026-12-07: the pads where they stood, the bosses' rooms and teleporters, the rooms been in: RDList25i.cpp)
	RestoreKeep27(*D);          // (the list of 2026-12-11, PR 4: RDList27d.cpp)
	int32 KKilled = 0, KCorpses = 0;
	RDL22Counts(D->Progress22, KKilled, KCorpses);
	UE_LOG(LogRDList22, Log, TEXT("RDL22 dungeon %s laid again: seed %d, %d looted, %d seen, %d sets, %d killed, %d corpses, %d traps"), *RDL22KeepKey(DungeonKey), SessionSeed,
		D->Looted22.Num(), D->Seen22.Num(), D->Progress22.Num(), KKilled, KCorpses, D->Spent22.Num());
}

FString ARDDungeonGenerator::GetDungeonKeep22() const
{
	const URDGameInstance* GI = URDGameInstance::Of(this);
	const FRDDungeonSave* D = GI ? GI->Dungeons.Find(RDL22KeepKey(DungeonKey)) : nullptr;
	if (!D) return TEXT("none");
	int32 KKilled = 0, KCorpses = 0;
	RDL22Counts(D->Progress22, KKilled, KCorpses);
	return FString::Printf(TEXT("%d|%d|%d|%d|%d|%d|%d|%d"), D->Seed22, D->Looted22.Num(), D->Seen22.Num(), KKilled, KCorpses, D->Cells22.Num(), D->Spent22.Num(), D->PadRings22.Num());
}

FString ARDDungeonGenerator::GetDungeonNow22() const
{
	int32 Seen = 0, Killed = 0, Corpses = 0;
	for (const TPair<FIntPoint, FRDSectionMap>& M : MapData) for (const FRDMapRect& R : M.Value.Rects) Seen += R.bDiscovered ? 1 : 0;
	for (const TPair<FIntPoint, FRDSectionProgress>& P : Progress) { Killed += P.Value.Killed.Num(); Corpses += P.Value.Corpses.Num(); }
	return FString::Printf(TEXT("%d|%d|%d|%d|%d|%d|%d|%d"), SessionSeed, LootedContainers.Num(), Seen, Killed, Corpses, CellsOpened.Num(), SpentTraps.Num(), PadRingsTaken.Num());
}

int32 ARDDungeonGenerator::GetLivingPlanned22(FIntPoint S) const
{
	const ARDSection* Sec = GetSection(S);
	if (!Sec) return -1;
	int32 Live = 0;
	for (const ARDMonster* Mo : Sec->SpawnedMonsters) if (IsValid(Mo) && !Mo->IsDead() && !Mo->IsActorBeingDestroyed() && Mo->SpawnIndex >= 0) ++Live;
	return Live;
}

FVector ARDSection::GetContainerPartMid22(int32 I) const
{
	if (!Containers.IsValidIndex(I) || Containers[I].Parts.Num() == 0 || !Containers[I].Parts[0]) return FVector::ZeroVector;
	return Containers[I].Parts[0]->Bounds.Origin;
}
// ================================================================================================ PR 3: the caves' rocks (item 10)
static TAutoConsoleVariable<int32> CVarRDCaveRocks22(TEXT("rd.CaveRocks22"), 1,
	TEXT("The list of 2026-12-03 (item 10): 1 = the caves' large rocks collide (a set built after it changes); 0 = none, as before"));
bool RDCaveRocks22() { return CVarRDCaveRocks22.GetValueOnGameThread() != 0; }
bool RDCave22IsRock(const UStaticMesh* M)
{
	// (a rock of the kit's dressing taller than her step (45 cm): the clusters and pebbles under it, which she steps over, and the shrubs stay as they
	// were (made solid at 30 cm, the small clusters laid a tile apart over every room held her in each walk of 868 cave21walk))
	if (!M || !M->GetName().Contains(TEXT("rock"), ESearchCase::IgnoreCase)) return false;
	return M->GetBoundingBox().GetSize().Z > 45.0;
}

UInstancedStaticMeshComponent* ARDSection::CaveSolidIsm22(UStaticMesh* M)
{
	if (!M) return nullptr;
	TObjectPtr<UInstancedStaticMeshComponent>& C = CaveDressIsmSolid22.FindOrAdd(M);
	if (!C)
	{
		// (a rock collides with her, the monsters and her bolts, never the camera)
		C = NewObject<UInstancedStaticMeshComponent>(this);
		C->SetMobility(EComponentMobility::Static);
		C->SetStaticMesh(M);
		C->SetupAttachment(RootComponent);
		C->SetRelativeTransform(FTransform::Identity);
		C->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		C->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		C->ComponentTags.Add(FName(TEXT("RDCaveRock22")));
		C->SetCullDistances(0, 6000);
		C->RegisterComponent();
		CaveComps16.Add(C);
	}
	return C;
}

bool ARDSection::CaveRockTileOk22(int32 J, const FIntPoint& Tl) const
{
	// (the room's own floor, nothing on it; within two tiles no floor of another room or a tunnel (its openings), nothing laid beside it;
	// a wall straight beside it, not two facing walls (a one-tile neck): CaveRockWallWay22)
	if (!In(Tl) || Type.Num() != N * N) return false;
	const int32 T0 = Idx(Tl);
	if (Type[T0] == 0 || Blocked[T0] || Owner[T0] != J) return false;
	for (int32 Dy = -2; Dy <= 2; ++Dy)
		for (int32 Dx = -2; Dx <= 2; ++Dx)
		{
			const FIntPoint U(Tl.X + Dx, Tl.Y + Dy);
			if ((Dx == 0 && Dy == 0) || !In(U)) continue;
			const int32 T = Idx(U);
			if (Type[T] != 0 && Owner[T] != J) return false;
			if (FMath::Abs(Dx) <= 1 && FMath::Abs(Dy) <= 1 && Blocked[T]) return false;
		}
	return !CaveRockWallWay22(Tl).IsNearlyZero();
}

FVector ARDSection::CaveRockWallWay22(const FIntPoint& Tl) const
{
	// (PR #184's review: only the walls straight beside it (a tile whose only wall is across a corner would push its rock into two
	// floor tiles), and none when walls face each other across it (they cancelled to nothing and the rock stood in the neck))
	auto RkWall = [this](int32 X, int32 Y) { const FIntPoint U(X, Y); return !In(U) || Type[Idx(U)] == 0; };
	const bool bE = RkWall(Tl.X + 1, Tl.Y), bW = RkWall(Tl.X - 1, Tl.Y), bNo = RkWall(Tl.X, Tl.Y + 1), bSo = RkWall(Tl.X, Tl.Y - 1);
	if ((bE && bW) || (bNo && bSo)) return FVector::ZeroVector;
	// (in the world's axes: the set's tiles run along the world's X and Y)
	const FVector Way((bE ? 1.f : 0.f) - (bW ? 1.f : 0.f), (bNo ? 1.f : 0.f) - (bSo ? 1.f : 0.f), 0.f);
	return Way.Size() > 0.5f ? Way.GetSafeNormal() : FVector::ZeroVector;
}

void ARDSection::CaveRocksLay22()
{
	// (the list of 2026-12-03, item 10, after the furnishing (PR #184's review: laid with the dressing, before it, a rock saw no container
	// and the containers were put by the rocks): each tall rock the dressing drew stands on its tile if that tile still may hold one,
	// moved 120 cm from the tile's middle toward its walls; every floor tile its box covers must be such a tile too, and the room's
	// floor without them still one piece; those tiles are blocked for the monsters' paths)
	if (CaveRocksPending22.Num() == 0) return;
	TArray<FCaveRock22> Todo = MoveTemp(CaveRocksPending22);
	CaveRocksPending22.Reset();
	UWorld* W = GetWorld();
	if (!Generator || !W || !W->IsGameWorld() || Type.Num() != N * N) return;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(RDCave22Rock), true);
	static const FIntPoint RkN4[4] = { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) };
	// (the pieces the room's free floor falls into, without the tiles in Without)
	auto Pieces = [&](int32 J, const TArray<int32>& Without)
	{
		if (!CaveRoomTiles16.IsValidIndex(J)) return 0;
		TArray<uint8> Got; Got.Init(0, N * N);
		TArray<int32> Stack;
		int32 Np = 0;
		auto Free = [&](int32 T) { return Type[T] != 0 && !Blocked[T] && Owner[T] == J && !Without.Contains(T); };
		for (const FIntPoint& S0 : CaveRoomTiles16[J])
		{
			if (!In(S0)) continue;
			const int32 I0 = Idx(S0);
			if (Got[I0] || !Free(I0)) continue;
			++Np; Got[I0] = 1; Stack.Add(I0);
			while (Stack.Num() > 0)
			{
				const int32 I = Stack.Pop(EAllowShrinking::No);
				const FIntPoint U(I % N, I / N);
				for (const FIntPoint& D : RkN4)
				{
					const FIntPoint V = U + D;
					if (!In(V)) continue;
					const int32 Iv = Idx(V);
					if (Got[Iv] || !Free(Iv)) continue;
					Got[Iv] = 1; Stack.Add(Iv);
				}
			}
		}
		return Np;
	};
	for (const FCaveRock22& Rk : Todo)
	{
		if (!Rk.Mesh || !CaveRockTileOk22(Rk.Room, Rk.Tile)) { ++CaveRocksMoved22; continue; }
		const FVector At = TileWorld(Rk.Tile, CaveFloorAt16(Rk.Tile)) + CaveRockWallWay22(Rk.Tile) * 120.f;
		FHitResult H;
		if (!W->LineTraceSingleByChannel(H, At + FVector(0, 0, 300.f), At - FVector(0, 0, 400.f), ECC_Visibility, Q)) { ++CaveRocksMoved22; continue; }
		const FTransform Xf(FRotator(0.f, Rk.Yaw, 0.f), H.ImpactPoint, FVector(Rk.Scale));
		const FBox Bx = Rk.Mesh->GetBoundingBox().TransformBy(Xf);
		const FIntPoint A0 = WorldToLocal(FVector(Bx.Min.X + 5.f, Bx.Min.Y + 5.f, H.ImpactPoint.Z)), A1 = WorldToLocal(FVector(Bx.Max.X - 5.f, Bx.Max.Y - 5.f, H.ImpactPoint.Z));
		TArray<int32> Cover;
		bool bOk = true;
		for (int32 Y = FMath::Min(A0.Y, A1.Y); Y <= FMath::Max(A0.Y, A1.Y) && bOk; ++Y)
			for (int32 X = FMath::Min(A0.X, A1.X); X <= FMath::Max(A0.X, A1.X) && bOk; ++X)
			{
				const FIntPoint U(X, Y);
				if (!In(U) || Type[Idx(U)] == 0) continue;          // (the wall's side)
				if (U != Rk.Tile && !CaveRockTileOk22(Rk.Room, U)) bOk = false;
				else Cover.AddUnique(Idx(U));
			}
		if (bOk && Cover.Num() > 0 && Pieces(Rk.Room, Cover) > Pieces(Rk.Room, TArray<int32>())) bOk = false;
		if (!bOk) { ++CaveRocksMoved22; continue; }
		if (UInstancedStaticMeshComponent* C = CaveSolidIsm22(Rk.Mesh)) C->AddInstance(Xf.GetRelativeTransform(GetActorTransform()), false);
		for (const int32 T : Cover) Blocked[T] = 1;
		++CaveRocksSolid22;
	}
}
