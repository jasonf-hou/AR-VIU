// Fill out your copyright notice in the Description page of Project Settings.


#include "UDPLidarPointCloudActor.h"
#include <LidarPointCloud.h>
#include <string.h>
#include <json.h>

#if UE_BUILD_SHIPPING
#include "Compression/lz4.h"
#else 
#include "Runtime/TraceLog/Private/Trace/LZ4/lz4.c.inl"
#endif

inline FString CorrectBytesToString(const uint8* In, int32 Count)
{
	FString Result;
	Result.Empty(Count);

	while (Count)
	{
		int16 Value = *In;

		Result += TCHAR(Value);

		++In;
		Count--;
	}
	return Result;
}

const FString METADATA_DELIMITER(TEXT("\n"));
const uint16 STANDARD_PACKET_SIZE = 65000;


AUDPLidarPointCloudActor::AUDPLidarPointCloudActor(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer) 
{
	UDP = CreateDefaultSubobject<UUDPComponent>(TEXT("UDP Component"));
	//BufferPointCloudComponent = CreateDefaultSubobject<ULidarPointCloudComponent>(TEXT("Buffer Lidar Cloud Component"));
	FrontBuffer = &Points;
	BackBuffer = &PointsBuffer;
	bReceivingLz4 = false;
}

void AUDPLidarPointCloudActor::switchBuffer() {
	TArray<FLidarPointCloudPoint>* tmp = FrontBuffer;
	FrontBuffer = BackBuffer;
	BackBuffer = tmp;
}

bool AUDPLidarPointCloudActor::UpdatePointsLZ4(TArray<uint8> byteArray) {
	uint8* const byteArray_data = byteArray.GetData();
	FString str = CorrectBytesToString(byteArray_data, byteArray.Num());
	bool smallFrame = byteArray.Num() != STANDARD_PACKET_SIZE;
	// Ultrasound Frame Start
	if (!bReceivingLz4) {
		int32 metadataDelimIndex = str.Find(METADATA_DELIMITER);
		if (metadataDelimIndex != -1) {
			UE_LOG(LogTemp, Warning, TEXT("LZ4 Metadata Received"));
			FString metadataStr = str.Left(metadataDelimIndex);

			TSharedPtr<FJsonObject> JsonObject;
			TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(*metadataStr);
			int32 compressedLz4Size = 0;
			//UE_LOG(LogTemp, Warning, TEXT("test"));

			if (FJsonSerializer::Deserialize(Reader, JsonObject)) {
				auto shapeArrayField = JsonObject->GetArrayField(TEXT("shape"));
				uint8 width = static_cast<uint8>(shapeArrayField[0].Get()->AsNumber());
				uint8 length = static_cast<uint8>(shapeArrayField[1].Get()->AsNumber());
				uint8 depth = static_cast<uint8>(shapeArrayField[2].Get()->AsNumber());
				mPcData.width = static_cast<uint8>(width);
				mPcData.length = static_cast<uint8>(length);
				mPcData.depth = static_cast<uint8>(depth);
				UE_LOG(LogTemp, Warning, TEXT("width %d"), mPcData.width);
				UE_LOG(LogTemp, Warning, TEXT("length Size %d"), mPcData.length);
				UE_LOG(LogTemp, Warning, TEXT("depth Size %d"), mPcData.depth);
				mPcData.computeSize();
				UE_LOG(LogTemp, Warning, TEXT("buffer Size %d"), mPcData.size);

				Lz4Buffer.Empty();
				const size_t numElementsToMove = byteArray.Num() - (metadataDelimIndex + 1);
				Lz4Buffer.Reserve(mPcData.size + 64);
				Lz4Buffer.SetNum(numElementsToMove);
				uint8* const lz4Start = byteArray_data + metadataDelimIndex + 1;
				FMemory::Memmove(Lz4Buffer.GetData(), lz4Start, numElementsToMove);
				bReceivingLz4 = true;
			}
		}
	}
	// Ultrasound Frame
	else if (bReceivingLz4 && !smallFrame) {
		Lz4Buffer.Append(MoveTemp(byteArray));
	}
	// Ultrasound Frame End
	if (smallFrame && bReceivingLz4) {
		Lz4Buffer.Append(MoveTemp(byteArray));

		Lz4DecompressBuffer.Empty();
		Lz4DecompressBuffer.Reserve(mPcData.size + 2);
		Lz4DecompressBuffer.Init(0, mPcData.size);
		int DecompressedBytes = LZ4_decompress_safe(reinterpret_cast<const char*>(Lz4Buffer.GetData()), 
			reinterpret_cast<char*>(Lz4DecompressBuffer.GetData()), Lz4Buffer.Num(), mPcData.size);
		UE_LOG(LogTemp, Warning, TEXT("Decompressed Size %d"), DecompressedBytes);
		FrontBuffer->Empty();
		FrontBuffer->Reserve(mPcData.size + 2);
		
		uint8* const Lz4Data = Lz4DecompressBuffer.GetData();

		uint32 crc = FCrc::MemCrc32(Lz4Data, Lz4DecompressBuffer.Num());
		UE_LOG(LogTemp, Warning, TEXT("CRC %zu"), crc);
		// TODO: Potentially use a lock free queue and multithread this process
		int32 halfWidth = static_cast<int32>(mPcData.width >> 1);
		int32 width32 = static_cast<int32>(mPcData.width); // y
		int32 length32 = static_cast<int32>(mPcData.length); // x
		int32 halfDepth = static_cast<int32>(mPcData.depth >> 1); // z
		int32 halfLength = static_cast<int32>(mPcData.length >> 1); // x
		UE_LOG(LogTemp, Warning, TEXT("width32 %zu"), mPcData.width);
		UE_LOG(LogTemp, Warning, TEXT("length32 %zu"), mPcData.length);
		UE_LOG(LogTemp, Warning, TEXT("depth %zu"), mPcData.depth);
		UE_LOG(LogTemp, Warning, TEXT("half3 %zu"), halfLength);
		UE_LOG(LogTemp, Warning, TEXT("half4 %zu"), halfDepth);
		UE_LOG(LogTemp, Warning, TEXT("half5 %zu"), halfWidth);




		FVector3f min(1000,1000,1000), max(-1000,-1000,-1000);
		for (int32 index = 0; index < Lz4DecompressBuffer.Num(); ++index) {
			uint8 intensity = Lz4Data[index];
			if (intensity < 4)
				//UE_LOG(LogTemp, Warning, TEXT("Intensity %zu"), intensity);
				continue;
			int32 i = (index % width32) - halfWidth;
			//int32 i = 0;
			//if (width32 > 0) {
			//	int32 remainder = ((index % width32) + width32) % width32;
			//	i = remainder - halfWidth;
			//	UE_LOG(LogTemp, Warning, TEXT("Invalid i value: %d, Index: %d, remainder: %d"), i, index, remainder);
			//}

			int32 j = (index / width32) % length32 - halfLength;
			int32 k = (index / (width32 * length32)) - halfDepth;
			//auto& p = p_data[slice_index_in_points + local_index];
			FLidarPointCloudPoint newPoint;
			FVector3f newPos = FVector3f((float)j, (float)k, (float)-i);
			//UE_LOG(LogTemp, Warning, TEXT("I %zu"), i);
			//UE_LOG(LogTemp, Warning, TEXT("J %zu"), j);
			//UE_LOG(LogTemp, Warning, TEXT("K %zu"), k);



			min = min.ComponentMin(newPos);
			max = max.ComponentMax(newPos);

			newPoint.Location = newPos;
			newPoint.Color = FColor(intensity, intensity, intensity, intensity);
			newPoint.bVisible = true;
			FrontBuffer->Push(newPoint);
			//p_data[slice_index_in_points + local_index].Color = FColor(intensity, intensity, intensity, intensity);
		}
		UE_LOG(LogTemp, Warning, TEXT("Pointcloud Count %d"), FrontBuffer->Num());
		UE_LOG(LogTemp, Warning, TEXT("Pointcloud BB: %s"), *(max - min + FVector3f(1, 1, 1)).ToString());
		switchBuffer();
		GetPointCloud()->SetData(*BackBuffer);
		bReceivingLz4 = false;
		return true;
	}
	return false;
}

