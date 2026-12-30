// The user's list of 2026-12-28 (docs/improvements34.txt; the plan docs/improvements34_plan.md), PR 11: the wasteland's bunkers are dungeons.
//   - A bunker (the scenery kind w32_bunker of SourceArt/list32/places32.json: a round steel door in a bank of earth) was a door she could only
//     knock at; three of the dead came up. Now four to six guards stand before it, of the kinds the generator names for the land's tier
//     (BunkerGuardLines34, 988 wild, from SourceArt/list34/bunker34.json). They are laid as she comes within 60 m, taken away past 400 m, and one
//     killed stays dead for good (WildKilled, keys of their own). F at the door says how many are left; with none left F takes her in.
//   - Inside is one level for every bunker (988 saveas, level: a Save As copy of the castle in the Bunker and BunkerDeep themes), as the caves under
//     the towers are (RDList15h.cpp): the key "bunker:<the place's id>" (the id holds its cell), the land's tier T and its land's name in the game
//     instance. Two tiers: T and T + 1 of the game (both 30 at 30); the second opens by the castle's own rule (its share of the
//     first's rooms, monsters and chests), and the bunker's one boss is set then, in a room of the first she has seen.
//   - The castle's own systems are off by name there (NoCastle34): the key chain, the final boss, the arena, the throne room and its usurper, the
//     cells, the bosses' unique rewards. Its monsters are BunkerKindLines34's by tier band, else the wilds' kinds of the tier.
//   - A bunker whose boss is dead is marked on the wilds' maps (IsBunkerCleared34).
//   rd.Bunkers34 0: the door as before (the knock, the three dead, once). rd.GoToBunker [tier]: into the nearest one from anywhere out of doors.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "RD/RDGameInstance.h"
#include "RD/RDCombat.h"
#include "RD/RDMonster.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDBunker34, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDBunkers34(TEXT("rd.Bunkers34"), 1, TEXT("The wasteland's bunkers are dungeons: guards before the door, F goes in once they are dead (1), or the door that is only knocked at, as before (0)"));

	// (WildKilled's ranges: 1 to 16 << 40 are taken (RDList23d.cpp's list); a bunker's guards 17: its place's id x 8 + the guard)
	constexpr int64 RDB34GuardKeys = 17LL << 40;
	constexpr float RDB34LayCm = 6000.f, RDB34DropCm = 40000.f;
	const FName RDB34Kind(TEXT("w32_bunker"));

	int64 RDB34Key(int32 Id, int32 Guard) { return RDB34GuardKeys + (int64)(uint32)Id * 8 + Guard; }
	FString RDB34DungeonKey(int32 Id) { return FString::Printf(TEXT("bunker:%d"), Id); }
}

bool ARDDungeonGenerator::Bunkers34On() { return CVarRDBunkers34.GetValueOnAnyThread() != 0; }

void ARDDungeonGenerator::KindsOfLines34(const TArray<FString>& Lines, int32 GameTier, bool bWeighed, TArray<int32>& Out, FString* Title) const
{
	// "<from tier>|<to tier>|<name>,<name>*,...|<title>": every line whose band holds the tier; a name ending in * is every kind whose name begins so
	// (the raiders' fourteen bodies are Raider_Rifle32_1, _2, ...)
	Out.Reset();
	for (const FString& L : Lines)
	{
		TArray<FString> F; L.ParseIntoArray(F, TEXT("|"), false);
		if (F.Num() < 3 || GameTier < FCString::Atoi(*F[0]) || GameTier > FCString::Atoi(*F[1])) continue;
		if (Title && F.Num() > 3 && !F[3].IsEmpty()) *Title = F[3];
		TArray<FString> Names; F[2].ParseIntoArray(Names, TEXT(","), true);
		for (const FString& N : Names)
		{
			const bool bPart = N.EndsWith(TEXT("*"));
			const FString Nm = bPart ? N.LeftChop(1) : N;
			for (int32 K = 0; K < Monsters.Num(); ++K)
			{
				const FRDMonsterDef& D = Monsters[K];
				if (!D.Mesh || (bWeighed && D.Weight <= 0.f)) continue;
				const FString Dn = D.Name.ToString();
				if (bPart ? Dn.StartsWith(Nm, ESearchCase::CaseSensitive) : Dn == Nm) Out.AddUnique(K);
			}
		}
	}
}

