// The user's list of 2026-12-01 (docs/improvements21.txt; the plan docs/improvements21_plan.md), PR 9: Graymourne's ships.
//   "in graymourne, add large ships such as the knarr, cog, hulk, caravel and carrack that the player can board": five ships made in
//   Blender by script (pipeline/blender_numpy/ships21.py: hulls lofted from sections, decks, castles, a hold under a hatch and its
//   stair, masts, furled sails and rigging), imported by 955 ships as Ship21.<Kind>.Hull (her decks, rails and hold: its triangles
//   as collision) and Ship21.<Kind>.Rig (seen only), with a gangplank (Ship21.Gangplank). Each pier's ship is a kind of its own
//   (five piers, five kinds, the order by the town's seed), moored along the pier on its +V side (the rowboats on the other), its
//   bow out, its middle off the pier by its half beam and a gap that keeps the gangplank at 25 degrees or less, from 10 m off the
//   quay (less where the harbour is too short for it). It rides light (moored empty): raised so its hold's floor stands 10 cm over the
//   waterline (the harbour's water is one sheet: under the waterline it would show inside the hold). The gangplank runs from the
//   pier's edge to the deck at the ship's gangway gap on the pier's side, 50 cm in. The ramps out of the water keep off every hull.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDTown.h"

namespace
{
	constexpr float RDP21WaterZ = -110.f;          // (RDPort.cpp's RDPortWaterZ)
	struct FRDShip21 { FString Kind; float Len = 0.f, Beam = 0.f, Raise = 0.f; FVector Landing = FVector::ZeroVector; };
	bool RDP21Parse(const FString& L, FRDShip21& S)
	{
		TArray<FString> P; L.ParseIntoArray(P, TEXT("|"));
		if (P.Num() < 7) return false;
		S.Kind = P[0]; S.Len = FCString::Atof(*P[1]); S.Beam = FCString::Atof(*P[2]); S.Raise = FCString::Atof(*P[3]);
		S.Landing = FVector(FCString::Atof(*P[4]), FCString::Atof(*P[5]), FCString::Atof(*P[6]));
		return S.Len > 0.f;
	}
}

bool ARDSection::ShipXf21(const FTownSpot& Sp, FTransform& Xf, FVector2D& Half, FString& Kind, FVector& PlankA, FVector& PlankB) const
{
	// (the harbour open only: a closed harbour's pier sides are walled by blockers the plank would meet (PR #178's review))
	if (!Generator || !Generator->bPortWaterOpen || Sp.Kind != TS_Ship || Sp.Bld < 0 || Generator->Ships21.Num() == 0) return false;
	const FTownSpot* Pier = TownSpots.FindByPredicate([&](const FTownSpot& P) { return P.Kind == TS_Pier && P.Bld == Sp.Bld; });
	if (!Pier) return false;
	// (the pier's kind: the pier's number turned by the town's seed: five piers, five kinds)
	const int32 Nk = Generator->Ships21.Num();
	const int32 Ki = (Sp.Bld + (int32)(FCrc::MemCrc32(&Seed, sizeof(Seed)) % (uint32)Nk)) % Nk;
	FRDShip21 S;
	if (!RDP21Parse(Generator->Ships21[Ki], S)) return false;
	Kind = S.Kind; Half = FVector2D(S.Len * 0.5f, S.Beam * 0.5f);
	const FVector U = FRotator(0, Pier->Yaw, 0).Vector(), V0 = FRotator(0, Pier->Yaw + 90.f, 0).Vector();
	const float Side = FVector::DotProduct(Sp.At - Pier->At, V0) >= 0.f ? 1.f : -1.f;
	const FVector V = V0 * Side;
	// (the harbour's reach out along the pier from its root: walked in 1 m steps while the point is over the harbour's water)
	const float M = Generator->TileSize;
	float Reach = 0.f;
	for (float D = 100.f; D < 20000.f; D += 100.f)
	{
		const FVector Q = Pier->At + U * D - GetActorLocation();
		const FIntPoint T(FMath::FloorToInt(Q.X / M), FMath::FloorToInt(Q.Y / M));
		if (!TownHarbour.Contains(T)) break;
		Reach = D;
	}
	const float Start = FMath::Clamp(Reach - 300.f - S.Len, 300.f, 1000.f);
	// (the deck at the gangway over the pier's top; the gap that keeps the plank at 25 degrees or less)
	const float PierTop = GetActorLocation().Z + 6.f;
	const float Water = GetActorLocation().Z + RDP21WaterZ;
	const float Rise = (Water + S.Raise + S.Landing.Z) - PierTop;
	const float Gap = FMath::Max(120.f, FMath::Abs(Rise) / FMath::Tan(FMath::DegreesToRadians(25.f)) - (S.Beam * 0.5f - FMath::Abs(S.Landing.Y)) - 50.f);
	// (the pier is two of the port's tiles wide: its side a tile from its middle (PR #178's review: taken as 150 cm, the knarr's hull stood 30 cm
	// into its pier and every plank began 1.6 m in from the pier's edge))
	const float PierHalf = M;
	const FVector C = Pier->At + U * (Start + S.Len * 0.5f) + V * (PierHalf + Gap + S.Beam * 0.5f);
	// (its bow out or in as the plan drew it)
	const bool bOut = FVector::DotProduct(FRotator(0, Sp.Yaw, 0).Vector(), U) >= 0.f;
	const float Yaw = bOut ? Pier->Yaw : Pier->Yaw + 180.f;
	Xf = FTransform(FRotator(0, Yaw, 0), FVector(C.X, C.Y, Water + S.Raise));
	// (the landing on the pier's side: the gangway gap's side whose point is nearer the pier)
	FVector L1 = Xf.TransformPosition(FVector(S.Landing.X, S.Landing.Y, S.Landing.Z)), L2 = Xf.TransformPosition(FVector(S.Landing.X, -S.Landing.Y, S.Landing.Z));
	const FVector Land = FVector::DotProduct(L1 - Pier->At, V) < FVector::DotProduct(L2 - Pier->At, V) ? L1 : L2;
	PlankB = Land + V * 50.f;          // (50 cm onto the deck)
	const float Along = FVector::DotProduct(Land - Pier->At, U);
	PlankA = FVector(Pier->At.X, Pier->At.Y, PierTop) + U * Along + V * (PierHalf - 10.f);          // (10 cm in from the pier's edge)
	return true;
}

