// The user's of 2026-12-13 (docs/square_fps_plan.md): where in a town square the frame rate falls under 30, how large that part is, and how
// dense the NPCs are there; and the NPCs' density wherever she stands, in an area of her choosing.
//   rd.NpcDensity [radius m]   the NPCs within the radius of her (10 m), by kind, the area and the people per 100 m²; a radius given is kept
//   rd.NpcDensityRadius <m>    the radius (1-200 m)
//   rd.NpcDensityShow 0|1      the same on a plate beside the frame rate (shown with it), twice a second
//   -RDSquareMap=<file>        the packaged game measures each city's square and a band round it point by point: a grid of points every
//                              -RDSquareMapStep (6 m) over the square and -RDSquareMapRing (12 m) round it, on open walkable ground; at each
//                              point she faces four ways (north, east, south, west), settles -RDSquareMapSettle (1 s) and is measured
//                              -RDSquareMapMeasure (2.5 s, 60 frames at least); the NPCs within 10 and 20 m, on screen and drawn are counted
//                              before and after each way; then the game quits. -RDSquareMapCities=<name>,... some cities (any case, spaces
//                              ignored), -RDSquareMapHours=12,0 the hours (12), -RDSquareMapRecheck=<file> only the points named there
//                              ("<city>|<hour>|<x m>|<y m>" lines, within 1.5 m).
//   Lines: "sqmap|info|<WxH>|<GPU>|<when>|<quality>|<screen %>|<groups>", "sqmap|job|<city>|<hour>|<points>",
//   "sqmap|square|<city>|<hour>|<min x m>|<min y m>|<max x m>|<max y m>|<tile m>", "sqmap|tile|<city>|<hour>|<x m>|<y m>|<0 open, 1 room,
//   2 blocked, 3 off the section>|<in the square 0/1>", "sqmap|pt|<city>|<hour>|<point>|<x m>|<y m>|<yaw>|<fps>|<p95 ms>|<game ms>|<draw ms>|
//   <gpu ms>|<frames>|<npc 10 m>|<npc 20 m>|<npc on screen>|<npc drawn>|<in the square 0/1>|<moved cm>", "sqmap|near|<city>|<hour>|<point>|
//   <GetNpcsNear's line at 10 m>", "sqmap|npc|<city>|<hour>|<point>|<x m>|<y m>|<kind>" (every NPC within 80 m of the square's middle, once a
//   point), "sqmap|skip|<city>|<hour>|<x m>|<y m>|<why>", "sqmap|count|<city>|<hour>|<GetSquareNpcs>", "sqmap|jobdone|<city>|<hour>|<seconds>",
//   "sqmap|done".
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "RD/RDSection.h"
#include "RD/RDCombat.h"
#include "RD/RDCrowd24.h"
#include "RD/RDSquare24.h"
#include "RD/RDTown.h"
#include "RD/RDMonster.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "HAL/IConsoleManager.h"
#include "RenderTimer.h"
#include "DynamicRHI.h"
#include "RHI.h"
#include "Scalability.h"
#include "EngineUtils.h"
#include "Engine/World.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDSquareFps, Log, All);

namespace
{
	TAutoConsoleVariable<float> CVarRDNpcDensityRadius(TEXT("rd.NpcDensityRadius"), 10.f,
		TEXT("rd.NpcDensity's and rd.NpcDensityShow's radius round her, in metres (1-200; 10)"));
	TAutoConsoleVariable<int32> CVarRDNpcDensityShow(TEXT("rd.NpcDensityShow"), 0,
		TEXT("1: the NPCs within rd.NpcDensityRadius of her and their density on a plate beside the frame rate (shown with it); 0: none"));
	/** how far over or under her an NPC may stand and be counted (the insides lifted 20 km are not) */
	constexpr double RDSqfZ = 3000.0;
	const TCHAR* RDSqfKinds[11] = { TEXT("crowd"), TEXT("shoppers"), TEXT("passers"), TEXT("children"), TEXT("wanderers"), TEXT("performers and others"),
		TEXT("keepers"), TEXT("workers"), TEXT("townsfolk"), TEXT("guards"), TEXT("others") };

	float RDSqfRadiusCm() { return FMath::Clamp(CVarRDNpcDensityRadius.GetValueOnGameThread(), 1.f, 200.f) * 100.f; }

