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
    int32 FoodPerAnt = 50;

    UPROPERTY(config, EditAnywhere, Category = "Nursery")
    float BroodSeconds = 5.f;

    // Brood capacity of ONE nursery. Total capacity = MaxBrood * number of nurseries.
    UPROPERTY(config, EditAnywhere, Category = "Nursery")
    int32 MaxBrood = 5;

    UPROPERTY(config, EditAnywhere, Category = "Rooms")
    int32 NurseryCost = 100;

    UPROPERTY(config, EditAnywhere, Category = "Rooms")
    int32 MaxNurseries = 4;

    UPROPERTY(config, EditAnywhere, Category = "Nursery")
    int32 MaxAnts = 200;

    UPROPERTY(config, EditAnywhere, Category = "Start")
    int32 StartingAnts = 25;

    UPROPERTY(config, EditAnywhere, Category = "Start")
    int32 FoodSourceTarget = 8;

    UPROPERTY(config, EditAnywhere, Category = "Start")
    int32 FoodSourceAmount = 60;

    UPROPERTY(config, EditAnywhere, Category = "Start")
    float FoodMinDistance = 500.f;

    UPROPERTY(config, EditAnywhere, Category = "Start")
    float FoodMaxDistance = 1500.f;

    UPROPERTY(config, EditAnywhere, Category = "Start")
    float FoodMinSeparation = 400.f;
};
