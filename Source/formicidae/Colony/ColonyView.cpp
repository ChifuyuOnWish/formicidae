#include "ColonyView.h"
#include "ColonyManager.h"
#include "ColonySettings.h"
#include "Components/SceneComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"

namespace
{
    constexpr float NurseryX = 1000.f;
    constexpr float FoodStoreX = -1000.f;
    constexpr float ChamberZ = -300.f;
    constexpr float ChamberWidth = 1300.f;
    constexpr float ChamberHeight = 700.f;
    constexpr float FloorZ = ChamberZ - ChamberHeight * 0.5f;
    constexpr float PileMaxHeight = 600.f;
    constexpr int32 MaxEggsShown = 10;
    constexpr int32 MaxAdultsShown = 80;
}

AColonyView::AColonyView()
{
    PrimaryActorTick.bCanEverTick = true;
    USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    SetRootComponent(Root);
}

void AColonyView::DrawBox(const FVector& LocalCenter, const FVector& Size, const FColor& Color) const
{
    const UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }
    DrawDebugSolidBox(World, GetActorLocation() + LocalCenter, Size * 0.5, FQuat::Identity, Color, false, -1.f, 0);
}

void AColonyView::DrawLabel(const FVector& LocalCenter, const FString& Text, const FColor& Color) const
{
    const UWorld* World = GetWorld();
    if (!World)
    {
        return;
    }
    DrawDebugString(World, GetActorLocation() + LocalCenter, Text, nullptr, Color, 0.f, true, 2.f);
}

void AColonyView::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

#if !UE_BUILD_SHIPPING
    const UWorld* World = GetWorld();
    if (!bViewActive || !World)
    {
        return;
    }

    const UColonyManager* Colony = World->GetSubsystem<UColonyManager>();
    if (!Colony || !Colony->GetSettings())
    {
        return;
    }

    const UColonySettings* Settings = Colony->GetSettings();

    DrawBox(FVector(0.0, 60.0, 1500.0), FVector(4000.0, 10.0, 1000.0), FColor(150, 200, 230));
    DrawBox(FVector(0.0, 40.0, -100.0), FVector(4000.0, 10.0, 2400.0), FColor(84, 56, 36));
    DrawBox(FVector(0.0, 30.0, 1100.0), FVector(4000.0, 10.0, 120.0), FColor(70, 150, 60));

    DrawBox(FVector(0.0, 20.0, 500.0), FVector(160.0, 10.0, 1200.0), FColor(40, 28, 20));
    DrawBox(FVector(0.0, 20.0, ChamberZ), FVector(2600.0, 10.0, 200.0), FColor(40, 28, 20));

    DrawBox(FVector(NurseryX, 0.0, ChamberZ), FVector(ChamberWidth, 10.0, ChamberHeight), FColor(215, 185, 150));
    DrawBox(FVector(FoodStoreX, 0.0, ChamberZ), FVector(ChamberWidth, 10.0, ChamberHeight), FColor(190, 160, 100));

    const float PileFill = FMath::Clamp(
        static_cast<float>(Colony->GetFood()) / FMath::Max(2.f * Settings->SpawnThresholdFood, 1.f), 0.f, 1.f);
    const float PileHeight = FMath::Max(PileMaxHeight * PileFill, 1.f);
    DrawBox(FVector(FoodStoreX, -20.0, FloorZ + PileHeight * 0.5f), FVector(900.0, 10.0, PileHeight), FColor(240, 200, 60));
    DrawBox(FVector(FoodStoreX, -30.0, FloorZ + PileMaxHeight * 0.5f), FVector(950.0, 10.0, 8.0), FColor(220, 50, 50));

    const TArray<float>& Brood = Colony->GetBroodRemaining();
    const int32 EggCount = FMath::Min(Brood.Num(), MaxEggsShown);
    for (int32 Index = 0; Index < EggCount; ++Index)
    {
        const float Progress = 1.f - FMath::Clamp(Brood[Index] / FMath::Max(Settings->BroodSeconds, 0.01f), 0.f, 1.f);
        const float Size = 30.f + 60.f * Progress;
        DrawBox(FVector(NurseryX - 500.f + Index * 110.f, -20.0, FloorZ + Size * 0.5f + 10.f),
            FVector(Size, 10.0, Size), FColor(250, 250, 240));
    }

    const float Time = World->GetTimeSeconds();
    const int32 AdultCount = FMath::Min(Colony->GetAntsAlive(), MaxAdultsShown);
    for (int32 Index = 0; Index < AdultCount; ++Index)
    {
        const float X = FMath::Sin(Time * 0.5f + Index * 1.7f) * 1200.f;
        const float Z = ChamberZ + FMath::Sin(Time * 1.3f + Index * 2.9f) * 60.f;
        DrawBox(FVector(X, -30.0, Z), FVector(28.0, 10.0, 16.0), FColor(230, 120, 30));
    }

    DrawLabel(FVector(0.0, -40.0, 1180.0),
        FString::Printf(TEXT("COLONY   ants %d   born %d"), Colony->GetAntsAlive(), Colony->GetAntsBorn()),
        FColor::Black);
    DrawLabel(FVector(NurseryX, -40.0, -80.0),
        FString::Printf(TEXT("Nursery: eggs %d / %d"), Brood.Num(), Settings->MaxBrood), FColor::Black);
    DrawLabel(FVector(FoodStoreX, -40.0, -80.0),
        FString::Printf(TEXT("Food: %d  (ant at %d)"), Colony->GetFood(), Settings->SpawnThresholdFood), FColor::Black);
#endif
}
