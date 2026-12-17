#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "SwarmBenchmark.generated.h"

struct FSwarmRun
{
    int32 AntCount = 0;
    bool bGrid = true;
};

struct FSwarmResult
{
    int32 AntCount = 0;
    bool bGrid = true;
    int32 Frames = 0;
    double AvgFrameMs = 0.0;
    double P95FrameMs = 0.0;
    double AvgDeposits = 0.0;
    double AvgQueryMs = 0.0;
    double AvgQueryCalls = 0.0;
    double AvgDepositMs = 0.0;
    double AvgTickMs = 0.0;
};

enum class ESwarmPhase : uint8
{
    Idle,
    Warmup,
    Measure
};

UCLASS()
class FORMICIDAE_API USwarmBenchmark : public UTickableWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual void Tick(float DeltaTime) override;
    virtual TStatId GetStatId() const override;

    bool Start(const TArray<int32>& AntCounts);
    bool IsRunning() const { return Phase != ESwarmPhase::Idle; }

private:
    void BeginRun();
    void FinishRun();
    void Finish();
    void Report() const;

    TArray<FSwarmRun> Queue;
    TArray<FSwarmResult> Results;
    int32 RunIndex = 0;
    ESwarmPhase Phase = ESwarmPhase::Idle;
    float PhaseTime = 0.f;

    TArray<float> FrameMs;
    double SumDeposits = 0.0;
    double SumQueryMs = 0.0;
    double SumQueryCalls = 0.0;
    double SumDepositMs = 0.0;
    double SumTickMs = 0.0;

    int32 SavedMaxFps = 0;
    int32 SavedVSync = 0;
    int32 SavedGrid = 1;
    bool bSavedSmooth = false;

    static constexpr float WarmupSeconds = 3.f;
    static constexpr float MeasureSeconds = 10.f;
};
