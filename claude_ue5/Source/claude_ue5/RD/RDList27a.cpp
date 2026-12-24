// The user's list of 2026-12-11 (docs/improvements27.txt; the plan docs/improvements27_plan.md), PR 1: the light lowered where it costs most.
//   "lower lumen and shadows from epic to high in the cities and the worst biomes"
// "After list 26" (docs/performance.md, Shipping, 4K): the volcanoes 22.5 fps, the glacial land 25.0, the temperate autumn forests 33.7 (every
// other biome 35 or more); the cities' squares 24.6 to 36.0, Lumen 8 to 10 ms and the shadows 6 to 8 ms of a 26 to 36 ms frame.
// The rule, on rd.HvPool23's pattern (RDList23e.cpp: an engine setting changed while a town's section stands and put back after):
//  - what: the scalability groups Global Illumination, Reflections and Shadows, each lowered from Epic (3) to High (2) only where it reads
//    Epic; a lower (or higher) setting is left alone, the other groups are untouched. Through the engine's own Scalability::SetQualityLevels
//    (the sg.* variables at the scalability's priority, each group's ini section applied by the engine); where a higher priority holds a group
//    (the variable set by a game setting or the console) the group is set at that priority instead (SetWithCurrentPriority), never above it.
//  - where (rd.Quality27 1): in a city (bTown, a town's section built and she inside its walls: IsInTownWalls) or in a Closed Structures
//    building's level (InBuilding17); in the wilds' worst biomes (rd.QualityBiomes27, by the names the world's table gives them, read under
//    her feet by FRDWildWorld::BiomeAt). The biome's border has a margin: once lowered for a biome, the groups stay lowered while any of
//    eight points rd.QualityMargin27 m round her is still of a worst biome. rd.Quality27 2: everywhere (for measuring), 0: off.
//  - when: at most once every rd.QualityGap27 s (5) of real time, unless the loading cover is up (it hides the change); turning the switch
//    off puts the groups back at once. A group someone set back to Epic while the rule holds them (the Options page) is lowered again.
//  - put back: when she leaves, when the switch is turned off, on world cleanup (play ends, a level closes), before the engine exits. Only
//    a group still at what the rule set (High) is put back: a group changed since by the player is left as the player set it.
//  - each change logged (RDQUALITY27) with the frames' times round it (2 s before, 3 s after: a hitch the change makes shows there).
#include "RD/RDList27a.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "Misc/DelayedAutoRegister.h"
#include "Misc/Parse.h"
#include "Scalability.h"
#include "GameFramework/GameUserSettings.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList27a, Log, All);

static TAutoConsoleVariable<int32> CVarRDQuality27(TEXT("rd.Quality27"), 1,
	TEXT("The list of 2026-12-11 (PR 1): the scalability groups Global Illumination, Reflections and Shadows lowered from Epic to High: 0 never, 1 in the cities and the wilds' worst biomes (rd.QualityBiomes27), 2 everywhere (for measuring); -RDQuality27=<n> on the command line"));
static TAutoConsoleVariable<float> CVarRDQualityGap27(TEXT("rd.QualityGap27"), 5.f,
	TEXT("The list of 2026-12-11 (PR 1): the least time (real seconds) between two changes of rd.Quality27's rule (none while the loading cover is up; turning the switch off puts them back at once)"));
static TAutoConsoleVariable<float> CVarRDQualityMargin27(TEXT("rd.QualityMargin27"), 75.f,
	TEXT("The list of 2026-12-11 (PR 1): metres round her within which a worst biome still holds the groups lowered once lowered for it (the border's margin)"));
static TAutoConsoleVariable<FString> CVarRDQualityBiomes27(TEXT("rd.QualityBiomes27"), TEXT("volcanoes,glacial,temperate autumn forests,jungles"),          // (jungles: the list of 2026-12-14, PR 4, a closed broadleaf forest's stand-ins: judged, not measured)
	TEXT("The list of 2026-12-11 (PR 1): the wilds' biomes (their names in the world's table, comma separated) where rd.Quality27 1 lowers the groups"));

