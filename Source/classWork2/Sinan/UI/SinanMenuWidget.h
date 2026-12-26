#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/SinanTypes.h"
#include "SinanMenuWidget.generated.h"

class ASinanGameMode;
class UBorder;
class UButton;
class UCanvasPanel;
class UTextBlock;
class UVerticalBox;

/**
 * 流程菜单：主菜单 / 暂停 / 通关三套面板，纯 C++ 自建 WidgetTree。
 * 面板切换由 ASinanPlayerController 的 SetFlowState 或 GameMode 的 OnFlowStateChanged 驱动。
 */
UCLASS()
class CLASSWORK2_API USinanMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 切换显示的面板（Playing 时全部折叠）。 */
	UFUNCTION(BlueprintCallable, Category = "Sinan|UI")
	void SetFlowState(ESinanFlowState NewState);

	UFUNCTION(BlueprintPure, Category = "Sinan|UI")
	ESinanFlowState GetFlowState() const { return DisplayedState; }

	/** 绑定（或换绑）GameMode；按钮回调与委托均在 NativeDestruct 中解除。 */
	UFUNCTION(BlueprintCallable, Category = "Sinan|UI")
	void BindToGameMode(ASinanGameMode* InGameMode);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	void BuildWidgetTree();
	void UnbindFromGameMode();
	void UnbindButtons();
	void ApplyFlowState();
	void RefreshVictoryTime();

	UBorder* CreatePanel(UCanvasPanel* RootCanvas, const FName& PanelName, UVerticalBox*& OutBox);
	UTextBlock* CreateMenuText(UVerticalBox* ParentBox, const FName& WidgetName, const FText& Text, const FName& TypefaceName, uint16 FontSize, const FLinearColor& Color, float BottomPadding);
	UButton* CreateMenuButton(UVerticalBox* ParentBox, const FName& ButtonName, const FText& LabelText);

	UFUNCTION()
	void HandleFlowStateChanged(ESinanFlowState NewState);

	UFUNCTION()
	void HandleStartClicked();

	UFUNCTION()
	void HandleResumeClicked();

	UFUNCTION()
	void HandleResetZoneClicked();

	UFUNCTION()
	void HandleRestartClicked();

	UFUNCTION()
	void HandleQuitClicked();

	UPROPERTY(Transient)
	TObjectPtr<UBorder> BackdropBorder;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> MainMenuPanel;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> PausedPanel;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> VictoryPanel;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> VictoryTimeTextBlock;

	UPROPERTY(Transient)
	TObjectPtr<UButton> StartButton;

	UPROPERTY(Transient)
	TObjectPtr<UButton> QuitMainMenuButton;

	UPROPERTY(Transient)
	TObjectPtr<UButton> ResumeButton;

	UPROPERTY(Transient)
	TObjectPtr<UButton> ResetZoneButton;

	UPROPERTY(Transient)
	TObjectPtr<UButton> RestartButton;

	UPROPERTY(Transient)
	TObjectPtr<UButton> QuitPauseButton;

	UPROPERTY(Transient)
	TObjectPtr<UButton> ReplayButton;

	UPROPERTY(Transient)
	TObjectPtr<UButton> QuitVictoryButton;

	ESinanFlowState DisplayedState = ESinanFlowState::MainMenu;

	TWeakObjectPtr<ASinanGameMode> BoundGameMode;
};

