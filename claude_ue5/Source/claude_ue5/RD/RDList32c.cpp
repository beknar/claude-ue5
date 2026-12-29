// The user's list of 2026-12-25, PR 7 (docs/improvements32_plan.md): the wilds' groups: herds of plant eaters, packs and lone hunters, and (PRs 10
// and 11) hordes of zombies and bands of survivors. Which kinds, how many, where: HerdKinds32 (985 dinofoes, wastefoes, survivors).
//   - A group is a function of the world's seed: at most one in each cell of 420 m, its kind by its biome (and the hour, for the kinds of the night),
//     its middle on dry, gentle ground off roads, fields, places and towns.
//   - Its members are laid one at a time as she comes within HerdReachM32 (never on the frame she arrives), at most rd.HerdBodies32 of them in the
//     wilds at a time, the nearest groups first, and taken away past HerdDropM32 when they fight nobody.
//   - It walks a round together at a walk, stands and grazes between; a hunter's round goes by the nearest herd some of the time. What each does when
//     struck, whom it fights: its kind (RDList32b.cpp).
//   - One she kills stays dead (WildKilled); one killed by another beast is gone until the game is loaded again. She takes its hide, horn or meat
//     besides the harvest (Loot, "item|chance").
//   - The great ones' steps shake her view as the giants' do (ShakeGiants18).
//   - rd.Herds32 0: none.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDList34h.h"
#include "RD/RDGameInstance.h"
#include "RD/RDMonster.h"
#include "RD/RDSection.h"
#include "RD/RDWild.h"
#include "Components/CapsuleComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList32c, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDHerds32(TEXT("rd.Herds32"), 1, TEXT("The wilds' herds, hunters, hordes and bands (1), or none (0)"));
	TAutoConsoleVariable<int32> CVarRDHerdBodies32(TEXT("rd.HerdBodies32"), 24, TEXT("The most of their bodies in the wilds at a time"));
	TAutoConsoleVariable<int32> CVarRDJunkCars32(TEXT("rd.JunkCars32"), 1, TEXT("The junk vehicles crossing the wasteland (1), or none (0)"));
	constexpr double RDL32cCell = 420.0;
	constexpr int64 RDL32cKeys = 16LL << 40;
	int64 RDL32cKey(int32 Id, int32 N) { return RDL32cKeys + (int64)(uint32)Id * 32 + (N & 31); }
	int32 RDL32cId(FIntPoint Cell) { return ((Cell.X & 0xFFF) << 12) | (Cell.Y & 0xFFF); }
	// (what a cell's draw hangs on: the hour, and the vehicles' switch, which read from a cell already asked did nothing: 888 junkcars32, h32c)
	FIntVector RDL32cCacheKey(FIntPoint Cell, float Hour) { return FIntVector(Cell.X, Cell.Y, (Hour >= 20.f || Hour < 5.f ? 1 : 0) + (CVarRDJunkCars32.GetValueOnGameThread() != 0 ? 2 : 0)); }
	// (PR 12: a driven group's loop: two straights 2 A long, a half circle of radius B at each end; S metres along it)
	FVector2D RDL32cLoop(double S, double A, double B, double Turn)
	{
		const double Hc = PI * B, P = 4.0 * A + 2.0 * Hc; S = FMath::Fmod(S, P); if (S < 0.0) S += P; FVector2D Q;
		if (S < 2.0 * A) Q = FVector2D(-A + S, -B);
		else if ((S -= 2.0 * A) < Hc) Q = FVector2D(A + B * FMath::Sin(S / B), -B * FMath::Cos(S / B));
		else if ((S -= Hc) < 2.0 * A) Q = FVector2D(A - S, B);
		else { S -= 2.0 * A; Q = FVector2D(-A - B * FMath::Sin(S / B), B * FMath::Cos(S / B)); }
		return Q.GetRotated(FMath::RadiansToDegrees(Turn));
	}
}

