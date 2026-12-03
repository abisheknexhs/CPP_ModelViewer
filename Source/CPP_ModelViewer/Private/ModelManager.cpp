// Copyright Epic Games, Inc. All Rights Reserved.

#include "ModelManager.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Blueprint/UserWidget.h"
#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"
#include "OrbitCameraPawn.h"

AModelManager::AModelManager()
{
    PrimaryActorTick.bCanEverTick = true;

    USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    RootComponent = Root;

    ModelMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ModelMesh"));
    ModelMeshComponent->SetupAttachment(RootComponent);
    ModelMeshComponent->SetMobility(EComponentMobility::Movable);
    ModelMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AModelManager::BeginPlay()
{
    Super::BeginPlay();

    // Pre-load all meshes so there is no lag when clicking Next/Previous
    for (int32 i = 0; i < ModelMeshes.Num(); i++)
    {
        if (!ModelMeshes[i].IsNull())
        {
            ModelMeshes[i].LoadSynchronous();
        }
    }

    if (ModelMeshes.Num() > 0)
        ShowModel(0);
}

void AModelManager::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    // If no user input for 'IdleDelay' seconds, spin the turntable
    if (bAutoRotate && (GetWorld()->GetTimeSeconds() - LastInteractionTime > IdleDelay))
    {
        AddActorLocalRotation(FRotator(0.0f, AutoRotateSpeed * DeltaTime, 0.0f));
    }
}

void AModelManager::NotifyUserInteraction()
{
    // Called by PlayerController whenever a finger touches the screen
    LastInteractionTime = GetWorld()->GetTimeSeconds();
}

void AModelManager::ShowModel(int32 Index)
{
    if (!ModelMeshes.IsValidIndex(Index)) return;

    UStaticMesh* Mesh = ModelMeshes[Index].LoadSynchronous();
    if (!Mesh)
    {
        UE_LOG(LogTemp, Warning, TEXT("ModelManager: Failed to load mesh at index %d"), Index);
        return;
    }

    ApplyModelToComponent(Mesh);
    SetActorRotation(FRotator::ZeroRotator); // Reset turntable rotation
    CurrentIndex = Index;

    FString DisplayName = ModelDisplayNames.IsValidIndex(Index)
        ? ModelDisplayNames[Index]
        : Mesh->GetName();
    UpdateModelNameUI(DisplayName);

    // Snap camera instantly when a NEW model is loaded
    if (AOrbitCameraPawn* CameraPawn = Cast<AOrbitCameraPawn>(UGameplayStatics::GetPlayerPawn(this, 0)))
    {
        CameraPawn->FrameModel(ModelMeshComponent, false);
    }
}

void AModelManager::ApplyModelToComponent(UStaticMesh* Mesh)
{
    if (!Mesh) return;
    ModelMeshComponent->SetStaticMesh(Mesh);
    CenterModelAtOrigin();
}

void AModelManager::CenterModelAtOrigin()
{
    if (!ModelMeshComponent->GetStaticMesh()) return;

    // 1. Scale to target size (e.g., 2 meters)
    FBoxSphereBounds Bounds = ModelMeshComponent->GetStaticMesh()->GetBounds();
    FVector Size = Bounds.BoxExtent * 2.0f;
    float MaxDim = FMath::Max3(Size.X, Size.Y, Size.Z);

    if (MaxDim > 0.001f)
    {
        float TargetSizeUU = TargetSizeMeters * 100.0f;
        float ScaleFactor = TargetSizeUU / MaxDim;
        ModelMeshComponent->SetRelativeScale3D(FVector(ScaleFactor));
    }

    // 2. Position the model so its bottom rests on the floor and it's centered
    FBoxSphereBounds ScaledBounds = ModelMeshComponent->Bounds;
    FVector Offset(
        -ScaledBounds.Origin.X,
        -ScaledBounds.Origin.Y,
        -ScaledBounds.Origin.Z - ScaledBounds.BoxExtent.Z
    );
    ModelMeshComponent->SetRelativeLocation(Offset);
}

void AModelManager::UpdateModelNameUI(const FString& Name)
{
    if (ModelNameWidgetClass && !ModelNameWidget)
    {
        ModelNameWidget = CreateWidget<UUserWidget>(GetWorld(), ModelNameWidgetClass);
        if (ModelNameWidget)
        {
            ModelNameWidget->AddToViewport();
            ModelNameTextBlock = Cast<UTextBlock>(
                ModelNameWidget->GetWidgetFromName(TEXT("ModelNameText")));
        }
    }

    if (ModelNameTextBlock)
        ModelNameTextBlock->SetText(FText::FromString(Name));
}

void AModelManager::NextModel()
{
    if (ModelMeshes.Num() == 0) return;
    ShowModel((CurrentIndex + 1) % ModelMeshes.Num());
}

void AModelManager::PreviousModel()
{
    if (ModelMeshes.Num() == 0) return;
    ShowModel((CurrentIndex - 1 + ModelMeshes.Num()) % ModelMeshes.Num());
}

void AModelManager::ResetView()
{
    SetActorRotation(FRotator::ZeroRotator); // Stop turntable

    // Trigger SMOOTH animated reset
    if (AOrbitCameraPawn* CameraPawn = Cast<AOrbitCameraPawn>(UGameplayStatics::GetPlayerPawn(this, 0)))
    {
        CameraPawn->FrameModel(ModelMeshComponent, true);
    }
}