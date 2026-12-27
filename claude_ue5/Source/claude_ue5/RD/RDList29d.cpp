// The user's list of 2026-12-17 (docs/improvements29.txt; the plan docs/improvements29_plan.md), PR 5: "player should be able to teleport
// to any map locations on the overhead map, including a Broken Tower".
//   - Before it, with rd.MapTeleport on, the wilds' map's pick (RDWildHUD.cpp) took only the places she had found: a landmark tower, a
//     lookout, a cave she was shown, a quest's place, a roamer's, a giant's or a contract's mark was drawn but never named, and a click
//     on one was a click on bare ground (RDList12.cpp's MapTeleportTo): refused until the map was revealed, then put down at the very
//     point clicked (WildPutDownNear) with nothing kept clear of the thing drawn there: on a tower's mark, at its middle, inside the
//     tower laid round her two seconds later (its foot 18.7 m out). rd.GoToPoi listed no tower, lookout or waystone, and put her 6 m
//     west of a place's middle with no ground looked at.
//   - Now (rd.MapAnyTp29, 1 by default; 0: as before): with rd.MapTeleport on, every mark the wilds' map draws is a target, revealed or
//     not; the nearest within the pick's radius is named on the key's line and ringed, and a click takes her to it. A landmark tower's
//     (or its cave's) target is its foot by its cave's mouth (the gap its mouth stands in, as the map's travel to an attuned mouth);
//     every other mark's a stand toward where she was, clear of the thing (a giant's body, a landmark's foot, a place's middle). Each is
//     put down as the map's teleport and rd.GoToBiome put her (WildStandableNear: dry ground she can stand on; WildPutDownNear: the
//     chunks made at once, a town far behind her let go), then her capsule is tested against what collides there and the next stand
//     tried while it meets something. The bare ground keeps the old rule (revealed first, then the point clicked).
//   - rd.Pois lists the landmark towers ("Broken Tower") and their caves over the whole continent, and the lookouts, waystones and
//     regions' landmarks within 30 km of her; rd.GoToPoi takes a whole name first ("Broken Tower": the nearest tower, not the first
//     name holding the words, "the cave beneath the broken tower"), its quotes taken off, and puts her down as a click on its mark does.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDWild.h"
#include "RD/RDCombat.h"
#include "RD/RDGameInstance.h"
#include "HAL/IConsoleManager.h"
#include "GameFramework/Character.h"
#include "Components/CapsuleComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"

DEFINE_LOG_CATEGORY_STATIC(LogRDList29d, Log, All);

static TAutoConsoleVariable<int32> CVarRDMapAnyTp29(TEXT("rd.MapAnyTp29"), 1,
	TEXT("The list of 2026-12-17 (PR 5): 1 = with rd.MapTeleport on, every mark the wilds' map draws (a landmark tower, a lookout, a cave, a waystone, a quest's place, a roamer, a giant...) is a target, revealed or not, and rd.Pois / rd.GoToPoi take the towers, lookouts, waystones and landmarks; 0 = as before (found places only)"));

namespace
{
	constexpr double RDL29dListM = 30000.0;          // (the lookouts, waystones and regions' landmarks rd.Pois lists: within this of her)
	constexpr int32 RDL29dTowerIdBase = -(1 << 30);  // (rd.Pois' towers and landmarks: ids of their own, below every place's)
	constexpr int32 RDL29dLmIdBase = -(1 << 29);
	constexpr int32 RDL29dMaxPuts = 8;               // (stands put down and tested against what collides there, at most)

	int32 RDL29dTowerId(int32 I, int32 J) { return RDL29dTowerIdBase - ((((I + 512) & 0x3FF) << 10) | ((J + 512) & 0x3FF)); }
	int32 RDL29dLmId(FIntPoint Cell, int32 Slot) { return RDL29dLmIdBase - (((Cell.X & 0x3FF) << 11) | ((Cell.Y & 0x3FF) << 1) | (Slot & 1)); }
	bool RDL29dIsLmId(int32 Id) { return Id <= RDL29dLmIdBase && Id > RDL29dLmIdBase - (1 << 21); }

