// The user's list of 2026-12-25, PR 13 to 16 (docs/improvements32_plan.md): the wilds' villages of three kinds, each after a city: a forge village
// after Ashenreach (giant forges, chimneys, clankers), a holy one after Vel Morrath (a temple in white marble and gold, a bell tower), an arcane one
// after Kethrys Spire (a hall, spires, rune stones, creatures of light). Which village is of which kind: FRDWildWorld::VillageStyle32 (RDList32a.cpp).
//   - Its pieces are data (VillagePieces32: 985 villages, SourceArt/list32/villages32.json, the kits of blender_numpy/village32.py). A kind whose
//     pieces are not on the level is laid as an old village.
//   - Its square paved, the kind's fountain or rune circle in its middle, its well, wagon, lamps and benches where the villagers' rounds look for
//     them; its houses on their pads through FitWildHouse, so each has its room, its household and Closed Structures' rules; its one or two
//     landmarks on the pads kept for them (FRDWPad::Kind 2), a paved path to each where no house is in the way; its wall and gate
//     (LayPalisade22 takes the kind's own); smoke over its chimneys, lamps at night.
//   - Its moving parts are turned only within 150 m of the camera.
//   - Its walkers are the cities' (RDWalkers31.cpp) on lanes of the village: round its square and along its paths. One village's at a time.
//   - rd.Village32 0: every village as before (its pads stay; the landmarks' are left bare). Read as a village is laid.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDCombat.h"
#include "RD/RDWild.h"
#include "RD/RDTown.h"
#include "RD/RDWalkers31.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "ProceduralMeshComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList32e, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDVillage32(TEXT("rd.Village32"), 1, TEXT("The wilds' forge, holy and arcane villages in their own buildings (1), or as every village (0); read as a village is laid"));
	TAutoConsoleVariable<int32> CVarRDWalkers32(TEXT("rd.Walkers32"), 1, TEXT("Clankers in the forge villages and creatures of light in the arcane ones (1), or none (0)"));
	const TCHAR* const RDL32eKind[5] = { TEXT(""), TEXT("Forge"), TEXT("Holy"), TEXT("Arcane"), TEXT("Waste") };
	const TCHAR* const RDL32eCity[5] = { TEXT(""), TEXT("Ashenreach"), TEXT("Vel Morrath"), TEXT("Kethrys Spire"), TEXT("Wild.Waste33") };
	FVector2D RDL32eDir(float Deg) { return FVector2D(FMath::Cos(FMath::DegreesToRadians(Deg)), FMath::Sin(FMath::DegreesToRadians(Deg))); }
	float RDL32eYaw(const FVector2D& D) { return (float)FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)); }
}

const TCHAR* ARDDungeonGenerator::VillageKind32(int32 Style) { return RDL32eKind[FMath::Clamp(Style, 0, 4)]; }

const FRDVillagePiece32* ARDDungeonGenerator::VillagePiece32(int32 Style, const TCHAR* Name) const
{
	if (Style <= 0 || CVarRDVillage32.GetValueOnGameThread() == 0) return nullptr;
	if (Style == 4) return VillagePiece33(Name);          // (the list of 2026-12-26: the wasteland's, RDList33f.cpp)
	const FName Id(*FString::Printf(TEXT("%s.%s"), VillageKind32(Style), Name));
	const FRDVillagePiece32* P = VillagePieces32.FindByPredicate([Id](const FRDVillagePiece32& X) { return X.Id == Id; });
	return P && P->Mesh ? P : nullptr;
}

bool ARDDungeonGenerator::VillageOn32(int32 Style) const { return VillagePiece32(Style, TEXT("House1")) != nullptr; }

