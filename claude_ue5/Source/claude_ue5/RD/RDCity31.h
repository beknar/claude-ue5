// The list of 2026-12-24 (docs/improvements31_plan.md, PR 6; RDCity31.cpp): the four cities dressed by data. 984_cities31.py writes these
// tables onto brokenspire's generator from SourceArt/list31/<kit>.json; every piece named here is one of the generator's Pieces.
#pragma once

#include "CoreMinimal.h"
#include "RDCity31.generated.h"

/** rd.City31's bit of a town's plan (RDCity31.cpp) */
bool RDCity31On(int32 Plan);

/** one part of a set piece beyond its base: a mesh that moves, a light, an effect; all in the set's frame (its front +X, its middle at its foot, cm) */
USTRUCT(BlueprintType)
struct FRDCityPart31
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") FName Piece;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") FTransform Xf;
	/** none: laid with the town; "spin": turned about Axis at Speed degrees a second; "rock": turned to and fro by Amp degrees, Speed turns a
	 *  minute; "slide": moved along Axis by Amp cm, Speed turns a minute; "pour": a ladle: tipped to Amp degrees for the middle third of each
	 *  turn (Speed turns a minute); "stream": shown (its length grown) only while the pour is on */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") FName Motion;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") FVector Axis = FVector(1, 0, 0);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") float Speed = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") float Amp = 0.f;
	/** a light at Xf's place (candelas; 0 none): no shadow, no light in Lumen's scene but its own glow, drawn to LightReach */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") float Candelas = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") FLinearColor Color = FLinearColor(1.f, 0.45f, 0.15f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") float Radius = 900.f;
	/** an effect at Xf's place, running only while she is within FxReach */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") TObjectPtr<class UNiagaraSystem> Fx = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") float FxReach = 6000.f;
};

/** a set piece of a city: what it is, how many, where */
USTRUCT(BlueprintType)
struct FRDCitySet31
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") FName Id;
	/** the town's plan (1 Vel Morrath, 2 Ashenreach, 3 Graymourne, 4 Kethrys Spire) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") int32 Plan = 0;
	/** its pieces, taken in turn */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") TArray<FName> Pieces;
	/** "square" beside the square, "main" by the main road, "wall" inside the town's wall, "behind" and "flank" by the landmark, "open" the
	 *  roomiest ground, "quay" by the harbour, "over" across a street (its posts beside it, stretched to the street's width) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") FName Where;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") int32 Count = 1;
	/** its footprint (cm): X its depth (its front +X), Y its width; for "over" Y is the span its piece was made for */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") FVector2D Size = FVector2D(300.0, 300.0);
	/** no nearer than this to another of its own (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") float Apart = 2000.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") bool bCollision = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") TArray<FRDCityPart31> Parts;
};

/** a thing put on the buildings of a city */
USTRUCT(BlueprintType)
struct FRDCityDress31
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") int32 Plan = 0;
	/** the building kinds (ERDTownKind), none: every kind but the landmarks */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") TArray<int32> Kinds;
	/** its pieces, one by the building's hash */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") TArray<FName> Pieces;
	/** "front" on the front wall between its 3 m bays (never beside the door's own), "walls" the same on every side, "window" under each window
	 *  of the ground storey, "cornice" each 3 m bay of
	 *  every side at Z, "door" over the door, "doorsides" both sides of the door on the ground, "corner" the four corners, "ridge" the roof's
	 *  middle on its ridge, "gable" the ridge's two ends, "eave" the roof's middle at the walls' top (a dome on a drum) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") FName At;
	/** the share of these buildings that have it (by the building's hash), and of "front" / "walls" places that are filled */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") float Share = 1.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") float Fill = 1.f;
	/** its height: over the ground floor (cm), or over the walls' top with bFromTop */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") float Z = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") bool bFromTop = false;
	/** out of the wall's outer face (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") float Out = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") float Scale = 1.f;
	/** "eave": the piece was made this wide (cm): it is scaled to FitShare of the building's shorter side (0: Scale alone) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") float FitWidth = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") float FitShare = 0.62f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") bool bCollision = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") int32 MinStoreys = 0;
	/** on boarded homes too (a burned one takes none) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") bool bBoarded = false;
	/** a warm or cold light with it (candelas; 0 none), at LightAt in the piece's frame */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") float Candelas = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") FLinearColor Color = FLinearColor(1.f, 0.6f, 0.28f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") FVector LightAt = FVector::ZeroVector;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") float Radius = 700.f;
};

/** what stands in the sky over a city's landmark (PR 14: Kethrys Spire's ring of light, its beam and wisps): parts at the tower's axis, their
 *  heights over the ground; unlit, drawn from any distance, fainter by day */
USTRUCT(BlueprintType)
struct FRDCitySky31
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") int32 Plan = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") TArray<FRDCityPart31> Parts;
};

/** a city's paving (PR 7): the town ground's material with the kit's paving where its cobbles were (984 makes it) */
USTRUCT(BlueprintType)
struct FRDCityGround31
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") int32 Plan = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") TObjectPtr<class UMaterialInterface> Material = nullptr;
	/** the straight streets paved their whole width (before: a strip down their middle, the rest trodden earth) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") bool bWide = false;
	/** the town's ground paved this many tiles back from its harbour's edge, where no road is (0: none) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") int32 Quay = 0;
	/** the share of the town's grass clumps kept (a forge city's ashen ground grows little); the draws of those left out still made */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") float Grass = 1.f;
};

/** a city's building kinds given other walls: "<Facing>.<part>" in place of the style's own piece, wherever that piece exists */
USTRUCT(BlueprintType)
struct FRDCityFacing31
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") int32 Plan = 0;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") TArray<int32> Kinds;
	/** one of these by the building's hash */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "City31") TArray<FName> Facings;
};