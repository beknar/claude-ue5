// Brokenspire (docs/brokenspire.txt): the town's building kinds and outdoor things (RDTownPlan.cpp lays them out), and the
// townspeople (ARDTownsfolk: the NPC packs' bodies on their own clips, as the prisoners; no controller). Those with
// functionality (the elder, the scholar, the guard captain) give quests and tell what is happening; the others say a line
// of their own when she speaks to them (F) and turn to her.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RDTypes.h"
#include "RDTown.generated.h"

class ARDDungeonGenerator;
class ARDSection;
class USkeletalMeshComponent;
class UCapsuleComponent;

/** the town's buildings */
/** (Vel Morrath's holy city, 2026-11-06 (RDHoly.cpp): the cathedral at its middle over the catacombs, the monastery) */
/** (Ashenreach's forge city, 2026-11-07 (RDForge.cpp): the besieged foundry at its middle over The War Engine, the guild's
 *  workshops) */
/** the list of 2026-12-03 (item 15): a Heaven building's facing, Style 7 to 15, by its kind and seed (RDList22b.cpp) */
uint8 RDHeavenFacing22(uint8 Kind, uint32 Seed);
enum ERDTownKind : uint8 { TK_Castle, TK_Smithy, TK_Store, TK_Healer, TK_Temple, TK_Storehouse, TK_Tavern, TK_Home, TK_Chapel, TK_Barracks, TK_Witch,
	TK_Cathedral, TK_Monastery, TK_Foundry, TK_Workshop, TK_SluiceHouse, TK_Warehouse,
	/** Kethrys Spire's mage city (the list of 2026-11-08b, RDMage.cpp): the black tower at its middle over its dungeon, the
	 *  libraries, the laboratories, the study rooms, the meditation chambers */
	TK_Spire, TK_Library, TK_Laboratory, TK_Study, TK_Meditation,
	/** Heaven's modern city (the list of 2026-11-08b, RDHeaven.cpp): the research facility at its middle over the fortress, the
	 *  towers, the office blocks, the shops */
	TK_Research, TK_SkyTower, TK_Office, TK_Shop, TK_Count };
/** what stands outdoors, and the services inside the buildings (the counter, the basin, the altar, the stash, the smith's
 *  place by his anvil, the tavern's bar); the holy city's statues, fountain and wayside shrines; the forge city's great anvil,
 *  open forges, ore carts on their rails and the barricade before its foundry */
enum ERDTownSpot : uint8 { TS_Well, TS_Board, TS_Circle, TS_Stall, TS_Still, TS_Mill, TS_Grave, TS_Graveyard, TS_Tower, TS_Gate, TS_Lamp, TS_Tent,
	TS_Counter, TS_Basin, TS_Altar, TS_Stash, TS_Smith, TS_Bar, TS_Statue, TS_Fountain, TS_Shrine, TS_Anvil, TS_Forge, TS_Cart, TS_Barricade,
	TS_Pier, TS_Ship, TS_Boat, TS_Wreck, TS_Body, TS_Gibbet, TS_DockProps,
	/** Kethrys Spire: a rune circle glowing on the ground, a crystal pylon */
	TS_Rune, TS_Crystal,
	/** Heaven: a street light, a traffic light at a crossing, a street's furniture (a bench, a bus stop, a hydrant, a bin: by
	 *  the spot's Bld, a variant) */
	TS_StreetLight, TS_TrafficLight, TS_StreetProp,
	/** the eighth phase: the stable by the gate (a horse to buy, hers called) */
	TS_Stable,
	/** the list of 2026-12-03 (the second), PR 8: before a planned hotel's reception desk (its keeper 2 m behind it, out of F's reach): F
	 *  opens the hotel */
	TS_Hotel23 };

/** the kinds of place a townsperson's round of work is made of (the third list, 2026-11-02): a cooking pot, a spit, a garden,
 *  a pen, a tavern's seat, serving at a tavern's table, chatting (the well, the square), the smithy, the bar, a camp's fire */
/** (the list of 2026-12-05, PR 9: TW_Work24 the squares' places of work, RDList24i.cpp) */
enum ERDTownWorkGroup : uint8 { TW_Pot, TW_Spit, TW_Garden, TW_Pen, TW_Seat, TW_Serve, TW_Chat, TW_Smithy, TW_Bar, TW_Camp, TW_Work24, TW_Count };

inline FString RDTownKindName(uint8 Kind)
{
	static const TCHAR* Names[] = { TEXT("castle"), TEXT("smithy"), TEXT("store"), TEXT("healer"), TEXT("temple"), TEXT("storehouse"), TEXT("tavern"),
	                                TEXT("home"), TEXT("chapel"), TEXT("barracks"), TEXT("witch's hut"), TEXT("cathedral"), TEXT("monastery"), TEXT("foundry"), TEXT("workshop"),
	                                TEXT("sluice house"), TEXT("warehouse"), TEXT("black tower"), TEXT("library"), TEXT("laboratory"),
	                                TEXT("study"), TEXT("meditation chamber"),
	                                TEXT("research facility"), TEXT("skyscraper"), TEXT("office block"), TEXT("shop") };
	return Kind < TK_Count ? FString(Names[Kind]) : FString(TEXT("?"));
}

