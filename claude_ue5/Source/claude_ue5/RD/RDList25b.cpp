// The user's list of 2026-12-07 (docs/improvements25.txt; the plan docs/improvements25_plan.md), PR 2: the NPC bodies' animation and mesh
// settings (see RDList25b.h). Every rule is a switch, so it can be measured with and without in one session:
//   - the budget (rd.AnimBudget25 -> a.Budget.Enabled): the bodies are USkeletalMeshComponentBudgeted, registered with the world's allocator
//     as they begin play; four times a second each driven body is given its significance from its distance to the camera: under
//     rd.AnimNear25 m (15, the crowd's near band) never skipped, beyond it 1 - d / rd.AnimFar25 (80 m); the square's performers never skipped
//     (their clip times place the juggler's balls and the tests read them). The crowd's own bands stay: its far band turns the body's tick off
//     (the allocator keeps that: a budgeted body's SetComponentTickEnabled goes through it), and its middle band's tick interval is 0 while
//     the budget drives the body (an interval under the allocator loses the time of the frames it was queued for and did not run: the
//     allocator resets its accumulated time when it queues a tick). A switch of the budget applies the crowd's bands again.
//   - URO (rd.URO25): where the budget does not drive a body (rd.AnimBudget25 0; with it on the engine turns URO off for a registered body),
//     the update-rate tracker's distance factors from rd.URODist25 (full rate within it, every second frame to twice it, every fourth to four
//     times it, beyond every fifth), interpolated; the performers get URO only with it (list 24 kept theirs off). One tracker serves an
//     actor's every skinned component (FAnimUpdateRateManager), so for the crowd (one actor, all its members) URO follows the nearest
//     member and does nothing: the budget is the crowd's per-member rate. The distance factor URO reads is the camera's distance on the
//     thresholds' scale, every frame (rd.UROOwn25): the renderer writes its own only in a frame whose main view draws the body and holds it
//     otherwise (R25b: a townsperson 14 m off kept rate 4 through a whole probe).
//   - fixed bounds (rd.FixedBounds25): a body's bounds the box 970 bounds measured over the clip it plays (else over all its clips), its
//     parts' the body's, instead of its physics bodies' boxes every frame; a body with no measured box keeps the engine's.
//   - shadows by distance (rd.NpcShadow25): townsfolk and workers past it cast no shadow; the crowd keeps its nearest-10 rule (RDCrowd24.cpp).
//     Contact shadows (rd.Contact25): the town's sun given a contact shadow length (rd.ContactLen25) where it has none, so the people near,
//     which cast shadows, cast contact shadows (a primitive that casts no shadow casts none: the far ones have neither).
//   - the probe (tests): each body's clip time read every frame it was drawn: the frames and those its clip moved on (the update rate
//     measured on the thing itself, not the allocator's or URO's numbers).
#include "RD/RDList25b.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDCrowd24.h"
#include "RD/RDTown.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/AnimationAsset.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/AnimationPoseData.h"
#include "Animation/AnimCurveTypes.h"
#include "Animation/AttributesRuntime.h"
#include "Animation/Skeleton.h"
#include "BoneContainer.h"
#include "BonePose.h"
#include "Misc/MemStack.h"
#include "Components/DirectionalLightComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Engine.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Scalability.h"
#include "IAnimationBudgetAllocator.h"
#include "RD/RDList26d.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList25b, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDAnimBudget25(TEXT("rd.AnimBudget25"), 1, TEXT("The NPC bodies' animation under the budget allocator (1: a.Budget.Enabled 1, the nearest never skipped), or not (0: URO as before)"));
	TAutoConsoleVariable<float> CVarRDAnimNear25(TEXT("rd.AnimNear25"), 15.f, TEXT("Metres from the camera within which an NPC body is never skipped by the budget"));
	TAutoConsoleVariable<float> CVarRDAnimFar25(TEXT("rd.AnimFar25"), 80.f, TEXT("Metres from the camera at which an NPC body's budget significance reaches its least"));
	TAutoConsoleVariable<int32> CVarRDURO25(TEXT("rd.URO25"), 1, TEXT("Update-rate optimisation's distance factors from rd.URODist25 and interpolated skipped frames for the NPC bodies the budget does not drive (1), or the engine's own (0)"));
	TAutoConsoleVariable<float> CVarRDURODist25(TEXT("rd.URODist25"), 15.f, TEXT("Metres within which URO updates an NPC body every frame (twice it: every second frame; four times: every fourth)"));
	TAutoConsoleVariable<int32> CVarRDUROOwn25(TEXT("rd.UROOwn25"), 1, TEXT("URO's distance factor for the NPC bodies from the camera's distance each frame (1), or the renderer's screen size, held from the last frame its main view drew the body (0)"));
	TAutoConsoleVariable<int32> CVarRDFixedBounds25(TEXT("rd.FixedBounds25"), 1, TEXT("An NPC body's bounds the box 970 bounds measured over its clip (1), or the engine's from its physics bodies (0)"));
	TAutoConsoleVariable<float> CVarRDFixedPad25(TEXT("rd.FixedPad25"), 5.f, TEXT("Centimetres added round each measured box (its lowest level of detail was measured)"));
	TAutoConsoleVariable<float> CVarRDNpcShadow25(TEXT("rd.NpcShadow25"), 25.f, TEXT("Metres from the camera past which townsfolk and workers cast no shadow (0: always cast)"));
	// (2026-12-23: every skinned body and part near or far had its ray tracing structure built again each frame (RayTracingDynamicGeometry), at a
	// full square the largest single thing its people cost)
	TAutoConsoleVariable<float> CVarRDNpcRT31(TEXT("rd.NpcRT31"), 12.f, TEXT("Metres from the camera past which an NPC body and its parts are left out of the ray tracing scene (Lumen's bounce and reflections and MegaLights' shadows do not see it); 0: never left out, as before"));
	TAutoConsoleVariable<int32> CVarRDContact25(TEXT("rd.Contact25"), 1, TEXT("The town's sun casts contact shadows (rd.ContactLen25) where it had none (1), or as it was (0)"));
	TAutoConsoleVariable<float> CVarRDContactLen25(TEXT("rd.ContactLen25"), 0.03f, TEXT("The contact shadow length given to the town's sun (screen share)"));

	/** a body listed: its kind, what was last pushed to the allocator, its shadow state, the probe's counts */
	struct FRDL25bEntry
	{
		TWeakObjectPtr<URDNpcMesh25> C;
		ERDNpc25 Kind = ERDNpc25::Folk;
		float Sig = -1.f; bool bNever = false; bool bInterp26 = false;
		int8 Shadow = -1;          // (-1 not set yet, 0 off, 1 on)
		double LastT = -1.0; int32 Frames = 0, Updates = 0;
	};
	TArray<FRDL25bEntry> GRDL25bNpcs;

	/** the measured boxes: (mesh, clip) -> box; (mesh, none) the box over every clip */
	TMap<TPair<FObjectKey, FObjectKey>, FBox> GRDL25bBoxes;
	TWeakObjectPtr<const ARDDungeonGenerator> GRDL25bBoxesGen;
	int32 GRDL25bBoxesN = -1;
	float GRDL25bBoxesPad = -1.f;

	float GRDL25bClock = 0.f;
	int32 GRDL25bPasses = 0;
	int32 GRDL25bBudgetWas = -1;
	bool GRDL25bProbe = false;
	int32 GRDL25bProbeFrames = 0;
	/** boxes grown in play (a drawn body's head, hands or feet found outside its measured box) and the bones looked at */
	int32 GRDL25bGrown = 0;
	/** rd.NpcRT31: the bodies in the ray tracing scene and left out of it, at the last pass */
	int32 GRDL25bRtIn = 0, GRDL25bRtOut = 0;
	const FName RDL25bCheckBones[5] = { FName(TEXT("head")), FName(TEXT("hand_l")), FName(TEXT("hand_r")), FName(TEXT("foot_l")), FName(TEXT("foot_r")) };
	/** the sun given a contact length (and what it had) */
	TWeakObjectPtr<UDirectionalLightComponent> GRDL25bSun;
	float GRDL25bSunWas = 0.f;

	int32 RDL25bCVarInt(const TCHAR* Name, int32 Def = -1)
	{
		const IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(Name);
		return V ? V->GetInt() : Def;
	}
	float RDL25bCVarFloat(const TCHAR* Name, float Def = -1.f)
	{
		const IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(Name);
		return V ? V->GetFloat() : Def;
	}

	/** the URO thresholds for a body of about 1 m radius at rd.URODist25 and twice and four times it, at a 90-degree view on a 16:9 screen
	 *  (the screen multiple 0.89). URO compares them with the component's MaxDistanceFactor, which is the screen radius SQUARED
	 *  (FSkeletalMeshObject::UpdateMinDesiredLODLevel: ScreenRadiusSquared), not the screen size: (0.89 * 100 cm / d)^2. t25a's thresholds
	 *  were screen sizes (2 * 0.89 * 100 / d: 0.119 at 15 m against 0.0035 measured there), and the near townsfolk updated every 3rd or 4th
	 *  frame. */
	TArray<float> RDL25bUroThresholds()
	{
		const float D = FMath::Max(CVarRDURODist25.GetValueOnGameThread(), 1.f) * 100.f;
		const float K = 0.889f * 100.f;
		auto Sq = [&](float Dist) { return FMath::Square(K / Dist); };
		return { Sq(D), Sq(2.f * D), Sq(4.f * D) };
	}
	/** rd.UROOwn25: the factor of a body Dist cm from the camera, on the thresholds' own scale (so they are rd.URODist25 and twice and four
	 *  times it, exactly) */
	float RDL25bOwnFactor(float Dist) { return FMath::Square(0.889f * 100.f / FMath::Max(Dist, 1.f)); }
	const TArray<float>& RDL25bUroDefault()
	{
		static const TArray<float> T = { 0.24f, 0.12f };          // (FAnimUpdateRateParameters' own)
		return T;
	}

	void RDL25bBuildBoxes(const ARDDungeonGenerator* G)
	{
		const float Pad = FMath::Max(CVarRDFixedPad25.GetValueOnGameThread(), 0.f);
		if (GRDL25bBoxesGen.Get() == G && GRDL25bBoxesN == G->NpcBounds25.Num() && GRDL25bBoxesPad == Pad) return;
		GRDL25bBoxes.Reset();
		GRDL25bBoxesGen = G; GRDL25bBoxesN = G->NpcBounds25.Num(); GRDL25bBoxesPad = Pad;
		for (const FRDNpcBounds25& B : G->NpcBounds25)
		{
			if (!B.Mesh || B.Samples <= 0 || !(B.Max.X > B.Min.X && B.Max.Y > B.Min.Y && B.Max.Z > B.Min.Z)) continue;
			GRDL25bBoxes.Add(TPair<FObjectKey, FObjectKey>(FObjectKey(B.Mesh), FObjectKey(B.Clip)), FBox(B.Min, B.Max).ExpandBy(Pad));
		}
		UE_LOG(LogRDList25b, Log, TEXT("RDANIM25 %d measured boxes (970 bounds) of %d entries, padded %.0f cm"), GRDL25bBoxes.Num(), G->NpcBounds25.Num(), Pad);
	}

	const FBox* RDL25bBoxFor(const USkeletalMesh* Mesh, const UAnimationAsset* Clip)
	{
		if (!Mesh) return nullptr;
		if (Clip) if (const FBox* B = GRDL25bBoxes.Find(TPair<FObjectKey, FObjectKey>(FObjectKey(Mesh), FObjectKey(Clip)))) return B;
		return GRDL25bBoxes.Find(TPair<FObjectKey, FObjectKey>(FObjectKey(Mesh), FObjectKey(nullptr)));
	}

	/** a body's parts (the skinned components on its pose) */
	void RDL25bParts(const USkeletalMeshComponent* C, TArray<USkeletalMeshComponent*>& Out)
	{
		Out.Reset();
		if (!C) return;
		for (USceneComponent* K : C->GetAttachChildren())
			if (USkeletalMeshComponent* S = Cast<USkeletalMeshComponent>(K); S && S->LeaderPoseComponent.Get() == C) Out.Add(S);
	}

	bool RDL25bDrawn(const USkeletalMeshComponent* C, float Now, float Within)
	{
		if (!C) return false;
		if (C->GetLastRenderTimeOnScreen() >= Now - Within) return true;
		TArray<USkeletalMeshComponent*> Ps; RDL25bParts(C, Ps);
		for (const USkeletalMeshComponent* P : Ps) if (P->GetLastRenderTimeOnScreen() >= Now - Within) return true;
		return false;
	}
}

