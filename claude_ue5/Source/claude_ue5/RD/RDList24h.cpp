// The user's list of 2026-12-05 (docs/improvements24.txt, "2. Things happening"; the plan docs/improvements24_plan.md), PR 8: things happening
// in every city's square (rd.Events24, 1 by default; each part its own switch: rd.Perform24, rd.Crier24, rd.Director24, rd.Spectacle24,
// rd.Procession24, rd.Doom24). One ARDSquare24 a town's section (RDSquare24.h), made once the town is built and its people stand:
//   - performers by day (9:00 to 18:00) at places on the square's open ground drawn from hashes (off the roads, the stands, the doors, the
//     well, the posts and PR 9's places of work, with room for a ring round them): a juggler (three balls thrown in a cascade between his
//     hands), a lute player, a fire-breather (a burst of a pack's fire at his mouth when his Breathe clip throws his head forward), a puppet
//     show (a booth, two puppets bobbing on it); Kethrys Spire a conjurer (the balls lit) for the juggler; Heaven a street musician (a
//     guitar), a busker (the juggler) and a street preacher. Each draws a ring of the crowd's members (ARDCrowd24::Gather24), clapping, who
//     drift away after rd's RingSecs24 and are replaced;
//   - the town crier on the hour (9:00 to 18:00): out of a door to the well, his bell rung (the sound set "Town.Bell" when there is one), her
//     deeds called from the game's counters (quests done, the castle's tiers' bosses slain, its tiers opened, the last named roamer slain, the
//     final boss), else the town's news; over his head, and in her messages within 25 m. Heaven a newspaper seller calling headlines;
//   - the square's director: once a second while she is inside the town's walls, an event every EventGap24 seconds, drawn from a hash of the
//     session's seed and a count: a pickpocket chased by a guard, a brawl before the tavern broken up by a guard, a runaway pig or a loose hen
//     chased by its owner, a dropped crate of apples rolling and picked up, a drunk singing at dusk, a guard dragging someone to the stocks;
//   - the pillory, the stocks and the gallows at the square's edge (not in Heaven), someone in the pillory by day, passers-by throwing
//     produce at them;
//   - a procession of robed walkers from the chapel (the cathedral in Vel Morrath) across the square at 10:00 on its days and back; the
//     doomsayer (the preacher, Brother Kelm) drawing a ring of listeners and a heckler now and then.
// Every draw from hashes of the town's seed and the session's (never the plan's streams); nothing laid in the saved build; the containers are
// not touched. Each event logs RDSQUARE24; GetSquareLines24 lists the state for the tests (884 events24, events24h).
#include "RD/RDSquare24.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDTown.h"
#include "RD/RDCrowd24.h"
#include "RD/RDGameInstance.h"
#include "RD/RDCombat.h"
#include "RD/RDList25d.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/AnimationAsset.h"
#include "Animation/AnimSequenceBase.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "HAL/IConsoleManager.h"
#include "RD/RDList25a.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList24h, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDEvents24(TEXT("rd.Events24"), 1, TEXT("Things happening in every city's square (1), or none (0)"));
	TAutoConsoleVariable<int32> CVarRDPerform24(TEXT("rd.Perform24"), 1, TEXT("The square's performers and their rings of onlookers (1), or none (0)"));
	TAutoConsoleVariable<int32> CVarRDCrier24(TEXT("rd.Crier24"), 1, TEXT("The town crier on the hour (1), or none (0)"));
	TAutoConsoleVariable<int32> CVarRDDirector24(TEXT("rd.Director24"), 1, TEXT("The square's director's small events (1), or none (0)"));
	TAutoConsoleVariable<int32> CVarRDSpectacle24(TEXT("rd.Spectacle24"), 1, TEXT("The pillory, stocks and gallows, someone in them, produce thrown (1), or none (0)"));
	TAutoConsoleVariable<int32> CVarRDProcession24(TEXT("rd.Procession24"), 1, TEXT("The procession from the chapel on its days (1), or none (0)"));
	TAutoConsoleVariable<int32> CVarRDDoom24(TEXT("rd.Doom24"), 1, TEXT("The doomsayer's ring of listeners and hecklers (1), or none (0)"));
	const FName RDE24Tag(TEXT("RDEvent24"));
	const FIntPoint RDE24Dir4[4] = { FIntPoint(-1, 0), FIntPoint(1, 0), FIntPoint(0, -1), FIntPoint(0, 1) };
	constexpr float RDE24Dormant = 15000.f, RDE24Fade = 1.f, RDE24Reach = 2500.f;
	constexpr int32 RDE24DoomTag = 900, RDE24ActTag = 1000;

	float RDE24Yaw(const FVector& D) { return FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)); }
	FVector RDE24Dir(float Yaw) { return FRotator(0.f, Yaw, 0.f).Vector(); }
	bool RDE24On(const TAutoConsoleVariable<int32>& C) { return CVarRDEvents24.GetValueOnGameThread() != 0 && C.GetValueOnGameThread() != 0; }

	/** a line broken into rows of about Width characters at spaces (the text over a head) */
	FString RDE24Wrap(const FString& S, int32 Width)
	{
		TArray<FString> Words; S.ParseIntoArray(Words, TEXT(" "));
		FString Out, Row;
		for (const FString& W : Words)
		{
			if (!Row.IsEmpty() && Row.Len() + 1 + W.Len() > Width) { Out += Row + TEXT("\n"); Row.Reset(); }
			Row += Row.IsEmpty() ? W : TEXT(" ") + W;
		}
		return Out + Row;
	}

	FString RDE24Ordinal(int32 N)
	{
		static const TCHAR* W[] = { TEXT("zeroth"), TEXT("first"), TEXT("second"), TEXT("third"), TEXT("fourth"), TEXT("fifth"), TEXT("sixth"), TEXT("seventh"), TEXT("eighth"), TEXT("ninth"), TEXT("tenth") };
		if (N >= 0 && N <= 10) return W[N];
		return FString::Printf(TEXT("%dth"), N);
	}
}

bool RDEvents24On() { return CVarRDEvents24.GetValueOnGameThread() != 0; }

// ================================================================================================ the section's side: footprints
void ARDSection::AddEvent24Foot(const FVector& At, const FVector2D& Half, float Yaw, FName Name, bool bBlock)
{
	FFoot F; F.C = FVector2D(At.X, At.Y); F.H = Half; F.Yaw = Yaw; F.Name = FName(*FString::Printf(TEXT("Event24.%s"), *Name.ToString()));
	TownFeet.Add(F);
	if (bBlock)
	{
		const FIntPoint T = WorldToLocal(At);
		if (In(T) && Blocked.IsValidIndex(Idx(T)) && !Blocked[Idx(T)]) { Blocked[Idx(T)] = 1; Event24Blocked.Add(Idx(T)); }
	}
	CrowdFeetN24 = 0;          // (the crowd's ground gathered again)
}

void ARDSection::ClearEvent24()
{
	for (const int32 I : Event24Blocked) if (Blocked.IsValidIndex(I)) Blocked[I] = 0;
	Event24Blocked.Reset();
	TownFeet.RemoveAll([](const FFoot& F) { return F.Name.ToString().StartsWith(TEXT("Event24.")); });
	CrowdFeetN24 = 0;
}

// ================================================================================================ the generator's side
void ARDDungeonGenerator::TickSquare24(float Dt)
{
	RD_SYS25(SquareGen);          // (the list of 2026-12-07, PR 1: RDList25a.cpp)
	ARDSection* S = GetSection(FIntPoint::ZeroValue);
	const bool bWant = RDEvents24On() && bTown && S && !S->IsBuilding() && S->TownSquare.Area() > 0 && GetWorld();
	if (Square24 && (!bWant || Square24->Section.Get() != S))
	{
		UE_LOG(LogRDList24h, Log, TEXT("RDSQUARE24 taken away (%s)"), !bWant ? TEXT("off, building, or no town") : TEXT("another town"));
		Square24->Clear(); Square24->Destroy(); Square24 = nullptr;
	}
	// (made once the town's people stand: the preacher and the defs are read then)
	if (!bWant || Square24 || TownPeople.Num() == 0) return;
	FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ARDSquare24* Q = GetWorld()->SpawnActor<ARDSquare24>(ARDSquare24::StaticClass(), FTransform::Identity, Sp);
	if (!Q) return;
	Square24 = Q;
	Q->Init(this, S, HashCombine((uint32)S->Seed * 2654435761u, GetTypeHash(TownName)) ^ 0xE7E24u);
}

void ARDDungeonGenerator::RebuildSquare24()
{
	if (Square24) { Square24->Clear(); Square24->Destroy(); Square24 = nullptr; }
}

TArray<FString> ARDDungeonGenerator::EventLinesOf24(const FString& Kind) const
{
	const FString Here = bTownHome ? FString(TEXT("Brokenspire")) : TownName;
	TArray<FString> Own, All;
	for (const FString& L : EventLines24)
	{
		TArray<FString> P; L.ParseIntoArray(P, TEXT("|"), false);
		if (P.Num() < 3 || P[0] != Kind) continue;
		const FString Text = FString::Join(TArray<FString>(P.GetData() + 2, P.Num() - 2), TEXT("|"));
		if (P[1].IsEmpty()) All.Add(Text);
		else if (P[1] == Here) Own.Add(Text);
	}
	return Own.Num() > 0 ? Own : All;
}

FString ARDDungeonGenerator::LastRoamer24() const
{
	const URDGameInstance* GI = URDGameInstance::Of(this);
	if (!GI || GI->RoamersSlain15.Num() == 0) return FString();
	const int32 Id = GI->RoamersSlain15.Last();
	FRoamer15 R;
	if (RoamerOf15(FIntPoint((Id >> 10) & 0x3FF, Id & 0x3FF), R) && !R.Name.IsEmpty()) return R.Name;
	return FString();
}

TArray<FString> ARDDungeonGenerator::GetSquareLines24() const
{
	if (const ARDSquare24* Q = Square24.Get()) return Q->Lines();
	return { FString::Printf(TEXT("state|none|%d|%.2f"), RDEvents24On() ? 1 : 0, CrowdHour24()) };
}

bool ARDDungeonGenerator::ForceSquareEvent24(FName Kind) { return Square24 && Square24->StartEvent(Kind, true); }
bool ARDDungeonGenerator::ForceCrier24() { return Square24 && Square24->StartCrier(true); }
bool ARDDungeonGenerator::ForceProcession24() { return Square24 && Square24->StartProcession(true); }
TArray<FString> ARDDungeonGenerator::GetCrierDeeds24() const { return Square24 ? Square24->Deeds() : TArray<FString>(); }

// ================================================================================================ the square
ARDSquare24::ARDSquare24()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PrePhysics;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Tags.Add(RDE24Tag);
}

float ARDSquare24::Now() const { return GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f; }
uint32 ARDSquare24::H(uint32 A, uint32 B) const { return HashCombine(HashCombine(Seed, A * 2654435761u + 0x5A24u), B * 40503u ^ 0x9E3779B9u); }
float ARDSquare24::U01(uint32 A, uint32 B) const { return (float)(H(A, B) % 100000u) / 100000.f; }
FVector ARDSquare24::Ground(const FVector& P) const { const ARDSection* S = Section.Get(); return FVector(P.X, P.Y, S ? S->CrowdGroundZ24(FVector2D(P)) : P.Z); }

void ARDSquare24::Init(ARDDungeonGenerator* InGen, ARDSection* InSection, uint32 InSeed)
{
	Gen = InGen; Section = InSection; Seed = InSeed;
	ARDDungeonGenerator* G = InGen; ARDSection* S = InSection;
	CityName = G->bTownHome ? FString(TEXT("Brokenspire")) : G->TownName;
	City = G->TownPlan == 5 ? 1 : G->TownPlan == 4 ? 2 : CityName == TEXT("Vel Morrath") ? 3 : CityName == TEXT("Ashenreach") ? 4 : CityName == TEXT("Graymourne") ? 5 : 0;
	Mid = Ground((S->LocalToWorld(S->TownSquare.Min) + S->LocalToWorld(S->TownSquare.Max - FIntPoint(1, 1))) * 0.5f);
	WellAt = Mid;
	for (const ARDSection::FTownSpot& Sp : S->TownSpots)
		if ((Sp.Kind == TS_Well || Sp.Kind == TS_Fountain) && S->TownSquare.Contains(S->WorldToLocal(Sp.At))) { WellAt = Ground(Sp.At); break; }
	// (the square's ways out: PR 9's, else a road's tile just past its edge)
	Exits = S->Work24Exits;
	if (Exits.Num() == 0)
		for (int32 X = S->TownSquare.Min.X; X < S->TownSquare.Max.X; ++X)
			for (int32 Y = S->TownSquare.Min.Y; Y < S->TownSquare.Max.Y; ++Y)
			{
				const FIntPoint T(X, Y);
				if (X != S->TownSquare.Min.X && Y != S->TownSquare.Min.Y && X != S->TownSquare.Max.X - 1 && Y != S->TownSquare.Max.Y - 1) continue;
				for (const FIntPoint& D : RDE24Dir4)
				{
					const FIntPoint O = T + D;
					if (S->TownSquare.Contains(O) || !S->IsWalkable(O)) continue;
					const FVector W = Ground(S->LocalToWorld(O));
					if (!Exits.ContainsByPredicate([&](const FVector& E) { return FVector::Dist2D(E, W) < 600.f; })) Exits.Add(W);
				}
			}
	for (FVector& E : Exits) E = Ground(E);
	const float Hr = G->CrowdHour24();
	CrierHour = FMath::FloorToInt(Hr);
	NextEvent = Now() + FMath::Lerp(15.f, 40.f, U01(0x51));
	LayPlaces();
	UE_LOG(LogRDList24h, Log, TEXT("RDSQUARE24 made for %s (city way %d): %d performers, %d spectacle pieces (pillory %d), %d ways out, the well at %.0f m from the middle; %s"),
		*CityName, City, Acts.Num(), Spectacle.Num(), bPillory ? 1 : 0, Exits.Num(), FVector::Dist2D(WellAt, Mid) / 100.f,
		Missing.Num() ? *FString::Join(Missing, TEXT("; ")) : TEXT("nothing missing"));
}

void ARDSquare24::Clear()
{
	if (ARDDungeonGenerator* G = Gen.Get()) if (G->Crowd24) { G->Crowd24->Release24(RDE24DoomTag); for (int32 I = 0; I < Acts.Num(); ++I) G->Crowd24->Release24(RDE24ActTag + I); }
	for (FRDSqFig24& F : Figs) GoneFig(F);
	for (UStaticMeshComponent* C : Spectacle) if (C) C->DestroyComponent();
	for (UStaticMeshComponent* C : Loose) if (C) C->DestroyComponent();
	for (FRDSqAct24& A : Acts) { for (UStaticMeshComponent* C : A.Things) if (C) C->DestroyComponent(); for (UPointLightComponent* L : A.Lights) if (L) L->DestroyComponent(); }
	for (UNiagaraComponent* N : Bursts) if (IsValid(N)) N->DestroyComponent();
	for (UTextRenderComponent* T : FloatTexts) if (T) T->DestroyComponent();
	Figs.Reset(); Acts.Reset(); Spectacle.Reset(); Loose.Reset(); Bursts.Reset(); FloatTexts.Reset();
	if (ARDSection* S = Section.Get()) S->ClearEvent24();
}

