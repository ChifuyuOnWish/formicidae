#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ColonyParams.h"
#include "ColonyBootstrap.generated.h"

class AAntHome;
class AFoodSource;
class UColonySave;

UCLASS()
class FORMICIDAE_API UColonyBootstrap : public UTickableWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;
    virtual void Tick(float DeltaTime) override;
    virtual TStatId GetStatId() const override;

    bool HasColony() const { return BootstrapHome.IsValid(); }
    void BeginNewGame(const FColonyNewGameParams& NewParams);
    void LoadGame(const UColonySave& Save);
    void WriteSave(UColonySave& OutSave) const;
    void Shutdown();

private:
    bool FindFoodLocation(const FVector& HomeLocation, FVector& OutLocation) const;
    AFoodSource* SpawnFood(const FVector& Location);
    void TopUpFood();
    bool SpawnHome();
    void SpawnAnts(int32 Count);
    void SpawnSavedAnts(const UColonySave& Save);

    TWeakObjectPtr<AAntHome> BootstrapHome;
    TArray<TWeakObjectPtr<AFoodSource>> Managed;
    FColonyNewGameParams Params;
    float TopUpTimer = 0.f;
    float AutosaveTimer = 0.f;
};
