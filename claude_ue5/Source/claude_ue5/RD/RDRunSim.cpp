// The user's list of 2026-12-28 (docs/improvements34.txt, its plan docs/improvements34_plan.md), PR 9: "i need a headless scripted run of the real
// game through all of the broken spire dungeon for all of the player characters". A game started on a dungeon's map with one run to play:
//   <map>?Hero=<name> -nullrhi -nosound -unattended -RDNoCover -RDRun=<json file> | -RDRunB64=<the json, base64>  -RDRunOut=<file>
//   {"hero", "seed", "difficulty": 0 Easy | 1 Fair | 2 Difficult | 3 Hell, "mode": "run" | "craft" | "trial" | "wild", "max_tier": 99, "tier_minutes": 240 (of game time in
//    a tier; the final boss has as many of his own), "wall_minutes": 0 (none), "deaths": 40 (in a tier), "boss_band": [6, 10] (left out: the game's),
//    "keep_items": false, "tier_share": 0.5 (go on once the next tier is open), "dt": 0.0333, "commit": "...",
//    "open_tiers": 0 (tiers opened at the start: a test of the last ones), "final_boss": false (he is set in the first set of rooms at the start, for a
//    test of the end; "won" is then no won dungeon: the start line says it), "kit": {"<item>": <count>}}
//   - "run": the pilot stands over autoplay (RDMistward5.cpp's TickAutoplay), which fights, walks a path it is given, opens what she stands by,
//     drinks when she is hurt. The pilot gives it the paths (rooms, monsters, chests of the tier that is to be opened, the sets that hold them, the
//     teleporters, the bosses, her pile after a death), wears what she finds, crafts at the stations, uses what autoplay does not: rings, charms,
//     sockets, slashes, wards, scrolls, tokens, the secondary abilities and the Rogue's arts, the shield's block, the traps' disarming, the shelves.
//     It walks and reaches as she does. What it does that a player could not is written as a "rescue" (she stood a minute and was put on a free
//     tile; a foe nobody reached), a chest it had to open by its index has "forced".
//   - "craft": every recipe of the game at its station's own panel, as she begins and with everything granted.
//   - "trial": every weapon, spell, scroll, ability, slash, socket stone, ring, armour, shield and potion her hero can have, one at a time: given,
//     put on or used, then "trial_seconds" (8) of blows at "trial_pack" (3) monsters that do not fall, beside the same with nothing given ("plain").
//     "open_tiers" says at which tier; "only": ["weapon", ...] some groups.
//   - "wild": out of doors on the map brokenspire, gathering: RDRunWild.cpp's head.
//   - "campaign": one hero in one game from level to level, the legs of the long run: RDRunCampaign35.cpp's head.
//   - time goes in fixed steps (dt), as fast as the processor plays it; the sets of rooms are built whole, whatever the clock says; the engine's
//     random numbers, the monsters' numbers and the level's clock begin alike (RDFightSim.cpp's head says why each).
//   - a line of json an event, each with "ev", "t" (game seconds from the run's start) and "tier" (the highest open): start, feature, room, item,
//     fight, craft, death, pile, rescue, pocket (free tiles no path leaves: does a walk or a jump lead out), aside (a goal given up for a while), tier,
//     boss, nan (a thing whose place or speed is no number), at (every minute), end; done is the last one.
//   - the level is never left: the ways to the town are closed (its map is not in a servers' package: the engine then opened the level again without
//     a hero, for ever). Should it be left all the same the file ends with "the level was left".
// Without -RDRun this subsystem is not made and nothing here is asked, but for RDRunSimClock (then the platform's clock).
#include "RD/RDRunSim.h"
#include "CollisionQueryParams.h"
#include "Engine/OverlapResult.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDCombat.h"
#include "RD/RDMonster.h"
#include "RD/RDMistward.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/Base64.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDRunSim, Log, All);

namespace
{
	enum ERDRunStage { RDRunBoot, RDRunHero, RDRunRestart, RDRunSettle, RDRunGo, RDRunPlay, RDRunCraft, RDRunTrial };
	enum ERDRunGoal { RDGoNone, RDGoRoom, RDGoChest, RDGoKill, RDGoBoss, RDGoPile, RDGoPickup, RDGoFixture, RDGoVault, RDGoShelf, RDGoRing, RDGoStation, RDGoPortal, RDGoPad, RDGoOut };
	const TCHAR* const RDRunGoalNames[] = { TEXT("none"), TEXT("room"), TEXT("chest"), TEXT("kill"), TEXT("boss"), TEXT("pile"), TEXT("pickup"), TEXT("fixture"), TEXT("vault"), TEXT("shelf"),
		TEXT("ring"), TEXT("station"), TEXT("portal"), TEXT("pad"), TEXT("way out") };

	/** autoplay is told its goal is out of the world: it never "arrives", and with a path before it it picks no goal of its own */
	const FVector RDRunFar(1e7, 1e7, 0.0);

	/** the run's own clock (RDRunSimClock); below 0: no run */
	double GRDRunClock = -1.0;

	/** a run has begun in this game: a second world is not a second run (each made the file anew and began its clocks again) */
	bool GRDRunBegun = false;
	int32 GRDRunWorlds = 0;
	double GRDRunWall0 = 0.0;

	bool RDRunAsked() { const TCHAR* C = FCommandLine::Get(); return FCString::Stristr(C, TEXT("-RDRun=")) || FCString::Stristr(C, TEXT("-RDRunB64=")); }

	double RDRunRound(double V, double To = 10.0) { return FMath::RoundToDouble(V * To) / To; }

	TSharedRef<FJsonObject> RDRunLine() { return MakeShared<FJsonObject>(); }

	void RDRunStrings(const TSharedRef<FJsonObject>& O, const TCHAR* Key, const TArray<FString>& L)
	{
		TArray<TSharedPtr<FJsonValue>> V; for (const FString& S : L) V.Add(MakeShared<FJsonValueString>(S));
		O->SetArrayField(Key, V);
	}
	void RDRunTally(const TSharedRef<FJsonObject>& O, const TCHAR* Key, const TMap<FString, double>& M)
	{
		const TSharedRef<FJsonObject> S = MakeShared<FJsonObject>(); for (const TPair<FString, double>& P : M) S->SetNumberField(P.Key, RDRunRound(P.Value));
		O->SetObjectField(Key, S);
	}
	void RDRunSec(const TSharedRef<FJsonObject>& O, FIntPoint S) { O->SetStringField(TEXT("set"), FString::Printf(TEXT("%d,%d"), S.X, S.Y)); }

	int32 RDRunSteps(FIntPoint A, FIntPoint B) { return FMath::Abs(A.X - B.X) + FMath::Abs(A.Y - B.Y); }

	float RDRunLength(const FVector& From, const TArray<FVector>& P)
	{
		float D = 0.f; FVector A = From; for (const FVector& B : P) { D += FVector::Dist2D(A, B); A = B; }
		return D;
	}

	FString RDRunKindName(ERDItemKind K) { return StaticEnum<ERDItemKind>()->GetNameStringByValue((int64)K); }

	bool RDRunChest(const FString& Kind) { return Kind.Contains(TEXT("chest")) || Kind.Contains(TEXT("trunk")); }
}

double RDRunSimClock() { return GRDRunClock >= 0.0 ? GRDRunClock : FPlatformTime::Seconds(); }

bool URDRunSim::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* W = Cast<UWorld>(Outer);
	return W && W->IsGameWorld() && RDRunAsked() && Super::ShouldCreateSubsystem(Outer);
}

// ================================================================================================ the list, the lines
bool RDRunText(FString& Text)
{
	const TCHAR* Cmd = FCommandLine::Get(); FString B64, File;
	if (FParse::Value(Cmd, TEXT("-RDRunB64="), B64, false)) { TArray<uint8> Raw; if (!FBase64::Decode(B64, Raw)) return false; Raw.Add(0); Text = UTF8_TO_TCHAR((const char*)Raw.GetData()); return true; }
	return FParse::Value(Cmd, TEXT("-RDRun="), File) && FFileHelper::LoadFileToString(Text, *File);
}

bool URDRunSim::ReadList()
{
	const TCHAR* Cmd = FCommandLine::Get(); FString Text;
	if (!FParse::Value(Cmd, TEXT("-RDRunOut="), OutFile) || OutFile.IsEmpty()) { UE_LOG(LogRDRunSim, Error, TEXT("RDRUN no -RDRunOut=<file>")); return false; }
	if (!GRDRunBegun) IFileManager::Get().Delete(*OutFile, false, true, true);          // (a job tried again begins its file again)
	if (!RDRunText(Text)) return false;
	TSharedPtr<FJsonObject> O; if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), O) || !O.IsValid()) return false;
	FString S; double N = 0.0;
	if (O->TryGetStringField(TEXT("hero"), S)) Hero = FName(*S);
	if (O->TryGetStringField(TEXT("mode"), S)) Mode = S;
	O->TryGetStringField(TEXT("commit"), Commit);
	O->TryGetNumberField(TEXT("seed"), Seed); O->TryGetNumberField(TEXT("difficulty"), Difficulty); O->TryGetNumberField(TEXT("max_tier"), TopTier);
	O->TryGetNumberField(TEXT("deaths"), DeathCap); O->TryGetNumberField(TEXT("open_tiers"), OpenTiers);
	O->TryGetNumberField(TEXT("tier_minutes"), TierMinutes); O->TryGetNumberField(TEXT("wall_minutes"), WallMinutes);
	if (O->TryGetNumberField(TEXT("dt"), N)) FixedDt = (float)N;
	if (O->TryGetNumberField(TEXT("tier_share"), N)) TierShare = FMath::Clamp((float)N, 0.f, 1.f);
	O->TryGetBoolField(TEXT("keep_items"), bKeep); O->TryGetBoolField(TEXT("final_boss"), bFinalNow);
	const TArray<TSharedPtr<FJsonValue>>* Band = nullptr;
	if (O->TryGetArrayField(TEXT("boss_band"), Band) && Band->Num() == 2) BossBand = FIntPoint((int32)(*Band)[0]->AsNumber(), (int32)(*Band)[1]->AsNumber());
	if (O->TryGetNumberField(TEXT("trial_seconds"), N)) TrialSecs = FMath::Clamp((float)N, 1.f, 120.f);
	if (O->TryGetNumberField(TEXT("trial_pack"), N)) TrialPack = FMath::Clamp((int32)N, 1, 12);
	O->TryGetStringArrayField(TEXT("only"), TrialOnly);
	if (const TArray<TSharedPtr<FJsonValue>>* Xy = nullptr; O->TryGetArrayField(TEXT("start_at"), Xy) && Xy->Num() == 2) StartAt = FVector2D((*Xy)[0]->AsNumber(), (*Xy)[1]->AsNumber());
	if (O->TryGetStringField(TEXT("foe"), S)) TrialFoe = FName(*S);
	const TSharedPtr<FJsonObject>* K = nullptr;
	if (O->TryGetObjectField(TEXT("kit"), K)) for (const auto& P : (*K)->Values) Kit.Add({ FName(*FString(P.Key)), FMath::Max(1, (int32)P.Value->AsNumber()) });
	if (IsWildRun()) ReadWild(O.ToSharedRef());
	if (IsCampaign35()) { ReadWild(O.ToSharedRef()); return !Hero.IsNone() && FixedDt >= 0.f && ReadCampaign35(O.ToSharedRef()); }
	return !Hero.IsNone() && (IsWildRun() || Mode == TEXT("run") || Mode == TEXT("craft") || Mode == TEXT("trial") || Mode == TEXT("map")) && FixedDt >= 0.f;
}

void URDRunSim::Write(const FString& Line)
{
	FFileHelper::SaveStringToFile(Line + TEXT("\n"), *OutFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
}

void URDRunSim::Emit(const TCHAR* Event, const TSharedRef<FJsonObject>& O, bool bLog)
{
	// (what every line has comes first in it: a line is read by eye as often as by a script)
	const TSharedRef<FJsonObject> L = MakeShared<FJsonObject>();
	L->SetStringField(TEXT("ev"), Event); L->SetNumberField(TEXT("t"), RDRunRound(LastNow - RunT0)); L->SetNumberField(TEXT("tier"), Open);
	if (IsCampaign35()) CampMark35(L);
	for (const auto& P : O->Values) L->SetField(P.Key, P.Value);
	FString S; FJsonSerializer::Serialize(L, TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&S));
	Write(S);
	if (bLog) UE_LOG(LogRDRunSim, Log, TEXT("RDRUN %s"), *S);
}

void URDRunSim::Next(int32 To, float Wait) { Stage = To; StageWall = FPlatformTime::Seconds(); Until = GetWorld()->GetTimeSeconds() + Wait; }

void URDRunSim::Finish(const FString& Why, bool bPlayed)
{
	bFinished = true;
	const FPlatformMemoryStats M = FPlatformMemory::GetStats(); const TSharedRef<FJsonObject> O = RDRunLine();
	O->SetBoolField(TEXT("done"), bPlayed); O->SetStringField(TEXT("why"), Why);
	O->SetNumberField(TEXT("game_s"), RDRunRound(LastNow - RunT0)); O->SetNumberField(TEXT("wall_s"), RDRunRound(FPlatformTime::Seconds() - StartWall));
	O->SetNumberField(TEXT("frames"), (double)Frames); O->SetNumberField(TEXT("peak_mb"), (double)(M.PeakUsedPhysical / 1048576));
	O->SetStringField(TEXT("platform"), ANSI_TO_TCHAR(FPlatformProperties::IniPlatformName())); O->SetNumberField(TEXT("dt"), FixedDt); O->SetBoolField(TEXT("graphics"), FApp::CanEverRender());
	Emit(TEXT("done"), O, true);
	// (a run that ended short of the boss was played all the same: only one that could not be is tried again)
	FPlatformMisc::RequestExitWithStatus(false, bPlayed ? 0 : 3);
}

/** each set of rooms not said yet: its rooms and hallways in tiles of the dungeon's own grid ([x0, y0, x1, y1, kind, hallway, its tiles row by row if it is no rectangle]) */
void URDRunSim::SayMaps()
{
	const ARDDungeonGenerator* G = Gen.Get(); if (!G) return;
	for (const TPair<FIntPoint, FRDSectionMap>& M : G->MapData)
	{
		if (MapsSaid.Contains(M.Key) || M.Value.Rects.Num() == 0) continue;
		MapsSaid.Add(M.Key);
		const TSharedRef<FJsonObject> O = RDRunLine(); RDRunSec(O, M.Key); O->SetNumberField(TEXT("ring"), G->TierOf(M.Key)); O->SetNumberField(TEXT("tile"), G->TileSize);
		const FVector T0 = G->TileCenter(FIntPoint::ZeroValue); O->SetStringField(TEXT("tile0"), FString::Printf(TEXT("%.0f,%.0f"), T0.X, T0.Y));
		TArray<TSharedPtr<FJsonValue>> Rs, Ds;
		for (const FRDMapRect& Q : M.Value.Rects)
		{
			TArray<TSharedPtr<FJsonValue>> V; for (const int32 N : { Q.Min.X, Q.Min.Y, Q.Max.X, Q.Max.Y }) V.Add(MakeShared<FJsonValueNumber>(N));
			V.Add(MakeShared<FJsonValueString>(ARDDungeonGenerator::KindName(Q.Kind))); V.Add(MakeShared<FJsonValueNumber>(Q.bCorridor ? 1 : 0));
			if (Q.Mask.Num() > 0) { FString Ms; Ms.Reserve(Q.Mask.Num()); for (const uint8 B : Q.Mask) Ms.AppendChar(B ? TEXT('1') : TEXT('0')); V.Add(MakeShared<FJsonValueString>(Ms)); }
			Rs.Add(MakeShared<FJsonValueArray>(V));
		}
		for (const FVector2D& P : M.Value.Doors) { Ds.Add(MakeShared<FJsonValueNumber>(FMath::RoundToDouble(P.X))); Ds.Add(MakeShared<FJsonValueNumber>(FMath::RoundToDouble(P.Y))); }
		O->SetArrayField(TEXT("rects"), Rs); O->SetArrayField(TEXT("doors"), Ds); Emit(TEXT("map"), O);
	}
}

/** mode=craft: each recipe's parts, and where this level and the towns give each thing a recipe asks for (the game's own rules asked): a chest's draw by the game's tiers, a kill, a thing
 *  broken down at the anvil, the towns' stores and stands. The wilds' and the caves' own are their tables' (SourceArt), not this level's */
void URDRunSim::SaySources()
{
	const ARDDungeonGenerator* G = Gen.Get(); TArray<FName> Asked;
	for (const FRDRecipe& Rc : G->Recipes)
	{
		const TSharedRef<FJsonObject> O = RDRunLine(); O->SetStringField(TEXT("item"), Rc.Item.ToString()); O->SetNumberField(TEXT("of_tier"), Rc.Tier); O->SetBoolField(TEXT("recipe_found"), G->IsLockedRecipe14(Rc.Item));
		TArray<TSharedPtr<FJsonValue>> Ps;
		for (const FRDRecipePart& Pt : Rc.Parts)
		{
			const TSharedRef<FJsonObject> Q = MakeShared<FJsonObject>(); Q->SetStringField(TEXT("label"), Pt.Label); Q->SetNumberField(TEXT("n"), Pt.Count);
			TArray<FString> Of; for (const FName& N : Pt.AnyOf) { Of.Add(N.ToString()); Asked.AddUnique(N); }
			RDRunStrings(Q, TEXT("any_of"), Of); Ps.Add(MakeShared<FJsonValueObject>(Q));
		}
		O->SetArrayField(TEXT("parts"), Ps); Emit(TEXT("parts"), O);
	}
	for (const FName& N : Asked)
	{
		const int32 Ix = G->FindItem(N); const TSharedRef<FJsonObject> O = RDRunLine(); O->SetStringField(TEXT("item"), N.ToString());
		if (Ix < 0) { O->SetStringField(TEXT("kind"), TEXT("no such item")); Emit(TEXT("source"), O); continue; }
		const FRDItemDef& It = G->Items[Ix]; const bool bHere = G->CaveItemAllowed16(It), bFoundOnly = G->IsLockedRecipe14(N);
		TArray<FString> Chest, Kills, Broken, Stands;
		if (bHere && !bFoundOnly && It.Weight > 0.f && It.Kind != ERDItemKind::Recipe) for (int32 T = 1; T <= G->MaxTier; ++T) if (G->ItemOfTier(It, T)) Chest.Add(FString::FromInt(T));
		for (const FRDHarvestPart& P : G->HarvestParts) if (P.Part == N) { FString Ts; for (const int32 T : P.Tiers) Ts += FString::Printf(TEXT(" %d"), T); Kills.Add(P.Family.ToString() + Ts); }
		for (const FRDBreakdown& B : G->Breakdowns) if (B.Gives.Contains(N)) Broken.Append(B.Types);
		for (int32 T = 0; T < 12; ++T) if (bHere && !bFoundOnly && G->StallSells17(T, It) && G->PriceOf(N) > 0 && !G->SeaFoods21.Contains(N)) Stands.Add(FString::FromInt(T));
		const bool bStore = bHere && !bFoundOnly && !G->SeaFoods21.Contains(N) && (It.Kind == ERDItemKind::Healing || It.Kind == ERDItemKind::Mana || It.Kind == ERDItemKind::Speed || It.Kind == ERDItemKind::Food || It.Kind == ERDItemKind::Repair || It.Kind == ERDItemKind::Torch);
		O->SetStringField(TEXT("kind"), RDRunKindName(It.Kind)); O->SetNumberField(TEXT("weight"), RDRunRound(It.Weight, 1000.0)); O->SetNumberField(TEXT("price"), G->PriceOf(N));
		RDRunStrings(O, TEXT("chest_tiers"), Chest); RDRunStrings(O, TEXT("kills"), Kills); RDRunStrings(O, TEXT("broken_down"), Broken); RDRunStrings(O, TEXT("stands"), Stands);
		O->SetNumberField(TEXT("essence"), G->Essences.Find(N) + 1); O->SetBoolField(TEXT("any_kill"), G->HarvestAny.Contains(N)); O->SetBoolField(TEXT("store"), bStore);
		O->SetBoolField(TEXT("made"), G->Recipes.ContainsByPredicate([N](const FRDRecipe& R) { return R.Item == N; })); Emit(TEXT("source"), O);
	}
}

/** where she is, a point a second while she moves, written ten seconds at a time, and where she is going */
void URDRunSim::SayTrail(double Now, const FVector& L)
{
	if (FVector::Dist2D(L, TrailAt) > 100.f) { TrailAt = L; Trail.Add(FMath::RoundToInt32(L.X)); Trail.Add(FMath::RoundToInt32(L.Y)); }
	if (Now < NextTrail || Trail.Num() == 0) return;
	NextTrail = Now + 10.0; TArray<TSharedPtr<FJsonValue>> V; for (const int32 N : Trail) V.Add(MakeShared<FJsonValueNumber>(N));
	Trail.Reset(); const TSharedRef<FJsonObject> O = RDRunLine(); O->SetArrayField(TEXT("p"), V);
	if (Goal.Kind != 0) O->SetStringField(TEXT("to"), FString::Printf(TEXT("%.0f,%.0f"), Goal.At.X, Goal.At.Y));
	Emit(TEXT("trail"), O);
}

/** a feature of the game used: said once, counted */
void URDRunSim::Feature(const TCHAR* Group, const FString& Name)
{
	if (Name.IsEmpty()) return;
	TArray<FString>& U = UsedFeatures.FindOrAdd(Group); if (U.Contains(Name)) return;
	U.Add(Name);
	const TSharedRef<FJsonObject> O = RDRunLine(); O->SetStringField(TEXT("group"), Group); O->SetStringField(TEXT("name"), Name); Emit(TEXT("feature"), O);
}

