// The user's list of 2026-12-07 (docs/improvements25.txt; the plan docs/improvements25_plan.md), PR 6: "create a covered wagon model driven
// by an NPC and pulled by two horses. the covered wagon model should be created in blender, textured, rigged and animated, then imported into
// the game. whichever NPC is driving the covered wagon needs to have a sitting animation and one that holds the reins."
//   - the wagon: pipeline/blender_numpy/wagon25.py (SK_W25_Wagon: its bed, bonnet, seat, tongue and trees on body / axle_f, four wheels on
//     their own bones), 969 wagon (brokenspire's Wagon25). A poseable mesh: each wheel turned by the distance its axle went over its radius
//     (the front pair by the front axle's, the rear by the rear's), the front axle (with the tongue and the trees) steered toward the horses;
//   - its way: list 24's cart's (RDList24g.cpp: the main road through the square, from beyond one edge to beyond the other, the crowd moved
//     aside and held, cleared from its box after the frame's last move, waiting for her and for townsfolk), weaving a little across the road
//     (WeaveAmp over WeaveLen): the horses lead along the weave, the front axle follows it, the rear axle trails behind the front at the
//     wheelbase (so the body turns and the front axle steers, as a wagon's does);
//   - the team: two of the pack's horses (brokenspire's HorseDef: its realistic horse, a bay and a grey) either side of the tongue, their
//     tails HitchGap before the singletrees, walking on the pack's walk at the wagon's speed (rate: speed over the clip's ground speed), on
//     an idle when it waits; each a collar on its neck bone (fitted to the neck by 969's measure) and two traces from its hooks to its
//     singletree's ends;
//   - the driver: a crowd look on the NPC pack's skeleton seated on the bench (her buttocks on its seat point: the clips' seat from her root),
//     on ReinsDrive while it moves and Reins while it waits; the reins drawn from her fists (each hand bone's rein socket) to each horse's bit;
//   - solid to her: boxes for the body (the bed, the bonnet, the wheels' hubs), the tongue and each horse (pawns only, never the camera).
// rd.Wagon25 0: list 24's ox cart again. GetWagon25Lines lists everything the test reads (884 wagon25).
#include "RD/RDCrowd24.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/AnimationAsset.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "HAL/IConsoleManager.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList25e, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDWagon25(TEXT("rd.Wagon25"), 1,
		TEXT("The covered wagon made in Blender, drawn by two horses and driven, in place of list 24's ox cart (1), or the ox cart (0)"));
	const FName RDL25eTag(TEXT("RDWagon25"));
	/** the steer's limit (deg) */
	constexpr float RDL25eSteerMax = 35.f;

	FVector RDL25eRight(const FVector& D) { return FVector(-D.Y, D.X, 0.f); }
	float RDL25eYaw(const FVector& D) { return FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)); }
	float RDL25eSmooth(float E0, float E1, float X) { const float T = FMath::Clamp((X - E0) / FMath::Max(E1 - E0, 1e-3f), 0.f, 1.f); return T * T * (3.f - 2.f * T); }

	/** a component of the crowd with no collision (its parts: the lines, the collars) */
	UStaticMeshComponent* RDL25eMesh(AActor* Owner, UStaticMesh* M, UMaterialInterface* Mat, USceneComponent* Parent, FName Socket)
	{
		if (!Owner || !M) return nullptr;
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Owner);
		C->SetStaticMesh(M);
		if (Mat) C->SetMaterial(0, Mat);
		C->SetMobility(EComponentMobility::Movable);
		C->SetupAttachment(Parent ? Parent : Owner->GetRootComponent(), Socket);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCanEverAffectNavigation(false);
		C->RegisterComponent();
		C->ComponentTags.Add(RDL25eTag);
		return C;
	}
	/** a hidden box that stops pawns (her) and nothing else (the camera passes) */
	UBoxComponent* RDL25eBox(AActor* Owner, const FVector& Extent)
	{
		UBoxComponent* B = NewObject<UBoxComponent>(Owner);
		B->SetupAttachment(Owner->GetRootComponent());
		B->SetMobility(EComponentMobility::Movable);
		B->SetBoxExtent(Extent, false);
		B->SetCollisionObjectType(ECC_WorldDynamic);
		B->SetCollisionResponseToAllChannels(ECR_Ignore);
		B->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
		B->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		B->SetCanEverAffectNavigation(false);
		B->SetHiddenInGame(true);
		B->RegisterComponent();
		B->ComponentTags.Add(RDL25eTag);
		return B;
	}
	/** a cylinder (the engine's: 100 tall, 50 round) laid from A to B, Radius thick */
	void RDL25eLay(UStaticMeshComponent* C, const FVector& A, const FVector& B, float Radius)
	{
		if (!C) return;
		const FVector D = B - A; const float L = D.Size();
		if (L < 1.f) { C->SetVisibility(false); return; }
		if (!C->IsVisible()) C->SetVisibility(true);
		C->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZ(D / L).ToQuat(), (A + B) * 0.5f, FVector(Radius / 50.f, Radius / 50.f, L / 100.f)));
	}
	/** a line's two ends as laid (from its own transform: tests) */
	void RDL25eEnds(const UStaticMeshComponent* C, FVector& A, FVector& B)
	{
		const FTransform T = C ? C->GetComponentTransform() : FTransform::Identity;
		const FVector Z = T.GetRotation().GetUpVector() * T.GetScale3D().Z * 50.f;
		A = T.GetLocation() - Z; B = T.GetLocation() + Z;
	}
	/** a clip set only when it changes; its rate */
	void RDL25eClip(USkeletalMeshComponent* B, UAnimationAsset* A, float Rate)
	{
		if (!B || !A) return;
		const UAnimSingleNodeInstance* Si = B->GetSingleNodeInstance();
		if (!Si || Si->GetAnimationAsset() != A) B->PlayAnimation(A, true);
		B->SetPlayRate(Rate);
	}
	USkeletalMeshComponent* RDL25eSkinned(AActor* Owner, USkeletalMesh* M, USceneComponent* Parent)
	{
		USkeletalMeshComponent* B = NewObject<USkeletalMeshComponent>(Owner);
		B->SetSkeletalMeshAsset(M);
		B->SetupAttachment(Parent ? Parent : Owner->GetRootComponent());
		B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		B->SetCanEverAffectNavigation(false);
		B->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		// (one wagon at a time: its team and driver are posed drawn or not, so the reins and traces stay on them and the test reads them)
		B->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		B->RegisterComponent();
		B->ComponentTags.Add(RDL25eTag);
		return B;
	}
	FString RDL25eV(const FVector& V) { return FString::Printf(TEXT("%.1f|%.1f|%.1f"), V.X, V.Y, V.Z); }
}

