#include "Player/SinanCompassComponent.h"

#include "Core/ISinanInteractable.h"
#include "Core/SinanMagneticSubsystem.h"
#include "Core/SinanTypes.h"
#include "Gameplay/SinanLodestone.h"
#include "Gameplay/SinanMagnetSocket.h"
#include "Gameplay/SinanMechanisms.h"
#include "Player/SinanCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"

USinanCompassComponent::USinanCompassComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// Runs after the controller/camera update so the held stone and the plate follow this frame's view.
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

void USinanCompassComponent::BeginPlay()
{
	Super::BeginPlay();

	CacheOwnerParts();
	JitterSeed = FMath::FRandRange(0.f, 1000.f);
}

void USinanCompassComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsValid(FocusedActor))
	{
		ISinanInteractable::Execute_SetHighlighted(FocusedActor, false);
	}
	FocusedActor = nullptr;

	if (ASinanLodestone* Stone = ReleaseHeldStone())
	{
		Stone->ResetToHome();
	}

	Super::EndPlay(EndPlayReason);
}

void USinanCompassComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!OwnerCharacter)
	{
		CacheOwnerParts();
	}

	PulseCooldownRemaining = FMath::Max(0.f, PulseCooldownRemaining - DeltaTime);

	UpdateFocusTrace();
	UpdateHeldStone(DeltaTime);
	UpdateSpoonPhysics(DeltaTime);
	UpdateInspectLerp(DeltaTime);
	BroadcastTelemetry();
}

void USinanCompassComponent::CacheOwnerParts()
{
	OwnerCharacter = Cast<ASinanCharacter>(GetOwner());
	if (!OwnerCharacter)
	{
		return;
	}

	CameraComp = OwnerCharacter->GetFirstPersonCamera();
	SinanPivot = OwnerCharacter->GetSinanPivot();
	PlateMesh = OwnerCharacter->GetSinanPlateMesh();
	SpoonMesh = OwnerCharacter->GetSinanSpoonMesh();
	HoldPoint = OwnerCharacter->GetStoneHoldPoint();
}

// --------------------------------------------------------------------- interaction

void USinanCompassComponent::UpdateFocusTrace()
{
	UWorld* World = GetWorld();
	AActor* Owner = GetOwner();
	if (!World || !Owner || !CameraComp)
	{
		return;
	}

	const FVector Start = CameraComp->GetComponentLocation();
	const FVector End = Start + CameraComp->GetForwardVector() * TraceDistance;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(SinanCompassTrace), false, Owner);
	if (HeldStone)
	{
		Params.AddIgnoredActor(HeldStone);
	}

	FHitResult Hit;
	AActor* NewFocus = nullptr;
	if (World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params) && IsValid(Hit.GetActor()))
	{
		AActor* HitActor = Hit.GetActor();
		if (HitActor->GetClass()->ImplementsInterface(USinanInteractable::StaticClass()))
		{
			NewFocus = HitActor;
		}
	}

	// A stone resting in a socket is always addressed through the socket, which owns the
	// place / pick up / swap bookkeeping; only loose stones are picked up directly.
	if (const ASinanLodestone* Stone = Cast<ASinanLodestone>(NewFocus))
	{
		if (AActor* Parent = Stone->GetAttachParentActor())
		{
			NewFocus = Parent->GetClass()->ImplementsInterface(USinanInteractable::StaticClass()) ? Parent : nullptr;
		}
	}

	SetFocusActor(NewFocus);
}

void USinanCompassComponent::SetFocusActor(AActor* NewFocus)
{
	if (FocusedActor == NewFocus)
	{
		return;
	}

	if (IsValid(FocusedActor))
	{
		ISinanInteractable::Execute_SetHighlighted(FocusedActor, false);
	}

	FocusedActor = NewFocus;

	const bool bFocused = IsValid(FocusedActor) && ISinanInteractable::Execute_CanInteract(FocusedActor, GetOwner());
	if (IsValid(FocusedActor))
	{
		ISinanInteractable::Execute_SetHighlighted(FocusedActor, bFocused);
	}

	OnFocusChanged.Broadcast(bFocused);
	RefreshPrompt();
}

void USinanCompassComponent::RefreshPrompt()
{
	FText NewPrompt = FText::GetEmpty();
	if (IsValid(FocusedActor))
	{
		NewPrompt = ISinanInteractable::Execute_GetInteractPrompt(FocusedActor, GetOwner());
	}

	if (!NewPrompt.EqualTo(CachedPrompt))
	{
		CachedPrompt = NewPrompt;
		OnPromptChanged.Broadcast(NewPrompt);
	}
}

bool USinanCompassComponent::TryInteract()
{
	if (!IsValid(FocusedActor))
	{
		return false;
	}

	AActor* Owner = GetOwner();
	if (!ISinanInteractable::Execute_CanInteract(FocusedActor, Owner))
	{
		return false;
	}

	if (ASinanLodestone* Stone = Cast<ASinanLodestone>(FocusedActor))
	{
		if (Stone->GetAttachParentActor() == nullptr)
		{
			return TryPickUpStone(Stone);
		}
	}

	ISinanInteractable::Execute_OnInteract(FocusedActor, Owner);
	RefreshPrompt();
	return true;
}

