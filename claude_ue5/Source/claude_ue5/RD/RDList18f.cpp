// The user's list of 2026-11-27 (docs/improvements18.txt; the plan docs/improvements18_plan.md), its seventh phase: "there are occasionally
// giant beasts that roam the wilderness. Some are hostile and some are peaceful. The giants are at the top of the area's tier or the bottom
// of tier+1."
//   - A giant is one of the castle's or the dungeons' own kinds (GiantKinds18: its def by name, the height it is scaled to), laid as that kind
//     made bigger (Empower's scale: capsule, mesh, reach, now its step height too), so no wild pick, lair, camp or roamer changes.
//   - In GiantChance18 of the regions' cells a giant walks a round of its own (300 to 750 m round a spot of the cell's own stream, its round
//     on dry land 3 km from any town), laid within GiantReachM18 of her, taken away past GiantDropM18 hunting nobody; slain, it stays dead
//     for the game (GiantsSlain18); seen within GiantMapM18 it is marked on her map; its steps shake her view within GiantShakeM18.
//   - Its strength: between the strongest kind laid at the area's tier t (TierAt, at most 29) and the weakest laid at t+1, each with its
//     own kind factor, drawn from its seed; the difficulty on top, as for every monster.
//   - Her blows, aim and abilities reach a giant from its feet to its head (ARDMonster::SpanZ18).
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "RD/RDGameInstance.h"
#include "RD/RDCombat.h"
#include "RD/RDMonster.h"
#include "RD/RDSection.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
DEFINE_LOG_CATEGORY_STATIC(LogRDList18f, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDGiants18(TEXT("rd.Giants18"), 1, TEXT("Giant beasts roam the wilds (1), or none (0)"));
}

float ARDMonster::SpanZ18(float Z) const
{
	const float Hh = GetCapsuleComponent() ? GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.f;
	return FMath::Max(0.f, FMath::Abs(GetActorLocation().Z - Z) - FMath::Max(0.f, Hh - 100.f));
}

float ARDMonster::ReachRadius18() const
{
	const float Cr = GetCapsuleComponent() ? GetCapsuleComponent()->GetScaledCapsuleRadius() : 40.f;
	return FMath::Max(Cr, BodyRadius18);
}

void ARDMonster::SetWalkScale18(float S, float ClipS)
{
	WalkSpeed *= S; ClipSpeed *= ClipS;
	if (GetCharacterMovement()) GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}

