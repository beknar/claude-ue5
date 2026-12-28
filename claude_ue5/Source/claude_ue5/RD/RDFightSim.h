#pragma once
// The user's of 2026-12-28: fights set from the command line, for headless runs (RDFightSim.cpp).
#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "RDFightSim.generated.h"

class ARDDungeonGenerator;
class ARDMonster;
class URDCombatComponent;

/** one kind of fight of a -RDSim list: fought Reps times, each on a seed of its own */
struct FRDSimFight
{
	FString Id; FName Hero; int32 Tier = 1; int32 Pack = 3; TArray<FName> Kinds; bool bBoss = false; float Seconds = 75.f; float SpawnM = 9.f;
	int32 Seed = 1; int32 Reps = 1; int32 Army = 0;
	TArray<FName> Rings, Tomes, Potions; FName Armour, Shield, Weapon, Slash;
};

/** made only in a game started with -RDSim=<json file> or -RDSimB64=<the json, base64>: plays its fights one after another in the dungeon it
 *  stands in and writes a line of json for each to -RDSimOut=<file>, then ends the game (exit code 0: every fight was fought) */
UCLASS()
class CLAUDE_UE5_API URDFightSim : public UTickableWorldSubsystem
{
	GENERATED_BODY()
public:
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Tick(float Dt) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(URDFightSim, STATGROUP_Tickables); }

private:
	bool ReadList();
	void Quiet(bool bOn);
	void DropFoes();
	bool ClearLine(const FVector& At, float Yaw0, float Cm, FVector& End) const;
	TArray<FName> KindsOf(const FRDSimFight& F) const;
	int32 WeaponNamed(FName N) const;
	void Next(int32 InStage, float Seconds);
	void Fail(const FString& Why);
	void Write(const FString& Line);
	void EndFight(const FString& How);
	void Finish(const FString& Why);
	void Trace();

	TArray<FRDSimFight> Fights;
	TWeakObjectPtr<ARDDungeonGenerator> Gen; TWeakObjectPtr<URDCombatComponent> Cb; TWeakObjectPtr<APawn> Her;
	TArray<TWeakObjectPtr<ARDMonster>> Foes; TArray<FString> Laid, Notes;
	FString OutFile, TraceFile, TraceText; float FixedDt = 1.f / 30.f;
	int32 Stage = -1, At = 0, Rep = 0, ArmyLeft = 0, Fought = 0, Failed = 0;
	double Until = 0.0, FightT0 = 0.0, StageWall = 0.0, FightWall = 0.0, StartWall = 0.0;
	float AggroWas = -1.f, LoseWas = -1.f, Low = 0.f, MaxHp = 1.f, HpAll = 0.f, Dealt0 = 0.f, Taken0 = 0.f; int32 Kills0 = 0; int64 Frames = 0, FightFrames = 0;
	bool bFinished = false;
};