// ================================================================================================ a piece
UStaticMeshComponent* ARDDungeonGenerator::LayPiece32(ARDWildChunk* C, const FRDVillagePiece32& Pc, const FVector2D& At, float Yaw, float Lift, bool bFar, float Pitch)
{
	if (!C || !Pc.Mesh) return nullptr;
	FRandomStream R0(1);
	UStaticMeshComponent* Sm = LayWildPiece(C, FString(), At, Yaw, 1.f, -Lift, true, bFar, R0, Pc.Mesh);
	if (!Sm) return nullptr;
	if (Pitch != 0.f) Sm->SetRelativeRotation(FRotator(Pitch, Yaw, 0.f));
	Sm->ComponentTags.Add(TEXT("RDVillage32"));
	DressVillageWindow33(Sm);          // (the list of 2026-12-26: RDList33d.cpp)
	const FTransform T = Sm->GetComponentTransform();
	const uint32 Hk = HashCombine(GetTypeHash(FMath::RoundToInt(At.X * 10.0)), GetTypeHash(FMath::RoundToInt(At.Y * 10.0)));
	for (const FRDVillageMove32& M : Pc.Moves)
	{
		if (!M.Mesh) continue;
		UStaticMeshComponent* Mc = NewObject<UStaticMeshComponent>(C);
		Mc->SetStaticMesh(M.Mesh);
		Mc->SetupAttachment(C->Ground.Get());
		Mc->SetMobility(EComponentMobility::Movable);
		Mc->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mc->ComponentTags.Add(TEXT("RDVillage32Mover"));
		if (bFar) { Mc->SetCachedMaxDrawDistance(0.f); Mc->bNeverDistanceCull = true; }
		Mc->RegisterComponent();
		C->PlaceProps.Add(Mc);
		FMover32 Mv; Mv.Comp = Mc; Mv.Of = T; Mv.M = M; Mv.Phase = (Hk % 1000u) * 0.001f + Movers32.Num() * 0.37f;
		Mc->SetWorldTransform(FTransform(M.Tilt, M.At, FVector(M.Scale)) * T);
		Movers32.Add(Mv);
	}
	for (const FRDVillageLight32& Lt : Pc.Lights)
	{
		UPointLightComponent* L = NewObject<UPointLightComponent>(C);
		L->SetupAttachment(C->Ground.Get());
		L->SetMobility(EComponentMobility::Movable);
		L->SetIntensityUnits(ELightUnits::Candelas);
		L->SetIntensity(Lt.Candelas); L->SetLightColor(Lt.Color); L->SetAttenuationRadius(Lt.Radius);
		L->SetCastShadows(false); L->SpecularScale = 0.2f;
		L->MaxDrawDistance = FMath::Max(5000.f, Lt.Radius * 3.f); L->MaxDistanceFadeRange = 1000.f;
		L->ComponentTags.Add(TEXT("RDVillage32Light"));
		L->RegisterComponent();
		L->SetWorldLocation(T.TransformPosition(Lt.At));
		if (Lt.bLamp) { L->SetVisibility(IsLampHour32()); L->ComponentTags.Add(TEXT("RDVillage32Lamp")); Lamps32.Add(L); }
		else if (Lt.bNight) { L->SetVisibility(IsHouseLightHour15()); HouseLights15.Add(L); }
	}
	// (its doors: each leaf on its hinge, as the houses' are (RDWild10.cpp); the two of a pair each opens by itself)
	for (const FRDWildHouseDoor& D : Pc.Doors)
	{
		if (!D.Leaf) continue;
		USceneComponent* Pv = NewObject<USceneComponent>(C);
		Pv->SetupAttachment(Sm); Pv->SetRelativeLocation(D.Pivot); Pv->RegisterComponent();
		UStaticMeshComponent* L = NewObject<UStaticMeshComponent>(C);
		L->SetStaticMesh(D.Leaf); L->SetupAttachment(Pv); L->ComponentTags.Add(TEXT("RDWall29")); L->RegisterComponent();
		C->PlaceProps.Add(L);
		const float Sd = D.Pivot.X >= 0.f ? 1.f : -1.f, Ld = D.Width >= 0.f ? 1.f : -1.f;
		ARDWildChunk::FDoor Dr;
		Dr.Pivot = Pv; Dr.At = T.TransformPosition(D.Pivot + FVector(0.f, D.Width * 0.5f, 0.f)); Dr.Out = T.TransformVectorNoScale(FVector(Sd, 0.f, 0.f));
		// (the quarter turn that lays the leaf along its wall's outward way)
		Dr.OutYaw = -Ld * Sd * 90.f; Dr.OpenYaw = Dr.OutYaw;
		C->Doors.Add(Dr);
	}
	for (const FVector& Sk : Pc.Smoke)
	{
		const FVector W = T.TransformPosition(Sk);
		if (VillageSmoke32) UNiagaraFunctionLibrary::SpawnSystemAttached(VillageSmoke32, Sm, NAME_None, Sk, FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, true);
		else if (CampSmokeMesh15)
		{
			// (the travellers' camps' column (RDWild10.cpp), a chimney's width and shorter)
			UStaticMeshComponent* Sc = NewObject<UStaticMeshComponent>(C);
			Sc->SetStaticMesh(CampSmokeMesh15);
			if (CampSmokeMat15) for (int32 Si = 0; Si < CampSmokeMesh15->GetStaticMaterials().Num(); ++Si) Sc->SetMaterial(Si, CampSmokeMat15);
			Sc->SetupAttachment(C->Ground.Get()); Sc->SetCollisionEnabled(ECollisionEnabled::NoCollision); Sc->SetCastShadow(false);
			Sc->ComponentTags.Add(TEXT("RDVillage32Smoke")); Sc->RegisterComponent();
			const FBox B = CampSmokeMesh15->GetBoundingBox();
			const float Tall = FMath::Clamp((float)Sk.Z * 0.9f, 700.f, 2200.f), Hz = Tall / FMath::Max((float)B.GetSize().Z, 1.f), Wx = Tall * 0.11f / FMath::Max((float)B.GetSize().X, 1.f);
			Sc->SetWorldTransform(FTransform(FRotator(0.f, (float)(Hk % 360u), 0.f), W - FVector(0.f, 0.f, B.Min.Z * Hz + 30.f), FVector(Wx, Wx, Hz)));
			C->PlaceProps.Add(Sc);
		}
	}
	return Sm;
}

