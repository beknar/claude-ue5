// The user's list of 2026-12-17 (docs/improvements29.txt; its plan docs/improvements29_plan.md), PR 4: locks, witnesses and the
// villagers' steps. Three of the user's lines:
//  - "when breaking a lock on a chest or picking the lock on the chest in a wilderness house on a farm, the player should get a warning
//    before they break the chest and alert the farmers": the prompt at a locked box names the risk (a break is loud, a pick quiet) and
//    who would notice it (heard or seen), or "nobody near"; with someone who would, the first F only warns (its line names them) and a
//    second F within 2 s picks or breaks (rd.LockWarn29). F held is not taken: F twice is.
//  - "in a village, even when all doors are closed and there are no windows, when there is no possible line of sight, a villager can
//    notice a player stealing something": the cause was RDList14i.cpp's AlertWildFolk14, its bHeard (line 120): every person within
//    WildHearCm14 (30 m) of the box heard a pick or a break, a plain 3D distance with no trace, through any wall and shut door, indoors or
//    in bed (only its seeing traced a line). Now a pick is heard within 3 m and a break within WildHearCm14, each traced from the lock to
//    the listener's ear, counting only walls and doors (PR #288's review: tables, beds, barrels, fences and the ground had counted): a
//    village house's own mesh and its door leaves, a farm building's wall, gable and doorway pieces, their hidden window colliders and its
//    door leaf (tagged RDWall29 as they are laid), and Closed Structures' copies up there (RDHouse30, RDShell19): one wall or shut door
//    between halves the reach, two stop it. Two points up in the same Closed Structures building's lifted inside (20 km up) are traced
//    there; a line with one end up there, or between two buildings, is traced at the ground, through the shells' walls and doors
//    (rd.Hear29).
//  - "in an abandoned village, NPCs can walk through staircases leading to house doorways": the causes were the household's door point
//    (FHouse::DoorOut15, set in RDWild10.cpp's FitWildHouse 140 cm out of the doorway on the ground, before the flight that runs 8 + 42 cm a
//    step out of it, up to 6.2 m: inside the flight from its fourth step; the farmhouse's HouseDoorPt in RDWildFarm11.cpp 1.8 m out of its
//    wall, the same), every walk home ending at it (RDList14f.cpp's straight Path.Add(WildDoorOut), RDList22g.cpp's way to it and the
//    straight rest), and the walkers' height the ground's under them (RDTownGame.cpp's Step.Z = WildGroundZ + 94: their feet in the cubes).
//    Now each step cube is recorded on its chunk; the household's walk point (FHouse::DoorFoot29; the farmhouse's HouseDoorPt) is past its
//    own flight's foot, measured from that door's own cubes (the door point DoorOut15 kept for the door lamp); a walker home at the foot
//    climbs the flight's middle to its top step and goes in from there, put in after RDL29cClimbTries climbs that never reach the top; and
//    a walker climbing its own flight takes the highest step top within its feet's reach, its step along still swept but 45 cm higher (its
//    capsule's foot over the next riser; she, people, door leaves and walls still stop it), then set at the step's height; every other
//    walker keeps the ground's height (rd.Steps29). The cubes were already blocked cells of list 22's grid: they are PlaceProps with
//    collision (RDWild10.cpp's Mesh lambda; RDList22g.cpp's RDL22gBuildStep marks them). A farm's steps and flights are taken out with it
//    (RemoveWildFarm).
// Each switch 0: the rule before.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "RD/RDTown.h"
#include "RD/RDSection.h"
#include "RD/RDCombat.h"
#include "RD/RDGameInstance.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PrimitiveComponent.h"
#include "ProceduralMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList29c, Log, All);

static TAutoConsoleVariable<int32> CVarRDL29cLockWarn(TEXT("rd.LockWarn29"), 1,
	TEXT("The list of 2026-12-17, PR 4: 1 = a wild locked box's prompt names the risk and who would notice; with someone who would, the first F warns and a second F within 2 s picks or breaks; 0 = as before"));
