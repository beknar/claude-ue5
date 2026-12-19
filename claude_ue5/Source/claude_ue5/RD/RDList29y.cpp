// The user's list of 2026-12-17 (docs/improvements29.txt; the plan docs/improvements29_plan.md), PR 21b: behaviours of the wilds.
//
// The kinds come from the generator's WildBehave29 table (980 behave, SourceArt/list29/behave29.json): a monster looks its kind up there on
// its first tick out in the wilds (bOpenGround on a wild generator, not her ally, not a hovering one or the final boss); in a dungeon, a cave
// or a town nothing here runs. Every rule asks rd.WildBehave29 (1; 0: the wilds' monsters as PR 21a left them, any buried one raised and
// every lift taken off at once):
//   - pack (the werewolf, the Ripper Hound, the raptors): the pack's members on her within 30 m take turns at her, one at a time (the one
//     nearest her when the last one's blow is done or its turn of rd.WildPackTurn29 s runs out); the others hold a ring of rd.WildPackRing29
//     round her, spaced evenly with the one at her, walking round her to their places, facing her, and strike only when she comes to them;
//   - rise (the insect men, the lurker) and drop (the Nun, the spiders): unseen (hidden, no block to her, no mark on her maps, none of her aim)
//     until she comes within rd.WildAmbushNear29 or it is struck or hunts; then it comes up out of the ground (its body eased up from under
//     the ground over 1.2 s) or down from over her (from its height, falling 0.6 s) and fights; idle again 20 s after, she 25 m off, it
//     hides again where it stands. A hidden Rogue passes by it;
//   - caster (a kind that shoots: the Infernal Archmage, the Antlered Caster...): it keeps rd.WildCasterKeep29 off her and shoots; when she
//     closes within 0.55 of it, it blinks away to that distance (every rd.WildBlinkWait29 s), else steps back;
//   - charge (the bull, the ram fiend, the destroyer, the warlord...): from 6 to 18 m off it runs at her at rd.WildChargeSpeed29 times its
//     chase (for as long as its run-up and the way to her take at that speed, and a margin), and a blow that lands from the charge knocks
//     her down: held rd.WildKnockHold29 s and thrown rd.WildKnock29 cm/s off it and up (not a blow her shield took, nor on the horse or in
//     water);
//   - swoop (the dragon): its body lifted rd.WildSwoopHeight29 times its height over its capsule (which stays on the ground, so its foe's
//     reach and the lose rules are unchanged) circling her at rd.WildSwoopRing29, then diving at her (its body coming down with the distance
//     left), striking, and climbing away; its flight clip while it is high.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDMonster.h"
#include "RD/RDCombat.h"
#include "RD/RDSection.h"
#include "RD/RDMistward.h"
#include "Animation/AnimationAsset.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"
#include "Engine/World.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList29y, Log, All);

static TAutoConsoleVariable<int32> CVarRDWildBehave29(TEXT("rd.WildBehave29"), 1,
	TEXT("The list of 2026-12-17, PR 21b: the wilds' behaviours from WildBehave29 (packs round her, ambushers out of the ground or from ")
	TEXT("above, casters keeping off, chargers knocking her down, the dragon swooping; 0: the wilds' monsters as before)"));
static TAutoConsoleVariable<float> CVarRDWildPackRing29(TEXT("rd.WildPackRing29"), 500.f,
	TEXT("PR 21b: the ring a pack's members hold round her while one of them is at her (cm)"));
static TAutoConsoleVariable<float> CVarRDWildPackTurn29(TEXT("rd.WildPackTurn29"), 5.f,
	TEXT("PR 21b: the longest a pack's member is at her before another takes its turn (s)"));
static TAutoConsoleVariable<float> CVarRDWildAmbushNear29(TEXT("rd.WildAmbushNear29"), 900.f,
	TEXT("PR 21b: how near she comes before a hidden ambusher rises or drops (cm)"));
static TAutoConsoleVariable<float> CVarRDWildCasterKeep29(TEXT("rd.WildCasterKeep29"), 1100.f,
	TEXT("PR 21b: the distance a caster keeps from her (cm; at most 0.85 of its range)"));
static TAutoConsoleVariable<float> CVarRDWildBlinkWait29(TEXT("rd.WildBlinkWait29"), 6.f,
	TEXT("PR 21b: the wait between a caster's blinks away from her (s)"));
static TAutoConsoleVariable<float> CVarRDWildChargeSpeed29(TEXT("rd.WildChargeSpeed29"), 2.2f,
	TEXT("PR 21b: a charger's speed times its chase speed (at most 950 cm/s)"));
static TAutoConsoleVariable<float> CVarRDWildKnock29(TEXT("rd.WildKnock29"), 700.f,
	TEXT("PR 21b: the speed a charger's blow throws her off it (cm/s; up 0.55 of it)"));
static TAutoConsoleVariable<float> CVarRDWildKnockHold29(TEXT("rd.WildKnockHold29"), 1.2f,
	TEXT("PR 21b: how long she is down after a charger's blow (s)"));
static TAutoConsoleVariable<float> CVarRDWildSwoopHeight29(TEXT("rd.WildSwoopHeight29"), 1.f,
	TEXT("PR 21b: a swooper's height times its kind's (behave29.json)"));
static TAutoConsoleVariable<float> CVarRDWildSwoopRing29(TEXT("rd.WildSwoopRing29"), 1800.f,
	TEXT("PR 21b: the ring a swooper circles her at before it dives (cm)"));

