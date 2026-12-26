#include "Gameplay/SinanMagnetSocket.h"

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/TextBlock.h"
#include "Components/Widget.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Gameplay/SinanLodestone.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"
#include "Styling/SlateColor.h"
#include "UI/SinanWorldLabelWidget.h"
#include "UObject/ConstructorHelpers.h"

namespace SinanSocketStyle
{
	static const FLinearColor IdleLight(0.62f, 0.45f, 0.22f);
	static const FLinearColor MatchedLight(0.18f, 0.78f, 0.72f);
	static const FLinearColor MismatchedLight(0.87f, 0.29f, 0.19f);
	static const FLinearColor IdleStatus(0.86f, 0.82f, 0.74f);
	static const FVector SnapStartOffset(0.0f, 0.0f, 42.0f);
}

ASinanMagnetSocket::ASinanMagnetSocket()
{
	PrimaryActorTick.bCanEverTick = true;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	SocketMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SocketMesh"));
	SocketMesh->SetupAttachment(RootScene);
	SocketMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> FallbackMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (FallbackMesh.Succeeded())
	{
		SocketMesh->SetStaticMesh(FallbackMesh.Object);
	}
	SocketMesh->SetRelativeScale3D(FVector(1.1f, 1.1f, 0.35f));

	StoneSnapPoint = CreateDefaultSubobject<USceneComponent>(TEXT("StoneSnapPoint"));
	StoneSnapPoint->SetupAttachment(RootScene);
	StoneSnapPoint->SetRelativeLocation(FVector(0.0f, 0.0f, 42.0f));

	SocketLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("SocketLight"));
	SocketLight->SetupAttachment(RootScene);
	SocketLight->SetRelativeLocation(FVector(0.0f, 0.0f, 115.0f));
	SocketLight->SetUseInverseSquaredFalloff(false);
	SocketLight->SetLightFalloffExponent(2.6f);
	SocketLight->SetIntensity(IdleLightIntensity);
	SocketLight->SetAttenuationRadius(420.0f);
	SocketLight->SetVolumetricScatteringIntensity(0.35f);
	SocketLight->SetCastShadows(false);
	SocketLight->SetLightColor(SinanSocketStyle::IdleLight);

	LabelWidgetComp = CreateDefaultSubobject<UWidgetComponent>(TEXT("LabelWidgetComp"));
	LabelWidgetComp->SetupAttachment(RootScene);
	LabelWidgetComp->SetRelativeLocation(FVector(0.0f, 0.0f, 150.0f));
	LabelWidgetComp->SetRelativeScale3D(FVector(0.25f));
	LabelWidgetComp->SetWidgetSpace(EWidgetSpace::World);
	LabelWidgetComp->SetWidgetClass(USinanWorldLabelWidget::StaticClass());
	LabelWidgetComp->SetDrawSize(FVector2D(480.0f, 190.0f));
	LabelWidgetComp->SetPivot(FVector2D(0.5f, 0.5f));
	LabelWidgetComp->SetTwoSided(true);
	LabelWidgetComp->SetBlendMode(EWidgetBlendMode::Transparent);
	LabelWidgetComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	LabelWidgetComp->SetCastShadow(false);

	SocketName = FText::FromString(TEXT("磁座"));
}

void ASinanMagnetSocket::BeginPlay()
{
	Super::BeginPlay();

	LastBroadcastPolarity = GetActivePolarity();
	bLastSatisfied = IsSatisfied();
	RefreshLabelAndLight();
}

void ASinanMagnetSocket::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bSnapAnimating)
	{
		if (!IsValid(SlottedStone))
		{
			bSnapAnimating = false;
		}
		else
		{
			SnapAnimElapsed += DeltaTime;
			const float Alpha = FMath::Clamp(SnapAnimElapsed / SnapDuration, 0.0f, 1.0f);
			const float Eased = FMath::InterpEaseOut(0.0f, 1.0f, Alpha, 2.0f);
			SlottedStone->SetActorRelativeLocation(FMath::Lerp(SinanSocketStyle::SnapStartOffset, FVector::ZeroVector, Eased));

			if (Alpha >= 1.0f)
			{
				bSnapAnimating = false;
			}
		}
	}

	if (PingTimeRemaining > 0.0f)
	{
		PingTimeRemaining = FMath::Max(0.0f, PingTimeRemaining - DeltaTime);
		ApplySocketLight();
	}

	// Catch polarity changes made outside this socket (R flip, BP scripts, zone resets).
	if (GetActivePolarity() != LastBroadcastPolarity || IsSatisfied() != bLastSatisfied)
	{
		BroadcastPolarityChanged();
	}

	UpdateLabelFacing();

	if (bLabelDirty)
	{
		ApplyLabelToWidget();
	}
}

bool ASinanMagnetSocket::CanInteract_Implementation(AActor* Interactor) const
{
	if (!IsValid(Interactor))
	{
		return false;
	}

	return IsValid(SlottedStone) || IsValid(SinanHand::GetHeldStone(Interactor));
}

