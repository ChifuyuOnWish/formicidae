#include "FormicidaeGameMode.h"
#include "ExplorationPawn.h"
#include "FormicidaeHUD.h"
#include "FormicidaePlayerController.h"

AFormicidaeGameMode::AFormicidaeGameMode()
{
    DefaultPawnClass = AExplorationPawn::StaticClass();
    PlayerControllerClass = AFormicidaePlayerController::StaticClass();
    HUDClass = AFormicidaeHUD::StaticClass();
}
