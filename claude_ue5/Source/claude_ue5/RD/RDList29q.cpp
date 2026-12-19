// The user's list of 2026-12-17 (docs/improvements29.txt; its plan docs/improvements29_plan.md), PR 20: one special mechanic per structure
// kind, its second half (the levers and the gauntlet, the table and the hooks: RDList29p.cpp).
//  - The waves: a ward (a blue light) over the chest, and F at the chest says it holds it. Within start_m of it the defence begins: three
//    waves of the place's tier's monsters come from ring_m out, hunting her, each wave once the last has fallen; every one within 3 m of the
//    chest drains the ward. Held through the last wave, the ward lifts and the chest is hers (kept for good); the ward broken, or she gone
//    past leash_m, it fails and rises again after retry_s.
//  - The climb: the chest lifted onto the top of a stone pillar h_m high, beside the structure where nothing of it stands in the way, with a
//    spiral of ledges round the pillar: each a step (rise) over the last and every third a jump (within her step and jump heights), solid
//    boxes under the ledges' looks. She walks and jumps up; nothing puts her there (the review's second finding: scenery13's do=climb
//    teleports).
//  - The timed escape: taking the chest's things sets off a collapse (rocks falling round her) or a flood (the water rising over the place);
//    green lights mark the way out (the clearest way toward the structure's front), and she has secs to get past radius_m. Out in time is a
//    success; inside after it hurts every second until she is out.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "RD/RDCombat.h"
#include "RD/RDMonster.h"
#include "RD/RDGameInstance.h"
#include "RD/RDSection.h"
#include "ProceduralMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/Character.h"
#include "Components/CapsuleComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList29q, Log, All);

// (the pillar's half width; the ledges' inner and outer radius, where she walks on them, their thickness (cm); a ward drained by a monster
// this near the chest (cm); the rocks' fall (s) and a rock's hurt reach (cm))
static constexpr float RDL29qPillar = 200.f, RDL29qIn = 180.f, RDL29qOut = 430.f, RDL29qWalk = 360.f, RDL29qSlab = 40.f, RDL29qDrainCm = 300.f;
static constexpr float RDL29qFall = 0.9f, RDL29qRockCm = 160.f;

// ------------------------------------------------------------------------------------------------ the waves
void ARDDungeonGenerator::LayMechWaves29(ARDWildChunk* C, const FRDWildPlace& P, FRDMech29& Mc)
{
	Mc.Ward = MechNum29(Mc.Ps, TEXT("ward_hp"), 100.f);
	Mc.NextAt = -1.f;
	Mc.WardFx = MechFx29(C, Mc, MechWard29, Mc.Chest + FVector(0, 0, 20.f), MechNum29(Mc.Ps, TEXT("fx_scale"), 1.5f), Mc.State != 2);
	UE_LOG(LogRDList29q, Log, TEXT("RDMECH29 waves at site %d (%s), state %d"), P.Id, *P.Name, Mc.State);
}

void ARDDungeonGenerator::MechSpawnWave29(FRDMech29& Mc, float Now)
{
	++Mc.Wave;
	TArray<int32> Kinds29; WildKindsForTier(Mc.Tier, Kinds29);
	// (PR #298's review: a wave nobody came to is not a wave fought: the ward gutters and gathers again later, the chest still sealed)
	auto Nobody = [this, &Mc, Now](const TCHAR* Why)
	{
		--Mc.Wave; Mc.State = 3; ++Mc.Tries;
		Mc.RetryAt = Now + MechNum29(Mc.Ps, TEXT("retry_s"), 20.f);
		if (UNiagaraComponent* Nc = Mc.WardFx.Get()) Nc->Deactivate();
		if (PlayerCombat) PlayerCombat->ShowMessage(TEXT("The ward gutters: nothing answered it. It will gather again in a while"));
		UE_LOG(LogRDList29q, Warning, TEXT("RDMECH29 wave %d at site %d: none came (%s), the ward waits"), Mc.Wave + 1, Mc.Site, Why);
	};
	if (!bCombat || Kinds29.Num() == 0 || !Wild) { Nobody(TEXT("no monsters of the tier")); return; }
	FRandomStream Rs((int32)FRDWildWorld::Hash(Mc.Site, 0x2930 + Mc.Wave * 8 + Mc.Tries, Wild->Seed));
	const FRDMonsterDef& Md = Monsters[Kinds29[Rs.RandRange(0, Kinds29.Num() - 1)]];
	const int32 Nm = DifficultyCount(FMath::RoundToInt(MechNum29(Mc.Ps, TEXT("base"), 2.f)) + Mc.Wave - 1);
	const float Rr = MechNum29(Mc.Ps, TEXT("ring_m"), 20.f) * 100.f;
	const float A0 = Rs.FRandRange(0.f, 2.f * PI);
	for (int32 I = 0; I < Nm; ++I)
	{
		const float A = A0 + Rs.FRandRange(-0.7f, 0.7f);
		FVector L = Mc.Chest + FVector(FMath::Cos(A), FMath::Sin(A), 0.0) * (Rr + Rs.FRandRange(-150.f, 150.f));
		L.Z = WildGroundZ(L);
		if (ARDMonster* M = SpawnWildMonsterAt(Md, L, FMath::RadiansToDegrees(A) + 180.f, (int32)Rs.GetUnsignedInt(), Mc.Tier, 1.f, FString()))
		{
			M->bHunting = true; M->HuntUntil = Now + 600.f;
			Mc.Foes.Add(M);
		}
	}
	if (Mc.Foes.Num() == 0) { Nobody(TEXT("every spawn refused")); return; }
	if (PlayerCombat) PlayerCombat->ShowMessage(FString::Printf(TEXT("Wave %d of %d: hold the ward!"), Mc.Wave, FMath::RoundToInt(MechNum29(Mc.Ps, TEXT("waves"), 3.f))));
	if (const FName Sn = MechSound29(TEXT("ward")); !Sn.IsNone()) PlaySoundAt(Sn, Mc.Chest);
	UE_LOG(LogRDList29q, Log, TEXT("RDMECH29 wave %d at site %d: %d of %s"), Mc.Wave, Mc.Site, Mc.Foes.Num(), *Md.Name.ToString());
}