bool ARDDungeonGenerator::GiantOf18(FIntPoint Cell, FGiant18& Out) const
{
	// (a pure function of the seed, worked out once a cell; its own streams (1801..) beside the roamers')
	if (const FGiant18* Got = GiantCache18.Find(Cell)) { Out = *Got; return Got->Kind >= 0; }
	FGiant18 R;
	const FRDWildWorld& W = *Wild;
	const double X0 = W.Xs + Cell.X * W.CellM, Y0 = W.Yw + Cell.Y * W.CellM;
	if (GiantKinds18.Num() > 0 && X0 >= W.Xs && Y0 >= W.Yw && X0 + W.CellM <= W.Xn && Y0 + W.CellM <= W.Ye
		&& FRDWildWorld::Rand01(Cell.X, Cell.Y, W.Seed + 1801u) < GiantChance18)
		for (int32 Try = 0; Try < 6 && R.Kind < 0; ++Try)
		{
			const FVector2D C(X0 + (0.25 + 0.5 * FRDWildWorld::Rand01(Cell.X * 13 + Try, Cell.Y, W.Seed + 1802u)) * W.CellM, Y0 + (0.25 + 0.5 * FRDWildWorld::Rand01(Cell.X, Cell.Y * 13 + Try, W.Seed + 1803u)) * W.CellM);
			FRDWSample Q; W.Sample(C.X, C.Y, Q, false);
			if (Q.WaterKind != 0) continue;
			double Dt = 1e12; W.NearestTown(C.X, C.Y, Dt);
			if (Dt < 3000.0 + 750.0) continue;
			const float Radius = 300.f + 450.f * FRDWildWorld::Rand01(Cell.X, Cell.Y, W.Seed + 1805u);
			// (its whole round on dry land, off lava, and no steeper than a giant walks: 16 points round it, the rise between neighbours)
			bool bDry = true; float LastH = 0.f;
			for (int32 K = 0; K <= 16 && bDry; ++K)
			{
				FRDWSample Qr; W.Sample(C.X + Radius * FMath::Cos(K * PI / 8.0), C.Y + Radius * FMath::Sin(K * PI / 8.0), Qr, false);
				bDry = Qr.WaterKind == 0 && Qr.Lava < 0.05f && (K == 0 || FMath::Abs(Qr.H - LastH) < Radius * 0.39f * 0.45f);          // (under about 24 degrees between round points)
				LastH = Qr.H;
			}
			if (!bDry) continue;
			const uint32 H = FRDWildWorld::Hash(Cell.X, Cell.Y, W.Seed + 1804u);
			TArray<int32> Ks;
			for (int32 I = 0; I < GiantKinds18.Num(); ++I) if (Monsters.ContainsByPredicate([&](const FRDMonsterDef& D) { return D.Name == GiantKinds18[I].Def && D.Mesh; })) Ks.Add(I);
			// (the list of 2026-12-17, PR 21a (RDList29r.cpp): the wilds' own giants only in their biomes and band with rd.WildFoes29 on,
			// where one of them takes the cell WildFoes29GiantShare of the time (a stream of its own); else the cell's old draw)
			TArray<int32> Kf;
			Ks.RemoveAll([&](int32 I) { if (!IsWildFoeGiant29(GiantKinds18[I].Def)) return false; if (WildGiantOk29(GiantKinds18[I].Def, C, W.TierAt(C.X, C.Y))) Kf.Add(I); return true; });
			if (Kf.Num() > 0 && FRDWildWorld::Rand01(Cell.X, Cell.Y, W.Seed + 2911u) < WildFoes29GiantShare) Ks = Kf;
			if (Ks.Num() == 0) break;
			// (peaceful a share of the time (GiantPeacefulShare18), by a draw of its own: a hostile kind else, each as likely)
			TArray<int32> Kp, Kh;
			for (const int32 I : Ks) (GiantKinds18[I].bPassive ? Kp : Kh).Add(I);
			const bool bPeace = Kp.Num() > 0 && (Kh.Num() == 0 || FRDWildWorld::Rand01(Cell.X, Cell.Y, W.Seed + 1810u) < GiantPeacefulShare18);
			const TArray<int32>& Kk = bPeace ? Kp : Kh;
			R.Kind = Kk[H % (uint32)Kk.Num()];
			R.C = C; R.Radius = Radius;
			R.Phase = FRDWildWorld::Rand01(Cell.X, Cell.Y, W.Seed + 1806u) * 2.f * PI;
			R.Tier = FMath::Clamp(W.TierAt(C.X, C.Y), 1, GameTierMax - 1);
			R.U = FRDWildWorld::Rand01(Cell.X, Cell.Y, W.Seed + 1807u);
			R.Id = (Cell.X & 0x3FF) << 10 | (Cell.Y & 0x3FF);
		}
	GiantCache18.Add(Cell, R);
	Out = R;
	return R.Kind >= 0;
}

