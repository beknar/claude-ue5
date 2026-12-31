// The user's of 2026-12-28: headless combat simulations. A game started on a dungeon's map with a list of fights plays them one after another
// under autoplay and writes what each took:
//   <map>?Hero=<name> -nullrhi -nosound -unattended -RDNoCover -RDSim=<json file> | -RDSimB64=<the json, base64>  -RDSimOut=<file>
//   {"dt": 0.0333, "fights": [{"id", "hero", "tier", "pack", "kinds": [..], "boss": false, "seconds", "spawn_m", "seed", "reps",
//     "kit": {"rings": [..], "armour", "shield", "weapon", "slash", "tomes": [..], "army"}, "potions": [..]}]}
//   - a fight is 868's balance trial (step_balance / b29_fight: the kit of balance6.json, a pack of the tier's kinds or its strongest kind as a
//     boss, 9 m off, in the great hall), from a run begun again for each: pipeline/headless/fight_jobs.py writes the lists.
//   - time goes in fixed steps (dt; 0: the real clock), not waited for: as fast as the processor plays it. Each repeat has a seed of its own
//     (seed + n) for the dungeon, the monsters, her spells and the engine's own random numbers, and begins at the same time on the level's
//     clock (its times are compared as floats: begun at 101.3 s in one game and 104.9 s in another, a wait ended a frame apart), its monsters
//     numbered in the order they are made (ARDMonster::SimId).
//   - without graphics nothing is ever "drawn", and her body's bones would stand still: a bolt left from her hand's place at rest. Her body and
//     every monster's are posed drawn or not.
#include "RD/RDFightSim.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDCombat.h"
#include "RD/RDMonster.h"
#include "RD/RDGameInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Dom/JsonObject.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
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
DEFINE_LOG_CATEGORY_STATIC(LogRDFightSim, Log, All);

namespace
{
	enum ERDSimStage { SimBoot, SimHero, SimRestart, SimClear, SimTiers, SimPlace, SimKit, SimKit2, SimArmy, SimReady, SimSpawn, SimFight, SimNext };

	bool RDSimAsked() { const TCHAR* C = FCommandLine::Get(); return FCString::Stristr(C, TEXT("-RDSim=")) || FCString::Stristr(C, TEXT("-RDSimB64=")); }

	TArray<FName> RDSimNames(const TSharedPtr<FJsonObject>& O, const TCHAR* Key)
	{
		TArray<FName> Out; TArray<FString> S;
		if (O.IsValid() && O->TryGetStringArrayField(Key, S)) for (const FString& X : S) Out.Add(FName(*X));
		return Out;
	}
	FName RDSimName(const TSharedPtr<FJsonObject>& O, const TCHAR* Key) { FString S; return O.IsValid() && O->TryGetStringField(Key, S) && !S.IsEmpty() ? FName(*S) : NAME_None; }

	bool RDSimAlive(const TWeakObjectPtr<ARDMonster>& M) { return M.IsValid() && !M->IsDead(); }
}

bool URDFightSim::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* W = Cast<UWorld>(Outer);
	return W && W->IsGameWorld() && RDSimAsked() && Super::ShouldCreateSubsystem(Outer);
}

