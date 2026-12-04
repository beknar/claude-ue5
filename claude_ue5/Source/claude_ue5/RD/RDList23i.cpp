// The list of 2026-12-03 (the second) (docs/improvements23.txt, its plan docs/improvements23_plan.md), PR 7: Heaven's interior surfaces.
//   - "in heaven, all of the floors and walls are a single color with no texturing, and they are too reflective and somewhat blinding. most of the
//     floors are a blinding white ... grocery store floors are gray, off-white, or beige/tan ... tiled ... office floors are also gray, beige or
//     taupe or natural wood tones ... commercial carpet tiles ... if an office has hard surfaces, they are usually tiled with off-white or are made of
//     hardwood planks ... office walls are white, off-white, light gray or beige/greige, but they are not blinding": every Heaven floor tile (the
//     ground floor's and every storey's slab) was Modern.Floor in MI_HV_White (0.82, roughness 0.45), the inside of an outer wall its facing's
//     material, the ceiling the slab's white underside, the ceiling panels glowing at 6.
//   - Floors by the room's role (PR 6's plans: ERDPlanRole23; a building with no plan by its kind): one of the surfaces of 960 surfaces
//     (Heaven.Floor23.<surface>: Modern.Floor's mesh in an instance of M_HV_Surface22, textured by the world's position less MPC_HV23's origin, a
//     base colour of 0.7 or less, a roughness floor of 0.6 or more), the candidates of a role picked by a hash of the building's seed (no draw from
//     any stream: the town's plan and placings are unchanged); the rooms of one building's office group (cubicles, offices, conference rooms) alike.
//   - Walls: a lining 1.3 cm thick 0.5 cm inside every outer wall's inner face (Heaven.Lining23.<paint>), on a plain wall's whole face and round a
//     window's or a doorway's opening, storey by storey up into the slab over it; the partitions of PR 6 (Heaven.Wall23.<paint>) in the same paint
//     (white, off-white, light grey or greige at a roughness of 0.85), one paint a building.
//   - Ceilings: a 1.2 cm board of acoustic tiles (Heaven.Ceil23) under every slab and the roof, 0.3 cm below it, open where the slab is open over the
//     core's flight and shaft.
//   - The ceiling panels, ceiling lights and desk lamps laid as their ".Dim23" pieces (their lit face glowing at 1.5, 960 surfaces); the street's
//     lamps keep MI_HV_LightPanel's 6. rd.HvLight23 scales the lights inside Heaven's buildings (1 by default: a lever for the tests to measure).
//   - rd.Surfaces23 0: everything as before (a town built after the change).
#include "RD/RDSection.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDTown.h"
#include "HAL/IConsoleManager.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Misc/ScopeExit.h"
#include "Camera/CameraActor.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList23i, Log, All);

// (interior23's camera: her boom's camera was stopped by a shop's checkout and gondolas and by a door's leaf, so each setting pictured another view)
static TWeakObjectPtr<ACameraActor> GRDTestCam23;
static TWeakObjectPtr<AActor> GRDTestBack23;
bool ARDDungeonGenerator::SetTestView23(FVector At, FRotator Rot, bool bOn)
{
	APlayerController* Pc = UGameplayStatics::GetPlayerController(this, 0);
	UWorld* Wd = GetWorld();
	if (!Pc || !Wd) return false;
	if (!bOn)
	{
		if (AActor* Back = GRDTestBack23.Get()) Pc->SetViewTarget(Back);
		else if (APawn* Pw = Pc->GetPawn()) Pc->SetViewTarget(Pw);
		if (ACameraActor* C = GRDTestCam23.Get()) C->Destroy();
		GRDTestCam23.Reset(); GRDTestBack23.Reset();
		return true;
	}
	ACameraActor* C = GRDTestCam23.Get();
	if (!C)
	{
		FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		C = Wd->SpawnActor<ACameraActor>(At, Rot, Sp);
		if (!C) return false;
		GRDTestCam23 = C;
		GRDTestBack23 = Pc->GetPawn();
	}
	C->SetActorLocationAndRotation(At, Rot);
	if (Pc->GetViewTarget() != C) Pc->SetViewTarget(C);
	return true;
}

