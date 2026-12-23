// The heroes' clips fixed in Blender for the three.js viewer, in the game (the user's of 2026-12-22; 982_hero_clips.py).
//
// The clips themselves are data. Three things of the viewer's are not in a clip's bones, and are carried by the clip as anim metadata
// (URDClipHold), so every weapon that attacks with the clip has them on every map, whatever stage makes its item again:
//   - Turns: the Rogue's and the Martial Artist's stabs hold their knives in a sabre or a reverse grip. A turn of the hand's frame goes
//     before the weapon's own grip, by the weight of the clip's montage, so the knife turns in her hand as the clip blends in and out.
//   - Cords: a bow's string bent round her body and drawn to her fingers, key by key. While the clip plays the bow is drawn without its own
//     straight string (URDBowCord::Bare) and the cord as a tube through the clip's points.
//   - bLetGoWhenWalking: the stabs and the kicks go on well past their blow; her legs would slide if she walked off in them.
// rd.ClipHold 0: the weapons held and strung as before.
#include "RD/RDClipHold.h"
#include "RD/RDCombat.h"
#include "RD/RDDungeonGenerator.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"
#include "ProceduralMeshComponent.h"
#if WITH_EDITOR
#include "BoneWeights.h"
#include "Engine/SkeletalMesh.h"
#include "MeshDescription.h"
#include "SkeletalMeshAttributes.h"
#endif

static TAutoConsoleVariable<int32> CVarRDClipHold(TEXT("rd.ClipHold"), 1,
	TEXT("A hero's clip says how its weapons are held (the stabs' sabre and reverse grips), bends a bow's string round her and is let go ")
	TEXT("when she walks off after its blow (1); 0: every weapon in its own grip, a bow's string straight"));

namespace
{
	constexpr int32 RDCHSides = 6;

	UAnimSequenceBase* RDCHClipOf(const FAnimMontageInstance* I)
	{
		const UAnimMontage* Mo = I ? I->Montage.Get() : nullptr;
		if (!Mo || Mo->SlotAnimTracks.Num() == 0 || Mo->SlotAnimTracks[0].AnimTrack.AnimSegments.Num() == 0) return nullptr;
		return Mo->SlotAnimTracks[0].AnimTrack.AnimSegments[0].GetAnimReference();
	}
	const URDClipHold* RDCHHoldOf(const UAnimSequenceBase* Clip)
	{
		return Clip ? Clip->FindMetaDataByClass<URDClipHold>() : nullptr;
	}
}

bool URDClipHold::SetPlayedRate(UAnimSequence* Clip, int32 FramesPerSecond)
{
#if WITH_EDITOR
	FProperty* P = Clip && FramesPerSecond > 0 ? UAnimSequence::StaticClass()->FindPropertyByName(TEXT("PlatformTargetFrameRate")) : nullptr;
	if (!P) return false;
	Clip->Modify();
	*P->ContainerPtrToValuePtr<FPerPlatformFrameRate>(Clip) = FPerPlatformFrameRate(FFrameRate(FramesPerSecond, 1));
	FPropertyChangedEvent E(P, EPropertyChangeType::ValueSet);
	Clip->PostEditChangeProperty(E);
	return Clip->GetSamplingFrameRate() == FFrameRate(FramesPerSecond, 1);
#else
	return false;
#endif
}