/** what the game has for this hero in this dungeon: at the end, what of it the run never used */
void URDRunSim::ListFeatures()
{
	const ARDDungeonGenerator* G = Gen.Get(); const URDCombatComponent* C = Cb.Get(); if (!G || !C) return;
	auto Has = [this](const TCHAR* Group, const FString& N) { if (!N.IsEmpty()) HasFeatures.FindOrAdd(Group).AddUnique(N); };
	for (const FRDWeaponDef& W : G->Weapons) if (!W.bSpell || W.BoltMesh) Has(TEXT("weapon"), W.WeaponType.IsEmpty() ? W.Name.ToString() : W.WeaponType);
	for (const FRDItemDef& It : G->Items)
	{
		if (It.Kind == ERDItemKind::Weapon) { if (It.WeaponFits.ContainsByPredicate([G](const FRDWeaponFit& F) { return F.Hero == G->CurrentHero; })) Has(TEXT("weapon"), It.WeaponType); }
		else if (It.Kind == ERDItemKind::Scroll) { if (const int32 Si = G->FindSpell(It.Spell); Si >= 0 && G->HeroReadsScroll(G->Spells[Si].Type)) Has(TEXT("scroll"), It.Name.ToString()); }
		else if (It.Kind == ERDItemKind::Ring) { if (It.RingKind >= ERDRingKind::Echo || G->HeroWearsRing(It.RingKind)) Has(TEXT("ring"), StaticEnum<ERDRingKind>()->GetNameStringByValue((int64)It.RingKind)); }
		else if (It.Kind == ERDItemKind::Armour) { if (G->ArmourRefusal(It, It.Name.ToString()).IsEmpty()) Has(TEXT("armour"), It.ArmourType); }
		else if (It.Kind != ERDItemKind::Component && It.Kind != ERDItemKind::Slash && It.Kind != ERDItemKind::Key) Has(TEXT("item"), RDRunKindName(It.Kind));
	}
	// (a spell she may learn has a tome: the table holds the Martial Artist's chi attacks and others' own besides)
	for (const FRDItemDef& It : G->Items) if (It.Kind == ERDItemKind::Tome) if (const int32 Si = G->FindSpell(It.Spell); Si >= 0 && G->HeroCanLearnSpell(G->Spells[Si])) Has(TEXT("spell"), G->Spells[Si].Name.ToString());
	for (const FRDWeaponDef& W : G->Weapons) if (W.bSpell && !W.BoltMesh && !W.bScroll) Has(TEXT("spell"), G->Spells.IsValidIndex(W.SpellIndex) ? G->Spells[W.SpellIndex].Name.ToString() : W.Name.ToString());
	for (const FRDSecondaryDef& D : G->Secondaries) if (D.Hero == G->CurrentHero) Has(TEXT("ability"), D.Name.ToString());
	if (G->HeroSlashes()) for (const FRDSlashDef& S : G->Slashes) Has(TEXT("slash"), S.Name.ToString());
	for (const TPair<FName, FRDSocket16>& P : G->SocketStones16) Has(TEXT("socket"), P.Key.ToString());
	for (const TCHAR* N : { TEXT("harvest"), TEXT("mend at the anvil"), TEXT("mend with a kit"), TEXT("break down"), TEXT("teleporter"), TEXT("boss's teleporter"), TEXT("bookshelf"), TEXT("prisoner freed"),
		TEXT("armory pickup"), TEXT("ward set"), TEXT("shrine"), TEXT("heal_fountain"), TEXT("speed_fountain"), TEXT("mana_fountain"), TEXT("vault"), TEXT("arena_won"), TEXT("usurper") }) Has(TEXT("deed"), N);
	if (G->HeroBlocks() || G->HeroBlocks2H()) Has(TEXT("deed"), TEXT("block"));
	if (G->HeroFindsTraps()) Has(TEXT("deed"), TEXT("trap disarmed"));
	if (G->RollClip) Has(TEXT("deed"), TEXT("roll"));
	if (G->DashClip) Has(TEXT("deed"), TEXT("dash"));
	if (const FRDHeroDef* H = G->FindHero(G->CurrentHero); G->bStealth && H && H->DexEnergy > 0.f) { Has(TEXT("deed"), TEXT("stealth")); Has(TEXT("deed"), TEXT("ambush")); }
	for (const TCHAR* N : { TEXT("Anvil"), TEXT("Alchemist"), TEXT("Librarian"), TEXT("Oven") }) Has(TEXT("station"), N);
	if (G->bForge && G->ForgeHeroes.Contains(G->CurrentHero)) Has(TEXT("station"), TEXT("Forge"));
}

void URDRunSim::EndRun(const FString& Reason)
{
	ARDDungeonGenerator* G = Gen.Get(); const URDCombatComponent* C = Cb.Get();
	if (Fight.bOn) EndFight(LastNow, C && C->IsDead());
	if (IsCampaign35()) { if (CampLegEnd35(Reason)) return; }          // (a leg's end, not the run's)
	else if (IsWildRun()) WildEnd();
	const TSharedRef<FJsonObject> O = RDRunLine();
	O->SetStringField(TEXT("reason"), Reason); O->SetStringField(TEXT("hero"), Hero.ToString()); O->SetNumberField(TEXT("seed"), Seed);
	O->SetNumberField(TEXT("minutes"), RDRunRound((LastNow - RunT0) / 60.0)); O->SetNumberField(TEXT("deaths"), AllDeaths); O->SetNumberField(TEXT("rescues"), Rescues);
	RDRunStrings(O, TEXT("bosses"), BossesDown.Array());
	RDRunTally(O, TEXT("dealt"), AllDealt); RDRunTally(O, TEXT("taken"), AllTaken);
	const TSharedRef<FJsonObject> Wp = RDRunLine();
	for (const TPair<FString, FWeaponTally>& P : AllWeapons) { const TSharedRef<FJsonObject> X = RDRunLine(); X->SetNumberField(TEXT("damage"), RDRunRound(P.Value.Damage)); X->SetNumberField(TEXT("attacks"), P.Value.Attacks); Wp->SetObjectField(P.Key, X); }
	O->SetObjectField(TEXT("weapons"), Wp);
	const TSharedRef<FJsonObject> Cr = RDRunLine(); for (const TPair<FString, int32>& P : AllCrafts) Cr->SetNumberField(P.Key, P.Value);
	O->SetObjectField(TEXT("crafts"), Cr);
	if (G)
	{
		FIntVector D, A; TArray<FString> Ts;
		for (int32 T = 1; T <= Open; ++T) if (G->GetTierTally(T, D, A)) Ts.Add(FString::Printf(TEXT("%d: rooms %d/%d, monsters %d/%d, chests %d/%d"), T, D.X, A.X, D.Y, A.Y, D.Z, A.Z));
		RDRunStrings(O, TEXT("tiers"), Ts);
		const TSharedRef<FJsonObject> St = RDRunLine();
		for (const TPair<FString, int32>& P : G->AutoplayStats) if (!P.Key.StartsWith(TEXT("tried "))) St->SetNumberField(P.Key, P.Value);
		O->SetObjectField(TEXT("autoplay"), St); O->SetStringField(TEXT("final_reward"), G->FinalReward);
	}
	const TSharedRef<FJsonObject> Us = RDRunLine(), Nv = RDRunLine();
	for (const TPair<FString, TArray<FString>>& P : UsedFeatures) RDRunStrings(Us, *P.Key, P.Value);
	for (const TPair<FString, TArray<FString>>& P : HasFeatures)
	{
		const TArray<FString>* U = UsedFeatures.Find(P.Key); TArray<FString> Left = P.Value;
		if (U) Left.RemoveAll([U](const FString& N) { return U->Contains(N); });
		if (Left.Num() > 0) RDRunStrings(Nv, *P.Key, Left);
	}
	O->SetObjectField(TEXT("used"), Us); O->SetObjectField(TEXT("never_used"), Nv);
	const TSharedRef<FJsonObject> Cm = RDRunLine(); for (const TPair<FString, int32>& P : CouldMake) Cm->SetNumberField(P.Key, P.Value);
	O->SetObjectField(TEXT("could_make"), Cm);
	if (IsCampaign35()) CampLegs35(O);
	Emit(TEXT("end"), O, true); Finish(Reason, true);
}

// ================================================================================================ the stages
void URDRunSim::Tick(float Dt)
{
	Super::Tick(Dt);
	if (bFinished) return;
	UWorld* W = GetWorld(); ++Frames;
	const double Wall = FPlatformTime::Seconds(), Now = W->GetTimeSeconds();
	if (bCampGone35) { if (!CampLeft35(Wall)) Finish(TEXT("the next level never opened"), false); return; }          // (another level is being opened)
	if (Stage < 0)
	{
		StartWall = Wall; LastNow = RunT0 = Now;
		// (a long run: the level it asked for, in the same game and the same file)
		if (GRDRunBegun && CampArrives35(W->GetMapName()))
		{
			StartWall = GRDRunWall0; if (!ReadList()) { Finish(TEXT("the run does not read"), false); return; }
			CampTake35(); Next(RDRunBoot, 1.f);
		}
		else
		{
		// (nor a level opened over and over before a run could begin: the fourth is the last)
		if (++GRDRunWorlds > 3 && !GRDRunBegun) { ReadList(); GRDRunBegun = true; GRDRunWall0 = Wall; }
		if (GRDRunBegun)
		{
			// (the level was left: said in the same file, and the game ends. Without this the next world began the run again, and the next)
			StartWall = GRDRunWall0; ReadList();
			if (OutFile.IsEmpty()) { bFinished = true; FPlatformMisc::RequestExitWithStatus(false, 4); } else Finish(FString::Printf(TEXT("the level was left: %s"), *W->GetMapName()), false);
			return;
		}
		if (!ReadList()) { if (OutFile.IsEmpty()) { bFinished = true; FPlatformMisc::RequestExitWithStatus(false, 4); } else Finish(TEXT("the run does not read"), false); return; }
		// (begun from a leg's file: this level is only where the game starts)
		if (FString Why; IsCampaign35() && CampFrom35(Why)) { GRDRunBegun = true; GRDRunWall0 = Wall; if (!Why.IsEmpty()) Finish(Why, false); return; }
		Next(RDRunBoot, 2.f);
		}
	}
	if (FixedDt > 0.f) GRDRunClock = (double)Frames * FixedDt;
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!Gen.IsValid()) if (TActorIterator<ARDDungeonGenerator> It(W); It) Gen = *It;
	ARDDungeonGenerator* G = Gen.Get();
	bCampWild35 = IsCampaign35() && G && G->bTown && G->bWild;
	Her = PC ? PC->GetPawn() : nullptr; Cb = G ? G->GetPlayerCombat() : nullptr;
	ACharacter* Ch = Cast<ACharacter>(Her.Get());
	// (posed drawn or not: her blows and bolts leave from her hands' bones)
	if (Ch) if (USkeletalMeshComponent* M = Ch->GetMesh()) M->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	if (Stage < RDRunPlay && Wall - StageWall > 300.0) { Finish(FString::Printf(TEXT("the dungeon was never ready (stage %d)"), Stage), false); return; }
	const bool bHers = G && Ch && Cb.IsValid() && Cb->GetOwner() == Ch;
	if (G && (Stage >= RDRunRestart || IsWildRun())) ShutWays();
	if (Stage >= RDRunPlay)
	{
		if (WallMinutes > 0.0 && Wall - StartWall > WallMinutes * 60.0) { if (Stage == RDRunPlay) EndRun(TEXT("not reached: wall time")); else Finish(TEXT("wall time"), false); return; }
		if (!bHers) { if (Wall - StageWall > 120.0) Finish(TEXT("she is gone"), false); return; }
		StageWall = Wall; LastNow = Now;
		if (Stage == RDRunPlay) { if (IsCampaign35() && CampTick35(Now)) {} else if (IsWildRun()) WildPlay(Now, Dt); else Play(Now, Dt); } else if (Stage == RDRunTrial) TrialMode(Now); else CraftMode(Now);
		if (!bFinished && Now >= NextNan) { NextNan = Now + 1.0; WatchNan(); }
		OwnWall += FPlatformTime::Seconds() - Wall;
		return;
	}
	const ARDSection* S0 = G ? G->GetSection(FIntPoint::ZeroValue) : nullptr;
	if (Now < Until || !bHers || G->IsCoverUp16()) return;
	if (bCampWild35) { if (!CampWildReady35()) return; }          // (back from a cave she stands in the wilds, no town loaded)
	else if (!S0 || S0->IsBuilding() || (IsWildRun() && !G->IsWildReady())) return;
	URDCombatComponent* C = Cb.Get();
	switch (Stage)
	{
	case RDRunBoot:
		if (FixedDt > 0.f) { FApp::SetFixedDeltaTime(FixedDt); FApp::SetUseFixedTimeStep(true); }
		// (nobody sees the prisoners' clothes move in a run without a picture: their cloth was most of its processor time)
		if (!FApp::CanEverRender()) if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("p.ClothPhysics"))) V->Set(0, ECVF_SetByCode);
#if DO_CHECK
		// (round 1's logs: "TVector::Rotation() ... contains NaN" once a game with no word of who asked. From here the engine's own check gives
		// the call stack with it, once a place)
		GEnsureOnNANDiagnostic = 1;
#endif
		Next(RDRunHero, 0.f); break;
	case RDRunHero:
		if (bCampLater35)
		{
			// (another level of a long run: she stands where the game put her with what she carried; the chance, the building and the settings as at the start)
			FMath::RandInit(RDRunCampSeed35()); FMath::SRandInit(RDRunCampSeed35()); R.Initialize(RDRunCampSeed35()); C->SeedSpells(RDRunCampSeed35());
			if (!ARDMonster::NextSimId) ARDMonster::NextSimId = 1;          // (begun from a save: nobody had started the count)
			G->SetFrameBudget(1e9f); if (IsWildRun()) G->WildBuildBudgetMs = 1e9f;
			G->Difficulty = FMath::Clamp(Difficulty, 0, 3); G->bKeepItemsOnDeath = bKeep; GRDRunBegun = true;
			Next(RDRunSettle, 0.5f); break;
		}
		// (begun at a whole 1024 s of the level's clock, its times being compared as floats; the numbers of chance and of the monsters from the seed)
		W->TimeSeconds = 1024.0 * (FMath::FloorToDouble(W->TimeSeconds / 1024.0) + 1.0); W->UnpausedTimeSeconds = W->TimeSeconds;
		ARDMonster::NextSimId = 1; FMath::RandInit(Seed); FMath::SRandInit(Seed); R.Initialize(Seed);
		// (every set of rooms built whole in the frame it is asked for: 6 ms of it a frame was another number of frames on each machine)
		G->SetFrameBudget(1e9f); if (IsWildRun()) G->WildBuildBudgetMs = 1e9f;          // (a chunk of the wilds made whole too)
		// (the two settings of the Gameplay page set here and never through their setters, which write the player's own file)
		G->Difficulty = FMath::Clamp(Difficulty, 0, 3); G->bKeepItemsOnDeath = bKeep;
		if (BossBand.X >= 0) G->FinalBossMinions = FIntPoint(BossBand.X, FMath::Max(BossBand.X, BossBand.Y));
		Ch->SetActorLocationAndRotation(G->GetStartRoomCenter() + FVector(0, 0, 100), FRotator::ZeroRotator, false, nullptr, ETeleportType::TeleportPhysics); PC->SetControlRotation(FRotator(-12, 0, 0));
		GRDRunBegun = true; GRDRunWall0 = StartWall;
		if (!G->SwitchHero(Hero)) { Finish(FString::Printf(TEXT("no such hero: %s"), *Hero.ToString()), false); break; }
		Next(RDRunRestart, 0.6f); break;
	case RDRunRestart:
		G->FixedSessionSeed = Seed; G->RestartPlay(Seed); C->SeedSpells(Seed); Next(RDRunSettle, 0.8f); break;
	case RDRunSettle:
		C->SetScriptedOnly(false); C->SetInventoryOpen(false); C->SetCraftingOpen(false);
		if (bCampLater35) { Next(RDRunGo, 0.3f); break; }
		if (OpenTiers > 1) G->DebugOpenTiers(OpenTiers, Mode == TEXT("run") || IsCampaign35());
		if (bFinalNow && (Mode == TEXT("run") || IsCampaign35()))
		{
			// (the biggest room but the hall she begins in)
			int32 Big = -1, Most = 0; const int32 Hall = S0->RoomAt(G->GetStartRoomCenter());
			for (int32 I = 0; I < S0->GetNumRooms(); ++I) if (I != Hall && !G->IsRoomLocked(FIntPoint::ZeroValue, I)) if (const int32 N = S0->GetRoomFreeTiles(I).Num(); N > Most) { Most = N; Big = I; }
			if (Big < 0 || !G->DebugPlaceFinalBoss(FIntPoint::ZeroValue, Big)) { Finish(TEXT("the final boss was not set"), false); break; }
		}
		for (const TPair<FName, int32>& K : Kit) C->AddItem(K.Key, K.Value);
		if (StartAt.IsSet() && !IsWildRun())
		{
			const FVector To(StartAt->X, StartAt->Y, G->GetStartRoomCenter().Z); G->GenerateSectionNow(G->WorldToSection(To));
			Ch->SetActorLocation(To + FVector(0, 0, 100), false, nullptr, ETeleportType::TeleportPhysics); Ch->GetCharacterMovement()->StopMovementImmediately();
		}
		Next(RDRunGo, 0.3f); break;
	case RDRunGo:
	{
		RunT0 = LastNow = TierT0 = Now; Open = G->GetHighestOpenTier();
		if (FString No; IsWildRun() && !IsCampaign35() && !WildBegin(No)) { Finish(No, false); break; }
		// (an open list stops the game: in a run nothing does)
		C->bInventoryPausesGame = false;
		Map = W->GetMapName();
		const TSharedRef<FJsonObject> O = RDRunLine();
		O->SetStringField(TEXT("hero"), Hero.ToString()); O->SetNumberField(TEXT("seed"), Seed); O->SetStringField(TEXT("mode"), Mode); O->SetStringField(TEXT("commit"), Commit); O->SetStringField(TEXT("map"), Map);
		O->SetStringField(TEXT("difficulty"), ARDDungeonGenerator::DifficultyName(G->Difficulty)); O->SetNumberField(TEXT("difficulty_x"), RDRunRound(G->DifficultyMul(), 100.0));
		O->SetBoolField(TEXT("keep_items"), G->bKeepItemsOnDeath); O->SetNumberField(TEXT("open_tiers"), OpenTiers); O->SetBoolField(TEXT("final_boss"), bFinalNow); O->SetNumberField(TEXT("tiers"), G->MaxTier); O->SetNumberField(TEXT("tier_share"), FMath::Max(TierShare, G->TierOpenShare));
		O->SetNumberField(TEXT("tier_minutes"), TierMinutes); O->SetNumberField(TEXT("wall_minutes"), WallMinutes); O->SetNumberField(TEXT("deaths_cap"), DeathCap); O->SetNumberField(TEXT("dt"), FixedDt);
		O->SetStringField(TEXT("boss_band"), FString::Printf(TEXT("%d-%d"), G->FinalBossMinions.X, G->FinalBossMinions.Y));
		O->SetNumberField(TEXT("max_hp"), RDRunRound(C->GetMaxHealth())); O->SetNumberField(TEXT("max_mana"), RDRunRound(C->GetMaxMana()));
		TArray<FString> Ws, Is; for (const FRDWeaponDef& X : G->Weapons) Ws.Add(X.Name.ToString()); for (const FName& N : C->CarriedOrder) Is.Add(N.ToString());
		RDRunStrings(O, TEXT("weapons"), Ws); RDRunStrings(O, TEXT("items"), Is);
		if (IsWildRun() && !IsCampaign35()) WildStart(O);
		if (!IsCampaign35() || CampStart35(O)) Emit(TEXT("start"), O, true);          // (one start a game)
		if (Mode == TEXT("map"))
		{
			// (the whole dungeon of this seed and nobody in it: every set of every tier built once, its map written)
			G->DebugOpenTiers(G->MaxTier, false); const int32 Rg = FMath::Max(G->MaxTier, 1) - 1;
			for (int32 X = -Rg; X <= Rg; ++X) for (int32 Y = -Rg; Y <= Rg; ++Y) if (!G->IsSectionGenerated(FIntPoint(X, Y))) { G->GenerateSectionNow(FIntPoint(X, Y)); SayMaps(); }
			SayMaps(); Finish(TEXT("the map is written"), true); break;
		}
		WatchThings(false); WatchCounts();
		if (Mode == TEXT("craft")) { CraftStations(); SaySources(); Next(RDRunCraft, 0.f); break; }
		if (Mode == TEXT("trial")) { TrialList(); Next(RDRunTrial, 0.f); break; }
		G->bAutoplayIgnorePlayer = true; G->StartAutoplay(0.f, false);
		G->AutoplayGoal = RDRunFar; G->AutoplayPath = { Ch->GetActorLocation() };
		ListFeatures(); if (!C->IsRunMode()) C->SetRunMode(true);
		MovedAt = Ch->GetActorLocation(); MovedT = Now; PrevDealt = C->DamageDealt; PrevAttacks = C->AttacksMade; PrevUsed = C->ItemsUsed;
		if (IsCampaign35()) CampWorld35(Now);
		Next(RDRunPlay, 0.f); break;
	}
	default: break;
	}
}

/** no way out of this level: F by the way back to the town (its spot beside the start hall's forge) opened a map the servers' package has not */
void URDRunSim::ShutWays()
{
	ARDDungeonGenerator* G = Gen.Get(); if (!G) return;
	// (out in the wilds: no save written, no dungeon entered; a cave's mouth is left alone by the pilot)
	if (IsWildRun()) { G->bAutosave = false; G->bTravelDryRun = true; return; }
	if (!G->bTownLink || G->bTown) return;
	G->CastleWayBack = FVector::ZeroVector; G->bTravelDryRun = true;          // (ReturnToTown then only says so: a boss's teleporter asks it too)
}

/** a place, a turn or a speed that is no number: said once a thing, with what it was doing */
void URDRunSim::WatchNan()
{
	auto Look = [this](const AActor* A, const FString& Name, const FString& What)
	{
		const APawn* P = Cast<APawn>(A); if (!P || NanSaid.Contains(Name)) return;
		TArray<FString> Bad;
		if (P->GetActorLocation().ContainsNaN()) Bad.Add(TEXT("place"));
		if (P->GetActorQuat().ContainsNaN()) Bad.Add(TEXT("turn"));
		if (P->GetVelocity().ContainsNaN()) Bad.Add(TEXT("speed"));
		if (P->GetLastMovementInputVector().ContainsNaN()) Bad.Add(TEXT("input"));
		if (const ACharacter* Ch = Cast<ACharacter>(P)) if (const UCharacterMovementComponent* M = Ch->GetCharacterMovement(); M && M->GetCurrentAcceleration().ContainsNaN()) Bad.Add(TEXT("acceleration"));
		if (P->GetControlRotation().ContainsNaN()) Bad.Add(TEXT("control"));
		if (Bad.Num() == 0) return;
		NanSaid.Add(Name); const TSharedRef<FJsonObject> O = RDRunLine(); O->SetStringField(TEXT("who"), Name); RDRunStrings(O, TEXT("bad"), Bad); O->SetStringField(TEXT("doing"), What); Emit(TEXT("nan"), O, true);
	};
	Look(Her.Get(), TEXT("she"), Gen->AutoplayDoing);
	for (const ARDMonster* M : Gen->GetMonsters()) if (IsValid(M)) Look(M, FString::Printf(TEXT("%s %u"), *M->MonsterName.ToString(), M->SimId), M->CombatBranch.ToString());
}

// ================================================================================================ what happened
/** what she carries now against what she carried: found things said; one gone as the count of things used rose was used */
void URDRunSim::WatchThings(bool bSay)
{
	const ARDDungeonGenerator* G = Gen.Get(); const URDCombatComponent* C = Cb.Get(); if (!G || !C) return;
	TMap<FName, int32> Have = C->Carried;
	for (const FRDWeaponDef& W : G->Weapons) if (!W.Item.IsNone() && !W.bScroll) Have.FindOrAdd(W.Item)++;
	if (bSay)
	{
		const TSharedRef<FJsonObject> Got = RDRunLine(); TMap<FName, int32> New;
		for (const TPair<FName, int32>& P : Have) if (const int32 D = P.Value - Things.FindRef(P.Key); D > 0) { Got->SetNumberField(P.Key.ToString(), D); New.Add(P.Key, D); }
		if (New.Num() > 0) { const TSharedRef<FJsonObject> O = RDRunLine(); O->SetObjectField(TEXT("got"), Got); if (IsWildRun()) WildFound(New, O); Emit(TEXT("item"), O); }
		if (C->ItemsUsed != PrevUsed)
			for (const TPair<FName, int32>& P : Things) if (P.Value > Have.FindRef(P.Key)) if (const int32 Ix = G->FindItem(P.Key); Ix >= 0 && G->Items[Ix].Kind != ERDItemKind::Component) Feature(TEXT("item"), RDRunKindName(G->Items[Ix].Kind));
	}
	PrevUsed = C->ItemsUsed; Things = MoveTemp(Have);
}

