// The user's list of 2026-12-26 (docs/improvements33.txt; the plan docs/improvements33_plan.md), PR 4: the game records itself.
//   "there should be a way to start recording a game session, and a configuration to make it disappear or re-appear on the screen."
//   - Start and stop: F9, the plate at the top of the screen (clicked while the pointer shows), the Gameplay page's "Record", or the console's
//     rd.Record [start|stop]. The plate is shown or hidden by the Gameplay page's "Record button" or rd.RecordButton 0|1, kept in
//     GameUserSettings.ini; the key works either way. While it records nothing of it is on the screen, so nothing of it is in the video.
//   - The picture is the game's finished frame with its HUD, as it goes to the screen (Slate's OnBackBufferReadyToPresent), never the desktop:
//     only the game's own window's viewport is read. Drawn to an 8-bit target of its own at rd.RecordLines33 lines at most (the screen's own
//     format may be 10-bit), read back over a ring of surfaces without waiting, turned to NV12 and encoded on a thread of its own (Windows'
//     Media Foundation: H.264 by the graphics card where there is an encoder, AAC). A frame there is no room for is left out and counted.
//   - The sound is the main submix's own (what goes to the speakers); no microphone is opened.
//   - It belongs to the game instance, not to a level's generator: it goes on over a level's change, and is closed when the game ends.
//   - The file: <Videos>\claude_ue5\<date>_<time>.mp4 (-RDRecordDir=<folder> another). Under 2 GB free it stops and says so.
#include "RD/RDDungeonGenerator.h"
#include "RD/RDGameInstance.h"
#include "AudioDevice.h"
#include "AudioDeviceManager.h"
#include "ISubmixBufferListener.h"
#include "Misc/App.h"
#include "Sound/SoundSubmix.h"
#include "Async/ParallelFor.h"
#include "CommonRenderResources.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformFileManager.h"
#include "HAL/Runnable.h"
#include "HAL/RunnableThread.h"
#include "HDRHelper.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "PipelineStateCache.h"
#include "Rendering/SlateRenderer.h"
#include "RendererInterface.h"
#include "RHIGPUReadback.h"
#include "RHIStaticStates.h"
#include "ScreenRendering.h"
#include "Slate/SlateViewportProvider.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Misc/FileHelper.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SViewport.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"
#include <atomic>

#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#include <shlobj.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

