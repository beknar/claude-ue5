// random_dungeon_level: a wandering monster. Picks a random room of its section, walks there over the section's tile grid
// (hallways, doorways, free floor; doors on the way are pushed open and close again behind it), idles a while, repeats.
// No controller: CharacterMovement runs without one, the clips (idle / walk) play directly on the mesh.
// random_dungeoncombat_level (the generator's bCombat): it has hit points and does damage. When the player comes near
// and there is a way to her it gives chase over the same tile grid, attacks when she is in reach (one of its attack
// clips; the blow lands at the clip's hit time if she is still there), flinches when hit and dies at 0 hit points (its
// death clip; the body stays a while and no longer blocks). Its hit points and damage are the player's, scaled by the
// tier of its section (weaker in the start section) and by its kind.
// A blow leaves a wound on this monster only: the mesh vertex nearest to the weapon (on the attacker's side) is found
// with the pose as it is, and its place in the reference pose goes into this monster's own instance of the generator's
// WoundMaterial, laid over its mesh (an overlay material: the pack's materials stay as they are); the wound stays on
// the skin as the monster moves, and blood runs down from it as its hit points go. Its voice and footsteps are the
// generator's Sounds "Monster.<SoundSet>.*", played where it is.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "RDTypes.h"
#include "RDMonster.generated.h"

class ARDSection;
/** a name's hash by its letters (the user's of 2026-12-28): GetTypeHash(FName) is the name's place in this process's table, another number each
 *  time the game starts, so what was drawn from it did not fall alike from one game of a seed to the next */
inline uint32 RDNameHash(FName N) { return FCrc::StrCrc32(*N.ToString().ToLower()); }
class ARDDungeonGenerator;
class UMaterialInstanceDynamic;
class UFXSystemComponent;
class UStaticMesh;

/** a clip's length (s; 1 for none or not a sequence) */
float RDClipLength(const UAnimationAsset* A);

