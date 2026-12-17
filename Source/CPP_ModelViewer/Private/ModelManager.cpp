// Copyright Epic Games, Inc. All Rights Reserved.

#include "ModelManager.h"
#include "ProductDataAsset.h"
#include "Components/StaticMeshComponent.h"
#include "Blueprint/UserWidget.h"
#include "Components/TextBlock.h"
#include "Components/WidgetComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/Light.h"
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
    MainMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    ModuleMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ModuleMesh"));
    ModuleMeshComponent->SetupAttachment(RootComponent);
    ModuleMeshComponent->SetVisibility(false);
    ModuleMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    // Exploded Key Light
    ExplodedKeyLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("ExplodedKeyLight"));
    ExplodedKeyLight->SetupAttachment(RootComponent);
    ExplodedKeyLight->SetMobility(EComponentMobility::Movable);
    ExplodedKeyLight->SetUsingAbsoluteRotation(true);
    ExplodedKeyLight->SetRelativeRotation(FRotator(-50.0f, -35.0f, 0.0f));
    ExplodedKeyLight->SetIntensity(ExplodedKeyIntensity);
    ExplodedKeyLight->SetCastShadows(false);
    ExplodedKeyLight->SetVisibility(false);

    // Exploded Fill Light
    ExplodedFillLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("ExplodedFillLight"));
    ExplodedFillLight->SetupAttachment(RootComponent);
    ExplodedFillLight->SetMobility(EComponentMobility::Movable);
    ExplodedFillLight->SetUsingAbsoluteRotation(true);
    ExplodedFillLight->SetRelativeRotation(FRotator(-25.0f, 145.0f, 0.0f));
    ExplodedFillLight->SetIntensity(ExplodedFillIntensity);
    ExplodedFillLight->SetCastShadows(false);
    ExplodedFillLight->SetVisibility(false);

    // Exploded Sky Light
    ExplodedSkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("ExplodedSkyLight"));
    ExplodedSkyLight->SetupAttachment(RootComponent);
    ExplodedSkyLight->SetMobility(EComponentMobility::Movable);
    ExplodedSkyLight->SourceType = ESkyLightSourceType::SLS_CapturedScene;
    ExplodedSkyLight->Intensity = ExplodedSkyIntensity;
    ExplodedSkyLight->bLowerHemisphereIsBlack = false;
    ExplodedSkyLight->SetVisibility(false);

    // Exploded Post Process
    ExplodedPostProcess = CreateDefaultSubobject<UPostProcessComponent>(TEXT("ExplodedPostProcess"));
    ExplodedPostProcess->SetupAttachment(RootComponent);
    ExplodedPostProcess->bUnbound = true;
    ExplodedPostProcess->bEnabled = false;

    ExplodedPostProcess->Settings.bOverride_BloomIntensity = true;
    ExplodedPostProcess->Settings.BloomIntensity = 0.0f;

    ExplodedPostProcess->Settings.bOverride_AutoExposureMinBrightness = true;
    ExplodedPostProcess->Settings.AutoExposureMinBrightness = 1.0f;
    ExplodedPostProcess->Settings.bOverride_AutoExposureMaxBrightness = true;
    ExplodedPostProcess->Settings.AutoExposureMaxBrightness = 1.0f;

    ExplodedPostProcess->Settings.bOverride_AutoExposureBias = true;
    ExplodedPostProcess->Settings.AutoExposureBias = ExplodedExposureCompensation;
}

void AModelManager::BeginPlay()
{
    Super::BeginPlay();
    OpenMainMenu();
}

void AModelManager::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    bool bAnyMeshVisible = MainMeshComponent->IsVisible() || ModuleMeshComponent->IsVisible() || bIsExploded;

    if (!bIsIsolated && bAutoRotate && bAnyMeshVisible && (GetWorld()->GetTimeSeconds() - LastInteractionTime > IdleDelay))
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

    if (ExplodedViewUIWidget)
    {
        ExplodedViewUIWidget->RemoveFromParent();
        ExplodedViewUIWidget = nullptr;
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
    ClearExplodedView();
    SetExplodedLightingEnabled(false);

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
        float TargetSizeUU = 1000.0f;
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

        MainMeshComponent->UpdateComponentToWorld();
        MainMeshComponent->UpdateBounds();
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

    ClearExplodedView();
    SetExplodedLightingEnabled(false);

    if (ExplodedViewUIWidget)
    {
        ExplodedViewUIWidget->RemoveFromParent();
        ExplodedViewUIWidget = nullptr;
    }

    ExplodedNameTextBlock = nullptr;

    CurrentProduct = nullptr;
    CurrentModuleIndex = -1;
    bIsExploded = false;
    bIsIsolated = false;
}