/** the counters the game keeps itself: a deed is one that rose */
void URDRunSim::WatchCounts()
{
	const ARDDungeonGenerator* G = Gen.Get(); const URDCombatComponent* C = Cb.Get(); if (!G || !C) return;
	auto Rose = [this](const TCHAR* Name, int32 V) { int32& Was = Counts.FindOrAdd(Name); if (V > Was && Stage == RDRunPlay) Feature(TEXT("deed"), Name); Was = V; };
	Rose(TEXT("roll"), C->Rolls); Rose(TEXT("dash"), C->Dashes); Rose(TEXT("stealth"), C->StealthUses); Rose(TEXT("ambush"), C->Ambushes); Rose(TEXT("block"), C->BlockedHits); Rose(TEXT("harvest"), C->HarvestsTaken);
	Rose(TEXT("mend at the anvil"), C->AnvilMends); Rose(TEXT("break down"), C->WeaponsBrokenDown + C->GearBrokenDown); Rose(TEXT("ward set"), C->WardsSet29);
	Rose(TEXT("trap disarmed"), G->TrapsDisarmed); Rose(TEXT("prisoner freed"), G->PrisonersFreed); Rose(TEXT("teleporter"), G->Teleports); Rose(TEXT("boss's teleporter"), G->BossPortUses);
	Rose(TEXT("bookshelf"), G->ShelvesSearchedCount); Rose(TEXT("armory pickup"), G->PickupsTaken);
	for (const TPair<FString, int32>& P : G->RoomUses) Rose(*P.Key, P.Value);
}

void URDRunSim::WatchFight(double Now)
{
	const ARDDungeonGenerator* G = Gen.Get(); const URDCombatComponent* C = Cb.Get(); const ARDMonster* Foe = G->AutoplayFoe.Get();
	const FVector L = Her->GetActorLocation();
	// (the weapon in the blow now, or the last one: a bolt lands after its cast has ended, an ally's blow is counted to it too)
	if (const int32 At = C->GetAttackIndex(); G->Weapons.IsValidIndex(At))
	{
		const FRDWeaponDef& W = G->Weapons[At]; LastWeapon = W.Name.ToString();
		if (C->AttacksMade > PrevAttacks)
		{
			if (W.bScroll) Feature(TEXT("scroll"), (W.Item.IsNone() ? W.Name : W.Item).ToString());
			else if (W.bSpell && !W.BoltMesh) Feature(TEXT("spell"), G->Spells.IsValidIndex(W.SpellIndex) ? G->Spells[W.SpellIndex].Name.ToString() : LastWeapon);
			else Feature(TEXT("weapon"), W.WeaponType.IsEmpty() ? LastWeapon : W.WeaponType);
			if (!W.Slash.IsNone()) Feature(TEXT("slash"), W.Slash.ToString());
		}
	}
	const float Did = C->DamageDealt - PrevDealt; const int32 Blows = C->AttacksMade - PrevAttacks;
	const bool bHurt = Now - C->LastHurtTime < 0.2, bAt = Foe && !Foe->IsDead() && FVector::Dist2D(Foe->GetActorLocation(), L) < 2600.f;
	if (!Fight.bOn && (bAt || Did > 0.f || bHurt) && !C->IsDead())
	{
		Fight = FFight(); Fight.bOn = true; Fight.T0 = Now; Fight.Hp0 = C->GetHealth(); Fight.Dealt0 = PrevDealt; Fight.Ally0 = G->AllyDealt34; Fight.Taken0 = C->DamageTaken; Fight.Kills0 = C->Kills; Fight.Att0 = PrevAttacks; Fight.Hit0 = C->HitsLanded; Fight.Took0 = C->HitsTaken;
		Fight.Sec = G->WorldToSection(L); if (const ARDSection* S = G->GetSection(Fight.Sec)) Fight.Room = S->RoomAt(L);
		BossDrunk.Reset();
	}
	if (Fight.bOn)
	{
		if (bAt || Did > 0.f || bHurt) Fight.Last = Now;
		if (bAt) { Fight.Foes.Add(Foe->GetTitle().IsEmpty() ? Foe->MonsterName.ToString() : Foe->GetTitle()); if (Foe->bBoss || Foe->bFinalBoss) Fight.bBoss = true; }
		if (Did > 0.f) { Fight.LastBlow = Now; Fight.Weapon.FindOrAdd(LastWeapon) += Did; AllWeapons.FindOrAdd(LastWeapon).Damage += Did; }
		for (const ARDDungeonGenerator::FHitText& T : G->HitTexts)
			if (T.Time > (float)LastSeen)
			{
				(T.bOnPlayer ? Fight.Taken : Fight.Dealt).FindOrAdd(RDDamageTypeName(T.Type29)) += T.Amount;
				(T.bOnPlayer ? AllTaken : AllDealt).FindOrAdd(RDDamageTypeName(T.Type29)) += T.Amount;
			}
	}
	if (Blows > 0 && !LastWeapon.IsEmpty()) AllWeapons.FindOrAdd(LastWeapon).Attacks += Blows;
	LastSeen = Now; PrevDealt = C->DamageDealt; PrevAttacks = C->AttacksMade;
	if (Fight.bOn && !C->IsDead() && Now - Fight.Last > 4.0) EndFight(Now, false);
}

void URDRunSim::EndFight(double Now, bool bFell)
{
	const URDCombatComponent* C = Cb.Get(); if (!Fight.bOn) return;
	Fight.bOn = false; if (!C) return;
	const TSharedRef<FJsonObject> O = RDRunLine(); RDRunSec(O, Fight.Sec); O->SetNumberField(TEXT("room"), Fight.Room);
	RDRunStrings(O, TEXT("foes"), Fight.Foes.Array()); O->SetBoolField(TEXT("boss"), Fight.bBoss); O->SetBoolField(TEXT("fell"), bFell);
	O->SetNumberField(TEXT("secs"), RDRunRound((bFell ? Now : Fight.Last) - Fight.T0)); O->SetNumberField(TEXT("blows"), C->AttacksMade - Fight.Att0); O->SetNumberField(TEXT("landed"), C->HitsLanded - Fight.Hit0);
	O->SetNumberField(TEXT("hits_taken"), C->HitsTaken - Fight.Took0); O->SetNumberField(TEXT("kills"), C->Kills - Fight.Kills0);
	O->SetNumberField(TEXT("dealt"), RDRunRound(C->DamageDealt - Fight.Dealt0)); O->SetNumberField(TEXT("allies_dealt"), RDRunRound(Gen.IsValid() ? Gen->AllyDealt34 - Fight.Ally0 : 0.0)); O->SetNumberField(TEXT("taken"), RDRunRound(C->DamageTaken - Fight.Taken0));
	O->SetNumberField(TEXT("hp_before"), RDRunRound(Fight.Hp0)); O->SetNumberField(TEXT("hp_after"), RDRunRound(C->GetHealth())); O->SetNumberField(TEXT("max_hp"), RDRunRound(C->GetMaxHealth()));
	RDRunTally(O, TEXT("dealt_by_type"), Fight.Dealt); RDRunTally(O, TEXT("taken_by_type"), Fight.Taken); RDRunTally(O, TEXT("by_weapon"), Fight.Weapon);
	Emit(TEXT("fight"), O);
}

/** her death, her coming back */
void URDRunSim::WatchDeath(double Now, const FVector& L, FIntPoint Sc)
{
	ARDDungeonGenerator* G = Gen.Get(); URDCombatComponent* C = Cb.Get();
	if (C->IsDead() && !bWasDead)
	{
		EndFight(Now, true);
		++AllDeaths; ++TierDeaths;
		const TSharedRef<FJsonObject> O = RDRunLine(); RDRunSec(O, Sc);
		const ARDMonster* By = nullptr; float Bd = 3000.f;
		for (const ARDMonster* M : G->GetMonsters()) if (IsValid(M) && !M->IsDead() && !M->IsAlly() && M->IsAggro()) if (const float D = FVector::Dist2D(M->GetActorLocation(), L); D < Bd) { Bd = D; By = M; }
		O->SetStringField(TEXT("near"), By ? By->MonsterName.ToString() : TEXT("")); O->SetNumberField(TEXT("in_tier"), TierDeaths); O->SetNumberField(TEXT("all"), AllDeaths);
		RDRunStrings(O, TEXT("foes"), Fight.Foes.Array()); O->SetBoolField(TEXT("boss"), Fight.bBoss);
		int32 Lies = 0; for (const ARDLootPile* P : G->LootPiles) if (IsValid(P) && P->bHers) Lies += P->GetNumThings();
		O->SetNumberField(TEXT("dropped"), Lies); Emit(TEXT("death"), O, true);
		if (!BossFought.IsEmpty() && Fight.bBoss) { const int32 N = ++BossDeaths.FindOrAdd(BossFought); if (N % 3 == 0 && !G->bFinalBossPlaced) Aside.Add(BossFought, { Now + 1800.0, N }); }
		// (the Warrior of seed 3 went back to her things and died of the same three forty times: after every third death in a set it is left for half an hour, her things in it too)
		if (const int32 N = ++SetDeaths.FindOrAdd(Sc); N % 3 == 0)
		{
			Aside.Add(FString::Printf(TEXT("set:%d,%d"), Sc.X, Sc.Y), { Now + 1800.0, N / 3 }); Aside.Add(TEXT("pile"), { Now + 1800.0, N / 3 });
			const TSharedRef<FJsonObject> A = RDRunLine(); RDRunSec(A, Sc); A->SetNumberField(TEXT("deaths"), N); Emit(TEXT("leaves"), A, true);
		}
		NoWear.Reset(); BlockUntil = 0.0;
	}
	if (!C->IsDead() && bWasDead) { Goal = FGoal(); bRepath = true; MovedAt = L; MovedT = Now; NextGoal = 0.0; NextUpkeep = Now + 1.0; if (!C->IsRunMode()) C->SetRunMode(true); C->SetScriptedOnly(false); WatchThings(false); }
	bWasDead = C->IsDead();
}

void URDRunSim::Watch(double Now)
{
	ARDDungeonGenerator* G = Gen.Get(); URDCombatComponent* C = Cb.Get(); const FVector L = Her->GetActorLocation(); const FIntPoint Sc = G->WorldToSection(L);
	WatchFight(Now);
	WatchDeath(Now, L, Sc);
	// ---- rooms as she comes into them
	if (const ARDSection* S = G->GetSection(Sc))
		if (const int32 Rm = S->RoomAt(L); Rm >= 0 && !RoomsIn.Contains(FIntVector(Sc.X, Sc.Y, Rm)))
		{
			RoomsIn.Add(FIntVector(Sc.X, Sc.Y, Rm));
			if (S->GetRoomKindEnum(Rm) != ERDRoomKind::Junction) { const TSharedRef<FJsonObject> O = RDRunLine(); RDRunSec(O, Sc); O->SetNumberField(TEXT("room"), Rm); O->SetStringField(TEXT("kind"), S->GetRoomKind(Rm)); O->SetNumberField(TEXT("ring"), G->TierOf(Sc)); Emit(TEXT("room"), O); }
		}
	if (Now >= NextHalf && !bCrafting) { NextHalf = Now + 0.5; if (!C->IsDead()) WatchThings(true); WatchCounts(); }
	if (Now < NextSecond) return;
	NextSecond = Now + 1.0;
	SayMaps(); SayTrail(Now, L);
	// ---- her pile taken up
	int32 Piles = 0; for (const ARDLootPile* P : G->LootPiles) if (IsValid(P) && P->bHers) ++Piles;
	if (Piles < HerPiles) { const TSharedRef<FJsonObject> O = RDRunLine(); RDRunSec(O, Sc); O->SetNumberField(TEXT("left"), Piles); Emit(TEXT("pile"), O, true); NoWear.Reset(); }
	HerPiles = Piles;
	// ---- the bosses
	for (const ARDDungeonGenerator::FEncounter& E : G->Encounters)
	{
		if (!(E.bBoss || E.bThrone) || E.Dead.Num() == 0 || !E.Dead[0]) continue;
		const FString Key = ARDDungeonGenerator::EncKey22(E); if (BossesDown.Contains(Key)) continue;
		BossesDown.Add(Key);
		const TSharedRef<FJsonObject> O = RDRunLine(); O->SetStringField(TEXT("name"), G->Monsters.IsValidIndex(E.Kinds.Num() > 0 ? E.Kinds[0] : -1) ? G->Monsters[E.Kinds[0]].Name.ToString() : E.Label);
		O->SetStringField(TEXT("what"), E.bFinal ? TEXT("final") : E.bThrone ? TEXT("usurper") : TEXT("tier")); O->SetNumberField(TEXT("of_tier"), E.Tier); O->SetNumberField(TEXT("deaths_to_it"), BossDeaths.FindRef(TEXT("boss:") + Key)); RDRunSec(O, E.Section);
		Emit(TEXT("boss"), O, true);
	}
	// ---- the tiers
	const int32 Top = G->GetHighestOpenTier();
	if (Top > Open)
	{
		const TSharedRef<FJsonObject> O = RDRunLine(); O->SetNumberField(TEXT("opened"), Top); O->SetNumberField(TEXT("minutes"), RDRunRound((Now - TierT0) / 60.0)); O->SetNumberField(TEXT("deaths"), TierDeaths); O->SetNumberField(TEXT("rescues"), TierRescues);
		FIntVector D, A; if (G->GetTierTally(Open, D, A)) O->SetStringField(TEXT("done"), FString::Printf(TEXT("rooms %d/%d, monsters %d/%d, chests %d/%d"), D.X, A.X, D.Y, A.Y, D.Z, A.Z));
		O->SetNumberField(TEXT("max_hp"), RDRunRound(C->GetMaxHealth())); Open = Top; Emit(TEXT("tier"), O, true);
		TierT0 = Now; TierDeaths = TierRescues = 0; Rounds = 0; Aside.Reset(); NextGoal = 0.0;
	}
	if (G->bFinalBossPlaced && !bBossSaid)
	{
		// (the last tier's share done: he has minutes and deaths of his own)
		bBossSaid = true;
		const TSharedRef<FJsonObject> O = RDRunLine(); O->SetStringField(TEXT("what"), TEXT("final boss waits")); O->SetNumberField(TEXT("minutes"), RDRunRound((Now - TierT0) / 60.0)); O->SetNumberField(TEXT("deaths"), TierDeaths); O->SetStringField(TEXT("state"), G->GetFinalBossState());
		Emit(TEXT("tier"), O, true); TierT0 = Now; TierDeaths = TierRescues = 0; Aside.Reset(); NextGoal = 0.0;
	}
	// ---- what she could make now, were she at its station: the first tier of each (she makes less: autoplay stops at few of them)
	if (Now >= NextCould)
	{
		NextCould = Now + 5.0;
		for (const FRDRecipe& Rc : G->Recipes)
			if (const FString N = Rc.Item.ToString(); !CouldMake.Contains(N) && !Rc.Parts.ContainsByPredicate([C](const FRDRecipePart& Pt) { return C->PartHave(Pt) < Pt.Count; }) && G->RecipeRefusal(Rc).IsEmpty()) CouldMake.Add(N, Open);
	}
	if (Now >= NextAt)
	{
		NextAt = Now + 60.0;
		const TSharedRef<FJsonObject> O = RDRunLine(); RDRunSec(O, Sc); O->SetNumberField(TEXT("hp"), RDRunRound(C->GetHealth() / FMath::Max(C->GetMaxHealth(), 1.f), 100.0)); O->SetNumberField(TEXT("deaths"), AllDeaths);
		FIntVector D, A; if (G->GetTierTally(Open, D, A)) O->SetStringField(TEXT("done"), FString::Printf(TEXT("%d/%d %d/%d %d/%d"), D.X, A.X, D.Y, A.Y, D.Z, A.Z));
		O->SetStringField(TEXT("goal"), FString::Printf(TEXT("%s %s"), RDRunGoalNames[Goal.Kind], *Goal.Key)); O->SetStringField(TEXT("doing"), G->AutoplayDoing); O->SetNumberField(TEXT("wall_s"), RDRunRound(FPlatformTime::Seconds() - StartWall));
		// (what a step costs and what there is to pay for: the pilot's own part of the wall's clock, so far; actors, sets and monsters standing)
		int32 Sets = 0, Mons = 0; for (TActorIterator<ARDSection> It(GetWorld()); It; ++It) ++Sets;
		for (TActorIterator<ARDMonster> It(GetWorld()); It; ++It) ++Mons;
		O->SetNumberField(TEXT("pilot_s"), RDRunRound(OwnWall)); O->SetNumberField(TEXT("actors"), GetWorld()->GetActorCount()); O->SetNumberField(TEXT("sets"), Sets); O->SetNumberField(TEXT("monsters"), Mons);
		Emit(TEXT("at"), O);
	}
	// ---- the run's end
	if (IsCampaign35()) CampEnds35(Now);
	else if (G->bFinalBossSlain) EndRun(TEXT("won"));
	else if (Open > TopTier) EndRun(FString::Printf(TEXT("tier %d done"), TopTier));
	else if (TierDeaths >= DeathCap) EndRun(TEXT("not reached: deaths"));
	else if (TierMinutes > 0.0 && Now - TierT0 > TierMinutes * 60.0) EndRun(TEXT("not reached: tier time"));
}

// ================================================================================================ the pilot
bool URDRunSim::FoeNear(float Reach) const
{
	const FVector L = Her->GetActorLocation();
	for (const ARDMonster* M : Gen->GetMonsters()) if (IsValid(M) && !M->IsDead() && !M->IsAlly() && !M->bCaged && M->IsAggro() && FVector::Dist2D(M->GetActorLocation(), L) < Reach && FMath::Abs(M->GetActorLocation().Z - L.Z) < 300.f) return true;
	return false;
}

void URDRunSim::Play(double Now, float Dt)
{
	ARDDungeonGenerator* G = Gen.Get(); URDCombatComponent* C = Cb.Get();
	Watch(Now);
	if (bFinished) return;
	C->bInventoryPausesGame = false;
	if (C->IsDead()) { if (bCrafting) { bCrafting = false; } G->bAutoplay = true; HoldUntil = 0.0; return; }
	if (bCrafting) { CraftTick(Now); return; }
	// (a trap being disarmed: she stands still for it, or it is broken off)
	if (HoldUntil > 0.0) { if (Now < HoldUntil && !FoeNear(500.f)) { MovedT = Now; return; } HoldUntil = 0.0; G->bAutoplay = true; bRepath = true; }
	if (!G->bAutoplay) { G->bAutoplayIgnorePlayer = true; G->StartAutoplay(0.f, false); G->AutoplayGoal = RDRunFar; bRepath = true; }
	if (BlockUntil > 0.0 && (Now >= BlockUntil || !C->IsBlocking())) { C->SetBlocking(false); C->SetScriptedOnly(false); BlockUntil = 0.0; }
	const bool bFoe = G->AutoplayFoe.IsValid() && !G->AutoplayFoe->IsDead();
	if (bFoe) { if (Now >= NextAid) { NextAid = Now + 0.25; Aids(Now); } }
	else if (Now >= NextUpkeep && !C->IsAttacking() && !C->IsRolling()) { NextUpkeep = Now + 1.0; Upkeep(Now); }
	Steer(Now, Dt);
}

