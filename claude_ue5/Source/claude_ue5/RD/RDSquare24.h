// The user's list of 2026-12-05 (docs/improvements24.txt, "2. Things happening"; the plan docs/improvements24_plan.md), PR 8: things
// happening in every city's square. ARDSquare24 is one light actor a town's section (as ARDCrowd24): its figures are components of it (a
// skinned body on a townsfolk def's or a farm animal's mesh, its clips by name, a thing in its hand, no controller, no capsule, no
// townsfolk rules), its pieces too; what it lays in the town is drawn from hashes of the town's seed (never the plan's streams) after the
// furnishing, its footprints given to the section (the crowd keeps off them). RDList24h.cpp.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RDSquare24.generated.h"

class ARDDungeonGenerator;
class ARDSection;
class ARDTownsfolk;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class UNiagaraComponent;
class UPointLightComponent;
struct FRDPiece;

/** a figure of the square's: a performer, the crier, a thief, a guard, a pig, a robed walker */
USTRUCT()
struct FRDSqFig24
{
	GENERATED_BODY()
	UPROPERTY() TObjectPtr<USkeletalMeshComponent> Body = nullptr;
	UPROPERTY() TArray<TObjectPtr<USkeletalMeshComponent>> Parts;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Prop = nullptr;
	UPROPERTY() TObjectPtr<UTextRenderComponent> Text = nullptr;
	int32 Id = 0;
	/** the townsfolk def it wears (-1: an animal, Animal its TownAnimals index) */
	int32 Def = -1, Animal = -1;
	/** what it is ("juggler", "crier", "thief", "guard", "pig", "walker"...) */
	FName Tag;
	FVector Pos = FVector::ZeroVector; float Yaw = 0.f;
	/** its walk: the points ahead (empty: it stands), its speed (cm/s), the clip it walks with */
	TArray<FVector> Line; float Speed = 120.f; FName MoveClip = TEXT("Walk");
	/** standing: the clip it plays and the way it faces (bFace) */
	FName StandClip = TEXT("Idle"); float FaceYaw = 0.f; bool bFace = false;
	/** the clip set on its body now and its rate; how it stands (its def's) */
	FName Clip; float Rate = -1.f; float MeshZ = 0.f, MeshYaw = -90.f, Scale = 1.f, ClipSpeed = 150.f;
	/** faded: 1 shown, 0 gone; +1 coming, -1 going (gone at 0: taken away) */
	float Fade = 1.f; int8 FadeDir = 0; bool bFadeMats = false; bool bDone = false;
	/** its speed over the last frames (cm/s, tests), how far it has gone */
	float SpeedNow = 0.f, Moved = 0.f;
	/** a line over its head until (game s) */
	FString Said; float SaidUntil = 0.f;
};

/** a performer at its place: its kind, its figure, its pieces and things */
USTRUCT()
struct FRDSqAct24
{
	GENERATED_BODY()
	FName Kind;
	FVector At = FVector::ZeroVector; float Yaw = 0.f;
	int32 Fig = -1, Ring = -1;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Things;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Lights;
	float NextGather = 0.f, NextBurst = -1.f, NextLine = 0.f;
	int32 Bursts = 0, BurstsNoFx = 0;
	/** the clip's time when it was set (the fire-breather's burst is timed by it) */
	float ClipStart = 0.f;
	/** tests: the things' heights over its feet (the balls in the air, the puppets bobbing), the last 2 s's lowest and highest */
	float ThingZMin = 1e9f, ThingZMax = -1e9f, LastZMin = 1e9f, LastZMax = -1e9f, SpreadReset = 0.f;
	/** the fire-breather's flash put out at (game s; -1 out) */
	float LightOff = -1.f;
	bool bOn = false;
};

/** an event of the square's director, or a scene of the square's own (the crier, the procession, the stocks' visitor) */
USTRUCT()
struct FRDSqEvent24
{
	GENERATED_BODY()
	FName Kind;
	int32 State = 0, N = 0;
	float Start = 0.f, End = -1.f, Next = 0.f, StateAt = 0.f;
	TArray<int32> Figs;
	FVector At = FVector::ZeroVector; float Yaw = 0.f;
	FString Note;
	/** tests: the closest the chaser came to what it chased, the quickest the chased went (cm, cm/s) */
	float MinGap = 1e9f, MaxSpeed = 0.f, GuardMaxSpeed = 0.f; int32 Things = 0, Picked = 0;
	/** the apples: how far they rolled from the crate (cm), the crate's and the apple picked next's index in Loose (-1 none) */
	float Spread = 0.f; int32 Crate = -1, Target = -1;
	/** where its people came from (a door) */
	FVector Door = FVector::ZeroVector;
	bool bForced = false;
};

UCLASS()
class CLAUDE_UE5_API ARDSquare24 : public AActor
{
	GENERATED_BODY()
public:
	ARDSquare24();
	virtual void Tick(float Dt) override;
	void Init(ARDDungeonGenerator* InGen, ARDSection* InSection, uint32 InSeed);
	/** everything taken away (its figures, pieces and footprints) */
	void Clear();