	FString RDL29dTitle(const FString& S)
	{
		// ("great tree" -> "Great Tree")
		FString O = S; bool bUp = true;
		for (int32 I = 0; I < O.Len(); ++I)
		{
			if (bUp && FChar::IsAlpha(O[I])) O[I] = FChar::ToUpper(O[I]);
			bUp = O[I] == TEXT(' ');
		}
		return O;
	}
}

bool ARDDungeonGenerator::MapAnyTp29() { return CVarRDMapAnyTp29.GetValueOnGameThread() != 0; }

FVector2D ARDDungeonGenerator::MapWorldToScreen29(const FVector2D& Wm) const
{
	// (MapScreenToWorld's inverse: S = C + (W.Y - Vw.Y, Vw.X - W.X) x K, W in cm)
	return MapXC + FVector2D(Wm.Y * 100.0 - MapXVw.Y, MapXVw.X - Wm.X * 100.0) * MapXK;
}

// ================================================================================================ the marks
void ARDDungeonGenerator::ForEachMapMark29(const TArray<FRDWildPlace>* Known, TFunctionRef<void(const FMapMark29&, const FVector2D&)> Each) const
{
	if (MapXKind != 1 || MapXK <= 0.f || !MapXSheet.bIsValid || !bWild || !IsWildReady()) return;
	auto One = [&](const FString& Kind, const FString& Name, const FVector2D& AtM, int32 Id, int32 Town)
	{
		const FVector2D S = MapWorldToScreen29(AtM);
		if (!MapXSheet.IsInside(S)) return;
		FMapMark29 M; M.Kind = Kind; M.Name = Name; M.At = AtM; M.Id = Id; M.Town = Town;
		Each(M, S);
	};
	// (the places the HUD drew: the towns, found, marked, the attuned caves, the quests' and rd.Pois' (WildKnownPlaces))
	TArray<FRDWildPlace> Own;
	if (!Known) { WildKnownPlaces(Own); Known = &Own; }
	for (const FRDWildPlace& P : *Known) One(P.Kind, P.Name, P.At, P.Id, P.Town);
	// (and the marks drawn over them, as the HUD draws them)
	DrawTowersFound22([&](const FVector2D& AtM, const FString& Nm) { One(TEXT("tower"), Nm, AtM, 0, -1); });
	DrawKnownCaves16([&](const FVector2D& AtM) { One(TEXT("cave"), TEXT("the cave beneath the broken tower"), AtM, 0, -1); });
	DrawRoamerMarks15([&](const FVector2D& AtM, const FString& Nm) { One(TEXT("roamer"), Nm, AtM, 0, -1); });
	DrawGiantMarks18([&](const FVector2D& AtM, const FString& Nm, bool) { One(TEXT("giant"), Nm, AtM, 0, -1); });
	DrawContractMarks15([&](const FVector2D& AtM, const FString& Nm) { One(TEXT("contract"), Nm, AtM, 0, -1); });
	DrawLoreMarks29([&](const FVector2D& AtM, const FString& Nm) { One(TEXT("lore"), Nm, AtM, 0, -1); });          // (the list of 2026-12-17, PR 24: the books' and quests' places)
	{ FVector Ha; if (GetHorseMapAt(Ha)) One(TEXT("horse"), TEXT("your horse"), FVector2D(Ha.X / 100.0, Ha.Y / 100.0), 0, -1); }
}

void ARDDungeonGenerator::HoverMapMarks29(const TArray<FRDWildPlace>& Known, FVector2D PickAt, float PickPx)
{
	MapPickPx29 = PickPx; bMapHover29 = false;
	if (!bMapClickTeleport || !MapAnyTp29() || MapXKind != 1) return;
	if (bMapHoverForce29) PickAt = MapWorldToScreen29(MapHoverForceM29);          // (a test's pick, held over a world point)
	float Best = PickPx;
	ForEachMapMark29(&Known, [&](const FMapMark29& M, const FVector2D& S)
	{
		const float D = FVector2D::Distance(S, PickAt);
		if (D < Best) { Best = D; MapHover29 = M; bMapHover29 = true; }
	});
}

bool ARDDungeonGenerator::MapHoverScreen29(FVector2D& S) const
{
	if (!bMapHover29 || MapXKind != 1) return false;
	S = MapWorldToScreen29(MapHover29.At);
	return true;
}

