// The user's list of 2026-12-07 (docs/improvements25.txt; the plan docs/improvements25_plan.md), PR 1: the game profiled, on the CPU and
// the GPU, before anything is optimised. Beside each -RDPerf place's "perf|..." line (RDList16.cpp) the harness writes:
//   - "cpu25|<kind>|<name>|<hour>|<key>|<value>": the game, render and RHI threads' times (the engine's own GGameThreadTime and the rest),
//     each thread's busy share of one core over the measure (the operating system's CPU time per thread: GetThreadTimes), the task graph's
//     workers' mean and largest share, the process's cores' worth, each logical core's load (NtQuerySystemInformation: the machine's, the
//     game the most of it), and the game thread's frame split by the town's systems ("sys:<name>", ms a frame, and "sys:<name>:calls"),
//     timed by our own cycle counters (RD_SYS25): a Shipping build compiles the engine's stats out;
//   - "gpu25|<kind>|<name>|<hour>|<key>|<value>": the GPU's frame (RHIGetGPUFrameCycles), the draw calls and primitives (the RHI's own
//     counters), the skeletal meshes registered, drawn on screen and ticking; and, where the build has ProfileGPU (WITH_PROFILEGPU: a
//     Development build, not Test or Shipping), the GPU's passes in ms, the mean of ProfileGPU's captured frames after the measure: shadows,
//     base_nanite, lumen, translucency, hair_skin, skinning, post, upscaler, lights, fog_sky, other, total_graphics, total_compute;
//     "gpu25raw|..." the captured tree's largest nodes, so the sorting into passes can be checked.
// -RDTrace25=<dir>: an Unreal Insights trace of each place's measure (cpu,gpu,frame,task,bookmark), <dir>/<kind>_<name>_<hour>.utrace,
// where the build has trace (not Shipping). -RDNoProfile25: none of it. -RDHide25=townsfolk,workers,crowd,anim (rd.Hide25): who is drawn.
#include "RD/RDList25a.h"
#include "RD/RDList27a.h"
#include "RD/RDDungeonGenerator.h"
#include "RD/RDTown.h"
#include "RD/RDCrowd24.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Components/SkeletalMeshComponent.h"
#include "UObject/UObjectIterator.h"
#include "HAL/ThreadManager.h"
#include "HAL/RunnableThread.h"
#include "HAL/IConsoleManager.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/App.h"
#include "Misc/ScopeLock.h"
#include "RenderTimer.h"
#include "RHIStats.h"
#include "DynamicRHI.h"
#include "GPUProfiler.h"
#include "ProfilingDebugging/TraceAuxiliary.h"
#include "Trace/Config.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif

DEFINE_LOG_CATEGORY_STATIC(LogRDList25a, Log, All);

uint64 FRDSys25::Cycles[(int32)ERDSys25::Count] = {};
uint32 FRDSys25::Calls[(int32)ERDSys25::Count] = {};

const TCHAR* FRDSys25::Name(int32 I)
{
	static const TCHAR* N[(int32)ERDSys25::Count] = { TEXT("gen.tick"), TEXT("town.tick"), TEXT("crowd.step"), TEXT("crowd.pass"), TEXT("crowd.band"),
		TEXT("square.gen"), TEXT("square.actor"), TEXT("square.life"), TEXT("townsfolk"), TEXT("traffic"), TEXT("heaven.cars"), TEXT("wander") };
	return I >= 0 && I < (int32)ERDSys25::Count ? N[I] : TEXT("?");
}

static TAutoConsoleVariable<int32> CVarRDHide25(TEXT("rd.Hide25"), 0,
	TEXT("Who is drawn, to read the people's share of the frame (the list of 2026-12-07, PR 1): 1 the townsfolk hidden and not ticking, 2 the square's workers the same, 4 the crowd off, 8 the people's and the crowd's skeletal meshes not ticking (animation and bounds frozen, still drawn); bits added"));

bool RDPerfOnly25(const FString& Only, const FString& Kind, const FString& Name, float Hour)
{
	TArray<FString> Items; Only.ParseIntoArray(Items, TEXT(","), true);
	const FString N = Name.Replace(TEXT(" "), TEXT("")).ToLower();
	for (const FString& It : Items)
	{
		TArray<FString> F; It.TrimStartAndEnd().ParseIntoArray(F, TEXT(":"), false);
		if (F.Num() == 0) continue;
		const bool bKind = F[0] == TEXT("*") || F[0].Equals(Kind, ESearchCase::IgnoreCase);
		const bool bName = F.Num() < 2 || F[1] == TEXT("*") || F[1].Replace(TEXT(" "), TEXT("")).ToLower() == N;
		const bool bHour = F.Num() < 3 || F[2] == TEXT("*") || FMath::IsNearlyEqual(FCString::Atof(*F[2]), Hour, 0.5f);
		if (bKind && bName && bHour) return true;
	}
	return false;
}

namespace
{
	const int32 RDL25aPasses = 11;
	const TCHAR* const RDL25aPassName[RDL25aPasses] = { TEXT("upscaler"), TEXT("hair_skin"), TEXT("skinning"), TEXT("shadows"), TEXT("lumen"),
		TEXT("translucency"), TEXT("base_nanite"), TEXT("lights"), TEXT("fog_sky"), TEXT("post"), TEXT("raytracing") };          // (raytracing since 2026-12-23: the scene's and the moving bodies' acceleration structures; "other" before)
	// (a pass found inside another's node takes its time from it only when it ranks higher: the upscaler out of post-processing, the hair
	// and the skin out of the base pass or translucency, the shadows' projections out of the lights; equal ranks leave it with the outer)
	const int32 RDL25aPassRank[RDL25aPasses] = { 3, 3, 3, 2, 2, 1, 1, 1, 1, 1, 1 };