void AModelManager::UpdateMeshVisibility()
{
    if (!CurrentProduct || bIsExploded) return;

    bool bShowMainMesh = (CurrentModuleIndex == -1 || CurrentModuleIndex == CurrentProduct->ModularMeshes.Num());

    if (bShowMainMesh)
    {
        MainMeshComponent->SetVisibility(true);
        ModuleMeshComponent->SetVisibility(false);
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

            ModuleMeshComponent->UpdateComponentToWorld();
            ModuleMeshComponent->UpdateBounds();

            FString ModuleName = GetModuleDisplayName(CurrentModuleIndex);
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
    UpdateExplodedText(NewText);
}

void AModelManager::UpdateExplodedText(const FString& NewText)
{
    if (ExplodedNameTextBlock)
    {
        ExplodedNameTextBlock->SetText(FText::FromString(NewText));
    }
}

void AModelManager::ResetView()
{
    if (bIsExploded)
    {
        if (bIsIsolated)
        {
            ExitIsolation();
        }
        else
        {
            ExitExplodedView();
        }
        return;
    }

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
        Names.Add(GetModuleDisplayName(i));
    }
    return Names;
}

FString AModelManager::GetModuleDisplayName(int32 ModuleIndex) const
{
    if (!CurrentProduct) return FString("Module");
    if (!CurrentProduct->ModularMeshes.IsValidIndex(ModuleIndex)) return FString("Module");

    if (CurrentProduct->ModularMeshNames.IsValidIndex(ModuleIndex) && !CurrentProduct->ModularMeshNames[ModuleIndex].IsEmpty())
    {
        return CurrentProduct->ModularMeshNames[ModuleIndex];
    }
    if (CurrentProduct->ModularMeshes[ModuleIndex].IsValid())
    {
        return CurrentProduct->ModularMeshes[ModuleIndex]->GetName();
    }
    return FString::Printf(TEXT("Module %d"), ModuleIndex + 1);
}

