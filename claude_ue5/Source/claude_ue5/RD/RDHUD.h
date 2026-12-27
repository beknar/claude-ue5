// random_dungeon_level HUD: minimap (top right; generated rooms dim, discovered rooms lit, the player, nearby monsters,
// new sections flashing as they generate), the full map on M (everything discovered), and a prompt next to a door or
// container ("F  open door").
// random_dungeoncombat_level adds (the generator's bStylizedMap / bCombat): both maps drawn as a miniature of the dungeon
// (stone floors coloured by room, walls with a lit and a shaded edge, paving joints, doors, chests, flickering torches;
// every room named on the full map), a status panel in the bottom right corner (hit points, the three weapons with
// their damage, kills), a bar over each monster in the fight, the damage numbers, a red flash when she is hurt.
// With the generator's bTacticalMaps (every dungeon level, pipeline/unreal/821) both maps are tactical: the minimap dark
// monochrome terrain with a feathered rim under bright markers, the big map a see-through wireframe centred on her over
// the game (see DrawTacticalMinimap / DrawTacticalMap).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "RDTypes.h"
#include "RDUIArt.h"
#include "RDHUD.generated.h"

class ARDDungeonGenerator;

/** the Escape menu's pages drawn by any HUD (RDMenuDraw20.cpp: the game's and the hero screen's) */
void RDMenuDraw20(class AHUD* Hud, class UCanvas* Canvas, struct FRDUIDraw& UI, class ARDDungeonGenerator* Gen, float Sc);

