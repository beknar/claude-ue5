// random_dungeoncombat_level: the player's side of the fighting. The dungeon generator (bCombat) puts this component on
// the player pawn when play begins. It carries the three melee weapons of the generator's Weapons list (a mesh in her
// right hand, for some a shield on her left arm), her hit points and what each weapon does:
//   1 / 2 / 3 (D-pad left / up / right)   draw that weapon
//   left mouse button (X or RT)           attack: one of the weapon's attack clips is played over her locomotion as a
//                                          dynamic montage; at the clip's hit time every monster within the weapon's
//                                          reach and arc in front of her takes the weapon's damage
// Monsters hit her through ApplyDamage. Out of a fight her hit points come back slowly; at 0 she falls, and stands up
// again in the middle of the start section with full hit points. Tests and the demo reel drive the same functions
// (SetScriptedOnly keeps the real keys out).
// What is heard of her comes from here too (the generator's Sounds "Player.*"): a footstep for every stride on the
// ground (walking and running have their own sets; nothing else is heard of her moving), the swing and her effort,
// the weapon landing, her voice when she is hurt or falls. A blow she takes throws
// blood from her (the generator's URDBloodComponent).
// A weapon may be a spell (FRDWeaponDef::bSpell, random_dungeonmagic_level): the cast clip plays the same way, a charge
// burns on her hand until the release, and at the hit time a bolt leaves the hand and flies after the monster she
// turned to (one in front of her within the spell's reach that she can see); it bursts on the first monster or wall it
// meets. E casts it too (the left hand stays on WASD). Sounds "Player.Charge.<spell>", "Player.Cast.<spell>",
// "Player.Hit.<spell>" (the burst).
// The magic levels have a layout of their own (generator bCasterControls): on the gamepad RB attacks with the weapon in
// her hand, LB casts the spell (the one cast alongside it, or the drawn weapon when that is a spell), LT switches
// between walking and running (R on the keyboard), X opens (the generator), D-pad left / up / right draw weapon 1 / 2 / 3.
// random_dungeonmagic_level3 (generator bRogueControls): two daggers (a mesh in each hand) and a crossbow (a spell whose
// bolt is a mesh shot from the weapon, the next bolt lying on it until she has loaded again); the one not drawn is
// carried on her (FRDWeaponDef::HolsterBone). 1 / 2, the mouse wheel or Y switch, the left mouse button or RB uses the
// one in her hands, B rolls: toward the way she is moving (backward when she stands), moved by a root motion source
// while her clip plays in place; blows miss her for most of it (generator RollDodge).
// random_dungeonmagic_level4 (generator Heroes): she is the hero chosen in the menu, and the generator's fields are hers.
// Mana (generator PlayerMaxMana) comes back slowly (ManaPerSecond); a spell takes its ManaCost and is refused without it.
// Melee blows do MeleeBonus more, a ranged weapon's bolts RangedBonus more. Hit points do not come back by themselves
// (RegenPerSecond 0): potions and food do. What she finds in the containers goes into her inventory (I, Tab, the
// gamepad's Start: it pauses the game), with her weapons, which she wields from there.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RDTypes.h"
#include "RDCombat.generated.h"

class ARDDungeonGenerator;
class ARDMonster;
class UStaticMeshComponent;
class USkeletalMeshComponent;
class UFXSystemComponent;
class UFXSystemAsset;
class UPointLightComponent;
class APlayerController;
struct FRDCarry;
struct FRDClipCord;
class URDBowCord;
class UProceduralMeshComponent;

/** mistward6: the key her stealth's look (the Shadow Veil's aura) is kept under among her auras, apart from the veil's own
 *  (whose end would take it off); StartStealth / EndStealth and a stealth carried to another level (RDCarry.cpp) */
static constexpr ERDSpellKind RDStealthAuraKind = (ERDSpellKind)200;

/** the list of 2026-11-11: what a hit on a monster is (the generator's HitElement while it lands): "weapon" for her weapons'
 *  blows, bolts and slashes (Brittle Bones, the hunted mark), a spell's element for a spell (Elemental Ruin), none for a burn's
 *  tick, a burst, a monster's blow (PR #48's review: "no element" had counted as a weapon's blow) */
inline FName RDHitWeapon() { static const FName N(TEXT("weapon")); return N; }
/** a spell weapon's element by a word of its name (one not of the table: its spell's Element is not there) */
inline FName RDElementOfName(FName Name)
{
	const FString S = Name.ToString();
	if (S.Contains(TEXT("Fire")) || S.Contains(TEXT("Ember")) || S.Contains(TEXT("Flame"))) return FName(TEXT("fire"));
	if (S.Contains(TEXT("Frost")) || S.Contains(TEXT("Ice"))) return FName(TEXT("frost"));
	if (S.Contains(TEXT("Lightning")) || S.Contains(TEXT("Shock")) || S.Contains(TEXT("Storm"))) return FName(TEXT("shock"));
	if (S.Contains(TEXT("Dark")) || S.Contains(TEXT("Shadow")) || S.Contains(TEXT("Void"))) return FName(TEXT("shadow"));
	return FName(TEXT("magic"));
}

class URDCombatComponent;

/** the list of 2026-11-07 (docs/improvements8.txt): her move input filtered while she blocks (forward or back only, slowly;
 *  the stick's side turns her). Ticks after her player controller (whose input adds the move) and before her character
 *  movement (which uses it up): the combat component itself ticks during physics, after the movement */
UCLASS(ClassGroup = (RandomDungeon))
class CLAUDE_UE5_API URDMoveFilterComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	URDMoveFilterComponent();
	virtual void TickComponent(float Dt, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	TWeakObjectPtr<URDCombatComponent> Combat;
	TWeakObjectPtr<class AController> OrderedAfter;
	bool bMovementOrdered = false;
};

