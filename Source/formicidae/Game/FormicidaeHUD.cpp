#include "FormicidaeHUD.h"
#include "FormicidaePlayerController.h"
#include "Ant/AntAgent.h"
#include "Ant/AntHome.h"
#include "Ant/FoodSource.h"
#include "Colony/ColonyManager.h"
#include "Colony/ColonySession.h"
#include "Colony/ColonySettings.h"
#include "Colony/ColonyViewSwitcher.h"
#include "Engine/Canvas.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

namespace
{
    FLinearColor Rgb(uint8 R, uint8 G, uint8 B, uint8 A = 255)
    {
        return FLinearColor::FromSRGBColor(FColor(R, G, B, A));
    }

    constexpr float TopBarHeight = 44.f;
    constexpr int32 MaxAdultsShown = 60;
    constexpr int32 ParamCount = 4;

    bool Inside(float PX, float PY, float X, float Y, float W, float H)
    {
        return PX >= X && PX <= X + W && PY >= Y && PY <= Y + H;
    }
}

void AFormicidaeHUD::DrawLabel(const FString& Text, float X, float Y, const FLinearColor& Color, float Scale)
{
    DrawText(Text, Color, X, Y, nullptr, Scale, false);
}

void AFormicidaeHUD::DrawLabelCentered(const FString& Text, float CenterX, float Y, const FLinearColor& Color, float Scale)
{
    float TextW = 0.f;
    float TextH = 0.f;
    GetTextSize(Text, TextW, TextH, nullptr, Scale);
    DrawText(Text, Color, CenterX - TextW * 0.5f, Y, nullptr, Scale, false);
}

void AFormicidaeHUD::DrawButton(const FString& Label, float X, float Y, float W, float H, EAction Action,
    bool bEnabled, int32 Param, int32 Delta, float Scale)
{
    FButton Button;
    Button.X = X;
    Button.Y = Y;
    Button.W = W;
    Button.H = H;
    Button.Action = Action;
    Button.Param = Param;
    Button.Delta = Delta;
    Button.bEnabled = bEnabled;
    Buttons.Add(Button);

    const bool bHover = bEnabled && Inside(MouseX, MouseY, X, Y, W, H);
    FLinearColor Fill = bEnabled ? Rgb(70, 52, 38, 235) : Rgb(60, 60, 60, 200);
    if (bHover)
    {
        Fill = Rgb(120, 90, 60, 245);
    }
    DrawRect(Rgb(240, 220, 180, bEnabled ? 255 : 90), X - 2.f, Y - 2.f, W + 4.f, H + 4.f);
    DrawRect(Fill, X, Y, W, H);

    float TextW = 0.f;
    float TextH = 0.f;
    GetTextSize(Label, TextW, TextH, nullptr, Scale);
    DrawText(Label, bEnabled ? Rgb(255, 245, 225) : Rgb(150, 150, 150),
        X + (W - TextW) * 0.5f, Y + (H - TextH) * 0.5f, nullptr, Scale, false);
}

void AFormicidaeHUD::AdjustParam(int32 Param, int32 Delta)
{
    switch (Param)
    {
    case 0:
        Draft.FoodSources = FMath::Clamp(Draft.FoodSources + Delta, 1, 20);
        break;
    case 1:
        Draft.FoodAmount = FMath::Clamp(Draft.FoodAmount + Delta * 10, 10, 200);
        break;
    case 2:
        Draft.RespawnSeconds = FMath::Clamp(Draft.RespawnSeconds + static_cast<float>(Delta), 1.f, 30.f);
        break;
    case 3:
        Draft.StartingAnts = FMath::Clamp(Draft.StartingAnts + Delta * 5, 5, 100);
        break;
    default:
        break;
    }
}

