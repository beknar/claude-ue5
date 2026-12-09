// The user's list of 2026-12-05 (docs/improvements24.txt, "6. People reacting to her and to each other"; the plan docs/improvements24_plan.md),
// PR 11: on every city's square the crowd's members (ARDCrowd24, RDCrowd24.h) and the townsfolk near it react to her and to each other. As the
// crowd itself: numbers eased and timers, decided five times a second or carried out each frame; no FSM, no goal tree.
//   - "People step aside": a member or a townsperson within 4 m ahead of her while she moves (over 150 cm/s), within 110 cm of her way, steps
//     off it sideways (a member's place on its line moved, eased up to 170 cm/s, its walk held meanwhile; a townsperson a 0.6 s step of its own,
//     then its way again, or back where it stood);
//   - "bump into the player, mutter when she runs through": she running (over 450 cm/s) into one (within 60 cm of her capsule, moving toward
//     it): it staggers (its Hit clip when its body has one, else its body leaning away about its feet, pushed half a metre), mutters (a line over
//     its head for 2.5 s within 12 m, spoken within 15 m: 963 barks' "Town.Bark24.<n>", else Town.Mutter24), and is not bumped again for 6 s;
//   - "turn to look at an armed stranger": she with a weapon drawn, the nearest dozen within 6 m turn their head and upper body to her (the
//     upper spine, the neck and the head turned about the up axis after the animation, once the pose is final: OnBoneTransformsFinalized on
//     the body, its parts following its pose; up to 70 degrees, eased);
//   - "People stop in pairs to talk, with the existing role lines spoken aloud as overheard barks": now and then two members near each other
//     meet, face each other and talk (the Talk clip) 6 to 15 s, their lines in turn (barks24.json: the city's role lines, voiced by Piper or a
//     Windows voice by the look's voice) over the speaker's head within 12 m and spoken within 15 m, one line at a time near her;
//   - "Children chase each other and the player, then run away": the square's children (members of the crowd's child looks, kind 6, two or
//     three by day) chase each other in pairs, and now and then one (or a townsperson's child) follows her within 3 m for 5 to 8 s, then runs off.
// rd.React24 0: none of it; rd.Barks24 0: no line shown or spoken. Every draw from hashes of the town's seed and the crowd's counts.
#include "RD/RDCrowd24.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDTown.h"
#include "RD/RDCombat.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/AnimationAsset.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "HAL/IConsoleManager.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList24k, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDReact24(TEXT("rd.React24"), 1, TEXT("People on the square step aside, stagger and mutter, turn to her armed, talk in pairs, children chase (1), or none of it (0)"));
	TAutoConsoleVariable<int32> CVarRDBarks24(TEXT("rd.Barks24"), 1, TEXT("The square's overheard lines and mutters shown over heads and spoken (1), or neither (0)"));
	TAutoConsoleVariable<int32> CVarRDReact24Armed(TEXT("rd.React24Armed"), -1, TEXT("Tests: she counts as armed (1), unarmed (0), or by the weapon in her hand (-1)"));
	/** her way looked along (cm), moving (cm/s), the clearance kept from her way (cm), the side step's speed (cm/s), running (cm/s), the bump's gap
	 *  (cm), no bump again for (s), the stagger (s), the heads' reach (cm), a line shown within, spoken within (cm), a child's run (cm/s) */
	constexpr float RDR24Ahead = 400.f, RDR24Moving = 150.f, RDR24Clear = 110.f, RDR24AsideV = 170.f, RDR24Run = 450.f, RDR24BumpGap = 60.f,
		RDR24BumpCool = 6.f, RDR24Stagger = 0.8f, RDR24ArmedR = 600.f, RDR24ShowR = 1200.f, RDR24HearR = 1500.f, RDR24KidRun = 330.f, RDR24MaxHead = 70.f;
	constexpr int32 RDR24Heads = 12;
	const FName RDR24Tag(TEXT("RDReact24"));

	float RDR24Yaw(const FVector& D) { return FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)); }
	FString RDR24Wrap(const FString& S, int32 Width)
	{
		TArray<FString> Words; S.ParseIntoArray(Words, TEXT(" "));
		FString Out, Row;
		for (const FString& W : Words)
		{
			if (!Row.IsEmpty() && Row.Len() + 1 + W.Len() > Width) { Out += Row + TEXT("\n"); Row.Reset(); }
			Row += Row.IsEmpty() ? W : TEXT(" ") + W;
		}
		return Out + Row;
	}
	uint8 RDR24Voice(const FString& S)
	{
		if (S.Equals(TEXT("female"), ESearchCase::IgnoreCase)) return 1;
		if (S.Equals(TEXT("child"), ESearchCase::IgnoreCase)) return 2;
		return 0;
	}
	/** how long a line stays over a head: its reading time */
	float RDR24SayFor(const FString& Text)
	{
		int32 Words = 1; for (const TCHAR C : Text) if (C == TEXT(' ')) ++Words;
		return FMath::Clamp(Words * 0.33f + 1.2f, 2.5f, 7.f);
	}
	UTextRenderComponent* RDR24Text(AActor* Owner)
	{
		UTextRenderComponent* T = NewObject<UTextRenderComponent>(Owner);
		T->SetupAttachment(Owner->GetRootComponent());
		T->RegisterComponent();
		T->SetHorizontalAlignment(EHTA_Center); T->SetVerticalAlignment(EVRTA_TextBottom);
		T->SetWorldSize(16.f); T->SetTextRenderColor(FColor(255, 236, 200)); T->SetCastShadow(false);
		T->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		T->ComponentTags.Add(RDR24Tag);
		return T;
	}
}

bool RDReact24On() { return CVarRDReact24.GetValueOnGameThread() != 0; }
bool RDBarks24On() { return CVarRDBarks24.GetValueOnGameThread() != 0; }

// ================================================================================================ the generator's side
bool ARDDungeonGenerator::IsHerArmed24() const
{
	const int32 F = CVarRDReact24Armed.GetValueOnGameThread();
	if (F >= 0) return F > 0;
	const APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0);
	const URDCombatComponent* C = Her ? Her->FindComponentByClass<URDCombatComponent>() : nullptr;
	if (!C || C->IsDead()) return false;
	// (a weapon's mesh in her hand, shown: not her bare hands, not a spell's empty hand)
	const UStaticMeshComponent* W = C->GetWeaponMesh();
	return W && W->GetStaticMesh() && W->IsVisible() && C->GetWeaponIndex() != C->GetUnarmedIndex15();
}

TArray<FString> ARDDungeonGenerator::GetReactLines24() const
{
	if (const ARDCrowd24* C = Crowd24.Get()) return C->ReactLines24();
	return { FString::Printf(TEXT("state|%d|%d|-"), RDReact24On() ? 1 : 0, RDBarks24On() ? 1 : 0) };
}

TArray<FString> ARDDungeonGenerator::GetBarkLog24() const
{
	if (const ARDCrowd24* C = Crowd24.Get()) return C->BarkLog24;
	return {};
}

bool ARDDungeonGenerator::ForceReact24(FName What)
{
	return Crowd24 && Crowd24->ForceReact24(What);
}

float ARDDungeonGenerator::GetFolkHeadTurn24(ARDTownsfolk* T) const
{
	return Crowd24 && T ? Crowd24->HeadMeasured24(T->GetBody()) : 0.f;
}

// ================================================================================================ the lines and voices
void ARDCrowd24::React24Read()
{
	bBarksRead24 = true;
	const ARDDungeonGenerator* G = Gen.Get();
	if (!G) return;
	BarkCity24 = (G->TownPlan == 5 || City == TEXT("Heaven")) ? FString(TEXT("Heaven")) : G->bTownHome ? FString(TEXT("Brokenspire")) : G->TownName;
	Barks24.Reset();
	for (const FString& L : G->BarkLines24)
	{
		TArray<FString> P; L.ParseIntoArray(P, TEXT("|"), false);
		if (P.Num() < 5) continue;
		FRDBark24 B;
		B.N = FCString::Atoi(*P[0]); B.Kind = P[1]; B.City = P[2]; B.Gender = RDR24Voice(P[3]);
		B.Text = FString::Join(TArray<FString>(P.GetData() + 4, P.Num() - 4), TEXT("|"));
		B.Key = FName(*FString::Printf(TEXT("Town.Bark24.%d"), B.N));
		Barks24.Add(B);
	}
	// (the children's looks: the city's own, else (a medieval town) Brokenspire's)
	KidLooks24.Reset();
	for (const int32 Li : Looks)
		if (G->CrowdLooks24.IsValidIndex(Li) && G->CrowdLooks24[Li].Mesh && VoiceOf24(G->CrowdLooks24[Li].Mesh, G->CrowdLooks24[Li].Name.ToString(), (uint32)Li) == 2) KidLooks24.Add(Li);
	if (KidLooks24.Num() == 0 && BarkCity24 != TEXT("Heaven"))
		for (int32 Li = 0; Li < G->CrowdLooks24.Num(); ++Li)
		{
			const FRDCrowdLook24& Lk = G->CrowdLooks24[Li];
			const float* W = Lk.CityWeights.Find(TEXT("Brokenspire"));
			if (W && *W > 0.f && Lk.Mesh && VoiceOf24(Lk.Mesh, Lk.Name.ToString(), (uint32)Li) == 2) KidLooks24.Add(Li);
		}
	int32 Mine = 0; for (const FRDBark24& B : Barks24) if (B.City == BarkCity24 || (B.City.IsEmpty() && BarkCity24 != TEXT("Heaven"))) ++Mine;
	UE_LOG(LogRDList24k, Log, TEXT("RDREACT24 %s: %d lines (%d for %s), %d children's looks%s"), *City, Barks24.Num(), Mine, *BarkCity24, KidLooks24.Num(),
		Barks24.Num() == 0 ? TEXT(" (no lines: 963 barks)") : TEXT(""));
}