// ------------------------------------------------------------------------------------------------ what she wears, reads, mends
void URDRunSim::Upkeep(double Now)
{
	ARDDungeonGenerator* G = Gen.Get(); URDCombatComponent* C = Cb.Get(); const FVector L = Her->GetActorLocation();
	auto ItemOf = [G](FName N) -> const FRDItemDef* { const int32 Ix = G->FindItem(N); return Ix >= 0 ? &G->Items[Ix] : nullptr; };
	const TArray<FName> Mine = C->CarriedOrder;
	// ---- the best armour, shield and ring of each kind
	FName BestA, BestS; float BestAv = -1.f, BestSv = -1.f; TMap<uint8, TPair<FName, float>> BestR;
	for (const FName& N : Mine)
	{
		const FRDItemDef* It = ItemOf(N); if (!It || C->GetItemCount(N) <= 0) continue;
		// (autoplay puts on each set it finds, in the table's order, and keeps the last: told it has tried them all)
		if (It->Kind == ERDItemKind::Armour) G->AutoplayStats.FindOrAdd(FString(TEXT("tried ")) + N.ToString());
		if (NoWear.Contains(N)) continue;
		if (It->Kind == ERDItemKind::Armour) { if (It->Amount > BestAv && (It->Durability <= 0.f || C->GetArmourWear(N) > 0.f) && G->ArmourRefusal(*It, N.ToString()).IsEmpty()) { BestAv = It->Amount; BestA = N; } }
		else if (It->Kind == ERDItemKind::Shield) { if (It->Amount > BestSv && (It->Durability <= 0.f || C->GetShieldWear(N) > 0.f)) { BestSv = It->Amount; BestS = N; } }
		else if (It->Kind == ERDItemKind::Ring)
		{
			// (a charm with a price is a player's bet, not a rule's: left off)
			if (const FRDCharm16* Cm = G->Charms16.Find(N); Cm && !Cm->Cost.IsNone()) continue;
			if (It->RingKind < ERDRingKind::Echo && !G->HeroWearsRing(It->RingKind)) continue;
			TPair<FName, float>& B = BestR.FindOrAdd((uint8)It->RingKind, { NAME_None, -1.f }); if (It->Amount > B.Value) B = { N, It->Amount };
		}
	}
	auto Say = [this, C](const TCHAR* What, FName N) { const TSharedRef<FJsonObject> O = RDRunLine(); O->SetStringField(TEXT("does"), What); O->SetStringField(TEXT("item"), N.ToString()); O->SetStringField(TEXT("says"), C->Message); Emit(TEXT("gear"), O); };
	if (!BestA.IsNone() && C->GetWornArmour() != BestA) { if (C->WearArmour(BestA)) { Feature(TEXT("armour"), ItemOf(BestA)->ArmourType); Say(TEXT("wears"), BestA); } else NoWear.Add(BestA); }
	if (!BestS.IsNone() && C->GetWornShield() != BestS) { if (C->WearShield(BestS)) { Feature(TEXT("item"), TEXT("Shield")); Say(TEXT("wears"), BestS); } else NoWear.Add(BestS); }
	for (const TPair<uint8, TPair<FName, float>>& P : BestR)
		if (!P.Value.Key.IsNone() && C->GetWornRing((ERDRingKind)P.Key) != P.Value.Key)
		{ if (C->WearRing(P.Value.Key)) { Feature(TEXT("ring"), StaticEnum<ERDRingKind>()->GetNameStringByValue(P.Key)); Say(TEXT("wears"), P.Value.Key); } else NoWear.Add(P.Value.Key); }
	// ---- what is read, set or put on once, one a second as a player would
	for (const FName& N : Mine)
	{
		const FRDItemDef* It = ItemOf(N); if (!It || C->GetItemCount(N) <= 0) continue;
		if (G->SocketStones16.Contains(N))
		{
			const FName Hand = C->HandGear16(), Worn = C->GetWornArmour();
			if (((!Hand.IsNone() && !C->Sockets16.Contains(Hand)) || (!Worn.IsNone() && !C->Sockets16.Contains(Worn))) && C->SetSocket16(N)) { Feature(TEXT("socket"), N.ToString()); Say(TEXT("sets"), N); return; }
			continue;
		}
		if (G->WardFamily29(N) >= 0) { if (!NoWear.Contains(N)) { if (C->SetWard29(N)) { Say(TEXT("sets"), N); return; } NoWear.Add(N); } continue; }
		if (It->Kind == ERDItemKind::Slash && G->HeroSlashes())
		{
			// (on her hardest blade without one; else in place of a lesser one)
			const int32 Si = G->FindSlash(N); int32 On = -1; float Bd = -1.f;
			for (int32 I = 0; I < G->Weapons.Num(); ++I)
			{
				const FRDWeaponDef& W = G->Weapons[I]; if (W.bAlongside || W.bScroll || W.bSpell || W.Slash == N) continue;
				const int32 Old = W.Slash.IsNone() ? -1 : G->FindSlash(W.Slash); if (Old >= 0 && Si >= 0 && G->Slashes[Old].Tier >= G->Slashes[Si].Tier) continue;
				if (W.Damage > Bd) { Bd = W.Damage; On = I; }
			}
			if (On >= 0 && C->ApplySlash(N, On)) { Say(TEXT("sets"), N); return; }
		}
		if ((It->Kind == ERDItemKind::Recipe || It->Kind == ERDItemKind::Book || It->Kind == ERDItemKind::Tome) && !ReadOnce.Contains(N)) { ReadOnce.Add(N); if (C->UseItem(N)) { Feature(TEXT("item"), RDRunKindName(It->Kind)); Say(TEXT("reads"), N); return; } }
		if ((It->Kind == ERDItemKind::Torch || It->Kind == ERDItemKind::Light) && C->GetWornShield().IsNone() && !C->IsTorchHeld() && !NoWear.Contains(N))
		{ NoWear.Add(N); if (C->UseItem(N)) { Feature(TEXT("item"), RDRunKindName(It->Kind)); Say(TEXT("holds"), N); return; } }
	}
	// ---- an Angel Token: the ability of hers with the lowest rank
	if (!G->AngelTokenItem.IsNone() && C->GetItemCount(G->AngelTokenItem) > 0 && Now >= NextToken)
	{
		NextToken = Now + 10.0;
		TArray<const FRDSecondaryDef*> Ds; for (const FRDSecondaryDef& D : G->Secondaries) if (D.Hero == G->CurrentHero && D.Slot == 0) Ds.Add(&D);
		Ds.StableSort([C](const FRDSecondaryDef& A, const FRDSecondaryDef& B) { return C->GetSecondaryRank(A.Name) < C->GetSecondaryRank(B.Name); });
		for (const FRDSecondaryDef* D : Ds)
		{
			FName Sp;
			if (D->bChoosesSpell && C->GetSecondaryRank(D->Name) == 0)
			{
				float Bd = -1.f;
				for (const FRDWeaponDef& W : G->Weapons)
					if (W.bSpell && !W.bScroll && !W.BoltMesh && G->Spells.IsValidIndex(W.SpellIndex))
					{
						bool bTaken = false; for (const TPair<FName, FName>& B : C->BoostSpells) if (B.Value == G->Spells[W.SpellIndex].Name) bTaken = true;
						if (!bTaken && W.Damage > Bd) { Bd = W.Damage; Sp = G->Spells[W.SpellIndex].Name; }
					}
				if (Sp.IsNone()) continue;
			}
			if (C->RankUpSecondary(D->Name, Sp)) { Feature(TEXT("item"), TEXT("Token")); if (D->Kind == ERDSecondaryKind::Passive) Feature(TEXT("ability"), D->Name.ToString()); Say(TEXT("raises"), D->Name); return; }
		}
	}
	Mend();
	// ---- a trap she has seen, for a hero who disarms them
	if (G->HeroFindsTraps() && !FoeNear(900.f))
		if (const FIntPoint Sc = G->WorldToSection(L); const ARDSection* S = G->GetSection(Sc))
			for (int32 I = 0; I < S->TrapList.Num(); ++I)
			{
				const ARDSection::FTrapInst& T = S->TrapList[I]; const FString Key = FString::Printf(TEXT("%d,%d:%d"), Sc.X, Sc.Y, I);
				if (T.State != 0 || !T.bSeen || FVector::Dist2D(T.At, L) > 260.f || TrapsTried.Contains(Key)) continue;
				TrapsTried.Add(Key);
				if (G->BeginDisarmNear(L)) { G->bAutoplay = false; HoldUntil = Now + G->DisarmSeconds + 0.3; if (ACharacter* Ch = Cast<ACharacter>(Her.Get())) Ch->GetCharacterMovement()->StopMovementImmediately(); return; }
			}
}

/** what is worn under two fifths mended with a kit she carries */
void URDRunSim::Mend()
{
	ARDDungeonGenerator* G = Gen.Get(); URDCombatComponent* C = Cb.Get(); bool bNeeds = false;
	if (const FName A = C->GetWornArmour(); !A.IsNone() && C->GetArmourDurability(A) > 0.f && C->GetArmourWear(A) < C->GetArmourDurability(A) * 0.4f) bNeeds = true;
	for (int32 I = 0; I < G->Weapons.Num() && !bNeeds; ++I) if (!G->Weapons[I].bScroll && G->Weapons[I].Durability > 0.f && C->GetWeaponWear(I) < G->Weapons[I].Durability * 0.4f) bNeeds = true;
	if (!bNeeds) return;
	const TArray<FName> Mine = C->CarriedOrder;
	for (const FName& N : Mine)
	{
		const int32 Ix = G->FindItem(N); if (Ix < 0 || G->Items[Ix].Kind != ERDItemKind::Repair || C->GetItemCount(N) <= 0 || !C->BeginRepair(N)) continue;
		// ("armour|name|left|full|after", "weapon|index|name|left|full|after")
		const TArray<FString> L = C->GetRepairLines(); int32 Pick = -1; float Low = 0.4f;
		for (int32 I = 0; I < L.Num(); ++I)
		{
			TArray<FString> P; L[I].ParseIntoArray(P, TEXT("|"), false); const int32 At = P[0] == TEXT("weapon") ? 3 : 2; if (P.Num() < At + 2) continue;
			if (P[0] != TEXT("weapon") && FName(*P[1]) != C->GetWornArmour() && FName(*P[1]) != C->GetWornShield()) continue;
			const float Full = FCString::Atof(*P[At + 1]), Share = Full > 0.f ? FCString::Atof(*P[At]) / Full : 1.f; if (Share < Low) { Low = Share; Pick = I; }
		}
		if (Pick >= 0 && C->RepairEntry(Pick)) { Feature(TEXT("deed"), TEXT("mend with a kit")); Feature(TEXT("item"), TEXT("Repair")); const TSharedRef<FJsonObject> O = RDRunLine(); O->SetStringField(TEXT("does"), TEXT("mends")); O->SetStringField(TEXT("item"), N.ToString()); O->SetStringField(TEXT("says"), C->Message); Emit(TEXT("gear"), O); return; }
		C->CancelRepair();
	}
}

// ------------------------------------------------------------------------------------------------ in a fight
void URDRunSim::Aids(double Now)
{
	ARDDungeonGenerator* G = Gen.Get(); URDCombatComponent* C = Cb.Get(); ARDMonster* Foe = G->AutoplayFoe.Get(); if (!Foe) return;
	const FVector L = Her->GetActorLocation(); const float Dist = FVector::Dist2D(Foe->GetActorLocation(), L), Hp = C->GetHealth() / FMath::Max(C->GetMaxHealth(), 1.f);
	const bool bBoss = Foe->bBoss || Foe->bFinalBoss, bFree = !C->IsAttacking() && !C->IsRolling() && !C->IsBlocking();
	// ---- a boss: what wards her drunk first, each kind once a fight
	if (bBoss)
	{
		const TArray<FName> Mine = C->CarriedOrder;
		for (const FName& N : Mine)
		{
			const int32 Ix = G->FindItem(N); if (C->GetItemCount(N) <= 0 || BossDrunk.Contains(N)) continue;
			const bool bWard = G->PotionFamily29(N) >= 0, bBuff = Ix >= 0 && !G->Items[Ix].BuffKind.IsNone() && (G->Items[Ix].Kind == ERDItemKind::Healing || G->Items[Ix].Kind == ERDItemKind::Food || G->Items[Ix].Kind == ERDItemKind::Mana || G->Items[Ix].Kind == ERDItemKind::Speed);
			if (!bWard && !bBuff) continue;
			BossDrunk.Add(N); if (C->UseItem(N)) { Feature(TEXT("item"), bWard ? TEXT("Resist29") : *RDRunKindName(G->Items[Ix].Kind)); return; }
		}
	}
	// ---- the block: about every other blow that comes at her while she is not in one of her own
	if (bFree && Now >= NextBlock && C->CanBlockNow24() && Foe->IsAttacking() && Dist < 300.f)
	{
		NextBlock = Now + 2.0;
		if (R.FRand() < 0.5f)
		{
			// (the keys are read every frame and nobody holds one: they are left out while she blocks; autoplay's next blow waits)
			C->SetScriptedOnly(true); C->SetBlocking(true);
			if (C->IsBlocking()) { BlockUntil = Now + 0.8; G->AutoplayNextAct = FMath::Max(G->AutoplayNextAct, (float)BlockUntil); return; }
			C->SetScriptedOnly(false);
		}
	}
	// ---- her abilities and the Rogue's arts, the one she has used least first
	if (bFree && Now >= NextSecondary)
	{
		NextSecondary = Now + 1.0;
		TArray<const FRDSecondaryDef*> Ds;
		for (const FRDSecondaryDef& D : G->Secondaries)
		{
			if (D.Hero != G->CurrentHero || D.Kind == ERDSecondaryKind::Passive || C->GetSecondaryRank(D.Name) <= 0 || C->GetSecondaryCooldownLeft(D.Name) > 0.f) continue;
			if (D.Kind == ERDSecondaryKind::Toggle ? C->bManaBlade : Dist > FMath::Max(D.Reach, 400.f)) continue;
			Ds.Add(&D);
		}
		Ds.StableSort([this](const FRDSecondaryDef& A, const FRDSecondaryDef& B) { return Counts.FindRef(TEXT("@") + A.Name.ToString()) < Counts.FindRef(TEXT("@") + B.Name.ToString()); });
		for (const FRDSecondaryDef* D : Ds)
			if (C->UseSecondary(D->Name)) { Counts.FindOrAdd(TEXT("@") + D->Name.ToString())++; Feature(TEXT("ability"), D->Name.ToString()); NextSecondary = Now + 3.0; return; }
	}
	// ---- a scroll: against a boss, when she is hurt, else now and then
	if (bFree && Now >= NextScroll && Dist < 1200.f)
	{
		NextScroll = Now + 3.0;
		if (bBoss || Hp < 0.5f || R.FRand() < 0.15f)
		{
			const TArray<FName> Mine = C->CarriedOrder;
			for (const FName& N : Mine)
			{
				const int32 Ix = G->FindItem(N); if (Ix < 0 || G->Items[Ix].Kind != ERDItemKind::Scroll || C->GetItemCount(N) <= 0) continue;
				const int32 Si = G->FindSpell(G->Items[Ix].Spell); if (Si < 0 || !G->HeroReadsScroll(G->Spells[Si].Type)) continue;
				if (C->ReadScroll(N)) { Feature(TEXT("scroll"), N.ToString()); Feature(TEXT("item"), TEXT("Scroll")); NextScroll = Now + 8.0; return; }
			}
		}
	}
}

// ------------------------------------------------------------------------------------------------ where she goes
bool URDRunSim::IsAside(const FString& Key, double Now) const { const FAside* A = Aside.Find(Key); return A && A->Until > Now; }

/** a goal given up: Why (none: it was reached), left alone for a while, longer each time */
void URDRunSim::Drop(double Now, const TCHAR* Why, double AsideFor)
{
	if (Goal.Kind != RDGoNone && Why)
	{
		FAside& A = Aside.FindOrAdd(Goal.Key); ++A.Times; A.Until = Now + AsideFor * FMath::Min(A.Times, 5);
		const TSharedRef<FJsonObject> O = RDRunLine(); O->SetStringField(TEXT("goal"), RDRunGoalNames[Goal.Kind]); O->SetStringField(TEXT("key"), Goal.Key); O->SetStringField(TEXT("why"), Why); O->SetNumberField(TEXT("times"), A.Times); O->SetStringField(TEXT("where"), FString::Printf(TEXT("%.0f,%.0f,%.0f"), Goal.At.X, Goal.At.Y, Goal.At.Z)); Emit(TEXT("aside"), O);
	}
	Goal = FGoal(); NextGoal = 0.0; bRepath = true;
}

/** what a tier still lacks to its share: rooms, monsters, chests */
bool URDRunSim::Lacks(int32 Tier, FIntVector& Need) const
{
	FIntVector D, A; if (!Gen->GetTierTally(Tier, D, A)) { Need = FIntVector(1, 1, 1); return true; }          // (its sets are still being counted)
	const float Sh = FMath::Max(TierShare, Gen->TierOpenShare);
	auto Left = [Sh](int32 Dn, int32 Al) { return FMath::Max(0, FMath::CeilToInt(Al * Sh - 1e-3f) - Dn); };
	Need = FIntVector(Left(D.X, A.X), Left(D.Y, A.Y), Left(D.Z, A.Z));
	return Need.X > 0 || Need.Y > 0 || Need.Z > 0;
}

/** how much a set of rooms still holds of what is lacking (0 to 1, the fullest of the three) */
float URDRunSim::SectionLeft(FIntPoint Sec, const FIntVector& Need) const
{
	FRDSectionProgress P; if (!Gen->GetSectionProgress(Sec, P)) return 1.f;
	float Most = 0.f; auto One = [&Most](int32 N, int32 Dn, int32 Al) { if (N > 0 && Al > 0) Most = FMath::Max(Most, 1.f - (float)Dn / Al); };
	One(Need.X, P.RoomsExplored, P.Rooms); One(Need.Y, P.Killed.Num(), P.Monsters); One(Need.Z, P.ChestsLooted, P.Chests.Num());
	return P.Rooms <= 0 ? 1.f : Most;
}

FName URDRunSim::TeleportRing() const
{
	for (const FName& N : Cb->CarriedOrder) if (const int32 Ix = Gen->FindItem(N); Ix >= 0 && Gen->Items[Ix].Kind == ERDItemKind::Teleport && Cb->GetItemCount(N) > 0) return N;
	return NAME_None;
}

/** sets to walk through by the first tier's teleporter (with a tier's ring in her pack she is there at once); 99: no way by it */
int32 URDRunSim::PadWay(double Now, FIntPoint From, FIntPoint Want, int32& OutTier) const
{
	OutTier = 0; int32 Best = 99;
	// (a teleporter took her here a while ago: what is near is done first. With a tier's ring every set is as near as its pad, and she went to and fro between two of them each frame)
	if (IsAside(TEXT("pad"), Now)) return 99;
	for (const int32 T : Gen->GetPadDestinations())
	{
		// (a slain boss's teleporter is a place, not a tier's pad)
		const FIntPoint* P = Gen->PadSections.Find(T); const FVector* B = T >= ARDDungeonGenerator::BossPad24 ? Gen->BossPorts.Find(T - ARDDungeonGenerator::BossPad24) : nullptr;
		if (!P && !B) continue;
		if (const int32 D = RDRunSteps(B ? Gen->WorldToSection(*B) : *P, Want); D < Best) { Best = D; OutTier = T; }
	}
	return OutTier > 0 ? Best + (TeleportRing().IsNone() ? RDRunSteps(From, FIntPoint::ZeroValue) : 0) : 99;
}

/** why there is no way from her to a goal: the two places, and how much of the set she can walk to, with the blocked tiles beside it */
static FString RDRunWhyNoWay(const ARDSection* S, float Tile, const FVector& L, const FVector& To)
{
	auto At = [Tile](const FIntPoint& T) { return FVector((T.X + 0.5f) * Tile, (T.Y + 0.5f) * Tile, 0.f); };
	auto Of = [Tile](const FVector& P) { return FIntPoint(FMath::FloorToInt(P.X / Tile), FMath::FloorToInt(P.Y / Tile)); };
	auto Say = [&](const FVector& P) { const FIntPoint T = Of(P); return FString::Printf(TEXT("%d,%d room %d walkable %d"), T.X, T.Y, S->RoomAt(P), S->IsWalkableAt27(P) ? 1 : 0); };
	TSet<FIntPoint> Got; TSet<int32> Os; TArray<FIntPoint> Q; FString Bl, Ow; int32 Nr = 0, Nb = 0;
	FVector From = L; if (!S->IsWalkableAt27(L)) for (const FVector& X : S->GetRoomFreeTiles(S->RoomAt(L))) if (From == L || FVector::DistSquared2D(X, L) < FVector::DistSquared2D(From, L)) From = X;
	Q.Add(Of(From)); Got.Add(Q[0]);
	for (int32 H = 0; H < Q.Num() && H < 20000; ++H)
	{
		++Nr; Os.Add(S->RoomAt(At(Q[H])));
		for (const FIntPoint D : { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) })
		{
			const FIntPoint T = Q[H] + D; const FVector P = At(T); const int32 O = S->RoomAt(P); if (O < 0 || Got.Contains(T)) continue;
			Got.Add(T); if (S->IsWalkableAt27(P)) Q.Add(T); else if (++Nb <= 14) Bl += FString::Printf(TEXT(" %d,%d/%d"), T.X, T.Y, O);
		}
	}
	for (const int32 O : Os) Ow += FString::Printf(TEXT(" %d"), O);
	return FString::Printf(TEXT("from %s; to %s; %d tiles to walk, rooms%s; %d blocked beside them:%s"), *Say(L), *Say(To), Nr, *Ow, Nb, *Bl);
}

/** the way to a goal over the set's tiles, then straight on to what stands off a tile; false: none */
bool URDRunSim::PathTo(ARDSection* S, const FVector& L, const FGoal& Gl, TArray<FVector>& Out) const
{
	Out.Reset(); if (!S) return false;
	const FVector To = Gl.At;
	if (FVector::Dist2D(L, To) < 250.f && FMath::Abs(L.Z - To.Z) < 250.f && (Gl.Kind == RDGoPortal || S->RoomAt(L) == S->RoomAt(To))) { Out.Add(To); if (Gl.Kind == RDGoPortal) Out.Add(Gl.Then); return true; }
	Out = S->FindPathWorld(L, To);
	// (the free tile nearest to a table by a wall may lie behind that wall: six of round 4's six stood there before an armoury's weapons)
	if (Out.Num() > 0 && Gl.Kind != RDGoPortal) if (const int32 Rt = S->RoomAt(To); Rt >= 0 && S->RoomAt(Out.Last()) != Rt) Out.Reset();
	if (Out.Num() == 0 && Gl.Kind != RDGoPortal)
		// (it stands on a tile of its own furniture: the nearest free ones of its room)
		if (const int32 Rm = S->RoomAt(To); Rm >= 0)
		{
			TArray<FVector> F = S->GetRoomFreeTiles(Rm); F.StableSort([&To](const FVector& A, const FVector& B) { return FVector::DistSquared2D(A, To) < FVector::DistSquared2D(B, To); });
			for (int32 I = 0; I < F.Num() && I < 3 && Out.Num() == 0; ++I) Out = S->FindPathWorld(L, F[I]);
		}
	if (Out.Num() == 0) return false;
	// (a vault still locked: what is in it or behind it waits for its key; round 5's runs stood at its doors and were put through them)
	{
		const int32 Rl = S->RoomAt(L), Rt = S->RoomAt(To);
		if (Rt != Rl && Gl.Kind != RDGoVault && S->VaultShut34(Rt)) { Out.Reset(); return false; }
		for (const FVector& X : Out) if (const int32 Rx = S->RoomAt(X); Rx >= 0 && Rx != Rl && Rx != Rt && S->VaultShut34(Rx)) { Out.Reset(); return false; }
	}
	if (Out.Num() >= 2 && FVector::Dist2D(Out[0], L) < 220.f && (FVector::Dist2D(Out[0], L) < 60.f || ClearTo(L, Out[1]))) Out.RemoveAt(0);          // (from beside its middle the straight way on met a doorway's jamb)          // (the tile she is on; one she is not on was taken in its place: she goes by it)
	if (Gl.Kind == RDGoPortal) Out.Add(Gl.Then); else if (Gl.Kind != RDGoRoom) Out.Add(To);
	return true;
}

bool URDRunSim::Take(double Now, const FGoal& Gl, const TArray<FVector>& P)
{
	Goal = Gl; Goal.Left = 20.0 + RDRunLength(Her->GetActorLocation(), P) / 150.0; Goal.Repath = Now + 1.5;
	Gen->AutoplayPath = P; Gen->AutoplayGoal = RDRunFar; bRepath = false;
	return true;
}

