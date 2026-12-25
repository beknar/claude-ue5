// The user's list of 2026-12-05 (docs/improvements24.txt; the plan docs/improvements24_plan.md), PR 6: the squares' crowd, the generator's
// and the town section's side (the crowd itself: RDCrowd24.cpp).
//   - one ARDCrowd24 a town's section, made once the section is built (Brokenspire, the wild towns, Vel Morrath, Ashenreach, Graymourne,
//     Kethrys Spire, Heaven), taken away with it; rd.Crowd24 0 none;
//   - its looks by the city (CrowdLooks24's weights: the town's own name, Heaven's for plan 5, else Brokenspire's medieval pool);
//   - its number by the hour: none 21:00 to 6:30, rising 6:30 to 8:30, the Crowd line's by day (CrowdCounts24: Low / Medium / High,
//     the Gameplay page, GameUserSettings.ini [RandomDungeon.Options] Crowd, -RDCrowd=), falling 19:00 to 21:00;
//   - the square's ground for it: its walkable tiles less the footprints, the stands (and their keepers behind), the well, the posts, the
//     works' places and the doors; its waypoints; a way over its free tiles; a building between the camera and a member.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDCrowd24.h"
#include "RD/RDTown.h"
#include "RD/RDList25a.h"
#include "Engine/World.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "Algo/Reverse.h"
#include "HAL/IConsoleManager.h"
#include "RenderTimer.h"
#include "DynamicRHI.h"
#include "RHI.h"
#include "UnrealClient.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList24f, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDCrowd24(TEXT("rd.Crowd24"), 1, TEXT("A market-day crowd in every city's square (1), or none (0)"));
	int32 RDC24Choice = -1;
	const FIntPoint RDC24Dir4[4] = { FIntPoint(-1, 0), FIntPoint(1, 0), FIntPoint(0, -1), FIntPoint(0, 1) };
	TWeakObjectPtr<ARDSection> RDC24Refused;
	/** why there is no crowd now (the tests wait on it) */
	FString RDC24WhyNot = TEXT("not ticked yet");
}

// ================================================================================================ the Crowd line
int32 ARDDungeonGenerator::CrowdChoice24()
{
	if (RDC24Choice < 0)
	{
		int32 M = 1, Cmd = -1;
		if (GConfig) GConfig->GetInt(TEXT("RandomDungeon.Options"), TEXT("Crowd"), M, GGameUserSettingsIni);
		if (FParse::Value(FCommandLine::Get(), TEXT("RDCrowd="), Cmd)) M = Cmd;
		RDC24Choice = FMath::Clamp(M, 0, 2);
	}
	return RDC24Choice;
}

void ARDDungeonGenerator::SetCrowdChoice24(int32 Mode, bool bKeep)
{
	RDC24Choice = FMath::Clamp(Mode, 0, 2);
	if (bKeep && GConfig) { GConfig->SetInt(TEXT("RandomDungeon.Options"), TEXT("Crowd"), RDC24Choice, GGameUserSettingsIni); GConfig->Flush(false, GGameUserSettingsIni); }
	UE_LOG(LogRDList24f, Log, TEXT("RDCROWD24 the Crowd line: %s%s"), *CrowdName24(RDC24Choice), bKeep ? TEXT(" (kept)") : TEXT(""));
}

FString ARDDungeonGenerator::CrowdName24(int32 Mode)
{
	static const TCHAR* N[3] = { TEXT("Low"), TEXT("Medium"), TEXT("High") };
	return N[FMath::Clamp(Mode, 0, 2)];
}

int32 ARDDungeonGenerator::CrowdWant24(float Hour) const
{
	const int32 C = CrowdChoice24();
	const int32 Day = FMath::Max(0, C == 0 ? CrowdCounts24.X : C == 1 ? CrowdCounts24.Y : CrowdCounts24.Z);
	const float H = FMath::Fmod(FMath::Fmod(Hour, 24.f) + 24.f, 24.f);
	if (H < 6.5f || H >= 21.f) return 0;
	if (H < 8.5f) return FMath::RoundToInt(Day * (H - 6.5f) / 2.f);
	if (H < 19.f) return Day;
	return FMath::RoundToInt(Day * (21.f - H) / 2.f);
}