static TAutoConsoleVariable<int32> CVarRDL29cHear(TEXT("rd.Hear29"), 1,
	TEXT("The list of 2026-12-17, PR 4: 1 = a pick is heard within 3 m, a break within WildHearCm14, traced: one wall or shut door halves the reach, two stop it; 0 = as before (everyone within WildHearCm14 hears, no trace)"));
static TAutoConsoleVariable<int32> CVarRDL29cSteps(TEXT("rd.Steps29"), 1,
	TEXT("The list of 2026-12-17, PR 4: 1 = a wild house's door point past its flight's foot, the household climbing the flight's middle, walkers' height the step under them (the door points read as a house is laid); 0 = as before"));
static bool RDL29cWarnOn() { return CVarRDL29cLockWarn.GetValueOnGameThread() != 0; }
static bool RDL29cHearOn() { return CVarRDL29cHear.GetValueOnGameThread() != 0; }
static bool RDL29cStepsOn() { return CVarRDL29cSteps.GetValueOnGameThread() != 0; }

// (a pick's reach (cm); hits along one line closer than this are one wall (a wall's two pieces, a door and its frame); a second F within
// this many seconds; the door point this far past the flight's last step (list 22's grid grows a box by 40 cm, her capsule is 34); a
// walker's feet reach a step top this far round them, and step up at most this much (a climber's swept step along is taken this much
// higher: RDTownGame.cpp's TickStep25); a household put in after this many climbs from its flight's foot that never reached the top)
static constexpr float RDL29cPickHearCm = 300.f, RDL29cMergeCm = 40.f, RDL29cAgainS = 2.f, RDL29cFootCm = 90.f, RDL29cFeetCm = 30.f, RDL29cStepUpCm = 45.f;
static constexpr int32 RDL29cClimbTries = 3;

/** a hit hearing counts as a wall: a wild wall or door (RDWall29, tagged as laid) or a Closed Structures copy of a shell up there */
static bool RDL29cIsWall(const UPrimitiveComponent* P)
{
	static const FName Wall29(TEXT("RDWall29")), House30(TEXT("RDHouse30")), Shell19(TEXT("RDShell19"));
	return P && (P->ComponentHasTag(Wall29) || P->ComponentHasTag(House30) || P->ComponentHasTag(Shell19));
}

/** a point up in a Closed Structures building's lifted inside, taken down to its shell on the ground */
static FVector RDL29cLow(const FVector& P)
{
	return P.Z > ARDSection::Far30Up * 0.5 ? P - FVector(0.0, 0.0, ARDSection::Far30Up) : P;
}

static FString RDL29cNames(const TArray<FString>& N)
{
	if (N.Num() == 0) return FString();
	if (N.Num() == 1) return N[0];
	if (N.Num() == 2) return N[0] + TEXT(" and ") + N[1];
	return FString::Printf(TEXT("%s, %s and %d more"), *N[0], *N[1], N.Num() - 2);
}

/** a wild container by its key, or by its place (within 2 cm), and its chunk */
static const ARDWildChunk::FDoor* RDL29cBox(const ARDDungeonGenerator& G, int64 Key, const FVector* At, const ARDWildChunk** OutC)
{
	for (const auto& Kv : G.WildChunks)
	{
		const ARDWildChunk* C = Kv.Value;
		if (!IsValid(C)) continue;
		for (const ARDWildChunk::FDoor& D : C->Doors)
			if (D.bBox && (At ? FVector::DistSquared(D.At, *At) < 4.0 : D.Key == Key))
			{
				if (OutC) *OutC = C;
				return &D;
			}
	}
	return nullptr;
}

