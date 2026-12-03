// The user's list of 2026-12-03 (docs/improvements22.txt, its plan docs/improvements22_plan.md), PR 7: the towers' designs.
//  - item 20: "there should be several different designs for the towers. for example, they should have different sized floors, different maximum
//    heights, different floor designs, and different exterior designs": six designs by the tower's seed (RDTowerDesign22): the floor's cells
//    (10 to 16 of 1.5 m), the floors (4 to 25), the storey's height, the plan of an office floor (cubicles, small offices, meeting rooms) and
//    the facade (a glass curtain, ribbon windows in concrete bands, brick with punched windows, glass between deep fins, a concrete grid, tiles
//    with tall windows); the city's skyscraper of that seed stacks as many floors and wears the design's facing (RDHeaven.cpp, RDList22b.cpp)

#include "RD/RDDungeonGenerator.h"
#include "RD/RDList22.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarRDTowerDesigns22(TEXT("rd.TowerDesigns22"), 1,
	TEXT("The list of 2026-12-03 (item 20): 1 = six tower designs by the tower's seed (size, height, plan, facade); 0 = the one design of before"));

static const FRDTowerDesign22 RDTowerDesigns22Table[6] = {
	//  name            cells  floors   storey  facade  cubicles  cut  meeting  facing
	{ TEXT("Curtain"),   14,    5, 11,   350.f,   0,      0.6f,    3,   0.35f,    7 },          // (the one of before: a glass curtain)
	{ TEXT("Ribbon"),    12,    8, 16,   340.f,   1,      1.0f,    3,   0.25f,   13 },          // (open plan: both long bands cubicles)
	{ TEXT("Loft"),      10,    4,  7,   380.f,   2,      0.0f,    2,   0.15f,    9 },          // (brick, small offices)
	{ TEXT("Spire"),     16,   15, 25,   360.f,   3,      0.5f,    4,   0.45f,    8 },          // (tall, dark glass between deep fins)
	{ TEXT("Grid"),      14,   10, 18,   350.f,   4,      0.3f,    3,   0.6f,     7 },          // (a concrete grid, meeting rooms)
	{ TEXT("Terrace"),   12,    6, 10,   370.f,   5,      0.4f,    2,   0.3f,    14 }           // (tiles with tall windows)
};

int32 RDTowerDesign22(uint32 Seed)
{
	if (CVarRDTowerDesigns22.GetValueOnGameThread() == 0) return -1;
	return (int32)((Seed * 2246822519u >> 9) % 6u);
}

const FRDTowerDesign22* RDTowerDesignOf22(int32 D) { return D >= 0 && D < 6 ? &RDTowerDesigns22Table[D] : nullptr; }

int32 RDTowerFloors22(uint32 Seed)
{
	const FRDTowerDesign22* D = RDTowerDesignOf22(RDTowerDesign22(Seed));
	if (!D) return 1 + 4 + (int32)(Seed % 7u);
	return D->FloorsMin + (int32)((Seed >> 3) % (uint32)(D->FloorsMax - D->FloorsMin + 1));
}

void ARDDungeonGenerator::ApplyTowerDesign22()
{
	// (the level's grid and storey from the design; kept for the build (PlanTower24, BuildTower24))
	TowerDesignNow22 = RDTowerDesign22((uint32)TowerSeedNow24);
	if (const FRDTowerDesign22* D = RDTowerDesignOf22(TowerDesignNow22))
	{
		TowerCells24 = D->Cells; TowerStoreyH24 = D->Storey;
		UE_LOG(LogTemp, Log, TEXT("RDL22 tower design %s: %d cells, %d floors, storey %.0f, facade %d"), D->Name, D->Cells, TowerFloorsNow24, D->Storey, D->Facade);
	}
}

FString ARDDungeonGenerator::GetTowerDesign22() const
{
	const FRDTowerDesign22* D = RDTowerDesignOf22(TowerDesignNow22);
	return FString::Printf(TEXT("design|%d|%s|%d|%d|%.0f|%d|%d"), TowerDesignNow22, D ? D->Name : TEXT("old"), TowerCells24, TowerFloorsNow24, TowerStoreyH24, D ? D->Facade : 0, TowerFacadeBoxes22);
}

TArray<FString> ARDDungeonGenerator::GetTowerDesigns22(int32 Seeds) const
{
	// (for the tests: the designs and floors of the first Seeds seeds, and of each of Heaven's towers)
	TArray<FString> Out;
	for (int32 S = 1; S <= Seeds; ++S)
	{
		const int32 D = RDTowerDesign22((uint32)S * 7919u);
		Out.Add(FString::Printf(TEXT("seed|%d|%d|%d"), S * 7919, D, RDTowerFloors22((uint32)S * 7919u)));
	}
	return Out;
}

