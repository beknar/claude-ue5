// The user's list of 2026-12-17 (docs/improvements29.txt; its plan docs/improvements29_plan.md), PR 20: one special mechanic per structure
// kind. Every one of the wilds' 34 structure kinds (SourceArt/wilderness/sites12.json) is given one of five mechanics by
// SourceArt/list29/mechanics29.json (978 mechanics writes its table onto the generator's Mechanics29): the levers, the trap gauntlet (this
// file), the waves, the climb and the timed escape (RDList29q.cpp). The mechanic is laid with its structure (LayWildSite's end, after
// everything the structure's own streams draw: the structure is the same with it and without it) from streams of the site's id of its own
// (0x2920...), its state for good under WildKilled's (15 << 40) + id x 8 + n (n 0: the levers solved, 1: the ward held).
//  - The levers: 3 to 5 of Brokenspire's levers (Town.LeverPost / Town.LeverArm) round the chest toward the structure's middle, each beside
//    a stone tablet with as many lit studs as its place in the order; the chest caged (F says so) until they are pulled in that order. A
//    wrong pull throws them all back and a dart flies from the cage at her.
//  - The gauntlet: a lane of trap plates from the gauntlet's start to the chest (the clearest of sixteen ways out of the chest, toward the
//    structure's middle first): darts across the lane, a blade swinging across it, a jet of fire, a block crashing down. Each springs when
//    her feet come within reach of its plate, is set again after a few seconds, and while it springs its meshes are drawn over in the
//    dungeon traps' red outline, a red ring lies round it and a red light shines over it (rd.MechFlash29 s), and its effect plays (the
//    review's first finding: judged by being seen, by day and at night).
// rd.Mechanics29 0: none laid, the structures exactly as before.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "RD/RDCombat.h"
#include "RD/RDGameInstance.h"
#include "RD/RDSection.h"
#include "RD/RDMistward.h"
#include "ProceduralMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "HAL/IConsoleManager.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList29p, Log, All);

static TAutoConsoleVariable<int32> CVarRDL29pMechanics(TEXT("rd.Mechanics29"), 1,
	TEXT("The list of 2026-12-17, PR 20: 1 = every wild structure laid with its kind's special mechanic (levers, a trap gauntlet, waves, a climb, a timed escape: SourceArt/list29/mechanics29.json); 0 = none, the structures as before (read as a structure is laid; wild_drop_all lays them again)"));
static TAutoConsoleVariable<float> CVarRDL29pFlash(TEXT("rd.MechFlash29"), 1.5f,
	TEXT("The list of 2026-12-17, PR 20: how long a gauntlet's trap shows its red outline, ring and light after it springs (s)"));

// (a structure's mechanic's saved keys; a lever's reach (cm) and its stand out from it; the arms' throw (degrees) and speed (a second))
static constexpr int64 RDL29pKeys = 15LL << 40;
static constexpr float RDL29pLeverReach = 170.f, RDL29pLeverStand = 120.f, RDL29pThrow = 80.f, RDL29pArmSpeed = 4.f;

bool ARDDungeonGenerator::MechOn29()
{
	return CVarRDL29pMechanics.GetValueOnGameThread() != 0;
}

int64 ARDDungeonGenerator::MechKey29(int32 SiteId, int32 N)
{
	return RDL29pKeys + (int64)(uint32)SiteId * 8 + N;
}

float ARDDungeonGenerator::MechNum29(const TMap<FString, FString>& Ps, const TCHAR* Name, float Def)
{
	const FString* V = Ps.Find(Name);
	return V && !V->IsEmpty() ? FCString::Atof(**V) : Def;
}

// ------------------------------------------------------------------------------------------------ the table
bool ARDDungeonGenerator::MechParams29(const FString& SiteKind, FString& Mech, TMap<FString, FString>& Ps) const
{
	Mech.Reset(); Ps.Reset();
	TMap<FString, FString> Own;
	auto Kv = [](const FString& Text, TMap<FString, FString>& To)
	{
		TArray<FString> Bits; Text.ParseIntoArray(Bits, TEXT(";"), true);
		for (const FString& Pt : Bits) { FString Ka, Va; if (Pt.Split(TEXT("="), &Ka, &Va)) To.Add(Ka.TrimStartAndEnd(), Va.TrimStartAndEnd()); }
	};
	for (const FString& Ln : Mechanics29)
	{
		TArray<FString> F; Ln.ParseIntoArray(F, TEXT("|"), false);
		if (F.Num() >= 3 && F[0] == TEXT("kind") && F[1] == SiteKind) { Mech = F[2]; if (F.Num() > 3) Kv(F[3], Own); break; }
	}
	if (Mech.IsEmpty()) return false;
	for (const FString& Ln : Mechanics29)
	{
		TArray<FString> F; Ln.ParseIntoArray(F, TEXT("|"), false);
		if (F.Num() >= 3 && F[0] == TEXT("mech") && F[1] == Mech) { Kv(F[2], Ps); break; }
	}
	for (const TPair<FString, FString>& O : Own) Ps.Add(O.Key, O.Value);
	return true;
}

FName ARDDungeonGenerator::MechSound29(const TCHAR* Use) const
{
	for (const FString& Ln : Mechanics29)
	{
		TArray<FString> F; Ln.ParseIntoArray(F, TEXT("|"), false);
		if (F.Num() >= 3 && F[0] == TEXT("sound") && F[1] == Use) return FName(*F[2]);
	}
	return NAME_None;
}

FString ARDDungeonGenerator::MechOfKind29(const FString& SiteKind) const
{
	if (!MechOn29()) return FString();
	FString Mc; TMap<FString, FString> Ps;
	return MechParams29(SiteKind, Mc, Ps) ? Mc : FString();
}

ARDDungeonGenerator::FRDMech29* ARDDungeonGenerator::MechOf29(int32 SiteId)
{
	return Mechs29.FindByPredicate([SiteId](const FRDMech29& X) { return X.Site == SiteId; });
}

