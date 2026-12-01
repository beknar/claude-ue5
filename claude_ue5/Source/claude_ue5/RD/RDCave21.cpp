// The user's list of 2026-12-01 (docs/improvements21.txt; the plan docs/improvements21_plan.md), PR 2: the caves.
//   "The cave inside the Broken Tower has holes in the floor mesh inside the tunnels. The player falls through and is teleported back up.
//   Check all other caves for holes in the mesh inside the tunnels. Is there an algorithmic way to figure out if the procedurally generated
//   terrain [has holes]": ProbeCaveHoles21 traces every walkable point of a set (every tile a room or tunnel owns, and each tunnel's walk
//   width across its line every Step cm, its ends included) down three ways: against the triangles (what is drawn), against simple
//   collision (what her capsule meets) and with a small sphere swept as her feet would be. A point the triangles hold but the simple
//   collision does not is a hole she falls through; one where nothing is met within 80 cm of the plan's floor is open to the void.
//   "Inside the first room of caves, there should be a door or a dark cave opening that leads to the outside": the first room's first
//   capped opening of the start set (RDCave16.cpp records it) takes the tower mouth's dark arch over its cap, and F before it takes her out
//   to the tower she came down (the castle's way back, ReturnToTown); the way-back circle is not laid in a cave.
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
	TMap<FString, int32> ByMesh;
	TArray<FString> Lines;
	// (one point: the plan's floor at P (world); what each way meets under it)
	auto Probe = [&](const FVector& P, const TCHAR* What, int32 Which)
	{
		++Points;
		const FVector A = P + FVector(0.f, 0.f, 150.f), B = P - FVector(0.f, 0.f, 400.f);
		FHitResult Hc, Hs, Hp;
		const bool bC = W->LineTraceSingleByChannel(Hc, A, B, ECC_Visibility, Qc);
		const bool bS = W->LineTraceSingleByChannel(Hs, A, B, ECC_Pawn, Qs);
		const bool bP = W->SweepSingleByChannel(Hp, A, B, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(20.f), Qs);
		const bool bCOk = bC && FMath::Abs(Hc.ImpactPoint.Z - P.Z) < 80.f;
		const bool bSOk = bS && FMath::Abs(Hs.ImpactPoint.Z - P.Z) < 80.f;
		const bool bPOk = bP && FMath::Abs(Hp.ImpactPoint.Z - P.Z) < 80.f;
		const bool bHole = bCOk && !bSOk, bVoid = !bCOk && !bSOk;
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
					Probe(St.TransformPosition(C + Sd * O), TEXT("run"), Ri);
					++RunPts;
				}
			}
		}
	}
	Out.Add(FString::Printf(TEXT("summary|%d|%d|%d|%d|%d|%d|%d"), Points, TilePts, RunPts, Holes, Void, Sphere, CaveRuns16.Num()));
	for (const auto& Kv : ByMesh) Out.Add(FString::Printf(TEXT("mesh|%s|%d"), *Kv.Key, Kv.Value));
	Out.Append(Lines);
	UE_LOG(LogRDCave21, Log, TEXT("RDCAVE21 holes in (%d,%d): %d points (%d tiles, %d along %d tunnels): %d holes (the triangles hold, simple collision does not), %d open, %d the sphere missed"),
		Section.X, Section.Y, Points, TilePts, RunPts, CaveRuns16.Num(), Holes, Void, Sphere);
	return Out;
}

