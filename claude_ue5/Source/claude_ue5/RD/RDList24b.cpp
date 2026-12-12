// The user's list of 2026-12-05 (docs/improvements24.txt, its plan docs/improvements24_plan.md), PR 2: the quick bar and the anvil.
//  - "items in the quick bar should not be able to be broken down at an anvil, and they should show that they're in the quickbar in
//    the anvil menu as well as in the inventory menu": the copy on the bar refuses its break-down (QuickBreakRefusal24, in
//    BreakDownWeapon / BreakDownGear / BreakDownItem and CraftEntryAll), the anvil's row says ON THE QUICK BAR (the HUD), the
//    inventory's item rows carry their slot as the weapons' do
//  - "when an item is broken down, they should disappear from the quick bar": a thing gone for good (broken down, sold) leaves the
//    bar once none of it is left, and its home slot is forgotten (LeftForGood24); a potion drunk to none still shows 0, as before
//  - "there should be a way to remove items from the quick bar": Delete or Backspace, or R3 on the pad, in the inventory
//    (RemoveQuickEntry24)
//  - "when using the d pad to move the selection on the quickbar, it should not change the weapon, shield or armor until the action
//    button is pressed": the D-pad moves a cursor of the bar's own (QuickChosen24); the attack button draws the chosen weapon or uses
//    the chosen thing (QuickChosenAttack24); a ready ability under the casters' controls is made by it too (QuickItemAttack)
// Every rule is behind rd.QuickBar24 / rd.QuickCursor24 (1: on).
#include "RD/RDCombat.h"
#include "RD/RDDungeonGenerator.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"

bool RDSlotOne22();          // (RDList22.cpp)

static TAutoConsoleVariable<int32> CVarRDQuickBar24(TEXT("rd.QuickBar24"), 1,
	TEXT("The list of 2026-12-05 (PR 2): 1 = what is on the quick bar is not broken down at an anvil, items' rows show their slot, a thing broken down or sold for good leaves the bar, Delete / Backspace / R3 in the inventory takes the chosen line off it; 0 = as before"));
static TAutoConsoleVariable<int32> CVarRDQuickCursor24(TEXT("rd.QuickCursor24"), 1,
	TEXT("The list of 2026-12-05 (PR 2): 1 = the D-pad moves the quick bar's cursor only, the attack button draws or uses the chosen slot; 0 = as before (the D-pad draws a weapon at once)"));

bool RDQuickBar24() { return CVarRDQuickBar24.GetValueOnGameThread() != 0; }
bool RDQuickCursor24() { return CVarRDQuickCursor24.GetValueOnGameThread() != 0; }

// ================================================================================================ what is on the bar
int32 URDCombatComponent::QuickSlotOfWeapon24(int32 Index) const
{
	if (!RDQuickBar24() || !Generator || !Generator->bQuickSlots || !Generator->Weapons.IsValidIndex(Index)) return -1;
	const FRDWeaponDef& W = Generator->Weapons[Index];
	if (W.bAlongside || W.bScroll) return -1;
	// (copies of a weapon share its name and its one entry: the copy on the bar is the one its slot draws (WeaponOfSlot: the drawn one
	// when it is of that name, else the first); the others are spares and break down as before (her own Dagger in slot one keeps
	// every found dagger breakable))
	const int32 S = QuickSlots.IndexOfByKey(W.Name);
	return S != INDEX_NONE && WeaponOfSlot(S) == Index ? S : -1;
}

int32 URDCombatComponent::QuickSlotOfItem24(FName Item) const
{
	if (!RDQuickBar24() || !Generator || !Generator->bQuickSlots || Item.IsNone()) return -1;
	return QuickSlots.IndexOfByKey(FName(*(TEXT("#") + Item.ToString())));
}

int32 URDCombatComponent::GetCraftBarSlotAny24(const FString& Code) const
{
	if (Code.Len() < 2) return -1;
	if (Code.StartsWith(TEXT("w"))) return QuickSlotOfWeapon24(FCString::Atoi(*Code.Mid(1)));
	return QuickSlotOfItem24(FName(*Code.Mid(1)));
}

int32 URDCombatComponent::GetCraftBarSlot24(const FString& Code) const
{
	const int32 S = GetCraftBarSlotAny24(Code);
	if (S < 0 || Code.StartsWith(TEXT("w"))) return S;
	// (a stack of gear: its spares break down, the last copy is the bar's (as the worn one's rule: it goes only when it is the last))
	return GetItemCount(FName(*Code.Mid(1))) <= 1 ? S : -1;
}