void ARDDungeonGenerator::TickMechWaves29(FRDMech29& Mc, float Dt, const FVector& Her, float Now)
{
	const float Dh = FVector::Dist2D(Her, Mc.Chest);
	const int32 Nw = FMath::Max(FMath::RoundToInt(MechNum29(Mc.Ps, TEXT("waves"), 3.f)), 1);
	if ((Mc.State == 0 || (Mc.State == 3 && Now >= Mc.RetryAt)) && Dh < MechNum29(Mc.Ps, TEXT("start_m"), 14.f) * 100.f && FMath::Abs(Her.Z - Mc.Chest.Z) < 600.f)
	{
		Mc.State = 1; Mc.Wave = 0; Mc.Ward = MechNum29(Mc.Ps, TEXT("ward_hp"), 100.f); Mc.NextAt = Now; Mc.Foes.Reset();
		++MechWaves29;
		if (UNiagaraComponent* Nc = Mc.WardFx.Get()) Nc->Activate(true);
		if (PlayerCombat) PlayerCombat->ShowMessage(TEXT("The ward over the chest flares: something is coming. Hold it!"));
	}
	if (Mc.State != 1) return;
	Mc.Foes.RemoveAll([](const TWeakObjectPtr<ARDMonster>& W) { return !W.IsValid() || W->IsDead(); });
	if (Mc.Foes.Num() == 0 && Mc.NextAt < 0.f)
	{
		if (Mc.Wave >= Nw)
		{
			// (held: the ward lifts, the chest is hers for good)
			Mc.State = 2;
			++MechWardsHeld29;
			if (URDGameInstance* GI = URDGameInstance::Of(this)) GI->WildKilled.AddUnique(MechKey29(Mc.Site, 1));
			if (UNiagaraComponent* Nc = Mc.WardFx.Get()) { Nc->Deactivate(); Nc->SetVisibility(false); }
			TownCount(TEXT("wild:ward29"));
			if (PlayerCombat) PlayerCombat->ShowMessage(TEXT("The last of them falls and the ward fades: the chest is yours"));
			if (const FName Sn = MechSound29(TEXT("solved")); !Sn.IsNone()) PlaySoundAt(Sn, Mc.Chest);
			UE_LOG(LogRDList29q, Log, TEXT("RDMECH29 ward held at site %d (%.0f left)"), Mc.Site, Mc.Ward);
			return;
		}
		Mc.NextAt = Mc.Wave == 0 ? Now : Now + 3.f;
	}
	if (Mc.NextAt >= 0.f && Now >= Mc.NextAt) { Mc.NextAt = -1.f; MechSpawnWave29(Mc, Now); }
	int32 Near = 0;
	for (const TWeakObjectPtr<ARDMonster>& W : Mc.Foes) if (W.IsValid() && FVector::Dist2D(W->GetActorLocation(), Mc.Chest) < RDL29qDrainCm) ++Near;
	Mc.Ward -= Near * MechNum29(Mc.Ps, TEXT("drain"), 2.5f) * Dt;
	const bool bGone = Dh > MechNum29(Mc.Ps, TEXT("leash_m"), 60.f) * 100.f;
	if (Mc.Ward <= 0.f || bGone || !PlayerCombat || PlayerCombat->IsDead())
	{
		Mc.State = 3; Mc.Ward = FMath::Max(Mc.Ward, 0.f); ++Mc.Tries;
		Mc.RetryAt = Now + MechNum29(Mc.Ps, TEXT("retry_s"), 20.f);
		++MechWardsBroken29;
		if (PlayerCombat) PlayerCombat->ShowMessage(bGone ? TEXT("You left the ward: it gutters and the chest stays sealed") : TEXT("The ward breaks! It will gather again in a while"));
		UE_LOG(LogRDList29q, Log, TEXT("RDMECH29 ward broken at site %d (wave %d, %s)"), Mc.Site, Mc.Wave, bGone ? TEXT("she left") : TEXT("drained"));
	}
}

