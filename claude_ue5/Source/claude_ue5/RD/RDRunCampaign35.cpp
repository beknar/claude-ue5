// The user's list of 2026-12-31 (docs/improvements35.txt, its plan docs/improvements35_plan.md), PR 7: "start work on simulating runs from brokenspire dungeon,
// getting the key to the next dungeon, running through the wilderness to gather crafting materials, doing the cave and bunker dungeons to find materials, then
// running to vell morrath and doing its dungeon from tier 6-10". RDRunSim.cpp's run through several levels of one game, one file for the whole of it:
//   {"hero", "seed", "mode": "campaign", "legs": "castle+wild+cave+bunker+walk+morrath" (some of them, in the order wished, "castle" only first),
//    "castle_hours": 30, "wild_minutes": 90, "cave_minutes": 60, "bunker_minutes": 60, "walk_minutes": 45, "tier_minutes": 240 and "deaths": 40 (in a tier
//    of a dungeon; out of doors: in the leg), "land": 5 and "biome" (the wild leg's), "cave_tier": 5, "bunker_tier": 5 (the game's tiers looked for),
//    "towns": true, "steal", "from": "<a leg's file>" (or -RDRunFrom=<file>), "open_tiers" and "kit" (given in the castle at the start: with the castle no
//    leg she leaves it at once with them), "dt", "difficulty", "keep_items", "wall_minutes", "commit"}
//   - begun on the castle's map. A subsystem is a world's, so what the run knows is kept in Camp35() while one level closes and the next opens; the file
//     is written on, its "t" counts on.
//   - castle: RDRunSim.cpp's pilot as it is, until the final boss is slain (and ninety seconds more, for what he leaves), the time or the deaths are out.
//     wild: RDRunWild.cpp's in the land asked for. cave, bunker: the nearest whose land's tier is nearest the one asked for; she is put down near it by
//     the map, walks to the mouth or fights the door's guards, and goes in by the game's own functions; where she does not get there she is let in all the
//     same and "how" says "not walked". walk: along the road from Brokenspire toward Vel Morrath, a point of it every 150 m, what lies within 200 m taken
//     on the way; the rest by the map's travel, both lengths said. morrath: the city's stations first, then down with her key; a key she has not won is
//     given, and "given" says so.
//   - a dungeon out of doors ends when its last tier's boss is dead and that tier's share is done (or after_minutes, 20, after either), or by its limits. Every
//     dungeon is left by ReturnToTown, as F at the way back leaves it.
//   - the lines are the runs' own; each has "leg" and "gtier" (the GAME's tier: Vel Morrath's first is 6) besides. Three of this file's own: "leg" ("what":
//     "start" | "end", with the outcome and what she has by then), "way" (how she went down), "world" (another map from here on: the status page clears its
//     own). "end" has "legs", a line of it a leg.
//   - at a leg's end her game is written beside the output as leg_<name>.sav: what a save of the game holds, and where she comes out. "from" begins a new
//     run with the leg after it. It is no save of the player's: none of those is written or read.
#include "RD/RDRunSim.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDGameInstance.h"
#include "RD/RDSection.h"
#include "Components/SplineMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "StaticMeshResources.h"
#include "PhysicsEngine/BodySetup.h"
#include "RD/RDCombat.h"
#include "RD/RDMonster.h"
#include "RD/RDSave.h"
#include "RD/RDWild.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDCamp35, Log, All);

/** RDSave.cpp: the game instance as a save holds it */
extern void RDGameBytes35(URDGameInstance* GI, TArray<uint8>& Bytes, bool bLoad);

namespace
{
	enum ERDCamp35 { RDCamp35Way, RDCamp35Play, RDCamp35Over, RDCamp35Leave };

	const TCHAR* const RDCamp35Names[] = { TEXT("castle"), TEXT("wild"), TEXT("cave"), TEXT("bunker"), TEXT("walk"), TEXT("morrath") };
	constexpr int32 RDCamp35Magic = 0x35434452;          // ("RDC5", and the number of the layout after it)

	const FVector RDCamp35Far(1e7, 1e7, 0.0);          // (RDRunSim.cpp's RDRunFar: autoplay's goal while a pilot leads)

	/** a dungeon's seed for the levels after the first (RDRunCampSeed35): 0 until the run has left the level it began on */
	int32 GRDCamp35Seed = 0;

	double RDCamp35Rnd(double V, double To = 10.0) { return FMath::RoundToDouble(V * To) / To; }
	TSharedRef<FJsonObject> RDCamp35Line() { return MakeShared<FJsonObject>(); }
	FVector2D RDCamp35M(const FVector& L) { return FVector2D(L.X / 100.0, L.Y / 100.0); }
	void RDCamp35Strings(const TSharedRef<FJsonObject>& O, const TCHAR* Key, const TArray<FString>& L)
	{
		TArray<TSharedPtr<FJsonValue>> V; for (const FString& S : L) V.Add(MakeShared<FJsonValueString>(S));
		O->SetArrayField(Key, V);
	}
	void RDCamp35Counts(const TSharedRef<FJsonObject>& O, const TCHAR* Key, const TMap<FString, int32>& M)
	{
		const TSharedRef<FJsonObject> S = MakeShared<FJsonObject>(); for (const TPair<FString, int32>& P : M) S->SetNumberField(P.Key, P.Value);
		O->SetObjectField(Key, S);
	}
	int32 RDCamp35Index(const FString& Name) { for (int32 I = 0; I < UE_ARRAY_COUNT(RDCamp35Names); ++I) if (Name == RDCamp35Names[I]) return I; return INDEX_NONE; }

	/** what a leg's file says before the game itself */
	struct FRDCamp35File
	{
		FString Leg, HeroName, Level, Arrive; FVector At = FVector::ZeroVector; float Yaw = 0.f; int32 Seed = 0, World = 0; TArray<uint8> Game;
		bool Pass(FArchive& Ar)
		{
			int32 Magic = RDCamp35Magic, Layout = 1; Ar << Magic << Layout; if (Magic != RDCamp35Magic || Layout != 1) return false;
			Ar << Leg << HeroName << Level << Arrive << At << Yaw << Seed << World << Game; return !Ar.IsError();
		}
	};
	int32 RDCamp35WorldVer() { return URDSaveGame::WorldVersionFor32(RDWildMarsh29Switch() != 0, RDLava29Switch() != 0, RDBiomes32Switch() != 0); }
}

/** the run while its levels change */
struct URDRunSim::FCamp35
{
	// ---- asked
	bool bRead = false, bTowns = true; TArray<FString> Legs; FString From, City = TEXT("Vel Morrath"); int32 Land = 5, CaveTier = 5, BunkerTier = 5;
	double CastleHours = 30.0, WildMin = 90.0, CaveMin = 60.0, BunkerMin = 60.0, WalkMin = 45.0, AfterMin = 20.0;
	// ---- where it is (T: of this world's clock; the others: seconds of the run)
	int32 Leg = 0, Phase = RDCamp35Way, Step = 0, Tries = 0, Worlds = 0; double T = 0.0, LegT0 = 0.0, PlayT0 = 0.0, BossT = -1.0, ShareT = -1.0, NextGo = 0.0;
	bool bSaid = false, bBegun = false, bFromFile = false, bGiven = false; FString Outcome, How, Title;
	FString Expect; double LeftWall = 0.0;          // (the level asked for; empty: none)
	// ---- the leg's sums at its start
	int32 Deaths0 = 0, Rescues0 = 0; TMap<FString, int32> Crafts0; double KmMap = 0.0;
	// ---- the cave or bunker she goes to, the road she walks
	FIntPoint Cell = FIntPoint::ZeroValue; int32 Id = 0, LandTier = 0, AtTier = 0; FVector2D Stand = FVector2D::ZeroVector; FVector Door = FVector::ZeroVector, Out = FVector::ForwardVector;
	TArray<FVector2D> Road; TArray<double> RoadAt; double RoadS = 0.0, RoadS0 = 0.0; int32 RoadSide = 0;
	// ---- what each world's pilot hands on
	double Elapsed = 0.0, OwnWall = 0.0; int64 Frames = 0; int32 AllDeaths = 0, Rescues = 0;
	TMap<FString, double> AllDealt, AllTaken; TMap<FString, FWeaponTally> AllWeapons; TMap<FString, int32> AllCrafts, CouldMake; TMap<FString, TArray<FString>> Has, Used; TSet<FString> Crafted, CraftFailed; TSet<FName> ReadOnce;
	TArray<FString> Bosses; TArray<TSharedPtr<FJsonValue>> Done;

