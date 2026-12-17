#include "SwarmHud.h"
#include "Ant/AntAgent.h"
#include "Ant/AntHome.h"
#include "Ant/FoodSource.h"
#include "Pheromone/PheromoneManager.h"
#include "Colony/ColonyViewSwitcher.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"

#if !UE_BUILD_SHIPPING
static TAutoConsoleVariable<int32> CVarSwarmHud(
    TEXT("swarm.hud"),
    1,
    TEXT("Shows the swarm statistics overlay. 0 = off, 1 = on."),
    ECVF_Default);
#endif

bool USwarmHud::ShouldCreateSubsystem(UObject* Outer) const
{
    if (!Super::ShouldCreateSubsystem(Outer))
    {
        return false;
    }
    const UWorld* World = Cast<UWorld>(Outer);
    return World && World->IsGameWorld();
}

TStatId USwarmHud::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(USwarmHud, STATGROUP_Tickables);
}

void USwarmHud::Refresh()
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    const UPheromoneManager* Manager = World->GetSubsystem<UPheromoneManager>();

    int32 Ants = 0;
    for (TActorIterator<AAntAgent> It(World); It; ++It)
    {
        ++Ants;
    }

    int32 Sources = 0;
    int64 FoodLeft = 0;
    for (TActorIterator<AFoodSource> It(World); It; ++It)
    {
        ++Sources;
        FoodLeft += It->GetAmount();
    }

    int32 Delivered = 0;
    int32 Waiting = 0;
    for (TActorIterator<AAntHome> It(World); It; ++It)
    {
        Delivered += It->GetStored();
        Waiting += It->AntReserve;
    }

    const double FrameMs = SmoothedDeltaSeconds * 1000.0;
    const double Fps = SmoothedDeltaSeconds > KINDA_SMALL_NUMBER ? 1.0 / SmoothedDeltaSeconds : 0.0;
    const FString FoodText = FoodLeft > 100000 ? FString(TEXT("endless")) : FString::Printf(TEXT("%lld"), FoodLeft);

    Lines.Reset();
    Lines.Add(FString::Printf(TEXT("FPS %.0f   frame %.2f ms"), Fps, FrameMs));
    Lines.Add(FString::Printf(TEXT("Ants %d (%d waiting at home)   Delivered %d"), Ants, Waiting, Delivered));
    Lines.Add(FString::Printf(TEXT("Food sources %d   left %s"), Sources, *FoodText));

    if (Manager)
    {
        const FPheromoneFrameStats& Stats = Manager->GetFrameStats();
        Lines.Add(FString::Printf(TEXT("Deposits %d   Grid %s"), Manager->Count(),
            UPheromoneManager::IsGridEnabled() ? TEXT("ON") : TEXT("OFF")));
        Lines.Add(FString::Printf(TEXT("Per frame: queries %d in %.2f ms | deposits %d in %.2f ms | tick %.2f ms"),
            Stats.QueryCalls, Stats.QueryMs, Stats.DepositCalls, Stats.DepositMs, Stats.TickMs));
    }
}

void USwarmHud::Tick(float DeltaTime)
{
#if !UE_BUILD_SHIPPING
    if (CVarSwarmHud.GetValueOnGameThread() == 0 || !GEngine)
    {
        return;
    }

    SmoothedDeltaSeconds = SmoothedDeltaSeconds <= 0.0
        ? DeltaTime
        : FMath::Lerp(SmoothedDeltaSeconds, static_cast<double>(DeltaTime), 0.1);

    RefreshTimer += DeltaTime;
    if (RefreshTimer >= 0.25f || Lines.IsEmpty())
    {
        RefreshTimer = 0.f;
        Refresh();
    }

    if (UColonyViewSwitcher::IsShown(GetWorld()))
    {
        return;
    }

    for (int32 Index = 0; Index < Lines.Num(); ++Index)
    {
        GEngine->AddOnScreenDebugMessage(5000 + Index, 0.f, FColor::White, Lines[Index]);
    }
#endif
}
