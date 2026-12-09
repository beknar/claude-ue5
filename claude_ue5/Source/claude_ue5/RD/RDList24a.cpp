// The user's list of 2026-12-05 (docs/improvements24.txt; the plan docs/improvements24_plan.md), PR 1: the dungeon's fixes.
//   "when prisoners are freed, they should fade away instead of shrinking": a body's slots drawn in faded copies of their masters
//   (962 fade: masked, a scalar Fade into the opacity mask by a dither) while it fades; RDFadeBody24 is shared (the squares' crowd of
//   PR 6 fades by it too). A freed prisoner, and the cave's lost traveller (the same class), fades over 1.5 s where it stands; with no
//   faded copy it is hidden at the end (never shrunk). rd.Fade24 0: the shrink of before.
//   "the blue lights from teleporters will show up through solid walls and doors": a dungeon pad's light casts shadows, its radius held
//   to its room, drawn to 30 m (rd.PadShadow24); the towns' Mistgate, circle and way-back arch keep theirs.
//   "the tier teleport ... doesn't do anything after the first boss is killed. it should take you to the teleporter that was spawned in
//   the boss's room": a slain boss's teleporter is a destination of the hall's pad (rd.BossPort24), G cycling it with the rings' tiers.
//   "two tier bosses sometimes appears when tier 2 opens": PlaceBoss lays none for a tier that has its boss (three paths reach it: the
//   share, a restore, the debug open), and a throne room's usurper is titled and marked as one, with no boss's gold, hoard, quest count
//   or slash (rd.OneBoss24).
//   The arched doors and the food tables are assets (962 doors, 962 table): no code.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDMistward.h"
#include "RD/RDMonster.h"
#include "RD/RDCombat.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstance.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "HAL/IConsoleManager.h"
#include "TextureResource.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList24a, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDFade24(TEXT("rd.Fade24"), 1, TEXT("A freed prisoner (or a rescued cave traveller) fades away where it stands (1), or shrinks into the floor as before (0)"));
	TAutoConsoleVariable<int32> CVarRDPadShadow24(TEXT("rd.PadShadow24"), 1, TEXT("A dungeon teleporter's light casts shadows within its room and is drawn to 30 m (1), or lights through the walls as before (0); read as a pad is laid (rd.RefreshPadLights24 by the tests)"));
	TAutoConsoleVariable<int32> CVarRDBossPort24(TEXT("rd.BossPort24"), 1, TEXT("The great hall's tier pad offers a slain boss's teleporter (1), or only the rings' tiers as before (0)"));
	TAutoConsoleVariable<int32> CVarRDOneBoss24(TEXT("rd.OneBoss24"), 1, TEXT("One boss a tier (PlaceBoss refuses a second) and a throne room's usurper titled, marked and paid as no tier's boss (1), or as before (0)"));
	const FName RDL24aFade(TEXT("Fade"));
	const TCHAR* RDL24aMid = TEXT("RDFade24");
}

bool RDFade24On() { return CVarRDFade24.GetValueOnGameThread() != 0; }
bool RDPadShadow24On() { return CVarRDPadShadow24.GetValueOnGameThread() != 0; }
bool RDBossPort24On() { return CVarRDBossPort24.GetValueOnGameThread() != 0; }
bool RDOneBoss24On() { return CVarRDOneBoss24.GetValueOnGameThread() != 0; }