	TWeakObjectPtr<ARDDungeonGenerator> Gen;
	TWeakObjectPtr<ARDSection> Section;
	uint32 Seed = 0;
	/** the city's ways: 0 medieval, 1 Heaven, 2 Kethrys Spire's mages, 3 Vel Morrath, 4 Ashenreach, 5 Graymourne */
	int32 City = 0;
	FString CityName;

	UPROPERTY() TArray<FRDSqFig24> Figs;
	UPROPERTY() TArray<FRDSqAct24> Acts;
	UPROPERTY() TArray<FRDSqEvent24> Events;
	/** the stocks, pillory and gallows; the apples' crate and apples; the produce thrown */
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Spectacle;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Loose;
	UPROPERTY() TArray<TObjectPtr<UNiagaraComponent>> Bursts;
	TArray<float> BurstEnd;
	/** the loose things' motion (the apples rolling, the produce flying): velocity, landed, picked */
	/** (0 rolling, 1 lying, 2 picked or gone, 3 the crate, 4 flying at the prisoner; its event (-1 the produce); when it goes or hits) */
	TArray<FVector> LooseVel; TArray<uint8> LooseState; TArray<int32> LooseEvent; TArray<float> LooseUntil;
	/** lines said by no figure (a heckler in the crowd, the preacher's words, a robbed member's cry): their places and ends */
	UPROPERTY() TArray<TObjectPtr<UTextRenderComponent>> FloatTexts;
	TArray<float> FloatUntil; TArray<FVector> FloatAt;
	/** the camera's and her place this frame */
	FVector CamAt = FVector::ZeroVector, HerAt = FVector::ZeroVector;

	/** the square's middle, its ways out, the well's place (or the fountain's, else the middle) */
	FVector Mid = FVector::ZeroVector, WellAt = FVector::ZeroVector;
	TArray<FVector> Exits;
	/** the pillory's (else the stocks') place and front, its occupant (-1 none) */
	FVector PilloryAt = FVector::ZeroVector; float PilloryYaw = 0.f; bool bPillory = false; int32 Occupant = -1, OccupantGoing = -1; FName PilloryKind;
	float NextThrow = 0.f; int32 Throws = 0, Hits = 0;
	/** the crier: its event's index while out; the hour last cried; lines said to her */
	int32 CrierHour = -1, CrierSaid = 0, CrierRang = 0, BellMissing = 0, SaidToHer = 0;
	FString CrierLine;
	/** the procession: the day it walked, whether today is one */
	int32 ProcessionDay = -1;
	/** the doomsayer (Brother Kelm): the townsperson, his ring, heckles said */
	TWeakObjectPtr<ARDTownsfolk> Preacher;
	int32 Heckles = 0, Sermons = 0; float NextHeckle = 0.f, NextSermon = 0.f, NextDoomGather = 0.f; bool bDoomOn = false;
	/** the director: next event's time (game s), events begun, the last event's index */
	float NextEvent = 0.f; int32 Counter = 0; int32 Current = -1;
	bool bDormant = false, bHerInside = false;
	int32 FigsMade = 0;
	/** what was missing (said once) */
	TArray<FString> Missing;

	/** a director's event begun at once (the one going ends first); false: it cannot be here (none of its people, no pillory...) */
	bool StartEvent(FName Kind, bool bForced);
	bool StartCrier(bool bForced);
	bool StartProcession(bool bForced);
	/** the lines a test reads */
	TArray<FString> Lines() const;

