#include "UI/SinanWorldLabelWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/SinanTypes.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateColor.h"

namespace
{
	namespace SinanLabelColors
	{
		FLinearColor FromHex(uint8 R, uint8 G, uint8 B, float Alpha = 1.0f)
		{
			FLinearColor Color = FLinearColor::FromSRGBColor(FColor(R, G, B));
			Color.A = Alpha;
			return Color;
		}

		const FLinearColor PlateBackground = FromHex(0x0D, 0x14, 0x1B, 0.80f);
		const FLinearColor BronzeGold = FromHex(0xCF, 0xA3, 0x55);
		const FLinearColor PatinaJade = FromHex(0x2E, 0xC4, 0xB6);
		const FLinearColor Parchment = FromHex(0xF2, 0xEC, 0xE0);
	}
}

USinanWorldLabelWidget::USinanWorldLabelWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	CachedAccentColor = SinanLabelColors::BronzeGold;
	CachedStatusColor = SinanLabelColors::Parchment;
}

TSharedRef<SWidget> USinanWorldLabelWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildWidgetTree();
	}

	return Super::RebuildWidget();
}

void USinanWorldLabelWidget::BuildWidgetTree()
{
	UBorder* PlateBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("LabelPlateBorder"));
	PlateBorder->SetBrushColor(SinanLabelColors::PlateBackground);
	PlateBorder->SetPadding(FMargin(16.0f, 9.0f));
	WidgetTree->RootWidget = PlateBorder;
	RootBorder = PlateBorder;

	UVerticalBox* LabelBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("LabelBox"));
	PlateBorder->SetContent(LabelBox);

	UTextBlock* Title = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TitleText"));
	Title->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 22));
	Title->SetJustification(ETextJustify::Center);
	if (UVerticalBoxSlot* TitleSlot = LabelBox->AddChildToVerticalBox(Title))
	{
		TitleSlot->SetHorizontalAlignment(HAlign_Center);
		TitleSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 4.0f));
	}
	TitleTextBlock = Title;

	UTextBlock* Requirement = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("RequirementText"));
	Requirement->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 16));
	Requirement->SetJustification(ETextJustify::Center);
	if (UVerticalBoxSlot* RequirementSlot = LabelBox->AddChildToVerticalBox(Requirement))
	{
		RequirementSlot->SetHorizontalAlignment(HAlign_Center);
		RequirementSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 3.0f));
	}
	RequirementTextBlock = Requirement;

	UTextBlock* Status = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("StatusText"));
	Status->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 16));
	Status->SetJustification(ETextJustify::Center);
	if (UVerticalBoxSlot* StatusSlot = LabelBox->AddChildToVerticalBox(Status))
	{
		StatusSlot->SetHorizontalAlignment(HAlign_Center);
	}
	StatusTextBlock = Status;

	RefreshWidgets();
}

void USinanWorldLabelWidget::RefreshWidgets()
{
	if (TitleTextBlock)
	{
		TitleTextBlock->SetText(CachedTitle);
		TitleTextBlock->SetColorAndOpacity(FSlateColor(CachedAccentColor));
	}

	if (RequirementTextBlock)
	{
		RequirementTextBlock->SetText(CachedRequirement);
		RequirementTextBlock->SetColorAndOpacity(FSlateColor(CachedAccentColor));
	}

	if (StatusTextBlock)
	{
		StatusTextBlock->SetText(CachedStatus);
		StatusTextBlock->SetColorAndOpacity(FSlateColor(CachedStatusColor));
	}
}

void USinanWorldLabelWidget::SetLabelTexts(const FText& InTitle, const FText& InRequirement, const FText& InStatus)
{
	CachedTitle = InTitle;
	CachedRequirement = InRequirement;
	CachedStatus = InStatus;

	RefreshWidgets();
}

void USinanWorldLabelWidget::SetStatusColor(FLinearColor InColor)
{
	CachedStatusColor = InColor;

	if (StatusTextBlock)
	{
		StatusTextBlock->SetColorAndOpacity(FSlateColor(CachedStatusColor));
	}
}

void USinanWorldLabelWidget::SetPolarityAccent(ESinanPolarity InPolarity)
{
	CachedAccentColor = SinanMeta::GetPolarityColor(InPolarity);

	if (TitleTextBlock)
	{
		TitleTextBlock->SetColorAndOpacity(FSlateColor(CachedAccentColor));
	}

	if (RequirementTextBlock)
	{
		RequirementTextBlock->SetColorAndOpacity(FSlateColor(CachedAccentColor));
	}
}

