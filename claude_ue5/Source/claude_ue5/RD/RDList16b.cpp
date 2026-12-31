// The user's list of 2026-11-22 (docs/improvements16.txt; the plan docs/improvements16_plan.md), its second phase: quick fixes.
//   - Her summons on the wilds' and the towns' minimaps and big maps, as the dungeon maps draw them.
//   - The loading screen ("is there a way to load textures before the game is displayed?"): the engine's own while a map loads (the movie
//     player), then a cover over the game's view after a level opens, a fast travel, the map's teleport or a respawn, until the world round
//     her is built (the town, the 3 x 3 chunks under her, a pending load put down) and the texture streamer wants nothing more, or
//     Cover16Cap seconds once the world is built. Each cover is logged with its times and how it lifted. Coming back from a cave, the wilds'
//     level still plans Brokenspire (the world's roads leave by its gate) but under the cover: she is shown only by the tower's mouth.
#include "RD/RDHUD.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDGameInstance.h"
#include "RD/RDMonster.h"
#include "RD/RDCombat.h"
#include "RD/RDSection.h"
#include "RD/RDWild.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "ContentStreaming.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "MoviePlayer.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#include "AssetCompilingManager.h"
#include "Application/ThrottleManager.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/CoreStyle.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList16b, Log, All);
TSharedRef<SWidget> RDLoadingWidget17();          // (RDList17.cpp)
void RDLoadingBegin17(int32 Which);
FString RDLoadingEnd17(int32 Which);

namespace
{
	TAutoConsoleVariable<int32> CVarRDLoadingCover(TEXT("rd.LoadingCover"), 1, TEXT("The loading cover over the view after a level opens, a travel or a respawn: the moving one (1), the plain one (2) or none (0)"));
	TAutoConsoleVariable<int32> CVarRDLoadWait34(TEXT("rd.LoadWait34"), 1, TEXT("Before another level opens, the texture streamer's work on its own thread waited for (1), or the engine's way (0)"));
	/** the list of 2026-12-28, PR 17: one of 46 package runs crashed as a level opened. The engine's streaming task looks a texture's data up on a thread of its own, holding a plain pointer to it (FStreamingRenderAsset::UpdateOptionalMipsState_Async);
	    the garbage collected in LoadMap takes the texture out of the streamer's list and frees that data without waiting for the task. A single asset's update finishes the task first; the engine's own default texture is not streamed, so nothing else comes of it.
	    The streamer is not ticked again before that collection. */
	void RDLoadWait34()
	{
		if (CVarRDLoadWait34.GetValueOnGameThread() == 0 || !FApp::CanEverRender() || !GEngine || !GEngine->DefaultTexture || IStreamingManager::HasShutdown()) return;
		const double T = FPlatformTime::Seconds();
		IStreamingManager::Get().GetRenderAssetStreamingManager().UpdateIndividualRenderAsset(GEngine->DefaultTexture);
		UE_LOG(LogRDList16b, Log, TEXT("RDLOADWAIT34 the textures' streaming done after %.2f ms"), 1000.0 * (FPlatformTime::Seconds() - T));
	}
TAutoConsoleVariable<int32> CVarRDCover34(TEXT("rd.Cover34"), 1, TEXT("The loading cover stays until the frame time has stopped falling (1), or lifts after ten frames under 100 ms as before (0); its longest time is the same"));
/** the list of 2026-12-28, PR 5: "when the player teleports to kethrys, the FPS is low": the cover lifted at 70 to 90 ms a frame, seconds before the city had settled. Half seconds' means, the last three kept */
struct FRDCover34 { double From = 0.0, Mean[3] = { 0.0, 0.0, 0.0 }; int32 Frames = 0, Halves = 0; };
FRDCover34 GRDCover34;

	// (the cover: a dark board with the word, over everything the game draws; since the list of 2026-11-26 the moving board of RDList17.cpp, the
	// plain one under rd.LoadingCover 2)
	TSharedRef<SWidget> RDCover16Widget()
	{
		if (CVarRDLoadingCover.GetValueOnAnyThread() != 2) return RDLoadingWidget17();
		return SNew(SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(FLinearColor(0.035f, 0.03f, 0.028f, 1.f))
			.HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("Loading")))
				.Font(FCoreStyle::GetDefaultFontStyle("Regular", 30))
				.ColorAndOpacity(FLinearColor(0.88f, 0.80f, 0.62f, 1.f))
			];
	}
}