// ================================================================================================ the village
bool ARDDungeonGenerator::LayVillage32(ARDWildChunk* C, const FRDWildPlace& P, const FRDWTerraces& T)
{
	if (!C || !C->Ground || !Wild.IsValid() || !VillageOn32(P.Style32)) return false;
	if (P.Style32 == 4) return LayVillage33(C, P, T);          // (the list of 2026-12-26: on a plain village's pads, RDList33f.cpp)
	const int32 St = P.Style32;
	Villages32.RemoveAll([&](const FVillage32& V) { return V.Id == P.Id || !V.Chunk.IsValid(); });
	FVillage32 V; V.Id = P.Id; V.Style = St; V.Name = P.Name; V.MidM = P.At; V.Chunk = C;
	const uint32 H0 = FRDWildWorld::Hash(P.Id, 3210, Wild->Seed);
	auto Lay = [&](const TCHAR* Name, const FVector2D& At, float Yaw, float Lift = 0.f, bool bFar = false, float Pitch = 0.f) -> UStaticMeshComponent*
	{
		const FRDVillagePiece32* Pc = VillagePiece32(St, Name);
		UStaticMeshComponent* Sm = Pc ? LayPiece32(C, *Pc, At, Yaw, Lift, bFar, Pitch) : nullptr;
		if (Sm) { V.Pieces.Add(Sm); V.What.Add(Name); }
		return Sm;
	};
	// ---- the ground kept bare under what is laid (as a house's: RDWild10.cpp): those there taken out, the near grass to come left out
	const FTransform Gt = C->Ground->GetComponentTransform();
	auto Bare = [&](const FVector2D& AtM, float Hx, float Hy, float Yaw)
	{
		const FVector Wp(AtM.X * 100.0, AtM.Y * 100.0, WildGroundZ(FVector(AtM.X * 100.0, AtM.Y * 100.0, 0.0)));
		const FVector Lc = Gt.InverseTransformPosition(Wp);
		ARDWildChunk::FClear Cl; Cl.C = FVector2D(Lc.X, Lc.Y); Cl.H = FVector2D(Hx, Hy); Cl.Yaw = Yaw - Gt.Rotator().Yaw;
		C->Clears.Add(Cl);
		const float Rr = FMath::Max(Hx, Hy) * 1.5f; const FBox Wb(Wp - FVector(Rr, Rr, 3000.f), Wp + FVector(Rr, Rr, 3000.f));
		auto Clean = [&](UHierarchicalInstancedStaticMeshComponent* Hm)
		{
			if (!Hm) return;
			TArray<int32> Out;
			for (const int32 I : Hm->GetInstancesOverlappingBox(Wb, true)) { FTransform It; if (Hm->GetInstanceTransform(I, It, true) && Cl.Contains(Gt.InverseTransformPosition(It.GetLocation()))) Out.Add(I); }
			if (Out.Num() > 0) Hm->RemoveInstances(Out);
		};
		for (UHierarchicalInstancedStaticMeshComponent* Hm : C->Foliage) Clean(Hm);
		for (UHierarchicalInstancedStaticMeshComponent* Hm : C->NearFoliage) Clean(Hm);
	};
	// ---- its houses, each on its pad, its front to the square
	int32 HouseK = 0;
	for (const FRDWPad& Pd : T.Pads)
	{
		if (Pd.Kind != 1) continue;
		const FRDVillagePiece32* Hp = VillagePiece32(St, *FString::Printf(TEXT("House%d"), 1 + (int32)((H0 + HouseK * 2u + (HouseK >= 5 ? 1u : 0u)) % 5u)));
		if (!Hp) Hp = VillagePiece32(St, TEXT("House1"));
		const int32 Hn = C->Houses.Num();
		if (UStaticMeshComponent* Sm = Lay(*Hp->Id.ToString().Mid(FString(RDL32eKind[St]).Len() + 1), Pd.C + RDL32eDir(Pd.Yaw) * 1.f, Pd.Yaw))
		{
			if (bVillageFolk15 && C->Houses.Num() > Hn) VillageHouseQueue15.Add({ C, P, HouseK, C->Houses.Last().RoomC15 });
			// (a lamp on every other one's front corner, the yard's things on the others' side)
			const FVector2D F = RDL32eDir(Pd.Yaw), S(-F.Y, F.X); const float Sd = (FRDWildWorld::Hash(P.Id, 3220 + HouseK, Wild->Seed) & 1u) ? 1.f : -1.f;
			if (HouseK % 2 == 0) Lay(TEXT("LampPost"), Pd.C + F * 6.9f + S * (Sd * 5.6f), Pd.Yaw);
			else { const FVector2D Q = Pd.C + F * 1.5f + S * (Sd * 7.4f); Bare(Q, 220.f, 220.f, Pd.Yaw); Lay(TEXT("YardClutter"), Q, Pd.Yaw + (Sd > 0.f ? 90.f : -90.f)); }
		}
		++HouseK;
	}
	// ---- the square: paved, its middle piece, its well, its wagon, benches, lamps, banners
	const float Hz = (H0 >> 8) % 360u;
	Bare(P.At, 1150.f, 1150.f, 0.f);
	const float Pav = VillagePiece32(St, TEXT("Square")) ? 6.f : 0.f;
	Lay(TEXT("Square"), P.At, (float)((H0 >> 5) % 8u) * 45.f);
	Lay(St == 3 ? TEXT("RuneCircle") : TEXT("Fountain"), P.At, Hz);          // (its foot is made for the ground, its floor for the paving's top)
	const float WagonYaw = RDL32eYaw(FVector2D(8.2, -7.0));
	Lay(TEXT("Wagon"), P.At + FVector2D(8.2, -7.0), WagonYaw + 90.f, Pav);          // (where the villagers' rounds look for the square's cart (RDList22g.cpp))
	Lay(TEXT("Well"), P.At + RDL32eDir(WagonYaw + 180.f) * 10.6f, WagonYaw, Pav);
	for (int32 I = 0; I < 4; ++I) Lay(TEXT("LampPost"), P.At + RDL32eDir(WagonYaw + 45.f + I * 90.f) * 10.9f, WagonYaw + 45.f + I * 90.f, Pav);
	for (int32 I = 0; I < 2; ++I) Lay(TEXT("Bench"), P.At + RDL32eDir(WagonYaw + 72.f + I * 180.f) * 10.8f, WagonYaw + 72.f + I * 180.f + 180.f, Pav);
	Lay(St == 1 ? TEXT("Sign") : TEXT("BannerPost"), P.At + RDL32eDir(WagonYaw + 110.f) * 10.9f, WagonYaw + 110.f + 180.f, Pav);
	// ---- its landmarks and the way to each
	auto OnHouse = [&](const FVector2D& Q, float Pad)
	{
		for (const FRDWPad& Pd : T.Pads)
		{
			if (Pd.Kind != 1) continue;
			const FVector2D F = RDL32eDir(Pd.Yaw), D = Q - Pd.C;
			if (FMath::Abs(FVector2D::DotProduct(D, F)) < 7.5 + Pad && FMath::Abs(FVector2D::DotProduct(D, FVector2D(-F.Y, F.X))) < 6.0 + Pad) return true;
		}
		return false;
	};
	auto Z = [&](const FVector2D& Q) { return (double)WildGroundZ(FVector(Q.X * 100.0, Q.Y * 100.0, 0.0)); };
	int32 Lm = 0;
	for (const FRDWPad& Pd : T.Pads)
	{
		if (Pd.Kind != 2) continue;
		const FVector2D F = RDL32eDir(Pd.Yaw), S(-F.Y, F.X);
		auto On = [&](const TCHAR* Name, float X, float Y, float Turn = 0.f) { Lay(Name, Pd.C + F * X + S * Y, Pd.Yaw + Turn, 0.f, true); };
		Bare(Pd.C, 1300.f, 1300.f, Pd.Yaw);
		const bool bMain = Lm == 0;
		if (St == 1) { if (bMain) { On(TEXT("ForgeGiant"), 0.f, 0.5f); } else { On(TEXT("ForgeSmall"), 5.f, -5.f); On(TEXT("Chimney"), -7.5f, 7.f); On(TEXT("WaterTower"), 5.f, 8.5f); } }
		else if (St == 2) { if (bMain) { On(TEXT("Temple"), -0.5f, -4.5f); On(TEXT("BellTower"), -4.f, 8.5f); } else { On(TEXT("Rotunda"), 3.f, 0.f); On(TEXT("Arch"), 11.f, 0.f); } }
		else { if (bMain) { On(TEXT("Hall"), 0.f, -5.f); On(TEXT("SpireMinor"), -2.f, 8.5f); } else { On(TEXT("SpireGreat"), -3.f, -3.f); On(TEXT("DomeTower"), 5.f, 8.f); } }
		++Lm;
		// (a strip of paving each 4 m from the square to its front, laid along the ground; none where a house or its front stands)
		const FVector2D A = P.At + (Pd.C - P.At).GetSafeNormal() * 10.8f, B = Pd.C + F * 12.f; const float Len = (float)FVector2D::Distance(A, B);
		const FVector2D Dr = (B - A).GetSafeNormal(); TArray<FVector> Lane; bool bWhole = true;
		for (float X = 0.f; X < Len; X += 4.f)
		{
			const FVector2D Q0 = A + Dr * X, Q1 = A + Dr * (X + 4.f);
			if (OnHouse(Q0, 1.4f) || OnHouse(Q1, 1.4f) || OnHouse((Q0 + Q1) * 0.5, 1.4f)) { bWhole = false; ++V.Refused; continue; }
			Bare((Q0 + Q1) * 0.5, 210.f, 130.f, RDL32eYaw(Dr));
			Lay(TEXT("Path"), Q0, RDL32eYaw(Dr), 0.f, false, (float)FMath::RadiansToDegrees(FMath::Atan2(Z(Q1) - Z(Q0), 400.0)));
		}
		if (bWhole && Len > 18.f) { for (float X = 0.f; X <= Len; X += 1.5f) { const FVector2D Q = A + Dr * X; Lane.Add(FVector(Q.X * 100.0, Q.Y * 100.0, Z(Q))); } V.Lanes.Add(Lane); }
	}
	// ---- the walkers' lanes on the square: two halves of the way round it, between its middle piece and its edge
	for (int32 K = 0; K < 2; ++K)
	{
		TArray<FVector> Lane;
		for (float A = 12.f; A <= 168.f; A += 9.f) { const FVector2D Q = P.At + RDL32eDir(WagonYaw + K * 180.f + A) * 7.3f; Lane.Add(FVector(Q.X * 100.0, Q.Y * 100.0, Z(Q))); }
		V.Lanes.Add(Lane);
	}
	// ---- and straight ways out between the houses, the longest first, 35 degrees apart, to seven lanes in all (a walker a lane: two to four
	// had been a thin village; what stands in a way is the walkers' own question as they make it: ARDWalkers31::MakeLane)
	if (St != 2)
	{
		auto Shut = [&](const FVector2D& Q)
		{
			if (OnHouse(Q, 1.8f) || FVector2D::Distance(Q, T.Mid) > T.R - 1.0) return true;
			for (const FRDWPad& Pd : T.Pads) if (Pd.Kind == 2 && FVector2D::Distance(Q, Pd.C) < 12.0) return true;
			return false;
		};
		TArray<FVector2D> Out;          // (its bearing, its length)
		for (float A = 0.f; A < 360.f; A += 7.5f) { float L = 11.5f; while (L < 44.f && !Shut(P.At + RDL32eDir(A) * L)) L += 1.5f; if (L - 11.5f >= 18.f) Out.Add(FVector2D(A, L)); }
		Out.StableSort([](const FVector2D& A, const FVector2D& B) { return A.Y > B.Y; });
		TArray<float> Used;
		for (const FRDWPad& Pd : T.Pads) if (Pd.Kind == 2) Used.Add(RDL32eYaw(Pd.C - P.At));
		for (const FVector2D& O : Out)
		{
			if (V.Lanes.Num() >= 7) break;
			if (Used.ContainsByPredicate([&O](float Y) { return FMath::Abs(FMath::FindDeltaAngleDegrees(Y, (float)O.X)) < 35.f; })) continue;
			Used.Add((float)O.X); TArray<FVector> Lane;
			for (float X = 11.5f; X <= O.Y; X += 1.5f) { const FVector2D Q = P.At + RDL32eDir((float)O.X) * X; Lane.Add(FVector(Q.X * 100.0, Q.Y * 100.0, Z(Q))); }
			V.Lanes.Add(Lane);
		}
	}
	LayTerraceWalls15(C, T);
	LayPalisade22(C, P, T);
	UE_LOG(LogRDList32e, Log, TEXT("RDVILLAGE32 %s (%s): %d houses, %d landmark pads, %d pieces, %d strips of path left out, %d lanes"), *P.Name, RDL32eKind[St], HouseK, Lm, V.Pieces.Num(), V.Refused, V.Lanes.Num());
	Villages32.Add(MoveTemp(V));
	return true;
}

