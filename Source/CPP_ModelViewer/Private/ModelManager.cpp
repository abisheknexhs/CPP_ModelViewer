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
    if (ModelMeshes.Num() > 0)
        ShowModel(0);
}

void AModelManager::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (bAutoRotate && (GetWorld()->GetTimeSeconds() - LastInteractionTime > IdleDelay))
    {
        AddActorLocalRotation(FRotator(0.0f, AutoRotateSpeed * DeltaTime, 0.0f));
    }
}

void AModelManager::NotifyUserInteraction()
{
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
    SetActorRotation(FRotator::ZeroRotator);
    CurrentIndex = Index;

    FString DisplayName = ModelDisplayNames.IsValidIndex(Index)
        ? ModelDisplayNames[Index]
        : Mesh->GetName();
    UpdateModelNameUI(DisplayName);

    if (AOrbitCameraPawn* CameraPawn = Cast<AOrbitCameraPawn>(UGameplayStatics::GetPlayerPawn(this, 0)))
    {
        CameraPawn->FrameModel(ModelMeshComponent);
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

    // 1. Scale to target size
    FBoxSphereBounds Bounds = ModelMeshComponent->GetStaticMesh()->GetBounds();
    FVector Size = Bounds.BoxExtent * 2.0f;
    float MaxDim = FMath::Max3(Size.X, Size.Y, Size.Z);

    if (MaxDim > 0.001f)
    {
        float TargetSizeUU = TargetSizeMeters * 100.0f;
        float ScaleFactor = TargetSizeUU / MaxDim;
        ModelMeshComponent->SetRelativeScale3D(FVector(ScaleFactor));
    }

    // 2. Sit on floor + center on X/Y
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
    SetActorRotation(FRotator::ZeroRotator);
    if (AOrbitCameraPawn* CameraPawn = Cast<AOrbitCameraPawn>(UGameplayStatics::GetPlayerPawn(this, 0)))
    {
        CameraPawn->FrameModel(ModelMeshComponent);
    }
}