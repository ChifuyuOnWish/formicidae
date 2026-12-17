#include "CoreMinimal.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Misc/DefaultValueHelper.h"
#include "SwarmBenchmark.h"
#include "SwarmScene.h"

#if !UE_BUILD_SHIPPING

DEFINE_LOG_CATEGORY_STATIC(LogSwarmConsole, Log, All);

static void SwarmSpawn(const TArray<FString>& Args, UWorld* World)
{
    int32 AntCount = 200;
    int32 FoodCount = 5;

    const bool bArgsValid =
        Args.Num() <= 2
        && (Args.Num() < 1 || FDefaultValueHelper::ParseInt(Args[0], AntCount))
        && (Args.Num() < 2 || FDefaultValueHelper::ParseInt(Args[1], FoodCount));

    if (!bArgsValid || AntCount < 0 || AntCount > 5000 || FoodCount < 1)
    {
        UE_LOG(LogSwarmConsole, Warning, TEXT("Usage: swarm.spawn [antCount up to 5000] [foodCount]"));
        return;
    }

    if (!SwarmScene::Build(World, AntCount, FoodCount, true, false))
    {
        UE_LOG(LogSwarmConsole, Warning, TEXT("Could not build the scene. Is the game running?"));
        return;
    }

    UE_LOG(LogSwarmConsole, Log, TEXT("Swarm ready: %d ants, %d endless food sources."), AntCount, FoodCount);
}

static void SwarmClear(const TArray<FString>&, UWorld* World)
{
    SwarmScene::Teardown(World);
    UE_LOG(LogSwarmConsole, Log, TEXT("Swarm cleared."));
}

static void SwarmSuite(const TArray<FString>& Args, UWorld* World)
{
    TArray<int32> Counts;
    for (const FString& Arg : Args)
    {
        int32 Value = 0;
        if (!FDefaultValueHelper::ParseInt(Arg, Value) || Value < 1 || Value > 5000)
        {
            UE_LOG(LogSwarmConsole, Warning, TEXT("Usage: swarm.suite [antCount ...], each between 1 and 5000"));
            return;
        }
        Counts.Add(Value);
    }

    if (Counts.IsEmpty())
    {
        Counts = {100, 200, 400};
    }

    USwarmBenchmark* Benchmark = World ? World->GetSubsystem<USwarmBenchmark>() : nullptr;
    if (!Benchmark)
    {
        UE_LOG(LogSwarmConsole, Warning, TEXT("No benchmark available. Is the game running?"));
        return;
    }

    if (!Benchmark->Start(Counts))
    {
        UE_LOG(LogSwarmConsole, Warning, TEXT("A benchmark is already running."));
    }
}

static FAutoConsoleCommandWithWorldAndArgs SwarmSpawnCommand(
    TEXT("swarm.spawn"),
    TEXT("Builds a home, endless food sources and a swarm of ants right away."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SwarmSpawn));

static FAutoConsoleCommandWithWorldAndArgs SwarmClearCommand(
    TEXT("swarm.clear"),
    TEXT("Removes the home, the food sources, the ants and all deposits."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SwarmClear));

static FAutoConsoleCommandWithWorldAndArgs SwarmSuiteCommand(
    TEXT("swarm.suite"),
    TEXT("Measures the swarm with the grid off and on for each ant count. Defaults to 100 200 400."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SwarmSuite));

#endif