// ================================================================================================ hearing
int32 ARDDungeonGenerator::WildWallsBetween29(const FVector& A, const FVector& B, const FVector& BoxAt) const
{
	UWorld* W = GetWorld();
	if (!W || FVector::DistSquared(A, B) < 1.0) return 0;
	WildWayBlocked14(A, A + FVector(0.f, 0.f, 5.f), 0.f, nullptr);          // (makes this frame's WildPass14: the people, animals and piles)
	FCollisionQueryParams Q(SCENE_QUERY_STAT(RDWildHear29), false);
	Q.AddIgnoredActors(WildPass14);
	if (PlayerCombat && PlayerCombat->GetOwner()) Q.AddIgnoredActor(PlayerCombat->GetOwner());
	// (the box's own parts: its base and lid or doors, never a wall between)
	const ARDWildChunk* Bc = nullptr;
	if (const ARDWildChunk::FDoor* D = RDL29cBox(*this, 0, &BoxAt, &Bc))
		if (USceneComponent* Pv = D->Pivot.Get())
		{
			USceneComponent* Par = Pv->GetAttachParent();
			USceneComponent* Base = Par && Bc && Par != static_cast<USceneComponent*>(Bc->Ground.Get()) ? Par : Pv;
			TArray<USceneComponent*> Kids;
			Base->GetChildrenComponents(true, Kids);
			Kids.Add(Base);
			for (USceneComponent* K : Kids) if (const UPrimitiveComponent* Pc = Cast<UPrimitiveComponent>(K)) Q.AddIgnoredComponent(Pc);
		}
	FCollisionObjectQueryParams O;
	O.AddObjectTypesToQuery(ECC_WorldStatic);
	O.AddObjectTypesToQuery(ECC_WorldDynamic);
	// (an object query's multi trace gives every shape it enters (CollisionQueryFilterCallback.cpp: a block becomes a touch in a multi
	// object query); only walls and doors counted (RDL29cIsWall: furniture, fences, hay, the steps and the ground stop no sound); each way,
	// its entries merged within RDL29cMergeCm; the more of the two ways (a line that starts inside a piece misses that piece one way))
	auto Count = [&](const FVector& P0, const FVector& P1) -> int32
	{
		TArray<FHitResult> Hits;
		W->LineTraceMultiByObjectType(Hits, P0, P1, O, Q);
		TArray<float> Ds;
		for (const FHitResult& H : Hits) if (!H.bStartPenetrating && H.Distance > 1.f && RDL29cIsWall(H.GetComponent())) Ds.Add(H.Distance);
		Ds.Sort();
		int32 N = 0; float Last = -1e9f;
		for (const float D : Ds) { if (D - Last > RDL29cMergeCm) ++N; Last = D; }
		return N;
	};
	return FMath::Max(Count(A, B), Count(B, A));
}

bool ARDDungeonGenerator::WildHearsAt29(const FVector& Ear, const FVector& At, bool bBreak, int32& Walls, float& Dist, float& Reach) const
{
	// (her lock at At (a box's place on its floor), a listener whose body's middle is at Ear: both up in the same lifted inside, traced up
	// there (its inner doors and the copies of its shell); else each taken down to the ground's shells (a line out of a lifted inside crosses
	// its shell on the ground: PR #288's review); heard within the reach, halved by one wall or shut door, stopped by two)
	const double Half30 = ARDSection::Far30Up * 0.5;
	bool bUpThere = false;
	if (Ear.Z > Half30 && At.Z > Half30)
		for (int32 Ri = 0; Ri < WildBlds17.Num() && !bUpThere; ++Ri)
			bUpThere = WildBlds17[Ri].bFar30 && WildInsideXY19(Ri, Ear, 20.f) && WildInsideXY19(Ri, At, 20.f);
	const FVector E = bUpThere ? Ear : RDL29cLow(Ear), S = bUpThere ? At : RDL29cLow(At);
	Dist = FVector::Dist(E, S);
	const float Full = bBreak ? WildHearCm14 : RDL29cPickHearCm;
	Walls = -1; Reach = Full;
	if (Dist > Full) return false;
	Walls = WildWallsBetween29(S + FVector(0.f, 0.f, 80.f), E + FVector(0.f, 0.f, 70.f), At);
	Reach = Walls <= 0 ? Full : Walls == 1 ? Full * 0.5f : 0.f;
	return Dist <= Reach;
}

