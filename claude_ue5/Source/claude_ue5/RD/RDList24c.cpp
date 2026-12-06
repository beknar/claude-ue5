// The list of 2026-12-05 (docs/improvements24.txt, its plan docs/improvements24_plan.md), PR 3: "the player should be able to block
// with two handed swords like they can with the shield with a stance". A hero of the generator's BlockHeroes2H (the Warrior and the
// Warlock: 964_block24.py) holds the block's keys with a two-handed sword drawn and no shield in her hand: the guard. It takes
// BlockShare2H of a blow (no shield's share, no shield's wear), wears the sword BlockWear2H a blow guarded, and walks as the block
// does. Its pose: her AnimBP's bool Block2H under the block layer (the Warrior's, 964), else BlockClip2H held as the block's paused
// clip (the Warlock). rd.Block2H24 0: no guard (the block of before).
#include "RD/RDCombat.h"
#include "RD/RDDungeonGenerator.h"
#include "HAL/IConsoleManager.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList24c, Log, All);

static TAutoConsoleVariable<int32> CVarRDBlock2H24(TEXT("rd.Block2H24"), 1,
	TEXT("The list of 2026-12-05, PR 3: 1 = a hero of BlockHeroes2H guards with a two-handed sword drawn (the block's keys); 0 = the shield's block only, as before"));

bool URDCombatComponent::IsTwoHandDrawn24() const
{
	const FRDWeaponDef* W = Weapon();
	if (!W || W->bSpell || bTorchHeld) return false;
	return W->WeaponType.ToLower().Contains(TEXT("two handed"));
}

bool URDCombatComponent::CanGuard2H24() const
{
	return CVarRDBlock2H24.GetValueOnGameThread() != 0 && Generator && Generator->HeroBlocks2H() && IsTwoHandDrawn24() && !IsShieldInHand();
}

bool URDCombatComponent::CanBlockNow24() const
{
	if (!Generator) return false;
	return (Generator->HeroBlocks() && IsShieldInHand()) || CanGuard2H24();
}

void URDCombatComponent::GuardBlow24(float& Amount)
{
	// (as the shield's block: a share of what her armour left, counted as a blow blocked; the sword pays for it, not a shield)
	const float Share = FMath::Clamp(Generator->BlockShare2H, 0.f, 0.95f);
	const float Took = Amount * Share;
	Amount -= Took;
	LastGuardShare24 = Share; LastGuardTook24 = Took; LastShieldTook = 0.f;
	++BlockedHits; ++GuardBlows24;
	// (her drawn sword's wear: whole points through WearOut, a share carried to the next blow)
	float Wore = 0.f;
	if (Took > 0.f && WeaponIndex >= 0)
	{
		const int32 Wi = WeaponIndex; const float W0 = GetWeaponWear(Wi);
		GuardWearCarry24 += FMath::Max(0.f, Generator->BlockWear2H);
		while (GuardWearCarry24 >= 1.f) { GuardWearCarry24 -= 1.f; WearOut(Wi); }
		Wore = W0 - GetWeaponWear(Wi);          // (none for a sword that never wears)
	}
	LastGuardWear24 = Wore;
	UE_LOG(LogRDList24c, Verbose, TEXT("RDGUARD24 took %.1f (%.0f%%), %.1f left, the sword worn %.0f"), Took, Share * 100.f, Amount, Wore);
}

bool URDCombatComponent::SetAnimBlock2H24(bool bOn)
{
	USkeletalMeshComponent* M = Body();
	UAnimInstance* AI = M ? M->GetAnimInstance() : nullptr;
	if (!AI) return false;
	if (FBoolProperty* Bp = CastField<FBoolProperty>(AI->GetClass()->FindPropertyByName(TEXT("Block2H"))))
	{
		Bp->SetPropertyValue_InContainer(AI, bOn);
		return true;
	}
	return false;
}