FString ARDDungeonGenerator::GetMapTpLine29() const
{
	if (!bMapClickTeleport || !MapAnyTp29() || MapXKind != 1) return FString();
	if (bMapHover29)
	{
		const APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0);
		const double Km = Her ? FVector2D::Distance(MapHover29.At, FVector2D(Her->GetActorLocation()) / 100.0) / 1000.0 : 0.0;
		return FString::Printf(TEXT("rd.MapTeleport: click to teleport to %s (%s, %.1f km)"), *MapHover29.Name, *MapHover29.Kind, Km);
	}
	return bMapRevealAll ? FString(TEXT("rd.MapTeleport: click a mark or a point to teleport there"))
	                     : FString(TEXT("rd.MapTeleport: click a mark to teleport there (any point once the map is revealed: rd.RevealMap)"));
}

TArray<FString> ARDDungeonGenerator::GetMapMarks29() const
{
	TArray<FString> Out;
	const APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0);
	const FVector2D Hm = Her ? FVector2D(Her->GetActorLocation()) / 100.0 : FVector2D::ZeroVector;
	ForEachMapMark29(nullptr, [&](const FMapMark29& M, const FVector2D& S)
	{
		FVector2D C, Pref; double MinR = 0.0, MaxR = 0.0;
		StandFor29(M, Hm, C, Pref, MinR, MaxR);
		Out.Add(FString::Printf(TEXT("%s|%s|%.1f|%.1f|%.1f|%.1f|%.1f"), *M.Kind, *M.Name, M.At.X, M.At.Y, M.Town >= 0 ? 0.0 : MaxR + FVector2D::Distance(C, M.At), S.X, S.Y));
	});
	return Out;
}

FString ARDDungeonGenerator::GetMapHover29() const
{
	return bMapHover29 ? FString::Printf(TEXT("%s|%s|%.1f|%.1f"), *MapHover29.Kind, *MapHover29.Name, MapHover29.At.X, MapHover29.At.Y) : FString();
}

void ARDDungeonGenerator::HoverMapAtWorld29(float Xm, float Ym, bool bOn)
{
	bMapHoverForce29 = bOn; MapHoverForceM29 = FVector2D(Xm, Ym);
}

bool ARDDungeonGenerator::ClickMapAtWorld29(float Xm, float Ym)
{
	if (MapXKind == 0) return false;
	return ClickMapAt(MapWorldToScreen29(FVector2D(Xm, Ym)));
}

// ================================================================================================ a mark's stand
bool ARDDungeonGenerator::TowerOfMark29(const FMapMark29& M, FIntPoint& Cell, FVector2D& Site) const
{
	// (a cave's mouth's place: its tower's cell in its id; a tower's or a known cave's mark: the 6 km square under it, its site there)
	if (M.Id >= CaveMouthIdBase16 && M.Id < CaveMouthIdBase16 + (1 << 20))
	{
		Cell = FIntPoint((((M.Id - CaveMouthIdBase16) >> 10) & 0x3FF) - 512, ((M.Id - CaveMouthIdBase16) & 0x3FF) - 512);
		return WildTowerSite13(Cell.X, Cell.Y, Site);
	}
	// (any other mark at a tower's very site is the tower too: a contract's beast fled into its cave is marked there)
	Cell = FIntPoint(FMath::FloorToInt(M.At.X / WildLandmarkCellM), FMath::FloorToInt(M.At.Y / WildLandmarkCellM));
	if (!WildTowerSite13(Cell.X, Cell.Y, Site)) return false;
	const double D = FVector2D::Distance(Site, M.At);
	return ((M.Kind == TEXT("tower") || (M.Kind == TEXT("cave") && M.Id == 0)) && D < 50.0) || D < 1.0;
}