uint8 ARDCrowd24::VoiceOf24(const USkeletalMesh* Mesh, const FString& LookName, uint32 Salt) const
{
	const ARDDungeonGenerator* G = Gen.Get();
	const FString P = Mesh ? Mesh->GetPathName() : FString();
	if (G)
		for (const FString& H : G->BarkGenders24)
		{
			FString Part, Voice;
			if (!H.Split(TEXT("|"), &Part, &Voice) || Part.IsEmpty()) continue;
			if (P.Contains(Part) || LookName.Contains(Part)) return RDR24Voice(Voice);
		}
	if (P.Contains(TEXT("Kid")) || P.Contains(TEXT("Child"))) return 2;
	// (no hint: by the body (every dye of one body speaks alike); a man's a little more often)
	const uint32 H = Mesh ? GetTypeHash(P) : HashCombine(TownSeed, Salt);
	return (H % 100u) < 55u ? 0 : 1;
}

const FRDBark24* ARDCrowd24::PickBark24(const FString& Kind, uint8 Gender, uint32 Salt) const
{
	// (the city's own and, in a medieval town, every medieval town's; in the voice asked, else any voice)
	TArray<const FRDBark24*> C;
	const bool bHeaven = BarkCity24 == TEXT("Heaven");
	for (int32 Pass = 0; Pass < 2 && C.Num() == 0; ++Pass)
		for (const FRDBark24& B : Barks24)
		{
			if (B.Kind != Kind) continue;
			if (!(B.City == BarkCity24 || (B.City.IsEmpty() && !bHeaven))) continue;
			if (Pass == 0 && B.Gender != Gender) continue;
			C.Add(&B);
		}
	if (C.Num() == 0) return nullptr;
	return C[HashCombine(TownSeed, Salt) % (uint32)C.Num()];
}

bool ARDCrowd24::Say24(const FRDBark24* B, const FVector& Head, float Pitch, const FString& Who, int32 Id, uint8 Gender, FString& OutShown)
{
	ARDDungeonGenerator* G = Gen.Get();
	UWorld* W = GetWorld();
	if (!B || !G || !W) return false;
	const float Now = W->GetTimeSeconds();
	const float D = FVector::Dist(HerAt24, Head);
	const bool bShow = D < RDR24ShowR;
	bool bVoiced = false;
	FName Key = B->Key;
	// (spoken within 15 m, one line at a time near her: the next waits for the last to end; a mutter or a child's shout is said at once, over
	// the talk (v24's Heaven: three mutters, none heard, a pair's line playing near her each time))
	const bool bAtOnce = B->Kind != TEXT("talk");
	if (D < RDR24HearR && (Now >= BarkBusy24 || bAtOnce))
	{
		if (!G->HasSound(Key) && B->Kind == TEXT("mutter")) Key = TEXT("Town.Mutter24");
		if (G->HasSound(Key))
		{
			bVoiced = G->PlaySoundAt(Key, Head, 1.f, Pitch);
			if (bVoiced)
			{
				float Dur = 2.5f;
				if (const FRDSoundSet* Set = G->Sounds.Find(Key); Set && Set->Sounds.Num() > 0 && Set->Sounds[0]) Dur = FMath::Clamp(Set->Sounds[0]->GetDuration(), 0.3f, 12.f);
				BarkBusy24 = Now + Dur / FMath::Max(Pitch, 0.5f) + 0.4f;
				++BarksVoiced24;
			}
		}
		else
		{
			if (BarksSilent24 == 0) UE_LOG(LogRDList24k, Log, TEXT("RDREACT24 no sound %s (963 barks): the lines are shown, not heard"), *Key.ToString());
			++BarksSilent24;
		}
	}
	if (bShow) { OutShown = B->Text; ++BarksShown24; }
	BarkLog24.Add(FString::Printf(TEXT("%.2f|%s|%s|%d|%d|%s|%d|%d|%.0f|%d|%s"), Now, *B->Kind, *Who, Id, B->N, bVoiced ? *Key.ToString() : TEXT("-"),
		bVoiced ? 1 : 0, bShow ? 1 : 0, D, (int32)Gender, *B->Text));
	if (BarkLog24.Num() > 400) BarkLog24.RemoveAt(0, 100);
	return true;
}

bool ARDCrowd24::SayMember24(FRDCrowdMember24& M, const FString& Kind)
{
	ARDDungeonGenerator* G = Gen.Get();
	if (!G || !RDBarks24On()) return false;
	if (!bBarksRead24) React24Read();
	if (M.Gender24 == 255)
		M.Gender24 = M.Kind == 6 ? 2 : G->CrowdLooks24.IsValidIndex(M.Look) ? VoiceOf24(G->CrowdLooks24[M.Look].Mesh, G->CrowdLooks24[M.Look].Name.ToString(), (uint32)M.Look) : 0;
	const FRDBark24* B = PickBark24(Kind, M.Gender24, ++BarkSalt24 * 7919u + (uint32)M.Id);
	if (!B) return false;
	const float Sc = G->CrowdLooks24.IsValidIndex(M.Look) ? G->CrowdLooks24[M.Look].Scale : 1.f;
	const float Pitch = 1.f + ((int32)(Hash(M, 0x7A0u) % 13u) - 6) * 0.01f;
	FString Shown;
	Say24(B, M.Pos + FVector(0.f, 0.f, 165.f * Sc), Pitch, TEXT("member"), M.Id, M.Gender24, Shown);
	M.Said24 = B->Text;
	if (!Shown.IsEmpty())
	{
		ShopSay24(M, Shown, Kind == TEXT("talk") ? RDR24SayFor(Shown) : 2.5f);
		if (Kind == TEXT("mutter")) ++MuttersShown24;
	}
	return true;
}

bool ARDCrowd24::SayFolk24(ARDTownsfolk* T, const FString& Kind)
{
	ARDDungeonGenerator* G = Gen.Get();
	if (!G || !T || !RDBarks24On()) return false;
	if (!bBarksRead24) React24Read();
	ARDTownsfolk::FRDReact24& Rx = T->React24;
	if (Rx.Gender == 255) Rx.Gender = T->TownRole == ERDTownRole::Child ? 2 : VoiceOf24(T->Body ? T->Body->GetSkeletalMeshAsset() : nullptr, T->Title, (uint32)T->Def);
	const FRDBark24* B = PickBark24(Kind, Rx.Gender, ++BarkSalt24 * 7919u + (uint32)T->Def * 31u);
	if (!B) return false;
	FString Shown;
	const float Pitch = 1.f + ((int32)(HashCombine(TownSeed, (uint32)T->Def) % 13u) - 6) * 0.01f;
	Say24(B, T->GetActorLocation() + FVector(0.f, 0.f, 75.f), Pitch, TEXT("folk"), G->TownPeople.IndexOfByKey(T), Rx.Gender, Shown);
	Rx.Said = B->Text;
	if (!Shown.IsEmpty())
	{
		UTextRenderComponent* Tx = Rx.Text.Get();
		if (!Tx) { Tx = RDR24Text(T); Rx.Text = Tx; }
		Tx->SetText(FText::FromString(RDR24Wrap(Shown, 32)));
		Rx.SaidUntil = (GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f) + (Kind == TEXT("talk") ? RDR24SayFor(Shown) : 2.5f);
		if (Kind == TEXT("mutter")) ++MuttersShown24;
	}
	return true;
}

// ================================================================================================ heads and upper bodies turned
const FRDReactRig24* ARDCrowd24::Rig24(const USkeletalMesh* Mesh)
{
	if (!Mesh) return nullptr;
	const TObjectKey<USkeletalMesh> K(Mesh);
	if (const FRDReactRig24* Have = Rigs24.Find(K)) return Have->Bones[2] >= 0 ? Have : nullptr;
	FRDReactRig24 R;
	const FReferenceSkeleton& Ref = Mesh->GetRefSkeleton();
	auto Find = [&](std::initializer_list<const TCHAR*> Names) -> int32
	{
		for (const TCHAR* N : Names) { const int32 I = Ref.FindBoneIndex(FName(N)); if (I != INDEX_NONE) return I; }
		return INDEX_NONE;
	};
	R.Bones[0] = Find({ TEXT("spine_03"), TEXT("spine_02"), TEXT("Spine2"), TEXT("spine2"), TEXT("Spine1") });
	R.Bones[1] = Find({ TEXT("neck_01"), TEXT("neck"), TEXT("Neck") });
	R.Bones[2] = Find({ TEXT("head"), TEXT("Head") });
	R.Num = Ref.GetNum();
	// (the turn shared: a quarter in the upper spine, a little under a third in the neck, the rest in the head; the missing ones' share to the head)
	const float Base[3] = { 0.25f, 0.3f, 0.45f };
	float Sum = 0.f; for (int32 B = 0; B < 3; ++B) if (R.Bones[B] >= 0) Sum += Base[B];
	for (int32 B = 0; B < 3; ++B)
	{
		if (R.Bones[B] < 0 || Sum <= 0.f) continue;
		R.Weights[B] = Base[B] / Sum;
		TArray<bool> In; In.Init(false, R.Num);
		In[R.Bones[B]] = true; R.Sub[B].Add(R.Bones[B]);
		for (int32 I = R.Bones[B] + 1; I < R.Num; ++I)
		{
			const int32 P = Ref.GetParentIndex(I);
			if (P >= 0 && In[P]) { In[I] = true; R.Sub[B].Add(I); }
		}
	}
	if (R.Bones[2] >= 0) R.HeadName = Ref.GetBoneName(R.Bones[2]);
	else UE_LOG(LogRDList24k, Warning, TEXT("RDREACT24 %s has no head bone: turned by its whole body"), *Mesh->GetName());
	const FRDReactRig24& Added = Rigs24.Add(K, MoveTemp(R));
	return Added.Bones[2] >= 0 ? &Added : nullptr;
}