// ================================================================================================ made and taken away with the town
void ARDDungeonGenerator::TickCrowd24(float Dt)
{
	ARDSection* S = GetSection(FIntPoint::ZeroValue);
	const bool bWant = CVarRDCrowd24.GetValueOnGameThread() != 0 && bTown && S && !S->IsBuilding() && S->TownSquare.Area() > 0 && CrowdLooks24.Num() > 0;
	if (Crowd24 && (!bWant || Crowd24->Section.Get() != S))
	{
		UE_LOG(LogRDList24f, Log, TEXT("RDCROWD24 taken away (%s): %d members"), !bWant ? TEXT("off, or no town") : TEXT("another town"), Crowd24->Members.Num());
		Crowd24->Clear(); Crowd24->Destroy(); Crowd24 = nullptr;
	}
	RDC24WhyNot = Crowd24 ? FString(TEXT("made")) : CVarRDCrowd24.GetValueOnGameThread() == 0 ? FString(TEXT("rd.Crowd24 0")) : !bTown ? FString(TEXT("no town level"))
		: !S ? FString(TEXT("no town section")) : S->IsBuilding() ? FString(TEXT("the town is being built")) : S->TownSquare.Area() <= 0 ? FString(TEXT("no square"))
		: CrowdLooks24.Num() == 0 ? FString(TEXT("no looks (963 crowd)")) : FString(TEXT("to be made"));
	if (Crowd24)
	{
		if (const float Sd = SigStepDt25(Crowd24, Dt); Sd > 0.f) Crowd24->Step(Sd);          // (the list of 2026-12-07, PR 3: at the significance manager's rate, the time passed given (RDList25c.cpp))
		{ RD_SYS25(Wander); Crowd24->WanderStep25(Dt); }          // (PR 10: the wanderers walk the whole town, every frame (RDList25h.cpp); PR 1's profile times it as sys:wander)
		return;
	}
	if (!bWant || !GetWorld()) return;
	if (RDC24Refused.Get() == S) { RDC24WhyNot = TEXT("no looks for this city"); return; }
	// (the city's looks: its own name's, Heaven's for the modern plan, else Brokenspire's (every medieval town))
	auto Gather = [&](const FString& Key, TArray<int32>& L, TArray<float>& W)
	{
		L.Reset(); W.Reset();
		for (int32 I = 0; I < CrowdLooks24.Num(); ++I)
			if (const float* F = CrowdLooks24[I].CityWeights.Find(Key); F && *F > 0.f && CrowdLooks24[I].Mesh) { L.Add(I); W.Add(*F); }
	};
	TArray<int32> L; TArray<float> W;
	FString City = TownName;
	Gather(City, L, W);
	if (L.Num() == 0 && TownPlan == 5) { City = TEXT("Heaven"); Gather(City, L, W); }
	if (L.Num() == 0) { City = TEXT("Brokenspire"); Gather(City, L, W); }
	if (L.Num() == 0)
	{
		RDC24Refused = S;
		UE_LOG(LogRDList24f, Warning, TEXT("RDCROWD24 no looks for %s (nor Brokenspire's): no crowd (963 squares24 crowd)"), *TownName);
		return;
	}
	FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ARDCrowd24* C = GetWorld()->SpawnActor<ARDCrowd24>(ARDCrowd24::StaticClass(), FTransform::Identity, Sp);
	if (!C) return;
	// (its draws: the town's own seed and name, never the plan's or the section's streams)
	C->Init(this, S, City, L, W, HashCombine((uint32)S->Seed * 2654435761u, GetTypeHash(TownName)) ^ 0xC20D24u);
	Crowd24 = C; RDC24WhyNot = TEXT("made");
	C->WanderAdopt25();          // (the list of 2026-12-07, PR 10: the wanderers of the crowd it replaces this moment, if any (RDList25h.cpp))
	UE_LOG(LogRDList24f, Log, TEXT("RDCROWD24 %s's square (%s's looks, %d): %d wanted at %.2f h (%s)"), *TownName, *City, L.Num(), CrowdWant24(CrowdHour24()), CrowdHour24(), *CrowdName24(CrowdChoice24()));
}