// ------------------------------------------------------------------------------------------------ the climb
void ARDDungeonGenerator::LayMechClimb29(ARDWildChunk* C, const FRDWildPlace& P, const FRuinLaid& Rec, FRDMech29& Mc)
{
	const float Hc = FMath::Clamp(MechNum29(Mc.Ps, TEXT("h_m"), 7.f), 2.f, 15.f) * 100.f;
	const float Rise = FMath::Clamp(MechNum29(Mc.Ps, TEXT("rise"), 35.f), 10.f, 44.f);
	const float Jump = FMath::Clamp(MechNum29(Mc.Ps, TEXT("jump"), 60.f), Rise, 75.f);
	const int32 Every = FMath::Max(FMath::RoundToInt(MechNum29(Mc.Ps, TEXT("every"), 3.f)), 1);
	const float Step = FMath::Clamp(MechNum29(Mc.Ps, TEXT("step_deg"), 30.f), 15.f, 45.f);
	const bool bWood = Mc.Ps.FindRef(TEXT("route")) == TEXT("wood");
	// (where: the chest's own place or a ring of places round it, 7, 10 and 13 m out (away from the middle first), the first whose pillar and
	// ledges meet no laid piece and whose ground round them lies within 80 cm of the pillar's)
	FVector2D Aw = FVector2D(Mc.Chest - Mc.Mid);
	if (Aw.SizeSquared() < 1.0) Aw = FVector2D(-FMath::Cos(FMath::DegreesToRadians(P.Yaw)), -FMath::Sin(FMath::DegreesToRadians(P.Yaw)));
	Aw.Normalize();
	const float A0 = FMath::Atan2(Aw.Y, Aw.X);
	FVector Best29 = Mc.Chest; int32 BestBad = MAX_int32;
	for (int32 Ci = 0; Ci < 49 && BestBad > 0; ++Ci)
	{
		FVector Q = Mc.Chest;
		if (Ci > 0)
		{
			const int32 Ring = (Ci - 1) / 16, J = (Ci - 1) % 16;
			const float A = A0 + FMath::DegreesToRadians(22.5f) * ((J + 1) / 2) * (J % 2 ? 1.f : -1.f);
			Q += FVector(FMath::Cos(A), FMath::Sin(A), 0.0) * (700.f + 300.f * Ring);
		}
		const double G0 = WildGroundZ(Q);
		int32 Nb = 0;
		for (const float Zf : { 0.15f, 0.5f, 0.85f }) if (WildRuinInPiece(Rec, FVector(Q.X, Q.Y, G0 + 60.0 + Hc * Zf), RDL29qOut + 20.f, 100.f)) ++Nb;
		for (int32 K = 0; K < 8; ++K)
		{
			const FVector E = Q + FVector(FMath::Cos(K * PI / 4.f), FMath::Sin(K * PI / 4.f), 0.0) * RDL29qOut;
			if (FMath::Abs(WildGroundZ(E) - G0) > 80.0) ++Nb;
			FRDWSample S; Wild->Sample(E.X / 100.0, E.Y / 100.0, S, false);
			if (S.WaterKind != 0) Nb += 2;
		}
		if (Nb < BestBad) { BestBad = Nb; Best29 = Q; }
	}
	const double G0 = WildGroundZ(Best29);
	const FVector Ctr(Best29.X, Best29.Y, G0);
	Mc.Top = Ctr + FVector(0, 0, Hc);
	// (the pillar: its look and a box of its size that she stands on)
	MechBoxComp29(C, Mc, MechStone29, Ctr + FVector(0, 0, (Hc - 60.f) * 0.5f), FRotator::ZeroRotator, FVector(RDL29qPillar * 2.f, RDL29qPillar * 2.f, Hc + 60.f), false, true);
	MechBoxComp29(C, Mc, MechBox29, Ctr + FVector(0, 0, (Hc - 60.f) * 0.5f), FRotator::ZeroRotator, FVector(RDL29qPillar * 2.f, RDL29qPillar * 2.f, Hc + 60.f), true, false);
	// (the ledges: a step up each, every Every-th a jump, turning Step degrees round it from the side away from the structure)
	float Z = 0.f; int32 K = 0;
	UStaticMesh* Look = bWood && MechWood29 ? MechWood29.Get() : MechStone29.Get();
	while (Z < Hc - 0.5f && K < 80)
	{
		const float Inc = (K + 1) % Every == 0 ? Jump : Rise;
		Z = FMath::Min(Z + Inc, Hc);
		const float A = A0 + FMath::DegreesToRadians(Step * K);
		const FVector Ru(FMath::Cos(A), FMath::Sin(A), 0.0);
		const FVector Mid29 = Ctr + Ru * ((RDL29qIn + RDL29qOut) * 0.5f) + FVector(0, 0, Z - RDL29qSlab * 0.5f);
		const FRotator Ry(0.f, FMath::RadiansToDegrees(A), 0.f);
		const FVector Sz(RDL29qOut - RDL29qIn, 2.f * RDL29qWalk * FMath::Tan(FMath::DegreesToRadians(Step * 0.5f)) + 40.f, RDL29qSlab);
		MechBoxComp29(C, Mc, Look, Mid29, Ry, Sz, false, true);
		MechBoxComp29(C, Mc, MechBox29, Mid29, Ry, Sz, true, false);
		Mc.Ledges.Add(Ctr + Ru * RDL29qWalk + FVector(0, 0, Z));
		Mc.Jumps.Add(Inc > Rise + 1.f ? 1 : 0);
		++K;
	}
	// (the chest up on the top: its base moved, its F point with it)
	const int32 Di = MechChestIndex29(Mc);
	if (Di >= 0)
	{
		ARDWildChunk::FDoor& D = C->Doors[Di];
		USceneComponent* Bs = D.Pivot.Get();
		if (Bs && Bs->GetAttachParent() && Bs->GetAttachParent() != C->Ground.Get()) Bs = Bs->GetAttachParent();
		if (Bs)
		{
			const FVector Was = Bs->GetComponentLocation();
			const FVector To = FVector(Ctr.X, Ctr.Y, Mc.Top.Z);
			Bs->SetWorldLocation(To);
			D.At += To - Was;
			Mc.Chest = D.At;
		}
	}
	UE_LOG(LogRDList29q, Log, TEXT("RDMECH29 climb at site %d: a %.0f m pillar %.0f m from the chest's place, %d ledges, %d in the way"), P.Id, Hc / 100.f, FVector::Dist2D(Best29, Mc.Mid) / 100.f, Mc.Ledges.Num(), BestBad);
}

