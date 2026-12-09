// The user's list of 2026-12-03 (docs/improvements22.txt, its plan docs/improvements22_plan.md), PR 7: the towers' designs.
//  - item 20: "there should be several different designs for the towers. for example, they should have different sized floors, different maximum
//    heights, different floor designs, and different exterior designs": six designs by the tower's seed (RDTowerDesign22): the floor's cells
//    (12 to 16 of 1.5 m), the floors (4 to 25), the storey's height, the plan of an office floor (cubicles, small offices, meeting rooms) and
//    the facade (a glass curtain, ribbon windows in concrete bands, brick with punched windows, glass between deep fins, a concrete grid, tiles
//    with tall windows); the city's skyscraper of that seed stands on the level's footprint (RDTownPlan.cpp), stacks as many floors and wears
//    the design's facing and exterior (RDHeaven.cpp, RDList22b.cpp; PR 7's review: the walled designs' storeys the facing's walls and windows,
//    the grid's columns, the spire's fins, HeavenTowerWalls22 / HeavenTowerColumns22)

#include "RD/RDDungeonGenerator.h"
#include "RD/RDList22.h"
#include "RD/RDSection.h"
#include "RD/RDTown.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarRDTowerDesigns22(TEXT("rd.TowerDesigns22"), 1,
	TEXT("The list of 2026-12-03 (item 20): 1 = six tower designs by the tower's seed (size, height, plan, facade); 0 = the one design of before"));

// (PR 7's review: 12 cells or more. PlanTower24 keeps the core's 4 cells and the corridor ring's 2 a side in the middle, leaving (N - 8) / 2
// cells of rooms along each facade: 10 cells left 1.5 m bands, and their desks and chairs stood in the facade; 12 leave 3 m. Even, or the two
// sides differ. Three sizes: 18, 21 and 24 m; the city's skyscraper stands on the same footprint (RDTowerTiles22))
static const FRDTowerDesign22 RDTowerDesigns22Table[RDTowerDesignCount22] = {
	//  name            cells  floors   storey  facade  cubicles  cut  meeting  facing
	{ TEXT("Curtain"),   14,    5, 11,   350.f,   0,      0.6f,    3,   0.35f,    7 },          // (the one of before: a glass curtain)
	{ TEXT("Ribbon"),    12,    8, 16,   340.f,   1,      1.0f,    3,   0.25f,   13 },          // (open plan: both long bands cubicles)
	{ TEXT("Loft"),      12,    4,  7,   380.f,   2,      0.0f,    2,   0.15f,    9 },          // (brick, small offices)
	{ TEXT("Spire"),     16,   15, 25,   360.f,   3,      0.5f,    4,   0.45f,    8 },          // (tall, dark glass between deep fins)
	{ TEXT("Grid"),      14,   10, 18,   350.f,   4,      0.3f,    3,   0.6f,     7 },          // (a concrete grid, meeting rooms)
	{ TEXT("Terrace"),   12,    6, 10,   370.f,   5,      0.4f,    2,   0.3f,    14 }           // (tiles with tall windows)
};

int32 RDTowerDesign22(uint32 Seed)
{
	if (!RDTowerDesignsOn22()) return -1;
	return (int32)((Seed * 2246822519u >> 9) % (uint32)RDTowerDesignCount22);
}

bool RDTowerDesignsOn22() { return CVarRDTowerDesigns22.GetValueOnGameThread() != 0; }

const FRDTowerDesign22* RDTowerDesignOf22(int32 D) { return D >= 0 && D < RDTowerDesignCount22 ? &RDTowerDesigns22Table[D] : nullptr; }

bool RDTowerWalled22(int32 D)
{
	// (the ribbon windows, the brick, the concrete grid and the tiles: the facing's own walls and windows; the curtain and the spire glass)
	const FRDTowerDesign22* T = RDTowerDesignOf22(D);
	return T && (T->Facade == 1 || T->Facade == 2 || T->Facade == 4 || T->Facade == 5);
}

int32 RDTowerTiles22(uint32 Seed, float TileSize)
{
	// (the level's floor, Cells x 150 cm, in the town's tiles: 12 cells 6 tiles of 3 m, 14 cells 7, 16 cells 8; the old design 7)
	const FRDTowerDesign22* D = RDTowerDesignOf22(RDTowerDesign22(Seed));
	if (!D) return 7;
	return FMath::Clamp(FMath::RoundToInt(D->Cells * 150.f / FMath::Max(TileSize, 100.f)), 5, 9);
}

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