UCLASS()
class CLAUDE_UE5_API ARDHUD : public AHUD
{
	GENERATED_BODY()

public:
	/** minimap: metres across */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") float MinimapMeters = 120.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") float MinimapPixels = 300.f;
	/** the stylised minimap shows less of the dungeon, larger (metres across) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") float StylizedMinimapMeters = 84.f;
	/** the generator's bTacticalMaps: the big map shows this many metres from the top of the screen to the bottom */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RandomDungeon") float TacticalMapMeters = 110.f;

	virtual void DrawHUD() override;
	/** tests: the painted pieces (the generator's UIArt) drawn in the last frame */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Interface") TArray<FName> GetArtDrawn() const { return ArtDrawn; }
	/** the list of 2026-11-20's eleventh phase: the major roads' segments the big map drew by tier in its last frame, "x m|y m|r|g|b" (tests: the map itself, PR #103's review) */
	TArray<FString> RoadsDrawn15;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Interface") TArray<FString> GetRoadsDrawn15() const { return RoadsDrawn15; }
	/** the list of 2026-12-01: the town minimap's last frame: its buildings drawn with Heaven's modern pictograms, and with the old ones (tests) */
	int32 TownMiniModern21 = 0, TownMiniOld21 = 0, TownMiniModernLast21 = 0, TownMiniOldLast21 = 0;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Interface") FString GetTownMinimapSymbols21() const { return FString::Printf(TEXT("%d|%d"), TownMiniModernLast21, TownMiniOldLast21); }
	/** the list of 2026-11-26's second phase (RDList17.cpp): the minimap drawn on whole pixels; tests: "<town|wild|tactical>|<base x>|<base y>|<snapped 0/1>|<wall
	 *  line px>|<clip y>|<centre x>|<centre y>" of the last frame's minimap (the base is where the world's origin lands on the screen: whole pixels when snapped) */
	FString MinimapState17;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Interface") FString GetMinimapState17() const { return MinimapState17; }
	/** tests: the town minimap's wall lines of the last frame, "<x0>|<y0>|<x1>|<y1>|<px>" (screen pixels; at most 600) */
	TArray<FString> MiniLines17;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Interface") TArray<FString> GetMiniLines17() const { return MiniLines17; }
	void MiniLine17(const FVector2D& A, const FVector2D& B, float Px) { if (MiniLines17.Num() < 600) MiniLines17.Add(FString::Printf(TEXT("%.3f|%.3f|%.3f|%.3f|%.2f"), A.X, A.Y, B.X, B.Y, Px)); }
	/** the screen point of the world's origin for a map centred on C at her place L (cm, or m for the wilds) with K pixels a unit, rounded to whole pixels
	 *  under rd.MinimapSnap (the default): every point of the map is then that base plus its fixed fraction, so a line's place in its pixels does not
	 *  change as she moves (the shimmer of 1.6 px lines at 1080p) */
	FVector2D MapBase17(const TCHAR* Kind, const FVector2D& C, const FVector2D& L, double K, float WallPx);
	/** a line's thickness in whole pixels (at least 1) under rd.MinimapSnap, else as given */
	static float LinePx17(float Px);
	/** the twelfth phase: a treasure map's picture drawn beside the big map in its last frame */
	bool TreasureShown15 = false;
	/** the thirteenth phase: the contracts' marks drawn on the big map in its last frame ("x|y|name", metres) */
	TArray<FString> ContractMarksDrawn15;
	/** the fourteenth phase: the regions' shares reclaimed drawn on the big map in its last frame ("x|y|text", metres) */
	TArray<FString> ReclaimSharesDrawn15;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Interface") TArray<FString> GetReclaimSharesDrawn15() const { return ReclaimSharesDrawn15; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Interface") TArray<FString> GetContractMarksDrawn15() const { return ContractMarksDrawn15; }
	/** the list of 2026-11-22's caves: the caves a painting showed her, drawn on the wilds' map when last drawn (for the tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Cave16") int32 GetKnownCavesDrawn16() const { return KnownCavesDrawn16; }
	int32 KnownCavesDrawn16 = 0;
	/** the list of 2026-12-03 (item 9): the landmark towers drawn on the wilds' big map and on its minimap last frame */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List22") int32 GetTowersDrawn22() const { return TowersDrawn22; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List22") int32 GetMiniTowersDrawn22() const { return MiniTowersDrawn22; }
	int32 TowersDrawn22 = 0, MiniTowersDrawn22 = 0;
	/** the list of 2026-12-17, PR 24: the books' and quests' places drawn on the wilds' big map last frame ("x|y|name", metres), and on its
	 *  minimap: inside the disc, and at its edge (a place beyond its reach, the way to it) */
	TArray<FString> LoreMarksDrawn29;
	int32 MiniLoreDrawn29 = 0, MiniLoreEdge29 = 0;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") TArray<FString> GetLoreMarksDrawn29() const { return LoreMarksDrawn29; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List29") FIntPoint GetMiniLoreDrawn29() const { return FIntPoint(MiniLoreDrawn29, MiniLoreEdge29); }
	/** the list of 2026-12-03 (item 4): the town map's key on the screen last drawn, "x0|y0|x1|y1" as shares of the screen */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List22") FString GetTownLegendBox22() const { return TownLegendBox22; }
	FString TownLegendBox22;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Interface") bool IsTreasureShown15() const { return TreasureShown15; }
	/** the wilderness's minimap: the region's line it drew under it (tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Interface") FString GetBiomeLabelDrawn() const { return BiomeLabelDrawn; }
	FString BiomeLabelDrawn;
	/** the list of 2026-11-08b: the crop named under the minimap (its field's), "" outside a field (tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Interface") FString GetCropLabelDrawn() const { return CropLabelDrawn; }
	FString CropLabelDrawn;
	/** mistward: where the frame rate was drawn last frame (canvas pixels, min and max; zero: not drawn) (tests) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Interface") FVector4 GetFpsBox() const { return FVector4(FpsBox.Min.X, FpsBox.Min.Y, FpsBox.Max.X, FpsBox.Max.Y); }
	FBox2D FpsBox = FBox2D(FVector2D::ZeroVector, FVector2D::ZeroVector);
	/** tests: the rooms the painted big map named the last time it was drawn (their kind's name) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Interface") TArray<FString> GetRoomLabels() const { return RoomLabels; }
	/** tests: where the stars (chests not looted yet) were drawn in the last frame, world XY, on the minimap or the big map */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Interface") TArray<FVector2D> GetStarsDrawn() const { return StarsDrawn; }
	/** tests: the world XY in the middle of the big map the last time it was drawn, and where her arrow was on the screen
	 *  (false: scrolled out of view) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Interface") FVector2D GetMapView() const { return MapView; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Interface") bool GetMapArrow(FVector2D& Screen) const { Screen = MapArrow; return bMapArrow; }
	/** tests (level 5): the anvils drawn on the minimap / the big map in the last frame (world XY), and the rooms whose tier
	 *  the minimap / the big map wrote ("<room kind>|<tier>") */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Interface") TArray<FVector2D> GetAnvilsDrawn() const { return AnvilsDrawn; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Interface") TArray<FVector> GetMarksDrawn() const { return MarksDrawn; }
	/** the list of 2026-12-03b (RDList23c.cpp): the cave's way out drawn last frame, "<mini|painted|tactical>|<kind>|<x>|<y>" (world cm), one line a drawing */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List23") TArray<FString> GetMapMarks23() const { return MapMarks23; }
	TArray<FString> MapMarks23;
	/** tests: the maps' marks of a kind gathered now where she stands, whatever is drawn ("<x>|<y>" world cm; the way out is 24) */
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|List23") TArray<FString> GetMapPois23(int32 Kind);
	/** tests: where the hunted mark was drawn last frame (x, y on the canvas; z 1 in front of her, 2 behind; z 0 none) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Interface") FVector GetHuntedMarkDrawn() const { return HuntedMarkDrawn; }
	/** the list of 2026-12-09, PR 2 (RDList26b.cpp): the tier panel's rows as drawn last frame (empty: not drawn) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List26") TArray<FString> GetTierRows26() const { return TierRows26; }
	TArray<FString> TierRows26;
	/** (list 33) the tier bar as last drawn: "share|x0|y0|x1|y1|fill's x|heading|to go", empty when there is none */
	UPROPERTY(BlueprintReadOnly, Category = "RandomDungeon|List33") FString TierBar33;
	/** the sets outlined on the maps last frame, one line a set: "<mini|painted|tactical>|<sx>|<sy>|<tier>|<number>|<hers 0/1>|<pieces of its
	 *  outline drawn>|<label drawn 0/1>|<r>|<g>|<b>|<a>" (the colour its own edges were drawn in), and "<map>|fill|<her set's fill pieces drawn>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List26") TArray<FString> GetSetBorders26() const { return SetBorders26; }
	TArray<FString> SetBorders26;
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Interface") TArray<FString> GetMiniTierLabels() const { return MiniTierLabels; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Interface") TArray<FString> GetMapTierLabels() const { return MapTierLabels; }
	/** tests (mistward4): the upper left controls panel was drawn in the last frame; the summons panel's rows
	 *  ("<kind>|<count>|<most>|<hp>/<max>,..."), empty when it was not drawn */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Interface") bool GetControlsDrawn() const { return bControlsDrawn; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Interface") TArray<FString> GetSummonRows() const { return SummonRows; }

	/** tests (Brokenspire): what the papyrus map named the last time it was drawn ("<icon>|<label>"), and the icons it drew */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Interface") TArray<FString> GetTownLabels() const { return TownLabels; }
	/** the town map as last drawn (tests): "<zoom>|<the town's span, cm>|<quest givers' seals>|<view x>|<view y>" */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Interface") FString GetTownMapState() const
	{
		return FString::Printf(TEXT("%.3f|%.0f|%d|%.0f|%.0f"), TownMapZoomDrawn, TownMapSpan, TownQuestSeals, MapView.X, MapView.Y);
	}
	/** tests (Brokenspire): the townspeople whose names were drawn over them last frame, with their quest marks ("<title>|<mark>") */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|Interface") TArray<FString> GetTownNamesDrawn() const { return TownNamesDrawn; }
	/** the list of 2026-11-20 (item 21): the town map's key as last drawn ("<symbol>|<what it means>"), and the badges drawn on the
	 *  buildings ("<symbol>|<x>|<y>", the building's middle in the world) */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") TArray<FString> GetTownLegend15() const { return TownLegend15; }
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "RandomDungeon|List15") TArray<FString> GetTownBadges15() const { return TownBadges15; }