bool ARDCrowd24::HeadTurn24(USkeletalMeshComponent* Body, float Angle)
{
	if (!Body) return false;
	const TObjectKey<USkeletalMeshComponent> K(Body);
	FRDReactHead24* H = Heads24.Find(K);
	if (FMath::Abs(Angle) < 0.25f)
	{
		if (H) { Body->UnregisterOnBoneTransformsFinalizedDelegate(H->Handle); Heads24.Remove(K); }
		return true;
	}
	if (!H)
	{
		if (!Rig24(Body->GetSkeletalMeshAsset())) return false;
		FRDReactHead24 N; N.Body = Body;
		// (after the animation, once its pose is final: the engine's own hook; the parts on its pose follow it)
		N.Handle = Body->RegisterOnBoneTransformsFinalizedDelegate(FOnBoneTransformsFinalizedMultiCast::FDelegate::CreateUObject(this, &ARDCrowd24::HeadBones24, TWeakObjectPtr<USkeletalMeshComponent>(Body)));
		H = &Heads24.Add(K, N);
	}
	H->Angle = Angle;
	return true;
}

void ARDCrowd24::HeadBones24(TWeakObjectPtr<USkeletalMeshComponent> W)
{
	USkeletalMeshComponent* B = W.Get();
	if (!B) return;
	FRDReactHead24* H = Heads24.Find(TObjectKey<USkeletalMeshComponent>(B));
	if (!H || FMath::Abs(H->Angle) < 0.25f) return;
	const FRDReactRig24* R = Rig24(B->GetSkeletalMeshAsset());
	if (!R) return;
	// (the pose just made final, the one drawn: its bones in the component's space turned about the up axis, each with the bones below it)
	TArray<FTransform>& Cs = const_cast<TArray<FTransform>&>(B->GetComponentSpaceTransforms());
	if (Cs.Num() < R->Num || !Cs.IsValidIndex(R->Bones[2])) return;
	const int32 Hb = R->Bones[2];
	if (H->bApplied && Cs[Hb].Equals(H->Last, 0.f)) return;          // (not evaluated again since it was turned: not turned twice)
	H->Pre = Cs[Hb].GetRotation();
	for (int32 K = 0; K < 3; ++K)
	{
		if (R->Bones[K] < 0 || R->Weights[K] <= 0.f) continue;
		const FQuat Q(FVector::UpVector, FMath::DegreesToRadians(H->Angle * R->Weights[K]));
		const FVector P = Cs[R->Bones[K]].GetLocation();
		for (const int32 I : R->Sub[K])
		{
			FTransform& T = Cs[I];
			T.SetLocation(P + Q.RotateVector(T.GetLocation() - P));
			T.SetRotation((Q * T.GetRotation()).GetNormalized());
		}
	}
	H->Last = Cs[Hb]; H->bApplied = true;
	B->MarkRenderDynamicDataDirty();
}

float ARDCrowd24::HeadMeasured24(const USkeletalMeshComponent* Body) const
{
	if (!Body) return 0.f;
	const FRDReactHead24* H = Heads24.Find(TObjectKey<USkeletalMeshComponent>(Body));
	const FRDReactRig24* R = Body->GetSkeletalMeshAsset() ? Rigs24.Find(TObjectKey<USkeletalMesh>(Body->GetSkeletalMeshAsset())) : nullptr;
	if (!H || !H->bApplied || !R || R->HeadName.IsNone()) return 0.f;
	// (the head bone read off the component's pose, as a socket or the renderer reads it, against its pose before the turn)
	const FQuat Now = Body->GetBoneQuaternion(R->HeadName, EBoneSpaces::ComponentSpace);
	const FQuat Dq = Now * H->Pre.Inverse();
	return FMath::RadiansToDegrees(FMath::UnwindRadians(2.f * FMath::Atan2((float)Dq.Z, (float)Dq.W)));
}

