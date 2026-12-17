#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ColonyManager.generated.h"

class UColonySettings;

UCLASS()
class FORMICIDAE_API UColonyManager : public UTickableWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Tick(float DeltaTime) override;
    virtual TStatId GetStatId() const override;

    void AddFood(int32 Amount);
    void Reset();

    int32 GetFood() const { return Food; }
    int32 GetAntsAlive() const { return AntsAlive; }
    int32 GetAntsBorn() const { return AntsBorn; }
    const TArray<float>& GetBroodRemaining() const { return BroodRemaining; }
    const UColonySettings* GetSettings() const { return Settings; }

private:
    void SpawnAnt();
    void RefreshAntCount();

    const UColonySettings* Settings = nullptr;
    int32 Food = 0;
    int32 AntsAlive = 0;
    int32 AntsBorn = 0;
    TArray<float> BroodRemaining;
    float CountTimer = 0.f;
};
