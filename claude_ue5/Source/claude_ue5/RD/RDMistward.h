// mistward_castle (docs/improvements.txt, pipeline/unreal/863-): the things the rules of 2026-10-26 put in the dungeon.
//   ARDLootPile    what she carried, dropped where she fell: a picture of each thing over it (the interface's icons,
//                  on camera-facing billboards) and a Loot Drops Vol. 2 effect; F takes it all up again
//   ARDTeleporter  a teleporter pad (the first tier's in the great hall, one in each tier's first set of rooms with that
//                  tier's teleport ring lying on it until she takes it)
//   ARDPrisoner    someone locked in a prison cell (the NPC packs): idle until she opens the cell, then thanks her, gives
//                  her something, walks out and is gone
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RDTypes.h"
#include "RDMistward.generated.h"

class ARDDungeonGenerator;
class ARDSection;
class UStaticMeshComponent;
class USkeletalMeshComponent;
class UMaterialBillboardComponent;
class UFXSystemComponent;
class UFXSystemAsset;
class UNiagaraComponent;
class UPointLightComponent;

/** an effect fired once and forgotten is told to end after Life seconds (its last particles live out, 4 s at most: a shield's never go; it destroys itself): many of the
 *  packs' hits, muzzles and bursts never complete on their own and went on ticking where they fell for the rest of the level
 *  (2026-12-23; rd.FxEnd31: the least life, 0: never ended, as before) */
CLAUDE_UE5_API void RDFxEnd31(UFXSystemComponent* C, float Life = 0.f);
/** the effects told to end so far (the tests') */
CLAUDE_UE5_API int32 RDFxEnded31();
/** an effect at a place or on a component (a Niagara system or a Cascade one); bUserScale: the magic packs' User.Scale.
 *  The castle's effects (traps, the torch, piles, pads); a spell's go through URDCombatComponent::SpawnSpellFx (its colours). */
CLAUDE_UE5_API UFXSystemComponent* RDMSpawnFx(UObject* Ctx, UFXSystemAsset* Asset, const FVector& At, const FRotator& Rot, float Scale, USceneComponent* AttachTo, bool bUserScale, bool bAutoDestroy);
/** the live particles of a Niagara component (0 with no system instance): the tests' "is the effect alive" */
CLAUDE_UE5_API int32 RDNiagaraParticles(const UNiagaraComponent* C);

UCLASS()
class CLAUDE_UE5_API ARDLootPile : public AActor
{
	GENERATED_BODY()
public:
	ARDLootPile();
	/** what is in it (the generator's Items by name; repeated for counts) and, for each, what is left of its durability
	 *  (-1: none) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") TArray<FName> Things;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") TArray<float> Wear;
	/** pictures drawn over it (tests) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") int32 Pictures = 0;
	/** her own things (she fell here); false: something the rules laid on the floor (a guarded ring in a room whose containers
	 *  she had all opened) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") bool bHers = true;
	/** the shield on her arm when she fell (none: she wore none): it goes back on when she takes the pile up */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") FName WornShield;
	/** the sixth phase: a wild place's Hallowed Stone, its key in the game instance's WildKilled once taken (-1: none) */
	int64 WildKey = -1;
	/** mistward_castle (docs/improvements3.txt): parts harvested from a dead monster (its tier: the light's tint) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") bool bHarvest = false;
	/** the list of 2026-11-16's eighth phase: a dead person's (its title) and the gold it carried, paid when taken */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") int32 Gold = 0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") FString Owner14;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") int32 Tier = 0;
	void Init(ARDDungeonGenerator* InGenerator, const TArray<FName>& InThings, const TArray<float>& InWear);
	/** its light's colour (a harvest's tier) */
	void SetTint(const FLinearColor& Color);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") FLinearColor GetTint() const;
	/** the height of its lowest picture over the floor it stands on (cm; tests: "about 1 m over the corpse") */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") float GetPictureHeight() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") int32 GetNumThings() const { return Things.Num(); }
	/** the effect on it is alive (particles a frame old, tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") int32 GetEffectParticles() const;
	/** where picture I hangs over the pile at time T (rings of twelve) */
	FVector IconPlace(int32 I, float T) const;
protected:
	virtual void Tick(float Dt) override;
