// Copyright Epic Games, Inc. All Rights Reserved.

#include "ModelManager.h"
#include "ProductDataAsset.h"
#include "Components/StaticMeshComponent.h"
#include "Blueprint/UserWidget.h"
#include "Components/TextBlock.h"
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
    UnloadCurrentProduct();

    if (MainUIWidget)
    {
        MainUIWidget->RemoveFromParent();
        MainUIWidget = nullptr;
    }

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

    if (MainMenuWidget)
    {
        MainMenuWidget->RemoveFromParent();
        MainMenuWidget = nullptr;
    }

    if (MainUIClass)
    {
        if (!MainUIWidget)
        {
            MainUIWidget = CreateWidget<UUserWidget>(GetWorld(), MainUIClass);
        }

        if (MainUIWidget)
        {
            MainUIWidget->AddToViewport(10);

            if (!ModelNameTextBlock)
            {
                ModelNameTextBlock = Cast<UTextBlock>(MainUIWidget->GetWidgetFromName(TEXT("ModelNameText")));
            }

            // Set the initial text to the Product Name
            if (ModelNameTextBlock)
            {
                ModelNameTextBlock->SetText(FText::FromString(CurrentProduct->ProductName));
            }
        }
    }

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

    OnProductLoadedEvent.Broadcast();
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

        // UPDATE TEXT: Show Product Name when Full Mesh is visible
        UpdateCenterText(CurrentProduct->ProductName + " - Full Assembly");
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

            // UPDATE TEXT: Show the Module Name
            FString ModuleName = "";
            if (CurrentProduct->ModularMeshNames.IsValidIndex(CurrentModuleIndex) && !CurrentProduct->ModularMeshNames[CurrentModuleIndex].IsEmpty())
            {
                ModuleName = CurrentProduct->ModularMeshNames[CurrentModuleIndex];
            }
            else
            {
                ModuleName = "Module " + FString::FromInt(CurrentModuleIndex + 1);
            }

            UpdateCenterText(ModuleName);
        }
    }
}

void AModelManager::UpdateCenterText(const FString& NewText)
{
    if (ModelNameTextBlock)
    {
        ModelNameTextBlock->SetText(FText::FromString(NewText));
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

TArray<FString> AModelManager::GetModuleNames()
{
    TArray<FString> Names;
    if (!CurrentProduct) return Names;

    Names.Add("Full Assembly");

    for (int32 i = 0; i < CurrentProduct->ModularMeshes.Num(); i++)
    {
        if (CurrentProduct->ModularMeshNames.IsValidIndex(i) && !CurrentProduct->ModularMeshNames[i].IsEmpty())
        {
            Names.Add(CurrentProduct->ModularMeshNames[i]);
        }
        else if (CurrentProduct->ModularMeshes[i].IsValid())
        {
            Names.Add(CurrentProduct->ModularMeshes[i].GetAssetName());
        }
        else
        {
            Names.Add("Module " + FString::FromInt(i + 1));
        }
    }
    return Names;
}

void AModelManager::SelectModuleByIndex(int32 Index)
{
    if (!CurrentProduct) return;

    if (Index == 0)
    {
        CurrentModuleIndex = -1;
    }
    else
    {
        CurrentModuleIndex = Index - 1;
    }

    UpdateMeshVisibility();
}