bool ARDDungeonGenerator::GiantStrength18(int32 Tier, int32 DefIdx, float U, float& HealthMul, float& DamageMul, FString* Why) const
{
	// (the giant's own kind's numbers at tier t, as Empower makes them, against the strongest laid at t and the weakest laid at t+1: the
	// multipliers that put it at U of the way between them)
	HealthMul = DamageMul = 1.f;
	if (!Monsters.IsValidIndex(DefIdx)) return false;
	auto KindNumbers = [&](int32 T, bool bStrong, float& Hk, float& Dk)
	{
		TArray<int32> Ks; WildKindsForTier(T, Ks);
		Ks.RemoveAll([this](int32 K) { return !Monsters.IsValidIndex(K) || !Monsters[K].Mesh; });
		float Mh = 1.f, Md = 1.f;
		if (!MeanWildFactors(Mh, Md, T)) MeanMonsterFactors(Mh, Md, FIntPoint(FMath::Max(T - 1, 0), 0));          // (as Empower falls back)
		// (one kind, the strongest or weakest by its hit points, its blow its own (PR #152's review: the two factors had come from two kinds))
		int32 Pick = -1;
		for (const int32 K : Ks) if (Pick < 0 || (bStrong ? Monsters[K].HealthFactor > Monsters[Pick].HealthFactor : Monsters[K].HealthFactor < Monsters[Pick].HealthFactor)) Pick = K;
		const float Bh = Pick >= 0 ? Monsters[Pick].HealthFactor : 1.f, Bd = Pick >= 0 ? Monsters[Pick].DamageFactor : 1.f;
		// (the strongest laid at t is a lair's, laid 1.35 times as hardy and 1.2 times as hard (RDWildPlaces.cpp's SpawnWildMonsters))
		const float Lh = bStrong ? 1.35f : 1.f, Ld = bStrong ? 1.2f : 1.f;
		Hk = TierValueAt(TierHealth, T, 1.f) * Bh / FMath::Max(Mh, 0.01f) * Lh;
		Dk = TierValueAt(TierDamage, T, 1.f) * Bd / FMath::Max(Md, 0.01f) * Ld;
		return Ks.Num();
	};
	float Hs, Ds, Hw, Dw;
	const int32 Ns = KindNumbers(Tier, true, Hs, Ds), Nw = KindNumbers(Tier + 1, false, Hw, Dw);
	float Mh = 1.f, Md = 1.f;
	if (!MeanWildFactors(Mh, Md, Tier)) MeanMonsterFactors(Mh, Md, FIntPoint(FMath::Max(Tier - 1, 0), 0));
	const float Hown = TierValueAt(TierHealth, Tier, 1.f) * Monsters[DefIdx].HealthFactor / FMath::Max(Mh, 0.01f);
	const float Down = TierValueAt(TierDamage, Tier, 1.f) * Monsters[DefIdx].DamageFactor / FMath::Max(Md, 0.01f);
	const float Ht = FMath::Lerp(FMath::Min(Hs, Hw), FMath::Max(Hs, Hw), U), Dt = FMath::Lerp(FMath::Min(Ds, Dw), FMath::Max(Ds, Dw), U);
	HealthMul = Ht / FMath::Max(Hown, 0.0001f); DamageMul = Dt / FMath::Max(Down, 0.0001f);
	if (Why) *Why = FString::Printf(TEXT("t%d strongest %.3f/%.3f (%d kinds), t%d weakest %.3f/%.3f (%d kinds), own %.3f/%.3f, giant %.3f/%.3f"), Tier, Hs, Ds, Ns, Tier + 1, Hw, Dw, Nw, Hown, Down, Ht, Dt);
	return true;
}

