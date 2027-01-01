// The user's list of 2026-12-26 (docs/improvements33.txt; the plan docs/improvements33_plan.md), PR 3: the two new lands' places on the maps
// and the console.
//   "the raiders fort and the scavengers camp need a way to teleport to them on the console. they also need to be marked on the map and
//   rd.GoToPoi should be able to go to them. add the same for the petrol stations, dinosaur nests and other places in the two new biomes."
//   - They are scenery (FRDWildWorld::SceneryIn: one a 380 m cell), which no map drew and no command knew. A kind with a mark
//     (FRDWildSceneryKind::MapMark33, SourceArt/list33/places33.json by 986 places) is a place now: found within WildDiscoverM of her as the
//     others are, kept in WildFound (so in her save), drawn with its own symbol and named.
//   - rd.Pois lists those near her; rd.GoToPoi <name> goes to the nearest one of a kind on the whole continent, searched outward from her cell
//     by cell (only cells whose region the kind lives in are worked out), so "raiders", "petrol station" or "nest" work from anywhere.
//   - She is put down outside its ring, on its front's side (a fort's gate), facing it.
//   rd.Places33 0: as before (no map, no command).
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "HAL/IConsoleManager.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList33b, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDPlaces33(TEXT("rd.Places33"), 1, TEXT("The dinosaur steppes' and the wasteland's places (raiders' forts, scavengers' camps, petrol stations, nests...) found, drawn on the wilds' maps and reached by rd.Pois / rd.GoToPoi (1), or none of it (0)"));
}

bool ARDDungeonGenerator::Places33() { return CVarRDPlaces33.GetValueOnAnyThread() != 0; }

const FRDWildSceneryKind* ARDDungeonGenerator::MarkedKind33(const FRDWildPlace& P) const
{
	if (!Places33() || P.Scenery < 0 || !WildSceneryKinds.IsValidIndex(P.Scenery)) return nullptr;
	const FRDWildSceneryKind& K = WildSceneryKinds[P.Scenery];
	return K.MapMark33.IsEmpty() ? nullptr : &K;
}

FName ARDDungeonGenerator::SymbolOf33(const FRDWildPlace& P) const
{
	const FRDWildSceneryKind* K = MarkedKind33(P);
	return FName(*(TEXT("wmap_") + (K ? K->MapMark33 : P.Kind)));
}

void ARDDungeonGenerator::FindPlaces33(const FVector2D& AtM, TArray<FRDWildPlace>& Out)
{
	if (!Places33() || !Wild) return;
	// (searched again only when her cell changes: the cells within the discovery's reach of hers)
	const FIntPoint C = Wild->SceneryCellOf(AtM.X, AtM.Y);
	if (C != Places33Cell)
	{
		Places33Cell = C; Places33Near.Reset();
		const int32 R = FMath::CeilToInt(WildDiscoverM / FRDWildWorld::SceneryCellM);
		TArray<FRDWildPlace> Ps;
		for (int32 I = -R; I <= R; ++I) for (int32 J = -R; J <= R; ++J) Wild->SceneryIn(C + FIntPoint(I, J), Ps);
		for (const FRDWildPlace& P : Ps) if (MarkedKind33(P)) Places33Near.Add(P);
	}
	Out.Append(Places33Near);
}

