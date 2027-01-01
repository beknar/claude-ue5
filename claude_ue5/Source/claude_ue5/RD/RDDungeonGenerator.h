// random_dungeon_level: procedural dungeon. The world is a grid of 252 m sections (84 x 84 tiles of 3 m, the dungeon kits'
// module); each section holds 7 x 7 blocks, one room (or a hallway junction) per block, joined by 3 m hallways along the
// block centre lines (a random spanning tree plus loops: every room is reachable). Hallways leave each section edge at
// fixed rows (block rows 1, 3, 5), so neighbouring sections always join up. The start section (centred on the origin, the
// great hall in its middle) is built in the editor with a fixed seed and saved with the level; in play, when the player
// comes near the edge of the generated dungeon heading outward, the next section is generated (fresh seed each session,
// never saved) with the same reveal effect as random_level (post-process scan wave + border curtain). Doors and containers
// open with F, M shows the full map (the HUD draws a minimap of generated / discovered rooms), monsters wander between rooms.
// random_dungeoncombat_level is the same dungeon with bCombat on: the player gets a URDCombatComponent (hit points, the
// melee weapons of Weapons), the monsters fight. A monster's hit points and damage are the player's hit points and her
// average damage a blow, times the tier of its section (StartMonster* in the start section, RuntimeMonster* in every
// section generated in play) and its kind's factors. bStylizedMap draws the maps as a miniature of the dungeon.
// Blood (URDBloodComponent, made here in play), the monsters' wounds (WoundMaterial) and sound are data on the
// generator too: Sounds maps an occasion to its sound files; everything but the player's own flat sounds is played
// where it happens and fades with its distance to her (the listener's attenuation point is the pawn, not the camera
// behind her); the fires nearest to her get the looping voices (UpdateFireLoops).
// Music and atmosphere (TickMusic) are four flat stereo layers: while she wanders, a track of "Music.Explore" over
// "Atmos.Explore"; when a fight is on (a monster near her is after her, or blows fell a moment ago) they fade out and
// a track of "Music.Combat" comes in from its start over "Atmos.Combat"; CombatMusicHold seconds after the fight the
// wandering pair comes back where it left off. Each fight takes the next battle track.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RDTypes.h"
#include "RDFace.h"
#include "RDWild.h"
#include "RDList22.h"
#include "RDList25b.h"
#include "RDClutter26.h"
#include "RDCity31.h"
#include "RDWalkers31.h"
#include "RDList34b.h"
#include "RDList34g.h"
#include "UObject/ObjectKey.h"
#include "RDDungeonGenerator.generated.h"

class ARDSection;
class ARDMonster;
struct FCollisionQueryParams;
class URDCombatComponent;
class URDBloodComponent;
class UFXSystemComponent;
class UStaticMesh;
class USoundAttenuation;
class UAudioComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UPostProcessComponent;
class UNiagaraSystem;
class UHierarchicalInstancedStaticMeshComponent;
class USkeletalMeshComponent;
class UMaterial;

UCLASS()
class CLAUDE_UE5_API ARDDungeonGenerator : public AActor
{
	GENERATED_BODY()
	friend class URDRunSim;          // (the list of 2026-12-28, PR 9: the pilot of a run with nothing drawn, RDRunSim.cpp)

public:
	ARDDungeonGenerator();

	// ---- layout
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RandomDungeon|Layout") float TileSize = 300.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RandomDungeon|Layout") int32 SectionTiles = 84;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RandomDungeon|Layout") int32 BlockTiles = 12;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RandomDungeon|Layout") float RoomHeight = 600.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RandomDungeon|Layout") float CorridorHeight = 400.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RandomDungeon|Layout") int32 StartSeed = 20261011;
	/** generate the next section once the player is this close to the edge of the generated dungeon (moving toward it) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RandomDungeon|Layout") float TriggerDistance = 4500.f;
	/** any missing section closer than this is generated whatever her direction */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RandomDungeon|Layout") float SafetyDistance = 1800.f;
	/** runtime sections farther than this many sections are removed (0 = keep all); the map remembers them */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RandomDungeon|Layout") int32 UnloadSectionDistance = 2;
	/** session seed for runtime sections (0 = random each play) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RandomDungeon|Layout") int32 FixedSessionSeed = 0;
	/** runtime sections are furnished over several frames: time budget per frame */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RandomDungeon|Layout") float FrameBudgetMs = 6.f;
	/** share of rooms with a wandering monster */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RandomDungeon|Layout") float MonsterCoverage = 0.4f;
	/** generation follows this actor instead of the player pawn when set */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Layout") TObjectPtr<AActor> TrackedActor;
	/** cinematics: doors open by themselves for the tracked actor within this distance (0 = off; the player uses F) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Layout") float TrackedAutoDoorDistance = 0.f;
	/** a safety net: the player that drops this far below the floor (through a gap in the dungeon) is put back where she
	 *  last stood on the ground (0 = off) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Layout") float FallResetDepth = 400.f;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Layout") int32 FallResets = 0;
	/** monsters block pawns (off for cinematics: a monster never stalls the scripted walk) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Layout") bool bMonstersBlockPawns = true;

	// ---- fighting (random_dungeoncombat_level)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") bool bCombat = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") float PlayerMaxHealth = 100.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") TArray<FRDWeaponDef> Weapons;
	/** the average monster of the start section against the player: hit points (x hers) and damage (x her average blow) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") float StartMonsterHealth = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") float StartMonsterDamage = 0.45f;
	/** the same for the sections generated in play: on a par with her */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") float RuntimeMonsterHealth = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") float RuntimeMonsterDamage = 1.f;
	/** a monster notices her within this distance (cm) when there is a way to her, and gives up beyond the other */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") float AggroDistance = 1000.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") float LoseDistance = 2200.f;
	/** a chasing monster moves at its walking speed times this, at most MaxChaseSpeed (she runs at 377 cm/s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") float ChaseSpeedScale = 1.6f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") float MaxChaseSpeed = 290.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") float CorpseSeconds = 8.f;
	/** random_dungeonmagic_level5: the dead stay where they fell (no sinking away; a section generated again lays its
	 *  corpses where they lay) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") bool bKeepCorpses = false;
	/** random_dungeonmagic_level5: per tier of rooms (index 0: tier 1), what the average monster's hit points and damage are
	 *  against MonsterReferenceHealth / Blow, its speed and the time between its attacks against its kind's own, and how
	 *  strong its ability is (empty: the start / runtime factors) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") TArray<float> TierHealth;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") TArray<float> TierDamage;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") TArray<float> TierSpeed;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") TArray<float> TierAttackInterval;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") TArray<float> TierAbility;
	/** a tier's value of one of those lists (Def when the list has none) */
	static float TierValue(const TArray<float>& List, int32 Tier, float Def) { return List.Num() > 0 ? List[FMath::Clamp(Tier - 1, 0, List.Num() - 1)] : Def; }
	/** the monster kinds a section spawns: those of its tier (with MaxTier and kinds that have tiers), else all */
	void MonsterKindsFor(FIntPoint Section, TArray<int32>& Out) const;
	/** her hit points come back at RegenPerSecond once she has not been hurt for RegenDelay seconds */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") float RegenDelay = 6.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") float RegenPerSecond = 4.f;
	/** at 0 hit points she lies this long, then stands in the middle of the start section again */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") float RespawnSeconds = 3.5f;
	/** the maps as a miniature of the dungeon (floors by room, walls, doors, chests, torches) instead of plain rectangles */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") bool bStylizedMap = false;
	/** the maps as tactical maps (ARDHUD): the minimap is dark monochrome terrain with feathered edges under bright
	 *  markers (monsters red, the strongest orange, unopened chests and trunks gold stars, hallway exits into sections not yet generated cyan diamonds); the big map is a see-through
	 *  wireframe of the walls, doorways and passages centred on her, over the game, which goes on under it */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") bool bTacticalMaps = false;
	/** the HUD's status panel: her name over it, the keys under it */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") FString PlayerTitle = TEXT("JRPG-FEM5");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") FString ControlsHint = TEXT("left mouse  attack      1  2  3  weapon");
	/** the magic levels' controls (URDCombatComponent): gamepad RB the weapon in her hand, LB the spell, LT (R) walk / run,
	 *  X opens (as F does), Back (View) opens and closes the big map (as M does); the HUD shows ControlsKeys or ControlsPad, whichever device is in use, in the upper left */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") bool bCasterControls = false;
	/** the HUD's controls panel, a line each: "key|what it does" (keyboard and mouse; gamepad) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") TArray<FString> ControlsKeys;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") TArray<FString> ControlsPad;
	/** random_dungeonmagic_level3 (with bCasterControls): she switches between her weapons (1 / 2, the mouse wheel, the
	 *  gamepad's Y) and the left mouse button (RB) uses the one in her hands, spell or not; B (the gamepad's B) rolls */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") bool bRogueControls = false;
	/** the roll: her clip (in place: the roll moves her) toward the way she is moving, or RollBackClip backward when she
	 *  stands; how far it takes her (cm), the pause after one before the next (s), and the part of it (shares of its
	 *  length) in which blows miss her */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") TObjectPtr<UAnimSequenceBase> RollClip = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") TObjectPtr<UAnimSequenceBase> RollBackClip = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") float RollDistance = 420.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") float RollCooldown = 0.25f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") FVector2D RollDodge = FVector2D(0.05f, 0.75f);
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Combat") int32 MonstersKilled = 0;
	/** a monster's hit points and damage scale with these instead of her hit points and her average blow (0: hers). With
	 *  heroes to choose (random_dungeonmagic_level4) the monsters stay the same whoever she is, so the Warrior's hit
	 *  points and blows and the Mage's frailty count. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") float MonsterReferenceHealth = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Combat") float MonsterReferenceBlow = 0.f;

	// ---- random_dungeonmagic_level4: the characters to choose from (the menu level, ARDHeroSelect, opens the level with
	// ?Hero=<Name>; ARDHeroGameMode spawns her pawn). When play begins the chosen one's weapons, hit points, mana, bonuses,
	// controls and roll become the generator's own (Weapons, PlayerMaxHealth, ...): the rest of the game reads those.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heroes") TArray<FRDHeroDef> Heroes;
	/** the one played when the level is opened without ?Hero= and without its menu (MenuLevel, rd.HeroMenu 0) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heroes") FName DefaultHero;
	/** the menu that chooses the hero: the level played without ?Hero= (Play in the editor) opens it first, and it opens the
	 *  level again with ?Hero=<her name>. Empty: no menu. The console variable rd.HeroMenu 0 skips it (the scripted tests and
	 *  the reel's renders play the DefaultHero or switch heroes themselves). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heroes") FString MenuLevel;
	/** play began without a hero and the menu is being opened: the dungeon does not start */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Heroes") bool bOpeningMenu = false;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Heroes") FName CurrentHero;
	/** hers (ApplyHero): mana, mana a second, the share more a melee blow / a ranged bolt does */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heroes") float PlayerMaxMana = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heroes") float ManaPerSecond = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heroes") float MeleeBonus = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heroes") float RangedBonus = 0.f;
	const FRDHeroDef* FindHero(FName Name) const;
	// ---- the Martial Artist (the user's of 2026-10-28; RD/RDMartial.cpp)
	/** hers (ApplyHero): the dash's clip; how far it carries her (at most: it stops short of the monster ahead), the way
	 *  ahead a monster is looked for to dash at, the pause after one */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Martial") TObjectPtr<UAnimSequenceBase> DashClip = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Martial") float DashDistance = 500.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Martial") float DashSeek = 900.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Martial") float DashCooldown = 0.8f;
	/** martial_arts: every locked weapon of her hero (her chi attacks) is hers from the start */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Martial") bool bUnlockAll = false;
	/** martial_arts (the user's of 2026-10-28, to try her moves): no mana is ever taken (her pool stays full) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Martial") bool bInfiniteMana = false;
	/** martial_arts: a chi attack with no monster within its range is made all the same (its bolt flies straight ahead and
	 *  bursts at the end of its range); off, it is refused and costs nothing */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Martial") bool bChiWithoutTarget = false;
	/** the list of 2026-11-11: her chi attacks are hers to make with no monster near, at no mana (on every map; the castle
	 *  refused them until then): one with a monster within its range takes its mana as before */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Martial") bool bChiFreeWithoutTarget = true;
	/** tests: chi attacks made with no monster in range (no mana taken) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Martial") int32 ChiFreeMade = 0;
	// ---- the list of 2026-11-11 (RDList11.cpp): the town's guards fight a monster that comes into the town
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List11") bool bTownGuardsFight = true;
	/** their blows (918 guards: the Dwarf pack's warrior attacks on the NPC packs' Manny skeleton) and each one's hit time (s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List11") TArray<TObjectPtr<UAnimSequenceBase>> TownGuardStrikes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List11") TArray<float> TownGuardHitTimes;
	/** how far a guard sees a monster in its town (cm), how far from its post it follows one, how fast it runs, how fast its
	 *  blows play, its blow as a share of the monster's whole health (so a few guards bring down a monster of any tier), its
	 *  health as so many of the monster's blows, and how long a beaten guard rests at its post */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List11") float TownGuardSight = 2500.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List11") float TownGuardLeash = 6000.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List11") float TownGuardRunSpeed = 380.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List11") float TownGuardStrikeRate = 1.4f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List11") float TownGuardBlowShare = 0.12f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List11") float TownGuardBlowsToBeat = 14.f;
	/** a guard that sees another fighting this near joins it (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List11") float TownGuardCall = 4000.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List11") float TownGuardRest = 20.f;
	/** the guards fighting now (the monsters may take one of them for their foe) */
	TArray<TWeakObjectPtr<class ARDTownsfolk>> FightingGuards;
	/** what the HUD shows for her weapon Index (its Label or its Name: FRDWeaponDef::Shown, which the HUD draws) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List11") FString GetWeaponShown(int32 Index) const { return Weapons.IsValidIndex(Index) ? Weapons[Index].Shown() : FString(); }
	/** tests: the guards fighting now, and every guard's "<title>|<role>|<fighting 0/1>|<fights>|<strikes>|<hits>|<damage>|<blows
	 *  taken>|<health>|<sword drawn 0/1>|<x>|<y>|<z>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List11") int32 CountFightingGuards() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List11") TArray<FString> GetGuardLines() const;
	/** tests: a monster of the wilds' kinds put at a place (in a town too), hunting her as an ambush's does; -> it */
	/** (the third phase's test: bHunt false spawns it not hunting, to see whether it notices her by itself) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List11") class ARDMonster* SpawnTestAmbusher(FVector At, int32 Tier = 1, bool bHunt = true);
	// ---- the list of 2026-11-11's third phase (RDList11c.cpp): the Warlock's curses
	/** Mark of the Hunted's one monster (the HUD marks it through walls) */
	TWeakObjectPtr<class ARDMonster> HuntedMark;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List11") class ARDMonster* GetHuntedMark() const;
	/** tests: a hit on a monster from her of a kind ("weapon", a spell's element, or none: a burn's tick), as the game lands it;
	 *  what it took */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List11") float TestHit11(class ARDMonster* M, float Amount, FName Element);
	/** the element of the spell whose hurt is being dealt now (none: a weapon's blow, a slash, a burn); Brittle Bones and
	 *  Elemental Ruin read it */
	FName HitElement = NAME_None;
	// ---- the list of 2026-12-17, PR 14 (RDList29m.cpp, RDDamage29.h): damage types
	/** the type of the hit being dealt now, set by the place that makes it (FRDHitTypeScope29); None: resolved by HitTypeOn29 */
	ERDDamageType HitType29 = ERDDamageType::None;
	/** the type of the hit a receiver has just taken, for the damage number added after it (AddHitText reads it in the same frame) */
	ERDDamageType ShownType29 = ERDDamageType::None;
	uint64 ShownFrame29 = 0;
	/** the type of a hit from From now: rd.Types29 0 None; HitType29 when set; her weapon's for a blow of hers (HitElement "weapon");
	 *  a monster's blow's (no element); else its element's (fire Fire, frost Cold, shock Lightning, shadow Shadow) */
	ERDDamageType HitTypeOn29(const AActor* From) const;
	/** a receiver took a hit of type T: kept for the damage number, and the log line "RDTYPE29 <who> <type> <amount>" (rd.Types29Log) */
	void NoteHitType29(const FString& Who, ERDDamageType T, float Amount);
	/** her weapon Index's type as the HUD shows it: its spell's when it is a spell of the table, else its own */
	ERDDamageType WeaponType29(int32 Index) const;
	/** tests: a hit on a monster from her of a type (as a spell's hurt: no weapon, no element); what it took */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") float TestHit29(class ARDMonster* M, float Amount, ERDDamageType Type);
	/** tests: a hit on her from From (a monster: its blow's type when Type is None) of a type; what she took */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") float TestHurtHer29(float Amount, AActor* From, ERDDamageType Type);
	/** tests: a monster's shot (its ShotType) fired at her from where it stands; false when it has none */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") bool TestShotAtHer29(class ARDMonster* M, float Damage);
	/** tests: what the data leaves untyped: "weapon|<name>", "hero|<hero>|<weapon>", "item|<item>|<weapon>", "spell|<name>",
	 *  "art|<name>", "monster|<kind>|blow", "monster|<kind>|shot", "monster|<kind>|beam" (a weapon or spell that hurts nothing is passed by) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") TArray<FString> GetTypes29Missing() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") static FString DamageTypeName29(ERDDamageType Type);
	// ---- the list of 2026-12-17, PR 15 (RDList29n.cpp): resistances on armour and monsters (979 resist)
	/** the armour kinds' resistances to slash, pierce and blunt at tiers 1 and 30 (SourceArt/list29/armour_resist29.json) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TArray<FRDArmourResist29> ArmourResist29;
	/** each armour item's kind (its name -> an ArmourResist29 kind); an item not here: its name less a quality's word, then its ArmourType */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TMap<FName, FName> ArmourKinds29;
	/** the cap on a type's resistances summed (her and a monster), the caps on the vulnerabilities summed (a monster's, hers), and a
	 *  monster's magic curve (Lo at the game's tier 1 to Hi at 30; the second magic from tier HighFrom) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float Resist29Cap = 0.75f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float Resist29WeakCap = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float Resist29HerWeakCap = 0.75f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float Resist29TierLo = 0.1f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float Resist29TierHi = 0.75f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") int32 Resist29HighFrom = 25;
	/** a contract's beast's weakness's type by the beast's name (979 resist from its words); a beast not here: its words' keywords */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TMap<FString, ERDDamageType> ContractWeakTypes29;
	/** tests: her armour taken as this kind at this game tier instead of the worn set's (None: the worn set's) */
	FName TestArmourKind29 = NAME_None;
	int32 TestArmourTier29 = 1;
	/** the table's summary logged once (RDRESIST29 table) */
	mutable bool bResistLogged29 = false;
	/** an armour kind's resistances (slash, pierce, blunt) at a game tier, uncapped (none: zero) */
	FVector ArmourResistAt29(FName InKind, int32 InGameTier) const;
	/** an armour item's kind and game tier (its Tiers' lowest; none: 1); bMapped false when the kind came from a fallback */
	FName ArmourKindOf29(FName InItem, bool* bMapped = nullptr) const;
	int32 ArmourTierOf29(FName InItem) const;
	/** a monster kind's resistance entry's share at a game tier */
	float ResistShareOf29(const FRDResist29& InR, int32 InGameTier) const;
	/** a contract's beast's weakness type: ContractWeakTypes29 by its name, else its words' keywords (None: none found) */
	ERDDamageType ContractWeakType29(const FString& InName, const FString& InWords) const;
	/** the inventory's words for an armour item's resistances ("" with rd.Resist29 0 or none) */
	FString ArmourResistWords29(FName InItem) const;
	void LogResistTable29() const;
	/** tests: an armour kind's (slash, pierce, blunt) at a game tier, uncapped */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FVector GetArmourResist29(FName InKind, int32 InGameTier) const;
	/** tests: an armour item's line "item|kind|tier|slash|pierce|blunt|mapped" (its kind's at its tier) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FString GetArmourResistLine29(FName InItem) const;
	/** tests: her armour taken as InKind at InGameTier (None: the worn set's again) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") void SetTestArmour29(FName InKind, int32 InGameTier);
	/** tests: her resistance to a type now, as one less the multiplier (a vulnerability negative) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") float GetHerResist29(ERDDamageType InType) const;
	/** tests: "type|armour|pos|neg|mult|flat|armour item|kind|tier" for her now */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FString GetHerResistLine29(ERDDamageType InType) const;
	/** tests: a resistance (InShare > 0) or a vulnerability (< 0) on her for Seconds (<= 0: until cleared), source "test"; and all cleared */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") void TestAddResist29(ERDDamageType InType, float InShare, float Seconds);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") void TestClearResist29();
	/** tests: a monster's resistance to a type now, as one less the multiplier (a weakness negative) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") float GetMonsterResist29(class ARDMonster* Mon, ERDDamageType InType) const;
	/** tests: "tier|marks|<Type>:<pos>:<neg>,..." of a monster (its game tier, its name line's marks, its entries' sums at that tier) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FString GetMonsterResistLine29(class ARDMonster* Mon) const;
	/** tests: the tables at a game tier, uncapped: "armour|<kind>|<slash>|<pierce>|<blunt>", "item|<name>|<kind>|<tier>|<mapped>" for every
	 *  armour item, "monster|<kind>|<Type>|<pos>|<neg>" for every kind's type with an entry */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") TArray<FString> GetResist29Table(int32 InGameTier) const;
	/** tests: the contracts' beasts' weaknesses "name|kind|words|type" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") TArray<FString> GetContractWeak29() const;
	/** tests: a monster made a contract's beast whose weakness she knows: InShare more from her blows of InType (None: of every type) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") void TestContractWeak29(class ARDMonster* Mon, float InShare, ERDDamageType InType);
	// ---- the list of 2026-12-17, PR 16 (RDList29z.cpp): the damage numbers on the cards (rd.Cards29)
	/** what an item's line in the inventory adds for its damage: a found weapon's blow and type by her hero's fit, a scroll's spell's type
	 *  ("": another kind, nothing that hurts, or rd.Cards29 0) */
	FString CardWords29(const FRDItemDef& It) const;
	/** tests: CardWords29 of an item by its name */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FString GetCardWords29(FName InItem) const;
	// ---- the list of 2026-12-17, PR 17 (RDList29w.cpp): the blunt weapons
	/** rd.Blunt29 on this generator's items: 1 the blunt weapons (FRDItemDef::bBlunt29) at their own weights, 0 at weight 0 in every
	 *  draw; at BeginPlay and whenever the switch changes. Blunt29Weights: each one's weight as the data gave it, to put back */
	void ApplyBlunt29();
	TMap<FName, float> Blunt29Weights;
	/** rd.Blunt29 (1 by default); CaveItemAllowed16 and the final reward leave a blunt weapon out at 0 */
	static bool Blunt29On();
	/** tests: N draws of a tier's loot by the containers' rule (LootListOf's InTier and weights): {the blunt items drawn, the draws, the
	 *  blunt items in the tier's pool at a weight over 0} */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") TArray<int32> TestDrawBlunt29(int32 Tier, int32 N, int32 Seed);
	// ---- the list of 2026-12-17, PR 22 (RDList29s.cpp): resistance potions (979 potions, SourceArt/list29/potions29.json)
	/** the three families' items, in order: one type (the Ward Draught), two (the Twin Ward), one raised and a vulnerability to its
	 *  opposite (the Volatile Ward); a potion's roll is in its name ("Ward Draught#fire+12"), FindItem takes the part before '#' */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TArray<FName> Potions29Families;
	/** each component's type by its name ("Fire"), "volatile" for the volatile ones */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TMap<FName, FString> Potions29Components;
	/** a volatile component's biomes by its name ("volcanoes;burned plain") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TMap<FName, FString> Potions29VolatileBiomes;
	/** the recipe items that teach the families (found only in the wilds' chests) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TArray<FName> Potions29Recipes;
	/** each biome's terrain types by its name ("Fire,Cold"); the types of no terrain, found anywhere ("Slash,Pierce,..."); each type's
	 *  opposite (a volatile ward's vulnerability) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TMap<FString, FString> Potions29Terrain;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") FString Potions29Anywhere;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TMap<FString, FString> Potions29Opposite;
	/** a share's range: Lo1..Hi1 at the game's tier 1, Lo30..Hi30 at tier 30, straight between; no share over Cap; a volatile ward's
	 *  resistances times VolatileRaise; how long one lasts (s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float Potions29Lo1 = 0.05f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float Potions29Hi1 = 0.15f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float Potions29Lo30 = 0.40f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float Potions29Hi30 = 0.75f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float Potions29Cap = 0.75f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float Potions29VolatileRaise = 1.25f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float Potions29Seconds = 300.f;
	/** a wild chest's chance of a find, the share of finds that are potions (else components), its chance of a family's recipe; a herb
	 *  spot's chance of a component; a component's chance of the biome's own type, of a volatile of the biome; the families' weights */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float Potions29BoxChance = 0.3f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float Potions29BoxPotion = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float Potions29RecipeChance = 0.08f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float Potions29HerbChance = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float Potions29BiomeBias = 0.6f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float Potions29VolatileBias = 0.15f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") FVector Potions29FamilyWeights = FVector(0.55, 0.3, 0.15);
	/** tests: the game tier a brew is made at (0: the land's where she stands, else the game's) */
	UPROPERTY(BlueprintReadWrite, Category = "RandomDungeon|List29") int32 TestBrewTier29 = 0;
	/** rd.Potions29 (1 by default; 0: none drawn, the families' recipes refused, the effects counting nothing) */
	static bool Potions29On();
	/** a potion's term: a resistance (Share > 0) or a vulnerability (< 0) to one type */
	struct FPotionTerm29 { ERDDamageType Type = ERDDamageType::None; float Share = 0.f; };
	/** a rolled potion's family's item (its name less "#..."; -1: not one); a family's index of a family's or a rolled potion's name */
	int32 FindPotionBase29(FName InItem) const;
	int32 PotionFamily29(FName InItem) const;
	/** a family, a rolled potion, a component or a family's recipe item: out of every draw of the dungeons and towns */
	bool IsPotionThing29(FName InItem) const;
	/** the same for an item of the table (no roll in its name: the families, components and recipe items by name alone; for the draws'
	 *  loops, which ask it of every item) */
	bool IsPotionDef29(FName InItem) const { return (Potions29Families.Num() > 0 || Potions29Components.Num() > 0) && (Potions29Families.Contains(InItem) || Potions29Components.Contains(InItem) || Potions29Recipes.Contains(InItem)); }
	/** a name's family and terms (false: no roll in it); a family and terms as a name */
	static bool ParsePotion29(FName InItem, FString& OutBase, TArray<FPotionTerm29>& OutTerms);
	static FString FormatPotion29(const FString& InBase, const TArray<FPotionTerm29>& InTerms);
	void PotionRange29(int32 InGameTier, float& OutLo, float& OutHi) const;
	TArray<ERDDamageType> PotionTerrain29(const FString& InBiome) const;
	TArray<ERDDamageType> PotionAnywhere29() const;
	ERDDamageType PotionOpposite29(ERDDamageType T) const;
	/** a type's component on this map (none: None) */
	FName PotionComponentOf29(ERDDamageType T) const;
	/** a family rolled at a game tier, its first type of InFirst (empty: any), a second (the Twin Ward's) of InOthers (empty: any) */
	FString RollPotion29(int32 InFamily, int32 InGameTier, const TArray<ERDDamageType>& InFirst, const TArray<ERDDamageType>& InOthers, FRandomStream& R) const;
	/** a find of a biome at a game tier: a potion (not for a herb spot) or a component */
	FName RollPotionFind29(const FString& InBiome, int32 InGameTier, bool bInHerb, FRandomStream& R) const;
	/** a wild chest's potions, components and recipes, on a stream of its own by its key; a herb spot's component by its id */
	void AddPotionFinds29(const FVector& At, int64 Key, TArray<FName>& Got) const;
	void AddPotionHerb29(const struct FRDWildPlace& P, TArray<FName>& Got) const;
	/** the game tier a brew is made at; what a recipe makes of the components taken (a family's roll; any other recipe its item) */
	int32 BrewTier29() const;
	FName BrewName29(const FRDRecipe& Rc, const TMap<FName, int32>& Take) const;
	/** a family's recipe refused with rd.Potions29 0 ("": allowed, or not a family) */
	FString PotionRefusal29(FName InItem) const;
	/** a name as the inventory shows it ("Twin Ward (Fire +20%, Cold +18%)"; any other name as it is), a rolled potion's words, the
	 *  effect chip's or line's words, its picture (its first type's bottle) and its other types (the HUD's badges) */
	FString ItemShown29(const FString& InItem) const;
	FString PotionWords29(FName InItem) const;
	static FString PotionEffectWords29(FName InItem, float Left, bool bChip);
	FName PotionIcon29(FName InItem) const;
	TArray<ERDDamageType> PotionBadges29(FName InItem) const;
	/** tests: a share's range at a game tier (lo, hi) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FVector2D GetPotionRange29(int32 InGameTier) const;
	/** tests: "base|<family>|<family index>" and "<Type>|<share>" for each term of a name */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") TArray<FString> GetPotionTerms29(FName InItem) const;
	/** tests: a family rolled at a game tier as a biome's find (InBiome empty: of every type) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") FString TestPotionRoll29(int32 InFamily, int32 InGameTier, const FString& InBiome, int32 Seed) const;
	/** tests: N finds as the wilds roll them (each on its own stream), of InBiome at InGameTier, or of the land at (InX, InY) m where
	 *  InBiome is empty or InGameTier 0: "biome|<name>|tier|<t>", then each find's name ("-": none) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") TArray<FString> TestPotionFinds29(const FString& InBiome, double InX, double InY, int32 InGameTier, int32 Seed, int32 N, bool bInHerb) const;
	/** tests: N rolls of the three families at tiers 1 to 30 from every type: "made|n", "types|n", "pairs|n", "vulns|n", "max|share",
	 *  "bad|n|<some>", "tier|<t>|<least>|<greatest>|<lo>|<hi>" (a Ward Draught's shares) for tiers 1, 10, 20, 30 */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") TArray<FString> TestPotionRolls29(int32 N, int32 Seed) const;
	/** tests: {container picks of a potion thing, picks, recipe draws of one, draws, the towns' stock's, the stalls', the potion things
	 *  CaveItemAllowed16 lets in, the standing sections' containers' potion things, their things} */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") TArray<int32> TestPotionDraws29(int32 N, int32 Seed) const;
	/** tests: a recipe known or forgotten; whether it was known */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") bool TestSetRecipeKnown29(FName InItem, bool bKnown);
	// ---- the list of 2026-12-17, PR 21a (RDList29r.cpp, 980 monsters, SourceArt/list29/wildfoes29.json): the wilds-only enemies
	/** the wilds' own kinds (rd.WildFoes29): each a Monsters def out of every tier draw, drawn here by biome, place, band and hour */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TArray<FRDWildFoe29> WildFoes29;
	/** the share of a wild draw that one of them takes where one fits, and of a giant's cell in one of their giants' biomes */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float WildFoes29Share = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float WildFoes29GiantShare = 0.5f;
	/** a wild draw's kind Kind, swapped for one of WildFoes29's that fits its place (P, else the point AtM's biome), tier, the hour and
	 *  the draw's kind (Ctx: "place", "roam", "ambush", "scenery"), on streams of its own by Salt; bNightFoe given: a night kind allowed at
	 *  any hour (a roamer's cached cell) and said */
	int32 WildFoeSwap29(int32 Kind, const FVector2D& AtM, int32 Tier, uint32 Salt, const struct FRDWildPlace* P, const TCHAR* Ctx, bool* bNightFoe = nullptr) const;
	/** WildFoes29's index a draw takes, or -1 */
	int32 WildFoePick29(const FString& Biome, int32 Tier, bool bNight, bool bAnyHour, const TArray<FString>& Tokens, uint32 Salt) const;
	/** a def named in WildFoes29; one of its giants laid at a point at a tier (its biome and band, rd.WildFoes29 on) */
	bool IsWildFoeGiant29(FName Def) const;
	bool WildGiantOk29(FName Def, const FVector2D& AtM, int32 Tier) const;
	/** the giants standing; whether rd.Giants29Max of them stand */
	int32 LiveGiants29() const;
	bool GiantCapped29() const;
	static bool WildFoes29On();
	static int32 Giants29Max();
	/** the roamers' and giants' caches emptied when rd.WildFoes29 changes (from TickGiants18) */
	void WildFoesTick29();
	int32 WildFoesSeen29 = -1;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") void ResetWildFoes29();
	/** tests: the table with its defs as the level holds them (RDList29r.cpp's line) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") TArray<FString> GetWildFoes29() const;
	/** tests: N draws in a biome at a tier and hour (below 0: the game's) with a draw's tokens (comma separated): the kinds' names */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") TArray<FString> TestDrawWildFoes29(const FString& Biome, int32 Tier, float Hour, const FString& Place, int32 N, int32 Seed) const;
	/** tests: one of the table's kinds laid at a point (a giant of the table as a test giant) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") class ARDMonster* SpawnWildFoe29(FName Def, float Xm, float Ym, int32 Tier);
	/** tests: the giants standing ("<id>|<def>|<title>|<x>|<y>|<z>|<test>"), their count; a group of N of a giant kind laid under the cap */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") int32 CountLiveGiants29() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") TArray<FString> GetLiveGiants29() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") int32 SpawnGiantGroup29(FName Def, float Xm, float Ym, int32 Tier, int32 N);
	// ---- the list of 2026-12-17, PR 21b (RDList29y.cpp, 980 behave, SourceArt/list29/behave29.json): behaviours of the wilds
	/** which kinds hunt in packs, lie hidden in ambush, keep their distance, charge or swoop (rd.WildBehave29) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TArray<FRDWildBehave29> WildBehave29;
	static bool WildBehave29On();
	/** a kind's row (nullptr: none) */
	const FRDWildBehave29* WildBehaveOf29(FName Def) const;
	/** the packs' members (each adds itself when it looks its kind up), and the one whose turn it is at her */
	TArray<TWeakObjectPtr<ARDMonster>> Packers29;
	TWeakObjectPtr<ARDMonster> PackAttacker29;
	float PackTurnUntil29 = 0.f;
	int32 PackTurnSwings29 = 0;
	/** when the one at her was picked (its turn's clock runs while it is at her, for at most three turns' time from this) */
	float PackTurnPicked29 = 0.f;
	/** the ring's anchor (degrees round her, -1: none yet): its slots stand at fixed bearings from it, the one at her in the slot nearest its own */
	float PackAnchor29 = -1.f;
	/** her knock-downs by a charge's blow (tests): how many, those passed by (her shield, the horse, the water), when, by whom, the throw */
	int32 Knocks29 = 0, KnockSkipped29 = 0;
	float KnockAt29 = -100.f;
	FString KnockBy29;
	FVector KnockVel29 = FVector::ZeroVector, KnockFrom29 = FVector::ZeroVector;
	/** a charge's blow landed on her: held and thrown off it */
	void Knock29(ARDMonster* By, URDCombatComponent* Pc);
	/** tests: the table ("def|kind|height|fly clip"); a monster's behaviour (ARDMonster::BehaveLine29); her knock-downs
	 *  ("count|seconds since the last|by|vx|vy|vz|held|passed by"); the counts and the pack's turn started again; an ambusher hidden now */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") TArray<FString> GetWildBehave29() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FString GetBehaveOf29(ARDMonster* Mon) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FString GetKnock29() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") void ResetBehave29();
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") bool BuryAmbusher29(ARDMonster* Mon);
	// ---- the list of 2026-12-17, PR 23 (RDList29t.cpp): resistance enhancements, the wards (979 wards, SourceArt/list29/wards29.json)
	/** the six families' items, in order: the runes (set into a weapon or a set of armour, made at the anvil) of one type, of two, of one
	 *  raised with a vulnerability to its opposite (the Ward Rune, the Twin Rune, the Volatile Rune), then the glyphs (bound to a learned
	 *  spell, made at the librarian's table) of the same three kinds (the Ward Glyph, the Twin Glyph, the Volatile Glyph); a ward's roll is
	 *  in its name as a potion's ("Ward Rune#fire+9"), FindItem takes the part before '#' */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TArray<FName> Wards29Families;
	/** each essence's type by its name ("Fire"); the rune blank every ward is cut in; the recipe items that teach the families (found
	 *  only in the wilds' chests) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TMap<FName, FString> Wards29Essences;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") FName Wards29Blank;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TArray<FName> Wards29Recipes;
	/** a share's range: Lo1..Hi1 at the game's tier 1, Lo30..Hi30 at tier 30, straight between (a little under a potion's: it lasts); no
	 *  share over Cap; a volatile ward's resistances times VolatileRaise */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float Wards29Lo1 = 0.03f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float Wards29Hi1 = 0.10f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float Wards29Lo30 = 0.30f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float Wards29Hi30 = 0.60f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float Wards29Cap = 0.75f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float Wards29VolatileRaise = 1.25f;
	/** a wild chest's chance of a find, the share of finds that are finished wards (of those, glyphs SpellShare), of the rest the rune
	 *  blanks' share (else an essence), its chance of a family's recipe; a resource spot's chance of an essence; an essence's chance of
	 *  the biome's own type; the three kinds' weights (one type, two, volatile) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float Wards29BoxChance = 0.2f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float Wards29BoxWard = 0.25f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float Wards29SpellShare = 0.35f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float Wards29BlankShare = 0.4f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float Wards29RecipeChance = 0.06f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float Wards29HerbChance = 0.3f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float Wards29BiomeBias = 0.6f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") FVector Wards29FamilyWeights = FVector(0.55, 0.3, 0.15);
	/** rd.Wards29 (1 by default; 0: none drawn, the families' recipes refused, none set, those set counting nothing) */
	static bool Wards29On();
	/** a rolled ward's family's item (its name less "#..."; -1: not one); a family's index of a family's or a rolled ward's name (3 and
	 *  up: a glyph) */
	int32 FindWardBase29(FName InItem) const;
	int32 WardFamily29(FName InItem) const;
	/** a family, a rolled ward, the blank, an essence or a family's recipe item: out of every draw of the dungeons and towns */
	bool IsWardThing29(FName InItem) const;
	/** the same for an item of the table, by name alone (for the draws' loops, which ask it of every item) */
	bool IsWardDef29(FName InItem) const { return (Wards29Families.Num() > 0 || Wards29Essences.Num() > 0) && (Wards29Families.Contains(InItem) || Wards29Essences.Contains(InItem) || Wards29Recipes.Contains(InItem) || (!Wards29Blank.IsNone() && InItem == Wards29Blank)); }
	void WardRange29(int32 InGameTier, float& OutLo, float& OutHi) const;
	/** a type's essence on this map (none: None) */
	FName WardEssenceOf29(ERDDamageType T) const;
	/** a family rolled at a game tier, its first type of InFirst (empty: any), a second (a twin's) of InOthers (empty: any) */
	FString RollWard29(int32 InFamily, int32 InGameTier, const TArray<ERDDamageType>& InFirst, const TArray<ERDDamageType>& InOthers, FRandomStream& R) const;
	/** a find of a biome at a game tier: a ward or a blank (not for a resource spot), or an essence */
	FName RollWardFind29(const FString& InBiome, int32 InGameTier, bool bInHerb, FRandomStream& R) const;
	/** a wild chest's wards, blanks, essences and recipes, on a stream of its own by its key; a resource spot's essence by its id */
	void AddWardFinds29(const FVector& At, int64 Key, TArray<FName>& Got) const;
	void AddWardHerb29(const struct FRDWildPlace& P, TArray<FName>& Got) const;
	/** what a ward's recipe makes of the parts taken (a family's roll of the essences' types at BrewTier29; any other recipe its item) */
	FName MakeWardName29(const FRDRecipe& Rc, const TMap<FName, int32>& Take) const;
	/** a family's recipe refused with rd.Wards29 0 ("": allowed, or not a family) */
	FString WardRefusal29(FName InItem) const;
	/** an unset ward's words in the inventory; its picture (its first type's rune stone) */
	FString WardWords29(FName InItem) const;
	FName WardIcon29(FName InItem) const;
	/** tests: a share's range at a game tier (lo, hi) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FVector2D GetWardRange29(int32 InGameTier) const;
	/** tests: a family's ward of given terms ("fire+40,cold-10"), each share kept within the cap, as its name ("": no family or no term) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FString TestWardOf29(int32 InFamily, const FString& InTerms) const;
	/** tests: a family rolled at a game tier as a biome's find (InBiome empty: of every type) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") FString TestWardRoll29(int32 InFamily, int32 InGameTier, const FString& InBiome, int32 Seed) const;
	/** tests: N finds as the wilds roll them (each on its own stream), of InBiome at InGameTier, or of the land at (InX, InY) m where
	 *  InBiome is empty or InGameTier 0: "biome|<name>|tier|<t>", then each find's name ("-": none; every one with rd.Wards29 0) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") TArray<FString> TestWardFinds29(const FString& InBiome, double InX, double InY, int32 InGameTier, int32 Seed, int32 N, bool bInHerb) const;
	/** tests: N rolls of the six families at tiers 1 to 30 from every type: "made|n", "types|n", "pairs|n", "vulns|n", "max|share",
	 *  "bad|n|<some>", "tier|<t>|<least>|<greatest>|<lo>|<hi>" (a Ward Rune's shares) for tiers 1, 10, 20, 30 */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") TArray<FString> TestWardRolls29(int32 N, int32 Seed) const;
	/** tests: {container picks of a ward thing, picks, recipe draws of one, draws, the towns' stock's, the stalls', the ward things
	 *  CaveItemAllowed16 lets in, the standing sections' containers' ward things, their things} */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") TArray<int32> TestWardDraws29(int32 N, int32 Seed) const;
	/** tests: N wild chests' ward finds round her as OpenWildBox adds them, each by its own key: {finds, wards, blanks, essences, recipes} */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") TArray<int32> TestWardBoxes29(int32 N, int32 Seed) const;
	int32 KinGroupNext = 0;
	/** a crit's chance on Mark of the Hunted and Brittle Bones (the game has no crits otherwise): her blows twice as hard */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List11") float CurseCritChance = 0.1f;
	/** tests: Curse of Greed's gold more and things given */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List11") int32 GreedGold = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List11") int32 GreedThings = 0;
	/** whether her hero learns the spell: its type on her card, and it is no other hero's own (OnlyHeroes) */
	bool HeroCanLearnSpell(const FRDSpellDef& S) const;
	// ---- the list of 2026-11-11: the Escape menu's Gameplay page (kept in GameUserSettings.ini's [RandomDungeon.Options])
	/** her things at her death: kept on her (true), or left in a pile where she fell (bDropOnDeath, the game's way until now) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List11") bool bKeepItemsOnDeath = false;
	/** 0 easy, 1 fair (the game as it was), 2 difficult, 3 hell: the monsters' hit points and blows times DifficultyScale (the
	 *  user's 0.6 / 1 / 1.5 / 2.5); in hell HellCountMul as many and HellEliteShare of them elites (EliteHealthMul, EliteDamageMul:
	 *  the HUD's elite mark is 1.25 times its tier's hit points). For the monsters met from the change on */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List11") int32 Difficulty = 1;
	static constexpr int32 NumDifficulties = 4;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List11") TArray<float> DifficultyScale = { 0.6f, 1.f, 1.5f, 2.5f };
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List11") float HellCountMul = 1.25f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List11") float HellEliteShare = 0.2f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List11") float EliteHealthMul = 1.6f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List11") float EliteDamageMul = 1.25f;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List11") void SetKeepItemsOnDeath(bool bKeep);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List11") void SetDifficulty(int32 InDifficulty);
	static FString DifficultyName(int32 D);
	/** (the list of 2026-12-26, PR 2: RDList33a.cpp) what a difficulty does, in a line of words for the Gameplay page */
	static FString DifficultyWords33(int32 D);
	/** PR 5 (RDList33d.cpp): the forge windows' furnaces, one a building (rd.ForgeWindows33); GetWindows33 "building|number|piece's share|x|y|z|yaw|
	 *  mesh|town or village|has its material" */
	UPROPERTY(EditAnywhere, Category = "RandomDungeon|List33") TObjectPtr<UMaterialInterface> ForgeWindowMat33;
	bool DressWindow33(class UStaticMeshComponent* C, TFunctionRef<float(const FVector&)> Building) const;
	void DressBuildingWindows33(AActor* A, const ARDSection* S) const;
	void DressVillageWindow33(class UStaticMeshComponent* C) const;
	void RefreshWindows33();
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List33") TArray<FString> GetWindows33(int32 Most = 20000) const;
	/** PR 4 (RDList33c.cpp): the game records itself (F9, rd.Record); "state|file|frames|left out|s|sound s|silence s|w|h|the card's|peak|
	 *  error|button|its box on the viewport x0|y0|x1|y1" */
	static bool IsRecording33();
	static bool RecordButton33();
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List33") static void ToggleRecording33();
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List33") static void ShowRecordButton33(bool bShow);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List33") static void SetRecordFolder33(const FString& Folder);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List33") FString GetRecorder33() const;
	/** PR 3 (RDList33b.cpp): the two lands' places on the maps and the console (rd.Places33) */
	static bool Places33();
	const FRDWildSceneryKind* MarkedKind33(const FRDWildPlace& P) const;
	FName SymbolOf33(const FRDWildPlace& P) const;
	void FindPlaces33(const FVector2D& AtM, TArray<FRDWildPlace>& Out);
	/** the nearest Want (0: all) marked places whose kind the words name (empty: any), within MaxM of a point; how many */
	int32 SearchPlace33(const FString& Words, const FVector2D& HerM, double MaxM, TArray<FRDWildPlace>& Out, int32 Want, bool bWhole = false) const;
	/** rd.GoToPoi's: to the nearest place the words name; -1 none of them, 0 refused, 1 there */
	int32 GoToPlace33(const FString& Words, bool bWhole);
	float PlaceReach33(const FRDWildPlace& P) const;
	void FacePlace33(const FRDWildPlace& P) const;
	/** "name|title|mark|reach" of every marked kind; "id|kind|title|x|y|h|yaw|found" of the nearest */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List33") TArray<FString> GetPlaceKinds33() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List33") TArray<FString> GetPlacesNear33(const FString& Words, float Km, int32 Want) const;
	FIntPoint Places33Cell = FIntPoint(MIN_int32, MIN_int32);
	TArray<FRDWildPlace> Places33Near;
	/** a menu line's slider track on the screen as last drawn, "x0|y0|x1|y1"; empty: none */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List33") FString GetMenuTrack33(int32 Line) const;
	/** how near the next tier is to opening, 0 to 1 by the rule that opens it (1 only once it is open), its heading and what is still to do; under 0: no bar */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List33") float GetTierBar33(FString& Head, FString& Left) const;
	/** the difficulty's factor on a monster's hit points and blows, and on how many come */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List11") float DifficultyMul() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List11") float DifficultyCountMul() const;
	/** a count of monsters by the difficulty (hell: a quarter more, rounded up) */
	int32 DifficultyCount(int32 N) const { return N <= 0 ? N : FMath::CeilToInt(N * DifficultyCountMul() - 1e-3f); }
	/** while a summon or another ally of hers is made: the difficulty is not put on it */
	bool bSpawningAlly = false;
	/** tests: the monsters made elites by hell, and those the difficulty scaled */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List11") int32 ElitesMade = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List11") int32 DifficultyScaled = 0;
	// ---- the list of 2026-11-11's console commands (RDConsoleCmds.cpp, RDList11.cpp)
	/** rd.Tier: her tier set by hand (GrowthTier; her slashes, chi attacks, later abilities and learned spells to that tier);
	 *  0: the game's own. Kept in the game instance for the levels she goes to */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List11") FString ConsoleSetTier(int32 N);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List11") int32 ConsoleTierNow() const;
	/** rd.Pois: every place of the map shown on it (found or not) and listed, the small points of interest within ConsolePoiKm
	 *  of her too; rd.Pois hide: the map back to what she has found herself. -> how many listed */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List11") int32 ConsoleShowPlaces(bool bShow);
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List11") bool bWildShowAllPlaces = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List11") float ConsolePoiKm = 3.f;
	TArray<FRDWildPlace> ConsolePlaces;
	/** "<n>|<name>|<kind>|<x m>|<y m>|<found 0/1>|<km from her>" (the last listing) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List11") TArray<FString> GetConsolePlaceLines() const;
	/** tests: how many places she has found (rd.Pois must not change it) and how many the maps draw now */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List11") int32 GetWildFoundCount() const { return WildFound.Num(); }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List11") int32 GetWildKnownPlaceCount() const { TArray<FRDWildPlace> P; WildKnownPlaces(P); return P.Num(); }
	/** rd.GoToPoi <number | name>: to a place of the listing (a town by fast travel) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List11") bool ConsoleGoToPlace(const FString& What);
	/** rd.GoToBiome <name>: to the nearest dry, walkable point of that biome from her, put down as the map's teleport does
	 *  (WildPutDownNear; RDGoToBiome.cpp). "ok|<biome>|<x m>|<y m>|<km from her>|<tries>" or "no|<what to say>" (an unknown name
	 *  lists the biomes' names) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") FString ConsoleGoToBiome(const FString& Name);
	/** the list of 2026-12-25, PR 2 (RDList32a.cpp): rd.GoToVillage [forge|holy|arcane]: to the square of the nearest village of a kind (none: of any) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") FString ConsoleGoToVillage32(const FString& Kind);
	/** tests: "switch|<rd.Biomes32>|<made with>|<version>", "cell|<biome>|<i>|<j>|<the biome it was>|<x m>|<y m>|<T>|<M>", "pin|<kind>|<i>|<j>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild") TArray<FString> GetWorld32() const;
	/** tests: the villages within Rm of (Xm, Ym): "village|<id>|<kind>|<name>|<x>|<y>|<houses' pads>|<landmarks' pads>|<tier>|<biome>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") TArray<FString> GetVillages32(double Xm, double Ym, double Rm) const;
	/** the biomes' names, as rd.GoToBiome takes them, joined by ", " */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild") FString GetBiomeNames() const;
	/** rd.GoToBiome's last result (as ConsoleGoToBiome returns it), for the tests that run the console's command */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild") FString GetLastGoToBiome() const { return LastGoToBiome; }
	FString LastGoToBiome;
	/** the list of 2026-12-19, PR 3 (RDList30a.cpp): the biomes the world has land of, in the table's order, each as
	 *  "<name>|<1 km cells of land>" (the continent sampled every km once a world, kept); with bNamesOnly the names alone.
	 *  Empty out of the wilds or before the world is made */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") TArray<FString> GetReachableBiomes30(bool bNamesOnly = true) const;
	mutable TArray<FString> Reach30;
	mutable const void* Reach30Of = nullptr;
	mutable uint32 Reach30Seed = 0;
	/** the list of 2026-12-14, PR 4 (RDList28b.cpp), for 888 world28: the wilds' version a save is written with now
	 *  (WildWorldVersion29: 7 for a world made without the marshes' pools); a slot's own (-1: none, or not a save); a save written with another version (0: the world's own,
	 *  as always): an older world's save made for the test */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List28") int32 GetWorldVersion28() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List28") int32 GetSlotWorldVersion28(const FString& Slot) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List28") void SetSaveWorldVersion28(int32 Version) { SaveWorldVersion28 = Version; }
	int32 SaveWorldVersion28 = 0;
	/** "<biome>|<cells>|<share of land cells>|<nearest cell's site x m>|<y m>|<km from Brokenspire>" for every biome of the world's
	 *  table, and the weather's weights where she stands with the jungle's rule ("weights|<w0>|<w1>|..."): the world's model read in play */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List28") TArray<FString> GetBiomeCells28() const;
	/** rd.RevealMap: the whole map drawn as seen (the wilds' fog, the dungeons' tactical maps); rd.RevealMap off: as she has
	 *  seen it. What she has seen is not changed (nor saved) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List11") void SetMapRevealAll(bool bAll);
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List11") bool bMapRevealAll = false;
	/** the locked weapons gained so far (her hero's LockedWeapons, in order) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Martial") int32 WeaponsUnlocked = 0;
	/** her hero's weapons at the start (her card's, and with bUnlockAll all her locked ones) */
	void StartWeaponsOf(const FRDHeroDef& H, TArray<FRDWeaponDef>& Out) const;
	/** the next Count of her hero's locked weapons join hers (a tier's boss slain; tests): how many did */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Martial") int32 UnlockHeroWeapons(int32 Count);
	/** the share more a weapon type does in her hands (TypeBonus), and whether a Dexterity ring adds to it */
	float TypeBonusOf(const FString& Type) const;
	bool DexterityBoosts(const FString& Type) const;
	/** martial_arts: one room only. The start section plans its great hall alone, OneRoomTiles a side, with no doors, no
	 *  hallways and no other section; OneRoomMonsters of tier 1 stand in it, one more OneRoomRespawn seconds after one falls */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Martial") bool bOneRoom = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Martial") int32 OneRoomTiles = 8;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Martial") int32 OneRoomMonsters = 3;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Martial") float OneRoomRespawn = 4.f;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Martial") int32 OneRoomSpawned = 0;
	void TickOneRoom(float Dt);
	TArray<TWeakObjectPtr<ARDMonster>> OneRoomLive;
	float OneRoomNext = 0.f;
	/** why the hero in play cannot wear that armour ("" when she can): its weight is not one she wears (the hero's Wears),
	 *  or no fit was made for her. Label: the item's name as the messages write it. */
	FString ArmourRefusal(const FRDItemDef& It, const FString& Label) const;
	/** the hero of this play: ?Hero= of the level's URL, else DefaultHero, else the first */
	FName ChosenHero() const;
	/** puts a hero's data into the generator's fields (her pawn must be hers: see SwitchHero) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Heroes") bool ApplyHero(FName Name);
	/** tests: in play, another hero takes her place (her pawn is replaced where she stands, with full hit points) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Heroes") bool SwitchHero(FName Name);

	// ---- random_dungeonmagic_level4: potions and food in the containers
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Items") TArray<FRDItemDef> Items;
	/** a container of the start section (the first tier of rooms) holds one item, picked by the items' weights, found when
	 *  she opens it the first time; the sections generated in play hold none yet. The pick comes from the session seed,
	 *  the section and the container (a stream of its own: the play's streams are not touched). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Items") bool bStartLoot = false;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Items") int32 FindItem(FName Name) const;
	/** a container was opened (by her): its item goes into her inventory */
	void OnContainerOpened(ARDSection* Section, int32 Index, const FVector& At);
	/** what she found last (HUD) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Items") FName LastFound;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Items") int32 ItemsFound = 0;
	TSet<FIntVector> LootedContainers;
	float LastFoundTime = -100.f;
	/** the first item a container of a section holds (NAME_None: none) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Items") FName LootOf(FIntPoint Section, int32 Index) const;
	/** random_dungeonmagic_level5: how many items a container may hold (each holds 1 to this many, picked by the
	 *  weights; level 4: 1) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Items") int32 MaxItemsPerContainer = 1;
	/** random_dungeonmagic_level5: items put in the containers of the start room (the great hall she starts in), one to
	 *  each container in turn (more to one when there are more items than containers); they come first in a container
	 *  and count toward MaxItemsPerContainer */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Items") TArray<FName> StartRoomItems;
	/** everything a container holds, in the order found */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Items") TArray<FName> LootListOf(FIntPoint Section, int32 Index) const;
	/** the containers of the start room (start section indices, in their order; tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Items") TArray<int32> GetStartRoomContainers() const;
	/** everything the last container she opened held (HUD) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Items") TArray<FName> LastFoundList;
	/** the containers looted this run (section, container key): a container gives what it holds once, whatever happens to
	 *  its section afterwards; RestartPlay empties it (a new run) */
	void MarkContainerLooted(FIntPoint Section, int32 Key) { LootedContainers.Add(FIntVector(Section.X, Section.Y, Key)); UpdateProgress(Section); }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Items") bool IsContainerLooted(FIntPoint Section, int32 Key) const { return LootedContainers.Contains(FIntVector(Section.X, Section.Y, Key)); }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Items") int32 GetNumLooted() const { return LootedContainers.Num(); }
	/** tests: drop a generated section and queue it again (as when she walks far away and comes back) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") bool ReloadSection(FIntPoint Coord);
	/** random_dungeonmagic_level5: the containers of every section hold items, not only the start section's: each picked by
	 *  the items' weights among those whose Tiers have the section's tier */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Items") bool bLootAllSections = false;
	/** how many of an item a container gives (1 to the item's FoundMax; a hash of the container and the pick, no stream) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Items") int32 LootCountOf(FIntPoint Section, int32 Index, int32 Pick) const;
	/** the same, given the container's list (LootListOf) already made */
	int32 LootCountIn(const TArray<FName>& List, FIntPoint Section, int32 Index, int32 Pick) const;
	/** random_dungeonmagic_level5: the chance that a container holds anything (then it holds 1 to MaxItemsPerContainer);
	 *  the start room's StartRoomItems are there whatever it says. A hash of the container decides (no stream). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Items") float ContainerLootChance = 1.f;
	/** containers opened that held nothing (each says so: "Empty: nothing inside") */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Items") int32 ContainersEmpty = 0;
	/** whether a container's draw came up (tests: the share of containers that hold something) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Items") bool ContainerHoldsLoot(FIntPoint Section, int32 Index) const;

	// ---- random_dungeonmagic_level5: the spell table, tomes and rings (pipeline/unreal/858)
	/** every spell a tome may teach (the hero's own spells point into it too: FRDWeaponDef::Spell) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Spells") TArray<FRDSpellDef> Spells;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Spells") int32 FindSpell(FName Name) const;
	/** the spell a tome of a container teaches, picked by the spells' drop chances among those of the section's tier (a
	 *  hash of the container and the pick: the container's other picks stay as they were) */
	FName TomeSpellOf(FIntPoint Section, int32 Index, int32 Pick) const;
	/** the item a found tome is in her inventory under ("Tome of <spell>") */
	static FName TomeItemName(FName Spell) { return FName(*FString::Printf(TEXT("Tome of %s"), *Spell.ToString())); }
	/** the spell's weapon for the hero in play: her cast clips (those of her first spell) with the spell's numbers */
	bool MakeSpellWeapon(int32 SpellIndex, FRDWeaponDef& Out) const;
	/** a hero learns spells of this type (her card's Learns) */
	bool HeroLearns(ERDSpellType Type) const;
	bool HeroWearsRing(ERDRingKind Kind) const;
	/** a monster kind that comes to her side for the Summon Abyssal Knight spell (the Monsters' name) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Spells") FName KnightMonster;
	/** its hit points and damage against a monster of the last tier */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Spells") float KnightStrength = 0.6f;

	// ---- random_dungeonmagic_level5: found weapons broken down at an anvil into crafting materials
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Crafting") TArray<FRDBreakdown> Breakdowns;
	/** what a weapon of this type and tier breaks into (false: none) */
	bool BreakdownOf(const FString& Type, int32 Tier, TArray<FName>& Items, TArray<int32>& Counts) const;

	// ---- random_dungeonmagic_level5: her allies (raised corpses, the summoned champion): monsters that fight on her side
	UPROPERTY(Transient, BlueprintReadOnly, Category = "RandomDungeon|Spells") TArray<TObjectPtr<ARDMonster>> Allies;
	/** (the list of 2026-12-28, PR 10b) what her allies' blows have taken off her foes: her own count (DamageDealt) leaves them out */
	double AllyDealt34 = 0.0;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Spells") TArray<ARDMonster*> GetAllies() const;
	/** corpses (dead monsters of the generated sections) within Radius of At, nearest first */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Spells") TArray<ARDMonster*> GetCorpsesNear(FVector At, float Radius) const;
	/** a corpse is gone for good (burst, or risen and fallen again): it is not laid again when its section is */
	void ConsumeCorpse(ARDMonster* Corpse);
	/** a dead monster rises on her side for Seconds (0: until it falls) with HealthShare of its hit points */
	bool RaiseAlly(ARDMonster* Corpse, float Seconds, float HealthShare);
	/** a monster of the named kind on her side, near her (the Knight spell; one at a time: casting again heals it) */
	ARDMonster* SummonAlly(FName Kind, FVector At, float Strength);

	// ---- random_dungeonmagic_level5: crafting at anvils. The furniture's anvils (AnvilPiece: a forge's, an armory's, and
	// one more in every section that has none when bAnvilEverySection is on); F (X) at one opens her crafting panel
	// (URDCombatComponent::SetCraftingOpen), which makes the Recipes' items from what she carries.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Crafting") TArray<FRDRecipe> Recipes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Crafting") bool bAnvilEverySection = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Crafting") FName AnvilPiece = TEXT("Anvil");
	/** how near (cm) she must stand to use an anvil */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Crafting") float AnvilReach = 260.f;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Crafting") int32 FindRecipe(FName Item) const;
	/** the nearest anvil within MaxDistance in the room From is in (false: none) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Crafting") bool FindNearestAnvil(FVector From, float MaxDistance, FVector& At) const;
	/** every anvil of the generated sections (tests, the reel) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Crafting") TArray<FVector> GetAllAnvils() const;

	// ---- random_dungeonmagic_level5: tiers of rooms. A section's tier is its ring round the start section plus one (the
	// start section 1, the 8 round it 2, the 16 round those 3...). A tier T > 1 is generated only once every section of
	// tier T - 1 is cleared (every room explored, every chest and trunk looted, every monster spawned there killed): tier 2
	// once the start section is. Nothing beyond MaxTier is generated. A hallway that leads to a section not to be generated is
	// sealed where it leaves its section: a grating (SealPiece, twice across the hallway) while the tier is shut, a wall
	// (EndPiece) at the end of the dungeon, both with a blocker as tall as the hallway.
	/** the last tier (0: no tiers, the dungeon goes on for ever) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tiers") int32 MaxTier = 0;
	/** (the rebalance to tier 25, the list of 2026-11-08b's fifth phase) this level's tiers in the game's: its tier T is the game's
	 *  DungeonTierBase + T, at most DungeonTierCap (0: none): Mistward Castle 0 (1-5), Vel Morrath 5, The War Engine 10, the Sewers 15,
	 *  Kethrys Spire 20 (21-25), Heaven 25 (26-30: the list of 2026-11-12's sixth phase; 24 capped at 25 before). The monsters'
	 *  strength, the loot's tiers and the hero's growth go by it */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tiers") int32 DungeonTierBase = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tiers") int32 DungeonTierCap = 0;
	/** the game's last tier (Heaven's last: the list of 2026-11-12's sixth phase; 25 before), the town's prices and gold run to it */
	static constexpr int32 GameTierMax = RDGameTierMax;
	/** past the game's tier 5: the hero's hit points and mana grow by TierGrowthHealth a tier, her power (spells, her own weapons,
	 *  chi, summons) by TierGrowthPower, as the monsters' (TierHealth / TierDamage past 5, 910) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tiers") float TierGrowthHealth = 1.09f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tiers") float TierGrowthPower = 1.12f;
	/** the game's tier of this level's tier T */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Tiers") int32 GlobalTier(int32 Tier) const;
	/** the deepest game's tier opened in any dungeon of the chain (or this level's): the town's and the wilds' prices and growth */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Tiers") int32 GameGlobalTier() const;
	/** the tier the hero grows by: this level's open tier in the game's tiers, at least the deepest she has opened anywhere */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Tiers") int32 GrowthTier() const;
	/** a container whose loot the rules put first (a guarded ring, a vault's or a gauntlet's things, a vault's key): its index as
	 *  LootListOf takes it (the tests tell the random draw from it) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Tiers") bool HasForcedLoot(FIntPoint Section, int32 Index) const;
	// ---- the secondary abilities (the list of 2026-11-08b's sixth phase; RDSecondary.cpp; 911 from SourceArt/balance/secondary.json)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Secondary") TArray<FRDSecondaryDef> Secondaries;
	/** the Angel Token (an item of kind Token) and the wilderness's two materials it is made from: the feathers the wilds'
	 *  monsters drop (that share of the time), the stones at the wild places of those kinds (one each, once a game) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Secondary") FName AngelTokenItem;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Secondary") FName SeraphFeatherItem;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Secondary") float SeraphFeatherChance = 0.45f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Secondary") FName HallowedStoneItem;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Secondary") TArray<FString> HallowedKinds;
	const FRDSecondaryDef* FindSecondary(FName Name) const { return Secondaries.FindByPredicate([Name](const FRDSecondaryDef& D) { return D.Name == Name; }); }
	/** the list of 2026-11-12's seventh phase: the Rogue's arts' props in the world (the monsters' decoys among them) and the shared
	 *  meshes they lay (a disc for the acid's pool, a plane for a crosshair, a cylinder for the hook's rope, its material), 925 */
	TArray<TWeakObjectPtr<class ARDArtProp>> ArtProps;
	/** the list of 2026-12-31, PRs 2 and 3: the traps the Rogue has laid (RDList35b.cpp); "<trap>|<state>|x|y|z|<coat>|<what it did>" each */
	TArray<TWeakObjectPtr<class ARDTrapLaid35>> LaidTraps35;
	void ClearTraps35();
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List35") TArray<FString> GetTrapLines35() const;
	static bool Poisons35On();
	static bool Traps35On();
	/** her hero brews poisons and lays traps; why this one is not for her (empty: it is, or it is neither) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List35") bool UsesPoisons35() const;
	FString RogueThingRefusal35(const FRDItemDef& It) const;
	// ---- PRs 4 to 6 (RDList35c.cpp): a spell's strength against a group, the forge's works, the wraps and their materials
	static float Group35(const FRDSpellDef& S, int32 Foes, bool bInTurn = false);
	static float Near35(const FRDSpellDef& S);
	static FString GroupWords35(const FRDSpellDef& S);
	FString MakeRefusal35(const FRDItemDef& It) const;
	bool TownSells35(const FRDItemDef& It) const;
	/** the hero of the day has the wraps' fits (the Martial Artist) and rd.Wraps35 is on */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List35") bool WearsWraps35() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List35") FName WrapThing35(int32 Gt, int32 Salt) const;
	void WrapsOf35(FIntPoint Section, int32 Index, TArray<FName>& Out) const;
	void AddWraps35(const FVector& At, int64 Key, TArray<FName>& Got) const;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Rogue12") TObjectPtr<UStaticMesh> ArtDisc = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Rogue12") TObjectPtr<UStaticMesh> ArtPlane = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Rogue12") TObjectPtr<UStaticMesh> ArtCylinder = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Rogue12") TObjectPtr<UMaterialInterface> ArtRopeMaterial = nullptr;
	/** the item that teaches a spell or an art (a tome, or the Rogue's manual: an item of kind Tome whose Spell it is) */
	FName TomeItemOf(FName Spell) const;
	/** tests: the arts' props in the world: "<kind>|<art>|<x>|<y>|<z>|<reached>|<decoy>|<seconds left>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Rogue12") TArray<FString> GetArtPropLines() const;
	/** every art's prop taken away (a restart; tests between trials) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Rogue12") void ClearArtProps();
	/** her rank's number of a secondary ability (1 when not learned: the Summoner's multipliers) */
	float SecondaryMul(FName Ability, int32 Which = 0) const;
	/** her summons' strength again (a rank of her minions' health, damage or frenzy raised) */
	void RefreshSummonsSecondary();
	/** the soul harvest at a monster's death near her */
	void SecondaryOnKill(ARDMonster* Monster);
	/** the wilderness's water at a point: its surface's height (cm); false: no water there */
	bool WildWaterZAt(FVector At, float& OutZ) const;
	/** a wild place's Hallowed Stone laid (its kind among HallowedKinds, not taken yet this game) */
	void LayHallowedStone(class ARDWildChunk* C, const struct FRDWildPlace& P);
	/** a tier table's value at this level's tier T (the game's tier: GlobalTier) */
	float TierValueAt(const TArray<float>& List, int32 Tier, float Def) const { return TierValue(List, GlobalTier(Tier), Def); }
	/** a growth by tier: 1 + PerTier a tier up to tier 5, times Past5 a tier beyond it */
	static float GrowthAt(float PerTier, int32 Tier, float Past5) { return (1.f + PerTier * (FMath::Min(Tier, 5) - 1)) * FMath::Pow(Past5, (float)FMath::Max(Tier - 5, 0)); }
	/** the hero's abilities earned in the later dungeons whose last boss has fallen (FRDHeroDef::LaterWeapons), into her weapons;
	 *  with Announce a message for each new one. Returns how many were added */
	int32 GrantLaterWeapons(bool bAnnounce);
	/** this level's place in the chain of dungeons (0 Mistward Castle; -1 none) */
	int32 ChainIndexHere() const;
	/** a level's tier T in the game's tiers by a base and a cap (0: none): GlobalTier's and the chain's (GameGlobalTier) one rule */
	static int32 MapTier(int32 Tier, int32 Base, int32 Cap) { return Cap > 0 ? FMath::Min(Tier + Base, Cap) : Tier + Base; }
	/** the level's tier that maps to a game's tier (at least 1): a summon grown to the game's tier is spawned at it */
	int32 LevelTierOf(int32 GameTier) const { return FMath::Max(1, GameTier - DungeonTierBase); }
	/** an item found in this level's tier T: no tiers, or the game's tier of T among them (every reader of an item's Tiers) */
	bool ItemOfTier(const FRDItemDef& It, int32 Tier) const { return It.Tiers.Num() == 0 || It.Tiers.Contains(GlobalTier(Tier)); }
	/** the kinds the wilds meet at a game's tier (their wild bands): their factors' plain mean (the wilds pick a kind evenly);
	 *  false when no kind has a band holding it */
	bool MeanWildFactors(float& Health, float& Damage, int32 Tier) const;
	/** GameGlobalTier kept for the frame it was read in while the tiers opened here stay as many (it walks the chain and the game
	 *  instance's dungeons; growth reads it at every blow and every redraw; a tier opening reads it in the same frame) */
	mutable int32 CachedGameTier = 0, CachedGameTierOpened = -1;
	mutable uint64 CachedGameTierFrame = MAX_uint64;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tiers") FName SealPiece = TEXT("CellFrame");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tiers") FName EndPiece = TEXT("Wall_Corr");
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Tiers") int32 TierOf(FIntPoint Section) const { return FMath::Max(FMath::Abs(Section.X), FMath::Abs(Section.Y)) + 1; }
	/** Vel Morrath's catacombs (the user's of 2026-11-06: "each tier is a floor below the last, reached by stairs down from the
	 *  floor above"): every tier's sets of rooms TierFloorDepth lower than the tier before's, and each hallway across the border
	 *  from a shallower tier a stair up to it over its StairTiles nearest the border (the set's edge rooms kept that far in) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Catacombs") bool bTierFloors = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Catacombs") float TierFloorDepth = 450.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Catacombs") int32 StairTiles = 4;
	/** a set of rooms' floor height (0, or its tier's depth with bTierFloors) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Catacombs") float SectionFloorZ(FIntPoint Section) const { return bTierFloors ? -TierFloorDepth * (TierOf(Section) - 1) : 0.f; }
	/** sections in a tier: 1, 8, 16, 24... */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Tiers") int32 TierSize(int32 Tier) const { return Tier <= 1 ? 1 : 8 * (Tier - 1); }
	/** the list of 2026-12-09, PR 2 (RDList26b.cpp): a set's number within its tier, 1 to TierSize, clockwise from the north-west corner of its ring
	 *  (north the maps' up, world +X; east their right, +Y); tier 1's start set is set 1. The set's own, the same every visit */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Tiers") int32 SetNumberOf(FIntPoint Section) const;
	/** its sections may be generated (tier 1 always; another once the tier before it is cleared; none past MaxTier) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Tiers") bool IsTierOpen(int32 Tier) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Tiers") bool IsSectionAllowed(FIntPoint Section) const;
	/** sections of a tier cleared */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Tiers") int32 GetTierCleared(int32 Tier) const;
	/** the highest tier open now */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Tiers") int32 GetOpenTiers() const;
	/** what she did in a section (false: it was never generated) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Tiers") bool GetSectionProgress(FIntPoint Section, FRDSectionProgress& Out) const;
	/** tests and the reel: a generated section as if cleared (its rooms explored, its chests and trunks looted, its
	 *  monsters killed), but for the LeaveMonsters monsters nearest to Near (left alive: the section is not cleared then) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Tiers") bool DebugClearSection(FIntPoint Section, int32 LeaveMonsters = 0, FVector Near = FVector::ZeroVector);
	/** a hallway end of Section toward its neighbour Next is sealed (0: open, 1: a shut tier, 2: the end of the dungeon) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Tiers") int32 GetSealKind(FIntPoint Section, FIntPoint Next) const;
	/** what a seal near her says ("" none near) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Tiers") FString DescribeSealNear(FVector From, float MaxDistance = 450.f) const;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Tiers") TMap<FIntPoint, FRDSectionProgress> Progress;
	/** a section was generated (or activated): its rooms, chests and trunks, monsters are recorded the first time */
	void RecordSection(ARDSection* S);
	bool IsMonsterKilled(FIntPoint Section, int32 SpawnIndex) const;
	/** where a monster she killed lies (none: no corpse kept, or it is gone for good) */
	const FTransform* CorpseOf(FIntPoint S, int32 I) const { const FRDSectionProgress* P = Progress.Find(S); return P && !P->Consumed.Contains(I) ? P->Corpses.Find(I) : nullptr; }
	/** counts what she did in a section again, and announces a set cleared or a tier opened */
	void UpdateProgress(FIntPoint Section);
	/** "SET CLEARED" / "TIER 3 IS OPEN" (HUD) and when */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Tiers") FString TierNotice;
	float TierNoticeTime = -100.f;
	/** seals on every generated section as the tiers are now */
	void RefreshSeals();

	// ---- mistward_castle (pipeline/unreal/863-): the rules of 2026-10-26 (docs/improvements.txt). Every one is a switch of
	// its own here, off on the other levels.
	/** the dungeon's name (the minimap's label, the notices) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") FString DungeonTitle;
	/** frames a second in the upper left, over the controls */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") bool bShowFps = false;
	/** the anvil's lists in alphabetical order */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") bool bAlphabeticalCrafting = false;
	/** a key held in the inventory, the crafting panel or the repair list walks it (after 0.35 s, a line every 0.08 s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") bool bKeyRepeat = false;
	/** the mouse in the inventory and the repair list (the user's of 2026-10-27): the pointer is shown while it is open, the
	 *  row under it is chosen when it moves, a click on the chosen row (or a double click) uses it, the wheel scrolls the list */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") bool bMouseUI = false;
	/** the player controller this ticks after (bMouseUI) */
	TWeakObjectPtr<APlayerController> TickAfterController;
	/** tests: input sent the way a keyboard, mouse or gamepad sends it (into Slate, then the viewport: RDInputSim); "" when
	 *  sent, else why not. A pixel is the HUD canvas's. */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward") FString SlateKey(FKey Key, bool bDown);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward") FString SlateMouseMove(FVector2D Pixel);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward") FString SlateMouseButton(FVector2D Pixel, FKey Button, bool bDown);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward") FString SlateWheel(FVector2D Pixel, float Delta);
	/** tests: the editor's windows over the game's view hidden while a test sends it input (their titles), and shown again */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward") FString SlateClearView();
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward") int32 SlateRestoreView();
	/** the same with no play world (the test's driver after play stops): RDDungeonGenerator.slate_restore_any_view() */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward") static int32 SlateRestoreAnyView();
	/** tests: the live particles of every Niagara effect in this world within Radius of At (a trap's effects are spawned in
	 *  the world, not on their set of rooms) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward") int32 GetParticlesNear(FVector At, float Radius) const;
	/** the tiers' rings to guard, put once the frame's container has given what it held (a ring found as the tier opened is no duplicate) */
	TArray<int32> PendingRingTiers;
	/** Brokenspire: tiers open from an earlier visit to the castle whose boss / guarded ring wait for a room of the tier
	 *  before she has seen (tried once a second) */
	TArray<int32> RestoredBossTiers, RestoredRingTiers;
	float RestoredTryAt = 0.f;
	/** a container once opened stays open (and is built open when its section is generated again) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") bool bContainersStayOpen = false;
	/** furniture never overlaps (beds, chests), and nothing stands in front of a container */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") bool bTidyFurniture = false;
	/** rooms of other shapes (round, octagonal, polygonal, triangular, L, T, U) and heights (a dome, a stepped pyramid, a
	 *  high hall); the share of the rooms that get one */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") bool bShapedRooms = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") float ShapedRoomShare = 0.6f;
	/** the look of each tier (index 0: tier 1): a theme's pieces are the Pieces "<Theme>.<Name>" (the others the plain
	 *  ones); "Mixed": each set of rooms one of MixedThemes, by a hash of where it is */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") TArray<FName> TierThemes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") TArray<FName> MixedThemes;
	/** the theme of a set of rooms (NAME_None: the plain pieces) */
	FName ThemeOf(FIntPoint Section) const;
	/** tests: ThemeOf as text ("None": the plain pieces) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward") FString GetThemeName(FIntPoint Section) const { return ThemeOf(Section).ToString(); }
	/** a tier opens when the one before it has this share of its rooms explored, of its monsters killed and of its chests
	 *  and trunks looted, each over all of its sets of rooms (1: every set cleared, the rule of 2026-10-24) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") float TierOpenShare = 1.f;
	/** what there is to do in a tier: rooms (explored / all), monsters (killed / all), chests and trunks (looted / all);
	 *  false while a set of it has not been counted yet */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward") bool GetTierTally(int32 Tier, FIntVector& Done, FIntVector& All) const;
	/** found armour is kept set by set (several of one kind), and an anvil breaks armour down as it does weapons */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") bool bArmourStacks = false;
	/** what she starts with in her left hand (an item of kind Shield; her hero must have its fit), worn when play begins */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") TMap<FName, FName> StartShield;
	/** the torch in her hand: its flame, its light */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") TObjectPtr<UFXSystemAsset> TorchFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") float TorchFxScale = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") FVector TorchFlame = FVector(0, 0, 60);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") float TorchLight = 120.f;
	/** when she falls everything she found drops where she fell, a pile she can take up again (F) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") bool bDropOnDeath = false;
	/** the pile: its effect (Loot Drops Vol. 2), the material its pictures are drawn with (a texture parameter "Icon") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") TObjectPtr<UFXSystemAsset> LootPileFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") float LootPileFxScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") TObjectPtr<UMaterialInterface> IconMaterial = nullptr;
	UPROPERTY(Transient, BlueprintReadOnly, Category = "RandomDungeon|Mistward") TArray<TObjectPtr<class ARDLootPile>> LootPiles;
	/** her things where she fell (the loot pile) */
	ARDLootPile* DropLoot(const FVector& At, const TArray<FName>& Things, const TArray<float>& Wear);
	/** takes up the pile nearest to her within Reach (false: none) */
	bool TakeLootNear(const FVector& From, float Reach);
	/** a tier opens (2 to 5): if she found neither potency ring of the tier before (her kind of ring), one is put in a
	 *  container of a room she explored there, marked on the map and guarded by GuardCount monsters of the new tier */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") bool bRingGuards = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") int32 GuardCount = 4;
	/** a tier opens: a boss and 3 to 6 monsters of the new tier wait in a room she explored (not the one she is in) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") bool bBossEncounters = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") FIntPoint BossMinions = FIntPoint(3, 6);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") float BossHealth = 3.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") float BossDamage = 1.6f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") float BossScale = 1.35f;
	/** a monster of a kind (the Monsters' index) at a place, as strong as tier Tier's times the multipliers; it belongs to the
	 *  set of rooms it stands in but is not one of its planned monsters (no SpawnIndex) */
	ARDMonster* SpawnMonsterKind(int32 Kind, const FVector& At, int32 Tier, float HealthMul = 1.f, float DamageMul = 1.f, float ScaleMul = 1.f, const FString& Title = FString());
	/** tests: the same by the kind's name */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward") ARDMonster* SpawnMonsterNamed(FName Kind, FVector At, int32 Tier, float HealthMul = 1.f, float DamageMul = 1.f, float ScaleMul = 1.f);
	/** what a tier's opening set waiting for her: "<kind>|<x>|<y>|<z>|<label>|<alive>" (boss, guard), the forced ring */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward") TArray<FString> GetEncounterLines() const;
	/** the tiers opened so far (2 to 5), in order */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward") TArray<int32> TiersOpened;
	/** a container's items put there by the rules (the guarded ring): (section, key) -> items */
	TMap<FIntVector, TArray<FName>> ForcedLoot;
	/** traps (RDTraps.cpp): their kinds, the share of rooms and hallway stretches with one, how far the Rogue sees them */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") TArray<FRDTrapDef> Traps;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") float TrapRoomShare = 0.3f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") float TrapHallShare = 0.12f;
	/** the heroes who see traps (within TrapSenseRange) and can disarm them (F, DisarmSeconds; DisarmChance it works) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") TArray<FName> TrapFinders;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") float TrapSenseRange = 800.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") float DisarmSeconds = 1.6f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") float DisarmChance = 0.85f;
	bool HeroFindsTraps() const { return TrapFinders.Contains(CurrentHero); }
	/** traps set off, struck her, disarmed (tests, the reel) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward") int32 TrapsTriggered = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward") int32 TrapsDisarmed = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward") int32 TrapHits = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward") FString LastTrap;
	/** tests: log what the traps' tick sees (her section, the sets ticked, the nearest trap and why it does not go off) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") bool bLogTraps = false;
	float TrapLogTime = -100.f;
	/** the traps of the generated sets: "<section x>|<y>|<index>|<name>|<kind>|<x>|<y>|<z>|<state>|<seen>" (state 0 set,
	 *  1 going off, 2 spent, 3 disarmed) (tests, HUD) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward") TArray<FString> GetTrapLines() const;
	/** tests: a trap set off now (as if she stepped on it) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward") bool TriggerTrap(FIntPoint Section, int32 Index);
	/** the disarming going on (0..1; -1 none) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward") float GetDisarmProgress() const;
	/** teleporters: the pad (mesh, effect) in the great hall and in each tier's first set of rooms with its ring on it */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") bool bTeleporters = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") TObjectPtr<UStaticMesh> PadMesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") FTransform PadTransform;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") TObjectPtr<UFXSystemAsset> PadFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") float PadFxScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") TObjectPtr<UFXSystemAsset> TeleportFx = nullptr;
	/** the ring that lies on a pad */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") TObjectPtr<UStaticMesh> TeleportRingMesh = nullptr;
	/** where each tier's pad is: tier -> its set of rooms */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward") TMap<int32, FIntPoint> PadSections;
	/** the first tier's pad: the tier F takes her to (G picks another) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward") int32 PadChoice = 0;
	/** what F does at a pad near her (taking the ring, teleporting); "" none */
	FString UsePadNear(const FVector& From);
	FString DescribePadNear(const FVector& From) const;
	/** the pads: tier -> where (world, on the floor); a tier's ring lies on its pad until she takes it */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward") TMap<int32, FVector> Pads;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward") TArray<int32> PadRingsTaken;
	UPROPERTY(Transient) TMap<int32, TObjectPtr<class ARDTeleporter>> PadActors;
	/** a tier's teleport ring item (by TeleportTier) */
	FName TeleportRingOf(int32 Tier) const;
	/** she is carried to a tier's pad (generating its set of rooms first) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward") bool TeleportToTier(int32 Tier);
	/** the pad nearest her within Reach (0: none) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward") int32 PadNear(FVector From, float Reach = 220.f) const;
	/** the first tier's pad: the tiers it can take her to (their rings in her pack), and the one chosen (cycles with F) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward") TArray<int32> GetPadDestinations() const;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward") int32 Teleports = 0;
	/** prison cells with someone in them: who (PrisonerDefs), the share of cells taken, the share of those a monster; what a
	 *  prisoner set free gives (an item of these, by the tier) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") TArray<FRDPrisonerDef> PrisonerDefs;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") float CellOccupied = 0.6f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") float CellMonsterShare = 0.35f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward") TArray<FName> PrisonerRewards;
	/** cells she opened (section, cell) and what came of it (tests): prisoners freed, cell monsters that broke out */
	TSet<FIntVector> CellsOpened;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward") int32 PrisonersFreed = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward") int32 CellBreakouts = 0;
	/** the frame rate the HUD shows (smoothed) */
	float FpsSmoothed = 0.f;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward") float GetFps() const { return FpsSmoothed; }
	/** monsters' height: each kind's lowest drawn point against the floor as it stands now (tests, the fix stage) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward") TArray<FString> MeasureMonsterHeights();

	// ---- the user's third list (docs/improvements2.txt, 2026-10-27): mistward_castle and random_dungeonmagic_level5. Every rule
	// a switch of its own, off on the other levels (RDMistward2.cpp)
	/** a trap she has seen (the Rogue) shows a red outline: its plate or rune outlined, a red ring on the floor at its reach */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") bool bTrapOutline = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") TObjectPtr<UMaterialInterface> TrapOutlineMaterial = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") TObjectPtr<UStaticMesh> TrapRingMesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") TObjectPtr<UMaterialInterface> TrapRingMaterial = nullptr;
	/** a seen trap's red glow (candelas; 0: none) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") float TrapGlowCandelas = 60.f;
	/** the inventory in tabs (weapons, armour, potions and food, crafting, magic: Q / E, LB / RB, or a click on a tab), copies of a
	 *  found weapon with the same durability (and slash) on one line, the anvil's break-down list says how many are left */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") bool bInventoryTabs = false;
	/** ten quick slots on the bar: 1 to 0 draw one, the D-pad left / right step through them; in the inventory a weapon or
	 *  spell goes into a slot with its number (the gamepad: Y into the slot the D-pad left / right chose; the mouse: right click) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") bool bQuickSlots = false;
	/** H (or the inventory's armour tab) shows or hides the worn set's helmet: the sections of its mesh her head bone moves */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") bool bHelmetToggle = false;
	/** a hero of BlockHeroes holds the right mouse button or LB to block with the shield in her hand: BlockShare more of a blow
	 *  taken, BlockSlow of her speed lost, the shield worn BlockWear times as fast */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") bool bShieldBlock = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") TArray<FName> BlockHeroes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") float BlockShare = 0.3f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") float BlockSlow = 0.5f;
	/** the list of 2026-11-07 (docs/improvements8.txt): over 0, while she blocks she walks only ahead or back, at this speed
	 *  (cm/s) whether she walks or runs (BlockSlow then unused), back at BlockBackShare of it; the stick's side turns her at
	 *  BlockTurnRate (deg/s). 0: the third list's block (BlockSlow off her speed, any way) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") float BlockMoveSpeed = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") float BlockBackShare = 0.8f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") float BlockTurnRate = 120.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") float BlockWear = 5.f;
	/** a clip and the moment of it held while she blocks (her shield raised; none: no pose) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") TMap<FName, TObjectPtr<UAnimSequenceBase>> BlockClip;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") TMap<FName, float> BlockClipTime;
	bool HeroBlocks() const { return bShieldBlock && BlockHeroes.Contains(CurrentHero); }
	/** the list of 2026-12-05, PR 3 (RDList24c.cpp): a hero of BlockHeroes2H guards with a two-handed sword drawn (no shield) on
	 *  the same keys: BlockShare2H of a blow taken off (no shield's share or wear), the sword worn BlockWear2H for each blow
	 *  guarded, the block's slow walk; the pose her AnimBP's bool Block2H when it has one, else BlockClip2H held */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") TArray<FName> BlockHeroes2H;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") float BlockShare2H = 0.45f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") float BlockWear2H = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") TMap<FName, TObjectPtr<UAnimSequenceBase>> BlockClip2H;
	bool HeroBlocks2H() const { return bShieldBlock && BlockHeroes2H.Contains(CurrentHero); }
	/** what her hero starts with is hers for good: the weapons she starts with and the shield of StartShield never break and stay
	 *  with her when she falls */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") bool bKeepStartGear = false;
	/** the armories' weapon tables carry weapons and shields of the room's tier: F takes one up, and it is gone from the table */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") bool bWeaponPickups = false;
	/** pickups taken (section, index): they stay gone */
	TSet<FIntVector> TakenPickups;
	/** what an armory table's place holds: a weapon or shield found in the set's tier, by a hash of the set and the place */
	FName PickupItemFor(FIntPoint Section, int32 Index) const;
	/** a pickup item's mesh (its first fit's weapon, or a shield's off-hand mesh) */
	UStaticMesh* PickupMeshOf(FName Item) const;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward2") int32 PickupsTaken = 0;
	/** the special rooms (ERDRoomKind::Shrine ...): a share of the rooms of a set (not the great hall, a prison, a junction),
	 *  from a stream of their own; their effects and how long a blessing or a fountain's draught lasts */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") bool bSpecialRooms = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") float SpecialRoomShare = 0.2f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") TObjectPtr<UFXSystemAsset> ShrineFx = nullptr;
	/** each fountain's glow while it has water: healing, speed, mana */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") TObjectPtr<UFXSystemAsset> HealFountainFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") TObjectPtr<UFXSystemAsset> SpeedFountainFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") TObjectPtr<UFXSystemAsset> ManaFountainFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") TObjectPtr<UFXSystemAsset> BlessFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") float BlessSeconds = 90.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") float FountainSpeed = 0.3f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") float FountainSpeedSeconds = 45.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") float FountainHeal = 0.6f;
	/** the arena's waves (each 2 + its tier monsters of the tier, Waves of them) and the vault's key (an item of kind Key) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") int32 ArenaWaves = 3;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") FName VaultKeyItem = TEXT("Vault Key");
	/** fixtures used (section, room): a shrine's blessing, a fountain's draught (once each); arenas won; vaults opened */
	TSet<FIntVector> UsedFixtures, ArenasWon, VaultsOpened;
	/** the arena going on: its set, its room, the wave, its monsters; -1 none */
	FIntPoint ArenaSection = FIntPoint::ZeroValue;
	int32 ArenaRoom = -1, ArenaWave = 0;
	TArray<TWeakObjectPtr<ARDMonster>> ArenaMonsters;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward2") int32 ArenaWavesBeaten = 0;
	/** what she has from the special rooms (tests): blessings, draughts, arenas won, vaults opened, usurpers slain */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward2") TMap<FString, int32> RoomUses;
	void TickArena(float Dt);
	/** a room of a set is shut to her (an arena fighting, a vault she has no key for) */
	bool IsRoomLocked(FIntPoint Section, int32 Room) const;
	/** list 34 (RDList34i.cpp): she asks for a locked vault's door from inside it: open for good */
	bool VaultFromInside34(class ARDSection* S, int32 Room, const FVector& From);
	/** the special rooms of the generated sets: "<section x>|<y>|<room>|<kind>|<x>|<y>|<z>|<used / won / opened>" (tests, the reel) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward2") TArray<FString> GetSpecialRoomLines() const;
	/** the pickups of the generated sets: "<section x>|<y>|<index>|<item>|<x>|<y>|<z>|<taken>" (tests, the reel) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward2") TArray<FString> GetPickupLines() const;
	/** F at a fixture (a shrine, a fountain), a pickup or a vault's door near her: what it did ("" none near) */
	FString UseSpecialNear(const FVector& From);
	FString DescribeSpecialNear(const FVector& From) const;
	/** tests: the arena of a room begun now (as if she stepped in) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward2") bool StartArena(FIntPoint Section, int32 Room);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward2") int32 GetArenaWave() const { return ArenaRoom >= 0 ? ArenaWave : -1; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward2") int32 GetArenaLeft() const;
	/** slashes (the boss's reward): the table, the heroes who put them on weapons, the pack's effects warmed up in the editor */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") bool bBossSlashes = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") TArray<FRDSlashDef> Slashes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward2") TArray<FName> SlashHeroes;
	int32 FindSlash(FName Name) const { for (int32 I = 0; I < Slashes.Num(); ++I) if (Slashes[I].Name == Name) return I; return -1; }
	bool HeroSlashes() const { return bBossSlashes && SlashHeroes.Contains(CurrentHero); }
	/** a boss slain: a slash of its tier, chosen from the session's own stream (the one given, when her hero takes slashes) */
	FName GiveBossSlash(int32 Tier, const FVector& At);
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward2") TArray<FName> SlashesGiven;
	FRandomStream SlashR;

	// ---- mistward_castle, the user's list of 2026-10-30 (docs/improvements3.txt, pipeline/unreal/875; RD/RDMistward3.cpp)
	/** monsters are harvested when they die: parts float over the corpse (a loot pile, bHarvest) until she takes them (F).
	 *  Each kill: one essence of the tiers up to its own (its own tier's EssenceOwnTier of the time, else one of the tiers
	 *  below, evenly), its family's part HarvestPartChance of the time (when the family has one in its tier), one of HarvestAny
	 *  HarvestAnyChance of the time; a boss or a usurper BossEssences essences and BossParts parts, an arena won the same.
	 *  The draws are hashes of the session seed and the count of harvests (no stream of the play's) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward3") bool bHarvest = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward3") TArray<FName> Essences;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward3") float EssenceOwnTier = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward3") TArray<FRDHarvestPart> HarvestParts;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward3") float HarvestPartChance = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward3") TArray<FName> HarvestAny;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward3") float HarvestAnyChance = 0.4f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward3") int32 BossEssences = 3;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward3") int32 BossParts = 2;
	/** the pile's light by the tier of the monster (1 to 5) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward3") TArray<FLinearColor> HarvestTints;
	/** piles harvested, and the draws made (the next harvest's hash) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward3") int32 Harvests = 0;
	int32 HarvestRolls = 0;
	/** what a monster of this kind and tier gives (Big: a boss, a usurper, an arena won), draw number Roll (tests: the
	 *  recipes a tier's monsters make possible) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward3") TArray<FName> HarvestOf(FName Kind, int32 Tier, bool bBig, int32 Roll) const;
	/** a harvest laid where a monster fell (or an arena's middle): a pile of its things, its light by the tier */
	ARDLootPile* DropHarvest(const FVector& At, const TArray<FName>& Things, int32 Tier);
	void HarvestKill(ARDMonster* Monster, bool bBig);
	/** the anvil offers a recipe only once its tier is open; a scroll's only to a hero who reads scrolls of its spell's type */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward3") bool bRecipeTiers = false;
	/** the list of 2026-11-10: the heroes who brew healing and mana potions at the anvil (empty: everyone; 914 sets the Mage and the
	 *  Martial Artist on every map of the game) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List10") TArray<FName> PotionBrewers;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List35") TArray<FName> PoisonHeroes35;          // (the list of 2026-12-31: who brews poisons and lays traps)
	/** the highest tier open (1 before any other opens; MaxTier 0: every recipe's) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward3") int32 GetHighestOpenTier() const;
	/** why the anvil does not offer it ("" when it does) */
	FString RecipeRefusal(const FRDRecipe& Rc) const;
	/** a hero reads scrolls of this type (her card's ScrollTypes) */
	bool HeroReadsScroll(ERDSpellType Type) const;
	/** rings and the torch break down at an anvil too (the breakdown table's "ring" and "torch") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward3") bool bBreakAnyGear = false;
	/** the Summoner's summons: one of Kind at her side, as strong as a monster of its own tier, tagged with the spell */
	ARDMonster* SummonKindAlly(FName Kind, FVector At, FName Spell);
	/** her allies brought by this spell, alive */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward3") int32 CountSummoned(FName Spell) const;
	/** the name of the monster a Summon spell calls, as the HUD writes it (its gallery title) */
	FString SummonTitleOf(const FRDSpellDef& S) const;
	/** the list of 2026-11-20 (item 4): of a summoning's minions standing, the one with the least share of its hit points under its
	 *  whole (none: nullptr); taken away (no corpse, no kill) */
	ARDMonster* MostHurtSummon15(FName Spell) const;
	void DismissAlly15(ARDMonster* A);
	/** a kind's title (the table's, else its name) */
	FString KindTitle15(FName Kind) const;
	/** the kinds of a summoning's minions standing (each once); none: the kind she would call */
	FString StandingTitles15(FName Spell) const;
	/** tests and reels (a card says so): tiers 2 to UpTo open now, as if each tier before had reached its share (with
	 *  bEncounters each one's boss and guarded ring are set too); how many opened */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward3") int32 DebugOpenTiers(int32 UpTo, bool bEncounters);

	// ---- mistward_castle, the user's list of 2026-10-31 (RDMistward4.cpp; pipeline/unreal/878): each a switch, off on the
	// other levels (random_dungeonmagic_level5 keeps its Escape menu, maps and HUD as they were)
	/** the Escape menu in two pages: Resume, Options, Choose another hero, Quit; Options holds the volumes, the controls hint
	 *  on or off, a resolution and a display mode (applied by Apply, kept in the game's user settings) and Back */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward4") bool bOptionsMenu = false;
	/** her allies keep apart: a summon is called to a spot nobody stands on, and they step away from each other (and from
	 *  her) as they follow her, wait and fight */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward4") bool bAllySpacing = false;
	/** the HUD lists her summoned allies by kind: how many of how many she may lead, each one's hit points */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward4") bool bSummonPanel = false;
	/** her allies are marked on the minimap and the big map (a green ring) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward4") bool bAllyMarkers = false;
	/** the upper left controls panel is shown (the Options page's switch; kept in the game's user settings) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward4") bool IsControlsHintShown() const { return bControlsShown; }
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward4") void SetControlsHintShown(bool bShow);
	/** the list of 2026-11-10: the quest window (her quests taken and ready, with their progress), on or off from the Options page */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List10") bool IsQuestWindowShown() const { return bQuestWindowShown; }
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List10") void SetQuestWindowShown(bool bShow);
	bool bQuestWindowShown = true;
	/** the list of 2026-11-10: the Save page's drop-down: the save to save over (empty: a new one by its name), and a save's name */
	UPROPERTY(BlueprintReadWrite, Category = "RandomDungeon|List10") FString SaveOverSlot;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List10") FString SaveNameOf(const FString& Slot) const;
	/** the Escape menu's page (0 the main one, 1 Options) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward4") int32 GetMenuPage() const { return MenuPage; }
	/** the resolutions the Options page offers (the common ones no larger than the screen), "1920x1080" each */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward4") TArray<FString> GetResolutionChoices() const;
	/** the list of 2026-11-30, PR 1 (RDDisplay20.cpp): the screen's own size (its EDID's, never its current mode), each mode's choices
	 *  (0 Fullscreen, 1 Windowed Fullscreen: the screen's own first, 2 Windowed), Windowed Fullscreen's chosen size (drawn and scaled up
	 *  to fill the screen: r.SecondaryScreenPercentage.GameViewport) and what the display shows now (tests: "display|mode=..|...") */
	static FIntPoint ScreenNative20();
	static TArray<FIntPoint> DisplayChoices20(int32 Mode);
	static FIntPoint BorderlessRes20();
	static void SetBorderlessRes20(FIntPoint Res);
	static float BorderlessShare20();
	static void ApplyBorderless20();
	static FString DisplayState20();
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List20") TArray<FString> GetResolutionChoicesFor20(int32 Mode) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List20") FString GetDisplay20() const { return DisplayState20(); }
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List20") static void SetBorderlessResFor20(FIntPoint Res) { SetBorderlessRes20(Res); }
	/** (a plain member, no UPROPERTY: a package may still be staged on the cook before it) */
	double DisplayReportAt20 = 0.0;
	void TickDisplayReport20();
	/** PR 2 (RDHeroTex20.cpp): -RDHeroMenuAfter=<s>, the package's run: the hero screen opened as "Choose another hero" does */
	void TickHeroMenuAfter20();
	/** PR 4 (RDTownGame.cpp): Brokenspire's stand keepers, one vendor a trade (953 vendors): its name and occupation ("" none of its own);
	 *  tests: "<trade>|<keeper index>|<def name>|<mesh>|<title>|<calling>" a stand */
	FString StallKeeperName20(int32 Trade) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List20") TArray<FString> GetStallKeepers20() const;	/** the display settings chosen on the page (not applied yet) and what Apply did ("applied", or why not) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward4") FIntPoint PendingResolution = FIntPoint::ZeroValue;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward4") int32 PendingWindowMode = 1;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward4") FString LastApplied;
	/** Apply: the chosen resolution and display mode into the game's user settings, applied and saved (in the editor saved
	 *  only: play in the editor does not own its window) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward4") bool ApplyDisplaySettings();
	/** a spot for a new ally of Radius near From: along Facing first, then round her (of each pair of ways the one toward
	 *  Prefer first, those behind Prefer last); clear of walls (a sweep from her) and of every ally standing (their capsules
	 *  and RD4AllyGap); false: none clear, OutAt the roomiest */
	bool FindAllySpot(const FVector& From, const FVector& Facing, float Radius, const AActor* Ignore, FVector& OutAt, const FVector& Prefer = FVector::ZeroVector) const;
	// ---- the list of 2026-11-20's second phase (items 2, 3, 9, 30; RDList15.cpp)
	// (each off by default, set on the maps she summons on by 934 allies (PR #94's review: the other levels, level 5's raised dead
	// among them, stay as they were))
	/** her allies stop her (and she them); they still pass each other and the monsters */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") bool bAllySolid15 = false;
	/** an ally she presses toward steps aside */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") bool bAllyYield15 = false;
	/** the arena's doors shut: her allies outside the room come in beside her */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") bool bArenaAllies15 = false;
	/** the wilds: her summons answer out there (the wilds' section, open ground) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") bool bWildSummons15 = false;
	/** the list of 2026-11-20 (item 14): a scroll her hero can read goes on the quick bar, read by it (934 quick) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") bool bQuickScrolls15 = false;
	// ---- the list of 2026-11-20's fourth phase (items 5, 6, 7, 8, 11; RDList15c.cpp), each set on the game's maps by 934 dungeon
	/** a bread oven in the start set's great hall, by its anvil (item 5) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") bool bStartOven15 = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") FName OvenPiece15 = TEXT("BreadOven");
	/** the ovens, the alchemist's and librarian's tables and the forges marked on the dungeon's maps and their key (item 6) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") bool bStationMarks15 = false;
	/** the big map zooms (item 8): the wheel, + and -, the right stick's up and down, between these */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") bool bMapZoom15 = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") float MapZoomMin15 = 0.4f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") float MapZoomMax15 = 4.f;
	/** a library's bookshelves have doors, open once searched (item 7): the leaves (934 shelves), their hinges in the piece's frame
	 *  (x in front of its middle, y each side), how far they swing */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") bool bShelfDoors15 = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") TObjectPtr<UStaticMesh> ShelfDoorL15;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") TObjectPtr<UStaticMesh> ShelfDoorR15;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") FVector2D ShelfDoorHinge15 = FVector2D(18.58f, 66.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") float ShelfDoorOpenDeg15 = 105.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") float ShelfDoorSwingSeconds15 = 0.7f;
	/** the zoom a big map's keys ask for this frame (the wheel, + and -, the right stick's up and down): its factor (1 none); the
	 *  town's and the dungeon's maps both read it */
	float ReadMapZoomInput15(APlayerController* PC, float Dt) const;
	/** a test's: "<n>|<i>:<at x>:<at y>:<yaw>:<searched>:<left yaw>:<right yaw>|..." the shelves of a set and their doors */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List15") FString GetShelfDoors15(FIntPoint Section) const;
	/** a test's: the pews of a set's chapels: "<room>|<altar x>|<altar y>|<pew x>:<pew y>:<yaw>;..." per chapel */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List15") TArray<FString> GetChapelPews15(FIntPoint Section) const;
	/** a test's: the big map as last drawn: its pixels a cm, the view's middle (x, y) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") FVector GetMapScale15() const { return FVector(MapXK, MapXVw.X, MapXVw.Y); }
	// ---- the list of 2026-11-20's fifth phase (items 10, 12, 15, 16, 17, 19; RDList15d.cpp), set by 934 items
	/** blessed rune stones (item 12): a share of rooms gets one, from a stream of its own after the other traps (their places kept) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") bool bBlessedStones15 = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") float BlessedShare15 = 0.08f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") float BlessedSeconds15 = 60.f;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List15") int32 BlessedTouched15 = 0;
	/** what she takes that is not a potion sounds as gear (Player.Loot.Gear: a thud), potions as before (item 15) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") bool bGearThud15 = false;
	/** the sound set her last taking played (a test's) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List15") FName LastLootSound15;
	/** the ankh shows only the chests and trunks not looted (item 16: not the traps) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") bool bAnkhChestsOnly15 = false;
	/** the torch and the ankh burn down while held lit (their Durability, seconds) and the repair items restore them (item 17) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") bool bLightBurn15 = false;
	/** at a teleporter the pad's right stick pressed (R3) does what G does (item 19); the prompts name the device's key */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") bool bPadTripButton15 = false;
	/** the sound set for taking these things: gear's unless every one is a potion */
	FName LootSound15(const TArray<FName>& Things) const;
	/** G, or R3 on the pad, pressed this frame (a teleporter's choice); the key's name as the prompt shows it */
	bool TripKeyPressed15(const APlayerController* PC) const;
	FString TripKeyName15() const;
	/** a test's: a pile of these things dropped at At (F takes it) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List15") bool DebugDropLoot15(FVector At, const TArray<FName>& Things);
	// ---- the list of 2026-11-20's sixth phase (items 1, 20, 21, 22; RDList15e.cpp), set on brokenspire by 934 town
	/** a pen's animals keep apart (item 1: the cows walked through each other); each pen's animals, by the pen's middle */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") bool bPenApart15 = false;
	TMap<FIntPoint, TArray<TWeakObjectPtr<class ARDTownAnimal>>> PenMates15;
	uint32 PenPrune15 = 0;
	/** a quest's "boss" goal counts Mistward Castle's tiers whose boss she has slain (item 20: one slain before the quest was taken
	 *  counts) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") bool bBossGoalCastle15 = false;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") int32 CastleBossesSlain15() const;
	/** a test's: a counter of the game set; a quest's state taken off (back to offered) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List15") void DebugSetCounter15(const FString& Key, int32 Value);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List15") void DebugForgetQuest15(FName Id);
	/** the town maps show the functional buildings' symbols and a key, not their words (item 21) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") bool bTownSymbols15 = false;
	/** the hearths burn (item 22: the kit's fireplace had flat flame cards that never moved, and its effect, P_TorchFire, drew nothing
	 *  there): HearthFx15 at each hearth's floor (once a place), the cards hidden (934 town points "Fireplace" at a copy without them;
	 *  a saved section's old ones take HearthHideMat15 in their flame slot in play) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") bool bHearth15 = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") TObjectPtr<class UNiagaraSystem> HearthFx15 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") TObjectPtr<class UMaterialInterface> HearthHideMat15 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") float HearthFxScale15 = 1.f;
	/** a hearth's fire at its floor (At), made once a place (a section laid again and a saved one's pass ask twice); the component */
	class UNiagaraComponent* SpawnHearth15(USceneComponent* Parent, const FVector& At);
	/** a test's: the hearth fires made ("x|y|z|active") within Range of At */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List15") TArray<FString> GetHearthFires15(FVector At, float Range) const;
	TArray<TWeakObjectPtr<class UNiagaraComponent>> HearthFires15;
	uint32 HearthPrune15 = 0;
	/** the wilds' hearths crackle (item 22: their fire was seen, never heard) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") bool bWildHearthSound15 = false;
	/** a test's: the hearths of the chunks within Range of At ("x|y|z" each) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List15") TArray<FString> GetWildHearths15(FVector At, float Range) const;
	/** allies brought into an arena (a test's count) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List15") int32 ArenaAlliesBrought15 = 0;
	/** the arena's allies brought in beside her; the count */
	int32 GatherAlliesInRoom15(ARDSection* S, int32 Room);
	/** an ally's section where it stands: a set of rooms, else the wilds' (open ground); in the wilds, the ground under a spot */
	void PlaceAllySection15(ARDMonster* A);
	bool WildGroundAt15(const FVector& At, float FeetZ, float Rad, float Half, FVector& OutGround) const;
	/** her allies added to a query's ignored actors (a sweep of hers that passes them: the ride's, the flash's) */
	void IgnoreAllies15(FCollisionQueryParams& Q) const;
	/** a test's: "<n>|<i>:<name>:<x>:<y>:<z>:<yields>:<open>:<foe>|..." her allies now */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List15") FString GetAllies15() const;
	/** a display setting asked on the command line (-RDApplyDisplay=<width>x<height>x<mode>, mode 0 fullscreen, 1 windowed
	 *  fullscreen, 2 windowed): set and applied as Apply does (the packaged game's check of Apply); and -RDMarkFile=<path>:
	 *  "castle|<map>|<hero>" written there (a packaged game's test knows it reached the castle) */
	void ApplyDisplayFromCommandLine();
	/** list 16's package: the command line's display waits for the movie player's loading screen to finish (it draws into the
	 *  window's back buffer on its own thread; a resize under it crashed the D3D12 render pass) */
	void TickDeferredDisplay16();
	bool bDisplayDeferred16 = false;   // (a plain member: a UPROPERTY added to the generator breaks a package staged on an earlier cook)
	/** the list of 2026-11-11: the smallest the game's window may be dragged to (a packaged game's): 960 x 540 of the screen's
	 *  pixels inside, its frame added; set by the castle's and the menu's start, after Apply, and whenever its scaling changes */
	static void ApplyWindowLimits();
	/** set it again when the window's scaling, frame or window changed (checked once a second; the menu's and the levels' ticks) */
	static void KeepWindowLimits();
	/** -RDMarkFile=<path>: where a packaged game's test reads where the game got ("castle|<map>|<hero>", "town|<name>|<hero>") */
	void WriteTestMark(const FString& Kind, const FString& Where) const;
	/** the list of 2026-11-20's eighteenth phase: the packaged game's runs of the wilds (-RDTownGo=horse, village, cavetower) */
	void TickGo15(APawn* P);
	// (the list of 2026-12-17, PR 26: -RDTownGo=biome:<name>, a package's run of a biome (RDPackage29.cpp); false and Why: refused)
	bool TickGoBiome29(APawn* P, float Now, FString& Why);
	/** the nearest landmark tower's site within Ring of the 6 km squares round a point (metres): the landmark laid, the treasure maps' landmark, the package's run */
	bool NearestTowerSite15(const FVector2D& FromM, int32 Ring, FVector2D& SiteM, double& DistM) const;
	/** the list of 2026-11-22's first phase (RDList16.cpp): -RDPerf=<file>: the frame rate measured in every city (its square and a
	 *  street) and every biome (its nearest site to Brokenspire), each settled 20 s and measured 15 s, one line a place */
	void TickPerf16(APawn* P);
	struct FPerf16Place { FString Kind, Name; FVector2D SiteM = FVector2D::ZeroVector; TArray<FVector2D> Alts; float Hour = 12.f; bool bFixed = false; FVector At = FVector::ZeroVector; float Yaw = 0.f; };
	TArray<FPerf16Place> Perf16Places;
	/** -RDPerfPlaces=<file>: an earlier run's "place|..." lines, replayed exactly (kind|name|hour as the key) */
	TMap<FString, FPerf16Place> Perf16Replay;
	FString Perf16File, Perf16Shots;
	int32 Perf16Index = -1, Perf16Stage = 0;
	float Perf16T = 0.f, Perf16Ready = 0.f;
	bool bPerf16Read = false;
	TArray<float> Perf16Frames;
	double Perf16Game = 0.0, Perf16Draw = 0.0, Perf16Rhi = 0.0, Perf16Gpu = 0.0;
	FVector Perf16From = FVector::ZeroVector, Perf16Last = FVector::ZeroVector, Perf16SecPos = FVector::ZeroVector;
	float Perf16SecT = 0.f, Perf16Turned = -10.f;
	FString Perf16Broken;
	/** the user's of 2026-12-13 (RDSquareFps.cpp): -RDSquareMap=<file>: each city's square and a band round it measured point by point
	 *  (every 6 m, four ways each), with the NPCs near each point and on screen; then the game quits */
	void TickSquareMap(APawn* P);
	/** the NPCs within RadiusCm of a point (in plan, 30 m up or down): "<total>|<crowd>|<shoppers>|<passers>|<children>|<wanderers>|<figures>|
	 *  <keepers>|<workers>|<townsfolk>|<guards>|<others>|<radius m>|<area m2>|<per 100 m2>" (rd.NpcDensity) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|SquareFps") FString GetNpcsNear(FVector At, float RadiusCm) const;
	/** every NPC the counts know, once: its place, its kind (0 crowd, 1 shopper, 2 passer, 3 child, 4 wanderer, 5 figure, 6 keeper,
	 *  7 worker, 8 townsfolk, 9 guard, 10 other), its body (null: none) */
	void ForEachNpc(TFunctionRef<void(const FVector&, int32, const UPrimitiveComponent*)> F) const;
	/** rd.NpcDensityShow's line for the HUD ("" off), made at most twice a second */
	FString NpcDensityHud() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|SquareFps") FString GetNpcDensityHud() const { return NpcDensityHud(); }
	/** the frame rate shown: the level's switch, or rd.NpcDensityShow */
	bool ShowFpsNow() const;
	mutable double NpcDensAt = -10.0;          // (PR #257's review: a float of FPlatformTime::Seconds() (2^24 s and up on Windows) steps by 2 s)
	mutable FString NpcDensLine;
	/** the list of 2026-12-07, PR 1 (RDList25a.cpp): the profile beside each -RDPerf place: "cpu25|..." (the threads, the cores, the town's
	 *  systems on the game thread) and "gpu25|..." (the GPU's passes from ProfileGPU's captures where the build has them, draw calls,
	 *  primitives, skeletal meshes drawn) lines; -RDTrace25=<dir> an Unreal Insights trace of each place's measure; -RDNoProfile25 none */
	void Perf25Begin(const FString& File, const FString& Kind, const FString& Name, float Hour, bool bStandalone = false, float Seconds = 0.f);
	void Perf25Frame();
	/** the measure's end: the cpu25 lines written; the GPU's captures asked (bGpu) */
	void Perf25End(bool bGpu);
	/** true once the gpu25 lines are written (at once with no profile or no captures) */
	bool Perf25GpuDone();
	void Perf25Abort();
	/** "perf25|run|..." once a leg: the build, the crowd's setting, what is hidden, whether ProfileGPU and the trace are there */
	void Perf25RunLine(const FString& File);
	void TickProfile25(float Dt);
	TSharedPtr<struct FRDProfile25> Profile25;
	/** the profile of the place she stands in, for Seconds, into File (884 perf25): the same lines as -RDPerf's; its state read by
	 *  GetProfile25State ("idle", "measuring", "gpu", "done") */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List25") bool StartProfile25(const FString& File, const FString& Kind, float Seconds);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List25") FString GetProfile25State() const;
	/** rd.Hide25 (-RDHide25=townsfolk,workers,crowd,anim or a number): 1 the townsfolk hidden and not ticking, 2 the square's workers the
	 *  same, 4 the crowd off (rd.Crowd24 0 while it is set), 8 the people's and crowd's skeletal meshes not ticking (their animation and
	 *  bounds frozen, still drawn) */
	void TickHide25();
	bool bHide25Read = false, bCrowdOff25 = false;
	int32 Hide25Applied = 0;
	/** "<mask>|<people>|<hidden>|<drawn>|<ticking>|<tagged hidden>|<components off>|<crowd off>|<crowd skeletal ticking>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List25") FString GetHide25State() const;
	/** the list of 2026-11-22's second phase (RDList16b.cpp): the loading cover over the game's view after a level opens, a fast travel, the map's
	 *  teleport or a respawn, until the world round her is built and the textures streamed in (at most Cover16Cap s once it is built);
	 *  rd.LoadingCover 0 turns it off (tests that picture the first seconds) */
	void ShowCover16(const FString& Why);
	void TickCover16(float Dt);
	void HideCover16(const FString& How);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List16") bool IsCoverUp16() const { return bCover16; }
	/** tests: every cover so far, "<why>|<seconds up>|<seconds after the world was built>|<how it lifted>|<textures still wanting>|<her x cm>|<her y cm>|
	 *  <frames>|<mean ms>|<steady run>|<paints>|<phases>|<seconds the world did not tick under it>|<times it stood still>|<asset compiles left>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List16") TArray<FString> GetCoverLines16() const { return Cover16Lines; }
	/** tests: the map's travel to a town by name, as the package's -RDTownGo=town: does (found first, the refusal for enemies near passed) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List16") bool TravelToTown16(const FString& Name);
	/** the list of 2026-11-26's second phase (RDList17.cpp): the moving loading screen; tests: "<paints>|<phase 0..1 of the ring's turn>|<tip index>|<seconds
	 *  since its first paint>", the widget's own counters (it paints on the movie player's thread too) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List17") static FString GetLoadingState17();
	/** (a plain member, not a UPROPERTY: the maps hold the generator, and a package staged on an earlier cook reads its saved properties
	 *  unversioned (the reel of 2026-11-18's lesson)) */
	float Cover16Cap = 8.f;
	bool bCover16 = false;
	FString Cover16Why;
	double Cover16Start = 0.0, Cover16ReadyAt = -1.0;
	int32 Cover16Steady = 0, Cover16Frames = 0;
	double Cover16FrameSum = 0.0;
	/** (2026-12-10: UE 5.9's editor ticks no play world while an asset compiles (FAssetCompilingManager holds Slate's responsive mode); a
	 *  session's first play stood still 60 to 115 s under the cover, which then lifted on its minute at its first tick back, the world never
	 *  seen built. The time the world did not tick is left out of the minute and the cap, and logged) */
	double Cover16LastTick = 0.0, Cover16Stall = 0.0, Cover16StallAtReady = 0.0;
	int32 Cover16Stalls = 0;
	float Cover16Health = -1.f;
	TSharedPtr<class SWidget> Cover16Widget;
	TArray<FString> Cover16Lines;

	// ---- mistward_castle, the list of 2026-10-31b (docs/improvements5.txt; RDMistward5.cpp, pipeline/unreal/879): each a
	// switch, off on the other levels
	/** the kinds whose def says bShoots shoot from afar (FRDMonsterDef's Ranged*): their shots fly here, strike her, her
	 *  allies (or, an ally's, the monsters) and walls */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward5") bool bMonsterRanged = false;
	/** a monster's bar shows its name and its bar only (no hit points, no marks); an arena's monsters keep their names */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward5") bool bNameOnlyBars = false;
	/** while an arena is fought there is no way out: its doors stay locked (and say so), the teleport ring and the pads do
	 *  not carry her, and she is put back inside if she leaves the room by any way */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward5") bool bArenaLock = false;
	/** an audience in the arena: townsfolk appear along its walls as it begins, the first wave comes CrowdLead seconds after,
	 *  they cheer when a wave comes and clap and cheer when a monster falls; they leave when it is won or lost */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward5") bool bArenaCrowd = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward5") TArray<TObjectPtr<USkeletalMesh>> CrowdMeshes;
	/** each crowd body's own head and hair (the list of 2026-11-10: "some of the NPC crowd in the Arena have no heads") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward5") TArray<FRDCrowdParts> CrowdParts;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward5") TObjectPtr<UAnimationAsset> CrowdIdle = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward5") TArray<TObjectPtr<UAnimationAsset>> CrowdClaps;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward5") TArray<TObjectPtr<UAnimationAsset>> CrowdCheers;
	/** the puff they appear and leave in */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward5") TObjectPtr<UFXSystemAsset> CrowdAppearFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward5") float CrowdAppearFxScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward5") int32 CrowdMax = 18;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward5") float CrowdLead = 3.f;
	/** how far in from the wall they stand, and apart (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward5") float CrowdInset = 70.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward5") float CrowdSpacing = 160.f;
	/** the audience now (tests): who stands, what each does ("idle", "clap", "cheer"), cheers and claps begun */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward5") TArray<FString> GetCrowdLines() const;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward5") int32 CrowdCheersMade = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward5") int32 CrowdClapsMade = 0;
	/** ways out of an arena refused (the ring, a pad, a door) and times she was put back */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward5") int32 ArenaEscapesRefused = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward5") int32 ArenaPutBack = 0;
	/** an arena holds her now (bArenaLock and one is fought) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward5") bool IsArenaHolding() const { return bArenaLock && ArenaRoom >= 0; }
	/** world time the first wave is due (the audience's lead; -1 none pending) */
	float ArenaWaveDue = -1.f;
	bool bArenaSheInside = false;
	int32 CrowdLastLeft = 0;
	UPROPERTY(Transient) TArray<TObjectPtr<class ARDSpectator>> Crowd;
	void CrowdAppear(ARDSection* S, int32 Room);
	void CrowdReact(bool bCheer, float Share);
	void CrowdLeave();
	/** the arena's doors say they are barred; ring and pads refuse (the message said); true when refused */
	bool RefuseArenaExit(const TCHAR* How);
	/** what F says at a door of the arena being fought ("" none near) */
	FString ArenaDoorNear(const FVector& From) const;
	void TickArenaHold(float Dt);

	/** shots in the air: from whom, where, its speed, what it does, its effect */
	struct FMonsterShot
	{
		TWeakObjectPtr<ARDMonster> From; bool bAlly = false; FVector At = FVector::ZeroVector, Vel = FVector::ZeroVector;
		float Damage = 0.f, Life = 0.f; TWeakObjectPtr<UFXSystemComponent> Fx; TObjectPtr<UFXSystemAsset> HitFx = nullptr; float FxScale = 1.f;
		FName Kind; FString Theme;
		/** the list of 2026-12-17, PR 14: its damage type (its shooter's ShotType when it left) */
		ERDDamageType Type29 = ERDDamageType::None;
		/** the final boss's lance: a mesh flying along the shot's way (its rotation from the way's, then MeshRot) */
		TWeakObjectPtr<AActor> Mesh; FQuat MeshRot = FQuat::Identity; FVector MeshPivot = FVector::ZeroVector;
	};
	TArray<FMonsterShot> MonsterShots;
	/** effects ending (a shot's trail fades, then goes) */
	TArray<TPair<TWeakObjectPtr<UFXSystemComponent>, float>> ShotFxEnding;
	void FireMonsterShot(ARDMonster* From, const FVector& Muzzle, const FVector& Aim, float Speed, float Damage, float Range, UFXSystemAsset* Fx, UFXSystemAsset* HitFx, float FxScale, const FString& Theme);
	void TickMonsterShots(float Dt);
	/** RestartPlay: the shots in the air, the audience and autoplay ended */
	void ResetMistward5();
	/** shots fired, landed on her, on her allies, on monsters (an ally's), on walls, faded at their range (tests) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward5") TMap<FString, int32> ShotStats;
	/** the last shot that struck her: its kind, its damage, the blow's damage of its kind (tests: weaker than the blow) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward5") FString LastShotOnHer;
	/** shots in the air now: "<kind>|<x>|<y>|<z>|<speed>" (tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward5") TArray<FString> GetShotLines() const;

	/** autoplay: the game plays her hero for Seconds (0: until a key of the player's): it seeks monsters and fights them
	 *  with her weapons, spells, chi and summons, drinks when hurt, opens chests, harvests, walks on to new rooms and sets;
	 *  a key, a click or a stick of the player's hands her back. From the command line (-Autoplay=<seconds>, with
	 *  -RDStartHero=<hero>) the game quits when the time is up; from the menu's AUTOPLAY it hands her back */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward5") bool bAutoplayMode = false;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward5") void StartAutoplay(float Seconds, bool bQuitAtEnd = false);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Mistward5") void StopAutoplay(const FString& Why);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward5") bool IsAutoplaying() const { return bAutoplay; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward5") float GetAutoplayLeft() const;
	/** what the pilot does now ("fight Plague Rat", "walk to room 7", "open chest", ...) and its tallies (tests, the HUD) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward5") FString AutoplayDoing;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Mistward5") TMap<FString, int32> AutoplayStats;
	/** tests: the player's keys do not take over (a test's own simulated keys would) */
	UPROPERTY(BlueprintReadWrite, Category = "RandomDungeon|Mistward5") bool bAutoplayIgnorePlayer = false;
	bool bAutoplay = false, bAutoplayQuit = false;
	float AutoplaySeconds = 0.f, AutoplayStart = 0.f, AutoplayThink = 0.f, AutoplayStuck = 0.f, AutoplayNextAct = 0.f, AutoplayUseNext = 0.f;
	/** what she heads for: 0 nothing, 1 a chest, 2 a monster (AutoplayPrey), 3 a room, 4 a way out to the next set; its key
	 *  in AutoplayRoomsBlocked (given up when she sticks on the way, a chest once reached) */
	int32 AutoplayGoalKind = 0, AutoplayGoalKey = 0;
	TWeakObjectPtr<ARDMonster> AutoplayPrey;
	FVector AutoplayLastPos = FVector::ZeroVector, AutoplayWalkFrom = FVector::ZeroVector;
	float AutoplayWalked = 0.f, AutoplayHuntNext = 0.f, AutoplayChordUntil = 0.f;
	bool bAutoplayHunting = false;
	/** monsters she found no way to (caged behind a wall, in a closed vault...): not hunted again this run */
	TSet<TWeakObjectPtr<ARDMonster>> AutoplayPreyBlocked;
	/** while any of these lives, autoplay fights only them, sees them across 40 m and takes no chest (the final boss's showcase:
	 *  him and his band; the first recording hunted another set's monsters for 80 s) */
	TArray<TWeakObjectPtr<ARDMonster>> AutoplayOnly;
	TArray<FVector> AutoplayPath;
	TWeakObjectPtr<ARDMonster> AutoplayFoe;
	TSet<FIntVector> AutoplayRoomsSeen;
	TSet<int32> AutoplayRoomsBlocked;
	FVector AutoplayGoal = FVector::ZeroVector;
	int32 AutoplayWeaponTurn = 0;
	FRandomStream AutoplayR;
	void TickAutoplay(float Dt);
	void ReadAutoplayOption();
	bool bAutoplayOptionRead = false;

	/** ceilings of more shapes and sizes: a rectangular room's ceiling is flat, raised, beamed, a sail dome, a groin vault
	 *  with ribs, a barrel vault with ribs, a cloister vault or hipped (its own stream: the layout is what it was) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward5") bool bCeilingStyles = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward5") float CeilingStyleShare = 0.8f;
	/** the ribs' and beams' materials (none: the room's wall's / ceiling's own) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward5") TObjectPtr<UMaterialInterface> CeilingRibMaterial = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward5") TObjectPtr<UMaterialInterface> CeilingBeamMaterial = nullptr;
	/** the highest a vault rises over its springing (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward5") float CeilingMaxRise = 900.f;

	// ---- mistward_castle, the list of 2026-11-01 (docs/improvements6.txt; RDMistward6.cpp, pipeline/unreal/880): each a
	// switch, on the castle only
	/** the Rogue's stealth (a hero whose DexEnergy is over 0): Q, the gamepad's LB or its quick slot hides her for her
	 *  StealthSeconds at StealthCost of her dexterity energy (back DexPerSecond); monsters lose her and no trap goes off under
	 *  her; her first blow or bolt out of it does AmbushBonus more and ends it; a speed potion fills the energy */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward6") bool bStealth = false;
	/** the heroes grow as the tiers open (the hero's HealthPerTier, SpellPowerPerTier, UnarmedPowerPerTier for each tier open
	 *  past the first), and her mana comes back as a share of her pool (ManaRegenShare) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward6") bool bTierGrowth = false;
	/** a growing summon's strength (her hero's bSummonsGrow): a monster of the open tier's hit points and blows, times this by
	 *  the tier of the summoning (1 to 5; none: 1), whatever its kind: a higher summoning stays the stronger (raised to the open
	 *  tier by its kind's own factor, a tier-1 Soldier outdid a tier-5 Spider). The factors must not fall from tier 1 to 5, or a
	 *  low summoning grown to the open tier outdoes a high one. 880 sets balance6.json's 0.8 to 1.0 (2026-11-06; at 1.2 to 1.4
	 *  she beat everything): a tier-1 Soldier at tier 1 has 40 hit points and 9 a blow, a tier-5 Spider 340 and 55 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Mistward6") TArray<float> SummonTierStrength;

	// ---- the final boss (the user's spec of 2026-11-03; RDAurorim.cpp, pipeline/unreal/889): when the last tier reaches the
	// tiers' share (TierOpenShare of its rooms explored, monsters killed, chests looted), FinalBossKind waits in a room of it she
	// has explored with FinalBossMinions of its kinds, scaled as the tier's boss; beside it a door to Brokenspire, sealed while it
	// lives. Its death: its loot (the best of the last tier's things she can use), FinalBossGold, the victory, the door open
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Final") bool bFinalBossOn = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Final") FName FinalBossKind = NAME_None;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Final") FIntPoint FinalBossMinions = FIntPoint(6, 10);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Final") int32 FinalBossGold = 2500;
	/** its size against its kind's (its health and blows are the tier's boss's: BossHealth, BossDamage, times FinalBossHealth,
	 *  FinalBossDamage) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Final") float FinalBossScale = 1.f;
	/** the dungeon boss above a tier's (the user's of 2026-11-04: "a little more challenging"): its hit points and blows over a
	 *  tier's boss's, and its lance's and light's waits (shorter under 1) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Final") float FinalBossHealth = 1.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Final") float FinalBossDamage = 1.25f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Final") float FinalBossWaitScale = 0.75f;
	/** his tactics: while more than FinalBossCloseBand of his band are within 25 m of him, he keeps FinalBossHold (cm, nearest
	 *  and farthest) from her, circling her, with his lance and his light (his band fights her); struck within FinalBossStruckHold
	 *  seconds, or his band down, he comes in to his fists, and steps round her between his blows */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Final") FVector2D FinalBossHold = FVector2D(900.f, 1300.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Final") int32 FinalBossCloseBand = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Final") float FinalBossStruckHold = 4.f;
	/** his poise: a blow makes him flinch (his punch lost, a moment's stun) at most once in this many seconds (0: every blow) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Final") float FinalBossPoise = 3.f;
	/** his band alive within 25 m of him now (TickFinal) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Final") int32 GetFinalBandNear() const { return FinalBandNear; }
	/** the balance trials (868 balance): Aurorim and his band set in room Room of set Set as the game sets him (his encounter,
	 *  his tactics, his door), whatever the tiers' share; false if he is placed already or could not be */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Final") bool DebugPlaceFinalBoss(FIntPoint Set, int32 Room);
	/** autoplay fights only him and his band (as the showcase's go: seen across 40 m, no chests); how many of them live */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Final") int32 DebugAutoplayOnlyFinal();
	/** he holds back now: his band near enough and he not struck lately (his tactics; autoplay leaves him for his band then) */
	bool FinalBossHolds(const ARDMonster* Boss) const;
	int32 FinalBandNear = 0;
	/** any of his band after her now (he notices her from farther then) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Final") bool bFinalBandFighting = false;
	/** the door: an arch (FinalDoorFrame), a grating in it while sealed (FinalDoorGate, sinking into the floor when it opens),
	 *  a light in it once open (FinalDoorFx); scaled to stand FinalDoorHeight tall */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Final") TObjectPtr<UStaticMesh> FinalDoorFrame = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Final") TObjectPtr<UStaticMesh> FinalDoorGate = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Final") TObjectPtr<UFXSystemAsset> FinalDoorFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Final") float FinalDoorHeight = 380.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Final") float FinalDoorFxScale = 0.5f;
	/** placed, slain (for the game: a counter), the door open, the reward given ("<item>|<gold>") */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Final") bool bFinalBossPlaced = false;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Final") bool bFinalBossSlain = false;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Final") FString FinalReward;
	UPROPERTY(Transient) TObjectPtr<class ARDFinalDoor> FinalDoor = nullptr;
	/** "<placed>|<slain>|<door open>|<section x>|<section y>|<room>|<band>|<boss alive>|<boss hp>|<reward>|<share done/all>" (tests) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Final") FString GetFinalBossState() const;
	/** the last tier's share now: "<rooms done>/<all>|<killed>/<all>|<looted>/<all>|<complete>" (tests) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Final") FString GetTierShareLine(int32 Tier) const;
	/** the final boss's monster (none: not placed, or gone) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Final") ARDMonster* GetFinalBoss() const;
	/** the door's actor (none before the boss is placed) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Final") class ARDFinalDoor* GetFinalDoor() const { return FinalDoor; }
	/** the light from above in the air: "<x>|<y>|<z>|<seconds left>|<radius>|<damage>", and those that fell, struck her (tests) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Final") TArray<FString> GetSkyBeamLines() const;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Final") TMap<FString, int32> SkyBeamStats;
	void CheckFinalBoss();
	bool PlaceFinalBoss();
	void OnFinalBossKilled(ARDMonster* Boss);
	void TickFinal(float Dt);
	void ResetFinal();
	/** the best of the last tier's things her hero can use: a weapon she wields, else armour she wears, else a ring */
	FName PickFinalReward() const;
	/** a beam called down: a mark at At now, the light BeamDelay seconds after */
	void QueueSkyBeam(ARDMonster* From, const FVector& At, float Delay, float Radius, float Damage, UFXSystemAsset* Fx, UFXSystemAsset* MarkFx, UFXSystemAsset* HitFx, float FxScale, float MarkScale, bool bFxUser, bool bMarkUser, bool bHitUser);
	struct FSkyBeam
	{
		TWeakObjectPtr<ARDMonster> From; FVector At = FVector::ZeroVector; float Left = 0.f, Radius = 200.f, Damage = 0.f, FxScale = 1.f; bool bFxUser = false, bHitUser = false;
		TObjectPtr<UFXSystemAsset> Fx = nullptr; TObjectPtr<UFXSystemAsset> HitFx = nullptr; TWeakObjectPtr<UFXSystemComponent> Mark;
		ERDDamageType Type29 = ERDDamageType::None;          // (the list of 2026-12-17, PR 14: its caster's BeamType)
	};
	TArray<FSkyBeam> SkyBeams;
	/** the final boss set again on the way back into the castle (placed, not slain, before she left): once a room of the tier
	 *  is seen */
	bool bFinalRestorePending = false;
	float FinalRestoreTry = 0.f;
	// ---- the final boss's showcase (a reel of the fight: RDAurorim.cpp). In the town: into the castle. In the castle: every tier
	// open (her growth), the best of everything her hero can use on her (armour, weapon, shield, a ring of each kind, the slash
	// table's last slash on the weapon, healing potions), a set of the last tier, him and his band there; once the go file is
	// there (the recording begun), autoplay fights; a while after his death (or hers) the done file is written
	/** begins it here (tests, a rehearsal in the editor: Go and Done as the command line's) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Final") void StartFinalShow(const FString& Go, const FString& Done);
	/** "<phase>|<seconds in it>|<fight seconds>|<her hp>|<her max>|<boss hp>|<band alive>|<result>|<kit>" (tests, the recorder) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Final") FString GetFinalShowState() const;
	void TickFinalShow(float RealDt);
	bool bFinalShowOn = false, bFinalShowCmdRead = false;
	int32 FinalShowPhase = 0;
	float FinalShowT = 0.f, FinalShowFightT = 0.f, FinalShowCheck = 0.f, FinalShowAggro = 0.f, FinalShowLose = 0.f;
	FIntPoint FinalShowSet = FIntPoint::ZeroValue;
	/** the showcase's room for him (the set's largest: room for his lance before his light and his fists); -1 none */
	int32 FinalShowRoom = -1;
	FString FinalShowGo, FinalShowDone, FinalShowReady, FinalShowResult, FinalShowKit, FinalShowGoLine;
	/** the fight's order and moves for the done file: her first blow on him (fight seconds, -1 none) and his band alive then,
	 *  the band's last death, her lowest hit points */
	float FinalShowFirstHitT = -1.f, FinalShowBandDoneT = -1.f, FinalShowMinHp = 0.f, FinalShowHoldS = 0.f, FinalShowBossCircleS = 0.f, FinalShowBossMaxHp = 0.f;
	int32 FinalShowBandAtHit = -1;
	/** the highest tier open (1 at the start) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward6") int32 GetOpenTier() const;
	/** what the tiers opened give her hero now: her hit points' factor, a spell's and her fists' damage factors */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward6") float TierHealthMul() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward6") float TierSpellMul() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward6") float TierOwnWeaponMul() const;
	/** her mana's factor from the tiers opened (her hero's ManaPerTier) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward6") float TierManaMul() const;
	/** her hero's summons grow with the tiers opened (bTierGrowth and the hero's bSummonsGrow) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Mistward6") bool SummonsGrow() const;
	/** a growing summon's hit points and blow for its summoning now (SummonTierStrength at the open tier), and the tier it is
	 *  then (the open tier, or its summoning's if higher: its speed, pace and ability are that tier's) */
	void SummonStrength(FName Spell, float& OutHealth, float& OutDamage, int32& OutTier) const;
	/** a weapon's damage factor from the tiers opened (a spell or chi: TierSpellMul; one of her own: TierOwnWeaponMul; a
	 *  found one 1: its damage carries its own tier) */
	float TierPowerOf(const FRDWeaponDef& W) const;
	/** mana back a second with her pool at MaxMana */
	float GetManaRegen(float MaxMana) const;
	/** a tier opened: she grows (her hit points' new top, the message) */
	void OnTierGrowth(int32 Tier);
	/** the autoplay pilot steps back from a monster close in while she fights from afar (casters, a crossbow); her next try
	 *  at stealth */
	bool bAutoplayKiting = false, bAutoplayStealthFlee = false;
	float AutoplayStealthNext = 0.f, AutoplayKiteEnd = 0.f, AutoplayKiteNext = 0.f;
	/** the final boss's fight (2026-11-04): she steps round him between her blows (the way round, when it turns), and out of
	 *  his light's mark before it falls */
	float AutoplayCircleSign = 1.f, AutoplayCircleFlip = 0.f, AutoplayCircleSeconds = 0.f;
	bool bAutoplayWasAttacking = false, bAutoplayDodging = false;

	// ---- Brokenspire (docs/brokenspire.txt; RD/RDTown*.cpp, pipeline/unreal/881-884): the starting town and the castle's
	// side of it. Each a switch: bTown on the town's map (its start section is the town: ARDSection::PlanTown), bTownLink on
	// Mistward Castle (and the town): gold, her things and the purse kept between the two (URDGameInstance), the quests'
	// counters, the way back to the town. Off on every other level.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") bool bTown = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") bool bTownLink = false;
	/** the town's name (the minimap's title, the map's plaque) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") FString TownName = TEXT("Brokenspire");
	/** where the Mistgate leads (the town's) and the way back (the castle's): maps opened with ?Hero= */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") FString CastleLevel;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") FString TownLevel;
	/** Vel Morrath (2026-11-06): the catacombs' level the holy city's cathedral opens (the town's); this dungeon level's key (a
	 *  dungeon's: empty for Mistward Castle, "vel_morrath" for the catacombs: its tiers, counters and her piles kept apart; its
	 *  name for the player is DungeonTitle) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") FString CatacombsLevel;
	/** a dungeon's own props set by its rooms' walls after their furniture (2026-11-07: The War Engine's gears, chains, ore
	 *  carts; piece names in Pieces), every ThemePropSpacing cm of wall with ThemePropChance; none: none */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") TArray<FName> ThemeProps;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") float ThemePropSpacing = 450.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") float ThemePropChance = 0.35f;
	/** each wilderness town's own dungeon level by the town's name (2026-11-07: Ashenreach's War Engine, Graymourne's sewers;
	 *  each city's script sets its own); Vel Morrath's is CatacombsLevel when it is not here */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") TMap<FString, FString> TownDungeons;
	/** Kethrys Spire's black tower: how high its round tower rises over the town's ground (cm; RDMage.cpp) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") float SpireTowerTop = 5500.f;
	/** a dungeon's own light: every light of its sets drawn this share toward this colour (0: the torches' own; 907 sets the
	 *  Black Tower's cold violet) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") FLinearColor DungeonLightTint = FLinearColor::White;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") float DungeonLightTintShare = 0.f;
	// ---- the dungeons' keys in order (the list of 2026-11-08b's third phase, RDKeys.cpp): "<dungeon key>|<level>|<town>|<title>|
	// <key item>|<map item>" from Mistward Castle (its key empty, no key or map) to Heaven; each dungeon's boss drops the next's key
	// and map, and the way into a town's dungeon is refused without its key. 905 writes it on every map (SourceArt/dungeons/chain.json)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Keys") TArray<FString> DungeonChain;
	struct FRDChainLink { FString Key, Level, Short, Town, Title; FName KeyItem, MapItem; int32 TierBase = 0, TierCap = 0; };
	/** the chain parsed (once, again when its text changes) */
	const TArray<FRDChainLink>& Chain() const;
	mutable TArray<FRDChainLink> ChainCache;
	mutable uint32 ChainHash = 0;
	int32 ChainIndexOfLevel(const FString& Level) const;
	int32 ChainIndexOfKey(const FString& Key) const;
	/** she may go down into a level: Mistward Castle and a level not in the chain always; another with its key held or once held */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Keys") bool HasDungeonKey(const FString& Level) const;
	/** what she is told at a locked way down ("" when it is not locked) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Keys") FString DungeonLockedLine(const FString& Level) const;
	/** a dungeon's key or map (kept at her death) */
	bool IsDungeonChainItem(FName Item) const;
	/** this dungeon's boss fell at At: the next dungeon's key and map lie there (once a game) */
	void DropNextDungeonKey(const FVector& At);
	/** once a second: a key or map she carries kept in the counters; out in the wilds a map's road revealed */
	void TickDungeonKeys();
	float DungeonKeysNextTick = 0.f, DungeonLockedSaidAt = -100.f;
	/** the road from one town to another and the land round the second revealed on her map; the cells revealed */
	int32 RevealRoute(const FString& From, const FString& To);
	/** the key dropped here this play ("" none; tests) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Keys") FString DungeonKeyDropped;
	/** the last way down refused for want of its key (tests) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Keys") FString DungeonLockedLevel;
	/** every way open (tests and the packaged game's runs: -RDAllKeys) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Keys") void DebugAllDungeonKeys(bool bOn);
	/** "<index>|<key>|<level>|<town>|<key item>|<open 0/1>|<key had>|<map had>|<map shown>" (tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Keys") TArray<FString> GetDungeonKeyLines() const;
	/** this level's boss fell at At (cm): the next dungeon's key and map dropped as the boss's death drops them (tests) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Keys") void DebugDropNextDungeonKey(FVector At) { DropNextDungeonKey(At); }
	/** the wilderness's tier at a point (metres; 0 with no wilds) (tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Keys") int32 GetWildTierAt(float Xm, float Ym) const;
	/** the town she is in's dungeon level (empty: none; Brokenspire's is the castle, through the Mistgate) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") FString CurrentDungeonLevel() const;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") FString DungeonKey;
	/** a counter of this dungeon's ("bossdone:2", "tier", "prisoners"): Mistward Castle's as they were, another's under its key */
	FString DungeonCounterName(const FString& N) const;
	/** the town the way out leads to, as the player reads it (the catacombs': the town she came down from) */
	FString WayBackName() const;
	/** a quest of the town she is in (Brokenspire's have no town set); the quest lines of those only, for the givers' marks */
	bool IsQuestHere(const FRDQuestDef& Q) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") TArray<FString> GetQuestLinesHere() const;
	/** the deepest tier open in one dungeon (empty key: Mistward Castle), from the state itself */
	int32 DungeonTierReached(const FString& Key) const;
	/** the town's side of a trip down into a dungeon (the autosave, her state carried, the town's state put away, the level
	 *  opened); Why is the autosave's reason and the game instance's Arrive */
	void TravelToDungeon(const FString& Level, const FString& Why);
	/** a city's way into its dungeon (Vel Morrath's cathedral stair, Ashenreach's foundry gate, Graymourne's sewer entrance):
	 *  walked into, its level opens (a test's dry run only says so) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Brokenspire") bool EnterCatacombs();
	/** the town she is in has a dungeon of its own (not Brokenspire, whose castle is the Mistgate's) */
	bool HasTownDungeon() const { return bTown && !bTownHome && !CurrentDungeonLevel().IsEmpty(); }
	/** the way down into a dungeon (Level, or the town's own when empty), she coming back at ReturnAt facing ReturnYaw (the
	 *  landmark's door; -RDTownGo: where she stands); a test's dry run only says so */
	bool DescendToCatacombs(const FVector& ReturnAt, float ReturnYaw, const FString& Level = FString());
	/** the town's people and its quests (pipeline/unreal/882 from SourceArt/brokenspire/town.json) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") TArray<FRDTownsfolkDef> Townsfolk;
	// ---- the town's life (the third list, 2026-11-02; RDTownLife.cpp; 886 fills these)
	/** the pens' animals, their kinds in turn pen by pen */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") TArray<FRDTownAnimalDef> TownAnimals;
	/** what the townsfolk hold at their work, by name ("Ladle", "Tray", "Mug", "Bowl", "Hammer") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") TMap<FName, FRDTownProp> TownProps;
	/** how far a worker's feet stand from the thing worked, by the work's clip name (the clips' own numbers, 886) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") TMap<FName, float> TownWorkReach;
	/** a cooking pot's base over its fire, a spit's rod over the ground (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") float TownPotHeight = 12.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") float TownSpitHeight = 75.f;
	/** the spit's rod and its meat (play: turned while its crank is turned) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") TObjectPtr<UStaticMesh> TownSpitRod = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") TObjectPtr<UStaticMesh> TownSpitMeat = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") TObjectPtr<class UMaterialInterface> TownSpitRodMaterial = nullptr;
	/** a round of work's time at each place (s; each townsperson draws its own range from these) and the customers a tavern
	 *  gets for its seats */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") FVector2D TownWorkSeconds = FVector2D(14.f, 40.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") float TownPatronShare = 0.7f;
	/** whose a place of work is now (claimed while it is gone to and worked), the town's animals and spits (play) */
	TArray<TWeakObjectPtr<class ARDTownsfolk>> TownWorkBy;
	UPROPERTY(Transient) TArray<TObjectPtr<class ARDTownAnimal>> TownAnimalActors;
	UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> TownSpitTurners;
	UPROPERTY(Transient) TArray<TObjectPtr<USceneComponent>> TownSpitParts;
	TArray<int32> TownSpitCrank;
	bool ClaimTownWork(int32 Work, class ARDTownsfolk* T);
	void ReleaseTownWork(int32 Work, const class ARDTownsfolk* T);
	bool IsTownWorkFree(int32 Work, const class ARDTownsfolk* T) const;
	void SpawnTownAnimals();
	void SpawnTownSpits();
	/** who does what (after SpawnTownPeople): the rounds of work, the tavern's customers and server, the animals, the spits */
	void SpawnTownLife();
	void TickTownLife(float Dt);
	/** the town's life for tests: "work|<i>|<kind>|<group>|<x>|<y>|<by>" each place, "folk|<i>|<role>|<state>|<work>|<kinds done>|<jobs>|<min s>|<max s>",
	 *  "animal|<i>|<kind>|<x>|<y>|<pen>|<state>", "spit|<i>|<turns>|<worked>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") TArray<FString> GetTownLifeLines() const;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") TArray<FRDQuestDef> Quests;
	/** the ground's material (the village's: grass, trodden earth, cobbles, lush grass by vertex colour) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") TObjectPtr<UMaterialInterface> TownGroundMaterial = nullptr;
	/** a new game's town from a seed of its own (off: the saved one, StartSeed's) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") bool bTownNewSeed = true;
	/** the Mistward Hall's guards: how many (a random number between), of tier 1 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") int32 TownGuardsMin = 5;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") int32 TownGuardsMax = 10;
	/** gold: a kill gives Min..Max times its tier, a boss BossGold times its tier more; a container holds gold one time in
	 *  ContainerGoldChance, Min..Max times its tier */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") FVector2D KillGold = FVector2D(1.f, 4.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") float BossGold = 40.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") float ContainerGoldChance = 0.45f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") FVector2D ContainerGold = FVector2D(3.f, 12.f);
	/** what the trader pays for a thing, a share of what it costs */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") float SellShare = 0.35f;
	/** the price of an item (its kind's base by the first tier it is found in) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") int32 PriceOf(FName Item) const;
	/** her purse (the game's: kept between the levels) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") int32 GetGold() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Brokenspire") void AddGold(int32 Amount, const FString& Why = FString());
	/** the highest castle tier she has opened this game (the trader's stock and the services' prices follow it) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") int32 GetGameTier() const;
	/** her things into the game instance (before another level opens) and back (when her combat component is made) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Brokenspire") void SaveCarry();
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Brokenspire") bool RestoreCarry();
	/** her state as she came into this level (her combat component's GetStateLines just after RestoreCarry; empty: nothing
	 *  carried), to set against what she left the other level with (the game instance's CarryLeftLines) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") TArray<FString> GetCarryArrivedLines() const { return CarryArrivedLines; }
	/** the summons she brought that are not at her side yet (called once she stands in the level) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") int32 GetCarrySummonsWaiting() const { return CarrySummons.Num(); }
	// (her state carried (RDCarry.cpp): the lines as she came in; her summons waiting to be called to her side, from when, until
	// when: set by her combat component's RestoreState)
	TArray<FString> CarryArrivedLines;
	TArray<FName> CarrySummons;
	TArray<float> CarrySummonShares;
	TArray<FName> CarrySummonKinds15;          // (the list of 2026-11-20: each one's kind, beside its summoning)
	float CarrySummonFrom = -1.f, CarrySummonUntil = -1.f;
	void TickCarrySummons();
	/** through the Mistgate (the town's) / back to the town (the castle's); a test's dry run only says where it would go */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Brokenspire") bool EnterCastle();
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Brokenspire") bool ReturnToTown();
	/** the showcase tour (a reel, a recording; -RDTownTour=<castle autoplay seconds> [-RDTourGo=<file>: it waits for the file]):
	 *  before the elder, his panel (a question asked), the papyrus map, a run over the town's ground to the castle and into
	 *  the Mistgate; in the castle autoplay for the seconds (the game quits after) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Brokenspire") void StartTownTour(float CastleAutoplaySeconds, const FString& GoFile = TEXT(""));
	/** "<phase>|<seconds in the phase's clock>|<path points left>|<to the Mistgate, m>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") FString GetTownTourState() const;
	UPROPERTY(BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") bool bTravelDryRun = false;
	int32 TownWoken21 = 0;
	/** the list of 2026-12-01 (RDList21l.cpp): rd.HideFx21's effects hidden by name; the effects playing by system (tests) */
	void TickHideFx21();
	/** tests (the list of 2026-12-01's floating bushes): a world point against the town round it: "<inside its wall 0/1>|<cm from the wall>|
	 *  <its tile's type>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List21") FString GetTownPointInfo21(FVector P) const;
	float HideFxT21 = 0.f; FString HideFxWas21;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List21") TArray<FString> GetFxCounts21() const;          // (tests: the Niagara components playing, by system: "fx|<system>|<n>|<within 60 m>|<active>")
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Brokenspire") FString LastTravel;
	/** tests and the reels: the town built again from Seed (0: a new one), the townspeople and guards with it, her in the square */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Brokenspire") void RebuildTown(int32 Seed);
	/** the town (tests): "<index>|<kind>|<label>|<state 0 lived, 1 burned, 2 boarded>|<x>|<y>|<door x>|<door y>|<rooms>|<boarded now>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") TArray<FString> GetTownBuildingLines() const;
	/** what stands outdoors and the services: "<kind>|<x>|<y>|<z>|<building>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") TArray<FString> GetTownSpotLines() const;
	/** the townspeople: "<index>|<role>|<name>|<title>|<x>|<y>|<z>|<walks>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") TArray<FString> GetTownsfolkLines() const;
	/** a named place of the town (world): "square", "gate", "mistgate", "castle door", "circle", "board", a spot or a building
	 *  kind ("smithy", "stash"...); false: none */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") bool GetTownPlace(const FString& What, FVector& At) const;
	/** the Mistward Hall's guards alive now */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") TArray<ARDMonster*> GetTownGuards() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") int32 GetTownGuardsPlanned() const { return TownGuardsPlanned; }
	/** the quests: "<id>|<giver>|<title>|<state: offered, taken, ready, done, later>|<progress>|<count>|<hint>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") TArray<FString> GetQuestLines() const;
	/** a quest's progress now (its counter less where it stood when taken; "tier": the highest whole) */
	int32 QuestProgress(const FRDQuestDef& Q) const;
	/** the town's panel (it pauses the game): "talk" (someone of the town: ask, quests), "store" (buy, sell), "smith" (repairs,
	 *  the anvil), "healer", "temple", "stash" (her storage), "circle" (the teleport circle), "board" (the quest board) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Brokenspire") bool OpenTownPanel(FName Kind, int32 Who = -1);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Brokenspire") void CloseTownPanel();
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") bool IsTownPanelOpen() const { return !TownPanel.IsNone(); }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") FName GetTownPanel() const { return TownPanel; }
	/** the panel's lines: "<action>|<label>|<tag>|<1 can be done>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") TArray<FString> GetTownPanelLines() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") FString GetTownPanelText() const { return TownBody; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") FString GetTownNote() const { return TownNote; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") int32 GetTownCursor() const { return TownCursor; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") int32 GetTownTab() const { return TownTab; }
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Brokenspire") void MoveTownCursor(int32 Step);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Brokenspire") void SetTownTab(int32 Tab);
	/** does the line under the cursor (or Line): false when it cannot be done (its note says why) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Brokenspire") bool ActivateTownEntry(int32 Line = -1);
	/** the nearest townsperson of a role (tests; -1 none) and F at them */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") int32 FindTownsfolk(ERDTownRole InRole) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") class ARDTownsfolk* GetTownsfolk(int32 Index) const { return TownPeople.IsValidIndex(Index) ? TownPeople[Index].Get() : nullptr; }
	/** what she heard last from someone of the town (who|line) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Brokenspire") FString LastBark;
	/** F passing over the townsfolk asleep who only talk (PR #41's review: one asleep by the smithy's forge took F from it) */
	mutable bool bTownSkipSleepers = false;
	/** the town panel's rows as the HUD drew them (the mouse reads them) */
	TArray<FBox2D> TownRowBoxes;
	TArray<FBox2D> TownTabBoxes;
	/** the town panel's cursor held down (W / S, the D-pad, the left stick): its way and when it steps next (real time) */
	int32 TownRepeatDir = 0;
	double TownRepeatAt = 0.0;
	/** the list of 2026-11-08b: the storage's use held down stores (or takes back) the same thing again: what (its act and the
	 *  thing's name, empty when nothing is held) and when next (real time) */
	FName TownHoldAct;
	FString TownHoldThing;
	double TownHoldAt = 0.0;
	/** the thing a storage line stores or takes back ("" for a found weapon, which does not stack) */
	FString TownLineThing(int32 Line) const;
	/** what decides which stored things stack on one line: the thing's name, and its wear where it wears ("" out of range) */
	FString StashKey(int32 Index) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") int32 GetTownHoldUses() const { return TownHoldUses; }
	int32 TownHoldUses = 0;
	/** the list of 2026-11-07 (RDTown8.cpp): her blow meets the barracks' dummies in its reach and arc (they rock; the sound and
	 *  the blow's number over them); a bolt's trace that hit one's mesh. TownDummyHits counts them (tests) */
	int32 HitTownDummiesInArc(const FVector& L, const FVector& Fw, float Reach, float MinCos, float Strength, FName Sound, float Dmg);
	bool HitTownDummyByComponent(const class UPrimitiveComponent* C, const FVector& From, float Strength, FName Sound, float Dmg);
	/** every town section's dummies (kind|x|y|z|hits|lean deg|radius|height) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") TArray<FString> GetTownDummyLines() const;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Brokenspire") int32 TownDummyHits = 0;
	/** her talk's partner (the townsperson's index) */
	int32 TownWho = -1;
	struct FTownLine { FString Label, Tag, Detail; FName Act; FString Arg; bool bOn = true; };
	TArray<FTownLine> TownLines;
	FString TownTitle, TownSub, TownBody, TownNote;
	float TownNoteTime = -100.f;

	// ---- Brokenspire's day and night (RDTownDay.cpp; the user's of 2026-11-02): a full day in DayLengthSeconds of play in the
	// town; the sun (the level's atmosphere sun) and a moon made in play cross the sky, the sky light, the fog's light and the
	// exposure follow the daylight
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") bool bDayNight = false;
	/** damage from a fall (the third list of 2026-11-02; 886 sets it on Brokenspire and the castle): none up to FallSafeHeight
	 *  (cm, the top of the fall to where she lands), then a share of her hit points, all of them at FallLethalHeight */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") bool bFallDamage = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") float FallSafeHeight = 450.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") float FallLethalHeight = 1500.f;
	// (an hour since the third list of 2026-11-02: "the day/night cycle should last one hour, not half an hour"; 886 sets it)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") float DayLengthSeconds = 3600.f;
	/** a new game's first hour in the town (-RDTownHour=<h> another, for a reel) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") float TownStartHour = 8.f;
	/** the sun's height at noon (degrees) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") float DayMaxSunElevation = 62.f;
	/** the moon's light (lux), the sky light's share at night, the exposure's bias added at night (stops) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") float MoonLux = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") float NightSkyShare = 0.08f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") float NightExposureBias = -1.2f;
	/** the town's hour (0-24) and day; set it (tests, reels) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") float GetTownHour() const { return TownHour; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") int32 GetTownDay() const { return TownDay; }
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Brokenspire") void SetTownHour(float Hour);
	/** "HH:MM" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") FString GetTownClock() const;
	/** "<day>|<hour>|<sun elevation>|<daylight 0-1>|<sun lux>|<moon lux>|<sky light>|<exposure bias>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") FString GetDayNightState() const;
	float TownHour = 8.f, DayLight = 1.f;
	int32 TownDay = 1;
	void BeginDayNight();
	void TickDayNight(float Dt);
	/** the list of 2026-11-08b: rd.GameSpeed put on the world when it changes (every level); what was put last */
	void TickGameSpeed();
	float GameSpeedApplied = 1.f;
	void ApplyDayNight();
	UPROPERTY(Transient) TObjectPtr<class UDirectionalLightComponent> DaySun;
	UPROPERTY(Transient) TObjectPtr<class UDirectionalLightComponent> DayMoon;
	UPROPERTY(Transient) TObjectPtr<class USkyLightComponent> DaySky;
	UPROPERTY(Transient) TObjectPtr<class UExponentialHeightFogComponent> DayFog;
	UPROPERTY(Transient) TObjectPtr<class APostProcessVolume> DayPost;
	float DaySunLux = 7.5f, DaySkyLight = 1.f, DayBias = 0.f, DayApplyT = 0.f;
	/** the level's own share of the sun's light that Lumen bounces and the fog scatters (rd.SunLow31, RDTownDay.cpp), and the share last put on the surfaces */
	float DaySunIndirect31 = 1.f, DaySunScatter31 = 1.f, DaySunSurface31 = 1.f;
	bool bDayBaseRead = false;
	UPROPERTY(Transient) TObjectPtr<class UDirectionalLightComponent> DayMoonKept;
	FLinearColor DaySunColor = FLinearColor::White, DayFogLight = FLinearColor::White, DayFogSky31 = FLinearColor::White;

	// ---- the user's list of 2026-11-04 (docs/improvements7.txt; RDTown7.cpp, RDSky.cpp, RDWildLife.cpp; 890 sets them)
	/** the town: a street's cobbles half as wide as this (cm: "at most 3 people wide"), the open ground's rise and fall (cm), how
	 *  far the portcullis lifts (cm), what a garden's crops give (by the crop's kind: Town.Crop1..6), the reach of F at a
	 *  garden, an oven, a table's food */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire7") float TownCobbleHalfWidth = 130.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire7") float TownLiftAmp = 140.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire7") float TownPortcullisLift = 275.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire7") TArray<FName> TownCropItems;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire7") float TownThingReach = 230.f;
	/** a garden harvested grows again after this many of the town's days */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire7") int32 GardenRegrowDays = 1;
	/** the sky: clouds (a volumetric cloud material of the engine's, its coverage from the weather), the stars (a dome), the
	 *  moon (a disc far off), the height fog kept off the sky beyond this distance (cm: it had covered the whole sky in grey) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sky") bool bSky7 = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sky") TObjectPtr<UMaterialInterface> SkyCloudMaterial = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sky") TObjectPtr<UMaterialInterface> SkyHighCloudMaterial = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sky") TObjectPtr<UMaterialInterface> SkyStarsMaterial = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sky") TObjectPtr<UMaterialInterface> SkyMoonMaterial = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sky") TObjectPtr<UStaticMesh> SkyDomeMesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sky") TObjectPtr<UStaticMesh> SkyQuadMesh = nullptr;
	/** what is farther than this (cm) gets no height fog: the sky itself (the fog's colour hid it, 2026-11-04). The list of
	 *  2026-11-07: at 6 km the clouds overhead (1.6 km up) were fogged and those past 6 km, below 15 degrees, were not: "a
	 *  giant circle of white ... not continuous with the rest of the sky". 1000 km: every cloud and the land fogged by their
	 *  distance, the sky's own pixels (at no distance) left clear */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sky") float FogSkyCutoff = 1.0e8f;
	/** the cloud material's Cloud_GlobalCoverage at a clear sky and at an overcast one */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sky") FVector2D SkyCoverRange = FVector2D(0.1f, 1.f);
	/** weather: rain and snow round her camera, wind (blowing leaves, the grass's sway through WindCollection's "Strength"),
	 *  how long a weather lasts (s) */
	/** the rain and snow of our own (the packs' rain did not show): a field of thin planes round her camera, falling in their
	 *  material (890's M_RD_Drops: the drops move by its world position offset, wrapped in the field's height) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sky") TObjectPtr<UStaticMesh> DropMesh = nullptr;
	/** the list of 2026-11-07: a rain streak's length and width as the drop plane's scale (100 cm a unit) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sky") FVector2D RainStreak = FVector2D(0.26f, 0.009f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sky") TObjectPtr<UMaterialInterface> RainDropMaterial = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sky") TObjectPtr<UMaterialInterface> SnowDropMaterial = nullptr;
	UPROPERTY(Transient) TObjectPtr<class UHierarchicalInstancedStaticMeshComponent> RainDrops;
	UPROPERTY(Transient) TObjectPtr<class UHierarchicalInstancedStaticMeshComponent> SnowDrops;
	UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> RainDropMID;
	UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> SnowDropMID;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sky") TObjectPtr<UNiagaraSystem> RainFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sky") TObjectPtr<UNiagaraSystem> SnowFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sky") TObjectPtr<UNiagaraSystem> WindFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sky") TObjectPtr<class UMaterialParameterCollection> WindCollection = nullptr;
	// ---- the list of 2026-12-14's PR 8 (RDList28f.cpp, 977 wind, rd.WildWind28): the wind in the wilds' trees and tall grasses
	/** every material of the dressed biomes' plants that sways (977 wind's copies, the packs' own wind it drives, 890's grass): a component
	 *  of the wilds with one of them is tagged rdw_wind28 and given the WPO distance and the shadow cache's rule */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TArray<TObjectPtr<UMaterialInterface>> WildWindMats28;
	/** the packs' own wind (their parameter collections) driven from the sky's wind: each with "<intensity parameter>|<its default>|<direction
	 *  parameter or ->" in WildWindPackParams28 at the same index */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TArray<TObjectPtr<class UMaterialParameterCollection>> WildWindPackMpcs28;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TArray<FString> WildWindPackParams28;
	/** a pack's intensity is its default x the sky's wind / WildWindPackRef28, at most x WildWindPackMax28 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") float WildWindPackRef28 = 0.3f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") float WildWindPackMax28 = 3.f;
	TSet<const UMaterialInterface*> WildWindSet28;
	int32 WildWindSetNum28 = -1;
	float WildWindAppliedSwitch28 = -1.f;
	int32 WildWindAppliedDist28 = -1, WildWindAppliedShadow28 = -1;
	float WildWindLast28 = 0.f;
	/** a wild plants' component given its wind before it is registered: tagged rdw_wind28 when a material of its sways, its offset off past
	 *  rd.WildWindDist28 and off at rd.WildWind28 0, its shadow cached by rd.WildWindShadow28; true when it sways */
	bool WildWindComp28(class UHierarchicalInstancedStaticMeshComponent* H);
	/** the sky's wind (ApplySky7, four times a second) onto the collection's Sway28 and Dir28 and the packs' own collections; the switches'
	 *  changes onto every chunk's swaying components */
	void ApplyWildWind28(float Wind);
	/** tests: "<switch>|<dist m>|<shadow rule>|<materials>|<packs>|<components swaying>|<with offset on>|<wind>|<sway28>|<pack values ;-joined>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List28") FString GetWildWind28Info() const;
	/** tests: each chunk component within MaxM of her that sways: "<mesh>|<materials ,-joined>|<offset on 0/1>|<disable distance cm>|<shadow rule>|<instances>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List28") TArray<FString> GetWildWind28Lines(float MaxM) const;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sky") FVector2D WeatherSeconds = FVector2D(240.f, 540.f);
	/** the birds in the sky and the insects round her (the list's "birds of different sizes and types", "animals and insects
	 *  that are appropriate for that biome") and the wild animals that flee */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sky") TArray<FRDWildSwarm> WildSwarms;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TArray<FRDWildFauna> WildFauna;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") int32 WildAnimalsMax = 10;
	/** music: a new track after a while of its own (s; the list's "after 5-10 minutes, the music should change to another
	 *  appropriate song for the scene"); the scene's set: Music.Town, Music.TownNight, Music.Wild, Music.WildNight (else
	 *  Music.Explore) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sound") FVector2D MusicRotateSeconds = FVector2D(300.f, 600.f);
	// the sky and weather's state (RDSky.cpp)
	void BeginSky7();
	/** the high clouds' height, tile and wind (the volumetric clouds' CloudWind, else +X) into their material */
	void ApplySkyHighLayer();
	void TickSky7(float Dt, APlayerController* PC);
	/** the weathers' turn's weights where she is (the regions' own: the cold lands' whiteout, the dry lands' dust, the moors' fog) */
	void WeatherWeights(bool bDry, bool bWhiteLand, bool bDustLand, bool bMoorLand, float* Wt) const;
	bool SkyMoorLand = false, SkyDryLand = false, SkyWhiteLand = false, SkyDustLand = false;
	/** the list of 2026-12-14, PR 4: in the jungles the rain and the storms come 1.6 times as often (WeatherWeights reads it; set in
	 *  TickSky7 before the pick) */
	bool SkyWetLand28 = false;
	/** the turn's next weather from a hash (TickSky7; CountWeatherPicksHere runs it for the test) */
	int32 PickWeather(uint32 H, int32 Current, bool bDry, bool bWhiteLand, bool bDustLand, bool bMoorLand) const;
	/** (the fourth phase's test) "clear:412|fair:...": N turns of the weather's own pick where she stands, how often each came */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild13") FString CountWeatherPicksHere(int32 N) const;
	void ApplySky7();
	UPROPERTY(Transient) TObjectPtr<class UVolumetricCloudComponent> SkyClouds;
	UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> SkyCloudMID;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> SkyHigh;
	UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> SkyHighMID;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> SkyStars;
	UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> SkyStarsMID;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> SkyMoon;
	UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> SkyMoonMID;
	UPROPERTY(Transient) TObjectPtr<class UNiagaraComponent> WeatherRain;
	UPROPERTY(Transient) TObjectPtr<class UNiagaraComponent> WeatherSnow;
	UPROPERTY(Transient) TObjectPtr<class UNiagaraComponent> WeatherWind;
	UPROPERTY(Transient) TObjectPtr<class UAudioComponent> WeatherRainSound;
	UPROPERTY(Transient) TObjectPtr<class UAudioComponent> WeatherWindSound;
	/** 0 clear, 1 fair, 2 cloudy, 3 overcast, 4 rain, 5 storm, 6 snow, 7 fog, 8 cloudless (no cloud layer at all: rd.Weather
	 *  only, the rotation never picks it) */
	int32 Weather = 1, WeatherChanges = 0;
	/** the cloud layer hidden for cloudless weather (its visibility is set only when this changes) */
	bool bSkyCloudless = false;
	float WeatherUntil = 0.f, SkyCover = 0.25f, SkyCoverWant = 0.25f, SkyRain = 0.f, SkyRainWant = 0.f, SkyWind = 0.2f, SkyWindWant = 0.2f, SkyFog = 0.f, SkyFogWant = 0.f, SkyApplyT = 0.f, SkyTime = 0.f;
	bool bSkyCold = false, bSkySnowing = false;
	float DayFogDensity = 0.02f, DayFogStart = 0.f, DaySkyLightBase = 1.f;
	/** Graymourne's fog (2026-11-07): 0 away from it, 1 within 700 m of its middle; the day's fog density is raised by
	 *  PortFogBoost times it, and its start (the wilds' 250 m, which left the whole town clear) drawn in to PortFogStart (cm) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Wild") float PortFog = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") float PortFogBoost = 8.f;
	/** the list of 2026-12-24, PR 9 (RDSky.cpp, rd.CityHaze31): Ashenreach's smoke round her, 0 to 1, its share of the fog's density and its brown */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List31") float CityHaze31 = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List31") float CityHazeBoost31 = 4.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List31") FLinearColor CityHazeTint31 = FLinearColor(1.15f, 0.76f, 0.44f);
	/** Kethrys Spire's: the haze there is 0.45 at most, so the tint is strong */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List31") FLinearColor CityHazeTintMage31 = FLinearColor(0.45f, 0.72f, 1.5f);
	int32 CityHazePlan31 = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") float PortFogStart = 500.f;
	/** the weather now (tests, reels) and a weather set (tests): see Weather */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Sky") FString GetSkyState() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Sky") void SetWeather(int32 Kind, bool bAtOnce);
	static FString WeatherName(int32 Kind);
	/** the weathers (RDSky.cpp's looks and names): the rotation picks among the first NumRotationWeathers; cloudless, the last,
	 *  only by rd.Weather (one count for every table and the console, PR #45's review) */
	static constexpr int32 NumWeathers = 11;
	static constexpr int32 NumRotationWeathers = 10;
	static constexpr int32 WeatherCloudless = 10;
	/** the list of 2026-11-14: a whiteout (snow so thick the world goes white: the cold steppes, the tundra, the arctic, the glaciers,
	 *  the peaks) and a dust storm (the savannahs, the cold steppes, the burned plain, the canyons and mesas), chosen by her region */
	static constexpr int32 WeatherWhiteout = 8;
	static constexpr int32 WeatherDust = 9;
	/** the fog's tint, eased toward the weather's (a whiteout's white, a dust storm's brown) */
	FLinearColor SkyFogTint = FLinearColor::White, SkyFogTintWant = FLinearColor::White;
	/** the list of 2026-11-10 (RDSkyFar.cpp): the far land round her in the wilds, a ring from 0.85 to 80 km of the world model's
	 *  heights and colours under the fog (the horizon's dark strip, 884 sky10); its material (914), how far she goes before it is
	 *  made again (m), how far under the ground it sits (cm), the water's colour; tests: GetFarLandState "made|shown|x|y|ms|builds" */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sky") TObjectPtr<UMaterialInterface> FarLandMaterial;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sky") float FarLandRebuildM = 150.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sky") float FarLandSink = 400.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sky") FLinearColor FarWaterColor = FLinearColor(0.035f, 0.06f, 0.08f);
	/** (2026-11-10: "if it's distant land, it should be textured the same way it would be textured when approached and
	 *  generated") the far land drawn as the chunks draw the ground: WildGroundMaterial with the chunks' vertex data (the colour
	 *  with rock and snow by its slope, the fields, sand, mud, roads), its normals from its heights, its water in the
	 *  chunks' water materials (its lava only the ground's colour: a far quad is kilometres across); off: FarLandMaterial's flat colour as before. Its forests have no trees: their ground is darkened
	 *  toward FarForestColor by the canopy (times FarForestShare), as a forest's crowns read from afar */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sky") bool bFarLandAsGround = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sky") FLinearColor FarForestColor = FLinearColor(0.022f, 0.045f, 0.018f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sky") float FarForestShare = 0.7f;
	int32 FarLandWaterQuads = 0;
	/** the haze over the far land (2026-11-10: the far land 20 to 80 km off took the height fog's own colour, a fixed daylight
	 *  grey, and read as a white strip under the sky, brightest at sunset; 884 horizonprobe measured the land against the sky
	 *  over it). In the wilds' clear air the fog's opacity is capped at FogClearMaxOpacity (the sky atmosphere's own aerial
	 *  perspective, which follows the hour, is the distance's haze), rising to the level's own cap as the weather's fog and
	 *  the port's thicken; FogMaxOpacityWant >= 0 sets it outright (tests). With the sun low the fog's colour dims toward
	 *  FogLowSunShare of the sun's low colour, as the sky by the horizon does (noon's and night's are unchanged) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sky") float FogClearMaxOpacity = 0.12f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sky") float FogLowSunShare = 0.35f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sky") float FogMaxOpacityWant = -1.f;
	float DayFogMax = -1.f;
	/** what the haze is now (tests): "<fog max opacity>|<fog colour r,g,b>|<the level's own cap>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Sky") FString GetHazeState() const;
	/** how far the volumetric clouds are traced (km; the engine's 50 left them ending short of the horizon) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sky") float SkyCloudTraceKm = 160.f;
	/** the high clouds (2026-11-10, the shipping game: "a disc in the sky that rotates faster than the sky closer to the horizon"):
	 *  no longer a dome turned about the zenith but a flat layer this high (cm), drifting in a straight line along the volumetric
	 *  clouds' wind (their CloudWind) at this speed (cm/s, times 0.4 + the wind), its texture repeating across this (cm: the
	 *  drift is wrapped at it: 890's noise repeats there) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sky") float SkyHighHeight = 900000.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sky") float SkyHighSpeed = 2500.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sky") float SkyHighTileCm = 2.4e7f;
	double SkyHighDrift = 0.0;
	FVector2D SkyHighWindDir = FVector2D(1.f, 0.f);
	/** the list of 2026-11-10: the castle's inside stair as a stone stair against a wall (E:\temp\stonestairway.jpg): a solid block
	 *  for each step on a coursed wall stepping up under them (RDTownPlan.cpp's CastleStairBuild); the blocks' and the wall's materials
	 *  (914's; none: the stretched wall pieces of before), each one's centimetres a texture repeat */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Town") TObjectPtr<UMaterialInterface> StairBlockMaterial;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Town") TObjectPtr<UMaterialInterface> StairWallMaterial;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Town") float StairBlockUVCm = 120.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Town") float StairWallUVCm = 330.f;
	UPROPERTY(Transient) TObjectPtr<class UProceduralMeshComponent> FarLand;
	FVector2D FarLandAt = FVector2D::ZeroVector;
	int32 FarLandBuilds = 0; float FarLandBuildMs = 0.f;
	void TickFarLand(const FVector& Cam);
	/** the list of 2026-11-22's third phase: the far land computed on a worker (its samples and arrays), only swapped in on the game
	 *  thread (FarLandBuildMs is the swap's time now, FarLandComputeMs the worker's) */
	TSharedPtr<struct FRDFarLandJob, ESPMode::ThreadSafe> FarJob16;
	float FarLandComputeMs = 0.f;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Sky") FString GetFarLandState() const;
	/** the list of 2026-11-10 (RDConsoleCmds.cpp): the weather now (0-7), and whether rd.Weather holds it (no change by itself) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Sky") int32 GetWeather() const { return Weather; }
	UPROPERTY(BlueprintReadWrite, Category = "RandomDungeon|Sky") bool bWeatherHeld = false;
	/** rd.GoTo: out to a major city (the wilds' fast travel at once; from a dungeon back to Brokenspire first) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") bool ConsoleGoTo(const FString& City);
	/** a fast travel that nothing refuses (rd.GoTo, for testing) */
	bool bTravelForced = false;
	/** tests: the wilderness's next encounter is of this kind (a roaming kind's name), at the director's next second, whatever is near */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") void ForceWildEncounter(FName Kind) { ForcedEncounterKind = Kind; }
	FName ForcedEncounterKind;
	// the showcase pilot of the list of 2026-11-04 (RDShow7.cpp): -RDShow7 in the game, StartShow7 in play (a rehearsal; Go
	// empty: at once)
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Show7") void StartShow7(const FString& Go, const FString& Done);
	/** "<on>|<beat>|<time in it>|<log>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Show7") FString GetShow7State() const;
	void TickShow7(float RealDt, APlayerController* PC);
	FString Show7Go, Show7Done, Show7Ready;
	TArray<FString> Show7Log;
	int32 Show7Beat = -1, Show7Step = 0;
	float Show7T = 0.f, Show7Aggro = 0.f, Show7Yaw = 0.f;
	bool bShow7On = false, bShow7Going = false;
	FVector Show7A = FVector::ZeroVector, Show7B = FVector::ZeroVector;
	/** the showcase's save's slot, and a save of that name the player had (put back at the end) */
	FString Show7SaveSlot;
	UPROPERTY(Transient) TObjectPtr<class USaveGame> Show7KeptSave;
	// the reel of 2026-11-18 (RDReel15.cpp): the six towns, a hero each; each hero at tier 3 in the castle; each in an encounter
	// in the wilds. -RDReel15 in the game, StartReel15 in play (a rehearsal; Go empty: at once; bShots: a picture a scene)
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Reel15") void StartReel15(const FString& Go, const FString& Done, bool bShots, int32 FromStage = 0);
	/** "<on>|<stage>|<step>|<time in it>|<rescues>|<the timeline's last line>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Reel15") FString GetReel15State() const;
	void TickReel15(float RealDt);
	void Reel15Mark(const FString& What);
	void Reel15Scene(const FString& Name, const FString& Title, const FString& Line, const FString& Say);
	void Reel15End();
	void Reel15Shot(const FString& Name);
	void Reel15Switch(int32 K);
	FString Reel15Kit(int32 K, int32 Part);
	void Reel15Camera(float Dt, float Pitch);
	/** the scene's caption, drawn at the top of the screen (ARDHUD::DrawReelCaption); no UPROPERTY: a package staged on an
	 *  earlier cook (-SkipCook) reads the generator's properties unversioned, and a new one made it crash at its start) */
	FString ReelCaptionTitle, ReelCaptionLine;
	int32 Reel15Sub = 0;
	float Reel15T = 0.f, Reel15Ready = 0.f, Reel15Aggro = -1.f, Reel15Lose = -1.f, Reel15Down = -1.f, Reel15Yaw = 0.f;
	bool bReel15Travel = false, bReel15Set = false;
	FVector Reel15A = FVector::ZeroVector, Reel15B = FVector::ZeroVector;
	TArray<FVector> Reel15Path;
	TArray<int32> Reel15Rooms;
	TArray<TWeakObjectPtr<ARDMonster>> Reel15Foes;
	FString Reel15SceneName;
	TSet<FString> Reel15Biomes;
	// the swarms and birds round her, the wild animals (RDWildLife.cpp)
	void TickWildLife(float Dt, const FVector& Her);
	struct FRDSwarmInst { int32 Def = -1; TWeakObjectPtr<class UNiagaraComponent> C; FVector At = FVector::ZeroVector; };
	TArray<FRDSwarmInst> SwarmInsts;
	UPROPERTY(Transient) TArray<TObjectPtr<class ARDWildAnimal>> WildAnimals;
	float WildLifeT = 0.f;
	int32 AnimalsSpawned = 0, AnimalsFled = 0, SwarmsSpawned = 0;
	/** "animal|<kind>|<x>|<y>|<z>|<state>|<flee cm>|<fled times>", "swarm|<name>|<x>|<y>|<z>|<layer>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild") TArray<FString> GetWildLifeLines() const;
	/** tests: an animal of a kind put at a point (it stands there) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") class ARDWildAnimal* SpawnWildAnimalAt(FName Kind, FVector At);
	/** the list of 2026-11-07 (RDWildLife.cpp): an animal killed (its things dropped as a harvest, its kind's place kept empty
	 *  WildAnimalRespawnSeconds before another comes, the body gone after WildCorpseSeconds); her blow's animals in its reach
	 *  and arc; the first animal on a bolt's way this frame (its share of the way, where it met it) */
	void OnWildAnimalKilled(class ARDWildAnimal* A);
	int32 HitWildAnimalsInArc(const FVector& L, const FVector& Fw, float Reach, float MinCos, float Dmg, FName Sound);
	class ARDWildAnimal* WildAnimalOnSegment(const FVector& A, const FVector& B, float Pad, float& OutT, FVector& OutAt) const;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") float WildAnimalRespawnSeconds = 120.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") float WildCorpseSeconds = 90.f;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Wild") int32 AnimalsKilled = 0;
	/** a killed kind's place empty until then (its WildFauna index, the game time it may come again) */
	TArray<TPair<int32, float>> AnimalRespawns;
	/** what the last killed animal gave (tests) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Wild") TArray<FName> LastAnimalDrops;
	/** the town's list (RDTown7.cpp): a garden harvested, the oven's crafting, a table's food taken */
	bool TownHarvestGarden(ARDSection* S, int32 Garden);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire7") bool IsGardenRipe(int32 Garden) const;
	/** music's scene (RDDungeonGenerator.cpp): the set the wandering music plays now, when it changes next */
	FName MusicSceneKey;
	float MusicRotateAt = -1.f, MusicPendingAt = -1.f;
	/** the list of 2026-12-25, PR 17: the land her music is of */
	FString MusicLand32; float MusicLandAt32 = -1.f, MusicLandSince32 = -1.f;
	void TickMusicLand32();
	int32 MusicRotations = 0;
	FName MusicSceneFor() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Sound") FString GetMusicScene() const { return FString::Printf(TEXT("%s|%d|%.0f"), *MusicSceneKey.ToString(), MusicRotations, MusicRotateAt); }
	/** tests: the next track at once (as its time would) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Sound") void RotateMusicNow() { MusicRotateAt = 0.f; }

	// ---- the town's lit buildings (the user's of 2026-11-02: "when a building has someone in it, it should have a torch lit,
	// unless the NPC is sleeping"): each building's torches and their flames burn while someone awake is inside it (the
	// castle's always); checked once a second
	void TickTownLights(float Dt);
	/** "<building>|<kind>|<lit 0/1>|<lights>|<awake inside>|<asleep inside>" for every building with lights */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") TArray<FString> GetTownLightLines() const;
	TMap<int32, TArray<TWeakObjectPtr<USceneComponent>>> TownBldLights;
	TMap<int32, bool> TownBldLit;
	TMap<int32, FIntPoint> TownBldPeople;                 // (awake, asleep inside: as last counted)
	TWeakObjectPtr<ARDSection> TownLightsFor;
	float TownLightsT = 0.f;

	// ---- Brokenspire's runtime (RDTownGame.cpp)
	void BeginTownPlay();
	void AfterTownBuilt();
	void TickTown(float Dt, APlayerController* PC);
	void TickTownPanel(APlayerController* PC);
	void BuildTownLines();
	/** F in the town: someone near, a service, the gate, a boarded door (""; nothing of the town's) */
	FString TownInteract(const FVector& From);
	FString TownDescribe(const FVector& From) const;
	/** the list of 2026-11-04's things of the town (RDTown7.cpp): a table's food, a garden, an oven, the gate's levers */
	FString TownThingInteract(const FVector& From);
	FString TownThingDescribe(const FVector& From) const;
	/** the list of 2026-11-10: food on the prep tables of the castle and the game's other dungeons (914 sets it with the bare table
	 *  and the town's food pieces): laid in every set as in a town, taken with F into her pack */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List10") bool bTableFood = false;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List10") int32 TableFoodTaken = 0;
	const ARDSection* TableFoodNear(const FVector& From, int32& OutIndex) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List10") FString TableFoodDescribe(const FVector& From) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List10") FString TableFoodTake(const FVector& From);
	/** where the food not yet taken lies on the tables of every set built (tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List10") TArray<FVector> GetTableFoodPoints() const;
	// ---- the list of 2026-11-10's second phase (RD/RDList10b.cpp)
	/** "when the tier boss appears, a teleporter back to the first dungeon room or to brokenspire should spawn there with him": a pad
	 *  in his room as he is set (PlaceBoss); F takes her to the first room, [G] turns it to the town (a level with a way back) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List10") bool bBossPorts = false;
	TMap<int32, FVector> BossPorts;
	UPROPERTY(Transient) TMap<int32, TObjectPtr<class ARDTeleporter>> BossPortActors;
	UPROPERTY(BlueprintReadWrite, Category = "RandomDungeon|List10") int32 BossPortChoice = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List10") int32 BossPortUses = 0;
	void PlaceBossPort(int32 Tier, class ARDSection* S, int32 Room, const TArray<FVector>& Free, const TArray<FVector>& Spots);
	int32 BossPortNear(const FVector& From, float Reach = 170.f) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List10") FString BossPortDescribe(const FVector& From) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List10") FString BossPortUse(const FVector& From);
	/** tests: "tier|x|y|z" of every boss's teleporter */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List10") TArray<FString> GetBossPortLines() const;
	bool CanBossPortToTown() const;
	void ClearBossPorts();
	/** "a library's bookshelves should contain either scrolls of that tier or below or crafting components for scrolls of that tier or
	 *  below, could also contain tomes": a library's shelves are searched with F (each once: ShelvesSearched by set and shelf) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List10") bool bLibraryShelves = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List10") float ShelfLootChance = 0.7f;
	TSet<FIntVector> ShelvesSearched;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List10") int32 ShelvesSearchedCount = 0;
	const ARDSection* ShelfNear(const FVector& From, int32& OutIndex) const;
	/** what a set's shelf holds (the rules: scrolls, the scrolls' recipe parts and tomes, of its tier or below) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List10") TArray<FName> ShelfLootOf(FIntPoint Section, int32 Index) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List10") FString ShelfDescribe(const FVector& From) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List10") FString ShelfSearch(const FVector& From);
	/** tests: "sx|sy|index|x|y|z|room|searched" of every library shelf of the sets built */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List10") TArray<FString> GetShelfLines() const;
	/** "if the player walks under a structure that blocks sight of her, make the structure see-through": the town's instanced pieces
	 *  between her and the camera (or where its boom would put it), but what she stands on, are hidden while they stand there
	 *  (their collision kept by a hidden copy that only the camera passes through) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List10") bool bSeeThrough = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List10") float SeeThroughHold = 0.5f;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List10") int32 SeeThroughTotal = 0;
	struct FSeeHidden { TWeakObjectPtr<class UInstancedStaticMeshComponent> C; int32 I = -1; FTransform T; float Until = 0.f; TWeakObjectPtr<class UInstancedStaticMeshComponent> Proxy; int32 ProxyI = -1; };
	TArray<FSeeHidden> SeeHidden;
	TMap<TWeakObjectPtr<class UInstancedStaticMeshComponent>, TWeakObjectPtr<class UInstancedStaticMeshComponent>> SeeProxies;
	TMap<TWeakObjectPtr<class UInstancedStaticMeshComponent>, TArray<int32>> SeeProxyFree;
	/** a set's instanced pieces by their boxes on a 4 m grid, made once a set (a town's roofs have no collision: no trace finds them) */
	struct FSeeRef { TWeakObjectPtr<class UInstancedStaticMeshComponent> C; int32 I = -1; FBox B; };
	struct FSeeGrid { TMap<FIntPoint, TArray<int32>> Cells; TArray<FSeeRef> Refs; };
	TMap<TWeakObjectPtr<class ARDSection>, FSeeGrid> SeeGrids;
	FSeeGrid& SeeGridOf(class ARDSection* S);
	void HideSeeThrough(class UInstancedStaticMeshComponent* C, int32 Inst);
	/** the user's of 2026-11-29, piece 4 (RD/RDList19c.cpp): a closed building's shell copy seen through as the town's pieces are */
	int32 SeeThroughCopies19(const FVector& Head, const FVector& Feet, const FVector& HerAt, const TArray<FVector>& Ends, float Above);
	/** the user's of 2026-11-29, piece 5 (RD/RDList19d.cpp): -RDPerf's stand inside a city's home, in either mode */
	int32 PerfHome19(APawn* P, class APlayerController* PC);
	FString PerfHomeLine19(const FString& City) const;
	TWeakObjectPtr<class ARDSection> Perf19For; int32 Perf19Bld = -1, Perf19IsoN = 0; bool bPerf19Asked = false;
	float SeeThroughClock = 0.f, SeeThroughNext = 0.f;
	void TickSeeThrough(float Dt);
	void ClearSeeThrough();
	/** tests: how many pieces are hidden now, and each "mesh|x|y|z" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List10") TArray<FString> GetSeeThroughLines() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List10") int32 GetSeeThroughCount() const { return SeeHidden.Num(); }
	// ---- the list of 2026-11-10's fourth phase (RD/RDList10d.cpp)
	/** what each role says (914 lines: SourceArt/brokenspire/role_lines_*.json, SourceArt/heaven/role_lines.json) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List10") TArray<FRDRoleLines> RoleLines;
	/** a townsperson's pool of lines: its def's and its role's for the town she is in */
	void TownLinePool(int32 InDef, ERDTownRole InRole, TArray<FString>& Out) const;
	/** "if an NPC is supposed to be sleeping at night, have them sleep in their beds": every sleeper given a bed of its building
	 *  (the town's beds where they stand; one put on a free tile where there are fewer than its sleepers), lying in it at night on
	 *  its def's work clip "Sleep" (914 sleep) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List10") bool bTownBeds = false;
	void AssignTownBeds(class ARDSection* S);
	/** "there should be more children in town, and they are supposed to be asleep at night" and "the town should be 25% more
	 *  populated with more children as the population increases. leave the number of buildings the same": a lived-in home with a
	 *  resident has a second grown-up one time in HomeSecondShare and a child one time in HomeChildShare, the children at home (they
	 *  go in at evening and sleep); the square's three children are left out when homes have children */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List10") bool bMorePeople = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List10") float HomeSecondShare = 0.2f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List10") float HomeChildShare = 0.33f;
	/** tests: "posts|<n>" "adults2|<n>" "homekids|<n>" "squarekids|<dropped>" "beds|<recorded>|<made>|<sleepers>|<given>" and per
	 *  townsperson "folk|<i>|<role>|<asleep>|<in bed>|<bed x>|<y>|<z>|<clip>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List10") TArray<FString> GetTownSleepLines() const;
	// ---- the list of 2026-11-10's sixth phase (RD/RDWild10.cpp)
	/** "the buildings in the wilderness do not have an interior and there is no way to get inside": the wilds' houses laid as the
	 *  village houses' open copies (WildPieces' "house" and "farmhouse" entries, 916), at WildHouseScale, each with its doors on
	 *  their hinges (F), a floor over the ground, its furniture, a lamp, its plants cleared and a plinth where the ground falls */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List10") bool bWildHouseInsides = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List10") TArray<FRDWildHouse> WildHouses;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List10") TObjectPtr<UMaterialInterface> WildPlinthMaterial = nullptr;
	/** a house with its door, floor and furniture; false if the mesh is not a wild house's */
	// ---- the list of 2026-12-26, PRs 6 and 7 (RDList33e.cpp, RDList33f.cpp): the wasteland's big forts, camps and villages
	/** the scrap kit (986 forts: SourceArt/list33/forts33.json), "<piece>" its id; the camps' and villages' people's lines ("<role>|<line>", the villagers' roles) and the three
	 *  on a village's square ("<0..2>|<line>") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List33") TArray<FRDVillagePiece32> KitPieces33;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List33") TArray<FString> WasteLines33;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List33") TArray<FString> WasteKeeperLines33;
	struct FFort33 { int32 Id = 0, Kind = -1, Homes0 = 0; FVector2D At = FVector2D::ZeroVector; float Yaw = 0.f, R = 0.f; FVector Out = FVector::ZeroVector; TWeakObjectPtr<ARDWildChunk> Chunk; TArray<TWeakObjectPtr<UPrimitiveComponent>> Comps; TArray<FString> Missing; };
	struct FFortPost33 { int32 Def = -1; FVector At = FVector::ZeroVector; float Yaw = 0.f, Health = 1.f; bool bHold = false; FString Named; };
	TArray<FFort33> Forts33;
	const FRDVillagePiece32* KitPiece33(const FString& Id) const;
	const FRDPiece* WastePiece33(bool bWaste, FName Name) const;
	UStaticMeshComponent* LayKit33(ARDWildChunk* C, const FString& Id, const FVector2D& At, float Yaw, float Z, bool bFar);
	struct FRuinLaid;
	void LayFort33(ARDWildChunk* C, const FRDWildPlace& P, const FRDWildSceneryKind& K, FRuinLaid& Rec);
	void LayCampWork33(ARDWildChunk* C, const FRDWildPlace& P, const FRDWildSceneryKind& K, int32 Homes);
	bool FortPost33(const FRDWildPlace& P, int32 I, FFortPost33& Out) const;
	bool IsWasteFolk33(const FRDWildPlace& P) const;
	void WasteBodies33(TArray<int32>& Men, TArray<int32>& Women, TArray<int32>& Kids) const;
	void MakeCampGuard33(class ARDTownsfolk* T, const FRDWildPlace& P, int32 I);
	/** PR 7: a wasteland village on a plain one's pads, those on its square, a piece by the name the kinds' code asks by */
	bool LayVillage33(ARDWildChunk* C, const FRDWildPlace& P, const FRDWTerraces& T);
	void LayVillageResidents33(ARDWildChunk* C, const FRDWildPlace& P);
	const FRDVillagePiece32* VillagePiece33(const TCHAR* Name) const;
	/** a test's: the big places laid, "id|kind|x|y|yaw|radius|pieces standing|pieces missing|homes|gate x|gate y" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List33") TArray<FString> GetForts33() const;
	bool FitWildHouse(ARDWildChunk* C, UStaticMeshComponent* Sm, uint32 Salt);
	// ---- the list of 2026-11-20's seventh phase (RDList15f.cpp): the villages' terraces
	/** a village's houses and square on level pads cut into the slope, its retaining walls and buttresses; 8 to 15 houses (the
	 *  world's: FRDWildWorld::bTerraces15, a new world's version) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") bool bVillageTerraces15 = false;
	UPROPERTY(Transient) TObjectPtr<UStaticMesh> TerraceCube15 = nullptr;
	void LayTerraceWalls15(ARDWildChunk* C, const struct FRDWTerraces& T);
	int32 TerraceWalls15 = 0, TerraceButtresses15 = 0;
	// ---- the list of 2026-11-20's eighth phase (RDList15g.cpp): the villages lived in
	/** each village house a household of 2 to 5 (items 27, 28: "the small villages are not inhabited"): their beds, their day (the farm
	 *  folk's: work, home, asleep), their lines; dormant beyond 250 m */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") bool bVillageFolk15 = false;
	/** the villagers' lines, "<role>|<line>" (villager, villagewoman, child, any; {village} its name), from SourceArt/wilderness/village15.json */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") TArray<FString> WildVillageLines15;
	TArray<TWeakObjectPtr<class ARDTownsfolk>> WildVillageFolk15;
	// ---- the list of 2026-12-25, PR 13 (RDList32e.cpp): the forge, holy and arcane villages
	/** their pieces (985 villages), their gates (a frame and two leaves each: Id "Forge", "Holy", "Arcane"), their people's words
	 *  ("<Kind>:<role>|<line>") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List32") TArray<FRDVillagePiece32> VillagePieces32;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List32") TArray<FRDGateDesign18> VillageGates32;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List32") TArray<FString> VillageLines32;
	/** the smoke over their chimneys (none: the travellers' camps' column) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List32") TObjectPtr<UNiagaraSystem> VillageSmoke32 = nullptr;
	/** a village of a kind laid with its own pieces (false: the kind's pieces are not on the generator, or rd.Village32 0: the old village) */
	bool LayVillage32(ARDWildChunk* C, const FRDWildPlace& P, const struct FRDWTerraces& T);
	const FRDVillagePiece32* VillagePiece32(int32 Style, const TCHAR* Name) const;
	/** a kind of village's name ("Forge", "Holy", "Arcane"; "" none), whether it is laid with its own pieces */
	static const TCHAR* VillageKind32(int32 Style);
	bool VillageOn32(int32 Style) const;
	/** a piece laid: At in metres, its foot on the ground there (Lift over it, cm); its moving parts, its lights, its doors, its smoke */
	UStaticMeshComponent* LayPiece32(ARDWildChunk* C, const FRDVillagePiece32& Pc, const FVector2D& At, float Yaw, float Lift = 0.f, bool bFar = false, float Pitch = 0.f);
	/** the people at its landmarks, laid with its households */
	void LayVillageResidents32(ARDWildChunk* C, const FRDWildPlace& P);
	struct FVillage32 { int32 Id = -1; int32 Style = 0; FString Name; FVector2D MidM = FVector2D::ZeroVector; TWeakObjectPtr<ARDWildChunk> Chunk; TArray<TWeakObjectPtr<UStaticMeshComponent>> Pieces;
		TArray<FString> What; TArray<TArray<FVector>> Lanes; TArray<TWeakObjectPtr<ARDTownsfolk>> Residents; int32 Refused = 0; bool bResidents = false; };
	TArray<FVillage32> Villages32;
	struct FMover32 { TWeakObjectPtr<UStaticMeshComponent> Comp; FTransform Of; FRDVillageMove32 M; float Phase = 0.f; };
	TArray<FMover32> Movers32;
	/** the lamps of a village of a kind, lit from dusk to dawn (its houses' rooms: HouseLights15, out at the household's bed) */
	TArray<TWeakObjectPtr<class UPointLightComponent>> Lamps32;
	float LampLook32 = 0.f;
	bool IsLampHour32() const { return TownHour >= 18.5f || TownHour < 6.5f; }
	void TickVillages32(float Dt);
	/** the walkers of the kind of village nearest to her (RDWalkers31.cpp's, on its square's ring and its paths) */
	UPROPERTY(Transient) TObjectPtr<ARDWalkers31> VillageWalkers32;
	void TickVillageWalkers32(float Dt);
	/** (PR 15) a holy village's priest: nearest within 2 m of From, nearer than Best (F: healed for an offering, half a town healer's price) */
	class ARDTownsfolk* VillagePriest32(const FVector& From, float* Best = nullptr) const;
	bool IsVillagePriest32(const class ARDTownsfolk* T) const;
	FString HealByPriest32();
	float VillageClock32 = 0.f;
	/** tests: "village|id|kind|name|x m|y m|pieces|refused|houses|residents|lanes", "piece|<id>|<name>|x|y|z|yaw|over the ground cm|collides",
	 *  "mover|<name>|x|y|z|roll|pitch|yaw", "resident|<title>|x|y|z" of the villages within Km */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List32") TArray<FString> GetVillage32Lines(float Km = 1.f) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List32") TArray<FString> GetVillageWalkers32Lines() const;
	float VillageFolkCheckAt15 = 0.f;
	/** the households waiting to be laid, one a frame after the village's pieces (PR #100's review: a village's 30 to 75 people in one
	 *  frame were a hitch, and the square's props, laid after them, came down on them) */
	struct FVillageHouseQ15 { TWeakObjectPtr<ARDWildChunk> Chunk; FRDWildPlace P; int32 HouseK = 0; FVector RoomC = FVector::ZeroVector; };
	TArray<FVillageHouseQ15> VillageHouseQueue15;
	void LayVillageHousehold15(ARDWildChunk* C, const FRDWildPlace& P, int32 HouseK, int32 HouseIdx);
	/** once a second: a wild person (a farm's, a village's, a traveller, a structure's) beyond 250 m of her stops its day (its body still
	 *  posed when seen); one a frame from the households' queue */
	void TickVillageFolk15();
	/** a test's: the villagers of the village named, "title|house|x|y|z|asleep|in bed|indoors|dormant|beds of the house" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List15") TArray<FString> GetVillageFolk15(const FString& Village) const;
	/** the walls laid, "village|x|y|z bottom|z top|pad z|land z|land x|land y" (cm; the land read 1.2 m out from the pad's edge) */
	TArray<FString> TerraceWallLines15;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") TArray<FString> GetTerraceWallLines15() const { return TerraceWallLines15; }
	// ---- the list of 2026-12-03 (item 8, PR 9: RDList22g.cpp): the villages' work (rd.VillageWork22)
	/** a place of work in a village: its kind (RDList22g.cpp's: well, chop, anvil, oven, field, pen, bench, cart, chat, fish), where one
	 *  stands to work there (cm, on the ground), facing Yaw, and who has it */
	struct FVillageSpot22 { uint8 Kind = 0; FVector At = FVector::ZeroVector; float Yaw = 0.f; TWeakObjectPtr<class ARDTownsfolk> By; /** its next turn booked (by one who has not worked at its kind yet), until */ TWeakObjectPtr<class ARDTownsfolk> Next; float NextUntil = 0.f; };
	/** a terraced village's work: its places, its houses (the smith's and the elder's by their index among its houses), whether water is
	 *  near, and the ground walked between them: cells of 50 cm from GridO, GridN a side, each cell's bits 1 blocked (a piece's or a
	 *  trunk's box grown by her capsule, or water), 2 inside a piece's own box, 4 under water; Comp each free cell's connected part (-1
	 *  blocked). Built over frames (RDList22g.cpp's RDL22gBuildStep) when the chunks round it change, while one of its people is awake */
	struct FVillage22
	{
		FString Name; FVector2D Mid = FVector2D::ZeroVector; TWeakObjectPtr<ARDWildChunk> Chunk; TArray<FVillageSpot22> Spots;
		int32 Houses = 0, SmithHouse = -1, ElderHouse = -1; bool bWater = false;
		FVector2D GridO = FVector2D::ZeroVector; int32 GridN = 0; float GridAt = -1e9f; TArray<uint8> Block; TArray<int32> Comp;
		/** the water under the grid (2 m samples, once, over frames: WetRow the next sample, -1 done) */
		TArray<uint8> Wet; int32 WetRow = 0;
		/** the build: what the chunks round it held when built (Sig) and now (BuildSig), when that was last asked, its cursor (the chunk,
		 *  its piece or plant component, the instance) and the cells it fills */
		uint32 Sig = 0, BuildSig = 0; float SigAt = -1e9f; int32 BuildStep = -1, BuildCi = 0, BuildPi = 0, BuildIi = 0;
		TArray<TWeakObjectPtr<ARDWildChunk>> BuildChunks; TArray<int32> BuildFol; TArray<uint8> BuildBlock;
		/** tests: builds done, the last's frames, ms in all and most ms in one frame, its components; the water's ms; ways planned, refused
		 *  (no common part) and the most cells one search expanded */
		int32 Builds = 0, BuildFrames = 0, Comps = 0, Plans = 0, PlansRefused = 0, PlanMaxCells = 0;
		double BuildMs = 0.0, BuildFrameMsMax = 0.0, WetMs = 0.0, WetFrameMsMax = 0.0;
	};
	TMap<int32, FVillage22> Villages22;
	/** its places of work and their pieces, after the village's pieces and tables (by its id's own stream) */
	void LayVillageWork22(ARDWildChunk* C, const FRDWildPlace& P);
	/** a villager's role by its household and the village's id, its round on it (ARDTownsfolk::Work22); Body 0 a man, 1 a woman, 2 a child */
	void SetVillageRole22(class ARDTownsfolk* T, const FRDWildPlace& P, int32 HouseK, int32 K, int32 Body);
	/** each villager's round: its next job, its way there round what stands, its work, home at evening (TickWildFarmDay's night kept) */
	void TickVillageWork22();
	/** a villager's step on its round (the townsfolk's Tick): true while another villager stands within 90 cm ahead on its line, for up
	 *  to 1.2 s (then it passes) */
	bool VillageWayHeld22(class ARDTownsfolk* T, const FVector& Dir, float Dt);
	/** a test's: the solid pieces of the chunks round a village whose own box holds At (2D): "mesh|x|y|half x|half y|yaw" (cm) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List22") TArray<FString> GetVillageBoxAt22(const FString& Village, FVector At) const;
	/** a test's: the village's people at work, "actor|title|role|state|job|spot|to x|to y|jobs done|kinds done|reached|put there|stopped
	 *  short|play runs|least s|most s|x|y|z|asleep|indoors|dormant|clip|round|s left|on its walk clip|moving|old post x|old post y|old
	 *  clip|its grid cell's bits (-1 off the grid)|its way's start x|y|times it waited for another|places it booked" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List22") TArray<FString> GetVillageWork22(const FString& Village) const;
	/** a test's: the village's places, "kind|x|y|z|yaw|taken by", then "grid|cells|blocked|built at|smith's house|elder's house|builds|
	 *  last build's frames|its ms|its most ms in a frame|components|water done|water's ms|its most ms in a frame|wet cells|ways planned|
	 *  refused|most cells expanded" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List22") TArray<FString> GetVillageSpots22(const FString& Village) const;
	// ---- the list of 2026-12-03 (the second), PR 1 (RDList23a.cpp): the structures' houses enterable (sites12.json), the cathedral's pews
	/** a test's: a laid structure's pieces as boxes, each its mesh's own box through its component's (or instance's) transform:
	 *  "house|piece" "|mesh|middle x|y|z|half x|half y|half z|yaw|pitch|roll|collides" (cm; "house" a house of the wilds' table, its doors and
	 *  inside by FitWildHouse) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List23") TArray<FString> GetWildSiteBoxes23(int32 Id) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") TArray<FString> GetVillageTerraces15(FVector2D AtM) const;
	// ---- the list of 2026-12-03, the second (docs/improvements23_plan.md, PR 4: RDList23d.cpp): guards at every dungeon's way in (rd.Guards23)
	/** each city's hall guards (959 guards, from SourceArt/list23/guards23.json): "<town>|<least>|<most>|<tier>|<kind>,<kind>,...|<title>", the
	 *  kinds its dungeon's own by name, the tier its dungeon's first (the chain's base + 1 where the chain names the town, else the line's) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List23") TArray<FString> TownGuards23;
	/** how many guards round each wild cave's mouth (least, most) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List23") FIntPoint CaveGuards23Count = FIntPoint(2, 3);
	/** the town she is in's line of TownGuards23: false for Brokenspire and a town with none */
	bool CityGuardsLine23(FString& Town, int32& Least, int32& Most, int32& Tier, TArray<int32>& Kinds, FString& Title) const;
	/** a city's hall guards (SpawnTownGuards for every town with a dungeon of its own past Brokenspire) */
	void SpawnCityGuards23(class ARDSection* S);
	/** Brokenspire's hall guards killed (the quest goal "guards"), wherever she is */
	int32 HomeGuardsDead23() const;
	/** Brokenspire's hall cleared, asked from another town (its planned number from its seed as SpawnTownGuards draws it) */
	bool HomeHallClear23() const;
	/** every 2 s with the landmark: the cave mouth's guards laid within 250 m of it, gone past 400 m or with the mouth */
	void TickCaveGuards23(const FVector& Her);
	UPROPERTY(Transient) TArray<TObjectPtr<ARDMonster>> CaveGuards23;
	FIntPoint CaveGuardsCell23 = FIntPoint(INT32_MAX, INT32_MAX);
	/** tests: "<town>|<tier>|<planned>|<alive>|<hall room>|<kinds>|<least>|<most>|<title>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List23") FString GetTownGuards23() const;
	/** tests: each planned guard of the city's hall where it was laid, "<index>|<kind>|<x>|<y>|<z>|<kept dead 0/1>" (cleared for Brokenspire) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List23") TArray<FString> GetTownGuardSpots23() const { return TownGuardSpots23; }
	TArray<FString> TownGuardSpots23;
	/** tests: the mouth's guards (RDList23d.cpp) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List23") TArray<FString> GetCaveGuards23() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List23") int32 GetHomeGuardsDead23() const { return HomeGuardsDead23(); }
	// ---- the list of 2026-11-20's ninth phase (RDList15h.cpp): the caves under the landmark towers (item 23)
	/** the cave level (935): every landmark tower's cave is this one level, its key ("cave:<i>_<j>", the tower's 6 km cell) and its
	 *  tier (the region's, FRDWildWorld::TierAt at the tower) read from the game instance as play begins; all its tiers are that one
	 *  game tier (DungeonTierBase tier - 1, DungeonTierCap tier); no key chain, final boss, arena, cells or bosses' unique rewards */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") bool bCave15 = false;
	/** the cave's monsters: the wilds' kinds of its game tier whose names hold none of these parts (people with firearms, machines) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") TArray<FString> CaveExclude15;
	/** a test's or a play from the editor's: the tier when no tower sent her (0: 1) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") int32 CaveDefaultTier15 = 1;
	/** the wilds (brokenspire): the cave level, the mouth laid at every landmark tower's foot (a rock arch and its dark inside) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") FString CaveLevel15;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") TObjectPtr<UStaticMesh> CaveMouthMesh15 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") FVector CaveMouthScale15 = FVector(1.f);
	/** the mouth's frame: at the tower's foot (CaveFootRadius15 out from its middle, between two buttresses at CaveGapDeg15 of the
	 *  tower's own frame), its X out from the tower; the arch's place and turn in it, the dark slab's place and scale (a cube's) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") float CaveFootRadius15 = 1870.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") float CaveGapDeg15 = 36.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") FVector CaveMouthOffset15 = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") float CaveMouthYaw15 = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") FVector CaveDarkOffset15 = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") FVector CaveDarkScale15 = FVector(0.2f, 3.f, 4.f);
	/** the arch is half an arch (the pack's is a quarter round): its mirror across the mouth's middle closes it; the dark piece's turn
	 *  (a cylinder stood on its side across the mouth: pitch 90) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") bool bCaveMouthMirror15 = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") FRotator CaveDarkTurn15 = FRotator::ZeroRotator;
	// ---- the list of 2026-12-28, PR 11 (docs/improvements34_plan.md; RDBunker34.cpp, 988): the wasteland's bunkers are dungeons (rd.Bunkers34)
	/** the bunkers' level: every bunker is this one level, its key ("bunker:<its place's id>") and its land's tier T read from the game instance as
	 *  play begins; two tiers, T and T + 1 of the game; no key chain, final boss, arena, throne room, cells or bosses' unique rewards */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List34") bool bBunker34 = false;
	/** its monsters by the game's tier: "<from tier>|<to tier>|<kind>,<kind>*,..." (*: every kind whose name begins so); none for a tier: the wilds' kinds */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List34") TArray<FString> BunkerKindLines34;
	/** PR 12 (988 foes): the same lines for its second tier (none: the first's), and its boss: "<from tier>|<to tier>|<kind>|<its name>|<hit points>|<blow>|<size>"
	 *  (times every boss's own) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List34") TArray<FString> BunkerDeepLines34;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List34") TArray<FString> BunkerBossLines34;
	/** its boss at the game's tier (-1: none of its own: the tier's strongest kind) */
	int32 BunkerBoss34(int32 GameTier, FString& Name, FVector& Mul) const;
	/** tests: "<kind>|<name>|<hit points>|<blow>|<size>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List34") FString GetBunkerBoss34(int32 GameTier) const;
	/** a test's or a play from the editor's: the tier when no door sent her */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List34") int32 BunkerDefaultTier34 = 1;
	/** the wilds (brokenspire): the bunkers' level (empty: the doors are only knocked at), the guards before a door: the same lines with a title after the
	 *  kinds, and how many (least, most) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List34") FString BunkerLevel34;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List34") TArray<FString> BunkerGuardLines34;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List34") FIntPoint BunkerGuardCount34 = FIntPoint(4, 6);
	/** the castle's own systems off by name (a cave under a tower, a bunker) */
	bool NoCastle34() const { return bCave15 || bBunker34; }
	static bool Bunkers34On();
	void KindsOfLines34(const TArray<FString>& Lines, int32 GameTier, bool bWeighed, TArray<int32>& Out, FString* Title = nullptr) const;
	void BunkerKinds34(int32 GameTier, TArray<int32>& Out, bool bDeep = false) const;
	mutable TMap<int32, TArray<int32>> BunkerKindsCache34;
	void ApplyBunker34();
	/** a bunker's door in the wilds: before it (the way out), its land's tier, its guards */
	struct FBunker34 { int32 Id = 0, Tier = 1, Planned = 0; bool bLaid = false; FVector Door = FVector::ZeroVector, Out = FVector(1.f, 0.f, 0.f); FString Biome; TArray<TWeakObjectPtr<ARDMonster>> Guards; };
	TMap<int32, FBunker34> Bunkers34;
	float BunkersAt34 = 0.f;
	bool FindBunker34(int32 Id, FBunker34& B) const;
	int32 BunkerGuardsLeft34(const FBunker34& B) const;
	void LayBunkerGuards34(FBunker34& B);
	void TickBunkers34(float Dt, const FVector& Her);
	bool EnterBunker34(int32 Id, int32 AtTier);
	int32 NearestBunker34(bool& bLaid) const;
	/** its boss is dead (a bunker has one, set as its second tier opens): marked on the wilds' maps */
	bool IsBunkerCleared34(const FRDWildPlace& P) const;
	/** rd.GoToBunker: into the nearest bunker (AtTier 0: its land's tier); what came of it */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List34") FString GoToBunker34(int32 AtTier = 0);
	/** tests: she put down before the nearest bunker's door ("door|<id>"), or sent to its land ("tp|<id>"), or "none" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List34") FString DebugStandAtBunker34(float OutM = 2.f);
	/** tests: the nearest bunker's door, its guards, the keys kept dead (the lines' fields: RDBunker34.cpp) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List34") TArray<FString> GetBunkerDoor34() const;
	/** tests, in the level: "<key>|<is one 0/1>|<tiers>|<first's game tier>|<second's>|<cap>|<title>|<final boss on>|<its boss dead>|<second tier open>|<way back's name>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List34") FString GetBunker34() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List34") TArray<FString> GetBunkerKinds34(int32 GameTier, bool bDeep = false) const;
	/** tests, in the level: the test's own bunker ("bunker:test") at another depth; RestartPlay after it lays it */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List34") FString DebugBunkerTier34(int32 T);
	// ---- the list of 2026-12-28, PR 14 (RDBunkerCar34.cpp, 988 vehicles): the vehicle hall of a bunker's second tier (rd.BunkerCars34)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List34") TArray<FRDBunkerCarDef34> BunkerCars34;
	static bool BunkerCars34On();
	/** the set the hall is in (X INT32_MIN: this level has none), its vehicle at the game's tier (-1: none) */
	FIntPoint HallSection34() const;
	int32 HallCarOf34(int32 GameTier) const;
	/** the class a monster of this kind is laid as: a vehicle, or a monster */
	UClass* MonsterClass34(const FRDMonsterDef& Def) const;
	/** tests: "<set x>|<set y>|<built 0/1>|<vehicle's name>|<killed before 0/1>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List34") FString GetHallWhere34() const;
	/** tests: the vehicles of the level, "<def>|<from>|<to>|<weight>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List34") TArray<FString> GetBunkerCars34() const;
	/** tests: the hall's vehicle taken away and another laid at the gate (Tier the level's); null: no hall built yet */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List34") ARDMonster* DebugHallCar34(FName Def, int32 AtTier = 2);
	// ---- the list of 2026-12-28, PR 13 (RDGuns34.cpp, 988 loot): her guns and the bunkers' treasure (rd.Guns34)
	/** how often a container's thing that is no gear is one of the bunkers' (gear always is), and how often shells lie besides */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List34") float BunkerLootShare34 = 0.7f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List34") float BunkerShellShare34 = 0.35f;
	/** the named set: each piece's item (every quality of it) -> which of the six it is; what so many different pieces give (a charm's Good) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List34") TMap<FName, int32> Set34;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List34") TMap<int32, FRDCharm16> SetBonus34;
	static bool Guns34On();
	/** her hero has a gun she can wield */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List34") bool GunHero34() const;
	float BunkerWeightOf34(const FRDItemDef& It, int32 Tier, bool bGunHero) const;
	void BunkerPool34(int32 Tier, int32 What, TArray<FName>& Names, TArray<float>& Weights) const;
	FName BunkerDraw34(const TArray<FName>& Names, const TArray<float>& Weights, float U01) const;
	void BunkerLootOf34(FIntPoint Section, int32 Index, int32 Fixed, TArray<FName>& Out) const;
	FName BunkerPickup34(FIntPoint Section, int32 Index) const;
	TArray<FName> BunkerPrizes34(int32 Tier, uint32 Salt, int32 Count) const;
	/** what the bunker's boss leaves: a piece of the set she has none of and can use */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List34") FName BunkerSetPiece34(int32 GameTier) const;
	/** tests: N draws of each pool of one of this level's tiers: "<pool: 0 gear, 1 things, 2 shells, 3 prizes, 4 an armory's>|<item>|<times>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List34") TArray<FString> TestDrawBunker34(int32 Tier, int32 N, int32 Seed) const;
	/** a shot at At heard as far as Reach (cm): monsters hunt her, the wilds' people as at a lock broken; the last shot's hearers */
	int32 GunNoise34(const FVector& At, float Reach);
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List34") int32 GunHeard34 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List34") int32 GunHeardFolk34 = 0;
	/** what the drone's control box makes of her summons' health and blows (1: none worn) */
	float MinionCharm34() const;
	// ---- the list of 2026-11-22's caves (RDCave16.cpp, 945): laid by a planner of their own and drawn with the Hyper kit
	/** the cave level: every set a cave of the kit's rooms joined by winding tunnels on the tile grid, not the dungeon's rooms and
	 *  hallways (Plan, the shell, the furnishing and the seals take the cave's ways) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") bool bCave16 = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") TArray<FRDCaveRoom16> CaveRooms16;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") TArray<FRDCaveTunnel16> CaveTunnels16;
	/** the kit's cap: an opening no tunnel uses, a tunnel's dead end, a set's way into a shut tier */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") TObjectPtr<UStaticMesh> CaveCap16 = nullptr;
	/** rooms a set (the start set: its first the large room at the middle), by the tier's depth: X at tier 1 to Y at tier 5 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") FIntPoint CaveRoomsPerSet16 = FIntPoint(4, 7);
	/** the share of the rooms' joins beyond the tree that makes every room reachable (loops) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") float CaveLoopShare16 = 0.2f;
	/** how far a room's floor may lie below the set's (cm; a level of the set: the stairs join two, else a tunnel slopes) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") float CaveLevelDrop16 = 428.f;
	/** a fill light over each room (phase 8's: the kit's torches and god rays come with the dressing) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") float CaveRoomLight16 = 3000.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") FLinearColor CaveLightColor16 = FLinearColor(0.75f, 0.85f, 1.f);
	// ---- phase 9: the caves dressed (RDCave16.cpp)
	/** the kit's PCG dressing as measured (945 dressing, level), scattered by the game in play over each set (traced onto its floors and
	 *  roofs) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") TArray<FRDCaveDress16> CaveDress16;
	/** the kit's wall torch: its mesh, its fire's effect and the fire's and light's places on it (BP_WallTorch's), the light's candelas;
	 *  a torch on every wall-light point of a room and one on a tunnel's wall every CaveTunnelTorchEvery16 cm, sides taken in turn */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") TObjectPtr<UStaticMesh> CaveTorchMesh16 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") TObjectPtr<UNiagaraSystem> CaveTorchFire16 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") FVector CaveTorchFireAt16 = FVector(0, -29, 109);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") FVector CaveTorchLightAt16 = FVector(0, -45, 80);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") float CaveTorchCandelas16 = 250.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") FLinearColor CaveTorchColor16 = FLinearColor(1.f, 0.62f, 0.3f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") float CaveTunnelTorchEvery16 = 2000.f;
	/** the kit's god ray (its plane and animated material) under each room's roof hole, turned as the example's sun; a cool light down
	 *  the shaft */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") TObjectPtr<UStaticMesh> CaveGodRayMesh16 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") TObjectPtr<UMaterialInterface> CaveGodRayMaterial16 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") FRotator CaveGodRayTurn16 = FRotator(-48.f, -36.f, 0.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") FVector CaveGodRayScale16 = FVector(1.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") float CaveGodRayCandelas16 = 1500.f;
	/** containers a room by its walls (the castle's chest, barrel and crate pieces): X to Y */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") FIntPoint CaveContainers16 = FIntPoint(1, 3);
	// ---- phase 10: the caves' treasures (RDCave16b.cpp; 945 items, treasure16.json)
	/** the caves' own items (on every map): drawn by a container only in a cave, and there a cave's gear, rings, tomes and scrolls come
	 *  from these alone (its potions, food, repair items and materials as anywhere) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") TArray<FName> CaveItems16;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") TArray<FRDCaveRegion16> CaveRegions16;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") TArray<FRDCaveNode16> CaveNodes16;
	/** the darksight's light on her (candelas) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") float CaveDarksightCandelas16 = 60.f;
	/** items made at the anvil whatever their kind (the caves' linings: a buff's vehicle of kind Healing, not the alchemist's) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") TArray<FName> AnvilMade16;
	/** for the tests: "<station>|<refusal>" of an item's recipe as the game reads it now ("none|..." without a recipe) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") FString GetCaveCraft16(FName Item) const;
	/** for the tests: what a store of this level sells now */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") TArray<FName> GetTownStock16() const { return TownStock(); }
	/** phase 11: the socket stones (item -> its bonus); a weapon or a set of armour holds one (URDCombatComponent::SetSocket16) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") TMap<FName, FRDSocket16> SocketStones16;
	// ---- phase 12: the caves' weapons (RDCave16d.cpp)
	/** a found weapon's own look (its item -> a material on every slot of its mesh: the shard blade's crystal, the bones' dark) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") TMap<FName, TObjectPtr<UMaterialInterface>> WeaponLooks16;
	/** a found weapon mended only by its things (no repair item mends it) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") TMap<FName, FRDMend16> MendOnly16;
	/** the lightless bow: its shot leaves her stealth on and its hit turns no monster toward her while she is hidden */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") TArray<FName> Lightless16;
	/** the rubble across a set's side tunnel: broken by one blow of these weapons (the miner's pick), or RubbleHeroHits16 blows of
	 *  RubbleHero16's (the Warrior) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") TArray<FName> RubbleBreakers16;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") FName RubbleHero16 = TEXT("Warrior");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") int32 RubbleHeroHits16 = 3;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") TArray<TObjectPtr<UStaticMesh>> RubbleMeshes16;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") FVector2D RubbleScale16 = FVector2D(0.35f, 0.5f);
	/** the share of the sets with a side tunnel that get its rubble and the cache behind it */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") float RubbleShare16 = 1.f;
	/** the lost adventurers' blades (each cave picks one by its key) and the skeleton they lie by */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") TArray<FName> LostBlades16;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") TObjectPtr<UStaticMesh> LostSkeleton16 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") FRotator LostSkeletonTurn16 = FRotator::ZeroRotator;
	/** the rubble broken this run (a set's coord and its rubble's index), the lost blade laid this run */
	TSet<FIntVector> RubbleCleared16;
	bool bLostBladeLaid16 = false;
	/** set while the lightless bow's arrow strikes with her hidden: the monster takes the blow and is not roused */
	bool bQuietHit16 = false;
	// ---- phase 13: the caves' armour, breath and the flooded side tunnel (RDCave16e.cpp)
	/** what a set does while worn (its item, every band) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") TMap<FName, FRDArmourPerk16> ArmourPerks16;
	/** her breath under water (s), the share of her hit points the water takes a second once it is gone, her speed under it */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") float Breath16 = 15.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") float DrownShare16 = 0.08f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") float UnderwaterSpeed16 = 0.6f;
	/** the share of the side tunnels to nowhere flooded (the others closed by rubble), the water's material */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") float FloodShare16 = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") TObjectPtr<UMaterialInterface> FloodWater16 = nullptr;
	/** the drowned knight's four pieces (each cave holds one, by its key, in its flooded tunnel's dry end) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") TArray<FName> DrownedPieces16;
	/** whether a point (her head) is under a flooded tunnel's water */
	bool UnderWater16(const FVector& Head) const;
	FName DrownedPieceOf16() const;
	// ---- phase 14: the charm slot, the Echo, the lucky stone, the cursed relics (RDCave16f.cpp)
	/** a charm's good and cost (its item, a ring of kind Charm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") TMap<FName, FRDCharm16> Charms16;
	bool IsRelicLifted16(FName Relic) const;
	int32 LiftPrice16(FName Relic) const;
	/** a temple's lines: "lift|<relic>|<price>" for each cursed relic she carries not lifted yet */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") TArray<FString> GetLiftLines16() const;
	/** a temple's lifting: the relic's cost gone for good, for its price */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") bool TownLiftCurse16(const FString& Arg);
	/** the Echo's pings: monsters beyond the maps' own sensing and within the ring's metres */
	void EchoPings16(const FVector& Her, float SenseCm, TArray<FVector2D>& Out) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") int32 GetEchoPings16(FVector Her) const { TArray<FVector2D> P; EchoPings16(Her, 2500.f, P); return P.Num(); }
	// ---- phase 15: rewards that last (RDCave16g.cpp)
	/** the cave painting's decal, the share of the sets that hold one */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") TObjectPtr<UMaterialInterface> PaintingDecal16 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") float PaintingShare16 = 0.35f;
	/** the most caves one painting marks (the region's nearest the painted one) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") int32 PaintingCaves16 = 12;
	/** the fossil sets: "<region>|<fossil>|<fossil>|<fossil>"; amber may stand in for one; a set's lasting hit points or mana */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") TArray<FString> FossilSets16;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") FName FossilAmber16;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") int32 FossilGain16 = 15;
	bool PaintingNear16(const FVector& From, float Reach, FVector* OutAt = nullptr) const;
	/** a painting within F's reach (Reach) and nearer than everything else F reaches: the nearest door or container (OtherD), every
	 *  pile, anvil and station; the prompt and F both ask it */
	bool PaintingFirst16(const FVector& From, float Reach, float OtherD) const;
	FString StudyPainting16(const FVector& From, float Reach);
	/** for the tests: "studied|<cave>|<region>|applied/waiting", "cave|<i>|<j>" known, "painting|<set x>|<y>|<x>|<y>|<z>" laid */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") TArray<FString> GetPaintings16() const;
	void ApplyPaintings16();
	/** for the tests: a painting as if studied in the cave under the tower nearest (Xm, Ym) (metres): "cave:<i>_<j>|<region>|<biome>" or "" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") FString DebugPaintingNear16(float Xm, float Ym);
	/** for the tests: the map's marks the paintings made this session taken off again (the paintings' lists are the test's to put back) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") int32 ForgetPaintingMarks16();
	TArray<int32> PaintingMarked16;
	void DrawKnownCaves16(TFunctionRef<void(const FVector2D&)> Draw) const;
	/** the list of 2026-12-03 (item 9): the landmark towers she has reached, each at its site with its name (RDList22.cpp) */
	void DrawTowersFound22(TFunctionRef<void(const FVector2D&, const FString&)> Draw) const;
	/** within 300 m of the landmark standing (WildLandmarkAt): its square found, said and saved at once (RDList22.cpp) */
	void NoteTowerReached22(const FVector2D& HerM);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List22") TArray<FString> GetTowersFound22() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List22") void ForgetTowersFound22();
	// ---- the list of 2026-12-03 (item 8, PR 8: RDList22f.cpp): the villages' palisades, their gates and militia (rd.Palisade22)
	/** a terraced village's palisade: a ring of logs past its terraces and ramps, a gate (g12's frame and leaf, F a wild door) where each road
	 *  crosses it, two militiamen a gate; laid with the village's chunk */
	void LayPalisade22(ARDWildChunk* C, const FRDWildPlace& P, const struct FRDWTerraces& T);
	/** every 2 s: the palisades whose chunk is gone forgotten, the militia's arms for the hour */
	void TickPalisade22(float Dt);
	struct FPalisade22
	{
		/** a gate: its middle on the ground, its yaw (outward), its leaf's half width, its opening's half width (Reach: the logs stop
		 *  there), the road it is on, the half width its road's bed needs along the ring (Need) and whether that is a major road; a bed
		 *  wider than a leaf takes a design whose leaf spans it, else several bays of g12 side by side whose leaves move together (Bays,
		 *  Pivot the first's); with no design on the generator an opening with no leaf (Design "open") */
		struct FGate { FVector At = FVector::ZeroVector; float Yaw = 0.f, Half = 0.f, Reach = 0.f, Need = 0.f; int32 Road = -1; bool bMajor = false; FName Design;
			TWeakObjectPtr<USceneComponent> Pivot; TArray<TWeakObjectPtr<USceneComponent>> Bays; };
		int32 Village = -1; FString Name; FVector2D MidM = FVector2D::ZeroVector; float RingM = 0.f, TerraceRM = 0.f; int32 Pieces = 0;
		/** its openings with no leaf (no design on the generator) */
		int32 Open = 0;
		FString Mesh; float PieceLen = 0.f, PieceH = 0.f;
		TWeakObjectPtr<ARDWildChunk> Chunk;
		TWeakObjectPtr<class UInstancedStaticMeshComponent> Logs, Cols;
		TArray<FGate> Gates; TArray<FString> Gaps; TArray<TWeakObjectPtr<class ARDTownsfolk>> Militia;
	};
	TArray<FPalisade22> Palisades22;
	/** the ground a palisade keeps bare (PR 8's review: the gate's way was cleared only in the chunks laid at that moment, and nothing
	 *  along the ring): a band along its ring and each opening's way, world cm; kept by village while she plays (the same from the seed
	 *  every time it is laid), applied in every chunk's plant step and to the near grass */
	struct FPalisadeClear22
	{
		FVector2D Mid = FVector2D::ZeroVector; double Ring = 0.0, Band = 0.0; FBox2D Box = FBox2D(ForceInit);
		struct FRect { FVector2D C = FVector2D::ZeroVector; double Yaw = 0.0; FVector2D H = FVector2D::ZeroVector; };
		TArray<FRect> Ways;
		bool Contains(const FVector2D& P) const;
	};
	TMap<int32, FPalisadeClear22> PalisadeClears22;
	/** whether a world point (cm) is on a palisade's bare ground (rd.Palisade22 0: never) */
	bool InPalisadeClear22(const FVector2D& P) const;
	/** whether any palisade's bare ground reaches a chunk's square */
	bool PalisadeOverChunk22(const ARDWildChunk* C) const;
	/** plant instances (the chunk ground's frame) on a palisade's bare ground taken out of a list */
	void FilterPalisadePlants22(const ARDWildChunk* C, TArray<FTransform>& X) const;
	/** a palisade's bare ground cleared of the plants already laid, in the chunks it reaches only */
	void ClearPalisadePlants22(const FPalisadeClear22& Cl, ARDWildChunk* Only = nullptr);
	/** every palisade's bare ground cleared in one chunk once its places are laid (whatever laid them, before or after the palisade) */
	void ClearPalisadeChunk22(ARDWildChunk* C);
	/** a gate's leaf (its pivot) shut or opened: kept in the game's kept keys ((13 << 40) + village x 16 + gate: saved), laid so again */
	void NotePalisadeGate22(const USceneComponent* Pivot, bool bShut);
	/** a step from A to B through a shut gate's passage (travellers on the roads): true while it must wait; after 12 s it opens it */
	bool PalisadeGateHolds22(const FVector& A, const FVector& B, float& WaitSince, float Now);
	/** a militiaman's way to Goal past its village's ring: 0 straight (both on one side), 1 through an open gate (OutAim the next point),
	 *  -1 no open gate (OutAim the near side of its own gate); OutRemain the way's length left (cm) */
	int32 MilitiaWay22(const class ARDTownsfolk* T, const FVector& Goal, FVector& OutAim, double& OutRemain) const;
	TArray<TWeakObjectPtr<class ARDTownsfolk>> WildMilitia22;
	float PalisadeClock22 = 0.f;
	const FPalisade22* NearestPalisade22(const FVector2D& AtM, float Km) const;
	/** for the tests: the palisade nearest AtM (metres) within Km: "palisade|...", "gate|...", "gap|...", "militia|..." (RDList22f.cpp) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List22") TArray<FString> GetPalisades22(FVector2D AtM, float Km) const;
	/** for the tests: a palisade's logs' hidden boxes as laid (read from the instances): "col|<i>|<x>|<y>|<bottom z>|<top z>|<yaw>|<length cm>|<thickness cm>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List22") TArray<FString> GetPalisadeLogs22(int32 Village) const;
	/** for the tests: why F does or does not reach a gate: "probe|<its chunk near>|<pivot valid>|<door x>|<y>|<z>|<span>|<house insides on>|<what F
	 *  says 1.5 m out>|<1.5 m in>" (from the ground there, at a standing body's height) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List22") FString ProbePalisadeGate22(int32 Village, int32 Gate) const;
	/** for the tests: the plants (every laid chunk's far and near plants) within BandCm of a palisade's ring or on an opening's way (3 m out
	 *  either side, within its reach) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List22") int32 CountPalisadePlants22(int32 Village, float BandCm) const;
	/** for the tests: the logs' hidden boxes on or off (how many palisades' were set) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List22") int32 SetPalisadeColliders22(bool bOn);
	/** a palisade's gate opened or shut (a test's put-back) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List22") bool SetPalisadeGate22(int32 Village, int32 Gate, bool bOpen);
	int32 PaintedApplied16 = 0;
	/** the share of a cave's containers with loot that hold an ancient tablet (a recipe or a spell the old people cut in stone) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") float TabletShare16 = 0.12f;
	FName CaveTablet16(FIntPoint Section, int32 Index) const;
	// ---- phase 16: the caves and the wilds (RDCave16h.cpp)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") FName CaveMapItem16;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") FName CaveFragmentItem16;
	/** the share of a cave's containers with loot that hold a map besides, a fragment besides; a set beyond the first with a lost traveller */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") float CaveMapShare16 = 0.05f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") float CaveFragmentShare16 = 0.04f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") float TravellerShare16 = 0.25f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") TArray<FString> TravellerNames16;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") TArray<FString> TravellerLines16;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") int32 RescueGold16 = 120;
	/** a map's place within this of its tower; a contract's lair within this of a tower flees into its cave */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") float CaveMapKm16 = 6.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") float ContractCaveKm16 = 5.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") float TowerRevealM16 = 3000.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") int32 TowerChestItems16 = 3;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") int32 TowerChestGold16 = 150;
	static constexpr int32 CaveMouthIdBase16 = (1 << 29) + (1 << 28) + (1 << 27) + (1 << 26);
	static int32 CaveMouthIdOf16(FIntPoint Cell);
	int32 UseCaveThing16(FName Item);
	FName CaveLinkThing16(FIntPoint Section, int32 Index) const;
	class ARDPrisoner* TravellerNear16(const FVector& From, float Reach, ARDSection** OutS = nullptr) const;
	bool TravellerFirst16(const FVector& From, float Reach, float OtherD) const;
	FString FreeTraveller16(const FVector& From, float Reach);
	void TickCaveContract16();
	void OnCaveContractKilled16(ARDMonster* Monster, bool bHers);
	void CaveBossKey16();
	bool CaveMouthPlace16(int32 Id, FRDWildPlace& Out) const;
	void AddCaveMouths16(TArray<FRDWildPlace>& Out) const;
	void TickCaveLinks16(float Dt, const FVector& Her);
	void AddRescuedSettlers16(int32 CampId, const FVector2D& Fire, float Yaw, TArray<TWeakObjectPtr<AActor>>& Folk);
	void TickTowerLift16(const FVector2D& H2);
	bool LayTowerTop16();
	void DropTowerTop16();
	FString TowerDescribe16(const FVector& From, float Reach) const;
	FString TowerInteract16(const FVector& From, float Reach);
	/** for the tests: "map|", "contract|", "traveller|", "mouth|", "key|", "climbed|", "towerchest|" records, "door|", "top|", "chest|",
	 *  "beast|", "lost|<set x>|<y>|<x>|<y>|<z>|<name>|<freed>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") TArray<FString> GetCaveLinks16() const;
	/** for the tests: the broken tower nearest (Xm, Ym) (metres): "<i>|<j>|<x>|<y>|<metres off>", or "" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") FString DebugNearestTower16(float Xm, float Ym) const;
	// ---- phase 17: gold and trade goods (RDCave16i.cpp)
	/** the caves' things besides a container's draw: "<item>|<share>" each on a stream of its own */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") TArray<FString> CaveBesides16;
	/** the trade goods' worth when sold ("<item>|<gold>", a quarter more a game tier); the city whose collector pays CollectorMul16 times */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") TArray<FString> TradeGoods16;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") FString CollectorTown16;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") float CollectorMul16 = 2.f;
	/** "<result>|<material>|<count>|<city>|<gold>": what one city's smith alone forges from a cave's material */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") TArray<FString> SmithWorks16;
	void CaveBesidesOf16(FIntPoint Section, int32 Index, TArray<FName>& Out) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Cave16") bool IsCollectorTown16() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Cave16") int32 TradeValue16(FName Item) const;
	FName SmithWorkOf16(const FString& Result) const;
	FName SmithBandAt16(const FString& Result, int32 Tier) const;
	FString SmithRefusal16(FName Made) const;
	FString HeroTitle16() const;
	/** a collector pays his double only within this of his city's middle */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Cave16") float CollectorReachM16 = 500.f;
	/** for the tests: the smith's work of a result at a tier; what the smiths forged this session taken off her again */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") FString DebugSmithBand16(const FString& Result, int32 Tier) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") int32 ForgetForged16();
	/** for the tests: the armory's pick for containers 0 to N-1 of a set (PickupItemFor) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") TArray<FString> DebugPickups16(FIntPoint Section, int32 N) const;
	TArray<FName> Forged16;
	void AddSmithWorks16(TFunctionRef<void(const FString& Act, const FString& Label, const FString& Tag, const FString& Detail, bool bOn, const FString& Arg)> Add) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") bool TownForge16(const FString& Result);
	/** for the tests: "town|<name>|<collector>", "value|<item>|<gold>", "work|<result>|<band made>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") TArray<FString> GetTrade16() const;
	// ---- the list of 2026-11-22's eighteenth phase: Heaven's first fixes (RDHeaven16.cpp)
	/** a street lamp's head in its pole's frame (946 lamps measures it on the mesh: the arm's end, the head's underside), its light */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven16") FVector HeavenLampHead16 = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven16") float HeavenLampCd16 = 1000.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven16") float HeavenLampRadius16 = 1800.f;
	/** a street lamp's light drawn this far (its glowing head beyond) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven16") float HeavenLampDraw16 = 3500.f;
	/** the hours the street lamps burn: from LampsOn to LampsOff */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven16") float HeavenLampsOn16 = 19.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven16") float HeavenLampsOff16 = 6.5f;
	/** Kratos Aurorim Research's top against the tallest a skyscraper of the plan can stand */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven16") float HeavenResearchShare16 = 1.6f;
	/** a sleeper's body over its mattress's top (the bed's mesh traced): its hips then lie about 12 cm over it */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven16") float SleepLift16 = 72.f;
	bool IsStreetNight16() const;
	void TickStreetLamps16(float Dt);
	/** for the tests: "lamps|<n>|<on>|<night>", "lamp|<x>|<y>|<z>|<cd>|<radius>|<visible>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Heaven16") TArray<FString> GetStreetLamps16() const;
	static FName HeavenMapSymbol16(uint8 Kind);
	static FString HeavenMapMeaning16(uint8 Kind);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Heaven16") float HeavenSkyMaxZ16() const;
	float StreetLampLook16 = 0.f;
	int32 StreetLampNight16 = -1;
	TWeakObjectPtr<ARDSection> StreetLampsOf16;
	TArray<TWeakObjectPtr<class UPointLightComponent>> StreetLamps16;
	TArray<TWeakObjectPtr<class UInstancedStaticMeshComponent>> StreetLampGlows16;
	// ---- the list of 2026-11-22's nineteenth phase: Heaven's streets (RDHeaven19.cpp; 946 streets fills them from SourceArt/heaven/streets19.json)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven19") TArray<FString> HeavenStreetNames19;
	/** the four quarters round the square: -X -Y, +X -Y, -X +Y, +X +Y */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven19") TArray<FString> HeavenDistrictNames19;
	/** a signal's seconds: each road's green, its amber, all red between */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven19") float SignalGreen19 = 14.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven19") float SignalAmber19 = 3.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven19") float SignalAllRed19 = 2.f;
	/** the signal's head (its pole's frame): X a face's distance from the pole's middle, Z the amber lens's height (red 30 over, green 30 under) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven19") FVector SignalHead19 = FVector(22.f, 0.f, 355.f);
	/** the stop sign's face middle over the ground; the street sign's blades (X its middle along, Y the first's height, Z the second's);
	 *  the district board's middle */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven19") float StopSignFace19 = 225.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven19") FVector StreetBlade19 = FVector(75.f, 311.f, 337.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven19") float DistrictFace19 = 255.f;
	/** the most lots (nose-in parking two tiles deep) a town lays */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven19") int32 HeavenLots19 = 6;
	int32 SignalPhase19(float T, float Offset, bool bAlongX) const;
	void TickSignals19(float Dt);
	float SignalLook19 = 0.f;
	int32 Streets19Shown = -1;
	TWeakObjectPtr<ARDSection> Streets19Of;
	// ---- the list of 2026-11-22's twentieth phase: Heaven's storeys (RDHeaven20.cpp)
	// ---- the list of 2026-11-22's twenty-first phase: Heaven's shops, services and containers (RDHeaven21.cpp; 946 shops)
	/** a themed container piece's word for her ("Heaven.Barrel" -> "fridge") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven21") TMap<FName, FString> ContainerWords21;
	int32 ShopKindOfWho21() const;
	/** the list of 2026-11-26's fourth phase (RDList17c.cpp): a store's trades (of the stands' twelve) by a medieval store's kind or a
	 *  Heaven shop's (the general store's for neither), its title and words, its stock at the town's tier, the kind of the store the panel
	 *  was opened at */
	static const TArray<int32>& StoreTrades17(int32 Medieval, int32 HeavenKind);
	static FString StoreTitle17(int32 Medieval, int32 HeavenKind, bool bHeaven, FString* Body = nullptr);
	static FString ShopWord17(int32 HeavenKind);
	TArray<FName> StoreStock17(const TArray<int32>& Trades, bool* bAnyFit = nullptr) const;
	int32 StoreKindOpen17(int32& HeavenKind) const;
	/** tests: every store and shop, "<building>|<word>|<medieval kind>|<Heaven kind>|<door x>|<door y>|<counter x>|<counter y>|<trades>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List17") TArray<FString> GetStores17() const;
	/** the list of 2026-11-26's fifth phase (RDBuilding17.cpp): Closed Structures, a building a level of its own. Whether the town is built closed
	 *  (rd.Structures17, else the game instance's choice), whether a building is entered so, F at its door, in and out, the level's furnishing and
	 *  its windows' view of the street */
	bool Closed17() const;
	/** the sixth phase (RDList17d.cpp): the Options page's Structures, its words, the choice now, read from the ini and the command line, set
	 *  (applied at once in a town: saved and loaded), and where a save made inside a building puts her (its door's outside) */
	static FString StructuresName17(int32 Mode);
	static FString StructuresWords17(int32 Mode);
	int32 StructuresChoice17() const;
	void LoadStructures17();
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List17") bool SetStructures17(int32 Mode, bool bApply);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List17") int32 GetStructures17() const { return StructuresChoice17(); }
	/** the user's of 2026-11-30 (RDUpscaler31.cpp): the Options page's Upscaler, TSR or NVIDIA DLSS by quality (0 TSR, 1 DLAA, 2 Quality,
	 *  3 Balanced, 4 Performance, 5 Ultra Performance), the plugin reached by name only; tests: "<choice>|<dlss supported>|<r.NGX.DLSS.Enable>|
	 *  <r.ScreenPercentage>|<r.AntiAliasingMethod>|<name>" */
	static bool DlssSupported31();
	static int32 Upscaler31();
	/** the list of 2026-12-01 (RDUpscaler31.cpp): DLSS Ultra Performance is the upscaler and its rule is on (rd.UpWindows21): Immersive, see-through glass, no planks */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List21") static bool UpWindows21();
	/** tests: what the town round her was built with: "<closed 0/1>|<under Ultra Performance's rule 0/1>|<see-through windows laid>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List21") FString GetTownBuilt21() const;
	/** a town (or the wilds' houses) built in another mode than the live one (Structures, the upscaler's rule) built again where she stands */
	bool RebuildForModes21();
	static FString UpscalerName31(int32 Mode);
	static void ApplyUpscaler31(int32 Mode, bool bKeep);
	static FString UpscalerState31();
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List31") bool SetUpscaler31(int32 Mode);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List31") FString GetUpscaler31() const { return UpscalerState31(); }
	FVector SavePoint17(const FVector& Her) const;
	float SaveYaw17(float Yaw) const;
	void EnsureStructures17() const;
	/** the seventh phase (RDList17e.cpp): the closed buildings' windows from outside, a picture of a room of the building's kind (949 rooms'
	 *  RoomPanes17 by key), glowing at night while its lights burn; tests: "<building>|<x>|<y>|<z>|<glow>|<key>" a pane */
	static FName RoomKey17(const ARDSection* S, int32 BI);
	UMaterialInterface* RoomPaneFor17(const ARDSection* S, int32 BI, FName* Used = nullptr) const;
	void TickPanes17(float Dt);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List17") TArray<FString> GetPanes17() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List17") int32 GetPanesGlowing17() const { return Panes17Glowing; }
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List17") bool CaptureRoom17(FVector At, FRotator Rot, FVector LightAt, float Intensity, const FString& Dir, const FString& File);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List17") TMap<FName, TObjectPtr<UMaterialInterface>> RoomPanes17;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List17") float BuildingPaneOut17 = 12.f;
	struct FPane17 { TWeakObjectPtr<class UInstancedStaticMeshComponent> C; int32 I = 0; int32 Bld = -1; };
	TArray<FPane17> PaneBld17;
	TArray<FName> PaneKeys17;
	TArray<TWeakObjectPtr<class UInstancedStaticMeshComponent>> Panes17;
	TWeakObjectPtr<ARDSection> Panes17For;
	int32 Panes17Made = 0, Panes17Glowing = 0;
	float Panes17T = 0.f, Panes17Lit = -1.f;
	bool bPanes17Shown = true;
	/** each window piece's outer face (cm out of the wall's line, measured on its mesh through its Adjust), once a kit */
	TMap<FName, float> PaneOut17;
	/** a modern window's pane: its width the window piece's (92 %), 250 cm high (Heaven's glass); the medieval ones BuildingPaneSize17 */
	TMap<FName, FVector2D> PaneSize17;
	/** the eighth phase (RDList17f.cpp): the wilds' houses and farm buildings, their furniture and lamp recorded as laid (both modes), taken
	 *  out of the chunk in Closed Structures and laid in the building level while she is inside */
	struct FWildPiece17 { TObjectPtr<UStaticMesh> Mesh = nullptr; TObjectPtr<UMaterialInterface> Mat = nullptr; bool bCol = false; TArray<FTransform> T; };
	struct FWildBld17
	{
		TWeakObjectPtr<ARDWildChunk> C; FVector O = FVector::ZeroVector; float Yaw = 0.f; FVector2D Mn = FVector2D::ZeroVector, Mx = FVector2D::ZeroVector;
		float Floor = 0.f; FString Kind; bool bClosed = false; int32 N = 0, Panes = 0; float LampR = 400.f, Glow = -1.f;
		int32 Farm = -1; double Made = 0.0; bool bTaken = false;
		/** a village house's furniture and its household's beds, taken out of the chunk once the households are laid (PR #144's review:
		 *  taken at once, the household's beds were laid by an overlap test in an empty room) */
		TArray<TWeakObjectPtr<class UStaticMeshComponent>> Pend;
		TMap<FString, FWildPiece17> Pieces; TArray<FVector4> Lamps; TWeakObjectPtr<class UInstancedStaticMeshComponent> PaneC;
		/** the list of 2026-11-27: its windows boarded, its boards outside and in */
		int32 Boarded18 = 0, Boards18 = 0, Boards18In = 0;
		/** its inside boards, laid in its level apart from its furniture */
		TArray<FTransform> Boards18InT;
		/** the user's of 2026-11-29, piece 3 (RD/RDList19b.cpp): a farm building's shell (its farm's batch instances from its start to its
		 *  furniture), laid as a copy in its level while she is isolated in it */
		TMap<FString, FWildPiece17> Shell19; int32 NShell19 = 0;
		/** the user's of 2026-11-30 (RD/RDList30.cpp): empty, its inside lifted up (rd.Far30 as it was laid); the passes made (0.6 s and 4 s
		 *  after it was laid: what its households and farm folk add after it, lifted too), what they lifted; a village house's own mesh (its
		 *  walls, copied up there) */
		bool bFar30 = false; int32 Lift30Pass = 0, Lifted30 = 0;
		TWeakObjectPtr<class UStaticMeshComponent> House30;
	};
	TArray<FWildBld17> WildBlds17;
	TWeakObjectPtr<class ULevelStreamingDynamic> WildStream17;
	TWeakObjectPtr<AActor> WildActor17;
	int32 InWild17 = -1, PendingWild17 = -1, Wild17Pieces = 0, Wild17Entered = 0, Wild17Count = 0;
	double Wild17Asked = 0.0; float Wild17LoadMs = 0.f, Wild17PaneT = 0.f;
	int32 BeginWildRoom17(ARDWildChunk* C, const FVector& O, float Yaw, const FVector2D& Mn, const FVector2D& Mx, float Floor, const FString& Kind, int32 Farm = -1);
	void RemoveWildRoom17(int32 I);
	void AddWildPending17(ARDWildChunk* C, const FVector& O, class UStaticMeshComponent* Sm);
	float Wild17PruneT = 0.f;
	/** the ninth phase (RDList17g.cpp): -RDTownGo=closed, the packaged game's run of Closed Structures (with -RDStructures=closed) */
	int32 Go17Stage = -1, Go17Bld = -1, Go17Try = 0; float Go17At = 0.f, Go17LogAt = 0.f, Go17InAt = -1.f;
	void TickGo17(APawn* Her);
	void RecordWildPiece17(int32 Ri, UStaticMesh* Mesh, UMaterialInterface* Mat, bool bCol, const FTransform& W);
	void TakeWildProps17(int32 Ri, ARDWildChunk* C, int32 From);
	void TakeWildBatch17(int32 Ri, TMap<FString, TWeakObjectPtr<class UInstancedStaticMeshComponent>>& Batch, const TMap<FString, int32>& Snap, const TArray<const UStaticMesh*>& Keep);
	bool TakeWildLamp17(int32 Ri, class UPointLightComponent* Lt);
	void AddWildPanes17(int32 Ri, const TArray<FTransform>& Windows, TArray<TWeakObjectPtr<UActorComponent>>* Keep);
	bool WildRoomAt17(int32 Ri, const FVector& P, float Pad) const;
	void UnloadWild17();
	void TickWildBld17(float Dt, const FVector& Her);
	/** the user's of 2026-11-29, piece 3 (RD/RDList19b.cpp): a wild building its own space while she is in it with its doors shut */
	void RecordWildShell19(int32 Ri, const TMap<FString, TWeakObjectPtr<class UInstancedStaticMeshComponent>>& Batch, const TMap<FString, int32>& Snap0, const TArray<const UStaticMesh*>* Only = nullptr);
	void LayWildShell19(int32 Ri, AActor* A, USceneComponent* Root, double Up = 0.0);
	bool WildInsideXY19(int32 Ri, const FVector& P, float Pad) const;
	int32 WildDoorsOpen19(int32 Ri) const;
	bool WantWildIsolation19(const FVector& Her) const;
	void IsolateWild19(bool bOn);
	void TickWildIsolation19(float Dt, const FVector& Her);
	TSet<TWeakObjectPtr<AActor>> WildIso19Actors; TSet<TWeakObjectPtr<UPrimitiveComponent>> WildIso19Comps;
	TArray<TWeakObjectPtr<class UInstancedStaticMeshComponent>> WildShell19;
	bool bWildIso19 = false; float WildIso19T = 0.f; int32 WildIso19Times = 0;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List19") FString GetWildIsolation19() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List17") TArray<FString> GetWildBlds17() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List17") FString GetWild17State() const;
	bool IsEnterable17(const ARDSection* S, int32 BI) const;
	int32 BuildingDoorNear17(const FVector& From, bool bOut) const;
	bool BuildingDoorFirst17(const FVector& From, int32 I, float NearerThan, const ARDSection* BestS, bool bBestDoor, int32 BestI) const;
	FString BuildingDescribe17(const FVector& From, float NearerThan, const ARDSection* BestS, bool bBestDoor, int32 BestI) const;
	FString BuildingDoorUse17(const FVector& From, float NearerThan, const ARDSection* BestS, bool bBestDoor, int32 BestI);
	static FString RDTTheLabel17(const ARDSection* S, int32 BI);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List17") bool EnterBuilding17(int32 BI);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List17") bool LeaveBuilding17();
	void UnloadBuilding17();
	void TickBuilding17(float Dt);
	void CaptureBuildingView17(int32 BI);
	/** tests: "<closed>|<in>|<pending>|<level loaded>|<pieces laid>|<panes>|<load ms>|<capture ms>|<entered>|<view x>|<view y>|<view z>"; a building's
	 *  furnishing as drawn, recorded or (bLevel) laid in its level, "<mesh>|<x>|<y>|<z>|<yaw>"; every enterable building; the panes shown or not */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List17") FString GetBuilding17State() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List17") TArray<FString> GetBuildingPieces17(int32 BI, bool bLevel) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List17") TArray<FString> GetEnterable17() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List17") void SetBuildingPanes17(bool bShow);
	/** tests: a building's windows, "<x>|<y>|<z>|<out x>|<out y>" (the window's middle 1.5 m up, its outward normal) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List17") TArray<FString> GetBuildingWindows17(int32 BI) const;
	/** the building level's map (949: an empty level), the windows' view material (948's M_HT24_View) and the pane's mesh (the engine's plane) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List17") FString BuildingLevel17;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List17") TObjectPtr<UMaterialInterface> BuildingViewMaterial17;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List17") TObjectPtr<UStaticMesh> BuildingPaneMesh17;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List17") float BuildingViewScale17 = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List17") FVector2D BuildingPaneSize17 = FVector2D(110.f, 120.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List17") float BuildingPaneIn17 = 20.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List17") int32 BuildingCaptureSize17 = 512;
	UPROPERTY(Transient) TObjectPtr<class ULevelStreamingDynamic> BuildingStream17;
	UPROPERTY(Transient) TObjectPtr<AActor> BuildingActor17;
	UPROPERTY(Transient) TObjectPtr<class UTextureRenderTargetCube> BuildingView17;
	/** a cube for each window of the building she is in, captured just inside it (one cube at the building's middle: a house just outside a
	 *  window 10 m from it stood elsewhere in it, the tavern's pane against its street 0.17) */
	UPROPERTY(Transient) TArray<TObjectPtr<class UTextureRenderTargetCube>> BuildingViews17;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List17") int32 BuildingWindowCapture17 = 128;
	TWeakObjectPtr<ARDSection> Building17For;
	int32 InBuilding17 = -1, PendingBuilding17 = -1, Building17Count = 0, Building17Pieces = 0, Building17Panes = 0, Building17Entered = 0;
	double Building17Asked = 0.0;
	float Building17LoadMs = 0.f, Building17CaptureMs = 0.f;
	FVector Building17ViewAt = FVector::ZeroVector;
	bool bBuilding17Walked = false;
	/** the user's of 2026-11-29 (RDBuilding17.cpp): a closed building's inside its own space. While she is in it with its door shut, nothing
	 *  outside it is drawn for her (her player controller's hidden actors and components: the town, the wilds, everyone outside), and the
	 *  level's copy of its shell closes it in; with the door open the street is drawn again and the copy hidden. rd.Isolate17 0: never */
	void IsolateBuilding17(bool bOn);
	/** the user's of 2026-11-30 (RD/RDList30.cpp): Closed Structures' buildings empty shells, each one's inside lifted ARDSection::Far30Up up
	 *  (rd.Far30, read when a town is built; 0 the insides in place as 2026-11-29's). She is put up there as she comes in (F at the door, or
	 *  walking in at a door left open) and down where she stands as she leaves (F at the door, out through it, onto Heaven's roofs); the level
	 *  laid up there has its shell's copy solid, every window boarded inside, a copy of the door following the town's, its windows closed */
	static bool Far30On();
	void TickFar30(class ARDSection* S, APawn* Her);
	void LayFar30(class ARDSection* S, int32 BI, AActor* A, USceneComponent* Root, double Up);
	TWeakObjectPtr<USceneComponent> Far30DoorCopy, Far30DoorOf;
	/** the wilds' (RDList30.cpp): a closed wild building's inside lifted up (its things, the chunk's pieces in it, its boxes, hearth, beds,
	 *  stations and its people's places inside); its level up there (its shell's copy solid, a village house's own mesh copied, its doors'
	 *  copies following the chunk's); she up and down through its walls. 0 under every height but the wilds' insides lifted */
	void LiftWild30(int32 Ri);
	void LayWild30(int32 Ri, AActor* A, USceneComponent* Root, double Up);
	TArray<TPair<TWeakObjectPtr<USceneComponent>, TWeakObjectPtr<USceneComponent>>> WildDoorCopies30;
	int32 Wild30Ups = 0, Wild30Downs = 0;
	/** tests: "<far>|<lifted>|<passes>|<she up>|<in>|<ups>|<downs>|<door copies>" a wild building; what stands within its walls at the
	 *  ground's height: "<components>|<lights>|<effects>|<boxes>|<instances>|<people>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List30") FString GetWildFar30(int32 Ri) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List30") FString GetWildInside30(int32 Ri) const;
	int32 Far30Ups = 0, Far30Downs = 0, Far30Colliders = 0, Far30PeopleFixed = 0; float Far30PeopleT = 0.f;
	/** tests: "<far on (the town)>|<she up>|<in>|<components lifted>|<instances lifted>|<places lifted>|<floors>|<buildings>|<ups>|<downs>|<window
	 *  colliders>|<door copy>"; what stands inside a building's walls in the town (under its roof, not lifted): "<components>|<lights>|<effects>|
	 *  <movers>|<instances>|<people>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List30") FString GetFar30() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List30") FString GetTownInside30(int32 BI) const;
	/** the user's of 2026-11-29, piece 2 (RD/RDList19.cpp): a room she is in lit and clear. Her wild building (its turned walls), whether
	 *  she is indoors, the fog's ease out indoors (0 to 1), and for tests "<indoors>|<ease>|<town building>|<wild building>" */
	static bool LitWhenIn19();
	int32 HerTownBuilding19(const FVector& L) const;
	int32 WildBuildingAt19(const FVector& At) const;
	bool IsHerIndoors19() const;
	float Indoor19 = 0.f;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List19") FString GetIndoors19() const;
	TSet<TWeakObjectPtr<AActor>> Isolated17Actors;
	TSet<TWeakObjectPtr<UPrimitiveComponent>> Isolated17Comps;
	/** her view's wish this frame: the door shut (neither open nor opening) and she under the building's roof */
	bool WantIsolation17(const class ARDSection* S, const APawn* Her) const;
	TArray<TWeakObjectPtr<class UInstancedStaticMeshComponent>> BuildingShell17;
	bool bIsolated17 = false;
	float Isolate17T = 0.f;
	int32 Building17Inner = 0, Building17Shell = 0, Isolated17Times = 0;
	/** tests: "<isolated>|<actors hidden>|<components hidden>|<shell copy shown>|<inner pieces laid>|<shell pieces laid>|<times isolated>";
	 *  a building's record, "<furnishing>|<shell>|<inside>"; the town's drawn instances standing inside a building's walls (40 cm in from
	 *  them, any height), visible ones only or all */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List17") FString GetIsolation17() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List17") FString GetBuildingRecord17(int32 BI) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List17") int32 CountTownInstancesInside17(int32 BI, bool bVisibleOnly) const;
	/** the list of 2026-11-27's fifth phase (RDList18d.cpp, 951 gates): the towns' gates' designs (rd.Gates18), one a town from a permutation of
	 *  the game's world seed; a test's choice of one (GateDesignTest18, -1 none) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List18") TArray<FRDGateDesign18> GateDesigns18;
	UPROPERTY(Transient, BlueprintReadWrite, Category = "RandomDungeon|List18") int32 GateDesignTest18 = -1;
	int32 GateDesign18() const;
	const FRDGateDesign18* GateDesignOf18() const;
	/** tests: "<design index>|<id>|<frame parts>|<leaf parts>|<lift>|<wall cut>|<lintel>|<lever y>|<town index>|<world seed>" the town's gate */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List18") FString GetGate18() const;
	/** the list of 2026-11-27's fourth phase (RDList18c.cpp, 951 stalls): the squares' stands' designs (rd.Stalls18) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List18") TArray<FRDStallDesign18> StallDesigns18;
	/** the list of 2026-12-24, PR 6 (984_cities31.py, RDCity31.cpp): the four cities' set pieces, the things put on their buildings, their walls */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List31") TArray<FRDCitySet31> CitySets31;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List31") TArray<FRDCityDress31> CityDress31;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List31") TArray<FRDCityFacing31> CityFacing31;
	/** (PR 7) their paving */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List31") TArray<FRDCityGround31> CityGround31;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List31") TArray<FRDCitySky31> CitySky31;
	/** the paving of the town she is in (null: the town ground's own) */
	const FRDCityGround31* CityGroundOf31() const;
	/** the ground's material once the clutter paints its mud: the city's own paving, else list 26's */
	UMaterialInterface* TownGroundMud31() const;
	/** its tests: town|plan|mask|sets|dress|movers|lights, short|why, set|..., dress|..., bld|..., post|..., cont|... */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List31") TArray<FString> GetCity31Lines() const;
	/** set|motion|x|y|z|roll|pitch|yaw|shown (an effect: set|fx|x|y|z|running|0|0|system) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List31") TArray<FString> GetCityMovers31() const;
	/** PR 10 and PR 15 (walkers31.py, RDWalkers31.cpp; rd.Walkers31): the kinds that walk the cities' main streets, clankers and creatures of light */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List31") TArray<FRDWalkerKind31> WalkerKinds31;
	UPROPERTY(Transient) TObjectPtr<ARDWalkers31> Walkers31;
	void TickWalkers31(float Dt);
	/** its tests, one a line: id|kind|x|y|z|yaw|state|clip|rate|speed|feet (x,y,height over the ground; ...)|solid|asleep|hidden|ray traced|vents
	 *  blowing|on screen|waits for|for s|longest so but for her|along|lane length|radius|height|street|turns|vents|lets her through */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List31") TArray<FString> GetWalkers31Lines() const;
	/** on|plan|want|planned|live|waiting|made|gone|gone in sight|let through|no room|ms|events|steps */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List31") FString GetWalkers31State() const;
	/** n|s|made, gone, cleared or through|id|x|y|z|seen, from event n on */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List31") TArray<FString> GetWalkers31Log(int32 From) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List31") TArray<FVector> GetWalkerLane31(int32 Id) const;
	/** a walker put at a share of its lane; made to vent (or rest) as soon as it can */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List31") bool PutWalker31(int32 Id, float Share);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List31") bool VentWalker31(int32 Id);
	/** tests: "<x>|<y>|<yaw>|<trade>|<design index>|<design id>|<parts>" a stand of the town's square */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List18") TArray<FString> GetStalls18() const;
	/** the list of 2026-11-27's third phase (RDList18b.cpp, 951 windows): Closed Structures' windows glass or boarded, outside and in */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List18") TArray<FRDWindowHole18> WindowHoles18;
	/** a plank of the packs, turned by BoardAdjust18 to the board's frame (thickness X, length Y, width Z: BoardSize18) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List18") TObjectPtr<UStaticMesh> BoardMesh18;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List18") FTransform BoardAdjust18;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List18") FVector BoardSize18 = FVector(4.f, 200.f, 20.f);
	bool Windows18On() const;
	bool IsGlassWindow18(const ARDSection* S, int32 Bld, FName PieceName) const;
	void HolesOf18(FName Key, TArray<FBox>& Out, TArray<int32>* Sides = nullptr) const;
	void BoardsFor18(const FTransform& Frame, const FBox& Hole, bool bOutside, uint32 Seed, TArray<FTransform>& Out, float MarginL = 8.f, float MarginR = 8.f) const;
	void BoardsOfHoles18(const FTransform& Frame, const TArray<FBox>& Hs, bool bOutside, uint32 Seed, TArray<FTransform>& Out) const;
	int32 FilterBoards18(TArray<FTransform>& Boards, const TArray<TPair<UStaticMesh*, FTransform>>& Laid, const AActor* Furniture = nullptr) const;
	void SyncWindowModes18();
	int32 Wild17Boards18 = 0;
	void TickBoards18(ARDSection* S);
	int32 LayInnerBoards18(ARDSection* S, int32 BI, AActor* A, double Up = 0.0, bool bGlassToo = false);
	void AddWildBoards18(int32 Ri, const TArray<TPair<FName, FTransform>>& Wins, class UStaticMeshComponent* House, TArray<TWeakObjectPtr<UActorComponent>>* Keep);
	TWeakObjectPtr<ARDSection> Boards18For;
	TWeakObjectPtr<class UInstancedStaticMeshComponent> Boards18Out;
	int32 Boards18Windows = 0, Boards18Glass = 0, Boards18Unmeasured = 0, Boards18Placed = 0, Boards18InnerLeft = 0, Building17Boards18 = 0;
	/** tests: "<building>|<style>|<glass>|<piece>|<holes>|<x>|<y>|<z>|<out x>|<out y>" a closed building's window; its openings traced on a grid
	 *  ("<rays>|<boards>|<other>|<none>"); "<windows boarded>|<glass>|<unmeasured>|<outside boards>|<inside boards>|<inside left out>|<on>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List18") TArray<FString> GetWindows18() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List18") FString TraceWindow18(int32 Index, bool bFromOutside, int32 Grid) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List18") FString GetBoards18State() const;
	bool InHeaven21() const;
	/** the building whose counter or keeper opened the store (a shop's stock by its kind) */
	int32 StoreBld21 = -1;
	bool ShopSells21(int32 Kind, FName Item) const;
	int32 HotelPrice21() const;
	bool HotelRent21();
	/** the open panel's title (tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Heaven21") FString GetTownTitle21() const { return TownTitle; }
	// ---- the list of 2026-11-22's twenty-second phase: Heaven's goods and life (RDHeaven22.cpp; 946 goods, 946 life)
	/** an everyday item's modern twin (946 goods, every map: "Bread" -> "Sandwich"): Heaven's stores and tables give the twin; a twin is
	 *  in no draw and no other store */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven22") TMap<FName, FName> HeavenGoods22;
	/** the pedestrians on Heaven's pavements round her: by day, at night, how far from her they walk */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven22") int32 Peds22Day = 30;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven22") int32 Peds22Night = 8;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven22") float Peds22Reach = 9000.f;
	/** the billboards' faces 946 life made (Heaven.BillboardFace22_<0..n-1>) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven22") int32 BillboardFaces22 = 0;
	/** the billboards' glow by day and at night; the neon's light by day (at night 1) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven22") FVector2D BoardGlow22 = FVector2D(0.9f, 3.0f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven22") float NeonDay22 = 0.1f;
	/** the city's sound: the bed's volume, the crowd's near the square (full within the first, none past the second, cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven22") FVector2D CrowdReach22 = FVector2D(2500.f, 9000.f);
	/** seconds between horns (a random time in this range) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven22") FVector2D HornEvery22 = FVector2D(10.f, 35.f);
	/** the twin while Heaven stands round her (bHeaven: the caller knows it is Heaven's, its section being built) */
	FName HeavenGood22(FName Like, bool bHeaven = false) const;
	bool IsHeavenTwin22(FName Item) const;
	mutable TSet<FName> HeavenTwins22;
	mutable int32 HeavenTwinsN22 = -1;
	void TickHeaven22(float Dt);
	void TickPeds22(const FVector& Her, class ARDSection* S, bool bNight, bool bSpawn);
	/** the walkers taken away and the city's sounds faded (another town loaded, Heaven left) */
	void StopHeaven22();
	void TickCitySound22(float Dt, const FVector& Her, class ARDSection* S, bool bIn, bool bNight);
	bool NextPavePath22(class ARDTownsfolk* F, TArray<FVector>& Out) const;
	/** for the tests: "life22|<peds>|<on a zebra>|<on the asphalt>|<neon tubes>|<neon lit 0..1>|<boards>|<boards' glow>|<city set>|<city
	 *  volume>|<crowd volume>|<horns>|<pass-bys>|<night>|<in Heaven>|<neon hum>", "ped|<x>|<y>|<z>|<pave kind>|<walking>|<walks>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Heaven22") TArray<FString> GetHeaven22Lines() const;
	/** what the store here sells (tests: Heaven's twins) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Heaven22") TArray<FString> GetTownStock22() const;
	/** tests: every pedestrian taken away (they come again on the next look) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Heaven22") int32 ClearPeds22();
	float Heaven22Clock = 0.f, PedsClock22 = 0.f, HornAt22 = -1.f, PassByAt22 = 0.f, NeonHumLook22 = 0.f;
	int32 Neon22Lit = -1, Horns22 = 0, PassBys22 = 0, PedsMade22 = 0;
	float BoardGlowNow22 = -1.f, NeonLitNow22 = -1.f;
	TWeakObjectPtr<class ARDSection> Heaven22Of;
	TArray<TWeakObjectPtr<class ARDTownsfolk>> Peds22;
	TArray<TWeakObjectPtr<class UStaticMeshComponent>> Boards22;
	UPROPERTY(Transient) TObjectPtr<class UAudioComponent> CityAudio22;
	UPROPERTY(Transient) TObjectPtr<class UAudioComponent> CrowdAudio22;
	UPROPERTY(Transient) TObjectPtr<class UAudioComponent> NeonAudio22;
	FName CityKey22, CrowdKey22;
	int32 BoardsN22 = -1;
	float CityVol22 = 0.f, CrowdVol22 = 0.f;
	bool bNeonHum22 = false;
	TMap<int32, float> CarPassed22;
	// ---- the list of 2026-11-22's twenty-third phase: Heaven's traffic (RDHeaven23.cpp; 946 traffic)
	/** the road graph's drivers, buses and laws (off: phase 19's cars going up and down their streets) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven23") bool bTraffic23 = true;
	/** a car every this many cm of lane */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven23") float TrafficSpacing23 = 9000.f;
	/** the driver's seat in the car's frame: X and Y as shares of its length and width (front +X, the left -Y), Z cm over the street */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven23") FVector DriverSeat23 = FVector(0.04f, -0.2f, 2.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven23") FVector BusSeat23 = FVector(0.40f, -0.24f, 45.f);
	/** the list of 2026-12-01 (954 heaven): a seated body's crown over its root in the Drive clip, the tallest body's (the cars are sized
	 *  from it); each car kind's seat height (its floor before the seat, scaled), cm */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List21") float CarCrown21 = 146.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List21") TMap<FName, float> CarSeatZ21;
	/** each car kind's seated people's size (1: as they are): a car grown as far as the streets allow (x1.25, and a bay's length where its
	 *  people keep 0.72), the rest of the fit by a smaller seated body, no less than 0.75 (954 heaven) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List21") TMap<FName, float> CarBodyScale21;
	// ---- the list of 2026-12-11, PR 5 (RDList27e.cpp; 976 cars, junk): Heaven's cars painted, junked vehicles, drivers to scale
	/** a paintable kind's paint slots on its body mesh ("2,5"), keyed by the kind's piece ("Heaven.Car_1"; its grown ".D27" shares them) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List27") TMap<FName, FString> CarPaintSlots27;
	/** each paint slot's material to paint over (a child of the pack's body material with its colour mask on), "<kind>#<slot>" */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List27") TMap<FName, TObjectPtr<UMaterialInterface>> CarPaintBase27;
	/** the vector parameter the paint sets on that material, by kind */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List27") TMap<FName, FName> CarPaintParam27;
	/** the palette: colours (linear), their weights and names, in step */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List27") TArray<FLinearColor> CarPalette27;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List27") TArray<float> CarPaletteWeights27;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List27") TArray<FString> CarPaletteNames27;
	/** a grown kind's seated people leant back by this many degrees about their hips (the hip this high over the seat, cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List27") TMap<FName, float> CarRecline27;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List27") float CarHip27 = 15.f;
	/** each kind's roof over the road at the driver's seat, as grown (cm; measured on the car's own triangles by 976 cars) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List27") TMap<FName, float> CarRoof27;
	/** the junked vehicles' pieces ("Heaven.Junk27_<n>") and how many a quarter of the town at most */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List27") TArray<FName> JunkPieces27;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List27") int32 JunkPerQuarter27 = 3;
	/** tests: "paint|<cars>|<painted>|<colours>", "car|<moving 0 / parked 1>|<kind>|<colour>|<x>|<y>" (every moving and parked car) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List27") TArray<FString> GetCarPaints27() const;
	/** tests: every moving car painted one palette colour (-1: back to its own draw); the cars painted */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List27") int32 RepaintCars27(int32 Colour);
	/** tests: "junk|<x>|<y>|<yaw>|<len>|<wid>|<piece>|<nearest road tile cm>|<quarter>", "junksum|<laid>|<tried>|<pieces>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List27") TArray<FString> GetJunk27() const;
	/** tests: "driver|<car>|<kind>|<world scale>|<def scale>|<mesh>|<head z over road>|<roof z over road>|<recline>|<bus>" for every moving car's
	 *  driver (the head bone's height read in play; then its recline and 1 for the bus), "folk|<mesh>|<world scale>" for the town's walking people */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List27") TArray<FString> GetDrivers27() const;
	/** the list of 2026-12-28, PRs 6 and 7: every car body of Heaven's streets (stage 987 `cars`, `bodies`); the cars as they are now for the tests */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List34") TArray<FRDCar34> CarBodies34;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List34") TArray<FString> GetCars34() const;
	/** the list of 2026-12-28, PR 5 (RDList34c.cpp): the frame rate before, in and after the Escape menu, -RDPauseTest */
	void TickPause34();
	/** the list of 2026-12-01: the lift panel's lift (the home's lift index in the town section, or the tower's lift index) */
	int32 LiftPanel21 = -1; bool bLiftPanelTower21 = false;
	/** tests: two pictures of one view in base colour, the camera 0.5 cm apart: the pixels that change past Threshold (z-fighting flips
	 *  between two surfaces; anything else hardly moves), and the share of the frame; both pictures written to Folder */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List21") FString CaptureFlicker21(FVector At, FRotator Rot, float Fov, int32 Width, int32 Height, const FString& Folder, const FString& File, int32 Threshold = 40);
	/** tests: the lift panel opened as F on a lift opens it, and a floor of it chosen */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List21") TArray<FString> GetLiftDoors21() const;
	/** a bus's seconds at a stop */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven23") float BusDwell23 = 6.f;
	struct FBusWait23 { int32 Stop = -1; TWeakObjectPtr<class ARDTownsfolk> F; };
	TArray<FBusWait23> BusWait23;
	int32 BusWaitMade23 = 0;
	int32 BusWaiting23(int32 Stop) const;
	int32 BoardBus23(int32 Stop, const FVector& At, float Yaw, int32 Off, int32 Room);
	void TickBusStops23(const FVector& Her, class ARDSection* S, bool bNight);
	float SignalAmberLeft23(float T, float Offset, bool bAlongX) const;
	float SignalGoLeft23(float T, float Offset, bool bAlongX) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Heaven23") TArray<FString> GetTraffic23() const;
	/** a lift platform's speed (cm a second) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Heaven20") float LiftSpeed20 = 220.f;
	void TickLifts20(float Dt);
	// ---- the list of 2026-11-22's twenty-seventh phase: the fortress's open alien tiers (RDAlien27.cpp; 947 world)
	/** the themes whose sets are open ground under the sky (heaven_fortress: "Alien"); empty on every other map */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Alien27") TArray<FName> OpenThemes27;
	/** the Alien Planet pack's baked clusters, read from its level instances */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Alien27") TArray<FRDAlienCluster27> AlienClusters27;
	/** the ridges' rocks (pieces, about 1 m across, on z 0) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Alien27") TArray<FName> AlienRocks27;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Alien27") FName AlienGround27 = TEXT("Alien27.Ground");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Alien27") FName AlienBlock27 = TEXT("Alien27.Block");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Alien27") FName AlienForce27 = TEXT("Alien27.Force");
	/** the share of a clearing's tiles with a cluster of plants or pebbles; the spike rocks and trees a clearing at most */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Alien27") float AlienDressShare27 = 0.3f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Alien27") int32 AlienBlockersPerRoom27 = 3;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Alien27") FLinearColor AlienSunColor27 = FLinearColor(1.f, 0.86f, 0.78f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Alien27") float AlienSunLux27 = 6.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Alien27") FRotator AlienSunRot27 = FRotator(-38.f, 120.f, 0.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Alien27") FLinearColor AlienRayleigh27 = FLinearColor(0.12f, 0.03f, 0.10f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Alien27") float AlienMie27 = 0.006f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Alien27") float AlienSkyLight27Scale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Alien27") FLinearColor AlienFogColor27 = FLinearColor(0.35f, 0.22f, 0.42f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Alien27") float AlienFogDensity27 = 0.02f;
	UPROPERTY(Transient) TObjectPtr<class UDirectionalLightComponent> AlienSun27;
	UPROPERTY(Transient) TObjectPtr<class USkyAtmosphereComponent> AlienAtmos27;
	UPROPERTY(Transient) TObjectPtr<class USkyLightComponent> AlienSkyLight27;
	UPROPERTY(Transient) TObjectPtr<class UExponentialHeightFogComponent> AlienFog27;
	float AlienSky27 = 0.f;
	float FogDensity0_27 = 0.f; FLinearColor FogColor0_27 = FLinearColor::Black; bool bFogVolumetric0_27 = false;
	/** for the tests: the level's height fog's density now */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Alien27") float GetFogDensity27() const;
	/** -RDOpen27 (the packaged game's run): tier 3 opened, a set of it generated, she put in it; its mark written once the sky is up */
	int32 Open27Go = 0;
	void TickOpen27Go();
	/** is this point in a set of an open theme */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Alien27") bool IsOpenAt27(FVector At) const;
	/** for the tests: how far the sky has come up (0 indoors, 1 out) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Alien27") float GetAlienSky27() const;
	void TickAlienSky27(float Dt);
	// ---- the list of 2026-11-22's twenty-fourth phase: the skyscrapers' level (RDTower24.cpp; 948)
	/** brokenspire: the level a Heaven tower's door opens (heaven_tower); empty: the towers' doors are plain doors */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") FString TowerLevel24;
	/** heaven_tower: the level is a tower (no sets of rooms, no monsters), built from the seed the game instance carries */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") bool bTower24 = false;
	/** its pieces (furniture and fittings: 948 from the office, data centre and bathroom packs), front +X, centred, on z 0 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") TMap<FName, FRDPiece> TowerPieces24;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") TObjectPtr<UStaticMesh> TowerCube24;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") TObjectPtr<UStaticMesh> TowerSphere24;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") TObjectPtr<UMaterialInterface> TowerWallMat24;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") TObjectPtr<UMaterialInterface> TowerTileWallMat24;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") TObjectPtr<UMaterialInterface> TowerCoreMat24;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") TObjectPtr<UMaterialInterface> TowerFloorMat24;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") TObjectPtr<UMaterialInterface> TowerLobbyFloorMat24;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") TObjectPtr<UMaterialInterface> TowerTileMat24;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") TObjectPtr<UMaterialInterface> TowerWoodMat24;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") TObjectPtr<UMaterialInterface> TowerConcreteMat24;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") TObjectPtr<UMaterialInterface> TowerCeilMat24;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") TObjectPtr<UMaterialInterface> TowerGlassMat24;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") TObjectPtr<UMaterialInterface> TowerDoorGlassMat24;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") TObjectPtr<UMaterialInterface> TowerInnerGlassMat24;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") TObjectPtr<UMaterialInterface> TowerMetalMat24;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") TObjectPtr<UMaterialInterface> TowerStairMat24;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") TObjectPtr<UMaterialInterface> TowerLiftMat24;
	/** the city's picture: an unlit two-sided material sampling the cube "View" by the view's way, times "Scale" */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") TObjectPtr<UMaterialInterface> TowerViewMat24;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") float TowerCellSize24 = 150.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") int32 TowerCells24 = 14;
	/** the list of 2026-12-03 (item 20): the facades' materials (concrete, brick, dark metal, a wall with trim, tiles, plaster; 957 towers) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List22") TArray<TObjectPtr<UMaterialInterface>> TowerFacadeMats22;
	/** the tower's design now (-1: the one of before) and its facade's boxes; set at ApplyTower24, laid by TowerFacade22 (RDList22e.cpp) */
	int32 TowerDesignNow22 = -1, TowerFacadeBoxes22 = 0;
	void ApplyTowerDesign22();
	void TowerFacade22(int32 K, float Z, float Top);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List22") FString GetTowerDesign22() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List22") TArray<FString> GetTowerDesigns22(int32 Seeds) const;
	/** PR 7's review: the design table's rows; a city storey of design D (cm); what the street sees of Heaven's skyscraper BI, read from its
	 *  instances (RDList22e.cpp) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List22") TArray<FString> GetTowerDesignTable22() const;
	float TowerCityStep22(int32 Design) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List22") TArray<FString> GetTowerLook22(int32 BI) const;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") float TowerStoreyH24 = 350.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") int32 TowerCaptureSize24 = 768;
	/** the windows' pictures as the city is seen (tone mapped, its exposure), not as its light is (HDR) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") bool bTowerCaptureLDR24 = false;
	/** the clouds hidden while the windows' pictures are taken */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") bool bTowerCaptureNoClouds24 = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") float TowerViewRadius24 = 8000.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") float TowerViewScale24 = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") float TowerViewNoneScale24 = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") int32 TowerLightCount24 = 28;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") float TowerLightCd24 = 600.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") float TowerLiftSpeed24 = 500.f;
	/** played from the editor with no tower carried: this seed */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Tower24") int32 TowerDefaultSeed24 = 24680;
	static FString TowerName24(uint32 Seed);
	static int32 TowerFloors24(uint32 Seed);
	int32 TowerDoorNear24(const FVector& From, FVector* OutDoor = nullptr, FVector* OutOut = nullptr) const;
	bool TowerDoorFirst24(const FVector& From, int32 I, float NearerThan, const class ARDSection* BestS, bool bBestDoor, int32 BestI) const;
	FString TowerDescribe24(const FVector& From, float NearerThan = 1e9f, const class ARDSection* BestS = nullptr, bool bBestDoor = false, int32 BestI = -1) const;
	FString TowerUse24(const FVector& From, float NearerThan = 1e9f, const class ARDSection* BestS = nullptr, bool bBestDoor = false, int32 BestI = -1);
	bool EnterTower24(int32 BI);
	void CaptureTowerViews24(int32 BI);
	/** a tower's own pieces taken out of the town for a capture (moved far down), and put back; the components to hide from it */
	struct FTowerMoved24 { TWeakObjectPtr<class UInstancedStaticMeshComponent> C; int32 I = 0; FTransform T; };
	void TowerOutOfCity24(int32 BI, TArray<FTowerMoved24>& Moved, TArray<UPrimitiveComponent*>& Hidden, TArray<AActor*>& HiddenActors);
	void TowerBackInCity24(const TArray<FTowerMoved24>& Moved);
	/** for the tests: a picture of Heaven from a point with a tower's own pieces taken out, as its windows' pictures were taken */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Tower24") bool CaptureCity24(int32 BI, FVector At, FRotator Rot, float Fov, int32 Width, int32 Height, const FString& Dir, const FString& File);
	float HeavenTowerHeight24(const class ARDSection* S, int32 BI) const;
	/** for the tests: "door|<building>|<x>|<y>|<z>|<out x>|<out y>|<name>|<floors>" for every tower of Heaven */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Tower24") TArray<FString> GetTowerDoors24() const;
	void ApplyTower24();
	void PlanTower24();
	FVector TowerCell24(float I, float J, float Z) const;
	class UInstancedStaticMeshComponent* TowerIsm24(UStaticMesh* Mesh, UMaterialInterface* Mat, bool bCollide);
	void TowerBox24(const FVector& Min, const FVector& Max, UMaterialInterface* Mat, bool bCollide);
	bool TowerPiece24(FName Name, const FVector& At, float Yaw, bool bCollide = true, float Sxy = 1.f);
	FVector TowerPieceSize24(FName Name) const;
	/** the list of 2026-12-05, PR 5 (RDList24e.cpp): the lifts' landings and the row before their doors kept clear on every floor (rd.TowerLift24):
	 *  a colliding piece whose footprint reaches into them is refused (TowerPiece24), each refusal recorded */
	bool TowerLiftKept24(FName Name, const FVector& At, float Yaw, float Sxy = 1.f) const;
	/** how far out of the core's face the kept cells reach (cm): 2 m, or the landing's cell alone while a reception desk that fits nowhere else
	 *  is laid (PR 5's run: the desk fitted no place off the 2 m) */
	float TowerKeepDepth24 = 200.f;
	TArray<FString> TowerKeep24;
	/** a tower's datacentre rack piece by a hash: one of 966's machines (Tower.ServerRack24_<n>) when laid, else Tower.ServerRack */
	FName TowerRackPiece24(uint32 H) const;
	/** every rack laid in the tower level: "rack24|<floor>|<x>|<y>|<z>|<front x>|<front y>|<piece>|<aisle x>|<aisle y>" */
	TArray<FString> TowerRacks24;
	/** for the tests: "keep24|<on>|<refused>" then "box24|<x0>|<y0>|<x1>|<y1>" each kept box and "refused24|<piece>|<x>|<y>|<z>"; then the racks */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Tower24") TArray<FString> GetTowerKeep24() const;
	void BuildTower24();
	void FurnishTower24(int32 Ri);
	void BeginTower24();
	/** (the list of 2026-12-03 (the second), PR 6: a room that opens off another has a second doorway (Door2Dir -1 none); its place in the office
	 *  drawings (Role23: "reception", "conference A", "office", "restroom women", ...); bDoor23 its doorway set by the plan) */
	struct FRoom24 { int32 Floor = 0; FIntPoint Min = FIntPoint::ZeroValue, Max = FIntPoint::ZeroValue; uint8 Kind = 0; FIntPoint DoorCell = FIntPoint::ZeroValue; int32 DoorDir = 0; int32 Props = 0;
		FIntPoint Door2Cell = FIntPoint(-1, -1); int32 Door2Dir = -1; FString Role23; bool bDoor23 = false; };
	/** the list of 2026-12-03 (the second), PR 6 (RDTower24.cpp): an office floor (and the datacentre floor) planned after office-floor1.jpg and
	 *  offoce-floor2.jpg round the core: the reception and lift lobby before the lifts, the women's and men's restrooms against the core's blank
	 *  side, conference rooms at the corners, private offices along the windows, the cubicle area (a second one on larger floors), the break room
	 *  and the electrical / server closet; rd.Plans23 0: the bands of before */
	void PlanTowerFloor23(int32 K, bool bData, TArray<int32>& G, FRandomStream& R, TFunctionRef<int32(int32, int32, int32, int32, uint8)> AddRoom);
	/** for the tests: each room of the tower's floors with its way from the local lift's door, cell by cell through the open floor and its
	 *  doorway: "room23|<i>|<floor>|<kind>|<role>|<x>|<y>|<z>" then "route23|<i>|<x>,<y>;<x>,<y>;..." (world, the floor's height in the room line);
	 *  "lift23|<x>|<y>" the local lift's door's way out on every floor */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List23") TArray<FString> GetTowerPlan23() const;
	/** (PR 7's test, RDList23i.cpp: interior23's pictures through a camera of its own, no boom to bump) bOn: a camera at At turned Rot (made
	 *  once, moved after) becomes the player's view; off: her view given back and the camera destroyed. Python cannot spawn into play */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List23") bool SetTestView23(FVector At, FRotator Rot, bool bOn);
	struct FTowerLift24
	{
		bool bExpress = false; FVector Shaft = FVector::ZeroVector, Entry = FVector::ZeroVector, Door = FVector::ZeroVector; TArray<float> Floors;
		int32 At = 0, Target = 0; float Z = 0.f; bool bMoving = false;
		TWeakObjectPtr<UStaticMeshComponent> Platform; TArray<TWeakObjectPtr<UPrimitiveComponent>> Gates, Bars;
		/** the list of 2026-12-01: each floor's two sliding leaves and how far open */
		TArray<TWeakObjectPtr<UStaticMeshComponent>> Doors; TArray<float> DoorAlpha;
		/** the list of 2026-12-03 (items 12, 18): its car, how long it has stood open, its doors shut by themselves at a floor */
		FRDLiftCar22 Car22; float OpenFor22 = 0.f; bool bIdleShut22 = false;
	};
	/** the list of 2026-12-01 (RDTower24.cpp): a lift's landing doors laid at their slide; its panel's floors; sent to a floor */
	void PlaceTowerDoors24(FTowerLift24& L, int32 K);
	bool LiftPanelTower24(int32 I, TArray<FString>& Names, int32& At, bool& bExpress) const;
	bool LiftGoTower24(int32 I, int32 K);
	/** tests: "towerdoor|<lift>|<floor>|<alpha>|<gap cm>" and "towerlift|<lift>|<express>|<floors>|<at>|<target>|<moving>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Tower24") TArray<FString> GetTowerLifts21() const;
	/** the list of 2026-12-03 (items 12, 18): the lifts' cars' box (an engine cube, 100 cm about its middle) and materials (walls, the lit
	 *  ceiling, a button off, a button on, the rail and frame), set by 957 lifts on brokenspire and heaven_tower */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List22") TObjectPtr<UStaticMesh> LiftBox22;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List22") TArray<TObjectPtr<UMaterialInterface>> LiftCarMats22;
	TArray<UMaterialInterface*> LiftCarMatList22() const { TArray<UMaterialInterface*> O; for (const TObjectPtr<UMaterialInterface>& M : LiftCarMats22) O.Add(M.Get()); return O; }
	/** the list of 2026-12-03, for the tests: each lift's car ("car|..." after "lift|<i>|<express or building>|<at>|<target>|<moving>|<idle shut>|<open
	 *  for s>|<door alpha at its floor>|<the gate at its floor colliding>|<landing doors at its floor>"), the town's (Heaven's homes) or the tower level's */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List22") TArray<FString> GetLiftCars22() const;
	/** the list of 2026-12-03b (PR 5, the shimmer; RDList23e.cpp), for the tests: a camera of its own at At, turned DegPerSec / 20 a frame (2 deg/s at a nominal 20 fps, round f23) about the vertical
	 *  (real time) while the game's own frames are read back (the game viewport after it is drawn: TSR and all), Warm frames let pass, then
	 *  Frames recorded in the box (shares of the viewport) Roi; the measure from consecutive frames aligned on the pan (see GetPan23) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List23") bool StartPan23(FVector At, FRotator Rot, float Fov, float DegPerSec, int32 Frames, int32 Warm,
		float RoiX0, float RoiY0, float RoiX1, float RoiY1, const FString& Dir, const FString& File);
	/** "running|<frames>" or "done|<frames>|<w>|<h>|<fps>|<d_full>|<d_hp>|<e_hp>|<hp_ratio>|<hp_ratio median>|<hp_ratio max>|<sparkle>|<luma cov>|<shift x>|<shift y>|<luma>|<blink share mean>|<blink median>|<blink max>|<flicker>|<sparkle's fast part>"
	 *  or "fail|<why>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List23") FString GetPan23() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List23") void StopPan23();
	/** the town she stands in built again where she stands (the game saved and loaded, as the Structures line's rebuild): a build-time switch tried */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List23") bool RebuildHere23();
	/** "streaming|<pool MB>|<required MB>|<over budget MB>|<most ever required MB>|<r.Streaming.PoolSize>|<the size rd.HvPool23 will put back, -1: not raised>"
	 *  (or "streaming|off"): the texture streaming pool now */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List23") FString GetStreaming23() const;
	/** the list of 2026-12-03 (item 19), for the tests: the tower's lobby's boxes, and the faces of two of them lying on one plane, facing one
	 *  way and overlapping ("coplanar|<pairs>|<of other materials>|<boxes>|<seams>|<as laid>", then up to 40 "pair|<a>|<b>|<axis>|<side>|<x>|<y>|<z>|<cm2>");
	 *  bAsLaid: the boxes as laid, what rd.TowerInset22 0 draws; seams: two boxes that met as laid and do not as drawn (PR 5's review) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List22") TArray<FString> GetTowerCoplanar22(bool bAsLaid = false) const;
	TArray<FBox> TowerLobbyBoxes22, TowerLobbyRaw22; TArray<UMaterialInterface*> TowerLobbyMats22; TArray<int32> TowerLobbyInset22;
	/** every box of the tower as laid and its step, in a grid of 4 m cells: a box's step is one none of the boxes it touches has */
	TArray<FBox> TowerBoxRaw22; TArray<int32> TowerBoxStep22; TMap<FIntVector, TArray<int32>> TowerBoxGrid22;
	/** the seconds the car stands open before it shuts itself: a test sets it (rd.LiftShut22 is the game's) */
	UPROPERTY(BlueprintReadWrite, Category = "RandomDungeon|List22") float LiftShutOverride22 = -1.f;
	float LiftShut22() const { return LiftShutOverride22 >= 0.f ? LiftShutOverride22 : RDLiftShutSeconds22(); }
	float TowerDoorH24 = 245.f;
	void UpdateTowerGates24(FTowerLift24& L);
	void TickTower24(float Dt);
	FString TowerLiftNear24(const FVector& From, int32& OutLift, int32& OutFloor, bool& bOnIt) const;
	FString TowerFloorName24(const FTowerLift24& L, int32 K) const;
	int32 TowerLiftNext24(const FTowerLift24& L) const;
	FString TowerDescribeHere24(const FVector& From) const;
	FString TowerUseHere24(const FVector& From);
	/** for the tests: the tower's plan, rooms, stairs, lifts, way out, the floor she is on and its picture, the counts */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Tower24") TArray<FString> GetTower24() const;
	/** for the tests: the capture's time, and each picture's faces read back: their mean light and its spread */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Tower24") TArray<FString> GetTowerViewStats24() const;
	/** for the tests: a picture of the world from a point (the city as seen from where a tower's window stands), written as a PNG */
	/** for the tests: the tower's own pieces hidden (the city's picture seen alone) or shown */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Tower24") void SetTowerHidden24(bool bHide);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Tower24") bool CaptureView24(FVector At, FRotator Rot, float Fov, int32 Width, int32 Height, const FString& Dir, const FString& File);
	int32 TowerSeedNow24 = 0, TowerFloorsNow24 = 0, TowerBoxes24 = 0, TowerProps24 = 0, TowerViewIndex24 = -1, TowerLightFloor24 = -1, TowerFloorNow24 = 0;
	FString TowerNameNow24;
	TArray<TArray<int32>> TowerPlan24;
	TArray<FRoom24> TowerRooms24;
	TArray<FTowerLift24> TowerLifts24;
	UPROPERTY(Transient) TMap<FString, TObjectPtr<class UInstancedStaticMeshComponent>> TowerIsms24;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> TowerViewMID24;
	UPROPERTY(Transient) TObjectPtr<UPostProcessComponent> TowerPost24;
	UPROPERTY(Transient) TArray<TObjectPtr<class UPointLightComponent>> TowerLights24;
	TWeakObjectPtr<UStaticMeshComponent> TowerSphereC24;
	TSet<FName> TowerMissing24;
	TArray<FString> TowerLines24, TowerStairs24;
	FVector TowerExit24 = FVector::ZeroVector, TowerStart24 = FVector::ZeroVector;
	bool bTowerPlaced24 = false;
	// ---- the list of 2026-12-07 (docs/improvements25.txt), PR 8: Heaven's towers (RDList25f.cpp; 972 tower)
	/** 972 tower: list 23's surfaces (960 surfaces' instances of M_HV_Surface22) by key: "Floor23.<surface>", "Paint.<paint>", "Ceil23"; the tower's
	 *  floors, walls and ceilings take them while rd.TowerSurf25 is on (none: the pack's materials of before) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List25") TMap<FName, TObjectPtr<UMaterialInterface>> TowerSurfaces25;
	/** 972 tower: Heaven's townsfolk (brokenspire's defs of Heaven, their meshes, parts, dyes, idle, walk and work clips), the towers' people by day */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List25") TArray<FRDTownsfolkDef> TowerFolk25;
	/** 972 tower: brokenspire's TownWorkReach (a work clip's root before its seat or bench, cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List25") TMap<FName, float> TowerReach25;
	/** a sitter's root raised over the floor (cm: an office chair's seat against the town's bench) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List25") float TowerSitZ25 = 0.f;
	/** the doors' leaves (none: the pack's wood of before, TowerWoodMat24) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List25") TObjectPtr<UMaterialInterface> TowerDoorMat25;
	/** list 23's surfaces put on the tower's material slots for its build (bIn) and given back (rd.TowerSurf25) */
	void TowerSurfSwap25(bool bIn);
	TArray<TObjectPtr<UMaterialInterface>> TowerSurfWas25;
	UMaterialInterface* TowerSurf25(const TCHAR* Key) const;
	/** the tower's ceiling light under the ceiling's face over P (the slab's top at P.Z; rd.HangLights25) */
	void TowerCeilLamp25(const FVector& P);
	/** an office, the executive's: desks with their chairs, screens and keyboards, storage against a wall, clear of the doorways (rd.TowerOffice25) */
	void FurnishOffice25(int32 Ri, const TArray<FVector>& DoorSpots);
	/** a meeting room, the boardroom: the table where it and its chairs keep off the doorways' cells (rd.TowerTable25) */
	void FurnishMeeting25(int32 Ri, const TArray<FVector>& DoorSpots);
	/** the doors, signs and people laid once the tower is built (BuildTower24's end) */
	void TowerAfterBuild25();
	void TowerDoors25();
	void TowerSigns25();
	void TickTower25(float Dt);
	/** the people of floor K laid (her floor; by day), the last floor's taken away */
	void LayTowerFolk25(int32 K);
	void ClearTowerFolk25();
	/** a chair laid by TowerPiece24 (its seat for a person), while the room TowerFurnRoom25 is furnished */
	int32 TowerFurnRoom25 = -1;
	struct FTowerSeat25 { int32 Floor = 0, Room = -1; FVector At = FVector::ZeroVector; float Yaw = 0.f; };
	TArray<FTowerSeat25> TowerSeats25;
	struct FTowerDoor25 { int32 Room = -1, Floor = 0; FVector Mid = FVector::ZeroVector, Along = FVector::ZeroVector, In = FVector::ZeroVector; float Yaw0 = 0.f, Sign = 1.f, Alpha = 0.f, Hold = 0.f; bool bGlass = false; FString Sign25;
		TWeakObjectPtr<USceneComponent> Pivot; TArray<TWeakObjectPtr<UPrimitiveComponent>> Parts;
		/** the list of 2026-12-11, PR 8 (RDList27h.cpp): opened by her F (held open until 3 s after she has gone from it), its leaf solid now,
		 *  the times a walker and she opened it (tests) */
		bool bHer27 = false, bSolid27 = false, bResp27 = false; float HerLeft27 = 0.f; int32 Walkers27 = 0, Opens27 = 0; };
	TArray<FTowerDoor25> TowerDoorList25;
	struct FTowerFolk25 { int32 Def = -1, Floor = 0, Seat = -1; uint8 Kind = 0; FName Clip; FVector At = FVector::ZeroVector; float Yaw = 0.f, Speed = 0.f, ClipSpeed = 150.f, Pause = 0.f;
		TArray<FVector> Path; int32 PathI = 0; bool bWalking = false; FVector Start = FVector::ZeroVector;
		TWeakObjectPtr<USkeletalMeshComponent> Body; TArray<TWeakObjectPtr<USkeletalMeshComponent>> Parts;
		/** the list of 2026-12-11, PR 8 (RDList27h.cpp): its capsule (blocks pawns, not the camera); the door its way goes through (-1 none), the
		 *  index of the door's middle in its path, its way out of the room; in the room it went into, by that door; moved by her shove now; held
		 *  (s, its step blocked), the side it steps round to, rooms visited */
		TWeakObjectPtr<UPrimitiveComponent> Cap27; int32 DoorGo27 = -1, DoorMid27 = -1, DoorIn27 = -1; bool bDoorOut27 = false, bInRoom27 = false, bShoved27 = false;
		float Held27 = 0.f, Side27 = 0.f; int32 Visits27 = 0; };
	TArray<FTowerFolk25> TowerFolkNow25;
	int32 TowerFolkFloor25 = -2, TowerFolkMode25 = -1;
	TArray<FString> TowerLines25;
	FRandomStream TowerFolkR25;
	/** tests: "surf25|...", "office25|...", "meet25|...", "keep25|...", "door25|...", "sign25|...", "seat25|...", "folk25|...", "people25|...",
	 *  "lamps25|<lamps>|<with a ceiling over>|<gap over 3 cm>|<largest gap cm>|<lowest gap cm>", "light25|<cd>|<scale>|<lamp piece>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List25") TArray<FString> GetTower25() const;
	/** tests: the tower built again where it stands (its lifts, lights and people too), the switches read anew; she kept where she is. Seed > 0:
	 *  the tower of that seed (its design, floors and name; the city's pictures stay the ones she came in with) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List25") bool RebuildTower25(int32 Seed = 0);
	/** tests: the doors' leaves at once (every door opened, 1, or shut, 0; -1 back to the rule) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List25") void SetTowerDoors25(int32 Force);
	int32 TowerDoorForce25 = -1;
	/** for the tests: the floor's people laid again now (after a switch or the hour changed) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List25") void RelayTowerFolk25();
	/** for the tests: the city's tower names' plates (the section's "name25|..." lines) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List25") TArray<FString> GetTowerNames25() const;
	/** for the tests: the ceiling lights of Heaven's buildings measured against the ceiling over each (the section's GetHvLamps25) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List25") TArray<FString> GetHvLamps25() const;
	/** for the tests: the hour the tower's people take (the pictures' hour carried in, else the town's) */
	float TowerHour25() const;
	/** for the tests: what rd.GoTo did last ("<city>|<stage>|<why>") */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List25") FString GetGoto25() const;
	// ---- the list of 2026-12-07, PR 9: Heaven's hotel, roofs, streets and kiosks (RDList25g.cpp; 973)
	/** the doors made in play (the hotel's rooms and baths, the roofs' housings) eased open as she or a townsperson comes near */
	void TickHotel25(float Dt);
	/** a hotel's person (or one whose night home is the hotel) given a free guest room's bed (rd.HotelSleep25); false: none free */
	bool HotelBed25(class ARDSection* S, class ARDTownsfolk* T, int32 Who);
	/** tests: "switches25|...", "core25|...", "hotel25|...", "hotelplan25|...", "hstorey25|...", "hroom25|...", "door25g|...", "num25|...", "housing25|...",
	 *  "hway25|...", "kiosk25|...", "stop25|...", "folk25g|...", "hbed25|..." */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List25") TArray<FString> GetHotel25() const;
	/** tests: the doors made in play at once (every one opened, 1, or shut, 0; -1 back to the rule) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List25") void SetDoors25g(int32 Force);
	// ---- the list of 2026-12-11, PR 7: Heaven's hotel and the city's noise (RDList27g.cpp)
	/** the heroes who open a guest room's lock by magic (a held cast that costs HotelCastMana27); those who break it are LockBreakers' and
	 *  HotelBreakers27's, those who pick it LockPickers' (the wilds' lists) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List27") TArray<FName> LockCasters27 = { FName(TEXT("Mage")), FName(TEXT("Warlock")), FName(TEXT("Summoner")) };
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List27") TArray<FName> HotelBreakers27 = { FName(TEXT("MartialArtist")) };
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List27") float HotelCastMana27 = 15.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List27") float HotelCastSeconds27 = 2.f;
	/** the hotel's people alarmed by a lock broken (heard within HotelHearCm27 on her storey) or broken or picked where they see her (a clear
	 *  line within HotelSeeCm27, not while she is in stealth) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List27") float HotelHearCm27 = 1000.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List27") float HotelSeeCm27 = 2000.f;
	/** F before a locked guest room's door: what this hero can do / does (empty: no such door before her) */
	FString HotelLockDescribe27(const FVector& From) const;
	FString HotelLockInteract27(const FVector& From);
	/** a pick or a cast going on: she stays by the lock for its time, then it opens */
	void TickHotelLocks27();
	int32 HotelAlarm27(const FVector& At, int32 Bld, bool bLoud, const FString& Label);
	/** the city's sound's share on the storey she stands on (1: the ground floor, a roof, no building, the switch off): 0.5 the first floor
	 *  up, 0.25 the second, Full from the third and on any storey of a tower (rd.HushUp27) */
	float HushUp27(const FVector& Her, class ARDSection* S, float Full, int32* OutK = nullptr, int32* OutBld = nullptr) const;
	/** tests: "switches27|...", "lock27|...", "pend27|...", "count27|...", "alarm27|..." */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List27") TArray<FString> GetHotelLocks27() const;
	/** tests: every guest room's lock made locked again for this session, a pick or a cast going on dropped */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List27") void ResetHotelLocks27();
	/** tests: TownPeople[Index] set at From in plan (at its own height: a townsperson is held to its floor's) and walked by the town's path to
	 *  To (ARDTownsfolk::ForceWalk25: the doors on its way opened as in play); ReleasePerson27 ends the walk */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List27") bool WalkPerson27(int32 Index, FVector From, FVector To);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List27") void ReleasePerson27(int32 Index);
	/** tests: "hushup27|<switch>|<storey>|<building>|<kind>|<storeys>|<storey's share>|<door's share>|<target>|<hush now>|<volume now>" where she
	 *  stands, "hbld27|<bi>|<kind>|<storeys>|<state>|<cx>|<cy>|<door x>|<door y>|<door index>" each Heaven building of two storeys or more,
	 *  "hstand27|<bi>|<storey>|<x>|<y>|<z>" a tile of a kept way on each planned storey */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List27") TArray<FString> GetHushUp27() const;
	FString HotelPendKey27; uint8 HotelPendKind27 = 0; float HotelPendUntil27 = -1.f, HotelPendBegan27 = -1.f;
	FVector HotelPendAt27 = FVector::ZeroVector, HotelPendLock27 = FVector::ZeroVector;
	TWeakObjectPtr<class UPointLightComponent> HotelGlow27;
	int32 HotelBreaks27 = 0, HotelPicks27 = 0, HotelCasts27 = 0, HotelRefused27 = 0, HotelSlips27 = 0, HotelNoMana27 = 0, HotelAlarms27 = 0;
	float HotelManaSpent27 = 0.f;
	/** the last alarm: heard, seen, the people turned (their indices in TownPeople) */
	int32 HotelHeard27 = 0, HotelSeen27 = 0;
	TArray<int32> HotelAlarmed27;
	/** for the tests: the marks and found ids the cave links made this session taken off again */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") int32 ForgetCaveLinkMarks16();
	TArray<int32> CaveLinkMarked16;
	bool bTowerSaveDue16 = false;
	void GatherPlacesAndSites16(const FVector2D& At, double RadiusM, TArray<FRDWildPlace>& Out) const;
	bool CaveMapSpot16(const FRDWildPlace& P, FVector2D& Spot) const;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Cave16") int32 TowerMarked16 = 0;
	float CaveLinkLook16 = 0.f;
	bool bCaveContractLaid16 = false;
	TWeakObjectPtr<ARDMonster> CaveContractBeast16;
	int32 CaveContractId16 = -1;
	FVector TowerDoorAt16 = FVector::ZeroVector, TowerDoorOut16 = FVector::ForwardVector;
	FIntPoint TowerDoorCell16 = FIntPoint(INT32_MAX, INT32_MAX), TowerTopCell16 = FIntPoint(INT32_MAX, INT32_MAX);
	float TowerTopZ16 = 0.f, TowerTopRadius16 = 0.f;
	TArray<TWeakObjectPtr<USceneComponent>> TowerComps16;
	int32 TowerChestId16 = -1; FVector TowerChestAt16 = FVector::ZeroVector; TWeakObjectPtr<UStaticMeshComponent> TowerChestMesh16;
	FString LastTowerChest16;
	/** the Angel Tokens a cave's last boss left this run (for the tests) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Cave16") int32 CaveTokens16 = 0;
	/** "fossil|<region>|<1: whole>|<n of m>" for each set she carries a piece of */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") TArray<FString> GetFossilLines16() const;
	/** a temple's trade of a fossil set: "<region>|hp", "|mana" or "|token" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") bool TownFossilTrade16(const FString& Arg);
	void AddFossilTrades16(TFunctionRef<void(const FString& Act, const FString& Label, const FString& Tag, const FString& Detail, bool bOn, const FString& Arg)> Add) const;
	/** gold she finds (more with a gilded relic), as AddGold */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") void AddFoundGold16(int32 Amount, const FString& Why = TEXT(""));
	/** a harvest's things more by the lucky stone */
	void LuckyHarvest16(TArray<FName>& Things) const;
	/** the sets whose drowned knight's piece is laid this run; whether one is laid at all this run */
	TSet<FIntPoint> DrownedLaid16;
	bool bDrownedLaid16 = false;
	/** her blow from From along Fw with a weapon (its gear key) of Reach: rubble in front of her struck */
	void StrikeRubble16(const FVector& From, const FVector& Fw, float Reach, FName Gear);
	/** the lost blade this cave picks */
	FName LostBladeOf16() const;
	/** a pile taken: a lost blade among its things is recorded for the cave she is in (laid there no more) */
	void NoteLostBladeTaken16(const TArray<FName>& Things);
	/** a found weapon nothing but its own things mend (the anvil, the smith and the repair items pass it by) */
	bool IsMendOnly16(FName WeaponItem) const { return !WeaponItem.IsNone() && MendOnly16.Contains(WeaponItem); }
	/** for the tests: "rubble|<i>|<x>|<y>|<z>|<cleared 0/1>|<hits>|<cache x>|<y>|<z>" of a set; "lost|<blade>|<x>|<y>|<z>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") TArray<FString> GetCaveRubble16(FIntPoint Section) const;
	/** for the tests: whether the tile under a point is walkable (its set's tiles, the blocked ones not) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") bool IsWalkableAt16(FVector At) const;
	/** whether a container may hold it here (the caves' own items, their regions' items) */
	bool CaveItemAllowed16(const FRDItemDef& It) const;
	/** the cave's region (by the tower's biome the game instance keeps; -1: none known) and its name for a test */
	int32 CaveRegion16() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") FString GetCaveRegion16() const;
	/** the veins and growths laid this session ((set x, set y, n): a set built again lays none twice) */
	TSet<FIntVector> CaveNodesLaid16;
	/** a test's: a set's veins and growths, "node|<item>|x|y|z|<on the wall>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") TArray<FString> GetCaveNodes16(FIntPoint Section) const;
	/** a test's: whether a container's draw at this tier would hold the item here (its kind, the cave's rules) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") bool CaveMayDraw16(FName Item) const;
	/** a test's: the set at the start sets the region as the game instance would (a tower's biome) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") void SetCaveBiome16(const FString& Biome);
	/** a test's: the set's dressing, "torches|<n>", "godrays|<n>", "dress|<mesh>|<instances>", "containers|<n>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") TArray<FString> GetCaveDressing16(FIntPoint Section) const;
	/** a test's: where a tier's boss would stand now ("<section x>|<section y>|<room>|<floor z>|<her distance>") and the rooms it was chosen
	 *  from (same lines after "cand|"); the caves take the deepest room (its floor lowest, then the farthest from her) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") TArray<FString> GetBossRoomPick16(int32 Tier) const;
	/** a test's: the set's pieces, "room|<index>|<kind>|x|y|z|yaw|<tiles>", "tunnel|<kind>|<its room index>|<from>|<to>|<length cm>|<pieces>|
	 *  x,y,z;x,y,z;..." (the tunnel's centreline every 2 m on its floor; from / to a room's index, a portal's -1 - its index) and
	 *  "cap|x|y|z|yaw" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") TArray<FString> GetCavePieces16(FIntPoint Section) const;
	/** a test's: the tiles of a set she can stand on, "x|y|z|owner" (world cm, the floor's height; the owner: its Rooms index, a
	 *  tunnel's its own Junction entry, as GetCavePieces16's tunnel lines say) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") TArray<FString> GetCaveTiles16(FIntPoint Section) const;
	/** the list of 2026-12-01 (RDCave21.cpp): a set's walkable points traced for holes: "summary|<points>|<tiles>|<along tunnels>|<holes>|<open>|<sphere
	 *  missed>|<tunnels>", "mesh|<hole or void>:<mesh>|<n>", then up to 60 "<hole|void>|<tile|run>|<owner or run>|<x>|<y>|<z>|<complex z>|<simple z>|<sphere z>|<mesh>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave21") TArray<FString> ProbeCaveHoles21(FIntPoint Section, float Step = 50.f);
	/** tests: the cave's way out in its first room (RDCave21.cpp) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Cave21") FString GetCaveExit21() const;
	void TickCaveExit21();
	bool bCaveExitDone21 = false;
	int32 CaveExitKind21 = 0, CaveExitTries21 = 0;
	FVector CaveExitAt21 = FVector::ZeroVector, CaveExitOut21 = FVector::ZeroVector;
	TWeakObjectPtr<UStaticMeshComponent> CaveExitDark21;
	/** the list of 2026-12-03b (docs/improvements23.txt), PR 3 (RDList23c.cpp, rd.CaveExit23): the way out a recess of the cave's rock, its
	 *  end dark: at a capped opening the cap pushed back as far as a trace finds free (0.9 to 1.5 m), at a wall a rock frame standing out
	 *  1.5 m round its hollow; Mouth is where it opens on the room. False: none laid (the old dark disc then) */
	bool CaveAlcove23(class ARDSection* S, int32 Kind, const FVector& Face, const FVector& Out, float HalfW, float H, FVector& Mouth);
	/** its pieces taken away and the cap it hid put back (a new play's way out) */
	void ClearCaveAlcove23();
	/** the maps' mark: the way out's mouth and a point on the room's floor before it (its room discovered, the mark drawn); false: none */
	bool CaveExitMark23(FVector& At, FVector& Room) const;
	/** tests: "<laid 0/1>|<1 an opening, 2 a wall>|<mouth x>|<y>|<z>|<back x>|<y>|<z>|<out x>|<out y>|<depth>|<inner half width>|<inner height>|
	 *  <free cm traced, -1 at a wall>|<cap moved 0/1>|<pieces>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List23") FString GetCaveAlcove23() const;
	/** tests: the map's rooms and hallways over a point forgotten (undiscovered), how many */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List23") int32 DebugForgetRoom23(FVector At);
	TArray<TWeakObjectPtr<UStaticMeshComponent>> CaveAlcoveComps23;
	TWeakObjectPtr<UStaticMeshComponent> CaveAlcoveCapHidden23;
	FVector CaveAlcoveMouth23 = FVector::ZeroVector, CaveAlcoveBack23 = FVector::ZeroVector;
	float CaveAlcoveDepth23 = 0.f, CaveAlcoveFree23 = -1.f, CaveAlcoveHalfW23 = 0.f, CaveAlcoveH23 = 0.f;
	bool bCaveAlcove23 = false, bCaveAlcoveCapMoved23 = false;
	/** a test's: the set seen from above (an orthographic capture Height cm over its floor looking down, the kit's colours unlit:
	 *  the roofs over the camera are not drawn), written to a PNG; false if it could not be */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") bool CaptureAbove16(FIntPoint Section, const FString& Folder, const FString& File, float Height = 700.f, int32 Pixels = 2048);
	TWeakObjectPtr<class UStaticMeshComponent> CaveMouthB15;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") TObjectPtr<UStaticMesh> CaveDarkMesh15 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") TObjectPtr<UMaterialInterface> CaveDarkMaterial15 = nullptr;
	TWeakObjectPtr<class UStaticMeshComponent> CaveMouth15, CaveDark15;
	/** the mouth's place, its way out (unit, cm) and its tower's cell; set with the landmark */
	FVector CaveMouthAt15 = FVector::ZeroVector, CaveMouthOut15 = FVector::ForwardVector;
	FIntPoint CaveCell15 = FIntPoint(INT32_MAX, INT32_MAX);
	void LayCaveMouth15(class UStaticMeshComponent* Tower, const FVector2D& SiteM);
	bool CaveMouthNear15(const FVector& From, float Reach = 450.f) const;
	/** the mouth takes F: within reach and nearer than every other wild thing F reaches (PR #101's review) */
	bool CaveMouthFirst15(const FVector& From, float Reach = 450.f) const;
	/** into the tower's cave: her way back before its mouth, its key and tier into the game instance (DescendToCatacombs) */
	bool EnterCave15();
	/** the cave level's key and tier from the game instance (BeginPlay, before anything reads them) */
	void ApplyCave15();
	/** the cave's kinds at a game tier: the wilds' kinds whose band holds it (else the nearest tier below with any), none excluded */
	void CaveKinds15(int32 GameTier, TArray<int32>& Out) const;
	mutable int32 CaveKindsTier15 = -1;
	mutable TArray<int32> CaveKindsCache15;
	/** the landmarks' cell (one tower in each square of this side, m): the towers' placing and the caves' keys */
	static constexpr double WildLandmarkCellM = 6000.0;
	/** tests: "on|x|y|z|out x|out y|key|tier" of the mouth standing, or "off" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") FString GetCaveMouth15() const;
	/** tests: into the cave of the tower standing, as F at its mouth does (false: none, or refused) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List15") bool DebugEnterCave15() { return EnterCave15(); }
	// ---- the list of 2026-11-20's tenth phase (RDList15i.cpp): landmarks and lookouts (ideas 1 and 2)
	/** the lookouts' tops laid (their place id -> middle x, y and the second storey's top z, cm), those she has climbed, and the places
	 *  their tops marked on her map (seen, not found: drawn at half strength, no travel), the last two kept with the game */
	TMap<int32, FVector> WildLookoutTops15;
	TSet<int32> LookoutsClimbed15, WildMarked15;
	/** the marked places as places, looked up once when the marks change (PR #102's review: WildKnownPlaces looked each up every frame) */
	mutable TArray<FRDWildPlace> WildMarkedCache15;
	mutable int32 WildMarkedCacheFor15 = -1;
	float LookoutLook15 = 0.f;
	int32 LastLookoutMarked15 = 0;
	void NoteLookoutTop15(const struct FRDWildPlace& P, const FVector& Mid, float TopZ);
	void TickLookouts15(float Dt, const FVector& Her);
	int32 ClimbLookout15(const struct FRDWildPlace& L);
	void LoadLookouts15();
	/** tests: the lookouts within Km of her, "id|name|x m|y m|top z cm (-1: not laid)|climbed|found|cell x|cell y|tier" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") TArray<FString> GetLookouts15(float Km) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") bool IsWildMarked15(int32 Id) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") TArray<int32> GetWildMarked15() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") int32 GetLastLookoutMarked15() const { return LastLookoutMarked15; }
	/** tests: the marked places, "id|kind|name|x m|y m|region cell x|cell y|found"; the ids the map draws (WildKnownPlaces) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") TArray<FString> GetWildMarkedLines15() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") TArray<int32> GetWildKnownIds15() const;
	/** the regions' landmarks: lines "kind|biomes;...|main mesh|main height m|extra mesh|extra height m|extra width m|extra by night
	 *  only (0/1)|extra material|main sink m" (indices into the two lists; -1 none), from SourceArt/wilderness/landmarks15.json (936) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") TArray<FString> RegionLandmarkLines15;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") TArray<TObjectPtr<UStaticMesh>> RegionLandmarkMeshes15;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") TArray<TObjectPtr<UMaterialInterface>> RegionLandmarkMats15;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") float RegionLandmarkKm15 = 22.f;
	struct FRegionLandmark15 { int32 Line = -1; FVector2D At = FVector2D::ZeroVector; float Z = 0.f, TopZ = 0.f, Yaw = 0.f; bool bExtraNight = false;
		TWeakObjectPtr<class UStaticMeshComponent> Main, Extra; };
	TMap<FIntVector, FRegionLandmark15> RegionLandmarks15;
	mutable TMap<FIntVector, FRegionLandmark15> RegionLandmarkSites15;
	/** the 6 km squares' tower sites, worked out once (x, y m; z 1 when it has one) */
	mutable TMap<FIntPoint, FVector> WildTowerSites13;
	/** the open lands' far towers (a 6 km square's -> its tower, laid as seen from afar; the nearest is WildLandmark) */
	TMap<FIntPoint, TWeakObjectPtr<class UStaticMeshComponent>> FarTowers15;
	/** a 6 km square's broken tower's spot (TickWildLandmark13's rule, shared): false where it has none */
	bool WildTowerSite13(int32 I, int32 J, FVector2D& S) const;
	float RegionLandmarkLook15 = 0.f;
	bool RegionLandmarkOf15(FIntPoint Cell, int32 Slot, FRegionLandmark15& Out) const;
	void LayRegionLandmark15(FRegionLandmark15& Lm);
	void TickRegionLandmarks15(float Dt, const FVector& Her);
	/** the landmark lines parsed once (PR #102's review), and each cell's and slot's landmark worked out once (pure functions of the seed) */
	struct FRegionLandmarkKind15 { FString Name; TArray<FString> Biomes; int32 Main = -1, Extra = -1, Mat = -1; float Height = 100.f, ExtraHeight = 100.f, ExtraWidth = 10.f, Sink = 2.f; bool bNight = false; };
	mutable TArray<FRegionLandmarkKind15> RegionLandmarkParsed15;
	mutable int32 RegionLandmarkParsedFor15 = -1;
	void ParseRegionLandmarks15() const;
	/** one night for the phase's rules (the sky's: 20:00 to 5:30), and the houses' lights' hours (dusk to bed, and before dawn) */
	bool IsWildNight15() const;
	bool IsHouseLightHour15() const;
	/** tests: the landmarks laid round her, "kind|x m|y m|ground z|top z (cm)|main laid|extra (0 none, 1 hidden, 2 shown)" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") TArray<FString> GetRegionLandmarks15() const;
	/** the travellers' camps' smoke (a column over the fire, its width and height in m as X and Z) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") TObjectPtr<UStaticMesh> CampSmokeMesh15 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") TObjectPtr<UMaterialInterface> CampSmokeMat15 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") FVector CampSmokeSize15 = FVector(3.f, 3.f, 40.f);
	/** the villages' houses lit by night (from dusk to the household's bed, and before dawn) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") bool bHouseLights15 = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") float HouseLightCandelas15 = 60.f;
	TArray<TWeakObjectPtr<class UPointLightComponent>> HouseLights15;
	float HouseLightLook15 = 0.f;
	class UPointLightComponent* AddHouseLight15(ARDWildChunk* C, const FVector& RoomC, const FVector& DoorOut, bool bDoor);
	void TickHouseLights15(float Dt, const FVector& Her);
	/** tests: the houses' lights within RadiusM of a point (m), "x|y|z|on|candelas" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") TArray<FString> GetHouseLights15(FVector2D AtM, float RadiusM) const;
	// ---- the list of 2026-11-20's eleventh phase (RDList15j.cpp): named roaming monsters and the map's danger (ideas 3 and 9)
	/** a cell's roamer: its id ((cell x << 10) | cell y), name, kind (an index into Monsters; -1 none), tiers, its round (middle m, radius m,
	 *  phase), when it is out (0 always, 1 by night, 2 in storms) and its ring */
	struct FRoamer15 { int32 Id = 0; FString Name; int32 Kind = -1, Tier = 1, RegionTier = 1; FVector2D C = FVector2D::ZeroVector; float Radius = 500.f, Phase = 0.f; uint8 When = 0; FName Ring; };
	mutable TMap<FIntPoint, FRoamer15> RoamerCache15;
	TMap<int32, TWeakObjectPtr<class ARDMonster>> Roamers15;
	float RoamerLook15 = 0.f;
	/** the roamers' data (937 from SourceArt/wilderness/roamers15.json): their names and epithets, their rings (items of weight 0 on every
	 *  map), the share of the regions' cells with one, how far over the region's tier, their hit points' factor, the round's time, and how
	 *  near she must be for one to be laid */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") TArray<FString> RoamerNames15;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") TArray<FString> RoamerEpithets15;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") TArray<FName> RoamerRings15;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") float RoamerChance15 = 0.6f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") int32 RoamerTierUp15 = 4;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") float RoamerHp15 = 2.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") float RoamerRoundSeconds15 = 900.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") float RoamerReachM15 = 900.f;
	/** idea 9: the major roads drawn in their tier's colour on the big map, with a key (937 data) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") bool bRoadTiers15 = false;
	bool RoamerOf15(FIntPoint Cell, FRoamer15& Out) const;
	FVector2D RoamerAt15(const FRoamer15& R) const;
	double RoamerAngle15(const FRoamer15& R) const;
	/** a laid roamer's place on its round (its angle), walked on at its own pace */
	TMap<int32, double> RoamerAngles15;
	bool RoamerOut15(const FRoamer15& R) const;
	void TickRoamers15(float Dt, const FVector& Her);
	/** a roamer's death: kept for the game, its ring dropped once; false when it was no roamer */
	bool OnRoamerKilled15(class ARDMonster* Monster, bool bHers);
	void DrawRoamerMarks15(TFunctionRef<void(const FVector2D& AtM, const FString& Name)> Each) const;
	/** tests: the roamers of the cells within Km, "id|name|kind|tier|region tier|when|round x|y|radius|now x|y|laid|seen|slain|ring|monster x|y (cm)|out now" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") TArray<FString> GetRoamers15(float Km) const;
	/** the major roads' colour by tier (a band of five tiers a colour), and tests' read of what the map draws */
	static FLinearColor RoadTierColor15(int32 Tier);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") TArray<FString> GetRoadTiers15(float Km) const;
	// ---- the list of 2026-11-20's twelfth phase (RDList15k.cpp): rewards that last (idea 4)
	/** the collectibles' kinds, "item|biome;biome...|r,g,b" (938 from SourceArt/wilderness/rewards15.json), the share of the 500 m grid's
	 *  cells with one, and how many of a kind a temple takes for 10 hit points, 10 mana or an Angel Token */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") TArray<FString> CollectibleKinds15;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") float CollectibleChance15 = 0.3f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") int32 CollectibleTradeN15 = 5;
	/** the ruins' loose treasure maps (the share of ruins with one), the buried chest's things and gold, its mesh; the glow of what lies
	 *  to be taken (a mesh and a material with a "Color") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") float TreasureMapChance15 = 0.4f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") int32 TreasureChestItems15 = 3;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") float TreasureChestGold15 = 60.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") TObjectPtr<UStaticMesh> TreasureChestMesh15 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") TObjectPtr<UStaticMesh> RewardGlowMesh15 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") TObjectPtr<UMaterialInterface> RewardGlowMat15 = nullptr;
	/** each kind of structure's named item, "kind|item" (items of weight 0 on every map) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") TArray<FString> PlaceItems15;
	struct FCollectible15 { int32 Id = 0, Kind = -1; FVector2D At = FVector2D::ZeroVector; FName Item; FLinearColor Color = FLinearColor::White; };
	struct FRewardLaid15 { int32 Id = 0; float TopZ = 0.f; FVector At = FVector::ZeroVector; FName Item; TWeakObjectPtr<class UStaticMeshComponent> Mesh, Lid; TWeakObjectPtr<class UPointLightComponent> Light; };
	struct FTreasurePicture15 { int32 Id = 0; TObjectPtr<class UTextureRenderTarget2D> Rt = nullptr; FString Landmark; };
	mutable TMap<FIntPoint, FCollectible15> CollectibleCache15;
	/** a ruin's treasure spot: where to dig, the landmark's name, and the landmark itself (a region's: its cell and slot; a broken tower:
	 *  its site) so the picture can lay it when it is not standing */
	struct FTreasureSpot15 { FVector2D Spot = FVector2D::ZeroVector; FString Landmark; FVector2D LmAt = FVector2D::ZeroVector; bool bTower = false; FIntPoint Cell = FIntPoint::ZeroValue; int32 Slot = 0; };
	mutable TMap<int32, FTreasureSpot15> TreasureSpots15;
	const FTreasureSpot15* TreasureSpot15(int32 RuinId, const FVector2D& RuinAt) const;
	bool RuinHasMap15(const struct FRDWildPlace& P) const;
	TMap<int32, FRewardLaid15> CollectiblesLaid15, MapsLaid15, ChestsLaid15;
	UPROPERTY(Transient) TArray<TObjectPtr<class UTextureRenderTarget2D>> TreasureTargets15;
	TArray<FTreasurePicture15> TreasurePictures15;
	float RewardLook15 = 0.f, WildReadySince15 = -1.f;
	FString LastChestDug15;
	bool CollectibleOf15(FIntPoint Cell, FCollectible15& Out) const;
	bool TreasureSpotOf15(int32 RuinId, const FVector2D& RuinAt, FVector2D& Spot, FString& Landmark) const;
	void TickRewards15(float Dt, const FVector& Her);
	bool RewardFirst15(const FVector& From, int32& Kind, int32& Id) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") FString RewardDescribe15(const FVector& From) const;
	FString RewardInteract15(const FVector& From);
	void DrawTreasureMap15(int32 Id, const FVector2D& Spot, const FString& Landmark);
	class UTextureRenderTarget2D* TreasurePictureToShow15(FString& Caption) const;
	void AddCollectibleTrades15(TFunctionRef<void(const FString& Act, const FString& Label, const FString& Tag, const FString& Detail, bool bOn, const FString& Arg)> Add) const;
	bool TownCollectTrade15(const FString& Arg);
	/** the hit points and mana a temple's trades added for good (the game instance's), for her maxima */
	float LastingHealth15() const;
	float LastingMana15() const;
	void AddPlaceItem15(const FVector& BoxAt, int64 BoxKey, TArray<FName>& Got);
	// ---- the list of 2026-11-20's seventeenth phase (RDList15p.cpp): preparing for regions (idea 7), from SourceArt/wilderness/climate15.json (943)
	/** the armour sets' warmth against the cold and coolness in the heat ("set|warm|cool"; cool below 0: hotter), the hot regions and the
	 *  hours their heat comes on, how long it takes to sap her, the regions' herbs ("item|biome;biome") in their resource points' piles */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") TArray<FString> ClimateGear15;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") TArray<FString> WildHeatBiomes15;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") float HeatFrom15 = 10.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") float HeatTo15 = 17.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") float HeatSeconds15 = 90.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") TArray<FString> ClimateHerbs15;
	struct FClimateMeter15 { float V = 0.f, BiteAt = 0.f, OutSince = -1.f, SaidAt = -100.f; bool bTold = false; int32 Bites = 0; };
	FClimateMeter15 WildColdMeter15, WildHeatMeter15;
	bool bWildHotNow15 = false;
	FString WildHeatWhy15;
	mutable TMap<FName, FVector2D> ClimateGearMap15;
	mutable int32 ClimateGearFor15 = -1;
	void GearClimate15(float& Warm, float& Cool) const;
	float ColdRate15() const;
	float HeatRate15() const;
	void StepClimateMeter15(FClimateMeter15& M, bool bIn, bool bSay, float Step, float Rate, float Seconds, float Now, const TCHAR* Start, const TCHAR* Bite, const TCHAR* End);
	void StepHeat15(const struct FRDWSample& Qs, bool bInTown, const FVector& Her, float Now);
	void AddClimateHerb15(const struct FRDWildPlace& P, TArray<FName>& Got) const;
	/** tests: the cold and the heat (see RDList15p.cpp); both from nothing */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") FString GetWildClimate15() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List15") void ResetClimate15();
	// ---- the list of 2026-11-20's sixteenth phase (RDList15o.cpp, RDList14k.cpp): waystones and crossroads posts (idea 9 in part)
	/** the waystones (the world's, one a region's cell) and the crossroads posts laid in play (941... 942 sets them), the stone's height (m) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") bool bWaystones15 = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") bool bCrossPosts15 = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") float WaystoneHeight15 = 2.6f;
	struct FSignArm14 { FString Name; float M = 0.f; float Yaw = 0.f; };
	struct FCrossArm15 { FString Name; float M = 0.f; FVector2D Dir = FVector2D(1, 0); };
	struct FCrossPost15 { FVector2D At = FVector2D::ZeroVector; bool bPlaced = false; TArray<FCrossArm15> Arms; };
	TMap<int32, FRewardLaid15> WaystonesLaid15;
	mutable TMap<int32, FCrossPost15> CrossPosts15;
	TMap<int32, TWeakObjectPtr<AActor>> CrossPostActors15;
	float WaystoneLook15 = 0.f, CrossLook15 = 0.f;
	AActor* SpawnSignPost14(const FVector2D& AtM, float PostYaw, const TArray<FSignArm14>& Arms, const FString& Tag);
	bool IsWaystoneLit15(int32 Id) const;
	void TickWaystones15(float Dt, const FVector& Her);
	void LayWaystone15(const struct FRDWildPlace& P);
	void GlowWaystone15(int32 Id);
	bool WaystoneFirst15(const FVector& From, float& Best, int32& Kind, int32& Id) const;
	FString LightWaystone15(int32 Id);
	FString WaystoneDescribe15(int32 Id) const;
	bool CrossPostOf15(int32 Ci, FCrossPost15& Out) const;
	void TickCrossPosts15(float Dt, const FVector& Her);
	/** tests: the waystones within Km "id|name|x|y|found|lit|laid"; the crossroads posts within Km (see RDList15o.cpp) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") TArray<FString> GetWaystones15(float Km) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") TArray<FString> GetCrossPosts15(float Km) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List15") void ForgetWaystones15(const TArray<int32>& Ids);
	void DropWaystonesAndPosts15();
	void EnsureWaystoneVeto15() const;
	void CrossroadsNear15(const FVector2D& P, double R, TArray<int32>& Out) const;
	mutable TMultiMap<FIntPoint, int32> CrossHash15;
	mutable int32 CrossHashFor15 = -1;
	// ---- the list of 2026-11-20's fifteenth phase (RDList15n.cpp): story encounters (idea 8), from SourceArt/wilderness/stories15.json (941)
	/** the courier's letters ("{hero}" her hero's name), who a letter is from when she has met no one, the pursuers of one chased, the
	 *  cart's tilt off its wheel, her rival (name, body, lines met first and again, said when it wins and when she does), how far beyond
	 *  the place the rival starts (times her distance) and how near the place she must come first (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") TArray<FString> StoryLetters15;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") FString StoryDefaultSender15 = TEXT("the elder of Brokenspire");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") int32 StoryPursuers15 = 3;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") float StoryCartTilt15 = 14.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") FString StoryRivalName15 = TEXT("Varka the Swift");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") FString StoryRivalDef15;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") FString StoryRivalHello15;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") FString StoryRivalAgain15;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") FString StoryRivalWon15;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") FString StoryRivalLost15;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") float StoryRivalLead15 = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") float StoryRivalReachCm15 = 800.f;
	struct FStory15 { FName Kind; int32 Id = 0, PoiId = -1; FVector At = FVector::ZeroVector; float Since = 0.f, CartYaw = 0.f; FString Title, Detail, State;
		TWeakObjectPtr<class ARDTownsfolk> Person; TArray<TWeakObjectPtr<class ARDMonster>> Pursuers; TArray<bool> PursuerKilled; TWeakObjectPtr<class UStaticMeshComponent> Cart; };
	TArray<FStory15> Stories15;
	TArray<FString> StoryLog15;
	int32 StoriesMade15 = 0;
	void RecordMet15(const FString& Who);
	class ARDTownsfolk* SpawnWildRoamFolk15(const FString& Def, const FVector2D& AtCm, float Yaw, uint32 Seed, const FString& Title, const TArray<FString>& Lines, bool bFallback);
	TArray<int64> StoryUsedKeys15;
	int32 MakeStory15(const FRDWildPoiKind& K, const FVector2D& At, FRandomStream& Rs);
	void TickStories15(float Dt, const FVector& Her);
	bool StoryCartFirst15(const FVector& From, float& Best, int32& Kind, int32& Id) const;
	FString MendStoryCart15(int32 Id);
	void MarkWildPoiUsed15(int32 Id);
	/** tests: the stories going and their log (see RDList15n.cpp), and one chased's pursuer */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") TArray<FString> GetStories15() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") class ARDMonster* GetStoryPursuer15(int32 Id, int32 N) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List15") void ForgetStories15();
	// ---- the list of 2026-11-20's fourteenth phase (RDList15m.cpp): camps cleared that change the world (idea 6)
	/** the days after a camp is cleared before its nearest ruin within ReclaimRuinKm15 is resettled (0: off), the waypoint's trader's body
	 *  (a townsfolk def's name's start) and lines, the settlers' lines (940 from SourceArt/wilderness/reclaim15.json) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") float ReclaimDays15 = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") float ReclaimRuinKm15 = 3.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") FString ReclaimTraderDef15 = TEXT("Townsman");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") TArray<FString> ReclaimTraderLines15;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") TArray<FString> ReclaimSettlerLines15;
	struct FReclaimLaid15 { FVector2D At2 = FVector2D::ZeroVector, FireAt = FVector2D::ZeroVector; FVector TentAt = FVector::ZeroVector, TraderAt = FVector::ZeroVector; TArray<TWeakObjectPtr<USceneComponent>> Comps; TArray<TWeakObjectPtr<AActor>> Folk; TWeakObjectPtr<class ARDTownsfolk> Trader; };
	TArray<TWeakObjectPtr<class ARDTownsfolk>> WildReclaimFolk15;
	mutable TArray<TPair<FVector2D, FString>> ReclaimMarks15;
	mutable int32 ReclaimMarksFor15 = -1;
	static void DropReclaim15(FReclaimLaid15& L);
	int32 WildPlaceDraws15(const struct FRDWildPlace& P, FRandomStream& R, int32 KindsNum, int32& KindPick) const;
	TMap<int32, FReclaimLaid15> CampsLaid15, RuinsLaid15;
	mutable TMap<FIntPoint, int32> ReclaimShareCache15;
	float ReclaimLook15 = 0.f;
	int32 SettlerTalks15 = 0;
	bool IsClearableCamp15(const struct FRDWildPlace& P) const;
	int32 WildPlaceMonsterCount15(const struct FRDWildPlace& P) const;
	bool CampCleared15(const struct FRDWildPlace& P) const;
	int32 CampClearedDay15(int32 Id) const;
	void TickReclaim15(float Dt, const FVector& Her);
	void LayCampWaypoint15(const struct FRDWildPlace& P);
	void LayRuinFolk15(const struct FRDWildPlace& P);
	class ARDTownsfolk* SpawnReclaimFolk15(const FVector2D& At, float Yaw, uint32 Seed, const FString& Def, const FString& Title, const TArray<FString>& Lines);
	bool ReclaimFirst15(const FVector& From, float& Best, int32& Kind, int32& Id) const;
	FString RestAtCamp15(int32 Id);
	FString TalkSettler15(int32 Key);
	void DrawReclaimShares15(TFunctionRef<void(const FVector2D& AtM, const FString& Text)> Each) const;
	int32 ReclaimCampsInCell15(FIntPoint Cell) const;
	/** tests: the days passed at once; the camps within Km and the resettled ruins (see RDList15m.cpp) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List15") void SkipDays15(int32 Days);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List15") void ForgetReclaim15(const TArray<int32>& CampIds);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") TArray<FString> GetReclaim15(float Km) const;
	// ---- the list of 2026-11-20's thirteenth phase (RDList15l.cpp): monster contracts (idea 5)
	/** the beasts, "name|kind|hp|tier up|weakness|offer|sign~sign~sign" (939 from SourceArt/wilderness/contracts15.json), how many a
	 *  board posts, the share more her blows do once its signs are read, the bounty's gold at tier 1 (35 % more a tier) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") TArray<FString> Contracts15;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") int32 ContractsPerBoard15 = 2;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") float ContractWeakShare15 = 0.75f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List15") float ContractGold15 = 80.f;
	struct FContractKind15 { FString Name, Weak, Offer; FName Kind; float Hp = 2.f; int32 TierUp = 2, Monster = -1; TArray<FString> Signs, Biomes;
		ERDDamageType WeakType29 = ERDDamageType::None; };          // (the list of 2026-12-17, PR 15 (RDList29n.cpp): its weakness's type)
	struct FContract15 { int32 Id = -1, Town = -1, Line = -1, Tier = 1; FVector2D Lair = FVector2D::ZeroVector; FVector2D Sign[3]; };
	mutable TArray<FContractKind15> ContractKinds15;
	mutable bool bContractsParsed15 = false;
	mutable TMap<int32, FContract15> ContractCache15;
	TMap<int32, FRewardLaid15> ContractSignsLaid15;
	TMap<int32, TWeakObjectPtr<class ARDMonster>> ContractBeasts15;
	float ContractLook15 = 0.f;
	void ParseContracts15() const;
	int32 ContractTownHere15() const;
	bool ContractOf15(int32 Id, FContract15& Out) const;
	int32 ContractSignsRead15(int32 Id) const;
	int32 ContractGoldOf15(const FContract15& C) const;
	int32 AddContractLines15(TFunctionRef<void(const FString& Act, const FString& Label, const FString& Tag, const FString& Detail, bool bOn, const FString& Arg)> Add) const;
	bool TownContract15(FName Act, const FString& Arg);
	void TickContracts15(float Dt, const FVector& Her);
	static void DropReward15(FRewardLaid15& R);          // (a laid reward's mesh, lid and light, the rewards' and the contracts')
	void MakeGlow15(FRewardLaid15& R, const FVector& At, const FLinearColor& Col, float Scale);
	FString ReadContractSign15(int32 Key);
	bool OnContractKilled15(class ARDMonster* Monster, bool bHers);
	void DrawContractMarks15(TFunctionRef<void(const FVector2D& AtM, const FString& Name)> Each) const;
	// ---- the list of 2026-12-17, PR 24 (RDList29u.cpp): books, quests and references to the resistance potions and the wards (979 lore,
	// SourceArt/list29/lore29.json)
	/** the books' kinds (items of kind Book; a book's name is "<kind>#<seed>", FindItem takes the part before '#'), each one's subject
	 *  ("potion", "ward" or "any"), the words by key (each key's alternatives joined by "||") and the numbers by name */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TArray<FName> Lore29Books;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TArray<FString> Lore29Subjects;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TMap<FString, FString> Lore29Text;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TMap<FString, float> Lore29Num;
	/** rd.Lore29 (1 by default; 0: no book drawn, no notice, no giver, no lore line, no mark, no cache) */
	static bool Lore29On();
	/** a book or a quest: what it names (a component or an essence of a type), its cache's key and its place in this world */
	struct FLoreEntry29
	{
		int32 Key = 0, Seed = 0, Quest = 0, Town = -1;
		bool bQuest = false, bGiver = false, bWard = false, bBring = false, bPlaced = false;
		ERDDamageType Type = ERDDamageType::None;
		FName Thing, Recipe, Book;
		FVector2D At = FVector2D::ZeroVector;
		FString Terrain, Where, Biome, Site, Title, Name;
	};
	struct FLoreSpot29 { bool bOk = false; FVector2D At = FVector2D::ZeroVector; FString Where, Biome, Site; };
	struct FLoreLaid29 { FRewardLaid15 Chest, Glow; FLoreEntry29 E; };
	mutable TMap<int32, FLoreSpot29> LoreSpots29;
	mutable uint32 LoreSpotsSeed29 = 0;
	TMap<int32, FLoreLaid29> LoreLaid29;
	float LoreTickT29 = 0.f;
	FString LastLoreRead29, LastLoreCache29;
	float LoreNum29(const TCHAR* Key, float Def) const;
	FString LoreText29(const FString& Key, uint32 Pick, const TMap<FString, FString>& Tokens) const;
	int32 FindBookBase29(FName InItem) const;
	bool IsBook29(FName InItem) const;
	FName MakeBook29(int32 Base, uint32 Rand, int32 Anchor) const;
	TArray<FString> LoreBiomes29(ERDDamageType T) const;
	void LoreThing29(FLoreEntry29& E, uint32 H) const;
	TMap<FString, FString> LoreTokens29(const FLoreEntry29& E) const;
	bool BookEntry29(FName InItem, FLoreEntry29& Out, bool bPlace) const;
	/** a book's title (the inventory's name), its pages (the inventory's words) */
	FString BookTitle29(FName InItem) const;
	FString LorePage29(FName InItem) const;
	bool PlaceLore29(FLoreEntry29& E, const FVector2D& Anchor) const;
	bool QuestEntry29(int32 Id, FLoreEntry29& Out, bool bPlace) const;
	FString QuestText29(const FLoreEntry29& E) const;
	int32 LoreTownHere29() const;
	int32 AddLoreBoardLines29(TFunctionRef<void(const FString& Act, const FString& Label, const FString& Tag, const FString& Detail, bool bOn, const FString& Arg)> Add) const;
	/** a town's books today: "temple", "library", "shop" (one a slot, None where the slot has none) */
	TArray<FName> LoreTownBooks29(const FString& Kind, int32 Day = 0) const;
	void AddLoreTownLines29(const FString& Kind, TFunctionRef<void(const FString& Act, const FString& Label, const FString& Tag, const FString& Detail, bool bOn, const FString& Arg)> Add);
	bool TownLore29(FName Act, const FString& Arg);
	int32 GiverQuest29(const class ARDTownsfolk* T) const;
	FString WildLoreTalk29(class ARDTownsfolk* T);
	void AddLoreQuestLines29(TArray<FString>& Out) const;
	/** a book read from the inventory: recorded, its place marked in the wilds' world (kept, not used up) */
	bool ReadBook29(FName InItem);
	bool BookRead29(FName InItem) const;
	void LoreWanted29(TFunctionRef<void(const FLoreEntry29& E)> Each) const;
	void DrawLoreMarks29(TFunctionRef<void(const FVector2D& AtM, const FString& Name)> Each) const;
	FName LoreReward29(const FLoreEntry29& E) const;
	TArray<FName> LoreThings29(const FLoreEntry29& E) const;
	void LayLoreCache29(const FLoreEntry29& E);
	void TickLore29(float Dt, const FVector& Her);
	void LoreFirst29(const FVector& From, float& Best, int32& Kind, int32& Id) const;
	FString LoreDescribe29(int32 Id) const;
	FString OpenLoreCache29(int32 Id);
	/** a dungeon shelf's book (None: none), on a stream of its own */
	FName LoreShelfBook29(FIntPoint Section, int32 Index) const;
	/** tests: a book given her ("<kind>#<seed>": the kind's index, its draw, its anchor town (15: a town by its hash)); read through the
	 *  inventory's use */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") FString TestGiveBook29(int32 InBase, int32 InRand, int32 InTown);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") bool TestReadBook29(FName InItem);
	/** tests: "key|title|type|thing|recipe|placed|x m|y m|where|biome|site|read|ward|opened" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FString GetLoreBook29(FName InItem) const;
	/** tests: "id|title|type|thing|bring|ward|x m|y m|where|biome|reward|taken|opened" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FString GetLoreQuest29(int32 Id) const;
	/** tests: the marks the maps draw, "key|x m|y m|name" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") TArray<FString> GetLoreMarks29() const;
	/** tests: a cache, "laid|x m|y m|z cm|opened|things (comma)" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FString GetLoreCache29(int32 Key) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") FString TestOpenLoreCache29(int32 Key);
	/** tests: the board's notices of the town she is in, "slot|id|offered/taken/done|title|x m|y m|where" ("slot|id|none": not placed) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") TArray<FString> GetLoreBoard29() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") bool TestTakeLoreQuest29(int32 Id);
	/** tests: N shelves' draws: {shelves, books, books through ShelfLootOf, bad} */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") TArray<int32> TestLoreShelves29(int32 N) const;
	/** tests: a town's books over days 1..Days (0: today's), "day|slot|name|title|found" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") TArray<FString> TestLoreTownBooks29(const FString& Kind, int32 Days) const;
	/** tests: a role's pool where she stands, "n|<lore lines>|<pool>", then the lore lines in it */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") TArray<FString> TestLoreRoleLines29(ERDTownRole InRole) const;
	/** tests: the wild people within RadiusM of her: "n|<people>|<givers>", then "id|x m|y m|z cm|taken|opened|quest's title|their title" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") TArray<FString> TestLoreGivers29(float RadiusM) const;
	/** tests: a number of lore29.json's set (its old value, -1: none) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") float TestSetLoreNum29(const FString& Key, float Value);
	/** tests: "<the last book read>|<the last cache opened: key|things>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FString GetLastLore29() const;
	/** tests: every text a player reads of PerBook books of each kind, every town's notices and PerBook wild givers, "<what>|<text>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") TArray<FString> TestLoreTexts29(int32 PerBook) const;
	/** tests: every book read, quest taken and cache opened forgotten, the caches laid taken away */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") void TestForgetLore29();
	/** tests: every board's contracts (see RDList15l.cpp), and a contract's beast while it is out */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") TArray<FString> GetContracts15() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") class ARDMonster* GetContractBeast15(int32 Id) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List15") void ForgetContract15(int32 Id);
	/** tests: the collectibles, the ruins' maps and the buried chests within Km (see RDList15k.cpp); the last chest dug "id|tier|gold|things" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") TArray<FString> GetRewards15(float Km) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") FString GetLastChestDug15() const { return LastChestDug15; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") bool HasTreasurePicture15() const { FString C; return TreasurePictureToShow15(C) != nullptr; }
	/** tests: the cave level's "key|tier|base|cap|title" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") FString GetCave15() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") FIntPoint GetTerraceWalls15() const { return FIntPoint(TerraceWalls15, TerraceButtresses15); }
	/** the Old Watchtower climbed: its doorway open (hidden boxes round its ring, not its quarters' collision), a spiral stair up to
	 *  a floor at the second storey's top */
	void FitWildTower(ARDWildChunk* C, const FVector& Mid, float Z0, float Hs, float DoorYaw, float KeptYaw = -1e6f, int32 Storeys = 2);
	/** the nearest wild door within Reach of a point (its chunk and index), F's */
	ARDWildChunk* WildDoorNear(const FVector& From, float Reach, int32& Index) const;
	FString WildDoorDescribe(const FVector& From) const;
	FString WildDoorInteract(const FVector& From);
	void TickWildDoors(float Dt);
	/** "the house|<chunk x>|<y>|<x>|<y>|<z>|<doors>|<furniture>|<lit>|<floor z>|<what it is>" of every wild house laid, and "door|<x>|<y>|<z>|<open
	 *  0..1>|<to>" of every door (tests) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List10") TArray<FString> GetWildHouseLines() const;
	/** the list of 2026-12-19, PR 5 (RDList30c.cpp): every laid house piece within RadiusM of (X, Y) m and whether it has its inside */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List30") TArray<FString> GetHouses30Lines(float X, float Y, float RadiusM) const;
	/** the list of 2026-12-19, PR 6 (RDList30d.cpp): the town's pieces as a support graph: "sum|<nodes>|<on the ground>|<supported>|<unsupported>|
	 *  <groups>|<excused>|<far>|<base z>", then "uns|<group>|<its size>|<component>|<mesh>|<instance>|<x>|<y>|<z>|<foot z>|<ground z>|<sx>|<sy>|<sz>|
	 *  <what is under it>|<its z>" for the unsupported, the largest groups first, and "exc|..." the excused */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List30") TArray<FString> GetSupports30(float GapCm = 5.f, int32 MaxLines = 80) const;
	/** the list of 2026-12-28, PR 3 (RDList34b.cpp): what stands on furniture in the sets built, the town's clutter and a tower, each foot against the highest
	 *  face under it: "sum|<nodes>|<things on furniture>|<floating>|<sunk>|<on pieces without faces>|<set down by the rule>", then a line a fault
	 *  "float|<mesh>|<its piece>|<gap cm>|x|y|z|<component>" / "sunk|..." and "by|<mesh> on <piece>|<count>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List34") TArray<FString> GetRests34(float TolCm = 3.f, int32 MaxLines = 80) const;
	FRDRest34 TowerRest34;
	/** The list of 2026-12-24, PR 2 (RDList31a.cpp), tests: every townsperson "night|<name>|<role>|<title>|<worker>|<homeless>|<away>|<fade25>|<hidden>|
	 *  <least Fade of its slots (2: none faded)>|<faded slots>|<collides>|<x>|<y>|<z>|<cm from the camera>|<building>|<mesh>"; every drawn body of
	 *  any actor with a faded slot "faded|<class>|<actor>|<mesh>|<least Fade>|<faded slots>|<slots>|<x>|<y>|<z>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List31") TArray<FString> GetNight31Lines() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List31") TArray<FString> GetFaded31Lines() const;
	/** The list of 2026-12-19, PR 7 (RDList30e.cpp): a burst of Frames frames of the game's own output in the box Roi (shares of the viewport) from a
	 *  camera of its own at At (turning DegPerSec, 0 still), after Warm frames let pass; read by GetBurst30: "done|frames|w|h|fps|luma|luma_dark|
	 *  dark_share|spark_dark|speck_dark|spark_all|speck_all|noise_dark", "running|n" or "fail|why"; pictures <File>_first, _max, _median, _map */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List30") bool StartBurst30(FVector At, FRotator Rot, float Fov, float DegPerSec, int32 Frames, int32 Warm,
		float RoiX0, float RoiY0, float RoiX1, float RoiY1, const FString& Dir, const FString& File);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List30") FString GetBurst30() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List30") void StopBurst30();
	/** rd.Shimmer30 (RDList30e.cpp): DLSS's preset under Ultra Performance; "shimmer30|<switch>|<upscaler>|<r.NGX.DLSS.Preset>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List30") FString GetShimmer30() const;
	// ---- the list of 2026-12-24, PR 3 (RDList31b.cpp, 983 plants): the volcanic biomes' plants
	/** the base materials whose plants bob or stand off their foot, read off their graphs by 983 plants (rd.Clump31): drawn without their
	 *  world position offset by list 29's and 30's rule */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List31") TArray<FString> WildBobBases31;
	/** the low plants of every biome whose pack's own offset lifts them off their foot, by mesh (983 plants; rd.Clump31): drawn without it,
	 *  whatever their base is called and though the wind's set names their material */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List31") TArray<TObjectPtr<UStaticMesh>> WildBobMeshes31;
	/** the dead trees' materials with a sway of each tree's own (983 plants' copies; rd.DeadTrees31) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List31") TArray<TObjectPtr<UMaterialInterface>> WildDeadTreeMats31;
	void SyncBob31() const;
	/** tests: "<rd.Clump31>|<rd.DeadTrees31>|<the collection's DeadTrees31, -1 none>|<entries marked>|<dead trees' materials>|<plants asked>|<turned>|
	 *  <sunk>|<not laid>|<bobbing bases ,-joined>"; the counts since the last reset */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List31") FString GetPlants31Info(bool bReset);
	/** tests: the marked plants within MaxM of her on chunks drawn at every vertex, against the ground drawn: a mesh "m|<mesh>|<kind>|<plants>|<its
	 *  edge's highest over the ground cm>|<95th percentile>|<over 5>|<over 10>|<the highest whole plant cm>|<whole over 2>|<buried by over half>|
	 *  <drawing an offset>|<base>", then the Worst edges over 2 cm "w|<mesh>|<x>|<y>|<z>|<edge>|<whole>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List31") TArray<FString> GetClumps31Lines(float MaxM, int32 Worst = 12) const;
	/** tests: the dead trees within MaxM of her, nearest first: "<mesh>|<x>|<y>|<z>|<top z>|<m>|<offset on>|<disable distance cm>|" and
	 *  URDPlants31::DeadTreeRule31's line at its place */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List31") TArray<FString> GetDeadTrees31Lines(float MaxM) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List10") TArray<FString> GetWildTowerLines() const;
	TArray<FString> WildTowerLines;
	/** the farmsteads on the map: found as places are (within WildDiscoverM), drawn with wmap_farmstead */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List10") bool bWildFarmsOnMap = false;
	/** the liveliness ideas built ("what can be done to make the town / the wilderness more lively?"): travellers on the wilds' roads,
	 *  walking from town to town by day and camped round a fire beside the road at night (WildTravellerGroups at most, within
	 *  WildTravellerM of her); hens loose in a town's square, running from her (TownHens); the town's watch with lanterns at night */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List10") bool bWildTravellers = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List10") int32 WildTravellerGroups = 3;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List10") float WildTravellerM = 450.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List10") TArray<FName> WildTravellerRoles;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List10") int32 TownHens = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List10") bool bNightLanterns = false;
	struct FTraveller { TArray<TWeakObjectPtr<class ARDTownsfolk>> Folk; int32 Road = -1; int32 Seg = 0; int32 Dir = 1; bool bCamped = false; FVector Camp = FVector::ZeroVector;
		TArray<TWeakObjectPtr<UActorComponent>> CampBits; uint32 Seed = 0; FString Name; };
	TArray<FTraveller> WildTravellers;
	int32 WildTravellersMade = 0;
	/** the farmsteads round her great field cell (the map's: searched once a cell, PR #43's review: four times a second it was) */
	FIntPoint WildFarmCell = FIntPoint(MAX_int32, MAX_int32);
	TArray<FRDWildPlace> WildFarmNear;
	float TravellerClock = 0.f, LanternClock = 0.f;
	void TickWild10(float Dt, const FVector& Her);
	void TickWildTravellers(const FVector& Her);
	void CampTravellers(FTraveller& T);
	void SpawnTownHens();
	void TickNightLanterns();
	/** "group|<i>|<x>|<y>|<z>|<folk>|<camped 0/1>|<walking>|<road>|<name>" (tests); a group sent at her for a test */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List10") TArray<FString> GetWildTravellerLines() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List10") bool ForceWildTravellers();
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List10") TArray<FString> GetTownHenLines() const;
	// ---- the list of 2026-11-10's third phase (RD/RDList10c.cpp)
	/** "the fighter and only the fighter should be able to craft basic weapons and armor she has already looted at a forge - a forge
	 *  is a new crafting station": a forge (ForgePieces wherever they stand, the town smithy's forge, one by the anvil of a set with no
	 *  forge) opens the crafting panel on its own recipes (Station "Forge", 914's); only ForgeHeroes work it, and a recipe shows only
	 *  for what she has looted (HasLooted: the game instance's LootedItems, every weapon, shield and armour that went into her pack) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List10") bool bForge = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List10") TArray<FName> ForgeHeroes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List10") TArray<FName> ForgePieces;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List10") FName ForgeStationPiece = TEXT("Forge");
	bool FindNearestForge(const FVector& From, float MaxDistance, FVector& At) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List10") TArray<FVector> GetAllForges() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List10") bool HasLooted(FName Item) const;
	void NoteLooted(FName Item);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List10") TArray<FName> GetLootedItems() const;
	FString ForgeRefusal() const;
	/** heroes by their titles in a sentence ("the Mage and the Martial Artist"): the potions' and the forge's refusals */
	FString HeroesInWords(const TArray<FName>& Names) const;
	/** "everyone should be able to craft food items from food components at an oven": the dungeons' kitchens' bread ovens are ovens too
	 *  (bDungeonOvens: their recipes the town's, 914's) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List10") bool bDungeonOvens = false;
	bool FindNearestOven(const FVector& From, float MaxDistance, FVector& At) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List10") TArray<FVector> GetAllOvens() const;
	/** F at a forge or a dungeon's oven (nearer than the anvil and any door or container): "" if none */
	FString StationInteract(const FVector& From, float DoorD);
	FString StationDescribe(const FVector& From, float DoorD) const;
	/** "new type of item that can be held in the left hand and put in the quick slot: revealing light, looks like an ankh, found on
	 *  Tier 2 monsters or in containers" (the user's choice: it lights the way as the torch does and within AnkhRevealRange shows the
	 *  traps (outlined, as the Rogue sees them) and the chests and trunks not looted (on the map)): an item of kind Light held as the
	 *  torch is (its fit's mesh in her left hand), its light pale */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List10") float AnkhLight = 40.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List10") float AnkhLightRadius = 1400.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List10") FLinearColor AnkhColor = FLinearColor(0.8f, 0.88f, 1.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List10") FVector AnkhGlowAt = FVector(0.f, 0.f, 25.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List10") float AnkhRevealRange = 1000.f;
	/** a tier-2 monster's chance to drop one (when she has none) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List10") float AnkhDropChance = 0.06f;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List10") int32 AnkhTrapsShown = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List10") int32 AnkhCachesShown = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List10") int32 AnkhDrops = 0;
	/** the chests and trunks it has shown (set and container key) */
	TSet<FIntVector> AnkhRevealed;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List10") FName GetAnkhItem() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List10") bool IsContainerRevealed(FIntPoint Section, int32 Key) const { return AnkhRevealed.Contains(FIntVector(Section.X, Section.Y, Key)); }
	float AnkhClock = 0.f, AnkhNext = 0.f;
	void TickAnkh(float Dt);
	/** a killed monster of the game's tier 2 may drop the ankh (a pile of its own) */
	void AnkhDropFor(class ARDMonster* Monster);
	/** the castle's way back to the town (an arch in the great hall): F there */
	FVector CastleWayBack = FVector::ZeroVector;
	UPROPERTY(Transient) TObjectPtr<AActor> CastleWayBackActor;
	/** a monster killed, a container opened, a prisoner freed, a tier opened: the purse and the quests' counters */
	void TownOnKill(ARDMonster* Monster, bool bBossKill);
	void TownOnContainer(ARDSection* Section, int32 Key, const FVector& At);
	void TownCount(const FString& Key, int32 Amount = 1);
	void TownCountMax(const FString& Key, int32 Value);
	UPROPERTY(Transient) TArray<TObjectPtr<class ARDTownsfolk>> TownPeople;
	UPROPERTY(Transient) TArray<TObjectPtr<ARDMonster>> TownGuards;
	UPROPERTY(Transient) TObjectPtr<AActor> MistgateFx;
	UPROPERTY(Transient) TObjectPtr<AActor> CircleFx;
	FName TownPanel;
	int32 TownTab = 0, TownCursor = 0, TownGuardsPlanned = 0;
	/** the panel's lines were made with the wilds ready (BuildTownLines); TickTownPanel makes them again once they are */
	bool bTownLinesWildReady = true;
	/** tests: a dry run's Quit writes its autosave too (884 autosave13; off: a dry run writes nothing) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Menu") bool bMenuDryRunAutosave = false;
	bool bTownTraveling = false, bTownPlaced = false;
	uint64 TownPanelClosedFrame = 0;
	// (the showcase tour)
	void TickTownTour(float RealDt);
	void EndTownTour(const FString& Why);
	bool bTourOn = false, bTourCmdRead = false, bTourJumped = false;
	int32 TourPhase = 0, TourStuckN = 0;
	float TourT = 0.f, TourCastleSeconds = 0.f, TourCheckT = 0.f, TourDodgeUntil = -1.f, TourDodgeSign = 1.f;
	/** the tour's look at the town's life (the third list): the places being worked it shows, in turn */
	TArray<int32> TourLife;
	int32 TourLifeI = -1;
	/** how far before the Mistgate the run starts (m; the map hides the move: -RDTourRun=<m>, 0 the whole way) */
	UPROPERTY(BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") float TourRunMeters = 100.f;
	/** a run longer than this (s) goes through the Mistgate at once (said in the log and the tour's state) */
	UPROPERTY(BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") float TourRunTimeout = 60.f;
	/** how the tour ended when it did not reach the Mistgate ("" while it runs or when it did) */
	FString TourResult;
	FString TourGo;
	TArray<FVector> TourPath;
	FVector TourCheckAt = FVector::ZeroVector;
	void SpawnTownPeople();
	void SpawnTownGuards();
	/** the services */
	bool TownBuy(FName Item);
	bool TownSell(const FString& Ref);
	bool TownHeal();
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") int32 TownHealCost() const;
	bool TownRepair(const FString& Ref);
	int32 RepairCost(const FString& Ref) const;
	bool TownBless();
	bool TownDeposit(const FString& Ref);
	bool TownWithdraw(int32 Index);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Brokenspire") bool TownQuestAction(FName Act, FName Id);
	void SetTownNote(const FString& Text);
	/** what the trader has for sale now (the open tier's potions, food, repair items, scrolls) */
	TArray<FName> TownStock() const;
	/** the list of 2026-11-26's third phase (RDList17b.cpp): the squares' twelve stands. A town's tier by the roads' chain (Brokenspire 1 ...
	 *  Heaven 25; 0 for a name not in it), the town she is in (else the game's) */
	static int32 TownTierOf17(const FString& Town);
	int32 TownTier17() const;
	/** whether a stand of trade Trade (0-11) sells the thing, whether her hero can use it, and a stand's stock at the town's tier (bAllFit:
	 *  whether any of the band fits her; none fitting, all of it) */
	bool StallSells17(int32 Trade, const FRDItemDef& It) const;
	bool StallFits17(const FRDItemDef& It) const;
	bool IsReagent17(FName Part) const;
	mutable TSet<FName> Reagents17;
	mutable int32 Reagents17N = -1;
	TArray<FName> StallStock17(int32 Trade, bool* bAllFit = nullptr, bool bFitOnly = false) const;
	/** the list of 2026-12-01, PR 7 (RDList21s.cpp): a city's stand of one trade sells what the sea gives (Graymourne's food stall: the
	 *  fishmonger's), its name, words and stock its own (954 sea, from SourceArt/list21/sea21.json); every other stand as before */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List21") FString SeaStallTown21;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List21") int32 SeaStallTrade21 = -1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List21") TArray<FName> SeaStallItems21;
	/** the list of 2026-12-01 (954 sea): every sea food of the map: sold by the fishmonger alone (no other stall nor store sells them) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List21") TArray<FName> SeaFoods21;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List21") FString SeaStallName21;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List21") FString SeaStallBody21;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List21") TArray<FString> SeaStallShow21;
	bool IsSeaStall21(int32 Trade) const;
	FString StallTitle21(int32 Trade) const;
	FString StallWords21(int32 Trade) const;
	TArray<FName> StallStockAt21(int32 Trade, bool* bAllFit = nullptr) const;
	/** tests: "<sea 0/1>|<the stand's name>|<item>;<item>..." for a trade of the town she is in */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List21") FString GetSeaStall21(int32 Trade) const;
	// ---- the list of 2026-12-24, PR 12 (RDList31e.cpp, 984 goods, SourceArt/list31/port_goods31.json): a port's goods (rd.PortGoods31)
	/** a town's stand's own stock: "<town>|<trade>|<add or replace>|<how many a day, 0 all>|<item>;<item>..." (add: before the trade's own) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List31") TArray<FString> PortStands31;
	/** what they cost: "<item>|<gold>", whatever the game's tier (never under what a trader pays for a trade good) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List31") TArray<FString> PortPrices31;
	/** the port's own new things: in no draw, chest, store, shelf or other stand */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List31") TArray<FName> PortItems31;
	bool IsPortGood31(FName Item) const { return PortItems31.Contains(Item); }
	int32 PortPrice31(FName Item) const;
	TArray<FName> PortStock31(int32 Trade, const TArray<FName>& Was, bool* bAllFit) const;
	/** tests: "<port goods 0/1>|<add or replace>|<how many a day>|<the game day>|<item>:<gold>;...|<the pool's item>;..." for a trade of the town
	 *  she is in: the port's own things on the stand today */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List31") FString GetPortStand31(int32 Trade) const;
	/** PortPrices31 read once (its lines' number) */
	mutable TMap<FName, int32> PortPriceOf31;
	mutable int32 PortPricesRead31 = -1;
	bool PortStandLine31(int32 Trade, TArray<FString>& Fields) const;
	TArray<FName> PortToday31(const TArray<FString>& Fields, TArray<FName>* Pool = nullptr) const;
	// ---- PR 13: the fog-cough (RDList31e.cpp, rd.FogCough31): seconds outdoors in a port's fog of CoughFogMin31 or more to catch it, seconds of clear
	// air that end it (an hour of the game's day), the seconds between two coughs, how far a cough is heard (m), how much slower she is
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List31") float CoughStaySeconds31 = 240.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List31") float CoughClearSeconds31 = 150.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List31") FVector2D CoughEvery31 = FVector2D(18.0, 32.0);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List31") float CoughHearM31 = 18.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List31") float CoughSlow31 = 0.05f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List31") float CoughFogMin31 = 0.5f;
	/** she stands outdoors in a port's thick fog */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List31") bool IsInPortFog31() const;
	// ---- PR 13: the ships' logs (RDList31f.cpp): the log's item, the structure's kind it marks, the town the wrecks are looked for round and how far (km),
	// the lost ships' names
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List31") FName ShipLogItem31;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List31") FName ShipLogKind31 = TEXT("shipwreck");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List31") FString ShipLogTown31 = TEXT("Graymourne");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List31") float ShipLogKm31 = 60.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List31") TArray<FString> ShipLogShips31;
	/** a log used: 1 read (used up), 0 refused, -1 no log */
	int32 UseShipLog31(FName Item);
	void TickShipLogs31(float Dt, const FVector& Her);
	void SearchWreck31(class URDGameInstance* GI, int32 Slot, const FVector2D& Her);
	bool WreckSpot31(const FRDWildPlace& P, FVector2D& Spot) const;
	FString LogShip31(int32 WreckId) const;
	/** tests: "search|<waiting>|<ring>|<cells asked>", then a line a log read: "log|<wreck's id>|<x>|<y>|<chest x>|<chest y>|<marked 0/1>|<dug 0/1>|<ship>" (m) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List31") TArray<FString> GetShipLogs31() const;
	/** tests: the logs read forgotten, their marks, chests and diggings with them (how many) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List31") int32 ForgetShipLogs31();
	float ShipLogLook31 = 0.f;
	int32 WreckRing31 = -1, WreckStep31 = 0, WreckAsked31 = 0;
	TArray<FRDWildPlace> WreckCand31;
	/** the list of 2026-12-01, PR 8: the town of the stands' keepers' defs here ("<the city>.Stalls") */
	FString StallsTown21() const;
	/** the list of 2026-12-03b, PR 10 (RDList23j.cpp, 961 vendors): the market's own trader here, the def "Market23" of "<the city>.Stalls"
	 *  (-1: none, or rd.Vendors23 0: the town's trader as before) */
	int32 MarketKeeper23() const;
	/** tests: the traders of the town's markets (a store's keeper, no stand's), as GetStallKeepers20's lines with the building first:
	 *  "<building>|<index in TownPeople>|<def>|<body drawn>|<title>|<calling>|<materials drawn>|<def's town>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List23") TArray<FString> GetMarketKeepers23() const;
	// ---- the list of 2026-12-03b, PR 11 (RDList23k.cpp, rd.KeeperHome23): Heaven's keepers sleep at home
	/** a keeper of Heaven's market, a shop, the bank, the gear shop, the clinic or a square's kiosk (not a resident, not the hotel's innkeeper) */
	bool IsNightKeeper23(const class ARDSection* S, const class ARDTownsfolk* T) const;
	/** AssignTownBeds' first step: the town's night keepers marked (their beds then chosen after everyone else's) */
	void MarkNightKeepers23(class ARDSection* S);
	/** a night keeper's bed: an apartment's upper unit's free bed first, then a ground-floor unit no household has, a house nobody lives in, a
	 *  lived-in house, the hotel; the nearest to its post of the first kind there is (false: none); taken for it (Who), its way in set, and
	 *  with its Sleep clip (bClip) its bed's top traced */
	bool NightHome23(class ARDSection* S, class ARDTownsfolk* T, int32 Who, bool bClip);
	/** a town bed's kind for a night keeper (as NightHome23 orders them, 0-4; -1 not one), its storey and whether it is a child's */
	int32 NightBedKind23(const class ARDSection* S, int32 Bi, int32* Storey, bool* bChild) const;
	/** the shop, service or kiosk at a spot (its kind and building, a stand's trade) whose keeper is away for the night: its title ("The grocery");
	 *  empty when it is open */
	FString ShutSays23(uint8 SpotKind, int32 SpotBld) const;
	/** tests: "keeperhome23|<on>|<keepers>|<with a night home>|<apartment upper>|<apartment ground>|<empty house>|<lived-in house>|<hotel>|<none>",
	 *  each keeper "keeper|<i>|<role>|<title>|<work building>|<its kind>|<stall>|<night building>|<its kind>|<bed kind>|<bed>|<bed's storey>|
	 *  <away>|<asleep>|<in bed>|<building it is in>|<walking>|<x>|<y>|<z>|<post x>|<y>|<z>|<bed x>|<y>|<z>|<back: cm from its post>|<back: 1 walked,
	 *  2 put, 3 put as the hour jumped>|<has a bed>|<put inside>", each town bed "bed|<i>|<building>|<its kind>|<building it stands in>|<made>|<taken by>|<x>|<y>|<z>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List23") TArray<FString> GetKeeperNights23() const;
	// ---- PR 11 end
	static FString StallName17(int32 Trade, bool bModern);
	static FString StallBody17(int32 Trade);
	/** the trade of the stand nearest a point within R (-1: none), and where it stands */
	int32 StallAt17(const FVector& At, float R, FVector* Where = nullptr) const;
	/** tests: every stand of the town, "<trade>|<name>|<x>|<y>|<z>|<yaw>|<new 0/1>|<keeper's index in TownPeople or -1>"; a stand's stock,
	 *  its first line "tier|<town tier>|<any fits 0/1>" then "<item>|<kind>|<tiers>|<price>|<fits>|<sold by the trade>"; the town's tier */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List17") TArray<FString> GetStalls17() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List17") TArray<FString> GetStallStock17(int32 Trade) const;
	/** the list of 2026-12-01, PR 9 (RDPort21.cpp, 955 ships): Graymourne's ships, "<kind>|<length cm>|<beam>|<raise over the waterline>|
	 *  <gangway landing x>|<y>|<z>" in the ship's frame (its origin on its waterline); none: the Viking boats of before */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List21") TArray<FString> Ships21;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List21") TArray<FString> GetShips21() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List17") int32 GetTownTier17() const { return TownTier17(); }
	/** the stand whose store the panel shows (-1: not a stand's) */
	int32 StoreStall17 = -1;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List17") int32 GetStoreStall17() const { return StoreStall17; }

	/** random_dungeonmagic_level4: the painted interface (panels, bar frames and fills, slots, icons...; pipeline/unreal/830).
	 *  The HUD draws a piece where it has one and its plain boxes where it has not (the other dungeon levels have none). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Interface") TMap<FName, FRDUIArt> UIArt;
	/** random_dungeonmagic_level4: its lettering by role ("title", "text", "label"; pipeline/unreal/830). Without it the HUD
	 *  writes in the engine's font. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Interface") TMap<FName, FRDUIFont> UIFonts;
	/** random_dungeonmagic_level5 (the Summoner): her face's expression channels and the occasions that show them (834).
	 *  With them the generator gives her pawn a URDFaceComponent in play (its blinks seeded from the session seed). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Face") TArray<FRDFaceChannel> FaceChannels;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Face") TMap<FName, FRDFaceCue> FaceCues;
	/** a MetaHuman face on her (840: MHC_Summoner's face mesh, its brows and lashes, her body's cut-away material); its
	 *  channels' Curves drive it. Empty: her own face (the shapes and the painted patches) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Face") FRDMetaFace FaceMeta;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") URDCombatComponent* GetPlayerCombat() const { return PlayerCombat; }
	/** her average damage a blow over the weapons */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") float GetAverageWeaponDamage() const;
	/** hit points / damage of the average monster of a section */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") float GetMonsterHealth(FIntPoint Section) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Combat") float GetMonsterDamage(FIntPoint Section) const;
	/** weighted means of the monster kinds' factors (a monster's values are divided by them; with tiers, of the kinds of
	 *  that section's tier) */
	void MeanMonsterFactors(float& Health, float& Damage, FIntPoint Section = FIntPoint(0, 0)) const;
	void OnMonsterKilled(ARDMonster* Monster);
	/** a number that floats up where a blow landed (HUD) */
	struct FHitText { FVector At; float Amount; float Time; bool bOnPlayer; ERDDamageType Type29 = ERDDamageType::None; };
	TArray<FHitText> HitTexts;
	void AddHitText(const FVector& At, float Amount, bool bOnPlayer);
	/** demo reels and tests: the dungeon as it is when play begins (the start section's doors, containers and monsters
	 *  rebuilt from its seed, the sections generated in play removed, the map and the counters cleared, her at the start).
	 *  Seed (not 0) becomes the session seed: the sections generated from then on are the same every time. */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Combat") void RestartPlay(int32 Seed = 0);
	/** runtime sections are furnished within this many milliseconds a frame (a reel sets it high: built in one frame) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") void SetFrameBudget(float Milliseconds) { FrameBudgetMs = Milliseconds; }

	// ---- blood and wounds (random_dungeoncombat_level; filled by pipeline/unreal/798)
	/** a blow throws drops of this mesh (one instanced mesh for all of them) and a spray of camera-facing sprites */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Gore") TObjectPtr<UStaticMesh> BloodDropMesh;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Gore") TObjectPtr<UMaterialInterface> BloodDropMaterial;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Gore") TObjectPtr<UStaticMesh> BloodSprayMesh;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Gore") TObjectPtr<UMaterialInterface> BloodSprayMaterial;
	/** decals left where a drop lands, and the pools under a body */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Gore") TArray<TObjectPtr<UMaterialInterface>> BloodDecals;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Gore") TArray<TObjectPtr<UMaterialInterface>> BloodPools;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Gore") float BloodDecalSeconds = 45.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Gore") int32 MaxBloodDecals = 140;
	/** scales the number of drops of a burst */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Gore") float BloodAmount = 1.f;
	/** overlay material of a wounded monster (parameters Wound0..Wound9: the wounds in the mesh's reference pose, and
	 *  Bleed); every monster gets an instance of its own with its first wound */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Gore") TObjectPtr<UMaterialInterface> WoundMaterial;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Gore") URDBloodComponent* GetBlood() const { return Blood; }

	// ---- sound (filled by pipeline/unreal/797)
	/** "Player.Step", "Monster.Troll.Roar", "Env.DoorOpen", "Env.Torch"... (an occasion without an entry is silent) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sound") TMap<FName, FRDSoundSet> Sounds;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sound") float SoundVolume = 1.f;
	/** fires (Env.Torch / Env.Brazier / Env.Hearth loops) heard at once: the nearest ones to her get a voice */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sound") int32 FireLoopVoices = 6;
	/** placed sounds are also heard from their direction (stereo). Play begins without it when the editor runs with
	 *  -deterministicaudio: the engine's non-realtime audio device, which the Movie Render Queue records, loses every
	 *  spatialised source (measured: a mono source panned by the built-in panner is missing from its two-channel output,
	 *  from any direction; the same source without spatialisation is there). A render then has them centred, with the
	 *  distance falloff only. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sound") bool bSpatializeSounds = true;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Sound") bool AreSoundsSpatialized() const { return bSpatializeNow; }
	/** on the music and atmosphere sets (SoundVolume is for the sounds of the world) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sound") float MusicVolume = 1.f;
	/** a fight is on while a monster within this distance is after her; the battle music stays this long after the fight */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sound") float CombatMusicDistance = 2600.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Sound") float CombatMusicHold = 3.5f;
	/** times the music went from wandering to battle or back */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Sound") int32 MusicShifts = 0;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Sound") bool IsCombatMusic() const { return bCombatMusic; }
	/** the track playing now, and the atmosphere under it (asset names; "" none) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Sound") FString GetMusicTrack() const { return MusicLayerName(bCombatMusic ? 1 : 0); }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Sound") FString GetAtmosphereTrack() const { return MusicLayerName(bCombatMusic ? 3 : 2); }
	/** seconds into its track the playing music is */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Sound") float GetMusicPosition() const { return MusicPos[bCombatMusic ? 1 : 0]; }
	/** plays one of the sounds of Key at a place (or flat, for a 2D set); false when there is no such sound */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Sound") bool PlaySoundAt(FName Key, FVector At, float VolumeScale = 1.f, float PitchScale = 1.f);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Sound") bool HasSound(FName Key) const;
	/** tests: record what the audio device puts out (the main submix), then write it as <Dir>/<Name>.wav (Python cannot
	 *  reach the engine's AudioMixerBlueprintLibrary here) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Sound") void StartRecordingOutput(float Seconds);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Sound") void StopRecordingOutput(const FString& Dir, const FString& Name);
	/** how often each key was played since play began (tests, the demo reel's record) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Sound") int32 GetSoundCount(FName Key) const { const int32* N = SoundCounts.Find(Key); return N ? *N : 0; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Sound") TMap<FName, int32> GetSoundCounts() const { return SoundCounts; }
	/** the fires that have a voice now: where they are */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Sound") TArray<FVector> GetFireLoops() const;
	/** the level a sound of Key has at a distance from her, against its level beside her (0..1) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Sound") float GetSoundLevelAt(FName Key, float Distance) const;
	USoundAttenuation* GetAttenuation(const FRDSoundSet& Set);
	/** tests: where the audio device has the listener and its attenuation point now */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Sound") FString DescribeListener() const;
	/** tests: how loud the game is while its window does not have the focus (the engine's default is silent) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Sound") static void SetUnfocusedVolume(float Multiplier);

	// ---- random_dungeonmagic_level5: the player's volumes (the Escape menu's sliders), kept in the game's user settings:
	// overall, action (her, the monsters, the fighting, the spells), environment (fires, doors, containers, the dungeon's
	// own sounds and the atmosphere layers), music. 0..1 each; a sound plays at overall x its category.
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Menu") float GetUserVolume(int32 Category) const { return UserVolumes[FMath::Clamp(Category, 0, 3)]; }
	/** sets one (0 overall, 1 action, 2 environment, 3 music), applies it to what is playing and saves it */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Menu") void SetUserVolume(int32 Category, float Value);
	/** the category a sound occasion belongs to (1 action, 2 environment, 3 music) */
	static int32 SoundCategory(FName Key);
	/** overall x the category of an occasion */
	float UserVolumeOf(FName Key) const { return UserVolumes[0] * UserVolumes[SoundCategory(Key)]; }

	// ---- random_dungeonmagic_level5: the Escape menu (Escape opens and closes it; it pauses the game). Its lines: the four
	// volumes, then RESUME, CHOOSE ANOTHER HERO (the menu level), QUIT (ends play in the editor, quits the game).
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Menu") bool bEscapeMenu = false;
	/** the open menu pauses the game (off for a reel: the Movie Render Queue renders a world that goes on) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Menu") bool bMenuPausesGame = true;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Menu") void SetMenuOpen(bool bOpen);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Menu") bool IsMenuOpen() const { return bMenuOpen; }
	/** the list of 2026-11-08b: since when the gamepad's Start has been held with nothing open (-1: not), and how often its hold
	 *  opened the menu (tests) */
	double StartHeldSince = -1.0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Menu") int32 MenuOpensByStart = 0;
	/** the gamepad's Start as the device sends it (a Slate input processor, before any widget, the focus or the input mode): a
	 *  press and a release of its own. The player controller's state cannot be trusted for a hold: closing the inventory
	 *  changes the input mode, a change of focus flushes the held keys with simulated releases, and a Start held through it
	 *  read as let go (PR #29's review; test_b9a). A test's SimulateKey reaches only the controller: used when the device has
	 *  sent no Start this play */
	TSharedPtr<class IInputProcessor> StartKeys;
	double RawStartDownAt = -1.0, RawStartHandledAt = -1.0;
	bool bRawStartDown = false, bRawStartSeen = false;
	/** the hold and the tap forgotten (the menu or a town panel opened or shut: a Start pressed before is not acted on after) */
	void ResetStartHold();
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	/** r.VolumetricRenderTarget.Mode before this level's sky set it (RDSky.cpp), put back at EndPlay; -1 not set */
	int32 VrtModeWas = -1;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Menu") int32 GetMenuCursor() const { return MenuCursor; }
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Menu") void MoveMenuCursor(int32 Step);
	/** the list of 2026-11-12 ("pick from a screen of choices instead of scrolling choices"): the Load page and the Save page's
	 *  saves to save over are cards, RDMenuGridCols a row, Back under them; the keys move by a card or a row */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Menu") void MoveMenuGrid(int32 Dx, int32 Dy);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Menu") bool IsMenuGridPage() const { return bOptionsMenu && (MenuPage == 2 || MenuPage == 4); }
	static constexpr int32 RDMenuGridCols = 3;
	static constexpr int32 RDMenuGridMax = 18;          // (cards on the screen: six rows)
	/** a slider under the cursor one step (Step: -1 / 1) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Menu") void StepMenuValue(int32 Step);
	/** the line under the cursor (or Line): a button is pressed; false on a slider */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Menu") bool ActivateMenuLine(int32 Line = -1);
	/** the menu's lines: "volume|<label>|<value>" and "button|<label>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Menu") TArray<FString> GetMenuLines() const;
	/** the HUD's last drawing of the menu: each line's box on the screen and a slider's track (the mouse reads them) */
	TArray<FBox2D> MenuRowBoxes, MenuTrackBoxes;
	/** the list of 2026-11-30, PR 3 (RDHeroMenu20.cpp): a generator spawned by the hero screen to run its Menu only: it builds nothing,
	 *  its main page is Load a Game, Gameplay, Options, Back, Escape never opens it (the screen's QUIT keeps it), it does not pause or take
	 *  the pointer away. A plain member set before the spawn finishes (no UPROPERTY: nothing saved changes) */
	bool bMenuOnly20 = false;
	uint64 MenuOpenedFrame20 = 0;
	/** what the last button did ("quit", "hero", "resume"; tests) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Menu") FString LastMenuAction;
	/** a test does not leave or quit: the button only says what it would do */
	UPROPERTY(BlueprintReadWrite, Category = "RandomDungeon|Menu") bool bMenuDryRun = false;
	/** the editor's own key for stopping play (Escape) is moved to Shift+Escape, so that Escape reaches the game in
	 *  play-in-editor (pipeline/unreal/858; it is saved in the project's editor key bindings) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Menu") static FString MoveEditorStopKey(bool bShift);

	// ---- generation indicator (same materials as random_level: M_RT_RevealPP / M_RT_RevealCurtain)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Reveal") bool bRevealEffect = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Reveal") TObjectPtr<UMaterialInterface> RevealPostMaterial;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Reveal") TObjectPtr<UMaterialInterface> RevealCurtainMaterial;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Reveal") float RevealDuration = 7.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Reveal") float RevealCurtainHeight = 700.f;
	static constexpr int32 RevealSlots = 6;

	// ---- content
	/** named pieces (Floor_*, Ceil_*, Wall_*, Door_*, furniture, lights...) normalised to the dungeon frame */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Content") TMap<FName, FRDPiece> Pieces;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Content") TMap<FName, TObjectPtr<UNiagaraSystem>> Effects;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Content") TArray<FRDMonsterDef> Monsters;

	// ---- state
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") TMap<FIntPoint, TObjectPtr<ARDSection>> Sections;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") TMap<FIntPoint, FRDSectionMap> MapData;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") int32 SessionSeed = 0;
	/** tests and the reels: the session seed alone (what the containers hold follows it; nothing is rebuilt: RestartPlay
	 *  for that). A reel looks for a seed whose containers hold what it wants to show. */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") void SetSessionSeed(int32 Seed) { SessionSeed = Seed; }
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") int32 SectionsGenerated = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") int32 SectionsRemoved = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon") bool bMapOpen = false;
	/** the tactical big map's scroll, world cm from her (X north, Y east): the arrow keys (the D-pad on the gamepad) scroll
	 *  it while it is open, C (the right stick pressed) brings it back over her; it opens over her */
	UPROPERTY(BlueprintReadWrite, Category = "RandomDungeon") FVector2D MapPan = FVector2D::ZeroVector;
	/** how fast it scrolls (cm of the dungeon a second) and how far from her it may go */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") float MapPanSpeed = 4000.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") float MapPanMax = 40000.f;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") void CenterMap() { MapPan = FVector2D::ZeroVector; MapZoom = 1.f; }
	/** Brokenspire's map (the third list, 2026-11-02: zoomed and moved): 1 the whole town, up to MapZoomMax; MapPan is then
	 *  the view's middle from the town's. The wheel, + and - and the right stick zoom; a drag with the left mouse button, the
	 *  arrow keys and the D-pad move it (as fast on the screen at every zoom); C or R3 shows the whole town again */
	UPROPERTY(BlueprintReadWrite, Category = "RandomDungeon") float MapZoom = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") float MapZoomMax = 6.f;
	// ---- Brokenspire's map from above (RDTownSat.cpp; the user's of 2026-11-03: "a semi-realistic top down representation of
	// the terrain features, much like what you would see from a satellite"): one picture of the town straight down, taken a
	// few seconds after it is in place, lit at TownSatelliteHour, a fixed exposure (EV bias)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") bool bTownSatellite = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") int32 TownSatelliteSize = 4096;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") float TownSatelliteDelay = 4.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") float TownSatelliteHour = 12.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") float TownSatelliteExposure = 0.f;
	/** the sun's shadows in the picture (an orthographic capture's shadow maps can cover nothing: everything in shadow) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") bool bTownSatelliteShadows = false;
	/** the picture's colours: 0 lit (the final colour), 1 the materials' own colours (base colour, unlit), 2 the lit picture
	 *  with the base colour mixed in by TownSatelliteMix; Lumen's light kept or not */
	// (1 since the first pictures (2026-11-03): lit, the town's dark shingle and slate roofs came out near black beside the
	// bright grass at every exposure; the materials' own colours read as a noon satellite picture does, and need no light)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") int32 TownSatelliteSource = 1;
	/** how much brighter the map draws the picture (an added pass: the canvas clamps a tint at 1) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") float TownSatelliteBrighten = 0.25f;
	/** Lumen's light in the lit picture (never for the base colour: it has no light; a first frame has no Lumen history) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Brokenspire") bool bTownSatelliteLumen = true;
	UPROPERTY(Transient, BlueprintReadOnly, Category = "RandomDungeon|Brokenspire") TObjectPtr<class UTextureRenderTarget2D> TownSatellitePicture;
	UPROPERTY(Transient, BlueprintReadOnly, Category = "RandomDungeon|Brokenspire") TObjectPtr<class USceneCaptureComponent2D> TownSatCap;
	/** the picture's middle (world XY) and half its width (cm) */
	FVector2D TownSatCenter = FVector2D::ZeroVector;
	float TownSatHalf = 0.f;
	int32 TownSatStep = 0, TownSatCaptures = 0;
	bool bTownSatLit = false;
	float TownSatWait = 0.f, TownSatHourWas = 0.f;
	double TownSatMs = 0.0;
	float TownSatAbove21 = -1.f;          // (the list of 2026-12-01: the highest of the town on the ground, over its section, cm)
	TArray<TPair<TWeakObjectPtr<class UInstancedStaticMeshComponent>, FIntPoint>> TownSatCulls;
	int32 TownSatHidden = 0;
	void TickTownSatellite(float Dt);
	/** the hour and the plants' fading held for a capture under way put back (a capture begun again or a town rebuilt) */
	void ReleaseTownSatHold();
	/** the map draws the picture: one taken of this town and finished (the painted map while a new one is taken) */
	bool HasTownSatellite() const { return TownSatellitePicture && TownSatCaptures > 0 && TownSatStep >= 3 && !bTownSatHidden15; }
	/** a test's: the town map drawn painted though its picture from above is there (the list of 2026-11-20's symbols in both modes) */
	UPROPERTY(Transient, BlueprintReadWrite, Category = "RandomDungeon|List15") bool bTownSatHidden15 = false;
	/** the picture taken again (tests, a reel): from the next frame on */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Brokenspire") void RecaptureTownSatellite() { ReleaseTownSatHold(); TownSatStep = 0; TownSatWait = TownSatelliteDelay; }
	/** "<step: 3 done>|<size px>|<middle x>|<middle y>|<half width cm>|<capture ms>|<captures>|<components hidden>|<mips>|<camera z>|<culls held>" (tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") FString GetTownSatelliteState() const;
	/** the town map's input, a frame (TickTown's part; tests call it with keys sent) */
	void TickTownMapInput(APlayerController* PC, float Dt);
	/** the town map's screen pixels per cm of the town at zoom 1 (the HUD sets it as it draws) and screen pixels a unit of
	 *  the mouse's delta */
	float TownMapPxPerCm = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") float TownMapDragPx = 1.f;

	/** (editor) clear everything and build the start section with StartSeed; saved with the level */
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "RandomDungeon") void BuildStartSection();
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "RandomDungeon") void ClearAll();

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") FIntPoint WorldToSection(FVector Location) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") FIntPoint WorldToTile(FVector Location) const;
	/** first global tile of a section */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") FIntPoint SectionMinTile(FIntPoint Section) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") FVector TileCenter(FIntPoint Tile) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") bool IsSectionGenerated(FIntPoint Section) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") ARDSection* GetSection(FIntPoint Section) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") TArray<FIntPoint> GetSectionCoords() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") bool GenerateSectionNow(FIntPoint Section);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") int32 GetQueueLength() const { return Queue.Num(); }
	/** centre of the start section's great hall (player spawn) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") FVector GetStartRoomCenter() const;
	/** toggles the nearest door or container within MaxDistance of From (what F does); returns a description or "" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") FString InteractNearest(FVector From, float MaxDistance = 260.f);
	/** what F would do here ("open door", "close chest"...) or "" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") FString DescribeNearest(FVector From, float MaxDistance = 260.f) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") int32 GetNumMonsters() const;
	/** what M does (scripts / tests) */
	/** (the list of 2026-12-03, item 6: "the zoom size of the overhead map should remain the same the next time the overhead map is called up": opened, the
	 *  map is centred again on her (the town's on the town) and keeps the zoom it had; C / R3 still brings it back to the first zoom; rd.MapZoomKeep22 0 the old rule) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") void SetMapOpen(bool bOpen) { if (bOpen && !bMapOpen) { MapPan = FVector2D::ZeroVector; if (!MapZoomKeep22()) MapZoom = 1.f; else if (MapZoom > 1.01f) bCenterMapOnHer22 = true; if (IsWildMapShown()) OpenWildMap(!MapZoomKeep22()); } bMapOpen = bOpen; }
	/** (PR #183's review: a town map opened again at a kept zoom is centred on her, not the town's middle: the HUD sets MapPan from her place) */
	bool bCenterMapOnHer22 = false;
	static bool MapZoomKeep22();
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") TArray<ARDMonster*> GetMonsters() const;
	/** discovered rooms / all rooms (generated) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") void GetDiscoveryStats(int32& DiscoveredRooms, int32& GeneratedRooms) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") static FString KindName(ERDRoomKind Kind);
	/** (the list of 2026-12-28, PR 14) the room's name as her maps write it: KindName, a bunker's own in a bunker */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List34") FString RoomName34(ERDRoomKind Kind) const;

	bool IsStartSection(FIntPoint S) const { return S == FIntPoint::ZeroValue; }
	int32 SectionSeed(FIntPoint S) const;
	/** block rows / columns with a hallway across each section edge */
	static bool IsPortalBlock(int32 B) { return B == 1 || B == 3 || B == 5; }
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon") AActor* GetTrackedActor() const;
	const FRDPiece* Piece(FName Name) const { const FRDPiece* P = Pieces.Find(Name); return (P && (P->Mesh || P->ActorClass)) ? P : nullptr; }
	/** world time of the last section reveal (HUD flash) */
	float LastRevealTime = -100.f;
	FIntPoint LastRevealSection = FIntPoint::ZeroValue;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

public:
	// ---- mistward_castle: what the tiers' openings set waiting (a boss and its band, a guarded ring)
	struct FEncounter
	{
		int32 Tier = 2; bool bBoss = false; FIntPoint Section = FIntPoint::ZeroValue; int32 Room = -1; FVector At = FVector::ZeroVector;
		TArray<int32> Kinds; TArray<FVector> Spots; TArray<bool> Dead; TArray<TWeakObjectPtr<ARDMonster>> Live;
		FName Ring = NAME_None; FIntVector RingKey = FIntVector(0, 0, -1); FString Label;
		/** the third list: a throne room's usurper (its room, not a tier's opening) */
		bool bThrone = false;
		/** the castle's final boss (RDAurorim.cpp): tier 5 at its share, the door to Brokenspire beside it */
		bool bFinal = false;
		/** the list of 2026-12-28, PR 12: a bunker's boss has a name of its own, and its hit points, blow and size besides the bosses' */
		FString Name34; FVector Mul34 = FVector::OneVector;
	};
	TArray<FEncounter> Encounters;
	/** the list of 2026-12-03 (item 7, PR 3's run): a kept dungeon's encounters laid with their dead as she left them (RDList22.cpp); called
	 *  before each Encounters.Add */
	void ApplyKeptEncounter22(FEncounter& E) const;
	static FString EncKey22(const FEncounter& E);
	/** the tiers a kept dungeon had open: opened again on her return without their notice and sound */
	TSet<int32> TiersQuiet22;
	TMap<FString, FString> EncDeadKeep22;
	/** a set of rooms is generated (again): the encounters in it come back (the living ones) */
	void RespawnEncounters(ARDSection* S);
	/** the traps already spent or disarmed (section, index): they stay so */
	TMap<FIntVector, uint8> SpentTraps;
	/** the trap she is disarming (section, index), when she began, where she stood */
	FIntVector DisarmKey = FIntVector(0, 0, -1);
	float DisarmStart = -100.f;
	FVector DisarmFrom = FVector::ZeroVector;
	FRandomStream TrapR;
	void TickTraps(float Dt);
	bool BeginDisarmNear(const FVector& From);
	FString DescribeTrapNear(const FVector& From) const;

private:
	// ---- mistward_castle
	/** what a set of rooms she has not reached holds (rooms, chests and trunks, monsters): counted once, a few a frame */
	mutable TMap<FIntPoint, FIntVector> CensusCache;
	mutable TArray<FIntPoint> CensusQueue;
	float CensusLookTime = -100.f;
	void TickCensus();
	void CheckTierOpenings();
	void OnTierOpened(int32 Tier);
	/** false: no room of the tier before seen yet to set it in (nothing placed) */
	bool PlaceBoss(int32 Tier);
	bool PlaceRingGuard(int32 Tier);
	/** an explored room of a tier to set something in (not the one she is in, generated now); false: none */
	/** a room a tier's boss or guards may stand in (explored, not hers, room to stand): its set, its index, her distance, its floor's
	 *  height in the world */
	struct FExploredRoom { ARDSection* S = nullptr; int32 Room = -1; float D = 0.f; float Z = 0.f; };
	void ExploredRooms(int32 Tier, TArray<FExploredRoom>& Out) const;
	bool PickExploredRoom(int32 Tier, int32 Salt, ARDSection*& OutSection, int32& OutRoom) const;
	UPROPERTY(VisibleAnywhere, Category = "RandomDungeon|Reveal") TObjectPtr<UPostProcessComponent> RevealPost;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> RevealMID;
	UPROPERTY(Transient) TObjectPtr<ARDSection> Building;
	/** while the big map is open: an input context over the pawn's own that takes the arrow keys (the project's move action
	 *  has them too: scrolling walked her) */
	UPROPERTY(Transient) TObjectPtr<class UInputMappingContext> MapScrollContext;
	UPROPERTY(Transient) TObjectPtr<class UInputAction> MapScrollAction;
	bool bMapScrollInput = false;
	/** the list of 2026-11-12: the mouse kept off the camera over a dungeon's map with the pointer up (rd.MapTeleport) */
	UPROPERTY(Transient) TObjectPtr<class UInputMappingContext> MapMouseContext;
	bool bMapMouseInput = false;
	void UpdateMapScrollInput(APlayerController* PC);
	/** the list of 2026-12-03 (item 11: "when choosing an option in the game with a, the character should not jump afterwards"): while a
	 *  menu, panel, the inventory or a map is open, and until A and Space are let go after it shuts, a context over the game's takes
	 *  them (the menus read the keys themselves); RDList22.cpp */
	UPROPERTY(Transient) TObjectPtr<class UInputMappingContext> JumpGuardContext22;
	UPROPERTY(Transient) TObjectPtr<class UInputAction> JumpGuardAction22;
	bool bJumpGuard22 = false;
	int32 JumpGuardsMade22 = 0;
	void UpdateJumpGuard22(APlayerController* PC, bool bPausedNow);
	/** the list of 2026-12-03 (item 3): her view takes no look input while a map is open (rd.MapLook22 0: as before) */
	bool bMapLookIgnored22 = false;
	bool bWildMapZoomSet22 = false;          // (the wilds' map opened once this play: its zoom is kept from then on)
public:
	/** (PR #183's review: a possession resets the controller's look counter: the flag goes with it, set again on the next tick) */
	void ForgetMapLook22() { bMapLookIgnored22 = false; }
private:
	void UpdateMapLook22(APlayerController* PC, bool bOpen);
	/** the list of 2026-12-03 (item 7): the dungeon kept as she leaves it (SaveCarry) and laid again from it as she comes back (BeginPlay,
	 *  after the session seed is drawn); the rooms she had seen, by set, for RegisterMap's first build of a set (RDList22.cpp) */
	void KeepDungeon22();
	void RestoreDungeon22();
	bool bDungeonRestored22 = false;
public:
	/** (the sections read it as they register their maps) */
	TMap<FIntPoint, TArray<int32>> SeenKeep22;
	/** the list of 2026-12-03 (item 7), for the tests: what is kept for this dungeon now, "seed|looted|seen|killed|corpses|cells|traps|rings",
	 *  and whether this play began from a kept dungeon */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List22") FString GetDungeonKeep22() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List22") bool WasDungeonRestored22() const { return bDungeonRestored22; }
	/** the same counts of the dungeon as it is in play */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List22") FString GetDungeonNow22() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List22") void KeepDungeonNow22() { KeepDungeon22(); }
	/** the planned monsters of a set standing alive now (spawn index 0 or more; -1: the set is not built) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List22") int32 GetLivingPlanned22(FIntPoint Section) const;
	/** the list of 2026-12-03 (item 11), for the tests: the guard on now, and how many times it went on */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List22") bool IsJumpGuardOn22() const { return bJumpGuard22; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List22") int32 GetJumpGuardsMade22() const { return JumpGuardsMade22; }
private:
	UPROPERTY(Transient) TObjectPtr<URDCombatComponent> PlayerCombat;
	UPROPERTY(Transient) TObjectPtr<URDBloodComponent> Blood;
	/** the fall safety net: where the player last stood on the ground */
	FVector LastSafeSpot = FVector::ZeroVector;
	bool bHasSafeSpot = false;
	UPROPERTY(Transient) TMap<int32, TObjectPtr<USoundAttenuation>> Attenuations;
	UPROPERTY(Transient) TArray<TObjectPtr<UAudioComponent>> FireComps;
	float UserVolumes[4] = { 1.f, 1.f, 1.f, 1.f };
	bool bMenuOpen = false;
	// (mistward4: the Escape menu's page, the controls hint, the menu's items by name on the page shown)
	int32 MenuPage = 0;
	bool bControlsShown = true;
	TArray<FName> MenuItems() const;
	/** from the Options or Load page back to the main page, the cursor on the line that opened it */
	void BackToMainMenu();
	void LoadOptions();
	void OpenOptionsPage();
	int32 MenuCursor = 0;
	float MenuRepeat = 0.f;
	bool bMenuDragging = false;
	void LoadUserVolumes();
	void ApplyUserVolumes();
	void TickMenu(APlayerController* PC);
	void TickAllies(float Dt);
	/** wandering music, battle music, wandering atmosphere, battle atmosphere */
	UPROPERTY(Transient) TArray<TObjectPtr<UAudioComponent>> MusicComps;
	float MusicPos[4] = { 0.f, 0.f, 0.f, 0.f };
	int32 MusicIndex[4] = { 0, 0, 0, 0 };
	bool bMusicOn = false, bCombatMusic = false;
	float LastFightTime = -100.f;
	void TickMusic(float Dt);
	void StartMusicLayer(int32 Layer, float FadeSeconds, bool bFromStart);
	void StopMusic();
	FString MusicLayerName(int32 Layer) const;
	struct FFireVoice { FVector At = FVector::ZeroVector; uint8 Kind = 0; bool bOn = false; };
	TArray<FFireVoice> FireVoices;
	TMap<FName, int32> SoundCounts, LastSoundPick;
	FRandomStream SoundR;
	float FireTimer = 0.f;
	bool bSpatializeNow = true;
	// sound self test (-RDSoundTest=<dir>: records the game's output while sounds are played at known places, then quits)
	FString SoundTestDir;
	float SoundTestTime = 0.f;
	double SoundTestClock = 0.0;
	int32 SoundTestStep = -1;
	TArray<FString> SoundTestLog;
	void TickSoundTest(float Dt);
	void UpdateFireLoops(const FVector& Listener);
	int32 NextRevealSlot = 0;
	TArray<FIntPoint> Queue;
	ARDSection* SpawnSection(FIntPoint S, bool bEditorBuild, bool bReveal = false);
	void StartReveal(ARDSection* Section);
	void Enqueue(FIntPoint S);
	void UpdateDiscovery(const FVector& L);

public:
	// ---- the wilderness (RDWild*.cpp; the user's spec of 2026-11-03, docs/wilderness.txt): a continent of 300 x 300 km made
	// from one seed as she comes to it, in chunks round her (a 2 km square of them at most), the towns loaded as she nears
	// them and dropped 2 km off, its map revealed where she has been
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") bool bWild = false;
	/** the user's terrain templates (887 from SourceArt/wilderness/biomes.json) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TArray<FRDWildBiome> WildBiomes;
	/** the world's seed for tests (0: the game's own, new for each new game, kept in the save) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") int32 WildSeedFixed = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") float WildChunkM = 250.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") float WildStepM = 2.f;
	/** half the active square: a chunk is made when its middle is within this of her on both axes (the spec's 2 km square) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") float WildActiveM = 1000.f;
	/** and dropped when its middle is farther than this on an axis */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") float WildDropM = 1125.f;
	/** the chunks within this of her have their grass and their trees' collision */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") float WildNearM = 140.f;
	/** a town is loaded when she comes within this of its middle, dropped when farther than WildTownDropM (the spec's 2 km) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") float WildTownLoadM = 1600.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") float WildTownDropM = 2000.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") int32 WildMaxInFlight = 8;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") float WildBuildBudgetMs = 5.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TObjectPtr<UMaterialInterface> WildGroundMaterial = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TObjectPtr<UMaterialInterface> WildWaterMaterial = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TObjectPtr<UMaterialInterface> WildSeaMaterial = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TObjectPtr<UMaterialInterface> WildSpringMaterial = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TObjectPtr<UMaterialInterface> WildLavaMaterial = nullptr;
	/** the places' props by name ("house1", "tent2", "stone3", "bones1", ...: RDWildPlaces.cpp takes them by prefix) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TMap<FName, TObjectPtr<UStaticMesh>> WildPieces;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TObjectPtr<UNiagaraSystem> WildSteamFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TObjectPtr<UNiagaraSystem> WildFireFx = nullptr;
	/** she reveals the map this far round her; finds a place this near it (a town within its section) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") float WildRevealM = 500.f;          // (the list of 2026-11-16: the maps uncovered out to 500 m round her; 300 m before)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") float WildDiscoverM = 500.f;          // (the list of 2026-11-16: "increase the discovery of a point of interest on the mini map and large map out to 500m"; 90 m before)
	/** the wilderness's monsters notice her this far (cm; the halls' AggroDistance is 10 m) and give up at 1.8 times it */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") float WildAggroDistance = 2500.f;
	UPROPERTY(Transient, BlueprintReadOnly, Category = "RandomDungeon|Wild") TMap<FIntPoint, TObjectPtr<ARDWildChunk>> WildChunks;
	TSharedPtr<FRDWildWorld, ESPMode::ThreadSafe> Wild;
	TSharedPtr<struct FRDWStream, ESPMode::ThreadSafe> WildStream;
	TMap<FIntPoint, TSharedPtr<struct FRDWChunkData, ESPMode::ThreadSafe>> WildKept;     // (a built chunk's near plants and places)
	TSet<FIntPoint> WildInFlight;
	int32 WildTicket = 0, WildBuilt = 0, WildDropped = 0, WildMaxActive = 0, WildTicks = 0, GenTicks = 0;
	double WildComputeMs = 0.0, WildBuildMsMax = 0.0, WildBuildMsLast = 0.0;
	float WildLookTimer = 0.f;
	/** the map's fog: 50 m cells revealed, in blocks of 32 x 32 (a bit each) */
	TMap<FIntPoint, TArray<uint64>> WildRevealed;
	int32 WildRevealedCells = 0;
	int32 WildRevealVersion = 0;
	/** the places she has found (their ids) */
	TSet<int32> WildFound;
	FString WildLastFound;
	void StartWild();
	void TickWild(float Dt, APlayerController* PC);
	/** a chunk made from its computed data all at once (she is put on it; or streamed, with bWildBuildSteps off: bStreamed
	 *  counts it in the making's measures) */
	void BuildWildChunk(const TSharedPtr<struct FRDWChunkData, ESPMode::ThreadSafe>& D, bool bStreamed = false);
	/** the chunks being made over frames (2026-11-07: one chunk's making took 45 to 72 ms in a frame): each step is one
	 *  part (the ground with its collision, the water, the wading floor, one plant mesh's instances, the places), as many
	 *  as fit the frame's WildBuildBudgetMs */
	struct FWildBuild
	{
		TSharedPtr<struct FRDWChunkData, ESPMode::ThreadSafe> D;
		TWeakObjectPtr<ARDWildChunk> C;
		int32 Step = 0, Inst = 0;
		/** how many of the plant entry Inst's instances are added (a big entry goes in parts) */
		int32 InstAt = 0;
		double Ms = 0.0;
		TMap<UStaticMesh*, UHierarchicalInstancedStaticMeshComponent*> ByMesh;
		/** (the list of 2026-12-14: the components of entries with their own cull, a far form or a colour, by mesh and variant) */
		TMap<TPair<UStaticMesh*, int32>, UHierarchicalInstancedStaticMeshComponent*> ByVariant28;
	};
	TArray<FWildBuild> WildBuilding;
	/** one step of a chunk's making; true when it is whole */
	bool StepWildBuild(FWildBuild& B);
	/** chunks made in steps (true), or each in one go (the old way, for the test's comparison) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") bool bWildBuildSteps = true;
	/** the making's measures on the game thread (streamed chunks only; a chunk she is put on is made at once): the longest
	 *  step, the longest frame's share of making, the whole of a chunk (its steps summed), per part's longest ms */
	double WildStepMsMax = 0.0, WildFrameBuildMsMax = 0.0, WildChunkMsMax = 0.0;
	TMap<FString, double> WildPartMsMax;
	int32 WildStreamBuilt = 0, WildMakeFrames = 0;
	/** "streamed|step max ms|frame max ms|chunk max ms|building now|part=ms,...|frames with making|trims|dropped|trim stage"
	 *  |game ms|render ms|RHI ms|GPU ms (tests: the counts since play began, the trim's stage (0 none, 1 its collection
	 *  asked, 2 waiting to trim) and the last frame's threads (stat unit's) tell a long frame's cause); bReset clears the maxima */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") FString GetWildBuildStats(bool bReset = false);
	void SetWildNear(ARDWildChunk* C, bool bNear);
	// ---- the list of 2026-12-14's PR 7 (RDList28e.cpp, rd.WildDecals28): decals on the wilds' ground round her
	/** 977 decals: the kinds (SourceArt/wilderness/layers28.json's "decals") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List28") TArray<FRDWildDecal28> WildDecals28;
	/** the decals laid (a pool: hidden when let go, laid again elsewhere) */
	UPROPERTY(Transient) TArray<TObjectPtr<class UDecalComponent>> WildDecalPool28;
	TSharedPtr<struct FRDWDecals28, ESPMode::ThreadSafe> WildDecals28State;
	/** each frame from TickWild: the cells round her asked of the workers, the nearest within the reach laid (rd.WildDecals28Max at most),
	 *  the far ones let go, the near chunks' and characters' primitives made not to take decals */
	void TickWildDecals28(float Dt, const FVector2D& AtM);
	/** every decal let go and hidden (the switch off, a refresh) */
	void ReleaseWildDecals28();
	/** the kinds read again from WildDecals28, the cells' cache emptied and every decal let go; the kinds */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List28") int32 RefreshWildDecals28();
	/** tests: "<switch>|<kinds>|<laid>|<cap>|<reach m>|<pool>|<cells cached>|<cells in flight>|<only>|<wanted in reach>|<refused: town>|
	 *  <clear>|<surface>|<waiting>|<receivers turned off>|<cell ms max>|<cells computed>|<version>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List28") FString GetWildDecals28Info() const;
	/** tests: each kind "<name>|<at>|<material path or ->|<its domain the deferred decal 0/1>|<biomes>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List28") TArray<FString> GetWildDecals28Kinds() const;
	/** tests: each decal laid within MaxM of her: "<kind>|<x>|<y>|<z>|<nx>|<ny>|<nz>|<size cm>|<length cm>|<depth cm>|<dir yaw deg>|<key>|
	 *  <visible 0/1>|<fade screen size>|<material>" (world cm) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List28") TArray<FString> GetWildDecals28Lines(float MaxM) const;
	/** tests: a kind's places within RadiusM (at most 400 m) of a point (m), worked out here and now as the workers would: "<x m>|<y m>|<z cm>|
	 *  <size m>|<distance m>|<key>", nearest first, MaxN at most */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List28") TArray<FString> FindWildDecals28(const FString& Kind, float Xm, float Ym, float RadiusM, int32 MaxN);
	/** tests: what can take a decal within MaxM of her: "<chunk primitives>|<of them not the ground taking decals>|<characters' primitives>|
	 *  <of them taking decals>|<names of up to 8 that take them>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List28") FString GetWildDecals28Receivers(float MaxM) const;
	/** PR #268's review, for the test: every visible primitive in the world but the procedural meshes whose bounds meet a laid decal's
	 *  box and that takes decals ("owner|component|class"): none should */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List28") TArray<FString> GetWildDecals28Takers() const;
	/** each kind's material's compile errors as the renderer holds them ("kind|material|errors|finished|first error") */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List28") TArray<FString> GetWildDecals28MatErrors() const;
	void RevealWild(const FVector2D& AtM, float RadiusM);
	bool IsWildRevealed(double Xm, double Ym) const;
	/** the ground's z (cm) under a world point in the wilderness (the town's 0 inside a loaded town) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") float WildGroundZ(FVector At) const;
	/** the list of 2026-11-07 (RDWild8.cpp): her run speed in the wilderness for testing (rd.WildRunSpeed, -RDWildRunSpeed=):
	 *  one of 1, 5, 10, 15, 20, 30, 40 (the nearest); what is applied now (1 in a town's walls); how often she was held on the
	 *  world's height where the ground was not made yet */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") void SetWildRunSpeed(float Factor);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild") float GetWildRunSpeed() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild") float GetWildRunApplied() const { return WildRunApplied; }
	static float WildRunSpeedChoice(float Asked);
	void TickWildRunSpeed(APawn* P);
	/** the list of 2026-12-01 (RDWild8.cpp): rd.RunSpeed, her run speed on every map (the towns, the castle, the dungeons, the
	 *  wilds); rd.WildRunSpeed still sets it in the wilds and their towns. -RDRunSpeed= on the command line */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") void SetRunSpeed21(float Factor);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild") float GetRunSpeed21() const;
	void TickRunSpeed21(APawn* P);
	float WildRunApplied = 1.f, WildRunBaseAccel = 1200.f, WildRunBaseBrake = 1000.f, WildRunLogged = 1.f;
	/** the movement the run speed was applied to (a new pawn's is applied again from its own base) */
	TWeakObjectPtr<UObject> WildRunMove;
	bool bWildRunCmdRead = false;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Wild") int32 WildRunHeld = 0;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") bool IsWildReady() const;
	/** "ready|seed|init s|chunks|in flight|built|dropped|max active|compute ms avg|build ms max|revealed cells|found|towns" (tests) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") FString GetWildState() const;
	/** one line per chunk: "x|y|instances|triangles|near|collision" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") TArray<FString> GetWildChunkLines() const;
	/** what the world has at a point (world cm): "h m|z cm|biome|biome2|w1|water kind|water m|rock|snow|sand|road|field|canopy|lava|tier" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") FString GetWildSampleAt(FVector At) const;
	/** "name|kind|x m|y m|h m|style" per town */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") TArray<FString> GetWildTownLines() const;
	/** per biome "name|cells|nearest site x m|y m|distance km" (the templates' census) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") TArray<FString> GetWildBiomeLines() const;
	/** rivers, lakes and roads: "river|points|length km|width m", "lake|x|y|r|level", "road|from|to|length km" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") TArray<FString> GetWildFeatureLines() const;
	/** the places of the 4 km cells round a world point (cm), within RadiusM: "id|kind|name|x m|y m|h m|tier|found" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") TArray<FString> GetWildPlacesNear(FVector At, float RadiusM) const;
	/** a picture of the world from above (colours and relief), metres, to a PNG (tests, the docs) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") bool WildDebugMap(const FString& Path, int32 Px, float X0m, float Y0m, float X1m, float Y1m, bool bFog = false);
	/** her put at a world point (metres) on the ground there, the chunks round it made first (tests) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") bool WildPutHer(float Xm, float Ym);
	/** the process's memory in use, MB (tests: what the chunks and towns cost and give back) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") float GetMemoryMB(bool bCommitted = false) const { const FPlatformMemoryStats St = FPlatformMemory::GetStats(); return (float)((bCommitted ? St.UsedVirtual : St.UsedPhysical) / (1024.0 * 1024.0)); }
	/** the memory of dropped chunks and towns given back to the system: a collection asked for, then the allocator trimmed
	 *  (the allocator kept what was freed: the editor's committed memory grew 12 GB over a test and the machine ran out) */
	void WildAskTrim() { bWildTrimPending = true; WildTrimAt = -1.0; }
	bool bWildTrimPending = false;
	double WildTrimAt = -1.0, WildLastTrim = 0.0;
	int32 WildDroppedAtTrim = 0, WildTrims = 0;
	/** a point of the map revealed (metres) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") bool WildRevealedAt(float Xm, float Ym) const { return IsWildRevealed(Xm, Ym); }
	/** every chunk dropped (tests: the memory back) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") void WildDropAll();
	/** a piece's scale (WildPieces' meshes by their asset name) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TMap<FName, float> WildPieceScale;
	/** a small town's section, tiles (Brokenspire's is its SectionTiles) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") int32 WildSmallTownTiles = 120;
	/** the tile grid's origin: the loaded town's middle (cm; z 0). Every town is section (0, 0) of it */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Wild") FVector GridOrigin = FVector::ZeroVector;
	/** the wilderness's monsters' section (no tiles: they live on open ground) */
	UPROPERTY(Transient) TObjectPtr<ARDSection> WildSection;
	/** the loaded town is Brokenspire (its castle and Mistgate, its quests and guards) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Wild") bool bTownHome = true;
	int32 HomeSectionTiles = 168, HomeTownSeed = 0;
	FString HomeTownName;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Wild") int32 WildTownIdx = -1;
	/** the town section's plan (FRDWildTown::Plan): 0 Brokenspire's, 1 the holy city (Vel Morrath: RDHoly.cpp) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Wild") int32 TownPlan = 0;
	bool bTownLoading = false, bInTownWalls = true;
	double TownLoadStart = 0.0;
	float TownLoadSeconds = 0.f, LoadedTownDistM = 0.f;
	int32 WildTownsLoaded = 0, WildTownsDropped = 0, WildMonstersSpawned = 0;
	TSet<FIntPoint> WildStale;
	uint32 WildGameSeed() const;
	void AskWildChunk(FIntPoint C);
	void WildTownHole(struct FRDWChunkData& D) const;
	void TickWildPlaces(const FVector2D& AtM);
	void TickWildTowns(const FVector2D& AtM);
	void SpawnWildPlaces(ARDWildChunk* C, const TArray<FRDWildPlace>& Places);
	void WildPiecesOf(const FString& Prefix, TArray<UStaticMesh*>& Out) const;
	// ---- the farmsteads (the list of 2026-11-08b, RDWildFarm.cpp): a farmhouse, a barn, a fenced paddock with its animals
	// (the town's farm animals, ARDTownAnimal on the wild ground), a well, hay, a cart; the farm's family at their work, who
	// say a line of their own when she speaks to them (F)
	void SpawnWildFarm(ARDWildChunk* C, const FRDWildPlace& P);
	/** the farmsteads of chunks made, laid one a frame (TickWildFarms) */
	TArray<TPair<TWeakObjectPtr<ARDWildChunk>, FRDWildPlace>> WildFarmQueue;
	void TickWildFarms();
	/** the farm folk's lines, "<who>|<line>" (who: farmer, farmwife, farmhand, child, or any: every one's); 899 farms writes
	 *  them from SourceArt/wilderness/farms.json */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TArray<FString> WildFarmLines;
	/** how many animals a paddock holds, at most (each kind's PenMin to PenMax, kept to this) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") int32 WildFarmAnimalsMax = 6;
	struct FRDWildFarmRec
	{
		int32 Id = 0; FString Name; FVector2D At = FVector2D::ZeroVector; float Yaw = 0.f;
		FVector PenAt = FVector::ZeroVector; FVector2D PenHalf = FVector2D::ZeroVector; float PenYaw = 0.f;
		int32 Props = 0, FenceGap = 0;
		TWeakObjectPtr<ARDWildChunk> Chunk;
		TArray<TWeakObjectPtr<ARDTownAnimal>> Animals;
		/** each animal's own pen: its middle (cm) and half sizes (cm, along and across the farm's way) */
		TArray<FVector4> AnimalPens;
		TArray<TWeakObjectPtr<ARDTownsfolk>> Folk;
		/** the list of 2026-11-11's fourth phase: its design (FarmDesigns' index; -1 the old fixed layout), its buildings, the
		 *  containers and gardens in it; what it made (its components, and its doors', houses' and clears' ranges in its chunk), so
		 *  a test's farm can be taken away again */
		int32 Design = -1, Buildings = 0, Boxes = 0;
		TArray<TWeakObjectPtr<UActorComponent>> Comps;
		int32 Door0 = 0, Door1 = 0, House0 = 0, House1 = 0, Clear0 = 0, Clear1 = 0;
		/** the list of 2026-12-17, PR 4 (PR #288's review): its ranges in its chunk's Steps29 and Stairs29 (RDList29c.cpp), taken out with it */
		int32 Step0_29 = 0, Step1_29 = 0, Stair0_29 = 0, Stair1_29 = 0;
		/** the list of 2026-11-16's seventh phase: its farmhouse's beds (each bed's middle on the floor and its yaw: the foot +X) and the
		 *  house's floor height */
		TArray<FTransform> Beds14; float HouseFloor14 = 0.f;

		/** each animal's pen's yaw (a barn's stall turns with its barn; AnimalPens' half sizes are along and across it) */
		TArray<float> AnimalPenYaws;
		/** its pieces as instances, one component a mesh, material and collision (PR #49's review: a component a piece was several
		 *  hundred in one frame) */
		TMap<FString, TWeakObjectPtr<class UInstancedStaticMeshComponent>> Batch;
	};
	/** one piece of a farm as an instance of its batch (world transform) */
	class UInstancedStaticMeshComponent* WildFarmInstance(ARDWildChunk* C, FRDWildFarmRec& Rec, UStaticMesh* M, const FTransform& World, bool bCollide, UMaterialInterface* Mat, bool bUnseen = false);
	TArray<FRDWildFarmRec> WildFarms;
	/** the list of 2026-11-16's seventh phase (RDList14f.cpp): a farm's family member given its home in the farmhouse and its own bed (the K-th) if there is one */
	void SetWildFarmFolkHome14(class ARDTownsfolk* T, const FRDWildFarmRec& Rec, const FVector& DoorOut, const FVector& HouseIn, int32 K);
	/** the list of 2026-11-20: a wild household member's home (its door outside, its place inside side by side with the others, its K-th
	 *  bed if there is one), a farm's or a village's */
	void SetWildFolkHome15(class ARDTownsfolk* T, const TArray<FTransform>& Beds, const FVector& DoorOut, const FVector& HouseIn, int32 K);
	/** the wilds' townsfolk bodies by kind: grown men, grown women, children (the defs with a mesh and no town of their own) */
	void WildBodyPools15(TArray<int32>& Men, TArray<int32>& Women, TArray<int32>& Kids) const;
	/** the seventh phase's second part (RDList14g.cpp): a farm animal's kill key (from its farm's id and its place in the farm's
	 *  plan), whether it was killed in this game, and the farm animals her blows and bolts reach */
	int64 FarmAnimalKey14(const FRDWildFarmRec& Rec, int32 Slot, int32 K) const;
	bool IsFarmAnimalKilled14(int64 Key) const;
	/** the farm animals killed in this game, read once for each farm laid (WildKilled holds every kept kill, container and use) */
	TSet<int64> FarmKilled14; int32 FarmKilledFor14 = MIN_int32;
	void ReadFarmKilled14(int32 FarmId);
	void OnFarmAnimalKilled14(class ARDTownAnimal* A);
	/** "Item|min|max|chance" lines drawn from a hash: the wild animals' and the farms' things */
	TArray<FName> RollDropLines(const TArray<FString>& Lines, uint32 H0) const;
	int32 HitFarmAnimalsInArc14(const FVector& L, const FVector& Fw, float Reach, float MinCos, float Dmg, FName Sound);
	/** the list of 2026-11-16's eighth phase (RDList14h.cpp, 930): the wilds' people struck, killed and looted; a wild monster takes a
	 *  person nearer than her within WildFolkPreyCm14 for its foe */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") bool bWildFolkHurt14 = false;
	/** "who|health|gold min|gold max|Item|min|max|chance;..." by a whole word of a person's title, its role, or "default" (the table's
	 *  order first); health and gold grow with the wilds' tier */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") TArray<FString> WildFolkLoot14;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") float WildFolkPreyCm14 = 2000.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") float WildFolkRunSpeed14 = 260.f;
	/** a monster takes a person for its foe only within this of her (cm): what happens far from her is not played out */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") float WildFolkNearHerCm14 = 15000.f;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List14") int32 WildFolkKilled14 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List14") TArray<FName> LastWildFolkDrops14;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List14") int32 LastWildFolkGold14 = 0;
	/** every person of the wilds' lists (the farms', the structures' and scenery's, the director's, the travellers') */
	const TArray<class ARDTownsfolk*>& WildPeople14() const;
	mutable TArray<class ARDTownsfolk*> WildPeopleCache14; mutable uint64 WildPeopleFrame14 = MAX_uint64, WildPeopleGC14 = MAX_uint64;
	/** the garbage collections so far (the frame's lists of plain pointers are gathered again after one: the package of 2026-11-22) */
	static uint64 WildGCCycle14();
	/** a person a wild monster at From may take for its foe: it can die, it is out in the open, in sight, within WildFolkNearHerCm14 of her */
	bool IsWildPrey14(const class ARDTownsfolk* T, const FVector& From) const;
	FString WildFolkLootOf14(const class ARDTownsfolk* T, float& Health, int32& GoldLo, int32& GoldHi) const;
	int32 HitWildFolkInArc14(const FVector& L, const FVector& Fw, float Reach, float MinCos, float Dmg, FName Sound, AActor* Her);
	class ARDTownsfolk* WildFolkOnSegment14(const FVector& A, const FVector& B, float Pad, float& OutT, FVector& OutAt) const;
	void OnWildFolkKilled14(class ARDTownsfolk* T, AActor* By);
	static int64 WildFolkKey14(int32 Kind, int64 Id, int32 N);
	bool IsWildFolkDead14(int64 Key) const;
	/** a person laid with its chunk given its key, and laid dead when it was killed in this game */
	void KeepWildFolk14(class ARDTownsfolk* T, int64 Key);
	/** the ninth phase (RDList14i.cpp): locks and who notices; WildKilled as a set (read again when it changes) */
	bool IsWildKeyKept14(int64 Key) const;
	mutable TSet<int64> WildKept14; mutable int32 WildKeptRead14 = -1; mutable int64 WildKeptLast14 = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") bool bWildLocks14 = false;
	/** the share of the wild containers (not the gardens) locked, by a hash of each one's key */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") float WildLockShare14 = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") float WildPickSeconds14 = 2.f;
	/** a lock picked or broken: heard within this (cm), seen within that with a clear line to her */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") float WildHearCm14 = 3000.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") float WildSeeCm14 = 4000.f;
	/** a hostile person's blow (grown with the wilds' tier) and how far she must go for it to calm down (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") float WildFolkBlow14 = 6.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") float WildCalmCm14 = 8000.f;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List14") int32 WildLocksPicked14 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List14") int32 WildLocksBroken14 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List14") int32 WildLocksRefused14 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List14") int32 LastWildAlertHeard14 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List14") int32 LastWildAlertSeen14 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List14") int32 WildFolkBlowsOnHer14 = 0;
	bool IsWildBoxLocked14(FName Kind, int64 Key) const;
	FString WildLockDescribe14(FName Kind) const;
	FString WildLockInteract14(class ARDWildChunk* C, int32 Index);
	void TickWildPick14();
	/** everyone who hears or sees a lock picked or broken at At turns on her; how many */
	int32 AlertWildFolk14(const FVector& At);
	/** whether one with its eyes at Eye sees her (the rule a lock's witnesses are taken by; tests) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List14") bool WildSeesHer14(FVector Eye) const;
	/** the world's static and dynamic pieces between A and B (a line, or a ball of Radius swept), people, animals, pawns and piles
	 *  passed over: the wilds' sight lines and the people's steps */
	bool WildWayBlocked14(const FVector& A, const FVector& B, float Radius, const AActor* Skip) const;
	mutable TArray<AActor*> WildPass14; mutable uint64 WildPassFrame14 = MAX_uint64, WildPassGC14 = MAX_uint64;
	/** the floor under a person's step at At (its feet at FeetZ): a farmhouse's over the ground, else the ground */
	float WildFloorZ14(const FVector& At, float FeetZ) const;
	/** the heroes who pick a wild lock and who break one (931 from locks14.json); a hostile person calms down after she has been
	 *  hidden this long */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") TArray<FName> LockPickers;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") TArray<FName> LockBreakers;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") float WildLostCalmSeconds14 = 6.f;
	/** tests: every person calmed, a pick under way dropped */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List14") void CalmWildFolk14();
	/** the list of 2026-11-16's eleventh phase: an older world's save loaded (RDSave.cpp's DropOldWorld): the line she is told, and how
	 *  many of the captain's wild quests were given back (tests) */
	FString WildOldWorldNotice;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List14") int32 WildOldWorldQuestsBack = -1;
	int32 GiveBackWildQuests14();
	/** tests: an older world's save's drop, here and now; the captain's wild quests given back */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List14") int32 DebugOldWorld14();
	/** tests: whether a road between towns passes within Rm metres of (Xm, Ym) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List14") bool IsNearTownRoad14(float Xm, float Ym, float Rm) const;
	/** the fourteenth phase: the roads' signs laid within this of her (m) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") bool bWildSigns14 = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") float WildSignShowM14 = 300.f;
	/** tests: the signs within RadiusM of At (cm): "index|kind|x|y|yaw|A|Am|B|Bm|road" (metres) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List14") TArray<FString> GetWildSigns14(FVector At, float RadiusM) const;
	/** tests: the signs laid: "index|x|y|z (cm)|meshes|texts|each text;" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List14") TArray<FString> GetWildSignActors14() const;
	/** tests: a road's points (x, y metres; z its bed's height over the sea) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List14") TArray<FVector> GetWildRoadPoints14(int32 Road) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List14") FString GetWildRoadInfo14(int32 Road) const;
	/** tests: the minor road that leads to a place (its id), else -1 */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List14") int32 FindWildRoadTo14(int32 PlaceId) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List14") FString GetWildMinorStats14() const;
	/** the list of 2026-11-16's tenth phase (RDList14j.cpp, 932): storms by strength (0 light, 1 moderate, 2 strong, 3 violent), drawn
	 *  with each weather that carries rain, snow or dust; lightning in a storm of moderate strength or more */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") bool bLightning14 = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") TArray<float> StormStrengthWeights14 = { 0.f, 0.45f, 0.35f, 0.2f };
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") TArray<float> RainStrengthWeights14 = { 0.4f, 0.35f, 0.18f, 0.07f };
	/** in dry land the strong and violent strengths weigh this share of theirs */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") float DryStrongShare14 = 0.5f;
	/** rain and wind times this by strength (the cover by its root) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") TArray<float> StrengthScale14 = { 0.65f, 0.85f, 1.f, 1.15f };
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") TArray<float> StrikesPerMinute14 = { 0.f, 2.f, 5.f, 10.f };
	/** a strike on her: this share of her hit points; on anyone else this blow (grown with the wilds' tier) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") TArray<float> StrikeHurtShare14 = { 0.f, 0.15f, 0.25f, 0.35f };
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") TArray<float> LightningDamage14 = { 0.f, 40.f, 70.f, 110.f };
	/** the share of strikes aimed at someone in the open within StrikeNearCm14 of her; the rest fall anywhere out to StrikeFarCm14; a
	 *  strike hurts within StrikeRadiusCm14 of where it lands; its thunder is the near set within ThunderNearCm14 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") float StrikeNearShare14 = 0.2f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") float StrikeNearCm14 = 6000.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") float StrikeFarCm14 = 150000.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") float StrikeRadiusCm14 = 400.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") float ThunderNearCm14 = 150000.f;
	/** the sky light's flash: its intensity times 1 + this at a strike's full flash */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") float LightningSkyBoost14 = 5.f;
	/** tests: a bolt held lit this long for its picture (0: it flickers and is gone in 0.35 s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") float LightningHoldSeconds14 = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") TObjectPtr<UStaticMesh> LightningMesh14;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") TObjectPtr<UMaterialInterface> LightningMaterial14;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List14") int32 WeatherStrength14 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List14") int32 LightningStrikes14 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List14") int32 LightningOnHer14 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List14") int32 LightningOnOthers14 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List14") int32 LightningThunders14 = 0;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List14") void SetWeatherStrength14(int32 S);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List14") int32 GetWeatherStrength14() const { return WeatherStrength14; }
	/** tests: the game's own pick of a strength for weather W, N times: "light:n|moderate:n|strong:n|violent:n" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List14") FString CountWeatherStrengths14(int32 W, int32 N, bool bDry) const;
	/** tests: a strike at At now (how many it struck) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List14") int32 ForceLightning14(FVector At);
	/** under a roof: a house's box, a town's building, or anything over it */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List14") bool IsSheltered14(const FVector& At, const AActor* Skip) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List14") TArray<FString> GetStormLines14() const;
	static FString StrengthName14(int32 S);
	int32 PickStrength14(int32 W, uint32 H, bool bDry) const;
	void ApplyStrength14();
	void SetWeatherWants14(bool bAtOnce);
	/** the look of weather W (RDSky.cpp's table) */
	static void WeatherLookOf(int32 W, float& Cover, float& Rain, float& Wind, float& Fog, FLinearColor& Tint);
	/** a blow or death that is no doing of hers (lightning): it wakes no monster and pays her nothing */
	bool bNotHerKill14 = false;
	/** the list of 2026-12-25, PR 6 (RDList32b.cpp): the fights between two sides now (counted at most twice a second) */
	UFUNCTION(BlueprintCallable, Category = "RD") int32 CountSideFights32() const;
	mutable int32 SideFights32 = 0;
	mutable float SideFightsAt32 = -100.f;
	FName LastThunderSet14;
	int32 Strike14(const FVector& Aim);
	void TickLightning14(float Dt);
	// ---- the list of 2026-11-16's fourteenth phase (RDList14k.cpp): the roads' signs laid where she goes
	TMap<int32, TWeakObjectPtr<AActor>> WildSignActors14;
	float NextSignTick14 = -1.f;
	bool bSignMeshMissing14 = false;
	UPROPERTY(Transient) TObjectPtr<class UStaticMesh> SignPost14;
	UPROPERTY(Transient) TObjectPtr<class UStaticMesh> SignArm14;
	UPROPERTY(Transient) TObjectPtr<class UStaticMesh> SignCube14;
	AActor* SpawnWildSign14(int32 K);
	void TickWildSigns14();
	void DropWildSigns14();
	struct FBolt14 { TArray<TWeakObjectPtr<UStaticMeshComponent>> Segs; TWeakObjectPtr<class UPointLightComponent> Light; float Born = 0.f; };
	struct FThunder14 { float When = 0.f; float Dist = 0.f; };
	TArray<FBolt14> Bolts14; TArray<FThunder14> Thunders14;
	FRandomStream LightningR14;
	float LightningFlash14 = 0.f, NextStrikeAt14 = -1.f, LastStrikeTime14 = -1.f, LastThunderTime14 = -1.f;
	FVector LastStrikeAt14 = FVector::ZeroVector;
	TWeakObjectPtr<class ARDWildChunk> WildPickChunk14; int32 WildPickIndex14 = -1; int64 WildPickKey14 = -1; float WildPickUntil14 = -1.f; FVector WildPickAt14 = FVector::ZeroVector;
	/** tests: "i|title|role|x|y|z|health|dead|protected|fleeing|key|hits|flees|killed by|hurt", and the person of that index */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List14") TArray<FString> GetWildFolkLines14() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List14") class ARDTownsfolk* GetWildPerson14(int32 I) const;
	class ARDTownAnimal* FarmAnimalOnSegment14(const FVector& A, const FVector& B, float Pad, float& OutT, FVector& OutAt) const;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List14") int32 FarmAnimalsKilled14 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List14") TArray<FName> LastFarmAnimalDrops14;
	/** the list of 2026-11-11's fourth phase (RD/RDWildFarm11.cpp, 919 farms): the farmsteads' designs (SourceArt/wilderness/
	 *  farm_designs.json), one picked by each farmstead's id; empty: the old fixed layout */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Farm11") TArray<FRDFarmDesign> FarmDesigns;
	/** what a wild container gives by its kind ("chest", "barrel", "crate", "wardrobe", "barn", "granary", "coop", "shed"):
	 *  "Item|min|max|chance" entries joined by ";" (RollWildThings; one roll at least gives its first entry's item) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Farm11") TMap<FName, FString> FarmLoot;
	/** a farmstead of a design: its buildings of the town's kit, pens, gardens and yard; its family (SpawnWildFarm with designs) */
	void SpawnWildFarm11(ARDWildChunk* C, const FRDWildPlace& P, int32 Design);
	/** a building of the town's kit in a farm's frame: floor over its highest ground, a plinth down to the lowest, walls, its
	 *  door on its hinge (F), roof and gables, its inside by its kind; its record in the chunk's Houses */
	void WildKitBuilding(ARDWildChunk* C, const FRDWildPlace& P, const FRDFarmPart& Pt, int32 PartIx, FRDWildFarmRec& Rec);
	/** a container of the dungeon's pieces in the wilds (a body, its lid or doors on their hinges) that F opens and loots once
	 *  (Key, kept in the game instance's WildKilled): a chunk door with bBox; a garden's harvest is one with no moving part */
	bool AddWildBox(ARDWildChunk* C, FName Piece, const FTransform& At, FName Kind, int64 Key, const FString& Loot, FRDWildFarmRec* Rec = nullptr, const FVector* FrontAt = nullptr);
	/** F at a wild container: its loot to her, the game remembering it */
	void OpenWildBox(ARDWildChunk* C, int32 Index);
	/** a rectangle of a chunk kept clear of plants (a building's inside, a garden) */
	void WildClearRect(ARDWildChunk* C, const FVector& Mid, float Yaw, const FVector2D& Half, FRDWildFarmRec* Rec = nullptr);
	/** tests (888 farms11): a farm of a design built at a point (m) of a loaded chunk, as a farmstead is; its id (0: none) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Farm11") int32 SpawnFarmDesignAt(int32 Design, float Xm, float Ym, float Yaw);
	/** tests: a farm built by SpawnFarmDesignAt taken away again (its components, doors, houses, animals and folk) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Farm11") bool RemoveWildFarm(int32 Id);
	/** the wild containers of the near chunks: "box|<kind>|<x>|<y>|<z>|<alpha>|<looted 0/1>|<key>"; the farms' buildings:
	 *  "fbld|<farm id>|<kind>|<x>|<y>|<z floor>|<nx>|<ny>|<yaw>|<door x>|<door y>|<furniture>|<boxes>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Farm11") TArray<FString> GetWildBoxLines() const;
	/** tests: containers looted in the wilds, their things (counted as they are given) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Farm11") int32 WildBoxesOpened = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Farm11") int32 WildBoxThings = 0;
	/** the farm buildings' lines (GetWildBoxLines' "fbld"), kept as they are built */
	TArray<FString> WildFarmBldLines;
	/** the farm folk within reach of a point (cm), nearest first (null: none) */
	ARDTownsfolk* NearestWildFolk(const FVector& From, float Reach = 240.f, bool bAwake = false) const;
	/** the list of 2026-11-16's seventh phase: a farm's sleeper within F's reach (named asleep when nothing else is there) */
	ARDTownsfolk* WildSleeperNear14(const FVector& From) const;
	/** the farm folk F talks to: within 2 m, unless a door or container of a loaded town is nearer (as the town's people) */
	ARDTownsfolk* WildFolkForF(const FVector& From) const;
	/** the farmsteads of the chunks made: "farm|<id>|<name>|<x m>|<y m>|<z cm>|<yaw>|<props>|<animals>|<folk>|<pen x cm>|<pen y
	 *  cm>|<pen half x>|<pen half y>|<pen yaw>", then each of its "animal|<id>|<kind>|<x>|<y>|<z cm>|<in the pen 0/1>|<state>|
	 *  <ground z cm>" and "folk|<id>|<title>|<x>|<y>|<z cm>|<clip>|<ground z cm>|<def name>" (tests) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") TArray<FString> GetWildFarmLines() const;          // ("folk|<farm>|<title>|x|y|z|<clip>|<ground z>|<def>|<asleep>|<in bed>|<indoors>|<has a bed>|<bed x>|<bed y>|<bed top>")
	/** the farms' layout at a point (metres): "<kind>|<great x>,<great y>|<plot x>,<plot y>|<crop>|<field>|<ang>|<strip w>|
	 *  <strip off>|<strip>|<furrow>|<ridge m>|<height m>|<the height with no farm m>" (kind: 0 none, 1 open field, 2 crofts, 3 pasture, 4 yard) (tests) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") FString GetWildFarmAt(float Xm, float Ym) const;
	/** the farmsteads whose middle is within R metres of a point (metres): "<id>|<name>|<x>|<y>|<yaw>" (tests: where to go) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") TArray<FString> FindWildFarmsteads(float Xm, float Ym, float Rm) const;
	ARDSection* EnsureWildSection();
	void SpawnWildMonsters(ARDWildChunk* C, const FRDWildPlace& P);
	// ---- the list of 2026-11-12's third phase: twenty kinds of ruins (RDWildRuin12.cpp, 924)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild12") TArray<FRDWildRuinKind> WildRuinKinds;
	/** the kind a place of kind "ruins" is (an index into WildRuinKinds, -1: none fits or no table): from its id, its biome and the
	 *  water round it; a pure function of the world */
	int32 WildRuinKindOf(const FRDWildPlace& P) const;
	/** where its parts are laid from (the place's point, or moved into the water for a kind that wants it) and its shore */
	FVector2D WildRuinCentre(const FRDWildPlace& P, FVector2D* Shore = nullptr) const;
	/** a place's kind, middle and shore, worked out once (the scan for water is the costly part) */
	struct FRuinPick { int32 Kind = -1; FVector2D Centre = FVector2D::ZeroVector; FVector2D Shore = FVector2D::ZeroVector; };
	mutable TMap<int32, FRuinPick> WildRuinPicks;
	const FRuinPick& WildRuinPickOf(const FRDWildPlace& P) const;
	void LayWildRuin(ARDWildChunk* C, const FRDWildPlace& P, const FRDWildRuinKind& K);
	/** a piece laid by its box: its bottom on the lowest ground under it (less Sink cm), scaled to H metres high or by S */
	UStaticMeshComponent* LayRuinPiece(ARDWildChunk* C, UStaticMesh* M, const FVector& At, const FRotator& Rot, const FVector& Scale, float Sink, bool bCollide);
	/** the ruins laid (tests, the message as she comes): id, kind, its centre, how many pieces and containers */
	struct FRuinLaid { int32 Id = 0; int32 Kind = -1; FVector2D At = FVector2D::ZeroVector; int32 Pieces = 0; int32 Boxes = 0; int32 Guards = 0; FString Name; float Yaw = 0.f; TArray<TWeakObjectPtr<UPrimitiveComponent>> Comps; TArray<float> Lifts; FVector2D Exit = FVector2D::ZeroVector; float OutR = 0.f;
		/** the list of 2026-11-14: its effects (fx= parts) and the hours each shows at ("" always, day, night, dusk) */
		TArray<TWeakObjectPtr<class UNiagaraComponent>> Fx; TArray<FString> FxHours;
		/** the list of 2026-12-25: its decals (decal= parts) */
		TArray<TWeakObjectPtr<class UDecalComponent>> Decals32; };
	/** a kind of a table (the ruins' kinds, the lairs' covers) for a place: by its biome and the kinds' weights, from a hash of its
	 *  id and Salt; the water kinds only when bWet */
	int32 PickWildKind(const TArray<FRDWildRuinKind>& T, const FRDWildPlace& P, uint32 Salt, bool bWet) const;
	/** the nearest of the world's places within MaxKm of a point that Match takes (it sets the point measured from) */
	bool FindNearestWildPlace(float X, float Y, float MaxKm, TFunctionRef<bool(const FRDWildPlace&, FVector2D&)> Match, FRDWildPlace& Out, FVector2D& OutAt) const;
	/** a capsule at L (its middle) overlaps one of a laid ruin's colliding pieces */
	bool WildRuinInPiece(const FRuinLaid& X, const FVector& L, float Radius, float HalfHeight) const;
	/** the list of 2026-12-03 (the second), PR 1 (RDList23a.cpp): a point of a structure (metres) moved on along the way from From through it until it stands 1.5 m clear of every house the structure
	 *  laid (Rec's pieces of the wild houses' table, their meshes' whole boxes): its traps, drawn round its middle, stood in the grown houses */
	FVector2D OffHouses23(const FRuinLaid& Rec, const FVector2D& From, const FVector2D& At) const;
	/** a kind's parts laid round O in the frame of Yaw (the layout language of RDWildRuin12.cpp), its containers kept looted under
	 *  KeyBase + id x 8 + n, into Rec (the ruins' and the lairs' covers) */
	void LayWildParts(ARDWildChunk* C, const FRDWildPlace& P, const FRDWildRuinKind& K, const FVector2D& O, const FVector2D& Shore, float Yaw, FRandomStream& R, int64 KeyBase, FRuinLaid& Rec);
	/** an earth bank laid as the ground is drawn (the ground's material and vertex data from the world): a ring of middle radius
	 *  Rm and width Wm (metres), Hm high, open over GapDeg about the way GapYaw (world degrees), its ends sloping down */
	class UProceduralMeshComponent* LayWildBerm(ARDWildChunk* C, const FVector2D& O, float Rm, float Wm, float Hm, float GapYaw, float GapDeg);
	/** the list of 2026-11-14: a rise of the land laid as the ground is drawn (as the berm): "mound" a dome of radius Rm, "cone" a cone
	 *  with a crater of Crater's share of it at the top, "ridge" a long bank Rm wide each side and R2m long each way along Yaw; Hm high */
	/** (phase 2: Tint's alpha over 0 colours the ground under it that colour, bare of sand, mud, rock and snow: a salt pan's crust) */
	/** (the fourth phase: Poly, an outline in the landform's frame (-1 to 1 of its reach), keeps only the quads inside it: a chalk figure
	 *  cut into a slope) */
	/** (the sixth phase: "mesa" a butte (a flat top, sheer sides, a talus apron); Bands its colour in layers by height, the foot's first;
	 *  the seventh: Lava its glow, 0-1, the ground material's lava) */
	class UProceduralMeshComponent* LayWildLandform(ARDWildChunk* C, const FVector2D& O, const FString& Type, float Rm, float R2m, float Hm, float Yaw, float Crater, FLinearColor Tint = FLinearColor::Transparent, const TArray<FVector2D>* Poly = nullptr, const TArray<FLinearColor>* Bands = nullptr, float Lava = 0.f);
	/** the rises a kind's parts have laid so far (LayWildParts clears them as it begins; LayWildScenery after its uses and hazards), and
	 *  the ground with them: what is laid after a mound stands on it */
	struct FWildLand { FVector2D At = FVector2D::ZeroVector; FString Type; float R = 1.f, R2 = 1.f, H = 0.f, Yaw = 0.f, Crater = 0.f, By = 0.f; };          // ("plane": a piece laid along the slope (lay=): its half sides, its middle's height, its rise a metre along X (Crater) and Y)
	TArray<FWildLand> WildPartsLand;
	float WildPartsGroundZ(const FVector& L) const;
	// ---- the list of 2026-11-27's seventh phase (RDList18f.cpp, 951 giants): giant beasts (rd.Giants18)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List18") TArray<FRDGiantKind18> GiantKinds18;
	/** the share of the regions' cells with a giant; laid within GiantReachM18 (m), taken away past GiantDropM18 hunting nobody, marked on her
	 *  map once seen within GiantMapM18, its steps shaking her view within GiantShakeM18 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List18") float GiantChance18 = 0.075f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List18") float GiantReachM18 = 900.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List18") float GiantDropM18 = 1200.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List18") float GiantMapM18 = 300.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List18") float GiantShakeM18 = 40.f;
	/** the share of the giants that are peaceful kinds */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List18") float GiantPeacefulShare18 = 0.35f;
	struct FGiant18 { int32 Id = 0; int32 Kind = -1, Tier = 1; FVector2D C = FVector2D::ZeroVector; float Radius = 500.f, Phase = 0.f, U = 0.5f; };
	mutable TMap<FIntPoint, FGiant18> GiantCache18;
	TMap<int32, TWeakObjectPtr<class ARDMonster>> Giants18;
	TMap<int32, double> GiantAngles18;
	float GiantLook18 = 0.f, GiantShake18 = 0.f, GiantShakeT18 = 0.f;
	bool GiantOf18(FIntPoint Cell, FGiant18& Out) const;
	/** the multipliers on a kind's own numbers at tier Tier that put it at U of the way between the strongest kind laid at Tier and the
	 *  weakest laid at Tier + 1 */
	bool GiantStrength18(int32 Tier, int32 DefIdx, float U, float& HealthMul, float& DamageMul, FString* Why = nullptr) const;
	class ARDMonster* LayGiant18(const FGiant18& R, const FVector& Ground, const FString& Named);
	void TickGiants18(float Dt, const FVector& Her);
	void ShakeGiants18(float Dt, const FVector& Her);
	bool OnGiantKilled18(class ARDMonster* Monster, bool bHers);
	void DrawGiantMarks18(TFunctionRef<void(const FVector2D& AtM, const FString& Name, bool bPassive)> Each) const;
	/** tests */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List18") TArray<FString> GetGiants18(float Xm, float Ym, float HalfM) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List18") class ARDMonster* SpawnTestGiant18(int32 Kind, float Xm, float Ym, int32 Tier, float U);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List18") FString GiantStrengthWhy18(int32 Kind, int32 Tier, float U) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List18") TArray<FString> GiantTierKinds18(int32 Tier) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List18") class ARDMonster* SpawnTierProbe18(int32 DefIdx, float Xm, float Ym, int32 Tier);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List18") float GetGiantShake18() const;
	/** tests: the test's giants taken away; a giant's slain and seen marks taken back; what her aim would take within a reach */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List18") void ClearTestGiants18();
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List18") void ForgetGiant18(int32 Id);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List18") class ARDMonster* AimTarget18(float Reach) const;
	// ---- the list of 2026-12-25, PR 7 (RDList32c.cpp): the wilds' herds, hunters, hordes and bands (rd.Herds32)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List32") TArray<FRDHerdKind32> HerdKinds32;
	/** PR 12 (RDList32d.cpp): the junk vehicles' kinds (rd.JunkCars32) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List32") TArray<FRDCarKind32> CarKinds32;
	/** the share of the 420 m cells of their biomes with one; laid within, taken away past (m) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List32") float HerdChance32 = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List32") float HerdReachM32 = 300.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List32") float HerdDropM32 = 400.f;
	struct FHerd32 { int32 Id = -1, Kind = -1, N = 0, Tier = 1; FVector2D C = FVector2D::ZeroVector; float R = 60.f, Phase = 0.f, Sign = 1.f; bool bDrinks = false; FVector2D Drink = FVector2D::ZeroVector; };
	struct FLaidHerd32 { FHerd32 H; TArray<TWeakObjectPtr<class ARDMonster>> Ms; TArray<bool> Down; TSet<int32> Gone; int32 Alive = 0; };
	mutable TMap<FIntVector, FHerd32> HerdCache32;
	TMap<int32, FLaidHerd32> Herds32;
	TSet<int64> HerdDown32;
	/** the flyers' highest points by cell (RDList32g.cpp) */
	TMap<FIntPoint, FVector2D> FlyTops32;
	/** a shot of From's on its way A to B against the monsters of a side it fights (true: one was struck, EndAt) */
	bool ShotHitsSide32(class ARDMonster* From, const FVector& A, const FVector& B, float Pad, float Damage, FVector& EndAt);
	float HerdLook32 = 0.f; int32 HerdTests32 = 0;
	bool HerdOf32(FIntPoint Cell, FHerd32& Out) const;
	FVector2D HerdPoint32(const FHerd32& H, double T) const;
	class ARDMonster* LayHerdOne32(const FHerd32& H, int32 N, const FVector2D& AtM);
	void TickHerds32(float Dt, const FVector& Her);
	/** the list of 2026-12-28, PR 8 (RDList34e.cpp): every monster within the radius written down each frame: time | dt | id | name | m from her | x | y | speed | walking | far mode | aggro | its pose */
	float Gait34R = 0.f; TArray<FString> Gait34;
	void TickGait34(float Dt, const FVector& Her);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List34") void ArmGait34(bool bOn, float RadiusM);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List34") TArray<FString> GetGait34() const { return Gait34; }
	// ---- PR 16 (RDList34g.cpp, 987 dinos, SourceArt/list34/dinos34_game.json): the steppes' 138 kinds more (rd.Dinos34), loaded as their herds come near
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List34") TArray<FRDDinoKind34> DinoKinds34;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List34") TArray<FRDDinoCompany34> DinoCompanies34;
	/** the share of its cells (250 m) that hold a company; how near a big kind's herd is laid and how far off it goes (metres) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List34") float DinoChance34 = 0.8f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List34") float DinoReachM34 = 260.f;
	/** a monster's row by its name: Monsters', else one of DinoKinds34's (its numbers: no mesh, no clips) */
	const FRDMonsterDef* MonsterDef34(FName Name) const;
	void TickDinos34(float Dt, const FVector& Her);
	bool OnDinoKilled34(ARDMonster* M, bool bHers);
	ARDMonster* DinoShaker34(const FVector& Her, float& BestD) const;
	/** tests: RDList34g.cpp says what each line holds */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List34") TArray<FString> GetDinos34(float Xm, float Ym, float HalfM) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List34") TArray<FString> GetDinoAir34() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List34") FString GetDinoState34(bool bReset = false);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List34") FString CheckDino34(FName Kind);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List34") ARDMonster* SpawnTestDino34(FName Kind, float Xm, float Ym, int32 Tier, float Yaw = 0.f);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List34") int32 LayTestDinos34(FName Kind, float Xm, float Ym, int32 N, int32 Tier);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List34") void ClearTestDinos34();
	mutable TSharedPtr<FRDDinos34> DinosNow34;
	FRDDinos34& Dinos34State() const;
	void HerdsOf34(FIntPoint Cell, TArray<FRDDinos34::FHerd>& Out) const;
	FVector2D HerdPoint34(const FRDDinos34::FHerd& H, double T) const;
	bool DinoLoaded34(int32 Kind, bool bNow);
	ARDMonster* LayDinoOne34(const FRDDinos34::FHerd& H, int32 N, const FVector2D& AtM);
	bool LayDinoAir34(FRDDinos34::FLaid& L, int32 N, const FVector* From, const FVector& Her);
	void MoveDinoAir34(float Dt, const FVector& Her);
	void DropDino34(int32 Id);
	// ---- PR 8 and 9 (RDList32g.cpp): the wasteland's tumbleweeds and heat haze (rd.Waste32), the scenery's decals
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List32") TObjectPtr<class UStaticMesh> TumbleweedMesh32;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List32") TObjectPtr<class UMaterialInterface> HeatHazeMaterial32;
	UPROPERTY(Transient) TObjectPtr<class UPostProcessComponent> HazePost32;
	UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> HazeMid32;
	struct FWeed32 { TWeakObjectPtr<class UStaticMeshComponent> Comp; FVector At = FVector::ZeroVector; FQuat Spin = FQuat::Identity; float Scale = 1.f, Speed = 300.f, Phase = 0.f, Drift = 0.f, Up = 0.f, Lift = 0.f, Gone = 0.f; };
	TArray<FWeed32> Weeds32;
	/** 985 things: the steppes' and the wasteland's things and the rusty weapons (in no draw, store or stand), and the rusty weapons' plain
	 *  names ("@rusty" in a wild list: one of them of the land's quality) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List32") TArray<FName> Things32;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List32") TArray<FName> RustyWeapons32;
	FRandomStream WeedRand32 = FRandomStream(320925);
	float Haze32 = 0.f, WasteLook32 = 0.f, NextWeed32 = 0.f;
	bool bInWaste32 = false;
	void TickWaste32(float Dt, const FVector& Her);
	/** the steppes' flying reptiles, two or three circling over the highest ground near her by day (RDList32g.cpp; rd.Flyers32); their glide, and two beats of their wings now and then */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List32") TObjectPtr<class USkeletalMesh> FlyerMesh32;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List32") TObjectPtr<class UAnimSequenceBase> FlyerGlide32;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List32") TObjectPtr<class UAnimSequenceBase> FlyerFlap32;
	struct FFlyer32 { TWeakObjectPtr<class USkeletalMeshComponent> Comp; FVector C = FVector::ZeroVector; float R = 6000.f, A = 0.f, Speed = 1100.f, Beat = 0.f; bool bFlap = false; };
	TArray<FFlyer32> Flyers32; FIntPoint FlyerCell32 = FIntPoint(MAX_int32, 0); float FlyerLook32 = 0.f;
	/** the flyer's turn in its component, so its beak goes first (the kits' meshes face -Y: 90) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List32") float FlyerYaw32 = 0.f;
	void TickFlyers32(float Dt, const FVector& Her);
	/** tests: "x y z over the ground cm flapping;..." of each */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List32") FString GetFlyers32Line() const;
	static class UDecalComponent* MakeSceneryDecal32(AActor* Of, USceneComponent* On, class UMaterialInterface* Mat, const FVector& At, float Yaw, float LengthCm, float WidthCm);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List32") FString GetWaste32Line() const;
	void DropHerds32();
	bool OnHerdKilled32(class ARDMonster* M, bool bHers);
	class ARDMonster* HerdShaker32(const FVector& Her, float& BestD) const;
	/** tests: "id|kind|tier|members|x m|y m|round m|now x m|now y m|<def>:<x>:<y>:<speed>:<dead>:<fighting>;..." of the groups in a square; one laid
	 *  at a point (its id; its members come as the game lays them); those taken away */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List32") TArray<FString> GetHerds32(float Xm, float Ym, float HalfM) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List32") int32 LayTestHerd32(FName Kind, float Xm, float Ym, int32 N, int32 Tier);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List32") void ClearTestHerds32();
	/** tests: a solid block of Size metres stood at At */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List32") AActor* LayTestWall32(const FVector& At, float Yaw, const FVector& Size);
	/** tests: a camera of the test's own */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List32") class ACameraActor* LayTestCamera32(const FVector& At, const FRotator& Rot);
	/** giants killed by no doing of hers this session: not laid again until the game is loaded */
	TSet<int32> GiantsDown18;
	bool bGiantShakeOn18 = false;
	// ---- the list of 2026-11-27's sixth phase (RDList18e.cpp, 951 tents): the tent spots' designs (rd.Tents18)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List18") TArray<FRDTentDesign18> TentDesigns18;
	/** a test's choice of design for every spot (-1 none) */
	UPROPERTY(Transient, BlueprintReadWrite, Category = "RandomDungeon|List18") int32 TentDesignTest18 = -1;
	/** the design a point of interest is laid as (-1: the old tent, or not a tent spot) */
	int32 TentDesignFor18(const FRDWildPlace& P) const;
	/** the old props loop's draw for one piece, laying nothing */
	void TentDry18(const FString& Prefix, FRandomStream& R) const;
	/** a spot's design laid round it from its own stream (into WildTentsLaid18); where its pile goes (cm) */
	FVector LayTent18(class ARDWildChunk* C, const FRDWildPlace& P, int32 Di);
	TArray<FRuinLaid> WildTentsLaid18;
	int32 WildTents18 = 0;
	/** tests: "<spot id>|<design index>|<design id>|<x m>|<y m>|<yaw>|<pieces>|<pile x m>|<pile y m>|<pile z cm>|<covered>" each laid spot */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List18") TArray<FString> GetTents18() const;
	/** tests: "<id>|<kind>|<x m>|<y m>|<biome>|<design or -1>" every tent spot of the world in a square */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List18") TArray<FString> TentSpotsIn18(float Xm, float Ym, float HalfM) const;
	/** tests: the things of the laid pile of a spot, then "@x|y|z" its place */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List18") TArray<FString> TentLoot18(int32 Id) const;
	/** tests: design Di laid at a point of a laid chunk with a pile of one Bread ("<id>|<pile x>|<y>|<z>" cm), and taken away again */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List18") FString LayTentTest18(int32 Di, float Xm, float Ym, float Yaw);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List18") void ClearTentTest18();
	/** tests: "<1|0>|<piece>|<cm over the pile>" a trace up from a laid spot's pile meets its design's own pieces */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List18") FString TentCover18(int32 Id) const;
	// ---- the list of 2026-11-12's fifth phase: the structures of the wilds (RDWildSite12.cpp, 924 sites) and their quests
	/** the structures' kinds (924 sites, from SourceArt/wilderness/sites12.json): the world's SitesIn places them, a chunk lays
	 *  them (LayWildSite) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild12") TArray<FRDWildSiteKind> WildSiteKinds;
	/** the share of the 2.5 km grid's cells that hold one */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild12") float WildSiteFill = 0.5f;
	FIntPoint WildSiteCell = FIntPoint(MIN_int32, MIN_int32);
	TArray<FRDWildPlace> WildSiteNear;
	void LayWildSite(ARDWildChunk* C, const FRDWildPlace& P);
	/** what a laid structure holds beyond its pieces: its prisoners (townsfolk in cages), its traps (where, their keys) */
	struct FSiteTrap { FVector At = FVector::ZeroVector; int64 Key = 0; float ReadyAt = 0.f; int32 SiteId = 0; };
	TArray<FSiteTrap> WildSiteTraps;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Wild12") int32 WildTrapsSprung = 0;
	/** the living beast's back's creature (924 sites: the Animals pack's fantasy elephant with its howdah): its mesh, walk, scale, its
	 *  speed (cm/s) and the radius of its slow round (m) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild12") TObjectPtr<class USkeletalMesh> WildBeastMesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild12") TObjectPtr<class UAnimSequence> WildBeastWalk = nullptr;
	/** what it carries on its back (the pack's war platform, a mesh of its own on the beast's bones: it follows the body's pose) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild12") TObjectPtr<class USkeletalMesh> WildBeastBuild = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild12") float WildBeastScale = 2.6f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild12") float WildBeastSpeed = 110.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild12") float WildBeastRadius = 45.f;
	struct FWildBeast { TWeakObjectPtr<class USkeletalMeshComponent> Comp; FVector2D Centre = FVector2D::ZeroVector; float Angle = 0.f; int32 SiteId = 0; };
	TArray<FWildBeast> WildBeasts;
	/** tests: the beasts walking: "beast|<site>|<x>|<y>|<z>|<yaw>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild12") TArray<FString> GetWildBeastLines() const;
	TArray<TWeakObjectPtr<ARDTownsfolk>> WildSiteFolk;
	TArray<FRuinLaid> WildSitesLaid;
	void TickWildSites12(float Dt, const FVector& Her);
	// ---- the list of 2026-11-14 (docs/improvements13.txt): the biomes' scenery (RDWildScenery13.cpp, 926 from SourceArt/wilderness/
	// scenery13.json): the world places them (FRDWildWorld::SceneryIn), a chunk lays each (LayWildScenery) by the ruins' layout language
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild13") TArray<FRDWildSceneryKind> WildSceneryKinds;
	/** the share of the 600 m grid's cells that hold one */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild13") float WildSceneryFill = 0.6f;
	/** the dry channels' kinds (FRDWildWorld::ChannelRules: "biomes=..;n=..;len=..;w=..;d=..;wall=..;turn=..;name=..") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild13") TArray<FString> WildChannelRules;
	/** the effects a part may lay ("fx=<name>": "f13_<name>") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild13") TMap<FName, TObjectPtr<class UNiagaraSystem>> WildSceneryFx;
	/** the far sights ("distant storm cells or tornadoes visible for miles", "smoke from grass fires on the horizon"): one at a time */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild13") TArray<FRDWildFarSight> WildFarSights;
	/** materials a part may lay its piece in ("mat=<name>": "m13_<name>", the burned plain's charred timber) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild13") TMap<FName, TObjectPtr<class UMaterialInterface>> WildSceneryMats;
	/** the third phase ("a soft floor of needles that muffles footsteps, good for stealth"): the biomes whose floor is quiet, and how far
	 *  the wilds' monsters notice her there against elsewhere; WildQuietScale is that factor where she stands now (1 elsewhere) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild13") TArray<FString> WildQuietBiomes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild13") float WildQuietNotice = 0.65f;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Wild13") float WildQuietScale = 1.f;
	float WildQuietAt = -1.f;
	/** the fifth phase ("thin air that drains stamina and makes the player dizzy"): the biomes high enough, and her slow there */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild13") TArray<FString> WildThinAirBiomes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild13") float WildThinAirSlow = 0.15f;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Wild13") bool bWildThinAir = false;
	/** a hazard's burst of a looping effect (a rockfall's dust): put out at Off, taken away at Kill (game seconds) */
	struct FSceneryBurst { TWeakObjectPtr<class UNiagaraComponent> Comp; float Off = 0.f, Kill = 0.f; };
	TArray<FSceneryBurst> WildSceneryBursts;
	/** the sixth phase: what calls back from a canyon's echo (its time, its line), and how many answered (tests) */
	TArray<TPair<float, FString>> WildSceneryEchoes;
	/** the eighth phase ("auroras over black lava and white snow"): at night in these regions a curtain of light hangs WildAuroraKm
	 *  north of her, WildAuroraUpM up (the kit's Aurora, emissive and see-through) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild13") TArray<FString> WildAuroraBiomes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild13") TObjectPtr<class UStaticMesh> WildAuroraMesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild13") float WildAuroraKm = 4.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild13") float WildAuroraUpM = 1200.f;
	TWeakObjectPtr<class UStaticMeshComponent> WildAurora;
	float WildAuroraLook = 0.f, WildAuroraFootZ = 0.f;
	void TickWildAurora13(float Dt, const FVector& Her);
	void TickWildAuroraLook(const FVector& Her);
	/** the ninth phase ("the tide as a clock: paths open and close"): the sea's tide, 0 low to 1 high, on a cycle of WildTidePeriod
	 *  seconds; the skins of the land laid with tide=<m> rise and fall with it (tidal flats, salt-marsh creeks) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild13") float WildTidePeriod = 600.f;
	/** tests: a tide held at this level (0-1), or the clock's (under 0) */
	float WildTideForce = -1.f;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild13") void ForceWildTide(float Level) { WildTideForce = Level; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild13") float GetWildTide() const;
	struct FTideSkin { TWeakObjectPtr<class UPrimitiveComponent> Comp; float Amp = 0.f; FVector Base = FVector::ZeroVector; float LastZ = -1e9f; };
	TArray<FTideSkin> WildTideSkins;
	/** the tenth phase ("survival gameplay: cold, food and shelter give the player constant reasons to keep moving"): in these regions
	 *  she grows cold away from warmth (a fire within 8 m, a town, a shelter used); past WildColdSeconds of it the cold bites, a hurt
	 *  every 15 s, until she is warm again */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild13") TArray<FString> WildColdBiomes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild13") float WildColdSeconds = 90.f;
	UPROPERTY(BlueprintReadWrite, Category = "RandomDungeon|Wild13") float WildCold = 0.f;
	float WildWarmUntil = -1.f, WildColdBiteAt = 0.f; bool bWildColdTold = false, bWildColdNow = false;
	/** tests: a shelter's warmth for this long, as a heal use gives */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild13") void WarmWildFor(float Seconds);
	/** tests: "<cold seconds>|<warm 0/1>|<why>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild13") FString GetWildColdState() const;
	FString WildWarmWhy;
	/** the tenth phase ("footing: mud, rock and water change speed"): in these regions, where the ground is mud, she is slowed */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild13") TArray<FString> WildMudBiomes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild13") float WildMudSlow = 0.15f;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Wild13") bool bWildMud = false;
	/** the tenth phase ("sound and fog"): the regions whose fog comes three times as often (the moors' since the fourth phase) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild13") TArray<FString> WildFogBiomes;
	/** the tenth phase ("a landmark always in view"; PR #74's review: a passing far sight was no landmark): a broken tower at a fixed
	 *  place in each 6 km square of the open lands, on dry ground away from the roads and towns, solid; the nearest within WildLandmarkKm
	 *  is laid and kept while she stays within that reach */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild13") TArray<FString> WildLandmarkBiomes;
	/** the list of 2026-11-16 (927): the last 20 messages kept and shown (L, D-pad down); a potion or food on the quick bar
	 *  used by the attack button, food allowed on the bar */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") bool bMessageLog14 = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") bool bQuickUse14 = false;
	/** the list of 2026-11-16's third phase (927 horse): her horse called by a key (J, the D-pad up) from anywhere but a dungeon,
	 *  shown on the maps, the rider seated by the horse's measured seat with the reins, her weapons put away (RDList14b.cpp) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") bool bHorseCall14 = false;
	/** the list of 2026-11-16's fifth phase (927 tables, RDList14c.cpp): potions are made at the alchemist's table, scrolls at the
	 *  librarian's (the recipes' own Station when they have one, else by the item's kind: RecipeStation); the tables (AlchemistPiece,
	 *  LibrarianPiece) stand in the towns' healers, laboratories and witches' huts and their temples, libraries and studies, and by
	 *  the dungeons' anvils (the alchemist's; the librarian's too where bLibrarianInDungeon14: the maps with no town) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") bool bTables14 = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") bool bLibrarianInDungeon14 = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") FName AlchemistPiece = TEXT("Table14.Alchemist");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") FName LibrarianPiece = TEXT("Table14.Librarian");
	/** where a recipe is made: its Station ("Oven", "Forge"), or with bTables14 "Alchemist" for a potion and "Librarian" for a
	 *  scroll; none: the anvil */
	FName RecipeStation(const FRDRecipe& Rc) const;
	/** the same with its item's index already found (FindItem; -1 none) */
	FName RecipeStationOf(const FRDRecipe& Rc, int32 ItemIx) const;
	bool FindNearestTable14(FName Station, const FVector& From, float MaxDistance, FVector& At) const;
	/** "Alchemist" or "Librarian" when that table is within MaxDistance and nearer than Than (cm), else none */
	FName NearestTable14(const FVector& From, float MaxDistance, float Than) const;
	/** the distance to the nearest of the anvil (AnvilD), a forge that would take F and a dungeon's oven, within Lim */
	float StationsNearest(const FVector& From, float Lim, float AnvilD, bool bAnvil) const;
	/** tests: every table of the kind ("Alchemist", "Librarian") in the sections built */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List14") TArray<FVector> GetAllTables14(FName Station) const;
	/** tests: the recipes the station offers her now ("Alchemist", "Librarian", "Oven", "Forge", none the anvil), refused ones left out */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List14") TArray<FName> GetStationRecipes14(FName Station) const;
	/** the list of 2026-11-16's sixth phase (928, RDList14e.cpp): recipes found. A recipe that a recipe item teaches is refused until
	 *  she has read one (KnownRecipes, kept for the game); recipes are found in the dungeons' chests and shelves by tier, in the wilds'
	 *  ruins' and structures' chests ("@recipe" in their loot: one of the box's tier), and sold by the traders */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") bool bRecipes14 = false;
	/** the chance a dungeon's container and a library's shelf hold a recipe besides (of its tier or below; a stream of its own) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") float RecipeLootChance14 = 0.04f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") float RecipeShelfChance14 = 0.12f;
	/** where a station's things are made, in words ("an oven", "an alchemist's table", ..., "an anvil") */
	static FString StationPlace14(const FName& Station);
	/** tests: a wild container's loot line by its key (empty if none is laid) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List14") FString GetWildBoxLoot14(int64 Key) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List14") bool IsLockedRecipe14(FName Item) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List14") bool KnowsRecipe14(FName Item) const;
	bool LearnRecipe14(FName Item);
	/** tests: the recipes learned, and forgetting them (the game instance's list emptied) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List14") TArray<FName> GetKnownRecipes14() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List14") void ForgetRecipes14();
	/** the recipe item that teaches Item (none if none does) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List14") FName RecipeItemFor14(FName Item) const;
	/** a wild container's loot lines with "@recipe|min|max|chance" made a recipe of the land's tier where it stands, drawn from a stream
	 *  of its own by its key (its other things keep their draws); and the same for a test ("<line>;<line>" given and returned) */
	void ResolveWildLoot14(TArray<FString>& Lines, const FVector& At, int64 Key) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List14") FString GetWildLootResolved14(const FString& Loot, FVector At, int64 Key) const;
	/** a recipe item of the game's tier or below (its lowest tier), drawn with R (none if none) */
	FName RecipeOfTier14(int32 GameTier, FRandomStream& R) const;
	/** the items the recipe items teach, made once for the table's size */
	mutable TSet<FName> TaughtRecipes14; mutable int32 TaughtRecipesOf14 = -1;
	/** the fifth phase's second part (RDList14d.cpp): the tables of the wilds' places (a village one in two, a camp one in three, a
	 *  witch's hut, a shrine, the abbey's and temple's ruins) and the farmsteads' ovens, used by F as the towns' are */
	TArray<FName> WildTablesOf14(const struct FRDWildPlace& P) const;
	void LayWildTables14(class ARDWildChunk* C, const struct FRDWildPlace& P);
	bool WildFootLevel14(const FVector& Mid, float Yaw, float Hx, float Hy, float MaxStep, float& Zmin, float& Zmax) const;
	bool WildSpotFree14(const class ARDWildChunk* C, const FVector& Center, float Yaw, const FVector& Half) const;
	bool WildStationNear14(const FVector& From, FVector& At, FName& Kind) const;
	/** a wild station within reach and nearer than every other thing F reaches out there (a scenery's use, a point of interest, a
	 *  door or container, a person) */
	bool WildStationFirst14(const FVector& From, FName& Kind) const;
	/** a station's prompt, and its panel opened (the towns', dungeons' and wilds' alike) */
	static FString StationWords14(const FName& Kind);
	FString OpenStation14(const FName& Kind);
	/** tests: "<kind>|<x>|<y>|<z>|<yaw>|<owner>" for every station of the chunks made */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List14") TArray<FString> GetWildStations14() const;
	/** tests: "<id>|<kind>|<name>|<x m>|<y m>|<tables>" for the places within RadiusM (metres) the rule gives tables */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List14") TArray<FString> GetWildTablePlaces14(FVector Near, float RadiusM) const;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List14") int32 HorseCalls14 = 0;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List14") bool CallHorseByKey();
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List14") bool GetHorseMapAt(FVector& At) const;
	/** "<pelvis from the seat along, across, up (cm)>|<left hand from its grip>|<right hand>|<hands empty 1/0>", or "not riding" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List14") FString GetRiderLine() const;
	FTransform HorseSeatFrame() const;
	FVector HorseSeatPoint() const;
	FVector HorseReinPoint(int32 Side) const;
	FVector HorseBitPoint(int32 Side) const;
	void TickReins14();
	TWeakObjectPtr<class UStaticMeshComponent> Reins14[2];
	/** the reins' mesh and material (927 horse: the engine's cylinder and its tintable shape material) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") TObjectPtr<class UStaticMesh> ReinsMesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List14") TObjectPtr<class UMaterialInterface> ReinsMaterial = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild13") TObjectPtr<class UStaticMesh> WildLandmarkMesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild13") float WildLandmarkKm = 8.f;
	TWeakObjectPtr<class UStaticMeshComponent> WildLandmark;
	FVector2D WildLandmarkAt = FVector2D(1e12, 1e12);
	float WildLandmarkLook = 0.f;
	void TickWildLandmark13(float Dt, const FVector& Her);
	/** tests: "on|x|y|z" (cm) or "off" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild13") FString GetWildLandmark() const;
	/** tests: "on|x|y|z" (cm) or "off" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild13") FString GetWildAurora() const;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Wild13") int32 WildEchoesHeard = 0;
	/** the fourth phase: how deep she stands in a scenery's mist (0-1: the sky thickens the world's fog with it, as the port's), and each
	 *  kind's mist reach (its "L=mist;r=" part, read once; 0: none) */
	float WildMistWant = 0.f;
	TMap<int32, float> WildSceneryMistR;
	void LayWildScenery(ARDWildChunk* C, const FRDWildPlace& P);
	void TickWildScenery13(float Dt, const FVector& Her);
	/** a laid scenery's things: what F does (its uses), what hurts (its hazards), the effects its hours show, its herd */
	struct FSceneryUse { int32 Id = 0; int32 Kind = -1; int32 Use = 0; FVector At = FVector::ZeroVector; float Reach = 250.f; float Reuse = 0.f; TWeakObjectPtr<ARDWildChunk> Chunk; };
	struct FSceneryHazard
	{
		int32 Id = 0; FName Kind; FVector At = FVector::ZeroVector; float R = 500.f; float P = 1.f; float ReadyAt = 0.f; int32 Sprung = 0; float In = 0.f; TWeakObjectPtr<ARDWildChunk> Chunk;
		// (the second phase: what it names (a monster's name part, a piece's mesh name part), the piece it moves (a snag that falls, a
		// scarecrow that wakes) and its fall's start; the beasts a waterhole's hunt is between)
		FString Who, Hide, Named, Msg; int32 Count = 1; TWeakObjectPtr<UPrimitiveComponent> Comp; FQuat Rot0 = FQuat::Identity; FVector Pivot = FVector::ZeroVector, Loc0 = FVector::ZeroVector; FVector2D FallDir = FVector2D(1, 0);
		float Start = -1.f, Length = 0.f; TArray<TWeakObjectPtr<ARDWildAnimal>> Hunters; TWeakObjectPtr<ARDWildAnimal> Prey; int32 Kills = 0;
		/** (PR #66's review) every laid piece Hide names: a fall takes the one nearest her as it springs */
		TArray<TWeakObjectPtr<UPrimitiveComponent>> Cands;
		/** (the seventh phase) a geyser's cycle, seconds (PR #71's review: kept in Length, a hidden piece's height overwrote it) */
		float Every = 0.f;
		/** (the ninth phase) when she was last in it: an entry is one after 2 s out (the tide, the surge) */
		float LastIn = 0.f;
	};
	struct FSceneryFx { TWeakObjectPtr<class UNiagaraComponent> Comp; FString Hours; };
	struct FSceneryHerd { int32 Id = 0; TArray<TWeakObjectPtr<ARDWildAnimal>> Animals; FVector2D Home = FVector2D::ZeroVector; FVector2D Way = FVector2D(1, 0); float Phase = 0.f, Pen = 0.f; bool bMigrate = false, bStampede = false; float StampedeUntil = -1.f, NextHit = 0.f; int32 Stampedes = 0, Hits = 0; };
	TArray<FSceneryUse> WildSceneryUses;
	TArray<FSceneryHazard> WildSceneryHazards;
	TArray<FSceneryFx> WildSceneryFxOn;
	TArray<FSceneryHerd> WildSceneryHerds;
	TArray<FRuinLaid> WildSceneryLaid;
	TSet<int32> WildSceneryTold, WildScenerySprung;
	TMap<int32, float> WildSceneryReadyAt;
	float WildSceneryLook = 0.f;
	/** F at a scenery's use within reach: what it says ("" none) */
	FString WildSceneryDescribe(const FVector& From) const;
	FString WildSceneryInteract(const FVector& From);
	const FSceneryUse* WildSceneryUseNear(const FVector& From) const;
	/** a scenery's use within reach is nearer than any point of interest F could use (then it takes F) */
	bool WildSceneryFirst(const FVector& From) const;
	/** when each was told (its line as she came): a stampede waits 3 s after it, or its line would hide the first (one HUD line) */
	TMap<int32, float> WildSceneryToldAt;
	/** (PR #66's review) set while a scenery's predator kills a herd beast: no kill of hers (not counted, not kept, nothing dropped) */
	bool bWildPredatorKill = false;
	bool IsWildSceneryUsed(const FSceneryUse& U) const;
	/** the list of 2026-12-28, PR 11 (RDBunker34.cpp): this use is a bunker's door that leads down; what it says; F at it */
	bool IsBunkerDoor34(const FSceneryUse& U) const;
	FString BunkerDoorSay34(const FSceneryUse& U) const;
	FString BunkerDoorF34(const FSceneryUse& U);
	/** monsters of a scenery's own (a hazard's, a use's): N of the kinds whose name has one of Who's parts in it ("Rat+Pangolin", case
	 *  kept: "Rat" is not "Pirate"; else the tier's), round At (1 to 3.5 m for several; Ring cm out, facing it, when given), hunting her
	 *  for Hunt seconds, gone with the chunk */
	void SpawnSceneryMonsters(ARDWildChunk* C, const FString& Who, int32 N, const FString& Named, const FVector& At, uint32 Salt, float Ring = 0.f, float Hp = 1.f, float Hunt = 60.f);
	/** the far storm about (its middle, way, its parts) */
	TWeakObjectPtr<class UStaticMeshComponent> WildStormCloud; int32 WildFarSightOn = -1;
	FVector2D WildStormAt = FVector2D::ZeroVector, WildStormWay = FVector2D(1, 0); float WildStormLook = 0.f; float WildStormUntil = -1.f;
	/** tests: a far sight of its name brought Km off now (Km 0 sends whatever is about away) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild13") void ForceWildFarSight(FName Name, float Km);
	void TickWildStorm13(float Dt, const FVector& Her);
	/** tests: "scen|<id>|<kind>|<title>|<x>|<y>|<pieces>|<boxes>|<guards standing>|<uses>|<hazards>|<fx>|<fx on>|<herd>|<yaw>|<name>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild13") TArray<FString> GetWildSceneryLines() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild13") TArray<FString> GetWildSceneryPieceLines(int32 Id) const;
	/** tests: a laid scenery's uses ("use|<i>|<do>|<x>|<y>|<z>|<used>"), hazards ("haz|<kind>|<x>|<y>|<z>|<r cm>|<sprung>") and herd
	 *  ("herd|<animals>|<stampedes>|<hits>" then "ani|<x>|<y>|<state>") */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild13") TArray<FString> GetWildSceneryThingLines(int32 Id) const;
	/** tests: the nearest scenery of a kind within MaxKm: "id|x|y|yaw|name" or "" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild13") FString FindWildScenery(FName Kind, float X, float Y, float MaxKm) const;
	/** tests: every kind's count within MaxKm: "<kind>|<count>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild13") TArray<FString> CountWildScenery(float X, float Y, float MaxKm) const;
	/** tests: the dry channels of a kind near a point: "chan|<index>|<kind name>|<x>|<y> of its middle point|<width>|<depth>|<points>"
	 *  (the nearest MaxN within MaxKm), and the ground across one: "<offset m>|<height m>" every metre at its point I */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild13") TArray<FString> FindWildChannels(FString Kind, float X, float Y, float MaxKm, int32 MaxN) const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild13") TArray<FString> GetWildChannelProfile(int32 Index, int32 Point, float HalfM) const;
	/** tests: the crossroads within MaxKm: "<x>|<y>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild13") TArray<FString> FindWildCrossroads(float X, float Y, float MaxKm) const;
	/** tests: a storm brought now (Km off, its way) or sent away (Km 0); the far sight about: "<name>|<x>|<y>|<km from her>|<on>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild13") void ForceWildStorm(float Km);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild13") FString GetWildStormLine() const;
	/** tests: a herd of a laid scenery set off (its stampede), as her coming does */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild13") bool StartWildStampede(int32 Id);
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Wild13") int32 WildSceneryUsed = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Wild13") int32 WildHazardsSprung = 0;
	/** F on a structure's person (a prisoner freed, a quest's giver): what it did ("" when nothing) */
	FString WildSiteTalk(ARDTownsfolk* T);
	/** tests: "site|<id>|<kind>|<title>|<x>|<y>|<pieces>|<boxes>|<guards standing>|<inside a piece>|<prisoners>|<freed>|<traps>|<name>|<yaw>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild12") TArray<FString> GetWildSiteLines() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild12") TArray<FString> GetWildSitePieceLines(int32 Id) const;
	/** tests: the nearest structure of a kind (or, Quest set, one that holds that quest) within MaxKm: "id|x|y|yaw|name" or "" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild12") FString FindWildSite(FName Kind, FName Quest, float X, float Y, float MaxKm) const;
	/** tests: every kind's count among the structures within MaxKm: "<kind>|<count>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild12") TArray<FString> CountWildSites(float X, float Y, float MaxKm) const;
	/** tests: a structure's prisoners and traps: "prisoner|<x>|<y>|<freed>" and "trap|<x>|<y>|<ready>" lines */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild12") TArray<FString> GetWildSiteThingLines(int32 Id) const;
	/** the quest a structure holds (one of its kind's Quests, from its id), none when it has none */
	FName WildSiteQuestOf(const FRDWildPlace& P) const;
	// (the quests, RDWildQuest12.cpp: 924 quests from SourceArt/wilderness/quests12.json)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild12") TArray<FRDWildQuestDef> WildQuests;
	struct FQuestThing { FVector At = FVector::ZeroVector; TWeakObjectPtr<UStaticMeshComponent> Mesh; FName Item; bool bTaken = false; };
	struct FQuestRun
	{
		int32 Site = 0; FRDWildPlace P; int32 Quest = -1; int32 Stage = 0, Progress = 0, Choice = 0; float StageAt = 0.f; bool bBegun = false;
		TArray<TWeakObjectPtr<ARDMonster>> Mons; TArray<TWeakObjectPtr<ARDTownsfolk>> Folk; TArray<FQuestThing> Things;
		TWeakObjectPtr<ARDTownsfolk> Kept; TWeakObjectPtr<AActor> Horse; FVector2D Point = FVector2D::ZeroVector;
		float Deadline = 0.f, NextWave = 0.f; int32 Waves = 0; bool bAmbushed = false, bStrandedAway = false; int32 GoldGiven = 0;
		// (PR #58's review: the stage's spec parsed once and its point found once while it waits (MStage, PtStage: the stage they
		// are for); the storm held by this run (let go when its actors are cleared); its last look's time (a pause counted whole))
		int32 MStage = -1; TMap<FString, FString> M; int32 PtStage = -1; FVector2D PtWait = FVector2D::ZeroVector;
		bool bHeldWeather = false; float LastLook = -1.f;
	};
	TMap<int32, FQuestRun> WildQuestRuns;
	/** the stranded's shore, she put there at the next quest tick (PR #58's review: WildPutHer lays chunks, and a structure's
	 *  chunk adds its run to WildQuestRuns: done while a run was held by reference it wrote into freed memory) */
	bool bWildStrandPending = false; FVector2D WildStrandTo = FVector2D::ZeroVector;
	/** the run's stage spec (parsed when its stage changes) */
	const TMap<FString, FString>& QuestStageSpec(FQuestRun& Run);
	/** a wild monster of a kind on open ground at a ground point (its capsule over it), set up and empowered on the wild
	 *  section: the quests', the director's and the tests' (PR #58's review: one helper) */
	ARDMonster* SpawnWildMonsterAt(const FRDMonsterDef& Def, const FVector& Ground, float Yaw, int32 Seed, int32 Tier, float Hp, const FString& Named);
	float WildQuestLook = 0.f;
	int32 WildQuestStage(int32 Site) const;
	void SetWildQuestStage(FQuestRun& Run, int32 Stage);
	const FRDWildQuestDef* QuestOfRun(const FQuestRun& Run) const;
	void ClearQuestStageActors(FQuestRun& Run);
	FVector2D QuestPoint(const FQuestRun& Run, const FString& Spec, int32 Salt) const;
	ARDTownsfolk* SpawnQuestFolk(FQuestRun& Run, FName QRole, const FString& Title, const FString& Def, const TArray<FString>& Lines, const FVector2D& At);
	void SpawnQuestThing(FQuestRun& Run, const FString& Prefix, const FVector2D& At, float HeightM, FName Item);
	void SpawnQuestMonsters(FQuestRun& Run, int32 N, const FString& KindSpec, const FString& Named, float Hp, const FVector2D& At, float Ring);
	void QuestSiteLaid(const FRDWildPlace& P);
	FString WildQuestTalk(ARDTownsfolk* T);
	/** F on a quest's thing within reach (a clue, a flower, the stones), a beaten-down beast bound, a wild horse calmed */
	FString WildQuestInteract(const FVector& From);
	void AdvanceWildQuest(FQuestRun& Run);
	void FinishWildQuest(FQuestRun& Run, bool bWon);
	void BeginWildQuestStage(FQuestRun& Run, const TMap<FString, FString>& M);
	void TickWildQuests12(float Dt, const FVector& Her);
	void TameWildHorse(FQuestRun& Run);
	void SetWeatherNamed(const FString& Name, bool bHold);
	/** tests: "wq|<site>|<quest>|<stage>|<do>|<progress>|<n>|<choice>|<point x>|<point y>|<monsters>|<alive>|<things left>|<gold given>|<hint>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild12") TArray<FString> GetWildQuestRunLines() const;
	/** tests: a quest's people: "<role>|<title>|<x>|<y>|<z>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild12") TArray<FString> GetWildQuestFolkLines(int32 Site) const;
	/** tests: a quest's things and monsters: "thing|x|y|z|taken", "monster|x|y|z|dead|hp|max", "horse|x|y|z|0" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild12") TArray<FString> GetWildQuestThingLines(int32 Site) const;
	// ---- the list of 2026-11-12's fourth phase: the lairs hidden behind something (RDWildLair12.cpp, 924 lairs)
	/** "monster lairs do not have any special structure around them. they should be hiding behind something, a stand of trees, a
	 *  ruin, a cave, an abandoned house, an earth berm": a lair's cover (a ruin kind's fields: its parts laid round the lair, its
	 *  biomes and weight; HideR the circle its monsters keep to, GapYaw its opening's way in its frame) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild12") TArray<FRDWildRuinKind> WildLairCovers;
	/** the cover a lair has (an index into WildLairCovers, -1: none), from its id and its biome */
	int32 WildLairCoverOf(const FRDWildPlace& P) const;
	mutable TMap<int32, int32> WildLairPicks;
	void LayWildLair(ARDWildChunk* C, const FRDWildPlace& P, const FRDWildRuinKind& K);
	/** a lair's den: its place, or where the land rises or falls more than 2.5 m within 8 m of it, the dry ground of the least
	 *  relief within 40 m */
	FVector2D WildLairMiddle(const FRDWildPlace& P) const;
	mutable TMap<int32, FVector2D> WildLairDens;
	/** the most the land rises or falls 8 m from a point, eight ways (metres) */
	float WildLairRelief(const FVector2D& A) const;
	TArray<FRuinLaid> WildLairsLaid;
	/** tests: "lair|<id>|<cover>|<x>|<y>|<pieces>|<exit x>|<exit y>|<name>|<yaw>|<reach m>" for each lair laid in the chunks made */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild12") TArray<FString> GetWildLairLines() const;
	/** tests: the nearest lair of a cover to a point (metres) within MaxKm: "id|x|y|yaw|name" or "" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild12") FString FindWildLair(FName Cover, float X, float Y, float MaxKm, float MaxReliefM = 1000.f) const;
	/** tests: every cover's count among the world's lairs within MaxKm of a point: "<cover>|<count>" (and "none|<count>") */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild12") TArray<FString> CountWildLairs(float X, float Y, float MaxKm) const;
	/** tests: how hidden a laid lair's monsters are: sight lines from an eye 1.7 m over the ground at Ways points DistM round its
	 *  middle to each living monster within its cover (its feet + 0.5, 1.1 and 1.7 m), traced against the cover's own pieces
	 *  (complex collision: leaves count): "<blocked>|<lines>|<monsters>|<blocked by something else>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild12") FString WildLairSight(int32 Id, float DistM, int32 Ways) const;
	/** tests: a laid lair's pieces, as GetWildRuinPieceLines */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild12") TArray<FString> GetWildLairPieceLines(int32 Id) const;
	/** the piece lines of one laid record (ruin or lair) */
	TArray<FString> PieceLinesOf(const FRuinLaid* X) const;
	/** tests: a laid ruin's pieces: "<mesh>|<x>|<y>|<bottom z>|<top z>|<ground z under its middle>|<solid>|<lift>" (cm; solid 1 it
	 *  stops her, 0 its collision is on with nothing in it to stop her, - off; lift how far its part raised it, -1 laid otherwise) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild12") TArray<FString> GetWildRuinPieceLines(int32 Id) const;
	TArray<FRuinLaid> WildRuinsLaid;
	TSet<int32> WildRuinsTold;
	float WildRuinLook = 0.f;
	void TickWildRuins12(float Dt, const FVector& Her);
	/** tests: "ruin|<id>|<kind>|<title>|<x>|<y>|<pieces>|<boxes>|<guards>|<name>|<yaw>|<guards standing>|<inside a piece>" (its front
	 *  is its yaw's way) for each ruin laid in the chunks made */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild12") TArray<FString> GetWildRuinLines() const;
	/** tests: the nearest ruin of a kind to a point (metres), searched over the world's places within MaxKm: "id|x|y|yaw|name" or "" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild12") FString FindWildRuin(FName Kind, float X, float Y, float MaxKm) const;
	/** tests: every kind's count among the world's ruins within MaxKm of a point: "<kind>|<count>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild12") TArray<FString> CountWildRuins(float X, float Y, float MaxKm) const;
	// ---- the seventh phase: the small points of interest and the encounter director (RDWildPoi.cpp; 912 from poi.json)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TArray<FRDWildPoiKind> WildPoiKinds;
	/** the share of the 120 m grid's cells that hold one */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") float WildPoiFill = 0.8f;
	/** the director: an encounter on her way once this long has gone by with nothing to do within WildEngageM (cm) of her */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") float WildEncounterGap = 25.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") float WildEngageM = 4500.f;
	struct FRDWildPoiLive { int32 Id = 0; int32 Kind = -1; FVector At = FVector::ZeroVector; TWeakObjectPtr<ARDWildChunk> Chunk; };
	TArray<FRDWildPoiLive> WildPoiLive;
	/** the list of 2026-11-10: the placed ambushes already sprung this play (their ids) */
	TSet<int32> WildAmbushSprung;
	TMap<int32, float> WildPoiReadyAt;
	TArray<TWeakObjectPtr<ARDMonster>> WildRoamers;
	TArray<FString> WildEngagements;
	float WildLastEngaged = -1.f, WildEncounterTick = 0.f, WildLastNearSaid = -100.f;
	FString WildLastNear;
	int32 WildPoisLaid = 0, WildPoisUsed = 0, WildEncountersMade = 0;
	bool IsWildPoiUsed(int32 Id) const;
	/** one of the wilds' pieces (by its prefix) laid in a chunk at a point (metres), turned, scaled, sunk; a landmark's drawn far */
	UStaticMeshComponent* LayWildPiece(ARDWildChunk* C, const FString& Prefix, const FVector2D& At, float Yaw, float Scale, float Sink, bool bCollide, bool bFar, FRandomStream& R, UStaticMesh* Only = nullptr);
	/** the list of 2026-12-19, PR 5 (RDList30c.cpp): where a scenery's house laid at its table's scale stands (metres): from Want out along
	 *  the way from the place's middle O (else its frame's -X) and round it, the nearest spot whose footprint (1.5 m round it) meets none of
	 *  Comps' pieces and none of the scenery's uses, people and hazards (RDHouses30Keep), stands on no water and on ground within 3 m;
	 *  false when none within 30 m */
	bool Houses30Spot(const UStaticMesh* M, const FVector2D& Want, const FVector2D& O, float Yaw0, float Yaw, const TArray<TWeakObjectPtr<UPrimitiveComponent>>& Comps, FVector2D& Out, float& MovedM) const;
	/** "Item|min|max|chance" lines rolled */
	TArray<FName> RollWildThings(const TArray<FString>& Things, FRandomStream& R) const;
	/** the monster kinds the wilds meet at a tier */
	void WildKindsForTier(int32 Tier, TArray<int32>& Kinds) const;
	/** the director's lost satchels (gone with her far off, as its roamers) */
	TArray<TWeakObjectPtr<ARDLootPile>> WildRoamPiles;
	/** the list of 2026-11-11's fifth phase (RD/RDWild11.cpp): what the director met her with besides monsters and piles: the people
	 *  on the way (they talk and give), the herds; gone once she is 250 m away, as the roamers */
	TArray<TWeakObjectPtr<ARDTownsfolk>> WildRoamFolk;
	TArray<TWeakObjectPtr<class ARDWildAnimal>> WildRoamHerd;
	int32 WildDirectorPlaces = 0;
	/** the director's new kinds: a point of interest laid ahead of her, a herd, a person on the way; what it made */
	int32 MakeWildEncounter11(const FRDWildPoiKind& K, const FVector2D& At, FRandomStream& Rs);
	/** one met on the way gives her their gift (and gold) the first time she speaks to them */
	bool GiveWildGift(ARDTownsfolk* T);
	/** a sum of gold at a place of the wilds, grown with its tier as a kill's (RDTierGold) */
	int32 WildGoldAt(int32 Base, const FVector& At) const;
	/** the fifth phase's tick in the wilds: the leaves blowing round her in the meadows and woods, the splash and wake as she
	 *  goes in water */
	void TickWild11(float Dt, const FVector& Her);
	/** the leaves blown round her (a Niagara system before the camera) where she is in one of WildLeavesBiomes, out of towns */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild11") TObjectPtr<UNiagaraSystem> WildLeavesFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild11") TArray<FString> WildLeavesBiomes;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild11") float WildLeavesAhead = 700.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild11") float WildLeavesScale = 1.f;
	UPROPERTY(Transient) TObjectPtr<class UNiagaraComponent> WildLeavesComp = nullptr;
	/** tests (888 meadows11's screening): the leaves' system changed now (the one blowing taken away, the new one made where she
	 *  is) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild11") void SetWildLeavesFx(UNiagaraSystem* Fx);
	FString WildLeavesBiome;
	float WildLeavesClock = 0.f;
	/** the list of 2026-11-11 (Graymourne: "the terrain should be shoreline, with the water extending out into an ocean. the player
	 *  should be able to fall into the water, but be able to walk out via ramps. the docks should not be surrounded by walls"):
	 *  the port on its coast with the sea lifted to its harbour's water round it (FRDWildWorld::bPortSea), no blockers along the
	 *  harbour's edges but ramps up out of it (Port.Ramp), no wall along the harbour */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild11") bool bPortWaterOpen = false;
	/** "when the player goes in the water, there should be displacement, a splash and a wake": a splash where she comes into water
	 *  (falling or running in), rings on its face round her while she stands in it, a wake behind her as she wades */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild11") TObjectPtr<UNiagaraSystem> WaterSplashFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild11") TObjectPtr<UNiagaraSystem> WaterRingFx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild11") float WaterSplashScale = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild11") float WaterRingScale = 1.f;
	/** where the water's face is under her (cm): the wilds' water or the harbour's; false: none */
	bool WaterFaceAt(const FVector& At, float& Z) const;
	bool bInWater = false;
	float WaterWakeClock = 0.f, LastSplashTime = -100.f;
	// ---- swimming (the user's of 2026-11-12: "create swimming animations for all current playable classes that are found in
	// the choose a hero menu. create a splash sound for when a player falls into the water or is swimming. have water
	// displacement and a wake for when the player moves through the water"; RD/RDSwim.cpp, 921)
	/** each hero's swimming clips (921 clips), by hero name as RiderClips */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Swim") TMap<FName, FRDSwimClips> SwimClips;
	/** she swims once her feet are this far under the water's face (cm; the swim floor under deep water is 145 cm down) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Swim") float SwimDepth = FRDWildWorld::SwimDepthCm;
	/** her speed swimming, a share of her walk's */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Swim") float SwimSpeedMul = 0.55f;
	/** her pelvis this far under the water's face while she swims along (her back at the face), her head this far over it while
	 *  she treads (cm; the rest of her follows the clip) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Swim") float SwimPelvisMove = 6.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Swim") float SwimHeadIdle = 18.f;
	/** the swim loop from this speed (cm/s), the treading idle below it */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Swim") float SwimMoveFrom = 40.f;
	/** a stroke's sound every this many seconds of the swim loop, as she moves */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Swim") float SwimStrokeEvery = 0.67f;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Swim") bool bSwimming = false;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Swim") bool IsSwimming() const { return bSwimming; }
	/** on the horse or swimming: no blow, block, roll, dash, chi, stealth or ability (one gate for them all: PR #53's review) */
	bool IsRidingOrSwimming() const { return bMounted || bSwimming; }
	/** tests: strokes sounded, swims begun */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Swim") int32 SwimStrokes = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Swim") int32 SwimsBegun = 0;
	/** tests: "swim|<on>|<clip>|<her head over the face cm>|<speed>|<max walk>|<strokes>|<begun>|<ripples>|<her pelvis over it>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Swim") FString GetSwimLine() const;
	void TickSwim(float Dt, class ACharacter* C, bool bIn, float Fz);
	void EndSwim(class ACharacter* C);
	FName SwimClipNow;
	bool bSwimMoving = false;          // (swimming along, not treading: on from SwimMoveFrom, off under 60 % of it)
	TWeakObjectPtr<ACharacter> SwimPawn;
	UPROPERTY(Transient) TObjectPtr<UAnimMontage> SwimMontage = nullptr;
	FVector SwimMeshWas = FVector::ZeroVector;
	float SwimJumpWas = 0.f, SwimStrokeClock = 0.f, WadeClock = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Swim") int32 WadeSteps = 0;
	// ---- the water's displacement (the water's material reads the ripples from a parameter collection: 8 sources, each a place,
	// the time it began and its strength, rings spreading from each over the face's normal; her own a bulge where she is)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Swim") TObjectPtr<class UMaterialParameterCollection> WaterRipples = nullptr;
	int32 RippleNext = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Swim") int32 RipplesMade = 0;
	void AddWaterRipple(const FVector& At, float Strength);
	void TickWaterRipples(const FVector& Her, bool bIn, float Fz, float Speed);
	/** the rings on the water's face, our own (no pack's ripple showed on the harbour's water by day: 920 port's screening): a
	 *  flat ring (WaterRingMesh, a plane, in WaterRingMaterial: its Fade parameter) growing from a radius to another and fading
	 *  over its life; a big one where she comes in */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild11") TObjectPtr<UMaterialInterface> WaterRingMaterial = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild11") TObjectPtr<UStaticMesh> WaterRingMesh = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild11") FVector2D WaterRingRadius = FVector2D(35.f, 190.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild11") float WaterRingLife = 1.6f;
	struct FWaterRing { TWeakObjectPtr<UStaticMeshComponent> C; TWeakObjectPtr<UMaterialInstanceDynamic> M; float Age = 0.f, Life = 1.f, From = 30.f, To = 200.f, Strength = 1.f; };
	TArray<FWaterRing> WaterRingsLive;
	void MakeWaterRing(const FVector& At, float From, float To, float Life, float Strength);
	void TickWaterRings(float Dt);
	/** tests: the rings on the water now */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild11") int32 GetWaterRingsLive() const { return WaterRingsLive.Num(); }
	/** the splashes and rings made, each ended after WaterFxLife s (a pack's ripple can loop for ever) */
	TArray<TPair<TWeakObjectPtr<UNiagaraComponent>, float>> WaterFxMade;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild11") float WaterFxLife = 2.5f;
	/** tests: splashes and wake rings made, the last splash's place */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Wild11") int32 WaterSplashes = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Wild11") int32 WaterRings = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Wild11") FVector LastSplashAt = FVector::ZeroVector;
	/** tests: whether she is in water now, and its face's height (cm; -1e9 none) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild11") float GetWaterFaceUnderHer() const;
	/** the loaded chunk a point (cm) is in (null: none) */
	class ARDWildChunk* WildChunkAtCm(const FVector2D& At) const;
	/** tests: "leaves|<on 0/1>|<biome>|<particles>|<x>|<y>|<z>"; "folk|<title>|<x>|<y>|<given 0/1>" for the director's people; "herd|<kind>|<n>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild11") TArray<FString> GetWild11Lines() const;
	void SpawnWildPoi(ARDWildChunk* C, const FRDWildPlace& P);
	const FRDWildPoiLive* WildPoiNear(const FVector& From, float Reach) const;
	FString WildPoiDescribe(const FVector& From) const;
	FString WildPoiInteract(const FVector& From);
	void TickWildEncounters(float Dt, const FVector& Her);
	/** what met her (tests): "<time>|near|<what>|", "<time>|met|<kind>|<x>|<y>", "<time>|used|<kind>|<what it said>", and last
	 *  "state|<laid>|<used>|<encounters asked>|<roamers>|<last engaged>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild") TArray<FString> GetWildEncounterLines() const;
	// ---- the eighth phase: the ridable horse (RDHorse.cpp; 913)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Horse") FRDHorseDef HorseDef;
	/** each hero's rider clips, by her name */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Horse") TMap<FName, FRDRiderClips> RiderClips;
	UPROPERTY(Transient, BlueprintReadOnly, Category = "RandomDungeon|Horse") TObjectPtr<class ARDHorse> Horse;
	UPROPERTY(Transient, BlueprintReadOnly, Category = "RandomDungeon|Horse") TObjectPtr<class ARDHorse> StableHorse;
	bool bMounted = false;
	FVector MountMeshWas = FVector::ZeroVector, BoomOffsetWas = FVector::ZeroVector;
	float BoomArmWas = 0.f;
	FName RiderClipNow;
	float JumpWas = 0.f, StableLookIn = 0.f;
	UPROPERTY(Transient) TObjectPtr<class UAnimMontage> RiderMontage;
	/** the rider clip playing (the list of 2026-11-12: two gaits share one) */
	UPROPERTY(Transient) TObjectPtr<class UAnimSequenceBase> RiderClipAsset;
	FVector HorseSpotBeside(const APawn* Her) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Horse") bool HasHorse() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Horse") bool IsMounted() const { return bMounted; }
	/** the stable's price now (HorseDef.Price x the tier's price) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Horse") int32 HorsePriceNow() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Horse") bool BuyHorse();
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Horse") bool CallHorse();
	/** the list of 2026-11-12: with a bought horse and a tamed one, the other one saddled (at the stable; not while riding) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Horse") bool SwapHorse();
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Horse") bool MountHorse();
	/** bNow: off at once, no clip (a death, a test); else the pack's horse stops first and she climbs down beside it */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Horse") bool DismountHorse(bool bNow = false);
	/** tests: "<owned>|<spawned>|<mounted>|<x>|<y>|<z>|<its clip>|<its rate>|<her speed>|<saddle z>|<her pelvis z>|<her rider clip>|<the stable's horse>|<her pelvis from the saddle, flat (cm)>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Horse") FString GetHorseState() const;
	/** Coat: -1 by whose it is (the stable's grey, her bay), 0 the bay, 1 the grey (a tamed horse) */
	class ARDHorse* SpawnHorseAt(const FVector& At, float Yaw, bool bHers, int32 Coat = -1);
	void TickHorse(float Dt);
	// ---- the user's of 2026-11-18 (RDHorse15.cpp; 933): the Ultimate Horse Pack's horse (HorseDef.bPack): the ride with momentum
	// (speeding up, slowing, turning by the speed, backing, a sudden stop), getting on and off by the pack's clips, a jump and a
	// rear, the hooves heard by the ground and dust thrown up, swimming, a hit taken
	enum class ERide15 : uint8 { None, Mounting, Riding, Dismounting };
	struct FRide15
	{
		ERide15 Phase = ERide15::None;
		float T = 0.f, Len = 0.f;          // (the getting on's or off's clip: its time, its length)
		bool bLeft = true;                 // (from the horse's left)
		float Yaw = 0.f, Speed = 0.f;      // (the horse's heading (deg) and its speed along it (cm/s; under 0 backing))
		bool bBack = false, bAir = false, bSwim = false, bRear = false, bStop = false, bWantOff = false, bJumped = false;
		float ActT = 0.f;                  // (the rear's, the landing's, the hit's, the sudden stop's time left)
		float HitT = 0.f, IdleT = 0.f, SnortT = 8.f, Pitch = 0.f, Lift = 0.f, LastHealth = -1.f;
		FVector OffAt = FVector::ZeroVector; bool bOffPlaced = false;
		FName Gait;                        // (the gait clip the horse plays: "idle", "walk", "run", "back", "swim", "swimidle")
		FString Surface;
		// (the movement's own, given back when she gets down)
		float MaxAccelWas = 0.f, BrakeWas = 0.f, FrictionWas = 0.f, BrakeFrictionWas = 0.f; bool bSepBrakeWas = false, bOrientWas = false;
		FRotator MeshRotWas = FRotator::ZeroRotator;
		// (tests)
		int32 Jumps = 0, Rears = 0, Hits = 0, Stops = 0, Swims = 0, Falls = 0, Dust = 0, Mounts = 0, Dismounts = 0, Blocked = 0;
		TMap<FString, int32> FallsOn;
	};
	FRide15 Ride15;
	bool MountHorse15(class ACharacter* C);
	bool DismountHorse15(class ACharacter* C, bool bNow);
	void FinishDismount15(class ACharacter* C);
	void TickRide15(float Dt, class ACharacter* C);
	/** where the rider's mesh goes this frame: the horse's rider socket's move from its rest, RiderFrameUp over the horse's origin */
	FTransform RiderFrame15() const;
	void PlayRider15(class ACharacter* C, class UAnimSequenceBase* Clip, bool bLoop, float Rate, float Blend);
	/** the hooves' ground: "Grass", "Dirt" or "Hard" (a town's streets, the cobbles, rock) */
	FString HoofSurface15(const FVector& At) const;
	/** the attack's button in the saddle rears the horse (standing or walking; not in the air, the water or a getting on or off) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Horse") bool RearHorse();
	/** tests: "<phase>|<speed>|<yaw>|<gait>|<rate>|<loops a second>|<pitch>|<swim>|<air>|<rear>|<jumps>|<rears>|<hits>|<stops>|
	 *  <swims>|<hoof falls>|<dust>|<last ground>|<her pelvis off its seat (cm)>|<left hand off the left rein>|<right ...>|<backing>|
	 *  <mounts>|<dismounts>|<blocked>|<falls on grass>|<on dirt>|<on hard ground>|<the horse's lift>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Horse") FString GetRideLine15() const;
	// ---- the horse's reel (the user's of 2026-11-19, RDReel16.cpp): -RDReel16 in the game, StartReel16 in play (a rehearsal)
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Reel16") void StartReel16(const FString& Go, const FString& Done, bool bShots);
	/** "<on>|<scene>|<sub>|<its time>|<the timeline's last line>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Reel16") FString GetReel16State() const;
	void TickReel16(float RealDt);
	bool Reel16FindSpots();
	bool bReel16 = false, bReel16Read = false, bReel16Going = false, bReel16Shots = false, bReel16Lake = false;
	int32 Reel16Stage = -1, Reel16Sub = 0;
	float Reel16T = 0.f, Reel16Yaw = 0.f, Reel16SwimYaw = 0.f, Reel16Base = 0.f, Reel16Aggro = 0.f, Reel16Lose = 0.f, Reel16Dry = 0.f, Reel16Swam = 0.f;
	bool Reel16Back = false;
	FVector2D Reel16Plains = FVector2D::ZeroVector, Reel16Shore = FVector2D::ZeroVector, Reel16Water = FVector2D::ZeroVector;
	// ---- the captain's two wilderness quests (2026-11-07, RDWildQuest.cpp): "wild:wolves" (the Mill Road Den's pack killed,
	// every one: read from the kills kept, WildKilled), "wild:patrol" (the lost patrol's remains found at the old watchtower)
	/** how many monsters a quest's place has (its kills' keys are its id x 16 + 0..N-1) */
	int32 WildQuestMonsters(const FRDWildPlace& P) const { return P.Quest == TEXT("wolves") ? 4 : 3; }
	/** where the patrol's remains lie (metres): before the watchtower's doorway, toward the road */
	FVector2D WildQuestRemainsAt(const FRDWildPlace& P) const;
	/** a wild quest's state from the world: 1 done (the pack dead, the remains found), else 0 */
	int32 WildQuestProgress(const FString& Goal) const;
	void WildQuestOnKill(const class ARDMonster* M);
	void TickWildQuests(const FVector2D& AtM);
	/** a quest's place is on the map while its quest is taken and not turned in (named, not found: no travel there) */
	bool IsWildQuestShown(int32 PlaceId) const;
	/** "goal|place id|name|x m|y m|kind|monsters|killed|progress|remains x m|remains y m|yaw|on the map" per wild quest (tests) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") TArray<FString> GetWildQuestLines() const;
	bool IsInLoadedTown(const FVector& At) const;
	/** inside the loaded town's wall (its maps are the town's) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") bool IsInTownWalls(const FVector& At) const;
	void DropWildChunksNear(const FVector2D& AtM, double HalfM);
	void SaveTownState();
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") void UnloadWildTown();
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") void LoadWildTown(int32 Ti, bool bNow);
	void FinishWildTownLoad();
	/** "town index|name|loading|section|her distance m|build s|loaded|dropped|in its walls|origin x|origin y|home" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") FString GetWildTownState() const;
	/** the map shown is the wilderness's (she is outside a town's walls) */
	bool IsWildMapShown() const { return bWild && !bInTownWalls; }
	// ---- the wilderness's map (RDWildMap.cpp, RDWildHUD.cpp)
	UPROPERTY(Transient) TMap<FIntVector, TObjectPtr<UTexture2D>> WildMapTex;
	TMap<FIntVector, double> WildMapUsed;
	TSet<FIntVector> WildMapPending;
	TMap<FIntVector, TArray<FColor>> WildMapCpu;
	TSharedPtr<struct FRDWMapStream, ESPMode::ThreadSafe> WildMapStream;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> WildFogTex;
	UPROPERTY(Transient) TObjectPtr<UTexture2D> WildMiniTex;
	/** the map's view: its middle (world metres) and metres a screen pixel */
	FVector2D WildMapCenter = FVector2D::ZeroVector;
	double WildMapMpp = 25.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") float WildMapOpenMpp = 5.f;
	double WildMapMinMpp = 0.9, WildMapMaxMpp = 380.0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") int32 WildMapMaxTiles = 360;
	int32 WildMapMaxLevel = 9, WildMapMaxInFlight = 16, WildMiniLevel = 8;          // (the list of 2026-11-16: 10 and 9 at 300 km; a tile's span is the frame's over 2^level, so one lower keeps their detail at 150 km)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") float WildMiniRadiusM = 280.f;
	FVector4 WildFogFor = FVector4(0, 0, 0, 0);
	int32 WildFogVersion = -1;
	double WildFogMpp = 0.0;
	/** how often the fog picture was made (the test: not once a frame while the map is dragged) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Wild") int32 WildFogBuilds = 0;
	double WildMiniTime = 0.0;
	FVector2D WildMiniFor = FVector2D::ZeroVector;
	/** the found place under the map's middle (its id, -1 none) */
	int32 WildMapHover = -1;
	FString WildMapHoverName, WildTravelRefusal, WildLastTravel;
	bool bWildDrag = false;
	FVector2D WildDragFrom = FVector2D::ZeroVector;
	int32 WildMapTilesMade = 0, WildTravels = 0;
	float WildMapWarmTimer = 0.f;
	bool bWildMadeLogged = false;
	/** the den's pack fell back to the place's own kind: said once a play (RDWildPlaces.cpp) */
	bool bWildWolvesWarned = false;
	double WildMapTileMs = 0.0;
	/** cells revealed in each 1.6 km block (the map's fog at its coarse zooms) */
	TMap<FIntPoint, int32> WildRevealCount;
	int32 WildMapLevelFor(double Mpp) const;
	double WildMapTileSpan(int32 L) const;
	UTexture2D* WildMapTile(int32 L, int32 I, int32 J, bool bAsk);
	void TickWildMap(float Dt);
	float WildRevealedShare(double Xm, double Ym, double Radius) const;
	/** the fog over the map: a picture over twice the view, and the part of it the view shows (UV0 to UV1) */
	UTexture2D* WildFog(const FVector2D& Mid, double Mpp, const FVector2D& SizePx, FVector2D& OutUV0, FVector2D& OutUV1);
	UTexture2D* WildMini(const FVector2D& At);
	void WildKnownPlaces(TArray<FRDWildPlace>& Out) const;
	/** a monster is after her near (fast travel is refused) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") bool IsWildCombat() const;
	void OpenWildMap(bool bResetZoom = true);
	void TickWildMapInput(APlayerController* PC, float Dt);
	/** to a place she has found (its id), not while a monster is after her (the reason in WildTravelRefusal) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") bool WildFastTravel(int32 PlaceId);
	/** -RDTownGo=town:<name>: the wilderness town of that name (case and spaces ignored) found and travelled to as the map's
	 *  fast travel does (the reason in WildTravelRefusal) */
	bool WildTravelToTown(const FString& Key);
	/** "middle x|middle y|m a pixel|level|tiles|tiles asked|tile ms|hovered id|hovered name|tiles made|refusal|last travel" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") FString GetWildMapState() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") void SetWildMapView(float Xm, float Ym, float Mpp);
	// ---- the list of 2026-11-12 (docs/improvements12.txt), its first phase (RD/RDList12.cpp): the mouse on the big map, a click
	// to teleport there (the console's rd.MapTeleport, once the map is revealed)
	/** the pointer is up over the big map: the town's and the wilds' always, any map while rd.MapTeleport is on */
	bool WantsMapPointer() const { return bMapOpen && bTacticalMaps && (bTown || (bMapClickTeleport && (bMapRevealAll || (MapAnyTp29() && IsWildMapShown())))); }   // (list 29, PR 5: the wilds' marks clicked unrevealed)
	/** the pointer leads the wilds' map's pick (it moved or clicked since the keys or the pad last moved the map): else the cross
	 *  does, as before (PR #54's review: the pad's A travelled to the place under a resting pointer) */
	bool bMapPointerLead = false;
	FVector2D MapPointerLast = FVector2D(-1.f, -1.f);
	/** rd.MapTeleport: a click on the big map teleports her there, once the map is revealed (rd.RevealMap) */
	UPROPERTY(BlueprintReadWrite, Category = "RandomDungeon|Map") bool bMapClickTeleport = false;
	/** the big map as last drawn (the HUD writes it): a world point W (cm) is on the screen at C + (W.Y - Vw.Y, Vw.X - W.X) x K; the
	 *  sheet the map is drawn on; 0 none drawn, 1 the wilds', 2 the town's, 3 a dungeon's */
	FVector2D MapXC = FVector2D::ZeroVector, MapXVw = FVector2D::ZeroVector;
	float MapXK = 0.f;
	FBox2D MapXSheet = FBox2D(ForceInit);
	int32 MapXKind = 0;
	/** the screen point over the big map as a world point (cm, its z 0); false off the sheet or with no map drawn */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Map") bool MapScreenToWorld(FVector2D Screen, FVector& Out) const;
	/** a click on the big map at this screen point, as the mouse makes it: with rd.MapTeleport on, there (once revealed); on the
	 *  wilds' map, to the found place under it; the outcome in LastMapClick; true when it moved her */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Map") bool ClickMapAt(FVector2D Screen);
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Map") FString LastMapClick;
	/** tests: "kind|C.x|C.y|Vw.x|Vw.y|K|sheet min x|min y|max x|max y" of the big map as last drawn; the Escape menu's line boxes as
	 *  "min x|min y|max x|max y" (the cards on a grid page) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Map") FString GetMapFrame() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Menu") TArray<FString> GetMenuBoxes() const;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Map") int32 MapTeleports = 0;
	/** tests: clicks the big map took (a press the real mouse dragged away is none: the test tries again) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Map") int32 MapClicks = 0;
	/** the pointer over the wilds' map: the found place under it (the HUD's pick) */
	FVector2D MapPressAt = FVector2D::ZeroVector;
	bool bMapPress = false, bMapPointerUp = false;
	void TickMapPointer(APlayerController* PC);
	bool MapTeleportTo(const FVector& World);
	/** the wilds: the nearest dry ground she can stand on within MaxM of Wm (metres; Wm moved there), false if none */
	bool WildStandableNear(FVector2D& Wm, double MaxM) const;
	/** the wilds: put her down on dry ground within 200 m of Wm (metres), a town far behind her let go; never a town's travel */
	bool WildPutDownNear(FVector2D Wm);
	// ---- the list of 2026-12-17, PR 5 (RDList29d.cpp): with rd.MapTeleport on, every mark the wilds' map draws a target (rd.MapAnyTp29)
	/** a mark of the wilds' map: a place (found, marked, a quest's, rd.Pois'), a landmark tower, a known cave, a roamer, a giant, a
	 *  contract's sign, her horse; At in metres; Id the place's (0: none); Town the town's index (-1: none) */
	struct FMapMark29 { FString Kind, Name; FVector2D At = FVector2D::ZeroVector; int32 Id = 0, Town = -1; };
	/** rd.MapAnyTp29 (1: every mark a target; 0: as before, only the found places travelled to) */
	static bool MapAnyTp29();
	/** every mark of the wilds' map on its sheet as last drawn, with its point on the screen (Known: the places the HUD drew, else
	 *  looked up) */
	void ForEachMapMark29(const TArray<FRDWildPlace>* Known, TFunctionRef<void(const FMapMark29&, const FVector2D&)> Each) const;
	/** the HUD's: the nearest mark within PickPx of PickAt, with rd.MapTeleport and rd.MapAnyTp29 on (else none) */
	void HoverMapMarks29(const TArray<FRDWildPlace>& Known, FVector2D PickAt, float PickPx);
	bool MapHoverScreen29(FVector2D& S) const;
	/** the key's line while rd.MapTeleport and rd.MapAnyTp29 are on (the mark under the pointer named), else empty */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FString GetMapTpLine29() const;
	/** a click at a screen point: -1 no mark there (the bare ground's rule then), 0 refused, 1 teleported */
	int32 ClickMapMark29(FVector2D Screen);
	/** to a mark: a town by its travel; anywhere else dry ground she can stand on, clear of the thing itself (a tower's foot by its
	 *  cave's mouth) and of what collides there; To where she was put (m) */
	bool TeleportToMark29(const FMapMark29& M, FVector2D& To, int32& Puts);
	bool TeleportToPlace29(const FRDWildPlace& P);
	/** a mark's stand: C the thing's middle, Pref the stand wanted, between MinR and MaxR of C (m) */
	void StandFor29(const FMapMark29& M, const FVector2D& HerM, FVector2D& C, FVector2D& Pref, double& MinR, double& MaxR) const;
	bool TowerOfMark29(const FMapMark29& M, FIntPoint& Cell, FVector2D& Site) const;
	float LandmarkRadius29(int32 Id) const;
	/** rd.Pois' listing: the landmark towers and their caves (the whole continent), the lookouts, waystones and regions' landmarks
	 *  within 60 km of her */
	void AddConsolePlaces29(const FVector2D& HerM, TFunctionRef<void(const FRDWildPlace&)> Add) const;
	FVector2D MapWorldToScreen29(const FVector2D& Wm) const;
	FMapMark29 MapHover29;
	bool bMapHover29 = false, bMapHoverForce29 = false;
	FVector2D MapHoverForceM29 = FVector2D::ZeroVector;
	float MapPickPx29 = 34.f;
	FString LastMapTp29;
	/** tests: the marks on the wilds' map as last drawn, "kind|name|x m|y m|stand's reach m|screen x|screen y" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") TArray<FString> GetMapMarks29() const;
	/** tests: the mark under the map's pick, "kind|name|x m|y m", or empty */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FString GetMapHover29() const;
	/** tests: the map's pick held over this world point (m) while bOn, as the pointer would be */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") void HoverMapAtWorld29(float Xm, float Ym, bool bOn);
	/** tests: a click on the wilds' map at this world point (m), as ClickMapAt takes the mouse's */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") bool ClickMapAtWorld29(float Xm, float Ym);
	/** tests: the last teleport to a mark, "kind|name|mark x|mark y|to x|to y|puts|clear 0/1", or empty */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FString GetLastMapTp29() const { return LastMapTp29; }
	// ---- the list of 2026-11-22's seventh phase (RDList16e.cpp): the towns' interiors batched by building and hidden unless seen
	static bool InteriorBatch16();
	void TickTownInteriors16(float Dt);
	/** tests: "<hide on>|<batch on>|<buildings>|<shown>|<hidden>|<people hidden>|<windows>|<interior batches>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List16") FString GetInteriors16() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List16") TArray<FString> GetInteriorLines16() const;
	struct FTownInterior16
	{
		bool bNever = false, bShown = true, bSet = false;
		uint8 Why = 1; int32 WhyWin = -1;
		FVector2D A = FVector2D::ZeroVector, B = FVector2D::ZeroVector;
		TArray<TWeakObjectPtr<class UInstancedStaticMeshComponent>> Ism;
		struct FProp { TWeakObjectPtr<class USceneComponent> C; bool bHidden0 = false; };
		TArray<FProp> Props;
		TArray<TWeakObjectPtr<class USceneComponent>> Hearths;
		TArray<int32> Doors, Windows;
	};
	TArray<FTownInterior16> TownInt16;
	/** the list of 2026-12-03 (item 13): the city's sound's share now (1: all of it; down to rd.CityHush22 indoors behind shut doors) and its
	 *  aim where she stands (RDList22d.cpp); eased at a steady rate over 1.5 s of real time (HushReal22: the real time of its last step) */
	float Hush22 = 1.f, HushReal22 = -1.f;
	float CityHushTarget22(const FVector& Her, class ARDSection* S) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List22") float GetCityHush22() const { return Hush22; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List22") float GetCityVolume22() const { return CityVol22; }
	TWeakObjectPtr<class ARDSection> TownInteriorsFor16;
	float TownInteriorTimer16 = 0.f;
	int32 TownIntShown16 = 0, TownIntHidden16 = 0, TownIntPeopleHidden16 = 0;
	// ---- the list of 2026-11-22's sixth phase (RDList16d.cpp): the towns' lights, people and Heaven's dome by distance
	void TickTownLod16(float Dt);
	static FName StreetLampTag16();
	/** tests: "<on>|<lights>|<built to shadow>|<shadowing now>|<street lamps>|<people and animals: full|half|quarter|eighth|not drawn>|<dome drawn, -1 none>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List16") FString GetTownLod16() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List16") TArray<FString> GetTownLodLines16() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List16") TArray<FString> GetTownLightLines16() const;
	/** one actor hidden by the distance rule or an interior's (by the reason's tag), shown again only if these rules hid it */
	static void SetHidden16(AActor* A, FName Why, bool bHide);
	struct FTownLight16 { TWeakObjectPtr<class UPointLightComponent> L; bool bShadows = false, bLamp = false; float Draw0 = 0.f, Fade0 = 0.f; };
	TArray<FTownLight16> TownLights16;
	TWeakObjectPtr<class ARDSection> TownLodFor16;
	TWeakObjectPtr<class UStaticMeshComponent> TownDome16;
	float TownLodTimer16 = 0.f;
	int32 TownShadowing16 = 0;
	int32 TownBands16[5] = { 0, 0, 0, 0, 0 };
	bool bTownLodApplied16 = false;
	int32 TownLodLightsSeen16 = -1;
	// ---- the list of 2026-11-22's third phase (RDList16c.cpp): the wilds' ground in levels of detail, collision near her only
	bool IsWildLod16() const;
	double WildChunkNearM16(const FIntPoint& C, const FVector2D& At) const;
	int32 WildDrawEveryFor16(double NearM, int32 Cur) const;
	bool WildCollisionFor16(double NearM, bool bHas) const;
	void AskWildRegrid16(ARDWildChunk* C, int32 Every, bool bCollision, bool bNow);
	void ApplyWildRegrid16(struct FRDWChunkData& D);
	void MakeWildCollision16(ARDWildChunk* C, const TArray<FVector>& V, const TArray<int32>& T, bool bSync);
	void TickWildLod16(const FVector2D& At);
	/** tests: "<ground-only jobs>|<in flight>|<longest swap ms>|<on>|<chunks drawn at 2 m>|<at 4 m>|<at 8 m>|<with collision>|<triangles>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List16") FString GetWildLod16() const;
	/** tests: the seams between chunks of two steps measured on their meshes; the trees' and rocks' feet on coarse chunks; every mover of
	 *  the wilds on a chunk with collision (RDList16c.cpp) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List16") FString GetWildSeams16() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List16") FString GetWildFootGaps16() const;
	/** the list of 2026-11-27 (RDList18.cpp): every plant within MaxM of her on ground steeper than MinSlopeDeg against the drawn ground under
	 *  its footprint, by mesh */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List18") FString GetWildFoliageGaps18(float MaxM, float MinSlopeDeg) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List16") FString GetWildMoversOffGround16() const;
	// ---- the list of 2026-12-14's PR 2 (RDList28a.cpp, rd.WildLayers28): the scatter's local rules (FRDWildLayer28 on each entry)
	/** the rules' table the chunk jobs are given (made from WildBiomes when first asked, and again by RefreshWildLayers28) */
	TSharedPtr<const struct FRDWLayers28, ESPMode::ThreadSafe> WildLayers28Snap;
	/** (PR 11, RDList28i.cpp) the forests' table (each entry's Forest28 taken where on), made beside it; a job asked with rd.Forests28 1 gets it */
	TSharedPtr<const struct FRDWLayers28, ESPMode::ThreadSafe> WildLayers28SnapF28;
	int32 WildLayers28Version = 0;
	// ---- the list of 2026-12-14's PR 12 (RDList28j.cpp, rd.Savannah28): the savannahs
	/** rd.Savannah28's table (the savannah-only entries ruled, each entry's SavannahLayer28 where it has one), made beside WildLayers28Snap */
	TSharedPtr<const struct FRDWLayers28, ESPMode::ThreadSafe> WildSavannah28Snap;
	/** (the merge of PRs 11 and 12) the table with rd.Forests28 and rd.Savannah28 both on; WildLayers28Pick the jobs' table for a pair */
	TSharedPtr<const struct FRDWLayers28, ESPMode::ThreadSafe> WildLayers28SnapFS28;
	const TSharedPtr<const struct FRDWLayers28, ESPMode::ThreadSafe>& WildLayers28Pick(bool bForests, bool bSavannah) const
	{ return bForests ? (bSavannah ? WildLayers28SnapFS28 : WildLayers28SnapF28) : (bSavannah ? WildSavannah28Snap : WildLayers28Snap); }
	/** tests: "<switch>|<table version>|<savannah-only entries>|<entries with a savannah rule>|<rules in rd.Savannah28's table>|<neighbourhood
	 *  rules in it>|<rules in the table before>" then ";<biome>|<mesh>|<only 0/1>|<rule 0/1>|<its rules in rd.Savannah28's table>" for each
	 *  entry with either */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List28") FString GetWildSavannah28Info() const;
	/** tests: the view from a camera UpM over the world's ground at (Xm, Ym), turned to Yaw and pitched PitchDeg (down < 0); UpM 0 gives her
	 *  view back (ViewFromAbove28's camera) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List28") bool ViewSavannah28(float Xm, float Ym, float UpM, float Yaw, float PitchDeg);
	/** a chunk job's switch and rules, read once as it is asked (AskWildChunk, WildPutHer) */
	void StampWildJob28(struct FRDWChunkData& D);
	/** the component an entry's own-cull, far-form or coloured instances go on (one per mesh and variant in a chunk) and their adding (the
	 *  houses' rooms' clears in the near set, a palisade's bare ground), the colour into custom data float 0 */
	UHierarchicalInstancedStaticMeshComponent* WildInstComp28(ARDWildChunk* C, const FRDWildFoliage& F, const struct FRDWChunkData& D, int32 K, bool bNearSet, TMap<TPair<UStaticMesh*, int32>, UHierarchicalInstancedStaticMeshComponent*>& Cache);
	int32 AddWildInsts28(ARDWildChunk* C, UHierarchicalInstancedStaticMeshComponent* H, const struct FRDWChunkData& D, int32 K, int32 From, int32 N, bool bClears);
	/** the rules' table made again from WildBiomes (a test that wrote rules into WildBiomes in play; 887 / 977 write them in the level): the
	 *  chunks asked after it take it; the entries with a rule */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List28") int32 RefreshWildLayers28();
	/** tests: "<switch>|<table version>|<entries with a rule>|<entries>|<entries with a neighbourhood rule (PR 3)>" then ";<biome>|<mesh>|<rules>"
	 *  for each entry with a rule */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List28") FString GetWildLayers28Info() const;
	/** tests: an entry's rule (the biome's first entry of that mesh, by its name or path) at a world point (m), the ground's height and slope
	 *  from the world's model: "<found>|<keep>|<noise>|<height>|<slope>|<scale>|<tint>|<h m>|<slope deg>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List28") FString GetWildLayer28At(const FString& Biome, const FString& Mesh, float Xm, float Ym) const;
	/** tests: every instance of a mesh (by name) on the wild chunks within MaxM of her: "<x>|<y>|<z>|<scale>|<tint or ->|<end cull cm>|<far 0/1>|<near set 0/1>" (cm) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List28") TArray<FString> GetWildLayers28Lines(const FString& Mesh, float MaxM) const;
	// ---- the list of 2026-12-14's PR 10 (RDList28h.cpp, rd.Grass28, rd.Meadows28): the grasslands and meadows
	/** the groups laid whole (977 meadows, from meadows28.json): outcrops, lone trees, clusters, a meadow's rock-and-bush groups */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List28") TArray<FRDWildGroup28> WildGroups28;
	/** tests: "<rd.Grass28>|<rd.Meadows28>|<rd.WildLayers28>|<table's switches>|<groups in the table>|<entries appended for a switch>|<of them
	 *  laid (their switch on)>|<entries with a landmark rule>" then ";<group>|<biomes resolved>|<designs>|<members of its first design>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List28") FString GetWildGroups28Info() const;
	/** tests: every group's site within MaxM of (Xm, Ym) as the table the jobs are given decides it: "<group>|<site x>|<site y>|<why: ok or the
	 *  rule that refused it>|<members planned>|<members found laid within 30 cm>|<path m>|<water m>|<landmark m>" then ";<mesh>,<x>,<y>,<z cm>,
	 *  <laid 0/1>" for each member (m; refused sites only when bRefused) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List28") TArray<FString> GetWildGroups28Sites(float Xm, float Ym, float MaxM, bool bRefused) const;
	/** tests: the world's own measures at a point: "<curvature m (RDWildCurve28 at RadiusM; > 0 a hollow)>|<road, track or trail bed m (30 at
	 *  most)>|<water m (40 at most, 2 m rings; -1 unless bFull)>|<landmark m (5000 at most; -1 unless bFull)>|<prevailing wind x>|<y>|<biome>|
	 *  <biome weight>|<slope degrees (the world's height 2 m each way)>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List28") FString GetWildMeadow28At(float Xm, float Ym, float RadiusM, bool bFull) const;
	/** tests: every instance of a mesh (by name; "" every mesh) on the wild chunks within MaxM of her with its turn: "<mesh>|<x>|<y>|<z>|<scale>|
	 *  <up x>|<up y>|<up z>|<end cull cm>" (cm) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List28") TArray<FString> GetWildGrass28Lines(const FString& Mesh, float MaxM) const;
	/** tests: the landmarks' sites within MaxM of (Xm, Ym): "<tower|region>|<x>|<y>|<the generator's own site agrees 1/0>" (m) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List28") TArray<FString> GetWildLandmarks28(float Xm, float Ym, float MaxM) const;
	// ---- the list of 2026-12-14's PR 5 (RDList28c.cpp, rd.Trails28): the trails drawn as ribbons on the drawn ground near her
	/** the trails' worn earth (977 trails: M_RD_WildTrail28) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TObjectPtr<UMaterialInterface> WildTrailMaterial28 = nullptr;
	/** the ribbons' components, kept and used again as chunks come and go (none attached to a chunk) */
	UPROPERTY(Transient) TArray<TObjectPtr<UProceduralMeshComponent>> WildTrailPool28;
	UPROPERTY(Transient) TObjectPtr<AActor> WildTrailCam28 = nullptr;
	TSharedPtr<struct FRDWTrailsRt28, ESPMode::ThreadSafe> WildTrailsRt28;
	void TickWildTrails28(float Dt, const FVector2D& Her);
	void ReleaseWildTrails28();
	/** tests: "<switch>|<ribbons shown>|<triangles>|<jobs in flight>|<built>|<longest build ms>|<longest apply ms>|<material>|<trail sets cached>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List28") FString GetWildTrails28Info() const;
	/** tests: every trail with a point within Rm of (Xm, Ym): "<kind>|<half width m>|<id>|<fade a>|<fade b>|<x>,<y>;<x>,<y>;..." (m) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List28") TArray<FString> GetWildTrails28Near(float Xm, float Ym, float Rm) const;
	/** tests: a trail's point in a biome (its weight 0.6 or more there, dry, 12 m from the trail's ends and 25 m from another trail) nearest
	 *  (Xm, Ym) within MaxKm (Kind -1 any): "ok|<x>|<y>|<kind>|<half width>|<dir x>|<dir y>|<id>" or "none|<why>" (game thread: it makes the
	 *  cells it asks for) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List28") FString FindWildTrail28(const FString& Biome, float Xm, float Ym, float MaxKm, int32 Kind = -1);
	/** tests: the ribbons' vertices within Rm of (Xm, Ym) against the drawn ground under each (its chunk's triangles): "<vertices>|<min dz cm>|
	 *  <max dz cm>|<under 0>|<over 10 cm>|<triangles facing down>|<ribbons>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List28") FString GetWildTrailRibbons28(float Xm, float Ym, float Rm) const;
	/** tests: the view from a camera UpM over the drawn ground at (Xm, Ym) looking straight down, its top toward Yaw; UpM 0 gives her view back */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List28") bool ViewFromAbove28(float Xm, float Ym, float UpM, float Yaw);
	// ---- the list of 2026-12-17, PR 13a (RDList29l.cpp): lava rivers and pools in the volcanic biomes, their glow and light, their harm,
	// the monsters kept out of them (rd.Lava29; the world's part read as it is made, FRDWildWorld::bLava29)
	/** the lava rivers' flowing material, drawn on their ribbons (978 volcano: VolcanoLand's MI_SimpleLavaFlow); none: WildLavaMaterial */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TObjectPtr<UMaterialInterface> LavaFlowMaterial29 = nullptr;
	/** the chunks' lava sheet (the gullies and the lava pools) in a world made with the lava and rd.Lava29 1 (978 volcano: VolcanoLand's
	 *  MI_StaticLava); none, or otherwise: WildLavaMaterial, as before */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TObjectPtr<UMaterialInterface> LavaPoolMaterial29 = nullptr;
	/** her health's share burned a second standing in lava, by the area's tier in bands of five (1-5, 6-10, ... 26-30) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TArray<float> Lava29BurnShare = { 0.08f, 0.09f, 0.10f, 0.11f, 0.12f, 0.13f };
	/** and standing within Lava29HeatM of it (the glowing ground's heat), by the same bands */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TArray<float> Lava29HeatShare = { 0.015f, 0.017f, 0.019f, 0.021f, 0.023f, 0.025f };
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") float Lava29HeatM = 2.f;
	/** the lava's lights near her: their colour, strength (candelas) and reach (cm); how many is rd.Lava29Lights */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") FLinearColor Lava29LightColour = FLinearColor(1.f, 0.36f, 0.08f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") float Lava29LightCd = 120.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") float Lava29LightReachCm = 1400.f;
	/** the ribbons' and the lights' components, kept and used again (none attached to a chunk) */
	UPROPERTY(Transient) TArray<TObjectPtr<UProceduralMeshComponent>> WildLavaRibbons29;
	UPROPERTY(Transient) TArray<TObjectPtr<class UPointLightComponent>> WildLavaLights29;
	TSharedPtr<struct FRDLavaRt29, ESPMode::ThreadSafe> WildLavaRt29;
	void TickWildLava29(float Dt, const FVector2D& Her);
	void ReleaseWildLava29();
	/** a monster's way Dir (a unit vector) out in the wilds turned off a lava river or pool 1.5 m ahead of it (by 15 degree steps up to 105,
	 *  the side it last took first); standing in one, the way out of it the nearest way; Dir itself with rd.Lava29 0 or no lava near */
	FVector LavaSteer29(class ARDMonster* M, const FVector& L, const FVector& Dir) const;
	/** whether a point (cm) lies in a lava river or pool grown by MarginCm (false with rd.Lava29 0 or a world made without them) */
	bool LavaAtCm29(const FVector& At, float MarginCm = 0.f) const;
	/** a wild monster's spot (cm) kept out of the lava: true when it lies in no river or pool grown by MarginCm, or was moved (its X and Y) to
	 *  the nearest dry ground within 30 m; false: none, it is not laid (the wilds' spawns: SpawnWildMonsterAt, SpawnWildMonsters) */
	bool LavaClearCm29(FVector& At, float MarginCm = 100.f) const;
	/** tests: "<rd.Lava29>|<world made with it>|<rivers>|<pools>|<rivers' length m within Rm of (Xm, Ym)>|<pools' area sq m within Rm>|
	 *  <pools within Rm>|<rivers within Rm>|<ribbons shown>|<ribbon triangles>|<lights on>|<her state: in, near or out>|<entries>|
	 *  <last burn's hp>|<its share>|<its type>|<burns>|<heats>|<spared (quiet)>|<monster turns>|<flow material>|<world's stats>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FString GetLava29Lines(float Xm, float Ym, float Rm) const;
	/** tests: the nearest lava pool or river to (Xm, Ym) within MaxKm with a dry, gentle stand point 4 to 12 m from its edge: "ok|<pool or
	 *  river>|<index>|<lava x>|<lava y>|<stand x>|<stand y>|<radius or half width m>|<the lava's middle on the line to the far side x>|<y>|
	 *  <a point beyond it x>|<y>" (m) or "none|<why>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FString FindLava29(float Xm, float Ym, float MaxKm) const;
	/** tests: the lava pools within MaxKm of (Xm, Ym), the nearest N: "<pools within MaxKm>;<x>|<y>|<radius>|<level>|<index>;..." (m) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FString GetLava29Pools(float Xm, float Ym, float MaxKm, int32 N) const;
	/** tests: the world's lava share at a point: "<lava>|<river>|<pool>|<sheet>|<ground z cm>|<in lava now 0/1>" (m) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FString GetLava29At(float Xm, float Ym) const;
	// ---- the list of 2026-12-17, PR 13b (RDList29x.cpp, 978 ash and 978 burned; behind rd.Lava29): the volcanic biomes' ash round her, the
	// embers over the lava, the burned land's places charred with charred beams strewn, some of their houses burning. The burned plants are
	// FRDWildFoliage entries (Lava29 1 the dead trees, bushes and grass 978 burned appends, 2 the green entries it marks)
	/** the ash falling round her (978 ash: the first of SourceArt/list29/ash29.json's "ash" found under /Game) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TObjectPtr<UNiagaraSystem> Ash29System = nullptr;
	/** the embers over the lava rivers and pools near her (978 ash: ash29.json's "embers") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TObjectPtr<UNiagaraSystem> Embers29System = nullptr;
	/** the burning houses' fire in their windows and on their roofs (978 ash: VolcanoLand's NS_FireLoop, else ash29.json's "fire"); none:
	 *  WildFireFx */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TObjectPtr<UNiagaraSystem> HouseFire29System = nullptr;
	/** the charred wood put on the burned land's props' wooden slots and the strewn beams (978 ash: House Forge's MI_Wood_Burnt); none:
	 *  WildSceneryMats' m13_burnt */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TObjectPtr<UMaterialInterface> Burnt29Material = nullptr;
	/** a slot is wood when its material's, its parent's or its base material's name holds one of these (lower case) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TArray<FString> Burnt29Words = { TEXT("wood"), TEXT("timber"),
		TEXT("plank"), TEXT("beam"), TEXT("roof"), TEXT("thatch"), TEXT("straw"), TEXT("log"), TEXT("shingle"), TEXT("bark"), TEXT("fence") };
	/** the effects' numbers, "<name>=<value>" (978 ash from ash29.json's "effects"; RDList29x.cpp names them and their defaults) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TArray<FString> Ash29Fx;
	/** the ash's, the embers' and the fires' components and the fires' lights, kept and used again (one let go is hidden and laid elsewhere) */
	UPROPERTY(Transient) TArray<TObjectPtr<class UNiagaraComponent>> Ash29Pool;
	UPROPERTY(Transient) TArray<TObjectPtr<class UNiagaraComponent>> Embers29Pool;
	UPROPERTY(Transient) TArray<TObjectPtr<class UNiagaraComponent>> HouseFire29Pool;
	UPROPERTY(Transient) TArray<TObjectPtr<class UPointLightComponent>> HouseFire29Lights;
	TSharedPtr<struct FRDAsh29Rt, ESPMode::ThreadSafe> WildAsh29Rt;
	/** each frame from TickWild: the ash, the embers and the burning houses' fires round her (twice a second, or when she moved 6 m) */
	void TickWildAsh29(float Dt, const FVector2D& Her);
	void ReleaseWildAsh29();
	/** WildDropAll's: the places the ash was laid for forgotten (PR #294's review; FRDAsh29Rt is RDList29x.cpp's own) */
	void ForgetWildAsh29Places();
	/** after a wild place is laid (SpawnWildPlaces): with rd.Lava29 on and the volcanic biomes' share at its middle 0.5 or more, the wooden
	 *  slots of its props from Props0 charred, charred beams strewn round it, rd.Lava29Burning of its houses from Houses0 burning (their fire
	 *  spots recorded under the place's id) */
	void BurnWildPlace29(class ARDWildChunk* C, const struct FRDWildPlace& P, int32 Props0, int32 Houses0);
	/** tests: "<rd.Lava29>|<rd.Ash29>|<ash shown>|<ash active>|<ash particles>|<embers shown>|<embers active>|<embers particles>|<fires shown>|
	 *  <fires active>|<fires particles>|<fire lights on>|<volcanic share where she stands>|<nearest lava m (-1 none within 2 km)>|<ash system>|
	 *  <embers system>|<fire system>|<burnt material>|<burned places recorded>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FString GetAsh29Info() const;
	/** the list of 2026-12-17, PR 10 (RDList29i.cpp): each frame from TickWild: the volcanoes' frame rate's fixes round her (rd.Volcano29) */
	void TickWildVolcano29(float Dt, const FVector2D& Her);
	/** tests: the volcanoes' fixes applied at once: "state29|<rd.Volcano29>|<active>|<why>|<biome>|<effects paused>|<skeletal meshes changed>|
	 *  <lights without shadow>|<pass ms>|<pass ms most>|<passes>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") FString ApplyVolcano29Now();
	/** tests: what stands round her, "volcano29|<key>=<value>|..." (RDList29i.cpp's census: the skeletal meshes, the effects, the lights, the
	 *  instances, the procedural meshes, the actors, the chunks and the threads' times) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") FString GetVolcano29Census();
	/** tests: within Rm of (Xm, Ym): "ok|<rd.Lava29>|<burned entries>|<green entries>|<burned plants>|<green plants>|<plants of either at a
	 *  volcanic share of 0.5 or more>|<chunks>|<burned places>|<props charred>|<slots charred>|<beams>|<houses>|<burning>|<fire spots>|
	 *  <measured window holes>" (the plants counted where the volcanic share is 0.5 or more) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FString GetBurned29Info(float Xm, float Ym, float Rm) const;
	/** tests: the nearest place of Kinds (comma separated; empty: any) within MaxKm of (Xm, Ym) whose middle is in the volcanic biomes (a
	 *  share of 0.5 or more): "ok|<kind>|<id>|<x m>|<y m>|<name>|<share>" or "none|<why>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FString FindBurned29(float Xm, float Ym, float MaxKm, const FString& Kinds) const;
	// ---- the list of 2026-12-24, PR 4 (RDList31c.cpp, 983 lava; behind rd.LavaLook31, 0: the lava as before): the lava's look
	/** the crusted, flowing lava (M_L31_Lava's instance; none: the lava as before) and the broken basalt of its banks (masked) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TObjectPtr<UMaterialInterface> LavaMaterial31 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TObjectPtr<UMaterialInterface> LavaBankMaterial31 = nullptr;
	/** the banks' dry lava rocks (each laid 0.3 to 1.5 m long whatever its mesh's size), and the thin smoke's looping system and its scale */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TArray<TObjectPtr<UStaticMesh>> LavaRocks31;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TObjectPtr<UNiagaraSystem> LavaSmoke31System = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") float LavaSmokeScale31 = 1.f;
	UPROPERTY(Transient) TArray<TObjectPtr<UProceduralMeshComponent>> LavaMeshes31;
	UPROPERTY(Transient) TArray<TObjectPtr<class UInstancedStaticMeshComponent>> LavaRockComps31;
	UPROPERTY(Transient) TArray<TObjectPtr<class UNiagaraComponent>> LavaSmokes31;
	TSharedPtr<struct FRDLavaRt31, ESPMode::ThreadSafe> LavaRt31;
	bool WildLavaLookOn31() const;
	/** a change of rd.LavaLook31: true when there is none to make; else the chunks dropped and made again once no job is in flight */
	bool TryFlipLava31();
	/** the lava's look waits for the jobs in flight to change: no regrid of the ground asked meanwhile (TickWildLod16) */
	bool bLavaFlipWaits31 = false;
	void TickWildLavaLook31(float Dt, const FVector2D& Her);
	void ReleaseWildLavaLook31();
	/** the nearest lava of a kind ("river", "pool", "gully"; empty: any) with ground to stand on 6 m from its edge: "ok|<kind>|<index>|<lava x
	 *  m>|<lava y>|<stand x>|<stand y>|<the edge's distance at the lava's point, negative>|<at the stand>|<its rise a metre>|<km>" or "none|<why>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List31") FString FindLava31(const FString& KindName, float Xm, float Ym, float MaxKm) const;
	/** rd.GoToLava: she is put down there, facing it: "ok|<kind>|<x m>|<y m>|<lava x>|<lava y>|<km>" or "no|<what to say>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List31") FString ConsoleGoToLava31(const FString& KindName);
	/** tests: "<the lava's edge m, negative inside>|<kind 1 river 2 pool 3 gully>|<flow x>|<flow y>" at a point (m) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List31") FString GetLavaEdge31(float Xm, float Ym) const;
	/** tests: "<switch>|<chunks made with it 0/1>|<material>|<surfaces>|<lava triangles>|<bank triangles>|<rocks>|<smokes>|<surfaces still to
	 *  come>|<refused>|<mean job ms>|<greatest>|<flips>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List31") FString GetLavaLook31Info() const;
	/** tests: the drawn lava's outline within Rm metres, from its meshes' own vertices (bOld: the 2 m sheet's), a point a metre along it:
	 *  "<triangles>|<lines>|<m>|<sharpest turn deg>|<turns>|<over 45>|<its x m>|<y>|<least lift over the drawn ground cm>|<greatest>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List31") FString GetLavaOutline31(float Xm, float Ym, float Rm, bool bOld) const;
	/** tests: drawn instances within Rm metres and those standing on lava: "<plants>|<on it>|<other pieces>|<on it>|<decals>|<on it>|<names>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List31") FString GetLavaOnIt31(float Xm, float Ym, float Rm) const;
	/** tests: the view from a camera Up metres over the ground at a point (m); Up 0 or less: hers again */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List31") void LavaTestCam31(float Xm, float Ym, float Up, float Yaw, float Pitch, float Fov);
	UPROPERTY(Transient) TObjectPtr<class ACameraActor> LavaCam31 = nullptr;
	// ---- the list of 2026-12-14's PR 11 (RDList28i.cpp, rd.Forests28, 977 forests): the forests
	/** tests: "<rd.Forests28>|<rd.WildLayers28>|<table version>|<entries with a forest rule in the forests' table>|<entries 977 forests
	 *  appended>" then ";<biome>|<mesh>|<kind>|<role: tree, under, debris, open, other>|<own density>|<density on>|<open in>|<open out>|
	 *  <debris 0/1>|<debris yaw>|<debris sink cm>|<rules>|<added 0/1>" for each entry whose forest rule is on */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List28") FString GetWildForests28Info() const;
	/** tests: the forest at a world point (m), from the world's functions: "<open>|<noise's clearing>|<paths' clearing>|<curvature at 20 m
	 *  (m, > 0 a hollow)>|<slope deg>|<biome>|<its weight>|<on a trail's bed 0/1>" (the paths' clearings only with rd.Trails28 1) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List28") FString GetWildForest28At(float Xm, float Ym) const;
	/** tests: a clearing of the noise in a biome nearest (Xm, Ym) within MaxKm (its middle open 0.97 or more, dry, off roads, the biome's
	 *  weight 0.8 or more, 24 m steps outward): "ok|<x>|<y>|<west x>|<east x>|<south y>|<north y>" (m: where its openness falls under 0.95
	 *  along the lines through it), or "none|<points tried>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List28") FString FindWildForest28Clearing(const FString& Biome, float Xm, float Ym, float MaxKm) const;
	/** tests: every instance of a debris entry's mesh (the forests' table's) on the wild chunks within MaxM of her, its box's bottom against
	 *  the drawn ground under it (its chunk's triangles): per mesh "<mesh>|<instances>|<bottom's middle dz p10 cm>|<median>|<p90>|<middles
	 *  within -30..+8 cm>|<the bottom's corners (drawn in to 0.7) highest dz p90>|<lowest dz p10>|<on a trail's bed>", joined by ";" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List28") FString GetWildForest28Debris(float MaxM) const;

	// ---- the list of 2026-12-14's PR 6 (RDList28d.cpp, rd.Ground28): the ground's new layers (leaf litter, wet soil and moss, tilled soil)
	/** a chunk job's ground switch, read once as it is asked (AskWildChunk, WildPutHer, AskWildRegrid16) */
	void StampWildGround28(struct FRDWChunkData& D);
	/** tests: the layers at a world point (m) as a chunk's worker computes them: "<switch>|<litter>|<wet>|<tilled>|<fresh water m>|<jungle>|
	 *  <canopy>|<field>|<field stage>|<crop>|<water kind>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List28") FString GetWildGround28At(float Xm, float Ym) const;
	/** tests: a layer's edge (0 litter, 1 wet, 2 tilled) nearest a point within RadiusM, on a 4 m grid: a dry, gentle point on the layer (itself 0.6 or
	 *  more, its four 4 m neighbours 0.5) and one off it (0.05 or less, its neighbours 0.1) 8 to 30 m from it:
	 *  "1|<on x>|<on y>|<off x>|<off y>|<on>|<off>|<points>" (m), or "0|<points>|<most>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List28") FString FindWildGround28(int32 Layer, float Xm, float Ym, float RadiusM) const;
	/** (PR 6's test) the nearest fair point well on a layer (0.6 or more, its four 4 m neighbours 0.5 or more) within 1.5 km: "1|x|y|weight"
	 *  or "0|...". The jungles' moss lies everywhere in them (0.35 or more), so it has no edge to find */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List28") FString FindWildGround28On(int32 Layer, float Xm, float Ym) const;
	/** tests: the drawn ground of the wild chunks within MaxM of her read from their meshes: "<chunks>|<vertices>|<litter v>|<wet v>|
	 *  <tilled v>|<field edge triangles>|<band triangles>|<between triangles>|<most litter>|<most wet>|<most tilled>|<rock v>|<snow v>|<mud v>"
	 *  (a new layer's vertex: 0.05 or more of it; an old layer's (rock, snow, mud): 0.3 or more, where a new one gives way wholly; a band triangle: a point inside it, where the rows are drawn (its field weight over 0.001),
	 *  reads a crop none of its field vertices has; between: the same where its field vertices have two crops) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List28") FString GetWildGround28Mesh(float MaxM) const;

	// ---- the list of 2026-12-14's PR 13 (RDList28k.cpp, 977 jungle, rd.Jungle28): the jungle dressed. The plants are FRDWildFoliage entries
	// (Jungle28 1 the dressing, 2 PR 4's stand-ins); here the low mist near her and the light shafts under the canopy by day
	/** the low mist (977 jungle: ElvenWatchtower's NS_Mist01, screened) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TObjectPtr<UNiagaraSystem> JungleMist28 = nullptr;
	/** the light shafts under the canopy (977 jungle: Wildlands' SM_FX_Godrays with its MI_FX_Godrays) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TObjectPtr<UStaticMesh> JungleShaftMesh28 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TObjectPtr<UMaterialInterface> JungleShaftMaterial28 = nullptr;
	/** the effects' numbers, "<name>=<value>" (977 jungle from SourceArt/wilderness/jungle28.json's "effects"; RDList28k.cpp names them) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TArray<FString> JungleFx28;
	/** the mist's and the shafts' components, kept and used again (one let go is hidden and laid again elsewhere) */
	UPROPERTY(Transient) TArray<TObjectPtr<class UNiagaraComponent>> JungleMistPool28;
	UPROPERTY(Transient) TArray<TObjectPtr<class UStaticMeshComponent>> JungleShaftPool28;
	/** each pool slot's spot (its cell's key; 0 free) */
	TArray<uint64> JungleMistKey28, JungleShaftKey28;
	TMap<FString, float> JungleFxNum28;
	int32 JungleFxNumOf28 = -1;
	double JungleNext28 = 0.0;
	FVector2D JungleLast28 = FVector2D(1e12, 1e12);
	int32 JungleLastSwitch28 = -1;
	bool bJungleWarmed28 = false;
	float JungleShare28 = 0.f, JungleCanopy28 = 0.f;
	/** a number of JungleFx28 (its default when it has none) */
	float JungleNum28(const TCHAR* Name, float Default);
	/** each frame from TickWild: the mist and the shafts round her laid, by the switch, the hour and the weather */
	void TickWildJungle28(float Dt, const FVector2D& Her);
	void ReleaseWildJungle28();
	/** tests: "<switch>|<density>|<mist shown>|<mist active>|<shafts shown>|<jungle swarms live>|<jungle share here>|<canopy here>|<day light>|
	 *  <mist system>|<shaft mesh>|<dressed entries>|<stand-in entries>|<rain>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List28") FString GetWildJungle28Info() const;
	/** tests: every mist and shaft laid: "mist|<x>|<y>|<z>|<active 0/1>|<shown 0/1>" and "shaft|<x>|<y>|<z>|<shown 0/1>|<height cm>|<pitch>" (cm) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List28") TArray<FString> GetWildJungle28Fx() const;
	/** tests: the plants of the wild chunks within Rm of (Xm, Ym) by the jungles' layers, against the ground's classes on a 2 m grid (near water:
	 *  within 10 m of water; steep: SteepDeg or more; on a trail: within 1.5 m of one; the rest): "area|<ha>|<near water ha>|<steep ha>|<trail
	 *  ha>|<other ha>|<water ha>" then "layer|<layer>|<n>|<per ha>|<near water per ha>|<steep per ha>|<trail per ha>|<other per ha>" and
	 *  "side|<dressed n>|<stand-in n>|<other n>" (game thread; the instances as laid, each counted once) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List28") TArray<FString> GetWildJungle28Counts(float Xm, float Ym, float Rm, float SteepDeg) const;
	/** tests: a jungle point (its share 0.85 or more, dry, off roads) nearest (Xm, Ym) within MaxKm whose 60 m round has water near (10 m) on
	 *  6 % of its ground or more and SteepDeg slopes on 6 % or more: "ok|<x>|<y>|<near water share>|<steep share>", or "best|..." / "none" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List28") FString FindWildJungle28(float Xm, float Ym, float MaxKm, float SteepDeg) const;

	// ---- the list of 2026-12-28, PR 15 (RDList34h.cpp, 987 steppes; behind rd.Steppes34, 0: the steppes as before): the dinosaur steppes lush
	/** a lake's outcrop (its front +X at the water's edge, its foot at z 0) and the lip its spring falls from (cm, in its frame) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TObjectPtr<UStaticMesh> SteppesRock34 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") FVector SteppesLip34 = FVector(0.0, 0.0, 800.0);
	/** the falling water, the foam at its foot, the low mist (none: the jungle's) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TObjectPtr<UNiagaraSystem> SteppesFall34 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TObjectPtr<UNiagaraSystem> SteppesFoam34 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TObjectPtr<UNiagaraSystem> SteppesMist34 = nullptr;
	/** the woods' light shafts: light added, faded at both ends (the jungle's own material is a pack's white sheets, too strong between these trees); none: the jungle's */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TObjectPtr<class UMaterialInterface> SteppesShaft34 = nullptr;
	/** the effects' numbers, "<name>=<value>" (steppes34.json's "effects"; RDList34h.cpp names them) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TArray<FString> SteppesFx34;
	UPROPERTY(Transient) TArray<TObjectPtr<class UNiagaraComponent>> SteppesMistPool34;
	UPROPERTY(Transient) TArray<TObjectPtr<class UStaticMeshComponent>> SteppesShaftPool34;
	UPROPERTY(Transient) TArray<TObjectPtr<class UStaticMeshComponent>> SteppesRocks34;
	UPROPERTY(Transient) TArray<TObjectPtr<class UNiagaraComponent>> SteppesFalls34;
	TSharedPtr<struct FRDSteppesRt34, ESPMode::ThreadSafe> SteppesRt34;
	/** a change of rd.Steppes34: true when there is none to make; else the chunks dropped and made again once no job is in flight (no regrid asked
	 *  meanwhile: TickWildLod16) */
	bool TryFlipSteppes34();
	bool bSteppesFlipWaits34 = false;
	void StampSteppes34(struct FRDWChunkData& D);
	void TickSteppes34(float Dt, const FVector2D& Her);
	void ReleaseSteppes34();
	/** tests: the pools and lakes near a point (m), nearest first: "<pool or lake>|<x>|<y>|<radius>|<face z cm>|<depth m>|<reach>|<a stand on its
	 *  open side x>|<y>|<fall 0/1>|<fall x>|<y>|<yaw>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List34") TArray<FString> GetPools34(float Xm, float Ym, float RadiusM) const;
	/** tests: RDPool34At and RDPool34Near (600 m): "<in 0/1>|<face z cm>|<near 0/1>|<middle x>|<y>|<shore x>|<y>|<face z cm>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List34") FString GetPool34At(float Xm, float Ym) const;
	/** tests: how much of a wood stands there, 0 to 1 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List34") float GetWood34(float Xm, float Ym) const;
	/** tests: "<switch>|<chunks made with it 0/1>|<density>|<appended entries>|<meshes in the steppes' table>|<mists>|<shafts>|<falls>|<wood
	 *  here>|<cells asked>|<ms a cell>|<rock's mesh>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List34") FString GetSteppes34Info() const;
	/** tests: the steppes' plants laid within RadiusM of a point (m), a line a mesh: "<mesh>|<kind>|<appended 0/1>|<n>|<in water over 20 cm
	 *  deep>|<on a road>|<lowest over its ground cm>|<highest>|<may stand in water 0/1>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List34") TArray<FString> GetSteppes34Plants(float Xm, float Ym, float RadiusM) const;

	// ---- the list of 2026-12-14's PR 14 (RDList28l.cpp, 977 blend, rd.Blend28): the grass's colour from the ground. The marked entries
	// (FRDWildFoliage::bBlend28) carry the ground's colour at each instance's root in its custom data (FRDWChunkData::FInst::Root28, filled on
	// the chunk's worker); their materials (977 blend's copies) blend their foot toward it
	/** tests: the marked instances within MaxM of her, MaxN of them checked against the world's vertex colours at their root (computed again
	 *  from the world's functions) and against the drawn ground's own (where its chunk is drawn at every vertex):
	 *  "<switch>|<components>|<instances>|<custom data bytes>|<checked>|<world max err>|<world mean err>|<world over 0.02>|<drawn checked>|
	 *  <drawn max err>|<drawn mean err>|<drawn over 0.02>|<strength min>|<strength max>|<tinted>|<rd.Ground28>" then ";" and the five worst,
	 *  "<x cm>|<y cm>|<stored rgb>|<world rgb>|<drawn rgb or ->|<err>"; "-1" before the wilds */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List28") FString GetWildBlend28(float MaxM, int32 MaxN) const;
	/** tests: "<switch>|<marked entries>|<marked components>|<their instances>|<their custom data bytes>|<RHI buffers MB>|<RHI textures MB>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List28") FString GetWildBlend28Info() const;
	/** tests: the plants of the wild chunks between MinM and MaxM of her (shown components; MaxN at most): "<mesh>|<x cm>|<y cm>|<z cm>|
	 *  <height cm as laid>|<marked 0/1>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List28") TArray<FString> GetWildBlend28Roots(float MinM, float MaxM, int32 MaxN) const;
	// ---- the list of 2026-12-14's PR 15 (RDList28m.cpp, 977 pcg, rd.WildPcg28): PCG at run time. The entries of the layer kinds that have a
	// graph laid by it instead of the C++ scatter (rd.WildPcg28 1; 0 the default: the scatter), a UPCGComponent a kind on each chunk
	/** 977 pcg: the layer kinds the graphs lay ("grass", "flower", ...), and each one's graph (PCG_W28_<kind>), in the same order */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TArray<FString> WildPcgKinds28;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TArray<TObjectPtr<class UPCGGraph>> WildPcgGraphs28;
	/** the jobs (a chunk's kind each: queued, generating or laying) */
	TArray<TSharedPtr<struct FRDWPcgJob28, ESPMode::ThreadSafe>> WildPcgJobs28;
	/** the cover the jobs are stamped with, made again when the rules' table or the graphs change */
	TSharedPtr<const struct FRDWPcgCover28, ESPMode::ThreadSafe> WildPcgCover28;
	/** a chunk job's rd.WildPcg28 and cover, read once as it is asked (StampWildJob28) */
	void StampWildPcg28(struct FRDWChunkData& D);
	/** a made chunk's covered kinds queued for their graphs (StepWildBuild's last step); its field moved to the jobs */
	void StartWildPcg28(ARDWildChunk* C, const TSharedPtr<struct FRDWChunkData, ESPMode::ThreadSafe>& D);
	/** each frame from TickWild: the jobs started (up to rd.WildPcg28Max at once), watched (rd.WildPcg28Timeout), their fallbacks laid;
	 *  the command line's -RDWildPcg28=<n> and the package's -RDWildPcg28Gate */
	void TickWildPcg28(float Dt);
	/** a job's plants laid into its chunk for up to BudgetMs (the spawner's and the fallback's one way); true once all are laid */
	bool LayWildPcg28(struct FRDWPcgJob28& J, double BudgetMs);
	void TickWildPcg28Gate();
	void EndPlayPcg28();          // (the graphs' jobs let go as play ends: RDList28m.cpp)
	/** tests: "<switch>|<queued>|<generating>|<laying>|<done>|<dropped>|<fallbacks>|<cached>|<points>|<laid>|<candidates>|<chunk ms worst>|
	 *  <chunk ms mean>|<points ms worst>|<points ms mean>|<slice ms worst>|<laying a frame ms worst>|<skipped by the scatter>|<jobs>|<slices>|
	 *  <pcg.Cache.Runtime.Enabled>|<laying a chunk ms worst>|<last fallback>" (the chunk's ms: from its graph's start to its last plant laid; bReset clears the counts) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List28") FString GetWildPcg28Stats(bool bReset = false);
	/** tests: the covered kinds' plants within Rm of (Xm, Ym) as laid (either way): "area|<ha>|<ground min m>|<ground max m>", then
	 *  "mesh|<mesh>|<kind>|<n>|<per ha>|<slope 0-8>|<8-16>|<16-24>|<24+>|<height quarter 1>|<2>|<3>|<4>|<least m>|<nearest mean m>|<scale mean>"
	 *  (the shares of its plants; the height quarters of the ground's range there) and "others|<n>" (every other plant) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List28") TArray<FString> GetWildPcg28Counts(float Xm, float Ym, float Rm) const;
	/** tests: "<switch>|<kinds>|<graphs set>|<entries covered>|<entries left to the scatter by a neighbourhood rule or debris>|<max at once>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List28") FString GetWildPcg28Info();

	// ---- the list of 2026-12-14's PR 9 (RDList28g.cpp, rd.Farms28): the farms (crops by layout, the fields' edges, the farmyard groups,
	// troughs and manure piles, broken fences and leaning posts)
	/** 977 farms: each crop's layout, "<crop name>|<before|rows|broadcast|patches>|<density>" */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TArray<FString> WildFarmCrops28;
	/** 977 farms: the numbers, "<key>=<value>" (the rows' noise, the broadcast's jitter, the patches, the thinning, the edges' band, the
	 *  fences' shares, the groups' counts) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TArray<FString> WildFarmParams28;
	/** 977 farms: the edges' plants, "<mesh path>|<weight>|<role>": entries of the farms biome with Density 0 (the scatter passes them by) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TArray<FString> WildFarmEdge28;
	/** 977 farmyard: the meshes the groups take (hard references, so a cooked game has them); the designs index them */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TArray<TObjectPtr<UStaticMesh>> WildFarmMeshes28;
	/** 977 farmyard: the groups' designs (SourceArt/wilderness/farmyard28.json), "<name>|<use: yard, gate, trough, manure>|<radius m>|
	 *  <mesh>,<x m>,<y m>,<yaw>,<pitch>,<roll>,<scale>,<collide>;..." in the group's own frame (+X along it) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") TArray<FString> WildFarmyard28;
	TSharedPtr<const struct FRDWFarms28, ESPMode::ThreadSafe> WildFarms28Snap;
	TSharedPtr<struct FRDFarmyard28Set> WildFarmyard28Set;
	int32 WildFarms28Version = 0;
	/** a chunk job's farms switch and table, read once as it is asked (from StampWildJob28) */
	void StampWildFarms28(struct FRDWChunkData& D);
	/** MPC_RD_Farms28's Broad0..3 (the ground's furrows left out under a broadcast crop) from the crops' layouts and rd.Farms28, when either changed */
	void ApplyWildFarmsMpc28();
	/** (PR #270's review) a flip of rd.Farms28 seen (called with the sky): the chunks standing made again; -1 none seen yet */
	void ApplyWildFarmsSwitch28();
	int32 WildFarmsSeen28 = -1;
	int32 WildFarmsMpcKey28 = -1;
	/** the farms' tables made again from the properties above (a test that changed them; 977 writes them in the level); the crops' layouts */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List28") int32 RefreshWildFarms28();
	/** a farmstead's layout in its own frame (m), gathered as its parts are laid, for its troughs, manure and groups: its pens and gardens
	 *  (u, v, half u, half v; a round one's half v < 0) and their gates' sides (0-3 a pen's, -1 a round pen's (facing the middle), -2 - side
	 *  a garden's), its buildings (u, v, half x, half y), their yaws and kinds, its doors, its yard things (u, v, radius) */
	struct FRDFarmLayout28
	{
		TArray<FVector4> Pens; TArray<int32> PenGate;
		TArray<FVector4> Blds; TArray<float> BldYaw; TArray<FName> BldKind;
		TArray<FVector2D> Doors;
		TArray<FVector> Things;
	};
	/** a piece PR 9 laid (or left out: a fence's missing section), for the tests: its farm, use (yard, gate, trough, manure, fence), design,
	 *  its instance, its fence state (0 whole, 1 leaning, 2 fallen, 3 missing), where it was asked (cm) and the ground's rules there */
	struct FRDFarmPiece28
	{
		int32 Farm = 0; FName Use; FName Design;
		TWeakObjectPtr<class UInstancedStaticMeshComponent> Comp; int32 Index = -1;
		uint8 State = 0; FVector At = FVector::ZeroVector; float RadiusM = 0.f;
		float TrailM = -1.f, Field = 0.f, Road = 0.f, DoorM = -1.f;
	};
	TArray<FRDFarmPiece28> WildFarmPieces28;
	int32 WildFarms28Groups[4] = { 0, 0, 0, 0 };          // (laid: yard, gate, trough, manure)
	int32 WildFarms28Refused = 0;
	TMap<FName, int32> WildFarms28Why;          // (each try refused, by its reason)
	/** rd.Farms28 on the game thread */
	bool WildFarms28On() const;
	/** a fence's piece (its farm, the farm's fence count, the piece along it): 0 whole, 1 leaning (OutDeg its lean), 2 fallen, 3 missing */
	int32 WildFence28(int32 FarmId, int32 Fence, int32 Piece, bool bGarden, float& OutDeg) const;
	/** the farmstead's troughs, manure piles and groups (after its parts, before its family) */
	void LayWildFarm28(ARDWildChunk* C, const FRDWildPlace& P, FRDWildFarmRec& Rec, const FRDFarmLayout28& L);
	/** tests: "<switch>|<crops with a layout>|<edge plants resolved>|<designs yard>|<gate>|<trough>|<manure>|<meshes>|<pieces recorded>|
	 *  <groups yard>|<gate>|<trough>|<manure>|<refused>|<fences whole>|<leaning>|<fallen>|<missing>|<table version>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List28") FString GetWildFarms28Info() const;
	/** tests: every piece recorded within Rm of (Xm, Ym), measured now on its instance: "<farm>|<use>|<design>|<mesh>|<state>|<x cm>|<y cm>|
	 *  <bottom z cm>|<ground min cm>|<ground max cm>|<tilt deg>|<radius m>|<trail m>|<field>|<road>|<door m>|<shown 0/1>" (a missing
	 *  fence's: its mesh "-", its place, the ground there) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List28") TArray<FString> GetWildFarms28Pieces(float Xm, float Ym, float Rm) const;
	/** tests: the field at a point as PR 9 reads it: "<crop name or ->|<layout 0-3>|<row m>|<step m>|<field angle rad>|<field cell x>|
	 *  <field cell y>|<field without furrows>|<farm kind>|<edge band 0/1>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List28") FString GetWildFarmCrop28(float Xm, float Ym) const;
	// ---- the list of 2026-12-17, PR 3 (RDList29b.cpp): the floating plants, the logs solid, the croft's pieces held up
	/** a chunk's plants seated on its ground as it is drawn (every DrawEvery16-th vertex), or back on the 2 m ground they were laid on
	 *  (rd.Float29Seat 0, or the chunk drawn at every vertex); after its making and after each swap of its drawn ground: queued and seated
	 *  over frames (TickWildSeat29, rd.Float29SeatMs), or at once (bNow, or rd.Float29SeatMs 0) */
	void SeatWildPlants29(ARDWildChunk* C, bool bNow = false);
	/** a chunk's plant components seated within a budget (ms over T0; under 0 none): true when all are on its step now */
	bool StepWildSeat29(ARDWildChunk* C, double T0, double BudgetMs);
	/** the queued chunks seated, rd.Float29SeatMs of a frame at most */
	void TickWildSeat29();
	TArray<TWeakObjectPtr<ARDWildChunk>> WildSeatQueue29;
	double WildSeat29MsMax = 0.0;
	/** the logs and big branches of a chunk's plants solid to pawns while it is near and rd.Logs29 is 1 (their own shape, or hidden boxes) */
	void WildLogs29(ARDWildChunk* C, bool bNear);
	/** a near chunk's log boxes made again where its plants stand now (after a clear takes plants out, or the seat moves them) */
	void WildLogsRefresh29(ARDWildChunk* C);
	/** rd.Float29, rd.Float29Wpo, rd.Float29Seat or rd.Logs29 changed: every loaded chunk as they now say */
	void ApplyLive29();
	int32 WildSeat29Chunks = 0, WildSeat29Moved = 0;
	/** tests: "<float29>|<wpo>|<seat>|<logs>|<croft>|<masters>|<master components>|<of them with an offset>|<chunks seated coarse>|
	 *  <seats since play>|<plants moved>|<log components solid>|<boxed>|<boxes>|<places' pieces solid>|<chunks waiting for their seat>|
	 *  <longest frame's seating ms>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FString GetWildFloat29Info() const;
	/** tests: the plants of the kinds asked (comma-separated; "master": rd.Float29Masters' components) within Rm of her against the drawn
	 *  ground: "sum|..." then "pl|<mesh>|<kind>|<base>|<x>|<y>|<z>|<bottom>|<top>|<drawn z>|<2 m z>|<gap cm>|<step>|<offset 0/1>|<master 0/1>|<m>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") TArray<FString> GetWildPlants29(const FString& Kinds, float Rm, int32 MaxLines) const;
	/** tests: the logs and branches within Rm of her: "<fol|poi>|<mesh>|<kind>|<x>|<y>|<bottom>|<top>|<length>|<width>|<yaw>|<big>|<solid>|<how>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") TArray<FString> GetWildLogs29(float Rm) const;
	/** tests: the loaded farms whose name holds NamePart, their buildings and every seen piece with what holds it up ("farm|", "bld|", "piece|") */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") TArray<FString> GetWildCroft29(const FString& NamePart) const;
	/** tests: a loaded farm laid again where it stands (the switches as they are now) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") bool RebuildWildFarm29(int32 Id);
	// ---- the list of 2026-12-17's PR 2 (RDList29a.cpp, 978 awning, rd.Awning29): the square's wall pieces with posts stand on them
	/** 978 awning: each wall piece's measure, "<piece>|<posted 0/1>|<foot z cm>|<share>|<x>,<y>;<x>,<y>..." (its posts' feet in the piece's
	 *  frame after its Adjust); a piece with none here is measured in play where the engine keeps its vertices, else hung as before */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TArray<FString> Awnings29;
	/** tests: every piece of the town's square and its frontages laid by list 24's and list 26's clutter, the events' spectacle and booths,
	 *  the places of work and the stands, measured where it is drawn: "<name>|<gap cm>|<x>|<y>|<lowest z>|<support>|<layer>|<posted 0/1>|
	 *  <ground z under it>|<walked ground z>" (support: ground, thing, piece, hung, wall, line or none) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") TArray<FString> GetSquareFloat29() const;
	/** tests: each wall piece's measure as play reads it: "<piece>|<posted 0/1>|<from: data, mesh or none>|<share>|<feet>|<foot z>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") TArray<FString> GetAwning29Info() const;
	double WildLod1M16 = 250.0, WildLod2M16 = 500.0;
	int32 WildRegridMax16 = 4, WildRegridInFlight16 = 0, WildRegrids16 = 0;
	double WildRegridMsMax16 = 0.0;
	TArray<TSharedPtr<struct FRDWChunkData, ESPMode::ThreadSafe>> WildRegridDone16;
	void WildAutosave(const FString& Why);
	// ---- the game saved to disk (RDSave.cpp)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|Wild") bool bAutosave = true;
	float LastSaveTime = -1000.f;
	double LastSaveRealTime = 0.0;
	mutable TMap<FString, TPair<double, FString>> SaveInfoCache;
	int32 LastSaveReveal = -1, SavesWritten = 0, LoadsArrived = 0;
	FString LastSaveSlot, LastSaveWhy;
	/** the game written to a slot ("autosave", "save", a named one "save_<name>"), the name she gave it */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") bool SaveGameNow(const FString& Slot, const FString& Why, const FString& Name = TEXT(""));
	/** the list of 2026-11-04 ("there is no way to name your own save"): the Escape menu's Save page, the name typed there; the
	 *  saves on disk, newest first ("<slot>|<name>|<date>|<place>|<hero>") */
	FString SaveNameText;
	/** Backspace held on the Save page: when it takes the next letter (real time; 0 when not held) */
	double SaveBackAt = 0.0;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") void SetSaveNameText(const FString& Text) { SaveNameText = Text.Left(40); }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild") FString GetSaveNameText() const { return SaveNameText; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Wild") TArray<FString> GetSaveSlots() const;
	/** a name's slot ("save_" and its letters and digits) */
	static FString SlotForName(const FString& Name);
	void TickSaveNameKeys(APlayerController* PC);
	mutable TArray<FString> SaveSlotsCache;
	mutable double SaveSlotsAt = -10.0;
	/** the game read from a slot and its level opened */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") bool LoadGameFrom(const FString& Slot);
	/** "<date>|<level>|<place>|<hero>|<why>" or "" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") FString GetSaveInfo(const FString& Slot) const;
	/** "<saves written>|<last slot>|<last why>|<loads arrived>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Wild") FString GetSaveState() const { return FString::Printf(TEXT("%d|%s|%s|%d"), SavesWritten, *LastSaveSlot, *LastSaveWhy, LoadsArrived); }
	void TickWildLoad();
	/** where she comes back to life in the wilderness: the square of the nearest town she has found (loaded now) */
	FVector WildRespawnAt();
	/** the packaged game out in the wilds (RDWildSelfTest.cpp, -RDWildTest=<file>): the town, out of the gate, a journey, a save
	 *  loaded, a long walk with its memory; each stage written to the file */
	struct FRDWildTest
	{
		bool bRead = false, bOn = false, bLoadPending = false, bFailed = false, bJourney = false, bWasDead = false;
		FString File;
		int32 Stage = 0, Sub = 0, Turns = 0, Deaths = 0;
		float WalkMinutes = 20.f, T0 = 0.f, LastMoveAt = 0.f, MemAt = 0.f;
		FVector SavedAt = FVector::ZeroVector, LastAt = FVector::ZeroVector, WalkFrom = FVector::ZeroVector, Heading = FVector(1, 0, 0);
		double Mem0 = 0.0, MemMax = 0.0, FramesAt = 0.0;
		int32 Frames = 0, Stuck = 0, Puts = 0, Pushes = 0;
		double PathCm = 0.0, Commit0 = 0.0, CommitMax = 0.0;
		/** the HUD's last lines and her hit points as they fell (a death's cause, written with it: the package of 2026-11-16 died once
		 *  and nothing said why) */
		TArray<FString> Said; float LastHp = -1.f; FString Hurts;
		/** the walk is a memory walk, not a fight (the package of 2026-11-16: the roaming ambushers killed her twice and the respawn
		 *  built a town into the walk's memory): from her put 3 km out to its end the monsters do not notice her (the generator's
		 *  AggroDistance and LoseDistance 0, as 888's quiet; put back after; lightning, the cold and the heat strike her not while AggroWas holds a value), and a
		 *  death ends the walk as a failure with its cause */
		float AggroWas = -1.f, LoseWas = 0.f, LastMsgAt = -1000.f, HurtTotal = 0.f; double DamageSeen = -1.0;
		float NextCheckAt = 0.f, SubAt = 0.f;
		FVector LeverAt = FVector::ZeroVector, LeverPos = FVector::ZeroVector;
		FString GateWhat, GateOther;
		bool bCollected = false;
		FVector Gate = FVector::ZeroVector, GateOut = FVector(1, 0, 0);
	} WildTest;
	void TickWildSelfTest(APawn* P);
	void WildSelfTestLine(const FString& Line);

public:
	// ---- the list of 2026-12-05 (docs/improvements24.txt), PR 1 (RDList24a.cpp): the dungeon's fixes
	/** 962 fade: each master material a faded body uses -> its faded copy (masked, a scalar "Fade": 1 shown, 0 gone) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List24") TMap<TObjectPtr<UMaterialInterface>, TObjectPtr<UMaterialInterface>> FadeMasters24;
	/** 962 doors: the Doorway's opening as measured, (across cm, the arch's underside cm) in the piece's frame (tests) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List24") TArray<FVector2D> DoorArch24;
	/** 962 fade (editor): a masked material's "can be assumed opaque" cleared (a copy of a master saved with its mask unconnected keeps it,
	 *  and the engine then draws it opaque, its new mask unread: the prisoners' skin in g24's run); whether it was set */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List24") static bool MaskedNotOpaque24(UMaterial* M);
	/** the hall's pad: a slain boss's teleporter is its destination BossPad24 + the boss's tier */
	static constexpr int32 BossPad24 = 100;
	/** a tier's boss (no usurper, no final boss) is laid for Tier */
	bool HasTierBoss24(int32 Tier) const;
	/** that boss is slain */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") bool IsTierBossSlain24(int32 Tier) const;
	/** any throne room's usurper laid (the map's key line) */
	bool HasUsurper24() const;
	/** the hall's pad to a slain boss's teleporter: her beside it in his room */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List24") bool TeleportToBossPort24(int32 Tier);
	/** the dungeon's pads' lights set again by rd.PadShadow24 (tests) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List24") int32 RefreshPadLights24();
	/** the radius of a room round a point: its farthest tile's corner (cm) */
	float RoomRadius24(const class ARDSection* S, int32 Room, const FVector& At) const;
	/** tests: "pad|<tier>|<shadows>|<radius>|<draw distance>|<x>|<y>|<z>", "bossport|..." */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") TArray<FString> GetPadLights24() const;
	/** tests: the pixels an actor covers in a depth picture of it alone from From toward LookAt (Size x Size; -1 none) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List24") int32 CaptureActorPixels24(AActor* Who, FVector From, FVector LookAt, int32 Size);
	/** tests: PlaceBoss called again (the paths that reach it: the share, a restore, the debug open) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List24") bool DebugPlaceBoss24(int32 Tier) { return PlaceBoss(Tier); }
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List24") void DebugRestoreBoss24(int32 Tier) { RestoredBossTiers.AddUnique(Tier); }
	/** tests: the tier bosses laid, "<tier>|<throne 0/1>|<section x>|<y>|<room>|<alive>|<title>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") TArray<FString> GetBosses24() const;

	// ---- the list of 2026-12-05, PR 6 (RDCrowd24.cpp, RDList24f.cpp): the squares' crowd
	/** 963 squares24 crowd: the crowd's looks (FRDCrowdLook24) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List24") TArray<FRDCrowdLook24> CrowdLooks24;
	/** the crowd by day at the Gameplay page's Crowd Low / Medium / High */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List24") FIntVector CrowdCounts24 = FIntVector(40, 60, 80);
	/** the square's crowd standing now (one a town's section; made when the section is built, gone with it) */
	UPROPERTY(Transient) TObjectPtr<class ARDCrowd24> Crowd24;
	/** tests: the crowd's hour (-1: the town's own) */
	float CrowdHourForce24 = -1.f;
	/** made, kept and taken away with the town's section (every frame of a town) */
	void TickCrowd24(float Dt);
	/** the Crowd line: 0 Low, 1 Medium, 2 High (GameUserSettings.ini [RandomDungeon.Options] Crowd, -RDCrowd=) */
	static int32 CrowdChoice24();
	static void SetCrowdChoice24(int32 Mode, bool bKeep);
	static FString CrowdName24(int32 Mode);
	/** how many the crowd wants at an hour (0 at night) */
	int32 CrowdWant24(float Hour) const;
	float CrowdHour24() const { return CrowdHourForce24 >= 0.f ? CrowdHourForce24 : TownHour; }
	// ---- the square's people counted, capped and set (the user's of 2026-12-12: RDSquareNpcs.cpp; rd.SquareCount, rd.SquareNPCs, rd.SquareCap)
	/** everyone in the square of the city she is in: "<city>|<total>|<crowd>|<shoppers>|<passers>|<children>|<wanderers>|<figures>|<keepers>|
	 *  <workers>|<townsfolk>|<guards>|<cap>|<setting, -1 none>|<crowd wanted>" ("-|..." with no square) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Square") FString GetSquareNpcs() const;
	/** rd.SquareNPCs: this city's square's people by day (n < 0: the Crowd line's again), kept in the game instance's counters.
	 *  "ok|<what to say>" or "no|<what to say>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Square") FString SetSquareNpcs(int32 N);
	/** a city's setting (-1: none) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Square") int32 GetSquareSetting(const FString& City) const;
	/** rd.SquareCap (130) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Square") int32 SquareCap() const;
	/** the city key of the square she is in ("Brokenspire" at home, else the town's name) */
	FString SquareCity() const;
	/** the crowd's want once the city's setting and the cap are applied (the crowd's pass, five times a second); it also moves
	 *  SquareOthersShare and keeps the last reading */
	int32 SquareCrowdWant(int32 Base, float Hour) const;
	/** the share of their own number the square's shoppers and the town's wanderers keep (1: all): lowered while the square is over its
	 *  setting or cap with the crowd already gone, raised again once there is room */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Square") float GetSquareOthersShare() const { return SquareOthersShare; }
	mutable float SquareOthersShare = 1.f;
	/** the square's total at the last pass (and every add since), and the cap: over it the crowd lets the excess go at once, and no
	 *  shopper, passer or child is made while it is full */
	mutable int32 SquareTotalLast = 0;
	bool SquareOverCap() const { const int32 C = SquareCap(); return C > 0 && SquareTotalLast > C; }
	bool SquareAtCap() const { const int32 C = SquareCap(); return C > 0 && SquareTotalLast >= C; }
	/** tests: a line a member, "<i>|<look>|<state>|<band>|<dist cm>|<shadow>|<hidden>|<instanced>|<x>|<y>|<z>|<fade>|<ticking>|<tick interval>|<forced lod>|<on screen>|<capsule>|<pose>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") TArray<FString> GetCrowdLines24() const;
	/** tests: the members standing (fading ones too) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") int32 GetCrowdCount24() const;
	/** tests: "<on>|<city>|<looks>|<want>|<count>|<fading in>|<fading out>|<band 0..4 counts>|<shadows>|<instances>|<capsules>|<pass ms>|<lines made>|<lines refused>|<hour>|<setting>|<slots faded since made>|<band ms>|<dormant>|<slots in faded copies now>|<of steady members>|<why no crowd, or made>|<frames stepped>|<passes>|<members not placed>|<filled once>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") FString GetCrowdState24() const;
	/** tests: the crowd's hour (-1 the town's) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List24") void ForceCrowdHour24(float Hour) { CrowdHourForce24 = Hour; }
	/** tests: the Crowd line set (0..2; bKeep writes it to GameUserSettings.ini) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List24") void SetCrowdSetting24(int32 Mode, bool bKeep) { SetCrowdChoice24(Mode, bKeep); }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") int32 GetCrowdSetting24() const { return CrowdChoice24(); }
	/** tests: the crowd taken away and made again at once (at the hour's number, faded in over a few seconds) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List24") void RebuildCrowd24();
	/** tests: why a point of the square is no crowd ground within R cm ("" it is) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") FString CrowdPointWhy24(FVector At, float R) const;
	/** tests: the crowd's waypoints, "<kind>|<x>|<y>|<z>" (stall, well, mouth, free) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") TArray<FString> GetCrowdPoints24() const;
	/** tests: this frame's times, "<game thread ms>|<render thread ms>|<rhi ms>|<gpu ms>|<frame ms>" (stat unit's numbers) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") FString GetFrameTimes24() const;

	// ---- the list of 2026-12-07, PR 2 (RDList25b.h, RDList25b.cpp): the NPC bodies' animation and mesh settings (rd.AnimBudget25, rd.URO25,
	// rd.FixedBounds25, rd.NpcShadow25, rd.Contact25)
	/** 970 bounds: the NPC bodies' boxes over their clips (a body with none keeps the engine's bounds) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List25") TArray<FRDNpcBounds25> NpcBounds25;
	/** every NPC body's rules set from the switches and the camera (four times a second; the probe every frame), from the town's tick */
	void Tick25b(float Dt);
	/** tests: "<rd.AnimBudget25>|<a.Budget.Enabled>|<a.Budget.BudgetMs>|<view distance quality>|<rd.URO25>|<rd.URODist25>|<rd.FixedBounds25>|
	 *  <rd.NpcShadow25>|<rd.Contact25>|<the sun's contact length>|<a.ParallelAnimUpdate>|<a.ParallelAnimEvaluation>|<a.ForceParallelAnimUpdate>|
	 *  <the engine allows threaded update>|<bodies listed>|<boxes in the table>|<passes>|<probe on>|<probe frames>|<rd.AnimNear25 m>|<rd.AnimFar25 m>|<boxes grown in play>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List25") FString GetAnimState25() const;
	/** tests: a line an NPC body of this world, "<kind 0 crowd 1 folk 2 fig>|<owner>|<worker 0/1>|<dist to the camera cm>|<budgeted class>|
	 *  <driven by the budget>|<budget tick rate>|<interpolating>|<URO on>|<URO update rate>|<URO evaluation rate>|<URO thresholds, comma>|<tick on>|
	 *  <tick interval>|<rendered within 0.5 s>|<casts shadow>|<casts contact shadow>|<fixed box on>|<box x>|<y>|<z>|<bounds radius>|<clip>|
	 *  <significance pushed>|<never skipped>|<parts>|<parts on its box>|<probe frames drawn>|<probe updates drawn>|<visibility tick option>|<hidden>|<component>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List25") TArray<FString> GetAnimLines25() const;
	/** tests: the probe (each body's clip time read every frame: the frames it was drawn and those its clip moved on) cleared and started, or stopped */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List25") void ArmAnimProbe25(bool bOn);
	/** tests: every rule set again now (after a switch: the crowd's bands applied again) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List25") void ApplyAnim25();

	// ---- the list of 2026-12-07, PR 3 (RDList25c.h, RDList25c.cpp): the significance manager, ticks and pooling (rd.Sig25, rd.SigTick25,
	// rd.SigMonster25, rd.SigFolk25, rd.Pool25)
	/** the entries listed every second, the manager's scores four times a second, the stepped kinds' gate and the heartbeats every frame
	 *  (towns and dungeons) */
	void Tick25c(float Dt);
	/** the time a stepped actor (the crowd, the square's life) is stepped with now: Dt at full rate, the time gathered at its interval, 0
	 *  in the frames between */
	float SigStepDt25(AActor* A, float Dt);
	/** a townsperson going: its prop given back to the pool and its idle pooled things moved to the pool's actor */
	void PoolFolk25(class ARDTownsfolk* T);
	/** the significance manager's entries (they hold the manager's references; each one's target is weak) */
	UPROPERTY(Transient) TArray<TObjectPtr<class URDSig25>> Sig25;
	/** a manager of our own where the plugin made none for this world (the ini's class missing) */
	UPROPERTY(Transient) TObjectPtr<UObject> SigOwn25;
	/** the pool's actor (kept across towns: the world's) */
	UPROPERTY(Transient) TObjectPtr<class ARDNpcPool25> Pool25;
	TMap<FObjectKey, class URDSig25*> SigByTarget25;
	float SigClock25 = 0.f, SigScanClock25 = 0.f;
	int32 SigPasses25 = 0, SigWas25 = -1;
	bool bSigProbe25 = false; int32 SigProbeFrames25 = 0;
	/** tests: the walk followed: its walker, path length, speed, game time begun and arrived (-1 not yet), the interval and steps it walked with */
	TWeakObjectPtr<class ARDTownsfolk> SigWalker25; float SigWalkLen25 = 0.f, SigWalkSpeed25 = 0.f, SigWalkMaxInterval25 = 0.f;
	FVector SigWalkEnd25 = FVector::ZeroVector;
	double SigWalkAt25 = -1.0, SigWalkDone25 = -1.0; int32 SigWalkTicks0_25 = 0, SigWalkBeats0_25 = 0, SigWalkSub0_25 = 0;
	/** tests: "<rd.Sig25>|<rd.SigTick25>|<rd.SigMonster25>|<rd.SigFolk25>|<rd.Pool25>|<the plugin's manager 1, ours 0, none -1>|<entries>|
	 *  <passes>|<folk>|<crowd>|<square>|<square life>|<horse>|<monster>|<car>|<full>|<interval>|<off>|<rd.SigNear25 m>|<rd.SigFar25 m>|
	 *  <rd.SigOff25 m>|<rd.SigBeat25 s>|<probe on>|<probe frames>|<the manager's objects>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List25") FString GetSigState25() const;
	/** tests: a line an entry, "<kind>|<name>|<dist cm>|<drawn>|<hidden>|<mode -1 none 0 full 1 interval 2 off>|<interval s>|<actor tick on>|
	 *  <actor tick interval>|<movement tick on (monsters, -1)>|<movement interval>|<body tick on>|<body interval>|<its own ticks in the probe
	 *  (-1 uncounted)>|<probe frames>|<heartbeats>|<steps (stepped kinds)>|<the manager's score>|<x>|<y>|<z>|<substeps (folk)>|<body budgeted>|<the engine's interval ticks in the probe>|<mode changes in the probe>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List25") TArray<FString> GetSigLines25() const;
	/** tests: the probe (each entry's own ticks and the frames counted) cleared and started, or stopped */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List25") void ArmSigProbe25(bool bOn);
	/** tests: the entries listed, scored and applied now */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List25") void ApplySig25();
	/** tests: a townsperson at rest sent on a walk to To over the town's tiles (its trips held for 60 s after), followed until it arrives;
	 *  the path's length (cm), -1 none */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List25") float SigWalk25(class ARDTownsfolk* T, FVector To);
	/** tests: "<walking>|<path cm>|<speed cm/s>|<begun game s>|<arrived game s (-1)>|<now>|<dist to the camera cm>|<the largest interval it
	 *  walked at>|<engine ticks>|<heartbeats>|<substeps>|<x>|<y>|<from the way's end cm>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List25") FString GetSigWalk25() const;
	/** tests: a townsperson for the walk: at rest, of no special kind (no worker, pedestrian, militia, guard), not in bed, its distance to
	 *  the camera between MinM and MaxM (and behind the camera when bBehind), none of Skip (TownPeople indices); -1 none */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List25") int32 SigPickWalker25(float MinM, float MaxM, bool bBehind, const TArray<int32>& Skip) const;
	/** tests: "<rd.Pool25>|<made: body,part,static,skel,text>|<reused ...>|<given ...>|<moved ...>|<dropped ...>|<idle ...>|<same mesh>|<cap bodies>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List25") FString GetPoolState25() const;
	/** tests: a line a crowd member, "<id>|<body's uses (0 made for it)>|<steady (not fading)>|<slots not its look's>|<slots in a faded copy>|
	 *  <parts>|<parts off its body's pose>|<clip it plays is its own>|<driven by the budget 0/1>|<pooled flag>|<visible>|<fixed box on>|<kind>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List25") TArray<FString> GetPoolLines25() const;
	/** a crowd ring's record (the doomsayer's is tag 900, a performer's 1000 on): "ring|<tag>|<calls>|<dormant>|<full>|<none near>|<sent>|
	 *  <passed by: other kind>|<in a ring>|<fading>|<faded>|<watching>|<beyond 30 m>|<let go stale>|<s since the last call>|<x>|<y>|<crowd
	 *  dormant>|<members>", then "member|..." for each sent, "near|..." for the eight nearest, "sig|<mode>|<interval>|<dist>|<steps>" and
	 *  "sigsquare|<mode>|<interval>|<dist>|<ticking>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List25") TArray<FString> GetRingLines25(int32 Tag) const;
	/** tests: the pool's counts cleared */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List25") void ResetPoolCounts25();

	// ---- the list of 2026-12-07, PR 10 (RDList25h.h, RDList25h.cpp): the cities' wanderers on the main streets (rd.Wander25, rd.WanderStep25)
	/** tests: the wanderers' state (ARDCrowd24::WanderState25's line; with no crowd "<rd.Wander25>|0|...|no crowd") */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List25") FString GetWanderState25() const;
	/** tests: the streets ("way|...") and the wanderers ("m|...") (ARDCrowd24::WanderLines25) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List25") TArray<FString> GetWanderLines25() const;
	/** tests: the wanderers' events from the N-th on (ARDCrowd24::WanderLog25) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List25") TArray<FString> GetWanderLog25(int32 From) const;
	/** tests: a street's middle line (world points), or its lane's (Lane >= 0) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List25") TArray<FVector> GetWanderWay25(int32 Way, int32 Lane) const;
	/** tests: why a point is no wanderer's ground within R cm ("" it is; the town's street rule, Heaven's pavement) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List25") FString WanderPointWhy25(FVector At, float R) const;
	/** tests: every wanderer gone at once and the streets made again (the wanderers fill in again, out of her sight) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List25") void RebuildWander25();

	// ---- the list of 2026-12-05, PR 9 (RDList24i.cpp, rd.Work24): work in sight in every city's square
	/** the square's places of work laid and their workers spawned (after the town's life, before the beds' second pass); none with rd.Work24 0 */
	void SpawnWork24();
	/** the workers made by the last SpawnWork24 */
	UPROPERTY(Transient) TArray<TObjectPtr<class ARDTownsfolk>> Work24People;
	/** when a worker with no home leaves the square and comes back (hours) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List24") FVector2D Work24DayHours = FVector2D(6.5f, 19.5f);
	/** tests: "place|<i>|<kind>|<role>|<x>|<y>|<z>|<yaw>|<work>|<pieces, comma>" each place laid, "worker|<i>|<role>|<title>|<def>|<home bld>|
	 *  <homeless>|<away>|<fade>|<x>|<y>|<z>|<mesh clip>|<prop mesh>|<work state>" each worker */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") TArray<FString> GetWork24Lines() const;
	/** tests: the workers */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") TArray<class ARDTownsfolk*> GetWork24People() const;
	/** tests: the places and workers taken away and laid again (with rd.Work24 0: only taken away); the workers made */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List24") int32 RebuildWork24();
	/** tests: why a point is no ground for a place of work within R cm ("" it is) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") FString Work24PointWhy(FVector At, float R, bool bSquare) const;

	// ---- the list of 2026-12-05, PR 10 (RDSquareLife24.h, RDList24j.cpp: rd.Clutter24, rd.Animals24, rd.SquareSound24): clutter, loose animals and sound
	// in every city's square
	/** 963 squares24 clutter: the animals' looks ("Pigeon": a hen's mesh drawn grey-blue) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List24") TMap<FName, TObjectPtr<UMaterialInterface>> SquareLifeMats24;
	/** the clutter's share of the whole by the Crowd line (Low, Medium, High) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List24") FVector ClutterShare24 = FVector(0.5f, 0.75f, 1.f);
	/** the hawkers' calls: seconds between one stand's calls; how near she must be (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List24") FVector2D HawkEvery24 = FVector2D(8.f, 20.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List24") float HawkReach24 = 2500.f;
	/** the crowd's bed: members within this of her (cm), and how many make it full */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List24") FVector2D CrowdBed24 = FVector2D(2000.f, 30.f);
	/** the square's actor (one a town's section; made when the section is built, gone with it) */
	UPROPERTY(Transient) TObjectPtr<class ARDSquareLife24> SquareLife24;
	void TickSquareLife24(float Dt);
	/** a market day (the banners): a hash of the game's day, or rd.MarketDay24 */
	bool IsMarketDay24() const;
	/** the clutter's share now (the Crowd line's) */
	float ClutterShareNow24() const;
	/** tests: the square's actor taken away and made again at once (its clutter, animals and sounds); the pieces laid */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List24") int32 RebuildSquareLife24();
	/** tests: "piece|<i>|<kind>|<piece>|<x>|<y>|<z>|<yaw>|<r>|<place>|<solid>|<top>" each piece, "hism|<piece>|<instances>|<collision>", "line|<x0>|<y0>|<z0>|<x1>|<y1>|<z1>",
	 *  "state|<laid>|<candidates>|<refused>|<share>|<market day>|<components>|<feet>", "refused|<why>|<n>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") TArray<FString> GetClutter24Lines() const;
	/** tests: why a point is no clutter ground within R cm ("" it is; bFlat: the flat things' rule) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") FString Clutter24PointWhy(FVector At, float R, bool bFlat) const;
	/** tests: "<i>|<kind>|<state>|<x>|<y>|<z>|<scatters>|<visits>|<stall>|<clip>|<hidden>|<home x>|<home y>|<post x>|<post y>" each animal */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") TArray<FString> GetAnimals24Lines() const;
	/** tests: "<on>|<bed vol>|<bed target>|<members near>|<hawks>|<hammers>|<bells>|<carts>|<barks>|<laughs>|<argues>|<last hawk>|<x>|<y>|<z>|<hawk stands>|<smithy>|<dormant>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") FString GetSquareLifeSound24() const;
	/** tests: a sound of the square played now: "bell" (three strokes at the well), "hawk" (the stand nearest her), "hammer", "cart", "bark",
	 *  "laugh", "argue"; false when there is no such set or place */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List24") bool ForceSquareLifeSound24(FName What);
	/** tests: the square's hawkers, "<i>|<set>|<x>|<y>|<z>|<front x>|<front y>|<front z>|<worker>" (the front: its buyers' place, 215 cm before the stand) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") TArray<FString> GetSquareLifeHawks24() const;
	/** tests: every sound component playing in this world, "<owner>|<component>|<sound>|<volume multiplier>|<x>|<y>|<z>|<paused>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") TArray<FString> GetPlayingSounds24() const;
	/** tests: every sound component playing in this world paused (bHush) but the square's own and Keep, or those paused so let go again;
	 *  how many */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List24") int32 HushOtherSounds24(bool bHush, UAudioComponent* Keep);
	// ---- the list of 2026-12-07, PR 5 (RDList25j.cpp: rd.Animals25, rd.Animals25Shift): the squares' pigeons, dog and cats made in Blender
	/** 969 pigeons,dogs,cats: the kinds and coats (none of a kind: list 24's stand-in for it) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List25") TArray<FRDSquareAnimal25> SquareAnimals25;
	/** tests: each animal "<i>|<kind>|<state>|<def name or ->|<clip>|<clip's position s>|<scatters>|<foot bone>:<its height over the animal's
	 *  ground less its rest height, cm>,...|<x>|<y>|<z>|<ground z>|<peak rise>|<drawn in the last 0.5 s 0/1>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List25") TArray<FString> GetAnimals25Lines() const;
	// ---- the list of 2026-12-07, PR 6 (RDList25e.cpp: rd.Wagon25): the covered wagon made in Blender, in place of list 24's ox cart
	/** 969 wagon: the wagon, its collar, the driver's clips and looks, its measures and the pack's horse's (no mesh: the ox cart as before) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List25") FRDWagon25 Wagon25;
	/** tests: "wagon|...", "wheel|...", "horse|...", "driver|...", "line|...", "box|..." for each wagon on its way (RDList25e.cpp) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List25") TArray<FString> GetWagon25Lines() const;
	/** tests: a wagon set going now along the main road (false: none can be here, or the wagon is off) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List25") bool ForceWagon25();
	/** tests: every wagon held still where it is (true) or let go */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List25") void HoldWagon25(bool bHold);
	// ---- the list of 2026-12-05, PR 8 (RDList24h.cpp, RDSquare24.h, rd.Events24): things happening in every city's square
	/** the square's performers, crier, director, spectacle, procession and doomsayer (one a town's section; made once it is built) */
	UPROPERTY(Transient) TObjectPtr<class ARDSquare24> Square24;
	/** 963 events: the fire-breather's burst (a pack's fire effect) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List24") TObjectPtr<UNiagaraSystem> EventFire24 = nullptr;
	/** 963 clips24: the fire-breather's burst this far into his Breathe clip (s, from town_work_clips.json), the pillory's neck hole from his
	 *  root as the Stocks clip has it (cm: forward, up), the produce let go this far into Throw (s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List24") float EventBurstAt24 = 1.75f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List24") FVector2D StocksNeck24 = FVector2D(40.f, 130.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List24") float ThrowRelease24 = 0.8f;
	/** 963 events: the lines of the square ("<kind>|<town, empty every town>|<line>": news, headline, preach, heckle, drunk, brawl, thief, pig,
	 *  hen, apples, stocks, hymn) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List24") TArray<FString> EventLines24;
	/** the director's quiet between two events (s), an onlooker's time in a ring (s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List24") FVector2D EventGap24 = FVector2D(40.f, 90.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List24") FVector2D RingSecs24 = FVector2D(30.f, 90.f);
	/** made, kept and taken away with the town's section (every frame of a town) */
	void TickSquare24(float Dt);
	/** the square's lines of one kind (its town's, else every town's) */
	TArray<FString> EventLinesOf24(const FString& Kind) const;
	/** tests: the square's state, a line a thing ("state|...", "act|...", "fig|...", "event|...", "crier|...", "stocks|...", "thing|...",
	 *  "doom|...", "procession|..."; ARDSquare24::Lines) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") TArray<FString> GetSquareLines24() const;
	/** tests: a director's event begun now ("pickpocket", "brawl", "pig", "hen", "apples", "drunk", "stocks"); false: it cannot be here */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List24") bool ForceSquareEvent24(FName Kind);
	/** tests: the crier out now, the procession now (whatever the day) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List24") bool ForceCrier24();
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List24") bool ForceProcession24();
	/** tests: her deeds as the crier would tell them now */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") TArray<FString> GetCrierDeeds24() const;
	/** tests: the square taken away and made again at once */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List24") void RebuildSquare24();
	/** the last named roamer she slew (empty: none) */
	FString LastRoamer24() const;

	// ---- the list of 2026-12-05, PR 7 (RDList24g.cpp; rd.Shoppers24, rd.Passers24, rd.Carts24): shoppers queued at the square's stands and
	// people passing through, members of the square's crowd (ARDCrowd24) of other kinds: lines and timers, no FSM
	/** 963 shop: the draught and led animals (the Tripo horse first: led by a rider and drawing carts; then an ox, the pens' cow) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List24") TArray<FRDTownAnimalDef> ShopAnimals24;
	/** 963 shop: the horse's bit from its head bone (cm: ahead, aside, up; horse_seat.json's), its head bone's name */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List24") FVector ShopHorseBit24 = FVector(48.5f, 6.f, -9.5f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List24") FName ShopHorseHead24 = TEXT("head");
	/** 963 clips_shop: the leading fist from the root (cm: forward, right, up; LeadWalk's lead_fist_root) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List24") FVector ShopLeadFist24 = FVector(34.f, 36.f, 143.f);
	/** 963 shop: the turn that sets Town.Cart's shafts toward its way (deg, measured on its mesh) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List24") float ShopCartYaw24 = 0.f;
	/** 963 shop: the raised calls ("haggle|<town, empty every town>|<line>"; Heaven's "haggle|Heaven|...") */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List24") TArray<FString> ShopLines24;
	/** how long the first in a queue haggles (s); a cart's speed (cm/s); the quiet between carts and between passers (s) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List24") FVector2D ShopHaggleSecs24 = FVector2D(8.f, 20.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List24") float ShopCartSpeed24 = 100.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List24") FVector2D ShopCartGap24 = FVector2D(45.f, 110.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List24") FVector2D ShopPasserGap24 = FVector2D(10.f, 25.f);
	/** tests: "stall|<i>|<trade>|<x>|<y>|<z>|<yaw>|<want>|<queued>|<places>|<keeper x>|<keeper y>|<served>", "member|<id>|<kind>|<shop step>|
	 *  <stall>|<slot>|<state>|<clip>|<x>|<y>|<z>|<yaw>|<fade>|<held>|<held x>|<y>|<z>|<fist x>|<y>|<z>|<bit x>|<y>|<z>|<horse x>|<y>|<band>|
	 *  <hidden>|<clip asset>", "cart|<id>|<x>|<y>|<z>|<yaw>|<speed now>|<half length>|<half width>|<moving>|<why>|<pushed>|<min gap>|<moved>|
	 *  <animal>|<animal x>|<y>", "shop|<city>|<joined>|<left>|<left holding>|<calls>|<shown>|<silent>|<porters>|<riders>|<trolleys>|<carts>|
	 *  <pushed>|<main road>|<cross mouths>|<trade doors>|<missing>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") TArray<FString> GetShopLines24() const;
	/** tests: a cart set going now along the main road; a passer of a kind (2 porter, 3 leader, 4 trolley) now; false: none can be here */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List24") bool ForceShopCart24();
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List24") bool ForceShopPasser24(int32 Kind);
	/** tests: what lets the town's frame through (s24: Brokenspire's crowd was not stepped for 222 s from play's start, its loading cover not timed out
	 *  either: the generator's Tick did not reach them), "<generator ticks>|<paused>|<menu open>|<town panel open>|<opening menu>|<cover up>|<game s>|<real s>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") FString GetTickGates24() const;

	// ---- the list of 2026-12-05, PR 11 (RDList24k.cpp; rd.React24, rd.Barks24): people on the square reacting to her and to each other (the
	// crowd's members and the townsfolk near it): a step off her path, a stagger and a mutter when she runs into them, heads turned to her
	// armed, pairs stopping to talk (their lines overheard), children chasing each other and her
	/** 963 barks: the overheard lines, "<n>|<kind: talk, mutter, child>|<city (empty: every medieval town)>|<voice: male, female, child>|<line>";
	 *  line n is spoken by the sound set "Town.Bark24.<n>" (SourceArt/list24/barks24.json, made by pipeline/blender_numpy/barks24.py) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List24") TArray<FString> BarkLines24;
	/** 963 barks: a body's voice by a part of its mesh's path or its look's name, "<part>|<male, female, child>" (none: a hash of the look) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List24") TArray<FString> BarkGenders24;
	/** tests: "state|...", "member|...", "folk|...", "pair|..." (ARDCrowd24::ReactLines24) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") TArray<FString> GetReactLines24() const;
	/** tests: every line said on the square (ARDCrowd24::BarkLog24) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") TArray<FString> GetBarkLog24() const;
	/** tests: "pair", "kids", "kidchase", "chaseher" now; false: none could be */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List24") bool ForceReact24(FName What);
	/** she holds a weapon drawn (rd.React24Armed 0 / 1 forces it) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") bool IsHerArmed24() const;
	/** tests: the head's turn of a townsperson read off its body's pose (degrees) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") float GetFolkHeadTurn24(class ARDTownsfolk* T) const;

	// ---- the list of 2026-12-07, PR 11 (RDList25i.cpp): the cities' fixes and the dungeon
	/** rd.Heads25: every crowd look and townsfolk def whose body stops at its neck with no head part given its pack's head, at play's start;
	 *  the looks that found none (never drawn in the crowd) and what was changed ("look|..." / "def|...") */
	void FixHeads25();
	TSet<int32> HeadlessLooks25;
	TArray<FString> HeadsFixed25;
	bool IsHeadlessLook25(int32 Look) const { return HeadlessLooks25.Contains(Look); }
	/** tests: each look and def "<look|def>|<index>|<name>|<body cut at its neck>|<a head part>|<left out>", then "fixed|..." */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List25") TArray<FString> GetHeads25() const;
	/** tests: each crowd member and townsperson: its head's drawing ("member|<id>|<look>|<fade>|<fading>|<on>|<shown>|<drawn>|<faded slots>|
	 *  <opaque slots>|<translucent slots>|<parts on its pose>", "folk|<i>|<def>|<actor hidden>|...") */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List25") TArray<FString> GetDrawnHeads25() const;
	/** tests: a crowd member of that look made now (its id, -1 none) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List25") int32 SpawnCrowdLook25(int32 Look);
	/** tests: the square's gutter: "mat|<rd.Gutter25>|<roughness>|<specular>|<hidden>", then each piece "<x>|<y>|<top>|<ground under it>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List25") TArray<FString> GetGutter25() const;
	/** rd.Blink25: the render switches it set (their values before), applied as the switch changes, put back at the end of play */
	void ApplyBlink25(int32 Mode);
	TMap<FString, FString> Blink25Was;
	TArray<FString> Blink25Missing;
	int32 Blink25Applied = -1;
	/** rd.Blink25 9: the town's pieces' material slots given a roughness floor and a softer normal (each slot and what it wore, put back after) */
	void ApplyBlinkMats25(bool bOn);
	struct FBlinkMat25 { TWeakObjectPtr<class UMeshComponent> C; int32 Slot = 0; TWeakObjectPtr<UMaterialInterface> Was; };
	TArray<FBlinkMat25> BlinkMats25;
	TMap<UMaterialInterface*, UMaterialInstanceDynamic*> BlinkMids25;
	TSet<FString> BlinkMatParams25;
	int32 BlinkMatComps25 = 0;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List25") FString GetBlink25() const;
	/** rd.DoorLit25: the town's buildings whose door is open within 10 m of her (lit and shown as hers); true when the set changed */
	bool DoorLitChanged25();
	TSet<int32> DoorLit25;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List25") TArray<int32> GetDoorLit25() const { return DoorLit25.Array(); }
	/** rd.SeeExact25: the line A-B meets the piece's own faces (its collision; a hidden piece's by its copy); a piece of no collision: true */
	bool SeeBlocks25(class UInstancedStaticMeshComponent* C, int32 I, class UInstancedStaticMeshComponent* Proxy, int32 ProxyI, const FVector& A, const FVector& B) const;
	/** the pieces whose box a line crossed and whose faces it did not (left drawn), since play began */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List25") int32 SeeSkipped25 = 0;
	/** tests: each piece hidden now, "<mesh>|<x>|<y>|<z>|<faces meet her head-camera line>|<box does>|<faces meet the head-boom line>|<box does>", then "skipped|<n>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List25") TArray<FString> GetSeeHidden25() const;
	/** rd.RoomNames25: the dungeon's rooms she has been in (set x, set y, the map's rect), kept with the dungeon; a room's name only then */
	TSet<FIntVector> Visited25;
	void NoteVisited25(const FVector& L);
	bool IsRoomNamed25(FIntPoint S, int32 Rect) const;
	/** tests: a room a line "<sx>|<sy>|<rect>|<kind>|<tier>|<discovered>|<visited>|<named>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List25") TArray<FString> GetRoomNames25() const;
	/** rd.KeepPads25: the tiers' pads and the tier bosses' rooms and teleporters into a kept dungeon ("P25|<tier>", "B25|<tier>", "V25|<sx>|<sy>"
	 *  in its EncDead22) and laid again from it; the kept bosses not laid again yet (their sets not built) */
	void Keep25(TMap<FString, FString>& Out) const;
	void RestoreKeep25();
	TArray<int32> KeptBoss25;
	bool KeptBossAt25(int32 Tier, FIntPoint& OutSection, int32& OutRoom) const;
	/** 0 no kept room for the tier's boss, 1 kept and its set built (OutS, OutRoom), 2 kept and its set not built yet */
	int32 KeptBossRoom25(int32 Tier, class ARDSection*& OutS, int32& OutRoom);
	bool KeptBossDead25(int32 Tier) const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List25") TArray<FString> GetKeep25() const;
	void Tick25i(float Dt);
	float Tick25iT = 0.f;
	void EndPlay25i();

	// ---- the list of 2026-12-09, PR 3 (RDList26c.cpp): no torchlight through the thatch
	/** rd.TorchShadow26's value rd.TownLod's lights were gathered with (gathered again when it changes) */
	int32 TownLodTorch26 = -1;
	/** tests: the lights and flames inside building Bld (its rectangle grown by 1 m) shown (Mode 1) or hidden (0) whoever is in it, or as
	 *  the lit rule has them (-1) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List26") void SetThatchLit26(int32 Bld, int32 Mode);
	/** tests: "<bld>|<mode>|<components forced>|<shown>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List26") FString GetThatchLit26() const;
	void ThatchForce26();
	int32 ThatchBld26 = -1, ThatchMode26 = -1;
	TArray<TWeakObjectPtr<USceneComponent>> ThatchComps26;
	TWeakObjectPtr<class ARDSection> ThatchFor26;

	// ---- the list of 2026-12-09, PR 5 (RDClutter26.cpp; docs/improvements26_plan.md): the clutter's foundations
	/** the rule table (975 level from SourceArt/list26/clutter26.json): the kinds both back-ends lay, the settled piles, the decals, the effects */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") TArray<FRDClutterKind26> ClutterKinds26;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") TArray<FRDClutterPile26> ClutterPiles26;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") TArray<FRDClutterDecal26> ClutterDecals26;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") TArray<FRDClutterFx26> ClutterFx26;
	/** a pack's material -> 975 kit's copy with MF_Clutter26 (the per-instance tint, wear and wetness), swapped slot by slot on the clutter's HISMs */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") TMap<TObjectPtr<UMaterialInterface>, TObjectPtr<UMaterialInterface>> ClutterMats26;
	/** 975 ground's copy of the town ground's material with its B channel the mud and wetness: put on the town ground once the clutter paints it */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List26") TObjectPtr<UMaterialInterface> TownGroundMat26 = nullptr;
	UPROPERTY(Transient, BlueprintReadOnly, Category = "RandomDungeon|List26", meta = (AllowPrivateAccess = "true")) TObjectPtr<ARDClutter26> Clutter26;
	UPROPERTY(Transient) TObjectPtr<ARDPileSettle26> PileSettle26;
	void TickClutter26(float Dt);
	/** tests: the kinds named (comma separated; "" the sample kinds) laid by a back-end (-1 rd.ClutterPcg26, 0 C++, 1 PCG), what was there taken
	 *  away first with bClear; the instances laid now (PCG's come later: IsClutter26Busy) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List26") int32 RunClutter26(int32 Backend, const FString& Kinds, bool bClear);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List26") bool IsClutter26Busy() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List26") int32 RebuildClutter26();
	/** tests: "state|...", "zone|...", "inst|...", "hism|...", "decal|...", "fx|...", "run|...", "refused|...", "paint|..." (RDClutter26.cpp's Lines) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List26") TArray<FString> GetClutter26Lines() const;
	/** why a point is no place for clutter within R ("" it is; Flags 1 flat, 2 on a dock, 4 on a wall) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List26") FString Clutter26PointWhy(FVector At, float R, int32 Flags) const;
	/** tests: the walked lanes' cores and the stands' fronts, "lane|<kind>|<ax>|<ay>|<bx>|<by>|<half>" (kind 0 street, 1 path, 2 door, 3 pier, 6 a stand's front) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List26") TArray<FString> GetClutter26Lanes() const;
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List26") int32 Clutter26Paint(FVector At, float Radius, float Strength);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List26") int32 Clutter26Decal(FName Decal, FVector At, FVector Normal, float Size);
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List26") int32 Clutter26Fx(FName Fx, FVector At);
	/** the Chaos piles (975 piles' spec): dropped with physics over her in play, settled, written to OutPath (both relative to the project) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List26") bool StartPiles26(const FString& SpecPath, const FString& OutPath);
	/** "piles|<idle|settling|written|failed>|<designs>|<pieces written>|<fell off>|<seconds>|<error>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List26") FString GetPiles26State() const;

	// ---- the list of 2026-12-09, PR 7 (RDClutter26Squares.cpp): the clutter round the squares' stands by trade, the layer "vendors"
	/** tests: "vstate|<town>|<on>|<placed>|<stands>|<kinds>|<marks>|<ms>|<crowd>|<ways>|<ways failed>|<ways ms>|<candidates>",
	 *  "vstand|<i>|<trade>|<key>|<x>|<y>|<z>|<yaw>|<placed>|<queue places x,y;...>", "vinst|<stand>|<kind>|<piece>|<x>|<y>|<z>|<yaw>|<r>|<solid>|
	 *  <flat>|<behind|beside>|<sx>|<sy>|<sz>|<0 a piece, 1 a pile's record, 2 a pile's piece>", "vmark|<stand>|<kind>|<what>|<x>|<y>|<z>",
	 *  "vway|<stand>|<x,y,z;...>" (a shopper's way the layer kept clear), "vwhy|<why>|<n>" (its own refusals) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List26") TArray<FString> GetVendors26Lines() const;
	/** round i26a: the thatch's own sparkle. rd.Thatch26 swaps House Forge's MI_Thatch for 974 thatch's MI_Thatch26 on the town's meshes
	 *  (1) or puts it back (0, the default); applied from TickTownLights, again every 2 s while the section's meshes change */
	void ThatchMat26(class ARDSection* S);
	/** the list of 2026-12-28, PR 4 (RDList34f.cpp): the materials a town's pieces are given in place of the packs' that sparkle from afar (stage 987 `foundry`) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List34") TArray<TObjectPtr<UMaterialInterface>> BrickFrom34;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List34") TArray<TObjectPtr<UMaterialInterface>> BrickTo34;
	TWeakObjectPtr<class ARDSection> BrickFor34; int32 BrickMode34 = 0, BrickComps34 = 0; double BrickNext34 = 0.0;
	UPROPERTY(Transient, BlueprintReadOnly, Category = "RandomDungeon|List34") int32 BrickSet34 = 0;
	void TickBrick34(class ARDSection* S);
	/** tests: "<rd.Thatch26>|<both materials found>|<components changed by the last pass>|<slots on MI_Thatch>|<slots on MI_Thatch26>|
	 *  <slots on a dynamic instance of either>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List26") FString GetThatchMat26() const;
	UPROPERTY(Transient) TObjectPtr<class UMaterialInterface> ThatchOld26;
	UPROPERTY(Transient) TObjectPtr<class UMaterialInterface> ThatchNew26;
	TWeakObjectPtr<class ARDSection> ThatchMatFor26;
	int32 ThatchMatMode26 = -1, ThatchMatComps26 = -1;
	double ThatchMatNext26 = 0.0;
	bool bThatchTried26 = false;
	FString ThatchMatState26;

	// ---- the list of 2026-12-11, PR 8 (RDList27h.cpp): people solid, and shoved out of her way; the tower's doors opened by F and by its people
	/** a frame of the shove (rd.Shove27): she walking into a person (a tower person, a townsperson, a crowd member, a wanderer) for
	 *  rd.ShoveDelay27 s moves it to the nearest free spot off her way, eased, staggering or stepping; no spot: she passes through it a while */
	void TickShove27(float Dt);
	/** the tower's people (rd.TowerFolk27): a capsule made with each, a walker's frame (its sweep and its steps round what blocks it, its
	 *  visits through a room's door); false: the walk of before is to run */
	void MakeTowerFolkCap27(FTowerFolk25& F);
	bool TickTowerWalker27(FTowerFolk25& F, float Dt);
	/** the tower's doors (rd.TowerDoors27): open while one of its people goes through or she has opened it (until 3 s after she has gone from
	 *  it); its leaf solid while shut */
	float TowerDoorWant27(int32 Di, const FVector& Her, float Dt);
	void TowerDoorCollide27(FTowerDoor25& D);
	/** F at a tower's door within reach on her floor: opened, or shut when she had opened it; empty when none */
	FString TowerDoorUse27(const FVector& From);
	/** tests: "shove27|<on>|<delay>|<contact who>|<contact id>|<contact s>|<shoves>|<passes>|<moving>|<refused>",
	 *  "last27|<n>|<who 1 tower 2 townsperson 3 crowd>|<id>|<fromx>|<y>|<z>|<tox>|<y>|<z>|<secs>|<herx>|<y>|<pushx>|<y>|<t>|<tried>",
	 *  "pass27|<who>|<id>|<since>|<on>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List27") TArray<FString> GetShove27() const;
	/** tests: "door27|<i>|<her>|<solid>|<walkers>|<opens>|<alpha>|<collision on>", "folk27|<i>|<kind>|<door>|<in room>|<out>|<visits>|<cap>|
	 *  <capx>|<y>|<z>|<shoved>|<held>|<walking>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List27") TArray<FString> GetTower27() const;
	/** tests: a plain townsperson near a point made to stand in the nearest lived-in building's doorway, its door opened; "ok|<person>|<midx>|
	 *  <y>|<z>|<inx>|<iny>|<building>|<door>" or "none|<why>". bFar (Closed Structures, rd.Far30 1): a building emptied to its far inside,
	 *  the person 60 cm within its doorway up there (the far inside's way out) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List27") FString PlaceFolkInDoor27(FVector Near, bool bFar = false);
	/** tests: tower person I held standing at a point of her floor (a walker's walk stopped, its idle played); false: none */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List27") bool HoldTowerFolk27(int32 I, FVector At, float Yaw);
	/** tests: a walker sent through tower door Door (bNear: put first on the open floor two cells before it, from a room too); the walker's index
	 *  or -1, why in GetSendWhy27 */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List27") int32 SendTowerFolkThroughDoor27(int32 Door, bool bNear);
	/** tests: what the last SendTowerFolkThroughDoor27 did, or why it found no walker */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List27") FString GetSendWhy27() const { return SendWhy27; }
	FString SendWhy27;
	struct FShove27 { uint8 Who = 0; int32 Idx = -1, Id = 0; TWeakObjectPtr<AActor> Actor; FVector A = FVector::ZeroVector, B = FVector::ZeroVector, C = FVector::ZeroVector;
		float T0 = 0.f, Secs = 0.5f; bool bDone = false; };
	TArray<FShove27> Shoves27;
	TArray<FString> ShoveLog27;
	uint8 ContactWho27 = 0; int32 ContactId27 = 0; float ContactT27 = 0.f;
	TMap<uint64, float> ShoveCool27;
	int32 ShovesN27 = 0, PassesN27 = 0, RefusedN27 = 0;
	TWeakObjectPtr<AActor> PassActor27; TWeakObjectPtr<UPrimitiveComponent> PassComp27; uint8 PassWho27 = 0; int32 PassId27 = 0; float PassSince27 = -1.f;
	bool bTowerFolkLaid27 = false;
	/** her capsule let go of the person she was passing through */
	void EndPass27();

	// ---- the list of 2026-12-11, PR 9 (RDList27i.cpp): the thatch's light seen from far away
	/** rd.ThatchFar27 over the lights inside the thatched town buildings (the shell's style 2, not burned): 1 they cast their shadows as far as
	 *  they are drawn, 2 they are drawn only within rd.ThatchHeldM27 of the camera unless it is in the building, 0 as before; from
	 *  TickTownLod16 after its near rule (which leaves a light this one casts alone) */
	void ThatchFar27(class ARDSection* S, const FVector& Cam, bool bLodOn);
	struct FThatchLight27 { TWeakObjectPtr<class UPointLightComponent> L; int32 Bld = -1; bool bTorch = false, bShadow0 = false; float Draw0 = 0.f, Fade0 = 0.f; };
	TArray<FThatchLight27> ThatchLights27;
	TWeakObjectPtr<class ARDSection> ThatchFarFor27;
	int32 ThatchFarSeen27 = -1, ThatchFarApplied27 = 0, ThatchFarBlds27 = 0, ThatchFarCasting27 = 0, ThatchFarHeld27 = 0;
	/** tests: "thatchfar27|<rd.ThatchFar27>|<applied>|<thatched buildings with lights>|<their lights>|<torches among them>|<casting now>|<held
	 *  (drawn only near)>", then a line a light "tl27|<bld>|<torch>|<x>|<y>|<z>|<distance from the camera cm>|<casting>|<draw distance>|<fade>|
	 *  <visible>|<hidden in game>|<built to cast>" (Bld >= 0: that building's lights only, -1 all) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List27") TArray<FString> GetThatchFar27(int32 Bld) const;
	/** tests: whether a console variable exists (another PR's switch, such as rd.Quality27) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List27") bool HasConsoleVar27(const FString& Name) const;

	// ---- the list of 2026-12-11, PR 4 (RDList27d.cpp): a save keeps the dungeon as it was (its doors, the maps of every set she had
	// built, what was taken from its tables by what and where, her place), and the save cards say the tier
public:
	/** what the keep adds to a dungeon's (KeepDungeon22 / RestoreDungeon22): the doors of every set (built now, or kept from before),
	 *  the sets whose maps she had, the table pickups taken by their keys */
	void Keep27(struct FRDDungeonSave& D) const;
	void RestoreKeep27(const struct FRDDungeonSave& D);
	/** RestartPlay: a new run keeps none of it */
	void ResetSave27();
	/** a set built (after RecordSection): its doors laid as they were */
	void OnSetBuilt27(class ARDSection* S);
	/** a set unbuilt (ARDSection::Destroyed): its doors kept for when it is built again */
	void NoteSetGone27(const class ARDSection* S);
	/** every tick of a dungeon level (before the pause): the kept sets' maps planned from their seeds, her place after a load */
	void Tick27d(float Dt);
	/** a table pickup taken: by its key (set, place to 10 cm, item) with rd.KeepTaken27, its index without; a save made before keys
	 *  were kept has its sets' indexes read until the set takes a key */
	bool PickupTaken27(const class ARDSection* S, int32 Index) const;
	bool PickupTakenAt27(FIntPoint Coord, int32 Index, const FVector& At, FName Item);
	void TakePickup27(const class ARDSection* S, int32 Index);
	static FString PickupKey27(FIntPoint Coord, const FVector& At, FName Item);
	/** a save card's three lines from its menu line: "button|<label>|<name>|<place>|<date>|<hero>|<tier>" by field; an older line
	 *  ("button|<label>") split as before */
	static void MenuCardParts27(const FString& Line, FString& Name, FString& Where, FString& When);
	/** a load or save-over line of a slot: "button|<what>: <place>, <date> (<hero>, Tier <n>)|<what>|<place>|<date>|<hero>|<tier>" */
	FString SaveCardLine27(const FString& What, const FString& Slot, bool bNoneWord) const;
	/** a save's tier: its own (Tier27), else read from its game's tiers (a save made before it), else 0 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List27") int32 GetSaveTier27(const FString& Slot) const;
	/** tests: each menu line's card as drawn, "<name>|<where>|<when>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List27") TArray<FString> GetMenuCards27() const;
	/** tests: the next saves' place in words ("" the game's own) and a save written with no tier (as one made before it) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List27") void SetSaveTest27(const FString& Place, bool bNoTier) { SavePlace27 = Place; bSaveNoTier27 = bNoTier; }
	/** tests: every built set's doors, "<sx>|<sy>|<i>|<target>|<alpha>|<angle measured on its pivot>|<x>|<y>|<cell>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List27") TArray<FString> GetDoors27() const;
	/** tests: every set on the maps, "<sx>|<sy>|<built>|<rects>|<discovered>|<discovered rects, comma separated>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List27") TArray<FString> GetMapSeen27() const;
	/** tests: every built set's table food, "<sx>|<sy>|<i>|<x>|<y>|<z>|<taken>|<pieces drawn>|<items, comma separated>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List27") TArray<FString> GetTableFood27() const;
	/** tests: "maps|<planned>|<waiting>|<ms>", "place|<state>|<x>|<y>|<z>", "doors|<sets kept>|<doors laid>|<doors missed>",
	 *  "taken|<pickup keys>|<sets read by index>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List27") TArray<FString> GetSave27() const;
	FString SavePlace27;
	bool bSaveNoTier27 = false;
	TSet<FString> TakenPickups27;
	TSet<FIntPoint> LegacyPickupSets27;
	struct FRDDoorKeep27 { int32 I = -1; FVector2D C = FVector2D::ZeroVector; float Target = 0.f; float Angle = 95.f; bool bMonster = false; };
	TMap<FIntPoint, TArray<FRDDoorKeep27>> DoorsKeep27;
	TArray<FIntPoint> MapPlan27;
	int32 MapPlanned27 = 0, DoorsLaid27 = 0, DoorsMissed27 = 0;
	double MapPlanMs27 = 0.0;
	bool bPlacePending27 = false;
	FVector PlaceAt27 = FVector::ZeroVector;
	float PlaceYaw27 = 0.f, PlaceWait27 = 0.f;
	FString PlaceState27 = TEXT("none");
	/** a save made before the tier was kept: its tier read from its game once, by its slot and its head's line */
	mutable TMap<FString, TPair<FString, int32>> SaveTierCache27;

	// ---- the list of 2026-12-17, PR 4 (RDList29c.cpp): a warning before a wild lock is picked or broken (rd.LockWarn29), hearing by
	// distance and walls (rd.Hear29), the households' way up their house's flight (rd.Steps29)
public:
	/** how many walls (wild pieces' entries, merged within 40 cm, the more of both ways) lie between A and B; the box at BoxAt left out */
	int32 WildWallsBetween29(const FVector& A, const FVector& B, const FVector& BoxAt) const;
	/** a listener whose body's middle is at Ear hears a lock at At picked (bBreak false: 3 m) or broken (WildHearCm14), halved by one wall,
	 *  stopped by two; points up in a lifted inside taken to the ground's shells. Walls -1: out of reach, not traced */
	bool WildHearsAt29(const FVector& Ear, const FVector& At, bool bBreak, int32& Walls, float& Dist, float& Reach) const;
	/** AlertWildFolk14's hearing: rd.Hear29 0, D <= WildHearCm14 as before */
	bool WildHeard29(const class ARDTownsfolk* T, const FVector& At, float D) const;
	/** who would notice the lock of C's box Index going now (titles): heard, seen; Lines: a test's line a person */
	void WildNoticers29(const class ARDWildChunk* C, int32 Index, TArray<FString>& Hear, TArray<FString>& See, TArray<FString>* Lines) const;
	/** the prompt at a locked box: WildLockDescribe14's, then the risk and who would notice (or "nobody near") */
	FString WildLockDescribe29(const class ARDWildChunk* C, int32 Index) const;
	/** WildLockInteract14's first F: true when it only warned (someone would notice and no warning for this box in the last 2 s) */
	bool WildLockGate29(class ARDWildChunk* C, int32 Index);
	/** a house's or farm building's step cube laid (its world transform, its mesh): recorded on its chunk */
	void NoteWildStep29(class ARDWildChunk* C, const FTransform& W, const UStaticMesh* M);
	/** a house's door point Pt (outward Out) moved past its own flight's foot (C's Steps29 from FirstStep: the steps laid for that door), the
	 *  flight recorded; Pt with no flight or rd.Steps29 0 */
	FVector WildStairFoot29(class ARDWildChunk* C, const FVector& Pt, const FVector& Out, int32 FirstStep);
	/** the top step of the flight whose foot is DoorOut (zero: none) */
	FVector WildStairTopFor29(const FVector& DoorOut) const;
	/** a walker's height at At (its feet at FeetZ): the ground's, or the step's under its feet (bOnStair) */
	float WildWalkZ29(const FVector& At, float FeetZ, bool& bOnStair) const;
	/** TickWildFarmDay's way in: at the foot, up the flight; at the top, in. True when it took the turn */
	bool WildStairClimb29(class ARDTownsfolk* T, const FVector& L);
	/** list 22's walk home: there (its door point, or its flight's top) */
	bool WildNearHomeDoor29(const class ARDTownsfolk* T) const;
	/** tests: the step cubes and flights within R cm of At ("steps29|...", "step|...", "stair|...": RDList29c.cpp) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") TArray<FString> GetWildSteps29(FVector At, float R) const;
	/** tests: the box F reaches from From and who would notice its lock ("box|...", "who|...", or "none": RDList29c.cpp) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") TArray<FString> GetLockNoticers29(FVector From) const;
	/** tests: "<heard>|<walls>|<distance>|<reach>|<rd.Hear29>" for a listener at Ear and the box BoxKey picked or broken ("none": no box) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FString GetWildHear29(FVector Ear, int64 BoxKey, bool bBreak) const;
	/** tests: a wild box shut and locked again (not kept looted); false: no such box laid */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") bool ResetWildBox29(int64 Key);
	/** tests: the last warning's line, the warnings given, the second Fs taken within 2 s, the Fs with nobody near */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") FString LastLockWarn29;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") int32 LockWarns29 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") int32 LockWarnsTaken29 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") int32 LockWarnsNobody29 = 0;
	/** tests: the households' climbs begun at a flight's foot, and those gone in from its top */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") int32 WildStairClimbs29 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") int32 WildStairIns29 = 0;
	/** tests: the households put in after three climbs that never reached the top (PR #288's review) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") int32 WildStairPutIns29 = 0;
	int64 LockWarnKey29 = -1;
	float LockWarnAt29 = -100.f;
	mutable int64 LockDescKey29 = -1;
	mutable FName LockDescHero29;
	mutable float LockDescAt29 = -100.f;
	mutable FString LockDesc29;

	// the list of 2026-12-17, PR 25 (RDList29v.cpp): the wilds' rewards varied with the new things (979 rewards, SourceArt/list29/rewards29.json)
	/** the table: "worth|potion=..,ward=..,component=..,essence=..,blank=..,recipe=.." (a new thing's worth in base gold, before the land's
	 *  tier), "mod|terrain=..,tier1=..,tier30=.." (a share's factor in a biome with terrain types, at the game's tier 1 and 30, straight
	 *  between), "source|<quest|traveller|story|encounter|poi|place|contract>|share=..,replaces=gold|thing,keep=..,count=..,potions=..,
	 *  wards=..,recipes=.." (the share of its rewards that draw a new thing, what it replaces, the gold kept at least, how many, the mix) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TArray<FString> Rewards29;
	/** rd.Rewards29 (1 by default; 0: the hook does nothing, every reward as before) */
	static bool Rewards29On();
	/** a source's share of rewards that draw a new thing, at a biome and a game tier (rd.Rewards29Share over it when set; 0: no such source) */
	float RewardShare29(FName Source, const FString& Biome, int32 Tier) const;
	/** a new thing's kind: "potion", "ward", "component", "essence", "blank", "recipe" ("": none of them) */
	FString RewardKind29(FName Item) const;
	/** the hook every wild source calls where it makes its reward (its things, its gold before the land's tier): by the source's share, new
	 *  things rolled by the potions' and wards' own finds for the biome and tier, in place of their worth of gold or a thing of the list each;
	 *  on a stream of its own by the source and Seed; At: where it is made (none in a town's walls or off the wilds); false: nothing changed */
	bool RollReward29(FName Source, const FString& Biome, int32 Tier, uint32 Seed, TArray<FName>& Things, int32& BaseGold, const FVector* At = nullptr, TArray<FName>* OutNew = nullptr);
	/** the same at a point of the wilds: its biome and tier the land's there */
	bool RollRewardAt29(FName Source, const FVector& At, uint32 Seed, TArray<FName>& Things, int32& BaseGold);
	/** a contract's beast killed by her: the new things on it, their worth off the bounty (kept in the game's counters); the bounty's gold
	 *  taken off at the board */
	void ContractReward29(int32 Id, const FContract15& C, const FVector& At);
	int32 ContractRewardOff29(int32 Id, const FContract15& C) const;
	/** tests: the last reward that drew ("<source>|<seed>|1|<new,...>|<replaced,...>|<gold before>|<gold after>|<share>|<biome>|<tier>") and
	 *  the last 64 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FString GetLastReward29() const { return LastReward29; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") TArray<FString> GetRewardLog29() const { return RewardLog29; }
	/** tests: a source's share at a biome and a game tier */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") float GetRewardShare29(const FString& Source, const FString& Biome, int32 Tier) const;
	/** tests: a new thing's kind (RewardKind29) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FString GetRewardKindOf29(FName Item) const;
	/** tests: N rewards of a source through the hook, each from the same reward (Things "Item|n;...", Gold) on Seed mixed with its index:
	 *  "share|<s>|biome|<b>|tier|<t>", then "<drawn 0/1>|<gold after>|<new,...>|<things after,...>" each; bAtPoint: made at (AtX, AtY) m */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") TArray<FString> TestRollRewards29(const FString& Source, const FString& Biome, int32 Tier, int32 Seed, int32 N, const FString& Things, int32 Gold, bool bAtPoint, double AtX, double AtY);
	FString LastReward29;
	TArray<FString> RewardLog29;
	bool bRewardTest29 = false;

	// ---- the list of 2026-12-17, PR 6 (RDList29e.cpp, rd.EdgeBlend29, 887 edge29, 884 edge29): the straight line between a town's drawn ground
	// and the wilds' (the town's material ran on outside its wall to its section's square edge) eased into the wilds' ground over 30 m
public:
	/** the town's grass outside its wall as the wilds' ground material draws it (a linear tint: M_IV_Ground's grass and forest-floor
	 *  patches, its brightness, over the wilds' macro: measured by 887 edge29; the default a guess from the pictures) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") FLinearColor EdgeTownTint29 = FLinearColor(0.075f, 0.085f, 0.035f, 1.f);
	/** the town's earth roads' tint in the band (its A layer, the forest floor's tan; 887 edge29) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") FLinearColor EdgeEarthTint29 = FLinearColor(0.17f, 0.11f, 0.05f, 1.f);
	/** TickWild: every section's band (ARDSection::TickEdge29) */
	void TickEdge29();
	/** tests: the town section's ground at its square's edge, a point a tile (world cm, the drawn ground's own vertices): Side 0 -X, 1 +X,
	 *  2 -Y, 3 +Y */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") TArray<FVector> GetEdgePoints29(int32 Side) const;
	/** tests: what draws at a point: "<what>|<s>|<a wild chunk there>|<the band shown>|<inside the wall>", what "out" (outside the town's
	 *  square: the wilds' chunk), "band" (in the band: its weight s, 0 at the wall's foot, 1 at the edge), "town" (the town ground) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FString GetEdgeDraw29(FVector At) const;
	/** tests: "edge29|<switch>|<band m>|<state: 0 waiting, 1 sampling, 2 made, 3 none>|<band vertices>|<band triangles>|<the ground's
	 *  triangles drawn>|<the ground's triangles in all>|<samples>|<water samples>|<ms on the pool>|<shown>|<why>|<town tint>|<earth tint>|
	 *  <wall points>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FString GetEdgeInfo29() const;

public:
	// ================================================================================================ the list of 2026-12-17, PR 11
	// (RDList29j.cpp): the marshes wet (the world's pools, FRDWildWorld::MarshPools29, rd.Marsh29) and the Nature Water FX pack's
	// systems at the wilds' water (rd.WaterFx29; 978 water writes them)
	/** the pack's systems by use: a splash where she, a monster or the horse comes into water (NS_Impact_Medium; a hard fall or the
	 *  horse NS_Impact_Large), her wake (NS_Wake_Small) and the horse's (NS_Wake_Medium), the rivers' steep runs (NS_Stream_Medium),
	 *  their falls of WaterFallDrop29 or more (NS_Waterfall_Medium; NS_Waterfall_Large for a wide or tall one), the hot springs' steam
	 *  (NS_Geyser_Small), the rain's impacts on the water near her (NS_Impact_Small), the cities' fountains (NS_Fountain_1) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UNiagaraSystem> WaterSplash29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UNiagaraSystem> WaterSplashBig29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UNiagaraSystem> WaterWake29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UNiagaraSystem> WaterWakeHorse29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UNiagaraSystem> WaterStream29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UNiagaraSystem> WaterFall29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UNiagaraSystem> WaterFallBig29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UNiagaraSystem> WaterSteam29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UNiagaraSystem> WaterRain29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UNiagaraSystem> WaterFountain29 = nullptr;
	/** the numbers: how far from her the rivers', springs' and fountains' effects live (m), how many of each at most (the fountains'
	 *  rd.WaterFountainMax29), a fall's least drop within a 12 m run (m), a steep run's least slope, the rain's reach (m), its least
	 *  strength (SkyRain) and its impacts a second (each played to its end: the review of PR #283), each use's scale, a fountain's spray at
	 *  this share of its piece's height */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float WaterFxReach29 = 150.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") int32 WaterStreamMax29 = 8;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") int32 WaterFallMax29 = 3;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") int32 WaterSteamMax29 = 4;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") int32 WaterRainMax29 = 24;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float WaterFallDrop29 = 2.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float WaterStreamSlope29 = 0.035f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float WaterRainReach29 = 25.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float WaterRainMin29 = 0.3f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float WaterSplashScale29 = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float WaterWakeScale29 = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float WaterStreamScale29 = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float WaterFallScale29 = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float WaterSteamScale29 = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float WaterRainScale29 = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float WaterFountainScale29 = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float WaterFountainZ29 = 0.8f;
	/** a splash of the pack's at a point of the water's face (Hard 0 to 1: how hard she fell in; bBig: the horse); six a second at
	 *  most, none farther than 60 m from her; Who for the test's lines */
	void WaterFxSplash29(const FVector& At, float Hard, bool bBig, FName Who = FName(TEXT("her")));
	/** every wild tick (TickWild11): the wakes each frame; the rivers', springs', rain's and fountains' effects and the monsters'
	 *  and horse's splashes every 0.35 s, from a pool of components (one let go dies out; one playing keeps its place within a margin) */
	void TickWaterFx29(float Dt, const FVector& Her);
	/** tests: "switch|<rd.WaterFx29>|<rd.Marsh29>|<the world's bMarsh29>", "sys|<use>|<asset>", "fx|<kind>|<x>|<y>|<z>|<d m>|<active>|<shown>|<scale>|<yaw>"
	 *  for every live one (the wakes' and the rain's impacts too), "fading|<let go, dying out>|<the pool's components>", "count|<kind>|<n>",
	 *  "cand|<kind>|<n>" (before the caps), "made|<kind>|<n>",
	 *  "splash|<who>|<x>|<y>|<z>|<s ago>" for the last 16 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") TArray<FString> GetWaterFx29Lines() const;
	/** tests: the marsh round a point (m) on a grid, as the world was made and with the marshes of before (FRDWNoMarsh29): "world|<bMarsh29>|<version>",
	 *  "marsh29|made|before, <samples>|<marsh samples>|<water share>|<pool share>|<wet share (0.3 or more)>|<wet mean>|<deepest pool m>|<walked less drawn, largest m>" (shares of the marsh samples) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") TArray<FString> GetMarsh29Lines(float Xm, float Ym, float RadiusM, float StepM) const;
	/** tests: the nearest marsh pool 0.3 m deep or more within RadiusM of a point (m): "ok|<x>|<y>|<depth m>|<dist m>|<face z cm>|<stand x>|<stand y>"
	 *  (a dry point 3 m back from its edge toward the point asked), or "none" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") FString FindMarshPool29(float Xm, float Ym, float RadiusM) const;
	/** tests: the nearest river fall (bFall) or steep run within MaxKm of a point (m), drawn water out of the towns:
	 *  "ok|<x>|<y>|<drop m>|<slope>|<width m>|<dir x>|<dir y>|<km>" or "none|<runs looked at>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") FString FindRiverFx29(float Xm, float Ym, float MaxKm, bool bFall) const;
	/** tests: the nearest hot spring within MaxKm: "ok|<x>|<y>|<face z cm>|<radius m>|<km>" or "none" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") FString FindHotSpring29(float Xm, float Ym, float MaxKm) const;
	/** tests: the world's marsh pools on or off where she plays (the flag rd.Marsh29 set when the world was made). The review of PR #283:
	 *  flipped only once no chunk, regrid or far land job is in flight (TryFlipMarsh29, from TickWild: GetMarsh29Pending says it waits),
	 *  then every chunk dropped and those round her made again; what Init made keeps the setting the world was made with. The previous value */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") bool SetMarsh29World(bool bOn);
	/** tests: the flip SetMarsh29World asked for and still waiting (0 or 1), or -1 when none waits */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") int32 GetMarsh29Pending() const { return Marsh29Pending29; }
	/** the flip applied once nothing reads the world on a worker (every chunk dropped, those round her made again); true when nothing
	 *  waits: TickWild asks no chunk while it is false */
	bool TryFlipMarsh29();
	/** the wilds' version a save is written with: URDSaveGame::WorldVersionFor29 of the pools as the world was made (rd.Marsh29 where no
	 *  world is made) */
	int32 WildWorldVersion29() const;
	/** RDSkyFar.cpp: the far land's worker running (the flip waits for it), and the ring made again after the flip */
	bool FarLandJobRunning29() const;
	void FarLandRemake29();
private:
	UPROPERTY(Transient) TArray<TObjectPtr<class UNiagaraComponent>> WaterFxPool29;
	UPROPERTY(Transient) TObjectPtr<class UNiagaraComponent> WaterWakeComp29;
	UPROPERTY(Transient) TObjectPtr<class UNiagaraComponent> WaterWakeHorseComp29;
	TArray<uint64> WaterFxKey29;
	TArray<FName> WaterFxKind29;
	TMap<FName, int32> WaterFxMade29, WaterFxCand29;
	struct FRDSplash29 { FName Who; FVector At = FVector::ZeroVector; float T = 0.f; TWeakObjectPtr<class UNiagaraComponent> C; bool bLet = false; };          // (C, bLet: rd.WaterFxEnd31)
	TArray<FRDSplash29> WaterSplashes29;
	TSet<TWeakObjectPtr<class ARDMonster>> MonstersWet29;
	float WaterFxClock29 = 0.f;
	bool bHorseWet29 = false;
	FVector HorseWas29 = FVector::ZeroVector;
	/** the review of PR #283: the rain's impacts spawned from Niagara's pool (where each was put, for the test's lines), the share of one
	 *  carried to the next look, the last look's time, their draws' count; the marshes' flip waiting (-1 none) and the pools as the world
	 *  was made (-1 no world) */
	struct FRDRain29 { TWeakObjectPtr<class UNiagaraComponent> C; FVector At = FVector::ZeroVector; float T = 0.f; bool bLet = false; };
	TArray<FRDRain29> WaterRainLive29;
	float WaterRainCarry29 = 0.f, WaterRainT29 = -1.f;
	uint32 WaterRainSeq29 = 0;
	int32 Marsh29Pending29 = -1, WildMarsh29Made29 = -1, WildLava29Made29 = -1, WildBiomes32Made = -1;
	// ---- the list of 2026-12-17, PR 7 (RDList29f.cpp): no shimmer on dark walls lit from inside: list 27's far shadows (rd.ThatchFar27 1) for
	// every building lit inside (rd.Shimmer29: 0 list 27's rule, 1 every style but Heaven's and the cities' halls, 2 Heaven's too)
public:
	/** rd.Shimmer29 on (rd.ThatchFar27 then stands down: this rule takes the thatched buildings too) */
	static bool Shimmer29On();
	/** a light this rule casts or draws (rd.TownLod's near rule leaves it alone while tagged) */
	static bool ShimmerOwns29(const class UPointLightComponent* L);
	/** from TickTownLod16 after ThatchFar27: the inside lights drawn as rd.TownLod draws them while she can see in, else to
	 *  rd.Shimmer29ShadowM; each casting as far as drawn, out of MegaLights by rd.TorchMega26's rule (rd.Shimmer29Mega) */
	void Shimmer29(class ARDSection* S, const FVector& Cam, bool bLodOn);
	struct FShimmerBld29 { int32 BI = -1; FVector C = FVector::ZeroVector; float Yaw = 0.f, Hx = 0.f, Hy = 0.f, Top = 0.f; int32 Lights = 0; bool bSeen = false; };
	struct FShimmerLight29 { TWeakObjectPtr<class UPointLightComponent> L; int32 Fi = -1; bool bTorch = false, bShadow0 = false, bMega0 = true, bCut = false; uint8 Method0 = 0; float Draw0 = 0.f, Fade0 = 0.f; };
	/** she can see into a building: the camera in it, a door of it open, a window of it toward the camera */
	bool ShimmerSeeIn29(const class ARDSection* S, const FShimmerBld29& F, const FVector& Cam) const;
	TArray<FShimmerBld29> ShimmerBlds29;
	TArray<FShimmerLight29> ShimmerLights29;
	TWeakObjectPtr<class ARDSection> ShimmerFor29;
	int32 ShimmerSeen29 = -1, ShimmerSet29 = 0, ShimmerApplied29 = 0, ShimmerCasting29 = 0, ShimmerCut29 = 0, ShimmerOutMega29 = 0;
	/** tests: "shimmer29|<rd.Shimmer29>|<applied>|<buildings with lights>|<their lights>|<torches>|<casting now>|<cut (drawn to the shadow
	 *  distance only)>|<out of MegaLights>|<rd.Shimmer29ShadowM>|<the MegaLights mode used>", then a line a light "sl29|<bld>|<torch>|<x>|<y>|<z>|
	 *  <distance from the camera cm>|<casting>|<draw distance>|<fade>|<visible>|<hidden in game>|<built to cast>|<in MegaLights>|<MegaLights
	 *  shadow method>|<building seen in>|<style>" (Bld >= 0: that building's lights only, -1 all) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") TArray<FString> GetShimmer29(int32 Bld) const;
	/** tests: a line a building with lights the rule took, "sb29|<bld>|<style>|<kind>|<state>|<boarded>|<lights>|<seen in>|<cx>|<cy>|<cz>|<yaw>|
	 *  <half depth>|<half width>|<top over its floor>|<storeys>|<store kind (2 the apothecary), -1 none>|<label>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") TArray<FString> GetShimmerBlds29() const;

	// ---- the list of 2026-12-17, PR 9 (RDList29h.cpp): the town square at dawn and dusk (rd.Dusk29; 0 everything as before)
public:
	/** a town's frame (TickTown, after the day's clock): the low sun's virtual shadow cache kept steady while it turns (rd.Dusk29Sun 1:
	 *  r.Shadow.Virtual.Cache.ForceInvalidateDirectional held, what it was put back after), the still clutter's movable instanced pieces cached
	 *  as static shadow casters (rd.Dusk29Clutter), the square's lights tracked for the tests (rd.Dusk29Track or ResetDusk29(true)) */
	void TickDusk29(float Dt);
	/** the world's post-actor tick (once every actor has ticked, as the frame is drawn): the sun's turns and the rule's variable, the lights */
	void PostTickDusk29();
	FDelegateHandle DuskTickHandle29;
	uint64 DuskTickFrame29 = 0;
	/** ApplyDayNight: whether the sun is turned to Want now (false only with rd.Dusk29Sun 2: a low sun turned less than rd.Dusk29SunStep ago) */
	bool DuskSunTurn29(const FRotator& Want);
	/** EndPlay: the engine's variable and the clutter's shadow behaviour put back */
	void EndPlayDusk29();
	/** -RDPerf (RDList16.cpp): -RDPerfHours=<h,...> each city's square and street measured at those hours instead of noon and midnight */
	void PerfHours29();
	/** -RDPerfClock29: the town's clock runs while a place is measured (without it the hour is held every frame, the sun still, as before) */
	bool PerfClock29() const;
	/** -RDPerf: a place's measure begins (the counts from zero); its line "dusk29|<kind>|<name>|<hour>|<rd.Dusk29>|<sun mode>|<clock runs>|
	 *  <sun elevation>|<sun casting>|<frames>|<sun turns>|<frames the variable was held>|<clutter static>/<eligible>" */
	void PerfDuskBegin29();
	FString PerfDuskLine29(const FString& Kind, const FString& Name, float Hour) const;
	/** tests: "dusk29|<rd.Dusk29>|<sun mode>|<sun low>|<sun step>|<clutter>|<hour>|<sun elevation>|<sun casting>|<sun turns last s>|<sun turns
	 *  since reset>|<turns held (mode 2)>|<ForceInvalidateDirectional now>|<held by the rule>|<its changes>|<clutter static>|<clutter eligible>|
	 *  <clutter with offset>|<lights>|<casting>|<visible casting>|<moved last s>|<re-cast last s>|<intensity changes last s>|<frames last s>|
	 *  <frames since reset>|<seconds since reset>|<in the walls>|<tracking>", then a line a square light nearest her first "l29|<fire|torch|
	 *  other>|<x>|<y>|<z>|<distance cm>|<casting>|<visible>|<megalights>|<intensity>|<moved>|<re-cast>|<intensity changes>|<moved last s>|
	 *  <re-cast last s>|<intensity changes last s>" (a re-cast: its proxy made again, or its shadow, visibility or MegaLights flag changed) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") TArray<FString> GetDusk29Lines() const;
	/** tests: the counts from zero, the square's lights gathered again; bTrack: tracked every frame (as rd.Dusk29Track 1) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") void ResetDusk29(bool bTrack);
	struct FDuskLight29 { TWeakObjectPtr<class UPointLightComponent> L; uint8 Kind = 2; FVector Loc = FVector::ZeroVector; const void* Proxy = nullptr;
		bool bCast = false, bVis = false, bMega = false; float Intensity = 0.f;
		int32 Moved = 0, Recast = 0, Intens = 0, MovedS = 0, RecastS = 0, IntensS = 0, MovedP = 0, RecastP = 0, IntensP = 0; };
	TArray<FDuskLight29> DuskLights29;
	/** a clutter component: its instance count and since when it held, its behaviour as found (EShadowCacheInvalidationBehavior), whether its
	 *  material moves its vertices, whether the rule holds it static */
	struct FDuskIsm29 { TWeakObjectPtr<class UInstancedStaticMeshComponent> C; int32 Count = -1; double Since = 0.0; uint8 Was = 0; bool bWpo = false, bStatic = false; };
	TArray<FDuskIsm29> DuskIsms29;
	FQuat DuskSunQuat29 = FQuat::Identity;
	bool bDuskSunSeen29 = false, bDuskTrack29 = false, bDuskInWalls29 = false;
	double DuskSunTurnAt29 = -100.0, DuskSunStepAt29 = -100.0, DuskWindow29 = 0.0, DuskReset29 = 0.0, DuskLightScan29 = -100.0, DuskIsmScan29 = -100.0;
	/** what ForceInvalidateDirectional held when the rule set it (-1: not set by the rule) */
	int32 DuskForceWas29 = -1, DuskForceChanges29 = 0;
	int32 DuskSunTurnsS29 = 0, DuskSunTurnsPub29 = 0, DuskSunTurnsAll29 = 0, DuskSunHeld29 = 0, DuskFramesS29 = 0, DuskFramesPub29 = 0, DuskFramesAll29 = 0;
	int32 DuskPerfFrames29 = 0, DuskPerfTurns29 = 0, DuskPerfForced29 = 0;
	float DuskElev29 = 0.f, DuskSquareR29 = 0.f;
	FVector DuskSquare29 = FVector::ZeroVector;
	// ---- the list of 2026-12-24, PR 5 (RDList31d.cpp): the cities' night lit a little (rd.NightLight31; 0 the night as before)
	/** TickDayNight, every frame of play: the weights of the town and the open sky over the camera eased, what follows them put on */
	void TickNight31(float Dt);
	/** rd.NightRays31: Lumen's rare bright rays capped in a city's open streets at night (RDList31d.cpp); bOff gives the engine's own back */
	void TickNightRays31(bool bOff = false);
	/** ApplyDayNight and TickNight31: the exposure's bias (the night's cut and how much of it is kept) on the level's post process volume */
	void ApplyNightPost31();
	/** what ApplyDayNight multiplies the moon's light and the night's share of the sky light by (exactly 1 with the switch 0) */
	float NightMoonK31() const;
	float NightSkyK31() const;
	/** the town's weight at a point (1 inside its walls, 0 rd.NightReach31 m outside them), whether a point is under a building's roof, and
	 *  the two eased weights' product (0 with the switch 0) */
	float NightTownAt31(const FVector& At) const;
	bool NightRoofed31(const FVector& At) const;
	float NightWeight31() const;
	/** tests: "night31|<rd.NightLight31>|<hour>|<moon lux>|<the moon casts shadows>|<sky light>|<exposure bias>|<min EV>|<max EV>|0|
	 *  <night 0-1>|<town 0-1>|<open sky 0-1>|<the camera under a roof>|<moon lux as before>|<sky light as before>|<bias as before>|
	 *  <rd.NightExposure31>|0|0|<rd.NightMoon31>|<rd.NightSky31>"; logged as RDNIGHT31 at the first full
	 *  night in a town and when the switch has changed */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List31") FString GetNightLight31() const;
	/** the moon's and the sky's light without the rule and the factors last put on them (ApplyDayNight) */
	float NightMoonBase31 = 0.f, NightSkyBase31 = 0.f, NightMoonPut31 = 1.f, NightSkyPut31 = 1.f;
	float NightTown31 = 0.f, NightOpen31 = 1.f, NightTownWant31 = 0.f, NightOpenWant31 = 1.f, NightLookT31 = 0.f;
	double NightTickAt31 = -100.0;
	FVector NightCam31 = FVector::ZeroVector;
	int32 NightSaid31 = -1;
	// ---- the list of 2026-12-17, PR 8 (RDList29g.h, RDList29g.cpp): no stutter in a walking line (rd.Smooth29, rd.Smooth29Reach)
	/** every frame after the actors' ticks (the world's post-actor tick): the townsfolk thinking at an interval, drawn within the reach, their
	 *  bodies drawn between their last step and their new one; the recorder */
	void TickSmooth29(float Dt);
	/** a line each drawn walker within RadiusCm of the camera (in its view, shown): "<Prefix><id>|<kind>|<x>|<y>|<z>|<its significance mode,
	 *  -1 none>|<its interval s>"; ids "folk:<name>", "crowd:<id>", "fig:<id>"; kinds folk, worker, pedestrian (townsfolk), crowd, shopper,
	 *  porter, leader, trolley, child, wanderer (the square's crowd), procession, figure (the square's figures) */
	void GatherWalkers29(float RadiusCm, TArray<FString>& Out, const FString& Prefix) const;
	/** tests: the recorder cleared and armed for the walkers drawn within RadiusM (every game frame, after the actors' ticks), or stopped */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") void ArmWalkers29(bool bOn, float RadiusM);
	/** tests: the frames recorded, a line a walker a frame: "<frame>|<game s>|<frame's dt>|<id>|<kind>|<x>|<y>|<z>|<mode>|<interval>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") TArray<FString> GetWalkerFrames29() const;
	/** tests: the walkers drawn within RadiusM now (each NPC's kind): "<id>|<kind>|<x>|<y>|<z>|<mode>|<interval>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") TArray<FString> GetWalkers29(float RadiusM) const;
	/** tests: "<rd.Smooth29>|<reach m>|<townsfolk smoothed this frame>|<ever>|<snapped>|<recorder on>|<frames recorded>|<lines>|<squares>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FString GetSmooth29State() const;
	bool bWalkers29 = false;
	float WalkersR29 = 4000.f;
	TArray<FString> WalkerFrames29;
	int32 WalkerFrameN29 = 0, Smooth29Now = 0, Smooth29Ever = 0, Smooth29Snaps = 0;

	// the list of 2026-12-17, PR 19 (RDList29o.cpp)
	/** each wild place's own loot (978 placeloot, SourceArt/list29/place_loot29.json): "<group>:<kind>|Item|min|max|chance;..." (group
	 *  site: the 34 structures, ruin: the 20 ruins; lair:, scenery: and tent: taken when a line is written); with rd.PlaceLoot29 1 a chest
	 *  laid by a place's parts gives a roll of its place's line on a stream of its own, with 0 the place's old string */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TArray<FString> PlaceLoot29;
	/** a place's line without its head ("site:mine" its group's; a bare "mine" the first group's with that kind), "" if none */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FString GetPlaceLoot29(const FString& Kind) const;
	/** N rolls of a place's line as its chest would give them (the place stream of the keys Seed .. Seed + N - 1): "item,item,..." each */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") TArray<FString> RollPlaceLoot29(const FString& Kind, int32 Seed, int32 N) const;
	/** the group and kind a wild container was laid for ("site:mine"), "" for one of no place */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FString GetPlaceBoxKind29(int64 Key) const;
	/** the last place chest opened: "<group>:<kind>|<key>|<1 its own list, 0 the old string>|item,item,..." */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FString GetLastPlaceLoot29() const { return LastPlaceLoot29; }
	/** rd.PlaceLoot29 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") bool IsPlaceLoot29On() const;
	/** the place things (978 placeloot: place_loot29.json's "items"): found in their places' chests only, never in a draw, store, stand,
	 *  shelf, armory or prize (CaveItemAllowed16; PR #295's review: the square's reagent and component stands sold them) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TArray<FName> PlaceItems29;
	/** tests: CaveItemAllowed16 of an item by name (false: no such item, or kept out) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") bool ItemAllowed29(FName Name) const;
	/** a place's container noted as it is laid (LayWildParts: its key range names its group) */
	void NotePlaceBox29(int64 KeyBase, int64 Key, FName Kind);
	/** OpenWildBox's: a noted container's lines and roll replaced by its place's own (rd.PlaceLoot29 1 and a line for it) */
	void ApplyPlaceLoot29(int64 Key, const FVector& At, TArray<FString>& Lines, TArray<FName>& Got);
	TMap<int64, FString> PlaceBoxKind29;
	FString LastPlaceLoot29;
public:
	// ================================================================================================ the list of 2026-12-17, PR 20
	// (RDList29p.cpp: the levers, the gauntlet, the table and the hooks; RDList29q.cpp: the waves, the climb, the escape; 978 mechanics
	// from SourceArt/list29/mechanics29.json; rd.Mechanics29, rd.MechFlash29): one special mechanic per structure kind, laid with the
	// structure (LayWildSite's end), its state for good in WildKilled under (15 << 40) + id x 8 + n (0 the levers solved, 1 the ward held)
	/** "mech|<mechanic>|<k=v;...>" each mechanic's numbers, "kind|<site kind>|<mechanic>|<k=v;...>" a kind's own over them,
	 *  "sound|<use>|<sound key>" */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TArray<FString> Mechanics29;
	/** the parts (978 mechanics: the json's "assets"): the engine's cube for the solid boxes (hidden), the plates, the ring's plane, the
	 *  dart, the blade, the stone and wood looks of posts, pillars and ledges, the cage, the tablets and their studs, the falling rocks,
	 *  the flood's plane; the red outline and ring, the studs' glow; the fire, dust, ward and the way's lights */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UStaticMesh> MechBox29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UStaticMesh> MechPlate29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UStaticMesh> MechRing29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UStaticMesh> MechDartMesh29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UStaticMesh> MechBlade29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UStaticMesh> MechStone29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UStaticMesh> MechWood29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UStaticMesh> MechCage29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UStaticMesh> MechPlaque29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UStaticMesh> MechPip29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UStaticMesh> MechRock29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UStaticMesh> MechWaterPlane29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UMaterialInterface> MechOutline29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UMaterialInterface> MechRingMat29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UMaterialInterface> MechPipMat29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UNiagaraSystem> MechFire29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UNiagaraSystem> MechDust29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UNiagaraSystem> MechWard29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UNiagaraSystem> MechWay29 = nullptr;
	/** a sprung gauntlet trap's red light (candelas: the dungeon's TrapGlowCandelas is for a torch-lit room, this one is seen by day) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float MechGlowCandelas29 = 1500.f;
	/** tests: the mechanics' counts this play */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") int32 MechLeverPulls29 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") int32 MechLeversSolved29 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") int32 MechDarts29 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") int32 MechDartHits29 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") int32 MechTrapsSprung29 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") int32 MechTrapHits29 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") int32 MechHeld29 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") int32 MechWaves29 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") int32 MechWardsHeld29 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") int32 MechWardsBroken29 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") int32 MechClimbsReached29 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") int32 MechEscapes29 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") int32 MechEscapesLate29 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") int32 MechEscapeHurts29 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") int32 MechRocks29 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List29") int32 MechRockHits29 = 0;
	/** a structure kind's mechanic ("levers", "gauntlet", "waves", "climb", "escape"; empty: none, or rd.Mechanics29 0) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FString MechOfKind29(const FString& SiteKind) const;
	/** tests: "switch|<rd.Mechanics29>|<rd.MechFlash29>|<table lines>", "counts|<k=v>|...", and for each laid site (SiteId 0: all):
	 *  "site|<id>|<kind>|<mechanic>|<state>|<chest x>|<y>|<z>|<chest key>|<parts>"; the levers' "levers|<id>|<next>|<n>|<solved>|<springing back>",
	 *  "lever|<id>|<i>|<x>|<y>|<z>|<mark: its place in the order>|<thrown 0..1>|<stand x>|<stand y>", "seal|<id>|<cage lifted cm>|<lift 0..1>|<solid>";
	 *  the gauntlet's "lane|<id>|<start x>|<y>|<z>|<way x>|<way y>|<traps>", "trap|<id>|<i>|<kind>|<x>|<y>|<z>|<springs>|<hits>|<meshes outlined>|<meshes>|<ring shown>|<light shown>|<s to set again>";
	 *  the waves' "waves|<id>|<state>|<wave>|<waves>|<ward>|<alive>|<start cm>|<ward shown>|<s to rise again>", "foe|<id>|<x>|<y>|<z>|<dead>";
	 *  the climb's "top|<id>|<x>|<y>|<z>|<reached>|<pillar half cm>", "ledge|<id>|<i>|<x>|<y>|<top z>|<a jump>";
	 *  the escape's "escape|<id>|<state>|<kind>|<s left>|<radius cm>|<exit x>|<exit y>|<rocks>|<water z (-1 with none)>|<lights>|<water laid>|<the way's
	 *  points blocked, measured in the world as it began (-1: not begun)>", "way|<id>|<i>|<x>|<y>|<z>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") TArray<FString> GetMech29Lines(int32 SiteId) const;
	/** tests: a gauntlet's trap sprung as her step on its plate springs it (its flash and effect; its hurt only if she is on it) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") bool SpringMechTrap29(int32 SiteId, int32 Index);
	/** tests: an escape begun again with Secs to get out (0: its table's) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") bool StartMechEscape29(int32 SiteId, float Secs);
	/** tests: a structure's mechanic's saved state and its chests' looting forgotten (a run before solved it); the keys taken away. Its
	 *  chunks are to be laid again after it (wild_drop_all) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") int32 ForgetMech29(int32 SiteId);
	/** a laid structure's mechanic and its state (states: levers 0 caged, 1 solved; waves 0 waiting, 1 running, 2 held, 3 broken; climb
	 *  0, 1 reached; escape 0 waiting, 1 running, 2 out in time, 3 out late, 4 its chest emptied before) */
	struct FRDMech29
	{
		int32 Site = 0, Tier = 1, Mech = 0, State = 0;
		FName Kind;
		TMap<FString, FString> Ps;
		TWeakObjectPtr<ARDWildChunk> Chunk;
		int64 BoxKey = -1;
		FVector Chest = FVector::ZeroVector, Mid = FVector::ZeroVector;
		TArray<TWeakObjectPtr<USceneComponent>> Made;
		struct FLever { TWeakObjectPtr<USceneComponent> Arm; FVector At = FVector::ZeroVector, Out = FVector::ZeroVector; FQuat Closed = FQuat::Identity; float Alpha = 0.f, Target = 0.f; int32 Mark = 0; };
		TArray<FLever> Levers;
		TArray<int32> Order;
		int32 Next = 0;
		float ResetAt = -1.f, SealLift = 0.f;
		TWeakObjectPtr<USceneComponent> Seal;
		TWeakObjectPtr<UStaticMeshComponent> SealCol;
		FVector SealAt = FVector::ZeroVector;
		struct FDart { TWeakObjectPtr<USceneComponent> Comp; FVector From = FVector::ZeroVector, To = FVector::ZeroVector; float T0 = 0.f, Dur = 0.35f, U = 0.f, Share = 0.f; FString Msg; bool bDone = false; };
		TArray<FDart> Darts;
		struct FTrap
		{
			FName Kind; FVector At = FVector::ZeroVector, Across = FVector::ZeroVector;
			TArray<TWeakObjectPtr<UStaticMeshComponent>> Meshes;
			TWeakObjectPtr<USceneComponent> Mover; FVector MoverAt = FVector::ZeroVector; FQuat MoverRot = FQuat::Identity;
			TWeakObjectPtr<UStaticMeshComponent> Ring; TWeakObjectPtr<class UPointLightComponent> Light; TWeakObjectPtr<class UNiagaraComponent> Fx;
			float ReadyAt = 0.f, SprungAt = -100.f, FlashUntil = -100.f; int32 Springs = 0, Hits = 0; bool bForced = false, bHitDone = true, bDust = false;
		};
		TArray<FTrap> Traps;
		FVector Start = FVector::ZeroVector, Lane = FVector::ZeroVector;
		int32 Wave = 0, Tries = 0;
		float Ward = 100.f, NextAt = -1.f, RetryAt = 0.f;
		TArray<TWeakObjectPtr<class ARDMonster>> Foes;
		TWeakObjectPtr<class UNiagaraComponent> WardFx;
		TArray<FVector> Ledges;
		TArray<int32> Jumps;
		FVector Top = FVector::ZeroVector;
		float T0 = 0.f, T1 = 0.f, NextRock = 0.f, NextHurt = 0.f, EndAt = -1.f, WaterZ0 = 0.f;
		int32 Rocks = 0, WayBad = -1;
		bool bFlood = false;
		FVector Exit = FVector::ZeroVector;
		TArray<FVector> Way;
		TArray<TWeakObjectPtr<class UNiagaraComponent>> Marks;
		TWeakObjectPtr<UStaticMeshComponent> Water;
		struct FRock { TWeakObjectPtr<UStaticMeshComponent> Comp; FVector From = FVector::ZeroVector, To = FVector::ZeroVector; float T0 = 0.f; bool bDown = false; };
		TArray<FRock> Falling;
	};
	TArray<FRDMech29> Mechs29;
	static bool MechOn29();
	static int64 MechKey29(int32 SiteId, int32 N);
	static float MechNum29(const TMap<FString, FString>& Ps, const TCHAR* Name, float Def);
	bool MechParams29(const FString& SiteKind, FString& Mech, TMap<FString, FString>& Ps) const;
	FName MechSound29(const TCHAR* Use) const;
	FRDMech29* MechOf29(int32 SiteId);
	UStaticMeshComponent* MechBoxComp29(ARDWildChunk* C, FRDMech29& Mc, UStaticMesh* Ms, const FVector& Centre, const FRotator& Rot, const FVector& SizeCm, bool bCollide, bool bShown, USceneComponent* Parent = nullptr);
	USceneComponent* MechPivot29(ARDWildChunk* C, FRDMech29& Mc, const FTransform& World);
	class UNiagaraComponent* MechFx29(ARDWildChunk* C, FRDMech29& Mc, UNiagaraSystem* Sys, const FVector& At, float Scale, bool bOn);
	int32 MechChestIndex29(const FRDMech29& Mc) const;
	void MechDrop29(FRDMech29& Mc);
	/** LayWildSite's end: the structure kind's mechanic laid (nothing with rd.Mechanics29 0) */
	void LayMech29(ARDWildChunk* C, const FRDWildPlace& P, FName SiteKind, const FRuinLaid& Rec);
	FVector MechClearWay29(const FRuinLaid& Rec, const FVector& From, const FVector& Toward, float LenM, float RadiusCm, int32& Bad) const;
	/** the clearest of sixteen ways out of From measured in the world: her own capsule, at every metre from 1.5 m to LenM m, against every
	 *  collision that blocks her (pawns aside), the floor traced, a step over 60 cm or water counted; Toward's first; Bad its blocked points */
	FVector MechWorldWay29(const FVector& From, const FVector& Toward, float LenM, int32& Bad) const;
	void LayMechLevers29(ARDWildChunk* C, const FRDWildPlace& P, const FRuinLaid& Rec, FRDMech29& Mc, bool bOpen);
	void MechSealUp29(FRDMech29& Mc, float Lift);
	void MechDart29(FRDMech29& Mc, const FVector& From, const FVector& To, float Share, const FString& Msg);
	void TickMechDarts29(FRDMech29& Mc, float Now);
	void TickMechLevers29(FRDMech29& Mc, float Dt, float Now);
	FString MechPullLever29(FRDMech29& Mc, int32 Index);
	void LayMechGauntlet29(ARDWildChunk* C, const FRDWildPlace& P, const FRuinLaid& Rec, FRDMech29& Mc);
	void MechSpring29(FRDMech29& Mc, int32 Index, bool bForced);
	void TickMechGauntlet29(FRDMech29& Mc, const FVector& Her, float Now);
	void LayMechWaves29(ARDWildChunk* C, const FRDWildPlace& P, FRDMech29& Mc);
	void MechSpawnWave29(FRDMech29& Mc, float Now);
	void TickMechWaves29(FRDMech29& Mc, float Dt, const FVector& Her, float Now);
	void LayMechClimb29(ARDWildChunk* C, const FRDWildPlace& P, const FRuinLaid& Rec, FRDMech29& Mc);
	void LayMechEscape29(ARDWildChunk* C, const FRDWildPlace& P, const FRuinLaid& Rec, FRDMech29& Mc);
	void MechStartEscape29(FRDMech29& Mc, float Secs);
	void MechEndEscape29(FRDMech29& Mc, bool bAll);
	void TickMechEscape29(FRDMech29& Mc, float Dt, const FVector& Her, float Now);
	void MechTickQ29(FRDMech29& Mc, float Dt, const FVector& Her, float Now);
	void MechLinesQ29(const FRDMech29& Mc, TArray<FString>& Out, float Now) const;
	/** F at a lever (InteractNearest), its words (DescribeNearest) */
	float MechReach29(const FVector& From, float Other) const;
	FString MechInteract29(const FVector& From, float Other = 1e9f);
	FString MechDescribe29(const FVector& From, float Other = 1e9f) const;
	/** a structure's chest held by its mechanic (caged, a ward up): F's words, or empty (WildDoorDescribe); MechBoxHold29 says them and
	 *  returns "held29" (WildDoorInteract, before its lock) */
	FString MechBoxWords29(int64 Key) const;
	FString MechBoxHold29(int64 Key);
	/** OpenWildBox: a chest opened (an escape begins) */
	void MechBoxOpened29(int64 Key);
	/** every wild tick, with TickWildSites12 */
	void TickMech29(float Dt, const FVector& Her);
	// ================================================================================================ the list of 2026-12-17, PR 12 (RDList29k.cpp)
	// the peaks alive (rd.Peaks29; 978 peaks writes the assets): in PeaksBiomes29 ("mountains and peaks", "mountains"), near her and in
	// her view only (a cone of PeaksViewHalf29 either side of the camera's way, within PeaksReach29; none behind her): blowing snow off
	// the ridges, crow flocks circling the crags, a lone soaring bird, mountain goats on the ledges, a pair of wolves, gusts heard
	/** the systems and the meshes: the snow blown off a ridge (a Niagara system), a flock over a crag (NS_Crows_01), the soaring bird (a
	 *  static or skeletal mesh; none: no bird, said once in the log) and its glide clip (a skeletal one's), the gusts' sound set (a key of
	 *  Sounds), the wild animals' kinds (WildFauna) for the goats and the wolves, the biomes by name (the first two are read) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UNiagaraSystem> PeaksSnowFx29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UNiagaraSystem> PeaksCrowsFx29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29", meta = (AllowedClasses = "/Script/Engine.StaticMesh,/Script/Engine.SkeletalMesh")) TObjectPtr<UObject> PeaksEagleMesh29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UAnimationAsset> PeaksEagleAnim29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") FName PeaksGustSet29 = TEXT("Env.Gust29");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") FName PeaksGoatKind29 = TEXT("Goat");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") FName PeaksWolfKind29 = TEXT("Wolf");
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TArray<FString> PeaksBiomes29 = { TEXT("mountains and peaks"), TEXT("mountains") };
	/** the numbers: the view's reach (m) and half angle (degrees), how much wider a live thing may stray before it goes (degrees), the
	 *  share of the peaks' biomes at her place that brings them (they go under 0.6 of it), the ground's cells (m) and how many a worker
	 *  classifies at once; the caps; the snow's and the flocks' least distance from her (m) and scales, the flock's height over its crag's
	 *  top (m); a ledge's or a gentle cell's chance of a herd or a pack, the herd's distances (m); the bird's height over its high ground,
	 *  its circle (m), speed (m/s), bank and its mesh's turn (degrees) and scale; the gusts' wait (s) and volume */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float PeaksReach29 = 400.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float PeaksViewHalf29 = 50.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float PeaksKeepMore29 = 30.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float PeaksShareIn29 = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float PeaksCellM29 = 50.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") int32 PeaksCellBatch29 = 64;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") int32 PeaksSnowMax29 = 4;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") int32 PeaksCrowsMax29 = 2;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float PeaksSnowMinM29 = 25.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float PeaksCrowsMinM29 = 60.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float PeaksSnowScale29 = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float PeaksCrowsScale29 = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float PeaksCrowsUp29 = 18.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float PeaksGoatChance29 = 0.8f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float PeaksWolfChance29 = 0.35f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") FVector2D PeaksHerdM29 = FVector2D(50.f, 320.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float PeaksEagleUp29 = 45.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float PeaksEagleRadius29 = 60.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float PeaksEagleSpeed29 = 14.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float PeaksEagleBank29 = 18.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float PeaksEagleYaw29 = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float PeaksEagleScale29 = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") FVector2D PeaksGustWait29 = FVector2D(6.f, 14.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float PeaksGustVolume29 = 0.8f;
	/** the snow of our own (978 peaks makes the material): plumes of camera-facing puffs streaming off a ridge along the high wind, one
	 *  instanced component of quads (PeaksSnowPuffMesh29: a 100 cm plane facing +Z, the engine's) moved each frame; PeaksSnowMode29 0
	 *  the Niagara system when one is set, else the plumes; 1 the plumes always; 2 the Niagara system only. A plume: PeaksPuffsPerPlume29
	 *  puffs, each living PeaksPuffLife29 s, carried PeaksPuffSpeed29 m/s (at a middling wind; 0.6 to 1.4 times by the sky's), rising
	 *  PeaksPuffRise29 m and spreading PeaksPuffSpread29 m sideways over its life, growing from PeaksPuffSize29.X to .Y m; the material's
	 *  instance data 0 its opacity, its "Light" the daylight. The bird's wingbeats: PeaksEagleFlap29 (a skeletal bird's) two beats
	 *  every PeaksFlapWait29 s, the glide between */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UMaterialInterface> PeaksSnowPuffMaterial29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UStaticMesh> PeaksSnowPuffMesh29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") int32 PeaksSnowMode29 = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") int32 PeaksPuffsPerPlume29 = 14;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float PeaksPuffLife29 = 4.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float PeaksPuffSpeed29 = 7.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float PeaksPuffRise29 = 2.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") float PeaksPuffSpread29 = 5.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") FVector2D PeaksPuffSize29 = FVector2D(2.5f, 9.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") TObjectPtr<UAnimationAsset> PeaksEagleFlap29 = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon|List29") FVector2D PeaksFlapWait29 = FVector2D(9.f, 20.f);
	/** every wild tick (TickWild11): the bird's glide each frame; the rest every 0.5 s (the ground's cells classified on a worker) */
	void TickPeaks29(float Dt, const FVector& Her);
	/** everything laid taken away (rd.Peaks29 0, out of the peaks, WildDropAll) */
	void DropPeaks29(const TCHAR* Why);
	/** tests: "switch|<rd.Peaks29>|<in>|<share>|<biome>", "sys|<use>|<asset or set>|<there>", "view|<eye x>|<y>|<z>|<yaw>|<half>|<reach m>",
	 *  "thing|<kind>|<x>|<y>|<z>|<d m>|<in view>|<live>|<angle from the view's way>" for every snow, crows, goat, wolf and eagle,
	 *  "count|<kind>|<live>|<in view>", "made|<kind>|<n>", "cand|<kind>|<n>" (the last look's candidates in view, before the caps),
	 *  "cells|<kept>|<ridges>|<crags>|<ledges>|<gentle>|<in flight>|<classified>", "gusts|<n>|<next in s>",
	 *  "eagle|<on>|<cx>|<cy>|<cz>|<radius m>|<said none>|<flapping>", "puffs|<plumes>|<instances>|<mode>|<plumes used>" (a plume's
	 *  "thing|snow" line stands at its middle: half its puffs' way downwind) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") TArray<FString> GetPeaks29Lines() const;
	/** tests: a stand on high ground of the peaks within RadiusM of a point (m), its share at least MinShare, gentle under her, high over
	 *  its 60 m round, with the most kinds of the cells (ridges, crags, ledges) within the reach in one view: "ok|<x>|<y>|<h>|<share>|<over
	 *  its round m>|<ridges>|<crags>|<ledges>|<yaw>|<ridges in view>|<crags in view>|<ledges in view>|<looked>", or "none|<looked>" */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List29") FString FindPeaks29Stand(float Xm, float Ym, float RadiusM, float MinShare) const;
	/** a cell of the peaks' ground (PeaksCellM29 a side): its point (m), height (m), the highest within 30 m, the peaks' share, and what
	 *  it is (1 a ridge, 2 a crag, 4 a ledge, 8 gentle ground) */
	struct FRDPeakCell29 { FVector2D P = FVector2D::ZeroVector; float H = 0.f, Top = 0.f, Share = 0.f; uint8 Flags = 0; };
private:
	TMap<FIntPoint, FRDPeakCell29> PeaksCells29;
	TSharedPtr<struct FRDPeaksBatch29, ESPMode::ThreadSafe> PeaksBatch29;          // (the cells a worker classifies: RDList29k.cpp)
	const void* PeaksWorld29 = nullptr;
	UPROPERTY(Transient) TArray<TObjectPtr<class UNiagaraComponent>> PeaksFxPool29;
	TArray<FIntPoint> PeaksFxCell29;
	TArray<uint8> PeaksFxKind29;          // (0 free, 1 snow, 2 crows)
	UPROPERTY(Transient) TObjectPtr<class USceneComponent> PeaksEagleComp29;
	TArray<TWeakObjectPtr<class ARDWildAnimal>> PeaksGoats29, PeaksWolves29;
	FIntPoint PeaksGoatCell29 = FIntPoint(MIN_int32, MIN_int32), PeaksWolfCell29 = FIntPoint(MIN_int32, MIN_int32);
	FVector PeaksGoatAt29 = FVector::ZeroVector, PeaksWolfAt29 = FVector::ZeroVector, PeaksEagleC29 = FVector::ZeroVector;
	TMap<FName, int32> PeaksMade29, PeaksCand29;
	float PeaksClock29 = 0.f, PeaksGustAt29 = -1.f, PeaksShare29 = 0.f, PeaksEagleA29 = 0.f, PeaksEagleR29 = 60.f;
	int32 PeaksGusts29 = 0, PeaksClassified29 = 0, PeaksHerdN29 = 0;
	bool bPeaksIn29 = false, bPeaksLive29 = false, bPeaksEagleOn29 = false, bPeaksEagleSaid29 = false, bPeaksGustSaid29 = false, bPeaksKindSaid29 = false;
	FString PeaksBiomeAt29;
	/** a plume of the snow of our own: its ridge's cell, where it leaves the ridge, when it began, its draw */
	struct FRDPeakPlume29 { FIntPoint Cell = FIntPoint::ZeroValue; FVector Base = FVector::ZeroVector; float Born = 0.f; uint32 Seed = 0; };
	TArray<FRDPeakPlume29> PeaksPlumes29;
	UPROPERTY(Transient) TObjectPtr<class UInstancedStaticMeshComponent> PeaksPuffIsm29;
	UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> PeaksPuffMid29;
	int32 PeaksPuffInst29 = 0;
	float PeaksFlapAt29 = -1.f, PeaksFlapUntil29 = -1.f;
	/** each frame: every plume's puffs placed, facing the camera */
	void TickPeakPuffs29(float Now);
	/** a plume's middle (half its puffs' way downwind, half their rise) */
	FVector PeakPlumeMid29(const FRDPeakPlume29& P) const;
};

/** the list of 2026-12-09, PR 3 (RDList26c.cpp): a town torch's light (tagged by AddTorch, or in a build saved before it by its colour and
 *  flicker); its tag; rd.TorchShadow26; rd.TorchFlicker26 holding its flicker; the switches' stamp; rd.TownLod's gather of a light (a torch
 *  casts by rd.TorchShadow26 alone, its shadow turned off when the switch is) */
bool RDIsTorch26(const class UPointLightComponent* L);
void RDTagTorch26(class UPointLightComponent* L);
bool RDTorchShadow26On();
bool RDTorchFlickerHeld26(const class UPointLightComponent* L);
int32 RDTorchStamp26();
void RDTorchGather26(class UPointLightComponent* L, bool& bShadows);
void RDTorchMega26(class UPointLightComponent* L, bool bCasting);

/** the list of 2026-12-11, PR 8 (RDList27h.cpp): rd.Shove27, rd.TowerFolk27, rd.TowerDoors27 */
bool RDShove27On();
bool RDTowerFolk27On();
bool RDTowerDoors27On();
/** the list of 2026-12-11, PR 9 (RDList27i.cpp): a light whose shadow rd.ThatchFar27 1 sets (rd.TownLod's near rule leaves it alone) */
bool RDThatchFarOwns27(const class UPointLightComponent* L);

/** the list of 2026-12-07, PR 11: the square's gutter's look (rd.Gutter25), from the clutter's laying (RDList24j.cpp) */
void RDGutterLook25(class UHierarchicalInstancedStaticMeshComponent* C);

/** the list of 2026-12-05, PR 11: rd.React24, rd.Barks24 */
bool RDReact24On();
bool RDBarks24On();

/** the list of 2026-12-05, PR 9: rd.Work24 */
bool RDWork24On();
/** the list of 2026-12-05, PR 10: rd.Clutter24, rd.Animals24, rd.SquareSound24 */
bool RDClutter24On();
bool RDAnimals24On();
bool RDSquareLifeSound24On();
/** the list of 2026-12-07, PR 5: rd.Animals25 (the Blender pigeons, dog and cats; 0: list 24's stand-ins), rd.Animals25Shift (the coats'
 *  turn moved on: a test sees every coat) */
bool RDAnimals25On();
int32 RDAnimals25Shift();
/** the list of 2026-12-05, PR 8: rd.Events24 */
bool RDEvents24On();

/** the list of 2026-12-11, PR 4's switches (RDList27d.cpp): rd.KeepDoors27, rd.KeepMap27, rd.KeepTaken27, rd.KeepPlace27; a table's food
 *  taken (by its set's seed and its place in the set, to 10 cm, with rd.KeepTaken27; by its index without) and its key written */
bool RDKeepDoors27On();
bool RDKeepMap27On();
bool RDKeepTaken27On();
bool RDKeepPlace27On();
bool RDFoodTaken27(class URDGameInstance* GI, int32 Seed, int32 Index, const FVector& Local);
void RDFoodTake27(class URDGameInstance* GI, int32 Seed, const FVector& Local);

/** the list of 2026-12-05's switches (RDList24a.cpp) */
bool RDFade24On();
bool RDPadShadow24On();
bool RDBossPort24On();
bool RDOneBoss24On();
/** the list of 2026-12-09, PR 2 (RDList26b.cpp): rd.SetBorders26 (the sets outlined on the dungeon's maps), rd.SetRows26 (the tier panel's rows
 *  labelled by set and tier; 0: the rows of before) */
bool RDSetBorders26On();
bool RDSetRows26On();
/** a body's slots drawn in their masters' faded copies (dynamic instances carrying the slot's own parameters), Fade 1 shown, 0 gone;
 *  the slots that have a faded copy (0: none, nothing changed) */
int32 RDFadeBody24(const TMap<TObjectPtr<UMaterialInterface>, TObjectPtr<UMaterialInterface>>& Masters, USkeletalMeshComponent* Body,
	const TArray<USkeletalMeshComponent*>& Parts, float Fade);
