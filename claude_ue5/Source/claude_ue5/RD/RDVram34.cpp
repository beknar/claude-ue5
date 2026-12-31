// The list of 2026-12-28, PR 5: the graphics card's memory. The game fills 9 to 10 GB of a 12 GB card in a city; when other programs hold 3 GB of it, Windows moves what the game does not fit in into the
// computer's own memory and Kethrys Spire's square falls from 35 frames a second to 21 (measured with a program that held it). Windows says how much the game may have (its budget) and how much of it lies
// outside the card; once a second that is read, and while the game is over it the texture streaming pool (r.Streaming.PoolSize, the one large thing that can shrink in play) is made smaller by steps, and given
// back once there has been room for a while. Room is kept as well (rd.Vram34HeadMB, 2400 MB): with the game at 9.3 GB of the 10.4 it was given, a long game's sixth city read 10 to 23 frames a second in seven
// games of eight, the guard on or off (from one city to the next the game needs more than that for a moment, some of what every frame needs is moved out of the card and stays out); with 2.5 GB counted as gone
// none of three did. That room is made only of texture memory no picture asks for: a texture short of its place gets it back. rd.Vram34 (0: the pool as set, the game before), rd.Vram34MinMB, rd.Vram34Show 1 (the numbers in the log every 5 s), rd.Vram34Less <MB> (a test: the card counted as so much smaller).
#include "RD/RDVram34.h"
#include "Containers/Ticker.h"
#include "ContentStreaming.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "Misc/App.h"
#include "RHI.h"
#include "RHIGlobals.h"
#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
THIRD_PARTY_INCLUDES_START
#include <dxgi1_4.h>
THIRD_PARTY_INCLUDES_END
#include "Windows/HideWindowsPlatformTypes.h"
#endif

DEFINE_LOG_CATEGORY_STATIC(LogRDVram34, Log, All);

static TAutoConsoleVariable<int32> CVarRDVram34(TEXT("rd.Vram34"), 1, TEXT("While other programs leave the game too little of the graphics card's memory, the textures' share made smaller until it fits (1; in the editor only with 2), or left as set (0)"));
static TAutoConsoleVariable<int32> CVarRDVram34Min(TEXT("rd.Vram34MinMB"), 900, TEXT("rd.Vram34: the least the texture streaming pool is made (MB)"));
static TAutoConsoleVariable<int32> CVarRDVram34Head(TEXT("rd.Vram34HeadMB"), 2400, TEXT("rd.Vram34: the room kept free under what the card gives the game (MB), for the moment one city goes and the next comes; 0: none, only a real shortage counts"));
static TAutoConsoleVariable<int32> CVarRDVram34Show(TEXT("rd.Vram34Show"), 0, TEXT("1: the graphics memory's numbers in the log every 5 s"));

static TAutoConsoleVariable<int32> CVarRDVram34Less(TEXT("rd.Vram34Less"), 0, TEXT("A test: what the card gives the game counted as so many MB less"));

#if PLATFORM_WINDOWS
/** the adapter the game draws with, asked for once (by its name: the engine keeps its own to itself) */
static IDXGIAdapter3* RDVramAdapter34()
{
	static bool bAsked = false; static IDXGIAdapter3* Out = nullptr;
	if (bAsked) return Out;
	bAsked = true;
	if (!FApp::CanEverRender() || GRHIGlobals.GpuInfo.AdapterName.IsEmpty()) return nullptr;
	void* Dll = FPlatformProcess::GetDllHandle(TEXT("dxgi.dll")); if (!Dll) return nullptr;
	typedef HRESULT(WINAPI* FMake)(REFIID, void**);
	FMake Make = reinterpret_cast<FMake>(FPlatformProcess::GetDllExport(Dll, TEXT("CreateDXGIFactory1"))); IDXGIFactory1* F = nullptr;
	if (!Make || FAILED(Make(__uuidof(IDXGIFactory1), reinterpret_cast<void**>(&F))) || !F) return nullptr;
	IDXGIAdapter1* A = nullptr; SIZE_T Most = 0;
	for (UINT I = 0; F->EnumAdapters1(I, &A) != DXGI_ERROR_NOT_FOUND; ++I)
	{
		DXGI_ADAPTER_DESC1 D; FMemory::Memzero(D);
		if (A && SUCCEEDED(A->GetDesc1(&D)) && GRHIGlobals.GpuInfo.AdapterName.TrimStartAndEnd() == FString(D.Description).TrimStartAndEnd() && D.DedicatedVideoMemory > Most)
		{
			IDXGIAdapter3* A3 = nullptr;
			if (SUCCEEDED(A->QueryInterface(__uuidof(IDXGIAdapter3), reinterpret_cast<void**>(&A3))) && A3) { if (Out) Out->Release(); Out = A3; Most = D.DedicatedVideoMemory; }
		}
		if (A) { A->Release(); A = nullptr; }
	}
	F->Release();
	return Out;
}
#endif

