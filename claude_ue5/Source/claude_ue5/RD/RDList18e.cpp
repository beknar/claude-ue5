// The user's list of 2026-11-27 (docs/improvements18.txt; the plan docs/improvements18_plan.md), its sixth phase: "the item locations in the
// wilderness that are under tents always look the same. Have at least 20 designs for these (tents, wrecked house, etc.)".
//   - The designs (SourceArt/wilderness/tents18.json, 951 tents -> TentDesigns18): each a ruin kind's parts in the layout language of
//     RDWildRuin12.cpp (LayWildParts), the biomes it stands in, the points of interest it lays for (abandoned_camp, bandit_cache), the point
//     its pile lies at in its own frame (+X its front, the spot's yaw) and whether that point is under cover.
//   - SpawnWildPoi still makes its old props loop's draws from the spot's stream, in the same order, laying nothing (TentDry18), so the
//     things rolled after it are the same; the design is laid from a stream of its own (a hash of the spot's id) and the pile placed at its
//     point. rd.Tents18 0 lays the old tent.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "RD/RDMistward.h"
#include "RD/RDGameInstance.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "NiagaraComponent.h"
#include "HAL/IConsoleManager.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList18e, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDTents18(TEXT("rd.Tents18"), 1, TEXT("The wilds' tent spots in twenty designs (1), or the one tent of before (0); a chunk laid after the change"));
	/** RDWildPoi.cpp's key of a spot used for good (its pile's WildKey) */
	int64 RDT18UsedKey(int32 Id) { return -((int64)Id + 2); }
	bool RDT18Wanted(const FName& Poi) { return Poi == TEXT("abandoned_camp") || Poi == TEXT("bandit_cache"); }
}

bool RDTents18On() { return CVarRDTents18.GetValueOnGameThread() != 0; }

int32 ARDDungeonGenerator::TentDesignFor18(const FRDWildPlace& P) const
{
	// (a design of the spot's kind and biome by the designs' weights, from a hash of its id; -1 the old tent)
	if (!Wild || !RDTents18On() || TentDesigns18.Num() == 0 || !WildPoiKinds.IsValidIndex(P.Poi)) return -1;
	const FName Kn = WildPoiKinds[P.Poi].Name;
	if (!RDT18Wanted(Kn)) return -1;
	// (the world's own spots only (ids under 2^29): a camp the encounter director or a story lays 45 to 70 m before her is checked for water,
	// lava and walls alone, and keeps the old small tent (PR #151's review: a wrecked house across a road, a clearing in view))
	if (P.Id >= (1 << 29)) return -1;
	if (TentDesigns18.IsValidIndex(TentDesignTest18)) return TentDesignTest18;
	const FString Bn = Wild->Biomes.IsValidIndex(P.Biome) ? Wild->Biomes[P.Biome].Name : FString();
	TArray<float> W; W.SetNumZeroed(TentDesigns18.Num());
	float Sum = 0.f;
	for (int32 I = 0; I < TentDesigns18.Num(); ++I)
	{
		const FRDTentDesign18& D = TentDesigns18[I];
		if (D.Parts.Num() == 0 || (D.Pois.Num() > 0 && !D.Pois.Contains(Kn))) continue;
		if (!D.Biomes.Contains(TEXT("*")) && !D.Biomes.Contains(Bn)) continue;
		W[I] = FMath::Max(D.Weight, 0.f); Sum += W[I];
	}
	if (Sum <= 0.f) return -1;
	float Pick = (FRDWildWorld::Hash(P.Id, 0x7E18, Wild->Seed) & 0xFFFFFF) / float(0x1000000) * Sum;
	for (int32 I = 0; I < W.Num(); ++I) { if (W[I] <= 0.f) continue; if (Pick < W[I]) return I; Pick -= W[I]; }
	for (int32 I = W.Num() - 1; I >= 0; --I) if (W[I] > 0.f) return I;
	return -1;
}