void ARDDungeonGenerator::LayVillageResidents32(ARDWildChunk* C, const FRDWildPlace& P)
{
	if (P.Style32 == 4) { LayVillageResidents33(C, P); return; }
	FVillage32* V = Villages32.FindByPredicate([&](const FVillage32& X) { return X.Id == P.Id; });
	const TSharedPtr<const FRDWTerraces> T = Wild.IsValid() ? Wild->TerracesAt(P.At.X, P.At.Y) : nullptr;
	if (!V || !T.IsValid() || !C || !GetWorld()) return;
	const FRDWPad* Pd = T->Pads.FindByPredicate([](const FRDWPad& X) { return X.Kind == 2; });
	if (!Pd) return;
	// (the smith and two hands before the forge; the priest and two of the order before the temple; the scholar and two scribes before the hall)
	struct FWho { ERDTownRole Role; const TCHAR* Title; };
	static const FWho Who[4][3] = { {}, { { ERDTownRole::Smith, TEXT("the forgemaster") }, { ERDTownRole::Worker, TEXT("a forge hand") }, { ERDTownRole::Worker, TEXT("a gearwright") } },
		{ { ERDTownRole::Priest, TEXT("the priest") }, { ERDTownRole::Monk, TEXT("one of the order") }, { ERDTownRole::Monk, TEXT("one of the order") } },
		{ { ERDTownRole::Scholar, TEXT("the arcanist") }, { ERDTownRole::Monk, TEXT("a scribe") }, { ERDTownRole::Monk, TEXT("a scribe") } } };
	const FVector2D F = RDL32eDir(Pd->Yaw), S(-F.Y, F.X);
	FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	for (int32 K = 0; K < 3; ++K)
	{
		TArray<int32> Pool;
		for (int32 I = 0; I < Townsfolk.Num(); ++I) if (Townsfolk[I].Mesh && Townsfolk[I].Town == FName(RDL32eCity[P.Style32]) && Townsfolk[I].Role == Who[P.Style32][K].Role) Pool.Add(I);
		if (Pool.Num() == 0) continue;
		const int32 D = Pool[K % Pool.Num()];
		FVector2D At = Pd->C + F * 13.5f + S * (P.Style32 == 1 ? -5.f + 4.5f * K : -7.5f + 4.f * K);
		for (int32 Tr = 0; Tr < 8; ++Tr)
		{
			const FVector2D Q = At + (Tr == 0 ? FVector2D::ZeroVector : RDL32eDir(Tr * 51.f) * (0.8f + 0.3f * Tr)); const float Gz = WildGroundZ(FVector(Q.X * 100.0, Q.Y * 100.0, 0.0));
			if (WildSpotFree14(C, FVector(Q.X * 100.0, Q.Y * 100.0, Gz + 100.f), 0.f, FVector(35.f, 35.f, 70.f))) { At = Q; break; }
		}
		const FVector W(At.X * 100.0, At.Y * 100.0, WildGroundZ(FVector(At.X * 100.0, At.Y * 100.0, 0.0)) + 92.f);
		const float Yaw = Pd->Yaw + (K == 0 ? 0.f : K == 1 ? 40.f : -40.f);
		ARDTownsfolk* Tf = GetWorld()->SpawnActor<ARDTownsfolk>(ARDTownsfolk::StaticClass(), FTransform(FRotator(0.f, Yaw, 0.f), W), Sp);
		if (!Tf) continue;
		Tf->Init(this, nullptr, D, W, Yaw, 0.f, HashCombine((uint32)P.Id, (uint32)(15 * 8 + K) * 7919u + 32u));
		Tf->SetTitle(FString::Printf(TEXT("%s of %s"), Who[P.Style32][K].Title, *P.Name));
		const FString Pre = FString::Printf(TEXT("%s:"), RDL32eKind[P.Style32]), Rl = K == 0 ? TEXT("keeper|") : TEXT("hand|");
		for (const FString& L : VillageLines32) if (L.StartsWith(Pre + Rl)) Tf->OwnLines.Add(L.Mid(Pre.Len() + Rl.Len()).Replace(TEXT("{village}"), *P.Name));
		Tf->Tags.Add(FName(*FString::Printf(TEXT("RDVillage32|%d|%d"), P.Id, K)));
		C->Props.Add(Tf); WildVillageFolk15.Add(Tf); V->Residents.Add(Tf);
		KeepWildFolk14(Tf, WildFolkKey14(3, ((int64)P.Id << 4) | 15, K));
	}
}