	FString Name() const { return Legs.IsValidIndex(Leg) ? Legs[Leg] : FString(); }
	double RoadLen() const { return RoadAt.Num() > 0 ? RoadAt.Last() : 0.0; }
	FVector2D RoadPoint(double S) const
	{
		if (Road.Num() == 0) return FVector2D::ZeroVector;
		for (int32 I = 1; I < Road.Num(); ++I) if (RoadAt[I] >= S) { const double L = RoadAt[I] - RoadAt[I - 1]; return FMath::Lerp(Road[I - 1], Road[I], L > 0.0 ? FMath::Clamp((S - RoadAt[I - 1]) / L, 0.0, 1.0) : 0.0); }
		return Road.Last();
	}
	/** how far along the road the point of it nearest P is */
	double RoadOf(const FVector2D& P) const
	{
		double Best = 1e18, S = 0.0;
		for (int32 I = 1; I < Road.Num(); ++I)
		{
			const FVector2D D = Road[I] - Road[I - 1]; const double L2 = D.SizeSquared(), K = L2 > 0.0 ? FMath::Clamp(FVector2D::DotProduct(P - Road[I - 1], D) / L2, 0.0, 1.0) : 0.0;
			if (const double Q = FVector2D::DistSquared(P, Road[I - 1] + D * K); Q < Best) { Best = Q; S = FMath::Lerp(RoadAt[I - 1], RoadAt[I], K); }
		}
		return S;
	}
};

URDRunSim::FCamp35& URDRunSim::Camp35() { static FCamp35 K; return K; }

int32 RDRunCampSeed35() { return GRDCamp35Seed; }

// ================================================================================================ what is asked
bool URDRunSim::ReadCampaign35(const TSharedRef<FJsonObject>& O)
{
	FCamp35& K = Camp35(); if (K.bRead) return true;          // (read once: each world's subsystem asks)
	K.Legs.Reset(); FString S; if (!O->TryGetStringArrayField(TEXT("legs"), K.Legs)) if (O->TryGetStringField(TEXT("legs"), S)) S.ParseIntoArray(K.Legs, TEXT("+"));
	if (K.Legs.Num() == 0) for (const TCHAR* N : RDCamp35Names) K.Legs.Add(N);
	for (int32 I = 0; I < K.Legs.Num(); ++I)
	{
		K.Legs[I] = K.Legs[I].TrimStartAndEnd().ToLower();
		if (RDCamp35Index(K.Legs[I]) == INDEX_NONE || (I > 0 && K.Legs[I] == TEXT("castle")) || K.Legs.Find(K.Legs[I]) != I) { UE_LOG(LogRDCamp35, Error, TEXT("RDCAMP35 no such leg, or not here, or twice: %s"), *K.Legs[I]); return false; }
	}
	O->TryGetNumberField(TEXT("castle_hours"), K.CastleHours); O->TryGetNumberField(TEXT("wild_minutes"), K.WildMin); O->TryGetNumberField(TEXT("cave_minutes"), K.CaveMin); O->TryGetNumberField(TEXT("bunker_minutes"), K.BunkerMin);
	O->TryGetNumberField(TEXT("walk_minutes"), K.WalkMin); O->TryGetNumberField(TEXT("after_minutes"), K.AfterMin); O->TryGetNumberField(TEXT("cave_tier"), K.CaveTier); O->TryGetNumberField(TEXT("bunker_tier"), K.BunkerTier); O->TryGetBoolField(TEXT("towns"), K.bTowns);
	K.WildMin = FMath::Clamp(K.WildMin, 1.0, 1440.0); K.WalkMin = FMath::Clamp(K.WalkMin, 1.0, 1440.0); K.AfterMin = FMath::Clamp(K.AfterMin, 1.0, 1440.0);
	// (a climate asked for and no tier: any tier's land of it)
	if (!O->TryGetNumberField(TEXT("land"), K.Land)) K.Land = WildBiome.IsEmpty() ? 5 : 0;
	O->TryGetStringField(TEXT("from"), K.From); FParse::Value(FCommandLine::Get(), TEXT("-RDRunFrom="), K.From);
	K.bRead = true; return true;
}

/** begun from a leg's file: her game read into this one and the town's level asked for. false: no file asked for; Why: it could not be */
bool URDRunSim::CampFrom35(FString& Why)
{
	FCamp35& K = Camp35(); Why.Reset(); if (K.From.IsEmpty()) return false;
	TArray<uint8> Raw; FRDCamp35File F; URDGameInstance* GI = URDGameInstance::Of(this);
	if (!FFileHelper::LoadFileToArray(Raw, *K.From)) { Why = TEXT("no such file to begin from: ") + K.From; return true; }
	{ FMemoryReader Ar(Raw, true); if (!F.Pass(Ar) || F.Game.Num() == 0) { Why = TEXT("not a leg's file: ") + K.From; return true; } }
	if (!GI) { Why = TEXT("no game to read it into"); return true; }
	if (FName(*F.HeroName) != Hero) { Why = FString::Printf(TEXT("the file is %s's, the run %s's"), *F.HeroName, *Hero.ToString()); return true; }
	// (the file's own leg alone asked for: gone on with, in the dungeon as she left it)
	if (const int32 At = K.Legs.Find(F.Leg); At != INDEX_NONE && K.Legs.Num() > 1) K.Legs.RemoveAt(0, At + 1);
	if (K.Legs.Num() == 0) { Why = TEXT("no leg after the file's"); return true; }
	if (K.Legs[0] == TEXT("castle")) { Why = TEXT("the castle is no leg of a run begun from a file"); return true; }
	RDGameBytes35(GI, F.Game, true);
	GI->GameHero = Hero; GI->GamesStarted = FMath::Max(GI->GamesStarted, 1); GI->bOldWorld = false;
	GI->Arrive = F.Arrive; GI->LoadAt = F.At; GI->LoadYaw = F.Yaw; GI->bLoadPending = F.Arrive == TEXT("save");
	// (another seed is another continent: as a save of an older world she wakes in Brokenspire, what the wilds knew of her gone)
	if (F.Seed != Seed || F.World != RDCamp35WorldVer()) { URDSaveGame::DropOldWorld(GI, F.World); GI->Arrive.Reset(); GI->bLoadPending = false; }
	K.bFromFile = true; K.Phase = RDCamp35Leave; K.Leg = -1;
	FString Level = F.Level; for (TActorIterator<ARDDungeonGenerator> It(GetWorld()); It; ++It) { if (!It->TownLevel.IsEmpty() && !It->bTown) Level = It->TownLevel; break; }
	UE_LOG(LogRDCamp35, Log, TEXT("RDCAMP35 from %s (%s, seed %d): %s next, on %s"), *K.From, *F.Leg, F.Seed, *K.Legs[0], *Level);
	CampLeaves35(Level); UGameplayStatics::OpenLevel(this, FName(*Level), true, FString::Printf(TEXT("Hero=%s"), *Hero.ToString()));
	return true;
}

// ================================================================================================ from one level to the next
/** a level was asked for (its opening comes with the engine's next step): what this world's pilot knows is put away */
void URDRunSim::CampLeaves35(const FString& Level)
{
	FCamp35& K = Camp35();
	K.Elapsed = LastNow - RunT0; K.OwnWall = OwnWall; K.Frames = Frames; K.AllDeaths = AllDeaths; K.Rescues = Rescues;
	K.AllDealt = AllDealt; K.AllTaken = AllTaken; K.AllWeapons = AllWeapons; K.AllCrafts = AllCrafts; K.CouldMake = CouldMake; K.Has = HasFeatures; K.Used = UsedFeatures; K.Crafted = Crafted; K.CraftFailed = CraftFailed; K.ReadOnce = ReadOnce;
	K.Expect = FPaths::GetBaseFilename(Level); K.LeftWall = FPlatformTime::Seconds(); bCampGone35 = true;
	// (each leg's dungeon the same one whichever legs came before it)
	const int32 Next = K.Phase == RDCamp35Leave ? K.Leg + 1 : K.Leg; GRDCamp35Seed = FMath::Max(1, (Seed + 7919 * (1 + RDCamp35Index(K.Legs.IsValidIndex(Next) ? K.Legs[Next] : FString()))) & 0x3fffffff);
}

