// The user's list of 2026-12-03 (docs/improvements22.txt, its plan docs/improvements22_plan.md), PR 5: the lifts.
//  - item 12: "in heaven, the elevators don't have ceilings, panels with buttons on them or sliding doors": a car round each platform
//    (RDList22.h's FRDLiftCar22), laid with it as it moves
//  - item 18: "both regular and express lifts should be able to have both of their doors closed at the same time. those lifts should
//    also close their doors once sufficient time has passed": a car standing open shuts its doors after rd.LiftShut22 seconds with
//    nobody in its doorway (RDHeaven20.cpp, RDTower24.cpp)

#include "RD/RDList22.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarRDLiftCar22(TEXT("rd.LiftCar22"), 1,
	TEXT("The list of 2026-12-03 (item 12): 1 = a car round each lift (walls, a lit ceiling, a panel of buttons, sliding doors; laid with a town or tower built after it changes); 0 = the platform alone"));
static TAutoConsoleVariable<float> CVarRDLiftShut22(TEXT("rd.LiftShut22"), 6.f,
	TEXT("The list of 2026-12-03 (item 18): the seconds a lift stands open with nobody in its doorway before it shuts its doors (0: never, as before)"));

bool RDLiftCarOn22() { return CVarRDLiftCar22.GetValueOnGameThread() != 0; }
float RDLiftShutSeconds22() { return CVarRDLiftShut22.GetValueOnGameThread(); }

