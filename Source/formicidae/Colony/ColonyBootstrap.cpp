#include "ColonyBootstrap.h"
#include "ColonyManager.h"
#include "ColonySave.h"
#include "ColonySession.h"
#include "ColonySettings.h"
#include "Ant/AntAgent.h"
#include "Ant/AntHome.h"
#include "Ant/FoodSource.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Swarm/SwarmScene.h"

static TAutoConsoleVariable<int32> CVarColonyMenu(
    TEXT("colony.menu"),
    1,
    TEXT("Shows the launch menu and waits for New colony / Continue. 0 = skip the menu and use colony.autostart."),
    ECVF_Default);

static TAutoConsoleVariable<int32> CVarColonyAutostart(
    TEXT("colony.autostart"),
    1,
    TEXT("With colony.menu 0: builds a colony, food sources and starting ants when the game begins. 0 = off, 1 = on."),
    ECVF_Default);

namespace
{
    constexpr float AutosaveSeconds = 30.f;
}

bool UColonyBootstrap::ShouldCreateSubsystem(UObject* Outer) const
{
    if (!Super::ShouldCreateSubsystem(Outer))
    {
        return false;
    }
    const UWorld* World = Cast<UWorld>(Outer);
    return World && World->IsGameWorld();
}

TStatId UColonyBootstrap::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UColonyBootstrap, STATGROUP_Tickables);
}

void UColonyBootstrap::OnWorldBeginPlay(UWorld& InWorld)
{
    Super::OnWorldBeginPlay(InWorld);

    if (CVarColonyMenu.GetValueOnGameThread() != 0 || CVarColonyAutostart.GetValueOnGameThread() == 0)
    {
        return;
    }

    TActorIterator<AAntHome> Existing(&InWorld);
    if (Existing)
    {
        return;
    }

    const UColonySettings* Settings = GetDefault<UColonySettings>();
    FColonyNewGameParams Defaults;
    Defaults.FoodSources = Settings->FoodSourceTarget;
    Defaults.FoodAmount = Settings->FoodSourceAmount;
    Defaults.StartingAnts = Settings->StartingAnts;
    BeginNewGame(Defaults);

    if (UGameInstance* Instance = InWorld.GetGameInstance())
    {
        if (UColonySession* Session = Instance->GetSubsystem<UColonySession>())
        {
            Session->MarkPlaying();
        }
    }
}

bool UColonyBootstrap::SpawnHome()
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return false;
    }

    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    BootstrapHome = World->SpawnActor<AAntHome>(AAntHome::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
    return BootstrapHome.IsValid();
}

void UColonyBootstrap::SpawnAnts(int32 Count)
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    for (int32 Index = 0; Index < Count; ++Index)
    {
        World->SpawnActor<AAntAgent>(AAntAgent::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
    }
}

void UColonyBootstrap::SpawnSavedAnts(const UColonySave& Save)
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    const int32 Count = FMath::Min(
        FMath::Min(Save.AntLocations.Num(), Save.AntHeadings.Num()),
        FMath::Min(Save.AntStates.Num(), Save.AntCarried.Num()));

    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    for (int32 Index = 0; Index < Count; ++Index)
    {
        AAntAgent* Ant = World->SpawnActor<AAntAgent>(AAntAgent::StaticClass(), Save.AntLocations[Index], FRotator::ZeroRotator, SpawnParams);
        if (Ant)
        {
            Ant->Restore(static_cast<EAntState>(Save.AntStates[Index]), Save.AntCarried[Index], Save.AntHeadings[Index]);
        }
    }
}

void UColonyBootstrap::Shutdown()
{
    SwarmScene::Teardown(GetWorld());
    Managed.Reset();
    BootstrapHome = nullptr;
    if (UColonyManager* Colony = GetWorld() ? GetWorld()->GetSubsystem<UColonyManager>() : nullptr)
    {
        Colony->Reset();
    }
}

void UColonyBootstrap::BeginNewGame(const FColonyNewGameParams& NewParams)
{
    Shutdown();

    Params = NewParams;
    Params.FoodSources = FMath::Max(Params.FoodSources, 1);
    Params.FoodAmount = FMath::Max(Params.FoodAmount, 1);
    Params.RespawnSeconds = FMath::Max(Params.RespawnSeconds, 0.5f);
    Params.StartingAnts = FMath::Max(Params.StartingAnts, 0);

    if (!SpawnHome())
    {
        return;
    }

    TopUpTimer = Params.RespawnSeconds;
    AutosaveTimer = AutosaveSeconds;
    TopUpFood();
    SpawnAnts(Params.StartingAnts);
}

void UColonyBootstrap::LoadGame(const UColonySave& Save)
{
    Shutdown();

    Params = Save.Params;
    Params.RespawnSeconds = FMath::Max(Params.RespawnSeconds, 0.5f);

    if (!SpawnHome())
    {
        return;
    }

    const int32 SavedSources = FMath::Min(Save.FoodLocations.Num(), Save.FoodAmounts.Num());
    for (int32 Index = 0; Index < SavedSources; ++Index)
    {
        if (AFoodSource* Source = SpawnFood(Save.FoodLocations[Index]))
        {
            Source->SetAmount(Save.FoodAmounts[Index]);
        }
    }

    if (UColonyManager* Colony = GetWorld() ? GetWorld()->GetSubsystem<UColonyManager>() : nullptr)
    {
        Colony->RestoreState(Save.Food, Save.AntsBorn, Save.Brood, Save.Rooms);
    }

    TopUpTimer = Params.RespawnSeconds;
    AutosaveTimer = AutosaveSeconds;
    if (Save.AntLocations.Num() > 0)
    {
        SpawnSavedAnts(Save);
    }
    else
    {
        SpawnAnts(Save.AntsAlive);
    }
}