bool URDRunSim::CampLeft35(double Wall) { return Wall - Camp35().LeftWall < 120.0; }

bool URDRunSim::CampArrives35(const FString& InMap)
{
	FCamp35& K = Camp35(); if (!K.bRead || K.Expect.IsEmpty() || !UWorld::RemovePIEPrefix(InMap).Equals(K.Expect, ESearchCase::IgnoreCase)) return false;
	K.Expect.Reset(); ++K.Worlds; return true;
}

/** the new world's pilot takes up what the last one put away */
void URDRunSim::CampTake35()
{
	const FCamp35& K = Camp35(); bCampLater35 = true; RunT0 = LastNow - K.Elapsed; OwnWall = K.OwnWall; Frames = K.Frames; AllDeaths = K.AllDeaths; Rescues = K.Rescues;
	AllDealt = K.AllDealt; AllTaken = K.AllTaken; AllWeapons = K.AllWeapons; AllCrafts = K.AllCrafts; CouldMake = K.CouldMake; HasFeatures = K.Has; UsedFeatures = K.Used; Crafted = K.Crafted; CraftFailed = K.CraftFailed; ReadOnce = K.ReadOnce;
}

/** out of doors: the world made, she put where she comes to, a town being made round her made */
bool URDRunSim::CampWildReady35() const
{
	const ARDDungeonGenerator* G = Gen.Get(); const URDGameInstance* GI = URDGameInstance::Of(G); const ARDSection* S = G->GetSection(FIntPoint::ZeroValue);
	return G->IsWildReady() && G->bTownPlaced && !G->bTownLoading && !(GI && GI->bLoadPending) && (!S || !S->IsBuilding());
}

/** the start line's own part; false: it has been said */
bool URDRunSim::CampStart35(const TSharedRef<FJsonObject>& O)
{
	FCamp35& K = Camp35(); if (K.bSaid) return false;
	K.bSaid = true; RDCamp35Strings(O, TEXT("legs"), K.Legs); if (!K.From.IsEmpty()) O->SetStringField(TEXT("from"), FPaths::GetCleanFilename(K.From));
	O->SetNumberField(TEXT("castle_hours"), K.CastleHours); O->SetNumberField(TEXT("wild_minutes"), K.WildMin); O->SetNumberField(TEXT("cave_minutes"), K.CaveMin); O->SetNumberField(TEXT("bunker_minutes"), K.BunkerMin); O->SetNumberField(TEXT("walk_minutes"), K.WalkMin); O->SetNumberField(TEXT("after_minutes"), K.AfterMin);
	O->SetNumberField(TEXT("land"), K.Land); O->SetStringField(TEXT("asked_biome"), WildBiome); O->SetNumberField(TEXT("cave_tier"), K.CaveTier); O->SetNumberField(TEXT("bunker_tier"), K.BunkerTier);
	return true;
}

/** the map from here on */
void URDRunSim::CampSayWorld35()
{
	const TSharedRef<FJsonObject> O = RDCamp35Line(); O->SetStringField(TEXT("map"), Map); O->SetStringField(TEXT("kind"), bCampWild35 ? TEXT("land") : TEXT("rooms")); O->SetNumberField(TEXT("worlds"), Camp35().Worlds + 1);
	if (bCampWild35) WildWhere(O, Her->GetActorLocation()); else { O->SetStringField(TEXT("title"), Gen->DungeonTitle); O->SetStringField(TEXT("key"), Gen->DungeonKey); O->SetNumberField(TEXT("tiers"), Gen->MaxTier); O->SetNumberField(TEXT("seed"), Gen->SessionSeed); O->SetNumberField(TEXT("gfirst"), Gen->GlobalTier(1)); O->SetNumberField(TEXT("gtop"), Gen->GlobalTier(Gen->MaxTier)); }
	Emit(TEXT("world"), O, true);
	// (2027-01-01: on the servers she fell at every tunnel's mouth: are the bent pieces solid there? their collision's triangles and the floor traced under every walkable point)
	const ARDSection* S = bCampWild35 || !Gen->bCave16 ? nullptr : Gen->GetSection(FIntPoint::ZeroValue);
	if (!S) return;
	TArray<USplineMeshComponent*> Bent; S->GetComponents(Bent); int32 NoBody = 0, NoTri = 0, NoBodyInst = 0; FString First;
	for (const USplineMeshComponent* X : Bent)
	{
		const UBodySetup* Bs = X->GetBodySetup(); const bool bTri = Bs && Bs->TriMeshGeometries.Num() > 0;
		NoBody += Bs ? 0 : 1; NoTri += bTri ? 0 : 1; NoBodyInst += X->BodyInstance.IsValidBodyInstance() ? 0 : 1;
		if (!bTri && First.IsEmpty()) First = FString::Printf(TEXT("%s, raw body %d, collision %d, physics state %d"), *GetNameSafe(X->GetStaticMesh()), X->BodySetup ? 1 : 0, (int32)X->GetCollisionEnabled(), X->IsPhysicsStateCreated() ? 1 : 0);
	}
	TSet<const UStaticMesh*> Seen; TArray<TSharedPtr<FJsonValue>> Ms;
	for (const USplineMeshComponent* X : Bent)
	{
		const UStaticMesh* M = X->GetStaticMesh(); if (!M || Seen.Contains(M)) continue;
		Seen.Add(M); const FStaticMeshRenderData* Rd = M->GetRenderData(); FString L = FString::Printf(TEXT("%s: collision from level %d, first level loaded %d, trace flag %d, cpu %d, vertices"), *M->GetName(), M->LODForCollision, Rd ? (int32)Rd->CurrentFirstLODIdx : -1, M->GetBodySetup() ? (int32)M->GetBodySetup()->CollisionTraceFlag : -1, M->bAllowCPUAccess ? 1 : 0);
		if (Rd) for (const FStaticMeshLODResources& Lr : Rd->LODResources) L += FString::Printf(TEXT(" %d/%d"), Lr.VertexBuffers.PositionVertexBuffer.GetNumVertices(), Lr.IndexBuffer.GetNumIndices());
		Ms.Add(MakeShared<FJsonValueString>(L));
	}
	const TArray<FString> Hl = Gen->ProbeCaveHoles21(FIntPoint::ZeroValue, 100.f); TArray<TSharedPtr<FJsonValue>> Ls;
	for (int32 I = 0; I < Hl.Num() && I < 12; ++I) Ls.Add(MakeShared<FJsonValueString>(Hl[I]));
	const TSharedRef<FJsonObject> Q = RDCamp35Line(); Q->SetNumberField(TEXT("bent"), Bent.Num()); Q->SetNumberField(TEXT("no_body"), NoBody); Q->SetNumberField(TEXT("no_triangles"), NoTri); Q->SetNumberField(TEXT("no_physics"), NoBodyInst);
	Q->SetArrayField(TEXT("meshes"), Ms);
	Q->SetStringField(TEXT("first"), First); Q->SetArrayField(TEXT("probe"), Ls); { int32 Nr = 0, Nt = 0; for (int32 I = 0; I < S->GetNumRooms(); ++I) if (S->GetRoomKindEnum(I) != ERDRoomKind::Junction) { ++Nr; if (I == 0 || S->FindPathWorld(S->GetRoomCenter(0), S->GetRoomCenter(I)).Num() > 0) ++Nt; } Q->SetNumberField(TEXT("rooms"), Nr); Q->SetNumberField(TEXT("rooms_by_tiles"), Nt); }          // (the first set's rooms, and those its tiles lead to)
	Emit(TEXT("cavefloor"), Q, true);
}

