// The user's list of 2026-12-11 (docs/improvements27.txt, its plan docs/improvements27_plan.md), PR 3: the quick bar's trigger and the
// dungeons' clock.
//  - "the right trigger should remove an item from the quick bar": in the inventory the right trigger takes the chosen line off the bar,
//    as R3, Delete and Backspace do, on every hero's layout (the inventory's keys are one for all of them: RDCombat.cpp's TickInventory)
//  - on the main screen, with a slot chosen on the D-pad (QuickChosen24), the right trigger held rd.QuickRtHold27 s (0.6) takes that slot
//    off the bar: the slot fills from its foot as it is held (the HUD), the message says what came off (RemoveQuickEntry24's). Slot one's
//    weapon stays (rd.SlotOne22: RemoveQuickEntry24 refuses it with its own words).
//    The right trigger already means something on two layouts: on the old layout (no caster controls) it is an attack and, with a slot
//    chosen, the press that draws or uses that slot (QuickChosenAttack24); under the Rogue's controls it is the Martial Artist's dash.
//    The rule chosen: a press with NO slot chosen is never touched (the attack and the dash go off on the press, as before, so the
//    Warrior's blows are as quick as they were); a press WITH a slot chosen is held back: let go before 0.6 s, the old action is fired on
//    the release (the draw or use of the chosen slot, or the dash); held 0.6 s, the slot comes off the bar and the old action is never
//    fired (the press stays the hold's until it is let go). Under the casters' controls (the castle's heroes but the Rogue and the
//    Martial Artist) the trigger did nothing, and a short press still does nothing.
//  - "the time of day under the minimap in a dungeon level such as Heaven's towers": "day N · HH:MM" under the tactical minimap, from the
//    hour the town and the wilds show (the game instance's TownHour / TownDay). It ran only in the towns before ("the castle is indoors:
//    its clock stands still there"); now the player's tick runs it in every level that is no town, at the town's rate (24 hours in
//    DayLengthSeconds, times rd.TimeSpeed), so the hour she comes back to is the one the clock showed. The tower level's hour starts
//    where the street's was when its city was pictured (TowerViewHour24, the game instance's hour at the door) and runs on the same way:
//    the street she walks out to follows it.
// rd.QuickRT27 0 / rd.DungeonClock27 0 put back the old rules (the trigger as before; the clock hidden and stopped below).
#include "RD/RDCombat.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDGameInstance.h"
#include "CoreGlobals.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList27c, Log, All);

static TAutoConsoleVariable<int32> CVarRDQuickRT27(TEXT("rd.QuickRT27"), 1,
	TEXT("The list of 2026-12-11 (PR 3): 1 = the right trigger takes the chosen line off the quick bar in the inventory, and held on a slot chosen by the D-pad on the main screen (a short press keeps its old meaning, fired as it is let go); 0 = as before"));
static TAutoConsoleVariable<float> CVarRDQuickRtHold27(TEXT("rd.QuickRtHold27"), 0.6f,
	TEXT("The list of 2026-12-11 (PR 3): how long (s) the right trigger is held on a chosen slot to take it off the quick bar"));
static TAutoConsoleVariable<int32> CVarRDDungeonClock27(TEXT("rd.DungeonClock27"), 1,
	TEXT("The list of 2026-12-11 (PR 3): 1 = the day's hour runs in every level that is no town (at the town's rate) and \"day N · HH:MM\" is written under the tactical minimap; 0 = as before (hidden, stopped below)"));

bool RDQuickRT27() { return CVarRDQuickRT27.GetValueOnGameThread() != 0; }
bool RDDungeonClock27() { return CVarRDDungeonClock27.GetValueOnGameThread() != 0; }
const TCHAR* RDQuickOffPad27() { return RDQuickRT27() ? TEXT("RT") : TEXT("R3"); }

static bool RDL27cTriggerDown(const APlayerController* PC)
{
	return PC->IsInputKeyDown(EKeys::Gamepad_RightTrigger) || PC->GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis) > 0.5f;
}

