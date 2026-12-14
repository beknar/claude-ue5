// The user's of 2026-12-13 (docs/square_dynres_plan.md): "yes, build it and measure it", dynamic resolution on near a city's square only.
// docs/square_fps.md: every city's square under 30 fps at 4K with TSR over 4356 to 4644 m², the frame the GPU's (r² 0.96 to 0.98 with its time).
// The rule, on rd.Quality27's pattern (RDList27a.cpp: an engine setting changed by place and put back after):
//  - what: r.DynamicRes.OperationMode 2 (forced on), r.DynamicRes.MinScreenPercentage rd.SquareDynResMin, r.DynamicRes.MaxScreenPercentage
//    the share TSR draws here without it (the engine's static rule, FStaticResolutionFractionHeuristic, at the game viewport's size and
//    secondary fraction: 50 % at 4K), r.DynamicRes.FrameTimeBudget rd.SquareDynResBudget. The engine reads OperationMode at every frame's
//    start (UEngine::UpdateDynamicResolutionStatus) and, while it is Enabled, takes the view's share from its heuristic instead of the static
//    rule (UGameViewportClient::Draw): bounded by the static share, it can only draw fewer pixels than today, never more.
//  - where (rd.SquareDynRes 1): a city's section stands built and placed, she within rd.SquareDynResBand of its square's rectangle in plan
//    and within 30 m of its height (not a Closed Structures inside, 20 km up), not in a Closed Structures building's level, not the menu's
//    dry run; once on, held until she is rd.SquareDynResMargin past the band. 2: everywhere (for measuring), 0: off.
//  - with TSR only: the upscaler choice 0, or DLSS chosen where it cannot run (TSR draws then); DLSS keeps its own shares.
//  - when: evaluated four times a second; a change at most every rd.SquareDynResGap s, but off at once when the switch is turned off.
//  - put back: when she leaves, the switch turned off, DLSS chosen, on world cleanup and before exit; only a value still as the rule set it
//    (one the player or the console changed since is theirs).
//  - each change logged (RDSQUAREDYNRES) with the frames' times round it (2 s before, 3 s after).
//  - parked (PR 2, rd.SquareDynResPark 1): the engine's dynamic resolution switched from Enabled to Disabled made the GPU's next 3 to 10 s
//    slow (52 to 190 ms a frame at 4K, in 16 ways of 16 at Ashenreach's square, even from a share already back at the static one: the A/B's
//    s50 then off), while a fixed share with it left Enabled read as off did (s50 against off: 24.8 to 29.0 fps against 23 to 28.7). So
//    when she leaves the band the rule eases back and stays Enabled, its least and most both the static share and its budget out of reach
//    (nothing scales: the other budgets the engine drives with it neither); it lets go for real only where nobody sees the slow frames:
//    under the loading cover (another town, the wilds' travel, a dungeon's way in), at world cleanup and exit; and when the switch goes to
//    0, DLSS is chosen or TSR stops. rd.SquareDynResPark 0: PR 1's let go at once.
#include "RD/RDSquareDynRes.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "DynamicResolutionState.h"
#include "LegacyScreenPercentageDriver.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "Misc/DelayedAutoRegister.h"
#include "Misc/Parse.h"
#include "DynamicRHI.h"
#include "RHI.h"
#include "SceneView.h"
#include "SceneViewExtension.h"
#include "ScreenPass.h"
#include "PostProcess/PostProcessMaterialInputs.h"
#include "Misc/ScopeLock.h"
#include <atomic>
DEFINE_LOG_CATEGORY_STATIC(LogRDSquareDynRes, Log, All);

// (on by default since PR 3: the Shipping package's A/B at 4K, every city's square at noon, docs/square_dynres.md: the points at 30 fps or
//  more from 0 to 12 % to 18 to 100 %, the medians 3.7 to 5.1 fps higher, the pictures' sharpness 0.85 of the static share's)
static TAutoConsoleVariable<int32> CVarRDSquareDynRes(TEXT("rd.SquareDynRes"), 1,
	TEXT("The user's of 2026-12-13: the engine's dynamic resolution, bounded by TSR's share today, on near a city's square: 0 never, 1 within rd.SquareDynResBand of a square (the default), 2 everywhere (for measuring); TSR only; -RDSquareDynRes=<n> on the command line"));
static TAutoConsoleVariable<float> CVarRDSquareDynResBand(TEXT("rd.SquareDynResBand"), 12.f,
	TEXT("rd.SquareDynRes: metres round a city's square (its rectangle in plan) within which the rule holds (12: the square map's ring)"));
static TAutoConsoleVariable<float> CVarRDSquareDynResMargin(TEXT("rd.SquareDynResMargin"), 6.f,
	TEXT("rd.SquareDynRes: metres past the band she must go before a rule that holds lets go (no flicker on the line)"));
static TAutoConsoleVariable<float> CVarRDSquareDynResMin(TEXT("rd.SquareDynResMin"), 35.f,
	TEXT("rd.SquareDynRes: the least screen percentage the engine may draw at (r.DynamicRes.MinScreenPercentage; at most the static share)"));
static TAutoConsoleVariable<float> CVarRDSquareDynResBudget(TEXT("rd.SquareDynResBudget"), 33.3f,
	TEXT("rd.SquareDynRes: the frame time in ms the engine aims under (r.DynamicRes.FrameTimeBudget; 33.3 = 30 fps, less its head room)"));
static TAutoConsoleVariable<float> CVarRDSquareDynResEase(TEXT("rd.SquareDynResEase"), 1.5f,
	TEXT("rd.SquareDynRes: seconds the engine is let climb back toward the static share (its budget raised) after she leaves, before the switch off; 0 at once"));
static TAutoConsoleVariable<float> CVarRDSquareDynResGap(TEXT("rd.SquareDynResGap"), 2.f,
	TEXT("rd.SquareDynRes: the least real time in seconds between two changes (turning the switch off puts the values back at once)"));

