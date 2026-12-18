#include "RD/RDHeroSelect.h"
#include "RD/RDSave.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDHUD.h"
#include "RD/RDUIArt.h"
#include "RD/RDInputSim.h"
#include "RD/RDGameInstance.h"
#include "Engine/Canvas.h"
#include "Engine/Texture2D.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/ConfigCacheIni.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

/** a hero's name as the menu shows it: her title ("MARTIAL ARTIST"), else her name */
static FString RDHSShown(const FRDHeroDef& H) { return (H.Title.IsEmpty() ? H.Name.ToString() : H.Title).ToUpper(); }

DEFINE_LOG_CATEGORY_STATIC(LogRDHeroSelect, Log, All);

// ------------------------------------------------------------------------------------------------ game modes
UClass* ARDHeroGameMode::GetDefaultPawnClassForController_Implementation(AController* InController)
{
	// (the level's actors are there when the player is spawned: the generator says whose pawn it is)
	for (TActorIterator<ARDDungeonGenerator> It(GetWorld()); It; ++It)
		if (const FRDHeroDef* H = It->FindHero(It->ChosenHero()))
			if (H->PawnClass) return H->PawnClass;
	return Super::GetDefaultPawnClassForController_Implementation(InController);
}

APawn* ARDHeroGameMode::SpawnDefaultPawnAtTransform_Implementation(AController* NewPlayer, const FTransform& SpawnTransform)
{
	FActorSpawnParameters Sp;
	Sp.Instigator = GetInstigator();
	Sp.ObjectFlags |= RF_Transient;
	Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	UClass* PawnClass = GetDefaultPawnClassForController(NewPlayer);
	APawn* P = PawnClass ? GetWorld()->SpawnActor<APawn>(PawnClass, SpawnTransform, Sp) : nullptr;
	if (!P) UE_LOG(LogRDHeroSelect, Warning, TEXT("RDHERO no pawn spawned (%s)"), PawnClass ? *PawnClass->GetName() : TEXT("no class"));
	return P;
}

ARDHeroSelectGameMode::ARDHeroSelectGameMode()
{
	DefaultPawnClass = nullptr;
	HUDClass = ARDHeroSelectHUD::StaticClass();
}

// ------------------------------------------------------------------------------------------------ the turntable
ARDHeroSelect::ARDHeroSelect()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ARDHeroSelect::BeginPlay()
{
	Super::BeginPlay();
	ARDDungeonGenerator::ApplyUpscaler31(ARDDungeonGenerator::Upscaler31(), false);          // (the Upscaler from the first screen (PR #164's review))
	ARDDungeonGenerator::ApplyBorderless20();          // (the list of 2026-11-30: windowed fullscreen's chosen size)
	BeginHeroTex20();                                    // (the list of 2026-11-30: the figures' textures in before they are seen)
	BeginMenu20();                                       // (the list of 2026-11-30: the MENU button's pages)
	// (the window's least size from the first screen a packaged game shows (PR #51's review: only the levels set it, and a
	// window dragged small on the menu was saved so))
	ARDDungeonGenerator::ApplyWindowLimits();
	// (the menu opened again from the dungeon shows the hero played last)
	int32 Start = 0;
	if (const AGameModeBase* GM = GetWorld()->GetAuthGameMode())
	{
		const FString Opt = UGameplayStatics::ParseOption(GM->OptionsString, TEXT("Hero"));
		for (int32 I = 0; I < Heroes.Num(); ++I) if (Heroes[I].Name.ToString() == Opt) Start = I;
	}
	Index = -1;
	Show(Start);
	// the menu's music: flat, looped, at the saved volumes (overall and music), faded in over two seconds
	StartMenuMusic25();
	UE_LOG(LogRDHeroSelect, Log, TEXT("RDSELECT %d heroes, showing %s; sounds: move %s, confirm %s"), Heroes.Num(), *GetHeroName().ToString(),
		MenuMoveSound ? *MenuMoveSound->GetName() : TEXT("none"), MenuConfirmSound ? *MenuConfirmSound->GetName() : TEXT("none"));
}

void ARDHeroSelect::StartMenuMusic25()
{
	if (!MenuMusic) return;
	if (MenuMusicComp) { MenuMusicComp->Stop(); MenuMusicComp = nullptr; }
	bMusicFading25 = false;
	float Overall = 1.f, Music = 1.f;
	if (GConfig) { GConfig->GetFloat(TEXT("RandomDungeon.Volume"), TEXT("Overall"), Overall, GGameUserSettingsIni); GConfig->GetFloat(TEXT("RandomDungeon.Volume"), TEXT("Music"), Music, GGameUserSettingsIni); }
	const float Vol = MenuMusicVolume * FMath::Clamp(Overall, 0.f, 1.f) * FMath::Clamp(Music, 0.f, 1.f);
	// (it ends with the menu's level: persisting across the travel, it played on in the town and the castle over their own
	// music (the PR review's find))
	// (not auto-destroyed (the list of 2026-12-07): faded out on START it would be gone, and a test starts it again)
	MenuMusicComp = UGameplayStatics::CreateSound2D(this, MenuMusic, 1.f, 1.f, 0.f, nullptr, false, false);
	// (the user's volumes in the multiplier alone, the fade to the music's own: the Menu's sliders move it (PR #168's review: in both,
	// they counted twice))
	if (MenuMusicComp) { MenuMusicComp->bIsUISound = true; MenuMusicComp->SetVolumeMultiplier(Vol / FMath::Max(MenuMusicVolume, 0.001f)); MenuMusicComp->FadeIn(2.f, MenuMusicVolume); }
	// (a music volume of 0 saved by the Options page plays it silent: said, so a menu with no music is told from one muted)
	UE_LOG(LogRDHeroSelect, Log, TEXT("RDSELECT music %s at %.2f (overall %.2f, music %.2f)%s"), *MenuMusic->GetName(), Vol, Overall, Music, Vol <= 0.001f ? TEXT(": muted by the saved volumes") : TEXT(""));
}

bool ARDHeroSelect::IsMenuMusicPlaying() const { return MenuMusicComp && MenuMusicComp->IsPlaying(); }
FString ARDHeroSelect::GetMenuMusicName() const { return MenuMusicComp && MenuMusicComp->Sound ? MenuMusicComp->Sound->GetName() : FString(); }

void ARDHeroSelect::SetFigureShown(AActor* Figure, bool bShown)
{
	if (!Figure) return;
	Figure->SetActorHiddenInGame(!bShown);
	TArray<AActor*> Attached;
	Figure->GetAttachedActors(Attached, true, true);
	for (AActor* A : Attached) if (A) A->SetActorHiddenInGame(!bShown);
}

void ARDHeroSelect::Show(int32 I)
{
	const int32 N = Heroes.Num();
	if (N == 0) return;
	I = (I % N + N) % N;
	if (I == Index) return;
	const bool bMoved = Index >= 0;          // (the first hero shown at play's start is no move)
	Index = I;
	if (bMoved) PlayMenuSound25(false);
	for (int32 K = 0; K < Figures.Num(); ++K) SetFigureShown(Figures[K], K == Index);
	// (each hero is first seen from the front, then turns)
	Yaw = 0.f;
	ShownTime = GetWorld()->GetTimeSeconds();
}