	FString RDSqfSqueeze(const FString& S) { return S.Replace(TEXT(" "), TEXT("")).ToLower(); }

	void RDSqfWrite(const FString& File, const FString& Line)
	{
		FFileHelper::SaveStringToFile(Line + TEXT("\n"), *File, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
	}

	struct FRDSqfPoint { FVector At = FVector::ZeroVector; bool bInSquare = false; };

	/** the run's state (one game, one generator: the packaged game's) */
	struct FRDSqfRun
	{
		bool bRead = false;
		FString File;
		float StepM = 6.f, RingM = 12.f, SettleS = 1.f, MeasureS = 2.5f, CitySettleS = 20.f, GiveS = 240.f;
		int32 MinFrames = 60;
		TArray<TPair<FString, float>> Jobs;
		TArray<FVector> Recheck;          // (x m, y m, hour) with the city's name in RecheckCity
		TArray<FString> RecheckCity;
		bool bRecheck = false;
		int32 Job = -1, Stage = 0;
		float T = 0.f, Ready = 0.f;
		double JobStart = 0.0;
		double WaitSaid = 0.0;          // (the real time a waiting line was last written)
		TArray<FRDSqfPoint> Pts;
		int32 Pi = 0, Yi = 0;
		TArray<float> Frames;
		double Game = 0.0, Draw = 0.0, Gpu = 0.0;
		double N10 = 0.0, N20 = 0.0, NScreen = 0.0, NDrawn = 0.0; int32 NSamples = 0;
		FVector Placed = FVector::ZeroVector; double MovedMax = 0.0;
		FVector SquareMid = FVector::ZeroVector;
	};
	FRDSqfRun GRDSqf;
}

bool ARDDungeonGenerator::ShowFpsNow() const
{
	return bShowFps || CVarRDNpcDensityShow.GetValueOnGameThread() != 0;
}

void ARDDungeonGenerator::ForEachNpc(TFunctionRef<void(const FVector&, int32, const UPrimitiveComponent*)> F) const
{
	// (the same people rd.SquareCount counts in the square (RDSquareNpcs.cpp), anywhere, and every other townsperson made: Heaven's
	// pedestrians, the villages' and farms' folk, the travellers, the tower's people)
	if (const ARDCrowd24* C = Crowd24.Get())
		for (const FRDCrowdMember24& M : C->Members)
		{
			if (M.FadeDir < 0) continue;
			const int32 K = M.Kind == 0 ? 0 : M.Kind == 1 ? 1 : M.Kind == 6 ? 3 : M.Kind == 7 ? 4 : 2;
			F(M.Pos, K, M.Body.Get());
		}
	if (const ARDSquare24* Q = Square24.Get())
		for (const FRDSqFig24& G : Q->Figs) if (!G.bDone && G.FadeDir >= 0 && G.Def >= 0) F(G.Pos, 5, G.Body.Get());
	TSet<const AActor*> Seen;
	for (const ARDTownsfolk* T : TownPeople)
	{
		if (!IsValid(T)) continue;
		Seen.Add(T);
		if (T->IsHidden()) continue;
		F(T->GetActorLocation(), T->Stall17 >= 0 ? 6 : T->bWork24 ? 7 : 8, T->GetBody());
	}
	if (UWorld* W = GetWorld())
		for (TActorIterator<ARDTownsfolk> It(W); It; ++It)
			if (!Seen.Contains(*It) && !It->IsHidden()) F(It->GetActorLocation(), 10, It->GetBody());
	for (const ARDMonster* M : TownGuards)
		if (IsValid(M) && !M->IsDead()) F(M->GetActorLocation(), 9, M->FindComponentByClass<USkeletalMeshComponent>());
	for (const FTowerFolk25& T : TowerFolkNow25)
		if (T.Body.IsValid() && T.Body->IsVisible()) F(T.At, 10, T.Body.Get());
}

FString ARDDungeonGenerator::GetNpcsNear(FVector At, float RadiusCm) const
{
	int32 N[11] = { 0 };
	const double R = FMath::Max(100.0, (double)RadiusCm), R2 = R * R;
	ForEachNpc([&](const FVector& P, int32 K, const UPrimitiveComponent*)
	{
		if (FVector::DistSquared2D(P, At) <= R2 && FMath::Abs(P.Z - At.Z) < RDSqfZ) ++N[K];
	});
	int32 Total = 0;
	for (const int32 X : N) Total += X;
	const double AreaM2 = PI * FMath::Square(R / 100.0);
	FString L = FString::Printf(TEXT("%d"), Total);
	for (const int32 X : N) L += FString::Printf(TEXT("|%d"), X);
	return L + FString::Printf(TEXT("|%.1f|%.1f|%.2f"), R / 100.0, AreaM2, Total / AreaM2 * 100.0);
}

FString ARDDungeonGenerator::NpcDensityHud() const
{
	if (CVarRDNpcDensityShow.GetValueOnGameThread() == 0) { NpcDensLine.Reset(); return NpcDensLine; }
	const double Now = FPlatformTime::Seconds();
	if (Now - NpcDensAt < 0.5 && !NpcDensLine.IsEmpty()) return NpcDensLine;
	NpcDensAt = Now;
	const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!P) { NpcDensLine.Reset(); return NpcDensLine; }
	TArray<FString> F; GetNpcsNear(P->GetActorLocation(), RDSqfRadiusCm()).ParseIntoArray(F, TEXT("|"), false);
	if (F.Num() < 15) { NpcDensLine.Reset(); return NpcDensLine; }
	NpcDensLine = FString::Printf(TEXT("%s NPCs within %s m  ·  %s per 100 sq m"), *F[0], *F[12], *F[14]);
	return NpcDensLine;
}

