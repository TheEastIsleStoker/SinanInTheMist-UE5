#include "UI/SinanHUDWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/SinanGameMode.h"
#include "Core/SinanTypes.h"
#include "Engine/World.h"
#include "Fonts/SlateFontInfo.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Gameplay/SinanLodestone.h"
#include "Player/SinanCompassComponent.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateColor.h"
#include "TimerManager.h"
#include "Widgets/Layout/Anchors.h"

namespace
{
	namespace SinanHUDColors
	{
		FLinearColor FromHex(uint8 R, uint8 G, uint8 B, float Alpha = 1.0f)
		{
			FLinearColor Color = FLinearColor::FromSRGBColor(FColor(R, G, B));
			Color.A = Alpha;
			return Color;
		}

		/** 深雾靛炭 #0D141B @ 82% */
		const FLinearColor PanelBackground = FromHex(0x0D, 0x14, 0x1B, 0.82f);
		/** 干扰告警时的底板（炭红） */
		const FLinearColor PanelDisturbed = FromHex(0x2A, 0x11, 0x0D, 0.86f);
		/** 青铜金 #CFA355 */
		const FLinearColor BronzeGold = FromHex(0xCF, 0xA3, 0x55);
		/** 铜绿玉 #2EC4B6 */
		const FLinearColor PatinaJade = FromHex(0x2E, 0xC4, 0xB6);
		/** 朱砂 #DF4A30 */
		const FLinearColor Cinnabar = FromHex(0xDF, 0x4A, 0x30);
		/** 宣纸 #F2ECE0 */
		const FLinearColor Parchment = FromHex(0xF2, 0xEC, 0xE0);
		const FLinearColor ParchmentDim = FromHex(0xF2, 0xEC, 0xE0, 0.72f);
	}
}

TSharedRef<SWidget> USinanHUDWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildWidgetTree();
	}

	return Super::RebuildWidget();
}

