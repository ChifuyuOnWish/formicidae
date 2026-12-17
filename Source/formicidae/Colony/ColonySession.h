#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ColonyParams.h"
#include "ColonySession.generated.h"

enum class EColonyPhase : uint8
{
    Menu,
    Playing
};

UCLASS()
class FORMICIDAE_API UColonySession : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    EColonyPhase GetPhase() const { return Phase; }
    bool IsPlaying() const { return Phase == EColonyPhase::Playing; }

    bool HasSave() const;
    void StartNewGame(UWorld* World, const FColonyNewGameParams& Params);
    bool ContinueGame(UWorld* World);
    void SaveGame(UWorld* World) const;
    void ReturnToMenu(UWorld* World);
    void MarkPlaying() { Phase = EColonyPhase::Playing; }

private:
    EColonyPhase Phase = EColonyPhase::Menu;
};