	/** a breadcrumb's name sorted into a pass (-1: none), the higher ranks tried first */
	int32 RDL25aClassify(const FString& N)
	{
		auto Has = [&](const TCHAR* S) { return N.Contains(S, ESearchCase::IgnoreCase); };
		auto HasCs = [&](const TCHAR* S) { return N.Contains(S, ESearchCase::CaseSensitive); };
		if (Has(TEXT("TemporalSuperResolution")) || HasCs(TEXT("DLSS")) || HasCs(TEXT("NGX")) || Has(TEXT("Streamline")) || HasCs(TEXT("FSR")) || Has(TEXT("FidelityFX"))
			|| N.StartsWith(TEXT("TSR"), ESearchCase::CaseSensitive) || N.StartsWith(TEXT("TAA"), ESearchCase::CaseSensitive) || Has(TEXT("TemporalAA"))) return 0;
		if (Has(TEXT("Hair")) || Has(TEXT("Subsurface"))) return 1;
		if (Has(TEXT("SkinCache")) || Has(TEXT("GPUSkin")) || Has(TEXT("MeshDeformer")) || Has(TEXT("Skinning")) || Has(TEXT("RecomputeTangents"))) return 2;
		if (Has(TEXT("Shadow"))) return 3;
		if (Has(TEXT("Lumen")) || Has(TEXT("DiffuseIndirect"))) return 4;
		if (Has(TEXT("Translucen")) || Has(TEXT("Distortion"))) return 5;
		if (Has(TEXT("BasePass")) || Has(TEXT("Nanite")) || Has(TEXT("PrePass")) || Has(TEXT("DepthPass")) || Has(TEXT("VisBuffer")) || Has(TEXT("Velocity"))) return 6;
		if (N.StartsWith(TEXT("Lights")) || Has(TEXT("DeferredLighting")) || Has(TEXT("StochasticLighting")) || Has(TEXT("DirectLighting")) || Has(TEXT("Clustered"))) return 7;
		if (Has(TEXT("Fog")) || Has(TEXT("Sky")) || Has(TEXT("Cloud")) || Has(TEXT("Atmosphere"))) return 8;
		if (Has(TEXT("PostProcess")) || N.StartsWith(TEXT("Bloom")) || Has(TEXT("Tonemap")) || Has(TEXT("MotionBlur")) || Has(TEXT("DepthOfField")) || HasCs(TEXT("DOF"))) return 9;
		if (Has(TEXT("RayTracing"))) return 10;
		return -1;
	}

	/** one field of ProfileGPU's JSON entry ({"EventName": "...", "FullPath": "...", "GPUDurationMs": 1.2, "Depth": 2, "Queue": "Graphics"}) */
	bool RDL25aField(const FString& L, const TCHAR* Key, FString& Out)
	{
		const FString K = FString::Printf(TEXT("\"%s\": "), Key);
		int32 At = L.Find(K, ESearchCase::CaseSensitive);
		if (At == INDEX_NONE) return false;
		At += K.Len();
		Out.Reset();
		if (At < L.Len() && L[At] == TEXT('"'))
		{
			for (int32 I = At + 1; I < L.Len(); ++I)
			{
				const TCHAR C = L[I];
				if (C == TEXT('\\') && I + 1 < L.Len()) { const TCHAR E = L[++I]; Out.AppendChar(E == TEXT('n') ? TEXT(' ') : E == TEXT('t') ? TEXT(' ') : E); continue; }
				if (C == TEXT('"')) return true;
				Out.AppendChar(C);
			}
			return false;
		}
		for (int32 I = At; I < L.Len() && L[I] != TEXT(',') && L[I] != TEXT('}'); ++I) Out.AppendChar(L[I]);
		Out.TrimStartAndEndInline();
		return !Out.IsEmpty();
	}

	/** ProfileGPU's JSON array of a captured frame (GPUProfiler.cpp's AppendJsonEntries: one entry a line, depth first): summed into the
	 *  passes, each node's inclusive time to the pass of the nearest node of its own or its ancestors that a rule sorts, the higher rank
	 *  taking its share out of the lower; the queues' totals (the root's children); the nodes six deep or less kept by their path, the frame's
	 *  number and the passes' sizes out of it (each capture's path was its own: five captures never added up) */
	void RDL25aSortFrame(const FString& Json, double* Pass, double& Graphics, double& Compute, TMap<FString, double>& Raw)
	{
		TArray<FString> Lines; Json.ParseIntoArrayLines(Lines, true);
		TArray<TPair<int32, int32>> Stack;          // (depth, pass) of the claimed nodes above
		for (const FString& L : Lines)
		{
			FString Nm, Path, Ms, Dp, Q;
			if (!RDL25aField(L, TEXT("EventName"), Nm) || !RDL25aField(L, TEXT("GPUDurationMs"), Ms) || !RDL25aField(L, TEXT("Depth"), Dp)) continue;
			RDL25aField(L, TEXT("FullPath"), Path); RDL25aField(L, TEXT("Queue"), Q);
			const double T = FMath::Max(0.0, FCString::Atod(*Ms));
			const int32 D = FCString::Atoi(*Dp);
			while (Stack.Num() && Stack.Last().Key >= D) Stack.Pop();
			if (D <= 0) continue;
			if (D == 1) { if (Q == TEXT("Graphics")) Graphics += T; else Compute += T; }
			if (D <= 6 && T >= 0.02)
			{
				FString Pk; Pk.Reserve(Path.Len());
				for (int32 I = 0; I < Path.Len(); ++I)
				{
					const TCHAR C = Path[I];
					if (C >= TEXT('0') && C <= TEXT('9')) { if (Pk.IsEmpty() || Pk[Pk.Len() - 1] != TEXT('#')) Pk.AppendChar(TEXT('#')); }
					else Pk.AppendChar(C == TEXT('|') ? TEXT('/') : C);
				}
				Raw.FindOrAdd(Q + TEXT(":") + Pk) += T;
			}
			const int32 Owner = Stack.Num() ? Stack.Last().Value : -1;
			const int32 P = RDL25aClassify(Nm);
			if (P >= 0 && (Owner < 0 || RDL25aPassRank[P] > RDL25aPassRank[Owner]))
			{
				Pass[P] += T;
				if (Owner >= 0) Pass[Owner] -= T;
				Stack.Emplace(D, P);
			}
		}
	}