FText ASinanMagnetSocket::GetInteractPrompt_Implementation(AActor* Interactor) const
{
	const ASinanLodestone* Held = SinanHand::GetHeldStone(Interactor);

	if (IsValid(SlottedStone))
	{
		if (IsValid(Held))
		{
			return FText::Format(FText::FromString(TEXT("[E] 交换为手中【{0}】")), SinanMeta::GetPolarityName(Held->Polarity));
		}

		return FText::Format(FText::FromString(TEXT("[E] 取出磁石【{0}】  |  [R] 翻转极性")), SinanMeta::GetPolarityName(SlottedStone->Polarity));
	}

	if (IsValid(Held))
	{
		return FText::Format(FText::FromString(TEXT("[E] 置入磁石【{0}】")), SinanMeta::GetPolarityName(Held->Polarity));
	}

	return FText::GetEmpty();
}

void ASinanMagnetSocket::OnInteract_Implementation(AActor* Interactor)
{
	if (!IsValid(Interactor))
	{
		return;
	}

	ASinanLodestone* Held = SinanHand::GetHeldStone(Interactor);

	// Empty socket + holding -> place.
	if (!IsValid(SlottedStone))
	{
		if (!IsValid(Held))
		{
			return;
		}

		SinanHand::SetHeldStone(Interactor, nullptr);
		PlaceStone(Held);
		return;
	}

	// Occupied socket + empty hand -> pick up.
	if (!IsValid(Held))
	{
		ASinanLodestone* Taken = RemoveStone(true);
		if (IsValid(Taken))
		{
			SinanHand::SetHeldStone(Interactor, Taken);

			if (Taken->PickupSound)
			{
				UGameplayStatics::PlaySoundAtLocation(this, Taken->PickupSound, GetActorLocation());
			}
		}
		return;
	}

	// Occupied socket + holding -> seamless swap.
	ASinanLodestone* Previous = RemoveStone(true);
	SinanHand::SetHeldStone(Interactor, Previous);
	PlaceStone(Held);
}

void ASinanMagnetSocket::SetHighlighted_Implementation(bool bHighlight)
{
	if (bIsHighlighted == bHighlight)
	{
		return;
	}

	bIsHighlighted = bHighlight;
	ApplySocketLight();
}

bool ASinanMagnetSocket::IsOccupied() const
{
	return IsValid(SlottedStone);
}

ESinanPolarity ASinanMagnetSocket::GetActivePolarity() const
{
	return IsValid(SlottedStone) ? SlottedStone->Polarity : ESinanPolarity::Neutral;
}

bool ASinanMagnetSocket::IsSatisfied() const
{
	if (!IsValid(SlottedStone))
	{
		return false;
	}

	return RequiredPolarity == ESinanPolarity::Neutral || SlottedStone->Polarity == RequiredPolarity;
}

bool ASinanMagnetSocket::PlaceStone(ASinanLodestone* Stone)
{
	if (!IsValid(Stone) || Stone == SlottedStone || IsValid(SlottedStone))
	{
		return false;
	}

	if (AActor* Holder = Stone->GetHolderActor())
	{
		SinanHand::SetHeldStone(Holder, nullptr);
	}

	if (ASinanMagnetSocket* OtherSocket = Stone->GetCurrentSocket())
	{
		if (OtherSocket != this)
		{
			OtherSocket->RemoveStone(false);
		}
	}

	SlottedStone = Stone;
	Stone->SetSlottedIn(this);
	Stone->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	Stone->AttachToComponent(StoneSnapPoint, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	Stone->SetActorRelativeLocation(SinanSocketStyle::SnapStartOffset);

	SnapAnimElapsed = 0.0f;
	bSnapAnimating = true;

	if (PlaceVFX)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, PlaceVFX, StoneSnapPoint->GetComponentLocation());
	}

	if (PlaceSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, PlaceSound, GetActorLocation());
	}

	BroadcastPolarityChanged();
	return true;
}

ASinanLodestone* ASinanMagnetSocket::RemoveStone(bool bPlayFeedback)
{
	if (!IsValid(SlottedStone))
	{
		SlottedStone = nullptr;
		return nullptr;
	}

	ASinanLodestone* Stone = SlottedStone;
	SlottedStone = nullptr;
	bSnapAnimating = false;

	Stone->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	Stone->SetSlottedIn(nullptr);

	if (bPlayFeedback && RemoveSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, RemoveSound, GetActorLocation());
	}

	BroadcastPolarityChanged();
	return Stone;
}

void ASinanMagnetSocket::FlipSlottedStone()
{
	if (!IsValid(SlottedStone))
	{
		return;
	}

	SlottedStone->FlipPolarity();
	BroadcastPolarityChanged();
}

void ASinanMagnetSocket::PulsePing()
{
	PingTimeRemaining = PingDuration;
	ApplySocketLight();
}

