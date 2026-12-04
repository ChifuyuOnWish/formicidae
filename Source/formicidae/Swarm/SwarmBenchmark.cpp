#include "SwarmBenchmark.h"
#include "SwarmScene.h"
#include "Pheromone/PheromoneManager.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

DEFINE_LOG_CATEGORY_STATIC(LogSwarmBench, Log, All);

namespace
{
    int32 ReadCVar(const TCHAR* Name, int32 Fallback)
    {
        const IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(Name);
        return Variable ? Variable->GetInt() : Fallback;
    }

    void WriteCVar(const TCHAR* Name, int32 Value)
    {
        if (IConsoleVariable* Variable = IConsoleManager::Get().FindConsoleVariable(Name))
        {
            Variable->Set(Value, ECVF_SetByCode);
        }
    }

    FString RowText(const FSwarmResult& Row)
    {
        const double Fps = Row.AvgFrameMs > KINDA_SMALL_NUMBER ? 1000.0 / Row.AvgFrameMs : 0.0;
        return FString::Printf(
            TEXT("%4d ants | grid %-3s | %6.1f fps | frame %6.2f ms (p95 %6.2f) | deposits %6.0f | query %6.2f ms (%6.0f calls) | deposit %5.2f ms | tick %5.2f ms"),
            Row.AntCount, Row.bGrid ? TEXT("ON") : TEXT("OFF"), Fps, Row.AvgFrameMs, Row.P95FrameMs,
            Row.AvgDeposits, Row.AvgQueryMs, Row.AvgQueryCalls, Row.AvgDepositMs, Row.AvgTickMs);
    }
}

bool USwarmBenchmark::ShouldCreateSubsystem(UObject* Outer) const
{
    if (!Super::ShouldCreateSubsystem(Outer))
    {
        return false;
    }
    const UWorld* World = Cast<UWorld>(Outer);
    return World && World->IsGameWorld();
}

TStatId USwarmBenchmark::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(USwarmBenchmark, STATGROUP_Tickables);
}

bool USwarmBenchmark::Start(const TArray<int32>& AntCounts)
{
    if (IsRunning() || AntCounts.IsEmpty() || !GetWorld())
    {
        return false;
    }

    Queue.Reset();
    Results.Reset();
    for (const int32 Count : AntCounts)
    {
        Queue.Add(FSwarmRun{Count, false});
        Queue.Add(FSwarmRun{Count, true});
    }

    SavedMaxFps = ReadCVar(TEXT("t.MaxFPS"), 0);
    SavedVSync = ReadCVar(TEXT("r.VSync"), 0);
    SavedGrid = ReadCVar(TEXT("pheromone.grid"), 1);
    WriteCVar(TEXT("t.MaxFPS"), 0);
    WriteCVar(TEXT("r.VSync"), 0);
    if (GEngine)
    {
        bSavedSmooth = GEngine->bSmoothFrameRate;
        GEngine->bSmoothFrameRate = false;
    }

    RunIndex = 0;
    UE_LOG(LogSwarmBench, Log, TEXT("Swarm benchmark started: %d runs, about %.0f seconds."),
        Queue.Num(), Queue.Num() * (WarmupSeconds + MeasureSeconds));
    BeginRun();
    return true;
}

void USwarmBenchmark::BeginRun()
{
    const FSwarmRun& Run = Queue[RunIndex];
    WriteCVar(TEXT("pheromone.grid"), Run.bGrid ? 1 : 0);
    SwarmScene::Build(GetWorld(), Run.AntCount, 8, true, true);

    Phase = ESwarmPhase::Warmup;
    PhaseTime = 0.f;
    FrameMs.Reset();
    SumDeposits = 0.0;
    SumQueryMs = 0.0;
    SumQueryCalls = 0.0;
    SumDepositMs = 0.0;
    SumTickMs = 0.0;

    UE_LOG(LogSwarmBench, Log, TEXT("Run %d of %d: %d ants, grid %s."),
        RunIndex + 1, Queue.Num(), Run.AntCount, Run.bGrid ? TEXT("ON") : TEXT("OFF"));
}

void USwarmBenchmark::Tick(float DeltaTime)
{
    if (Phase == ESwarmPhase::Idle)
    {
        return;
    }

    PhaseTime += DeltaTime;

    if (Phase == ESwarmPhase::Warmup)
    {
        if (PhaseTime >= WarmupSeconds)
        {
            Phase = ESwarmPhase::Measure;
            PhaseTime = 0.f;
        }
        return;
    }

    FrameMs.Add(DeltaTime * 1000.f);

    if (const UPheromoneManager* Manager = GetWorld()->GetSubsystem<UPheromoneManager>())
    {
        const FPheromoneFrameStats& Stats = Manager->GetFrameStats();
        SumDeposits += Manager->Count();
        SumQueryMs += Stats.QueryMs;
        SumQueryCalls += Stats.QueryCalls;
        SumDepositMs += Stats.DepositMs;
        SumTickMs += Stats.TickMs;
    }

    if (PhaseTime >= MeasureSeconds)
    {
        FinishRun();
    }
}