private:
	// ---- Brokenspire (RDTownHUD.cpp): the town's minimap and its papyrus map, the town's panel, the townspeople's names,
	// her purse and quests
	void DrawTownMinimap(float Sc, const FVector& L, float Yaw);
	// the wilderness's maps (RDWildHUD.cpp)
	void DrawWildMap(float Sc, const FVector& L, float Yaw);
	void DrawWildMinimap(float Sc, const FVector& L, float Yaw);
	int32 WildMapTilesDrawn = 0, WildMapStandIns = 0;
	void DrawTownMap(float Sc, const FVector& L, float Yaw);
	/** the list of 2026-11-20 (item 21, bTownSymbols15): a functional building's badge (its trade's symbol on a disc) in place of its
	 *  words, each kind once in the key; the key's panel in the sheet's corner */
	void TownBadge15(uint8 Kind, const FVector2D& P, float Size, const FVector& World);
	void DrawTownLegend15(const FVector2D& A, const FVector2D& B, float Sc, bool bSat);
	TArray<FString> TownLegend15, TownBadges15;
	TArray<TPair<FName, FString>> Legend15;
	/** the painted map in colour (RDTownHUD.cpp: the Fairhill reference's look; "mapc_*" pictures) */
	void DrawTownMapColour(float Sc, const FVector& L, float Yaw);
	/** a label of the town's maps: its text, the point it names, the size of the picture there, its colour, type and scale */
	struct FRDTMapLabel { FString Text; FVector2D P; float Size; FLinearColor Color; ERDType Type; float K; };
	/** both maps' labels placed where they cover nothing taken before them, each on a halo */
	void PlaceTownMapLabels(const TArray<FRDTMapLabel>& Pending, TArray<FBox2D>& Taken, float Sc, const FLinearColor& Halo);
	/** a painted texture laid over a screen box, its picture anchored to the world (W0..W1 in cm, Repeat cm a picture) so
	 *  that boxes side by side join */
	bool TownTiled(FName Name, const FVector2D& A, const FVector2D& B, const FVector2D& W0, const FVector2D& W1, float Repeat, const FLinearColor& Tint);
	/** a painted texture over triangles (screen points, their world points for the picture, indices in threes) */
	void TownTris(FName Name, const TArray<FVector2D>& Screen, const TArray<FVector2D>& World, const TArray<int32>& Ix, float Repeat, const FLinearColor& Tint);
	void DrawTownPanel(float Sc);
	void DrawTownTracker(float Sc);
	void DrawTownNames(float Sc);
	/** the town's tiles by what is on them (-1 void, -2 ground, -3 road or square, a building's index), cached for its seed */
	TArray<int16> TownGrid;
	int32 TownGridN = 0, TownGridSeed = -1;
	FVector2D TownGridMin = FVector2D::ZeroVector;
	void CacheTownGrid();
	/** a word-wrapped paragraph (lines of at most W pixels) */
	TArray<FString> WrapText(const FString& S, float W, class UFont* F, float K) const;
	TArray<FString> TownLabels, TownNamesDrawn;
	float TownMapSpan = 0.f, TownMapZoomDrawn = 1.f;
	int32 TownQuestSeals = 0;
	bool bControlsDrawn = false;
	TArray<FString> SummonRows;
	/** mistward4: her summoned allies by kind, in the lower left, its foot level with the status panel's (whose board's top
	 *  left is StatusA, its width W and height StatusH) */
	void DrawSummons(float Sc, const FVector2D& StatusA, float W, float StatusH);
	// ---- random_dungeonmagic_level4's painted interface (the generator's UIArt; none on the other levels: plain boxes)
	FRDUIDraw UI;
	TArray<FName> ArtDrawn;
	TArray<FString> RoomLabels;
	TArray<FVector2D> StarsDrawn, AnvilsDrawn;
	/** mistward: the marks drawn this frame (world x, y; the kind in z: 7 boss, 8 guarded ring, 9 her things, 10 pad, 11 trap) */
	TArray<FVector> MarksDrawn;
	FVector HuntedMarkDrawn = FVector::ZeroVector;
	TArray<FString> MiniTierLabels, MapTierLabels;
	FVector2D MapView = FVector2D::ZeroVector, MapArrow = FVector2D::ZeroVector;
	bool bMapArrow = false;
	/** the lettering's fonts made in play, one per role and size (FRDUIDraw::Text) */
	UPROPERTY(Transient) TMap<int32, TObjectPtr<class UFont>> FontCache;
	/** a panel's painted board stretched round A..B (it reaches Ext beyond them: its frame sits round what is in it) */
	bool Board(FName Name, const FVector2D& A, const FVector2D& B, float Sc, float Ext);
	/** a painted piece stretched along A..B at the height of the box (its ends kept: a divider, a plaque) */
	bool Strip(FName Name, const FVector2D& A, const FVector2D& B, const FLinearColor& Tint = FLinearColor::White);
	/** the picture of her weapon I / of an item (NAME_None: none) */
	FName WeaponIcon(int32 I) const;
	FName ItemIcon(FName Item) const;
	UPROPERTY(Transient) TObjectPtr<ARDDungeonGenerator> Gen;
	// ---- the tactical maps (generator bTacticalMaps)
	/** a white disc whose alpha falls off to its rim (made in play): the minimap's feathered backdrop, the soft dots */
	UPROPERTY(Transient) TObjectPtr<class UTexture2D> SoftDisc;
	UTexture2D* GetSoftDisc();
	/** every tile of the map data: 1 generated, 2 discovered, 4 hallway; rebuilt when the map data changes */
	TMap<FIntPoint, uint8> Tiles;
	int32 TileSig = 0;
	void CacheTiles();
	void DrawTacticalMinimap(float Sc, const FVector& L, float Yaw);
	void DrawTacticalMap(float Sc, const FVector& L, float Yaw);
	/** level 4's big map in the minimap's style: the painted board, its leather darkened by a vignette, the minimap's dark
	 *  tiles and lit walls fading out toward the board, the plaque, the compass, the key (DrawTacticalMap without the art) */
	void DrawPaintedMap(float Sc, const FVector& L, float Yaw);
	void SoftDot(const FVector2D& P, float R, const FLinearColor& C);
	void Star(const FVector2D& P, float R, const FLinearColor& C);
	void Diamond(const FVector2D& P, float R, const FLinearColor& C);
	/** level 5: a hallway end sealed (a tier not open yet, or the end of the dungeon) */
	void SealMark(const FVector2D& P, float R);
	/** level 5: the tier she is in, its sets cleared, what is left to do in this set (under the minimap) */
	void DrawTiers(float Sc, const FVector2D& At);
	/** (the list of 2026-12-26, PR 2: RDList33a.cpp) the next tier's bar under the tier panel; where it ends, down the screen */
	float DrawTierBar33(float Sc, float Cx, float Y, float Wmin);
	/** where the tier panel and its bar end (px, as last drawn): her purse and quests stand under it (RDTownHUD.cpp) */
	float TierPanelY33 = 0.f;
	/** the list of 2026-12-09, PR 2 (RDList26b.cpp): the tier panel's rows (the old rows with rd.SetRows26 0) */
	void TierRows26Build(TArray<TPair<FString, FLinearColor>>& Ls, const FIntPoint& S);
	/** every set with a room she has found outlined (her tier's sets in a faint white, another tier's in its ink, hers brighter on a faint fill),
	 *  each piece of an edge faded by Fade (screen point -> 0..1; 0 outside the map); bLabels: "Set n · Tier t" at the visible top left of each
	 *  set inside Area. Map: "mini", "painted", "tactical" (SetBorders26's lines) */
	void DrawSetBorders26(const TCHAR* Map, TFunctionRef<FVector2D(const FVector2D&)> ToS, TFunctionRef<float(const FVector2D&)> Fade, const FBox2D& Area,
		bool bLabels, float Sc, const FVector& L);
	void Triangle(const FVector2D& P, float R, const FLinearColor& C);
	/** a monster much stronger than its section's average (the strongest kinds) */
	bool IsElite(const class ARDMonster* M) const;
	/** level 5: an anvil on the maps (the painted map_anvil, else a drawn anvil) */
	void AnvilMark(const FVector2D& P, float R);
	/** what the maps mark, in world XY: 0 monster, 1 elite, 2 unopened chest or trunk, 3 hallway exit to a section not yet
	 *  generated, 5 a sealed hallway end (level 5), 6 an anvil (level 5) */
	struct FRDPoi { FVector2D W; int32 Kind; };
	void GatherPois(TArray<FRDPoi>& Out, const FVector& L, float SenseDistance);
	/** the Echo's pings on the maps when last drawn (for the tests) */
	int32 EchoDrawn16 = 0;
