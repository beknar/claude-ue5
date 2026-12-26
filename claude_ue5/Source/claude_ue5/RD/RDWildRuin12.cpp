// The list of 2026-11-12's third phase: twenty kinds of ruins in the wilderness ("have at least 20 kinds of ruins"; "add these
// ruin types in the wilderness: temple ruins, castle and fortress ruins, abbey and monastery ruins, jungle-swallowed cities, tells,
// barrows and burial mounds, megalithic monuments, rock-cut architecture, cliff dwellings, underground cities and catacombs,
// submerged ruins, ash-buried cities, sand-buried cities, amphitheaters and theaters, infrastructure ruins, ghost towns, industrial
// ruins, war ruins and memorials, exclusion-zone ruins, follies"). A wild place of kind "ruins" is one of WildRuinKinds (924, from
// SourceArt/wilderness/ruins12.json) chosen from its id among the kinds of its biome; its parts are laid from pack meshes
// (WildPieces, "r12_<name>#<n>") by a small layout language, from the place's own random stream (the world's other draws
// untouched), with a container or two (the wild boxes, kept looted under keys of their own) and, for some, guardians.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDProcMesh21.h"          // (the list of 2026-12-01: a procedural mesh whose collision is its own)
#include "RD/RDWild.h"
#include "RD/RDGameInstance.h"
#include "RD/RDCombat.h"
#include "RD/RDMonster.h"
#include "RD/RDSection.h"
#include "Components/DecalComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "ProceduralMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "PhysicsEngine/BodySetup.h"
#include "Kismet/GameplayStatics.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDRuin12, Log, All);

namespace
{
	/** a part's line as key=value pairs */
	TMap<FString, FString> RDR12Parse(const FString& Line)
	{
		TMap<FString, FString> Out;
		TArray<FString> Kv; Line.ParseIntoArray(Kv, TEXT(";"), true);
		for (const FString& S : Kv)
		{
			FString K, V;
			if (S.Split(TEXT("="), &K, &V)) Out.Add(K.TrimStartAndEnd(), V.TrimStartAndEnd());
		}
		return Out;
	}
	/** a number or a range "lo-hi" drawn from R (a leading minus is a sign, not a range) */
	float RDR12Num(const TMap<FString, FString>& M, const TCHAR* Key, float Def, FRandomStream& R)
	{
		const FString* V = M.Find(Key);
		if (!V || V->IsEmpty()) return Def;
		const int32 Dash = V->Find(TEXT("-"), ESearchCase::CaseSensitive, ESearchDir::FromStart, 1);
		if (Dash > 0) return R.FRandRange(FCString::Atof(*V->Left(Dash)), FCString::Atof(*V->Mid(Dash + 1)));
		return FCString::Atof(**V);
	}
	// (a ruin's container keys: (3 << 40) + its id x 8 + n, above the farms' (1 << 40) and the houses' (2 << 40); a lair's
	// cover's (4 << 40): LayWildParts' KeyBase)
}

namespace
{
	/** a rise of the land's height share at T (0 its middle, 1 its foot): a dome, or a cone with a crater of Cr of its radius (one rule
	 *  for the mesh laid and for what stands on it) */
	float RDR12LandProfile(const FString& Type, float T, float Cr)
	{
		T = FMath::Clamp(T, 0.f, 1.f);
		// (phase 2: a patch lies on the ground as it is, its height throughout (a salt pan's crust))
		// (eased down over its last 15 % to its foot under the ground (PR #66's review: whole to its rim, the rim stood as a 10 cm lip))
		if (Type == TEXT("patch")) return 1.f - FMath::SmoothStep(0.85f, 1.f, T);
		// (the sixth phase: a butte, a mesa's small kin: a flat top to 0.7 of its reach, sheer sides down to a talus apron at 0.15 of its
		// height, the apron out to its foot)
		if (Type == TEXT("mesa")) return T < 0.7f ? 1.f : T < 0.86f ? FMath::Lerp(1.f, 0.15f, FMath::SmoothStep(0.7f, 0.86f, T)) : 0.15f * (1.f - FMath::SmoothStep(0.86f, 1.f, T));
		if (Type == TEXT("cone") && Cr > 0.f)
		{
			if (T < Cr) return 1.f - 0.5f * (1.f - FMath::Square(T / Cr));
			return FMath::Pow(FMath::Clamp(1.f - (T - Cr) / (1.f - Cr), 0.f, 1.f), 1.15f);
		}
		return FMath::Pow(FMath::Clamp(1.f - T * T, 0.f, 1.f), 1.5f);
	}
	/** water a ruin can stand in (over 30 cm deep), and ground with none at all (the shore) */
	bool RDR12Deep(const FRDWildWorld& W, const FVector2D& At) { FRDWSample S; W.Sample(At.X, At.Y, S, false); return S.WaterKind != 0 && S.Water > S.H + 0.3f; }
	bool RDR12Dry(const FRDWildWorld& W, const FVector2D& At) { FRDWSample S; W.Sample(At.X, At.Y, S, false); return S.WaterKind == 0 || S.Water <= S.H; }
}

const ARDDungeonGenerator::FRuinPick& ARDDungeonGenerator::WildRuinPickOf(const FRDWildPlace& P) const
{
	// (one answer a place, worked out once: the kind, the scan for water and the ruin's middle and shore were asked four or
	// five times for each ruin as its chunk was made, each scan its own (PR #56's review: the kind's scan and the middle's were
	// on different grids, and the middle could miss the water the kind had found))
	if (const FRuinPick* Got = WildRuinPicks.Find(P.Id)) return *Got;
	FRuinPick& Pk = WildRuinPicks.Add(P.Id);
	Pk.Centre = Pk.Shore = P.At;
	if (!Wild || P.Kind != TEXT("ruins") || !P.Quest.IsEmpty() || WildRuinKinds.Num() == 0) return Pk;
	const FString Bn = Wild->Biomes.IsValidIndex(P.Biome) ? Wild->Biomes[P.Biome].Name : FString();
	auto Fits = [&](const FRDWildRuinKind& K) { return K.Biomes.Contains(TEXT("*")) || K.Biomes.Contains(Bn); };
	// (water within 300 m: the submerged ruins' ground. A place is never on water nor on land under 2 m: of the 340 ruins round
	// Brokenspire none had water within 30 m, nor within 80 m. Only where a water kind fits the biome: rings out every 25 m,
	// eight ways each, the nearest wet sample first)
	bool bWet = false; FVector2D Hit = P.At, Way(1, 0);
	if (WildRuinKinds.ContainsByPredicate([&](const FRDWildRuinKind& K) { return K.bWater && Fits(K); }))
		for (float Rr = 25.f; Rr <= 300.f && !bWet; Rr += 25.f)
			for (int32 I = 0; I < 8 && !bWet; ++I)
			{
				const FVector2D D(FMath::Cos(I * PI / 4.f), FMath::Sin(I * PI / 4.f));
				if (RDR12Deep(*Wild, P.At + D * Rr)) { bWet = true; Hit = P.At + D * Rr; Way = D; }
			}
	Pk.Kind = PickWildKind(WildRuinKinds, P, 0x1212, bWet);
	if (Pk.Kind < 0 || !WildRuinKinds[Pk.Kind].bWater) return Pk;
	// (into the water the kind found: its edge walked back to the metre, the middle 12 m past it if that is still deep (a stream
	// may be narrower: then the wet sample itself), the shore the first ground with no water at all from 3 m before the edge)
	FVector2D Edge = Hit;
	for (int32 S = 1; S <= 25; ++S) { const FVector2D Q = Hit - Way * float(S); if (!RDR12Deep(*Wild, Q)) break; Edge = Q; }
	const FVector2D Mid = Edge + Way * 12.f;
	Pk.Centre = RDR12Deep(*Wild, Mid) ? Mid : Hit;
	Pk.Shore = P.At;
	for (int32 S = 3; S <= 40; ++S) { const FVector2D Q = Edge - Way * float(S); if (RDR12Dry(*Wild, Q)) { Pk.Shore = Q; break; } }
	return Pk;
}

int32 ARDDungeonGenerator::WildRuinKindOf(const FRDWildPlace& P) const { return WildRuinPickOf(P).Kind; }

int32 ARDDungeonGenerator::PickWildKind(const TArray<FRDWildRuinKind>& T, const FRDWildPlace& P, uint32 Salt, bool bWet) const
{
	// (a kind of the table by the place's biome ("*": any) and the kinds' weights, from a hash of its id; the water kinds only
	// where water was found)
	if (!Wild || T.Num() == 0) return -1;
	const FString Bn = Wild->Biomes.IsValidIndex(P.Biome) ? Wild->Biomes[P.Biome].Name : FString();
	float Sum = 0.f;
	TArray<float> W; W.SetNumZeroed(T.Num());
	for (int32 I = 0; I < T.Num(); ++I)
	{
		const FRDWildRuinKind& K = T[I];
		if ((K.bWater && !bWet) || (!K.Biomes.Contains(TEXT("*")) && !K.Biomes.Contains(Bn))) continue;
		W[I] = FMath::Max(K.Weight, 0.f); Sum += W[I];
	}
	if (Sum <= 0.f) return -1;
	float Pick = (FRDWildWorld::Hash(P.Id, Salt, Wild->Seed) & 0xFFFFFF) / float(0x1000000) * Sum;
	for (int32 I = 0; I < W.Num(); ++I) { if (W[I] <= 0.f) continue; if (Pick < W[I]) return I; Pick -= W[I]; }
	for (int32 I = W.Num() - 1; I >= 0; --I) if (W[I] > 0.f) return I;
	return -1;
}

