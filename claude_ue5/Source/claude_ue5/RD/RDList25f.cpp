// The user's list of 2026-12-07 (docs/improvements25.txt, its plan docs/improvements25_plan.md), PR 8: Heaven's towers (972 tower, 972 town).
//  - "untextured upper floors ... the light is blinding": the tower's boxes are the engine's cube stretched over a cell or a wall, and the pack's
//    materials are laid by their UVs, so one repeat of their texture covered a whole 1.5 m cell or 3.5 m wall; list 23's surfaces (laid by the
//    world's position) on its floors, walls and ceilings (rd.TowerSurf25), its point lights scaled (rd.TowerLight25) and its ceiling lights'
//    lit face dimmed (972's Tower.CeilingLight25)
//  - "brick walls on the 5th floor": a walled facade's boxes stood through the wall, brick inside as out; lined inside (rd.TowerLining25,
//    RDList22e.cpp)
//  - "lights in mid-air": the tower's lights hung 38 cm under the slab's top, under a ceiling 30 cm under it; Heaven's ceiling panels at a
//    storey's slab's underside where the ceiling was the roof's 30 cm higher, or a building's with no core metres higher (rd.HangLights25)
//  - the conference room's table clear of its doorway (rd.TowerTable25), every office a desk, a chair and storage (rd.TowerOffice25), the
//    rooms' doors (glass with a bar where the room's walls are glass), the bathrooms and conference rooms signed, the exit sign, the tower's
//    name in its lobby and over its door in the street (rd.TowerDoors25, rd.TowerSigns25)
//  - the lobby level with the street (rd.TowerLobby25, RDTower24.cpp's capture), people on her floor by day (rd.TowerPeople25), rd.GoTo out of
//    a tower (rd.GoTo25, RDTownGame.cpp)
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDTown.h"
#include "RD/RDList22.h"
#include "RD/RDGameInstance.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/BoxComponent.h"
#include "Animation/AnimationAsset.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ScopeExit.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList25f, Log, All);

static TAutoConsoleVariable<int32> CVarRDTowerSurf25(TEXT("rd.TowerSurf25"), 1,
	TEXT("The list of 2026-12-07, PR 8: 1 = the tower level's floors, walls and ceilings in list 23's surfaces (972 tower), its ceiling lights dimmed; 0 = the pack's materials of before (a tower built after it changes)"));
// (t25e: at 0.45 (270 cd) an office on floor 1 read 9 % of its room clipped with the exposure held, its walls at 250 of 255; 0.15 is 90 cd, the
// town's rooms' lights' strength (60 to 80 cd, RDList23f.cpp))
static TAutoConsoleVariable<float> CVarRDTowerLight25(TEXT("rd.TowerLight25"), 0.15f,
	TEXT("PR 8: the tower level's point lights scaled by this (1: as before; a tower built after it changes)"));
static TAutoConsoleVariable<int32> CVarRDHangLights25(TEXT("rd.HangLights25"), 1,
	TEXT("PR 8: 1 = the tower's and Heaven's ceiling lights under the ceiling's own face; 0 = at the heights of before (a building built after it changes)"));
static TAutoConsoleVariable<int32> CVarRDTowerLining25(TEXT("rd.TowerLining25"), 1,
	TEXT("PR 8: 1 = a walled facade's inside lined in the rooms' paint; 0 = its brick, concrete or tiles inside as out"));
static TAutoConsoleVariable<int32> CVarRDTowerOffice25(TEXT("rd.TowerOffice25"), 1,
	TEXT("PR 8: 1 = every tower office a desk, a chair and storage, found off its doorways; 0 = the furnishing of before"));
static TAutoConsoleVariable<int32> CVarRDTowerTable25(TEXT("rd.TowerTable25"), 1,
	TEXT("PR 8: 1 = a meeting room's table and chairs placed off its doorways' cells; 0 = the table at the room's middle as before"));
static TAutoConsoleVariable<int32> CVarRDTowerDoors25(TEXT("rd.TowerDoors25"), 1,
	TEXT("PR 8: 1 = the tower's offices, bathrooms, conference rooms, closets and datacentres their doors (open as someone comes near); 0 = open doorways"));
static TAutoConsoleVariable<int32> CVarRDTowerSigns25(TEXT("rd.TowerSigns25"), 1,
	TEXT("PR 8: 1 = the bathrooms' and conference rooms' signs, the lobby's EXIT and the tower's name (in its lobby and over its door in Heaven); 0 = none"));
static TAutoConsoleVariable<int32> CVarRDTowerLobby25(TEXT("rd.TowerLobby25"), 1,
	TEXT("PR 8: 1 = the tower's lowest window picture taken at its lobby (the street level); 0 = at 12 % of its floors as before"));
static TAutoConsoleVariable<int32> CVarRDTowerPeople25(TEXT("rd.TowerPeople25"), 1,
	TEXT("PR 8: 1 = people on her floor of a tower by day (at desks, in meetings, technicians, walkers); 2 = by day whatever the hour; 0 = none"));
static TAutoConsoleVariable<int32> CVarRDTowerPeopleMax25(TEXT("rd.TowerPeopleMax25"), 40,
	TEXT("PR 8: the most people laid on a tower's floor"));
static TAutoConsoleVariable<int32> CVarRDGoTo25(TEXT("rd.GoTo25"), 1,
	TEXT("PR 8: 1 = rd.GoTo from a dungeon of the town (a tower) travels once the way back is done, forced; 0 = as before (it travelled before the way back put her at the door)"));

bool RDTowerSurf25On() { return CVarRDTowerSurf25.GetValueOnGameThread() != 0; }
float RDTowerLightScale25() { return FMath::Clamp(CVarRDTowerLight25.GetValueOnGameThread(), 0.f, 4.f); }
bool RDHangLights25On() { return CVarRDHangLights25.GetValueOnGameThread() != 0; }
bool RDTowerLining25On() { return CVarRDTowerLining25.GetValueOnGameThread() != 0; }
bool RDTowerOffice25On() { return CVarRDTowerOffice25.GetValueOnGameThread() != 0; }
bool RDTowerTable25On() { return CVarRDTowerTable25.GetValueOnGameThread() != 0; }
bool RDTowerDoors25On() { return CVarRDTowerDoors25.GetValueOnGameThread() != 0; }
bool RDTowerSigns25On() { return CVarRDTowerSigns25.GetValueOnGameThread() != 0; }
bool RDTowerLobby25On() { return CVarRDTowerLobby25.GetValueOnGameThread() != 0; }
bool RDGoTo25On() { return CVarRDGoTo25.GetValueOnGameThread() != 0; }

namespace RDL25f
{
	// (RDTower24.cpp's room kinds: change one, change the other)
	constexpr uint8 KLobby = 1, KOffice = 2, KCubicles = 3, KMeeting = 4, KBath = 5, KCloset = 6, KCafe = 7, KData = 8, KExec = 9, KBoard = 10, KReception = 11, KBreak = 12;
	const FIntPoint Dir4[4] = { FIntPoint(-1, 0), FIntPoint(1, 0), FIntPoint(0, -1), FIntPoint(0, 1) };
	const TCHAR* const Paints[4] = { TEXT("White"), TEXT("OffWhite"), TEXT("LightGrey"), TEXT("Greige") };
	const TCHAR* const Carpets[3] = { TEXT("CarpetGrey"), TEXT("CarpetBeige"), TEXT("CarpetTaupe") };

	/** a piece's footprint (front +X, centred: Size.X along its yaw) as a box, grown by Grow */
	FBox2D Foot(const FVector& At, float Yaw, const FVector& Size, float Grow)
	{
		const FVector F = FRotator(0.f, Yaw, 0.f).Vector();
		const float Hx = (FMath::Abs(F.X) * Size.X + FMath::Abs(F.Y) * Size.Y) * 0.5f + Grow;
		const float Hy = (FMath::Abs(F.Y) * Size.X + FMath::Abs(F.X) * Size.Y) * 0.5f + Grow;
		return FBox2D(FVector2D(At.X - Hx, At.Y - Hy), FVector2D(At.X + Hx, At.Y + Hy));
	}
	bool Overlap(const FBox2D& A, const FBox2D& B) { return A.Min.X < B.Max.X && A.Max.X > B.Min.X && A.Min.Y < B.Max.Y && A.Max.Y > B.Min.Y; }
	bool Inside(const FBox2D& In, const FBox2D& B) { return B.Min.X >= In.Min.X && B.Min.Y >= In.Min.Y && B.Max.X <= In.Max.X && B.Max.Y <= In.Max.Y; }
	FString BoxS(const FBox2D& B) { return FString::Printf(TEXT("%.0f|%.0f|%.0f|%.0f"), B.Min.X, B.Min.Y, B.Max.X, B.Max.Y); }
	/** the tower's name's key for its plates ("Meridian Tower": NAME_MERIDIAN) */
	FString NameKey(const FString& Name)
	{
		FString First = Name; int32 Sp;
		if (Name.FindChar(TEXT(' '), Sp)) First = Name.Left(Sp);
		return FString(TEXT("NAME_")) + First.ToUpper();
	}
	UAnimationAsset* Clip(const FRDTownsfolkDef& D, std::initializer_list<const TCHAR*> Names, FName& Out)
	{
		for (const TCHAR* N : Names) if (const TObjectPtr<UAnimationAsset>* A = D.WorkClips.Find(FName(N)); A && *A) { Out = FName(N); return A->Get(); }
		return nullptr;
	}
	/** a lamp's top measured against the lowest horizontal face over it among Ceils (boxes): the gap (cm), or a big number when none */
	float GapOver(const FBox& Lamp, const TArray<FBox>& Ceils, const TMultiMap<FIntPoint, int32>& Grid, float Cell)
	{
		const FVector C = Lamp.GetCenter();
		const FIntPoint Gk(FMath::FloorToInt(C.X / Cell), FMath::FloorToInt(C.Y / Cell));
		TArray<int32> Hits; Grid.MultiFind(Gk, Hits);
		float Best = 1e9f;
		for (const int32 I : Hits)
		{
			const FBox& B = Ceils[I];
			if (C.X < B.Min.X || C.X > B.Max.X || C.Y < B.Min.Y || C.Y > B.Max.Y || B.Min.Z < Lamp.Max.Z - 3.f) continue;
			Best = FMath::Min(Best, (float)(B.Min.Z - Lamp.Max.Z));
		}
		return Best;
	}
	void GridAdd(TMultiMap<FIntPoint, int32>& Grid, const FBox& B, int32 I, float Cell)
	{
		for (int32 X = FMath::FloorToInt(B.Min.X / Cell); X <= FMath::FloorToInt(B.Max.X / Cell); ++X)
			for (int32 Y = FMath::FloorToInt(B.Min.Y / Cell); Y <= FMath::FloorToInt(B.Max.Y / Cell); ++Y) Grid.Add(FIntPoint(X, Y), I);
	}
	/** lamps against ceilings: "lamps25|<lamps>|<with a ceiling over>|<gap over 3 cm>|<largest gap>|<lowest gap>" and the worst ten "lamp25|<x>|<y>|<top>|<gap>|<mesh>" */
	void LampLines(const TArray<TPair<FBox, FString>>& Lamps, const TArray<FBox>& Ceils, TArray<FString>& Out)
	{
		TMultiMap<FIntPoint, int32> Grid;
		const float Cell = 300.f;
		for (int32 I = 0; I < Ceils.Num(); ++I) GridAdd(Grid, Ceils[I], I, Cell);
		int32 With = 0, Over = 0; float Hi = -1e9f, Lo = 1e9f;
		TArray<TPair<float, FString>> Worst;
		for (const TPair<FBox, FString>& L : Lamps)
		{
			const float G = GapOver(L.Key, Ceils, Grid, Cell);
			if (G > 1e8f) { Worst.Add(TPair<float, FString>(1e8f, FString::Printf(TEXT("lamp25|%.0f|%.0f|%.1f|none|%s"), L.Key.GetCenter().X, L.Key.GetCenter().Y, L.Key.Max.Z, *L.Value))); continue; }
			++With; Hi = FMath::Max(Hi, G); Lo = FMath::Min(Lo, G);
			if (G > 3.f) ++Over;
			Worst.Add(TPair<float, FString>(G, FString::Printf(TEXT("lamp25|%.0f|%.0f|%.1f|%.1f|%s"), L.Key.GetCenter().X, L.Key.GetCenter().Y, L.Key.Max.Z, G, *L.Value)));
		}
		Out.Add(FString::Printf(TEXT("lamps25|%d|%d|%d|%.1f|%.1f"), Lamps.Num(), With, Over, With ? Hi : -1.f, With ? Lo : -1.f));
		Worst.Sort([](const TPair<float, FString>& A, const TPair<float, FString>& B) { return A.Key > B.Key; });
		for (int32 I = 0; I < FMath::Min(10, Worst.Num()); ++I) Out.Add(Worst[I].Value);
	}
}