DEFINE_LOG_CATEGORY_STATIC(LogRDList33c, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarRDRecordLines33(TEXT("rd.RecordLines33"), 1440, TEXT("How many lines high a recording is at most (the game's own height where that is less); read as a recording starts"));
	TAutoConsoleVariable<int32> CVarRDRecordFps33(TEXT("rd.RecordFps33"), 60, TEXT("How many frames a second a recording takes at most; read as a recording starts"));

	constexpr int32 RDL33cSlots = 6;
	constexpr int32 RDL33cRate = 48000;
	constexpr double RDL33cLead = 1.2;          // (seconds the words stand on the screen before the first frame is taken)

	// ================================================================================================ the file
#if PLATFORM_WINDOWS
	template <class T> void RDL33cDrop(T*& P) { if (P) { P->Release(); P = nullptr; } }

	class FRDMp4Writer33
	{
	public:
		FString Error;
		bool bHardware = false;
		bool Open(const FString& Path, int32 W, int32 H, int32 Fps, int32 Bits, bool bHw)
		{
			Width = W; Height = H; bHardware = bHw;
			IMFAttributes* At = nullptr;
			if (!Ok(MFCreateAttributes(&At, 3), TEXT("attributes"))) return false;
			At->SetUINT32(MF_READWRITE_ENABLE_HARDWARE_TRANSFORMS, bHw ? 1 : 0);
			// (the writer makes a stream far ahead of the other wait for it: over a level's long load the silence written before the next frame waited for that frame,
			// which the same thread was to bring: the recording hung there. No waiting, and the frames still to be encoded are kept few by Queue)
			At->SetUINT32(MF_SINK_WRITER_DISABLE_THROTTLING, 1);
			const bool bMade = Ok(MFCreateSinkWriterFromURL(*Path, nullptr, At, &Writer), TEXT("the file"));
			RDL33cDrop(At);
			if (!bMade) return false;
			IMFMediaType* Vo = nullptr; IMFMediaType* Vi = nullptr; IMFMediaType* Ao = nullptr; IMFMediaType* Ai = nullptr;
			auto Video = [&](IMFMediaType* T, const GUID& Sub)
			{
				T->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video); T->SetGUID(MF_MT_SUBTYPE, Sub);
				MFSetAttributeSize(T, MF_MT_FRAME_SIZE, W, H); MFSetAttributeRatio(T, MF_MT_FRAME_RATE, Fps, 1); MFSetAttributeRatio(T, MF_MT_PIXEL_ASPECT_RATIO, 1, 1);
				T->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
				// (what the numbers mean, or a player guesses the old television matrix and the colours shift)
				T->SetUINT32(MF_MT_YUV_MATRIX, MFVideoTransferMatrix_BT709); T->SetUINT32(MF_MT_VIDEO_PRIMARIES, MFVideoPrimaries_BT709);
				T->SetUINT32(MF_MT_TRANSFER_FUNCTION, MFVideoTransFunc_709); T->SetUINT32(MF_MT_VIDEO_NOMINAL_RANGE, MFNominalRange_16_235);
			};
			auto Sound = [&](IMFMediaType* T, const GUID& Sub)
			{
				T->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio); T->SetGUID(MF_MT_SUBTYPE, Sub);
				T->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, RDL33cRate); T->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, 2); T->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
			};
			bool bOk = Ok(MFCreateMediaType(&Vo), TEXT("a type")) && Ok(MFCreateMediaType(&Vi), TEXT("a type")) && Ok(MFCreateMediaType(&Ao), TEXT("a type")) && Ok(MFCreateMediaType(&Ai), TEXT("a type"));
			if (bOk)
			{
				Video(Vo, MFVideoFormat_H264); Vo->SetUINT32(MF_MT_AVG_BITRATE, Bits); Vo->SetUINT32(MF_MT_MPEG2_PROFILE, 100 /* high */);
				Video(Vi, MFVideoFormat_NV12); Vi->SetUINT32(MF_MT_DEFAULT_STRIDE, W); Vi->SetUINT32(MF_MT_ALL_SAMPLES_INDEPENDENT, 1);
				Sound(Ao, MFAudioFormat_AAC); Ao->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, 24000);
				Sound(Ai, MFAudioFormat_PCM); Ai->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, 4); Ai->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, RDL33cRate * 4);
				bOk = Ok(Writer->AddStream(Vo, &VideoAt), TEXT("the picture's stream")) && Ok(Writer->SetInputMediaType(VideoAt, Vi, nullptr), TEXT("the picture's encoder"))
					&& Ok(Writer->AddStream(Ao, &SoundAt), TEXT("the sound's stream")) && Ok(Writer->SetInputMediaType(SoundAt, Ai, nullptr), TEXT("the sound's encoder"))
					&& Ok(Writer->BeginWriting(), TEXT("the start"));
			}
			RDL33cDrop(Vo); RDL33cDrop(Vi); RDL33cDrop(Ao); RDL33cDrop(Ai);
			if (!bOk) RDL33cDrop(Writer);
			return bOk;
		}
		/** a frame of BGRA rows (Pitch pixels apart), turned to NV12 (BT.709, 16 to 235) straight into the sample */
		bool Picture(const uint8* Bgra, int32 Pitch, double At, double Len)
		{
			const int32 W = Width, H = Height;
			Queue();
			return Sample(VideoAt, W * H * 3 / 2, At, Len, [=](uint8* To)
			{
				uint8* Uv = To + W * H;
				ParallelFor(TEXT("RDRecord33"), H / 2, 16, [=](int32 J)
				{
					for (int32 R = 0; R < 2; ++R)
					{
						const uint8* S = Bgra + (int64)(J * 2 + R) * Pitch * 4; uint8* D = To + (J * 2 + R) * W;
						for (int32 X = 0; X < W; ++X) D[X] = (uint8)((16 * 65536 + 32768 + 4064 * S[X * 4] + 40235 * S[X * 4 + 1] + 11966 * S[X * 4 + 2]) >> 16);
					}
					const uint8* A = Bgra + (int64)(J * 2) * Pitch * 4; const uint8* B = A + (int64)Pitch * 4; uint8* D = Uv + J * W;
					for (int32 X = 0; X < W / 2; ++X)
					{
						const int32 I = X * 8, Bl = A[I] + A[I + 4] + B[I] + B[I + 4], Gr = A[I + 1] + A[I + 5] + B[I + 1] + B[I + 5], Re = A[I + 2] + A[I + 6] + B[I + 2] + B[I + 6];
						D[X * 2] = (uint8)((128 * 262144 + 131072 + 28784 * Bl - 22189 * Gr - 6595 * Re) >> 18);
						D[X * 2 + 1] = (uint8)((128 * 262144 + 131072 - 2639 * Bl - 26145 * Gr + 28784 * Re) >> 18);
					}
				});
			});
		}
		bool Audio(const int16* S, int32 Frames, double At)
		{
			return Sample(SoundAt, Frames * 4, At, (double)Frames / RDL33cRate, [=](uint8* To) { if (S) FMemory::Memcpy(To, S, Frames * 4); else FMemory::Memzero(To, Frames * 4); });
		}
		bool Close()
		{
			if (!Writer) return false;
			const bool bOk = Ok(Writer->Finalize(), TEXT("the end"));
			RDL33cDrop(Writer);
			return bOk;
		}
		~FRDMp4Writer33() { RDL33cDrop(Writer); }

	private:
		IMFSinkWriter* Writer = nullptr;
		DWORD VideoAt = 0, SoundAt = 0;
		int32 Width = 0, Height = 0;
		/** no more than 24 frames waiting for the encoder (1 s at the most: then the game's surfaces run short and frames are left out, counted) */
		void Queue()
		{
			for (int32 I = 0; I < 500; ++I)
			{
				MF_SINK_WRITER_STATISTICS St; FMemory::Memzero(St); St.cb = sizeof(St);
				if (FAILED(Writer->GetStatistics(VideoAt, &St)) || St.qwNumSamplesReceived < St.qwNumSamplesEncoded + 24) return;
				FPlatformProcess::Sleep(0.002f);
			}
		}
		bool Ok(HRESULT Hr, const TCHAR* What)
		{
			if (SUCCEEDED(Hr)) return true;
			if (Error.IsEmpty()) Error = FString::Printf(TEXT("%s (0x%08x)"), What, (uint32)Hr);
			return false;
		}
		bool Sample(DWORD Stream, int32 Bytes, double At, double Len, TFunctionRef<void(uint8*)> Fill)
		{
			IMFMediaBuffer* Bf = nullptr; IMFSample* Sm = nullptr; BYTE* To = nullptr;
			bool bOk = Ok(MFCreateMemoryBuffer(Bytes, &Bf), TEXT("a buffer")) && Ok(Bf->Lock(&To, nullptr, nullptr), TEXT("a buffer"));
			if (bOk)
			{
				Fill(To); Bf->Unlock(); Bf->SetCurrentLength(Bytes);
				bOk = Ok(MFCreateSample(&Sm), TEXT("a sample")) && Ok(Sm->AddBuffer(Bf), TEXT("a sample"));
				if (bOk)
				{
					Sm->SetSampleTime((LONGLONG)FMath::RoundToDouble(At * 1e7)); Sm->SetSampleDuration((LONGLONG)FMath::RoundToDouble(Len * 1e7));
					bOk = Ok(Writer->WriteSample(Stream, Sm), Stream == VideoAt ? TEXT("a frame") : TEXT("a piece of sound"));
				}
			}
			RDL33cDrop(Sm); RDL33cDrop(Bf);
			return bOk;
		}
	};
#else
	class FRDMp4Writer33
	{
	public:
		FString Error = TEXT("recording is written for Windows"); bool bHardware = false;
		bool Open(const FString&, int32, int32, int32, int32, bool) { return false; }
		bool Picture(const uint8*, int32, double, double) { return false; }
		bool Audio(const int16*, int32, double) { return false; }
		bool Close() { return false; }
	};