// ------------------------------------------------------------------------------------------------ the escape
void ARDDungeonGenerator::LayMechEscape29(ARDWildChunk* C, const FRDWildPlace& P, const FRuinLaid& Rec, FRDMech29& Mc)
{
	const float Rr = MechNum29(Mc.Ps, TEXT("radius_m"), 24.f);
	// (the way out: the clearest toward the structure's front (its props face the way she comes))
	const FVector Front = Mc.Mid + FVector(FMath::Cos(FMath::DegreesToRadians(P.Yaw)), FMath::Sin(FMath::DegreesToRadians(P.Yaw)), 0.0) * (Rr * 100.f);
	int32 Bad = 0;
	const FVector Uw = MechClearWay29(Rec, Mc.Chest, Front, Rr + 6.f, 50.f, Bad);
	Mc.Exit = Mc.Chest + Uw * ((Rr + 6.f) * 100.f); Mc.Exit.Z = WildGroundZ(Mc.Exit);
	for (float Dm = 2.f; Dm <= Rr + 6.01f; Dm += 4.f) { FVector Q = Mc.Chest + Uw * (Dm * 100.f); Q.Z = WildGroundZ(Q); Mc.Way.Add(Q); }
	Mc.bFlood = Mc.Ps.FindRef(TEXT("kind")) == TEXT("flood");
	UE_LOG(LogRDList29q, Log, TEXT("RDMECH29 escape at site %d (%s): the way out %d points, %d in the way, state %d"), P.Id, Mc.bFlood ? TEXT("flood") : TEXT("collapse"), Mc.Way.Num(), Bad, Mc.State);
}