// ------------------------------------------------------------------------------------------------ pieces
const FRDPiece* ARDSquare24::PieceOf(FName Name) const
{
	const ARDDungeonGenerator* G = Gen.Get();
	if (!G) return nullptr;
	const FRDPiece* P = City == 1 ? G->Piece(FName(*FString::Printf(TEXT("Heaven.Event24.%s"), *Name.ToString()))) : nullptr;
	if (!P) P = G->Piece(FName(*FString::Printf(TEXT("Town.Event24.%s"), *Name.ToString())));
	return P && P->Mesh ? P : nullptr;
}

FVector2D ARDSquare24::PieceHalf(FName Name) const
{
	const FRDPiece* P = PieceOf(Name);
	return P ? FVector2D(FMath::Max(P->Size.X * 0.5f, 10.f), FMath::Max(P->Size.Y * 0.5f, 10.f)) : FVector2D(40.f, 40.f);
}

UStaticMeshComponent* ARDSquare24::AddThing(FName Name, const FVector& At, float Yaw, bool bFoot, bool bCollide)
{
	const FRDPiece* P = PieceOf(Name);
	if (!P) { Missing.AddUnique(FString::Printf(TEXT("no piece %s.Event24.%s (963 events)"), City == 1 ? TEXT("Heaven") : TEXT("Town"), *Name.ToString())); return nullptr; }
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetStaticMesh(P->Mesh);
	if (P->Material) C->SetMaterial(0, P->Material);
	C->SetMobility(EComponentMobility::Movable);
	C->SetupAttachment(RootComponent);
	C->SetCanEverAffectNavigation(false);
	const bool bCol = bCollide && P->bCollision;
	if (bCol) { C->SetCollisionProfileName(TEXT("BlockAll")); C->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore); }
	else C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->RegisterComponent();
	C->SetWorldTransform(P->Adjust * FTransform(FRotator(0.f, Yaw, 0.f), Ground(At) + FVector(0.f, 0.f, At.Z - Ground(At).Z > 0.f ? At.Z - Ground(At).Z : 0.f)));
	C->ComponentTags.Add(RDE24Tag);
	if (bFoot) if (ARDSection* S = Section.Get())
		S->AddEvent24Foot(At, FVector2D(FMath::Max(P->Size.X * 0.5f, 10.f), FMath::Max(P->Size.Y * 0.5f, 10.f)), Yaw, Name, bCol && FMath::Max(P->Size.X, P->Size.Y) >= 60.f);
	return C;
}

bool ARDSquare24::FreeSpot(const FVector& P, float R) const
{
	const ARDSection* S = Section.Get();
	return S && S->CrowdFree24(P, R);
}

FVector ARDSquare24::NearExit(const FVector& P, bool bFar) const
{
	if (Exits.Num() == 0) return Mid;
	FVector Best = Exits[0]; float Bd = bFar ? -1.f : MAX_flt;
	for (const FVector& E : Exits) { const float D = FVector::Dist2D(E, P); if (bFar ? D > Bd : D < Bd) { Bd = D; Best = E; } }
	return Best;
}

FVector ARDSquare24::RandomFree(uint32 Salt, const FVector& Near, float R0, float R1) const
{
	for (int32 K = 0; K < 32; ++K)
	{
		const float A = U01(Salt, K * 2) * 360.f, Rr = FMath::Lerp(R0, R1, U01(Salt, K * 2 + 1));
		const FVector P = Near + RDE24Dir(A) * Rr;
		if (FreeSpot(P, 40.f)) return Ground(P);
	}
	return Ground(Near);
}

int32 ARDSquare24::NearestBld(std::initializer_list<uint8> Kinds, const FVector& From, FVector& DoorOut, float& DoorYaw) const
{
	const ARDSection* S = Section.Get();
	if (!S) return -1;
	int32 Best = -1; float Bd = MAX_flt;
	for (int32 I = 0; I < S->TownBlds.Num(); ++I)
	{
		const ARDSection::FTownBld& B = S->TownBlds[I];
		bool bKind = false; for (const uint8 K : Kinds) if (B.Kind == K) bKind = true;
		if (!bKind || B.State != 0 || B.bBoarded || B.DoorSide < 0 || B.DoorSide > 3) continue;
		const FIntPoint O = B.DoorTile + RDE24Dir4[B.DoorSide];
		if (!S->IsWalkable(O)) continue;
		const float D = FVector::Dist2D(S->LocalToWorld(O), From);
		if (D < Bd) { Bd = D; Best = I; DoorOut = Ground(S->LocalToWorld(O)); DoorYaw = RDE24Yaw(FVector(RDE24Dir4[B.DoorSide].X, RDE24Dir4[B.DoorSide].Y, 0.f)); }
	}
	return Best;
}

// ------------------------------------------------------------------------------------------------ the places
void ARDSquare24::LayPlaces()
{
	ARDDungeonGenerator* G = Gen.Get(); ARDSection* S = Section.Get();
	if (!G || !S) return;
	const FIntRect Sq = S->TownSquare;
	// ---- the performers: the city's kinds, each at a place of the square's open ground with room for its ring, apart
	if (RDE24On(CVarRDPerform24))
	{
		TArray<FName> Kinds;
		if (City == 1) Kinds = { TEXT("musician"), TEXT("busker"), TEXT("preacher") };
		else Kinds = { City == 2 ? FName(TEXT("conjurer")) : FName(TEXT("juggler")), TEXT("lute"), TEXT("fire"), TEXT("puppets") };
		TArray<FIntPoint> Tiles;
		for (int32 X = Sq.Min.X; X < Sq.Max.X; ++X) for (int32 Y = Sq.Min.Y; Y < Sq.Max.Y; ++Y) Tiles.Add(FIntPoint(X, Y));
		for (int32 I = Tiles.Num() - 1; I > 0; --I) Tiles.Swap(I, (int32)(H(0x70, I) % (uint32)(I + 1)));
		for (int32 K = 0; K < Kinds.Num(); ++K)
		{
			const FName Kind = Kinds[K];
			const bool bBooth = Kind == TEXT("puppets");
			const float Room = bBooth ? FMath::Max(PieceHalf(TEXT("Booth")).X, PieceHalf(TEXT("Booth")).Y) + 30.f : 100.f;
			if (bBooth && !PieceOf(TEXT("Booth"))) { Missing.AddUnique(TEXT("no puppet booth: no puppet show")); continue; }
			bool bPlaced = false;
			for (const FIntPoint& T : Tiles)
			{
				const FVector P = Ground(S->LocalToWorld(T));
				if (!S->Work24Why(P, Room, true, false).IsEmpty()) continue;
				if (FVector::Dist2D(P, WellAt) < 450.f) continue;
				bool bNear = false;
				for (const FRDSqAct24& A : Acts) if (FVector::Dist2D(A.At, P) < 1000.f) bNear = true;
				if (bNear) continue;
				// (its front: the way of the eight with the most free ground for a ring, the square's middle the tie's breaker)
				int32 BestN = -1; float BestYaw = RDE24Yaw(Mid - P);
				for (int32 W = 0; W < 8; ++W)
				{
					const float Yw = W * 45.f;
					int32 N = 0;
					for (int32 J = -3; J <= 3; ++J) if (FreeSpot(P + RDE24Dir(Yw + J * 30.f) * 280.f, 30.f)) ++N;
					const float Toward = FMath::Cos(FMath::DegreesToRadians(FRotator::NormalizeAxis(Yw - RDE24Yaw(Mid - P))));
					if (N > BestN || (N == BestN && Toward > 0.7f)) { BestN = N; BestYaw = Yw; }
				}
				if (BestN < 5) continue;
				FRDSqAct24 A; A.Kind = Kind; A.At = P; A.Yaw = BestYaw; A.Ring = RDE24ActTag + Acts.Num();
				// (the booth collides: its tile blocked for the paths too (v25: a smith's apprentice's way ran through it))
				S->AddEvent24Foot(P, FVector2D(bBooth ? PieceHalf(TEXT("Booth")).X : 45.f, bBooth ? PieceHalf(TEXT("Booth")).Y : 45.f), BestYaw, Kind, bBooth);
				Acts.Add(A); bPlaced = true;
				break;
			}
			if (!bPlaced) Missing.AddUnique(FString::Printf(TEXT("no place for the %s"), *Kind.ToString()));
		}
		// (their figures and things)
		for (int32 I = 0; I < Acts.Num(); ++I)
		{
			const FName Kind = Acts[I].Kind;
			const FVector At = Acts[I].At; const float Yaw = Acts[I].Yaw;
			FName Clip = NAME_None, Prop = NAME_None;
			if (Kind == TEXT("juggler") || Kind == TEXT("busker") || Kind == TEXT("conjurer")) Clip = TEXT("Juggle");
			else if (Kind == TEXT("lute")) { Clip = TEXT("Lute"); Prop = TEXT("Lute24"); }
			else if (Kind == TEXT("musician")) { Clip = TEXT("Lute"); Prop = TEXT("Guitar24"); }
			else if (Kind == TEXT("fire")) { Clip = TEXT("Breathe"); Prop = TEXT("Torch24"); }
			else if (Kind == TEXT("preacher")) Clip = TEXT("Talk");
			if (!Clip.IsNone())
			{
				const int32 Df = PickDef({ TEXT("Walk"), Clip }, { (uint8)ERDTownRole::Townsfolk, (uint8)ERDTownRole::Idiot, (uint8)ERDTownRole::Refugee }, 0x80 + I);
				if (Df < 0) { Missing.AddUnique(FString::Printf(TEXT("no body with %s for the %s (963 clips24)"), *Clip.ToString(), *Kind.ToString())); continue; }
				const int32 Fi = MakeFig(Df, Kind, At, Yaw);
				Acts[I].Fig = Fi;
				Figs[Fi].StandClip = Clip; Figs[Fi].bFace = true; Figs[Fi].FaceYaw = Yaw;
				if (!Prop.IsNone()) SetFigProp(Figs[Fi], Prop);
				Acts[I].ClipStart = Now();
			}
			if (Kind == TEXT("juggler") || Kind == TEXT("busker") || Kind == TEXT("conjurer"))
				for (int32 B = 0; B < 3; ++B)
					if (UStaticMeshComponent* Ball = AddThing(TEXT("Ball"), At, 0.f, false, false))
					{
						Acts[I].Things.Add(Ball);
						if (Kind == TEXT("conjurer"))
						{
							UPointLightComponent* L = NewObject<UPointLightComponent>(this);
							L->SetupAttachment(Ball); L->RegisterComponent();
							L->SetIntensity(900.f); L->SetAttenuationRadius(350.f); L->SetCastShadows(false);
							L->SetLightColor(B == 0 ? FLinearColor(0.55f, 0.25f, 1.f) : B == 1 ? FLinearColor(0.25f, 0.6f, 1.f) : FLinearColor(0.9f, 0.4f, 1.f));
							Acts[I].Lights.Add(L);
						}
					}
			if (Kind == TEXT("fire"))
			{
				UPointLightComponent* L = NewObject<UPointLightComponent>(this);
				L->SetupAttachment(RootComponent); L->RegisterComponent();
				L->SetIntensity(0.f); L->SetAttenuationRadius(700.f); L->SetCastShadows(false); L->SetLightColor(FLinearColor(1.f, 0.55f, 0.2f));
				Acts[I].Lights.Add(L);
				Acts[I].NextBurst = Now() + G->EventBurstAt24;
			}
			if (Kind == TEXT("puppets"))
			{
				if (UStaticMeshComponent* Bo = AddThing(TEXT("Booth"), At, Yaw, false, true)) Acts[I].Things.Add(Bo);
				for (int32 Pp = 0; Pp < 2; ++Pp)
					if (UStaticMeshComponent* Pu = AddThing(TEXT("Puppet"), At, Yaw, false, false)) Acts[I].Things.Add(Pu);
			}
		}
	}
	// ---- the pillory, the stocks and the gallows at the square's edge (not in Heaven): the edge's tiles in a hashed order
	if (City != 1 && RDE24On(CVarRDSpectacle24))
	{
		TArray<FIntPoint> Edge;
		for (int32 X = Sq.Min.X; X < Sq.Max.X; ++X)
			for (int32 Y = Sq.Min.Y; Y < Sq.Max.Y; ++Y)
				if (X <= Sq.Min.X + 1 || Y <= Sq.Min.Y + 1 || X >= Sq.Max.X - 2 || Y >= Sq.Max.Y - 2) Edge.Add(FIntPoint(X, Y));
		for (int32 I = Edge.Num() - 1; I > 0; --I) Edge.Swap(I, (int32)(H(0x90, I) % (uint32)(I + 1)));
		TArray<FVector> Laid;
		for (const FName Nm : { FName(TEXT("Pillory")), FName(TEXT("Stocks")), FName(TEXT("Gallows")) })
		{
			const FRDPiece* P = PieceOf(Nm);
			if (!P) { Missing.AddUnique(FString::Printf(TEXT("no piece Town.Event24.%s (963 events)"), *Nm.ToString())); continue; }
			const float Room = FMath::Max(P->Size.X, P->Size.Y) * 0.5f + 40.f;
			bool bDone = false;
			for (const FIntPoint& T : Edge)
			{
				const FVector W = Ground(S->LocalToWorld(T));
				if (!S->Work24Why(W, Room, true, false).IsEmpty()) continue;
				bool bNear = false;
				for (const FVector& L : Laid) if (FVector::Dist2D(L, W) < 600.f) bNear = true;
				for (const FRDSqAct24& A : Acts) if (FVector::Dist2D(A.At, W) < 700.f) bNear = true;
				if (bNear) continue;
				const float Yaw = RDE24Yaw(Mid - W);
				// (the pillory's prisoner stands behind its board: room there too)
				if (Nm == TEXT("Pillory") && !FreeSpot(W - RDE24Dir(Yaw) * (G->StocksNeck24.X + 20.f), 20.f)) continue;
				if (UStaticMeshComponent* C = AddThing(Nm, W, Yaw, true, true))
				{
					Spectacle.Add(C); Laid.Add(W); bDone = true;
					if (Nm == TEXT("Pillory") || (Nm == TEXT("Stocks") && !bPillory)) { bPillory = true; PilloryAt = W; PilloryYaw = Yaw; PilloryKind = Nm; }
				}
				break;
			}
			if (!bDone) Missing.AddUnique(FString::Printf(TEXT("no edge place for the %s"), *Nm.ToString()));
		}
	}
}

// ------------------------------------------------------------------------------------------------ figures
int32 ARDSquare24::PickDef(std::initializer_list<FName> Clips, std::initializer_list<uint8> Roles, uint32 Salt, bool bStrictRoles) const
{
	const ARDDungeonGenerator* G = Gen.Get();
	if (!G) return -1;
	const FString Here = G->bTownHome ? FString() : G->TownName;
	int32 BestScore = -1; TArray<int32> Pool;
	for (int32 I = 0; I < G->Townsfolk.Num(); ++I)
	{
		const FRDTownsfolkDef& D = G->Townsfolk[I];
		if (!D.Mesh || !D.Idle || D.Scale < 0.95f || D.Town.Contains(TEXT("."))) continue;
		bool bClips = true;
		for (const FName& C : Clips)
			if (C == TEXT("Walk") ? !D.Walk : C == TEXT("Idle") ? !D.Idle : !D.WorkClips.Contains(C)) { bClips = false; break; }
		if (!bClips) continue;
		bool bRole = Roles.size() == 0;
		for (const uint8 R : Roles) if ((uint8)D.Role == R) bRole = true;
		if (bStrictRoles && !bRole) continue;
		const bool bTownOk = D.Town.IsEmpty() || D.Town == Here;
		const int32 Score = (bRole ? 4 : 0) + (bTownOk ? 2 : 0) + (!Here.IsEmpty() && D.Town == Here ? 1 : 0);
		if (Score > BestScore) { BestScore = Score; Pool.Reset(); }
		if (Score == BestScore) Pool.Add(I);
	}
	return Pool.Num() ? Pool[(int32)(H(0xA0, Salt) % (uint32)Pool.Num())] : -1;
}