// ================================================================================================ the priest
bool ARDDungeonGenerator::IsVillagePriest32(const ARDTownsfolk* T) const
{
	return T && T->TownRole == ERDTownRole::Priest && Villages32.ContainsByPredicate([T](const FVillage32& V) { return V.Style == 2 && V.Residents.Contains(T); });
}

ARDTownsfolk* ARDDungeonGenerator::VillagePriest32(const FVector& From, float* Best) const
{
	ARDTownsfolk* Got = nullptr; float Bd = FMath::Min(Best ? *Best : 200.f, 200.f);
	for (const FVillage32& V : Villages32)
	{
		if (V.Style != 2) continue;
		for (const TWeakObjectPtr<ARDTownsfolk>& W : V.Residents)
		{
			ARDTownsfolk* T = W.Get();
			if (!T || T->TownRole != ERDTownRole::Priest || T->IsHidden() || T->IsWildDead14()) continue;
			const FVector A = T->GetActorLocation(); const float D = FVector::Dist2D(A, From);
			if (D < Bd && FMath::Abs(A.Z - From.Z) < 250.f) { Bd = D; Got = T; }
		}
	}
	if (Got && Best) *Best = Bd;
	return Got;
}

FString ARDDungeonGenerator::HealByPriest32()
{
	// (whole again, cured, for half of what a town's healer asks; nothing to mend, a word of his)
	const APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0);
	ARDTownsfolk* T = Her ? VillagePriest32(Her->GetActorLocation()) : nullptr;
	if (!T || !PlayerCombat || PlayerCombat->IsDead()) return FString();
	const int32 Cost = (TownHealCost() + 1) / 2;
	if (Cost <= 0)
	{
		const FString L = T->OwnLines.Num() ? T->OwnLines[FMath::RandHelper(T->OwnLines.Num())] : FString(TEXT("Go in the light."));
		PlayerCombat->ShowMessage(FString::Printf(TEXT("The priest: \"%s\""), *L));
		return TEXT("talk");
	}
	if (GetGold() < Cost) { PlayerCombat->ShowMessage(FString::Printf(TEXT("The priest asks an offering of %d gold; you have %d"), Cost, GetGold())); return TEXT("short"); }
	AddGold(-Cost, TEXT("an offering"));
	PlayerCombat->SetHealth(PlayerCombat->GetMaxHealth()); PlayerCombat->SetMana(PlayerCombat->GetMaxMana());
	PlayerCombat->ClearAfflictions(); PlayerCombat->EndCough31(TEXT("cure"));
	PlayerCombat->ShowMessage(FString::Printf(TEXT("The priest lays a hand on your brow: you are whole again (%d gold)"), Cost));
	UE_LOG(LogRDList32e, Log, TEXT("RDPRIEST32 healed for %d"), Cost);
	return TEXT("heal");
}