float ARDDungeonGenerator::LandmarkRadius29(int32 Id) const
{
	// (a region's landmark's reach from its middle: its main mesh's box as LayRegionLandmark15 scales it, its farthest corner)
	if (!RDL29dIsLmId(Id)) return 10.f;
	const int32 V = RDL29dLmIdBase - Id;
	FRegionLandmark15 Lm;
	if (!RegionLandmarkOf15(FIntPoint((V >> 11) & 0x3FF, (V >> 1) & 0x3FF), V & 1, Lm)) return 10.f;
	ParseRegionLandmarks15();
	if (!RegionLandmarkParsed15.IsValidIndex(Lm.Line)) return 10.f;
	const FRegionLandmarkKind15& K = RegionLandmarkParsed15[Lm.Line];
	const UStaticMesh* Main = RegionLandmarkMeshes15.IsValidIndex(K.Main) ? RegionLandmarkMeshes15[K.Main].Get() : nullptr;
	if (!Main) return 10.f;
	const FBox B = Main->GetBoundingBox();
	const double Sc = K.Height * 100.0 / FMath::Max(B.GetSize().Z, 1.0);
	double R = 0.0;
	for (const double X : { B.Min.X, B.Max.X }) for (const double Y : { B.Min.Y, B.Max.Y }) R = FMath::Max(R, FVector2D(X, Y).Size());
	return (float)(R * Sc / 100.0);
}

void ARDDungeonGenerator::StandFor29(const FMapMark29& M, const FVector2D& HerM, FVector2D& C, FVector2D& Pref, double& MinR, double& MaxR) const
{
	C = M.At;
	const FVector2D Dir0 = (HerM - M.At).GetSafeNormal();
	const FVector2D Dir = Dir0.IsNearlyZero() ? FVector2D(-1.0, 0.0) : Dir0;
	FIntPoint Cell; FVector2D Site;
	if (TowerOfMark29(M, Cell, Site))
	{
		// (a landmark tower, or its cave: at its foot by its cave's mouth (the gap between two buttresses the mouth stands in, 8 m out
		// before it: CaveMouthPlace16, the map's travel to an attuned mouth), never within the foot's radius (the tower is solid)
		C = Site;
		MinR = CaveFootRadius15 / 100.0 + 2.5; MaxR = MinR + 8.5;
		FRDWildPlace Mp;
		const FVector2D DirT0 = (HerM - Site).GetSafeNormal();
		Pref = CaveMouthPlace16(CaveMouthIdOf16(Cell), Mp) ? Mp.At : Site + (DirT0.IsNearlyZero() ? FVector2D(-1.0, 0.0) : DirT0) * (MinR + 4.0);
		return;
	}
	if (M.Kind == TEXT("landmark"))
	{
		const double R = LandmarkRadius29(M.Id);
		MinR = R + 3.0; MaxR = R + 15.0; Pref = C + Dir * (MinR + 3.0);
		return;
	}
	// (the list of 2026-12-26: a marked place of the two new lands: outside its ring, on its front's side (a fort's gate), RDList33b.cpp)
	if (M.Kind == TEXT("scenery"))
	{
		FRDWildPlace Sp;
		if (Wild->FindPlace(M.Id, Sp))
			if (const float R33 = PlaceReach33(Sp); R33 > 0.f)
			{
				const double A = FMath::DegreesToRadians((double)Sp.Yaw);
				MinR = R33 + 4.0; MaxR = R33 + 18.0; Pref = C + FVector2D(FMath::Cos(A), FMath::Sin(A)) * (R33 + 8.0);
				return;
			}
	}
	// (the others: clear of the thing (a giant's body, a lookout's tower, a place's middle and its props), toward where she was)
	struct FR { const TCHAR* Kind; double Min, Max, Pref; };
	static const FR Rs[] = { { TEXT("lookout"), 6.0, 22.0, 12.0 }, { TEXT("waystone"), 3.0, 14.0, 6.0 }, { TEXT("roamer"), 5.0, 20.0, 10.0 },
	                         { TEXT("giant"), 12.0, 28.0, 18.0 }, { TEXT("contract"), 6.0, 22.0, 12.0 }, { TEXT("horse"), 3.0, 12.0, 5.0 } };
	MinR = 14.0; MaxR = 28.0; double Pr = 22.0;
	for (const FR& R : Rs) if (M.Kind == R.Kind) { MinR = R.Min; MaxR = R.Max; Pr = R.Pref; break; }
	Pref = C + Dir * Pr;
}