int32 ARDSquare24::PickGuard(uint32 Salt) const
{
	int32 D = PickDef({ TEXT("Walk") }, { (uint8)ERDTownRole::Guard, (uint8)ERDTownRole::Militia, (uint8)ERDTownRole::Soldier, (uint8)ERDTownRole::Templar }, Salt, true);
	return D >= 0 ? D : PickDef({ TEXT("Walk") }, {}, Salt);
}

int32 ARDSquare24::PickDrunk(uint32 Salt) const
{
	const ARDDungeonGenerator* G = Gen.Get();
	if (!G) return -1;
	TArray<int32> Pool;
	for (int32 I = 0; I < G->Townsfolk.Num(); ++I)
	{
		const FRDTownsfolkDef& D = G->Townsfolk[I];
		if (!D.Mesh || !D.Walk || D.Town.Contains(TEXT("."))) continue;
		if (D.Role == ERDTownRole::Drunk || (D.Idle && D.Idle->GetPathName().Contains(TEXT("Drunk_Man")))) Pool.Add(I);
	}
	return Pool.Num() ? Pool[(int32)(H(0xA1, Salt) % (uint32)Pool.Num())] : -1;
}

int32 ARDSquare24::MakeFig(int32 Def, FName Tag, const FVector& At, float Yaw)
{
	ARDDungeonGenerator* G = Gen.Get();
	if (!G || !G->Townsfolk.IsValidIndex(Def)) return -1;
	const FRDTownsfolkDef& D = G->Townsfolk[Def];
	FRDSqFig24 F;
	F.Id = FigsMade++; F.Def = Def; F.Tag = Tag; F.Pos = Ground(At); F.Yaw = Yaw; F.FaceYaw = Yaw;
	F.MeshZ = D.MeshZ; F.MeshYaw = D.MeshYaw; F.Scale = D.Scale; F.ClipSpeed = FMath::Max(D.WalkClipSpeed, 10.f) * FMath::Max(D.Scale, 0.3f);
	F.Speed = F.ClipSpeed;
	// (the list of 2026-12-07, PR 2: a budgeted body (RDList25b.cpp), never skipped: its clip times place what it holds)
	USkeletalMeshComponent* B = RDNewNpcBody25(this);
	B->SetSkeletalMeshAsset(D.Mesh);
	B->SetupAttachment(RootComponent);
	B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	B->SetCanEverAffectNavigation(false);
	B->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	// (the square's figures are few: posed whether drawn or not, so a clip's time moves and the juggler's hands are where the balls are)
	B->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPose;
	B->SetRelativeScale3D(FVector(D.Scale));
	B->RegisterComponent();
	B->SetComponentTickEnabled(true);
	B->ComponentTags.Add(RDE24Tag);
	F.Body = B;
	for (USkeletalMesh* P : D.Parts)
	{
		if (!P) { F.Parts.Add(nullptr); continue; }
		USkeletalMeshComponent* C = RDNewNpcPart25(this);
		C->SetSkeletalMeshAsset(P);
		C->SetupAttachment(B);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCanEverAffectNavigation(false);
		C->RegisterComponent();
		C->SetLeaderPoseComponent(B);
		F.Parts.Add(C);
	}
	RDSetupNpc25(B, ERDNpc25::Fig);
	FigLook(F);
	const int32 I = Figs.Add(F);
	SetFigClip(Figs[I], TEXT("Idle"));
	PlaceFig(Figs[I]);
	return I;
}

int32 ARDSquare24::MakeAnimalFig(int32 Animal, FName Tag, const FVector& At, float Yaw)
{
	ARDDungeonGenerator* G = Gen.Get();
	if (!G || !G->TownAnimals.IsValidIndex(Animal) || !G->TownAnimals[Animal].Mesh) return -1;
	const FRDTownAnimalDef& D = G->TownAnimals[Animal];
	FRDSqFig24 F;
	F.Id = FigsMade++; F.Animal = Animal; F.Tag = Tag; F.Pos = Ground(At); F.Yaw = Yaw; F.FaceYaw = Yaw;
	F.MeshZ = 0.f; F.MeshYaw = D.MeshYaw; F.Scale = D.Scale; F.ClipSpeed = FMath::Max(D.WalkSpeed, 10.f); F.Speed = F.ClipSpeed;
	USkeletalMeshComponent* B = NewObject<USkeletalMeshComponent>(this);
	B->SetSkeletalMeshAsset(D.Mesh);
	B->SetupAttachment(RootComponent);
	B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	B->SetCanEverAffectNavigation(false);
	B->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	B->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPose;
	B->SetRelativeScale3D(FVector(D.Scale));
	B->RegisterComponent();
	B->SetComponentTickEnabled(true);
	B->ComponentTags.Add(RDE24Tag);
	F.Body = B;
	const int32 I = Figs.Add(F);
	SetFigClip(Figs[I], TEXT("Idle"));
	PlaceFig(Figs[I]);
	return I;
}

void ARDSquare24::FigLook(FRDSqFig24& F)
{
	const ARDDungeonGenerator* G = Gen.Get();
	if (!G || !F.Body || !G->Townsfolk.IsValidIndex(F.Def)) return;
	F.Body->EmptyOverrideMaterials();
	for (USkeletalMeshComponent* P : F.Parts) if (P) P->EmptyOverrideMaterials();
	for (const FRDMatSwap21& Sw : G->Townsfolk[F.Def].MaterialSwaps)
	{
		USkeletalMeshComponent* C = Sw.Part < 0 ? F.Body.Get() : F.Parts.IsValidIndex(Sw.Part) ? F.Parts[Sw.Part].Get() : nullptr;
		if (C && Sw.Material && Sw.Slot >= 0 && Sw.Slot < C->GetNumMaterials()) C->SetMaterial(Sw.Slot, Sw.Material);
	}
	F.bFadeMats = false;
}

UAnimationAsset* ARDSquare24::ClipOf(const FRDSqFig24& F, FName Clip) const
{
	const ARDDungeonGenerator* G = Gen.Get();
	if (!G) return nullptr;
	if (F.Animal >= 0)
	{
		if (!G->TownAnimals.IsValidIndex(F.Animal)) return nullptr;
		const FRDTownAnimalDef& D = G->TownAnimals[F.Animal];
		return Clip == TEXT("Walk") || Clip == TEXT("Run") ? D.Walk.Get() : Clip == TEXT("Graze") ? D.Graze.Get() : D.Idle.Get();
	}
	if (!G->Townsfolk.IsValidIndex(F.Def)) return nullptr;
	const FRDTownsfolkDef& D = G->Townsfolk[F.Def];
	if (Clip == TEXT("Idle")) return D.Idle;
	if (Clip == TEXT("Walk")) return D.Walk;
	const FString S = Clip.ToString();
	if (S.StartsWith(TEXT("Strike")))
	{
		const int32 K = FCString::Atoi(*S.RightChop(6));
		return G->TownGuardStrikes.Num() > 0 ? G->TownGuardStrikes[K % G->TownGuardStrikes.Num()].Get() : nullptr;
	}
	if (const TObjectPtr<UAnimationAsset>* A = D.WorkClips.Find(Clip)) return A->Get();
	return nullptr;
}

void ARDSquare24::SetFigClip(FRDSqFig24& F, FName Clip, float Rate)
{
	UAnimationAsset* A = ClipOf(F, Clip);
	FName Got = Clip;
	if (!A) { Got = Clip == TEXT("Run") ? FName(TEXT("Walk")) : FName(TEXT("Idle")); A = ClipOf(F, Got); }
	if (!A || !F.Body) return;
	if (F.Clip == Got && FMath::IsNearlyEqual(Rate, F.Rate, 0.02f)) return;
	if (F.Clip != Got) F.Body->PlayAnimation(A, true);
	F.Body->SetPlayRate(Rate);
	F.Clip = Got; F.Rate = Rate;
}

void ARDSquare24::PlaceFig(FRDSqFig24& F)
{
	if (F.Body) F.Body->SetWorldLocationAndRotation(F.Pos + FVector(0.f, 0.f, F.MeshZ), FRotator(0.f, F.Yaw + F.MeshYaw, 0.f));
}

void ARDSquare24::SetFigProp(FRDSqFig24& F, FName Prop)
{
	if (F.Prop) { F.Prop->DestroyComponent(); F.Prop = nullptr; }
	const ARDDungeonGenerator* G = Gen.Get();
	if (Prop.IsNone() || !G || !F.Body) return;
	const FRDTownProp* P = G->TownProps.Find(Prop);
	if (!P || !P->Mesh) { Missing.AddUnique(FString::Printf(TEXT("no prop %s (963 clips24)"), *Prop.ToString())); return; }
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetStaticMesh(P->Mesh);
	C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	C->SetCastShadow(false);
	C->SetupAttachment(F.Body, P->Bone);
	C->SetRelativeTransform(P->Grip);
	C->RegisterComponent();
	C->ComponentTags.Add(RDE24Tag);
	F.Prop = C;
}

void ARDSquare24::GoneFig(FRDSqFig24& F)
{
	if (F.Prop) F.Prop->DestroyComponent();
	if (F.Text) F.Text->DestroyComponent();
	for (USkeletalMeshComponent* P : F.Parts) if (P) P->DestroyComponent();
	if (F.Body) F.Body->DestroyComponent();
	F.Prop = nullptr; F.Text = nullptr; F.Body = nullptr; F.Parts.Reset(); F.Line.Reset();
	F.bDone = true;
}

void ARDSquare24::FadeFig(FRDSqFig24& F, int8 Dir)
{
	ARDDungeonGenerator* G = Gen.Get();
	if (!G || !F.Body || F.bDone) return;
	if (F.Animal >= 0)
	{
		// (an animal has no faded copies: it comes and goes at once)
		if (Dir < 0) GoneFig(F);
		return;
	}
	if (Dir > 0) F.Fade = 0.f;
	TArray<USkeletalMeshComponent*> Ps; for (USkeletalMeshComponent* P : F.Parts) Ps.Add(P);
	F.bFadeMats = RDFadeBody24(G->FadeMasters24, F.Body, Ps, F.Fade) > 0;
	if (!F.bFadeMats) { if (Dir < 0) GoneFig(F); else F.Fade = 1.f; return; }
	F.FadeDir = Dir;
}

void ARDSquare24::WalkFig(FRDSqFig24& F, const FVector& To, float Speed, FName Clip)
{
	const ARDSection* S = Section.Get();
	F.Speed = Speed; F.MoveClip = Clip;
	F.Line.Reset();
	if (!S) { F.Line.Add(Ground(To)); return; }
	TArray<FVector> P = S->FindPathWorld(F.Pos, To);
	if (P.Num() >= 2) { P.RemoveAt(0); P.Last() = To; for (FVector& Q : P) Q = Ground(Q); F.Line = MoveTemp(P); }
	else F.Line.Add(Ground(To));
}

void ARDSquare24::SayFig(FRDSqFig24& F, const FString& Line, float Secs, bool bToHer, const FString& Who)
{
	if (Line.IsEmpty() || F.bDone) return;
	if (!F.Text)
	{
		UTextRenderComponent* T = NewObject<UTextRenderComponent>(this);
		T->SetupAttachment(RootComponent);
		T->RegisterComponent();
		T->SetHorizontalAlignment(EHTA_Center); T->SetVerticalAlignment(EVRTA_TextBottom);
		T->SetWorldSize(17.f); T->SetTextRenderColor(FColor(255, 240, 205));
		T->SetCastShadow(false);
		T->ComponentTags.Add(RDE24Tag);
		F.Text = T;
	}
	F.Text->SetText(FText::FromString(RDE24Wrap(Line, 34)));
	F.Text->SetVisibility(true);
	F.Said = Line; F.SaidUntil = Now() + Secs;
	if (bToHer) if (ARDDungeonGenerator* G = Gen.Get()) if (URDCombatComponent* Cb = G->GetPlayerCombat())
		if (const APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0); Her && FVector::Dist(Her->GetActorLocation(), F.Pos) < RDE24Reach)
		{
			Cb->ShowMessage(FString::Printf(TEXT("%s: \"%s\""), *Who, *Line));
			++SaidToHer;
		}
}

void ARDSquare24::SayAt(const FVector& At, const FString& Line, float Secs)
{
	if (Line.IsEmpty()) return;
	int32 K = -1;
	for (int32 I = 0; I < FloatTexts.Num(); ++I) if (FloatTexts[I] && Now() >= FloatUntil[I]) { K = I; break; }
	if (K < 0)
	{
		if (FloatTexts.Num() >= 8) return;
		UTextRenderComponent* T = NewObject<UTextRenderComponent>(this);
		T->SetupAttachment(RootComponent); T->RegisterComponent();
		T->SetHorizontalAlignment(EHTA_Center); T->SetVerticalAlignment(EVRTA_TextBottom);
		T->SetWorldSize(16.f); T->SetTextRenderColor(FColor(235, 235, 255)); T->SetCastShadow(false);
		T->ComponentTags.Add(RDE24Tag);
		K = FloatTexts.Add(T); FloatUntil.Add(0.f); FloatAt.Add(FVector::ZeroVector);
	}
	FloatTexts[K]->SetText(FText::FromString(RDE24Wrap(Line, 34)));
	FloatTexts[K]->SetVisibility(true);
	FloatUntil[K] = Now() + Secs; FloatAt[K] = At;
}

void ARDSquare24::TickFig(FRDSqFig24& F, float Dt)
{
	ARDDungeonGenerator* G = Gen.Get();
	if (F.bDone || !F.Body || !G) return;
	if (F.FadeDir != 0)
	{
		F.Fade = FMath::Clamp(F.Fade + F.FadeDir * Dt / RDE24Fade, 0.f, 1.f);
		if (F.bFadeMats) { TArray<USkeletalMeshComponent*> Ps; for (USkeletalMeshComponent* P : F.Parts) Ps.Add(P); RDFadeBody24(G->FadeMasters24, F.Body, Ps, F.Fade); }
		if (F.FadeDir > 0 && F.Fade >= 1.f) { F.FadeDir = 0; FigLook(F); }
		else if (F.FadeDir < 0 && F.Fade <= 0.f) { GoneFig(F); return; }
	}
	const FVector P0 = F.Pos;
	if (F.Line.Num() > 0)
	{
		const FVector To = F.Line[0];
		FVector D = To - F.Pos; D.Z = 0.f;
		const float Len = D.Size(), Step = F.Speed * Dt;
		if (Step >= Len || Len < 1.f) { F.Pos = FVector(To.X, To.Y, F.Pos.Z); F.Line.RemoveAt(0); }
		else { F.Pos += D / Len * Step; F.Yaw = FMath::FixedTurn(F.Yaw, RDE24Yaw(D), 400.f * Dt); }
		F.Pos = Ground(F.Pos);
		// (a run plays at its own rate (its feet as one fleeing: RDList14h.cpp), a walk at the speed against its clip's)
		const bool bRun = F.MoveClip == TEXT("Run") && ClipOf(F, TEXT("Run"));
		SetFigClip(F, F.MoveClip, bRun ? 1.f : FMath::Clamp(F.Speed / FMath::Max(F.ClipSpeed, 10.f), 0.5f, 3.f));
	}
	else
	{
		SetFigClip(F, F.StandClip, 1.f);
		if (F.bFace) F.Yaw = FMath::FixedTurn(F.Yaw, F.FaceYaw, 300.f * Dt);
	}
	const float Moved = FVector::Dist2D(P0, F.Pos);
	F.Moved += Moved;
	if (Dt > 1e-4f) F.SpeedNow = FMath::Lerp(F.SpeedNow, Moved / Dt, FMath::Min(1.f, Dt * 6.f));
	PlaceFig(F);
	if (F.Text)
	{
		if (Now() >= F.SaidUntil) { if (F.Text->IsVisible()) F.Text->SetVisibility(false); }
		else { F.Text->SetWorldLocation(F.Pos + FVector(0.f, 0.f, 205.f * F.Scale)); F.Text->SetWorldRotation(FRotator(0.f, RDE24Yaw(CamAt - F.Pos), 0.f)); }
	}
}