// ================================================================================================ her summons on the maps
void ARDHUD::DrawAllyMarks16(TFunctionRef<FVector2D(const FVector&)> ToScreen, TFunctionRef<bool(const FVector&, const FVector2D&)> Inside, float Size)
{
	// (her summoned and raised allies: the dungeon maps' own mark (a green ring with a green middle), each recorded where it is drawn for
	// the tests)
	if (!Gen) return;
	for (const ARDMonster* Al : Gen->GetAllies())
	{
		if (!IsValid(Al) || Al->IsDead()) continue;
		const FVector W = Al->GetActorLocation();
		const FVector2D S = ToScreen(W);
		if (!Inside(W, S)) continue;
		MistMark(12, S, Size);
		MarksDrawn.Add(FVector(W.X, W.Y, 12.f));
	}
}

// ================================================================================================ the loading screen
void URDGameInstance::Init()
{
	Super::Init();
	BeginRecorder33();          // (the list of 2026-12-26: RDList33c.cpp)
	if (!IsRunningDedicatedServer()) FCoreUObjectDelegates::PreLoadMap.AddUObject(this, &URDGameInstance::BeginLoadingScreen16);
	static FDelegateHandle RDLoadWaitOn34;
	if (!IsRunningDedicatedServer() && !RDLoadWaitOn34.IsValid()) RDLoadWaitOn34 = FCoreUObjectDelegates::PreLoadMap.AddLambda([](const FString&) { RDLoadWait34(); });
	// (the list of 2026-11-26: how the loading screen moved while the map loaded, for the package's run)
	// (once for the process: a play in the editor makes a game instance a session (PR #138's review))
	static FDelegateHandle RDLoadEnd17;
	if (!IsRunningDedicatedServer() && !RDLoadEnd17.IsValid()) RDLoadEnd17 = FCoreUObjectDelegates::PostLoadMapWithWorld.AddLambda([](UWorld* W) { if (IsMoviePlayerEnabled()) UE_LOG(LogRDList16b, Log, TEXT("RDLOADING17 painted %s during the load of %s"), *RDLoadingEnd17(1), W ? *W->GetMapName() : TEXT("?")); });
}

void URDGameInstance::BeginLoadingScreen16(const FString& Map)
{
	// (the movie player draws on its own thread while the map loads: a packaged game's; play in the editor has none)
	if (!IsMoviePlayerEnabled() || CVarRDLoadingCover.GetValueOnGameThread() == 0) return;
	FLoadingScreenAttributes A;
	A.bAutoCompleteWhenLoadingCompletes = true;
	A.MinimumLoadingScreenDisplayTime = 0.f;
	RDLoadingBegin17(1);
	A.WidgetLoadingScreen = RDCover16Widget();
	GetMoviePlayer()->SetupLoadingScreen(A);
	UE_LOG(LogRDList16b, Log, TEXT("RDLOADING17 the loading screen for %s (%s)"), *Map, CVarRDLoadingCover.GetValueOnGameThread() == 2 ? TEXT("plain") : TEXT("moving"));
}

void ARDDungeonGenerator::ShowCover16(const FString& Why)
{
	if (CVarRDLoadingCover.GetValueOnGameThread() == 0) return;
	// (the reels' pilots record the screen: their scenes are not covered (PR #112's review))
	static const bool bNoCover = FParse::Param(FCommandLine::Get(), TEXT("RDNoCover")) || FParse::Param(FCommandLine::Get(), TEXT("RDReel15")) || FParse::Param(FCommandLine::Get(), TEXT("RDReel16")) || FParse::Param(FCommandLine::Get(), TEXT("RDShow7"));
	if (bNoCover) return;
	UWorld* W = GetWorld();
	UGameViewportClient* V = W ? W->GetGameViewport() : nullptr;
	if (!V) return;
	if (!bCover16)
	{
		Cover16Widget = RDCover16Widget();
		V->AddViewportWidgetContent(Cover16Widget.ToSharedRef(), 10000);
	}
	// (a second reason while it is up: the cover stays, timed from the first)
	if (!bCover16)
	{
		Cover16Start = FPlatformTime::Seconds();
		Cover16LastTick = Cover16Start; Cover16Stall = 0.0; Cover16StallAtReady = 0.0; Cover16Stalls = 0;
		RDLoadingBegin17(0);          // (the list of 2026-11-26: how the cover moved while it was up)
		// (under the cover she neither moves nor turns, and nothing hurts her: she cannot see (PR #112's review))
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0)) { PC->SetIgnoreMoveInput(true); PC->SetIgnoreLookInput(true); }
		Cover16Health = PlayerCombat ? PlayerCombat->GetHealth() : -1.f;
	}
	Cover16Why = bCover16 ? Cover16Why + TEXT("+") + Why : Why;
	bCover16 = true; Cover16ReadyAt = -1.0;
	UE_LOG(LogRDList16b, Log, TEXT("RDCOVER16 up: %s"), *Cover16Why);
	// (an editor's asset compiles hold its play world still: said, so a cover that waits on them is not read as the world unbuilt)
	if (const int32 Compiling = FAssetCompilingManager::Get().GetNumRemainingAssets(); Compiling > 0)
		UE_LOG(LogRDList16b, Log, TEXT("RDCOVER16 %d asset compiles left as it went up"), Compiling);
}