void ARDDungeonGenerator::TowerFacade22(int32 K, float Z, float Top)
{
	// (the facade of floor K by the design: each cell of each side, between Z and the ceiling Top; the old curtain (facade 0) stays in BuildTower24)
	const FRDTowerDesign22* D = RDTowerDesignOf22(TowerDesignNow22);
	if (!D) return;
	const int32 N = TowerCells24;
	const float C = TowerCellSize24, H = TowerStoreyH24, Hw = N * C * 0.5f;
	auto Mat = [&](int32 I) -> UMaterialInterface* { return TowerFacadeMats22.IsValidIndex(I) && TowerFacadeMats22[I] ? TowerFacadeMats22[I].Get() : TowerConcreteMat24.Get(); };
	// (materials: 0 concrete, 1 brick, 2 dark metal, 3 a wall with trim, 4 tiles, 5 plaster)
	for (int32 Si = 0; Si < 4; ++Si)
		for (int32 T = 0; T < N; ++T)
		{
			const float A0 = T * C - Hw, A1 = (T + 1) * C - Hw;
			const bool bX = Si < 2;
			const float F = Si == 0 || Si == 2 ? -Hw : Hw;
			// (a box across the cell between depths D0 and D1 out of the face line, heights Z0 and Z1)
			auto Box = [&](float D0, float D1, float Z0, float Z1, float B0, float B1, UMaterialInterface* M)
			{
				const float Sg = (Si == 0 || Si == 2) ? -1.f : 1.f;
				const float P0 = F + Sg * D0, P1 = F + Sg * D1;
				const FVector Mn = bX ? FVector(FMath::Min(P0, P1), B0, Z0) : FVector(B0, FMath::Min(P0, P1), Z0);
				const FVector Mx = bX ? FVector(FMath::Max(P0, P1), B1, Z1) : FVector(B1, FMath::Max(P0, P1), Z1);
				TowerBox24(Mn, Mx, M, true); ++TowerFacadeBoxes22;
			};
			const bool bEntry = K == 0 && Si == 2 && (T == N / 2 - 1 || T == N / 2);
			if (bEntry) { Box(-4.f, 4.f, Z, Top, A0, A1, TowerDoorGlassMat24); continue; }
			switch (D->Facade)
			{
			case 1:          // (ribbon windows: concrete bands under and over a strip of glass)
				Box(-12.f, 12.f, Z, Z + 95.f, A0, A1, Mat(0));
				Box(-4.f, 4.f, Z + 95.f, Z + H - 95.f, A0, A1, TowerGlassMat24);
				Box(-12.f, 12.f, Z + H - 95.f, Top, A0, A1, Mat(0));
				if (T % 2 == 0) Box(-8.f, 8.f, Z + 95.f, Z + H - 95.f, A0 - 3.f, A0 + 3.f, Mat(2));
				break;
			case 2:          // (brick, a window every other cell)
				if (T % 2 == 1)
				{
					Box(-14.f, 14.f, Z, Z + 100.f, A0, A1, Mat(1)); Box(-4.f, 4.f, Z + 100.f, Z + 250.f, A0 + 20.f, A1 - 20.f, TowerGlassMat24);
					Box(-14.f, 14.f, Z + 250.f, Top, A0, A1, Mat(1));
					Box(-14.f, 14.f, Z + 100.f, Z + 250.f, A0, A0 + 20.f, Mat(1)); Box(-14.f, 14.f, Z + 100.f, Z + 250.f, A1 - 20.f, A1, Mat(1));
					Box(-20.f, 20.f, Z + 92.f, Z + 100.f, A0 + 16.f, A1 - 16.f, Mat(0));          // (the sill)
				}
				else Box(-14.f, 14.f, Z, Top, A0, A1, Mat(1));
				break;
			case 3:          // (dark glass between deep fins)
				Box(-4.f, 4.f, Z, Top, A0, A1, TowerGlassMat24);
				Box(-6.f, 45.f, Z, Z + H, A0 - 4.f, A0 + 4.f, Mat(2));
				Box(-8.f, 8.f, Z, Z + 14.f, A0, A1, Mat(2));
				break;
			case 4:          // (a concrete grid: each cell a frame round its glass)
				Box(-4.f, 4.f, Z + 60.f, Top - 50.f, A0 + 18.f, A1 - 18.f, TowerGlassMat24);
				Box(-16.f, 16.f, Z, Z + 60.f, A0, A1, Mat(0)); Box(-16.f, 16.f, Top - 50.f, Top, A0, A1, Mat(0));
				Box(-16.f, 16.f, Z + 60.f, Top - 50.f, A0, A0 + 18.f, Mat(0)); Box(-16.f, 16.f, Z + 60.f, Top - 50.f, A1 - 18.f, A1, Mat(0));
				break;
			case 5:          // (tiles with a tall narrow window in each cell)
				Box(-12.f, 12.f, Z, Z + 40.f, A0, A1, Mat(4)); Box(-12.f, 12.f, Top - 30.f, Top, A0, A1, Mat(4));
				Box(-12.f, 12.f, Z + 40.f, Top - 30.f, A0, A0 + 35.f, Mat(4)); Box(-12.f, 12.f, Z + 40.f, Top - 30.f, A1 - 35.f, A1, Mat(4));
				Box(-4.f, 4.f, Z + 40.f, Top - 30.f, A0 + 35.f, A1 - 35.f, TowerGlassMat24);
				break;
			default: break;
			}
			// (the slab's edge between storeys, in the facade's own stuff)
			if (D->Facade != 0) Box(-10.f, 10.f, Top, Z + H, A0, A1, D->Facade == 2 ? Mat(1) : D->Facade == 5 ? Mat(4) : Mat(0));
		}
}