bool ARDSection::NearShip21(const FVector& A, const FVector& B, float Margin) const
{
	for (const FTownSpot& Sp : TownSpots)
	{
		FTransform Xf; FVector2D H; FString K; FVector Pa, Pb;
		if (!ShipXf21(Sp, Xf, H, K, Pa, Pb)) continue;
		for (int32 I = 0; I <= 8; ++I)
		{
			const FVector L = Xf.InverseTransformPosition(FMath::Lerp(A, B, I / 8.f));
			if (FMath::Abs(L.X) < H.X + Margin && FMath::Abs(L.Y) < H.Y + Margin) return true;
		}
	}
	return false;
}

bool ARDSection::ShipBuild21(const FTownSpot& Sp)
{
	FTransform Xf; FVector2D H; FString K; FVector Pa, Pb;
	if (!ShipXf21(Sp, Xf, H, K, Pa, Pb)) return false;
	// (AddPiece's last argument forces no collision: the hull and the gangplank collide (she walks their decks, rails and hold), the rig not)
	AddPiece(FName(*FString::Printf(TEXT("Ship21.%s.Hull"), *K)), Xf, false);
	AddPiece(FName(*FString::Printf(TEXT("Ship21.%s.Rig"), *K)), Xf, true);
	// (the gangplank: its origin at its pier end on its underside, along +X, 600 cm long and 11 cm thick: its top meets the pier's)
	const FRDPiece* Gp = Generator->Piece(TEXT("Ship21.Gangplank"));
	const float Gl = Gp ? FMath::Max((float)Gp->Size.X, 1.f) : 600.f, Gt = Gp ? (float)Gp->Size.Z : 11.f;
	const FVector D = Pb - Pa;
	const FRotator Ro = D.Rotation();
	AddPiece(TEXT("Ship21.Gangplank"), FTransform(Ro, Pa - Ro.RotateVector(FVector(0, 0, Gt)), FVector(D.Size() / Gl, 1.f, 1.f)), false);
	return true;
}

TArray<FString> ARDDungeonGenerator::GetShips21() const
{
	// (tests: "<kind>|<x>|<y>|<z>|<yaw>|<half length>|<half beam>|<plank pier end x,y,z>|<plank deck end x,y,z>|<pier>")
	TArray<FString> Out;
	const ARDSection* S = const_cast<ARDDungeonGenerator*>(this)->GetSection(FIntPoint::ZeroValue);
	if (!S) return Out;
	for (const ARDSection::FTownSpot& Sp : S->TownSpots)
	{
		FTransform Xf; FVector2D H; FString K; FVector Pa, Pb;
		if (!S->ShipXf21(Sp, Xf, H, K, Pa, Pb)) continue;
		const FVector L = Xf.GetLocation();
		Out.Add(FString::Printf(TEXT("%s|%.0f|%.0f|%.0f|%.1f|%.0f|%.0f|%.0f,%.0f,%.0f|%.0f,%.0f,%.0f|%d"), *K, L.X, L.Y, L.Z, Xf.Rotator().Yaw, H.X, H.Y, Pa.X, Pa.Y, Pa.Z, Pb.X, Pb.Y, Pb.Z, Sp.Bld));
	}
	return Out;
}