bool ARDDungeonGenerator::HerdOf32(FIntPoint Cell, FHerd32& Out) const
{
	const bool bNight = TownHour >= 20.f || TownHour < 5.f;
	const bool bCars = CVarRDJunkCars32.GetValueOnGameThread() != 0;
	const FIntVector Ck = RDL32cCacheKey(Cell, TownHour);
	if (const FHerd32* Got = HerdCache32.Find(Ck)) { Out = *Got; return Got->Kind >= 0; }
	FHerd32 H; const FRDWildWorld& W = *Wild;
	auto U = [&](int32 K) { return FRDWildWorld::Rand01(Cell.X, Cell.Y, W.Seed + 3270u + K); };
	const FVector2D C((Cell.X + 0.2 + 0.6 * U(0)) * RDL32cCell, (Cell.Y + 0.2 + 0.6 * U(1)) * RDL32cCell);
	if (C.X > W.Xs + 500.0 && C.Y > W.Yw + 500.0 && C.X < W.Xn - 500.0 && C.Y < W.Ye - 500.0)
	{
		FRDWSample S; W.Sample(C.X, C.Y, S, false);
		const FString Bn = W.BiomeName(S.Biome); float Sum = 0.f; TArray<TPair<int32, float>, TInlineAllocator<16>> Ks;
		for (int32 I = 0; I < HerdKinds32.Num(); ++I)
			if (HerdKinds32[I].Biomes.Contains(Bn)) { const float Wg = bNight && HerdKinds32[I].NightWeight >= 0.f ? HerdKinds32[I].NightWeight : HerdKinds32[I].Weight; if (Wg > 0.f) { Ks.Add({ I, Wg }); Sum += Wg; } }
		double Dt = 1e12; if (Ks.Num() > 0) W.NearestTown(C.X, C.Y, Dt);
		bool bOk = Ks.Num() > 0 && Sum > 0.f && U(2) < HerdChance32 && Dt > 1200.0 && S.WaterKind == 0 && S.Road < 0.1f && S.Field < 0.2f && S.Lava < 0.05f && S.FarmKind != 4;
		if (bOk)
		{
			float X = U(3) * Sum; for (const auto& K : Ks) { H.Kind = K.Key; if ((X -= K.Value) <= 0.f) break; }
			// (the vehicles off: their cells stay empty, every other group where it was)
			const bool bOff = !bCars && HerdKinds32[H.Kind].DriveCms > 0.f;
			const FRDHerdKind32& Kd = HerdKinds32[H.Kind];
			// (its round on dry land no steeper than a beast walks, else a smaller one, else none)
			bOk = false;
			for (const float Share : { 1.f, 0.5f, 0.2f })
			{
				if (bOff) break;
				const float R = FMath::Max(Kd.RoundM * Share, 6.f); float Last = 0.f; bool bDry = true;
				if (Kd.DriveCms > 0.f)
				{
					// (a driven one's loop, every 12 m of it: dry, no steeper than a vehicle climbs)
					const double Pr = 4.0 * R + 2.0 * PI * Kd.TurnM; const int32 Nq = FMath::CeilToInt(Pr / 12.0); H.Phase = U(4) * 2.f * PI;
					for (int32 K = 0; K <= Nq && bDry; ++K)
					{
						const FVector2D P = C + RDL32cLoop(K * Pr / Nq, R, Kd.TurnM, H.Phase); FRDWSample Q; W.Sample(P.X, P.Y, Q, false);
						bDry = Q.WaterKind == 0 && Q.Lava < 0.05f && (K == 0 || FMath::Abs(Q.H - Last) < 12.f * 0.32f); Last = Q.H;
					}
					if (bDry) { H.R = R; bOk = true; break; }
					continue;
				}
				for (int32 K = 0; K <= 12 && bDry; ++K)
				{
					FRDWSample Q; W.Sample(C.X + R * FMath::Cos(K * PI / 6.0), C.Y + R * FMath::Sin(K * PI / 6.0), Q, false);
					bDry = Q.WaterKind == 0 && Q.Lava < 0.05f && (K == 0 || FMath::Abs(Q.H - Last) < FMath::Max(R * 0.52f * 0.45f, 1.5f)); Last = Q.H;
				}
				if (bDry) { H.R = R; bOk = true; break; }
			}
			// (off the places' own ground)
			if (bOk)
			{
				TArray<FRDWildPlace> Ps; const double Rr = H.R + (Kd.DriveCms > 0.f ? Kd.TurnM : 0.0) + 60.0; const FIntPoint A(FMath::FloorToInt((C.X - Rr - W.Xs) / W.PlaceCellM), FMath::FloorToInt((C.Y - Rr - W.Yw) / W.PlaceCellM)),
					B(FMath::FloorToInt((C.X + Rr - W.Xs) / W.PlaceCellM), FMath::FloorToInt((C.Y + Rr - W.Yw) / W.PlaceCellM));
				for (int32 I = A.X; I <= B.X; ++I) for (int32 J = A.Y; J <= B.Y; ++J) W.PlacesIn(FIntPoint(I, J), Ps);
				for (const FRDWildPlace& P : Ps) if (FVector2D::Distance(P.At, C) < Rr + (P.Kind == TEXT("village") ? 110.0 : 30.0)) bOk = false;
			}
			if (bOk)
			{
				H.C = C; H.Id = RDL32cId(Cell); if (bNight && HerdKinds32.ContainsByPredicate([&](const FRDHerdKind32& X) { return X.NightWeight >= 0.f && X.Biomes.Contains(Bn); })) H.Id |= 0x1000000; H.Phase = U(4) * 2.f * PI; H.Tier = FMath::Clamp(W.TierAt(C.X, C.Y), 1, GameTierMax);
				H.N = Kd.MinN + FMath::Min((int32)(U(5) * (Kd.MaxN - Kd.MinN + 1)), FMath::Max(Kd.MaxN - Kd.MinN, 0)); H.N = FMath::Clamp(H.N, 1, 30); H.Sign = U(6) < 0.5f ? -1.f : 1.f;
			}
			else H.Kind = -1;
			// (its watering place: the nearest water's edge within 150 m of its round's middle, a function of the world alone)
			if (H.Kind >= 0 && U(7) < HerdKinds32[H.Kind].DrinkShare)
				for (float Dq = 25.f; Dq <= 150.f && !H.bDrinks; Dq += 25.f)
					for (int32 K = 0; K < 16 && !H.bDrinks; ++K)
					{
						const FVector2D Dir(FMath::Cos(K * PI / 8.0), FMath::Sin(K * PI / 8.0)); FRDWSample Q; W.Sample(C.X + Dir.X * Dq, C.Y + Dir.Y * Dq, Q, false);
						if (Q.WaterKind == 0) continue;
						// (back from the water to the last dry ground, and 3 m on)
						for (float Bk = Dq; Bk > 0.f; Bk -= 2.f) { FRDWSample Q2; W.Sample(C.X + Dir.X * Bk, C.Y + Dir.Y * Bk, Q2, false); if (Q2.WaterKind == 0) { H.Drink = C + Dir * FMath::Max(Bk - 3.0, 0.0); H.bDrinks = true; break; } }
					}
		}
	}
	HerdCache32.Add(Ck, H); Out = H; return H.Kind >= 0;
}

