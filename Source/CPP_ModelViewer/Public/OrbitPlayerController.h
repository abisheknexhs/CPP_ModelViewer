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

    void OnTouchPressed(ETouchIndex::Type FingerIndex, FVector Location);
    void OnTouchMoved(ETouchIndex::Type FingerIndex, FVector Location);
    void OnTouchReleased(ETouchIndex::Type FingerIndex, FVector Location);

    TMap<ETouchIndex::Type, FVector2D> ActiveTouchPositions;
    TMap<ETouchIndex::Type, FVector2D> InitialTouchPositions; // Stores exact press point

    bool bPinchActive = false;
    ETouchIndex::Type PinchFinger1 = ETouchIndex::Touch1;
    ETouchIndex::Type PinchFinger2 = ETouchIndex::Touch2;
    FVector2D PinchFinger1Position = FVector2D::ZeroVector;
    FVector2D PinchFinger2Position = FVector2D::ZeroVector;
    FVector2D PreviousPinchCenter = FVector2D::ZeroVector;
    float PinchPreviousDistance = 0.0f;
    const float PinchDeadzone = 10.0f;
    const float TapThreshold = 25.0f; // Tap vs Drag threshold in pixels

    TSet<ETouchIndex::Type> UIBlockedFingers;

    void TryStartPinch();
    void EndPinch();
    void ProcessPinchDelta();
    bool IsTouchOverUI(ETouchIndex::Type FingerIndex, const FVector2D& ScreenPosition);
    void NotifyModelManagerOfInteraction();
};