void ARDDungeonGenerator::HideCover16(const FString& How)
{
	if (!bCover16) return;
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0)) { PC->SetIgnoreMoveInput(false); PC->SetIgnoreLookInput(false); }
	if (UWorld* W = GetWorld()) if (UGameViewportClient* V = W->GetGameViewport(); V && Cover16Widget.IsValid()) V->RemoveViewportWidgetContent(Cover16Widget.ToSharedRef());
	Cover16Widget.Reset();
	bCover16 = false;
	const double Now = FPlatformTime::Seconds();
	// (and where she stands as she is first seen: the tests' "never shown in Brokenspire on the way from a cave")
	const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0);
	const FVector At = P ? P->GetActorLocation() : FVector::ZeroVector;
	// (and the frames under it since the world was built: how many, their mean time, the steady run at the lift)
	// (since the list of 2026-11-26 one more field: the widget's paints while it was up and the distinct phases of its ring of 64, "<paints>|<phases>")
	// (since 2026-12-10 three more: the seconds the world did not tick under it, how many times it stood still, the asset compiles left)
	const FString L = FString::Printf(TEXT("%s|%.2f|%.2f|%s|%d|%.0f|%.0f|%d|%.1f|%d|%s|%.1f|%d|%d"), *Cover16Why, Now - Cover16Start, Cover16ReadyAt < 0.0 ? -1.0 : Now - Cover16ReadyAt, *How, IStreamingManager::Get().GetNumWantingResources(), At.X, At.Y,
		Cover16Frames, Cover16Frames > 0 ? 1000.0 * Cover16FrameSum / Cover16Frames : 0.0, Cover16Steady, *RDLoadingEnd17(0), Cover16Stall, Cover16Stalls, FAssetCompilingManager::Get().GetNumRemainingAssets());
	Cover16Lines.Add(L);
	UE_LOG(LogRDList16b, Log, TEXT("RDCOVER16 lifted: %s"), *L);
}

bool ARDDungeonGenerator::TravelToTown16(const FString& Name)
{
	bTravelForced = true;
	const bool bOk = WildTravelToTown(Name);
	bTravelForced = false;
	return bOk;
}