static TAutoConsoleVariable<int32> CVarRDSurfaces23(TEXT("rd.Surfaces23"), 1,
	TEXT("The list of 2026-12-03 (the second), PR 7: 1 = Heaven's interiors textured (floors by room, the outer walls lined and painted, the partitions painted, ceilings of acoustic tiles, the ceiling panels dimmed); 0 = as before (a town built after it changes)"));
static TAutoConsoleVariable<float> CVarRDHvLight23(TEXT("rd.HvLight23"), 1.f,
	TEXT("PR 7: the lights inside Heaven's buildings scaled by this (with rd.Surfaces23 on; a town built after it changes)"));
bool RDSurfaces23On() { return CVarRDSurfaces23.GetValueOnGameThread() != 0; }

namespace
{
	enum ERDSurfFloor23 : uint8 { RDSF23_TileWhite, RDSF23_TileGrey, RDSF23_TileBeige, RDSF23_CarpetGrey, RDSF23_CarpetBeige, RDSF23_CarpetTaupe,
		RDSF23_WoodLight, RDSF23_WoodNatural, RDSF23_Terrazzo, RDSF23_TileDark, RDSF23_Concrete, RDSF23_Count };
	// (960 surfaces' names: change one, change the other)
	const TCHAR* const RDSurfFloorName23[RDSF23_Count] = { TEXT("TileWhite"), TEXT("TileGrey"), TEXT("TileBeige"), TEXT("CarpetGrey"), TEXT("CarpetBeige"),
		TEXT("CarpetTaupe"), TEXT("WoodLight"), TEXT("WoodNatural"), TEXT("Terrazzo"), TEXT("TileDark"), TEXT("Concrete") };
	const TCHAR* const RDSurfPaintName23[4] = { TEXT("White"), TEXT("OffWhite"), TEXT("LightGrey"), TEXT("Greige") };

	/** the role a building of no plan is floored as, by its kind */
	uint8 RDSurfKindRole23(uint8 Kind)
	{
		switch (Kind)
		{
		case TK_Store: case TK_Shop: return PR23_Sales;
		case TK_Office: return PR23_Cubicles;
		case TK_Home: return PR23_Living;
		case TK_Tavern: return PR23_Lobby;
		case TK_Healer: return PR23_Waiting;
		case TK_Storehouse: return PR23_Teller;
		case TK_Smithy: return PR23_Bay;
		case TK_Barracks: return PR23_DayRoom;
		default: return PR23_Lobby;
		}
	}