FVector ARDDungeonGenerator::MechWorldWay29(const FVector& From, const FVector& Toward, float LenM, int32& Bad) const
{
	// (run i29e: laid with the structure, the caldera's way was checked against the place's own record (MechClearWay29: "0 in the way") and its
	// points ran into stone 5.5 m out; she pushed into it 64 s and never got out. This asks the world what blocks her own capsule, with every
	// piece round it laid by the time the escape begins)
	const UWorld* Wd29 = GetWorld();
	const ACharacter* Her29 = PlayerCombat ? Cast<ACharacter>(PlayerCombat->GetOwner()) : nullptr;
	const UCapsuleComponent* Cap29 = Her29 ? Her29->GetCapsuleComponent() : nullptr;
	const float Cr29 = Cap29 ? Cap29->GetScaledCapsuleRadius() : 42.f, Hh29 = Cap29 ? Cap29->GetScaledCapsuleHalfHeight() : 92.f;
	const FCollisionShape Shape29 = FCollisionShape::MakeCapsule(Cr29, Hh29);
	FCollisionQueryParams Qp29(SCENE_QUERY_STAT(RDMechWorldWay29), false);
	if (Her29) Qp29.AddIgnoredActor(Her29);
	// (the floor under a point: what blocks her there, traced down from 2.2 m over the wild ground (a pawn's top is no floor); started inside
	// something, the point is in it)
	auto FloorAt29 = [&](const FVector& Q, bool& bIn) -> double
	{
		const double Zg = WildGroundZ(Q);
		bIn = false;
		if (!Wd29) return Zg;
		FHitResult H29;
		if (Wd29->LineTraceSingleByChannel(H29, FVector(Q.X, Q.Y, Zg + 220.0), FVector(Q.X, Q.Y, Zg - 200.0), ECC_Pawn, Qp29))
		{
			if (H29.bStartPenetrating) { bIn = true; return Zg; }
			if (!Cast<APawn>(H29.GetActor())) return H29.ImpactPoint.Z;
		}
		return Zg;
	};
	FVector2D U0 = FVector2D(Toward - From);
	if (U0.SizeSquared() < 1.0) U0 = FVector2D(1.0, 0.0);
	U0.Normalize();
	const float A0 = FMath::Atan2(U0.Y, U0.X);
	FVector BestU(U0.X, U0.Y, 0.0); Bad = MAX_int32;
	for (int32 J = 0; J < 16; ++J)
	{
		const float A = A0 + FMath::DegreesToRadians(22.5f) * ((J + 1) / 2) * (J % 2 ? 1.f : -1.f);
		const FVector Uw(FMath::Cos(A), FMath::Sin(A), 0.0);
		int32 Nb = 0; bool bIn0 = false; double Zp = FloorAt29(From, bIn0);
		for (float Dm = 1.5f; Dm <= LenM + 0.01f; Dm += 1.f)
		{
			const FVector Q = From + Uw * (Dm * 100.0);
			bool bIn = false;
			const double Zf = FloorAt29(Q, bIn);
			bool bBlocked = bIn || FMath::Abs(Zf - Zp) > 60.0;
			if (!bBlocked && Wd29)
			{
				// (her capsule stood 45 cm over the floor: what she steps over is no block, a slope too steep to walk is)
				TArray<FOverlapResult> Ov29;
				Wd29->OverlapMultiByChannel(Ov29, FVector(Q.X, Q.Y, Zf + 45.0 + Hh29), FQuat::Identity, ECC_Pawn, Shape29, Qp29);
				for (const FOverlapResult& O29 : Ov29) if (O29.bBlockingHit && !Cast<APawn>(O29.GetActor())) { bBlocked = true; break; }
			}
			if (!bBlocked && Wild) { FRDWSample S; Wild->Sample(Q.X / 100.0, Q.Y / 100.0, S, false); if (S.WaterKind != 0) bBlocked = true; }
			if (bBlocked) ++Nb;
			Zp = Zf;
		}
		if (Nb < Bad) { Bad = Nb; BestU = Uw; }
		if (Bad == 0) break;
	}
	return BestU;
}