bool ARDDungeonGenerator::WildHeard29(const ARDTownsfolk* T, const FVector& At, float D) const
{
	if (!RDL29cHearOn() || !T) return D <= WildHearCm14;          // (the rule before: everyone within WildHearCm14)
	int32 Walls = 0; float Dist = 0.f, Reach = 0.f;
	// (a pick by a picker, else a break: as WildLockInteract14 chooses)
	return WildHearsAt29(T->GetActorLocation(), At, !LockPickers.Contains(CurrentHero), Walls, Dist, Reach);
}

void ARDDungeonGenerator::WildNoticers29(const ARDWildChunk* C, int32 Index, TArray<FString>& Hear, TArray<FString>& See, TArray<FString>* Lines) const
{
	// (who would turn on her if the lock went now: AlertWildFolk14's own two rules, heard or seen)
	const AActor* Her = PlayerCombat ? PlayerCombat->GetOwner() : nullptr;
	if (!Her || !C || !C->Doors.IsValidIndex(Index)) return;
	const FVector At = C->Doors[Index].At;
	const bool bBreak = !LockPickers.Contains(CurrentHero);
	const FVector Hc = Her->GetActorLocation() + FVector(0, 0, 40.f);
	const bool bStealth29 = PlayerCombat->IsStealthed();
	const TArray<ARDTownsfolk*>& All = WildPeople14();
	for (int32 I = 0; I < All.Num(); ++I)
	{
		ARDTownsfolk* T = All[I];
		if (!IsValid(T) || T->IsWildDead14() || T->IsWildHostile14() || (T->WildSiteCage.IsValid() && !T->bWildGiven)) continue;
		const FVector L = T->GetActorLocation();
		const float D = FVector::Dist(L, At), Dl = FVector::Dist(RDL29cLow(L), RDL29cLow(At)), Dh = FVector::Dist(L, Hc);
		if (FMath::Min(D, Dl) > WildHearCm14 + 100.f && Dh > WildSeeCm14 + 100.f) continue;
		const bool bHear = WildHeard29(T, At, D);
		const bool bSee = !bHear && !bStealth29 && Dh <= WildSeeCm14 && !T->IsWildIndoors() && !T->IsInBed() && WildSeesHer14(L + FVector(0, 0, 70.f));
		const FString Who = T->Title.IsEmpty() ? FString(TEXT("someone")) : T->Title;
		if (bHear) Hear.Add(Who); else if (bSee) See.Add(Who);          // (as AlertWildFolk14: heard first)
		if (Lines)
		{
			int32 W = -1; float Ds = D, Rc = WildHearCm14;
			if (RDL29cHearOn()) WildHearsAt29(L, At, bBreak, W, Ds, Rc);
			Lines->Add(FString::Printf(TEXT("who|%d|%s|%d|%d|%.0f|%d|%.0f|%d|%d|%.0f"), I, *Who, bHear ? 1 : 0, bSee ? 1 : 0, Ds, W, Rc,
				T->IsWildIndoors() ? 1 : 0, T->IsInBed() ? 1 : 0, Dh));
		}
	}
}

// ================================================================================================ the warning
FString ARDDungeonGenerator::WildLockDescribe29(const ARDWildChunk* C, int32 Index) const
{
	const ARDWildChunk::FDoor& D = C->Doors[Index];
	const FString Base = WildLockDescribe14(D.Kind);
	const bool bPick = LockPickers.Contains(CurrentHero), bBreak = !bPick && LockBreakers.Contains(CurrentHero);
	if (!RDL29cWarnOn() || (!bPick && !bBreak)) return Base;
	// (asked every frame the prompt shows: kept a quarter second for the same box and hero)
	const float Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	if (LockDescKey29 == D.Key && LockDescHero29 == CurrentHero && Now >= LockDescAt29 && Now - LockDescAt29 < 0.25f) return LockDesc29;
	TArray<FString> Hear, See;
	WildNoticers29(C, Index, Hear, See, nullptr);
	FString Risk = bBreak ? TEXT("loud") : TEXT("quiet");
	if (Hear.Num() == 0 && See.Num() == 0) Risk += TEXT(", nobody near");
	if (Hear.Num() > 0) Risk += FString::Printf(TEXT(", %s will hear"), *RDL29cNames(Hear));
	if (See.Num() > 0) Risk += FString::Printf(TEXT(", %s can see you"), *RDL29cNames(See));
	LockDesc29 = Base + TEXT(": ") + Risk;
	LockDescKey29 = D.Key; LockDescHero29 = CurrentHero; LockDescAt29 = Now;
	return LockDesc29;
}