static TAutoConsoleVariable<float> CVarRDSquareDynResFix(TEXT("rd.SquareDynResFix"), 0.f,
	TEXT("rd.SquareDynRes: a share in % (1-100) pins the rule's least and most to it while it holds (never over the static share), for the square map's fixed shares (-RDSquareMapShares); 0: the rule's own range"));

static TAutoConsoleVariable<int32> CVarRDSquareDynResPark(TEXT("rd.SquareDynResPark"), 1,
	TEXT("rd.SquareDynRes: 1 when she leaves, the rule eases back and stays parked at the static share (Enabled, nothing scaled) until a loading cover, world cleanup or exit hides the switch off (disabling it slowed the GPU for 3 to 10 s); 0 lets go at once (PR 1's rule)"));
static TAutoConsoleVariable<int32> CVarRDSquareDynResParkHow(TEXT("rd.SquareDynResParkHow"), 0,
	TEXT("rd.SquareDynRes parked: 0 its least and most both the static share; 1 held as the ease leaves it (its least the rule's, its budget out of reach)"));
static TAutoConsoleVariable<int32> CVarRDSquareDynResUnparkReset(TEXT("rd.SquareDynResUnparkReset"), 0,
	TEXT("rd.SquareDynRes: 1 the engine's history of frames forgotten when it comes on again from parked (as from off: then the GPU was slow for seconds, 2 to 81 frames over 80 ms in the 8 s after, at Ashenreach's square in the package); 0 kept (none)"));
static TAutoConsoleVariable<int32> CVarRDSquareDynResAway(TEXT("rd.SquareDynResAway"), 0,
	TEXT("rd.SquareDynRes: 1 the rule takes her as out of every band wherever she stands (for measuring the leaving in place: the square map's 'away' modes); 0 by her place"));

static TAutoConsoleVariable<int32> CVarRDSquareDynResProbe(TEXT("rd.SquareDynResProbe"), 0,
	TEXT("rd.SquareDynRes: 1 reads what is drawn (the main view's drawn share) even while rd.SquareDynRes is 0 (the tests' and the square map's off readings); it is read whenever rd.SquareDynRes is not 0"));

int32 RDSquareDynResMode() { return FMath::Clamp(CVarRDSquareDynRes.GetValueOnGameThread(), 0, 2); }

namespace
{
	enum ERDSdrVar { SdrMode, SdrMin, SdrMax, SdrBudget, SdrVars };
	const TCHAR* const RDSdrName[SdrVars] = { TEXT("r.DynamicRes.OperationMode"), TEXT("r.DynamicRes.MinScreenPercentage"),
		TEXT("r.DynamicRes.MaxScreenPercentage"), TEXT("r.DynamicRes.FrameTimeBudget") };

	struct FRDSdrFrame { double T = 0.0; float Ms = 0.f; };
	struct FRDSdrChange { int32 N = 0; double T = 0.0; bool bOn = false; bool bDone = false; FString Why; float BeforeMean = 0.f, AfterMean = 0.f, AfterMax = 0.f;
		float LateMean = 0.f; int32 Slow = 0; };   // (PR 2: 3 to 8 s after, and the frames over 80 ms in the 8 s after: the switch's slow spells last 3 to 10 s)

	// (the rule's phases: off; armed (the least, the bound and the budget set, OperationMode not yet: the engine's bound is read from
	// MaxScreenPercentage a frame behind, so the mode waits two frames, or its first frame could be sized at 100 %: the plan's review);
	// on; easing (she left: the budget raised so the engine climbs back toward the static share before the switch, not one jump))
	// parked (PR 2): she left, it eased back and stays Enabled at the static share until a cover hides the switch off
	enum ERDSdrPhase { SdrOff, SdrArmed, SdrOn, SdrEasing, SdrParked };

	struct FRDSdr
	{
		bool bActive = false, bWanted = false, bSaidDlss = false;
		int32 Phase = SdrOff;
		uint64 ArmFrame = 0, OnFrame = 0;
		double EaseStart = 0.0;
		int32 BoundSaid = 0;          // (the bound logged for the first frames after the mode is set)
		float Saved[SdrVars] = { -1.f, -1.f, -1.f, -1.f };   // (the values before the rule set them; -1 none held)
		float Set[SdrVars] = { -1.f, -1.f, -1.f, -1.f };     // (what the rule set)
		FString Why = TEXT("none");
		FString Town;                 // (the city whose square it holds for: another city (rd.GoTo, the map's travel) lets go first)
		double DistM = -1.0;
		TWeakObjectPtr<UWorld> World;
		TWeakObjectPtr<ARDDungeonGenerator> Gen;
		double LastFrame = 0.0, LastEval = -1e9, LastChange = -1e9, LastFind = -1e9;
		int32 Changes = 0, Evals = 0;
		float Least = -1.f;
		TArray<FRDSdrFrame> Frames;
		TArray<FRDSdrChange> Log;
	};
	FRDSdr GRDSdr;

	// ---- what is drawn (the review: the engine's fraction is its estimate, a frame behind on the game thread; the first frame after it took
	// hold read 1.0 there). The main game view's scene colour before depth of field is at render resolution: its rectangle against the view's
	// output rectangle is the share drawn. Read on the render thread while rd.SquareDynRes is not 0, kept for the game thread by frame number.
	struct FRDSdrDrawn { uint64 Frame = 0; int32 W = 0, H = 0, OW = 0, OH = 0; };
	FCriticalSection GRDSdrDrawnLock;
	TArray<FRDSdrDrawn> GRDSdrDrawnRing;
	std::atomic<int32> GRDSdrMeasureOn{ 0 };
	struct FRDSdrDrawnStats
	{
		uint64 Seen = 0;              // (the last frame read from the ring)
		float Last = -1.f, OnMax = -1.f, OnLeast = -1.f, OnFirst = -1.f, OffMax = -1.f, OffLeast = -1.f;
		int32 OnN = 0, Said = 0;
		uint64 OffFrame = 0;
	};
	FRDSdrDrawnStats GRDSdrD;