bool ARDDungeonGenerator::FindNearestWildPlace(float X, float Y, float MaxKm, TFunctionRef<bool(const FRDWildPlace&, FVector2D&)> Match, FRDWildPlace& Out, FVector2D& OutAt) const
{
	// (rings of the world's place cells out from the point, on past the first ring that holds one until no nearer can be left:
	// a ring's nearest point is a cell less than its number off, and a ruin's middle may lie 320 m from its place (PR #57's
	// review: the first ring's best was not always the nearest))
	if (!Wild) return false;
	const FIntPoint C0 = Wild->PlaceCellOf(X, Y);
	const int32 Rmax = FMath::CeilToInt(MaxKm * 1000.0 / FRDWildWorld::PlaceCellM);
	double Best = 1e18; bool bGot = false;
	for (int32 Ring = 0; Ring <= Rmax; ++Ring)
	{
		if (bGot && FMath::Square(FMath::Max(0.0, (Ring - 1) * (double)FRDWildWorld::PlaceCellM - 320.0)) > Best) break;
		for (int32 I = -Ring; I <= Ring; ++I)
			for (int32 J = -Ring; J <= Ring; ++J)
			{
				if (FMath::Max(FMath::Abs(I), FMath::Abs(J)) != Ring) continue;
				TArray<FRDWildPlace> Ps; Wild->PlacesIn(C0 + FIntPoint(I, J), Ps);
				for (const FRDWildPlace& P : Ps)
				{
					FVector2D A;
					if (!Match(P, A)) continue;
					// (within MaxKm itself: the rings are whole 4 km cells, and a shelter "within 1.5 km" came back 4.9 km off)
					const double D = FVector2D::DistSquared(A, FVector2D(X, Y));
					if (D > FMath::Square(MaxKm * 1000.0)) continue;
					if (D < Best) { Best = D; Out = P; OutAt = A; bGot = true; }
				}
			}
	}
	return bGot;
}

FVector2D ARDDungeonGenerator::WildRuinCentre(const FRDWildPlace& P, FVector2D* Shore) const
{
	const FRuinPick& Pk = WildRuinPickOf(P);
	if (Shore) *Shore = Pk.Shore;
	return Pk.Centre;
}

UStaticMeshComponent* ARDDungeonGenerator::LayRuinPiece(ARDWildChunk* C, UStaticMesh* M, const FVector& At, const FRotator& Rot, const FVector& Scale, float Sink, bool bCollide)
{
	if (!C || !M) return nullptr;
	// (by its box, not its origin: the packs' origins are anywhere (a pillar's 1.4 m under it, a dome's 15 m); its box's middle at
	// the point, its lowest corner as turned on the lowest ground under its four corners)
	const FBox B = M->GetBoundingBox();
	const FTransform T(Rot, FVector::ZeroVector, Scale);
	FVector Lo(1e9), Hi(-1e9);
	for (int32 I = 0; I < 8; ++I)
	{
		const FVector Pc((I & 1) ? B.Max.X : B.Min.X, (I & 2) ? B.Max.Y : B.Min.Y, (I & 4) ? B.Max.Z : B.Min.Z);
		const FVector Q = T.TransformPosition(Pc);
		Lo = Lo.ComponentMin(Q); Hi = Hi.ComponentMax(Q);
	}
	const FVector Mid = (Lo + Hi) * 0.5f;
	float G = 1e9f;
	for (int32 I = 0; I < 5; ++I)
	{
		const FVector2D Off = I == 4 ? FVector2D(0, 0) : FVector2D((I & 1) ? Hi.X - Mid.X : Lo.X - Mid.X, (I & 2) ? Hi.Y - Mid.Y : Lo.Y - Mid.Y) * 0.8f;
		G = FMath::Min(G, WildPartsGroundZ(FVector(At.X + Off.X, At.Y + Off.Y, 0.0)));
	}
	const FVector W(At.X - Mid.X, At.Y - Mid.Y, G + At.Z - Lo.Z - Sink);
	// (the list of 2026-12-03 (the second), PR 1: never a piece with a zero or NaN scale or place (the renderer's matrices, Lumen's cards))
	if (!RDLaySane23(W, Scale)) { UE_LOG(LogRDRuin12, Warning, TEXT("RDRUIN12 %s not laid: place (%.0f, %.0f, %.0f) scale (%.3f, %.3f, %.3f)"), *M->GetName(), W.X, W.Y, W.Z, Scale.X, Scale.Y, Scale.Z); return nullptr; }
	UStaticMeshComponent* Sm = NewObject<UStaticMeshComponent>(C);
	Sm->SetStaticMesh(M);
	Sm->SetupAttachment(C->Ground);
	Sm->SetRelativeLocation(W - C->GetActorLocation());
	Sm->SetRelativeRotation(Rot);
	Sm->SetRelativeScale3D(Scale);
	if (!bCollide) Sm->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Sm->RegisterComponent();
	C->PlaceProps.Add(Sm);
	// (the list of 2026-12-17's PR 3: the parts' logs and big branches laid without collision solid as LayWildPiece's (d29c: an abandoned
	// camp's tent design laid its firewood branches here, and she walked through them))
	if (!bCollide) { extern void RDLogs29Piece(UStaticMeshComponent*, const FString&, bool); RDLogs29Piece(Sm, FString(), false); }
	return Sm;
}

void ARDDungeonGenerator::LayWildRuin(ARDWildChunk* C, const FRDWildPlace& P, const FRDWildRuinKind& K)
{
	if (!C || !Wild) return;
	FRandomStream R((int32)FRDWildWorld::Hash(P.Id, 0x1213, Wild->Seed));
	FVector2D Shore;
	const FVector2D O = WildRuinCentre(P, &Shore);
	FRuinLaid Rec; Rec.Id = P.Id; Rec.Yaw = P.Yaw; Rec.Kind = WildRuinKinds.IndexOfByPredicate([&](const FRDWildRuinKind& X) { return X.Name == K.Name; }); Rec.At = O; Rec.Name = P.Name;
	LayWildParts(C, P, K, O, Shore, P.Yaw, R, (3LL << 40), Rec);
	Rec.Guards = K.Guards;
	WildRuinsLaid.RemoveAll([&](const FRuinLaid& X) { return X.Id == P.Id; });
	WildRuinsLaid.Add(Rec);
	UE_LOG(LogRDRuin12, Log, TEXT("RDRUIN %s (%s): %d pieces, %d containers at (%.0f, %.0f)"), *P.Name, *K.Name.ToString(), Rec.Pieces, Rec.Boxes, O.X, O.Y);
}

UProceduralMeshComponent* ARDDungeonGenerator::LayWildBerm(ARDWildChunk* C, const FVector2D& O, float Rm, float Wm, float Hm, float GapYaw, float GapDeg)
{
	if (!C || !Wild || Wm <= 0.f || Hm <= 0.f) return nullptr;
	// (a grid across the bank (Nw samples) and along it (a sample every ~1.2 m of its middle line, the opening left out), each point
	// on the ground there lifted by a smooth bump across the bank, sloping to nothing over the last 18 degrees at each end)
	const int32 Nw = 9;
	const float Open = FMath::Clamp(GapDeg, 0.f, 300.f);
	const float Arc = 360.f - Open;
	const int32 Na = FMath::Max(8, FMath::CeilToInt(FMath::DegreesToRadians(Arc) * Rm / 1.2f));
	const float A0 = GapYaw + Open * 0.5f;
	const FVector Base = C->GetActorLocation();
	TArray<FVector> V; TArray<FVector2D> Xy; TArray<float> Lift;
	V.Reserve((Na + 1) * Nw); Xy.Reserve((Na + 1) * Nw);
	for (int32 I = 0; I <= Na; ++I)
	{
		const float Ad = A0 + Arc * I / Na;
		const float A = FMath::DegreesToRadians(Ad);
		const float FromEnd = Open > 0.f ? FMath::Min(Arc * I / Na, Arc * (Na - I) / Na) : 999.f;
		const float Taper = FMath::SmoothStep(0.f, 18.f, FromEnd);
		for (int32 J = 0; J < Nw; ++J)
		{
			const float T = J / float(Nw - 1);                    // (0 inner foot, 1 outer)
			const float Rr = Rm - Wm * 0.5f + Wm * T;
			const FVector2D P2 = O + FVector2D(FMath::Cos(A), FMath::Sin(A)) * Rr;
			// (the sine is clamped: at the outer foot sin(pi) is a hair under 0 in floats, and its power NaN: the whole bank's bounds
			// were NaN and it was never drawn, while its collision stood)
			const float Bump = FMath::Pow(FMath::Clamp(FMath::Sin(PI * T), 0.f, 1.f), 1.4f) * Hm * Taper;
			const float G = WildGroundZ(FVector(P2.X * 100.0, P2.Y * 100.0, 0.0));
			// (its feet a little under the ground, so no seam shows at the foot on a slope)
			V.Add(FVector(P2.X * 100.0, P2.Y * 100.0, G + Bump * 100.f - (T == 0.f || T == 1.f ? 15.f : 0.f)) - Base);
			Xy.Add(P2);
		}
	}
	TArray<int32> Tr;
	for (int32 I = 0; I < Na; ++I)
		for (int32 J = 0; J + 1 < Nw; ++J)
		{
			const int32 A = I * Nw + J, B = (I + 1) * Nw + J, Cc = I * Nw + J + 1, E = (I + 1) * Nw + J + 1;
			// (facing up: as the chunks' ground is wound, along +angle and +radius)
			Tr.Add(A); Tr.Add(B); Tr.Add(Cc);
			Tr.Add(B); Tr.Add(E); Tr.Add(Cc);
		}
	// (normals from the grid's neighbours; the vertex data the ground material reads, from the world's sample under each point)
	TArray<FVector> N; N.SetNum(V.Num());
	TArray<FLinearColor> Col; Col.SetNum(V.Num());
	TArray<FVector2D> U0, U1, U2, U3; U0.SetNum(V.Num()); U1.SetNum(V.Num()); U2.SetNum(V.Num()); U3.SetNum(V.Num());
	TArray<FProcMeshTangent> Tg; Tg.SetNum(V.Num());
	for (int32 I = 0; I <= Na; ++I)
		for (int32 J = 0; J < Nw; ++J)
		{
			const int32 K = I * Nw + J;
			const FVector Da = V[FMath::Min(I + 1, Na) * Nw + J] - V[FMath::Max(I - 1, 0) * Nw + J];
			const FVector Dr = V[I * Nw + FMath::Min(J + 1, Nw - 1)] - V[I * Nw + FMath::Max(J - 1, 0)];
			FVector Nr = FVector::CrossProduct(Dr, Da).GetSafeNormal();
			if (Nr.Z < 0.f) Nr = -Nr;
			N[K] = Nr;
			Tg[K] = FProcMeshTangent((FVector(1, 0, 0) - Nr * Nr.X).GetSafeNormal(), false);
			FRDWSample Q; Wild->Sample(Xy[K].X, Xy[K].Y, Q, false);
			Q.Road = 0.f; Q.FieldCrop = -1; Q.Field = 0.f; Q.WaterKind = 0;
			const FRDWGroundVertex Gv = RDWildGroundVertex(Q, Nr);
			Col[K] = Gv.C; U0[K] = Gv.UV0; U1[K] = Gv.UV1; U2[K] = Gv.UV2; U3[K] = Gv.UV3;
		}
	if (V.ContainsByPredicate([](const FVector& X) { return X.ContainsNaN(); })) { UE_LOG(LogRDRuin12, Warning, TEXT("RDBERM: a vertex is not a number: not laid")); return nullptr; }
	UProceduralMeshComponent* Pm = RDNewProcMesh21(C);
	Pm->bUseAsyncCooking = false;
	Pm->SetupAttachment(C->Ground);
	Pm->SetRelativeLocation(FVector::ZeroVector);
	Pm->RegisterComponent();
	Pm->CreateMeshSection_LinearColor(0, V, Tr, N, U0, U1, U2, U3, Col, Tg, true);
	if (WildGroundMaterial) Pm->SetMaterial(0, WildGroundMaterial);
	Pm->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Pm->SetCollisionResponseToAllChannels(ECR_Block);
	UE_LOG(LogRDRuin12, Verbose, TEXT("RDBERM %d vertices, %d triangles, bounds %s"), V.Num(), Tr.Num() / 3, *Pm->Bounds.GetBox().ToString());
	return Pm;
}

