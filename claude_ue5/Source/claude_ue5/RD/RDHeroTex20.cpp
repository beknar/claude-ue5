// The user's list of 2026-11-30 (docs/improvements20.txt, its plan docs/improvements20_plan.md), PR 2: the heroes' textures there when the
// choose screen shows. "when pressing escape to choose another hero, not all of the textures will appear on the characters for a few
// seconds. is there a way to have all of the textures pre-loaded so that when the choose screen appears, they're all there?"
//   - The hero screen's figures (each hero, her armour and the weapons in her hands, attached actors) and every texture their materials
//     use are gathered as the screen begins. With rd.HeroPrestream20 1 (the default; -RDHeroPrestream20=0 on the command line turns it off
//     for the package's measure) every one of them is asked for in full at once (the figures' PrestreamTextures with streaming forced, each
//     texture's mips held resident, asked again every 15 s while the screen stands, so a hero stepped to later is in too), and the screen
//     stays behind the loading board (RDList17.cpp's) until the shown hero's textures are in, 8 s at most.
//   - A texture is in when the streamer has nothing more for it: fully streamed, or no streaming pending and as many mips resident as its
//     bias allows (PR #167's review: at a lower texture quality IsFullyStreamedIn never comes, and the board would wait its 8 s each
//     time), or not streamed at all.
//   - The board is lifted whenever the screen is left (a hero started, CONTINUE, a load, the level's end: PR #167's review, a board left in
//     the viewport outlived the level and covered the game), and the screen's keys wait while it is up. Not drawn for a recording
//     (-RDNoCover, -RDMenuGo).
//   - The measure, either way: from the frame the heroes are first seen, the shown hero's textures (the hidden heroes' are drawn a mip
//     lower by the streamer, so they are counted apart): how many were not in when she was seen, and when the last came; the same for all
//     of them. "RDHEROTEX20" log lines; GetHeroTex20 for the tests; -RDMarkFile gets "heromenu|..." for the package.
//   - -RDHeroMenuAfter=<s>: the package's run: s seconds after a level began, its generator opens the hero screen as the Escape menu's
//     "Choose another hero" does (once a game run).
#include "RD/RDHeroSelect.h"
#include "RD/RDDungeonGenerator.h"
#include "Components/MeshComponent.h"
#include "Engine/Texture2D.h"
#include "UnrealEngine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Widgets/SWidget.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDHeroTex20, Log, All);
TSharedRef<SWidget> RDLoadingWidget17();          // (RDList17.cpp: the moving loading board)

namespace
{
	TAutoConsoleVariable<int32> CVarRDHeroPrestream20(TEXT("rd.HeroPrestream20"), 1,
		TEXT("The hero screen asks for its figures' textures in full and stays behind the loading board until the shown hero's are in, 8 s at most (1), or shows at once (0)"));
	constexpr double RDHT20Cap = 8.0, RDHT20Watch = 20.0, RDHT20Every = 0.1, RDHT20Hold = 15.0;

	bool RDHT20On()
	{
		int32 V = -1;
		if (FParse::Value(FCommandLine::Get(), TEXT("RDHeroPrestream20="), V)) return V != 0;
		return CVarRDHeroPrestream20.GetValueOnGameThread() != 0;
	}

	// (in: nothing more to come for it from the streamer)
	// (IsFullyStreamedIn's own rule read from the texture's state, not called: in a cooked game it ensures whenever a texture holds every
	// mip but its optional ones (StreamableRenderAsset.cpp 400), which the Development package's log showed at each hero screen)
	bool RDHT20In(UTexture2D* T)
	{
		if (!T || !T->IsStreamable()) return true;
		const FStreamableRenderResourceState& S = T->GetStreamableResourceState();
		if (!S.IsValid() || !S.bSupportsStreaming || S.NumResidentLODs >= S.MaxNumLODs - T->NumCinematicMipLevels) return true;
		return !T->HasPendingInitOrStreaming() && T->GetNumResidentMips() >= T->GetNumMips() - T->GetCachedLODBias();
	}