// ================================================================================================ the generator's side
TArray<FString> ARDDungeonGenerator::GetWagon25Lines() const
{
	if (const ARDCrowd24* C = Crowd24.Get()) return C->Wagon25Lines();
	return { FString::Printf(TEXT("wagons|none|%d|%d"), CVarRDWagon25.GetValueOnGameThread(), Wagon25.Mesh ? 1 : 0) };
}

bool ARDDungeonGenerator::ForceWagon25() { return Crowd24 && Crowd24->Wagon25Want() && Crowd24->ForceCart24(); }

void ARDDungeonGenerator::HoldWagon25(bool bHold) { if (Crowd24) Crowd24->bWagon25Hold = bHold; }

// ================================================================================================ made
bool ARDCrowd24::Wagon25Want() const
{
	const ARDDungeonGenerator* G = Gen.Get();
	if (!G || CVarRDWagon25.GetValueOnGameThread() == 0) return false;
	const FRDWagon25& W = G->Wagon25;
	return W.Mesh && G->HorseDef.Mesh && G->HorseDef.Walk && W.WheelBones.Num() == 4 && W.WheelRadius.Num() == 4 && W.Singletrees.Num() == 4;
}

bool ARDCrowd24::ShopWagon25(float Now)
{
	ARDDungeonGenerator* G = Gen.Get(); ARDSection* S = Section.Get();
	if (!G || !S || !bMain24 || ShopCity24 == 1 || !Wagon25Want()) return false;
	const FRDWagon25& W = G->Wagon25;
	const FRDHorseDef& Hd = G->HorseDef;
	const uint32 Salt = (uint32)CartsMade24 * 31u + (uint32)ShopCounter24++;
	const FVector Her = ShopHer24;
	// (its size along its way from its middle: the body's box behind, the team before)
	const float SingleX = W.Singletrees[0].X;
	const float HorseX = SingleX + W.HitchGap + W.HorseBack;
	const float PairHalf = FMath::Max(W.PairHalf, W.HorseHalfW + 14.f);
	const float HalfL = FMath::Max(-(W.BodyBoxCentre.X - W.BodyBoxHalf.X), W.BodyBoxCentre.X + W.BodyBoxHalf.X);
	for (int32 Try = 0; Try < 2; ++Try)
	{
		const float Sg = ((ShopHash24(0x250u, Salt) + Try) & 1u) ? 1.f : -1.f;
		const FVector Dir = MainDir24 * Sg;
		const FVector E0 = MainA24 + MainDir24 * (Sg > 0.f ? MainIn24 : MainOut24), E1 = MainA24 + MainDir24 * (Sg > 0.f ? MainOut24 : MainIn24);
		const float Rb = ShopReach24(E0, -Dir, 1800.f), Rf = ShopReach24(E1, Dir, 1800.f);
		const FVector A = E0 - Dir * Rb, B = E1 + Dir * Rf;
		// (not made under her eyes, nor on another cart, nor on anyone: its whole length from where it starts)
		if (FVector::Dist2D(A, Her) < 1500.f) continue;
		bool bNear = false;
		for (const FRDShopCart24& O : Carts24) if (!O.bDone && FVector::Dist2D(O.Pos, A) < 1800.f) bNear = true;
		for (const FRDCrowdMember24& M : Members)
		{
			const FVector D = M.Pos - A; const float Al = FVector::DotProduct(D, Dir), Ac = FVector::DotProduct(D, RDL25eRight(Dir));
			if (Al > -HalfL - 100.f && Al < HorseX + W.HorseFront + 200.f && FMath::Abs(Ac) < 300.f) bNear = true;
		}
		if (bNear) continue;
		FRDShopCart24 C;
		C.bWagon25 = true;
		C.Id = CartsMade24; C.A = FVector(A.X, A.Y, 0.f); C.Dir = Dir; C.Len = FVector::Dist2D(A, B); C.S = 0.f;
		C.Speed = W.Speed * FMath::Lerp(0.9f, 1.08f, ShopU24(0x251u, Salt));
		C.AnimalDef = -1;
		C.ClipSpeed = FMath::Max(Hd.WalkClipSpeed, 10.f);
		C.HalfL = HalfL;
		C.HalfW = FMath::Max(W.BodyBoxHalf.Y, PairHalf + W.HorseHalfW) + W.WeaveAmp;
		C.AnimalHalf = 40.f;
		C.Front = HorseX + W.HorseFront;
		FRDWagonRig25& R = C.Rig25;
		// ---- the wagon: a poseable mesh (its bones set each frame), its reference pose's component-space transforms
		UPoseableMeshComponent* P = NewObject<UPoseableMeshComponent>(this);
		P->SetSkinnedAssetAndUpdate(W.Mesh);
		P->SetupAttachment(RootComponent);
		P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		P->SetCanEverAffectNavigation(false);
		P->RegisterComponent();
		P->ComponentTags.Add(RDL25eTag);
		R.Wagon = P;
		const FReferenceSkeleton& Rs = W.Mesh->GetRefSkeleton();
		TArray<FName> Bones = W.WheelBones; Bones.Add(W.AxleBone);
		for (const FName& Bn : Bones)
		{
			const int32 Bi = Rs.FindBoneIndex(Bn);
			if (Bi == INDEX_NONE) { ShopMissing24.AddUnique(FString::Printf(TEXT("the wagon has no bone %s"), *Bn.ToString())); P->DestroyComponent(); return false; }
			FTransform Cs = FTransform::Identity;          // (the bone's reference pose composed up its parents)
			for (int32 Ix = Bi; Ix != INDEX_NONE; Ix = Rs.GetParentIndex(Ix)) Cs = Cs * Rs.GetRefBonePose()[Ix];
			R.RefCs.Add(Cs);
		}
		// ---- the team: the pack's horse twice (a bay and a grey), a collar on each neck
		for (int32 K = 0; K < 2; ++K)
		{
			USkeletalMeshComponent* H = RDL25eSkinned(this, (K == 1 && Hd.MeshB) ? Hd.MeshB.Get() : Hd.Mesh.Get(), nullptr);
			UMaterialInterface* Coat = K == 0 ? Hd.CoatA.Get() : (Hd.CoatB ? Hd.CoatB.Get() : Hd.CoatA.Get());
			UMaterialInterface* Hair = K == 0 ? Hd.HairA.Get() : (Hd.HairB ? Hd.HairB.Get() : Hd.HairA.Get());
			if (Coat && Hd.CoatSlot >= 0 && Hd.CoatSlot < H->GetNumMaterials()) H->SetMaterial(Hd.CoatSlot, Coat);
			if (Hair && Hd.HairSlot >= 0 && Hd.HairSlot < H->GetNumMaterials()) H->SetMaterial(Hd.HairSlot, Hair);
			H->PlayAnimation(Hd.Walk, true);
			H->SetPosition(ShopU24(0x252u + K, Salt) * 1.2f, false);          // (the two not in step)
			R.Horses.Add(H);
			UStaticMeshComponent* Cl = nullptr;
			if (W.Collar && !W.CollarBone.IsNone() && H->GetBoneIndex(W.CollarBone) != INDEX_NONE)
			{
				Cl = RDL25eMesh(this, W.Collar, nullptr, H, W.CollarBone);
				if (Cl) Cl->SetRelativeTransform(W.CollarXf);
			}
			else ShopMissing24.AddUnique(TEXT("no collar on the horse (969 wagon's CollarBone)"));
			R.Collars.Add(Cl);
		}
		// ---- the driver: a crowd look on the clips' skeleton (the city's first, else any of them)
		TArray<int32> Ok;
		for (int32 L : Looks) if (G->CrowdLooks24.IsValidIndex(L) && W.DriverLooks.Contains(G->CrowdLooks24[L].Name) && G->CrowdLooks24[L].Mesh) Ok.Add(L);
		if (Ok.Num() == 0) for (int32 L = 0; L < G->CrowdLooks24.Num(); ++L) if (W.DriverLooks.Contains(G->CrowdLooks24[L].Name) && G->CrowdLooks24[L].Mesh) Ok.Add(L);
		if (Ok.Num() > 0 && W.DriverIdle && W.DriverDrive)
		{
			R.Look = Ok[(int32)(ShopHash24(0x253u, Salt) % (uint32)Ok.Num())];
			const FRDCrowdLook24& L = G->CrowdLooks24[R.Look];
			USkeletalMeshComponent* D = RDL25eSkinned(this, L.Mesh, nullptr);
			D->SetRelativeScale3D(FVector(L.Scale));
			for (USkeletalMesh* Pm : L.Parts)
			{
				if (!Pm) { R.DriverParts.Add(nullptr); continue; }
				USkeletalMeshComponent* Pc = NewObject<USkeletalMeshComponent>(this);
				Pc->SetSkeletalMeshAsset(Pm);
				Pc->SetupAttachment(D);
				Pc->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				Pc->SetCanEverAffectNavigation(false);
				Pc->RegisterComponent();
				Pc->SetLeaderPoseComponent(D);
				Pc->ComponentTags.Add(RDL25eTag);
				R.DriverParts.Add(Pc);
			}
			for (const FRDMatSwap21& Sw : L.Swaps)
			{
				USkeletalMeshComponent* Pc = Sw.Part < 0 ? D : R.DriverParts.IsValidIndex(Sw.Part) ? R.DriverParts[Sw.Part].Get() : nullptr;
				if (Pc && Sw.Material && Sw.Slot >= 0 && Sw.Slot < Pc->GetNumMaterials()) Pc->SetMaterial(Sw.Slot, Sw.Material);
			}
			D->PlayAnimation(W.DriverDrive, true);
			R.Driver = D;
		}
		else ShopMissing24.AddUnique(TEXT("no driver (969 wagon's DriverLooks and clips)"));
		// ---- the lines: four reins, then each horse's two traces (the generator's cylinder, 927's)
		UMaterialInterface* LineMat = W.LineMaterial ? W.LineMaterial.Get() : G->ReinsMaterial.Get();
		if (G->ReinsMesh) for (int32 K = 0; K < 8; ++K) R.Lines.Add(RDL25eMesh(this, G->ReinsMesh, LineMat, nullptr, NAME_None));
		else ShopMissing24.AddUnique(TEXT("no ReinsMesh (927 horse): no reins or traces drawn"));
		// ---- solid to her: the body's box, the tongue's, each horse's
		R.Boxes.Add(RDL25eBox(this, W.BodyBoxHalf));
		R.Boxes.Add(RDL25eBox(this, FVector((W.TongueToX - W.TongueFromX) * 0.5f, W.TongueHalfY, W.TongueTopZ * 0.5f)));
		for (int32 K = 0; K < 2; ++K) R.Boxes.Add(RDL25eBox(this, FVector((W.HorseFront + W.HorseBack) * 0.5f, W.HorseHalfW, W.HorseHeight * 0.5f)));
		C.Pos = C.A;
		Carts24.Add(C);
		++CartsMade24; ++Wagons25;
		ShopTickCart24(Carts24.Last(), 0.f, Now);
		UE_LOG(LogRDList25e, Log, TEXT("RDWAGON25 a covered wagon along the main road, %.0f m at %.0f cm/s (its middle to the team's noses %.0f cm, half wide %.0f), driver %s"),
			C.Len / 100.f, C.Speed, C.Front, C.HalfW, G->CrowdLooks24.IsValidIndex(C.Rig25.Look) ? *G->CrowdLooks24[C.Rig25.Look].Name.ToString() : TEXT("none"));
		return true;
	}
	return false;
}