bool URDFightSim::ReadList()
{
	const TCHAR* Cmd = FCommandLine::Get();
	FString Text, File, B64;
	if (FParse::Value(Cmd, TEXT("-RDSimB64="), B64, false)) { TArray<uint8> Raw; if (FBase64::Decode(B64, Raw)) { Raw.Add(0); Text = UTF8_TO_TCHAR((const char*)Raw.GetData()); } }
	else if (FParse::Value(Cmd, TEXT("-RDSim="), File, false)) FFileHelper::LoadFileToString(Text, *File);
	if (!FParse::Value(Cmd, TEXT("-RDSimOut="), OutFile, false) || OutFile.IsEmpty()) { UE_LOG(LogRDFightSim, Error, TEXT("RDSIM no -RDSimOut=<file>")); return false; }
	FParse::Value(Cmd, TEXT("-RDSimTrace="), TraceFile, false);
	TSharedPtr<FJsonObject> O;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), O) || !O.IsValid()) { UE_LOG(LogRDFightSim, Error, TEXT("RDSIM the list does not read as json (%d letters)"), Text.Len()); return false; }
	double D = 0.0; if (O->TryGetNumberField(TEXT("dt"), D)) FixedDt = (float)FMath::Clamp(D, 0.0, 0.1);
	const TArray<TSharedPtr<FJsonValue>>* L = nullptr;
	if (O->TryGetArrayField(TEXT("fights"), L))
		for (const TSharedPtr<FJsonValue>& V : *L)
		{
			const TSharedPtr<FJsonObject>* P = nullptr; if (!V->TryGetObject(P)) return false;
			const TSharedPtr<FJsonObject>& J = *P; FRDSimFight F;
			J->TryGetStringField(TEXT("id"), F.Id); F.Hero = RDSimName(J, TEXT("hero"));
			J->TryGetNumberField(TEXT("tier"), F.Tier); J->TryGetNumberField(TEXT("pack"), F.Pack); J->TryGetNumberField(TEXT("seed"), F.Seed); J->TryGetNumberField(TEXT("reps"), F.Reps);
			J->TryGetBoolField(TEXT("boss"), F.bBoss);
			if (J->TryGetNumberField(TEXT("seconds"), D)) F.Seconds = (float)D;
			if (J->TryGetNumberField(TEXT("spawn_m"), D)) F.SpawnM = (float)D;
			F.Kinds = RDSimNames(J, TEXT("kinds")); F.Potions = RDSimNames(J, TEXT("potions"));
			const TSharedPtr<FJsonObject>* K = nullptr;
			if (J->TryGetObjectField(TEXT("kit"), K))
			{
				F.Rings = RDSimNames(*K, TEXT("rings")); F.Tomes = RDSimNames(*K, TEXT("tomes")); F.Armour = RDSimName(*K, TEXT("armour")); F.Shield = RDSimName(*K, TEXT("shield"));
				F.Weapon = RDSimName(*K, TEXT("weapon")); F.Slash = RDSimName(*K, TEXT("slash")); (*K)->TryGetNumberField(TEXT("army"), F.Army);
			}
			F.Tier = FMath::Clamp(F.Tier, 1, 30); F.Reps = FMath::Max(F.Reps, 1); F.Pack = FMath::Clamp(F.Pack, 1, 12);
			Fights.Add(F);
		}
	if (Fights.Num() == 0) UE_LOG(LogRDFightSim, Error, TEXT("RDSIM no fights in the list"));
	return Fights.Num() > 0;
}