#endif

	// ================================================================================================ a recording
	struct FRDSound33 { TArray<int16> S; double End = 0.0; };          // (stereo; when it was made, seconds on the platform's clock)

	/** one recording: made on the game thread, its frames taken on the rendering thread, its sound on the audio's, its file written on its own */
	class FRDRecording33 : public FRunnable, public ISubmixBufferListener
	{
	public:
		FString Path; int32 W = 0, H = 0, Fps = 60, Bits = 0;
		std::atomic<SWindow*> Window{ nullptr };
		std::atomic<bool> bTaking{ false }, bFinish{ false }, bClosed{ false }, bFailed{ false }, bHardware{ false };
		std::atomic<int32> Written{ 0 }, Dropped{ 0 };
		std::atomic<double> Seconds{ 0.0 }, SoundSeconds{ 0.0 }, SilenceSeconds{ 0.0 };
		std::atomic<float> Peak{ 0.f };
		FString Error;          // (read once bClosed)
		IRendererModule* Renderer = nullptr;
		FCriticalSection UvLock; FBox2D Uv = FBox2D(FVector2D(0, 0), FVector2D(1, 1));

		FRDRecording33() { Wake = FPlatformProcess::GetSynchEventFromPool(false); }
		virtual ~FRDRecording33() { FPlatformProcess::ReturnSynchEventToPool(Wake); }

		// ---- the rendering thread
		void OnPresent(SWindow& Win, ISlateViewportProvider& Vp)
		{
			Pump(false);
			if (!bTaking.load() || &Win != Window.load()) return;
			const double Now = FPlatformTime::Seconds();
			if (T0 <= 0.0) { T0 = Now; NextAt = Now; }
			if (Now < NextAt - 0.0015) return;
			NextAt = FMath::Max(NextAt + 1.0 / Fps, Now - 0.5 / Fps);
			FRHITexture* Back = Vp.GetBackBufferResource();
			int32 Free = -1;
			for (int32 I = 0; I < RDL33cSlots && Free < 0; ++I) if (Slots[I].State.load() == 0) Free = I;
			if (!Back || Free < 0) { ++Dropped; return; }
			FRHICommandListImmediate& Rhi = FRHICommandListImmediate::Get();
			Draw(Rhi, Back);
			FSlot& S = Slots[Free];
			if (!S.Rb) S.Rb = MakeUnique<FRHIGPUTextureReadback>(TEXT("RDRecord33"));
			S.Rb->EnqueueCopy(Rhi, Target.GetReference());
			S.At = Now - T0; S.Order = ++Order; S.State.store(1);
		}
		/** the surfaces the file's thread is done with given back, those the GPU is done with handed to it, in their order */
		void Pump(bool bWait)
		{
			for (FSlot& S : Slots) if (S.State.load() == 3) { S.Rb->Unlock(); S.State.store(0); }
			while (true)
			{
				FSlot* N = nullptr;
				for (FSlot& S : Slots) if (S.State.load() == 1 && (!N || S.Order < N->Order)) N = &S;
				if (!N || (!bWait && !N->Rb->IsReady())) break;
				int32 Hb = 0;
				N->Ptr = N->Rb->Lock(N->Pitch, &Hb);
				if (!N->Ptr || N->Pitch < W || Hb < H) { if (N->Ptr) N->Rb->Unlock(); N->State.store(0); ++Dropped; continue; }
				N->State.store(2);
				{ FScopeLock Lk(&Lock); Ready.Add((int32)(N - Slots)); }
				Wake->Trigger();
			}
		}
		bool SlotsFree() const { for (const FSlot& S : Slots) if (S.State.load() != 0) return false; return true; }
		void DropSurfaces() { for (FSlot& S : Slots) S.Rb.Reset(); Target.SafeRelease(); }

		// ---- the audio's thread
		virtual void OnNewSubmixBuffer(const USoundSubmix*, float* Data, int32 Num, int32 Ch, const int32 Rate, double) override
		{
			if (!bTaking.load() || Num <= 0 || Ch <= 0 || Rate <= 0) return;
			const int32 In = Num / Ch;
			// (to 48 kHz stereo: the centre and the sides of a wider set at 0.7; a rate of another kind by the line between two samples)
			auto Get = [&](int32 I, int32 Side) { const float* F = Data + FMath::Clamp(I, 0, In - 1) * Ch; float V = Ch == 1 ? F[0] : F[Side]; if (Ch >= 6) V += 0.7f * (F[2] + F[4 + Side]); if (Ch >= 8) V += 0.7f * F[6 + Side]; return V; };
			FRDSound33 P; P.End = FPlatformTime::Seconds();
			const int32 Out = Rate == RDL33cRate ? In : (int32)((int64)In * RDL33cRate / Rate);
			P.S.SetNumUninitialized(Out * 2);
			float Pk = 0.f;
			for (int32 I = 0; I < Out; ++I)
				for (int32 Side = 0; Side < 2; ++Side)
				{
					float V;
					if (Rate == RDL33cRate) V = Get(I, Side);
					else { const double X = (double)I * Rate / RDL33cRate; const int32 K = (int32)X; V = FMath::Lerp(Get(K, Side), Get(K + 1, Side), (float)(X - K)); }
					Pk = FMath::Max(Pk, FMath::Abs(V));
					P.S[I * 2 + Side] = (int16)FMath::RoundToInt(FMath::Clamp(V, -1.f, 1.f) * 32767.f);
				}
			if (Pk > Peak.load()) Peak.store(Pk);
			FScopeLock Lk(&Lock); Sounds.Add(MoveTemp(P));
		}
		virtual bool IsRenderingAudio() const override { return bTaking.load(); }          // (silence is wanted too)
		virtual const FString& GetListenerName() const override { static const FString N = TEXT("RDRecord33"); return N; }

		// ---- the file's thread
		virtual uint32 Run() override
		{
#if PLATFORM_WINDOWS
			const bool bCom = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED));
			const bool bMf = SUCCEEDED(MFStartup(MF_VERSION, MFSTARTUP_LITE));
