// The user's list of 2026-12-03 (docs/improvements22.txt, its plan docs/improvements22_plan.md), PR 1: her state and input.
//  - item 2: slot one of the quick bar is her first weapon's for good (FirstQuickWeapon22; the refusal in AssignQuickEntry)
//  - item 5: a found weapon is not put on the quick bar by itself (FillQuickSlots)
//  - item 11: A (or Space) used in a menu, a panel, the inventory or a map makes no jump (UpdateJumpGuard22)
// (item 1, her state through a teleporter that changes level, is RDCarry.cpp's GatherState / RestoreState)

#include "RD/RDDungeonGenerator.h"
#include "RD/RDCombat.h"
#include "RD/RDGameInstance.h"
#include "RD/RDWild.h"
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