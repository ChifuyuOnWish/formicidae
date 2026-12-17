#include "ColonySession.h"
#include "ColonyBootstrap.h"
#include "ColonySave.h"
#include "ColonyViewSwitcher.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Swarm/SwarmScene.h"

namespace
{
    const TCHAR* SaveSlot = TEXT("ColonySlot");
    constexpr int32 SaveUser = 0;
}

bool UColonySession::HasSave() const
{
    return UGameplayStatics::DoesSaveGameExist(SaveSlot, SaveUser);
}

void UColonySession::StartNewGame(UWorld* World, const FColonyNewGameParams& Params)
{
    UColonyBootstrap* Bootstrap = World ? World->GetSubsystem<UColonyBootstrap>() : nullptr;
    if (!Bootstrap)
    {
        return;
    }

    Bootstrap->BeginNewGame(Params);
    if (UColonyViewSwitcher* Switcher = World->GetSubsystem<UColonyViewSwitcher>())
    {
        Switcher->SetColonyActive(false);
    }
    Phase = EColonyPhase::Playing;
    SaveGame(World);
}

bool UColonySession::ContinueGame(UWorld* World)
{
    UColonyBootstrap* Bootstrap = World ? World->GetSubsystem<UColonyBootstrap>() : nullptr;
    const UColonySave* Save = Cast<UColonySave>(UGameplayStatics::LoadGameFromSlot(SaveSlot, SaveUser));
    if (!Bootstrap || !Save)
    {
        return false;
    }

    Bootstrap->LoadGame(*Save);
    if (UColonyViewSwitcher* Switcher = World->GetSubsystem<UColonyViewSwitcher>())
    {
        Switcher->SetColonyActive(false);
    }
    Phase = EColonyPhase::Playing;
    return true;
}

void UColonySession::SaveGame(UWorld* World) const
{
    UColonyBootstrap* Bootstrap = World ? World->GetSubsystem<UColonyBootstrap>() : nullptr;
    if (!Bootstrap || !Bootstrap->HasColony())
    {
        return;
    }

    UColonySave* Save = Cast<UColonySave>(UGameplayStatics::CreateSaveGameObject(UColonySave::StaticClass()));
    if (!Save)
    {
        return;
    }

    Bootstrap->WriteSave(*Save);
    UGameplayStatics::SaveGameToSlot(Save, SaveSlot, SaveUser);
}

void UColonySession::ReturnToMenu(UWorld* World)
{
    if (!World)
    {
        return;
    }

    SaveGame(World);
    if (UColonyBootstrap* Bootstrap = World->GetSubsystem<UColonyBootstrap>())
    {
        Bootstrap->Shutdown();
    }
    if (UColonyViewSwitcher* Switcher = World->GetSubsystem<UColonyViewSwitcher>())
    {
        Switcher->SetColonyActive(false);
    }
    Phase = EColonyPhase::Menu;
}