/** this world is ready and autoplay has begun in it (RDRunSim.cpp's last stage before the play) */
void URDRunSim::CampWorld35(double Now)
{
	FCamp35& K = Camp35(); ARDDungeonGenerator* G = Gen.Get(); const URDGameInstance* GI = URDGameInstance::Of(G);
	LastNow = Now; RunT0 = Now - K.Elapsed; K.T = Now; K.BossT = K.ShareT = -1.0; K.PlayT0 = K.Elapsed;
	WildKnown = GI ? GI->KnownRecipes.Num() : 0; WildOpened = G->AutoplayStats.FindRef(TEXT("opened")); WildLast = Her->GetActorLocation(); if (bCampWild35) Open = WildTierHere();
	if (!K.bBegun)
	{
		K.bBegun = true;
		if (K.bFromFile) { for (const TPair<FName, int32>& P : Kit) Cb->AddItem(P.Key, P.Value); WatchThings(false); }
		// (no castle among the legs: with what was given her there she goes out at once)
		else if (!bCampWild35 && K.Legs[0] != TEXT("castle")) { K.Leg = -1; K.Phase = RDCamp35Leave; CampSayWorld35(); return; }
		if (K.Leg >= 0) { CampBegin35(Now); return; }
	}
	if (bCampWild35) { ++K.Leg; CampBegin35(Now); return; }
	CampSayWorld35(); K.Phase = RDCamp35Play;
}

// ================================================================================================ a leg
/** a step of the run: true: this file has done it; false: the level's own pilot does */
bool URDRunSim::CampTick35(double Now)
{
	FCamp35& K = Camp35();
	if (K.Phase == RDCamp35Play)
	{
		// (the road walked to its end before the time was out)
		if (bCampWild35 && K.Name() == TEXT("walk") && !Cb->IsDead() && K.Road.Num() > 0 && FVector2D::Distance(RDCamp35M(Her->GetActorLocation()), K.Road.Last()) < 450.0) { EndRun(TEXT("walked all the way")); return true; }
		return false;
	}
	if (K.Phase == RDCamp35Way)
	{
		if (!bCampWild35) { K.Phase = RDCamp35Play; return false; }
		if (CampWay35(Now) || bFinished || bCampGone35 || K.Phase != RDCamp35Way) return true;
		// (the pilot of the wilds walks and fights; it looks for nothing of its own and is in no hurry to be elsewhere)
		NextGoal = Now + 5.0; WildGainT = Now; WildNoneT = 0.0; return false;
	}
	CampOver35(Now); return true;
}

void URDRunSim::CampBegin35(double Now)
{
	FCamp35& K = Camp35(); const ARDDungeonGenerator* G = Gen.Get();
	K.LegT0 = K.PlayT0 = LastNow - RunT0; K.Deaths0 = AllDeaths; K.Rescues0 = Rescues; K.Crafts0 = AllCrafts; K.KmMap = 0.0; K.Outcome.Reset(); K.How.Reset(); K.Title.Reset(); K.bGiven = false; K.Step = K.Tries = 0; K.T = Now; K.NextGo = 0.0; K.BossT = K.ShareT = -1.0;
	K.LandTier = K.AtTier = 0; K.Stand = RDCamp35M(Her->GetActorLocation()); TierT0 = Now; TierDeaths = TierRescues = 0; Aside.Reset(); SetDeaths.Reset(); BossDeaths.Reset();
	CampSayWorld35();
	const TSharedRef<FJsonObject> O = RDCamp35Line(); O->SetStringField(TEXT("what"), TEXT("start")); O->SetStringField(TEXT("name"), K.Name()); O->SetNumberField(TEXT("n"), K.Leg + 1); O->SetNumberField(TEXT("of"), K.Legs.Num()); O->SetStringField(TEXT("map"), Map); RDCamp35Strings(O, TEXT("legs"), K.Legs);
	CampState35(O); Emit(TEXT("leg"), O, true);
	const FString L = K.Name();
	if (L == TEXT("castle")) { K.Phase = RDCamp35Play; return; }
	K.Phase = RDCamp35Way; if (!bCampWild35) { EndRun(TEXT("not out of doors")); return; }
	WildLand = 0; WildBiomeIx = -1;
	if (L == TEXT("wild"))
	{
		CampWildAnew35(Now, K.WildMin, K.bTowns); WildLand = K.Land; K.Phase = RDCamp35Play;
		if (!WildMove(Now, TEXT("to the land asked for, by the map"))) EndRun(FString::Printf(TEXT("this world has no such land: tier %d, biome %s"), K.Land, WildBiome.IsEmpty() ? TEXT("any") : *WildBiome));
	}
	else if (L == TEXT("walk"))
	{
		CampWildAnew35(Now, K.WalkMin, false); K.Phase = RDCamp35Play; K.Road.Reset(); K.RoadAt.Reset(); K.RoadS = K.RoadS0 = 0.0; K.RoadSide = 0;
		const FRDWildWorld& W = *G->Wild; const int32 City = W.Towns.IndexOfByPredicate([&K](const FRDWildTown& T) { return T.Name == K.City; });
		if (City > 0) for (const FRDWildWorld::FRoad& Rd : W.Roads) if (!Rd.bMinor && !Rd.bTrack && ((Rd.From == 0 && Rd.To == City) || (Rd.From == City && Rd.To == 0))) { K.Road = Rd.P; if (Rd.From == City) Algo::Reverse(K.Road); break; }
		if (K.Road.Num() < 2) { EndRun(TEXT("no road to ") + K.City); return; }
		for (int32 I = 0; I < K.Road.Num(); ++I) K.RoadAt.Add(I == 0 ? 0.0 : K.RoadAt[I - 1] + FVector2D::Distance(K.Road[I - 1], K.Road[I]));
		// (out of the gate: the first of the road clear of Brokenspire's wall)
		while (K.RoadS < K.RoadLen() && FVector2D::Distance(K.RoadPoint(K.RoadS), W.Towns[0].Site) < 320.0) K.RoadS += 10.0;
		K.RoadS0 = K.RoadS; const FVector2D To = K.RoadPoint(K.RoadS);
		if (!WildMove(Now, TEXT("to the road before Brokenspire's gate, by the map"), &To)) EndRun(TEXT("she could not be put on the road"));
	}
	else CampWildAnew35(Now, 1e6, false);
}

/** the pilot of the wilds begun anew (its tallies are a leg's) */
void URDRunSim::CampWildAnew35(double Now, double Minutes, bool bTowns)
{
	WildGot.Reset(); WildVisits.Reset(); WildMissed.Reset(); WildPressed.Reset(); WildBoxes.Reset(); WildSecs.Reset(); WildSpots.Reset(); WildWas.Reset(); WildSt.Reset(); WildPlace.Reset(); WildStPut.Reset();
	WildFinds = WildF = WildMoves = WildDry = WildBack = WildTown = 0; WildWalked = 0.0; WildMinutes = Minutes; bWildTowns = bTowns; WildT0 = WildGainT = Now; WildNextTown = bTowns ? Now + Minutes * 30.0 : 1e18; WildLanded(Now);
}

/** she stands still and only fights: false while she is dead (autoplay brings her back) */
bool URDRunSim::CampAlive35(double Now)
{
	ARDDungeonGenerator* G = Gen.Get(); URDCombatComponent* C = Cb.Get();
	if (bCampWild35) WildWatch(Now); else Watch(Now);
	if (bFinished) return false;
	C->bInventoryPausesGame = false; HoldUntil = 0.0; if (G->IsTownPanelOpen()) G->CloseTownPanel();
	if (C->IsDead()) { bCrafting = false; G->bAutoplay = true; return false; }
	if (bCrafting) CloseCraft();
	if (BlockUntil > 0.0) { C->SetBlocking(false); C->SetScriptedOnly(false); BlockUntil = 0.0; }
	if (!G->bAutoplay) { G->bAutoplayIgnorePlayer = true; G->StartAutoplay(0.f, false); }
	const FVector L = Her->GetActorLocation(); G->AutoplayGoal = RDCamp35Far; G->AutoplayPath = { L }; MovedAt = L; MovedT = Now; WildBack = 0; return true;
}

// ------------------------------------------------------------------------------------------------ the way to it
bool URDRunSim::CampWay35(double Now)
{
	const FString L = Camp35().Name();
	if (L == TEXT("cave")) return CampWayCave35(Now);
	if (L == TEXT("bunker")) return CampWayBunker35(Now);
	if (L == TEXT("morrath")) return CampWayCity35(Now);
	EndRun(TEXT("no such leg")); return true;
}