UCLASS(ClassGroup = (RandomDungeon))
class CLAUDE_UE5_API URDCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URDCombatComponent();
	void Init(ARDDungeonGenerator* InGenerator);

	/** Brokenspire: the rest of her state as she leaves a level, beside her things (the generator's SaveCarry): her statistics,
	 *  what is on her and for how long (potions, food, spells, poison, weakness, slowness, stealth), her cooldowns, her
	 *  dexterity energy, the slashes on her found weapons, the quick bar, the torch lit, her summons; RestoreState puts it back
	 *  once her things are hers again (RDCarry.cpp) */
	void GatherState(FRDCarry& C) const;
	void RestoreState(const FRDCarry& C);
	/** her state as lines, for the tests and the log: "hp|<hp>|<max>", "mana|..", "dex|..", "stat|<name>|<value>",
	 *  "spell|<name>|<casts>", "proc|<slash proc>|<count>", "timed|<name>|<left>|<strength>", "effect|<item>|<kind>|<amount>|<left>",
	 *  "cooldown|<name>|<left>", "quick|<slot>|<entry>", "quickoff|<entry>", "torch|<item>", "slash|<weapon item>|<slash>",
	 *  "summon|<spell>|<share>" (GatherState's, as it reads it now) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Brokenspire") TArray<FString> GetStateLines() const;

	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") int32 Kills = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") int32 AttacksMade = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") int32 HitsLanded = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") int32 HitsTaken = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") int32 Deaths = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") float DamageDealt = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") float DamageTaken = 0.f;

	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") void SelectWeapon(int32 Index);
	/** false while another attack is still going, or she is down */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") bool StartAttack();
	/** an attack with that weapon of the generator's list (the drawn one, or a spell cast alongside it) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") bool StartAttackWith(int32 Index);
	/** the spell cast alongside the drawn weapon (FRDWeaponDef::bAlongside): what the right mouse button and E do */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") bool StartSpell();
	/** the weapon of the attack going on (-1: none) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") int32 GetAttackIndex() const { return AttackTime >= 0.f ? AttackIndex : -1; }
	/** the generator's index of the spell cast alongside (-1: none) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") int32 GetAlongsideSpell() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") void ApplyDamage(float Amount, AActor* From);
	/** full hit points, standing in the middle of the start section */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") void Revive(bool bToStart = true);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") void SetScriptedOnly(bool bOnly) { bScriptedOnly = bOnly; }
	/** tests: a key pressed (or let go) as if on the keyboard, through her player controller: the input mapping, her
	 *  movement and the combat keys read it as a real press. It stays down until it is let go. */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") bool SimulateKey(FKey Key, bool bDown);
	/** tests: a stick or trigger axis (Gamepad_LeftX ...) held at Value as if on the gamepad, until it is set back to 0 */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") bool SimulateAxis(FKey Key, float Value);
	/** the magic levels (generator bCasterControls): walking or running, switched with R or the left trigger. Her
	 *  character's MoveScale reads it from its RunMode variable (pipeline/unreal/819), which this sets. */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") void SetRunMode(bool bRun);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") bool IsRunMode() const { return bRunMode; }
	/** the magic levels: the last input came from a gamepad (the HUD shows its controls) rather than the keyboard and mouse */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") bool IsUsingGamepad() const { return bUsingGamepad; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") float GetHealth() const { return Health; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") float GetMaxHealth() const { return MaxHealth; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") bool IsDead() const { return bDead; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") bool IsAttacking() const { return AttackTime >= 0.f; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") int32 GetWeaponIndex() const { return WeaponIndex; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") FName GetWeaponName() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") float GetWeaponDamage() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") float GetWeaponReach() const;
	/** seconds of the running attack (-1: none) and its length */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") float GetAttackTime() const { return AttackTime; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") float GetAttackLength() const { return AttackLen; }
	/** the weapon in her hand (and the shield), for tests */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") UStaticMeshComponent* GetWeaponMesh() const { return WeaponComp; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") UStaticMeshComponent* GetOffHandMesh() const { return OffHandComp; }
	/** (982's test) how far each hand's weapon is turned by the clip playing, whether a bow's bent string is drawn, and both weapons' places */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") FString GetClipHoldLine() const;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") int32 StepsTaken = 0;
	/** spells: bolts cast, bolts that burst (on a monster / on a wall or at the end of their reach) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") int32 BoltsCast = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") int32 BoltsOnMonsters = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") int32 BoltsElsewhere = 0;
	/** where the last bolt left her hand and where it burst, how far it flew (cm) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") FVector LastBoltFrom = FVector::ZeroVector;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") FVector LastBurstAt = FVector::ZeroVector;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") float LastBoltFlown = 0.f;
	/** the effects on her fists and legs (FRDLimbFx): how many were made; the particles of those not yet destroyed, and how
	 *  many systems have any (tests) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") int32 LimbFxMade = 0;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") int32 GetLimbFxParticles(int32& Systems) const;
	/** every effect of hers with particles now: "<system>|<particles>|<x>|<y>|<z>" (tests: what lingers, and where) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") TArray<FString> GetSpellFxLines() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") bool IsSpell() const;
	/** bolts in the air now, and where (tests, the reel's record) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") TArray<FVector> GetBolts() const;
	/** the monster she turned to for the last attack (none: nothing in reach) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") ARDMonster* GetLastTarget() const { return LastTarget.Get(); }
	/** particles alive now in the spells' effects (charge, bolts, bursts) within Radius of Location (0: anywhere), and in
	 *  how many systems: what is seen, for tests (a count a frame old) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") int32 GetSpellParticles(FVector Location, float Radius, int32& Systems) const;
	/** the charge on her hand burns now */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") bool IsCharging() const;
	/** the next (Step 1) or the one before (-1) of the weapons she draws */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") void NextWeapon(int32 Step);
	/** the roll (generator RollClip): toward Dir (zero: the way she is moving, or backward when she stands; a way behind
	 *  her is a roll backward, facing as she does). False while one is going, just after one, in the air or down */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") bool StartRoll(FVector Dir);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") bool IsRolling() const { return RollTime >= 0.f; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") bool IsRollingBack() const { return RollTime >= 0.f && bRollBack; }
	/** blows miss her now (the middle of a roll) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") bool IsDodging() const;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") int32 Rolls = 0;
	/** blows that missed her because she was rolling */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") int32 DodgedHits = 0;
	/** a weapon carried on her while another is drawn (tests): its mesh, or its off-hand mesh */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") UStaticMeshComponent* GetHolsterMesh(int32 Index, bool bOffHand) const;
	/** the bolt lying ready on the drawn weapon (tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") UStaticMeshComponent* GetLoadedBoltMesh() const { return LoadedBoltComp; }
	/** bolt meshes in flight and stuck where they struck (tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") int32 GetStuckBolts() const { return Stuck.Num(); }
	/** world time she was last hurt / last hit something (HUD) */
	float LastHurtTime = -100.f, LastHitTime = -100.f, DeathTime = -100.f;

	// ---- random_dungeonmagic_level4: mana, the hero's bonuses, her inventory (generator Heroes / Items)
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") float GetMana() const { return Mana; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") float GetMaxMana() const { return MaxMana; }
	/** tests: set her hit points / mana (clamped) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") void SetHealth(float Value) { Health = FMath::Clamp(Value, 0.f, MaxHealth); }
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") void SetMana(float Value) { Mana = FMath::Clamp(Value, 0.f, MaxMana); }
	/** the user's of 2026-12-28 (RDFightSim.cpp): her spells' random numbers begun again from a seed (set once, as she is made, in play) */
	void SeedSpells(int32 Seed) { SpellR.Initialize((int32)HashCombine((uint32)Seed, 0x5E11u)); }
	/** what a blow or bolt of a weapon of the generator's list takes, with her bonus (melee or ranged) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") float GetDamageOf(int32 Index) const;
	/** the share more that weapon does in her hands: her melee or ranged bonus, the ranged weapons' Dexterity ring, her
	 *  hero's TypeBonus and the ring on the types it boosts (the Martial Artist's fists and knives); none on magic */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") float GetBonusOf(int32 Index) const;
	/** the Martial Artist's dash (the generator's DashClip): forward, at the monster ahead within DashSeek when there is
	 *  one (she stops short of it), then her attack with the weapon in her hands. False: no dash for her, or not now */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") bool StartDash();
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") bool IsDashing() const { return bDashing && RollTime >= 0.f; }
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") int32 Dashes = 0;
	/** abilities made from the quick bar (UseAbility: a number key, or ready on the D-pad and the attack button) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") int32 AbilitiesUsed = 0;
	/** the list of 2026-11-10: items used from the quick bar (tests) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") int32 QuickItemsUsed = 0;
	/** the list of 2026-12-03 (item 2): the times something was refused slot one (or her first weapon moved out of it) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") int32 QuickRefusals22 = 0;
	/** the list of 2026-12-03 (item 2): her first weapon, slot one's for good (none: no such weapon, or rd.SlotOne22 0) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List22") FName FirstQuickWeapon22() const;
	/** the list of 2026-11-10: whole stacks broken down at the anvil, gear mended at the anvil (tests) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") int32 StacksBrokenDown = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") int32 AnvilMends = 0;
	/** what the last dash did: how far she meant to go (cm) and the monster it went at (none: straight ahead) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") float LastDashLength = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") TWeakObjectPtr<ARDMonster> LastDashTarget;
	bool bDashing = false;
	/** casts refused for want of mana; world time of the last */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") int32 CastsRefused = 0;
	float NoManaTime = -100.f;
	/** items she carries (the generator's Items by name) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") void AddItem(FName Name, int32 Count = 1);
	/** Count of an item taken from what she carries (a spare copy first) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") void RemoveItem(FName Name, int32 Count = 1) { RemoveCarried(Name, Count); }
	/** nothing carried, no armour on (the generator's RestartPlay) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") void ClearItems();
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") int32 GetItemCount(FName Name) const;
	/** drinks or eats one: false when she has none, or it would do nothing (full hit points or mana, no mana at all) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") bool UseItem(FName Name);
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") int32 ItemsUsed = 0;
	/** what is on her now: her speed's share more (the strongest speed potion), hit points a second (the foods together) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") float GetSpeedBonus() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") float GetRegenPerSecond() const;
	/** her movement's top speed without potions (the character's own) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") float GetBaseWalkSpeed() const;
	struct FEffect { ERDItemKind Kind; float Amount; float Left; FName Item; };
	const TArray<FEffect>& GetEffects() const { return Effects; }
	/** the last thing the inventory did ("Drank a small healing potion  +10 HP") and when (HUD) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") FString Message;
	float MessageTime = -100.f;
	/** a line the HUD shows for a moment (level 5: a container that held nothing) */
	void ShowMessage(const FString& Text) { SetMessage(Text); }
	/** the list of 2026-11-07: her top speed times this in the wilderness (rd.WildRunSpeed; the generator sets it) */
	float WildRunFactor = 1.f;
	/** the eighth phase: on her horse, this many times as fast */
	float MountFactor = 1.f;
	/** the user's of 2026-11-12: her speed swimming (the generator's SwimSpeedMul while she swims) */
	float SwimFactor = 1.f;
	/** a swing, a roll or a block under way (no mounting in one: PR #37's review) */
	bool IsBusyForMount() const { return AttackTime >= 0.f || IsDodging() || bBlocking; }
	// (2026-11-12, PR #53's review: a swim begun breaks off a swing, a roll or a dash under way, as a roll breaks off a swing: its
	// blow would have landed from the water)
	void BreakOffMoves() { if (AttackTime >= 0.f) EndAttack(); EndRoll(); SetBlocking(false); }
	/** the list of 2026-11-12: the pointer up or down for the big map, whatever it was (the Escape menu sets the cursor itself) */
	void SetPointerShown(bool bShow)
	{
		// (PR #54's review: with no controller ShowPointer does nothing, and the flag must not be left the other way round)
		const bool bWas = bPointerShown; bPointerShown = !bShow; ShowPointer(bShow);
		if (bPointerShown != bShow) bPointerShown = bWas;
	}
	void RefreshWalkSpeed() { UpdateWalkSpeed(); }
	/** the inventory (I or Tab, the gamepad's Start): a list of her weapons, then the items she carries. Open, the game is
	 *  paused; W / S or the arrows, the wheel, the D-pad move the cursor, Enter, Space, E, the left mouse button or A
	 *  wield or use the one under it; I, Tab, Start or B close it. The generator works it every tick, paused or not. */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") void SetInventoryOpen(bool bOpen);
	/** the open inventory pauses the game (off for the demo reel: the Movie Render Queue renders a world that goes on) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") bool bInventoryPausesGame = true;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") bool IsInventoryOpen() const { return bInventoryOpen; }
	/** the list of 2026-11-08b: the gamepad's Start let go within half a second with nothing open (the generator's TickMenu
	 *  reads Start: held longer it opens the Escape menu); the inventory takes it as its toggle, once */
	bool bStartTapped = false;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") int32 GetInventoryCursor() const { return InventoryCursor; }
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") void MoveInventoryCursor(int32 Step);
	/** wields the weapon / uses the item under the cursor */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") bool UseInventoryEntry();
	/** the inventory's lines: "weapon|Sword" (her weapons, in the generator's order; a found one "weapon|<name>|<left>|
	 *  <full>"), then "item|<name>|<count>" (potions, food), "repair|<name>|<count>" (repair items), "armour|<name>|<1 when
	 *  she wears it>|<durability left>|<full>", "component|<name>|<count>" (crafting materials), "carried|<name>|<count>"
	 *  (weapons her hero cannot wield) (tests, HUD) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") TArray<FString> GetInventoryLines() const;
	/** every line whatever the tab (the third list's tabs show one tab's of them; weapons then stacked:
	 *  "weapon|<name>|<left>|<full>|<index>|<count>|<slash>", and "slash|<name>|<count>", "key|<name>|<count>",
	 *  "helmet|<1 hidden>|<set>") */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") TArray<FString> GetAllInventoryLines() const;
	/** mistward (the generator's bMouseUI): the list's rows as the HUD drew them last ("<index>|<x0>|<y0>|<x1>|<y1>", canvas
	 *  pixels), the first row shown, and the first row the wheel scrolled to (-1: the list follows the cursor) (tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") TArray<FString> GetListRows() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") int32 GetListFirst() const { return ListFirst; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") int32 GetListScroll() const { return ListScroll; }
	/** the pointer is shown (the inventory open with the mouse in use) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") bool IsPointerShown() const { return bPointerShown; }
	/** things used with a click (tests) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") int32 MouseUses = 0;
	/** the HUD's rows (written by ARDHUD::DrawInventory each frame) */
	TArray<TPair<int32, FBox2D>> ListRows;
	int32 ListFirst = 0, ListFit = 0, ListCount = 0, ListScroll = -1;

	// ---- random_dungeonmagic_level5: armour (an item of kind Armour she carries). Worn, its meshes (the fit made for her
	// hero) follow her body's pose; a blow on her takes its share less. One set at a time: wearing another takes the first
	// off; wearing the one she has on takes it off.
	/** puts the set on (or takes it off when she wears it): false when she does not carry it or it was not made for her */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") bool WearArmour(FName Item);
	/** the list of 2026-11-20's seventeenth phase: the strongest warm (ERDItemKind::Warmth) or cool (Cooling) buff on her */
	float GetClimateBuff15(ERDItemKind K) const;
	/** for the tests: the climate's buff against the cold (bCold) or the heat, as the climate reads it (its kinds are hidden from Python) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Cave16") float GetClimateGuard16(bool bCold) const { return GetClimateBuff15(bCold ? ERDItemKind::Warmth : ERDItemKind::Cooling); }
	/** tests: the effects an item put on her taken off (a step puts back what it changed) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") int32 RemoveEffectsOf15(FName Item) { const int32 N = Effects.RemoveAll([Item](const FEffect& E) { return E.Item == Item; }); UpdateWalkSpeed(); return N; }
	/** a buff's words (an item's), an effect's on her (the chip's or the inventory's line), the chip's picture: one place for every reader */
	static FString BuffWords15(FName Kind, float Amount, float MaxHealth);
	static FString EffectWords15(const FEffect& E, float MaxHealth, bool bChip);
	FName EffectIcon15(const FEffect& E) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") void TakeOffArmour();
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") FName GetWornArmour() const { return WornArmour; }
	/** the share of a blow her armour takes off (0: none) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") float GetArmour() const;
	/** the worn set's meshes on her (tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") TArray<USkeletalMeshComponent*> GetArmourMeshes() const;
	/** tests: whether the worn armour follows her body as she is posed now, for a spread of the armour's vertices (Samples
	 *  in all) skinned on the CPU as they are drawn. Her skin: each one's nearest vertex of her body in the reference pose,
	 *  the change of their distance (cm; a plate skirt's vertex nearest the other leg changes as she runs). Her bones: a
	 *  vertex moved by one bone alone (98 %), its distance from where her bone of that name puts it (cm), and the same
	 *  had the armour stayed in its reference pose. Returns [skin samples, skin median, skin p95, bone samples, bone p95,
	 *  bone max, bone p95 left in the reference pose]; empty when a mesh's vertices cannot be read */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") TArray<float> MeasureArmourFollow(int32 Samples = 400);
	/** a blow's damage before her armour and what it did (tests) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") float LastBlowBefore = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") float LastBlowTaken = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") int32 ArmourChanges = 0;
	void TickInventory(APlayerController* PC);
	/** armour's durability (the item's Durability): what is left of a set she carries (0, 0: none / it never wears). Each
	 *  blow that reaches her takes 1 off the worn set; at 0 it takes off half its share. A set found again while she carries
	 *  it is not kept twice: its pieces mend the one she has to full. */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") float GetArmourWear(FName Item) const { const float* W = ArmourWear.Find(Item); return W ? *W : 0.f; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") float GetArmourDurability(FName Item) const;
	/** the list of 2026-11-10: a set of armour's or a shield's full durability (what a repair item mends; 0: neither) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") float GetGearDurability(FName Item) const;
	/** tests and the reel: set what is left of a set's durability */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") void SetArmourWear(FName Item, float Value);
	/** the share of her speed the worn set takes (0: none) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") float GetArmourSlow() const;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") int32 ArmourWornOut = 0;

	// ---- random_dungeonmagic_level5: repairs. Enter on a repair item in the inventory lists what it can mend (her armour
	// sets, the weapons she found); Enter on one gives it back the item's share of its full durability (up to full) and
	// uses the item up; Backspace or B goes back to the inventory.
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") bool BeginRepair(FName Item);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") void CancelRepair();
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") bool IsPickingRepair() const { return !RepairWith.IsNone(); }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") FName GetRepairItem() const { return RepairWith; }
	/** what the repair item can mend: "armour|<set>|<left>|<full>|<after>", "weapon|<index>|<name>|<left>|<full>|<after>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") TArray<FString> GetRepairLines() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") int32 GetRepairCursor() const { return RepairCursor; }
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") void MoveRepairCursor(int32 Step);
	/** mends the line under the cursor (or Line, when 0 or more) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") bool RepairEntry(int32 Line = -1);
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") int32 ItemsRepaired = 0;

	// ---- random_dungeonmagic_level5: crafting at an anvil (the generator opens it: F or X at an anvil). The game pauses as
	// for the inventory; W / S choose a recipe, Enter makes it, F, I, Tab, Backspace or B close it.
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") void SetCraftingOpen(bool bOpen);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") bool IsCraftingOpen() const { return bCraftOpen; }
	/** the list of 2026-11-04: where the panel is opened: none an anvil, "Oven" a town kitchen's oven (its recipes only) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") void SetCraftStation(FName Station) { CraftStation = Station; CraftCursor = 0; }
	/** the list of 2026-11-16's sixth phase (RDList14e.cpp): an item's buff put on her; the strongest blows-taken-less and blows-more
	 *  buffs on her now (shares) */
	bool AddBuff14(const FRDItemDef& It);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") float GetResistBuff14() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") float GetMightBuff14() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") FName GetCraftStation() const { return CraftStation; }
	FName CraftStation;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") int32 GetCraftCursor() const { return CraftCursor; }
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") void MoveCraftCursor(int32 Step);
	/** the recipes: "recipe|<item>|<1 she can make it>|<part label>:<have>:<need>;..." */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") TArray<FString> GetCraftLines() const;
	/** how many of a recipe part she carries (any of its kinds together) */
	int32 PartHave(const FRDRecipePart& Part) const;
	/** what making a recipe takes of each kind, all its parts drawn from one count (false: she lacks some) */
	bool PlanCraft(const FRDRecipe& Recipe, TMap<FName, int32>& Take) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") bool CanCraft(FName Item) const;
	/** makes one (false: no such recipe, or she lacks what it takes); uses the parts up */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") bool Craft(FName Item);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") bool CraftEntry();
	/** the list of 2026-11-10: the button held on a line to break down: every one of that thing she has (the one in her hands or
	 *  worn kept); how many were broken down */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") int32 CraftEntryAll();
	/** the list of 2026-11-10: a worn found weapon ("w<index>") or shield or set of armour ("g<item>") mended to full at the anvil
	 *  for half of what it breaks down into (rounded up) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") bool MendAtAnvil(const FString& Code);
	/** half of each material an item breaks down into: "<item>:<she has>:<it takes>;..." and whether she has it all */
	FString MendParts(FName Item, const FString& Type, bool& bCan) const;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") int32 ItemsCrafted = 0;
	/** the frame the crafting panel was shut on (the generator's F, read after it in the same frame, must not open it again) */
	uint64 CraftClosedFrame = 0;

	// ---- random_dungeonmagic_level5: weapons found in the containers (items of kind Weapon). One her hero can wield (the
	// item has a fit for her) joins her weapons as she finds it, with its durability: every attack of it that hits a monster
	// (a blow, a bolt) takes 1 off, and at 0 it breaks and is gone (she draws the next one). The weapons she starts with
	// never break. One she cannot wield stays among her items.
	/** what is left of a weapon's durability, and its full durability (0, 0: it never breaks) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") float GetWeaponWear(int32 Index) const { return Wear.IsValidIndex(Index) ? Wear[Index] : 0.f; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") float GetWeaponDurability(int32 Index) const;
	/** weapons that broke */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") int32 WeaponsBroken = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") FName LastBroken;
	/** found weapons she took up (wieldable) / kept as items (not for her) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") int32 WeaponsTaken = 0;
	/** tests: set what is left of a weapon's durability */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") void SetWeaponWear(int32 Index, float Value) { if (Wear.IsValidIndex(Index)) Wear[Index] = Value; }
	/** the hero's own weapons again, the first drawn (the generator's RestartPlay) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") void ResetWeapons();
	/** a weapon item: she takes it up (true) or it is not made for her hero (false) */
	bool TakeWeapon(FName Item);
	/** the sound name of a weapon (its SoundKey, else its name) */
	static FName WeaponSound(const FRDWeaponDef& W) { return W.SoundKey.IsNone() ? W.Name : W.SoundKey; }
	/** the sound of a weapon's blow landing ("Player.Hit.<its sound>") */
	static FName HitSoundOf(const FRDWeaponDef& W) { return FName(*(TEXT("Player.Hit.") + WeaponSound(W).ToString())); }

	// ---- random_dungeonmagic_level5: the spell table (the generator's Spells). A spell of her weapons (FRDWeaponDef::SpellIndex)
	// does at its release what its Kind says; spells have cooldowns; tomes teach new ones (Learns on her hero's card).
	// Monsters' abilities poison, weaken or slow her; Dispel Hex ends them. Rings add to her mana, hit points or ranged
	// damage. At an anvil she breaks the weapons she found down into crafting materials.
	bool IsScriptedOnly() const { return bScriptedOnly; }
	/** seconds before a weapon of the generator's list can be cast again (0: ready) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Spells") float GetCooldownLeft(int32 Index) const;
	/** the spell joins her weapons (false: her hero does not learn its type, or she knows it) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Spells") bool LearnSpell(FName Spell);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Spells") bool KnowsSpell(FName Spell) const;
	/** the mana pool her known spells give her (her hero's TomeMana: the Mage's Null Sanctum 220, Apocalypse 300; 0: none) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Spells") float GetTomeMana() const;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Spells") int32 SpellsLearned = 0;
	/** spells released (each kind's own count: tests), blows a ward took, blows turned back, deaths cheated, blows she
	 *  slipped under a veil, blows a sanctum or rune took */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Spells") TMap<FName, int32> SpellsReleased;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Spells") int32 WardBlocks = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Spells") int32 Reflected = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Spells") int32 PactSaves = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Spells") int32 Evaded = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Spells") int32 ZoneBlocks = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Spells") int32 CooldownRefusals = 0;
	/** hit points back (a drain, a dark fire's burn) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Spells") void HealBy(float Amount);
	/** a burn's or a cloud's hurt counts as hers */
	void CountSpellDamage(float Amount);
	/** monsters do not see her (Shadow Veil) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Spells") bool IsVeiled() const;
	// ---- mistward_castle (docs/improvements6.txt, RDMistward6.cpp): the Rogue's stealth and her dexterity energy
	/** stealth for her hero's StealthSeconds at its StealthCost of her energy (again while in it: it ends); false: not hers,
	 *  or too little energy (it says so) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward6") bool StartStealth();
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward6") void EndStealth(const FString& Why);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward6") bool IsStealthed() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward6") float GetStealthLeft() const;
	/** monsters do not see her: veiled or in stealth */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward6") bool IsHidden() const { return IsVeiled() || IsStealthed(); }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward6") float GetDexEnergy() const { return DexEnergy; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward6") float GetMaxDexEnergy() const { return MaxDexEnergy; }
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward6") void SetDexEnergy(float Value);
	/** the stealth's cost for her hero (0: none) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward6") float GetStealthCost() const;
	/** her first blow or bolt out of stealth is armed (it does her hero's AmbushBonus more) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward6") bool IsAmbushArmed() const { return bAmbushArmed; }
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward6") int32 StealthUses = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward6") int32 StealthRefusals = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward6") int32 Ambushes = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward6") float AmbushDamage = 0.f;
	/** traps she walked over unseen (each once) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward6") int32 StealthTrapsPassed = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward6") FString StealthEndReason;
	/** a trap she stands in while hidden (its key: each counted once) */
	void NoteStealthTrap(uint32 Key);
	/** her stealth and energy as at a start (bFill: the energy full) */
	void ResetStealth(bool bFill);
	/** the ambush's factor on the attack with Index (1: none) */
	float AmbushMul(int32 Index) const;
	/** her hit points', mana's and energy's tops again (a tier opened: mistward6's growth) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward6") void RefreshMaxima() { UpdateMaxima(); }
	/** the list of 2026-11-11 (rd.Tier): a weapon or spell of hers by name taken away (as a broken one goes); true if she had it */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List11") bool ForgetWeapon(FName Name);
	/** the list of 2026-11-11's third phase (RDList11c.cpp): a curse of the Warlock's released; the element of the spell she cast
	 *  last (Elemental Ruin's choice) */
	void ReleaseCurse11(const struct FRDSpellDef& S, int32 SpellIndex);
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List11") FName LastCastElement = TEXT("shadow");
	/** the element of the spell whose hurt SpellHurt deals (its callers set it) */
	FName CurrentSpellElement = NAME_None;
	// ---- the list of 2026-12-17, PR 14 (RDList29m.cpp): damage types
	/** the damage type of the spell whose hurt SpellHurt deals (set beside CurrentSpellElement; a turned blow: the blow's own) */
	ERDDamageType CurrentSpellType29 = ERDDamageType::None;
	/** the type of the last offense spell she cast (Elemental Ruin's; its own, else its element's; set with LastCastElement by the same
	 *  spell) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") ERDDamageType LastCastType29 = ERDDamageType::None;
	/** the type of the hit she is taking now (ApplyDamage), and of the last she took; how many typed hits she took (tests) */
	ERDDamageType IncomingType29 = ERDDamageType::None;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") ERDDamageType LastHitType29 = ERDDamageType::None;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") int32 TypedHits29 = 0;
	/** the type of her blow now: the weapon she swings (AttackWeapon), else the one she holds; a spell weapon its spell's */
	ERDDamageType WeaponType29() const;
	/** the type of a spell she casts (FRDSpellDef::DamageType; untyped: its element's) */
	static ERDDamageType SpellType29(const struct FRDSpellDef* S);
	// ---- the list of 2026-12-17, PR 15 (RDList29n.cpp): resistances
	/** her flat share of a blow: her armour's, iron skin, a blessing, an elixir's or a meal's resistance, a guard stone and a charm,
	 *  capped at 0.95 (ApplyDamage takes it off first, as before) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") float GetFlatShare29() const;
	/** her worn set's resistance to a physical type, by its kind and tier (the generator's test armour instead while it is set); a worn
	 *  out set's half, as its flat share */
	float ArmourResist29(ERDDamageType InType) const;
	/** her resistance to a type now: the armour's (OutArmour) and every term's, the resistances summed (OutPos) and the
	 *  vulnerabilities summed as a positive share (OutNeg), uncapped; all 0 with rd.Resist29 0 or no type */
	void ResistSum29(ERDDamageType InType, float& OutArmour, float& OutPos, float& OutNeg) const;
	/** the multiplier on a blow of a type after the flat share (the one formula: RDResistMul29 with the generator's Resist29Cap and
	 *  Resist29HerWeakCap); 1 with rd.Resist29 0 or no type */
	float ResistMul29(ERDDamageType InType) const;
	/** a resistance (Share > 0) or a vulnerability (Share < 0) to one type on her for a time (Until in game seconds; < 0: until taken
	 *  away), from a source (PR 22's potions and PR 23's wards add theirs here; tests) */
	struct FResistTerm29 { ERDDamageType Type = ERDDamageType::None; float Share = 0.f; float Until = -1.f; FName Source; };
	TArray<FResistTerm29> ResistTerms29;
	void AddResistTerm29(ERDDamageType InType, float InShare, float Seconds, FName InSource);
	/** her terms taken away: those of a source, or every one (None) */
	void ClearResistTerms29(FName InSource = NAME_None);
	/** the multiplier the last blow on her took for its type (tests) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") float LastResistMul29 = 1.f;
	// ---- the list of 2026-12-17, PR 17 (RDList29w.cpp, RDList29w.h): the blunt weapons
	/** the weapon she draws (SelectWeapon): a flail's chain and head on her URDFlail29Component (made the first time), else none */
	void UpdateFlail29(const FRDWeaponDef& W);
	/** tests: the flail's records from now on (its greatest lag and stretch) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") void MarkFlail29();
	/** tests: the flail drawn: {links, the head's greatest distance from where a rigid chain would hold it (cm) since MarkFlail29, the
	 *  chain's greatest stretch of a link's pitch (cm) since then, the head's height under the chain's top now (cm), shown (1 / 0),
	 *  the swing on (rd.Flail29: 1 / 0), the least and the greatest angle between the chain and the haft since then (degrees)};
	 *  none drawn: empty */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") TArray<float> GetFlail29Stats() const;
	/** tests: the flail's head now (world); zero when none */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") FVector GetFlailHead29() const;
	// ---- the list of 2026-12-17, PR 22 (RDList29s.cpp): resistance potions
	/** a rolled potion drunk: an effect of kind Resist29 with its name, for the generator's Potions29Seconds (the same again renews it) */
	bool DrinkPotion29(FName InItem);
	/** the potions' terms on her of a type, added to the resistances (OutPos) and vulnerabilities (OutNeg) (ResistSum29) */
	void PotionResist29(ERDDamageType InType, float& OutPos, float& OutNeg) const;
	/** tests: the potion things she carries ("<name>|<count>"), the potions on her ("<name>|<seconds left>"), both taken away */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") TArray<FString> GetPotionsCarried29() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") TArray<FString> GetPotionEffects29() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") void ClearPotions29();
	// ---- the list of 2026-12-17, PR 23 (RDList29t.cpp): the wards
	/** a ward in a weapon's or a set of armour's own slot, beside its socket (gear item or weapon name -> the rolled ward), and a ward bound
	 *  to a learned spell (the spell's name -> the rolled ward); carried and saved (FRDCarry::GearWards29, SpellWards29) */
	UPROPERTY() TMap<FName, FName> GearWards29;
	UPROPERTY() TMap<FName, FName> SpellWards29;
	/** the wards set and the sets refused (a second in one piece, no piece, the wrong slot) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") int32 WardsSet29 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") int32 WardsRefused29 = 0;
	/** weapon Index's learned spell (its spell's name; none for a weapon, a bow or a scroll's), and its gear key for a ward (WeaponGear16's;
	 *  none for a spell) */
	FName WardSpellOf29(int32 Index) const;
	FName WardGearOf29(int32 Index) const;
	/** the spell readied: the one in her hands, else the one cast alongside the weapon drawn (the Warlock's fire, always at hand: the
	 *  number keys never draw it); none if neither */
	FName WardReadySpell29() const;
	/** a piece of hers: a spell she knows, or a weapon of hers or a set of armour she carries or wears */
	bool WardPieceIsHers29(FName InPiece, bool bSpell) const;
	/** a ward she carries set where its family goes (UseItem): a rune into the weapon in her hands if its slot is empty, else the armour she
	 *  wears; a glyph into the spell in her hands; refused, said, when that piece holds a ward (one a piece) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") bool SetWard29(FName InWard);
	/** a ward she carries set into a named piece of hers (bSpell: a spell she knows; else a weapon's gear key or an armour item), in use or
	 *  not; refused when the piece holds one, the slot is the other family's, or the piece is not hers */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") bool SetWardInto29(FName InWard, FName InPiece, bool bSpell);
	/** a piece's ward taken out, back in her pack */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") bool TakeWardOut29(FName InPiece, bool bSpell);
	/** the inventory's chosen line's piece's ward taken out (U, L3 on the pad) */
	bool TakeWardOutOfLine29();
	/** a gear piece lost (sold, broken down, broken): its ward back in her pack */
	void ReturnWard29(FName InGear);
	/** the wards' terms in use of a type, added to the resistances (OutPos) and vulnerabilities (OutNeg) (ResistSum29) */
	void WardResist29(ERDDamageType InType, float& OutPos, float& OutNeg) const;
	/** the inventory's words: a row's tag ("   WARD FIRE +9%"), a piece's paragraph, a weapon line's (its spell's or its gear's), an
	 *  armour or weapon item's */
	FString WardTag29(FName InPiece, bool bSpell) const;
	FString WardPieceWords29(FName InPiece, bool bSpell) const;
	FString WardWeaponWords29(int32 Index) const;
	FString WardWeaponTag29(int32 Index) const;
	FString WardItemWords29(FName InItem) const;
	/** tests: "gear|<piece>|<ward>|<in use 0/1>", "spell|<spell>|<ward>|<readied 0/1>" for each ward set */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") TArray<FString> GetWards29() const;
	/** tests: "weapon|<index>|<gear>", "spell|<index>|<spell>" for her weapons, "armour|<item>|<worn 0/1>" for the sets she carries */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") TArray<FString> GetWardTargets29() const;
	/** tests: the wards' terms in use of a type now (resistances, vulnerabilities), uncapped */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FVector2D GetWardResist29(ERDDamageType InType) const;
	/** tests: every ward set taken away (bCarried: and every ward thing she carries) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") void ClearWards29(bool bCarried);
	/** tests: her doubled blows, the Echo slash's echoes, the slashes' kills (Rally, Soulfire) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List11") int32 CritsDealt = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List11") TMap<FName, int32> CursesCast;
	struct FEcho { TWeakObjectPtr<ARDMonster> M; float Amount = 0.f; float At = 0.f; };
	TArray<FEcho> Echoes;
	/** tests: free chi bolts that met a monster and paid their mana then, and those that could not and did no harm */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List11") int32 ChiFreePaid = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List11") int32 ChiFreeHarmless = 0;
	/** what is on her: "<label>|<seconds left>|<good 1 / bad 0>" (spells, poison, weakness, slowness) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Spells") TArray<FString> GetBuffLines() const;
	/** a monster's blow carried its ability (poison, weaken, slow) with Power (its tier's) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Spells") void ApplyMonsterAbility(ERDMonsterAbility Ability, float Power, float Blow);
	/** her poison, weakness and slowness end (Dispel Hex) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Spells") void ClearAfflictions();
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Spells") bool IsPoisoned() const;
	/** poisoned, weakened or slowed now (Brokenspire's healer prices the cure) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Spells") bool IsAfflicted() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Spells") float GetWeakness() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Spells") float GetSlowness() const;
	/** the shares her shields take now (tests): ward hits left, ward pool left, armour from Iron Skin */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Spells") int32 GetWardHits() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Spells") float GetWardPool() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Spells") float GetSkinBonus() const;
	/** the spells' areas on the ground now (clouds, burning ground, rifts, meteor storms; tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Spells") int32 GetSpellAreas() const { return Areas.Num(); }
	/** tests: the release of a spell of her weapons without its clip (at the monster she faces, or Target) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Spells") bool CastSpellNow(int32 Index, ARDMonster* Target = nullptr);
	// ---- rings
	/** puts a ring on (the one of its kind she wore comes off) or takes it off; false: she does not carry it, or her hero
	 *  does not wear its kind */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Rings") bool WearRing(FName Item);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Rings") FName GetWornRing(ERDRingKind Kind) const { const FName* N = WornRings.Find((uint8)Kind); return N ? *N : NAME_None; }
	/** the share more her worn ring of a kind gives (0: none) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Rings") float GetRingBonus(ERDRingKind Kind) const;
	// ---- breaking found weapons down at an anvil
	/** a found weapon of her weapons (Index) or one she carries but cannot wield (Item) broken into materials */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Crafting") bool BreakDownWeapon(int32 Index);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Crafting") bool BreakDownItem(FName Item);
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Crafting") int32 WeaponsBrokenDown = 0;
	/** what a weapon item breaks into ("<item>:<count>;...", "" none) */
	FString BreakdownText(FName Item, const FString& Type) const;

	// ---- mistward_castle: traps hold her (a snare, a pit), shields, a torch, armour kept set by set, her things dropped
	/** she cannot move for Seconds (a snare, a pit) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward") void HoldFor(float Seconds);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward") bool IsHeld() const;
	/** the shield in her left hand (an item of kind Shield; none: none), and its share of a blow now (0 while it is not in
	 *  her hand: a two-handed weapon or a bow drawn, the torch held) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward") FName GetWornShield() const { return WornShield; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward") float GetShieldShare() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward") bool IsShieldInHand() const;
	/** what is left of a carried shield's (or armour set's) durability: the copy worn (or the first), and the spare copies */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward") float GetShieldWear(FName Item) const { const float* W = ArmourWear.Find(Item); return W ? *W : 0.f; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward") TArray<float> GetSpares(FName Item) const { const TArray<float>* S = Spares.Find(Item); return S ? *S : TArray<float>(); }
	/** puts the shield in her left hand (or takes it off when it is there): false when she does not carry it or cannot */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward") bool WearShield(FName Item);
	/** the torch in her left hand (on / off; false: she has none) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward") bool HoldTorch(bool bHold);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward") bool IsTorchHeld() const { return bTorchHeld; }
	/** the torch (or the ankh) she holds or last held */
	/** the list of 2026-11-10: the held light is the ankh (an item of kind Light) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List10") bool IsAnkhHeld() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward") FName GetTorchItem() const { return TorchItem; }
	/** the torch's light on her (tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward") UPointLightComponent* GetTorchLight() const { return TorchLight; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward") UStaticMeshComponent* GetLeftHandMesh() const { return LeftComp; }
	/** blows her shield took, shields broken */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward") int32 ShieldBlocks = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward") int32 ShieldsBroken = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward") float LastShieldTook = 0.f;
	/** everything she found (not the weapons her hero starts with): what drops when she falls; Wear: durability left (-1 none) */
	void GatherDroppable(TArray<FName>& Things, TArray<float>& WearOut, bool bDeath = false) const;   // (bDeath: a dungeon's key and map left out: they stay hers)
	/** her dropped things taken up again */
	void TakeBack(const TArray<FName>& Things, const TArray<float>& WearIn, bool bHers = true, FName Rewear = NAME_None);
	/** breaking a set of armour or a shield down at an anvil (a spare first; the one worn only when it is the last) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Crafting") bool BreakDownGear(FName Item);
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward") int32 GearBrokenDown = 0;

	// ---- the user's list of 2026-10-30 (docs/improvements3.txt; RDMistward3.cpp): harvests, scrolls, the Summoner's summons
	/** a harvest taken up: each part into her pack, "You harvest: ..." */
	void TakeHarvest(const TArray<FName>& Things);
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward3") int32 HarvestsTaken = 0;
	/** a scroll read: its spell cast once at no mana (refused: her hero does not read its type, its spell's cooldown is not
	 *  over, she is in a move, a summon she leads enough of); used up when the cast begins */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward3") bool ReadScroll(FName Item);
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward3") int32 ScrollsRead = 0;
	/** the scroll being read (until its weapon goes) and whether its spell went off: a cast broken off before its hit
	 *  time (a roll, the inventory, a death) gives the scroll back (the PR review's find) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward3") FName ScrollItemRead;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward3") bool bScrollCast = false;
	/** the scroll's weapon (FRDWeaponDef::bScroll) among the generator's weapons (-1: none) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward3") int32 GetScrollWeapon() const;
	/** a summon's mana follows her pool (FRDWeaponDef::ManaShare) */
	void UpdateManaShares();
	/** casts refused because she leads as many of that summon as it allows */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward3") int32 SummonsRefused = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward3") int32 Summoned = 0;

	// ---- the third list (docs/improvements2.txt; RDMistward2.cpp): tabs, stacks, quick slots, the helmet, blocking, slashes
	/** the inventory's tab (0 weapons, 1 armour, 2 potions and food, 3 crafting, 4 magic) when the generator's bInventoryTabs */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward2") int32 GetInventoryTab() const { return InvTab; }
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward2") void SetInventoryTab(int32 Tab);
	static constexpr int32 NumTabs = 5;
	/** the tab a line of the inventory belongs in (by its kind, the first field) */
	static int32 TabOfLine(const FString& Line);
	/** the HUD's tabs as it drew them (the pointer clicks them); "<x0>|<y0>|<x1>|<y1>" each (tests) */
	TArray<FBox2D> TabBoxes;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward2") TArray<FString> GetTabBoxes() const
	{
		TArray<FString> Out;
		for (const FBox2D& B : TabBoxes) Out.Add(FString::Printf(TEXT("%.1f|%.1f|%.1f|%.1f"), B.Min.X, B.Min.Y, B.Max.X, B.Max.Y));
		return Out;
	}
	/** the quick bar (bQuickSlots): each slot the name of a weapon or spell of hers, or of an ability ("@Dodge", "@Dash"),
	 *  or none (empty). Ten slots at least (1 to 0); more when she has more than ten things on it (the user's of
	 *  2026-10-29): those are reached with the D-pad, and the bar's ten pictures scroll to them */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward2") TArray<FName> GetQuickSlots() const { return QuickSlots; }
	/** a weapon of her list (Index) into a slot (AssignQuickEntry); false: no such weapon, or one cast alongside */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward2") bool AssignQuickSlot(int32 Slot, int32 Index);
	/** a weapon's name or an ability ("@Dash") into a slot (0 up to one past the last: a new slot at the end); the one
	 *  there goes to the slot the entry came from. Put into the slot it is in already, it comes off the bar and stays off
	 *  (the user's choice: weapons found later still fill empty slots) until put on again */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward2") bool AssignQuickEntry(int32 Slot, FName Entry);
	/** what a slot holds used: a weapon drawn, an ability made at once (a number key, a click); false: empty */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward2") bool SelectQuickSlot(int32 Slot);
	/** the next (Step 1) or the one before (-1) filled slot after the one chosen, all of them (the D-pad): a weapon drawn,
	 *  an ability made ready (the attack button makes it) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward2") void CycleQuickSlot(int32 Step);
	/** the slot the drawn weapon is in (-1: none), the slot the gamepad's Y puts the chosen row into */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward2") int32 GetQuickSlotOfDrawn() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward2") int32 GetAssignSlot() const { return AssignSlot; }
	/** the slot chosen now (the ready ability's, else the drawn weapon's; -1: none) and the first of the ten shown */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward2") int32 GetQuickCursor() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward2") int32 GetQuickFirst() const { return QuickFirst; }
	/** the ability made ready on the bar (none: a weapon) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward2") FName GetReadyAbility() const { return ReadyAbility; }
	/** her hero's abilities that can go on the bar ("@Dodge", "@Dash"), and one made (false: not hers, or not now) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward2") TArray<FName> GetAbilities() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward2") bool UseAbility(FName Ability);
	static bool IsAbility(FName Entry) { return Entry.ToString().StartsWith(TEXT("@")); }
	/** the list of 2026-11-10: an item on the bar ("#<item>": a torch, a shield, a potion, the ankh), used as from the inventory */
	static bool IsQuickItem(FName Entry) { return Entry.ToString().StartsWith(TEXT("#")); }
	static FName QuickItemOf(FName Entry) { return FName(*Entry.ToString().Mid(1)); }
	/** an item of a kind that goes on the bar (whether she carries it or not) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward2") bool IsQuickableItem(FName Item) const;
	// ---- the list of 2026-11-20's third phase (items 4, 18, 13; RDList15b.cpp)
	/** the kind a summoning calls now: the one she chose among its kinds (SummonKinds), else its own */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") FName GetSummonKind15(FName Spell) const;
	/** the next (Step) of a summoning's kinds chosen; false when it has one kind only */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List15") bool CycleSummonKind15(FName Spell, int32 Step = 1);
	/** a kind of a summoning chosen by name (tests); false when it is none of its kinds */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List15") bool SetSummonKind15(FName Spell, FName Kind);
	/** a summoning's kinds this map has (with a mesh): what Enter cycles through and the inventory lists */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") TArray<FName> GetSummonKindsHere15(FName Spell) const;
	/** her chosen kinds, by summoning (kept in the save and carried) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List15") TMap<FName, FName> SummonPick15;
	/** the found weapon in her hands put away: her bare hands drawn (item 13); false when her hero has none */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List15") bool PutWeaponAway15();
	/** the index of her bare hands among her weapons (-1 none) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") int32 GetUnarmedIndex15() const;
	/** a cast at the cap took the place of a hurt one (item 4: a test's count) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List15") int32 SummonsReplaced15 = 0;
	/** the kind the summoning being cast calls (fixed as it begins) */
	FName CastKind15;
	/** the big map open and zooming by the wheel (the wheel switches her weapons otherwise) */
	bool MapWheel15() const;
	/** the list of 2026-11-20 (item 17): the torch or ankh held lit burns down (RDList15d.cpp) */
	void TickLightBurn15(float Dt);
	/** the list of 2026-11-22's caves (phase 10): the strongest effect of a buff's kind on her (0: none); the darksight's light on her */
	float GetEffectMax16(ERDItemKind K) const;
	void TickDarksight16();
	UPROPERTY(Transient) TObjectPtr<class UPointLightComponent> DarkLight16 = nullptr;
	/** a test's: the darksight's light's reach (cm; 0: none), the poison guarded share, the torch's burn rate */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") FString GetCaveBuffs16() const;
	// ---- phase 11: the sockets (RDCave16c.cpp): a weapon or a set of armour holds one stone (gear item or weapon name -> stone)
	/** sets a socket stone she carries into the weapon in her hands (if its socket is empty), else the armour she wears, else
	 *  the weapon's, the old stone back in her pack */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") bool SetSocket16(FName Stone);
	/** the sum of a stat's bonus over the stones working now (the weapon in her hands, the armour on her) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Cave16") float GetSocketBonus16(FName Stat) const;
	/** "socket|<gear>|<stone>|<stat>|<amount>|<working 0/1>" for each socket filled */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") TArray<FString> GetSockets16() const;
	/** the words for a gear's socket in the inventory's description (empty for no gear) */
	FString SocketWords16(FName Gear, bool bGear = false) const;
	/** the gear's key the weapon in her hands has (its item, else its name; none for magic) */
	FName HandGear16() const;
	/** the gear's key of weapon Index (none for magic, chi or a scroll's) */
	FName WeaponGear16(int32 Index) const;
	/** a weapon's blows' share more from the stones: its own socket's (red) and the armour's she wears (PR #118's review: the
	 *  weapon in her hands added its stone to every weapon's and spell's damage) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Cave16") float GetSocketDamage16(int32 Index) const;
	/** for the tests: a found weapon let go of, as the anvil's break-down and a store's sale do (RemoveFoundWeapon) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") bool LetGoWeapon16(int32 Index) { float Wl = 0.f; return RemoveFoundWeapon(Index, Wl); }
	/** when each socket was filled (a stone with both sockets full replaces the older one) */
	TMap<FName, int32> SocketSerial16; int32 SocketNext16 = 0;
	void TickSockets16(float Dt);
	// ---- phase 12: the caves' weapons (RDCave16d.cpp)
	/** a found weapon's own look on its mesh in her hands (the generator's WeaponLooks16), else the mesh's own */
	void ApplyWeaponLook16(class UStaticMeshComponent* C, const FRDWeaponDef& W) const;
	bool IsLightless16(int32 Index) const;
	/** the stealth (its end time) whose ambush a lightless arrow has taken */
	float LightlessAmbushFor16 = -1.f;
	// ---- phase 13: her armour's perks and her breath (RDCave16e.cpp)
	FRDArmourPerk16 ArmourPerk16() const;
	float GetNoticeMul16() const { return FMath::Clamp(ArmourPerk16().Notice * (1.f + GetCharm16(TEXT("notice"))), 0.1f, 3.f); }          // (phase 14: a relic's cost too)
	float GetBreathMax16() const;
	void TickBreath16(float Dt);
	/** for the tests: "breath|<left>|<max>|<under 0/1>|<dives>|<drowned hp>|notice|..|darksight|..|poisonguard|.." */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") FString GetBreath16() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Cave16") float GetBreathLeft16() const { return Breath16 < 0.f ? GetBreathMax16() : Breath16; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Cave16") bool IsUnderWater16() const { return bUnder16; }
	float Breath16 = -1.f, DrownAcc16 = 0.f, DrownTaken16 = 0.f, LastDrownMsg16 = -100.f;
	bool bUnder16 = false; int32 Dives16 = 0; float LastBreathMax16 = 0.f;
	// ---- the list of 2026-12-24, PRs 12 and 13 (RDList31e.cpp): the breath draught, the fog-cough (rd.FogCough31)
	/** a potion of the port's taking hold (called before its effect is laid): the tonic ends the cough, the breath draught drunk under water
	 *  gives her the longer breath at once */
	void OnPortBuff31(ERDItemKind Kind, float Amount);
	/** the fog breathed, the cough caught, coughed and ended: each tick */
	void TickFogCough31(float Dt);
	void BeginCough31();
	/** the cough gone (Why: "tonic", "cure", "clear air", "off"; a cure and the tonic have words of their own) */
	void EndCough31(const TCHAR* Why);
	/** one cough: its sound, and the monsters within the generator's CoughHearM31 come to look */
	void CoughOnce31();
	/** a blow given or taken in the last 6 s, or a monster after her within 40 m: no cough begins and none is heard */
	bool InFight31() const;
	/** her speed's share with the cough (on foot) */
	float CoughSpeed31() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List31") bool HasFogCough31() const { return CoughClear31 > 0.f; }
	/** tests: "cough|<has it 0/1>|<fog breathed s>|<clear air left s>|<next cough s>|<coughs>|<monsters that came to look>|<caught>|<ended by>|<in thick
	 *  fog 0/1>|<in a fight 0/1>|<her speed's share>|<the tonic's guard s>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List31") FString GetFogCough31() const;
	/** tests: the seconds of fog she has breathed, the clear air left to go (0: the cough gone; more: she has it), the seconds to the next cough; a negative
	 *  one is left as it is */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List31") void SetFogCough31(float Breathed, float ClearLeft, float NextIn);
	float CoughStay31 = 0.f, CoughClear31 = 0.f, CoughNext31 = 0.f, CoughAcc31 = 0.f;
	int32 CoughsMade31 = 0, CoughHeard31 = 0, CoughsCaught31 = 0;
	FString CoughEnded31;
	// ---- phase 14: her charm (RDCave16f.cpp)
	/** the worn charm's share of a stat: its good, and its cost unless a temple has lifted it */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Cave16") float GetCharm16(FName Stat) const;
	void TickCharms16(float Dt);
	FString CharmWords16(const FRDItemDef& It) const;
	float BleedAcc16 = 0.f, BledTotal16 = 0.f, CharmSpeedSeen16 = 0.f, LastCharmHpF16 = 1.f;
	/** out of the water at once (a revive, a restart): her speed and view as above it */
	void LeaveWater16();
	FPostProcessSettings SavedCamPP16; float SavedCamPPWeight16 = 0.f; bool bCamPPSaved16 = false;
	/** a thing that alone mends one of her weapons (the shard blade and the geode shards) used on it */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") bool MendWith16(FName Item);
	UPROPERTY() TMap<FName, FName> Sockets16;
	float SocketSpeedSeen16 = 0.f;
	/** seconds of burning left on a torch or ankh (its durability; -1 it does not burn) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") float GetLightLeft15(FName Item) const;
	/** the one rule (PR #97's review: it was written out four times): an item that burns down (a torch or the ankh, bLightBurn15,
	 *  a burn time of its own) */
	bool IsBurningLight15(int32 Ix) const;
	/** a test's: its seconds left set (the end of its burn reached sooner) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List15") void SetLightLeft15(FName Item, float Seconds);
	/** an item put on the bar as an entry ("#<item>") */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward2") bool AssignQuickItem(int32 Slot, FName Item) { return AssignQuickEntry(Slot, FName(*(TEXT("#") + Item.ToString()))); }
	/** a slot's number as the bar shows it: 1 to 9, 0, then 11, 12... (those have no key) */
	static FString SlotLabel(int32 Slot) { return Slot < 10 ? FString::FromInt((Slot + 1) % 10) : FString::FromInt(Slot + 1); }
	/** her weapon list's index of the weapon a slot names (-1: none, or an ability) */
	int32 WeaponOfSlot(int32 Slot) const;
	/** slots filled the first time and as she finds weapons or learns spells */
	void FillQuickSlots();
	/** the worn set's helmet shown or hidden (bHelmetToggle); false: the set has none */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward2") bool ToggleHelmet();
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward2") bool HasHelmet() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward2") bool IsHelmetHidden() const { return bHelmetHidden; }
	/** the worn set's meshes that have a helmet (tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward2") TArray<USkeletalMeshComponent*> GetHelmetMeshes() const;
	/** its helmet's sections (those her head bone moves): "<mesh>|<lod>|<section>|<vertices>|<1 hidden>" (tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward2") TArray<FString> GetHelmetLines() const;
	/** blocking with the shield (the generator's bShieldBlock): held on the right mouse button or LT; tests set it */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward2") bool IsBlocking() const { return bBlocking; }
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward2") void SetBlocking(bool bOn);
	/** blows taken while blocking; the share the block took of the last */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward2") int32 BlockedHits = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward2") float LastShieldShare = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward2") float LastShieldWear = 0.f;
	/** the list of 2026-12-05, PR 3 (RDList24c.cpp): the two-handed guard. Her drawn weapon a two-handed sword (its type), not a
	 *  spell, no torch in her hand */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") bool IsTwoHandDrawn24() const;
	/** she could guard with it now (rd.Block2H24, a hero of BlockHeroes2H, a two-handed sword drawn, no shield in her hand) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") bool CanGuard2H24() const;
	/** the block under way is the two-handed guard (tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") bool IsGuard2H24() const { return bBlocking && bGuard2H24; }
	/** blows guarded with the sword, the share and what the guard took of the last, the sword's wear it cost (tests) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List24") int32 GuardBlows24 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List24") float LastGuardShare24 = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List24") float LastGuardTook24 = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List24") float LastGuardWear24 = 0.f;
	/** what she blocks with, for her lines: "shield" or "guard" */
	FString BlockWord24() const { return bBlocking && bGuard2H24 ? FString(TEXT("guard")) : FString(TEXT("shield")); }
	// ---- the list of 2026-12-28, PR 13 (RDGuns34.cpp): her guns
	/** what each gun holds, by its item (none: full, as it is found); carried and saved (FRDCarry::GunMags34) */
	UPROPERTY() TMap<FName, int32> GunMags34;
	// ---- the list of 2026-12-31, PRs 2 and 3 (RDList35a.cpp, RDList35b.cpp): the Rogue's poisons and traps
	/** the vial on each weapon, and the blows it has left (by the weapon's item, else its name); carried and saved (FRDCarry) */
	UPROPERTY() TMap<FName, FName> Coats35;
	UPROPERTY() TMap<FName, int32> CoatLeft35;
	/** coat weapon Index (-1: the one in her hand) with a vial she carries */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List35") bool CoatWeapon35(FName Item, int32 Index = -1);
	/** lay a trap she carries before her feet */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List35") bool LayTrap35(FName Item);
	/** "<vial>|<blows left>|<of>|<coatings>|<poisoned blows>|<damage poison has done>|<her weapon's damage a second>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List35") FString GetCoatLine35() const;
	/** a weapon's damage a second (its mean swing; no ambush in it); the best of hers (a trap's measure) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List35") float WeaponDps35(int32 Index) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List35") float TrapDps35() const;
	const FRDItemDef* CoatOf35(int32 Index, int32* Left = nullptr) const;
	int32 SpendCoat35(int32 Index, int32 N);
	/** a blow or bolt of weapon Index landed on Mo: its coat's dose (false: no coat) */
	bool PoisonHit35(int32 Index, ARDMonster* Mo);
	/** how much harder her poisons and traps work (1) */
	float PoisonMul35() const;
	// ---- PRs 5 and 6 (RDList35c.cpp): the Dexterity Ring's other uses, the wraps' gifts
	float DexRank35() const;
	float DexHaste35() const;
	float DexEnergy35() const;
	float DexDagger35(const FRDWeaponDef& W) const;
	/** the share of the blows on her that miss by her ring and her armour */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List35") float Evade35() const;
	FString DexWords35(const FRDItemDef& It) const;
	FString ArmourWords35(const FRDItemDef& It) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List35") FString GetDexLine35() const;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List35") int32 Evaded35 = 0;
	FString PoisonWords35(const FRDPoison35& P, float Dps) const;
	/** what a poison or a trap does, in her numbers */
	FString ThingWords35(const FRDItemDef& It) const;
	/** the autoplay's: a vial on weapon Index, a trap before Foes coming at Gap */
	FName BestThing35(ERDItemKind Kind, bool bBoss) const;
	bool AutoCoat35(int32 Index, bool bBoss);
	bool AutoTrap35(int32 Foes, float Gap, bool bBoss);
	TMap<FName, int32> AutoUsed35;
	float TrapReady35 = -100.f, AutoTrapNext35 = -100.f;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List35") int32 Coatings35 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List35") int32 PoisonBlows35 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List35") float PoisonDealt35 = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List35") int32 TrapsLaid35 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List35") int32 TrapsSprung35 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List35") float TrapDealt35 = 0.f;
	/** weapon Index is a gun with something to shoot (not one that is a club now) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List34") bool IsGun34(int32 Index) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List34") int32 GetGunRounds34(int32 Index) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List34") int32 GetGunShells34(int32 Index) const;
	/** load the drawn gun (X, the left stick pressed in; by itself once it is empty); false: nothing to do */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List34") bool Reload34();
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List34") bool IsReloading34() const { return ReloadLeft34 > 0.f; }
	/** the weapon's slot: "6 / 24", "reloading", "club" (empty: no gun); the inventory's words */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List34") FString GunLine34(int32 Index) const;
	FString GunWords34(int32 Index) const;
	/** tests: "<name>|<in it>|<magazine>|<shell>|<carried>|<a club 0/1>|<reload s left>|<shots>|<reloads>|<times a club>|<monsters that heard the last>|<people>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List34") FString GetGunState34(int32 Index) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List34") void SetGunRounds34(int32 Index, int32 N);
	/** tests: the last shot's muzzle, its aim and each pellet's way (a flame's puffs) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List34") FVector LastGunFrom34 = FVector::ZeroVector;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List34") FVector LastGunAim34 = FVector::ForwardVector;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List34") TArray<FVector> LastPellets34;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List34") int32 GunShots34 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List34") int32 GunReloads34 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List34") int32 GunClubs34 = 0;
	/** the named set: its different pieces in her weapons, on her body, arm and fingers; its bonus to a charm's stat */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List34") int32 SetPieces34() const;
	float SetBonus34(FName Stat) const;
	/** the share of a gas's hurt a mask takes (0 to 0.9) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List34") float GasGuard34() const;
	/** the last of a gun gone (broken, sold): its magazine forgotten */
	void GunGone34(FName Item);