// ================================================================================================ the component
URDNpcMesh25::URDNpcMesh25(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
}

FBoxSphereBounds URDNpcMesh25::CalcBounds(const FTransform& LocalToWorld) const
{
	// (a part: the body's box, in the same frame (parts hang on the body with no offset of their own))
	if (bPart25)
	{
		if (const URDNpcMesh25* L = Cast<URDNpcMesh25>(LeaderPoseComponent.Get()); L && L->bFixedOn25) return FBoxSphereBounds(L->FixedBox25).TransformBy(LocalToWorld);
	}
	else if (bFixedOn25) return FBoxSphereBounds(FixedBox25).TransformBy(LocalToWorld);
	return Super::CalcBounds(LocalToWorld);
}

void URDNpcMesh25::SetFixedBox25(const FBox* Box)
{
	const bool bOn = Box != nullptr;
	if (bOn == bFixedOn25 && (!bOn || FixedBox25.Equals(*Box, 0.01f))) return;
	bFixedOn25 = bOn;
	FixedBox25 = bOn ? *Box : FBox(ForceInit);
	UpdateBounds(); MarkRenderTransformDirty();
	TArray<USkeletalMeshComponent*> Ps; RDL25bParts(this, Ps);
	for (USkeletalMeshComponent* P : Ps) { P->UpdateBounds(); P->MarkRenderTransformDirty(); }
}