void USinanHUDWidget::BuildWidgetTree()
{
	UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("HUDRootCanvas"));
	RootCanvas->SetVisibility(ESlateVisibility::HitTestInvisible);
	WidgetTree->RootWidget = RootCanvas;

	// ---------------- 顶部中央：罗盘与磁场遥测条 ----------------
	UBorder* BarBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("CompassBarBorder"));
	BarBorder->SetBrushColor(SinanHUDColors::PanelBackground);
	BarBorder->SetPadding(FMargin(20.0f, 9.0f));
	if (UCanvasPanelSlot* BarSlot = RootCanvas->AddChildToCanvas(BarBorder))
	{
		BarSlot->SetAnchors(FAnchors(0.5f, 0.0f));
		BarSlot->SetAlignment(FVector2D(0.5f, 0.0f));
		BarSlot->SetPosition(FVector2D(0.0f, 20.0f));
		BarSlot->SetAutoSize(true);
	}
	CompassBarBorder = BarBorder;

	UHorizontalBox* BarBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("CompassBarBox"));
	BarBorder->SetContent(BarBox);

	auto AddToBar = [BarBox](UWidget* Child, float RightPadding)
	{
		if (UHorizontalBoxSlot* Slot = BarBox->AddChildToHorizontalBox(Child))
		{
			Slot->SetVerticalAlignment(VAlign_Center);
			Slot->SetPadding(FMargin(0.0f, 0.0f, RightPadding, 0.0f));
		}
	};

	UTextBlock* Cardinal = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("CardinalText"));
	Cardinal->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 22));
	Cardinal->SetColorAndOpacity(FSlateColor(SinanHUDColors::BronzeGold));
	Cardinal->SetText(FText::FromString(TEXT("北 N")));
	AddToBar(Cardinal, 14.0f);
	CardinalTextBlock = Cardinal;

	USizeBox* ArrowSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("CompassArrowSizeBox"));
	ArrowSize->SetWidthOverride(10.0f);
	ArrowSize->SetHeightOverride(26.0f);
	UImage* Arrow = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("CompassArrowImage"));
	FSlateBrush ArrowBrush;
	ArrowBrush.DrawAs = ESlateBrushDrawType::Box;
	ArrowBrush.TintColor = FSlateColor(FLinearColor::White);
	Arrow->SetBrush(ArrowBrush);
	Arrow->SetColorAndOpacity(SinanHUDColors::BronzeGold);
	ArrowSize->SetContent(Arrow);
	AddToBar(ArrowSize, 12.0f);
	CompassArrowImage = Arrow;

	UTextBlock* Bearing = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("BearingText"));
	Bearing->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 15));
	Bearing->SetColorAndOpacity(FSlateColor(SinanHUDColors::Parchment));
	Bearing->SetText(FText::FromString(TEXT("司南指向：正前方")));
	AddToBar(Bearing, 18.0f);
	BearingTextBlock = Bearing;

	UTextBlock* Status = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("FieldStatusText"));
	Status->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 17));
	Status->SetColorAndOpacity(FSlateColor(SinanHUDColors::PatinaJade));
	Status->SetText(FText::FromString(TEXT("磁场平稳 · 司南定极")));
	AddToBar(Status, 18.0f);
	StatusTextBlock = Status;

	UTextBlock* PulseLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("PulseLabelText"));
	PulseLabel->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 12));
	PulseLabel->SetColorAndOpacity(FSlateColor(SinanHUDColors::ParchmentDim));
	PulseLabel->SetText(FText::FromString(TEXT("听磁共鸣")));
	AddToBar(PulseLabel, 6.0f);

	USizeBox* PulseSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("PulseSizeBox"));
	PulseSize->SetWidthOverride(110.0f);
	PulseSize->SetHeightOverride(6.0f);
	UProgressBar* PulseBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("PulseProgressBar"));
	PulseBar->SetPercent(1.0f);
	PulseBar->SetFillColorAndOpacity(SinanHUDColors::PatinaJade);
	PulseSize->SetContent(PulseBar);
	AddToBar(PulseSize, 0.0f);
	PulseProgressBar = PulseBar;

	// ---------------- 左上：境名 + 手持磁石卡 ----------------
	UBorder* ZoneCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("ZoneCardBorder"));
	ZoneCard->SetBrushColor(SinanHUDColors::PanelBackground);
	ZoneCard->SetPadding(FMargin(16.0f, 10.0f));
	if (UCanvasPanelSlot* ZoneSlot = RootCanvas->AddChildToCanvas(ZoneCard))
	{
		ZoneSlot->SetAnchors(FAnchors(0.0f, 0.0f));
		ZoneSlot->SetAlignment(FVector2D(0.0f, 0.0f));
		ZoneSlot->SetPosition(FVector2D(24.0f, 20.0f));
		ZoneSlot->SetAutoSize(true);
	}

	USizeBox* ZoneSizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("ZoneCardSizeBox"));
	ZoneSizeBox->SetMaxDesiredWidth(470.0f);
	ZoneCard->SetContent(ZoneSizeBox);

	UVerticalBox* ZoneBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("ZoneCardBox"));
	ZoneSizeBox->SetContent(ZoneBox);

	UTextBlock* ZoneTitle = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ZoneTitleText"));
	ZoneTitle->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 20));
	ZoneTitle->SetColorAndOpacity(FSlateColor(SinanHUDColors::BronzeGold));
	ZoneTitle->SetText(SinanMeta::GetZoneTitle(CachedZoneIndex));
	if (UVerticalBoxSlot* TitleSlot = ZoneBox->AddChildToVerticalBox(ZoneTitle))
	{
		TitleSlot->SetHorizontalAlignment(HAlign_Left);
		TitleSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 4.0f));
	}
	ZoneTitleTextBlock = ZoneTitle;

	UTextBlock* PolarityCard = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("PolarityCardText"));
	PolarityCard->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 15));
	PolarityCard->SetColorAndOpacity(FSlateColor(SinanHUDColors::Parchment));
	PolarityCard->SetText(FText::FromString(TEXT("手持司南 · 空手")));
	if (UVerticalBoxSlot* PolaritySlot = ZoneBox->AddChildToVerticalBox(PolarityCard))
	{
		PolaritySlot->SetHorizontalAlignment(HAlign_Left);
		PolaritySlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));
	}
	PolarityCardTextBlock = PolarityCard;

	UTextBlock* ObjTitle = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ObjectiveTitleText"));
	ObjTitle->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 16));
	ObjTitle->SetColorAndOpacity(FSlateColor(SinanHUDColors::PatinaJade));
	ObjTitle->SetAutoWrapText(true);
	ObjTitle->SetText(FText::FromString(TEXT("当前目标：按 [Q] 听磁共鸣，寻找引路烽火碑")));
	if (UVerticalBoxSlot* ObjTitleSlot = ZoneBox->AddChildToVerticalBox(ObjTitle))
	{
		ObjTitleSlot->SetHorizontalAlignment(HAlign_Left);
		ObjTitleSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 4.0f));
	}
	ObjectiveTitleTextBlock = ObjTitle;

	UTextBlock* ObjHint = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ObjectiveHintText"));
	ObjHint->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 13));
	ObjHint->SetColorAndOpacity(FSlateColor(SinanHUDColors::ParchmentDim));
	ObjHint->SetAutoWrapText(true);
	ObjHint->SetText(FText::FromString(TEXT("跟随顶部金色指针与手中司南前行，走近目标按 [E] 交互")));
	if (UVerticalBoxSlot* ObjHintSlot = ZoneBox->AddChildToVerticalBox(ObjHint))
	{
		ObjHintSlot->SetHorizontalAlignment(HAlign_Left);
	}
	ObjectiveHintTextBlock = ObjHint;

	// ---------------- 屏幕中心：准星 ----------------
	USizeBox* CrosshairSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("CrosshairSizeBox"));
	CrosshairSize->SetWidthOverride(6.0f);
	CrosshairSize->SetHeightOverride(6.0f);
	UBorder* Crosshair = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("CrosshairDot"));
	Crosshair->SetBrushColor(SinanHUDColors::Parchment);
	Crosshair->SetPadding(FMargin(0.0f));
	CrosshairSize->SetContent(Crosshair);
	if (UCanvasPanelSlot* CrosshairSlot = RootCanvas->AddChildToCanvas(CrosshairSize))
	{
		CrosshairSlot->SetAnchors(FAnchors(0.5f, 0.5f));
		CrosshairSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		CrosshairSlot->SetPosition(FVector2D(0.0f, 0.0f));
		CrosshairSlot->SetAutoSize(true);
	}
	CrosshairSizeBox = CrosshairSize;
	CrosshairBorder = Crosshair;

	// ---------------- 屏幕中下：交互提示胶囊 ----------------
	UBorder* PromptPill = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("PromptPillBorder"));
	PromptPill->SetBrushColor(SinanHUDColors::PanelBackground);
	PromptPill->SetPadding(FMargin(20.0f, 8.0f));
	UTextBlock* PromptText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("PromptText"));
	PromptText->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 17));
	PromptText->SetColorAndOpacity(FSlateColor(SinanHUDColors::Parchment));
	PromptText->SetJustification(ETextJustify::Center);
	PromptText->SetText(FText::GetEmpty());
	PromptPill->SetContent(PromptText);
	PromptPill->SetVisibility(ESlateVisibility::Collapsed);
	if (UCanvasPanelSlot* PromptSlot = RootCanvas->AddChildToCanvas(PromptPill))
	{
		PromptSlot->SetAnchors(FAnchors(0.5f, 1.0f));
		PromptSlot->SetAlignment(FVector2D(0.5f, 1.0f));
		PromptSlot->SetPosition(FVector2D(0.0f, -170.0f));
		PromptSlot->SetAutoSize(true);
	}
	PromptBorder = PromptPill;
	PromptTextBlock = PromptText;

	// ---------------- 罗盘条下方：Toast 横幅 ----------------
	UBorder* ToastBanner = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("ToastBannerBorder"));
	ToastBanner->SetBrushColor(SinanHUDColors::PanelBackground);
	ToastBanner->SetPadding(FMargin(24.0f, 10.0f));
	UTextBlock* ToastText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ToastText"));
	ToastText->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 18));
	ToastText->SetColorAndOpacity(FSlateColor(SinanHUDColors::Parchment));
	ToastText->SetJustification(ETextJustify::Center);
	ToastText->SetText(FText::GetEmpty());
	ToastBanner->SetContent(ToastText);
	ToastBanner->SetVisibility(ESlateVisibility::Collapsed);
	if (UCanvasPanelSlot* ToastSlot = RootCanvas->AddChildToCanvas(ToastBanner))
	{
		ToastSlot->SetAnchors(FAnchors(0.5f, 0.0f));
		ToastSlot->SetAlignment(FVector2D(0.5f, 0.0f));
		ToastSlot->SetPosition(FVector2D(0.0f, 88.0f));
		ToastSlot->SetAutoSize(true);
	}
	ToastBorder = ToastBanner;
	ToastTextBlock = ToastText;

	// ---------------- 左下：操作提示 ----------------
	UTextBlock* Hint = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ControlsHintText"));
	Hint->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 12));
	Hint->SetColorAndOpacity(FSlateColor(SinanHUDColors::ParchmentDim));
	Hint->SetText(FText::FromString(TEXT("[WASD] 移动  [E] 拾取/置入  [R] 翻转磁极  [Q/左键] 听磁共鸣  [F/右键] 举起司南  [G] 重置本境  [Esc/P] 菜单")));
	if (UCanvasPanelSlot* HintSlot = RootCanvas->AddChildToCanvas(Hint))
	{
		HintSlot->SetAnchors(FAnchors(0.0f, 1.0f));
		HintSlot->SetAlignment(FVector2D(0.0f, 1.0f));
		HintSlot->SetPosition(FVector2D(24.0f, -18.0f));
		HintSlot->SetAutoSize(true);
	}
	HintTextBlock = Hint;
}

void USinanHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();

	UWorld* World = GetWorld();

	if (!BoundGameMode.IsValid() && World)
	{
		BindToGameMode(World->GetAuthGameMode<ASinanGameMode>());
	}

	if (!BoundCompass.IsValid())
	{
		if (const APlayerController* OwningPlayer = GetOwningPlayer())
		{
			if (APawn* ControlledPawn = OwningPlayer->GetPawn())
			{
				BindToCompass(ControlledPawn->FindComponentByClass<USinanCompassComponent>());
			}
		}
	}

	RefreshAll();
}

void USinanHUDWidget::NativeDestruct()
{
	UnbindFromCompass();
	UnbindFromGameMode();

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ToastTimerHandle);
	}

	Super::NativeDestruct();
}

void USinanHUDWidget::BindToCompass(USinanCompassComponent* InCompass)
{
	if (BoundCompass.Get() == InCompass)
	{
		return;
	}

	UnbindFromCompass();

	if (!InCompass)
	{
		return;
	}

	BoundCompass = InCompass;

	InCompass->OnPromptChanged.AddUniqueDynamic(this, &USinanHUDWidget::HandlePromptChanged);
	InCompass->OnHeldStoneChanged.AddUniqueDynamic(this, &USinanHUDWidget::HandleHeldStoneChanged);
	InCompass->OnFocusChanged.AddUniqueDynamic(this, &USinanHUDWidget::HandleFocusChanged);
	InCompass->OnCompassTelemetry.AddUniqueDynamic(this, &USinanHUDWidget::HandleCompassTelemetry);
}