void ARDDungeonGenerator::TickCover16(float Dt)
{
	if (!bCover16) return;
	// (the list of 2026-12-03: rd.LoadingCover 0 lifts a cover already up (it had stayed up to its minute under the wilds' map steps))
	if (CVarRDLoadingCover.GetValueOnGameThread() == 0) { HideCover16(TEXT("off")); return; }
	const double Now = FPlatformTime::Seconds();
	// (2026-12-10: the time the world did not tick under the cover. UE 5.9's editor ticks no play world while any asset compiles
	// (FAssetCompilingManager::UpdateNumRemainingAssets holds Slate's responsive mode, and UEditorEngine::Tick ticks play worlds only while
	// Slate allows expensive tasks): a session's first play stood still 60 to 115 s with the cover painting over it, and at its first tick
	// back the cover lifted on its minute, the world never seen built ("level|90.35|-1.00|timeout"). The gap since the last tick beyond the
	// world's own frame is left out of the minute and the cap; a game, whose world ticks every frame, has none)
	{
		const UWorld* W = GetWorld();
		const double Own = FMath::Max<double>(W ? W->DeltaRealTimeSeconds : 0.0, Dt);
		const double Lost = (Now - Cover16LastTick) - Own;
		Cover16LastTick = Now;
		if (Lost > 1.0)
		{
			Cover16Stall += Lost; ++Cover16Stalls;
			UE_LOG(LogRDList16b, Log, TEXT("RDCOVER16 the world stood still %.1f s under the cover (%.1f s in all, %d times): %d asset compiles left, Slate %s"), Lost, Cover16Stall, Cover16Stalls,
				FAssetCompilingManager::Get().GetNumRemainingAssets(), FSlateThrottleManager::Get().IsAllowingExpensiveTasks() ? TEXT("not throttled") : TEXT("throttled"));
		}
	}
	// (nothing hurts her while she cannot see)
	if (PlayerCombat && Cover16Health > 0.f && !PlayerCombat->IsDead() && PlayerCombat->GetHealth() < Cover16Health) PlayerCombat->SetHealth(Cover16Health);
	// (never more than a minute of the world ticking, whatever waits)
	if (Now - Cover16Start - Cover16Stall > 60.0) { HideCover16(TEXT("timeout")); return; }
	// (the world round her: the town built (or none to build), a pending load put down, the chunks under her made)
	bool bBuilt = true;
	const ARDSection* S = GetSection(FIntPoint::ZeroValue);
	if (bTown)
	{
		const URDGameInstance* GI = URDGameInstance::Of(this);
		bBuilt = !bTownLoading && !bTownTraveling && (!S || !S->IsBuilding()) && (!GI || !GI->bLoadPending) && bTownPlaced && PendingBuilding17 < 0;          // (the list of 2026-11-26: a building's level in)
		if (bBuilt && bWild)
		{
			if (!IsWildReady()) bBuilt = false;
			else if (const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0))
			{
				const FVector L = P->GetActorLocation();
				const int32 Cx = FMath::FloorToInt(L.X / 100.0 / WildChunkM), Cy = FMath::FloorToInt(L.Y / 100.0 / WildChunkM);
				for (int32 I = -1; I <= 1 && bBuilt; ++I) for (int32 J = -1; J <= 1 && bBuilt; ++J)
				{
					const TObjectPtr<ARDWildChunk>* C = WildChunks.Find(FIntPoint(Cx + I, Cy + J));
					// (a chunk under a loaded town's square is dropped for the town's ground: not waited for)
					const bool bUnderTown = WildTownIdx >= 0 && IsInLoadedTown(FVector((Cx + I + 0.5) * WildChunkM * 100.0, (Cy + J + 0.5) * WildChunkM * 100.0, 0.0));
					if (!bUnderTown && (!C || !IsValid(*C) || (*C)->bMaking)) bBuilt = false;
				}
			}
		}
	}
	else bBuilt = bTower24 ? bTowerPlaced24 : (S && !S->IsBuilding());          // (the skyscrapers' level has no sets: the tower is built at play's start)
	if (!bBuilt) { GRDCover34 = FRDCover34(); Cover16ReadyAt = -1.0; Cover16Steady = 0; Cover16Frames = 0; Cover16FrameSum = 0.0; return; }
	if (Cover16ReadyAt < 0.0) { GRDCover34 = FRDCover34(); Cover16ReadyAt = Now; Cover16StallAtReady = Cover16Stall; }
	const double SinceReady = Now - Cover16ReadyAt - (Cover16Stall - Cover16StallAtReady);
	++Cover16Frames; Cover16FrameSum += FApp::GetDeltaTime();
	// (then the frames steadied (ten in a row under 100 ms: the first frames after a town is built took 400 ms, its lights and the
	// global illumination still dark in the test's picture), a second at least for the town's lit rule and the lighting to come in,
	// and the textures: the streamer wanting nothing more; or the cap)
	Cover16Steady = FApp::GetDeltaTime() < 0.1 ? Cover16Steady + 1 : 0;
	const int32 Want = IStreamingManager::Get().GetNumWantingResources();
	bool bSettled34 = true;
	if (CVarRDCover34.GetValueOnGameThread() != 0)
	{
		FRDCover34& Q = GRDCover34; if (Q.From <= 0.0) Q.From = Now;
		++Q.Frames;
		if (Now - Q.From >= 0.5) { Q.Mean[0] = Q.Mean[1]; Q.Mean[1] = Q.Mean[2]; Q.Mean[2] = (Now - Q.From) / Q.Frames; ++Q.Halves; Q.From = Now; Q.Frames = 0; }
		// (35 frames a second is as good as settled; a slower machine or city has settled once a second has brought it no more than a tenth)
		bSettled34 = Q.Halves > 0 && (Q.Mean[2] < 1.0 / 35.0 || (Q.Halves >= 3 && Q.Mean[2] > 0.9 * FMath::Max(Q.Mean[0], Q.Mean[1])));
	}
	if (SinceReady > 1.0 && Cover16Steady >= 10 && Want == 0 && bSettled34) { HideCover16(TEXT("streamed")); return; }
	if (SinceReady > Cover16Cap) HideCover16(TEXT("cap"));
}