	/** a role's floors in a building of a kind (the first the likeliest where a list repeats it) and the group its pick is shared by */
	int32 RDSurfCands23(uint8 Role, uint8 Kind, uint8 Home23, TArray<uint8, TInlineAllocator<8>>& Out)
	{
		auto Set = [&](std::initializer_list<uint8> L) { Out.Reset(); for (const uint8 X : L) Out.Add(X); };
		const bool bOfficeKind = Kind == TK_Office;
		switch (Role)
		{
		case PR23_Garage: case PR23_Bay: case PR23_Stock: case PR23_Parts:
			Set({ RDSF23_Concrete }); return 100;
		case PR23_Closet: case PR23_Vault:
			Set({ RDSF23_Concrete, RDSF23_TileGrey }); return 101;
		case PR23_Restrooms: case PR23_Bath: case PR23_Latrine: case PR23_Showers:
			Set({ RDSF23_TileDark, RDSF23_TileGrey, RDSF23_TileDark }); return 102;
		case PR23_Kitchen: case PR23_Laundry: case PR23_Break:
			Set({ RDSF23_TileWhite, RDSF23_TileBeige, RDSF23_TileGrey }); return 103;
		case PR23_Living: case PR23_Dining: case PR23_Bedroom: case PR23_Entry: case PR23_Unit:
			Set({ RDSF23_WoodLight, RDSF23_WoodNatural }); return 104;
		case PR23_GuestRoom:
			Set({ RDSF23_CarpetBeige, RDSF23_CarpetTaupe, RDSF23_WoodNatural }); return 105;
		case PR23_Data:
			Set({ RDSF23_TileGrey }); return 106;
		case PR23_Exam: case PR23_Lab:
			Set({ RDSF23_TileWhite, RDSF23_TileGrey }); return 107;
		case PR23_Sales:
			Set({ RDSF23_TileWhite, RDSF23_TileGrey, RDSF23_TileBeige }); return 108;
		case PR23_DayRoom: case PR23_Dorm:
			Set({ RDSF23_TileGrey, RDSF23_CarpetGrey }); return 109;
		case PR23_Corridor:
			if (Kind == TK_Tavern) Set({ RDSF23_CarpetTaupe, RDSF23_CarpetBeige });
			else if (Kind == TK_Home) Set({ RDSF23_TileBeige, RDSF23_WoodLight, RDSF23_TileGrey });
			else Set({ RDSF23_TileGrey, RDSF23_TileWhite });
			return 110;
		case PR23_Cubicles: case PR23_Office: case PR23_Conference:
			// (the office group: carpet tiles in grey, beige or taupe, now and then light planks or off-white tiles; one pick a building)
			Set({ RDSF23_CarpetGrey, RDSF23_CarpetBeige, RDSF23_CarpetTaupe, RDSF23_CarpetGrey, RDSF23_WoodLight, RDSF23_TileWhite }); return 111;
		default:
			break;
		}
		// (the open rooms: a lobby, a reception, a waiting room, the teller hall, a home's open plan; an office's reception and cubicle area is the
		// office group)
		if (bOfficeKind && (Role == PR23_Reception || Role == PR23_Open || Role == PR23_Lobby)) return RDSurfCands23(PR23_Cubicles, Kind, Home23, Out);
		if (Kind == TK_Home) { Set({ RDSF23_WoodLight, RDSF23_WoodNatural }); return 104; }
		if (Kind == TK_Healer || Kind == TK_Storehouse) Set({ RDSF23_Terrazzo, RDSF23_TileWhite, RDSF23_Terrazzo });
		else if (Kind == TK_Tavern) Set({ RDSF23_Terrazzo, RDSF23_TileBeige });
		else if (Kind == TK_Store || Kind == TK_Shop) Set({ RDSF23_TileWhite, RDSF23_TileGrey, RDSF23_TileBeige });
		else if (Kind == TK_Barracks) Set({ RDSF23_TileGrey, RDSF23_Concrete });
		else if (Kind == TK_Smithy) Set({ RDSF23_TileGrey, RDSF23_TileWhite });
		else Set({ RDSF23_TileWhite, RDSF23_TileBeige, RDSF23_TileGrey });
		return 112;
	}

	/** the solid parts of one of Heaven's outer wall pieces (908's and 957's shapes: a segment 300 long about its middle, 300 high), as (y0, y1,
	 *  z0, z1) in the piece's frame, each 150 either way so that neighbours touch and never overlap; none for a piece of another shape */
	void RDSurfSolids23(FName Nm, TArray<FVector4f, TInlineAllocator<4>>& Out)
	{
		Out.Reset();
		FString S = Nm.ToString();
		S.RemoveFromEnd(TEXT(".See21"));
		if (!S.StartsWith(TEXT("Modern"))) return;
		int32 Dot = INDEX_NONE;
		if (!S.FindLastChar(TEXT('.'), Dot)) return;
		const FString Part = S.Mid(Dot + 1);
		if (Part == TEXT("Wall")) Out.Add(FVector4f(-150.f, 150.f, 0.f, 300.f));
		else if (Part == TEXT("WallWindow"))
		{
			// (the opening 244 x 172 over a 90 cm sill)
			Out.Add(FVector4f(-150.f, 150.f, 0.f, 90.f)); Out.Add(FVector4f(-150.f, 150.f, 262.f, 300.f));
			Out.Add(FVector4f(-150.f, -122.f, 90.f, 262.f)); Out.Add(FVector4f(122.f, 150.f, 90.f, 262.f));
		}
		else if (Part == TEXT("WallWindow2"))
		{
			// (the glass wall: its sill and head bands; its posts are steel 10 cm thick, inside the lining's plane)
			Out.Add(FVector4f(-150.f, 150.f, 0.f, 18.f)); Out.Add(FVector4f(-150.f, 150.f, 284.f, 300.f));
		}
		else if (Part == TEXT("Doorway"))
		{
			// (clear of the steel frame, which stands 22 cm either side of the wall's line, 64 cm off the middle and up to 230)
			Out.Add(FVector4f(-150.f, -66.f, 0.f, 300.f)); Out.Add(FVector4f(66.f, 150.f, 0.f, 300.f)); Out.Add(FVector4f(-66.f, 66.f, 232.f, 300.f));
		}
	}
}