// ================================================================================================ the surfaces
UMaterialInterface* ARDDungeonGenerator::TowerSurf25(const TCHAR* Key) const
{
	const TObjectPtr<UMaterialInterface>* M = TowerSurfaces25.Find(FName(Key));
	return M && *M ? M->Get() : nullptr;
}

void ARDDungeonGenerator::TowerSurfSwap25(bool bIn)
{
	TObjectPtr<UMaterialInterface>* Slots[9] = { &TowerWallMat24, &TowerTileWallMat24, &TowerCoreMat24, &TowerFloorMat24, &TowerLobbyFloorMat24, &TowerTileMat24, &TowerWoodMat24,
		&TowerConcreteMat24, &TowerCeilMat24 };
	if (!bIn)
	{
		if (TowerSurfWas25.Num() == 9) for (int32 I = 0; I < 9; ++I) *Slots[I] = TowerSurfWas25[I];
		TowerSurfWas25.Reset();
		return;
	}
	TowerSurfWas25.Reset();
	if (!RDTowerSurf25On() || TowerSurfaces25.Num() == 0)
	{
		TowerLines25.Add(FString::Printf(TEXT("surf25|0|%d"), TowerSurfaces25.Num()));
		return;
	}
	// (one paint and one carpet a tower, by its seed (as a Heaven building's one paint, RDList23i.cpp); the corridor carpeted as its offices;
	// the bathrooms' walls tiled, their floors dark tiles; the cafeteria's floor tiles; the datacentre and closets concrete)
	const uint32 H = HashCombine(GetTypeHash((uint32)TowerSeedNow24 ^ 0x25F00Du), 0x25u);
	const FString Paint = FString::Printf(TEXT("Paint.%s"), RDL25f::Paints[H % 4u]);
	const FString Carpet = FString::Printf(TEXT("Floor23.%s"), RDL25f::Carpets[(H >> 4) % 3u]);
	const FString Keys[9] = { Paint, TEXT("Floor23.TileWhite"), TEXT("Paint.LightGrey"), Carpet, TEXT("Floor23.Terrazzo"), TEXT("Floor23.TileDark"), TEXT("Floor23.TileBeige"),
		TEXT("Floor23.Concrete"), TEXT("Ceil23") };
	FString Got;
	for (int32 I = 0; I < 9; ++I)
	{
		TowerSurfWas25.Add(*Slots[I]);
		if (UMaterialInterface* M = TowerSurf25(*Keys[I])) { *Slots[I] = M; Got += Keys[I] + TEXT(";"); }
		else Got += Keys[I] + TEXT("=missing;");
	}
	TowerLines25.Add(FString::Printf(TEXT("surf25|1|%d|%s|%s|%s"), TowerSurfaces25.Num(), *Paint, *Carpet, *Got));
}

void ARDDungeonGenerator::TowerCeilLamp25(const FVector& P)
{
	// (the ceiling's face over storey K - 1 is 30 cm under the slab's top at P.Z (BuildTower24: the board from -30 to -26); the lamp's foot is its
	// height under it. Its lit face dimmed where 972 made the piece)
	const FName L25(TEXT("Tower.CeilingLight25"));
	const FName Nm = RDTowerSurf25On() && TowerPieces24.Contains(L25) ? L25 : FName(TEXT("Tower.CeilingLight"));
	const float Z = RDHangLights25On() ? P.Z - 30.f - (float)TowerPieceSize24(Nm).Z : P.Z - 38.f;
	TowerPiece24(Nm, FVector(P.X, P.Y, Z), 0.f, false);
}

namespace RDL25f
{
	/** a room's floor less its walls: 18 cm off a facade's line (its boxes reach 16 cm in), 9 cm off an inner wall's (6 cm) */
	FBox2D RoomIn(const ARDDungeonGenerator& G, const ARDDungeonGenerator::FRoom24& Rm, const FVector& Lo, const FVector& Hi)
	{
		const int32 N = G.TowerCells24;
		return FBox2D(FVector2D(Lo.X + (Rm.Min.X == 0 ? 18.f : 9.f), Lo.Y + (Rm.Min.Y == 0 ? 18.f : 9.f)), FVector2D(Hi.X - (Rm.Max.X == N - 1 ? 18.f : 9.f), Hi.Y - (Rm.Max.Y == N - 1 ? 18.f : 9.f)));
	}
	/** what is kept clear for each doorway into a room: a lane 140 cm wide (the opening 127 cm) from the doorway's line 130 cm in, her way in and
	 *  the leaf's swing (r25f: the whole doorway cell and 10 cm round it took a 3 m deep room's middle, and the 12-cell designs' offices and meeting
	 *  rooms took no desk and no table) */
	TArray<FBox2D> DoorKeeps(const ARDDungeonGenerator& G, int32 Ri)
	{
		TArray<FBox2D> Out;
		const TArray<ARDDungeonGenerator::FRoom24>& Rooms = G.TowerRooms24;
		const ARDDungeonGenerator::FRoom24& Rm = Rooms[Ri];
		const float C = G.TowerCellSize24;
		auto Add = [&](const FIntPoint& Cell, int32 Dir)
		{
			if (Dir < 0 || Dir > 3) return;
			const FVector O(Dir4[Dir].X, Dir4[Dir].Y, 0.f), Al(-O.Y, O.X, 0.f);
			const FVector M = G.TowerCell24(Cell.X, Cell.Y, 0.f) + O * (C * 0.5f), F = M - O * 130.f;
			FBox2D B(ForceInit);
			for (const FVector& P : { M + Al * 70.f, M - Al * 70.f, F + Al * 70.f, F - Al * 70.f }) B += FVector2D(P.X, P.Y);
			Out.Add(B);
		};
		Add(Rm.DoorCell, Rm.DoorDir);
		Add(Rm.Door2Cell, Rm.Door2Dir);
		auto InRoom = [&](const FIntPoint& Q) { return Q.X >= Rm.Min.X && Q.X <= Rm.Max.X && Q.Y >= Rm.Min.Y && Q.Y <= Rm.Max.Y; };
		for (int32 Oi = 0; Oi < Rooms.Num(); ++Oi)
		{
			const ARDDungeonGenerator::FRoom24& Ot = Rooms[Oi];
			if (Oi == Ri || Ot.Floor != Rm.Floor || Ot.Kind == KLobby) continue;
			for (int32 Dk = 0; Dk < 2; ++Dk)
			{
				const int32 Dd = Dk == 0 ? Ot.DoorDir : Ot.Door2Dir;
				if (Dd < 0 || Dd > 3) continue;
				const FIntPoint Q = (Dk == 0 ? Ot.DoorCell : Ot.Door2Cell) + Dir4[Dd];
				if (InRoom(Q)) Add(Q, Dd ^ 1);
			}
		}
		return Out;
	}
}