// ------------------------------------------------------------------------------------------------ a frame
void ARDSquare24::Tick(float Dt)
{
	RD_SYS25(SquareActor);
	Super::Tick(Dt);
	ARDDungeonGenerator* G = Gen.Get(); ARDSection* S = Section.Get();
	if (!G || !S || !GetWorld()) return;
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	CamAt = PC && PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraLocation() : Mid;
	const APawn* Her = PC ? PC->GetPawn() : nullptr;
	HerAt = Her ? Her->GetActorLocation() : CamAt;
	// ---- dormant: she far from the square (the wilds round a city, a closed building's inside 20 km up)
	const bool bFar = FVector::Dist2D(HerAt, Mid) > RDE24Dormant || FMath::Abs(HerAt.Z - Mid.Z) > 5000.f;
	if (bFar != bDormant)
	{
		bDormant = bFar;
		SetActorHiddenInGame(bFar);
		UE_LOG(LogRDList24h, Log, TEXT("RDSQUARE24 %s %s"), *CityName, bFar ? TEXT("dormant") : TEXT("awake"));
	}
	if (bDormant) return;
	for (FRDSqFig24& F : Figs) TickFig(F, Dt);
	for (int32 I = 0; I < FloatTexts.Num(); ++I)
		if (UTextRenderComponent* T = FloatTexts[I])
		{
			if (Now() >= FloatUntil[I]) { if (T->IsVisible()) T->SetVisibility(false); }
			else { T->SetWorldLocation(FloatAt[I]); T->SetWorldRotation(FRotator(0.f, RDE24Yaw(CamAt - FloatAt[I]), 0.f)); }
		}
	TickActs(Dt);
	TickLoose(Dt);
	for (int32 I = Bursts.Num() - 1; I >= 0; --I)
		if (Now() >= BurstEnd[I]) { if (IsValid(Bursts[I])) Bursts[I]->Deactivate(); Bursts.RemoveAt(I); BurstEnd.RemoveAt(I); }
	for (int32 I = 0; I < Events.Num(); ++I)
	{
		if (Events[I].End >= 0.f) continue;
		const FName K = Events[I].Kind;
		if (K == TEXT("throw")) continue;          // (TickStocks' own)
		if (K == TEXT("crier")) TickCrier(Events[I], Dt);
		else if (K == TEXT("procession")) TickProcession(Events[I], Dt);
		else TickEvent(Events[I], Dt);
	}
	TickStocks(Dt);
	// ---- what is decided once a second: the crier's hour, the procession's, the doomsayer, the director
	PassClock -= Dt;
	if (PassClock > 0.f) return;
	PassClock = 1.f;
	const float Hr = G->CrowdHour24();
	const int32 Hi = FMath::FloorToInt(Hr);
	if (Hi != CrierHour)
	{
		CrierHour = Hi;
		if (Hi >= 9 && Hi <= 18 && RDE24On(CVarRDCrier24)) StartCrier(false);
	}
	if (City != 1 && RDE24On(CVarRDProcession24) && Hr >= 10.f && Hr < 10.5f && ProcessionDay != G->GetTownDay())
	{
		const uint32 Hd = H(0x9A0, (uint32)G->GetTownDay());
		if (Hd % (City == 3 ? 2u : 3u) == 0u) StartProcession(false);
		ProcessionDay = G->GetTownDay();
	}
	TickDoom(1.f);
	// (the director: she inside the town's walls; one event at a time, quiet between them)
	bHerInside = S->InsideTownBorder(FVector2D(HerAt.X, HerAt.Y)) && FMath::Abs(HerAt.Z - Mid.Z) < 3000.f;
	if (!RDE24On(CVarRDDirector24) || !bHerInside) return;
	if (Events.IsValidIndex(Current) && Events[Current].End < 0.f) return;
	if (Now() < NextEvent) return;
	TArray<FName> Pick;
	if (Hr >= 18.5f && Hr < 21.5f) Pick = { TEXT("drunk") };
	else if (Hr >= 8.f && Hr < 18.5f)
	{
		Pick = { TEXT("pickpocket"), TEXT("brawl"), TEXT("apples") };
		if (City != 1) { Pick.Add(TEXT("pig")); Pick.Add(TEXT("hen")); if (bPillory) Pick.Add(TEXT("stocks")); }
	}
	if (Pick.Num() == 0) { NextEvent = Now() + 30.f; return; }
	const uint32 Hd = HashCombine((uint32)G->SessionSeed * 2654435761u, H(0xD1, (uint32)Counter));
	++Counter;
	if (!StartEvent(Pick[(int32)(Hd % (uint32)Pick.Num())], false)) NextEvent = Now() + 5.f;
}

// ------------------------------------------------------------------------------------------------ the performers
void ARDSquare24::Ring(FRDSqAct24& A, int32 Want, bool bClap)
{
	ARDDungeonGenerator* G = Gen.Get();
	if (!G || !G->Crowd24 || Now() < A.NextGather) return;
	A.NextGather = Now() + 4.f;
	G->Crowd24->Gather24(A.Ring, A.At, A.Yaw, 280.f, Want, G->RingSecs24, bClap);
}

void ARDSquare24::Burst(FRDSqAct24& A, const FRDSqFig24& F)
{
	ARDDungeonGenerator* G = Gen.Get();
	if (!G || !F.Body) return;
	const FVector Head = F.Body->DoesSocketExist(TEXT("head")) ? F.Body->GetSocketLocation(TEXT("head")) : F.Pos + FVector(0.f, 0.f, 165.f);
	const FVector At = Head + RDE24Dir(F.Yaw) * 30.f - FVector(0.f, 0.f, 6.f);
	if (G->EventFire24)
	{
		if (UNiagaraComponent* C = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, G->EventFire24, At, FRotator(0.f, F.Yaw, 0.f), FVector(0.7f), true, true, ENCPoolMethod::None, false))
		{ Bursts.Add(C); BurstEnd.Add(Now() + 1.2f); }
		++A.Bursts;
	}
	else
	{
		++A.BurstsNoFx;
		Missing.AddUnique(TEXT("no fire effect EventFire24 (963 events): the burst is its light alone"));
	}
	if (A.Lights.Num() > 0 && A.Lights[0]) { A.Lights[0]->SetWorldLocation(At + RDE24Dir(F.Yaw) * 60.f); A.Lights[0]->SetIntensity(9000.f); }
	A.LightOff = Now() + 0.6f;
}

void ARDSquare24::TickActs(float Dt)
{
	ARDDungeonGenerator* G = Gen.Get();
	if (!G) return;
	const float Hr = G->CrowdHour24();
	const bool bDay = Hr >= 9.f && Hr < 18.f && RDE24On(CVarRDPerform24);
	const float T = Now();
	for (int32 I = 0; I < Acts.Num(); ++I)
	{
		FRDSqAct24& A = Acts[I];
		if (bDay != A.bOn)
		{
			A.bOn = bDay;
			if (FRDSqFig24* F = Fig(A.Fig)) { F->Body->SetVisibility(bDay, true); if (F->Text) F->Text->SetVisibility(false); }
			for (UStaticMeshComponent* C : A.Things) if (C) C->SetVisibility(bDay, true);
			if (!bDay && G->Crowd24) G->Crowd24->Release24(A.Ring);
			if (bDay) { A.ClipStart = T; A.NextBurst = T + G->EventBurstAt24; if (FRDSqFig24* F = Fig(A.Fig)) { F->Clip = NAME_None; SetFigClip(*F, F->StandClip); } }
			UE_LOG(LogRDList24h, Log, TEXT("RDSQUARE24 %s's %s %s"), *CityName, *A.Kind.ToString(), bDay ? TEXT("begins") : TEXT("packs up for the night"));
		}
		if (!A.bOn) continue;
		FRDSqFig24* F = Fig(A.Fig);
		// ---- its ring: six (five round the preacher), clapping but for the preacher's
		Ring(A, A.Kind == TEXT("preacher") ? 5 : 6, A.Kind != TEXT("preacher"));
		// ---- the balls: a cascade between the hands, each ball across in half its cycle (1.5 of the clip's period), 55 cm high
		if ((A.Kind == TEXT("juggler") || A.Kind == TEXT("busker") || A.Kind == TEXT("conjurer")) && F && F->Body)
		{
			const FVector Hr_ = F->Body->GetSocketLocation(TEXT("hand_r")) + FVector(0.f, 0.f, 7.f), Hl = F->Body->GetSocketLocation(TEXT("hand_l")) + FVector(0.f, 0.f, 7.f);
			const float Period = 0.9f * 1.5f;
			for (int32 B = 0; B < A.Things.Num(); ++B)
			{
				if (!A.Things[B]) continue;
				const float Ph = FMath::Frac((T - A.ClipStart) / Period + B / 3.f);
				const bool bRL = Ph < 0.5f; const float U = bRL ? Ph / 0.5f : (Ph - 0.5f) / 0.5f;
				const FVector P = FMath::Lerp(bRL ? Hr_ : Hl, bRL ? Hl : Hr_, U) + FVector(0.f, 0.f, 4.f * 55.f * U * (1.f - U));
				A.Things[B]->SetWorldLocation(P);
				A.ThingZMin = FMath::Min(A.ThingZMin, P.Z - F->Pos.Z); A.ThingZMax = FMath::Max(A.ThingZMax, P.Z - F->Pos.Z);
			}
		}
		// ---- the fire-breather: a burst each time his clip throws his head forward
		if (A.Kind == TEXT("fire") && F)
		{
			if (T >= A.NextBurst && A.NextBurst > 0.f)
			{
				Burst(A, *F);
				const UAnimSequenceBase* Sq = Cast<UAnimSequenceBase>(ClipOf(*F, TEXT("Breathe")));
				const float L = Sq ? Sq->GetPlayLength() / FMath::Max(FMath::Abs(Sq->RateScale), 0.01f) : 3.f;
				A.NextBurst += FMath::Max(L, 0.5f);
				if (A.NextBurst < T) A.NextBurst = T + L;
			}
			if (A.LightOff > 0.f && T >= A.LightOff && A.Lights.Num() > 0 && A.Lights[0]) { A.Lights[0]->SetIntensity(0.f); A.LightOff = -1.f; }
		}
		// ---- the puppets bobbing over the booth's front, in turn
		if (A.Kind == TEXT("puppets") && A.Things.Num() >= 1 && A.Things[0])
		{
			const FRDPiece* Bp = PieceOf(TEXT("Booth"));
			const float Top = Bp ? Bp->Size.Z * 0.62f : 150.f, Fw = Bp ? Bp->Size.X * 0.35f : 40.f;
			for (int32 K = 1; K < A.Things.Num(); ++K)
			{
				if (!A.Things[K]) continue;
				const float Z = Top + 12.f * FMath::Sin(2.f * PI * 0.8f * T + K * PI) + 4.f * FMath::Sin(2.f * PI * 2.3f * T + K);
				const FVector P = A.At + RDE24Dir(A.Yaw) * Fw + RDE24Dir(A.Yaw + 90.f) * ((K == 1 ? -1.f : 1.f) * 30.f);
				A.Things[K]->SetWorldLocationAndRotation(FVector(P.X, P.Y, Ground(P).Z + Z), FRotator(0.f, A.Yaw + 15.f * FMath::Sin(T * 1.7f + K), 0.f));
				A.ThingZMin = FMath::Min(A.ThingZMin, Z); A.ThingZMax = FMath::Max(A.ThingZMax, Z);
			}
		}
		// ---- the street preacher's words
		if (A.Kind == TEXT("preacher") && F && T >= A.NextLine)
		{
			const TArray<FString> Ls = G->EventLinesOf24(TEXT("preach"));
			if (Ls.Num()) SayFig(*F, Ls[(int32)(H(0xB0, (uint32)(T * 3.f)) % (uint32)Ls.Num())], 6.f);
			A.NextLine = T + FMath::Lerp(9.f, 14.f, U01(0xB1, (uint32)(T * 3.f)));
		}
		// (the spread of the things' heights over the last 2 s: tests)
		if (T >= A.SpreadReset) { A.LastZMin = A.ThingZMin; A.LastZMax = A.ThingZMax; A.ThingZMin = 1e9f; A.ThingZMax = -1e9f; A.SpreadReset = T + 2.f; }
	}
}

// ------------------------------------------------------------------------------------------------ the crier
TArray<FString> ARDSquare24::Deeds() const
{
	TArray<FString> Out;
	const ARDDungeonGenerator* G = Gen.Get();
	const URDGameInstance* GI = G ? URDGameInstance::Of(G) : nullptr;
	if (!G || !GI) return Out;
	const bool bModern = City == 1;
	const FString Hear = bModern ? TEXT("EXTRA! EXTRA!") : TEXT("Hear ye, hear ye!");
	if (GI->GetCounter(TEXT("finalboss")) > 0)
		Out.Add(bModern ? FString::Printf(TEXT("%s Mistward's master falls: stranger topples the castle's lord!"), *Hear)
			: FString::Printf(TEXT("%s Mistward's master is fallen, and the stranger who felled him walks among us!"), *Hear));
	const FString Roamer = G->LastRoamer24();
	if (!Roamer.IsEmpty())
		Out.Add(bModern ? FString::Printf(TEXT("%s %s slain in the wilds: the roads are safer tonight!"), *Hear, *Roamer)
			: FString::Printf(TEXT("%s %s roams the wilds no more, slain by the stranger's hand!"), *Hear, *Roamer));
	int32 BossTier = 0, Bosses = 0;
	for (int32 T = 1; T <= 30; ++T) if (GI->GetCounter(FString::Printf(TEXT("bossdone:%d"), T)) > 0) { BossTier = T; ++Bosses; }
	if (BossTier > 0)
		Out.Add(bModern ? FString::Printf(TEXT("%s Tier %d's beast dead in Mistward Castle: %d of its tiers freed!"), *Hear, BossTier, Bosses)
			: FString::Printf(TEXT("%s The beast that held the castle's %s tier lies dead: %d of Mistward's tiers are freed!"), *Hear, *RDE24Ordinal(BossTier), Bosses));
	int32 Tiers = 0; for (const int32 T : GI->CastleTiers) Tiers = FMath::Max(Tiers, T);
	if (Tiers > 1)
		Out.Add(bModern ? FString::Printf(TEXT("%s Mistward Castle opened to its %s tier!"), *Hear, *RDE24Ordinal(Tiers))
			: FString::Printf(TEXT("%s The stranger has opened Mistward Castle down to its %s tier!"), *Hear, *RDE24Ordinal(Tiers)));
	const int32 Quests = GI->GetCounter(TEXT("quests"));
	if (Quests > 0)
		Out.Add(bModern ? FString::Printf(TEXT("%s Stranger does %d good turns for the people of %s!"), *Hear, Quests, *CityName)
			: Quests == 1 ? FString::Printf(TEXT("%s The stranger has done a good turn for the folk of %s!"), *Hear, *CityName)
			: FString::Printf(TEXT("%s The stranger has done %d good turns for the folk of %s!"), *Hear, Quests, *CityName));
	return Out;
}

