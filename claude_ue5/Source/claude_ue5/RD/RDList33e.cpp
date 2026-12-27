// The user's list of 2026-12-26 (docs/improvements33.txt; the plan docs/improvements33_plan.md), PR 6: the raiders' forts and the scavengers' camps.
//   "both raiders forts and scavengers camps need to be 5x as large with accompanying buildings and inhabitants."
//   - A big fort and a big camp are rows of their own among the scenery's kinds (986 forts, SourceArt/list33/forts33_places.json), with no weight, so no cell
//     draws one: a cell that draws list 32's small one takes the big one where the cell has room for it (FRDWildWorld::BigSpot33: level enough over 27 m, off
//     water, roads, fields and lava, farther from every other place), else the small one stays. No cell's kind changes, so no save's world does.
//   - Its pieces are the kit's (Kit33: "<piece>|x|y|yaw|z|far", metres and degrees in the place's frame), laid as a village's: doors, lights, smoke, and a home
//     with its room furnished. A broad piece stands on the highest ground under it.
//   - The fort's raiders stand at posts (Posts33: "<kind>|x|y|z|yaw|hold|name|health"): on its walk, its towers and its yard; those who hold do not leave them.
//   - The camp's homes have households (RDList15g.cpp) with a round of work by day at the camp's places (Spots33) and a bed by night, two guards at its gate.
//   - rd.Forts33 (read as the wilds' world is made; 0: list 32's small ones).
#include "RD/RDDungeonGenerator.h"
#include "RD/RDMonster.h"
#include "RD/RDTown.h"
#include "RD/RDWild.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList33e, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDForts33(TEXT("rd.Forts33"), 1, TEXT("1: the wasteland's raiders' forts and scavengers' camps five times as large, with buildings and people; 0: the small ones (read as the wilds' world is made)"));
	TArray<FString> RDL33eFields(const FString& L) { TArray<FString> F; L.ParseIntoArray(F, TEXT("|"), false); return F; }
	float RDL33eNum(const TArray<FString>& F, int32 I, float Or = 0.f) { return F.IsValidIndex(I) && !F[I].IsEmpty() ? FCString::Atof(*F[I]) : Or; }
}

int32 RDForts33Switch() { return CVarRDForts33.GetValueOnGameThread(); }

// ================================================================================================ the spot
bool FRDWildWorld::BigSpot33(const FRDWildSceneryKind& K, FIntPoint Cell, int32 Land, TFunctionRef<bool(const FVector2D&, double)> Clear, FVector2D& At, FRDWSample& S) const
{
	const double X0 = Xs + Cell.X * SceneryCellM, Y0 = Yw + Cell.Y * SceneryCellM, Edge = 60.0, R = FMath::Max(K.BigR33, 10.f);
	const FString Bn = BiomeName(Land);
	auto Open = [&](const FRDWSample& Q) { return Q.WaterKind == 0 && Q.H >= 2.f && Q.Lava <= 0.1f && Q.Field <= 0.1f && Q.FarmKind != 4 && Q.Road <= 0.05f; };
	float Best = FMath::Max(K.BigRise33, 0.5f) * BigRiseX33; bool bGot = false;
	auto Why = [&](int32 I) { if (BigWhy33.IsValidIndex(I)) ++BigWhy33[I]; };
	for (int32 T = 0; T < BigTries33; ++T)
	{
		const FVector2D C(X0 + Edge + Rand01(Cell.X, Cell.Y, Seed + 3306u + T * 41u) * (SceneryCellM - 2.0 * Edge), Y0 + Edge + Rand01(Cell.X, Cell.Y, Seed + 3307u + T * 41u) * (SceneryCellM - 2.0 * Edge));
		FRDWSample Sc; Sample(C.X, C.Y, Sc, false);
		if (!Open(Sc) || BiomeName(Sc.Biome) != Bn) { Why(0); continue; }
		{ double Dt; NearestTown(C.X, C.Y, Dt); if (Dt < 1000.0) { Why(1); continue; } }
		float Lo = Sc.H, Hi = Sc.H; bool bOk = true;
		for (int32 Ri = 0; Ri < 3 && bOk; ++Ri)
			for (int32 A = 0; A < 12 && bOk; ++A)
			{
				const double Ang = (A + 0.5 * (Ri & 1)) * PI / 6.0, Rr = R * (Ri + 1) / 3.0;
				FRDWSample Q; Sample(C.X + FMath::Cos(Ang) * Rr, C.Y + FMath::Sin(Ang) * Rr, Q, false);
				Lo = FMath::Min(Lo, Q.H); Hi = FMath::Max(Hi, Q.H);
				bOk = Open(Q) && Hi - Lo < Best;
			}
		if (!bOk) { Why(2); continue; }
		if (QuestPlaces.ContainsByPredicate([&](const FRDWildPlace& Q) { return FVector2D::Distance(Q.At, C) < 180.0; }) || !Clear(C, BigClear33)) { Why(3); continue; }
		// (the levellest; one that falls less than a metre is taken at once)
		Best = Hi - Lo; At = C; S = Sc; bGot = true; Why(4);
		if (Best < 1.f) break;
	}
	return bGot;
}

