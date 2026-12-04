#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ColonyView.generated.h"

UCLASS()
class FORMICIDAE_API AColonyView : public AActor
{
    GENERATED_BODY()

public:
    AColonyView();
    virtual void Tick(float DeltaTime) override;

    void SetViewActive(bool bActive) { bViewActive = bActive; }

private:
    void DrawBox(const FVector& LocalCenter, const FVector& Size, const FColor& Color) const;
    void DrawLabel(const FVector& LocalCenter, const FString& Text, const FColor& Color) const;

    bool bViewActive = false;
};