#endif
			{
				TUniquePtr<FRDMp4Writer33> F = MakeUnique<FRDMp4Writer33>();
				bool bOpen = F->Open(Path, W, H, Fps, Bits, true);
				if (!bOpen)
				{
					const FString First = F->Error;
					F = MakeUnique<FRDMp4Writer33>(); IFileManager::Get().Delete(*Path, false, true, true);
					bOpen = F->Open(Path, W, H, Fps, Bits, false);
					if (!bOpen) Error = First + TEXT("; ") + F->Error;
				}
				bHardware.store(bOpen && F->bHardware);
				if (!bOpen) bFailed.store(true);
				bOpened.store(true);
				int64 SoundAt = 0;          // (frames of sound written)
				double Last = -1.0, LastLen = 1.0 / Fps;
				bool bBad = !bOpen;
				auto Silence = [&](int64 N) { while (N > 0 && !bBad) { const int32 K = (int32)FMath::Min<int64>(N, 4800); bBad |= !F->Audio(nullptr, K, (double)SoundAt / RDL33cRate); SoundAt += K; N -= K; SilenceSeconds.store(SilenceSeconds.load() + (double)K / RDL33cRate); } };
				auto SoundTo = [&](double Upto)
				{
					// (the pieces made so far, each by when it was made; a gap (a level loading, another audio device) filled with silence)
					TArray<FRDSound33> Ps; { FScopeLock Lk(&Lock); Ps = MoveTemp(Sounds); Sounds.Reset(); }
					if (T0 <= 0.0) return;
					for (const FRDSound33& P : Ps)
					{
						if (bBad) return;
						int64 N = P.S.Num() / 2; const int64 End = (int64)((P.End - T0) * RDL33cRate), Gap = End - N - SoundAt;
						if (End <= 0 || Gap < -9600) continue;          // (made before the first frame, or the clock ran on past it)
						if (SoundAt == 0 ? Gap > 0 : Gap > 4800) Silence(Gap);
						const int64 Skip = SoundAt == 0 && Gap < 0 ? FMath::Min(-Gap, N) : 0; N -= Skip;
						if (N <= 0) continue;
						bBad |= !F->Audio(P.S.GetData() + Skip * 2, (int32)N, (double)SoundAt / RDL33cRate); SoundAt += N;
					}
					// (none for a while: the picture must not wait for it)
					if (Upto > 0.0 && (Upto - 0.35) * RDL33cRate > SoundAt) Silence((int64)((Upto - 0.2) * RDL33cRate) - SoundAt);
				};
				while (true)
				{
					int32 I = -1; { FScopeLock Lk(&Lock); if (Ready.Num() > 0) { I = Ready[0]; Ready.RemoveAt(0); } }
					if (I < 0)
					{
						if (bFinish.load()) break;
						SoundTo(Last); Wake->Wait(20);
						continue;
					}
					FSlot& S = Slots[I];
					SoundTo(S.At);
					if (!bBad)
					{
						if (Last >= 0.0) LastLen = FMath::Max(S.At - Last, 0.001);
						if (S.At > Last) { if (F->Picture((const uint8*)S.Ptr, S.Pitch, S.At, 1.0 / Fps)) { ++Written; Last = S.At; Seconds.store(Last + 1.0 / Fps); } else bBad = true; }
					}
					S.State.store(3);
					SoundSeconds.store((double)SoundAt / RDL33cRate);
					if (bBad) bFailed.store(true);
				}
				// (the sound ends with the picture)
				{
					TArray<FRDSound33> Keep; { FScopeLock Lk(&Lock); const double End = T0 + Seconds.load(); for (FRDSound33& P : Sounds) if (P.End <= End) Keep.Add(MoveTemp(P)); Sounds = MoveTemp(Keep); }
					if (Last >= 0.0) { SoundTo(-1.0); Silence((int64)(Seconds.load() * RDL33cRate) - SoundAt); }
					SoundSeconds.store((double)SoundAt / RDL33cRate);
				}
				if (bOpen) { const bool bShut = F->Close(); if (!bShut || bBad) { bFailed.store(true); if (Error.IsEmpty()) Error = F->Error; } }
				if (Error.IsEmpty() && bFailed.load()) Error = F->Error.IsEmpty() ? FString(TEXT("unknown")) : F->Error;
			}
#if PLATFORM_WINDOWS
			if (bMf) MFShutdown();
			if (bCom) CoUninitialize();
