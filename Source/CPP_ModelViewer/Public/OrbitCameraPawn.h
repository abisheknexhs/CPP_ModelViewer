// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "OrbitCameraPawn.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class UInputMappingContext;
class UInputAction;
struct FInputActionValue;

UCLASS()
class CPP_MODELVIEWER_API AOrbitCameraPawn : public APawn
{
    GENERATED_BODY()

public:
    AOrbitCameraPawn();

protected:
    virtual void BeginPlay() override;
    virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

    // ── Components ──
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
    TObjectPtr<USpringArmComponent> SpringArm;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
    TObjectPtr<UCameraComponent> Camera;

    // ── Enhanced Input (desktop testing only — optional) ──
    UPROPERTY(EditDefaultsOnly, Category = "Input")
    TObjectPtr<UInputMappingContext> DefaultMappingContext;

    UPROPERTY(EditDefaultsOnly, Category = "Input")
    TObjectPtr<UInputAction> OrbitAction;

    UPROPERTY(EditDefaultsOnly, Category = "Input")
    TObjectPtr<UInputAction> ZoomAction;

    UPROPERTY(EditDefaultsOnly, Category = "Input")
    TObjectPtr<UInputAction> PanAction;

    // ── Settings ──
    UPROPERTY(EditAnywhere, Category = "Camera Settings")
    float OrbitSpeed = 1.0f;

    UPROPERTY(EditAnywhere, Category = "Camera Settings")
    float ZoomSensitivity = 0.5f;

    UPROPERTY(EditAnywhere, Category = "Camera Settings")
    float PanSensitivity = 0.3f;

    UPROPERTY(EditAnywhere, Category = "Camera Settings")
    float MinArmLength = 50.0f;

    UPROPERTY(EditAnywhere, Category = "Camera Settings")
    float MaxArmLength = 1000.0f;

    UPROPERTY(EditAnywhere, Category = "Camera Settings")
    float MinPitch = -80.0f;

    UPROPERTY(EditAnywhere, Category = "Camera Settings")
    float MaxPitch = 80.0f;

public:
    // ── Called by OrbitPlayerController (touch) ──
    UFUNCTION(BlueprintCallable, Category = "Camera")
    void HandleTouchOrbit(const FVector2D& Delta);

    UFUNCTION(BlueprintCallable, Category = "Camera")
    void HandlePinchZoom(float DeltaDistance);

    UFUNCTION(BlueprintCallable, Category = "Camera")
    void HandleTouchPan(const FVector2D& Delta);

    // ── Called by ModelManager ──
    UFUNCTION(BlueprintCallable, Category = "Camera")
    void FrameModel(UStaticMeshComponent* TargetMesh);

private:
    // Enhanced Input handlers (desktop)
    void HandleOrbit(const FInputActionValue& Value);
    void HandleZoom(const FInputActionValue& Value);
    void HandlePan(const FInputActionValue& Value);
};