// ================================================================================================ the floors
FName ARDSection::HvFloorPiece23(int32 BI, int32 Storey, int32 I, int32 J, FName Default) const
{
	if (!RDSurfaces23On() || !Generator || Generator->TownPlan != 5 || !TownBlds.IsValidIndex(BI)) return Default;
	const FTownBld& B = TownBlds[BI];
	if (B.State == 1 || B.Kind == TK_SkyTower || B.Kind == TK_Research) return Default;
	uint8 Rl = RDSurfKindRole23(B.Kind);
	// (a planned building's room on that tile: the plan's grid (a = I, b = J or mirrored: PlanPoint23 against the shell's TownBldPoint))
	if (const FRDBldPlan23* P = Plans23.Find(BI); P && P->Storeys.IsValidIndex(Storey) && I >= 0 && J >= 0 && I < P->D && J < P->W)
	{
		const FRDPlanStorey23& S = P->Storeys[Storey];
		const int32 Bb = P->bMirror ? P->W - 1 - J : J;
		const int32 R = S.Grid.IsValidIndex(I * P->W + Bb) ? S.Grid[I * P->W + Bb] : -1;
		if (S.Rooms.IsValidIndex(R) && S.Rooms[R].Role != PR23_None) Rl = S.Rooms[R].Role;
	}
	TArray<uint8, TInlineAllocator<8>> Cands;
	const int32 Group = RDSurfCands23(Rl, B.Kind, B.Home23, Cands);
	if (Cands.Num() == 0) return Default;
	const uint32 H = HashCombine(GetTypeHash(B.Seed ^ 0x5F1A0023u), GetTypeHash(Group));
	const FName Nm(*FString::Printf(TEXT("Heaven.Floor23.%s"), RDSurfFloorName23[Cands[H % (uint32)Cands.Num()]]));
	return Generator->Piece(Nm) ? Nm : Default;
}

// ================================================================================================ the paint
int32 ARDSection::HvPaint23(int32 BI) const
{
	if (!TownBlds.IsValidIndex(BI)) return 0;
	const FTownBld& B = TownBlds[BI];
	const uint32 H = HashCombine(GetTypeHash(B.Seed ^ 0x9A1B0023u), 0x23u);
	// (shops, the market and the clinic white, off-white or light grey; the rest any of the four)
	if (B.Kind == TK_Store || B.Kind == TK_Shop || B.Kind == TK_Healer) return (int32)(H % 3u);
	return (int32)(H % 4u);
}

FName ARDSection::HvWallPiece23(int32 BI, FName Default) const
{
	if (!RDSurfaces23On() || !Generator || Generator->TownPlan != 5 || !TownBlds.IsValidIndex(BI)) return Default;
	const FName Nm(*FString::Printf(TEXT("Heaven.Wall23.%s"), RDSurfPaintName23[HvPaint23(BI)]));
	return Generator->Piece(Nm) ? Nm : Default;
}