void RDMakeLiftCar22(AActor* Owner, UStaticMesh* Box, const TArray<UMaterialInterface*>& Mats, const FVector& Center, const FVector& OutIn, float Half, float H,
	int32 Floors, FName Tag, FRDLiftCar22& Car, float DoorOffIn, float DoorHalfIn)
{
	RDDestroyLiftCar22(Car);
	if (!Owner || !Box || !RDLiftCarOn22()) return;
	auto Mat = [&](int32 I) -> UMaterialInterface* { return Mats.IsValidIndex(I) ? Mats[I] : nullptr; };
	const FVector Out = FVector(OutIn.X, OutIn.Y, 0.f).GetSafeNormal();
	const FVector Across = FVector::CrossProduct(FVector::UpVector, Out).GetSafeNormal();
	Car.Out = Out; Car.Across = Across; Car.Center = Center; Car.Half = Half;
	const FRotator R = FRotationMatrix::MakeFromXZ(Out, FVector::UpVector).Rotator();
	auto Part = [&](const FVector& Mid, const FVector& Size, UMaterialInterface* M) -> UStaticMeshComponent*
	{
		// (an engine cube (100 cm about its middle) stretched over a box in the car's frame: X out through the doors, Y across, Z up)
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(Owner);
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(Box);
		if (M) C->SetMaterial(0, M);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->SetupAttachment(Owner->GetRootComponent());
		C->ComponentTags.Add(Tag); C->ComponentTags.Add(FName(TEXT("RDLiftCar22")));
		C->RegisterComponent();
		Owner->AddInstanceComponent(C);
		const FTransform T(R, Center + Out * Mid.X + Across * Mid.Y + FVector(0, 0, Mid.Z), Size.ComponentMax(FVector(0.5f)) / 100.f);
		C->SetWorldTransform(T);
		Car.Parts.Add(C); Car.At.Add(T);
		return C;
	};
	const float Wt = 4.f;
	// (the walls: behind, at either side; the ceiling a lit panel under a dark lid; a handrail on the back wall at 92 cm)
	Part(FVector(-Half - Wt * 0.5f, 0.f, H * 0.5f), FVector(Wt, 2.f * Half + 2.f * Wt, H), Mat(0));
	Part(FVector(0.f, -Half - Wt * 0.5f, H * 0.5f), FVector(2.f * Half, Wt, H), Mat(0));
	Part(FVector(0.f, Half + Wt * 0.5f, H * 0.5f), FVector(2.f * Half, Wt, H), Mat(0));
	Part(FVector(0.f, 0.f, H + 4.f), FVector(2.f * Half + 2.f * Wt, 2.f * Half + 2.f * Wt, 6.f), Mat(4));
	Part(FVector(0.f, 0.f, H - 1.f), FVector(2.f * Half - 30.f, 2.f * Half - 30.f, 2.f), Mat(1));
	Part(FVector(-Half + 4.f, 0.f, 92.f), FVector(5.f, 2.f * Half - 40.f, 5.f), Mat(4));
	// (the header over the doors, the frame either side of them; the doorway the landing's opening clipped to the car's inside, 2 cm of jamb
	// kept at a side wall: in the tower the landing stands half a cell off the shaft's middle (PR 5's review))
	Car.DoorH = FMath::Min(H - 14.f, 215.f);
	if (DoorHalfIn < 0.f) { Car.DoorHalf = FMath::Min(Half - 18.f, 110.f); Car.DoorOff = 0.f; }
	else
	{
		const float A = FMath::Max(DoorOffIn - DoorHalfIn, -Half + 2.f), B = FMath::Min(DoorOffIn + DoorHalfIn, Half - 2.f);
		Car.DoorHalf = FMath::Max((B - A) * 0.5f, 20.f); Car.DoorOff = (A + B) * 0.5f;
	}
	Part(FVector(Half - 2.f, 0.f, (Car.DoorH + H) * 0.5f), FVector(Wt, 2.f * Half, H - Car.DoorH), Mat(4));
	{
		const float Jl = (Car.DoorOff - Car.DoorHalf) + Half, Jr = Half - (Car.DoorOff + Car.DoorHalf);          // (the jambs' widths)
		if (Jl > 0.5f) Part(FVector(Half - 2.f, -Half + Jl * 0.5f, Car.DoorH * 0.5f), FVector(Wt, Jl, Car.DoorH), Mat(4));
		if (Jr > 0.5f) Part(FVector(Half - 2.f, Half - Jr * 0.5f, Car.DoorH * 0.5f), FVector(Wt, Jr, Car.DoorH), Mat(4));
	}
	// (the panel on the right of the doors as she faces out, at the side wall's front: a dark plate and a button a floor, the street at the bottom)
	const float Py = Half - 1.f, Px = Half - 32.f, Pz0 = 95.f, Ph = FMath::Clamp(Floors * 9.f + 16.f, 40.f, 120.f);
	Part(FVector(Px, Py, Pz0 + Ph * 0.5f), FVector(26.f, 2.f, Ph), Mat(4));
	Car.ButtonOff = Mat(2); Car.ButtonOn = Mat(3);
	const int32 Cols = Floors > 12 ? 2 : 1, Rows = FMath::DivideAndRoundUp(Floors, Cols);
	const float Step = (Ph - 16.f) / FMath::Max(Rows, 1);
	for (int32 K = 0; K < Floors; ++K)
	{
		const int32 Rw = K % Rows, Cl = K / Rows;
		const float Bx = Px + (Cols == 1 ? 0.f : (Cl == 0 ? -6.f : 6.f)), Bz = Pz0 + 8.f + Step * (Rw + 0.5f);
		UStaticMeshComponent* B = Part(FVector(Bx, Py - 1.5f, Bz), FVector(FMath::Min(6.f, Step * 0.7f), 2.f, FMath::Min(6.f, Step * 0.7f)), Car.ButtonOff);
		Car.Buttons.Add(B); Car.ButtonAt.Add(Car.At.Last());
	}
	// (the doors: two leaves in the front's opening, sliding into the frame either side)
	Car.DoorMid = Center + Out * (Half - 7.f) + Across * Car.DoorOff;
	Car.DoorL = Part(FVector(Half - 7.f, Car.DoorOff - Car.DoorHalf * 0.5f, Car.DoorH * 0.5f), FVector(4.f, Car.DoorHalf, Car.DoorH), Mat(4));
	Car.DoorR = Part(FVector(Half - 7.f, Car.DoorOff + Car.DoorHalf * 0.5f, Car.DoorH * 0.5f), FVector(4.f, Car.DoorHalf, Car.DoorH), Mat(4));
	// (its light: a small lamp under the ceiling, no shadow)
	UPointLightComponent* L = NewObject<UPointLightComponent>(Owner);
	L->SetMobility(EComponentMobility::Movable);
	L->SetIntensityUnits(ELightUnits::Candelas); L->SetIntensity(60.f);
	L->SetLightColor(FLinearColor(1.f, 0.96f, 0.9f));
	L->SetAttenuationRadius(FMath::Max(Half * 2.2f, 300.f)); L->SetCastShadows(false); L->SetSourceRadius(20.f);
	L->SetupAttachment(Owner->GetRootComponent());
	L->ComponentTags.Add(Tag); L->ComponentTags.Add(FName(TEXT("RDLiftCar22")));
	L->RegisterComponent();
	Owner->AddInstanceComponent(L);
	Car.Light = L; Car.LightAt = Center + FVector(0, 0, H - 20.f);
	Car.Z = -1e9f; Car.Alpha = -1.f; Car.Lit = -2;
}