namespace
{
	enum : int32 { RDL29yNone = 0, RDL29yPack = 1, RDL29yRise = 2, RDL29yDrop = 3, RDL29yCaster = 4, RDL29yCharge = 5, RDL29ySwoop = 6 };
	const TCHAR* RDL29yKindName(int32 InKind)
	{
		static const TCHAR* Names[] = { TEXT("none"), TEXT("pack"), TEXT("rise"), TEXT("drop"), TEXT("caster"), TEXT("charge"), TEXT("swoop") };
		return InKind >= 0 && InKind <= RDL29ySwoop ? Names[InKind] : TEXT("unresolved");
	}
	int32 RDL29yKindOf(FName InKind)
	{
		const FString S = InKind.ToString().ToLower();
		if (S == TEXT("pack")) return RDL29yPack;
		if (S == TEXT("rise")) return RDL29yRise;
		if (S == TEXT("drop")) return RDL29yDrop;
		if (S == TEXT("caster")) return RDL29yCaster;
		if (S == TEXT("charge")) return RDL29yCharge;
		if (S == TEXT("swoop")) return RDL29ySwoop;
		return RDL29yNone;
	}
	/** a bearing in degrees, 0 to 360 */
	float RDL29yBearing(const FVector& From, const FVector& To)
	{
		const float A = FMath::RadiansToDegrees(FMath::Atan2(To.Y - From.Y, To.X - From.X));
		return A < 0.f ? A + 360.f : A;
	}
	FVector RDL29yDir(float Deg) { const float Rr = FMath::DegreesToRadians(Deg); return FVector(FMath::Cos(Rr), FMath::Sin(Rr), 0.f); }
	/** an angle in degrees wrapped to 0..360 (FMath::Fmod keeps the sign of a negative angle: round m29i's -8.5 degrees stayed -8.5) */
	float RDL29yWrap(float Deg) { const float W = FMath::Fmod(Deg, 360.f); return W < 0.f ? W + 360.f : W; }
}

// ======================================================================================== the generator's side
bool ARDDungeonGenerator::WildBehave29On() { return CVarRDWildBehave29.GetValueOnGameThread() != 0; }

const FRDWildBehave29* ARDDungeonGenerator::WildBehaveOf29(FName Def) const
{
	for (const FRDWildBehave29& B : WildBehave29) if (B.Def == Def) return &B;
	return nullptr;
}

void ARDDungeonGenerator::Knock29(ARDMonster* By, URDCombatComponent* Pc)
{
	if (!By || !Pc || Pc->IsDead()) return;
	ACharacter* HerChar = Cast<ACharacter>(Pc->GetOwner());
	if (!HerChar) return;
	// (a blow her shield took, or her on the horse or swimming: not knocked down; counted)
	if (Pc->bLastBlowAbsorbed || IsMounted() || IsSwimming()) { ++KnockSkipped29; return; }
	FVector Off = (HerChar->GetActorLocation() - By->GetActorLocation()).GetSafeNormal2D();
	if (Off.IsNearlyZero()) Off = By->GetActorForwardVector().GetSafeNormal2D();
	const float Sp = FMath::Max(0.f, CVarRDWildKnock29.GetValueOnGameThread());
	const FVector Vel = Off * Sp + FVector(0, 0, Sp * 0.55f);
	// (held first: the hold stops her movement, and the throw is taken by her movement's next step)
	Pc->HoldFor(FMath::Max(0.f, CVarRDWildKnockHold29.GetValueOnGameThread()));
	HerChar->LaunchCharacter(Vel, true, true);
	++Knocks29; KnockAt29 = GetWorld()->GetTimeSeconds(); KnockBy29 = By->MonsterName.ToString(); KnockVel29 = Vel;
	KnockFrom29 = HerChar->GetActorLocation();
	UE_LOG(LogRDList29y, Log, TEXT("RDBEHAVE29 knock by %s v (%.0f, %.0f, %.0f) at (%.0f, %.0f, %.0f)"), *KnockBy29, Vel.X, Vel.Y, Vel.Z, KnockFrom29.X, KnockFrom29.Y, KnockFrom29.Z);
}

TArray<FString> ARDDungeonGenerator::GetWildBehave29() const
{
	TArray<FString> Out;
	for (const FRDWildBehave29& B : WildBehave29)
		Out.Add(FString::Printf(TEXT("%s|%s|%.0f|%s"), *B.Def.ToString(), *B.Kind.ToString(), B.Height, B.FlyClip ? *B.FlyClip->GetName() : TEXT("")));
	return Out;
}

FString ARDDungeonGenerator::GetBehaveOf29(ARDMonster* Mon) const
{
	if (!Mon) return FString();
	return Mon->BehaveLine29();
}

FString ARDDungeonGenerator::GetKnock29() const
{
	const URDCombatComponent* Pc = PlayerCombat;
	const float Ago = GetWorld() ? GetWorld()->GetTimeSeconds() - KnockAt29 : -1.f;
	return FString::Printf(TEXT("%d|%.2f|%s|%.0f|%.0f|%.0f|%d|%d"), Knocks29, Ago, *KnockBy29, KnockVel29.X, KnockVel29.Y, KnockVel29.Z,
		(int32)(Pc && Pc->IsHeld()), KnockSkipped29);
}

void ARDDungeonGenerator::ResetBehave29()
{
	Knocks29 = 0; KnockSkipped29 = 0; KnockAt29 = -100.f; KnockBy29.Reset(); KnockVel29 = FVector::ZeroVector; KnockFrom29 = FVector::ZeroVector;
	PackAttacker29 = nullptr; PackTurnUntil29 = 0.f; PackTurnSwings29 = 0; PackAnchor29 = -1.f; PackTurnPicked29 = 0.f;
	for (int32 I = Packers29.Num() - 1; I >= 0; --I) if (!Packers29[I].IsValid()) Packers29.RemoveAtSwap(I);
}

bool ARDDungeonGenerator::BuryAmbusher29(ARDMonster* Mon)
{
	return Mon && Mon->BuryNow29();
}