// ================================================================================================ each frame
void ARDCrowd24::React24Tick(float Dt, float Now)
{
	ARDDungeonGenerator* G = Gen.Get(); ARDSection* S = Section.Get();
	if (!G || !S) return;
	if (!bBarksRead24) React24Read();
	const bool bOn = RDReact24On();
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	APawn* Her = PC ? PC->GetPawn() : nullptr;
	if (PC && PC->PlayerCameraManager) Cam24 = PC->PlayerCameraManager->GetCameraLocation();
	if (Her)
	{
		HerAt24 = Her->GetActorLocation(); HerVel24 = Her->GetVelocity(); HerVel24.Z = 0.f;
		if (const UCapsuleComponent* Cc = Her->FindComponentByClass<UCapsuleComponent>()) HerR24 = Cc->GetScaledCapsuleRadius();
	}
	const float HerSpeed = Her ? HerVel24.Size() : 0.f;
	const FVector Vd = HerSpeed > 1.f ? HerVel24 / HerSpeed : FVector::ZeroVector;
	const FVector Rt(-Vd.Y, Vd.X, 0.f);
	// ---- four times a second: armed, the heads' dozen (nearest within 6 m); twice a second the townsfolk near the square
	if (Now >= ArmedAt24)
	{
		ArmedAt24 = Now + 0.25f;
		bArmed24 = bOn && Her && G->IsHerArmed24();
		HeadSet24.Reset();
		if (bArmed24)
		{
			TArray<TPair<float, int32>> C;
			for (const FRDCrowdMember24& M : Members)
			{
				if (M.FadeDir != 0 || M.Band > 0 || M.bHidden || M.Kind > 1) continue;
				const float D = FVector::Dist2D(M.Pos, HerAt24);
				if (D < RDR24ArmedR) C.Add(TPair<float, int32>(D, M.Id));
			}
			C.Sort([](const TPair<float, int32>& A, const TPair<float, int32>& B) { return A.Key < B.Key; });
			for (int32 K = 0; K < FMath::Min(C.Num(), RDR24Heads); ++K) HeadSet24.Add(C[K].Value);
		}
		if (Now >= FolkAt24)
		{
			FolkAt24 = Now + 0.5f;
			// (the square and three tiles round it)
			FIntRect Sq = S->TownSquare; Sq.Min -= FIntPoint(3, 3); Sq.Max += FIntPoint(3, 3);
			TArray<TWeakObjectPtr<ARDTownsfolk>> Near;
			if (bOn && Her)
				for (ARDTownsfolk* T : G->TownPeople)
				{
					if (!T || T->IsHidden() || T->bRoadWalker || T->bMilitia22) continue;
					const FVector L = T->GetActorLocation();
					if (!Sq.Contains(S->WorldToLocal(L)) || FVector::Dist2D(L, HerAt24) > 4000.f || FMath::Abs(L.Z - HerAt24.Z) > 600.f) continue;
					Near.Add(T);
				}
			for (const TWeakObjectPtr<ARDTownsfolk>& Wt : Folk24)
				if (ARDTownsfolk* T = Wt.Get(); T && !Near.Contains(Wt)) { HeadTurn24(T->Body, 0.f); T->React24.Head = T->React24.HeadWant = 0.f; }
			Folk24 = MoveTemp(Near);
		}
	}
	// ---- the crowd's members
	HeadsNow24 = 0;
	for (FRDCrowdMember24& M : Members)
	{
		// (the line over a member's head: PR 7's kinds have theirs placed by ShopPlace24)
		if (M.Kind == 0 && M.Text)
		{
			if (Now >= M.SaidUntil || M.Fade < 0.5f) { if (M.Text->IsVisible()) M.Text->SetVisibility(false); }
			else
			{
				const float Sc = G->CrowdLooks24.IsValidIndex(M.Look) ? G->CrowdLooks24[M.Look].Scale : 1.f;
				M.Text->SetWorldLocation(M.Pos + FVector(0.f, 0.f, 200.f * Sc));
				M.Text->SetWorldRotation(FRotator(0.f, RDR24Yaw(Cam24 - M.Pos), 0.f));
			}
		}
		const FVector Rel(M.Pos.X - HerAt24.X, M.Pos.Y - HerAt24.Y, 0.f);
		const float D = Rel.Size();
		// ---- a stagger: leaning away and pushed, easing out
		if (Now < M.BumpUntil24)
		{
			const float T = FMath::Clamp(1.f - (M.BumpUntil24 - Now) / RDR24Stagger, 0.f, 1.f);
			M.Lean24 = 16.f * FMath::Sin(PI * T);
			const FVector Q = M.Pos + M.BumpAway24 * (130.f * (1.f - T)) * Dt;
			if (S->CrowdFree24(Q, 25.f)) M.Pos = FVector(Q.X, Q.Y, S->CrowdGroundZ24(FVector2D(Q)));
		}
		else if (M.Lean24 != 0.f) M.Lean24 = 0.f;
		const bool bSteady = bOn && Her && M.FadeDir == 0 && M.Fade >= 0.99f && !M.bHidden && M.Band <= 1;
		// ---- a child at play: after another, fleeing one, after her or running off from her
		if (M.Kind == 6)
		{
			// (a child plays wherever it is: the bands set how it is drawn, not whether it runs. v26's two children chasing each other 21 m off,
			// past 30 m of the camera (the far band), stood still for the chase's 8 s)
			const bool bPlays = bOn && Her && M.FadeDir == 0 && M.Fade >= 0.99f;
			if (bPlays && M.State == 6)
			{
				FVector Dir = FVector::ZeroVector; float Sp = 0.f;
				if (M.Chase24 == -2)
				{
					// (far off it runs its fastest to her: v24's child sent from 10 m took 6 s to come within 3 m of her walking away. Straight at
					// her, or along a way over the square's free tiles once it has not come 50 cm nearer in a second: v34's children stood 10 m off for
					// the whole chase, every step toward her refused (what stood between them not known: the log says so now))
					if (D > 170.f)
					{
						FVector Goal = HerAt24;
						if (M.Line.Num() >= 2 && M.Seg + 1 < M.Line.Num())
						{
							Goal = M.Line[M.Seg + 1];
							if (FVector::Dist2D(M.Pos, Goal) < 60.f && ++M.Seg + 1 >= M.Line.Num()) { M.Line.Reset(); M.Seg = 0; Goal = HerAt24; }
						}
						Dir = (Goal - M.Pos).GetSafeNormal2D(); Sp = FMath::Clamp(HerSpeed * 1.05f, D > 400.f ? 520.f : RDR24KidRun, 650.f);
						if (Now >= M.KidCheck24)
						{
							if (M.KidCheck24 > 0.f && M.KidLastD24 - D < 50.f) KidWay24(M);
							M.KidLastD24 = D; M.KidCheck24 = Now + 1.f;
						}
					}
					else { M.FaceYaw = RDR24Yaw(-Rel); M.Line.Reset(); M.Seg = 0; }
				}
				else if (M.Chase24 == -3 && D > 1.f) { Dir = Rel / D; Sp = 360.f; }
				else if (M.Chase24 >= 0)
				{
					const int32 Ti = FindMember24(M.Chase24);
					if (Ti >= 0) { const FVector To = Members[Ti].Pos - M.Pos; if (To.Size2D() > 60.f) { Dir = To.GetSafeNormal2D(); Sp = RDR24KidRun; } }
				}
				else if (M.Flee24 >= 0)
				{
					const int32 Ci = FindMember24(M.Flee24);
					if (Ci >= 0) { const FVector Aw = M.Pos - Members[Ci].Pos; Dir = Aw.GetSafeNormal2D(); Sp = RDR24KidRun * 0.8f; }
				}
				if (Sp > 0.f && !Dir.IsNearlyZero()) KidStep24(M, Dir, Sp, Dt);
				else { SetClip(M, 0); M.Yaw = FMath::FixedTurn(M.Yaw, M.FaceYaw, 540.f * Dt); }
			}
			continue;          // (a child plays: no stepping aside, no stagger, no head turned)
		}
		float HeadWant = 0.f;
		if (bSteady && M.Kind <= 1)
		{
			// ---- run into: a stagger and a mutter
			if (HerSpeed > RDR24Run && Now >= M.BumpCool24 && D > 1.f && D - HerR24 - 30.f < RDR24BumpGap && FVector::DotProduct(Rel / D, Vd) > 0.2f)
				Bump24(M, Rel / D, Now);
			// ---- a step off her way, eased
			else if (Now >= M.BumpUntil24)
			{
				bool bStep = false;
				if (HerSpeed > RDR24Moving && D < RDR24Ahead + 60.f)
				{
					const float Along = FVector::DotProduct(Rel, Vd), Lat = FVector::DotProduct(Rel, Rt);
					if (Along > -30.f && Along < RDR24Ahead && FMath::Abs(Lat) < RDR24Clear)
					{
						const float Side = FMath::Abs(Lat) > 10.f ? FMath::Sign(Lat) : ((M.Id & 1) ? 1.f : -1.f);
						const bool bBegin = M.AsideV24 < 1.f;
						M.AsideV24 = FMath::FInterpTo(M.AsideV24, RDR24AsideV, Dt, 6.f);
						const float StepL = FMath::Max(M.AsideV24, 25.f) * Dt;
						// (the side away from her way first, square or slanted ahead or back; v25's members at a stand's front moved 20 cm and stood
						// in her way, that side's next step on the stand: near her line (within 40 cm) the other side too; free ground within 15 cm)
						const FVector Ways[5] = { Rt * Side, (Rt * Side + Vd * 0.6f).GetSafeNormal(), (Rt * Side - Vd * 0.6f).GetSafeNormal(), -Rt * Side, (-Rt * Side + Vd * 0.6f).GetSafeNormal() };
						FVector Q = M.Pos; bool bFree = false;
						for (int32 K = 0; K < 5 && !bFree; ++K)
						{
							if (K >= 3 && FMath::Abs(Lat) >= 40.f) break;
							Q = M.Pos + Ways[K] * StepL;
							bFree = S->CrowdFree24(Q, 15.f) && !OnCartWay24(Q);
						}
						// (standing off the free ground itself (a stand's front, a road's mouth): any walkable tile away from her way)
						if (!bFree && !S->CrowdFree24(M.Pos, 15.f))
							for (int32 K = 0; K < 3 && !bFree; ++K) { Q = M.Pos + Ways[K] * StepL; bFree = S->IsWalkable(S->WorldToLocal(Q)) && !OnCartWay24(Q); }
						if (!bFree) ++AsideBlocked24;
						if (bFree)
						{
							M.Pos = FVector(Q.X, Q.Y, S->CrowdGroundZ24(FVector2D(Q)));
							M.AsideUntil = FMath::Max(M.AsideUntil, Now + 0.4f);
							bStep = true;
							if (bBegin) { ++M.Asides24; ++Asides24; }
						}
					}
				}
				if (!bStep) M.AsideV24 = FMath::FInterpTo(M.AsideV24, 0.f, Dt, 6.f);
			}
			// ---- armed: its head and upper body to her
			if (bArmed24 && HeadSet24.Contains(M.Id) && Now >= M.BumpUntil24)
			{
				const float Delta = FMath::FindDeltaAngleDegrees(M.Yaw, RDR24Yaw(-Rel));
				if (FMath::Abs(Delta) < 125.f) HeadWant = FMath::Clamp(Delta, -RDR24MaxHead, RDR24MaxHead);
			}
		}
		M.HeadWant24 = HeadWant;
		M.Head24 = FMath::FInterpTo(M.Head24, HeadWant, Dt, 3.f);
		if (HeadWant == 0.f && FMath::Abs(M.Head24) < 0.3f) M.Head24 = 0.f;
		if (!HeadTurn24(M.Body, M.Head24) && HeadWant != 0.f && M.State != 0) M.FaceYaw = RDR24Yaw(-Rel);          // (no head bone: the whole body turns)
		if (M.Head24 != 0.f) ++HeadsNow24;
	}
	// ---- the townsfolk near the square
	FolkHeadsNow24 = 0;
	for (const TWeakObjectPtr<ARDTownsfolk>& Wt : Folk24)
	{
		ARDTownsfolk* T = Wt.Get();
		if (!T || !T->Body) continue;
		ARDTownsfolk::FRDReact24& Rx = T->React24;
		const FVector L = T->GetActorLocation();
		const FVector Rel(L.X - HerAt24.X, L.Y - HerAt24.Y, 0.f);
		const float D = Rel.Size();
		const bool bCan = bOn && Her && !T->bInBed && !T->bSleeping && !T->IsFighting() && !T->bWildDead14 && !T->IsHidden() && T->Work24Away == 0;
		const bool bPlaying = Now < Rx.ChaseUntil || Now < Rx.RunOffUntil;
		float HeadWant = 0.f;
		if (bCan && !bPlaying)
		{
			if (HerSpeed > RDR24Run && Now >= Rx.BumpCool && Now >= Rx.BumpUntil && D > 1.f && D - HerR24 - 34.f < RDR24BumpGap && FVector::DotProduct(Rel / D, Vd) > 0.2f)
			{
				float Len = RDR24Stagger;
				if (const UAnimSequenceBase* Hc = Cast<UAnimSequenceBase>(T->WorkClip(TEXT("Hit")))) Len = FMath::Clamp(Hc->GetPlayLength(), 0.5f, 1.2f);
				Rx.BumpLen = Len; Rx.BumpUntil = Now + Len; Rx.BumpCool = Now + RDR24BumpCool; Rx.BumpAway = Rel / D; Rx.bActive = true;
				++Rx.Bumps; ++FolkBumps24; ++Mutters24;
				SayFolk24(T, TEXT("mutter"));
			}
			else if (HerSpeed > RDR24Moving && Now >= Rx.StepUntil + 0.3f && Now >= Rx.BumpUntil && T->Act != 3 && T->Stall17 < 0 && !T->bPave22 && D < RDR24Ahead + 60.f)
			{
				const float Along = FVector::DotProduct(Rel, Vd), Lat = FVector::DotProduct(Rel, Rt);
				if (Along > -30.f && Along < RDR24Ahead && FMath::Abs(Lat) < RDR24Clear + 10.f)
				{
					const float Side = FMath::Abs(Lat) > 10.f ? FMath::Sign(Lat) : ((T->Def & 1) ? 1.f : -1.f);
					if (!Rx.bStepping) Rx.StepFrom = L;
					Rx.StepDir = Rt * Side; Rx.StepUntil = Now + 0.6f; Rx.bActive = true;
					++Rx.Steps; ++FolkSteps24;
				}
			}
			if (bArmed24 && D < RDR24ArmedR && Now >= Rx.BumpUntil)
			{
				const float Delta = FMath::FindDeltaAngleDegrees(T->GetActorRotation().Yaw, RDR24Yaw(-Rel));
				if (FMath::Abs(Delta) < 125.f) HeadWant = FMath::Clamp(Delta, -RDR24MaxHead, RDR24MaxHead);
			}
		}
		Rx.HeadWant = HeadWant;
		Rx.Head = FMath::FInterpTo(Rx.Head, HeadWant, Dt, 3.f);
		if (HeadWant == 0.f && FMath::Abs(Rx.Head) < 0.3f) Rx.Head = 0.f;
		HeadTurn24(T->Body, Rx.Head);
		if (Rx.Head != 0.f) ++FolkHeadsNow24;
	}
}