// ================================================================================================ an office
void ARDDungeonGenerator::FurnishOffice25(int32 Ri, const TArray<FVector>& DoorSpots)
{
	using namespace RDL25f;
	FRoom24& Rm = TowerRooms24[Ri];
	const float C = TowerCellSize24, Z = Rm.Floor * TowerStoreyH24;
	const int32 N = TowerCells24;
	const FVector Lo = TowerCell24(Rm.Min.X - 0.5f, Rm.Min.Y - 0.5f, Z), Hi = TowerCell24(Rm.Max.X + 0.5f, Rm.Max.Y + 0.5f, Z);
	const FBox2D In = RoomIn(*this, Rm, Lo, Hi);
	const float Lx = Hi.X - Lo.X, Ly = Hi.Y - Lo.Y;
	const bool bLong = Lx >= Ly, bExec = Rm.Kind == KExec;
	const FVector Ctr = (Lo + Hi) * 0.5f;
	const FVector DoorOut(Dir4[FMath::Clamp(Rm.DoorDir, 0, 3)].X, Dir4[FMath::Clamp(Rm.DoorDir, 0, 3)].Y, 0.f);
	// (kept clear: each doorway's lane in)
	const TArray<FBox2D> Keep = DoorKeeps(*this, Ri);
	(void)DoorSpots; (void)C;
	TArray<FBox2D> Used;
	auto KeepFree = [&](const FBox2D& B) { for (const FBox2D& K : Keep) if (Overlap(B, K)) return false; return true; };
	auto Free = [&](const FBox2D& B) { if (!Inside(In, B) || !KeepFree(B)) return false; for (const FBox2D& U : Used) if (Overlap(B, U)) return false; return true; };
	const FName DeskN(TEXT("Tower.Desk")), ChairN(TEXT("Tower.OfficeChair"));
	const FVector DeskSz = TowerPieceSize24(DeskN), ChairSz = TowerPieceSize24(ChairN);
	const int32 Want = FMath::Max(1, FMath::RoundToInt(Lx * Ly / (bExec ? 2000000.f : 1100000.f)));
	int32 Desks = 0, Chairs = 0, Storage = 0;
	FString StoreNames;
	const float Turn[4] = { 0.f, 90.f, -90.f, 180.f };
	for (int32 D = 0; D < Want; ++D)
	{
		const float U = (D + 0.5f) / Want;
		const FVector Ideal = bLong ? FVector(FMath::Lerp(Lo.X, Hi.X, U), Ctr.Y, Z) : FVector(Ctr.X, FMath::Lerp(Lo.Y, Hi.Y, U), Z);
		float BestS = 1e30f, BestYaw = 0.f, BestSc = 1.f; FVector BestP = FVector::ZeroVector;
		for (const float Sc : { 1.f, 0.85f })
		{
			if (BestS < 1e29f) break;
			for (int32 Yi = 0; Yi < 4; ++Yi)
			{
				// (the desk faces the door's side first: the one sitting at it looks at the door, as before)
				const float Yaw = DoorOut.Rotation().Yaw + Turn[Yi];
				const FVector F = FRotator(0.f, Yaw, 0.f).Vector();
				for (float X = In.Min.X; X <= In.Max.X; X += 15.f)
					for (float Y = In.Min.Y; Y <= In.Max.Y; Y += 15.f)
					{
						const FVector P(X, Y, Z);
						const float S = FVector::Dist2D(P, Ideal) + Yi * 60.f;
						if (S >= BestS) continue;
						// (the desk, and its chair with room to pull it out behind)
						const FVector Ch = P - F * (DeskSz.X * Sc * 0.5f + 40.f);
						if (!Free(Foot(P, Yaw, DeskSz * Sc, 2.f)) || !Free(Foot(Ch - F * 10.f, Yaw, ChairSz + FVector(20.f, 0.f, 0.f), 6.f))) continue;
						BestS = S; BestP = P; BestYaw = Yaw; BestSc = Sc;
					}
			}
		}
		if (BestS >= 1e29f) continue;
		const FVector F = FRotator(0.f, BestYaw, 0.f).Vector();
		if (!TowerPiece24(DeskN, BestP, BestYaw, true, BestSc)) continue;
		++Desks; Used.Add(Foot(BestP, BestYaw, DeskSz * BestSc, 2.f));
		const FVector Ch = BestP - F * (DeskSz.X * BestSc * 0.5f + 40.f);
		if (TowerPiece24(ChairN, Ch, BestYaw)) { ++Chairs; Used.Add(Foot(Ch - F * 10.f, BestYaw, ChairSz + FVector(20.f, 0.f, 0.f), 6.f)); }
		const float Dh = DeskSz.Z * BestSc;
		TowerPiece24(TEXT("Tower.Monitor"), BestP + F * 25.f * BestSc + FVector(0, 0, Dh), BestYaw + 180.f, false);
		TowerPiece24(TEXT("Tower.Keyboard"), BestP - F * 20.f * BestSc + FVector(0, 0, Dh), BestYaw + 180.f, false);
	}
	// ---- storage against a wall: the inner walls first, then the doorway's, then the windows'; 60 cm before it kept clear
	auto IsFacade = [&](int32 Sd) { return (Sd == 0 && Rm.Min.X == 0) || (Sd == 1 && Rm.Max.X == N - 1) || (Sd == 2 && Rm.Min.Y == 0) || (Sd == 3 && Rm.Max.Y == N - 1); };
	TArray<int32> Sides;
	for (int32 Sd = 0; Sd < 4; ++Sd) if (!IsFacade(Sd) && Sd != Rm.DoorDir) Sides.Add(Sd);
	if (Rm.DoorDir >= 0 && Rm.DoorDir < 4 && !IsFacade(Rm.DoorDir)) Sides.Add(Rm.DoorDir);
	for (int32 Sd = 0; Sd < 4; ++Sd) if (IsFacade(Sd)) Sides.Add(Sd);
	auto Against = [&](FName Nm, bool bSolid, float& OutYaw, FVector& OutP, bool bRelax = false) -> bool
	{
		const FVector Sz = TowerPieceSize24(Nm);
		for (const int32 Sd : Sides)
		{
			const FVector Inw = -FVector(Dir4[Sd].X, Dir4[Sd].Y, 0.f);
			const float Yaw = Inw.Rotation().Yaw, Gap = Sz.X * 0.5f + 1.f;
			for (const float Uq : { 0.5f, 0.3f, 0.7f, 0.15f, 0.85f, 0.05f, 0.95f })
			{
				FVector P;
				if (Sd < 2) P = FVector(Sd == 0 ? In.Min.X + Gap : In.Max.X - Gap, FMath::Lerp(In.Min.Y + Sz.Y * 0.5f, In.Max.Y - Sz.Y * 0.5f, Uq), Z);
				else P = FVector(FMath::Lerp(In.Min.X + Sz.Y * 0.5f, In.Max.X - Sz.Y * 0.5f, Uq), Sd == 2 ? In.Min.Y + Gap : In.Max.Y - Gap, Z);
				const FBox2D Fp = Foot(P, Yaw, Sz, 1.f);
				// (a wall-hung piece only off the doorways; a standing one off everything, and room before it)
				if (!bSolid) { if (!KeepFree(Fp) || !Inside(In, Fp)) continue; }
				else if (!Free(Fp) || (!bRelax && !Free(Foot(P + Inw * (Sz.X * 0.5f + 30.f), Yaw, FVector(60.f, Sz.Y, 1.f), 0.f)))) continue;
				if (!TowerPiece24(Nm, P, Yaw, bSolid)) continue;
				if (bSolid) Used.Add(Fp);
				OutYaw = Yaw; OutP = P;
				return true;
			}
		}
		return false;
	};
	float Yw; FVector Pp;
	const TArray<FName> Stores = bExec ? TArray<FName>{ TEXT("Tower.BookshelfLong"), TEXT("Tower.Drawers"), TEXT("Tower.Shelving") }
	                                   : TArray<FName>{ TEXT("Tower.Drawers"), TEXT("Tower.Shelving"), TEXT("Tower.StorageShelving"), TEXT("Tower.Archive") };
	FRandomStream R((TowerSeedNow24 * 977) ^ (Ri * 131 + 25));
	const int32 First = R.RandRange(0, Stores.Num() - 1);
	for (int32 K = 0; K < Stores.Num() && Storage < 2; ++K)
	{
		const FName Nm = Stores[(First + K) % Stores.Num()];
		if (Against(Nm, true, Yw, Pp)) { ++Storage; StoreNames += Nm.ToString() + TEXT(";"); }
	}
	// (r25f: an office whose desk took the room's middle had no wall with 60 cm free before it: the storage then without that room before it)
	for (int32 K = 0; K < Stores.Num() && Storage < 1; ++K)
	{
		const FName Nm = Stores[(First + K) % Stores.Num()];
		if (Against(Nm, true, Yw, Pp, true)) { ++Storage; StoreNames += Nm.ToString() + TEXT("(relaxed);"); }
	}
	// ---- a plant in a free corner, something on a wall
	for (const FVector2D Cn : { FVector2D(In.Min.X + 30.f, In.Min.Y + 30.f), FVector2D(In.Max.X - 30.f, In.Max.Y - 30.f), FVector2D(In.Min.X + 30.f, In.Max.Y - 30.f), FVector2D(In.Max.X - 30.f, In.Min.Y + 30.f) })
	{
		const FVector P(Cn.X, Cn.Y, Z);
		if (Free(Foot(P, 0.f, TowerPieceSize24(TEXT("Tower.Planter")), 2.f)) && TowerPiece24(TEXT("Tower.Planter"), P, 0.f)) { Used.Add(Foot(P, 0.f, TowerPieceSize24(TEXT("Tower.Planter")), 2.f)); break; }
	}
	Against(bExec ? FName(TEXT("Tower.Painting")) : FName(TEXT("Tower.CorkBoard")), false, Yw, Pp);
	TowerLines25.Add(FString::Printf(TEXT("office25|%d|%d|%d|%d|%d|%d|%s|%.0f|%.0f|%.0f|%.0f"), Ri, Rm.Floor, Rm.Kind, Desks, Chairs, Storage, StoreNames.IsEmpty() ? TEXT("-") : *StoreNames,
		Lo.X, Lo.Y, Hi.X, Hi.Y));
	for (const FBox2D& K : Keep) TowerLines25.Add(FString::Printf(TEXT("keep25|%d|%s"), Ri, *BoxS(K)));
}