/** the goals of the set she is in; bWork: it is the one the tier needs, or a boss's (else only what lies by the way) */
bool URDRunSim::LocalGoals(double Now, ARDSection* S, bool bWork, const FIntVector& Need)
{
	ARDDungeonGenerator* G = Gen.Get(); URDCombatComponent* C = Cb.Get(); const FVector L = Her->GetActorLocation(); const FIntPoint Sc = S->Coord;
	const float Hp = C->GetHealth() / FMath::Max(C->GetMaxHealth(), 1.f), Mp = C->GetMaxMana() > 0.f ? C->GetMana() / C->GetMaxMana() : 1.f;
	TArray<FGoal> Cs;
	auto Add = [&](int32 Kind, int32 Idx, const FVector& At, float Weight, float Within, const FString& Key, ARDMonster* Prey = nullptr, FName St = NAME_None)
	{
		const float D = FVector::Dist2D(At, L); if (D > Within || IsAside(Key, Now)) return;
		FGoal X; X.Kind = Kind; X.Idx = Idx; X.At = At; X.Sec = Sc; X.Key = Key; X.Prey = Prey; X.Station = St; X.Weight = Weight; X.Cost = D * Weight; Cs.Add(X);
	};
	auto Name = [&Sc](const TCHAR* K, int32 I) { return FString::Printf(TEXT("%s:%d,%d:%d"), K, Sc.X, Sc.Y, I); };
	auto Shut = [&](const FVector& At) { const int32 Rm = S->RoomAt(At); return Rm >= 0 && G->IsRoomLocked(Sc, Rm); };
	// ---- her pile first of all
	for (const ARDLootPile* P : G->LootPiles) if (IsValid(P) && P->bHers && G->WorldToSection(P->GetActorLocation()) == Sc) Add(RDGoPile, 0, P->GetActorLocation(), 0.1f, 1e9f, TEXT("pile"));
	// ---- the arena shut round her: what is left of its wave
	//      (each by a name of its own: they have no number of a set's monster, and one she gave up under "m:0" was all of them given up; she stood 36 minutes behind the barred doors)
	if (G->IsArenaHolding() && G->ArenaSection == Sc)
	{
		Cs.Reset();
		for (ARDMonster* M : G->GetMonsters()) if (IsValid(M) && !M->IsDead() && !M->IsAlly() && !M->bCaged && S->RoomAt(M->GetActorLocation()) == G->ArenaRoom)
			Add(RDGoKill, -1, M->GetActorLocation(), 1.f, 1e9f, FString::Printf(TEXT("arena:%d:%d"), G->ArenaWave, G->ArenaMonsters.IndexOfByPredicate([M](const auto& X) { return X == M; })), M);
	}
	else
	{
		// ---- the bosses and the bands set in this set
		for (const ARDDungeonGenerator::FEncounter& E : G->Encounters)
		{
			if (E.Section != Sc || (E.Dead.Num() > 0 && !E.Dead.Contains(false))) continue;
			const FString Key = TEXT("boss:") + ARDDungeonGenerator::EncKey22(E); if (IsAside(Key, Now)) continue;
			ARDMonster* M = nullptr; float Bd = 1e9f;
			for (const TWeakObjectPtr<ARDMonster>& X : E.Live) if (X.IsValid() && !X->IsDead()) if (const float D = FVector::Dist2D(X->GetActorLocation(), L); D < Bd) { Bd = D; M = X.Get(); }
			Add(RDGoBoss, E.Room, M ? M->GetActorLocation() : E.At, bWork ? 0.7f : 1.5f, bWork ? 1e9f : 2500.f, Key, M);
		}
		const FRDSectionMap* Mp1 = G->MapData.Find(Sc);
		if (bWork && Need.X > 0 && Mp1)
			for (int32 I = 0; I < S->GetNumRooms() && I < Mp1->Rects.Num(); ++I)
			{
				if (Mp1->Rects[I].bCorridor || Mp1->Rects[I].bDiscovered || S->GetRoomKindEnum(I) == ERDRoomKind::Junction || G->IsRoomLocked(Sc, I)) continue;
				// (its free tile nearest its middle: the middle itself may be under a table, and autoplay stood before such a room for good)
				const FVector Mid = S->GetRoomCenter(I); const TArray<FVector> F = S->GetRoomFreeTiles(I); FVector At = Mid; float Bd = 1e9f;
				for (const FVector& X : F) if (const float D = FVector::DistSquared2D(X, Mid); D < Bd) { Bd = D; At = X; }
				Add(RDGoRoom, I, At, 1.f, 1e9f, Name(TEXT("room"), I));
			}
		for (int32 I = 0; I < S->GetNumContainers(); ++I)
			if (!S->IsContainerLooted(I) && !S->IsTargetOpen(false, I) && RDRunChest(S->GetContainerKind(I)) && !Shut(S->GetContainerLocation(I)))
				Add(RDGoChest, I, S->GetContainerLocation(I), bWork && Need.Z > 0 ? 0.9f : 1.5f, bWork && Need.Z > 0 ? 1e9f : 1500.f, Name(TEXT("chest"), I));
		if (bWork && Need.Y > 0)
			for (ARDMonster* M : S->SpawnedMonsters)
				if (IsValid(M) && !M->IsDead() && !M->IsAlly() && !M->bCaged && M->SpawnIndex >= 0 && !Shut(M->GetActorLocation())) Add(RDGoKill, -1, M->GetActorLocation(), 1.f, 1e9f, Name(TEXT("m"), M->SpawnIndex), M);          // (by its place in its set: a run gone on from a save had no number for any, and one given up was all of them)
		// ---- what lies by the way: an armory's table, a shrine, a fountain she needs, the vault, a shelf, a tier's ring
		for (int32 I = 0; I < S->Pickups.Num(); ++I) if (!G->PickupTaken27(S, I) && S->Pickups[I].Mesh.IsValid()) Add(RDGoPickup, I, S->Pickups[I].At, 1.2f, 3000.f, Name(TEXT("pickup"), I));
		for (int32 I = 0; I < S->Fixtures.Num(); ++I)
		{
			const ARDSection::FFixture& F = S->Fixtures[I]; if (G->UsedFixtures.Contains(FIntVector(Sc.X, Sc.Y, F.Room))) continue;
			const bool bWants = F.Kind == ERDRoomKind::HealFountain ? Hp < 0.7f : F.Kind == ERDRoomKind::ManaFountain ? Mp < 0.5f : F.Kind == ERDRoomKind::Shrine || F.Kind == ERDRoomKind::SpeedFountain;          // (an arena's or a throne room's has nothing to press F at)
			if (bWants) Add(RDGoFixture, I, F.At, F.Kind == ERDRoomKind::HealFountain && Hp < 0.4f ? 0.3f : 1.2f, F.Kind == ERDRoomKind::HealFountain && Hp < 0.4f ? 8000.f : 3000.f, Name(TEXT("fixture"), I));
		}
		if (C->GetItemCount(G->VaultKeyItem) > 0)
			for (int32 I = 0; I < S->GetNumDoors(); ++I)
				if (const int32 Rm = S->DoorRoom(I); Rm >= 0 && S->GetRoomKindEnum(Rm) == ERDRoomKind::Vault && !G->VaultsOpened.Contains(FIntVector(Sc.X, Sc.Y, Rm))) Add(RDGoVault, I, S->GetDoorLocation(I), 0.8f, 1e9f, Name(TEXT("vault"), I));
		if (G->bLibraryShelves)
			for (int32 I = 0; I < S->Shelves.Num(); ++I)
				if (const ARDSection::FShelf& Sh = S->Shelves[I]; !G->ShelvesSearched.Contains(FIntVector(Sc.X, Sc.Y, I)) && !Shut(Sh.At))
					Add(RDGoShelf, I, Sh.At + FRotator(0, Sh.Yaw, 0).RotateVector(FVector(Sh.Depth * 0.5f + 60.f, 0, 0)), 1.5f, 2000.f, Name(TEXT("shelf"), I));
		for (const TPair<int32, FVector>& P : G->Pads) if (const FIntPoint* Ps = G->PadSections.Find(P.Key); P.Key > 1 && Ps && *Ps == Sc && !G->PadRingsTaken.Contains(P.Key)) Add(RDGoRing, P.Key, P.Value, 0.7f, 1e9f, Name(TEXT("ring"), P.Key));
		// ---- a station with something for her to make
		if (Now >= NextStation)
		{
			NextStation = Now + 20.0; StationWanted = NAME_None; StationAt = FVector::ZeroVector; bStation = false; float Bd = 9000.f;
			TArray<FString> Li; TMap<FName, bool> Has;
			for (const TPair<FName, FVector>& P : StationsOf(S))
			{
				const float D = FVector::Dist2D(P.Value, L); if (D > Bd || IsAside(FString(TEXT("station:")) + P.Key.ToString(), Now)) continue;
				const bool* H = Has.Find(P.Key); const bool bAny = H ? *H : BestLine(P.Key, Li) >= 0; if (!H) Has.Add(P.Key, bAny);
				if (bAny) { Bd = D; StationWanted = P.Key; StationAt = P.Value; StationSec = Sc; bStation = true; }
			}
		}
		if (bStation && StationSec == Sc) Add(RDGoStation, 0, StationAt, 0.5f, 9000.f, FString(TEXT("station:")) + StationWanted.ToString(), nullptr, StationWanted);
	}
	// (nearest first as the crow flies; the way over the tiles asked of a few, until none left could be nearer)
	Cs.StableSort([](const FGoal& A, const FGoal& B) { return A.Cost < B.Cost; });
	int32 Best = -1; float BestCost = 1e12f; TArray<FVector> BestP, P; int32 Asked = 0;
	for (int32 I = 0; I < Cs.Num() && Asked < 8; ++I)
	{
		if (Cs[I].Cost >= BestCost) break;
		++Asked;
		if (!PathTo(S, L, Cs[I], P)) { FAside& A = Aside.FindOrAdd(Cs[I].Key); ++A.Times; A.Until = Now + 120.0 * FMath::Min(A.Times, 5); ++NoWays; if (NoWayKeys.Num() < 12 && !NoWayKeys.Contains(Cs[I].Key)) { NoWayKeys.Add(Cs[I].Key); if (A.Times == 1 && NoWayKeys.Num() <= 4) { const TSharedRef<FJsonObject> O = MakeShared<FJsonObject>(); O->SetStringField(TEXT("key"), Cs[I].Key); O->SetStringField(TEXT("why"), RDRunWhyNoWay(S, G->TileSize, L, Cs[I].At)); Emit(TEXT("noway"), O, true); } } if (Asked == 8 && Best < 0 && I + 1 < Cs.Num()) Asked = 7; continue; }
		if (const float K = RDRunLength(L, P) * Cs[I].Weight; K < BestCost) { BestCost = K; Best = I; BestP = P; }
	}
	return Best >= 0 && Take(Now, Cs[Best], BestP);
}

/** on toward another set of rooms: by the teleporters when that is nearer, else through the next hallway not barred */
void URDRunSim::Travel(double Now, ARDSection* S, FIntPoint Want)
{
	ARDDungeonGenerator* G = Gen.Get(); URDCombatComponent* C = Cb.Get(); const FVector L = Her->GetActorLocation(); TArray<FVector> P;
	int32 Tier = 0; const int32 ByPad = PadWay(Now, S->Coord, Want, Tier);
	if (ByPad + 1 < RDRunSteps(S->Coord, Want) && !IsAside(TEXT("pad"), Now))
	{
		if (S->Coord != FIntPoint::ZeroValue)
		{
			if (const FName Ring = TeleportRing(); !Ring.IsNone()) { if (C->UseItem(Ring)) { Feature(TEXT("item"), TEXT("Teleport")); bRepath = true; NextGoal = Now + 0.5; return; } }
			Want = FIntPoint::ZeroValue;
		}
		else if (const FVector* At = G->Pads.Find(1))
		{
			FGoal X; X.Kind = RDGoPad; X.Idx = Tier; X.At = *At; X.Sec = S->Coord; X.Key = TEXT("pad");
			if (PathTo(S, L, X, P)) { Take(Now, X, P); return; }
			Aside.Add(X.Key, { Now + 300.0, 1 });
		}
	}
	// ---- the sets between, those open and not barred (every two neighbours are joined by hallways)
	const int32 Rim = G->GetHighestOpenTier() - 1; TMap<FIntPoint, FIntPoint> From; TArray<FIntPoint> Q = { S->Coord }; From.Add(S->Coord, S->Coord);
	auto Edge = [](FIntPoint A, FIntPoint B) { return FString::Printf(TEXT("edge:%d,%d>%d,%d"), A.X, A.Y, B.X, B.Y); };
	for (int32 I = 0; I < Q.Num() && !From.Contains(Want); ++I)
		for (const FIntPoint D : { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) })
		{
			const FIntPoint N = Q[I] + D; if (From.Contains(N) || FMath::Max(FMath::Abs(N.X), FMath::Abs(N.Y)) > Rim || !G->IsSectionAllowed(N) || IsAside(Edge(Q[I], N), Now)) continue;
			From.Add(N, Q[I]); Q.Add(N);
		}
	if (!From.Contains(Want)) { for (auto It = Aside.CreateIterator(); It; ++It) if (It->Key.StartsWith(TEXT("edge:")) || It->Key.StartsWith(TEXT("portal:"))) It.RemoveCurrent(); NextGoal = Now + 2.0; return; }
	FIntPoint Nb = Want; while (From[Nb] != S->Coord) Nb = From[Nb];
	TArray<int32> Kinds; const TArray<FVector> Seals = S->GetSealPoints(Kinds); TArray<FGoal> Cs;
	for (int32 I = 0; I < S->GetNumPortals(); ++I)
	{
		FVector Border, Out; if (S->PortalNeighbour(I, Border, Out) != Nb) continue;
		if (Seals.ContainsByPredicate([&Border](const FVector& X) { return FVector::Dist2D(X, Border) < 500.f; })) continue;
		FGoal X; X.Kind = RDGoPortal; X.Idx = I; X.At = Border - Out * 150.f; X.Then = Border + Out * 900.f; X.Sec = S->Coord; X.To = Nb; X.Key = FString::Printf(TEXT("portal:%d,%d:%d"), S->Coord.X, S->Coord.Y, I); X.Cost = FVector::Dist2D(Border, L);
		if (!IsAside(X.Key, Now)) Cs.Add(X);
	}
	Cs.StableSort([](const FGoal& A, const FGoal& B) { return A.Cost < B.Cost; });
	for (const FGoal& X : Cs) if (PathTo(S, L, X, P)) { Take(Now, X, P); return; }
	Aside.Add(Edge(S->Coord, Nb), { Now + 300.0, 1 }); NextGoal = Now + 0.2;
}

void URDRunSim::PickGoal(double Now)
{
	ARDDungeonGenerator* G = Gen.Get(); const FVector L = Her->GetActorLocation(); const FIntPoint Sc = G->WorldToSection(L); ARDSection* S = G->GetSection(Sc);
	NextGoal = Now + 0.5;
	if (!S || S->IsBuilding()) return;
	if (G->IsArenaHolding() && G->ArenaSection == Sc) { LocalGoals(Now, S, false, FIntVector::ZeroValue); return; }
	// ---- free tiles nothing leaves (furniture round them): she came in off the tiles, by a path's last straight step to a thing on a rack
	// (where no tile of the room leads on it is the set that is shut, no pocket: her goals here go on)
	if (!LeadsOut(S, L) && LeadTiles(S, L).Num() > 0) { LeavePocket(Now, S, L); return; }
	PocketTries = 0;
	// ---- the set she is wanted in: her pile's, a boss's, else the one nearest with something the tier lacks
	FIntPoint Want = Sc; bool bWork = false; FIntVector Need = FIntVector::ZeroValue;
	auto Way = [&](FIntPoint To) { int32 T = 0; return (float)FMath::Min(RDRunSteps(Sc, To), PadWay(Now, Sc, To, T)); };
	const ARDLootPile* Pile = nullptr; if (!IsAside(TEXT("pile"), Now)) for (const ARDLootPile* P : G->LootPiles) if (IsValid(P) && P->bHers) Pile = P;
	BossFought.Reset();
	if (Pile) { Want = G->WorldToSection(Pile->GetActorLocation()); bWork = Want == Sc; }
	else
	{
		float Bd = 1e9f; const ARDDungeonGenerator::FEncounter* Bs = nullptr;
		for (const ARDDungeonGenerator::FEncounter& E : G->Encounters)
		{
			if (!(E.bBoss || E.bThrone) || (E.Dead.Num() > 0 && E.Dead[0]) || IsAside(TEXT("boss:") + ARDDungeonGenerator::EncKey22(E), Now)) continue;
			if (const float D = Way(E.Section) - (E.bFinal ? 1000.f : 0.f); D < Bd) { Bd = D; Bs = &E; }
		}
		int32 Tier = 0; for (int32 T = 1; T <= Open && Tier == 0; ++T) if (Lacks(T, Need)) Tier = T;
		if (Bs) { Want = Bs->Section; bWork = true; BossFought = TEXT("boss:") + ARDDungeonGenerator::EncKey22(*Bs); }
		else if (Tier > 0)
		{
			// (a set is left once seven eighths of what is lacking has been taken from it; in the later rounds the rest too)
			const float Enough = Rounds == 0 ? 0.125f : 0.01f; float Best = 1e9f; bool bAny = false; const int32 Rg = Tier - 1; const float Size = G->SectionTiles * G->TileSize;
			for (int32 X = -Rg; X <= Rg; ++X)
				for (int32 Y = -Rg; Y <= Rg; ++Y)
				{
					const FIntPoint C2(X, Y); if (FMath::Max(FMath::Abs(X), FMath::Abs(Y)) != Rg || !G->IsSectionAllowed(C2) || IsAside(FString::Printf(TEXT("set:%d,%d"), X, Y), Now) || SectionLeft(C2, Need) <= Enough) continue;
					const float D = (C2 == Sc ? -1.f : Way(C2)) + FVector::Dist2D(G->GridOrigin + FVector(X * Size, Y * Size, 0.f), L) / Size * 0.01f; if (D < Best) { Best = D; Want = C2; bAny = true; }
				}
			if (!bAny)
			{
				// (nothing left but what was set aside: all of it tried again)
				++Rounds; Aside.Reset(); const TSharedRef<FJsonObject> O = RDRunLine(); O->SetNumberField(TEXT("round"), Rounds); O->SetStringField(TEXT("lacks"), FString::Printf(TEXT("rooms %d, monsters %d, chests %d"), Need.X, Need.Y, Need.Z));
				O->SetNumberField(TEXT("no_way"), NoWays); RDRunStrings(O, TEXT("no_way_to"), NoWayKeys); NoWays = 0; NoWayKeys.Reset(); Emit(TEXT("round"), O, true);
				NextGoal = Now + FMath::Min(2.0 * Rounds * Rounds, 120.0); return;          // (a tier that cannot be filled is not asked for every second for hours)
			}
			bWork = true;
		}
	}
	const bool bThere = Want == Sc;
	if (bCarry && !bThere)
	{
		bCarry = false; G->GenerateSectionNow(Want);
		if (ARDSection* To = G->GetSection(Want))
			for (int32 I = 0; I < To->GetNumRooms(); ++I)
				if (!G->IsRoomLocked(Want, I))
					if (const TArray<FVector> F = To->GetRoomFreeTiles(I).FilterByPredicate([&](const FVector& X) { return LeadsOut(To, X); }); F.Num() > 0)
					{ Aside.Reset(); Rescue(Now, FString::Printf(TEXT("nothing gained for twenty minutes: carried into %d,%d"), Want.X, Want.Y), &F[0], true); return; }
	}
	if (LocalGoals(Now, S, bWork && bThere, Need)) return;
	if (!bThere) { Travel(Now, S, Want); return; }
	// (nothing left in this one that she can reach)
	if (!BossFought.IsEmpty()) Aside.Add(BossFought, { Now + 300.0, 1 });
	else if (bWork) { Aside.Add(FString::Printf(TEXT("set:%d,%d"), Sc.X, Sc.Y), { Now + 900.0, 1 }); NextGoal = 0.0; }
}

/** the goal's own part: is it reached, what she does there; true: it is over, one way or the other */
bool URDRunSim::WorkGoal(double Now, ARDSection* S, const FVector& L)
{
	ARDDungeonGenerator* G = Gen.Get(); URDCombatComponent* C = Cb.Get(); const FIntPoint Sc = S->Coord; const float D = FVector::Dist2D(Goal.At, L);
	if (Goal.Kind != RDGoPortal && Goal.Sec != Sc) { Drop(Now, nullptr, 0.0); return true; }
	// (F, as a player presses it: tried every 1.2 s, four times)
	auto Press = [&](float Reach) { if (D > Reach || Now < Goal.NextTry) return false; Goal.NextTry = Now + 1.2; ++Goal.Tries; return true; };
	auto Over = [&](bool bDone) { if (bDone) { Drop(Now, nullptr, 0.0); return true; } if (Goal.Tries > 4) { Drop(Now, TEXT("does not answer"), 600.0); return true; } return false; };
	switch (Goal.Kind)
	{
	case RDGoRoom:
	{
		const FRDSectionMap* M = G->MapData.Find(Sc); if (M && M->Rects.IsValidIndex(Goal.Idx) && M->Rects[Goal.Idx].bDiscovered) return Over(true);
		if (D < 120.f && Now >= Goal.NextTry) { Goal.NextTry = Now + 1.0; ++Goal.Tries; }
		return Over(false);
	}
	case RDGoChest:
		if (S->IsContainerLooted(Goal.Idx) || S->IsTargetOpen(false, Goal.Idx)) return Over(true);
		// (autoplay opens what she stands by; one it does not (something nearer has F) by its index, and that is said)
		if (Press(230.f) && Goal.Tries == 4) { S->ToggleContainer(Goal.Idx); const TSharedRef<FJsonObject> O = RDRunLine(); O->SetStringField(TEXT("why"), TEXT("forced")); O->SetStringField(TEXT("key"), Goal.Key); O->SetNumberField(TEXT("off_cm"), RDRunRound(D)); Emit(TEXT("forced"), O); }
		return Over(false);
	case RDGoKill: case RDGoBoss:
		if (Goal.Kind == RDGoKill || Goal.Prey.IsValid())
		{
			if (!Goal.Prey.IsValid() || Goal.Prey->IsDead()) return Over(true);
			if (Now >= Goal.Repath) { Goal.Repath = Now + 1.5; if (FVector::Dist2D(Goal.Prey->GetActorLocation(), Goal.At) > 150.f) { Goal.At = Goal.Prey->GetActorLocation(); bRepath = true; } }
		}
		else if (D < 300.f) { if (Now >= Goal.NextTry) { Goal.NextTry = Now + 2.0; ++Goal.Tries; } if (Goal.Tries > 1) return Over(true); }          // (she stands where they were set: they are looked for again)
		return false;
	case RDGoPile:
		if (!G->LootPiles.ContainsByPredicate([&](const ARDLootPile* P) { return IsValid(P) && P->bHers && FVector::Dist2D(P->GetActorLocation(), Goal.At) < 50.f; })) return Over(true);
		if (Press(200.f) && Goal.Tries > 1) G->InteractNearest(L, 260.f);
		return Over(false);
	case RDGoPickup:
		if (!S->Pickups.IsValidIndex(Goal.Idx) || G->PickupTaken27(S, Goal.Idx)) return Over(true);
		if (Press(190.f)) G->InteractNearest(L, 260.f);
		return Over(false);
	case RDGoFixture:
		if (!S->Fixtures.IsValidIndex(Goal.Idx) || G->UsedFixtures.Contains(FIntVector(Sc.X, Sc.Y, S->Fixtures[Goal.Idx].Room))) return Over(true);
		if (Press(260.f)) G->InteractNearest(L, 260.f);
		return Over(false);
	case RDGoVault:
		if (G->VaultsOpened.Contains(FIntVector(Sc.X, Sc.Y, S->DoorRoom(Goal.Idx)))) return Over(true);
		if (Press(230.f)) G->InteractNearest(L, 260.f);
		return Over(false);
	case RDGoShelf:
		if (G->ShelvesSearched.Contains(FIntVector(Sc.X, Sc.Y, Goal.Idx))) return Over(true);
		if (Press(120.f)) G->InteractNearest(L, 260.f);
		return Over(false);
	case RDGoRing:
		if (G->PadRingsTaken.Contains(Goal.Idx)) return Over(true);
		if (Press(200.f)) G->UsePadNear(L);
		return Over(false);
	case RDGoPad:
		if (Press(200.f)) { G->PadChoice = Goal.Idx; if (G->UsePadNear(L) == TEXT("teleport")) { Drop(Now, nullptr, 0.0); Aside.Add(TEXT("pad"), { Now + 600.0, 1 }); G->AutoplayPath.Reset(); return true; } }
		return Over(false);
	case RDGoPortal:
		// (well into the next one: at the border itself she would be asked back by the first goal behind her)
		if (Sc == Goal.To && (FVector::Dist2D(Goal.Then, L) < 200.f || FVector::Dist2D(Goal.At, L) > 900.f)) return Over(true);
		if (Sc != Goal.To && Sc != Goal.Sec) return Over(true);
		return false;
	case RDGoOut:
		if (Goal.Idx == 1 && Now >= Goal.NextTry) { Goal.NextTry = Now + 1.0; if (ACharacter* Ch = Cast<ACharacter>(Her.Get())) Ch->Jump(); }
		// (out: a tile the rest is reached from; the way's end reached and still shut in, or autoplay's feet stuck: tried again, then a rescue)
		if (LeadsOut(S, L)) { const TSharedRef<FJsonObject> O = RDRunLine(); O->SetBoolField(TEXT("out"), true); O->SetNumberField(TEXT("tries"), PocketTries); Emit(TEXT("pocket"), O, true); PocketTries = 0; return Over(true); }
		if (D < 60.f || bRepath) { Drop(Now, nullptr, 0.0); return true; }
		return false;
	case RDGoStation:
		if (D < 200.f && !FoeNear(900.f) && !C->IsAttacking() && !C->IsRolling())
		{
			bCrafting = true; CraftAt = Goal.Station; CraftActs = 0; NextCraft = Now + 0.3; G->bAutoplay = false; bStation = false;
			if (ACharacter* Ch = Cast<ACharacter>(Her.Get())) Ch->GetCharacterMovement()->StopMovementImmediately();
			C->SetCraftStation(CraftAt); C->SetCraftingOpen(true); Feature(TEXT("station"), CraftAt.IsNone() ? FString(TEXT("Anvil")) : CraftAt.ToString());
			Drop(Now, nullptr, 0.0); return true;
		}
		return false;
	default: return true;
	}
}