void ARDCrowd24::Bump24(FRDCrowdMember24& M, const FVector& Away, float Now)
{
	M.BumpUntil24 = Now + RDR24Stagger; M.BumpCool24 = Now + RDR24BumpCool; M.BumpAway24 = Away; M.AsideV24 = 0.f;
	M.AsideUntil = FMath::Max(M.AsideUntil, Now + RDR24Stagger + 0.6f);          // (its walk held through the stagger)
	++Bumps24; ++Mutters24;
	SayMember24(M, TEXT("mutter"));
}

void ARDCrowd24::KidWay24(FRDCrowdMember24& M)
{
	ARDSection* S = Section.Get();
	if (!S) return;
	// (a way over the square's free tiles to the free tile nearest her)
	int32 Best = -1; float Bd = 1e9f;
	for (int32 K = 0; K < PFree.Num(); ++K) { const float D = FVector::Dist2D(PFree[K], HerAt24); if (D < Bd) { Bd = D; Best = K; } }
	TArray<FVector> Way;
	const bool bOk = Best >= 0 && S->CrowdTilePath24(M.Pos, PFree[Best], Way) && Way.Num() >= 2;
	++KidWays24;
	if (bOk) { M.Line = MoveTemp(Way); M.Seg = 0; }
	else ++KidWaysFailed24;
	if (KidWays24 <= 6 || !bOk)
		UE_LOG(LogRDList24k, Log, TEXT("RDREACT24 child %d after her came no nearer in a second (%.0f cm off; on free ground %d): %s"), M.Id,
			FVector::Dist2D(M.Pos, HerAt24), S->CrowdFree24(M.Pos, 22.f) ? 1 : 0, bOk ? *FString::Printf(TEXT("a way of %d points"), M.Line.Num()) : TEXT("no way found"));
}

bool ARDCrowd24::OnCartWay24(const FVector& Q) const
{
	// (PR 7's carts: their box and the beast before it, 75 cm round (PR 7 clears that band at the frame's end): a step aside or a child's run
	// does not go there)
	for (const FRDShopCart24& C : Carts24)
	{
		if (C.bDone || (!C.Cart && !C.bWagon25)) continue;
		const FVector D = Q - C.Pos; const FVector Rt(-C.Dir.Y, C.Dir.X, 0.f);
		const float Al = D.X * C.Dir.X + D.Y * C.Dir.Y, Ac = D.X * Rt.X + D.Y * Rt.Y;
		if (Al > -C.HalfL - 75.f && Al < C.Front + C.AnimalHalf + 75.f && FMath::Abs(Ac) < C.HalfW + 75.f) return true;
	}
	return false;
}

bool ARDCrowd24::KidStep24(FRDCrowdMember24& M, FVector Dir, float Speed, float Dt)
{
	ARDSection* S = Section.Get();
	if (!S) return false;
	// (straight on, else a little to one side or the other: the square's free ground only. A child standing off it (a road's mouth at the
	// square's edge, where the children come in: no step from there was free ground, and v27's Heaven child after her stood 18 m off for the
	// whole chase) steps over any walkable tile until it is on it again)
	const bool bOffFree = !S->CrowdFree24(M.Pos, 22.f);
	static const float Turns[7] = { 0.f, 35.f, -35.f, 70.f, -70.f, 110.f, -110.f };
	for (const float A : Turns)
	{
		const FVector D = Dir.RotateAngleAxis(A, FVector::UpVector);
		const FVector Q = M.Pos + D * Speed * Dt;
		if (!S->CrowdFree24(Q, 22.f) && !(bOffFree && S->IsWalkable(S->WorldToLocal(Q)))) continue;
		if (OnCartWay24(Q) && !OnCartWay24(M.Pos)) continue;
		M.Pos = FVector(Q.X, Q.Y, S->CrowdGroundZ24(FVector2D(Q)));
		M.Yaw = FMath::FixedTurn(M.Yaw, RDR24Yaw(D), 720.f * Dt); M.FaceYaw = M.Yaw;
		SetClip(M, 1);
		if (M.Body) M.Body->SetPlayRate(FMath::Clamp(Speed / FMath::Max(M.ClipSpeed, 10.f), 0.5f, 2.6f));
		return true;
	}
	SetClip(M, 0);
	return false;
}

// ================================================================================================ five times a second
void ARDCrowd24::React24Arrive(FRDCrowdMember24& M, float Now)
{
	if (M.Kind == 6) { M.State = 3; M.Until = Now + FMath::Lerp(1.5f, 4.f, Rand01(M, 0x7D0u)); SetClip(M, 0); return; }
	// (a pair's meeting: it talks, facing the other, until the pair's end; the other gone, it stands a moment)
	const int32 Oi = M.Pair24 >= 0 ? FindMember24(M.Pair24) : -1;
	if (Oi >= 0)
	{
		M.State = 2; M.Until = FMath::Max(M.PairUntil24, Now + 1.f); M.FaceYaw = RDR24Yaw(Members[Oi].Pos - M.Pos);
		SetClip(M, 2);
	}
	else { M.State = 3; M.Until = Now + 2.f; M.Goal = 3; SetClip(M, 0); }
}

void ARDCrowd24::KidFadeOut24(FRDCrowdMember24& M)
{
	ARDDungeonGenerator* G = Gen.Get();
	M.FadeDir = -1; M.Chase24 = M.Flee24 = -1;
	if (M.State == 0 || M.State == 6) { M.State = 3; M.Line.Reset(); SetClip(M, 0); }
	if (M.bHidden || M.bInst || !G) { M.Fade = 0.f; return; }
	TArray<USkeletalMeshComponent*> Ps; for (USkeletalMeshComponent* P : M.Parts) Ps.Add(P);
	M.bFadeMats = RDFadeBody24(G->FadeMasters24, M.Body, Ps, M.Fade) > 0;
	if (!M.bFadeMats) M.Fade = 0.f;
}

int32 ARDCrowd24::AddKid24(float Now, bool bNear)
{
	if (KidLooks24.Num() == 0) return -1;
	const int32 Look = KidLooks24[ShopHash24(0x7F0u, (uint32)KidsMade24) % (uint32)KidLooks24.Num()];
	int32 I = -1;
	if (bNear && PFree.Num() > 0)
	{
		// (on the free tile nearest her, 3 m off at least)
		int32 Best = -1; float Bd = 1e9f;
		for (int32 K = 0; K < PFree.Num(); ++K) { const float D = FVector::Dist2D(PFree[K], HerAt24); if (D > 300.f && D < Bd) { Bd = D; Best = K; } }
		if (Best >= 0) { const FVector At = PFree[Best]; I = AddMember(Now, false, 6, &At, Look); }
	}
	if (I < 0) I = AddMember(Now, true, 6, nullptr, Look);
	if (I < 0) return -1;
	FRDCrowdMember24& M = Members[I];
	M.Gender24 = 2; M.State = 3; M.Until = Now + 1.5f; M.CoolPlay24 = Now + (bNear ? 0.f : 3.f);
	++KidsMade24;
	return I;
}