UCLASS()
class CLAUDE_UE5_API ARDMonster : public ACharacter
{
	GENERATED_BODY()

public:
	ARDMonster();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") TObjectPtr<ARDSection> Section;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") FName MonsterName;
	/** its place in the order its section spawns monsters in (a section generated again skips the ones she killed) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") int32 SpawnIndex = -1;
	/** the wilderness: its place id * 16 + its number in the group (-1 elsewhere), recorded when it dies */
	int64 WildKey = -1;
	/** the user's of 2026-12-28 (RDFightSim.cpp): a simulated fight's number for it, given in the order they are laid (0, every other game: the
	 *  engine's own). Rules that ask GetUniqueID() (its side step, a stun's wait, the allies' spacing) fall alike each time the fight is played */
	uint32 SimId = 0;
	/** not 0: every monster made takes the next (from its making on: its first waits are drawn in Setup) */
	static uint32 NextSimId;
	uint32 GetUniqueID() const { return SimId ? SimId : Super::GetUniqueID(); }
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") int32 TripsDone = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") int32 Repaths = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") int32 AttacksMade = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") int32 HitsLanded = 0;

	void Setup(ARDSection* InSection, const FRDMonsterDef& Def, int32 InSeed);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") bool IsWalking() const { return Path.Num() > 0 && WaitTime <= 0.f; }
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") FVector GetGoal() const { return Goal; }

	// ---- fighting
	/** true when this killed it */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") bool ApplyDamage(float Amount, AActor* From);
	/** the same, struck at a known point (a spell's bolt): the wound goes there */
	bool ApplyDamageAt(float Amount, AActor* From, const FVector* At);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") float GetHealth() const { return Health; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") float GetMaxHealth() const { return MaxHealth; }
	/** the list of 2026-11-27's seventh phase: how far a height is from its body's span rather than its middle (its capsule over a normal
	 *  monster's 1 m half height taken off): her blows, her aim and her abilities reach a giant 7 m tall from its feet, as any monster
	 *  of 2 m is reached (unchanged for those) */
	float SpanZ18(float Z) const;
	const FString& GetTitle() const { return Title; }
	/** the giants: the radius her blows reach it at (its body's, from its mesh's bounds as laid: a giant's body spreads past its capsule, and
	 *  she could not come near enough with a short blade (gi18f)); its capsule's for every other monster */
	float ReachRadius18() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") float GetReachRadius18() const { return ReachRadius18(); }
	float BodyRadius18 = 0.f;
	/** the list of 2026-11-27's seventh phase, its second part: a peaceful giant: it notices no one, hunts no prey and is no one's target
	 *  (her allies', her aim's) until it is struck; struck, it fights as any monster (bAggro) */
	bool bPassive18 = false;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") bool IsPeaceful18() const { return bPassive18 && !bAggro; }
	/** the giants: its walk and chase a share quicker for its stride (its speed set again by Empower and SetStrength comes before) */
	void SetWalkScale18(float S, float ClipS);
	/** the list of 2026-11-22's phase 25: a medic's heals given and the hit points they gave back (RDFortress25.cpp) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Fortress25") int32 GetHealsGiven() const { return HealsGiven; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Fortress25") float GetHealedTotal() const { return HealedTotal; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Fortress25") bool IsHealer() const { return bHeals; }
	/** for the tests: why its last look for a patient found none ("wait", "cooldown", "none", "sight", "elite", "taken") or "heal" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Fortress25") FString GetHealWhy25() const { return HealWhy25; }
	FString HealWhy25;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") float GetDamage() const { return Damage; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") bool IsDead() const { return bDead; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") bool IsAggro() const { return bAggro; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") bool IsAttacking() const { return AttackTime >= 0.f; }
	/** world time it was last hurt (HUD: its bar shows for a while) */
	float LastHurtTime = -100.f;
	/** the same as ApplyDamageAt; a burn or a cloud's hurt neither makes it flinch nor wounds it */
	bool ApplyDamageEx(float Amount, AActor* From, const FVector* At, bool bFlinch, bool bWound);

	// ---- random_dungeonmagic_level5
	/** the tier of rooms it was spawned in, its ability and how strong (the generator's TierAbility) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") int32 Tier = 1;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") ERDMonsterAbility Ability = ERDMonsterAbility::None;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") float AbilityPower = 0.f;
	/** the gallery's name (the HUD's bar) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") FString Title;
	/** a corpse that stays (the generator's bKeepCorpses): dead, lying where it fell */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") bool IsCorpse() const { return bDead && bCorpse; }
	/** a section generated again lays the one she killed there: dead at once, at the end of its death clip, silent */
	void LayDead();
	/** it fights on her side for Seconds (0: until it falls), with these hit points and damage (a corpse rises first) */
	void BecomeAlly(float Seconds, float InHealth, float InDamage);
	/** new hit points' top and blow, its share of hit points kept, and with another tier its speed, blows' pace and ability as
	 *  that tier's (a summon grown as a tier opens); false if nothing changed */
	bool SetStrength(int32 InTier, float InMaxHealth, float InDamage);
	/** its hit points as a share of its top (a summon brought from the other level as hurt as it was) */
	void SetHealthShare(float Share) { if (!bDead) Health = FMath::Max(1.f, FMath::RoundToFloat(MaxHealth * FMath::Clamp(Share, 0.f, 1.f))); }
	/** the list of 2026-11-08b's sixth phase: an ally healed (the Summoner's healing, her soul harvest); its pace of blows (her
	 *  frenzy: its wait between blows divided by it) and a boost on its blows until a time (her soul harvest).
	 *  The list of 2026-11-11: a heal on a monster under Withering Brand is its share less (RDList11c.cpp) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List11") void HealBy(float Amount);
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon") float AllyPace = 1.f;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon") float AllyBoost = 1.f;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon") float AllyBoostUntil = -100.f;
	/** mistward4 (bAllySpacing): the way and strength (0 none; about 1 standing in another) her ally steps to keep clear of
	 *  her other allies and of her (RDMistward4.cpp) */
	FVector AllySpacingPush() const;
	/** the way to move along Dir with that push: its part against Dir taken out (an ally queuing behind another was turned
	 *  back from its foe, the PR review's find), the rest added; Dir itself when there is none */
	FVector AllySteer(const FVector& Dir) const;
	/** the list of 2026-11-20 (item 3, RDList15.cpp): the way and strength her ally steps off her line while she presses toward it
	 *  within 1.2 m (0 none): sideways to the side with room, else ahead of her */
	FVector AllyYield15();
	/** times it has stepped aside for her (a test's count) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List15") int32 Yields15 = 0;
	float YieldUntil15 = -100.f, YieldStart15 = -100.f;
	FVector YieldDir15 = FVector::ZeroVector;
	/** something solid within Len along Way (her and her allies passed over) */
	bool YieldBlocked15(const FVector& Way, float Len) const;
	/** the list of 2026-11-20 (item 2): solid to her, passing her other allies and the monsters (RDList15.cpp) */
	void SetAllyCollision15(bool bSolid);
	/** put on the ground at Feet (its capsule over it), its way forgotten */
	void ArriveAt15(const FVector& Feet);
	AActor* GetCurrentFoe() const { return CurrentFoe.Get(); }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") bool IsAlly() const { return bAlly; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") float GetAllyTimeLeft() const { return AllySeconds > 0.f ? AllyLeft : 0.f; }
	void SetChampion(bool b) { bChampion = b; }
	/** mistward_castle (the Summoner): the Summon spell that brought it to her side (none: it was not summoned so) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") FName SummonSpell;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") bool IsChampion() const { return bChampion; }
	/** the spells' hold on it: slowed (a share of its speed) for Seconds, a burn (hit points a second, a share of it back to
	 *  her), a curse (it takes Share more and deals Share less), a push, a pull toward a point */
	void SlowFor(float Share, float Seconds);
	void AddBurn(float PerSecond, float Seconds, float DrainShare);
	void CurseFor(float Share, float Seconds);
	void Knock(const FVector& Velocity);
	void PullToward(const FVector& To, float Speed, float Dt);
	/** the third list's slashes: blinded (Share of its blows miss) for Seconds; held (stunned) for Seconds */
	void BlindFor(float Share, float Seconds);
	void StunFor(float Seconds);
	/** the list of 2026-11-12's seventh phase (the Rogue's arts, RDRogue12.cpp): it has lost her (the smoke: no foe of hers for
	 *  Seconds); marked (it takes Share more from her); exposed (its armour eaten: it takes Share more from everyone) */
	void LoseHerFor(float Seconds);
	void MarkFor(float Share, float Seconds);
	void ExposeFor(float Share, float Seconds);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") bool HasLostHer() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") float GetMarkShare() const;
	/** the list of 2026-11-20's thirteenth phase: a contract's beast whose weakness she has learned takes this share more from her blows */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon") float WeakShare15 = 0.f;
	/** tests: the key its kill is kept under in the wilds (place x 16 + n; -1 none) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") int64 GetWildKey() const { return WildKey; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") float GetExposedShare() const;
	float LostHerUntil = -100.f, MarkUntil = -100.f, MarkShare = 0.f, ExposedUntil = -100.f, ExposedShare = 0.f;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") float GetBlindShare() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") bool IsStunned() const { return Stun > 0.f && bStunHeld; }
	/** blows it swung that missed for its blindness (tests) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon") int32 BlindMisses = 0;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") float GetSlowShare() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") float GetCurseShare() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") bool IsBurning() const { for (const FBurn& B : Burns) if (B.Src35.IsNone() || B.Type35 == ERDDamageType::Fire) return true; return false; }
	/** walking speed now (its kind's, by its tier, slowed) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") float GetWalkSpeed() const { return WalkSpeed; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") float GetAttackInterval() const { return AttackInterval; }
	/** the one it fights now (none: nobody) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") AActor* GetFoe() const { return CurrentFoe.Get(); }

	// ---- the list of 2026-11-11 (RDList11c.cpp): the Warlock's curses and two slashes' marks on it
	/** one of the curses for Seconds: Amount its share (Rot: hit points a second), Element Ruin's, Group Kinship's binding */
	void Curse11(ERDCurseEffect E, float Seconds, float Amount, FName Element = NAME_None, int32 Group = -1);
	bool HasCurse11(ERDCurseEffect E) const;
	float CurseLeft11(ERDCurseEffect E) const;
	float CurseAmount11(ERDCurseEffect E) const;
	void EndCurse11(ERDCurseEffect E);
	/** tests: "<curse>|<seconds left>|<amount>|<more>" for each curse on it */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List11") TArray<FString> GetCurseLines() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List11") bool IsAfraid() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List11") bool IsSilenced() const;
	/** the Sunder and Weaken slashes: it takes Share more for Seconds; its blows Share weaker for Seconds */
	void SunderFor(float Share, float Seconds);
	void WeakenFor(float Share, float Seconds);
	/** its blow's factor (a curse, a weakening) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List11") float BlowMul() const;
	/** a hold from her slashes and curses (the Quake Slash, Brittle Bones' knock-down) that keeps the final boss's poise: within
	 *  FinalBossPoise of his last flinch he shrugs it off (PR #48's review); whether it held */
	bool HoldFor11(float Seconds);
	/** any of the thirteen curses on it now (the HUD's mark, every frame: no lines built) */
	bool HasAnyCurse11() const;
	/** an elite (hell's, or past its tier's hit points by a quarter) or a boss */
	bool IsEliteOrBoss() const;
	/** tests: what its curses did (doubled blows, knockdowns, hit points given to her, hurt shared, doom's burst, executed) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List11") int32 CritsTaken = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List11") int32 KnockedDown = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List11") float LeechGiven = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List11") float KinShared = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List11") float DoomBurst = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List11") bool bDoomExecuted = false;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List11") int32 SilencedRefusals = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List11") int32 CursesSpread = 0;
	/** the damage it takes, its curses' share in it (and what they do with it); after it, what follows from it */
	float CurseDamageIn(float Amount, AActor* From);
	void CurseAfterHit(float Amount);
	void CurseOnDeath();
	void TickCurses11(float Dt);
	/** afraid: a step away from her (true: the frame is taken) */
	bool TickFear(float Dt);
	// ---- the list of 2026-12-17, PR 14 (RDList29m.cpp): damage types
	/** its kind's types (FRDMonsterDef::BlowType, ShotType, BeamType), set in Setup */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") ERDDamageType BlowType29 = ERDDamageType::None;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") ERDDamageType ShotType29 = ERDDamageType::None;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") ERDDamageType BeamType29 = ERDDamageType::None;
	/** the type of the last hit it took (ApplyDamageEx), and how many hits it has taken of each type (tests) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") ERDDamageType LastHitType29 = ERDDamageType::None;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") int32 TypedHits29 = 0;
	/** Elemental Ruin's type (from the last spell she cast; None: the element's compare, as before) */
	ERDDamageType RuinType29 = ERDDamageType::None;
	void SetupTypes29(const FRDMonsterDef& Def);
	// ---- the list of 2026-12-17, PR 15 (RDList29n.cpp): resistances
	/** its kind's resistances and weaknesses (FRDMonsterDef::Resists29), set in Setup */
	TArray<FRDResist29> Resists29;
	/** the types she has hit it with (a bit by ERDDamageType): its name line shows its resistance or weakness to those */
	uint32 HerHitTypes29 = 0;
	/** a contract's beast: the type its weakness takes (from its words; None: every blow of hers, as before) */
	ERDDamageType WeakType29 = ERDDamageType::None;
	/** the multiplier the last hit took for its type (tests) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") float LastResistMul29 = 1.f;
	void SetupResist29(const FRDMonsterDef& Def);
	/** its game tier (the generator's GlobalTier of its rooms' tier), 1 to 30 */
	int32 ResistTier29() const;
	/** its resistances (Pos) and weaknesses (Neg, as a positive share) to a type at its tier, summed, uncapped (rd.Resist29 0: none) */
	void ResistSum29(ERDDamageType InType, float& OutPos, float& OutNeg) const;
	/** the multiplier on a hit of a type: RDResistMul29 with the generator's Resist29Cap and Resist29WeakCap (1: no type, or rd.Resist29 0) */
	float ResistMul29(ERDDamageType InType) const;
	/** a contract's known weakness counts for a hit of this type (rd.Resist29 0, rd.Types29 0 or an untyped weakness: every hit of hers) */
	bool ContractWeakHits29(ERDDamageType InType) const;
	/** its name line's marks: "  RESISTS FIRE 40%", "  WEAK TO BLUNT 30%" for each type she has hit it with (none with rd.Resist29 0) */
	FString ResistMarks29() const;
	// ---- the list of 2026-12-17, PR 21b (RDList29y.cpp): behaviours of the wilds
	/** its behaviour's state (its kind looked up in the generator's WildBehave29 on its first tick out in the wilds) */
	struct FBehave29
	{
		int32 Kind = -1;          // (-1 not looked up yet; 0 none; 1 pack, 2 rise, 3 drop, 4 caster, 5 charge, 6 swoop)
		float Height = 0.f;
		TWeakObjectPtr<UAnimationAsset> Fly;
		bool bBuried = false, bRising = false, bKnockArmed = false;
		ECollisionResponse PawnResp = ECR_Block;
		float RiseT = 0.f, RiseLen = 1.f, RiseFrom = 0.f, Lift = 0.f, LiftWant = 0.f, SprungAt = -1.f;
		int32 Phase = 0;
		float PhaseT = 0.f, Angle = 0.f, ChargeLeft = 0.f, ChargeWait = 0.f, BlinkWait = 0.f, MaxLift = 0.f, MinLiftDive = 0.f;
		FVector ChargeDir = FVector::ZeroVector;
		int32 HerLanded = 0;          // (PR #305's review: its blows that reached her (bLastBlowLanded29))
		int32 KnockHits = 0, Blinks = 0, Charges = 0, Swoops = 0, Rises = 0;
		int32 ChargeBlows = 0, ChargeSpent = 0;          // (tests: charges that came to a blow at her, and those that ran out before)
		FName Role = NAME_None;
		// (the pack's ring: its slot of the anchor's (-1 none) and the pack's size then; its bearing from the line of the one at her and whose
		// line that was (its side of the line kept while the same one is at her); the way left round her to its slot; when it was last at her)
		int32 PackSlot = -1, PackSlotN = 0;
		uint32 PackRelOf = 0;
		float PackRel = -1.f, PackDisp = 0.f, PackLastTurnT = -100.f;
		// (the log and the tests: why its behaviour was not entered; when it last said so)
		FName Why = NAME_None;
		float LogT = -100.f;
	};
	FBehave29 B29;
	/** its kind (0: none, out of the wilds, or not in the table) */
	int32 BehaveKind29();
	/** its body lifted over (below 0: under) its capsule's place, in cm */
	void SetLift29(float NewLift);
	/** an ambusher hidden (no block to her, no mark, no aim of hers) or shown again; up out of its place, fighting */
	void Bury29(bool bOn);
	bool BuryNow29();
	void Spring29();
	/** a blow started as its reach's does (false: no clip, or a swing on) */
	bool StartBlow29();
	/** a swooper's flight clip left for its idle */
	void EndFly29();
	/** every tick (Tick): its kind looked up, the knock-down of a charge's blow, a rise's or drop's body, a swooper's height and clip */
	void TickBehaveBody29(float Dt);
	/** TickCombat: an ambusher hidden takes the frame until she comes near or it is struck (true: the frame is taken) */
	bool TickAmbush29(float Dt);
	/** TickCombat before its reach: the pack's ring, the caster's distance, the charge, the swoop (true: the frame is taken) */
	bool TickBehave29(AActor* P, bool bFoePlayer, const FVector& D, float Dist, float Dz, float Gap, float Dt);
	/** a caster away from her to Keep (false: no ground to stand on there) */
	bool Blink29(const FVector& Pl, float Keep);
	/** tests: "kind|buried|hidden|lift|role|phase|blinks|charges|swoops|rises|aggro|mesh bottom over its feet|max lift|min lift in a dive|branch|
	 *  charge blows|charges spent" */
	FString BehaveLine29() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") bool IsBuried29() const { return B29.bBuried; }
	// ---- the list of 2026-12-17, PR 13a (RDList29l.cpp): kept out of lava
	/** the way it last turned off a lava line (+1 / -1, 0 none: kept while the lava is ahead, so it walks round, not back and forth);
	 *  the times it was turned (tests) */
	int32 LavaSide29 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") int32 LavaTurns29 = 0;
	/** the ticks it was steered out of the lava it stood in (tests) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") int32 LavaOuts29 = 0;
	// ---- the list of 2026-12-25, PR 6 (RDList32b.cpp): a run, blows to any side, a body of balls on its bones, sides, herds, far poses
	void Setup32(const FRDMonsterDef& Def);
	struct FBall32 { FName Bone; float R = 0.f; };
	/** its body's balls (none: its capsule alone, as every kind before; or rd.BodyBones32 0) */
	TArray<FBall32> Body32;
	bool HasBody32() const;
	/** the ball nearest to From in plan among those within Zr of its height: nearer than Dist, D (from From toward it, in plan) and Dist (to its
	 *  skin) become its own and At its point nearest to From */
	bool BodyNear32(const FVector& From, float Zr, FVector& D, float& Dist, FVector* At = nullptr) const;
	/** the gap in plan from a point to its capsule or, nearer, to its body */
	float Gap2D32(const FVector& At) const;
	/** a segment (a bolt's step) against its balls: the share of the way at the first it meets, and where */
	bool BodyOnSegment32(const FVector& A, const FVector& B, float Pad, float& T, FVector& At) const;
	/** she is eased out of its body; never through a wall: pinned, she is let through for a moment */
	void PushHer32(float Dt);
	float PinnedT32 = 0.f, LetUntil32 = -100.f, PushedCm32 = 0.f; int32 LetBy32 = 0;
	/** its blow's way: whether the attack swinging reaches a foe at D; an attack whose way D is in (-1: none) */
	bool BlowReaches32(const FVector& D) const;
	int32 PickArc32(const FVector& D);
	/** the way to face so that the nearest of its blows' ways points along D (a tail's: its back to its foe) */
	FVector ArcWay32(const FVector& D) const;
	int32 SwingK32 = -1;
	/** one clip: crossfaded for a kind with a run, else played as before; the playing clip's rate; the clip now */
	void Clip32(UAnimationAsset* A, bool bLoop, float Blend = 0.15f, float Start = 0.f, float Rate = 1.f);
	void ClipRate32(float Rate);
	UAnimationAsset* ClipNow32() const;
	/** its gait's rate at a speed */
	void GaitRate32(float Speed, float MaxRate);
	bool WantsRun32() const;
	/** its speed after a foe */
	float ChaseSpeed32(float Before) const { return RunSpeed32 > 0.f ? RunSpeed32 * SpeedScale : Before; }
	/** its side, whose herd it is of (-1 none), who struck it or its herd last, and when */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List32") FName Side32 = NAME_None;
	UPROPERTY(BlueprintReadWrite, Category = "RandomDungeon|List32") int32 HerdId32 = -1;
	TWeakObjectPtr<AActor> Striker32;
	float StruckAt32 = -100.f, FleeUntil32 = -100.f;
	bool FightsSide32(const ARDMonster* Other) const;
	/** it or one of its herd was struck by From: the herd wakes (each runs or fights by its kind) */
	void Alarm32(AActor* From);
	/** its foe among the other sides (null: none nearer than BestD); for a peaceful kind only the one that struck it */
	AActor* SideFoe32(float BestD) const;
	/** its fight is with another monster of the wilds, or it runs: no fight of hers (fast travel, the encounters, the cough) */
	bool IsBusyElsewhere32() const;
	/** running from the one that struck its herd (true: the frame is taken) */
	bool TickFlee32(float Dt);
	/** a clip while it stands; its pose slowed with its distance */
	void TickRest32(float Dt);
	void TickFar32(float Dt);
	/** tests: "side|herd|branch|running|speed|clip|far mode|balls|striker|aggro|peaceful|pinned|side blows|flees" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List32") FString GetLine32() const;
	/** tests: "x|y|z|r" of each ball as it is now */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List32") TArray<FString> GetBalls32() const;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List32") int32 SideBlows32 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List32") int32 Flees32 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List32") int32 FarMode32 = 0;
	bool bNew32 = false;
	/** PR 12: a machine (ARDJunkCar32): sparks for blood, no wound, no flinch, no corpse */
	bool bMachine32 = false;
	virtual void HitMachine32(const FVector& At);
	// ---- the list of 2026-12-28, PR 12 (RDBunkerFoes34.cpp): a bunker's own kinds
	/** tests: "<bursts>|<blows its shield stopped>|<machine>|<fixed>|<its aim's yaw, world>|<rounds of its last shot>|<flinches held off>|<she knocked down>|<muzzle x y z>|
	 *  <the way it aims x y z>|<burst's hits on her>|<burst's hits on others>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List34") FString GetFoeLine34() const;
	FName ShotSound34() const { return Foe34.ShotSound; }
	/** PR 11 (RDList32f.cpp): tests: "shots|pellets|left|reloads|reloading s|state|in cover s|muzzle x y z|barrel x y z|last shot from x y z|its way x y z|cover x y z" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List32") FString GetGunLine32() const;
	bool HasGun32() const { return !Gun32.Muzzle.IsZero() && GunMesh32 != nullptr; }
private:
	void SetupGun32(const FRDMonsterDef& Def, UStaticMeshComponent* Weapon);
	/** the barrel's end and the way it points, in the world */
	bool GunMuzzle32(FVector& At, FVector& Way) const;
	/** the gun fired: its pellets, its sound, a shot fewer; the last one: it reloads */
	void FireGun32(ARDDungeonGenerator* G, const FVector& From, const FVector& Aim);
	/** it keeps its distance, goes behind what stands near to reload, steps out to shoot */
	bool TickGunner32(AActor* P, const FVector& D, float Dist, float Dz, float Gap, float Dt);
	bool FindCover32(const FVector& Foe, FVector& Behind, FVector& Peek, bool& bRound) const;
	/** its cover reached round the thing, by the side it looks out from */
	bool bCoverRound32 = false;
	/** the list of 2026-12-28, PR 12 (RDBunkerFoes34.cpp) */
	void SetupFoe34(const FRDMonsterDef& Def);
	void TickFoe34(float Dt);
	/** what is left of a hit once its shield has taken its share (1: all of it) */
	float Shield34(const AActor* From, const FVector* At);
	bool TakeFlinch34();
	void Burst34();
	/** the rounds of its shot after the first */
	void TickVolley34(AActor* P);
	/** it stands and turns what it aims with; true: the frame is taken */
	bool TickFixed34(AActor* P, const FVector& D, float Dist, float Dz, float Gap, float Dt);
	void TurnTo34(const FVector& Dir, float Dt);
	FVector AimWay34() const;
	UPROPERTY(Transient) FRDFoe34 Foe34;
	float AimYaw34 = 0.f, BlockedAt34 = -100.f, FlinchAt34 = -100.f;
	int32 Volley34 = 0, Bursts34 = 0, Blocks34 = 0, Poise34 = 0, Knocks34 = 0, BurstHer34 = 0, BurstOthers34 = 0;
	bool bBurst34 = false;
	UPROPERTY(Transient) FRDGun32 Gun32;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> GunMesh32;
	int32 GunLeft32 = 0, GunShots32 = 0, GunPellets32 = 0, Reloads32 = 0, CoverState32 = 0;
	bool bReloadClip32 = false;
	float ReloadLeft32 = 0.f, CoverWait32 = 0.f, CoverTime32 = 0.f, CoverGo32 = 0.f;
	FVector CoverAt32 = FVector::ZeroVector, PeekAt32 = FVector::ZeroVector, ShotFrom32 = FVector::ZeroVector, ShotWay32 = FVector::ZeroVector;
	UPROPERTY(Transient) TObjectPtr<UAnimationAsset> RunAnim32;
	UPROPERTY(Transient) TArray<TObjectPtr<UAnimationAsset>> Rests32;
	UPROPERTY(Transient) TObjectPtr<UAnimationAsset> RoarClip32;
	float RunSpeed32 = 0.f, RunClip32 = 400.f, TurnRate32 = 0.f, SideSight32 = 3500.f, SideBlow32 = 1.f, RestLeft32 = 0.f, FarNext32 = 0.f, RoarLeft32 = 0.f;
	bool bRunning32 = false, bFlees32 = false, bBlend32 = false;
	TArray<FName> Foes32;
	TArray<FVector2f> Arcs32;
	mutable TWeakObjectPtr<ARDMonster> SideCache32;
	mutable float SideNext32 = -100.f;
	friend class ARDDungeonGenerator;
	friend class ARDJunkCar32;
	friend class ARDBunkerCar34;
	float C11Until[(int32)ERDCurseEffect::Count] = {};
	float C11Amount[(int32)ERDCurseEffect::Count] = {};
	FName RuinElement = NAME_None;
	int32 KinGroup = -1, CritRolls = 0;
	/** Curse of Rot: when each of its (up to) three poisons ends; a stack is free again once its poison has run out */
	float RotEnds[3] = { -100.f, -100.f, -100.f };
	int32 RotStacksNow() const;
	float DoomTaken = 0.f, DreadTaken = 0.f, SunderUntil = -100.f, SunderShare = 0.f, WeakenUntil = -100.f, WeakenShare = 0.f;