ARDMonster* ARDDungeonGenerator::LayGiant18(const FGiant18& R, const FVector& Ground, const FString& Named)
{
	const FRDGiantKind18& Gk = GiantKinds18[R.Kind];
	const int32 Di = Monsters.IndexOfByPredicate([&](const FRDMonsterDef& D) { return D.Name == Gk.Def; });
	if (!Monsters.IsValidIndex(Di)) return nullptr;
	float Hm = 1.f, Dm = 1.f;
	GiantStrength18(R.Tier, Di, R.U, Hm, Dm);
	ARDMonster* M = SpawnWildMonsterAt(Monsters[Di], Ground, (float)FMath::RadiansToDegrees(R.Phase), (int32)FRDWildWorld::Hash(R.Id, 1808, Wild ? Wild->Seed : 0), R.Tier, 1.f, Named);
	if (!M) return nullptr;
	// (made again at its numbers and its size: Empower from its tier's, the multipliers between t's strongest and t+1's weakest, the scale
	// to its height; its walk a little quicker for its stride (by the scale's root: at the whole scale it outran her), its step its size)
	const float Sc = Gk.SourceCm > 1.f ? FMath::Clamp(Gk.TargetCm / Gk.SourceCm, 1.f, 5.f) : 1.f;
	M->Empower(R.Tier, Hm, Dm, Sc, Named);
	M->bPassive18 = Gk.bPassive;
	// (its clip's ground speed by its whole size: a stride Sc times as long; its walk by the root (PR #152's review: the feet slid))
	M->SetWalkScale18(FMath::Sqrt(Sc), Sc);
	// (its body's radius for her blows: the narrower half of its mesh's box across the ground, as laid)
	if (const USkeletalMeshComponent* Mc = M->GetMesh())
	{
		const FBoxSphereBounds B = Mc->CalcBounds(Mc->GetComponentTransform());
		M->BodyRadius18 = FMath::Min(B.BoxExtent.X, B.BoxExtent.Y) * 0.8f;
	}
	M->WildLeash = 25000.f;
	return M;
}

void ARDDungeonGenerator::TickGiants18(float Dt, const FVector& Her)
{
	// (its steps shake her view within GiantShakeM18: every frame, the nearest giant's)
	ShakeGiants18(Dt, Her);
	WildFoesTick29();          // (the list of 2026-12-17, PR 21a: the caches drawn again when rd.WildFoes29 changes)
	GiantLook18 -= Dt;
	if (GiantLook18 > 0.f || !IsWildReady() || GiantKinds18.Num() == 0) return;
	GiantLook18 = 1.f;
	URDGameInstance* GI = URDGameInstance::Of(this);
	const FVector2D H2(Her.X / 100.0, Her.Y / 100.0);
	const FIntPoint Lc = Wild->LookoutCellOf(H2.X, H2.Y);
	TSet<int32> Near;
	const bool bOn = CVarRDGiants18.GetValueOnGameThread() != 0;
	for (int32 I = -1; I <= 1 && bOn; ++I) for (int32 J = -1; J <= 1; ++J)
	{
		FGiant18 R;
		if (!GiantOf18(Lc + FIntPoint(I, J), R)) continue;
		const bool bSlain = (GI && GI->GiantsSlain18.Contains(R.Id)) || GiantsDown18.Contains(R.Id);
		const double* Laid = GiantAngles18.Find(R.Id);
		const double A0 = Laid ? *Laid : R.Phase + 2.0 * PI * (GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0) / 900.0;
		const FVector2D P = R.C + FVector2D(FMath::Cos(A0), FMath::Sin(A0)) * R.Radius;
		TWeakObjectPtr<ARDMonster>* Have = Giants18.Find(R.Id);
		ARDMonster* M = Have ? Have->Get() : nullptr;
		const bool bBusy = M && !M->IsDead() && M->IsAggro();
		const float D = FVector2D::Distance(M ? FVector2D(M->GetActorLocation()) / 100.0 : P, H2);
		const bool bWant = !bSlain && D < (M ? GiantDropM18 : GiantReachM18);
		if (bWant || bBusy) Near.Add(R.Id);
		// (the list of 2026-12-17, PR 21a: none laid while rd.Giants29Max stand (RDList29r.cpp))
		if (bWant && !M && !GiantCapped29())
		{
			const FVector Ground(P.X * 100.0, P.Y * 100.0, WildGroundZ(FVector(P.X * 100.0, P.Y * 100.0, 0.0)));
			M = LayGiant18(R, Ground, GiantKinds18[R.Kind].Title);
			if (M)
			{
				Giants18.Add(R.Id, M);
				GiantAngles18.Add(R.Id, A0);
				UE_LOG(LogRDList18f, Log, TEXT("RDGIANT18 %s (%s, tier %d) laid at (%.0f, %.0f): %.0f hit points, %.0f a blow"), *GiantKinds18[R.Kind].Title, *GiantKinds18[R.Kind].Def.ToString(), R.Tier, P.X, P.Y, M->GetMaxHealth(), M->GetDamage());
			}
		}
		if (!M || M->IsDead()) continue;
		// (on its round as the roamers walk theirs: its home 10 degrees ahead of where it is, walked to while it hunts nobody)
		if (!M->IsAggro())
		{
			const FVector2D Mp = FVector2D(M->GetActorLocation()) / 100.0 - R.C;
			double& A = GiantAngles18.FindOrAdd(R.Id, A0);
			A = FMath::Atan2(Mp.Y, Mp.X) + PI / 18.0;
			const FVector2D Hp = R.C + FVector2D(FMath::Cos(A), FMath::Sin(A)) * R.Radius;
			M->HomeAt = FVector(Hp.X * 100.0, Hp.Y * 100.0, WildGroundZ(FVector(Hp.X * 100.0, Hp.Y * 100.0, 0.0)) + 100.f);
			M->WalkTo15(M->HomeAt);
		}
		// (seen within GiantMapM18: marked on her map, told once)
		if (GI && !GI->GiantsSeen18.Contains(R.Id) && FVector::Dist2D(M->GetActorLocation(), Her) < GiantMapM18 * 100.f)
		{
			GI->GiantsSeen18.AddUnique(R.Id);
			if (PlayerCombat) PlayerCombat->ShowMessage(FString::Printf(TEXT("A %s walks these lands (tier %d): marked on your map"), *GiantKinds18[R.Kind].Title, R.Tier));
		}
	}
	for (auto It = Giants18.CreateIterator(); It; ++It)
	{
		ARDMonster* M = It.Value().Get();
		if (!M) { It.RemoveCurrent(); continue; }
		// (a test's giant (its id past the cells') is on no cell: kept until the test takes it away)
		if (Near.Contains(It.Key()) || M->IsDead() || It.Key() >= 0x3FFFF0) continue;
		M->Destroy();
		GiantAngles18.Remove(It.Key());
		It.RemoveCurrent();
	}
}