void ARDDungeonGenerator::RebuildCrowd24()
{
	// (the list of 2026-12-07, PR 10: the wanderers kept, and the crowd made again at once so the new one takes them over in the same frame;
	// list 24 makes the crowd again whenever the Crowd line changes or the square's clutter is laid again)
	const bool bHad = Crowd24 != nullptr;
	if (Crowd24) { Crowd24->WanderKeep25(); Crowd24->Clear(); Crowd24->Destroy(); Crowd24 = nullptr; }
	RDC24Refused = nullptr;
	if (bHad) TickCrowd24(0.f);
}

// ================================================================================================ the tests
TArray<FString> ARDDungeonGenerator::GetCrowdLines24() const
{
	TArray<FString> Out;
	// (the crowd's own: PR 7's shoppers and passers are listed by GetShopLines24)
	if (const ARDCrowd24* C = Crowd24.Get()) for (int32 I = 0; I < C->Members.Num(); ++I) if (C->Members[I].Kind == 0) Out.Add(C->MemberLine(I));
	return Out;
}

int32 ARDDungeonGenerator::GetCrowdCount24() const
{
	return Crowd24 ? Crowd24->CrowdNum24() : 0;
}

FString ARDDungeonGenerator::GetCrowdState24() const
{
	const ARDCrowd24* C = Crowd24.Get();
	if (!C) return FString::Printf(TEXT("%d|-|0|%d|0|0|0|0|0|0|0|0|0|0|0|0.000|0|0|%.2f|%d|0|0.000|0|0|0|%s"), CVarRDCrowd24.GetValueOnGameThread(), CrowdWant24(CrowdHour24()), CrowdHour24(), CrowdChoice24(), *RDC24WhyNot);
	return FString::Printf(TEXT("%d|%s|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d|%.3f|%d|%d|%.2f|%d|%d|%.3f|%d|%d|%d|%s|%d|%d|%d|%d"), CVarRDCrowd24.GetValueOnGameThread(), *C->City, C->Looks.Num(), C->Want, C->CrowdNum24(),
		C->FadingIn, C->FadingOut, C->Bands[0], C->Bands[1], C->Bands[2], C->Bands[3], C->Bands[4], C->Shadows, C->Instances, C->CapsOn, C->PassMs, C->LinesMade, C->LinesRefused,
		CrowdHour24(), CrowdChoice24(), C->FadedSlots, C->BandMs, C->bDormant ? 1 : 0, C->FadedNow, C->FadedNowSteady, *RDC24WhyNot, C->Steps, C->Passes, C->AddFails, C->bFilled ? 1 : 0);
}

FString ARDDungeonGenerator::GetTickGates24() const
{
	const UWorld* W = GetWorld();
	return FString::Printf(TEXT("%d|%d|%d|%d|%d|%d|%.2f|%.2f"), GenTicks, W && W->IsPaused() ? 1 : 0, bMenuOpen ? 1 : 0, IsTownPanelOpen() ? 1 : 0, bOpeningMenu ? 1 : 0,
		bCover16 ? 1 : 0, W ? W->GetTimeSeconds() : -1.f, W ? W->GetRealTimeSeconds() : -1.f);
}

FString ARDDungeonGenerator::GetFrameTimes24() const
{
	const float Frame = GetWorld() ? GetWorld()->GetDeltaSeconds() * 1000.f : 0.f;
	return FString::Printf(TEXT("%.2f|%.2f|%.2f|%.2f|%.2f"), FPlatformTime::ToMilliseconds(GGameThreadTime), FPlatformTime::ToMilliseconds(GRenderThreadTime),
		FPlatformTime::ToMilliseconds(GRHIThreadTime), FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles(0)), Frame);
}

FString ARDDungeonGenerator::CrowdPointWhy24(FVector At, float R) const
{
	const ARDSection* S = GetSection(FIntPoint::ZeroValue);
	return S ? S->CrowdWhy24(At, R) : FString(TEXT("no town"));
}

TArray<FString> ARDDungeonGenerator::GetCrowdPoints24() const
{
	TArray<FString> Out;
	const ARDCrowd24* C = Crowd24.Get();
	if (!C) return Out;
	auto Add = [&](const TCHAR* K, const TArray<FVector>& Ps) { for (const FVector& P : Ps) Out.Add(FString::Printf(TEXT("%s|%.0f|%.0f|%.0f"), K, P.X, P.Y, P.Z)); };
	Add(TEXT("stall"), C->PStalls); Add(TEXT("well"), C->PWells); Add(TEXT("mouth"), C->PMouths); Add(TEXT("free"), C->PFree);
	return Out;
}

