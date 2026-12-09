// random_dungeonmagic_level4: choosing the hero before the dungeon loads.
// The menu level (random_dungeonmagic_level4_select, built by pipeline/unreal/826) is a lit studio with a turntable: the
// hero shown turns on it with her weapons in her hands, and the HUD (ARDHeroSelectHUD) lists what she can do. Left /
// right (A / D, the arrows, the D-pad, the left stick, the mouse wheel; or a click on her name) shows the next one;
// Enter, Space, the gamepad's A or a click on START opens the dungeon level with ?Hero=<her name>. There
// ARDHeroGameMode spawns that hero's pawn and the generator takes her data (ARDDungeonGenerator::ApplyHero).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "RDTypes.h"
#include "RDHeroSelect.generated.h"

/** the dungeon's game mode: her pawn is the one of the hero in ?Hero= (else the generator's DefaultHero) */
UCLASS()
class CLAUDE_UE5_API ARDHeroGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	virtual UClass* GetDefaultPawnClassForController_Implementation(AController* InController) override;
	/** her pawn is always made, moved off what overlaps it where it can: Brokenspire is planned from a new seed every game,
	 *  and a building or animal on the level's player start left her with no pawn at all (the engine's default does not
	 *  spawn into a collision); the town puts her in its square once she is there */
	virtual APawn* SpawnDefaultPawnAtTransform_Implementation(AController* NewPlayer, const FTransform& SpawnTransform) override;
};

/** the menu's game mode: no pawn (the view is the studio's camera), the menu's HUD */
UCLASS()
class CLAUDE_UE5_API ARDHeroSelectGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	ARDHeroSelectGameMode();
};

