#include "UI/SinanMenuWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/SinanGameMode.h"
#include "Core/SinanTypes.h"
#include "Engine/World.h"
#include "Fonts/SlateFontInfo.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateColor.h"
#include "Widgets/Layout/Anchors.h"

namespace
{
	namespace SinanMenuColors
	{
		FLinearColor FromHex(uint8 R, uint8 G, uint8 B, float Alpha = 1.0f)
		{
			FLinearColor Color = FLinearColor::FromSRGBColor(FColor(R, G, B));
			Color.A = Alpha;
			return Color;
		}

		/** 主菜单：深雾靛炭 */
		const FLinearColor MistBackdrop = FromHex(0x0D, 0x14, 0x1B, 0.90f);
		/** 暂停：半透靛炭，保留背后场景 */
		const FLinearColor PauseBackdrop = FromHex(0x0D, 0x14, 0x1B, 0.72f);
		/** 通关：暖金薄雾 */
		const FLinearColor VictoryBackdrop = FromHex(0x1B, 0x16, 0x0D, 0.80f);
		/** 青铜金 #CFA355 */
		const FLinearColor BronzeGold = FromHex(0xCF, 0xA3, 0x55);
		/** 铜绿玉 #2EC4B6 */
		const FLinearColor PatinaJade = FromHex(0x2E, 0xC4, 0xB6);
		/** 宣纸 #F2ECE0 */
		const FLinearColor Parchment = FromHex(0xF2, 0xEC, 0xE0);
		const FLinearColor ParchmentDim = FromHex(0xF2, 0xEC, 0xE0, 0.78f);
		/** 按钮底：暖古青铜金 */
		const FLinearColor ButtonFace = FromHex(0x4E, 0x3A, 0x1B, 0.96f);
	}
}

TSharedRef<SWidget> USinanMenuWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildWidgetTree();
	}

	return Super::RebuildWidget();
}

UBorder* USinanMenuWidget::CreatePanel(UCanvasPanel* RootCanvas, const FName& PanelName, UVerticalBox*& OutBox)
{
	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), PanelName);
	Panel->SetBrushColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));
	Panel->SetPadding(FMargin(0.0f));

	if (UCanvasPanelSlot* PanelSlot = RootCanvas->AddChildToCanvas(Panel))
	{
		PanelSlot->SetAnchors(FAnchors(0.5f, 0.5f));
		PanelSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		PanelSlot->SetAutoSize(true);
	}

	OutBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), FName(*(PanelName.ToString() + TEXT("_Box"))));
	Panel->SetContent(OutBox);

	return Panel;
}

UTextBlock* USinanMenuWidget::CreateMenuText(UVerticalBox* ParentBox, const FName& WidgetName, const FText& Text, const FName& TypefaceName, uint16 FontSize, const FLinearColor& Color, float BottomPadding)
{
	if (!ParentBox)
	{
		return nullptr;
	}

	UTextBlock* TextBlock = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), WidgetName);
	TextBlock->SetFont(FCoreStyle::GetDefaultFontStyle(TypefaceName, FontSize));
	TextBlock->SetColorAndOpacity(FSlateColor(Color));
	TextBlock->SetJustification(ETextJustify::Center);
	TextBlock->SetText(Text);

	if (UVerticalBoxSlot* TextSlot = ParentBox->AddChildToVerticalBox(TextBlock))
	{
		TextSlot->SetHorizontalAlignment(HAlign_Center);
		TextSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, BottomPadding));
	}

	return TextBlock;
}

UButton* USinanMenuWidget::CreateMenuButton(UVerticalBox* ParentBox, const FName& ButtonName, const FText& LabelText)
{
	if (!ParentBox)
	{
		return nullptr;
	}

	USizeBox* ButtonSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), FName(*(ButtonName.ToString() + TEXT("_Size"))));
	ButtonSize->SetWidthOverride(360.0f);
	ButtonSize->SetHeightOverride(52.0f);

	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), ButtonName);
	Button->SetBackgroundColor(SinanMenuColors::ButtonFace);

	UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), FName(*(ButtonName.ToString() + TEXT("_Label"))));
	Label->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 20));
	Label->SetColorAndOpacity(FSlateColor(SinanMenuColors::Parchment));
	Label->SetJustification(ETextJustify::Center);
	Label->SetText(LabelText);

	Button->SetContent(Label);
	ButtonSize->SetContent(Button);

	if (UVerticalBoxSlot* ButtonSlot = ParentBox->AddChildToVerticalBox(ButtonSize))
	{
		ButtonSlot->SetHorizontalAlignment(HAlign_Center);
		ButtonSlot->SetPadding(FMargin(0.0f, 8.0f));
	}

	return Button;
}