void AFormicidaeHUD::Execute(const FButton& Button)
{
    UWorld* World = GetWorld();
    UGameInstance* Instance = World ? World->GetGameInstance() : nullptr;
    UColonySession* Session = Instance ? Instance->GetSubsystem<UColonySession>() : nullptr;
    UColonyViewSwitcher* Switcher = World ? World->GetSubsystem<UColonyViewSwitcher>() : nullptr;

    switch (Button.Action)
    {
    case EAction::NewColony:
        Screen = EScreen::NewColony;
        break;
    case EAction::Continue:
        if (Session && Session->ContinueGame(World))
        {
            Screen = EScreen::Main;
        }
        break;
    case EAction::Settings:
        Screen = EScreen::Settings;
        break;
    case EAction::Quit:
        if (PlayerOwner)
        {
            PlayerOwner->ConsoleCommand(TEXT("quit"));
        }
        break;
    case EAction::Back:
        Screen = EScreen::Main;
        break;
    case EAction::Start:
        if (Session)
        {
            Session->StartNewGame(World, Draft);
            Screen = EScreen::Main;
        }
        break;
    case EAction::Adjust:
        AdjustParam(Button.Param, Button.Delta);
        break;
    case EAction::EnterColony:
        if (Switcher)
        {
            Switcher->SetColonyActive(true);
        }
        break;
    case EAction::ExitColony:
        if (Switcher)
        {
            Switcher->SetColonyActive(false);
        }
        break;
    case EAction::BuildNursery:
        if (UColonyManager* Colony = World ? World->GetSubsystem<UColonyManager>() : nullptr)
        {
            Colony->BuildRoom(EColonyRoomType::Nursery);
        }
        break;
    case EAction::ToggleEggs:
        if (UColonyManager* Colony = World ? World->GetSubsystem<UColonyManager>() : nullptr)
        {
            Colony->SetEggLaying(!Colony->IsEggLaying());
        }
        break;
    case EAction::ToMenu:
        if (Session)
        {
            Session->ReturnToMenu(World);
            Screen = EScreen::Main;
            if (AFormicidaePlayerController* Controller = Cast<AFormicidaePlayerController>(PlayerOwner))
            {
                Controller->ClearSelection();
            }
        }
        break;
    }
}

bool AFormicidaeHUD::HandleClick(float X, float Y)
{
    for (int32 Index = Buttons.Num() - 1; Index >= 0; --Index)
    {
        const FButton Button = Buttons[Index];
        if (Inside(X, Y, Button.X, Button.Y, Button.W, Button.H))
        {
            if (Button.bEnabled)
            {
                Execute(Button);
            }
            return true;
        }
    }
    return false;
}

void AFormicidaeHUD::DrawHUD()
{
    Super::DrawHUD();

    Buttons.Reset();
    if (!Canvas)
    {
        return;
    }

    ScreenW = Canvas->SizeX;
    ScreenH = Canvas->SizeY;
    MouseX = -1.f;
    MouseY = -1.f;
    if (PlayerOwner)
    {
        PlayerOwner->GetMousePosition(MouseX, MouseY);
    }

    UWorld* World = GetWorld();
    UGameInstance* Instance = World ? World->GetGameInstance() : nullptr;
    UColonySession* Session = Instance ? Instance->GetSubsystem<UColonySession>() : nullptr;
    if (!Session)
    {
        return;
    }

    if (!Session->IsPlaying())
    {
        DrawMenu(Session);
        return;
    }

    const UColonyViewSwitcher* Switcher = World->GetSubsystem<UColonyViewSwitcher>();
    const bool bColonyView = Switcher && Switcher->IsColonyViewActive();
    if (bColonyView)
    {
        DrawColonyView();
    }
    else
    {
        DrawExploration();
    }
    DrawTopBar(bColonyView);
}

void AFormicidaeHUD::DrawMenu(UColonySession* Session)
{
    const UWorld* World = GetWorld();
    if (World && World->GetRealTimeSeconds() - LastSaveCheck > 1.0)
    {
        LastSaveCheck = World->GetRealTimeSeconds();
        bHasSaveCached = Session->HasSave();
    }

    DrawRect(Rgb(34, 24, 16), 0.f, 0.f, ScreenW, ScreenH);
    DrawRect(Rgb(52, 38, 26), 0.f, ScreenH * 0.82f, ScreenW, ScreenH * 0.18f);

    const float CenterX = ScreenW * 0.5f;
    DrawLabelCentered(TEXT("FORMICIDAE"), CenterX, ScreenH * 0.12f, Rgb(240, 200, 120), 4.f);
    DrawLabelCentered(TEXT("ant colony simulation"), CenterX, ScreenH * 0.12f + 70.f, Rgb(200, 180, 150), 1.4f);

    switch (Screen)
    {
    case EScreen::Main:
    {
        const float ButtonW = 340.f;
        const float ButtonH = 54.f;
        const float Gap = 18.f;
        float Y = ScreenH * 0.36f;
        DrawButton(TEXT("New colony"), CenterX - ButtonW * 0.5f, Y, ButtonW, ButtonH, EAction::NewColony);
        Y += ButtonH + Gap;
        DrawButton(TEXT("Continue"), CenterX - ButtonW * 0.5f, Y, ButtonW, ButtonH, EAction::Continue, bHasSaveCached);
        Y += ButtonH + Gap;
        DrawButton(TEXT("Settings"), CenterX - ButtonW * 0.5f, Y, ButtonW, ButtonH, EAction::Settings);
        Y += ButtonH + Gap;
        DrawButton(TEXT("Quit"), CenterX - ButtonW * 0.5f, Y, ButtonW, ButtonH, EAction::Quit);
        break;
    }
    case EScreen::NewColony:
        DrawNewColonyScreen();
        break;
    case EScreen::Settings:
        DrawSettingsScreen();
        break;
    }
}

