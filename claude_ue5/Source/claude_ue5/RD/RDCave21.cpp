// The user's list of 2026-12-01 (docs/improvements21.txt; the plan docs/improvements21_plan.md), PR 2: the caves.
//   "The cave inside the Broken Tower has holes in the floor mesh inside the tunnels. The player falls through and is teleported back up.
//   Check all other caves for holes in the mesh inside the tunnels. Is there an algorithmic way to figure out if the procedurally generated
//   terrain [has holes]": ProbeCaveHoles21 traces every walkable point of a set (every tile a room or tunnel owns, and each tunnel's walk
//   width across its line every Step cm, its ends included) down three ways: against complex collision (the collision mesh's triangles:
//   a tunnel copy's are its LOD 1, a tenth of what is drawn), against simple collision (what her capsule meets) and with a small sphere
//   swept as her feet would be. A point complex collision holds and simple does not is a hole she falls through; one where nothing is
//   met within 80 cm of the plan's floor is open to the void. It measures the collision of the world it runs in: in the editor every
//   piece's collision is cooked, so it cannot see the packaged game's fault (the bent pieces' collision not cooked there: 945 cpu21).
//   "Inside the first room of caves, there should be a door or a dark cave opening that leads to the outside": the first room's first
//   capped opening of the start set (RDCave16.cpp records it) takes the tower mouth's dark arch over its cap, or, every opening taken by
//   a tunnel (the cave level's own start room), a dark opening against the room's flattest stretch of wall; F before it takes her out to
//   the tower she came down (the castle's way back, ReturnToTown); the way-back circle is not laid in a cave.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDSection.h"
#include "RD/RDMonster.h"
#include "Components/SplineMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDCave21, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDCaveExit21(TEXT("rd.CaveExit21"), 1, TEXT("A cave's way out: a dark opening in the first room's capped opening, F there to leave (1), or the way-back circle of before (0); read when the start set is laid"));
	TAutoConsoleVariable<int32> CVarRDCaveExitFlip21(TEXT("rd.CaveExitFlip21"), 0, TEXT("Tests: the way-out arch turned half round (its face's side)"));
	TAutoConsoleVariable<float> CVarRDCaveExitScale21(TEXT("rd.CaveExitScale21"), 1.f, TEXT("Tests: the cave's way-out arch's size against its cap's opening"));

	/** a hit's component named for a report: its mesh's name, "~spline" for a bent piece */
	FString RDC21Name(const FHitResult& H)
	{
		const UPrimitiveComponent* C = H.GetComponent();
		if (!C) return TEXT("-");
		const UStaticMeshComponent* Sm = Cast<UStaticMeshComponent>(C);
		FString N = Sm && Sm->GetStaticMesh() ? Sm->GetStaticMesh()->GetName() : C->GetClass()->GetName();
		if (C->IsA<USplineMeshComponent>()) N += TEXT("~spline");
		return N;
	}
}


TArray<FString> ARDDungeonGenerator::ProbeCaveHoles21(FIntPoint Section, float Step)
{
	const ARDSection* S = GetSection(Section);
	if (!S || !bCave16) return { TEXT("none") };
	return S->CaveHoles21(Step);
}