inline FString RDTownSpotName(uint8 Kind)
{
	static const TCHAR* Names[] = { TEXT("well"), TEXT("board"), TEXT("circle"), TEXT("stall"), TEXT("still"), TEXT("mill"), TEXT("grave"), TEXT("graveyard"),
	                                TEXT("tower"), TEXT("gate"), TEXT("lamp"), TEXT("tent"), TEXT("counter"), TEXT("basin"), TEXT("altar"), TEXT("stash"), TEXT("smith"), TEXT("bar"),
	                                TEXT("statue"), TEXT("fountain"), TEXT("shrine"), TEXT("anvil"), TEXT("forge"), TEXT("cart"), TEXT("barricade"),
	                                TEXT("pier"), TEXT("ship"), TEXT("boat"), TEXT("wreck"), TEXT("body"), TEXT("gibbet"), TEXT("dock props"), TEXT("rune"), TEXT("crystal"),
	                                TEXT("street light"), TEXT("traffic light"), TEXT("street prop"), TEXT("stable"), TEXT("hotel desk") };
	return Kind <= TS_Hotel23 ? FString(Names[Kind]) : FString(TEXT("?"));
}

/** the list of 2026-12-03 (item 8, PR 9: RDList22g.cpp, rd.VillageWork22): a terraced village's villager's round of work, kept on it: its
 *  role, the kinds of place it goes between in turn (Jobs), where it is in its round and what it has done (tests: the generator's
 *  GetVillageWork22); its old post and work, put back when the round is switched off */
struct FRDVillageWork22
{
	bool bHas = false, bOn = false, bFirst = false; bool bFilled22 = false;          // (its round topped up to three kinds of work once the places are there)
	int32 Village = 0;
	/** its role (RDList22g.cpp's roles), the state (0 between jobs, 1 going, 2 at work, 3 home), the kind of place of its job now */
	uint8 Role = 0, State = 0, Job = 255;
	TArray<uint8> Jobs;
	int32 JobI = -1, Spot = -1, Done = 0, Reached = 0, Puts = 0, Blocks = 0, Tries = 0, Hops = 0, HopsLeft = 0;
	/** a bit for each kind of place worked at */
	uint32 Kinds = 0;
	FVector To = FVector::ZeroVector, PlayAt = FVector::ZeroVector;
	float Yaw = 0.f, Until = 0.f, Min = 20.f, Max = 40.f, NextAt = 0.f, BestD = 1e9f, Speed0 = 0.f;
	FName Clip, Prop;
	FVector OldPost = FVector::ZeroVector; float OldYaw = 0.f; FName OldWork, OldProp;
	/** its way's start, the village grid's build it was planned on (planned again when the grid is built again), how long it has waited
	 *  for another villager standing in its way, and how often it waited (tests) */
	FVector From = FVector::ZeroVector; int32 GridBuild = -1, Waits = 0, Booked = 0; float WaitT = 0.f;
	FRandomStream Rs;
};