// (round b27: the global illumination's group took 563 ms to set and the shadows' and reflections' under 1 ms each (888 quality27w's
// one-at-a-time trial); one group a frame by default: the two cheap ones no longer wait on the dear one's frame, each change's own cost is
// recorded, and the whole change takes two frames more)
static TAutoConsoleVariable<int32> CVarRDQualitySpread27(TEXT("rd.QualitySpread27"), 1,
	TEXT("The list of 2026-12-11 (PR 1): 0 = the three groups changed together; n = one group at a time (the shadows, the reflections, then the global illumination), n frames apart (1, the default: one a frame), each change recorded by itself (all together while the loading cover is up)"));

// (TODO.md's performance work of 2026-12-23: the global illumination group's call took 130 to 225 ms of the game thread at every city's gate.
// Its section writes r.Lumen.DiffuseIndirect.Allow and r.MeshCardRepresentation.SkeletalMesh, whose callbacks make every component's render
// state again, and the engine calls them on every write, also of the value already held, as both are at Epic and at High)
static TAutoConsoleVariable<int32> CVarRDQualityQuiet31(TEXT("rd.QualityQuiet31"), 1,
	TEXT("rd.Quality27's change without the engine's needless rebuild of every render state: 1 = the two Lumen variables that rebuild it do so only when their value changed; 0 = on every change, as before"));

int32 RDQuality27Mode() { return FMath::Clamp(CVarRDQuality27.GetValueOnGameThread(), 0, 2); }

namespace
{
	const int32 RDQ27Groups = 3;
	const TCHAR* const RDQ27Short[RDQ27Groups] = { TEXT("gi"), TEXT("refl"), TEXT("shadow") };
	const TCHAR* const RDQ27Cvar[RDQ27Groups] = { TEXT("sg.GlobalIlluminationQuality"), TEXT("sg.ReflectionQuality"), TEXT("sg.ShadowQuality") };
	const int32 RDQ27Epic = 3, RDQ27High = 2;
	// (the order a spread change takes them in: the shadows, the reflections, then the global illumination (its section also switches the ray
	// tracing scene's build mode and hit lighting: the likeliest of the three to stall))
	const int32 RDQ27Order[RDQ27Groups] = { 2, 1, 0 };

	struct FRDQ27Frame { double T = 0.0; float Ms = 0.f; };
	struct FRDQ27Change
	{
		int32 N = 0; double T = 0.0; bool bDown = true; bool bCover = false; bool bDone = false; bool bCut = false;
		bool bStep = false;          // (the next group of a change spread over frames, not a change of its own: no gap before it)
		FString Why, From, To;
		float SetMs = 0.f, BeforeMax = 0.f, BeforeMean = 0.f, AfterMax = 0.f, AfterMean = 0.f; int32 AfterN = 0;
	};

	struct FRDQ27
	{
		int32 Saved[RDQ27Groups] = { -1, -1, -1 };   // (the level before the rule lowered it; -1 not lowered by the rule)
		bool bActive = false;                       // (the rule holds the groups lowered)
		bool bWanted = false;
		FString Why = TEXT("none");                 // (city, building, biome, everywhere, none)
		FString Biome = TEXT("-");
		TWeakObjectPtr<UWorld> World;               // (the world the rule lowered them for)
		TWeakObjectPtr<ARDDungeonGenerator> Gen;
		double Start = -1.0, LastFrame = 0.0, LastEval = -1e9, LastChange = -1e9, LastFind = -1e9;
		bool bCover = false;
		bool bStepping = false;                     // (a spread change under way: the next group after rd.QualitySpread27's frames, not the gap)
		bool bStepDown = false;                     // (which way it goes: a turn the other way waits for the gap)
		uint64 LastChangeFrame = 0;
		int32 Changes = 0, Evals = 0, Taken = 0;    // (Taken: the last change -RDPerf wrote, RDQuality27TakeDone)
		TArray<FRDQ27Frame> Frames;
		TArray<FRDQ27Change> Log;
	};
	FRDQ27 GRDQ27;

