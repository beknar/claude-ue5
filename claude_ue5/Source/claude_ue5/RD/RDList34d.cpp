// The list of 2026-12-28, PRs 6 and 7: "the vehicles in heaven are too large ... instead of scaling the cars up to fit everyone, scale the cars down to their proper size,
// and scale the riders dynamically to fit the cars", and "use as many different car bodies ... in the city of heaven as possible".
//   - The people did not fit because their clip sat them on a 45 cm chair, upright: the crown 164 cm over the car's floor. Stage 987 `cars` gives them a clip made for a car
//     (22 cm over its floor, the back leaned, the legs out: DriveCar, RideCar) and the bodies' own sizes back.
//   - CarBodies34 is every body Heaven drives and parks: its piece (at its pack's own size, checked against real cars), its class, how often it is met, where its driver and its
//     passenger sit in it (measured on its own faces) and the scale each body takes there: 1, or less where the roof is low.
//   - rd.CarSize34 1: those bodies, two-tile bays; 0: list 27's six kinds and their bays. Taken when the town is planned again.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarRDCarSize34(TEXT("rd.CarSize34"), 1, TEXT("Heaven's cars at their true size, their people scaled to them, in every body of the table (1), or list 27's grown six (0); taken when the town is planned again"));

bool ARDSection::TrueCars34() const
{
	return CVarRDCarSize34.GetValueOnGameThread() != 0 && Generator && Generator->CarBodies34.Num() > 0;
}

const FRDCar34* ARDSection::CarOf34(FName Piece) const
{
	return Generator ? Generator->CarBodies34.FindByPredicate([&](const FRDCar34& C) { return C.Piece == Piece; }) : nullptr;
}

TArray<FName> ARDSection::CarKinds34(float MaxLen, bool bBuses) const
{
	TArray<FName> Out; if (!Generator) return Out;
	auto Take = [&](FName N) { if (const FRDPiece* P = Generator->Piece(N); P && P->Mesh && (MaxLen <= 0.f || P->Size.X <= MaxLen)) Out.Add(N); };
	if (!bTrueCars34) { for (int32 K = 1; K <= 6; ++K) Take(CarKind27(K)); return Out; }
	for (const FRDCar34& C : Generator->CarBodies34) if (bBuses ? C.Class == TEXT("bus") || (C.Class != TEXT("moto") && C.DriverScale > 0.f) : C.Class != TEXT("bus")) Take(C.Piece);          // (the traffic asks for buses and has no motorcycle: nobody would ride it; nor a body without a seat for a driver; a lay-by has all but the bus)
	return Out;
}

FName ARDSection::PickCar34(const TArray<FName>& From, uint32 Hash) const
{
	if (From.Num() == 0) return NAME_None;
	if (!bTrueCars34) return From[Hash % (uint32)From.Num()];
	float Sum = 0.f; for (const FName& Pn : From) if (const FRDCar34* C = CarOf34(Pn)) Sum += C->Weight;
	const uint32 H = FCrc::MemCrc32(&Hash, sizeof(Hash), 0x34CA12u); float U = (float)(H % 100000u) / 100000.f * Sum;
	for (const FName& Pn : From) if (const FRDCar34* C = CarOf34(Pn)) if ((U -= C->Weight) < 0.f) return Pn;
	return From.Last();
}

TArray<FString> ARDDungeonGenerator::GetCars34() const
{
	// (each moving car: "car|<i>|<piece>|<class>|<length>|<width>|<height>|<head over the road>|<roof there>|<scale of the driver>|<its passenger's or -1>|<how far the head is off the car's middle line, share of
	// half its width>|<wheel hand's lowest over the road>"; each parked one: "parked|<piece>|<length>")
	TArray<FString> Out; const ARDSection* S = GetSection(FIntPoint::ZeroValue); if (!S) return Out;
	auto Bone = [](const USkeletalMeshComponent* Sk, const TCHAR* Nm) { return Sk->GetBoneIndex(Nm) != INDEX_NONE ? Sk->GetBoneLocation(Nm) : FVector(0, 0, -1e4); };
	for (int32 I = 0; I < S->Cars23.Num(); ++I)
	{
		const ARDSection::FCar23& Cr = S->Cars23[I]; const USceneComponent* Pv = Cr.C.Get(); if (!Pv) continue;
		const FName Kn = S->CarPiece27.FindRef(I); const FRDCar34* C = S->CarOf34(Kn); const FRDPiece* P = Piece(Kn); const USkeletalMeshComponent* Dk = Cr.Driver.Get(); if (!P) continue;
		// (one that is not drawn has not been posed: it stands, its head through the roof; posed here for the reading)
		if (Dk) { USkeletalMeshComponent* Pd = Cr.Driver.Get(); Pd->TickAnimation(0.f, false); Pd->RefreshBoneTransforms(); Pd->UpdateComponentToWorld(); }
		const FTransform Tf = Pv->GetComponentTransform(); const FVector Hd = Dk ? Tf.InverseTransformPosition(Bone(Dk, TEXT("head"))) : FVector(0, 0, -1), Hr = Dk ? Tf.InverseTransformPosition(Bone(Dk, TEXT("hand_r"))) : FVector::ZeroVector;
		const USkeletalMeshComponent* Mk = Cr.Riders.Num() > 0 ? Cr.Riders[0].Get() : nullptr;
		Out.Add(FString::Printf(TEXT("car|%d|%s|%s|%.0f|%.0f|%.0f|%.1f|%.1f|%.3f|%.3f|%.2f|%.1f"), I, *Kn.ToString(), C ? *C->Class.ToString() : TEXT("-"), P->Size.X, P->Size.Y, P->Size.Z, Hd.Z, C ? C->Roof : -1.f,
			Dk ? Dk->GetComponentScale().Z : -1.0, Mk ? Mk->GetComponentScale().Z : -1.0, Hd.Y / FMath::Max(P->Size.Y * 0.5, 1.0), Hr.Z));
	}
	for (const FString& L : S->Parked27) { TArray<FString> Q; L.ParseIntoArray(Q, TEXT("|"), false); if (const FRDPiece* P = Piece(FName(*Q[0]))) Out.Add(FString::Printf(TEXT("parked|%s|%.0f"), *Q[0], P->Size.X)); }
	return Out;
}
