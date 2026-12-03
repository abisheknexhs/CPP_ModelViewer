// Copyright Epic Games, Inc. All Rights Reserved.

#include "OrbitPlayerController.h"
#include "OrbitCameraPawn.h"
#include "ModelManager.h"
#include "Kismet/GameplayStatics.h"

void AOrbitPlayerController::BeginPlay()
{
    Super::BeginPlay();

    SetVirtualJoystickVisibility(false);

    // Show the mouse cursor if we are testing on PC
#if PLATFORM_WINDOWS || PLATFORM_MAC || PLATFORM_LINUX
    bShowMouseCursor = true;

    // Set Input Mode to Game and UI so you can click buttons AND move the camera
    FInputModeGameAndUI InputMode;
    InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    InputMode.SetHideCursorDuringCapture(false);
    SetInputMode(InputMode);
#else
    // On Android (Mobile), hide the cursor
    bShowMouseCursor = false;
    SetInputMode(FInputModeGameAndUI());
#endif

    bEnableTouchEvents = true;
    bEnableTouchOverEvents = true;
    bEnableClickEvents = true;

    InputComponent->BindTouch(IE_Pressed, this, &AOrbitPlayerController::OnTouchPressed);
    InputComponent->BindTouch(IE_Repeat, this, &AOrbitPlayerController::OnTouchMoved);
    InputComponent->BindTouch(IE_Released, this, &AOrbitPlayerController::OnTouchReleased);
}

void AOrbitPlayerController::OnTouchPressed(ETouchIndex::Type FingerIndex, FVector Location)
{
    FVector2D ScreenPos(Location.X, Location.Y);

    // If the touch started on a UI button, block it from moving the camera
    if (IsTouchOverUI(FingerIndex, ScreenPos))
    {
        UIBlockedFingers.Add(FingerIndex);
        return;
    }

    // Record the new finger's starting position
    ActiveTouchPositions.Add(FingerIndex, ScreenPos);

    // If two fingers are now down, start the pinch/pan system
    if (!bPinchActive && ActiveTouchPositions.Num() >= 2)
    {
        TryStartPinch();
    }

    // Stop the turntable rotation
    NotifyModelManagerOfInteraction();
}

void AOrbitPlayerController::OnTouchMoved(ETouchIndex::Type FingerIndex, FVector Location)
{
    if (UIBlockedFingers.Contains(FingerIndex)) return; // Ignore touches on UI
    if (!ActiveTouchPositions.Contains(FingerIndex)) return;

    FVector2D NewPos(Location.X, Location.Y);
    FVector2D OldPos = ActiveTouchPositions[FingerIndex];
    FVector2D Delta = NewPos - OldPos; // How far the finger moved this frame

    // Update the stored position
    ActiveTouchPositions[FingerIndex] = NewPos;

    // ── Two-Finger Logic (Pan + Zoom) ──
    if (bPinchActive && (FingerIndex == PinchFinger1 || FingerIndex == PinchFinger2))
    {
        if (FingerIndex == PinchFinger1) PinchFinger1Position = NewPos;
        else                             PinchFinger2Position = NewPos;

        // Calculate the new center point between the two fingers
        FVector2D CurrentCenter = (PinchFinger1Position + PinchFinger2Position) * 0.5f;

        // Calculate how much the center point moved (this is the Pan)
        FVector2D PanDelta = CurrentCenter - PreviousPinchCenter;

        if (PanDelta.SquaredLength() > 0.1f) // Small deadzone to prevent jitter
        {
            if (AOrbitCameraPawn* CameraPawn = Cast<AOrbitCameraPawn>(GetPawn()))
            {
                CameraPawn->HandleTouchPan(PanDelta);
            }
            PreviousPinchCenter = CurrentCenter;
        }

        // Calculate Zoom
        ProcessPinchDelta();

        NotifyModelManagerOfInteraction();
        return;
    }

    // ── Single-Finger Logic (Orbit) ──
    if (ActiveTouchPositions.Num() == 1 && !bPinchActive)
    {
        if (AOrbitCameraPawn* CameraPawn = Cast<AOrbitCameraPawn>(GetPawn()))
        {
            CameraPawn->HandleTouchOrbit(Delta);
        }
        NotifyModelManagerOfInteraction();
    }
}

void AOrbitPlayerController::OnTouchReleased(ETouchIndex::Type FingerIndex, FVector Location)
{
    ActiveTouchPositions.Remove(FingerIndex);
    UIBlockedFingers.Remove(FingerIndex);

    if (bPinchActive && (FingerIndex == PinchFinger1 || FingerIndex == PinchFinger2))
    {
        EndPinch();
    }

    NotifyModelManagerOfInteraction();
}

void AOrbitPlayerController::TryStartPinch()
{
    if (ActiveTouchPositions.Num() < 2) return;

    TArray<ETouchIndex::Type> Fingers;
    ActiveTouchPositions.GetKeys(Fingers);

    // Lock onto the first two fingers we find
    PinchFinger1 = Fingers[0];
    PinchFinger2 = Fingers[1];
    PinchFinger1Position = ActiveTouchPositions[PinchFinger1];
    PinchFinger2Position = ActiveTouchPositions[PinchFinger2];

    PinchPreviousDistance = FVector2D::Distance(PinchFinger1Position, PinchFinger2Position);
    PreviousPinchCenter = (PinchFinger1Position + PinchFinger2Position) * 0.5f;

    bPinchActive = true;
}

void AOrbitPlayerController::EndPinch()
{
    bPinchActive = false;
    PinchPreviousDistance = 0.0f;

    // If the user lifts one finger, seamlessly transition back to orbit with the remaining finger
    if (ActiveTouchPositions.Num() == 1)
    {
        PinchFinger1 = ActiveTouchPositions.CreateConstIterator()->Key;
    }
}

void AOrbitPlayerController::ProcessPinchDelta()
{
    float CurrentDistance = FVector2D::Distance(PinchFinger1Position, PinchFinger2Position);
    float DeltaDistance = CurrentDistance - PinchPreviousDistance;

    if (FMath::Abs(DeltaDistance) < PinchDeadzone) return;

    if (AOrbitCameraPawn* CameraPawn = Cast<AOrbitCameraPawn>(GetPawn()))
    {
        CameraPawn->HandlePinchZoom(DeltaDistance);
    }
    PinchPreviousDistance = CurrentDistance;
}

bool AOrbitPlayerController::IsTouchOverUI(ETouchIndex::Type FingerIndex, const FVector2D& ScreenPosition)
{
    // Unreal's UMG system automatically blocks touches from reaching the PlayerController
    // if the widget has "Visible" or "Hit Test Invisible" enabled. 
    // Therefore, if we reach this code, the touch is on the 3D world, not the UI.
    return false;
}

void AOrbitPlayerController::NotifyModelManagerOfInteraction()
{
    // Find the ModelManager in the world and tell it the user is interacting
    // This stops the turntable from spinning while the user is moving the camera
    if (AModelManager* MM = Cast<AModelManager>(
        UGameplayStatics::GetActorOfClass(GetWorld(), AModelManager::StaticClass())))
    {
        MM->NotifyUserInteraction();
    }
}