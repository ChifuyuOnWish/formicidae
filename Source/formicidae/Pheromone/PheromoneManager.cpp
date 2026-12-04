#include "PheromoneManager.h"
#include "DepositFactory.h"
#include "PheromoneSettings.h"
#include "PheromoneStats.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "DrawDebugHelpers.h"
#include "HAL/PlatformTime.h"

DEFINE_STAT(STAT_PheromoneQuery);
DEFINE_STAT(STAT_PheromoneDeposit);
DEFINE_STAT(STAT_PheromoneTick);
DEFINE_STAT(STAT_DepositCount);

static TAutoConsoleVariable<int32> CVarPheromoneGrid(
    TEXT("pheromone.grid"),
    1,
    TEXT("Uses the spatial hash grid for deposit queries. 0 = scan every deposit, 1 = grid."),
    ECVF_Default);

namespace
{
    struct FScopedMs
    {
        explicit FScopedMs(double& InTarget)
            : Target(InTarget)
            , Start(FPlatformTime::Seconds())
        {
        }

        ~FScopedMs()
        {
            Target += (FPlatformTime::Seconds() - Start) * 1000.0;
        }

        double& Target;
        double Start;
    };
}

#if !UE_BUILD_SHIPPING
static TAutoConsoleVariable<int32> CVarPheromoneDebug(
    TEXT("pheromone.debug"),
    0,
    TEXT("Draws every pheromone deposit. 0 = off, 1 = on."),
    ECVF_Default);

void UPheromoneManager::DrawDebug() const
{
    const UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }

    for (const FPheromoneDeposit& Entry : Deposits)
    {
        const FVector Center = Entry.Position + FVector(0.0, 0.0, 5.0);

        const FColor Color = (Entry.Origin == EPheromoneDepositOrigin::ANT) ? FColor::Green : FColor::Cyan;

        DrawDebugCircle(World, Center, GetRadius(Entry), 24, Color,
            false,
            -1.f,
            0,
            2.f,
            FVector(1.0, 0.0, 0.0), FVector(0.0, 1.0, 0.0),
            false);
    }
}

#endif

bool UPheromoneManager::ShouldCreateSubsystem(UObject* Outer) const
{
    if (!Super::ShouldCreateSubsystem(Outer))
    {
        return false;
    }
    const UWorld* World = Cast<UWorld>(Outer);
    return World && World->IsGameWorld();
}

void UPheromoneManager::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);

    Settings = GetDefault<UPheromoneSettings>();
    DepositFactory = NewObject<UDepositFactory>(this);
    ensure(Settings);
    ensure(DepositFactory);
    CellSize = FMath::Max(Settings->MaxDepositRadius * 2.f, 1.f);
}

void UPheromoneManager::Tick(float DeltaTime)
{
    SCOPE_CYCLE_COUNTER(STAT_PheromoneTick);

    LastFrameStats = CurrentFrameStats;
    CurrentFrameStats = FPheromoneFrameStats();
    const double TickStart = FPlatformTime::Seconds();

    for (FPheromoneDeposit& Entry : Deposits)
    {
        Entry.Strength -= Entry.DecayRate * DeltaTime;
    }
    const int32 Removed = Deposits.RemoveAllSwap([](const FPheromoneDeposit& Entry) { return Entry.Strength <= 0.f; });
    if (Removed > 0)
    {
        RebuildGrid();
    }

    SET_DWORD_STAT(STAT_DepositCount, Deposits.Num());
    CurrentFrameStats.TickMs = (FPlatformTime::Seconds() - TickStart) * 1000.0;
#if !UE_BUILD_SHIPPING
    if (CVarPheromoneDebug.GetValueOnGameThread() > 0)
    {
        DrawDebug();
    }
#endif
}

TStatId UPheromoneManager::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UPheromoneManager, STATGROUP_Tickables);
}

void UPheromoneManager::Deposit(const FVector& Position, EPheromoneDepositType Type, EPheromoneDepositOrigin Origin)
{
    SCOPE_CYCLE_COUNTER(STAT_PheromoneDeposit);
    FScopedMs Timer(CurrentFrameStats.DepositMs);
    ++CurrentFrameStats.DepositCalls;

    if (!ensure(DepositFactory))
    {
        return;
    }

    const FPheromoneDeposit NewDeposit = DepositFactory->Create(Position, Type, Origin);
    if (!TryMergeIntoExisting(NewDeposit))
    {
        const int32 NewIndex = Deposits.Add(NewDeposit);
        AddToGrid(NewIndex);
    }
}

