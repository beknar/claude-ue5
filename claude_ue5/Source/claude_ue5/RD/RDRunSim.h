// The list of 2026-12-28, PR 9: a whole dungeon played with nothing drawn, by a pilot over autoplay (RDRunSim.cpp's head says how it is asked for).
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "RD/RDWild.h"
#include "RDRunSim.generated.h"

class ARDDungeonGenerator;
class ARDSection;
class ARDMonster;
class URDCombatComponent;
class APawn;
class FJsonObject;

/** seconds, for what the game times by the real clock (the Rogue's thousand cuts hold time slowed for 0.45 s of it): the platform's, or in a
 *  simulated run the steps it has played, so that a slower machine does not play another fight */
double RDRunSimClock();

/** a game started with -RDRun=<json> plays the dungeon through and writes a line of json an event. Made only when the switch is there. */
UCLASS()
class CLAUDE_UE5_API URDRunSim : public UTickableWorldSubsystem
{
	GENERATED_BODY()
public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Tick(float Dt) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(URDRunSim, STATGROUP_Tickables); }

private:
	/** where she is going and what for (ERDRunGoal); Left: the seconds it may still take, not counted in a fight */
	struct FGoal
	{
		int32 Kind = 0; FIntPoint Sec = FIntPoint::ZeroValue; int32 Idx = -1; FVector At = FVector::ZeroVector, Then = FVector::ZeroVector; FString Key;
		FIntPoint To = FIntPoint::ZeroValue; FName Station; TWeakObjectPtr<ARDMonster> Prey;
		float Cost = 0.f, Weight = 1.f; double Left = 0.0, Repath = 0.0, NextTry = 0.0; int32 Tries = 0, Stuck = 0;
	};
	struct FAside { double Until = 0.0; int32 Times = 0; };
	struct FFight
	{
		bool bOn = false, bBoss = false; double Ally0 = 0.0, T0 = 0.0, Last = 0.0, LastBlow = -1e9; float Hp0 = 0.f, Dealt0 = 0.f, Taken0 = 0.f; int32 Kills0 = 0, Att0 = 0, Hit0 = 0, Took0 = 0;
		TSet<FString> Foes; TMap<FString, double> Dealt, Taken, Weapon; FIntPoint Sec = FIntPoint::ZeroValue; int32 Room = -1;
	};
	struct FWeaponTally { double Damage = 0.0; int32 Attacks = 0; };

	bool ReadList();
	void Write(const FString& Line);
	void ShutWays();
	void WatchNan();
	void Emit(const TCHAR* Event, const TSharedRef<FJsonObject>& O, bool bLog = false);
	/** the dungeon as she comes to it, a set of rooms once ("map"), and her way in it, a point a second ("trail"): what dashboard.py draws */
	void SayMaps();
	void SaySources();
	void SayTrail(double Now, const FVector& L);
	TSet<FIntPoint> MapsSaid; TArray<int32> Trail; FVector TrailAt = FVector(1e9); double NextTrail = 0.0;
	void Next(int32 To, float Wait);
	void Finish(const FString& Why, bool bPlayed);
	void EndRun(const FString& Reason);
	void Feature(const TCHAR* Group, const FString& Name);
	void ListFeatures();

	void Play(double Now, float Dt);
	void Watch(double Now);
	void WatchFight(double Now);
	void EndFight(double Now, bool bFell);
	void WatchThings(bool bSay);
	void WatchCounts();
	void Upkeep(double Now);
	void Mend();
	void Aids(double Now);
	void Steer(double Now, float Dt);
	void PickGoal(double Now);
	bool LocalGoals(double Now, ARDSection* S, bool bWork, const FIntVector& Need);
	void Travel(double Now, ARDSection* S, FIntPoint Want);
	bool WorkGoal(double Now, ARDSection* S, const FVector& L);
	bool PathTo(ARDSection* S, const FVector& L, const FGoal& Gl, TArray<FVector>& Out) const;
	bool Take(double Now, const FGoal& Gl, const TArray<FVector>& P);
	void Drop(double Now, const TCHAR* Why, double AsideFor);
	bool IsAside(const FString& Key, double Now) const;
	bool Lacks(int32 Tier, FIntVector& Need) const;
	float SectionLeft(FIntPoint Sec, const FIntVector& Need) const;
	int32 PadWay(double Now, FIntPoint From, FIntPoint Want, int32& OutTier) const;
	FName TeleportRing() const;
	void Rescue(double Now, const FString& Why, const FVector* At = nullptr, bool bExact = false);
	bool Snag(double Now, ARDSection* S, const FVector& L);
	struct FSnag { FVector At = FVector::ZeroVector; int32 Times = 0; };
	TArray<FSnag> Snags;          // (where autoplay gave a way up, and how often)
	FIntVector ProgressWas = FIntVector(-1); double ProgressT = 0.0, GainT = 0.0; bool bCarry = false;          // (what the tier had when it last grew)
	bool FoeNear(float Reach) const;
	bool LeadsOut(const ARDSection* S, const FVector& At) const;
	TArray<FVector> LeadTiles(const ARDSection* S, const FVector& At) const;
	bool Fits(const FVector& Floor, float Low, FString* By = nullptr) const;
	bool ClearTo(const FVector& L, const FVector& To) const;          // (straight on from where she stands to a point, room for her all the way)
	TOptional<FVector2D> StartAt;          // ("start_at": [x, y]: begun there, a place of an earlier run tried again)
	bool WalkOut(ARDSection* S, const FVector& L, float Low, TArray<FVector>& Out, TMap<FString, int32>& By) const;
	void LeavePocket(double Now, ARDSection* S, const FVector& L);

	TArray<TPair<FName, FVector>> StationsOf(const ARDSection* S) const;
	int32 WantLine(const TArray<FString>& P) const;
	int32 BestLine(FName Station, TArray<FString>& OutLine);
	void CraftTick(double Now);
	void CloseCraft();
	void CraftMode(double Now);
	void CraftStations();
	void CraftOne(int32 Recipe, bool bGranted);
	bool TryUse(FName Item, FString& Why, FString& How);

	/** one thing tried: weapon, spell, scroll, ring, armour, shield, slash, item, socket, ability; plain: nothing */
	struct FTrial { FString Group; FName Name; int32 Tier = 0; };
	void TrialList();
	int32 BaseWeapon() const;
	bool TrialGive(const FTrial& T, FString& Says);
	void TrialMode(double Now);

	// ---- what was asked
	FString OutFile, Commit, Mode = TEXT("run"), Map;
	FName Hero;
	int32 Seed = 1, Difficulty = 1, TopTier = 99, DeathCap = 40, OpenTiers = 0;
	float FixedDt = 1.f / 30.f, TierShare = 0.5f;
	double TierMinutes = 240.0, WallMinutes = 0.0;
	bool bKeep = false, bFinalNow = false;
	FIntPoint BossBand = FIntPoint(-1, -1);
	TArray<TPair<FName, int32>> Kit;
	float TrialSecs = 8.f;
	int32 TrialPack = 3;
	TArray<FString> TrialOnly;
	FName TrialFoe;

	// ---- how far it is
	int32 Stage = -1;
	double Until = 0.0, StageWall = 0.0, StartWall = 0.0, RunT0 = 0.0, LastNow = 0.0;
	int64 Frames = 0;
	bool bFinished = false;
	TWeakObjectPtr<ARDDungeonGenerator> Gen;
	TWeakObjectPtr<APawn> Her;
	TWeakObjectPtr<URDCombatComponent> Cb;
	FRandomStream R;

	int32 Open = 1, TierDeaths = 0, AllDeaths = 0, Rescues = 0, TierRescues = 0, Rounds = 0;
	double TierT0 = 0.0, NextSecond = 0.0, NextHalf = 0.0, NextAid = 0.0, NextGoal = 0.0, NextAt = 0.0, NextStation = 0.0, NextUpkeep = 0.0, NextToken = 0.0;
	bool bWasDead = false, bBossSaid = false, bRepath = true, bWasFoe = false;
	FGoal Goal;
	TMap<FString, FAside> Aside;
	TSet<FIntVector> RoomsIn;
	TSet<FString> BossesDown, Crafted, CraftFailed, TrapsTried;
	TMap<FString, int32> BossDeaths;
	TMap<FIntPoint, int32> SetDeaths;
	FString BossFought;
	TMap<FName, int32> Things;
	TMap<FString, int32> Counts;
	TSet<FName> NoWear, ReadOnce, BossDrunk;
	int32 HerPiles = 0, NoWays = 0, PocketTries = 0;
	TArray<FString> NoWayKeys;
	TSet<FString> NanSaid;
	double NextNan = 0.0, NextCould = 0.0, OwnWall = 0.0;
	TMap<FString, int32> CouldMake;
	bool bStation = false;
	FName StationWanted;
	FVector StationAt = FVector::ZeroVector;
	FIntPoint StationSec = FIntPoint::ZeroValue;

	FFight Fight;
	FString LastWeapon;
	double LastSeen = 0.0, RestT = -1e9;
	float PrevDealt = 0.f; int32 PrevAttacks = 0, PrevUsed = 0;
	TMap<FString, double> AllDealt, AllTaken;
	TMap<FString, FWeaponTally> AllWeapons;
	TMap<FString, int32> AllCrafts;
	TMap<FString, TArray<FString>> HasFeatures, UsedFeatures;

	double BlockUntil = 0.0, NextBlock = 0.0, NextSecondary = 0.0, NextScroll = 0.0, RestUntil = 0.0, HoldUntil = 0.0;
	FVector MovedAt = FVector::ZeroVector, LastRescueAt = FVector::ZeroVector;
	double MovedT = 0.0, LastRescueT = -1e9, NoSectionT = 0.0;
	int32 RescueRow = 0, FoeRow = 0;
	TWeakObjectPtr<ARDMonster> FoeWatched;
	double FoeT = 0.0, FoeGainT = 0.0; float FoeDealt = 0.f, FoeHp = 0.f, FoeGain = 0.f;

	bool bCrafting = false;
	FName CraftAt;
	int32 CraftActs = 0;
	double NextCraft = 0.0;
	int32 CraftPass = 0, CraftI = 0, CraftWait = 0;
	int32 Made[2] = { 0, 0 }, Tried[2] = { 0, 0 };
	TSet<FName> StationsHere;
	TArray<FRDWeaponDef> StartWeapons;

	TArray<FTrial> Trials;
	int32 TrialI = 0, TrialStep = 0, TrialWith = -1, TrialAtt0 = 0, TrialHit0 = 0, TrialTook0 = 0;
	double TrialAlly0 = 0.0, TrialWait = 0.0, TrialT0 = 0.0, TrialNextUse = 0.0;
	float TrialGain = 0.f, TrialGainMana = 0.f, TrialDealt0 = 0.f, TrialTaken0 = 0.f, TrialHp0 = 0.f, TrialSpent = 0.f, PrevMana = 0.f;
	bool TrialOk = false, TrialUse = false, TrialUsed = false, TrialFell = false;
	FString TrialSays;
	TMap<FString, double> TrialTypes;

	// ---- PR 10b: gathering out in the wilds ("mode": "wild", RDRunWild.cpp)
	bool IsWildRun() const { return Mode == TEXT("wild"); }
	/** a thing or a place she goes to (ERDWildGoal); Src: its name in the tallies; Left: the seconds it may still take, not counted in a fight */
	struct FWildGoal
	{
		int32 Kind = 0, Door = -1, Tries = 0, Stuck = 0; FString Key, Src, Place; FVector At = FVector::ZeroVector; float Near = 0.f; double Left = 0.0, NextTry = 0.0, NextWay = 0.0;
		TWeakObjectPtr<AActor> Thing; TWeakObjectPtr<class ARDWildChunk> Chunk; FName Station;
	};
	void ReadWild(const TSharedRef<FJsonObject>& O);
	const TArray<struct FRDWildPlace>& WildCell(int32 Of, FIntPoint C);
	float WildWorth(const struct FRDWildPlace& P, FString& Src) const;
	bool WildInLand(const FVector2D& P) const;
	bool WildSeek(FVector2D& At);
	bool WildBegin(FString& Why);
	int32 WildTierHere() const;
	void WildWhere(const TSharedRef<FJsonObject>& O, const FVector& L) const;
	void WildStart(const TSharedRef<FJsonObject>& O) const;
	bool WildMove(double Now, const FString& Why, const FVector2D* To = nullptr);
	void WildLanded(double Now);
	void WildFound(const TMap<FName, int32>& Got, const TSharedRef<FJsonObject>& O);
	void WildFrom(const FString& Src, double Now);
	FString WildPileSrc(const class ARDLootPile* P) const;
	void WildWatch(double Now);
	void WildEnd();
	void WildPlay(double Now, float Dt);
	void WildDrop(double Now, const TCHAR* Why, double AsideFor);
	void WildRescue(double Now, const FString& Why, const FVector* At);
	bool WildGroundIn(const FVector& P) const;
	bool WildClear(const FVector& From, const FVector& Dir, float Far) const;
	bool WildPath(const FVector& L, const FVector& To, TArray<FVector>& Out, double& Left) const;
	void WildIndoors(const FVector& To, const FVector& L, TArray<FVector>& Out) const;
	void WildSteer(double Now, float Dt);
	bool WildDoorAhead(double Now, const FVector& L, const FVector& Dir);
	void WildPick(double Now, const FVector& L);
	FString WildPress(double Now, const FVector& L, const FString& Src);
	void WildWork(double Now, const FVector& L);
	void WildCraft(double Now, FName Station);
	void WildHunt(double Now, const FVector& L);
	bool WildToTown(double Now);
	void WildTowns(double Now);
	// (shared with the dungeon's pilot, RDRunSim.cpp)
	void WatchDeath(double Now, const FVector& L, FIntPoint Sc);
	void WatchFoe(double Now, ARDMonster* Foe, const FVector& L);
	bool RestForMana(double Now, const FVector& L);

	int32 WildLand = 1, WildBiomeIx = -1; FString WildBiome; double WildMinutes = 60.0; bool bWildSteal = false, bWildTowns = true;
	FWildGoal WGoal;
	TMap<FIntVector, TArray<FRDWildPlace>> WildCells;          // (the world's lists asked once a cell: x, y, 0 points of interest, 1 scenery, 2 structures, 3 places)
	TArray<FVector2D> WildSpots, WildWas; TSet<FString> WildDone;
	TMap<FString, TMap<FString, int32>> WildGot;          // (item -> from what -> how many)
	TMap<FString, int32> WildVisits, WildMissed, WildPressed, WildBoxes, WildSecs;
	FString WildSrc, WildPlace, WildNear, WildStPut; FVector WildPlaceAt = FVector::ZeroVector, WildLast = FVector::ZeroVector, WildFellAt = FVector::ZeroVector; FVector2D WildBackTo = FVector2D::ZeroVector;
	double WildT0 = 0.0, WildSrcT = -1e9, WildGainT = 0.0, WildWalked = 0.0, WildLowT = 0.0, WildNoneT = 0.0, WildDetour = 0.0, WildHold = 0.0, WildNextLook = 0.0, WildDoorT = 0.0, WildWait = 0.0, WildNextTown = 1e18, WildTownT = 0.0, WildStT = 0.0;
	int32 WildFinds = 0, WildF = 0, WildMoves = 0, WildDry = 0, WildOpened = 0, WildKnown = 0, WildBack = 0, WildTown = 0; float WildSide = 1.f;
	TArray<TPair<FName, FVector>> WildSt;          // (the town's stations still to be used)
};

/** the run's json as the command line gives it (-RDRunB64= or -RDRun=<file>); false: none */
bool RDRunText(FString& Text);
/** the world's seed of a wild run (0: this game is none) */
int32 RDRunWildSeed();