void AFormicidaeHUD::DrawNewColonyScreen()
{
    const float CenterX = ScreenW * 0.5f;
    DrawLabelCentered(TEXT("New colony"), CenterX, ScreenH * 0.30f, Rgb(255, 245, 225), 2.2f);

    const FString Labels[ParamCount] = {
        TEXT("Food sources"), TEXT("Food per source"), TEXT("Food respawn delay"), TEXT("Starting ants")
    };
    const FString Values[ParamCount] = {
        FString::Printf(TEXT("%d"), Draft.FoodSources),
        FString::Printf(TEXT("%d"), Draft.FoodAmount),
        FString::Printf(TEXT("%.0f s"), Draft.RespawnSeconds),
        FString::Printf(TEXT("%d"), Draft.StartingAnts)
    };

    float Y = ScreenH * 0.30f + 70.f;
    for (int32 Index = 0; Index < ParamCount; ++Index)
    {
        DrawLabel(Labels[Index], CenterX - 270.f, Y + 8.f, Rgb(255, 245, 225), 1.4f);
        DrawButton(TEXT("-"), CenterX + 70.f, Y, 46.f, 42.f, EAction::Adjust, true, Index, -1, 1.6f);
        DrawLabelCentered(Values[Index], CenterX + 165.f, Y + 8.f, Rgb(240, 200, 120), 1.4f);
        DrawButton(TEXT("+"), CenterX + 214.f, Y, 46.f, 42.f, EAction::Adjust, true, Index, 1, 1.6f);
        Y += 58.f;
    }

    Y += 14.f;
    DrawButton(TEXT("Start"), CenterX - 140.f, Y, 280.f, 50.f, EAction::Start);
    DrawButton(TEXT("Back"), CenterX - 140.f, Y + 64.f, 280.f, 50.f, EAction::Back);
}

void AFormicidaeHUD::DrawSettingsScreen()
{
    const float CenterX = ScreenW * 0.5f;
    DrawLabelCentered(TEXT("Settings"), CenterX, ScreenH * 0.34f, Rgb(255, 245, 225), 2.2f);
    DrawLabelCentered(TEXT("Nothing to configure yet."), CenterX, ScreenH * 0.34f + 80.f, Rgb(200, 180, 150), 1.4f);
    DrawButton(TEXT("Back"), CenterX - 140.f, ScreenH * 0.34f + 150.f, 280.f, 50.f, EAction::Back);
}

void AFormicidaeHUD::DrawTopBar(bool bColonyView)
{
    const UWorld* World = GetWorld();
    const UColonyManager* Colony = World ? World->GetSubsystem<UColonyManager>() : nullptr;

    DrawRect(Rgb(0, 0, 0, 150), 0.f, 0.f, ScreenW, TopBarHeight);

    if (Colony && Colony->GetSettings())
    {
        const FString Summary = FString::Printf(TEXT("FOOD %d     ANTS %d     EGGS %d / %d     NURSERIES %d"),
            Colony->GetFood(), Colony->GetAntsAlive(), Colony->GetBroodRemaining().Num(),
            Colony->GetMaxBrood(), Colony->CountRooms(EColonyRoomType::Nursery));
        DrawLabel(Summary, 16.f, 12.f, Rgb(255, 245, 225), 1.3f);
    }

    const float ButtonH = TopBarHeight - 10.f;
    const float MenuW = 90.f;
    const float ViewW = 190.f;
    const float MenuX = ScreenW - 12.f - MenuW;
    DrawButton(TEXT("Menu"), MenuX, 5.f, MenuW, ButtonH, EAction::ToMenu, true, 0, 0, 1.2f);
    if (bColonyView)
    {
        DrawButton(TEXT("Surface (Tab)"), MenuX - 12.f - ViewW, 5.f, ViewW, ButtonH, EAction::ExitColony, true, 0, 0, 1.2f);
    }
    else
    {
        DrawButton(TEXT("Colony (Tab)"), MenuX - 12.f - ViewW, 5.f, ViewW, ButtonH, EAction::EnterColony, true, 0, 0, 1.2f);
    }
}

