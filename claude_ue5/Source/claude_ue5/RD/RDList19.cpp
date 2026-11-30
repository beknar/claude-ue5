// The user's of 2026-11-29 (docs/improvements19_plan.md, piece 2): a room she is in is lit and clear, in either mode for buildings.
//   - Lit: a town building's lights burn while she stands in it, as for one of its people awake there (RDTownGame.cpp's TickTownLights;
//     the wild houses' lamps always burn). rd.LitWhenIn 0: only its people light it, as before.
//   - Clear: inside a building (a town's under its roof (a city's middle hall under its walk), or a wild one's walls) the fog the world thickens round her (the fog weather's,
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

int32 ARDDungeonGenerator::HerTownBuilding19(const FVector& L) const
{
	// (the town building she is inside: under its roof and not burned (a burned house has no roof); the city's middle hall (Brokenspire's
	// castle, the cathedral, the foundry, the Sluice House, the Spire, the research facility: PR #158's review) under its wall walk where it
	// has one, else under 25 m)
	if (!bTown) return -1;
	const ARDSection* S = GetSection(FIntPoint::ZeroValue);
	if (!S) return -1;
	// (the user's of 2026-11-30: up there she is in the building under her, at the town's height (RDList30.cpp))
	if (S->IsUp30(L)) return HerTownBuilding19(L - FVector(0.0, 0.0, ARDSection::Far30Up));
	const int32 BI = S->TownBuildingAt(L);
	if (BI < 0 || !S->TownBlds.IsValidIndex(BI) || S->TownBlds[BI].State == 1) return -1;
	const float Z0 = S->GetActorLocation().Z;
	const float Top = BI == S->CastleBld ? (S->CastleWalkZ > Z0 + 100.f ? S->CastleWalkZ - 50.f : Z0 + 2500.f) : Z0 + 2.f + S->TownBlds[BI].Storeys * 300.f + 20.f;
	return L.Z < Top ? BI : -1;
}

int32 ARDDungeonGenerator::WildBuildingAt19(const FVector& At) const
{
	// (a wild building's walls, turned with it: Closed Structures' own test of its room (RDList17f.cpp), one rule for both (PR #158's review))
	// (the user's of 2026-11-30: up there, the building under her on the ground (RDList30.cpp))
	const FVector Ag = At.Z > ARDSection::Far30Up * 0.5 ? At - FVector(0.0, 0.0, ARDSection::Far30Up) : At;
	for (int32 I = 0; I < WildBlds17.Num(); ++I)
		if (WildBlds17[I].C.IsValid() && WildRoomAt17(I, Ag, 0.f)) return I;
	return -1;
}

bool ARDDungeonGenerator::IsHerIndoors19() const
{
	if (CVarRDClearIndoors19.GetValueOnGameThread() == 0) return false;
	const APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Her) return false;
	const FVector L = Her->GetActorLocation();
	return HerTownBuilding19(L) >= 0 || (bWild && WildBuildingAt19(L) >= 0);
}

FString ARDDungeonGenerator::GetIndoors19() const
{
	// (tests: "<indoors now>|<the ease, 0 to 1>|<her town building>|<her wild building>")
	const APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0);
	const ARDSection* S = bTown ? GetSection(FIntPoint::ZeroValue) : nullptr;
	const FVector L = Her ? Her->GetActorLocation() : FVector::ZeroVector;
	return FString::Printf(TEXT("%d|%.2f|%d|%d"), IsHerIndoors19() ? 1 : 0, Indoor19, S && Her ? S->TownBuildingAt(L) : -1, Her && bWild ? WildBuildingAt19(L) : -1);
}