/** she went down (the engine opens the level with its next step) */
void URDRunSim::CampWentDown35(const FString& Level, const FString& How, const TSharedRef<FJsonObject>& O)
{
	FCamp35& K = Camp35(); K.How = How; O->SetStringField(TEXT("how"), How); O->SetStringField(TEXT("level"), FPaths::GetBaseFilename(Level)); O->SetNumberField(TEXT("minutes"), RDCamp35Rnd((LastNow - RunT0 - K.LegT0) / 60.0));
	O->SetNumberField(TEXT("km_walked"), RDCamp35Rnd(WildWalked / 100000.0, 100.0)); O->SetNumberField(TEXT("km_map"), RDCamp35Rnd(K.KmMap, 100.0)); O->SetNumberField(TEXT("deaths"), AllDeaths - K.Deaths0);
	Emit(TEXT("way"), O, true); CampLeaves35(Level);
}

/** 0: the cave is chosen; 1: its mouth is waited for; 2: walked to; 3: not got there: let in */
bool URDRunSim::CampWayCave35(double Now)
{
	FCamp35& K = Camp35(); ARDDungeonGenerator* G = Gen.Get(); URDGameInstance* GI = URDGameInstance::Of(G); const FVector L = Her->GetActorLocation(); const FRDWildWorld& W = *G->Wild;
	auto Line = [&]() { const TSharedRef<FJsonObject> O = RDCamp35Line(); O->SetStringField(TEXT("to"), TEXT("cave")); O->SetStringField(TEXT("place"), FString::Printf(TEXT("cave:%d_%d"), K.Cell.X, K.Cell.Y)); O->SetNumberField(TEXT("land"), K.LandTier); return O; };
	if (K.Step == 0)
	{
		if (G->CaveLevel15.IsEmpty()) { EndRun(TEXT("no cave level")); return true; }
		const FVector2D P = RDCamp35M(L); double Best = 1e18; constexpr double Sq = 6000.0;          // (WildTowerSite13's squares)
		for (int32 I = FMath::FloorToInt(W.Xs / Sq); I <= FMath::FloorToInt(W.Xn / Sq); ++I)
			for (int32 J = FMath::FloorToInt(W.Yw / Sq); J <= FMath::FloorToInt(W.Ye / Sq); ++J)
				if (FVector2D S; G->WildTowerSite13(I, J, S))
				{
					const int32 T = W.TierAt(S.X, S.Y); const double Sc = FMath::Abs(T - K.CaveTier) * 1e7 + FVector2D::Distance(P, S);
					if (Sc < Best) { Best = Sc; K.Cell = FIntPoint(I, J); K.Stand = S; K.LandTier = T; }
				}
		if (Best > 1e17) { EndRun(TEXT("no cave in this world")); return true; }
		const FVector2D Site = K.Stand; bool bPut = false;
		for (const FVector2D& D : { FVector2D(-70.0, 0.0), FVector2D(0.0, 70.0), FVector2D(70.0, 0.0), FVector2D(0.0, -70.0) })          // (clear of the tower's foot)
		{ K.Stand = Site + D; if (WildMove(Now, FString::Printf(TEXT("to a cave in tier %d's land, by the map"), K.LandTier), &K.Stand)) { bPut = true; break; } }
		K.Step = bPut ? 1 : 3; K.T = Now; K.Title = TEXT("no stand by its tower"); return true;
	}
	if (K.Step == 1)
	{
		if (!CampAlive35(Now)) return true;
		if (G->CaveMouth15.IsValid() && G->CaveCell15 == K.Cell) { K.Step = 2; K.T = Now; }
		else if (Now - K.T > 60.0) { K.Step = 3; K.Title = TEXT("its mouth was not laid in a minute"); }
		return true;
	}
	if (K.Step == 2)
	{
		if (Cb->IsDead() || WildBack > 0) return false;
		const FVector At = G->CaveMouthAt15 + G->CaveMouthOut15 * 300.f; const float D = FVector::Dist2D(At, L);
		if (D < 380.f && !FoeNear(1200.f) && !Cb->IsAttacking() && !Cb->IsRolling())
		{
			Cb->BreakOffMoves(); CampPack35(); G->bTravelDryRun = false;
			if (G->EnterCave15()) { CampWentDown35(G->CaveLevel15, TEXT("walked"), Line()); return true; }
			K.Step = 3; K.Title = TEXT("the mouth did not take her"); return true;
		}
		if (Now - K.T > 420.0) { K.Step = 3; K.Title = FString::Printf(TEXT("not at its mouth in seven minutes, %.0f m short"), D / 100.f); return true; }
		if (WGoal.Kind == 0 && Now >= K.NextGo) { K.NextGo = Now + 3.0; if (++K.Tries > 5) { K.Step = 3; K.Title = TEXT("no way to its mouth"); return true; } CampGoal35(TEXT("camp:cave"), TEXT("the cave's mouth"), At, 300.f); }
		return false;
	}
	// ---- the door of the game without the walk to it (EnterCave15 wants its mouth laid): the same three things it writes, the same way down
	if (!CampAlive35(Now)) return true;
	CampPack35(); G->bTravelDryRun = false; const int32 T = FMath::Abs(K.LandTier - K.CaveTier) > 1 ? K.CaveTier : K.LandTier;
	if (GI) { GI->CaveKey15 = FString::Printf(TEXT("cave:%d_%d"), K.Cell.X, K.Cell.Y); GI->CaveTier15 = FMath::Max(1, T); GI->CaveBiome16 = W.BiomeName(W.BiomeAt(K.Stand.X, K.Stand.Y)); }
	if (!G->DescendToCatacombs(FVector(K.Stand.X * 100.0, K.Stand.Y * 100.0, W.ToZ(W.Height(K.Stand.X, K.Stand.Y)) + 100.0), 0.f, G->CaveLevel15)) { EndRun(TEXT("the cave did not take her")); return true; }
	if (GI) GI->ReturnTown = TEXT("the Broken Tower");
	const TSharedRef<FJsonObject> O = Line(); O->SetStringField(TEXT("why"), K.Title); O->SetNumberField(TEXT("at_tier"), T); CampWentDown35(G->CaveLevel15, TEXT("not walked"), O); return true;
}