// ================================================================================================ a meeting room
void ARDDungeonGenerator::FurnishMeeting25(int32 Ri, const TArray<FVector>& DoorSpots)
{
	using namespace RDL25f;
	FRoom24& Rm = TowerRooms24[Ri];
	const float C = TowerCellSize24, Z = Rm.Floor * TowerStoreyH24;
	const int32 N = TowerCells24;
	const FVector Lo = TowerCell24(Rm.Min.X - 0.5f, Rm.Min.Y - 0.5f, Z), Hi = TowerCell24(Rm.Max.X + 0.5f, Rm.Max.Y + 0.5f, Z);
	const FBox2D In = RoomIn(*this, Rm, Lo, Hi);
	const float Lx = Hi.X - Lo.X, Ly = Hi.Y - Lo.Y;
	const bool bLongX = Lx >= Ly;
	const FVector Ctr = (Lo + Hi) * 0.5f;
	const TArray<FBox2D> Keep = DoorKeeps(*this, Ri);
	(void)DoorSpots; (void)C;
	auto Free = [&](const FBox2D& B) { if (!Inside(In, B)) return false; for (const FBox2D& K : Keep) if (Overlap(B, K)) return false; return true; };
	const FVector Al = bLongX ? FVector(1, 0, 0) : FVector(0, 1, 0), Ac = bLongX ? FVector(0, 1, 0) : FVector(1, 0, 0);
	const FName ChairN(TEXT("Tower.Chair"));
	const FVector ChairSz = TowerPieceSize24(ChairN);
	const float ChairD = FMath::Max(ChairSz.X, ChairSz.Y);
	const FName Tb = FMath::Max(Lx, Ly) >= 650.f ? FName(TEXT("Tower.BoardTable")) : FName(TEXT("Tower.LunchTable"));
	struct FTry { FName Name; float Sc; };
	const FTry Tries[4] = { { Tb, 1.f }, { Tb, 0.85f }, { FName(TEXT("Tower.LunchTable")), 1.f }, { FName(TEXT("Tower.LunchTable")), 0.85f } };
	bool bTable = false; int32 Chairs = 0;
	// (pass 0: the table with its chairs' room round it; pass 1 (r25f: a 3 m deep room had room for none): the table with 20 cm round it, its chairs
	// where they fit)
	for (int32 Pass = 0; Pass < 2 && !bTable; ++Pass)
	for (const FTry& T : Tries)
	{
		const FVector Ts = TowerPieceSize24(T.Name) * T.Sc;
		// (its long side along the room's)
		const bool bXLong = Ts.X >= Ts.Y;
		const float Yaw = (bXLong == bLongX) ? 0.f : 90.f;
		const float Len = FMath::Max(Ts.X, Ts.Y), Wd = FMath::Min(Ts.X, Ts.Y);
		// (the table and its chairs, room behind the chairs to pull them out)
		const float GA = Len * 0.5f + (Pass == 0 ? 25.f : 20.f), GC = Wd * 0.5f + (Pass == 0 ? 30.f + ChairD : 20.f);
		// (the chairs' places round a table at P: along both long sides and, from pass 1, at its two ends; those free of the walls and doorways)
		const int32 Per = FMath::Max(2, FMath::FloorToInt(Len / 90.f));
		auto Seats = [&](const FVector& P, TArray<TPair<FVector, float>>& Out)
		{
			Out.Reset();
			for (int32 Q = 0; Q < Per; ++Q)
			{
				const float U = (Q + 0.5f) / Per - 0.5f;
				for (const float Sg : { -1.f, 1.f })
				{
					const FVector S = P + Al * (U * Len) + Ac * Sg * (Wd * 0.5f + 30.f);
					const float Cy = (Ac * -Sg).Rotation().Yaw;
					if (Free(Foot(S, Cy, ChairSz, 2.f))) Out.Add(TPair<FVector, float>(S, Cy));
				}
			}
			if (Pass > 0)
				for (const float Sg : { -1.f, 1.f })
				{
					const FVector S = P + Al * Sg * (Len * 0.5f + 30.f);
					const float Cy = (Al * -Sg).Rotation().Yaw;
					if (Free(Foot(S, Cy, ChairSz, 2.f))) Out.Add(TPair<FVector, float>(S, Cy));
				}
		};
		// (t25e: pass 1 put the table at the middle whatever its chairs, and a doorway's lane took the chairs of one side or both: 22 rooms of the
		// 12-cell designs had fewer than two. Pass 1 takes the place with the most chairs, then the nearest the middle)
		TArray<TPair<FVector, float>> Sp;
		float BestS = 1e30f; FVector BestP = FVector::ZeroVector;
		for (float X = In.Min.X; X <= In.Max.X; X += 10.f)
			for (float Y = In.Min.Y; Y <= In.Max.Y; Y += 10.f)
			{
				const FVector P(X, Y, Z);
				float S = FVector::Dist2D(P, Ctr);
				if (Pass == 0 && S >= BestS) continue;
				const FVector Ex = Al * GA + Ac * GC;
				const FBox2D G(FVector2D(P.X - FMath::Abs(Ex.X), P.Y - FMath::Abs(Ex.Y)), FVector2D(P.X + FMath::Abs(Ex.X), P.Y + FMath::Abs(Ex.Y)));
				if (!Free(G)) continue;
				if (Pass > 0) { Seats(P, Sp); S -= 1000.f * Sp.Num(); }
				if (S >= BestS) continue;
				BestS = S; BestP = P;
			}
		if (BestS >= 1e29f) continue;
		if (!TowerPiece24(T.Name, BestP, Yaw, true, T.Sc)) continue;
		bTable = true;
		Seats(BestP, Sp);
		for (const TPair<FVector, float>& S : Sp) if (TowerPiece24(ChairN, S.Key, S.Value)) ++Chairs;
		const FVector Ex = Al * (Len * 0.5f) + Ac * (Wd * 0.5f);
		TowerLines25.Add(FString::Printf(TEXT("meet25|%d|%d|%d|%s|%.2f|%.0f|%.0f|%.0f|%.0f|%d|%s"), Ri, Rm.Floor, Rm.Kind, *T.Name.ToString(), T.Sc,
			BestP.X - FMath::Abs(Ex.X), BestP.Y - FMath::Abs(Ex.Y), BestP.X + FMath::Abs(Ex.X), BestP.Y + FMath::Abs(Ex.Y), Chairs, Rm.Role23.IsEmpty() ? TEXT("-") : *Rm.Role23));
		break;
	}
	if (!bTable) TowerLines25.Add(FString::Printf(TEXT("meet25|%d|%d|%d|none|0|0|0|0|0|0|%s"), Ri, Rm.Floor, Rm.Kind, Rm.Role23.IsEmpty() ? TEXT("-") : *Rm.Role23));
	for (const FBox2D& K : Keep) TowerLines25.Add(FString::Printf(TEXT("keep25|%d|%s"), Ri, *BoxS(K)));
	// ---- the whiteboard on a wall with another room beyond (not the glass to the corridor), off the doorways
	const FIntPoint Mid((Rm.Min.X + Rm.Max.X) / 2, (Rm.Min.Y + Rm.Max.Y) / 2);
	for (int32 Sd = 0; Sd < 4; ++Sd)
	{
		const FIntPoint Q = Sd == 0 ? FIntPoint(Rm.Min.X - 1, Mid.Y) : Sd == 1 ? FIntPoint(Rm.Max.X + 1, Mid.Y) : Sd == 2 ? FIntPoint(Mid.X, Rm.Min.Y - 1) : FIntPoint(Mid.X, Rm.Max.Y + 1);
		if (Q.X < 0 || Q.Y < 0 || Q.X >= N || Q.Y >= N || TowerPlan24[Rm.Floor][Q.Y * N + Q.X] <= 0) continue;
		const FVector Sz = TowerPieceSize24(TEXT("Tower.Whiteboard"));
		const FVector Inw = -FVector(Dir4[Sd].X, Dir4[Sd].Y, 0.f);
		const FVector P = Sd < 2 ? FVector(Sd == 0 ? In.Min.X + Sz.X * 0.5f : In.Max.X - Sz.X * 0.5f, Ctr.Y, Z) : FVector(Ctr.X, Sd == 2 ? In.Min.Y + Sz.X * 0.5f : In.Max.Y - Sz.X * 0.5f, Z);
		bool bK = true;
		for (const FBox2D& K : Keep) if (Overlap(Foot(P, Inw.Rotation().Yaw, Sz, 0.f), K)) bK = false;
		if (bK && TowerPiece24(TEXT("Tower.Whiteboard"), P, Inw.Rotation().Yaw, false)) break;
	}
}

// ================================================================================================ after the build: the lights, doors, signs, people
void ARDDungeonGenerator::TowerAfterBuild25()
{
	// (the point lights' strength: 600 cd each unshadowed on white walls read blinding (the owner's picture of 2026-12-06))
	const float Ls = RDTowerLightScale25();
	for (TObjectPtr<UPointLightComponent>& L : TowerLights24) if (L) L->SetIntensity(TowerLightCd24 * Ls);
	TowerLines25.Add(FString::Printf(TEXT("light25|%.0f|%.2f|%s"), TowerLightCd24 * Ls, Ls, RDTowerSurf25On() && TowerPieces24.Contains(FName(TEXT("Tower.CeilingLight25"))) ? TEXT("Tower.CeilingLight25") : TEXT("Tower.CeilingLight")));
	TowerDoors25();
	TowerSigns25();
	ClearTowerFolk25();
	TowerFolkFloor25 = -2;
	TowerLines25.Add(FString::Printf(TEXT("seats25|%d|%d"), TowerSeats25.Num(), TowerFolk25.Num()));
}