bool ARDSquare24::StartCrier(bool bForced)
{
	ARDDungeonGenerator* G = Gen.Get();
	if (!G) return false;
	for (const FRDSqEvent24& E : Events) if (E.Kind == TEXT("crier") && E.End < 0.f) { if (!bForced) return false; }
	// (out of a door near the well: the barracks', the castle's, the tavern's, a store's, the temple's; Heaven a shop's or an office's)
	FVector Door = NearExit(WellAt); float DoorYaw = 0.f;
	if (City == 1) NearestBld({ TK_Shop, TK_Store, TK_Office }, WellAt, Door, DoorYaw);
	else NearestBld({ TK_Barracks, TK_Castle, TK_Tavern, TK_Store, TK_Temple, TK_Chapel, TK_Cathedral, TK_Spire, TK_Foundry }, WellAt, Door, DoorYaw);
	const int32 Df = City == 1 ? PickDef({ TEXT("Walk"), TEXT("Talk") }, { (uint8)ERDTownRole::Townsfolk }, 0xC0)
		: PickDef({ TEXT("Walk"), TEXT("RingBell"), TEXT("Talk") }, { (uint8)ERDTownRole::Townsfolk, (uint8)ERDTownRole::Elder }, 0xC0);
	if (Df < 0) { Missing.AddUnique(TEXT("no body with RingBell and Talk for the crier (963 clips24)")); return false; }
	// (where he cries: beside the well, on free ground, facing the square; Heaven the middle of its square)
	FVector Spot = City == 1 ? RandomFree(0xC1, Mid, 0.f, 400.f) : RandomFree(0xC1 + (uint32)CrierHour, WellAt, 260.f, 380.f);
	FRDSqEvent24 E; E.Kind = TEXT("crier"); E.Start = Now(); E.StateAt = Now(); E.At = Spot; E.Yaw = RDE24Yaw(Mid - Spot); E.bForced = bForced;
	if (FVector::Dist2D(Spot, Mid) < 50.f) E.Yaw = RDE24Yaw(Spot - Door);
	const int32 Fi = MakeFig(Df, City == 1 ? FName(TEXT("newspaper seller")) : FName(TEXT("crier")), Door, DoorYaw);
	if (Fi < 0) return false;
	FadeFig(Figs[Fi], 1);
	if (City == 1) SetFigProp(Figs[Fi], TEXT("Newspaper24"));
	WalkFig(Figs[Fi], Spot, Figs[Fi].ClipSpeed, TEXT("Walk"));
	E.Figs.Add(Fi); E.Door = Door;
	Events.Add(E);
	UE_LOG(LogRDList24h, Log, TEXT("RDSQUARE24 %s: the %s comes out (%.0f h%s), %.0f m to his place"), *CityName, City == 1 ? TEXT("newspaper seller") : TEXT("crier"),
		G->CrowdHour24(), bForced ? TEXT(", forced") : TEXT(""), FVector::Dist2D(Door, Spot) / 100.f);
	return true;
}

void ARDSquare24::TickCrier(FRDSqEvent24& E, float Dt)
{
	ARDDungeonGenerator* G = Gen.Get();
	FRDSqFig24* F = E.Figs.Num() ? Fig(E.Figs[0]) : nullptr;
	if (!G || !F) { EndEvent(E, TEXT("gone")); return; }
	const float T = Now();
	const FString Who = City == 1 ? TEXT("The newspaper seller") : TEXT("The town crier");
	switch (E.State)
	{
	case 0:          // (walking to his place)
		if (FigArrived(*F))
		{
			F->bFace = true; F->FaceYaw = E.Yaw;
			if (City == 1) { F->StandClip = TEXT("Talk"); E.State = 2; E.StateAt = T - 3.f; }
			else
			{
				F->StandClip = TEXT("RingBell"); SetFigProp(*F, TEXT("Bell24"));
				E.State = 1; E.StateAt = T; E.Next = T;
			}
			E.MinGap = FVector::Dist2D(F->Pos, WellAt);
		}
		else if (T - E.Start > 90.f) { F->Pos = Ground(E.At); F->Line.Reset(); }          // (stuck on his way: put there)
		break;
	case 1:          // (his bell rung three times)
		if (T >= E.Next && E.N < 3)
		{
			++E.N; ++CrierRang; E.Next = T + 1.f;
			if (G->HasSound(TEXT("Town.Bell"))) G->PlaySoundAt(TEXT("Town.Bell"), F->Pos + FVector(0.f, 0.f, 150.f));
			else if (BellMissing++ == 0) UE_LOG(LogRDList24h, Log, TEXT("RDSQUARE24 no sound set Town.Bell (PR 10's): the crier's bell is silent"));
		}
		if (T - E.StateAt >= 3.f) { E.State = 2; E.StateAt = T; F->StandClip = TEXT("Talk"); SetFigProp(*F, NAME_None); }
		break;
	case 2:          // (the news called)
		if (T - E.StateAt >= 0.f && E.Note.IsEmpty())
		{
			const TArray<FString> Ds = Deeds();
			FString Line;
			if (Ds.Num() > 0) Line = Ds[(int32)(H(0xC2, (uint32)CrierHour + (uint32)G->GetTownDay() * 24u) % (uint32)Ds.Num())];
			else
			{
				const TArray<FString> Ns = G->EventLinesOf24(City == 1 ? TEXT("headline") : TEXT("news"));
				Line = Ns.Num() ? Ns[(int32)(H(0xC3, (uint32)CrierHour + (uint32)G->GetTownDay() * 24u) % (uint32)Ns.Num())]
					: City == 1 ? FString::Printf(TEXT("EXTRA! EXTRA! All quiet in %s today!"), *CityName) : FString::Printf(TEXT("Hear ye, hear ye! All is well in %s!"), *CityName);
			}
			E.Note = Line; CrierLine = Line;
			SayFig(*F, Line, 9.f, true, Who);
			UE_LOG(LogRDList24h, Log, TEXT("RDSQUARE24 %s: \"%s\" (%s)"), *Who, *Line, Ds.Num() ? TEXT("her deeds") : TEXT("the town's news"));
		}
		if (T - E.StateAt >= 10.f)
		{
			// (a second line: the town's news)
			const TArray<FString> Ns = G->EventLinesOf24(City == 1 ? TEXT("headline") : TEXT("news"));
			if (Ns.Num()) SayFig(*F, Ns[(int32)(H(0xC4, (uint32)CrierHour + (uint32)G->GetTownDay() * 24u) % (uint32)Ns.Num())], 7.f, true, Who);
			E.State = 3; E.StateAt = T;
		}
		break;
	case 3:
		if (T - E.StateAt >= 8.f) { WalkFig(*F, E.Door, F->ClipSpeed, TEXT("Walk")); F->bFace = false; SetFigProp(*F, NAME_None); E.State = 4; E.StateAt = T; }
		break;
	case 4:
		if (FigArrived(*F) || T - E.StateAt > 90.f) { FadeFig(*F, -1); E.State = 5; }
		break;
	default:
		if (F->bDone || F->FadeDir == 0) EndEvent(E, TEXT("back indoors"));
		break;
	}
}

// ------------------------------------------------------------------------------------------------ the director's events
bool ARDSquare24::StartEvent(FName Kind, bool bForced)
{
	ARDDungeonGenerator* G = Gen.Get(); ARDSection* S = Section.Get();
	if (!G || !S) return false;
	if (bForced && Events.IsValidIndex(Current) && Events[Current].End < 0.f) EndEvent(Events[Current], TEXT("another forced"));
	FRDSqEvent24 E; E.Kind = Kind; E.Start = Now(); E.StateAt = Now(); E.bForced = bForced;
	const uint32 Salt = (uint32)Counter * 7919u + (uint32)(Now() * 10.f);
	const float Run = FMath::Max(G->WildFolkRunSpeed14, 200.f);
	auto Fail = [&](const TCHAR* Why) { UE_LOG(LogRDList24h, Log, TEXT("RDSQUARE24 %s: no %s (%s)"), *CityName, *Kind.ToString(), Why); return false; };
	if (Kind == TEXT("pickpocket"))
	{
		const int32 Dt = PickDef({ TEXT("Walk"), TEXT("Run") }, { (uint8)ERDTownRole::Refugee, (uint8)ERDTownRole::Beggar, (uint8)ERDTownRole::Townsfolk }, Salt);
		const int32 Dg = PickGuard(Salt + 1);
		if (Dt < 0 || Dg < 0) return Fail(TEXT("no thief's or guard's body"));
		// (the thief steps out of the crowd beside one of its members, the guard 9 to 12 m off)
		FVector At = RandomFree(Salt, Mid, 200.f, 900.f);
		if (G->Crowd24 && G->Crowd24->Members.Num() > 0)
		{
			const FRDCrowdMember24& M = G->Crowd24->Members[(int32)(H(0xE0, Salt) % (uint32)G->Crowd24->Members.Num())];
			At = RandomFree(Salt + 2, M.Pos, 90.f, 160.f);
			SayAt(M.Pos + FVector(0.f, 0.f, 200.f), TEXT("My purse! Stop, thief!"), 4.f);
		}
		const int32 Ft = MakeFig(Dt, TEXT("thief"), At, U01(Salt, 3) * 360.f); FadeFig(Figs[Ft], 1);
		const FVector Ga = RandomFree(Salt + 4, At, 900.f, 1200.f);
		const int32 Fg = MakeFig(Dg, TEXT("guard"), Ga, RDE24Yaw(At - Ga)); FadeFig(Figs[Fg], 1);
		WalkFig(Figs[Ft], NearExit(Ga, true), Run * 1.15f, TEXT("Run"));
		E.Figs = { Ft, Fg }; E.At = At;
		SayFig(Figs[Fg], TEXT("Halt! Stop that man!"), 3.f);
	}
	else if (Kind == TEXT("brawl"))
	{
		FVector Door = Mid; float DoorYaw = 0.f;
		const int32 Tb = NearestBld({ TK_Tavern }, Mid, Door, DoorYaw);
		FVector Spot = Tb >= 0 ? Door + RDE24Dir(DoorYaw) * 350.f : RandomFree(Salt, Mid, 300.f, 900.f);
		if (!S->IsWalkable(S->WorldToLocal(Spot))) Spot = Door;
		Spot = Ground(Spot);
		const int32 D1 = PickDef({ TEXT("Walk") }, { (uint8)ERDTownRole::Drunk, (uint8)ERDTownRole::Sailor, (uint8)ERDTownRole::Worker, (uint8)ERDTownRole::Dockhand }, Salt);
		const int32 D2 = PickDef({ TEXT("Walk") }, { (uint8)ERDTownRole::Townsfolk, (uint8)ERDTownRole::Worker }, Salt + 1);
		const int32 Dg = PickGuard(Salt + 2);
		if (D1 < 0 || D2 < 0 || Dg < 0) return Fail(TEXT("no brawlers' or guard's body"));
		const float Yw = U01(Salt, 5) * 360.f;
		const FVector Sd = RDE24Dir(Yw) * 60.f;
		const int32 A = MakeFig(D1, TEXT("brawler"), Spot - Sd, Yw); FadeFig(Figs[A], 1);
		const int32 B = MakeFig(D2, TEXT("brawler"), Spot + Sd, Yw + 180.f); FadeFig(Figs[B], 1);
		for (const int32 K : { A, B }) { Figs[K].bFace = true; Figs[K].FaceYaw = Figs[K].Yaw; Figs[K].StandClip = K == A ? FName(TEXT("Strike0")) : FName(TEXT("Strike1")); }
		const FVector Ga = Exits.Num() ? NearExit(Spot) : RandomFree(Salt + 3, Spot, 1200.f, 1600.f);
		const int32 Fg = MakeFig(Dg, TEXT("guard"), Ga, RDE24Yaw(Spot - Ga)); FadeFig(Figs[Fg], 1);
		WalkFig(Figs[Fg], Spot + RDE24Dir(RDE24Yaw(Ga - Spot)) * 90.f, Run, TEXT("Run"));
		E.Figs = { A, B, Fg }; E.At = Spot; E.Next = Now() + 1.2f;
		const TArray<FString> Ls = G->EventLinesOf24(TEXT("brawl"));
		if (Ls.Num()) SayFig(Figs[A], Ls[(int32)(H(0xE1, Salt) % (uint32)Ls.Num())], 4.f);
	}
	else if (Kind == TEXT("pig") || Kind == TEXT("hen"))
	{
		int32 An = -1;
		for (int32 I = 0; I < G->TownAnimals.Num(); ++I)
		{
			const FString N = G->TownAnimals[I].Name.ToString();
			if (G->TownAnimals[I].Mesh && (Kind == TEXT("pig") ? N.Contains(TEXT("Pig")) : (N.Contains(TEXT("Chicken")) || N.Contains(TEXT("Hen"))))) { An = I; break; }
		}
		const int32 Do = PickDef({ TEXT("Walk") }, { (uint8)ERDTownRole::Townsfolk }, Salt);
		if (An < 0 || Do < 0) return Fail(An < 0 ? TEXT("no such farm animal (886, 915)") : TEXT("no owner's body"));
		const FVector At = RandomFree(Salt, Mid, 300.f, 1000.f);
		const int32 Fa = MakeAnimalFig(An, Kind, At, U01(Salt, 6) * 360.f);
		if (Fa < 0) return Fail(TEXT("the animal's figure"));
		const FVector Oa = RandomFree(Salt + 1, At, 500.f, 700.f);
		const int32 Fo = MakeFig(Do, TEXT("owner"), Oa, RDE24Yaw(At - Oa)); FadeFig(Figs[Fo], 1);
		// (its zigzag: five free points across the square, run at 2.5 times its walk)
		FRDSqFig24& Af = Figs[Fa];
		Af.Speed = FMath::Clamp(Af.ClipSpeed * 2.5f, 150.f, 320.f); Af.MoveClip = TEXT("Walk");
		Af.Line.Reset();
		FVector Q = At;
		for (int32 K = 0; K < 5; ++K) { Q = RandomFree(Salt + 10 + K, Q, 500.f, 900.f); Af.Line.Add(Q); }
		E.Figs = { Fa, Fo }; E.At = At;
		const TArray<FString> Ls = G->EventLinesOf24(Kind.ToString());
		SayFig(Figs[Fo], Ls.Num() ? Ls[(int32)(H(0xE2, Salt) % (uint32)Ls.Num())] : FString(TEXT("Come back here, you!")), 4.f);
	}
	else if (Kind == TEXT("apples"))
	{
		const int32 Dp = PickDef({ TEXT("Walk"), TEXT("CarryBoard"), TEXT("Tend") }, { (uint8)ERDTownRole::Townsfolk, (uint8)ERDTownRole::Worker, (uint8)ERDTownRole::Dockhand }, Salt);
		const int32 Dp2 = Dp >= 0 ? Dp : PickDef({ TEXT("Walk") }, { (uint8)ERDTownRole::Townsfolk }, Salt);
		if (Dp2 < 0 || !PieceOf(TEXT("Apple"))) return Fail(Dp2 < 0 ? TEXT("no porter's body") : TEXT("no Town.Event24.Apple (963 events)"));
		// (the crate dropped before a stand, else on free ground)
		FVector Spot = RandomFree(Salt, Mid, 200.f, 1000.f);
		TArray<const ARDSection::FTownSpot*> Stalls;
		for (const ARDSection::FTownSpot& Sp : S->TownSpots) if (Sp.Kind == TS_Stall && S->TownSquare.Contains(S->WorldToLocal(Sp.At))) Stalls.Add(&Sp);
		if (Stalls.Num()) { const ARDSection::FTownSpot* Sp = Stalls[(int32)(H(0xE3, Salt) % (uint32)Stalls.Num())]; Spot = RandomFree(Salt + 1, Sp->At + RDE24Dir(Sp->Yaw) * 420.f, 0.f, 200.f); }
		const FVector From = NearExit(Spot);
		const int32 Fp = MakeFig(Dp2, TEXT("porter"), From, RDE24Yaw(Spot - From)); FadeFig(Figs[Fp], 1);
		SetFigProp(Figs[Fp], TEXT("Box"));
		WalkFig(Figs[Fp], Spot, Figs[Fp].ClipSpeed, TEXT("CarryBoard"));
		E.Figs = { Fp }; E.At = Spot;
	}
	else if (Kind == TEXT("drunk"))
	{
		const float Hr = G->CrowdHour24();
		if (!bForced && (Hr < 18.5f || Hr >= 21.5f)) return Fail(TEXT("not dusk"));
		const int32 Dd = PickDrunk(Salt);
		if (Dd < 0) return Fail(TEXT("no drunk's body"));
		FVector Door = NearExit(Mid); float DoorYaw = 0.f;
		NearestBld({ TK_Tavern }, Mid, Door, DoorYaw);
		const int32 Fd = MakeFig(Dd, TEXT("drunk"), Door, DoorYaw); FadeFig(Figs[Fd], 1);
		Figs[Fd].Speed = Figs[Fd].ClipSpeed * 0.8f;
		E.Figs = { Fd }; E.At = Door; E.N = 0;
		E.State = 1; E.StateAt = Now() - 100.f;          // (straight to his first stop)
	}
	else if (Kind == TEXT("stocks"))
	{
		if (City == 1 || !bPillory) return Fail(TEXT("no pillory"));
		const int32 Dg = PickGuard(Salt), Dp = PickDef({ TEXT("Walk"), TEXT("Stocks") }, { (uint8)ERDTownRole::Refugee, (uint8)ERDTownRole::Beggar, (uint8)ERDTownRole::Townsfolk }, Salt + 1);
		if (Dg < 0 || Dp < 0) return Fail(TEXT("no guard's body or none with the Stocks clip (963 clips24)"));
		const FVector From = NearExit(PilloryAt);
		const FVector Back = RDE24Dir(RDE24Yaw(PilloryAt - From));
		const int32 Fp = MakeFig(Dp, TEXT("prisoner"), From + Back * 80.f, RDE24Yaw(PilloryAt - From)); FadeFig(Figs[Fp], 1);
		const int32 Fg = MakeFig(Dg, TEXT("guard"), From, RDE24Yaw(PilloryAt - From)); FadeFig(Figs[Fg], 1);
		WalkFig(Figs[Fp], OccupantSpot() - RDE24Dir(PilloryYaw) * 60.f, Figs[Fp].ClipSpeed * 0.8f, TEXT("Walk"));
		E.Figs = { Fp, Fg }; E.At = PilloryAt;
		SayFig(Figs[Fp], TEXT("I've done nothing! Let me go!"), 4.f);
	}
	else return Fail(TEXT("no such event"));
	const int32 I = Events.Add(E);
	Current = I;
	UE_LOG(LogRDList24h, Log, TEXT("RDSQUARE24 %s: %s begins (%.2f h%s, %d figures)"), *CityName, *Kind.ToString(), G->CrowdHour24(), bForced ? TEXT(", forced") : TEXT(""), E.Figs.Num());
	return true;
}

