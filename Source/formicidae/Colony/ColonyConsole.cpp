#include "CoreMinimal.h"
#include "ColonyManager.h"
#include "ColonyViewSwitcher.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Misc/DefaultValueHelper.h"

#if !UE_BUILD_SHIPPING

DEFINE_LOG_CATEGORY_STATIC(LogColonyConsole, Log, All);

static void ColonyView(const TArray<FString>&, UWorld* World)
{
    UColonyViewSwitcher* Switcher = World ? World->GetSubsystem<UColonyViewSwitcher>() : nullptr;
    if (!Switcher)
    {
        UE_LOG(LogColonyConsole, Warning, TEXT("No view switcher. Is the game running?"));
        return;
    }
    Switcher->ToggleView();
}

static void ColonyFood(const TArray<FString>& Args, UWorld* World)
{
    UColonyManager* Colony = World ? World->GetSubsystem<UColonyManager>() : nullptr;
    int32 Amount = 0;
    if (!Colony || Args.Num() != 1 || !FDefaultValueHelper::ParseInt(Args[0], Amount) || Amount < 0)
    {
        UE_LOG(LogColonyConsole, Warning, TEXT("Usage: colony.food <amount>"));
        return;
    }
    Colony->AddFood(Amount);
    UE_LOG(LogColonyConsole, Log, TEXT("Colony food is now %d."), Colony->GetFood());
}

static void ColonyReset(const TArray<FString>&, UWorld* World)
{
    UColonyManager* Colony = World ? World->GetSubsystem<UColonyManager>() : nullptr;
    if (!Colony)
    {
        UE_LOG(LogColonyConsole, Warning, TEXT("No colony manager. Is the game running?"));
        return;
    }
    Colony->Reset();
    UE_LOG(LogColonyConsole, Log, TEXT("Colony reset."));
}

static FAutoConsoleCommandWithWorldAndArgs ColonyViewCommand(
    TEXT("colony.view"),
    TEXT("Switches between the exploration view and the colony view."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ColonyView));

static FAutoConsoleCommandWithWorldAndArgs ColonyFoodCommand(
    TEXT("colony.food"),
    TEXT("Adds food to the colony, for demos."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ColonyFood));

static FAutoConsoleCommandWithWorldAndArgs ColonyResetCommand(
    TEXT("colony.reset"),
    TEXT("Empties the colony food, the brood and the born counter."),
    FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ColonyReset));

#endif