bool URDNpcMesh25::UpdateLODStatus()
{
	// (before the tick's TickPose, which ticks the actor's URO tracker with its components' MaxDistanceFactor; a part follows its leader's LOD
	// and never reads it here)
	const bool bChanged = Super::UpdateLODStatus();
	EngineDistFactor25 = MaxDistanceFactor;
	if (!bPart25 && OwnDistFactor25 >= 0.f && bEnableUpdateRateOptimizations && !IsUsingExternalTickRateControl()) MaxDistanceFactor = OwnDistFactor25;
	return bChanged;
}

namespace
{
	/** the reference pose's bones in the mesh's space */
	FBox RDL25bRefBoneBox(const USkeletalMesh* Mesh)
	{
		FBox B(ForceInit);
		if (!Mesh) return B;
		const FReferenceSkeleton& R = Mesh->GetRefSkeleton();
		const TArray<FTransform>& L = R.GetRefBonePose();
		TArray<FTransform> Cs; Cs.SetNum(L.Num());
		for (int32 I = 0; I < L.Num(); ++I)
		{
			const int32 P = R.GetParentIndex(I);
			Cs[I] = P >= 0 && P < I ? L[I] * Cs[P] : L[I];
			B += Cs[I].GetLocation();
		}
		return B;
	}
}