void AFormicidaeHUD::DrawSelectionRing(AActor* Target)
{
    const APlayerController* Controller = PlayerOwner;
    FVector2D Screen2D;
    if (!Controller || !Controller->ProjectWorldLocationToScreen(Target->GetActorLocation(), Screen2D, false))
    {
        return;
    }

    float Radius = 22.f;
    if (Target->IsA<AAntHome>())
    {
        Radius = 60.f;
    }
    else if (Target->IsA<AFoodSource>())
    {
        Radius = 40.f;
    }

    constexpr int32 Segments = 28;
    for (int32 Index = 0; Index < Segments; ++Index)
    {
        const float A0 = 2.f * PI * Index / Segments;
        const float A1 = 2.f * PI * (Index + 1) / Segments;
        DrawLine(Screen2D.X + FMath::Cos(A0) * Radius, Screen2D.Y + FMath::Sin(A0) * Radius,
            Screen2D.X + FMath::Cos(A1) * Radius, Screen2D.Y + FMath::Sin(A1) * Radius,
            Rgb(255, 255, 255), 2.f);
    }
}

void AFormicidaeHUD::DrawInspector(AActor* Target)
{
    const UWorld* World = GetWorld();
    const UColonyManager* Colony = World ? World->GetSubsystem<UColonyManager>() : nullptr;

    FString Title;
    TArray<FString> Lines;

    if (const AAntAgent* Ant = Cast<AAntAgent>(Target))
    {
        Title = TEXT("Ant");
        Lines.Add(FString::Printf(TEXT("State: %s"),
            Ant->GetState() == EAntState::Returning ? TEXT("returning home") : TEXT("exploring")));
        Lines.Add(FString::Printf(TEXT("Carrying: %d food"), Ant->GetCarried()));
        Lines.Add(FString::Printf(TEXT("Trips completed: %d"), Ant->GetTripCount()));
    }
    else if (const AFoodSource* Source = Cast<AFoodSource>(Target))
    {
        Title = TEXT("Food source");
        Lines.Add(FString::Printf(TEXT("Remaining: %d / %d"), Source->GetAmount(), Source->MaxAmount));
        Lines.Add(FString::Printf(TEXT("Distance to nest: %.0f"), FVector::Dist2D(Source->GetActorLocation(), FVector::ZeroVector)));
    }
    else if (const AAntHome* Home = Cast<AAntHome>(Target))
    {
        Title = TEXT("Colony nest");
        Lines.Add(FString::Printf(TEXT("Food delivered: %d"), Home->GetStored()));
        if (Colony)
        {
            Lines.Add(FString::Printf(TEXT("Ants: %d   Eggs: %d"), Colony->GetAntsAlive(), Colony->GetBroodRemaining().Num()));
        }
        Lines.Add(TEXT("Right-click to enter the colony"));
    }
    else
    {
        return;
    }

    const float PanelW = 340.f;
    const float PanelH = 56.f + 26.f * Lines.Num();
    const float X = 16.f;
    const float Y = ScreenH - PanelH - 16.f;
    DrawRect(Rgb(0, 0, 0, 170), X, Y, PanelW, PanelH);
    DrawLabel(Title, X + 14.f, Y + 10.f, Rgb(240, 200, 120), 1.6f);
    float LineY = Y + 44.f;
    for (const FString& Line : Lines)
    {
        DrawLabel(Line, X + 14.f, LineY, Rgb(255, 245, 225), 1.2f);
        LineY += 26.f;
    }
}