	void RDL25aWrite(const FString& File, const FString& Line)
	{
		FFileHelper::SaveStringToFile(Line + TEXT("\n"), *File, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM, &IFileManager::Get(), FILEWRITE_Append);
	}

	struct FRDL25aCoreT { int64 Idle = 0, Kernel = 0, User = 0, Dpc = 0, Intr = 0; uint32 Count = 0, Pad = 0; };
	static_assert(sizeof(FRDL25aCoreT) == 48, "SYSTEM_PROCESSOR_PERFORMANCE_INFORMATION's layout");

	/** each logical core's idle, kernel (with idle) and user time so far, 100 ns units (the machine's, not only the game's) */
	bool RDL25aCores(TArray<FRDL25aCoreT>& Out)
	{
		Out.Reset();
#if PLATFORM_WINDOWS
		typedef LONG (WINAPI* FRDL25aNtQ)(ULONG, PVOID, ULONG, PULONG);
		static FRDL25aNtQ Q = (FRDL25aNtQ)(void*)::GetProcAddress(::GetModuleHandleW(L"ntdll.dll"), "NtQuerySystemInformation");
		if (!Q) return false;
		Out.SetNumZeroed(FMath::Max(FPlatformMisc::NumberOfCoresIncludingHyperthreads(), 1) + 64);
		ULONG Got = 0;
		if (Q(8 /* SystemProcessorPerformanceInformation */, Out.GetData(), (ULONG)(Out.Num() * sizeof(FRDL25aCoreT)), &Got) != 0) { Out.Reset(); return false; }
		Out.SetNum((int32)(Got / sizeof(FRDL25aCoreT)));
		return Out.Num() > 0;
#else
		return false;
#endif
	}

#if PLATFORM_WINDOWS
	uint64 RDL25aFt(const FILETIME& F) { return ((uint64)F.dwHighDateTime << 32) | F.dwLowDateTime; }
#endif

	/** a thread's CPU time so far (kernel and user, 100 ns units), MAX_uint64 when it cannot be read */
	uint64 RDL25aThreadCpu(uint32 Id)
	{
#if PLATFORM_WINDOWS
		HANDLE H = ::OpenThread(THREAD_QUERY_LIMITED_INFORMATION, 0, Id);
		if (!H) return MAX_uint64;
		FILETIME C, E, K, U; uint64 R = MAX_uint64;
		if (::GetThreadTimes(H, &C, &E, &K, &U)) R = RDL25aFt(K) + RDL25aFt(U);
		::CloseHandle(H);
		return R;
#else
		return MAX_uint64;
#endif
	}

	uint64 RDL25aProcessCpu()
	{
#if PLATFORM_WINDOWS
		FILETIME C, E, K, U;
		if (::GetProcessTimes(::GetCurrentProcess(), &C, &E, &K, &U)) return RDL25aFt(K) + RDL25aFt(U);
#endif
		return 0;
	}

	/** the game's threads by id: the game thread and every FRunnableThread (render, RHI, the task graph's workers, audio, streaming...) */
	TMap<uint32, FString> RDL25aThreadNames()
	{
		TMap<uint32, FString> Names;
		FThreadManager::Get().ForEachThread([&Names](uint32 Id, FRunnableThread* T) { Names.Add(Id, T ? T->GetThreadName() : FString(TEXT("?"))); });
		Names.Add(GGameThreadId, TEXT("GameThread"));
		return Names;
	}

	const TCHAR* RDL25aBuild()
	{
#if WITH_EDITOR
		return TEXT("Editor");
#elif UE_BUILD_SHIPPING
		return TEXT("Shipping");
#elif UE_BUILD_TEST
		return TEXT("Test");
#elif UE_BUILD_DEVELOPMENT
		return TEXT("Development");
#else
		return TEXT("Debug");
#endif
	}

	/** the JSON a ProfileGPU capture hands over on a worker thread */
	struct FRDL25aBox
	{
		FCriticalSection CS;
		FString Json;
		bool bHas = false;
	};

	const FName RDL25aHidTag(TEXT("RDHid25")), RDL25aTickTag(TEXT("RDTickOff25"));
}