float ARDDungeonGenerator::WildPartsGroundZ(const FVector& L) const
{
	// (the land's ground, raised by the rises this kind's parts have laid so far (PR #65's review: a standing stone set on a cairn's
	// middle stood 1.1 m inside it, the burrows' mouths in their spoil mounds))
	float Lift = 0.f;
	const FVector2D P(L.X / 100.0, L.Y / 100.0);
	for (const FWildLand& W : WildPartsLand)
	{
		const FVector2D D = P - W.At;
		float T;
		if (W.Type == TEXT("plane"))
		{
			// (the list of 2026-12-25: a road or a pool laid along the slope (RDLaySlope32): what is laid on it stands on its own plane)
			const FVector2D Q = D.GetRotated(-W.Yaw);
			if (FMath::Abs(Q.X) < W.R && FMath::Abs(Q.Y) < W.R2) Lift = FMath::Max(Lift, (W.H + W.Crater * (float)D.X + W.By * (float)D.Y) * 100.f - (float)WildGroundZ(L));
			continue;
		}
		if (W.Type == TEXT("ridge"))
		{
			const FVector2D Ax(FMath::Cos(FMath::DegreesToRadians(W.Yaw)), FMath::Sin(FMath::DegreesToRadians(W.Yaw)));
			const float U = (float)FVector2D::DotProduct(D, Ax), V = (float)FVector2D::DotProduct(D, FVector2D(-Ax.Y, Ax.X));
			if (FMath::Abs(U) > W.R2) continue;
			T = FMath::Abs(V) / FMath::Max(W.R, 0.1f);
			Lift = FMath::Max(Lift, W.H * RDR12LandProfile(W.Type, T, W.Crater) * FMath::SmoothStep(0.f, W.R * 1.5f, W.R2 - FMath::Abs(U)) * 100.f);
			continue;
		}
		T = (float)D.Size() / FMath::Max(W.R, 0.1f);
		if (T < 1.f) Lift = FMath::Max(Lift, W.H * RDR12LandProfile(W.Type, T, W.Crater) * 100.f);
	}
	return WildGroundZ(L) + Lift;
}