	void RDHT20Gather(AActor* F, TArray<TWeakObjectPtr<UTexture>>& Out, TSet<UTexture*>& Seen, TArray<TWeakObjectPtr<AActor>>* Actors)
	{
		if (!F) return;
		TArray<AActor*> As; As.Add(F);
		TArray<AActor*> Att; F->GetAttachedActors(Att, false, true); As.Append(Att);
		for (AActor* A : As)
		{
			if (!A) continue;
			if (Actors) Actors->Add(A);
			TArray<UMeshComponent*> Ms; A->GetComponents<UMeshComponent>(Ms);
			for (UMeshComponent* M : Ms)
			{
				// (at the game's material quality: Num, "any", is an ensure in UMaterialInterface::BuildQualityLevelRange since 5.9, seen in
				// the Development package's log; the engine then fell back to the current level, so the textures gathered are the same)
				TArray<UTexture*> Ts; M->GetUsedTextures(Ts, GetCachedScalabilityCVars().MaterialQualityLevel);
				for (UTexture* T : Ts) if (T && !Seen.Contains(T) && Cast<UTexture2D>(T)) { Seen.Add(T); Out.Add(T); }
			}
		}
	}
}

void ARDHeroSelect::BeginHeroTex20()
{
	Tex20.Reset(); Tex20Actors.Reset(); Tex20Shown.Reset();
	TSet<UTexture*> Seen;
	for (AActor* F : Figures) RDHT20Gather(F, Tex20, Seen, &Tex20Actors);
	bTex20On = RDHT20On();
	Tex20Start = FPlatformTime::Seconds();
	Tex20ShownAt = Tex20AllInAt = Tex20ShownAllInAt = -1.0; Tex20NotInAtShown = Tex20AllNotInAtShown = -1; Tex20NextRead = 0.0; Tex20Forced = 0.0;
	if (bTex20On)
	{
		for (const TWeakObjectPtr<AActor>& A : Tex20Actors) if (A.IsValid()) A->PrestreamTextures((float)RDHT20Cap, true);
		ForceHeroTex20();
		// (the board over the screen until the shown hero's are in: the game viewport's, as the levels' cover; none for a recording)
		static const bool bNoBoard = FParse::Param(FCommandLine::Get(), TEXT("RDNoCover")) || FString(FCommandLine::Get()).Contains(TEXT("RDMenuGo="));
		if (!bNoBoard)
			if (UWorld* W = GetWorld()) if (UGameViewportClient* V = W->GetGameViewport())
			{
				Tex20Board = RDLoadingWidget17();
				V->AddViewportWidgetContent(Tex20Board.ToSharedRef(), 10000);
			}
	}
	UE_LOG(LogRDHeroTex20, Log, TEXT("RDHEROTEX20 begin: %d textures on %d figures (%d actors), prestream %s"), Tex20.Num(), Figures.Num(), Tex20Actors.Num(), bTex20On ? TEXT("on") : TEXT("off"));
}

void ARDHeroSelect::ForceHeroTex20()
{
	// (every hero's mips held resident while the screen stands, asked again before the hold runs out)
	Tex20Forced = FPlatformTime::Seconds();
	for (const TWeakObjectPtr<UTexture>& T : Tex20) if (UTexture2D* T2 = Cast<UTexture2D>(T.Get())) T2->SetForceMipLevelsToBeResident((float)RDHT20Watch);
}

void ARDHeroSelect::LiftBoard20()
{
	if (!Tex20Board.IsValid()) return;
	UGameViewportClient* V = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (!V && GEngine) V = GEngine->GameViewport;
	if (V) V->RemoveViewportWidgetContent(Tex20Board.ToSharedRef());
	Tex20Board.Reset();
}

void ARDHeroSelect::EndPlay(const EEndPlayReason::Type Reason)
{
	LiftBoard20();
	Super::EndPlay(Reason);
}

int32 ARDHeroSelect::HeroTexNotIn20(const TArray<TWeakObjectPtr<UTexture>>& Ts, FString* Names) const
{
	int32 N = 0;
	for (const TWeakObjectPtr<UTexture>& T : Ts)
	{
		UTexture2D* T2 = Cast<UTexture2D>(T.Get());
		if (RDHT20In(T2)) continue;
		++N;
		if (Names && N <= 8) *Names += FString::Printf(TEXT("%s%s (%d of %d mips)"), Names->IsEmpty() ? TEXT("") : TEXT(", "), *T2->GetName(), T2->GetNumResidentMips(), T2->GetNumMips());
	}
	return N;
}