/** one place's profile: the snapshots at its measure's start, the sums over its frames, the GPU's captures after it */
struct FRDProfile25
{
	FString File, Kind, Name;
	float Hour = 12.f;
	bool bStandalone = false;
	float Seconds = 0.f, T = 0.f;
	int32 Phase = 0;          // (0 measuring, 1 the GPU's captures, 2 done)
	double Wall0 = 0.0;
	TMap<uint32, FString> Names;
	TMap<uint32, uint64> Cpu0;
	TArray<FRDL25aCoreT> Cores0;
	uint64 Proc0 = 0;
	uint64 Sys0[(int32)ERDSys25::Count] = {};
	uint32 Calls0[(int32)ERDSys25::Count] = {};
	int32 Frames = 0;
	double Game = 0.0, Render = 0.0, Rhi = 0.0, Gpu = 0.0, GameCrit = 0.0, RenderCrit = 0.0, Draws = 0.0, Prims = 0.0;
	int32 SkelN = 0;
	double SkelTotal = 0.0, SkelDrawn = 0.0, SkelTicking = 0.0;
	float SkelClock = 0.f;
	FString TraceFile;
	bool bTrace = false, bTraceAsked = false;
	// (the GPU's captures)
	int32 Want = 0, Done = 0, Miss = 0;
	bool bPending = false;
	double PendingSince = 0.0, NextAt = 0.0;
	double Pass[RDL25aPasses] = {};
	double Graphics = 0.0, Compute = 0.0;
	TMap<FString, double> Raw;
	TSharedPtr<FRDL25aBox, ESPMode::ThreadSafe> Box;
	bool bShowUiSet = false;
	int32 ShowUiWas = 1;

	FString Pre(const TCHAR* What) const { return FString::Printf(TEXT("%s|%s|%s|%.0f|"), What, *Kind, *Name, Hour); }
};

// ================================================================================================ a leg's line
void ARDDungeonGenerator::Perf25RunLine(const FString& File)
{
	if (File.IsEmpty()) return;
	FString Hide; FParse::Value(FCommandLine::Get(), TEXT("RDHide25="), Hide, false);
	FString Trace; FParse::Value(FCommandLine::Get(), TEXT("RDTrace25="), Trace);
	// (the list of 2026-12-11, PR 1: quality27=<rd.Quality27> names a run with the light lowered or not: RDList27a.cpp)
	RDL25aWrite(File, FString::Printf(TEXT("perf25|run|build=%s|crowd=%d|hide=%s|profilegpu=%d|trace=%d|cores=%d|quality27=%d"), RDL25aBuild(), CrowdChoice24(),
		Hide.IsEmpty() ? TEXT("none") : *Hide.Replace(TEXT("|"), TEXT("/")), WITH_PROFILEGPU ? 1 : 0, UE_TRACE_ENABLED && !Trace.IsEmpty() ? 1 : 0,
		FPlatformMisc::NumberOfCoresIncludingHyperthreads(), RDQuality27Mode()));
}

// ================================================================================================ the measure's start
void ARDDungeonGenerator::Perf25Begin(const FString& File, const FString& Kind, const FString& Name, float Hour, bool bStandalone, float Seconds)
{
	Perf25Abort();
	if (File.IsEmpty() || (!bStandalone && FParse::Param(FCommandLine::Get(), TEXT("RDNoProfile25")))) return;
	TSharedPtr<FRDProfile25> P = MakeShared<FRDProfile25>();
	P->File = File; P->Kind = Kind; P->Name = Name; P->Hour = Hour; P->bStandalone = bStandalone; P->Seconds = Seconds;
	P->Names = RDL25aThreadNames();
	for (const auto& Kv : P->Names) { const uint64 C = RDL25aThreadCpu(Kv.Key); if (C != MAX_uint64) P->Cpu0.Add(Kv.Key, C); }
	RDL25aCores(P->Cores0);
	P->Proc0 = RDL25aProcessCpu();
	FMemory::Memcpy(P->Sys0, FRDSys25::Cycles, sizeof(P->Sys0));
	FMemory::Memcpy(P->Calls0, FRDSys25::Calls, sizeof(P->Calls0));
	// (an Unreal Insights trace of this measure alone, where the build has trace)
	FString Dir;
	if (!bStandalone && FParse::Value(FCommandLine::Get(), TEXT("RDTrace25="), Dir) && !Dir.IsEmpty())
	{
		P->bTraceAsked = true;
		IFileManager::Get().MakeDirectory(*Dir, true);
		P->TraceFile = Dir / FString::Printf(TEXT("%s_%s_%02.0f.utrace"), *Kind, *Name.Replace(TEXT(" "), TEXT("_")), Hour);
		FString Channels = TEXT("cpu,gpu,frame,task,bookmark");
		FParse::Value(FCommandLine::Get(), TEXT("RDTrace25Channels="), Channels, false);
		PRAGMA_DISABLE_DEPRECATION_WARNINGS
		FTraceAuxiliary::FOptions O; O.bTruncateFile = true; O.bExcludeTail = true;
		PRAGMA_ENABLE_DEPRECATION_WARNINGS
		P->bTrace = FTraceAuxiliary::Start(FTraceAuxiliary::EConnectionType::File, *P->TraceFile, *Channels, &O);
		UE_LOG(LogRDList25a, Log, TEXT("RDPERF25 trace %s into %s"), P->bTrace ? TEXT("started") : TEXT("refused (no trace in this build, or one already running)"), *P->TraceFile);
	}
	P->Wall0 = FPlatformTime::Seconds();
	Profile25 = P;
}