void URDFightSim::Write(const FString& Line)
{
	FFileHelper::SaveStringToFile(Line + TEXT("\n"), *OutFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
}

void URDFightSim::Next(int32 InStage, float Seconds) { Stage = InStage; Until = GetWorld()->GetTimeSeconds() + Seconds; StageWall = FPlatformTime::Seconds(); }

void URDFightSim::Quiet(bool bOn)
{
	ARDDungeonGenerator* G = Gen.Get(); if (!G) return;
	if (bOn && AggroWas < 0.f) { AggroWas = G->AggroDistance; LoseWas = G->LoseDistance; G->AggroDistance = 0.f; G->LoseDistance = 1.f; }
	else if (!bOn && AggroWas >= 0.f) { G->AggroDistance = AggroWas; G->LoseDistance = LoseWas; AggroWas = -1.f; }
}

void URDFightSim::DropFoes()
{
	for (const TWeakObjectPtr<ARDMonster>& M : Foes) if (RDSimAlive(M)) M->ApplyDamage(1e7f, nullptr);
	Foes.Reset();
}

bool URDFightSim::ClearLine(const FVector& From, float Yaw0, float Cm, FVector& End) const
{
	FCollisionQueryParams Q(SCENE_QUERY_STAT(RDSimLine), false, Her.Get());
	for (int32 K = 0; K < 24; ++K)
	{
		const FVector E = From + FRotator(0.f, Yaw0 + K * 15.f, 0.f).Vector() * Cm; FHitResult H;
		if (GetWorld()->LineTraceSingleByChannel(H, From + FVector(0, 0, 60), E + FVector(0, 0, 60), ECC_Visibility, Q)) continue;
		if (GetWorld()->LineTraceSingleByChannel(H, From + FVector(0, 0, 20), E + FVector(0, 0, 20), ECC_Visibility, Q)) continue;
		End = E; return true;
	}
	return false;
}

TArray<FName> URDFightSim::KindsOf(const FRDSimFight& F) const
{
	if (F.Kinds.Num() > 0) return F.Kinds;
	// (the level's own tiers: the kinds it draws there; past them the kinds whose wild band holds the tier, as 868's b29_kinds)
	const ARDDungeonGenerator* G = Gen.Get(); const int32 Lt = F.Tier - G->DungeonTierBase; TArray<FString> N;
	for (const FRDMonsterDef& D : G->Monsters)
		if (D.Mesh && (Lt <= 5 ? D.Tier == Lt && D.Weight > 0.f : D.WildTierMax > 0 && D.WildTierMax < 99 && D.WildTierMin <= F.Tier && F.Tier <= D.WildTierMax && D.Name != TEXT("Aurorim"))) N.Add(D.Name.ToString());
	N.Sort(); TArray<FName> Out; for (const FString& X : N) Out.Add(FName(*X)); return Out;
}

int32 URDFightSim::WeaponNamed(FName N) const { return Gen->Weapons.IndexOfByPredicate([N](const FRDWeaponDef& W) { return W.Name == N; }); }

void URDFightSim::Fail(const FString& Why)
{
	const FRDSimFight& F = Fights[At]; ++Failed;
	TSharedRef<FJsonObject> O = MakeShared<FJsonObject>();
	O->SetStringField(TEXT("id"), F.Id); O->SetStringField(TEXT("hero"), F.Hero.ToString()); O->SetNumberField(TEXT("tier"), F.Tier); O->SetNumberField(TEXT("rep"), Rep); O->SetNumberField(TEXT("seed"), F.Seed + Rep);
	O->SetStringField(TEXT("error"), Why);
	FString S; FJsonSerializer::Serialize(O, TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&S)); Write(S);
	UE_LOG(LogRDFightSim, Warning, TEXT("RDSIM %s rep %d not fought: %s"), *F.Id, Rep, *Why);
	Quiet(true); DropFoes(); Next(SimNext, 0.3f);
}

void URDFightSim::EndFight(const FString& How)
{
	const FRDSimFight& F = Fights[At]; ARDDungeonGenerator* G = Gen.Get(); URDCombatComponent* C = Cb.Get();
	float Left = 0.f; int32 LeftN = 0; for (const TWeakObjectPtr<ARDMonster>& M : Foes) if (RDSimAlive(M)) { Left += M->GetHealth(); ++LeftN; }
	const double Secs = GetWorld()->GetTimeSeconds() - FightT0, Wall = FPlatformTime::Seconds() - FightWall;
	const bool bDown = C->IsDead();
	TSharedRef<FJsonObject> O = MakeShared<FJsonObject>();
	auto Num = [&O](const TCHAR* K, double V) { O->SetNumberField(K, V); };
	auto Strs = [&O](const TCHAR* K, const TArray<FString>& L) { TArray<TSharedPtr<FJsonValue>> V; for (const FString& S : L) V.Add(MakeShared<FJsonValueString>(S)); O->SetArrayField(K, V); };
	O->SetStringField(TEXT("id"), F.Id); O->SetStringField(TEXT("hero"), F.Hero.ToString()); Num(TEXT("tier"), F.Tier); Num(TEXT("rep"), Rep); Num(TEXT("seed"), F.Seed + Rep);
	O->SetBoolField(TEXT("boss"), F.bBoss); Strs(TEXT("foes"), Laid); Num(TEXT("foes_hp"), FMath::RoundToInt(HpAll));
	O->SetBoolField(TEXT("won"), !bDown && LeftN == 0); O->SetBoolField(TEXT("down"), bDown); O->SetStringField(TEXT("end"), How);
	Num(TEXT("secs"), FMath::RoundToDouble(Secs * 100.0) / 100.0); Num(TEXT("max_hp"), FMath::RoundToInt(MaxHp));
	Num(TEXT("hp_left"), FMath::RoundToDouble(C->GetHealth() / MaxHp * 1000.0) / 1000.0); Num(TEXT("low"), FMath::RoundToDouble(Low / MaxHp * 1000.0) / 1000.0);
	Num(TEXT("dealt"), FMath::RoundToInt(C->DamageDealt - Dealt0)); Num(TEXT("taken"), FMath::RoundToInt(C->DamageTaken - Taken0)); Num(TEXT("kills"), C->Kills - Kills0);
	Num(TEXT("foes_left"), LeftN); Num(TEXT("foes_hp_left"), FMath::RoundToInt(Left));
	for (const TCHAR* K : { TEXT("attacks"), TEXT("used"), TEXT("stealth"), TEXT("kites"), TEXT("summons"), TEXT("rolls"), TEXT("dashes"), TEXT("metres") }) Num(K, G->AutoplayStats.FindRef(K));
	Num(TEXT("frames"), (double)FightFrames); Num(TEXT("wall_s"), FMath::RoundToDouble(Wall * 1000.0) / 1000.0);
	if (Notes.Num() > 0) Strs(TEXT("notes"), Notes);
	FString S; FJsonSerializer::Serialize(O, TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&S)); Write(S); ++Fought;
	UE_LOG(LogRDFightSim, Log, TEXT("RDSIM %s"), *S);
	G->StopAutoplay(TEXT("test")); Quiet(true); DropFoes(); Next(SimNext, 0.3f);
}

