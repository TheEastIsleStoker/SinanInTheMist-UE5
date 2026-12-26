#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SinanTypes.h"
#include "SinanGameMode.generated.h"

class ASinanCharacter;
class ASinanPlayerController;
class USinanMagneticSubsystem;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSinanFlowStateChanged, ESinanFlowState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSinanZoneChanged, int32, ZoneIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSinanToastMessage, const FText&, Message);

UCLASS()
class CLASSWORK2_API ASinanGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASinanGameMode();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Flow")
	ESinanFlowState FlowState = ESinanFlowState::MainMenu;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Flow")
	int32 CurrentZoneIndex = 1;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Flow")
	float ElapsedPlaySeconds = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Flow")
	FTransform InitialStartTransform = FTransform::Identity;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Flow")
	FTransform CurrentRespawnTransform = FTransform::Identity;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Flow")
	bool bHasRespawnTransform = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Flow")
	bool bStartInMainMenu = true;

	UPROPERTY(BlueprintAssignable, Category = "Sinan|Flow")
	FSinanFlowStateChanged OnFlowStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Sinan|Flow")
	FSinanZoneChanged OnZoneChanged;

	UPROPERTY(BlueprintAssignable, Category = "Sinan|Flow")
	FSinanToastMessage OnToastMessage;

	UFUNCTION(BlueprintCallable, Category = "Sinan|Flow")
	void StartGame();

	UFUNCTION(BlueprintCallable, Category = "Sinan|Flow")
	void TogglePause();

	UFUNCTION(BlueprintCallable, Category = "Sinan|Flow")
	void RestartGame();

	UFUNCTION(BlueprintCallable, Category = "Sinan|Flow")
	void TriggerVictory();

	UFUNCTION(BlueprintCallable, Category = "Sinan|Flow")
	void SetCurrentZone(int32 NewZone, const FTransform& RespawnTransform);

	UFUNCTION(BlueprintCallable, Category = "Sinan|Flow")
	void ResetCurrentZoneLodestones();

	UFUNCTION(BlueprintCallable, Category = "Sinan|Flow")
	void RespawnPlayer();

	UFUNCTION(BlueprintCallable, Category = "Sinan|Flow")
	void BroadcastToast(const FText& Message);

	UFUNCTION(BlueprintCallable, Category = "Sinan|Flow")
	void AdvanceGuideToZone(int32 NextZoneIndex);

	UFUNCTION(BlueprintPure, Category = "Sinan|Guidance")
	FText GetCurrentObjectiveTitle() const { return CurrentObjectiveTitle; }

	UFUNCTION(BlueprintPure, Category = "Sinan|Guidance")
	FText GetCurrentObjectiveHint() const { return CurrentObjectiveHint; }

	UFUNCTION(BlueprintPure, Category = "Sinan|Guidance")
	FString GetCurrentGuideTargetName() const { return CurrentGuideTargetName; }

	UFUNCTION(BlueprintPure, Category = "Sinan|Guidance")
	float GetDistanceToGuideTargetMeters(const FVector& FromLocation) const;

	virtual void StartPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	void SetFlowState(ESinanFlowState NewState);
	void UpdateDynamicGuidance();

	FText CurrentObjectiveTitle;
	FText CurrentObjectiveHint;
	FString CurrentGuideTargetName;
	FVector CurrentGuideTargetLocation = FVector::ZeroVector;
	bool bHasGuideTargetLocation = false;
	float GuidanceRefreshAccum = 0.0f;
};