// ================================================================================================ a measured frame
void ARDDungeonGenerator::Perf25Frame()
{
	FRDProfile25* P = Profile25.Get();
	if (!P || P->Phase != 0) return;
	++P->Frames;
	P->Game += FPlatformTime::ToMilliseconds(GGameThreadTime); P->Render += FPlatformTime::ToMilliseconds(GRenderThreadTime);
	P->Rhi += FPlatformTime::ToMilliseconds(GRHIThreadTime); P->Gpu += FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles(0));
	P->GameCrit += FPlatformTime::ToMilliseconds(GGameThreadTimeCriticalPath); P->RenderCrit += FPlatformTime::ToMilliseconds(GRenderThreadTimeCriticalPath);
	P->Draws += GNumDrawCallsRHI[0]; P->Prims += GNumPrimitivesDrawnRHI[0];
	// (the skeletal meshes, once a second: registered in this world, drawn on screen in the last 0.25 s, ticking)
	P->SkelClock -= (float)FApp::GetDeltaTime();
	if (P->SkelClock <= 0.f && GetWorld())
	{
		P->SkelClock = 1.f;
		const UWorld* W = GetWorld();
		const double Now = W->GetTimeSeconds();
		int32 N = 0, Drawn = 0, Ticking = 0;
		for (TObjectIterator<USkeletalMeshComponent> It; It; ++It)
		{
			const USkeletalMeshComponent* C = *It;
			if (!C->IsRegistered() || C->GetWorld() != W) continue;
			++N;
			if (C->IsVisible() && Now - C->GetLastRenderTimeOnScreen() < 0.25) ++Drawn;
			if (C->IsComponentTickEnabled()) ++Ticking;
		}
		++P->SkelN; P->SkelTotal += N; P->SkelDrawn += Drawn; P->SkelTicking += Ticking;
	}
}