FVector2D ARDDungeonGenerator::HerdPoint32(const FHerd32& H, double T) const
{
	if (const FRDHerdKind32& Kd = HerdKinds32[H.Kind]; Kd.DriveCms > 0.f) return H.C + RDL32cLoop(H.Sign * T * Kd.DriveCms * 0.01, H.R, Kd.TurnM, H.Phase);
	// (a drinking group: five minutes of its round, then down to the water at a walk, and there)
	if (H.bDrinks)
	{
		const double Cw = 480.0, Kw = FMath::FloorToDouble((T + H.Id % 480) / Cw), Fw = (T + H.Id % 480) - Kw * Cw;
		if (Fw > 300.0)
		{
			FHerd32 Dry = H; Dry.bDrinks = false; const FVector2D A0 = HerdPoint32(Dry, Kw * Cw + 300.0 - H.Id % 480);
			const double L = FVector2D::Distance(A0, H.Drink); return L < 1.0 ? H.Drink : FMath::Lerp(A0, H.Drink, FMath::Min((Fw - 300.0) * 0.9 / L, 1.0));
		}
	}
	// (along its round at 70 cm/s for 35 s, then 45 s where it stands, by the clock: the same for whoever comes to it)
	const double Cy = 80.0, K = FMath::FloorToDouble(T / Cy), F = FMath::Min(T - K * Cy, 35.0);
	const double A = H.Phase + H.Sign * (K * 35.0 + F) * 0.7 / FMath::Max((double)H.R, 1.0);
	return H.C + FVector2D(FMath::Cos(A), FMath::Sin(A)) * (HerdKinds32[H.Kind].RoundM <= 0.f ? 0.0 : (double)H.R);
}