// ------------------------------------------------------------------------------------------------ laying its parts
UStaticMeshComponent* ARDDungeonGenerator::MechBoxComp29(ARDWildChunk* C, FRDMech29& Mc, UStaticMesh* Ms, const FVector& Centre, const FRotator& Rot, const FVector& SizeCm, bool bCollide, bool bShown, USceneComponent* Parent)
{
	// (the mesh's own box fitted into a box of SizeCm about Centre, turned by Rot (a size 0 keeps the mesh's own along that axis at the scale
	// of the largest given; only X given: its longest side that long, a uniform scale))
	if (!C || !C->Ground || !Ms) return nullptr;
	const FBox Mb = Ms->GetBoundingBox();
	const FVector Ext = Mb.GetSize().ComponentMax(FVector(1.0));
	FVector Sc(SizeCm.X / Ext.X, SizeCm.Y / Ext.Y, SizeCm.Z / Ext.Z);
	if (SizeCm.Y <= 0.0 && SizeCm.Z <= 0.0) Sc = FVector(SizeCm.X / Ext.GetMax());
	const double Big = FMath::Max3(Sc.X, Sc.Y, Sc.Z);
	if (SizeCm.X <= 0.0) Sc.X = Big;
	if (SizeCm.Y <= 0.0) Sc.Y = Big;
	if (SizeCm.Z <= 0.0) Sc.Z = Big;
	const FVector Loc = Centre - Rot.RotateVector(Mb.GetCenter() * Sc);
	if (!RDLaySane23(Loc, Sc)) return nullptr;
	UStaticMeshComponent* Sm = NewObject<UStaticMeshComponent>(C);
	Sm->SetMobility(EComponentMobility::Movable);
	Sm->SetStaticMesh(Ms);
	Sm->SetupAttachment(Parent ? Parent : C->Ground.Get());
	if (!bCollide) Sm->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	else Sm->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	if (!bShown) { Sm->SetVisibility(false); Sm->SetHiddenInGame(true); Sm->SetCastShadow(false); }
	Sm->RegisterComponent();
	Sm->SetWorldTransform(FTransform(Rot, Loc, Sc));
	C->PlaceProps.Add(Sm);
	Mc.Made.Add(Sm);
	return Sm;
}

USceneComponent* ARDDungeonGenerator::MechPivot29(ARDWildChunk* C, FRDMech29& Mc, const FTransform& World)
{
	if (!C || !C->Ground) return nullptr;
	USceneComponent* Pv = NewObject<USceneComponent>(C);
	Pv->SetMobility(EComponentMobility::Movable);
	Pv->SetupAttachment(C->Ground.Get());
	Pv->RegisterComponent();
	Pv->SetWorldTransform(World);
	Mc.Made.Add(Pv);
	return Pv;
}

UNiagaraComponent* ARDDungeonGenerator::MechFx29(ARDWildChunk* C, FRDMech29& Mc, UNiagaraSystem* Sys, const FVector& At, float Scale, bool bOn)
{
	if (!C || !C->Ground || !Sys) return nullptr;
	UNiagaraComponent* Nc = NewObject<UNiagaraComponent>(C);
	Nc->SetAsset(Sys);
	Nc->SetAutoActivate(false);
	Nc->SetupAttachment(C->Ground.Get());
	Nc->RegisterComponent();
	Nc->SetWorldLocation(At);
	Nc->SetWorldScale3D(FVector(Scale));
	if (bOn) Nc->Activate(true);
	Mc.Made.Add(Nc);
	return Nc;
}

/** a mesh's rotation that lays its longest axis along +X (bAlongX) or up +Z */
static FRotator RDL29pLongest(const UStaticMesh* Ms, bool bAlongX)
{
	if (!Ms) return FRotator::ZeroRotator;
	const FVector E = Ms->GetBoundingBox().GetSize();
	const int32 Ax = E.X >= E.Y && E.X >= E.Z ? 0 : (E.Y >= E.Z ? 1 : 2);
	if (bAlongX) return Ax == 0 ? FRotator::ZeroRotator : (Ax == 1 ? FRotator(0.f, -90.f, 0.f) : FRotator(-90.f, 0.f, 0.f));
	return Ax == 2 ? FRotator::ZeroRotator : (Ax == 0 ? FRotator(90.f, 0.f, 0.f) : FRotator(0.f, 0.f, 90.f));
}

int32 ARDDungeonGenerator::MechChestIndex29(const FRDMech29& Mc) const
{
	const ARDWildChunk* C = Mc.Chunk.Get();
	if (!C) return -1;
	for (int32 I = 0; I < C->Doors.Num(); ++I) if (C->Doors[I].bBox && C->Doors[I].Key == Mc.BoxKey) return I;
	return -1;
}

void ARDDungeonGenerator::MechDrop29(FRDMech29& Mc)
{
	for (const TWeakObjectPtr<USceneComponent>& W : Mc.Made) if (USceneComponent* Sc = W.Get()) Sc->DestroyComponent();
	Mc.Made.Reset();
}

void ARDDungeonGenerator::LayMech29(ARDWildChunk* C, const FRDWildPlace& P, FName SiteKind, const FRuinLaid& Rec)
{
	if (!C || !Wild) return;
	for (FRDMech29& Old : Mechs29) if (Old.Site == P.Id) MechDrop29(Old);
	Mechs29.RemoveAll([&](const FRDMech29& X) { return X.Site == P.Id; });
	if (!MechOn29()) return;
	FString Mn; TMap<FString, FString> Ps;
	if (!MechParams29(SiteKind.ToString(), Mn, Ps)) return;
	FRDMech29 Mc;
	Mc.Site = P.Id; Mc.Tier = P.Tier; Mc.Kind = SiteKind; Mc.Ps = Ps; Mc.Chunk = C;
	Mc.Mech = Mn == TEXT("levers") ? 1 : Mn == TEXT("gauntlet") ? 2 : Mn == TEXT("waves") ? 3 : Mn == TEXT("climb") ? 4 : Mn == TEXT("escape") ? 5 : 0;
	if (Mc.Mech == 0) { UE_LOG(LogRDList29p, Warning, TEXT("RDMECH29 %s: no mechanic \"%s\""), *SiteKind.ToString(), *Mn); return; }
	// (its chest: the structure's first, (5 << 40) + id x 8 + n, laid by LayWildParts in this chunk)
	const int64 Base5 = (5LL << 40) + (int64)(uint32)P.Id * 8;
	for (const ARDWildChunk::FDoor& D : C->Doors)
		if (D.bBox && D.Key >= Base5 && D.Key < Base5 + 8 && (Mc.BoxKey < 0 || D.Key < Mc.BoxKey)) { Mc.BoxKey = D.Key; Mc.Chest = D.At; }
	if (Mc.BoxKey < 0) { UE_LOG(LogRDList29p, Log, TEXT("RDMECH29 %s (%s): no chest, nothing laid"), *P.Name, *SiteKind.ToString()); return; }
	Mc.Mid = FVector(P.At.X * 100.0, P.At.Y * 100.0, WildGroundZ(FVector(P.At.X * 100.0, P.At.Y * 100.0, 0.0)));
	const URDGameInstance* GI = URDGameInstance::Of(this);
	const bool bLooted = GI && GI->WildKilled.Contains(Mc.BoxKey);
	switch (Mc.Mech)
	{
	case 1: if (bLooted || (GI && GI->WildKilled.Contains(MechKey29(P.Id, 0)))) Mc.State = 1;          // (PR #298's review: a chest looted before the levers (an older save, the switch off) leaves them solved, not caged with every lever thrown)
		 LayMechLevers29(C, P, Rec, Mc, bLooted || Mc.State == 1); break;
	case 2: LayMechGauntlet29(C, P, Rec, Mc); break;
	case 3: if (bLooted || (GI && GI->WildKilled.Contains(MechKey29(P.Id, 1)))) Mc.State = 2; LayMechWaves29(C, P, Mc); break;
	case 4: LayMechClimb29(C, P, Rec, Mc); break;
	case 5: if (bLooted) Mc.State = 4; LayMechEscape29(C, P, Rec, Mc); break;
	default: break;
	}
	UE_LOG(LogRDList29p, Log, TEXT("RDMECH29 %s (%s, %d): %s laid, state %d, %d parts"), *P.Name, *SiteKind.ToString(), P.Id, *Mn, Mc.State, Mc.Made.Num());
	Mechs29.Add(MoveTemp(Mc));
}