// ================================================================================================ the square's ground
void ARDSection::CrowdCache24() const
{
	// (what lies near the square, gathered once: a point's test reads these few, not the whole town's; again when the town changes)
	const uint32 Key = HashCombine(HashCombine((uint32)TownFeet.Num() + 1u, (uint32)TownSpots.Num()), HashCombine((uint32)TownPosts.Num(), HashCombine((uint32)TownWorks.Num(), (uint32)TownBlds.Num())));
	if (CrowdFeetN24 == Key) return;
	CrowdFeetN24 = Key;
	CrowdFeet24.Reset(); CrowdSpots24.Reset(); CrowdPosts24.Reset(); CrowdWorks24.Reset(); CrowdDoors24.Reset();
	const float M = Generator ? Generator->TileSize : 300.f;
	const FVector Lo = TileWorld(TownSquare.Min) - FVector(M * 0.5f + 600.f), Hi = TileWorld(TownSquare.Max - FIntPoint(1, 1)) + FVector(M * 0.5f + 600.f);
	for (int32 I = 0; I < TownFeet.Num(); ++I)
	{
		const FFoot& F = TownFeet[I];
		if (F.C.X > Lo.X && F.C.X < Hi.X && F.C.Y > Lo.Y && F.C.Y < Hi.Y) CrowdFeet24.Add(I);
	}
	auto Near = [&](const FVector& P) { return P.X > Lo.X && P.X < Hi.X && P.Y > Lo.Y && P.Y < Hi.Y; };
	for (int32 I = 0; I < TownSpots.Num(); ++I) if (Near(TownSpots[I].At)) CrowdSpots24.Add(I);
	for (int32 I = 0; I < TownPosts.Num(); ++I) if (Near(TownPosts[I].At)) CrowdPosts24.Add(I);
	for (int32 I = 0; I < TownWorks.Num(); ++I) if (Near(TownWorks[I].At)) CrowdWorks24.Add(I);
	for (const FTownBld& B : TownBlds) if (B.DoorSide >= 0 && B.DoorSide <= 3) CrowdDoors24.Add(B.DoorTile + RDC24Dir4[B.DoorSide]);
	// (the square's tiles a crowd member may stand on: their middles free within 30 cm)
	CrowdGrid24.SetNumZeroed(FMath::Max(TownSquare.Area(), 0));
	int32 Free = 0;
	for (int32 X = TownSquare.Min.X; X < TownSquare.Max.X; ++X)
		for (int32 Y = TownSquare.Min.Y; Y < TownSquare.Max.Y; ++Y)
		{
			const FIntPoint T(X, Y);
			const FVector C = TileWorld(T);
			const uint8 Ok = CrowdWhy24(FVector(C.X, C.Y, C.Z), 30.f).IsEmpty() ? 1 : 0;
			CrowdGrid24[(Y - TownSquare.Min.Y) * TownSquare.Width() + (X - TownSquare.Min.X)] = Ok;
			Free += Ok;
		}
	UE_LOG(LogRDList24f, Log, TEXT("RDCROWD24 the square %dx%d tiles: %d footprints near it, %d tiles free"), TownSquare.Width(), TownSquare.Height(), CrowdFeet24.Num(), Free);
}

