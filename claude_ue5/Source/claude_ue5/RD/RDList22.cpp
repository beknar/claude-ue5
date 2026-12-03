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
#include "Engine/StaticMesh.h"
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
	TEXT("The list of 2026-12-03 (item 7): 1 = a dungeon left for the town comes back as she left it (its seed, looted, seen, killed, sprung); 0 = new each visit, as before"));

static FString RDL22KeepKey(const FString& DungeonKey) { return DungeonKey.IsEmpty() ? FString(TEXT("@castle")) : DungeonKey; }

void ARDDungeonGenerator::KeepDungeon22()
{
	URDGameInstance* GI = URDGameInstance::Of(this);
	if (!GI || bTown || bTower24 || !bTownLink || CVarRDKeepDungeon22.GetValueOnGameThread() == 0) return;
	FRDDungeonSave& D = GI->Dungeons.FindOrAdd(RDL22KeepKey(DungeonKey));
	D.Seed22 = SessionSeed;
	D.Looted22 = LootedContainers.Array();
	D.Seen22.Reset();
	for (const TPair<FIntPoint, FRDSectionMap>& M : MapData)
		for (int32 I = 0; I < M.Value.Rects.Num(); ++I) if (M.Value.Rects[I].bDiscovered) D.Seen22.Add(FIntVector(M.Key.X, M.Key.Y, I));
	// (sets not built now but seen before, still waiting in the keep: kept as they were)
	for (const TPair<FIntPoint, TArray<int32>>& K : SeenKeep22)
		if (!MapData.Contains(K.Key)) for (const int32 I : K.Value) D.Seen22.Add(FIntVector(K.Key.X, K.Key.Y, I));
	D.Killed22.Reset(); D.Consumed22.Reset(); D.CorpseKeys22.Reset(); D.CorpseAt22.Reset();
	for (const TPair<FIntPoint, FRDSectionProgress>& P : Progress)
	{
		for (const int32 K : P.Value.Killed) D.Killed22.Add(FIntVector(P.Key.X, P.Key.Y, K));
		for (const int32 K : P.Value.Consumed) D.Consumed22.Add(FIntVector(P.Key.X, P.Key.Y, K));
		for (const TPair<int32, FTransform>& C : P.Value.Corpses) { D.CorpseKeys22.Add(FIntVector(P.Key.X, P.Key.Y, C.Key)); D.CorpseAt22.Add(C.Value); }
	}
	D.Cells22 = CellsOpened.Array(); D.Pickups22 = TakenPickups.Array(); D.Fixtures22 = UsedFixtures.Array(); D.Arenas22 = ArenasWon.Array();
	D.Vaults22 = VaultsOpened.Array(); D.Shelves22 = ShelvesSearched.Array(); D.Rubble22 = RubbleCleared16.Array(); D.Ankh22 = AnkhRevealed.Array();
	D.Spent22.Reset(); D.SpentHow22.Reset();
	for (const TPair<FIntVector, uint8>& T : SpentTraps) { D.Spent22.Add(T.Key); D.SpentHow22.Add(T.Value); }
	D.PadRings22 = PadRingsTaken;
	UE_LOG(LogRDList22, Log, TEXT("RDL22 dungeon %s kept: seed %d, %d looted, %d seen, %d killed, %d corpses, %d traps"), *RDL22KeepKey(DungeonKey), D.Seed22,
		D.Looted22.Num(), D.Seen22.Num(), D.Killed22.Num(), D.CorpseKeys22.Num(), D.Spent22.Num());
}

void ARDDungeonGenerator::RestoreDungeon22()
{
	bDungeonRestored22 = false;
	URDGameInstance* GI = URDGameInstance::Of(this);
	if (!GI || CVarRDKeepDungeon22.GetValueOnGameThread() == 0) return;
	// (a new game, or a hero switched: BeginTownPlay's NewGame empties Dungeons after this; nothing to lay then)
	if (GI->GameHero != CurrentHero || GI->GamesStarted == 0) return;
	const FRDDungeonSave* D = GI->Dungeons.Find(RDL22KeepKey(DungeonKey));
	if (!D || D->Seed22 == 0) return;
	SessionSeed = D->Seed22;
	for (const FIntVector& K : D->Looted22) LootedContainers.Add(K);
	SeenKeep22.Reset();
	for (const FIntVector& K : D->Seen22) SeenKeep22.FindOrAdd(FIntPoint(K.X, K.Y)).AddUnique(K.Z);
	for (const FIntVector& K : D->Killed22) { FRDSectionProgress& P = Progress.FindOrAdd(FIntPoint(K.X, K.Y)); P.Coord = FIntPoint(K.X, K.Y); P.Killed.AddUnique(K.Z); }
	for (const FIntVector& K : D->Consumed22) Progress.FindOrAdd(FIntPoint(K.X, K.Y)).Consumed.AddUnique(K.Z);
	for (int32 I = 0; I < D->CorpseKeys22.Num() && I < D->CorpseAt22.Num(); ++I)
		Progress.FindOrAdd(FIntPoint(D->CorpseKeys22[I].X, D->CorpseKeys22[I].Y)).Corpses.Add(D->CorpseKeys22[I].Z, D->CorpseAt22[I]);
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
	bDungeonRestored22 = true;
	UE_LOG(LogRDList22, Log, TEXT("RDL22 dungeon %s laid again: seed %d, %d looted, %d seen, %d killed, %d corpses, %d traps"), *RDL22KeepKey(DungeonKey), SessionSeed,
		D->Looted22.Num(), D->Seen22.Num(), D->Killed22.Num(), D->CorpseKeys22.Num(), D->Spent22.Num());
}