void ARDDungeonGenerator::TickSquareMap(APawn* P)
{
	FRDSqfRun& R = GRDSqf;
	if (!R.bRead)
	{
		FString File;
		if (!FParse::Value(FCommandLine::Get(), TEXT("RDSquareMap="), File) || File.IsEmpty()) { R.bRead = true; return; }
		// (a level with no wilds (the castle, a dungeon) waits for the town's; the wilds' world is made after the generator's first ticks: it
		// is waited for, never taken as missing (a Shipping game writes no log: the first package run measured nothing and said nothing))
		if (!bWild) return;
		if (!Wild) return;
		R.bRead = true; R.File = File;
		FParse::Value(FCommandLine::Get(), TEXT("RDSquareMapStep="), R.StepM);
		FParse::Value(FCommandLine::Get(), TEXT("RDSquareMapRing="), R.RingM);
		FParse::Value(FCommandLine::Get(), TEXT("RDSquareMapSettle="), R.SettleS);
		FParse::Value(FCommandLine::Get(), TEXT("RDSquareMapMeasure="), R.MeasureS);
		FParse::Value(FCommandLine::Get(), TEXT("RDSquareMapFrames="), R.MinFrames);
		R.StepM = FMath::Max(1.f, R.StepM); R.RingM = FMath::Max(0.f, R.RingM);
		FString Cities, Hours = TEXT("12"), Re;
		FParse::Value(FCommandLine::Get(), TEXT("RDSquareMapCities="), Cities, false);
		FParse::Value(FCommandLine::Get(), TEXT("RDSquareMapHours="), Hours, false);
		TArray<FString> CityList, HourList;
		Cities.ParseIntoArray(CityList, TEXT(","), true);
		Hours.ParseIntoArray(HourList, TEXT(","), true);
		for (const FRDWildTown& Tw : Wild->Towns)
		{
			if (CityList.Num() > 0 && !CityList.ContainsByPredicate([&](const FString& C) { return RDSqfSqueeze(C) == RDSqfSqueeze(Tw.Name); })) continue;
			for (const FString& H : HourList) R.Jobs.Add(TPair<FString, float>(Tw.Name, FCString::Atof(*H)));
		}
		if (FParse::Value(FCommandLine::Get(), TEXT("RDSquareMapRecheck="), Re) && !Re.IsEmpty())
		{
			TArray<FString> Lines; FFileHelper::LoadFileToStringArray(Lines, *Re);
			for (const FString& L : Lines)
			{
				TArray<FString> F; L.ParseIntoArray(F, TEXT("|"), false);
				if (F.Num() < 4) continue;
				R.RecheckCity.Add(RDSqfSqueeze(F[0])); R.Recheck.Add(FVector(FCString::Atod(*F[2]), FCString::Atod(*F[3]), FCString::Atod(*F[1])));
			}
			R.bRecheck = true;
			UE_LOG(LogRDSquareFps, Log, TEXT("RDSQUAREMAP %d points to measure again from %s"), R.Recheck.Num(), *Re);
		}
		if (IConsoleVariable* Vs = IConsoleManager::Get().FindConsoleVariable(TEXT("r.VSync"))) Vs->Set(0, ECVF_SetByCode);
		if (IConsoleVariable* Mf = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"))) Mf->Set(0, ECVF_SetByCode);
		if (GEngine) GEngine->SetMaxFPS(0.f);
		const Scalability::FQualityLevels Q = Scalability::GetQualityLevels();
		const IConsoleVariable* Sp = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ScreenPercentage"));
		const FString Groups = FString::Printf(TEXT("res%.0f view%d aa%d shadow%d gi%d refl%d pp%d tex%d fx%d foliage%d shading%d"), Q.ResolutionQuality, Q.ViewDistanceQuality,
			Q.AntiAliasingQuality, Q.ShadowQuality, Q.GlobalIlluminationQuality, Q.ReflectionQuality, Q.PostProcessQuality, Q.TextureQuality, Q.EffectsQuality, Q.FoliageQuality, Q.ShadingQuality)
			+ TEXT(" upscaler ") + ARDDungeonGenerator::UpscalerState31().Replace(TEXT("|"), TEXT(","));
		RDSqfWrite(R.File, FString::Printf(TEXT("sqmap|info|%dx%d|%s|%s|%d|%.0f|%s|step %.1f ring %.1f settle %.1f measure %.1f frames %d"), GSystemResolution.ResX, GSystemResolution.ResY,
			*GRHIAdapterName, *FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M")), Q.GetSingleQualityLevel(), Sp ? Sp->GetFloat() : -1.f, *Groups,
			R.StepM, R.RingM, R.SettleS, R.MeasureS, R.MinFrames));
		UE_LOG(LogRDSquareFps, Log, TEXT("RDSQUAREMAP %d jobs into %s"), R.Jobs.Num(), *R.File);
		R.Job = 0; R.Stage = 0; R.T = 0.f;
	}
	if (R.File.IsEmpty() || !P || !GetWorld()) return;
	const float Dt = FApp::GetDeltaTime();
	R.T += Dt;
	// (what it waits for, every 30 s of real time while it waits before a point: a stall shows in its own file)
	auto Waiting = [&](const TCHAR* Why)
	{
		const double Now = FPlatformTime::Seconds();
		if (Now - R.WaitSaid < 30.0) return;
		R.WaitSaid = Now;
		RDSqfWrite(R.File, FString::Printf(TEXT("sqmap|wait|%d|%d|%s|town %s placed %d loading %d travel %d inflight %d building %d"), R.Job, R.Stage, Why,
			*TownName, bTownPlaced ? 1 : 0, bTownLoading ? 1 : 0, bTownTraveling ? 1 : 0, WildInFlight.Num(), WildBuilding.Num()));
	};
	if (bTown && !bTownPlaced && R.Stage == 0 && R.Job == 0) { Waiting(TEXT("the first town")); return; }
	WildLastEngaged = GetWorld()->GetTimeSeconds();          // (no encounter of the director's while it measures)
	APlayerController* PC = Cast<APlayerController>(P->GetController());
	if (PC && PC->MyHUD) PC->MyHUD->bShowHUD = false;
	if (PlayerCombat && !PlayerCombat->IsDead()) PlayerCombat->SetHealth(PlayerCombat->GetMaxHealth());
	if (!IsWildReady()) { Waiting(TEXT("the wilds")); return; }
	if (!R.Jobs.IsValidIndex(R.Job))
	{
		RDSqfWrite(R.File, TEXT("sqmap|done"));
		UE_LOG(LogRDSquareFps, Log, TEXT("RDSQUAREMAP done"));
		R.File.Reset();
		FPlatformMisc::RequestExit(false);
		return;
	}
	const FString City = R.Jobs[R.Job].Key;
	const float Hour = R.Jobs[R.Job].Value;
	ARDSection* S = GetSection(FIntPoint::ZeroValue);
	auto NextJob = [&](const TCHAR* Why)
	{
		if (Why) RDSqfWrite(R.File, FString::Printf(TEXT("sqmap|jobskip|%s|%.0f|%s"), *City, Hour, Why));
		else RDSqfWrite(R.File, FString::Printf(TEXT("sqmap|jobdone|%s|%.0f|%.0f"), *City, Hour, FPlatformTime::Seconds() - R.JobStart));
		++R.Job; R.Stage = 0; R.T = 0.f; R.Ready = 0.f; R.Pts.Reset(); R.Pi = 0; R.Yi = 0;
	};
	ACharacter* Ch = Cast<ACharacter>(P);
	const float Half = Ch && Ch->GetCapsuleComponent() ? Ch->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.f;
	const float Rad = Ch && Ch->GetCapsuleComponent() ? Ch->GetCapsuleComponent()->GetScaledCapsuleRadius() : 34.f;
	auto Face = [&](float Yaw)
	{
		P->SetActorRotation(FRotator(0.f, Yaw, 0.f));
		if (PC) PC->SetControlRotation(FRotator(-5.f, Yaw, 0.f));
	};
	auto PutAt = [&](const FVector& At)
	{
		P->SetActorLocation(At, false, nullptr, ETeleportType::TeleportPhysics);
		if (Ch) Ch->GetCharacterMovement()->StopMovementImmediately();
		R.Placed = At; R.MovedMax = 0.0;
	};
	// (the NPCs near her now and on her screen: one sample of the four counts)
	auto Sample = [&]()
	{
		const FVector Her = P->GetActorLocation();
		int32 N10 = 0, N20 = 0, NScreen = 0, NDrawn = 0;
		int32 Vx = 0, Vy = 0; if (PC) PC->GetViewportSize(Vx, Vy);
		ForEachNpc([&](const FVector& At, int32, const UPrimitiveComponent* Body)
		{
			if (FMath::Abs(At.Z - Her.Z) >= RDSqfZ) return;
			const double D2 = FVector::DistSquared2D(At, Her);
			if (D2 <= 1000.0 * 1000.0) ++N10;
			if (D2 <= 2000.0 * 2000.0) ++N20;
			FVector2D Sc;
			if (PC && D2 <= 15000.0 * 15000.0 && PC->ProjectWorldLocationToScreen(At + FVector(0, 0, 90.f), Sc, true) && Sc.X >= 0 && Sc.Y >= 0 && Sc.X < Vx && Sc.Y < Vy)
			{
				++NScreen;
				if (Body && Body->WasRecentlyRendered(0.25f)) ++NDrawn;
			}
		});
		R.N10 += N10; R.N20 += N20; R.NScreen += NScreen; R.NDrawn += NDrawn; ++R.NSamples;
	};
	auto StartPoint = [&]()
	{
		R.Yi = 0; R.N10 = R.N20 = R.NScreen = R.NDrawn = 0.0; R.NSamples = 0;
		PutAt(R.Pts[R.Pi].At);
		Face(0.f);
		R.Stage = 4; R.T = 0.f;
	};
	// (the hour held: set again only once the clock has moved 3 minutes of the day (7.5 s), so the sun, sky light and fog go to the
	//  render thread four times a second as in play (TickDayNight), not every measured frame (PR #257's review: SetTownHour every tick))
	// (-RDSquareMapHourTick: the hour set every tick, as the maps of 2026-12-13 were measured; for a comparison of the two)
	static const bool bHourTick = FParse::Param(FCommandLine::Get(), TEXT("RDSquareMapHourTick"));
	if (bTown && (bHourTick || FMath::Abs(TownHour - Hour) > 0.05f)) SetTownHour(Hour);
	switch (R.Stage)
	{
	case 0:
	{
		if (InBuilding17 >= 0) LeaveBuilding17();
		bool bOk = true;
		if (TownName != City) { bTravelForced = true; bOk = WildTravelToTown(City); bTravelForced = false; }
		if (!bOk) { NextJob(TEXT("travel refused")); return; }
		SetTownHour(Hour); SetWeather(0, true); bWeatherHeld = true;
		R.Stage = 1; R.T = 0.f; R.Ready = 0.f; R.JobStart = FPlatformTime::Seconds();
		return;
	}
	case 1:
	{
		const bool bBusy = (WildInFlight.Num() > 0 || WildBuilding.Num() > 0) || bTownLoading || bTownTraveling || !S || S->IsBuilding()
			|| TownName != City || !bTownPlaced || S->TownSquare.Area() <= 0;
		if (R.T > R.GiveS) { NextJob(TEXT("the city was not built in 240 s")); return; }
		if (bBusy) { R.Ready = 0.f; Waiting(TEXT("the city")); return; }
		R.Ready += Dt;
		if (R.Ready < 2.f) return;
		const FIntPoint Sq((S->TownSquare.Min.X + S->TownSquare.Max.X) / 2, (S->TownSquare.Min.Y + S->TownSquare.Max.Y) / 2);
		R.SquareMid = S->LocalToWorld(Sq);
		PutAt(R.SquareMid + FVector(0, 0, Half + 20.f));
		Face(0.f);
		R.Stage = 2; R.T = 0.f;
		return;
	}
	case 2:
	{
		// (the city settled round her in its square: the crowd filled, the streaming done)
		if (R.T < R.CitySettleS) return;
		// (PR #257's review: the section looked up anew each tick can be gone or building again after the settle: wait for it again)
		if (!S || S->IsBuilding()) { R.Stage = 1; R.T = 0.f; R.Ready = 0.f; return; }
		const float TS = TileSize;
		const int32 Step = FMath::Max(1, FMath::RoundToInt32(R.StepM * 100.f / TS)), Ring = FMath::CeilToInt32(R.RingM * 100.f / TS);
		const FIntRect Sq = S->TownSquare;
		const FVector A = S->LocalToWorld(Sq.Min), B = S->LocalToWorld(Sq.Max - FIntPoint(1, 1));
		RDSqfWrite(R.File, FString::Printf(TEXT("sqmap|square|%s|%.0f|%.2f|%.2f|%.2f|%.2f|%.2f"), *City, Hour, (FMath::Min(A.X, B.X) - TS * 0.5) / 100.0,
			(FMath::Min(A.Y, B.Y) - TS * 0.5) / 100.0, (FMath::Max(A.X, B.X) + TS * 0.5) / 100.0, (FMath::Max(A.Y, B.Y) + TS * 0.5) / 100.0, TS / 100.0));
		RDSqfWrite(R.File, FString::Printf(TEXT("sqmap|count|%s|%.0f|%s"), *City, Hour, *GetSquareNpcs()));
		FCollisionQueryParams Qp(SCENE_QUERY_STAT(RDSquareMap), false, P);
		const FCollisionShape Cap = FCollisionShape::MakeCapsule(Rad, Half);
		auto Kind = [&](const FIntPoint& T) { return !S->IsWalkable(T) ? (S->RoomAtLocal(T) >= 0 ? 1 : 2) : S->RoomAtLocal(T) >= 0 ? 1 : 0; };
		// (every tile of the band, for the picture: open ground, a building's room, blocked (a stand, a well, a statue), off the section)
		for (int32 X = Sq.Min.X - Ring; X < Sq.Max.X + Ring; ++X)
			for (int32 Y = Sq.Min.Y - Ring; Y < Sq.Max.Y + Ring; ++Y)
			{
				const FIntPoint T(X, Y);
				const FVector W = S->LocalToWorld(T);
				const int32 K = (X < 0 || Y < 0 || X >= SectionTiles || Y >= SectionTiles) ? 3 : Kind(T);
				RDSqfWrite(R.File, FString::Printf(TEXT("sqmap|tile|%s|%.0f|%.2f|%.2f|%d|%d"), *City, Hour, W.X / 100.0, W.Y / 100.0, K, Sq.Contains(T) ? 1 : 0));
			}
		// (the points: every Step tiles, on open walkable ground with room for her capsule; one that is not takes the nearest of its
		// neighbours that is, or is skipped and said so)
		for (int32 X = Sq.Min.X - Ring; X < Sq.Max.X + Ring; X += Step)
		{
			TArray<FRDSqfPoint> Row;
			for (int32 Y = Sq.Min.Y - Ring; Y < Sq.Max.Y + Ring; Y += Step)
			{
				const FIntPoint T0(X, Y);
				const FVector W0 = S->LocalToWorld(T0);
				FString Why = TEXT("no open ground within a tile");
				bool bFound = false;
				FRDSqfPoint Pt;
				TArray<FIntPoint> Cand = { T0 };
				for (int32 Dx = -1; Dx <= 1; ++Dx) for (int32 Dy = -1; Dy <= 1; ++Dy) if (Dx || Dy) Cand.Add(T0 + FIntPoint(Dx, Dy));
				for (const FIntPoint& T : Cand)
				{
					if (T.X < 0 || T.Y < 0 || T.X >= SectionTiles || T.Y >= SectionTiles || Kind(T) != 0) continue;
					const FVector W = S->LocalToWorld(T);
					FHitResult H;
					if (!GetWorld()->LineTraceSingleByChannel(H, W + FVector(0, 0, 250.f), W - FVector(0, 0, 1500.f), ECC_Pawn, Qp)) { Why = TEXT("no ground under it"); continue; }
					const FVector At = H.ImpactPoint + FVector(0, 0, Half + 5.f);
					if (GetWorld()->OverlapBlockingTestByChannel(At, FQuat::Identity, ECC_Pawn, Cap, Qp)) { Why = TEXT("no room for her"); continue; }
					Pt.At = At; Pt.bInSquare = Sq.Contains(T); bFound = true; break;
				}
				if (bFound && R.bRecheck)
				{
					bool bWanted = false;
					for (int32 I = 0; I < R.Recheck.Num() && !bWanted; ++I)
						bWanted = R.RecheckCity[I] == RDSqfSqueeze(City) && FMath::Abs(R.Recheck[I].Z - Hour) < 0.5
							&& FVector2D::Distance(FVector2D(R.Recheck[I].X, R.Recheck[I].Y), FVector2D(Pt.At.X / 100.0, Pt.At.Y / 100.0)) < 1.5;
					if (!bWanted) continue;
				}
				if (bFound) Row.Add(Pt);
				else RDSqfWrite(R.File, FString::Printf(TEXT("sqmap|skip|%s|%.0f|%.2f|%.2f|%s"), *City, Hour, W0.X / 100.0, W0.Y / 100.0, *Why));
			}
			// (back and forth along the rows: the next point is always beside the last)
			if (((X - (Sq.Min.X - Ring)) / Step) % 2 == 1) Algo::Reverse(Row);
			R.Pts.Append(Row);
		}
		RDSqfWrite(R.File, FString::Printf(TEXT("sqmap|job|%s|%.0f|%d"), *City, Hour, R.Pts.Num()));
		UE_LOG(LogRDSquareFps, Log, TEXT("RDSQUAREMAP %s at %.0f: %d points"), *City, Hour, R.Pts.Num());
		if (R.Pts.Num() == 0) { NextJob(TEXT("no points")); return; }
		R.Pi = 0;
		StartPoint();
		return;
	}
	case 4:
	{
		// (a way's settle: the view turned, its streaming and the camera's lag over; then the NPCs counted once, before the measure)
		R.MovedMax = FMath::Max(R.MovedMax, FVector::Dist2D(P->GetActorLocation(), R.Placed));
		if (R.T < R.SettleS) return;
		Sample();
		R.Frames.Reset(); R.Game = R.Draw = R.Gpu = 0.0;
		R.Stage = 5; R.T = 0.f;
		return;
	}
	case 5:
	{
		R.MovedMax = FMath::Max(R.MovedMax, FVector::Dist2D(P->GetActorLocation(), R.Placed));
		R.Frames.Add(Dt);
		R.Game += FPlatformTime::ToMilliseconds(GGameThreadTime); R.Draw += FPlatformTime::ToMilliseconds(GRenderThreadTime);
		R.Gpu += FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles(0));
		const int32 N = R.Frames.Num();
		if (R.T < 8.f && (R.T < R.MeasureS || N < R.MinFrames)) return;
		Sample();          // (and once after: the counts are the mean of the two)
		double Sum = 0.0; for (const float F : R.Frames) Sum += F;
		TArray<float> Sorted = R.Frames; Sorted.Sort();
		const float P95 = 1000.f * Sorted[FMath::Clamp(FMath::FloorToInt(N * 0.95f), 0, N - 1)];
		const FRDSqfPoint& Pt = R.Pts[R.Pi];
		const float Ns = FMath::Max(1, R.NSamples);
		RDSqfWrite(R.File, FString::Printf(TEXT("sqmap|pt|%s|%.0f|%d|%.2f|%.2f|%d|%.2f|%.2f|%.2f|%.2f|%.2f|%d|%.1f|%.1f|%.1f|%.1f|%d|%.0f"), *City, Hour, R.Pi,
			Pt.At.X / 100.0, Pt.At.Y / 100.0, R.Yi * 90, N / FMath::Max(Sum, 1e-6), P95, R.Game / N, R.Draw / N, R.Gpu / N, N,
			R.N10 / Ns, R.N20 / Ns, R.NScreen / Ns, R.NDrawn / Ns, Pt.bInSquare ? 1 : 0, R.MovedMax));
		R.N10 = R.N20 = R.NScreen = R.NDrawn = 0.0; R.NSamples = 0;
		if (++R.Yi < 4)
		{
			// (the next way: put back where the point is, if anyone pushed her)
			PutAt(Pt.At);
			Face(R.Yi * 90.f);
			R.Stage = 4; R.T = 0.f;
			return;
		}
		// (the point done: who is round it, and where everyone stands near the square)
		RDSqfWrite(R.File, FString::Printf(TEXT("sqmap|near|%s|%.0f|%d|%s"), *City, Hour, R.Pi, *GetNpcsNear(Pt.At, 1000.f)));
		ForEachNpc([&](const FVector& At, int32 K, const UPrimitiveComponent*)
		{
			if (FVector::DistSquared2D(At, R.SquareMid) > 8000.0 * 8000.0 || FMath::Abs(At.Z - R.SquareMid.Z) >= RDSqfZ) return;
			RDSqfWrite(R.File, FString::Printf(TEXT("sqmap|npc|%s|%.0f|%d|%.2f|%.2f|%d"), *City, Hour, R.Pi, At.X / 100.0, At.Y / 100.0, K));
		});
		if (++R.Pi >= R.Pts.Num()) { NextJob(nullptr); return; }
		StartPoint();
		return;
	}
	default: R.Stage = 0; return;
	}
}