	void RDSdrAddDrawn(uint64 Frame, const FIntRect& Drawn, const FIntRect& Out)
	{
		FRDSdrDrawn D; D.Frame = Frame; D.W = Drawn.Width(); D.H = Drawn.Height(); D.OW = Out.Width(); D.OH = Out.Height();
		FScopeLock L(&GRDSdrDrawnLock);
		GRDSdrDrawnRing.Add(D);
		if (GRDSdrDrawnRing.Num() > 256) GRDSdrDrawnRing.RemoveAt(0, GRDSdrDrawnRing.Num() - 256, EAllowShrinking::No);
	}

	class FRDSdrViewExt : public FSceneViewExtensionBase
	{
	public:
		FRDSdrViewExt(const FAutoRegister& A) : FSceneViewExtensionBase(A) {}
		virtual void SetupViewFamily(FSceneViewFamily&) override {}
		virtual void SetupView(FSceneViewFamily&, FSceneView&) override {}
		virtual void BeginRenderViewFamily(FSceneViewFamily&) override {}
		virtual bool IsActiveThisFrame_Internal(const FSceneViewExtensionContext&) const override { return GRDSdrMeasureOn.load() != 0; }
		virtual void SubscribeToPostProcessingPass(EPostProcessingPass Pass, const FSceneView& View, FPostProcessingPassDelegateArray& Out, bool) override
		{
			if (Pass != EPostProcessingPass::BeforeDOF || !View.bIsGameView || View.bIsSceneCapture || View.bIsReflectionCapture || View.bIsPlanarReflection) return;
			Out.Add(FPostProcessingPassDelegate::CreateRaw(this, &FRDSdrViewExt::BeforeDof));
		}
		FScreenPassTexture BeforeDof(FRDGBuilder& GB, const FSceneView& View, const FPostProcessMaterialInputs& In)
		{
			const FScreenPassTextureSlice C = In.GetInput(EPostProcessMaterialInput::SceneColor);
			RDSdrAddDrawn(GFrameCounterRenderThread, C.ViewRect, View.UnscaledViewRect);
			return In.ReturnUntouchedSceneColorForPostProcessing(GB);
		}
	};
	TSharedPtr<FRDSdrViewExt, ESPMode::ThreadSafe> GRDSdrExt;

	const TCHAR* RDSdrStatusName(EDynamicResolutionStatus St);

	double RDSdrNow() { return FPlatformTime::Seconds(); }

	IConsoleVariable* RDSdrVar(int32 I) { return IConsoleManager::Get().FindConsoleVariable(RDSdrName[I]); }
	float RDSdrGet(int32 I) { const IConsoleVariable* V = RDSdrVar(I); return V ? V->GetFloat() : -1.f; }

	/** set a variable at its own priority (a console value outranks code: the rule never sets above what holds it) */
	void RDSdrSetVar(int32 I, float Value)
	{
		IConsoleVariable* V = RDSdrVar(I);
		if (!V) return;
		if (I == SdrMode) V->SetWithCurrentPriority((int32)Value); else V->SetWithCurrentPriority(Value);
	}

	bool RDSdrSame(float A, float B) { return FMath::Abs(A - B) < 0.01f; }

	/** whether TSR draws: the upscaler choice 0, or DLSS chosen where it cannot run, and the anti-aliasing TSR (4): with TAA's upsampling
	 *  the engine's least share is 50 % and the rule would do nothing (the plan's review: SceneView.h's lowest fractions) */
	bool RDSdrTsr()
	{
		const IConsoleVariable* Aa = IConsoleManager::Get().FindConsoleVariable(TEXT("r.AntiAliasingMethod"));
		// (DLSS switched on at the console too: the plugin's own switch, whatever the Options page's choice)
		const IConsoleVariable* Dl = IConsoleManager::Get().FindConsoleVariable(TEXT("r.NGX.DLSS.Enable"));
		return (ARDDungeonGenerator::Upscaler31() == 0 || !ARDDungeonGenerator::DlssSupported31()) && (!Aa || Aa->GetInt() == 4) && (!Dl || Dl->GetInt() == 0);
	}

	/** the share the engine's static rule gives the game viewport now (as UGameViewportClient::Draw works it out), in %; -1 no viewport */
	float RDSdrStaticShare()
	{
		UGameViewportClient* GV = GEngine ? GEngine->GameViewport : nullptr;
		if (!GV) return -1.f;
		FVector2D Size(0.0, 0.0);
		GV->GetViewportSize(Size);
		if (Size.X < 1.0 || Size.Y < 1.0) return -1.f;
		FStaticResolutionFractionHeuristic H;
		H.Settings.PullRunTimeRenderingSettings(EViewStatusForScreenPercentage::Desktop);
		H.TotalDisplayedPixelCount = (int32)(Size.X * Size.Y);
		const IConsoleVariable* Sec = IConsoleManager::Get().FindConsoleVariable(TEXT("r.SecondaryScreenPercentage.GameViewport"));
		const float Sp = Sec ? Sec->GetFloat() : 0.f;
		H.SecondaryViewFraction = Sp > 0.f ? FMath::Min(Sp / 100.f, 1.f) : GV->GetDPIDerivedResolutionFraction();
		H.DPIScale = GV->GetDPIScale();
		return 100.f * H.ResolveResolutionFraction();
	}

	void RDSdrMeasure(FRDSdrChange& C, double Now, bool bFinal)
	{
		if (C.bDone) return;
		double Bs = 0.0, As = 0.0, Ls = 0.0; int32 Bn = 0, An = 0, Ln = 0, Sl = 0; float Am = 0.f;
		for (const FRDSdrFrame& F : GRDSdr.Frames)
		{
			if (F.T >= C.T - 2.0 && F.T < C.T) { Bs += F.Ms; ++Bn; }
			else if (F.T >= C.T && F.T <= C.T + 3.0) { As += F.Ms; ++An; Am = FMath::Max(Am, F.Ms); }
			else if (F.T > C.T + 3.0 && F.T <= C.T + 8.0) { Ls += F.Ms; ++Ln; }
			if (F.T >= C.T && F.T <= C.T + 8.0 && F.Ms > 80.f) ++Sl;
		}
		C.BeforeMean = Bn ? (float)(Bs / Bn) : 0.f; C.AfterMean = An ? (float)(As / An) : 0.f; C.AfterMax = Am;
		C.LateMean = Ln ? (float)(Ls / Ln) : 0.f; C.Slow = Sl;
		if (Now - C.T < 8.0 && !bFinal) return;
		C.bDone = true;
		UE_LOG(LogRDSquareDynRes, Log, TEXT("RDSQUAREDYNRES change %d (%s, %s): frames 2 s before mean %.1f ms; 3 s after mean %.1f max %.1f ms (%d frames); 3 to 8 s after mean %.1f ms; %d frames over 80 ms in 8 s%s"),
			C.N, C.bOn ? TEXT("on") : TEXT("off"), *C.Why, C.BeforeMean, C.AfterMean, C.AfterMax, An, C.LateMean, C.Slow, Now - C.T < 8.0 ? TEXT(" (cut short)") : TEXT(""));
	}