// ================================================================================================ every frame
void ARDDungeonGenerator::TickVillages32(float Dt)
{
	if (Villages32.Num() == 0 && Movers32.Num() == 0 && Lamps32.Num() == 0 && !VillageWalkers32) return;
	// (its lamps: from dusk to dawn, looked at every second)
	if ((LampLook32 -= Dt) <= 0.f)
	{
		LampLook32 = 1.f; const bool bLit = IsLampHour32();
		for (int32 I = Lamps32.Num() - 1; I >= 0; --I)
		{
			UPointLightComponent* L = Lamps32[I].Get();
			if (!L) { Lamps32.RemoveAtSwap(I); continue; }
			if (L->IsVisible() != bLit) L->SetVisibility(bLit);
		}
	}
	const APlayerCameraManager* Cm = UGameplayStatics::GetPlayerCameraManager(this, 0);
	const float Now = GetWorld()->GetTimeSeconds();
	if (Cm)
	{
		const FVector Cam = Cm->GetCameraLocation();
		for (int32 I = Movers32.Num() - 1; I >= 0; --I)
		{
			FMover32& V = Movers32[I]; UStaticMeshComponent* Mc = V.Comp.Get();
			if (!Mc) { Movers32.RemoveAtSwap(I); continue; }
			if (FVector::DistSquared(Cam, V.Of.GetLocation()) > FMath::Square(15000.f)) continue;
			const FRDVillageMove32& M = V.M;
			FVector At = M.At; const float Cy = FMath::Frac(Now / FMath::Max(M.BobSecs, 0.5f) + V.Phase);
			// (a hammer: up in seven tenths of its stroke, down in one, still for the rest)
			if (M.Bob > 0.f) At.Z += M.bHammer ? M.Bob * (Cy < 0.7f ? FMath::SmoothStep(0.f, 0.7f, Cy) : Cy < 0.78f ? 1.f - FMath::Square((Cy - 0.7f) / 0.08f) : 0.f) : M.Bob * FMath::Sin(Cy * 2.f * UE_PI);
			if (M.Orbit != 0.f) At = FRotator(0.f, FMath::Fmod(Now * M.Orbit * 6.f, 360.f), 0.f).RotateVector(At);
			const FQuat Q = M.Tilt.Quaternion() * FQuat(M.Axis.GetSafeNormal(), FMath::DegreesToRadians(FMath::Fmod(Now * M.Spin * 6.f + V.Phase * 360.f, 360.f)));
			Mc->SetWorldTransform(FTransform(M.Spin != 0.f ? Q : M.Tilt.Quaternion(), At, FVector(M.Scale)) * V.Of);
		}
	}
	TickVillageWalkers32(Dt);
	if ((VillageClock32 += Dt) < 1.f) return;
	VillageClock32 = 0.f;
	Villages32.RemoveAll([](const FVillage32& V) { return !V.Chunk.IsValid(); });
	// (its landmarks' people once its households are laid)
	if (VillageHouseQueue15.Num() == 0 && bVillageFolk15)
		for (FVillage32& V : Villages32)
			if (!V.bResidents) { V.bResidents = true; FRDWildPlace P; P.Id = V.Id; P.Style32 = V.Style; P.Name = V.Name; P.At = V.MidM; LayVillageResidents32(V.Chunk.Get(), P); break; }
}

