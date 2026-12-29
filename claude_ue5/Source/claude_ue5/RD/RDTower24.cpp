// The user's list of 2026-11-22 (docs/improvements16.txt: "the skyscrapers and very tall office buildings can have the front door or
// entrances transport them to a new level that holds only the skyscraper's floors ... office furniture and rooms that look like an
// office, as well as typical rooms that are in a modern building, like bathrooms, offices, cubicles, datacenter rooms, equipment closets,
// a cafeteria ... if the player looks out the window, she should see the layout of the city, but not be able to interact with it ...
// procedurally generated"; the plan docs/improvements16_plan.md), its twenty-fourth phase, the skyscrapers' level (heaven_tower, 948):
// - in Heaven, F at a tower's door: the city round it captured in three cube pictures (low, middle and high floors, at the hour she
//   enters, the tower itself taken out of them), kept by the game instance with the tower's seed, name and floors; then the trip into
//   the level as into a dungeon (her things carried, the way back before the door);
// - the level (a Save As copy of the castle with bTower24): no sets of rooms, no monsters; the tower built from its seed: a lobby, its
//   floors (a stair and lift core, a corridor round it, rooms along the windows: offices, cubicle farms, meeting rooms, bathrooms,
//   equipment closets, a cafeteria floor, a data centre floor, the executive floor at the top), glass all round with the city's picture
//   for its floor behind it; two lifts (one stopping at every floor, one express between the lobby and the top), the stairs; the
//   lobby's doors take her back to the street.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "Misc/ScopeExit.h"
#include "RD/RDTown.h"
#include "RD/RDGameInstance.h"
#include "RD/RDList22.h"
#include "RD/RDCombat.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "UObject/UObjectIterator.h"
#include "Components/PostProcessComponent.h"
#include "Components/SceneCaptureComponentCube.h"
#include "Engine/TextureRenderTargetCube.h"
#include "TextureResource.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Kismet/KismetRenderingLibrary.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDTower24, Log, All);

static const FIntPoint RDT24Dir4[4] = { FIntPoint(-1, 0), FIntPoint(1, 0), FIntPoint(0, -1), FIntPoint(0, 1) };
static const TCHAR* RDT24Names[12] = { TEXT("Meridian"), TEXT("Aurora"), TEXT("Summit"), TEXT("Halcyon"), TEXT("Zenith"), TEXT("Apex"), TEXT("Lumen"),
	TEXT("Vantage"), TEXT("Crestline"), TEXT("Solace"), TEXT("Beacon"), TEXT("Skyline") };

// ================================================================================================ Heaven: a tower's door
FString ARDDungeonGenerator::TowerName24(uint32 Seed)
{
	return FString::Printf(TEXT("%s Tower"), RDT24Names[(Seed >> 3) % 12u]);
}

int32 ARDDungeonGenerator::TowerFloors24(uint32 Seed)
{
	// (the lobby and the floors drawn over it in the city: RDHeaven.cpp's; the list of 2026-12-03: by the tower's design, RDList22e.cpp)
	return RDTowerFloors22(Seed);
}

int32 ARDDungeonGenerator::TowerDoorNear24(const FVector& From, FVector* OutDoor, FVector* OutOut) const
{
	if (!bTown || TownPlan != 5 || TowerLevel24.IsEmpty() || bTownTraveling) return -1;
	const ARDSection* S = GetSection(FIntPoint::ZeroValue);
	if (!S || S->IsBuilding()) return -1;
	int32 Best = -1; float BestD = 260.f;
	for (int32 I = 0; I < S->TownBlds.Num(); ++I)
	{
		const ARDSection::FTownBld& B = S->TownBlds[I];
		if (B.Kind != TK_SkyTower || B.State != 0) continue;
		const FVector Out(RDT24Dir4[B.DoorSide].X, RDT24Dir4[B.DoorSide].Y, 0.f);
		const FVector Door = S->LocalToWorld(B.DoorTile) + Out * (TileSize * 0.5f);
		const float D = FVector::Dist2D(Door, From);
		if (D < BestD && FMath::Abs(From.Z - Door.Z) < 300.f) { BestD = D; Best = I; if (OutDoor) *OutDoor = Door; if (OutOut) *OutOut = Out; }
	}
	return Best;
}

bool ARDDungeonGenerator::TowerDoorFirst24(const FVector& From, int32 I, float NearerThan, const ARDSection* BestS, bool bBestDoor, int32 BestI) const
{
	// (PR #131's review: a nearer door, container or person keeps F, as every town target yields (PR #127's rule); the tower's own door
	// leaf is no rival (F at it goes in))
	const ARDSection* S = GetSection(FIntPoint::ZeroValue);
	if (!S || !S->TownBlds.IsValidIndex(I)) return false;
	if (bBestDoor && BestS == S && BestI == S->TownBlds[I].Door) return true;
	FVector Door; TowerDoorNear24(From, &Door);
	const float D = FVector::Dist2D(Door, From);
	if (D >= NearerThan) return false;
	for (const ARDTownsfolk* T : TownPeople) if (T && FVector::Dist2D(T->GetActorLocation(), From) < FMath::Min(D, 250.f) && FMath::Abs(T->GetActorLocation().Z - From.Z) < 200.f) return false;          // (a person nearer: talking first)
	return true;
}

FString ARDDungeonGenerator::TowerDescribe24(const FVector& From, float NearerThan, const ARDSection* BestS, bool bBestDoor, int32 BestI) const
{
	const int32 I = TowerDoorNear24(From);
	if (I < 0 || !TowerDoorFirst24(From, I, NearerThan, BestS, bBestDoor, BestI)) return FString();
	const ARDSection::FTownBld& B = GetSection(FIntPoint::ZeroValue)->TownBlds[I];
	return FString::Printf(TEXT("enter %s (%d floors)"), *TowerName24(B.Seed), TowerFloors24(B.Seed));
}

FString ARDDungeonGenerator::TowerUse24(const FVector& From, float NearerThan, const ARDSection* BestS, bool bBestDoor, int32 BestI)
{
	FVector Door, Out;
	const int32 I = TowerDoorNear24(From, &Door, &Out);
	if (I < 0 || !TowerDoorFirst24(From, I, NearerThan, BestS, bBestDoor, BestI)) return FString();
	return EnterTower24(I) ? FString(TEXT("tower")) : FString();
}

bool ARDDungeonGenerator::EnterTower24(int32 BI)
{
	ARDSection* S = GetSection(FIntPoint::ZeroValue);
	if (!S || !S->TownBlds.IsValidIndex(BI) || (PlayerCombat && PlayerCombat->IsDead())) return false;
	const ARDSection::FTownBld& B = S->TownBlds[BI];
	const FVector Out(RDT24Dir4[B.DoorSide].X, RDT24Dir4[B.DoorSide].Y, 0.f);
	const FVector Door = S->LocalToWorld(B.DoorTile) + Out * (TileSize * 0.5f);
	const FVector Back = Door + Out * 450.f + FVector(0, 0, 100.f);
	const int32 Floors = TowerFloors24(B.Seed);
	URDGameInstance* GI = URDGameInstance::Of(this);
	if (GI && !bTravelDryRun)
	{
		GI->TowerSeed24 = (int32)(B.Seed & 0x7fffffff); GI->TowerFloors24 = Floors; GI->TowerName24 = TowerName24(B.Seed);
		// (the tower's frame in the city: its middle, and the way its door faces (the level's lobby doors face -Y))
		const FVector Ctr = S->TownBldPoint24(B, 0.f, 0.f, 0.f);
		GI->TowerAt24 = Ctr; GI->TowerYaw24 = Out.Rotation().Yaw;
		CaptureTowerViews24(BI);
	}
	LastTravel = TEXT("tower");
	if (bTravelDryRun) return true;
	if (!DescendToCatacombs(Back, Out.Rotation().Yaw, TowerLevel24)) return false;
	UE_LOG(LogRDTower24, Log, TEXT("RDTOWER24 into %s (seed %u, %d floors)"), *TowerName24(B.Seed), B.Seed, Floors);
	return true;
}

void ARDDungeonGenerator::TowerOutOfCity24(int32 BI, TArray<FTowerMoved24>& Moved, TArray<UPrimitiveComponent*>& Hidden, TArray<AActor*>& HiddenActors)
{
	// (the tower's pieces stand in the town's instanced components, shared with every other building: its own, those standing in its
	// footprint, moved far down for the moment; its other components and the people in it hidden from the capture)
	ARDSection* S = GetSection(FIntPoint::ZeroValue);
	if (!S || !S->TownBlds.IsValidIndex(BI)) return;
	const ARDSection::FTownBld& B = S->TownBlds[BI];
	FBox Foot(ForceInit);
	const float M = TileSize;
	const int32 Nx = B.DoorSide < 2 ? B.Max.X - B.Min.X : B.Max.Y - B.Min.Y, Ny = B.DoorSide < 2 ? B.Max.Y - B.Min.Y : B.Max.X - B.Min.X;
	for (const float Sx : { -0.5f, 0.5f }) for (const float Sy : { -0.5f, 0.5f }) Foot += S->TownBldPoint24(B, Sx * Nx * M, Sy * Ny * M, 0.f);
	Foot = Foot.ExpandBy(FVector(60.f, 60.f, 0.f));
	const float Z0 = S->GetActorLocation().Z;
	auto Inside = [&](const FVector& P) { return P.X > Foot.Min.X && P.X < Foot.Max.X && P.Y > Foot.Min.Y && P.Y < Foot.Max.Y && P.Z > Z0 - 80.f; };
	TArray<UActorComponent*> Comps; S->GetComponents(UPrimitiveComponent::StaticClass(), Comps);
	for (UActorComponent* Ac : Comps)
	{
		if (UInstancedStaticMeshComponent* Is = Cast<UInstancedStaticMeshComponent>(Ac))
		{
			bool bAny = false;
			for (int32 I = 0; I < Is->GetInstanceCount(); ++I)
			{
				FTransform T; Is->GetInstanceTransform(I, T, true);
				if (!Inside(T.GetLocation())) continue;
				Moved.Add({ Is, I, T }); bAny = true;
				FTransform Far = T; Far.SetLocation(T.GetLocation() - FVector(0, 0, 1e6f));
				Is->UpdateInstanceTransform(I, Far, true, false, true);
			}
			if (bAny) Is->MarkRenderStateDirty();
		}
		// (a component of the tower's size or less: the town's ground, walk and floor are centred anywhere)
		else if (UPrimitiveComponent* P = Cast<UPrimitiveComponent>(Ac); P && P->IsVisible() && Inside(P->Bounds.Origin) && P->Bounds.BoxExtent.X < Foot.GetExtent().X + 100.f && P->Bounds.BoxExtent.Y < Foot.GetExtent().Y + 100.f) Hidden.Add(P);
	}
	if (APawn* Pw = UGameplayStatics::GetPlayerPawn(this, 0)) HiddenActors.Add(Pw);
	for (ARDTownsfolk* Fp : TownPeople) if (Fp && Inside(Fp->GetActorLocation())) HiddenActors.Add(Fp);
}

void ARDDungeonGenerator::TowerBackInCity24(const TArray<FTowerMoved24>& Moved)
{
	TSet<UInstancedStaticMeshComponent*> Dirty;
	for (const FTowerMoved24& Mv : Moved) if (UInstancedStaticMeshComponent* Is = Mv.C.Get()) { Is->UpdateInstanceTransform(Mv.I, Mv.T, true, false, true); Dirty.Add(Is); }
	for (UInstancedStaticMeshComponent* Is : Dirty) Is->MarkRenderStateDirty();
}

void ARDDungeonGenerator::CaptureTowerViews24(int32 BI)
{
	// (the city round the tower from inside it, at three heights, the tower itself taken out)
	ARDSection* S = GetSection(FIntPoint::ZeroValue);
	URDGameInstance* GI = URDGameInstance::Of(this);
	if (!S || !GI || !S->TownBlds.IsValidIndex(BI)) return;
	const ARDSection::FTownBld& B = S->TownBlds[BI];
	const double T0 = FPlatformTime::Seconds();
	TArray<FTowerMoved24> Moved; TArray<UPrimitiveComponent*> Hidden; TArray<AActor*> HiddenA;
	TowerOutOfCity24(BI, Moved, Hidden, HiddenA);
	USceneCaptureComponentCube* Cap = NewObject<USceneCaptureComponentCube>(this);
	Cap->bCaptureEveryFrame = false; Cap->bCaptureOnMovement = false; Cap->bCaptureRotation = false;
	Cap->CaptureSource = bTowerCaptureLDR24 ? ESceneCaptureSource::SCS_FinalColorLDR : ESceneCaptureSource::SCS_SceneColorHDR;
	Cap->RegisterComponent();
	for (UPrimitiveComponent* P : Hidden) Cap->HiddenComponents.Add(P);
	for (AActor* A : HiddenA) Cap->HiddenActors.Add(A);
	// (three heights: the share of the tower's storeys a capture stands for, its floor in the level)
	const int32 Floors = TowerFloors24(B.Seed);
	const float Height = FMath::Max(HeavenTowerHeight24(S, BI), 900.f);
	const float Z0 = S->GetActorLocation().Z;
	GI->TowerViews24.SetNum(3); GI->TowerViewFloors24.SetNum(3); GI->TowerViewAt24.SetNum(3);
	// (the list of 2026-12-07, PR 8: "the lobby looks one floor above the street from inside": the lowest picture stood for 12 % of the floors,
	// rounded: in a tower of 6 floors or more that is floor 1, and the lobby took it (the nearest picture). The lowest is the lobby's own now,
	// its eye over the tower's own ground (rd.TowerLobby25))
	extern bool RDTowerLobby25On();
	const bool bLobby25 = RDTowerLobby25On();
	const float Shares[3] = { bLobby25 ? 0.f : 0.12f, 0.5f, 0.88f };
	const FVector Ctr = S->TownBldPoint24(B, 0.f, 0.f, 0.f);
	(void)Height;
	// (the clouds hidden for the capture: their render-target mode drew them over near things without their depth in a cube)
	UVolumetricCloudComponent* Cl = bTowerCaptureNoClouds24 ? SkyClouds.Get() : nullptr;
	const bool bClouds = Cl && Cl->IsVisible();
	if (bClouds) Cl->SetVisibility(false);
	for (int32 K = 0; K < 3; ++K)
	{
		TObjectPtr<UTextureRenderTargetCube>& Rt = GI->TowerViews24[K];
		if (!Rt) { Rt = NewObject<UTextureRenderTargetCube>(GI); Rt->Init(FMath::Clamp(TowerCaptureSize24, 128, 2048), PF_FloatRGBA); }
		Cap->TextureTarget = Rt;
		// (PR #131's review: at the level's own eye on the floor it stands for (its storeys), not a share of the city tower's height (the
		// lobby saw the street from 6 m up))
		const int32 Fk = FMath::Clamp(FMath::RoundToInt(Shares[K] * (Floors - 1)), 0, Floors - 1);
		// (PR 7's review: the level's storey is its design's (this is brokenspire's generator: its TowerStoreyH24 is the old 350))
		const FRDTowerDesign22* Dg = RDTowerDesignOf22(RDTowerDesign22(B.Seed));
		const float Z = (bLobby25 ? Ctr.Z + 4.f : Z0) + 160.f + Fk * (Dg ? Dg->Storey : TowerStoreyH24);
		Cap->SetWorldLocation(FVector(Ctr.X, Ctr.Y, Z));
		GI->TowerViewAt24[K] = FVector(Ctr.X, Ctr.Y, Z);
		// (twice: the first capture drew the tower's pieces where they stood before they were moved (the GPU's copy of the instances is
		// brought up to date with the first one): the north and west pictures showed its own floors from inside)
		Cap->CaptureScene(); Cap->CaptureScene();
		GI->TowerViewFloors24[K] = Fk;
	}
	if (bClouds) Cl->SetVisibility(true);
	Cap->DestroyComponent();
	TowerBackInCity24(Moved);
	GI->TowerViewHour24 = GetTownHour();
	GI->TowerCaptureMs24 = (float)((FPlatformTime::Seconds() - T0) * 1000.0);
	UE_LOG(LogRDTower24, Log, TEXT("RDTOWER24 views of %s: 3 cubes of %d at %.1f h, %d pieces and %d components taken out, %.0f ms"),
		*TowerName24(B.Seed), TowerCaptureSize24, GI->TowerViewHour24, Moved.Num(), Hidden.Num(), (FPlatformTime::Seconds() - T0) * 1000.0);
}

bool ARDDungeonGenerator::CaptureCity24(int32 BI, FVector At, FRotator Rot, float Fov, int32 Width, int32 Height, const FString& Dir, const FString& File)
{
	TArray<FTowerMoved24> Moved; TArray<UPrimitiveComponent*> Hidden; TArray<AActor*> HiddenA;
	TowerOutOfCity24(BI, Moved, Hidden, HiddenA);
	USceneCaptureComponent2D* Cap = NewObject<USceneCaptureComponent2D>(this);
	UTextureRenderTarget2D* Rt = UKismetRenderingLibrary::CreateRenderTarget2D(this, FMath::Clamp(Width, 64, 4096), FMath::Clamp(Height, 64, 4096), RTF_RGBA8_SRGB);
	bool bOk = false;
	if (Cap && Rt)
	{
		Cap->bCaptureEveryFrame = false; Cap->bCaptureOnMovement = false; Cap->FOVAngle = Fov;
		Cap->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
		Cap->TextureTarget = Rt;
		Cap->RegisterComponent();
		for (UPrimitiveComponent* P : Hidden) Cap->HiddenComponents.Add(P);
		for (AActor* A : HiddenA) Cap->HiddenActors.Add(A);
		Cap->SetWorldLocationAndRotation(At, Rot);
		// (as the windows' pictures were taken: the clouds hidden)
		UVolumetricCloudComponent* Cl = bTowerCaptureNoClouds24 ? SkyClouds.Get() : nullptr;
		const bool bClouds = Cl && Cl->IsVisible();
		if (bClouds) Cl->SetVisibility(false);
		Cap->CaptureScene(); Cap->CaptureScene();
		if (bClouds) Cl->SetVisibility(true);
		UKismetRenderingLibrary::ExportRenderTarget(this, Rt, Dir, File);
		Cap->DestroyComponent();
		bOk = true;
	}
	TowerBackInCity24(Moved);
	return bOk;
}