#endif
			bClosed.store(true);
			return 0;
		}
		std::atomic<bool> bOpened{ false };
		FEvent* Wake = nullptr;

	private:
		struct FSlot { TUniquePtr<FRHIGPUTextureReadback> Rb; std::atomic<int32> State{ 0 }; double At = 0.0; uint64 Order = 0; void* Ptr = nullptr; int32 Pitch = 0; };          // (0 free, 1 with the GPU, 2 with the file's thread, 3 done with)
		FSlot Slots[RDL33cSlots];
		uint64 Order = 0; double NextAt = 0.0;
		std::atomic<double> T0{ 0.0 };
		FTextureRHIRef Target;
		FCriticalSection Lock; TArray<int32> Ready; TArray<FRDSound33> Sounds;

		void Draw(FRHICommandListImmediate& Rhi, FRHITexture* Back)
		{
			if (!Target.IsValid())
				Target = Rhi.CreateTexture(FRHITextureCreateDesc::Create2D(TEXT("RDRecord33"), W, H, PF_B8G8R8A8).SetFlags(ETextureCreateFlags::RenderTargetable | ETextureCreateFlags::ShaderResource).SetInitialState(ERHIAccess::SRVMask));
			Rhi.Transition(FRHITransitionInfo(Back, ERHIAccess::Unknown, ERHIAccess::SRVGraphics));
			Rhi.Transition(FRHITransitionInfo(Target.GetReference(), ERHIAccess::Unknown, ERHIAccess::RTV));
			FBox2D U; { FScopeLock Lk(&UvLock); U = Uv; }
			FRHIRenderPassInfo Rp(Target.GetReference(), ERenderTargetActions::DontLoad_Store);
			Rhi.BeginRenderPass(Rp, TEXT("RDRecord33"));
			{
				Rhi.SetViewport(0, 0, 0.f, W, H, 1.f);
				FGraphicsPipelineStateInitializer Pso;
				Rhi.ApplyCachedRenderTargets(Pso);
				Pso.BlendState = TStaticBlendState<>::GetRHI(); Pso.RasterizerState = TStaticRasterizerState<>::GetRHI(); Pso.DepthStencilState = TStaticDepthStencilState<false, CF_Always>::GetRHI();
				FGlobalShaderMap* Sm = GetGlobalShaderMap(GMaxRHIFeatureLevel);
				TShaderMapRef<FScreenVS> Vs(Sm); TShaderMapRef<FScreenPS> Ps(Sm);
				Pso.BoundShaderState.VertexDeclarationRHI = GFilterVertexDeclaration.VertexDeclarationRHI; Pso.BoundShaderState.VertexShaderRHI = Vs.GetVertexShader(); Pso.BoundShaderState.PixelShaderRHI = Ps.GetPixelShader();
				Pso.PrimitiveType = PT_TriangleList;
				SetGraphicsPipelineState(Rhi, Pso, 0);
				SetShaderParametersLegacyPS(Rhi, Ps, TStaticSamplerState<SF_Bilinear>::GetRHI(), Back);
				Renderer->DrawRectangle(Rhi, 0, 0, W, H, (float)U.Min.X, (float)U.Min.Y, (float)(U.Max.X - U.Min.X), (float)(U.Max.Y - U.Min.Y), FIntPoint(W, H), FIntPoint(1, 1), Vs, EDRF_Default);
			}
			Rhi.EndRenderPass();
			Rhi.Transition(FRHITransitionInfo(Target.GetReference(), ERHIAccess::RTV, ERHIAccess::CopySrc));
			Rhi.Transition(FRHITransitionInfo(Back, ERHIAccess::SRVGraphics, ERHIAccess::Present));
		}
	};

	// ================================================================================================ the recorder
	class FRDRecorder33 : public TSharedFromThis<FRDRecorder33>
	{
	public:
		static TSharedPtr<FRDRecorder33>& The() { static TSharedPtr<FRDRecorder33> R; return R; }
		TWeakObjectPtr<UGameInstance> Owner;
		FString LastFile, LastError; int32 LastFrames = 0, LastDropped = 0; double LastSeconds = 0.0, LastSound = 0.0, LastSilence = 0.0; bool bLastHw = false; FIntPoint LastSize = FIntPoint(0, 0); float LastPeak = 0.f;
		FString DirWanted;

		void Begin(UGameInstance* Gi)
		{
			Owner = Gi;
			if (GConfig) GConfig->GetBool(TEXT("RandomDungeon.Options"), TEXT("RecordButton"), bButton, GGameUserSettingsIni);
			Ticker = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateSP(this, &FRDRecorder33::Tick));
			if (FSlateApplication::IsInitialized()) { Keys = MakeShared<FKeys>(); FSlateApplication::Get().RegisterInputPreProcessor(Keys); }
		}
		void End()
		{
			// (the game ends: the file is closed first, waited for)
			if (Rec) { Stop(); const double T = FPlatformTime::Seconds(); while (Rec && FPlatformTime::Seconds() - T < 15.0) { Work(true); FPlatformProcess::Sleep(0.005f); } }
			FTSTicker::RemoveTicker(Ticker);
			if (Keys && FSlateApplication::IsInitialized()) FSlateApplication::Get().UnregisterInputPreProcessor(Keys);
			Keys.Reset();
			if (UGameViewportClient* Vc = Client(); Vc && Plate) Vc->RemoveViewportWidgetContent(Plate.ToSharedRef());
			Plate.Reset();
		}
		bool IsOn() const { return StartAt > 0.0 || (Rec && !bStopping); }
		bool ButtonShown() const { return bButton; }
		void ShowButton(bool b) { bButton = b; if (GConfig) { GConfig->SetBool(TEXT("RandomDungeon.Options"), TEXT("RecordButton"), b, GGameUserSettingsIni); GConfig->Flush(false, GGameUserSettingsIni); } }
		FString State() const { return Rec ? (bStopping ? TEXT("closing") : TEXT("recording")) : StartAt > 0.0 ? TEXT("starting") : TEXT("off"); }
		const FRDRecording33* Now() const { return Rec.Get(); }
		FBox2D PlateBox() const { if (!Plate || !Inner || Inner->GetVisibility() == EVisibility::Collapsed) return FBox2D(ForceInit); const FGeometry G = Inner->GetTickSpaceGeometry(); const FVector2D A(G.GetAbsolutePosition()), O = ViewAt(); return FBox2D(A - O, A - O + FVector2D(G.GetAbsoluteSize())); }

		void Toggle() { if (IsOn()) Stop(); else Start(); }
		bool Start()
		{
			if (IsOn()) return true;
			if (Rec) { Say(TEXT("The last recording is still being written"), 3.0); return false; }
			LastError.Reset();
#if PLATFORM_WINDOWS
			// (a Windows without its media features: said, not crashed on: the two are loaded only when first called)
			static const bool bHave = FPlatformProcess::GetDllHandle(TEXT("mfplat.dll")) && FPlatformProcess::GetDllHandle(TEXT("mfreadwrite.dll"));
#else
			static const bool bHave = false;
#endif
			if (!bHave) return Fail(TEXT("this Windows has no media encoder (its Media Feature Pack)"));
			if (IsHDREnabled()) return Fail(TEXT("the screen is in HDR, which it does not write"));
			if (!Aim()) return Fail(TEXT("no game window to record"));
			Dir = DirWanted; if (Dir.IsEmpty()) FParse::Value(FCommandLine::Get(), TEXT("RDRecordDir="), Dir);
			if (Dir.IsEmpty()) Dir = Videos();
			if (!IFileManager::Get().MakeDirectory(*Dir, true)) return Fail(TEXT("no folder to write to: ") + Dir);
			if (Room() < 2048.0) return Fail(TEXT("less than 2 GB free on the disk"));
			StartAt = FPlatformTime::Seconds() + RDL33cLead;
			Say(TEXT("Recording.  F9 stops it"), RDL33cLead - 0.25);
			return true;
		}
		void Stop()
		{
			if (StartAt > 0.0) { StartAt = 0.0; Said.Reset(); return; }
			if (!Rec || bStopping) return;
			bStopping = true; Rec->bTaking.store(false); Hear(nullptr);
		}

	private:
		struct FKeys : public IInputProcessor
		{
			virtual void Tick(const float, FSlateApplication&, TSharedRef<ICursor>) override {}
			virtual bool HandleKeyDownEvent(FSlateApplication&, const FKeyEvent& E) override
			{
				if (E.GetKey() != EKeys::F9 || E.IsControlDown() || E.IsAltDown() || E.IsShiftDown()) return false;
				if (!E.IsRepeat() && FRDRecorder33::The()) FRDRecorder33::The()->Toggle();
				return true;          // (the engine's own F9, a screenshot, is not taken as well)
			}
			virtual const TCHAR* GetDebugName() const override { return TEXT("RDRecord33"); }
		};
		TSharedPtr<FKeys> Keys;
		FTSTicker::FDelegateHandle Ticker;
		TSharedPtr<FRDRecording33, ESPMode::ThreadSafe> Rec; FRunnableThread* Thread = nullptr; FDelegateHandle Present;
		FAudioDeviceHandle Heard;
		bool bButton = true, bStopping = false; double StartAt = 0.0, RoomAt = 0.0, SaidUntil = 0.0; FString Said, Dir;
		TSharedPtr<SOverlay> Plate; TSharedPtr<SBorder> Inner;

		UGameViewportClient* Client() const { return Owner.IsValid() ? Owner->GetGameViewportClient() : nullptr; }
		FVector2D ViewAt() const { const UGameViewportClient* Vc = Client(); const TSharedPtr<SViewport> V = Vc ? Vc->GetGameViewportWidget() : nullptr; return V ? FVector2D(V->GetTickSpaceGeometry().GetAbsolutePosition()) : FVector2D::ZeroVector; }
		bool Fail(const FString& Why) { LastError = Why; Say(TEXT("Not recording: ") + Why, 6.0); UE_LOG(LogRDList33c, Warning, TEXT("RDRECORD33 refused: %s"), *Why); return false; }
		void Say(const FString& What, double For) { Said = What; SaidUntil = FPlatformTime::Seconds() + For; }
		double Room() const { uint64 All = 0, Free = 0; return FPlatformMisc::GetDiskTotalAndFreeSpace(Dir, All, Free) ? Free / 1048576.0 : 1e9; }
		static FString Videos()
		{
			FString V;
#if PLATFORM_WINDOWS
			PWSTR P = nullptr;
			if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Videos, 0, nullptr, &P)) && P) V = P;
			if (P) CoTaskMemFree(P);
