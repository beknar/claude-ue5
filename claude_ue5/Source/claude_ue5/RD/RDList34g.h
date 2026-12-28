#pragma once
// The user's list of 2026-12-28 (docs/improvements34_plan.md), PR 16: 138 more kinds of animal for the dinosaur steppes and the companies they stand in
// (987 dinos, SourceArt/list34/dinos34_game.json). What the game does with them: RDList34g.cpp's head.
#include "CoreMinimal.h"
#include "RDTypes.h"
#include "RDList34g.generated.h"

class ARDMonster;
class USkeletalMesh;
class USkeletalMeshComponent;
class UAnimationAsset;
struct FStreamableHandle;

/** a kind: its monster's row of numbers (Row: no mesh and no clip in it) and its assets by soft reference, loaded as a herd of it comes near and let go after */
USTRUCT(BlueprintType)
struct FRDDinoKind34
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FRDMonsterDef Row;
	/** longnecks, hunters, duckbills...: what a company's part asks for */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Family;
	/** ground, flyer, waterbird, dragonfly */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Way;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<USkeletalMesh> Mesh;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UAnimationAsset> Idle;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UAnimationAsset> Walk;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UAnimationAsset> Run;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UAnimationAsset> Hit;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UAnimationAsset> Death;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UAnimationAsset> Roar;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UAnimationAsset> Glide;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UAnimationAsset> Flap;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UAnimationAsset> Swim;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UAnimationAsset> Flutter;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UAnimationAsset> Hover;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TSoftObjectPtr<UAnimationAsset> Fly;
	/** (Row's HitTimes in their order) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<TSoftObjectPtr<UAnimationAsset>> Attacks;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<TSoftObjectPtr<UAnimationAsset>> Rests;
	/** its herd, as FRDHerdKind32's */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 MinN = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 MaxN = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bPassive = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bHunter = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bShakes = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Young = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float YoungScale = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SpreadM = 6.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float RoundM = 40.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float DrinkShare = 0.f;
	/** "item|chance", as FRDHerdKind32's */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FString> Loot;
	/** how much it is drawn by water (0-1), and whether it lives in woods and in the open */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Water = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bWoods = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bOpen = true;
	/** where the water's face stands over the ground of its Swim clip (0: it does not swim) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float WaterlineCm = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float HeightCm = 100.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float SpanCm = 0.f;
};

/** a part of a company: one kind of these families, by this chance, this share of its herd's number, so far from the company's middle */
USTRUCT(BlueprintType)
struct FRDDinoPart34
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> Families;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Chance = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Share = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float OffM = 0.f;
};

/** who stands together at a kind of place ("water", "woods", "open"): at most four parts */
USTRUCT(BlueprintType)
struct FRDDinoCompany34
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Id;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Place;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Weight = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FRDDinoPart34> Parts;
};

/** what is laid now, what is loaded, what was asked (RDList34g.cpp): a herd of one kind, its bodies as monsters or as flying and swimming components */
struct FRDDinos34
{
	struct FHerd
	{
		int32 Id = -1, Kind = -1, N = 0, Tier = 1;
		FName Company, Place;
		FVector2D C = FVector2D::ZeroVector, Drink = FVector2D::ZeroVector, ToWater = FVector2D::ZeroVector, Pond = FVector2D::ZeroVector;          // metres
		float R = 6.f, Phase = 0.f, Sign = 1.f, PondR = 0.f, Surface = 0.f;          // (Surface: the pond's face, cm)
		bool bDrinks = false, bShore = false;
	};
	struct FBody
	{
		TWeakObjectPtr<ARDMonster> M; TWeakObjectPtr<USkeletalMeshComponent> Air;
		FVector C = FVector::ZeroVector, At = FVector::ZeroVector, From = FVector::ZeroVector, Goal = FVector::ZeroVector;
		float A = 0.f, R = 100.f, Speed = 100.f, Beat = 0.f, Climb = 1.f, ClimbS = 6.f, Wait = 0.f, Fright = 0.f, Yaw = 0.f; int32 Clip = -1; bool bTook = false;
	};
	struct FLaid { FHerd H; TArray<FBody> Bs; TArray<bool> Down; TSet<int32> Gone; double D = 0.0; };
	struct FLoad { TSharedPtr<FStreamableHandle> Handle; double Used = 0.0; bool bBad = false; };
	TMap<FIntPoint, TArray<FHerd>> Cells;
	TMap<int32, FLaid> Laid;
	TMap<int32, FLoad> Loads;
	TSet<int64> Down;
	TSet<int32> Seen;
	FRandomStream Rand{ 3416 };
	float Look = 0.f; int32 Tests = 0, LaidEver = 0;
	double MsSum = 0.0, MsMost = 0.0; int32 MsN = 0;
};
