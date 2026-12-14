// Copyright Epic Games, Inc. All Rights Reserved.

#include "OrbitPlayerController.h"
#include "OrbitCameraPawn.h"
#include "ModelManager.h"
#include "Components/StaticMeshComponent.h" 
#include "Kismet/GameplayStatics.h"

void AOrbitPlayerController::BeginPlay()
{
    Super::BeginPlay();

    SetVirtualJoystickVisibility(false);

#if PLATFORM_WINDOWS || PLATFORM_MAC || PLATFORM_LINUX
    bShowMouseCursor = true;
    FInputModeGameAndUI InputMode;
    InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    InputMode.SetHideCursorDuringCapture(false);
    SetInputMode(InputMode);
#else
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

    if (IsTouchOverUI(FingerIndex, ScreenPos))
    {
        UIBlockedFingers.Add(FingerIndex);
        return;
    }

    ActiveTouchPositions.Add(FingerIndex, ScreenPos);
    InitialTouchPositions.Add(FingerIndex, ScreenPos); // Save exact press point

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

    // Two-finger pinch/pan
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

    // Single-finger: wait until finger moves past TapThreshold before rotating
    if (ActiveTouchPositions.Num() == 1 && !bPinchActive)
    {
        if (InitialTouchPositions.Contains(FingerIndex))
        {
            FVector2D TotalMove = NewPos - InitialTouchPositions[FingerIndex];
            if (TotalMove.Size() < TapThreshold)
            {
                return; // Still a tap, do NOT rotate camera yet
            }
        }

        if (AOrbitCameraPawn* CameraPawn = Cast<AOrbitCameraPawn>(GetPawn()))
        {
            CameraPawn->HandleTouchOrbit(Delta);
        }
        NotifyModelManagerOfInteraction();
    }
}

void AOrbitPlayerController::OnTouchReleased(ETouchIndex::Type FingerIndex, FVector Location)
{
    if (!UIBlockedFingers.Contains(FingerIndex) && ActiveTouchPositions.Contains(FingerIndex) && !bPinchActive)
    {
        FVector2D StartPos = InitialTouchPositions.Contains(FingerIndex) ? InitialTouchPositions[FingerIndex] : ActiveTouchPositions[FingerIndex];
        FVector2D EndPos(Location.X, Location.Y);

        // Pure tap check using TotalMove from press point
        if (FVector2D::Distance(StartPos, EndPos) < TapThreshold)
        {
            AModelManager* MM = Cast<AModelManager>(UGameplayStatics::GetActorOfClass(GetWorld(), AModelManager::StaticClass()));

            // Only isolate if in Exploded View and NOT already isolated
            if (MM && MM->GetIsExploded() && !MM->GetIsIsolated())
            {
                FVector WorldLoc, WorldDir;
                if (DeprojectScreenPositionToWorld(StartPos.X, StartPos.Y, WorldLoc, WorldDir))
                {
                    FHitResult HitResult;
                    FVector End = WorldLoc + (WorldDir * 100000.0f);
                    FCollisionQueryParams Params;
                    Params.bTraceComplex = true;

                    if (GetWorld()->LineTraceSingleByChannel(HitResult, WorldLoc, End, ECC_Visibility, Params))
                    {
                        if (UStaticMeshComponent* HitMesh = Cast<UStaticMeshComponent>(HitResult.GetComponent()))
                        {
                            int32 PartIndex = MM->GetExplodedMeshes().Find(HitMesh);
                            if (PartIndex != INDEX_NONE)
                            {
                                MM->IsolatePart(PartIndex);
                            }
                        }
                    }
                }
            }
        }
    }

    ActiveTouchPositions.Remove(FingerIndex);
    InitialTouchPositions.Remove(FingerIndex);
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