void ARDDungeonGenerator::MechStartEscape29(FRDMech29& Mc, float Secs)
{
	ARDWildChunk* C = Mc.Chunk.Get();
	if (!C) return;
	const float Now = GetWorld()->GetTimeSeconds();
	MechEndEscape29(Mc, true);
	// (the way out measured again as it begins, against what blocks her in the world (MechWorldWay29), the way laid with the structure tried
	// first; its lights go where it goes)
	if (Mc.Way.Num() > 0)
	{
		const float Lm29 = MechNum29(Mc.Ps, TEXT("radius_m"), 24.f) + 6.f;
		int32 Bad29 = 0;
		const FVector Uw29 = MechWorldWay29(Mc.Chest, Mc.Exit, Lm29, Bad29);
		Mc.WayBad = Bad29;
		Mc.Exit = Mc.Chest + Uw29 * (Lm29 * 100.f); Mc.Exit.Z = WildGroundZ(Mc.Exit);
		Mc.Way.Reset();
		for (float Dm = 2.f; Dm <= Lm29 + 0.01f; Dm += 4.f) { FVector Q = Mc.Chest + Uw29 * (Dm * 100.f); Q.Z = WildGroundZ(Q); Mc.Way.Add(Q); }
		UE_LOG(LogRDList29q, Log, TEXT("RDMECH29 escape at site %d: the way out measured in the world, %d points, %d blocked, toward (%.2f, %.2f)"), Mc.Site, Mc.Way.Num(), Bad29, Uw29.X, Uw29.Y);
	}
	Mc.State = 1; Mc.T0 = Now; Mc.T1 = Now + Secs; Mc.NextRock = Now + 0.5f; Mc.NextHurt = Now + Secs; Mc.EndAt = -1.f;
	for (const FVector& W : Mc.Way) if (UNiagaraComponent* Nc = MechFx29(C, Mc, MechWay29, W + FVector(0, 0, 30.f), 1.f, true)) Mc.Marks.Add(Nc);
	if (Mc.bFlood && MechWaterPlane29)
	{
		const float Rr = MechNum29(Mc.Ps, TEXT("radius_m"), 24.f) * 100.f;
		// (from the land's lowest round it, never the sea's floor and never more than 60 cm under the chest: run i29e's shipwreck began its
		// water at -8798 cm, the lowest of the eight points 24 m out with the sea beside it, and its picture at 3.5 s shows no flood water)
		float Lo = Mc.Chest.Z;
		for (int32 K = 0; K < 8; ++K)
		{
			const FVector E = Mc.Chest + FVector(FMath::Cos(K * PI / 4.f), FMath::Sin(K * PI / 4.f), 0.0) * Rr;
			if (Wild) { FRDWSample S; Wild->Sample(E.X / 100.0, E.Y / 100.0, S, false); if (S.WaterKind != 0) continue; }
			Lo = FMath::Min(Lo, (float)WildGroundZ(E));
		}
		Mc.WaterZ0 = FMath::Max(Lo, Mc.Chest.Z - 60.f) - 10.f;
		if (UStaticMeshComponent* Wp = MechBoxComp29(C, Mc, MechWaterPlane29, FVector(Mc.Chest.X, Mc.Chest.Y, Mc.WaterZ0), FRotator::ZeroRotator, FVector(Rr * 2.f, Rr * 2.f, 0.f), false, true))
		{
			if (WildWaterMaterial) Wp->SetMaterial(0, WildWaterMaterial);
			Wp->SetCastShadow(false);
			Mc.Water = Wp;
		}
	}
	if (PlayerCombat) PlayerCombat->ShowMessage(Mc.bFlood ? FString::Printf(TEXT("Water pours in! Get out within %d seconds: follow the green lights"), FMath::RoundToInt(Secs)) : FString::Printf(TEXT("The ground shakes and rocks begin to fall! Get out within %d seconds: follow the green lights"), FMath::RoundToInt(Secs)));
	UE_LOG(LogRDList29q, Log, TEXT("RDMECH29 escape begun at site %d: %.0f s"), Mc.Site, Secs);
}

void ARDDungeonGenerator::MechEndEscape29(FRDMech29& Mc, bool bAll)
{
	for (const TWeakObjectPtr<UNiagaraComponent>& W : Mc.Marks) if (UNiagaraComponent* Nc = W.Get()) Nc->DestroyComponent();
	Mc.Marks.Reset();
	if (!bAll) return;
	for (FRDMech29::FRock& Rk : Mc.Falling) if (UStaticMeshComponent* Sm = Rk.Comp.Get()) Sm->DestroyComponent();
	Mc.Falling.Reset();
	if (UStaticMeshComponent* Wp = Mc.Water.Get()) Wp->DestroyComponent();
	Mc.Water = nullptr;
}

void ARDDungeonGenerator::MechBoxOpened29(int64 Key)
{
	if (!MechOn29()) return;
	for (FRDMech29& Mc : Mechs29)
		if (Mc.BoxKey == Key && Mc.Mech == 5 && Mc.State == 0) { MechStartEscape29(Mc, MechNum29(Mc.Ps, TEXT("secs"), 30.f)); return; }
}

int32 ARDDungeonGenerator::ForgetMech29(int32 SiteId)
{
	URDGameInstance* GI = URDGameInstance::Of(this);
	if (!GI) return 0;
	int32 Gone29 = 0;
	for (int32 K = 0; K < 8; ++K) Gone29 += GI->WildKilled.Remove(MechKey29(SiteId, K)) + GI->WildKilled.Remove((5LL << 40) + (int64)(uint32)SiteId * 8 + K);
	return Gone29;
}

bool ARDDungeonGenerator::StartMechEscape29(int32 SiteId, float Secs)
{
	FRDMech29* Mc = MechOf29(SiteId);
	if (!Mc || Mc->Mech != 5) return false;
	MechStartEscape29(*Mc, Secs > 0.f ? Secs : MechNum29(Mc->Ps, TEXT("secs"), 30.f));
	return true;
}