/** the clearest of sixteen ways out of From (the first toward Toward when it is clear): the count of points every 1 m from 1.5 m to Len m
 *  inside a laid piece or on a step of more than 60 cm, least wins */
FVector ARDDungeonGenerator::MechClearWay29(const FRuinLaid& Rec, const FVector& From, const FVector& Toward, float LenM, float RadiusCm, int32& Bad) const
{
	FVector2D U0 = FVector2D(Toward - From);
	if (U0.SizeSquared() < 1.0) U0 = FVector2D(1.0, 0.0);
	U0.Normalize();
	const float A0 = FMath::Atan2(U0.Y, U0.X);
	FVector BestU(U0.X, U0.Y, 0.0); Bad = MAX_int32;
	for (int32 J = 0; J < 16; ++J)
	{
		const float A = A0 + FMath::DegreesToRadians(22.5f) * ((J + 1) / 2) * (J % 2 ? 1.f : -1.f);
		const FVector Uw(FMath::Cos(A), FMath::Sin(A), 0.0);
		int32 Nb = 0; double Zp = WildGroundZ(From);
		for (float Dm = 1.5f; Dm <= LenM + 0.01f; Dm += 1.f)
		{
			const FVector Q = From + Uw * (Dm * 100.0);
			const double Zq = WildGroundZ(Q);
			if (WildRuinInPiece(Rec, FVector(Q.X, Q.Y, Zq + 100.0), RadiusCm, 90.f)) ++Nb;
			if (FMath::Abs(Zq - Zp) > 60.0) ++Nb;
			Zp = Zq;
		}
		if (Nb < Bad) { Bad = Nb; BestU = Uw; }
		if (Bad == 0) break;
	}
	return BestU;
}

// ------------------------------------------------------------------------------------------------ the levers
void ARDDungeonGenerator::LayMechLevers29(ARDWildChunk* C, const FRDWildPlace& P, const FRuinLaid& Rec, FRDMech29& Mc, bool bOpen)
{
	const FRDPiece* Post = Piece(TEXT("Town.LeverPost"));
	const FRDPiece* ArmP = Piece(TEXT("Town.LeverArm"));
	if (!Post || !Post->Mesh || !ArmP || !ArmP->Mesh) { UE_LOG(LogRDList29p, Warning, TEXT("RDMECH29 no Town.LeverPost / Town.LeverArm: no levers")); return; }
	FRandomStream Rs((int32)FRDWildWorld::Hash(P.Id, 0x2920, Wild->Seed));
	int32 Nl = FMath::RoundToInt(MechNum29(Mc.Ps, TEXT("n"), 0.f));
	if (Nl < 3 || Nl > 5) Nl = 3 + Rs.RandRange(0, 2);
	else Rs.RandRange(0, 2);
	const float Ring = MechNum29(Mc.Ps, TEXT("ring_m"), 5.f) * 100.f;
	FVector2D Dm = FVector2D(Mc.Mid - Mc.Chest);
	if (Dm.SizeSquared() < 100.0 * 100.0) Dm = FVector2D(FMath::Cos(FMath::DegreesToRadians(P.Yaw)), FMath::Sin(FMath::DegreesToRadians(P.Yaw)));
	Dm.Normalize();
	const float A0 = FMath::Atan2(Dm.Y, Dm.X);
	// (the order: a shuffle of the levers by the site's own stream; a lever's mark is its place in it)
	TArray<int32> Ord; for (int32 I = 0; I < Nl; ++I) Ord.Add(I);
	for (int32 I = Nl - 1; I > 0; --I) Ord.Swap(I, Rs.RandRange(0, I));
	Mc.Order = Ord;
	const float PostH = FMath::Max((float)Post->Size.Z, 40.f);
	for (int32 I = 0; I < Nl; ++I)
	{
		// (on an arc toward the middle, 32 degrees apart; out to two rings further where a laid piece stands in the way)
		FVector Lb = FVector::ZeroVector; bool bFound = false;
		for (int32 Tr = 0; Tr < 9 && !bFound; ++Tr)
		{
			const float A = A0 + FMath::DegreesToRadians(32.f * (I - (Nl - 1) * 0.5f) + (Tr % 3 - 1) * 9.f);
			const float Rr = Ring + 150.f * (Tr / 3);
			const FVector Q = Mc.Chest + FVector(FMath::Cos(A), FMath::Sin(A), 0.0) * Rr;
			const FVector Qg(Q.X, Q.Y, WildGroundZ(Q));
			if (WildRuinInPiece(Rec, Qg + FVector(0, 0, 100), 70.f, 90.f)) continue;
			if (WildRuinInPiece(Rec, Qg + (Qg - Mc.Chest).GetSafeNormal2D() * RDL29pLeverStand + FVector(0, 0, 100), 40.f, 80.f)) continue;
			Lb = Qg; bFound = true;
		}
		if (!bFound)
		{
			const float A = A0 + FMath::DegreesToRadians(32.f * (I - (Nl - 1) * 0.5f));
			const FVector Q = Mc.Chest + FVector(FMath::Cos(A), FMath::Sin(A), 0.0) * Ring;
			Lb = FVector(Q.X, Q.Y, WildGroundZ(Q));
		}
		const FVector Outw = (Lb - Mc.Chest).GetSafeNormal2D();
		// (the post faces her as she stands outside it, the chest behind it; its arm thrown about its own Y)
		const FRotator Rt(0.f, Outw.Rotation().Yaw + 180.f, 0.f);
		FRDMech29::FLever Lv;
		Lv.At = Lb; Lv.Out = Outw;
		if (UStaticMeshComponent* Pm = NewObject<UStaticMeshComponent>(C))
		{
			Pm->SetMobility(EComponentMobility::Movable);
			Pm->SetStaticMesh(Post->Mesh);
			Pm->SetupAttachment(C->Ground.Get());
			Pm->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
			Pm->RegisterComponent();
			Pm->SetWorldTransform(Post->Adjust * FTransform(Rt, Lb));
			C->PlaceProps.Add(Pm); Mc.Made.Add(Pm);
		}
		if (USceneComponent* Ap = MechPivot29(C, Mc, FTransform(Rt, Lb + FVector(0, 0, PostH - 8.f))))
		{
			UStaticMeshComponent* Am = NewObject<UStaticMeshComponent>(C);
			Am->SetMobility(EComponentMobility::Movable);
			Am->SetStaticMesh(ArmP->Mesh);
			Am->SetupAttachment(Ap);
			Am->SetRelativeTransform(ArmP->Adjust);
			Am->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Am->RegisterComponent();
			C->PlaceProps.Add(Am); Mc.Made.Add(Am);
			Lv.Arm = Ap;
			Lv.Closed = Rt.Quaternion() * FQuat(FVector(0, 1, 0), FMath::DegreesToRadians(-40.f));
			Ap->SetWorldRotation(Lv.Closed);
			if (bOpen) { Lv.Alpha = Lv.Target = 1.f; Ap->SetWorldRotation(Lv.Closed * FQuat(FVector(0, 1, 0), FMath::DegreesToRadians(RDL29pThrow))); }
		}
		// (its mark: a stone tablet 1 m to its side with as many lit studs as its place in the order)
		const int32 Place = Ord.IndexOfByKey(I) + 1;
		Lv.Mark = Place;
		const FVector Side = FVector::CrossProduct(FVector::UpVector, Outw).GetSafeNormal();
		const FVector Tb = Lb + Side * 100.f;
		const FVector TbG(Tb.X, Tb.Y, WildGroundZ(Tb));
		const FRotator TbR(0.f, Outw.Rotation().Yaw, 0.f);
		MechBoxComp29(C, Mc, MechPlaque29, TbG + FVector(0, 0, 60.f), TbR, FVector(14.f, 70.f, 120.f), true, true);
		for (int32 K = 0; K < Place; ++K)
			if (UStaticMeshComponent* Pip = MechBoxComp29(C, Mc, MechPip29, TbG + Outw * 10.f + Side * ((K - (Place - 1) * 0.5f) * 15.f) + FVector(0, 0, 95.f), TbR, FVector(11.f, 11.f, 11.f), false, true))
			{
				Pip->SetCastShadow(false);
				if (MechPipMat29)
				{
					UMaterialInstanceDynamic* Md = UMaterialInstanceDynamic::Create(MechPipMat29, Pip);
					Md->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.35f, 0.75f, 1.f));
					Pip->SetMaterial(0, Md);
				}
			}
		Mc.Levers.Add(Lv);
	}
	// (the cage over the chest, solid, lifted 3 m once they are pulled in order)
	Mc.SealAt = Mc.Chest + FVector(0, 0, 90.f);
	if (USceneComponent* Sp = MechPivot29(C, Mc, FTransform(FRotator(0.f, P.Yaw, 0.f), Mc.SealAt)))
	{
		Mc.Seal = Sp;
		MechBoxComp29(C, Mc, MechCage29, Mc.SealAt, FRotator(0.f, P.Yaw, 0.f), FVector(190.f, 190.f, 180.f), false, true, Sp);
		if (UStaticMeshComponent* Cb = MechBoxComp29(C, Mc, MechBox29, Mc.SealAt, FRotator(0.f, P.Yaw, 0.f), FVector(190.f, 190.f, 180.f), true, false, Sp)) Mc.SealCol = Cb;
		if (bOpen) MechSealUp29(Mc, 1.f);
	}
}