	int32& RDQ27Field(Scalability::FQualityLevels& Q, int32 I)
	{
		return I == 0 ? Q.GlobalIlluminationQuality : I == 1 ? Q.ReflectionQuality : Q.ShadowQuality;
	}

	FString RDQ27Text(const Scalability::FQualityLevels& Q)
	{
		return FString::Printf(TEXT("%d %d %d"), Q.GlobalIlluminationQuality, Q.ReflectionQuality, Q.ShadowQuality);
	}

	double RDQ27Now() { return FPlatformTime::Seconds(); }

	/** the frames' times round a change, once 3 s have passed after it (or now, unfinished, when asked to) */
	void RDQ27Measure(FRDQ27Change& C, double Now, bool bFinal)
	{
		if (C.bDone) return;
		double Bs = 0.0, As = 0.0; int32 Bn = 0, An = 0; float Bm = 0.f, Am = 0.f;
		for (const FRDQ27Frame& F : GRDQ27.Frames)
		{
			if (F.T >= C.T - 2.0 && F.T < C.T) { Bs += F.Ms; ++Bn; Bm = FMath::Max(Bm, F.Ms); }
			else if (F.T >= C.T && F.T <= C.T + 3.0) { As += F.Ms; ++An; Am = FMath::Max(Am, F.Ms); }
		}
		C.BeforeMax = Bm; C.BeforeMean = Bn ? (float)(Bs / Bn) : 0.f; C.AfterMax = Am; C.AfterMean = An ? (float)(As / An) : 0.f; C.AfterN = An;
		if (Now - C.T >= 3.0 || bFinal)
		{
			C.bCut = Now - C.T < 3.0;
			UE_LOG(LogRDList27a, Log, TEXT("RDQUALITY27 change %d (%s, %s): frames 2 s before max %.1f ms mean %.1f; 3 s after max %.1f ms mean %.1f (%d frames)%s"),
				C.N, C.bDown ? TEXT("down") : TEXT("up"), *C.Why, C.BeforeMax, C.BeforeMean, C.AfterMax, C.AfterMean, C.AfterN, C.bCut ? TEXT(" (cut short)") : TEXT(""));
			C.bDone = true;
		}
	}

	void RDQ27Record(bool bDown, const FString& Why, const FString& From, const FString& To, float SetMs, bool bStep)
	{
		FRDQ27& S = GRDQ27;
		FRDQ27Change C; C.N = ++S.Changes; C.T = RDQ27Now(); C.bDown = bDown; C.bCover = S.bCover; C.Why = Why; C.From = From; C.To = To; C.SetMs = SetMs;
		C.bStep = bStep;
		S.Log.Add(C);
		if (S.Log.Num() > 32) S.Log.RemoveAt(0);
		S.LastChange = C.T; S.LastChangeFrame = GFrameCounter;
	}

	/** the variables whose callback makes the render states again, held quiet while a group is set: each one's callback is put back at the end,
	 *  and called once then if its value did change (rd.QualityQuiet31) */
	struct FRDQ31Quiet
	{
		struct FHeld { IConsoleVariable* Var = nullptr; FString Was; FConsoleVariableMulticastDelegate Call; };
		TArray<FHeld> Held;
		FRDQ31Quiet()
		{
			if (CVarRDQualityQuiet31.GetValueOnGameThread() == 0) return;
			for (const TCHAR* Name : { TEXT("r.Lumen.DiffuseIndirect.Allow"), TEXT("r.MeshCardRepresentation.SkeletalMesh") })
			{
				IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(Name);
				if (!V) continue;
				FHeld& H = Held.AddDefaulted_GetRef();
				H.Var = V; H.Was = V->GetString(); H.Call = V->OnChangedDelegate();
				V->OnChangedDelegate().Clear();
			}
		}
		~FRDQ31Quiet()
		{
			for (FHeld& H : Held)
			{
				H.Var->OnChangedDelegate() = H.Call;
				if (H.Var->GetString() != H.Was) H.Call.Broadcast(H.Var);
			}
		}
	};