private:
	bool bGun34On = false, bReloadClip34 = false;
	float ReloadLeft34 = -1.f, MinionSeen34 = 0.f;
	int32 WornShot34 = 0, SlashShot34 = 0;          // (the shots whose wear and slash are done: once a shot, however many pellets land)
	struct FPuff34 { TWeakObjectPtr<UFXSystemComponent> Fx; FVector Vel = FVector::ZeroVector; float Left = 0.f; };
	TArray<FPuff34> Puffs34;
	bool SetGunMode34(int32 Index, bool bClub);
	void GunDrawn34(int32 Index);
	bool GunReady34(int32 Index);
	void StopReload34();
	void FinishReload34();
	FName ReloadBack34;          // (the weapon she held before an empty gun was drawn to be loaded: taken up again once it is)
	void TickGun34(float Dt);
	void TickGunInput34(const APlayerController* PC);
	void ShootGun34();
	void FlameGun34(const FRDWeaponDef& W, const FVector& From, const FVector& Dir, float Dmg);
private:
	bool bGuard2H24 = false;
	float GuardWearCarry24 = 0.f;
	/** she may block now with what she holds: a shield of BlockHeroes' or the two-handed guard */
	bool CanBlockNow24() const;
	/** the guard's share off a blow (ApplyDamage, after her armour), the sword's wear */
	void GuardBlow24(float& Amount);
	/** her AnimBP's bool Block2H set (false when it has none) */
	bool SetAnimBlock2H24(bool bOn);
