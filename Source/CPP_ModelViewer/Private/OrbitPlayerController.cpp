// Copyright Epic Games, Inc. All Rights Reserved.

#include "OrbitPlayerController.h"
#include "OrbitCameraPawn.h"
#include "ModelManager.h"
#include "Kismet/GameplayStatics.h"

void AOrbitPlayerController::BeginPlay()
{
    Super::BeginPlay();

    // Ensure UMG can receive touch (important for Android)
    bShowMouseCursor = false;
    bEnableTouchEvents = true;
    bEnableTouchOverEvents = true;
    bEnableClickEvents = true;

    // Bind touch events
    InputComponent->BindTouch(IE_Pressed, this, &AOrbitPlayerController::OnTouchPressed);
    InputComponent->BindTouch(IE_Repeat, this, &AOrbitPlayerController::OnTouchMoved);
    InputComponent->BindTouch(IE_Released, this, &AOrbitPlayerController::OnTouchReleased);
}

// ── Touch Pressed ──
void AOrbitPlayerController::OnTouchPressed(ETouchIndex::Type FingerIndex, FVector Location)
{
    FVector2D ScreenPos(Location.X, Location.Y);

    // Check UI
    if (IsTouchOverUI(FingerIndex, ScreenPos))
    {
        UIBlockedFingers.Add(FingerIndex);
        return;
    }

    // Track the finger at its starting position
    ActiveTouchPositions.Add(FingerIndex, ScreenPos);

    // If two fingers are down, start pinch
    if (!bPinchActive && ActiveTouchPositions.Num() >= 2)
    {
        TryStartPinch();
    }

    NotifyModelManagerOfInteraction();
}

// ── Touch Moved (IE_Repeat, every frame while held) ──
void AOrbitPlayerController::OnTouchMoved(ETouchIndex::Type FingerIndex, FVector Location)
{
    if (UIBlockedFingers.Contains(FingerIndex)) return;
    if (!ActiveTouchPositions.Contains(FingerIndex)) return;

    FVector2D NewPos(Location.X, Location.Y);
    FVector2D OldPos = ActiveTouchPositions[FingerIndex];
    FVector2D Delta = NewPos - OldPos;

    // Update stored position
    ActiveTouchPositions[FingerIndex] = NewPos;

    // ── Pinch (two-finger zoom) ──
    if (bPinchActive && (FingerIndex == PinchFinger1 || FingerIndex == PinchFinger2))
    {
        if (FingerIndex == PinchFinger1) PinchFinger1Position = NewPos;
        else                             PinchFinger2Position = NewPos;

        ProcessPinchDelta();
        NotifyModelManagerOfInteraction();
        return;
    }

    // ── Single-finger orbit ──
    if (ActiveTouchPositions.Num() == 1 && !bPinchActive)
    {
        if (AOrbitCameraPawn* CameraPawn = Cast<AOrbitCameraPawn>(GetPawn()))
        {
            CameraPawn->HandleTouchOrbit(Delta);
        }
        NotifyModelManagerOfInteraction();
    }
    // ── Two-finger pan (only if pinch hasn't claimed the fingers) ──
    else if (ActiveTouchPositions.Num() >= 2 && !bPinchActive)
    {
        // Average deltas across active fingers
        FVector2D AvgDelta = FVector2D::ZeroVector;
        int32 Count = 0;
        for (const TPair<ETouchIndex::Type, FVector2D>& Pair : ActiveTouchPositions)
        {
            // We don't have previous positions for other fingers here,
            // so use only this finger's delta as approximation when only 2 are active.
            if (Pair.Key == FingerIndex)
            {
                AvgDelta += Delta;
                Count++;
            }
        }
        if (Count > 0)
        {
            AvgDelta /= Count;
            if (AOrbitCameraPawn* CameraPawn = Cast<AOrbitCameraPawn>(GetPawn()))
            {
                CameraPawn->HandleTouchPan(AvgDelta);
            }
        }
        NotifyModelManagerOfInteraction();
    }
}

// ── Touch Released ──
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

// ── Pinch helpers ──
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
    bPinchActive = true;
}

void AOrbitPlayerController::EndPinch()
{
    bPinchActive = false;
    PinchPreviousDistance = 0.0f;

    // If one finger remains, keep it as the orbit finger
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

// ── UI Blocking (basic — see comment) ──
bool AOrbitPlayerController::IsTouchOverUI(ETouchIndex::Type FingerIndex, const FVector2D& ScreenPosition)
{
    // UMG widgets with Visibility=Visible (or SelfHitTestInvisible with interactive children)
    // automatically consume touches before they reach the PlayerController.
    // So in most cases, this returns false — UMG has already filtered.
    //
    // If you add fullscreen overlays that should block camera input but not capture it,
    // set their Visibility to "Visible" and add a UMG OnTouchBegin handler that does nothing.
    return false;
}

// ── Interaction notification ──
void AOrbitPlayerController::NotifyModelManagerOfInteraction()
{
    if (AModelManager* MM = Cast<AModelManager>(
        UGameplayStatics::GetActorOfClass(GetWorld(), AModelManager::StaticClass())))
    {
        MM->NotifyUserInteraction();
    }
}