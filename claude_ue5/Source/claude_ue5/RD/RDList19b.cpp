// The user's of 2026-11-29 (docs/improvements19_plan.md, piece 3): the wilds' closed buildings their own space, as the towns' are (RDBuilding17.cpp).
//   - While she is in a wild building of Closed Structures (its level laid) within its walls, its doors shut and still, nothing outside it
//     is drawn for her: the chunks, the people, the animals, the far land and the sky (her player controller's hidden lists; only what this
//     added is taken back out, so every other rule that hides and shows things keeps working underneath). With a door moving or open the
//     outside is drawn again. rd.Isolate17 0: never; 2: whatever the doors (the tests).
//   - What stands within its walls stays: judged flat in the building's turned frame (a farm building stands at a turn: a box would take in
//     the yard), 60 cm out from them. A village house is the pack's one mesh, whose middle is its own, so it stays drawn as it is.
//   - A farm building of the town's kit is instances of its farm's shared batches (walls, roof, floor), hidden whole with the yard: its
//     shell is recorded as laid (RecordWildShell19, between the building's start and its furniture) and the building's level lays a copy,
//     shown while she is isolated, stopping only the camera (as the towns' copy).
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "RD/RDSection.h"
#include "EngineUtils.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList19b, Log, All);

void ARDDungeonGenerator::RecordWildShell19(int32 Ri, const TMap<FString, TWeakObjectPtr<UInstancedStaticMeshComponent>>& Batch, const TMap<FString, int32>& Snap0, const TArray<const UStaticMesh*>* Only)
{
	// (called three times for a building: its walls and roof as they are laid; what its furniture leaves in the farm's batches (the oven and
	// the fireplace, Only); and what it lays after its furniture is taken (a barn's stall fence, in the batch of the yard's fences) (PR #159's
	// review: hidden with the yard, the barn's fence vanished round her and its collision stayed))
	// (the instances the farm's batches gained since the building began: its plinth, floor, walls, pillars, roof and gables; the hidden
	// collider boxes (the batch key's last field "1": unseen) left out)
	if (!WildBlds17.IsValidIndex(Ri)) return;
	FWildBld17& B = WildBlds17[Ri];
	for (const TPair<FString, TWeakObjectPtr<UInstancedStaticMeshComponent>>& Kv : Batch)
	{
		const UInstancedStaticMeshComponent* Is = Kv.Value.Get();
		if (!Is || !Is->GetStaticMesh() || Kv.Key.EndsWith(TEXT("|1"))) continue;
		if (Only && !Only->Contains(Is->GetStaticMesh())) continue;
		const int32* S0 = Snap0.Find(Kv.Key);
		const int32 From = S0 ? *S0 : 0, To = Is->GetInstanceCount();
		if (To <= From) continue;
		FWildPiece17& P = B.Shell19.FindOrAdd(Kv.Key);
		P.Mesh = Is->GetStaticMesh(); P.Mat = Is->GetMaterial(0); P.bCol = false;
		for (int32 I = From; I < To; ++I) { FTransform T; if (Is->GetInstanceTransform(I, T, true)) { P.T.Add(T); ++B.NShell19; } }
	}
}

void ARDDungeonGenerator::LayWildShell19(int32 Ri, AActor* A, USceneComponent* Root, double Up)
{
	// (in the building's level: the copy, hidden and stopping nothing until she is isolated)
	// (the user's of 2026-11-30: up there (Up, RDList30.cpp) the whole copy, shown and solid always: its floor, oven and fireplace were lifted
	// up there in the farm's batches too, but those are hidden whole with the yard while she is isolated (their middle is the farm's): the
	// copy draws them (w30b's barn had no floor))
	WildShell19.Reset();
	if (!WildBlds17.IsValidIndex(Ri) || !A || !Root) return;
	const FVector UpV(0.0, 0.0, Up);
	for (const TPair<FString, FWildPiece17>& Kv : WildBlds17[Ri].Shell19)
	{
		const FWildPiece17& P = Kv.Value;
		if (!P.Mesh || P.T.Num() == 0) continue;
		TArray<FTransform> Ts;
		for (const FTransform& T : P.T)
		{
			FTransform X = T; X.AddToTranslation(UpV); Ts.Add(X);
		}
		if (Ts.Num() == 0) continue;
		UInstancedStaticMeshComponent* H = NewObject<UInstancedStaticMeshComponent>(A);
		H->SetStaticMesh(P.Mesh);
		if (P.Mat) H->SetMaterial(0, P.Mat);
		H->SetMobility(EComponentMobility::Movable);          // (seen through as the towns' copy is: RDList19c.cpp)
		H->SetupAttachment(Root);
		H->SetCollisionResponseToAllChannels(ECR_Ignore);
		H->SetCollisionResponseToChannel(ECC_Camera, ECR_Block);
		H->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (Up > 0.0) { H->SetCollisionProfileName(TEXT("BlockAll")); H->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); }
		else H->SetVisibility(false);
		H->ComponentTags.Add(TEXT("RDShell19"));
		H->RegisterComponent();
		for (const FTransform& T : Ts) H->AddInstance(T, true);
		A->AddInstanceComponent(H);
		WildShell19.Add(H);
	}
}