	/** set the groups to Q through the engine; a group that did not take (a higher priority holds its variable) set at that priority */
	void RDQ27Apply(const Scalability::FQualityLevels& Want)
	{
		FRDQ31Quiet Quiet;
		Scalability::SetQualityLevels(Want);
		Scalability::FQualityLevels Got = Scalability::GetQualityLevels();
		for (int32 I = 0; I < RDQ27Groups; ++I)
		{
			Scalability::FQualityLevels W2 = Want;
			const int32 Wv = RDQ27Field(W2, I);
			if (RDQ27Field(Got, I) == Wv) continue;
			if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(RDQ27Cvar[I]))
			{
				V->SetWithCurrentPriority(Wv);
				UE_LOG(LogRDList27a, Log, TEXT("RDQUALITY27 %s held by a higher priority: set at its own to %d (reads %d)"), RDQ27Cvar[I], Wv, V->GetInt());
			}
		}
	}

	/** the groups lowered from Epic: all at once, or (bOne: rd.QualitySpread27) the next one alone, its change recorded by itself */
	void RDQ27Lower(const FString& Why, bool bOne = false)
	{
		FRDQ27& S = GRDQ27;
		const double T0 = RDQ27Now();
		Scalability::FQualityLevels Q = Scalability::GetQualityLevels();
		const FString From = RDQ27Text(Q);
		FString Which;
		bool bAny = false, bMore = false;
		for (const int32 I : RDQ27Order)
		{
			int32& L = RDQ27Field(Q, I);
			if (L != RDQ27Epic) continue;
			if (bOne && bAny) { bMore = true; continue; }
			if (S.Saved[I] < 0) S.Saved[I] = L;
			L = RDQ27High; bAny = true;
			Which += Which.IsEmpty() ? RDQ27Short[I] : *(FString(TEXT("+")) + RDQ27Short[I]);
		}
		const bool bWas = S.bActive;
		const bool bStep = S.bStepping && S.bStepDown;
		S.bActive = true; S.Why = Why; S.bStepping = bMore; S.bStepDown = true;
		if (!bAny)
		{
			if (!bWas) UE_LOG(LogRDList27a, Log, TEXT("RDQUALITY27 %s: nothing at Epic to lower (gi refl shadow %s)"), *Why, *From);
			return;
		}
		RDQ27Apply(Q);
		const FString To = RDQ27Text(Scalability::GetQualityLevels());
		const float Ms = (float)((RDQ27Now() - T0) * 1000.0);
		RDQ27Record(true, FString::Printf(TEXT("%s [%s]"), *Why, *Which), From, To, Ms, bStep);
		UE_LOG(LogRDList27a, Log, TEXT("RDQUALITY27 lowered %s (%s, biome %s%s): gi refl shadow %s -> %s in %.2f ms (frame %llu)%s"), *Which, *Why, *S.Biome, S.bCover ? TEXT(", under the loading cover") : TEXT(""),
			*From, *To, Ms, (unsigned long long)GFrameCounter, bMore ? TEXT(" (the next group after rd.QualitySpread27's frames)") : TEXT(""));
	}

	/** the groups put back: all at once, or (bOne) the next one alone; the rule lets go once none is left lowered */
	void RDQ27Restore(const TCHAR* Why, bool bOne = false)
	{
		FRDQ27& S = GRDQ27;
		const bool bWas = S.bActive;
		const bool bStep = S.bStepping && !S.bStepDown;
		bool bSaved = false;
		for (int32 I = 0; I < RDQ27Groups; ++I) bSaved |= S.Saved[I] >= 0;
		auto LetGo = [&S]() { S.bActive = false; S.bStepping = false; S.Why = TEXT("none"); S.World.Reset(); };
		if (!bSaved) { if (bWas) UE_LOG(LogRDList27a, Log, TEXT("RDQUALITY27 let go (%s): nothing had been lowered"), Why); LetGo(); return; }
		const double T0 = RDQ27Now();
		Scalability::FQualityLevels Q = Scalability::GetQualityLevels();
		const FString From = RDQ27Text(Q);
		FString Which;
		bool bAny = false;
		for (const int32 I : RDQ27Order)
		{
			if (S.Saved[I] < 0) continue;
			if (bOne && bAny) continue;
			int32& L = RDQ27Field(Q, I);
			// (only what still reads as the rule set it: a group the player changed since stays as the player set it)
			if (L == RDQ27High) { L = S.Saved[I]; bAny = true; Which += Which.IsEmpty() ? RDQ27Short[I] : *(FString(TEXT("+")) + RDQ27Short[I]); }
			S.Saved[I] = -1;
		}
		bool bLeft = false;
		for (int32 I = 0; I < RDQ27Groups; ++I) bLeft |= S.Saved[I] >= 0;
		if (bLeft) { S.bStepping = true; S.bStepDown = false; } else LetGo();
		if (!bAny) { UE_LOG(LogRDList27a, Log, TEXT("RDQUALITY27 let go (%s): the groups were changed since (%s), left as they are"), Why, *From); return; }
		RDQ27Apply(Q);
		const FString To = RDQ27Text(Scalability::GetQualityLevels());
		const float Ms = (float)((RDQ27Now() - T0) * 1000.0);
		RDQ27Record(false, FString::Printf(TEXT("%s [%s]"), Why, *Which), From, To, Ms, bStep);
		UE_LOG(LogRDList27a, Log, TEXT("RDQUALITY27 put back %s (%s): gi refl shadow %s -> %s in %.2f ms (frame %llu)"), *Which, Why, *From, *To, Ms, (unsigned long long)GFrameCounter);
	}

	bool RDQ27IsWorst(const FRDWildWorld& W, int32 B, const TArray<FString>& Worst)
	{
		const FString N = W.BiomeName(B).TrimStartAndEnd();
		if (N.IsEmpty()) return false;
		for (const FString& X : Worst) if (N.Equals(X, ESearchCase::IgnoreCase)) return true;
		return false;
	}

	ARDDungeonGenerator* RDQ27Gen(UWorld* W, double Now)
	{
		FRDQ27& S = GRDQ27;
		if (ARDDungeonGenerator* G = S.Gen.Get(); G && G->GetWorld() == W) return G;
		if (Now - S.LastFind < 1.0) return nullptr;
		S.LastFind = Now;
		for (TActorIterator<ARDDungeonGenerator> It(W); It; ++It) { S.Gen = *It; return *It; }
		S.Gen.Reset();
		return nullptr;
	}

	/** whether the rule wants the groups lowered where she is, and why */
	bool RDQ27Want(UWorld* W, ARDDungeonGenerator* G, int32 Mode, FString& Why)
	{
		FRDQ27& S = GRDQ27;
		S.Biome = TEXT("-");
		if (Mode >= 2) { Why = TEXT("everywhere"); return true; }
		if (Mode <= 0 || !G || G->bMenuDryRun) return false;
		if (G->bTown && G->InBuilding17 >= 0) { Why = TEXT("building"); return true; }
		const APawn* Her = UGameplayStatics::GetPlayerPawn(W, 0);
		if (!Her) return false;
		const FVector At = Her->GetActorLocation();
		if (G->bTown && G->IsInTownWalls(At)) { Why = FString::Printf(TEXT("city %s"), *G->TownName); return true; }
		if (!G->bWild || !G->Wild.IsValid() || !G->IsWildReady()) return false;
		const FRDWildWorld& Wd = *G->Wild;
		TArray<FString> Worst;
		CVarRDQualityBiomes27.GetValueOnGameThread().ParseIntoArray(Worst, TEXT(","), true);
		for (FString& X : Worst) X.TrimStartAndEndInline();
		const double Xm = At.X / 100.0, Ym = At.Y / 100.0;
		const int32 B = Wd.BiomeAt(Xm, Ym);
		S.Biome = Wd.BiomeName(B);
		if (RDQ27IsWorst(Wd, B, Worst)) { Why = FString::Printf(TEXT("biome %s"), *S.Biome); return true; }
		// (the border's margin: held lowered for a biome while one of eight points round her is still of a worst one)
		if (S.bActive && S.Why.StartsWith(TEXT("biome")))
		{
			const double Mg = FMath::Max(0.f, CVarRDQualityMargin27.GetValueOnGameThread());
			for (int32 K = 0; K < 8 && Mg > 0.0; ++K)
			{
				const double A = K * UE_DOUBLE_PI / 4.0;
				const int32 Bk = Wd.BiomeAt(Xm + Mg * FMath::Cos(A), Ym + Mg * FMath::Sin(A));
				if (RDQ27IsWorst(Wd, Bk, Worst)) { Why = FString::Printf(TEXT("biome %s (margin)"), *Wd.BiomeName(Bk)); return true; }
			}
		}
		return false;
	}

	void RDQ27Tick(UWorld* W, ELevelTick, float)
	{
		if (!W || !W->IsGameWorld()) return;
		FRDQ27& S = GRDQ27;
		const double Now = RDQ27Now();
		// (the frames' times, real: kept 8 s)
		if (S.Start < 0.0) S.Start = Now;
		if (S.LastFrame > 0.0) { FRDQ27Frame F; F.T = Now; F.Ms = (float)((Now - S.LastFrame) * 1000.0); S.Frames.Add(F); }
		S.LastFrame = Now;
		int32 Drop = 0;
		while (Drop < S.Frames.Num() && Now - S.Frames[Drop].T > 8.0) ++Drop;
		if (Drop > 0) S.Frames.RemoveAt(0, Drop, EAllowShrinking::No);
		for (FRDQ27Change& C : S.Log) RDQ27Measure(C, Now, false);
		const int32 Spread = FMath::Max(0, CVarRDQualitySpread27.GetValueOnGameThread());
		// (evaluated every 0.25 s; every frame while a change spread over frames is under way, so its next group is not held back)
		if (!(S.bStepping && Spread > 0) && Now - S.LastEval < 0.25) return;
		S.LastEval = Now; ++S.Evals;
		const int32 Mode = RDQuality27Mode();
		ARDDungeonGenerator* G = RDQ27Gen(W, Now);
		S.bCover = G && G->IsCoverUp16();
		FString Why;
		const bool bWant = RDQ27Want(W, G, Mode, Why);
		S.bWanted = bWant;
		if (Mode == 0) { if (S.bActive) RDQ27Restore(TEXT("rd.Quality27 0")); return; }
		const bool bOne = Spread > 0 && !S.bCover;            // (under the cover all at once: it hides them)
		// (the next group of a spread change goes after its frames; a change of its own, or a turn the other way, after the gap)
		const bool bCont = S.bStepping && bOne && bWant == S.bStepDown;
		const bool bGapOk = S.bCover || (bCont ? GFrameCounter - S.LastChangeFrame >= (uint64)Spread
			: Now - S.LastChange >= FMath::Max(0.f, CVarRDQualityGap27.GetValueOnGameThread()));
		if (bWant)
		{
			// (a group set back to Epic by someone while held lowered is lowered again, within the same gap)
			bool bEpicLeft = false;
			{
				Scalability::FQualityLevels Q = Scalability::GetQualityLevels();
				for (int32 I = 0; I < RDQ27Groups; ++I) bEpicLeft |= RDQ27Field(Q, I) == RDQ27Epic;
			}
			if (S.bActive && !bEpicLeft) { S.Why = Why; return; }
			if (!bGapOk) return;
			S.World = W;
			RDQ27Lower(Why, bOne);
		}
		else if (S.bActive && bGapOk) RDQ27Restore(TEXT("left"), bOne);
	}
}

