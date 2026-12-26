#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/SinanTypes.h"
#include "SinanWorldLabelWidget.generated.h"

class UBorder;
class UTextBlock;

UCLASS(Blueprintable)
class CLASSWORK2_API USinanWorldLabelWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	USinanWorldLabelWidget(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "Sinan|UI")
	void SetLabelTexts(const FText& InTitle, const FText& InRequirement, const FText& InStatus);

	UFUNCTION(BlueprintCallable, Category = "Sinan|UI")
	void SetStatusColor(FLinearColor InColor);

	UFUNCTION(BlueprintCallable, Category = "Sinan|UI")
	void SetPolarityAccent(ESinanPolarity InPolarity);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	void BuildWidgetTree();
	void RefreshWidgets();

	UPROPERTY(Transient)
	TObjectPtr<UBorder> RootBorder;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TitleTextBlock;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> RequirementTextBlock;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> StatusTextBlock;

	FText CachedTitle;
	FText CachedRequirement;
	FText CachedStatus;
	FLinearColor CachedAccentColor;
	FLinearColor CachedStatusColor;
};