bool ARDCrowd24::TryPair24(float Now, const FVector* Near)
{
	ARDSection* S = Section.Get();
	if (!S) return false;
	auto Free = [&](const FRDCrowdMember24& M)
	{
		return M.Kind == 0 && M.Pair24 < 0 && M.Ring < 0 && M.FadeDir == 0 && M.Fade >= 1.f && M.State != 4 && M.Goal != 4 && Now >= M.BumpUntil24;
	};
	TArray<int32> C;
	for (int32 I = 0; I < Members.Num(); ++I)
		if (Free(Members[I]) && (!Near || FVector::Dist2D(Members[I].Pos, *Near) < 1500.f)) C.Add(I);
	if (C.Num() < 2) return false;
	if (Near) C.Sort([&](int32 A, int32 B) { return FVector::Dist2D(Members[A].Pos, *Near) < FVector::Dist2D(Members[B].Pos, *Near); });
	for (int32 Try = 0; Try < FMath::Min(C.Num(), 6); ++Try)
	{
		const int32 Ai = Near ? C[Try] : C[ShopHash24(0x7E0u, (uint32)(Pairs24 * 31 + Try)) % (uint32)C.Num()];
		// (the other: the nearest at leisure within 8 m)
		int32 Bi = -1; float Bd = 800.f;
		for (const int32 J : C)
		{
			if (J == Ai) continue;
			const float D = FVector::Dist2D(Members[J].Pos, Members[Ai].Pos);
			if (D > 60.f && D < Bd) { Bd = D; Bi = J; }
		}
		if (Bi < 0) continue;
		FRDCrowdMember24& A = Members[Ai]; FRDCrowdMember24& B = Members[Bi];
		// (where they meet: either side of their middle, 120 cm apart, on free ground)
		const FVector Mid = (A.Pos + B.Pos) * 0.5f;
		const FVector D0 = (B.Pos - A.Pos).GetSafeNormal2D();
		FVector Pa = FVector::ZeroVector, Pb = FVector::ZeroVector; bool bOk = false;
		for (int32 K = 0; K < 4 && !bOk; ++K)
		{
			const FVector Dk = D0.RotateAngleAxis(K * 45.f, FVector::UpVector);
			Pa = Mid - Dk * 60.f; Pb = Mid + Dk * 60.f;
			bOk = S->CrowdFree24(Pa, 28.f) && S->CrowdFree24(Pb, 28.f);
		}
		if (!bOk) continue;
		Pa.Z = S->CrowdGroundZ24(FVector2D(Pa)); Pb.Z = S->CrowdGroundZ24(FVector2D(Pb));
		if (!SendTo24(A, Pa, RDR24Yaw(Pb - Pa), 7)) continue;
		if (!SendTo24(B, Pb, RDR24Yaw(Pa - Pb), 7)) { A.Goal = 3; continue; }
		const float Walk = FMath::Max(FVector::Dist2D(A.Pos, Pa) / FMath::Max(A.Speed, 30.f), FVector::Dist2D(B.Pos, Pb) / FMath::Max(B.Speed, 30.f));
		const float Talk = FMath::Lerp(6.f, 15.f, ShopU24(0x7E1u, (uint32)Pairs24));
		A.Pair24 = B.Id; B.Pair24 = A.Id;
		A.PairUntil24 = B.PairUntil24 = Now + Walk + 1.f + Talk;
		A.PairNext24 = B.PairNext24 = Now + Walk + 0.8f;
		A.PairSaid24 = B.PairSaid24 = 0;
		++Pairs24;
		return true;
	}
	return false;
}

void ARDCrowd24::React24Pass(float Now)
{
	ARDDungeonGenerator* G = Gen.Get(); ARDSection* S = Section.Get();
	if (!G || !S) return;
	if (!bBarksRead24) React24Read();
	const bool bOn = RDReact24On();
	// ---- the pairs: ended (their time, the other gone, drawn to a ring, switched off), or the next line said (the first of the two gives the turns)
	for (FRDCrowdMember24& M : Members)
	{
		if (M.Kind != 0 || M.Pair24 < 0) continue;
		const int32 Oi = FindMember24(M.Pair24);
		FRDCrowdMember24* O = Oi >= 0 ? &Members[Oi] : nullptr;
		if (!O || O->Pair24 != M.Id || M.Ring >= 0 || M.FadeDir < 0 || !bOn || Now >= M.PairUntil24)
		{
			M.Pair24 = -1;
			if (M.Goal == 7) M.Goal = 3;
			if (M.State == 2) M.Until = FMath::Min(M.Until, Now);          // (the next pass gives it a new line)
			continue;
		}
		if (M.Id > O->Id) continue;
		if (M.State == 2 && O->State == 2 && M.Line.Num() == 0 && O->Line.Num() == 0 && Now >= M.PairNext24)
		{
			FRDCrowdMember24& Sp = (M.PairSaid24 % 2 == 0) ? M : *O;
			FRDCrowdMember24& Ls = (&Sp == &M) ? *O : M;
			Sp.FaceYaw = RDR24Yaw(Ls.Pos - Sp.Pos); Ls.FaceYaw = RDR24Yaw(Sp.Pos - Ls.Pos);
			if (Sp.Clip != 2) SetClip(Sp, 2);
			const bool bSaid = SayMember24(Sp, TEXT("talk"));
			++M.PairSaid24;
			if (bSaid) ++PairLines24;
			M.PairNext24 = Now + (bSaid ? RDR24SayFor(Sp.Said24) + 0.8f : 4.f);
		}
	}
	// ---- a new pair now and then (one in ten of the crowd at most, two at least)
	if (bOn && Now >= NextPair24)
	{
		NextPair24 = Now + FMath::Lerp(3.f, 7.f, ShopU24(0x7B0u, (uint32)Pairs24));
		int32 InPairs = 0; for (const FRDCrowdMember24& M : Members) if (M.Kind == 0 && M.Pair24 >= 0) ++InPairs;
		if (InPairs / 2 < FMath::Max(2, CrowdNum24() / 10)) TryPair24(Now, nullptr);
	}
	// ---- the children: two or three by day while the crowd is out; none at night
	int32 Kids = 0, KidIx = -1;
	for (int32 I = 0; I < Members.Num(); ++I) if (Members[I].Kind == 6 && Members[I].FadeDir >= 0) { ++Kids; KidIx = I; }
	const int32 WantKids = bOn && KidLooks24.Num() > 0 && Want >= 10 ? (Want >= 60 ? 3 : 2) : 0;
	if (Kids < WantKids && Now >= NextKids24) { NextKids24 = Now + 4.f; AddKid24(Now, false); }
	else if (Kids > WantKids && KidIx >= 0) KidFadeOut24(Members[KidIx]);
	// ---- each child's play
	bool bHerTaken = false;
	for (const FRDCrowdMember24& M : Members) if (M.Kind == 6 && (M.Chase24 == -2 || M.Chase24 == -3)) bHerTaken = true;
	for (const TWeakObjectPtr<ARDTownsfolk>& Wt : Folk24) if (const ARDTownsfolk* T = Wt.Get(); T && (Now < T->React24.ChaseUntil || Now < T->React24.RunOffUntil)) bHerTaken = true;
	for (int32 I = 0; I < Members.Num(); ++I)
	{
		FRDCrowdMember24& M = Members[I];
		if (M.Kind != 6 || M.FadeDir != 0) continue;
		if (!bOn) { if (M.State == 6) { M.State = 3; M.Until = Now + 1.f; M.Chase24 = M.Flee24 = -1; SetClip(M, 0); } continue; }
		if (M.Chase24 == -2)
		{
			if (Now >= M.ChaseUntil24)
			{
				M.Chase24 = -3; M.ChaseUntil24 = Now + 3.f; ++KidRunOff24; M.Line.Reset(); M.Seg = 0; M.KidCheck24 = 0.f;
				UE_LOG(LogRDList24k, Log, TEXT("RDREACT24 child %d runs off from her"), M.Id);
			}
			continue;
		}
		if (M.Chase24 == -3)
		{
			if (Now >= M.ChaseUntil24) { M.Chase24 = -1; M.State = 3; M.Until = Now + 1.f; M.CoolPlay24 = Now + FMath::Lerp(5.f, 10.f, Rand01(M, 0x7D1u)); SetClip(M, 0); }
			continue;
		}
		if (M.Chase24 >= 0)
		{
			const int32 Ti = FindMember24(M.Chase24);
			const bool bCaught = Ti >= 0 && FVector::Dist2D(Members[Ti].Pos, M.Pos) < 70.f;
			// (a target still fading in is chased all the same: v25's forced chase ended at once on a child just made)
			if (Ti < 0 || Now >= M.ChaseUntil24 || bCaught || Members[Ti].FadeDir < 0)
			{
				// (caught, or the time up: both stand a moment, then wander again)
				if (Ti >= 0)
				{
					FRDCrowdMember24& Tg = Members[Ti];
					Tg.Flee24 = -1; Tg.State = 3; Tg.Until = Now + 1.5f; Tg.CoolPlay24 = Now + FMath::Lerp(4.f, 9.f, Rand01(Tg, 0x7D2u)); SetClip(Tg, 0);
				}
				M.Chase24 = -1; M.State = 3; M.Until = Now + 1.5f; M.CoolPlay24 = Now + FMath::Lerp(4.f, 9.f, Rand01(M, 0x7D3u)); SetClip(M, 0);
			}
			continue;
		}
		if (M.Flee24 >= 0)
		{
			const int32 Ci = FindMember24(M.Flee24);
			if (Ci < 0 || Members[Ci].Chase24 != M.Id) { M.Flee24 = -1; M.State = 3; M.Until = Now + 1.f; SetClip(M, 0); }
			continue;
		}
		if (M.State == 0) continue;
		if (Now >= M.CoolPlay24)
		{
			// (after her now and then, one child at a time, she near)
			const float Dh = FVector::Dist2D(M.Pos, HerAt24);
			if (!bHerTaken && Dh < 1000.f && Now >= NextHerChase24 && ShopU24(0x7C0u, (uint32)(Now * 5.f) * 131u + (uint32)M.Id) < 0.15f)
			{
				M.Chase24 = -2; M.KidCheck24 = 0.f; M.Seg = 0; M.ChaseUntil24 = Now + FMath::Lerp(5.f, 8.f, Rand01(M, 0x7C1u)); M.State = 6; M.Line.Reset();
				NextHerChase24 = Now + FMath::Lerp(20.f, 40.f, Rand01(M, 0x7C2u)); bHerTaken = true; ++KidChaseHer24;
				SayMember24(M, TEXT("child"));
				UE_LOG(LogRDList24k, Log, TEXT("RDREACT24 child %d after her for %.1f s"), M.Id, M.ChaseUntil24 - Now);
				continue;
			}
			// (another child at leisure within 20 m: a chase)
			int32 Oj = -1; float Od = 2000.f;
			for (int32 J = 0; J < Members.Num(); ++J)
			{
				const FRDCrowdMember24& O = Members[J];
				if (J == I || O.Kind != 6 || O.FadeDir != 0 || O.Chase24 != -1 || O.Flee24 != -1 || Now < O.CoolPlay24) continue;
				const float D = FVector::Dist2D(O.Pos, M.Pos);
				if (D < Od) { Od = D; Oj = J; }
			}
			if (Oj >= 0 && ShopU24(0x7C3u, (uint32)(Now * 5.f) * 131u + (uint32)M.Id) < 0.25f)
			{
				FRDCrowdMember24& O = Members[Oj];
				M.Chase24 = O.Id; O.Flee24 = M.Id;
				M.ChaseUntil24 = Now + FMath::Lerp(5.f, 9.f, Rand01(M, 0x7C4u));
				M.State = O.State = 6; M.Line.Reset(); O.Line.Reset();
				++KidChases24;
				SayMember24(M, TEXT("child"));
				continue;
			}
		}
		// (wandering the square)
		if (Now >= M.Until && !MakeLine(M, Now)) { M.State = 3; M.Until = Now + 2.f; SetClip(M, 0); }
	}
	// ---- a townsperson's child after her now and then too
	if (bOn && !bHerTaken && Now >= NextHerChase24)
		for (const TWeakObjectPtr<ARDTownsfolk>& Wt : Folk24)
		{
			ARDTownsfolk* T = Wt.Get();
			if (!T || T->TownRole != ERDTownRole::Child || T->bSleeping || T->bInBed || T->Act == 3) continue;
			if (FVector::Dist2D(T->GetActorLocation(), HerAt24) > 1000.f) continue;
			if (ShopU24(0x7C5u, (uint32)(Now * 5.f) * 131u + (uint32)T->Def) >= 0.1f) continue;
			T->React24.ChaseUntil = Now + FMath::Lerp(5.f, 8.f, ShopU24(0x7C6u, (uint32)KidChaseHer24));
			T->React24.RunOffUntil = T->React24.ChaseUntil + 3.f; T->React24.bActive = true; ++T->React24.Chases;
			NextHerChase24 = Now + FMath::Lerp(20.f, 40.f, ShopU24(0x7C7u, (uint32)KidChaseHer24)); ++KidChaseHer24; ++KidRunOff24;
			SayFolk24(T, TEXT("child"));
			UE_LOG(LogRDList24k, Log, TEXT("RDREACT24 %s after her"), *T->Title);
			break;
		}
}

