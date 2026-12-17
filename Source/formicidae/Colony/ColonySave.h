#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "ColonyParams.h"
#include "ColonySave.generated.h"

UCLASS()
class FORMICIDAE_API UColonySave : public USaveGame
{
    GENERATED_BODY()

public:
    UPROPERTY()
    FColonyNewGameParams Params;

    UPROPERTY()
    int32 Food = 0;

    UPROPERTY()
    int32 AntsBorn = 0;

    UPROPERTY()
    int32 AntsAlive = 0;

    UPROPERTY()
    TArray<float> Brood;

    UPROPERTY()
    TArray<uint8> Rooms;

    UPROPERTY()
    TArray<FVector> AntLocations;

    UPROPERTY()
    TArray<FVector> AntHeadings;

    UPROPERTY()
    TArray<uint8> AntStates;

    UPROPERTY()
    TArray<int32> AntCarried;

    UPROPERTY()
    TArray<FVector> FoodLocations;

    UPROPERTY()
    TArray<int32> FoodAmounts;
};
