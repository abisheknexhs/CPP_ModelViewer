// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h" // Required for ETouchIndex
#include "OrbitPlayerController.generated.h"

UCLASS()
class CPP_MODELVIEWER_API AOrbitPlayerController : public APlayerController
{
    GENERATED_BODY()

protected:
    virtual void BeginPlay() override;

    // ── Touch Event Handlers ──
    // These functions are bound to raw touch input events (Pressed, Moved, Released)
    void OnTouchPressed(ETouchIndex::Type FingerIndex, FVector Location);
    void OnTouchMoved(ETouchIndex::Type FingerIndex, FVector Location);
    void OnTouchReleased(ETouchIndex::Type FingerIndex, FVector Location);

    // ── Touch State Tracking ──
    // Keeps track of where each finger currently is on the screen
    TMap<ETouchIndex::Type, FVector2D> ActiveTouchPositions;

    // ── Pinch & Pan State ──
    bool bPinchActive = false;
    ETouchIndex::Type PinchFinger1 = ETouchIndex::Touch1;
    ETouchIndex::Type PinchFinger2 = ETouchIndex::Touch2;
    FVector2D PinchFinger1Position = FVector2D::ZeroVector;
    FVector2D PinchFinger2Position = FVector2D::ZeroVector;

    // Tracks the midpoint between two fingers to calculate panning
    FVector2D PreviousPinchCenter = FVector2D::ZeroVector;

    float PinchPreviousDistance = 0.0f;
    const float PinchDeadzone = 5.0f; // Prevents micro-jitters when pinching

    // Tracks fingers that started on a UI element (so they don't move the camera)
    TSet<ETouchIndex::Type> UIBlockedFingers;

    // ── Helper Functions ──
    void TryStartPinch();
    void EndPinch();
    void ProcessPinchDelta();
    bool IsTouchOverUI(ETouchIndex::Type FingerIndex, const FVector2D& ScreenPosition);
    void NotifyModelManagerOfInteraction();
};