namespace
{
	FString RDQ27ChangeLine(const FRDQ27Change& C)
	{
		const FRDQ27& S = GRDQ27;
		return FString::Printf(TEXT("%d|%.2f|%s|%s|%s|%s|%.2f|%d|%.1f|%.1f|%.1f|%.1f|%d|%d|%d"), C.N, S.Start >= 0.0 ? C.T - S.Start : 0.0, C.bDown ? TEXT("down") : TEXT("up"),
			*C.Why.Replace(TEXT("|"), TEXT("/")), *C.From, *C.To, C.SetMs, C.bCover ? 1 : 0, C.BeforeMax, C.BeforeMean, C.AfterMax, C.AfterMean, C.AfterN,
			C.bDone ? (C.bCut ? 2 : 1) : 0, C.bStep ? 1 : 0);
	}
}

TArray<FString> RDQuality27TakeDone()
{
	FRDQ27& S = GRDQ27;
	TArray<FString> Out;
	for (const FRDQ27Change& C : S.Log)
		if (C.bDone && C.N > S.Taken) { Out.Add(RDQ27ChangeLine(C)); S.Taken = C.N; }
	return Out;
}

FString RDQuality27Line()
{
	const FRDQ27& S = GRDQ27;
	const Scalability::FQualityLevels Q = Scalability::GetQualityLevels();
	return FString::Printf(TEXT("%d|%d|%s|%d|%d|%d"), RDQuality27Mode(), S.bActive ? 1 : 0, *S.Why.Replace(TEXT("|"), TEXT("/")), Q.GlobalIlluminationQuality, Q.ReflectionQuality, Q.ShadowQuality);
}

