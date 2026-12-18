// The list of 2026-12-17 (docs/improvements29.txt; the plan docs/improvements29_plan.md), PR 17: the blunt weapons (RDList29w.cpp).
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RDList29w.generated.h"

class UStaticMesh;
class UStaticMeshComponent;

/** A flail's chain and head on her (the plan's review, its decision 26: the haft is the weapon's static mesh in her hand, as every
 *  found weapon's; its chain and head are components of their own, swung here). The chain is a row of points from the haft's tip, moved
 *  each frame by Verlet steps under gravity and held at the links' pitch; a link mesh on each segment (every other one turned a
 *  quarter about its length), the head on the last point along the last segment. Ticks after the frame's animation and movement, so
 *  the tip is where her hand left the haft. Shown only while her weapon component holds this flail's haft and is shown. rd.Flail29 0
 *  holds the chain rigid, straight on from the haft (the test's unswung case). */
UCLASS(ClassGroup = (RandomDungeon))
class CLAUDE_UE5_API URDFlail29Component : public UActorComponent
{
	GENERATED_BODY()
public:
	URDFlail29Component();
	virtual void TickComponent(float Dt, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	/** a flail's parts on Handle (her weapon component): none (Head null) hides them */
	void Setup(UStaticMeshComponent* InHandle, UStaticMesh* InHaft, UStaticMesh* InHead, UStaticMesh* InLink, int32 InLinks, float InPitch, const FVector& InTip);
	bool IsShown29() const;
	/** tests (URDCombatComponent::MarkFlail29, GetFlail29Stats) */
	void Mark();
	TArray<float> Stats() const;
	FVector HeadLocation() const;

	TWeakObjectPtr<UStaticMeshComponent> Handle;
	UPROPERTY(Transient) TObjectPtr<UStaticMesh> Haft;
	UPROPERTY(Transient) TObjectPtr<UStaticMeshComponent> HeadComp;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> LinkComps;
	int32 Links = 0;
	float Pitch = 0.f;
	FVector Tip = FVector::ZeroVector;
	/** the chain's points (world): 0 the haft's tip, Links the head's eye; their places a step before */
	TArray<FVector> P, P0;
	bool bSettled = false;
	bool bShown = false;
	/** tests, since Mark: the head's greatest distance from where a rigid chain would hold it, the greatest stretch of a segment, the
	 *  least and greatest angle between the chain (its top to the head) and the haft (degrees) */
	float LagMax = 0.f, StretchMax = 0.f, AngleMin = 180.f, AngleMax = 0.f;

private:
	UStaticMeshComponent* MakePart(const TCHAR* Name);
	void Hang(const FVector& TipW, const FVector& DownW);
	void Place(bool bShow);
};