void ARDDungeonGenerator::TickCaveExit21()
{
	// (once a play, when the start set's shell stands: its first room's capped opening takes the tower mouth's dark arch, and the castle's
	// way back is moved before it; the circle is taken away)
	if (bCaveExitDone21 || !bCave16 || !bTownLink || bTown) return;
	if (CVarRDCaveExit21.GetValueOnGameThread() == 0) { bCaveExitDone21 = true; return; }
	ARDSection* S = GetSection(FIntPoint::ZeroValue);
	if (!S || S->IsBuilding() || CastleWayBack.IsZero()) return;
	FVector ExAt; FVector2D ExOut;
	if (!S->CaveExitOf21(ExAt, ExOut))
	{
		bCaveExitDone21 = true;
		UE_LOG(LogRDCave21, Warning, TEXT("RDCAVE21 the first room has no opening free for the way out: the circle stays"));
		return;
	}
	bCaveExitDone21 = true;
	const FVector O = S->GetActorLocation();
	const FVector Out(ExOut.X, ExOut.Y, 0.f);
	// (the cap's face toward the room: its mesh's nearest X (its +X is the way out))
	float InX = 0.f, HalfW = 250.f, H = 400.f;
	if (CaveCap16)
	{
		const FBox Cb = CaveCap16->GetBoundingBox();
		InX = Cb.Min.X; HalfW = FMath::Max(Cb.GetSize().Y * 0.5f, 100.f); H = FMath::Max(Cb.GetSize().Z, 200.f);
	}
	const FVector Face = O + ExAt + Out * (InX - 8.f);
	CaveExitAt21 = Face; CaveExitOut21 = Out;
	// (the dark arch: the tower mouth's half disc, sized to the cap's opening, standing on the floor and facing into the room)
	if (CaveDarkMesh15)
	{
		const FBox Db = CaveDarkMesh15->GetBoundingBox();
		const FVector Ds = Db.GetSize();
		// (its thin axis is its face's normal; of the other two the wider is across, the other up)
		int32 Thin = Ds.X <= Ds.Y && Ds.X <= Ds.Z ? 0 : (Ds.Y <= Ds.Z ? 1 : 2);
		const int32 A1 = Thin == 0 ? 1 : 0, A2 = Thin == 2 ? 1 : 2;
		const int32 Across = Ds[A1] >= Ds[A2] ? A1 : A2, Up = Across == A1 ? A2 : A1;
		const float K = CVarRDCaveExitScale21.GetValueOnGameThread();
		FVector Sc(1.f);
		Sc[Across] = (HalfW * 2.f * 0.72f * K) / FMath::Max(Ds[Across], 1.f);
		Sc[Up] = (H * 0.62f * K) / FMath::Max(Ds[Up], 1.f);
		Sc[Thin] = 1.f;
		// (the mesh's axes onto the world's: Thin -> -Out (facing into the room), Across -> the room's side, Up -> Z)
		FVector Ax[3]; Ax[Thin] = CVarRDCaveExitFlip21.GetValueOnGameThread() ? Out : -Out; Ax[Across] = FVector(-Out.Y, Out.X, 0.f); Ax[Up] = FVector(0.f, 0.f, 1.f);
		if (((Ax[0] ^ Ax[1]) | Ax[2]) < 0.f) Ax[Across] = -Ax[Across];          // (a right-handed frame: a turn, never a mirror)
		const FMatrix Mx(Ax[0], Ax[1], Ax[2], FVector::ZeroVector);
		const FQuat Q(Mx);
		// (its lowest point on the floor, its middle on the opening's line)
		const FVector Mid = Db.GetCenter();
		FVector LocalBottom = Mid; LocalBottom[Up] = Db.Min[Up];
		const FTransform T(Q, FVector::ZeroVector, Sc);
		const FVector At = Face - T.TransformPosition(LocalBottom);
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
	CastleWayBack = Face - Out * 150.f;
	if (CastleWayBackActor) { CastleWayBackActor->Destroy(); CastleWayBackActor = nullptr; }
	UE_LOG(LogRDCave21, Log, TEXT("RDCAVE21 the way out: the first room's opening at (%.0f, %.0f, %.0f), facing (%.2f, %.2f); F within 2.6 m of (%.0f, %.0f) takes her to %s"),
		Face.X, Face.Y, Face.Z, Out.X, Out.Y, CastleWayBack.X, CastleWayBack.Y, *WayBackName());
}

FString ARDDungeonGenerator::GetCaveExit21() const
{
	// (tests: "<laid 0/1>|<face x>|<y>|<z>|<out x>|<out y>|<way back x>|<y>|<z>|<dark arch 0/1>|<circle 0/1>")
	return FString::Printf(TEXT("%d|%.0f|%.0f|%.0f|%.3f|%.3f|%.0f|%.0f|%.0f|%d|%d"), bCaveExitDone21 && !CaveExitAt21.IsZero() ? 1 : 0, CaveExitAt21.X, CaveExitAt21.Y, CaveExitAt21.Z,
		CaveExitOut21.X, CaveExitOut21.Y, CastleWayBack.X, CastleWayBack.Y, CastleWayBack.Z, CaveExitDark21.IsValid() ? 1 : 0, CastleWayBackActor ? 1 : 0);
}