TArray<FString> ARDSection::CaveHoles21(float Step) const
{
	TArray<FString> Out;
	ARDDungeonGenerator* G = Generator;
	UWorld* W = GetWorld();
	if (!G || !W) { Out.Add(TEXT("none")); return Out; }
	const FIntPoint Section = Coord;
	Step = FMath::Max(Step, 25.f);
	const FTransform St = GetActorTransform();
	APawn* Her = W->GetFirstPlayerController() ? GetWorld()->GetFirstPlayerController()->GetPawn() : nullptr;
	FCollisionQueryParams Qc(SCENE_QUERY_STAT(RDCave21Complex), true); Qc.bReturnPhysicalMaterial = false;
	FCollisionQueryParams Qs(SCENE_QUERY_STAT(RDCave21Simple), false);
	if (Her) { Qc.AddIgnoredActor(Her); Qs.AddIgnoredActor(Her); }
	for (const ARDMonster* M : G->GetMonsters()) if (M) { Qc.AddIgnoredActor(M); Qs.AddIgnoredActor(M); }
	int32 Points = 0, Holes = 0, Void = 0, Sphere = 0, RunPts = 0, TilePts = 0;
	FVector Lowest(0.f, 0.f, FLT_MAX);
	TMap<FString, int32> ByMesh;
	TArray<FString> Lines;
	// (one point: the plan's floor at P (world); what each way meets under it)
	auto Probe = [&](const FVector& P, const TCHAR* What, int32 Which)
	{
		++Points;
		if (P.Z < Lowest.Z) Lowest = P;
		// (from her knees, 50 cm up: from 150 cm the rays began inside a tunnel's leaning wall, a room's overhang or the forge's hood
		// over a tile, and 950 points of the first run were those, not the floor)
		const FVector A = P + FVector(0.f, 0.f, 50.f), B = P - FVector(0.f, 0.f, 400.f);
		FHitResult Hc, Hs, Hp;
		const bool bC = W->LineTraceSingleByChannel(Hc, A, B, ECC_Visibility, Qc);
		const bool bS = W->LineTraceSingleByChannel(Hs, A, B, ECC_Pawn, Qs);
		const bool bP = W->SweepSingleByChannel(Hp, A, B, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(20.f), Qs);
		const bool bCOk = bC && FMath::Abs(Hc.ImpactPoint.Z - P.Z) < 80.f;
		const bool bSOk = bS && FMath::Abs(Hs.ImpactPoint.Z - P.Z) < 80.f;
		const bool bPOk = bP && FMath::Abs(Hp.ImpactPoint.Z - P.Z) < 80.f;
		// (open: nothing met by any of the three: a seam a line slips through that the sphere (her feet are 35 cm round) meets is no hole)
		const bool bHole = bCOk && !bSOk, bVoid = !bCOk && !bSOk && !bPOk;
		if (bHole) ++Holes;
		if (bVoid) ++Void;
		if (bSOk && !bPOk) ++Sphere;
		if (bHole || bVoid)
		{
			const FString Nm = bC ? RDC21Name(Hc) : FString(TEXT("-"));
			ByMesh.FindOrAdd(FString::Printf(TEXT("%s:%s"), bHole ? TEXT("hole") : TEXT("void"), *Nm))++;
			if (Lines.Num() < 60)
				Lines.Add(FString::Printf(TEXT("%s|%s|%d|%.0f|%.0f|%.0f|%s|%s|%s|%s"), bHole ? TEXT("hole") : TEXT("void"), What, Which, P.X, P.Y, P.Z,
					bC ? *FString::Printf(TEXT("%.0f"), Hc.ImpactPoint.Z) : TEXT("-"), bS ? *FString::Printf(TEXT("%.0f"), Hs.ImpactPoint.Z) : TEXT("-"),
					bP ? *FString::Printf(TEXT("%.0f"), Hp.ImpactPoint.Z) : TEXT("-"), *Nm));
		}
	};
	// ---- every walkable tile's middle at its own floor
	const float Ts = G->TileSize;
	for (int32 Y = 0; Y < N; ++Y)
		for (int32 X = 0; X < N; ++X)
		{
			const FIntPoint T(X, Y);
			if (!Type.IsValidIndex(Idx(T)) || Type[Idx(T)] == 0) continue;
			const FVector P = St.TransformPosition(FVector((X + 0.5f) * Ts, (Y + 0.5f) * Ts, CaveFloorAt16(T)));
			Probe(P, TEXT("tile"), Owner.IsValidIndex(Idx(T)) ? Owner[Idx(T)] : -1);
			++TilePts;
		}
	// ---- each tunnel's walk width every Step along its line, ends included
	for (int32 Ri = 0; Ri < CaveRuns16.Num(); ++Ri)
	{
		const FCaveRun16& Run = CaveRuns16[Ri];
		if (Run.Points.Num() < 2 || !G->CaveTunnels16.IsValidIndex(Run.Kit)) continue;
		const float Hw = FMath::Max(G->CaveTunnels16[Run.Kit].HalfWalk, 60.f) - 30.f;          // (her capsule's radius in from the walls' feet)
		for (int32 I = 1; I < Run.Points.Num(); ++I)
		{
			const FVector P0 = Run.Points[I - 1], P1 = Run.Points[I];
			const float L = FVector::Dist2D(P0, P1);
			const FVector D = (P1 - P0).GetSafeNormal2D(), Sd(-D.Y, D.X, 0.f);
			const int32 Ns = FMath::Max(1, FMath::CeilToInt(L / Step));
			for (int32 K = 0; K < Ns + (I == Run.Points.Num() - 1 ? 1 : 0); ++K)
			{
				const FVector C = FMath::Lerp(P0, P1, (float)K / Ns);
				for (float O = -Hw; O <= Hw + 1.f; O += Step)
				{
					// (a portal's tunnel runs to the set's border, where the next set's goes on: the last metre is that set's ground (the
					// second run's every "open" point, 33 a set, stood on the border with the set beyond not laid))
					const FVector Lp = C + Sd * O;
					const float Edge = N * Ts;
					if (Lp.X < 100.f || Lp.Y < 100.f || Lp.X > Edge - 100.f || Lp.Y > Edge - 100.f) continue;
					Probe(St.TransformPosition(Lp), TEXT("run"), Ri);
					++RunPts;
				}
			}
		}
	}
	Out.Add(FString::Printf(TEXT("summary|%d|%d|%d|%d|%d|%d|%d"), Points, TilePts, RunPts, Holes, Void, Sphere, CaveRuns16.Num()));
	// (the lowest floor probed)
	Out.Add(FString::Printf(TEXT("lowest|%.0f|%.0f|%.0f"), Lowest.X, Lowest.Y, Lowest.Z));
	for (const auto& Kv : ByMesh) Out.Add(FString::Printf(TEXT("mesh|%s|%d"), *Kv.Key, Kv.Value));
	Out.Append(Lines);
	UE_LOG(LogRDCave21, Log, TEXT("RDCAVE21 holes in (%d,%d): %d points (%d tiles, %d along %d tunnels): %d holes (the triangles hold, simple collision does not), %d open, %d the sphere missed"),
		Section.X, Section.Y, Points, TilePts, RunPts, CaveRuns16.Num(), Holes, Void, Sphere);
	return Out;
}