void ASinanMagnetSocket::BroadcastPolarityChanged()
{
	LastBroadcastPolarity = GetActivePolarity();
	bLastSatisfied = IsSatisfied();

	RefreshLabelAndLight();
	OnSocketPolarityChanged.Broadcast(this, LastBroadcastPolarity);
}

void ASinanMagnetSocket::RefreshLabelAndLight()
{
	CachedLabelTitle = SocketName.IsEmpty() ? FText::FromString(TEXT("磁座")) : SocketName;

	if (RequiredPolarity == ESinanPolarity::Neutral)
	{
		CachedLabelTitle = FText::Format(FText::FromString(TEXT("{0}\n双向磁控：【阳/阴】")), CachedLabelTitle);
	}
	else
	{
		CachedLabelTitle = FText::Format(
			FText::FromString(TEXT("{0}\n需求：【{1}】")),
			CachedLabelTitle,
			SinanMeta::GetPolarityName(RequiredPolarity));
	}

	if (!IsValid(SlottedStone))
	{
		CachedLabelStatus = FText::FromString(TEXT("空置 · 置入磁石以导通"));
		CachedStatusColor = SinanSocketStyle::IdleStatus;
	}
	else if (IsSatisfied())
	{
		CachedLabelStatus = FText::Format(
			FText::FromString(TEXT("已导通：【{0}】")),
			SinanMeta::GetPolarityName(SlottedStone->Polarity));
		CachedStatusColor = SinanSocketStyle::MatchedLight;
	}
	else
	{
		CachedLabelStatus = FText::Format(
			FText::FromString(TEXT("不匹配：当前【{0}】")),
			SinanMeta::GetPolarityName(SlottedStone->Polarity));
		CachedStatusColor = SinanSocketStyle::MismatchedLight;
	}

	bLabelDirty = true;
	ApplySocketLight();
}

void ASinanMagnetSocket::ApplyLabelToWidget()
{
	if (!LabelWidgetComp)
	{
		return;
	}

	USinanWorldLabelWidget* LabelWidget = Cast<USinanWorldLabelWidget>(LabelWidgetComp->GetUserWidgetObject());
	if (!LabelWidget || !LabelWidget->WidgetTree)
	{
		// The widget component instantiates its widget lazily; retry on a later tick.
		return;
	}

	TArray<UTextBlock*> TextBlocks;
	LabelWidget->WidgetTree->ForEachWidget([&TextBlocks](UWidget* Widget)
	{
		if (UTextBlock* TextBlock = Cast<UTextBlock>(Widget))
		{
			TextBlocks.Add(TextBlock);
		}
	});

	if (TextBlocks.Num() > 1)
	{
		TextBlocks[0]->SetText(CachedLabelTitle);
		TextBlocks[1]->SetText(CachedLabelStatus);
		TextBlocks[1]->SetColorAndOpacity(FSlateColor(CachedStatusColor));
	}
	else if (TextBlocks.Num() == 1)
	{
		TextBlocks[0]->SetText(FText::Format(FText::FromString(TEXT("{0}\n{1}")), CachedLabelTitle, CachedLabelStatus));
		TextBlocks[0]->SetColorAndOpacity(FSlateColor(CachedStatusColor));
	}

	LabelWidgetComp->RequestRedraw();
	bLabelDirty = false;
}

void ASinanMagnetSocket::UpdateLabelFacing()
{
	if (!LabelWidgetComp)
	{
		return;
	}

	APlayerCameraManager* CameraManager = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!CameraManager)
	{
		return;
	}

	const FVector ToCamera = CameraManager->GetCameraLocation() - LabelWidgetComp->GetComponentLocation();
	if (ToCamera.IsNearlyZero())
	{
		return;
	}

	FRotator FaceRotation = ToCamera.Rotation();
	FaceRotation.Roll = 0.0f;
	LabelWidgetComp->SetWorldRotation(FaceRotation);
}

void ASinanMagnetSocket::ApplySocketLight()
{
	if (!SocketLight)
	{
		return;
	}

	FLinearColor LightColor = SinanSocketStyle::IdleLight;
	float Intensity = IdleLightIntensity;

	if (IsValid(SlottedStone))
	{
		if (IsSatisfied())
		{
			LightColor = SinanSocketStyle::MatchedLight;
			Intensity = MatchedLightIntensity;
		}
		else
		{
			LightColor = SinanSocketStyle::MismatchedLight;
			Intensity = MismatchedLightIntensity;
		}
	}

	if (bIsHighlighted)
	{
		Intensity += HighlightIntensityBoost;
	}

	const float PingAlpha = FMath::Clamp(PingTimeRemaining / PingDuration, 0.0f, 1.0f);
	Intensity += PingIntensityBoost * PingAlpha;

	SocketLight->SetLightColor(LightColor);
	SocketLight->SetIntensity(Intensity);
}