// ================================================================================================ the fade
int32 RDFadeBody24(const TMap<TObjectPtr<UMaterialInterface>, TObjectPtr<UMaterialInterface>>& Masters, USkeletalMeshComponent* Body,
	const TArray<USkeletalMeshComponent*>& Parts, float Fade)
{
	if (!Body || Masters.Num() == 0) return 0;
	TArray<USkeletalMeshComponent*> Comps; Comps.Add(Body);
	for (USkeletalMeshComponent* P : Parts) if (P) Comps.AddUnique(P);
	int32 Slots = 0;
	for (USkeletalMeshComponent* C : Comps)
	{
		for (int32 I = 0; I < C->GetNumMaterials(); ++I)
		{
			UMaterialInterface* M = C->GetMaterial(I);
			if (!M) continue;
			// (a slot faded before: its own dynamic instance)
			if (UMaterialInstanceDynamic* Had = Cast<UMaterialInstanceDynamic>(M); Had && Had->GetName().StartsWith(RDL24aMid))
			{
				Had->SetScalarParameterValue(RDL24aFade, Fade); ++Slots; continue;
			}
			UMaterial* Base = M->GetMaterial();
			const TObjectPtr<UMaterialInterface>* Faded = Base ? Masters.Find(TObjectPtr<UMaterialInterface>(Base)) : nullptr;
			UE_LOG(LogRDList24a, Log, TEXT("RDFADE24 %s slot %d: %s, its master %s -> %s"), *C->GetName(), I, *M->GetPathName(), Base ? *Base->GetPathName() : TEXT("none"),
				(Faded && *Faded) ? *(*Faded)->GetName() : TEXT("no faded copy"));
			if (!Faded || !*Faded) continue;
			UMaterialInstanceDynamic* Mid = UMaterialInstanceDynamic::Create(*Faded, C, MakeUniqueObjectName(C, UMaterialInstanceDynamic::StaticClass(), FName(RDL24aMid)));
			if (!Mid) continue;
			// (the slot's own look: its instances' parameters, the master's nearest last so the slot's own win)
			TArray<UMaterialInstance*> Chain;
			for (UMaterialInterface* X = M; UMaterialInstance* Mi = Cast<UMaterialInstance>(X); X = Mi->Parent) Chain.Add(Mi);
			for (int32 K = Chain.Num() - 1; K >= 0; --K) Mid->CopyInterpParameters(Chain[K]);
			Mid->SetScalarParameterValue(RDL24aFade, Fade);
			C->SetMaterial(I, Mid);
			++Slots;
		}
	}
	return Slots;
}

bool ARDDungeonGenerator::MaskedNotOpaque24(UMaterial* M)
{
	if (!M || !M->bCanMaskedBeAssumedOpaque) return false;
#if WITH_EDITOR
	M->PreEditChange(nullptr);
#endif
	M->bCanMaskedBeAssumedOpaque = false;
#if WITH_EDITOR
	M->PostEditChange();
#endif
	M->MarkPackageDirty();
	return true;
}

TArray<FString> ARDPrisoner::GetFadeInfo24() const
{
	TArray<FString> Out;
	TArray<const USkeletalMeshComponent*> Comps; Comps.Add(Body);
	for (const USkeletalMeshComponent* P : Parts24) if (P) Comps.Add(P);
	for (const USkeletalMeshComponent* C : Comps)
		for (int32 I = 0; C && I < C->GetNumMaterials(); ++I)
		{
			const UMaterialInterface* M = C->GetMaterial(I);
			float F = -1.f;
			const UMaterialInstanceDynamic* Mid = Cast<UMaterialInstanceDynamic>(M);
			if (Mid) Mid->GetScalarParameterValue(FHashedMaterialParameterInfo(RDL24aFade), F);
			const UMaterial* Base = M ? M->GetMaterial_Concurrent() : nullptr;
			// (the blend mode the engine draws it with (a masked material "assumed opaque" is drawn opaque, g24) and its clip value)
			Out.Add(FString::Printf(TEXT("%s|%d|%s|%s|%.3f|%s|%s|%.3f"), *C->GetName(), I, M ? *M->GetName() : TEXT(""), (Mid && Mid->Parent) ? *Mid->Parent->GetName() : TEXT(""), F,
				Base ? *StaticEnum<EBlendMode>()->GetNameStringByValue((int64)Base->BlendMode) : TEXT(""),
				M ? *StaticEnum<EBlendMode>()->GetNameStringByValue((int64)M->GetBlendMode()) : TEXT(""), M ? M->GetOpacityMaskClipValue() : -1.f));
		}
	return Out;
}