public:
	/** a slash put on a weapon of hers (her list's Index), the one there before back in her pack (false: not hers to put on) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward2") bool ApplySlash(FName Slash, int32 Index);
	/** the slash on a weapon taken off, back into her pack */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward2") bool RemoveSlash(int32 Index);
	/** choosing the weapon a slash goes on (Enter on a slash in the inventory): its lines "weapon|<index>|<name>|<slash on it>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward2") bool IsPickingSlash() const { return !SlashWith.IsNone(); }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward2") FName GetSlashItem() const { return SlashWith; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward2") TArray<FString> GetSlashLines() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward2") int32 GetSlashCursor() const { return SlashCursor; }
	/** the slash list's cursor a line down or up, as W / S move it (a reel's pilot) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward2") void MoveSlashCursor(int32 Step) { const int32 N = GetSlashLines().Num(); if (N > 0) SlashCursor = ((SlashCursor + Step) % N + N) % N; }
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward2") bool BeginSlash(FName Slash);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward2") void CancelSlash();
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward2") bool SlashEntry(int32 Line = -1);
	/** a slash's work, counted by its effect's name (tests): hits that carried it; what each did */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward2") TMap<FString, int32> SlashProcs;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward2") float SlashBonusDealt = 0.f;
	/** the slash's effects on her now: haste (attack speed), evasion, the crystal's shield, deflection (tests, the HUD) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward2") float GetHaste() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward2") float GetSlashEvade() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward2") bool HasSlashShield() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward2") float GetSlashDeflect() const;
	/** tests: a hit of a weapon's slash on a monster now (its bonus and effect), as a blow that landed would */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward2") bool ApplySlashHitNow(int32 Index, ARDMonster* Target);
	/** the slash effects in the world now (swing and hit systems alive; tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward2") int32 GetSlashFxAlive() const;
	/** the slash of a weapon of hers (none) */
	const FRDSlashDef* SlashOf(int32 Index) const;
	/** a shrine's blessing on her: its name, until when, and what it gives (her blows' share more, blows on her a share less;
	 *  swiftness goes in as a speed effect) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward2") void Bless(const FString& Name, float Damage, float Armour, float Speed, float Seconds);
	/** Brokenspire: seconds left of her blessing (0: none) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") float GetBlessLeft() const;
	/** Brokenspire: a found weapon (one of the item table's, by its index among her weapons) out of her hands for good (sold,
	 *  put in her storage): what was left of it (its slash stays with her); false: not a found weapon */
	bool RemoveFoundWeapon(int32 Index, float& WearLeft);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward2") FString GetBlessing() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward2") float GetBlessDamage() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward2") float GetBlessArmour() const;
	/** a fountain's draught: hit points (a share of hers), speed (a share, seconds), mana (all of it); false: it would do nothing */
	bool DrinkFountain(ERDRoomKind Kind);
	/** the shield her hero starts with (bKeepStartGear: it never breaks and stays with her) */
	FName StartShieldOf() const;
	/** the slash effects' areas (burning ground, a void's pull) */
	struct FSlashArea { FVector At = FVector::ZeroVector; float Radius = 0.f, Dps = 0.f, Left = 0.f, Pull = 0.f, Slow = 0.f, Acc = 0.f; TWeakObjectPtr<UFXSystemComponent> Fx; };
	TArray<FSlashArea> SlashAreas;
	void TickSlashAreas(float Dt);

	// ================================================================ the secondary abilities (RDSecondary.cpp; the list of
	// 2026-11-08b's sixth phase: earned with Angel Tokens, a token a rank, six ranks; the generator's Secondaries)
	/** her rank in a secondary ability (0: not learned) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Secondary") int32 GetSecondaryRank(FName Ability) const;
	/** sets a rank (tests; the token's way is RankUpSecondary) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Secondary") bool SetSecondaryRank(FName Ability, int32 Rank, FName Spell);
	/** an Angel Token spent on an ability of her hero: a rank more (its first rank of a spell boost takes the spell she chose) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Secondary") bool RankUpSecondary(FName Ability, FName Spell);
	/** her hero's abilities: "<name>|<title>|<kind>|<rank>|<max>|<what it does now>|<at the next rank>|<its spell>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Secondary") TArray<FString> GetSecondaryLines() const;
	/** the spell a spell boost raises (none: not chosen) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Secondary") FName GetBoostSpell(FName Ability) const;
	/** an active ability made, a toggle turned on or off (refused with the reason said) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Secondary") bool UseSecondary(FName Ability);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Secondary") float GetSecondaryCooldownLeft(FName Ability) const;
	/** its time on her still running (a shield, a mode), or a toggle on */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Secondary") bool IsSecondaryOn(FName Ability) const;
	/** what the last one did (tests): "<name>|<what it reached>|<a number of it>" */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Secondary") FString LastSecondary;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Secondary") int32 SecondaryUses = 0;
	/** what the shields and modes took (tests): blows parried, peeled, turned to mana, taken by mana; mana gained, mana spent;
	 *  the mana blade's blows; soul harvests */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Secondary") int32 ParriedBlows = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Secondary") int32 PeeledLayers = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Secondary") float RechargedMana = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Secondary") float ShieldManaSpent = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Secondary") int32 ManaBladeBlows = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Secondary") int32 SoulHarvests = 0;
	/** the leap's, the flash step's, the misty step's and the water walk's length (cm), as made */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Secondary") float LastMoveLength = 0.f;
	/** the last blow on her was taken whole by a shield or mode of hers (its maker's poison, weakness or slowness stays off) */
	bool bLastBlowAbsorbed = false;
	// (the list of 2026-12-17, PR 21b (PR #305's review): the last blow reached her (none of the evades, shields or zones took it whole))
	bool bLastBlowLanded29 = false;
	/** choosing what an Angel Token raises (the inventory's list; a spell boost then asks for its spell) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Secondary") bool BeginRankUp(FName Item);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Secondary") void CancelRankUp();
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Secondary") bool IsPickingRank() const { return !RankWith.IsNone(); }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Secondary") FName GetRankItem() const { return RankWith; }
	/** the list: "rank|<name>|<title>|<rank>|<max>|<at the next rank>" or, choosing a boost's spell, "spell|<name>|<boosted by>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Secondary") TArray<FString> GetRankLines() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Secondary") int32 GetRankCursor() const { return RankCursor; }
	/** the ability whose spell she is choosing (none: choosing the ability) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Secondary") FName GetRankSpellFor() const { return RankSpellFor; }
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Secondary") void MoveRankCursor(int32 Step);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Secondary") bool RankEntry(int32 Line = -1);
	/** her ranks as a map (her carry) */
	const TMap<FName, int32>& GetSecondaryRanks() const { return SecondaryRanks; }
	const TMap<FName, FName>& GetBoostSpells() const { return BoostSpells; }
	void SetSecondaryState(const TMap<FName, int32>& Ranks, const TMap<FName, FName>& Spells) { SecondaryRanks = Ranks; BoostSpells = Spells; }
	/** a secondary ability's number at her rank (Values, Values2, Seconds, Cooldowns: 0 when not learned) */
	float SecondaryValue(FName Ability, int32 Which) const;
	/** what the shields and modes leave of a blow (ApplyDamage; 0: it is all taken) */
	float AbsorbBySecondary(float Amount, AActor* From);
	/** the spell boosts on a spell weapon (GetDamageOf) */
	float SpellBoostMul(const FRDWeaponDef& W) const;
	/** the mana blade on a blow of her weapon: the damage it adds (bSpend: the mana taken) */
	float ManaBladeBonus(bool bSpend);
	void TickSecondary(float Dt);

	// ---- the list of 2026-11-12's seventh phase: the Rogue's arts (RD/RDRogue12.cpp; secondary abilities of hers with a Slot)
	/** an art made (UseSecondary sends hers here): refused with the reason said (not ready, too little dexterity energy, no
	 *  enemy, no room) */
	bool UseRogueArt(const FRDSecondaryDef& D);
	void TickRogueArts(float Dt);
	/** what an art leaves in the world (caltrops, a cloud, a pool, her double, a crosshair, the rope, a flash), set up by its kind */
	class ARDArtProp* SpawnArtProp(const FRDSecondaryDef& D, uint8 Kind, const FVector& At);          // (Kind: an ERDArtProp)
	/** her blade's blow and her crossbow's, as her growth makes them (the arts' damage) */
	float ArtBlade() const;
	float ArtBolt() const;
	/** an art's blow on a monster (counted as hers: kills, damage); Type the art's damage type (None: her blade's or bolt's, Pierce) */
	void ArtHit(ARDMonster* Mo, float Dmg, ERDDamageType Type = ERDDamageType::None);
	/** an art that strikes out of stealth: ends it as an attack does, unless the vanishing act still spares blows */
	void ArtStrikeFromHiding();
	/** her ambush bonus on an art struck out of hiding */
	float AmbushArtMul() const;
	/** her clip for an art: "dagger" her blade's first strike, "crossbow" her shot */
	void PlayArtClip(FName Which);
	/** an art learned (its manual read or picked up): hers at its one rank, on the quick bar; false: not hers to learn, known */
	bool LearnArt(FName Art, bool bSay);
	/** an active ability onto the quick bar's first free slot (an art learned, a token's first rank) */
	void AddAbilityToQuickBar(FName Ability);
	/** every art's running state put back (the hook's pull, the lotus, the cuts and the time they slowed, the vanishing act): a
	 *  restart, a revive, a change of hero, the end of play (PR #60's review) */
	void ResetRogueArts();
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	/** the arts made, their damage, the death lotus's and the thousand cuts' strikes (tests) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Rogue12") int32 ArtUses = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Rogue12") float ArtDamage = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Rogue12") int32 ArtLotusHits = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Rogue12") int32 ArtCutsHits = 0;
	/** the vanishing act's blows still spared (0: the next blow ends her stealth as before) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Rogue12") int32 VanishBlowsLeft = 0;
	/** the thousand cuts still to come (tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Rogue12") int32 GetArtCutsLeft() const { return ArtCutsLeft.Num(); }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Rogue12") bool IsVanishLookOn() const { return bVanishLook; }
	friend class ARDArtProp;
	friend class URDRunSim;          // (the list of 2026-12-28, PR 9: RDRunSim.cpp's pilot reads what she carries)
	friend class ARDDungeonGenerator;          // (the list of 2026-11-22's caves: a test's put-back of a forged weapon goes through DropWeaponAt)
private:
	int32 ArtLotusLeft = 0;
	float ArtLotusNext = 0.f, ArtLotusDmg = 0.f;
	FName ArtLotusArt, ArtCutsArt;
	TArray<TWeakObjectPtr<ARDMonster>> ArtCutsLeft;
	float ArtCutsDmg = 0.f, ArtCutsNext = -1.f, ArtCutsDilationWas = -1.f;
	double ArtCutsRealStart = 0.0;
	bool bVanishLook = false, bArtHooking = false;
	FVector ArtHookTo = FVector::ZeroVector;
	float ArtHookUntil = -100.f;

private:
	TMap<FName, int32> SecondaryRanks;
	TMap<FName, FName> BoostSpells;
	FName RankWith, RankSpellFor;
	int32 RankCursor = 0;
	float RechargeUntil = -100.f, AblationUntil = -100.f, ManaShieldUntil = -100.f, CurseShieldUntil = -100.f, BlindShieldUntil = -100.f,
		BleedShieldUntil = -100.f, ParryUntil = -100.f, IronSkinUntil = -100.f, ShieldAuraTick = 0.f;
	int32 AblationLayers = 0;
	bool bManaBlade = false;
	/** a monster pulled to her or pushed away, tick by tick (swept: walls stop it) */
	struct FForcedMove { TWeakObjectPtr<ARDMonster> M; FVector To = FVector::ZeroVector; float Speed = 0.f, Until = 0.f; };
	TArray<FForcedMove> ForcedMoves;
	/** the mana swarm's lights still to go (one each 0.07 s) */
	TWeakObjectPtr<ARDMonster> SwarmTarget;
	int32 SwarmLeft = 0, SwarmSpell = -1;
	float SwarmDmg = 0.f, SwarmNextAt = 0.f;
	/** the flash step: pawns passed through until it ends; the water walk: its distance left, where it was last */
	float FlashUntil = -100.f, FlySpeedWas = -1.f;
	TEnumAsByte<ECollisionResponse> FlashPawnWas = ECR_Block;
	TEnumAsByte<ECollisionResponse> FlashAllyWas = ECR_Block;
	float WaterLeft = 0.f, WaterUntil = -100.f;
	FVector WaterLast = FVector::ZeroVector;
	bool bWaterWalking = false, bWaterReached = false;
	const FRDSecondaryDef* SecDef(FName Ability) const;
	ARDMonster* SecTargetAhead(float Reach, float CosMin) const;
	TArray<ARDMonster*> SecTargetsAround(float Reach, float CosMin) const;
	/** a floor point near To (traced down; her capsule clear there): false when none */
	bool SecFloorAt(const FVector& To, float HalfHeight, float Radius, FVector& Out) const;