void ARDDungeonGenerator::BunkerKinds34(int32 GameTier, TArray<int32>& Out, bool bDeep) const
{
	// (worked out once a tier: the level asks at every spawn and every mean of the factors)
	const int32 CacheKey = GameTier + (bDeep ? 100 : 0);
	if (const TArray<int32>* C = BunkerKindsCache34.Find(CacheKey)) { Out = *C; return; }
	// (PR 12: the second tier's own lines: the soldiers and the aliens under the lost)
	if (bDeep && BunkerDeepLines34.Num() > 0) KindsOfLines34(BunkerDeepLines34, GameTier, true, Out);
	if (Out.Num() == 0) KindsOfLines34(BunkerKindLines34, GameTier, true, Out);
	if (Out.Num() == 0)
	{
		UE_LOG(LogRDBunker34, Warning, TEXT("RDBUNKER34 no kind of the bunkers' own at tier %d: the wilds' kinds of it"), GameTier);
		for (int32 T = FMath::Clamp(GameTier, 1, GameTierMax); T >= 1 && Out.Num() == 0; --T)
			for (int32 K = 0; K < Monsters.Num(); ++K)
			{
				const FRDMonsterDef& D = Monsters[K];
				if (D.Mesh && D.Weight > 0.f && D.WildTierMax > 0 && T >= D.WildTierMin && T <= D.WildTierMax) Out.Add(K);
			}
	}
	BunkerKindsCache34.Add(CacheKey, Out);
}

// ------------------------------------------------------------------------------------------------ the level
void ARDDungeonGenerator::ApplyBunker34()
{
	const URDGameInstance* GI = URDGameInstance::Of(this);
	int32 Asked = 0; FParse::Value(FCommandLine::Get(), TEXT("-RDBunkerTier34="), Asked);          // (a game started on this map: the headless fights)
	const int32 T = FMath::Clamp(GI && GI->BunkerTier34 > 0 ? GI->BunkerTier34 : Asked > 0 ? Asked : BunkerDefaultTier34, 1, GameTierMax);
	DungeonKey = GI && !GI->BunkerKey34.IsEmpty() ? GI->BunkerKey34 : FString(TEXT("bunker:test"));
	// (its first tier is the game's T, its second T + 1, none past the game's last)
	DungeonTierBase = T - 1; DungeonTierCap = FMath::Min(T + 1, GameTierMax);
	MaxTier = 2;
	bFinalBossOn = false;
	BunkerKindsCache34.Reset();
	UE_LOG(LogRDBunker34, Log, TEXT("RDBUNKER34 the bunker %s: tiers %d and %d of the game"), *DungeonKey, GlobalTier(1), GlobalTier(2));
}

FString ARDDungeonGenerator::GetBunker34() const
{
	const URDGameInstance* GI = URDGameInstance::Of(this);
	const int32 Done = GI ? GI->GetCounter(URDGameInstance::DungeonCounter(DungeonKey, TEXT("bossdone:2"))) : -1;          // (OnTierOpened(2) sets the boss "of tier 2")
	return FString::Printf(TEXT("%s|%d|%d|%d|%d|%d|%s|%d|%d|%d|%s"), *DungeonKey, bBunker34 ? 1 : 0, MaxTier, GlobalTier(1), GlobalTier(2), DungeonTierCap, *DungeonTitle, bFinalBossOn ? 1 : 0,
		Done, IsTierOpen(2) ? 1 : 0, GI ? *GI->ReturnTown : TEXT(""));
}

FString ARDDungeonGenerator::DebugBunkerTier34(int32 T)
{
	if (!bBunker34) return FString();
	if (URDGameInstance* GI = URDGameInstance::Of(this)) { GI->BunkerKey34 = TEXT("bunker:test"); GI->BunkerTier34 = FMath::Clamp(T, 1, GameTierMax); }
	ApplyBunker34();
	return GetBunker34();
}

TArray<FString> ARDDungeonGenerator::GetBunkerKinds34(int32 GameTier, bool bDeep) const
{
	TArray<int32> K; TArray<FString> Out;
	BunkerKinds34(GameTier, K, bDeep);
	for (const int32 I : K) Out.Add(Monsters[I].Name.ToString());
	return Out;
}