#endif
			return FPaths::ConvertRelativePathToFull(V.IsEmpty() ? FPaths::ProjectSavedDir() / TEXT("Videos") : V / TEXT("claude_ue5"));
		}
		/** the game's window and what part of it its viewport takes (in the editor: a part; never more than the game's own) */
		bool Aim()
		{
			UGameViewportClient* Vc = Client();
			const TSharedPtr<SViewport> V = Vc ? Vc->GetGameViewportWidget() : nullptr;
			const TSharedPtr<SWindow> Wn = V ? FSlateApplication::Get().FindWidgetWindow(V.ToSharedRef()) : nullptr;
			if (!Wn) return false;
			const FGeometry G = V->GetTickSpaceGeometry(); const FSlateRect Cl = Wn->GetClientRectInScreen();
			const FVector2D Sz(Cl.GetSize()), O(Cl.Left, Cl.Top), A = (FVector2D(G.GetAbsolutePosition()) - O) / Sz, B = A + FVector2D(G.GetAbsoluteSize()) / Sz;
			if (Sz.X < 64 || Sz.Y < 64 || G.GetAbsoluteSize().X < 64) return false;
			FBox2D U(FVector2D(FMath::Clamp(A.X, 0.0, 1.0), FMath::Clamp(A.Y, 0.0, 1.0)), FVector2D(FMath::Clamp(B.X, 0.0, 1.0), FMath::Clamp(B.Y, 0.0, 1.0)));
			if (U.Min.X < 0.002 && U.Min.Y < 0.002 && U.Max.X > 0.998 && U.Max.Y > 0.998) U = FBox2D(FVector2D(0, 0), FVector2D(1, 1));
			ViewUv = U; ViewSize = FVector2D(G.GetAbsoluteSize()); ViewWindow = Wn;
			// (a full-screen game drawn at another size than the window's: the back buffer's own size counts)
			if (Vc->Viewport) { const FIntPoint P = Vc->Viewport->GetSizeXY(); if (P.X > 0 && P.Y > 0) ViewSize = FVector2D(P); }
			return true;
		}
		FBox2D ViewUv = FBox2D(ForceInit); FVector2D ViewSize = FVector2D::ZeroVector; TWeakPtr<SWindow> ViewWindow;
		void Hear(FAudioDevice* D)
		{
			if (Heard.IsValid() && Heard.GetAudioDevice() == D) return;
			if (Heard.IsValid()) Heard->UnregisterSubmixBufferListener(StaticCastSharedRef<ISubmixBufferListener>(Rec.ToSharedRef()), Heard->GetMainSubmixObject());
			Heard.Reset();
			if (D && FAudioDeviceManager::Get()) { Heard = FAudioDeviceManager::Get()->GetAudioDevice(D->DeviceID); if (Heard.IsValid()) Heard->RegisterSubmixBufferListener(StaticCastSharedRef<ISubmixBufferListener>(Rec.ToSharedRef()), Heard->GetMainSubmixObject()); }
		}
		void HearWorld() { UWorld* Wd = Owner.IsValid() ? Owner->GetWorld() : nullptr; if (Wd) if (FAudioDeviceHandle H = Wd->GetAudioDevice(); H.IsValid()) Hear(H.GetAudioDevice()); }
		void Open()
		{
			StartAt = 0.0;
			if (!Aim()) { Fail(TEXT("no game window to record")); return; }
			Rec = MakeShared<FRDRecording33, ESPMode::ThreadSafe>();
			const double Lines = FMath::Clamp((double)CVarRDRecordLines33.GetValueOnGameThread(), 240.0, 2160.0), K = FMath::Min(1.0, Lines / ViewSize.Y);
			Rec->W = FMath::Max(64, FMath::RoundToInt32(ViewSize.X * K * 0.5) * 2); Rec->H = FMath::Max(64, FMath::RoundToInt32(ViewSize.Y * K * 0.5) * 2);
			Rec->Fps = FMath::Clamp(CVarRDRecordFps33.GetValueOnGameThread(), 10, 120);
			Rec->Bits = (int32)FMath::Clamp(24e6 * (double)Rec->W * Rec->H / (2560.0 * 1440.0), 6e6, 50e6);
			Rec->Path = Dir / FDateTime::Now().ToString(TEXT("%Y-%m-%d_%H-%M-%S")) + TEXT(".mp4"); FPaths::MakePlatformFilename(Rec->Path);
			Rec->Uv = ViewUv; Rec->Window.store(ViewWindow.Pin().Get());
			Rec->Renderer = &FModuleManager::GetModuleChecked<IRendererModule>(TEXT("Renderer"));
			bStopping = false; RoomAt = FPlatformTime::Seconds() + 2.0;
			Thread = FRunnableThread::Create(Rec.Get(), TEXT("RDRecord33"), 0, TPri_AboveNormal);
			Present = FSlateApplication::Get().GetRenderer()->OnBackBufferReadyToPresent().AddThreadSafeSP(Rec.ToSharedRef(), &FRDRecording33::OnPresent);
			Rec->bTaking.store(true);
			HearWorld();
			UE_LOG(LogRDList33c, Log, TEXT("RDRECORD33 start %dx%d at %d a second, %d kbit/s: %s"), Rec->W, Rec->H, Rec->Fps, Rec->Bits / 1000, *Rec->Path);
		}
		void Work(bool bWait)
		{
			if (!Rec || !bStopping) return;
			if (!Rec->SlotsFree())
			{
				// (the frames the GPU still has, handed on)
				ENQUEUE_RENDER_COMMAND(RDRecord33Pump)([R = Rec, bWait](FRHICommandListImmediate&) { R->Pump(bWait); });
				if (bWait) FlushRenderingCommands();
				return;
			}
			Rec->bFinish.store(true); Rec->Wake->Trigger();
			if (!Rec->bClosed.load()) return;
			if (Thread) { Thread->WaitForCompletion(); delete Thread; Thread = nullptr; }
			if (FSlateApplication::IsInitialized()) FSlateApplication::Get().GetRenderer()->OnBackBufferReadyToPresent().Remove(Present);
			ENQUEUE_RENDER_COMMAND(RDRecord33Drop)([R = Rec](FRHICommandListImmediate&) { R->DropSurfaces(); });
			LastFile = Rec->Path; LastFrames = Rec->Written.load(); LastDropped = Rec->Dropped.load(); LastSeconds = Rec->Seconds.load(); LastSound = Rec->SoundSeconds.load(); LastSilence = Rec->SilenceSeconds.load();
			LastSize = FIntPoint(Rec->W, Rec->H); bLastHw = Rec->bHardware.load(); LastPeak = Rec->Peak.load();
			if (Rec->bFailed.load()) Fail(Rec->Error);
			else if (LastError.IsEmpty()) Say(TEXT("Saved: ") + LastFile, 6.0);
			UE_LOG(LogRDList33c, Log, TEXT("RDRECORD33 end %s: %d frames, %d left out, %.2f s, sound %.2f s (%.2f s of it filled), %s encoder, peak %.3f%s%s"), *LastFile, LastFrames, LastDropped, LastSeconds, LastSound, LastSilence, bLastHw ? TEXT("the card's or Windows'") : TEXT("Windows' own"), LastPeak, Rec->bFailed.load() ? TEXT(", FAILED: ") : TEXT(""), Rec->bFailed.load() ? *Rec->Error : TEXT(""));
			Rec.Reset(); bStopping = false;
		}
		bool Tick(float)
		{
			const double Now = FPlatformTime::Seconds();
			if (StartAt > 0.0 && Now >= StartAt) Open();
			if (Rec && !bStopping)
			{
				// (its window and its audio device looked at again: a level's change, another display mode)
				if (Aim()) { Rec->Window.store(ViewWindow.Pin().Get()); FScopeLock Lk(&Rec->UvLock); Rec->Uv = ViewUv; }
				HearWorld();
				if (Rec->bFailed.load()) Stop();
				else if (Now >= RoomAt) { RoomAt = Now + 2.0; if (Room() < 2048.0) { Stop(); LastError = TEXT("less than 2 GB free on the disk"); Say(TEXT("Recording stopped: less than 2 GB free on the disk"), 8.0); } }
			}
			Work(false);
			Show();
			TestRun(Now);
			return true;
		}
		// (-RDRecordTest=<after s>x<for s>: the package's run of it (package_mistward.ps1's record): started and stopped by itself, over whatever
		// levels she goes through meanwhile, and "record|<frames>|<left out>|<s>|<sound s>|<w>x<h>|<the card's>|<peak>|<levels>|<error>|<file>"
		// written beside the file)
		void TestRun(double Now)
		{
			static FString Want; static int32 Stage = -1; static double T0 = 0.0, From = 0.0, For = 0.0; static TSet<FString> Seen;
			if (Stage == -1)
			{
				Stage = 9; FString A, B;
				if (FParse::Value(FCommandLine::Get(), TEXT("RDRecordTest="), Want) && Want.Split(TEXT("x"), &A, &B)) { From = FCString::Atod(*A); For = FCString::Atod(*B); T0 = Now; Stage = 0; FApp::SetUnfocusedVolumeMultiplier(1.f); }          // (the engine mutes a game without the focus, and the package's run is drawn offscreen)
			}
			if (Stage == 9) return;
			if (Stage == 0 && Now - T0 >= From) { Start(); T0 = Now; Stage = 1; }
			else if (Stage == 1)
			{
				if (Rec) if (const UWorld* Wd = Owner.IsValid() ? Owner->GetWorld() : nullptr) Seen.Add(Wd->GetMapName());
				if (Now - T0 >= For) { Stop(); Stage = 2; }
			}
			else if (Stage == 2 && !Rec)
			{
				Stage = 9;
				FFileHelper::SaveStringToFile(FString::Printf(TEXT("record|%d|%d|%.2f|%.2f|%dx%d|%d|%.4f|%s|%s|%s"), LastFrames, LastDropped, LastSeconds, LastSound, LastSize.X, LastSize.Y, bLastHw ? 1 : 0, LastPeak,
					*FString::Join(Seen.Array(), TEXT("+")), *LastError, *LastFile), *(Dir / TEXT("record_test.txt")));
			}
		}
		void Show()
		{
			UGameViewportClient* Vc = Client();
			if (!Vc) return;
			static const bool bNever = FParse::Param(FCommandLine::Get(), TEXT("RDNoCover")) || FParse::Param(FCommandLine::Get(), TEXT("RDReel15")) || FParse::Param(FCommandLine::Get(), TEXT("RDReel16")) || FParse::Param(FCommandLine::Get(), TEXT("RDShow7"));
			if (!Plate)
			{
				static const FSlateRoundedBoxBrush Dot(FLinearColor::White, 6.f), Back(FLinearColor::White, 5.f);
				TWeakPtr<FRDRecorder33> Me = AsShared();
				SAssignNew(Plate, SOverlay).Visibility(EVisibility::SelfHitTestInvisible)
				+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(FMargin(0.f, 14.f, 330.f, 0.f))          // (left of the minimap)
				[
					SAssignNew(Inner, SBorder).BorderImage(&Back).BorderBackgroundColor(FLinearColor(0.02f, 0.02f, 0.03f, 0.62f)).Padding(FMargin(9.f, 5.f)).Cursor(EMouseCursor::Hand)
					.Visibility_Lambda([Me] { const TSharedPtr<FRDRecorder33> R = Me.Pin(); return R && R->PlateWanted() ? EVisibility::Visible : EVisibility::Collapsed; })
					.OnMouseButtonDown_Lambda([Me](const FGeometry&, const FPointerEvent& E) { if (E.GetEffectingButton() != EKeys::LeftMouseButton) return FReply::Unhandled(); if (const TSharedPtr<FRDRecorder33> R = Me.Pin()) R->Toggle(); return FReply::Handled(); })
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0.f, 0.f, 7.f, 0.f)) [ SNew(SBox).WidthOverride(12.f).HeightOverride(12.f) [ SNew(SImage).Image(&Dot).ColorAndOpacity(FLinearColor(0.86f, 0.05f, 0.04f)) ] ]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center) [ SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold", 10)).ColorAndOpacity(FLinearColor(0.93f, 0.89f, 0.8f))
							.Text_Lambda([Me] { const TSharedPtr<FRDRecorder33> R = Me.Pin(); return FText::FromString(R ? R->PlateWords() : FString()); }) ]
					]
				];
			}
			if (bNever) return;
			if (!Plate->IsParentValid()) Vc->AddViewportWidgetContent(Plate.ToSharedRef(), 5000);          // (a level's change takes the viewport's widgets away)
		}
	public:
		bool PlateWanted() const
		{
			if (Rec && !bStopping) return false;                       // (nothing of it in the video)
			if (FPlatformTime::Seconds() < SaidUntil && !Said.IsEmpty()) return true;
			return bButton && StartAt <= 0.0 && !Rec;
		}
		FString PlateWords() const { return FPlatformTime::Seconds() < SaidUntil && !Said.IsEmpty() ? Said : FString(TEXT("F9  Record")); }
	};

	void RDL33cCommand(const TArray<FString>& Args, UWorld*, FOutputDevice& Ar)
	{
		const TSharedPtr<FRDRecorder33>& R = FRDRecorder33::The();
		if (!R) { Ar.Log(TEXT("rd.Record: no game runs")); return; }
		const FString A = Args.Num() > 0 ? Args[0].ToLower() : FString();
		if (A == TEXT("start")) R->Start(); else if (A == TEXT("stop")) R->Stop(); else R->Toggle();
		Ar.Logf(TEXT("rd.Record: %s%s"), *R->State(), R->LastError.IsEmpty() ? TEXT("") : *(TEXT(" (") + R->LastError + TEXT(")")));
	}
	void RDL33cButton(const TArray<FString>& Args, UWorld*, FOutputDevice& Ar)
	{
		const TSharedPtr<FRDRecorder33>& R = FRDRecorder33::The();
		if (!R) return;
		if (Args.Num() > 0) R->ShowButton(FCString::Atoi(*Args[0]) != 0);
		Ar.Logf(TEXT("rd.RecordButton: %s (F9 records either way)"), R->ButtonShown() ? TEXT("1, shown") : TEXT("0, hidden"));
	}
	FAutoConsoleCommandWithWorldArgsAndOutputDevice GRDRecord33(TEXT("rd.Record"), TEXT("The game records itself, picture and sound, into Videos\\claude_ue5: rd.Record [start|stop] (none: the other of the two); F9 does the same"),
		FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateStatic(&RDL33cCommand));
	FAutoConsoleCommandWithWorldArgsAndOutputDevice GRDRecordButton33(TEXT("rd.RecordButton"), TEXT("The record button on the screen shown (1) or hidden (0), kept; F9 records either way"),
		FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateStatic(&RDL33cButton));
}