void ARDDungeonGenerator::MechSealUp29(FRDMech29& Mc, float Lift)
{
	Mc.SealLift = FMath::Clamp(Lift, 0.f, 1.f);
	if (USceneComponent* Sp = Mc.Seal.Get()) Sp->SetWorldLocation(Mc.SealAt + FVector(0, 0, 320.f * Mc.SealLift));
	if (UStaticMeshComponent* Cb = Mc.SealCol.Get(); Cb && Mc.SealLift > 0.f) Cb->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ARDDungeonGenerator::MechDart29(FRDMech29& Mc, const FVector& From, const FVector& To, float Share, const FString& Msg)
{
	FRDMech29::FDart Dt;
	Dt.From = From; Dt.To = To; Dt.T0 = GetWorld()->GetTimeSeconds(); Dt.Share = Share; Dt.Msg = Msg;
	Dt.Dur = FMath::Clamp((float)FVector::Dist(From, To) / 2400.f, 0.15f, 0.6f);
	if (ARDWildChunk* C = Mc.Chunk.Get(); C && MechDartMesh29)
	{
		const FRotator Rt = (To - From).Rotation();
		if (UStaticMeshComponent* Dm = MechBoxComp29(C, Mc, MechDartMesh29, From, (FRotator(Rt.Quaternion() * RDL29pLongest(MechDartMesh29, true).Quaternion())), FVector(70.f, 0.f, 0.f), false, true))
		{
			// (a size of 0: the dart's other sides at its length's scale; the longest axis along the flight)
			Dm->SetCastShadow(false);
			Dt.Comp = Dm;
		}
	}
	Mc.Darts.Add(Dt);
	if (const FName Sn = MechSound29(TEXT("dart")); !Sn.IsNone()) PlaySoundAt(Sn, From);
}

void ARDDungeonGenerator::TickMechDarts29(FRDMech29& Mc, float Now)
{
	for (FRDMech29::FDart& Dt : Mc.Darts)
	{
		if (Dt.bDone) continue;
		const float U = FMath::Clamp((Now - Dt.T0) / FMath::Max(Dt.Dur, 0.05f), 0.f, 1.f);
		if (USceneComponent* Dc = Dt.Comp.Get())
		{
			// (the mesh's own box middle placed by MechBoxComp29: moved by the flight's step)
			const FVector Was = FMath::Lerp(Dt.From, Dt.To, Dt.U);
			Dc->AddWorldOffset(FMath::Lerp(Dt.From, Dt.To, U) - Was);
		}
		Dt.U = U;
		if (U < 1.f) continue;
		Dt.bDone = true;
		if (USceneComponent* Dc = Dt.Comp.Get()) Dc->DestroyComponent();
		if (Dt.Share > 0.f && PlayerCombat && !PlayerCombat->IsDead() && PlayerCombat->GetOwner())
			if (FVector::Dist(PlayerCombat->GetOwner()->GetActorLocation(), Dt.To) < 160.f)
			{
				PlayerCombat->HurtByTrap(Dt.Share, 0.2f, 1.f, Dt.Msg);
				++MechDartHits29;
				if (const FName Sn = MechSound29(TEXT("hit")); !Sn.IsNone()) PlaySoundAt(Sn, Dt.To);
			}
	}
	Mc.Darts.RemoveAll([](const FRDMech29::FDart& X) { return X.bDone; });
}

void ARDDungeonGenerator::TickMechLevers29(FRDMech29& Mc, float Dt, float Now)
{
	for (FRDMech29::FLever& Lv : Mc.Levers)
	{
		if (FMath::IsNearlyEqual(Lv.Alpha, Lv.Target)) continue;
		Lv.Alpha = FMath::FInterpConstantTo(Lv.Alpha, Lv.Target, Dt, RDL29pArmSpeed);
		if (USceneComponent* Ap = Lv.Arm.Get()) Ap->SetWorldRotation(Lv.Closed * FQuat(FVector(0, 1, 0), FMath::DegreesToRadians(RDL29pThrow * Lv.Alpha)));
	}
	// (a wrong pull: every arm thrown back once the dart has flown)
	if (Mc.ResetAt > 0.f && Now >= Mc.ResetAt)
	{
		Mc.ResetAt = -1.f;
		for (FRDMech29::FLever& Lv : Mc.Levers) Lv.Target = 0.f;
	}
	if (Mc.State == 1 && Mc.SealLift < 1.f) MechSealUp29(Mc, Mc.SealLift + Dt / 1.5f);
}

FString ARDDungeonGenerator::MechPullLever29(FRDMech29& Mc, int32 Index)
{
	if (!Mc.Levers.IsValidIndex(Index) || !PlayerCombat) return FString();
	FRDMech29::FLever& Lv = Mc.Levers[Index];
	if (Mc.State == 1) { PlayerCombat->ShowMessage(TEXT("The cage is already open")); return TEXT("lever29"); }
	if (Mc.ResetAt > 0.f) { PlayerCombat->ShowMessage(TEXT("The levers are still springing back")); return TEXT("lever29"); }
	if (Lv.Target > 0.5f) { PlayerCombat->ShowMessage(TEXT("That lever is already pulled")); return TEXT("lever29"); }
	Lv.Target = 1.f;
	++MechLeverPulls29;
	if (const FName Sn = MechSound29(TEXT("lever")); !Sn.IsNone()) PlaySoundAt(Sn, Lv.At);
	if (Mc.Order.IsValidIndex(Mc.Next) && Mc.Order[Mc.Next] == Index)
	{
		++Mc.Next;
		if (Mc.Next < Mc.Levers.Num()) { PlayerCombat->ShowMessage(FString::Printf(TEXT("Something clicks inside the cage (%d of %d)"), Mc.Next, Mc.Levers.Num())); return TEXT("lever29"); }
		Mc.State = 1;
		++MechLeversSolved29;
		if (URDGameInstance* GI = URDGameInstance::Of(this)) GI->WildKilled.AddUnique(MechKey29(Mc.Site, 0));
		TownCount(TEXT("wild:levers29"));
		PlayerCombat->ShowMessage(TEXT("The last lever drops into place and the cage rises off the chest"));
		if (const FName Sn = MechSound29(TEXT("solved")); !Sn.IsNone()) PlaySoundAt(Sn, Mc.Chest);
		UE_LOG(LogRDList29p, Log, TEXT("RDMECH29 levers solved at site %d"), Mc.Site);
		return TEXT("lever29");
	}
	// (the wrong one: they spring back, a dart from the cage)
	Mc.Next = 0;
	Mc.ResetAt = GetWorld()->GetTimeSeconds() + MechNum29(Mc.Ps, TEXT("reset_s"), 0.7f);
	++MechDarts29;
	const FVector Her = PlayerCombat->GetOwner() ? PlayerCombat->GetOwner()->GetActorLocation() : Lv.At + Lv.Out * RDL29pLeverStand + FVector(0, 0, 90);
	MechDart29(Mc, Mc.SealAt + FVector(0, 0, 60.f), Her + FVector(0, 0, 20.f), MechNum29(Mc.Ps, TEXT("dart"), 0.08f), TEXT("Wrong lever! A dart flies from the cage"));
	PlayerCombat->ShowMessage(TEXT("Wrong lever! The levers spring back and a dart flies from the cage"));
	UE_LOG(LogRDList29p, Log, TEXT("RDMECH29 wrong lever %d at site %d"), Index, Mc.Site);
	return TEXT("lever29");
}

// ------------------------------------------------------------------------------------------------ the gauntlet
void ARDDungeonGenerator::LayMechGauntlet29(ARDWildChunk* C, const FRDWildPlace& P, const FRuinLaid& Rec, FRDMech29& Mc)
{
	const float LenM = FMath::Clamp(MechNum29(Mc.Ps, TEXT("len_m"), 13.f), 6.f, 30.f);
	const int32 Nt = FMath::Clamp(FMath::RoundToInt(MechNum29(Mc.Ps, TEXT("traps"), 4.f)), 1, 8);
	int32 Bad = 0;
	const FVector Uw = MechClearWay29(Rec, Mc.Chest, Mc.Mid, LenM, 60.f, Bad);
	const FVector Ac(-Uw.Y, Uw.X, 0.0);
	Mc.Start = Mc.Chest + Uw * (LenM * 100.f); Mc.Start.Z = WildGroundZ(Mc.Start);
	Mc.Lane = Uw;
	TArray<FString> Kn; (Mc.Ps.Contains(TEXT("kinds")) ? Mc.Ps[TEXT("kinds")] : FString(TEXT("dart,blade,fire,crusher"))).ParseIntoArray(Kn, TEXT(","), true);
	if (Kn.Num() == 0) Kn.Add(TEXT("dart"));
	const uint32 Hk = FRDWildWorld::Hash(P.Id, 0x2921, Wild->Seed);
	const FRotator Ry(0.f, Uw.Rotation().Yaw, 0.f);
	for (int32 I = 0; I < Nt; ++I)
	{
		FRDMech29::FTrap Tp;
		Tp.Kind = FName(*Kn[(int32)((Hk + (uint32)I) % (uint32)Kn.Num())].TrimStartAndEnd());
		const float Dm = Nt == 1 ? LenM * 0.5f : 3.f + (LenM - 5.5f) * I / (Nt - 1);
		FVector Q = Mc.Chest + Uw * (Dm * 100.f); Q.Z = WildGroundZ(Q);
		Tp.At = Q; Tp.Across = Ac;
		auto Keep = [&Tp](UStaticMeshComponent* X) { if (X) Tp.Meshes.Add(X); };
		Keep(MechBoxComp29(C, Mc, MechPlate29, Q + FVector(0, 0, 2.f), Ry, FVector(110.f, 110.f, 8.f), false, true));
		if (Tp.Kind == TEXT("dart"))
		{
			// (a stone shooter each side of the lane; the dart crosses the plate)
			Keep(MechBoxComp29(C, Mc, MechStone29, FVector(Q.X, Q.Y, WildGroundZ(Q + Ac * 230.f)) + Ac * 230.f + FVector(0, 0, 70.f), Ry, FVector(45.f, 45.f, 140.f), true, true));
			Keep(MechBoxComp29(C, Mc, MechStone29, FVector(Q.X, Q.Y, WildGroundZ(Q - Ac * 230.f)) - Ac * 230.f + FVector(0, 0, 70.f), Ry, FVector(45.f, 45.f, 140.f), true, true));
		}
		else if (Tp.Kind == TEXT("blade"))
		{
			// (a frame across the lane, the blade hung from its beam on a pivot turning about the lane's way: held up to one side, it swings
			// across and back)
			Keep(MechBoxComp29(C, Mc, MechWood29, Q + Ac * 170.f + FVector(0, 0, 165.f), Ry, FVector(25.f, 25.f, 330.f), true, true));
			Keep(MechBoxComp29(C, Mc, MechWood29, Q - Ac * 170.f + FVector(0, 0, 165.f), Ry, FVector(25.f, 25.f, 330.f), true, true));
			Keep(MechBoxComp29(C, Mc, MechWood29, Q + FVector(0, 0, 330.f), Ry, FVector(25.f, 365.f, 25.f), false, true));
			const FQuat Rest = Ry.Quaternion() * FQuat(FVector(1, 0, 0), FMath::DegreesToRadians(75.f));
			if (USceneComponent* Pv = MechPivot29(C, Mc, FTransform(Rest, Q + FVector(0, 0, 315.f))))
			{
				Tp.Mover = Pv; Tp.MoverAt = Pv->GetComponentLocation(); Tp.MoverRot = Ry.Quaternion();
				if (MechBlade29)
				{
					// (the axe's longest axis up, its top 15 cm under the pivot: built at the pivot's rest and kept as its child)
					const FRotator Up = RDL29pLongest(MechBlade29, false);
					const FVector Ex = MechBlade29->GetBoundingBox().GetSize();
					const float Ln = FMath::Max3(Ex.X, Ex.Y, Ex.Z);
					const float Sc = 230.f / FMath::Max(Ln, 1.f);
					const FBox Bt = MechBlade29->GetBoundingBox().TransformBy(FTransform(Up, FVector::ZeroVector, FVector(Sc)));
					UStaticMeshComponent* Bm = NewObject<UStaticMeshComponent>(C);
					Bm->SetMobility(EComponentMobility::Movable);
					Bm->SetStaticMesh(MechBlade29);
					Bm->SetupAttachment(Pv);
					Bm->SetCollisionEnabled(ECollisionEnabled::NoCollision);
					Bm->SetRelativeTransform(FTransform(Up, -FVector(Bt.GetCenter().X, Bt.GetCenter().Y, Bt.Max.Z + 15.0), FVector(Sc)));
					Bm->RegisterComponent();
					C->PlaceProps.Add(Bm); Mc.Made.Add(Bm); Keep(Bm);
				}
			}
		}
		else if (Tp.Kind == TEXT("fire"))
		{
			Keep(MechBoxComp29(C, Mc, MechStone29, Q + Ac * 75.f + FVector(0, 0, 12.f), Ry, FVector(30.f, 30.f, 25.f), false, true));
			Keep(MechBoxComp29(C, Mc, MechStone29, Q - Ac * 75.f + FVector(0, 0, 12.f), Ry, FVector(30.f, 30.f, 25.f), false, true));
			Tp.Fx = MechFx29(C, Mc, MechFire29, Q + FVector(0, 0, 10.f), 1.6f, false);
		}
		else
		{
			// (the crusher: a block held over the plate between two posts, crashing down)
			Tp.Kind = TEXT("crusher");
			Keep(MechBoxComp29(C, Mc, MechStone29, Q + Ac * 115.f + FVector(0, 0, 190.f), Ry, FVector(40.f, 40.f, 380.f), true, true));
			Keep(MechBoxComp29(C, Mc, MechStone29, Q - Ac * 115.f + FVector(0, 0, 190.f), Ry, FVector(40.f, 40.f, 380.f), true, true));
			if (USceneComponent* Pv = MechPivot29(C, Mc, FTransform(Ry, Q + FVector(0, 0, 300.f))))
			{
				Tp.Mover = Pv; Tp.MoverAt = Pv->GetComponentLocation(); Tp.MoverRot = Ry.Quaternion();
				Keep(MechBoxComp29(C, Mc, MechStone29, Q + FVector(0, 0, 300.f), Ry, FVector(150.f, 150.f, 90.f), false, true, Pv));
			}
		}
		// (its flash: the ring and the light, hidden until it springs)
		if (MechRing29)
		{
			const float Ext = FMath::Max((float)MechRing29->GetBoundingBox().GetSize().X, 1.f);
			const float K = (110.f + 40.f) / Ext;
			UStaticMeshComponent* Rm = NewObject<UStaticMeshComponent>(C);
			Rm->SetMobility(EComponentMobility::Movable);
			Rm->SetStaticMesh(MechRing29);
			Rm->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Rm->SetCastShadow(false);
			if (MechRingMat29) Rm->SetMaterial(0, MechRingMat29);
			Rm->SetupAttachment(C->Ground.Get());
			Rm->SetVisibility(false);
			Rm->RegisterComponent();
			Rm->SetWorldTransform(FTransform(Ry, Q + FVector(0, 0, 9.f), FVector(K, K, 1.f)));
			C->PlaceProps.Add(Rm); Mc.Made.Add(Rm);
			Tp.Ring = Rm;
		}
		UPointLightComponent* Lt = NewObject<UPointLightComponent>(C);
		Lt->SetMobility(EComponentMobility::Movable);
		Lt->SetupAttachment(C->Ground.Get());
		Lt->SetIntensityUnits(ELightUnits::Candelas);
		Lt->SetIntensity(MechGlowCandelas29);
		Lt->SetLightColor(FLinearColor(1.f, 0.06f, 0.03f));
		Lt->SetAttenuationRadius(450.f);
		Lt->SetCastShadows(false);
		Lt->SetVisibility(false);
		Lt->RegisterComponent();
		Lt->SetWorldLocation(Q + FVector(0, 0, 90.f));
		Mc.Made.Add(Lt);
		Tp.Light = Lt;
		Mc.Traps.Add(Tp);
	}
	UE_LOG(LogRDList29p, Log, TEXT("RDMECH29 gauntlet at site %d: %d traps over %.0f m, the way's %d points in pieces or on steps"), P.Id, Nt, LenM, Bad);
}

void ARDDungeonGenerator::MechSpring29(FRDMech29& Mc, int32 Index, bool bForced)
{
	if (!Mc.Traps.IsValidIndex(Index)) return;
	FRDMech29::FTrap& Tp = Mc.Traps[Index];
	const float Now = GetWorld()->GetTimeSeconds();
	Tp.SprungAt = Now;
	Tp.ReadyAt = Now + MechNum29(Mc.Ps, TEXT("rearm_s"), 4.f);
	Tp.FlashUntil = Now + FMath::Max(CVarRDL29pFlash.GetValueOnGameThread(), 0.1f);
	Tp.bHitDone = false;
	Tp.bForced = bForced;
	++Tp.Springs;
	++MechTrapsSprung29;
	// (the flash: the dungeon's red outline over its meshes, the ring and the light)
	for (const TWeakObjectPtr<UStaticMeshComponent>& W : Tp.Meshes) if (UStaticMeshComponent* Sm = W.Get(); Sm && MechOutline29) Sm->SetOverlayMaterial(MechOutline29);
	if (UStaticMeshComponent* Rm = Tp.Ring.Get()) Rm->SetVisibility(true);
	if (UPointLightComponent* Lt = Tp.Light.Get()) Lt->SetVisibility(true);
	if (const FName Sn = MechSound29(*Tp.Kind.ToString()); !Sn.IsNone()) PlaySoundAt(Sn, Tp.At);
	if (Tp.Kind == TEXT("dart"))
	{
		const FVector Fr = Tp.At + Tp.Across * 210.f + FVector(0, 0, 100.f), To = Tp.At - Tp.Across * 230.f + FVector(0, 0, 100.f);
		// (the dart's hurt is the trap's own (at its plate), not the flight's end)
		MechDart29(Mc, Fr, To, 0.f, FString());
	}
	else if (Tp.Kind == TEXT("fire"))
	{
		if (UNiagaraComponent* Nc = Tp.Fx.Get()) Nc->Activate(true);
	}
	UE_LOG(LogRDList29p, Log, TEXT("RDMECH29 trap %d (%s) sprung at site %d%s"), Index, *Tp.Kind.ToString(), Mc.Site, bForced ? TEXT(" (forced)") : TEXT(""));
}

void ARDDungeonGenerator::TickMechGauntlet29(FRDMech29& Mc, const FVector& Her, float Now)
{
	for (int32 I = 0; I < Mc.Traps.Num(); ++I)
	{
		FRDMech29::FTrap& Tp = Mc.Traps[I];
		const float Since = Now - Tp.SprungAt;
		// (her feet on its plate: within reach of its middle, her capsule's foot within 80 cm of its ground)
		const bool bOn = FVector::Dist2D(Her, Tp.At) < MechNum29(Mc.Ps, TEXT("reach_cm"), 90.f) && FMath::Abs(Her.Z - 92.f - Tp.At.Z) < 80.f;
		if (bOn && Now >= Tp.ReadyAt) MechSpring29(Mc, I, false);
		// (its effect over time)
		if (USceneComponent* Mv = Tp.Mover.Get(); Mv && Since >= 0.f && Since < 6.f)
		{
			if (Tp.Kind == TEXT("blade"))
			{
				const float U = Since < 1.6f ? 75.f * FMath::Cos(PI * Since / 0.8f) : 75.f;
				Mv->SetWorldRotation(Tp.MoverRot * FQuat(FVector(1, 0, 0), FMath::DegreesToRadians(U)));
			}
			else if (Tp.Kind == TEXT("crusher"))
			{
				float Dz = 0.f;
				if (Since < 0.25f) Dz = -250.f * FMath::Square(Since / 0.25f);
				else if (Since < 1.05f) Dz = -250.f;
				else if (Since < 3.05f) Dz = -250.f * (1.f - (Since - 1.05f) / 2.f);
				Mv->SetWorldLocation(Tp.MoverAt + FVector(0, 0, Dz));
				if (Since >= 0.25f && !Tp.bDust) { Tp.bDust = true; if (MechDust29) UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), MechDust29, Tp.At + FVector(0, 0, 20.f), FRotator::ZeroRotator, FVector(0.8f), true, true, ENCPoolMethod::None, true); }
			}
		}
		if (Since > 3.2f) Tp.bDust = false;
		if (Tp.Kind == TEXT("fire") && Since > 1.6f) if (UNiagaraComponent* Nc = Tp.Fx.Get(); Nc && Nc->IsActive()) Nc->Deactivate();
		// (the hurt, when its blow comes: the dart and the fire at once, the blade across the lane, the block down)
		const float HitT = Tp.Kind == TEXT("blade") ? 0.4f : Tp.Kind == TEXT("crusher") ? 0.25f : Tp.Kind == TEXT("fire") ? 0.15f : 0.2f;
		if (!Tp.bHitDone && Since >= HitT && Since < HitT + 1.f)
		{
			Tp.bHitDone = true;
			if (PlayerCombat && !PlayerCombat->IsDead() && FVector::Dist2D(Her, Tp.At) < 120.f && FMath::Abs(Her.Z - 92.f - Tp.At.Z) < 120.f)
			{
				const TCHAR* Msg = Tp.Kind == TEXT("blade") ? TEXT("A blade swings across the way and cuts you") : Tp.Kind == TEXT("crusher") ? TEXT("A block crashes down on you") : Tp.Kind == TEXT("fire") ? TEXT("Fire bursts up from the plate") : TEXT("A dart flies across the way and strikes you");
				PlayerCombat->HurtByTrap(MechNum29(Mc.Ps, *Tp.Kind.ToString(), 0.1f), 0.3f, 1.5f, Msg);
				++Tp.Hits; ++MechTrapHits29;
				if (const FName Sn = MechSound29(TEXT("hit")); !Sn.IsNone()) PlaySoundAt(Sn, Her);
			}
		}
		// (the flash over)
		if (Tp.FlashUntil > 0.f && Now >= Tp.FlashUntil)
		{
			Tp.FlashUntil = -100.f;
			for (const TWeakObjectPtr<UStaticMeshComponent>& W : Tp.Meshes) if (UStaticMeshComponent* Sm = W.Get()) Sm->SetOverlayMaterial(nullptr);
			if (UStaticMeshComponent* Rm = Tp.Ring.Get()) Rm->SetVisibility(false);
			if (UPointLightComponent* Lt = Tp.Light.Get()) Lt->SetVisibility(false);
		}
	}
}