float ARDDungeonGenerator::HeavenTowerHeight24(const ARDSection* S, int32 BI) const
{
	// (the tower's top over the street: its lobby and its floors as RDHeaven.cpp stacks them)
	// (PR 7's review: by its design: the lobby's top (2 + 300 cm), then a walled design's storeys of 300 cm from there, or Heaven.TowerMid's from
	// 30 cm over it, each overlapping the one under it by 22 cm (RDHeaven.cpp's ModernRoof, RDList22e.cpp's HeavenTowerWalls22))
	const ARDSection::FTownBld& B = S->TownBlds[BI];
	const int32 Dz = RDTowerDesign22(B.Seed);
	const float Lobby = 2.f + FMath::Max(1, B.Storeys) * 300.f;
	const int32 Above = TowerFloors24(B.Seed) - 1;
	if (RDTowerWalled22(Dz)) return Lobby + Above * TowerCityStep22(Dz);
	return Lobby + 30.f + Above * TowerCityStep22(Dz) + 22.f;
}

TArray<FString> ARDDungeonGenerator::GetTowerDoors24() const
{
	// (for the tests: "door|<building>|<x>|<y>|<z>|<out x>|<out y>|<name>|<floors>" for every tower of Heaven)
	TArray<FString> Out;
	const ARDSection* S = GetSection(FIntPoint::ZeroValue);
	if (!S || TownPlan != 5) return Out;
	for (int32 I = 0; I < S->TownBlds.Num(); ++I)
	{
		const ARDSection::FTownBld& B = S->TownBlds[I];
		if (B.Kind != TK_SkyTower || B.State != 0) continue;
		const FVector O(RDT24Dir4[B.DoorSide].X, RDT24Dir4[B.DoorSide].Y, 0.f);
		const FVector D = S->LocalToWorld(B.DoorTile) + O * (TileSize * 0.5f);
		Out.Add(FString::Printf(TEXT("door|%d|%.0f|%.0f|%.0f|%.0f|%.0f|%s|%d|%d|%.0f"), I, D.X, D.Y, D.Z, O.X, O.Y, *TowerName24(B.Seed), TowerFloors24(B.Seed), RDTowerDesign22(B.Seed), HeavenTowerHeight24(S, I)));
	}
	return Out;
}

// ================================================================================================ the tower level: its plan
namespace
{
	// (the list of 2026-12-03 (the second), PR 6: the reception and lift lobby (open to the corridor), the break room)
	enum ERDT24Kind : uint8 { T24_Lobby = 1, T24_Office, T24_Cubicles, T24_Meeting, T24_Bath, T24_Closet, T24_Cafe, T24_Data, T24_Exec, T24_Board, T24_Reception, T24_Break };
	const TCHAR* RDT24KindName(uint8 K)
	{
		switch (K)
		{
		case T24_Lobby: return TEXT("lobby"); case T24_Office: return TEXT("office"); case T24_Cubicles: return TEXT("cubicles");
		case T24_Meeting: return TEXT("meeting"); case T24_Bath: return TEXT("bathroom"); case T24_Closet: return TEXT("closet");
		case T24_Cafe: return TEXT("cafeteria"); case T24_Data: return TEXT("datacentre"); case T24_Exec: return TEXT("executive");
		case T24_Board: return TEXT("boardroom"); case T24_Reception: return TEXT("reception"); case T24_Break: return TEXT("break");
		default: return TEXT("?");
		}
	}
	/** open space a room's doorway may lead into: the corridor, the lobby, the reception and lift lobby */
	bool RDT24Open(int32 V, const TArray<ARDDungeonGenerator::FRoom24>& Rooms)
	{
		return V == -1 || (V > 0 && Rooms.IsValidIndex(V - 1) && (Rooms[V - 1].Kind == T24_Lobby || Rooms[V - 1].Kind == T24_Reception));
	}
}

void ARDDungeonGenerator::ApplyTower24()
{
	const URDGameInstance* GI = URDGameInstance::Of(this);
	TowerSeedNow24 = GI && GI->TowerSeed24 != 0 ? GI->TowerSeed24 : TowerDefaultSeed24;
	TowerFloorsNow24 = GI && GI->TowerFloors24 > 0 ? GI->TowerFloors24 : TowerFloors24((uint32)TowerSeedNow24);
	TowerNameNow24 = GI && !GI->TowerName24.IsEmpty() ? GI->TowerName24 : TowerName24((uint32)TowerSeedNow24);
	ApplyTowerDesign22();          // (the list of 2026-12-03, item 20: its design's floor and storey, RDList22e.cpp)
	DungeonKey = TEXT("tower");          // (one key for every tower (PR #131's review: a key a seed grew the save's dungeon table at every tower))
	DungeonTitle = TowerNameNow24;
	bFinalBossOn = false;
	UE_LOG(LogRDTower24, Log, TEXT("RDTOWER24 the level: %s, seed %d, %d floors"), *TowerNameNow24, TowerSeedNow24, TowerFloorsNow24);
}

void ARDDungeonGenerator::PlanTower24()
{
	// (each floor a grid of 1.5 m cells: the core in the middle (4 x 4), a corridor ring round it, and four bands of rooms along the
	// windows, split by the floor's own stream; the floor's kind (lobby, cafeteria, data centre, executive, ordinary) by the tower's seed)
	const int32 N = TowerCells24, Nf = TowerFloorsNow24;
	TowerPlan24.SetNum(Nf);
	TowerRooms24.Reset();
	FRandomStream R0(TowerSeedNow24 ^ 0x70E4);
	const int32 Cafe = Nf > 3 ? 1 + R0.RandRange(0, FMath::Max(0, Nf - 4)) : -1;
	int32 Data = Nf > 4 ? 1 + R0.RandRange(0, FMath::Max(0, Nf - 4)) : -1;
	if (Data == Cafe) Data = Data + 1 < Nf - 1 ? Data + 1 : Data - 1;
	const int32 C0 = N / 2 - 2, C1 = N / 2 + 1;          // (the core's cells, inclusive)
	const int32 B0 = C0 - 2, B1 = C1 + 2;              // (the corridor ring's outer cells)
	for (int32 K = 0; K < Nf; ++K)
	{
		TArray<int32>& G = TowerPlan24[K];
		G.Init(0, N * N);
		auto At = [&](int32 I, int32 J) -> int32& { return G[J * N + I]; };
		FRandomStream R((TowerSeedNow24 * 31) ^ (K * 7919 + 17));
		for (int32 I = 0; I < N; ++I) for (int32 J = 0; J < N; ++J)
		{
			if (I >= C0 && I <= C1 && J >= C0 && J <= C1) At(I, J) = -2;          // (the core)
			else if (I >= B0 && I <= B1 && J >= B0 && J <= B1) At(I, J) = -1;     // (the corridor)
		}
		const uint8 FloorKind = K == 0 ? T24_Lobby : K == Nf - 1 ? T24_Exec : K == Cafe ? T24_Cafe : K == Data ? T24_Data : T24_Office;
		auto AddRoom = [&](int32 X0, int32 Y0, int32 X1, int32 Y1, uint8 Kind) -> int32
		{
			FRoom24 Rm; Rm.Floor = K; Rm.Min = FIntPoint(X0, Y0); Rm.Max = FIntPoint(X1, Y1); Rm.Kind = Kind;
			const int32 Id = TowerRooms24.Add(Rm);
			for (int32 I = X0; I <= X1; ++I) for (int32 J = Y0; J <= Y1; ++J) At(I, J) = Id + 1;
			return Id;
		};
		if (FloorKind == T24_Lobby)
		{
			// (the lobby: the whole floor round the core but two bathrooms and a closet in the east band)
			AddRoom(B1 + 1, B0, N - 1, B0 + 2, T24_Bath);
			AddRoom(B1 + 1, B0 + 3, N - 1, B0 + 4, T24_Bath);
			AddRoom(B1 + 1, B0 + 5, N - 1, B1, T24_Closet);
			const int32 L = TowerRooms24.Add(FRoom24{ K, FIntPoint(0, 0), FIntPoint(N - 1, N - 1), T24_Lobby });
			for (int32 I = 0; I < N; ++I) for (int32 J = 0; J < N; ++J) if (At(I, J) == 0 || At(I, J) == -1) At(I, J) = L + 1;
			continue;
		}
		// (the list of 2026-12-03 (the second), PR 6: an office floor and the datacentre floor after the office drawings (PlanTowerFloor23);
		// rd.Plans23 0: the bands below as before)
		if (RDPlans23On() && (FloorKind == T24_Office || FloorKind == T24_Data))
		{
			PlanTowerFloor23(K, FloorKind == T24_Data, G, R, AddRoom);
			continue;
		}
		// (the four bands: north and south across the whole width (the corners theirs), west and east between them)
		struct FBand { bool bAlongX; int32 Fixed0, Fixed1, Len0, Len1; };
		const FBand Bands[4] = { { true, B1 + 1, N - 1, 0, N - 1 }, { true, 0, B0 - 1, 0, N - 1 }, { false, 0, B0 - 1, B0, B1 }, { false, B1 + 1, N - 1, B0, B1 } };
		// (which band is what on this floor)
		uint8 Whole[4] = { 0, 0, 0, 0 };
		if (FloorKind == T24_Cafe) Whole[0] = T24_Cafe;
		else if (FloorKind == T24_Data) { Whole[0] = T24_Data; Whole[1] = T24_Data; }
		else if (FloorKind == T24_Exec) Whole[0] = T24_Board;
		else
		{
			// (the list of 2026-12-03: the design's share of cubicle bands (both long bands at 1); the draw kept as before for the old design)
			const FRDTowerDesign22* Dz = RDTowerDesignOf22(TowerDesignNow22);
			const float Cub = Dz ? Dz->Cubicles : 0.6f;
			if (R.FRand() < Cub) Whole[R.RandRange(0, 1)] = T24_Cubicles;
			if (Cub >= 1.f) Whole[0] = Whole[1] = T24_Cubicles;
		}
		bool bBaths = false, bCloset = false;
		for (int32 Bi = 0; Bi < 4; ++Bi)
		{
			const FBand& Bd = Bands[Bi];
			auto Rect = [&](int32 A0, int32 A1, uint8 Kind)
			{
				if (Bd.bAlongX) return AddRoom(A0, Bd.Fixed0, A1, Bd.Fixed1, Kind);
				return AddRoom(Bd.Fixed0, A0, Bd.Fixed1, A1, Kind);
			};
			if (Whole[Bi]) { Rect(Bd.Len0, Bd.Len1, Whole[Bi]); continue; }
			// (split along its length: the across bands' end rooms reach past the corner into the corridor's span)
			TArray<int32> Cuts;
			int32 A = Bd.Len0;
			if (Bd.bAlongX)
			{
				const int32 E0 = B0 + R.RandRange(1, 2), E1 = B1 - R.RandRange(1, 2);          // (the end rooms' inner edges)
				Cuts = { E0 };
				if (E1 - E0 >= 5) Cuts.Add(E0 + (E1 - E0) / 2);
				Cuts.Add(E1);
			}
			else
			{
				const FRDTowerDesign22* Dc = RDTowerDesignOf22(TowerDesignNow22);
				for (int32 L = Bd.Len0 + R.RandRange(2, 3); L < Bd.Len1 - 1; L += R.RandRange(2, Dc ? FMath::Max(2, Dc->Cut) : 4)) Cuts.Add(L);
			}
			TArray<FIntPoint> Spans;
			for (const int32 Cx : Cuts) { if (Cx > A) { Spans.Add(FIntPoint(A, Cx - 1)); A = Cx; } }
			Spans.Add(FIntPoint(A, Bd.Len1));
			for (const FIntPoint& Sp : Spans)
			{
				const int32 Len = Sp.Y - Sp.X + 1;
				uint8 Kind;
				// (every floor its two bathrooms and a closet, in the side bands; the rest offices and meeting rooms)
				if (!Bd.bAlongX && !bBaths && Len <= 3) { Kind = T24_Bath; bBaths = Rect(Sp.X, Sp.Y, Kind) >= 0; continue; }
				if (!Bd.bAlongX && !bCloset && Len <= 3 && bBaths) { Kind = T24_Closet; bCloset = true; Rect(Sp.X, Sp.Y, Kind); continue; }
				Kind = FloorKind == T24_Exec ? T24_Exec : (Len >= 4 && R.FRand() < (RDTowerDesignOf22(TowerDesignNow22) ? RDTowerDesignOf22(TowerDesignNow22)->Meeting : 0.35f)) ? T24_Meeting : T24_Office;
				Rect(Sp.X, Sp.Y, Kind);
			}
		}
		// (a floor that drew no bathroom or closet: the smallest offices become them)
		for (int32 Pass = 0; Pass < 2; ++Pass)
		{
			if (Pass == 0 ? bBaths : bCloset) continue;
			int32 Pick = -1, PickA = 1 << 30;
			for (int32 Ri = 0; Ri < TowerRooms24.Num(); ++Ri)
			{
				const FRoom24& Rm = TowerRooms24[Ri];
				const int32 Ar = (Rm.Max.X - Rm.Min.X + 1) * (Rm.Max.Y - Rm.Min.Y + 1);
				if (Rm.Floor == K && (Rm.Kind == T24_Office || Rm.Kind == T24_Exec) && Ar < PickA) { PickA = Ar; Pick = Ri; }
			}
			if (Pick >= 0) TowerRooms24[Pick].Kind = Pass == 0 ? T24_Bath : T24_Closet;
		}
	}
	// (each room's doorway: on its edge to the corridor (the lobby needs none), the middle cell of that edge)
	for (FRoom24& Rm : TowerRooms24)
	{
		if (Rm.Kind == T24_Lobby || Rm.Kind == T24_Reception || Rm.bDoor23) continue;
		const TArray<int32>& G = TowerPlan24[Rm.Floor];
		TArray<TPair<FIntPoint, int32>> Edge;          // (a cell of the room and the way to the corridor or lobby)
		for (int32 I = Rm.Min.X; I <= Rm.Max.X; ++I) for (int32 J = Rm.Min.Y; J <= Rm.Max.Y; ++J)
			for (int32 D = 0; D < 4; ++D)
			{
				const FIntPoint Q(I + RDT24Dir4[D].X, J + RDT24Dir4[D].Y);
				if (Q.X < 0 || Q.Y < 0 || Q.X >= N || Q.Y >= N) continue;
				const int32 V = G[Q.Y * N + Q.X];
				const bool bOpen = RDT24Open(V, TowerRooms24);
				if (bOpen) Edge.Add(TPair<FIntPoint, int32>(FIntPoint(I, J), D));
			}
		if (Edge.Num() > 0) { const TPair<FIntPoint, int32>& E = Edge[Edge.Num() / 2]; Rm.DoorCell = E.Key; Rm.DoorDir = E.Value; }
	}
}

// ================================================================================================ the list of 2026-12-03 (the second), PR 6
void ARDDungeonGenerator::PlanTowerFloor23(int32 K, bool bData, TArray<int32>& G, FRandomStream& R, TFunctionRef<int32(int32, int32, int32, int32, uint8)> AddRoom)
{
	// (office-floor1.jpg round the tower's core: the lifts' doors open on the core's east face, the stair's on its north; the corridor ring round
	// it (two cells), the bands along the windows (B0 cells deep) as before. offoce-floor2.jpg on the datacentre floor)
	const int32 N = TowerCells24;
	const int32 C0 = N / 2 - 2, C1 = N / 2 + 1, B0 = C0 - 2, B1 = C1 + 2;
	auto Named = [&](int32 Id, const TCHAR* Rl) { if (TowerRooms24.IsValidIndex(Id)) TowerRooms24[Id].Role23 = Rl; return Id; };
	auto SetDoor = [&](int32 Id, const FIntPoint& Cell, int32 Dir) { if (!TowerRooms24.IsValidIndex(Id)) return; FRoom24& Rm = TowerRooms24[Id]; Rm.DoorCell = Cell; Rm.DoorDir = Dir; Rm.bDoor23 = true; };
	auto SetDoor2 = [&](int32 Id, const FIntPoint& Cell, int32 Dir) { if (!TowerRooms24.IsValidIndex(Id)) return; FRoom24& Rm = TowerRooms24[Id]; Rm.Door2Cell = Cell; Rm.Door2Dir = Dir; };
	const FRDTowerDesign22* Dz = RDTowerDesignOf22(TowerDesignNow22);
	const float Cub = Dz ? Dz->Cubicles : 0.6f, Meet = Dz ? Dz->Meeting : 0.35f;
	// ---- the ring's sides by the core: the reception and lift lobby before the lifts (open to the corridor; its "doorway" the lifts'), the
	// women's and men's restrooms against the core's blank west face (their doorways on the ring's corners)
	const int32 Rc = Named(AddRoom(C1 + 1, C0, B1, C1, T24_Reception), TEXT("reception"));
	SetDoor(Rc, FIntPoint(C1 + 1, C0 + 1), 0);
	Named(AddRoom(B0, C0, C0 - 1, C0 + 1, T24_Bath), TEXT("restroom women"));
	Named(AddRoom(B0, C0 + 2, C0 - 1, C1, T24_Bath), TEXT("restroom men"));
	// ---- the east band: the electrical / server closet, the break room before the reception (its doorway at the reception's south end, clear of
	// the desk at its north end), a private office
	Named(AddRoom(B1 + 1, B0, N - 1, C0 - 1, T24_Closet), TEXT("electrical and server closet"));
	SetDoor(Named(AddRoom(B1 + 1, C0, N - 1, C1, T24_Break), TEXT("break room")), FIntPoint(B1 + 1, C0), 0);
	Named(AddRoom(B1 + 1, C1 + 1, N - 1, B1, T24_Office), TEXT("office"));
	// ---- the south band: the cubicle area with a private office at each corner, each opening on the corridor's corner and off the cubicles too
	// (the datacentre floor: the datacentre)
	const int32 F0 = B0 + R.RandRange(1, 2), F1 = B1 - R.RandRange(1, 2);
	if (bData) Named(AddRoom(0, 0, N - 1, B0 - 1, T24_Data), TEXT("datacentre"));
	else
	{
		const int32 Ow = Named(AddRoom(0, 0, F0 - 1, B0 - 1, T24_Office), TEXT("corner office"));
		Named(AddRoom(F0, 0, F1, B0 - 1, T24_Cubicles), TEXT("cubicles"));
		const int32 Oe = Named(AddRoom(F1 + 1, 0, N - 1, B0 - 1, T24_Office), TEXT("corner office"));
		SetDoor2(Ow, FIntPoint(F0 - 1, (B0 - 1) / 2), 1);
		SetDoor2(Oe, FIntPoint(F1 + 1, (B0 - 1) / 2), 0);
	}
	// ---- the west band: two private offices along the windows (the datacentre floor: more of the datacentre, opening off the south one too)
	if (bData)
	{
		const int32 Dw = Named(AddRoom(0, B0, B0 - 1, B1, T24_Data), TEXT("datacentre"));
		SetDoor2(Dw, FIntPoint((B0 - 1) / 2, B0), 2);
	}
	else
	{
		Named(AddRoom(0, B0, B0 - 1, B0 + 3, T24_Office), TEXT("office"));
		Named(AddRoom(0, B0 + 4, B0 - 1, B1, T24_Office), TEXT("office"));
	}
	// ---- the north band: conference rooms A and B at its corners, private offices between, a second cubicle area on a larger floor or an open
	// plan's (the datacentre floor: three conference rooms)
	if (bData)
	{
		const int32 T1 = N / 3, T2 = (2 * N) / 3;
		Named(AddRoom(0, B1 + 1, T1 - 1, N - 1, T24_Meeting), TEXT("conference 1"));
		Named(AddRoom(T1, B1 + 1, T2 - 1, N - 1, T24_Meeting), TEXT("conference 2"));
		Named(AddRoom(T2, B1 + 1, N - 1, N - 1, T24_Meeting), TEXT("conference 3"));
		return;
	}
	const bool bLarge = N >= 14;
	const int32 E0 = bLarge ? B0 + 1 : B0 + R.RandRange(1, 2), E1 = bLarge ? B1 - 1 : B1 - R.RandRange(1, 2);
	Named(AddRoom(0, B1 + 1, E0 - 1, N - 1, T24_Meeting), TEXT("conference A"));
	Named(AddRoom(E1 + 1, B1 + 1, N - 1, N - 1, T24_Meeting), TEXT("conference B"));
	const int32 Mid = E1 - E0 + 1;
	if ((bLarge || Cub >= 1.f) && Mid >= 4)
	{
		if (Mid >= 6)
		{
			Named(AddRoom(E0, B1 + 1, E0 + 1, N - 1, T24_Office), TEXT("office"));
			Named(AddRoom(E0 + 2, B1 + 1, E1 - 2, N - 1, T24_Cubicles), TEXT("cubicles 2"));
			Named(AddRoom(E1 - 1, B1 + 1, E1, N - 1, T24_Office), TEXT("office"));
		}
		else Named(AddRoom(E0, B1 + 1, E1, N - 1, T24_Cubicles), TEXT("cubicles 2"));
		return;
	}
	for (int32 A = E0; A <= E1; )
	{
		const int32 Left = E1 - A + 1;
		int32 L = FMath::Min(Left, R.RandRange(2, 3));
		if (Left - L == 1) ++L;
		const bool bMeet = L >= 3 && R.FRand() < Meet;
		Named(AddRoom(A, B1 + 1, A + L - 1, N - 1, bMeet ? T24_Meeting : T24_Office), bMeet ? TEXT("conference C") : TEXT("office"));
		A += L;
	}
}

