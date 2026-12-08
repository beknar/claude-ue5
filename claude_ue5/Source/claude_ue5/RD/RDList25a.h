// The user's list of 2026-12-07 (docs/improvements25.txt; the plan docs/improvements25_plan.md), PR 1: the game profiled before anything
// is optimised (RDList25a.cpp). The game thread's frame split by the town's systems, timed by our own cycle counters: a Shipping build
// keeps no stats, so the engine's own counters cannot be read there.
#pragma once

#include "CoreMinimal.h"
#include "HAL/PlatformTime.h"

/** the town's systems timed on the game thread (inclusive: CrowdStep holds CrowdPass and CrowdBand; GenTick holds TownTick, SquareGen,
 *  SquareLife and CrowdStep; the townsfolk and the square's actor tick by themselves, outside GenTick) */
enum class ERDSys25 : uint8
{
	GenTick, TownTick, CrowdStep, CrowdPass, CrowdBand, SquareGen, SquareActor, SquareLife, Townsfolk, Traffic, HeavenCars, Wander, Count
};

struct FRDSys25
{
	/** cycles (FPlatformTime::Cycles64) and calls since the game started, read as differences by the profile */
	static uint64 Cycles[(int32)ERDSys25::Count];
	static uint32 Calls[(int32)ERDSys25::Count];
	static const TCHAR* Name(int32 I);
};

struct FRDSysScope25
{
	int32 S; uint64 T0;
	explicit FRDSysScope25(ERDSys25 InS) : S((int32)InS), T0(FPlatformTime::Cycles64()) {}
	~FRDSysScope25() { FRDSys25::Cycles[S] += FPlatformTime::Cycles64() - T0; ++FRDSys25::Calls[S]; }
};

#define RD_SYS25(Sys) FRDSysScope25 UE_JOIN(RDSys25Scope_, __LINE__)(ERDSys25::Sys)

/** -RDPerfOnly=<kind>:<name>[:<hour>],...: whether a -RDPerf place is measured (names without spaces, any case; "*" any kind or name) */
bool RDPerfOnly25(const FString& Only, const FString& Kind, const FString& Name, float Hour);