FString ARDSection::CrowdWhy24(const FVector& P, float R) const
{
	CrowdCache24();
	const FIntPoint T = WorldToLocal(P);
	if (!In(T) || Type.Num() != N * N) return TEXT("off the town");
	if (!TownSquare.Contains(T)) return TEXT("off the square");
	if (!IsWalkable(T)) return Blocked.IsValidIndex(Idx(T)) && Blocked[Idx(T)] ? TEXT("a blocked tile") : TEXT("no ground");
	const FVector2D Q(P.X, P.Y);
	for (const int32 I : CrowdFeet24)
	{
		if (!TownFeet.IsValidIndex(I)) continue;
		const FFoot& F = TownFeet[I];
		const FVector2D D = (Q - F.C).GetRotated(-F.Yaw);
		if (FMath::Abs(D.X) <= F.H.X + R && FMath::Abs(D.Y) <= F.H.Y + R) return FString::Printf(TEXT("a footprint (%s)"), *F.Name.ToString());
	}
	for (const int32 Si : CrowdSpots24)
	{
		if (!TownSpots.IsValidIndex(Si)) continue;
		const FTownSpot& Sp = TownSpots[Si];
		const float D = FVector::Dist2D(Sp.At, P);
		if (D > 900.f) continue;
		if (Sp.Kind == TS_Stall)
		{
			// (the stand and its keeper's room behind it: 3.1 m back from its front's line to 2.3 m behind its middle, 3.4 m across)
			const FVector2D Dd = (Q - FVector2D(Sp.At.X, Sp.At.Y)).GetRotated(-Sp.Yaw);
			if (Dd.X <= 150.f + R && Dd.X >= -310.f - R && FMath::Abs(Dd.Y) <= 170.f + R) return TEXT("a stand");
			continue;
		}
		const float Need = Sp.Kind == TS_Fountain ? 420.f : Sp.Kind == TS_Well ? 150.f : Sp.Kind == TS_Circle || Sp.Kind == TS_Rune ? 220.f : 80.f;
		if (D < Need + R) return FString::Printf(TEXT("a spot (%d)"), (int32)Sp.Kind);
	}
	for (const int32 Pi : CrowdPosts24) if (TownPosts.IsValidIndex(Pi) && FVector::Dist2D(TownPosts[Pi].At, P) < 90.f + R) return TEXT("a post");
	for (const int32 Wi : CrowdWorks24) if (TownWorks.IsValidIndex(Wi) && FVector::Dist2D(TownWorks[Wi].At, P) < 90.f + R) return TEXT("a place of work");
	if (CrowdDoors24.Contains(T)) return TEXT("before a door");
	return FString();
}

bool ARDSection::CrowdSegFree24(const FVector& A, const FVector& B, float R) const
{
	const float L = FVector::Dist2D(A, B);
	const int32 Ns = FMath::Max(1, FMath::CeilToInt(L / 40.f));
	for (int32 I = 0; I <= Ns; ++I) if (!CrowdFree24(FMath::Lerp(A, B, (float)I / Ns), R)) return false;
	return true;
}