void RDQuality27AroundSave(UGameUserSettings* Gs, TFunctionRef<void()> Do)
{
	FRDQ27& S = GRDQ27;
	// (the groups the rule lowered and that still read as it set them: the player's own levels for the call)
	bool bOurs[RDQ27Groups] = { false, false, false };
	bool bAny = false;
	Scalability::FQualityLevels Q = Scalability::GetQualityLevels();
	for (int32 I = 0; I < RDQ27Groups; ++I)
	{
		int32& L = RDQ27Field(Q, I);
		if (S.Saved[I] >= 0 && L == RDQ27High) { L = S.Saved[I]; bOurs[I] = bAny = true; }
	}
	if (!bAny) { Do(); return; }
	RDQ27Apply(Q);
	// (ApplySettings sets the groups from the settings' own levels: those are the player's too)
	if (Gs)
		for (int32 I = 0; I < RDQ27Groups; ++I)
			if (bOurs[I]) { int32& M = RDQ27Field(Gs->ScalabilityQuality, I); if (M == RDQ27High) M = S.Saved[I]; }
	Do();
	// (lowered again: only a group the call left at the player's level)
	Scalability::FQualityLevels After = Scalability::GetQualityLevels();
	bool bLower = false;
	for (int32 I = 0; I < RDQ27Groups; ++I)
	{
		if (!bOurs[I]) continue;
		int32& L = RDQ27Field(After, I);
		if (L == S.Saved[I]) { L = RDQ27High; bLower = true; }
		else S.Saved[I] = -1;          // (the call changed it: the player's choice now, not the rule's to put back)
	}
	if (bLower) RDQ27Apply(After);
	UE_LOG(LogRDList27a, Log, TEXT("RDQUALITY27 the user settings saved with the player's own levels (gi refl shadow %s), held at %s again"), *RDQ27Text(Q), *RDQ27Text(Scalability::GetQualityLevels()));
}