// ================================================================================================ gone and cleared
void ARDCrowd24::React24Gone(FRDCrowdMember24& M)
{
	if (M.Body) HeadTurn24(M.Body, 0.f);
}

void ARDCrowd24::React24Clear()
{
	for (TPair<TObjectKey<USkeletalMeshComponent>, FRDReactHead24>& P : Heads24)
		if (USkeletalMeshComponent* B = P.Value.Body.Get()) B->UnregisterOnBoneTransformsFinalizedDelegate(P.Value.Handle);
	Heads24.Reset();
	for (const TWeakObjectPtr<ARDTownsfolk>& Wt : Folk24)
		if (ARDTownsfolk* T = Wt.Get()) { T->React24.Head = T->React24.HeadWant = 0.f; }
	Folk24.Reset();
}

// ================================================================================================ the tests
bool ARDCrowd24::ForceReact24(FName What)
{
	UWorld* W = GetWorld();
	if (!W) return false;
	const float Now = W->GetTimeSeconds();
	if (!bBarksRead24) React24Read();
	if (What == TEXT("clear")) { BarkBusy24 = 0.f; return true; }
	if (What == TEXT("pair")) { BarkBusy24 = 0.f; return TryPair24(Now, &HerAt24); }
	if (What == TEXT("kids"))
	{
		int32 N = 0;
		for (int32 K = 0; K < 2; ++K) if (AddKid24(Now, true) >= 0) ++N;
		return N > 0;
	}
	if (What == TEXT("kidchase"))
	{
		// (the chases under way ended first: v30's test read a chase already going, which ended 0.25 s later, for the one forced)
		for (FRDCrowdMember24& M : Members) if (M.Kind == 6 && (M.Chase24 >= 0 || M.Flee24 >= 0)) { M.Chase24 = M.Flee24 = -1; if (M.State == 6) { M.State = 3; M.Until = Now + 1.f; SetClip(M, 0); } }
		TArray<int32> Free;
		for (int32 I = 0; I < Members.Num(); ++I) { const FRDCrowdMember24& M = Members[I]; if (M.Kind == 6 && M.FadeDir >= 0 && M.Chase24 == -1 && M.Flee24 == -1) Free.Add(I); }
		while (Free.Num() < 2) { const int32 I = AddKid24(Now, true); if (I < 0) break; Free.Add(I); }
		if (Free.Num() < 2) return false;
		// (the two 3 to 25 m apart when there are such: v27's Heaven pair stood 1.3 m apart, caught in 2 s, no chase to see)
		int32 Ia = Free[0], Ib = Free[1]; float Best = -1e9f;
		for (int32 X = 0; X < Free.Num(); ++X)
			for (int32 Y = X + 1; Y < Free.Num(); ++Y)
			{
				const float D = FVector::Dist2D(Members[Free[X]].Pos, Members[Free[Y]].Pos);
				const float Score = D >= 300.f && D <= 2500.f ? 10000.f - FMath::Abs(D - 800.f) : FMath::Min(D, 2500.f) - 5000.f;
				if (Score > Best) { Best = Score; Ia = Free[X]; Ib = Free[Y]; }
			}
		FRDCrowdMember24& A = Members[Ia]; FRDCrowdMember24& B = Members[Ib];
		A.Chase24 = B.Id; B.Flee24 = A.Id; A.ChaseUntil24 = Now + 8.f; A.State = B.State = 6; A.Line.Reset(); B.Line.Reset();
		++KidChases24;
		return true;
	}
	if (What == TEXT("chaseher"))
	{
		// (the nearest child within 30 m, the crowd's or a townsperson's)
		int32 Best = -1; float Bd = 3000.f; ARDTownsfolk* BestT = nullptr;
		for (int32 I = 0; I < Members.Num(); ++I)
		{
			const FRDCrowdMember24& M = Members[I];
			if (M.Kind != 6 || M.FadeDir < 0) continue;
			const float D = FVector::Dist2D(M.Pos, HerAt24);
			if (D < Bd) { Bd = D; Best = I; }
		}
		for (const TWeakObjectPtr<ARDTownsfolk>& Wt : Folk24)
			if (ARDTownsfolk* T = Wt.Get(); T && T->TownRole == ERDTownRole::Child && !T->bSleeping)
			{
				const float D = FVector::Dist2D(T->GetActorLocation(), HerAt24);
				if (D < Bd) { Bd = D; Best = -1; BestT = T; }
			}
		if (Best < 0 && !BestT) { Best = AddKid24(Now, true); if (Best < 0) return false; }
		for (FRDCrowdMember24& M : Members) if (M.Kind == 6 && M.Chase24 >= 0) { const int32 Ti = FindMember24(M.Chase24); if (Ti >= 0) Members[Ti].Flee24 = -1; M.Chase24 = -1; M.State = 3; }
		// (one after her at a time: a chase of hers under way ended first, so the test reads the one forced)
		for (FRDCrowdMember24& M : Members) if (M.Kind == 6 && (M.Chase24 == -2 || M.Chase24 == -3)) { M.Chase24 = -1; M.State = 3; M.Until = Now + 1.f; M.Line.Reset(); M.Seg = 0; SetClip(M, 0); }
		for (const TWeakObjectPtr<ARDTownsfolk>& Wt : Folk24) if (ARDTownsfolk* T = Wt.Get()) { T->React24.ChaseUntil = FMath::Min(T->React24.ChaseUntil, Now); T->React24.RunOffUntil = FMath::Min(T->React24.RunOffUntil, Now); }
		if (BestT)
		{
			BestT->React24.ChaseUntil = Now + 8.f; BestT->React24.RunOffUntil = BestT->React24.ChaseUntil + 3.f; BestT->React24.bActive = true; ++BestT->React24.Chases;
			++KidChaseHer24; ++KidRunOff24; NextHerChase24 = Now + 30.f;
			SayFolk24(BestT, TEXT("child"));
			return true;
		}
		FRDCrowdMember24& M = Members[Best];
		M.Flee24 = -1; M.Chase24 = -2; M.KidCheck24 = 0.f; M.Seg = 0; M.ChaseUntil24 = Now + 8.f; M.State = 6; M.Line.Reset(); M.CoolPlay24 = 0.f;
		++KidChaseHer24; NextHerChase24 = Now + 30.f;
		SayMember24(M, TEXT("child"));
		return true;
	}
	return false;
}

bool ARDCrowd24::Drawn24(const FRDCrowdMember24& M)
{
	if (M.Body && M.Body->WasRecentlyRendered(1.f)) return true;
	for (const USkeletalMeshComponent* P : M.Parts) if (P && P->WasRecentlyRendered(1.f)) return true;
	return false;
}