bool ARDSection::CaveWallExit21(FVector& Face, FVector& OutDir) const
{
	// (the first room's flattest stretch of rock wall in reach of its floor: rays from the middle of its walkable tiles, 1.5 m up, 32 ways;
	// a wall 4 m off or more, facing back along the ray, the floor 1.5 m before it the room's own; its flatness the farthest of twelve rays'
	// hits over the opening's own 2.6 x 3 m (40 cm to 3 m over the floor) from the wall's plane; the flattest under 90 cm. Only the
	// cave's own shell counts as wall (PR #172's review: a container's flat front 4 m out, pushed to the wall, could have won))
	UWorld* W = GetWorld();
	if (!Generator || !W || CavePlaced16.Num() == 0) return false;
	const float S = Generator->TileSize;
	FVector Sum = FVector::ZeroVector; int32 Nt = 0;
	for (int32 Y = 0; Y < N; ++Y)
		for (int32 X = 0; X < N; ++X)
		{
			const FIntPoint T(X, Y);
			if (Type[Idx(T)] != 0 && Owner[Idx(T)] == 0) { Sum += FVector((X + 0.5f) * S, (Y + 0.5f) * S, CaveFloorAt16(T)); ++Nt; }
		}
	if (Nt == 0) return false;
	const FVector C = GetActorTransform().TransformPosition(Sum / Nt);
	FCollisionQueryParams Q(SCENE_QUERY_STAT(RDCave21Wall), true);
	if (APawn* Her = W->GetFirstPlayerController() ? W->GetFirstPlayerController()->GetPawn() : nullptr) Q.AddIgnoredActor(Her);
	for (const ARDMonster* M : Generator->GetMonsters()) if (M) Q.AddIgnoredActor(M);
	const FVector O = C + FVector(0.f, 0.f, 150.f);
	float BestDev = FLT_MAX;
	for (int32 K = 0; K < 32; ++K)
	{
		const FVector D = FRotator(0.f, K * 360.f / 32.f, 0.f).Vector();
		FHitResult H;
		if (!W->LineTraceSingleByChannel(H, O, O + D * 3000.f, ECC_Visibility, Q)) continue;
		// (a solid rock of the dressing (the list of 2026-12-03, RDCaveRock22) is in CaveComps16 too, but it is no wall of the room)
		auto Shell = [this](const FHitResult& X) { return X.GetComponent() && !X.GetComponent()->ComponentHasTag(FName(TEXT("RDCaveRock22"))) && CaveComps16.Contains(Cast<USceneComponent>(X.GetComponent())); };
		if (!Shell(H)) continue;
		const FVector Nrm = FVector(H.ImpactNormal.X, H.ImpactNormal.Y, 0.f).GetSafeNormal();
		if (H.Distance < 400.f || FMath::Abs(H.ImpactNormal.Z) > 0.4f || FVector::DotProduct(Nrm, -D) < 0.5f) continue;
		const FVector Tn(-Nrm.Y, Nrm.X, 0.f);
		float Dev = 0.f; bool bAll = true;
		for (const float A : { -130.f, 0.f, 130.f })
			for (const float Bz : { -110.f, 0.f, 80.f, 150.f })
			{
				const FVector Aim = H.ImpactPoint + Tn * A + FVector(0.f, 0.f, Bz);
				FHitResult H2;
				if (!W->LineTraceSingleByChannel(H2, O, O + (Aim - O).GetSafeNormal() * 3500.f, ECC_Visibility, Q) || !Shell(H2)) { bAll = false; break; }
				Dev = FMath::Max(Dev, FMath::Abs((float)FVector::DotProduct(H2.ImpactPoint - H.ImpactPoint, Nrm)));
			}
		if (!bAll) continue;
		const FIntPoint Ft = WorldToLocal(H.ImpactPoint + Nrm * 150.f);
		if (!In(Ft) || Type[Idx(Ft)] == 0 || Owner[Idx(Ft)] != 0) continue;
		if (Dev < BestDev)
		{
			BestDev = Dev;
			// (the dark stands a little before the wall's bumps, its middle on the floor there)
			const FVector P = H.ImpactPoint + Nrm * (Dev * 0.5f + 10.f);
			Face = FVector(P.X, P.Y, GetActorLocation().Z + CaveFloorAt16(Ft));
			OutDir = -Nrm;
		}
	}
	return BestDev < 90.f;
}

