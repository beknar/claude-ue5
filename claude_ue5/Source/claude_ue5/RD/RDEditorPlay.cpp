// Play in the editor in a window of its own: see RDEditorPlay.h.
#include "RD/RDEditorPlay.h"
#if WITH_EDITOR
#include "Editor.h"
#include "Editor/EditorEngine.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "LevelEditorViewport.h"
#include "ShaderCompiler.h"
#endif
#include "NiagaraSystem.h"
#include "UObject/UObjectIterator.h"
#include "AssetCompilingManager.h"

bool URDEditorPlay::PlayInNewWindow(int32 W, int32 H)
{
#if WITH_EDITOR
	if (!GEditor || GEditor->PlayWorld || GEditor->IsPlaySessionRequestQueued()) return false;
	ULevelEditorPlaySettings* PS = DuplicateObject<ULevelEditorPlaySettings>(GetDefault<ULevelEditorPlaySettings>(), GetTransientPackage());
	PS->NewWindowWidth = FMath::Clamp(W, 320, 3840); PS->NewWindowHeight = FMath::Clamp(H, 240, 2160);
	PS->CenterNewWindow = true;
	FRequestPlaySessionParams P;
	P.WorldType = EPlaySessionWorldType::PlayInEditor;
	P.EditorPlaySettings = PS;
	// (no DestinationSlateViewport: the session opens a window of its own at the settings' size)
	GEditor->RequestPlaySession(P);
	return true;
#else
	return false;
#endif
}

int32 URDEditorPlay::SetLevelViewportsRealtime(bool bOn)
{
	int32 N = 0;
#if WITH_EDITOR
	if (!GEditor) return 0;
	for (FLevelEditorViewportClient* C : GEditor->GetLevelViewportClients())
		if (C) { C->SetRealtime(bOn); ++N; }
#endif
	return N;
}

int32 URDEditorPlay::CompileNiagaraSystems(const TArray<UNiagaraSystem*>& Systems, bool bForce)
{
	int32 N = 0;
#if WITH_EDITOR
	for (UNiagaraSystem* S : Systems) if (S && S->RequestCompile(bForce)) ++N;
	for (UNiagaraSystem* S : Systems) if (S) S->WaitForCompilationComplete(true, false);
#endif
	return N;
}

int32 URDEditorPlay::NiagaraCompilesPending()
{
	int32 N = 0;
#if WITH_EDITOR
	// (a system asked to compile at play's start that no component uses is never polled, and stayed "pending" for good (15 of them held the
	// drivers' wait to its 6 minutes): polled here, without waiting, so its finished compile is taken in)
	for (TObjectIterator<UNiagaraSystem> It; It; ++It)
		if (!It->HasAnyFlags(RF_ClassDefaultObject) && It->HasOutstandingCompilationRequests(false) && !It->PollForCompilationComplete(true)) ++N;
#endif
	return N;
}

int32 URDEditorPlay::AssetCompilesLeft()
{
	return FAssetCompilingManager::Get().GetNumRemainingAssets();
}

int32 URDEditorPlay::FinishAssetCompiles()
{
	const int32 Left = FAssetCompilingManager::Get().GetNumRemainingAssets();
#if WITH_EDITOR
	if (GShaderCompilingManager) GShaderCompilingManager->FinishAllCompilation();
#endif
	FAssetCompilingManager::Get().FinishAllCompilation();
	return Left;
}