void USinanMenuWidget::BuildWidgetTree()
{
	UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("MenuRootCanvas"));
	WidgetTree->RootWidget = RootCanvas;

	UBorder* Backdrop = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("MenuBackdropBorder"));
	Backdrop->SetBrushColor(SinanMenuColors::MistBackdrop);
	Backdrop->SetPadding(FMargin(0.0f));
	if (UCanvasPanelSlot* BackdropSlot = RootCanvas->AddChildToCanvas(Backdrop))
	{
		BackdropSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		BackdropSlot->SetOffsets(FMargin(0.0f));
	}
	BackdropBorder = Backdrop;

	// ---------------- 主菜单 ----------------
	UVerticalBox* MainBox = nullptr;
	UBorder* MainPanel = CreatePanel(RootCanvas, TEXT("MainMenuPanel"), MainBox);
	MainMenuPanel = MainPanel;

	CreateMenuText(MainBox, TEXT("MainTitleText"),
		FText::FromString(TEXT("司  南  ·  听  雾")),
		TEXT("Bold"), 46, SinanMenuColors::BronzeGold, 12.0f);

	CreateMenuText(MainBox, TEXT("MainSubtitleText"),
		FText::FromString(TEXT("东汉指南针意象 · 3D 浓雾磁场解谜")),
		TEXT("Regular"), 20, SinanMenuColors::PatinaJade, 26.0f);

	CreateMenuText(MainBox, TEXT("MainIntroText"),
		FText::FromString(TEXT("① 听磁寻路：按 [Q] 听磁共鸣，跟随顶部指针与手中司南前行\n② 阴阳控机：按 [E] 拾取/置入磁石，按 [R] 翻转 阳极(红) ↔ 阴极(蓝)\n③ 破雾定极：逐境点燃引路烽火碑开启青铜磁门，最终归位天枢四极")),
		TEXT("Regular"), 16, SinanMenuColors::ParchmentDim, 28.0f);

	StartButton = CreateMenuButton(MainBox, TEXT("StartGameButton"), FText::FromString(TEXT("踏入迷雾")));
	QuitMainMenuButton = CreateMenuButton(MainBox, TEXT("QuitMainMenuButton"), FText::FromString(TEXT("退出游戏")));

	// ---------------- 暂停 ----------------
	UVerticalBox* PauseBox = nullptr;
	UBorder* PausePanel = CreatePanel(RootCanvas, TEXT("PausedPanel"), PauseBox);
	PausedPanel = PausePanel;

	CreateMenuText(PauseBox, TEXT("PauseTitleText"),
		FText::FromString(TEXT("暂  停")),
		TEXT("Bold"), 40, SinanMenuColors::BronzeGold, 10.0f);

	CreateMenuText(PauseBox, TEXT("PauseSubtitleText"),
		FText::FromString(TEXT("雾 中 驻 足  ·  司 南 待 命")),
		TEXT("Regular"), 16, SinanMenuColors::ParchmentDim, 26.0f);

	ResumeButton = CreateMenuButton(PauseBox, TEXT("ResumeButton"), FText::FromString(TEXT("继续探索")));
	ResetZoneButton = CreateMenuButton(PauseBox, TEXT("ResetZoneButton"), FText::FromString(TEXT("重置本境磁石 (G)")));
	RestartButton = CreateMenuButton(PauseBox, TEXT("RestartButton"), FText::FromString(TEXT("重新开始")));
	QuitPauseButton = CreateMenuButton(PauseBox, TEXT("QuitPauseButton"), FText::FromString(TEXT("退出游戏")));

	// ---------------- 通关 ----------------
	UVerticalBox* VictoryBox = nullptr;
	UBorder* VictoryPanelBorder = CreatePanel(RootCanvas, TEXT("VictoryPanel"), VictoryBox);
	VictoryPanel = VictoryPanelBorder;

	CreateMenuText(VictoryBox, TEXT("VictoryTitleText"),
		FText::FromString(TEXT("天 枢 定 极  ·  迷 雾 尽 散")),
		TEXT("Bold"), 42, SinanMenuColors::BronzeGold, 14.0f);

	VictoryTimeTextBlock = CreateMenuText(VictoryBox, TEXT("VictoryTimeText"),
		FText::FromString(TEXT("通关耗时：00 分 00 秒")),
		TEXT("Bold"), 22, SinanMenuColors::PatinaJade, 26.0f);

	CreateMenuText(VictoryBox, TEXT("VictoryTributeText"),
		FText::FromString(TEXT("“司南之杓，投之于地，其柢指南。” —— 东汉·王充《论衡·是应篇》\n\n辨方位、破迷雾、通山海，千年磁脉至今长明。")),
		TEXT("Regular"), 17, SinanMenuColors::Parchment, 30.0f);

	ReplayButton = CreateMenuButton(VictoryBox, TEXT("ReplayButton"), FText::FromString(TEXT("再探秘境")));
	QuitVictoryButton = CreateMenuButton(VictoryBox, TEXT("QuitVictoryButton"), FText::FromString(TEXT("退出游戏")));

	ApplyFlowState();
}

void USinanMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (!BoundGameMode.IsValid())
	{
		if (UWorld* World = GetWorld())
		{
			BindToGameMode(World->GetAuthGameMode<ASinanGameMode>());
		}
	}

	if (StartButton)
	{
		StartButton->OnClicked.AddUniqueDynamic(this, &USinanMenuWidget::HandleStartClicked);
	}
	if (QuitMainMenuButton)
	{
		QuitMainMenuButton->OnClicked.AddUniqueDynamic(this, &USinanMenuWidget::HandleQuitClicked);
	}
	if (ResumeButton)
	{
		ResumeButton->OnClicked.AddUniqueDynamic(this, &USinanMenuWidget::HandleResumeClicked);
	}
	if (ResetZoneButton)
	{
		ResetZoneButton->OnClicked.AddUniqueDynamic(this, &USinanMenuWidget::HandleResetZoneClicked);
	}
	if (RestartButton)
	{
		RestartButton->OnClicked.AddUniqueDynamic(this, &USinanMenuWidget::HandleRestartClicked);
	}
	if (QuitPauseButton)
	{
		QuitPauseButton->OnClicked.AddUniqueDynamic(this, &USinanMenuWidget::HandleQuitClicked);
	}
	if (ReplayButton)
	{
		ReplayButton->OnClicked.AddUniqueDynamic(this, &USinanMenuWidget::HandleRestartClicked);
	}
	if (QuitVictoryButton)
	{
		QuitVictoryButton->OnClicked.AddUniqueDynamic(this, &USinanMenuWidget::HandleQuitClicked);
	}

	ApplyFlowState();
}

void USinanMenuWidget::NativeDestruct()
{
	UnbindButtons();
	UnbindFromGameMode();

	Super::NativeDestruct();
}

void USinanMenuWidget::BindToGameMode(ASinanGameMode* InGameMode)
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
	InGameMode->OnFlowStateChanged.AddUniqueDynamic(this, &USinanMenuWidget::HandleFlowStateChanged);
}

void USinanMenuWidget::UnbindFromGameMode()
{
	if (ASinanGameMode* GameMode = BoundGameMode.Get())
	{
		GameMode->OnFlowStateChanged.RemoveDynamic(this, &USinanMenuWidget::HandleFlowStateChanged);
	}

	BoundGameMode.Reset();
}

void USinanMenuWidget::UnbindButtons()
{
	if (StartButton)
	{
		StartButton->OnClicked.RemoveDynamic(this, &USinanMenuWidget::HandleStartClicked);
	}
	if (QuitMainMenuButton)
	{
		QuitMainMenuButton->OnClicked.RemoveDynamic(this, &USinanMenuWidget::HandleQuitClicked);
	}
	if (ResumeButton)
	{
		ResumeButton->OnClicked.RemoveDynamic(this, &USinanMenuWidget::HandleResumeClicked);
	}
	if (ResetZoneButton)
	{
		ResetZoneButton->OnClicked.RemoveDynamic(this, &USinanMenuWidget::HandleResetZoneClicked);
	}
	if (RestartButton)
	{
		RestartButton->OnClicked.RemoveDynamic(this, &USinanMenuWidget::HandleRestartClicked);
	}
	if (QuitPauseButton)
	{
		QuitPauseButton->OnClicked.RemoveDynamic(this, &USinanMenuWidget::HandleQuitClicked);
	}
	if (ReplayButton)
	{
		ReplayButton->OnClicked.RemoveDynamic(this, &USinanMenuWidget::HandleRestartClicked);
	}
	if (QuitVictoryButton)
	{
		QuitVictoryButton->OnClicked.RemoveDynamic(this, &USinanMenuWidget::HandleQuitClicked);
	}
}