void ARDDungeonGenerator::ShakeGiants18(float Dt, const FVector& Her)
{
	// (the nearest walking giant within GiantShakeM18 shakes her camera: its footfall's rhythm, stronger the nearer; put back at once past it)
	// (PR #152's review: nothing done with no giant laid and no shake left on the camera; a shake set is cleared only by this)
	if (Giants18.Num() == 0 && Herds32.Num() == 0 && DinoKinds34.Num() == 0 && !bGiantShakeOn18) return;
	APawn* P = UGameplayStatics::GetPlayerPawn(this, 0);
	UCameraComponent* Cam = P ? P->FindComponentByClass<UCameraComponent>() : nullptr;
	if (!Cam) return;
	float Best = GiantShakeM18 * 100.f; const ARDMonster* Near = nullptr;
	for (const auto& Kv : Giants18)
	{
		const ARDMonster* M = Kv.Value.Get();
		if (!M || M->IsDead() || M->GetVelocity().Size2D() < 30.f) continue;
		const float D = FVector::Dist2D(M->GetActorLocation(), Her);
		if (D < Best) { Best = D; Near = M; }
	}
	if (const ARDMonster* Hs = HerdShaker32(Her, Best)) Near = Hs;          // (the list of 2026-12-25, PR 7: the great beasts of the herds)
	if (const ARDMonster* Ds = DinoShaker34(Her, Best)) Near = Ds;          // (the list of 2026-12-28, PR 16)
	if (bGiantShakeOn18) { Cam->ClearAdditiveOffset(); bGiantShakeOn18 = false; }
	if (!Near) { GiantShake18 = 0.f; return; }
	GiantShakeT18 += Dt;
	const float Amp = 6.f * (1.f - Best / (GiantShakeM18 * 100.f));
	const float Beat = FMath::Pow(FMath::Abs(FMath::Sin(GiantShakeT18 * PI * 1.3f)), 8.f);          // (a thud about every 0.77 s)
	GiantShake18 = Amp * Beat;
	Cam->AddAdditiveOffset(FTransform(FRotator(GiantShake18 * 0.15f * FMath::Sin(GiantShakeT18 * 37.f), 0.f, 0.f), FVector(0.f, 0.f, -GiantShake18)), 0.f);
	bGiantShakeOn18 = true;
}

