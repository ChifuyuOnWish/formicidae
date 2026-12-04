#include "SwarmScene.h"
#include "Ant/AntAgent.h"
#include "Ant/AntHome.h"
#include "Ant/FoodSource.h"
#include "Pheromone/PheromoneManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"

void SwarmScene::Teardown(UWorld* World)
{
    if (!World)
    {
        return;
    }

    for (TActorIterator<AAntAgent> It(World); It; ++It)
    {
        It->Destroy();
    }
    for (TActorIterator<AFoodSource> It(World); It; ++It)
    {
        It->Destroy();
    }
    for (TActorIterator<AAntHome> It(World); It; ++It)
    {
        It->Destroy();
    }

#if !UE_BUILD_SHIPPING
    if (UPheromoneManager* Manager = World->GetSubsystem<UPheromoneManager>())
    {
        Manager->Clear();
    }
#endif
}

bool SwarmScene::Build(UWorld* World, int32 AntCount, int32 FoodCount, bool bEndlessFood, bool bDepositWhileExploring)
{
    if (!World)
    {
        return false;
    }

    Teardown(World);

    AAntHome* Home = World->SpawnActor<AAntHome>(AAntHome::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
    if (!Home)
    {
        return false;
    }

    const int32 Sources = FMath::Max(FoodCount, 1);
    const float AngleStep = 360.f / Sources;
    for (int32 Index = 0; Index < Sources; ++Index)
    {
        const float Angle = FMath::DegreesToRadians(AngleStep * Index);
        const float Radius = 600.f + 150.f * (Index % 3);
        const FTransform Transform(FRotator::ZeroRotator,
            FVector(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius, 0.f));

        AFoodSource* Food = World->SpawnActorDeferred<AFoodSource>(AFoodSource::StaticClass(), Transform);
        if (Food)
        {
            if (bEndlessFood)
            {
                Food->MaxAmount = 1000000;
            }
            Food->FinishSpawning(Transform);
        }
    }

    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    for (int32 Index = 0; Index < AntCount; ++Index)
    {
        AAntAgent* Ant = World->SpawnActor<AAntAgent>(AAntAgent::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
        if (Ant)
        {
            Ant->bDepositWhileExploring = bDepositWhileExploring;
        }
    }

    return true;
}