void USinanMenuWidget::SetFlowState(ESinanFlowState NewState)
{
	DisplayedState = NewState;
	ApplyFlowState();
}

void USinanMenuWidget::ApplyFlowState()
{
	const bool bShowMainMenu = DisplayedState == ESinanFlowState::MainMenu;
	const bool bShowPaused = DisplayedState == ESinanFlowState::Paused;
	const bool bShowVictory = DisplayedState == ESinanFlowState::Victory;
	const bool bShowAnyMenu = bShowMainMenu || bShowPaused || bShowVictory;

	SetVisibility(bShowAnyMenu ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);

	if (BackdropBorder)
	{
		FLinearColor BackdropColor = SinanMenuColors::MistBackdrop;
		if (bShowPaused)
		{
			BackdropColor = SinanMenuColors::PauseBackdrop;
		}
		else if (bShowVictory)
		{
			BackdropColor = SinanMenuColors::VictoryBackdrop;
		}
		BackdropBorder->SetBrushColor(BackdropColor);
	}

	if (MainMenuPanel)
	{
		MainMenuPanel->SetVisibility(bShowMainMenu ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (PausedPanel)
	{
		PausedPanel->SetVisibility(bShowPaused ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (VictoryPanel)
	{
		VictoryPanel->SetVisibility(bShowVictory ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}

	if (bShowVictory)
	{
		RefreshVictoryTime();
	}
}

void USinanMenuWidget::RefreshVictoryTime()
{
	if (!VictoryTimeTextBlock)
	{
		return;
	}

	float ElapsedSeconds = 0.0f;
	if (const ASinanGameMode* GameMode = BoundGameMode.Get())
	{
		ElapsedSeconds = GameMode->ElapsedPlaySeconds;
	}

	const int32 TotalSeconds = FMath::Max(0, FMath::RoundToInt(ElapsedSeconds));
	VictoryTimeTextBlock->SetText(FText::FromString(FString::Printf(
		TEXT("通关耗时：%02d 分 %02d 秒"), TotalSeconds / 60, TotalSeconds % 60)));
}

void USinanMenuWidget::HandleFlowStateChanged(ESinanFlowState NewState)
{
	SetFlowState(NewState);
}

void USinanMenuWidget::HandleStartClicked()
{
	ASinanGameMode* GameMode = BoundGameMode.Get();
	if (!GameMode && GetWorld())
	{
		GameMode = GetWorld()->GetAuthGameMode<ASinanGameMode>();
	}
	if (GameMode)
	{
		GameMode->StartGame();
	}
}

void USinanMenuWidget::HandleResumeClicked()
{
	ASinanGameMode* GameMode = BoundGameMode.Get();
	if (!GameMode && GetWorld())
	{
		GameMode = GetWorld()->GetAuthGameMode<ASinanGameMode>();
	}
	if (GameMode)
	{
		GameMode->TogglePause();
	}
}

void USinanMenuWidget::HandleResetZoneClicked()
{
	ASinanGameMode* GameMode = BoundGameMode.Get();
	if (!GameMode && GetWorld())
	{
		GameMode = GetWorld()->GetAuthGameMode<ASinanGameMode>();
	}
	if (GameMode)
	{
		GameMode->ResetCurrentZoneLodestones();

		if (DisplayedState == ESinanFlowState::Paused)
		{
			GameMode->TogglePause();
		}
	}
}

void USinanMenuWidget::HandleRestartClicked()
{
	ASinanGameMode* GameMode = BoundGameMode.Get();
	if (!GameMode && GetWorld())
	{
		GameMode = GetWorld()->GetAuthGameMode<ASinanGameMode>();
	}
	if (GameMode)
	{
		GameMode->RestartGame();
	}
}

void USinanMenuWidget::HandleQuitClicked()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}