void UColonyBootstrap::WriteSave(UColonySave& OutSave) const
{
    OutSave.Params = Params;
    OutSave.AntsAlive = 0;
    OutSave.AntLocations.Reset();
    OutSave.AntHeadings.Reset();
    OutSave.AntStates.Reset();
    OutSave.AntCarried.Reset();
    if (UWorld* World = GetWorld())
    {
        for (TActorIterator<AAntAgent> It(World); It; ++It)
        {
            OutSave.AntLocations.Add(It->GetActorLocation());
            OutSave.AntHeadings.Add(It->GetHeading());
            OutSave.AntStates.Add(static_cast<uint8>(It->GetState()));
            OutSave.AntCarried.Add(It->GetCarried());
            ++OutSave.AntsAlive;
        }
    }

    OutSave.FoodLocations.Reset();
    OutSave.FoodAmounts.Reset();
    for (const TWeakObjectPtr<AFoodSource>& Source : Managed)
    {
        if (Source.IsValid() && Source->GetAmount() > 0)
        {
            OutSave.FoodLocations.Add(Source->GetActorLocation());
            OutSave.FoodAmounts.Add(Source->GetAmount());
        }
    }

    const UColonyManager* Colony = GetWorld() ? GetWorld()->GetSubsystem<UColonyManager>() : nullptr;
    if (Colony)
    {
        OutSave.Food = Colony->GetFood();
        OutSave.AntsBorn = Colony->GetAntsBorn();
        OutSave.Brood = Colony->GetBroodRemaining();

        OutSave.Rooms.Reset();
        for (const EColonyRoomType Room : Colony->GetRooms())
        {
            OutSave.Rooms.Add(static_cast<uint8>(Room));
        }
    }
}

bool UColonyBootstrap::FindFoodLocation(const FVector& HomeLocation, FVector& OutLocation) const
{
    const UColonySettings* Settings = GetDefault<UColonySettings>();

    for (int32 Attempt = 0; Attempt < 20; ++Attempt)
    {
        const float Angle = FMath::FRandRange(0.f, 2.f * PI);
        const float Distance = FMath::FRandRange(Settings->FoodMinDistance, Settings->FoodMaxDistance);
        const FVector Candidate = HomeLocation + FVector(FMath::Cos(Angle) * Distance, FMath::Sin(Angle) * Distance, 0.f);

        bool bFree = true;
        for (const TWeakObjectPtr<AFoodSource>& Other : Managed)
        {
            if (Other.IsValid() && FVector::Dist2D(Other->GetActorLocation(), Candidate) < Settings->FoodMinSeparation)
            {
                bFree = false;
            }
        }

        if (bFree)
        {
            OutLocation = Candidate;
            return true;
        }
    }
    return false;
}

AFoodSource* UColonyBootstrap::SpawnFood(const FVector& Location)
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return nullptr;
    }

    const FTransform Transform(FRotator::ZeroRotator, Location);
    AFoodSource* Food = World->SpawnActorDeferred<AFoodSource>(AFoodSource::StaticClass(), Transform);
    if (!Food)
    {
        return nullptr;
    }

    Food->MaxAmount = Params.FoodAmount;
    Food->FinishSpawning(Transform);
    Managed.Add(Food);
    return Food;
}

void UColonyBootstrap::TopUpFood()
{
    const AAntHome* Home = BootstrapHome.Get();
    if (!Home)
    {
        return;
    }

    for (TWeakObjectPtr<AFoodSource>& Source : Managed)
    {
        if (Source.IsValid() && Source->GetAmount() <= 0)
        {
            Source->Destroy();
        }
    }
    Managed.RemoveAll([](const TWeakObjectPtr<AFoodSource>& Source) { return !Source.IsValid(); });

    const int32 Missing = Params.FoodSources - Managed.Num();
    for (int32 Index = 0; Index < Missing; ++Index)
    {
        FVector Location;
        if (!FindFoodLocation(Home->GetActorLocation(), Location))
        {
            break;
        }
        SpawnFood(Location);
    }
}

void UColonyBootstrap::Tick(float DeltaTime)
{
    if (!BootstrapHome.IsValid())
    {
        return;
    }

    TopUpTimer -= DeltaTime;
    if (TopUpTimer <= 0.f)
    {
        TopUpTimer = Params.RespawnSeconds;
        TopUpFood();
    }

    AutosaveTimer -= DeltaTime;
    if (AutosaveTimer <= 0.f)
    {
        AutosaveTimer = AutosaveSeconds;
        if (UGameInstance* Instance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr)
        {
            if (const UColonySession* Session = Instance->GetSubsystem<UColonySession>())
            {
                if (Session->IsPlaying())
                {
                    Session->SaveGame(GetWorld());
                }
            }
        }
    }
}