// ================================================================================================ the right trigger on the main screen
float URDCombatComponent::GetQuickRtHold27() const
{
	if (QuickRtState27 != 1 || QuickRtAt27 < 0.0) return 0.f;
	const float Need = FMath::Max(0.05f, CVarRDQuickRtHold27.GetValueOnGameThread());
	return FMath::Clamp((float)((FPlatformTime::Seconds() - QuickRtAt27) / Need), 0.f, 1.f);
}

bool URDCombatComponent::TickQuickRT27(const APlayerController* PC, int32 Layout)
{
	bQuickRtTook27 = false;
	if (!PC || !Generator || !Generator->bQuickSlots || !RDQuickRT27() || !RDQuickCursor24()) { QuickRtState27 = 0; return false; }
	const bool bDown = RDL27cTriggerDown(PC);
	const double Now = FPlatformTime::Seconds();
	// (a hold broken off by a pause (the inventory, a panel, the menu: the paused time grew) or by play this tick did not see (an open
	// map: the game's time ran on without it): nothing done, the press waits to be let go. Not by engine frames: a HighResShot taken
	// during the hold counts frames of its own, and the first test's hold was dropped by them)
	const UWorld* W27 = GetWorld();
	const double GameT = W27 ? W27->GetTimeSeconds() : 0.0, PausedT = W27 ? W27->GetUnpausedTimeSeconds() - W27->GetTimeSeconds() : 0.0;
	if (QuickRtState27 != 0 && (PausedT - QuickRtPausedT27 > 0.05 || GameT - QuickRtGameT27 > 0.5 || Generator->bMapOpen))
	{
		UE_LOG(LogRDList27c, Log, TEXT("RDQUICK27 RT hold broken off (paused %.2f s, %.2f s unseen, map %d)"), PausedT - QuickRtPausedT27, GameT - QuickRtGameT27, Generator->bMapOpen ? 1 : 0);
		QuickRtState27 = bDown ? 2 : 0;
	}
	QuickRtGameT27 = GameT; QuickRtPausedT27 = PausedT;
	if (QuickRtState27 == 0)
	{
		if (!PC->WasInputKeyJustPressed(EKeys::Gamepad_RightTrigger)) return false;
		const int32 Ch = GetQuickChosen24();
		if (Ch < 0 || !QuickSlots.IsValidIndex(Ch)) return false;          // (nothing chosen: the trigger's own meaning, at once)
		QuickRtState27 = 1; QuickRtAt27 = Now; QuickRtSlot27 = Ch; QuickRtEntry27 = QuickSlots[Ch];
		UE_LOG(LogRDList27c, Log, TEXT("RDQUICK27 RT held on slot %s (%s)"), *SlotLabel(Ch), *QuickRtEntry27.ToString());
		bQuickRtTook27 = true;
		return true;
	}
	if (QuickRtState27 == 2)
	{
		// (spent: the press is the hold's until it is let go)
		if (!bDown) QuickRtState27 = 0;
		bQuickRtTook27 = true;
		return true;
	}
	// (held on the slot: it must still hold what it held, and still be the chosen one (the D-pad moved on: the hold is dropped))
	const bool bSame = QuickSlots.IsValidIndex(QuickRtSlot27) && QuickSlots[QuickRtSlot27] == QuickRtEntry27 && GetQuickChosen24() == QuickRtSlot27;
	if (!bSame)
	{
		QuickRtState27 = bDown ? 2 : 0;
		UE_LOG(LogRDList27c, Log, TEXT("RDQUICK27 RT hold on slot %s dropped (the slot or the choice changed)"), *SlotLabel(QuickRtSlot27));
		bQuickRtTook27 = true;
		return true;
	}
	if (bDown)
	{
		if (Now - QuickRtAt27 >= FMath::Max(0.05f, CVarRDQuickRtHold27.GetValueOnGameThread()))
		{
			QuickRtState27 = 2;
			// (off the bar with its own message and sound; slot one's weapon refused with its own words)
			const int32 S = QuickRtSlot27;
			if (RemoveQuickEntry24(QuickRtEntry27))
			{
				++QuickRtRemoved27;
				UE_LOG(LogRDList27c, Log, TEXT("RDQUICK27 RT held %.2f s: %s off the bar (slot %s)"), Now - QuickRtAt27, *QuickRtEntry27.ToString(), *SlotLabel(S));
			}
			else UE_LOG(LogRDList27c, Log, TEXT("RDQUICK27 RT held on slot %s: refused (%s)"), *SlotLabel(S), *Message);
		}
		bQuickRtTook27 = true;
		return true;
	}
	// (let go sooner: the press's old meaning, now)
	QuickRtState27 = 0;
	++QuickRtTaps27;
	UE_LOG(LogRDList27c, Log, TEXT("RDQUICK27 RT let go after %.2f s on slot %s: its press (layout %d)"), Now - QuickRtAt27, *SlotLabel(QuickRtSlot27), (int32)Layout);
	if (Layout == 0) QuickChosenDo24();          // (the old layout: the chosen slot drawn or used)
	else if (Layout == 1 && Generator->DashClip) StartDash();          // (the Rogue's controls: the Martial Artist's dash)
	bQuickRtTook27 = true;
	return true;
}