// ================================================================================================ its pieces
const FRDVillagePiece32* ARDDungeonGenerator::KitPiece33(const FString& Id) const
{
	return KitPieces33.FindByPredicate([&](const FRDVillagePiece32& P) { return P.Mesh && P.Id.ToString() == Id; });
}

UStaticMeshComponent* ARDDungeonGenerator::LayKit33(ARDWildChunk* C, const FString& Id, const FVector2D& At, float Yaw, float Z, bool bFar)
{
	const FRDVillagePiece32* Pc = KitPiece33(Id);
	if (!Pc || !C) { UE_LOG(LogRDList33e, Warning, TEXT("RDFORT33 no piece %s (986 forts)"), *Id); return nullptr; }
	// (a broad piece on the highest ground under it: its foundations go on down 70 cm; a home finds its own height, FitWildHouse)
	const FBox B = Pc->Mesh->GetBoundingBox(); float Up = 0.f;
	if (FMath::Max(B.GetSize().X, B.GetSize().Y) > 250.f && !WildHouses.ContainsByPredicate([&](const FRDWildHouse& H) { return H.Mesh == Pc->Mesh; }))
	{
		const float Mid = WildGroundZ(FVector(At.X * 100.0, At.Y * 100.0, 0.0)); const FRotator Rt(0.f, Yaw, 0.f);
		for (int32 I = 0; I <= 4; ++I) for (int32 J = 0; J <= 4; ++J)
		{
			const FVector O = Rt.RotateVector(FVector(FMath::Lerp(B.Min.X, B.Max.X, I / 4.0), FMath::Lerp(B.Min.Y, B.Max.Y, J / 4.0), 0.0));
			Up = FMath::Max(Up, WildGroundZ(FVector(At.X * 100.0 + O.X, At.Y * 100.0 + O.Y, 0.0)) - Mid);
		}
		Up = FMath::Min(Up, 60.f);
	}
	return LayPiece32(C, *Pc, At, Yaw, Z * 100.f + Up, bFar);
}

void ARDDungeonGenerator::LayFort33(ARDWildChunk* C, const FRDWildPlace& P, const FRDWildSceneryKind& K, FRuinLaid& Rec)
{
	Forts33.RemoveAll([&](const FFort33& F) { return F.Id == P.Id || !F.Chunk.IsValid(); });
	FFort33 F; F.Id = P.Id; F.Kind = P.Scenery; F.At = P.At; F.Yaw = P.Yaw; F.Chunk = C; F.Homes0 = C->Houses.Num();
	const FRotator Fr(0.f, P.Yaw, 0.f);
	for (const FString& L : K.Kit33)
	{
		const TArray<FString> Q = RDL33eFields(L); if (Q.Num() < 4) continue;
		const FVector2D At = P.At + FVector2D(Fr.RotateVector(FVector(RDL33eNum(Q, 1), RDL33eNum(Q, 2), 0.0)));
		UStaticMeshComponent* Sm = LayKit33(C, Q[0], At, P.Yaw + RDL33eNum(Q, 3), RDL33eNum(Q, 4), RDL33eNum(Q, 5) > 0.5f);
		if (!Sm) { F.Missing.Add(Q[0]); continue; }
		Sm->ComponentTags.Add(TEXT("RDFort33"));
		F.Comps.Add(Sm); Rec.Comps.Add(Sm); ++Rec.Pieces;
	}
	const FVector2D Gate = P.At + FVector2D(Fr.RotateVector(FVector(K.BigR33 + 2.0, 0.0, 0.0)));
	F.Out = FVector(Gate.X * 100.0, Gate.Y * 100.0, WildGroundZ(FVector(Gate.X * 100.0, Gate.Y * 100.0, 0.0)));
	F.R = K.BigR33;
	// (its households, laid one a frame once every piece stands; its places of work before them)
	if (K.Homes33 > 0 && bVillageFolk15)
	{
		LayCampWork33(C, P, K, C->Houses.Num() - F.Homes0);
		for (int32 H = F.Homes0, N = 0; H < C->Houses.Num() && N < K.Homes33; ++H, ++N) VillageHouseQueue15.Add({ C, P, N, C->Houses[H].RoomC15 });
	}
	UE_LOG(LogRDList33e, Log, TEXT("RDFORT33 %s (%s) at (%.0f, %.0f): %d pieces, %d homes, %d posts, missing [%s]"), *P.Name, *K.Name.ToString(), P.At.X, P.At.Y, F.Comps.Num(), C->Houses.Num() - F.Homes0, K.Posts33.Num(), *FString::Join(F.Missing, TEXT(", ")));
	Forts33.Add(F);
}