bool ARDHeroSelect::SimulateKey(FKey Key, bool bDown)
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	return PC && PC->InputKey(FInputKeyEventArgs::CreateSimulated(Key, bDown ? IE_Pressed : IE_Released, bDown ? 1.f : 0.f));
}

bool ARDHeroSelect::IsFigureShown(int32 I) const
{
	const AActor* F = Figures.IsValidIndex(I) ? Figures[I].Get() : nullptr;
	if (!F || F->IsHidden()) return false;
	TArray<AActor*> Attached;
	F->GetAttachedActors(Attached, true, true);
	for (const AActor* A : Attached) if (A && A->IsHidden()) return false;
	return true;
}

bool ARDHeroSelect::Confirm() { return ConfirmWith(FString()); }

bool ARDHeroSelect::ConfirmAutoplay()
{
	if (!bAutoplayButton || !AutoplayLengths.IsValidIndex(AutoplayChoice)) return false;
	return ConfirmWith(FString::Printf(TEXT("?Autoplay=%.0f"), AutoplayLengths[AutoplayChoice]));
}

FString ARDHeroSelect::GetAutoplayLabel() const
{
	const float S = AutoplayLengths.IsValidIndex(AutoplayChoice) ? AutoplayLengths[AutoplayChoice] : 0.f;
	if (S <= 0.f) return TEXT("AUTOPLAY  UNTIL A KEY");
	return S < 60.f ? FString::Printf(TEXT("AUTOPLAY  %.0f S"), S) : FString::Printf(TEXT("AUTOPLAY  %.0f MIN"), S / 60.f);
}

bool ARDHeroSelect::ConfirmWith(const FString& More)
{
	if (TargetLevel.IsEmpty() || !Heroes.IsValidIndex(Index)) return false;
	if (bLeaving25) return true;             // (the list of 2026-12-07: already on the way, the music fading)
	PlayMenuSound25(true);
	if (!bStayOnConfirm) LiftBoard20();         // (the list of 2026-11-30: the textures' board never outlives the screen)
	const FString Options = FString::Printf(TEXT("Hero=%s%s"), *Heroes[Index].Name.ToString(), *More);
	Opened = FString::Printf(TEXT("%s?%s"), *TargetLevel, *Options);
	ConfirmTime = GetWorld()->GetTimeSeconds();
	UE_LOG(LogRDHeroSelect, Log, TEXT("RDSELECT start: %s%s"), *Opened, bStayOnConfirm ? TEXT(" (stays: the reel)") : TEXT(""));
	// (mistward: the game's own mode back before the dungeon: the menu's free pointer would stay on, and the camera would
	// turn only while a button is held)
	if (bMouseUI && !bStayOnConfirm)
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0)) { PC->SetShowMouseCursor(false); PC->SetInputMode(FInputModeGameOnly()); }
	// (Brokenspire: a hero chosen is a new game: nothing carried, an empty purse, a new town)
	if (!bStayOnConfirm) if (URDGameInstance* GI = URDGameInstance::Of(this)) GI->NewGame(Heroes[Index].Name);
	if (!bStayOnConfirm)
	{
		// (the list of 2026-12-07: the music faded out and the level opened after the fade, the keys read no more meanwhile)
		if (MenuMusicFadeOut > 0.f && MenuMusicComp && MenuMusicComp->IsPlaying())
		{
			bLeaving25 = true;
			FadeMenuMusic25(MenuMusicFadeOut);
			const FString Level = TargetLevel;
			GetWorldTimerManager().SetTimer(LeaveTimer25, FTimerDelegate::CreateWeakLambda(this, [this, Level, Options]()
			{
				UGameplayStatics::OpenLevel(this, FName(*Level), true, Options);
			}), MenuMusicFadeOut, false);
		}
		else UGameplayStatics::OpenLevel(this, FName(*TargetLevel), true, Options);
	}
	return true;
}

bool ARDHeroSelect::QuitGame()
{
	if (!bQuitButton) return false;
	++QuitsAsked;
	UE_LOG(LogRDHeroSelect, Log, TEXT("RDSELECT quit%s"), bQuitDryRun ? TEXT(" (dry run: the test)") : TEXT(""));
	if (bQuitDryRun) return true;
	// (in the editor this ends play and leaves the editor as it was; a game quits)
	UKismetSystemLibrary::QuitGame(this, UGameplayStatics::GetPlayerController(this, 0), EQuitPreference::Quit, false);
	return true;
}

bool ARDHeroSelect::ContinueGame()
{
	if (ContinueSlot.IsEmpty()) return false;
	UE_LOG(LogRDHeroSelect, Log, TEXT("RDSELECT continue from %s: %s"), *ContinueSlot, *ContinueInfo);
	LiftBoard20();
	return URDSaveGame::LoadAndOpen(this, ContinueSlot);
}