int32 ARDDungeonGenerator::SearchPlace33(const FString& Words, const FVector2D& HerM, double MaxM, TArray<FRDWildPlace>& Out, int32 Want, bool bWhole) const
{
	// the marked kinds the words name (all, empty): the kind's whole title, its mark, or a part of its title
	if (!Places33() || !Wild || !IsWildReady()) return 0;
	const double T0 = FPlatformTime::Seconds();
	TArray<int32> Ks;
	for (int32 Pass = 0; Pass < (bWhole ? 2 : 3) && Ks.Num() == 0; ++Pass)
		for (int32 I = 0; I < WildSceneryKinds.Num(); ++I)
		{
			const FRDWildSceneryKind& K = WildSceneryKinds[I];
			if (K.MapMark33.IsEmpty()) continue;
			// (an apostrophe is easily left out: "raiders fort")
			const FString T = K.Title.Replace(TEXT("'"), TEXT("")), W = Words.Replace(TEXT("'"), TEXT(""));
			const bool bIt = Words.IsEmpty() || (Pass == 0 ? T.Equals(W, ESearchCase::IgnoreCase) : Pass == 1 ? K.MapMark33.Equals(W, ESearchCase::IgnoreCase) : T.Contains(W, ESearchCase::IgnoreCase));
			if (bIt) Ks.Add(I);
		}
	if (Ks.Num() == 0) return 0;
	TSet<int32> Kinds(Ks);
	TSet<int32> Lands;
	for (int32 B = 0; B < Wild->Biomes.Num(); ++B)
		for (const int32 I : Ks) if (WildSceneryKinds[I].Biomes.Contains(Wild->BiomeName(B))) { Lands.Add(B); break; }
	const double Cm = FRDWildWorld::SceneryCellM;
	const FIntPoint C = Wild->SceneryCellOf(HerM.X, HerM.Y);
	// (no farther than the world's far side: with fewer places in the world than were asked for, the rings went on for ever; the list of 2026-12-31)
	const double Far = FMath::Max(FMath::Max(FMath::Abs(HerM.X - Wild->Xs), FMath::Abs(Wild->Xn - HerM.X)), FMath::Max(FMath::Abs(HerM.Y - Wild->Yw), FMath::Abs(Wild->Ye - HerM.Y)));
	const int32 Rm = FMath::CeilToInt(FMath::Min(MaxM, Far) / Cm) + 1;
	int32 Cells = 0, Seen = 0; TArray<TPair<double, FRDWildPlace>> Got; TArray<FRDWildPlace> Ps;
	auto Cell = [&](int32 I, int32 J)
	{
		const FIntPoint Q = C + FIntPoint(I, J);
		const double X = Wild->Xs + (Q.X + 0.5) * Cm, Y = Wild->Yw + (Q.Y + 0.5) * Cm;
		if (X < Wild->Xs || X > Wild->Xn || Y < Wild->Yw || Y > Wild->Ye) return;
		++Seen;
		if (!Lands.Contains(Wild->BiomeAt(X, Y))) return;          // (SceneryInCell takes its kind by the region at the cell's middle)
		++Cells; Ps.Reset(); Wild->SceneryIn(Q, Ps);
		for (const FRDWildPlace& P : Ps)
			if (Kinds.Contains(P.Scenery)) { const double D = FVector2D::Distance(P.At, HerM); if (D <= MaxM) Got.Add({ D, P }); }
	};
	for (int32 R = 0; R <= Rm; ++R)
	{
		if (R == 0) Cell(0, 0);
		else for (int32 K = -R; K < R; ++K) { Cell(K, -R); Cell(R, K); Cell(-K, R); Cell(-R, -K); }
		// (enough, and no cell farther out can hold a nearer one)
		if (Want > 0 && Got.Num() >= Want)
		{
			Got.StableSort([](const TPair<double, FRDWildPlace>& A, const TPair<double, FRDWildPlace>& B) { return A.Key < B.Key; });
			if (Got[Want - 1].Key <= R * Cm) break;
		}
	}
	Got.StableSort([](const TPair<double, FRDWildPlace>& A, const TPair<double, FRDWildPlace>& B) { return A.Key < B.Key; });
	const int32 N = Want > 0 ? FMath::Min(Want, Got.Num()) : Got.Num();
	for (int32 I = 0; I < N; ++I) Out.Add(Got[I].Value);
	UE_LOG(LogRDList33b, Log, TEXT("RDPLACES33 search \"%s\": %d kinds, %d cells looked at, %d worked out, %d found, %.0f ms"), *Words, Ks.Num(), Seen, Cells, Got.Num(), (FPlatformTime::Seconds() - T0) * 1000.0);
	return N;
}

int32 ARDDungeonGenerator::GoToPlace33(const FString& Words, bool bWhole)
{
	const APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0);
	TArray<FRDWildPlace> Got;
	if (!Her || Words.IsEmpty() || SearchPlace33(Words, FVector2D(Her->GetActorLocation()) / 100.0, 1e9, Got, 1, bWhole) == 0) return -1;
	const bool bOk = TeleportToPlace29(Got[0]);
	UE_LOG(LogRDList33b, Log, TEXT("RDPLACES33 to %s at %.0f, %.0f: %s"), *Got[0].Name, Got[0].At.X, Got[0].At.Y, bOk ? *LastMapTp29 : TEXT("refused"));
	return bOk ? 1 : 0;
}

float ARDDungeonGenerator::PlaceReach33(const FRDWildPlace& P) const
{
	const FRDWildSceneryKind* K = MarkedKind33(P);
	return K ? FMath::Max(K->Reach33, 6.f) : 0.f;
}

void ARDDungeonGenerator::FacePlace33(const FRDWildPlace& P) const
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	APawn* Her = PC ? PC->GetPawn() : nullptr;
	if (!Her) return;
	const FVector To(P.At.X * 100.0, P.At.Y * 100.0, Her->GetActorLocation().Z);
	const FRotator R(0.f, (To - Her->GetActorLocation()).Rotation().Yaw, 0.f);
	Her->SetActorRotation(R); PC->SetControlRotation(FRotator(-8.f, R.Yaw, 0.f));
}

TArray<FString> ARDDungeonGenerator::GetPlaceKinds33() const
{
	TArray<FString> Out;
	for (const FRDWildSceneryKind& K : WildSceneryKinds) if (!K.MapMark33.IsEmpty()) Out.Add(FString::Printf(TEXT("%s|%s|%s|%.1f"), *K.Name.ToString(), *K.Title, *K.MapMark33, K.Reach33));
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetPlacesNear33(const FString& Words, float Km, int32 Want) const
{
	TArray<FString> Out;
	const APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Her || !Wild) return Out;
	TArray<FRDWildPlace> Ps;
	SearchPlace33(Words, FVector2D(Her->GetActorLocation()) / 100.0, Km * 1000.0, Ps, Want);
	for (const FRDWildPlace& P : Ps) Out.Add(FString::Printf(TEXT("%d|%s|%s|%.1f|%.1f|%.1f|%.0f|%d"), P.Id, *WildSceneryKinds[P.Scenery].Name.ToString(), *P.Name, P.At.X, P.At.Y, P.H, P.Yaw, WildFound.Contains(P.Id) ? 1 : 0));
	return Out;
}
