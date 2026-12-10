// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ProductDataAsset.generated.h"

class UStaticMesh;
class UTexture2D;

UCLASS()
class CPP_MODELVIEWER_API UProductDataAsset : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
    // The name displayed on the UI (e.g., "Hybrid Engine V8")
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Product Info")
    FString ProductName;

    // The image for the Main Menu button
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Product Info")
    TSoftObjectPtr<UTexture2D> Thumbnail;

    // The main 3D mesh of the product
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Product Info")
    TSoftObjectPtr<UStaticMesh> MainMesh;

    // The modular parts that will replace each other in order
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Product Info")
    TArray<TSoftObjectPtr<UStaticMesh>> ModularMeshes;

    // The readable names for the dropdown menu (MUST match the size of ModularMeshes)
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Product Info")
    TArray<FString> ModularMeshNames;
};