// ------------------------------------------------------------------------------------------------ F, the words, the chest held
// (PR #298's review: a lever yields to whatever else F reaches nearer: a door's or container's distance (Other) and her loot piles)
float ARDDungeonGenerator::MechReach29(const FVector& From, float Other) const
{
	float R = FMath::Min(RDL29pLeverReach, Other);
	for (const ARDLootPile* Lp : LootPiles) if (IsValid(Lp)) R = FMath::Min(R, (float)FVector::Dist2D(Lp->GetActorLocation(), From));
	return R;
}

FString ARDDungeonGenerator::MechInteract29(const FVector& From, float Other)
{
	if (!bWild || !MechOn29()) return FString();
	FRDMech29* Bm = nullptr; int32 Bi = -1; float Bd = MechReach29(From, Other);
	for (FRDMech29& Mc : Mechs29)
		if (Mc.Mech == 1)
			for (int32 I = 0; I < Mc.Levers.Num(); ++I)
			{
				const float Dd = FVector::Dist2D(Mc.Levers[I].At, From);
				if (Dd < Bd && FMath::Abs(Mc.Levers[I].At.Z - From.Z) < 220.f) { Bd = Dd; Bm = &Mc; Bi = I; }
			}
	return Bm ? MechPullLever29(*Bm, Bi) : FString();
}

