#include "Gameplay/SinanLodestone.h"

#include "Core/SinanMagneticSubsystem.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Gameplay/SinanMagnetSocket.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Player/SinanCompassComponent.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

namespace SinanHand
{
	ASinanLodestone* GetHeldStone(const AActor* Interactor)
	{
		if (!IsValid(Interactor))
		{
			return nullptr;
		}

		const USinanCompassComponent* Compass = Interactor->FindComponentByClass<USinanCompassComponent>();
		if (!Compass)
		{
			return nullptr;
		}

		ASinanLodestone* Held = Compass->HeldStone;
		return IsValid(Held) ? Held : nullptr;
	}

	void SetHeldStone(AActor* Interactor, ASinanLodestone* Stone)
	{
		if (!IsValid(Interactor))
		{
			return;
		}

		USinanCompassComponent* Compass = Interactor->FindComponentByClass<USinanCompassComponent>();
		if (!Compass)
		{
			return;
		}

		ASinanLodestone* Previous = Compass->HeldStone;
		if (Previous == Stone)
		{
			return;
		}

		if (IsValid(Previous))
		{
			Previous->SetHeldBy(nullptr);
		}

		Compass->HeldStone = Stone;

		if (IsValid(Stone))
		{
			Stone->SetHeldBy(Interactor);
		}

		Compass->OnHeldStoneChanged.Broadcast(Stone);
	}
}

ASinanLodestone::ASinanLodestone()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	StoneMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StoneMesh"));
	StoneMesh->SetupAttachment(SceneRoot);
	StoneMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	StoneMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	StoneMesh->SetSimulatePhysics(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> FallbackMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (FallbackMesh.Succeeded())
	{
		StoneMesh->SetStaticMesh(FallbackMesh.Object);
	}
	StoneMesh->SetRelativeScale3D(FVector(0.34f, 0.26f, 0.2f));

	GlowLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("GlowLight"));
	GlowLight->SetupAttachment(SceneRoot);
	GlowLight->SetRelativeLocation(FVector(0.0f, 0.0f, 36.0f));
	GlowLight->SetUseInverseSquaredFalloff(false);
	GlowLight->SetLightFalloffExponent(3.0f);
	GlowLight->SetIntensity(GlowIntensity);
	GlowLight->SetAttenuationRadius(320.0f);
	GlowLight->SetVolumetricScatteringIntensity(0.25f);
	GlowLight->SetCastShadows(false);
	GlowLight->SetLightColor(SinanMeta::GetPolarityColor(Polarity));
}

void ASinanLodestone::BeginPlay()
{
	Super::BeginPlay();

	InitialPolarity = Polarity;
	HomeTransform = GetActorTransform();
	HomeRelativeTransform = GetRootComponent()->GetRelativeTransform();
	HomeAttachParent = GetRootComponent()->GetAttachParent();

	if (StoneMesh)
	{
		MeshBaseQuat = StoneMesh->GetRelativeRotation().Quaternion();

		const int32 NumMaterials = StoneMesh->GetNumMaterials();
		for (int32 MaterialIndex = 0; MaterialIndex < NumMaterials; ++MaterialIndex)
		{
			if (UMaterialInstanceDynamic* DynamicMaterial = StoneMesh->CreateAndSetMaterialInstanceDynamic(MaterialIndex))
			{
				DynamicMaterials.Add(DynamicMaterial);
			}
		}
	}

	if (UWorld* World = GetWorld())
	{
		if (USinanMagneticSubsystem* Subsystem = World->GetSubsystem<USinanMagneticSubsystem>())
		{
			Subsystem->RegisterLodestone(this);
		}
	}

	RefreshVisuals();
}

void ASinanLodestone::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		if (USinanMagneticSubsystem* Subsystem = World->GetSubsystem<USinanMagneticSubsystem>())
		{
			Subsystem->UnregisterLodestone(this);
		}
	}

	Super::EndPlay(EndPlayReason);
}

void ASinanLodestone::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bFlipAnimating)
	{
		FlipAnimElapsed += DeltaTime;
		const float Alpha = FMath::Clamp(FlipAnimElapsed / FlipDuration, 0.0f, 1.0f);
		const float Eased = FMath::InterpEaseOut(0.0f, 1.0f, Alpha, 2.2f);
		FlipRollDegrees = FMath::Lerp(FlipStartRollDegrees, FlipTargetRollDegrees, Eased);
		ApplyMeshFlip();

		if (Alpha >= 1.0f)
		{
			bFlipAnimating = false;
		}
	}

	if (PingTimeRemaining > 0.0f)
	{
		PingTimeRemaining = FMath::Max(0.0f, PingTimeRemaining - DeltaTime);
		ApplyGlowIntensity();
	}
}

bool ASinanLodestone::CanInteract_Implementation(AActor* Interactor) const
{
	return !bIsHeld && !bIsSlotted;
}

FText ASinanLodestone::GetInteractPrompt_Implementation(AActor* Interactor) const
{
	return FText::Format(FText::FromString(TEXT("[E] 拾取磁石【{0}】")), SinanMeta::GetPolarityName(Polarity));
}