TArray<FString> ARDDungeonGenerator::GetTowerDesignTable22() const
{
	// (PR 7's review: the table itself, for the tests to hold each level and each city tower against: "row|<i>|<name>|<cells>|<floors least>|
	// <most>|<storey>|<facade>|<cubicles>|<cut>|<meeting>|<facing>|<walled>|<city storey cm>")
	TArray<FString> Out;
	for (int32 I = 0; I < RDTowerDesignCount22; ++I)
	{
		const FRDTowerDesign22& D = RDTowerDesigns22Table[I];
		Out.Add(FString::Printf(TEXT("row|%d|%s|%d|%d|%d|%.0f|%d|%.2f|%d|%.2f|%d|%d|%.1f"), I, D.Name, D.Cells, D.FloorsMin, D.FloorsMax, D.Storey, D.Facade, D.Cubicles, D.Cut,
			D.Meeting, D.Facing, RDTowerWalled22(I) ? 1 : 0, TowerCityStep22(I)));
	}
	return Out;
}

float ARDDungeonGenerator::TowerCityStep22(int32 Design) const
{
	// (a city storey: the facing's walls (300 cm), or Heaven.TowerMid's height less the 22 cm each storey overlaps the one under it)
	if (RDTowerWalled22(Design)) return RDTowerWallStep22;
	const FRDPiece* Mid = Piece(TEXT("Heaven.TowerMid"));
	return Mid ? FMath::Max((float)Mid->Size.Z - 22.f, 100.f) : 400.f;
}

TArray<FString> ARDDungeonGenerator::GetTowerLook22(int32 BI) const
{
	// (PR 7's review: what the street sees of a skyscraper, read from the instances drawn: every instance standing in its footprint (60 cm
	// round it: the fins) over its lobby, by mesh: "look|<building>|<design>|<lobby top cm>" then "mesh|<mesh>|<materials;>|<instances>|
	// <storeys: its instances' heights told apart by 10 cm>|<lowest z>|<highest instance z>|<highest top z>", heights over the section)
	TArray<FString> Out;
	const ARDSection* S = GetSection(FIntPoint::ZeroValue);
	if (!S || !S->TownBlds.IsValidIndex(BI)) return Out;
	const ARDSection::FTownBld& B = S->TownBlds[BI];
	const float M = TileSize;
	const int32 Nx = B.DoorSide < 2 ? B.Max.X - B.Min.X : B.Max.Y - B.Min.Y, Ny = B.DoorSide < 2 ? B.Max.Y - B.Min.Y : B.Max.X - B.Min.X;
	FBox Foot(ForceInit);
	for (const float Sx : { -0.5f, 0.5f }) for (const float Sy : { -0.5f, 0.5f }) Foot += S->TownBldPoint24(B, Sx * Nx * M, Sy * Ny * M, 0.f);
	Foot = Foot.ExpandBy(FVector(60.f, 60.f, 0.f));
	const float Z0 = S->GetActorLocation().Z, Lobby = 2.f + FMath::Max(1, B.Storeys) * 300.f;
	Out.Add(FString::Printf(TEXT("look|%d|%d|%.0f|%d|%d"), BI, RDTowerDesign22(B.Seed), Lobby, Nx, Ny));
	struct FAcc { int32 N = 0; TSet<int32> Levels; float Lo = 1e9f, HiLoc = -1e9f, HiTop = -1e9f; FString Mats; };
	TMap<FString, FAcc> By;
	TArray<UInstancedStaticMeshComponent*> Isms; S->GetComponents<UInstancedStaticMeshComponent>(Isms);
	for (UInstancedStaticMeshComponent* Is : Isms)
	{
		if (!Is || !Is->GetStaticMesh() || !Is->IsVisible()) continue;
		const FBox Mb = Is->GetStaticMesh()->GetBoundingBox();
		for (int32 I = 0; I < Is->GetInstanceCount(); ++I)
		{
			FTransform T; Is->GetInstanceTransform(I, T, true);
			const FVector P = T.GetLocation();
			if (P.X <= Foot.Min.X || P.X >= Foot.Max.X || P.Y <= Foot.Min.Y || P.Y >= Foot.Max.Y || P.Z - Z0 < Lobby - 5.f) continue;
			// (the lobby's roof and the billboards on it stand at its top: a storey starts there or above, so the walls stacked from it count)
			FAcc& A = By.FindOrAdd(Is->GetStaticMesh()->GetName());
			if (A.N == 0)
				for (int32 Sl = 0; Sl < Is->GetNumMaterials(); ++Sl)
				{
					if (Sl) A.Mats += TEXT(";");
					A.Mats += Is->GetMaterial(Sl) ? Is->GetMaterial(Sl)->GetName() : FString(TEXT("none"));
				}
			++A.N; A.Levels.Add(FMath::RoundToInt((P.Z - Z0) / 10.f));
			A.Lo = FMath::Min(A.Lo, (float)(P.Z - Z0)); A.HiLoc = FMath::Max(A.HiLoc, (float)(P.Z - Z0));
			A.HiTop = FMath::Max(A.HiTop, (float)(Mb.TransformBy(T).Max.Z - Z0));
		}
	}
	for (const TPair<FString, FAcc>& Kv : By)
		Out.Add(FString::Printf(TEXT("mesh|%s|%s|%d|%d|%.0f|%.0f|%.0f"), *Kv.Key, *Kv.Value.Mats, Kv.Value.N, Kv.Value.Levels.Num(), Kv.Value.Lo, Kv.Value.HiLoc, Kv.Value.HiTop));
	return Out;
}