UCLASS()
class CLAUDE_UE5_API ARDTownsfolk : public AActor
{
	GENERATED_BODY()
public:
	ARDTownsfolk();
	/** the generator's Townsfolk entry it is, its role, name and calling */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon|Brokenspire") int32 Def = -1;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon|Brokenspire") ERDTownRole TownRole = ERDTownRole::Townsfolk;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon|Brokenspire") FString Title;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon|Brokenspire") FString Calling;
	/** where it belongs and how far it wanders from there (0: it stands) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon|Brokenspire") FVector Post = FVector::ZeroVector;
	/** the list of 2026-11-26: a square's stand's keeper: the stand's trade (0-11), else -1 (a plain member: PR #139's review, the trade by
	 *  the keeper's post's nearness gave a store's trader a stand's trade) */
	int32 Stall17 = -1;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon|Brokenspire") float Wander = 0.f;
	/** paths walked (tests) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|Brokenspire") int32 Walks = 0;
	void Init(ARDDungeonGenerator* InGenerator, ARDSection* InSection, int32 InDef, const FVector& InPost, float InYaw, float InWander, uint32 InSeed);
	/** turns to face a point for a while (she spoke to it) */
	void FaceToward(const FVector& P, float Seconds = 6.f);
	/** one of its lines (the first time its first) */
	FString NextLine();
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") bool IsWalking() const { return Path.Num() > 0; }
	USkeletalMeshComponent* GetBody() const { return Body; }
	/** its building (the town's day, 2026-11-02): a keeper works in it, a resident goes in at evening (19 o'clock) and out in
	 *  the morning (half past six); asleep from 22 to 6 when it is inside a building (its torches then burn out) */
	void SetHome(int32 Bld, const FVector& Inside, bool bResident) { HomeBld = Bld; HomeIn = Inside; bResident_ = bResident; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") bool IsSleeping() const { return bSleeping; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") int32 GetHomeBuilding() const { return HomeBld; }
	/** its home's inside point (by the door; the capsule's middle, 92 cm over the floor), zero if it has none */
	const FVector& GetHomeIn() const { return HomeIn; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") bool IsResident() const { return bResident_; }
	/** its round of work (the third list, 2026-11-02: "have a finite state machine that loops between at least 3 activities
	 *  for NPCs and have different timers for each NPC so that they drift between at least 3 different jobs"): the places of
	 *  the section's TownWorks it goes between in turn (-1 a stroll about its post), and its own range of seconds at each.
	 *  The states: none (its old round), going (a tile path to the place), gliding (the last steps straight onto it), working
	 *  (its work's clip, its prop in its hand), strolling. A place someone else has is passed over. */
	void SetJobs(const TArray<int32>& InJobs, float InMin, float InMax);
	const TArray<int32>& GetJobs() const { return Jobs; }
	/** "<state>|<place>|<kind>|<seconds left>|<jobs done>|<kinds done, comma>|<places, comma>|<min s>|<max s>" (tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") FString GetWorkState() const;
	int32 GetWorkAt() const { return WorkAt; }
	bool IsAtWork() const { return Act == 3; }
	/** the clip it plays now (tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") FString GetClipName() const;
	/** out in the wilds (a farmstead's family, the list of 2026-11-08b): no section; it stands at its post at its work (its
	 *  def's work clip of that kind, the prop in its hand), turns to her when she speaks to it, and says its own lines */
	void SetStandWork(FName Kind, FName Prop) { StandWork = Kind; StandProp = Prop; }
	void SetTitle(const FString& InTitle) { Title = InTitle; }
	TArray<FString> OwnLines;
	/** the list of 2026-11-11: one met on the way (the director's): what they give her the first time she speaks to them
	 *  ("Item|min|max|chance" joined by ";", gold); emptied once given */
	FString WildGift;
	int32 WildGiftGold = 0;
	/** tests: whether it was given */
	bool bWildGiven = false;
	/** the list of 2026-11-12's fifth phase: a structure's prisoner (its key in WildKilled once freed, 0 for none) and its cage */
	int64 WildSiteKey = 0;
	TWeakObjectPtr<class UStaticMeshComponent> WildSiteCage;
	/** a quest's person (RDWildQuest12.cpp): the structure's id and its part in the quest ("giver", "leader", ...; none: not one) */
	int32 WildQuestSite = 0;
	FName WildQuestRole;
	/** the list of 2026-11-10's sixth phase: a traveller on the wilds' roads: no section; it walks the points it is given (world, on
	 *  the wild ground) and stands, or sits at its camp's fire (its StandWork) */
	bool bRoadWalker = false;
	TArray<FVector> RoadPath;
	/** the list of 2026-11-22's twenty-second phase: a pedestrian on Heaven's pavements (RDHeaven22.cpp): it walks from one pavement's
	 *  tile to another over the pavements and the zebras only, the generator's NextPavePath22 its next way */
	bool bPave22 = false;
	void TickPave22(float Dt, float Now);
	int32 PaveBlocked22 = 0, PaveFails22 = 0;
	/** a lantern in its hand at night (the town's watch): its light with it */
	void SetLantern(bool bOn);
	void TickRoad(float Dt);
	bool HasLantern() const { return bLanternOn; }
	/** the list of 2026-11-10: its bed (the top of it, its yaw: its foot toward the yaw's way), lain in while asleep */
	void SetBed(const FVector& Top, float Yaw) { BedAt = Top; BedYaw = Yaw; bHasBed = true; }
	/** the list of 2026-11-16's seventh phase (RDList14f.cpp): a farmstead's family member's home in the wilds: outside its farmhouse's
	 *  door (DoorOut, on the ground) and its own place inside (In, on the floor): home at evening (it walks to the door and goes in),
	 *  asleep at night (in its bed if it has one), out to its work in the morning */
	void SetWildFarmHome(const FVector& DoorOut, const FVector& In) { WildDoorOut = DoorOut; WildIn = In; bWildFarm = true; }
	/** the list of 2026-12-17, PR 4 (RDList29c.cpp): the top step of its house's flight (its face), climbed from its door point (zero: none) */
	FVector WildStairTop29 = FVector::ZeroVector;
	/** climbing its own flight (sent up from its foot, until it is in or its evening ends: only then its height is the steps'), and the climbs
	 *  begun this evening (PR #288's review: put in after three that never reached the top) */
	bool bClimb29 = false;
	int32 StairFails29 = 0;
	/** the user's of 2026-11-30 (RDList30.cpp): a wild building's inside lifted Up: its place inside, its bed and (indoors) where it stands
	 *  go up with it, those In takes; how many of them moved */
	int32 Lift30(double Up, TFunctionRef<bool(const FVector&)> In);
	/** a town of empty shells: up there within an emptied building's walls, in the town outside them, whatever put it where it is (its bed
	 *  and the place it lay down from with it); 1 moved up, -1 down, 0 neither */
	int32 Far30Check(class ARDSection* S);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List14") bool IsWildIndoors() const { return bWildIndoors; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") bool IsInBed() const { return bInBed; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") bool HasBed() const { return bHasBed; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") FVector GetBedAt() const { return BedAt; }
	/** the lines it has (its def's and its role's: tests) and how many different it has said */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") int32 GetLinePoolSize();
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") FString GetRoleName() const;
	/** the list of 2026-11-11 (RDList11.cpp): a guard, a militiaman, a soldier or the captain fights a monster that has come
	 *  into its town (an ambush from the wilds after her): it runs at it with its sword drawn (its def's GuardWeapon) and strikes
	 *  (the generator's TownGuardStrikes); the monster may turn on it; beaten down it falls back to its post a while */
	bool IsGuardFighter() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List11") bool IsFighting() const { return GuardFoe.IsValid(); }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List11") AActor* GetGuardFoe() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List11") float GetGuardHealth() const { return GuardHealth; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List11") bool IsSwordDrawn() const;
	/** a monster's blow on it (it fights on until its health is gone, then falls back to its post) */
	void TakeGuardBlow(float Dmg, AActor* From);
	/** tests: fights begun, blows struck, blows landed, the damage done, blows taken */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List11") int32 GuardFights = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List11") int32 GuardStrikes = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List11") int32 GuardHits = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List11") float GuardDamageDone = 0.f;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List11") int32 GuardBlowsTaken = 0;
	/** the list of 2026-11-16's eighth phase (RDList14h.cpp): a person of the wilds (no section) is struck by her and by the monsters,
	 *  runs from what struck it, and dies (its body stays; laid again with its chunk it lies dead by its key in the game's
	 *  WildKilled); a child and a quest's people are struck but never die; a caged captive is behind its bars */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List14") bool CanBeHurt14() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List14") bool IsWildDead14() const { return bWildDead14; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List14") bool IsWildProtected14() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List14") float GetWildHealth14() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List14") bool IsWildFleeing14() const;
	/** a blow on it (true when it killed it) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List14") bool TakeWildHit14(float Dmg, AActor* From);
	/** a monster after it, close: it stands and cowers while the monster is near */
	void ScareWild14(AActor* From);
	/** laid again dead with its chunk */
	void LayWildDead14();
	/** the ninth phase (RDList14i.cpp): turned on her by a lock picked or broken (heard, or seen: bSeen) */
	bool MakeWildHostile14(AActor* Her, bool bSeen);
	void CalmWild14();
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List14") bool IsWildHostile14() const { return bWildHostile14; }
	/** tests: "heard" or "seen", its swings and the blows that reached her */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List14") FString WildTurnedBy14;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List14") int32 WildStrikes14 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List14") int32 WildBlowsLanded14 = 0;
	/** its key in WildKilled when it is laid again with its chunk (-1: never laid again) */
	int64 WildDeadKey14 = -1;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List14") int32 WildHitsTaken14 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List14") int32 WildFlees14 = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List14") FString WildKilledBy14;
	/** the list of 2026-12-03 (item 8, RDList22f.cpp): a village's militiaman at its palisade's gate (Post), the village's middle and its
	 *  ring (cm), its gate and its place there (0: the lantern's at night); it fights what comes within 25 m of its post, or into the village
	 *  within 40 m of it */
	bool bMilitia22 = false;
	FVector2D Militia22Mid = FVector2D::ZeroVector;
	float Militia22Ring = 0.f;
	int32 Militia22Gate = 0, Militia22Slot = 0, Militia22Village = -1;
	/** its arms for the hour: a lantern at night (the first of a pair), its sword otherwise (none while it fights or is dead) */
	void MilitiaArms22();

	/** the list of 2026-12-03 (item 8): its round of work in its village (RDList22g.cpp) */
	FRDVillageWork22 Work22;

	// ---- the list of 2026-12-03b, PR 11 (RDList23k.cpp, rd.KeeperHome23): a Heaven keeper of a shop, a service or a square's kiosk sleeps
	/** in a bed of an apartment, a house or the hotel (its night home: its building, the bed's index in the section's TownBeds, its way's goal
	 *  and the point inside its door), not at its work; away from 19 o'clock until it stands at its post again (its work shut meanwhile); how it
	 *  came back (1 walked, 2 put there, 3 put there as the hour jumped past its walk) and how far from its post, the nights begun and the times it was put inside its night home (tests) */
	bool bNightKeeper23 = false, bAway23 = false, bNightWant23 = false;
	/** Heaven's hotel's innkeeper keeps its desk awake all night (the hotel serves at night) */
	bool bNightDesk23 = false;
	int32 NightBld23 = -1, NightBedI23 = -1, NightFails23 = 0, BackHow23 = 0, Nights23 = 0, NightPuts23 = 0;
	FVector NightIn23 = FVector::ZeroVector, NightDoor23 = FVector::ZeroVector;
	float NightRetryAt23 = 0.f, BackDist23 = -1.f;
	/** its day (TickDay's for a night keeper): true while it walks */
	bool TickNight23(float Now);
	// ---- PR 11 end

	// ---- the list of 2026-12-07, PR 9 (RDList25g.cpp, rd.HotelSleep25): no bed for it in Heaven (a keeper or vendor with no free bed or no Sleep
	// clip, one of the hotel's with no free guest room's bed): it fades away where it stands at 21:00 and comes back faded in at its post at half
	// past six, its work shut meanwhile; 0 here, 2 fading out, 3 gone, 4 fading in; the nights it faded (tests)
	bool bFade25 = false;
	int32 Fade25State = 0, Fades25 = 0;
	bool TickFade25(float Now, float Dt);
	// ---- PR 9 end

	// ---- the list of 2026-12-05, PR 9 (RDList24i.cpp, rd.Work24): a worker of the square (a washerwoman, a butcher, a baker's boy...)
	/** one of the square's workers; one with no home (a beggar, or none to give) walks off the square at dusk and fades, and comes back faded
	 *  in at the morning */
	bool bWork24 = false, bWork24Homeless = false;
	/** 0 at work, 1 walking off, 2 fading out, 3 gone, 4 fading in (tests) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List24") int32 Work24Away = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List24") float Work24Fade = 1.f;
	/** the list of 2026-12-24 (RDList31a.cpp, rd.NightGone31): faded out and gone for the night: no other rule shows it */
	bool GoneForNight31() const;
	/** times it left and came back (tests) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List24") int32 Work24Lefts = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List24") int32 Work24Backs = 0;
	/** steps it took through what stopped it on its way (tests) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List24") int32 Work24Pushes = 0;
	FVector Work24Edge = FVector::ZeroVector;
	/** its walking speed while it runs to a place (the speed it had, -1 none) */
	float Work24Speed0 = -1.f;
	/** its slots' own materials before a fade (put back once it has faded in) */
	TArray<TPair<TWeakObjectPtr<class UMeshComponent>, TPair<int32, TWeakObjectPtr<UMaterialInterface>>>> Work24Mats;
	/** its day as a worker with no home (true while it took the frame) */
	bool TickWork24Day(float Now, float Dt);
	/** tests: its body (the clip is read from it), the thing in its hand (none: nullptr) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") USkeletalMeshComponent* GetBody24() const { return Body; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") UStaticMeshComponent* GetProp24() const { return PropComp; }
	/** tests: the clip its body plays, read from the body's single node (not the actor's own record) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") FString GetMeshClip24() const;
	/** tests: its place of work now (-1 none) and whether it is at it */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") int32 GetWorkAt24() const { return WorkAt; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") bool IsAtWork24() const { return Act == 3; }
	// ---- PR 9 end

	// ---- the list of 2026-12-05, PR 11 (RDList24k.cpp, rd.React24): on the square, reacting to her. The square's crowd (ARDCrowd24) decides
	// (a few numbers set: no FSM); its own tick carries them out: a short step off her path then its way again, a stagger when she ran into it
	// (its Hit clip, else a lean), a child after her then running off; the line it mutters over its head
	struct FRDReact24
	{
		bool bActive = false;
		/** the side step: until, its way (unit), where it stood before (it walks back there when it had nowhere to go), begun */
		float StepUntil = 0.f; FVector StepDir = FVector::ZeroVector, StepFrom = FVector::ZeroVector; bool bStepping = false;
		/** the stagger: until, no other until, pushed away along, begun (its Hit clip played, or leaning) */
		float BumpUntil = 0.f, BumpLen = 0.8f, BumpCool = 0.f; FVector BumpAway = FVector::ZeroVector; bool bBumping = false, bLean = false;
		/** a child after her until, then running off until */
		float ChaseUntil = 0.f, RunOffUntil = 0.f; bool bChasing = false;
		/** the line over its head until; its voice (255 not read) */
		float SaidUntil = 0.f; FString Said;
		TWeakObjectPtr<class UTextRenderComponent> Text;
		uint8 Gender = 255;
		/** its head's turn now (degrees) and wanted */
		float Head = 0.f, HeadWant = 0.f;
		/** tests */
		int32 Steps = 0, Bumps = 0, Chases = 0;
	};
	FRDReact24 React24;
	/** what the crowd set carried out (true while it takes the frame) */
	bool TickReact24(float Dt, float Now);
	friend class ARDCrowd24;
	// ---- the list of 2026-12-07, PR 3 (RDList25c.cpp): stepped at its interval by the significance manager, the time passed walked in steps
	/** its steps for Dt of the engine's tick or a heartbeat (the time since its last step, walked in steps when the significance manager
	 *  slowed it; rd.SigFolk25 0: one step of Dt as before) */
	void TickSig25(float Dt, bool bBeat);
	/** managed by the significance manager (a townsperson of a town: its catch-up steps are taken only then) */
	bool bSig25 = false;
	/** the game time of its last step (-1 none yet); its engine ticks and heartbeats counted (tests) */
	double SigLastT25 = -1.0;
	int32 SigTicks25 = 0, SigBeats25 = 0, SigSubSteps25 = 0;
	/** the game time its last walk ended, counted inside its steps (a heartbeat's catch-up ends a walk part way through the time it makes up) */
	double SigArriveAt25 = -1.0;

	// ---- the list of 2026-12-07, PR 4 (RDList25d.cpp, rd.Avoid25, rd.Unstick25): a walker turns its step round the walkers near it and steps
	// aside when it is held
	/** its walk's headway: where it last made 25 cm of it and when (held: the time since), the walk's last frame; the longest held this walk
	 *  and ever (tests); the times it stepped aside; the frames its step was turned; its velocity (the others' avoidance reads it) */
	FVector Prog25At = FVector::ZeroVector; float Prog25T = 0.f, Walk25T = -100.f, Held25Max = 0.f, Held25Ever = 0.f;
	int32 Unsticks25 = 0, Turned25 = 0, Asides25InRow = 0;
	FVector Vel25 = FVector::ZeroVector, Last25At = FVector::ZeroVector, Avoid25V = FVector::ZeroVector;
	/** stepping aside: the point, since when, what it passes through on the way there (the walkers it stood in, a part it started inside) */
	bool bAside25 = false; FVector Aside25At = FVector::ZeroVector; float Aside25T = 0.f;
	TArray<TWeakObjectPtr<class UPrimitiveComponent>> Aside25Ignore;
	/** a test's forced walk (884 stuck25): its goal, when it was forced and reached it (-1 not yet); it stands there once it is */
	bool bForced25 = false; FVector Goal25 = FVector::ZeroVector; float Reached25 = -1.f, Forced25T = 0.f, Forced25Plan = 0.f;
	/** its step turned round the walkers near it, its headway kept; true: it took the frame (it stepped aside) */
	bool Steer25(const FVector& L, const FVector& D, FVector& Step, float Dt, float Now);
	/** why it is held now (what blocked it, what it started inside, the avoidance standing it), logged with each step aside; since when
	 *  the avoidance has stood it (-1 not standing); door waits (not counted as held) and plans made again with nothing near (tests) */
	FString Why25; float Stand25T = -1.f; int32 DoorWaits25 = 0, Replans25 = 0;
	/** the crowd's and the square's actors its capsule passes when it moves (their capsules are hers to meet: F25b's scribe and Brother Kelm
	 *  were stopped by a crowd member's capsule their avoidance walked round) */
	TWeakObjectPtr<AActor> Ign25Crowd, Ign25Square;
	/** a frame waiting on a door that is opening: its held clock stopped */
	void DoorWait25(float Now);
	/** its step blocked: by a walker or her it waits on its way (true), started inside something it steps aside; else false (the old rule) */
	bool Blocked25(const struct FHitResult& Hit, float Now);
	bool StepAside25(float Now, const FString& Why);
	void EndAside25();
	/** a forced walker's frame once its path is done (true: it took the frame) */
	bool Forced25Tick(float Now);
	bool ForceWalk25(const FVector& To);
	void EndForced25();
	float Held25Now(float Now) const { return Now - Walk25T < 0.5f ? Now - Prog25T : 0.f; }
	int32 PathNum25() const { return Path.Num(); }
