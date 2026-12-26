#pragma once

#include "CoreMinimal.h"
#include "SinanTypes.generated.h"

UENUM(BlueprintType)
enum class ESinanPolarity : uint8
{
	Neutral,
	NorthYang,
	SouthYin
};

UENUM(BlueprintType)
enum class ESinanFlowState : uint8
{
	MainMenu,
	Playing,
	Paused,
	Victory
};

USTRUCT(BlueprintType)
struct FSinanFieldSample
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan")
	FVector Direction = FVector::ForwardVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float InterferenceLevel = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan")
	float NearestBeaconDist = 0.0f;
};

namespace SinanMeta
{
	FORCEINLINE FText GetPolarityName(const ESinanPolarity Polarity)
	{
		switch (Polarity)
		{
		case ESinanPolarity::NorthYang:
			return FText::FromString(TEXT("阳极 · N"));
		case ESinanPolarity::SouthYin:
			return FText::FromString(TEXT("阴极 · S"));
		case ESinanPolarity::Neutral:
		default:
			return FText::FromString(TEXT("中性"));
		}
	}

	FORCEINLINE FText GetPolarityShort(const ESinanPolarity Polarity)
	{
		switch (Polarity)
		{
		case ESinanPolarity::NorthYang:
			return FText::FromString(TEXT("阳"));
		case ESinanPolarity::SouthYin:
			return FText::FromString(TEXT("阴"));
		case ESinanPolarity::Neutral:
		default:
			return FText::FromString(TEXT("空"));
		}
	}

	FORCEINLINE FLinearColor GetPolarityColor(const ESinanPolarity Polarity)
	{
		switch (Polarity)
		{
		case ESinanPolarity::NorthYang:
			return FLinearColor(0.92f, 0.32f, 0.18f);
		case ESinanPolarity::SouthYin:
			return FLinearColor(0.18f, 0.78f, 0.72f);
		case ESinanPolarity::Neutral:
		default:
			return FLinearColor(0.86f, 0.82f, 0.74f);
		}
	}

	FORCEINLINE ESinanPolarity GetOppositePolarity(const ESinanPolarity Polarity)
	{
		switch (Polarity)
		{
		case ESinanPolarity::NorthYang:
			return ESinanPolarity::SouthYin;
		case ESinanPolarity::SouthYin:
			return ESinanPolarity::NorthYang;
		case ESinanPolarity::Neutral:
		default:
			return ESinanPolarity::Neutral;
		}
	}

	FORCEINLINE FText GetZoneTitle(const int32 ZoneIndex)
	{
		switch (ZoneIndex)
		{
		case 1:
			return FText::FromString(TEXT("第一境 · 迷雾辨向"));
		case 2:
			return FText::FromString(TEXT("第二境 · 磁石旋桥"));
		case 3:
			return FText::FromString(TEXT("第三境 · 磁矿扰针"));
		case 4:
			return FText::FromString(TEXT("第四境 · 双极连环"));
		case 5:
			return FText::FromString(TEXT("第五境 · 天枢定极"));
		default:
			return FText::FromString(TEXT("司南听雾"));
		}
	}
}

