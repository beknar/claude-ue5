// The user's list of 2026-12-09, PR 5 (RDClutter26.h): the clutter's two nodes of its own for PCG's graphs (975 pcg builds a graph a kind of
// clutter with them at its ends). RDClutterPcg26.cpp.
//   - URDClutterPoints26Settings ("RD Clutter Zone Points 26"): no input; its output the zone points of the kind the running clutter's job asks
//     for (ARDClutter26::Running26, one job at a time), each with its density by the kind's rules ($Density), its place and way out
//     ($Transform), its footprint ($BoundsMin / $BoundsMax: the kind's pruning distance), its hash ($Seed) and the rules' attributes: DWater,
//     DPath, DStall, DDoor (cm), Zone and BldKind (integers);
//   - URDClutterSpawn26Settings ("RD Clutter Spawn 26"): its input the points PCG's own nodes left (noise, density filter, self-pruning, the
//     transform's jitter); it lays them through ARDClutter26::PcgLay (the one door the C++ back-end lays through too) and passes them on.
// Both run on the game thread (they read and write the town) and are never cached (the town changes between runs).
#pragma once

#include "CoreMinimal.h"
#include "PCGSettings.h"
#include "PCGElement.h"
#include "RDClutterPcg26.generated.h"

UCLASS(BlueprintType, ClassGroup = (Procedural))
class CLAUDE_UE5_API URDClutterPoints26Settings : public UPCGSettings
{
	GENERATED_BODY()
public:
#if WITH_EDITOR
	virtual FName GetDefaultNodeName() const override { return FName(TEXT("RDClutterPoints26")); }
	virtual FText GetDefaultNodeTitle() const override { return NSLOCTEXT("RDClutter26", "PointsTitle", "RD Clutter Zone Points 26"); }
	virtual EPCGSettingsType GetType() const override { return EPCGSettingsType::Spatial; }
#endif
	/** the kind it was made for (975 pcg; informative: the running job's kind is the one read) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings) FName Kind;
protected:
	virtual TArray<FPCGPinProperties> InputPinProperties() const override;
	virtual TArray<FPCGPinProperties> OutputPinProperties() const override;
	virtual FPCGElementPtr CreateElement() const override;
};

UCLASS(BlueprintType, ClassGroup = (Procedural))
class CLAUDE_UE5_API URDClutterSpawn26Settings : public UPCGSettings
{
	GENERATED_BODY()
public:
#if WITH_EDITOR
	virtual FName GetDefaultNodeName() const override { return FName(TEXT("RDClutterSpawn26")); }
	virtual FText GetDefaultNodeTitle() const override { return NSLOCTEXT("RDClutter26", "SpawnTitle", "RD Clutter Spawn 26"); }
	virtual EPCGSettingsType GetType() const override { return EPCGSettingsType::Spawner; }
#endif
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = Settings) FName Kind;
protected:
	virtual TArray<FPCGPinProperties> InputPinProperties() const override;
	virtual TArray<FPCGPinProperties> OutputPinProperties() const override;
	virtual FPCGElementPtr CreateElement() const override;
};

class FRDClutterPoints26Element : public IPCGElement
{
public:
	virtual bool CanExecuteOnlyOnMainThread(FPCGContext* Context) const override { return true; }
	virtual bool IsCacheable(const UPCGSettings* InSettings) const override { return false; }
protected:
	virtual bool ExecuteInternal(FPCGContext* Context) const override;
};

class FRDClutterSpawn26Element : public IPCGElement
{
public:
	virtual bool CanExecuteOnlyOnMainThread(FPCGContext* Context) const override { return true; }
	virtual bool IsCacheable(const UPCGSettings* InSettings) const override { return false; }
protected:
	virtual bool ExecuteInternal(FPCGContext* Context) const override;
};