TArray<FString> ARDDungeonGenerator::GetTowerPlan23() const
{
	// (each floor's open cells (the corridor, the lobby, the reception's inner column: its desk stands in the outer) walked breadth first from the
	// cell before the local lift's door; a room's way: to the open cell before its doorway, then its doorway's cell)
	TArray<FString> Out;
	const int32 N = TowerCells24;
	if (TowerPlan24.Num() == 0 || TowerLifts24.Num() == 0) { Out.Add(TEXT("none")); return Out; }
	const int32 C0 = N / 2 - 2, C1 = N / 2 + 1, B1 = C1 + 2;
	const float H = TowerStoreyH24;
	// (the local lift's door: on the core's east face (its column C1 | C1 + 1), row C0 + 2 (BuildTower24's lift A))
	const int32 Si = C1 + 1, Sj = C0 + 2;
	const FVector Ld = TowerCell24(Si, Sj, 0.f);
	Out.Add(FString::Printf(TEXT("lift23|%.0f|%.0f|%d|%d"), Ld.X, Ld.Y, Si, Sj));
	for (int32 K = 1; K < TowerPlan24.Num(); ++K)
	{
		const TArray<int32>& G = TowerPlan24[K];
		auto Walk = [&](int32 I, int32 J)
		{
			if (I < 0 || J < 0 || I >= N || J >= N) return false;
			const int32 V = G[J * N + I];
			if (V > 0 && TowerRooms24.IsValidIndex(V - 1) && TowerRooms24[V - 1].Kind == T24_Reception) return I < B1 || J < C1 - 1;          // (the desk's two cells)
			return RDT24Open(V, TowerRooms24);
		};
		TArray<int32> Prev; Prev.Init(-2, N * N);
		TArray<FIntPoint> Q;
		if (Walk(Si, Sj)) { Q.Add(FIntPoint(Si, Sj)); Prev[Sj * N + Si] = -1; }
		for (int32 Hh = 0; Hh < Q.Num(); ++Hh)
			for (int32 D = 0; D < 4; ++D)
			{
				const FIntPoint Nb = Q[Hh] + RDT24Dir4[D];
				if (!Walk(Nb.X, Nb.Y) || Prev[Nb.Y * N + Nb.X] != -2) continue;
				Prev[Nb.Y * N + Nb.X] = Q[Hh].Y * N + Q[Hh].X; Q.Add(Nb);
			}
		for (int32 Ri = 0; Ri < TowerRooms24.Num(); ++Ri)
		{
			const FRoom24& Rm = TowerRooms24[Ri];
			if (Rm.Floor != K) continue;
			const FVector C = TowerCell24((Rm.Min.X + Rm.Max.X) * 0.5f, (Rm.Min.Y + Rm.Max.Y) * 0.5f, K * H);
			Out.Add(FString::Printf(TEXT("room23|%d|%d|%s|%s|%.0f|%.0f|%.0f"), Ri, K, RDT24KindName(Rm.Kind), Rm.Role23.IsEmpty() ? TEXT("-") : *Rm.Role23, C.X, C.Y, K * H));
			// (the doorway on the open floor: its own, else its second)
			FIntPoint Dc = Rm.DoorCell, Q0 = Rm.DoorCell + RDT24Dir4[FMath::Clamp(Rm.DoorDir, 0, 3)];
			if (Rm.Kind == T24_Reception) Q0 = Dc;
			if (!(Q0.X >= 0 && Q0.Y >= 0 && Q0.X < N && Q0.Y < N && Prev[Q0.Y * N + Q0.X] != -2) && Rm.Door2Dir >= 0) { Dc = Rm.Door2Cell; Q0 = Dc + RDT24Dir4[Rm.Door2Dir]; }
			if (Q0.X < 0 || Q0.Y < 0 || Q0.X >= N || Q0.Y >= N || Prev[Q0.Y * N + Q0.X] == -2) { Out.Add(FString::Printf(TEXT("route23|%d|"), Ri)); continue; }
			TArray<FIntPoint> Way;
			for (int32 I = Q0.Y * N + Q0.X, Guard = 0; I >= 0 && Guard < N * N; I = Prev[I], ++Guard) Way.Insert(FIntPoint(I % N, I / N), 0);
			if (Dc != Q0) Way.Add(Dc);
			FString S;
			for (const FIntPoint& W : Way) { const FVector P = TowerCell24(W.X, W.Y, 0.f); S += FString::Printf(TEXT("%s%.0f,%.0f"), S.IsEmpty() ? TEXT("") : TEXT(";"), P.X, P.Y); }
			Out.Add(FString::Printf(TEXT("route23|%d|%s"), Ri, *S));
		}
	}
	return Out;
}

// ================================================================================================ the tower level: its build
FVector ARDDungeonGenerator::TowerCell24(float I, float J, float Z) const
{
	const float C = TowerCellSize24, W = TowerCells24 * C;
	return FVector((I + 0.5f) * C - W * 0.5f, (J + 0.5f) * C - W * 0.5f, Z);
}