float UPheromoneManager::GetRadius(const FPheromoneDeposit& Entry) const
{
    if (Entry.MaxStrength <= 0.f)
    {
        return Settings->MinDepositRadius;
    }

    const float Alpha = FMath::Clamp(Entry.Strength / Entry.MaxStrength, 0.f, 1.f);
    return FMath::Lerp(Settings->MinDepositRadius, Settings->MaxDepositRadius, Alpha);
}

bool UPheromoneManager::IsGridEnabled()
{
    return CVarPheromoneGrid.GetValueOnGameThread() != 0;
}

FIntPoint UPheromoneManager::CellOf(const FVector& Position) const
{
    return FIntPoint(FMath::FloorToInt(Position.X / CellSize), FMath::FloorToInt(Position.Y / CellSize));
}

void UPheromoneManager::RebuildGrid()
{
    Grid.Reset();
    for (int32 Index = 0; Index < Deposits.Num(); ++Index)
    {
        Grid.FindOrAdd(CellOf(Deposits[Index].Position)).Add(Index);
    }
}

void UPheromoneManager::AddToGrid(int32 Index)
{
    Grid.FindOrAdd(CellOf(Deposits[Index].Position)).Add(Index);
}

void UPheromoneManager::MoveInGrid(int32 Index, const FVector& OldPosition)
{
    const FIntPoint OldCell = CellOf(OldPosition);
    const FIntPoint NewCell = CellOf(Deposits[Index].Position);
    if (OldCell == NewCell)
    {
        return;
    }

    if (TArray<int32>* Old = Grid.Find(OldCell))
    {
        Old->RemoveSingleSwap(Index);
    }
    Grid.FindOrAdd(NewCell).Add(Index);
}

void UPheromoneManager::ForEachCandidateIndex(const FVector& Position, float Reach,
                                              TFunctionRef<void(int32)> Visitor) const
{
    if (!IsGridEnabled())
    {
        for (int32 Index = 0; Index < Deposits.Num(); ++Index)
        {
            Visitor(Index);
        }
        return;
    }

    const FIntPoint Min = CellOf(Position - FVector(Reach, Reach, 0.0));
    const FIntPoint Max = CellOf(Position + FVector(Reach, Reach, 0.0));

    for (int32 X = Min.X; X <= Max.X; ++X)
    {
        for (int32 Y = Min.Y; Y <= Max.Y; ++Y)
        {
            if (const TArray<int32>* Cell = Grid.Find(FIntPoint(X, Y)))
            {
                for (const int32 Index : *Cell)
                {
                    Visitor(Index);
                }
            }
        }
    }
}

void UPheromoneManager::ForEachNearby(const FVector& Position, float Radius, EPheromoneDepositType Type,
                                      TFunctionRef<void(const FPheromoneDeposit&)> Visitor) const
{
    SCOPE_CYCLE_COUNTER(STAT_PheromoneQuery);
    FScopedMs Timer(CurrentFrameStats.QueryMs);
    ++CurrentFrameStats.QueryCalls;

    ForEachCandidateIndex(Position, Radius + Settings->MaxDepositRadius, [&](int32 Index)
    {
        const FPheromoneDeposit& Entry = Deposits[Index];
        if (Entry.Type != Type)
        {
            return;
        }

        const float Reach = Radius + GetRadius(Entry);
        if (FVector::DistSquared(Entry.Position, Position) <= FMath::Square(Reach))
        {
            Visitor(Entry);
        }
    });
}

bool UPheromoneManager::IsValidRedirectionAnchor(const FVector& Position) const
{
    for (const FPheromoneDeposit& Entry : Deposits)
    {
        if (Entry.Type != EPheromoneDepositType::FORAGE
            || Entry.Origin != EPheromoneDepositOrigin::ANT
            || Entry.Strength < Settings->MinAnchorStrength) // CHANGED: reads from settings
        {
            continue;
        }

        const float Reach = GetRadius(Entry);
        if (FVector::DistSquared(Entry.Position, Position) <= FMath::Square(Reach))
        {
            return true;
        }
    }
    return false;
}