	void RDSdrRecord(bool bOn, const FString& Why)
	{
		FRDSdr& S = GRDSdr;
		FRDSdrChange C; C.N = ++S.Changes; C.T = RDSdrNow(); C.bOn = bOn; C.Why = Why;
		S.Log.Add(C);
		if (S.Log.Num() > 32) S.Log.RemoveAt(0);
		S.LastChange = C.T;
	}

	FString RDSdrValues()
	{
		FString T;
		for (int32 I = 0; I < SdrVars; ++I) T += FString::Printf(TEXT("%s%.1f"), I ? TEXT(" ") : TEXT(""), RDSdrGet(I));
		return T;
	}

	/** the least and most share the rule asks for: its least up to the static share, or rd.SquareDynResFix's one share for both */
	void RDSdrRange(float Share, float& Min, float& Max)
	{
		Max = FMath::Clamp(Share, 1.f, 100.f);
		const float Fix = CVarRDSquareDynResFix.GetValueOnGameThread();
		if (Fix > 0.f) { Max = FMath::Clamp(Fix, 1.f, Max); Min = Max; return; }
		Min = FMath::Clamp(CVarRDSquareDynResMin.GetValueOnGameThread(), 1.f, Max);
	}

	/** the budget while parked or easing back: out of the engine's reach, so nothing it drives is scaled */
	constexpr float RDSdrIdleBudget = 1000.f;

	/** the values the rule wants (bMode: OperationMode too; the others first, the mode two frames later; bPark: the least and most both the
	 *  static share) */
	void RDSdrSetValues(float Share, bool bMode, float BudgetOverride = -1.f, bool bPark = false)
	{
		FRDSdr& S = GRDSdr;
		float Min = 0.f, Max = 0.f; RDSdrRange(Share, Min, Max);
		if (bPark) { Max = FMath::Clamp(Share, 1.f, 100.f); if (CVarRDSquareDynResParkHow.GetValueOnGameThread() == 0) Min = Max; }
		const float Budget = BudgetOverride > 0.f ? BudgetOverride : FMath::Max(1.f, CVarRDSquareDynResBudget.GetValueOnGameThread());
		const float Want[SdrVars] = { 2.f, Min, Max, Budget };
		for (int32 I = 0; I < SdrVars; ++I)
		{
			if (I == SdrMode && !bMode) continue;
			const float Now = RDSdrGet(I);
			if (S.Saved[I] < 0.f) S.Saved[I] = Now;
			if (!RDSdrSame(Now, Want[I])) RDSdrSetVar(I, Want[I]);
			S.Set[I] = Want[I];
		}
	}

	/** armed: the least, the bound and the budget set; OperationMode follows two frames later (RDSdrTick) */
	void RDSdrArm(const FString& Why, float Share)
	{
		FRDSdr& S = GRDSdr;
		const FString From = RDSdrValues();
		RDSdrSetValues(Share, false);
		S.bActive = true; S.Why = Why; S.Phase = SdrArmed; S.ArmFrame = GFrameCounter;
		S.Town = S.Gen.IsValid() ? S.Gen->TownName : FString();
		UE_LOG(LogRDSquareDynRes, Log, TEXT("RDSQUAREDYNRES armed (%s): mode min max budget %s -> %s (the static share %.2f %%, frame %llu)"), *Why, *From, *RDSdrValues(),
			Share, (unsigned long long)GFrameCounter);
	}

	/** on: OperationMode 2, the engine's history of frames forgotten (it kept the last visit's, drawn at another share) */
	void RDSdrOn(float Share, bool bReset = true)
	{
		FRDSdr& S = GRDSdr;
		const FString From = RDSdrValues();
		RDSdrSetValues(Share, true);
		if (bReset && GEngine && GEngine->GetDynamicResolutionState()) GEngine->GetDynamicResolutionState()->ResetHistory();
		S.Phase = SdrOn; S.OnFrame = GFrameCounter; S.BoundSaid = 0; S.Least = -1.f;
		GRDSdrD.OnMax = GRDSdrD.OnLeast = GRDSdrD.OnFirst = -1.f; GRDSdrD.OnN = 0; GRDSdrD.Said = 0;
		RDSdrRecord(true, S.Why);
		UE_LOG(LogRDSquareDynRes, Log, TEXT("RDSQUAREDYNRES on (%s): mode min max budget %s -> %s (frame %llu)"), *S.Why, *From, *RDSdrValues(), (unsigned long long)GFrameCounter);
	}