// ------------------------------------------------------------------------------------------------ the door, in the wilds
bool ARDDungeonGenerator::IsBunkerDoor34(const FSceneryUse& U) const
{
	if (!Bunkers34On() || BunkerLevel34.IsEmpty() || !WildSceneryKinds.IsValidIndex(U.Kind)) return false;
	const FRDWildSceneryKind& K = WildSceneryKinds[U.Kind];
	return K.Name == RDB34Kind && K.Uses.IsValidIndex(U.Use) && K.Uses[U.Use].Contains(TEXT("bunker door"));
}

bool ARDDungeonGenerator::FindBunker34(int32 Id, FBunker34& B) const
{
	// (the place as the world makes it: its middle, the way its door faces (the frame's +X), the tier of its land; the guards' number a draw of the place)
	FRDWildPlace P;
	if (!Wild || !Wild->FindPlace(Id, P)) return false;
	const FRotator Fr(0.f, P.Yaw, 0.f);
	B.Id = Id;
	B.Out = Fr.RotateVector(FVector(1.f, 0.f, 0.f));
	const FVector2D M = P.At + FVector2D(B.Out) * 3.5;
	B.Door = FVector(M.X * 100.0, M.Y * 100.0, Wild->ToZ(Wild->Height(M.X, M.Y)));
	B.Tier = FMath::Clamp(Wild->TierAt(P.At.X, P.At.Y), 1, GameTierMax);
	B.Biome = Wild->BiomeName(Wild->BiomeAt(P.At.X, P.At.Y));
	const int32 Lo = FMath::Clamp(FMath::Min(BunkerGuardCount34.X, BunkerGuardCount34.Y), 0, 8), Hi = FMath::Clamp(FMath::Max(BunkerGuardCount34.X, BunkerGuardCount34.Y), Lo, 8);
	B.Planned = Lo + (int32)(FRDWildWorld::Hash(Id, 3434, Wild->Seed) % (uint32)(Hi - Lo + 1));
	return true;
}

int32 ARDDungeonGenerator::BunkerGuardsLeft34(const FBunker34& B) const
{
	// (laid: those who stand; not laid yet: the number less those killed for good. One laid and gone by no blow of hers is not waited for)
	int32 N = 0;
	if (B.bLaid) { for (const TWeakObjectPtr<ARDMonster>& M : B.Guards) if (M.IsValid() && !M->IsDead()) ++N; return N; }
	const URDGameInstance* GI = URDGameInstance::Of(this);
	for (int32 I = 0; I < B.Planned; ++I) if (!GI || !GI->WildKilled.Contains(RDB34Key(B.Id, I))) ++N;
	return N;
}

void ARDDungeonGenerator::LayBunkerGuards34(FBunker34& B)
{
	B.bLaid = true; B.Guards.Reset();
	FString Title = TEXT("Bunker Guard"); TArray<int32> Kinds;
	KindsOfLines34(BunkerGuardLines34, B.Tier, false, Kinds, &Title);
	if (Kinds.Num() == 0) WildKindsForTier(B.Tier, Kinds);
	if (Kinds.Num() == 0) { UE_LOG(LogRDBunker34, Warning, TEXT("RDBUNKER34 %d (tier %d): no kind to guard it: its door stands open"), B.Id, B.Tier); return; }
	const URDGameInstance* GI = URDGameInstance::Of(this);
	FRandomStream R((int32)FRDWildWorld::Hash(B.Id, 3435, Wild->Seed));
	const FVector Side(-B.Out.Y, B.Out.X, 0.f);
	const float Face = B.Out.Rotation().Yaw;
	int32 Laid = 0;
	for (int32 I = 0; I < B.Planned; ++I)
	{
		// (the draws first: one killed leaves the others their places. Two rows across the way to the door, 2.5 to 7 m before it, looking out)
		const int32 Kind = Kinds[R.RandRange(0, Kinds.Num() - 1)];
		const float Fwd = (I % 2 ? 560.f : 300.f) + R.FRandRange(-50.f, 140.f), Lat = (I - (B.Planned - 1) * 0.5f) * 230.f + R.FRandRange(-50.f, 50.f);
		const int64 Key = RDB34Key(B.Id, I);
		if (GI && GI->WildKilled.Contains(Key)) continue;
		const FVector At = B.Door + B.Out * Fwd + Side * Lat;
		ARDMonster* M = SpawnWildMonsterAt(Monsters[Kind], FVector(At.X, At.Y, WildGroundZ(At)), Face, (int32)FRDWildWorld::Hash(B.Id * 8 + I, 3436, Wild->Seed), B.Tier, 1.f, Title);
		if (!M) continue;
		M->WildKey = Key;
		B.Guards.Add(M); ++Laid;
	}
	UE_LOG(LogRDBunker34, Log, TEXT("RDBUNKER34 %d (tier %d): %d of %d guards before its door, %d kinds"), B.Id, B.Tier, Laid, B.Planned, Kinds.Num());
}

