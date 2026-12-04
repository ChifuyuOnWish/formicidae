#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "ColonySettings.generated.h"

UCLASS(config = Game, defaultconfig)
class FORMICIDAE_API UColonySettings : public UDeveloperSettings
{
    GENERATED_BODY()

public:
    UColonySettings();

    UPROPERTY(config, EditAnywhere, Category = "Nursery")
    int32 SpawnThresholdFood = 250;

    UPROPERTY(config, EditAnywhere, Category = "Nursery")
    int32 FoodPerAnt = 50;

    UPROPERTY(config, EditAnywhere, Category = "Nursery")
    float BroodSeconds = 5.f;

    UPROPERTY(config, EditAnywhere, Category = "Nursery")
    int32 MaxBrood = 5;

    UPROPERTY(config, EditAnywhere, Category = "Nursery")
    int32 MaxAnts = 200;
};