FString ARDDungeonGenerator::MechDescribe29(const FVector& From, float Other) const
{
	if (!bWild || !MechOn29()) return FString();
	const FRDMech29* Bm = nullptr; int32 Bi = -1; float Bd = MechReach29(From, Other);
	for (const FRDMech29& Mc : Mechs29)
		if (Mc.Mech == 1)
			for (int32 I = 0; I < Mc.Levers.Num(); ++I)
			{
				const float Dd = FVector::Dist2D(Mc.Levers[I].At, From);
				if (Dd < Bd && FMath::Abs(Mc.Levers[I].At.Z - From.Z) < 220.f) { Bd = Dd; Bm = &Mc; Bi = I; }
			}
	if (!Bm) return FString();
	if (Bm->State == 1) return TEXT("the lever (the cage is open)");
	return Bm->Levers[Bi].Target > 0.5f ? FString(TEXT("the lever (pulled)")) : FString(TEXT("pull the lever"));
}

FString ARDDungeonGenerator::MechBoxWords29(int64 Key) const
{
	if (!MechOn29()) return FString();
	for (const FRDMech29& Mc : Mechs29)
	{
		if (Mc.BoxKey != Key) continue;
		if (Mc.Mech == 1 && Mc.State == 0) return TEXT("the chest is caged: pull the levers in the order their marks show");
		if (Mc.Mech == 3 && Mc.State == 1) return FString::Printf(TEXT("the ward holds the chest: wave %d of %d"), Mc.Wave, FMath::RoundToInt(MechNum29(Mc.Ps, TEXT("waves"), 3.f)));
		if (Mc.Mech == 3 && Mc.State != 2) return TEXT("a ward holds the chest: stand by it and hold off what comes");
	}
	return FString();
}