void ARDHeroSelect::TickHeroTex20()
{
	const double Now = FPlatformTime::Seconds();
	if (bTex20On && Tex20Forced > 0.0 && Now - Tex20Forced > RDHT20Hold) ForceHeroTex20();
	if (Tex20Start <= 0.0) return;
	const double T = Now - Tex20Start;
	if (Now < Tex20NextRead) return;
	Tex20NextRead = Now + RDHT20Every;
	// (the shown hero's textures: her figure's, gathered once she is shown)
	if (Tex20Shown.Num() == 0 && Figures.IsValidIndex(Index) && Figures[Index]) { TSet<UTexture*> Seen; RDHT20Gather(Figures[Index], Tex20Shown, Seen, nullptr); }
	FString Names;
	const int32 NotIn = HeroTexNotIn20(Tex20Shown, &Names), AllNotIn = HeroTexNotIn20(Tex20);
	// (the heroes seen: the board lifted (the shown hero's in, or the cap), or at once with no board)
	if (Tex20ShownAt < 0.0 && (!Tex20Board.IsValid() || NotIn == 0 || T >= RDHT20Cap))
	{
		LiftBoard20();
		Tex20ShownAt = T; Tex20NotInAtShown = NotIn; Tex20AllNotInAtShown = AllNotIn;
		UE_LOG(LogRDHeroTex20, Log, TEXT("RDHEROTEX20 shown at %.2f s: %d of her %d textures not in%s%s (%d of all %d)"), T, NotIn, Tex20Shown.Num(), NotIn ? TEXT(": ") : TEXT(""), *Names, AllNotIn, Tex20.Num());
	}
	if (Tex20ShownAt >= 0.0)
	{
		if (Tex20ShownAllInAt < 0.0 && NotIn == 0) Tex20ShownAllInAt = T;
		if (Tex20AllInAt < 0.0 && AllNotIn == 0) Tex20AllInAt = T;
		if ((Tex20ShownAllInAt >= 0.0 && Tex20AllInAt >= 0.0) || T >= RDHT20Watch)
		{
			const FString Line = GetHeroTex20();
			UE_LOG(LogRDHeroTex20, Log, TEXT("RDHEROTEX20 %s"), *Line);
			FString Mark;
			if (FParse::Value(FCommandLine::Get(), TEXT("RDMarkFile="), Mark)) FFileHelper::SaveStringToFile(Line, *Mark);
			Tex20Start = -1.0;          // (the watch is over; the hold goes on)
		}
	}
}

FString ARDHeroSelect::GetHeroTex20() const
{
	// "heromenu|<on>|<her textures>|<hers not in when seen>|<seen at s>|<hers all in at s>|<all textures>|<all not in when seen>|<all in at s>"
	return FString::Printf(TEXT("heromenu|%d|%d|%d|%.2f|%.2f|%d|%d|%.2f"), bTex20On ? 1 : 0, Tex20Shown.Num(), Tex20NotInAtShown, Tex20ShownAt, Tex20ShownAllInAt,
		Tex20.Num(), Tex20AllNotInAtShown, Tex20AllInAt);
}

void ARDDungeonGenerator::TickHeroMenuAfter20()
{
	static bool bDone = false;
	if (bDone) return;
	static const double After = [] { double S = -1.0; FParse::Value(FCommandLine::Get(), TEXT("RDHeroMenuAfter="), S); return S; }();
	if (After < 0.0 || MenuLevel.IsEmpty() || !GetWorld() || GetWorld()->GetRealTimeSeconds() < After) return;
	bDone = true;
	UE_LOG(LogRDHeroTex20, Log, TEXT("RDHEROTEX20 -RDHeroMenuAfter: the hero screen opened as the Escape menu's Choose another hero, %.0f s in"), After);
	UGameplayStatics::OpenLevel(this, FName(*MenuLevel));
}