public:

	// ---- the list of 2026-12-31, PRs 2 and 3 (RDList35a.cpp, RDList35b.cpp): the Rogue's poisons and traps on it
	/** one dose: Dps her weapon's damage a second, Src where it comes from (the same again refreshes or stacks); true: it died of it */
	bool Poison35(const FRDPoison35& P, float Dps, FName Src, AActor* From);
	void AddVenom35(float PerSecond, float Seconds, int32 Stack, FName Src, ERDDamageType Type);
	/** how long a hold of Seconds takes on it now (a boss a third, each within 20 s of the last half as long; 0: none), and counts it */
	float HoldTime35(float Seconds);
	/** held still, stiff or asleep; the seconds it took (0: none) */
	float HoldStill35(float Seconds, bool bSleep, float InWakeMul);
	/** struck: a sleeper wakes, the blow this many times as hard */
	float WakeBlow35();
	AActor* ConfusedFoe35() const;
	void ConfusedBlow35(ARDMonster* On, float Dmg);
	void VenomTick35(float& Acc, ERDDamageType Type);
	/** set down somewhere else, her lost for so long */
	void SetDown35(const FVector& To, float Lost);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List35") bool IsConfused35() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List35") bool IsAsleep35() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List35") bool IsParalysed35() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List35") float GetChill35() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List35") int32 GetVenoms35() const;
	bool IsBoss35() const { return bBoss || bFinalBoss; }
	bool IsRoomGuard35() const { return HomeRoom >= 0; }
	bool IsFixed35() const { return Foe34.bFixed; }
	/** what it is under, in words for its name line; its state for the tests: "asleep s|paralysed s|confused s|chill|venoms|venom a second|
	 *  doses|holds|holds shrugged|wakes|confusions|blows confused|elite|its blows' share" */
	FString StateWords35() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List35") FString GetState35() const;
	float AsleepUntil35 = -100.f, ParalysedUntil35 = -100.f, ConfusedUntil35 = -100.f, ChillUntil35 = -100.f, ChillShare35 = 0.f, WakeMul35 = 1.f, LastHold35 = -100.f;
	int32 Holds35 = 0, HoldsShrugged35 = 0, Wakes35 = 0, Confusions35 = 0, ConfusedBlows35 = 0, Poisoned35 = 0;

	// ---- mistward_castle
	/** as strong as a monster of tier InTier, times the multipliers, bigger by ScaleMul; its bar's name (a boss, a guard) */
	void Empower(int32 InTier, float HealthMul, float DamageMul, float ScaleMul, const FString& InTitle);
	/** the list of 2026-11-11: the Escape menu's difficulty on its hit points and blows (Setup and Empower call it) */
	void ApplyDifficulty();
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") bool bHellElite = false;
	bool bDifficultyCounted = false;
	/** the factors the difficulty (and hell's elite) put on its hit points and blow (Raise Dead takes them off) */
	float DiffHealthMul = 1.f, DiffDamageMul = 1.f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") bool bBoss = false;
	/** the list of 2026-12-05: a throne room's usurper (bBoss too): no boss's gold, hoard, quest count or slash (rd.OneBoss24) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon|List24") bool bUsurper24 = false;
	/** Brokenspire: the room of its section it keeps to (-1: none). It wanders only there, and takes no foe outside it: she
	 *  fights it in the room or walks out (the Mistward Hall's guards) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") int32 HomeRoom = -1;
	/** the wilderness (RDWildPlaces.cpp): no tile grid out here; it wanders round HomeAt, notices her by distance and
	 *  height alone, chases her straight, and gives up beyond WildLeash of its home */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") bool bOpenGround = false;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") FVector HomeAt = FVector::ZeroVector;
	/** the list of 2026-12-28, PR 8 (RDList34e.cpp): walking starts at 25 cm/s and ends at 10; a far walker's pose rate; a herd's pace */
	bool Walks34(float Speed) const;
	bool IsWalkingAnim34() const { return bWalkingAnim; }
	float FarInterval34(int32 Mode, float Interval) const;
	void HerdGo34(const FVector& Place, const FVector& Drift, bool bFar);
	FString HerdSay34() const;
	float HerdSpeed34 = 0.f, HoldUntil34 = -100.f; bool bFarWalk34 = false;
	/** a body of balls (a dinosaur) laid along the ground it stands or lies on (list 34, PR 16: RDList34g.cpp): its mesh's turn, degrees up at the head and down on its right */
	void TickLean34(float Dt);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List34") FVector2D GetLean34() const { return FVector2D(Lean34); }
	FVector2f Lean34 = FVector2f::ZeroVector, LeanTo34 = FVector2f::ZeroVector; float LeanNext34 = 0.f, LeanHalf34 = -1.f; float FeetFore34 = 0.f, FeetHind34 = 0.f; bool bFourFeet34 = false; FQuat LeanBase34 = FQuat::Identity;
	/** the list of 2026-11-20's eleventh phase: a roamer walked on to a point of its round (its trip there at once, no wait) */
	void WalkTo15(const FVector& P) { Path.Reset(); Path.Add(P); Goal = P; StuckTime = 0.f; WaitTime = 0.f; }
	/** the list of 2026-11-12's fourth phase (a lair hidden behind something): the cover's radius round HomeAt (cm; 0 none), in which
	 *  it wanders, and its way out (a point just outside its opening), through which it goes after her and comes home */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") float CoverR = 0.f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") FVector CoverExit = FVector::ZeroVector;
	/** the list of 2026-12-26 (RDList33e.cpp): of a big fort: its yard and its gate, or a post it never leaves */
	void TakePost33(const FVector2D& Mid, const FVector& Exit, float R, bool bHold);
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") bool bHold33 = false;
	/** the cover's outer radius (cm: its farthest piece's reach), inside which it keeps to its opening */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") float CoverOutR = 0.f;
	/** the way round a lair's cover, outside its walls, from From's side to To's (none when they are on the same side) */
	void CoverRound(const FVector& From, const FVector& To, TArray<FVector>& Out) const;
	/** the list of 2026-11-10: an ambush's: it hunts her until HuntUntil (game seconds), from any distance under 150 m */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") bool bHunting = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") float HuntUntil = 0.f;
	/** the list of 2026-11-14 (a scenery's ambush: "tall grass that hides predators"): it notices her no farther than this (cm) until
	 *  its ambush is sprung (-1: its noticing as every monster's) */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "RandomDungeon") float NoticeCap = -1.f;
	float WildLeash = 6000.f;
	/** Brokenspire: the guard of the Mistward Hall it is (the game remembers which she killed) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") int32 GuardIndex = -1;
	/** locked in a prison cell: it waits there, unseen by the fight, until the cell is opened */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") bool bCaged = false;
	/** out of its cell: to Doorway (inside, in front of the door's gap), out to Exit (in front of the cell), then at her */
	void Release(const FVector& Doorway = FVector::ZeroVector, const FVector& Exit = FVector::ZeroVector);
	FVector CellDoorway = FVector::ZeroVector;
	FVector CellExit = FVector::ZeroVector;
	float ReleasedUntil = -1.f;
	/** the lowest point of its body as it is drawn now (its skinned vertices), against the bottom of its capsule (cm):
	 *  under 0 it is in the floor, over 0 it floats */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") float GetDrawnBottom(float Percentile = 0.01f, bool bBodyOnly = true) const;

	// ---- mistward5 (the list of 2026-10-31b; RDMistward5.cpp): a shot from afar
	/** its kind shoots (the generator's bMonsterRanged on) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") bool CanShoot() const { return bShoots; }
	/** shots it let fly, and its shot's damage now (its blow's times its kind's share, a curse taken off) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon") int32 ShotsFired = 0;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") float GetShotDamage() const;
	/** seconds between two shots, and before the next */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") float GetShotWait() const { return RangedWait; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") float GetShotWaitLeft() const { return RangedWaitLeft; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") bool IsShooting() const { return AttackTime >= 0.f && bRangedSwing; }

	// ---- mistward_castle's final boss (RDAurorim.cpp): levitating, a beam of light from above, wind round its fists
	/** the mesh's height over where it would stand (cm, its bob in), its beams called down, its fists' effects made, and the
	 *  effects round its fists now (tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") float GetHoverNow() const { return HoverNow; }
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon") int32 BeamsCast = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon") int32 FistFxMade = 0;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") TArray<FString> GetFistFxLines() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") bool CanCallBeam() const { return bSkyBeam; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") float GetBeamWaitLeft() const { return BeamWaitLeft; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") bool IsCallingBeam() const { return AttackTime >= 0.f && bBeamSwing; }
	/** the final boss of its castle (the generator's FinalBossKind, set by it) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon") bool bFinalBoss = false;
	/** made the final boss: its lance's and light's waits times WaitScale (the generator's FinalBossWaitScale) */
	void MakeFinalBoss(float WaitScale);
	/** his tactics (the generator's FinalBossHold...): seconds he held back circling her while his band fought, seconds he
	 *  stepped round her between his blows (tests, the showcase's done file) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon") float HoldSeconds = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon") float CircleSeconds = 0.f;
	/** what its fight did this tick (swing, reach, circle, beam, shoot, hold, chase, door, nopath, unseen, lost, home, stun, none):
	 *  tests read it when a monster stands still */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon") FName CombatBranch;
	/** the final boss's poise: blows that would have made him flinch and did not (the generator's FinalBossPoise) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon") int32 FlinchesShrugged = 0;
	float LastFlinchTime = -100.f;

	// ---- wounds
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") int32 GetNumWounds() const { return Wounds.Num(); }
	/** where a wound is now (world), and its size (cm) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") FVector GetWoundLocation(int32 Index) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") float GetWoundRadius(int32 Index) const { return Wounds.IsValidIndex(Index) ? Wounds[Index].Radius : 0.f; }
	/** true when the wound sits on a vertex of the mesh (false: only on its nearest bone) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") bool IsWoundOnSkin(int32 Index) const { return Wounds.IsValidIndex(Index) && Wounds[Index].Vertex >= 0; }
	/** this monster's own wound material (none until it is hit) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") UMaterialInstanceDynamic* GetWoundMaterial() const { return WoundMID; }
	/** the list of 2026-12-07, PR 3 (RDList25c.cpp): its own ticks counted (the significance manager's probe reads how often it ran) */
	int32 SigTicks25 = 0;
	/** the list of 2026-12-28, PR 8: what its last thought asked its movement for, kept by itself: in a frame it does not think the generator gives it again (Repeat34). The engine's "last
	 *  input" was zero whenever its movement had come before the generator that frame: far monsters braked to a stand between two thoughts and crept at 4 cm/s, or walked, by the order */
	virtual void AddMovementInput(FVector WorldDirection, float ScaleValue = 1.f, bool bForce = false) override;
	void Repeat34();
	FVector Given34 = FVector::ZeroVector;
	int32 GivenAt34 = -1;
	bool bNan34 = false;
	TWeakObjectPtr<AActor> RepeatAfter34;

protected:
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY(Transient) TObjectPtr<UAnimationAsset> IdleAnim;
	UPROPERTY(Transient) TObjectPtr<UAnimationAsset> WalkAnim;
	UPROPERTY(Transient) TArray<TObjectPtr<UAnimationAsset>> AttackAnims;
	UPROPERTY(Transient) TObjectPtr<UAnimationAsset> GetHitAnim;
	UPROPERTY(Transient) TObjectPtr<UAnimationAsset> DeathAnim;
	float WalkSpeed = 140.f, ClipSpeed = 140.f;
	FRandomStream R;
	TArray<FVector> Path;      // world points (tile centres)
	FVector Goal = FVector::ZeroVector;
	float WaitTime = 1.f;
	float StuckTime = 0.f;
	FVector LastPos = FVector::ZeroVector;
	bool bWalkingAnim = false;
	// fighting
	bool bCombat = false, bDead = false, bAggro = false, bHitDone = false;
	float Health = 1.f, MaxHealth = 1.f, Damage = 0.f, Reach = 110.f, AttackInterval = 1.6f;
	float AttackTime = -1.f, AttackLen = 0.f, AttackHit = 0.f, AttackCooldown = 0.f, Stun = 0.f, DeadTime = 0.f, ChaseTimer = 0.f;
	TArray<float> HitTimes;
	// level 5: corpses, allies, the spells' hold
	bool bCorpse = false, bFrozen = false, bAlly = false, bChampion = false;
	float AllySeconds = 0.f, AllyLeft = 0.f, SpeedScale = 1.f, MaxChaseScale = 1.f;
	float SlowShare = 0.f, SlowUntil = -100.f, CurseShare = 0.f, CurseUntil = -100.f, BurnAcc = 0.f, BurnTick = 0.f, FreezeAt = 0.f;
	float BlindShare = 0.f, BlindUntil = -100.f;
	bool bStunHeld = false;
	int32 Swings = 0;
	// mistward5: its shot (FRDMonsterDef's Ranged*)
	bool bShoots = false, bRangedSwing = false;
	float RangedRange = 800.f, RangedMin = 300.f, RangedShare = 0.5f, RangedWait = 4.f, RangedWaitLeft = 0.f, RangedSpeed = 1500.f, RangedRelease = 0.5f, RangedFxScale = 1.f;
	UPROPERTY(Transient) TObjectPtr<UAnimationAsset> RangedClip;
	UPROPERTY(Transient) TObjectPtr<UFXSystemAsset> RangedFx;
	UPROPERTY(Transient) TObjectPtr<UFXSystemAsset> RangedMuzzleFx;
	UPROPERTY(Transient) TObjectPtr<UFXSystemAsset> RangedHitFx;
	FString RangedTheme;
	FVector ShotAim = FVector::ZeroVector;
	void SetupRanged(const FRDMonsterDef& Def);
	/** where its shot leaves it (in front of its chest) */
	FVector ShotMuzzle() const;
	/** a shot begun at its foe (P), out of reach of its blows and in its range with a sight line: true when it stands to shoot */
	bool TryShoot(AActor* P, const FVector& D, float Dist, float Dz, float Gap, float Dt);
	void ReleaseShot(AActor* P);
	// the list of 2026-11-22's phase 25: a medic heals its side (FRDMonsterDef's Heal*; RDFortress25.cpp)
	bool bHeals = false, bHealSwing = false;
	float HealRange = 1000.f, HealShare = 0.3f, HealBelow = 0.15f, HealWait = 6.f, HealWaitLeft = 0.f, HealRelease = 0.5f, HealFxScale = 1.f;
	TObjectPtr<UAnimationAsset> HealClip = nullptr;
	TObjectPtr<UFXSystemAsset> HealFx = nullptr;
	TWeakObjectPtr<ARDMonster> HealTarget;
	void SetupHeal(const FRDMonsterDef& Def);
	/** a heal begun on the most hurt of its side near it: true when it stands to heal */
	bool TryHeal(float Dt);
	void ReleaseHeal();
	int32 HealsGiven = 0;
	float HealedTotal = 0.f;
	// the final boss (FRDMonsterDef's Hover*, RangedMesh*, Beam*, Fist*)
	float HoverHeight = 0.f, HoverBob = 0.f, HoverPeriod = 1.6f, HoverNow = 0.f, HoverTime = 0.f, BaseMeshZ = 0.f, DeathDrop = 0.f;
	UPROPERTY(Transient) TObjectPtr<UStaticMesh> RangedMesh;
	float RangedMeshScale = 1.f; FRotator RangedMeshRot = FRotator::ZeroRotator;
	bool bSkyBeam = false, bBeamSwing = false;
	float BeamMin = 400.f, BeamMax = 1400.f, BeamShare = 0.9f, BeamRadius = 220.f, BeamDelay = 0.9f, BeamWait = 6.f, BeamWaitLeft = 0.f, BeamRelease = 0.6f;
	float BeamFxScale = 1.f, BeamMarkScale = 1.f;
	bool bBeamFxUser = false, bBeamMarkUser = false, bBeamHitUser = false;
	TArray<bool> FistFxUser;
	UPROPERTY(Transient) TObjectPtr<UAnimationAsset> BeamClip;
	UPROPERTY(Transient) TObjectPtr<UFXSystemAsset> BeamFx;
	UPROPERTY(Transient) TObjectPtr<UFXSystemAsset> BeamMarkFx;
	UPROPERTY(Transient) TObjectPtr<UFXSystemAsset> BeamHitFx;
	UPROPERTY(Transient) TArray<TObjectPtr<UFXSystemAsset>> FistFx;
	TArray<float> FistFxScale; TArray<FName> FistBones;
	TArray<TWeakObjectPtr<UFXSystemComponent>> FistFxLive;
	void SetupBoss(const FRDMonsterDef& Def);
	/** the mesh raised over its capsule and bobbing (down on the floor once dead) */
	void TickHover(float Dt);
	/** its first second: a capsule bottom found under the floor below it is lifted onto it (the TODO sweep, 868 stuck13: the sewers'
	 *  Tide Captain and Abyssal Shellclaw, their capsules the table's tallest, came to rest 40 and 29 cm into the floor as if the
	 *  default capsule had landed, and chased her without moving a step). Why they landed so was not found: this guard puts them on
	 *  the floor, it is not the cause's fix (PR #62's review) */
	float FeetCheckLeft = 1.f;
	void KeepFeetOnFloor();
	/** a beam begun at its foe (P), in its range: true when it stands to call it down */
	bool TrySkyBeam(AActor* P, const FVector& D, float Dist, float Dz, float Gap, float Dt);
	void ReleaseBeam(AActor* P);
	void StartFistFx();
	void EndFistFx();
	/** the final boss holding back from its foe (P) while its band fights: circling at the generator's FinalBossHold, out of
	 *  its reach; true when it did (false: the chase brings it in) */
	bool TickFinalHold(AActor* P, const FVector& D, float Dist, float Dz, float Dt);
	/** a step round its foe between its blows (in reach) */
	void CircleStep(const FVector& D, float Gap, float Dt);
	/** the way round that is clear of walls and furniture (Dir's side flipped when not); false: neither is */
	bool CircleClear(FVector& Dir, const FVector& Fw, float In);
	/** the way round (1, -1), when it turns next, and this tick it steps sideways (its turn then not to where it moves) */
	float CircleSign = 1.f, CircleFlip = 0.f;
	bool bCircling = false;
	// (the list of 2026-12-31: a poison's or a trap's fire's own, by where it comes from (Src35), refreshed or stacked (AddVenom35))
	struct FBurn { float PerSecond = 0.f; float Left = 0.f; float Drain = 0.f; FName Src35 = NAME_None; ERDDamageType Type35 = ERDDamageType::None; };
	float VenomAcc35 = 0.f, FireAcc35 = 0.f;
	TArray<FBurn> Burns;
	TWeakObjectPtr<AActor> CurrentFoe;
	void TickStatus(float Dt);
	float SpeedMul() const { return 1.f - GetSlowShare(); }
	/** the one to fight: hers (her, or an ally of hers nearer), or for an ally of hers the nearest monster near her */
	AActor* PickFoe(class URDCombatComponent* Pc, bool& bFoePlayer) const;
	/** an ally with nobody to fight keeps near her */
	bool FollowPlayer(float Dt, class URDCombatComponent* Pc);
	void Freeze();
	void PickTrip();
	void SetWalkingAnim(bool bWalk);
	void SetPathFromTiles(const TArray<FIntPoint>& Tiles);
	/** a closed door between here and the next waypoint: pushes it open; true while it has to wait */
	bool WaitForDoor(const FVector& L, const FVector& Dir2);
	FIntPoint WalkableTileAt(const FVector& L) const;
	/** true when the fight took this frame (the wandering is skipped) */
	bool TickCombat(float Dt);
	void Face(const FVector& Dir, float Dt);
	void Die();
	// wounds
	struct FWound { FVector3f Ref = FVector3f::ZeroVector; float Radius = 10.f; int32 Vertex = -1; FName Bone; };
	static constexpr int32 MaxWounds = 10;
	TArray<FWound> Wounds;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> WoundMID;
	/** a wound where the weapon (Strike, world) met it, on the side of From; Share = the blow's part of its hit points. Returns where it is. */
	FVector AddWound(const FVector& Strike, const FVector& From, float Share);
	void PushWounds();
	// sound
	FName SndStep, SndHurt, SndRoar, SndAttack, SndDeath, SndIdle;
	FRandomStream SR;        // (sound and blood only: never the play)
	float StepLength = 80.f, StepDist = 0.f, VoiceTimer = 4.f, RoarTime = -100.f, DripTimer = 0.f;
	FVector StepPos = FVector::ZeroVector;
	bool bBodyDown = false;
	void TickSounds(float Dt);
	void Roar();
};