bool ARDPrisoner::TickFade24()
{
	if (!RDFade24On()) return false;
	if (!bFadeBegun24)
	{
		bFadeBegun24 = true;
		// (it stops where it is: standing, not walking on the spot)
		if (IdleAnim) Body->PlayAnimation(IdleAnim, true);
		const ARDDungeonGenerator* G = nullptr;
		for (TActorIterator<ARDDungeonGenerator> It(GetWorld()); It; ++It) if (It->FadeMasters24.Num() > 0) { G = *It; break; }
		TArray<USkeletalMeshComponent*> Ps;
		for (USkeletalMeshComponent* P : Parts24) Ps.Add(P);
		FadeSlots24 = G ? RDFadeBody24(G->FadeMasters24, Body, Ps, 1.f) : 0;
		UE_LOG(LogRDList24a, Log, TEXT("RDFADE24 %s: %d slots faded%s"), *Title, FadeSlots24, FadeSlots24 > 0 ? TEXT("") : TEXT(" (no faded copies: hidden at the end)"));
	}
	// (a test's hold: the fade kept where it is set, not carried on to hidden)
	if (FadeHold24 >= 0.f) StateTime = (1.f - FMath::Clamp(FadeHold24, 0.f, 1.f)) * 1.5f;
	Fade24 = FMath::Clamp(1.f - StateTime / 1.5f, 0.f, 1.f);
	if (FadeSlots24 > 0)
	{
		TArray<USkeletalMeshComponent*> Ps;
		for (USkeletalMeshComponent* P : Parts24) Ps.Add(P);
		const ARDDungeonGenerator* G = nullptr;
		for (TActorIterator<ARDDungeonGenerator> It(GetWorld()); It; ++It) if (It->FadeMasters24.Num() > 0) { G = *It; break; }
		if (G) RDFadeBody24(G->FadeMasters24, Body, Ps, Fade24);
	}
	if (Fade24 <= 0.f && FadeHold24 < 0.f) { State = 4; SetActorHiddenInGame(true); SetLifeSpan(0.5f); }
	return true;
}

int32 ARDPrisoner::ShowOnlySlot24(int32 Slot)
{
	TArray<USkeletalMeshComponent*> Comps; Comps.Add(Body);
	for (USkeletalMeshComponent* P : Parts24) if (P) Comps.Add(P);
	int32 K = 0;
	for (USkeletalMeshComponent* C : Comps)
	{
		const int32 Lods = C->GetNumLODs();
		for (int32 I = 0; I < C->GetNumMaterials(); ++I, ++K)
			for (int32 L = 0; L < FMath::Max(Lods, 1); ++L) C->ShowMaterialSection(I, -1, Slot < 0 || Slot == K, L);
	}
	return K;
}

// ================================================================================================ the pads' light
void ARDTeleporter::SetRoomLight24(float Radius)
{
	if (!Light) return;
	RoomRadius24 = Radius;
	const bool bOn = Radius > 0.f && RDPadShadow24On();
	if (bOn) Light->SetMobility(EComponentMobility::Movable);          // (its shadows drawn as it flickers)
	Light->SetCastShadows(bOn);
	Light->SetAttenuationRadius(bOn ? FMath::Clamp(Radius, 300.f, 700.f) : 700.f);
	Light->MaxDrawDistance = bOn ? 3000.f : 0.f;
	Light->MaxDistanceFadeRange = bOn ? 500.f : 0.f;
	Light->MarkRenderStateDirty();
}

bool ARDTeleporter::GetLightShadows24() const { return Light && Light->CastShadows; }
float ARDTeleporter::GetLightRadius24() const { return Light ? Light->AttenuationRadius : 0.f; }
float ARDTeleporter::GetLightDrawDistance24() const { return Light ? Light->MaxDrawDistance : 0.f; }

float ARDDungeonGenerator::RoomRadius24(const ARDSection* S, int32 Room, const FVector& At) const
{
	if (!S || Room < 0) return 700.f;
	TArray<float> H;
	const TArray<FVector> Tiles = S->GetRoomTiles(Room, H);
	if (Tiles.Num() == 0) return 700.f;
	float R = 0.f;
	for (const FVector& T : Tiles) R = FMath::Max(R, (float)FVector::Dist2D(T, At));
	return R + TileSize * 0.71f;          // (the farthest tile's corner)
}

int32 ARDDungeonGenerator::RefreshPadLights24()
{
	int32 N = 0;
	for (TPair<int32, TObjectPtr<ARDTeleporter>>& P : PadActors) if (IsValid(P.Value)) { P.Value->SetRoomLight24(P.Value->RoomRadius24); ++N; }
	for (TPair<int32, TObjectPtr<ARDTeleporter>>& P : BossPortActors) if (IsValid(P.Value)) { P.Value->SetRoomLight24(P.Value->RoomRadius24); ++N; }
	return N;
}

TArray<FString> ARDDungeonGenerator::GetPadLights24() const
{
	TArray<FString> Out;
	auto Line = [&Out](const TCHAR* Kind, int32 Tier, const ARDTeleporter* T)
	{
		if (!IsValid(T)) return;
		const FVector L = T->GetActorLocation();
		Out.Add(FString::Printf(TEXT("%s|%d|%d|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f"), Kind, Tier, T->GetLightShadows24() ? 1 : 0, T->GetLightRadius24(), T->GetLightDrawDistance24(), L.X, L.Y, L.Z, T->RoomRadius24));
	};
	for (const TPair<int32, TObjectPtr<ARDTeleporter>>& P : PadActors) Line(TEXT("pad"), P.Key, P.Value);
	for (const TPair<int32, TObjectPtr<ARDTeleporter>>& P : BossPortActors) Line(TEXT("bossport"), P.Key, P.Value);
	return Out;
}