// ================================================================================================ the dungeons' clock
void URDCombatComponent::TickDungeonClock27(float Dt)
{
	if (!Generator || Generator->bTown || Dt <= 0.f || !RDDungeonClock27()) return;
	URDGameInstance* GI = URDGameInstance::Of(this);
	if (!GI) return;
	if (GI->TownHour < 0.f)
	{
		// (a game begun below the town: the town's first hour, as the town would have taken it (-RDTownHour=<h> for a reel))
		float H = Generator->TownStartHour, Cmd = -1.f;
		if (FParse::Value(FCommandLine::Get(), TEXT("RDTownHour="), Cmd) && Cmd >= 0.f) H = Cmd;
		GI->TownHour = FMath::Fmod(FMath::Max(0.f, H), 24.f);
		UE_LOG(LogRDList27c, Log, TEXT("RDCLOCK27 the day begun below at %.2f h"), GI->TownHour);
	}
	// (the town's rate: rd.TimeSpeed as the town's own clock (RDTownDay.cpp))
	static IConsoleVariable* TimeSpeed = IConsoleManager::Get().FindConsoleVariable(TEXT("rd.TimeSpeed"));
	const float Speed = TimeSpeed ? FMath::Clamp(TimeSpeed->GetFloat(), 0.f, 240.f) : 1.f;
	const float Len = Generator->DayLengthSeconds > 0.f ? Generator->DayLengthSeconds : 3600.f;
	GI->TownHour += Dt * Speed * 24.f / Len;
	while (GI->TownHour >= 24.f) { GI->TownHour -= 24.f; ++GI->TownDay; }
	// (the level's own copy: GetTownHour / GetTownClock and the tower's people read it)
	Generator->TownHour = GI->TownHour; Generator->TownDay = GI->TownDay;
}

FString URDCombatComponent::GetDungeonClock27() const
{
	if (!Generator || Generator->bTown || !RDDungeonClock27()) return FString();
	const URDGameInstance* GI = URDGameInstance::Of(this);
	const bool bGi = GI && GI->TownHour >= 0.f;
	const float H = bGi ? GI->TownHour : Generator->GetTownHour();
	const int32 D = bGi ? GI->TownDay : Generator->GetTownDay();
	const int32 Mins = FMath::FloorToInt(H * 60.f);
	return FString::Printf(TEXT("day %d · %02d:%02d"), D, (Mins / 60) % 24, Mins % 60);
}

FString URDCombatComponent::GetClockDrawn27() const
{
	return ClockDrawnAt27 >= 0.0 && FPlatformTime::Seconds() - ClockDrawnAt27 < 0.5 ? ClockDrawn27 : FString();
}
