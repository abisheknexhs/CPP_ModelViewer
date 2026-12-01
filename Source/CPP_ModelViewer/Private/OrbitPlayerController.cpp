// Copyright Epic Games, Inc. All Rights Reserved.

#include "OrbitPlayerController.h" // <--- THIS MUST BE THE FIRST INCLUDE
#include "OrbitCameraPawn.h"
#include "ModelManager.h"
#include "Kismet/GameplayStatics.h"

void AOrbitPlayerController::BeginPlay()
{
    Super::BeginPlay();

    SetVirtualJoystickVisibility(false);

    bShowMouseCursor = false;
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

    if (IsTouchOverUI(FingerIndex, ScreenPos))
    {
        UIBlockedFingers.Add(FingerIndex);
        return;
    }

    ActiveTouchPositions.Add(FingerIndex, ScreenPos);

    if (!bPinchActive && ActiveTouchPositions.Num() >= 2)
    {
        TryStartPinch();
    }

    NotifyModelManagerOfInteraction();
}

void AOrbitPlayerController::OnTouchMoved(ETouchIndex::Type FingerIndex, FVector Location)
{
    if (UIBlockedFingers.Contains(FingerIndex)) return;
    if (!ActiveTouchPositions.Contains(FingerIndex)) return;

    FVector2D NewPos(Location.X, Location.Y);
    FVector2D OldPos = ActiveTouchPositions[FingerIndex];
    FVector2D Delta = NewPos - OldPos;

    ActiveTouchPositions[FingerIndex] = NewPos;

    if (bPinchActive && (FingerIndex == PinchFinger1 || FingerIndex == PinchFinger2))
    {
        if (FingerIndex == PinchFinger1) PinchFinger1Position = NewPos;
        else                             PinchFinger2Position = NewPos;

        FVector2D CurrentCenter = (PinchFinger1Position + PinchFinger2Position) * 0.5f;
        FVector2D PanDelta = CurrentCenter - PreviousPinchCenter;

        if (PanDelta.SquaredLength() > 0.1f)
        {
            if (AOrbitCameraPawn* CameraPawn = Cast<AOrbitCameraPawn>(GetPawn()))
            {
                CameraPawn->HandleTouchPan(PanDelta);
            }
            PreviousPinchCenter = CurrentCenter;
        }

        ProcessPinchDelta();
        NotifyModelManagerOfInteraction();
        return;
    }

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
    return false;
}

void AOrbitPlayerController::NotifyModelManagerOfInteraction()
{
    if (AModelManager* MM = Cast<AModelManager>(
        UGameplayStatics::GetActorOfClass(GetWorld(), AModelManager::StaticClass())))
    {
        MM->NotifyUserInteraction();
    }
}