bool UPheromoneManager::TryPlaceRedirection(const TArray<FVector>& Path)
{
    if (!ensure(DepositFactory) || Path.Num() < 2)
    {
        return false;
    }

    if (!IsValidRedirectionAnchor(Path[0]) || !IsValidRedirectionAnchor(Path.Last()))
    {
        return false;
    }

    const FPheromoneDeposit Sample = DepositFactory->Create(FVector::ZeroVector,
        EPheromoneDepositType::REDIRECTION, EPheromoneDepositOrigin::PLAYER);

    const double Spacing = GetRadius(Sample) * 1.1;

    if (!ensure(Spacing > KINDA_SMALL_NUMBER))
    {
        return false;
    }

    TArray<FVector> Points;
    Points.Add(Path[0]);

    double Carry = 0.0;

    for (int32 i = 1; i < Path.Num(); ++i)
    {
        FVector Cursor = Path[i - 1];
        const double SegmentLength = FVector::Dist(Cursor, Path[i]);
        if (SegmentLength <= KINDA_SMALL_NUMBER)
        {
            continue;
        }

        const FVector Direction = (Path[i] - Cursor) / SegmentLength;
        double Remaining = SegmentLength;
        double Needed = Spacing - Carry;

        while (Remaining >= Needed)
        {
            Cursor += Direction * Needed;
            Remaining -= Needed;
            Points.Add(Cursor);
            Carry = 0.0;
            Needed = Spacing;
        }

        Carry += Remaining;
    }
    Points.Add(Path.Last());

    for (const FVector& Point : Points)
    {
        Deposit(Point, EPheromoneDepositType::REDIRECTION, EPheromoneDepositOrigin::PLAYER);
    }
    return true;
}

bool UPheromoneManager::TryMergeIntoExisting(const FPheromoneDeposit& NewDeposit)
{
    const float NewRadius = GetRadius(NewDeposit);

    int32 ClosestIndex = INDEX_NONE;
    double ClosestDistanceSquared = 0.0;

    ForEachCandidateIndex(NewDeposit.Position, Settings->MaxDepositRadius, [&](int32 Index)
    {
        const FPheromoneDeposit& Entry = Deposits[Index];
        if (Entry.Type != NewDeposit.Type)
        {
            return;
        }

        const double DistanceSquared = FVector::DistSquared(Entry.Position, NewDeposit.Position);
        const float Range = FMath::Max(GetRadius(Entry), NewRadius);

        if (DistanceSquared <= FMath::Square(Range)
            && (ClosestIndex == INDEX_NONE || DistanceSquared < ClosestDistanceSquared))
        {
            ClosestIndex = Index;
            ClosestDistanceSquared = DistanceSquared;
        }
    });

    if (ClosestIndex == INDEX_NONE)
    {
        return false;
    }

    FPheromoneDeposit& Closest = Deposits[ClosestIndex];
    const FVector OldPosition = Closest.Position;

    const float TotalStrength = Closest.Strength + NewDeposit.Strength;
    const float DriftWeight = TotalStrength > KINDA_SMALL_NUMBER ? NewDeposit.Strength / TotalStrength : 0.5f;
    Closest.Position += (NewDeposit.Position - Closest.Position) * DriftWeight;

    Closest.Strength = FMath::Min(Closest.Strength + NewDeposit.Strength, Closest.MaxStrength);

    if (NewDeposit.Origin == EPheromoneDepositOrigin::ANT)
    {
        Closest.Origin = EPheromoneDepositOrigin::ANT;
    }

    MoveInGrid(ClosestIndex, OldPosition);
    return true;
}

void UPheromoneManager::ForEach(TFunctionRef<void(const FPheromoneDeposit&)> Visitor) const
{
    for (const FPheromoneDeposit& Entry : Deposits)
    {
        Visitor(Entry);
    }
}

#if !UE_BUILD_SHIPPING
void UPheromoneManager::Clear()
{
    Deposits.Reset();
    Grid.Reset();
}
#endif

int32 UPheromoneManager::Count() const
{
    return Deposits.Num();
}