bool ARDDungeonGenerator::WildLockGate29(ARDWildChunk* C, int32 Index)
{
	// (true: this F only warned. With nobody who would notice, or a second F at the same box within RDL29cAgainS, the pick or break goes on)
	if (!RDL29cWarnOn() || !C || !C->Doors.IsValidIndex(Index) || !PlayerCombat || !GetWorld()) return false;
	const ARDWildChunk::FDoor& D = C->Doors[Index];
	const bool bPick = LockPickers.Contains(CurrentHero);
	if (!bPick && !LockBreakers.Contains(CurrentHero)) return false;
	if (bPick && WildPickKey14 == D.Key && WildPickUntil14 > 0.f) return false;          // (a pick under way: as before)
	TArray<FString> Hear, See;
	WildNoticers29(C, Index, Hear, See, nullptr);
	const float Now = GetWorld()->GetTimeSeconds();
	if (Hear.Num() == 0 && See.Num() == 0) { LockWarnKey29 = -1; ++LockWarnsNobody29; return false; }
	if (LockWarnKey29 == D.Key && Now >= LockWarnAt29 && Now - LockWarnAt29 <= RDL29cAgainS) { LockWarnKey29 = -1; ++LockWarnsTaken29; return false; }
	TArray<FString> Parts;
	if (Hear.Num() > 0) Parts.Add(FString::Printf(TEXT("%s will hear"), *RDL29cNames(Hear)));
	if (See.Num() > 0) Parts.Add(FString::Printf(TEXT("%s can see you"), *RDL29cNames(See)));
	LastLockWarn29 = FString::Printf(TEXT("Careful: %s. F again to %s the lock of the %s"), *FString::Join(Parts, TEXT(", ")), bPick ? TEXT("pick") : TEXT("break"), *D.Kind.ToString());
	LockWarnKey29 = D.Key; LockWarnAt29 = Now; ++LockWarns29;
	PlayerCombat->ShowMessage(LastLockWarn29);
	UE_LOG(LogRDList29c, Log, TEXT("RDLOCKWARN29 %s"), *LastLockWarn29);
	return true;
}

// ================================================================================================ the steps
void ARDDungeonGenerator::NoteWildStep29(ARDWildChunk* C, const FTransform& W, const UStaticMesh* M)
{
	// (each step as a box: its middle and turn, its half sizes (cm) in the scale)
	if (!C || !M) return;
	const FBox B = M->GetBoundingBox();
	C->Steps29.Add(FTransform(W.GetRotation(), W.TransformPosition(B.GetCenter()), B.GetExtent() * W.GetScale3D().GetAbs()));
}