void ASinanLodestone::OnInteract_Implementation(AActor* Interactor)
{
	if (!IsValid(Interactor) || bIsHeld || bIsSlotted)
	{
		return;
	}

	// The hand can only carry one stone at a time.
	if (IsValid(SinanHand::GetHeldStone(Interactor)))
	{
		return;
	}

	SinanHand::SetHeldStone(Interactor, this);

	if (PickupSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, PickupSound, GetActorLocation());
	}
}

void ASinanLodestone::SetHighlighted_Implementation(bool bHighlight)
{
	if (bIsHighlighted == bHighlight)
	{
		return;
	}

	bIsHighlighted = bHighlight;
	ApplyGlowIntensity();
}

void ASinanLodestone::FlipPolarity()
{
	SetPolarity(SinanMeta::GetOppositePolarity(Polarity), true);
}

void ASinanLodestone::SetPolarity(ESinanPolarity NewPolarity, bool bPlayFeedback)
{
	const bool bChanged = (Polarity != NewPolarity);
	Polarity = NewPolarity;

	if (bChanged && bPlayFeedback)
	{
		if (FlipSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, FlipSound, GetActorLocation());
		}

		FlipStartRollDegrees = FlipRollDegrees;
		FlipTargetRollDegrees = FlipRollDegrees + 180.0f;
		FlipAnimElapsed = 0.0f;
		bFlipAnimating = true;
	}

	RefreshVisuals();
}

void ASinanLodestone::PulsePing()
{
	PingTimeRemaining = PingDuration;
	ApplyGlowIntensity();
}

void ASinanLodestone::ResetToHome()
{
	if (ASinanMagnetSocket* Socket = CurrentSocket.Get())
	{
		Socket->RemoveStone(false);
	}
	CurrentSocket.Reset();
	bIsSlotted = false;

	if (AActor* Holder = HolderActor.Get())
	{
		SinanHand::SetHeldStone(Holder, nullptr);
	}
	HolderActor.Reset();
	bIsHeld = false;

	if (USceneComponent* Parent = HomeAttachParent.Get())
	{
		GetRootComponent()->AttachToComponent(Parent, FAttachmentTransformRules::KeepWorldTransform);
		GetRootComponent()->SetRelativeTransform(HomeRelativeTransform, false, nullptr, ETeleportType::TeleportPhysics);
	}
	else
	{
		DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		SetActorTransform(HomeTransform, false, nullptr, ETeleportType::TeleportPhysics);
	}

	Polarity = InitialPolarity;
	bFlipAnimating = false;
	FlipRollDegrees = 0.0f;
	FlipStartRollDegrees = 0.0f;
	FlipTargetRollDegrees = 0.0f;
	ApplyMeshFlip();

	PingTimeRemaining = 0.0f;
	bIsHighlighted = false;

	UpdateCollisionState();
	RefreshVisuals();
}

void ASinanLodestone::RefreshVisuals()
{
	const FLinearColor PolarityColor = SinanMeta::GetPolarityColor(Polarity);

	if (GlowLight)
	{
		GlowLight->SetLightColor(PolarityColor);
	}

	for (UMaterialInstanceDynamic* DynamicMaterial : DynamicMaterials)
	{
		if (DynamicMaterial)
		{
			DynamicMaterial->SetVectorParameterValue(TEXT("PolarityColor"), PolarityColor);
		}
	}

	ApplyGlowIntensity();
}

void ASinanLodestone::SetHeldBy(AActor* NewHolder)
{
	HolderActor = NewHolder;
	bIsHeld = IsValid(NewHolder);
	UpdateCollisionState();
	ApplyGlowIntensity();
}

void ASinanLodestone::SetSlottedIn(ASinanMagnetSocket* Socket)
{
	CurrentSocket = Socket;
	bIsSlotted = IsValid(Socket);
	UpdateCollisionState();
}

void ASinanLodestone::UpdateCollisionState()
{
	if (!StoneMesh)
	{
		return;
	}

	// A carried / slotted stone must never block the camera interaction trace.
	const bool bCarried = bIsHeld || bIsSlotted;
	StoneMesh->SetCollisionEnabled(bCarried ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryOnly);
}

void ASinanLodestone::ApplyGlowIntensity()
{
	if (!GlowLight)
	{
		return;
	}

	float Intensity = bIsHeld ? (GlowIntensity * 0.45f) : GlowIntensity;
	if (bIsHighlighted)
	{
		Intensity *= HighlightIntensityBoost;
	}

	const float PingAlpha = FMath::Clamp(PingTimeRemaining / PingDuration, 0.0f, 1.0f);
	Intensity *= 1.0f + PingIntensityBoost * PingAlpha;

	GlowLight->SetIntensity(Intensity);
}

void ASinanLodestone::ApplyMeshFlip()
{
	if (!StoneMesh)
	{
		return;
	}

	const FQuat FlipQuat(FVector::ForwardVector, FMath::DegreesToRadians(FlipRollDegrees));
	StoneMesh->SetRelativeRotation((MeshBaseQuat * FlipQuat).Rotator());
}
