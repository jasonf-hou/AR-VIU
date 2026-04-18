// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "LidarPointCloudActor.h"
#include <LidarPointCloudShared.h>
#include "../../../Plugins/UDP-Unreal/Source/UDPWrapper/Public/UDPComponent.h"
#include "UDPLidarPointCloudActor.generated.h"

/**
 * 
 */
UCLASS()
class VARJOOPENXRGAME_API AUDPLidarPointCloudActor : public ALidarPointCloudActor
{
	GENERATED_UCLASS_BODY()
public:
	/** Please add a variable description */
	UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "Default")
	TObjectPtr<UUDPComponent> UDP;

	//UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (ExposeFunctionCategories = "Rendering,Components|LidarPointCloud", AllowPrivateAccess = "true"))
	//TObjectPtr<ULidarPointCloudComponent> BufferPointCloudComponent;


	UPROPERTY(BlueprintReadWrite, VisibleAnywhere, Category = "Default")
	FBox PointsBoundingBox;

	// TODO: Maybe a double buffer system
	/** Buffer to write new points into */
	UPROPERTY(BlueprintReadWrite, Transient, Category = "Default")
	TArray<FLidarPointCloudPoint> Points;

	/** Buffer to copy into and use to update the point cloud */
	UPROPERTY(BlueprintReadWrite, Transient, Category = "Default")
	TArray<FLidarPointCloudPoint> PointsBuffer;

	UFUNCTION(BlueprintCallable, category = "UDP")
	bool UpdatePoints(TArray<uint8> byteArray);

	UFUNCTION(BlueprintCallable, category = "UDP")
	bool UpdatePointsLZ4(TArray<uint8> byteArray);

	UFUNCTION(BlueprintCallable, category = "Default")
	void GetFrontBuffer(TArray<FLidarPointCloudPoint>& Buffer) {
		Buffer = *FrontBuffer;
	}

	UFUNCTION(BlueprintCallable, category = "Default")
	void GetBackBuffer(TArray<FLidarPointCloudPoint>& Buffer) {
		Buffer = *BackBuffer;
	}

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Default")
	uint8 PointCloudThreshold;

	TArray<FLidarPointCloudPoint>* FrontBuffer;
	TArray<FLidarPointCloudPoint>* BackBuffer;
	UPROPERTY(BlueprintReadWrite, Transient, Category = "Default")

	TArray<uint8> Lz4Buffer;
	UPROPERTY(BlueprintReadWrite, Transient, Category = "Default")
	TArray<uint8> Lz4DecompressBuffer;
	bool bReceivingLz4;

	UFUNCTION(BlueprintCallable, category = "Default")
	void switchBuffer();
private:
	struct pcData{
		uint64 size;
		uint8 width;
		uint8 length;
		uint8 depth;

		void computeSize() {
			size = width * length * depth;
		}
	} mPcData;
};
