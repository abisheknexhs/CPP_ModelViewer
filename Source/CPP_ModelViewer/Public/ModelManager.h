// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ModelManager.generated.h"

class UStaticMeshComponent;
class UUserWidget;
class UTextBlock;
class UStaticMesh;

UCLASS()
class CPP_MODELVIEWER_API AModelManager : public AActor
{
    GENERATED_BODY()

public:
    AModelManager();

protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;

    // ── Models Array ──
    // TSoftObjectPtr only loads the mesh when needed, saving mobile memory
    UPROPERTY(EditAnywhere, Category = "Models")
    TArray<TSoftObjectPtr<UStaticMesh>> ModelMeshes;

    UPROPERTY(EditAnywhere, Category = "Models")
    TArray<FString> ModelDisplayNames;

    UPROPERTY(VisibleAnywhere, Category = "Models")
    TObjectPtr<UStaticMeshComponent> ModelMeshComponent;

    UPROPERTY(EditAnywhere, Category = "Models")
    float TargetSizeMeters = 2.0f;

    // ── Turntable Logic ──
    UPROPERTY(EditAnywhere, Category = "Turntable")
    bool bAutoRotate = true;

    UPROPERTY(EditAnywhere, Category = "Turntable")
    float AutoRotateSpeed = 8.0f;

    UPROPERTY(EditAnywhere, Category = "Turntable")
    float IdleDelay = 3.0f;

    // ── UI ──
    UPROPERTY(EditAnywhere, Category = "UI")
    TSubclassOf<UUserWidget> ModelNameWidgetClass;

    UPROPERTY()
    TObjectPtr<UUserWidget> ModelNameWidget;

    UPROPERTY()
    TObjectPtr<UTextBlock> ModelNameTextBlock;

public:
    UFUNCTION(BlueprintCallable, Category = "Models")
    void ShowModel(int32 Index);

    UFUNCTION(BlueprintCallable, Category = "Models")
    void NextModel();

    UFUNCTION(BlueprintCallable, Category = "Models")
    void PreviousModel();

    UFUNCTION(BlueprintCallable, Category = "Models")
    void ResetView();

    UFUNCTION(BlueprintCallable, Category = "Turntable")
    void NotifyUserInteraction();

private:
    int32 CurrentIndex = -1;
    float LastInteractionTime = -10.0f;

    void ApplyModelToComponent(UStaticMesh* Mesh);
    void CenterModelAtOrigin();
    void UpdateModelNameUI(const FString& Name);
};