bool ARDSection::CrowdTilePath24(const FVector& A, const FVector& B, TArray<FVector>& Out) const
{
	Out.Reset();
	CrowdCache24();
	const FIntRect Sq = TownSquare;
	if (Sq.Area() <= 0 || CrowdGrid24.Num() != Sq.Area()) return false;
	auto Ok = [&](const FIntPoint& T) { return Sq.Contains(T) && CrowdGrid24[(T.Y - Sq.Min.Y) * Sq.Width() + (T.X - Sq.Min.X)] != 0; };
	auto Ix = [&](const FIntPoint& T) { return (T.Y - Sq.Min.Y) * Sq.Width() + (T.X - Sq.Min.X); };
	const FIntPoint From = WorldToLocal(A), To = WorldToLocal(B);
	if (!Sq.Contains(From) || !Sq.Contains(To)) return false;
	TArray<int32> Prev; Prev.Init(-1, Sq.Area());
	TArray<FIntPoint> Q; Q.Add(From); Prev[Ix(From)] = Ix(From);
	static const FIntPoint D8[8] = { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1), FIntPoint(1, 1), FIntPoint(1, -1), FIntPoint(-1, 1), FIntPoint(-1, -1) };
	// (PR 8, v29: a step between two free tiles' middles is taken only if the straight way between them is free at 20 cm, the same test
	// the corners' pulling below makes of every step; the search took any two free middles as joined, found a way the pulling then
	// refused, and every ring place behind a stand's corner was "no way" (81 to 342 refusals round the doomsayer). The tile steps' answers
	// kept until the square's ground changes; the step into the goal is to the goal itself, the steps out of the start excused, as below)
	if (CrowdEdgeKey24 != CrowdFeetN24) { CrowdEdge24.Reset(); CrowdEdgeKey24 = CrowdFeetN24; }
	auto StepFree = [&](const FIntPoint& T, int32 Di, const FIntPoint& Nb) -> bool
	{
		if (T == From) return true;
		if (Nb == To) return CrowdSegFree24(TileWorld(T), B, 20.f);
		const int32 K = Ix(T) * 8 + Di;
		if (const uint8* C = CrowdEdge24.Find(K)) return *C != 0;
		const bool bFree = CrowdSegFree24(TileWorld(T), TileWorld(Nb), 20.f);
		CrowdEdge24.Add(K, bFree ? 1 : 0);
		return bFree;
	};
	bool bFound = From == To;
	for (int32 H = 0; H < Q.Num() && !bFound; ++H)
	{
		const FIntPoint T = Q[H];
		for (int32 Di = 0; Di < 8; ++Di)
		{
			const FIntPoint& D = D8[Di];
			const FIntPoint Nb = T + D;
			if (!Sq.Contains(Nb) || Prev[Ix(Nb)] != -1) continue;
			if (Nb != To && !Ok(Nb)) continue;
			if (D.X != 0 && D.Y != 0 && (!Ok(T + FIntPoint(D.X, 0)) || !Ok(T + FIntPoint(0, D.Y)))) continue;          // (no corner cut)
			if (!StepFree(T, Di, Nb)) continue;
			Prev[Ix(Nb)] = Ix(T);
			if (Nb == To) { bFound = true; break; }
			Q.Add(Nb);
		}
	}
	if (!bFound) return false;
	TArray<FVector> Pts;
	Pts.Add(B);
	for (int32 C = Prev[Ix(To)]; C != Ix(From); C = Prev[C])
	{
		const FIntPoint T(Sq.Min.X + C % Sq.Width(), Sq.Min.Y + C / Sq.Width());
		Pts.Add(TileWorld(T));
	}
	Pts.Add(A);
	Algo::Reverse(Pts);
	// (its corners pulled straight: from each point the farthest it reaches by a free straight way)
	Out.Add(Pts[0]);
	int32 I = 0;
	while (I < Pts.Num() - 1)
	{
		int32 J = Pts.Num() - 1;
		while (J > I + 1 && !CrowdSegFree24(Pts[I], Pts[J], 28.f)) --J;
		if (J == I + 1 && !CrowdSegFree24(Pts[I], Pts[J], 20.f) && I > 0) return false;          // (a step it cannot take: the start's own tile excused)
		Out.Add(Pts[J]); I = J;
	}
	return Out.Num() >= 2;
}

float ARDSection::CrowdGroundZ24(const FVector2D& P) const
{
	return GetActorLocation().Z + TownLiftAt(P) + PorchLift31(P);
}

bool ARDSection::CrowdSightBlocked24(const FVector& Cam, const FVector& P) const
{
	const float M = Generator ? Generator->TileSize : 300.f;
	const float Z0 = GetActorLocation().Z;
	const FVector2D A(Cam.X, Cam.Y), Bp(P.X, P.Y), D = Bp - A;
	for (const FTownBld& B : TownBlds)
	{
		const FVector Lo3 = TileWorld(B.Min) - FVector(M * 0.5f - 30.f, M * 0.5f - 30.f, 0.f), Hi3 = TileWorld(B.Max - FIntPoint(1, 1)) + FVector(M * 0.5f - 30.f, M * 0.5f - 30.f, 0.f);
		const FVector2D Lo(Lo3.X, Lo3.Y), Hi(Hi3.X, Hi3.Y);
		// (the camera or the member inside it: not this one's walls)
		if ((A.X > Lo.X && A.X < Hi.X && A.Y > Lo.Y && A.Y < Hi.Y) || (Bp.X > Lo.X && Bp.X < Hi.X && Bp.Y > Lo.Y && Bp.Y < Hi.Y)) continue;
		float T0 = 0.f, T1 = 1.f;
		bool bMiss = false;
		for (int32 Ax = 0; Ax < 2 && !bMiss; ++Ax)
		{
			const float Dd = Ax == 0 ? D.X : D.Y, Aa = Ax == 0 ? A.X : A.Y, L = Ax == 0 ? Lo.X : Lo.Y, H = Ax == 0 ? Hi.X : Hi.Y;
			if (FMath::Abs(Dd) < 1e-3f) { if (Aa < L || Aa > H) bMiss = true; continue; }
			float Ta = (L - Aa) / Dd, Tb = (H - Aa) / Dd;
			if (Ta > Tb) Swap(Ta, Tb);
			T0 = FMath::Max(T0, Ta); T1 = FMath::Min(T1, Tb);
			if (T0 > T1) bMiss = true;
		}
		if (bMiss) continue;
		const float Top = Z0 + FMath::Max(B.Storeys, 1) * 320.f + 150.f;
		const float Zin = FMath::Lerp(Cam.Z, P.Z, T0);
		if (Zin < Top) return true;
	}
	return false;
}