void ARDCrowd24::Wagon25Free(FRDShopCart24& C)
{
	FRDWagonRig25& R = C.Rig25;
	TArray<UPrimitiveComponent*> All;
	All.Add(R.Wagon.Get()); All.Add(R.Driver.Get());
	for (auto& X : R.Horses) All.Add(X.Get());
	for (auto& X : R.Collars) All.Add(X.Get());
	for (auto& X : R.DriverParts) All.Add(X.Get());
	for (auto& X : R.Lines) All.Add(X.Get());
	for (auto& X : R.Boxes) All.Add(X.Get());
	for (UPrimitiveComponent* X : All) if (X) X->DestroyComponent();
	R = FRDWagonRig25();
}

// ================================================================================================ every frame: placed
void ARDCrowd24::Wagon25Place(FRDShopCart24& C, float Dt, bool bMoving)
{
	ARDDungeonGenerator* G = Gen.Get(); ARDSection* S = Section.Get();
	FRDWagonRig25& R = C.Rig25;
	if (!G || !S || !R.Wagon) return;
	const FRDWagon25& W = G->Wagon25;
	const FRDHorseDef& Hd = G->HorseDef;
	const FVector Rt = RDL25eRight(C.Dir);
	// (the way: the road's line, weaving across it, the weave eased in and out over its ends)
	auto Path = [&](float Sx)
	{
		const float Ramp = RDL25eSmooth(0.f, 600.f, Sx) * RDL25eSmooth(0.f, 600.f, C.Len - Sx);
		const float Wv = W.WeaveAmp * FMath::Sin(2.f * PI * Sx / FMath::Max(W.WeaveLen, 100.f)) * Ramp;
		FVector P = C.A + C.Dir * Sx + Rt * Wv; P.Z = S->CrowdGroundZ24(FVector2D(P)); return P;
	};
	const float SingleX = W.Singletrees[0].X;
	const float HorseX = SingleX + W.HitchGap + W.HorseBack;
	const float PairHalf = FMath::Max(W.PairHalf, W.HorseHalfW + 14.f);
	const float WB = FMath::Max(W.FrontAxleX - W.RearAxleX, 50.f);
	// ---- the axles: the front on the way, the rear trailing it at the wheelbase
	const FVector Fp = Path(C.S + W.FrontAxleX), Hc = Path(C.S + HorseX);
	FVector Rp;
	if (!R.bInit) { Rp = Path(C.S + W.RearAxleX); R.Front = Fp; R.Rear = Rp; R.bInit = true; }
	else
	{
		FVector Back = Fp - R.Rear; Back.Z = 0.f;
		Rp = Fp - Back.GetSafeNormal() * WB; Rp.Z = S->CrowdGroundZ24(FVector2D(Rp));
	}
	const float DF = FVector::Dist2D(Fp, R.Front), DR = FVector::Dist2D(Rp, R.Rear);
	for (int32 K = 0; K < 4; ++K)
	{
		const float Rad = FMath::Max(W.WheelRadius[K], 5.f);
		R.Roll[K] = FMath::Fmod(R.Roll[K] + (K < 2 ? DF : DR) / Rad, 2.f * PI);
	}
	R.Front = Fp; R.Rear = Rp;
	FVector BodyDir = Fp - Rp; BodyDir.Z = 0.f; BodyDir = BodyDir.GetSafeNormal();
	if (BodyDir.IsNearlyZero()) BodyDir = C.Dir;
	R.BodyYaw = RDL25eYaw(BodyDir);
	FVector Origin = Rp - BodyDir * W.RearAxleX; Origin.Z = S->CrowdGroundZ24(FVector2D(Origin));
	R.BodyXf = FTransform(FRotator(0.f, R.BodyYaw, 0.f), Origin);
	FVector Tongue = Hc - Fp; Tongue.Z = 0.f;
	R.Steer = FMath::Clamp(FMath::FindDeltaAngleDegrees(R.BodyYaw, RDL25eYaw(Tongue)), -RDL25eSteerMax, RDL25eSteerMax);
	R.SteerMax = FMath::Max(R.SteerMax, FMath::Abs(R.Steer));
	FVector HDir = Path(C.S + HorseX + 60.f) - Path(C.S + HorseX - 60.f); HDir.Z = 0.f; HDir = HDir.GetSafeNormal();
	if (HDir.IsNearlyZero()) HDir = C.Dir;
	R.HorseYaw = RDL25eYaw(HDir);
	// ---- the wagon's bones: the front axle steered about its king pin, each wheel rolled about its axle (UE +Y: its top toward +X)
	R.Wagon->SetWorldTransform(R.BodyXf);
	const FQuat Qs(FVector::UpVector, FMath::DegreesToRadians(R.Steer));
	const FVector Pv = W.AxlePivot;
	{
		const FTransform& Ra = R.RefCs[4];
		R.Wagon->SetBoneTransformByName(W.AxleBone, FTransform(Qs * Ra.GetRotation(), Pv + Qs.RotateVector(Ra.GetLocation() - Pv), Ra.GetScale3D()), EBoneSpaces::ComponentSpace);
	}
	for (int32 K = 0; K < 4; ++K)
	{
		const FTransform& Rw = R.RefCs[K];
		const FQuat Qr(FVector(0.f, 1.f, 0.f), R.Roll[K]);
		const FTransform X = K < 2 ? FTransform(Qs * Qr * Rw.GetRotation(), Pv + Qs.RotateVector(Rw.GetLocation() - Pv), Rw.GetScale3D())
			: FTransform(Qr * Rw.GetRotation(), Rw.GetLocation(), Rw.GetScale3D());
		R.Wagon->SetBoneTransformByName(W.WheelBones[K], X, EBoneSpaces::ComponentSpace);
	}
	// ---- the team, either side of the tongue, at the wagon's pace
	const FVector HRt = RDL25eRight(HDir);
	for (int32 K = 0; K < R.Horses.Num(); ++K)
	{
		USkeletalMeshComponent* H = R.Horses[K];
		if (!H) continue;
		FVector Hp = Hc + HRt * (K == 0 ? -PairHalf : PairHalf); Hp.Z = S->CrowdGroundZ24(FVector2D(Hp));
		H->SetWorldLocationAndRotation(Hp, FRotator(0.f, R.HorseYaw + Hd.MeshYaw, 0.f));
		UAnimationAsset* Idle = Hd.Idle ? (UAnimationAsset*)Hd.Idle.Get() : (Hd.Idles.Num() > 0 ? (UAnimationAsset*)Hd.Idles[0].Get() : nullptr);
		if (bMoving || !Idle) RDL25eClip(H, Hd.Walk, FMath::Clamp(C.Speed / FMath::Max(Hd.WalkClipSpeed, 10.f), 0.3f, 2.f));
		else RDL25eClip(H, Idle, 1.f);
		if (R.Boxes.IsValidIndex(2 + K) && R.Boxes[2 + K])
			R.Boxes[2 + K]->SetWorldLocationAndRotation(Hp + HDir * ((W.HorseFront - W.HorseBack) * 0.5f) + FVector(0.f, 0.f, W.HorseHeight * 0.5f), FRotator(0.f, R.HorseYaw, 0.f));
	}
	// ---- the colliders of the body and the tongue
	if (R.Boxes.IsValidIndex(0) && R.Boxes[0]) R.Boxes[0]->SetWorldLocationAndRotation(R.BodyXf.TransformPosition(W.BodyBoxCentre), R.BodyXf.GetRotation());
	if (R.Boxes.IsValidIndex(1) && R.Boxes[1])
	{
		const FVector Tc = Pv + Qs.RotateVector(FVector((W.TongueFromX + W.TongueToX) * 0.5f, 0.f, W.TongueTopZ * 0.5f) - Pv);
		R.Boxes[1]->SetWorldLocationAndRotation(R.BodyXf.TransformPosition(Tc), FRotator(0.f, R.BodyYaw + R.Steer, 0.f));
	}
	// ---- the driver on the bench (her buttocks on its seat point), driving or holding the reins
	if (USkeletalMeshComponent* D = R.Driver)
	{
		const FRDCrowdLook24* L = G->CrowdLooks24.IsValidIndex(R.Look) ? &G->CrowdLooks24[R.Look] : nullptr;
		const float Sc = L ? L->Scale : 1.f;
		const FVector Root = R.BodyXf.TransformPosition(W.SeatPoint - FVector(W.DriverSeatFwd * Sc, 0.f, W.DriverSeatUp * Sc));
		D->SetWorldLocationAndRotation(Root + FVector(0.f, 0.f, L ? L->MeshZ : 0.f), FRotator(0.f, R.BodyYaw + (L ? L->MeshYaw : -90.f), 0.f));
		RDL25eClip(D, bMoving ? W.DriverDrive.Get() : W.DriverIdle.Get(), 1.f);
	}
	// ---- the reins from her fists to the bits, the traces from the collars' hooks to the singletrees' ends
	if (R.Lines.Num() == 8)
	{
		const bool bFists = R.Driver && R.Driver->GetBoneIndex(TEXT("hand_l")) != INDEX_NONE && R.Driver->GetBoneIndex(TEXT("hand_r")) != INDEX_NONE;
		const FVector FL = bFists ? (W.ReinSocketL * R.Driver->GetSocketTransform(TEXT("hand_l"))).GetLocation() : FVector::ZeroVector;
		const FVector FR = bFists ? (W.ReinSocketR * R.Driver->GetSocketTransform(TEXT("hand_r"))).GetLocation() : FVector::ZeroVector;
		for (int32 K = 0; K < 2 && K < R.Horses.Num(); ++K)
		{
			USkeletalMeshComponent* H = R.Horses[K];
			const bool bBit = bFists && H && !W.BitBone.IsNone() && H->GetBoneIndex(W.BitBone) != INDEX_NONE;
			if (bBit)
			{
				const FTransform Hb = H->GetSocketTransform(W.BitBone);
				RDL25eLay(R.Lines[K], FL, Hb.TransformPosition(W.BitL), 0.6f);
				RDL25eLay(R.Lines[2 + K], FR, Hb.TransformPosition(W.BitR), 0.6f);
			}
			else { if (R.Lines[K]) R.Lines[K]->SetVisibility(false); if (R.Lines[2 + K]) R.Lines[2 + K]->SetVisibility(false); }
			UStaticMeshComponent* Cl = R.Collars.IsValidIndex(K) ? R.Collars[K].Get() : nullptr;
			if (Cl)
			{
				const FTransform Ct = Cl->GetComponentTransform();
				FVector E0 = W.Singletrees[2 * K], E1 = W.Singletrees[2 * K + 1];
				if (E0.Y > E1.Y) Swap(E0, E1);          // (the left end to the left hook)
				auto End = [&](const FVector& E) { return R.BodyXf.TransformPosition(Pv + Qs.RotateVector(E - Pv)); };
				RDL25eLay(R.Lines[4 + 2 * K], Ct.TransformPosition(W.CollarHookL), End(E0), 1.2f);
				RDL25eLay(R.Lines[5 + 2 * K], Ct.TransformPosition(W.CollarHookR), End(E1), 1.2f);
			}
		}
	}
	(void)Dt;
}

