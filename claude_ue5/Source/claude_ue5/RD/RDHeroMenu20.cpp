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
#include "RD/RDHeroSelect.h"
#include "RD/RDDungeonGenerator.h"
#include "Engine/World.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDHeroMenu20, Log, All);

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