bool ARDDungeonGenerator::WildInsideXY19(int32 Ri, const FVector& P, float Pad) const
{
	if (!WildBlds17.IsValidIndex(Ri)) return false;
	const FWildBld17& B = WildBlds17[Ri];
	const FVector L = FRotator(0.f, -B.Yaw, 0.f).RotateVector(P - B.O);
	return L.X > B.Mn.X - Pad && L.X < B.Mx.X + Pad && L.Y > B.Mn.Y - Pad && L.Y < B.Mx.Y + Pad;
}

int32 ARDDungeonGenerator::WildDoorsOpen19(int32 Ri) const
{
	// (its doors: the chunk's doors (not its containers) in its walls, 80 cm out; one moving or open counts)
	if (!WildBlds17.IsValidIndex(Ri)) return 0;
	const ARDWildChunk* C = WildBlds17[Ri].C.Get();
	if (!C) return 0;
	int32 N = 0;
	for (const ARDWildChunk::FDoor& D : C->Doors)
		if (!D.bBox && WildInsideXY19(Ri, D.At, 80.f) && (D.Target > 0.f || D.Alpha > 0.01f)) ++N;
	return N;
}

bool ARDDungeonGenerator::WantWildIsolation19(const FVector& Her) const
{
	const IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("rd.Isolate17"));
	const int32 Mode = V ? V->GetInt() : 1;
	if (Mode == 0 || InWild17 < 0 || !WildActor17.IsValid() || !WildBlds17.IsValidIndex(InWild17)) return false;
	if (!WildRoomAt17(InWild17, Her, -20.f)) return false;          // (within its walls, not in its doorway)
	if (WildBlds17[InWild17].bFar30) return true;          // (the user's of 2026-11-30: up there nothing outside is ever drawn)
	return Mode == 2 || WildDoorsOpen19(InWild17) == 0;
}

void ARDDungeonGenerator::IsolateWild19(bool bOn)
{
	APlayerController* Pc = UGameplayStatics::GetPlayerController(this, 0);
	if (Pc)
	{
		if (WildIso19Actors.Num() > 0) Pc->HiddenActors.RemoveAll([this](const TObjectPtr<AActor>& A) { return A && WildIso19Actors.Contains(TWeakObjectPtr<AActor>(A.Get())); });
		if (WildIso19Comps.Num() > 0) Pc->HiddenPrimitiveComponents.RemoveAll([this](const TWeakObjectPtr<UPrimitiveComponent>& C) { return C.IsValid() && WildIso19Comps.Contains(C); });
	}
	WildIso19Actors.Reset(); WildIso19Comps.Reset();
	const bool bWas = bWildIso19;
	bWildIso19 = false;
	APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0);
	AActor* Lv = WildActor17.Get();
	const int32 Ri = InWild17;
	if (bOn && Pc && Her && Lv && WildBlds17.IsValidIndex(Ri))
	{
		auto Ours = [Her, Lv](const AActor* A)
		{
			for (const AActor* X = A; X; X = X->GetAttachParentActor()) if (X == Her || X == Lv) return true;
			return false;
		};
		const AActor* Ws = GetWorld()->GetWorldSettings();
		for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		{
			AActor* A = *It;
			if (!A || Ours(A) || A->IsA<APlayerController>()) continue;
			// (the chunks, the generator and the world's settings hold things of every place: judged component by component)
			if (A->IsA<ARDWildChunk>() || A == this || A == Ws || A->IsA<ARDSection>())
			{
				TInlineComponentArray<UPrimitiveComponent*> Ps(A);
				for (UPrimitiveComponent* C : Ps)
				{
					if (!C || !C->IsVisible() || WildInsideXY19(Ri, C->Bounds.Origin, 60.f)) continue;
					WildIso19Comps.Add(C); Pc->HiddenPrimitiveComponents.Add(C);
				}
				continue;
			}
			if (!A->FindComponentByClass<UPrimitiveComponent>() || WildInsideXY19(Ri, A->GetActorLocation(), 60.f)) continue;
			WildIso19Actors.Add(A); Pc->HiddenActors.Add(A);
		}
		bWildIso19 = true;
		if (!bWas) ++WildIso19Times;
	}
	const bool bFar = WildBlds17.IsValidIndex(Ri) && WildBlds17[Ri].bFar30;          // (up there its copy is its walls: always shown and solid)
	for (const TWeakObjectPtr<UInstancedStaticMeshComponent>& W : WildShell19) if (UInstancedStaticMeshComponent* C = W.Get())
	{
		if (bFar) continue;
		C->SetVisibility(bWildIso19);
		C->SetCollisionEnabled(bWildIso19 ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
	}
	if (bWas != bWildIso19) UE_LOG(LogRDList19b, Log, TEXT("RDWILD19 %s: %d actors, %d components hidden, %d shell instances"), bWildIso19 ? TEXT("isolated") : TEXT("open to the wilds"),
		WildIso19Actors.Num(), WildIso19Comps.Num(), WildBlds17.IsValidIndex(Ri) ? WildBlds17[Ri].NShell19 : 0);
}

