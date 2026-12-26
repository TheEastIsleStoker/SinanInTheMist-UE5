#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/SinanTypes.h"
#include "Engine/EngineBaseTypes.h"
#include "SinanHUDWidget.generated.h"

class ASinanGameMode;
class ASinanLodestone;
class UBorder;
class UImage;
class UProgressBar;
class USinanCompassComponent;
class USizeBox;
class UTextBlock;
class UWidget;

/**
 * 探索态 HUD：罗盘与磁场遥测条、境名与手持磁石卡、准星、交互提示、Toast、操作提示。
 * 纯 C++ 自建 WidgetTree，通过动态委托与 USinanCompassComponent / ASinanGameMode 通信。
 */
UCLASS()
class CLASSWORK2_API USinanHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 绑定（或换绑）玩家罗盘组件；会在 NativeDestruct 中解除全部委托。 */
	UFUNCTION(BlueprintCallable, Category = "Sinan|UI")
	void BindToCompass(USinanCompassComponent* InCompass);

	/** 绑定（或换绑）GameMode；会在 NativeDestruct 中解除全部委托。 */
	UFUNCTION(BlueprintCallable, Category = "Sinan|UI")
	void BindToGameMode(ASinanGameMode* InGameMode);

	/** 顶部 Toast 横幅，ToastDuration 秒后自动隐藏。 */
	UFUNCTION(BlueprintCallable, Category = "Sinan|UI")
	void ShowToast(const FText& Message);

	UFUNCTION(BlueprintCallable, Category = "Sinan|UI")
	void HideToast();

	UFUNCTION(BlueprintCallable, Category = "Sinan|UI")
	void SetZoneIndex(int32 NewZoneIndex);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	void BuildWidgetTree();
	void UnbindFromCompass();
	void UnbindFromGameMode();
	void RefreshAll();
	void ApplyPrompt(const FText& NewPrompt);
	void ApplyFocus(bool bFocused);
	void ApplyTelemetry(float HeadingDegrees, float TargetRelativeAngle, float InterferenceLevel, float PulseCooldownAlpha);
	void RefreshHeldStoneCard();

	UFUNCTION()
	void HandlePromptChanged(const FText& NewPrompt);

	UFUNCTION()
	void HandleHeldStoneChanged(ASinanLodestone* NewStone);

	UFUNCTION()
	void HandleFocusChanged(bool bFocused);

	UFUNCTION()
	void HandleCompassTelemetry(float HeadingDegrees, float TargetRelativeAngle, float InterferenceLevel, float PulseCooldownAlpha);

	UFUNCTION()
	void HandleZoneChanged(int32 NewZoneIndex);

	UFUNCTION()
	void HandleToastMessage(const FText& Message);

	/** 世界偏航角（度）中对应“正北”的取值；用于把遥测航向换算成 北/东/南/西。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|UI", meta = (AllowPrivateAccess = "true", ClampMin = "-180.0", ClampMax = "180.0"))
	float NorthWorldYaw = 0.0f;

	/** 干扰强度超过该阈值即切换为朱砂色强干扰告警。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|UI", meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ClampMax = "1.0"))
	float InterferenceWarningThreshold = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|UI", meta = (AllowPrivateAccess = "true", ClampMin = "0.1"))
	float ToastDuration = 2.6f;

	FTimerHandle ToastTimerHandle;

	TWeakObjectPtr<USinanCompassComponent> BoundCompass;
	TWeakObjectPtr<ASinanGameMode> BoundGameMode;
	TWeakObjectPtr<ASinanLodestone> CachedHeldStone;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> CompassBarBorder;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CardinalTextBlock;

	UPROPERTY(Transient)
	TObjectPtr<UImage> CompassArrowImage;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> BearingTextBlock;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> StatusTextBlock;

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> PulseProgressBar;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ZoneTitleTextBlock;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PolarityCardTextBlock;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ObjectiveTitleTextBlock;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ObjectiveHintTextBlock;

	UPROPERTY(Transient)
	TObjectPtr<USizeBox> CrosshairSizeBox;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> CrosshairBorder;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> PromptBorder;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PromptTextBlock;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> ToastBorder;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ToastTextBlock;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> HintTextBlock;

	FText CachedPrompt;
	FText CachedToast;

	int32 CachedZoneIndex = 1;

	bool bCachedFocus = false;
	bool bHasTelemetry = false;
	float CachedHeadingDegrees = 0.0f;
	float CachedTargetRelativeAngle = 0.0f;
	float CachedInterferenceLevel = 0.0f;
	float CachedPulseCooldownAlpha = 0.0f;

	bool bCardShowsStone = false;
	ESinanPolarity CardPolarity = ESinanPolarity::Neutral;
};