void ARDSquare24::EndEvent(FRDSqEvent24& E, const FString& Why)
{
	if (E.End >= 0.f) return;
	E.End = Now();
	for (const int32 K : E.Figs)
		if (FRDSqFig24* F = Fig(K)) if (K != Occupant && F->FadeDir >= 0) FadeFig(*F, -1);
	const int32 I = (int32)(&E - Events.GetData());
	if (I == Current)
	{
		Current = -1;
		if (const ARDDungeonGenerator* G = Gen.Get()) NextEvent = Now() + FMath::Lerp(G->EventGap24.X, G->EventGap24.Y, U01(0xD2, (uint32)Counter));
	}
	UE_LOG(LogRDList24h, Log, TEXT("RDSQUARE24 %s: %s ends (%s) after %.0f s%s%s"), *CityName, *E.Kind.ToString(), *Why, E.End - E.Start,
		E.Note.IsEmpty() ? TEXT("") : TEXT(": "), *E.Note);
}

FVector ARDSquare24::OccupantSpot() const
{
	const ARDDungeonGenerator* G = Gen.Get();
	return Ground(PilloryAt - RDE24Dir(PilloryYaw) * (G ? G->StocksNeck24.X : 40.f));
}

void ARDSquare24::TickEvent(FRDSqEvent24& E, float Dt)
{
	ARDDungeonGenerator* G = Gen.Get();
	if (!G) return;
	const float T = Now();
	const float Run = FMath::Max(G->WildFolkRunSpeed14, 200.f);
	if (T - E.Start > 150.f) { EndEvent(E, TEXT("out of time")); return; }
	auto AllDone = [&]() { for (const int32 K : E.Figs) if (Fig(K) && K != Occupant) return false; return true; };
	if (E.Kind == TEXT("pickpocket"))
	{
		FRDSqFig24* Th = Fig(E.Figs[0]); FRDSqFig24* Gd = Fig(E.Figs[1]);
		if (Th) E.MaxSpeed = FMath::Max(E.MaxSpeed, Th->SpeedNow);
		if (Gd) E.GuardMaxSpeed = FMath::Max(E.GuardMaxSpeed, Gd->SpeedNow);
		if (Th && Gd) E.MinGap = FMath::Min(E.MinGap, FVector::Dist2D(Th->Pos, Gd->Pos));
		if (Gd && Th && T - E.StateAt > 0.8f && T >= E.Next && Th->FadeDir >= 0)
		{
			E.Next = T + 0.5f;
			WalkFig(*Gd, Th->Pos, Run * 1.05f, TEXT("Run"));
			if (E.N == 0) { E.N = 1; E.Note = TEXT("the guard gives chase"); }
		}
		if (Th && FigArrived(*Th) && Th->FadeDir == 0) { FadeFig(*Th, -1); E.Note = TEXT("the thief got away"); if (Gd) { WalkFig(*Gd, Th->Pos, Run, TEXT("Run")); E.State = 2; } }
		if (E.State == 2 && Gd && FigArrived(*Gd) && Gd->FadeDir == 0) FadeFig(*Gd, -1);
		if (AllDone()) EndEvent(E, TEXT("the chase is over"));
	}
	else if (E.Kind == TEXT("brawl"))
	{
		FRDSqFig24* A = Fig(E.Figs[0]); FRDSqFig24* B = Fig(E.Figs[1]); FRDSqFig24* Gd = Fig(E.Figs[2]);
		if (Gd) E.MinGap = FMath::Min(E.MinGap, FVector::Dist2D(Gd->Pos, E.At));
		if (E.State == 0)
		{
			// (the blows in turn, each a strike of the guards' clips)
			if (T >= E.Next && A && B)
			{
				++E.N; E.Next = T + 1.3f;
				A->StandClip = FName(*FString::Printf(TEXT("Strike%d"), E.N % 4)); B->StandClip = FName(*FString::Printf(TEXT("Strike%d"), (E.N + 1) % 4));
				A->Clip = NAME_None; B->Clip = NAME_None;
				if (E.N % 3 == 0) { const TArray<FString> Ls = G->EventLinesOf24(TEXT("brawl")); if (Ls.Num()) SayFig(E.N % 2 ? *A : *B, Ls[(int32)(H(0xE4, (uint32)E.N) % (uint32)Ls.Num())], 3.f); }
			}
			if (Gd && FigArrived(*Gd))
			{
				E.State = 1; E.StateAt = T; E.Note = FString::Printf(TEXT("the guard reached them (%.0f cm)"), E.MinGap);
				Gd->bFace = true; Gd->FaceYaw = RDE24Yaw(E.At - Gd->Pos); Gd->StandClip = TEXT("Strike0"); Gd->Clip = NAME_None;
				SayFig(*Gd, TEXT("Break it up, the pair of you!"), 3.5f);
				if (A) A->StandClip = TEXT("Idle"); if (B) B->StandClip = TEXT("Idle");
			}
		}
		else if (E.State == 1 && T - E.StateAt > 2.5f)
		{
			E.State = 2;
			if (Gd) { Gd->StandClip = TEXT("Idle"); WalkFig(*Gd, NearExit(Gd->Pos), Gd->ClipSpeed, TEXT("Walk")); }
			if (A) WalkFig(*A, NearExit(A->Pos), A->ClipSpeed, TEXT("Walk"));
			if (B) WalkFig(*B, NearExit(B->Pos, true), B->ClipSpeed, TEXT("Walk"));
		}
		else if (E.State == 2)
		{
			for (const int32 K : E.Figs) if (FRDSqFig24* F = Fig(K)) if (FigArrived(*F) && F->FadeDir == 0) FadeFig(*F, -1);
			if (AllDone() || T - E.StateAt > 60.f) EndEvent(E, TEXT("broken up"));
		}
	}
	else if (E.Kind == TEXT("pig") || E.Kind == TEXT("hen"))
	{
		FRDSqFig24* An = Fig(E.Figs[0]); FRDSqFig24* Ow = Fig(E.Figs[1]);
		if (An) E.MaxSpeed = FMath::Max(E.MaxSpeed, An->SpeedNow);
		if (An && Ow) E.MinGap = FMath::Min(E.MinGap, FVector::Dist2D(An->Pos, Ow->Pos));
		if (!An || !Ow) { if (AllDone()) EndEvent(E, TEXT("gone")); else for (const int32 K : E.Figs) if (FRDSqFig24* F = Fig(K)) FadeFig(*F, -1); return; }
		if (E.State == 0)
		{
			if (T >= E.Next) { E.Next = T + 0.5f; WalkFig(*Ow, An->Pos - RDE24Dir(RDE24Yaw(An->Pos - Ow->Pos)) * 90.f, FMath::Min(An->Speed * 0.9f, Run), TEXT("Run")); }
			if (FigArrived(*An)) { An->StandClip = TEXT("Idle"); E.State = 1; E.StateAt = T; }
		}
		else if (E.State == 1)
		{
			if (T >= E.Next) { E.Next = T + 0.5f; WalkFig(*Ow, An->Pos - RDE24Dir(RDE24Yaw(An->Pos - Ow->Pos)) * 90.f, Run * 0.8f, TEXT("Run")); }
			if (FVector::Dist2D(An->Pos, Ow->Pos) < 160.f || T - E.StateAt > 20.f)
			{
				E.State = 2; E.StateAt = T; E.Note = TEXT("caught");
				SayFig(*Ow, TEXT("Got you! Home with you now."), 3.f);
				WalkFig(*Ow, NearExit(Ow->Pos), Ow->ClipSpeed, TEXT("Walk"));
			}
		}
		else if (E.State == 2)
		{
			// (led home: the animal a step behind its owner)
			if (T >= E.Next && Ow->FadeDir >= 0) { E.Next = T + 0.5f; An->Speed = Ow->Speed * 1.1f; An->Line = { Ground(Ow->Pos - RDE24Dir(Ow->Yaw) * 130.f) }; }
			if (FigArrived(*Ow) && Ow->FadeDir == 0) { FadeFig(*Ow, -1); GoneFig(*An); }
			if (AllDone() || T - E.StateAt > 60.f) EndEvent(E, TEXT("taken home"));
		}
	}
	else if (E.Kind == TEXT("apples"))
	{
		FRDSqFig24* P = Fig(E.Figs[0]);
		if (!P) { EndEvent(E, TEXT("gone")); return; }
		if (E.State == 0 && FigArrived(*P))
		{
			// (dropped: the crate on its side, the apples thrown out of it rolling)
			SetFigProp(*P, NAME_None);
			const FVector C = Ground(P->Pos + RDE24Dir(P->Yaw) * 70.f);
			if (UStaticMeshComponent* Cr = AddThing(TEXT("Crate"), C, P->Yaw + 30.f, false, false)) { Loose.Add(Cr); LooseVel.Add(FVector::ZeroVector); LooseState.Add(3); LooseEvent.Add((int32)(&E - Events.GetData())); LooseUntil.Add(1e9f); E.Crate = Loose.Num() - 1; }
			for (int32 K = 0; K < 9; ++K)
				if (UStaticMeshComponent* Ap = AddThing(TEXT("Apple"), C + FVector(0.f, 0.f, 40.f), 0.f, false, false))
				{
					Ap->SetWorldLocation(C + FVector(0.f, 0.f, 40.f));
					const FVector V = RDE24Dir(P->Yaw + (U01(0xE5, K) - 0.5f) * 220.f) * FMath::Lerp(120.f, 280.f, U01(0xE6, K)) + FVector(0.f, 0.f, FMath::Lerp(80.f, 200.f, U01(0xE7, K)));
					Loose.Add(Ap); LooseVel.Add(V); LooseState.Add(0); LooseEvent.Add((int32)(&E - Events.GetData())); LooseUntil.Add(1e9f);
					++E.Things;
				}
			E.At = C; E.State = 1; E.StateAt = T; P->StandClip = TEXT("Idle");
			const TArray<FString> Ls = G->EventLinesOf24(TEXT("apples"));
			SayFig(*P, Ls.Num() ? Ls[(int32)(H(0xE8, (uint32)Counter) % (uint32)Ls.Num())] : FString(TEXT("Oh, my apples!")), 3.5f);
		}
		else if (E.State == 1 && T - E.StateAt > 2.5f)
		{
			// (the spread once they lie still)
			for (int32 K = 0; K < Loose.Num(); ++K) if (LooseEvent[K] == (int32)(&E - Events.GetData()) && LooseState[K] != 3 && Loose[K]) E.Spread = FMath::Max(E.Spread, FVector::Dist2D(Loose[K]->GetComponentLocation(), E.At));
			E.State = 2; E.Target = -1;
		}
		else if (E.State == 2)
		{
			// (each apple picked in turn: walked to, crouched at, taken)
			const int32 Me = (int32)(&E - Events.GetData());
			if (E.Target < 0)
			{
				float Bd = MAX_flt;
				for (int32 K = 0; K < Loose.Num(); ++K)
					if (LooseEvent[K] == Me && LooseState[K] == 1 && Loose[K]) { const float D = FVector::Dist2D(Loose[K]->GetComponentLocation(), P->Pos); if (D < Bd) { Bd = D; E.Target = K; } }
				if (E.Target < 0)
				{
					bool bRolling = false;
					for (int32 K = 0; K < Loose.Num(); ++K) if (LooseEvent[K] == Me && LooseState[K] == 0) bRolling = true;
					if (!bRolling) { E.State = 3; if (Loose.IsValidIndex(E.Crate) && Loose[E.Crate]) Loose[E.Crate]->SetVisibility(false); SetFigProp(*P, TEXT("Box")); WalkFig(*P, NearExit(P->Pos), P->ClipSpeed, TEXT("CarryBoard")); P->StandClip = TEXT("Idle"); }
					return;
				}
				const FVector Ap = Loose[E.Target]->GetComponentLocation();
				WalkFig(*P, Ap - RDE24Dir(RDE24Yaw(Ap - P->Pos)) * 45.f, P->ClipSpeed, TEXT("Walk"));
				P->StandClip = TEXT("Idle"); E.Next = -1.f;
			}
			else if (FigArrived(*P))
			{
				if (E.Next < 0.f) { E.Next = T + 1.3f; P->StandClip = TEXT("Tend"); P->bFace = true; P->FaceYaw = RDE24Yaw(Loose[E.Target]->GetComponentLocation() - P->Pos); }
				else if (T >= E.Next) { Loose[E.Target]->SetVisibility(false); LooseState[E.Target] = 2; ++E.Picked; E.Target = -1; P->bFace = false; }
			}
		}
		else if (E.State == 3 && FigArrived(*P))
		{
			if (P->FadeDir == 0) FadeFig(*P, -1);
			if (!Fig(E.Figs[0])) EndEvent(E, FString::Printf(TEXT("%d of %d picked"), E.Picked, E.Things));
		}
	}
	else if (E.Kind == TEXT("drunk"))
	{
		FRDSqFig24* D = Fig(E.Figs[0]);
		if (!D) { EndEvent(E, TEXT("gone")); return; }
		if (E.State == 1)
		{
			// (between his stops: four, each swaying and singing a while)
			if (FigArrived(*D) && T - E.StateAt > 0.f)
			{
				if (E.N >= 4) { WalkFig(*D, NearExit(D->Pos), D->ClipSpeed * 0.8f, TEXT("Walk")); E.State = 2; E.StateAt = T; return; }
				if (E.Next <= 0.f)
				{
					E.Next = T + FMath::Lerp(6.f, 9.f, U01(0xE9, (uint32)E.N));
					const TArray<FString> Ls = G->EventLinesOf24(TEXT("drunk"));
					SayFig(*D, Ls.Num() ? Ls[(int32)(H(0xEA, (uint32)E.N + (uint32)Counter) % (uint32)Ls.Num())] : FString(TEXT("~ Oh, the ale was sweet and the night was long ~")), 5.f);
				}
				else if (T >= E.Next)
				{
					++E.N; E.Next = 0.f;
					WalkFig(*D, RandomFree(0xEB + (uint32)E.N + (uint32)Counter * 13u, D->Pos, 300.f, 700.f), D->ClipSpeed * 0.8f, TEXT("Walk"));
				}
			}
		}
		else if (E.State == 2 && FigArrived(*D))
		{
			if (D->FadeDir == 0) FadeFig(*D, -1);
			if (!Fig(E.Figs[0])) EndEvent(E, TEXT("staggered home"));
		}
	}
	else if (E.Kind == TEXT("stocks"))
	{
		FRDSqFig24* Pr = Fig(E.Figs[0]); FRDSqFig24* Gd = Fig(E.Figs[1]);
		if (!Pr) { if (Gd) FadeFig(*Gd, -1); EndEvent(E, TEXT("gone")); return; }
		if (E.State == 0)
		{
			if (Gd && T >= E.Next) { E.Next = T + 0.5f; WalkFig(*Gd, Pr->Pos - RDE24Dir(Pr->Yaw) * 100.f, Pr->Speed * 1.05f, TEXT("Walk")); }
			if (Gd) E.MinGap = FMath::Min(E.MinGap, FVector::Dist2D(Gd->Pos, Pr->Pos));
			if (FigArrived(*Pr))
			{
				// (the one in the pillory let go: walks off; this one locked in its place)
				if (FRDSqFig24* Old = Fig(Occupant)) { Old->StandClip = TEXT("Idle"); Old->bFace = false; WalkFig(*Old, NearExit(Old->Pos, true), Old->ClipSpeed, TEXT("Walk")); OccupantGoing = Occupant; }
				Occupant = E.Figs[0];
				Pr->Pos = OccupantSpot(); Pr->Yaw = PilloryYaw; Pr->FaceYaw = PilloryYaw; Pr->bFace = true; Pr->StandClip = TEXT("Stocks"); Pr->Tag = TEXT("pilloried");
				if (Gd) { SayFig(*Gd, TEXT("Tell it to the magistrate."), 3.f); WalkFig(*Gd, NearExit(Gd->Pos), Gd->ClipSpeed, TEXT("Walk")); }
				E.State = 1; E.StateAt = T; E.Note = TEXT("locked in the pillory");
			}
		}
		else
		{
			if (Gd && FigArrived(*Gd) && Gd->FadeDir == 0) FadeFig(*Gd, -1);
			if (!Gd || T - E.StateAt > 60.f) EndEvent(E, TEXT("the prisoner locked in"));
		}
	}
}