// ================================================================================================ the lining and the ceilings
void ARDSection::HvSurfaces23(int32 BI)
{
	ON_SCOPE_EXIT { Lining23Segs.Reset(); };
	if (!RDSurfaces23On() || !Generator || Generator->TownPlan != 5 || !TownBlds.IsValidIndex(BI)) return;
	const FTownBld& B = TownBlds[BI];
	if (B.State == 1 || B.Kind == TK_SkyTower || B.Kind == TK_Research || B.Style < 7) return;
	const FName Lin(*FString::Printf(TEXT("Heaven.Lining23.%s"), RDSurfPaintName23[HvPaint23(BI)]));
	const FName Ceil(TEXT("Heaven.Ceil23"));
	const bool bLin = Generator->Piece(Lin) != nullptr, bCeil = Generator->Piece(Ceil) != nullptr;
	if (!bLin && !bCeil) return;
	// (the building's inside: drawn by its own level in Closed Structures, as its floor and storeys)
	const uint8 KindWas = Shell17Kind;
	Shell17Kind = 2;
	ON_SCOPE_EXIT { Shell17Kind = KindWas; };
	const float M = Generator->TileSize;
	const int32 Nx = B.DoorSide < 2 ? B.Max.X - B.Min.X : B.Max.Y - B.Min.Y;
	const int32 Ny = B.DoorSide < 2 ? B.Max.Y - B.Min.Y : B.Max.X - B.Min.X;
	const float Hx = Nx * M * 0.5f, Hy = Ny * M * 0.5f;
	const float Yaw0 = TownBldYaw(B);
	const bool bCore = Cores20.Contains(BI);
	const int32 Ns = FMath::Max(1, B.Storeys);
	// (the underside over storey St: the next slab's (RDHeaven20: a slab at 2 + 300 k, 30 thick, its underside at 300 k - 28) or the roof's (at
	// 2 + 300 N); a building with no core has no slabs: one space up to its roof)
	auto Under = [&](int32 St) { return (!bCore || St >= Ns - 1) ? 2.f + 300.f * Ns : 300.f * (St + 1) - 28.f; };
	int32 NLin = 0, NCeil = 0;
	// ---- the lining: each side, storey by storey, the solid parts of its pieces merged into runs of one height band
	if (bLin)
	{
		const struct { FVector2D Out; int32 N; } Sides[4] = { { FVector2D(1, 0), Ny }, { FVector2D(-1, 0), Ny }, { FVector2D(0, 1), Nx }, { FVector2D(0, -1), Nx } };
		TArray<FVector4f, TInlineAllocator<4>> Sol;
		for (int32 Si = 0; Si < 4; ++Si)
		{
			const FVector2D Out = Sides[Si].Out;
			const bool bAlongY = Si < 2;
			const float H = bAlongY ? Hx : Hy, Hoth = bAlongY ? Hy : Hx;
			const FVector2D A = bAlongY ? FVector2D(0, 1) : FVector2D(1, 0);
			const FVector2D Yp(-Out.Y, Out.X);
			const float Sg = FVector2D::DotProduct(Yp, A);
			const float OutYaw = Yaw0 + FMath::RadiansToDegrees(FMath::Atan2(Out.Y, Out.X));
			for (int32 St = 0; St < Ns; ++St)
			{
				const float Zb = 2.f + 300.f * St;
				// (up into the slab or roof over it by 1 cm; a building with no core: storey on storey up to the roof)
				const float Ztop = bCore || St == Ns - 1 ? Under(St) + 1.f - Zb : 300.f;
				TArray<FVector4f> Rects;
				for (int32 K = 0; K < Sides[Si].N; ++K)
				{
					const FName* Nm = Lining23Segs.Find(FIntVector(Si, K, St));
					if (!Nm) continue;
					RDSurfSolids23(*Nm, Sol);
					const float Sc = (K + 0.5f) * M - Hoth;
					for (const FVector4f& R : Sol)
					{
						float S0 = Sc + Sg * R.X, S1 = Sc + Sg * R.Y;
						if (S0 > S1) Swap(S0, S1);
						// (21 cm short of the corners: the run's end inside the side across's lining (20.5 to 21.8 cm in), never on its face)
						S0 = FMath::Max(S0, -Hoth + 21.f); S1 = FMath::Min(S1, Hoth - 21.f);
						const float Z0 = R.Z, Z1 = FMath::Min(R.W, Ztop);
						if (S1 - S0 < 1.f || Z1 - Z0 < 1.f) continue;
						Rects.Add(FVector4f(S0, S1, Z0, Z1));
					}
				}
				Rects.Sort([](const FVector4f& P, const FVector4f& Q) { return P.Z != Q.Z ? P.Z < Q.Z : P.W != Q.W ? P.W < Q.W : P.X < Q.X; });
				auto Emit = [&](const FVector4f& R)
				{
					const float Sm = (R.X + R.Y) * 0.5f;
					const FVector2D C = Out * (H - 21.15f) + A * Sm;
					AddPiece(Lin, FTransform(FRotator(0, OutYaw, 0), TownBldPoint(B, C.X, C.Y, Zb + R.Z), FVector(1.3f / 100.f, (R.Y - R.X) / 100.f, (R.W - R.Z) / 100.f)));
					++NLin;
				};
				for (int32 Q = 0; Q < Rects.Num(); )
				{
					FVector4f Run = Rects[Q];
					int32 Nq = Q + 1;
					while (Nq < Rects.Num() && FMath::IsNearlyEqual(Rects[Nq].Z, Run.Z, 0.01f) && FMath::IsNearlyEqual(Rects[Nq].W, Run.W, 0.01f) && Rects[Nq].X <= Run.Y + 0.01f)
					{
						Run.Y = FMath::Max(Run.Y, Rects[Nq].Y);
						++Nq;
					}
					Emit(Run);
					Q = Nq;
				}
			}
		}
	}
	// ---- the ceilings: a board a tile under each slab and the roof, open where the slab is
	if (bCeil)
		for (int32 St = 0; St < Ns; ++St)
		{
			if (!bCore && St < Ns - 1) continue;
			const float U = Under(St);
			for (int32 I = 0; I < Nx; ++I)
				for (int32 J = 0; J < Ny; ++J)
				{
					const FVector P = TownBldPoint(B, (I + 0.5f) * M - Hx, (J + 0.5f) * M - Hy, U - 1.5f);
					if (bCore && CoreOpenAt20(BI, St + 1, P)) continue;
					AddPiece(Ceil, FTransform(FRotator(0, Yaw0, 0), P, FVector(M / 100.f, M / 100.f, 1.2f / 100.f)));
					++NCeil;
				}
		}
	Surf23Counts.Add(BI, FIntVector(NLin, NCeil, 0));
	UE_LOG(LogRDList23i, Verbose, TEXT("RDSURF23 building %d (%s): %d lining boxes in %s, %d ceiling tiles"), BI, *RDTownKindName(B.Kind), NLin, *Lin.ToString(), NCeil);
}