// ================================================================================================ the city's skyscraper: its exterior by design
bool ARDSection::HeavenTowerWalls22(int32 BI, float Top, int32 Floors)
{
	// (PR 7's review: "from the street every design is the same glass tower": a walled design's storeys are its facing's walls and windows
	// stacked from the lobby's top, a storey of 300 cm (the walls' own), the pattern by its facade: the ribbon a window every bay (bands of
	// wall between the storeys), the loft's brick a window every other bay, the grid tall glass every bay between full-height columns, the
	// terrace's tiles tall glass every other bay; pillars at the corners, a flat roof and the facing's parapet on top. No collision: no one
	// reaches them (Heaven.TowerMid had none either))
	const FTownBld& B = TownBlds[BI];
	const int32 Dz = RDTowerDesign22(B.Seed);
	const FRDTowerDesign22* D = RDTowerDesignOf22(Dz);
	if (!D || !RDTowerWalled22(Dz) || Floors <= 0) return false;
	const float M = Generator->TileSize, Step = RDTowerWallStep22;
	const int32 Nx = B.DoorSide < 2 ? B.Max.X - B.Min.X : B.Max.Y - B.Min.Y;
	const int32 Ny = B.DoorSide < 2 ? B.Max.Y - B.Min.Y : B.Max.X - B.Min.X;
	const float Hx = Nx * M * 0.5f, Hy = Ny * M * 0.5f;
	const float Yaw0 = TownBldYaw(B);
	auto WallT = [&](const FVector2D& P, const FVector2D& Out, float Z)
	{
		const FVector Ow = FRotator(0, Yaw0, 0).RotateVector(FVector(Out.X, Out.Y, 0));
		return FTransform(FRotator(0, Ow.Rotation().Yaw, 0), TownBldPoint(B, P.X, P.Y, Z));
	};
	const FName Wall = TownPiece(B, TEXT("Wall")), Win = TownPiece(B, TEXT("WallWindow"));
	const FName Win2 = Generator->Piece(TownPiece(B, TEXT("WallWindow2"))) ? TownPiece(B, TEXT("WallWindow2")) : Win;
	const FName Pillar = TownPiece(B, TEXT("Pillar"));
	struct FSide { FVector2D Out; int32 N; };
	const FSide Sides[4] = { { FVector2D(1, 0), Ny }, { FVector2D(-1, 0), Ny }, { FVector2D(0, 1), Nx }, { FVector2D(0, -1), Nx } };
	float Z = Top;
	for (int32 K = 0; K < Floors; ++K, Z += Step)
	{
		for (int32 Si = 0; Si < 4; ++Si)
			for (int32 T = 0; T < Sides[Si].N; ++T)
			{
				const FVector2D P = Si < 2 ? FVector2D(Sides[Si].Out.X * Hx, (T + 0.5f) * M - Hy) : FVector2D((T + 0.5f) * M - Hx, Sides[Si].Out.Y * Hy);
				const FName Nm = D->Facade == 1 ? Win : D->Facade == 2 ? (T % 2 ? Win : Wall) : D->Facade == 4 ? Win2 : (T % 2 ? Wall : Win2);
				AddPiece(Nm, WallT(P, Sides[Si].Out, Z), true);
			}
		for (int32 Cx = -1; Cx <= 1; Cx += 2)
			for (int32 Cy = -1; Cy <= 1; Cy += 2)
				AddPiece(Pillar, FTransform(FRotator(0, Yaw0, 0), TownBldPoint(B, Cx * Hx, Cy * Hy, Z)), true);
	}
	// (the grid's columns: one at every bay's edge the whole height)
	if (D->Facade == 4) HeavenTowerColumns22(BI, Top, Z, 0.f);
	// (the roof: a slab a tile and the facing's parapet round its edge)
	for (int32 I = 0; I < Nx; ++I)
		for (int32 J = 0; J < Ny; ++J)
			AddPiece(TEXT("Modern.Roof"), FTransform(FRotator(0, Yaw0, 0), TownBldPoint(B, (I + 0.5f) * M - Hx, (J + 0.5f) * M - Hy, Z)), true);
	const FName Par = TownPiece(B, TEXT("Parapet"));
	for (int32 Si = 0; Si < 4; ++Si)
		for (int32 T = 0; T < Sides[Si].N; ++T)
		{
			const FVector2D P = Si < 2 ? FVector2D(Sides[Si].Out.X * Hx, (T + 0.5f) * M - Hy) : FVector2D((T + 0.5f) * M - Hx, Sides[Si].Out.Y * Hy);
			AddPiece(Par, WallT(P, Sides[Si].Out, Z), true);
		}
	const FRDPiece* Pp = Generator->Piece(Par);
	HeavenTallestZ = FMath::Max(HeavenTallestZ, Z + (Pp ? (float)Pp->Size.Z : 112.f));
	return true;
}