// ------------------------------------------------------------------------------------------------ the pillory's prisoner and the produce
void ARDSquare24::TickStocks(float Dt)
{
	ARDDungeonGenerator* G = Gen.Get();
	if (!G || !bPillory) return;
	const float Hr = G->CrowdHour24(), T = Now();
	const bool bDay = Hr >= 8.f && Hr < 19.f && RDE24On(CVarRDSpectacle24);
	// (the old prisoner let go walks off and fades)
	if (FRDSqFig24* Old = Fig(OccupantGoing)) { if (FigArrived(*Old) && Old->FadeDir == 0) FadeFig(*Old, -1); }
	else OccupantGoing = -1;
	FRDSqFig24* Oc = Fig(Occupant);
	if (!bDay)
	{
		if (Oc && Oc->FadeDir == 0) { FadeFig(*Oc, -1); UE_LOG(LogRDList24h, Log, TEXT("RDSQUARE24 %s: the pillory's prisoner let go for the night"), *CityName); }
		if (!Oc) Occupant = -1;
		return;
	}
	if (!Oc)
	{
		Occupant = -1;
		const int32 Dp = PickDef({ TEXT("Walk"), TEXT("Stocks") }, { (uint8)ERDTownRole::Refugee, (uint8)ERDTownRole::Beggar, (uint8)ERDTownRole::Townsfolk }, 0xF0 + (uint32)G->GetTownDay());
		if (Dp < 0) { Missing.AddUnique(TEXT("no body with the Stocks clip for the pillory (963 clips24)")); return; }
		const int32 Fi = MakeFig(Dp, TEXT("pilloried"), OccupantSpot(), PilloryYaw);
		if (Fi < 0) return;
		FadeFig(Figs[Fi], 1);
		Figs[Fi].StandClip = TEXT("Stocks"); Figs[Fi].bFace = true; Figs[Fi].FaceYaw = PilloryYaw;
		Occupant = Fi; Oc = &Figs[Fi];
		NextThrow = T + FMath::Lerp(4.f, 10.f, U01(0xF1, (uint32)G->GetTownDay()));
		UE_LOG(LogRDList24h, Log, TEXT("RDSQUARE24 %s: someone in the %s for the day"), *CityName, *PilloryKind.ToString());
	}
	// ---- a passer-by throws produce at the prisoner now and then (she in sight of it)
	if (T >= NextThrow && FVector::Dist2D(HerAt, PilloryAt) < 6000.f && Oc && Oc->FadeDir == 0)
	{
		NextThrow = T + FMath::Lerp(14.f, 28.f, U01(0xF2, (uint32)Throws));
		bool bBusy = false; for (const FRDSqEvent24& E : Events) if (E.Kind == TEXT("throw") && E.End < 0.f) bBusy = true;
		const int32 Dt_ = bBusy ? -1 : PickDef({ TEXT("Walk"), TEXT("Throw") }, { (uint8)ERDTownRole::Townsfolk, (uint8)ERDTownRole::Child, (uint8)ERDTownRole::Worker }, 0xF3 + (uint32)Throws);
		if (Dt_ >= 0)
		{
			const FVector Front = PilloryAt + RDE24Dir(PilloryYaw) * 650.f;
			const FVector At = RandomFree(0xF4 + (uint32)Throws, Front, 0.f, 200.f);
			const int32 Fi = MakeFig(Dt_, TEXT("thrower"), At, RDE24Yaw(PilloryAt - At));
			FadeFig(Figs[Fi], 1);
			Figs[Fi].bFace = true; Figs[Fi].FaceYaw = RDE24Yaw(OccupantSpot() - At);
			SetFigProp(Figs[Fi], TEXT("Produce24"));
			FRDSqEvent24 E; E.Kind = TEXT("throw"); E.Start = T; E.StateAt = T + 1.2f; E.Figs = { Fi }; E.At = At;
			Events.Add(E);
		}
	}
	for (FRDSqEvent24& E : Events)
	{
		if (E.Kind != TEXT("throw") || E.End >= 0.f) continue;
		FRDSqFig24* F = Fig(E.Figs[0]);
		if (!F) { EndEvent(E, TEXT("gone")); continue; }
		if (E.State == 0 && T >= E.StateAt)
		{
			// (faded in: the throw begins)
			F->StandClip = TEXT("Throw"); F->Clip = NAME_None; E.State = 1; E.StateAt = T;
		}
		else if (E.State == 1 && T - E.StateAt >= G->ThrowRelease24)
		{
			// (let go: the produce from the hand in an arc to the prisoner's head, 0.7 s)
			SetFigProp(*F, NAME_None);
			const FVector From = F->Body ? F->Body->GetSocketLocation(TEXT("hand_r")) : F->Pos + FVector(0.f, 0.f, 150.f);
			const FVector To = OccupantSpot() + RDE24Dir(PilloryYaw) * G->StocksNeck24.X + FVector(0.f, 0.f, G->StocksNeck24.Y + 12.f);
			const float Tf = 0.7f;
			if (UStaticMeshComponent* Pc = AddThing(TEXT("Produce"), From, 0.f, false, false))
			{
				Pc->SetWorldLocation(From);
				const FVector V = (To - From) / Tf + FVector(0.f, 0.f, 0.5f * 980.f * Tf);
				Loose.Add(Pc); LooseVel.Add(V); LooseState.Add(4); LooseEvent.Add(-1); LooseUntil.Add(T + Tf);
				++Throws;
			}
			E.State = 2; E.StateAt = T;
		}
		else if (E.State == 2 && T - E.StateAt > 1.2f)
		{
			const TArray<FString> Ls = G->EventLinesOf24(TEXT("stocks"));
			if (Ls.Num() && (Throws % 2) == 1) if (FRDSqFig24* O = Fig(Occupant)) SayFig(*O, Ls[(int32)(H(0xF5, (uint32)Throws) % (uint32)Ls.Num())], 3.f);
			WalkFig(*F, NearExit(F->Pos), F->ClipSpeed, TEXT("Walk")); F->bFace = false; F->StandClip = TEXT("Idle");
			E.State = 3;
		}
		else if (E.State == 3 && FigArrived(*F))
		{
			if (F->FadeDir == 0) FadeFig(*F, -1);
		}
	}
}

void ARDSquare24::TickLoose(float Dt)
{
	const float T = Now();
	for (int32 K = 0; K < Loose.Num(); ++K)
	{
		UStaticMeshComponent* C = Loose[K];
		if (!C) continue;
		const uint8 St = LooseState[K];
		if (St == 1 || St == 2 || St == 3) { if (St == 1 && T >= LooseUntil[K]) { C->SetVisibility(false); LooseState[K] = 2; } continue; }
		// (0 rolling, 4 flying at the prisoner: under gravity; a flight hits at its time and falls; a roll bounces and slows to a stop)
		FVector P = C->GetComponentLocation();
		FVector& V = LooseVel[K];
		V.Z -= 980.f * Dt;
		FVector Np = P + V * Dt;
		const float G0 = Ground(Np).Z + 4.f;
		if (St == 4 && T >= LooseUntil[K]) { ++Hits; V = FVector(V.X * 0.1f, V.Y * 0.1f, -50.f); LooseState[K] = 0; }
		if (Np.Z <= G0)
		{
			// (a bounce only off a fall: one already lying takes no bounce from this frame's gravity. At the low frame rates of a sped-up
			// clock (v24: 3x) a frame's gravity alone was over the bounce's 90 cm/s, every apple bounced for ever and none was picked)
			const bool bWasDown = P.Z <= G0 + 0.5f;
			Np.Z = G0;
			V.Z = !bWasDown && FMath::Abs(V.Z) > 90.f ? -V.Z * 0.3f : 0.f;
			V.X *= FMath::Max(0.f, 1.f - 2.5f * Dt); V.Y *= FMath::Max(0.f, 1.f - 2.5f * Dt);
			// (it stops at what stands on the square: a stand, a well, a footprint)
			if (!FreeSpot(Np, 2.f) && FreeSpot(P, 2.f)) { Np.X = P.X; Np.Y = P.Y; V.X = V.Y = 0.f; }
			if (FVector2D(V.X, V.Y).Size() < 8.f && V.Z == 0.f) { LooseState[K] = 1; LooseUntil[K] = LooseEvent[K] < 0 ? T + 15.f : 1e9f; }
		}
		const float Roll = FVector2D(V.X, V.Y).Size() * Dt / 4.f;
		C->SetWorldLocationAndRotation(Np, C->GetComponentRotation() + FRotator(FMath::RadiansToDegrees(Roll), 0.f, FMath::RadiansToDegrees(Roll) * 0.5f));
	}
}

// ------------------------------------------------------------------------------------------------ the procession
bool ARDSquare24::StartProcession(bool bForced)
{
	ARDDungeonGenerator* G = Gen.Get();
	if (!G || City == 1) return false;
	for (FRDSqEvent24& E : Events) if (E.Kind == TEXT("procession") && E.End < 0.f) { if (!bForced) return false; EndEvent(E, TEXT("another forced")); }
	FVector Door = NearExit(Mid); float DoorYaw = 0.f;
	const int32 Ch = NearestBld({ TK_Cathedral, TK_Chapel, TK_Temple, TK_Monastery }, Mid, Door, DoorYaw);
	// (across the square: its free tile farthest from the door)
	const ARDSection* S = Section.Get();
	FVector Far = Mid; float Fd = -1.f;
	for (int32 X = S->TownSquare.Min.X; X < S->TownSquare.Max.X; ++X)
		for (int32 Y = S->TownSquare.Min.Y; Y < S->TownSquare.Max.Y; ++Y)
		{
			const FVector P = S->LocalToWorld(FIntPoint(X, Y));
			const float D = FVector::Dist2D(P, Door);
			if (D > Fd && FreeSpot(P, 60.f)) { Fd = D; Far = Ground(P); }
		}
	int32 N = 6 + (int32)(H(0x9B, (uint32)G->GetTownDay()) % 5u);
	// (the list of 2026-12-07, PR 4: each walker a look of its own, the robed first: PickDef's best pool was often one def, a line of twins
	// (RDList25d.cpp))
	const TArray<int32> Defs25 = RDProcession25On() ? ProcessionDefs25(N) : TArray<int32>();
	if (Defs25.Num() > 0) N = Defs25.Num();
	FRDSqEvent24 E; E.Kind = TEXT("procession"); E.Start = Now(); E.StateAt = Now(); E.At = Far; E.Door = Door; E.bForced = bForced; E.N = N;
	for (int32 K = 0; K < N; ++K)
	{
		const int32 Df = Defs25.IsValidIndex(K) ? Defs25[K] : PickDef({ TEXT("Walk") }, { (uint8)ERDTownRole::Monk, (uint8)ERDTownRole::Priest, (uint8)ERDTownRole::Pilgrim, (uint8)ERDTownRole::Templar }, 0x9C + K);
		if (Df < 0) break;
		const int32 Fi = MakeFig(Df, K == 0 ? FName(TEXT("leader")) : FName(TEXT("walker")), Door, DoorYaw);
		Figs[Fi].Speed = 75.f;
		// (the file comes out of the door one by one: the others hidden there until their turn)
		if (K == 0) FadeFig(Figs[Fi], 1);
		else { Figs[Fi].Body->SetVisibility(false, true); Figs[Fi].Tag = TEXT("waiting"); }
		E.Figs.Add(Fi);
	}
	if (E.Figs.Num() == 0) { Missing.AddUnique(TEXT("no robed bodies for the procession")); return false; }
	WalkFig(Figs[E.Figs[0]], Far, 75.f, TEXT("Walk"));
	Trail.Reset(); Trail.Add(Door); TrailLen = 0.f;
	const int32 I = Events.Add(E);
	UE_LOG(LogRDList24h, Log, TEXT("RDSQUARE24 %s: a procession of %d from the %s (%.0f m across)%s"), *CityName, E.Figs.Num(), Ch >= 0 ? *RDTownKindName(S->TownBlds[Ch].Kind) : TEXT("square's edge"),
		FVector::Dist2D(Door, Far) / 100.f, bForced ? TEXT(", forced") : TEXT(""));
	// (the list of 2026-12-07, PR 4: out of the door from inside, kept apart, back in their own order, gone only unseen (RDList25d.cpp))
	if (RDProcession25On()) StartProcession25(Events[I], DoorYaw, Ch >= 0);
	else { ProcS25.Reset(); ProcSt25.Reset(); }
	return true;
}

