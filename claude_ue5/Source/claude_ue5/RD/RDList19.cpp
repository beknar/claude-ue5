// The user's of 2026-11-29 (docs/improvements19_plan.md, piece 2): a room she is in is lit and clear, in either mode for buildings.
//   - Lit: a town building's lights burn while she stands in it, as for one of its people awake there (RDTownGame.cpp's TickTownLights;
//     the wild houses' lamps always burn). rd.LitWhenIn 0: only its people light it, as before.
//   - Clear: inside a building (a town's under its roof, or a wild one's walls) the fog the world thickens round her (the fog weather's,
//     the rain's, the port's and the scenery's mist) eases out within half a second (RDSky.cpp's ApplySky7), and back as she goes out.
//     There is one fog for the world: through an open door the street is seen through the lighter fog too. rd.ClearIndoors 0: never.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDWild.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"

namespace
{
	TAutoConsoleVariable<int32> CVarRDLitWhenIn19(TEXT("rd.LitWhenIn"), 1, TEXT("A town building's lights burn while she is in it (1), or only while one of its people is awake in it (0)"));
	TAutoConsoleVariable<int32> CVarRDClearIndoors19(TEXT("rd.ClearIndoors"), 1, TEXT("Inside a building the fog round her eases out (1), or stays (0)"));
}

bool ARDDungeonGenerator::LitWhenIn19() { return CVarRDLitWhenIn19.GetValueOnGameThread() != 0; }

int32 ARDDungeonGenerator::WildBuildingAt19(const FVector& At) const
{
	// (a wild building's walls, turned with it: its record's room (Mn, Mx in its own frame from O, turned by Yaw), from its floor to 4 m over it)
	for (int32 I = 0; I < WildBlds17.Num(); ++I)
	{
		const FWildBld17& B = WildBlds17[I];
		if (!B.C.IsValid()) continue;
		const FVector L = FRotator(0.f, -B.Yaw, 0.f).RotateVector(At - B.O);
		if (L.X >= B.Mn.X && L.X <= B.Mx.X && L.Y >= B.Mn.Y && L.Y <= B.Mx.Y && At.Z > B.Floor - 50.f && At.Z < B.Floor + 400.f) return I;
	}
	return -1;
}

bool ARDDungeonGenerator::IsHerIndoors19() const
{
	if (CVarRDClearIndoors19.GetValueOnGameThread() == 0) return false;
	const APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Her) return false;
	const FVector L = Her->GetActorLocation();
	if (bTown)
		if (const ARDSection* S = GetSection(FIntPoint::ZeroValue))
		{
			const int32 BI = S->TownBuildingAt(L);
			if (BI >= 0 && BI != S->CastleBld && S->TownBlds.IsValidIndex(BI) && S->TownBlds[BI].State != 1)          // (a burned house has no roof)
				return L.Z < S->GetActorLocation().Z + 2.f + S->TownBlds[BI].Storeys * 300.f + 20.f;          // (under its roof)
		}
	return bWild && WildBuildingAt19(L) >= 0;
}

FString ARDDungeonGenerator::GetIndoors19() const
{
	// (tests: "<indoors now>|<the ease, 0 to 1>|<her town building>|<her wild building>")
	const APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0);
	const ARDSection* S = bTown ? GetSection(FIntPoint::ZeroValue) : nullptr;
	const FVector L = Her ? Her->GetActorLocation() : FVector::ZeroVector;
	return FString::Printf(TEXT("%d|%.2f|%d|%d"), IsHerIndoors19() ? 1 : 0, Indoor19, S && Her ? S->TownBuildingAt(L) : -1, Her && bWild ? WildBuildingAt19(L) : -1);
}