TArray<float> URDNpcMesh25::NpcBoneBox25(USkeletalMesh* Mesh, UAnimationAsset* Clip, int32 Samples)
{
	TArray<float> Out;
	const UAnimSequenceBase* Seq = Cast<UAnimSequenceBase>(Clip);
	USkeleton* Sk = Mesh ? Mesh->GetSkeleton() : nullptr;
	if (!Seq || !Sk || Mesh->GetRefSkeleton().GetNum() == 0) return Out;
	// (a clip of another skeleton is evaluated only when the mesh's skeleton takes it (the packs' Manny copies made compatible))
	if (const USkeleton* Cs = Seq->GetSkeleton(); Cs && Cs != Sk)
	{
#if WITH_EDITOR
		if (!Sk->IsCompatibleForEditor(Cs)) { UE_LOG(LogRDList25b, Warning, TEXT("RDANIM25 bounds: %s's skeleton does not take %s"), *Mesh->GetName(), *Seq->GetName()); return Out; }
#else
		return Out;
#endif
	}
	// (the pose, its curves and attributes live on the anim stack: marked here, freed on return)
	FMemMark Mark(FMemStack::Get());
	TArray<FBoneIndexType> Req;
	const int32 N = Mesh->GetRefSkeleton().GetNum();
	Req.Reserve(N);
	for (int32 I = 0; I < N; ++I) Req.Add((FBoneIndexType)I);
	FBoneContainer Bc;
	Bc.InitializeTo(Req, UE::Anim::FCurveFilterSettings(UE::Anim::ECurveFilterMode::DisallowAll), *Mesh);
	FCompactPose Pose; Pose.SetBoneContainer(&Bc);
	FBlendedCurve Curve; Curve.InitFrom(Bc);
	UE::Anim::FStackAttributeContainer Attr;
	FAnimationPoseData Pd(Pose, Curve, Attr);
	const float Len = FMath::Max(Seq->GetPlayLength(), 0.f);
	const int32 S = FMath::Clamp(Samples, 1, 64);
	FBox B(ForceInit);
	TArray<FTransform> Cs;
	for (int32 K = 0; K <= S; ++K)
	{
		const double T = Len * (double)K / (double)S;
		Pose.ResetToRefPose();
		Seq->GetAnimationPose(Pd, FAnimExtractContext(T, false));
		const int32 Nc = Pose.GetNumBones();
		Cs.SetNum(Nc);
		for (int32 I = 0; I < Nc; ++I)
		{
			const FCompactPoseBoneIndex Ci(I);
			const FCompactPoseBoneIndex Pi = Bc.GetParentBoneIndex(Ci);
			Cs[I] = Pi.IsValid() && Pi.GetInt() < I ? Pose[Ci] * Cs[Pi.GetInt()] : Pose[Ci];
			B += Cs[I].GetLocation();
		}
	}
	if (!B.IsValid) return Out;
	Out = { (float)B.Min.X, (float)B.Min.Y, (float)B.Min.Z, (float)B.Max.X, (float)B.Max.Y, (float)B.Max.Z };
	return Out;
}

TArray<float> URDNpcMesh25::NpcSkinMargin25(USkeletalMesh* Mesh, const TArray<USkeletalMesh*>& Parts)
{
	TArray<float> M = { 0.f, 0.f, 0.f, 0.f, 0.f, 0.f };
	const FBox B0 = RDL25bRefBoneBox(Mesh);
	if (!B0.IsValid) return M;
	auto Past = [&](const USkeletalMesh* Sm)
	{
		if (!Sm) return;
		const FBox Bi = Sm->GetImportedBounds().GetBox();
		for (int32 A = 0; A < 3; ++A)
		{
			M[A] = FMath::Max(M[A], (float)(B0.Min[A] - Bi.Min[A]));
			M[A + 3] = FMath::Max(M[A + 3], (float)(Bi.Max[A] - B0.Max[A]));
		}
	};
	Past(Mesh);
	for (const USkeletalMesh* P : Parts) Past(P);
	return M;
}

TArray<float> URDNpcMesh25::NpcRefBoneBox25(USkeletalMesh* Mesh)
{
	const FBox B = RDL25bRefBoneBox(Mesh);
	if (!B.IsValid) return {};
	return { (float)B.Min.X, (float)B.Min.Y, (float)B.Min.Z, (float)B.Max.X, (float)B.Max.Y, (float)B.Max.Z };
}

URDNpcMesh25* RDNewNpcBody25(UObject* Outer)
{
	URDNpcMesh25* C = NewObject<URDNpcMesh25>(Outer);
	C->SetAutoRegisterWithBudgetAllocator(true);
	return C;
}

URDNpcMesh25* RDNewNpcPart25(UObject* Outer)
{
	URDNpcMesh25* C = NewObject<URDNpcMesh25>(Outer);
	C->bPart25 = true;
	C->SetAutoRegisterWithBudgetAllocator(false);          // (a part follows the body's pose: the body alone is budgeted)
	return C;
}