void ARDDungeonGenerator::TickBunkers34(float Dt, const FVector& Her)
{
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	if (Now < BunkersAt34) return;
	BunkersAt34 = Now + 0.5f;
	const bool bOn = Bunkers34On() && bWild && bCombat && !BunkerLevel34.IsEmpty() && IsWildReady();
	// (gone: she is 400 m off, the switch is off, or every one of them was taken away by something else (the wilds' monsters cleared): laid again)
	for (auto It = Bunkers34.CreateIterator(); It; ++It)
	{
		FBunker34& B = It.Value();
		const bool bLost = B.Guards.Num() > 0 && !B.Guards.ContainsByPredicate([](const TWeakObjectPtr<ARDMonster>& M) { return M.IsValid(); });
		if (bOn && !bLost && FVector::Dist2D(Her, B.Door) < RDB34DropCm) continue;
		for (const TWeakObjectPtr<ARDMonster>& M : B.Guards) if (M.IsValid()) M->Destroy();
		It.RemoveCurrent();
	}
	if (!bOn) return;
	TArray<int32> Near;
	for (const FSceneryUse& U : WildSceneryUses)
		if (U.Chunk.IsValid() && !Bunkers34.Contains(U.Id) && FVector::Dist2D(U.At, Her) < RDB34LayCm && IsBunkerDoor34(U)) Near.AddUnique(U.Id);
	for (const int32 Id : Near)
	{
		FBunker34 B;
		if (!FindBunker34(Id, B)) continue;
		LayBunkerGuards34(B);
		Bunkers34.Add(Id, B);
	}
}

FString ARDDungeonGenerator::BunkerDoorSay34(const FSceneryUse& U) const
{
	FBunker34 B; const FBunker34* L = Bunkers34.Find(U.Id);
	if (!L) { if (!FindBunker34(U.Id, B)) return FString(); L = &B; }
	const int32 N = BunkerGuardsLeft34(*L);
	return N > 0 ? FString::Printf(TEXT("the bunker's door is held: %d %s left"), N, N == 1 ? TEXT("guard") : TEXT("guards")) : FString(TEXT("go down into the bunker"));
}

FString ARDDungeonGenerator::BunkerDoorF34(const FSceneryUse& U)
{
	FBunker34 B; const FBunker34* L = Bunkers34.Find(U.Id);
	if (!L) { if (!FindBunker34(U.Id, B)) return FString(); L = &B; }
	const int32 N = BunkerGuardsLeft34(*L);
	if (N > 0)
	{
		if (PlayerCombat) PlayerCombat->ShowMessage(FString::Printf(TEXT("The door does not open while its guards stand: %d left."), N));
		return TEXT("bunker guarded");
	}
	return EnterBunker34(U.Id, 0) ? FString(TEXT("bunker")) : FString();
}

bool ARDDungeonGenerator::EnterBunker34(int32 Id, int32 AtTier)
{
	FBunker34 B;
	if (!bWild || BunkerLevel34.IsEmpty() || !IsWildReady() || !FindBunker34(Id, B)) return false;
	if (PlayerCombat && PlayerCombat->IsDead()) return false;
	const int32 T = AtTier > 0 ? FMath::Clamp(AtTier, 1, GameTierMax) : B.Tier;
	// (she comes back 3 m out before the door, looking away from it)
	const FVector2D Bm = FVector2D(B.Door) / 100.0 + FVector2D(B.Out) * 3.0;
	const FVector Back(Bm.X * 100.0, Bm.Y * 100.0, Wild->ToZ(Wild->Height(Bm.X, Bm.Y)) + 100.f);
	URDGameInstance* GI = URDGameInstance::Of(this);
	if (GI && !bTravelDryRun) { GI->BunkerKey34 = RDB34DungeonKey(Id); GI->BunkerTier34 = T; GI->BunkerBiome34 = B.Biome; }
	if (!DescendToCatacombs(Back, B.Out.Rotation().Yaw, BunkerLevel34)) return false;
	if (GI && !bTravelDryRun) GI->ReturnTown = TEXT("the bunker's door");          // (the way back's label)
	LastTravel = TEXT("bunker");
	UE_LOG(LogRDBunker34, Log, TEXT("RDBUNKER34 into %s (tier %d, %s)%s"), *RDB34DungeonKey(Id), T, *B.Biome, bTravelDryRun ? TEXT(" (dry run)") : TEXT(""));
	return true;
}