/** 0: the bunker is chosen; 1: its guards fought, its door walked to; 3: not done: let in */
bool URDRunSim::CampWayBunker35(double Now)
{
	FCamp35& K = Camp35(); ARDDungeonGenerator* G = Gen.Get(); const FVector L = Her->GetActorLocation();
	auto Line = [&](int32 Left) { const TSharedRef<FJsonObject> O = RDCamp35Line(); O->SetStringField(TEXT("to"), TEXT("bunker")); O->SetStringField(TEXT("place"), FString::Printf(TEXT("bunker:%d"), K.Id)); O->SetNumberField(TEXT("land"), K.LandTier); O->SetNumberField(TEXT("guards_left"), Left); if (K.AtTier > 0) O->SetNumberField(TEXT("at_tier"), K.AtTier); return O; };
	ARDDungeonGenerator::FBunker34 B;
	if (K.Step == 0)
	{
		TArray<FRDWildPlace> Got; if (!G->BunkerLevel34.IsEmpty()) G->SearchPlace33(TEXT("Bunker"), RDCamp35M(L), 1e9, Got, 400, true);
		double Best = 1e18; for (const FRDWildPlace& P : Got) { const int32 T = G->Wild->TierAt(P.At.X, P.At.Y); const double Sc = FMath::Abs(T - K.BunkerTier) * 1e7 + FVector2D::Distance(RDCamp35M(L), P.At); if (Sc < Best) { Best = Sc; K.Id = P.Id; } }
		if (Best > 1e17 || !G->FindBunker34(K.Id, B)) { EndRun(TEXT("no bunker in this world")); return true; }
		K.LandTier = B.Tier; K.AtTier = FMath::Abs(B.Tier - K.BunkerTier) > 1 ? K.BunkerTier : 0; K.Door = B.Door; K.Out = B.Out; K.Stand = FVector2D(B.Door + B.Out * 9000.f) / 100.0;          // (out of its guards' guns: put down 30 m before them the Mage was shot before her first spell)
		 K.T = Now;
		// (guards far over her are no fight of hers: the land's tier may be another than the one wished for)
		K.Step = B.Tier > K.BunkerTier + 3 ? 3 : 1; K.Title = TEXT("its guards are of a far higher tier");
		if (!WildMove(Now, FString::Printf(TEXT("to a bunker in tier %d's land, by the map"), K.LandTier), &K.Stand)) { K.Step = 3; K.Title = TEXT("no stand before its door"); }
		return true;
	}
	const ARDDungeonGenerator::FBunker34* Laid = G->Bunkers34.Find(K.Id); if (!Laid && !G->FindBunker34(K.Id, B)) { EndRun(TEXT("the bunker is gone")); return true; }
	const int32 Left = G->BunkerGuardsLeft34(Laid ? *Laid : B);
	if (K.Step == 1)
	{
		if (Cb->IsDead() || WildBack > 0) return false;
		const float D = FVector::Dist2D(K.Door, L);
		if (Laid && Left == 0 && D < 480.f && !FoeNear(1200.f) && !Cb->IsAttacking() && !Cb->IsRolling())
		{
			Cb->BreakOffMoves(); CampPack35(); G->bTravelDryRun = false;
			if (G->EnterBunker34(K.Id, K.AtTier)) { CampWentDown35(G->BunkerLevel34, TEXT("walked"), Line(0)); return true; }
			K.Step = 3; K.Title = TEXT("the door did not take her"); return true;
		}
		if (!Laid && Now - K.T > 240.0) { K.Step = 3; K.Title = TEXT("its door was not laid in four minutes"); return true; }
		if (AllDeaths - K.Deaths0 >= 5) { K.Step = 3; K.Title = TEXT("its guards killed her five times"); return true; }
		if (Now - K.T > 900.0) { K.Step = 3; K.Title = TEXT("its guards still stood after a quarter of an hour"); return true; }
		if (WGoal.Kind == 0 && Now >= K.NextGo)
		{
			K.NextGo = Now + 3.0; FVector At = K.Door + K.Out * (Left > 0 ? 1200.f : 250.f); float Near = Left > 0 ? 300.f : 200.f;
			if (Laid && Left > 0) { float Bd = 1e9f; for (const TWeakObjectPtr<ARDMonster>& M : Laid->Guards) if (M.IsValid() && !M->IsDead()) if (const float Q = FVector::Dist2D(M->GetActorLocation(), L); Q < Bd) { Bd = Q; At = M->GetActorLocation(); Near = 400.f; } }
			CampGoal35(TEXT("camp:bunker"), TEXT("the bunker's door"), At, Near);
		}
		return false;
	}
	if (!CampAlive35(Now)) return true;
	CampPack35(); G->bTravelDryRun = false; if (!G->EnterBunker34(K.Id, K.AtTier)) { EndRun(TEXT("the bunker did not take her")); return true; }
	const TSharedRef<FJsonObject> O = Line(Left); O->SetStringField(TEXT("why"), K.Title); CampWentDown35(G->BunkerLevel34, TEXT("not walked"), O); return true;
}

/** in the city of the last leg: 1 there, 0 on the way, -1 never came. Step 0 and 1 are its own */
int32 URDRunSim::CampToCity35(double Now)
{
	FCamp35& K = Camp35(); const ARDDungeonGenerator* G = Gen.Get(); const ARDSection* S = G->GetSection(FIntPoint::ZeroValue);
	const bool bThere = G->TownName == K.City && !G->bTownLoading && S && !S->IsBuilding() && G->IsInTownWalls(Her->GetActorLocation());
	if (bThere && Now - K.T > 3.0) return 1;
	if (K.Step == 0) { if (!bThere && Now >= K.NextGo) { K.NextGo = Now + 2.0; if (CampTravelTown35(Now, K.City, TEXT("the rest of the way, by the map"))) { K.Step = 1; K.T = Now; } } }
	return Now - K.T > 240.0 ? -1 : 0;
}

/** 0, 1: to the city; 2: its stations; 3: the wilds' pilot works there (WildTowns); 4: down */
bool URDRunSim::CampWayCity35(double Now)
{
	FCamp35& K = Camp35(); ARDDungeonGenerator* G = Gen.Get(); URDGameInstance* GI = URDGameInstance::Of(G);
	if (K.Step == 3) return false;          // (until its EndRun("time"): CampLegEnd35)
	if (!CampAlive35(Now)) return true;
	if (K.Step < 2)
	{
		const int32 In = CampToCity35(Now); if (In < 0) EndRun(K.City + TEXT(" was never there")); else if (In > 0) K.Step = K.bTowns ? 2 : 4;
		if (K.Step == 4) K.T = Now;
		return true;
	}
	if (K.Step == 2)
	{
		// (a visit to a town's stations as the wild leg makes one; its time is up before it begins, so that it ends with the visit)
		CampWildAnew35(Now, 1.0, false); WildT0 = Now - 61.0; WildTown = 1; WildWait = Now + 3.0; WildTownT = Now; WildBackTo = RDCamp35M(Her->GetActorLocation()); K.Step = 3; return true;
	}
	const FString Level = G->CurrentDungeonLevel(); const TSharedRef<FJsonObject> O = RDCamp35Line(); O->SetStringField(TEXT("to"), TEXT("morrath")); O->SetStringField(TEXT("place"), K.City);
	if (!Level.IsEmpty() && !G->HasDungeonKey(Level))
		for (const ARDDungeonGenerator::FRDChainLink& C : G->Chain()) if (GI && FPaths::GetBaseFilename(C.Level) == FPaths::GetBaseFilename(Level)) { GI->CountMax(TEXT("dkey:") + C.Key, 1); K.bGiven = true; }
	O->SetBoolField(TEXT("given"), K.bGiven); CampPack35(); G->bTravelDryRun = false;
	// (from the square to the stair beneath the altar is not walked: the cathedral's inside is no ground of either pilot's)
	if (G->EnterCatacombs()) { CampWentDown35(Level, TEXT("by its stair from the square, not walked"), O); return true; }
	if (Now - K.T > 30.0) EndRun(TEXT("no way down"));
	return true;
}

// ------------------------------------------------------------------------------------------------ its end
/** RDRunSim.cpp's rules of the run's end, once a second in a dungeon (Watch) */
void URDRunSim::CampEnds35(double Now)
{
	FCamp35& K = Camp35(); if (K.Phase != RDCamp35Play) return;
	const ARDDungeonGenerator* G = Gen.Get(); const FString L = K.Name(); const double Rt = LastNow - RunT0, In = Rt - K.PlayT0;
	if (L == TEXT("castle"))
	{
		if (G->bFinalBossSlain) { if (K.BossT < 0.0) K.BossT = Rt; if (Rt - K.BossT > 90.0 && !Cb->IsDead()) EndRun(TEXT("won")); return; }
		if (Open > TopTier) { EndRun(FString::Printf(TEXT("tier %d done"), TopTier)); return; }
		if (In > K.CastleHours * 3600.0) { EndRun(TEXT("not reached: the leg's time")); return; }
	}
	else
	{
		const URDGameInstance* GI = URDGameInstance::Of(G); FIntVector Need;
		if (K.BossT < 0.0 && GI && GI->GetCounter(G->DungeonCounterName(FString::Printf(TEXT("bossdone:%d"), G->MaxTier))) > 0) K.BossT = Rt;
		if (K.ShareT < 0.0 && Open >= G->MaxTier && !Lacks(G->MaxTier, Need)) K.ShareT = Rt;
		if (!Cb->IsDead())
		{
			if (K.BossT >= 0.0 && ((K.ShareT >= 0.0 && Rt - K.BossT > 60.0) || Rt - K.BossT > K.AfterMin * 60.0)) { EndRun(K.ShareT >= 0.0 ? TEXT("won") : TEXT("won: its boss slain, not its share done")); return; }
			if (K.ShareT >= 0.0 && K.BossT < 0.0 && Rt - K.ShareT > K.AfterMin * 60.0) { EndRun(TEXT("its share done, its boss not slain")); return; }
		}
		if (const double Most = L == TEXT("cave") ? K.CaveMin : L == TEXT("bunker") ? K.BunkerMin : 0.0; Most > 0.0 && In > Most * 60.0) { EndRun(TEXT("time")); return; }
	}
	if (TierDeaths >= DeathCap) EndRun(TEXT("not reached: deaths"));
	// (its last boss slain or its share done: after_minutes says how long it goes on, not the tier's time)
	else if (K.BossT < 0.0 && K.ShareT < 0.0 && TierMinutes > 0.0 && Now - TierT0 > TierMinutes * 60.0) EndRun(TEXT("not reached: tier time"));
}

