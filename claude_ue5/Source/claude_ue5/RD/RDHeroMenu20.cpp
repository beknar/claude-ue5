// The user's list of 2026-11-30 (docs/improvements20.txt, its plan docs/improvements20_plan.md), PR 3: the hero screen's Menu. "on the
// choose your hero screen, there should be a Menu button to: Load a Game, Gameplay, an Options button that leads to an Options screen for
// overall volume, action sounds, environment sounds, music, controls hint, quest window, structures, resolution, display mode and an apply
// display settings, as well as a back button."
//   - The pages are the Escape menu's own: a generator spawned by the screen with bMenuOnly20 builds nothing and runs only its menu (its
//     items, lines, keys, mouse, the Load page's cards and the options' settings, the same keys in GameUserSettings.ini), drawn over the
//     screen by RDMenuDraw20.cpp as the game draws it. Its main page: Load a Game, Gameplay, Options, Back. The Options page is the game's
//     (the four volumes, the controls hint, the quest window, Structures and its words, the resolution, the display mode, the Upscaler,
//     Apply, Back); Structures here sets the game instance's choice and the ini (nothing is built on this screen).
//   - MENU under QUIT GAME and CONTINUE, M, the pad's View. While a page is open its keys and the pointer are the page's; Escape (and the
//     pad's B, View, Start) goes back a page or shuts it; with none open Escape arms QUIT as before, and Start starts the hero.
//   - The menu music follows Overall and Music as they are moved.
//   - Only where the screen has QUIT GAME (the game's menu, mistward_castle_select): the older levels' menus are as they were.
//
// The user's list of 2026-12-07 (docs/improvements25.txt, its plan docs/improvements25_plan.md), PR 12: "in the choose your hero menu,
// switching from option to option should have some kind of sound. there should also be some kind of music playing."
//   - A click (MenuMoveSound) each time the selection moves: another hero shown (the keys, the stick, the wheel, a click on a name or an
//     arrow), the autoplay's length, and while the Menu is open its cursor, its page or a value on its lines (read from the host each tick,
//     so the keys, the pad and the pointer all count). The screen's keys are read as just pressed and the stick repeats every 0.35 s: a key
//     held clicks once. No two clicks within MenuSoundGap (a slider dragged by the pointer changes its value every frame).
//   - A confirm (MenuConfirmSound) on START and on the Menu opened.
//   - The music (MenuMusic, 885's) faded in as before; START fades it out over MenuMusicFadeOut and opens the level after it.
//   - The sounds' volume: MenuSoundVolume x overall x action (the Menu's host's, as its sliders move them; the saved ones without it).
#include "RD/RDHeroSelect.h"
#include "RD/RDDungeonGenerator.h"
#include "Engine/World.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/ConfigCacheIni.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDHeroMenu20, Log, All);

float ARDHeroSelect::MenuVolume25(int32 Category) const
{
	if (MenuHost20.IsValid()) return MenuHost20->UserVolumeOf(Category == 3 ? FName(TEXT("Music.Menu")) : FName(TEXT("UI.Move")));
	static const TCHAR* RDHM25Names[4] = { TEXT("Overall"), TEXT("Action"), TEXT("Environment"), TEXT("Music") };
	float Overall = 1.f, Cat = 1.f;
	if (GConfig)
	{
		GConfig->GetFloat(TEXT("RandomDungeon.Volume"), RDHM25Names[0], Overall, GGameUserSettingsIni);
		GConfig->GetFloat(TEXT("RandomDungeon.Volume"), RDHM25Names[FMath::Clamp(Category, 1, 3)], Cat, GGameUserSettingsIni);
	}
	return FMath::Clamp(Overall, 0.f, 1.f) * FMath::Clamp(Cat, 0.f, 1.f);
}