private:
	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<UFXSystemComponent> Fx;
	UPROPERTY() TArray<TObjectPtr<UMaterialBillboardComponent>> Icons;
	UPROPERTY() TObjectPtr<UPointLightComponent> Light;
	float Age = 0.f;
	/** put away while she is far (its light, effect and pictures), checked every FarCheck seconds */
	bool bAway = false;
	float FarCheck = 0.f;
};

UCLASS()
class CLAUDE_UE5_API ARDTeleporter : public AActor
{
	GENERATED_BODY()
public:
	ARDTeleporter();
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") int32 Tier = 1;
	void Init(ARDDungeonGenerator* InGenerator, int32 InTier, bool bWithRing);
	/** the tier's ring lies on it (until she takes it) */
	void ShowRing(bool bShow);
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") bool HasRing() const { return bRing; }
	/** the list of 2026-12-05 (RDList24a.cpp): a dungeon pad's light held to its room (Radius cm) and casting shadows, drawn to 30 m;
	 *  Radius 0 (or rd.PadShadow24 0) the light as it was (the towns' Mistgate, circle and arch never call it) */
	void SetRoomLight24(float Radius);
	float RoomRadius24 = 0.f;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") bool GetLightShadows24() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") float GetLightRadius24() const;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") float GetLightDrawDistance24() const;
protected:
	virtual void Tick(float Dt) override;
private:
	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Pad;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Ring;
	UPROPERTY() TObjectPtr<UFXSystemComponent> Fx;
	UPROPERTY() TObjectPtr<UPointLightComponent> Light;
	bool bRing = false;
	float Age = 0.f;
};

UCLASS()
class CLAUDE_UE5_API ARDPrisoner : public AActor
{
	GENERATED_BODY()
public:
	ARDPrisoner();
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") FString Title;
	/** 0 waiting in the cell, 1 thanking her, 2 walking out, 3 fading, 4 gone */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RandomDungeon") int32 State = 0;
	void Init(const FRDPrisonerDef& Def, const FVector& Doorway, const FVector& Exit, const FVector& Away);
	/** the cell is opened: thanks, then out and away */
	void Free();
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon") bool IsFreed() const { return State > 0; }
	USkeletalMeshComponent* GetBody() const { return Body; }
	/** the list of 2026-12-05 (RDList24a.cpp): how much of it is drawn as it fades (1 all, 0 none), the slots drawn faded (0: no faded
	 *  copies: hidden at the fade's end) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") float GetFade24() const { return Fade24; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") int32 GetFadeSlots24() const { return FadeSlots24; }
	/** tests: each slot "<component>|<slot>|<material>|<its parent (a faded copy)>|<Fade, -1 none>|<its master's blend mode>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List24") TArray<FString> GetFadeInfo24() const;
	/** tests: the fade held at F (0..1; below 0 let go): it is neither hidden nor carried on while held */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List24") void HoldFade24(float F) { FadeHold24 = F; }
	/** tests: only one slot drawn (counted over the body's slots, then each part's in turn; -1 all again): the slots there are */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List24") int32 ShowOnlySlot24(int32 Slot);
protected:
	virtual void Tick(float Dt) override;
	/** state 3 by the fade (false: rd.Fade24 0, the shrink of before) */
	bool TickFade24();
private:
	UPROPERTY() TObjectPtr<USceneComponent> Root;
	UPROPERTY() TObjectPtr<USkeletalMeshComponent> Body;
	UPROPERTY(Transient) TArray<TObjectPtr<USkeletalMeshComponent>> Parts24;
	float Fade24 = 1.f, FadeHold24 = -1.f;
	int32 FadeSlots24 = 0;
	bool bFadeBegun24 = false;
	UPROPERTY(Transient) TObjectPtr<UAnimationAsset> IdleAnim;
	UPROPERTY(Transient) TObjectPtr<UAnimationAsset> WalkAnim;
	UPROPERTY(Transient) TObjectPtr<UAnimationAsset> ThanksAnim;
	FVector DoorAt = FVector::ZeroVector, ExitAt = FVector::ZeroVector, AwayAt = FVector::ZeroVector;
	int32 Leg = 0;
	float Speed = 120.f, ClipSpeed = 120.f, StateTime = 0.f;
};
