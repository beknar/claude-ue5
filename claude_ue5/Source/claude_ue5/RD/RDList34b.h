// The user's list of 2026-12-28 (docs/improvements34_plan.md), PR 3: what is laid on furniture stands on the furniture's own faces (RDList34b.cpp).
#pragma once

#include "CoreMinimal.h"

class UStaticMesh;

/** rd.Rest34 */
bool RDRest34On();

/** how far a floor piece is laid higher, so that its stones' faces and not its highest corner are at the height things stand at */
double RDFloorLift34(const UStaticMesh* Mesh, const FTransform& Adjust, const FVector& Size);

/** the pieces a set (or a tower) has standing, and the setting down of what is laid on them */
struct FRDRest34
{
	struct FPiece
	{
		const UStaticMesh* Mesh = nullptr;
		FTransform Xf, T;                    // (its mesh's, and the piece's own before its Adjust)
		FVector2D Lo = FVector2D::ZeroVector, Hi = FVector2D::ZeroVector;
		float H = 0.f;                       // (its box's height, where things were laid)
		TArray<FVector> Moved;               // (x, y in its frame, half the width of what was set down there)
	};
	TArray<FPiece> Pieces;
	TMap<FIntPoint, TArray<int32>> Grid;
	bool bLast = false, bGone = false;
	FVector LastFrom = FVector::ZeroVector, LastDelta = FVector::ZeroVector;
	/** how many things were set down since the last Reset of the count */
	int32 Set_ = 0, Left = 0;          // (and how many left out)

	void Reset();
	/** a piece standing: kept if it is furniture by its size */
	void Note(const UStaticMesh* Mesh, const FTransform& Adjust, const FVector& Size, const FTransform& T);
	/** a thing about to be laid at T (Size: its own width and depth): 0 it is on no piece's box top, 1 on one (T moved onto its faces), 2 there is no
	 *  place for it: leave it out */
	int32 Set(FTransform& T, const FVector2D& Size, const TCHAR* What, bool bLoose = false);
	/** a part of a square's stand about to be laid at T (its place in the stand is in its Adjust): one that stands on another part and does not touch it is
	 *  set down on it; false: no place for it, leave it out */
	bool Stand(FTransform& T, const UStaticMesh* Mesh, const FTransform& Adjust, const TCHAR* What);
	/** a flame or a light over the thing last set down goes with it */
	FVector Follow(const FVector& P) const;
	/** whether P is within Up over the thing last left out for want of a place */
	bool Gone(const FVector& P, double Up) const { return bGone && FVector::DistSquared2D(P, LastFrom) < 25.0 && P.Z > LastFrom.Z - 1.0 && P.Z < LastFrom.Z + Up; }
};