bool RDReadVram34(FRDVram34& Out)
{
#if PLATFORM_WINDOWS
	IDXGIAdapter3* A = RDVramAdapter34(); if (!A) return false;
	DXGI_QUERY_VIDEO_MEMORY_INFO L, N; FMemory::Memzero(L); FMemory::Memzero(N);
	if (FAILED(A->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &L)) || FAILED(A->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_NON_LOCAL, &N))) return false;
	Out.BudgetMB = FMath::Max(1.0, L.Budget / 1048576.0 - CVarRDVram34Less.GetValueOnAnyThread()); Out.UsedMB = L.CurrentUsage / 1048576.0; Out.OutsideMB = N.CurrentUsage / 1048576.0;
	return Out.BudgetMB > 0.0;
#else
	return false;
#endif
}

/** what the guard has taken off the pool, and since when there has been room */
struct FRDVramGuard34 { int32 Cut = 0, Full = -1, Mine = -1; double Next = 0.0, RoomSince = -1.0, Said = 0.0, Base = -1.0, ShortAt = -1000.0; };
static FRDVramGuard34 GRDVram34;

int32 RDVramCut34() { return GRDVram34.Cut; }

void RDTickVram34()
{
	FRDVramGuard34& G = GRDVram34; const double Now = FPlatformTime::Seconds(); if (Now < G.Next) return;
	G.Next = Now + 1.0;
	const bool bOn = CVarRDVram34.GetValueOnGameThread() > (GIsEditor ? 1 : 0); const bool bShow = CVarRDVram34Show.GetValueOnGameThread() != 0;
	if (!bOn && !bShow && G.Cut == 0) return;
	IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("r.Streaming.PoolSize")); FRDVram34 M;
	if (!V || !RDReadVram34(M)) return;
	// (another hand set the pool: a town's 2400 MB (rd.HvPool23), the menu's textures: that is the whole of it, less what is taken)
	const int32 Cur = V->GetInt(); if (Cur != G.Mine) G.Full = Cur;
	// (the game's own staging lies outside the card always: the least seen is the ground it is measured from)
	if (G.Base < 0.0 || M.OutsideMB < G.Base) G.Base = M.OutsideMB; else G.Base += FMath::Min(1.0, M.OutsideMB - G.Base);
	const double Over = FMath::Max(M.UsedMB - 0.97 * M.BudgetMB, M.OutsideMB - G.Base - 150.0); const int32 Least = CVarRDVram34Min.GetValueOnGameThread(); int32 Cut = G.Cut;
	// (the room kept: asked for only while no texture is short of its place, and given back by what is short)
	const double Head = FMath::Max(0, CVarRDVram34Head.GetValueOnGameThread()), Limit = 0.97 * M.BudgetMB - Head;
	const double Short = IStreamingManager::HasShutdown() ? 0.0 : IStreamingManager::Get().GetTextureStreamingManager().GetMemoryOverBudget() / 1048576.0;
	if (Short > 0.0) G.ShortAt = Now;
	const double Soft = Now - G.ShortAt > 30.0 ? M.UsedMB - Limit : 0.0;
	if (!bOn || G.Full <= Least) Cut = 0;
	else if (Over > 0.0) { Cut = FMath::Min(G.Cut + FMath::Clamp((int32)Over, 100, 400), G.Full - Least); G.RoomSince = -1.0; }
	else if (G.Cut > 0 && Short > 0.0 && M.UsedMB + Short + 300.0 < 0.97 * M.BudgetMB) { Cut = FMath::Max(0, G.Cut - FMath::Clamp((int32)Short, 100, 400)); G.RoomSince = -1.0; }
	else if (Soft > 0.0) { Cut = FMath::Min(G.Cut + FMath::Clamp((int32)Soft, 100, 400), G.Full - Least); G.RoomSince = -1.0; }
	else if (G.Cut > 0 && M.UsedMB + 500.0 < Limit) { if (G.RoomSince < 0.0) G.RoomSince = Now; else if (Now - G.RoomSince > 20.0) { Cut = FMath::Max(0, G.Cut - 200); G.RoomSince = Now - 15.0; } }
	else G.RoomSince = -1.0;
	// (out of a town the whole pool is smaller than what was taken in it)
	Cut = FMath::Clamp(Cut, 0, FMath::Max(0, G.Full - Least));
	const int32 Want = G.Full - Cut;
	if (Want != Cur) { V->Set(Want, ECVF_SetByCode); }
	G.Mine = V->GetInt();
	if (Cut != G.Cut || (bShow && Now - G.Said > 5.0))
	{
		G.Said = Now;
		UE_LOG(LogRDVram34, Log, TEXT("RDVRAM34 the card gives the game %.0f MB, it uses %.0f and %.0f outside the card (%.0f as a rule): textures' pool %d of %d MB"), M.BudgetMB, M.UsedMB, M.OutsideMB, G.Base, G.Mine, G.Full);
	}
	G.Cut = Cut;
}