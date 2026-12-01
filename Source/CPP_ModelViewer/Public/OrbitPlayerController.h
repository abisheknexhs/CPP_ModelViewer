// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "OrbitPlayerController.generated.h"

UCLASS()
class CPP_MODELVIEWER_API AOrbitPlayerController : public APlayerController
{
    GENERATED_BODY()

protected:
    virtual void BeginPlay() override;

    // ── Touch Event Handlers ──
    void OnTouchPressed(ETouchIndex::Type FingerIndex, FVector Location);
    void OnTouchMoved(ETouchIndex::Type FingerIndex, FVector Location);
    void OnTouchReleased(ETouchIndex::Type FingerIndex, FVector Location);

    // ── Touch State ──
    TMap<ETouchIndex::Type, FVector2D> ActiveTouchPositions;

    // Pinch & Pan state
    bool bPinchActive = false;
    ETouchIndex::Type PinchFinger1 = ETouchIndex::Touch1;
    ETouchIndex::Type PinchFinger2 = ETouchIndex::Touch2;
    FVector2D PinchFinger1Position = FVector2D::ZeroVector;
    FVector2D PinchFinger2Position = FVector2D::ZeroVector;

    FVector2D PreviousPinchCenter = FVector2D::ZeroVector;

    float PinchPreviousDistance = 0.0f;
    const float PinchDeadzone = 5.0f;

    TSet<ETouchIndex::Type> UIBlockedFingers;

    // ── Helpers ──
    void TryStartPinch();
    void EndPinch();
    void ProcessPinchDelta();
    bool IsTouchOverUI(ETouchIndex::Type FingerIndex, const FVector2D& ScreenPosition);
    void NotifyModelManagerOfInteraction();
};