/** EndRun asks: true: only a leg is over; false: the run is */
bool URDRunSim::CampLegEnd35(const FString& Reason)
{
	FCamp35& K = Camp35(); if (bCampFinal35) return false;
	if (K.Phase == RDCamp35Way && K.Step == 3 && K.Name() == TEXT("morrath") && Reason == TEXT("time")) { CampWildAnew35(LastNow, 1e6, false); K.Step = 4; K.T = LastNow; return true; }
	if (K.Phase == RDCamp35Way || K.Phase == RDCamp35Play) { K.Outcome = Reason; K.Phase = RDCamp35Over; K.Step = 0; K.T = LastNow; K.NextGo = 0.0; }
	if (!Reason.Contains(TEXT("wall time"))) return true;
	// (the servers' time is up: what there is is written now)
	if (K.Phase == RDCamp35Over) CampClose35(LastNow);
	bCampFinal35 = true; return false;
}

/** the leg is over: closed once she lives, then out to the next */
void URDRunSim::CampOver35(double Now)
{
	FCamp35& K = Camp35(); ARDDungeonGenerator* G = Gen.Get();
	if (!CampAlive35(Now))
	{
		if (!bFinished && Now - K.T > 240.0) { if (K.Phase == RDCamp35Over) CampClose35(Now); bCampFinal35 = true; EndRun(TEXT("she did not come back to life")); }
		return;
	}
	if (K.Phase == RDCamp35Over)
	{
		// (the walk ends in the city whatever she walked of it)
		if (bCampWild35 && K.Name() == TEXT("walk")) { const int32 In = CampToCity35(Now); if (In == 0) return; if (In < 0) K.Outcome += TEXT(" (the map did not take her on)"); }
		CampClose35(Now); K.T = Now; if (K.Leg + 1 >= K.Legs.Num()) { bCampFinal35 = true; EndRun(TEXT("all legs played")); }
		return;
	}
	if (bCampWild35) { ++K.Leg; CampBegin35(Now); return; }
	if (Now < K.NextGo) return;
	K.NextGo = Now + 1.0; G->bTravelDryRun = false; if (G->ReturnToTown()) { CampLeaves35(G->TownLevel); return; }
	if (Now - K.T > 60.0) { bCampFinal35 = true; EndRun(TEXT("no way back to the town")); }
}

/** its end line, its file */
void URDRunSim::CampClose35(double Now)
{
	FCamp35& K = Camp35(); K.Phase = RDCamp35Leave; K.Step = 0; K.NextGo = 0.0; if (K.Leg < 0) return;
	const ARDDungeonGenerator* G = Gen.Get(); const FString L = K.Name(); const double Rt = LastNow - RunT0;
	if (bCampWild35 && (L == TEXT("wild") || L == TEXT("walk"))) WildEnd();
	for (const FString& B : BossesDown) K.Bosses.AddUnique(L + TEXT(" ") + B);
	const TSharedRef<FJsonObject> O = RDCamp35Line(), S = RDCamp35Line();
	for (const TSharedRef<FJsonObject>& X : { O, S })
	{
		X->SetStringField(TEXT("name"), L); X->SetStringField(TEXT("outcome"), K.Outcome); X->SetStringField(TEXT("map"), Map); X->SetNumberField(TEXT("minutes"), RDCamp35Rnd((Rt - K.LegT0) / 60.0)); if (!bCampWild35) X->SetNumberField(TEXT("inside_minutes"), RDCamp35Rnd((Rt - K.PlayT0) / 60.0));
		X->SetNumberField(TEXT("gtier"), bCampWild35 ? WildTierHere() : G->GlobalTier(Open)); X->SetNumberField(TEXT("deaths"), AllDeaths - K.Deaths0); X->SetNumberField(TEXT("rescues"), Rescues - K.Rescues0); if (!K.How.IsEmpty()) X->SetStringField(TEXT("how"), K.How); if (K.bGiven) X->SetBoolField(TEXT("given"), true);
		if (K.KmMap > 0.0) X->SetNumberField(TEXT("km_map"), RDCamp35Rnd(K.KmMap, 100.0));
		if (L == TEXT("wild") || L == TEXT("walk")) X->SetNumberField(TEXT("km_walked"), RDCamp35Rnd(WildWalked / 100000.0, 100.0));
		if (L == TEXT("walk")) { X->SetNumberField(TEXT("km_road"), RDCamp35Rnd((K.RoadS - K.RoadS0) / 1000.0, 100.0)); X->SetNumberField(TEXT("km_road_all"), RDCamp35Rnd(K.RoadLen() / 1000.0, 100.0)); }
	}
	TMap<FString, int32> Cr; for (const TPair<FString, int32>& P : AllCrafts) if (const int32 N = P.Value - K.Crafts0.FindRef(P.Key); N > 0) Cr.Add(P.Key, N);
	RDCamp35Counts(O, TEXT("crafts"), Cr); int32 Sum = 0; for (const TPair<FString, int32>& P : Cr) Sum += P.Value; S->SetNumberField(TEXT("crafts"), Sum);
	O->SetStringField(TEXT("what"), TEXT("end")); O->SetNumberField(TEXT("n"), K.Leg + 1); O->SetNumberField(TEXT("of"), K.Legs.Num()); CampState35(O);
	O->SetStringField(TEXT("file"), CampSave35(L)); Emit(TEXT("leg"), O, true); K.Done.Add(MakeShared<FJsonValueObject>(S));
}

// ================================================================================================ what is written
void URDRunSim::CampMark35(const TSharedRef<FJsonObject>& L) const
{
	const ARDDungeonGenerator* G = Gen.Get(); if (G) L->SetNumberField(TEXT("gtier"), G->bTown ? Open : G->GlobalTier(Open));
	if (const FString N = Camp35().Name(); !N.IsEmpty()) L->SetStringField(TEXT("leg"), N);
}

/** what she has: the numbers a leg is judged by */
void URDRunSim::CampState35(const TSharedRef<FJsonObject>& O) const
{
	const ARDDungeonGenerator* G = Gen.Get(); const URDCombatComponent* C = Cb.Get(); const URDGameInstance* GI = URDGameInstance::Of(G); if (!C) return;
	O->SetNumberField(TEXT("max_hp"), RDCamp35Rnd(C->GetMaxHealth())); O->SetNumberField(TEXT("max_mana"), RDCamp35Rnd(C->GetMaxMana())); O->SetNumberField(TEXT("armour"), RDCamp35Rnd(C->GetArmour(), 100.0));
	O->SetStringField(TEXT("wears"), C->GetWornArmour().ToString()); O->SetStringField(TEXT("shield"), C->GetWornShield().ToString()); TArray<FString> Rs; for (const TPair<uint8, FName>& P : C->WornRings) if (!P.Value.IsNone()) Rs.Add(P.Value.ToString());
	RDCamp35Strings(O, TEXT("rings"), Rs);
	// (the best by the damage the game says a blow or a cast of it does; the rest by name)
	FString Bw, Bs; float Wd = -1.f, Sd = -1.f; TArray<FString> Ws, Sp;
	for (int32 I = 0; I < G->Weapons.Num(); ++I)
	{
		const FRDWeaponDef& X = G->Weapons[I]; if (X.bScroll) continue;
		const float D = C->GetDamageOf(I); const bool bSpell = X.bSpell && !X.BoltMesh; const FString N = bSpell && G->Spells.IsValidIndex(X.SpellIndex) ? G->Spells[X.SpellIndex].Name.ToString() : X.Name.ToString(); (bSpell ? Sp : Ws).AddUnique(N);
		if (D > (bSpell ? Sd : Wd)) { (bSpell ? Sd : Wd) = D; (bSpell ? Bs : Bw) = N; }
	}
	O->SetStringField(TEXT("weapon"), Bw); O->SetNumberField(TEXT("weapon_damage"), RDCamp35Rnd(FMath::Max(Wd, 0.f))); O->SetStringField(TEXT("spell"), Bs); O->SetNumberField(TEXT("spell_damage"), RDCamp35Rnd(FMath::Max(Sd, 0.f)));
	RDCamp35Strings(O, TEXT("weapons"), Ws); RDCamp35Strings(O, TEXT("spells"), Sp);
	TMap<FString, int32> Mat, Kinds;
	for (const TPair<FName, int32>& P : C->Carried)
		if (const int32 Ix = G->FindItem(P.Key); Ix >= 0 && P.Value > 0) { const ERDItemKind Kd = G->Items[Ix].Kind; Kinds.FindOrAdd(StaticEnum<ERDItemKind>()->GetNameStringByValue((int64)Kd)) += P.Value; if (Kd == ERDItemKind::Component) Mat.Add(P.Key.ToString(), P.Value); }
	RDCamp35Counts(O, TEXT("materials"), Mat); RDCamp35Counts(O, TEXT("carries"), Kinds); O->SetNumberField(TEXT("could_make"), CouldMake.Num()); O->SetNumberField(TEXT("growth"), G->GrowthTier());
	if (GI) { O->SetNumberField(TEXT("gold"), GI->Gold); O->SetNumberField(TEXT("recipes_known"), GI->KnownRecipes.Num()); }
}