void RDSetupNpc25(USkeletalMeshComponent* Body, ERDNpc25 Kind)
{
	URDNpcMesh25* C = Cast<URDNpcMesh25>(Body);
	if (!C || C->bPart25) return;
	// (the list of 2026-12-07, PR 3: a body taken from the pool again: its significance and shadow pushed anew, as a new one's)
	for (FRDL25bEntry& E : GRDL25bNpcs) if (E.C.Get() == C) { E.Kind = Kind; E.Sig = -1.f; E.bNever = false; E.bInterp26 = false; E.Shadow = -1; E.LastT = -1.0; return; }
	FRDL25bEntry E; E.C = C; E.Kind = Kind;
	GRDL25bNpcs.Add(E);
}

bool RDNpcBudgeted25(const USkeletalMeshComponent* C)
{
	return C && C->IsA<USkeletalMeshComponentBudgeted>() && CVarRDAnimBudget25.GetValueOnGameThread() != 0;
}

// ================================================================================================ the pass
void ARDDungeonGenerator::Tick25b(float Dt)
{
	UWorld* W = GetWorld();
	if (!W || !W->IsGameWorld()) return;
	const float Now = W->GetTimeSeconds();
	RDL26dProbe(this, Dt);          // (the list of 2026-12-09, PR 4: the far walkers' probe, after the crowd has moved this frame (RDList26d.cpp))
	// ---- URO's distance factor from the camera: every frame (a walker is not left a quarter second on an old one)
	{
		const bool bOwn = CVarRDUROOwn25.GetValueOnGameThread() != 0;
		const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
		const bool bCam = PC && PC->PlayerCameraManager;
		const FVector Cam = bCam ? PC->PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector;
		for (FRDL25bEntry& E : GRDL25bNpcs)
		{
			URDNpcMesh25* C = E.C.Get();
			if (!C || C->GetWorld() != W) continue;
			C->OwnDistFactor25 = bOwn && bCam ? RDL25bOwnFactor((float)FVector::Dist(Cam, C->Bounds.Origin)) : -1.f;
		}
	}
	// ---- the probe: every frame
	if (GRDL25bProbe)
	{
		++GRDL25bProbeFrames;
		for (FRDL25bEntry& E : GRDL25bNpcs)
		{
			const URDNpcMesh25* C = E.C.Get();
			if (!C || C->GetWorld() != W || C->bPooled25) continue;
			const UAnimSingleNodeInstance* Si = C->GetSingleNodeInstance();
			if (!Si) continue;
			const double T = Si->GetCurrentTime();
			// (drawn in the frame before this one: read here, in the generator's tick, before this frame is drawn)
			// (r25b: within 1.5 frames nothing counted: the render thread runs a frame or two behind the game, and the time it stamps is that
			// frame's; three and a half frames allowed)
			if (RDL25bDrawn(C, Now, FMath::Max(0.1f, Dt * 3.5f))) { ++E.Frames; if (E.LastT >= 0.0 && T != E.LastT) ++E.Updates; }
			E.LastT = T;
		}
	}
	GRDL25bClock -= Dt;
	if (GRDL25bClock > 0.f) return;
	GRDL25bClock = 0.25f;
	ApplyAnim25();
}