// ------------------------------------------------------------------------------------------------ the doors
void ARDDungeonGenerator::TowerDoors25()
{
	using namespace RDL25f;
	for (FTowerDoor25& D : TowerDoorList25)
	{
		for (const TWeakObjectPtr<UPrimitiveComponent>& P : D.Parts) if (UPrimitiveComponent* Pc = P.Get()) Pc->DestroyComponent();
		if (USceneComponent* Pv = D.Pivot.Get()) Pv->DestroyComponent();
	}
	TowerDoorList25.Reset();
	if (!RDTowerDoors25On() || !TowerCube24) return;
	const int32 N = TowerCells24;
	const float C = TowerCellSize24, H = TowerStoreyH24;
	UMaterialInterface* Wood = TowerDoorMat25 ? TowerDoorMat25.Get() : TowerWoodMat24.Get();
	TSet<uint64> Done;
	auto MakePart = [&](USceneComponent* Pv, const FVector& Rel, const FVector& Size, UMaterialInterface* M) -> UStaticMeshComponent*
	{
		UStaticMeshComponent* P = NewObject<UStaticMeshComponent>(this);
		P->SetStaticMesh(TowerCube24);
		P->SetMobility(EComponentMobility::Movable);
		P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		P->SetCastShadow(false);
		if (M) P->SetMaterial(0, M);
		P->SetupAttachment(Pv);
		P->RegisterComponent();
		P->SetRelativeTransform(FTransform(FRotator::ZeroRotator, Rel, Size / 100.f));
		P->ComponentTags.Add(TEXT("TowerDoor25"));
		return P;
	};
	for (int32 Ri = 0; Ri < TowerRooms24.Num(); ++Ri)
	{
		const FRoom24& Rm = TowerRooms24[Ri];
		const uint8 Kd = Rm.Kind;
		// (open plan: the lobby, the reception, the cubicle area, the cafeteria keep their openings)
		if (Kd == KLobby || Kd == KReception || Kd == KCubicles || Kd == KCafe) continue;
		for (int32 Dk = 0; Dk < 2; ++Dk)
		{
			const FIntPoint Cell = Dk == 0 ? Rm.DoorCell : Rm.Door2Cell;
			const int32 Dir = Dk == 0 ? Rm.DoorDir : Rm.Door2Dir;
			if (Dir < 0 || Dir > 3) continue;
			const FIntPoint Q = Cell + Dir4[Dir];
			if (Q.X < 0 || Q.Y < 0 || Q.X >= N || Q.Y >= N || !TowerPlan24.IsValidIndex(Rm.Floor)) continue;
			const int32 V = TowerPlan24[Rm.Floor][Q.Y * N + Q.X];
			if (V == Ri + 1 || V == -2 || V == 0) continue;
			const uint64 Key = ((uint64)Rm.Floor << 40) | ((uint64)FMath::Min(Cell.X, Q.X) << 30) | ((uint64)FMath::Min(Cell.Y, Q.Y) << 20) | ((uint64)FMath::Max(Cell.X, Q.X) << 10) | (uint64)FMath::Max(Cell.Y, Q.Y);
			if (Done.Contains(Key)) continue;
			Done.Add(Key);
			const float Z = Rm.Floor * H;
			const FVector A = TowerCell24(Cell.X, Cell.Y, Z), B = TowerCell24(Q.X, Q.Y, Z);
			FTowerDoor25 D;
			D.Room = Ri; D.Floor = Rm.Floor;
			D.Mid = (A + B) * 0.5f;
			const FVector Out = (B - A).GetSafeNormal2D();
			D.In = -Out; D.Along = FVector(-Out.Y, Out.X, 0.f);
			// (a meeting room's corridor wall is glass (BuildTower24): its door too, with a steel bar to pull)
			D.bGlass = (Kd == KMeeting || Kd == KBoard) && V == -1;
			// (the frame's posts stand 4 cm in from the cell's edge, 7 cm either side: the opening 127 cm; the leaf 1 cm short of each post)
			const float Wd = C - 26.f, Hd = 222.f, Th = D.bGlass ? 2.f : 4.f;
			const FVector Hinge = D.Mid - D.Along * (Wd * 0.5f);
			D.Yaw0 = D.Along.Rotation().Yaw;
			D.Sign = FVector::DotProduct(FRotator(0.f, D.Yaw0 + 90.f, 0.f).Vector(), D.In) > 0.f ? 1.f : -1.f;
			USceneComponent* Pv = NewObject<USceneComponent>(this);
			Pv->SetMobility(EComponentMobility::Movable);
			Pv->RegisterComponent();
			Pv->SetWorldLocationAndRotation(Hinge + FVector(0.f, 0.f, 1.f), FRotator(0.f, D.Yaw0, 0.f));
			D.Pivot = Pv;
			D.Parts.Add(MakePart(Pv, FVector(Wd * 0.5f, 0.f, Hd * 0.5f), FVector(Wd, Th, Hd), D.bGlass ? TowerInnerGlassMat24.Get() : Wood));
			for (const float Sg : { -1.f, 1.f })
			{
				if (D.bGlass)
				{
					// (a steel bar standing off the glass on each face)
					D.Parts.Add(MakePart(Pv, FVector(Wd - 14.f, Sg * (Th * 0.5f + 4.f), 105.f), FVector(2.5f, 2.5f, 70.f), TowerMetalMat24));
					D.Parts.Add(MakePart(Pv, FVector(Wd - 14.f, Sg * (Th * 0.5f + 2.f), 72.f), FVector(2.f, 4.f, 2.f), TowerMetalMat24));
					D.Parts.Add(MakePart(Pv, FVector(Wd - 14.f, Sg * (Th * 0.5f + 2.f), 138.f), FVector(2.f, 4.f, 2.f), TowerMetalMat24));
				}
				else
				{
					// (a lever handle: its rose on the leaf, the lever toward the hinge)
					D.Parts.Add(MakePart(Pv, FVector(Wd - 10.f, Sg * (Th * 0.5f + 1.f), 100.f), FVector(5.f, 2.f, 7.f), TowerMetalMat24));
					D.Parts.Add(MakePart(Pv, FVector(Wd - 16.f, Sg * (Th * 0.5f + 3.f), 101.f), FVector(13.f, 2.f, 2.f), TowerMetalMat24));
				}
			}
			TowerDoorList25.Add(D);
		}
	}
	TowerLines25.Add(FString::Printf(TEXT("doors25|%d"), TowerDoorList25.Num()));
}

// ------------------------------------------------------------------------------------------------ the signs
void ARDDungeonGenerator::TowerSigns25()
{
	using namespace RDL25f;
	if (!RDTowerSigns25On()) return;
	const int32 N = TowerCells24;
	const float H = TowerStoreyH24;
	auto Sign = [&](const FString& Key, const FVector& At, float Yaw, int32 Ri) -> bool
	{
		const FName Nm(*FString::Printf(TEXT("Tower.Sign25_%s"), *Key));
		const bool bOk = TowerPieces24.Contains(Nm) && TowerPiece24(Nm, At, Yaw, false);
		TowerLines25.Add(FString::Printf(TEXT("sign25|%s|%.0f|%.0f|%.0f|%.0f|%d|%d"), *Key, At.X, At.Y, At.Z, Yaw, bOk ? 1 : 0, Ri));
		return bOk;
	};
	// ---- the bathrooms (men, women; all-gender where a floor has one) and the conference rooms, over their doorways on the corridor's side
	TMap<int32, int32> Baths, BathAt, Meets;
	for (const FRoom24& Rm : TowerRooms24) if (Rm.Kind == KBath) Baths.FindOrAdd(Rm.Floor)++;
	for (int32 Ri = 0; Ri < TowerRooms24.Num(); ++Ri)
	{
		const FRoom24& Rm = TowerRooms24[Ri];
		FString Key;
		if (Rm.Kind == KBath)
		{
			const int32 Nth = BathAt.FindOrAdd(Rm.Floor)++;
			if (Baths.FindRef(Rm.Floor) == 1) Key = TEXT("ALLGENDER");
			else if (Rm.Role23.Contains(TEXT("women"))) Key = TEXT("WOMEN");
			else if (Rm.Role23.Contains(TEXT("men"))) Key = TEXT("MEN");
			else Key = Nth == 0 ? TEXT("MEN") : Nth == 1 ? TEXT("WOMEN") : TEXT("ALLGENDER");
		}
		else if (Rm.Kind == KBoard) Key = TEXT("BOARDROOM");
		else if (Rm.Kind == KMeeting)
		{
			const int32 Nth = Meets.FindOrAdd(Rm.Floor)++;
			const FString R = Rm.Role23;
			if (R.StartsWith(TEXT("conference ")) && R.Len() == 12) Key = FString(TEXT("CONF_")) + R.Right(1).ToUpper();
			else Key = FString::Printf(TEXT("CONF_%c"), (TCHAR)(TEXT('A') + FMath::Clamp(Nth, 0, 3)));
		}
		if (Key.IsEmpty() || Rm.DoorDir < 0 || Rm.DoorDir > 3) continue;
		const FIntPoint Q = Rm.DoorCell + Dir4[Rm.DoorDir];
		const FVector A = TowerCell24(Rm.DoorCell.X, Rm.DoorCell.Y, Rm.Floor * H), B = TowerCell24(Q.X, Q.Y, Rm.Floor * H);
		const FVector Out = (B - A).GetSafeNormal2D();
		// (on the lintel's face over the doorway (the wall from 225 cm to the ceiling, 6 cm either side of its line))
		const FVector At = (A + B) * 0.5f + Out * 7.f + FVector(0.f, 0.f, 233.f);
		Sign(Key, At, Out.Rotation().Yaw, Ri);
	}
	// ---- the lobby's way out: a lit EXIT hung from the ceiling 70 cm inside the doors, facing in and out, on two stems
	{
		const FName Ex(TEXT("Tower.Sign25_EXIT"));
		const FVector Sz = TowerPieceSize24(Ex);
		const float Under = H - 30.f, Zb = Under - 14.f - Sz.Z;
		const FVector At(TowerExit24.X, TowerExit24.Y + 70.f, Zb);
		if (Sign(TEXT("EXIT"), At, 90.f, -1))
		{
			Sign(TEXT("EXIT"), At - FVector(0.f, 3.f, 0.f), -90.f, -1);
			TowerBox24(FVector(At.X - Sz.Y * 0.5f - 1.f, At.Y - 2.f, Zb - 1.f), FVector(At.X + Sz.Y * 0.5f + 1.f, At.Y + 0.5f, Zb + Sz.Z + 1.f), TowerMetalMat24, false);
			for (const float Sg : { -1.f, 1.f }) TowerBox24(FVector(At.X + Sg * Sz.Y * 0.3f - 1.f, At.Y - 1.5f, Zb + Sz.Z), FVector(At.X + Sg * Sz.Y * 0.3f + 1.f, At.Y, Under + 1.f), TowerMetalMat24, false);
		}
	}
	// ---- the tower's name on the core's face before the doors, over the reception
	{
		const int32 C0 = N / 2 - 2, C1 = N / 2 + 1;
		const FVector Lo = TowerCell24(C0 - 0.5f, C0 - 0.5f, 0.f), Hi = TowerCell24(C1 + 0.5f, C1 + 0.5f, 0.f);
		Sign(NameKey(TowerNameNow24), FVector((Lo.X + Hi.X) * 0.5f, Lo.Y - 15.f - 0.5f, 205.f), -90.f, -1);
	}
}

// ------------------------------------------------------------------------------------------------ the people
float ARDDungeonGenerator::TowerHour25() const
{
	const URDGameInstance* GI = URDGameInstance::Of(this);
	return GI && GI->TowerViewHour24 >= 0.f ? GI->TowerViewHour24 : GetTownHour();
}

void ARDDungeonGenerator::ClearTowerFolk25()
{
	// (the list of 2026-12-11, PR 8: her capsule let go of a capsule about to go, the shoves of these people ended)
	if (PassWho27 == 1) EndPass27();
	Shoves27.RemoveAll([](const FShove27& S) { return S.Who == 1; });
	for (FTowerFolk25& F : TowerFolkNow25)
	{
		for (const TWeakObjectPtr<USkeletalMeshComponent>& P : F.Parts) if (USkeletalMeshComponent* Pc = P.Get()) Pc->DestroyComponent();
		if (USkeletalMeshComponent* B = F.Body.Get()) B->DestroyComponent();
		if (UPrimitiveComponent* Cp = F.Cap27.Get()) Cp->DestroyComponent();
	}
	TowerFolkNow25.Reset();
}

void ARDDungeonGenerator::RelayTowerFolk25() { LayTowerFolk25(TowerFloorNow24); }