bool ARDDungeonGenerator::IsBunkerCleared34(const FRDWildPlace& P) const
{
	if (!Bunkers34On() || !WildSceneryKinds.IsValidIndex(P.Scenery) || WildSceneryKinds[P.Scenery].Name != RDB34Kind) return false;
	const URDGameInstance* GI = URDGameInstance::Of(this);
	return GI && GI->GetCounter(URDGameInstance::DungeonCounter(RDB34DungeonKey(P.Id), TEXT("bossdone:2"))) > 0;
}

int32 ARDDungeonGenerator::NearestBunker34(bool& bLaid) const
{
	// (one whose door stands laid within 400 m of her, else the nearest on the continent; -1: none)
	bLaid = false;
	const APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Her || !Wild) return -1;
	int32 Best = -1; float D = RDB34DropCm;
	for (const FSceneryUse& U : WildSceneryUses)
		if (U.Chunk.IsValid() && WildSceneryKinds.IsValidIndex(U.Kind) && WildSceneryKinds[U.Kind].Name == RDB34Kind && FVector::Dist2D(U.At, Her->GetActorLocation()) < D)
		{ D = FVector::Dist2D(U.At, Her->GetActorLocation()); Best = U.Id; }
	if (Best >= 0) { bLaid = true; return Best; }
	TArray<FRDWildPlace> Got;
	return SearchPlace33(TEXT("Bunker"), FVector2D(Her->GetActorLocation()) / 100.0, 1e9, Got, 1, true) > 0 ? Got[0].Id : -1;
}

FString ARDDungeonGenerator::GoToBunker34(int32 AtTier)
{
	// (rd.GoToBunker: straight into the nearest one, its guards or not)
	if (!Bunkers34On()) return TEXT("rd.Bunkers34 is 0: the bunkers are not dungeons");
	if (!bWild || !IsWildReady()) return TEXT("from the wilds or a town only");
	if (BunkerLevel34.IsEmpty()) return TEXT("this map names no bunker level (988 wild)");
	bool bLaid = false;
	const int32 Id = NearestBunker34(bLaid);
	if (Id < 0) return TEXT("no bunker found (they are searched as rd.Places33's places)");
	return EnterBunker34(Id, AtTier) ? FString::Printf(TEXT("into bunker:%d"), Id) : FString(TEXT("refused"));
}

FString ARDDungeonGenerator::DebugStandAtBunker34(float OutM)
{
	// (tests: "door|<id>": put down OutM metres before the nearest laid door, facing it; "tp|<id>": sent to the nearest bunker, whose chunks come; "none")
	bool bLaid = false;
	const int32 Id = NearestBunker34(bLaid);
	FBunker34 B; FRDWildPlace P;
	if (Id < 0 || !FindBunker34(Id, B) || !Wild->FindPlace(Id, P)) return TEXT("none");
	if (!bLaid) return TeleportToPlace29(P) ? FString::Printf(TEXT("tp|%d"), Id) : FString(TEXT("none"));
	APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0);
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	const FVector At = B.Door + B.Out * (OutM * 100.f);
	Her->SetActorLocation(FVector(At.X, At.Y, WildGroundZ(At) + 100.f), false, nullptr, ETeleportType::TeleportPhysics);
	const FRotator Rt(0.f, (-B.Out).Rotation().Yaw, 0.f);
	Her->SetActorRotation(Rt); if (PC) PC->SetControlRotation(Rt);
	return FString::Printf(TEXT("door|%d"), Id);
}