FVector ARDDungeonGenerator::WildStairFoot29(ARDWildChunk* C, const FVector& Pt, const FVector& Out, int32 FirstStep)
{
	// (this door's own steps (C's Steps29 from FirstStep: those laid for it, PR #288's review: a facing neighbour's or a back door's flight on
	// the same line was taken), along the line through the door point Pt the outward way Out (within 60 cm of it across, turned along it):
	// the point moved RDL29cFootCm past the last one's outer face, on the ground; the flight kept (its foot and the top of the step by the
	// door), also with rd.Steps29 0 (for the tests: nobody reads it then) when the point is left where it was)
	if (!C) return Pt;
	const FVector Ow = Out.GetSafeNormal2D();
	if (Ow.IsNearlyZero()) return Pt;
	const FVector Sd(-Ow.Y, Ow.X, 0.f);
	float Far = -1e9f, Near = 1e9f;
	FVector Top = FVector::ZeroVector;
	for (int32 Si = FMath::Max(FirstStep, 0); Si < C->Steps29.Num(); ++Si)
	{
		const FTransform& S = C->Steps29[Si];
		const FVector Ax = S.GetRotation().GetAxisX().GetSafeNormal2D();
		if (FMath::Abs(FVector::DotProduct(Ax, Ow)) < 0.95f) continue;
		const FVector Dv = S.GetLocation() - Pt;
		const float Along = (float)FVector::DotProduct(Dv, Ow), Across = FMath::Abs((float)FVector::DotProduct(Dv, Sd));
		if (Across > 60.f || Along < -700.f || Along > 700.f) continue;
		const float Hx = (float)S.GetScale3D().X;
		Far = FMath::Max(Far, Along + Hx);
		if (Along - Hx < Near) { Near = Along - Hx; Top = FVector(S.GetLocation().X, S.GetLocation().Y, S.GetLocation().Z + S.GetScale3D().Z); }
	}
	if (Far < -1e8f) return Pt;
	FVector Foot = Pt;
	if (Far + RDL29cFootCm > 0.f) { Foot = Pt + Ow * (Far + RDL29cFootCm); Foot.Z = WildGroundZ(FVector(Foot.X, Foot.Y, 0.0)); }
	ARDWildChunk::FStair29 St; St.Foot = Foot; St.Top = Top;
	C->Stairs29.Add(St);
	return RDL29cStepsOn() ? Foot : Pt;
}

FVector ARDDungeonGenerator::WildStairTopFor29(const FVector& DoorOut) const
{
	if (!RDL29cStepsOn()) return FVector::ZeroVector;
	for (const auto& Kv : WildChunks)
	{
		const ARDWildChunk* C = Kv.Value;
		if (!IsValid(C)) continue;
		for (const ARDWildChunk::FStair29& St : C->Stairs29)
			if (FVector::Dist2D(St.Foot, DoorOut) < 5.f) return St.Top;
	}
	return FVector::ZeroVector;
}

float ARDDungeonGenerator::WildWalkZ29(const FVector& At, float FeetZ, bool& bOnStair) const
{
	// (the ground's height, or the highest step top within RDL29cFeetCm of the point that is at most RDL29cStepUpCm over its feet: up a
	// flight a step at a time, its feet never in a cube; a step's chunk is its house's, which can lie past this chunk's edge)
	bOnStair = false;
	const float G = WildGroundZ(At);
	if (!RDL29cStepsOn() || WildChunkM <= 0.f) return G;
	float Best = G;
	const double Cm = WildChunkM * 100.0;
	const int32 Cx = FMath::FloorToInt(At.X / Cm), Cy = FMath::FloorToInt(At.Y / Cm);
	const double Fx = At.X - Cx * Cm, Fy = At.Y - Cy * Cm, Edge = 1500.0;
	for (int32 I = -1; I <= 1; ++I)
		for (int32 J = -1; J <= 1; ++J)
		{
			if ((I < 0 && Fx > Edge) || (I > 0 && Fx < Cm - Edge) || (J < 0 && Fy > Edge) || (J > 0 && Fy < Cm - Edge)) continue;
			const TObjectPtr<ARDWildChunk>* Cp = WildChunks.Find(FIntPoint(Cx + I, Cy + J));
			const ARDWildChunk* C = Cp ? Cp->Get() : nullptr;
			if (!IsValid(C) || C->Steps29.Num() == 0) continue;
			for (const FTransform& S : C->Steps29)
			{
				const FVector Dv = At - S.GetLocation();
				const FVector Ax = S.GetRotation().GetAxisX(), Ay = S.GetRotation().GetAxisY();
				if (FMath::Abs(Dv.X * Ax.X + Dv.Y * Ax.Y) > S.GetScale3D().X + RDL29cFeetCm || FMath::Abs(Dv.X * Ay.X + Dv.Y * Ay.Y) > S.GetScale3D().Y + RDL29cFeetCm) continue;
				const float TopZ = (float)(S.GetLocation().Z + S.GetScale3D().Z);
				if (TopZ > FeetZ + RDL29cStepUpCm || TopZ <= Best) continue;
				Best = TopZ;
			}
		}
	bOnStair = Best > G + 2.f;
	return Best;
}