static FDelayedAutoRegisterHelper GRDQ27Register(EDelayedRegisterRunPhase::EndOfEngineInit, []()
{
	int32 Q = -1;
	if (FParse::Value(FCommandLine::Get(), TEXT("RDQuality27="), Q))
	{
		CVarRDQuality27.AsVariable()->Set(FMath::Clamp(Q, 0, 2), ECVF_SetByCommandline);
		UE_LOG(LogRDList27a, Log, TEXT("RDQUALITY27 -RDQuality27=%d"), Q);
	}
	FWorldDelegates::OnWorldPostActorTick.AddStatic(&RDQ27Tick);
	// (play ended, a level closed: the editor keeps the console's values, a package its groups for the next level)
	FWorldDelegates::OnWorldCleanup.AddLambda([](UWorld* W, bool, bool)
	{
		FRDQ27& S = GRDQ27;
		if (!S.bActive && S.Saved[0] < 0 && S.Saved[1] < 0 && S.Saved[2] < 0) return;
		if (S.World.IsValid() && S.World.Get() != W) return;
		for (FRDQ27Change& C : S.Log) RDQ27Measure(C, RDQ27Now(), true);
		RDQ27Restore(TEXT("world cleanup"));
		S.LastChange = -1e9;          // (the next world may lower them at once: its first seconds are under the loading cover)
	});
	FCoreDelegates::OnPreExit.AddLambda([]() { if (GRDQ27.bActive) RDQ27Restore(TEXT("exit")); });
});