namespace
{
	ARDDungeonGenerator* RDSqfGenerator(UWorld* World)
	{
		if (World) for (TActorIterator<ARDDungeonGenerator> It(World); It; ++It) return *It;
		return nullptr;
	}

	void RDNpcDensityCommand(const TArray<FString>& Args, UWorld* World, FOutputDevice& Ar)
	{
		ARDDungeonGenerator* G = RDSqfGenerator(World);
		if (!G) { Ar.Log(TEXT("rd.NpcDensity: no generator in this world")); return; }
		if (Args.Num() > 0)
		{
			const FString A = Args[0].TrimStartAndEnd();
			if (!A.IsNumeric() || FCString::Atof(*A) <= 0.f)
			{
				Ar.Log(TEXT("rd.NpcDensity [radius m]: the NPCs within the radius of her (1-200 m; rd.NpcDensityRadius keeps it)"));
				return;
			}
			CVarRDNpcDensityRadius->Set(FMath::Clamp(FCString::Atof(*A), 1.f, 200.f), ECVF_SetByConsole);
		}
		const APawn* P = UGameplayStatics::GetPlayerPawn(World, 0);
		if (!P) { Ar.Log(TEXT("rd.NpcDensity: she is not in this world")); return; }
		TArray<FString> F; G->GetNpcsNear(P->GetActorLocation(), RDSqfRadiusCm()).ParseIntoArray(F, TEXT("|"), false);
		if (F.Num() < 15) return;
		FString Kinds;
		for (int32 K = 0; K < 11; ++K)
			if (FCString::Atoi(*F[1 + K]) > 0) Kinds += FString::Printf(TEXT("%s%s %s"), Kinds.IsEmpty() ? TEXT("") : TEXT(", "), RDSqfKinds[K], *F[1 + K]);
		const FString Say = FString::Printf(TEXT("rd.NpcDensity: %s NPCs within %s m of her (%s sq m): %s per 100 sq m%s%s; %.0f fps"), *F[0], *F[12], *F[13], *F[14],
			Kinds.IsEmpty() ? TEXT("") : TEXT(" ("), Kinds.IsEmpty() ? TEXT("") : *(Kinds + TEXT(")")), FApp::GetDeltaTime() > 1e-5 ? 1.0 / FApp::GetDeltaTime() : 0.0);
		Ar.Log(Say);
		UE_LOG(LogRDSquareFps, Display, TEXT("%s"), *Say);
		if (G->GetPlayerCombat()) G->GetPlayerCombat()->ShowMessage(Say.Len() > 160 ? Say.Left(157) + TEXT("...") : Say);
	}

	FAutoConsoleCommandWithWorldArgsAndOutputDevice GRDNpcDensityCmd(TEXT("rd.NpcDensity"),
		TEXT("rd.NpcDensity [radius m]: the NPCs within the radius of her (rd.NpcDensityRadius, 10 m), by kind, and their density per 100 square metres"),
		FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateStatic(&RDNpcDensityCommand));
}