FString ARDDungeonGenerator::MechBoxHold29(int64 Key)
{
	const FString Wd = MechBoxWords29(Key);
	if (Wd.IsEmpty()) return FString();
	++MechHeld29;
	if (PlayerCombat) PlayerCombat->ShowMessage(FString::Printf(TEXT("%s%s"), *Wd.Left(1).ToUpper(), *Wd.Mid(1)));
	return TEXT("held29");
}

// ------------------------------------------------------------------------------------------------ the tick and the tests
void ARDDungeonGenerator::TickMech29(float Dt, const FVector& Her)
{
	if (Mechs29.Num() == 0) return;
	// (gone with their chunks)
	Mechs29.RemoveAll([](const FRDMech29& X) { return !X.Chunk.IsValid(); });
	if (!MechOn29() || !PlayerCombat) return;
	const float Now = GetWorld()->GetTimeSeconds();
	for (FRDMech29& Mc : Mechs29)
	{
		TickMechDarts29(Mc, Now);
		if (Mc.Mech == 1) TickMechLevers29(Mc, Dt, Now);
		else if (Mc.Mech == 2) TickMechGauntlet29(Mc, Her, Now);
		else MechTickQ29(Mc, Dt, Her, Now);
	}
}

bool ARDDungeonGenerator::SpringMechTrap29(int32 SiteId, int32 Index)
{
	FRDMech29* Mc = MechOf29(SiteId);
	if (!Mc || Mc->Mech != 2 || !Mc->Traps.IsValidIndex(Index)) return false;
	MechSpring29(*Mc, Index, true);
	return true;
}