// ================================================================================================ the bosses
bool ARDDungeonGenerator::HasTierBoss24(int32 Tier) const
{
	return Encounters.ContainsByPredicate([Tier](const FEncounter& E) { return E.bBoss && !E.bThrone && !E.bFinal && E.Tier == Tier; });
}

bool ARDDungeonGenerator::IsTierBossSlain24(int32 Tier) const
{
	for (const FEncounter& E : Encounters)
		if (E.bBoss && !E.bThrone && !E.bFinal && E.Tier == Tier && E.Dead.Num() > 0 && E.Dead[0]) return true;
	// (the list of 2026-12-07: a kept dungeon's slain boss whose set is not built again yet: his teleporter is still the hall's way to him)
	return !HasTierBoss24(Tier) && KeptBossDead25(Tier);
}

bool ARDDungeonGenerator::HasUsurper24() const
{
	return Encounters.ContainsByPredicate([](const FEncounter& E) { return E.bThrone; });
}

TArray<FString> ARDDungeonGenerator::GetBosses24() const
{
	TArray<FString> Out;
	for (const FEncounter& E : Encounters)
	{
		if (!E.bBoss || E.bFinal) continue;
		const ARDMonster* M = E.Live.Num() > 0 ? E.Live[0].Get() : nullptr;
		Out.Add(FString::Printf(TEXT("%d|%d|%d|%d|%d|%d|%s"), E.Tier, E.bThrone ? 1 : 0, E.Section.X, E.Section.Y, E.Room, (M && !M->IsDead()) ? 1 : 0, M ? *M->GetTitle() : TEXT("")));
	}
	return Out;
}

bool ARDDungeonGenerator::TeleportToBossPort24(int32 Tier)
{
	const FVector* At = BossPorts.Find(Tier);
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	ACharacter* Her = PC ? Cast<ACharacter>(PC->GetPawn()) : nullptr;
	if (!At || !Her) return false;
	const FEncounter* E = Encounters.FindByPredicate([Tier](const FEncounter& X) { return X.bBoss && !X.bThrone && !X.bFinal && X.Tier == Tier; });
	// (his set of rooms is there before she is)
	FIntPoint Ks; int32 Kr = -1;
	if (E) GenerateSectionNow(E->Section);
	// (the list of 2026-12-07: a kept boss not laid again yet: his set built now, and he (slain, as kept) and his teleporter laid in it)
	else if (KeptBossAt25(Tier, Ks, Kr))
	{
		GenerateSectionNow(Ks);
		PlaceBoss(Tier);
		E = Encounters.FindByPredicate([Tier](const FEncounter& X) { return X.bBoss && !X.bThrone && !X.bFinal && X.Tier == Tier; });
		At = BossPorts.Find(Tier);
		if (!At) return false;
	}
	// (beside the pad, not on it (F there would send her straight back): a tile of his own room 1.2 m or more off it, the nearest, where her
	// capsule stands clear (the free tiles first, then any of the room's); a guess beside the pad pushed her out into the next room (PR 1's run))
	const float Hh = Her->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(), Rr = Her->GetCapsuleComponent()->GetScaledCapsuleRadius();
	FVector To = *At + FVector(180.f, 0.f, 0.f);
	FString How = TEXT("beside the pad (no tile of his room clear)");
	if (E)
		if (const ARDSection* S = GetSection(E->Section))
		{
			TArray<float> Hts;
			TArray<FVector> Cands = S->GetRoomFreeTiles(E->Room);
			const int32 NFree = Cands.Num();
			Cands.Append(S->GetRoomTiles(E->Room, Hts));
			TArray<int32> Order;
			for (int32 I = 0; I < Cands.Num(); ++I) if (FVector::Dist2D(Cands[I], *At) >= 120.f) Order.Add(I);
			Order.StableSort([&](int32 A, int32 B) { const bool Fa = A < NFree, Fb = B < NFree; if (Fa != Fb) return Fa; return FVector::Dist2D(Cands[A], *At) < FVector::Dist2D(Cands[B], *At); });
			FCollisionQueryParams Qp(SCENE_QUERY_STAT(RDList24aLand), false, Her);
			for (const int32 I : Order)
			{
				const FVector P(Cands[I].X, Cands[I].Y, At->Z + Hh + 10.f);
				if (S->RoomAt(P) != E->Room) continue;
				if (GetWorld()->OverlapAnyTestByChannel(P, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(Rr, Hh), Qp)) continue;
				To = P; How = FString::Printf(TEXT("a %s tile of his room %.0f cm off the pad"), I < NFree ? TEXT("free") : TEXT("clear"), FVector::Dist2D(P, *At));
				break;
			}
		}
	To.Z = At->Z + Hh + 10.f;
	if (TeleportFx) RDMSpawnFx(this, TeleportFx, Her->GetActorLocation(), FRotator::ZeroRotator, 1.f, nullptr, true, true);
	Her->SetActorLocation(To, false, nullptr, ETeleportType::TeleportPhysics);
	Her->GetCharacterMovement()->StopMovementImmediately();
	if (TeleportFx) RDMSpawnFx(this, TeleportFx, To, FRotator::ZeroRotator, 1.f, nullptr, true, true);
	PlaySoundAt(TEXT("Env.Generate"), To);
	++Teleports;
	if (URDCombatComponent* Pc = GetPlayerCombat()) Pc->ShowMessage(FString::Printf(TEXT("The teleporter carries you to the room of tier %d's boss"), Tier));
	UE_LOG(LogRDList24a, Log, TEXT("RDTELEPORT24 to the boss of tier %d's teleporter at (%.0f, %.0f, %.0f), her at (%.0f, %.0f): %s"), Tier, At->X, At->Y, At->Z, To.X, To.Y, *How);
	return true;
}

