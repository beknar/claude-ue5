// The user's list of 2026-12-03 (docs/improvements22.txt), PR 5: a lift's car (RDList22c.cpp), shared by Heaven's homes' lifts
// (RDHeaven20.cpp's FLift20) and the towers' (RDTower24.cpp's FTowerLift24).
#pragma once

#include "CoreMinimal.h"
#include "UObject/WeakObjectPtr.h"

class AActor;
class UStaticMesh;
class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInterface;

/** a lift's car round its platform: three walls, a ceiling lit from inside, a handrail, a panel with a button a floor, and two sliding
 *  leaves at its front; laid in the world at the platform's height each tick (no part collides: the platform and the floors' gates hold
 *  her, as before) */
struct FRDLiftCar22
{
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Parts;
	/** each part's place with the car's floor at z 0 (its x, y in the world) */
	TArray<FTransform> At;
	TWeakObjectPtr<UStaticMeshComponent> DoorL, DoorR;
	FVector DoorMid = FVector::ZeroVector, Across = FVector::YAxisVector, Out = FVector::XAxisVector;
	float DoorHalf = 0.f, DoorH = 0.f;
	TArray<TWeakObjectPtr<UStaticMeshComponent>> Buttons;
	TArray<FTransform> ButtonAt;
	TWeakObjectPtr<UPointLightComponent> Light;
	FVector LightAt = FVector::ZeroVector;
	UMaterialInterface* ButtonOff = nullptr;
	UMaterialInterface* ButtonOn = nullptr;
	int32 Lit = -2;
	float Z = -1e9f, Alpha = -1.f;
	/** how far its doors stand open (0..1), eased by its lift's tick: the landing's at a floor with landing doors, its own where there are
	 *  none (a home's roof); the car leaves only once it is 0 (PR 5's review: its leaves had snapped shut in one frame as it left) */
	float OpenAlpha = 0.f;
	/** its floor's middle (x, y), its inner half width, its doorway's offset across from the middle; shown (hidden far from her or for a capture) */
	FVector Center = FVector::ZeroVector;
	float Half = 0.f, DoorOff = 0.f;
	bool bShown = true;
};

/** a car made round a shaft: Center its floor's middle at z 0 (x, y in the world), Out the way out through its doors, Half its inner half
 *  width, H its height to the ceiling, Floors the buttons; Mats: walls, ceiling (lit), button off, button on, rail and frame. Tag on each part.
 *  DoorOff the doorway's middle across from the car's (along Cross(Up, Out)), DoorHalf its half width (< 0: the car's own, centred): the
 *  tower's landings stand half a cell off their shaft's middle (PR 5's review: the car's jamb and leaves stood in the landing's opening). */
void RDMakeLiftCar22(AActor* Owner, UStaticMesh* Box, const TArray<UMaterialInterface*>& Mats, const FVector& Center, const FVector& Out, float Half, float H,
	int32 Floors, FName Tag, FRDLiftCar22& Car, float DoorOff = 0.f, float DoorHalf = -1.f);
/** the car laid at the platform's height Z, its doors open by Alpha (0 shut, 1 open), the button of floor Lit lit (-1: none) */
void RDPlaceLiftCar22(FRDLiftCar22& Car, float Z, float Alpha, int32 Lit);
/** its parts and light shown or hidden (PR 5's review: each car ~18 components and a movable light, drawn however far she was) */
void RDShowLiftCar22(FRDLiftCar22& Car, bool bShow);
/** its parts taken away */
void RDDestroyLiftCar22(FRDLiftCar22& Car);
/** for the tests: "car|<parts>|<z of its floor>|<ceiling z>|<doors' gap cm>|<lit>|<shown>|<middle x>|<y>|<out x>|<y>|<half>|<door off>|<door half>|<gap's
 *  low edge>|<high edge>" (the gap's edges along Across in the world: dot of the leaves' inner edges with Across) */
FString RDLiftCarLine22(const FRDLiftCar22& Car);
/** rd.LiftCar22 (a car round each lift), rd.LiftShut22 (the seconds a car stands open before it shuts its doors; 0: never) */
bool RDLiftCarOn22();
float RDLiftShutSeconds22();