void RDPlaceLiftCar22(FRDLiftCar22& Car, float Z, float Alpha, int32 Lit)
{
	if (Car.Parts.Num() == 0 || !Car.bShown) return;          // (hidden: laid again once shown, its last height and alpha unchanged)
	const bool bMoved = FMath::Abs(Z - Car.Z) > 0.05f, bDoors = bMoved || FMath::Abs(Alpha - Car.Alpha) > 0.001f;
	if (bMoved)
	{
		for (int32 I = 0; I < Car.Parts.Num(); ++I)
			if (UStaticMeshComponent* C = Car.Parts[I].Get(); C && C != Car.DoorL.Get() && C != Car.DoorR.Get())
			{
				FTransform T = Car.At[I]; T.AddToTranslation(FVector(0, 0, Z)); C->SetWorldTransform(T);
			}
		if (UPointLightComponent* L = Car.Light.Get()) L->SetWorldLocation(Car.LightAt + FVector(0, 0, Z));
	}
	if (bDoors)
	{
		// (each leaf's width as it slides into its side of the frame, as the landings' leaves)
		const float Wv = FMath::Max(Car.DoorHalf * (1.f - 0.92f * FMath::Clamp(Alpha, 0.f, 1.f)), 1.f);
		const FRotator R = FRotationMatrix::MakeFromXZ(Car.Out, FVector::UpVector).Rotator();
		for (const float Sg : { -1.f, 1.f })
			if (UStaticMeshComponent* D = (Sg < 0.f ? Car.DoorL : Car.DoorR).Get())
				D->SetWorldTransform(FTransform(R, Car.DoorMid + Car.Across * (Sg * (Car.DoorHalf - Wv * 0.5f)) + FVector(0, 0, Z + Car.DoorH * 0.5f), FVector(0.04f, Wv / 100.f, Car.DoorH / 100.f)));
	}
	if (Lit != Car.Lit)
	{
		for (int32 K = 0; K < Car.Buttons.Num(); ++K)
			if (UStaticMeshComponent* B = Car.Buttons[K].Get()) B->SetMaterial(0, K == Lit && Car.ButtonOn ? Car.ButtonOn : Car.ButtonOff);
	}
	Car.Z = Z; Car.Alpha = Alpha; Car.Lit = Lit;
}

void RDShowLiftCar22(FRDLiftCar22& Car, bool bShow)
{
	if (Car.bShown == bShow) return;
	Car.bShown = bShow;
	for (TWeakObjectPtr<UStaticMeshComponent>& P : Car.Parts) if (UStaticMeshComponent* C = P.Get()) C->SetVisibility(bShow);
	if (UPointLightComponent* L = Car.Light.Get()) L->SetVisibility(bShow);
}

void RDDestroyLiftCar22(FRDLiftCar22& Car)
{
	for (TWeakObjectPtr<UStaticMeshComponent>& P : Car.Parts) if (UStaticMeshComponent* C = P.Get()) C->DestroyComponent();
	if (UPointLightComponent* L = Car.Light.Get()) L->DestroyComponent();
	Car = FRDLiftCar22();
}

FString RDLiftCarLine22(const FRDLiftCar22& Car)
{
	// (the gap between the leaves, and its two edges along Across in the world (dot with Across): the leaves' inner edges, from their bounds)
	float Gap = 0.f, GapLo = 0.f, GapHi = 0.f;
	if (const UStaticMeshComponent* L = Car.DoorL.Get()) if (const UStaticMeshComponent* R = Car.DoorR.Get())
	{
		const FBox Bl = L->Bounds.GetBox(), Br = R->Bounds.GetBox();
		const float Dl = FVector::DotProduct(Bl.GetCenter() - Car.DoorMid, Car.Across), Dr = FVector::DotProduct(Br.GetCenter() - Car.DoorMid, Car.Across);
		const float Lo = Dl + FMath::Abs(FVector::DotProduct(Bl.GetExtent(), Car.Across.GetAbs())), Hi = Dr - FMath::Abs(FVector::DotProduct(Br.GetExtent(), Car.Across.GetAbs()));
		Gap = FMath::Max(0.f, Hi - Lo);
		const float M = FVector::DotProduct(Car.DoorMid, Car.Across);
		GapLo = M + Lo; GapHi = M + Hi;
	}
	float Ceil = 0.f;
	if (Car.Parts.IsValidIndex(3)) if (const UStaticMeshComponent* C = Car.Parts[3].Get()) Ceil = C->GetComponentLocation().Z;
	return FString::Printf(TEXT("car|%d|%.1f|%.1f|%.1f|%d|%d|%.1f|%.1f|%.3f|%.3f|%.1f|%.1f|%.1f|%.1f|%.1f"), Car.Parts.Num(), Car.Z, Ceil, Gap, Car.Lit, Car.bShown ? 1 : 0,
		Car.Center.X, Car.Center.Y, Car.Out.X, Car.Out.Y, Car.Half, Car.DoorOff, Car.DoorHalf, GapLo, GapHi);
}
