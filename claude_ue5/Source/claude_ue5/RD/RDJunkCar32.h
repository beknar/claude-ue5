// The list of 2026-12-25 (docs/improvements32_plan.md), PR 12: the junk vehicles that cross the wasteland (RDList32d.cpp): monsters that drive.
// Their kinds (CarKinds32, 985 junkcars, measured by junkcars32.py) by their Monsters def's name: a def with a car kind is laid as this class.
#pragma once

#include "CoreMinimal.h"
#include "RD/RDMonster.h"
#include "RDJunkCar32.generated.h"

class UAudioComponent;
class UBoxComponent;
class UFXSystemComponent;
class URDHorseAnimInstance;
class UStaticMeshComponent;

UCLASS()
class CLAUDE_UE5_API ARDJunkCar32 : public ARDMonster
{
	GENERATED_BODY()
public:
	virtual void HitMachine32(const FVector& At) override;
	/** tests: "speed|steer -1..1|yaw|state|distance driven m|crashes|rams|shots|gun yaw|gun pitch|pitch|roll|wheel turn deg|dead s|wreck" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List32") FString GetCarLine32() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List32") float GetSpeed32() const { return Speed; }
	/** its wreck, once it has blown up */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List32") UStaticMeshComponent* GetWreck32() const { return Wreck; }
protected:
	virtual void Tick(float Dt) override;
	// (the list of 2026-12-28, PR 14: open to the bunkers' vehicles (RDBunkerCar34.h), which drive in a hall; here as they were)
	virtual void Init();
	virtual int32 FindKind32() const;
	virtual const struct FRDCarKind32* Kind() const;
	virtual void Think(float Dt);
	void Steer(const FVector2D& To, float Want, float Dt);
	virtual void Move(float Dt);
	virtual void Ground(float Dt);
	virtual void Ram(float Dt);
	virtual void Gun(float Dt);
	virtual void Looks(float Dt);
	virtual void TickDead(float Dt);
	virtual void Boom();
	/** the ground's height under P; P moved to where a thing thrown from it, or one who climbs out, may lie or stand; one of its crew put there */
	virtual float GroundZ32(const FVector& P) const;
	virtual FVector Near32(const FVector& P) const { return P; }
	virtual ARDMonster* SpawnCrew32(const struct FRDMonsterDef& Def, const FVector& P, float AtYaw, int32 CrewSeed);
	bool Blocked(float YawOff, float Far, float& Free) const;
	bool Sees(const AActor* A) const;
	virtual FVector Muzzle() const;
	URDHorseAnimInstance* Anim() const;
	int32 KindIx = -2, State = 0, Crashes = 0, Rams = 0, Shots = 0, Burst = 0;          // (state 0 on its way, 1 at its foe, 2 past it, 3 backing)
	float Speed = 0.f, SteerNow = 0.f, Yaw = 0.f, Driven = 0.f, StateT = 0.f, RamWait = 0.f, BurstT = 0.f, GunYaw = 0.f, GunPitch = 0.f, Pitch = 0.f, Roll = 0.f, Rise = 0.f, SeenT = 0.f, LookT = 0.f, FeelT = 0.f, FeelYaw = 0.f, BackSteer = 0.f, SparkT = 0.f;
	float Side = 1.f;
	bool bBoomed = false, bSaw = false;
	FVector2D Past = FVector2D::ZeroVector;
	UPROPERTY(Transient) TArray<TObjectPtr<UBoxComponent>> Boxes;
	UPROPERTY(Transient) TArray<TObjectPtr<USkeletalMeshComponent>> Crew;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Wreck;
	UPROPERTY(Transient) TObjectPtr<UAudioComponent> Engine;
	TArray<TWeakObjectPtr<UFXSystemComponent>> Exhausts;
	TWeakObjectPtr<UFXSystemComponent> Smoke, Dust, Fire;
};