bool ARDDungeonGenerator::OnGiantKilled18(ARDMonster* Monster, bool bHers)
{
	if (!Monster) return false;
	int32 Id = -1;
	for (const auto& Kv : Giants18) if (Kv.Value.Get() == Monster) { Id = Kv.Key; break; }
	if (Id < 0) return false;
	// (a death that is no doing of hers (lightning) does not count: it walks again)
	// (PR #152's review: taken out of the list, it was laid again at full health within a second beside its body: down for the session)
	if (!bHers) { Giants18.Remove(Id); GiantAngles18.Remove(Id); GiantsDown18.Add(Id); return true; }
	URDGameInstance* GI = URDGameInstance::Of(this);
	if (GI) GI->GiantsSlain18.AddUnique(Id);
	if (PlayerCombat) PlayerCombat->ShowMessage(FString::Printf(TEXT("The %s is slain"), *Monster->GetTitle()));
	UE_LOG(LogRDList18f, Log, TEXT("RDGIANT18 %s slain (%d)"), *Monster->GetTitle(), Id);
	WildAutosave(TEXT("found"));
	return true;
}

void ARDDungeonGenerator::DrawGiantMarks18(TFunctionRef<void(const FVector2D& AtM, const FString& Name, bool bPassive)> Each) const
{
	// (the giants she has seen and not slain, at their rounds' middles)
	const URDGameInstance* GI = URDGameInstance::Of(this);
	if (!GI || !IsWildReady()) return;
	for (const int32 Id : GI->GiantsSeen18)
	{
		if (GI->GiantsSlain18.Contains(Id)) continue;
		FGiant18 R;
		if (GiantOf18(FIntPoint((Id >> 10) & 0x3FF, Id & 0x3FF), R) && GiantKinds18.IsValidIndex(R.Kind)) Each(R.C, GiantKinds18[R.Kind].Title, GiantKinds18[R.Kind].bPassive);
	}
}

TArray<FString> ARDDungeonGenerator::GetGiants18(float Xm, float Ym, float HalfM) const
{
	// (tests: every giant of the world in a square: "<id>|<kind>|<def>|<tier>|<cx m>|<cy m>|<radius m>|<laid>|<seen>|<slain>|<x>|<y>|<z>|<hp>|<blow>")
	TArray<FString> Out;
	if (!IsWildReady()) return Out;
	const URDGameInstance* GI = URDGameInstance::Of(this);
	const FIntPoint A = Wild->LookoutCellOf(Xm - HalfM, Ym - HalfM), B = Wild->LookoutCellOf(Xm + HalfM, Ym + HalfM);
	for (int32 I = A.X; I <= B.X; ++I) for (int32 J = A.Y; J <= B.Y; ++J)
	{
		FGiant18 R;
		if (!GiantOf18(FIntPoint(I, J), R)) continue;
		const TWeakObjectPtr<ARDMonster>* Have = Giants18.Find(R.Id);
		const ARDMonster* M = Have ? Have->Get() : nullptr;
		const FVector L = M ? M->GetActorLocation() : FVector::ZeroVector;
		Out.Add(FString::Printf(TEXT("%d|%s|%s|%d|%.1f|%.1f|%.0f|%d|%d|%d|%.0f|%.0f|%.0f|%.0f|%.0f"), R.Id, *GiantKinds18[R.Kind].Title, *GiantKinds18[R.Kind].Def.ToString(), R.Tier,
			R.C.X, R.C.Y, R.Radius, M && !M->IsDead() ? 1 : 0, GI && GI->GiantsSeen18.Contains(R.Id) ? 1 : 0, GI && GI->GiantsSlain18.Contains(R.Id) ? 1 : 0,
			L.X, L.Y, L.Z, M ? M->GetMaxHealth() : 0.f, M ? M->GetDamage() : 0.f));
	}
	return Out;
}