public:

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	// ---- the third list
	FString BlessName;
	float BlessUntil = -100.f, BlessDmg = 0.f, BlessArm = 0.f;
	int32 LastWeaponCount = -1;
	uint32 LastWeaponSig = 0;
	uint32 WeaponSig() const;
	/** the worn set's helmet, found once (HasHelmet) */
	mutable FName HelmetCacheFor = NAME_None; mutable int32 HelmetCacheMeshes = -1; mutable bool bHelmetCache = false;
	int32 InvTab = 0;
	TArray<FName> QuickSlots;
	/** what she took off the bar (not put back by FillQuickSlots); the ability made ready; the first slot shown */
	TSet<FName> QuickOff;
	/** the list of 2026-12-03 (PR #182's review): the slot each weapon held when it left her weapons (a death's drop), for its taking back */
	TMap<FName, int32> QuickHome22;
	FName ReadyAbility = NAME_None;
	int32 QuickFirst = 0;
	void UpdateQuickFirst();
	void CompactQuickTail();
	/** the attack button that made a ready ability, still held: no blow until it is let go */
	bool bAbilityPressHeld = false;
	int32 AssignSlot = 0;
	bool bHelmetHidden = false;
	bool bBlocking = false, bBlockKeyDown = false;
public:
	/** the list of 2026-11-07: while she blocks (the generator's BlockMoveSpeed over 0) her move goes along her facing only,
	 *  forward or back, and the stick's side turns her (URDMoveFilterComponent calls it before her movement ticks) */
	void FilterBlockMove(float Dt);
	/** the block's move under way (her movement's own turning put back when it ends) */
	bool bBlockMoveOn = false, bSavedOrientToMove = true, bSavedDesiredRot = false;
	/** what the filter did last (tests): her input's way ahead and aside of her, what went on as the move, the turn (deg/s) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward2") FVector LastBlockMove = FVector::ZeroVector;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward2") float LastBlockTurn = 0.f;
private:
	/** the block's held pose (a paused montage: stopping the slot did not blend it out; it is resumed, then stopped) */
	TWeakObjectPtr<class UAnimMontage> BlockMontage;
	/** her AnimBP's upper-body block layer (885's: a layered blend from spine_01 up over her locomotion, weighted by its float
	 *  BlockAlpha): the shield raised while her legs walk (the user's of 2026-11-02); 0 to 1, eased; -1: her AnimBP has none */
	float BlockLayerNow = 0.f, BlockLayerTarget = 0.f; float BlockLegsNow = 0.f;          // (the list of 2026-11-10: the stance's legs while she stands)
	bool HasBlockLayer();
	void TickBlockLayer();