	void RDSdrTurnOff(const TCHAR* Why)
	{
		FRDSdr& S = GRDSdr;
		S.Phase = SdrOff;
		if (!S.bActive) return;
		FString From, To, Kept;
		for (int32 I = 0; I < SdrVars; ++I)
		{
			const float Now = RDSdrGet(I);
			From += FString::Printf(TEXT("%s%.1f"), I ? TEXT(" ") : TEXT(""), Now);
			// (only what still reads as the rule set it: a value changed since is the player's or the console's)
			if (S.Saved[I] >= 0.f && RDSdrSame(Now, S.Set[I])) RDSdrSetVar(I, S.Saved[I]);
			else if (S.Saved[I] >= 0.f) Kept += FString::Printf(TEXT(" %s"), RDSdrName[I]);
			S.Saved[I] = S.Set[I] = -1.f;
			To += FString::Printf(TEXT("%s%.1f"), I ? TEXT(" ") : TEXT(""), RDSdrGet(I));
		}
		S.bActive = false; S.Why = TEXT("none"); S.World.Reset(); S.Town.Reset();
		GRDSdrD.OffFrame = GFrameCounter; GRDSdrD.OffMax = GRDSdrD.OffLeast = -1.f;
		RDSdrRecord(false, Why);
		UE_LOG(LogRDSquareDynRes, Log, TEXT("RDSQUAREDYNRES off (%s): mode min max budget %s -> %s (frame %llu)%s%s"), Why, *From, *To, (unsigned long long)GFrameCounter,
			Kept.IsEmpty() ? TEXT("") : TEXT("; changed since, left as they are:"), *Kept);
	}

	/** parked: Enabled kept, the least and most the static share, the budget out of reach (she left; the switch off waits for a cover) */
	void RDSdrPark(const TCHAR* Why, float Share)
	{
		FRDSdr& S = GRDSdr;
		const FString From = RDSdrValues();
		RDSdrSetValues(Share, true, RDSdrIdleBudget, true);
		S.Phase = SdrParked; S.Why = FString::Printf(TEXT("parked (%s)"), Why);
		GRDSdrD.OffFrame = GFrameCounter; GRDSdrD.OffMax = GRDSdrD.OffLeast = -1.f;
		RDSdrRecord(false, FString::Printf(TEXT("%s, parked"), Why));
		UE_LOG(LogRDSquareDynRes, Log, TEXT("RDSQUAREDYNRES parked (%s): mode min max budget %s -> %s (frame %llu)"), Why, *From, *RDSdrValues(), (unsigned long long)GFrameCounter);
	}

	/** while it holds (on or parked): the values set again where they moved; one the player or the console changed is the one put back later
	 *  (PR #258's review), one that only moved with the window's size or a switch is still the rule's own */
	void RDSdrKeep(float Share, bool bPark)
	{
		FRDSdr& S = GRDSdr;
		float Min = 0.f, Max = 0.f; RDSdrRange(Share, Min, Max);
		if (bPark) { Max = FMath::Clamp(Share, 1.f, 100.f); if (CVarRDSquareDynResParkHow.GetValueOnGameThread() == 0) Min = Max; }
		const float Budget = bPark ? RDSdrIdleBudget : FMath::Max(1.f, CVarRDSquareDynResBudget.GetValueOnGameThread());
		if (RDSdrSame(RDSdrGet(SdrMode), 2.f) && RDSdrSame(RDSdrGet(SdrMin), Min) && RDSdrSame(RDSdrGet(SdrMax), Max) && RDSdrSame(RDSdrGet(SdrBudget), Budget)) return;
		const FString From = RDSdrValues();
		for (int32 I = 0; I < SdrVars; ++I)
		{
			const float Cur = RDSdrGet(I);
			if (S.Set[I] >= 0.f && !RDSdrSame(Cur, S.Set[I]))
			{
				UE_LOG(LogRDSquareDynRes, Log, TEXT("RDSQUAREDYNRES %s set to %.1f while it holds: kept to put back (was %.1f)"), RDSdrName[I], Cur, S.Saved[I]);
				S.Saved[I] = Cur;
			}
		}
		RDSdrSetValues(Share, true, bPark ? RDSdrIdleBudget : -1.f, bPark);
		UE_LOG(LogRDSquareDynRes, Log, TEXT("RDSQUAREDYNRES held values set again: %s -> %s"), *From, *RDSdrValues());
	}

	bool RDSdrParkOn() { return CVarRDSquareDynResPark.GetValueOnGameThread() != 0; }

	ARDDungeonGenerator* RDSdrGen(UWorld* W, double Now)
	{
		FRDSdr& S = GRDSdr;
		if (ARDDungeonGenerator* G = S.Gen.Get(); G && G->GetWorld() == W) return G;
		if (Now - S.LastFind < 1.0) return nullptr;
		S.LastFind = Now;
		for (TActorIterator<ARDDungeonGenerator> It(W); It; ++It) { S.Gen = *It; return *It; }
		S.Gen.Reset();
		return nullptr;
	}

	/** how far past the city's square's rectangle she stands, in plan, m (0 inside it); -1 no square (no city built, she far above or below it) */
	double RDSdrDistance(ARDDungeonGenerator* G, const FVector& At)
	{
		if (!G || !G->bTown || !G->bTownPlaced) return -1.0;
		ARDSection* Sec = G->GetSection(FIntPoint::ZeroValue);
		if (!Sec || Sec->IsBuilding() || Sec->TownSquare.Area() <= 0) return -1.0;
		const FIntRect Sq = Sec->TownSquare;
		const float Ts = G->TileSize;
		const FVector A = Sec->LocalToWorld(Sq.Min), B = Sec->LocalToWorld(Sq.Max - FIntPoint(1, 1));
		if (FMath::Abs(At.Z - A.Z) > 3000.0) return -1.0;
		const double X0 = FMath::Min(A.X, B.X) - Ts * 0.5, X1 = FMath::Max(A.X, B.X) + Ts * 0.5;
		const double Y0 = FMath::Min(A.Y, B.Y) - Ts * 0.5, Y1 = FMath::Max(A.Y, B.Y) + Ts * 0.5;
		const double Dx = FMath::Max3(X0 - At.X, 0.0, At.X - X1), Dy = FMath::Max3(Y0 - At.Y, 0.0, At.Y - Y1);
		return FMath::Sqrt(Dx * Dx + Dy * Dy) / 100.0;
	}