void ARDDungeonGenerator::TentDry18(const FString& Prefix, FRandomStream& R) const
{
	// (the draw LayWildPiece makes for its mesh, against the same count, laying nothing: the things rolled after the loop stay the same)
	TArray<UStaticMesh*> Ms; WildPiecesOf(Prefix, Ms);
	if (Ms.Num() > 0) R.RandRange(0, Ms.Num() - 1);
}

FVector ARDDungeonGenerator::LayTent18(ARDWildChunk* C, const FRDWildPlace& P, int32 Di)
{
	const FRDTentDesign18& D = TentDesigns18[Di];
	FRandomStream R((int32)FRDWildWorld::Hash(P.Id, 0x7E19, Wild ? Wild->Seed : 0));
	// (a spot laid again before its chunk went: its first pieces taken away with its record (PR #151's review: they were orphaned))
	for (const FRuinLaid& X : WildTentsLaid18)
		if (X.Id == P.Id)
		{
			extern void RDDestroyPiece29(UActorComponent*);          // (the list of 2026-12-17, PR 3's review: a piece with its hidden box)
			for (const TWeakObjectPtr<UPrimitiveComponent>& Cp : X.Comps) if (Cp.IsValid()) RDDestroyPiece29(Cp.Get());
			for (const TWeakObjectPtr<UNiagaraComponent>& Fx : X.Fx) if (Fx.IsValid()) Fx->DestroyComponent();
		}
	FRuinLaid Rec; Rec.Id = P.Id; Rec.Kind = Di; Rec.Yaw = P.Yaw; Rec.At = P.At; Rec.Name = P.Name;
	LayWildParts(C, P, D, P.At, P.At, P.Yaw, R, (12LL << 40), Rec);
	WildTentsLaid18.RemoveAll([&](const FRuinLaid& X) { return X.Id == P.Id || !X.Comps.ContainsByPredicate([](const TWeakObjectPtr<UPrimitiveComponent>& Cp) { return Cp.IsValid(); }); });
	WildTentsLaid18.Add(Rec);
	// (the pile: the design's point turned by the spot's yaw, on the ground (and what the parts raised there) + 40 cm + its z)
	const FVector2D Off(FRotator(0.f, P.Yaw, 0.f).RotateVector(FVector(D.Pile.X, D.Pile.Y, 0.0)));
	const FVector2D Xy = P.At + Off;
	FVector At(Xy.X * 100.0, Xy.Y * 100.0, 0.0);
	At.Z = WildPartsGroundZ(At) + 40.f + D.Pile.Z * 100.f;
	++WildTents18;
	UE_LOG(LogRDList18e, Verbose, TEXT("RDTENT18 %d %s: %d pieces"), P.Id, *D.Name.ToString(), Rec.Pieces);
	return At;
}

TArray<FString> ARDDungeonGenerator::GetTents18() const
{
	// (tests: "<spot id>|<design index>|<design id>|<x m>|<y m>|<yaw>|<pieces>|<pile x>|<pile y>|<pile z cm>|<covered>" a laid spot)
	TArray<FString> Out;
	for (const FRuinLaid& X : WildTentsLaid18)
	{
		if (!TentDesigns18.IsValidIndex(X.Kind)) continue;
		const FRDTentDesign18& D = TentDesigns18[X.Kind];
		const FVector2D Off(FRotator(0.f, X.Yaw, 0.f).RotateVector(FVector(D.Pile.X, D.Pile.Y, 0.0)));
		int32 Live = 0; for (const TWeakObjectPtr<UPrimitiveComponent>& Cp : X.Comps) if (Cp.IsValid()) ++Live;
		Out.Add(FString::Printf(TEXT("%d|%d|%s|%.1f|%.1f|%.1f|%d|%.2f|%.2f|%.0f|%d"), X.Id, X.Kind, *D.Name.ToString(), X.At.X, X.At.Y, X.Yaw, Live,
			X.At.X + Off.X, X.At.Y + Off.Y, D.Pile.Z * 100.f, D.bCovered ? 1 : 0));
	}
	return Out;
}