bool AUDPLidarPointCloudActor::UpdatePoints(TArray<uint8> byteArray) {
	// First 3 bytes are slice index, slice width, slice height, and slice depth
	uint8* const byteArray_data = byteArray.GetData();
	const uint8 slice_index = byteArray_data[0]; // Slice in y dimension
	const uint8 slice_width = byteArray_data[1]; // y
	const int32 slice_height = byteArray_data[2]; // x
	const int32 slice_depth = byteArray_data[3]; // z
	const int32 slice_size = slice_height * slice_depth;
	const int32 slice_index_in_points = slice_index * slice_size;
	FLidarPointCloudPoint* const p_data = FrontBuffer->GetData();
	//auto* const pc = GetPointCloud();

	for (int32 byte_i = 4; byte_i < byteArray.Num(); byte_i++) {
		const int32 local_index = byte_i - 4;
		int32 i = (local_index % slice_depth);
		int32 j = (local_index / slice_depth);
		uint8 intensity = byteArray_data[byte_i];
		//auto& p = p_data[slice_index_in_points + local_index];
		p_data[slice_index_in_points + local_index].Location = FVector3f((float)j - (byteArray_data[2] >> 1), (float)slice_index, (float)i - (byteArray_data[3] >> 1));
		p_data[slice_index_in_points + local_index].Color = FColor(intensity, intensity, intensity, intensity);
		//p_data[slice_index_in_points + local_index].bVisible = 1;
	}
	// TODO: Add Lock to this maybe?
	if (slice_index == slice_width - 1) {
		// TODO: Use Delegates or Events to Execute this on the game thread when optimize for dynamic data is true
		//pc->MarkPointVisibilityDirty();
		//pc->Octree.MarkRenderDataDirty();
		//pc->LoadAllNodes();
		switchBuffer();
		GetPointCloud()->SetData(*BackBuffer);
		//PointsBuffer = TArray<FLidarPointCloudPoint>(Points.GetData(), Points.Num());
		//AsyncTask(ENamedThreads::AnyHiPriThreadHiPriTask, [this]()
		//{
		//});
		return true;
		//GetPointCloud()->SetData_KnownBound(Points.GetData(), Points.Num(), PointsBoundingBox);
		//GetPointCloud()->Initialize(PointsBoundingBox);
		//GetPointCloud()->InsertPoints(Points.GetData(), Points.Num(), ELidarPointCloudDuplicateHandling::Ignore, true, FVector(0));
		//MarkPackageDirty();
		//GetPointCloud()->OnPointCloudRebuilt().Broadcast();
	}
	return false;
}
