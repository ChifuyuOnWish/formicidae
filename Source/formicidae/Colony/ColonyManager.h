#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ColonyManager.generated.h"

class UColonySettings;

enum class EColonyRoomType : uint8
{
    Nursery
};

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
    void RestoreState(int32 InFood, int32 InAntsBorn, const TArray<float>& InBrood, const TArray<uint8>& InRooms);

    int32 CountRooms(EColonyRoomType Type) const;
    int32 GetRoomCost(EColonyRoomType Type) const;
    bool CanBuildRoom(EColonyRoomType Type) const;
    bool BuildRoom(EColonyRoomType Type);
    int32 GetMaxBrood() const;

    // Lets the player stop spending food on eggs, e.g. to save up for a new room.
    void SetEggLaying(bool bEnabled) { bEggLaying = bEnabled; }
    bool IsEggLaying() const { return bEggLaying; }

    int32 GetFood() const { return Food; }
    int32 GetAntsAlive() const { return AntsAlive; }
    int32 GetAntsBorn() const { return AntsBorn; }
    const TArray<float>& GetBroodRemaining() const { return BroodRemaining; }
    const TArray<EColonyRoomType>& GetRooms() const { return Rooms; }
    const UColonySettings* GetSettings() const { return Settings; }

private:
    void SpawnAnt();
    void RefreshAntCount();

    const UColonySettings* Settings = nullptr;
    int32 Food = 0;
    int32 AntsAlive = 0;
    int32 AntsBorn = 0;
    TArray<float> BroodRemaining;
    TArray<EColonyRoomType> Rooms;
    float CountTimer = 0.f;
    bool bEggLaying = true;
};