TArray<FString> ARDDungeonGenerator::TentSpotsIn18(float Xm, float Ym, float HalfM) const
{
	// (tests: every abandoned camp and guarded cache of the world in a square: "<id>|<kind>|<x m>|<y m>|<biome>|<design index or -1>|<yaw>")
	TArray<FString> Out;
	if (!Wild) return Out;
	const FIntPoint A = Wild->PoiCellOf(Xm - HalfM, Ym - HalfM), B = Wild->PoiCellOf(Xm + HalfM, Ym + HalfM);
	TArray<FRDWildPlace> Ps;
	for (int32 I = A.X; I <= B.X; ++I)
		for (int32 J = A.Y; J <= B.Y; ++J)
		{
			Ps.Reset(); Wild->PoisIn(FIntPoint(I, J), Ps);
			for (const FRDWildPlace& P : Ps)
			{
				if (!WildPoiKinds.IsValidIndex(P.Poi) || !RDT18Wanted(WildPoiKinds[P.Poi].Name)) continue;
				const FString Bn = Wild->Biomes.IsValidIndex(P.Biome) ? Wild->Biomes[P.Biome].Name : FString();
				Out.Add(FString::Printf(TEXT("%d|%s|%.1f|%.1f|%s|%d|%.2f"), P.Id, *WildPoiKinds[P.Poi].Name.ToString(), P.At.X, P.At.Y, *Bn, TentDesignFor18(P), P.Yaw));
			}
		}
	return Out;
}

TArray<FString> ARDDungeonGenerator::TentLoot18(int32 Id) const
{
	// (tests: the things in the laid pile of the spot with this id (its WildKey), "" each when none lies there)
	TArray<FString> Out;
	for (const TObjectPtr<ARDLootPile>& Lp : LootPiles)
		if (IsValid(Lp) && Lp->WildKey == RDT18UsedKey(Id))
		{
			for (const FName& T : Lp->Things) Out.Add(T.ToString());
			Out.Add(FString::Printf(TEXT("@%.0f|%.0f|%.0f"), Lp->GetActorLocation().X, Lp->GetActorLocation().Y, Lp->GetActorLocation().Z));
		}
	return Out;
}

FString ARDDungeonGenerator::LayTentTest18(int32 Di, float Xm, float Ym, float Yaw)
{
	// (tests: a spot of design Di laid at a point (its id the test's own, its pile of one Bread), as a chunk lays it; "" if it could not)
	if (!Wild || !TentDesigns18.IsValidIndex(Di)) return FString();
	ARDWildChunk* C = WildChunkAtCm(FVector2D(Xm * 100.0, Ym * 100.0));
	if (!C) return FString();
	FRDWildPlace P; P.Id = 0x3FFFFF00 + Di; P.At = FVector2D(Xm, Ym); P.Yaw = Yaw; P.Kind = TEXT("abandoned_camp"); P.Name = TEXT("Test tent");
	P.Poi = WildPoiKinds.IndexOfByPredicate([](const FRDWildPoiKind& K) { return K.Name == TEXT("abandoned_camp"); });
	const FVector At = LayTent18(C, P, Di);
	TArray<FName> Got; Got.Add(FName(TEXT("Bread")));
	TArray<float> Wr; Wr.Init(-1.f, 1);
	ARDLootPile* Lp = DropLoot(At, Got, Wr);
	if (!Lp) return FString();          // (no pile, nothing to measure (PR #151's review))
	Lp->bHers = false; Lp->bHarvest = false; Lp->WildKey = RDT18UsedKey(P.Id); C->Props.Add(Lp);
	return FString::Printf(TEXT("%d|%.0f|%.0f|%.0f"), P.Id, At.X, At.Y, At.Z);
}