/** the end line's own part */
void URDRunSim::CampLegs35(const TSharedRef<FJsonObject>& O) const
{
	const FCamp35& K = Camp35(); O->SetArrayField(TEXT("legs"), K.Done); RDCamp35Strings(O, TEXT("asked"), K.Legs); RDCamp35Strings(O, TEXT("bosses"), K.Bosses); O->SetNumberField(TEXT("worlds"), K.Worlds + 1);
}

/** what the wilds know of her put into the game before a level is left, as a save does (RDSave.cpp's SaveGameNow, which writes nothing in a run) */
void URDRunSim::CampPack35() const
{
	const ARDDungeonGenerator* G = Gen.Get(); URDGameInstance* GI = URDGameInstance::Of(G); if (!GI || !G->bTown) return;
	GI->TownHour = G->TownHour; GI->TownDay = G->TownDay; if (!G->bWild || !G->IsWildReady()) return;
	GI->WildRevealKeys.Reset(); GI->WildRevealBits.Reset(); for (const auto& Kv : G->WildRevealed) { GI->WildRevealKeys.Add(Kv.Key); for (const uint64 Bt : Kv.Value) GI->WildRevealBits.Add((int64)Bt); }
	GI->WildFound = G->WildFound.Array();
}

/** her game as it is, beside the run's output; the game goes on as it was. What was written, or why not */
FString URDRunSim::CampSave35(const FString& Leg)
{
	ARDDungeonGenerator* G = Gen.Get(); URDGameInstance* GI = URDGameInstance::Of(G); if (!GI || !Cb.IsValid() || Cb->IsDead()) return TEXT("none: she was dead");
	const TArray<FRDCarry> Piles = GI->HerPiles; const TArray<int32> Looted = GI->TownLooted, Guards = GI->GuardsDead; const TMap<FString, FRDTownSave> Store = GI->TownStore; const FString Current = GI->CurrentTown;
	G->SaveCarry(); CampPack35();
	if (bCampWild35)
	{
		if (G->GetSection(FIntPoint::ZeroValue)) G->SaveTownState();
		if (!G->bTownHome) { const FRDTownSave* B = GI->TownStore.Find(G->HomeTownName); GI->TownLooted = B ? B->Looted : TArray<int32>(); GI->GuardsDead = B ? B->GuardsDead : TArray<int32>(); GI->CurrentTown = G->HomeTownName; }
	}
	FRDCamp35File F; F.Leg = Leg; F.HeroName = Hero.ToString(); F.Seed = Seed; F.World = RDCamp35WorldVer();
	// (out of a dungeon: where its way back leads, ReturnToTown's rule)
	if (bCampWild35) { F.Level = UWorld::RemovePIEPrefix(GetWorld()->GetOutermost()->GetName()); F.Arrive = TEXT("save"); F.At = Her->GetActorLocation(); F.Yaw = Her->GetActorRotation().Yaw; }
	else { F.Level = G->TownLevel; if (!G->DungeonKey.IsEmpty() && !GI->ReturnAt.IsZero()) { F.Arrive = TEXT("save"); F.At = GI->ReturnAt; F.Yaw = GI->ReturnYaw; } else F.Arrive = TEXT("castle"); }
	RDGameBytes35(GI, F.Game, false);
	GI->HerPiles = Piles; GI->TownLooted = Looted; GI->GuardsDead = Guards; GI->TownStore = Store; GI->CurrentTown = Current;
	TArray<uint8> Raw; { FMemoryWriter Ar(Raw, true); F.Pass(Ar); }
	const FString Name = FString::Printf(TEXT("leg_%s.sav"), *Leg), Path = FPaths::Combine(FPaths::GetPath(OutFile), Name); const bool bOk = FFileHelper::SaveArrayToFile(Raw, *Path);
	UE_LOG(LogRDCamp35, Log, TEXT("RDCAMP35 %s: %d bytes, %s"), *Path, Raw.Num(), bOk ? TEXT("ok") : TEXT("FAILED")); return bOk ? Name : TEXT("none: it could not be written");
}

// ================================================================================================ out of doors (asked by RDRunWild.cpp)
void URDRunSim::CampKm35(double Km) { if (IsCampaign35()) Camp35().KmMap += Km; }

/** by the map to a town, whether she has found it or not */
bool URDRunSim::CampTravelTown35(double Now, const FString& Town, const FString& Why)
{
	ARDDungeonGenerator* G = Gen.Get(); const FRDWildTown* T = G->Wild->Towns.FindByPredicate([&Town](const FRDWildTown& X) { return X.Name == Town; }); if (!T) return false;
	const double Km = FVector2D::Distance(RDCamp35M(Her->GetActorLocation()), T->Site) / 1000.0; Cb->BreakOffMoves(); if (!G->TravelToTown16(Town)) return false;
	const TSharedRef<FJsonObject> O = RDCamp35Line(); O->SetStringField(TEXT("why"), Why); O->SetStringField(TEXT("town"), Town); O->SetNumberField(TEXT("km"), RDCamp35Rnd(Km, 100.0)); Emit(TEXT("travel"), O, true);
	CampKm35(Km); ++WildMoves; WildLanded(Now); return true;
}

/** she has a way of the run's own: a place of the land drawn by chance is no place for her */
bool URDRunSim::CampWalks35() const { const FCamp35& K = Camp35(); return bCampWild35 && (K.Phase == RDCamp35Way || (K.Phase == RDCamp35Play && K.Name() == TEXT("walk"))); }

/** where the pilot puts her when it gives a place up: farther on along the road; on the way to a cave or a bunker back before it */
FVector2D URDRunSim::CampRoadOn35(double M)
{
	FCamp35& K = Camp35(); if (K.Phase != RDCamp35Play || K.Road.Num() == 0) return K.Stand;
	K.RoadS = FMath::Min(K.RoadS + M, FMath::Max(K.RoadS, K.RoadLen() - 350.0)); return K.RoadPoint(K.RoadS);
}

/** what she goes for next on the walk: true: the road's next point (a thing within 200 m of her goes before it, three between two points) */
bool URDRunSim::CampRoad35(double Now, const FVector& L, bool bSomething, FVector& At, FString& Key)
{
	FCamp35& K = Camp35(); if (K.Phase != RDCamp35Play || K.Road.Num() == 0) return false;
	if (const double S = K.RoadOf(RDCamp35M(L)); S > K.RoadS + 50.0) { K.RoadS = S; WildGainT = Now; WildDry = 0; }          // (farther on is a gain too)
	if (bSomething && K.RoadSide < 3) { ++K.RoadSide; return false; }
	K.RoadSide = 0;
	for (double S = (FMath::FloorToDouble(K.RoadS / 150.0) + 1.0) * 150.0; S < K.RoadLen() + 150.0; S += 150.0)
	{
		Key = FString::Printf(TEXT("road:%.0f"), S); if (WildDone.Contains(Key) || IsAside(Key, Now)) continue;
		const FVector2D P = K.RoadPoint(FMath::Min(S, K.RoadLen() - 300.0)); At = FVector(P.X * 100.0, P.Y * 100.0, Gen->Wild->ToZ(Gen->Wild->Height(P.X, P.Y))); return true;
	}
	return false;
}