	/** whether the rule wants dynamic resolution on where she is, and why */
	bool RDSdrWant(UWorld* W, ARDDungeonGenerator* G, int32 Mode, FString& Why)
	{
		FRDSdr& S = GRDSdr;
		S.DistM = -1.0;
		if (Mode <= 0) return false;
		if (!RDSdrTsr())
		{
			if (!S.bSaidDlss) UE_LOG(LogRDSquareDynRes, Log, TEXT("RDSQUAREDYNRES not with DLSS (%s): its own shares are the plugin's"), *ARDDungeonGenerator::UpscalerState31());
			S.bSaidDlss = true;
			return false;
		}
		S.bSaidDlss = false;
		// (under the loading cover the rule lets go whatever the mode: asked first, or 2 would arm and let go again every look)
		if (G && G->IsCoverUp16()) return false;
		if (Mode >= 2) { Why = TEXT("everywhere"); return true; }
		if (!G || G->bMenuDryRun || G->InBuilding17 >= 0 || G->IsCoverUp16()) return false;
		if (CVarRDSquareDynResAway.GetValueOnGameThread() != 0) return false;
		const APawn* Her = UGameplayStatics::GetPlayerPawn(W, 0);
		if (!Her) return false;
		S.DistM = RDSdrDistance(G, Her->GetActorLocation());
		if (S.DistM < 0.0) return false;
		const double Band = FMath::Max(0.f, CVarRDSquareDynResBand.GetValueOnGameThread());
		// (the margin only while it holds: parked it keeps its values but she comes back on at the band's own line (PR 2's review))
		const double Hold = Band + ((S.bActive && S.Phase != SdrParked) ? FMath::Max(0.f, CVarRDSquareDynResMargin.GetValueOnGameThread()) : 0.f);
		if (S.DistM > Hold) return false;
		Why = FString::Printf(TEXT("square of %s%s"), *G->TownName, S.DistM > Band ? TEXT(" (margin)") : TEXT(""));
		return true;
	}