void USinanHUDWidget::UnbindFromCompass()
{
	if (USinanCompassComponent* Compass = BoundCompass.Get())
	{
		Compass->OnPromptChanged.RemoveDynamic(this, &USinanHUDWidget::HandlePromptChanged);
		Compass->OnHeldStoneChanged.RemoveDynamic(this, &USinanHUDWidget::HandleHeldStoneChanged);
		Compass->OnFocusChanged.RemoveDynamic(this, &USinanHUDWidget::HandleFocusChanged);
		Compass->OnCompassTelemetry.RemoveDynamic(this, &USinanHUDWidget::HandleCompassTelemetry);
	}

	BoundCompass.Reset();
}

void USinanHUDWidget::BindToGameMode(ASinanGameMode* InGameMode)
{
	if (BoundGameMode.Get() == InGameMode)
	{
		return;
	}

	UnbindFromGameMode();

	if (!InGameMode)
	{
		return;
	}

	BoundGameMode = InGameMode;

	InGameMode->OnZoneChanged.AddUniqueDynamic(this, &USinanHUDWidget::HandleZoneChanged);
	InGameMode->OnToastMessage.AddUniqueDynamic(this, &USinanHUDWidget::HandleToastMessage);

	SetZoneIndex(InGameMode->CurrentZoneIndex);
}

void USinanHUDWidget::UnbindFromGameMode()
{
	if (ASinanGameMode* GameMode = BoundGameMode.Get())
	{
		GameMode->OnZoneChanged.RemoveDynamic(this, &USinanHUDWidget::HandleZoneChanged);
		GameMode->OnToastMessage.RemoveDynamic(this, &USinanHUDWidget::HandleToastMessage);
	}

	BoundGameMode.Reset();
}