ARDMonster* ARDDungeonGenerator::LayHerdOne32(const FHerd32& H, int32 N, const FVector2D& AtM)
{
	const FRDHerdKind32& K = HerdKinds32[H.Kind];
	if (K.Defs.Num() == 0) return nullptr;
	const uint32 Hh = FRDWildWorld::Hash(H.Id, 3300 + N, Wild ? Wild->Seed : 0);
	// (which of its kinds: the first is always its first; the rest by their shares)
	int32 Di = 0;
	if (N > 0 && K.Defs.Num() > 1) { float Sum = 0.f; for (int32 I = 0; I < K.Defs.Num(); ++I) Sum += K.Shares.IsValidIndex(I) ? K.Shares[I] : 1.f; float X = (Hh % 1000u) / 1000.f * Sum; for (int32 I = 0; I < K.Defs.Num(); ++I) { Di = I; if ((X -= K.Shares.IsValidIndex(I) ? K.Shares[I] : 1.f) <= 0.f) break; } }
	const FName Dn = K.Defs[Di]; const int32 Mi = Monsters.IndexOfByPredicate([&](const FRDMonsterDef& D) { return D.Name == Dn; });
	if (!Monsters.IsValidIndex(Mi) || !Monsters[Mi].Mesh) return nullptr;
	const FVector Ground(AtM.X * 100.0, AtM.Y * 100.0, WildGroundZ(FVector(AtM.X * 100.0, AtM.Y * 100.0, 0.0)));
	float Hm = 1.f, Dm = 1.f; if (K.Strength >= 0.f) GiantStrength18(FMath::Min(H.Tier, GameTierMax - 1), Mi, K.Strength, Hm, Dm);
	const bool bYoung = N > 0 && ((Hh >> 12) % 1000u) / 1000.f < K.Young;
	const FString Title = bYoung ? FString::Printf(TEXT("Young %s"), *Monsters[Mi].Title) : FString();
	ARDMonster* M = SpawnWildMonsterAt(Monsters[Mi], Ground, (float)((Hh >> 3) % 360u), (int32)Hh, H.Tier, 1.f, Title);
	if (!M) return nullptr;
	const float Sc = (bYoung ? K.YoungScale : 1.f) * (0.94f + 0.12f * ((Hh >> 20) % 100u) / 100.f);
	M->Empower(H.Tier, Hm * (bYoung ? 0.35f : 1.f), Dm * (bYoung ? 0.4f : 1.f), Sc, Title);
	M->SetWalkScale18(FMath::Sqrt(Sc), Sc);
	M->bPassive18 = K.bPassive; M->HerdId32 = H.Id; if (bYoung) M->bFlees32 = true;
	if (const USkeletalMeshComponent* Mc = M->GetMesh()) { const FBoxSphereBounds B = Mc->CalcBounds(Mc->GetComponentTransform()); M->BodyRadius18 = FMath::Max(M->BodyRadius18, (float)FMath::Min(B.BoxExtent.X, B.BoxExtent.Y) * 0.8f); }
	M->WildLeash = FMath::Max(M->WildLeash, (K.RoundM + 40.f) * 100.f);
	return M;
}

bool RDGait34On();          // (RDList34e.cpp)
void ARDDungeonGenerator::DropHerds32()
{
	for (auto& Kv : Herds32) for (TWeakObjectPtr<ARDMonster>& M : Kv.Value.Ms) if (M.IsValid() && !M->IsDead()) M->Destroy();
	Herds32.Reset();
}