void USwarmBenchmark::FinishRun()
{
    const FSwarmRun& Run = Queue[RunIndex];
    const int32 Frames = FrameMs.Num();

    FSwarmResult Result;
    Result.AntCount = Run.AntCount;
    Result.bGrid = Run.bGrid;
    Result.Frames = Frames;

    if (Frames > 0)
    {
        double SumFrame = 0.0;
        for (const float Value : FrameMs)
        {
            SumFrame += Value;
        }

        TArray<float> Sorted = FrameMs;
        Sorted.Sort();
        const int32 P95Index = FMath::Min(Frames - 1, FMath::FloorToInt(Frames * 0.95f));

        Result.AvgFrameMs = SumFrame / Frames;
        Result.P95FrameMs = Sorted[P95Index];
        Result.AvgDeposits = SumDeposits / Frames;
        Result.AvgQueryMs = SumQueryMs / Frames;
        Result.AvgQueryCalls = SumQueryCalls / Frames;
        Result.AvgDepositMs = SumDepositMs / Frames;
        Result.AvgTickMs = SumTickMs / Frames;
    }

    Results.Add(Result);
    UE_LOG(LogSwarmBench, Log, TEXT("%s"), *RowText(Result));

    SwarmScene::Teardown(GetWorld());

    ++RunIndex;
    if (RunIndex < Queue.Num())
    {
        BeginRun();
    }
    else
    {
        Finish();
    }
}

void USwarmBenchmark::Finish()
{
    Phase = ESwarmPhase::Idle;

    WriteCVar(TEXT("t.MaxFPS"), SavedMaxFps);
    WriteCVar(TEXT("r.VSync"), SavedVSync);
    WriteCVar(TEXT("pheromone.grid"), SavedGrid);
    if (GEngine)
    {
        GEngine->bSmoothFrameRate = bSavedSmooth;
    }

    Report();
}

void USwarmBenchmark::Report() const
{
    UE_LOG(LogSwarmBench, Log, TEXT("---- Swarm benchmark results ----"));

    FString Csv = TEXT("ants,grid,frames,avg_fps,avg_frame_ms,p95_frame_ms,avg_deposits,avg_query_ms,avg_query_calls,avg_deposit_ms,avg_tick_ms\n");
    int32 MessageKey = 6000;

    for (int32 Index = 0; Index < Results.Num(); ++Index)
    {
        const FSwarmResult& Row = Results[Index];
        const double Fps = Row.AvgFrameMs > KINDA_SMALL_NUMBER ? 1000.0 / Row.AvgFrameMs : 0.0;

        Csv += FString::Printf(TEXT("%d,%d,%d,%.2f,%.3f,%.3f,%.1f,%.4f,%.1f,%.4f,%.4f\n"),
            Row.AntCount, Row.bGrid ? 1 : 0, Row.Frames, Fps, Row.AvgFrameMs, Row.P95FrameMs,
            Row.AvgDeposits, Row.AvgQueryMs, Row.AvgQueryCalls, Row.AvgDepositMs, Row.AvgTickMs);

        UE_LOG(LogSwarmBench, Log, TEXT("%s"), *RowText(Row));
#if !UE_BUILD_SHIPPING
        if (GEngine)
        {
            GEngine->AddOnScreenDebugMessage(MessageKey++, 120.f, Row.bGrid ? FColor::Green : FColor::Orange, RowText(Row));
        }
#endif

        const bool bPairEnd = Row.bGrid && Index > 0 && !Results[Index - 1].bGrid
            && Results[Index - 1].AntCount == Row.AntCount;
        if (bPairEnd && Row.AvgQueryMs > KINDA_SMALL_NUMBER)
        {
            const FString Speedup = FString::Printf(TEXT("%4d ants: grid makes queries %.1fx faster (%.2f ms to %.2f ms per frame)"),
                Row.AntCount, Results[Index - 1].AvgQueryMs / Row.AvgQueryMs,
                Results[Index - 1].AvgQueryMs, Row.AvgQueryMs);
            UE_LOG(LogSwarmBench, Log, TEXT("%s"), *Speedup);
#if !UE_BUILD_SHIPPING
            if (GEngine)
            {
                GEngine->AddOnScreenDebugMessage(MessageKey++, 120.f, FColor::Yellow, Speedup);
            }
#endif
        }
    }

    const FString Directory = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("Benchmarks"));
    IFileManager::Get().MakeDirectory(*Directory, true);
    const FString Path = FPaths::Combine(Directory,
        FString::Printf(TEXT("swarm-%s.csv"), *FDateTime::Now().ToString(TEXT("%Y%m%d-%H%M%S"))));

    if (FFileHelper::SaveStringToFile(Csv, *Path))
    {
        UE_LOG(LogSwarmBench, Log, TEXT("Results saved to %s"), *Path);
    }
    else
    {
        UE_LOG(LogSwarmBench, Warning, TEXT("Could not save the results to %s"), *Path);
    }
}