bool ARDDungeonGenerator::TeleportToMark29(const FMapMark29& M, FVector2D& To, int32& Puts)
{
	Puts = 0; To = M.At;
	if (!bWild || !Wild || !IsWildReady()) return false;
	APawn* Her = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Her) return false;
	// (a town: by its own travel, as a click by it always went (its gate, the town built round her))
	if (M.Town >= 0 && Wild->Towns.IsValidIndex(M.Town))
	{
		bTravelForced = true;
		const bool bOk = WildTravelToTown(Wild->Towns[M.Town].Name);
		bTravelForced = false;
		To = FVector2D(Her->GetActorLocation()) / 100.0;
		LastMapTp29 = FString::Printf(TEXT("%s|%s|%.1f|%.1f|%.1f|%.1f|0|%d"), *M.Kind, *M.Name, M.At.X, M.At.Y, To.X, To.Y, bOk ? 1 : 0);
		return bOk;
	}
	FVector2D C, Pref; double MinR = 0.0, MaxR = 0.0;
	StandFor29(M, FVector2D(Her->GetActorLocation()) / 100.0, C, Pref, MinR, MaxR);
	// (the stands: the one wanted, then rings round the thing between its two radii, the nearest to the one wanted first; each must be dry
	// ground she can stand on (WildStandableNear, nowhere else looked for))
	struct FCand { FVector2D P; double D; };
	TArray<FCand> Cands;
	Cands.Add({ Pref, 0.0 });
	for (double R = MinR; R <= MaxR + 0.01; R += 2.5)
		for (int32 A = 0; A < 24; ++A)
		{
			const FVector2D Q = C + FVector2D(FMath::Cos(A * PI / 12.0), FMath::Sin(A * PI / 12.0)) * R;
			Cands.Add({ Q, FVector2D::Distance(Q, Pref) });
		}
	Cands.StableSort([](const FCand& A, const FCand& B) { return A.D < B.D; });
	TArray<FVector2D> Good;
	for (const FCand& Cd : Cands)
	{
		if (Good.Num() >= RDL29dMaxPuts) break;
		FVector2D Q = Cd.P;
		if (Q.X < Wild->Xs || Q.X > Wild->Xn || Q.Y < Wild->Yw || Q.Y > Wild->Ye || FVector2D::Distance(Q, C) < MinR - 0.01) continue;
		if (WildStandableNear(Q, 0.0)) Good.Add(Q);
	}
	// (none round it: the nearest dry ground she can stand on, searched out to 200 m, then 500 m and 1 km from the stand wanted (a lookout
	// on a peak and a landmark on a crag stand on ground steeper than 3.5 m over 3 m all round: the first run refused both); how far it
	// had to search is the record's last field, so a landing past the mark's ring is told from a wrong one)
	// (PR #280's review: the point found is the nearest standable ground to where the search starts, which can lie inside the thing (a
	// tower's foot is flatter than the crag round it); one inside MinR is refused, and the search starts again from points on rings past
	// MinR round the mark, so every stand, ring or far, is clear of the thing's own reach before anything is laid there)
	double Searched = 0.0;
	for (const double Far : { 200.0, 500.0, 1000.0 })
	{
		if (Good.Num() > 0) break;
		const FVector2D Dp = (Pref - C).GetSafeNormal();
		for (int32 A = -1; A < 8 && Good.Num() == 0; ++A)
		{
			const FVector2D Dir = A < 0 ? (Dp.IsNearlyZero() ? FVector2D(-1.0, 0.0) : Dp) : FVector2D(FMath::Cos(A * PI / 4.0), FMath::Sin(A * PI / 4.0));
			FVector2D Q = A < 0 ? Pref : C + Dir * (MinR + Far * 0.5);
			if (WildStandableNear(Q, Far) && FVector2D::Distance(Q, C) >= MinR - 0.01) { Good.Add(Q); Searched = FVector2D::Distance(Q, C); }
		}
	}
	if (Good.Num() == 0)
	{
		LastMapTp29 = FString::Printf(TEXT("%s|%s|%.1f|%.1f|0|0|0|0|0"), *M.Kind, *M.Name, M.At.X, M.At.Y);
		UE_LOG(LogRDList29d, Log, TEXT("RDMAPTP29 %s %s (%.0f, %.0f) m: no dry ground to stand on near it"), *M.Kind, *M.Name, M.At.X, M.At.Y);
		return false;
	}
	// (a stand by a town's walls goes by the town's own travel, as a click on bare ground there does (MapTeleportTo's 262 m): put down there
	// with no town built round her she would stand in its footprint with no walls (PR #280's review))
	for (int32 Ti = 0; Ti < Wild->Towns.Num(); ++Ti)
		if (FVector2D::Distance(Good[0], Wild->Towns[Ti].Site) < 262.0)
		{
			bTravelForced = true;
			const bool bOk = WildTravelToTown(Wild->Towns[Ti].Name);
			bTravelForced = false;
			To = FVector2D(Her->GetActorLocation()) / 100.0;
			LastMapTp29 = FString::Printf(TEXT("%s|%s|%.1f|%.1f|%.1f|%.1f|0|%d|%.0f"), *M.Kind, *M.Name, M.At.X, M.At.Y, To.X, To.Y, bOk ? 1 : 0, Searched);
			return bOk;
		}
	// (put down at each in turn, the chunks there made with their collision at once, her capsule tested against what collides there (a
	// house, a rock, a wall); the first clear kept, else the first put down. The mark's own piece (a landmark tower, a region's landmark,
	// a lookout) is laid round her about two seconds later and is not there to be met: it is kept clear of by the stand's own radius, MinR,
	// which every stand keeps above (its footprint measured: the tower's foot, the landmark's mesh's farthest corner))
	const ACharacter* Ch = Cast<ACharacter>(Her);
	const UCapsuleComponent* Cap = Ch ? Ch->GetCapsuleComponent() : nullptr;
	const float Half = Cap ? Cap->GetScaledCapsuleHalfHeight() : 90.f, Rad = Cap ? Cap->GetScaledCapsuleRadius() : 35.f;
	FCollisionQueryParams Qp(SCENE_QUERY_STAT(RDL29dClear), false, Her);
	auto Clear = [&]()
	{
		// (narrower and shorter than her, its foot 75 cm over the ground she was put on: the slope she may stand on is not met)
		return !GetWorld()->OverlapBlockingTestByChannel(Her->GetActorLocation() + FVector(0, 0, 20.f), FQuat::Identity, ECC_Pawn,
			FCollisionShape::MakeCapsule(Rad * 0.8f, FMath::Max(Half - 25.f, Rad)), Qp);
	};
	bool bPut = false, bClear = false;
	for (const FVector2D& Q : Good)
	{
		if (!WildPutDownNear(Q)) continue;
		++Puts; bPut = true; To = Q;
		if (Clear()) { bClear = true; break; }
	}
	if (bPut && !bClear && WildPutDownNear(Good[0])) To = Good[0];
	if (!bPut)
	{
		LastMapTp29 = FString::Printf(TEXT("%s|%s|%.1f|%.1f|0|0|%d|0|%.0f"), *M.Kind, *M.Name, M.At.X, M.At.Y, Puts, Searched);
		return false;
	}
	ShowCover16(TEXT("teleport"));
	LastMapTp29 = FString::Printf(TEXT("%s|%s|%.1f|%.1f|%.1f|%.1f|%d|%d|%.0f"), *M.Kind, *M.Name, M.At.X, M.At.Y, To.X, To.Y, Puts, bClear ? 1 : 0, Searched);
	UE_LOG(LogRDList29d, Log, TEXT("RDMAPTP29 %s %s (%.0f, %.0f) m: put at (%.0f, %.0f) m, %.1f m from its middle, %d put down%s"), *M.Kind, *M.Name, M.At.X, M.At.Y,
		To.X, To.Y, FVector2D::Distance(To, C), Puts, bClear ? TEXT("") : TEXT(", none clear of what collides there"));
	return true;
}