void ARDDungeonGenerator::TickHerds32(float Dt, const FVector& Her)
{
	if ((HerdLook32 -= Dt) > 0.f) return;
	HerdLook32 = 0.2f;
	if (!bWild || !IsWildReady() || HerdKinds32.Num() == 0) return;
	if (CVarRDHerds32.GetValueOnGameThread() == 0) { if (Herds32.Num() > 0) DropHerds32(); return; }
	const FVector2D H2(Her.X / 100.0, Her.Y / 100.0); const double Now = GetWorld()->GetTimeSeconds();
	const FIntPoint C0(FMath::FloorToInt(H2.X / RDL32cCell), FMath::FloorToInt(H2.Y / RDL32cCell));
	if (HerdCache32.Num() > 4000) HerdCache32.Reset();
	int32 Bodies = 0; for (auto& Kv : Herds32) for (const TWeakObjectPtr<ARDMonster>& M : Kv.Value.Ms) if (M.IsValid() && !M->IsDead()) ++Bodies;
	// ---- the groups near her, the nearest first
	struct FNear { double D; FHerd32 H; FVector2D P; }; TArray<FNear> Ns; bool bAsked = false;
	for (int32 I = -1; I <= 1; ++I) for (int32 J = -1; J <= 1; ++J)
	{
		// (one laid by day stays what it is after dusk, and at dawn, until she leaves it: looked for first, for the cell's draw at the other hour may be none)
		const FIntPoint Cl = C0 + FIntPoint(I, J); const int32 Id = RDL32cId(Cl); FHerd32 H;
		const FLaidHerd32* L = Herds32.Find(Id); if (!L) L = Herds32.Find(Id | 0x1000000);
		if (L) { H = L->H; if (CVarRDJunkCars32.GetValueOnGameThread() == 0 && HerdKinds32[H.Kind].DriveCms > 0.f) continue; }
		else
		{
			// (one cell drawn a tick: each asks the world some hundred points)
			const bool bKnown = HerdCache32.Contains(RDL32cCacheKey(Cl, TownHour)); if (!bKnown && bAsked) continue; bAsked |= !bKnown;
			if (!HerdOf32(Cl, H)) continue;
		}
		const FVector2D P = HerdPoint32(H, Now); Ns.Add({ FVector2D::Distance(P, H2), H, P });
	}
	for (auto& Kv : Herds32) if (Kv.Key >= 0x3000000) { const FVector2D P = HerdPoint32(Kv.Value.H, Now); Ns.Add({ FVector2D::Distance(P, H2), Kv.Value.H, P }); }          // (a test's)
	Ns.Sort([](const FNear& A, const FNear& B) { return A.D < B.D; });
	TSet<int32> Keep; bool bLaid = false;
	const URDGameInstance* GI = URDGameInstance::Of(this);
	for (const FNear& N : Ns)
	{
		FLaidHerd32* L = Herds32.Find(N.H.Id);
		if (N.D > (L ? HerdDropM32 : HerdReachM32)) continue;
		Keep.Add(N.H.Id);
		if (!L) { FLaidHerd32 Nl; Nl.H = N.H; Nl.Ms.SetNum(N.H.N); Nl.Down.Init(false, N.H.N); L = &Herds32.Add(N.H.Id, Nl); for (int32 K = 0; K < N.H.N; ++K) L->Down[K] = HerdDown32.Contains(RDL32cKey(N.H.Id, K)) || (GI && GI->WildKilled.Contains(RDL32cKey(N.H.Id, K))); }
		const FRDHerdKind32& Kd = HerdKinds32[N.H.Kind];
		// ---- where the herd is now; a hunter's by the nearest herd one time in three
		FVector2D P = N.P; bool bAtPrey34 = false;
		if (Kd.bHunter && ((int64)(Now / 120.0) + N.H.Id) % 3 == 0)
		{
			double Bd = 220.0; for (const FNear& O : Ns) if (HerdKinds32[O.H.Kind].bPassive && Herds32.Contains(O.H.Id)) { const double D = FVector2D::Distance(O.P, N.P); if (D < Bd) { Bd = D; P = O.P; bAtPrey34 = true; } }
		}
		const double Sp = Kd.SpreadM; int32 Alive = 0;
		for (int32 K = 0; K < L->H.N; ++K)
		{
			// (its own place in it: a sunflower's, so none stands in another)
			const double Rr = K == 0 ? 0.0 : Sp * FMath::Sqrt((double)K), Aa = K * 2.39996 + N.H.Phase; FVector2D Q = P + FVector2D(FMath::Cos(Aa), FMath::Sin(Aa)) * Rr;
			// (PR 12: a driven one behind the one before it on their loop; its lead for its steering added below)
			const double Lag = Kd.DriveCms > 0.f ? K * Sp * 100.0 / Kd.DriveCms : 0.0; if (Kd.DriveCms > 0.f) Q = HerdPoint32(L->H, Now - Lag);
			ARDMonster* M = L->Ms[K].Get();
			if (!M)
			{
				if (L->Down[K] || bLaid || Bodies >= CVarRDHerdBodies32.GetValueOnGameThread() || L->Gone.Contains(K)) continue;
				// (not under her eyes nearer than 45 m; on dry ground)
				if (FVector2D::Distance(Q, H2) < 45.0) continue;
				FRDWSample S; Wild->Sample(Q.X, Q.Y, S, false); RDPool34Apply(*Wild, Q.X, Q.Y, S);
				// (the list of 2026-12-28, PR 8: a place in the water is closer in, half way and then a quarter, or later, once the herd has moved on. It was given up for good: a herd met at its water was one body of five)
				if (RDGait34On() && S.WaterKind != 0 && S.Lava <= 0.05f) for (const double F : { 0.5, 0.25 }) { const FVector2D Qi = P + (Q - P) * F; if (K == 0 || S.WaterKind == 0 || Rr * F < 3.0 || FVector2D::Distance(Qi, H2) < 45.0) break; FRDWSample Si; Wild->Sample(Qi.X, Qi.Y, Si, false); RDPool34Apply(*Wild, Qi.X, Qi.Y, Si); if (Si.WaterKind == 0 && Si.Lava <= 0.05f) { S = Si; Q = Qi; } }
				if (S.WaterKind != 0 || S.Lava > 0.05f) { if (!RDGait34On() || S.Lava > 0.05f) L->Gone.Add(K); continue; }
				// (PR 12: a driven one only where its own length is clear, else a moment later farther along: one laid against a rock stood there: 888 junkcars32, h32b)
				if (Kd.DriveCms > 0.f)
				{
					const FVector2D Wy = (HerdPoint32(L->H, Now - Lag + 1.0) - Q).GetSafeNormal();
					auto At = [&](double F) { FVector V((Q.X + Wy.X * F) * 100.0, (Q.Y + Wy.Y * F) * 100.0, 0.0); V.Z = WildGroundZ(V) + 150.0; return V; };
					const FVector Af = At(5.5), Ab = At(-5.5);          // (laid along the ground under it, its foot 60 cm over it)
					FCollisionObjectQueryParams Oq; Oq.AddObjectTypesToQuery(ECC_WorldStatic); Oq.AddObjectTypesToQuery(ECC_WorldDynamic);
					if (GetWorld()->OverlapAnyTestByObjectType((Af + Ab) * 0.5, (Af - Ab).Rotation().Quaternion(), Oq, FCollisionShape::MakeBox(FVector(560.f, 190.f, 90.f)))) continue;
				}
				M = LayHerdOne32(L->H, K, Q); if (!M) { L->Gone.Add(K); continue; }
				L->Ms[K] = M; bLaid = true; ++Bodies;
			}
			if (M->IsDead()) continue;
			++Alive;
			if (M->IsAggro()) continue;
			if (Kd.DriveCms > 0.f) { const FVector2D Qa = HerdPoint32(L->H, Now - Lag + 1.3); M->HomeAt = FVector(Qa.X * 100.0, Qa.Y * 100.0, M->GetActorLocation().Z); continue; }
			// (toward its place once it is far from it: it stands and grazes between)
			const double D = FVector2D::Distance(FVector2D(M->GetActorLocation()) / 100.0, Q);
			M->HomeAt = FVector(Q.X * 100.0, Q.Y * 100.0, WildGroundZ(FVector(Q.X * 100.0, Q.Y * 100.0, 0.0)) + 100.f);
			const bool bFar34 = D > FMath::Max(Sp * 0.6, 4.0);
			if (!RDGait34On()) { M->HerdSpeed34 = 0.f; if (bFar34) M->WalkTo15(M->HomeAt); }
			else { const FVector2D Dr = bAtPrey34 ? FVector2D::ZeroVector : (HerdPoint32(L->H, Now + 1.0) - HerdPoint32(L->H, Now)) * 100.0; M->HerdGo34(M->HomeAt, FVector(Dr.X, Dr.Y, 0.0), bFar34); }          // (the list of 2026-12-28, PR 8)
		}
		L->Alive = Alive;
	}
	for (auto It = Herds32.CreateIterator(); It; ++It)
	{
		if (Keep.Contains(It.Key())) continue;
		bool bBusy = false; for (const TWeakObjectPtr<ARDMonster>& M : It.Value().Ms) if (M.IsValid() && !M->IsDead() && M->IsAggro() && FVector::Dist2D(M->GetActorLocation(), Her) < 60000.f) bBusy = true;
		if (bBusy) continue;
		for (const TWeakObjectPtr<ARDMonster>& M : It.Value().Ms) if (M.IsValid() && !M->IsDead()) M->Destroy();
		It.RemoveCurrent();
	}
}