// ================================================================================================ the raiders' posts
bool ARDDungeonGenerator::FortPost33(const FRDWildPlace& P, int32 I, FFortPost33& Out) const
{
	if (P.Scenery < 0 || !WildSceneryKinds.IsValidIndex(P.Scenery)) return false;
	const FRDWildSceneryKind& K = WildSceneryKinds[P.Scenery];
	if (!K.Posts33.IsValidIndex(I)) return false;
	const TArray<FString> F = RDL33eFields(K.Posts33[I]); if (F.Num() < 5) return false;
	Out.Def = Monsters.IndexOfByPredicate([&](const FRDMonsterDef& D) { return D.Mesh && D.Name.ToString().StartsWith(F[0]); });
	if (Out.Def < 0) { UE_LOG(LogRDList33e, Warning, TEXT("RDFORT33 no monster %s"), *F[0]); return false; }
	const FVector2D At = P.At + FVector2D(FRotator(0.f, P.Yaw, 0.f).RotateVector(FVector(RDL33eNum(F, 1), RDL33eNum(F, 2), 0.0)));
	const float Up = RDL33eNum(F, 3) * 100.f; FVector W(At.X * 100.0, At.Y * 100.0, 0.0); W.Z = WildGroundZ(W);
	// (what it stands on there: the walk's planks, a tower's floor, else the ground; the pieces are of the movable kind: asked for the static alone it fell through them)
	FCollisionObjectQueryParams On(ECC_WorldStatic); On.AddObjectTypesToQuery(ECC_WorldDynamic);
	FHitResult H; const FVector A = W + FVector(0, 0, Up + 130.f), B = W + FVector(0, 0, FMath::Min(Up - 250.f, -50.f));
	Out.At = GetWorld()->LineTraceSingleByObjectType(H, A, B, On, FCollisionQueryParams(SCENE_QUERY_STAT(RDFortPost33), false)) && !H.bStartPenetrating ? H.ImpactPoint : W;
	Out.Yaw = P.Yaw + RDL33eNum(F, 4); Out.bHold = RDL33eNum(F, 5) > 0.5f; Out.Named = F.IsValidIndex(6) ? F[6] : FString(); Out.Health = RDL33eNum(F, 7, 1.f);
	return true;
}

void ARDMonster::TakePost33(const FVector2D& Mid, const FVector& Exit, float Rm, bool bHold)
{
	// (the fort's own: they walk its yard and go out by its gate, as a hidden lair's by its opening)
	HomeAt = FVector(Mid.X * 100.0, Mid.Y * 100.0, GetActorLocation().Z);
	CoverR = Rm * 60.f; CoverOutR = Rm * 100.f; CoverExit = Exit + FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	if (!bHold) return;
	// (one at a post keeps it: it turns and shoots, and goes nowhere: neither after her nor for cover)
	bHold33 = true; Gun32.bCover = false; HomeAt = GetActorLocation(); CoverR = CoverOutR = 0.f; CoverExit = FVector::ZeroVector;
	GetCharacterMovement()->MaxAcceleration = 0.f;
}

// ================================================================================================ the camp's people
bool ARDDungeonGenerator::IsWasteFolk33(const FRDWildPlace& P) const
{
	return P.Style32 == 4 || (P.Scenery >= 0 && WildSceneryKinds.IsValidIndex(P.Scenery) && WildSceneryKinds[P.Scenery].Homes33 > 0);
}