// -RDSimTrace=<file>: her and every foe, each frame from her kit on, to find the first frame two games of one list part at
void URDFightSim::Trace()
{
	const APawn* P = Her.Get(); if (!P || !Cb.IsValid()) return;
	auto V3 = [](const FVector& V) { return FString::Printf(TEXT("%.4f,%.4f,%.4f"), V.X, V.Y, V.Z); };
	FString L = FString::Printf(TEXT("%s.%d s%d t%.5f her %s v%s y%.3f hp%.3f %s"), *Fights[At].Id, Rep, Stage, GetWorld()->GetTimeSeconds(), *V3(P->GetActorLocation()), *V3(P->GetVelocity()), P->GetActorRotation().Yaw, Cb->GetHealth(), *Gen->AutoplayDoing.Replace(TEXT(" "), TEXT("_")));
	if (const ACharacter* C = Cast<ACharacter>(P)) L += TEXT(" hand ") + V3(C->GetMesh()->GetSocketLocation(TEXT("hand_r")));
	for (const TWeakObjectPtr<ARDMonster>& M : Foes) if (M.IsValid()) L += FString::Printf(TEXT(" | %s %s y%.3f hp%.3f a%d %s"), *M->MonsterName.ToString(), *V3(M->GetActorLocation()), M->GetActorRotation().Yaw, M->GetHealth(), M->IsAggro() ? 1 : 0, *M->CombatBranch.ToString());
	TraceText += L + TEXT("\n");
	if (TraceText.Len() > 1000000) { FFileHelper::SaveStringToFile(TraceText, *TraceFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append); TraceText.Reset(); }
}