FString URDClipHold::SetSkinByPlace(USkeletalMesh* Mesh, const TArray<FString>& Only, const TArray<FVector>& Places, const TArray<int32>& Starts,
	const TArray<FName>& Bones, const TArray<float>& Weights, const TArray<int32>& WasStarts, const TArray<FName>& WasBones, const TArray<float>& WasWeights, bool bDry)
{
#if WITH_EDITOR
	if (!Mesh || Starts.Num() != Places.Num() + 1 || Bones.Num() != Weights.Num() || Starts.Last() != Bones.Num() || WasStarts.Num() != Starts.Num() || WasStarts.Last() != WasBones.Num() || WasBones.Num() != WasWeights.Num()) return TEXT("error|its arguments");
	FMeshDescription MD;
	if (!Mesh->CloneMeshDescription(0, MD) || MD.IsEmpty()) return TEXT("error|no mesh description");
	FSkeletalMeshAttributes At(MD);
	TVertexAttributesConstRef<FVector3f> Pos = At.GetVertexPositions();
	FSkinWeightsVertexAttributesRef Skin = At.GetVertexSkinWeights();
	// (the description's own bones when it has any, else the skeleton's. The Warrior's import left three weights on a bone past its end,
	// which is what brought the engine's modifier down: those are left as they are)
	TArray<FName> Names;
	if (At.GetNumBones() > 0 && At.HasBoneNameAttribute()) { FSkeletalMeshAttributes::FBoneNameAttributesConstRef BN = At.GetBoneNames(); for (const FBoneID B : At.Bones().GetElementIDs()) { if (Names.Num() <= B.GetValue()) Names.SetNum(B.GetValue() + 1); Names[B.GetValue()] = BN.Get(B); } }
	else for (const FMeshBoneInfo& B : Mesh->GetRefSkeleton().GetRawRefBoneInfo()) Names.Add(B.Name);
	auto IsOnly = [&Only](FName B) { const FString S = B.ToString(); return Only.ContainsByPredicate([&S](const FString& O) { return S.StartsWith(O); }); };
	auto Apart = [](const TMap<FName, float>& A, const TMap<FName, float>& B)
	{
		double D = 0.;
		for (const TPair<FName, float>& W : A) D = FMath::Max(D, double(FMath::Abs(W.Value - B.FindRef(W.Key))));
		for (const TPair<FName, float>& W : B) D = FMath::Max(D, double(FMath::Abs(W.Value - A.FindRef(W.Key))));
		return D;
	};
	int32 Other = 0, Bad = 0; double Worst = 0.;
	constexpr double Cell = 0.05;
	auto Key = [](const FVector& P) { return FIntVector(FMath::RoundToInt32(P.X / Cell), FMath::RoundToInt32(P.Y / Cell), FMath::RoundToInt32(P.Z / Cell)); };
	TMultiMap<FIntVector, int32> Grid;
	for (int32 I = 0; I < Places.Num(); ++I) Grid.Add(Key(Places[I]), I);
	int32 Seen = 0, Changed = 0, Lost = 0, NoBone = 0, Stray = 0; double Far = 0.; float Most = 0.f;
	TArray<TPair<FVertexID, UE::AnimationCore::FBoneWeights>> New;
	UE::AnimationCore::FBoneWeightsSettings Set; Set.SetNormalizeType(UE::AnimationCore::EBoneWeightNormalizeType::Always);
	for (const FVertexID V : MD.Vertices().GetElementIDs())
	{
		TMap<FName, float> Now; bool bOurs = false;
		for (const UE::AnimationCore::FBoneWeight W : Skin.Get(V)) { if (!Names.IsValidIndex(W.GetBoneIndex())) { ++Stray; continue; } const FName B = Names[W.GetBoneIndex()]; Now.FindOrAdd(B) += W.GetWeight(); bOurs |= W.GetWeight() > 0.f && IsOnly(B); }
		if (!bOurs) continue;
		++Seen;
		const FVector P(Pos[V]); const FIntVector C = Key(P);
		int32 Best = -1; double BestE = 1.e9, BestD = 0., BestM = 0.;
		TArray<int32> At1;
		for (int32 X = -1; X <= 1; ++X) for (int32 Y = -1; Y <= 1; ++Y) for (int32 Z = -1; Z <= 1; ++Z) Grid.MultiFind(C + FIntVector(X, Y, Z), At1);
		for (const int32 I : At1)
		{
			const double D = FVector::Dist(P, Places[I]);
			if (D > Cell) continue;
			double E = D;
			// (after a run the vertex has the new weights: either set is its own)
			TMap<FName, float> A0, A1;
			for (int32 K = WasStarts[I]; K < WasStarts[I + 1]; ++K) A0.FindOrAdd(WasBones[K]) += WasWeights[K];
			for (int32 K = Starts[I]; K < Starts[I + 1]; ++K) A1.FindOrAdd(Bones[K]) += Weights[K];
			const double M = FMath::Min(Apart(A0, Now), Apart(A1, Now));
			E += M;
			if (E < BestE) { BestE = E; Best = I; BestD = D; BestM = M; }
		}
		if (Best < 0) { ++Lost; continue; }
		Far = FMath::Max(Far, BestD);
		if (BestM > 0.03) { ++Other; Worst = FMath::Max(Worst, BestM); }
		TMap<FName, float> Old; for (int32 K = WasStarts[Best]; K < WasStarts[Best + 1]; ++K) Old.FindOrAdd(WasBones[K]) += WasWeights[K];
		TMap<FName, float> Want; for (int32 K = Starts[Best]; K < Starts[Best + 1]; ++K) Want.FindOrAdd(Bones[K]) += Weights[K];
		if (Apart(Old, Want) < 0.002) continue;          // (the fix left this one as it was)
		if (BestM > 0.03) ++Bad;
		float Dif = 0.f;
		for (const TPair<FName, float>& W : Want) Dif = FMath::Max(Dif, FMath::Abs(W.Value - Now.FindRef(W.Key)));
		for (const TPair<FName, float>& W : Now) Dif = FMath::Max(Dif, FMath::Abs(W.Value - Want.FindRef(W.Key)));
		if (Dif < 0.006f) continue;          // (the file's weights are bytes: a step is 0.004)
		TArray<UE::AnimationCore::FBoneWeight> L;
		for (const TPair<FName, float>& W : Want) { const int32 B = Names.IndexOfByKey(W.Key); if (B == INDEX_NONE) ++NoBone; else L.Add(UE::AnimationCore::FBoneWeight(B, W.Value)); }
		New.Emplace(V, UE::AnimationCore::FBoneWeights::Create(L, Set));
		++Changed; Most = FMath::Max(Most, Dif);
	}
	const FString Line = FString::Printf(TEXT("bones=%d|stray=%d|seen=%d|changed=%d|lost=%d|nobone=%d|far=%.4f|most=%.3f|other=%d|worst=%.3f|bad=%d"), Names.Num(), Stray, Seen, Changed, Lost, NoBone, Far, Most, Other, Worst, Bad);
	if (Lost > 0 || NoBone > 0 || Bad > 0) return TEXT("error|") + Line;
	if (bDry || Changed == 0) return Line;
	for (const TPair<FVertexID, UE::AnimationCore::FBoneWeights>& W : New) Skin.Set(W.Key, W.Value);
	FlushRenderingCommands();
	Mesh->ModifyMeshDescription(0);
	Mesh->CreateMeshDescription(0, MoveTemp(MD));
	Mesh->CommitMeshDescription(0);
	Mesh->PostEditChange();
	Mesh->MarkPackageDirty();
	return Line;
#else
	return TEXT("error|the editor's only");
#endif
}