bool ARDDungeonGenerator::TeleportToPlace29(const FRDWildPlace& P)
{
	FMapMark29 M; M.Kind = P.Kind; M.Name = P.Name; M.At = P.At; M.Id = P.Id; M.Town = P.Town;
	FVector2D To; int32 Puts = 0;
	const bool bOk = TeleportToMark29(M, To, Puts);
	if (bOk && P.Scenery >= 0) FacePlace33(P);
	return bOk;
}

int32 ARDDungeonGenerator::ClickMapMark29(FVector2D Screen)
{
	// (the nearest mark within the pick's radius of the click, as the hover names it)
	FMapMark29 Got; bool bGot = false; float Best = MapPickPx29;
	ForEachMapMark29(nullptr, [&](const FMapMark29& M, const FVector2D& S)
	{
		const float D = FVector2D::Distance(S, Screen);
		if (D < Best) { Best = D; Got = M; bGot = true; }
	});
	if (!bGot) return -1;
	FVector2D To; int32 Puts = 0;
	const bool bOk = TeleportToMark29(Got, To, Puts);
	LastMapClick = bOk ? FString::Printf(TEXT("teleported to %s %s %.0f %.0f"), *Got.Kind, *Got.Name, To.X * 100.0, To.Y * 100.0)
	                   : FString::Printf(TEXT("refused: nothing to stand on near %s %s"), *Got.Kind, *Got.Name);
	if (bOk)
	{
		++MapTeleports;
		if (PlayerCombat) PlayerCombat->ShowMessage(FString::Printf(TEXT("Teleported to %s"), *Got.Name));
		SetMapOpen(false);
	}
	UE_LOG(LogRDList29d, Log, TEXT("RDMAPCLICK %s"), *LastMapClick);
	return bOk ? 1 : 0;
}