// ======================================================================================== the monster's side
int32 ARDMonster::BehaveKind29()
{
	if (B29.Kind >= 0) return B29.Kind;
	B29.Kind = RDL29yNone;
	ARDDungeonGenerator* G = Section ? Section->Generator.Get() : nullptr;
	if (!G || !G->bWild || !bOpenGround || bAlly || bFinalBoss || HoverHeight > 0.f || DeathDrop > 0.f) return B29.Kind;
	const FRDWildBehave29* Row = G->WildBehaveOf29(MonsterName);
	if (!Row) return B29.Kind;
	B29.Kind = RDL29yKindOf(Row->Kind);
	if (B29.Kind == RDL29yCaster && !bShoots) B29.Kind = RDL29yNone;          // (a caster that does not shoot would only stand off her)
	B29.Height = Row->Height > 0.f ? Row->Height : (B29.Kind == RDL29ySwoop ? 1200.f : 600.f);
	B29.Fly = Row->FlyClip.Get();
	if (B29.Kind == RDL29yPack) G->Packers29.AddUnique(this);
	return B29.Kind;
}

void ARDMonster::SetLift29(float NewLift)
{
	USkeletalMeshComponent* Sk = GetMesh();
	if (!Sk || NewLift == B29.Lift) return;
	const FVector Rel = Sk->GetRelativeLocation();
	Sk->SetRelativeLocation(FVector(Rel.X, Rel.Y, Rel.Z - B29.Lift + NewLift));
	B29.Lift = NewLift;
	B29.MaxLift = FMath::Max(B29.MaxLift, NewLift);
}

void ARDMonster::Bury29(bool bOn)
{
	UCapsuleComponent* Cap = GetCapsuleComponent();
	if (bOn)
	{
		if (B29.bBuried || bDead) return;
		B29.bBuried = true; B29.bRising = false;
		SetActorHiddenInGame(true);
		if (Cap) { B29.PawnResp = Cap->GetCollisionResponseToChannel(ECC_Pawn); Cap->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore); }
		SetLift29(B29.Kind == RDL29yDrop ? B29.Height : -(2.f * (Cap ? Cap->GetScaledCapsuleHalfHeight() : 90.f) + 30.f));
		GetCharacterMovement()->StopMovementImmediately();
		Path.Reset(); WaitTime = 1.f;
		return;
	}
	if (!B29.bBuried) return;
	B29.bBuried = false;
	SetActorHiddenInGame(false);
	if (Cap) Cap->SetCollisionResponseToChannel(ECC_Pawn, B29.PawnResp);
}

bool ARDMonster::BuryNow29()
{
	const int32 K = BehaveKind29();
	if ((K != RDL29yRise && K != RDL29yDrop) || bDead) return false;
	bAggro = false; bHunting = false; CurrentFoe = nullptr; AttackTime = -1.f;
	Bury29(true);
	return B29.bBuried;
}

void ARDMonster::Spring29()
{
	if (!B29.bBuried) return;
	Bury29(false);
	B29.bRising = true; B29.RiseT = 0.f; B29.RiseFrom = B29.Lift;
	B29.RiseLen = B29.Kind == RDL29yDrop ? 0.6f : 1.2f;
	B29.SprungAt = GetWorld()->GetTimeSeconds();
	++B29.Rises;
	bAggro = true; Path.Reset(); WaitTime = 0.f; ChaseTimer = 0.f; StuckTime = 0.f;
	AttackCooldown = FMath::Max(AttackCooldown, B29.RiseLen);          // (out of the ground before its first blow)
	Roar();
	UE_LOG(LogRDList29y, Log, TEXT("RDBEHAVE29 %s %s from %.0f cm (tick %d at %.2f s, its movement's %d)"), *MonsterName.ToString(), RDL29yKindName(B29.Kind), B29.RiseFrom,
		(int32)IsActorTickEnabled(), GetActorTickInterval(), GetCharacterMovement() ? (int32)GetCharacterMovement()->IsComponentTickEnabled() : -1);
}

bool ARDMonster::StartBlow29()
{
	if (AttackAnims.Num() == 0 || AttackTime >= 0.f) return false;
	ARDDungeonGenerator* G = Section ? Section->Generator.Get() : nullptr;
	const int32 K = R.RandRange(0, AttackAnims.Num() - 1);
	GetMesh()->PlayAnimation(AttackAnims[K], false);
	AttackLen = RDClipLength(AttackAnims[K]);
	AttackHit = FMath::Clamp(HitTimes.IsValidIndex(K) ? HitTimes[K] : 0.3f, 0.05f, FMath::Max(AttackLen, 0.05f));
	AttackTime = 0.f; bHitDone = false;
	bRangedSwing = false; bHealSwing = false; bBeamSwing = false;
	++AttacksMade;
	if (G) G->PlaySoundAt(SndAttack, GetActorLocation());
	VoiceTimer = FMath::Max(VoiceTimer, 2.f);
	return true;
}

void ARDMonster::EndFly29()
{
	USkeletalMeshComponent* Sk = GetMesh();
	UAnimSingleNodeInstance* Si = Sk ? Sk->GetSingleNodeInstance() : nullptr;
	if (B29.Fly.IsValid() && Si && Si->GetAnimationAsset() == B29.Fly.Get() && AttackTime < 0.f && !bDead) { bWalkingAnim = true; SetWalkingAnim(false); }
}