void ARDDungeonGenerator::TickVillageWalkers32(float Dt)
{
	const APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0);
	const FVillage32* Best = nullptr; double Bd = 250.0;
	if (Her && CVarRDWalkers32.GetValueOnGameThread() != 0)
		for (const FVillage32& V : Villages32)
		{
			if (!V.Chunk.IsValid() || V.Style == 2 || V.Style == 4 || V.Lanes.Num() == 0) continue;
			// (the one it is of already is kept to 280 m)
			const double D = FVector2D::Distance(FVector2D(Her->GetActorLocation()) / 100.0, V.MidM) - (VillageWalkers32 && VillageWalkers32->Village32 == V.Id ? 30.0 : 0.0);
			if (D < Bd) { Bd = D; Best = &V; }
		}
	if (VillageWalkers32 && (!Best || VillageWalkers32->Village32 != Best->Id)) { VillageWalkers32->Clear(); VillageWalkers32->Destroy(); VillageWalkers32 = nullptr; }
	if (!Best) return;
	if (!VillageWalkers32)
	{
		FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; Sp.ObjectFlags |= RF_Transient;
		VillageWalkers32 = GetWorld()->SpawnActor<ARDWalkers31>(ARDWalkers31::StaticClass(), FTransform::Identity, Sp);
		if (!VillageWalkers32) return;
		VillageWalkers32->InitVillage32(this, Best->Id, Best->Style == 1 ? 2 : 4, Best->Lanes, HashCombine((uint32)Best->Id * 2654435761u, 0x32A7u));
	}
	VillageWalkers32->Step(Dt);
}