bool ARDDungeonGenerator::OnHerdKilled32(ARDMonster* M, bool bHers)
{
	if (!M || M->HerdId32 < 0) return false;
	WildRoamers.AddUnique(M);          // (its body gone once she is 250 m off: nothing else ever took one away)
	FLaidHerd32* L = Herds32.Find(M->HerdId32); if (!L) return false;
	const int32 N = L->Ms.IndexOfByPredicate([&](const TWeakObjectPtr<ARDMonster>& O) { return O.Get() == M; }); if (N < 0) return false;
	L->Down[N] = true; const int64 Key = RDL32cKey(L->H.Id, N);
	if (!bHers) { HerdDown32.Add(Key); return true; }
	if (URDGameInstance* GI = URDGameInstance::Of(this); GI && L->H.Id < 0x3000000) GI->WildKilled.AddUnique(Key);
	// (what its body gives besides the harvest, by its own hash: the same whenever it is killed)
	TArray<FName> Got; const TArray<FString>& Lt = HerdKinds32[L->H.Kind].Loot;
	for (int32 I = 0; I < Lt.Num(); ++I)
	{
		FString It, Ch; if (!Lt[I].Split(TEXT("|"), &It, &Ch)) { It = Lt[I]; Ch = TEXT("1"); }
		// (PR 11: a rusty weapon of its killer's land's quality: what the raider held was past use, this one is not)
		if (It == TEXT("@rusty") && RustyWeapons32.Num() > 0)
			It = SmithBandAt16(RustyWeapons32[FMath::Clamp((int32)(FRDWildWorld::Rand01(L->H.Id, N * 16 + I, 3272u) * RustyWeapons32.Num()), 0, RustyWeapons32.Num() - 1)].ToString(), FMath::Max(M->Tier, 1)).ToString();
		if (FindItem(FName(*It)) >= 0 && FRDWildWorld::Rand01(L->H.Id, N * 16 + I, 3271u) < FCString::Atof(*Ch)) Got.Add(FName(*It));
	}
	if (Got.Num() > 0) DropHarvest(M->GetActorLocation(), Got, FMath::Max(M->Tier, 1));
	return true;
}

