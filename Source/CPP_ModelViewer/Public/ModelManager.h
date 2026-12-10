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
    void ShowNextModule();

    UFUNCTION(BlueprintCallable, Category = "Models")
    void ShowPreviousModule();

    UFUNCTION(BlueprintCallable, Category = "Models")
    void ResetView();

    UFUNCTION(BlueprintCallable, Category = "Models")
    void OpenMainMenu();

    UFUNCTION(BlueprintCallable, Category = "Models")
    TArray<FString> GetModuleNames();

    UFUNCTION(BlueprintCallable, Category = "Models")
    void SelectModuleByIndex(int32 Index);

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

    void OnProductLoaded();
    void FrameCameraOnLoadedMesh();
    void UpdateMeshVisibility();

    // ADDED: Helper function to update the center text
    void UpdateCenterText(const FString& NewText);
};