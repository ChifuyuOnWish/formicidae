#pragma once

#include "CoreMinimal.h"
#include "ColonyParams.generated.h"

USTRUCT()
struct FColonyNewGameParams
{
    GENERATED_BODY()

    UPROPERTY()
    int32 FoodSources = 8;

    UPROPERTY()
    int32 FoodAmount = 60;

    UPROPERTY()
    float RespawnSeconds = 2.f;

    UPROPERTY()
    int32 StartingAnts = 25;
};