public:
	/** the block layer's weight now (tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward") float GetBlockLayer() const { return BlockLayerNow; }
	/** her falls (the third list of 2026-11-02, Generator->bFallDamage; tests): "<falls that hurt>|<the last drop, cm>|<its damage>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward") FString GetFallState() const
	{
		return FString::Printf(TEXT("%d|%.1f|%.2f"), FallsHurt, LastFallDrop, LastFallDamage);
	}
	/** (the list of 2026-12-17, PR 5's test: a teleport is no fall) she was put somewhere: the fall under way, if any, starts where she is now */
	void ForgetFall() { bInAir = false; AirTopZ = 0.f; bFallZSeen29 = false; }
private:
	bool bInAir = false;
	float AirTopZ = 0.f, LastFallDrop = 0.f, LastFallDamage = 0.f;
	float LastFallZ29 = 0.f; bool bFallZSeen29 = false;
	int32 FallsHurt = 0;
	void TickFallDamage();
	FName SlashWith;
	int32 SlashCursor = 0;
	float HasteUntil = -100.f, HasteShare = 0.f, SlashEvadeUntil = -100.f, SlashEvadeShare = 0.f, SlashShieldReadyAt = -100.f;
	bool bSlashShieldUp = false;
	float DeflectUntil = -100.f, DeflectShare = 0.f;
	/** per monster (its unique id): when the stun may hold it again */
	TMap<uint32, float> StunReadyAt;
	UPROPERTY(Transient) TArray<TObjectPtr<UFXSystemComponent>> SlashFxComps;
	bool bSwingFxDone = false;
	/** the swing's slash effect (at the hit's moment, along her facing) */
	void PlaySwingSlash(const FRDSlashDef& S, const FVector& Dir);