void ARDDungeonGenerator::TickWildIsolation19(float Dt, const FVector& Her)
{
	// (made again once a second while isolated: what the chunks lay meanwhile is hidden too)
	WildIso19T -= Dt;
	const bool bWant = WantWildIsolation19(Her);
	if (bWant != bWildIso19 || (bWant && WildIso19T <= 0.f)) { IsolateWild19(bWant); WildIso19T = 1.f; }
}

FString ARDDungeonGenerator::GetWildIsolation19() const
{
	// (tests: "<isolated>|<actors hidden>|<components hidden>|<shell shown>|<shell instances>|<times>|<doors open or moving>|<her building>")
	bool bShown = false;
	for (const TWeakObjectPtr<UInstancedStaticMeshComponent>& W : WildShell19) if (const UInstancedStaticMeshComponent* C = W.Get()) bShown |= C->IsVisible();
	// (why: "<within its walls>|<its doors open or moving, each at x:y:alpha:target>" (the barn of i19f was never isolated with its doors read shut))
	const APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0);
	FString Ds;
	if (WildBlds17.IsValidIndex(InWild17)) if (const ARDWildChunk* C = WildBlds17[InWild17].C.Get())
		for (const ARDWildChunk::FDoor& D : C->Doors)
			if (!D.bBox && WildInsideXY19(InWild17, D.At, 80.f)) Ds += FString::Printf(TEXT("%s%.0f:%.0f:%.2f:%.0f"), Ds.IsEmpty() ? TEXT("") : TEXT(";"), D.At.X, D.At.Y, D.Alpha, D.Target);
	int32 PcA = -1, PcC = -1;
	if (const APlayerController* Pc = UGameplayStatics::GetPlayerController(this, 0))
	{
		PcA = 0; for (const TObjectPtr<AActor>& A : Pc->HiddenActors) if (A) ++PcA;
		PcC = 0; for (const TWeakObjectPtr<UPrimitiveComponent>& C : Pc->HiddenPrimitiveComponents) if (C.IsValid()) ++PcC;
	}
	Ds += FString::Printf(TEXT("|%d|%d"), PcA, PcC);
	return FString::Printf(TEXT("%d|%d|%d|%d|%d|%d|%d|%d|%d|%s"), bWildIso19 ? 1 : 0, WildIso19Actors.Num(), WildIso19Comps.Num(), bShown ? 1 : 0,
		WildBlds17.IsValidIndex(InWild17) ? WildBlds17[InWild17].NShell19 : 0, WildIso19Times, WildDoorsOpen19(InWild17), InWild17,
		Her && WildBlds17.IsValidIndex(InWild17) && WildRoomAt17(InWild17, Her->GetActorLocation(), -20.f) ? 1 : 0, *Ds);
}
