// The user's list of 2026-12-31 (docs/improvements35.txt; the plan docs/improvements35_plan.md), PR 3: a trap the Rogue has laid (RDList35b.cpp).
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RD/RDTypes.h"
#include "RDTrap35.generated.h"

class ARDDungeonGenerator;
class ARDMonster;
class UStaticMeshComponent;

/** a trap of the Rogue's on the floor: armed a moment after it is laid, sprung by the first foe on it, gone once it has done its work */
UCLASS()
class CLAUDE_UE5_API ARDTrapLaid35 : public AActor
{
	GENERATED_BODY()
public:
	ARDTrapLaid35();
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	void Lay(ARDDungeonGenerator* G, const FRDItemDef& It, float InDps, const FVector& InWay, const FRDItemDef* InCoat);
	/** 0 arming, 1 set, 2 at work, 3 done */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List35") int32 State = 0;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List35") FName Item;
	/** what it did, a line a foe: "<foe>|<what>|<number>" (tests) */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List35") TArray<FString> Did;
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List35") FName CoatItem = NAME_None;
	bool IsWaiting() const { return State < 2; }
private:
	void Spring(ARDMonster* By);
	void Strike(const TArray<ARDMonster*>& Ms, float Seconds, float Stun);
	void Hurt(ARDMonster* Mo, float Amount, ERDDamageType Type);
	TArray<ARDMonster*> Within(float Radius) const;
	void Displace(ARDMonster* Mo, int32 N);
	void TickThrown(float Dt);
	void Note(const ARDMonster* Mo, const TCHAR* What, float N);
	UStaticMeshComponent* Mesh(class UStaticMesh* M, const FTransform& T);
	TWeakObjectPtr<ARDDungeonGenerator> Gen;
	UPROPERTY(Transient) FRDTrap35 D;
	FRDPoison35 Coat;
	float Dps = 0.f, T = 0.f, Look = 0.f, FireNext = 0.f, MistNext = 0.f;
	bool bStruck = false;
	FVector Way = FVector::ForwardVector;
	TWeakObjectPtr<ARDMonster> Trigger;
	struct FThrown { TWeakObjectPtr<ARDMonster> Mo; FVector Dir = FVector::ZeroVector, From = FVector::ZeroVector; float Left = 0.f; };
	TArray<FThrown> Thrown;
	struct FDrop { TWeakObjectPtr<UStaticMeshComponent> C; float Vel = 0.f; };
	TArray<FDrop> Drops;
	TArray<TWeakObjectPtr<class UFXSystemComponent>> Fx;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> Plate;
};