void ARDDungeonGenerator::ApplyAnim25()
{
	UWorld* W = GetWorld();
	if (!W || !W->IsGameWorld()) return;          // (never the editor's level: the sun's contact length would be saved with it)
	++GRDL25bPasses;
	// ---- the switches into the engine's: the budget, the sun's contact shadows
	const int32 Budget = CVarRDAnimBudget25.GetValueOnGameThread() != 0 ? 1 : 0;
	if (IConsoleVariable* En = IConsoleManager::Get().FindConsoleVariable(TEXT("a.Budget.Enabled")); En && En->GetInt() != Budget) En->Set(Budget, ECVF_SetByCode);
	// (r25b: no body driven: a world's allocator is made disabled (FAnimationBudgetAllocator's bEnabled false) and a.Budget.Enabled alone
	// does not start it; the engine's own way is UAnimationBudgetBlueprintLibrary::EnableAnimationBudget, which calls SetEnabled)
	if (IAnimationBudgetAllocator* Al = IAnimationBudgetAllocator::Get(W); Al && Al->GetEnabled() != (Budget != 0))
	{
		Al->SetEnabled(Budget != 0);
		UE_LOG(LogRDList25b, Log, TEXT("RDANIM25 the world's allocator %s"), Budget ? TEXT("enabled") : TEXT("disabled"));
	}
	if (GRDL25bBudgetWas != Budget)
	{
		// (the crowd's bands applied again: its middle band's tick interval is 0 under the budget, its own without; every significance pushed again)
		if (GRDL25bBudgetWas >= 0 && Crowd24) for (FRDCrowdMember24& M : Crowd24->Members) M.Band = 255;
		for (FRDL25bEntry& E : GRDL25bNpcs) E.Sig = -1.f;
		UE_LOG(LogRDList25b, Log, TEXT("RDANIM25 the budget %s (a.Budget.Enabled %d, a.Budget.BudgetMs %.2f)"), Budget ? TEXT("on") : TEXT("off"),
			RDL25bCVarInt(TEXT("a.Budget.Enabled")), RDL25bCVarFloat(TEXT("a.Budget.BudgetMs")));
		GRDL25bBudgetWas = Budget;
	}
	const bool bContact = CVarRDContact25.GetValueOnGameThread() != 0;
	if (UDirectionalLightComponent* Sun = DaySun.Get())
	{
		if (bContact && Sun->ContactShadowLength <= 0.f)
		{
			GRDL25bSun = Sun; GRDL25bSunWas = Sun->ContactShadowLength;
			Sun->ContactShadowLength = FMath::Max(CVarRDContactLen25.GetValueOnGameThread(), 0.001f); Sun->MarkRenderStateDirty();
		}
		else if (!bContact && GRDL25bSun.Get() == Sun && Sun->ContactShadowLength != GRDL25bSunWas)
		{
			Sun->ContactShadowLength = GRDL25bSunWas; Sun->MarkRenderStateDirty(); GRDL25bSun = nullptr;
		}
	}
	RDL25bBuildBoxes(this);
	// ---- each body
	const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC || !PC->PlayerCameraManager) return;
	const FVector Cam = PC->PlayerCameraManager->GetCameraLocation();
	const float Near = FMath::Max(CVarRDAnimNear25.GetValueOnGameThread(), 0.f) * 100.f;
	const float Far = FMath::Max(CVarRDAnimFar25.GetValueOnGameThread() * 100.f, Near + 100.f);
	const bool bUro = CVarRDURO25.GetValueOnGameThread() != 0;
	const TArray<float> Thr = bUro ? RDL25bUroThresholds() : RDL25bUroDefault();
	const bool bFixed = CVarRDFixedBounds25.GetValueOnGameThread() != 0;
	const float ShadowCm = FMath::Max(CVarRDNpcShadow25.GetValueOnGameThread(), 0.f) * 100.f;
	const float RtCm = FMath::Max(CVarRDNpcRT31.GetValueOnGameThread(), 0.f) * 100.f;
	GRDL25bRtIn = GRDL25bRtOut = 0;
	TArray<USkeletalMeshComponent*> Ps;
	for (int32 I = GRDL25bNpcs.Num() - 1; I >= 0; --I)
	{
		FRDL25bEntry& E = GRDL25bNpcs[I];
		URDNpcMesh25* C = E.C.Get();
		if (!C || !IsValid(C) || !C->IsRegistered()) { GRDL25bNpcs.RemoveAtSwap(I); continue; }
		if (C->GetWorld() != W || C->bPooled25) continue;          // (PR 3: idle in the pool)
		const float D = FVector::Dist(Cam, C->Bounds.Origin);
		// (the budget: the significance by distance; the performers never skipped)
		const bool bDriven = C->IsUsingExternalTickRateControl();
		if (bDriven)
		{
			float Sig = E.Kind == ERDNpc25::Fig ? 1.f : FMath::Clamp(1.f - D / Far, 0.02f, 1.f);
			bool bNever = E.Kind == ERDNpc25::Fig || D < Near;
			// (the list of 2026-12-09, PR 4 (RDList26d.cpp, rd.FarWalk26): a body that walks is floored at rd.FarWalkSig26 and its skipped frames
			// interpolated, so a far walker's legs move every frame it is drawn)
			const bool bInterp = E.Kind != ERDNpc25::Fig && RDL26dWalkerSig(C, Sig, bNever);
			if (bNever != E.bNever || FMath::Abs(Sig - E.Sig) > 0.02f || bInterp != E.bInterp26)
			{
				C->SetComponentSignificance(Sig, bNever, false, true, bInterp);
				E.Sig = Sig; E.bNever = bNever; E.bInterp26 = bInterp;
			}
		}
		else
		{
			E.Sig = -1.f;
			// (URO where the budget does not drive it: the performers only with rd.URO25)
			const bool bWantUro = E.Kind != ERDNpc25::Fig || bUro;
			if (C->bEnableUpdateRateOptimizations != bWantUro) C->bEnableUpdateRateOptimizations = bWantUro;
			if (FAnimUpdateRateParameters* P = C->AnimUpdateRateParams; P && P->BaseVisibleDistanceFactorThesholds != Thr) P->BaseVisibleDistanceFactorThesholds = Thr;
		}
		// (the bounds: the box over the clip it plays, else over all its clips; none measured: the engine's)
		const UAnimSingleNodeInstance* Si = C->GetSingleNodeInstance();
		const UAnimationAsset* Clip = Si ? Si->GetAnimationAsset() : nullptr;
		C->SetFixedBox25(bFixed ? RDL25bBoxFor(C->GetSkeletalMeshAsset(), Clip) : nullptr);
		// (a guard under the measure: a drawn body's head, hands and feet read off its pose against its box; one outside grows the table's box
		// round it (10 cm) for every body on that mesh and clip, said in the log and counted (t25a: crowd members' hands outside boxes from a
		// measure since made again: the measure is the rule, this only keeps a bad box from culling a body))
		if (bFixed && C->bFixedOn25 && C->GetLastRenderTimeOnScreen() >= W->GetTimeSeconds() - 0.5f)
		{
			FBox* Bx = const_cast<FBox*>(RDL25bBoxFor(C->GetSkeletalMeshAsset(), Clip));
			float Most = 0.f;
			for (const FName& Bn : RDL25bCheckBones)
			{
				const int32 Bi = C->GetBoneIndex(Bn);
				if (Bi == INDEX_NONE || !Bx) continue;
				const FVector Pt = C->GetBoneTransform(Bi, FTransform::Identity).GetLocation();
				if (Bx->ExpandBy(1.0).IsInside(Pt)) continue;
				Most = FMath::Max(Most, (float)FMath::Sqrt(Bx->ComputeSquaredDistanceToPoint(Pt)));
				*Bx += FBox(Pt - FVector(10.f), Pt + FVector(10.f));
			}
			if (Most > 0.f)
			{
				++GRDL25bGrown;
				UE_LOG(LogRDList25b, Warning, TEXT("RDANIM25 bounds: %s on %s had a bone %.0f cm outside its box: grown (970 bounds to measure again)"),
					*GetNameSafe(C->GetSkeletalMeshAsset()), Clip ? *Clip->GetName() : TEXT("-"), Most);
				C->SetFixedBox25(Bx);
			}
		}
		// (2026-12-23, rd.NpcRT31: out of the ray tracing scene past it, 2 m kept between out and in again; the flag read off the body itself, so
		// a pooled body taken again needs no state of its own here)
		{
			const bool bIn = RtCm <= 0.f || D < RtCm || (C->bVisibleInRayTracing && D < RtCm + 200.f);
			if (C->bVisibleInRayTracing != bIn) C->SetVisibleInRayTracing(bIn);
			for (USceneComponent* K : C->GetAttachChildren())
				if (USkeletalMeshComponent* S = Cast<USkeletalMeshComponent>(K); S && S->LeaderPoseComponent.Get() == C && S->bVisibleInRayTracing != bIn) S->SetVisibleInRayTracing(bIn);
			++(bIn ? GRDL25bRtIn : GRDL25bRtOut);
		}
		// (townsfolk and workers: no shadow past rd.NpcShadow25, 2 m kept between turning off and on again; contact shadows with rd.Contact25)
		if (E.Kind == ERDNpc25::Folk)
		{
			int8 Want = E.Shadow;
			if (ShadowCm <= 0.f) Want = 1;
			else if (D > ShadowCm + 200.f) Want = 0;
			else if (D < ShadowCm || Want < 0) Want = 1;
			RDL25bParts(C, Ps);
			// (set again whenever a body's or a part's own flag disagrees: r25b's Heaven had one far body casting, set back by another rule)
			bool bDiffers = C->CastShadow != (Want != 0);
			for (const USkeletalMeshComponent* P : Ps) bDiffers |= P->CastShadow != (Want != 0);
			if (Want != E.Shadow || bDiffers)
			{
				E.Shadow = Want;
				C->SetCastShadow(Want != 0);
				for (USkeletalMeshComponent* P : Ps) P->SetCastShadow(Want != 0);
			}
			if (C->bCastContactShadow != bContact)
			{
				C->SetCastContactShadow(bContact);
				for (USkeletalMeshComponent* P : Ps) P->SetCastContactShadow(bContact);
			}
		}
	}
}

