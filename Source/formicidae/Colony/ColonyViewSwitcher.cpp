#include "ColonyViewSwitcher.h"
#include "Engine/World.h"

bool UColonyViewSwitcher::ShouldCreateSubsystem(UObject* Outer) const
{
    if (!Super::ShouldCreateSubsystem(Outer))
    {
        return false;
    }
    const UWorld* World = Cast<UWorld>(Outer);
    return World && World->IsGameWorld();
}