namespace RDL25f
{
	/** the open floor a walker keeps to (the corridor, the lobby, the reception but its desk's two cells: GetTowerPlan23's rule) */
	bool Walkable(const TArray<int32>& G, const TArray<ARDDungeonGenerator::FRoom24>& Rooms, int32 N, int32 I, int32 J)
	{
		if (I < 0 || J < 0 || I >= N || J >= N) return false;
		const int32 V = G[J * N + I];
		if (V == -1) return true;
		if (V <= 0 || !Rooms.IsValidIndex(V - 1)) return false;
		const uint8 K = Rooms[V - 1].Kind;
		const int32 C1 = N / 2 + 1, B1 = C1 + 2;
		if (K == KReception) return I < B1 || J < C1 - 1;
		return K == KLobby;
	}
	/** a way over the open floor from From to a cell at least 3 cells off (breadth first; the target drawn from the stream) */
	TArray<FIntPoint> Way(const TArray<int32>& G, const TArray<ARDDungeonGenerator::FRoom24>& Rooms, int32 N, FIntPoint From, FRandomStream& R)
	{
		TArray<FIntPoint> Out;
		if (!Walkable(G, Rooms, N, From.X, From.Y)) return Out;
		TArray<int32> Prev; Prev.Init(-2, N * N);
		TArray<FIntPoint> Q; Q.Add(From); Prev[From.Y * N + From.X] = -1;
		for (int32 H = 0; H < Q.Num(); ++H)
			for (int32 D = 0; D < 4; ++D)
			{
				const FIntPoint Nb = Q[H] + Dir4[D];
				if (!Walkable(G, Rooms, N, Nb.X, Nb.Y) || Prev[Nb.Y * N + Nb.X] != -2) continue;
				Prev[Nb.Y * N + Nb.X] = Q[H].Y * N + Q[H].X; Q.Add(Nb);
			}
		TArray<FIntPoint> Far;
		for (const FIntPoint& P : Q) if (FMath::Abs(P.X - From.X) + FMath::Abs(P.Y - From.Y) >= 3) Far.Add(P);
		if (Far.Num() == 0) return Out;
		const FIntPoint T = Far[R.RandRange(0, Far.Num() - 1)];
		for (int32 I = T.Y * N + T.X, Guard = 0; I >= 0 && Guard < N * N; I = Prev[I], ++Guard) Out.Insert(FIntPoint(I % N, I / N), 0);
		return Out;
	}
}

void ARDDungeonGenerator::LayTowerFolk25(int32 K)
{
	using namespace RDL25f;
	ClearTowerFolk25();
	TowerFolkFloor25 = K;
	bTowerFolkLaid27 = RDTowerFolk27On();          // (the list of 2026-12-11, PR 8: laid with their capsules or without)
	const int32 Mode = CVarRDTowerPeople25.GetValueOnGameThread();
	TowerFolkMode25 = Mode;
	TowerFolkR25.Initialize((int32)(TowerSeedNow24 * 7919 + K * 131 + 25));
	FRandomStream& R = TowerFolkR25;
	const float Hour = TowerHour25();
	const bool bDay = Mode >= 2 || (Hour >= 7.f && Hour < 19.f);
	int32 NSit = 0, NWork = 0, NWalk = 0, NTalk = 0;
	ON_SCOPE_EXIT
	{
		TowerLines25.RemoveAll([](const FString& L) { return L.StartsWith(TEXT("people25|")); });
		TowerLines25.Add(FString::Printf(TEXT("people25|%d|%d|%d|%d|%d|%d|%d|%.1f|%d|%d"), K, bDay ? 1 : 0, TowerFolkNow25.Num(), NSit, NWork, NWalk, NTalk, Hour, TowerFolk25.Num(), Mode));
	};
	if (Mode <= 0 || TowerFolk25.Num() == 0 || !TowerPlan24.IsValidIndex(K)) return;
	const int32 Max = FMath::Max(0, CVarRDTowerPeopleMax25.GetValueOnGameThread());
	const int32 N = TowerCells24;
	const float Z = K * TowerStoreyH24;
	// (the people by what their clips let them do)
	TArray<int32> Sit, Work, Walk, Talk;
	for (int32 D = 0; D < TowerFolk25.Num(); ++D)
	{
		const FRDTownsfolkDef& Df = TowerFolk25[D];
		if (!Df.Mesh) continue;
		FName Cn;
		if (Clip(Df, { TEXT("SitTalk"), TEXT("SitDrink"), TEXT("Drive") }, Cn)) Sit.Add(D);
		if (Clip(Df, { TEXT("Tend"), TEXT("Crank"), TEXT("Hammer"), TEXT("Stir") }, Cn)) Work.Add(D);
		if (Df.Walk) Walk.Add(D);
		if (Df.Idle || Df.WorkClips.Contains(TEXT("Talk"))) Talk.Add(D);
	}
	auto Pick = [&](const TArray<int32>& A) { return A.Num() ? A[R.RandRange(0, A.Num() - 1)] : -1; };
	auto Spawn = [&](int32 D, UAnimationAsset* A, FName Cn, const FVector& Root, float Yaw, uint8 Kind, int32 Seat) -> FTowerFolk25*
	{
		if (!TowerFolk25.IsValidIndex(D) || !A || TowerFolkNow25.Num() >= Max) return nullptr;
		const FRDTownsfolkDef& Df = TowerFolk25[D];
		USkeletalMeshComponent* Bd = NewObject<USkeletalMeshComponent>(this);
		Bd->SetSkeletalMeshAsset(Df.Mesh);
		Bd->SetMobility(EComponentMobility::Movable);
		Bd->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Bd->SetCastShadow(false);
		Bd->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		Bd->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
		Bd->bEnableUpdateRateOptimizations = true;
		Bd->ComponentTags.Add(TEXT("TowerFolk25"));
		Bd->RegisterComponent();
		const bool bSeated = Kind == 1;
		Bd->SetWorldLocationAndRotation(Root + FVector(0.f, 0.f, Df.MeshZ + (bSeated ? TowerSitZ25 : 0.f)), FRotator(0.f, Yaw + Df.MeshYaw, 0.f));
		Bd->SetWorldScale3D(FVector(Df.Scale));
		FTowerFolk25 F; F.Def = D; F.Floor = K; F.Seat = Seat; F.Kind = Kind; F.Clip = Cn; F.At = Root; F.Start = Root; F.Yaw = Yaw; F.Body = Bd;
		TArray<USkeletalMeshComponent*> PartComps;
		for (USkeletalMesh* Pm : Df.Parts)
		{
			if (!Pm) { PartComps.Add(nullptr); continue; }
			USkeletalMeshComponent* Pc = NewObject<USkeletalMeshComponent>(this);
			Pc->SetSkeletalMeshAsset(Pm);
			Pc->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Pc->SetCastShadow(false);
			Pc->SetupAttachment(Bd);
			Pc->RegisterComponent();
			Pc->SetLeaderPoseComponent(Bd);
			PartComps.Add(Pc); F.Parts.Add(Pc);
		}
		for (const FRDMatSwap21& Sw : Df.MaterialSwaps)
		{
			USkeletalMeshComponent* Cc = Sw.Part < 0 ? Bd : PartComps.IsValidIndex(Sw.Part) ? PartComps[Sw.Part] : nullptr;
			if (Cc && Sw.Material && Sw.Slot >= 0 && Sw.Slot < Cc->GetNumMaterials()) Cc->SetMaterial(Sw.Slot, Sw.Material);
		}
		F.ClipSpeed = FMath::Max(Df.WalkClipSpeed, 10.f) * FMath::Max(Df.Scale, 0.3f);
		F.Speed = FMath::Clamp(Df.WalkSpeed, F.ClipSpeed * 0.8f, F.ClipSpeed * 1.2f);
		Bd->PlayAnimation(A, true);
		Bd->SetPosition(R.FRandRange(0.f, 3.f));
		FTowerFolk25* Nf = &TowerFolkNow25[TowerFolkNow25.Add(F)];
		if (bTowerFolkLaid27) MakeTowerFolkCap27(*Nf);          // (the list of 2026-12-11, PR 8: solid to her (RDList27h.cpp))
		return Nf;
	};
	// ---- the seats: the desks' (by day 70 %), the reception's (always: by night its guard), the meeting rooms in use (one in two, the first
	// always), the cafeteria's and break room's (30 %)
	TSet<int32> InUse;
	{
		bool bFirst = true;
		for (int32 Ri = 0; Ri < TowerRooms24.Num(); ++Ri)
		{
			const FRoom24& Rm = TowerRooms24[Ri];
			if (Rm.Floor != K || (Rm.Kind != KMeeting && Rm.Kind != KBoard)) continue;
			if (bFirst || (HashCombine(GetTypeHash(TowerSeedNow24), GetTypeHash(Ri)) & 1u)) InUse.Add(Ri);
			bFirst = false;
		}
	}
	for (int32 Si = 0; Si < TowerSeats25.Num(); ++Si)
	{
		const FTowerSeat25& St = TowerSeats25[Si];
		if (St.Floor != K || !TowerRooms24.IsValidIndex(St.Room)) continue;
		const uint8 Kd = TowerRooms24[St.Room].Kind;
		float P = 0.f;
		if (Kd == KLobby || Kd == KReception) P = 1.f;
		else if (!bDay) P = 0.f;
		else if (Kd == KOffice || Kd == KExec || Kd == KCubicles) P = 0.7f;
		else if (Kd == KMeeting || Kd == KBoard) P = InUse.Contains(St.Room) ? 0.8f : 0.f;
		else if (Kd == KCafe || Kd == KBreak) P = 0.3f;
		if (R.FRand() >= P) continue;
		const int32 D = Pick(Sit);
		if (D < 0) continue;
		FName Cn;
		UAnimationAsset* A = Clip(TowerFolk25[D], { TEXT("SitTalk"), TEXT("SitDrink"), TEXT("Drive") }, Cn);
		// (her root before the seat by the clip's reach, as the town's tavern seats (TownWorkReach))
		const float* Rc = TowerReach25.Find(Cn);
		const FVector Root = St.At + FRotator(0.f, St.Yaw, 0.f).Vector() * (Rc ? *Rc : 0.f);
		if (Spawn(D, A, Cn, FVector(Root.X, Root.Y, St.At.Z), St.Yaw, 1, Si)) ++NSit;
	}
	if (!bDay) return;
	// ---- the technicians: two in each datacentre's cold aisle, facing a row of racks (the racks 120 cm off the aisle's middle)
	for (int32 Ri = 0; Ri < TowerRooms24.Num(); ++Ri)
	{
		const FRoom24& Rm = TowerRooms24[Ri];
		if (Rm.Floor != K || Rm.Kind != KData) continue;
		const FVector Lo = TowerCell24(Rm.Min.X - 0.5f, Rm.Min.Y - 0.5f, Z), Hi = TowerCell24(Rm.Max.X + 0.5f, Rm.Max.Y + 0.5f, Z);
		const bool bAlongX = Hi.X - Lo.X >= Hi.Y - Lo.Y;
		const FVector Ctr = (Lo + Hi) * 0.5f, Al = bAlongX ? FVector(1, 0, 0) : FVector(0, 1, 0), Ac = bAlongX ? FVector(0, 1, 0) : FVector(1, 0, 0);
		const float Len = bAlongX ? Hi.X - Lo.X : Hi.Y - Lo.Y;
		for (const float Sg : { -1.f, 1.f })
		{
			const int32 D = Pick(Work.Num() ? Work : Talk);
			if (D < 0) continue;
			FName Cn;
			UAnimationAsset* A = Clip(TowerFolk25[D], { TEXT("Tend"), TEXT("Crank"), TEXT("Hammer"), TEXT("Stir"), TEXT("Talk") }, Cn);
			if (!A) { A = TowerFolk25[D].Idle; Cn = TEXT("Idle"); }
			const FVector Root = Ctr + Al * (Sg * Len * 0.22f) + Ac * (Sg * 25.f);
			if (Spawn(D, A, Cn, Root, (Ac * Sg).Rotation().Yaw, 2, -1)) ++NWork;
		}
	}
	if (K == 0) return;          // (the lobby's furniture stands in its open floor: its receptionist only)
	// ---- the walkers on the open floor, and a pair talking
	TArray<FIntPoint> Open;
	for (int32 I = 0; I < N; ++I) for (int32 J = 0; J < N; ++J) if (Walkable(TowerPlan24[K], TowerRooms24, N, I, J)) Open.Add(FIntPoint(I, J));
	if (Open.Num() == 0) return;
	const int32 Walkers = FMath::Clamp(2 + N / 4, 3, 7);
	for (int32 Wk = 0; Wk < Walkers; ++Wk)
	{
		const int32 D = Pick(Walk);
		if (D < 0) break;
		const FIntPoint C0 = Open[R.RandRange(0, Open.Num() - 1)];
		FTowerFolk25* F = Spawn(D, TowerFolk25[D].Idle ? TowerFolk25[D].Idle.Get() : TowerFolk25[D].Walk.Get(), TEXT("Idle"), TowerCell24(C0.X, C0.Y, Z), R.FRandRange(0.f, 360.f), 3, -1);
		if (!F) break;
		F->Pause = R.FRandRange(0.f, 3.f);
		++NWalk;
	}
	for (int32 Tries = 0; Tries < 20; ++Tries)
	{
		const FIntPoint C0 = Open[R.RandRange(0, Open.Num() - 1)];
		const int32 Dd = R.RandRange(0, 3);
		const FIntPoint C1 = C0 + Dir4[Dd];
		if (!Walkable(TowerPlan24[K], TowerRooms24, N, C1.X, C1.Y)) continue;
		const FVector A0 = TowerCell24(C0.X, C0.Y, Z), A1 = TowerCell24(C1.X, C1.Y, Z);
		const FVector M = (A0 + A1) * 0.5f, Dv = (A1 - A0).GetSafeNormal2D();
		for (const float Sg : { -1.f, 1.f })
		{
			const int32 D = Pick(Talk);
			if (D < 0) continue;
			FName Cn;
			UAnimationAsset* A = Clip(TowerFolk25[D], { TEXT("Talk") }, Cn);
			if (!A) { A = TowerFolk25[D].Idle; Cn = TEXT("Idle"); }
			if (Spawn(D, A, Cn, M + Dv * (Sg * 45.f), (Dv * -Sg).Rotation().Yaw, 4, -1)) ++NTalk;
		}
		break;
	}
}

