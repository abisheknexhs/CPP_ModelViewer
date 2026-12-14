// Copyright Epic Games, Inc. All Rights Reserved.

#include "OrbitCameraPawn.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "Kismet/GameplayStatics.h"

AOrbitCameraPawn::AOrbitCameraPawn()
{
    PrimaryActorTick.bCanEverTick = true;

    USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    RootComponent = Root;

    SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
    SpringArm->SetupAttachment(RootComponent);
    SpringArm->TargetArmLength = 500.0f;
    SpringArm->bEnableCameraLag = true;
    SpringArm->CameraLagSpeed = 10.0f;
    SpringArm->bEnableCameraRotationLag = true;
    SpringArm->CameraRotationLagSpeed = 12.0f;
    SpringArm->bDoCollisionTest = false;
    SpringArm->bUsePawnControlRotation = false;

    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);
    Camera->bUsePawnControlRotation = false;
    Camera->SetFieldOfView(60.0f);

    TargetZoomLength = 500.0f;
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

void AOrbitCameraPawn::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (bIsResetting)
    {
        SetActorLocation(FMath::VInterpTo(GetActorLocation(), TargetLocation, DeltaTime, ResetInterpSpeed));
        SpringArm->SetRelativeRotation(FMath::RInterpTo(SpringArm->GetRelativeRotation(), TargetRotation, DeltaTime, ResetInterpSpeed));
        SpringArm->TargetArmLength = FMath::FInterpTo(SpringArm->TargetArmLength, TargetArmLength, DeltaTime, ResetInterpSpeed);

        if (FVector::Dist(GetActorLocation(), TargetLocation) < 1.0f &&
            FMath::Abs(SpringArm->TargetArmLength - TargetArmLength) < 1.0f)
        {
            bIsResetting = false;
            TargetZoomLength = SpringArm->TargetArmLength;
        }
    }
    else
    {
        SpringArm->TargetArmLength = FMath::FInterpTo(SpringArm->TargetArmLength, TargetZoomLength, DeltaTime, 15.0f);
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

void AOrbitCameraPawn::HandleOrbit(const FInputActionValue& Value)
{
    bIsResetting = false;
    FVector2D Input = Value.Get<FVector2D>();
    FRotator Current = SpringArm->GetRelativeRotation();
    float NewYaw = Current.Yaw + Input.X * OrbitSpeed;
    float NewPitch = FMath::Clamp(Current.Pitch - Input.Y * OrbitSpeed, MinPitch, MaxPitch);
    SpringArm->SetRelativeRotation(FRotator(NewPitch, NewYaw, 0.0f));
}

void AOrbitCameraPawn::HandleZoom(const FInputActionValue& Value)
{
    bIsResetting = false;
    float ZoomDelta = Value.Get<float>();
    float NewLength = TargetZoomLength - (ZoomDelta * ZoomSensitivity * TargetZoomLength);
    TargetZoomLength = FMath::Clamp(NewLength, MinArmLength, MaxArmLength);
}

void AOrbitCameraPawn::HandlePan(const FInputActionValue& Value)
{
    bIsResetting = false;
    FVector2D Input = Value.Get<FVector2D>();
    float PanSpeed = SpringArm->TargetArmLength * PanSensitivity * 0.001f;
    FVector Right = SpringArm->GetRightVector() * -Input.X * PanSpeed;
    FVector Up = SpringArm->GetUpVector() * Input.Y * PanSpeed;
    AddActorWorldOffset(Right + Up);
}

void AOrbitCameraPawn::HandleTouchOrbit(const FVector2D& Delta)
{
    bIsResetting = false;

    FVector2D ViewportSize;
    GetWorld()->GetGameViewport()->GetViewportSize(ViewportSize);
    if (ViewportSize.Y <= 0) return;

    FVector2D NormalizedDelta = Delta / ViewportSize.Y;

    FRotator Current = SpringArm->GetRelativeRotation();
    float NewYaw = Current.Yaw + (NormalizedDelta.X * 360.0f * TouchOrbitSensitivity);
    float NewPitch = FMath::Clamp(Current.Pitch - (NormalizedDelta.Y * 360.0f * TouchOrbitSensitivity), MinPitch, MaxPitch);

    SpringArm->SetRelativeRotation(FRotator(NewPitch, NewYaw, 0.0f));
}

void AOrbitCameraPawn::HandlePinchZoom(float DeltaDistance)
{
    bIsResetting = false;

    FVector2D ViewportSize;
    GetWorld()->GetGameViewport()->GetViewportSize(ViewportSize);
    if (ViewportSize.X <= 0) return;

    float NormalizedDelta = DeltaDistance / ViewportSize.X;
    float ZoomSpeed = TargetZoomLength * 2.0f;

    TargetZoomLength = TargetZoomLength - (NormalizedDelta * ZoomSpeed * TouchZoomSensitivity);
    TargetZoomLength = FMath::Clamp(TargetZoomLength, MinArmLength, MaxArmLength);
}

void AOrbitCameraPawn::HandleTouchPan(const FVector2D& Delta)
{
    bIsResetting = false;

    FVector2D ViewportSize;
    GetWorld()->GetGameViewport()->GetViewportSize(ViewportSize);
    if (ViewportSize.Y <= 0) return;

    FVector2D NormalizedDelta = Delta / ViewportSize.Y;
    float PanSpeed = SpringArm->TargetArmLength * PanSensitivity * 10.0f * TouchPanSensitivity;

    FVector Right = SpringArm->GetRightVector() * -NormalizedDelta.X * PanSpeed;
    FVector Up = SpringArm->GetUpVector() * NormalizedDelta.Y * PanSpeed;

    AddActorWorldOffset(Right + Up);
}

void AOrbitCameraPawn::FrameModel(UStaticMeshComponent* TargetMesh, bool bAnimate)
{
    if (!TargetMesh || !TargetMesh->GetStaticMesh()) return;
    FrameBounds(TargetMesh->Bounds, bAnimate);
}

void AOrbitCameraPawn::FrameBounds(FBoxSphereBounds Bounds, bool bAnimate)
{
    TargetLocation = Bounds.Origin;

    float Radius = FMath::Max(Bounds.SphereRadius, 10.0f);
    Radius *= 1.2f;

    MinArmLength = Radius * 0.05f;
    MaxArmLength = Radius * 15.0f;

    TargetArmLength = FMath::Clamp(Radius * 2.5f, MinArmLength, MaxArmLength);
    TargetZoomLength = TargetArmLength;
    TargetRotation = FRotator(-15.0f, 0.0f, 0.0f);

    if (bAnimate)
    {
        bIsResetting = true;
    }
    else
    {
        bIsResetting = false;
        SetActorLocation(TargetLocation);
        SpringArm->SetRelativeRotation(TargetRotation);
        SpringArm->TargetArmLength = TargetArmLength;
    }
}

void AOrbitCameraPawn::ApplyZoomMultiplier(float Multiplier)
{
    TargetArmLength = FMath::Clamp(TargetArmLength * Multiplier, MinArmLength, MaxArmLength);
    TargetZoomLength = TargetArmLength;
    bIsResetting = true;
}