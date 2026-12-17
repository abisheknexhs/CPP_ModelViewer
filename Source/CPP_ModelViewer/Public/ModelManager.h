// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/StreamableManager.h"
#include "TimerManager.h"
#include "ModelManager.generated.h"

class UStaticMeshComponent;
class UProductDataAsset;
class UStaticMesh;
class UUserWidget;
class UTextBlock;
class UWidgetComponent;
class UDirectionalLightComponent;
class USkyLightComponent;
class UPostProcessComponent;
class ALight;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnProductLoadedEvent);

UCLASS()
class CPP_MODELVIEWER_API AModelManager : public AActor
{
    GENERATED_BODY()

public:
    AModelManager();

    UFUNCTION(BlueprintCallable, Category = "Models")
    void LoadProductAsync(UProductDataAsset* ProductToLoad);

    UFUNCTION(BlueprintCallable, Category = "Models")
    void UnloadCurrentProduct();

    UFUNCTION(BlueprintCallable, Category = "Models")
    void ResetView();

    UFUNCTION(BlueprintCallable, Category = "Models")
    void OpenMainMenu();

    UFUNCTION(BlueprintCallable, Category = "Models")
    TArray<FString> GetModuleNames();

    UFUNCTION(BlueprintCallable, Category = "Models")
    void SelectModuleByIndex(int32 Index);

    UFUNCTION(BlueprintCallable, Category = "Models")
    void ToggleExplodedView();

    UFUNCTION(BlueprintCallable, Category = "Models")
    void ExitExplodedView();

    UFUNCTION(BlueprintCallable, Category = "Models")
    void IsolatePart(int32 Index);

    UFUNCTION(BlueprintCallable, Category = "Models")
    void ExitIsolation();

    bool GetIsExploded() const { return bIsExploded; }
    bool GetIsIsolated() const { return bIsIsolated; }
    const TArray<TObjectPtr<UStaticMeshComponent>>& GetExplodedMeshes() const { return ExplodedMeshes; }

    UPROPERTY(BlueprintAssignable, Category = "Events")
    FOnProductLoadedEvent OnProductLoadedEvent;

protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;

    UPROPERTY(VisibleAnywhere, Category = "Models")
    TObjectPtr<USceneComponent> RootSceneComponent;

    UPROPERTY(VisibleAnywhere, Category = "Models")
    TObjectPtr<UStaticMeshComponent> MainMeshComponent;

    UPROPERTY(VisibleAnywhere, Category = "Models")
    TObjectPtr<UStaticMeshComponent> ModuleMeshComponent;

    // ── Dedicated Exploded View Lighting Rig ──
    UPROPERTY(VisibleAnywhere, Category = "Exploded View|Lighting")
    TObjectPtr<UDirectionalLightComponent> ExplodedKeyLight;

    UPROPERTY(VisibleAnywhere, Category = "Exploded View|Lighting")
    TObjectPtr<UDirectionalLightComponent> ExplodedFillLight;

    UPROPERTY(VisibleAnywhere, Category = "Exploded View|Lighting")
    TObjectPtr<USkyLightComponent> ExplodedSkyLight;

    UPROPERTY(VisibleAnywhere, Category = "Exploded View|Lighting")
    TObjectPtr<UPostProcessComponent> ExplodedPostProcess;

    UPROPERTY(EditAnywhere, Category = "Exploded View|Lighting")
    bool bUseSeparateExplodedLighting = true;

    UPROPERTY(EditAnywhere, Category = "Exploded View|Lighting")
    float ExplodedKeyIntensity = 3.5f;

    UPROPERTY(EditAnywhere, Category = "Exploded View|Lighting")
    float ExplodedFillIntensity = 1.8f;

    UPROPERTY(EditAnywhere, Category = "Exploded View|Lighting")
    float ExplodedSkyIntensity = 1.2f;

    UPROPERTY(EditAnywhere, Category = "Exploded View|Lighting")
    float ExplodedExposureCompensation = 0.5f;

    // ── UI Variables ──
    UPROPERTY(EditAnywhere, Category = "UI")
    TSubclassOf<class UUserWidget> MainUIClass;

    UPROPERTY()
    TObjectPtr<UUserWidget> MainUIWidget;

    UPROPERTY()
    TObjectPtr<UTextBlock> ModelNameTextBlock;

    UPROPERTY(EditAnywhere, Category = "UI")
    TSubclassOf<class UUserWidget> LoadingScreenWidgetClass;

    UPROPERTY()
    TObjectPtr<UUserWidget> LoadingScreenWidget;

    UPROPERTY(EditAnywhere, Category = "UI")
    TSubclassOf<class UUserWidget> MainMenuWidgetClass;

    UPROPERTY()
    TObjectPtr<UUserWidget> MainMenuWidget;

    UPROPERTY(EditAnywhere, Category = "UI")
    TSubclassOf<class UUserWidget> ExplodedViewUIClass;

    UPROPERTY()
    TObjectPtr<UUserWidget> ExplodedViewUIWidget;

    // NEW: Text block cached from ExplodedViewUIWidget for isolation/exploded mode
    UPROPERTY()
    TObjectPtr<UTextBlock> ExplodedNameTextBlock;

    // ── Exploded View Settings ──
    UPROPERTY(EditAnywhere, Category = "Exploded View")
    TSubclassOf<class UUserWidget> PartLabelClass;

    UPROPERTY(EditAnywhere, Category = "Exploded View")
    float ExplodeSpacing = 300.0f;

    UPROPERTY(EditAnywhere, Category = "Exploded View")
    bool bShowExplodedLabels = false;

public:
    UPROPERTY(EditAnywhere, Category = "Turntable")
    bool bAutoRotate = true;

    UPROPERTY(EditAnywhere, Category = "Turntable")
    float AutoRotateSpeed = 8.0f;

    UPROPERTY(EditAnywhere, Category = "Turntable")
    float IdleDelay = 3.0f;

    float LastInteractionTime = -10.0f;

    UFUNCTION(BlueprintCallable, Category = "Turntable")
    void NotifyUserInteraction();

private:
    UPROPERTY()
    TObjectPtr<UProductDataAsset> CurrentProduct;

    int32 CurrentModuleIndex = -1;

    FStreamableManager StreamableManager;
    TSharedPtr<FStreamableHandle> CurrentLoadHandle;

    bool bIsExploded = false;
    bool bIsIsolated = false;

    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> ExplodedMeshes;

    UPROPERTY()
    TArray<TObjectPtr<UWidgetComponent>> ExplodedLabels;

    UPROPERTY()
    TArray<TObjectPtr<ALight>> SuppressedNormalLights;

    void OnProductLoaded();
    void FrameCameraOnLoadedMesh();
    void UpdateMeshVisibility();
    void UpdateCenterText(const FString& NewText);
    void UpdateExplodedText(const FString& NewText);
    void ClearExplodedView();
    FVector GetExplodedOffsetForIndex(int32 Index) const;
    void SetExplodedLightingEnabled(bool bEnable);
    FString GetModuleDisplayName(int32 ModuleIndex) const;
};