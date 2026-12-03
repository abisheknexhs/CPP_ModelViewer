// Copyright Epic Games, Inc. All Rights Reserved.

#include "OrbitCameraPawn.h" // MUST BE FIRST
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"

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
    float NewLength = SpringArm->TargetArmLength - (ZoomDelta * ZoomSensitivity * SpringArm->TargetArmLength);
    SpringArm->TargetArmLength = FMath::Clamp(NewLength, MinArmLength, MaxArmLength);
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
    float TouchOrbitSpeed = 0.5f;
    FRotator Current = SpringArm->GetRelativeRotation();
    float NewYaw = Current.Yaw + Delta.X * TouchOrbitSpeed;
    float NewPitch = FMath::Clamp(Current.Pitch - Delta.Y * TouchOrbitSpeed, MinPitch, MaxPitch);
    SpringArm->SetRelativeRotation(FRotator(NewPitch, NewYaw, 0.0f));
}

void AOrbitCameraPawn::HandlePinchZoom(float DeltaDistance)
{
    bIsResetting = false;
    float NewLength = SpringArm->TargetArmLength - (DeltaDistance * ZoomSensitivity * 0.5f);
    SpringArm->TargetArmLength = FMath::Clamp(NewLength, MinArmLength, MaxArmLength);
}

void AOrbitCameraPawn::HandleTouchPan(const FVector2D& Delta)
{
    bIsResetting = false;
    float PanSpeed = SpringArm->TargetArmLength * PanSensitivity * 0.001f;
    FVector Right = SpringArm->GetRightVector() * -Delta.X * PanSpeed;
    FVector Up = SpringArm->GetUpVector() * -Delta.Y * PanSpeed;
    AddActorWorldOffset(Right + Up);
}

void AOrbitCameraPawn::FrameModel(UStaticMeshComponent* TargetMesh, bool bAnimate)
{
    if (!TargetMesh || !TargetMesh->GetStaticMesh()) return;

    FBoxSphereBounds Bounds = TargetMesh->Bounds;
    TargetLocation = Bounds.Origin;
    float Radius = FMath::Max(Bounds.SphereRadius, 1.0f);

    MinArmLength = Radius * 0.05f;
    MaxArmLength = Radius * 10.0f;

    TargetArmLength = FMath::Clamp(Radius * 2.5f, MinArmLength, MaxArmLength);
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