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
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Product Info")
    FString ProductName;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Product Info")
    TSoftObjectPtr<UTexture2D> Thumbnail;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Product Info")
    TSoftObjectPtr<UStaticMesh> MainMesh;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Product Info")
    TArray<TSoftObjectPtr<UStaticMesh>> ModularMeshes;
};