protected:
	virtual void Tick(float Dt) override;
private:
	/** one step of its day (the tick's body; the list of 2026-12-07, PR 3: TickSig25 calls it once, or a few times for the time passed) */
	void TickStep25(float Dt);
	/** true when the fight took the frame */
	bool TickGuardFight(float Dt, float Now);
	/** the eighth phase: true when its death or its flight took the frame */
	bool TickWild14(float Dt, float Now);
	void RunFrom14(AActor* From, float Now, float Seconds);
	void InterruptLife14();
	/** a step over the ground its way, or as near it as a wall lets it (false: walled in) */
	bool StepOnGround14(const FVector& Dir, float Speed, float Dt);
	bool TickHostile14(float Dt, float Now);
	/** the list of 2026-12-03: a militiaman's fight and its way back to its post (true when it took the frame) */
	bool TickMilitia22(float Dt, float Now);
	class ARDMonster* FindMilitiaFoe22(float Now) const;
	void ShowGuardSword22(bool bShow);
	float Militia22Stuck = 0.f;
	/** its way's progress (PR 8's review: a slide along the logs counted as moving): the shortest way left so far and when it was last
	 *  shortened by 50 cm; reset when its goal changes (Militia22GoalKind: 0 none, 1 its post, 2 a foe) */
	double Militia22Best = 1e18; float Militia22BestAt = 0.f; int32 Militia22GoalKind = 0;
	/** a traveller held at a shut palisade gate since (s; -1 none: RDWild10.cpp's TickRoad) */
	float Gate22WaitSince = -1.f;
	/** the militiaman's next step toward Goal round its village's ring (through an open gate); returns -1 when there is no way (it goes to
	 *  its side of its gate and waits there), else its way's kind (0 straight, 1 through a gate); bNoProgress: its way left not shortened
	 *  by 50 cm in the last Patience seconds; bMoved: it stepped */
	int32 Militia22StepTo(const FVector& Goal, int32 Kind, float Sp, float Dt, float Now, float Patience, bool& bNoProgress, bool& bMoved);
	bool bWildHostile14 = false, bWildSwingHit14 = false;
	float WildSwingT14 = -1.f, WildSwingLen14 = 1.f, WildSwingHit14 = 0.5f, WildNextSwing14 = 0.f, WildBlow14 = 6.f;
	TWeakObjectPtr<AActor> WildFoe14;
	float WildHiddenSince14 = -1.f;
	TArray<FVector> WildPreRoad14; FName WildPreStand14; FVector WildPreAt14 = FVector::ZeroVector;
	void PlayDie14(bool bAtEnd);
	bool bWildDead14 = false, bWildDieClip14 = false, bWildLaidDead14 = false;
	float WildHealth14 = -1.f, WildDeadAt14 = -100.f, WildFleeUntil14 = -100.f, WildHitUntil14 = -100.f, WildCowerUntil14 = -100.f;
	TWeakObjectPtr<AActor> WildFleeFrom14;
	FVector WildFleeAt14 = FVector::ZeroVector;
	void EndGuardFight(float Now, bool bBeaten);
	class ARDMonster* FindGuardFoe() const;
	TWeakObjectPtr<class ARDMonster> GuardFoe;
	TArray<FVector> GuardPath;
	float GuardScanAt = 0.f, GuardSwingT = -1.f, GuardSwingLen = 0.f, GuardSwingHit = 0.f, GuardReadyAt = 0.f, GuardHealth = -1.f, GuardRestUntil = -100.f, GuardRepathAt = 0.f, GuardStuck = 0.f;
	int32 GuardSwingK = 0;
	bool bGuardHitDone = false, bGuardEngaged = false;
	UPROPERTY(Transient) TObjectPtr<class UStaticMeshComponent> GuardSword;
	TArray<int32> Jobs;
	FName StandWork, StandProp;
	int32 JobI = -1, WorkAt = -1, GoFails = 0, JobsDone = 0;
	float WorkUntil = 0.f, JobMin = 20.f, JobMax = 40.f;
	/** 0 none, 1 going, 2 gliding, 3 working, 4 strolling */
	uint8 Act = 0;
	TSet<FString> KindsDone;
	FVector GlideTo = FVector::ZeroVector;
	UPROPERTY(Transient) TObjectPtr<class UStaticMeshComponent> PropComp;
	UPROPERTY(Transient) TObjectPtr<UAnimationAsset> CurAnim;
	float CurRate = 1.f;
	void PlayAnim(UAnimationAsset* A, float Rate);
	void NextJob(float Now);
	void BeginWork(float Now);
	void EndWork();
	void SetProp(FName Prop);
	UAnimationAsset* WorkClip(FName Kind) const;
	/** the work's kind and whether it carries a tray on the way (serving) */
	FName WorkKind() const;
	/** true when the round of work took the frame */
	bool TickWork(float Now, float Dt);
	UPROPERTY() TObjectPtr<UCapsuleComponent> Capsule;
	UPROPERTY() TObjectPtr<USkeletalMeshComponent> Body;
	UPROPERTY(Transient) TObjectPtr<ARDDungeonGenerator> Gen;
	UPROPERTY(Transient) TObjectPtr<ARDSection> Section;
	UPROPERTY(Transient) TObjectPtr<UAnimationAsset> IdleAnim;
	UPROPERTY(Transient) TObjectPtr<UAnimationAsset> WalkAnim;
	TArray<FVector> Path;
	FRandomStream R;
	float Speed = 110.f, ClipSpeed = 150.f, NextTrip = 0.f, FaceUntil = -100.f, HomeYaw = 0.f, HalfHeight = 90.f;
	FVector FaceAt = FVector::ZeroVector;
	int32 LinesSaid = 0, NoPathTrips = 0;
	bool bWalkClip = false;
	/** its height over the ground where the ground is level (the list of 2026-11-04: the open ground rises and falls) */
	float FloorZ0 = -1e9f;
	void SetClip(bool bWalk);
	int32 HomeBld = -1;
	FVector HomeIn = FVector::ZeroVector;
	bool bResident_ = false, bWentHome = false, bSleeping = false, bLanternOn = false;
	UPROPERTY(Transient) TObjectPtr<class UPointLightComponent> LanternLight;
	/** the list of 2026-11-10: a walk home stopped on the way (another at the door, a door) is tried again every 3 s, the
	 *  fourth time it is put inside */
	float HomeRetryAt = 0.f; int32 HomeFails = 0;
	FVector WildDoorOut = FVector::ZeroVector, WildIn = FVector::ZeroVector; bool bWildFarm = false, bWildIndoors = false;
	bool TickWildFarmDay(float Now);
	FVector BedAt = FVector::ZeroVector, PreBed = FVector::ZeroVector; float BedYaw = 0.f; bool bHasBed = false, bInBed = false;
	/** its lines' pool (made the first time) and the bag drawn from without a repeat until it is empty */
	TArray<FString> LinePool; TArray<int32> LineBag; bool bPoolMade = false;
	/** the own lines the pool was made from (a farmstead's are set after it is made: a change makes it again) and the line said last */
	TArray<FString> PoolOwn; int32 LastSaid = -1;
	void MakeLinePool();
	/** the town's hour's part of its day: in or out, asleep or awake; true while it walks to where its hour wants it */
	bool TickDay(float Now);
	friend class ARDDungeonGenerator;
};

