// The user's list of 2026-11-30 (docs/improvements20.txt, its plan docs/improvements20_plan.md), PR 2: the heroes' textures there when the
// choose screen shows. "when pressing escape to choose another hero, not all of the textures will appear on the characters for a few
// seconds. is there a way to have all of the textures pre-loaded so that when the choose screen appears, they're all there?"
//   - The hero screen's figures (each hero, her armour and the weapons in her hands, attached actors) and every texture their materials
//     use are gathered as the screen begins. With rd.HeroPrestream20 1 (the default; -RDHeroPrestream20=0 on the command line turns it off
//     for the package's measure) every one of them is asked for in full at once (the figures' PrestreamTextures with streaming forced, each
//     texture's mips held resident while the screen stands), and the screen stays behind the loading board (RDList17.cpp's) until every
//     texture is fully in, 8 s at most.
//   - The measure, either way: from the frame the heroes are first seen (the board lifted, or the first frame with none), each texture's
//     resident mips against its full count, read every 0.1 s until all are in (20 s at most): how many were not in when the heroes were
//     seen, and when the last came. "RDHEROTEX20" log lines; GetHeroTex20 for the tests; -RDMarkFile gets "heromenu|..." for the package.
//   - -RDHeroMenuAfter=<s>: the package's run: s seconds after a level began, its generator opens the hero screen as the Escape menu's
//     "Choose another hero" does (once a game run).
#include "RD/RDHeroSelect.h"
#include "RD/RDDungeonGenerator.h"
#include "Components/MeshComponent.h"
#include "Engine/Texture2D.h"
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
		TEXT("The hero screen asks for its figures' textures in full and stays behind the loading board until they are in, 8 s at most (1), or shows at once (0)"));
	constexpr double RDHT20Cap = 8.0, RDHT20Watch = 20.0, RDHT20Every = 0.1;

	bool RDHT20On()
	{
		int32 V = -1;
		if (FParse::Value(FCommandLine::Get(), TEXT("RDHeroPrestream20="), V)) return V != 0;
		return CVarRDHeroPrestream20.GetValueOnGameThread() != 0;
	}
}

void ARDHeroSelect::BeginHeroTex20()
{
	Tex20.Reset(); Tex20Actors.Reset();
	TSet<UTexture*> Seen;
	for (AActor* F : Figures)
	{
		if (!F) continue;
		TArray<AActor*> As; As.Add(F);
		TArray<AActor*> Att; F->GetAttachedActors(Att, false, true); As.Append(Att);
		for (AActor* A : As)
		{
			if (!A) continue;
			Tex20Actors.Add(A);
			TArray<UMeshComponent*> Ms; A->GetComponents<UMeshComponent>(Ms);
			for (UMeshComponent* M : Ms)
			{
				TArray<UTexture*> Ts; M->GetUsedTextures(Ts, EMaterialQualityLevel::Num);
				for (UTexture* T : Ts) if (T && !Seen.Contains(T) && Cast<UTexture2D>(T)) { Seen.Add(T); Tex20.Add(T); }
			}
		}
	}
	bTex20On = RDHT20On();
	Tex20Start = FPlatformTime::Seconds();
	Tex20ShownAt = Tex20AllInAt = -1.0; Tex20NotInAtShown = -1; Tex20Lines.Reset(); Tex20NextRead = 0.0;
	if (bTex20On)
	{
		for (const TWeakObjectPtr<AActor>& A : Tex20Actors) if (A.IsValid()) A->PrestreamTextures((float)RDHT20Cap, true);
		for (const TWeakObjectPtr<UTexture>& T : Tex20) if (UTexture2D* T2 = Cast<UTexture2D>(T.Get())) T2->SetForceMipLevelsToBeResident((float)RDHT20Watch);
		// (the board over the screen until they are in: the game viewport's, as the levels' cover)
		if (UWorld* W = GetWorld()) if (UGameViewportClient* V = W->GetGameViewport())
		{
			Tex20Board = RDLoadingWidget17();
			V->AddViewportWidgetContent(Tex20Board.ToSharedRef(), 10000);
		}
	}
	UE_LOG(LogRDHeroTex20, Log, TEXT("RDHEROTEX20 begin: %d textures on %d figures (%d actors), prestream %s"), Tex20.Num(), Figures.Num(), Tex20Actors.Num(), bTex20On ? TEXT("on") : TEXT("off"));
}

int32 ARDHeroSelect::HeroTexNotIn20(FString* Names) const
{
	int32 N = 0;
	for (const TWeakObjectPtr<UTexture>& T : Tex20)
	{
		UTexture2D* T2 = Cast<UTexture2D>(T.Get());
		if (!T2 || T2->IsFullyStreamedIn()) continue;
		++N;
		if (Names && N <= 8) *Names += FString::Printf(TEXT("%s%s (%d of %d mips)"), Names->IsEmpty() ? TEXT("") : TEXT(", "), *T2->GetName(), T2->GetNumResidentMips(), T2->GetNumMips());
	}
	return N;
}

void ARDHeroSelect::TickHeroTex20()
{
	if (Tex20Start <= 0.0) return;
	const double Now = FPlatformTime::Seconds(), T = Now - Tex20Start;
	if (Now < Tex20NextRead) return;
	Tex20NextRead = Now + RDHT20Every;
	FString Names;
	const int32 NotIn = HeroTexNotIn20(&Names);
	// (the heroes seen: the board lifted (all in, or the cap), or at once with no board)
	if (Tex20ShownAt < 0.0 && (!Tex20Board.IsValid() || NotIn == 0 || T >= RDHT20Cap))
	{
		if (Tex20Board.IsValid())
			if (UWorld* W = GetWorld()) if (UGameViewportClient* V = W->GetGameViewport()) V->RemoveViewportWidgetContent(Tex20Board.ToSharedRef());
		Tex20Board.Reset();
		Tex20ShownAt = T; Tex20NotInAtShown = NotIn;
		UE_LOG(LogRDHeroTex20, Log, TEXT("RDHEROTEX20 shown at %.2f s: %d of %d textures not fully in%s%s"), T, NotIn, Tex20.Num(), NotIn ? TEXT(": ") : TEXT(""), *Names);
	}
	if (Tex20ShownAt >= 0.0 && Tex20AllInAt < 0.0 && (NotIn == 0 || T >= RDHT20Watch))
	{
		Tex20AllInAt = NotIn == 0 ? T : -1.0;
		const FString Line = GetHeroTex20();
		UE_LOG(LogRDHeroTex20, Log, TEXT("RDHEROTEX20 %s"), *Line);
		FString Mark;
		if (FParse::Value(FCommandLine::Get(), TEXT("RDMarkFile="), Mark)) FFileHelper::SaveStringToFile(Line, *Mark);
		Tex20Start = -1.0;          // (the watch is over)
	}
}

FString ARDHeroSelect::GetHeroTex20() const
{
	// "heromenu|<prestream on>|<textures>|<not in when seen>|<seen at s>|<all in at s, -1 not within the watch>"
	return FString::Printf(TEXT("heromenu|%d|%d|%d|%.2f|%.2f"), bTex20On ? 1 : 0, Tex20.Num(), Tex20NotInAtShown, Tex20ShownAt, Tex20AllInAt);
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