UInstancedStaticMeshComponent* ARDDungeonGenerator::TowerIsm24(UStaticMesh* Mesh, UMaterialInterface* Mat, bool bCollide)
{
	if (!Mesh) return nullptr;
	const FString Key = FString::Printf(TEXT("%s|%s|%d"), *GetNameSafe(Mesh), *GetNameSafe(Mat), bCollide ? 1 : 0);
	if (TObjectPtr<UInstancedStaticMeshComponent>* F = TowerIsms24.Find(Key)) return *F;
	UInstancedStaticMeshComponent* C = NewObject<UInstancedStaticMeshComponent>(this);
	C->SetStaticMesh(Mesh);
	if (Mat) for (int32 S = 0; S < FMath::Max(1, Mesh->GetStaticMaterials().Num()); ++S) C->SetMaterial(S, Mat);
	C->SetMobility(EComponentMobility::Static);
	C->SetCollisionEnabled(bCollide ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	if (bCollide) C->SetCollisionProfileName(TEXT("BlockAll"));
	C->SetCanEverAffectNavigation(false);
	C->RegisterComponent();
	C->ComponentTags.Add(TEXT("Tower24"));
	TowerIsms24.Add(Key, C);
	return C;
}

void ARDDungeonGenerator::TowerBox24(const FVector& Min, const FVector& Max, UMaterialInterface* Mat, bool bCollide)
{
	// (an engine cube (100 cm, its middle at its origin) stretched over a box)
	UInstancedStaticMeshComponent* C = TowerIsm24(TowerCube24, Mat, bCollide);
	if (!C) return;
	// (the list of 2026-12-03, item 19: "in the tower's lobby, the rooms facing the lifts, some of the panels twitch and shimmer": walls laid to
	// overlap at their ends and joints share a face's plane with the next (each stretched box its own texture coordinates): every box drawn
	// a few hundredths of a millimetre smaller than the last, by its count, so no two faces lie on one plane; rd.TowerInset22 0: as laid)
	extern bool RDTowerInset22();
	// (PR 5's run: by the count mod 25, boxes 25 apart took the same inset and 30 pairs of the lobby's faces still lay on one plane; a box
	// takes the smallest step (0.01 cm) that none of the boxes it touches has, found through a grid of 4 m cells over the whole tower)
	// (PR 5's review: shrunk on all six faces, boxes laid edge to edge (slabs, ceilings, glass) opened seams of up to 1.9 mm between them:
	// each box is grown by its step instead, so boxes meant to meet overlap by a few hundredths of a millimetre and their faces still differ)
	const FBox Raw(Min, Max);
	float E = 0.f; int32 Step = 0;
	if (RDTowerInset22())
	{
		const FBox Q = Raw.ExpandBy(1.0);
		auto CellOf = [](const FVector& P) { return FIntVector(FMath::FloorToInt(P.X / 400.f), FMath::FloorToInt(P.Y / 400.f), FMath::FloorToInt(P.Z / 400.f)); };
		const FIntVector A = CellOf(Q.Min), B = CellOf(Q.Max);
		TSet<int32> Used;
		for (int32 X = A.X; X <= B.X; ++X) for (int32 Y = A.Y; Y <= B.Y; ++Y) for (int32 Z = A.Z; Z <= B.Z; ++Z)
			if (const TArray<int32>* Ix = TowerBoxGrid22.Find(FIntVector(X, Y, Z)))
				for (const int32 I : *Ix) if (TowerBoxRaw22[I].Intersect(Q)) Used.Add(TowerBoxStep22[I]);
		Step = 1; while (Used.Contains(Step)) ++Step;
		E = 0.01f * (float)Step;
		const int32 Me = TowerBoxRaw22.Add(Raw); TowerBoxStep22.Add(Step);
		for (int32 X = A.X; X <= B.X; ++X) for (int32 Y = A.Y; Y <= B.Y; ++Y) for (int32 Z = A.Z; Z <= B.Z; ++Z) TowerBoxGrid22.FindOrAdd(FIntVector(X, Y, Z)).Add(Me);
	}
	const FVector Lo = Min - FVector(E), Hi = Max + FVector(E);
	const FVector Sz = (Hi - Lo).ComponentMax(FVector(0.5f));
	C->AddInstance(FTransform(FRotator::ZeroRotator, (Lo + Hi) * 0.5f, Sz / 100.f), true);
	// (the lobby's boxes kept for the test's probe of faces on one plane and of seams: as drawn, and as laid (what rd.TowerInset22 0 draws))
	if (Min.Z < TowerStoreyH24 - 1.f) { TowerLobbyBoxes22.Add(FBox(Lo, Hi)); TowerLobbyRaw22.Add(Raw); TowerLobbyMats22.Add(Mat); TowerLobbyInset22.Add(Step); }
	++TowerBoxes24;
}

bool ARDDungeonGenerator::TowerPiece24(FName Name, const FVector& At0, float Yaw, bool bCollide, float Sxy)
{
	FVector At = At0;
	// (a pack's piece by its table entry: its Adjust turns its front to +X and stands it centred on z 0 (948))
	const FRDPiece* P = TowerPieces24.Find(Name);
	if (!P || !P->Mesh) { TowerMissing24.Add(Name); return false; }
	// (the list of 2026-12-05, PR 5: "in some of the towers, the player cannot leave the elevator": nothing that collides on a lift's landing or
	// the row before its doors (rd.TowerLift24, RDList24e.cpp))
	if (bCollide && P->bCollision && TowerLiftKept24(Name, At, Yaw, Sxy))
	{
		TowerKeep24.Add(FString::Printf(TEXT("refused24|%s|%.0f|%.0f|%.0f"), *Name.ToString(), At.X, At.Y, At.Z));
		return false;
	}
	if (RDRest34On())          // (the list of 2026-12-28, PR 3 (RDList34b.cpp): on the desk's own faces, not its box's top)
	{
		FTransform T34(FRotator(0.f, Yaw, 0.f), At, FVector(Sxy));
		if (TowerRest34.Set(T34, FVector2D(P->Size.X * Sxy, P->Size.Y * Sxy), *Name.ToString()) == 2) return false;
		At = T34.GetLocation(); if (P->bCollision) TowerRest34.Note(P->Mesh, P->Adjust, P->Size, T34);
	}
	UInstancedStaticMeshComponent* C = TowerIsm24(P->Mesh, P->Material, bCollide && P->bCollision);
	if (!C) return false;
	C->AddInstance(P->Adjust * FTransform(FRotator(0.f, Yaw, 0.f), At, FVector(Sxy)), true);
	++TowerProps24;
	// (the list of 2026-12-07, PR 8: a chair's seat kept for the people by day (RDList25f.cpp))
	if (TowerFurnRoom25 >= 0 && (Name == FName(TEXT("Tower.OfficeChair")) || Name == FName(TEXT("Tower.Chair"))))
	{
		FTowerSeat25 St; St.Floor = FMath::RoundToInt(At.Z / FMath::Max(TowerStoreyH24, 1.f)); St.Room = TowerFurnRoom25; St.At = At; St.Yaw = Yaw;
		TowerSeats25.Add(St);
	}
	return true;
}

FVector ARDDungeonGenerator::TowerPieceSize24(FName Name) const
{
	const FRDPiece* P = TowerPieces24.Find(Name);
	return P ? P->Size : FVector(100.f);
}

void ARDDungeonGenerator::BuildTower24()
{
	const double T0 = FPlatformTime::Seconds();
	for (TPair<FString, TObjectPtr<UInstancedStaticMeshComponent>>& Kv : TowerIsms24) if (Kv.Value) Kv.Value->DestroyComponent();
	TowerIsms24.Reset(); TowerBoxes24 = 0; TowerProps24 = 0; TowerRest34 = FRDRest34(); TowerMissing24.Reset(); TowerLines24.Reset(); TowerFacadeBoxes22 = 0; TowerLobbyBoxes22.Reset(); TowerLobbyMats22.Reset(); TowerLobbyInset22.Reset();
	TowerLobbyRaw22.Reset(); TowerBoxRaw22.Reset(); TowerBoxStep22.Reset(); TowerBoxGrid22.Reset();
	TowerKeep24.Reset(); TowerRacks24.Reset();          // (the list of 2026-12-05, PR 5)
	PlanTower24();
	// (the list of 2026-12-07, PR 8: "from the first floor up, walls and ceilings look untextured and colourless": the pack's materials are laid
	// by their UVs, and every box here is the engine's cube stretched over a cell or a wall, so one repeat of their texture covered a whole
	// 1.5 m cell or 3.5 m wall and read as a flat colour. List 23's surfaces are laid by the world's position (RDList25f.cpp, rd.TowerSurf25))
	TowerSeats25.Reset(); TowerLines25.Reset();
	TowerSurfSwap25(true);
	const int32 N = TowerCells24, Nf = TowerFloorsNow24;
	const float C = TowerCellSize24, H = TowerStoreyH24, W = N * C, Hw = W * 0.5f;
	const int32 C0 = N / 2 - 2, C1 = N / 2 + 1;
	const float WallT = 12.f, Door = 225.f;
	auto RoomOf = [&](int32 K, int32 I, int32 J) -> int32 { if (I < 0 || J < 0 || I >= N || J >= N) return -3; return TowerPlan24[K][J * N + I]; };
	auto KindOf = [&](int32 V) -> uint8 { return V > 0 ? TowerRooms24[V - 1].Kind : 0; };
	auto FloorMat = [&](uint8 Kd) -> UMaterialInterface*
	{
		switch (Kd)
		{
		case T24_Lobby: return TowerLobbyFloorMat24; case T24_Bath: return TowerTileMat24; case T24_Data: case T24_Closet: return TowerConcreteMat24;
		case T24_Cafe: return TowerWoodMat24; default: return TowerFloorMat24;
		}
	};
	// ---- the stair core's cells: the stairwell (two columns, four rows: r0 the landing at each floor, r1-r2 the flights, r3 the half
	// landing), the two lift shafts
	const int32 Sc0 = C0, Sc1 = C0 + 1;            // (the stair's two columns)
	const int32 R0 = C1, R1 = C1 - 1, R2 = C1 - 2, R3 = C0;          // (its rows: the floor's landing at the north)
	const int32 Lx0 = C0 + 2, Lx1 = C1;            // (the lifts' columns)
	auto InStairOpen = [&](int32 I, int32 J) { return (I == Sc0 || I == Sc1) && (J == R1 || J == R2 || J == R3); };
	auto InShaft = [&](int32 I, int32 J) { return I >= Lx0 && I <= Lx1 && J >= C0 && J <= C1; };
	for (int32 K = 0; K <= Nf; ++K)
	{
		const float Z = K * H;
		const bool bRoof = K == Nf;
		// ---- the floor slab (its top at Z) and the ceiling under it (the storey below's)
		for (int32 I = 0; I < N; ++I)
			for (int32 J = 0; J < N; ++J)
			{
				const FVector P = TowerCell24(I, J, Z);
				const bool bOpen = !bRoof && K > 0 && (InStairOpen(I, J) || InShaft(I, J));
				const bool bShaft = InShaft(I, J);
				if (bOpen || (bShaft && !bRoof)) { /* (open: the flight's way through, the lift's shaft) */ }
				else
				{
					const uint8 Kd = bRoof ? 0 : KindOf(RoomOf(K, I, J));
					UMaterialInterface* Fm = bRoof ? TowerCeilMat24.Get() : RoomOf(K, I, J) == -1 ? TowerFloorMat24.Get() : RoomOf(K, I, J) == -2 ? TowerConcreteMat24.Get() : FloorMat(Kd);
					TowerBox24(P + FVector(-C * 0.5f, -C * 0.5f, -6.f), P + FVector(C * 0.5f, C * 0.5f, 0.f), Fm, true);
					if (K > 0) TowerBox24(P + FVector(-C * 0.5f, -C * 0.5f, -26.f), P + FVector(C * 0.5f, C * 0.5f, -6.f), TowerConcreteMat24, true);
				}
				// (the ceiling's face under the slab, and its lights on every other cell)
				if (K > 0 && !(bShaft && !bRoof) && !(K < Nf && InStairOpen(I, J)))
				{
					TowerBox24(P + FVector(-C * 0.5f, -C * 0.5f, -30.f), P + FVector(C * 0.5f, C * 0.5f, -26.f), TowerCeilMat24, false);
					if ((I + J) % 2 == 0 && RoomOf(K - 1, I, J) != -2) TowerCeilLamp25(P);          // (the list of 2026-12-07, PR 8: under the ceiling's face, RDList25f.cpp)
				}
			}
		if (bRoof) break;
		const float Top = Z + H - 30.f;          // (the walls stand to the ceiling)
		// ---- the facade: glass a cell, a mullion at each cell's edge, a spandrel at the slab
		// (the list of 2026-12-03: the other designs' facades, RDList22e.cpp)
		if (TowerDesignNow22 > 0) TowerFacade22(K, Z, Top);
		else
		for (int32 Si = 0; Si < 4; ++Si)
			for (int32 T = 0; T < N; ++T)
			{
				const float A = (T + 0.5f) * C - Hw, A0 = T * C - Hw, A1 = (T + 1) * C - Hw;
				const float Fx = Si == 0 ? -Hw : Si == 1 ? Hw : A, Fy = Si == 2 ? -Hw : Si == 3 ? Hw : A;
				const bool bX = Si < 2;
				const FVector Mn = bX ? FVector(Fx - 4.f, A0, Z) : FVector(A0, Fy - 4.f, Z);
				const FVector Mx = bX ? FVector(Fx + 4.f, A1, Top) : FVector(A1, Fy + 4.f, Top);
				// (the lobby's doors: two cells of the south front, glass doors under a sign)
				const bool bEntry = K == 0 && Si == 2 && (T == N / 2 - 1 || T == N / 2);
				TowerBox24(Mn, Mx, bEntry ? TowerDoorGlassMat24 : TowerGlassMat24, true);
				const FVector M0 = bX ? FVector(Fx - 10.f, A0 - 5.f, Z) : FVector(A0 - 5.f, Fy - 10.f, Z);
				TowerBox24(M0, M0 + FVector(bX ? 20.f : 10.f, bX ? 10.f : 20.f, H), TowerMetalMat24, true);
				const FVector S0 = bX ? FVector(Fx - 8.f, A0, Z) : FVector(A0, Fy - 8.f, Z);
				TowerBox24(S0, S0 + FVector(bX ? 16.f : C, bX ? C : 16.f, 12.f), TowerMetalMat24, true);
			}
		if (K == 0)
		{
			const FVector Dm = TowerCell24(N * 0.5f - 0.5f, 0.f, 0.f);
			TowerExit24 = FVector(Dm.X, -Hw, 0.f);
			// (the list of 2026-12-07, PR 8: "an exit sign over the lobby's way out": the pack's sign stood against the doors' glass; a lit EXIT
			// hung from the lobby's ceiling over the doors takes its place where 972 made it (TowerSigns25))
			extern bool RDTowerSigns25On();
			if (!RDTowerSigns25On() || !TowerPieces24.Contains(FName(TEXT("Tower.Sign25_EXIT"))))
			TowerPiece24(TEXT("Tower.ExitSign"), FVector(Dm.X, -Hw + 14.f, 260.f), 90.f, false);
		}
		// ---- the walls between rooms, the corridor and the core: on every cell edge between two kinds of space
		for (int32 I = 0; I < N; ++I)
			for (int32 J = 0; J < N; ++J)
				for (int32 D = 1; D <= 3; D += 2)          // (each edge once: +X and +Y)
				{
					const int32 I2 = I + RDT24Dir4[D].X, J2 = J + RDT24Dir4[D].Y;
					if (I2 >= N || J2 >= N) continue;
					const int32 A = RoomOf(K, I, J), B = RoomOf(K, I2, J2);
					if (A == B) continue;
					// (the core's own edges are built with the core)
					if (A == -2 || B == -2) continue;
					// (the lobby open to the corridor it surrounds)
					const uint8 Ka = KindOf(A), Kb = KindOf(B);
					if ((A == -1 && Kb == T24_Lobby) || (B == -1 && Ka == T24_Lobby)) continue;
					// (the list of 2026-12-03 (the second), PR 6: the reception and lift lobby open to the corridor and the lobby)
					if (RDT24Open(A, TowerRooms24) && RDT24Open(B, TowerRooms24)) continue;
					const bool bAlongY = D == 1;          // (an edge across +X runs along Y)
					const FVector Mid = TowerCell24(I + (bAlongY ? 0.5f : 0.f), J + (bAlongY ? 0.f : 0.5f), Z);
					// (a doorway: the room's own door cell and way)
					bool bDoor = false;
					for (const int32 V : { A, B })
						if (V > 0)
						{
							const FRoom24& Rm = TowerRooms24[V - 1];
							const FIntPoint Q = Rm.DoorCell + RDT24Dir4[Rm.DoorDir];
							if ((Rm.DoorCell == FIntPoint(I, J) && Q == FIntPoint(I2, J2)) || (Rm.DoorCell == FIntPoint(I2, J2) && Q == FIntPoint(I, J))) bDoor = true;
							// (PR 6: a room's second doorway, into the room it opens off)
							if (Rm.Door2Dir >= 0)
							{
								const FIntPoint Q2 = Rm.Door2Cell + RDT24Dir4[Rm.Door2Dir];
								if ((Rm.Door2Cell == FIntPoint(I, J) && Q2 == FIntPoint(I2, J2)) || (Rm.Door2Cell == FIntPoint(I2, J2) && Q2 == FIntPoint(I, J))) bDoor = true;
							}
						}
					const bool bGlass = Ka == T24_Meeting || Kb == T24_Meeting || Ka == T24_Board || Kb == T24_Board;
					UMaterialInterface* Wm = bGlass && (A == -1 || B == -1) ? TowerInnerGlassMat24 : (Ka == T24_Bath || Kb == T24_Bath) ? TowerTileWallMat24 : TowerWallMat24;
					// (the list of 2026-12-01: walls meet with their ends overlapping by half a wall's thickness; a tiled or glass wall is 6 mm thinner
					// than the plain one, so where two of other materials overlap the plain one's face is in front, never on the same plane)
					const float Tw = Wm == TowerWallMat24 ? WallT : WallT - 0.6f;
					const FVector Ext = bAlongY ? FVector(Tw * 0.5f, C * 0.5f + WallT * 0.5f, 0.f) : FVector(C * 0.5f + WallT * 0.5f, Tw * 0.5f, 0.f);
					if (bDoor)
					{
						TowerBox24(Mid - Ext + FVector(0, 0, Door), Mid + Ext + FVector(0, 0, Top - Z), TowerWallMat24, true);          // (the lintel)
						const FVector Fr = bAlongY ? FVector(0, C * 0.5f - 4.f, 0) : FVector(C * 0.5f - 4.f, 0, 0);
						for (const float Sg : { -1.f, 1.f })
							TowerBox24(Mid + Fr * Sg - FVector(WallT, WallT, 0) * 0.6f, Mid + Fr * Sg + FVector(WallT, WallT, 0) * 0.6f + FVector(0, 0, Door), TowerMetalMat24, true);
					}
					else TowerBox24(Mid - Ext, Mid + Ext + FVector(0, 0, Top - Z), Wm, true);
				}
		// ---- the core: its outer walls (the stair's door on the north, the lifts' on the east), the walls between stair and lifts and
		// between the two lifts
		{
			const FVector Lo = TowerCell24(C0 - 0.5f, C0 - 0.5f, Z), Hi = TowerCell24(C1 + 0.5f, C1 + 0.5f, Z);
			const float T2 = 15.f;
			TowerBox24(FVector(Lo.X - T2, Lo.Y - T2, Z), FVector(Hi.X + T2, Lo.Y + T2, Top), TowerCoreMat24, true);          // (south)
			TowerBox24(FVector(Lo.X - T2, Lo.Y, Z), FVector(Lo.X + T2, Hi.Y, Top), TowerCoreMat24, true);                      // (west)
			// (north: the stair's door over its two columns, a wall over the lifts')
			const float Xs = TowerCell24(Sc1 + 0.5f, 0, 0).X;
			TowerBox24(FVector(Xs, Hi.Y - T2, Z), FVector(Hi.X + T2, Hi.Y + T2, Top), TowerCoreMat24, true);
			TowerBox24(FVector(Lo.X - T2, Hi.Y - T2, Z + Door + 20.f), FVector(Xs, Hi.Y + T2, Top), TowerCoreMat24, true);
			// (east: the lift doors at the middle rows, walls at the ends and above)
			const float Yl0 = TowerCell24(0, C0 + 0.5f, 0).Y, Yl1 = TowerCell24(0, C1 - 0.5f, 0).Y, Ym = TowerCell24(0, C0 + 1.5f, 0).Y;
			TowerBox24(FVector(Hi.X - T2, Lo.Y, Z), FVector(Hi.X + T2, Yl0, Top), TowerCoreMat24, true);
			TowerBox24(FVector(Hi.X - T2, Yl1, Z), FVector(Hi.X + T2, Hi.Y, Top), TowerCoreMat24, true);
			TowerBox24(FVector(Hi.X - T2, Ym - T2, Z), FVector(Hi.X + T2, Ym + T2, Top), TowerCoreMat24, true);
			TowerBox24(FVector(Hi.X - T2, Yl0, Z + Door + 20.f), FVector(Hi.X + T2, Yl1, Top), TowerCoreMat24, true);
			// (between the stair and the lifts; between the lifts)
			const float Xl = TowerCell24(Lx0 - 0.5f, 0, 0).X;
			TowerBox24(FVector(Xl - T2, Lo.Y, Z), FVector(Xl + T2, Hi.Y, Top + 30.f), TowerCoreMat24, true);
			TowerBox24(FVector(Xl, Ym - T2, Z), FVector(Hi.X, Ym + T2, Top + 30.f), TowerCoreMat24, true);
		}
		// ---- the stair: flight A up the west column from the landing to the half landing, flight B up the east column back to the next
		// floor's landing; thin treads (a solid flight stood in the head room of the one below), the wall between the flights
		if (K < Nf - 1)
		{
			const float Ya = TowerCell24(0, R1 + 0.5f, 0).Y;          // (the landing's edge)
			const float Yb = TowerCell24(0, R3 + 0.5f, 0).Y;          // (the half landing's edge)
			const float Run = (Ya - Yb) / 10.f, Rise = H * 0.5f / 10.f;
			const float XaL = TowerCell24(Sc0 - 0.5f, 0, 0).X + 2.f, XaR = TowerCell24(Sc0 + 0.5f, 0, 0).X - 6.f;
			const float XbL = TowerCell24(Sc1 - 0.5f, 0, 0).X + 6.f, XbR = TowerCell24(Sc1 + 0.5f, 0, 0).X - 2.f;
			for (int32 S = 0; S < 10; ++S)
			{
				const float Za = Z + (S + 1) * Rise;
				TowerBox24(FVector(XaL, Ya - (S + 1) * Run, Za - 30.f), FVector(XaR, Ya - S * Run, Za), TowerStairMat24, true);
				const float Zb = Z + H * 0.5f + (S + 1) * Rise;
				TowerBox24(FVector(XbL, Yb + S * Run, Zb - 30.f), FVector(XbR, Yb + (S + 1) * Run, Zb), TowerStairMat24, true);
			}
			const FVector Hl0 = TowerCell24(Sc0 - 0.5f, R3 - 0.5f, 0), Hl1 = TowerCell24(Sc1 + 0.5f, R3 + 0.5f, 0);
			TowerBox24(FVector(Hl0.X, Hl0.Y, Z + H * 0.5f - 20.f), FVector(Hl1.X, Hl1.Y, Z + H * 0.5f), TowerStairMat24, true);
			const float Xm = TowerCell24(Sc0 + 0.5f, 0, 0).X;
			TowerBox24(FVector(Xm - 6.f, Yb, Z), FVector(Xm + 6.f, Ya, Z + H), TowerCoreMat24, true);
			// (the lobby: the space under flight B and the half landing filled (PR #131's review: she could wedge herself under it))
			if (K == 0) TowerBox24(FVector(Xm + 6.f, TowerCell24(0, R3 - 0.5f, 0).Y, Z), FVector(TowerCell24(Sc1 + 0.5f, 0, 0).X, Ya, Z + 150.f), TowerCoreMat24, true);
			TowerStairs24.Add(FString::Printf(TEXT("stair|%d|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f"), K, (XaL + XaR) * 0.5f, Ya + C * 0.5f, Z, (XbL + XbR) * 0.5f, Ya + C * 0.5f, Z + H));
		}
		else
		{
			// (the top floor: a rail across the foot of the flight that is not there)
			const float Ya = TowerCell24(0, R1 + 0.5f, 0).Y;
			TowerBox24(FVector(TowerCell24(Sc0 - 0.5f, 0, 0).X, Ya - 3.f, Z), FVector(TowerCell24(Sc0 + 0.5f, 0, 0).X, Ya + 3.f, Z + 105.f), TowerMetalMat24, true);
			const float Yb = TowerCell24(0, R3 + 0.5f, 0).Y, Xm = TowerCell24(Sc0 + 0.5f, 0, 0).X;
			TowerBox24(FVector(Xm - 6.f, Yb - C, Z), FVector(Xm + 6.f, Ya, Z + 105.f), TowerMetalMat24, true);
		}
	}
	TowerSurfSwap25(false);          // (the list of 2026-12-07, PR 8: the slots given back)
	// ---- the rooms furnished
	for (int32 Ri = 0; Ri < TowerRooms24.Num(); ++Ri) FurnishTower24(Ri);
	// ---- the lifts: A at the north shaft stopping at every floor, B at the south one between the lobby and the top
	TowerLifts24.Reset();
	for (int32 L = 0; L < 2; ++L)
	{
		FTowerLift24 Lf;
		Lf.bExpress = L == 1;
		Lf.Shaft = TowerCell24(Lx0 + 0.5f, L == 0 ? C1 - 0.5f : C0 + 0.5f, 0.f);
		Lf.Entry = FVector(1, 0, 0);
		// (its door: the row nearer the other lift (the core's east face is walled at its two ends))
		Lf.Door = FVector(TowerCell24(Lx1 + 0.5f, 0, 0).X, TowerCell24(0, L == 0 ? C0 + 2 : C0 + 1, 0).Y, 0.f);
		// (the list of 2026-12-01: "if the express lift isn't already at the floor you're on, there's no way to call it": it is called from
		// every floor and stops there; ridden, it goes straight to the lobby or the top, or the floor it was called to)
		for (int32 K = 0; K < Nf; ++K) Lf.Floors.Add(K * H);
		UStaticMeshComponent* P = NewObject<UStaticMeshComponent>(this);
		P->SetMobility(EComponentMobility::Movable);
		P->SetStaticMesh(TowerCube24);
		if (TowerLiftMat24) P->SetMaterial(0, TowerLiftMat24);
		P->SetCollisionProfileName(TEXT("BlockAllDynamic"));
		P->SetCastShadow(false);
		P->SetWorldScale3D(FVector((2.f * C - 44.f) / 100.f, (2.f * C - 44.f) / 100.f, 0.2f));          // (the shaft is 270 cm between its walls)
		P->RegisterComponent();
		P->SetWorldLocation(Lf.Shaft - FVector(0, 0, 10.f));
		P->ComponentTags.Add(TEXT("TowerLift24"));
		Lf.Platform = P;
		for (int32 K = 0; K < Lf.Floors.Num(); ++K)
		{
			UBoxComponent* G = NewObject<UBoxComponent>(this);
			G->SetBoxExtent(FVector(6.f, C * 0.5f - 10.f, 130.f));
			G->SetCollisionProfileName(TEXT("BlockAll"));
			G->SetHiddenInGame(true);
			G->RegisterComponent();
			G->SetWorldLocation(FVector(Lf.Door.X + 20.f, Lf.Door.Y, Lf.Floors[K] + 132.f));
			Lf.Gates.Add(G);
		}
		// (the list of 2026-12-01: "there should be double doors that slide open": two steel leaves a floor before the gate, in the core's opening)
		TowerDoorH24 = Door + 20.f;
		for (int32 K = 0; K < Lf.Floors.Num(); ++K)
		{
			for (int32 Sd = 0; Sd < 2; ++Sd)
			{
				UStaticMeshComponent* Leaf = NewObject<UStaticMeshComponent>(this);
				Leaf->SetMobility(EComponentMobility::Movable);
				Leaf->SetStaticMesh(TowerCube24);
				if (TowerMetalMat24) Leaf->SetMaterial(0, TowerMetalMat24);
				Leaf->SetCollisionEnabled(ECollisionEnabled::NoCollision);          // (the gate's box stops her: the leaves are its look)
				Leaf->SetCastShadow(false);
				Leaf->ComponentTags.Add(TEXT("TowerLiftDoor24"));
				Leaf->RegisterComponent();
				Lf.Doors.Add(Leaf);
			}
			Lf.DoorAlpha.Add(K == 0 ? 1.f : 0.f);
		}
		Lf.Z = Lf.Floors[0];
		TowerLifts24.Add(Lf);
		UpdateTowerGates24(TowerLifts24.Last());
		// (the list of 2026-12-03, item 12: its car round the platform (the shaft 270 cm between its walls, the platform 2C - 44 wide): walls 4 cm
		// inside its edge, the ceiling 25 cm over the doors)
		{
			FTowerLift24& T = TowerLifts24.Last();
			UStaticMesh* Bx = LiftBox22 ? LiftBox22.Get() : TowerCube24.Get();
			TArray<UMaterialInterface*> Ms = LiftCarMatList22();
			while (Ms.Num() < 5) Ms.Add(TowerMetalMat24);
			// (its doorway on the landing's: the landing's leaves stand about L.Door (half a cell off the shaft's middle, toward the other lift),
			// C / 2 - 12 each way (PlaceTowerDoors24); the car's doorway that opening within its walls (PR 5's review))
			const FVector Ac = FVector::CrossProduct(FVector::UpVector, FVector(T.Entry.X, T.Entry.Y, 0.f).GetSafeNormal());
			const float Off = FVector::DotProduct(FVector(T.Door.X - T.Shaft.X, T.Door.Y - T.Shaft.Y, 0.f), Ac);
			RDMakeLiftCar22(this, Bx, Ms, FVector(T.Shaft.X, T.Shaft.Y, 0.f), T.Entry, C - 26.f, TowerDoorH24 + 25.f, T.Floors.Num(), FName(*FString::Printf(TEXT("TowerCar22_%d"), L)), T.Car22,
				Off, C * 0.5f - 12.f);
			T.Car22.OpenAlpha = T.DoorAlpha.IsValidIndex(T.At) ? T.DoorAlpha[T.At] : 1.f;
			RDPlaceLiftCar22(T.Car22, T.Z, T.Car22.OpenAlpha, -1);
		}
		for (int32 K = 0; K < TowerLifts24.Last().DoorAlpha.Num(); ++K) PlaceTowerDoors24(TowerLifts24.Last(), K);
	}
	// ---- the city outside: a sphere round the tower drawn with the picture of its floor's height
	if (TowerSphere24 && TowerViewMat24)
	{
		UStaticMeshComponent* Sp = NewObject<UStaticMeshComponent>(this);
		Sp->SetMobility(EComponentMobility::Movable);
		Sp->SetStaticMesh(TowerSphere24);
		Sp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Sp->SetCastShadow(false);
		Sp->SetWorldScale3D(FVector(TowerViewRadius24 / 50.f));
		Sp->RegisterComponent();
		TowerViewMID24 = UMaterialInstanceDynamic::Create(TowerViewMat24, this);
		Sp->SetMaterial(0, TowerViewMID24);
		TowerSphereC24 = Sp;
		TowerViewIndex24 = -1;
	}
	// ---- the lights near her (made once, moved to her floor's rooms as she changes floor)
	for (TObjectPtr<UPointLightComponent>& L : TowerLights24) if (L) L->DestroyComponent();
	TowerLights24.Reset();
	for (int32 I = 0; I < TowerLightCount24; ++I)
	{
		UPointLightComponent* L = NewObject<UPointLightComponent>(this);
		L->SetMobility(EComponentMobility::Movable);
		L->SetIntensityUnits(ELightUnits::Candelas);
		L->SetIntensity(TowerLightCd24);
		L->SetAttenuationRadius(750.f);          // (no shadows: kept short, so little shines through a wall into the next room)
		L->SetCastShadows(false);
		L->SetLightColor(FLinearColor(1.f, 0.97f, 0.92f));
		L->RegisterComponent();
		L->SetVisibility(false);
		TowerLights24.Add(L);
	}
	TowerLightFloor24 = -1;
	// (her start: inside the lobby's doors, facing in)
	TowerStart24 = TowerCell24(N * 0.5f - 0.5f, 1.5f, 100.f);
	bTowerPlaced24 = false;
	TowerLines24.Add(FString::Printf(TEXT("tower|%s|%d|%d|%d|%.0f|%.0f"), *TowerNameNow24, TowerSeedNow24, Nf, N, C, H));
	for (int32 Ri = 0; Ri < TowerRooms24.Num(); ++Ri)
	{
		const FRoom24& Rm = TowerRooms24[Ri];
		const FVector A = TowerCell24(Rm.Min.X, Rm.Min.Y, Rm.Floor * H), B = TowerCell24(Rm.Max.X, Rm.Max.Y, Rm.Floor * H);
		const FVector Dc = TowerCell24(Rm.DoorCell.X, Rm.DoorCell.Y, Rm.Floor * H);
		TowerLines24.Add(FString::Printf(TEXT("room|%d|%d|%s|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%d|%d"), Ri, Rm.Floor, RDT24KindName(Rm.Kind), A.X, A.Y, B.X, B.Y, Dc.X, Dc.Y, Rm.DoorDir, Rm.Props));
		// (the list of 2026-12-03 (the second), PR 6: its place in the office drawings and its second doorway, after the fields of before)
		{
			const FVector D2 = Rm.Door2Dir >= 0 ? TowerCell24(Rm.Door2Cell.X, Rm.Door2Cell.Y, Rm.Floor * H) : FVector::ZeroVector;
			TowerLines24.Last() += FString::Printf(TEXT("|%s|%d|%.0f|%.0f"), Rm.Role23.IsEmpty() ? TEXT("-") : *Rm.Role23, Rm.Door2Dir, D2.X, D2.Y);
		}
	}
	for (const FString& S : TowerStairs24) TowerLines24.Add(S);
	TowerStairs24.Reset();
	TowerAfterBuild25();          // (the list of 2026-12-07, PR 8: the lights tamed, the doors, signs and people; RDList25f.cpp)
	UE_LOG(LogRDTower24, Log, TEXT("RDTOWER24 built %s: %d floors, %d rooms, %d boxes, %d props in %d components, %.0f ms%s"), *TowerNameNow24, Nf, TowerRooms24.Num(),
		TowerBoxes24, TowerProps24, TowerIsms24.Num(), (FPlatformTime::Seconds() - T0) * 1000.0, TowerMissing24.Num() ? *FString::Printf(TEXT(" (missing pieces: %d)"), TowerMissing24.Num()) : TEXT(""));
	for (const FName& Mn : TowerMissing24) UE_LOG(LogRDTower24, Warning, TEXT("RDTOWER24 no piece %s"), *Mn.ToString());
}

// ================================================================================================ the rooms' furniture
void ARDDungeonGenerator::FurnishTower24(int32 Ri)
{
	FRoom24& Rm = TowerRooms24[Ri];
	const float C = TowerCellSize24, H = TowerStoreyH24;
	const float Z = Rm.Floor * H;
	FRandomStream R((TowerSeedNow24 * 131) ^ (Ri * 977 + 3));
	const int32 Before = TowerProps24;
	TowerFurnRoom25 = Ri;          // (the list of 2026-12-07, PR 8: its chairs' seats kept for the people)
	ON_SCOPE_EXIT { TowerFurnRoom25 = -1; };
	const FVector Lo = TowerCell24(Rm.Min.X - 0.5f, Rm.Min.Y - 0.5f, Z), Hi = TowerCell24(Rm.Max.X + 0.5f, Rm.Max.Y + 0.5f, Z);
	const float Lx = Hi.X - Lo.X, Ly = Hi.Y - Lo.Y;
	const bool bLong = Lx >= Ly;          // (the room's long way)
	const FVector Ctr = (Lo + Hi) * 0.5f;
	const FVector DoorAt = TowerCell24(Rm.DoorCell.X, Rm.DoorCell.Y, Z);
	const FVector DoorOut(RDT24Dir4[Rm.DoorDir].X, RDT24Dir4[Rm.DoorDir].Y, 0.f);
	// (kept clear: the door's cell and the cell before it inside)
	// (the list of 2026-12-03 (the second), PR 6: and its second doorway's, and the cells inside it where another room's doorway opens into it)
	TArray<FVector> DoorSpots23 = { DoorAt };
	if (Rm.Door2Dir >= 0) DoorSpots23.Add(TowerCell24(Rm.Door2Cell.X, Rm.Door2Cell.Y, Z));
	for (const FRoom24& Ot : TowerRooms24)
	{
		if (&Ot == &Rm || Ot.Floor != Rm.Floor) continue;
		for (int32 Dk = 0; Dk < 2; ++Dk)
		{
			const int32 Dd = Dk == 0 ? Ot.DoorDir : Ot.Door2Dir;
			if (Dd < 0 || (Dk == 0 && Ot.Kind == T24_Lobby)) continue;
			const FIntPoint Q = (Dk == 0 ? Ot.DoorCell : Ot.Door2Cell) + RDT24Dir4[Dd];
			if (Q.X >= Rm.Min.X && Q.X <= Rm.Max.X && Q.Y >= Rm.Min.Y && Q.Y <= Rm.Max.Y) DoorSpots23.Add(TowerCell24(Q.X, Q.Y, Z));
		}
	}
	auto NearDoor = [&](const FVector& P, float Rad) { for (const FVector& Ds : DoorSpots23) if (FVector::Dist2D(P, Ds) < Rad + C * 0.75f) return true; return false; };
	// (a piece against a wall: its back to the wall on the side Side (0 -X, 1 +X, 2 -Y, 3 +Y) at the share U along it)
	auto Against = [&](FName Nm, int32 Side, float U, bool bCollide = true) -> bool
	{
		const FVector Sz = TowerPieceSize24(Nm);
		const FVector In = -FVector(RDT24Dir4[Side].X, RDT24Dir4[Side].Y, 0.f);
		const float Yaw = In.Rotation().Yaw;
		const float Gap = 12.f + Sz.X * 0.5f;
		FVector P;
		if (Side < 2) P = FVector(Side == 0 ? Lo.X + Gap : Hi.X - Gap, FMath::Lerp(Lo.Y + Sz.Y * 0.5f + 15.f, Hi.Y - Sz.Y * 0.5f - 15.f, U), Z);
		else P = FVector(FMath::Lerp(Lo.X + Sz.Y * 0.5f + 15.f, Hi.X - Sz.Y * 0.5f - 15.f, U), Side == 2 ? Lo.Y + Gap : Hi.Y - Gap, Z);
		if (NearDoor(P, FMath::Max(Sz.X, Sz.Y) * 0.5f)) return false;
		return TowerPiece24(Nm, P, Yaw, bCollide);
	};
	// (the sides that are inner walls (not the facade, not the door's): the facade's sides are those at the floor's edge)
	const int32 N = TowerCells24;
	auto IsFacade = [&](int32 Side) { return (Side == 0 && Rm.Min.X == 0) || (Side == 1 && Rm.Max.X == N - 1) || (Side == 2 && Rm.Min.Y == 0) || (Side == 3 && Rm.Max.Y == N - 1); };
	const int32 DoorSide = Rm.DoorDir;          // (the side the door is on)
	auto WallSides = [&]() { TArray<int32> S; for (int32 Sd = 0; Sd < 4; ++Sd) if (!IsFacade(Sd) && Sd != DoorSide) S.Add(Sd); return S; };
	// (a solid wall: another room beyond it, not the corridor (a meeting room's corridor side is glass))
	auto SolidSide = [&](int32 Sd)
	{
		const FIntPoint Mid((Rm.Min.X + Rm.Max.X) / 2, (Rm.Min.Y + Rm.Max.Y) / 2);
		const FIntPoint Q = Sd == 0 ? FIntPoint(Rm.Min.X - 1, Mid.Y) : Sd == 1 ? FIntPoint(Rm.Max.X + 1, Mid.Y) : Sd == 2 ? FIntPoint(Mid.X, Rm.Min.Y - 1) : FIntPoint(Mid.X, Rm.Max.Y + 1);
		if (Q.X < 0 || Q.Y < 0 || Q.X >= N || Q.Y >= N) return false;
		return TowerPlan24[Rm.Floor][Q.Y * N + Q.X] > 0;
	};
	switch (Rm.Kind)
	{
	case T24_Lobby:
	{
		// (the reception desk before the core facing the doors, seats in the corners by the windows, planters, palms)
		TowerPiece24(TEXT("Tower.Reception"), TowerCell24(N * 0.5f - 0.5f, N * 0.5f - 3.6f, Z), -90.f);
		TowerPiece24(TEXT("Tower.OfficeChair"), TowerCell24(N * 0.5f - 0.5f, N * 0.5f - 2.9f, Z), -90.f);
		// (two seating groups by the front windows either side of the doors (the east band's bathrooms begin past the south band))
		for (const float Sx : { 2.5f, (float)N - 3.5f })
		{
			TowerPiece24(TEXT("Tower.SofaBig"), TowerCell24(Sx, 0.45f, Z), 90.f);
			TowerPiece24(TEXT("Tower.SofaTable"), TowerCell24(Sx, 1.35f, Z), 0.f);
			TowerPiece24(TEXT("Tower.SofaSmall"), TowerCell24(Sx, 2.3f, Z), -90.f);
			TowerPiece24(TEXT("Tower.Palm"), TowerCell24(Sx < N * 0.5f ? 0.5f : N - 1.5f, 0.6f, Z), 0.f, false);
		}
		for (int32 I = 2; I < N - 2; I += 3) TowerPiece24(TEXT("Tower.PlanterBox"), TowerCell24(I, N - 1.25f, Z), 180.f);
		TowerPiece24(TEXT("Tower.WaterDispenser"), TowerCell24(0.4f, N * 0.5f, Z), 0.f);
		TowerPiece24(TEXT("Tower.Planter"), TowerCell24(N * 0.5f - 3.2f, 0.6f, Z), 0.f);
		TowerPiece24(TEXT("Tower.Planter"), TowerCell24(N * 0.5f + 2.2f, 0.6f, Z), 0.f);
		break;
	}
	case T24_Office: case T24_Exec:
	{
		// (the list of 2026-12-07, PR 8: "empty offices": the one desk of a small office stood at its middle, near its doorway, and was skipped,
		// and its storage fell on the doorway's side; each office searched for a desk with its chair, and storage against a wall (RDList25f.cpp))
		extern bool RDTowerOffice25On();
		if (RDTowerOffice25On()) { FurnishOffice25(Ri, DoorSpots23); break; }
		// (a desk a 3 m by 3 m of room, the chair behind it, the screen and computer on it; shelving and drawers against the walls; a
		// plant in a corner)
		const int32 Desks = FMath::Max(1, FMath::RoundToInt(Lx * Ly / (Rm.Kind == T24_Exec ? 2000000.f : 1100000.f)));
		const TArray<int32> Ws = WallSides();
		for (int32 D = 0; D < Desks; ++D)
		{
			const float U = (D + 0.5f) / Desks;
			const FVector P = bLong ? FVector(FMath::Lerp(Lo.X, Hi.X, U), Ctr.Y, Z) : FVector(Ctr.X, FMath::Lerp(Lo.Y, Hi.Y, U), Z);
			if (NearDoor(P, 120.f)) continue;
			// (the desk faces the door's side of the room: the one sitting at it looks at the door)
			const float Yaw = DoorOut.Rotation().Yaw;
			TowerPiece24(TEXT("Tower.Desk"), P, Yaw);
			const FVector F = FRotator(0, Yaw, 0).Vector();
			TowerPiece24(TEXT("Tower.OfficeChair"), P - F * 75.f, Yaw);
			const float Dh = TowerPieceSize24(TEXT("Tower.Desk")).Z;
			TowerPiece24(TEXT("Tower.Monitor"), P + F * 25.f + FVector(0, 0, Dh), Yaw + 180.f, false);
			TowerPiece24(TEXT("Tower.Keyboard"), P - F * 20.f + FVector(0, 0, Dh), Yaw + 180.f, false);
		}
		for (int32 K = 0; K < Ws.Num(); ++K)
		{
			const FName Nm = Rm.Kind == T24_Exec ? FName(TEXT("Tower.BookshelfLong")) : (R.FRand() < 0.5f ? FName(TEXT("Tower.Shelving")) : FName(TEXT("Tower.Drawers")));
			Against(Nm, Ws[K], R.FRandRange(0.2f, 0.8f));
			if (R.FRand() < 0.5f) Against(TEXT("Tower.CorkBoard"), Ws[K], R.FRandRange(0.1f, 0.9f), false);
		}
		Against(TEXT("Tower.Planter"), Ws.Num() ? Ws[0] : 0, R.FRand() < 0.5f ? 0.02f : 0.98f);
		if (Rm.Kind == T24_Exec && Ws.Num()) Against(TEXT("Tower.Painting"), Ws.Last(), 0.5f, false);
		break;
	}
	case T24_Cubicles:
	{
		// (pods of 3 m by 3 m along the window side, the aisle along the corridor's: a desk, a chair, a screen and computer, screens
		// between the pods and at their aisle's ends)
		const bool bAlongX = bLong;
		const float Depth = bAlongX ? Ly : Lx;
		const float AisleSide = bAlongX ? (DoorOut.Y > 0 ? 1.f : -1.f) : (DoorOut.X > 0 ? 1.f : -1.f);          // (the corridor's side)
		const int32 Pods = FMath::Max(1, FMath::FloorToInt((bAlongX ? Lx : Ly) / 300.f));
		const float PodDepth = FMath::Min(300.f, Depth - 140.f);
		int32 Pods25 = 0;          // (the list of 2026-12-07, PR 8: the pods laid)
		for (int32 Pd = 0; Pd < Pods; ++Pd)
		{
			const float A0 = (bAlongX ? Lo.X : Lo.Y) + Pd * ((bAlongX ? Lx : Ly) / Pods), A1 = A0 + (bAlongX ? Lx : Ly) / Pods;
			const float Am = (A0 + A1) * 0.5f;
			// (the pod's middle across: the window's side of the room)
			const float Win = bAlongX ? (AisleSide > 0 ? Lo.Y : Hi.Y) : (AisleSide > 0 ? Lo.X : Hi.X);
			const float Cm = Win + AisleSide * (PodDepth * 0.5f);
			const FVector P = bAlongX ? FVector(Am, Cm, Z) : FVector(Cm, Am, Z);
			if (NearDoor(P, 100.f)) continue;
			const float Yaw = (bAlongX ? FVector(0, AisleSide, 0) : FVector(AisleSide, 0, 0)).Rotation().Yaw;          // (facing the aisle)
			const FVector F = FRotator(0, Yaw, 0).Vector();
			if (TowerPiece24(TEXT("Tower.Desk"), P - F * 30.f, Yaw)) ++Pods25;
			TowerPiece24(TEXT("Tower.OfficeChair"), P + F * 45.f, Yaw + 180.f);          // (the one sitting faces the window's way, at the desk)
			TowerPiece24(TEXT("Tower.Monitor"), P - F * 55.f + FVector(0, 0, TowerPieceSize24(TEXT("Tower.Desk")).Z), Yaw, false);
			TowerPiece24(TEXT("Tower.PcTower"), P - F * 60.f + FRotator(0, Yaw + 90.f, 0).Vector() * 70.f, Yaw);
			// (the screens: at the pod's far edge along, three panels across its depth)
			for (int32 Q = 0; Q < 3; ++Q)
			{
				const float Cq = Win + AisleSide * (50.f + Q * 100.f);
				if (AisleSide * (Cq - Win) > PodDepth) break;
				const FVector Sp = bAlongX ? FVector(A1, Cq, Z) : FVector(Cq, A1, Z);
				TowerPiece24(TEXT("Tower.Partition"), Sp, bAlongX ? 0.f : 90.f);          // (a panel runs along its own Y)
			}
		}
		const TArray<int32> Ws = WallSides();
		for (const int32 Sd : Ws) Against(TEXT("Tower.Printer"), Sd, 0.5f);
		// (the list of 2026-12-07, PR 8, r25f: a 3 m by 4.5 m "cubicles 2" fits one pod, and its middle stood within reach of the doorway: none was
		// laid and the room stood empty. It is furnished as an office then: desks, chairs and storage off the doorways (RDList25f.cpp))
		extern bool RDTowerOffice25On();
		if (Pods25 == 0 && RDTowerOffice25On()) FurnishOffice25(Ri, DoorSpots23);
		break;
	}
	case T24_Meeting: case T24_Board:
	{
		// (the list of 2026-12-07, PR 8: "the 5th floor's conference room can't be entered, the table blocks the entrance": the table stood at the
		// room's middle whatever its doorway; placed where it and its chairs keep off the doorways' cells (RDList25f.cpp))
		extern bool RDTowerTable25On();
		if (RDTowerTable25On()) { FurnishMeeting25(Ri, DoorSpots23); break; }
		// (the table along the room's length, chairs round it, a whiteboard on an inner wall)
		const bool bBig = (bLong ? Lx : Ly) >= 650.f;
		const FName Tb = bBig ? FName(TEXT("Tower.BoardTable")) : FName(TEXT("Tower.LunchTable"));
		const float Yaw = bLong ? 0.f : 90.f;
		TowerPiece24(Tb, Ctr, Yaw + (bBig ? 0.f : 90.f));
		const FVector Ts = TowerPieceSize24(Tb);
		const float Len = bBig ? Ts.X : Ts.Y, Wd = bBig ? Ts.Y : Ts.X;
		const FVector Al = FRotator(0, Yaw, 0).Vector(), Ac = FRotator(0, Yaw + 90.f, 0).Vector();
		const int32 Per = FMath::Max(2, FMath::FloorToInt(Len / 90.f));
		for (int32 Q = 0; Q < Per; ++Q)
		{
			const float U = (Q + 0.5f) / Per - 0.5f;
			for (const float Sg : { -1.f, 1.f }) TowerPiece24(TEXT("Tower.Chair"), Ctr + Al * (U * Len) + Ac * Sg * (Wd * 0.5f + 30.f), (Ac * -Sg).Rotation().Yaw);
		}
		const TArray<int32> Ws = WallSides();
		for (const int32 Sd : Ws) if (SolidSide(Sd)) { Against(TEXT("Tower.Whiteboard"), Sd, 0.5f, false); break; }
		break;
	}
	case T24_Bath:
	{
		// (the list of 2026-12-03 (the second), PR 6: a restroom of the office plan (3 m by 3 m against the core): two toilets against the wall across
		// from its doorway with a stall's panel between them, a sink and a towel dispenser on the side wall away from the doorway, a bin)
		if (Rm.Role23.StartsWith(TEXT("restroom")))
		{
			const FVector Out = DoorOut;                     // (the doorway's way out)
			const FVector Ac(-Out.Y, Out.X, 0.f);             // (across the room)
			const float Hd = (FMath::Abs(Out.X) > 0.5f ? Lx : Ly) * 0.5f, Hw = (FMath::Abs(Out.X) > 0.5f ? Ly : Lx) * 0.5f;
			const FVector FarWall = Ctr - Out * Hd;
			const float InYaw = Out.Rotation().Yaw;           // (facing the doorway's side)
			const FVector Tz = TowerPieceSize24(TEXT("Tower.Toilet"));
			for (const float Sg : { -0.5f, 0.5f }) TowerPiece24(TEXT("Tower.Toilet"), FarWall + Out * (12.f + Tz.X * 0.5f) + Ac * (Sg * Hw), InYaw);
			TowerPiece24(TEXT("Tower.Partition"), FarWall + Out * 75.f, InYaw);          // (a panel runs along its own Y: out from the far wall)
			// (the side wall away from the doorway's cell)
			const FVector DoorAtW = TowerCell24(Rm.DoorCell.X, Rm.DoorCell.Y, Z);
			const float Sgd = FVector::DotProduct(DoorAtW - Ctr, Ac) >= 0.f ? -1.f : 1.f;
			const FVector Side = Ctr + Ac * (Sgd * Hw);
			const FVector Ss = TowerPieceSize24(TEXT("Tower.Sink"));
			const float SideYaw = (-Ac * Sgd).Rotation().Yaw;
			const FVector SinkAt = Side - Ac * Sgd * (12.f + Ss.X * 0.5f) + Out * (Hd - 80.f);
			TowerPiece24(TEXT("Tower.Sink"), SinkAt, SideYaw);
			TowerPiece24(TEXT("Tower.TowelDispenser"), Side - Ac * Sgd * 8.f + Out * (Hd - 160.f), SideYaw, false);
			TowerPiece24(TEXT("Tower.Bin"), Side - Ac * Sgd * 30.f + Out * (Hd - 200.f), SideYaw);
			break;
		}
		// (toilets in stalls along the inner wall farthest from the door, sinks along the next one, a towel dispenser, a bin)
		TArray<int32> Ws = WallSides();
		const int32 Far = Ws.Num() ? Ws[0] : (DoorSide ^ 1);
		const bool bAlongY = Far < 2;
		const float Span = bAlongY ? Ly : Lx;
		const int32 Stalls = FMath::Clamp(FMath::FloorToInt((Span - 160.f) / 100.f), 1, 4);
		for (int32 S = 0; S < Stalls; ++S)
		{
			const float U = (S + 0.5f) / Stalls;
			const FVector In = -FVector(RDT24Dir4[Far].X, RDT24Dir4[Far].Y, 0.f);
			const FVector Wall = Far == 0 ? FVector(Lo.X, 0, Z) : Far == 1 ? FVector(Hi.X, 0, Z) : Far == 2 ? FVector(0, Lo.Y, Z) : FVector(0, Hi.Y, Z);
			const FVector Along = bAlongY ? FVector(Wall.X, FMath::Lerp(Lo.Y + 60.f, Hi.Y - 60.f, U), Z) : FVector(FMath::Lerp(Lo.X + 60.f, Hi.X - 60.f, U), Wall.Y, Z);
			const FVector P = Along + In * 45.f;
			if (NearDoor(P, 60.f)) continue;
			TowerPiece24(TEXT("Tower.Toilet"), P, In.Rotation().Yaw);
			// (the stall's sides: panels out from the wall between the toilets)
			const float Step = Span / Stalls;
			const FVector Sd = bAlongY ? FVector(0, Step * 0.5f, 0) : FVector(Step * 0.5f, 0, 0);
			for (const float Sg : { -1.f, 1.f }) TowerPiece24(TEXT("Tower.Partition"), Along + In * 55.f + Sd * Sg, (bAlongY ? 90.f : 0.f));
		}
		if (Ws.Num() > 1) { Against(TEXT("Tower.Sink"), Ws[1], 0.35f); Against(TEXT("Tower.Sink"), Ws[1], 0.7f); Against(TEXT("Tower.TowelDispenser"), Ws[1], 0.95f, false); }
		else
		{
			// (one inner wall: the sinks by the window's side)
			for (int32 Sd = 0; Sd < 4; ++Sd) if (IsFacade(Sd)) { Against(TEXT("Tower.Sink"), Sd, 0.5f); break; }
		}
		Against(TEXT("Tower.Bin"), Far, 0.02f);
		break;
	}
	case T24_Closet:
	{
		const TArray<int32> Ws = WallSides();
		for (int32 K = 0; K < Ws.Num(); ++K) Against(TEXT("Tower.StorageShelving"), Ws[K], 0.5f);
		const FVector P = Ctr;
		if (!NearDoor(P, 60.f)) TowerPiece24(R.FRand() < 0.5f ? FName(TEXT("Tower.CleaningCart")) : FName(TEXT("Tower.Generator")), P, R.FRandRange(0.f, 360.f));
		for (int32 Sd = 0; Sd < 4; ++Sd) if (IsFacade(Sd)) { Against(TEXT("Tower.Mop"), Sd, 0.15f, false); Against(TEXT("Tower.Archive"), Sd, 0.6f); break; }
		break;
	}
	case T24_Cafe:
	{
		// (the counter along an inner wall: kitchen units, a sink, the fridge; tables with chairs in rows by the windows)
		const TArray<int32> Ws = WallSides();
		if (Ws.Num())
		{
			Against(TEXT("Tower.Kitchen"), Ws[0], 0.25f); Against(TEXT("Tower.KitchenSink"), Ws[0], 0.45f); Against(TEXT("Tower.Kitchen"), Ws[0], 0.65f);
			Against(TEXT("Tower.Fridge"), Ws[0], 0.85f); Against(TEXT("Tower.WaterDispenser"), Ws[0], 0.05f);
		}
		const int32 Rows = FMath::Max(1, FMath::FloorToInt((bLong ? Lx : Ly) / 260.f));
		for (int32 Q = 0; Q < Rows; ++Q)
		{
			const float U = (Q + 0.5f) / Rows;
			const FVector P = bLong ? FVector(FMath::Lerp(Lo.X, Hi.X, U), Ctr.Y + (DoorOut.Y > 0 ? -60.f : 60.f), Z) : FVector(Ctr.X + (DoorOut.X > 0 ? -60.f : 60.f), FMath::Lerp(Lo.Y, Hi.Y, U), Z);
			if (NearDoor(P, 110.f)) continue;
			const float Yaw = bLong ? 90.f : 0.f;          // (the table's long way across the room)
			TowerPiece24(TEXT("Tower.LunchTable"), P, Yaw + 90.f);
			const FVector Ac = FRotator(0, Yaw + 90.f, 0).Vector();
			const FVector Al = FRotator(0, Yaw, 0).Vector();
			for (const float Sg : { -1.f, 1.f }) for (const float Uq : { -0.5f, 0.5f })
				TowerPiece24(TEXT("Tower.Chair"), P + Al * (Uq * 100.f) + Ac * Sg * 85.f, (Ac * -Sg).Rotation().Yaw);
		}
		break;
	}
	case T24_Data:
	{
		// (racks in two rows facing a cold aisle down the room's middle, a cooling unit at each end)
		const bool bAlongX = bLong;
		const float Len = bAlongX ? Lx : Ly;
		const int32 Racks = FMath::Max(1, FMath::FloorToInt((Len - 300.f) / 135.f));
		for (int32 Q = 0; Q < Racks; ++Q)
		{
			const float A = (bAlongX ? Lo.X : Lo.Y) + 150.f + (Q + 0.5f) * ((Len - 300.f) / Racks);
			for (const float Sg : { -1.f, 1.f })
			{
				const float Across = (bAlongX ? Ctr.Y : Ctr.X) + Sg * 120.f;
				const FVector P = bAlongX ? FVector(A, Across, Z) : FVector(Across, A, Z);
				if (NearDoor(P, 80.f)) continue;
				const FVector Face = bAlongX ? FVector(0, -Sg, 0) : FVector(-Sg, 0, 0);
				// (the list of 2026-12-05, PR 5: one of 966's machines by a hash, each recorded with its front and the aisle it faces; rd.RackFront24 1
				// turns them about should the lit face be found at the mesh's back (RDList24e.cpp))
				extern bool RDRacks24On(); extern bool RDRackFlip24();
				if (RDRacks24On())
				{
					// (the list of 2026-12-07, PR 7: under rd.Racks25 the room's hash stepped one slot a rack along one row and on along the other,
					// RDList25k.cpp: a room of eight racks or more shows every slot)
					extern bool RDRacks25On(); extern uint32 RDRackHash25(uint32 RowHash, int32 Along);
					const uint32 HRk = RDRacks25On()
						? RDRackHash25(HashCombine(GetTypeHash(TowerSeedNow24), GetTypeHash(Ri)), Q + (Sg > 0.f ? Racks : 0))
						: HashCombine(HashCombine(GetTypeHash(TowerSeedNow24), GetTypeHash(Ri)), HashCombine(GetTypeHash(Q), GetTypeHash(Sg > 0.f ? 1 : 0)));
					const FName Rk = TowerRackPiece24(HRk);
					if (TowerPiece24(Rk, P, Face.Rotation().Yaw + (RDRackFlip24() ? 180.f : 0.f)))
					{
						const FVector Ai = bAlongX ? FVector(A, Ctr.Y, Z) : FVector(Ctr.X, A, Z);
						TowerRacks24.Add(FString::Printf(TEXT("rack24|%d|%.0f|%.0f|%.0f|%.3f|%.3f|%s|%.0f|%.0f|%d"), Rm.Floor, P.X, P.Y, P.Z, Face.X, Face.Y, *Rk.ToString(), Ai.X, Ai.Y, RDRackFlip24() ? 1 : 0));
					}
				}
				else TowerPiece24(TEXT("Tower.ServerRack"), P, Face.Rotation().Yaw);
			}
		}
		for (const int32 Sd : WallSides()) Against(TEXT("Tower.Chiller"), Sd, 0.5f);
		break;
	}
	case T24_Reception:
	{
		// (the list of 2026-12-03 (the second), PR 6: the reception desk at the lift lobby's north end, 90 cm off its outer wall, facing the lifts;
		// its chair behind it, its screen; a planter at the south end)
		const FVector Sz = TowerPieceSize24(TEXT("Tower.Reception"));
		const FVector Dp(Hi.X - 90.f - Sz.X * 0.5f, Hi.Y - 20.f - Sz.Y * 0.5f, Z);
		extern bool RDTowerLift24On();
		if (RDTowerLift24On())
		{
			// (the list of 2026-12-05, PR 5: "in some of the towers, the player cannot leave the elevator": the desk at the north end as before
			// where it keeps off the lifts' landings and the row before their doors (TowerLiftKept24); else pushed north of them; else turned to
			// face south along the north wall; its chair behind it. The planter in the corner by the core, off the break room's doorway (it stood
			// on the cell that doorway opens onto))
			// (every place in the room on a 10 cm grid, facing the lifts (180) or along the room (-90, 90), the nearest to the old place that fits:
			// inside the room with its chair, desk and chair off the kept landings, the desk off the doorways' cells)
			// (PR 5's run: with the 2 m kept the desk fitted nowhere (every design's floors "none"): then the landing's cell alone kept (she steps out
			// of the car onto it and turns along the core to the corridor), then that without the chair; the pass recorded)
			bool bDesk = false;
			const float KeepWas = TowerKeepDepth24;
			// (the lane before the core's face, a cell wide, kept the room's whole length: out of either lift she walks along it to the corridor)
			const float Lane24 = (N / 2 + 2) * C - N * C * 0.5f + C;
			FBox2D DeskBox24(ForceInit);
			// (i24's run: the pack's reception desk is 204 x 311 cm, and the room off the lane is one cell (150 cm) deep: it fitted no place at its
			// size. It is tried at its size and at 0.85 (scaled whole, its height too: a counter squashed in plan alone looks wrong); where it fits
			// neither, the floors' own office desk (Tower.Desk) at its size, then at 0.85, takes its place; the piece and scale recorded)
			struct FDeskTry24 { const TCHAR* Piece; float Scale; };
			for (const FDeskTry24& Dt : { FDeskTry24{ TEXT("Tower.Reception"), 1.f }, FDeskTry24{ TEXT("Tower.Reception"), 0.85f }, FDeskTry24{ TEXT("Tower.Desk"), 1.f }, FDeskTry24{ TEXT("Tower.Desk"), 0.85f } })
			for (int32 Pass = 0; Pass < 3 && !bDesk; ++Pass)
			{
				const float Sc = Dt.Scale;
				const FName DeskN(Dt.Piece);
				const FVector SzD = TowerPieceSize24(DeskN) * Sc;
				TowerKeepDepth24 = Pass == 0 ? KeepWas : FMath::Min(KeepWas, C);
				const bool bChair = Pass < 2;
				const FVector Ss = SzD;
				FVector BestAt = FVector::ZeroVector; float BestYaw = 180.f, BestD = 1e30f;
				for (const float Yw : { 180.f, -90.f, 90.f })
				{
					const FVector Fw = FRotator(0.f, Yw, 0.f).Vector();
					const FVector Hx = FVector(FMath::Abs(Fw.X) * Ss.X + FMath::Abs(Fw.Y) * Ss.Y, FMath::Abs(Fw.Y) * Ss.X + FMath::Abs(Fw.X) * Ss.Y, 0.f) * 0.5f;
					for (float X = Lo.X + Hx.X + 5.f; X <= Hi.X - Hx.X - 5.f; X += 5.f)
						for (float Y = Lo.Y + Hx.Y + 5.f; Y <= Hi.Y - Hx.Y - 5.f; Y += 10.f)
						{
							const FVector At(X, Y, Z);
							const float Dd = FVector::Dist2D(At, Dp) + (Yw == 180.f ? 0.f : 60.f);
							if (Dd >= BestD) continue;
							if (X - Hx.X < Lane24) continue;
							const FVector Ch = At - Fw * (Ss.X * 0.5f + 45.f);
							if (bChair && (Ch.X < Lane24 + 25.f || Ch.X < Lo.X + 25.f || Ch.X > Hi.X - 25.f || Ch.Y < Lo.Y + 25.f || Ch.Y > Hi.Y - 25.f)) continue;
							if (TowerLiftKept24(DeskN, At, Yw, Sc) || (bChair && TowerLiftKept24(TEXT("Tower.OfficeChair"), Ch, Yw))) continue;
							bool bDoorT = false;
							for (const FVector& Ds : DoorSpots23) if (FMath::Abs(Ds.X - X) < Hx.X + C * 0.5f && FMath::Abs(Ds.Y - Y) < Hx.Y + C * 0.5f) bDoorT = true;
							if (bDoorT) continue;
							BestD = Dd; BestAt = At; BestYaw = Yw;
						}
				}
				if (BestD < 1e29f)
				{
					const FVector Fw = FRotator(0.f, BestYaw, 0.f).Vector();
					bDesk = TowerPiece24(DeskN, BestAt, BestYaw, true, Sc);
					if (bDesk)
					{
						{ const FVector Hb = FVector(FMath::Abs(Fw.X) * Ss.X + FMath::Abs(Fw.Y) * Ss.Y, FMath::Abs(Fw.Y) * Ss.X + FMath::Abs(Fw.X) * Ss.Y, 0.f) * 0.5f; DeskBox24 = FBox2D(FVector2D(BestAt.X - Hb.X, BestAt.Y - Hb.Y), FVector2D(BestAt.X + Hb.X, BestAt.Y + Hb.Y)); }
						if (bChair) TowerPiece24(TEXT("Tower.OfficeChair"), BestAt - Fw * (Ss.X * 0.5f + 45.f), BestYaw);
						TowerPiece24(TEXT("Tower.Monitor"), BestAt + Fw * 20.f + FVector(0.f, 0.f, SzD.Z), BestYaw + 180.f, false);
						TowerKeep24.Add(FString::Printf(TEXT("desk24|%d|%.0f|%.0f|%.0f|%.0f|%d|%.0f|%.0f|%.0f|%.2f|%s"), Rm.Floor, BestAt.X, BestAt.Y, BestYaw, FVector::Dist2D(BestAt, Dp), Pass, TowerKeepDepth24, SzD.X, SzD.Y, Sc, Dt.Piece));
					}
				}
			}
			TowerKeepDepth24 = KeepWas;
			if (!bDesk) TowerKeep24.Add(FString::Printf(TEXT("desk24|%d|none|%.0f|%.0f"), Rm.Floor, Sz.X, Sz.Y));
			// (the planter in the outer column's north corner, off the lane and the break room's doorway, clear of the desk by 80 cm; else none)
			const FVector Pl(Hi.X - 40.f, Hi.Y - 40.f, Z);
			if (!NearDoor(Pl, 30.f) && Pl.X - 40.f >= Lane24 && !(DeskBox24.bIsValid && DeskBox24.ExpandBy(80.f).IsInside(FVector2D(Pl.X, Pl.Y)))) TowerPiece24(TEXT("Tower.Planter"), Pl, 0.f);
			break;
		}
		TowerPiece24(TEXT("Tower.Reception"), Dp, 180.f);
		TowerPiece24(TEXT("Tower.OfficeChair"), FVector(Hi.X - 45.f, Dp.Y, Z), 180.f);
		TowerPiece24(TEXT("Tower.Monitor"), Dp + FVector(-20.f, 0.f, Sz.Z), 0.f, false);
		TowerPiece24(TEXT("Tower.Planter"), FVector(Hi.X - 40.f, Lo.Y + 40.f, Z), 180.f);
		break;
	}
	case T24_Break:
	{
		// (PR 6: the break room: the kitchen's units, its sink and the fridge along an inner wall, a table with four chairs)
		const TArray<int32> Ws = WallSides();
		if (Ws.Num())
		{
			Against(TEXT("Tower.Kitchen"), Ws[0], 0.5f); Against(TEXT("Tower.KitchenSink"), Ws[0], 0.7f); Against(TEXT("Tower.Fridge"), Ws[0], 0.92f);
			Against(TEXT("Tower.WaterDispenser"), Ws.Last(), 0.9f);
		}
		const FVector P = Ctr + FVector(DoorOut.X, DoorOut.Y, 0.f) * -40.f;
		if (!NearDoor(P, 110.f))
		{
			const float Yaw = bLong ? 90.f : 0.f;
			TowerPiece24(TEXT("Tower.LunchTable"), P, Yaw + 90.f);
			const FVector Ac = FRotator(0, Yaw + 90.f, 0).Vector(), Al = FRotator(0, Yaw, 0).Vector();
			for (const float Sg : { -1.f, 1.f }) for (const float Uq : { -0.5f, 0.5f })
				TowerPiece24(TEXT("Tower.Chair"), P + Al * (Uq * 100.f) + Ac * Sg * 85.f, (Ac * -Sg).Rotation().Yaw);
		}
		break;
	}
	default: break;
	}
	Rm.Props = TowerProps24 - Before;
}

// ================================================================================================ play
void ARDDungeonGenerator::BeginTower24()
{
	// (the castle's saved sets go: the level is the tower alone)
	for (auto& KV : Sections) if (KV.Value) KV.Value->Destroy();
	Sections.Reset();
	MapData.Reset();
	// (the castle's height fog lay over the city's picture as a white haze (the picture's sphere 80 m out): no fog indoors)
	for (TObjectIterator<UExponentialHeightFogComponent> It; It; ++It) if (It->GetWorld() == GetWorld()) It->SetVisibility(false);
	// (nor bloom: the picture's sky, as bright as a real one, bloomed over the whole window as a white haze)
	if (!TowerPost24)
	{
		TowerPost24 = NewObject<UPostProcessComponent>(this);
		TowerPost24->bUnbound = true; TowerPost24->Priority = 1000.f;
		TowerPost24->Settings.bOverride_BloomIntensity = true; TowerPost24->Settings.BloomIntensity = 0.f;
		TowerPost24->Settings.bOverride_LensFlareIntensity = true; TowerPost24->Settings.LensFlareIntensity = 0.f;
		TowerPost24->RegisterComponent();
	}
	BuildTower24();
}

void ARDDungeonGenerator::UpdateTowerGates24(FTowerLift24& L)
{
	for (int32 K = 0; K < L.Gates.Num(); ++K)
		if (UPrimitiveComponent* G = L.Gates[K].Get())
			G->SetCollisionEnabled(!L.bMoving && L.At == K && L.Target == L.At && !L.bIdleShut22 ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);          // (shut from the moment another floor is chosen: PR #173's review)
}

void ARDDungeonGenerator::TickTower24(float Dt)
{
	APawn* Pw = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Pw) return;
	if (!bTowerPlaced24)
	{
		// (put inside the lobby's doors, facing in, once she stands in the level)
		bTowerPlaced24 = true;
		Pw->SetActorLocationAndRotation(TowerStart24, FRotator(0.f, 90.f, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
		if (AController* Pc = Pw->GetController()) Pc->SetControlRotation(FRotator(-10.f, 90.f, 0.f));
		if (ACharacter* Ch = Cast<ACharacter>(Pw)) Ch->GetCharacterMovement()->StopMovementImmediately();
		if (PlayerCombat) PlayerCombat->ShowMessage(FString::Printf(TEXT("%s: %d floors"), *TowerNameNow24, TowerFloorsNow24));
		WriteTestMark(TEXT("tower"), TowerNameNow24);          // (-RDMarkFile: the packaged game's run got here, the tower built round her)
	}
	const FVector Her = Pw->GetActorLocation();
	// ---- the lifts
	const float Shut22 = LiftShut22();
	for (FTowerLift24& L : TowerLifts24)
	{
		// (the list of 2026-12-01: a floor's doors open while the car stands there)
		// (the list of 2026-12-03, item 18: "both regular and express lifts should be able to have both of their doors closed at the same time ... close
		// their doors once sufficient time has passed": a car shuts its doors once it has stood open Shut22 seconds with nobody in its doorway)
		for (int32 K = 0; K < L.DoorAlpha.Num(); ++K)
		{
			const float Wd = (!L.bMoving && L.At == K && L.Target == L.At && !L.bIdleShut22 && FMath::Abs(L.Z - L.Floors[K]) < 1.f) ? 1.f : 0.f;          // (sent elsewhere: shut first)
			if (L.DoorAlpha[K] == Wd) continue;
			L.DoorAlpha[K] = FMath::FInterpConstantTo(L.DoorAlpha[K], Wd, Dt, 1.6f);
			PlaceTowerDoors24(L, K);
		}
		// (PR 5's review: the car's leaves eased with the landing's (every tower floor has landing doors; a floor without would ease its own,
		// as the homes' roof), never snapped shut as it leaves)
		{
			const bool bWc = !L.bMoving && L.Target == L.At && !L.bIdleShut22 && L.Floors.IsValidIndex(L.At) && FMath::Abs(L.Z - L.Floors[L.At]) < 1.f;
			if (L.DoorAlpha.IsValidIndex(L.At)) L.Car22.OpenAlpha = L.DoorAlpha[L.At];
			else if (L.Car22.Parts.Num() == 0) L.Car22.OpenAlpha = bWc ? 1.f : 0.f;
			else L.Car22.OpenAlpha = FMath::FInterpConstantTo(L.Car22.OpenAlpha, bWc ? 1.f : 0.f, Dt, 1.6f);
		}
		{
			const bool bOpenNow = !L.bMoving && L.Target == L.At && !L.bIdleShut22 && L.Car22.OpenAlpha >= 0.99f;
			if (!bOpenNow || Shut22 <= 0.f) L.OpenFor22 = 0.f;          // (never shut by itself: nothing counted, so a time set later starts from 0)
			else
			{
				L.OpenFor22 += Dt;
				// (her in its doorway keeps it open, and inside the car (PR 5's review: she was shut in at her own floor): within the shaft's
				// walls (135 cm about its middle) at the car's height)
				const FVector Door = L.Door + FVector(60.f, 0.f, L.Floors.IsValidIndex(L.At) ? L.Floors[L.At] : L.Z);
				const FVector D = Her - L.Shaft;
				const bool bInside = FMath::Abs(D.X) < TowerCellSize24 - 12.f && FMath::Abs(D.Y) < TowerCellSize24 - 12.f && FMath::Abs(Her.Z - L.Z - 92.f) < 120.f;
				if ((FVector::Dist2D(Her, Door) < 140.f && FMath::Abs(Her.Z - Door.Z - 92.f) < 120.f) || bInside) L.OpenFor22 = 0.f;
				if (Shut22 > 0.f && L.OpenFor22 > Shut22) { L.bIdleShut22 = true; L.OpenFor22 = 0.f; UpdateTowerGates24(L); }
			}
		}
		// (the car placed after the platform has moved, in the same tick (the homes' lifts the same))
		ON_SCOPE_EXIT
		{
			RDPlaceLiftCar22(L.Car22, L.Z, L.bMoving ? 0.f : L.Car22.OpenAlpha, (L.bMoving || L.Target != L.At) ? L.Target : -1);
		};
		if (!L.Floors.IsValidIndex(L.Target)) continue;
		const float Want = L.Floors[L.Target];
		if (FMath::Abs(L.Z - Want) < 0.5f) { if (L.bMoving) { L.bMoving = false; L.At = L.Target; L.Z = Want; L.bIdleShut22 = false; L.OpenFor22 = 0.f; UpdateTowerGates24(L); } continue; }
		if (!L.bMoving)
		{
			bool bShut = L.Car22.OpenAlpha <= 0.01f;
			for (const float A : L.DoorAlpha) bShut = bShut && A <= 0.01f;
			if (!bShut) continue;          // (the car leaves once every door is shut)
			L.bMoving = true; UpdateTowerGates24(L);
		}
		L.Z = FMath::FInterpConstantTo(L.Z, Want, Dt, TowerLiftSpeed24);
		if (UStaticMeshComponent* P = L.Platform.Get()) P->SetWorldLocation(FVector(L.Shaft.X, L.Shaft.Y, L.Z - 10.f));
	}
	// ---- the floor she is on: its lights, the city's picture for its height
	const int32 Floor = FMath::Clamp(FMath::FloorToInt((Her.Z - 40.f) / TowerStoreyH24 + 0.05f), 0, TowerFloorsNow24 - 1);
	TowerFloorNow24 = Floor;
	if (Floor != TowerLightFloor24)
	{
		TowerLightFloor24 = Floor;
		int32 Li = 0;
		const float Zc = Floor * TowerStoreyH24 + TowerStoreyH24 - 70.f;
		auto Put = [&](const FVector& P) { if (TowerLights24.IsValidIndex(Li)) { TowerLights24[Li]->SetWorldLocation(FVector(P.X, P.Y, Zc)); TowerLights24[Li]->SetVisibility(true); ++Li; } };
		// (the corridor's first (PR #131's review: the rooms used up the budget and the corridor went dark))
		const int32 Nc = TowerCells24, Cb0 = Nc / 2 - 4, Cb1 = Nc / 2 + 3;
		if (Floor > 0) { Put(TowerCell24(Nc * 0.5f - 0.5f, Cb0 + 0.5f, 0)); Put(TowerCell24(Nc * 0.5f - 0.5f, Cb1 - 0.5f, 0)); Put(TowerCell24(Cb0 + 0.5f, Nc * 0.5f - 0.5f, 0)); Put(TowerCell24(Cb1 - 0.5f, Nc * 0.5f - 0.5f, 0)); }
		const FVector CoreLo = TowerCell24(Nc / 2 - 2.5f, Nc / 2 - 2.5f, 0.f), CoreHi = TowerCell24(Nc / 2 + 1.5f, Nc / 2 + 1.5f, 0.f);
		for (const FRoom24& Rm : TowerRooms24)
		{
			if (Rm.Floor != Floor) continue;
			const FVector A = TowerCell24(Rm.Min.X, Rm.Min.Y, 0.f), B = TowerCell24(Rm.Max.X, Rm.Max.Y, 0.f);
			// (a big room (the lobby, a band) a light every 6 m along it)
			const int32 Nx = FMath::Max(1, FMath::RoundToInt((B.X - A.X) / 600.f)), Ny = FMath::Max(1, FMath::RoundToInt((B.Y - A.Y) / 600.f));
			for (int32 I = 0; I < Nx; ++I) for (int32 J = 0; J < Ny; ++J)
			{
				const FVector Lp(FMath::Lerp(A.X, B.X, Nx == 1 ? 0.5f : (float)I / (Nx - 1)), FMath::Lerp(A.Y, B.Y, Ny == 1 ? 0.5f : (float)J / (Ny - 1)), 0.f);
				if (Lp.X > CoreLo.X - 60.f && Lp.X < CoreHi.X + 60.f && Lp.Y > CoreLo.Y - 60.f && Lp.Y < CoreHi.Y + 60.f) continue;          // (none inside the core's walls)
				Put(Lp);
			}
		}
		for (; Li < TowerLights24.Num(); ++Li) TowerLights24[Li]->SetVisibility(false);
	}
	// ---- the city's picture: the capture nearest this floor; the sphere kept round her floor
	if (TowerViewMID24)
	{
		const URDGameInstance* GI = URDGameInstance::Of(this);
		int32 Best = -1, BestD = 1 << 30;
		if (GI) for (int32 K = 0; K < GI->TowerViews24.Num(); ++K) if (GI->TowerViews24[K] && GI->TowerViewFloors24.IsValidIndex(K) && FMath::Abs(GI->TowerViewFloors24[K] - Floor) < BestD) { BestD = FMath::Abs(GI->TowerViewFloors24[K] - Floor); Best = K; }
		if (Best != TowerViewIndex24)
		{
			TowerViewIndex24 = Best;
			if (Best >= 0) TowerViewMID24->SetTextureParameterValue(TEXT("View"), GI->TowerViews24[Best]);
			TowerViewMID24->SetScalarParameterValue(TEXT("Scale"), Best >= 0 ? TowerViewScale24 : TowerViewNoneScale24);
			// (the level's lobby doors face -Y; the tower's in Heaven face its own way: the picture turned so the street is before the doors)
			TowerViewMID24->SetScalarParameterValue(TEXT("Turn"), FMath::DegreesToRadians((GI ? GI->TowerYaw24 : -90.f) + 90.f));
		}
		if (UStaticMeshComponent* Sp = TowerSphereC24.Get()) Sp->SetWorldLocation(FVector(0.f, 0.f, Floor * TowerStoreyH24 + 160.f));
	}
	TickTower25(Dt);          // (the list of 2026-12-07, PR 8: the doors and the people of her floor; RDList25f.cpp)
}

FString ARDDungeonGenerator::TowerLiftNear24(const FVector& From, int32& OutLift, int32& OutFloor, bool& bOnIt) const
{
	OutLift = -1; OutFloor = -1; bOnIt = false;
	const float C = TowerCellSize24;
	for (int32 I = 0; I < TowerLifts24.Num(); ++I)
	{
		const FTowerLift24& L = TowerLifts24[I];
		const FVector D = From - L.Shaft;
		if (FMath::Abs(D.X) < C - 50.f && FMath::Abs(D.Y) < C - 50.f && FMath::Abs(From.Z - L.Z - 92.f) < 80.f) { bOnIt = true; OutLift = I; OutFloor = L.At; return FString(); }
	}
	// (before a door: the nearest door's lift (PR #131's review: the doors are 1.5 m apart, and the first within reach took the express's F))
	float Best = 170.f;
	for (int32 I = 0; I < TowerLifts24.Num(); ++I)
	{
		const FTowerLift24& L = TowerLifts24[I];
		const float Dd = FVector::Dist2D(From, L.Door + FVector(90.f, 0.f, 0.f));
		if (Dd >= Best) continue;
		for (int32 K = 0; K < L.Floors.Num(); ++K) if (FMath::Abs(From.Z - L.Floors[K] - 92.f) < 80.f) { OutLift = I; OutFloor = K; Best = Dd; }
	}
	return FString();
}

FString ARDDungeonGenerator::TowerFloorName24(const FTowerLift24& L, int32 K) const
{
	const int32 Storey = FMath::RoundToInt(L.Floors[K] / TowerStoreyH24);
	return Storey == 0 ? FString(TEXT("the lobby")) : FString::Printf(TEXT("floor %d"), Storey);
}

int32 ARDDungeonGenerator::TowerLiftNext24(const FTowerLift24& L) const
{
	return L.At + 1 < L.Floors.Num() ? L.At + 1 : 0;
}

FString ARDDungeonGenerator::TowerDescribeHere24(const FVector& From) const
{
	int32 Li, F; bool bOn;
	TowerLiftNear24(From, Li, F, bOn);
	if (Li >= 0)
	{
		const FTowerLift24& L = TowerLifts24[Li];
		if (L.bMoving) return TEXT("the lift is moving");
		if (bOn) return TEXT("choose a floor");          // (the list of 2026-12-01: up or down, by its panel)
		if (L.At == F && L.bIdleShut22) return FString::Printf(TEXT("open the %s's doors"), L.bExpress ? TEXT("express lift") : TEXT("lift"));
		return L.At == F ? FString(TEXT("the lift is here: step on")) : FString::Printf(TEXT("call the %s"), L.bExpress ? TEXT("express lift") : TEXT("lift"));
	}
	if (FVector::Dist2D(From, TowerExit24) < 260.f && From.Z < TowerStoreyH24 * 0.5f + 100.f) return FString::Printf(TEXT("leave %s for the street"), *TowerNameNow24);
	return FString();
}

FString ARDDungeonGenerator::TowerUseHere24(const FVector& From)
{
	int32 Li, F; bool bOn;
	TowerLiftNear24(From, Li, F, bOn);
	if (Li >= 0)
	{
		FTowerLift24& L = TowerLifts24[Li];
		if (L.bMoving) return TEXT("lift moving");
		if (bOn) { LiftPanel21 = Li; bLiftPanelTower21 = true; return OpenTownPanel(TEXT("lift")) ? FString(TEXT("lift panel")) : FString(); }
		if (L.At == F) { L.Target = L.At; L.bIdleShut22 = false; L.OpenFor22 = 0.f; UpdateTowerGates24(L); return TEXT("lift here"); }          // (called back while its doors close, or shut by themselves)
		L.Target = F; UpdateTowerGates24(L);
		UE_LOG(LogRDTower24, Log, TEXT("RDTOWER24 lift %d called to %d (from %d)"), Li, F, L.At);
		return TEXT("lift called");
	}
	if (FVector::Dist2D(From, TowerExit24) < 260.f && From.Z < TowerStoreyH24 * 0.5f + 100.f)
	{
		UE_LOG(LogRDTower24, Log, TEXT("RDTOWER24 out of %s"), *TowerNameNow24);
		return ReturnToTown() ? FString(TEXT("street")) : FString();
	}
	return FString();
}

void ARDDungeonGenerator::SetTowerHidden24(bool bHide)
{
	for (TPair<FString, TObjectPtr<UInstancedStaticMeshComponent>>& Kv : TowerIsms24) if (Kv.Value) Kv.Value->SetVisibility(!bHide);
	for (FTowerLift24& L : TowerLifts24)
	{
		if (UStaticMeshComponent* P = L.Platform.Get()) P->SetVisibility(!bHide);
		// (PR 5's review: the cars and their lights, and the landings' leaves, out of the city's pictures too)
		RDShowLiftCar22(L.Car22, !bHide);
		for (const TWeakObjectPtr<UStaticMeshComponent>& D : L.Doors) if (UStaticMeshComponent* Dp = D.Get()) Dp->SetVisibility(!bHide);
	}
}

bool ARDDungeonGenerator::CaptureView24(FVector At, FRotator Rot, float Fov, int32 Width, int32 Height, const FString& Dir, const FString& File)
{
	USceneCaptureComponent2D* Cap = NewObject<USceneCaptureComponent2D>(this);
	UTextureRenderTarget2D* Rt = UKismetRenderingLibrary::CreateRenderTarget2D(this, FMath::Clamp(Width, 64, 4096), FMath::Clamp(Height, 64, 4096), RTF_RGBA8_SRGB);
	if (!Cap || !Rt) return false;
	Cap->bCaptureEveryFrame = false; Cap->bCaptureOnMovement = false; Cap->FOVAngle = Fov;
	Cap->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
	Cap->TextureTarget = Rt;
	Cap->RegisterComponent();
	Cap->SetWorldLocationAndRotation(At, Rot);
	if (APawn* Pw = UGameplayStatics::GetPlayerPawn(this, 0)) Cap->HiddenActors.Add(Pw);
	Cap->CaptureScene(); Cap->CaptureScene();
	UKismetRenderingLibrary::ExportRenderTarget(this, Rt, Dir, File);
	Cap->DestroyComponent();
	return true;
}

TArray<FString> ARDDungeonGenerator::GetTowerViewStats24() const
{
	// (for the tests: each picture's six faces read back, "face|<picture>|<face>|<mean luminance>|<spread>|<pixels>" (a blank or black
	// cube reads a spread of 0))
	TArray<FString> Out;
	const URDGameInstance* GI = URDGameInstance::Of(this);
	if (!GI) return Out;
	Out.Add(FString::Printf(TEXT("capture|%.0f"), GI->TowerCaptureMs24));
	for (int32 K = 0; K < GI->TowerViews24.Num(); ++K)
	{
		UTextureRenderTargetCube* Rt = GI->TowerViews24[K];
		FTextureRenderTargetCubeResource* Rs = Rt ? (FTextureRenderTargetCubeResource*)Rt->GameThread_GetRenderTargetResource() : nullptr;
		if (!Rs) { Out.Add(FString::Printf(TEXT("face|%d|-1|0|0|0"), K)); continue; }
		for (int32 F = 0; F < 6; ++F)
		{
			TArray<FFloat16Color> Px;
			Rs->ReadFloat16Pixels(Px, FReadSurfaceDataFlags(RCM_UNorm, (ECubeFace)F));
			double Sum = 0.0, Sum2 = 0.0; const int32 Nn = Px.Num();
			for (int32 I = 0; I < Nn; I += 7) { const double Y = 0.2126 * Px[I].R.GetFloat() + 0.7152 * Px[I].G.GetFloat() + 0.0722 * Px[I].B.GetFloat(); Sum += Y; Sum2 += Y * Y; }
			const double M = Nn ? Sum / ((Nn + 6) / 7) : 0.0, Var = Nn ? FMath::Max(0.0, Sum2 / ((Nn + 6) / 7) - M * M) : 0.0;
			Out.Add(FString::Printf(TEXT("face|%d|%d|%.4f|%.4f|%d"), K, F, M, FMath::Sqrt(Var), Nn));
		}
	}
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetTower24() const
{
	// (for the tests: "tower|<name>|<seed>|<floors>|<cells>|<cell cm>|<storey cm>", "room|<i>|<floor>|<kind>|<x0>|<y0>|<x1>|<y1>|<door
	// x>|<door y>|<door way>|<props>", "stair|<floor>|<foot x>|<foot y>|<z>|<top x>|<top y>|<top z>", "lift|<i>|<express>|<x>|<y>|<floors>|
	// <at>|<target>|<z>|<moving>|<gates shut>", "liftfloor|<i>|<k>|<z>", "exit|<x>|<y>|<z>", "here|<floor>|<view>|<view floor>",
	// "count|<boxes>|<props>|<components>|<missing>")
	TArray<FString> Out = TowerLines24;
	for (int32 I = 0; I < TowerLifts24.Num(); ++I)
	{
		const FTowerLift24& L = TowerLifts24[I];
		int32 Shut = 0;
		for (const TWeakObjectPtr<UPrimitiveComponent>& G : L.Gates) if (const UPrimitiveComponent* Gp = G.Get(); Gp && Gp->GetCollisionEnabled() != ECollisionEnabled::NoCollision) ++Shut;
		Out.Add(FString::Printf(TEXT("lift|%d|%d|%.0f|%.0f|%d|%d|%d|%.1f|%d|%d|%.0f|%.0f"), I, L.bExpress ? 1 : 0, L.Shaft.X, L.Shaft.Y, L.Floors.Num(), L.At, L.Target, L.Z, L.bMoving ? 1 : 0, Shut, L.Door.X, L.Door.Y));
		for (int32 K = 0; K < L.Floors.Num(); ++K) Out.Add(FString::Printf(TEXT("liftfloor|%d|%d|%.0f"), I, K, L.Floors[K]));
	}
	Out.Add(FString::Printf(TEXT("exit|%.0f|%.0f|%.0f"), TowerExit24.X, TowerExit24.Y, TowerExit24.Z));
	const URDGameInstance* GI = URDGameInstance::Of(this);
	if (GI) for (int32 K = 0; K < GI->TowerViewAt24.Num(); ++K) Out.Add(FString::Printf(TEXT("view|%d|%d|%.0f|%.0f|%.0f|%.1f"), K, GI->TowerViewFloors24.IsValidIndex(K) ? GI->TowerViewFloors24[K] : -1, GI->TowerViewAt24[K].X, GI->TowerViewAt24[K].Y, GI->TowerViewAt24[K].Z, GI->TowerYaw24));
	Out.Add(FString::Printf(TEXT("here|%d|%d|%d|%.1f"), TowerFloorNow24, TowerViewIndex24, GI && GI->TowerViewFloors24.IsValidIndex(TowerViewIndex24) ? GI->TowerViewFloors24[TowerViewIndex24] : -1, GI ? GI->TowerViewHour24 : -1.f));
	Out.Add(FString::Printf(TEXT("count|%d|%d|%d|%d"), TowerBoxes24, TowerProps24, TowerIsms24.Num(), TowerMissing24.Num()));
	return Out;
}

// ================================================================================================ the list of 2026-12-01: doors and the panel
void ARDDungeonGenerator::PlaceTowerDoors24(FTowerLift24& L, int32 K)
{
	const float C = TowerCellSize24, A = L.DoorAlpha.IsValidIndex(K) ? L.DoorAlpha[K] : 0.f;
	const float Half = C * 0.5f - 12.f, Wv = Half * (1.f - 0.92f * A);
	for (int32 Sd = 0; Sd < 2; ++Sd)
	{
		UStaticMeshComponent* Leaf = L.Doors.IsValidIndex(K * 2 + Sd) ? L.Doors[K * 2 + Sd].Get() : nullptr;
		if (!Leaf || !L.Floors.IsValidIndex(K)) continue;
		// (along Y from the frame's edge inward: the cube is 100 cm about its middle)
		const float Y = Sd == 0 ? L.Door.Y - Half + Wv * 0.5f : L.Door.Y + Half - Wv * 0.5f;
		Leaf->SetWorldTransform(FTransform(FQuat::Identity, FVector(L.Door.X + 30.f, Y, L.Floors[K] + TowerDoorH24 * 0.5f), FVector(0.06f, FMath::Max(Wv, 1.f) / 100.f, TowerDoorH24 / 100.f)));
	}
}

bool ARDDungeonGenerator::LiftPanelTower24(int32 I, TArray<FString>& Names, int32& At, bool& bExpress) const
{
	if (!TowerLifts24.IsValidIndex(I)) return false;
	const FTowerLift24& L = TowerLifts24[I];
	Names.Reset();
	for (int32 K = 0; K < L.Floors.Num(); ++K) Names.Add(TowerFloorName24(L, K));
	At = L.At; bExpress = L.bExpress;
	return true;
}

bool ARDDungeonGenerator::LiftGoTower24(int32 I, int32 K)
{
	if (!TowerLifts24.IsValidIndex(I)) return false;
	FTowerLift24& L = TowerLifts24[I];
	if (L.bMoving || !L.Floors.IsValidIndex(K)) return false;
	// (the list of 2026-12-03: its own floor chosen inside a car that shut itself opens its doors)
	if (K == L.At) { if (!L.bIdleShut22) return false; L.bIdleShut22 = false; L.OpenFor22 = 0.f; UpdateTowerGates24(L); return true; }
	L.Target = K; UpdateTowerGates24(L);
	UE_LOG(LogRDTower24, Log, TEXT("RDTOWER24 lift %d: %s from %d to %d"), I, K > L.At ? TEXT("up") : TEXT("down"), L.At, K);
	return true;
}

TArray<FString> ARDDungeonGenerator::GetTowerLifts21() const
{
	TArray<FString> Out;
	for (int32 I = 0; I < TowerLifts24.Num(); ++I)
	{
		const FTowerLift24& L = TowerLifts24[I];
		Out.Add(FString::Printf(TEXT("towerlift|%d|%d|%d|%d|%d|%d|%.0f|%.0f|%.0f"), I, L.bExpress ? 1 : 0, L.Floors.Num(), L.At, L.Target, L.bMoving ? 1 : 0, L.Door.X, L.Door.Y, L.Z));
		for (int32 K = 0; K < L.DoorAlpha.Num(); ++K)
		{
			const UStaticMeshComponent* A = L.Doors.IsValidIndex(K * 2) ? L.Doors[K * 2].Get() : nullptr;
			const UStaticMeshComponent* B = L.Doors.IsValidIndex(K * 2 + 1) ? L.Doors[K * 2 + 1].Get() : nullptr;
			const float Gap = A && B ? (B->Bounds.Origin.Y - B->Bounds.BoxExtent.Y) - (A->Bounds.Origin.Y + A->Bounds.BoxExtent.Y) : -1.f;
			Out.Add(FString::Printf(TEXT("towerdoor|%d|%d|%.2f|%.0f"), I, K, L.DoorAlpha[K], Gap));
		}
	}
	return Out;
}

// ------------------------------------------------------------------------------------------------ the list of 2026-12-03: the cars (items 12, 18)
TArray<FString> ARDDungeonGenerator::GetLiftCars22() const
{
	TArray<FString> Out;
	if (bTower24)
		for (int32 I = 0; I < TowerLifts24.Num(); ++I)
		{
			const FTowerLift24& L = TowerLifts24[I];
			const UPrimitiveComponent* Ga = L.Gates.IsValidIndex(L.At) ? L.Gates[L.At].Get() : nullptr;
			Out.Add(FString::Printf(TEXT("lift|%d|%d|%d|%d|%d|%d|%.1f|%.2f|%d|%d"), I, L.bExpress ? 1 : 0, L.At, L.Target, L.bMoving ? 1 : 0, L.bIdleShut22 ? 1 : 0, L.OpenFor22,
				L.DoorAlpha.IsValidIndex(L.At) ? L.DoorAlpha[L.At] : L.Car22.OpenAlpha, Ga ? (Ga->GetCollisionEnabled() != ECollisionEnabled::NoCollision ? 1 : 0) : -1, L.DoorAlpha.IsValidIndex(L.At) ? 1 : 0));
			Out.Add(RDLiftCarLine22(L.Car22));
		}
	else if (const ARDSection* S = GetSection(FIntPoint::ZeroValue)) Out = S->GetLiftCars22();
	return Out;
}

static TAutoConsoleVariable<int32> CVarRDTowerInset22(TEXT("rd.TowerInset22"), 1,
	TEXT("The list of 2026-12-03 (item 19): 1 = the tower level's boxes each grown a few hundredths of a millimetre, by a step none of the boxes it touches has: no two faces on one plane, no seam between boxes that meet (a tower built after it changes); 0 = as laid"));
bool RDTowerInset22() { return CVarRDTowerInset22.GetValueOnGameThread() != 0; }

TArray<FString> ARDDungeonGenerator::GetTowerCoplanar22(bool bAsLaid) const
{
	// (bAsLaid: the boxes as laid, what rd.TowerInset22 0 draws: the probe shown to find the pairs the inset takes away (PR 5's review);
	// seams: two boxes that met as laid (touching or overlapping) and do not as drawn)
	const TArray<FBox>& Bx = bAsLaid ? TowerLobbyRaw22 : TowerLobbyBoxes22;
	TArray<FString> Out, Pairs;
	int32 N = 0, Other = 0, Seams = 0;
	const int32 Nb = FMath::Min(Bx.Num(), TowerLobbyRaw22.Num());
	for (int32 A = 0; A < Nb; ++A)
		for (int32 B = A + 1; B < Nb; ++B)
		{
			const FBox& Ba = Bx[A]; const FBox& Bb = Bx[B];
			if (!bAsLaid && TowerLobbyRaw22[A].Intersect(TowerLobbyRaw22[B]) && !Ba.Intersect(Bb)) ++Seams;
			if (!Ba.Intersect(Bb.ExpandBy(0.01))) continue;
			for (int32 Ax = 0; Ax < 3; ++Ax)
			{
				const int32 U = (Ax + 1) % 3, V = (Ax + 2) % 3;
				const double Ou = FMath::Min(Ba.Max[U], Bb.Max[U]) - FMath::Max(Ba.Min[U], Bb.Min[U]), Ov = FMath::Min(Ba.Max[V], Bb.Max[V]) - FMath::Max(Ba.Min[V], Bb.Min[V]);
				if (Ou <= 0.1 || Ov <= 0.1) continue;
				for (int32 Sd = 0; Sd < 2; ++Sd)
				{
					const double Pa = Sd ? Ba.Max[Ax] : Ba.Min[Ax], Pb = Sd ? Bb.Max[Ax] : Bb.Min[Ax];
					if (FMath::Abs(Pa - Pb) > 0.001) continue;
					++N; if (TowerLobbyMats22[A] != TowerLobbyMats22[B]) ++Other;
					if (Pairs.Num() < 40)
					{
						const FVector C = (Ba.GetCenter() + Bb.GetCenter()) * 0.5f;
						Pairs.Add(FString::Printf(TEXT("pair|%d|%d|%d|%d|%.0f|%.0f|%.0f|%.0f"), A, B, Ax, Sd, C.X, C.Y, C.Z, Ou * Ov));
					}
				}
			}
		}
	Out.Add(FString::Printf(TEXT("coplanar|%d|%d|%d|%d|%d"), N, Other, Nb, Seams, bAsLaid ? 1 : 0));
	Out.Append(Pairs);
	return Out;
}