/** a farm animal in its pen (the third list, 2026-11-02): the generator's TownAnimals mesh on its own clips (no controller):
 *  it stands, grazes and walks to another place in the pen in turn, each for a while of its own; kept inside its pen */
UCLASS()
class CLAUDE_UE5_API ARDTownAnimal : public AActor
{
	GENERATED_BODY()
public:
	ARDTownAnimal();
	void Init(ARDDungeonGenerator* InGenerator, int32 InDef, int32 InPen, const FVector& InPenAt, const FVector2D& InPenHalf, uint32 InSeed);
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon|Brokenspire") int32 Def = -1;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon|Brokenspire") int32 Pen = -1;
	/** 0 standing, 1 grazing, 2 walking; the changes of state so far (tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") int32 GetState() const { return State; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") int32 GetChanges() const { return Changes; }
	USkeletalMeshComponent* GetBody() const { return Body; }
	/** out in the wilds (a farmstead's paddock, the list of 2026-11-08b): it keeps to the wild ground's height as it walks, and
	 *  the paddock is turned PenYaw degrees (its half sizes along and across that way) */
	bool bWildGround = false;
	float PenYaw = 0.f;
	/** the ground's height (cm) over the pen, read once when the farm is made (GroundN x GroundN points GroundStep apart from
	 *  GroundO): read as it walks (PR #30's review: the world's whole height every frame for every animal) */
	TArray<float> GroundGrid;
	FVector2D GroundO = FVector2D::ZeroVector;
	float GroundStep = 100.f;
	int32 GroundN = 0;
	float GroundZAt(const FVector& P) const;
	/** the list of 2026-11-10: loose in the town (no pen): it runs from her when she comes within FleeCm, within its round */
	bool bLoose = false;
	float FleeCm = 260.f;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Brokenspire") int32 GetFlees() const { return Flees; }
	/** the list of 2026-11-16's seventh phase (RDList14g.cpp): a farmstead's animal can be struck and killed (its def's Health),
	 *  falls on its side and leaves its things; its key in the game's WildKilled keeps it dead when its farm is laid again */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List14") bool TakeHit14(float Dmg, FVector From);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List14") float GetHealth14() const { return Health14; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List14") bool IsDead14() const { return bDead14; }
	FVector BodyCenter14() const;
	float BodyRadius14() const;
	bool CanBeHurt14() const;
	int64 FarmKey14 = -1;
	float Health14 = 0.f, DeadAt14 = 0.f, FallYaw14 = 90.f; bool bDead14 = false;
	/** the list of 2026-11-20 (item 1, RDList15e.cpp): its body among its pen's a box on the ground, its half length along its facing
	 *  and half width across (its def's HalfSize: PR #98's review, a round body of their mean let two cows meet end to end); its pen's
	 *  key; its pen-mates kept apart */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") FVector2D GetHalfSize15() const;
	FVector2D Half15 = FVector2D(50.f, 50.f); FIntPoint PenKey15 = FIntPoint(MAX_int32, MAX_int32);
	void Register15();
	/** pushed apart from the mates it stands in; true when a step to At would take it into one */
	void Apart15(float Dt);
	bool Crowded15(const FVector& At, float Yaw) const { return MinGap15(At, Yaw) < 0.f; }
	/** the least gap between its box at At, turned Yaw, and its living mates' (negative: into one) */
	float MinGap15(const FVector& At, float Yaw) const;
	FVector FreeSpot15(FRandomStream& Rs, const FVector2D& H) const;
protected:
	virtual void Tick(float Dt) override;
private:
	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<USkeletalMeshComponent> Body;
	UPROPERTY() TObjectPtr<class UBoxComponent> Collider;
	UPROPERTY(Transient) TObjectPtr<ARDDungeonGenerator> Gen;
	FRandomStream R;
	FVector PenAt = FVector::ZeroVector, To = FVector::ZeroVector;
	FVector2D PenHalf = FVector2D(200.f, 200.f);
	int32 State = 0, Changes = 0, Flees = 0;
	float Until = 0.f, Speed = 40.f, NextFleeCheck = 0.f, FleeUntil = -1.f;
	void SetState(int32 S, float Now);
	void TickDead14(float Now);
	};