void USinanHUDWidget::RefreshAll()
{
	SetZoneIndex(CachedZoneIndex);
	RefreshHeldStoneCard();
	ApplyPrompt(CachedPrompt);
	ApplyFocus(bCachedFocus);

	if (bHasTelemetry)
	{
		ApplyTelemetry(CachedHeadingDegrees, CachedTargetRelativeAngle, CachedInterferenceLevel, CachedPulseCooldownAlpha);
	}

	if (ToastBorder)
	{
		if (CachedToast.IsEmpty())
		{
			ToastBorder->SetVisibility(ESlateVisibility::Collapsed);
		}
		else
		{
			if (ToastTextBlock)
			{
				ToastTextBlock->SetText(CachedToast);
			}
			ToastBorder->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
	}
}

void USinanHUDWidget::SetZoneIndex(int32 NewZoneIndex)
{
	CachedZoneIndex = NewZoneIndex;

	if (ZoneTitleTextBlock)
	{
		ZoneTitleTextBlock->SetText(SinanMeta::GetZoneTitle(NewZoneIndex));
	}
}

void USinanHUDWidget::ShowToast(const FText& Message)
{
	CachedToast = Message;

	if (ToastTextBlock)
	{
		ToastTextBlock->SetText(Message);
	}

	if (ToastBorder)
	{
		ToastBorder->SetVisibility(Message.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	}

	if (UWorld* World = GetWorld())
	{
		FTimerManager& TimerManager = World->GetTimerManager();
		TimerManager.ClearTimer(ToastTimerHandle);

		if (!Message.IsEmpty())
		{
			TimerManager.SetTimer(ToastTimerHandle, this, &USinanHUDWidget::HideToast, ToastDuration, false);
		}
	}
}

void USinanHUDWidget::HideToast()
{
	CachedToast = FText::GetEmpty();

	if (ToastBorder)
	{
		ToastBorder->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ToastTimerHandle);
	}
}

void USinanHUDWidget::ApplyPrompt(const FText& NewPrompt)
{
	CachedPrompt = NewPrompt;

	if (PromptTextBlock)
	{
		PromptTextBlock->SetText(NewPrompt);
	}

	if (PromptBorder)
	{
		PromptBorder->SetVisibility(NewPrompt.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	}
}

void USinanHUDWidget::ApplyFocus(bool bFocused)
{
	bCachedFocus = bFocused;

	if (CrosshairBorder)
	{
		CrosshairBorder->SetBrushColor(bFocused ? SinanHUDColors::BronzeGold : SinanHUDColors::Parchment);
	}

	if (CrosshairSizeBox)
	{
		const float DotSize = bFocused ? 9.0f : 6.0f;
		CrosshairSizeBox->SetWidthOverride(DotSize);
		CrosshairSizeBox->SetHeightOverride(DotSize);
	}
}

void USinanHUDWidget::ApplyTelemetry(float HeadingDegrees, float TargetRelativeAngle, float InterferenceLevel, float PulseCooldownAlpha)
{
	CachedHeadingDegrees = HeadingDegrees;
	CachedTargetRelativeAngle = TargetRelativeAngle;
	CachedInterferenceLevel = InterferenceLevel;
	CachedPulseCooldownAlpha = PulseCooldownAlpha;
	bHasTelemetry = true;

	// 遥测每帧推送：顺带同步手持磁石卡与当前任务指引卡。
	RefreshHeldStoneCard();

	ASinanGameMode* GM = BoundGameMode.Get();
	if (!GM && GetWorld())
	{
		GM = GetWorld()->GetAuthGameMode<ASinanGameMode>();
	}
	if (GM)
	{
		if (ObjectiveTitleTextBlock && !GM->GetCurrentObjectiveTitle().IsEmpty())
		{
			ObjectiveTitleTextBlock->SetText(GM->GetCurrentObjectiveTitle());
		}
		if (ObjectiveHintTextBlock && !GM->GetCurrentObjectiveHint().IsEmpty())
		{
			ObjectiveHintTextBlock->SetText(GM->GetCurrentObjectiveHint());
		}
	}

	if (!CardinalTextBlock)
	{
		return;
	}

	const float Heading = FMath::Fmod(FMath::UnwindDegrees(HeadingDegrees - NorthWorldYaw) + 360.0f, 360.0f);
	static const TCHAR* CardinalNames[8] =
	{
		TEXT("北 N"), TEXT("东北 NE"), TEXT("东 E"), TEXT("东南 SE"),
		TEXT("南 S"), TEXT("西南 SW"), TEXT("西 W"), TEXT("西北 NW")
	};
	const int32 CardinalIndex = FMath::RoundToInt(Heading / 45.0f) % 8;
	CardinalTextBlock->SetText(FText::FromString(CardinalNames[CardinalIndex]));

	if (CompassArrowImage)
	{
		CompassArrowImage->SetRenderTransformAngle(TargetRelativeAngle);
	}

	if (BearingTextBlock)
	{
		FString TargetPrefix = TEXT("司南指向");
		FString DistSuffix;
		if (GM)
		{
			if (!GM->GetCurrentGuideTargetName().IsEmpty())
			{
				TargetPrefix = FString::Printf(TEXT("指向【%s】"), *GM->GetCurrentGuideTargetName());
			}
			if (const APlayerController* PC = GetOwningPlayer())
			{
				if (const APawn* P = PC->GetPawn())
				{
					const float DistM = GM->GetDistanceToGuideTargetMeters(P->GetActorLocation());
					if (DistM >= 0.0f)
					{
						DistSuffix = FString::Printf(TEXT(" · %.0fm"), DistM);
					}
				}
			}
		}

		FString BearingString;
		if (FMath::Abs(TargetRelativeAngle) < 6.0f)
		{
			BearingString = FString::Printf(TEXT("%s：正前方%s"), *TargetPrefix, *DistSuffix);
		}
		else
		{
			BearingString = FString::Printf(TEXT("%s：%s %.0f°%s"),
				*TargetPrefix,
				TargetRelativeAngle > 0.0f ? TEXT("偏右") : TEXT("偏左"),
				FMath::Abs(TargetRelativeAngle),
				*DistSuffix);
		}
		BearingTextBlock->SetText(FText::FromString(BearingString));
	}

	const bool bDisturbed = InterferenceLevel > InterferenceWarningThreshold;

	if (StatusTextBlock)
	{
		StatusTextBlock->SetText(FText::FromString(bDisturbed ? TEXT("⚠ 检测到强磁干扰！") : TEXT("磁场平稳 · 司南定极")));
		StatusTextBlock->SetColorAndOpacity(FSlateColor(bDisturbed ? SinanHUDColors::Cinnabar : SinanHUDColors::PatinaJade));
	}

	if (CompassArrowImage)
	{
		CompassArrowImage->SetColorAndOpacity(bDisturbed ? SinanHUDColors::Cinnabar : SinanHUDColors::BronzeGold);
	}

	if (CompassBarBorder)
	{
		CompassBarBorder->SetBrushColor(bDisturbed ? SinanHUDColors::PanelDisturbed : SinanHUDColors::PanelBackground);
	}

	if (PulseProgressBar)
	{
		// PulseCooldownAlpha：0 = 共鸣就绪，1 = 冷却刚开始。
		PulseProgressBar->SetPercent(FMath::Clamp(1.0f - PulseCooldownAlpha, 0.0f, 1.0f));
	}
}

void USinanHUDWidget::RefreshHeldStoneCard()
{
	if (!PolarityCardTextBlock)
	{
		return;
	}

	ASinanLodestone* Stone = CachedHeldStone.Get();
	const bool bHasStone = IsValid(Stone);
	const ESinanPolarity Polarity = bHasStone ? Stone->Polarity : ESinanPolarity::Neutral;

	if (bHasStone == bCardShowsStone && Polarity == CardPolarity)
	{
		return;
	}

	bCardShowsStone = bHasStone;
	CardPolarity = Polarity;

	if (bHasStone)
	{
		PolarityCardTextBlock->SetText(FText::FromString(FString::Printf(
			TEXT("手持磁石：【%s】 按 [R] 翻转"), *SinanMeta::GetPolarityName(Polarity).ToString())));
		PolarityCardTextBlock->SetColorAndOpacity(FSlateColor(SinanMeta::GetPolarityColor(Polarity)));
	}
	else
	{
		PolarityCardTextBlock->SetText(FText::FromString(TEXT("手持司南 · 空手")));
		PolarityCardTextBlock->SetColorAndOpacity(FSlateColor(SinanHUDColors::Parchment));
	}
}

void USinanHUDWidget::HandlePromptChanged(const FText& NewPrompt)
{
	ApplyPrompt(NewPrompt);
}

void USinanHUDWidget::HandleHeldStoneChanged(ASinanLodestone* NewStone)
{
	CachedHeldStone = NewStone;
	RefreshHeldStoneCard();
}

void USinanHUDWidget::HandleFocusChanged(bool bFocused)
{
	ApplyFocus(bFocused);
}

void USinanHUDWidget::HandleCompassTelemetry(float HeadingDegrees, float TargetRelativeAngle, float InterferenceLevel, float PulseCooldownAlpha)
{
	ApplyTelemetry(HeadingDegrees, TargetRelativeAngle, InterferenceLevel, PulseCooldownAlpha);
}

void USinanHUDWidget::HandleZoneChanged(int32 NewZoneIndex)
{
	SetZoneIndex(NewZoneIndex);
}

void USinanHUDWidget::HandleToastMessage(const FText& Message)
{
	ShowToast(Message);
}