UProceduralMeshComponent* ARDDungeonGenerator::LayWildLandform(ARDWildChunk* C, const FVector2D& O, const FString& Type, float Rm, float R2m, float Hm, float Yaw, float Crater, FLinearColor Tint, const TArray<FVector2D>* Poly, const TArray<FLinearColor>* Bands, float Lava)
{
	if (!C || !Wild || Rm <= 0.f || Hm == 0.f) return nullptr;
	// (a grid over the rise: rings round its middle (a mound, a cone) or rows across a ridge, each point on the ground there lifted by
	// the shape's height; its foot 15 cm under the ground, as the berm's, so no seam shows on a slope)
	const bool bRidge = Type == TEXT("ridge");
	const int32 Nu = bRidge ? FMath::Clamp(FMath::CeilToInt(2.f * R2m / 2.f), 8, 160) : FMath::Clamp(FMath::CeilToInt(2.f * PI * Rm / 1.5f), 16, 128);
	const int32 Nv = bRidge ? 11 : FMath::Clamp(FMath::CeilToInt(Rm / 1.2f), 6, 40);
	const FVector2D Ax(FMath::Cos(FMath::DegreesToRadians(Yaw)), FMath::Sin(FMath::DegreesToRadians(Yaw))), Ay(-Ax.Y, Ax.X);
	const float Cr = FMath::Clamp(Crater, 0.f, 0.8f);
	// (T 0 the middle, 1 the foot; a cone's crater inside its rim at Cr of the radius, its floor at half the height)
	auto Profile = [&](float T) -> float { return RDR12LandProfile(Type, T, Cr); };
	const FVector Base = C->GetActorLocation();
	// (the grid's points and their lift first; the ground is read only under the points a laid quad uses (PR #68's review: an outline
	// that keeps a share of its disc sampled the world under all of it))
	TArray<FVector2D> Xy; TArray<float> Bumps; TArray<uint8> EdgeV;
	Xy.Reserve((Nu + 1) * (Nv + 1)); Bumps.Reserve((Nu + 1) * (Nv + 1)); EdgeV.Reserve((Nu + 1) * (Nv + 1));
	for (int32 I = 0; I <= Nu; ++I)
		for (int32 J = 0; J <= Nv; ++J)
		{
			FVector2D P2; float Bump;
			if (bRidge)
			{
				// (along: -R2 to +R2, its ends sloping to nothing over a radius; across: -R to +R)
				const float U = -R2m + 2.f * R2m * I / Nu, W = -Rm + 2.f * Rm * J / Nv;
				P2 = O + Ax * U + Ay * W;
				const float End = FMath::SmoothStep(0.f, Rm * 1.5f, R2m - FMath::Abs(U));
				Bump = Hm * Profile(FMath::Abs(W) / Rm) * End;
			}
			else
			{
				const float A = 2.f * PI * I / Nu, T = J / float(Nv);
				P2 = O + FVector2D(FMath::Cos(A), FMath::Sin(A)) * (Rm * T);
				Bump = Hm * Profile(T);
			}
			Xy.Add(P2); Bumps.Add(Bump);
			EdgeV.Add(bRidge ? (J == 0 || J == Nv || I == 0 || I == Nu) : J == Nv);
		}
	const bool bPoly = Poly && Poly->Num() >= 3;
	TArray<int32> Tr;
	TArray<uint8> Used, Cut; Used.SetNumZeroed(Xy.Num()); Cut.SetNumZeroed(Xy.Num());
	for (int32 I = 0; I < Nu; ++I)
		for (int32 J = 0; J < Nv; ++J)
		{
			const int32 A = I * (Nv + 1) + J, B = (I + 1) * (Nv + 1) + J, Cc = I * (Nv + 1) + J + 1, E = (I + 1) * (Nv + 1) + J + 1;
			// (an outline's figure: only the quads whose middle lies inside it, in the landform's own frame, -1 to 1 of its reach: a
			// ridge's along its length R2, across it R (PR #68's review: both by R squeezed a ridge's outline to a sliver))
			if (bPoly)
			{
				const FVector2D Mq = (Xy[A] + Xy[B] + Xy[Cc] + Xy[E]) * 0.25 - O;
				const FVector2D Lq(FVector2D::DotProduct(Mq, Ax) / (bRidge ? FMath::Max(R2m, 0.1f) : Rm), FVector2D::DotProduct(Mq, Ay) / Rm);
				bool bInside = false;
				for (int32 Pi = 0, Pj = Poly->Num() - 1; Pi < Poly->Num(); Pj = Pi++)
				{
					const FVector2D& Pa = (*Poly)[Pi]; const FVector2D& Pb = (*Poly)[Pj];
					if ((Pa.Y > Lq.Y) != (Pb.Y > Lq.Y) && Lq.X < (Pb.X - Pa.X) * (Lq.Y - Pa.Y) / (Pb.Y - Pa.Y) + Pa.X) bInside = !bInside;
				}
				if (!bInside) { Cut[A] = Cut[B] = Cut[Cc] = Cut[E] = 1; continue; }
			}
			Used[A] = Used[B] = Used[Cc] = Used[E] = 1;
			Tr.Add(A); Tr.Add(B); Tr.Add(Cc);
			Tr.Add(B); Tr.Add(E); Tr.Add(Cc);
		}
	if (Tr.Num() == 0) return nullptr;
	// (each used point on the ground there, lifted; its foot 15 cm under the ground at the rim, and along an outline's cut too (PR #68's
	// review: the chalk horse's edges stood as a 25 cm lip over the turf, as the disc's rim had before PR #66's review))
	TArray<FVector> V; V.SetNum(Xy.Num());
	const float Gmid = WildGroundZ(FVector(O.X * 100.0, O.Y * 100.0, 0.0));
	for (int32 K = 0; K < Xy.Num(); ++K)
	{
		if (!Used[K]) { V[K] = FVector(Xy[K].X * 100.0, Xy[K].Y * 100.0, Gmid) - Base; continue; }
		const float G = WildGroundZ(FVector(Xy[K].X * 100.0, Xy[K].Y * 100.0, 0.0));
		const bool bFoot = EdgeV[K] || Cut[K];
		V[K] = FVector(Xy[K].X * 100.0, Xy[K].Y * 100.0, G + (bFoot ? -15.f : Bumps[K] * 100.f)) - Base;
	}
	// (wound to face up whichever way the grid runs, the triangles' sum deciding: UE's procedural mesh faces up when
	// cross(V1 - V0, V2 - V0) points down, as the chunks' ground and the berm are wound. Until the fifth phase this made the cross
	// point up: every landform was drawn inside out, a mound seen from outside by its far side's inner face (it passed for a mound)
	// and a skin's middle culled from above (the meltwater lake and the dew pond showed only their far rims round the ground))
	if (Tr.Num() >= 3)
	{
		auto Up = [&](int32 K) { return FVector::CrossProduct(V[Tr[K + 1]] - V[Tr[K]], V[Tr[K + 2]] - V[Tr[K]]).Z; };
		float Sum = 0.f; for (int32 K = 0; K + 2 < Tr.Num(); K += 3) Sum += Up(K);
		if (Sum > 0.f) for (int32 K = 0; K + 2 < Tr.Num(); K += 3) Swap(Tr[K + 1], Tr[K + 2]);
	}
	TArray<FVector> N; N.Init(FVector::ZeroVector, V.Num());
	for (int32 K = 0; K + 2 < Tr.Num(); K += 3)
	{
		const FVector Fn = FVector::CrossProduct(V[Tr[K + 1]] - V[Tr[K]], V[Tr[K + 2]] - V[Tr[K]]);
		N[Tr[K]] += Fn; N[Tr[K + 1]] += Fn; N[Tr[K + 2]] += Fn;
	}
	TArray<FLinearColor> Col; Col.SetNum(V.Num());
	TArray<FVector2D> U0, U1, U2, U3; U0.SetNum(V.Num()); U1.SetNum(V.Num()); U2.SetNum(V.Num()); U3.SetNum(V.Num());
	TArray<FProcMeshTangent> Tg; Tg.SetNum(V.Num());
	for (int32 K = 0; K < V.Num(); ++K)
	{
		FVector Nr = N[K].GetSafeNormal(); if (Nr.IsNearlyZero()) Nr = FVector::UpVector; if (Nr.Z < 0.f) Nr = -Nr;
		N[K] = Nr;
		Tg[K] = FProcMeshTangent((FVector(1, 0, 0) - Nr * Nr.X).GetSafeNormal(), false);
		if (!Used[K]) { Col[K] = FLinearColor::Black; continue; }
		FRDWSample Q; Wild->Sample(Xy[K].X, Xy[K].Y, Q, false);
		Q.Road = 0.f; Q.FieldCrop = -1; Q.Field = 0.f; Q.WaterKind = 0;
		// (a tinted landform: the ground's own material in the tint's colour, bare (the salt pan's crust: the kit's masked crust on this
		// mesh drew black))
		if (Tint.A > 0.f) { Q.Color = FLinearColor(Tint.R, Tint.G, Tint.B, 1.f); Q.Sand = Q.Mud = Q.Rock = Q.Snow = Q.Lava = 0.f; }
		// (the sixth phase: "bands=r,g,b r,g,b ...": its colour in layers by its height's share, the first at the foot (a butte's strata);
		// the steep sides keep it (the slope's rock is the band's colour))
		if (Bands && Bands->Num() > 0 && Hm != 0.f)
		{
			const float Sh = FMath::Clamp(Bumps[K] / Hm, 0.f, 0.999f);
			const FLinearColor Bc = (*Bands)[FMath::Min(Bands->Num() - 1, FMath::FloorToInt(Sh * Bands->Num()))];
			Q.Color = Q.RockColor = FLinearColor(Bc.R, Bc.G, Bc.B, 1.f); Q.Sand = Q.Mud = Q.Snow = Q.Lava = 0.f; Q.Rock = 0.f;
		}
		// (the seventh phase: "lava=<0-1>": the ground material's own glow (its colour's alpha), a lava lake's or a flow's; to its rim)
		if (Lava > 0.f) Q.Lava = FMath::Clamp(Lava, 0.f, 1.f) * (EdgeV[K] ? 0.f : 1.f);
		const FRDWGroundVertex Gv = RDWildGroundVertex(Q, Nr);
		Col[K] = Gv.C; U0[K] = Gv.UV0; U1[K] = Gv.UV1; U2[K] = Gv.UV2; U3[K] = Gv.UV3;
	}
	if (V.ContainsByPredicate([](const FVector& X) { return X.ContainsNaN(); })) { UE_LOG(LogRDRuin12, Warning, TEXT("RDLANDFORM: a vertex is not a number: not laid")); return nullptr; }
	UProceduralMeshComponent* Pm = RDNewProcMesh21(C);
	Pm->bUseAsyncCooking = false;
	Pm->SetupAttachment(C->Ground);
	Pm->SetRelativeLocation(FVector::ZeroVector);
	Pm->RegisterComponent();
	Pm->CreateMeshSection_LinearColor(0, V, Tr, N, U0, U1, U2, U3, Col, Tg, true);
	if (WildGroundMaterial) Pm->SetMaterial(0, WildGroundMaterial);
	Pm->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Pm->SetCollisionResponseToAllChannels(ECR_Block);
	Pm->ComponentTags.Add(TEXT("RDLand"));            // (a landform, not a berm, for the tests' lines)
	return Pm;
}

namespace
{
	/** the list of 2026-12-19, PR 5: a scenery's house laid at its table's scale, laid once every other part stands (its slot in the record
	 *  kept), and as it was laid before (by height) when no spot is clear */
	struct FRDH30Defer
	{
		UStaticMesh* Mesh = nullptr; FVector2D Want; float Yaw = 0.f, Sink = 0.f, ColV = 1.f; bool bCol = true;
		UMaterialInterface* Mat = nullptr; int32 Slot = -1; int32 Index = 0;
		FVector OldAt; FRotator OldRot; FVector OldScale; float OldSink = 0.f;
	};
}