void URDGameInstance::BeginRecorder33()
{
	if (IsRunningDedicatedServer() || IsRunningCommandlet() || !FApp::CanEverRender()) return;
	TSharedPtr<FRDRecorder33>& R = FRDRecorder33::The();
	if (R) R->End();
	R = MakeShared<FRDRecorder33>(); R->Begin(this);
}

void URDGameInstance::Shutdown()
{
	TSharedPtr<FRDRecorder33>& R = FRDRecorder33::The();
	if (R && R->Owner.Get() == this) { R->End(); R.Reset(); }
	Super::Shutdown();
}

bool ARDDungeonGenerator::IsRecording33() { return FRDRecorder33::The() && FRDRecorder33::The()->IsOn(); }
void ARDDungeonGenerator::ToggleRecording33() { if (FRDRecorder33::The()) FRDRecorder33::The()->Toggle(); }
bool ARDDungeonGenerator::RecordButton33() { return FRDRecorder33::The() && FRDRecorder33::The()->ButtonShown(); }
void ARDDungeonGenerator::ShowRecordButton33(bool bShow) { if (FRDRecorder33::The()) FRDRecorder33::The()->ShowButton(bShow); }

void ARDDungeonGenerator::SetRecordFolder33(const FString& Folder) { if (FRDRecorder33::The()) FRDRecorder33::The()->DirWanted = Folder; }