FString URDCombatComponent::QuickBreakRefusal24(const FString& Code) const
{
	const int32 S = GetCraftBarSlot24(Code);
	if (S < 0 || !Generator) return FString();
	FString Nm = Code.Mid(1);
	if (Code.StartsWith(TEXT("w")))
	{
		const int32 I = FCString::Atoi(*Code.Mid(1));
		Nm = Generator->Weapons.IsValidIndex(I) ? Generator->Weapons[I].Shown() : Nm;
	}
	return FString::Printf(TEXT("The %s is on the quick bar (slot %s): take it off the bar first (Delete or Backspace in the inventory, %s on the pad)"),
		*Nm.ToLower(), *SlotLabel(S), RDQuickOffPad27());
}

// ================================================================================================ off the bar
void URDCombatComponent::LeftForGood24(FName Entry)
{
	if (!RDQuickBar24() || !Generator || Entry.IsNone() || IsAbility(Entry)) return;
	// (only once none of it is left: a copy still hers keeps the entry)
	if (IsQuickItem(Entry)) { if (GetItemCount(QuickItemOf(Entry)) > 0) return; }
	else if (Generator->Weapons.ContainsByPredicate([&Entry](const FRDWeaponDef& W) { return W.Name == Entry && !W.bAlongside && !W.bScroll; })) return;
	// (its home slot forgotten: a copy found later is not put back on the bar by itself (QuickHome22 refills a weapon lost by a death))
	QuickHome22.Remove(Entry);
	const int32 S = QuickSlots.IndexOfByKey(Entry);
	if (S != INDEX_NONE)
	{
		QuickSlots[S] = NAME_None;
		CompactQuickTail();
		UE_LOG(LogTemp, Log, TEXT("RDQUICK24 %s gone for good: off the bar (slot %s)"), *Entry.ToString(), *SlotLabel(S));
	}
	if (ReadyAbility == Entry) ReadyAbility = NAME_None;
	if (!QuickChosenValid24()) QuickChosen24 = -1;
	UpdateQuickFirst();
}

bool URDCombatComponent::RemoveQuickEntry24(FName Entry)
{
	if (!Generator || Entry.IsNone()) return false;
	const bool bShort = IsAbility(Entry) || IsQuickItem(Entry);
	const FString Nm = bShort ? Entry.ToString().Mid(1) : Entry.ToString();
	const int32 S = QuickSlots.IndexOfByKey(Entry);
	if (S == INDEX_NONE) { SetMessage(FString::Printf(TEXT("%s is not on the quick bar"), *Nm)); return false; }
	// (slot one's weapon stays: the list of 2026-12-03's rule, its own words)
	const FName First = RDSlotOne22() ? FirstQuickWeapon22() : NAME_None;
	if (!First.IsNone() && Entry == First)
	{
		const FRDWeaponDef* Fw = Generator->Weapons.FindByPredicate([&First](const FRDWeaponDef& W) { return W.Name == First; });
		SetMessage(FString::Printf(TEXT("Quick slot %s keeps your %s for good"), *SlotLabel(0), Fw ? *Fw->Shown().ToLower() : *First.ToString().ToLower()));
		++QuickRefusals22;
		return false;
	}
	// (off and kept off, as its own slot's key does; its home forgotten)
	QuickSlots[S] = NAME_None; QuickOff.Add(Entry); QuickHome22.Remove(Entry);
	if (ReadyAbility == Entry) ReadyAbility = NAME_None;
	if (QuickChosen24 == S) QuickChosen24 = -1;
	CompactQuickTail();
	SetMessage(FString::Printf(TEXT("%s is off the quick bar (it was in slot %s)"), *Nm, *SlotLabel(S)));
	PlayUiSound(TEXT("Player.Inventory"), TEXT("Player.Inventory"));
	UpdateQuickFirst();
	return true;
}

bool URDCombatComponent::DebugSell24(const FString& Ref)
{
	return Generator && Generator->TownSell(Ref);
}

// ================================================================================================ the bar's cursor
bool URDCombatComponent::QuickChosenValid24() const
{
	if (!RDQuickCursor24() || !QuickSlots.IsValidIndex(QuickChosen24)) return false;
	const FName E = QuickSlots[QuickChosen24];
	if (E.IsNone()) return false;
	// (an item or ability chosen is the one made ready: used, refused or changed, the cursor goes with it)
	if (IsQuickItem(E) || IsAbility(E)) return ReadyAbility == E;
	const int32 Wi = WeaponOfSlot(QuickChosen24);
	return Wi >= 0 && Wi != WeaponIndex;
}