TArray<FString> ARDCrowd24::ReactLines24() const
{
	TArray<FString> Out;
	const ARDDungeonGenerator* G = Gen.Get();
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	int32 Kids = 0; for (const FRDCrowdMember24& M : Members) if (M.Kind == 6 && M.FadeDir >= 0) ++Kids;
	int32 Mine = 0; for (const FRDBark24& B : Barks24) if (B.City == BarkCity24 || (B.City.IsEmpty() && BarkCity24 != TEXT("Heaven"))) ++Mine;
	Out.Add(FString::Printf(TEXT("state|%d|%d|%s|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d"), RDReact24On() ? 1 : 0, RDBarks24On() ? 1 : 0,
		*BarkCity24, Mine, Barks24.Num(), Asides24, Bumps24, Mutters24, MuttersShown24, Pairs24, PairLines24, BarksShown24, BarksVoiced24, BarksSilent24,
		Kids, KidsMade24, KidChases24, KidChaseHer24, KidRunOff24, HeadsNow24, bArmed24 ? 1 : 0, Folk24.Num(), FolkSteps24, FolkBumps24, FolkHeadsNow24,
		KidLooks24.Num(), Heads24.Num(), AsideBlocked24, KidWays24, KidWaysFailed24));
	for (const FRDCrowdMember24& M : Members)
	{
		const USkeletalMeshComponent* B = M.Body.Get();
		const UAnimSingleNodeInstance* Si = B ? B->GetSingleNodeInstance() : nullptr;
		const UAnimationAsset* Playing = Si ? Si->GetAnimationAsset() : nullptr;
		const bool bShown = M.Text && M.Text->IsVisible() && Now < M.SaidUntil;
		Out.Add(FString::Printf(TEXT("member|%d|%d|%.0f|%.0f|%.0f|%.1f|%d|%d|%.1f|%.1f|%.1f|%d|%d|%.1f|%d|%d|%d|%d|%d|%d|%s|%.2f|%d|%d|%s"), M.Id, (int32)M.Kind, M.Pos.X, M.Pos.Y, M.Pos.Z, M.Yaw,
			(int32)M.State, (int32)M.Goal, M.Head24, M.HeadWant24, HeadMeasured24(B), M.Asides24, Now < M.BumpUntil24 ? 1 : 0, M.Lean24, M.Pair24, M.Chase24, M.Flee24,
			bShown ? 1 : 0, (int32)M.Gender24, (int32)M.Clip, Playing ? *Playing->GetName() : TEXT("-"), M.Fade, M.Band, Drawn24(M) ? 1 : 0, *M.Said24.Replace(TEXT("|"), TEXT("/"))));
		if (M.Pair24 >= 0 && M.Id < M.Pair24) Out.Add(FString::Printf(TEXT("pair|%d|%d|%.1f|%d"), M.Id, M.Pair24, M.PairUntil24 - Now, M.PairSaid24));
	}
	for (const TWeakObjectPtr<ARDTownsfolk>& Wt : Folk24)
	{
		const ARDTownsfolk* T = Wt.Get();
		if (!T) continue;
		const ARDTownsfolk::FRDReact24& Rx = T->React24;
		const FVector L = T->GetActorLocation();
		const UTextRenderComponent* Tx = Rx.Text.Get();
		const bool bShown = Tx && Tx->IsVisible() && Now < Rx.SaidUntil;
		Out.Add(FString::Printf(TEXT("folk|%d|%s|%.0f|%.0f|%.0f|%.1f|%.1f|%.1f|%.1f|%d|%d|%d|%d|%d|%d|%s|%s"), G ? G->TownPeople.IndexOfByKey(const_cast<ARDTownsfolk*>(T)) : -1, *T->GetRoleName(), L.X, L.Y, L.Z,
			T->GetActorRotation().Yaw, Rx.Head, Rx.HeadWant, HeadMeasured24(T->GetBody()), Rx.Steps, Rx.Bumps, Now < Rx.BumpUntil ? 1 : 0, Now < Rx.StepUntil ? 1 : 0,
			(Now < Rx.ChaseUntil ? 1 : 0) + (Now >= Rx.ChaseUntil && Now < Rx.RunOffUntil ? 2 : 0), bShown ? 1 : 0, *T->GetMeshClip24(), *Rx.Said.Replace(TEXT("|"), TEXT("/"))));
	}
	return Out;
}

// ================================================================================================ the townsperson's side: what the crowd set, carried out
bool ARDTownsfolk::TickReact24(float Dt, float Now)
{
	FRDReact24& Rx = React24;
	// ---- the line over its head (faced to the camera)
	if (UTextRenderComponent* Tx = Rx.Text.Get())
	{
		const bool bShow = Now < Rx.SaidUntil && !IsHidden();
		if (Tx->IsVisible() != bShow) Tx->SetVisibility(bShow);
		if (bShow)
		{
			Tx->SetWorldLocation(GetActorLocation() + FVector(0.f, 0.f, HalfHeight + 45.f));
			if (const APlayerCameraManager* Cm = UGameplayStatics::GetPlayerCameraManager(this, 0))
				Tx->SetWorldRotation(FRotator(0.f, RDR24Yaw(Cm->GetCameraLocation() - GetActorLocation()), 0.f));
		}
	}
	if (!Rx.bActive) return false;
	const FVector L = GetActorLocation();
	const float MeshYaw = Gen && Gen->Townsfolk.IsValidIndex(Def) ? Gen->Townsfolk[Def].MeshYaw : -90.f;
	// ---- the stagger: its Hit clip once, else its body leaning away about its feet; pushed a little
	if (Now < Rx.BumpUntil)
	{
		const float T = FMath::Clamp(1.f - (Rx.BumpUntil - Now) / FMath::Max(Rx.BumpLen, 0.1f), 0.f, 1.f);
		if (!Rx.bBumping)
		{
			Rx.bBumping = true;
			UAnimationAsset* H = WorkClip(TEXT("Hit"));
			Rx.bLean = H == nullptr;
			if (H && Body) { CurAnim = H; CurRate = 1.f; Body->PlayAnimation(H, false); Body->SetPlayRate(1.f); }
		}
		SetActorLocation(L + Rx.BumpAway * (120.f * (1.f - T)) * Dt, true);
		if (Rx.bLean && Body)
		{
			const FVector Ax = FVector::CrossProduct(FVector::UpVector, Rx.BumpAway.GetSafeNormal2D());
			if (!Ax.IsNearlyZero())
				Body->SetWorldRotation(FQuat(Ax.GetSafeNormal(), FMath::DegreesToRadians(14.f * FMath::Sin(PI * T))) * (GetActorQuat() * FRotator(0.f, MeshYaw, 0.f).Quaternion()));
		}
		return true;
	}
	if (Rx.bBumping)
	{
		Rx.bBumping = false;
		if (Rx.bLean && Body) Body->SetRelativeRotation(FRotator(0.f, MeshYaw, 0.f));
		Rx.bLean = false; CurAnim = nullptr;
		// (back to what it was doing: its work's clip at its place of work, else its walk or its stand)
		UAnimationAsset* Wc = Act == 3 ? WorkClip(WorkKind()) : nullptr;
		if (Wc) PlayAnim(Wc, 1.f); else SetClip(Path.Num() > 0);
	}
	// ---- the side step: eased in and out, then its way again
	if (Now < Rx.StepUntil)
	{
		Rx.bStepping = true;
		const float Left = Rx.StepUntil - Now;
		const float V = 170.f * FMath::Clamp(FMath::Min(Left, 0.6f - Left) * 5.f + 0.3f, 0.3f, 1.f);
		SetActorLocation(L + Rx.StepDir * V * Dt, true);
		SetClip(true);
		return true;
	}
	if (Rx.bStepping)
	{
		Rx.bStepping = false;
		// (walking: its way's next point is still ahead; standing at a post with no round to walk: back where it stood)
		if (Path.Num() == 0 && Wander <= 0.f && FVector::Dist2D(L, Rx.StepFrom) > 30.f) Path.Add(FVector(Rx.StepFrom.X, Rx.StepFrom.Y, L.Z));
		SetClip(Path.Num() > 0);
	}
	// ---- a child after her (within 3 m: it waits there, facing her), then running off
	const bool bChase = Now < Rx.ChaseUntil, bOff = !bChase && Now < Rx.RunOffUntil;
	if (bChase || bOff)
	{
		const APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0);
		if (Her)
		{
			Rx.bChasing = true;
			FVector To = Her->GetActorLocation() - L; To.Z = 0.f;
			const float Dd = To.Size();
			const float HerV = Her->GetVelocity().Size2D();
			FVector Dir = FVector::ZeroVector; float Sp = 0.f;
			if (bChase && Dd > 170.f) { Dir = To / Dd; Sp = FMath::Clamp(HerV * 1.05f, Dd > 400.f ? 520.f : 300.f, 650.f); }
			else if (bOff && Dd > 1.f) { Dir = -To / Dd; Sp = 360.f; }
			if (Sp > 0.f)
			{
				SetActorLocation(L + Dir * Sp * Dt, true);
				SetActorRotation(FRotator(0.f, FMath::FixedTurn(GetActorRotation().Yaw, RDR24Yaw(Dir), 600.f * Dt), 0.f));
				if (UAnimationAsset* Rc = WorkClip(TEXT("Run"))) PlayAnim(Rc, 1.f);
				else if (WalkAnim) PlayAnim(WalkAnim, FMath::Clamp(Sp / FMath::Max(ClipSpeed, 10.f), 0.5f, 2.6f));
			}
			else
			{
				SetActorRotation(FRotator(0.f, FMath::FixedTurn(GetActorRotation().Yaw, RDR24Yaw(To), 600.f * Dt), 0.f));
				if (IdleAnim) PlayAnim(IdleAnim, 1.f);
			}
			return true;
		}
	}
	if (Rx.bChasing) { Rx.bChasing = false; Path.Reset(); SetClip(false); NextTrip = Now + 2.f; }
	Rx.bActive = Now < Rx.BumpUntil || Now < Rx.StepUntil || Now < Rx.ChaseUntil || Now < Rx.RunOffUntil;
	return false;
}
