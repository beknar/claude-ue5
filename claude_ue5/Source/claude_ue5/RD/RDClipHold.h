// What a hero's clip says about the things in her hands (982): see RDClipHold.cpp.
#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimMetaData.h"
#include "Engine/DataAsset.h"
#include "RDClipHold.generated.h"

class UStaticMesh;
class UMaterialInterface;

/** a turn of a hand's frame, put before the weapon's own grip while the clip plays (a sabre or a reverse grip) */
USTRUCT(BlueprintType)
struct FRDClipTurn
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FName Bone;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FTransform Turn;
};

/** a bow without its string, and what the string drawn in its place looks like */
UCLASS(BlueprintType)
class CLAUDE_UE5_API URDBowCord : public UDataAsset
{
	GENERATED_BODY()
public:
	/** the bow it stands for, and the same mesh with the string's triangles taken out (the same material slots) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UStaticMesh> Bow = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UStaticMesh> Bare = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 MaterialSlot = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector2D UV = FVector2D::ZeroVector;
	/** cm: the cord's radius; and where the straight string stands: its middle's X and Y, its two ends' Z */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) float Radius = 0.3f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector2D RestAt = FVector2D::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector2D RestZ = FVector2D::ZeroVector;
	/** the string's own winding (the Viking bow's), taken off the bow with it and carried along the cord: three corners a triangle */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FVector> WrapPlaces;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FVector> WrapNormals;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FVector2D> WrapUVs;
};

/** a bow's string over a clip: PointsPerKey points a key in the bow mesh's own frame (cm) */
USTRUCT(BlueprintType)
struct FRDClipCord
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<URDBowCord> Cord = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 PointsPerKey = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<float> Times;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FVector> Points;
};

/** on an AnimSequence (982_hero_clips.py puts it there): read by URDCombatComponent::TickClipHold while the clip plays */
UCLASS(BlueprintType)
class CLAUDE_UE5_API URDClipHold : public UAnimMetaData
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FRDClipTurn> Turns;
	UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FRDClipCord> Cords;
	/** the clip goes on well past its blow: once the blow is over it is let go as soon as she walks off */
	UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bLetGoWhenWalking = false;
	/** (982, in the editor) the rate the clip is compressed at for the game: read-only to Python, and an asset imported at 24 frames a
	 *  second would drop three of four of a fix's keys (the ones that keep her arms clear of her body between the old frames) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Clips") static bool SetPlayedRate(class UAnimSequence* Clip, int32 FramesPerSecond);
	/** (982, in the editor) a skeletal mesh's skin weights set by place: for each of its vertices on a bone whose name begins with one of
	 *  Only, the entry of Places at its place (within 0.05 cm; of several there, a sleeve's and a cloak's, the one whose old weights are
	 *  the vertex's); entry I's weights are Bones / Weights from Starts[I] to Starts[I + 1], its old ones Was*. An entry whose weights did
	 *  not change leaves its vertex alone. Nothing is changed when a vertex finds none, or one with other weights than its own. The engine's
	 *  SkinWeightModifier takes the vertices' ids for unbroken and brings the editor down on these meshes. */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Clips") static FString SetSkinByPlace(class USkeletalMesh* Mesh, const TArray<FString>& Only,
		const TArray<FVector>& Places, const TArray<int32>& Starts, const TArray<FName>& Bones, const TArray<float>& Weights,
		const TArray<int32>& WasStarts, const TArray<FName>& WasBones, const TArray<float>& WasWeights, bool bDry);
};