void ARDSection::HeavenTowerColumns22(int32 BI, float Z0, float Z1, float Out)
{
	// (full-height columns at every bay's edge of each face, the facing's pillar stretched from Z0 to Z1 and stood Out cm proud of the face: the
	// grid's concrete, the spire's dark fins)
	const FTownBld& B = TownBlds[BI];
	const FName Pillar = TownPiece(B, TEXT("Pillar"));
	const FRDPiece* Pp = Generator->Piece(Pillar);
	if (!Pp || Z1 <= Z0 + 10.f) return;
	const float M = Generator->TileSize;
	const int32 Nx = B.DoorSide < 2 ? B.Max.X - B.Min.X : B.Max.Y - B.Min.Y;
	const int32 Ny = B.DoorSide < 2 ? B.Max.Y - B.Min.Y : B.Max.X - B.Min.X;
	const float Hx = Nx * M * 0.5f, Hy = Ny * M * 0.5f, Yaw0 = TownBldYaw(B);
	const float Sz = (Z1 - Z0) / FMath::Max((float)Pp->Size.Z, 10.f);
	for (int32 Si = 0; Si < 4; ++Si)
	{
		const int32 Nb = Si < 2 ? Ny : Nx;
		for (int32 T = 1; T < Nb; ++T)          // (the corners keep their own pillars)
		{
			const FVector2D P = Si == 0 ? FVector2D(Hx + Out, T * M - Hy) : Si == 1 ? FVector2D(-Hx - Out, T * M - Hy) : Si == 2 ? FVector2D(T * M - Hx, Hy + Out) : FVector2D(T * M - Hx, -Hy - Out);
			AddPiece(Pillar, FTransform(FRotator(0, Yaw0, 0), TownBldPoint(B, P.X, P.Y, Z0), FVector(1.f, 1.f, Sz)), true);
		}
	}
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
			auto Lay = [&](float D0, float D1, float Z0, float Z1, float B0, float B1, UMaterialInterface* M)
			{
				const float Sg = (Si == 0 || Si == 2) ? -1.f : 1.f;
				const float P0 = F + Sg * D0, P1 = F + Sg * D1;
				const FVector Mn = bX ? FVector(FMath::Min(P0, P1), B0, Z0) : FVector(B0, FMath::Min(P0, P1), Z0);
				const FVector Mx = bX ? FVector(FMath::Max(P0, P1), B1, Z1) : FVector(B1, FMath::Max(P0, P1), Z1);
				TowerBox24(Mn, Mx, M, true); ++TowerFacadeBoxes22;
			};
			// (the list of 2026-12-07, PR 8: "brick walls on the 5th floor ... must match the building's walls": each facade box stood through the
			// wall, its brick, concrete or tiles both outside and in. The part inside the face's line is the rooms' own paint (TowerWallMat24 while
			// the tower is built; rd.TowerLining25), the glass and the dark metal of the mullions and fins left whole; negative depths are inside)
			extern bool RDTowerLining25On();
			auto Box = [&](float D0, float D1, float Z0, float Z1, float B0, float B1, UMaterialInterface* M)
			{
				const bool bSolid = M && M != TowerGlassMat24.Get() && M != TowerDoorGlassMat24.Get() && M != Mat(2) && TowerWallMat24 && M != TowerWallMat24.Get();
				if (RDTowerLining25On() && bSolid && D0 < -0.5f && D1 > 0.5f)
				{
					Lay(D0, 0.f, Z0, Z1, B0, B1, TowerWallMat24.Get());
					Lay(0.f, D1, Z0, Z1, B0, B1, M);
					return;
				}
				Lay(D0, D1, Z0, Z1, B0, B1, M);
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