/** a fight that comes to nothing */
void URDRunSim::WatchFoe(double Now, ARDMonster* Foe, const FVector& L)
{
	ARDDungeonGenerator* G = Gen.Get(); URDCombatComponent* C = Cb.Get();
	// ---- a foe neither of them reaches: beside it, then (the third time) it is taken away; both are said
	// (being hurt is a fight, but not for ever: the Rogue struck at one that shot her from where no blow of hers reached, two hours on, her potions and her rest keeping her up)
	if (!bWasFoe || C->DamageDealt > FoeGain || (FoeWatched == Foe && Foe->GetHealth() < FoeHp)) { FoeGain = C->DamageDealt; FoeGainT = Now; }
	if (Now - FoeGainT < 150.0 && (FoeWatched != Foe || C->DamageDealt > FoeDealt || Foe->GetHealth() < FoeHp || Now - C->LastHurtTime < 1.0)) { if (FoeWatched != Foe) FoeRow = 0; FoeWatched = Foe; FoeT = Now; FoeDealt = C->DamageDealt; FoeHp = Foe->GetHealth(); }
	else if (Now - FoeT > 45.0)
	{
		FoeT = Now; FoeWatched = Foe; FoeGainT = Now - 100.0;
		if (++FoeRow < 3) { const FVector At = Foe->GetActorLocation(); Rescue(Now, FString::Printf(TEXT("a foe not reached: %s"), *Foe->MonsterName.ToString()), &At); }
		else { const TSharedRef<FJsonObject> O = RDRunLine(); O->SetStringField(TEXT("why"), FString::Printf(TEXT("a foe nobody reaches taken away: %s"), *Foe->MonsterName.ToString())); RDRunSec(O, G->WorldToSection(L)); Emit(TEXT("rescue"), O, true); ++Rescues; ++TierRescues; Foe->ApplyDamage(1e7f, nullptr); }
		return;
	}
	// (autoplay has the path in a fight; the goal's time stands)
	bWasFoe = true;
}

/** a caster out of mana stands until she has some of it */
bool URDRunSim::RestForMana(double Now, const FVector& L)
{
	ARDDungeonGenerator* G = Gen.Get(); URDCombatComponent* C = Cb.Get();
	if (C->GetMaxMana() > 0.f && !G->IsArenaHolding())
	{
		const float Mp = C->GetMana() / C->GetMaxMana();
		if (Now < RestUntil) { if (Mp < 0.7f && !FoeNear(1500.f)) { G->AutoplayPath = { L }; bRepath = true; return true; } RestUntil = 0.0; }
		else if (Mp < 0.3f && Now - RestT > 60.0 && !FoeNear(1500.f)) { RestT = Now; RestUntil = Now + 25.0; return true; }
	}
	return false;
}

void URDRunSim::Steer(double Now, float Dt)
{
	ARDDungeonGenerator* G = Gen.Get(); URDCombatComponent* C = Cb.Get(); const FVector L = Her->GetActorLocation(); ARDSection* S = G->GetSection(G->WorldToSection(L));
	ARDMonster* Foe = G->AutoplayFoe.IsValid() && !G->AutoplayFoe->IsDead() ? G->AutoplayFoe.Get() : nullptr;
	// ---- out of the world, or no set of rooms round her
	//      (the floor of the set she is in, not the start hall's: Vel Morrath's fifth ring lies 18 m under it, and whoever came there was carried out after ten seconds)
	if (!S || L.Z < FMath::Min(S->FloorZAt(L), (float)S->GetActorLocation().Z) - 1500.f) { if (NoSectionT <= 0.0) NoSectionT = Now; else if (Now - NoSectionT > 10.0) { NoSectionT = 0.0; RescueRow = 3; Rescue(Now, TEXT("out of the dungeon")); } return; }
	NoSectionT = 0.0;
	// ---- a minute in one place (not in a fight that goes on, not resting): put on a free tile, and that is said
	if (FVector::Dist2D(L, MovedAt) > 150.f || Now < RestUntil) { MovedAt = L; MovedT = Now; }
	if (Now - MovedT > 60.0 && Now - C->LastHurtTime > 30.0 && Now - Fight.LastBlow > 30.0) { Rescue(Now, TEXT("has not moved for a minute")); return; }
	if (Foe) { WatchFoe(Now, Foe, L); return; }
	if (bWasFoe) { bWasFoe = false; bRepath = true; G->AutoplayGoal = RDRunFar; }          // (what it gave up in the fight was not this goal)
	G->AutoplayDoing.Reset();          // (its words of a while ago are no news: what stands in it at the next line was said since)
	// ---- autoplay gave its goal up: its feet are stuck
	if (G->AutoplayGoal != RDRunFar) { if (Goal.Kind != RDGoNone && ++Goal.Stuck >= 3) { if (Snag(Now, S, L)) return; Drop(Now, TEXT("stuck"), 180.0); } bRepath = true; }
	// ---- twenty minutes in which the tier gained nothing: carried into the set she is wanted in as soon as that is another one (PickGoal), and that is said
	if (FIntVector Dn, Al; G->GetTierTally(Open, Dn, Al) && Dn != ProgressWas) { ProgressWas = Dn; ProgressT = GainT = Now; bCarry = false; }
	else if (Now - GainT > 7200.0) { EndRun(TEXT("not reached: two hours without any gain")); return; }          // (carried on six times and still nothing: she cannot go on)
	else if (Now - ProgressT > 1200.0) { ProgressT = Now; bCarry = true; }
	G->AutoplayGoal = RDRunFar; G->bAutoplayHunting = false; G->AutoplayGoalKind = 0; G->AutoplayPrey = nullptr;
	// ---- a caster out of mana waits for some of it
	if (RestForMana(Now, L)) return;
	if (Goal.Kind != RDGoNone)
	{
		Goal.Left -= Dt;
		if (Goal.Left <= 0.0) Drop(Now, TEXT("time"), 300.0); else WorkGoal(Now, S, L);
		if (bCrafting || G->AutoplayGoal != RDRunFar) return;
	}
	if (Goal.Kind == RDGoNone) { if (Now >= NextGoal) PickGoal(Now); }
	else if (bRepath || G->AutoplayPath.Num() == 0)
	{
		// (the way again: after a fight, as the prey moves; at the way's end she stands and the goal's own part goes on)
		TArray<FVector> P; bRepath = false;
		if (FVector::Dist2D(Goal.At, L) < 90.f && Goal.Kind != RDGoPortal) G->AutoplayPath = { L };
		else if (Goal.Kind == RDGoOut) Drop(Now, nullptr, 0.0);          // (its way is not over the tiles: looked for again)
		else if (S->Coord == Goal.Sec) { if (PathTo(S, L, Goal, P)) G->AutoplayPath = P; else Drop(Now, TEXT("no way"), 120.0); }
		else if (Goal.Kind == RDGoPortal) G->AutoplayPath = { Goal.Then };
	}
	if (G->AutoplayPath.Num() == 0) G->AutoplayPath = { L };          // (never without one: autoplay would pick a goal of its own)
}

/** does a path over the tiles lead from here to one of the set's ways out (its hallways' ends) */
bool URDRunSim::LeadsOut(const ARDSection* S, const FVector& At) const
{
	const TArray<FVector> P = S->GetPortalPoints(); if (P.Num() == 0) return true;
	for (const FVector& X : P) if (S->FindPathWorld(At, X).Num() > 0) return true;
	return false;
}

/** the free tiles of the room At lies in (or the nearest one's) that lead on */
TArray<FVector> URDRunSim::LeadTiles(const ARDSection* S, const FVector& At) const
{
	int32 Rm = S->RoomAt(At);
	if (Rm < 0) { double Bd = 1e18; for (int32 I = 0; I < S->GetNumRooms(); ++I) if (const double D = FVector::Dist2D(S->GetRoomCenter(I), At); D < Bd && !Gen->IsRoomLocked(S->Coord, I)) { Bd = D; Rm = I; } }
	if (Rm < 0) return {};
	return S->GetRoomFreeTiles(Rm).FilterByPredicate([&](const FVector& X) { return LeadsOut(S, X); });
}

/** room for her body with its feet at Floor, what lies lower than Low cm not counted (a step, or a jump's height); By: what is in the way */
bool URDRunSim::ClearTo(const FVector& L, const FVector& To) const
{
	const ACharacter* Ch = Cast<ACharacter>(Her.Get()); if (!Ch) return true;
	const float Rad = Ch->GetCapsuleComponent()->GetScaledCapsuleRadius(), Half = Ch->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(), Low = Ch->GetCharacterMovement()->MaxStepHeight, H = FMath::Max(Half - Low * 0.5f, Rad);
	FCollisionQueryParams Q(SCENE_QUERY_STAT(RDRunClear), false, Ch); for (const ARDMonster* M : Gen->GetMonsters()) if (IsValid(M)) Q.AddIgnoredActor(M);
	const FVector A(L.X, L.Y, L.Z - Half + Low + H); return !GetWorld()->SweepTestByChannel(A, FVector(To.X, To.Y, A.Z), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(Rad - 1.f, H), Q);
}

bool URDRunSim::Fits(const FVector& Floor, float Low, FString* By) const
{
	const ACharacter* Ch = Cast<ACharacter>(Her.Get()); if (!Ch) return false;
	const float Rad = Ch->GetCapsuleComponent()->GetScaledCapsuleRadius(), Half = Ch->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(), H = FMath::Max(Half - (Low + 2.f) * 0.5f, Rad);
	FCollisionQueryParams Q(SCENE_QUERY_STAT(RDRunFits), false, Ch); for (const ARDMonster* M : Gen->GetMonsters()) if (IsValid(M)) Q.AddIgnoredActor(M);
	const FVector At = Floor + FVector(0, 0, Low + 2.f + H); const FCollisionShape Sh = FCollisionShape::MakeCapsule(Rad, H);
	if (!By) return !GetWorld()->OverlapBlockingTestByChannel(At, FQuat::Identity, ECC_Pawn, Sh, Q);
	TArray<FOverlapResult> Os; GetWorld()->OverlapMultiByChannel(Os, At, FQuat::Identity, ECC_Pawn, Sh, Q);
	for (const FOverlapResult& X : Os)
		if (X.bBlockingHit && X.GetComponent())
		{
			const UStaticMeshComponent* Sm = Cast<UStaticMeshComponent>(X.GetComponent());
			*By = Sm && Sm->GetStaticMesh() ? Sm->GetStaticMesh()->GetName() : X.GetComponent()->GetName(); return false;
		}
	return true;
}

/** a walk of half metres from where she stands, over what is lower than Low cm, to the nearest free tile the rest is reached from; By: what stood in the way */
bool URDRunSim::WalkOut(ARDSection* S, const FVector& L, float Low, TArray<FVector>& Out, TMap<FString, int32>& By) const
{
	Out.Reset(); const ACharacter* Ch = Cast<ACharacter>(Her.Get()); if (!Ch) return false;
	const int32 Rm = S->RoomAt(L); const float Cell = 50.f;
	FVector2D Mn(L.X - 1500.f, L.Y - 1500.f), Mx(L.X + 1500.f, L.Y + 1500.f); if (Rm >= 0) S->GetRoomBounds(Rm, Mn, Mx);
	const TArray<FVector> Good = LeadTiles(S, L);
	if (Good.Num() == 0) return false;
	const float Floor = Rm >= 0 ? S->GetRoomCenter(Rm).Z : L.Z - Ch->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	TMap<FIntPoint, FIntPoint> From; TArray<FIntPoint> Q = { FIntPoint::ZeroValue }; From.Add(FIntPoint::ZeroValue, FIntPoint::ZeroValue);
	auto At = [&](FIntPoint C) { return FVector(L.X + C.X * Cell, L.Y + C.Y * Cell, Floor); };
	for (int32 I = 0; I < Q.Num() && I < 6000; ++I)
	{
		const FVector Here = At(Q[I]);
		for (const FVector& T : Good)
			if (FVector::Dist2D(T, Here) < 60.f)
			{
				for (FIntPoint C = Q[I]; C != FIntPoint::ZeroValue; C = From[C]) Out.Insert(At(C), 0);
				Out.Add(T);
				// (a point where the way turns, not one each half metre: autoplay drops a point within 90 cm of her)
				for (int32 K = Out.Num() - 2; K > 0; --K) if (FMath::Abs(FVector::CrossProduct((Out[K] - Out[K - 1]).GetSafeNormal2D(), (Out[K + 1] - Out[K]).GetSafeNormal2D()).Z) < 0.01) Out.RemoveAt(K);
				return true;
			}
		for (const FIntPoint D : { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) })
		{
			const FIntPoint N = Q[I] + D; const FVector P = At(N); if (From.Contains(N) || P.X < Mn.X || P.Y < Mn.Y || P.X > Mx.X || P.Y > Mx.Y) continue;
			FString Name; if (!Fits(P, Low, &Name)) { By.FindOrAdd(Name)++; continue; }
			From.Add(N, Q[I]); Q.Add(N);
		}
	}
	return false;
}

/** shut in among furniture: out as a player would go, on foot or by a jump; said each time (a pocket with neither way is the game's own fault), a rescue last */
void URDRunSim::LeavePocket(double Now, ARDSection* S, const FVector& L)
{
	const ACharacter* Ch = Cast<ACharacter>(Her.Get()); if (!Ch) return;
	const UCharacterMovementComponent* M = Ch->GetCharacterMovement(); const float Jump = FMath::Square(M->JumpZVelocity) / (2.f * FMath::Max(-M->GetGravityZ(), 1.f));
	TArray<FVector> Way; TMap<FString, int32> Foot, Leap; FString How = TEXT("none");
	if (WalkOut(S, L, M->MaxStepHeight, Way, Foot)) How = TEXT("walk"); else if (WalkOut(S, L, FMath::Max(Jump - 5.f, M->MaxStepHeight), Way, Leap)) How = TEXT("jump");
	++PocketTries;
	const TSharedRef<FJsonObject> O = RDRunLine(); RDRunSec(O, S->Coord); O->SetBoolField(TEXT("out"), false); O->SetNumberField(TEXT("room"), S->RoomAt(L)); O->SetStringField(TEXT("at"), FString::Printf(TEXT("%.0f,%.0f,%.0f"), L.X, L.Y, L.Z));
	O->SetStringField(TEXT("way"), How); O->SetNumberField(TEXT("m"), RDRunRound(RDRunLength(L, Way) / 100.0)); O->SetNumberField(TEXT("try"), PocketTries); O->SetNumberField(TEXT("jump_cm"), RDRunRound(Jump));
	Foot.ValueSort([](int32 A, int32 B) { return A > B; }); TArray<FString> By; for (const TPair<FString, int32>& P : Foot) if (By.Num() < 6) By.Add(P.Key);
	RDRunStrings(O, TEXT("round_her"), By); Emit(TEXT("pocket"), O, true);
	if (Way.Num() == 0 || PocketTries > 4) { PocketTries = 0; Rescue(Now, Way.Num() == 0 ? TEXT("shut in by furniture, no way out on foot or by a jump") : TEXT("shut in by furniture, the way out not walked")); return; }
	FGoal X; X.Kind = RDGoOut; X.Idx = How == TEXT("jump") ? 1 : 0; X.At = Way.Last(); X.Sec = S->Coord; X.Key = TEXT("out"); Take(Now, X, Way);
}

/** autoplay gave a way up for the third time: what stands in it, said; the third time at one place she is put past it. True: she was moved, her goal stands */
bool URDRunSim::Snag(double Now, ARDSection* S, const FVector& L)
{
	const ACharacter* Ch = Cast<ACharacter>(Her.Get()); if (!Ch || !S) return false;
	FSnag* Sn = Snags.FindByPredicate([&](const FSnag& X) { return FVector::Dist2D(X.At, L) < 500.f; }); if (!Sn) { Sn = &Snags.AddDefaulted_GetRef(); Sn->At = L; }
	++Sn->Times;
	TArray<FVector> P; if (S->Coord == Goal.Sec) PathTo(S, L, Goal, P); else if (Goal.Kind == RDGoPortal) P = { Goal.Then };
	const float Rad = Ch->GetCapsuleComponent()->GetScaledCapsuleRadius(), Half = Ch->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(), Low = Ch->GetCharacterMovement()->MaxStepHeight, H = FMath::Max(Half - Low * 0.5f, Rad);
	FCollisionQueryParams Q(SCENE_QUERY_STAT(RDRunSnag), false, Ch); const FCollisionShape Sh = FCollisionShape::MakeCapsule(Rad - 1.f, H);
	FString By = TEXT("nothing met"); FVector From(L.X, L.Y, L.Z - Half + Low + H), Met = L; int32 Past = -1;
	for (int32 I = 0; I < P.Num() && I < 12; ++I)
	{
		const FVector To(P[I].X, P[I].Y, From.Z); FHitResult Hit;
		if (Past < 0 && GetWorld()->SweepSingleByChannel(Hit, From, To, FQuat::Identity, ECC_Pawn, Sh, Q))
		{
			const UStaticMeshComponent* Sm = Cast<UStaticMeshComponent>(Hit.GetComponent()); Past = I; Met = Hit.ImpactPoint;
			By = FString::Printf(TEXT("%s of %s"), Sm && Sm->GetStaticMesh() ? *Sm->GetStaticMesh()->GetName() : *GetNameSafe(Hit.GetComponent()), *GetNameSafe(Hit.GetActor() ? Hit.GetActor()->GetClass() : nullptr));
	if (!Sm && Hit.GetComponent()) { const FBoxSphereBounds Bb = Hit.GetComponent()->Bounds; FString Tg; for (const FName& Tn : Hit.GetComponent()->ComponentTags) Tg += Tn.ToString() + TEXT(" "); By = FString::Printf(TEXT("a box of RDSection [%s%.0f x %.0f, %.0f to %.0f]"), *Tg, Bb.BoxExtent.X * 2.0, Bb.BoxExtent.Y * 2.0, Bb.Origin.Z - Bb.BoxExtent.Z, Bb.Origin.Z + Bb.BoxExtent.Z); }
		}
		From = To;
	}
	// (a shut door right before her that autoplay did not open: F, as a player would)
	bool bDoorF = false; FVector Wd = L; FString Fs;
	for (int32 I = 0; I < P.Num() && I < 3 && !bDoorF; ++I)
	{
		if (const int32 Dr = S->DoorBetween(S->WorldToLocal(Wd), S->WorldToLocal(P[I])); Dr >= 0 && !S->IsTargetOpen(true, Dr) && FVector::Dist2D(S->GetDoorLocation(Dr), L) < 200.f) { Fs = Gen->InteractNearest(L, 260.f); if (Fs.IsEmpty()) Fs = TEXT("nothing"); bDoorF = S->IsTargetOpen(true, Dr); break; }
		Wd = P[I];
	}
	const TSharedRef<FJsonObject> O = RDRunLine(); RDRunSec(O, S->Coord); O->SetNumberField(TEXT("room"), S->RoomAt(L)); O->SetStringField(TEXT("at"), FString::Printf(TEXT("%.0f,%.0f,%.0f"), L.X, L.Y, L.Z)); O->SetStringField(TEXT("by"), By);
	if (bDoorF) O->SetBoolField(TEXT("opened_by_f"), true);
	if (!Fs.IsEmpty()) O->SetStringField(TEXT("f_said"), Fs);
	O->SetStringField(TEXT("met"), FString::Printf(TEXT("%.0f,%.0f,%.0f"), Met.X, Met.Y, Met.Z)); O->SetNumberField(TEXT("times"), Sn->Times); O->SetStringField(TEXT("goal"), Goal.Key);
	// (what holds her: the doors on her way and how they stand, how long the way is, how fast she may walk and does)
	TArray<FString> Drs; FVector Was = L;
	for (int32 I = 0; I < P.Num() && I < 40 && Drs.Num() < 4; ++I)
	{
		if (const int32 Dr = S->DoorBetween(S->WorldToLocal(Was), S->WorldToLocal(P[I])); Dr >= 0)
			Drs.Add(FString::Printf(TEXT("door %d at point %d, %.0f cm off, %s, %.2f open%s"), Dr, I, FVector::Dist2D(S->GetDoorLocation(Dr), L), S->IsTargetOpen(true, Dr) ? TEXT("told to open") : TEXT("shut"), S->GetDoorOpenAlpha(Dr), S->IsDoorCell(Dr) ? TEXT(", a cell's") : TEXT("")));
		Was = P[I];
	}
	RDRunStrings(O, TEXT("doors"), Drs); O->SetNumberField(TEXT("points"), P.Num());
	O->SetNumberField(TEXT("may_walk"), RDRunRound(Ch->GetCharacterMovement()->GetMaxSpeed())); O->SetNumberField(TEXT("walks"), RDRunRound(Ch->GetVelocity().Size2D())); O->SetNumberField(TEXT("mode"), (int32)Ch->GetCharacterMovement()->MovementMode);
	Emit(TEXT("snag"), O, true);
	if (Sn->Times < 3) return false;
	// (past what was met, or with nothing met 4 m on: the first point of her way with room for her)
	if (bDoorF) return false;          // (it opens: she walks on)
	for (int32 I = FMath::Max(Past, 0); I < P.Num(); ++I)
		if (FVector::Dist2D(P[I], L) > (Past < 0 ? 400.f : FVector::Dist2D(Met, L) + 100.f) && Fits(P[I], Low, nullptr)) { const FVector To = P[I]; Sn->Times = 0; Goal.Stuck = 0; Rescue(Now, FString::Printf(TEXT("put past what stands in her way: %s"), *By), &To, true); return true; }
	return false;
}