void ARDSquare24::TickProcession(FRDSqEvent24& E, float Dt)
{
	ARDDungeonGenerator* G = Gen.Get();
	FRDSqFig24* L = E.Figs.Num() ? Fig(E.Figs[0]) : nullptr;
	const float T = Now();
	if (!G) return;
	if (ProcS25.Num() > 0 && ProcS25.Num() == E.Figs.Num()) { TickProcession25(E, Dt); return; }          // (the list of 2026-12-07, PR 4: RDList25d.cpp)
	if (T - E.Start > 400.f) { EndEvent(E, TEXT("out of time")); return; }
	if (L && L->FadeDir >= 0 && (Trail.Num() == 0 || FVector::Dist2D(Trail.Last(), L->Pos) > 20.f))
	{
		if (Trail.Num()) TrailLen += FVector::Dist2D(Trail.Last(), L->Pos);
		Trail.Add(L->Pos);
	}
	// (a point on the leader's way, D cm from its start)
	auto OnTrail = [&](float D) -> FVector
	{
		if (Trail.Num() == 0) return E.Door;
		if (D <= 0.f) return Trail[0];
		float Acc = 0.f;
		for (int32 K = 1; K < Trail.Num(); ++K)
		{
			const float Sg = FVector::Dist2D(Trail[K - 1], Trail[K]);
			if (Acc + Sg >= D) return FMath::Lerp(Trail[K - 1], Trail[K], (D - Acc) / FMath::Max(Sg, 1.f));
			Acc += Sg;
		}
		return Trail.Last();
	};
	// ---- the file: each 160 cm behind the one before along the leader's way, out of the door in turn
	for (int32 K = 1; K < E.Figs.Num(); ++K)
	{
		FRDSqFig24* F = Fig(E.Figs[K]);
		if (!F) continue;
		const float Want = TrailLen - K * 160.f;
		if (F->Tag == TEXT("waiting"))
		{
			if (Want > 0.f && E.State < 3) { F->Tag = TEXT("walker"); F->Body->SetVisibility(true, true); FadeFig(*F, 1); }
			else continue;
		}
		if (E.State >= 3 && FVector::Dist2D(F->Pos, E.Door) < 150.f && F->FadeDir == 0 && FVector::Dist2D(OnTrail(Want), E.Door) < 150.f) { FadeFig(*F, -1); continue; }
		const FVector To = OnTrail(FMath::Max(Want, 0.f));
		const float D = FVector::Dist2D(To, F->Pos);
		if (D > 15.f) { F->Line = { Ground(To) }; F->Speed = FMath::Clamp(D * 1.5f, 40.f, 110.f); F->MoveClip = TEXT("Walk"); }
		else F->Line.Reset();
		E.MinGap = FMath::Min(E.MinGap, K > 0 && Fig(E.Figs[K - 1]) ? FVector::Dist2D(F->Pos, Fig(E.Figs[K - 1])->Pos) : 1e9f);
	}
	if (!L) { TrailLen += 75.f * Dt; bool bAny = false; for (const int32 K : E.Figs) if (Fig(K)) bAny = true; if (!bAny) EndEvent(E, TEXT("back in the chapel")); return; }
	switch (E.State)
	{
	case 0:
		if (FigArrived(*L)) { E.State = 1; E.StateAt = T; L->StandClip = TEXT("Idle"); const TArray<FString> Ls = G->EventLinesOf24(TEXT("hymn")); if (Ls.Num()) SayFig(*L, Ls[(int32)(H(0x9D, (uint32)G->GetTownDay()) % (uint32)Ls.Num())], 8.f); }
		break;
	case 1:          // (a while across the square, then back the way they came)
		if (T - E.StateAt > 15.f) { WalkFig(*L, E.Door, 75.f, TEXT("Walk")); E.State = 3; E.StateAt = T; }
		break;
	default:
		// (home: the leader goes in; the way's end drawn on so the file walks in behind him)
		if (FigArrived(*L)) { if (L->FadeDir == 0) FadeFig(*L, -1); TrailLen += 75.f * Dt; }
		break;
	}
}

// ------------------------------------------------------------------------------------------------ the doomsayer
void ARDSquare24::TickDoom(float Dt)
{
	ARDDungeonGenerator* G = Gen.Get();
	if (!G || !G->Crowd24) return;
	const float Hr = G->CrowdHour24(), T = Now();
	if (!Preacher.IsValid())
	{
		for (ARDTownsfolk* P : G->TownPeople)
			if (IsValid(P) && P->TownRole == ERDTownRole::Preacher && FVector::Dist2D(P->GetActorLocation(), Mid) < 4000.f) { Preacher = P; break; }
		if (!Preacher.IsValid()) return;
	}
	ARDTownsfolk* P = Preacher.Get();
	const FVector Pa = P->GetActorLocation();
	const bool bOn = RDE24On(CVarRDDoom24) && Hr >= 8.f && Hr < 19.f && !P->IsSleeping() && FVector::Dist2D(Pa, Mid) < 3500.f;
	if (!bOn) { if (bDoomOn) { G->Crowd24->Release24(RDE24DoomTag); bDoomOn = false; } return; }
	bDoomOn = true;
	if (T >= NextDoomGather)
	{
		// (his listeners stay 25 to 45 s at least, gathered every 2 s: a sermon's crowd, not a passing glance; the performers' rings keep
		// RingSecs24 (v28: at the test's 6 to 10 s, and with the ways to his places slower, 3 never stood at once))
		NextDoomGather = T + 2.f;
		const FVector2D Secs(FMath::Max(G->RingSecs24.X, 25.f), FMath::Max(G->RingSecs24.Y, 45.f));
		G->Crowd24->Gather24(RDE24DoomTag, FVector(Pa.X, Pa.Y, Ground(Pa).Z), P->GetActorRotation().Yaw, 260.f, 6, Secs, false);
	}
	if (T >= NextSermon)
	{
		NextSermon = T + FMath::Lerp(12.f, 20.f, U01(0xB2, (uint32)Sermons));
		const TArray<FString> Ls = G->EventLinesOf24(TEXT("preach"));
		if (Ls.Num()) { SayAt(Pa + FVector(0.f, 0.f, 120.f), Ls[(int32)(H(0xB3, (uint32)Sermons) % (uint32)Ls.Num())], 6.f); ++Sermons; }
	}
	TArray<FVector> Where;
	if (T >= NextHeckle && G->Crowd24->Watching24(RDE24DoomTag, &Where) > 0)
	{
		NextHeckle = T + FMath::Lerp(14.f, 28.f, U01(0xB4, (uint32)Heckles));
		const TArray<FString> Ls = G->EventLinesOf24(TEXT("heckle"));
		const FString L = Ls.Num() ? Ls[(int32)(H(0xB5, (uint32)Heckles) % (uint32)Ls.Num())] : FString(TEXT("The end of the world? Again? You said that last week!"));
		SayAt(Where[(int32)(H(0xB6, (uint32)Heckles) % (uint32)Where.Num())] + FVector(0.f, 0.f, 200.f), L, 4.5f);
		++Heckles;
		UE_LOG(LogRDList24h, Log, TEXT("RDSQUARE24 %s: a heckler: \"%s\""), *CityName, *L);
	}
}

// ------------------------------------------------------------------------------------------------ tests
TArray<FString> ARDSquare24::Lines() const
{
	TArray<FString> Out;
	const ARDDungeonGenerator* G = Gen.Get();
	const float T = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	Out.Add(FString::Printf(TEXT("state|%s|%d|%.2f|%d|%d|%d|%.0f|%d|%d|%d|%d|%d"), *CityName, City, G ? G->CrowdHour24() : -1.f, bDormant ? 1 : 0, bHerInside ? 1 : 0, Current,
		NextEvent - T, Counter, Exits.Num(), FigsMade, G && G->Crowd24 ? G->Crowd24->Gathered24 : 0, G && G->Crowd24 ? G->Crowd24->Drifted24 : 0));
	Out.Add(FString::Printf(TEXT("well|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f"), WellAt.X, WellAt.Y, WellAt.Z, Mid.X, Mid.Y, Mid.Z));
	for (int32 I = 0; I < Acts.Num(); ++I)
	{
		const FRDSqAct24& A = Acts[I];
		const int32 W = G && G->Crowd24 ? G->Crowd24->Watching24(A.Ring) : 0;
		Out.Add(FString::Printf(TEXT("act|%d|%s|%.0f|%.0f|%.0f|%.0f|%d|%d|%d|%d|%d|%d|%.1f|%.1f|%d"), I, *A.Kind.ToString(), A.At.X, A.At.Y, A.At.Z, A.Yaw, A.Fig, A.bOn ? 1 : 0, A.Ring, W,
			A.Bursts, A.BurstsNoFx, A.LastZMin < 1e8f ? A.LastZMin : 0.f, A.LastZMax > -1e8f ? A.LastZMax : 0.f, A.Things.Num()));
	}
	for (const FRDSqFig24& F : Figs)
	{
		if (F.bDone || !F.Body) continue;
		const UAnimSingleNodeInstance* Si = F.Body->GetSingleNodeInstance();
		const UAnimationAsset* Pl = Si ? Si->GetAnimationAsset() : nullptr;
		const float Pos = Si ? Si->GetCurrentTime() : -1.f;
		Out.Add(FString::Printf(TEXT("fig|%d|%s|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f|%s|%.3f|%.2f|%d|%d|%s|%s|%s"), F.Id, *F.Tag.ToString(), F.Pos.X, F.Pos.Y, F.Pos.Z, F.Yaw, F.SpeedNow, F.Moved,
			Pl ? *Pl->GetName() : TEXT("-"), Pos, F.Fade, F.Line.Num(), F.Body->IsVisible() ? 1 : 0,
			F.Prop && F.Prop->GetStaticMesh() ? *F.Prop->GetStaticMesh()->GetName() : TEXT("-"), T < F.SaidUntil ? *F.Said.Replace(TEXT("|"), TEXT("/")) : TEXT(""),
			F.Def >= 0 && G && G->Townsfolk.IsValidIndex(F.Def) ? *G->Townsfolk[F.Def].Name.ToString() : F.Animal >= 0 && G && G->TownAnimals.IsValidIndex(F.Animal) ? *G->TownAnimals[F.Animal].Name.ToString() : TEXT("?")));
	}
	for (int32 I = 0; I < Events.Num(); ++I)
	{
		const FRDSqEvent24& E = Events[I];
		FString Ids; for (const int32 K : E.Figs) Ids += FString::Printf(TEXT("%s%d"), Ids.IsEmpty() ? TEXT("") : TEXT(","), Figs.IsValidIndex(K) ? Figs[K].Id : -1);
		Out.Add(FString::Printf(TEXT("event|%d|%s|%d|%.1f|%.1f|%d|%.0f|%.0f|%.0f|%d|%d|%.0f|%s|%s|%d"), I, *E.Kind.ToString(), E.State, E.Start, E.End, E.bForced ? 1 : 0,
			E.MinGap < 1e8f ? E.MinGap : -1.f, E.MaxSpeed, E.GuardMaxSpeed, E.Things, E.Picked, E.Spread, *Ids, *E.Note.Replace(TEXT("|"), TEXT("/")), E.N));
	}
	Out.Add(FString::Printf(TEXT("crier|%d|%d|%d|%s"), CrierRang, SaidToHer, BellMissing, *CrierLine.Replace(TEXT("|"), TEXT("/"))));
	Out.Add(FString::Printf(TEXT("stocks|%d|%s|%.0f|%.0f|%.0f|%.0f|%d|%d|%d"), bPillory ? 1 : 0, *PilloryKind.ToString(), PilloryAt.X, PilloryAt.Y, PilloryAt.Z, PilloryYaw,
		Figs.IsValidIndex(Occupant) && !Figs[Occupant].bDone ? Figs[Occupant].Id : -1, Throws, Hits));
	for (const UStaticMeshComponent* C : Spectacle)
		if (C) { const FVector L = C->GetComponentLocation(); Out.Add(FString::Printf(TEXT("piece|%s|%.0f|%.0f|%.0f|%.0f"), C->GetStaticMesh() ? *C->GetStaticMesh()->GetName() : TEXT("-"), L.X, L.Y, L.Z, C->GetComponentRotation().Yaw)); }
	for (int32 K = 0; K < Loose.Num(); ++K)
		if (const UStaticMeshComponent* C = Loose[K])
		{
			const FVector L = C->GetComponentLocation();
			Out.Add(FString::Printf(TEXT("thing|%d|%s|%d|%d|%.0f|%.0f|%.0f|%d"), K, C->GetStaticMesh() ? *C->GetStaticMesh()->GetName() : TEXT("-"), LooseState[K], LooseEvent[K], L.X, L.Y, L.Z, C->IsVisible() ? 1 : 0));
		}
	{
		// (the doomsayer: found, on, his ring standing, sermons, heckles; where he stands and how far from the square's middle; the crowd's
		// calls that found no ring place and ways refused)
		const ARDTownsfolk* Pr = Preacher.Get();
		const FVector Pa = Pr ? Pr->GetActorLocation() : FVector::ZeroVector;
		Out.Add(FString::Printf(TEXT("doom|%d|%d|%d|%d|%d|%.0f|%.0f|%.0f|%d|%d"), Pr ? 1 : 0, bDoomOn ? 1 : 0, G && G->Crowd24 ? G->Crowd24->Watching24(RDE24DoomTag) : 0, Sermons, Heckles,
			Pa.X, Pa.Y, Pr ? FVector::Dist2D(Pa, Mid) : -1.f, G && G->Crowd24 ? G->Crowd24->RingNone24 : -1, G && G->Crowd24 ? G->Crowd24->RingNoWay24 : -1));
	}
	Out.Add(FString::Printf(TEXT("procession|%d|%.0f|%.0f"), ProcessionDay, TrailLen, Trail.Num() ? FVector::Dist2D(Trail[0], Trail.Last()) : 0.f));
	for (const FString& M : Missing) Out.Add(FString::Printf(TEXT("missing|%s"), *M));
	return Out;
}
