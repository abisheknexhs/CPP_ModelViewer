// Copyright Epic Games, Inc. All Rights Reserved.

#include "ModelManager.h"
#include "ProductDataAsset.h"
#include "Components/StaticMeshComponent.h"
#include "Blueprint/UserWidget.h"
#include "Kismet/GameplayStatics.h"
#include "OrbitCameraPawn.h"

AModelManager::AModelManager()
{
    PrimaryActorTick.bCanEverTick = true;

    RootSceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
    RootComponent = RootSceneComponent;

    MainMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MainMesh"));
    MainMeshComponent->SetupAttachment(RootComponent);
    MainMeshComponent->SetVisibility(false);

    ModuleMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ModuleMesh"));
    ModuleMeshComponent->SetupAttachment(RootComponent);
    ModuleMeshComponent->SetVisibility(false);
}

void AModelManager::BeginPlay()
{
    Super::BeginPlay();

    // Open the menu when the game starts
    OpenMainMenu();
}

void AModelManager::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    bool bAnyMeshVisible = MainMeshComponent->IsVisible() || ModuleMeshComponent->IsVisible();

    if (bAutoRotate && bAnyMeshVisible && (GetWorld()->GetTimeSeconds() - LastInteractionTime > IdleDelay))
    {
        AddActorLocalRotation(FRotator(0.0f, AutoRotateSpeed * DeltaTime, 0.0f));
    }
}

void AModelManager::NotifyUserInteraction()
{
    LastInteractionTime = GetWorld()->GetTimeSeconds();
}

void AModelManager::OpenMainMenu()
{
    // 1. Unload any currently loaded 200MB assets to free RAM
    UnloadCurrentProduct();

    // 2. Hide the Viewer UI (Next/Prev/Reset buttons)
    if (MainUIWidget)
    {
        MainUIWidget->RemoveFromParent();
        MainUIWidget = nullptr;
    }

    // 3. Show the Main Menu UI
    if (MainMenuWidgetClass && !MainMenuWidget)
    {
        MainMenuWidget = CreateWidget<UUserWidget>(GetWorld(), MainMenuWidgetClass);
        if (MainMenuWidget)
        {
            MainMenuWidget->AddToViewport(10);
        }
    }
}

void AModelManager::LoadProductAsync(UProductDataAsset* ProductToLoad)
{
    if (!ProductToLoad) return;

    CurrentProduct = ProductToLoad;

    // HIDE THE MENU
    if (MainMenuWidget)
    {
        MainMenuWidget->RemoveFromParent();
        MainMenuWidget = nullptr;
    }

    // SHOW THE VIEWER UI (Buttons)
    if (MainUIClass && !MainUIWidget)
    {
        MainUIWidget = CreateWidget<UUserWidget>(GetWorld(), MainUIClass);
        if (MainUIWidget)
        {
            MainUIWidget->AddToViewport(10);
        }
    }

    // SHOW LOADING SCREEN
    if (LoadingScreenWidgetClass)
    {
        LoadingScreenWidget = CreateWidget<UUserWidget>(GetWorld(), LoadingScreenWidgetClass);
        if (LoadingScreenWidget)
        {
            LoadingScreenWidget->AddToViewport(999);
        }
    }

    MainMeshComponent->SetVisibility(false);
    ModuleMeshComponent->SetVisibility(false);

    TArray<FSoftObjectPath> AssetsToLoad;
    AssetsToLoad.Add(CurrentProduct->MainMesh.ToSoftObjectPath());

    for (const TSoftObjectPtr<UStaticMesh>& Module : CurrentProduct->ModularMeshes)
    {
        AssetsToLoad.Add(Module.ToSoftObjectPath());
    }

    CurrentLoadHandle = StreamableManager.RequestAsyncLoad(
        AssetsToLoad,
        FStreamableDelegate::CreateUObject(this, &AModelManager::OnProductLoaded)
    );
}

void AModelManager::OnProductLoaded()
{
    if (!CurrentProduct) return;

    UStaticMesh* LoadedMainMesh = Cast<UStaticMesh>(CurrentProduct->MainMesh.Get());
    if (LoadedMainMesh)
    {
        MainMeshComponent->SetStaticMesh(LoadedMainMesh);
    }

    CurrentModuleIndex = -1;

    if (LoadingScreenWidget)
    {
        LoadingScreenWidget->RemoveFromParent();
        LoadingScreenWidget = nullptr;
    }

    GetWorld()->GetTimerManager().SetTimerForNextTick(this, &AModelManager::FrameCameraOnLoadedMesh);
}