bool ARDDungeonGenerator::WildStairClimb29(ARDTownsfolk* T, const FVector& L)
{
	// (home at evening: at its stair's foot it walks up the flight's middle to the top step; there it goes in)
	if (!T || !RDL29cStepsOn() || T->WildStairTop29.IsZero()) return false;
	const FVector Top = T->WildStairTop29;
	if (FVector::Dist2D(L, Top) < 120.f && FMath::Abs(L.Z - 94.f - Top.Z) < 80.f)
	{
		T->Path.Reset();
		T->SetActorLocation(T->WildIn);
		T->bWildIndoors = true; T->HomeFails = 0; T->StairFails29 = 0; T->bClimb29 = false;
		++WildStairIns29;
		return true;
	}
	if (FVector::Dist2D(L, T->WildDoorOut) < 150.f)
	{
		T->Path.Reset();
		// (PR #288's review: a walker that cannot get up was sent up again on every retry, and the put-in after three stops was never reached:
		// after RDL29cClimbTries climbs that never reached the top, in, as a walker stopped on its way is)
		if (++T->StairFails29 > RDL29cClimbTries)
		{
			T->SetActorLocation(T->WildIn);
			T->bWildIndoors = true; T->HomeFails = 0; T->StairFails29 = 0; T->bClimb29 = false;
			++WildStairPutIns29;
			return true;
		}
		// (onto the foot first, then up the flight's middle: from the side it would meet a step's riser)
		T->Path.Add(T->WildDoorOut);
		T->Path.Add(FVector(Top.X, Top.Y, Top.Z + 94.f));
		T->bClimb29 = true;
		++WildStairClimbs29;
		return true;
	}
	return false;
}

bool ARDDungeonGenerator::WildNearHomeDoor29(const ARDTownsfolk* T) const
{
	// (list 22's walk home: there at the door point, or (rd.Steps29) on its flight's top)
	if (!T) return false;
	const FVector L = T->GetActorLocation();
	if (FVector::Dist2D(L, T->WildDoorOut) <= 150.f) return true;
	return RDL29cStepsOn() && !T->WildStairTop29.IsZero() && FVector::Dist2D(L, T->WildStairTop29) <= 150.f;
}