ARDMonster* ARDDungeonGenerator::HerdShaker32(const FVector& Her, float& BestD) const
{
	ARDMonster* Best = nullptr;
	for (const auto& Kv : Herds32)
		if (HerdKinds32.IsValidIndex(Kv.Value.H.Kind) && HerdKinds32[Kv.Value.H.Kind].bShakes)
			for (const TWeakObjectPtr<ARDMonster>& W : Kv.Value.Ms)
				if (ARDMonster* M = W.Get(); M && !M->IsDead() && M->GetVelocity().Size2D() > 30.f) { const float D = FVector::Dist2D(M->GetActorLocation(), Her); if (D < BestD) { BestD = D; Best = M; } }
	return Best;
}

// ================================================================================================ the tests
TArray<FString> ARDDungeonGenerator::GetHerds32(float Xm, float Ym, float HalfM) const
{
	TArray<FString> Out; if (!IsWildReady() || CVarRDHerds32.GetValueOnGameThread() == 0) return Out;
	const FIntPoint A(FMath::FloorToInt((Xm - HalfM) / RDL32cCell), FMath::FloorToInt((Ym - HalfM) / RDL32cCell)), B(FMath::FloorToInt((Xm + HalfM) / RDL32cCell), FMath::FloorToInt((Ym + HalfM) / RDL32cCell));
	auto Say = [&](const FHerd32& H)
	{
		const FLaidHerd32* L = Herds32.Find(H.Id); const FVector2D P = HerdPoint32(H, GetWorld()->GetTimeSeconds());
		FString Ms; if (L) for (const TWeakObjectPtr<ARDMonster>& M : L->Ms) if (M.IsValid()) Ms += FString::Printf(TEXT("%s%s:%.0f:%.0f:%.0f:%d:%d"), Ms.IsEmpty() ? TEXT("") : TEXT(";"), *M->MonsterName.ToString(), M->GetActorLocation().X, M->GetActorLocation().Y, M->GetVelocity().Size2D(), M->IsDead() ? 1 : 0, M->IsAggro() ? 1 : 0);
		Out.Add(FString::Printf(TEXT("%d|%s|%d|%d|%.1f|%.1f|%.0f|%.1f|%.1f|%s|%s"), H.Id, *HerdKinds32[H.Kind].Id.ToString(), H.Tier, H.N, H.C.X, H.C.Y, H.R, P.X, P.Y, Ms.IsEmpty() ? TEXT("-") : *Ms, H.bDrinks ? *FString::Printf(TEXT("%.1f:%.1f"), H.Drink.X, H.Drink.Y) : TEXT("-")));
	};
	for (int32 I = A.X; I <= B.X; ++I) for (int32 J = A.Y; J <= B.Y; ++J) { FHerd32 H; if (HerdOf32(FIntPoint(I, J), H)) Say(H); }
	for (const auto& Kv : Herds32) if (Kv.Key >= 0x3000000) Say(Kv.Value.H);
	return Out;
}