void URDCombatComponent::CycleQuickCursor24(int32 Step)
{
	// (every slot of the bar, as the old D-pad's; nothing drawn, worn or used: the attack button does that)
	const int32 N = QuickSlots.Num();
	if (N == 0) return;
	const int32 From = GetQuickCursor();
	for (int32 K = 1; K <= N; ++K)
	{
		const int32 S = (((From < 0 ? (Step > 0 ? -1 : 0) : From) + Step * K) % N + N) % N;
		if (!QuickSlots.IsValidIndex(S) || QuickSlots[S].IsNone()) continue;
		const FName E = QuickSlots[S];
		if (IsAbility(E) || IsQuickItem(E))
		{
			if (IsQuickItem(E) ? GetItemCount(QuickItemOf(E)) <= 0 : !GetAbilities().Contains(E)) continue;
			QuickChosen24 = S; ReadyAbility = E;
			SetMessage(FString::Printf(TEXT("%s chosen: the attack button %s"), *E.ToString().Mid(1), IsQuickItem(E) ? TEXT("uses it") : TEXT("makes it")));
			PlayUiSound(TEXT("Player.Inventory"), TEXT("Player.Inventory"));
			UpdateQuickFirst();
			return;
		}
		const int32 Wi = WeaponOfSlot(S);
		if (Wi < 0) continue;
		ReadyAbility = NAME_None;
		// (back on the weapon in her hands: no choice (the bar's highlight is hers))
		if (Wi == WeaponIndex) { QuickChosen24 = -1; SetMessage(FString::Printf(TEXT("%s: in your hands"), *Generator->Weapons[Wi].Shown())); }
		else { QuickChosen24 = S; SetMessage(FString::Printf(TEXT("%s chosen: the attack button draws it"), *Generator->Weapons[Wi].Shown())); }
		PlayUiSound(TEXT("Player.Inventory"), TEXT("Player.Inventory"));
		UpdateQuickFirst();
		return;
	}
}

bool URDCombatComponent::QuickChosenAttack24(const APlayerController* PC, bool bOldLayout)
{
	if (!PC || !Generator) return false;
	if (!QuickChosenValid24()) { QuickChosen24 = -1; return false; }
	// (the attack button's press: the left mouse button, RB; X or RT on the old layout)
	// (the list of 2026-12-11, PR 3: RT's press on a chosen slot is the hold's (RDList27c.cpp's TickQuickRT27), its old meaning fired as it
	// is let go)
	const bool bJust = PC->WasInputKeyJustPressed(EKeys::LeftMouseButton) || (bOldLayout
		? (PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Left) || (PC->WasInputKeyJustPressed(EKeys::Gamepad_RightTrigger) && !RDQuickRT27()))
		: PC->WasInputKeyJustPressed(EKeys::Gamepad_RightShoulder));
	if (!bJust) return false;
	// (the press that drew or used is no blow until it is let go: the ready item's guard)
	bAbilityPressHeld = true;
	return QuickChosenDo24();
}

bool URDCombatComponent::QuickChosenDo24()
{
	if (!Generator) return false;
	if (!QuickChosenValid24()) { QuickChosen24 = -1; return false; }
	const int32 S = QuickChosen24;
	const FName E = QuickSlots[S];
	if (IsQuickItem(E) || IsAbility(E))
	{
		const bool bDone = UseAbility(E);
		// (an item refused is no longer chosen (PR #78's review's rule); an ability refused (still in a move) stays for the next press)
		if (!bDone && IsQuickItem(E)) ReadyAbility = NAME_None;
		if (bDone || IsQuickItem(E)) QuickChosen24 = -1;
		return true;
	}
	const int32 Wi = WeaponOfSlot(S);
	QuickChosen24 = -1;
	if (Wi >= 0 && Wi != WeaponIndex)
	{
		SelectWeapon(Wi);
		++QuickDrawnByAttack24;
		UE_LOG(LogTemp, Log, TEXT("RDQUICK24 slot %s drawn by the attack button: %s"), *SlotLabel(S), *Generator->Weapons[WeaponIndex >= 0 ? WeaponIndex : Wi].Name.ToString());
	}
	UpdateQuickFirst();
	return true;
}