ARDMonster* ARDDungeonGenerator::SpawnTestGiant18(int32 Kind, float Xm, float Ym, int32 Tier, float U)
{
	// (tests: a giant of kind Kind laid at a point, its strength for tier Tier at U, as the cells lay theirs; kept in Giants18 under a test id)
	if (!GiantKinds18.IsValidIndex(Kind) || !Wild) return nullptr;
	FGiant18 R; R.Kind = Kind; R.Id = 0x3FFFF0 + Kind; R.Tier = FMath::Clamp(Tier, 1, GameTierMax - 1); R.U = U; R.C = FVector2D(Xm, Ym); R.Radius = 0.f;
	const FVector Ground(Xm * 100.0, Ym * 100.0, WildGroundZ(FVector(Xm * 100.0, Ym * 100.0, 0.0)));
	ARDMonster* M = LayGiant18(R, Ground, GiantKinds18[Kind].Title);
	if (M) { Giants18.Add(R.Id, M); GiantAngles18.Add(R.Id, 0.0); }
	return M;
}

FString ARDDungeonGenerator::GiantStrengthWhy18(int32 Kind, int32 Tier, float U) const
{
	if (!GiantKinds18.IsValidIndex(Kind)) return FString();
	const int32 Di = Monsters.IndexOfByPredicate([&](const FRDMonsterDef& D) { return D.Name == GiantKinds18[Kind].Def; });
	float Hm, Dm; FString Why;
	GiantStrength18(Tier, Di, U, Hm, Dm, &Why);
	return FString::Printf(TEXT("%.4f|%.4f|%s"), Hm, Dm, *Why);
}

TArray<FString> ARDDungeonGenerator::GiantTierKinds18(int32 Tier) const
{
	// (tests: the kinds laid at a tier, "<index>|<name>|<health factor>|<damage factor>")
	TArray<FString> Out;
	TArray<int32> Ks; WildKindsForTier(Tier, Ks);
	for (const int32 K : Ks) if (Monsters.IsValidIndex(K) && Monsters[K].Mesh) Out.Add(FString::Printf(TEXT("%d|%s|%.3f|%.3f"), K, *Monsters[K].Name.ToString(), Monsters[K].HealthFactor, Monsters[K].DamageFactor));
	return Out;
}

ARDMonster* ARDDungeonGenerator::SpawnTierProbe18(int32 DefIdx, float Xm, float Ym, int32 Tier)
{
	// (tests: a monster of a kind at a tier at a point, as the wilds lay one (its strength compared with a giant's))
	if (!Monsters.IsValidIndex(DefIdx)) return nullptr;
	const FVector Ground(Xm * 100.0, Ym * 100.0, WildGroundZ(FVector(Xm * 100.0, Ym * 100.0, 0.0)));
	return SpawnWildMonsterAt(Monsters[DefIdx], Ground, 0.f, 1809, Tier, 1.f, FString());
}

float ARDDungeonGenerator::GetGiantShake18() const { return GiantShake18; }

void ARDDungeonGenerator::ClearTestGiants18()
{
	for (auto It = Giants18.CreateIterator(); It; ++It)
		if (It.Key() >= 0x3FFFF0) { if (ARDMonster* M = It.Value().Get()) M->Destroy(); GiantAngles18.Remove(It.Key()); It.RemoveCurrent(); }
}

void ARDDungeonGenerator::ForgetGiant18(int32 Id)
{
	if (URDGameInstance* GI = URDGameInstance::Of(this)) { GI->GiantsSlain18.Remove(Id); GI->GiantsSeen18.Remove(Id); }
	GiantsDown18.Remove(Id);
}

ARDMonster* ARDDungeonGenerator::AimTarget18(float Reach) const
{
	return PlayerCombat ? PlayerCombat->PickTarget(Reach, false) : nullptr;
}