void ARDDungeonGenerator::LayWildParts(ARDWildChunk* C, const FRDWildPlace& P, const FRDWildRuinKind& K, const FVector2D& O, const FVector2D& Shore, float Yaw0, FRandomStream& R, int64 KeyBase, FRuinLaid& Rec)
{
	const FRotator Frame(0.f, Yaw0, 0.f);
	int32 BoxN = 0;
	TArray<FRDH30Defer> Defer30;
	// (the list of 2026-11-14: rises of the land laid by this kind's parts so far: what is laid after stands on them)
	WildPartsLand.Reset();
	for (const FString& Line : K.Parts)
	{
		const TMap<FString, FString> M = RDR12Parse(Line);
		const FString L = M.FindRef(TEXT("L"));
		const FString Pre = M.FindRef(TEXT("p"));
		const FString BoxPiece = M.FindRef(TEXT("box"));
		// (the fourth phase: a mist's reach, read by the scenery's tick (WildSceneryMistR); nothing is laid)
		if (L == TEXT("mist")) continue;
		if (L == TEXT("clear"))
		{
			// (the list of 2026-11-14's third phase: "sunlit clearings where the canopy breaks": the chunk's plants taken out of a square r
			// metres round its point (the trees, the grass to come), as a house's floor is kept clear (RDWild10.cpp))
			const float Rr = RDR12Num(M, TEXT("r"), 15.f, R), Ox = RDR12Num(M, TEXT("x"), 0.f, R), Oy = RDR12Num(M, TEXT("y"), 0.f, R);
			const FVector2D At = O + FVector2D(Frame.RotateVector(FVector(Ox, Oy, 0.0)));
			const FTransform Gt = C->Ground->GetComponentTransform();
			const FVector Lc = Gt.InverseTransformPosition(FVector(At.X * 100.0, At.Y * 100.0, 0.0));
			ARDWildChunk::FClear Cl; Cl.C = FVector2D(Lc.X, Lc.Y); Cl.H = FVector2D(Rr * 100.f, Rr * 100.f); Cl.Yaw = Yaw0 - Gt.Rotator().Yaw;
			C->Clears.Add(Cl);
			const FVector Wc(At.X * 100.0, At.Y * 100.0, 0.0);
			const FBox Wb(Wc - FVector(Rr * 150.f, Rr * 150.f, 1e6f), Wc + FVector(Rr * 150.f, Rr * 150.f, 1e6f));
			int32 Cut29 = 0;
			auto Clean = [&](UHierarchicalInstancedStaticMeshComponent* Hm)
			{
				if (!Hm) return;
				TArray<int32> Out;
				for (const int32 I : Hm->GetInstancesOverlappingBox(Wb, true)) { FTransform It; if (Hm->GetInstanceTransform(I, It, true) && C->IsClear(Gt.InverseTransformPosition(It.GetLocation()))) Out.Add(I); }
				if (Out.Num() > 0) { Hm->RemoveInstances(Out); Cut29 += Out.Num(); }
			};
			for (UHierarchicalInstancedStaticMeshComponent* Hm : C->Foliage) Clean(Hm);
			for (UHierarchicalInstancedStaticMeshComponent* Hm : C->NearFoliage) Clean(Hm);
			if (Cut29 > 0) WildLogsRefresh29(C);          // (the list of 2026-12-17, PR 3's review: a near chunk's log boxes where its plants are now)
			continue;
		}
		if (L == TEXT("mound") || L == TEXT("cone") || L == TEXT("ridge") || L == TEXT("patch") || L == TEXT("mesa"))
		{
			// (phase 2: L=patch, a skin over the ground in a colour of its own (tint=r,g,b, linear) or a material of the table's (mat=):
			// a flat 30 m salt pan laid as a piece lay under the land wherever the ground rose over its lowest corner, unseen from 15
			// and 40 m)
			// (the list of 2026-11-14: a rise of the land, laid as the ground is drawn: a burrow's mound, a pingo, a kurgan, a cinder cone,
			// an esker; its own draws, in the order written)
			const float Rr = RDR12Num(M, TEXT("r"), 6.f, R), R2 = RDR12Num(M, TEXT("r2"), Rr, R), Hh = RDR12Num(M, TEXT("hb"), 1.5f, R);
			const float Ox = RDR12Num(M, TEXT("x"), 0.f, R), Oy = RDR12Num(M, TEXT("y"), 0.f, R), Ga = RDR12Num(M, TEXT("a"), 0.f, R), Cr = RDR12Num(M, TEXT("crater"), 0.35f, R);
			const FVector2D At = O + FVector2D(Frame.RotateVector(FVector(Ox, Oy, 0.0)));
			FLinearColor Tint = FLinearColor::Transparent;
			if (const FString Ts = M.FindRef(TEXT("tint")); !Ts.IsEmpty())
			{
				TArray<FString> Tc; Ts.ParseIntoArray(Tc, TEXT(","));
				if (Tc.Num() == 3) Tint = FLinearColor(FCString::Atof(*Tc[0]), FCString::Atof(*Tc[1]), FCString::Atof(*Tc[2]), 1.f);
			}
			// (the fourth phase: "poly=x,y x,y ...", an outline in the landform's frame (-1 to 1 of r): only what lies inside it is laid)
			TArray<FVector2D> Poly;
			if (const FString Ps = M.FindRef(TEXT("poly")); !Ps.IsEmpty())
			{
				TArray<FString> Pts; Ps.ParseIntoArrayWS(Pts);
				for (const FString& Pt : Pts) { FString Px, Py; if (Pt.Split(TEXT(","), &Px, &Py)) Poly.Add(FVector2D(FCString::Atof(*Px), FCString::Atof(*Py))); }
			}
			TArray<FLinearColor> Bands;
			if (const FString Bs = M.FindRef(TEXT("bands")); !Bs.IsEmpty())
			{
				TArray<FString> Bt; Bs.ParseIntoArrayWS(Bt);
				for (const FString& B1 : Bt) { TArray<FString> Tc; B1.ParseIntoArray(Tc, TEXT(",")); if (Tc.Num() == 3) Bands.Add(FLinearColor(FCString::Atof(*Tc[0]), FCString::Atof(*Tc[1]), FCString::Atof(*Tc[2]), 1.f)); }
			}
			if (UProceduralMeshComponent* Lm = LayWildLandform(C, At, L, Rr, R2, Hh, Yaw0 + Ga, Cr, Tint, Poly.Num() >= 3 ? &Poly : nullptr, Bands.Num() > 0 ? &Bands : nullptr, RDR12Num(M, TEXT("lava"), 0.f, R)))
			{
				if (const FString Mn = M.FindRef(TEXT("mat")); !Mn.IsEmpty())
					if (const TObjectPtr<UMaterialInterface>* Mi = WildSceneryMats.Find(FName(*(TEXT("m13_") + Mn)))) Lm->SetMaterial(0, Mi->Get());
				++Rec.Pieces; Rec.Comps.Add(Lm); Rec.Lifts.Add(-1.f);
				// (the ninth phase: "tide=<m>": the skin rises and falls with the tide, m metres either way of where it is laid)
				// (water she wades in, not ground: no collision)
				if (const float Ta = RDR12Num(M, TEXT("tide"), 0.f, R); Ta > 0.f) { WildTideSkins.Add({ Lm, Ta, Lm->GetRelativeLocation() }); Lm->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
				// (a rise for what is laid after it; an outline's is not its whole disc, and is left out (PR #68's review: a part beside the
				// chalk horse stood its height over the bare turf))
				if (Poly.Num() < 3) WildPartsLand.Add({ At, L, Rr, R2, Hh, Yaw0 + Ga, Cr });
			}
			continue;
		}
		if (L == TEXT("berm"))
		{
			// (an earth bank round the middle, open about a: the lairs' cover; its own draws, in the order written)
			const float Rb = RDR12Num(M, TEXT("r"), 9.f, R), Wb = RDR12Num(M, TEXT("w"), 7.f, R), Hb = RDR12Num(M, TEXT("hb"), 2.5f, R);
			const float Gap = RDR12Num(M, TEXT("gap"), 50.f, R), Ga = RDR12Num(M, TEXT("a"), 0.f, R);
			if (UProceduralMeshComponent* Bm = LayWildBerm(C, O, Rb, Wb, Hb, Yaw0 + Ga, Gap)) { ++Rec.Pieces; Rec.Comps.Add(Bm); Rec.Lifts.Add(-1.f); }
			continue;
		}
		TArray<UStaticMesh*> Ms;
		if (!Pre.IsEmpty()) WildPiecesOf(Pre, Ms);
		// (the list of 2026-11-14: an effect laid at the layout's points instead of a piece (fx=<name>: WildSceneryFx's "f13_<name>"))
		const FString FxName = M.FindRef(TEXT("fx"));
		UNiagaraSystem* FxSys = nullptr;
		if (!FxName.IsEmpty()) { if (const TObjectPtr<UNiagaraSystem>* Fs = WildSceneryFx.Find(FName(*(TEXT("f13_") + FxName)))) FxSys = Fs->Get(); }
		// (the list of 2026-12-25, PR 8: a decal laid at the layout's points: decal=<WildSceneryMats' "m13_<name>">, len= and wide= in metres)
		UMaterialInterface* Dec32 = nullptr;
		if (const FString Dn = M.FindRef(TEXT("decal")); !Dn.IsEmpty()) if (const TObjectPtr<UMaterialInterface>* Mi = WildSceneryMats.Find(FName(*(TEXT("m13_") + Dn)))) Dec32 = Mi->Get();
		if (Ms.Num() == 0 && BoxPiece.IsEmpty() && !FxSys && !Dec32) { UE_LOG(LogRDRuin12, Verbose, TEXT("RDRUIN %s: no pieces %s"), *K.Name.ToString(), *Pre); continue; }
		const bool bInst = RDR12Num(M, TEXT("inst"), 0.f, R) > 0.5f, bFar = RDR12Num(M, TEXT("far"), 0.f, R) > 0.5f;
		// (inst=1: one component a mesh within this part, with this part's collision, culling and see-through (PR #65's review: a map
		// kept over the parts gave a later part the first one's))
		TMap<UStaticMesh*, UHierarchicalInstancedStaticMeshComponent*> InstOf;
		const FString Hours = M.FindRef(TEXT("hours"));
		// (the list of 2026-11-14's second phase: its pieces in a material of the table's ("mat=<name>": WildSceneryMats' "m13_<name>"))
		UMaterialInterface* PartMat = nullptr;
		if (const FString Mn = M.FindRef(TEXT("mat")); !Mn.IsEmpty()) if (const TObjectPtr<UMaterialInterface>* Mi = WildSceneryMats.Find(FName(*(TEXT("m13_") + Mn)))) PartMat = Mi->Get();
		// (the third phase: "slot=<n>" dresses that slot alone (a gold larch's needles, its bark kept))
		const int32 MatSlot = M.Contains(TEXT("slot")) ? FCString::Atoi(*M[TEXT("slot")]) : -1;
		auto Dress = [&](UMeshComponent* Mc) { if (Mc && PartMat) for (int32 Si = 0; Si < Mc->GetNumMaterials(); ++Si) if (MatSlot < 0 || Si == MatSlot) Mc->SetMaterial(Si, PartMat); };
		const int32 N = FMath::Max(1, FMath::RoundToInt(RDR12Num(M, TEXT("n"), 1.f, R)));
		const int32 N2 = FMath::Max(1, FMath::RoundToInt(RDR12Num(M, TEXT("n2"), 1.f, R)));
		const float Rad = RDR12Num(M, TEXT("r"), 8.f, R), Rad2 = RDR12Num(M, TEXT("r2"), Rad, R);
		const float Ox = RDR12Num(M, TEXT("x"), 0.f, R), Oy = RDR12Num(M, TEXT("y"), 0.f, R), Oz = RDR12Num(M, TEXT("z"), 0.f, R);
		const float A0 = RDR12Num(M, TEXT("a"), L == TEXT("ring") ? R.FRandRange(0.f, 360.f) : 0.f, R);
		const float Span = RDR12Num(M, TEXT("span"), 360.f, R);
		const float Keep = RDR12Num(M, TEXT("keep"), 1.f, R);
		const float Jit = RDR12Num(M, TEXT("jit"), 0.f, R);
		const FString YawMode = M.Contains(TEXT("yaw")) ? M.FindRef(TEXT("yaw")) : FString(TEXT("along"));
		// (col=0 none, 1 whole, 2 seen but walked through: a thicket's bushes block sight lines, not her)
		const float ColV = RDR12Num(M, TEXT("col"), 1.f, R);
		const bool bCol = ColV > 0.5f;
		auto SeeOnly = [&](UPrimitiveComponent* Pc)
		{
			if (!Pc || ColV < 1.5f) return;
			// (query only and every channel ignored: her bolts and spells trace the visibility channel and burst on a bush that blocked
			// it (PR #57's review); the lairs' sight test traces the piece itself (LineTraceComponent), which takes no channel)
			Pc->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
			Pc->SetCollisionResponseToAllChannels(ECR_Ignore);
		};
		// (the instances' places in the place's frame (metres) and their yaw before the frame's)
		struct FAt { FVector2D Xy; float Yaw; float Z; };
		TArray<FAt> Ats;
		auto Add = [&](float X, float Y, float Yw, float Z) { Ats.Add({ FVector2D(X + Ox, Y + Oy), Yw, Z + Oz }); };
		if (L == TEXT("at")) for (int32 I = 0; I < N; ++I) Add(0.f, 0.f, 0.f, 0.f);
		else if (L == TEXT("ring") || L == TEXT("arc"))
		{
			const bool bFull = Span >= 359.f;
			for (int32 I = 0; I < N; ++I)
			{
				const float Ad = bFull ? A0 + I * 360.f / N : A0 - Span * 0.5f + (N > 1 ? Span * I / (N - 1) : Span * 0.5f);
				const float A = FMath::DegreesToRadians(Ad);
				Add(FMath::Cos(A) * Rad, FMath::Sin(A) * Rad, Ad, 0.f);
			}
		}
		else if (L == TEXT("tiers"))
		{
			// (rows of an amphitheatre: row i an arc of radius r + i x dr, dz higher, pieces sp metres apart along it)
			const float Dr = RDR12Num(M, TEXT("dr"), 1.f, R), Dz = RDR12Num(M, TEXT("dz"), 0.5f, R), Sp = FMath::Max(RDR12Num(M, TEXT("sp"), 3.f, R), 0.5f);
			for (int32 Row = 0; Row < N2; ++Row)
			{
				const float Rr = Rad + Row * Dr;
				const int32 Nr = FMath::Max(2, FMath::CeilToInt(FMath::DegreesToRadians(Span) * Rr / Sp));
				for (int32 I = 0; I <= Nr; ++I)
				{
					const float Ad = A0 - Span * 0.5f + Span * I / Nr;
					const float A = FMath::DegreesToRadians(Ad);
					Add(FMath::Cos(A) * Rr, FMath::Sin(A) * Rr, Ad, Row * Dz);
				}
			}
		}
		else if (L == TEXT("line"))
		{
			const FVector2D D(FMath::Cos(FMath::DegreesToRadians(A0)), FMath::Sin(FMath::DegreesToRadians(A0)));
			for (int32 I = 0; I < N; ++I) { const float T = N > 1 ? -Rad * 0.5f + Rad * I / (N - 1) : 0.f; Add(D.X * T, D.Y * T, A0, 0.f); }
		}
		else if (L == TEXT("rect"))
		{
			// (a rectangle's walls, r along X and r2 along Y: n pieces on each X side, n2 on each Y side, along their side)
			for (int32 S = 0; S < 2; ++S)
				for (int32 I = 0; I < N; ++I) Add(-Rad * 0.5f + Rad * (I + 0.5f) / N, (S ? 1.f : -1.f) * Rad2 * 0.5f, S ? 0.f : 180.f, 0.f);
			for (int32 S = 0; S < 2; ++S)
				for (int32 I = 0; I < N2; ++I) Add((S ? 1.f : -1.f) * Rad * 0.5f, -Rad2 * 0.5f + Rad2 * (I + 0.5f) / N2, S ? 90.f : 270.f, 0.f);
		}
		else if (L == TEXT("grid"))
		{
			for (int32 I = 0; I < N; ++I) for (int32 J = 0; J < N2; ++J) Add((I - (N - 1) * 0.5f) * Rad, (J - (N2 - 1) * 0.5f) * Rad2, 0.f, 0.f);
		}
		else           // scatter
		{
			const float R0 = RDR12Num(M, TEXT("r0"), 0.f, R);
			for (int32 I = 0; I < N; ++I)
			{
				const float A = R.FRandRange(0.f, 2.f * PI), D = FMath::Sqrt(R.FRandRange(R0 * R0 / FMath::Max(Rad * Rad, 1.f), 1.f)) * Rad;
				Add(FMath::Cos(A) * D, FMath::Sin(A) * D, FMath::RadiansToDegrees(A), 0.f);
			}
		}
		for (const FAt& A : Ats)
		{
			// (every instance makes the same draws, kept or not, so a part's kept pieces stay where they were)
			const float Kept = R.FRand();
			const FVector2D J(R.FRandRange(-Jit, Jit), R.FRandRange(-Jit, Jit));
			float Yw = YawMode == TEXT("face") ? A.Yaw + 180.f : YawMode == TEXT("out") ? A.Yaw : YawMode == TEXT("rand") ? R.FRandRange(0.f, 360.f) : YawMode == TEXT("tangent") ? A.Yaw + 90.f : YawMode == TEXT("fixed") ? 0.f : A.Yaw;
			Yw += RDR12Num(M, TEXT("yawadd"), 0.f, R) + R.FRandRange(-1.f, 1.f) * RDR12Num(M, TEXT("yawjit"), 0.f, R);
			const float Tilt = RDR12Num(M, TEXT("tilt"), 0.f, R);
			const float Pitch = (RDR12Num(M, TEXT("lie"), 0.f, R) > 0.5f ? 90.f : 0.f) + R.FRandRange(-Tilt, Tilt);
			const float Roll = R.FRandRange(-Tilt, Tilt);
			const float Hm = RDR12Num(M, TEXT("h"), 0.f, R), Sm = RDR12Num(M, TEXT("s"), 1.f, R);
			const float Sx = RDR12Num(M, TEXT("sx"), 1.f, R), Sy = RDR12Num(M, TEXT("sy"), 1.f, R), Sz = RDR12Num(M, TEXT("sz"), 1.f, R);
			const float Sink = RDR12Num(M, TEXT("sink"), 5.f, R);
			UStaticMesh* Mesh = Ms.Num() > 0 ? Ms[R.RandRange(0, Ms.Num() - 1)] : nullptr;
			if (Kept > Keep) continue;
			const FVector2D Lxy = A.Xy + J;
			// (land=1: on the shore by the water the ruin stands in, not the ruin's middle moved into the water)
			const FVector2D Base = RDR12Num(M, TEXT("land"), 0.f, R) > 0.5f ? Shore : O;
			const FVector2D Wxy = Base + FVector2D(Frame.RotateVector(FVector(Lxy.X, Lxy.Y, 0.0)));
			const float Wyaw = Yaw0 + Yw;
			// (wild=1: a piece of the places' table laid as the villages lay theirs, by its origin at the table's scale: a house so
			// laid gets its doors, its inside and its furniture (FitWildHouse))
			// (the list of 2026-12-19, PR 5 (RDList30c.cpp): a house of the places' table laid by height is laid at the table's scale with
			// its inside too, once every other part stands, where it stands clear of them (below: Defer30); not one lifted, stretched, tilted,
			// hidden, far or on the shore (the bare ground's laying would sink it), nor instanced)
			extern bool RDHouses30Part(const FString&, float);
			const bool bWild12 = RDR12Num(M, TEXT("wild"), 0.f, R) > 0.5f;
			static const TCHAR* RDH30Keys[] = { TEXT("z"), TEXT("far"), TEXT("hide"), TEXT("tilt"), TEXT("lie"), TEXT("sx"), TEXT("sy"), TEXT("sz"), TEXT("land") };
			bool bKeyed30 = bInst;
			for (const TCHAR* Kk : RDH30Keys) bKeyed30 |= M.Contains(Kk);
			const bool bHouse30 = !bWild12 && !bKeyed30 && A.Z == 0.f && RDHouses30Part(Pre, Sink);
			if (bWild12)
			{
				if (UStaticMeshComponent* Pc = LayWildPiece(C, Pre, Wxy, Wyaw, Sm, Sink, bCol, false, R)) { ++Rec.Pieces; Rec.Comps.Add(Pc); Rec.Lifts.Add(-1.f); SeeOnly(Pc); }
				continue;
			}
			if (Dec32)
			{
				const FVector Wp(Wxy.X * 100.0, Wxy.Y * 100.0, WildPartsGroundZ(FVector(Wxy.X * 100.0, Wxy.Y * 100.0, 0.0)));
				if (UDecalComponent* Dc = MakeSceneryDecal32(C, C->Ground, Dec32, Wp, Wyaw, RDR12Num(M, TEXT("len"), 1.f, R) * 100.f * Sm, RDR12Num(M, TEXT("wide"), 1.f, R) * 100.f * Sm)) { ++Rec.Pieces; Rec.Decals32.Add(Dc); }
				continue;
			}
			if (FxSys)
			{
				// (an effect on the ground there, lifted z metres, scaled by s; shown at its hours (TickWildScenery13))
				const FVector Wp(Wxy.X * 100.0, Wxy.Y * 100.0, WildPartsGroundZ(FVector(Wxy.X * 100.0, Wxy.Y * 100.0, 0.0)) + A.Z * 100.f);
				UNiagaraComponent* Nc = NewObject<UNiagaraComponent>(C);
				Nc->SetAsset(FxSys);
				Nc->SetupAttachment(C->Ground);
				Nc->SetWorldLocationAndRotation(Wp, FRotator(0.f, Wyaw, 0.f));
				Nc->SetWorldScale3D(FVector(Sm));
				Nc->SetAutoActivate(true);
				Nc->RegisterComponent();
				Rec.Fx.Add(Nc); Rec.FxHours.Add(Hours);
				continue;
			}
			if (!BoxPiece.IsEmpty())
			{
				// (a container: the dungeon's piece by name, on the ground, kept looted under the place's key)
				const FVector Wp(Wxy.X * 100.0, Wxy.Y * 100.0, WildPartsGroundZ(FVector(Wxy.X * 100.0, Wxy.Y * 100.0, 0.0)) + A.Z * 100.f);
				const int64 BoxKey29 = KeyBase + (int64)(uint32)P.Id * 8 + FMath::Clamp(BoxN, 0, 7);
				if (AddWildBox(C, FName(*BoxPiece), FTransform(FRotator(0.f, Wyaw, 0.f), Wp), FName(TEXT("chest")), BoxKey29, K.Loot))
				{
					++BoxN; ++Rec.Boxes;
					NotePlaceBox29(KeyBase, BoxKey29, K.Name);          // (the list of 2026-12-17, PR 19: the place's own loot list by its kind)
				}
				continue;
			}
			if (!Mesh) continue;
			// (its size: h metres high (its box's height as it stands), else s times its own)
			const FBox B = Mesh->GetBoundingBox();
			const float Bh = FMath::Max((float)(Pitch > 45.f ? B.GetSize().X : B.GetSize().Z), 1.f);
			const float Sc = Hm > 0.f ? Hm * 100.f / Bh : Sm;
			const FRotator Rot(Pitch, Wyaw, Roll);
			// (its sink: with a height in metres, centimetres of the piece as laid (only stretched by sz); with a scale, centimetres
			// of the mesh scaled. Scaled by each mesh's own size, one part's pillars sank 75 to 300 cm (PR #56's review))
			const float SinkCm = (Hm > 0.f ? Sink : Sink * Sc) * Sz;
			if (bHouse30)
			{
				FRDH30Defer D; D.Mesh = Mesh; D.Want = Wxy; D.Yaw = Wyaw; D.Sink = Sink; D.ColV = ColV; D.bCol = bCol; D.Mat = PartMat; D.Slot = MatSlot;
				D.Index = Rec.Comps.Num(); D.OldAt = FVector(Wxy.X * 100.0, Wxy.Y * 100.0, A.Z * 100.f); D.OldRot = Rot; D.OldScale = FVector(Sc * Sx, Sc * Sy, Sc * Sz); D.OldSink = SinkCm;
				Defer30.Add(D); Rec.Comps.Add(nullptr); Rec.Lifts.Add(-1.f); ++Rec.Pieces;
				continue;
			}
			if (bInst)
			{
				// (the list of 2026-11-14: a patch of many (tall grass, flowers, mushrooms): instances of one component a mesh on the
				// chunk, each on the ground at its point, its bottom there less its sink)
				UHierarchicalInstancedStaticMeshComponent*& Hc = InstOf.FindOrAdd(Mesh);
				if (!Hc)
				{
					Hc = NewObject<UHierarchicalInstancedStaticMeshComponent>(C);
					Hc->SetStaticMesh(Mesh);
					Hc->SetupAttachment(C->Ground);
					Hc->SetCollisionEnabled(bCol ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
					Hc->SetCastShadow(false);
					if (bFar) { Hc->SetCachedMaxDrawDistance(0.f); Hc->bNeverDistanceCull = true; }
					else Hc->SetCullDistances(10000, 12000);          // (faded from 100 m: a start of 0 faded the whole patch away at any distance)
					Hc->RegisterComponent();
					SeeOnly(Hc); Dress(Hc);
					Rec.Comps.Add(Hc); Rec.Lifts.Add(-2.f); ++Rec.Pieces;
				}
				const FVector Gp(Wxy.X * 100.0, Wxy.Y * 100.0, WildPartsGroundZ(FVector(Wxy.X * 100.0, Wxy.Y * 100.0, 0.0)) + A.Z * 100.f);
				const FVector Lo = FTransform(Rot, FVector::ZeroVector, FVector(Sc * Sx, Sc * Sy, Sc * Sz)).TransformPosition(FVector(0, 0, B.Min.Z));
				const FVector Ip = Gp - FVector(0, 0, Lo.Z + SinkCm), Is(Sc * Sx, Sc * Sy, Sc * Sz);
				if (!RDLaySane23(Ip, Is)) { UE_LOG(LogRDRuin12, Warning, TEXT("RDRUIN12 an instance of %s not laid: scale (%.3f, %.3f, %.3f)"), *Mesh->GetName(), Is.X, Is.Y, Is.Z); continue; }
				Hc->AddInstance(FTransform(Rot, Ip, Is), true);
				continue;
			}
			if (UStaticMeshComponent* Pc = LayRuinPiece(C, Mesh, FVector(Wxy.X * 100.0, Wxy.Y * 100.0, A.Z * 100.f), Rot, FVector(Sc * Sx, Sc * Sy, Sc * Sz), SinkCm, bCol))
			{
				if (bFar) { Pc->SetCachedMaxDrawDistance(0.f); Pc->bNeverDistanceCull = true; }
				Dress(Pc);
				// (the list of 2026-12-25: lay=<radius m>: a flat piece (a road, a pool) laid along the ground's own slope)
				if (const float Lay = RDR12Num(M, TEXT("lay"), 0.f, R); Lay > 0.f)
				{
					extern FVector RDLaySlope32(ARDDungeonGenerator*, UStaticMeshComponent*, const FVector2D&, float, float, float);
					const FVector Pl = RDLaySlope32(this, Pc, Wxy * 100.0, Wyaw, Lay * 100.f, SinkCm); const FVector Hb = Mesh->GetBoundingBox().GetExtent() * Pc->GetComponentScale() * 0.01;
					if (!Pl.IsZero()) { FWildLand Ld; Ld.At = Wxy; Ld.Type = TEXT("plane"); Ld.R = Hb.X; Ld.R2 = Hb.Y; Ld.H = Pl.Z * 0.01; Ld.Yaw = Wyaw; Ld.Crater = Pl.X; Ld.By = Pl.Y; WildPartsLand.Add(Ld); }
					++Rec.Pieces; Rec.Comps.Add(Pc); Rec.Lifts.Add(-1.f); SeeOnly(Pc);
					continue;
				}
				// (its lift: its part's, and the rise it stands on (the floating test reads its bottom against the land))
				const FVector Wc(Wxy.X * 100.0, Wxy.Y * 100.0, 0.0);
				++Rec.Pieces; Rec.Comps.Add(Pc); Rec.Lifts.Add(A.Z * 100.f + (WildPartsLand.Num() > 0 ? WildPartsGroundZ(Wc) - WildGroundZ(Wc) : 0.f)); SeeOnly(Pc);
				// (hide=1: a collider only (the great tree's trunk: the tree's own mesh is millions of triangles, laid without collision))
				if (RDR12Num(M, TEXT("hide"), 0.f, R) > 0.5f) { Pc->SetVisibility(false); Pc->SetHiddenInGame(true); Pc->SetCastShadow(false); }
			}
		}
	}
	// (the list of 2026-12-19, PR 5: the scenery's houses at their table's scale, where they stand clear of the rest; laid by height as
	// before where no spot is clear or the place laid a rise. LayWildPiece takes the mesh already drawn: no draw of R)
	extern void RDHouses30Note(const UStaticMeshComponent*, float, bool);
	for (const FRDH30Defer& D : Defer30)
	{
		FVector2D At; float Moved = 0.f;
		const bool bSpot = WildPartsLand.Num() == 0 && Houses30Spot(D.Mesh, D.Want, O, Yaw0, D.Yaw, Rec.Comps, At, Moved);
		UStaticMeshComponent* Pc = bSpot ? LayWildPiece(C, TEXT("house"), At, D.Yaw, 1.f, D.Sink, D.bCol, false, R, D.Mesh) : nullptr;
		if (!Pc)
		{
			UE_LOG(LogRDRuin12, Log, TEXT("RDHOUSES30 %s at (%.0f, %.0f) m laid by height: %s"), *D.Mesh->GetName(), D.Want.X, D.Want.Y, bSpot ? TEXT("not laid") : TEXT("no spot clear"));
			Pc = LayRuinPiece(C, D.Mesh, D.OldAt, D.OldRot, D.OldScale, D.OldSink, D.bCol);
		}
		if (!Pc) { --Rec.Pieces; continue; }
		if (D.Mat) for (int32 Si = 0; Si < Pc->GetNumMaterials(); ++Si) if (D.Slot < 0 || Si == D.Slot) Pc->SetMaterial(Si, D.Mat);
		if (D.ColV >= 1.5f) { Pc->SetCollisionEnabled(ECollisionEnabled::QueryOnly); Pc->SetCollisionResponseToAllChannels(ECR_Ignore); }
		Rec.Comps[D.Index] = Pc;
		RDHouses30Note(Pc, Moved, bSpot);
	}
}

bool ARDDungeonGenerator::WildRuinInPiece(const FRuinLaid& X, const FVector& L, float Radius, float HalfHeight) const
{
	// (a capsule there against each colliding piece's own collision: a long cairn turned across the ground fills its box's
	// corners with nothing, and the box called a guard beside it inside)
	const FCollisionShape Cap = FCollisionShape::MakeCapsule(Radius, FMath::Max(HalfHeight, Radius));
	for (const TWeakObjectPtr<UPrimitiveComponent>& W : X.Comps)
	{
		UPrimitiveComponent* Sm = W.Get();
		if (!Sm || Sm->GetCollisionEnabled() == ECollisionEnabled::NoCollision) continue;
		if (!Sm->Bounds.GetBox().ExpandBy(Radius + 10.f).IsInside(L)) continue;
		if (Sm->OverlapComponent(L, FQuat::Identity, Cap)) return true;
	}
	return false;
}

void ARDDungeonGenerator::TickWildRuins12(float Dt, const FVector& Her)
{
	WildRuinLook -= Dt;
	if (WildRuinLook > 0.f || !PlayerCombat) return;
	WildRuinLook = 1.f;
	const FVector2D H(Her.X / 100.0, Her.Y / 100.0);
	// (the ones laid far from her are gone with their chunks: forgotten past 3 km)
	WildRuinsLaid.RemoveAll([&](const FRuinLaid& X) { return FVector2D::Distance(X.At, H) > 3000.f; });
	WildLairsLaid.RemoveAll([&](const FRuinLaid& X) { return FVector2D::Distance(X.At, H) > 3000.f; });
	for (const FRuinLaid& X : WildRuinsLaid)
	{
		if (!WildRuinKinds.IsValidIndex(X.Kind) || WildRuinsTold.Contains(X.Id) || FVector2D::Distance(X.At, H) > 30.f) continue;
		WildRuinsTold.Add(X.Id);
		const FRDWildRuinKind& K = WildRuinKinds[X.Kind];
		PlayerCombat->ShowMessage(FString::Printf(TEXT("%s: %s"), *K.Title, *K.Text));
	}
}

TArray<FString> ARDDungeonGenerator::GetWildRuinLines() const
{
	TArray<FString> Out;
	for (const FRuinLaid& X : WildRuinsLaid)
	{
		// (its guards as they stand: the living ones of its place (their keys its id x 16 + n), and those inside a piece's box)
		int32 Stand = 0, Inside = 0;
		if (WildSection)
			for (const TObjectPtr<ARDMonster>& Mo : WildSection->SpawnedMonsters)
			{
				if (!IsValid(Mo) || Mo->IsDead() || Mo->WildKey < 0 || Mo->WildKey / 16 != (int64)X.Id) continue;
				++Stand;
				if (WildRuinInPiece(X, Mo->GetActorLocation(), Mo->GetSimpleCollisionRadius() * 0.8f, Mo->GetSimpleCollisionHalfHeight() * 0.8f)) ++Inside;
			}
		Out.Add(FString::Printf(TEXT("ruin|%d|%s|%s|%.1f|%.1f|%d|%d|%d|%s|%.1f|%d|%d"), X.Id, WildRuinKinds.IsValidIndex(X.Kind) ? *WildRuinKinds[X.Kind].Name.ToString() : TEXT("?"),
			WildRuinKinds.IsValidIndex(X.Kind) ? *WildRuinKinds[X.Kind].Title : TEXT(""), X.At.X, X.At.Y, X.Pieces, X.Boxes, X.Guards, *X.Name, X.Yaw, Stand, Inside));
	}
	return Out;
}

TArray<FString> ARDDungeonGenerator::GetWildRuinPieceLines(int32 Id) const
{
	return PieceLinesOf(WildRuinsLaid.FindByPredicate([&](const FRuinLaid& R) { return R.Id == Id; }));
}

TArray<FString> ARDDungeonGenerator::PieceLinesOf(const FRuinLaid* X) const
{
	TArray<FString> Out;
	if (!X) return Out;
	for (int32 I = 0; I < X->Comps.Num(); ++I)
	{
		const UPrimitiveComponent* Pc = X->Comps[I].Get();
		if (!Pc) { Out.Add(TEXT("gone|0|0|0|0|0|-|-1")); continue; }
		const UStaticMeshComponent* Sm = Cast<UStaticMeshComponent>(Pc);
		if (!Sm)
		{
			// (an earth bank or a landform ("land": a rise or a skin): its own procedural mesh, collision cooked from its triangles; the
			// last field the share of its triangles whose front faces up, as the renderer draws them: UE's procedural mesh faces up
			// where cross(V1 - V0, V2 - V0) points down (PR #69's review: a trace hits either face, and the landforms drawn inside out
			// from phase 1 to 5 passed every trace))
			const FBox Bb = Pc->Bounds.GetBox();
			float UpShare = -1.f;
			if (const UProceduralMeshComponent* Pm = Cast<UProceduralMeshComponent>(Pc))
				if (const FProcMeshSection* Se = const_cast<UProceduralMeshComponent*>(Pm)->GetProcMeshSection(0))
				{
					int32 Up = 0, All = 0;
					for (int32 K = 0; K + 2 < Se->ProcIndexBuffer.Num(); K += 3)
					{
						const FVector& A = Se->ProcVertexBuffer[Se->ProcIndexBuffer[K]].Position;
						const float Z = FVector::CrossProduct(Se->ProcVertexBuffer[Se->ProcIndexBuffer[K + 1]].Position - A, Se->ProcVertexBuffer[Se->ProcIndexBuffer[K + 2]].Position - A).Z;
						if (FMath::Abs(Z) < 1.f) continue;     // (a degenerate one: a disc's middle)
						++All; if (Z < 0.f) ++Up;
					}
					if (All > 0) UpShare = Up / float(All);
				}
			Out.Add(FString::Printf(TEXT("%s|%.0f|%.0f|%.0f|%.0f|%.0f|%s|-1|%.3f"), Pc->ComponentHasTag(TEXT("RDLand")) ? TEXT("land") : TEXT("berm"), Bb.GetCenter().X, Bb.GetCenter().Y, Bb.Min.Z, Bb.Max.Z,
				WildGroundZ(FVector(Bb.GetCenter().X, Bb.GetCenter().Y, 0.0)), Pc->GetCollisionEnabled() == ECollisionEnabled::QueryAndPhysics ? TEXT("1") : TEXT("-"), UpShare));
			continue;
		}
		const FBox B = Sm->Bounds.GetBox();
		const FVector Ce = B.GetCenter();
		// (solid: 1 its collision on and something in it to stop her (simple shapes, or its mesh as its collision), 0 on with nothing
		// to stop her (walked through), - off)
		const UBodySetup* Bs = Sm->GetStaticMesh() ? Sm->GetStaticMesh()->GetBodySetup() : nullptr;
		const bool bOn = Sm->GetCollisionEnabled() == ECollisionEnabled::QueryAndPhysics || Sm->GetCollisionEnabled() == ECollisionEnabled::PhysicsOnly;
		const bool bStops = Bs && (Bs->AggGeom.GetElementCount() > 0 || Bs->CollisionTraceFlag == CTF_UseComplexAsSimple);
		Out.Add(FString::Printf(TEXT("%s|%.0f|%.0f|%.0f|%.0f|%.0f|%s|%.0f"), Sm->GetStaticMesh() ? *Sm->GetStaticMesh()->GetName() : TEXT("?"), Ce.X, Ce.Y, B.Min.Z, B.Max.Z, WildGroundZ(FVector(Ce.X, Ce.Y, 0.0)),
			!bOn ? TEXT("-") : bStops ? TEXT("1") : TEXT("0"), X->Lifts.IsValidIndex(I) ? X->Lifts[I] : -1.f));
	}
	return Out;
}

FString ARDDungeonGenerator::FindWildRuin(FName Kind, float X, float Y, float MaxKm) const
{
	if (!Wild) return FString();
	const int32 Want = WildRuinKinds.IndexOfByPredicate([&](const FRDWildRuinKind& K) { return K.Name == Kind; });
	if (Want < 0) return FString();
	FRDWildPlace Got; FVector2D Ce;
	if (!FindNearestWildPlace(X, Y, MaxKm, [&](const FRDWildPlace& P, FVector2D& A) { if (P.Kind != TEXT("ruins") || WildRuinKindOf(P) != Want) return false; A = WildRuinCentre(P); return true; }, Got, Ce)) return FString();
	return FString::Printf(TEXT("%d|%.1f|%.1f|%.1f|%s"), Got.Id, Ce.X, Ce.Y, Got.Yaw, *Got.Name);
}

TArray<FString> ARDDungeonGenerator::CountWildRuins(float X, float Y, float MaxKm) const
{
	TArray<FString> Out;
	if (!Wild) return Out;
	TArray<int32> N; N.SetNumZeroed(WildRuinKinds.Num() + 1);
	const FIntPoint C0 = Wild->PlaceCellOf(X, Y);
	const int32 Rmax = FMath::CeilToInt(MaxKm * 1000.0 / FRDWildWorld::PlaceCellM);
	for (int32 I = -Rmax; I <= Rmax; ++I)
		for (int32 J = -Rmax; J <= Rmax; ++J)
		{
			TArray<FRDWildPlace> Ps; Wild->PlacesIn(C0 + FIntPoint(I, J), Ps);
			for (const FRDWildPlace& P : Ps) if (P.Kind == TEXT("ruins") && P.Quest.IsEmpty()) { const int32 K = WildRuinKindOf(P); N[K >= 0 ? K : WildRuinKinds.Num()]++; }
		}
	for (int32 K = 0; K < WildRuinKinds.Num(); ++K) Out.Add(FString::Printf(TEXT("%s|%d"), *WildRuinKinds[K].Name.ToString(), N[K]));
	Out.Add(FString::Printf(TEXT("none|%d"), N.Last()));
	return Out;
}