void ARDDungeonGenerator::ArmAnimProbe25(bool bOn)
{
	GRDL25bProbe = bOn;
	if (!bOn) return;
	GRDL25bProbeFrames = 0;
	for (FRDL25bEntry& E : GRDL25bNpcs) { E.Frames = 0; E.Updates = 0; E.LastT = -1.0; }
}

// ================================================================================================ the tests
FString ARDDungeonGenerator::GetAnimState25() const
{
	const Scalability::FQualityLevels Q = Scalability::GetQualityLevels();
	const UWorld* W = GetWorld();
	int32 N = 0; for (const FRDL25bEntry& E : GRDL25bNpcs) if (const URDNpcMesh25* C = E.C.Get(); C && C->GetWorld() == W && !C->bPooled25) ++N;
	const UDirectionalLightComponent* Sun = DaySun.Get();
	return FString::Printf(TEXT("%d|%d|%.3f|%d|%d|%.1f|%d|%.1f|%d|%.4f|%d|%d|%d|%d|%d|%d|%d|%d|%d|%.1f|%.1f|%d|%d|%d"),
		CVarRDAnimBudget25.GetValueOnGameThread(), RDL25bCVarInt(TEXT("a.Budget.Enabled")), RDL25bCVarFloat(TEXT("a.Budget.BudgetMs")), Q.ViewDistanceQuality,
		CVarRDURO25.GetValueOnGameThread(), CVarRDURODist25.GetValueOnGameThread(), CVarRDFixedBounds25.GetValueOnGameThread(), CVarRDNpcShadow25.GetValueOnGameThread(),
		CVarRDContact25.GetValueOnGameThread(), Sun ? Sun->ContactShadowLength : -1.f,
		RDL25bCVarInt(TEXT("a.ParallelAnimUpdate")), RDL25bCVarInt(TEXT("a.ParallelAnimEvaluation")), RDL25bCVarInt(TEXT("a.ForceParallelAnimUpdate")),
		GEngine && GEngine->bAllowMultiThreadedAnimationUpdate ? 1 : 0, N, GRDL25bBoxes.Num(), GRDL25bPasses, GRDL25bProbe ? 1 : 0, GRDL25bProbeFrames,
		CVarRDAnimNear25.GetValueOnGameThread(), CVarRDAnimFar25.GetValueOnGameThread(), GRDL25bGrown, GRDL25bRtIn, GRDL25bRtOut);
}

