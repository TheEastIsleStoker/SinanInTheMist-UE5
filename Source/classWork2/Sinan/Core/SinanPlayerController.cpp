#include "Core/SinanPlayerController.h"

#include "Blueprint/UserWidget.h"
#include "Core/SinanGameMode.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Framework/Application/SlateApplication.h"
#include "Player/SinanCharacter.h"
#include "Player/SinanCompassComponent.h"
#include "UI/SinanHUDWidget.h"
#include "UI/SinanMenuWidget.h"

ASinanPlayerController::ASinanPlayerController()
{
	PrimaryActorTick.bCanEverTick = true;
	HUDWidgetClass = USinanHUDWidget::StaticClass();
	MenuWidgetClass = USinanMenuWidget::StaticClass();
}

void ASinanPlayerController::BeginPlay()
{
	Super::BeginPlay();
	CreateInterfaceWidgets();
	BindPawnCompass(GetPawn());

	if (ASinanGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ASinanGameMode>() : nullptr)
	{
		GM->OnFlowStateChanged.AddUniqueDynamic(this, &ASinanPlayerController::HandleFlowStateChanged);
		if (IsValid(HUDWidget))
		{
			HUDWidget->BindToGameMode(GM);
		}
		if (IsValid(MenuWidget))
		{
			MenuWidget->BindToGameMode(GM);
		}
		HandleFlowStateChanged(GM->FlowState);
	}
}

void ASinanPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	CreateInterfaceWidgets();
	BindPawnCompass(InPawn);
}

void ASinanPlayerController::CreateInterfaceWidgets()
{
	if (!IsLocalController())
	{
		return;
	}

	if (!IsValid(HUDWidget))
	{
		TSubclassOf<USinanHUDWidget> ClassToUse = HUDWidgetClass ? HUDWidgetClass : TSubclassOf<USinanHUDWidget>(USinanHUDWidget::StaticClass());
		HUDWidget = CreateWidget<USinanHUDWidget>(this, ClassToUse);
		if (IsValid(HUDWidget))
		{
			HUDWidget->AddToViewport(10);
			HUDWidget->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (!IsValid(MenuWidget))
	{
		TSubclassOf<USinanMenuWidget> ClassToUse = MenuWidgetClass ? MenuWidgetClass : TSubclassOf<USinanMenuWidget>(USinanMenuWidget::StaticClass());
		MenuWidget = CreateWidget<USinanMenuWidget>(this, ClassToUse);
		if (IsValid(MenuWidget))
		{
			MenuWidget->AddToViewport(50);
			MenuWidget->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

void ASinanPlayerController::BindPawnCompass(APawn* InPawn)
{
	if (!IsValid(HUDWidget) || !IsValid(InPawn))
	{
		return;
	}

	if (USinanCompassComponent* CompassComp = InPawn->FindComponentByClass<USinanCompassComponent>())
	{
		HUDWidget->BindToCompass(CompassComp);
	}
}

void ASinanPlayerController::HandleFlowStateChanged(ESinanFlowState NewState)
{
	const bool bPlaying = (NewState == ESinanFlowState::Playing);
	CreateInterfaceWidgets();

	if (IsValid(HUDWidget))
	{
		HUDWidget->SetVisibility(bPlaying ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (IsValid(MenuWidget))
	{
		MenuWidget->SetVisibility(bPlaying ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
		MenuWidget->SetFlowState(NewState);
	}

	ApplyInputModeForState(bPlaying);
}

void ASinanPlayerController::ShowMenu(const bool bShow)
{
	HandleFlowStateChanged(bShow ? ESinanFlowState::Paused : ESinanFlowState::Playing);
}

void ASinanPlayerController::ApplyInputModeForState(const bool bPlaying)
{
	SetPause(!bPlaying);
	bShowMouseCursor = !bPlaying;
	bEnableClickEvents = !bPlaying;
	bEnableMouseOverEvents = !bPlaying;

	if (bPlaying)
	{
		if (ASinanCharacter* SinanChar = Cast<ASinanCharacter>(GetPawn()))
		{
			SinanChar->RegisterMappingContext();
		}

		FInputModeGameOnly GameInput;
		SetInputMode(GameInput);

		if (FSlateApplication::IsInitialized())
		{
			FSlateApplication::Get().SetAllUserFocusToGameViewport();
		}
	}
	else
	{
		FInputModeGameAndUI UIInput;
		UIInput.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		UIInput.SetHideCursorDuringCapture(false);
		SetInputMode(UIInput);
	}
}