void ARDDungeonGenerator::TickCaveExit21()
{
	// (once a play, when the start set's shell stands: its first room's capped opening takes the tower mouth's dark arch, or, every
	// opening taken by a tunnel (the cave level's own start room: all of them), a dark opening against its flattest stretch of wall;
	// the castle's way back is moved before it; the circle is taken away. A planner that kept an opening for it changed the start
	// set's layout, and each layout it made had a sloping tunnel the walk test stuck in (868 cave16, four tries): the wall leaves the
	// layout as it was)
	if (bCaveExitDone21 || !bCave16 || !bTownLink || bTown) return;
	if (CVarRDCaveExit21.GetValueOnGameThread() == 0) { bCaveExitDone21 = true; return; }
	ARDSection* S = GetSection(FIntPoint::ZeroValue);
	if (!S || S->IsBuilding() || CastleWayBack.IsZero()) return;
	FVector ExAt; FVector2D ExOut;
	FVector Face, Out;
	float HalfW = 180.f, H = 480.f;          // (on a wall: 2.6 m across, 3 m high)
	if (S->CaveExitOf21(ExAt, ExOut))
	{
		Out = FVector(ExOut.X, ExOut.Y, 0.f);
		// (the cap's face toward the room: its mesh's nearest X (its +X is the way out))
		float InX = 0.f; HalfW = 250.f; H = 400.f;
		if (CaveCap16)
		{
			const FBox Cb = CaveCap16->GetBoundingBox();
			InX = Cb.Min.X; HalfW = FMath::Max(Cb.GetSize().Y * 0.5f, 100.f); H = FMath::Max(Cb.GetSize().Z, 200.f);
		}
		Face = S->GetActorLocation() + ExAt + Out * (InX - 8.f);
		CaveExitKind21 = 1;
	}
	else if (S->CaveWallExit21(Face, Out)) CaveExitKind21 = 2;
	else
	{
		// (tried again for a second or so (a ray can start on a monster walking by): then the circle stays (PR #172's review))
		if (++CaveExitTries21 < 60) return;
		bCaveExitDone21 = true;
		UE_LOG(LogRDCave21, Warning, TEXT("RDCAVE21 the first room has no opening free and no flat wall for the way out: the circle stays"));
		return;
	}
	bCaveExitDone21 = true;
	CaveExitAt21 = Face; CaveExitOut21 = Out;
	// (the list of 2026-12-03b (RDList23c.cpp): a recess of the cave's rock with darkness at its end in place of the disc; its mouth is
	// the way out's place)
	FVector Mouth23 = Face;
	const bool bAlcove23 = CaveAlcove23(S, CaveExitKind21, Face, Out, HalfW, H, Mouth23);
	if (bAlcove23) CaveExitAt21 = Mouth23;
	// (the dark arch: the tower mouth's half disc, sized to the cap's opening, standing on the floor and facing into the room)
	if (CaveDarkMesh15 && !bAlcove23)
	{
		// (the tower mouth's dark is the engine's cylinder (935): its axis (Z) laid along the way out, flattened to 4 cm, its middle on the
		// floor at the opening, so the half over the floor is a dark half disc filling the cap's arch; X across the room's side, Y up)
		const FBox Db = CaveDarkMesh15->GetBoundingBox();
		const FVector Ds = Db.GetSize();
		const float K = CVarRDCaveExitScale21.GetValueOnGameThread();
		const FVector Sc((HalfW * 2.f * 0.72f * K) / FMath::Max(Ds.X, 1.f), (H * 0.62f * 2.f * K) / FMath::Max(Ds.Y, 1.f), 4.f / FMath::Max(Ds.Z, 1.f));
		const FVector Ax = FVector(-Out.Y, Out.X, 0.f), Ay = FVector(0.f, 0.f, 1.f);
		const FVector Az = CVarRDCaveExitFlip21.GetValueOnGameThread() ? Out : -Out;
		// (a right-handed frame: a turn, never a mirror)
		const FVector AxR = ((Ax ^ Ay) | Az) < 0.f ? -Ax : Ax;
		const FQuat Q(FMatrix(AxR, Ay, Az, FVector::ZeroVector));
		const FTransform T(Q, FVector::ZeroVector, Sc);
		const FVector At = Face - T.TransformPosition(Db.GetCenter());
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
		C->SetMobility(EComponentMobility::Movable);
		C->SetStaticMesh(CaveDarkMesh15);
		if (CaveDarkMaterial15) C->SetMaterial(0, CaveDarkMaterial15);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCastShadow(false);
		C->RegisterComponent();
		C->SetWorldTransform(FTransform(Q, At, Sc));
		C->ComponentTags.Add(TEXT("RDCaveExit21"));
		CaveExitDark21 = C;
	}
	// (the way back before it: F within reach there takes her out, as the castle's circle did)
	// (the recess: 60 cm before its mouth, so F reaches from 2 m into the room to its dark end)
	CastleWayBack = bAlcove23 ? Mouth23 - Out * 60.f : Face - Out * 150.f;
	if (CastleWayBackActor) { CastleWayBackActor->Destroy(); CastleWayBackActor = nullptr; }
	UE_LOG(LogRDCave21, Log, TEXT("RDCAVE21 the way out: the first room's %s at (%.0f, %.0f, %.0f), facing (%.2f, %.2f); F within 2.6 m of (%.0f, %.0f) takes her to %s"),
		CaveExitKind21 == 1 ? TEXT("opening") : TEXT("wall"), CaveExitAt21.X, CaveExitAt21.Y, CaveExitAt21.Z, Out.X, Out.Y, CastleWayBack.X, CastleWayBack.Y, *WayBackName());
}

FString ARDDungeonGenerator::GetCaveExit21() const
{
	// (tests: "<laid 0/1>|<face x>|<y>|<z>|<out x>|<out y>|<way back x>|<y>|<z>|<dark arch 0/1>|<circle 0/1>|<1 an opening, 2 a wall>")
	return FString::Printf(TEXT("%d|%.0f|%.0f|%.0f|%.3f|%.3f|%.0f|%.0f|%.0f|%d|%d|%d"), bCaveExitDone21 && !CaveExitAt21.IsZero() ? 1 : 0, CaveExitAt21.X, CaveExitAt21.Y, CaveExitAt21.Z,
		CaveExitOut21.X, CaveExitOut21.Y, CastleWayBack.X, CastleWayBack.Y, CastleWayBack.Z, CaveExitDark21.IsValid() ? 1 : 0, CastleWayBackActor ? 1 : 0, CaveExitKind21);
}