bool USinanCompassComponent::TryPickUpStone(ASinanLodestone* Stone)
{
	if (!IsValid(Stone) || HeldStone != nullptr || Stone->GetAttachParentActor() != nullptr)
	{
		return false;
	}

	if (!ISinanInteractable::Execute_CanInteract(Stone, GetOwner()))
	{
		return false;
	}

	Stone->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	SinanHand::SetHeldStone(GetOwner(), Stone);

	if (Stone->PickupSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Stone->PickupSound, Stone->GetActorLocation());
	}

	RefreshPrompt();
	return true;
}

ASinanLodestone* USinanCompassComponent::ReleaseHeldStone()
{
	ASinanLodestone* Stone = HeldStone;
	if (!IsValid(Stone))
	{
		HeldStone = nullptr;
		return nullptr;
	}

	SinanHand::SetHeldStone(GetOwner(), nullptr);
	RefreshPrompt();
	return Stone;
}

bool USinanCompassComponent::TryFlipHeldPolarity()
{
	if (IsValid(HeldStone))
	{
		HeldStone->FlipPolarity();

		if (FlipChimeSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, FlipChimeSound, HeldStone->GetActorLocation());
		}

		OnHeldStoneChanged.Broadcast(HeldStone);
		RefreshPrompt();
		return true;
	}

	if (ASinanMagnetSocket* Socket = Cast<ASinanMagnetSocket>(FocusedActor))
	{
		if (Socket->IsOccupied())
		{
			Socket->FlipSlottedStone();
			if (FlipChimeSound)
			{
				UGameplayStatics::PlaySoundAtLocation(this, FlipChimeSound, Socket->GetActorLocation());
			}
			RefreshPrompt();
			return true;
		}
	}

	return false;
}

void USinanCompassComponent::ResetHeldStoneToHome()
{
	if (ASinanLodestone* Stone = ReleaseHeldStone())
	{
		Stone->ResetToHome();
	}
}

// --------------------------------------------------------------------- magnetic pulse

bool USinanCompassComponent::TryEmitMagneticPulse()
{
	UWorld* World = GetWorld();
	AActor* Owner = GetOwner();
	if (!World || !Owner || PulseCooldownRemaining > 0.f)
	{
		return false;
	}

	PulseCooldownRemaining = PulseCooldown;

	const FVector Origin = Owner->GetActorLocation();
	const FVector VfxLocation = PlateMesh ? PlateMesh->GetComponentLocation() : Origin;

	if (PulseChimeSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, PulseChimeSound, Origin);
	}

	if (PulseVFX)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, PulseVFX, VfxLocation, FRotator::ZeroRotator, FVector(1.f), true, true);
	}

	const float RadiusSq = FMath::Square(PulseRadius);
	auto InRange = [Origin, RadiusSq](const AActor* Candidate) -> bool
	{
		return IsValid(Candidate) && FVector::DistSquared(Candidate->GetActorLocation(), Origin) <= RadiusSq;
	};

	for (TActorIterator<ASinanMistBeacon> It(World); It; ++It)
	{
		if (InRange(*It))
		{
			It->PulsePing();
		}
	}

	for (TActorIterator<ASinanMagnetSocket> It(World); It; ++It)
	{
		if (InRange(*It))
		{
			It->PulsePing();
		}
	}

	for (TActorIterator<ASinanLodestone> It(World); It; ++It)
	{
		if (*It != HeldStone && InRange(*It))
		{
			It->PulsePing();
		}
	}

	for (TActorIterator<ASinanInterferenceOre> It(World); It; ++It)
	{
		if (InRange(*It))
		{
			PingIfSupported(*It);
		}
	}

	OnPulseTriggered.Broadcast(PulseCooldown);
	BroadcastTelemetry();
	return true;
}

void USinanCompassComponent::PingIfSupported(AActor* Target) const
{
	// Interference ore reacts to the pulse through a PulsePing hook that may live on the
	// Blueprint side, so resolve it reflectively instead of hard-binding to a C++ signature.
	if (UFunction* PingFunction = Target->FindFunction(TEXT("PulsePing")))
	{
		Target->ProcessEvent(PingFunction, nullptr);
	}
}

float USinanCompassComponent::GetPulseCooldownAlpha() const
{
	return PulseCooldown > 0.f ? FMath::Clamp(PulseCooldownRemaining / PulseCooldown, 0.f, 1.f) : 0.f;
}

// --------------------------------------------------------------------- held stone