void ARDDungeonGenerator::TickMechEscape29(FRDMech29& Mc, float Dt, const FVector& Her, float Now)
{
	const float Rr = MechNum29(Mc.Ps, TEXT("radius_m"), 24.f) * 100.f;
	// (the rocks: falling, landing with dust and a blow near her; taken away a while after)
	for (FRDMech29::FRock& Rk : Mc.Falling)
	{
		UStaticMeshComponent* Sm = Rk.Comp.Get();
		if (!Sm) continue;
		const float U = (Now - Rk.T0) / RDL29qFall;
		if (!Rk.bDown)
		{
			const float Uc = FMath::Clamp(U, 0.f, 1.f);
			Sm->SetWorldLocation(FMath::Lerp(Rk.From, Rk.To, Uc * Uc));
			if (U >= 1.f)
			{
				Rk.bDown = true;
				if (MechDust29) UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), MechDust29, Rk.To, FRotator::ZeroRotator, FVector(0.6f), true, true, ENCPoolMethod::None, true);
				if (const FName Sn = MechSound29(TEXT("rock")); !Sn.IsNone()) PlaySoundAt(Sn, Rk.To);
				if (Mc.State == 1 && PlayerCombat && !PlayerCombat->IsDead() && FVector::Dist2D(Her, Rk.To) < RDL29qRockCm && FMath::Abs(Her.Z - Rk.To.Z) < 250.f)
				{
					PlayerCombat->HurtByTrap(0.04f, 0.3f, 1.f, TEXT("A falling rock strikes you"));
					++MechRockHits29;
				}
			}
		}
		else if (U > 7.f) Sm->DestroyComponent();
	}
	Mc.Falling.RemoveAll([](const FRDMech29::FRock& X) { return !X.Comp.IsValid(); });
	if (Mc.State != 1)
	{
		if (Mc.EndAt > 0.f && Now - Mc.EndAt > 8.f) { MechEndEscape29(Mc, true); Mc.EndAt = -1.f; }
		return;
	}
	const float Dh = FVector::Dist2D(Her, Mc.Chest);
	if (Dh > Rr)
	{
		const bool bInTime = Now <= Mc.T1;
		Mc.State = bInTime ? 2 : 3;
		Mc.EndAt = Now;
		if (bInTime) { ++MechEscapes29; TownCount(TEXT("wild:escape29")); }
		else ++MechEscapesLate29;
		MechEndEscape29(Mc, false);
		if (PlayerCombat) PlayerCombat->ShowMessage(bInTime ? FString::Printf(TEXT("You got out with %d seconds to spare"), FMath::RoundToInt(Mc.T1 - Now)) : FString(TEXT("You stagger out, battered")));
		if (bInTime) if (const FName Sn = MechSound29(TEXT("escaped")); !Sn.IsNone()) PlaySoundAt(Sn, Her);
		UE_LOG(LogRDList29q, Log, TEXT("RDMECH29 escape at site %d: %s (%.1f s of %.1f)"), Mc.Site, bInTime ? TEXT("in time") : TEXT("late"), Now - Mc.T0, Mc.T1 - Mc.T0);
		return;
	}
	if (Mc.bFlood)
	{
		// (the water rising to 2 m over the chest's ground by the time's end)
		const float U = FMath::Clamp((Now - Mc.T0) / FMath::Max(Mc.T1 - Mc.T0, 1.f), 0.f, 1.f);
		if (UStaticMeshComponent* Wp = Mc.Water.Get())
		{
			const FVector L = Wp->GetComponentLocation();
			Wp->SetWorldLocation(FVector(L.X, L.Y, Mc.WaterZ0 + (Mc.Chest.Z + 200.f - Mc.WaterZ0) * U));
			if (Now >= Mc.NextRock && Her.Z - 92.f < Wp->GetComponentLocation().Z && WaterSplash29)
			{
				Mc.NextRock = Now + 1.2f;
				UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), WaterSplash29, FVector(Her.X, Her.Y, Wp->GetComponentLocation().Z), FRotator::ZeroRotator, FVector(1.f), true, true, ENCPoolMethod::None, true);
			}
		}
	}
	else if (Now >= Mc.NextRock && MechRock29 && Wild)
	{
		// (a rock every 0.7 s, within 4.5 m of her and inside the place)
		Mc.NextRock = Now + 0.7f;
		FRandomStream Rs((int32)FRDWildWorld::Hash(Mc.Site, 0x2940 + Mc.Rocks, Wild->Seed));
		++Mc.Rocks; ++MechRocks29;
		const float A = Rs.FRandRange(0.f, 2.f * PI), Dr = Rs.FRandRange(0.f, 450.f);
		FVector To = Her + FVector(FMath::Cos(A), FMath::Sin(A), 0.0) * Dr;
		const FVector2D Off = FVector2D(To - Mc.Chest);
		if (Off.Size() > Rr) To = Mc.Chest + FVector(Off.GetSafeNormal() * Rr * 0.95f, 0.0);
		To.Z = WildGroundZ(To) + 30.f;
		if (ARDWildChunk* C = Mc.Chunk.Get())
			if (UStaticMeshComponent* Sm = MechBoxComp29(C, Mc, MechRock29, To + FVector(0, 0, 900.f), FRotator(Rs.FRandRange(0.f, 360.f), Rs.FRandRange(0.f, 360.f), 0.f), FVector(70.f, 0.f, 0.f), false, true))
			{
				FRDMech29::FRock Rk; Rk.Comp = Sm; Rk.From = Sm->GetComponentLocation(); Rk.To = Rk.From - FVector(0, 0, 900.f); Rk.T0 = Now;
				Mc.Falling.Add(Rk);
			}
	}
	// (past the time, inside: hurt every second until she is out)
	if (Now > Mc.T1 && Now >= Mc.NextHurt && PlayerCombat && !PlayerCombat->IsDead())
	{
		Mc.NextHurt = Now + 1.f;
		PlayerCombat->HurtByTrap(MechNum29(Mc.Ps, TEXT("hurt"), 0.06f), 0.3f, 1.f, Mc.bFlood ? TEXT("The water closes over you: get out!") : TEXT("The cave-in comes down on you: get out!"));
		++MechEscapeHurts29;
	}
}