	void RDSdrTick(UWorld* W, ELevelTick, float)
	{
		if (!W || !W->IsGameWorld()) return;
		FRDSdr& S = GRDSdr;
		const double Now = RDSdrNow();
		if (S.LastFrame > 0.0) { FRDSdrFrame F; F.T = Now; F.Ms = (float)((Now - S.LastFrame) * 1000.0); S.Frames.Add(F); }
		S.LastFrame = Now;
		int32 Drop = 0;
		while (Drop < S.Frames.Num() && Now - S.Frames[Drop].T > 12.0) ++Drop;
		if (Drop > 0) S.Frames.RemoveAt(0, Drop, EAllowShrinking::No);
		for (FRDSdrChange& C : S.Log) RDSdrMeasure(C, Now, false);
		const int32 Mode = RDSquareDynResMode();
		GRDSdrMeasureOn.store(Mode != 0 || CVarRDSquareDynResProbe.GetValueOnGameThread() != 0 ? 1 : 0);
		// (what was drawn since the last tick: the first frames after it took hold logged, none may be over the static share)
		{
			TArray<FRDSdrDrawn> New;
			{
				FScopeLock L(&GRDSdrDrawnLock);
				for (const FRDSdrDrawn& D : GRDSdrDrawnRing) if (D.Frame > GRDSdrD.Seen) New.Add(D);
			}
			FRDSdrDrawnStats& D = GRDSdrD;
			for (const FRDSdrDrawn& R : New)
			{
				D.Seen = FMath::Max(D.Seen, R.Frame);
				if (R.OW <= 0) continue;
				const float F = (float)R.W / (float)R.OW;
				D.Last = F;
				// (the engine reads the mode at the next frame's start: the frame it was set in is drawn at the static share, so the first
				//  frame that can be dynamic is the one after it: PR #258's review)
				if ((S.Phase == SdrOn || S.Phase == SdrEasing) && R.Frame > S.OnFrame)
				{
					if (D.OnN == 0) D.OnFirst = F;
					++D.OnN;
					D.OnMax = FMath::Max(D.OnMax, F);
					D.OnLeast = D.OnLeast < 0.f ? F : FMath::Min(D.OnLeast, F);
					if (D.Said < 5)
					{
						++D.Said;
						UE_LOG(LogRDSquareDynRes, Log, TEXT("RDSQUAREDYNRES drawn frame %llu (+%lld): %d x %d of %d x %d (%.4f; the static share %.4f)"), (unsigned long long)R.Frame,
							(long long)R.Frame - (long long)S.OnFrame, R.W, R.H, R.OW, R.OH, F, RDSdrStaticShare() / 100.f);
					}
				}
				else if ((S.Phase == SdrOff || S.Phase == SdrParked) && R.Frame >= D.OffFrame + 4)
				{
					D.OffMax = FMath::Max(D.OffMax, F);
					D.OffLeast = D.OffLeast < 0.f ? F : FMath::Min(D.OffLeast, F);
				}
			}
		}
		// (DLSS chosen at the console, or anything that stops TSR, while it holds: let go in this frame, not at the next evaluation; the
		// setter of the Options page's upscaler calls RDSquareDynResStopNow before it switches DLSS on)
		if (S.bActive && !RDSdrTsr()) { RDSquareDynResStopNow(TEXT("not TSR (DLSS chosen, or another anti-aliasing)")); return; }
		if (S.Phase == SdrOn || S.Phase == SdrEasing)
		{
			if (GEngine)
			{
				FDynamicResolutionStateInfos I;
				GEngine->GetDynamicResolutionCurrentStateInfos(I);
				const float F = I.ResolutionFractionApproximations[GDynamicPrimaryResolutionFraction];
				if (S.Phase == SdrOn && I.Status == EDynamicResolutionStatus::Enabled && F > 0.f) S.Least = S.Least < 0.f ? F : FMath::Min(S.Least, F);
				// (the bound and the share of the first frames after the mode is set: none may be over the static share)
				if (S.BoundSaid < 5)
				{
					++S.BoundSaid;
					UE_LOG(LogRDSquareDynRes, Log, TEXT("RDSQUAREDYNRES frame %llu (+%llu): %s, fraction %.4f, bound %.4f"), (unsigned long long)GFrameCounter,
						(unsigned long long)(GFrameCounter - S.OnFrame), RDSdrStatusName(I.Status), F, I.ResolutionFractionUpperBounds[GDynamicPrimaryResolutionFraction]);
				}
			}
		}
		// (the armed mode goes on two frames after its bound: evaluated every frame while armed)
		if (S.Phase == SdrArmed && Mode != 0 && GFrameCounter >= S.ArmFrame + 2)
		{
			const float Share = RDSdrStaticShare();
			if (Share > 0.f && RDSdrTsr()) RDSdrOn(Share);
		}
		if (Now - S.LastEval < 0.25) return;
		S.LastEval = Now; ++S.Evals;
		ARDDungeonGenerator* G = RDSdrGen(W, Now);
		FString Why;
		const bool bWant = RDSdrWant(W, G, Mode, Why);
		S.bWanted = bWant;
		const float Gap = FMath::Max(0.f, CVarRDSquareDynResGap.GetValueOnGameThread());
		if (Mode == 0) { if (S.bActive) RDSdrTurnOff(TEXT("rd.SquareDynRes 0")); return; }
		// (a loading cover up: the switch off and its slow frames are hidden under it; a parked rule always lets go here)
		if (S.bActive && G && G->IsCoverUp16()) { RDSdrTurnOff(TEXT("under the loading cover")); return; }
		const float Share = RDSdrStaticShare();
		// (another city than the one it took hold for: let go of the square at once, whatever the gap, parked if it was on (a travel raises the
		//  cover, which lets go for real); the new square takes hold again after the gap)
		if (S.bActive && Mode == 1 && G && G->TownName != S.Town)
		{
			if (S.Phase == SdrParked) S.Town = G->TownName;
			else if ((S.Phase == SdrOn || S.Phase == SdrEasing) && RDSdrParkOn() && Share > 0.f) { RDSdrPark(TEXT("town changed"), Share); S.Town = G->TownName; return; }
			else { RDSdrTurnOff(TEXT("town changed")); return; }
		}
		switch (S.Phase)
		{
		case SdrOff:
			if (bWant && Share > 0.f && Now - S.LastChange >= Gap) { S.World = W; RDSdrArm(Why, Share); }
			return;
		case SdrArmed:
			if (!bWant) RDSdrTurnOff(TEXT("left before it took hold"));
			return;
		case SdrOn:
			if (bWant)
			{
				// (held: the bound follows the window's size, the least and the budget their switches; a value set back by someone is set again)
				S.Why = Why;
				if (Share > 0.f) RDSdrKeep(Share, false);
				return;
			}
			if (Now - S.LastChange < Gap) return;
			{
				// (she left: the budget raised for rd.SquareDynResEase s, so the engine climbs back toward the static share first)
				const float Ease = FMath::Max(0.f, CVarRDSquareDynResEase.GetValueOnGameThread());
				if (Ease <= 0.f || Share <= 0.f)
				{
					if (RDSdrParkOn() && Share > 0.f) RDSdrPark(TEXT("left"), Share); else RDSdrTurnOff(TEXT("left"));
					return;
				}
				RDSdrSetValues(Share, true, RDSdrIdleBudget);
				S.Phase = SdrEasing; S.EaseStart = Now;
				RDSdrRecord(false, TEXT("left, easing"));
				UE_LOG(LogRDSquareDynRes, Log, TEXT("RDSQUAREDYNRES easing back for %.1f s: %s"), Ease, *RDSdrValues());
			}
			return;
		case SdrEasing:
			if (bWant && Share > 0.f)
			{
				RDSdrSetValues(Share, true); S.Phase = SdrOn; S.Why = Why;
				UE_LOG(LogRDSquareDynRes, Log, TEXT("RDSQUAREDYNRES back while easing (%s): %s"), *Why, *RDSdrValues());
				return;
			}
			if (Now - S.EaseStart >= FMath::Max(0.f, CVarRDSquareDynResEase.GetValueOnGameThread()))
			{
				if (RDSdrParkOn() && Share > 0.f) RDSdrPark(TEXT("left"), Share); else RDSdrTurnOff(TEXT("left"));
			}
			return;
		case SdrParked:
			// (back in a band: on again from here, no arming (the mode is already 2 and its bound the static share), after the gap; parked
			//  with the switch turned to 0 here lets go (rd.SquareDynResPark 0: PR 1's rule from now on))
			if (!RDSdrParkOn()) { RDSdrTurnOff(TEXT("rd.SquareDynResPark 0")); return; }
			if (bWant && Share > 0.f && Now - S.LastChange >= Gap)
			{
				S.Why = Why; S.World = W;
				S.Town = G ? G->TownName : FString();
				RDSdrOn(Share, CVarRDSquareDynResUnparkReset.GetValueOnGameThread() != 0);
				return;
			}
			if (Share > 0.f) RDSdrKeep(Share, true);
			return;
		default: return;
		}
	}

	const TCHAR* RDSdrStatusName(EDynamicResolutionStatus St)
	{
		switch (St)
		{
		case EDynamicResolutionStatus::Unsupported: return TEXT("Unsupported");
		case EDynamicResolutionStatus::Disabled: return TEXT("Disabled");
		case EDynamicResolutionStatus::Paused: return TEXT("Paused");
		case EDynamicResolutionStatus::Enabled: return TEXT("Enabled");
		case EDynamicResolutionStatus::DebugForceEnabled: return TEXT("DebugForceEnabled");
		default: return TEXT("?");
		}
	}
}

float RDSquareDynResDrawnLast() { return GRDSdrD.Last; }

bool RDSquareDynResHolds() { return GRDSdr.bActive && GRDSdr.Phase != SdrParked; }

bool RDSquareDynResParked() { return GRDSdr.bActive && GRDSdr.Phase == SdrParked; }

bool RDSquareDynResActive() { return GRDSdr.bActive; }

FString RDSquareDynResEngine()
{
	if (!GEngine) return TEXT("none|-1|-1");
	FDynamicResolutionStateInfos I;
	GEngine->GetDynamicResolutionCurrentStateInfos(I);
	return FString::Printf(TEXT("%s|%.4f|%.4f"), RDSdrStatusName(I.Status), I.ResolutionFractionApproximations[GDynamicPrimaryResolutionFraction],
		I.ResolutionFractionUpperBounds[GDynamicPrimaryResolutionFraction]);
}