/** put somewhere she could have walked to: the nearest free tile (each time in a row one farther), the start hall after three; or beside At */
void URDRunSim::Rescue(double Now, const FString& Why, const FVector* At, bool bExact)
{
	if (IsWildRun()) { WildRescue(Now, Why, At); return; }
	ARDDungeonGenerator* G = Gen.Get(); ACharacter* Ch = Cast<ACharacter>(Her.Get()); if (!Ch) return;
	const FVector L = Ch->GetActorLocation(), Near = At ? *At : L; FVector To = G->GetStartRoomCenter(); FString Where = TEXT("the start hall");
	if (!At && RescueRow < 3) RescueRow = Now - LastRescueT < 240.0 && FVector::Dist2D(L, LastRescueAt) < 1500.f ? RescueRow + 1 : 0;
	const ARDSection* S = G->GetSection(G->WorldToSection(Near));
	if (At && bExact && S && S->IsWalkableAt27(*At)) { To = *At; Where = FString::Printf(TEXT("%.0f,%.0f"), To.X, To.Y); }
	else if (S && (At || RescueRow < 3))
	{
		TArray<FVector> F; int32 Rm = S->RoomAt(Near);
		if (Rm < 0) { float Bd = 1e9f; for (int32 I = 0; I < S->GetNumRooms(); ++I) if (const float D = FVector::Dist2D(S->GetRoomCenter(I), Near); D < Bd && !G->IsRoomLocked(S->Coord, I)) { Bd = D; Rm = I; } }
		if (Rm >= 0) F = S->GetRoomFreeTiles(Rm);
		// (one that leads on: round 1's two runs were put back into the same pocket among an armoury's racks, and stood another minute)
		if (TArray<FVector> Lead = F.FilterByPredicate([&](const FVector& X) { return LeadsOut(S, X); }); Lead.Num() > 0) F = MoveTemp(Lead);
		F.StableSort([&Near](const FVector& A, const FVector& B) { return FVector::DistSquared2D(A, Near) < FVector::DistSquared2D(B, Near); });
		if (F.Num() > 0) { To = F[FMath::Min(F.Num() - 1, At ? 1 : RescueRow * 4)]; Where = FString::Printf(TEXT("room %d"), Rm); }
		else G->GenerateSectionNow(FIntPoint::ZeroValue);          // (no free tile there: the start hall, which may have been let go)
	}
	else { G->GenerateSectionNow(FIntPoint::ZeroValue); RescueRow = 0; }
	++Rescues; ++TierRescues;
	const TSharedRef<FJsonObject> O = RDRunLine(); O->SetStringField(TEXT("why"), Why); RDRunSec(O, G->WorldToSection(L)); O->SetStringField(TEXT("from"), FString::Printf(TEXT("%.0f,%.0f,%.0f"), L.X, L.Y, L.Z)); O->SetStringField(TEXT("to"), Where);
	O->SetNumberField(TEXT("moved_m"), RDRunRound(FVector::Dist(L, To) / 100.0)); O->SetStringField(TEXT("goal"), FString::Printf(TEXT("%s %s"), RDRunGoalNames[Goal.Kind], *Goal.Key)); O->SetStringField(TEXT("doing"), G->AutoplayDoing);
	Emit(TEXT("rescue"), O, true);
	Cb->BreakOffMoves(); Ch->SetActorLocation(To + FVector(0, 0, Ch->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 10.f), false, nullptr, ETeleportType::TeleportPhysics); Ch->GetCharacterMovement()->StopMovementImmediately(); Cb->ForgetFall();
	LastRescueAt = To; LastRescueT = Now; MovedAt = To; MovedT = Now; G->AutoplayPath.Reset(); G->AutoplayPath.Add(To); G->AutoplayGoal = RDRunFar;
	if (!At) Drop(Now, TEXT("rescued"), 300.0);
	bRepath = true;
}

// ================================================================================================ crafting on the way
/** the stations of a set of rooms (no name: the anvil) */
TArray<TPair<FName, FVector>> URDRunSim::StationsOf(const ARDSection* S) const
{
	const ARDDungeonGenerator* G = Gen.Get(); TArray<TPair<FName, FVector>> Out;
	auto Add = [&](FName N, const TArray<FVector>& P) { for (const FVector& X : P) if (G->WorldToSection(X) == S->Coord) Out.Add({ N, X }); };
	Add(NAME_None, S->GetAnvilPoints());
	if (G->bForge && G->ForgeHeroes.Contains(G->CurrentHero)) Add(TEXT("Forge"), G->GetAllForges());
	if (G->bTables14) { Add(TEXT("Alchemist"), G->GetAllTables14(TEXT("Alchemist"))); Add(TEXT("Librarian"), G->GetAllTables14(TEXT("Librarian"))); }
	if (G->bDungeonOvens) Add(TEXT("Oven"), G->GetAllOvens());
	return Out;
}

/** what a line of the panel is worth to her (0: nothing): what she has never made first, then worn gear mended, her stocks, then what she cannot use broken down */
int32 URDRunSim::WantLine(const TArray<FString>& P) const
{
	const ARDDungeonGenerator* G = Gen.Get(); const URDCombatComponent* C = Cb.Get(); if (P.Num() < 4) return 0;
	if (P[0] == TEXT("recipe"))
	{
		if (P[2] != TEXT("1") || CraftFailed.Contains(P[1])) return 0;
		const int32 Ix = G->FindItem(FName(*P[1])); if (Ix < 0) return 0;
		if (!Crafted.Contains(P[1])) return 4;
		const FRDItemDef& It = G->Items[Ix]; const int32 N = C->GetItemCount(It.Name);
		const int32 Stock = It.Kind == ERDItemKind::Healing ? 8 : It.Kind == ERDItemKind::Mana ? (C->GetMaxMana() > 0.f ? 6 : 0) : It.Kind == ERDItemKind::Food ? 5 : It.Kind == ERDItemKind::Repair ? 3 : It.Kind == ERDItemKind::Scroll ? 2
			: It.Kind == ERDItemKind::Poison35 ? 4 : It.Kind == ERDItemKind::Trap35 ? 6 : 0;          // (the list of 2026-12-31: the Rogue's vials and traps)
		return N < Stock ? 2 : 0;
	}
	if (P[0] == TEXT("mend")) return P.Num() >= 7 && P[3] == TEXT("1") && FCString::Atof(*P[5]) < FCString::Atof(*P[6]) * 0.5f && !CraftFailed.Contains(TEXT("mend ") + P[1]) ? 3 : 0;
	if (P[0] != TEXT("breakdown") || P[3] != TEXT("0") || CraftFailed.Contains(TEXT("break ") + P[1])) return 0;
	if (P[2].StartsWith(TEXT("w")))
	{
		const int32 I = FCString::Atoi(*P[2].Mid(1)); if (!G->Weapons.IsValidIndex(I) || G->Weapons[I].Item.IsNone() || !G->Weapons[I].Slash.IsNone() || I == C->GetWeaponIndex()) return 0;
		float Best = 0.f; for (const FRDWeaponDef& W : G->Weapons) if (!W.bScroll && !(W.bSpell && !W.BoltMesh)) Best = FMath::Max(Best, W.Damage);
		return G->Weapons[I].Damage < Best * 0.7f ? 1 : 0;
	}
	if (!P[2].StartsWith(TEXT("g"))) return 0;
	const FName N(*P[2].Mid(1)); const int32 Ix = G->FindItem(N); if (Ix < 0) return 0;
	const FRDItemDef& It = G->Items[Ix]; auto Of = [G](FName X) { const int32 K = X.IsNone() ? -1 : G->FindItem(X); return K >= 0 ? G->Items[K].Amount : -1.f; };
	if (It.Kind == ERDItemKind::Armour) return N != C->GetWornArmour() && (!G->ArmourRefusal(It, N.ToString()).IsEmpty() || It.Amount < Of(C->GetWornArmour())) ? 1 : 0;
	if (It.Kind == ERDItemKind::Shield) return N != C->GetWornShield() && It.Amount < Of(C->GetWornShield()) ? 1 : 0;
	if (It.Kind == ERDItemKind::Ring) return It.RingKind < ERDRingKind::Echo && N != C->GetWornRing(It.RingKind) && (!G->HeroWearsRing(It.RingKind) || It.Amount < Of(C->GetWornRing(It.RingKind))) ? 1 : 0;
	return 0;
}

/** the line of a station's panel worth most to her (-1: none) */
int32 URDRunSim::BestLine(FName Station, TArray<FString>& OutLine)
{
	URDCombatComponent* C = Cb.Get(); const bool bOpen = C->IsCraftingOpen(); if (!bOpen) C->SetCraftStation(Station);
	const TArray<FString> L = C->GetCraftLines(); if (!bOpen) C->SetCraftStation(NAME_None);
	int32 Best = -1, Bw = 0; for (int32 I = 0; I < L.Num(); ++I) { TArray<FString> P; L[I].ParseIntoArray(P, TEXT("|"), false); if (const int32 W = WantLine(P); W > Bw) { Bw = W; Best = I; OutLine = P; } }
	return Best;
}

void URDRunSim::CloseCraft()
{
	Cb->SetCraftingOpen(false); bCrafting = false; Gen->bAutoplay = true; Gen->AutoplayGoal = RDRunFar; bRepath = true; WatchThings(false); WatchCounts(); MovedT = LastNow;
}

/** at a station with its panel open and autoplay held: a line every fifth of a second, 25 at most */
void URDRunSim::CraftTick(double Now)
{
	URDCombatComponent* C = Cb.Get(); MovedT = Now; if (Now < NextCraft) return;
	NextCraft = Now + 0.2; TArray<FString> P;
	if (!C->IsCraftingOpen() || CraftActs >= 25 || FoeNear(900.f)) { CloseCraft(); return; }
	const int32 I = BestLine(CraftAt, P); if (I < 0) { CloseCraft(); return; }
	++CraftActs; C->MoveCraftCursor(I - C->GetCraftCursor()); const bool bOk = C->GetCraftCursor() == I && C->CraftEntry();
	const TSharedRef<FJsonObject> O = RDRunLine(); O->SetStringField(TEXT("does"), P[0]); O->SetStringField(TEXT("item"), P[1]); O->SetStringField(TEXT("station"), CraftAt.IsNone() ? TEXT("Anvil") : *CraftAt.ToString()); O->SetBoolField(TEXT("made"), bOk); O->SetStringField(TEXT("says"), C->Message);
	Emit(TEXT("craft"), O);
	if (!bOk) CraftFailed.Add(P[0] == TEXT("recipe") ? P[1] : (P[0] == TEXT("mend") ? TEXT("mend ") : TEXT("break ")) + P[1]);
	else if (P[0] == TEXT("recipe")) { Crafted.Add(P[1]); AllCrafts.FindOrAdd(P[1])++; }
}

// ================================================================================================ every recipe, tried
/** the stations of the start set, each opened as F opens it */
void URDRunSim::CraftStations()
{
	ARDDungeonGenerator* G = Gen.Get(); URDCombatComponent* C = Cb.Get(); ACharacter* Ch = Cast<ACharacter>(Her.Get()); ARDSection* S = G->GetSection(FIntPoint::ZeroValue); if (!Ch || !S) return;
	TSet<FName> Said;
	for (const TPair<FName, FVector>& P : StationsOf(S))
	{
		if (Said.Contains(P.Key)) continue;
		// (round it where her body has room, nearest first, as a player walks up to it: from the free tiles' middles none answered)
		const FVector At = P.Value; const int32 Rm = S->RoomAt(At); const float Zf = S->GetRoomCenter(FMath::Max(Rm, 0)).Z; FString Did, Last; FName Got; double Off = 0.0; int32 Stood = 0;
		for (float Rd = 80.f; Rd <= 240.f && !C->IsCraftingOpen(); Rd += 40.f)
			for (int32 K = 0; K < 12 && !C->IsCraftingOpen(); ++K)
			{
				const FVector X = FVector(At.X, At.Y, Zf) + FRotator(0.f, K * 30.f, 0.f).Vector() * Rd; if (S->RoomAt(X) != Rm || !Fits(X, 45.f)) continue;
				++Stood; Ch->SetActorLocation(X + FVector(0, 0, 100), false, nullptr, ETeleportType::TeleportPhysics); Last = G->InteractNearest(X + FVector(0, 0, 100), 260.f); if (!Last.IsEmpty()) Did = Last; Off = Rd;
				if (C->IsCraftingOpen() && C->CraftStation != P.Key) C->SetCraftingOpen(false);          // (another station's)
			}
		const bool bOpen = C->IsCraftingOpen(); Got = C->CraftStation; C->SetCraftingOpen(false);
		if (bOpen && Got == P.Key) { Said.Add(P.Key); StationsHere.Add(P.Key); }
		const TSharedRef<FJsonObject> O = RDRunLine(); O->SetStringField(TEXT("station"), P.Key.IsNone() ? TEXT("Anvil") : *P.Key.ToString()); O->SetBoolField(TEXT("opens"), bOpen && Got == P.Key); O->SetStringField(TEXT("f"), Did); O->SetNumberField(TEXT("stood"), Stood); O->SetNumberField(TEXT("off_cm"), Off); Emit(TEXT("station"), O);
	}
	// (left alone while she makes and tries everything)
	for (ARDMonster* M : G->GetMonsters()) if (IsValid(M) && !M->IsDead() && FVector::Dist2D(M->GetActorLocation(), G->GetStartRoomCenter()) < 30000.f) M->ApplyDamage(1e7f, nullptr);
	Ch->SetActorLocation(G->GetStartRoomCenter() + FVector(0, 0, 100), false, nullptr, ETeleportType::TeleportPhysics);
	StartWeapons = G->Weapons; WatchThings(false);
}

void URDRunSim::CraftMode(double Now)
{
	ARDDungeonGenerator* G = Gen.Get(); URDCombatComponent* C = Cb.Get();
	if (C->IsDead()) { Finish(TEXT("she died among the recipes"), false); return; }
	// (a scroll's cast, a ring's change: a few steps between two recipes)
	if (++CraftWait < 4) return;
	CraftWait = 0; C->BreakOffMoves();
	if (CraftI >= G->Recipes.Num())
	{
		CraftI = 0;
		if (++CraftPass == 1) { G->DebugOpenTiers(G->MaxTier, false); Open = G->GetHighestOpenTier(); return; }
		const TSharedRef<FJsonObject> O = RDRunLine(); O->SetStringField(TEXT("hero"), Hero.ToString()); O->SetNumberField(TEXT("recipes"), G->Recipes.Num());
		O->SetNumberField(TEXT("made_at_the_start"), Made[0]); O->SetNumberField(TEXT("made_granted"), Made[1]); O->SetStringField(TEXT("reason"), TEXT("all recipes tried")); Emit(TEXT("end"), O, true);
		Finish(TEXT("all recipes tried"), true); return;
	}
	CraftOne(CraftI++, CraftPass == 1);
}

/** one recipe at its station's panel: as she stands, or with its recipe learned, its item looted, every part in her pack */
void URDRunSim::CraftOne(int32 Index, bool bGranted)
{
	ARDDungeonGenerator* G = Gen.Get(); URDCombatComponent* C = Cb.Get(); const FRDRecipe Rc = G->Recipes[Index]; const FName St = G->RecipeStation(Rc); const int32 Ix = G->FindItem(Rc.Item);
	const TSharedRef<FJsonObject> O = RDRunLine();
	O->SetStringField(TEXT("item"), Rc.Item.ToString()); O->SetStringField(TEXT("pass"), bGranted ? TEXT("granted") : TEXT("start")); O->SetStringField(TEXT("kind"), Ix >= 0 ? RDRunKindName(G->Items[Ix].Kind) : TEXT("no such item"));
	O->SetStringField(TEXT("station"), St.IsNone() ? TEXT("Anvil") : *St.ToString()); O->SetBoolField(TEXT("station_here"), StationsHere.Contains(St)); O->SetNumberField(TEXT("of_tier"), Rc.Tier);
	// (what it is worth, for the heroes' crafts set side by side)
	if (Ix >= 0)
	{
		const FRDItemDef& It = G->Items[Ix]; O->SetNumberField(TEXT("amount"), RDRunRound(It.Amount, 1000.0)); O->SetNumberField(TEXT("cost"), Rc.Parts.Num());
		if (It.Kind == ERDItemKind::Ring) O->SetStringField(TEXT("slot"), StaticEnum<ERDRingKind>()->GetNameStringByValue((int64)It.RingKind));
		if (It.Kind == ERDItemKind::Armour) O->SetStringField(TEXT("slot"), It.ArmourType);
		if (It.Kind == ERDItemKind::Weapon) O->SetStringField(TEXT("slot"), It.WeaponType);
		if (!It.BuffKind.IsNone()) { O->SetStringField(TEXT("buff"), It.BuffKind.ToString()); O->SetNumberField(TEXT("buff_amount"), RDRunRound(It.BuffAmount, 1000.0)); O->SetNumberField(TEXT("buff_s"), It.BuffSeconds); }
		if (const int32 Si = It.Spell.IsNone() ? -1 : G->FindSpell(It.Spell); Si >= 0) { O->SetStringField(TEXT("slot"), RDSpellTypeName(G->Spells[Si].Type)); O->SetNumberField(TEXT("spell_damage"), RDRunRound(G->Spells[Si].Damage)); O->SetNumberField(TEXT("spell_tier"), G->Spells[Si].Tier); }
	}
	// (the panel makes the first recipe of an item: a second one of the same item is told apart)
	const int32 First = G->Recipes.IndexOfByPredicate([&Rc](const FRDRecipe& X) { return X.Item == Rc.Item; }); if (First != Index) O->SetNumberField(TEXT("same_item_as"), First);
	TArray<FString> Short;
	if (bGranted)
	{
		C->ClearItems(); G->Weapons = StartWeapons; C->ResetWeapons(); C->SetHealth(C->GetMaxHealth());
		if (G->IsLockedRecipe14(Rc.Item) && !G->KnowsRecipe14(Rc.Item)) G->LearnRecipe14(Rc.Item);
		G->NoteLooted(Rc.Item);
		// (of each thing a part takes, as many as it takes: a twin ward wants two of different kinds)
		for (const FRDRecipePart& Pt : Rc.Parts) { for (const FName& N : Pt.AnyOf) C->AddItem(N, Pt.Count); if (C->PartHave(Pt) < Pt.Count) Short.Add(Pt.Label); }
		if (Short.Num() > 0) RDRunStrings(O, TEXT("parts_not_given"), Short);
	}
	const FString No = G->RecipeRefusal(Rc); FString Why = No; bool bMade = false; FName Got;
	if (No.IsEmpty())
	{
		WatchThings(false); const TMap<FName, int32> Before = Things;
		C->SetCraftStation(St); C->SetCraftingOpen(true);
		const TArray<FString> L = C->GetCraftLines(); int32 At = -1;
		for (int32 I = 0; I < L.Num() && At < 0; ++I) { TArray<FString> P; L[I].ParseIntoArray(P, TEXT("|"), false); if (P.Num() > 2 && P[0] == TEXT("recipe") && P[1] == Rc.Item.ToString()) At = I; }
		if (At < 0) Why = TEXT("not among the panel's lines");
		else { C->MoveCraftCursor(At - C->GetCraftCursor()); bMade = C->CraftEntry(); Why = C->Message; }
		C->SetCraftingOpen(false); WatchThings(false);
		for (const TPair<FName, int32>& P : Things) if (P.Value > Before.FindRef(P.Key)) Got = P.Key;
		// (a tome made teaches at once and is never in her pack; gear worn out is mended by a second of its kind)
		if (bMade && Got.IsNone()) Got = Rc.Item;
	}
	const int32 Ps = bGranted ? 1 : 0; ++Tried[Ps]; if (bMade) ++Made[Ps];
	O->SetBoolField(TEXT("made"), bMade); O->SetStringField(TEXT("says"), Why);
	if (bMade)
	{
		FString Uw, How; O->SetStringField(TEXT("got"), Got.ToString()); const bool bUse = TryUse(Got, Uw, How);
		O->SetStringField(TEXT("use"), How); O->SetBoolField(TEXT("usable"), bUse); O->SetStringField(TEXT("use_says"), Uw);
	}
	Emit(TEXT("recipe"), O);
}

/** can she wear, wield, drink or read it: tried, hurt and without mana so that a potion has something to do */
bool URDRunSim::TryUse(FName Item, FString& Why, FString& How)
{
	ARDDungeonGenerator* G = Gen.Get(); URDCombatComponent* C = Cb.Get(); const int32 Ix = G->FindItem(Item);
	C->BreakOffMoves(); C->Message.Reset();
	// (one made for her hero is among her weapons)
	if (const int32 W = G->Weapons.IndexOfByPredicate([Item](const FRDWeaponDef& X) { return X.Item == Item && !X.bScroll; }); W >= 0) { How = TEXT("wield"); C->SelectWeapon(W); Why = C->Message; return C->GetWeaponIndex() == W; }
	if (Ix < 0 && G->PotionFamily29(Item) < 0 && G->WardFamily29(Item) < 0) { How = TEXT("none"); Why = TEXT("no such item"); return false; }
	const ERDItemKind K = Ix >= 0 ? G->Items[Ix].Kind : ERDItemKind::Component;
	if (Ix >= 0 && K == ERDItemKind::Component && !G->SocketStones16.Contains(Item) && G->WardFamily29(Item) < 0 && G->PotionFamily29(Item) < 0) { How = TEXT("material"); Why = TEXT("a part of other recipes"); return true; }
	if (K == ERDItemKind::Tome && C->GetItemCount(Item) <= 0) { How = TEXT("read"); Why = C->Message; return Ix >= 0 && (C->KnowsSpell(G->Items[Ix].Spell) || C->GetSecondaryRank(G->Items[Ix].Spell) > 0); }
	C->SetHealth(C->GetMaxHealth() * 0.4f); if (C->GetMaxMana() > 0.f) C->SetMana(0.f);
	if (K == ERDItemKind::Repair)
	{
		// (worn gear for it to mend: a set of each weight, a found weapon of hers)
		How = TEXT("mend"); TSet<int32> Had;
		for (const FRDItemDef& It : G->Items) if (It.Kind == ERDItemKind::Armour && It.Durability > 0.f && !Had.Contains((int32)It.ArmourWeight)) { Had.Add((int32)It.ArmourWeight); C->AddItem(It.Name, 1); C->ArmourWear.Add(It.Name, It.Durability * 0.2f); }
		for (const FRDItemDef& It : G->Items) if (It.Kind == ERDItemKind::Weapon && It.Durability > 0.f && It.WeaponFits.ContainsByPredicate([G](const FRDWeaponFit& F) { return F.Hero == G->CurrentHero; })) { C->AddItem(It.Name, 1); break; }
		for (int32 I = 0; I < G->Weapons.Num(); ++I) if (!G->Weapons[I].Item.IsNone() && C->Wear.IsValidIndex(I)) C->Wear[I] = G->Weapons[I].Durability * 0.2f;
		if (!C->BeginRepair(Item)) { Why = C->Message; return false; }
		const bool bOk = C->GetRepairLines().Num() > 0 && C->RepairEntry(0); Why = C->Message; if (!bOk) C->CancelRepair();
		return bOk;
	}
	How = K == ERDItemKind::Armour || K == ERDItemKind::Shield || K == ERDItemKind::Ring ? TEXT("wear") : K == ERDItemKind::Torch || K == ERDItemKind::Light ? TEXT("hold") : K == ERDItemKind::Scroll || K == ERDItemKind::Tome || K == ERDItemKind::Recipe || K == ERDItemKind::Book ? TEXT("read")
		: G->SocketStones16.Contains(Item) || G->WardFamily29(Item) >= 0 ? TEXT("set") : K == ERDItemKind::Weapon ? TEXT("wield") : TEXT("drink");
	if (How == TEXT("set") && C->GetWornArmour().IsNone())
		// (something to set it in)
		for (const FRDItemDef& It : G->Items) if (It.Kind == ERDItemKind::Armour && G->ArmourRefusal(It, It.Name.ToString()).IsEmpty()) { C->AddItem(It.Name, 1); if (C->WearArmour(It.Name)) break; }
	const bool bOk = C->UseItem(Item); Why = C->Message; return bOk;
}

