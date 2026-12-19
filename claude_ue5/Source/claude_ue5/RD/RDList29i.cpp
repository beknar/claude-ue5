// The user's list of 2026-12-17 (docs/improvements29.txt; the plan docs/improvements29_plan.md), PR 10: the volcanoes' frame rate ("raise
// it without hurting the graphics"). Measured before (docs/performance.md, After list 27, 4K Shipping): the volcanoes 21.5 FPS against the
// hills' 37.9; the game thread 14.9 ms and the drawing thread 36.1 ms against the GPU's 18.1; the task graph's workers 41 % busy (87 % at
// most); 658 skeletal meshes of which 9 drawn (the hills 197); rd.QualityBiomes27's lowered Lumen gained nothing there. A frame bound on the
// CPU, not on the GPU. The candidates found in the code, each behind a switch of its own, read and applied every rd.Volcano29Every s, in
// the volcanic biomes only (the biome under her a volcano, a caldera or a lava field), out of a town's walls:
//   Fx      every effect in the world farther than rd.Volcano29FxM times its own scale (1 at least) from her: paused (its simulation
//           stopped, its last particles still drawn). The scenery's effects (RDWildRuin12.cpp's fx= pieces: auto-activated, never culled by
//           distance, switched only by their hours in TickWildScenery13: the volcanoes' smoke, steam and fire kinds) are the most of them;
//           nearer than that nothing is touched
//   Anim    every skeletal mesh but her own and the towns' budgeted bodies (URDNpcMesh25, list 25's allocator) farther than
//           rd.Volcano29AnimM: its pose ticked only while it is drawn (OnlyTickMontagesAndRefreshBonesWhenPlayingMontages: a montage and its
//           notifies still tick and move its bones), where it ticked its pose drawn or not
//   Shadow  the wilds' point and spot lights (the chunks' and the generator's: the camps' fires cast shadows, RDWild10.cpp) farther than
//           rd.Volcano29ShadowM: no shadow
// Each is undone as she comes nearer (a band of 10 %), when its switch or rd.Volcano29 goes to 0, in a town's walls, out of the volcanic
// biomes or for another generator: what was changed is put back as it was (a value changed by someone else since is left as it is). The
// lava's lights and ribbons, the ash, the embers and the burning houses' fires (RDList29l.cpp, RDList29x.cpp) have switches of their own
// (rd.Lava29Lights, rd.Lava29RibbonM, rd.Ash29, rd.Lava29Fires, rd.Lava29FireLights): they take away what she sees, and the test reads
// their cost by them; they are not changed here. Lumen (rd.QualityBiomes27) is left as it is (the plan).
// GetVolcano29Census: what stands round her (the skeletal meshes, the effects, the lights, the instances, the procedural meshes, the actors
// ticking, the chunks' regrids, the threads' times), for the test (888 volcano29) to name the costliest part.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "RD/RDList25b.h"
#include "RD/RDMistward.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/LocalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "ProceduralMeshComponent.h"
#include "UObject/UObjectHash.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "RenderTimer.h"
#include "RenderCore.h"
#include "Misc/DelayedAutoRegister.h"
#include "DynamicRHI.h"
#include "RHI.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList29i, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDVolcano29(TEXT("rd.Volcano29"), 1,
		TEXT("The volcanoes' frame rate (the list of 2026-12-17, PR 10): 1 its fixes in the volcanic biomes out of a town's walls, 2 everywhere out of a town's walls (a test's comparison), 0 none (as before; what was changed put back)"));
	TAutoConsoleVariable<int32> CVarRDVolcano29Fx(TEXT("rd.Volcano29Fx"), 1, TEXT("Behind rd.Volcano29: the effects farther than rd.Volcano29FxM times their scale paused (0: none paused)"));
	TAutoConsoleVariable<float> CVarRDVolcano29FxM(TEXT("rd.Volcano29FxM"), 120.f, TEXT("The effects nearer than this (m, times the effect's scale) are never paused"));
	TAutoConsoleVariable<int32> CVarRDVolcano29Anim(TEXT("rd.Volcano29Anim"), 1, TEXT("Behind rd.Volcano29: the skeletal meshes farther than rd.Volcano29AnimM tick their pose only while drawn (0: as they were)"));
	TAutoConsoleVariable<float> CVarRDVolcano29AnimM(TEXT("rd.Volcano29AnimM"), 50.f, TEXT("The skeletal meshes nearer than this (m) are never changed"));
	TAutoConsoleVariable<int32> CVarRDVolcano29Shadow(TEXT("rd.Volcano29Shadow"), 1, TEXT("Behind rd.Volcano29: the wilds' point and spot lights farther than rd.Volcano29ShadowM cast no shadow (0: as they were)"));
	TAutoConsoleVariable<float> CVarRDVolcano29ShadowM(TEXT("rd.Volcano29ShadowM"), 40.f, TEXT("The wilds' lights nearer than this (m) keep their shadows"));
	TAutoConsoleVariable<float> CVarRDVolcano29Every(TEXT("rd.Volcano29Every"), 0.5f, TEXT("The volcanoes' fixes are read and applied this often (s)"));

	FORCEINLINE bool RDL29iVolcanic(int32 Shape) { return Shape == ERDWShape::Volcano || Shape == ERDWShape::Caldera || Shape == ERDWShape::LavaField; }

	/** what the fixes changed, to put back */
	struct FRDL29iState
	{
		TWeakObjectPtr<ARDDungeonGenerator> Gen;
		double Next = 0.0;
		bool bActive = false;
		FString Why = TEXT("-");
		FString Biome = TEXT("-");
		TSet<TWeakObjectPtr<UNiagaraComponent>> Paused;
		TMap<TWeakObjectPtr<USkeletalMeshComponent>, uint8> Anim;          // (the option it had)
		TSet<TWeakObjectPtr<ULocalLightComponent>> Shadowless;
		int32 Passes = 0;
		double PassMs = 0.0, PassMsMax = 0.0;
	};
	FRDL29iState GRDL29i;

	const EVisibilityBasedAnimTickOption RDL29iDrawnOnly = EVisibilityBasedAnimTickOption::OnlyTickMontagesAndRefreshBonesWhenPlayingMontages;

	void RDL29iRestoreFx(FRDL29iState& St)
	{
		for (const TWeakObjectPtr<UNiagaraComponent>& Wp : St.Paused) if (UNiagaraComponent* Nc = Wp.Get()) Nc->SetPaused(false);
		St.Paused.Reset();
	}

	void RDL29iRestoreAnim(FRDL29iState& St)
	{
		for (const TPair<TWeakObjectPtr<USkeletalMeshComponent>, uint8>& Kv : St.Anim)
			if (USkeletalMeshComponent* Sk = Kv.Key.Get())
				if (Sk->VisibilityBasedAnimTickOption == RDL29iDrawnOnly) Sk->VisibilityBasedAnimTickOption = (EVisibilityBasedAnimTickOption)Kv.Value;
		St.Anim.Reset();
	}

	void RDL29iRestoreShadow(FRDL29iState& St)
	{
		for (const TWeakObjectPtr<ULocalLightComponent>& Wp : St.Shadowless) if (ULocalLightComponent* Lc = Wp.Get()) if (!Lc->CastShadows) Lc->SetCastShadows(true);
		St.Shadowless.Reset();
	}

	void RDL29iRestoreAll(FRDL29iState& St)
	{
		RDL29iRestoreFx(St); RDL29iRestoreAnim(St); RDL29iRestoreShadow(St);
	}

	/** whether the fixes apply where she stands, and why; the biome under her */
	bool RDL29iWant(ARDDungeonGenerator* G, const FVector& At, int32 Mode, FString& Why, FString& Biome)
	{
		Biome = TEXT("-");
		if (Mode <= 0) { Why = TEXT("off"); return false; }
		if (!G || G->bMenuDryRun || !G->bWild || !G->Wild.IsValid() || !G->IsWildReady()) { Why = TEXT("not wild"); return false; }
		const FRDWildWorld& Wd = *G->Wild;
		const int32 B = Wd.BiomeAt(At.X / 100.0, At.Y / 100.0);
		Biome = Wd.BiomeName(B);
		if (G->IsInTownWalls(At)) { Why = TEXT("town"); return false; }
		if (Mode >= 2) { Why = TEXT("everywhere"); return true; }
		if (Wd.Biomes.IsValidIndex(B) && RDL29iVolcanic((int32)Wd.Biomes[B].Shape)) { Why = FString::Printf(TEXT("biome %s"), *Biome); return true; }
		Why = TEXT("not volcanic");
		return false;
	}

	template <typename T>
	void RDL29iCollect(UWorld* W, TArray<T*>& Out)
	{
		TArray<UObject*> Objs;
		GetObjectsOfClass(T::StaticClass(), Objs, true, RF_ClassDefaultObject, EInternalObjectFlags::Garbage);
		Out.Reset(Objs.Num());
		for (UObject* O : Objs)
		{
			T* C = Cast<T>(O);
			if (IsValid(C) && C->IsRegistered() && C->GetWorld() == W) Out.Add(C);
		}
	}

	/** one pass: each fix applied or put back round her */
	void RDL29iPass(ARDDungeonGenerator* G, const FVector& Her)
	{
		FRDL29iState& St = GRDL29i;
		UWorld* W = G ? G->GetWorld() : nullptr;
		if (!W) return;
		const double T0 = FPlatformTime::Seconds();
		const bool bWas = St.bActive;
		St.bActive = RDL29iWant(G, Her, CVarRDVolcano29.GetValueOnGameThread(), St.Why, St.Biome);
		if (bWas != St.bActive) UE_LOG(LogRDList29i, Log, TEXT("RDVOLCANO29 %s (%s; the biome %s)"), St.bActive ? TEXT("on") : TEXT("off"), *St.Why, *St.Biome);
		const APawn* HerPawn = UGameplayStatics::GetPlayerPawn(W, 0);

		// ---- the effects
		if (!(St.bActive && CVarRDVolcano29Fx.GetValueOnGameThread() != 0)) RDL29iRestoreFx(St);
		else
		{
			const double FxCm = FMath::Max(1.f, CVarRDVolcano29FxM.GetValueOnGameThread()) * 100.0;
			TArray<UNiagaraComponent*> Ncs; RDL29iCollect(W, Ncs);
			for (UNiagaraComponent* Nc : Ncs)
			{
				if (HerPawn && Nc->GetOwner() == HerPawn) continue;
				// (PR #302's review: the generator's own pools (the lava's, the ash's and the burning houses' fires: the look, with switches
				// of their own) are left alone, and only a looping effect already showing is paused: a one-shot or pooled one paused never
				// finishes, and one paused before its first particles stays unseen)
				if (Nc->GetOwner() == G) continue;
				const TWeakObjectPtr<UNiagaraComponent> Key(Nc);
				if (!St.Paused.Contains(Key) && (Nc->PoolingMethod != ENCPoolMethod::None || !Nc->GetAsset() || !Nc->GetAsset()->IsLooping() || RDNiagaraParticles(Nc) <= 0)) continue;
				const double Reach = FxCm * FMath::Max(1.0, Nc->GetComponentTransform().GetMaximumAxisScale());
				const double D = FVector::Dist(Nc->GetComponentLocation(), Her);
				if (St.Paused.Contains(Key)) { if (D < Reach) { Nc->SetPaused(false); St.Paused.Remove(Key); } }
				else if (D > Reach * 1.1 && Nc->IsActive() && !Nc->IsPaused()) { Nc->SetPaused(true); St.Paused.Add(Key); }
			}
			for (auto It = St.Paused.CreateIterator(); It; ++It) if (!It->IsValid()) It.RemoveCurrent();
		}

		// ---- the skeletal meshes' poses
		if (!(St.bActive && CVarRDVolcano29Anim.GetValueOnGameThread() != 0)) RDL29iRestoreAnim(St);
		else
		{
			const double AnCm = FMath::Max(1.f, CVarRDVolcano29AnimM.GetValueOnGameThread()) * 100.0;
			TArray<USkeletalMeshComponent*> Sks; RDL29iCollect(W, Sks);
			for (USkeletalMeshComponent* Sk : Sks)
			{
				if (Sk->IsA<URDNpcMesh25>() || (HerPawn && Sk->GetOwner() == HerPawn)) continue;
				const TWeakObjectPtr<USkeletalMeshComponent> Key(Sk);
				const double D = FVector::Dist(Sk->GetComponentLocation(), Her);
				if (const uint8* Was = St.Anim.Find(Key))
				{
					if (D < AnCm)
					{
						if (Sk->VisibilityBasedAnimTickOption == RDL29iDrawnOnly) Sk->VisibilityBasedAnimTickOption = (EVisibilityBasedAnimTickOption)*Was;
						St.Anim.Remove(Key);
					}
				}
				else if (D > AnCm * 1.1 && (Sk->VisibilityBasedAnimTickOption == EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones
					|| Sk->VisibilityBasedAnimTickOption == EVisibilityBasedAnimTickOption::AlwaysTickPose))
				{
					St.Anim.Add(Key, (uint8)Sk->VisibilityBasedAnimTickOption);
					Sk->VisibilityBasedAnimTickOption = RDL29iDrawnOnly;
				}
			}
			for (auto It = St.Anim.CreateIterator(); It; ++It) if (!It->Key.IsValid()) It.RemoveCurrent();
		}

		// ---- the wilds' lights' shadows
		if (!(St.bActive && CVarRDVolcano29Shadow.GetValueOnGameThread() != 0)) RDL29iRestoreShadow(St);
		else
		{
			const double ShCm = FMath::Max(1.f, CVarRDVolcano29ShadowM.GetValueOnGameThread()) * 100.0;
			TArray<ULocalLightComponent*> Lcs; RDL29iCollect(W, Lcs);
			for (ULocalLightComponent* Lc : Lcs)
			{
				const AActor* Ow = Lc->GetOwner();
				if (!Ow || (Ow != G && !Ow->IsA<ARDWildChunk>())) continue;
				const TWeakObjectPtr<ULocalLightComponent> Key(Lc);
				const double D = FVector::Dist(Lc->GetComponentLocation(), Her);
				if (St.Shadowless.Contains(Key)) { if (D < ShCm) { if (!Lc->CastShadows) Lc->SetCastShadows(true); St.Shadowless.Remove(Key); } }
				else if (D > ShCm * 1.1 && Lc->CastShadows) { Lc->SetCastShadows(false); St.Shadowless.Add(Key); }
			}
			for (auto It = St.Shadowless.CreateIterator(); It; ++It) if (!It->IsValid()) It.RemoveCurrent();
		}
		++St.Passes;
		St.PassMs = (FPlatformTime::Seconds() - T0) * 1000.0;
		St.PassMsMax = FMath::Max(St.PassMsMax, St.PassMs);
	}

	void RDL29iTick(ARDDungeonGenerator* G, const FVector2D& HerM, bool bNow)
	{
		FRDL29iState& St = GRDL29i;
		if (St.Gen.Get() != G)
		{
			RDL29iRestoreAll(St);
			St = FRDL29iState();
			St.Gen = G;
		}
		const double Now = FPlatformTime::Seconds();
		if (!bNow && Now < St.Next) return;
		St.Next = Now + FMath::Max(0.05f, CVarRDVolcano29Every.GetValueOnGameThread());
		const APawn* P = G ? UGameplayStatics::GetPlayerPawn(G, 0) : nullptr;
		RDL29iPass(G, P ? P->GetActorLocation() : FVector(HerM.X * 100.0, HerM.Y * 100.0, 0.0));
	}

	FString RDL29iStateLine()
	{
		const FRDL29iState& St = GRDL29i;
		return FString::Printf(TEXT("state29|%d|%d|%s|%s|%d|%d|%d|%.2f|%.2f|%d"), CVarRDVolcano29.GetValueOnGameThread(), St.bActive ? 1 : 0,
			*St.Why.Replace(TEXT("|"), TEXT("/")), *St.Biome.Replace(TEXT("|"), TEXT("/")), St.Paused.Num(), St.Anim.Num(), St.Shadowless.Num(),
			St.PassMs, St.PassMsMax, St.Passes);
	}

	/** the most of a tally, "<name>:<a>/<b>/<c>" by its first number, at most N */
	FString RDL29iTop(const TMap<FString, FIntVector>& By, int32 N)
	{
		TArray<TPair<FString, FIntVector>> Rows;
		for (const TPair<FString, FIntVector>& Kv : By) Rows.Add(Kv);
		Rows.Sort([](const TPair<FString, FIntVector>& A, const TPair<FString, FIntVector>& B) { return A.Value.X > B.Value.X; });
		FString Out;
		for (int32 I = 0; I < Rows.Num() && I < N; ++I)
		{
			if (!Out.IsEmpty()) Out += TEXT(",");
			Out += FString::Printf(TEXT("%s:%d/%d/%d"), *Rows[I].Key.Replace(TEXT("|"), TEXT("/")).Replace(TEXT(","), TEXT(";")), Rows[I].Value.X, Rows[I].Value.Y, Rows[I].Value.Z);
		}
		return Out.IsEmpty() ? FString(TEXT("-")) : Out;
	}

	FString RDL29iCensus(ARDDungeonGenerator* G)
	{
		UWorld* W = G ? G->GetWorld() : nullptr;
		if (!W) return TEXT("volcano29|none=1");
		const APawn* HerPawn = UGameplayStatics::GetPlayerPawn(W, 0);
		const FVector Her = HerPawn ? HerPawn->GetActorLocation() : FVector::ZeroVector;
		const FRDL29iState& St = GRDL29i;
		FString Why, Biome;
		const bool bWant = RDL29iWant(G, Her, CVarRDVolcano29.GetValueOnGameThread(), Why, Biome);
		const double AnCm = CVarRDVolcano29AnimM.GetValueOnGameThread() * 100.0;
		const double FxCm = CVarRDVolcano29FxM.GetValueOnGameThread() * 100.0;
		const double ShCm = CVarRDVolcano29ShadowM.GetValueOnGameThread() * 100.0;
		FString Out = TEXT("volcano29");
		Out += FString::Printf(TEXT("|mode=%d|want=%d|active=%d|why=%s|biome=%s"), CVarRDVolcano29.GetValueOnGameThread(), bWant ? 1 : 0, St.bActive ? 1 : 0,
			*Why.Replace(TEXT("|"), TEXT("/")), *Biome.Replace(TEXT("|"), TEXT("/")));
		Out += FString::Printf(TEXT("|fx_paused=%d|anim_changed=%d|shadow_off=%d|pass_ms=%.2f|pass_ms_max=%.2f|passes=%d"), St.Paused.Num(), St.Anim.Num(), St.Shadowless.Num(),
			St.PassMs, St.PassMsMax, St.Passes);

		// ---- the skeletal meshes: (total, ticking, drawn in the last half second) by their owner's class
		{
			TArray<USkeletalMeshComponent*> Sks; RDL29iCollect(W, Sks);
			int32 Tick = 0, Seen = 0, Always = 0, AlwaysUnseen = 0, Far = 0, Follow = 0, Budget = 0;
			TMap<FString, FIntVector> By;
			for (USkeletalMeshComponent* Sk : Sks)
			{
				const bool bTick = Sk->IsComponentTickEnabled();
				const bool bSeen = Sk->WasRecentlyRendered(0.5f);
				const bool bAlways = Sk->VisibilityBasedAnimTickOption == EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones || Sk->VisibilityBasedAnimTickOption == EVisibilityBasedAnimTickOption::AlwaysTickPose;
				Tick += bTick ? 1 : 0; Seen += bSeen ? 1 : 0; Always += bAlways && bTick ? 1 : 0; AlwaysUnseen += bAlways && bTick && !bSeen ? 1 : 0;
				Far += FVector::Dist(Sk->GetComponentLocation(), Her) > AnCm ? 1 : 0;
				Follow += Sk->LeaderPoseComponent.IsValid() ? 1 : 0;
				Budget += Sk->IsA<URDNpcMesh25>() ? 1 : 0;
				FIntVector& V = By.FindOrAdd(Sk->GetOwner() ? Sk->GetOwner()->GetClass()->GetName() : FString(TEXT("none")));
				V.X += 1; V.Y += bTick ? 1 : 0; V.Z += bSeen ? 1 : 0;
			}
			Out += FString::Printf(TEXT("|skel=%d|skel_tick=%d|skel_seen=%d|skel_always=%d|skel_always_unseen=%d|skel_far=%d|skel_follow=%d|skel_budget=%d|skel_by=%s"),
				Sks.Num(), Tick, Seen, Always, AlwaysUnseen, Far, Follow, Budget, *RDL29iTop(By, 8));
		}

		// ---- the effects: (components, active, particles) by their system
		{
			TArray<UNiagaraComponent*> Ncs; RDL29iCollect(W, Ncs);
			int32 Active = 0, Vis = 0, Paused = 0, Far = 0, FarActive = 0, Seen = 0;
			int64 Parts = 0;
			TMap<FString, FIntVector> By;
			for (UNiagaraComponent* Nc : Ncs)
			{
				const bool bAct = Nc->IsActive();
				const int32 Np = RDNiagaraParticles(Nc);
				const bool bFar = FVector::Dist(Nc->GetComponentLocation(), Her) > FxCm * FMath::Max(1.0, Nc->GetComponentTransform().GetMaximumAxisScale());
				Active += bAct ? 1 : 0; Vis += Nc->IsVisible() ? 1 : 0; Paused += Nc->IsPaused() ? 1 : 0; Far += bFar ? 1 : 0;
				FarActive += bFar && bAct && !Nc->IsPaused() ? 1 : 0; Seen += Nc->WasRecentlyRendered(0.5f) ? 1 : 0; Parts += Np;
				FIntVector& V = By.FindOrAdd(Nc->GetAsset() ? Nc->GetAsset()->GetName() : FString(TEXT("none")));
				V.X += 1; V.Y += bAct ? 1 : 0; V.Z += Np;
			}
			Out += FString::Printf(TEXT("|nia=%d|nia_active=%d|nia_vis=%d|nia_seen=%d|nia_paused=%d|nia_far=%d|nia_far_running=%d|nia_parts=%lld|nia_by=%s"),
				Ncs.Num(), Active, Vis, Seen, Paused, Far, FarActive, (long long)Parts, *RDL29iTop(By, 8));
		}

		// ---- the lights
		{
			TArray<ULocalLightComponent*> Lcs; RDL29iCollect(W, Lcs);
			int32 Vis = 0, Shadow = 0, ShadowFar = 0, Wild = 0;
			for (ULocalLightComponent* Lc : Lcs)
			{
				const bool bOn = Lc->IsVisible() && Lc->Intensity > 0.f;
				Vis += bOn ? 1 : 0;
				Shadow += bOn && Lc->CastShadows ? 1 : 0;
				ShadowFar += bOn && Lc->CastShadows && FVector::Dist(Lc->GetComponentLocation(), Her) > ShCm ? 1 : 0;
				const AActor* Ow = Lc->GetOwner();
				Wild += Ow && (Ow == G || Ow->IsA<ARDWildChunk>()) ? 1 : 0;
			}
			Out += FString::Printf(TEXT("|lights=%d|lights_on=%d|lights_shadow=%d|lights_shadow_far=%d|lights_wild=%d"), Lcs.Num(), Vis, Shadow, ShadowFar, Wild);
		}

		// ---- the instances and the procedural meshes
		{
			TArray<UInstancedStaticMeshComponent*> Ims; RDL29iCollect(W, Ims);
			int64 Inst = 0, NoCull = 0, ShadowInst = 0;
			int32 Shown = 0;
			for (UInstancedStaticMeshComponent* Im : Ims)
			{
				if (!Im->IsVisible()) continue;
				++Shown;
				const int32 N = Im->GetInstanceCount();
				Inst += N; NoCull += Im->InstanceEndCullDistance <= 0 ? N : 0; ShadowInst += Im->CastShadow ? N : 0;
			}
			TArray<UProceduralMeshComponent*> Pms; RDL29iCollect(W, Pms);
			int32 PmShown = 0;
			int64 Tris = 0;
			for (UProceduralMeshComponent* Pm : Pms)
			{
				if (!Pm->IsVisible()) continue;
				++PmShown;
				for (int32 Si = 0; Si < Pm->GetNumSections(); ++Si) if (const FProcMeshSection* Sec = Pm->GetProcMeshSection(Si)) Tris += Sec->ProcIndexBuffer.Num() / 3;
			}
			Out += FString::Printf(TEXT("|ism=%d|ism_shown=%d|ism_inst=%lld|ism_nocull=%lld|ism_shadow_inst=%lld|pmc=%d|pmc_shown=%d|pmc_tris=%lld"),
				Ims.Num(), Shown, (long long)Inst, (long long)NoCull, (long long)ShadowInst, Pms.Num(), PmShown, (long long)Tris);
		}

		// ---- the actors ticking, the chunks, the threads
		{
			int32 Actors = 0, Ticking = 0, Monsters = 0;
			for (TActorIterator<AActor> It(W); It; ++It)
			{
				++Actors;
				Ticking += It->IsActorTickEnabled() ? 1 : 0;
				Monsters += It->GetClass()->GetName().Contains(TEXT("Monster")) ? 1 : 0;
			}
			const float Gt = (float)FPlatformTime::ToMilliseconds(GGameThreadTime);
			const float Rt = (float)FPlatformTime::ToMilliseconds(GRenderThreadTime);
			const float Gpu = (float)FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles(0));
			Out += FString::Printf(TEXT("|actors=%d|actors_tick=%d|monsters=%d|chunks=%d|lod16=%s|game_ms=%.2f|render_ms=%.2f|gpu_ms=%.2f"), Actors, Ticking, Monsters,
				G->WildChunks.Num(), *G->GetWildLod16().Replace(TEXT("|"), TEXT("/")), Gt, Rt, Gpu);
		}
		return Out;
	}
}

void ARDDungeonGenerator::TickWildVolcano29(float Dt, const FVector2D& Her)
{
	RDL29iTick(this, Her, false);
}

FString ARDDungeonGenerator::ApplyVolcano29Now()
{
	const APawn* P29 = UGameplayStatics::GetPlayerPawn(this, 0);
	const FVector A29 = P29 ? P29->GetActorLocation() : FVector::ZeroVector;
	RDL29iTick(this, FVector2D(A29.X / 100.0, A29.Y / 100.0), true);
	return RDL29iStateLine();
}

FString ARDDungeonGenerator::GetVolcano29Census()
{
	return RDL29iCensus(this);
}

static FDelayedAutoRegisterHelper GRDL29iRegister(EDelayedRegisterRunPhase::EndOfEngineInit, []()
{
	// (a level closed: what the fixes changed is gone with it; nothing is held for the next)
	FWorldDelegates::OnWorldCleanup.AddLambda([](UWorld* W, bool, bool)
	{
		FRDL29iState& St = GRDL29i;
		const ARDDungeonGenerator* G = St.Gen.Get();
		if (G && G->GetWorld() != W) return;
		St = FRDL29iState();
	});
});