	// ---- the list of 2026-12-07, PR 4 (RDList25d.cpp, rd.Procession25): the procession's walkers each a look of their own, solid to her near her,
	// kept apart along their way, shown and taken away only where she cannot see them
	/** each walker's distance along the way (cm from the door; negative: inside it, to -ProcDepth25) and its step (0 waiting inside, 1 out,
	 *  2 at its way's end inside, 3 gone); the door, the point inside it, the way back's length; held by a test */
	TArray<float> ProcS25; TArray<uint8> ProcSt25;
	FVector ProcDoor25 = FVector::ZeroVector, ProcIn25 = FVector::ZeroVector; float ProcDepth25 = 0.f; bool bProcHold25 = false, bProcLeaderOut25 = false;
	/** the leader's way out kept while it waits for her */
	TArray<FVector> ProcLine25;
	/** the capsules on the walkers nearest her (pawns only) */
	UPROPERTY() TArray<TObjectPtr<class UCapsuleComponent>> ProcCaps25;
	/** tests: frames a walker waited for her, walkers taken away (and of them while seen: only the last end's, 700 s on), frames a walker
	 *  waited inside to be shown because she could see it */
	int32 ProcHolds25 = 0, ProcVanished25 = 0, ProcVanishedSeen25 = 0, ProcShownSeen25 = 0;
	/** the building's other points a straight walk from the point inside the door (R25a: she looked through the open doorway at that point and
	 *  only the leader ever came out): a walker is shown at the first she cannot see and walks to the door's point before its way (ProcEnter25),
	 *  and one back at its way's end in her sight walks on to one she cannot see before it is taken away (ProcLeave25 the point, or none);
	 *  tests: walkers shown off the door's point, taken away off it */
	TArray<FVector> ProcHide25; TArray<uint8> ProcEnter25; TArray<int32> ProcLeave25;
	int32 ProcShownAside25 = 0, ProcGoneAside25 = 0;
	/** defs for N walkers, each a look of its own (the robed first); fewer when the town has fewer looks */
	TArray<int32> ProcessionDefs25(int32 N) const;
	void StartProcession25(FRDSqEvent24& E, float DoorYaw, bool bBuilding);
	void TickProcession25(FRDSqEvent24& E, float Dt);
	/** a point a body stands at is seen from her camera (in its view and not hidden behind what blocks sight) */
	bool Seen25(const FVector& Feet, float Height) const;
	FVector ProcWay25(float S) const;
	TArray<FString> ProcLines25() const;
	/** a look's key (its mesh, parts and swaps): two walkers of one key look the same */
	uint32 LookKey25(int32 Def) const;
	/** her deeds as the crier tells them (none: the town's news) */
	TArray<FString> Deeds() const;

private:
	float Now() const;
	uint32 H(uint32 A, uint32 B = 0) const;
	float U01(uint32 A, uint32 B = 0) const;
	FVector Ground(const FVector& P) const;
	// ---- figures
	int32 MakeFig(int32 Def, FName Tag, const FVector& At, float Yaw);
	int32 MakeAnimalFig(int32 Animal, FName Tag, const FVector& At, float Yaw);
	void TickFig(FRDSqFig24& F, float Dt);
	void SetFigClip(FRDSqFig24& F, FName Clip, float Rate = 1.f);
	UAnimationAsset* ClipOf(const FRDSqFig24& F, FName Clip) const;
	void PlaceFig(FRDSqFig24& F);
	void SetFigProp(FRDSqFig24& F, FName Prop);
	void FigLook(FRDSqFig24& F);
	void SayFig(FRDSqFig24& F, const FString& Line, float Secs, bool bToHer = false, const FString& Who = FString());
	void WalkFig(FRDSqFig24& F, const FVector& To, float Speed, FName Clip);
	void GoneFig(FRDSqFig24& F);
	/** faded in (+1, from nothing) or out (-1, then taken away); a body with no faded copies comes and goes at once */
	void FadeFig(FRDSqFig24& F, int8 Dir);
	/** a line over a place for a while (no figure's) */
	void SayAt(const FVector& At, const FString& Line, float Secs);
	/** the lived-in building of these kinds nearest From with a door onto walkable ground: its index, its door's outside and its way out */
	int32 NearestBld(std::initializer_list<uint8> Kinds, const FVector& From, FVector& DoorOut, float& DoorYaw) const;
	/** where the pillory's prisoner stands (behind its board, its neck in the hole) */
	FVector OccupantSpot() const;
	bool FigArrived(const FRDSqFig24& F) const { return F.Line.Num() == 0; }
	FRDSqFig24* Fig(int32 I) { return Figs.IsValidIndex(I) && !Figs[I].bDone ? &Figs[I] : nullptr; }
	/** a def for a figure: one with these clips, of these roles first (none: any of the town's), a guard's with its weapon */
	int32 PickDef(std::initializer_list<FName> Clips, std::initializer_list<uint8> Roles, uint32 Salt, bool bStrictRoles = false) const;
	int32 PickDrunk(uint32 Salt) const;
	int32 PickGuard(uint32 Salt) const;
	// ---- places
	void LayPlaces();
	bool FreeSpot(const FVector& P, float R) const;
	FVector NearExit(const FVector& P, bool bFar = false) const;
	FVector RandomFree(uint32 Salt, const FVector& Near, float R0, float R1) const;
	UStaticMeshComponent* AddThing(FName Piece, const FVector& At, float Yaw, bool bFoot, bool bCollide);
	const FRDPiece* PieceOf(FName Name) const;
	FVector2D PieceHalf(FName Name) const;
	// ---- the parts' ticks
	void TickActs(float Dt);
	void TickCrier(FRDSqEvent24& E, float Dt);
	void TickEvent(FRDSqEvent24& E, float Dt);
	void TickProcession(FRDSqEvent24& E, float Dt);
	void TickStocks(float Dt);
	void TickDoom(float Dt);
	void TickLoose(float Dt);
	void EndEvent(FRDSqEvent24& E, const FString& Why);
	void Burst(FRDSqAct24& A, const FRDSqFig24& F);
	void Ring(FRDSqAct24& A, int32 Want, bool bClap);
	float PassClock = 0.f;
	TArray<FVector> Trail;          // (the procession's leader's way, for the file behind him)
	float TrailLen = 0.f;
};