// ================================================================================================ every feature, tried
/** what her hero can have, one trial each, a plain one between every thirty (how far two alike lie apart) */
void URDRunSim::TrialList()
{
	ARDDungeonGenerator* G = Gen.Get(); URDCombatComponent* C = Cb.Get(); Trials.Reset(); StartWeapons = G->Weapons;
	TArray<FTrial> L; auto Add = [&](const TCHAR* Group, FName N, int32 Tier = 0) { if (!N.IsNone() && (TrialOnly.Num() == 0 || TrialOnly.Contains(Group)) && !L.ContainsByPredicate([&](const FTrial& X) { return X.Group == Group && X.Name == N; })) L.Add({ Group, N, Tier }); };
	auto TierOf = [](const FRDItemDef& It) { int32 T = 0; for (const int32 X : It.Tiers) T = T == 0 ? X : FMath::Min(T, X); return T; };
	for (const FRDWeaponDef& W : G->Weapons) if (!W.bScroll && !W.bUnarmed15 && W.Attacks.Num() > 0) Add(W.bSpell && !W.BoltMesh ? TEXT("spell") : TEXT("weapon"), W.bSpell && !W.BoltMesh && G->Spells.IsValidIndex(W.SpellIndex) ? G->Spells[W.SpellIndex].Name : W.Name);
	for (const FRDItemDef& It : G->Items)
	{
		// (what the tiers of this dungeon, or a recipe of it, may give)
		const int32 T = TierOf(It); if (T > FMath::Max(G->MaxTier, 5) && It.Kind != ERDItemKind::Tome) continue;          // (every spell, the later dungeons' too: the list of 2026-12-31)
		if (It.Weight <= 0.f && !G->Recipes.ContainsByPredicate([&It](const FRDRecipe& X) { return X.Item == It.Name && X.Tier <= 5; }) && It.Kind != ERDItemKind::Tome) continue;
		switch (It.Kind)
		{
		case ERDItemKind::Weapon: if (It.WeaponFits.ContainsByPredicate([G](const FRDWeaponFit& F) { return F.Hero == G->CurrentHero; })) Add(TEXT("weapon"), It.Name, T); break;
		case ERDItemKind::Tome: if (const int32 Si = G->FindSpell(It.Spell); Si >= 0 && G->HeroCanLearnSpell(G->Spells[Si])) Add(TEXT("spell"), G->Spells[Si].Name, G->Spells[Si].Slot); break;
		case ERDItemKind::Scroll: if (const int32 Si = G->FindSpell(It.Spell); Si >= 0 && G->HeroReadsScroll(G->Spells[Si].Type)) Add(TEXT("scroll"), It.Name, G->Spells[Si].Tier); break;
		case ERDItemKind::Ring: if (It.RingKind >= ERDRingKind::Echo || G->HeroWearsRing(It.RingKind)) Add(TEXT("ring"), It.Name, T); break;
		case ERDItemKind::Armour: if (G->ArmourRefusal(It, It.Name.ToString()).IsEmpty()) Add(TEXT("armour"), It.Name, T); break;
		case ERDItemKind::Shield: Add(TEXT("shield"), It.Name, T); break;
		case ERDItemKind::Slash: if (G->HeroSlashes()) Add(TEXT("slash"), It.Name, T); break;
		case ERDItemKind::Healing: case ERDItemKind::Mana: case ERDItemKind::Speed: case ERDItemKind::Food: case ERDItemKind::Torch: case ERDItemKind::Light: Add(TEXT("item"), It.Name, T); break;
		// (the list of 2026-12-31: the Rogue's vials and traps)
		case ERDItemKind::Poison35: if (G->CurrentHero == TEXT("Rogue")) Add(TEXT("poison"), It.Name, T); break;
		case ERDItemKind::Trap35: if (G->CurrentHero == TEXT("Rogue")) Add(TEXT("trap"), It.Name, T); break;
		default: break;
		}
	}
	// (what a boss teaches her, no tome and no item: the castle's (LockedWeapons, some a tier) and the later dungeons' (LaterWeapons, one each):
	// the Summoner's summonings, the Rogue's bolts, the Martial Artist's chi attacks; of_tier: the tier they come after)
	if (const FRDHeroDef* H = G->FindHero(G->CurrentHero))
	{
		auto Earned = [&](const FRDWeaponDef& W, int32 Tier) { const bool bCall = W.bSpell && G->Spells.IsValidIndex(W.SpellIndex) && G->Spells[W.SpellIndex].Kind == ERDSpellKind::Summon; Add(bCall ? TEXT("summon") : TEXT("earned"), W.Name, Tier); };
		for (const FRDWeaponDef& W : G->Weapons) if (W.bSpell && G->Spells.IsValidIndex(W.SpellIndex) && G->Spells[W.SpellIndex].Kind == ERDSpellKind::Summon) Earned(W, 0);
		for (int32 K = 0; K < H->LockedWeapons.Num(); ++K) Earned(H->LockedWeapons[K], K / FMath::Max(H->UnlockPerBoss, 1) + 1);
		for (int32 K = 0; K < H->LaterWeapons.Num(); ++K) Earned(H->LaterWeapons[K], (K + 2) * 5);
	}
	for (const TPair<FName, FRDSocket16>& P : G->SocketStones16) Add(TEXT("socket"), P.Key);
	for (const FRDSecondaryDef& D : G->Secondaries) if (D.Hero == G->CurrentHero) Add(TEXT("ability"), D.Name, D.Slot);
	// (hurt and empty with nothing taken: what comes back by itself)
	if (L.ContainsByPredicate([](const FTrial& X) { return X.Group == TEXT("item"); })) L.Insert({ TEXT("item"), TEXT("nothing"), 0 }, 0);
	const FTrial Plain = { TEXT("plain"), TEXT("plain"), 0 }, Dressed = { TEXT("plain"), TEXT("armour"), 0 };
	Trials = { Plain, Plain, Plain, Dressed, Dressed };
	for (int32 I = 0; I < L.Num(); ++I) { if (I > 0 && I % 30 == 0) Trials.Add(Plain); Trials.Add(L[I]); }
	Trials.Add(Plain); Trials.Add(Dressed);
	// (the foes: of the highest tier open that has a kind of its own (the castle has none at 5), the kind named or the first by its name)
	if (TrialFoe.IsNone()) { TArray<FString> N; for (int32 Of = FMath::Clamp(Open, 1, 5); Of > 0 && N.Num() == 0; --Of) for (const FRDMonsterDef& D : G->Monsters) if (D.Mesh && D.Tier == Of && D.Weight > 0.f && !D.bShoots && !D.bHeals && !D.bSkyBeam) N.Add(D.Name.ToString()); N.Sort(); if (N.Num() > 0) TrialFoe = FName(*N[0]); }
	else if (!G->Monsters.ContainsByPredicate([&](const FRDMonsterDef& D) { return D.Name == TrialFoe; })) { if (const FRDMonsterDef* D = G->Monsters.FindByPredicate([&](const FRDMonsterDef& X) { return X.Mesh && X.Title == TrialFoe.ToString(); })) TrialFoe = D->Name; }          // (named as the game shows it)
	const TSharedRef<FJsonObject> O = RDRunLine(); O->SetNumberField(TEXT("trials"), Trials.Num()); O->SetStringField(TEXT("foe"), TrialFoe.ToString()); O->SetNumberField(TEXT("pack"), TrialPack); O->SetNumberField(TEXT("seconds"), TrialSecs); Emit(TEXT("trials"), O, true);
	// (mana enough for the dearest spell: it is given back at every step, and a hundred left five of them never cast)
	if (G->PlayerMaxMana > 0.f) { float Most = 0.f; for (const FRDSpellDef& D : G->Spells) Most = FMath::Max(Most, D.Mana); G->PlayerMaxMana = FMath::Max(G->PlayerMaxMana, Most + 20.f); }
	C->SetScriptedOnly(true); WatchThings(false); TrialI = 0; TrialStep = 0;
}

/** the first weapon or spell of hers that strikes on its own */
int32 URDRunSim::BaseWeapon() const
{
	return Gen->Weapons.IndexOfByPredicate([](const FRDWeaponDef& W) { return !W.bUnarmed15 && !W.bAlongside && !W.bScroll && W.Attacks.Num() > 0; });
}

/** the thing given and put on; what can only be used in the fight itself (a scroll, an ability) is used there. Says why not */
bool URDRunSim::TrialGive(const FTrial& T, FString& Says)
{
	ARDDungeonGenerator* G = Gen.Get(); URDCombatComponent* C = Cb.Get(); TrialWith = BaseWeapon(); TrialUse = false; C->Message.Reset(); bool bOk = true;
	auto Dress = [&]()
	{
		for (const FRDItemDef& It : G->Items) if (It.Kind == ERDItemKind::Armour && It.Weight > 0.f && G->ArmourRefusal(It, It.Name.ToString()).IsEmpty()) { C->AddItem(It.Name, 1); if (C->WearArmour(It.Name)) return true; }
		return false;
	};
	auto ByItem = [&](FName N) { return G->Weapons.IndexOfByPredicate([N](const FRDWeaponDef& W) { return W.Item == N && !W.bScroll; }); };
	auto BySpell = [&](FName N) { const int32 Si = G->FindSpell(N); return G->Weapons.IndexOfByPredicate([N, Si](const FRDWeaponDef& W) { return !W.bScroll && ((Si >= 0 && W.SpellIndex == Si) || W.Name == N); }); };
	if (T.Group == TEXT("plain")) { if (T.Name == TEXT("armour")) bOk = Dress(); }
	else if (T.Group == TEXT("weapon"))
	{
		int32 I = StartWeapons.IndexOfByPredicate([&T](const FRDWeaponDef& W) { return W.Name == T.Name; });
		if (I < 0) { C->AddItem(T.Name, 1); I = ByItem(T.Name); }
		bOk = I >= 0; if (bOk) TrialWith = I;
	}
	else if (T.Group == TEXT("summon") || T.Group == TEXT("earned"))
	{
		// (as a boss gives it: her own list's weapon, with its clip, joins hers)
		auto At = [&]() { return G->Weapons.IndexOfByPredicate([&T](const FRDWeaponDef& W) { return W.Name == T.Name; }); }; int32 I = At();
		if (const FRDHeroDef* H = G->FindHero(G->CurrentHero); H && I < 0)
		{
			const FRDWeaponDef* W = H->LockedWeapons.FindByPredicate([&T](const FRDWeaponDef& X) { return X.Name == T.Name; }); if (!W) W = H->LaterWeapons.FindByPredicate([&T](const FRDWeaponDef& X) { return X.Name == T.Name; });
			if (W) { G->Weapons.Add(*W); C->SyncWear(); C->UpdateManaShares(); I = At(); }
		}
		bOk = I >= 0; if (bOk) TrialWith = I;
	}
	else if (T.Group == TEXT("spell"))
	{
		int32 I = BySpell(T.Name);
		if (I < 0) { for (const FRDItemDef& It : G->Items) if (It.Kind == ERDItemKind::Tome && It.Spell == T.Name) { C->AddItem(It.Name, 1); if (BySpell(T.Name) < 0) C->UseItem(It.Name); break; } if (BySpell(T.Name) < 0) C->LearnSpell(T.Name); I = BySpell(T.Name); }
		bOk = I >= 0; if (bOk) TrialWith = I;
	}
	else if (T.Group == TEXT("scroll") || T.Group == TEXT("poison") || T.Group == TEXT("trap")) { C->AddItem(T.Name, 1); TrialUse = true; }
	else if (T.Group == TEXT("ability"))
	{
		const FRDSecondaryDef* D = G->Secondaries.FindByPredicate([&T](const FRDSecondaryDef& X) { return X.Name == T.Name; }); FName Sp;
		if (D && D->bChoosesSpell) for (const FRDWeaponDef& W : G->Weapons) if (W.bSpell && !W.BoltMesh && G->Spells.IsValidIndex(W.SpellIndex)) { Sp = G->Spells[W.SpellIndex].Name; break; }
		bOk = D && C->SetSecondaryRank(T.Name, 1, Sp); TrialUse = D && D->Kind != ERDSecondaryKind::Passive;
	}
	else if (T.Group == TEXT("slash"))
	{
		const int32 I = G->Weapons.IndexOfByPredicate([](const FRDWeaponDef& W) { return !W.bAlongside && !W.bScroll && !W.bSpell; }); C->AddItem(T.Name, 1);
		bOk = I >= 0 && C->ApplySlash(T.Name, I); if (bOk) TrialWith = I;
	}
	else if (T.Group == TEXT("socket")) { Dress(); C->AddItem(T.Name, 1); bOk = C->SetSocket16(T.Name); }
	else if (T.Group == TEXT("ring")) { C->AddItem(T.Name, 1); bOk = C->WearRing(T.Name); }
	else if (T.Group == TEXT("armour")) { C->AddItem(T.Name, 1); bOk = C->WearArmour(T.Name); }
	else if (T.Group == TEXT("shield")) { C->AddItem(T.Name, 1); bOk = C->WearShield(T.Name); }
	else if (T.Name == TEXT("nothing")) { C->SetHealth(C->GetMaxHealth() * 0.4f); if (C->GetMaxMana() > 0.f) C->SetMana(0.f); }
	else { FString How; C->AddItem(T.Name, 1); bOk = TryUse(T.Name, Says, How); }
	Says = C->Message; return bOk;
}

/** what the trial's foes have left together: what they lose holds what a mark, a curse, acid and an ally add to her blows (DamageDealt does not) */
static double RDRunFoesHp(const ARDDungeonGenerator* G, const FVector& At)
{
	double Sum = 0.0; for (const ARDMonster* M : G->GetMonsters()) if (IsValid(M) && !M->IsDead() && !M->IsAlly() && FVector::Dist2D(M->GetActorLocation(), At) < 30000.0) Sum += M->GetHealth();          // (as far as Clear's: a Displacer's foes, set down elsewhere, were counted as slain)
	return Sum;
}

/** a trial: everything taken away, foes that do not fall (and one fallen, for what wants a corpse), the thing given; then a blow whenever she can make one */
void URDRunSim::TrialMode(double Now)
{
	ARDDungeonGenerator* G = Gen.Get(); URDCombatComponent* C = Cb.Get(); ACharacter* Ch = Cast<ACharacter>(Her.Get()); if (!Ch || Now < TrialWait) return;
	if (C->IsDead()) { TrialFell = true; return; }          // (she comes back by herself; the trial goes on)
	const FVector Ctr = G->GetStartRoomCenter();
	auto Clear = [&]() { for (ARDMonster* M : G->GetMonsters()) if (IsValid(M) && !M->IsDead() && FVector::Dist2D(M->GetActorLocation(), Ctr) < 30000.f) M->ApplyDamage(1e9f, nullptr); for (ARDMonster* A : G->GetAllies()) if (IsValid(A)) A->Destroy(); };
	if (TrialStep == 0)
	{
		if (TrialI >= Trials.Num())
		{
			const TSharedRef<FJsonObject> O = RDRunLine(); O->SetStringField(TEXT("hero"), Hero.ToString()); O->SetNumberField(TEXT("trials"), Trials.Num()); O->SetStringField(TEXT("reason"), TEXT("all trials done")); Emit(TEXT("end"), O, true);
			Finish(TEXT("all trials done"), true); return;
		}
		C->BreakOffMoves(); Clear(); C->ClearItems(); G->Weapons = StartWeapons; C->ResetWeapons(); C->ForgetFall(); G->ClearTraps35(); TrialFell = false;
		// (what the last thing left on her: a draught's minutes, a ward's)
		C->Effects.Reset(); C->ResistTerms29.Reset(); C->UpdateWalkSpeed();
		Ch->SetActorLocationAndRotation(Ctr + FVector(0, 0, 100), FRotator::ZeroRotator, false, nullptr, ETeleportType::TeleportPhysics); Ch->GetCharacterMovement()->StopMovementImmediately();
		// (longer than any blow in the air, and past the cooldown a spell of the last trial had: ClearItems forgets those)
		TrialStep = 1; TrialWait = Now + 1.5; return;
	}
	if (TrialStep == 1)
	{
		const FTrial& T = Trials[TrialI]; Clear();
		FMath::RandInit(Seed); FMath::SRandInit(Seed); C->SeedSpells(Seed); ARDMonster::NextSimId = 100000;
		C->SetHealth(C->GetMaxHealth()); C->SetMana(C->GetMaxMana()); C->SetDexEnergy(C->GetMaxDexEnergy());
		TrialSays.Reset(); TrialOk = TrialGive(T, TrialSays);
		TrialGain = TrialGainMana = 0.f; TrialStep = 4;
		// (a potion or a meal was taken hurt and empty: what is back after four seconds)
		if (T.Group == TEXT("item")) { TrialWait = Now + 4.0; return; }
	}
	if (TrialStep == 4)
	{
		if (Trials[TrialI].Group == TEXT("item")) { TrialGain = C->GetHealth() - C->GetMaxHealth() * 0.4f; TrialGainMana = C->GetMana(); }
		C->SetHealth(C->GetMaxHealth()); C->SetMana(C->GetMaxMana()); C->SetDexEnergy(C->GetMaxDexEnergy());
		if (G->Weapons.IsValidIndex(TrialWith)) C->SelectWeapon(TrialWith);
		const FVector Feet = Ctr + FVector(0, 0, 10); int32 Laid = 0;
		for (int32 K = 0; K <= TrialPack; ++K)
		{
			const bool bCorpse = K == TrialPack;
			if (ARDMonster* M = G->SpawnMonsterNamed(TrialFoe, Feet + FRotator(0.f, (bCorpse ? 0.5f : (float)K) * 360.f / TrialPack, 0.f).Vector() * (bCorpse ? 220.f : 320.f), FMath::Clamp(Open, 1, 5), bCorpse ? 1.f : 2000.f, 1.f, 1.f))
			{ if (bCorpse) M->ApplyDamage(1e9f, nullptr); else ++Laid; }
		}
		if (Laid == 0) { TrialSays = TEXT("no foe was laid"); if (TrialI == 0) { Finish(FString::Printf(TEXT("no foe could be laid: %s"), *TrialFoe.ToString()), false); return; } }
		TrialStep = 2; TrialWait = Now + 0.7; return;
	}
	if (TrialStep == 2)
	{
		TrialT0 = Now; TrialAlly0 = G->AllyDealt34; TrialHp0 = RDRunFoesHp(G, G->GetStartRoomCenter()); TrialDealt0 = C->DamageDealt; TrialTaken0 = C->DamageTaken; TrialAtt0 = C->AttacksMade; TrialHit0 = C->HitsLanded; TrialTook0 = C->HitsTaken; TrialSpent = 0.f; PrevMana = C->GetMana(); LastSeen = Now; TrialTypes.Reset(); TrialStep = 3; TrialUsed = false; TrialNextUse = Now;
	}
	const FTrial& T = Trials[TrialI];
	// ---- the fight: hurt but never felled, her mana counted and given back
	for (const ARDDungeonGenerator::FHitText& X : G->HitTexts) if (X.Time > (float)LastSeen && !X.bOnPlayer) TrialTypes.FindOrAdd(RDDamageTypeName(X.Type29)) += X.Amount;
	LastSeen = Now; TrialSpent += FMath::Max(0.f, PrevMana - C->GetMana()); C->SetMana(C->GetMaxMana()); PrevMana = C->GetMana();
	if (C->GetHealth() < C->GetMaxHealth() * 0.5f) C->SetHealth(C->GetMaxHealth());
	if (Now - TrialT0 < TrialSecs)
	{
		if (C->IsAttacking() || C->IsRolling()) return;
		if (TrialUse && !TrialUsed)
		{
			if (Now < TrialNextUse) return;
			TrialNextUse = Now + 0.5; TrialUsed = T.Group == TEXT("scroll") ? C->ReadScroll(T.Name) : T.Group == TEXT("poison") ? C->CoatWeapon35(T.Name, TrialWith) : T.Group == TEXT("trap") ? C->LayTrap35(T.Name) : C->UseSecondary(T.Name); TrialSays = C->Message;
			if (TrialUsed || Now - TrialT0 < 3.0) return;          // (three seconds of asking, then she fights without it)
		}
		// (a scroll's harm is its own: she does not strike beside it)
		if (T.Group != TEXT("scroll") && TrialWith >= 0) C->StartAttackWith(TrialWith);
		return;
	}
	const double Secs = Now - TrialT0; const TSharedRef<FJsonObject> O = RDRunLine(); const bool bUsed = TrialOk && (!TrialUse || TrialUsed);
	O->SetStringField(TEXT("group"), T.Group); O->SetStringField(TEXT("name"), T.Name.ToString()); O->SetNumberField(TEXT("of_tier"), T.Tier); O->SetBoolField(TEXT("used"), bUsed); O->SetStringField(TEXT("says"), TrialSays);
	O->SetStringField(TEXT("beside"), T.Group == TEXT("socket") || T.Name == TEXT("armour") ? TEXT("armour") : TEXT("plain")); O->SetStringField(TEXT("with"), G->Weapons.IsValidIndex(TrialWith) ? G->Weapons[TrialWith].Name.ToString() : FString());
	O->SetNumberField(TEXT("secs"), RDRunRound(Secs)); O->SetNumberField(TEXT("blows"), C->AttacksMade - TrialAtt0); O->SetNumberField(TEXT("landed"), C->HitsLanded - TrialHit0); O->SetNumberField(TEXT("dealt"), RDRunRound(C->DamageDealt - TrialDealt0)); O->SetNumberField(TEXT("lost"), RDRunRound(FMath::Max(0.0, TrialHp0 - RDRunFoesHp(G, G->GetStartRoomCenter()))));
	O->SetNumberField(TEXT("hits_taken"), C->HitsTaken - TrialTook0); O->SetNumberField(TEXT("taken"), RDRunRound(C->DamageTaken - TrialTaken0)); O->SetNumberField(TEXT("mana"), RDRunRound(TrialSpent)); RDRunTally(O, TEXT("types"), TrialTypes);
	if (T.Group == TEXT("item")) { O->SetNumberField(TEXT("hp_back"), RDRunRound(TrialGain)); O->SetNumberField(TEXT("mana_back"), RDRunRound(TrialGainMana)); }
	O->SetNumberField(TEXT("max_hp"), RDRunRound(C->GetMaxHealth())); O->SetNumberField(TEXT("max_mana"), RDRunRound(C->GetMaxMana())); O->SetNumberField(TEXT("speed"), RDRunRound(Ch->GetCharacterMovement()->GetMaxSpeed())); O->SetBoolField(TEXT("fell"), TrialFell);
	int32 Allies = 0; for (const ARDMonster* M : G->GetAllies()) if (IsValid(M) && !M->IsDead()) ++Allies;
	O->SetNumberField(TEXT("allies"), Allies); O->SetNumberField(TEXT("allies_dealt"), RDRunRound(G->AllyDealt34 - TrialAlly0));
	Emit(TEXT("trial"), O); ++TrialI; TrialStep = 0;
}
