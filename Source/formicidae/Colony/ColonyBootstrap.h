#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ColonyBootstrap.generated.h"

class AAntHome;
class AFoodSource;

UCLASS()
class FORMICIDAE_API UColonyBootstrap : public UTickableWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;
    virtual void Tick(float DeltaTime) override;
    virtual TStatId GetStatId() const override;

private:
    bool FindFoodLocation(const FVector& HomeLocation, FVector& OutLocation) const;
    void SpawnFood(const FVector& Location);
    void TopUpFood();

    TWeakObjectPtr<AAntHome> BootstrapHome;
    TArray<TWeakObjectPtr<AFoodSource>> Managed;
    float TopUpTimer = 0.f;
};