void ARDDungeonGenerator::TickTower25(float Dt)
{
	using namespace RDL25f;
	APawn* Pw = UGameplayStatics::GetPlayerPawn(this, 0);
	const FVector Her = Pw ? Pw->GetActorLocation() : FVector(1e9f);
	// ---- the people of her floor (laid again when she changes floor or the switch changes)
	const int32 Mode = CVarRDTowerPeople25.GetValueOnGameThread();
	if (TowerFloorNow24 != TowerFolkFloor25 || Mode != TowerFolkMode25 || bTowerFolkLaid27 != RDTowerFolk27On()) LayTowerFolk25(TowerFloorNow24);
	const int32 N = TowerCells24;
	for (FTowerFolk25& F : TowerFolkNow25)
	{
		if (F.Kind != 3) continue;
		USkeletalMeshComponent* Bd = F.Body.Get();
		if (!Bd || !TowerFolk25.IsValidIndex(F.Def) || !TowerPlan24.IsValidIndex(F.Floor)) continue;
		// (the list of 2026-12-11, PR 8: a walk swept round what blocks it, through the rooms' doors now and then (RDList27h.cpp))
		if (TickTowerWalker27(F, Dt)) continue;
		const FRDTownsfolkDef& Df = TowerFolk25[F.Def];
		if (!F.bWalking)
		{
			F.Pause -= Dt;
			if (F.Pause > 0.f) continue;
			const float C = TowerCellSize24, Hw = N * C * 0.5f;
			const FIntPoint Cell(FMath::Clamp(FMath::FloorToInt((F.At.X + Hw) / C), 0, N - 1), FMath::Clamp(FMath::FloorToInt((F.At.Y + Hw) / C), 0, N - 1));
			const TArray<FIntPoint> W = Way(TowerPlan24[F.Floor], TowerRooms24, N, Cell, TowerFolkR25);
			if (W.Num() < 2) { F.Pause = 3.f; continue; }
			F.Path.Reset();
			for (int32 I = 1; I < W.Num(); ++I) F.Path.Add(TowerCell24(W[I].X, W[I].Y, F.Floor * TowerStoreyH24));
			F.PathI = 0; F.bWalking = true;
			if (Df.Walk) { Bd->PlayAnimation(Df.Walk, true); Bd->SetPlayRate(F.Speed / FMath::Max(F.ClipSpeed, 1.f)); F.Clip = TEXT("Walk"); }
		}
		if (!F.Path.IsValidIndex(F.PathI)) { F.bWalking = false; F.Pause = TowerFolkR25.FRandRange(1.5f, 5.f); if (Df.Idle) { Bd->PlayAnimation(Df.Idle, true); Bd->SetPlayRate(1.f); F.Clip = TEXT("Idle"); } continue; }
		const FVector To = F.Path[F.PathI];
		FVector D = To - F.At; D.Z = 0.f;
		const float Step = F.Speed * Dt, Left = D.Size();
		if (Left <= Step) { F.At = FVector(To.X, To.Y, F.At.Z); ++F.PathI; }
		else F.At += D / Left * Step;
		if (Left > 1.f) F.Yaw = FMath::RInterpTo(FRotator(0.f, F.Yaw, 0.f), D.Rotation(), Dt, 8.f).Yaw;
		Bd->SetWorldLocationAndRotation(F.At + FVector(0.f, 0.f, Df.MeshZ), FRotator(0.f, F.Yaw + Df.MeshYaw, 0.f));
	}
	// ---- the doors: open while she or a walker is near, eased; shut 1.5 s after
	// (the list of 2026-12-11, PR 8 (rd.TowerDoors27): open while one of its people goes through or she has opened it with F, shut by itself
	// 3 s after she has gone from it; the leaf solid while shut (RDList27h.cpp))
	const bool bDoors27 = RDTowerDoors27On();
	for (int32 Di = 0; Di < TowerDoorList25.Num(); ++Di)
	{
		FTowerDoor25& D = TowerDoorList25[Di];
		USceneComponent* Pv = D.Pivot.Get();
		if (!Pv) continue;
		float Want = 0.f;
		if (bDoors27) Want = TowerDoorWant27(Di, Her, Dt);
		else
		{
			bool bNear = FVector::Dist2D(Her, D.Mid) < 230.f && FMath::Abs(Her.Z - D.Mid.Z - 92.f) < 200.f;
			for (const FTowerFolk25& F : TowerFolkNow25) if (!bNear && F.Kind == 3 && F.Floor == D.Floor && FVector::Dist2D(F.At, D.Mid) < 170.f) bNear = true;
			if (bNear) D.Hold = 1.5f; else D.Hold = FMath::Max(0.f, D.Hold - Dt);
			Want = D.Hold > 0.f ? 1.f : 0.f;
		}
		if (TowerDoorForce25 >= 0) Want = TowerDoorForce25 > 0 ? 1.f : 0.f;
		if (D.Alpha != Want)
		{
			D.Alpha = TowerDoorForce25 >= 0 ? Want : FMath::FInterpConstantTo(D.Alpha, Want, Dt, 1.8f);
			const float E = D.Alpha * D.Alpha * (3.f - 2.f * D.Alpha);
			Pv->SetWorldRotation(FRotator(0.f, D.Yaw0 + D.Sign * 90.f * E, 0.f));
		}
		TowerDoorCollide27(D);
	}
}

void ARDDungeonGenerator::SetTowerDoors25(int32 Force) { TowerDoorForce25 = Force; }

bool ARDDungeonGenerator::RebuildTower25(int32 Seed)
{
	if (!bTower24) return false;
	// (another tower's seed: its design, floors and name as its door would carry them; the city's pictures stay)
	if (Seed > 0)
	{
		if (URDGameInstance* GI = URDGameInstance::Of(this)) { GI->TowerSeed24 = Seed; GI->TowerFloors24 = TowerFloors24((uint32)Seed); GI->TowerName24 = TowerName24((uint32)Seed); }
		ApplyTower24();
	}
	ClearTowerFolk25();
	for (FTowerLift24& L : TowerLifts24)
	{
		if (UStaticMeshComponent* P = L.Platform.Get()) P->DestroyComponent();
		for (const TWeakObjectPtr<UPrimitiveComponent>& G : L.Gates) if (UPrimitiveComponent* Gp = G.Get()) Gp->DestroyComponent();
		for (const TWeakObjectPtr<UPrimitiveComponent>& G : L.Bars) if (UPrimitiveComponent* Gp = G.Get()) Gp->DestroyComponent();
		for (const TWeakObjectPtr<UStaticMeshComponent>& D : L.Doors) if (UStaticMeshComponent* Dp = D.Get()) Dp->DestroyComponent();
		RDDestroyLiftCar22(L.Car22);
	}
	TowerLifts24.Reset();
	if (UStaticMeshComponent* Sp = TowerSphereC24.Get()) Sp->DestroyComponent();
	TowerSphereC24.Reset();
	const bool bPlaced = bTowerPlaced24;
	BuildTower24();
	bTowerPlaced24 = bPlaced;          // (she is kept where she stands)
	return true;
}