// ================================================================================================ the lamps and lights
const FRDPiece* ARDSection::HvLampSwap23(const FRDPiece* P) const
{
	if (!P || !P->Mesh || !Generator || Generator->TownPlan != 5 || !RDSurfaces23On()) return nullptr;
	static const FName Names[3] = { FName(TEXT("Heaven.CeilingPanel20")), FName(TEXT("Heaven.Chandelier")), FName(TEXT("Heaven.Candles")) };
	static const FName Dims[3] = { FName(TEXT("Heaven.CeilingPanel20.Dim23")), FName(TEXT("Heaven.Chandelier.Dim23")), FName(TEXT("Heaven.Candles.Dim23")) };
	for (int32 K = 0; K < 3; ++K)
	{
		const FRDPiece* O = Generator->Pieces.Find(Names[K]);
		if (O != P) continue;
		return Generator->Piece(Dims[K]);
	}
	return nullptr;
}

float ARDSection::HvLight23() const
{
	if (!Generator || Generator->TownPlan != 5 || !RDSurfaces23On() || (Bld16 < 0 && Shell17Kind != 2)) return 1.f;
	return FMath::Clamp(CVarRDHvLight23.GetValueOnGameThread(), 0.f, 4.f);
}

// ================================================================================================ for the tests
TArray<FString> ARDSection::GetSurfaces23(int32 BI)
{
	TArray<FString> Out;
	if (!Generator || !TownBlds.IsValidIndex(BI)) { Out.Add(TEXT("none")); return Out; }
	const FTownBld& B = TownBlds[BI];
	auto MatOf = [&](FName Nm) -> FString
	{
		const FRDPiece* P = Generator->Piece(Nm);
		if (!P) return TEXT("-");
		if (P->Material) return P->Material->GetPathName();
		if (P->Mesh && P->Mesh->GetStaticMaterials().Num() > 0 && P->Mesh->GetStaticMaterials()[0].MaterialInterface) return P->Mesh->GetStaticMaterials()[0].MaterialInterface->GetPathName();
		return TEXT("-");
	};
	const int32 Paint = HvPaint23(BI);
	const FName Lin(*FString::Printf(TEXT("Heaven.Lining23.%s"), RDSurfPaintName23[Paint]));
	const FName Wall = HvWallPiece23(BI, TEXT("Heaven.Wall23"));
	const FIntVector* Cn = Surf23Counts.Find(BI);
	Out.Add(FString::Printf(TEXT("surf23|%d|%d|%s|%d|%d|%d|%s|%s|%s|%s|%s|%s|%d|%d"), RDSurfaces23On() ? 1 : 0, BI, *RDTownKindName(B.Kind), B.State, B.Storeys,
		Plans23.Contains(BI) ? 1 : 0, RDSurfPaintName23[Paint], *Lin.ToString(), *MatOf(Lin), *Wall.ToString(), *MatOf(Wall), *MatOf(TEXT("Heaven.Ceil23")),
		Cn ? Cn->X : 0, Cn ? Cn->Y : 0));
	const float M = Generator->TileSize;
	const int32 Nx = B.DoorSide < 2 ? B.Max.X - B.Min.X : B.Max.Y - B.Min.Y;
	const int32 Ny = B.DoorSide < 2 ? B.Max.Y - B.Min.Y : B.Max.X - B.Min.X;
	const float Hx = Nx * M * 0.5f, Hy = Ny * M * 0.5f;
	const int32 Ns = Cores20.Contains(BI) ? FMath::Max(1, B.Storeys) : 1;
	const FRDBldPlan23* P = Plans23.Find(BI);
	for (int32 K = 0; K < Ns; ++K)
	{
		// (each room's tiles (-1: a building or storey of no plan), their floor piece, their middle)
		TMap<int32, TPair<FName, TPair<FVector, int32>>> Acc;
		TMap<int32, FString> Roles;
		for (int32 I = 0; I < Nx; ++I)
			for (int32 J = 0; J < Ny; ++J)
			{
				int32 R = -1; FString RoleS = FString(TEXT("kind:")) + RDPlanRoleName23(RDSurfKindRole23(B.Kind));
				if (P && P->Storeys.IsValidIndex(K) && I < P->D && J < P->W)
				{
					const FRDPlanStorey23& S = P->Storeys[K];
					const int32 Bb = P->bMirror ? P->W - 1 - J : J;
					if (S.Grid.IsValidIndex(I * P->W + Bb)) R = S.Grid[I * P->W + Bb];
					if (S.Rooms.IsValidIndex(R)) RoleS = RDPlanRoleName23(S.Rooms[R].Role);
				}
				const FName Fl = HvFloorPiece23(BI, K, I, J, TownPiece(B, TEXT("Floor")));
				TPair<FName, TPair<FVector, int32>>& A = Acc.FindOrAdd(R, TPair<FName, TPair<FVector, int32>>(Fl, TPair<FVector, int32>(FVector::ZeroVector, 0)));
				A.Value.Key += TownBldPoint(B, (I + 0.5f) * M - Hx, (J + 0.5f) * M - Hy, 4.f + 300.f * K);
				A.Value.Value += 1;
				Roles.Add(R, RoleS);
			}
		for (const TPair<int32, TPair<FName, TPair<FVector, int32>>>& Kv : Acc)
		{
			const FVector C = Kv.Value.Value.Key / FMath::Max(1, Kv.Value.Value.Value);
			Out.Add(FString::Printf(TEXT("room23|%d|%d|%s|%s|%s|%.0f|%.0f|%.0f|%d"), K, Kv.Key, *Roles.FindRef(Kv.Key), *Kv.Value.Key.ToString(), *MatOf(Kv.Value.Key),
				C.X, C.Y, C.Z, Kv.Value.Value.Value));
		}
	}
	return Out;
}