void ARDMonster::TickBehaveBody29(float Dt)
{
	const int32 K = BehaveKind29();
	if (K == RDL29yNone) return;
	ARDDungeonGenerator* G = Section->Generator.Get();
	if (!G) return;
	if (!ARDDungeonGenerator::WildBehave29On())
	{
		// (switched off: whatever was hidden or lifted is put back at once)
		if (B29.bBuried) Bury29(false);
		B29.bRising = false; B29.ChargeLeft = 0.f; B29.Phase = 0; B29.bKnockArmed = false; B29.Role = NAME_None;
		if (B29.Lift != 0.f) { SetLift29(0.f); EndFly29(); }
		return;
	}
	const float Now = GetWorld()->GetTimeSeconds();
	B29.BlinkWait -= Dt; B29.ChargeWait -= Dt;
	// (a charge's blow landed: her down (the hits counted first: its swing may have ended in the frame it landed))
	if (B29.bKnockArmed)
	{
		if (B29.HerLanded > B29.KnockHits) {          // (PR #305's review: a blow that reached her, not one an evade or a ward took)
			 B29.bKnockArmed = false; G->Knock29(this, G->GetPlayerCombat()); }
		else if (AttackTime < 0.f) B29.bKnockArmed = false;
	}
	if (K == RDL29yRise || K == RDL29yDrop)
	{
		if (bDead) { if (B29.bBuried) Bury29(false); B29.bRising = false; if (B29.Lift != 0.f) SetLift29(0.f); return; }
		if (B29.bRising)
		{
			B29.RiseT += Dt;
			const float A = FMath::Clamp(B29.RiseT / FMath::Max(B29.RiseLen, 0.05f), 0.f, 1.f);
			const float Left = K == RDL29yDrop ? 1.f - A * A : 1.f - FMath::SmoothStep(0.f, 1.f, A);
			SetLift29(A >= 1.f ? 0.f : B29.RiseFrom * Left);
			// (round k29's j29i: the Nun sprang and stayed 600 cm up for 2.5 s with its branch "chase": what its descent did is said)
			if (A >= 1.f) { B29.bRising = false; UE_LOG(LogRDList29y, Log, TEXT("RDBEHAVE29 %s down after %.2f s"), *MonsterName.ToString(), B29.RiseT); }
			return;
		}
		if (B29.bBuried || bAlly) return;
		if (bAggro || bHunting) { B29.SprungAt = Now; return; }          // (up and fighting: its 20 s count from its last fight)
		// (unseen at its first tick; idle again 20 s after it rose and her 25 m off: hidden again where it stands)
		const URDCombatComponent* Pc = G->GetPlayerCombat();
		const AActor* HerA = Pc ? Pc->GetOwner() : nullptr;
		const bool bFirst = B29.SprungAt < 0.f;
		if (bFirst || (Now - B29.SprungAt > 20.f && (!HerA || FVector::Dist2D(HerA->GetActorLocation(), GetActorLocation()) > 2500.f))) Bury29(true);
		return;
	}
	if (K == RDL29ySwoop)
	{
		const float H = B29.Height * FMath::Max(0.f, CVarRDWildSwoopHeight29.GetValueOnGameThread());
		if (bDead || !bAggro) { B29.LiftWant = 0.f; B29.Phase = 0; }
		// (up at its height in 1.4 s; down faster, in its dive and its death)
		const float Rate = H / (B29.LiftWant < B29.Lift ? 0.9f : 1.4f);
		SetLift29(FMath::FInterpConstantTo(B29.Lift, FMath::Max(0.f, B29.LiftWant), Dt, FMath::Max(Rate, 100.f)));
		USkeletalMeshComponent* Sk = GetMesh();
		UAnimSingleNodeInstance* Si = Sk ? Sk->GetSingleNodeInstance() : nullptr;
		if (B29.Fly.IsValid() && Si && !bDead && AttackTime < 0.f)
		{
			if (B29.Lift > 150.f) { if (Si->GetAnimationAsset() != B29.Fly.Get()) Sk->PlayAnimation(B29.Fly.Get(), true); }
			else EndFly29();
		}
		// (round m29i: the dragon laid 25 m off her and sent hunting never swooped (roles "None", its lift 0 for 18 s) where rounds i29i and j29i's
		// had, at another point of the grasslands: every 2 s it is not in a swoop, why it is not is said: its combat's branch (the one TickCombat
		// last took), its fight and hunt, its foe, her distance and height off it, TickBehave29's refusal)
		if (!bDead && B29.Phase == 0 && Now - B29.LogT > 2.f)
		{
			B29.LogT = Now;
			const URDCombatComponent* Pc = G->GetPlayerCombat();
			const AActor* HerA = Pc ? Pc->GetOwner() : nullptr;
			const AActor* FoeA = CurrentFoe.Get();
			UE_LOG(LogRDList29y, Log, TEXT("RDBEHAVE29 %s swoop not entered: branch %s, aggro %d, hunting %d (%.1f s left), foe %s, her %.0f cm off, dz %.0f, why %s, aggro distance %.0f, ticks %d"),
				*MonsterName.ToString(), *CombatBranch.ToString(), (int32)bAggro, (int32)bHunting, HuntUntil - Now, FoeA ? *FoeA->GetName() : TEXT("none"),
				HerA ? FVector::Dist2D(HerA->GetActorLocation(), GetActorLocation()) : -1.f, HerA ? SpanZ18(HerA->GetActorLocation().Z) : -1.f, *B29.Why.ToString(),
				G->AggroDistance, SigTicks25);
		}
	}
}

bool ARDMonster::TickAmbush29(float Dt)
{
	const int32 K = BehaveKind29();
	if ((K != RDL29yRise && K != RDL29yDrop) || !B29.bBuried) return false;
	if (!ARDDungeonGenerator::WildBehave29On()) return false;          // (raised by the body's tick)
	ARDDungeonGenerator* G = Section->Generator.Get();
	URDCombatComponent* Pc = G ? G->GetPlayerCombat() : nullptr;
	const AActor* HerA = Pc ? Pc->GetOwner() : nullptr;
	bool bNear = false;
	if (HerA && G->AggroDistance > 0.f && !Pc->IsDead() && !Pc->IsStealthed())
	{
		const FVector Dh = HerA->GetActorLocation() - GetActorLocation();
		bNear = Dh.Size2D() < CVarRDWildAmbushNear29.GetValueOnGameThread() && FMath::Abs(Dh.Z) < 600.f;
	}
	// (struck (any blow sets bAggro), sent hunting, or her near: up it comes, and fights from this frame)
	if (bAggro || bHunting || bNear) { Spring29(); return false; }
	CombatBranch = TEXT("buried");
	B29.Role = TEXT("buried");
	SetWalkingAnim(false);
	return true;
}