void ARDDungeonGenerator::WasteBodies33(TArray<int32>& Men, TArray<int32>& Women, TArray<int32>& Kids) const
{
	Men.Reset(); Women.Reset(); Kids.Reset();
	for (int32 I = 0; I < Townsfolk.Num(); ++I)
	{
		if (!Townsfolk[I].Mesh) continue;
		const FString N = Townsfolk[I].Name.ToString();
		if (N.StartsWith(TEXT("Waste33Man"))) Men.Add(I); else if (N.StartsWith(TEXT("Waste33Woman"))) Women.Add(I); else if (N.StartsWith(TEXT("Waste33Child"))) Kids.Add(I);
	}
}

void ARDDungeonGenerator::MakeCampGuard33(ARDTownsfolk* T, const FRDWildPlace& P, int32 I)
{
	// (as a village's militiaman (RDList22f.cpp), with no palisade of its own: straight at what comes near its gate, and back to its post)
	const float R = WildSceneryKinds.IsValidIndex(P.Scenery) ? FMath::Max(WildSceneryKinds[P.Scenery].BigR33, 13.f) : 13.f;
	T->bMilitia22 = true; T->Militia22Mid = P.At * 100.0; T->Militia22Ring = R * 100.f; T->Militia22Slot = I & 1; T->Militia22Gate = 0; T->Militia22Village = P.Id;
	WildMilitia22.Add(T);
	if (!T->IsWildDead14()) { T->WildHealth14 = T->GetWildHealth14() * 3.f; T->MilitiaArms22(); }
}

void ARDDungeonGenerator::LayCampWork33(ARDWildChunk* C, const FRDWildPlace& P, const FRDWildSceneryKind& K, int32 Homes)
{
	// (its places of work by its data ("<kind>|x|y|yaw", the villages' kinds: RDList22g.cpp), so its people go round them by day as a village's do)
	extern int32 RDVillageJob33(const FString&);
	FVillage22& V = Villages22.Add(P.Id, FVillage22());
	V.Name = P.Name; V.Mid = P.At; V.Chunk = C; V.Houses = Homes; V.SmithHouse = Homes > 1 ? 1 : -1; V.ElderHouse = Homes > 2 ? 2 : -1;
	const FRotator Fr(0.f, P.Yaw, 0.f);
	for (const FString& L : K.Spots33)
	{
		const TArray<FString> F = RDL33eFields(L); const int32 Kd = F.Num() >= 4 ? RDVillageJob33(F[0]) : -1;
		if (Kd < 0) { UE_LOG(LogRDList33e, Warning, TEXT("RDFORT33 %s: no work '%s'"), *P.Name, *L); continue; }
		const FVector2D At = P.At + FVector2D(Fr.RotateVector(FVector(RDL33eNum(F, 1), RDL33eNum(F, 2), 0.0)));
		FVillageSpot22 S; S.Kind = (uint8)Kd; S.Yaw = P.Yaw + RDL33eNum(F, 3); S.At = FVector(At.X * 100.0, At.Y * 100.0, WildGroundZ(FVector(At.X * 100.0, At.Y * 100.0, 0.0)));
		V.Spots.Add(S);
	}
}

const FRDPiece* ARDDungeonGenerator::WastePiece33(bool bWaste, FName Name) const
{
	const FRDPiece* Q = bWaste ? Piece(FName(*(TEXT("W33.") + Name.ToString()))) : nullptr;
	return Q && Q->Mesh ? Q : Piece(Name);
}
TArray<FString> ARDDungeonGenerator::GetForts33() const
{
	// "id|kind|x|y|yaw|radius|pieces standing|pieces missing|homes|out x|out y" (metres, cm for out), for the tests
	TArray<FString> Out;
	for (const FFort33& F : Forts33)
	{
		if (!F.Chunk.IsValid()) continue;
		int32 N = 0; for (const TWeakObjectPtr<UPrimitiveComponent>& C : F.Comps) N += C.IsValid() ? 1 : 0;
		int32 Hs = 0; for (const ARDWildChunk::FHouse& H : F.Chunk->Houses) if (FVector2D::Distance(FVector2D(H.C) / 100.0, F.At) < F.R) ++Hs;
		Out.Add(FString::Printf(TEXT("%d|%s|%.1f|%.1f|%.1f|%.0f|%d|%d|%d|%.0f|%.0f"), F.Id, WildSceneryKinds.IsValidIndex(F.Kind) ? *WildSceneryKinds[F.Kind].Name.ToString() : TEXT("?"), F.At.X, F.At.Y, F.Yaw, F.R, N, F.Missing.Num(), Hs, F.Out.X, F.Out.Y));
	}
	return Out;
}