// ------------------------------------------------------------------------------------------------ the tick and the lines
void ARDDungeonGenerator::MechTickQ29(FRDMech29& Mc, float Dt, const FVector& Her, float Now)
{
	if (Mc.Mech == 3) TickMechWaves29(Mc, Dt, Her, Now);
	else if (Mc.Mech == 5) TickMechEscape29(Mc, Dt, Her, Now);
	else if (Mc.Mech == 4 && Mc.State == 0 && FVector::Dist2D(Her, Mc.Top) < RDL29qPillar + 30.f && Her.Z - 92.f > Mc.Top.Z - 40.f)
	{
		Mc.State = 1;
		++MechClimbsReached29;
		TownCount(TEXT("wild:climb29"));
		if (PlayerCombat) PlayerCombat->ShowMessage(TEXT("You reach the top"));
		UE_LOG(LogRDList29q, Log, TEXT("RDMECH29 climb reached at site %d"), Mc.Site);
	}
}

void ARDDungeonGenerator::MechLinesQ29(const FRDMech29& Mc, TArray<FString>& Out, float Now) const
{
	if (Mc.Mech == 3)
	{
		const UNiagaraComponent* Nc = Mc.WardFx.Get();
		int32 Alive = 0; for (const TWeakObjectPtr<ARDMonster>& W : Mc.Foes) if (W.IsValid() && !W->IsDead()) ++Alive;
		Out.Add(FString::Printf(TEXT("waves|%d|%d|%d|%d|%.1f|%d|%.0f|%d|%.1f"), Mc.Site, Mc.State, Mc.Wave, FMath::RoundToInt(MechNum29(Mc.Ps, TEXT("waves"), 3.f)), Mc.Ward, Alive,
			MechNum29(Mc.Ps, TEXT("start_m"), 14.f) * 100.f, Nc && Nc->IsActive() && Nc->IsVisible() ? 1 : 0, Mc.State == 3 ? FMath::Max(Mc.RetryAt - Now, 0.f) : 0.f));
		for (const TWeakObjectPtr<ARDMonster>& W : Mc.Foes)
			if (W.IsValid()) Out.Add(FString::Printf(TEXT("foe|%d|%.0f|%.0f|%.0f|%d"), Mc.Site, W->GetActorLocation().X, W->GetActorLocation().Y, W->GetActorLocation().Z, W->IsDead() ? 1 : 0));
	}
	else if (Mc.Mech == 4)
	{
		Out.Add(FString::Printf(TEXT("top|%d|%.0f|%.0f|%.0f|%d|%.0f"), Mc.Site, Mc.Top.X, Mc.Top.Y, Mc.Top.Z, Mc.State, RDL29qPillar));
		for (int32 I = 0; I < Mc.Ledges.Num(); ++I) Out.Add(FString::Printf(TEXT("ledge|%d|%d|%.0f|%.0f|%.0f|%d"), Mc.Site, I, Mc.Ledges[I].X, Mc.Ledges[I].Y, Mc.Ledges[I].Z, Mc.Jumps.IsValidIndex(I) ? Mc.Jumps[I] : 0));
	}
	else if (Mc.Mech == 5)
	{
		const UStaticMeshComponent* Wp = Mc.Water.Get();
		int32 Marks = 0; for (const TWeakObjectPtr<UNiagaraComponent>& W : Mc.Marks) if (W.IsValid() && W->IsActive()) ++Marks;
		// (the water's height and whether it is laid apart: -1 is a height too (run i29e's water stood at -8798 and read as "none"))
		Out.Add(FString::Printf(TEXT("escape|%d|%d|%s|%.1f|%.0f|%.0f|%.0f|%d|%.0f|%d|%d|%d"), Mc.Site, Mc.State, Mc.bFlood ? TEXT("flood") : TEXT("collapse"), Mc.State == 1 ? Mc.T1 - Now : 0.f,
			MechNum29(Mc.Ps, TEXT("radius_m"), 24.f) * 100.f, Mc.Exit.X, Mc.Exit.Y, Mc.Rocks, Wp ? Wp->GetComponentLocation().Z : -1.f, Marks, Wp ? 1 : 0, Mc.WayBad));
		for (int32 I = 0; I < Mc.Way.Num(); ++I) Out.Add(FString::Printf(TEXT("way|%d|%d|%.0f|%.0f|%.0f"), Mc.Site, I, Mc.Way[I].X, Mc.Way[I].Y, Mc.Way[I].Z));
	}
}