// ================================================================================================ tests
int32 ARDDungeonGenerator::CaptureActorPixels24(AActor* Who, FVector From, FVector LookAt, int32 Size)
{
	if (!IsValid(Who)) return -1;
	Size = FMath::Clamp(Size, 32, 1024);
	USceneCaptureComponent2D* Cap = NewObject<USceneCaptureComponent2D>(this);
	UTextureRenderTarget2D* Rt = UKismetRenderingLibrary::CreateRenderTarget2D(this, Size, Size, RTF_R32f);
	if (!Cap || !Rt) return -1;
	Cap->bCaptureEveryFrame = false; Cap->bCaptureOnMovement = false; Cap->FOVAngle = 45.f;
	// (its depth alone: what its masked slots clip away writes none)
	Cap->CaptureSource = ESceneCaptureSource::SCS_SceneDepth;
	Cap->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	Cap->ShowOnlyActors.Add(Who);
	Cap->TextureTarget = Rt;
	Cap->RegisterComponent();
	Cap->SetWorldLocationAndRotation(From, (LookAt - From).Rotation());
	Cap->CaptureScene(); Cap->CaptureScene();
	TArray<FLinearColor> Px;
	if (FTextureRenderTargetResource* Res = Rt->GameThread_GetRenderTargetResource()) Res->ReadLinearColorPixels(Px);
	Cap->DestroyComponent();
	// (nothing drawn is the far plane's depth)
	int32 N = 0;
	const float Far = (float)FVector::Dist(From, LookAt) + 2000.f;
	for (const FLinearColor& C : Px) if (C.R > 1.f && C.R < Far) ++N;
	UE_LOG(LogRDList24a, Log, TEXT("RDCAPTURE24 %s: %d of %d pixels"), *Who->GetName(), N, Px.Num());
	return N;
}

TArray<FString> ARDSection::GetDoorLines24() const
{
	TArray<FString> Out;
	for (int32 I = 0; I < Doors.Num(); ++I)
	{
		const FMover& D = Doors[I];
		if (!D.bDoor || D.bCell || D.Kind != TEXT("door")) continue;
		const UStaticMeshComponent* M = D.Parts.Num() > 0 ? D.Parts[0] : nullptr;
		const FVector Floor = D.Center - FVector(0, 0, 100);
		Out.Add(FString::Printf(TEXT("%d|%d|%.1f|%.1f|%.1f|%.4f|%.4f|%.3f|%.1f|%s|%s"), I, D.Partner, Floor.X, Floor.Y, Floor.Z, D.Normal.X, D.Normal.Y, D.Alpha, D.Target,
			(M && M->GetStaticMesh()) ? *M->GetStaticMesh()->GetName() : TEXT(""), M ? *M->GetName() : TEXT("")));
	}
	return Out;
}