// ================================================================================================ tests
TArray<FString> ARDDungeonGenerator::GetWildSteps29(FVector At, float R) const
{
	// ("steps29|<rd.Steps29>|<climbs begun>|<gone in from the top>|<put in after RDL29cClimbTries climbs>", then "step|<cx>|<cy>|<cz>|<yaw>|
	// <half x (along the way out)>|<half y>|<half z>" for each step cube within R (cm, plan) of At, "stair|<foot x>|<y>|<z>|<top x>|<y>|<z (the
	// top step's face)>" for each flight)
	TArray<FString> Out;
	Out.Add(FString::Printf(TEXT("steps29|%d|%d|%d|%d"), RDL29cStepsOn() ? 1 : 0, WildStairClimbs29, WildStairIns29, WildStairPutIns29));
	for (const auto& Kv : WildChunks)
	{
		const ARDWildChunk* C = Kv.Value;
		if (!IsValid(C)) continue;
		for (const FTransform& S : C->Steps29)
			if (FVector::Dist2D(S.GetLocation(), At) <= R)
				Out.Add(FString::Printf(TEXT("step|%.1f|%.1f|%.1f|%.2f|%.1f|%.1f|%.1f"), S.GetLocation().X, S.GetLocation().Y, S.GetLocation().Z, S.Rotator().Yaw,
					S.GetScale3D().X, S.GetScale3D().Y, S.GetScale3D().Z));
		for (const ARDWildChunk::FStair29& St : C->Stairs29)
			if (FVector::Dist2D(St.Foot, At) <= R)
				Out.Add(FString::Printf(TEXT("stair|%.0f|%.0f|%.0f|%.0f|%.0f|%.0f"), St.Foot.X, St.Foot.Y, St.Foot.Z, St.Top.X, St.Top.Y, St.Top.Z));
	}
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetLockNoticers29(FVector From) const
{
	// ("box|<key>|<kind>|<break>|<x>|<y>|<z>|<locked>|<the prompt>" for the box F reaches from From, then a line a person who could:
	// "who|<i (GetWildPerson14's)>|<title>|<hears>|<sees>|<distance to the lock (3D; at the shells)>|<walls (-1 not traced)>|<reach>|<indoors>|
	// <in bed>|<distance to her>"; "none" when F reaches no box)
	TArray<FString> Out;
	int32 I = -1;
	const ARDWildChunk* C = WildDoorNear(From, 190.f, I);
	if (!C || !C->Doors.IsValidIndex(I) || !C->Doors[I].bBox) { Out.Add(TEXT("none")); return Out; }
	const ARDWildChunk::FDoor& D = C->Doors[I];
	const bool bLocked = IsWildBoxLocked14(D.Kind, D.Key);
	Out.Add(FString::Printf(TEXT("box|%lld|%s|%d|%.0f|%.0f|%.0f|%d|%s"), D.Key, *D.Kind.ToString(), LockPickers.Contains(CurrentHero) ? 0 : 1, D.At.X, D.At.Y, D.At.Z,
		bLocked ? 1 : 0, *(bLocked ? WildLockDescribe29(C, I) : FString())));
	TArray<FString> Hear, See;
	WildNoticers29(C, I, Hear, See, &Out);
	return Out;
}

FString ARDDungeonGenerator::GetWildHear29(FVector Ear, int64 BoxKey, bool bBreak) const
{
	// ("<heard>|<walls (-1 not traced: out of reach)>|<distance (3D; at the shells)>|<reach>|<rd.Hear29>": a listener whose body's middle
	// is at Ear, the box's lock picked (bBreak false) or broken, by the rule now in force; "none" for no such box)
	const ARDWildChunk::FDoor* D = RDL29cBox(*this, BoxKey, nullptr, nullptr);
	if (!D) return TEXT("none");
	int32 W = -1; float Ds = 0.f, Rc = 0.f;
	bool bHeard = WildHearsAt29(Ear, D->At, bBreak, W, Ds, Rc);
	if (!RDL29cHearOn()) { Ds = FVector::Dist(Ear, D->At); Rc = WildHearCm14; bHeard = Ds <= Rc; }
	return FString::Printf(TEXT("%d|%d|%.0f|%.0f|%d"), bHeard ? 1 : 0, W, Ds, Rc, RDL29cHearOn() ? 1 : 0);
}

bool ARDDungeonGenerator::ResetWildBox29(int64 Key)
{
	// (a test's box shut and locked again: no longer kept looted, its lid or doors closed)
	if (URDGameInstance* GI = URDGameInstance::Of(this)) GI->WildKilled.Remove(Key);
	if (WildPickKey14 == Key) { WildPickUntil14 = -1.f; WildPickKey14 = -1; }
	if (LockWarnKey29 == Key) LockWarnKey29 = -1;
	LockDescKey29 = -1;
	for (const auto& Kv : WildChunks)
	{
		ARDWildChunk* C = Kv.Value;
		if (!IsValid(C)) continue;
		for (ARDWildChunk::FDoor& D : C->Doors)
		{
			if (!D.bBox || D.Key != Key) continue;
			D.Alpha = D.Target = 0.f;
			if (USceneComponent* P = D.Pivot.Get()) P->SetRelativeRotation(D.Closed);
			if (USceneComponent* P2 = D.Pivot2.Get()) P2->SetRelativeRotation(D.Closed2);
			return true;
		}
	}
	return false;
}