void AModelManager::FrameCameraOnLoadedMesh()
{
    if (!MainMeshComponent || !MainMeshComponent->GetStaticMesh()) return;

    FBoxSphereBounds LocalBounds = MainMeshComponent->GetStaticMesh()->GetBounds();
    FVector Size = LocalBounds.BoxExtent * 2.0f;
    float MaxDim = FMath::Max3(Size.X, Size.Y, Size.Z);

    if (MaxDim > 0.001f)
    {
        float TargetSizeUU = 1000.0f; // 10 meters
        float ScaleFactor = TargetSizeUU / MaxDim;
        MainMeshComponent->SetRelativeScale3D(FVector(ScaleFactor));

        FVector ScaledCenter = LocalBounds.Origin * ScaleFactor;
        FVector ScaledExtents = LocalBounds.BoxExtent * ScaleFactor;

        FVector Offset(
            -ScaledCenter.X,
            -ScaledCenter.Y,
            -ScaledCenter.Z - ScaledExtents.Z
        );
        MainMeshComponent->SetRelativeLocation(Offset);

        MainMeshComponent->UpdateBounds();
        MainMeshComponent->UpdateComponentToWorld();
    }

    UpdateMeshVisibility();

    if (AOrbitCameraPawn* CameraPawn = Cast<AOrbitCameraPawn>(UGameplayStatics::GetPlayerPawn(this, 0)))
    {
        CameraPawn->FrameModel(MainMeshComponent, false);
    }
}

void AModelManager::UnloadCurrentProduct()
{
    if (CurrentLoadHandle.IsValid())
    {
        CurrentLoadHandle->CancelHandle();
        CurrentLoadHandle.Reset();
    }

    if (CurrentProduct)
    {
        StreamableManager.Unload(CurrentProduct->MainMesh.ToSoftObjectPath());
        for (const TSoftObjectPtr<UStaticMesh>& Module : CurrentProduct->ModularMeshes)
        {
            StreamableManager.Unload(Module.ToSoftObjectPath());
        }
    }

    MainMeshComponent->SetStaticMesh(nullptr);
    MainMeshComponent->SetVisibility(false);
    ModuleMeshComponent->SetStaticMesh(nullptr);
    ModuleMeshComponent->SetVisibility(false);

    CurrentProduct = nullptr;
    CurrentModuleIndex = -1;
}

void AModelManager::ShowNextModule()
{
    if (!CurrentProduct) return;

    int32 TotalStates = CurrentProduct->ModularMeshes.Num() + 1;
    CurrentModuleIndex = (CurrentModuleIndex + 1) % TotalStates;

    UpdateMeshVisibility();
}

void AModelManager::ShowPreviousModule()
{
    if (!CurrentProduct) return;

    int32 TotalStates = CurrentProduct->ModularMeshes.Num() + 1;
    CurrentModuleIndex = (CurrentModuleIndex - 1 + TotalStates) % TotalStates;

    UpdateMeshVisibility();
}

void AModelManager::UpdateMeshVisibility()
{
    if (!CurrentProduct) return;

    bool bShowMainMesh = (CurrentModuleIndex == -1 || CurrentModuleIndex == CurrentProduct->ModularMeshes.Num());

    if (bShowMainMesh)
    {
        MainMeshComponent->SetVisibility(true);
        ModuleMeshComponent->SetVisibility(false);
    }
    else
    {
        MainMeshComponent->SetVisibility(false);
        ModuleMeshComponent->SetVisibility(true);

        UStaticMesh* ModuleMesh = Cast<UStaticMesh>(CurrentProduct->ModularMeshes[CurrentModuleIndex].Get());
        if (ModuleMesh)
        {
            ModuleMeshComponent->SetStaticMesh(ModuleMesh);
            ModuleMeshComponent->SetRelativeScale3D(MainMeshComponent->GetRelativeScale3D());
            ModuleMeshComponent->SetRelativeLocation(MainMeshComponent->GetRelativeLocation());

            ModuleMeshComponent->UpdateBounds();
            ModuleMeshComponent->UpdateComponentToWorld();
        }
    }
}

void AModelManager::ResetView()
{
    if (AOrbitCameraPawn* CameraPawn = Cast<AOrbitCameraPawn>(UGameplayStatics::GetPlayerPawn(this, 0)))
    {
        if (MainMeshComponent->IsVisible())
        {
            CameraPawn->FrameModel(MainMeshComponent, true);
        }
        else if (ModuleMeshComponent->IsVisible())
        {
            CameraPawn->FrameModel(ModuleMeshComponent, true);
        }
    }
}