void ARDHeroSelect::Tick(float Dt)
{
	Super::Tick(Dt);
	ARDDungeonGenerator::KeepWindowLimits();
	TickHeroTex20();
	if (bQuitButton && GetWorld()->GetRealTimeSeconds() - ContinueReadAt > 2.f)
	{
		ContinueReadAt = GetWorld()->GetRealTimeSeconds();
		ContinueSlot = URDSaveGame::Latest();
		ContinueInfo = ContinueSlot.IsEmpty() ? FString() : URDSaveGame::Info(ContinueSlot);
	}
	// (the list of 2026-12-07: START pressed, the music fading before the level opens: no key is read)
	APlayerController* PC = bLeaving25 ? nullptr : UGameplayStatics::GetPlayerController(this, 0);
	if (PC)
	{
		if (!ContinueSlot.IsEmpty() && !IsMenu20Open() && (PC->WasInputKeyJustPressed(EKeys::C) || PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Left))) { ContinueGame(); return; }
		if (!bViewSet && Camera)
		{
			PC->SetViewTarget(Camera);
			PC->bShowMouseCursor = true; PC->bEnableClickEvents = true; PC->bEnableMouseOverEvents = true;
			// (mistward: the pointer stays shown and free: the game's mode hid it and captured it on the first click)
			if (bMouseUI)
			{
				AddTickPrerequisiteActor(PC);           // (a click read the frame after the controller took it in, every frame)
				FInputModeGameAndUI M;
				M.SetHideCursorDuringCapture(false);
				M.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
				PC->SetInputMode(M);
			}
			bViewSet = true;
		}
		// (-RDStartHero=<name>: that hero started at once, the first time the menu ticks; a Shipping game drops a map named on
		// its command line ("In shipping don't allow a map override", the engine's GameInstance), so the package's test had
		// stayed on this menu where it meant to run the castle)
		// (once a game run: the menu loaded again ("Choose another hero") is a new actor, and started the hero again, the PR
		// review's find)
		static bool bRDCommandStartUsed = false;
		if (!bCommandStartDone)
		{
			bCommandStartDone = true;
			FString Want;
			if (!bRDCommandStartUsed && FParse::Value(FCommandLine::Get(), TEXT("RDStartHero="), Want))
			{
				bRDCommandStartUsed = true;
				const int32 K = Heroes.IndexOfByPredicate([&Want](const FRDHeroDef& H) { return H.Name.ToString().Equals(Want, ESearchCase::IgnoreCase); });
				if (K >= 0) Show(K);
				const bool bStarted = K >= 0 && Confirm();
				UE_LOG(LogRDHeroSelect, Log, TEXT("RDSELECT command line hero %s: %s"), *Want, bStarted ? TEXT("started") : K < 0 ? TEXT("no such hero") : TEXT("not started (no level to open)"));
				if (bStarted) return;
			}
			// (-RDMenuPick=<name>: the menu itself steps to that hero, one hero at a time, and starts her with AUTOPLAY (its
			// length -RDMenuAutoplay=<seconds>, one of the menu's); -RDMenuGo=<file>: not before that file exists (a recording
			// that starts on the menu: the recorder makes it once it records). Once a game run.)
			static bool bRDMenuPickUsed = false;
			FString Pick;
			if (!bRDMenuPickUsed && FParse::Value(FCommandLine::Get(), TEXT("RDMenuPick="), Pick))
			{
				bRDMenuPickUsed = true;
				MenuPickTarget = Heroes.IndexOfByPredicate([&Pick](const FRDHeroDef& H) { return H.Name.ToString().Equals(Pick, ESearchCase::IgnoreCase); });
				FParse::Value(FCommandLine::Get(), TEXT("RDMenuGo="), MenuGoFile);
				float S = -1.f;
				// (a length the menu does not offer is added to its choices (the PR review's find: it was dropped, and the menu's own
				// choice used))
				if (FParse::Value(FCommandLine::Get(), TEXT("RDMenuAutoplay="), S) && S >= 0.f)
				{
					int32 K = AutoplayLengths.IndexOfByPredicate([S](float L) { return FMath::IsNearlyEqual(L, S, 0.5f); });
					if (K < 0) K = AutoplayLengths.Add(S);
					AutoplayChoice = K;
				}
				MenuPickNext = GetWorld()->GetTimeSeconds() + 2.f; bMenuPickHeld = false;
				UE_LOG(LogRDHeroSelect, Log, TEXT("RDSELECT menu pick %s: %s"), *Pick, MenuPickTarget >= 0 ? TEXT("stepping to her") : TEXT("no such hero"));
			}
		}
		if (MenuPickTarget >= 0 && GetWorld()->GetTimeSeconds() >= MenuPickNext)
		{
			const float Now = GetWorld()->GetTimeSeconds();
			if (!MenuGoFile.IsEmpty() && !IFileManager::Get().FileExists(*MenuGoFile)) MenuPickNext = Now + 0.25f;
			else if (Index != MenuPickTarget) { Step(1); MenuPickNext = Now + 1.4f; }
			else if (!bMenuPickHeld) { bMenuPickHeld = true; MenuPickNext = Now + 2.5f; }
			else
			{
				const int32 T = MenuPickTarget; MenuPickTarget = -1;
				UE_LOG(LogRDHeroSelect, Log, TEXT("RDSELECT menu pick: AUTOPLAY for %s, %.0f s"), *Heroes[T].Name.ToString(), AutoplayLengths.IsValidIndex(AutoplayChoice) ? AutoplayLengths[AutoplayChoice] : -1.f);
				if (ConfirmAutoplay()) return;
			}
		}
		// (the list of 2026-11-30: the screen's keys wait while the textures' board is up)
		if (Tex20Board.IsValid()) return;
		// (the list of 2026-11-30: while the Menu's pages are open (and the frame they shut in) they have the keys and the pointer;
		// M or the pad's View opens them)
		const bool bMenuNow20 = IsMenu20Open(), bMenu20 = bMenuNow20 || bMenu20OpenLast;
		bMenu20OpenLast = bMenuNow20;
		TickMenuSound25(bMenuNow20);          // (the list of 2026-12-07: the Menu's moves click)
		if (MenuHost20.IsValid() && MenuMusicComp && bMenu20) MenuMusicComp->SetVolumeMultiplier(MenuHost20->UserVolumeOf(TEXT("Music.Menu")));
		if (!bMenu20 && MenuHost20.IsValid() && (PC->WasInputKeyJustPressed(EKeys::M) || PC->WasInputKeyJustPressed(EKeys::Gamepad_Special_Left))) { OpenMenu20(); return; }
		if (bMenu20) Hovered = NAME_None;
		if (!bMenu20)
		{
		if (bMouseUI) TickPointer(PC);
		auto Pressed = [PC](std::initializer_list<FKey> Keys) { for (const FKey& K : Keys) if (PC->WasInputKeyJustPressed(K)) return true; return false; };
		if (Pressed({ EKeys::A, EKeys::Left, EKeys::MouseScrollUp, EKeys::Gamepad_DPad_Left, EKeys::Gamepad_LeftShoulder })) Step(-1);
		if (Pressed({ EKeys::D, EKeys::Right, EKeys::MouseScrollDown, EKeys::Gamepad_DPad_Right, EKeys::Gamepad_RightShoulder })) Step(1);
		// (the left stick: a step when pushed, then one every 0.35 s while held)
		const float Sx = PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
		if (FMath::Abs(Sx) > 0.6f)
		{
			const float Now = GetWorld()->GetTimeSeconds();
			if (Now > StickRepeat) { Step(Sx > 0.f ? 1 : -1); StickRepeat = Now + 0.35f; }
		}
		else StickRepeat = 0.f;
		if (Pressed({ EKeys::Enter, EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_Special_Right })) Confirm();
		// (mistward5: P (the gamepad's Y) starts her autoplay; [ and ] choose how long)
		if (bAutoplayButton)
		{
			if (Pressed({ EKeys::LeftBracket, EKeys::Gamepad_DPad_Down })) StepAutoplayLength(-1);
			if (Pressed({ EKeys::RightBracket, EKeys::Gamepad_DPad_Up })) StepAutoplayLength(1);
			if (Pressed({ EKeys::P, EKeys::Gamepad_FaceButton_Top })) ConfirmAutoplay();
		}
		// (mistward4: Escape or B once asks, again within 3 s quits)
		if (bQuitButton && Pressed({ EKeys::Escape, EKeys::Gamepad_FaceButton_Right }))
		{
			const float Now = GetWorld()->GetTimeSeconds();
			if (Now < QuitArmedUntil) { QuitArmedUntil = -100.f; QuitGame(); }
			else QuitArmedUntil = Now + 3.f;
		}
		// (which device the keys on the screen are for)
		// (B and Escape too: the quit's prompt names the key of the device used last)
		static const FKey PadKeys[] = { EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_DPad_Left, EKeys::Gamepad_DPad_Right, EKeys::Gamepad_LeftShoulder,
			EKeys::Gamepad_RightShoulder, EKeys::Gamepad_Special_Right, EKeys::Gamepad_FaceButton_Right,
			EKeys::Gamepad_FaceButton_Top, EKeys::Gamepad_DPad_Up, EKeys::Gamepad_DPad_Down };
		static const FKey KeyKeys[] = { EKeys::A, EKeys::D, EKeys::Left, EKeys::Right, EKeys::Enter, EKeys::SpaceBar, EKeys::LeftMouseButton, EKeys::Escape, EKeys::P, EKeys::LeftBracket, EKeys::RightBracket };
		for (const FKey& K : PadKeys) if (PC->IsInputKeyDown(K)) bUsingGamepad = true;
		if (FMath::Abs(Sx) > 0.3f) bUsingGamepad = true;
		for (const FKey& K : KeyKeys) if (PC->IsInputKeyDown(K)) bUsingGamepad = false;
		}
	}
	// the turntable turns, and she with it
	Yaw += TurnRate * Dt; Turned += TurnRate * Dt;
	const FRotator R(0.f, FrontYaw + Yaw, 0.f);
	if (Turntable) Turntable->SetActorRotation(R);
	if (Figures.IsValidIndex(Index) && Figures[Index]) Figures[Index]->SetActorRotation(R);
}