void RDSquareDynResStopNow(const TCHAR* Why)
{
	if (!GRDSdr.bActive) return;
	RDSdrTurnOff(Why);
	// (the engine reads OperationMode at the next frame's start; this frame's view would still take the dynamic share: disabled now, then
	// its status worked out again from the values put back)
	if (GEngine) { GEngine->PauseDynamicResolution(); GEngine->ResumeDynamicResolution(); }
}

static FDelayedAutoRegisterHelper GRDSdrRegister(EDelayedRegisterRunPhase::EndOfEngineInit, []()
{
	if (!IsRunningCommandlet() && !IsRunningDedicatedServer()) GRDSdrExt = FSceneViewExtensions::NewExtension<FRDSdrViewExt>();
	int32 M = -1;
	if (FParse::Value(FCommandLine::Get(), TEXT("RDSquareDynRes="), M))
	{
		CVarRDSquareDynRes.AsVariable()->Set(FMath::Clamp(M, 0, 2), ECVF_SetByCommandline);
		UE_LOG(LogRDSquareDynRes, Log, TEXT("RDSQUAREDYNRES -RDSquareDynRes=%d"), M);
	}
	// (-RDSquareDynResVars=<name>=<value>,...: rd.SquareDynRes<name> set as from the command line, for the package's measures)
	FString Vars;
	if (FParse::Value(FCommandLine::Get(), TEXT("RDSquareDynResVars="), Vars, false))
	{
		TArray<FString> Items; Vars.ParseIntoArray(Items, TEXT(","), true);
		for (const FString& It : Items)
		{
			FString K, V;
			if (!It.Split(TEXT("="), &K, &V)) continue;
			IConsoleVariable* C = IConsoleManager::Get().FindConsoleVariable(*(TEXT("rd.SquareDynRes") + K.TrimStartAndEnd()));
			if (C) C->Set(*V.TrimStartAndEnd(), ECVF_SetByCommandline);
			UE_LOG(LogRDSquareDynRes, Log, TEXT("RDSQUAREDYNRES -RDSquareDynResVars: rd.SquareDynRes%s=%s%s"), *K, *V, C ? TEXT("") : TEXT(" (no such variable)"));
		}
	}
	FWorldDelegates::OnWorldPostActorTick.AddStatic(&RDSdrTick);
	// (a paused world ticks no actors and broadcasts no post actor tick: the Escape menu, the inventory and the panels pause the game.
	//  Its tick start is broadcast all the same: there the rule lets go at once if TSR stops (DLSS switched on at the console) or the
	//  switch goes to 0: PR #258's review)
	FWorldDelegates::OnWorldTickStart.AddLambda([](UWorld* W, ELevelTick, float)
	{
		if (!W || !W->IsGameWorld() || !W->IsPaused()) return;
		FRDSdr& S = GRDSdr;
		if (!S.bActive || (S.World.IsValid() && S.World.Get() != W)) return;
		if (!RDSdrTsr()) RDSquareDynResStopNow(TEXT("not TSR while paused"));
		else if (RDSquareDynResMode() == 0) RDSquareDynResStopNow(TEXT("rd.SquareDynRes 0 while paused"));
	});
	FWorldDelegates::OnWorldCleanup.AddLambda([](UWorld* W, bool, bool)
	{
		FRDSdr& S = GRDSdr;
		if (!S.bActive) return;
		if (S.World.IsValid() && S.World.Get() != W) return;
		for (FRDSdrChange& C : S.Log) RDSdrMeasure(C, RDSdrNow(), true);
		RDSdrTurnOff(TEXT("world cleanup"));
		S.LastChange = -1e9;
	});
	FCoreDelegates::OnPreExit.AddLambda([]() { RDSdrTurnOff(TEXT("exit")); GRDSdrMeasureOn.store(0); GRDSdrExt.Reset(); });
});

// ------------------------------------------------------------------------------------------------ the tests' lines
FString URDSquareDynResLib::GetSquareDynRes()
{
	const FRDSdr& S = GRDSdr;
	const FRDSdrDrawnStats& D = GRDSdrD;
	return FString::Printf(TEXT("sqdyn|%d|%d|%s|%s|%.1f|%.1f|%.1f|%.1f|%.1f|%.1f|%.1f|%.1f|%d|%.2f|%.2f|%d|%d|%.4f|%d|%d|%.4f|%.4f|%.4f|%.4f|%d|%.4f|%.4f"), RDSquareDynResMode(),
		S.bActive ? 1 : 0, *S.Why.Replace(TEXT("|"), TEXT("/")), *RDSquareDynResEngine(), RDSdrGet(SdrMode), RDSdrGet(SdrMin), RDSdrGet(SdrMax), RDSdrGet(SdrBudget),
		S.Saved[SdrMode], S.Saved[SdrMin], S.Saved[SdrMax], S.Saved[SdrBudget], S.Changes, S.DistM, RDSdrStaticShare(), RDSdrTsr() ? 1 : 0, S.Evals, S.Least,
		S.bWanted ? 1 : 0, S.Phase, D.Last, D.OnMax, D.OnLeast, D.OnFirst, D.OnN, D.OffMax, D.OffLeast);
}

TArray<FString> URDSquareDynResLib::GetSquareDynResChanges()
{
	TArray<FString> Out;
	for (const FRDSdrChange& C : GRDSdr.Log)
		Out.Add(FString::Printf(TEXT("change|%d|%s|%s|%.1f|%.1f|%.1f|%d|%.1f|%d"), C.N, C.bOn ? TEXT("on") : TEXT("off"), *C.Why.Replace(TEXT("|"), TEXT("/")),
			C.BeforeMean, C.AfterMean, C.AfterMax, C.bDone ? 1 : 0, C.LateMean, C.Slow));
	return Out;
}

void URDSquareDynResLib::ResetSquareDynResLeast() { GRDSdr.Least = -1.f; GRDSdrD.OnLeast = -1.f; }

float URDSquareDynResLib::GetStaticShare() { return RDSdrStaticShare(); }

float URDSquareDynResLib::GetGpuMs() { return (float)FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles(0)); }
