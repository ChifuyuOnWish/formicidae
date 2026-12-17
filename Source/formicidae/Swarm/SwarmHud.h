#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "SwarmHud.generated.h"

UCLASS()
class FORMICIDAE_API USwarmHud : public UTickableWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual void Tick(float DeltaTime) override;
    virtual TStatId GetStatId() const override;

private:
    void Refresh();

    TArray<FString> Lines;
    double SmoothedDeltaSeconds = 0.0;
    float RefreshTimer = 0.f;
};