public:
	/** the list of 2026-11-11: a trail slash's Fx on a component (her weapon, a bolt) for Seconds */
	void StartSlashTrail(const FRDSlashDef& S, USceneComponent* On, float Seconds);
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List11") int32 SlashTrails = 0;
	/** the list of 2026-11-12: a trap stepped on: Share of her hit points (no blow: no dodge, shield or armour takes it, as a
	 *  fall), and her speed slowed by SlowShare for SlowSecs */
	void HurtByTrap(float Share, float SlowShare, float SlowSecs, const FString& Msg, ERDDamageType Type29 = ERDDamageType::None);          // (Type29: the list of 2026-12-17, PR 15: a typed hurt (lava's fire, a strike's lightning) taken through her resistance)
	/** the list of 2026-11-14's third phase: her speed slowed by Share for Secs with no harm, no sound, no line (wading a bog) */
	void SlowBy(float Share, float Secs) { if (bDead || !GetWorld()) return; const float Now = GetWorld()->GetTimeSeconds(); SlowMeShare = FMath::Max(Now < SlowMeUntil ? SlowMeShare : 0.f, Share); SlowMeUntil = FMath::Max(SlowMeUntil, Now + Secs); }
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Wild12") int32 TrapsHurt = 0;
private:
	/** a hit with a slash on a monster: its bonus (with Dmg, the hit's own damage, for the shares) and effect */
	void SlashHit(const FRDSlashDef& S, ARDMonster* Mo, float Dmg, const FVector& At, bool bPrimary = true);
	void TickBlocking(const class APlayerController* PC);
	void TickThirdListInput(const class APlayerController* PC);
	// ---- the list of 2026-11-16 (RDList14.cpp): the last 20 messages, a quick-bar item used by the attack
	TArray<FString> MessageLogText; TArray<double> MessageLogAt; TArray<int32> MessageLogTimes;
	bool bMessageLogOpen = false;
	void PushMessageLog(const FString& Text);
	void TickList14Input(const class APlayerController* PC);
public:
	/** the last 20 lines the HUD was given, newest first: "<seconds ago>|<text>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List14") TArray<FString> GetMessageLog() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List14") void SetMessageLogOpen(bool bOpen);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List14") bool IsMessageLogOpen() const { return bMessageLogOpen; }
	/** the attack button's use of an item made ready on the quick bar: true when it took the press (no blow then) */
	bool QuickItemAttack(const class APlayerController* PC);
	// ---- the list of 2026-12-05, PR 2: the quick bar and the anvil (RDList24b.cpp; rd.QuickBar24, rd.QuickCursor24)
	/** the bar's slot of the copy a weapon of her list is (the one its slot draws), -1: not on the bar (or rd.QuickBar24 0) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") int32 QuickSlotOfWeapon24(int32 Index) const;
	/** the bar's slot of an item ("#<item>"), -1: not on it (or rd.QuickBar24 0) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") int32 QuickSlotOfItem24(FName Item) const;
	/** an anvil line's code ("w<index>", "g<item>", "i<item>") on the quick bar: the slot that keeps it from breaking down, -1 none
	 *  (a gear stack with spares: -1 until its last copy, the bar's) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") int32 GetCraftBarSlot24(const FString& Code) const;
	/** the bar's slot of an anvil line's thing whatever its spares (the HUD's note on a stack whose last copy is the bar's) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") int32 GetCraftBarSlotAny24(const FString& Code) const;
	/** an entry of the bar ("<weapon>", "@<ability>", "#<item>") taken off it and kept off (the inventory's Delete, Backspace or R3);
	 *  slot one's weapon refused (rd.SlotOne22); false: not on the bar, or refused */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List24") bool RemoveQuickEntry24(FName Entry);
	/** for the tests: a thing sold as a store sells it ("w:<weapon index>" or "i:<item>"), wherever she is (the generator's TownSell) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List24") bool DebugSell24(const FString& Ref);
	/** the slot the D-pad chose (rd.QuickCursor24): drawn or used by the attack button; -1: none (the drawn weapon's) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") int32 GetQuickChosen24() const { return QuickChosenValid24() ? QuickChosen24 : -1; }
	/** weapons drawn by the attack button from the bar's chosen slot (tests) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List24") int32 QuickDrawnByAttack24 = 0;
	/** break-downs refused because the thing is on the bar (tests) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List24") int32 QuickBreakRefused24 = 0;
	/** a thing gone from her for good (broken down, sold): its entry off the bar and its home slot forgotten, once none is left */
	void LeftForGood24(FName Entry);
	/** the refusal's words for a thing on the bar ("" when it may go) */
	FString QuickBreakRefusal24(const FString& Code) const;
	/** the list of 2026-12-09, PR 1 (RDList26a.cpp): the refusal's words for a weapon of her list with a slash on it ("" when it may go, or
	 *  rd.SlashKeep26 0) */
	FString SlashKeepRefusal26(int32 Index) const;
	/** an anvil line's code ("w<index>") whose weapon keeps its slash from the break-down: the slash's name, "" none (the HUD's mark, tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List26") FString GetCraftSlash26(const FString& Code) const;
	/** break-downs refused for a slash on the weapon (tests) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List26") int32 SlashKeepRefused26 = 0;
	/** the attack button's use of the bar's chosen slot (rd.QuickCursor24): true when it took the press (no blow then) */
	bool QuickChosenAttack24(const class APlayerController* PC, bool bOldLayout);
	/** the chosen slot drawn or used, whatever pressed it (QuickChosenAttack24's press, the list of 2026-12-11's right trigger let go) */
	bool QuickChosenDo24();
	/** the D-pad's step of the bar's cursor (rd.QuickCursor24) */
	void CycleQuickCursor24(int32 Step);
	bool QuickChosenValid24() const;
	int32 QuickChosen24 = -1;
	/** the list of 2026-11-16 (item 6): her held weapons, shield, torch and loaded bolt hidden while she rides, shown again after */
	void SetRideHands(bool bRiding);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List14") bool AreRideHandsEmpty() const;
	bool bRideHands = false;
	// ---- the list of 2026-12-11, PR 3 (RDList27c.cpp; rd.QuickRT27, rd.DungeonClock27): the right trigger off the bar, the dungeons' clock
	/** the right trigger on the main screen (rd.QuickRT27): with a slot chosen on the D-pad, held rd.QuickRtHold27 s it takes that slot off
	 *  the bar; let go sooner, the press's old meaning is fired then (Layout 0, the old layout: the chosen slot drawn or used; 1, the Rogue's
	 *  controls: the dash; 2, the casters': nothing). With no slot chosen it takes nothing. True while the press is the hold's (the caller
	 *  fires no old action on it this tick) */
	bool TickQuickRT27(const class APlayerController* PC, int32 Layout);
	/** this tick's press taken by the hold (TickCasterInput's dash reads it) */
	bool bQuickRtTook27 = false;
	/** the hold: 0 none, 1 held on QuickRtSlot27 since QuickRtAt27 (real time), 2 spent (waiting for the trigger to be let go) */
	uint8 QuickRtState27 = 0;
	double QuickRtAt27 = -1.0;
	int32 QuickRtSlot27 = -1;
	FName QuickRtEntry27;
	double QuickRtPausedT27 = 0.0;
	/** how far the hold on the chosen slot is, 0 to 1 (0: none) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List27") float GetQuickRtHold27() const;
	/** the slot the right trigger is held on, -1 none */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List27") int32 GetQuickRtSlot27() const { return QuickRtState27 == 1 ? QuickRtSlot27 : -1; }
	/** lines taken off the bar by a held right trigger; presses let go sooner (their old meaning fired as they were let go) (tests) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List27") int32 QuickRtRemoved27 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List27") int32 QuickRtTaps27 = 0;
	/** the dungeons' clock: the game instance's hour run in a level that is no town, at the town's rate (rd.DungeonClock27) */
	void TickDungeonClock27(float Dt);
	/** the day and its hour ("day N", a middle dot, "HH:MM") for under a dungeon's minimap; "" in a town or with rd.DungeonClock27 0 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List27") FString GetDungeonClock27() const;
	/** what the HUD wrote under the tactical minimap in the last half second ("" none) (tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List27") FString GetClockDrawn27() const;
	void NoteClockDrawn27(const FString& Text) { ClockDrawn27 = Text; ClockDrawnAt27 = FPlatformTime::Seconds(); }
	FString ClockDrawn27;
	double ClockDrawnAt27 = -1.0;
private:
	/** the inventory's lines of one tab (bInventoryTabs) */
	TArray<FString> TabLines(int32 Tab) const;
	/** the weapon lines with stacks: "weapon|<name>|<left>|<full>|<index>|<count>|<slash>" */
	void StackedWeaponLines(TArray<FString>& Out) const;
	void UpdateHelmet();
	// ---- level 5: spells on her and around her
	TMap<FName, float> ReadyAt;
	TMap<uint8, FName> WornRings;
	FRandomStream SpellR;
	float WardUntil = -100.f, WardPool = 0.f; int32 WardHits = 0;
	float SkinUntil = -100.f, SkinShare = 0.f, VeilUntil = -100.f, VeilEvade = 0.f, MirrorUntil = -100.f, MirrorShare = 0.f;
	float PactUntil = -100.f, PactShare = 0.f, DispelUntil = -100.f;
	// (mistward6: the stealth)
	float DexEnergy = 0.f, MaxDexEnergy = 0.f, StealthUntil = -100.f;
	bool bAmbushArmed = false, bAmbushApplying = false;
	TSet<uint32> StealthTraps;
	void TickStealth(float Dt, float Now);
	FVector RuneAt = FVector::ZeroVector, SanctumAt = FVector::ZeroVector;
	float RuneRadius = 0.f, RuneUntil = -100.f, RuneShare = 0.f, SanctumRadius = 0.f, SanctumUntil = -100.f;
	float PoisonDps = 0.f, PoisonUntil = -100.f, PoisonAcc = 0.f, WeakShare = 0.f, WeakUntil = -100.f, SlowMeShare = 0.f, SlowMeUntil = -100.f;
	bool bSlowMeOn = false;
	TWeakObjectPtr<ARDMonster> DrainTarget;
	float DrainUntil = -100.f, DrainDps = 0.f, DrainShare = 0.f, DrainTick = 0.f, DrainWisp = 0.f; int32 DrainSpell = -1;
	struct FArea
	{
		ERDSpellKind Kind = ERDSpellKind::Cloud; FVector At = FVector::ZeroVector;
		float Radius = 0.f, Left = 0.f, Dps = 0.f, Slow = 0.f, Every = 0.f, FxTimer = 0.f, HurtTimer = 0.f, StrikeTimer = 0.f;
		int32 Spell = -1, Strikes = 0;
		TWeakObjectPtr<UFXSystemComponent> Fx;
	};
	TArray<FArea> Areas;
	/** the shields and glows on her, by the spell kind that put them there */
	TMap<uint8, TWeakObjectPtr<UFXSystemComponent>> Auras;
	const FRDSpellDef* SpellOf(int32 WeaponIndex) const;
	void ReleaseSpell(int32 WeaponIndex);
	void TickSpells(float Dt, float Now);
	void SetAura(ERDSpellKind Kind, const FRDSpellDef* S, bool bOn, float Seconds = 0.f);
	FVector SpellTargetPoint(float Reach) const;
	/** a spell's hurt on a monster (its numbers, its kill counted as hers) */
	void SpellHurt(ARDMonster* Mo, float Dmg, const FVector& Where, bool bWound);
	UFXSystemComponent* SpawnSpellFx(UFXSystemAsset* Asset, const FVector& At, const FRotator& Rot, float Scale, const FRDSpellDef* S, USceneComponent* AttachTo = nullptr, FName Socket = NAME_None);
	/** her hit points fall by Amount (poison, a nova's price): she falls at 0 unless a pact holds */
	void LoseHealth(float Amount);
	void Fall();
	void UpdateMaxima();
	/** a weapon gone from her list (broken down, a scroll's done): the indices after it fixed up everywhere */
	void DropWeaponAt(int32 Index);
	/** the scroll's weapon goes once its cast and its bolts are done */
	void TickScrollWeapon();
	float WeakMul() const;
	UPROPERTY(Transient) TObjectPtr<ARDDungeonGenerator> Generator;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> WeaponComp;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> OffHandComp;
	// ---- what her clip says about the things in her hands (RDClipHold.cpp): the hand's turn before the grip, a bow's string bent round her
	void TickClipHold();
	void DrawClipCord(const FRDClipCord* C, float At, float Weight);
	UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> CordComp;
	UPROPERTY(Transient) TObjectPtr<URDBowCord> CordShownFor;
	UPROPERTY(Transient) TObjectPtr<URDBowCord> CordWrapFor;
	float HoldTurned[2] = { 0.f, 0.f };
	bool bHoldWas[2] = { false, false };
	bool bCordShown = false;
	double ArtClipUntil = 0.;          // (an art of hers plays a stab without an attack: held to its blow, though she walks)
	int32 CordVerts = 0, CordsShown = 0, ClipsLetGo = 0;
	/** per weapon (2 x its index, + 1 the off hand): its meshes carried on her while it is not drawn */
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> HolsterComps;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> LoadedBoltComp;
	UPROPERTY(Transient) TArray<TObjectPtr<USkeletalMeshComponent>> ArmourComps;
	FName WornArmour;
	// ---- mistward
	FName WornShield;
	bool bTorchHeld = false;
	FName TorchItem;
	/** a list's cursor held on a key: it steps again after a moment, then quickly */
	int32 KeyRepeatDir = 0;
	double KeyRepeatAt = 0.0;
	float HeldUntil = -100.f;
	bool bHeldOn = false;
	/** the spare copies of a set of armour or a shield she carries (each copy's durability left) */
	TMap<FName, TArray<float>> Spares;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> LeftComp;
	UPROPERTY(Transient) TObjectPtr<UPointLightComponent> TorchLight;
	UPROPERTY(Transient) TObjectPtr<UFXSystemComponent> TorchFlame;
	/** what her left hand shows: the drawn weapon's own off-hand mesh, her shield, or the torch */
	void UpdateLeftHand();
	const FRDWeaponFit* FitOf(FName Item) const;
	void WearDownShield(float Took);
	void ShowLoadedBolt(bool bShow);
	// ---- the roll
	float RollTime = -1.f, RollLen = 0.f, RollReadyAt = -100.f;
	bool bRollBack = false, bRollIgnoringMove = false;
	uint16 RollSourceId = 0;
	void EndRoll();
	float Health = 100.f, MaxHealth = 100.f;
	float Mana = 0.f, MaxMana = 0.f;
	/** her top speed is set from SavedWalkSpeed while she is slowed (an attack) or a speed potion is on her */
	bool bSpeedOverride = false;
	TMap<FName, int32> Carried;
	TArray<FName> CarriedOrder;
	TArray<FEffect> Effects;
	bool bInventoryOpen = false;
	int32 InventoryCursor = 0;
	float InventoryRepeat = 0.f;
	/** mistward: the pointer shown, where it was last tick (a row is chosen only when it moves) */
	bool bPointerShown = false;
	FVector2D LastPointer = FVector2D(-1.f, -1.f);
	/** the row the pointer used last and when: the second click of a double click is a press too, and used it again */
	int32 LastUseRow = -1;
	double LastUseTime = -100.0;
	void ResetListView();
	void ShowPointer(bool bShow);
	/** the mouse on a list: hover chooses, a click on the chosen row uses it, the wheel scrolls; true when it acted */
	void TickPointerList(APlayerController* PC, int32 Cur, TFunctionRef<void(int32)> Choose, TFunctionRef<void()> Use);
	TMap<FName, float> ArmourWear;
	FName RepairWith;
	int32 RepairCursor = 0;
	bool bCraftOpen = false;
	int32 CraftCursor = 0;
	/** the list of 2026-11-10: when the use button went down on a line to break down (real seconds; -1: not held), and whether the
	 *  hold already broke down the whole stack */
	double CraftHoldAt = -1.0;
	bool bCraftHoldDone = false;
	FString CraftHoldLine; int32 CraftHoldCursor = -1;
	void WearDownArmour();
	void RemoveCarried(FName Name, int32 Count);
	void PlayUiSound(FName Key, FName Fallback);
	void SetMessage(const FString& Text);
	void UpdateWalkSpeed();
	void TickEffects(float Dt);
	int32 WeaponIndex = -1, AttackIndex = -1;
	/** per weapon: which of its attack clips comes next */
	TArray<int32> NextOf;
	/** per weapon of the generator's list: what is left of its durability (0: it never breaks) */
	TArray<float> Wear;
	/** weapons whose durability ran out this tick (broken at the end of it: a bolt may still be on its way) */
	TArray<int32> PendingBreak;