// ================================================================================================ for the tests
TArray<FString> ARDDungeonGenerator::GetTower25() const
{
	TArray<FString> Out = TowerLines25;
	for (int32 I = 0; I < TowerDoorList25.Num(); ++I)
	{
		const FTowerDoor25& D = TowerDoorList25[I];
		const USceneComponent* Pv = D.Pivot.Get();
		const bool bRoom = TowerRooms24.IsValidIndex(D.Room);
		// (the leaf's box as drawn: where it stands, shut across the doorway or swung into the room)
		const UPrimitiveComponent* Lf = D.Parts.Num() > 0 ? D.Parts[0].Get() : nullptr;
		const FBoxSphereBounds Lb = Lf ? Lf->Bounds : FBoxSphereBounds(ForceInit);
		Out.Add(FString::Printf(TEXT("door25|%d|%d|%d|%d|%.0f|%.0f|%.0f|%.3f|%.3f|%.3f|%.3f|%d|%.2f|%.1f|%d"), I, D.Room, D.Floor, bRoom ? TowerRooms24[D.Room].Kind : 0, D.Mid.X, D.Mid.Y, D.Mid.Z,
			D.Along.X, D.Along.Y, D.In.X, D.In.Y, D.bGlass ? 1 : 0, D.Alpha, Pv ? Pv->GetComponentRotation().Yaw : 0.f, D.Parts.Num()));
		Out.Last() += FString::Printf(TEXT("|%.0f|%.0f|%.0f|%.0f|%.0f|%.1f|%.0f|%.0f"), Lb.Origin.X, Lb.Origin.Y, Lb.Origin.Z, Lb.BoxExtent.X, Lb.BoxExtent.Y, D.Yaw0, D.Sign, D.Hold * 100.f);
	}
	for (int32 I = 0; I < TowerSeats25.Num(); ++I)
	{
		const FTowerSeat25& S = TowerSeats25[I];
		Out.Add(FString::Printf(TEXT("seat25|%d|%d|%d|%d|%.0f|%.0f|%.0f|%.0f"), I, S.Floor, S.Room, TowerRooms24.IsValidIndex(S.Room) ? TowerRooms24[S.Room].Kind : 0, S.At.X, S.At.Y, S.At.Z, S.Yaw));
	}
	for (int32 I = 0; I < TowerFolkNow25.Num(); ++I)
	{
		const FTowerFolk25& F = TowerFolkNow25[I];
		const USkeletalMeshComponent* Bd = F.Body.Get();
		const FVector B = Bd ? Bd->GetComponentLocation() : FVector::ZeroVector;
		const FVector Pel = Bd && Bd->GetBoneIndex(TEXT("pelvis")) != INDEX_NONE ? Bd->GetBoneLocation(TEXT("pelvis")) : B;
		const bool bPlaying = Bd && Bd->IsPlaying();
		Out.Add(FString::Printf(TEXT("folk25|%d|%d|%d|%d|%.0f|%.0f|%.0f|%.0f|%s|%d|%d|%.1f|%d|%s"), I, F.Floor, F.Kind, F.Def, F.At.X, F.At.Y, F.At.Z, F.Yaw, *F.Clip.ToString(), F.bWalking ? 1 : 0,
			F.Seat, Pel.Z - F.At.Z, bPlaying ? 1 : 0, TowerFolk25.IsValidIndex(F.Def) ? *TowerFolk25[F.Def].Name.ToString() : TEXT("-")));
	}
	// ---- the ceiling lights against the ceilings: each lamp's instance against the lowest flat box over it
	{
		const FName Ln = RDTowerSurf25On() && TowerPieces24.Contains(FName(TEXT("Tower.CeilingLight25"))) ? FName(TEXT("Tower.CeilingLight25")) : FName(TEXT("Tower.CeilingLight"));
		const FRDPiece* Lp = TowerPieces24.Find(Ln);
		const FRDPiece* Lp0 = TowerPieces24.Find(FName(TEXT("Tower.CeilingLight")));
		TArray<TPair<FBox, FString>> Lamps; TArray<FBox> Ceils;
		for (const TPair<FString, TObjectPtr<UInstancedStaticMeshComponent>>& Kv : TowerIsms24)
		{
			const UInstancedStaticMeshComponent* Is = Kv.Value.Get();
			if (!Is || !Is->GetStaticMesh()) continue;
			const UStaticMesh* M = Is->GetStaticMesh();
			const bool bLamp = (Lp && M == Lp->Mesh.Get()) || (Lp0 && M == Lp0->Mesh.Get());
			const bool bCube = M == TowerCube24.Get();
			if (!bLamp && !bCube) continue;
			const FBox Mb = M->GetBoundingBox();
			for (int32 I = 0; I < Is->GetInstanceCount(); ++I)
			{
				FTransform T; Is->GetInstanceTransform(I, T, true);
				const FBox Wb = Mb.TransformBy(T);
				if (bLamp) Lamps.Add(TPair<FBox, FString>(Wb, M->GetName()));
				else if (Wb.Max.Z - Wb.Min.Z <= 30.f && Wb.Max.X - Wb.Min.X >= 100.f && Wb.Max.Y - Wb.Min.Y >= 100.f) Ceils.Add(Wb);
			}
		}
		RDL25f::LampLines(Lamps, Ceils, Out);
	}
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetTowerNames25() const
{
	const ARDSection* S = GetSection(FIntPoint::ZeroValue);
	return S ? S->TowerNames25 : TArray<FString>();
}

TArray<FString> ARDDungeonGenerator::GetHvLamps25() const
{
	const ARDSection* S = GetSection(FIntPoint::ZeroValue);
	return S ? S->HvLamps25() : TArray<FString>{ TEXT("none") };
}

FString ARDDungeonGenerator::GetGoto25() const
{
	const URDGameInstance* GI = URDGameInstance::Of(this);
	return GI ? GI->GoTo25 : FString();
}

// ================================================================================================ Heaven's ceilings and the towers' names
float ARDSection::HvCeilUnder25(int32 BI, int32 K) const
{
	if (!TownBlds.IsValidIndex(BI) || !Generator) return 272.f;
	extern bool RDSurfaces23On();
	const FTownBld& B = TownBlds[BI];
	const int32 Ns = FMath::Max(1, B.Storeys);
	const bool bCore = Cores20.Contains(BI);
	// (HvSurfaces23's Under: the next slab's underside (a slab at 2 + 300 k, 30 thick) or the roof's at 2 + 300 N; a building with no core has no
	// slabs, one space up to its roof)
	float U = (!bCore || K >= Ns - 1) ? 2.f + 300.f * Ns : 300.f * (K + 1) - 28.f;
	// (its acoustic board, 1.5 cm under, where HvSurfaces23 lays one)
	if (RDSurfaces23On() && Generator->TownPlan == 5 && Generator->Piece(TEXT("Heaven.Ceil23")) && B.State != 1 && B.Kind != TK_SkyTower && B.Kind != TK_Research && B.Style >= 7) U -= 1.5f;
	return U;
}

float ARDSection::HvPanelZ25(int32 BI, int32 K, float Old) const
{
	if (!RDHangLights25On() || !Generator || !TownBlds.IsValidIndex(BI)) return Old;
	const FRDPiece* P = Generator->Piece(TEXT("Heaven.CeilingPanel20"));
	return HvCeilUnder25(BI, K) - (P ? (float)P->Size.Z : 4.f);
}

void ARDSection::HeavenTowerName25(int32 BI)
{
	if (!RDTowerSigns25On() || !Generator || !TownBlds.IsValidIndex(BI)) return;
	const FTownBld& B = TownBlds[BI];
	const FString Key = RDL25f::NameKey(ARDDungeonGenerator::TowerName24(B.Seed));
	const FName Nm(*FString::Printf(TEXT("Heaven.TowerName25_%s"), *Key));
	const FString Pre = FString::Printf(TEXT("name25|%d|"), BI);
	TowerNames25.RemoveAll([&](const FString& L) { return L.StartsWith(Pre); });
	const FRDPiece* P = Generator->Piece(Nm);
	const FVector Out(RDL25f::Dir4[FMath::Clamp((int32)B.DoorSide, 0, 3)].X, RDL25f::Dir4[FMath::Clamp((int32)B.DoorSide, 0, 3)].Y, 0.f);
	// (the door's line on the facade (TowerDoorNear24's door), the plate over the doorway's frame (232 cm), 25 cm out: Heaven's walls' outer
	// face stands 23 cm off their line)
	const FVector Door = LocalToWorld(B.DoorTile) + Out * (Generator->TileSize * 0.5f);
	const FVector At = Door + Out * 25.f + FVector(0.f, 0.f, 250.f);
	const bool bOk = P && P->Mesh && AddPiece(Nm, FTransform(FRotator(0.f, Out.Rotation().Yaw, 0.f), At), true);
	TowerNames25.Add(FString::Printf(TEXT("name25|%d|%s|%d|%.0f|%.0f|%.0f|%.3f|%.3f|%s"), BI, *Key, bOk ? 1 : 0, At.X, At.Y, At.Z, Out.X, Out.Y, *ARDDungeonGenerator::TowerName24(B.Seed)));
}

TArray<FString> ARDSection::HvLamps25() const
{
	TArray<FString> Out;
	if (!Generator) { Out.Add(TEXT("none")); return Out; }
	// (the lamps: Heaven's ceiling panels and chandeliers and their dimmed copies; the ceilings: every flat box laid (floors, slabs, roofs, the
	// acoustic boards), the lowest one over a lamp its ceiling)
	TSet<const UStaticMesh*> LampMeshes;
	for (const TCHAR* Nm : { TEXT("Heaven.CeilingPanel20"), TEXT("Heaven.CeilingPanel20.Dim23"), TEXT("Heaven.Chandelier"), TEXT("Heaven.Chandelier.Dim23") })
		if (const FRDPiece* P = Generator->Piece(Nm)) if (P->Mesh) LampMeshes.Add(P->Mesh.Get());
	TArray<TPair<FBox, FString>> Lamps; TArray<FBox> Ceils;
	TArray<UInstancedStaticMeshComponent*> Isms; GetComponents<UInstancedStaticMeshComponent>(Isms);
	for (const UInstancedStaticMeshComponent* Is : Isms)
	{
		if (!Is || !Is->GetStaticMesh()) continue;
		const UStaticMesh* M = Is->GetStaticMesh();
		const bool bLamp = LampMeshes.Contains(M);
		const FBox Mb = M->GetBoundingBox();
		for (int32 I = 0; I < Is->GetInstanceCount(); ++I)
		{
			FTransform T; Is->GetInstanceTransform(I, T, true);
			const FBox Wb = Mb.TransformBy(T);
			if (bLamp) Lamps.Add(TPair<FBox, FString>(Wb, M->GetName()));
			else if (Wb.Max.Z - Wb.Min.Z <= 40.f && Wb.Max.X - Wb.Min.X >= 100.f && Wb.Max.Y - Wb.Min.Y >= 100.f) Ceils.Add(Wb);
		}
	}
	RDL25f::LampLines(Lamps, Ceils, Out);
	return Out;
}