bool ARDMonster::Blink29(const FVector& Pl, float Keep)
{
	ARDDungeonGenerator* G = Section->Generator.Get();
	const UCapsuleComponent* Cap = GetCapsuleComponent();
	if (!G || !Cap) return false;
	const FVector Lc = GetActorLocation();
	const float Hh = Cap->GetScaledCapsuleHalfHeight(), Rad = Cap->GetScaledCapsuleRadius();
	FVector Off = (Lc - Pl).GetSafeNormal2D();
	if (Off.IsNearlyZero()) Off = -GetActorForwardVector().GetSafeNormal2D();
	const float Base = FMath::RadiansToDegrees(FMath::Atan2(Off.Y, Off.X));
	static const float Turns[] = { 0.f, 35.f, -35.f, 70.f, -70.f, 110.f, -110.f };
	for (const float T : Turns)
	{
		const FVector Spot = Pl + RDL29yDir(Base + T) * Keep;
		FVector Ground;
		if (!G->WildGroundAt15(Spot, Lc.Z - Hh, Rad, Hh, Ground)) continue;
		if (RangedMuzzleFx) RDMSpawnFx(this, RangedMuzzleFx, Lc, FRotator::ZeroRotator, 1.5f, nullptr, false, true);
		AActor* const Foe = CurrentFoe.Get();
		ArriveAt15(Ground);
		// (ArriveAt15 lets its fight go: it keeps it)
		bAggro = true; CurrentFoe = Foe;
		const FVector NewAt = GetActorLocation();
		SetActorRotation(FRotator(0.f, RDL29yBearing(NewAt, Pl), 0.f));
		if (RangedMuzzleFx) RDMSpawnFx(this, RangedMuzzleFx, NewAt, FRotator::ZeroRotator, 1.5f, nullptr, false, true);
		++B29.Blinks;
		B29.BlinkWait = FMath::Max(0.5f, CVarRDWildBlinkWait29.GetValueOnGameThread());
		UE_LOG(LogRDList29y, Log, TEXT("RDBEHAVE29 %s blinks %.0f cm to %.0f cm off her"), *MonsterName.ToString(), FVector::Dist2D(Lc, NewAt), FVector::Dist2D(NewAt, Pl));
		return true;
	}
	B29.BlinkWait = 1.f;          // (nowhere to stand: tried again in a second)
	return false;
}