// ================================================================================================ the tests
TArray<FString> ARDDungeonGenerator::GetVillage32Lines(float Km) const
{
	TArray<FString> Out; const APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0);
	const FVector2D L = Her ? FVector2D(Her->GetActorLocation()) / 100.0 : FVector2D::ZeroVector;
	for (const FVillage32& V : Villages32)
	{
		if (!V.Chunk.IsValid() || FVector2D::Distance(V.MidM, L) > Km * 1000.0) continue;
		int32 Hn = 0; for (const FString& W : V.What) Hn += W.StartsWith(TEXT("House"));
		Out.Add(FString::Printf(TEXT("village|%d|%s|%s|%.1f|%.1f|%d|%d|%d|%d|%d"), V.Id, RDL32eKind[V.Style], *V.Name, V.MidM.X, V.MidM.Y, V.Pieces.Num(), V.Refused, Hn, V.Residents.Num(), V.Lanes.Num()));
		for (int32 I = 0; I < V.Pieces.Num(); ++I)
			if (const UStaticMeshComponent* Sm = V.Pieces[I].Get())
			{
				const FVector A = Sm->GetComponentLocation();
				Out.Add(FString::Printf(TEXT("piece|%d|%s|%.1f|%.1f|%.1f|%.1f|%.1f|%d"), V.Id, *V.What[I], A.X, A.Y, A.Z, Sm->GetComponentRotation().Yaw, A.Z - WildGroundZ(A), Sm->GetCollisionEnabled() != ECollisionEnabled::NoCollision ? 1 : 0));
			}
		for (const TWeakObjectPtr<ARDTownsfolk>& W : V.Residents) if (const ARDTownsfolk* T = W.Get()) { const FVector A = T->GetActorLocation(); Out.Add(FString::Printf(TEXT("resident|%s|%.1f|%.1f|%.1f"), *T->Title, A.X, A.Y, A.Z)); }
	}
	for (const FMover32& M : Movers32)
		if (const UStaticMeshComponent* Mc = M.Comp.Get(); Mc && FVector2D::Distance(FVector2D(Mc->GetComponentLocation()) / 100.0, L) < Km * 1000.0)
		{
			const FVector A = Mc->GetComponentLocation(); const FRotator Q = Mc->GetComponentRotation();
			Out.Add(FString::Printf(TEXT("mover|%s|%.1f|%.1f|%.1f|%.1f|%.1f|%.1f"), *GetNameSafe(Mc->GetStaticMesh()), A.X, A.Y, A.Z, Q.Roll, Q.Pitch, Q.Yaw));
		}
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetVillageWalkers32Lines() const { return VillageWalkers32 ? VillageWalkers32->Lines() : TArray<FString>(); }