// ------------------------------------------------------------------------------------------------ the tests' lines
FString URDQuality27Lib::GetQuality27()
{
	const FRDQ27& S = GRDQ27;
	const Scalability::FQualityLevels Q = Scalability::GetQualityLevels();
	const double Since = S.LastChange > -1e8 ? RDQ27Now() - S.LastChange : -1.0;
	return FString::Printf(TEXT("quality27|%d|%d|%s|%d|%d|%d|%d|%d|%d|%d|%.2f|%s|%d|%d|%.1f|%d|%d|%d"), RDQuality27Mode(), S.bActive ? 1 : 0, *S.Why.Replace(TEXT("|"), TEXT("/")),
		Q.GlobalIlluminationQuality, Q.ReflectionQuality, Q.ShadowQuality, S.Saved[0], S.Saved[1], S.Saved[2], S.Changes, Since,
		*S.Biome.Replace(TEXT("|"), TEXT("/")), S.bWanted ? 1 : 0, S.bCover ? 1 : 0, CVarRDQualityGap27.GetValueOnGameThread(), S.Evals, CVarRDQualitySpread27.GetValueOnGameThread(), S.bStepping ? 1 : 0);
}

FString URDQuality27Lib::GetEngineLight27()
{
	static const TCHAR* const Names[] = { TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"), TEXT("r.Lumen.Reflections.DownsampleFactor"), TEXT("r.Shadow.Virtual.MaxPhysicalPages"),
		TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"), TEXT("r.LumenScene.Radiosity.ProbeSpacing"), TEXT("r.Lumen.TraceMeshSDFs.Allow"),
		TEXT("r.Lumen.HardwareRayTracing.HitLighting.Allowed"), TEXT("r.VolumetricFog.GridPixelSize"), TEXT("r.SSR.Quality"), TEXT("r.Shadow.Virtual.SMRT.RayCountLocal") };
	FString Out = TEXT("light27");
	for (const TCHAR* N : Names)
	{
		const IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(N);
		Out += TEXT("|") + (V ? V->GetString() : FString(TEXT("-")));
	}
	return Out;
}

TArray<FString> URDQuality27Lib::GetQuality27Changes()
{
	TArray<FString> Out;
	const FRDQ27& S = GRDQ27;
	for (const FRDQ27Change& C : S.Log)
		Out.Add(TEXT("change|") + RDQ27ChangeLine(C));
	return Out;
}

void URDQuality27Lib::ClearQuality27Changes()
{
	GRDQ27.Log.Reset(); GRDQ27.Taken = GRDQ27.Changes;
}
