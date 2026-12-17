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
    Rooms = { EColonyRoomType::Nursery };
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
    Rooms = { EColonyRoomType::Nursery };
    bEggLaying = true;
}

void UColonyManager::RestoreState(int32 InFood, int32 InAntsBorn, const TArray<float>& InBrood, const TArray<uint8>& InRooms)
{
    Food = FMath::Max(InFood, 0);
    AntsBorn = FMath::Max(InAntsBorn, 0);
    BroodRemaining = InBrood;

    Rooms.Reset();
    for (const uint8 Room : InRooms)
    {
        Rooms.Add(static_cast<EColonyRoomType>(Room));
    }
    if (CountRooms(EColonyRoomType::Nursery) == 0)
    {
        Rooms.Add(EColonyRoomType::Nursery);
    }
}

int32 UColonyManager::CountRooms(EColonyRoomType Type) const
{
    int32 Count = 0;
    for (const EColonyRoomType Room : Rooms)
    {
        if (Room == Type)
        {
            ++Count;
        }
    }
    return Count;
}

int32 UColonyManager::GetRoomCost(EColonyRoomType Type) const
{
    return Settings ? Settings->NurseryCost : 0;
}

bool UColonyManager::CanBuildRoom(EColonyRoomType Type) const
{
    return Settings
        && CountRooms(Type) < Settings->MaxNurseries
        && Food >= GetRoomCost(Type);
}

bool UColonyManager::BuildRoom(EColonyRoomType Type)
{
    if (!CanBuildRoom(Type))
    {
        return false;
    }
    Food -= GetRoomCost(Type);
    Rooms.Add(Type);
    return true;
}

int32 UColonyManager::GetMaxBrood() const
{
    return Settings ? Settings->MaxBrood * CountRooms(EColonyRoomType::Nursery) : 0;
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

    if (CVarColonyNursery.GetValueOnGameThread() == 0 || !bEggLaying || Settings->FoodPerAnt <= 0)
    {
        return;
    }

    while (Food >= Settings->FoodPerAnt
        && BroodRemaining.Num() < GetMaxBrood()
        && AntsAlive + BroodRemaining.Num() < Settings->MaxAnts)
    {
        Food -= Settings->FoodPerAnt;
        BroodRemaining.Add(Settings->BroodSeconds);
    }
}