void ARDSection::CrowdPoints24(TArray<FVector>& Stalls, TArray<float>& StallYaw, TArray<FVector>& Wells, TArray<FVector>& Mouths, TArray<FVector>& Free) const
{
	Stalls.Reset(); StallYaw.Reset(); Wells.Reset(); Mouths.Reset(); Free.Reset();
	CrowdCache24();
	auto Ground = [&](FVector P) { P.Z = CrowdGroundZ24(FVector2D(P)); return P; };
	int32 StallsAll = 0, WellsAll = 0;
	for (const FTownSpot& Sp : TownSpots)
	{
		if (!TownSquare.Contains(WorldToLocal(Sp.At))) continue;
		if (Sp.Kind == TS_Stall && Sp.Bld >= 0)
		{
			++StallsAll;
			const FVector F = FRotator(0.f, Sp.Yaw, 0.f).Vector(), Side = FRotator(0.f, Sp.Yaw + 90.f, 0.f).Vector();
			for (const float S_ : { 0.f, 80.f, -80.f })
			{
				const FVector P = Sp.At + F * 215.f + Side * S_;
				if (CrowdFree24(P, 32.f)) { Stalls.Add(Ground(P)); StallYaw.Add(Sp.Yaw + 180.f); break; }
			}
		}
		else if (Sp.Kind == TS_Well || Sp.Kind == TS_Fountain)
		{
			++WellsAll;
			const float Rr = Sp.Kind == TS_Fountain ? 520.f : 240.f;
			for (int32 K = 0; K < 6; ++K)
			{
				const FVector P = Sp.At + FRotator(0.f, K * 60.f + 15.f, 0.f).Vector() * Rr;
				if (CrowdFree24(P, 32.f)) Wells.Add(Ground(P));
			}
		}
	}
	// (the roads' mouths: the square's edge tiles with a road's walkable tile beyond them, 4.5 m apart)
	for (int32 X = TownSquare.Min.X; X < TownSquare.Max.X; ++X)
		for (int32 Y = TownSquare.Min.Y; Y < TownSquare.Max.Y; ++Y)
		{
			const FIntPoint T(X, Y);
			if (X != TownSquare.Min.X && Y != TownSquare.Min.Y && X != TownSquare.Max.X - 1 && Y != TownSquare.Max.Y - 1) continue;
			bool bRoad = false;
			for (const FIntPoint& D : RDC24Dir4)
			{
				const FIntPoint O = T + D;
				if (TownSquare.Contains(O) || !In(O)) continue;
				if (IsWalkable(O) && TownRoadMask.IsValidIndex(Idx(O)) && TownRoadMask[Idx(O)] != 0) bRoad = true;
			}
			if (!bRoad) continue;
			const FVector P = TileWorld(T);
			if (!CrowdFree24(P, 35.f)) continue;
			bool bClose = false;
			for (const FVector& Q : Mouths) if (FVector::Dist2D(Q, P) < 450.f) bClose = true;
			if (!bClose) Mouths.Add(Ground(P));
		}
	for (int32 X = TownSquare.Min.X; X < TownSquare.Max.X; ++X)
		for (int32 Y = TownSquare.Min.Y; Y < TownSquare.Max.Y; ++Y)
			if (CrowdGrid24.IsValidIndex((Y - TownSquare.Min.Y) * TownSquare.Width() + (X - TownSquare.Min.X)) && CrowdGrid24[(Y - TownSquare.Min.Y) * TownSquare.Width() + (X - TownSquare.Min.X)])
				Free.Add(Ground(TileWorld(FIntPoint(X, Y))));
	UE_LOG(LogRDList24f, Log, TEXT("RDCROWD24 waypoints: %d of %d stands' fronts, %d points round %d wells, %d road mouths, %d free tiles"), Stalls.Num(), StallsAll, Wells.Num(), WellsAll, Mouths.Num(), Free.Num());
}
