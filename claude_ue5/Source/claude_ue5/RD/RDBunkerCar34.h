// The list of 2026-12-28 (docs/improvements34_plan.md), PR 14: the vehicles of the bunkers' halls (RDBunkerCar34.cpp): list 32's junk vehicles' class (their body, blows,
// gun, end) with a drive of its own, for a room of 30 by 30 m: it never leaves the hall, never goes through a pillar, and tells her before it comes.
#pragma once

#include "CoreMinimal.h"
#include "RD/RDJunkCar32.h"
#include "RD/RDSection.h"
#include "RDBunkerCar34.generated.h"

UCLASS()
class CLAUDE_UE5_API ARDBunkerCar34 : public ARDJunkCar32
{
	GENERATED_BODY()
public:
	virtual void HitMachine32(const FVector& At) override;
	/** tests: "x|y|yaw|speed|state|branch|crashes|rams|shots|charges|pins|stalls|wheels gone|worst cm in anything|half length|half width|middle ahead|gun yaw|blown up|foe|metres driven|
	 *  health|max health|last charge's warning s|last shot's hold s" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List34") FString GetCarLine34() const;
	/** tests: each weak place, "<kind>|<name>|<x>|<y>|<z>|<radius>|<hits>|<hurt>|<gone 0/1>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List34") TArray<FString> GetWeak34() const;
	/** tests: it stands still and holds its fire (its body is hit as ever) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List34") void DebugHold34(bool bHold) { bHold34 = bHold; }
	/** tests: how deep its footprint stands in a wall or a block of its hall now (cm; 0: in none) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List34") float GetOver34() const;
	/** burnt out before this visit: its wreck alone */
	void LayWrecked34();
	const FRDBunkerCarDef34* Spec34() const;
	/** how deep a box in plan stands in the hall's walls or its blocks, each a hand's breadth (Grow) larger */
	static float Over34(const ARDSection::FHall34& Hall, const FVector2D& C, const FVector2D& Half, float AtYaw, float Grow);
protected:
	virtual void Tick(float Dt) override;
	virtual void Init() override;
	virtual int32 FindKind32() const override;
	virtual const FRDCarKind32* Kind() const override;
	virtual void Think(float Dt) override;
	virtual void Move(float Dt) override;
	virtual void Ram(float Dt) override;
	virtual void Gun(float Dt) override;
	virtual void Looks(float Dt) override;
	virtual void TickDead(float Dt) override;
	virtual void Boom() override;
	virtual FVector Muzzle() const override;
	virtual float GroundZ32(const FVector& P) const override;
	virtual FVector Near32(const FVector& P) const override;
	virtual ARDMonster* SpawnCrew32(const FRDMonsterDef& Def, const FVector& P, float AtYaw, int32 CrewSeed) override;
private:
	/** what it does (State): 0 finding its place, 1 a charge, 2 past her, 3 backing, 4 revving before a charge */
	enum EGo { Go_Place = 0, Go_Charge = 1, Go_Past = 2, Go_Back = 3, Go_Rev = 4 };
	float OverAt(const FVector2D& P, float AtYaw, float Grow) const;
	void Turned(float St, float V, float Dt, FVector2D& P, float& Y) const;
	float Roll34(FVector2D& P, float& Y, float St, float V, float T) const;
	bool LineClear(const FVector2D& A, const FVector2D& B) const;
	bool DriveClear(const FVector2D& P, float AtYaw, float Far) const;
	bool InHall(const FVector& P, float Out) const;
	bool HoldsHer(const ACharacter* Her) const;
	void PlanDrive(const FVector2D& To, bool bFoe);
	void Drive(float Dt, float Want, float St);
	float TopMul() const;
	void DressLook();
	void BurnLook();
	FTransform GunBase() const;
	float PlanSteer = 0.f, PlanSpeed = 0.f, PlanT = 0.f, StuckT = 0.f, LostT = 0.f, CrashT = 0.f, StallT = 0.f, WaitT = 0.f, DriverWait = 0.f, LockT = 0.f, Rolled = 0.f, HealthSeen = 0.f, EngineHurt = 0.f, Worst = 0.f, WarnedS = 0.f, HeldS = 0.f;
	int32 Charges = 0, Pins = 0, Stalls = 0, WheelsGone = 0;
	float WheelPull = 0.f;          // (its wheels' lost on one side draw it to that side)
	bool bHold34 = false, bNoted34 = false;
	FVector2D TickAt = FVector2D::ZeroVector; float TickYaw = 0.f;
	TArray<float> WeakHurt; TArray<int32> WeakHits; TArray<bool> WeakGone;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> PartComps;
	UPROPERTY(Transient) TObjectPtr<USkeletalMeshComponent> ModelComp;
	TArray<FQuat> BoneParent;
};