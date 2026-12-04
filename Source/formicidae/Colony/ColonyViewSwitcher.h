#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ColonyViewSwitcher.generated.h"

class ACameraActor;
class AColonyView;

UCLASS()
class FORMICIDAE_API UColonyViewSwitcher : public UTickableWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual void OnWorldBeginPlay(UWorld& InWorld) override;
    virtual void Tick(float DeltaTime) override;
    virtual TStatId GetStatId() const override;

    void ToggleView();
    bool IsColonyViewActive() const { return bColonyActive; }

private:
    UPROPERTY()
    TObjectPtr<AColonyView> View;

    UPROPERTY()
    TObjectPtr<ACameraActor> ColonyCamera;

    bool bColonyActive = false;
    bool bSwitchWasDown = false;
};
