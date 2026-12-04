#include "ColonyManager.h"
#include "ColonySettings.h"
#include "Ant/AntAgent.h"
#include "Ant/AntHome.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarColonyNursery(
    TEXT("colony.nursery"),
    1,
    TEXT("Lets the nursery turn food into ants. 0 = off, 1 = on."),
    ECVF_Default);

bool UColonyManager::ShouldCreateSubsystem(UObject* Outer) const
{
    if (!Super::ShouldCreateSubsystem(Outer))
    {
        return false;
    }
    const UWorld* World = Cast<UWorld>(Outer);
    return World && World->IsGameWorld();
}

void UColonyManager::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    Settings = GetDefault<UColonySettings>();
    ensure(Settings);
}

TStatId UColonyManager::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UColonyManager, STATGROUP_Tickables);
}

void UColonyManager::AddFood(int32 Amount)
{
    Food += FMath::Max(Amount, 0);
}

void UColonyManager::Reset()
{
    Food = 0;
    AntsBorn = 0;
    BroodRemaining.Reset();
}

void UColonyManager::RefreshAntCount()
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    int32 Count = 0;
    for (TActorIterator<AAntAgent> It(World); It; ++It)
    {
        ++Count;
    }
    AntsAlive = Count;
}

void UColonyManager::SpawnAnt()
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    TActorIterator<AAntHome> HomeIt(World);
    if (!HomeIt)
    {
        return;
    }

    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    if (World->SpawnActor<AAntAgent>(AAntAgent::StaticClass(), HomeIt->GetActorLocation(), FRotator::ZeroRotator, Params))
    {
        ++AntsAlive;
        ++AntsBorn;
    }
}

void UColonyManager::Tick(float DeltaTime)
{
    if (!Settings)
    {
        return;
    }

    CountTimer -= DeltaTime;
    if (CountTimer <= 0.f)
    {
        CountTimer = 1.f;
        RefreshAntCount();
    }

    for (float& Remaining : BroodRemaining)
    {
        Remaining -= DeltaTime;
    }
    const int32 Hatched = BroodRemaining.RemoveAll([](float Remaining) { return Remaining <= 0.f; });
    for (int32 Index = 0; Index < Hatched; ++Index)
    {
        SpawnAnt();
    }

    if (CVarColonyNursery.GetValueOnGameThread() == 0 || Settings->FoodPerAnt <= 0)
    {
        return;
    }

    while (Food > Settings->SpawnThresholdFood
        && BroodRemaining.Num() < Settings->MaxBrood
        && AntsAlive + BroodRemaining.Num() < Settings->MaxAnts)
    {
        Food -= Settings->FoodPerAnt;
        BroodRemaining.Add(Settings->BroodSeconds);
    }
}