void URDCombatComponent::TickClipHold()
{
	const FRDWeaponDef* W = Weapon();
	USkeletalMeshComponent* M = Body();
	UAnimInstance* AI = M ? M->GetAnimInstance() : nullptr;
	const bool bOn = CVarRDClipHold.GetValueOnGameThread() != 0;
	FVector T[2] = { FVector::ZeroVector, FVector::ZeroVector };
	FVector4 Q[2] = { FVector4(0, 0, 0, 0), FVector4(0, 0, 0, 0) };
	float Turned[2] = { 0.f, 0.f };
	const FRDClipCord* Cord = nullptr; float CordAt = 0.f, CordWeight = 0.f;
	if (bOn && W && AI)
	{
		const FName Bones[2] = { W->HandBone, W->OffHandBone };
		const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.;
		for (FAnimMontageInstance* I : AI->MontageInstances)
		{
			UAnimSequenceBase* Clip = RDCHClipOf(I);
			const URDClipHold* H = RDCHHoldOf(Clip);
			if (!H) continue;
			const float Weight = I->GetWeight();
			if (H->bLetGoWhenWalking && AttackTime < 0.f && Now >= ArtClipUntil && I->IsActive() && !I->IsStopped() && GetOwner() && GetOwner()->GetVelocity().SizeSquared2D() > FMath::Square(60.f))
			{
				AI->Montage_Stop(0.2f, I->Montage);
				++ClipsLetGo;
			}
			if (Weight <= 0.f) continue;
			// (an art's stab played with another weapon drawn: the crossbow stays in its own grip)
			if (W->Attacks.Contains(Clip)) for (const FRDClipTurn& U : H->Turns)
				for (int32 K = 0; K < 2; ++K)
				{
					if (U.Bone != Bones[K]) continue;
					FQuat R = U.Turn.GetRotation(); if (R.W < 0.f) R = R * -1.f;          // (each against no turn: the short way)
					T[K] += U.Turn.GetTranslation() * Weight;
					Q[K] += FVector4(R.X, R.Y, R.Z, R.W) * Weight;
					Turned[K] += Weight;
				}
			if (Weight > CordWeight)
				for (const FRDClipCord& C : H->Cords)
					if (C.Cord && C.Cord->Bow == W->Mesh && C.Times.Num() > 1 && C.PointsPerKey > 1 && C.Points.Num() == C.Times.Num() * C.PointsPerKey)
					{ Cord = &C; CordAt = I->GetPosition(); CordWeight = Weight; }
		}
	}
	UStaticMeshComponent* Comps[2] = { WeaponComp, OffHandComp };
	for (int32 K = 0; K < 2; ++K)
	{
		HoldTurned[K] = FMath::Min(Turned[K], 1.f);
		if (!W || !Comps[K] || (Turned[K] <= 0.f && !bHoldWas[K])) continue;
		const FTransform& Grip = K == 0 ? W->Grip : W->OffHandGrip;
		bHoldWas[K] = Turned[K] > 0.f;
		if (Turned[K] <= 0.f) { Comps[K]->SetRelativeTransform(Grip); continue; }
		const float Rest = FMath::Max(0.f, 1.f - Turned[K]), Sum = Rest + Turned[K];
		FQuat R(Q[K].X, Q[K].Y, Q[K].Z, Q[K].W + Rest); R.Normalize();
		Comps[K]->SetRelativeTransform(Grip * FTransform(R, T[K] / Sum));
	}
	DrawClipCord(Cord, CordAt, CordWeight);
}