public:
	/** the wear list made as long as the generator's weapons (a weapon added: the Martial Artist's chi attack unlocked) */
	void SyncWear();
private:
	void WearOut(int32 Index);
	void BreakWeapon(int32 Index);
	float AttackTime = -1.f, AttackLen = 0.f, AttackHit = 0.f, SavedWalkSpeed = 0.f;
	bool bHitDone = false, bDead = false, bScriptedOnly = false, bSlowed = false;
	float StaggerUntil = -100.f;
	// ---- the magic levels' controls (generator bCasterControls)
	bool bRunMode = false, bUsingGamepad = false, bRunToggleDown = false;
	void TickDevice(const APlayerController* PC);
	void TickCasterInput(const APlayerController* PC);
	// sound
	float StepDist = 0.f;
	bool bWhooshDone = false, bFallDone = false;
	void TickSounds(float Dt, float Now);
	const FRDWeaponDef* Weapon() const;
	/** the weapon of the attack going on (the drawn one when there is none) */
	const FRDWeaponDef* AttackWeapon() const;
	USkeletalMeshComponent* Body() const;
	void Strike();
	void EndAttack();
	void SetSlowed(bool bSlow);
	// ---- spells
	struct FBolt
	{
		FVector At = FVector::ZeroVector, Vel = FVector::ZeroVector;
		TWeakObjectPtr<ARDMonster> Target;
		TWeakObjectPtr<UFXSystemComponent> Fx, Core;
		TWeakObjectPtr<UPointLightComponent> Light;
		TWeakObjectPtr<UStaticMeshComponent> Mesh;
		float Flown = 0.f;
		int32 Weapon = 0;
		// level 5: a spell's bolt (its spell, its damage when not its weapon's), the monsters it passed through or jumped
		// from, jumps left; one that flies to a point (a meteor) or back to her (a drain's wisp: no hurt)
		int32 Spell = -1;
		float Dmg = -1.f;
		int32 ChainLeft = 0;
		bool bPierce = false, bGoal = false, bWisp = false;
		FVector Goal = FVector::ZeroVector;
		TArray<TWeakObjectPtr<ARDMonster>> Done;
		/** the list of 2026-11-07: with no monster to fly at, the wilderness animal ahead of her it flies at (aimed at its body:
		 *  a bolt at her hand's height passed over a wolf's back) */
		TWeakObjectPtr<class ARDWildAnimal> Animal;
		/** the list of 2026-11-11: a chi attack made at no mana (no monster in range): it pays when it meets one (PayFreeBolt) */
		bool bFree = false;
		/** the list of 2026-12-28, PR 13: a gun's: its shot's number (its pellets share it; 0: no gun's) and the whole shot's damage */
		int32 Shot34 = 0;
		float Whole34 = 0.f;
	};
	/** a free chi bolt meeting a monster (struck, or in its burst's Reach): its mana taken now, or false: it does no harm */
	bool PayFreeBolt(FBolt& B, const FVector& At, ARDMonster* Direct, float Reach);
	bool bAttackFree = false;
	void LaunchSpellBolt(int32 Spell, const FVector& From, ARDMonster* Target, float Dmg, int32 ChainLeft, const TArray<TWeakObjectPtr<ARDMonster>>& Done);
	void LaunchGoalBolt(int32 Spell, const FVector& From, const FVector& To, float Speed, bool bWisp);
	TArray<FBolt> Bolts;
	TWeakObjectPtr<ARDMonster> LastTarget;
	UPROPERTY(Transient) TObjectPtr<UFXSystemComponent> ChargeComp;
	/** every effect / light component the spells made (kept from the garbage collector; finished ones are dropped) */
	UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> SpellComps;
	struct FFlash { TWeakObjectPtr<UPointLightComponent> Light; float Age = 0.f; float Peak = 0.f; };
	TArray<FFlash> Flashes;
	/** effects to stop after a while (the burst's flames) */
	struct FTimedFx { TWeakObjectPtr<UFXSystemComponent> Fx; float Left = 0.f; bool bKill = false; };   // (bKill: gone at once at the end, not left to die away)
	TArray<FTimedFx> TimedFx;
	/** a bolt's own effects ended: its trail left a moment to fade (Linger s), then gone for good. A plain Deactivate left
	 *  some projectile systems' particles hanging in the air where the bolt burst (the user's of 2026-10-28; measured: up to
	 *  43 particles 2.5 s after) */
	void EndBoltFx(FBolt& B, float Linger = 0.4f);
	/** the attack's effects on her limbs (its weapon's LimbFx): the clip's place (the part's start, the rate), each one's
	 *  component and state (0 waiting, 1 on, 2 done) */
	float AttackT0 = 0.f, AttackRate = 1.f;
	struct FLimbOn { TWeakObjectPtr<UFXSystemComponent> Fx; float Life = 0.4f; uint8 State = 0; };
	TArray<FLimbOn> LimbOn;
	/** every limb effect made and not destroyed yet (GetLimbFxParticles) */
	TArray<TWeakObjectPtr<UFXSystemComponent>> LimbMade;
	void TickLimbFx();
	/** every limb effect still on ended: faded for its Life (or at once), then destroyed */
	void EndLimbFx(bool bNow = false);
	UFXSystemComponent* SpawnLimbFx(const FRDLimbFx& L, bool bAttach);
	/** bolts stuck where they struck, and how long they stay */
	struct FStuck { TWeakObjectPtr<UStaticMeshComponent> Mesh; float Left = 0.f; };
	TArray<FStuck> Stuck;
	void PlaceBoltMesh(UStaticMeshComponent* C, const FRDWeaponDef& W, const FVector& At, const FVector& Dir) const;
	UFXSystemComponent* SpawnFx(UFXSystemAsset* Asset, const FVector& At, const FRotator& Rot, float Scale, USceneComponent* AttachTo = nullptr, FName Socket = NAME_None);
	/** the same for an effect fired and forgotten: told to end (RDFxEnd31), a spell's not before its Duration */
	void FireFx31(UFXSystemAsset* Asset, const FVector& At, const FRotator& Rot, float Scale, USceneComponent* AttachTo = nullptr, FName Socket = NAME_None);
	void FireSpellFx31(UFXSystemAsset* Asset, const FVector& At, const FRotator& Rot, float Scale, const FRDSpellDef* S, USceneComponent* AttachTo = nullptr);
	UPointLightComponent* MakeLight(const FVector& At, const FLinearColor& Color, float Intensity, float Radius);
	ARDMonster* PickTarget(float Reach, bool bNeedSight) const;
	bool CanSee(const FVector& From, const AActor* Target) const;
	void LaunchBolt();
	void TickBolts(float Dt);
	void Burst(FBolt& B, const FVector& At, ARDMonster* Direct);
	/** level 5: a spell's bolt bursts (or a meteor lands): its hurt, slow, burn, explosion, its next jump */
	void SpellBurst(FBolt& B, const FVector& At, ARDMonster* Direct);
	/** level 5: a piercing bolt passes through a monster: it is hurt, the bolt flies on */
	void SpellPierce(FBolt& B, ARDMonster* Mo, const FVector& At);
	void StopCharge();
};

/** the list of 2026-12-05, PR 2 (RDList24b.cpp): rd.QuickBar24 (nothing on the bar broken down, items' slot tags, the remove key, a
 *  thing gone for good off the bar) and rd.QuickCursor24 (the D-pad moves a cursor; the attack button draws or uses) */
bool RDQuickBar24();
bool RDQuickCursor24();
/** the list of 2026-12-11, PR 3 (RDList27c.cpp): rd.QuickRT27 (the right trigger takes a line off the quick bar), rd.DungeonClock27 (the
 *  hour runs below and is written under the tactical minimap); the pad's key that takes a line off the bar in the inventory ("RT", "R3") */
bool RDQuickRT27();
bool RDDungeonClock27();
const TCHAR* RDQuickOffPad27();