int32 ARDDungeonGenerator::LayTestHerd32(FName Kind, float Xm, float Ym, int32 N, int32 Tier)
{
	const int32 K = HerdKinds32.IndexOfByPredicate([&](const FRDHerdKind32& X) { return X.Id == Kind; });
	if (K < 0 || !Wild.IsValid()) return -1;
	FHerd32 H; H.Kind = K; H.C = FVector2D(Xm, Ym); H.R = FMath::Max(HerdKinds32[K].RoundM * 0.2f, 6.f); H.C.X -= HerdKinds32[K].RoundM <= 0.f ? 0.f : H.R; H.N = FMath::Clamp(N, 1, 30); H.Tier = FMath::Clamp(Tier, 1, GameTierMax); H.Phase = 0.f;
	H.Id = 0x3000000 + HerdTests32++;
	FLaidHerd32 L; L.H = H; L.Ms.SetNum(H.N); L.Down.Init(false, H.N); Herds32.Add(H.Id, L);
	return H.Id;
}

AActor* ARDDungeonGenerator::LayTestWall32(const FVector& At, float Yaw, const FVector& Size)
{
	// (tests: a solid block of Size metres; Python cannot spawn into play)
	FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; Sp.ObjectFlags |= RF_Transient;
	AActor* A = GetWorld() ? GetWorld()->SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, Sp) : nullptr; if (!A) return nullptr;
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(A);
	C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"))); C->SetCollisionProfileName(TEXT("BlockAll"));
	A->SetRootComponent(C); C->SetWorldTransform(FTransform(FRotator(0.f, Yaw, 0.f), At, Size)); C->RegisterComponent();
	return A;
}

ACameraActor* ARDDungeonGenerator::LayTestCamera32(const FVector& At, const FRotator& Rot)
{
	FActorSpawnParameters Sp; Sp.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn; Sp.ObjectFlags |= RF_Transient;
	ACameraActor* A = GetWorld() ? GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FTransform(Rot, At), Sp) : nullptr;
	if (A && A->GetCameraComponent()) A->GetCameraComponent()->bConstrainAspectRatio = false;
	return A;
}

void ARDDungeonGenerator::ClearTestHerds32()
{
	for (auto It = Herds32.CreateIterator(); It; ++It) if (It.Key() >= 0x3000000) { for (const TWeakObjectPtr<ARDMonster>& M : It.Value().Ms) if (M.IsValid()) M->Destroy(); It.RemoveCurrent(); }
}