public:
	UFUNCTION(BlueprintCallable, Category = "RandomDungeon|Cave16") int32 GetEchoDrawn16() const { return EchoDrawn16; }
private:
	/** mistward: 7 a boss, 8 a guarded ring, 9 her dropped things, 10 a teleporter pad, 11 a trap she has seen; mistward4:
	 *  12 her ally */
	void MistMark(int32 Kind, const FVector2D& S, float Size);
	static FString KindCode(ERDRoomKind Kind);
	void DrawPlayerArrow(const FVector2D& P, float Yaw, float Size);
	void Box(const FVector2D& A, const FVector2D& B, const FLinearColor& C);
	void Frame(const FVector2D& A, const FVector2D& B, const FLinearColor& C, float T);
	/** the miniature: ToS maps world XY to the screen, everything is clipped to S0..S1 */
	void DrawDungeon(const FVector2D& S0, const FVector2D& S1, TFunctionRef<FVector2D(const FVector2D&)> ToS, float PixelsPerTile, bool bOnlyDiscovered, bool bLabels, float Sc);
	void DrawCombat(float Sc);
	// ---- random_dungeonmagic_level4 (generator Heroes)
	/** "FOUND  <item>" a moment after a container gave it, and what the inventory last did */
	void DrawNotices(float Sc);
	/** the reel of 2026-11-18's caption (ARDDungeonGenerator::ReelCaptionTitle / Line): at the top, between the panels */
	void DrawReelCaption(float Sc);
	/** the list of 2026-11-16: the last 20 messages (RDList14.cpp) */
	void DrawMessageLog(float Sc);
	/** her horse on a map (RDList14b.cpp) */
	void DrawHorseMark(const FVector2D& S, float Sc);
	/** the list of 2026-11-22 (RDList16.cpp): her summons and allies on the wilds' and the towns' maps, as the dungeon maps draw them
	 *  (MistMark 12), each recorded in MarksDrawn */
	void DrawAllyMarks16(TFunctionRef<FVector2D(const FVector&)> ToScreen, TFunctionRef<bool(const FVector&, const FVector2D&)> Inside, float Size);
	/** her inventory (it pauses the game): her weapons, then her potions and food; what the one under the cursor does */
	void DrawInventory(float Sc);
	/** what an item does, for her (its share in her hit points or mana) */
	FString DescribeItem(const FRDItemDef& It) const;
	/** the crafting panel's words for the recipe chosen, wrapped for its column (item, width and scale as the key) */
	mutable FString CraftWhatKey;
	mutable TArray<FString> CraftWhatLines;
	/** the third list: how many she has of what an anvil's break-down line names ("w<weapon index>", "g<gear>", "i<item>") */
	int32 BreakdownCount(const FString& Ref) const;
	/** level 5: the anvil's crafting panel (it pauses the game): the recipes, what each takes against what she carries */
	void DrawCrafting(float Sc);
	/** level 5: her weapons and spells as a bar of slots (keys 1 to 0): the drawn one lit, a cooldown's shade, the mana each
	 *  takes (red when she has too little) */
	void DrawHotbar(float Sc);
	/** level 5: the Escape menu: the four volumes as sliders, then its buttons (the generator keeps the boxes for the mouse) */
	void DrawMenu(float Sc);
	/** the list of 2026-11-12: the Load page and the saves to save over as a screen of cards */
};