void AModelManager::SelectModuleByIndex(int32 Index)
{
    if (!CurrentProduct || bIsExploded) return;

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

FVector AModelManager::GetExplodedOffsetForIndex(int32 Index) const
{
    if (CurrentProduct && CurrentProduct->ExplodedOffsets.IsValidIndex(Index))
    {
        return CurrentProduct->ExplodedOffsets[Index];
    }
    return FVector(0.0f, 0.0f, (Index + 1) * ExplodeSpacing);
}

// ── DEDICATED EXPLODED VIEW LIGHTING ──

void AModelManager::SetExplodedLightingEnabled(bool bEnable)
{
    if (!bUseSeparateExplodedLighting) return;

    if (ExplodedKeyLight)
    {
        ExplodedKeyLight->SetIntensity(ExplodedKeyIntensity);
        ExplodedKeyLight->SetVisibility(bEnable);
    }
    if (ExplodedFillLight)
    {
        ExplodedFillLight->SetIntensity(ExplodedFillIntensity);
        ExplodedFillLight->SetVisibility(bEnable);
    }
    if (ExplodedSkyLight)
    {
        ExplodedSkyLight->Intensity = ExplodedSkyIntensity;
        ExplodedSkyLight->SetVisibility(bEnable);
        if (bEnable)
        {
            ExplodedSkyLight->RecaptureSky();
        }
    }
    if (ExplodedPostProcess)
    {
        ExplodedPostProcess->bEnabled = bEnable;
        ExplodedPostProcess->Settings.AutoExposureBias = ExplodedExposureCompensation;
        ExplodedPostProcess->SetVisibility(bEnable);
    }

    if (bEnable)
    {
        SuppressedNormalLights.Empty();

        TArray<AActor*> FoundLights;
        UGameplayStatics::GetAllActorsOfClass(GetWorld(), ALight::StaticClass(), FoundLights);

        for (AActor* Actor : FoundLights)
        {
            if (!Actor) continue;
            if (Actor == this || Actor->GetOwner() == this) continue;

            if (ALight* LightActor = Cast<ALight>(Actor))
            {
                if (ULightComponent* Comp = LightActor->GetLightComponent())
                {
                    if (Comp->IsVisible())
                    {
                        Comp->SetVisibility(false);
                        SuppressedNormalLights.Add(LightActor);
                    }
                }
            }
        }
    }
    else
    {
        for (ALight* LightActor : SuppressedNormalLights)
        {
            if (LightActor)
            {
                if (ULightComponent* Comp = LightActor->GetLightComponent())
                {
                    Comp->SetVisibility(true);
                }
            }
        }
        SuppressedNormalLights.Empty();
    }
}

// ── EXPLODED VIEW FLOW ──

void AModelManager::ToggleExplodedView()
{
    if (!CurrentProduct || !MainMeshComponent->GetStaticMesh()) return;

    if (bIsExploded)
    {
        ExitExplodedView();
        return;
    }

    MainMeshComponent->SetVisibility(false);
    ModuleMeshComponent->SetVisibility(false);

    MainMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ModuleMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    MainMeshComponent->RecreatePhysicsState();
    ModuleMeshComponent->RecreatePhysicsState();

    bIsExploded = true;
    bIsIsolated = false;

    SetExplodedLightingEnabled(true);

    if (MainUIWidget) MainUIWidget->SetVisibility(ESlateVisibility::Collapsed);

    if (ExplodedViewUIClass && !ExplodedViewUIWidget)
    {
        ExplodedViewUIWidget = CreateWidget<UUserWidget>(GetWorld(), ExplodedViewUIClass);
        if (ExplodedViewUIWidget)
        {
            ExplodedViewUIWidget->AddToViewport(10);

            // Cache the text block inside WBP_ExplodedViewUI
            ExplodedNameTextBlock = Cast<UTextBlock>(ExplodedViewUIWidget->GetWidgetFromName(TEXT("ExplodedNameText")));
            if (!ExplodedNameTextBlock)
            {
                ExplodedNameTextBlock = Cast<UTextBlock>(ExplodedViewUIWidget->GetWidgetFromName(TEXT("ModelNameText")));
            }
            if (!ExplodedNameTextBlock)
            {
                ExplodedNameTextBlock = Cast<UTextBlock>(ExplodedViewUIWidget->GetWidgetFromName(TEXT("PartNameText")));
            }
        }
    }

    FVector BaseLocation = MainMeshComponent->GetRelativeLocation();
    FVector BaseScale = MainMeshComponent->GetRelativeScale3D();

    for (int32 i = 0; i < CurrentProduct->ModularMeshes.Num(); i++)
    {
        UStaticMesh* Mesh = Cast<UStaticMesh>(CurrentProduct->ModularMeshes[i].Get());
        if (!Mesh) continue;

        UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
        Part->RegisterComponent();
        Part->AttachToComponent(RootSceneComponent, FAttachmentTransformRules::KeepRelativeTransform);
        Part->SetStaticMesh(Mesh);
        Part->SetRelativeScale3D(BaseScale);

        FVector Offset = GetExplodedOffsetForIndex(i);
        Part->SetRelativeLocation(BaseLocation + Offset);
        Part->SetVisibility(true);

        Part->UpdateComponentToWorld();

        Part->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Part->SetCollisionResponseToAllChannels(ECR_Ignore);
        Part->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
        Part->RecreatePhysicsState();

        Part->UpdateBounds();

        ExplodedMeshes.Add(Part);

        if (bShowExplodedLabels && PartLabelClass)
        {
            UWidgetComponent* Label = NewObject<UWidgetComponent>(this);
            Label->RegisterComponent();
            Label->AttachToComponent(Part, FAttachmentTransformRules::SnapToTargetIncludingScale);
            Label->SetWidgetClass(PartLabelClass);
            Label->SetWidgetSpace(EWidgetSpace::Screen);
            Label->SetDrawSize(FVector2D(400.f, 100.f));
            Label->SetRelativeLocation(FVector(0.f, 150.f, 0.f));
            Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);

            FString ModuleName = GetModuleDisplayName(i);

            GetWorld()->GetTimerManager().SetTimerForNextTick([Label, ModuleName]() {
                if (UUserWidget* LabelUI = Label->GetUserWidgetObject()) {
                    if (UTextBlock* Text = Cast<UTextBlock>(LabelUI->GetWidgetFromName(TEXT("PartText")))) {
                        Text->SetText(FText::FromString(ModuleName));
                    }
                }
                });
            ExplodedLabels.Add(Label);
        }
    }

    UpdateCenterText(CurrentProduct->ProductName + " - Exploded View");

    if (AOrbitCameraPawn* CameraPawn = Cast<AOrbitCameraPawn>(UGameplayStatics::GetPlayerPawn(this, 0)))
    {
        FBox TotalBox(ForceInit);
        for (UStaticMeshComponent* Mesh : ExplodedMeshes)
        {
            TotalBox += Mesh->Bounds.GetBox();
        }
        if (TotalBox.IsValid)
        {
            CameraPawn->FrameBounds(FBoxSphereBounds(TotalBox), true);
        }
    }
}