void ARDDungeonGenerator::ClearTentTest18()
{
	// (the test's spots taken away: their pieces and piles, their "used" keys out of the game's kept list (PR #151's review: they went into
	// the autosaves), the chunks' lists of what is gone pruned; what a design's clearing took out of the plants stays out)
	URDGameInstance* GI = URDGameInstance::Of(this);
	for (int32 I = WildTentsLaid18.Num() - 1; I >= 0; --I)
	{
		const FRuinLaid& X = WildTentsLaid18[I];
		if (X.Id < 0x3FFFFF00) continue;
		if (GI) GI->WildKilled.Remove(RDT18UsedKey(X.Id));
		if (ARDWildChunk* C = WildChunkAtCm(FVector2D(X.At.X * 100.0, X.At.Y * 100.0)))
		{
			C->PlaceProps.RemoveAll([](const TObjectPtr<UStaticMeshComponent>& Pc) { return !IsValid(Pc) || Pc->IsBeingDestroyed(); });
			C->Props.RemoveAll([&](const TObjectPtr<AActor>& A) { const ARDLootPile* Lp = Cast<ARDLootPile>(A.Get()); return !IsValid(A) || (Lp && Lp->WildKey == RDT18UsedKey(X.Id)); });
		}
		extern void RDDestroyPiece29(UActorComponent*);          // (the list of 2026-12-17, PR 3's review: a piece with its hidden box)
		for (const TWeakObjectPtr<UPrimitiveComponent>& Cp : X.Comps) if (Cp.IsValid()) RDDestroyPiece29(Cp.Get());
		for (const TWeakObjectPtr<UNiagaraComponent>& Fx : X.Fx) if (Fx.IsValid()) Fx->DestroyComponent();
		for (const TObjectPtr<ARDLootPile>& Lp : LootPiles) if (IsValid(Lp) && Lp->WildKey == RDT18UsedKey(X.Id)) Lp->Destroy();
		WildTentsLaid18.RemoveAt(I);
	}
	LootPiles.RemoveAll([](const TObjectPtr<ARDLootPile>& Lp) { return !IsValid(Lp); });
}

FString ARDDungeonGenerator::TentCover18(int32 Id) const
{
	// (tests: whether a trace down onto the spot's pile (from 8 m over it to 20 cm over it) meets one of its design's own pieces, against
	// each piece itself (complex: a canvas laid to be seen through ignores every channel); from above, because a canopy's faces are one-sided
	// and a complex trace from under it passes through their backs (t18a: the marquee's canopy over its pile read "not covered"):
	// "<1|0>|<the piece's mesh>|<its height over the pile cm>")
	const FRuinLaid* X = WildTentsLaid18.FindByPredicate([&](const FRuinLaid& R) { return R.Id == Id; });
	if (!X || !TentDesigns18.IsValidIndex(X->Kind)) return TEXT("-");
	const FRDTentDesign18& D = TentDesigns18[X->Kind];
	const FVector2D Xy = X->At + FVector2D(FRotator(0.f, X->Yaw, 0.f).RotateVector(FVector(D.Pile.X, D.Pile.Y, 0.0)));
	FVector At(Xy.X * 100.0, Xy.Y * 100.0, 0.0);
	At.Z = WildGroundZ(At) + 40.f + D.Pile.Z * 100.f;
	float Best = 1e9f; FString Name = TEXT("-");
	for (const TWeakObjectPtr<UPrimitiveComponent>& Cp : X->Comps)
	{
		if (!Cp.IsValid()) continue;
		FHitResult H;
		FCollisionQueryParams Q(NAME_None, true);
		// (and from under it, for a roof met only from inside: t18b: the cave's mouth over its pile, its rock's top elsewhere)
		const bool bDown = Cp->LineTraceComponent(H, At + FVector(0, 0, 800), At + FVector(0, 0, 20), Q);
		FHitResult Hu;
		const bool bUp = !bDown && Cp->LineTraceComponent(Hu, At + FVector(0, 0, 20), At + FVector(0, 0, 800), Q);
		const float Over = bDown ? 780.f - H.Distance : bUp ? Hu.Distance : 1e9f;
		if ((bDown || bUp) && Over < Best)
		{
			Best = Over;
			const UStaticMeshComponent* Sm = Cast<UStaticMeshComponent>(Cp.Get());
			Name = Sm && Sm->GetStaticMesh() ? Sm->GetStaticMesh()->GetName() : Cp->GetName();
		}
	}
	return Best < 1e8f ? FString::Printf(TEXT("1|%s|%.0f"), *Name, Best + 20.f) : TEXT("0|-|0");
}