void USinanCompassComponent::UpdateHeldStone(float DeltaTime)
{
	if (!HeldStone)
	{
		return;
	}

	if (!IsValid(HeldStone))
	{
		HeldStone = nullptr;
		OnHeldStoneChanged.Broadcast(nullptr);
		return;
	}

	if (!HoldPoint)
	{
		return;
	}

	const float Time = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	const FVector BobOffset(
		FMath::Sin(Time * 1.7f) * StoneBobAmplitude * 0.4f,
		FMath::Sin(Time * 1.3f + 0.7f) * StoneBobAmplitude * 0.4f,
		FMath::Sin(Time * 2.3f) * StoneBobAmplitude);

	const FVector TargetLocation = HoldPoint->GetComponentLocation() + BobOffset;
	const FVector NewLocation = FMath::VInterpTo(HeldStone->GetActorLocation(), TargetLocation, DeltaTime, StoneFollowSpeed);
	const FRotator NewRotation = FMath::RInterpTo(HeldStone->GetActorRotation(), HoldPoint->GetComponentRotation(), DeltaTime, StoneFollowSpeed);

	HeldStone->SetActorLocationAndRotation(NewLocation, NewRotation, false, nullptr, ETeleportType::None);
}

// --------------------------------------------------------------------- spoon needle

void USinanCompassComponent::UpdateSpoonPhysics(float DeltaTime)
{
	if (!PlateMesh || !SpoonMesh)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	float DesiredWorldYaw = 0.f;
	float Interference = 0.f;
	if (const USinanMagneticSubsystem* Field = World->GetSubsystem<USinanMagneticSubsystem>())
	{
		const FVector OwnerLocation = GetOwner() ? GetOwner()->GetActorLocation() : PlateMesh->GetComponentLocation();
		const FSinanFieldSample Sample = Field->SampleFieldAt(OwnerLocation, HeldStone.Get());
		DesiredWorldYaw = Sample.Direction.Rotation().Yaw;
		Interference = FMath::Clamp(Sample.InterferenceLevel, 0.f, 1.f);
	}

	// Needle target is expressed relative to the plate so the spring state survives camera turns.
	const float PlateYaw = PlateMesh->GetComponentRotation().Yaw;
	const float TargetYaw = FMath::FindDeltaAngleDegrees(PlateYaw, DesiredWorldYaw);

	const float Dt = FMath::Min(DeltaTime, 0.05f);
	const float AngleError = FMath::FindDeltaAngleDegrees(SpoonYaw, TargetYaw);

	float AngularAccel = SpoonStiffness * AngleError - SpoonDamping * SpoonAngularVel;
	if (Interference > InterferenceJitterThreshold)
	{
		const float Noise = FMath::PerlinNoise1D(World->GetTimeSeconds() * InterferenceJitterFrequency + JitterSeed);
		AngularAccel += Noise * Interference * InterferenceJitterAcceleration;
	}

	SpoonAngularVel += AngularAccel * Dt;
	SpoonYaw = FMath::UnwindDegrees(SpoonYaw + SpoonAngularVel * Dt);

	// The spoon ignores the plate's scale (fallback plate is a squashed cube), so its hover
	// height is converted back into the plate's local space every tick.
	const float PlateScaleZ = FMath::Max(FMath::Abs(PlateMesh->GetRelativeScale3D().Z), KINDA_SMALL_NUMBER);
	SpoonMesh->SetRelativeLocation(FVector(0.f, 0.f, SpoonHoverHeight / PlateScaleZ));
	SpoonMesh->SetRelativeRotation(FRotator(0.f, SpoonYaw + SpoonMeshYawOffset, 0.f));

	CachedInterference = Interference;
	CachedTargetWorldYaw = DesiredWorldYaw;
}

// --------------------------------------------------------------------- inspect + telemetry

void USinanCompassComponent::SetInspectingSinan(bool bInspect)
{
	bIsInspecting = bInspect;
}

void USinanCompassComponent::ToggleInspectSinan()
{
	bIsInspecting = !bIsInspecting;
}

void USinanCompassComponent::UpdateInspectLerp(float DeltaTime)
{
	if (!SinanPivot || !OwnerCharacter)
	{
		return;
	}

	const FVector TargetOffset = bIsInspecting ? OwnerCharacter->GetSinanInspectOffset() : OwnerCharacter->GetSinanRestOffset();
	const FVector NewLocation = FMath::VInterpTo(SinanPivot->GetRelativeLocation(), TargetOffset, DeltaTime, InspectInterpSpeed);
	SinanPivot->SetRelativeLocation(NewLocation);
}

void USinanCompassComponent::BroadcastTelemetry()
{
	float ViewYaw = 0.f;
	if (CameraComp)
	{
		ViewYaw = CameraComp->GetComponentRotation().Yaw;
	}
	else if (const AActor* Owner = GetOwner())
	{
		ViewYaw = Owner->GetActorRotation().Yaw;
	}

	const float HeadingDegrees = FMath::Fmod(FMath::UnwindDegrees(ViewYaw) + 360.f, 360.f);
	// Signed angle from the view direction to the direction the spoon is being pulled toward.
	const float TargetRelativeAngle = FMath::FindDeltaAngleDegrees(ViewYaw, CachedTargetWorldYaw);

	OnCompassTelemetry.Broadcast(HeadingDegrees, TargetRelativeAngle, CachedInterference, GetPulseCooldownAlpha());
}