void AModelManager::ExitExplodedView()
{
    if (!bIsExploded) return;

    if (bIsIsolated)
    {
        ExitIsolation();
        return;
    }

    ClearExplodedView();
    bIsExploded = false;
    bIsIsolated = false;

    SetExplodedLightingEnabled(false);

    if (ExplodedViewUIWidget)
    {
        ExplodedViewUIWidget->RemoveFromParent();
        ExplodedViewUIWidget = nullptr;
        ExplodedNameTextBlock = nullptr;
    }

    if (MainUIWidget) MainUIWidget->SetVisibility(ESlateVisibility::Visible);

    UpdateMeshVisibility();

    if (AOrbitCameraPawn* CameraPawn = Cast<AOrbitCameraPawn>(UGameplayStatics::GetPlayerPawn(this, 0)))
    {
        if (MainMeshComponent->IsVisible())
            CameraPawn->FrameModel(MainMeshComponent, true);
        else if (ModuleMeshComponent->IsVisible())
            CameraPawn->FrameModel(ModuleMeshComponent, true);
    }
}

void AModelManager::ClearExplodedView()
{
    for (UStaticMeshComponent* Mesh : ExplodedMeshes)
    {
        if (Mesh) Mesh->DestroyComponent();
    }
    for (UWidgetComponent* Label : ExplodedLabels)
    {
        if (Label) Label->DestroyComponent();
    }
    ExplodedMeshes.Empty();
    ExplodedLabels.Empty();
}

void AModelManager::IsolatePart(int32 Index)
{
    if (!bIsExploded || Index < 0 || Index >= ExplodedMeshes.Num()) return;

    bIsIsolated = true;

    for (UStaticMeshComponent* Mesh : ExplodedMeshes)
    {
        Mesh->SetVisibility(false);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->RecreatePhysicsState();
    }
    for (UWidgetComponent* Label : ExplodedLabels)
    {
        Label->SetVisibility(false);
    }

    UStaticMeshComponent* SelectedPart = ExplodedMeshes[Index];
    SelectedPart->SetVisibility(true);
    SelectedPart->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SelectedPart->RecreatePhysicsState();

    SelectedPart->SetRelativeLocation(MainMeshComponent->GetRelativeLocation());
    SelectedPart->UpdateComponentToWorld();
    SelectedPart->UpdateBounds();

    // Get the exact module name and display it in Isolation Mode
    FString ModuleName = GetModuleDisplayName(Index);
    UpdateCenterText(ModuleName + " (Isolated)");

    if (AOrbitCameraPawn* CameraPawn = Cast<AOrbitCameraPawn>(UGameplayStatics::GetPlayerPawn(this, 0)))
    {
        CameraPawn->FrameModel(SelectedPart, true);
    }
}

void AModelManager::ExitIsolation()
{
    if (!bIsIsolated) return;

    bIsIsolated = false;

    FVector BaseLocation = MainMeshComponent->GetRelativeLocation();

    for (int32 i = 0; i < ExplodedMeshes.Num(); i++)
    {
        UStaticMeshComponent* Mesh = ExplodedMeshes[i];
        Mesh->SetVisibility(true);

        FVector Offset = GetExplodedOffsetForIndex(i);
        Mesh->SetRelativeLocation(BaseLocation + Offset);

        Mesh->UpdateComponentToWorld();

        Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
        Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
        Mesh->RecreatePhysicsState();

        Mesh->UpdateBounds();
    }

    for (UWidgetComponent* Label : ExplodedLabels)
    {
        Label->SetVisibility(bShowExplodedLabels);
    }

    UpdateCenterText(CurrentProduct->ProductName + " - Exploded View");

    if (AOrbitCameraPawn* CameraPawn = Cast<AOrbitCameraPawn>(UGameplayStatics::GetPlayerPawn(this, 0)))
    {
        FBox TotalBox(ForceInit);
        for (UStaticMeshComponent* Mesh : ExplodedMeshes)
        {
            TotalBox += Mesh->Bounds.GetBox();
        }
        if (TotalBox.IsValid)
        {
            CameraPawn->FrameBounds(FBoxSphereBounds(TotalBox), true);
        }
    }
}