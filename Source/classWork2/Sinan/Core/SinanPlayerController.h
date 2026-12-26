#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Core/SinanTypes.h"
#include "SinanPlayerController.generated.h"

class USinanHUDWidget;
class USinanMenuWidget;

UCLASS()
class CLASSWORK2_API ASinanPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ASinanPlayerController();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|UI")
	TSubclassOf<USinanHUDWidget> HUDWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|UI")
	TSubclassOf<USinanMenuWidget> MenuWidgetClass;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Sinan|UI")
	TObjectPtr<USinanHUDWidget> HUDWidget;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Transient, Category = "Sinan|UI")
	TObjectPtr<USinanMenuWidget> MenuWidget;

	UFUNCTION(BlueprintCallable, Category = "Sinan|UI")
	void CreateInterfaceWidgets();

	UFUNCTION(BlueprintCallable, Category = "Sinan|UI")
	void ShowMenu(bool bShow);

	virtual void OnPossess(APawn* InPawn) override;
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleFlowStateChanged(ESinanFlowState NewState);

	void BindPawnCompass(APawn* InPawn);
	void ApplyInputModeForState(bool bPlaying);
};