// ================================================================================================ the measure's end: the CPU's lines
void ARDDungeonGenerator::Perf25End(bool bGpu)
{
	FRDProfile25* P = Profile25.Get();
	if (!P || P->Phase != 0) return;
	const double Wall = FMath::Max(FPlatformTime::Seconds() - P->Wall0, 1e-3);
	if (P->bTrace) FTraceAuxiliary::Stop();
	const int32 F = FMath::Max(P->Frames, 1);
	auto Cpu = [&](const TCHAR* K, const FString& V) { RDL25aWrite(P->File, P->Pre(TEXT("cpu25")) + K + TEXT("|") + V); };
	auto CpuF = [&](const TCHAR* K, double V) { Cpu(K, FString::Printf(TEXT("%.3f"), V)); };
	CpuF(TEXT("frames"), P->Frames); CpuF(TEXT("seconds"), Wall);
	CpuF(TEXT("game_ms"), P->Game / F); CpuF(TEXT("render_ms"), P->Render / F); CpuF(TEXT("rhi_ms"), P->Rhi / F); CpuF(TEXT("gpu_ms"), P->Gpu / F);
	CpuF(TEXT("game_crit_ms"), P->GameCrit / F); CpuF(TEXT("render_crit_ms"), P->RenderCrit / F);
	// (the threads: each one's CPU time over the measure, as a share of one core)
	const double Wall100 = Wall * 1e7;
	struct FT { FString Name; double Busy; };
	TArray<FT> Ts;
	double Game = 0.0, Render = 0.0, Rhi = 0.0, WorkSum = 0.0, WorkMax = 0.0, Other = 0.0;
	int32 WorkN = 0;
	const TMap<uint32, FString> NamesNow = RDL25aThreadNames();
	for (const auto& Kv : P->Cpu0)
	{
		const uint64 C1 = RDL25aThreadCpu(Kv.Key);
		if (C1 == MAX_uint64 || C1 < Kv.Value) continue;
		const FString* Nm = NamesNow.Find(Kv.Key);
		const FString Name = Nm ? *Nm : P->Names.FindRef(Kv.Key);
		const double Busy = 100.0 * double(C1 - Kv.Value) / Wall100;
		Ts.Add(FT{ Name.IsEmpty() ? FString::Printf(TEXT("thread %u"), Kv.Key) : Name, Busy });
		if (Kv.Key == GGameThreadId) Game += Busy;
		else if (Name.Contains(TEXT("RHI"))) Rhi += Busy;
		else if (Name.Contains(TEXT("RenderThread"))) Render += Busy;
		else if (Name.Contains(TEXT("Worker")) || Name.Contains(TEXT("TaskGraph"))) { WorkSum += Busy; WorkMax = FMath::Max(WorkMax, Busy); ++WorkN; }
		else Other += Busy;
	}
	const uint64 Proc1 = RDL25aProcessCpu();
	const double ProcCores = Proc1 > P->Proc0 ? double(Proc1 - P->Proc0) / Wall100 : 0.0;
	CpuF(TEXT("thread_game"), Game); CpuF(TEXT("thread_render"), Render); CpuF(TEXT("thread_rhi"), Rhi);
	CpuF(TEXT("workers_n"), WorkN); CpuF(TEXT("workers_busy"), WorkN ? WorkSum / WorkN : 0.0); CpuF(TEXT("workers_max"), WorkMax);
	CpuF(TEXT("workers_cores"), WorkSum / 100.0); CpuF(TEXT("other_cores"), Other / 100.0);
	CpuF(TEXT("process_cores"), ProcCores);
	// (the game thread's share of all the game's CPU time: near 100 % is a game run on one thread)
	CpuF(TEXT("game_share"), ProcCores > 0.0 ? Game / ProcCores : 0.0);
	CpuF(TEXT("cores"), FPlatformMisc::NumberOfCoresIncludingHyperthreads());
	Ts.Sort([](const FT& A, const FT& B) { return A.Busy > B.Busy; });
	for (int32 I = 0; I < FMath::Min(12, Ts.Num()); ++I) CpuF(*(FString(TEXT("thread:")) + Ts[I].Name.Replace(TEXT("|"), TEXT("/"))), Ts[I].Busy);
	// (each logical core's load over the measure: how evenly the work is spread)
	TArray<FRDL25aCoreT> C1;
	if (RDL25aCores(C1) && C1.Num() == P->Cores0.Num())
	{
		TArray<double> L;
		for (int32 I = 0; I < C1.Num(); ++I)
		{
			const double Idle = double(C1[I].Idle - P->Cores0[I].Idle), All = double((C1[I].Kernel - P->Cores0[I].Kernel) + (C1[I].User - P->Cores0[I].User));
			L.Add(All > 0.0 ? FMath::Clamp(100.0 * (1.0 - Idle / All), 0.0, 100.0) : 0.0);
		}
		double Sum = 0.0, Mn = 100.0, Mx = 0.0; for (const double V : L) { Sum += V; Mn = FMath::Min(Mn, V); Mx = FMath::Max(Mx, V); }
		const double Mean = Sum / L.Num();
		double Var = 0.0; for (const double V : L) Var += FMath::Square(V - Mean);
		FString List; for (int32 I = 0; I < L.Num(); ++I) List += FString::Printf(TEXT("%s%.0f"), I ? TEXT(",") : TEXT(""), L[I]);
		Cpu(TEXT("core_load"), List);
		CpuF(TEXT("core_mean"), Mean); CpuF(TEXT("core_min"), Mn); CpuF(TEXT("core_max"), Mx); CpuF(TEXT("core_sd"), FMath::Sqrt(Var / L.Num()));
	}
	else Cpu(TEXT("core_load"), TEXT("unavailable"));
	// (the game thread's frame by the town's systems: ms a frame, calls a frame)
	for (int32 I = 0; I < (int32)ERDSys25::Count; ++I)
	{
		const double Ms = FPlatformTime::ToMilliseconds64(FRDSys25::Cycles[I] - P->Sys0[I]) / F;
		CpuF(*FString::Printf(TEXT("sys:%s"), FRDSys25::Name(I)), Ms);
		CpuF(*FString::Printf(TEXT("sys:%s:calls"), FRDSys25::Name(I)), double(FRDSys25::Calls[I] - P->Calls0[I]) / F);
	}
	if (P->bTraceAsked) Cpu(TEXT("trace"), P->bTrace ? P->TraceFile.Replace(TEXT("|"), TEXT("/")) : FString(TEXT("unavailable")));
	// (the GPU's frame and what it drew)
	auto GpuF = [&](const TCHAR* K, double V) { RDL25aWrite(P->File, P->Pre(TEXT("gpu25")) + K + FString::Printf(TEXT("|%.3f"), V)); };
	GpuF(TEXT("frame"), P->Gpu / F);
	GpuF(TEXT("drawcalls"), P->Draws / F); GpuF(TEXT("primitives"), P->Prims / F);
	const int32 Sn = FMath::Max(P->SkelN, 1);
	GpuF(TEXT("skel_total"), P->SkelTotal / Sn); GpuF(TEXT("skel_drawn"), P->SkelDrawn / Sn); GpuF(TEXT("skel_ticking"), P->SkelTicking / Sn);
	P->Phase = 1;
	P->Want = 0;
#if WITH_PROFILEGPU
	if (bGpu)
	{
		P->Want = 5;
		FParse::Value(FCommandLine::Get(), TEXT("RDProfileGpu25="), P->Want);
		P->Want = FMath::Clamp(P->Want, 0, 30);
		// (ProfileGPU's window in the editor stays shut: the results are read from the capture)
		if (IConsoleVariable* Ui = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ProfileGPU.ShowUI"))) { P->ShowUiWas = Ui->GetInt(); Ui->Set(0, ECVF_SetByCode); P->bShowUiSet = true; }
		P->NextAt = FPlatformTime::Seconds() + 0.25;
	}
#else
	(void)bGpu;
#endif
	UE_LOG(LogRDList25a, Log, TEXT("RDPERF25 %s %s %.0f: %d frames, game %.2f ms, game thread %.0f %%, workers %d at %.0f %%, process %.2f cores; %d GPU captures to take"),
		*P->Kind, *P->Name, P->Hour, P->Frames, P->Game / F, Game, WorkN, WorkN ? WorkSum / WorkN : 0.0, ProcCores, P->Want);
}

// ================================================================================================ the GPU's captures after the measure
bool ARDDungeonGenerator::Perf25GpuDone()
{
	FRDProfile25* P = Profile25.Get();
	if (!P) return true;
	if (P->Phase >= 2) return true;
	if (P->Phase != 1) return false;
	auto Finish = [&]()
	{
		auto GpuS = [&](const FString& K, const FString& V) { RDL25aWrite(P->File, P->Pre(TEXT("gpu25")) + K + TEXT("|") + V); };
		GpuS(TEXT("captures"), FString::FromInt(P->Done));
#if WITH_PROFILEGPU
		if (P->Want > 0 && P->Done == 0) GpuS(TEXT("passes"), TEXT("no capture came back"));
#else
		GpuS(TEXT("passes"), FString::Printf(TEXT("unavailable in a %s build (WITH_PROFILEGPU 0: a Development package has them)"), RDL25aBuild()));
#endif
		if (P->Done > 0)
		{
			double Sum = 0.0;
			for (int32 I = 0; I < RDL25aPasses; ++I) { GpuS(RDL25aPassName[I], FString::Printf(TEXT("%.3f"), P->Pass[I] / P->Done)); Sum += P->Pass[I]; }
			GpuS(TEXT("other"), FString::Printf(TEXT("%.3f"), (P->Graphics + P->Compute - Sum) / P->Done));
			GpuS(TEXT("total_graphics"), FString::Printf(TEXT("%.3f"), P->Graphics / P->Done));
			GpuS(TEXT("total_compute"), FString::Printf(TEXT("%.3f"), P->Compute / P->Done));
			TArray<TPair<FString, double>> R; for (const auto& Kv : P->Raw) R.Emplace(Kv.Key, Kv.Value / P->Done);
			R.Sort([](const TPair<FString, double>& A, const TPair<FString, double>& B) { return A.Value > B.Value; });
			for (int32 I = 0; I < FMath::Min(40, R.Num()); ++I) RDL25aWrite(P->File, P->Pre(TEXT("gpu25raw")) + R[I].Key + FString::Printf(TEXT("|%.3f"), R[I].Value));
		}
		if (P->bShowUiSet) if (IConsoleVariable* Ui = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ProfileGPU.ShowUI"))) { Ui->Set(P->ShowUiWas, ECVF_SetByCode); P->bShowUiSet = false; }
		UE_LOG(LogRDList25a, Log, TEXT("RDPERF25 %s %s %.0f: %d GPU captures (%d missed), graphics %.2f ms, compute %.2f ms"), *P->Kind, *P->Name, P->Hour, P->Done, P->Miss,
			P->Done ? P->Graphics / P->Done : 0.0, P->Done ? P->Compute / P->Done : 0.0);
		P->Phase = 2;
		return true;
	};
#if WITH_PROFILEGPU
	const double Now = FPlatformTime::Seconds();
	if (P->bPending)
	{
		FString Json; bool bHas = false;
		{ FScopeLock L(&P->Box->CS); if (P->Box->bHas) { Json = MoveTemp(P->Box->Json); P->Box->bHas = false; bHas = true; } }
		if (bHas)
		{
			P->bPending = false; ++P->Done; P->NextAt = Now + 0.5;
			RDL25aSortFrame(Json, P->Pass, P->Graphics, P->Compute, P->Raw);
		}
		else if (Now - P->PendingSince > 6.0)
		{
			P->bPending = false; ++P->Miss; P->NextAt = Now + 0.5;
			UE::RHI::GPUProfiler::SetProfileCaptureCallback(nullptr);
		}
		return false;
	}
	if (P->Done >= P->Want || P->Miss >= 3) return Finish();
	if (Now < P->NextAt) return false;
	P->Box = MakeShared<FRDL25aBox, ESPMode::ThreadSafe>();
	TSharedPtr<FRDL25aBox, ESPMode::ThreadSafe> Box = P->Box;
	UE::RHI::GPUProfiler::SetProfileCaptureCallback([Box](FString&& Json) { FScopeLock L(&Box->CS); Box->Json = MoveTemp(Json); Box->bHas = true; });
	UE::RHI::GPUProfiler::ProfileNextFrame();
	P->bPending = true; P->PendingSince = Now;
	return false;
#else
	return Finish();
#endif
}

void ARDDungeonGenerator::Perf25Abort()
{
	FRDProfile25* P = Profile25.Get();
	if (!P) return;
	if (P->Phase == 0 && P->bTrace) FTraceAuxiliary::Stop();
#if WITH_PROFILEGPU
	if (P->bPending) UE::RHI::GPUProfiler::SetProfileCaptureCallback(nullptr);
#endif
	if (P->bShowUiSet) if (IConsoleVariable* Ui = IConsoleManager::Get().FindConsoleVariable(TEXT("r.ProfileGPU.ShowUI"))) Ui->Set(P->ShowUiWas, ECVF_SetByCode);
	Profile25.Reset();
}

// ================================================================================================ the profile of where she stands (884 perf25)
bool ARDDungeonGenerator::StartProfile25(const FString& File, const FString& Kind, float Seconds)
{
	if (File.IsEmpty() || Seconds <= 0.f || !GetWorld()) return false;
	const FString Name = bTown ? TownName : GetWorld()->GetName();
	Perf25Begin(File, Kind.IsEmpty() ? FString(TEXT("test")) : Kind, Name, bTown ? GetTownHour() : 12.f, true, Seconds);
	return Profile25.IsValid();
}

FString ARDDungeonGenerator::GetProfile25State() const
{
	const FRDProfile25* P = Profile25.Get();
	if (!P || !P->bStandalone) return TEXT("idle");
	return FString::Printf(TEXT("%s|%d|%.1f|%d|%d"), P->Phase == 0 ? TEXT("measuring") : P->Phase == 1 ? TEXT("gpu") : TEXT("done"), P->Frames, P->T, P->Done, P->Want);
}

void ARDDungeonGenerator::TickProfile25(float Dt)
{
	FRDProfile25* P = Profile25.Get();
	if (!P || !P->bStandalone) return;
	if (P->Phase == 0)
	{
		P->T += (float)FApp::GetDeltaTime();
		Perf25Frame();
		if (P->T >= P->Seconds) Perf25End(true);
	}
	else if (P->Phase == 1) Perf25GpuDone();
}

// ================================================================================================ who is drawn (rd.Hide25)
void ARDDungeonGenerator::TickHide25()
{
	if (!bHide25Read)
	{
		bHide25Read = true;
		FString H;
		if (FParse::Value(FCommandLine::Get(), TEXT("RDHide25="), H, false) && !H.IsEmpty())
		{
			int32 M = 0;
			if (H.IsNumeric()) M = FCString::Atoi(*H);
			else
			{
				TArray<FString> Ws; H.ParseIntoArray(Ws, TEXT(","), true);
				for (const FString& W : Ws)
				{
					const FString K = W.TrimStartAndEnd().ToLower();
					M |= K == TEXT("townsfolk") ? 1 : K == TEXT("workers") ? 2 : K == TEXT("crowd") ? 4 : K == TEXT("anim") ? 8 : K == TEXT("people") ? 3 : 0;
				}
			}
			CVarRDHide25->Set(M, ECVF_SetByCommandline);
			UE_LOG(LogRDList25a, Log, TEXT("RDHIDE25 %s: rd.Hide25 %d"), *H, M);
		}
	}
	const int32 Mask = CVarRDHide25.GetValueOnGameThread();
	// (the crowd: off while bit 4 is set, back as it was after)
	if (IConsoleVariable* Cr = IConsoleManager::Get().FindConsoleVariable(TEXT("rd.Crowd24")))
	{
		if ((Mask & 4) && !bCrowdOff25 && Cr->GetInt() != 0) { Cr->Set(0, ECVF_SetByCode); bCrowdOff25 = true; }
		else if (!(Mask & 4) && bCrowdOff25) { Cr->Set(1, ECVF_SetByCode); bCrowdOff25 = false; }
	}
	if (Mask == 0 && Hide25Applied == 0) return;
	Hide25Applied = Mask;
	// (a component off by this rule: tagged, so only what it turned off is turned on again)
	auto Comp = [&](UActorComponent* C, bool bOff)
	{
		if (!C) return;
		if (bOff) { if (C->IsComponentTickEnabled()) { C->SetComponentTickEnabled(false); C->ComponentTags.AddUnique(RDL25aTickTag); } }
		else if (C->ComponentTags.Contains(RDL25aTickTag)) { C->ComponentTags.Remove(RDL25aTickTag); C->SetComponentTickEnabled(true); }
	};
	for (const TObjectPtr<ARDTownsfolk>& Tp : TownPeople)
	{
		ARDTownsfolk* T = Tp.Get();
		if (!IsValid(T)) continue;
		const bool bHide = (Mask & (T->bWork24 ? 2 : 1)) != 0;
		const bool bFreeze = (Mask & 8) != 0;
		if (bHide) { if (!T->IsHidden()) { T->SetActorHiddenInGame(true); T->Tags.AddUnique(RDL25aHidTag); } }
		else if (T->Tags.Contains(RDL25aHidTag))
		{
			T->Tags.Remove(RDL25aHidTag);
			// (shown again only if the distance and interior rules do not want it hidden: RDList16d.cpp's tags)
			if (!T->Tags.Contains(FName(TEXT("RDDist16"))) && !T->Tags.Contains(FName(TEXT("RDInt16")))) T->SetActorHiddenInGame(false);
		}
		if (bHide) { if (T->IsActorTickEnabled()) { T->SetActorTickEnabled(false); T->Tags.AddUnique(RDL25aTickTag); } }
		else if (T->Tags.Contains(RDL25aTickTag)) { T->Tags.Remove(RDL25aTickTag); T->SetActorTickEnabled(true); }
		TInlineComponentArray<UActorComponent*> Cs; T->GetComponents(Cs);
		for (UActorComponent* C : Cs) Comp(C, bHide || (bFreeze && C->IsA<USkeletalMeshComponent>()));
	}
	if (Crowd24)
	{
		TInlineComponentArray<USkeletalMeshComponent*> Cs; Crowd24->GetComponents(Cs);
		for (USkeletalMeshComponent* C : Cs) Comp(C, (Mask & 8) != 0);
	}
}

FString ARDDungeonGenerator::GetHide25State() const
{
	int32 People = 0, Hidden = 0, Drawn = 0, Ticking = 0, Tagged = 0, Off = 0, CrowdTick = 0;
	for (const TObjectPtr<ARDTownsfolk>& Tp : TownPeople)
	{
		const ARDTownsfolk* T = Tp.Get();
		if (!IsValid(T)) continue;
		++People;
		if (T->IsHidden()) ++Hidden;
		if (T->WasRecentlyRendered(0.3f)) ++Drawn;
		if (T->IsActorTickEnabled()) ++Ticking;
		if (T->Tags.Contains(RDL25aHidTag)) ++Tagged;
		TInlineComponentArray<UActorComponent*> Cs; T->GetComponents(Cs);
		for (const UActorComponent* C : Cs) if (C && C->ComponentTags.Contains(RDL25aTickTag)) ++Off;
	}
	if (Crowd24)
	{
		TInlineComponentArray<USkeletalMeshComponent*> Cs; Crowd24->GetComponents(Cs);
		for (const USkeletalMeshComponent* C : Cs) { if (C->IsComponentTickEnabled()) ++CrowdTick; if (C->ComponentTags.Contains(RDL25aTickTag)) ++Off; }
	}
	return FString::Printf(TEXT("%d|%d|%d|%d|%d|%d|%d|%d|%d"), CVarRDHide25.GetValueOnGameThread(), People, Hidden, Drawn, Ticking, Tagged, Off, bCrowdOff25 ? 1 : 0, CrowdTick);
}