// ================================================================================================ tests
TArray<FString> ARDCrowd24::Wagon25Lines() const
{
	TArray<FString> Out;
	const ARDDungeonGenerator* G = Gen.Get();
	if (!G) return Out;
	const FRDWagon25& W = G->Wagon25;
	Out.Add(FString::Printf(TEXT("wagons|%d|%d|%d|%d|%d|%s"), Wagons25, CVarRDWagon25.GetValueOnGameThread(), Wagon25Want() ? 1 : 0, bWagon25Hold ? 1 : 0, CartsMade24,
		*FString::Join(ShopMissing24, TEXT("; "))));
	for (const FRDShopCart24& C : Carts24)
	{
		if (!C.bWagon25) continue;
		const FRDWagonRig25& R = C.Rig25;
		const FVector O = R.BodyXf.GetLocation();
		Out.Add(FString::Printf(TEXT("wagon|%d|%s|%.2f|%.2f|%d|%s|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%d|%.0f|%d|%.1f|%.2f|%.0f|%.1f|%.1f"), C.Id, *RDL25eV(O), R.BodyYaw, R.Steer,
			C.Why.IsEmpty() ? 1 : 0, C.Why.IsEmpty() ? TEXT("-") : *C.Why, C.Moved, C.S, C.Len, C.HalfL, C.HalfW, C.Front, C.Pushed, C.MinGap > 1e8f ? -1.f : C.MinGap, C.Intruders,
			C.SpeedNow, R.SteerMax, C.Speed, C.Pos.X, C.Pos.Y));
		Out.Add(FString::Printf(TEXT("way|%d|%.1f|%.1f|%.1f|%.1f|%.1f"), C.Id, C.Pos.X, C.Pos.Y, C.Pos.Z, C.Dir.X, C.Dir.Y));
		// (each wheel's hub and its rim's mark where the mesh's bones stand now)
		for (int32 K = 0; K < W.WheelBones.Num() && R.Wagon; ++K)
		{
			const FName M = W.WheelMarks.IsValidIndex(K) ? W.WheelMarks[K] : NAME_None;
			const FVector Hub = R.Wagon->GetSocketLocation(W.WheelBones[K]);
			const FVector Mk = M.IsNone() ? FVector::ZeroVector : R.Wagon->GetSocketLocation(M);
			Out.Add(FString::Printf(TEXT("wheel|%d|%d|%s|%s|%s|%.1f|%.4f"), C.Id, K, *W.WheelBones[K].ToString(), *RDL25eV(Hub), *RDL25eV(Mk),
				W.WheelRadius.IsValidIndex(K) ? W.WheelRadius[K] : 0.f, R.Roll[K]));
		}
		for (int32 K = 0; K < R.Horses.Num(); ++K)
		{
			const USkeletalMeshComponent* H = R.Horses[K];
			if (!H) continue;
			const UAnimSingleNodeInstance* Si = H->GetSingleNodeInstance();
			const UAnimationAsset* A = Si ? Si->GetAnimationAsset() : nullptr;
			const FVector Bl = !W.BitBone.IsNone() && H->GetBoneIndex(W.BitBone) != INDEX_NONE ? H->GetSocketTransform(W.BitBone).TransformPosition(W.BitL) : FVector::ZeroVector;
			const FVector Cl = R.Collars.IsValidIndex(K) && R.Collars[K] ? R.Collars[K]->GetComponentLocation() : FVector::ZeroVector;
			Out.Add(FString::Printf(TEXT("horse|%d|%d|%s|%.1f|%s|%.3f|%.3f|%.1f|%.1f|%.1f|%.1f|%s|%s"), C.Id, K, *RDL25eV(H->GetComponentLocation()), R.HorseYaw,
				A ? *A->GetName() : TEXT("-"), Si ? Si->GetCurrentTime() : -1.f, Si ? Si->GetPlayRate() : 0.f, W.HorseBack, W.HorseFront, W.HorseHalfW, W.HorseHeight, *RDL25eV(Bl), *RDL25eV(Cl)));
		}
		if (const USkeletalMeshComponent* D = R.Driver)
		{
			const FRDCrowdLook24* L = G->CrowdLooks24.IsValidIndex(R.Look) ? &G->CrowdLooks24[R.Look] : nullptr;
			const float Sc = L ? L->Scale : 1.f;
			const UAnimSingleNodeInstance* Si = D->GetSingleNodeInstance();
			const UAnimationAsset* A = Si ? Si->GetAnimationAsset() : nullptr;
			// (her root and the clips' designed fists from it, in the wagon's frame: she faces its +X, her right is its +Y)
			const FVector RootL = W.SeatPoint - FVector(W.DriverSeatFwd * Sc, 0.f, W.DriverSeatUp * Sc);
			const FVector GL = R.BodyXf.TransformPosition(RootL + FVector(W.FistL.Y, W.FistL.X, W.FistL.Z) * Sc);
			const FVector GR = R.BodyXf.TransformPosition(RootL + FVector(W.FistR.Y, W.FistR.X, W.FistR.Z) * Sc);
			const FVector HL = (W.ReinSocketL * D->GetSocketTransform(TEXT("hand_l"))).GetLocation(), HR = (W.ReinSocketR * D->GetSocketTransform(TEXT("hand_r"))).GetLocation();
			Out.Add(FString::Printf(TEXT("driver|%d|%s|%s|%.3f|%s|%s|%s|%s|%s|%s|%s|%.1f|%.1f"), C.Id, L ? *L->Name.ToString() : TEXT("-"), A ? *A->GetName() : TEXT("-"),
				Si ? Si->GetCurrentTime() : -1.f, *RDL25eV(D->GetSocketLocation(TEXT("pelvis"))), *RDL25eV(HL), *RDL25eV(HR), *RDL25eV(R.BodyXf.TransformPosition(W.SeatPoint)),
				*RDL25eV(GL), *RDL25eV(GR), *RDL25eV(R.BodyXf.TransformPosition(RootL)), W.DriverPelvisUp - W.DriverSeatUp, Sc));
		}
		for (int32 K = 0; K < R.Lines.Num(); ++K)
		{
			FVector A, B; RDL25eEnds(R.Lines[K], A, B);
			Out.Add(FString::Printf(TEXT("line|%d|%d|%d|%s|%s"), C.Id, K, R.Lines[K] && R.Lines[K]->IsVisible() ? 1 : 0, *RDL25eV(A), *RDL25eV(B)));
		}
		for (int32 K = 0; K < R.Boxes.Num(); ++K)
		{
			const UBoxComponent* B = R.Boxes[K];
			if (!B) continue;
			Out.Add(FString::Printf(TEXT("box|%d|%d|%s|%s|%.1f|%d"), C.Id, K, *RDL25eV(B->GetComponentLocation()), *RDL25eV(B->GetScaledBoxExtent()), B->GetComponentRotation().Yaw,
				B->GetCollisionEnabled() != ECollisionEnabled::NoCollision ? 1 : 0));
		}
	}
	return Out;
}