TArray<FString> ARDDungeonGenerator::GetAnimLines25() const
{
	TArray<FString> Out;
	const UWorld* W = GetWorld();
	if (!W) return Out;
	const float Now = W->GetTimeSeconds();
	const APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	const FVector Cam = PC && PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector;
	TArray<USkeletalMeshComponent*> Ps;
	for (const FRDL25bEntry& E : GRDL25bNpcs)
	{
		const URDNpcMesh25* C = E.C.Get();
		if (!C || C->GetWorld() != W || C->bPooled25) continue;          // (PR 3: idle in the pool)
		const AActor* Ow = C->GetOwner();
		bool bWorker = false;
		for (const TObjectPtr<ARDTownsfolk>& Wk : Work24People) if (Ow && Wk.Get() == Ow) { bWorker = true; break; }
		const FAnimUpdateRateParameters* P = C->AnimUpdateRateParams;
		FString Thr;
		if (P) for (int32 K = 0; K < P->BaseVisibleDistanceFactorThesholds.Num(); ++K) Thr += FString::Printf(TEXT("%s%.7f"), K ? TEXT(",") : TEXT(""), P->BaseVisibleDistanceFactorThesholds[K]);
		RDL25bParts(C, Ps);
		int32 PartsOnBox = 0;
		for (const USkeletalMeshComponent* Pp : Ps) if (const URDNpcMesh25* Pn = Cast<URDNpcMesh25>(Pp); Pn && Pn->bPart25) ++PartsOnBox;
		const UAnimSingleNodeInstance* Si = C->GetSingleNodeInstance();
		const UAnimationAsset* Clip = Si ? Si->GetAnimationAsset() : nullptr;
		const FVector Sz = C->bFixedOn25 ? C->FixedBox25.GetSize() : FVector::ZeroVector;
		// (after the component's name: the renderer's distance factor, ours, the one URO read, the component's recently rendered flag, the
		// seconds since it was last drawn on screen and drawn at all (shadows too), its actor's tick interval and whether its tick is on)
		const AActor* Oa = C->GetOwner();
		const FString Uro = FString::Printf(TEXT("|%.7f|%.7f|%.7f|%d|%.2f|%.2f|%.3f|%d"), C->EngineDistFactor25, C->OwnDistFactor25, C->MaxDistanceFactor,
			C->bRecentlyRendered ? 1 : 0, FMath::Min(Now - C->GetLastRenderTimeOnScreen(), 999.f), FMath::Min(Now - C->GetLastRenderTime(), 999.f),
			Oa ? Oa->PrimaryActorTick.TickInterval : -1.f, Oa && Oa->IsActorTickEnabled() ? 1 : 0);
		Out.Add(FString::Printf(TEXT("%d|%s|%d|%.0f|%d|%d|%d|%d|%d|%d|%d|%s|%d|%.4f|%d|%d|%d|%d|%.0f|%.0f|%.0f|%.0f|%s|%.3f|%d|%d|%d|%d|%d|%d|%d|%s%s"),
			(int32)E.Kind, Ow ? *Ow->GetName() : TEXT("-"), bWorker ? 1 : 0, FVector::Dist(Cam, C->Bounds.Origin),
			C->IsA<USkeletalMeshComponentBudgeted>() ? 1 : 0, C->IsUsingExternalTickRateControl() ? 1 : 0, (int32)C->GetExternalTickRate(), C->IsUsingExternalInterpolation() ? 1 : 0,
			C->bEnableUpdateRateOptimizations ? 1 : 0, P ? P->UpdateRate : -1, P ? P->EvaluationRate : -1, Thr.IsEmpty() ? TEXT("-") : *Thr,
			C->PrimaryComponentTick.IsTickFunctionEnabled() ? 1 : 0, C->PrimaryComponentTick.TickInterval, RDL25bDrawn(C, Now, 0.5f) ? 1 : 0,
			C->CastShadow ? 1 : 0, C->CastShadow && C->bCastContactShadow ? 1 : 0, C->bFixedOn25 ? 1 : 0, Sz.X, Sz.Y, Sz.Z, C->Bounds.SphereRadius,
			Clip ? *Clip->GetName() : TEXT("-"), E.Sig, E.bNever ? 1 : 0, Ps.Num(), PartsOnBox, E.Frames, E.Updates, (int32)C->VisibilityBasedAnimTickOption,
			(Ow && Ow->IsHidden()) || !C->IsVisible() ? 1 : 0, *C->GetName(), *Uro));
	}
	return Out;
}
