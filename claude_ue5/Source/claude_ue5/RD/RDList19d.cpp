// The user's of 2026-11-29 (docs/improvements19_plan.md, piece 5): the packaged game's frame rate inside a home, in either mode.
//   -RDPerf (RDList16.cpp) measures each city's square and a street; it now also stands inside a home ("home", at noon): the enterable home
//   nearest the town's square, 2 m in from its door facing in, its door shut. In Closed Structures she is entered by the door first (its
//   level laid, her view isolated), as F at its door does. A line "home|<city>|<building>|<closed>|<entered>|<isolated>" says which it was,
//   written as the frame rate is filed; <isolated> is the share of the measured frames she was isolated in (a resident opening the door
//   mid-measure draws the street for a while). perf_doc.py files a Closed home only if she was entered and isolated throughout.
//   PerfHome19 gives 1 placed, 0 not yet, -1 no home to stand in, -2 not recorded for Closed, -3 its level never came.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDTown.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

namespace
{
	const FIntPoint RDL19dDir4[4] = { FIntPoint(-1, 0), FIntPoint(1, 0), FIntPoint(0, -1), FIntPoint(0, 1) };          // (RDBuilding17.cpp's)
}

int32 ARDDungeonGenerator::PerfHome19(APawn* P, APlayerController* PC)
{
	ARDSection* S = GetSection(FIntPoint::ZeroValue);
	if (!S || !P) return 0;
	if (Perf19For.Get() != S || Perf19Bld < 0)
	{
		Perf19For = S; Perf19Bld = -1; bPerf19Asked = false;
		const FVector2D Sq((S->TownSquare.Min.X + S->TownSquare.Max.X) * 0.5f, (S->TownSquare.Min.Y + S->TownSquare.Max.Y) * 0.5f);
		float Best = 1e18f;
		for (int32 I = 0; I < S->TownBlds.Num(); ++I)
		{
			const ARDSection::FTownBld& B = S->TownBlds[I];
			if (B.Kind != TK_Home || B.Door < 0 || !IsEnterable17(S, I)) continue;          // (a door to shut behind her (PR's review))
			const float D = FVector2D::DistSquared(FVector2D(B.DoorTile), Sq);
			if (D < Best) { Best = D; Perf19Bld = I; }
		}
		if (Perf19Bld < 0) return -1;
	}
	const ARDSection::FTownBld& B = S->TownBlds[Perf19Bld];
	const FVector Out(RDL19dDir4[B.DoorSide].X, RDL19dDir4[B.DoorSide].Y, 0.f);
	const FVector Door = S->LocalToWorld(B.DoorTile) + Out * (TileSize * 0.5f);
	const FVector At = Door - Out * 200.f + FVector(0.f, 0.f, 100.f);
	const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(-Out.Y, -Out.X));
	if (Closed17())
	{
		// (never a plain stand filed as Closed's: an unrecorded home is said so, and a level that never comes is given up on at once
		// (the building's own 15 s), not after the place's 240 s (the review))
		if (!S->Enterable17(Perf19Bld)) return -2;
		if (InBuilding17 != Perf19Bld)
		{
			if (!bPerf19Asked)
			{
				bPerf19Asked = true; P->SetActorLocation(Door + Out * 150.f + FVector(0.f, 0.f, 100.f), false, nullptr, ETeleportType::TeleportPhysics);
				if (!EnterBuilding17(Perf19Bld)) return -3;
			}
			else if (PendingBuilding17 < 0) return -3;
			return 0;
		}
		if (PendingBuilding17 >= 0 || IsCoverUp16()) return 0;
	}
	// (the user's of 2026-11-30: a town of empty shells: the home's inside is up there (RDList30.cpp))
	P->SetActorLocation(At + FVector(0.0, 0.0, Closed17() && S->BldFar30 ? ARDSection::Far30Up : 0.0), false, nullptr, ETeleportType::TeleportPhysics);
	if (ACharacter* Ch = Cast<ACharacter>(P)) Ch->GetCharacterMovement()->StopMovementImmediately();
	P->SetActorRotation(FRotator(0.f, Yaw, 0.f));
	if (PC) PC->SetControlRotation(FRotator(-8.f, Yaw, 0.f));
	if (B.Door >= 0 && S->IsTargetOpen(true, B.Door)) S->PushDoor(B.Door, At);
	return 1;
}

FString ARDDungeonGenerator::PerfHomeLine19(const FString& City) const
{
	return FString::Printf(TEXT("home|%s|%d|%d|%d|%.2f"), *City, Perf19Bld, Closed17() ? 1 : 0, InBuilding17 == Perf19Bld && Perf19Bld >= 0 ? 1 : 0,
		Perf16Frames.Num() > 0 ? float(Perf19IsoN) / Perf16Frames.Num() : 0.f);
}