void AFormicidaeHUD::DrawExploration()
{
    AActor* Selected = nullptr;
    if (const AFormicidaePlayerController* Controller = Cast<AFormicidaePlayerController>(PlayerOwner))
    {
        Selected = Controller->GetSelected();
    }

    if (Selected)
    {
        DrawSelectionRing(Selected);
        DrawInspector(Selected);
    }

    const FString Hint = TEXT("Left click: inspect     Right drag / WASD: pan     Wheel: zoom     Right click the nest: enter colony");
    float TextW = 0.f;
    float TextH = 0.f;
    GetTextSize(Hint, TextW, TextH, nullptr, 1.1f);
    DrawRect(Rgb(0, 0, 0, 120), ScreenW * 0.5f - TextW * 0.5f - 12.f, ScreenH - TextH - 22.f, TextW + 24.f, TextH + 12.f);
    DrawLabelCentered(Hint, ScreenW * 0.5f, ScreenH - TextH - 16.f, Rgb(255, 245, 225), 1.1f);
}

void AFormicidaeHUD::DrawColonyView()
{
    const UWorld* World = GetWorld();
    const UColonyManager* Colony = World ? World->GetSubsystem<UColonyManager>() : nullptr;
    const UColonySettings* Settings = Colony ? Colony->GetSettings() : nullptr;
    if (!Colony || !Settings)
    {
        return;
    }

    const float W = ScreenW;
    const float H = ScreenH;
    const float GrassY = H * 0.17f;
    const float GrassH = 14.f;
    const float EarthY = GrassY + GrassH;
    const float TunnelY = H * 0.30f;
    const float TunnelH = 36.f;
    const float RoomTop = H * 0.42f;
    const float RoomBottom = H * 0.90f;
    const float RoomHeight = RoomBottom - RoomTop;
    const float Left = W * 0.04f;
    const float Span = W * 0.92f;
    const float Time = World->GetTimeSeconds();

    const FLinearColor Tunnel = Rgb(40, 28, 20);

    DrawRect(Rgb(150, 200, 230), 0.f, 0.f, W, GrassY);
    DrawRect(Rgb(70, 150, 60), 0.f, GrassY, W, GrassH);
    DrawRect(Rgb(84, 56, 36), 0.f, EarthY, W, H - EarthY);

    DrawRect(Tunnel, W * 0.5f - 20.f, EarthY, 40.f, TunnelY - EarthY);
    DrawRect(Tunnel, Left, TunnelY, Span, TunnelH);

    const int32 Nurseries = Colony->CountRooms(EColonyRoomType::Nursery);
    const int32 MaxSlots = 1 + FMath::Max(Settings->MaxNurseries, 1);
    const float SlotW = Span / MaxSlots;
    const float RoomGap = 16.f;
    const float RoomW = SlotW - RoomGap;
    auto SlotX = [&](int32 Slot) { return Left + SlotW * Slot + RoomGap * 0.5f; };

    const bool bCanShowBuild = Nurseries < Settings->MaxNurseries;
    const int32 UsedSlots = 1 + Nurseries + (bCanShowBuild ? 1 : 0);
    for (int32 Slot = 0; Slot < UsedSlots; ++Slot)
    {
        DrawRect(Tunnel, SlotX(Slot) + RoomW * 0.5f - 14.f, TunnelY + TunnelH, 28.f, RoomTop - TunnelY - TunnelH);
    }

    // Food store, always slot 0.
    {
        const float X = SlotX(0);
        DrawRect(Rgb(190, 160, 100), X, RoomTop, RoomW, RoomHeight);
        const float PileMax = RoomHeight - 70.f;
        const float Capacity = FMath::Max(2.f * Settings->FoodPerAnt, 1.f);
        const float PileHeight = FMath::Max(PileMax * FMath::Clamp(Colony->GetFood() / Capacity, 0.f, 1.f), 2.f);
        DrawRect(Rgb(240, 200, 60), X + RoomW * 0.1f, RoomBottom - 8.f - PileHeight, RoomW * 0.8f, PileHeight);
        DrawRect(Rgb(220, 50, 50), X + RoomW * 0.05f, RoomBottom - 8.f - PileMax * 0.5f, RoomW * 0.9f, 3.f);
        DrawLabel(TEXT("Food store"), X + 10.f, RoomTop + 8.f, FLinearColor::Black, 1.3f);
        DrawLabel(FString::Printf(TEXT("Food: %d  (ant at %d)"), Colony->GetFood(), Settings->FoodPerAnt),
            X + 10.f, RoomTop + 32.f, FLinearColor::Black, 1.1f);
    }

    // Nurseries, slots 1..N.
    const TArray<float>& Brood = Colony->GetBroodRemaining();
    const int32 PerNursery = FMath::Max(Settings->MaxBrood, 1);
    for (int32 Index = 0; Index < Nurseries; ++Index)
    {
        const float X = SlotX(1 + Index);
        DrawRect(Rgb(215, 185, 150), X, RoomTop, RoomW, RoomHeight);

        const int32 FirstEgg = Index * PerNursery;
        const int32 EggsHere = FMath::Clamp(Brood.Num() - FirstEgg, 0, PerNursery);
        DrawLabel(FString::Printf(TEXT("Nursery %d"), Index + 1), X + 10.f, RoomTop + 8.f, FLinearColor::Black, 1.3f);
        DrawLabel(FString::Printf(TEXT("Eggs: %d / %d"), EggsHere, PerNursery), X + 10.f, RoomTop + 32.f, FLinearColor::Black, 1.1f);

        const int32 Columns = FMath::Max(1, FMath::FloorToInt((RoomW - 20.f) / 56.f));
        for (int32 Egg = 0; Egg < EggsHere; ++Egg)
        {
            const float Progress = 1.f - FMath::Clamp(Brood[FirstEgg + Egg] / FMath::Max(Settings->BroodSeconds, 0.01f), 0.f, 1.f);
            const float Size = 20.f + 30.f * Progress;
            const float EggX = X + 14.f + (Egg % Columns) * 56.f;
            const float EggY = RoomBottom - 14.f - Size - (Egg / Columns) * 60.f;
            DrawRect(Rgb(250, 250, 240), EggX, EggY, Size, Size);
        }
    }

    // Build slot.
    if (bCanShowBuild)
    {
        const float X = SlotX(1 + Nurseries);
        DrawRect(Rgb(60, 40, 26, 200), X, RoomTop, RoomW, RoomHeight);
        const float Cx = X + RoomW * 0.5f;
        const float Cy = RoomTop + RoomHeight * 0.5f;
        DrawButton(TEXT("+"), Cx - 32.f, Cy - 50.f, 64.f, 64.f, EAction::BuildNursery,
            Colony->CanBuildRoom(EColonyRoomType::Nursery), 0, 0, 3.f);
        DrawLabelCentered(TEXT("New nursery"), Cx, Cy + 26.f, Rgb(255, 245, 225), 1.3f);
        DrawLabelCentered(FString::Printf(TEXT("Cost: %d food"), Colony->GetRoomCost(EColonyRoomType::Nursery)),
            Cx, Cy + 52.f, Rgb(240, 200, 120), 1.2f);
        if (Colony->IsEggLaying() && !Colony->CanBuildRoom(EColonyRoomType::Nursery))
        {
            DrawLabelCentered(TEXT("Turn egg laying off to save up"), Cx, Cy + 78.f, Rgb(200, 180, 150), 1.0f);
        }
    }

    DrawButton(Colony->IsEggLaying() ? TEXT("Egg laying: ON") : TEXT("Egg laying: OFF"),
        16.f, TopBarHeight + 10.f, 220.f, 38.f, EAction::ToggleEggs, true, 0, 0, 1.2f);

    // Adults wandering the main tunnel.
    const int32 Adults = FMath::Min(Colony->GetAntsAlive(), MaxAdultsShown);
    for (int32 Index = 0; Index < Adults; ++Index)
    {
        const float T = 0.5f + 0.5f * FMath::Sin(Time * 0.5f + Index * 1.7f);
        const float X = Left + 10.f + T * (Span - 30.f);
        const float Y = TunnelY + TunnelH * 0.5f + FMath::Sin(Time * 1.3f + Index * 2.9f) * 10.f - 3.f;
        DrawRect(Rgb(230, 120, 30), X, Y, 14.f, 7.f);
    }

    DrawLabelCentered(FString::Printf(TEXT("COLONY     ants %d     born %d"), Colony->GetAntsAlive(), Colony->GetAntsBorn()),
        W * 0.5f, TopBarHeight + 14.f, FLinearColor::Black, 1.5f);
    DrawLabelCentered(TEXT("The surface keeps running while you are here."), W * 0.5f, H - 28.f, Rgb(255, 245, 225), 1.1f);
}