void URDCombatComponent::DrawClipCord(const FRDClipCord* C, float At, float Weight)
{
	if (!C)
	{
		if (!bCordShown) return;
		bCordShown = false;
		if (CordComp) CordComp->SetVisibility(false);
		// (her bow with its own string again, unless another weapon is in her hand by now)
		if (WeaponComp && CordShownFor && WeaponComp->GetStaticMesh() == CordShownFor->Bare) WeaponComp->SetStaticMesh(CordShownFor->Bow);
		CordShownFor = nullptr;
		return;
	}
	if (!WeaponComp || !C->Cord->Bare) return;
	const URDBowCord& B = *C->Cord;
	if (!CordComp)
	{
		CordComp = NewObject<UProceduralMeshComponent>(GetOwner(), NAME_None, RF_Transient);
		CordComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		CordComp->SetupAttachment(WeaponComp);
		CordComp->RegisterComponent();
	}
	const int32 N = C->PointsPerKey;
	int32 K = 0; while (K + 2 < C->Times.Num() && C->Times[K + 1] <= At) ++K;
	const float U = FMath::Clamp((At - C->Times[K]) / FMath::Max(C->Times[K + 1] - C->Times[K], 1.e-5f), 0.f, 1.f);
	TArray<FVector> P; P.SetNumUninitialized(N);
	for (int32 I = 0; I < N; ++I) P[I] = FMath::Lerp(C->Points[K * N + I], C->Points[(K + 1) * N + I], U);
	// (blending in and out: from the straight string and back to it)
	const FVector E0 = P[0], E1 = P[N - 1];
	for (int32 I = 1; I + 1 < N; ++I) P[I] = FMath::Lerp(FMath::Lerp(E0, E1, I / float(N - 1)), P[I], FMath::Clamp(Weight, 0.f, 1.f));
	TArray<FVector> V, Nm; TArray<FVector2D> UV; TArray<FProcMeshTangent> Tg;
	V.Reserve(N * RDCHSides); Nm.Reserve(N * RDCHSides);
	for (int32 I = 0; I < N; ++I)
	{
		const FVector D = (P[FMath::Min(N - 1, I + 1)] - P[FMath::Max(0, I - 1)]).GetSafeNormal();
		const FVector X = (FVector::YAxisVector - D * D.Y).GetSafeNormal(UE_SMALL_NUMBER, FVector::XAxisVector), Y = FVector::CrossProduct(D, X);
		const float R = B.Radius;
		for (int32 S = 0; S < RDCHSides; ++S)
		{
			const float A = UE_TWO_PI * S / RDCHSides;
			const FVector O = X * FMath::Cos(A) + Y * FMath::Sin(A);
			V.Add(P[I] + O * R); Nm.Add(O); UV.Add(B.UV); Tg.Add(FProcMeshTangent(D, false));
		}
	}
	if (CordComp->GetNumSections() == 0 || CordVerts != V.Num())
	{
		TArray<int32> Tri; Tri.Reserve((N - 1) * RDCHSides * 6);
		for (int32 I = 0; I + 1 < N; ++I)
			for (int32 S = 0; S < RDCHSides; ++S)
			{
				const int32 A = I * RDCHSides + S, B1 = I * RDCHSides + (S + 1) % RDCHSides, A2 = A + RDCHSides, B2 = B1 + RDCHSides;
				Tri.Append({ A, B1, A2, B1, B2, A2 });
			}
		CordComp->CreateMeshSection(0, V, Tri, Nm, UV, TArray<FColor>(), Tg, false);
		CordVerts = V.Num();
	}
	else CordComp->UpdateMeshSection(0, V, Nm, UV, TArray<FColor>(), Tg);
	// (its winding: each corner off the straight string's line by as much as before, at the cord's place of the same height)
	const int32 NW = B.WrapPlaces.Num();
	if (NW > 0 && B.WrapNormals.Num() == NW && B.WrapUVs.Num() == NW && B.RestZ.Y > B.RestZ.X)
	{
		TArray<FVector> WV; WV.SetNumUninitialized(NW);
		for (int32 I = 0; I < NW; ++I)
		{
			const FVector& O = B.WrapPlaces[I];
			const double F = FMath::Clamp((O.Z - B.RestZ.X) / (B.RestZ.Y - B.RestZ.X), 0., 1.) * (N - 1);
			const int32 J = FMath::Min(N - 2, FMath::FloorToInt32(F));
			const FVector C1 = FMath::Lerp(P[J], P[J + 1], F - J);
			WV[I] = FVector(O.X + C1.X - B.RestAt.X, O.Y + C1.Y - B.RestAt.Y, C1.Z);
		}
		if (CordComp->GetNumSections() < 2 || CordWrapFor != C->Cord)
		{
			TArray<int32> Tri; Tri.SetNumUninitialized(NW); for (int32 I = 0; I < NW; ++I) Tri[I] = I;
			CordComp->CreateMeshSection(1, WV, Tri, B.WrapNormals, B.WrapUVs, TArray<FColor>(), TArray<FProcMeshTangent>(), false);
			CordWrapFor = C->Cord;
		}
		else CordComp->UpdateMeshSection(1, WV, B.WrapNormals, B.WrapUVs, TArray<FColor>(), TArray<FProcMeshTangent>());
	}
	else if (CordComp->GetNumSections() > 1) { CordComp->ClearMeshSection(1); CordWrapFor = nullptr; }
	if (!bCordShown || CordShownFor != C->Cord)
	{
		CordComp->SetMaterial(0, WeaponComp->GetMaterial(B.MaterialSlot)); CordComp->SetMaterial(1, WeaponComp->GetMaterial(B.MaterialSlot));
		CordComp->SetVisibility(true);
		WeaponComp->SetStaticMesh(B.Bare);
		bCordShown = true; CordShownFor = C->Cord; ++CordsShown;
	}
}

FString URDCombatComponent::GetClipHoldLine() const
{
	const FTransform A = WeaponComp ? WeaponComp->GetRelativeTransform() : FTransform::Identity, B = OffHandComp ? OffHandComp->GetRelativeTransform() : FTransform::Identity;
	return FString::Printf(TEXT("turn_r=%.3f|turn_l=%.3f|cord=%d|cords=%d|let_go=%d|mesh=%s|r=%s|l=%s"), HoldTurned[0], HoldTurned[1], bCordShown ? 1 : 0, CordsShown, ClipsLetGo,
		WeaponComp && WeaponComp->GetStaticMesh() ? *WeaponComp->GetStaticMesh()->GetName() : TEXT("none"), *A.ToString(), *B.ToString());
}