bool ARDMonster::TickBehave29(AActor* P, bool bFoePlayer, const FVector& D, float Dist, float Dz, float Gap, float Dt)
{
	const int32 K = BehaveKind29();
	if (K == RDL29yNone || K == RDL29yRise || K == RDL29yDrop) return false;
	ARDDungeonGenerator* G = Section->Generator.Get();
	{
		// (refused: why, for the log and the tests (round m29i's dragon never swooped and said nothing))
		const TCHAR* No = !G || !G->bWild ? TEXT("not_wild") : !ARDDungeonGenerator::WildBehave29On() ? TEXT("switched_off") : !P ? TEXT("no_foe")
			: !bFoePlayer ? TEXT("foe_not_her") : G->AggroDistance <= 0.f ? TEXT("quiet") : nullptr;
		if (No) { B29.Role = NAME_None; B29.Why = No; return false; }
		B29.Why = NAME_None;
	}
	const FVector Lc = GetActorLocation(), Pl = P->GetActorLocation();
	const FVector Fw = D.GetSafeNormal();
	const float Chase = FMath::Min(WalkSpeed * G->ChaseSpeedScale, G->MaxChaseSpeed * MaxChaseScale) * SpeedMul();
	const float Now = GetWorld()->GetTimeSeconds();
	auto Walk = [&](const FVector& Dir, float Spd)
	{
		GetCharacterMovement()->MaxWalkSpeed = Spd;
		FVector Mv = Dir.GetSafeNormal2D();
		Mv = G->LavaSteer29(this, Lc, Mv);
		AddMovementInput(Mv, 1.f);
		const float Vs = GetVelocity().Size2D();
		SetWalkingAnim(Vs > 25.f);
		if (bWalkingAnim) GetMesh()->SetPlayRate(FMath::Clamp(Vs / ClipSpeed, 0.4f, 2.2f));
		StuckTime = FVector::Dist2D(Lc, LastPos) < 30.f * Dt ? StuckTime + Dt : FMath::Max(0.f, StuckTime - Dt);
		LastPos = Lc;
	};
	if (K == RDL29yPack)
	{
		// the pack on her: its members alive, at her, within 30 m of her
		TArray<ARDMonster*, TInlineAllocator<16>> Mates;
		for (int32 I = G->Packers29.Num() - 1; I >= 0; --I)
		{
			ARDMonster* Mo = G->Packers29[I].Get();
			if (!Mo || Mo->bDead) { G->Packers29.RemoveAtSwap(I); continue; }
			if (!Mo->bAggro || Mo->bAlly || Mo->CurrentFoe.Get() != P || FVector::Dist2D(Mo->GetActorLocation(), Pl) > 3000.f) continue;
			Mates.Add(Mo);
		}
		if (Mates.Num() < 2 || !Mates.Contains(this)) { if (Mates.Num() < 2) G->PackAnchor29 = -1.f; B29.Role = TEXT("alone"); return false; }
		// (its turn: one at her at a time, the nearest to her when the last one's blow is done or its time at her is up. Its time runs while it
		// is at her (within 1.5 of its reach), for at most three turns' time from its pick: round m29i's turn of 5 s ran out while the one picked
		// was still on its way in from 15 m, and every new one at her turned the holders round (their way round her is taken from its line))
		const float TurnS = FMath::Max(1.f, CVarRDWildPackTurn29.GetValueOnGameThread());
		ARDMonster* Turn = G->PackAttacker29.Get();
		if (Turn && Mates.Contains(Turn))
		{
			const float TurnGap = FVector::Dist2D(Turn->GetActorLocation(), Pl) - Turn->GetCapsuleComponent()->GetScaledCapsuleRadius() - 36.f;
			if (TurnGap > Turn->Reach * 1.5f && Now - G->PackTurnPicked29 < 3.f * TurnS) G->PackTurnUntil29 = FMath::Max(G->PackTurnUntil29, Now + TurnS);
		}
		const bool bNew = !Turn || !Mates.Contains(Turn)
			|| (!Turn->IsAttacking() && (Now > G->PackTurnUntil29 || Turn->AttacksMade > G->PackTurnSwings29));
		if (bNew)
		{
			ARDMonster* Pick = nullptr; float PickD = 1e18f;
			for (ARDMonster* Mo : Mates)
			{
				if (Mo == Turn && Mates.Num() > 1) continue;
				const float Dm = FVector::DistSquared2D(Mo->GetActorLocation(), Pl);
				if (Dm < PickD) { PickD = Dm; Pick = Mo; }
			}
			Turn = Pick;
			G->PackAttacker29 = Pick; G->PackTurnUntil29 = Now + TurnS; G->PackTurnPicked29 = Now;
			G->PackTurnSwings29 = Pick ? Pick->AttacksMade : 0;
		}
		if (!Turn) { B29.Role = TEXT("alone"); return false; }
		if (Turn == this) { B29.Role = TEXT("attacker"); B29.PackLastTurnT = Now; return false; }
		// (she came to it: it fights back; not the one just back from its turn at her, which goes out to its place)
		if (Gap <= Reach * 0.5f && Now - B29.PackLastTurnT > 3.f) { B29.Role = TEXT("close"); return false; }
		// its place on the ring. The slots stand at fixed bearings from an anchor set as the pack closes in (a new turn leaves them as they
		// were: round k29's j29h), the one at her in the slot nearest its own bearing, the holders in the others.
		// (Round m29i: "circle" 69 times and the three holders crept in to 7 m on the side of the one at her, never round her, the widest gap
		// 330 to 347 degrees. Their bearings were taken from the one at her's snapped slot (the anchor plus 4 x 90 degrees came out over 360,
		// and FMath::Fmod kept a holder's bearing from it negative), and a new one at her every 5 s on its way in from 15 m put each holder
		// on the other side of its line: told to go round one way, then the other, they went nowhere.)
		// Now: each holder's bearing is taken from the actual line of the one at her, wrapped to 0..360, and kept on its side of that line
		// while the same one is at her. While the one at her is still outside the ring, the holders take the free slots in their order round
		// her from its line and go round her that way, never across its line (round i29i: sent back across the others by the shortest way,
		// they stayed bunched); once it is inside the ring its line is no way at the ring's radius, and the holders take the free slots in
		// their order round her that make the least way (no holder passing another), keeping the slots they had when that is near as short.
		const float RingR = FMath::Max(200.f, CVarRDWildPackRing29.GetValueOnGameThread());
		const int32 NMates = Mates.Num();
		const float SlotW29 = 360.f / NMates;
		const float TurnAct = RDL29yBearing(Pl, Turn->GetActorLocation());
		if (G->PackAnchor29 < 0.f) G->PackAnchor29 = TurnAct;
		const float Anchor29 = G->PackAnchor29;
		const int32 TurnSlot = FMath::RoundToInt(RDL29yWrap(TurnAct - Anchor29) / SlotW29) % NMates;
		const bool bTurnOut = FVector::Dist2D(Turn->GetActorLocation(), Pl) > RingR * 0.9f;
		const uint32 TurnId = Turn->GetUniqueID();
		struct FRDL29yHolder { ARDMonster* Mo; float Rel; };
		struct FRDL29ySlot { int32 K; float Rel; };
		TArray<FRDL29yHolder, TInlineAllocator<16>> Hs;
		for (ARDMonster* Mo : Mates)
		{
			if (Mo == Turn) continue;
			float Rel = RDL29yWrap(RDL29yBearing(Pl, Mo->GetActorLocation()) - TurnAct);
			if (Mo->B29.PackRelOf == TurnId && Mo->B29.PackRel >= 0.f)
			{
				if (Mo->B29.PackRel > 270.f && Rel < 90.f) Rel = 359.9f;
				else if (Mo->B29.PackRel < 90.f && Rel > 270.f) Rel = 0.1f;
			}
			Hs.Add(FRDL29yHolder{ Mo, Rel });
		}
		Hs.Sort([](const FRDL29yHolder& A, const FRDL29yHolder& B) { return A.Rel < B.Rel; });
		TArray<FRDL29ySlot, TInlineAllocator<16>> Fs;
		for (int32 Ks = 0; Ks < NMates; ++Ks) if (Ks != TurnSlot) Fs.Add(FRDL29ySlot{ Ks, RDL29yWrap(Anchor29 + Ks * SlotW29 - TurnAct) });
		Fs.Sort([](const FRDL29ySlot& A, const FRDL29ySlot& B) { return A.Rel < B.Rel; });
		const int32 NHold = FMath::Min(Hs.Num(), Fs.Num());
		int32 MyIdx = -1;
		for (int32 I = 0; I < NHold; ++I) if (Hs[I].Mo == this) MyIdx = I;
		if (MyIdx < 0) { B29.Role = TEXT("alone"); return false; }
		int32 BestShift = 0; float BestWrap = 0.f;
		if (!bTurnOut && NHold > 1)
		{
			float BestCost = 1e9f;
			for (int32 Sh = 0; Sh < NHold; ++Sh)
				for (int32 Kw = -1; Kw <= 1; ++Kw)
				{
					float Cost = 0.f;
					for (int32 I = 0; I < NHold; ++I)
					{
						const int32 J = (I + Sh) % NHold;
						Cost += FMath::Abs(Fs[J].Rel + (I + Sh >= NHold ? 360.f : 0.f) + 360.f * Kw - Hs[I].Rel);
						if (Hs[I].Mo->B29.PackSlotN == NMates && Hs[I].Mo->B29.PackSlot == Fs[J].K) Cost -= 25.f;
					}
					if (Cost < BestCost - 0.01f) { BestCost = Cost; BestShift = Sh; BestWrap = 360.f * Kw; }
				}
		}
		const int32 MyJ = (MyIdx + BestShift) % NHold;
		const float Disp = Fs[MyJ].Rel + (MyIdx + BestShift >= NHold ? 360.f : 0.f) + BestWrap - Hs[MyIdx].Rel;
		B29.PackSlot = Fs[MyJ].K; B29.PackSlotN = NMates; B29.PackRel = Hs[MyIdx].Rel; B29.PackRelOf = TurnId; B29.PackDisp = Disp;
		const float SlotB = Anchor29 + Fs[MyJ].K * SlotW29;
		const FVector SlotPt = Pl + RDL29yDir(SlotB) * RingR;
		const float CurB = RDL29yBearing(Pl, Lc);
		if (Now - B29.LogT > 1.f)
		{
			B29.LogT = Now;
			UE_LOG(LogRDList29y, Log, TEXT("RDBEHAVE29 pack %s: turn %s (%.0f deg, %.0f cm, %s), anchor %.0f, slot %d of %d at %.0f, at %.0f deg %.0f cm, rel %.0f, way %.0f, %.0f cm/s, stuck %.2f"),
				*GetName(), *Turn->GetName(), TurnAct, FVector::Dist2D(Turn->GetActorLocation(), Pl), bTurnOut ? TEXT("out") : TEXT("in"), Anchor29, Fs[MyJ].K, NMates,
				RDL29yWrap(SlotB), CurB, FVector::Dist2D(Lc, Pl), Hs[MyIdx].Rel, Disp, GetVelocity().Size2D(), StuckTime);
		}
		if (FVector::Dist2D(Lc, SlotPt) < 90.f)
		{
			B29.Role = TEXT("hold");
			GetCharacterMovement()->MaxWalkSpeed = WalkSpeed * SpeedMul();
			Face(D, Dt); SetWalkingAnim(false);
			return true;
		}
		// (round her to it: a step of at most 50 degrees along the ring at a time; off the others' capsules, and out from her when held)
		const FVector Via = Pl + RDL29yDir(CurB + FMath::Clamp(Disp, -50.f, 50.f)) * RingR;
		FVector Apart = FVector::ZeroVector;
		const float MyRad = GetCapsuleComponent()->GetScaledCapsuleRadius();
		for (ARDMonster* Mo : Mates)
		{
			if (Mo == this) continue;
			FVector Dd = Lc - Mo->GetActorLocation(); Dd.Z = 0.f;
			const float Dl = Dd.Size(), Rr = MyRad + Mo->GetCapsuleComponent()->GetScaledCapsuleRadius() + 120.f;
			if (Dl > 1.f && Dl < Rr) Apart += Dd / Dl * (1.f - Dl / Rr);
		}
		if (StuckTime > 0.5f) Apart += (Lc - Pl).GetSafeNormal2D() * 0.8f;
		const FVector ToVia = (Via - Lc).GetSafeNormal2D();
		FVector Mv = ToVia + Apart * 0.8f;
		if (Mv.IsNearlyZero(0.05f)) Mv = ToVia;
		B29.Role = TEXT("circle");
		Walk(Mv, Chase);
		return true;
	}
	if (K == RDL29yCaster)
	{
		if (!G->bMonsterRanged) { B29.Role = NAME_None; return false; }
		const float Keep = FMath::Min(CVarRDWildCasterKeep29.GetValueOnGameThread(), RangedRange * 0.85f);
		if (Dist < Keep * 0.55f)
		{
			if (B29.BlinkWait <= 0.f && Blink29(Pl, Keep)) { B29.Role = TEXT("blink"); CombatBranch = TEXT("blink29"); return true; }
			if (Gap <= Reach * 0.7f) { B29.Role = TEXT("cornered"); return false; }          // (in its reach and no blink: its blows)
		}
		if (TryShoot(P, D, Dist, Dz, Gap, Dt)) { B29.Role = TEXT("shoot"); CombatBranch = TEXT("shoot"); return true; }
		if (Dist < Keep * 0.85f)
		{
			B29.Role = TEXT("back");
			Walk(-Fw, WalkSpeed * SpeedMul());
			return true;
		}
		// (in its range and waiting its next shot: it stands and faces her; ready and no shot (no sight of her): it comes on)
		if (Dist <= RangedRange && RangedWaitLeft > 0.f)
		{
			B29.Role = TEXT("keep");
			Face(D, Dt); SetWalkingAnim(false);
			return true;
		}
		B29.Role = TEXT("close_in");
		return false;
	}
	if (K == RDL29yCharge)
	{
		if (B29.ChargeLeft > 0.f)
		{
			B29.ChargeLeft -= Dt;
			if (Gap <= Reach * 0.9f)
			{
				B29.ChargeLeft = 0.f; B29.ChargeWait = 6.f;
				Face(D, 1.f);
				if (StartBlow29()) { B29.bKnockArmed = true; B29.KnockHits = B29.HerLanded; ++B29.ChargeBlows; }
				B29.Role = TEXT("blow");
				return true;
			}
			if (B29.ChargeLeft <= 0.f || StuckTime > 0.6f) { B29.ChargeLeft = 0.f; B29.ChargeWait = 3.f; StuckTime = 0.f; ++B29.ChargeSpent; B29.Role = TEXT("spent"); return false; }
			// (straight on, turning little toward her)
			B29.ChargeDir = (B29.ChargeDir * 0.8f + Fw * 0.2f).GetSafeNormal2D();
			B29.Role = TEXT("charge");
			CombatBranch = TEXT("charge29");
			Walk(B29.ChargeDir, FMath::Min(Chase * FMath::Max(1.f, CVarRDWildChargeSpeed29.GetValueOnGameThread()), 950.f));
			return true;
		}
		if (B29.ChargeWait <= 0.f && AttackCooldown <= 0.f && Dist > 600.f && Dist < 1800.f && Dz < 200.f)
		{
			const float ChargeSpd = FMath::Min(Chase * FMath::Max(1.f, CVarRDWildChargeSpeed29.GetValueOnGameThread()), 950.f);
			const float ChargeAcc = FMath::Max(GetCharacterMovement()->MaxAcceleration, 100.f);
			// (long enough to reach her: the way to her reach at its charge's speed, its run-up to that speed at its acceleration, and a margin.
			// Round i29i: the bull laid 14 m off charged once (charges 1) and never knocked her down (knocks 0); a fixed 2.5 s is about what a
			// monster's 600 cm/s2 (RDMonster.cpp's MaxAcceleration) takes to cover 11 to 12 m at the 2.2 times of a 290 cm/s chase, and less
			// than it takes at a slower one: spent short of her, its blows came from its walk, never armed to knock her down)
			B29.ChargeDir = Fw; ++B29.Charges;
			B29.ChargeLeft = FMath::Clamp(FMath::Max(Gap - Reach * 0.9f, 0.f) / FMath::Max(ChargeSpd, 100.f) + ChargeSpd / (2.f * ChargeAcc) + 0.8f, 2.5f, 6.f);
			Roar();
			B29.Role = TEXT("charge");
			CombatBranch = TEXT("charge29");
			Walk(B29.ChargeDir, ChargeSpd);
			return true;
		}
		B29.Role = NAME_None;
		return false;
	}
	if (K == RDL29ySwoop)
	{
		const float H = B29.Height * FMath::Max(0.f, CVarRDWildSwoopHeight29.GetValueOnGameThread());
		const float RingR = FMath::Max(600.f, CVarRDWildSwoopRing29.GetValueOnGameThread());
		const float Fly = FMath::Max(Chase, 450.f);
		if (H <= 0.f) { B29.Role = NAME_None; return false; }
		CombatBranch = TEXT("swoop29");
		if (B29.Phase == 0)
		{
			B29.Phase = 1; B29.PhaseT = 3.5f; B29.Angle = RDL29yBearing(Pl, Lc);
			UE_LOG(LogRDList29y, Log, TEXT("RDBEHAVE29 %s swoop begins %.0f cm off her (dz %.0f), its height %.0f cm"), *MonsterName.ToString(), Dist, Dz, H);
		}
		if (B29.Phase == 1)
		{
			// (up, round her)
			B29.Role = TEXT("circle"); B29.LiftWant = H;
			B29.Angle = FMath::Fmod(B29.Angle + 24.f * Dt, 360.f);
			Walk(Pl + RDL29yDir(B29.Angle) * RingR - Lc, Fly);
			B29.PhaseT -= Dt;
			if (B29.PhaseT <= 0.f && B29.Lift > H * 0.8f) { B29.Phase = 2; B29.PhaseT = 6.f; ++B29.Swoops; B29.MinLiftDive = B29.Lift; }
			return true;
		}
		if (B29.Phase == 2)
		{
			// (down at her, its body coming down with the distance left; at her, its blow)
			B29.Role = TEXT("dive");
			B29.LiftWant = H * FMath::Clamp((Gap - Reach) / FMath::Max(RingR - Reach, 100.f), 0.f, 1.f);
			B29.MinLiftDive = FMath::Min(B29.MinLiftDive, B29.Lift);
			B29.PhaseT -= Dt;
			if (Gap <= Reach * 0.9f)
			{
				Face(D, 1.f);
				StartBlow29();
				B29.LiftWant = 0.f; B29.Phase = 3; B29.PhaseT = 2.5f;
				return true;
			}
			if (B29.PhaseT <= 0.f) { B29.Phase = 3; B29.PhaseT = 2.5f; }
			Walk(Fw, FMath::Max(Fly * 1.4f, 650.f));
			return true;
		}
		// (away from her and up again, then round her once more)
		B29.Role = TEXT("climb"); B29.LiftWant = H;
		B29.MinLiftDive = FMath::Min(B29.MinLiftDive, B29.Lift);
		B29.PhaseT -= Dt;
		if (B29.PhaseT <= 0.f) { B29.Phase = 1; B29.PhaseT = 4.f; B29.Angle = RDL29yBearing(Pl, Lc); }
		Walk(-Fw, Fly);
		return true;
	}
	return false;
}