FString ARDDungeonGenerator::GetDungeonKeep22() const
{
	const URDGameInstance* GI = URDGameInstance::Of(this);
	const FRDDungeonSave* D = GI ? GI->Dungeons.Find(RDL22KeepKey(DungeonKey)) : nullptr;
	if (!D) return TEXT("none");
	return FString::Printf(TEXT("%d|%d|%d|%d|%d|%d|%d|%d"), D->Seed22, D->Looted22.Num(), D->Seen22.Num(), D->Killed22.Num(), D->CorpseKeys22.Num(), D->Cells22.Num(), D->Spent22.Num(), D->PadRings22.Num());
}

FString ARDDungeonGenerator::GetDungeonNow22() const
{
	int32 Seen = 0, Killed = 0, Corpses = 0;
	for (const TPair<FIntPoint, FRDSectionMap>& M : MapData) for (const FRDMapRect& R : M.Value.Rects) Seen += R.bDiscovered ? 1 : 0;
	for (const TPair<FIntPoint, FRDSectionProgress>& P : Progress) { Killed += P.Value.Killed.Num(); Corpses += P.Value.Corpses.Num(); }
	return FString::Printf(TEXT("%d|%d|%d|%d|%d|%d|%d|%d"), SessionSeed, LootedContainers.Num(), Seen, Killed, Corpses, CellsOpened.Num(), SpentTraps.Num(), PadRingsTaken.Num());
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

bool ARDSection::CaveRockTileOk22(int32 J, const FIntPoint& Tl) const
{
	// (against the room's wall: a tile next to it is not walkable; clear of its openings: no walkable tile of another room or tunnel
	// within two tiles; nothing laid on it or beside it)
	auto In = [&](int32 X, int32 Y) { return X >= 0 && Y >= 0 && X < N && Y < N; };
	const int32 T0 = Tl.Y * N + Tl.X;
	if (!In(Tl.X, Tl.Y) || (Blocked.IsValidIndex(T0) && Blocked[T0])) return false;
	bool bWall = false;
	for (int32 Dy = -2; Dy <= 2; ++Dy)
		for (int32 Dx = -2; Dx <= 2; ++Dx)
		{
			if (Dx == 0 && Dy == 0) continue;
			const int32 X = Tl.X + Dx, Y = Tl.Y + Dy; const bool bNear = FMath::Abs(Dx) <= 1 && FMath::Abs(Dy) <= 1;
			if (!In(X, Y)) { bWall |= bNear; continue; }
			const int32 T = Y * N + X; const bool bWalk = IsWalkable(FIntPoint(X, Y));
			if (bNear && !bWalk) bWall = true;
			if (bWalk && Owner.IsValidIndex(T) && Owner[T] != J) return false;
			if (bNear && Blocked.IsValidIndex(T) && Blocked[T]) return false;
		}
	return bWall;
}

FVector ARDSection::CaveRockWallWay22(const FIntPoint& Tl) const
{
	FVector Way = FVector::ZeroVector;
	for (int32 Dy = -1; Dy <= 1; ++Dy)
		for (int32 Dx = -1; Dx <= 1; ++Dx)
		{
			if (Dx == 0 && Dy == 0) continue;
			const int32 X = Tl.X + Dx, Y = Tl.Y + Dy;
			if (X < 0 || Y < 0 || X >= N || Y >= N || !IsWalkable(FIntPoint(X, Y))) Way += FVector((float)Dx, (float)Dy, 0.f).GetSafeNormal();
		}
	// (in the world's axes: the set's tiles run along the world's X and Y)
	return Way.GetSafeNormal2D();
}

