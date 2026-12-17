#pragma once

#include "CoreMinimal.h"
#include "Stats/Stats.h"

DECLARE_STATS_GROUP(TEXT("Formicidae"), STATGROUP_Formicidae, STATCAT_Advanced);

DECLARE_CYCLE_STAT_EXTERN(TEXT("Pheromone Query"), STAT_PheromoneQuery, STATGROUP_Formicidae, FORMICIDAE_API);
DECLARE_CYCLE_STAT_EXTERN(TEXT("Pheromone Deposit"), STAT_PheromoneDeposit, STATGROUP_Formicidae, FORMICIDAE_API);
DECLARE_CYCLE_STAT_EXTERN(TEXT("Pheromone Tick"), STAT_PheromoneTick, STATGROUP_Formicidae, FORMICIDAE_API);
DECLARE_DWORD_ACCUMULATOR_STAT_EXTERN(TEXT("Deposit Count"), STAT_DepositCount, STATGROUP_Formicidae, FORMICIDAE_API);

struct FPheromoneFrameStats
{
    double QueryMs = 0.0;
    int32 QueryCalls = 0;
    double DepositMs = 0.0;
    int32 DepositCalls = 0;
    double TickMs = 0.0;
};