void ARDHeroSelect::TickPointer(APlayerController* PC)
{
	float Mx = 0.f, My = 0.f;
	Hovered = NAME_None;
	if (!PC->GetMousePosition(Mx, My)) return;
	const FVector2D M(Mx, My);
	for (const TPair<FName, FBox2D>& B : Buttons) if (B.Value.IsInside(M)) { Hovered = B.Key; break; }
	if (Hovered.IsNone() || !PC->WasInputKeyJustPressed(EKeys::LeftMouseButton)) return;
	++Clicks;
	const FString B = Hovered.ToString();
	if (B == TEXT("Prev")) Step(-1);
	else if (B == TEXT("Next")) Step(1);
	else if (B == TEXT("Start")) Confirm();
	else if (B == TEXT("Quit")) QuitGame();
	else if (B == TEXT("Continue")) ContinueGame();
	else if (B == TEXT("Menu")) OpenMenu20();
	else if (B == TEXT("Auto")) ConfirmAutoplay();
	else if (B == TEXT("AutoLess")) StepAutoplayLength(-1);
	else if (B == TEXT("AutoMore")) StepAutoplayLength(1);
	else if (B.StartsWith(TEXT("Hero_")))
	{
		// (her name again, once she is shown: start as her)
		const int32 I = FCString::Atoi(*B.RightChop(5));
		if (I == Index) Confirm(); else Show(I);
	}
}

TArray<FString> ARDHeroSelect::GetButtons() const
{
	TArray<FString> Out;
	for (const TPair<FName, FBox2D>& B : Buttons) Out.Add(FString::Printf(TEXT("%s|%.1f|%.1f|%.1f|%.1f"), *B.Key.ToString(), B.Value.Min.X, B.Value.Min.Y, B.Value.Max.X, B.Value.Max.Y));
	return Out;
}

FString ARDHeroSelect::SlateKey(FKey Key, bool bDown) { return RDInputSim::Key(GetWorld(), Key, bDown); }
FString ARDHeroSelect::SlateMouseMove(FVector2D Pixel) { return RDInputSim::MouseMove(GetWorld(), Pixel); }
FString ARDHeroSelect::SlateMouseButton(FVector2D Pixel, FKey Button, bool bDown) { return RDInputSim::MouseButton(GetWorld(), Pixel, Button, bDown); }
FString ARDHeroSelect::SlateClearView() { return RDInputSim::ClearView(GetWorld()); }
int32 ARDHeroSelect::SlateRestoreView() { return RDInputSim::RestoreView(); }

// ------------------------------------------------------------------------------------------------ the menu's HUD
static const FLinearColor RDHSInk(0.93f, 0.88f, 0.76f, 1.f);
static const FLinearColor RDHSDim(0.68f, 0.66f, 0.60f, 1.f);
static const FLinearColor RDHSLine(0.75f, 0.65f, 0.45f, 0.9f);

void ARDHeroSelectHUD::NotifyHitBoxClick(FName BoxName)
{
	Super::NotifyHitBoxClick(BoxName);
	if (!Sel || Sel->bMouseUI) return;          // (mistward: the menu's own pointer does it, ARDHeroSelect::TickPointer)
	const FString B = BoxName.ToString();
	if (B == TEXT("Prev")) Sel->Step(-1);
	else if (B == TEXT("Next")) Sel->Step(1);
	else if (B == TEXT("Start")) Sel->Confirm();
	else if (B == TEXT("Quit")) Sel->QuitGame();
	else if (B == TEXT("Continue")) Sel->ContinueGame();
	else if (B == TEXT("Auto")) Sel->ConfirmAutoplay();
	else if (B == TEXT("AutoLess")) Sel->StepAutoplayLength(-1);
	else if (B == TEXT("AutoMore")) Sel->StepAutoplayLength(1);
	else if (B.StartsWith(TEXT("Hero_"))) Sel->Show(FCString::Atoi(*B.RightChop(5)));
}

void ARDHeroSelectHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas) return;
	if (!Sel) for (TActorIterator<ARDHeroSelect> It(GetWorld()); It; ++It) { Sel = *It; break; }
	if (Sel) Sel->Buttons.Reset();           // (a frame that draws none leaves none behind for the pointer)
	if (!Sel || !Sel->Heroes.IsValidIndex(Sel->GetIndex())) return;
	const FRDHeroDef& H = Sel->Heroes[Sel->GetIndex()];
	const float Sc = Canvas->ClipY / 1080.f, Now = GetWorld()->GetTimeSeconds();
	// (the painted interface where the menu has it: the card's board, framed bars, dividers, plates for the names and
	// START, the arrows)
	ArtDrawn.Reset();
	FRDUIDraw UI; UI.Hud = this; UI.Art = &Sel->UIArt; UI.Drawn = &ArtDrawn; UI.Fonts = &Sel->UIFonts; UI.FontCache = &FontCache;
	auto HeightPx = [&](FName Nm, float Hgt) { const FRDUIArt* Ar = UI.Find(Nm); return Ar ? Hgt / FMath::Max((float)Ar->Texture->GetSizeY(), 1.f) : 0.f; };
	UFont* Small = GEngine->GetSmallFont();
	UFont* Medium = GEngine->GetMediumFont();
	const bool bPad = Sel->bUsingGamepad;
	auto Rect = [&](const FVector2D& A, const FVector2D& B, const FLinearColor& C) { if (B.X > A.X && B.Y > A.Y) DrawRect(C, A.X, A.Y, B.X - A.X, B.Y - A.Y); };
	auto Frame = [&](const FVector2D& A, const FVector2D& B, const FLinearColor& C, float T)
	{
		DrawLine(A.X, A.Y, B.X, A.Y, C, T); DrawLine(B.X, A.Y, B.X, B.Y, C, T); DrawLine(B.X, B.Y, A.X, B.Y, C, T); DrawLine(A.X, B.Y, A.X, A.Y, C, T);
	};
	float Tw, Th;
	// ---- the title
	UI.Text(Sel && !Sel->GameTitle.IsEmpty() ? Sel->GameTitle.ToUpper() : FString(TEXT("RANDOM DUNGEON")), RDHSDim, 80.f * Sc, 44.f * Sc, Small, Sc * 1.3f, ERDType::Label);
	UI.Text(TEXT("CHOOSE YOUR HERO"), RDHSInk, 78.f * Sc, 68.f * Sc, Medium, Sc * 2.1f, ERDType::Title);
	// ---- her card (left)
	const float Fade = FMath::Clamp((Now - Sel->ShownTime) / 0.35f, 0.f, 1.f);
	const FLinearColor Ac(H.Accent.R, H.Accent.G, H.Accent.B, Fade);
	auto Ink = [&](const FLinearColor& C) { return FLinearColor(C.R, C.G, C.B, C.A * Fade); };
	const FVector2D A(80.f * Sc, 160.f * Sc);
	const float X = A.X + 34.f * Sc + (UI.Has(TEXT("panel")) ? 18.f * Sc : 0.f), Wd = 720.f * Sc - X - 30.f * Sc;     // (clear of the board's corner ornaments)
	float Y = 0.f;
	// (laid out twice: once to measure how tall the card is, then drawn on it)
	bool bDraw = false;
	auto Text = [&](const FString& T, const FLinearColor& C, float Tx, float Ty, UFont* F, float K, ERDType R = ERDType::Text) { if (bDraw) UI.Text(T, C, Tx, Ty, F, K, R); };
	auto Fill = [&](const FVector2D& P0, const FVector2D& P1, const FLinearColor& C) { if (bDraw) Rect(P0, P1, C); };
	auto Card = [&]()
	{
	Y = A.Y + 22.f * Sc;
	// (her title, not her name: "MARTIAL ARTIST", not "MARTIALARTIST")
	Text(RDHSShown(H), Ac, X, Y, Medium, Sc * 2.6f, ERDType::Title);
	Y += 74.f * Sc;
	// hit points and mana, as bars against the strongest of the heroes
	float MaxHp = 1.f, MaxMp = 1.f;
	for (const FRDHeroDef& O : Sel->Heroes) { MaxHp = FMath::Max(MaxHp, O.MaxHealth); MaxMp = FMath::Max(MaxMp, O.MaxMana); }
	auto Bar = [&](const TCHAR* Label, float V, float Max, const FLinearColor& C, const FString& Note, FName Frame0, FName Fill0)
	{
		if (UI.Has(Frame0))
		{
			// (the painted frame, its fill as far as she has against the strongest)
			const float Bh = 38.f * Sc;
			Text(Label, Ink(RDHSDim), X, Y + 4.f * Sc, Small, Sc * 1.1f, ERDType::Label);
			const FVector2D F0(X + 120.f * Sc, Y - 6.f * Sc), F1(X + Wd - 80.f * Sc, Y - 6.f * Sc + Bh);
			if (bDraw) UI.Bar(Frame0, Fill0, F0, F1, HeightPx(Frame0, Bh), FMath::Clamp(V / Max, 0.f, 1.f), FLinearColor(1.f, 1.f, 1.f, Fade), FLinearColor(1.f, 1.f, 1.f, Fade));
			Text(Note, Ink(RDHSInk), F1.X + 12.f * Sc, Y + 4.f * Sc, Small, Sc * 1.1f);
			Y += 44.f * Sc;
			return;
		}
		Text(Label, Ink(RDHSDim), X, Y, Small, Sc * 1.1f, ERDType::Label);
		const FVector2D B0(X + 130.f * Sc, Y + 2.f * Sc), B1(X + Wd - 90.f * Sc, Y + 20.f * Sc);
		Fill(B0, B1, FLinearColor(0.08f, 0.08f, 0.1f, 0.9f * Fade));
		Fill(B0, FVector2D(B0.X + (B1.X - B0.X) * FMath::Clamp(V / Max, 0.f, 1.f), B1.Y), FLinearColor(C.R, C.G, C.B, Fade));
		Text(Note, Ink(RDHSInk), B1.X + 12.f * Sc, Y, Small, Sc * 1.1f);
		Y += 32.f * Sc;
	};
	Bar(TEXT("HIT POINTS"), H.MaxHealth, MaxHp, FLinearColor(0.25f, 0.75f, 0.3f), FString::Printf(TEXT("%.0f"), H.MaxHealth), TEXT("bar_health"), TEXT("fill_health"));
	Bar(TEXT("MANA"), H.MaxMana, MaxMp, FLinearColor(0.2f, 0.42f, 0.95f), H.MaxMana > 0.f ? FString::Printf(TEXT("%.0f"), H.MaxMana) : FString(TEXT("none")), TEXT("bar_mana"), TEXT("fill_mana"));
	// her other numbers on one line: the mana that comes back, her bonuses, the roll
	{
		TArray<TPair<FString, FString>> St;
		if (H.MaxMana > 0.f) St.Add({ TEXT("MANA BACK"), FString::Printf(TEXT("%.1f a second"), H.ManaPerSecond) });
		if (H.MeleeBonus > 0.f) St.Add({ TEXT("MELEE"), FString::Printf(TEXT("+%.0f%% damage"), H.MeleeBonus * 100.f) });
		if (H.RangedBonus > 0.f) St.Add({ TEXT("RANGED"), FString::Printf(TEXT("+%.0f%% damage"), H.RangedBonus * 100.f) });
		// (the Martial Artist: her knives' bonus, her dash)
		for (const TPair<FString, float>& P : H.TypeBonus) if (P.Value > 0.f) St.Add({ P.Key.Equals(TEXT("short blades")) ? FString(TEXT("KNIVES")) : P.Key.ToUpper(), FString::Printf(TEXT("+%.0f%% damage"), P.Value * 100.f) });
		if (H.RollClip) St.Add({ TEXT("DODGE"), TEXT("roll") });
		if (H.DashClip) St.Add({ TEXT("DASH"), TEXT("forward") });
		float Sx = X;
		for (const TPair<FString, FString>& P : St)
		{
			Text(P.Key, Ink(RDHSDim), Sx, Y, Small, Sc * 1.05f, ERDType::Label); UI.TextSize(P.Key, Tw, Th, Small, Sc * 1.05f, ERDType::Label); Sx += Tw + 8.f * Sc;
			Text(P.Value, Ac, Sx, Y, Small, Sc * 1.05f); UI.TextSize(P.Value, Tw, Th, Small, Sc * 1.05f); Sx += Tw + 28.f * Sc;
		}
		if (St.Num()) Y += 28.f * Sc;
	}
	Y += 14.f * Sc;
	auto Section = [&](const TCHAR* Head)
	{
		Text(Head, Ac, X, Y, Small, Sc * 1.05f, ERDType::Label);
		Y += 24.f * Sc;
		if (UI.Has(TEXT("divider")))
		{
			// (at its own proportions: a stretch smears its middle gem)
			if (bDraw) UI.Fit(TEXT("divider"), FVector2D(X - 6.f * Sc, Y - 16.f * Sc), FVector2D(X + Wd + 6.f * Sc, Y + 12.f * Sc), FLinearColor(1.f, 1.f, 1.f, Fade));
		}
		else Fill(FVector2D(X, Y - 3.f * Sc), FVector2D(X + Wd, Y - 2.f * Sc), FLinearColor(0.75f, 0.65f, 0.45f, 0.35f * Fade));
		Y += 6.f * Sc;
	};
	// (a line wrapped at the card's width)
	auto Wrapped = [&](const FString& T, float Indent, const FLinearColor& C)
	{
		TArray<FString> Words; T.ParseIntoArray(Words, TEXT(" "));
		FString Cur;
		for (const FString& W : Words)
		{
			const FString Try = Cur.IsEmpty() ? W : Cur + TEXT(" ") + W;
			UI.TextSize(Try, Tw, Th, Small, Sc * 1.2f);
			if (Tw > Wd - Indent && !Cur.IsEmpty()) { Text(Cur, C, X + Indent, Y, Small, Sc * 1.2f); Y += Th + 2.f * Sc; Cur = W; }
			else Cur = Try;
		}
		if (!Cur.IsEmpty()) { UI.TextSize(Cur, Tw, Th, Small, Sc * 1.2f); Text(Cur, C, X + Indent, Y, Small, Sc * 1.2f); Y += Th + 6.f * Sc; }
	};
	Section(TEXT("MAIN ABILITIES"));
	for (const FString& L : H.Abilities)
	{
		Fill(FVector2D(X + 4.f * Sc, Y + 9.f * Sc), FVector2D(X + 11.f * Sc, Y + 16.f * Sc), Ac);
		Wrapped(L, 24.f * Sc, Ink(RDHSInk));
	}
	Y += 10.f * Sc;
	if (!H.Armour.IsEmpty()) { Section(TEXT("ARMOUR")); Wrapped(H.Armour, 0.f, Ink(RDHSInk)); Y += 10.f * Sc; }
	if (!H.StartsWith.IsEmpty() || H.Weapons.Num() > 0)
	{
		Section(TEXT("STARTS WITH"));
		if (!H.StartsWith.IsEmpty()) Wrapped(H.StartsWith, 0.f, Ink(RDHSInk));
		// each weapon and spell: its picture in a slot (painted interface), its name, what a blow or a cast does with her bonus
		const float Rh = 56.f * Sc;
		for (const FRDWeaponDef& W : H.Weapons)
		{
			float Tx = X;
			if (UI.Has(W.Icon))
			{
				if (bDraw)
				{
					const FVector2D S0(X, Y), S1(X + Rh, Y + Rh);
					if (!UI.Fit(TEXT("slot"), S0, S1, FLinearColor(1.f, 1.f, 1.f, Fade))) { Rect(S0, S1, FLinearColor(0.03f, 0.035f, 0.05f, 0.8f * Fade)); Frame(S0, S1, Ink(RDHSLine), 1.f * Sc); }
					UI.Fit(W.Icon, S0 + FVector2D(8.f * Sc), S1 - FVector2D(8.f * Sc), FLinearColor(1.f, 1.f, 1.f, Fade));
				}
				Tx = X + Rh + 14.f * Sc;
			}
			float Bonus = !W.bSpell ? H.MeleeBonus : (W.BoltMesh ? H.RangedBonus : 0.f);
			if (!W.bSpell || W.BoltMesh) if (const float* Tb = H.TypeBonus.Find(W.WeaponType)) Bonus += *Tb;
			// (the list of 2026-12-17, PR 16: its damage's type, "23 Slash damage a blow"; 979 types writes the menu's heroes' types)
			const FString Ty29 = RDCardTypeWord29(W.DamageType);
			FString What = !W.bSpell ? FString::Printf(TEXT("%.0f %sdamage a blow, reach %.1f m"), W.Damage * (1.f + Bonus), *Ty29, W.Reach / 100.f)
			                         : FString::Printf(TEXT("%.0f %sdamage a %s, flies %.0f m"), W.Damage * (1.f + Bonus), *Ty29, W.BoltMesh ? TEXT("bolt") : TEXT("cast"), W.Reach / 100.f);
			if (W.ManaCost > 0.f) What += FString::Printf(TEXT(", %.0f mana"), W.ManaCost);
			// (a summoning is no bolt: "0 damage a cast, flies 14 m" said nothing of what it does)
			if (W.ManaShare > 0.f)
				What = FMath::IsNearlyEqual(W.ManaShare, 0.5f) ? FString::Printf(TEXT("calls fighters to her side, half her mana (%.0f)"), W.ManaCost)
				                                               : FString::Printf(TEXT("calls fighters to her side, %.0f%% of her mana (%.0f)"), W.ManaShare * 100.f, W.ManaCost);
			Text(W.Name.ToString().ToUpper(), Ink(RDHSInk), Tx, Y + 6.f * Sc, Small, Sc * 1.25f, ERDType::Title);
			Text(What, Ink(RDHSDim), Tx, Y + 31.f * Sc, Small, Sc * 1.05f);
			Y += Rh + 8.f * Sc;
		}
	}
	};
	Card();
	const FVector2D B(720.f * Sc, FMath::Min(Y + 18.f * Sc, Canvas->ClipY - 170.f * Sc));
	if (const FRDUIArt* Pa = UI.Find(TEXT("panel")))
	{
		// (the painted board reaches beyond the card: its frame sits round the text)
		const float Ext = 32.f * Sc;
		UI.Nine(TEXT("panel"), A - FVector2D(Ext), B + FVector2D(Ext), Ext * 1.6f / FMath::Max((float)Pa->Border.X * Pa->Texture->GetSizeX(), 1.f));
	}
	else
	{
		Rect(A, B, FLinearColor(0.03f, 0.035f, 0.05f, 0.82f));
		Frame(A, B, RDHSLine, 2.f * Sc);
		Rect(A, FVector2D(A.X + 6.f * Sc, B.Y), Ac);
	}
	bDraw = true;
	Card();
	// ---- the heroes along the bottom (a click shows one), the arrows, START
	// (mistward: kept for the menu's own pointer, not as the engine's hit boxes: a hit box that takes a click keeps it from the
	// player controller's keys; the one the pointer is over gets a lit frame)
	auto Button = [&](const FVector2D& P0, const FVector2D& P1, FName Name)
	{
		if (!Sel->bMouseUI) { AddHitBox(P0, P1 - P0, Name, true); return; }
		Sel->Buttons.Add({ Name, FBox2D(P0, P1) });
		if (Sel->Hovered == Name) Frame(P0 - FVector2D(3.f * Sc), P1 + FVector2D(3.f * Sc), FLinearColor(1.f, 0.85f, 0.45f, 0.95f), 2.f * Sc);
	};
	const int32 N = Sel->Heroes.Num();
	const float Tb = 210.f * Sc, Tg = 14.f * Sc, Ty = Canvas->ClipY - 130.f * Sc, Tbh = 52.f * Sc;
	const float T0 = (Canvas->ClipX - (N * Tb + (N - 1) * Tg)) * 0.5f;
	for (int32 I = 0; I < N; ++I)
	{
		const FRDHeroDef& O = Sel->Heroes[I];
		const bool bOn = I == Sel->GetIndex();
		const FVector2D P0(T0 + I * (Tb + Tg), Ty), P1 = P0 + FVector2D(Tb, Tbh);
		if (UI.Has(TEXT("button")))
		{
			// (the plate, lit in her colour when she is the one shown)
			UI.Nine(TEXT("button"), P0, P1, HeightPx(TEXT("button"), Tbh),
			        bOn ? FLinearColor(0.75f + O.Accent.R * 0.5f, 0.75f + O.Accent.G * 0.5f, 0.75f + O.Accent.B * 0.5f) : FLinearColor(0.55f, 0.55f, 0.55f));
			if (bOn) Frame(P0 + FVector2D(2.f * Sc), P1 - FVector2D(2.f * Sc), O.Accent, 2.f * Sc);
		}
		else
		{
			Rect(P0, P1, bOn ? FLinearColor(O.Accent.R * 0.35f, O.Accent.G * 0.35f, O.Accent.B * 0.35f, 0.95f) : FLinearColor(0.04f, 0.045f, 0.06f, 0.85f));
			Frame(P0, P1, bOn ? O.Accent : FLinearColor(0.40f, 0.38f, 0.34f), (bOn ? 3.f : 1.f) * Sc);
		}
		const FString Nm = RDHSShown(O);
		UI.TextSize(Nm, Tw, Th, Medium, Sc * 1.1f, ERDType::Title);
		UI.Text(Nm, bOn ? FLinearColor::White : RDHSDim, (P0.X + P1.X - Tw) * 0.5f, (P0.Y + P1.Y - Th) * 0.5f, Medium, Sc * 1.1f, ERDType::Title);
		Button(P0, P1, FName(*FString::Printf(TEXT("Hero_%d"), I)));
	}
	// the arrows either side
	{
		const float Ax0 = T0 - Tg - 56.f * Sc, Ax1 = T0 + N * Tb + (N - 1) * Tg + Tg;
		for (int32 K = 0; K < 2; ++K)
		{
			const FVector2D P0(K == 0 ? Ax0 : Ax1, Ty), P1 = P0 + FVector2D(56.f * Sc, Tbh);
			// (the painted arrowhead points right: the left one is mirrored)
			if (!UI.Fit(TEXT("arrow"), P0 - FVector2D(4.f * Sc), P1 + FVector2D(4.f * Sc), FLinearColor::White, K == 0))
			{
				Rect(P0, P1, FLinearColor(0.04f, 0.045f, 0.06f, 0.85f)); Frame(P0, P1, RDHSLine, 1.5f * Sc);
				const TCHAR* G = K == 0 ? TEXT("<") : TEXT(">");
				UI.TextSize(G, Tw, Th, Medium, Sc * 1.4f);
				UI.Text(G, RDHSInk, (P0.X + P1.X - Tw) * 0.5f, (P0.Y + P1.Y - Th) * 0.5f, Medium, Sc * 1.4f);
			}
			Button(P0, P1, K == 0 ? FName(TEXT("Prev")) : FName(TEXT("Next")));
		}
	}
	// START (bottom right)
	float StartTop = Canvas->ClipY - 240.f * Sc, StartRight = Canvas->ClipX - 80.f * Sc;
	{
		const FString St = FString::Printf(TEXT("START AS %s"), *RDHSShown(H));
		UI.TextSize(St, Tw, Th, Medium, Sc * 1.3f, ERDType::Title);
		const float Pulse = 0.75f + 0.25f * FMath::Sin(Now * 3.f);
		const float Wide = UI.Has(TEXT("button")) ? 50.f * Sc : 0.f;      // (the plate's rim and rivets want room)
		const FVector2D P1(Canvas->ClipX - 80.f * Sc + Wide * 0.5f, Canvas->ClipY - 170.f * Sc + Wide * 0.25f), P0 = P1 - FVector2D(Tw + 60.f * Sc + Wide, Th + 30.f * Sc + Wide * 0.5f);
		if (UI.Has(TEXT("button")))
		{
			UI.Nine(TEXT("button"), P0, P1, HeightPx(TEXT("button"), P1.Y - P0.Y),
			        FLinearColor(0.6f + H.Accent.R * 0.6f * Pulse, 0.6f + H.Accent.G * 0.6f * Pulse, 0.6f + H.Accent.B * 0.6f * Pulse));
			Frame(P0 + FVector2D(3.f * Sc), P1 - FVector2D(3.f * Sc), FLinearColor(H.Accent.R, H.Accent.G, H.Accent.B, 0.5f + 0.5f * Pulse), 2.f * Sc);
		}
		else
		{
			Rect(P0, P1, FLinearColor(H.Accent.R * 0.45f * Pulse, H.Accent.G * 0.45f * Pulse, H.Accent.B * 0.45f * Pulse, 0.95f));
			Frame(P0, P1, H.Accent, 3.f * Sc);
		}
		if (Wide > 0.f) UI.Text(St, FLinearColor(0.f, 0.f, 0.f, 0.8f), (P0.X + P1.X - Tw) * 0.5f + 2.f * Sc, (P0.Y + P1.Y - Th) * 0.5f + 2.f * Sc, Medium, Sc * 1.3f, ERDType::Title);
		UI.Text(St, FLinearColor::White, (P0.X + P1.X - Tw) * 0.5f, (P0.Y + P1.Y - Th) * 0.5f, Medium, Sc * 1.3f, ERDType::Title);
		Button(P0, P1, TEXT("Start"));
		StartTop = P0.Y; StartRight = P1.X;
	}
	// mistward5: AUTOPLAY over START, its length between two arrows
	if (Sel->bAutoplayButton)
	{
		const FString Au = Sel->GetAutoplayLabel();
		UI.TextSize(Au, Tw, Th, Medium, Sc * 1.0f, ERDType::Title);
		const float Wide = UI.Has(TEXT("button")) ? 40.f * Sc : 0.f, Ar = 46.f * Sc, Gp = 8.f * Sc;
		const FVector2D Q1(StartRight - Ar - Gp, StartTop - 18.f * Sc), Q0 = Q1 - FVector2D(Tw + 50.f * Sc + Wide, Th + 22.f * Sc + Wide * 0.5f);
		if (UI.Has(TEXT("button"))) UI.Nine(TEXT("button"), Q0, Q1, HeightPx(TEXT("button"), Q1.Y - Q0.Y), FLinearColor(0.75f, 0.8f, 0.9f));
		else { Rect(Q0, Q1, FLinearColor(0.04f, 0.05f, 0.08f, 0.9f)); Frame(Q0, Q1, RDHSLine, 2.f * Sc); }
		UI.Text(Au, RDHSInk, (Q0.X + Q1.X - Tw) * 0.5f, (Q0.Y + Q1.Y - Th) * 0.5f, Medium, Sc * 1.0f, ERDType::Title);
		Button(Q0, Q1, TEXT("Auto"));
		for (int32 K = 0; K < 2; ++K)
		{
			const FVector2D A0(K == 0 ? Q0.X - Gp - Ar : Q1.X + Gp, Q0.Y), A1 = A0 + FVector2D(Ar, Q1.Y - Q0.Y);
			if (!UI.Fit(TEXT("arrow"), A0, A1, FLinearColor::White, K == 0))
			{
				Rect(A0, A1, FLinearColor(0.04f, 0.045f, 0.06f, 0.85f)); Frame(A0, A1, RDHSLine, 1.5f * Sc);
				const TCHAR* G = K == 0 ? TEXT("<") : TEXT(">");
				UI.TextSize(G, Tw, Th, Medium, Sc * 1.2f);
				UI.Text(G, RDHSInk, (A0.X + A1.X - Tw) * 0.5f, (A0.Y + A1.Y - Th) * 0.5f, Medium, Sc * 1.2f);
			}
			Button(A0, A1, K == 0 ? FName(TEXT("AutoLess")) : FName(TEXT("AutoMore")));
		}
	}
	// mistward4: QUIT (upper right); Escape pressed once: a line asks for it again
	if (Sel->bQuitButton)
	{
		const FString Q = TEXT("QUIT GAME");
		UI.TextSize(Q, Tw, Th, Medium, Sc * 1.05f, ERDType::Title);
		const float Wide = UI.Has(TEXT("button")) ? 40.f * Sc : 0.f;
		const FVector2D P1(Canvas->ClipX - 60.f * Sc, 48.f * Sc + Th + 24.f * Sc + Wide * 0.5f), P0(P1.X - Tw - 50.f * Sc - Wide, 48.f * Sc);
		const bool bArmed = Now < Sel->QuitArmedUntil;
		if (UI.Has(TEXT("button"))) UI.Nine(TEXT("button"), P0, P1, HeightPx(TEXT("button"), P1.Y - P0.Y), bArmed ? FLinearColor(1.2f, 0.6f, 0.5f) : FLinearColor(0.7f, 0.68f, 0.66f));
		else { Rect(P0, P1, FLinearColor(0.04f, 0.045f, 0.06f, 0.88f)); Frame(P0, P1, bArmed ? FLinearColor(1.f, 0.4f, 0.3f) : RDHSLine, 2.f * Sc); }
		UI.Text(Q, bArmed ? FLinearColor(1.f, 0.75f, 0.65f) : RDHSInk, (P0.X + P1.X - Tw) * 0.5f, (P0.Y + P1.Y - Th) * 0.5f, Medium, Sc * 1.05f, ERDType::Title);
		Button(P0, P1, TEXT("Quit"));
		if (bArmed)
		{
			const FString Ask = bPad ? TEXT("press B again to quit") : TEXT("press Escape again to quit");
			UI.TextSize(Ask, Tw, Th, Small, Sc * 1.1f);
			UI.Text(Ask, FLinearColor(1.f, 0.75f, 0.65f), P1.X - Tw, P1.Y + 10.f * Sc, Small, Sc * 1.1f);
		}
		// (a saved game: CONTINUE under it, what the save holds beside)
		if (!Sel->ContinueSlot.IsEmpty())
		{
			const FString Cn = TEXT("CONTINUE");
			UI.TextSize(Cn, Tw, Th, Medium, Sc * 1.05f, ERDType::Title);
			const FVector2D C1(P1.X, P1.Y + 46.f * Sc + Th + 24.f * Sc + Wide * 0.5f), C0(C1.X - Tw - 50.f * Sc - Wide, P1.Y + 46.f * Sc);
			if (UI.Has(TEXT("button"))) UI.Nine(TEXT("button"), C0, C1, HeightPx(TEXT("button"), C1.Y - C0.Y), FLinearColor(0.75f, 0.9f, 0.75f));
			else { Rect(C0, C1, FLinearColor(0.04f, 0.06f, 0.045f, 0.88f)); Frame(C0, C1, RDHSLine, 2.f * Sc); }
			UI.Text(Cn, RDHSInk, (C0.X + C1.X - Tw) * 0.5f, (C0.Y + C1.Y - Th) * 0.5f, Medium, Sc * 1.05f, ERDType::Title);
			Button(C0, C1, TEXT("Continue"));
			TArray<FString> Ip; Sel->ContinueInfo.ParseIntoArray(Ip, TEXT("|"), false);
			const FString Line = Ip.Num() >= 4 ? FString::Printf(TEXT("%s  ·  %s  ·  %s"), *Ip[3], *Ip[2], *Ip[0]) : Sel->ContinueInfo;
			UI.TextSize(Line, Tw, Th, Small, Sc * 1.0f);
			UI.Text(Line, RDHSInk, C1.X - Tw, C1.Y + 8.f * Sc, Small, Sc * 1.0f);
		}
		// (the list of 2026-11-30: MENU under them: Load a Game, Gameplay, Options)
		if (Sel->GetMenuHost20())
		{
			const FString Mn = TEXT("MENU");
			float Mw, Mh; UI.TextSize(Mn, Mw, Mh, Medium, Sc * 1.05f, ERDType::Title);
			const float Below = Sel->ContinueSlot.IsEmpty() ? P1.Y : P1.Y + 46.f * Sc + Mh + 24.f * Sc + Wide * 0.5f + 34.f * Sc;
			const FVector2D M1(P1.X, Below + 46.f * Sc + Mh + 24.f * Sc + Wide * 0.5f), M0(M1.X - Mw - 50.f * Sc - Wide, Below + 46.f * Sc);
			if (UI.Has(TEXT("button"))) UI.Nine(TEXT("button"), M0, M1, HeightPx(TEXT("button"), M1.Y - M0.Y), FLinearColor(0.8f, 0.8f, 0.95f));
			else { Rect(M0, M1, FLinearColor(0.04f, 0.045f, 0.065f, 0.88f)); Frame(M0, M1, RDHSLine, 2.f * Sc); }
			UI.Text(Mn, RDHSInk, (M0.X + M1.X - Mw) * 0.5f, (M0.Y + M1.Y - Mh) * 0.5f, Medium, Sc * 1.05f, ERDType::Title);
			Button(M0, M1, TEXT("Menu"));
		}
	}
	// the keys
	FString Keys = bPad ? TEXT("D-pad, left stick or LB / RB  another hero      A  start")
	                    : Sel->bMouseUI ? TEXT("click a name  that hero      click START or her name again  start      A / D, arrows or wheel  another hero      Enter  start")
	                                    : TEXT("A / D, arrows or wheel  another hero      Enter or Space  start      or click");
	if (Sel->bAutoplayButton) Keys += bPad ? TEXT("      Y  autoplay") : TEXT("      P  autoplay   [ ]  its length");
	if (Sel->GetMenuHost20()) Keys += bPad ? TEXT("      View  menu") : TEXT("      M  menu");
	if (Sel->bQuitButton) Keys += bPad ? TEXT("      B  quit") : TEXT("      Esc  quit");
	UI.TextSize(Keys, Tw, Th, Small, Sc * 1.1f);
	Rect(FVector2D((Canvas->ClipX - Tw) * 0.5f - 16.f * Sc, Canvas->ClipY - 62.f * Sc), FVector2D((Canvas->ClipX + Tw) * 0.5f + 16.f * Sc, Canvas->ClipY - 50.f * Sc + Th), FLinearColor(0.03f, 0.035f, 0.05f, 0.75f));
	UI.Text(Keys, RDHSInk, (Canvas->ClipX - Tw) * 0.5f, Canvas->ClipY - 56.f * Sc, Small, Sc * 1.1f);
	// (the list of 2026-11-30: the Menu's open page over the screen, drawn as the Escape menu draws it)
	if (ARDDungeonGenerator* Hm = Sel->GetMenuHost20(); Hm && Hm->IsMenuOpen()) { Sel->Buttons.Reset(); RDMenuDraw20(this, Canvas, UI, Hm, Sc); }
}
