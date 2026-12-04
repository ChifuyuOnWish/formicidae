#pragma once

#include "CoreMinimal.h"

class UWorld;

namespace SwarmScene
{
    void Teardown(UWorld* World);
    bool Build(UWorld* World, int32 AntCount, int32 FoodCount, bool bEndlessFood, bool bDepositWhileExploring);
}
