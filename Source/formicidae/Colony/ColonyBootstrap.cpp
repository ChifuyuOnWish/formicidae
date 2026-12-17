#include "ColonyBootstrap.h"
#include "ColonySettings.h"
#include "Ant/AntAgent.h"
#include "Ant/AntHome.h"
#include "Ant/FoodSource.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"

static TAutoConsoleVariable<int32> CVarColonyAutostart(
    TEXT("colony.autostart"),
    1,
    TEXT("Builds a colony, food sources and starting ants when the game begins. 0 = off, 1 = on."),
    ECVF_Default);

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

    if (CVarColonyAutostart.GetValueOnGameThread() == 0)
    {
        return;
    }

    TActorIterator<AAntHome> Existing(&InWorld);
    if (Existing)
    {
        return;
    }

    const UColonySettings* Settings = GetDefault<UColonySettings>();

    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    BootstrapHome = InWorld.SpawnActor<AAntHome>(AAntHome::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
    if (!BootstrapHome.IsValid())
    {
        return;
    }

    TopUpFood();

    for (int32 Index = 0; Index < Settings->StartingAnts; ++Index)
    {
        InWorld.SpawnActor<AAntAgent>(AAntAgent::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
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

void UColonyBootstrap::SpawnFood(const FVector& Location)
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    const FTransform Transform(FRotator::ZeroRotator, Location);
    AFoodSource* Food = World->SpawnActorDeferred<AFoodSource>(AFoodSource::StaticClass(), Transform);
    if (!Food)
    {
        return;
    }

    Food->MaxAmount = GetDefault<UColonySettings>()->FoodSourceAmount;
    Food->FinishSpawning(Transform);
    Managed.Add(Food);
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

    const int32 Missing = GetDefault<UColonySettings>()->FoodSourceTarget - Managed.Num();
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
        TopUpTimer = 2.f;
        TopUpFood();
    }
}