void ARDHeroSelect::PlayMenuSound25(bool bConfirm)
{
	UWorld* W = GetWorld();
	if (!W || !W->IsGameWorld()) return;
	if (!bConfirm) ++MenuMoves25;
	USoundBase* S = bConfirm ? (MenuConfirmSound ? MenuConfirmSound.Get() : MenuMoveSound.Get()) : MenuMoveSound.Get();
	if (!S) return;
	const double Now = W->GetRealTimeSeconds();
	if (!bConfirm && Now - MenuSoundAt25 < MenuSoundGap) return;
	MenuSoundAt25 = Now;
	const float Vol = MenuSoundVolume * MenuVolume25(1);
	// (not kept across a travel, destroyed when done: a UI sound, so the game's pause does not hold it)
	UAudioComponent* A = UGameplayStatics::SpawnSound2D(this, S, FMath::Max(Vol, 0.f), 1.f, 0.f, nullptr, false, true);
	if (A) A->bIsUISound = true;
	MenuSoundComp25 = A;
	if (bConfirm) ++MenuConfirmsPlayed25; else ++MenuMovesPlayed25;
	LastMenuSound25 = FString::Printf(TEXT("%s|%s|%.3f"), bConfirm ? TEXT("confirm") : TEXT("move"), *S->GetName(), Vol);
}

void ARDHeroSelect::TickMenuSound25(bool bMenuOpenNow)
{
	ARDDungeonGenerator* H = MenuHost20.Get();
	if (!H || !bMenuOpenNow) { bMenu20Was25 = false; Menu20State25.Reset(); return; }
	// (the page, the cursor and every line's value: whatever moved the selection, the keys, the pad or the pointer)
	FString State = FString::Printf(TEXT("%d|%d"), H->GetMenuPage(), H->GetMenuCursor());
	for (const FString& L : H->GetMenuLines()) { State += TEXT("#"); State += L; }
	if (!bMenu20Was25) PlayMenuSound25(true);
	else if (State != Menu20State25) PlayMenuSound25(false);
	Menu20State25 = MoveTemp(State);
	bMenu20Was25 = true;
}

bool ARDHeroSelect::IsMenuSoundPlaying25() const
{
	const UAudioComponent* A = MenuSoundComp25.Get();
	return A && A->IsPlaying();
}

void ARDHeroSelect::FadeMenuMusic25(float Seconds)
{
	if (!MenuMusicComp || !MenuMusicComp->IsPlaying()) return;
	bMusicFading25 = true;
	MenuMusicComp->FadeOut(FMath::Max(Seconds, 0.01f), 0.f);
	UE_LOG(LogRDHeroMenu20, Log, TEXT("RDHEROMENU25 the music fading out over %.2f s"), Seconds);
}

FString ARDHeroSelect::GetMenuMusic25() const
{
	const UAudioComponent* A = MenuMusicComp.Get();
	const USoundBase* S = A ? A->Sound.Get() : nullptr;
	return FString::Printf(TEXT("%d|%s|%.3f|%d|%d"), A && A->IsPlaying() ? 1 : 0, S ? *S->GetName() : TEXT("-"), A ? A->VolumeMultiplier : 0.f,
		S && S->IsLooping() ? 1 : 0, bMusicFading25 ? 1 : 0);
}

void ARDHeroSelect::BeginMenu20()
{
	if (!bQuitButton || MenuHost20.IsValid()) return;
	UWorld* W = GetWorld();
	if (!W) return;
	ARDDungeonGenerator* G = W->SpawnActorDeferred<ARDDungeonGenerator>(ARDDungeonGenerator::StaticClass(), FTransform::Identity, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!G) { UE_LOG(LogRDHeroMenu20, Warning, TEXT("RDHEROMENU20 no menu host spawned")); return; }
	G->bMenuOnly20 = true;
	G->bEscapeMenu = true; G->bOptionsMenu = true; G->bMenuPausesGame = false; G->bMouseUI = true;
	G->FinishSpawning(FTransform::Identity);
	MenuHost20 = G;
	UE_LOG(LogRDHeroMenu20, Log, TEXT("RDHEROMENU20 the Menu's host ready"));
}

bool ARDHeroSelect::OpenMenu20()
{
	if (!MenuHost20.IsValid()) return false;
	MenuHost20->SetMenuOpen(true);
	QuitArmedUntil = -100.f;          // (a QUIT asked before is forgotten)
	UE_LOG(LogRDHeroMenu20, Log, TEXT("RDHEROMENU20 opened"));
	return MenuHost20->IsMenuOpen();
}

bool ARDHeroSelect::IsMenu20Open() const
{
	return MenuHost20.IsValid() && MenuHost20->IsMenuOpen();
}