FString ARDDungeonGenerator::GetRecorder33() const
{
	const TSharedPtr<FRDRecorder33>& R = FRDRecorder33::The();
	if (!R) return FString();
	const FRDRecording33* N = R->Now();
	const FBox2D B = R->PlateBox();
	return FString::Printf(TEXT("%s|%s|%d|%d|%.3f|%.3f|%.3f|%d|%d|%d|%.4f|%s|%d|%.0f|%.0f|%.0f|%.0f"), *R->State(), N ? *N->Path : *R->LastFile, N ? N->Written.load() : R->LastFrames, N ? N->Dropped.load() : R->LastDropped,
		N ? N->Seconds.load() : R->LastSeconds, N ? N->SoundSeconds.load() : R->LastSound, N ? N->SilenceSeconds.load() : R->LastSilence, N ? N->W : R->LastSize.X, N ? N->H : R->LastSize.Y, (N ? N->bHardware.load() : R->bLastHw) ? 1 : 0,
		N ? N->Peak.load() : R->LastPeak, *R->LastError.Replace(TEXT("|"), TEXT("/")), R->ButtonShown() ? 1 : 0, B.bIsValid ? B.Min.X : 0.0, B.bIsValid ? B.Min.Y : 0.0, B.bIsValid ? B.Max.X : 0.0, B.bIsValid ? B.Max.Y : 0.0);
}
