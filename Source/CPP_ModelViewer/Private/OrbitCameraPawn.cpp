// Copyright Epic Games, Inc. All Rights Reserved.

#include "OrbitCameraPawn.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"

AOrbitCameraPawn::AOrbitCameraPawn()
{
    PrimaryActorTick.bCanEverTick = false;

    USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    RootComponent = Root;

    SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
    SpringArm->SetupAttachment(RootComponent);
    SpringArm->TargetArmLength = 500.0f;
    SpringArm->bEnableCameraLag = true;
    SpringArm->CameraLagSpeed = 10.0f;
    SpringArm->bEnableCameraRotationLag = true;
    SpringArm->CameraRotationLagSpeed = 12.0f;
    SpringArm->bDoCollisionTest = true;
    SpringArm->bUsePawnControlRotation = false;

    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);
    Camera->bUsePawnControlRotation = false;
    Camera->SetFieldOfView(60.0f);
}

void AOrbitCameraPawn::BeginPlay()
{
    Super::BeginPlay();

    if (APlayerController* PC = Cast<APlayerController>(GetController()))
    {
        if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
            ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
        {
            if (DefaultMappingContext)
                Subsystem->AddMappingContext(DefaultMappingContext, 0);
        }
    }
}

void AOrbitCameraPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);

    if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent))
    {
        if (OrbitAction)
            EnhancedInput->BindAction(OrbitAction, ETriggerEvent::Triggered, this, &AOrbitCameraPawn::HandleOrbit);
        if (ZoomAction)
            EnhancedInput->BindAction(ZoomAction, ETriggerEvent::Triggered, this, &AOrbitCameraPawn::HandleZoom);
        if (PanAction)
            EnhancedInput->BindAction(PanAction, ETriggerEvent::Triggered, this, &AOrbitCameraPawn::HandlePan);
    }
}

// ── Enhanced Input (desktop) ──
void AOrbitCameraPawn::HandleOrbit(const FInputActionValue& Value)
{
    FVector2D Input = Value.Get<FVector2D>();
    FRotator Current = SpringArm->GetRelativeRotation();

    float NewYaw = Current.Yaw + Input.X * OrbitSpeed;
    // Fixed inversion for mouse as well
    float NewPitch = FMath::Clamp(Current.Pitch - Input.Y * OrbitSpeed, MinPitch, MaxPitch);

    SpringArm->SetRelativeRotation(FRotator(NewPitch, NewYaw, 0.0f));
}

void AOrbitCameraPawn::HandleZoom(const FInputActionValue& Value)
{
    float ZoomDelta = Value.Get<float>();
    float NewLength = SpringArm->TargetArmLength - (ZoomDelta * ZoomSensitivity * SpringArm->TargetArmLength);
    SpringArm->TargetArmLength = FMath::Clamp(NewLength, MinArmLength, MaxArmLength);
}

void AOrbitCameraPawn::HandlePan(const FInputActionValue& Value)
{
    FVector2D Input = Value.Get<FVector2D>();
    float PanSpeed = SpringArm->TargetArmLength * PanSensitivity * 0.001f;

    FVector Right = SpringArm->GetRightVector() * -Input.X * PanSpeed;
    // Fixed inversion for mouse panning
    FVector Up = SpringArm->GetUpVector() * Input.Y * PanSpeed;

    AddActorWorldOffset(Right + Up);
}

// ── Touch handlers ──
void AOrbitCameraPawn::HandleTouchOrbit(const FVector2D& Delta)
{
    float TouchOrbitSpeed = 0.5f;
    FRotator Current = SpringArm->GetRelativeRotation();

    // Natural touch movement: dragging right moves camera left (orbits right)
    float NewYaw = Current.Yaw + Delta.X * TouchOrbitSpeed;

    // Natural touch movement: dragging up tilts camera up
    float NewPitch = FMath::Clamp(Current.Pitch - Delta.Y * TouchOrbitSpeed, MinPitch, MaxPitch);

    SpringArm->SetRelativeRotation(FRotator(NewPitch, NewYaw, 0.0f));
}

void AOrbitCameraPawn::HandlePinchZoom(float DeltaDistance)
{
    float NewLength = SpringArm->TargetArmLength - (DeltaDistance * ZoomSensitivity * 0.5f);
    SpringArm->TargetArmLength = FMath::Clamp(NewLength, MinArmLength, MaxArmLength);
}

void AOrbitCameraPawn::HandleTouchPan(const FVector2D& Delta)
{
    float PanSpeed = SpringArm->TargetArmLength * PanSensitivity * 0.001f;

    FVector Right = SpringArm->GetRightVector() * -Delta.X * PanSpeed;

    // FIXED: Changed to -Delta.Y to correct the inverted up/down panning
    FVector Up = SpringArm->GetUpVector() * -Delta.Y * PanSpeed;

    AddActorWorldOffset(Right + Up);
}

// ── Framing ──
void AOrbitCameraPawn::FrameModel(UStaticMeshComponent* TargetMesh)
{
    if (!TargetMesh || !TargetMesh->GetStaticMesh()) return;

    FBoxSphereBounds Bounds = TargetMesh->Bounds;
    SetActorLocation(Bounds.Origin);

    float Radius = FMath::Max(Bounds.SphereRadius, 1.0f);
    MinArmLength = Radius * 0.05f;
    MaxArmLength = Radius * 10.0f;

    float Framed = FMath::Clamp(Radius * 2.5f, MinArmLength, MaxArmLength);
    SpringArm->TargetArmLength = Framed;

    SpringArm->SetRelativeRotation(FRotator(-15.0f, 0.0f, 0.0f));
}