FString ARDMonster::BehaveLine29() const
{
	// kind|buried|hidden|lift|role|phase|blinks|charges|swoops|rises|aggro|mesh bottom over its feet|max lift|min lift in a dive|branch|
	// charge blows|charges spent|hunting|its foe (her, none, or the foe's name)|her distance off it (cm)|her height off its span (SpanZ18)|its ticks|
	// why its behaviour was refused|its ring slot|its bearing from the line of the one at her|its way left round her to its slot (degrees)
	const UCapsuleComponent* Cap = GetCapsuleComponent();
	const float Feet = GetActorLocation().Z - (Cap ? Cap->GetScaledCapsuleHalfHeight() : 0.f);
	const float Bottom = GetMesh() ? (float)GetMesh()->Bounds.GetBox().Min.Z : Feet;
	const ARDDungeonGenerator* G = Section ? Section->Generator.Get() : nullptr;
	const URDCombatComponent* Pc = G ? G->GetPlayerCombat() : nullptr;
	const AActor* HerA = Pc ? Pc->GetOwner() : nullptr;
	const AActor* FoeA = CurrentFoe.Get();
	const FString FoeS = !FoeA ? FString(TEXT("none")) : FoeA == HerA ? FString(TEXT("her")) : FoeA->GetName();
	return FString::Printf(TEXT("%s|%d|%d|%.0f|%s|%d|%d|%d|%d|%d|%d|%.0f|%.0f|%.0f|%s|%d|%d|%d|%s|%.0f|%.0f|%d|%s|%d|%.0f|%.0f"), RDL29yKindName(B29.Kind), (int32)B29.bBuried, (int32)IsHidden(),
		B29.Lift, *B29.Role.ToString(), B29.Phase, B29.Blinks, B29.Charges, B29.Swoops, B29.Rises, (int32)bAggro, Bottom - Feet, B29.MaxLift, B29.MinLiftDive,
		*CombatBranch.ToString(), B29.ChargeBlows, B29.ChargeSpent, (int32)bHunting, *FoeS,
		HerA ? FVector::Dist2D(HerA->GetActorLocation(), GetActorLocation()) : -1.f, HerA ? SpanZ18(HerA->GetActorLocation().Z) : -1.f, SigTicks25,
		*B29.Why.ToString(), B29.PackSlot, B29.PackRel, B29.PackDisp);
}