TArray<FString> ARDDungeonGenerator::GetBunkerDoor34() const
{
	// (tests: "door|<id>|<x>|<y>|<z>|<out x>|<out y>|<tier>|<planned>|<left>|<laid 0/1>|<cleared 0/1>|<knocked before 0/1>|<biome>", then a line a guard
	// "guard|<key>|<kind>|<x>|<y>|<z>|<dead 0/1>|<tier>|<max health>", then the keys kept dead "dead|<n>|<key>...")
	TArray<FString> Out;
	bool bLaid = false;
	const int32 Id = NearestBunker34(bLaid);
	FBunker34 F; FRDWildPlace P;
	if (Id < 0 || !FindBunker34(Id, F) || !Wild->FindPlace(Id, P)) return Out;
	const FBunker34* B = Bunkers34.Find(Id);
	if (!B) B = &F;
	const URDGameInstance* GI = URDGameInstance::Of(this);
	bool bKnocked = false;
	for (const FSceneryUse& U : WildSceneryUses) if (U.Id == Id && IsWildSceneryUsed(U)) bKnocked = true;
	Out.Add(FString::Printf(TEXT("door|%d|%.0f|%.0f|%.0f|%.3f|%.3f|%d|%d|%d|%d|%d|%d|%s"), Id, B->Door.X, B->Door.Y, B->Door.Z, B->Out.X, B->Out.Y, B->Tier, B->Planned, BunkerGuardsLeft34(*B), B->bLaid ? 1 : 0,
		IsBunkerCleared34(P) ? 1 : 0, bKnocked ? 1 : 0, *B->Biome));
	for (const TWeakObjectPtr<ARDMonster>& W : B->Guards)
	{
		const ARDMonster* M = W.Get();
		if (!M) continue;
		const FVector L = M->GetActorLocation();
		Out.Add(FString::Printf(TEXT("guard|%lld|%s|%.0f|%.0f|%.0f|%d|%d|%.0f"), M->WildKey, *M->MonsterName.ToString(), L.X, L.Y, L.Z, M->IsDead() ? 1 : 0, M->Tier, M->GetMaxHealth()));
	}
	FString Dead; int32 Nd = 0;
	for (int32 I = 0; GI && I < 8; ++I) if (GI->WildKilled.Contains(RDB34Key(Id, I))) { Dead += FString::Printf(TEXT("|%lld"), RDB34Key(Id, I)); ++Nd; }
	Out.Add(FString::Printf(TEXT("dead|%d%s"), Nd, *Dead));
	return Out;
}

// ------------------------------------------------------------------------------------------------ the console
namespace
{
	void RDB34GoCommand(const TArray<FString>& Args, UWorld* World)
	{
		ARDDungeonGenerator* G = nullptr;
		if (World) for (TActorIterator<ARDDungeonGenerator> It(World); It; ++It) { G = *It; break; }
		if (!G) { UE_LOG(LogRDBunker34, Warning, TEXT("rd.GoToBunker: no generator in this world")); return; }
		const FString S = TEXT("rd.GoToBunker: ") + G->GoToBunker34(Args.Num() > 0 ? FCString::Atoi(*Args[0]) : 0);
		UE_LOG(LogRDBunker34, Display, TEXT("%s"), *S);
		if (G->GetPlayerCombat()) G->GetPlayerCombat()->ShowMessage(S);
	}
	FAutoConsoleCommandWithWorldAndArgs GRDB34GoCmd(TEXT("rd.GoToBunker"), TEXT("Into the nearest bunker of the wasteland, from anywhere in the wilds or a town, its guards or not: rd.GoToBunker [tier 1-30: that tier in place of its land's]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&RDB34GoCommand));
}

// ================================================================================================ the rooms' names
FString ARDDungeonGenerator::RoomName34(ERDRoomKind K) const
{
	if (!bBunker34) return KindName(K);
	switch (K)
	{
	case ERDRoomKind::Hall: return TEXT("Mess hall");
	case ERDRoomKind::Prison: return TEXT("Holding cells");
	case ERDRoomKind::Torture: return TEXT("Interrogation room");
	case ERDRoomKind::Kitchen: return TEXT("Canteen");
	case ERDRoomKind::Library: return TEXT("Archive");
	case ERDRoomKind::Chapel: return TEXT("Assembly room");
	case ERDRoomKind::Crypt: return TEXT("Morgue");
	case ERDRoomKind::Treasury: return TEXT("Strongroom");
	case ERDRoomKind::Forge: return TEXT("Workshop");
	case ERDRoomKind::Shrine: return TEXT("Memorial");
	case ERDRoomKind::HealFountain: return TEXT("Clean water");
	case ERDRoomKind::TrapGauntlet: return TEXT("Security corridor");
	default: return KindName(K);
	}
}