// ================================================================================================ rd.Pois' listing
void ARDDungeonGenerator::AddConsolePlaces29(const FVector2D& HerM, TFunctionRef<void(const FRDWildPlace&)> Add) const
{
	if (!Wild || !IsWildReady()) return;
	// (the landmark towers of the whole continent (a 6 km square's site, a pure function of the seed) and the cave at each one's foot)
	const int32 I0 = FMath::FloorToInt(Wild->Xs / WildLandmarkCellM), I1 = FMath::FloorToInt(Wild->Xn / WildLandmarkCellM);
	const int32 J0 = FMath::FloorToInt(Wild->Yw / WildLandmarkCellM), J1 = FMath::FloorToInt(Wild->Ye / WildLandmarkCellM);
	for (int32 I = I0; I <= I1; ++I)
		for (int32 J = J0; J <= J1; ++J)
		{
			FVector2D S;
			if (!WildTowerSite13(I, J, S)) continue;
			FRDWildPlace T; T.Id = RDL29dTowerId(I, J); T.Kind = TEXT("tower"); T.Name = TEXT("Broken Tower"); T.At = S;
			T.H = Wild->Height(S.X, S.Y); T.Tier = Wild->TierAt(S.X, S.Y); T.Town = -1;
			Add(T);
			FRDWildPlace Cp;
			if (!CaveLevel15.IsEmpty() && CaveMouthPlace16(CaveMouthIdOf16(FIntPoint(I, J)), Cp)) Add(Cp);
		}
	// (the lookouts, the waystones and the regions' landmarks near her: one of each a region's cell (two landmarks), each worked out once)
	// (the cells from the continent's corner: none below 0, so a landmark's cell fits its id)
	const FIntPoint C0 = Wild->LookoutCellOf(FMath::Max(HerM.X - RDL29dListM, Wild->Xs), FMath::Max(HerM.Y - RDL29dListM, Wild->Yw)), C1 = Wild->LookoutCellOf(HerM.X + RDL29dListM, HerM.Y + RDL29dListM);
	ParseRegionLandmarks15();
	for (int32 X = C0.X; X <= C1.X; ++X)
		for (int32 Y = C0.Y; Y <= C1.Y; ++Y)
		{
			const FIntPoint Cell(X, Y);
			FRDWildPlace L;
			if (Wild->LookoutOf(Cell, L) && FVector2D::Distance(L.At, HerM) <= RDL29dListM) Add(L);
			FRDWildPlace Ws;
			if (Wild->WaystoneOf(Cell, Ws) && FVector2D::Distance(Ws.At, HerM) <= RDL29dListM) Add(Ws);
			for (int32 Slot = 0; Slot < 2; ++Slot)
			{
				FRegionLandmark15 Lm;
				if (!RegionLandmarkOf15(Cell, Slot, Lm) || FVector2D::Distance(Lm.At, HerM) > RDL29dListM || !RegionLandmarkParsed15.IsValidIndex(Lm.Line)) continue;
				FRDWildPlace P; P.Id = RDL29dLmId(Cell, Slot); P.Kind = TEXT("landmark"); P.Name = RDL29dTitle(RegionLandmarkParsed15[Lm.Line].Name); P.At = Lm.At;
				P.H = Wild->Height(Lm.At.X, Lm.At.Y); P.Tier = Wild->TierAt(Lm.At.X, Lm.At.Y); P.Town = -1; P.Yaw = Lm.Yaw;
				Add(P);
			}
		}
}
