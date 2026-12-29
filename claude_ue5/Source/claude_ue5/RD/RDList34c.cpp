// The list of 2026-12-28, PR 5: "in heaven, after pressing escape and waiting a few minutes, the performance drops to below 20fps, when going back to the game", and the frame rate of
// the first minutes in a city. What is there to measure it, and what cures it (each cure behind a switch of its own, 0 the game before):
//   -RDPauseTest=<file>[;<seconds in the menu>[;<command>|<command>...]]   the game, once she has stood in a city 45 s: 30 s measured, the Escape menu opened and left open (240 s by default), shut again, 60 s
//   measured; then each command given and 15 s measured after it. Every 5 s of real time a line: "p|<part>|<s>|<fps>|<game ms>|<draw ms>|<rhi ms>|<gpu ms>|<streamed textures MB>|<graphics memory to use MB>|<texture pool
//   MB>|<textures wanted over it MB>|<screen share>|<effects active>|<particles alive>|<components>|<the card's share for the game MB>|<used MB>|<outside the card MB>|<taken off the pool MB>"; the effects with the most particles named once a part ("fx|<part>|<name>|<components>|<particles>").
#include "RD/RDDungeonGenerator.h"
#include "RD/RDCombat.h"
#include "RD/RDVram34.h"
#include "ContentStreaming.h"
#include "DynamicRHI.h"
#include "DynamicResolutionState.h"
#include "Engine/Engine.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "NiagaraSystemInstance.h"
#include "NiagaraSystemInstanceController.h"
#include "NiagaraEmitterInstance.h"
#include "RHI.h"
#include "RHIStats.h"
#include "RenderTimer.h"
#include "UObject/UObjectIterator.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList34c, Log, All);

void ARDDungeonGenerator::TickPause34()
{
	static bool bRead = false; static FString File; static float InMenu = 240.f; static TArray<FString> Cmds; static double T0 = 0.0, Part0 = 0.0, Line0 = 0.0; static int32 Part = -1, Frames = 0; static double Sum[4] = {}; static bool bFxSaid = false;
	if (!bRead)
	{
		bRead = true; FString A; TArray<FString> Q;
		if (FParse::Value(FCommandLine::Get(), TEXT("RDPauseTest="), A, false)) { A.ParseIntoArray(Q, TEXT(";")); if (Q.Num() > 0) File = Q[0]; if (Q.Num() > 1) InMenu = FCString::Atof(*Q[1]); if (Q.Num() > 2) Q[2].ParseIntoArray(Cmds, TEXT("|")); }
	}
	if (File.IsEmpty() || !bTown || IsCoverUp16()) return;
	const double Now = FPlatformTime::Seconds(); if (T0 <= 0.0) { T0 = Now; return; }
	auto Say = [](const FString& S) { FFileHelper::SaveStringToFile(S + TEXT("\n"), *File, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append); };
	auto Go = [&](int32 P, const FString& What) { Part = P; Part0 = Line0 = Now; Frames = 0; FMemory::Memzero(Sum); bFxSaid = false; Say(FString::Printf(TEXT("part|%d|%.0f|%s|%s"), P, Now - T0, *What, *TownName)); };
	// ---- the parts: 0 before, 1 in the menu, 2 after it, 3.. a command each
	if (Part < 0) { if (Now - T0 > 45.0) Go(0, TEXT("before")); return; }
	const double In = Now - Part0;
	if (Part == 0 && In > 30.0) { SetMenuOpen(true); Go(1, TEXT("menu")); return; }
	if (Part == 1 && In > InMenu) { SetMenuOpen(false); Go(2, TEXT("after")); return; }
	if ((Part == 2 && In > 60.0) || (Part > 2 && In > 15.0))
	{
		const int32 K = Part - 2; if (K >= Cmds.Num()) { Say(TEXT("done")); File.Reset(); return; }
		if (GEngine) GEngine->Exec(GetWorld(), *Cmds[K]); Go(Part + 1, Cmds[K]); return;
	}
	++Frames; Sum[0] += FPlatformTime::ToMilliseconds(GGameThreadTime); Sum[1] += FPlatformTime::ToMilliseconds(GRenderThreadTime); Sum[2] += FPlatformTime::ToMilliseconds(GRHIThreadTime); Sum[3] += FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles(0));
	if (Now - Line0 < 5.0) return;
	const double Fr = FMath::Max(1, Frames); FTextureMemoryStats Ts; RHIGetTextureMemoryStats(Ts); float Share = -1.f; FRDVram34 Vm; RDReadVram34(Vm);
	if (GEngine) { FDynamicResolutionStateInfos I; GEngine->GetDynamicResolutionCurrentStateInfos(I); Share = I.ResolutionFractionApproximations[GDynamicPrimaryResolutionFraction]; }
	int32 Act = 0, All = 0; int64 Alive = 0; TMap<FString, TPair<int32, int64>> By;
	for (TObjectIterator<UNiagaraComponent> It; It; ++It)
	{
		UNiagaraComponent* C = *It; if (!C || C->GetWorld() != GetWorld() || !C->GetAsset()) continue; ++All; if (!C->IsActive()) continue; ++Act; int64 N = 0;
		if (FNiagaraSystemInstanceControllerPtr Sc = C->GetSystemInstanceController()) if (FNiagaraSystemInstance* Si = Sc->GetSystemInstance_Unsafe()) { Si->WaitForConcurrentTickDoNotFinalize(); for (const FNiagaraEmitterInstanceRef& E : Si->GetEmitters()) N += E->GetNumParticles(); }
		Alive += N; TPair<int32, int64>& B = By.FindOrAdd(C->GetAsset()->GetName()); ++B.Key; B.Value += N;
	}
	Say(FString::Printf(TEXT("p|%d|%.0f|%.1f|%.1f|%.1f|%.1f|%.1f|%.0f|%.0f|%.0f|%.0f|%.3f|%d|%lld|%d|%.0f|%.0f|%.0f|%d"), Part, Now - T0, Frames / (Now - Line0), Sum[0] / Fr, Sum[1] / Fr, Sum[2] / Fr, Sum[3] / Fr, Ts.StreamingMemorySize / 1048576.0, Ts.TotalGraphicsMemory / 1048576.0,
		Ts.TexturePoolSize / 1048576.0, IStreamingManager::HasShutdown() ? 0.0 : IStreamingManager::Get().GetTextureStreamingManager().GetMemoryOverBudget() / 1048576.0, Share, Act, Alive, All, Vm.BudgetMB, Vm.UsedMB, Vm.OutsideMB, RDVramCut34()));
	if (!bFxSaid) { bFxSaid = true; By.ValueSort([](const TPair<int32, int64>& X, const TPair<int32, int64>& Y) { return X.Value > Y.Value || (X.Value == Y.Value && X.Key > Y.Key); }); int32 K = 0; for (const TPair<FString, TPair<int32, int64>>& B : By) { if (++K > 14) break; Say(FString::Printf(TEXT("fx|%d|%s|%d|%lld"), Part, *B.Key, B.Value.Key, B.Value.Value)); } }
	Line0 = Now; Frames = 0; FMemory::Memzero(Sum);
}