void URDFightSim::Finish(const FString& Why)
{
	if (!TraceFile.IsEmpty()) FFileHelper::SaveStringToFile(TraceText, *TraceFile, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
	bFinished = true;
	const FPlatformMemoryStats M = FPlatformMemory::GetStats();
	const UWorld* W = GetWorld();
	Write(FString::Printf(TEXT("{\"done\":%s,\"why\":\"%s\",\"fought\":%d,\"failed\":%d,\"game_s\":%.1f,\"wall_s\":%.1f,\"frames\":%lld,\"peak_mb\":%d,\"platform\":\"%s\",\"dt\":%.5f,\"graphics\":%s}"),
		Why == TEXT("all") ? TEXT("true") : TEXT("false"), *Why.ReplaceCharWithEscapedChar(), Fought, Failed, W ? W->GetTimeSeconds() : 0.0, FPlatformTime::Seconds() - StartWall, Frames,
		(int32)(M.PeakUsedPhysical / 1048576), ANSI_TO_TCHAR(FPlatformProperties::IniPlatformName()), FixedDt, FApp::CanEverRender() ? TEXT("true") : TEXT("false")));
	UE_LOG(LogRDFightSim, Log, TEXT("RDSIM finished: %s, %d fought, %d failed"), *Why, Fought, Failed);
	FPlatformMisc::RequestExitWithStatus(false, Why == TEXT("all") && Failed == 0 ? 0 : 3);
}

void URDFightSim::Tick(float Dt)
{
	Super::Tick(Dt);
	if (bFinished) return;
	UWorld* W = GetWorld(); ++Frames;
	const double Wall = FPlatformTime::Seconds();
	if (Stage < 0) { StartWall = Wall; if (!ReadList()) { if (OutFile.IsEmpty()) { bFinished = true; FPlatformMisc::RequestExitWithStatus(false, 4); } else Finish(TEXT("the list does not read")); return; } Next(SimBoot, 2.f); }
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!Gen.IsValid()) if (TActorIterator<ARDDungeonGenerator> It(W); It) Gen = *It;
	ARDDungeonGenerator* G = Gen.Get();
	Her = PC ? PC->GetPawn() : nullptr; Cb = G ? G->GetPlayerCombat() : nullptr;
	// (a stage that never comes to its end: said, and the next fight; at the start, the game ends)
	if (Wall - StageWall > (Stage == SimBoot ? 300.0 : Stage == SimFight ? 900.0 : 120.0)) { if (Stage == SimBoot) Finish(TEXT("the dungeon was never ready")); else Fail(FString::Printf(TEXT("stuck in stage %d"), Stage)); return; }
	ACharacter* Ch = Cast<ACharacter>(Her.Get());
	const ARDSection* S0 = G ? G->GetSection(FIntPoint::ZeroValue) : nullptr;
	const bool bReady = G && Ch && Cb.IsValid() && Cb->GetOwner() == Ch && S0 && !S0->IsBuilding() && !G->IsCoverUp16();
	if (Ch) if (USkeletalMeshComponent* M = Ch->GetMesh()) M->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	if (!TraceFile.IsEmpty() && G && Stage > SimRestart) Trace();
	if (Stage == SimFight)
	{
		++FightFrames; if (!G || !Cb.IsValid()) { Fail(TEXT("she is gone")); return; }
		Low = FMath::Min(Low, Cb->GetHealth());
		const bool bAny = Foes.ContainsByPredicate([](const TWeakObjectPtr<ARDMonster>& M) { return RDSimAlive(M); });
		if (Cb->IsDead()) EndFight(TEXT("she fell")); else if (!bAny) EndFight(TEXT("won")); else if (W->GetTimeSeconds() - FightT0 >= Fights[At].Seconds) EndFight(TEXT("time"));
		return;
	}
	if (W->GetTimeSeconds() < Until || !bReady) return;
	URDCombatComponent* C = Cb.Get(); const FRDSimFight& F = Fights[FMath::Min(At, Fights.Num() - 1)]; const int32 Lt = F.Tier - G->DungeonTierBase;
	const bool bFar = Lt > 5 || (G->bBunker34 && F.Tier > 5);          // (a bunker begins at its own depth (-RDBunkerTier34=): she is of that tier all the same)
	const FVector Ctr = G->GetStartRoomCenter();
	switch (Stage)
	{
	case SimBoot:
		// (from here the clock goes in fixed steps, as many a second as the processor plays)
		if (FixedDt > 0.f) { FApp::SetFixedDeltaTime(FixedDt); FApp::SetUseFixedTimeStep(true); }
		// (nobody sees the prisoners' clothes move in a run without a picture: their cloth was most of its processor time)
		if (!FApp::CanEverRender()) if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("p.ClothPhysics"))) V->Set(0, ECVF_SetByCode);
		UE_LOG(LogRDFightSim, Log, TEXT("RDSIM ready on %s: %d kinds of fight, step %.4f s, graphics %d"), *W->GetMapName(), Fights.Num(), FixedDt, FApp::CanEverRender() ? 1 : 0);
		Next(SimHero, 0.f); break;
	case SimHero:
		Notes.Reset(); Laid.Reset(); Quiet(true);
		if (Lt < 1) { Fail(FString::Printf(TEXT("tier %d is under this dungeon's (%d on)"), F.Tier, G->DungeonTierBase + 1)); break; }
		// (the clock put on to this fight's own start: a whole 1024 s each, past any wait or cooldown of the fight before)
		W->TimeSeconds = 1024.0 * (FMath::FloorToDouble(W->TimeSeconds / 1024.0) + 1.0); W->UnpausedTimeSeconds = W->TimeSeconds;
		ARDMonster::NextSimId = 1;
		FMath::RandInit(F.Seed + Rep); FMath::SRandInit(F.Seed + Rep);
		// (made anew for each fight, the same hero too: her idle clip stood somewhere else in each game, her weapon's hand 0.05 mm aside, and the
		// first blow fell 12 frames apart)
		Ch->SetActorLocationAndRotation(Ctr + FVector(0, 0, 100), FRotator::ZeroRotator, false, nullptr, ETeleportType::TeleportPhysics); PC->SetControlRotation(FRotator(-12, 0, 0));
		if (!G->SwitchHero(F.Hero)) { Fail(TEXT("no such hero")); break; }
		Next(SimRestart, 0.6f); break;
	case SimRestart:
		G->ConsoleSetTier(0); G->TestClearResist29();
		G->RestartPlay(F.Seed + Rep); C->SeedSpells(F.Seed + Rep); Next(SimClear, 0.8f); break;
	case SimClear:
		C->SetScriptedOnly(false); C->SetInventoryOpen(false); C->SetCraftingOpen(false);
		for (ARDMonster* M : G->GetMonsters()) if (IsValid(M) && !M->IsDead() && FVector::Dist2D(M->GetActorLocation(), Ctr) < 30000.f) M->ApplyDamage(1e7f, nullptr);
		Next(SimTiers, 0.3f); break;
	case SimTiers:
		if (Lt > 1) G->DebugOpenTiers(FMath::Min(Lt, 5), false);
		if (bFar) G->ConsoleSetTier(F.Tier);
		Next(SimPlace, 0.3f); break;
	case SimPlace:
		Ch->SetActorLocation(Ctr + FVector(0, 0, 100), false, nullptr, ETeleportType::TeleportPhysics); Ch->GetCharacterMovement()->StopMovementImmediately();
		Ch->SetActorRotation(FRotator::ZeroRotator, ETeleportType::TeleportPhysics); PC->SetControlRotation(FRotator(-12, 0, 0));
		Next(SimKit, 0.5f); break;
	case SimKit:
		for (const FName R : F.Rings) { C->AddItem(R, 1); if (!C->WearRing(R)) Notes.Add(TEXT("ring not worn: ") + R.ToString()); }
		if (!F.Armour.IsNone()) { C->AddItem(F.Armour, 1); if (!C->WearArmour(F.Armour)) Notes.Add(TEXT("armour not worn: ") + F.Armour.ToString()); }
		if (!F.Shield.IsNone()) { C->AddItem(F.Shield, 1); if (!C->WearShield(F.Shield)) Notes.Add(TEXT("shield not worn: ") + F.Shield.ToString()); }
		if (!F.Weapon.IsNone()) C->AddItem(F.Weapon, 1);
		Next(SimKit2, 0.3f); break;
	case SimKit2:
	{
		int32 Wi = F.Weapon.IsNone() ? -1 : WeaponNamed(F.Weapon);
		if (Wi >= 0) C->SelectWeapon(Wi); else if (!F.Weapon.IsNone()) Notes.Add(TEXT("weapon not hers: ") + F.Weapon.ToString());
		if (!F.Slash.IsNone())
		{
			if (Wi < 0) Wi = G->Weapons.IndexOfByPredicate([](const FRDWeaponDef& X) { return !(X.bSpell && !X.BoltMesh); });
			if (Wi >= 0) { C->AddItem(F.Slash, 1); if (!C->ApplySlash(F.Slash, Wi)) Notes.Add(TEXT("slash not put on: ") + F.Slash.ToString()); }
		}
		for (const FName T : F.Tomes) { C->AddItem(FName(*(TEXT("Tome of ") + T.ToString())), 1); if (!C->KnowsSpell(T)) Notes.Add(TEXT("spell not learned: ") + T.ToString()); }
		const FRDHeroDef* H = G->Heroes.FindByPredicate([&F](const FRDHeroDef& X) { return X.Name == F.Hero; });
		// (what the castle's bosses taught her: in a bunker, whose first tier is any tier of the game's, by the game's own)
		const int32 Had = G->bBunker34 ? FMath::Min(F.Tier, 5) : Lt;
		if (Had > 1 && Had <= 5 && H && H->LockedWeapons.Num() > 0) G->UnlockHeroWeapons(H->UnlockPerBoss * (Had - 1));
		if (bFar && !F.Armour.IsNone())
		{
			// (the gear of that tier: her worn armour's kind taken at it, as 868's b29_fight)
			TArray<FString> P; G->GetArmourResistLine29(F.Armour).ParseIntoArray(P, TEXT("|"), false); if (P.Num() > 1) G->SetTestArmour29(FName(*P[1]), F.Tier);
		}
		ArmyLeft = F.Army; Next(SimArmy, 0.f); break;
	}
	case SimArmy:
	{
		// (the Summoner arrives with her summons)
		int32 Best = -1, BestN = 0;
		for (int32 I = 0; I < G->Weapons.Num(); ++I) { FString N = G->Weapons[I].Name.ToString(); if (N.RemoveFromStart(TEXT("Summon Tier ")) && FCString::Atoi(*N) > BestN) { BestN = FCString::Atoi(*N); Best = I; } }
		if (ArmyLeft > 0 && Best >= 0) { --ArmyLeft; C->SetMana(C->GetMaxMana()); C->StartAttackWith(Best); Next(SimArmy, 2.6f); break; }
		for (const FName P : F.Potions) C->AddItem(P, 2);
		Next(SimReady, 0.3f); break;
	}
	case SimReady:
	{
		C->SetHealth(C->GetMaxHealth()); C->SetMana(C->GetMaxMana()); C->SetDexEnergy(C->GetMaxDexEnergy());
		const TArray<FName> Ks = KindsOf(F); if (Ks.Num() == 0) { Fail(TEXT("no kinds of that tier")); break; }
		ARDMonster::NextSimId = 100000;          // (its foes, then whatever is called in the fight, whatever sets were built before)
		const FVector Feet = Ch->GetActorLocation() - FVector(0, 0, 90); FVector E; HpAll = 0.f;
		auto Lay = [&](FName K, float Hm, float Dm, float Sm)
		{
			if (ARDMonster* M = G->SpawnMonsterNamed(K, E, Lt, Hm, Dm, Sm)) { Foes.Add(M); Laid.Add(K.ToString()); HpAll += M->GetMaxHealth(); }
			else Notes.Add(TEXT("not laid: ") + K.ToString());
		};
		if (F.bBoss)
		{
			FName Strong = Ks[0]; float Hf = -1.f;
			for (const FRDMonsterDef& D : G->Monsters) if (Ks.Contains(D.Name) && D.HealthFactor > Hf) { Hf = D.HealthFactor; Strong = D.Name; }
			if (ClearLine(Feet, 0.f, F.SpawnM * 100.f, E)) Lay(Strong, G->BossHealth, G->BossDamage, G->BossScale);
		}
		else for (int32 K = 0; K < F.Pack; ++K)
			if (ClearLine(Feet, K * 360.f / F.Pack, F.SpawnM * 100.f, E)) Lay(F.Kinds.Num() > 0 ? Ks[K % Ks.Num()] : Ks[(F.Tier * 7 + K * 3 + Rep) % Ks.Num()], 1.f, 1.f, 1.f);
		if (Foes.Num() == 0) { Fail(TEXT("no foe laid")); break; }
		Next(SimSpawn, 0.3f); break;
	}
	case SimSpawn:
		Quiet(false); MaxHp = FMath::Max(C->GetMaxHealth(), 1.f); Low = C->GetHealth(); Dealt0 = C->DamageDealt; Taken0 = C->DamageTaken; Kills0 = C->Kills;
		G->bAutoplayIgnorePlayer = true; G->StartAutoplay(F.Seconds + 5.f, false);
		FightT0 = W->GetTimeSeconds(); FightWall = Wall; FightFrames = 0; Next(SimFight, 0.f); break;
	case SimNext:
		if (++Rep >= F.Reps) { Rep = 0; ++At; }
		if (At >= Fights.Num()) { Finish(TEXT("all")); break; }
		Next(SimHero, 0.f); break;
	default: break;
	}
}