TArray<FString> ARDDungeonGenerator::GetMech29Lines(int32 SiteId) const
{
	TArray<FString> Out;
	Out.Add(FString::Printf(TEXT("switch|%d|%.2f|%d"), CVarRDL29pMechanics.GetValueOnGameThread(), CVarRDL29pFlash.GetValueOnGameThread(), Mechanics29.Num()));
	Out.Add(FString::Printf(TEXT("counts|pulls=%d|solved=%d|darts=%d|darthits=%d|sprung=%d|traphits=%d|held=%d|waves=%d|wardsheld=%d|wardsbroken=%d|climbed=%d|escapes=%d|late=%d|escapehurts=%d|rocks=%d"),
		MechLeverPulls29, MechLeversSolved29, MechDarts29, MechDartHits29, MechTrapsSprung29, MechTrapHits29, MechHeld29, MechWaves29, MechWardsHeld29, MechWardsBroken29, MechClimbsReached29, MechEscapes29, MechEscapesLate29, MechEscapeHurts29, MechRocks29));
	static const TCHAR* Names[] = { TEXT("none"), TEXT("levers"), TEXT("gauntlet"), TEXT("waves"), TEXT("climb"), TEXT("escape") };
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	for (const FRDMech29& Mc : Mechs29)
	{
		if (SiteId != 0 && Mc.Site != SiteId) continue;
		const int32 Ci = MechChestIndex29(Mc);
		const ARDWildChunk* C = Mc.Chunk.Get();
		const FVector Ch = C && Ci >= 0 ? C->Doors[Ci].At : Mc.Chest;
		Out.Add(FString::Printf(TEXT("site|%d|%s|%s|%d|%.0f|%.0f|%.0f|%lld|%d"), Mc.Site, *Mc.Kind.ToString(), Names[FMath::Clamp(Mc.Mech, 0, 5)], Mc.State, Ch.X, Ch.Y, Ch.Z, Mc.BoxKey, Mc.Made.Num()));
		if (Mc.Mech == 1)
		{
			Out.Add(FString::Printf(TEXT("levers|%d|%d|%d|%d|%d"), Mc.Site, Mc.Next, Mc.Levers.Num(), Mc.State, Mc.ResetAt > 0.f ? 1 : 0));
			for (int32 I = 0; I < Mc.Levers.Num(); ++I)
			{
				const FRDMech29::FLever& Lv = Mc.Levers[I];
				const FVector St = Lv.At + Lv.Out * RDL29pLeverStand;
				Out.Add(FString::Printf(TEXT("lever|%d|%d|%.0f|%.0f|%.0f|%d|%.2f|%.0f|%.0f"), Mc.Site, I, Lv.At.X, Lv.At.Y, Lv.At.Z, Lv.Mark, Lv.Alpha, St.X, St.Y));
			}
			const USceneComponent* Sp = Mc.Seal.Get();
			const UStaticMeshComponent* Cb = Mc.SealCol.Get();
			Out.Add(FString::Printf(TEXT("seal|%d|%.0f|%.2f|%d"), Mc.Site, Sp ? Sp->GetComponentLocation().Z - Mc.SealAt.Z : -1.f, Mc.SealLift, Cb && Cb->GetCollisionEnabled() != ECollisionEnabled::NoCollision ? 1 : 0));
		}
		else if (Mc.Mech == 2)
		{
			Out.Add(FString::Printf(TEXT("lane|%d|%.0f|%.0f|%.0f|%.3f|%.3f|%d"), Mc.Site, Mc.Start.X, Mc.Start.Y, Mc.Start.Z, Mc.Lane.X, Mc.Lane.Y, Mc.Traps.Num()));
			for (int32 I = 0; I < Mc.Traps.Num(); ++I)
			{
				const FRDMech29::FTrap& Tp = Mc.Traps[I];
				const UStaticMeshComponent* Rm = Tp.Ring.Get();
				const UPointLightComponent* Lt = Tp.Light.Get();
				int32 Over = 0; for (const TWeakObjectPtr<UStaticMeshComponent>& W : Tp.Meshes) if (W.IsValid() && W->GetOverlayMaterial()) ++Over;
				Out.Add(FString::Printf(TEXT("trap|%d|%d|%s|%.0f|%.0f|%.0f|%d|%d|%d|%d|%d|%d|%.1f"), Mc.Site, I, *Tp.Kind.ToString(), Tp.At.X, Tp.At.Y, Tp.At.Z, Tp.Springs, Tp.Hits,
					Over, Tp.Meshes.Num(), Rm && Rm->IsVisible() ? 1 : 0, Lt && Lt->IsVisible() ? 1 : 0, Now >= Tp.ReadyAt ? 0.f : Tp.ReadyAt - Now));
			}
		}
		else MechLinesQ29(Mc, Out, Now);
	}
	return Out;
}