/** the turntable and the choice (placed in the menu level, filled by pipeline/unreal/826) */
UCLASS()
class CLAUDE_UE5_API ARDHeroSelect : public AActor
{
	GENERATED_BODY()
public:
	ARDHeroSelect();
	/** the heroes, in the order shown (names, titles, what they can do, their stats) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heroes") TArray<FRDHeroDef> Heroes;
	/** per hero: the figure that stands on the turntable (its weapons are actors attached to it); the others are hidden */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heroes") TArray<TObjectPtr<AActor>> Figures;
	/** turned with the figure */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heroes") TObjectPtr<AActor> Turntable;
	/** the view */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heroes") TObjectPtr<AActor> Camera;
	/** what START opens (with ?Hero=<name>) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heroes") FString TargetLevel = TEXT("/Game/RandomDungeon/Maps/random_dungeonmagic_level4");
	/** the line over "CHOOSE YOUR HERO" (mistward_castle: its name) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heroes") FString GameTitle = TEXT("RANDOM DUNGEON");
	/** degrees a second */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heroes") float TurnRate = 28.f;
	/** the menu's own music (the user's of 2026-11-02: thematic, not the dungeon's), looped flat at its volume times the saved
	 *  overall and music volumes (GameUserSettings' [RandomDungeon.Volume], the Escape menu's sliders); faded in */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heroes") TObjectPtr<class USoundBase> MenuMusic;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heroes") float MenuMusicVolume = 0.8f;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Heroes") bool IsMenuMusicPlaying() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Heroes") FString GetMenuMusicName() const;
	/** the turntable's yaw when a hero is first shown (her face to the camera) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heroes") float FrontYaw = 0.f;

	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Heroes") void Show(int32 Index);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Heroes") void Step(int32 Delta) { Show(Index + Delta); }
	/** opens the dungeon with the hero shown; false when it cannot (no target) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Heroes") bool Confirm();
	/** the same with more options on the URL (?Autoplay=...) */
	bool ConfirmWith(const FString& More);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Heroes") int32 GetIndex() const { return Index; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Heroes") FName GetHeroName() const { return Heroes.IsValidIndex(Index) ? Heroes[Index].Name : NAME_None; }
	/** how far the turntable has turned since play began (degrees; tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Heroes") float GetTurned() const { return Turned; }
	/** tests: a key pressed (or let go) as if on the keyboard or the gamepad, through the player controller (as
	 *  URDCombatComponent::SimulateKey); the menu reads it as a real press */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Heroes") bool SimulateKey(FKey Key, bool bDown);
	/** tests: the figure of that hero is seen (not hidden in the game), with every weapon attached to it */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Heroes") bool IsFigureShown(int32 I) const;
	/** the URL START opened ("" before; tests) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Heroes") FString Opened;
	/** the demo reel: START is pressed (Opened and ConfirmTime say so, the HUD's button lights) but the menu stays (a
	 *  Movie Render Queue render cannot follow the game into another level; the reel shows the dungeon from renders of its own) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heroes") bool bStayOnConfirm = false;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Heroes") float ConfirmTime = -100.f;
	/** mistward (the user's of 2026-10-27): the mouse chooses. The pointer stays shown and free (the game's own mode hid it
	 *  and captured it on a click); a click on a hero's name shows her, on the name of the one shown or on START starts; the
	 *  arrows step. (Without it the HUD's hit boxes do the same through the engine's click events.) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heroes") bool bMouseUI = false;
	/** mistward4 (the user's of 2026-10-31): a QUIT button in the upper right ends the game (in the editor: ends play);
	 *  Escape (or the gamepad's B) asks first and quits when pressed again within 3 s */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heroes") bool bQuitButton = false;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Heroes") bool QuitGame();
	/** a game saved to disk (RDSave.cpp): CONTINUE under QUIT (or C, the pad's X) loads the newest, the autosave or the saved
	 *  game; which and what it says, read every 2 s */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Heroes") FString ContinueSlot;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Heroes") FString ContinueInfo;
	float ContinueReadAt = -100.f;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Heroes") bool ContinueGame();
	/** mistward5 (the list of 2026-10-31b): AUTOPLAY over START opens the castle with the hero shown played by the game
	 *  (?Autoplay=<seconds>); the arrows beside it (or [ and ]) choose how long; P starts it */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heroes") bool bAutoplayButton = false;
	/** the lengths offered (seconds; 0: until a key of the player's) and the one chosen */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heroes") TArray<float> AutoplayLengths = { 60.f, 120.f, 300.f, 600.f, 1800.f, 0.f };
	UPROPERTY(BlueprintReadWrite, Category = "RandomDungeon|Heroes") int32 AutoplayChoice = 2;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Heroes") bool ConfirmAutoplay();
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Heroes") FString GetAutoplayLabel() const;
	void StepAutoplayLength(int32 Delta) { if (AutoplayLengths.Num() > 0) { AutoplayChoice = (AutoplayChoice + Delta + AutoplayLengths.Num()) % AutoplayLengths.Num(); PlayMenuSound25(false); } }
	/** the list of 2026-12-07, PR 12 (RDHeroMenu20.cpp): "switching from option to option should have some kind of sound. there should also be
	 *  some kind of music playing". A short click each time the selection moves (another hero, the autoplay's length, the Menu's cursor, page or
	 *  a line's value), once a move: the keys are read as just pressed and the stick repeats every 0.35 s, so a held key clicks once; never two
	 *  within MenuSoundGap seconds (a slider dragged). A confirm on START and on the Menu opened. Both at their volume times the saved overall and
	 *  action volumes (the Menu's sliders move them as they play). Set by pipeline/unreal/968 menu. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heroes") TObjectPtr<class USoundBase> MenuMoveSound;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heroes") TObjectPtr<class USoundBase> MenuConfirmSound;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heroes") float MenuSoundVolume = 0.6f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heroes") float MenuSoundGap = 0.08f;
	/** START: the music fades out over these seconds, and the level opens after them (0: at once, as before) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heroes") float MenuMusicFadeOut = 0.8f;
	/** tests: the selection's moves seen, the clicks and confirms played (a sound started), the last "<kind>|<sound>|<volume>" */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Heroes") int32 MenuMoves25 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Heroes") int32 MenuMovesPlayed25 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Heroes") int32 MenuConfirmsPlayed25 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Heroes") FString LastMenuSound25;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Heroes") bool IsMenuSoundPlaying25() const;
	/** the music faded out over Seconds (START does it); StartMenuMusic25 starts it again (BeginPlay's, faded in) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Heroes") void FadeMenuMusic25(float Seconds);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Heroes") void StartMenuMusic25();
	/** "<playing>|<sound>|<volume multiplier>|<looping>|<fading out>" (tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Heroes") FString GetMenuMusic25() const;
	void PlayMenuSound25(bool bConfirm);
	void TickMenuSound25(bool bMenuOpenNow);
	float MenuVolume25(int32 Category) const;
	FString Menu20State25;
	bool bMenu20Was25 = false, bLeaving25 = false, bMusicFading25 = false;
	double MenuSoundAt25 = -100.0;
	TWeakObjectPtr<class UAudioComponent> MenuSoundComp25;
	FTimerHandle LeaveTimer25;
	/** tests: QUIT only says what it would do */
	UPROPERTY(BlueprintReadWrite, Category = "RandomDungeon|Heroes") bool bQuitDryRun = false;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Heroes") int32 QuitsAsked = 0;
	/** Escape pressed once: until when a second one quits (the HUD says so meanwhile) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Heroes") float QuitArmedUntil = -100.f;
	/** -RDStartHero=<name> on the command line: that hero started at once, once a game run (a Shipping game ignores a map
	 *  named on the command line, so its test reaches the dungeon through the menu: package_mistward.ps1 -Test) */
	bool bCommandStartDone = false;
	/** -RDMenuPick=<name>: the hero the menu steps to and starts with AUTOPLAY (-1: none); -RDMenuGo=<file>: not before it exists */
	int32 MenuPickTarget = -1;
	float MenuPickNext = 0.f;
	bool bMenuPickHeld = false;
	FString MenuGoFile;
	/** tests: input the way the devices send it (RDInputSim); "" when sent, else why not. A pixel is the HUD canvas's. */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Heroes") FString SlateKey(FKey Key, bool bDown);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Heroes") FString SlateMouseMove(FVector2D Pixel);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Heroes") FString SlateMouseButton(FVector2D Pixel, FKey Button, bool bDown);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Heroes") FString SlateClearView();
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Heroes") int32 SlateRestoreView();
	/** the HUD's buttons as drawn last frame: "<name>|<x0>|<y0>|<x1>|<y1>" (Hero_<i>, Prev, Next, Start) (tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Heroes") TArray<FString> GetButtons() const;
	/** the list of 2026-11-30, PR 2 (RDHeroTex20.cpp): the figures' textures asked for in full, the screen behind the loading board until
	 *  they are in; tests: "heromenu|<on>|<textures>|<not in when seen>|<seen at s>|<all in at s>" (plain members: no UPROPERTY, so a
	 *  package may still be staged on the cook before it) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Heroes") FString GetHeroTex20() const;
	/** the list of 2026-11-30, PR 3 (RDHeroMenu20.cpp): the MENU button (M, the pad's View): the Escape menu's own pages (Load a Game,
	 *  Gameplay, Options) run by a menu-only generator this screen spawns (where it has QUIT GAME: the game's menu) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Heroes") bool OpenMenu20();
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Heroes") class ARDDungeonGenerator* GetMenuHost20() const { return MenuHost20.Get(); }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Heroes") bool IsMenu20Open() const;
	void BeginMenu20();
	TWeakObjectPtr<class ARDDungeonGenerator> MenuHost20;
	bool bMenu20OpenLast = false;
	void BeginHeroTex20();
	void TickHeroTex20();
	void ForceHeroTex20();
	void LiftBoard20();
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	int32 HeroTexNotIn20(const TArray<TWeakObjectPtr<class UTexture>>& Ts, FString* Names = nullptr) const;
	TArray<TWeakObjectPtr<class UTexture>> Tex20, Tex20Shown;
	double Tex20ShownAllInAt = -1.0, Tex20Forced = 0.0;
	int32 Tex20AllNotInAtShown = -1;
	TArray<TWeakObjectPtr<AActor>> Tex20Actors;
	TSharedPtr<class SWidget> Tex20Board;
	double Tex20Start = -1.0, Tex20NextRead = 0.0, Tex20ShownAt = -1.0, Tex20AllInAt = -1.0;
	int32 Tex20NotInAtShown = -1;
	bool bTex20On = false;
	TArray<FString> Tex20Lines;
	TArray<TPair<FName, FBox2D>> Buttons;
	/** a button the pointer is over (the HUD lights it) */
	FName Hovered;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Heroes") int32 Clicks = 0;
	/** the last input came from a gamepad (the HUD shows its keys) */
	bool bUsingGamepad = false;
	/** world time the hero shown changed (the HUD fades the card in) */
	float ShownTime = -100.f;
	/** the painted interface (as the dungeon generator's UIArt; pipeline/unreal/830): the card, the names, the arrows, START */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Interface") TMap<FName, FRDUIArt> UIArt;
	/** its lettering by role, as the dungeon generator's UIFonts */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Interface") TMap<FName, FRDUIFont> UIFonts;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY(Transient) TObjectPtr<class UAudioComponent> MenuMusicComp;
	int32 Index = 0;
	float Yaw = 0.f, Turned = 0.f, StickRepeat = 0.f;
	bool bViewSet = false;
	void TickPointer(APlayerController* PC);
	void SetFigureShown(AActor* Figure, bool bShown);
};

/** the menu's HUD: the hero's card (name, role, hit points, mana, what she can do, what she wears and carries), the four
 *  names along the bottom (clickable), the keys */
UCLASS()
class CLAUDE_UE5_API ARDHeroSelectHUD : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override;
	virtual void NotifyHitBoxClick(FName BoxName) override;
	/** tests: the painted pieces drawn in the last frame */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Interface") TArray<FName> GetArtDrawn() const { return ArtDrawn; }
private:
	UPROPERTY(Transient) TObjectPtr<ARDHeroSelect> Sel;
	TArray<FName> ArtDrawn;
	/** the lettering's fonts made in play, one per role and size (FRDUIDraw::Text) */
	UPROPERTY(Transient) TMap<int32, TObjectPtr<class UFont>> FontCache;
};
