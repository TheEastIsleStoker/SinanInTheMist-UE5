#include "Gameplay/SinanMechanisms.h"

#include "Components/AudioComponent.h"
#include "Core/SinanGameMode.h"
#include "Core/SinanMagneticSubsystem.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Gameplay/SinanMagnetSocket.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace SinanMechanismStyle
{
	static const FLinearColor OreActiveColor(0.75f, 0.15f, 0.9f);
	static const FLinearColor OreCalmColor(0.18f, 0.78f, 0.72f);
	static const FLinearColor BeaconGold(0.98f, 0.78f, 0.35f);
}

// ---------------------------------------------------------------------------
// ASinanRotBridge
// ---------------------------------------------------------------------------

ASinanRotBridge::ASinanRotBridge()
{
	PrimaryActorTick.bCanEverTick = true;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	BridgePivot = CreateDefaultSubobject<USceneComponent>(TEXT("BridgePivot"));
	BridgePivot->SetupAttachment(RootScene);

	BridgeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BridgeMesh"));
	BridgeMesh->SetupAttachment(BridgePivot);
	BridgeMesh->SetCollisionProfileName(TEXT("BlockAll"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> FallbackMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (FallbackMesh.Succeeded())
	{
		BridgeMesh->SetStaticMesh(FallbackMesh.Object);
	}
	BridgeMesh->SetRelativeLocation(FVector(0.0f, 0.0f, -15.0f));
	BridgeMesh->SetRelativeScale3D(FVector(9.0f, 2.2f, 0.3f));
}

void ASinanRotBridge::BeginPlay()
{
	Super::BeginPlay();

	CurrentYaw = BridgePivot ? BridgePivot->GetRelativeRotation().Yaw : 0.0f;

	if (IsValid(ControlSocket))
	{
		ControlSocket->OnSocketPolarityChanged.AddUniqueDynamic(this, &ASinanRotBridge::HandleSocketPolarityChanged);
	}

	TargetYaw = ComputeTargetYaw();
	CurrentYaw = TargetYaw;
	if (BridgePivot)
	{
		BridgePivot->SetRelativeRotation(FRotator(0.0f, CurrentYaw, 0.0f));
	}
}

void ASinanRotBridge::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopRotateSound();
	Super::EndPlay(EndPlayReason);
}

void ASinanRotBridge::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!BridgePivot)
	{
		return;
	}

	if (FMath::IsNearlyEqual(CurrentYaw, TargetYaw, 0.05f))
	{
		if (bIsRotating)
		{
			bIsRotating = false;
			StopRotateSound();
		}
		return;
	}

	if (!bIsRotating)
	{
		bIsRotating = true;
		StartRotateSound();
	}

	CurrentYaw = FMath::FixedTurn(CurrentYaw, TargetYaw, RotationSpeedDegPerSec * DeltaTime);
	BridgePivot->SetRelativeRotation(FRotator(0.0f, CurrentYaw, 0.0f));
}

void ASinanRotBridge::HandleSocketPolarityChanged(ASinanMagnetSocket* Socket, ESinanPolarity ActivePolarity)
{
	TargetYaw = ComputeTargetYaw();
}

float ASinanRotBridge::ComputeTargetYaw() const
{
	if (!IsValid(ControlSocket))
	{
		return NeutralYaw;
	}

	switch (ControlSocket->GetActivePolarity())
	{
	case ESinanPolarity::NorthYang:
		return YangYaw;
	case ESinanPolarity::SouthYin:
		return YinYaw;
	default:
		return NeutralYaw;
	}
}

void ASinanRotBridge::StartRotateSound()
{
	if (!RotateSound || ActiveRotateSound)
	{
		return;
	}

	ActiveRotateSound = UGameplayStatics::SpawnSoundAtLocation(this, RotateSound, GetActorLocation());
}

void ASinanRotBridge::StopRotateSound()
{
	if (ActiveRotateSound)
	{
		ActiveRotateSound->Stop();
		ActiveRotateSound = nullptr;
	}
}

// ---------------------------------------------------------------------------
// ASinanMagnetGate
// ---------------------------------------------------------------------------

ASinanMagnetGate::ASinanMagnetGate()
{
	PrimaryActorTick.bCanEverTick = true;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> FallbackMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));

	FrameMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FrameMesh"));
	FrameMesh->SetupAttachment(RootScene);
	FrameMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (FallbackMesh.Succeeded())
	{
		FrameMesh->SetStaticMesh(FallbackMesh.Object);
	}
	FrameMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 392.0f));
	FrameMesh->SetRelativeScale3D(FVector(0.55f, 3.8f, 0.30f));

	LeftDoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftDoorMesh"));
	LeftDoorMesh->SetupAttachment(RootScene);
	LeftDoorMesh->SetCollisionProfileName(TEXT("BlockAll"));
	if (FallbackMesh.Succeeded())
	{
		LeftDoorMesh->SetStaticMesh(FallbackMesh.Object);
	}
	LeftDoorMesh->SetRelativeLocation(FVector(0.0f, -105.0f, 165.0f));
	LeftDoorMesh->SetRelativeScale3D(FVector(0.22f, 2.05f, 3.3f));

	RightDoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightDoorMesh"));
	RightDoorMesh->SetupAttachment(RootScene);
	RightDoorMesh->SetCollisionProfileName(TEXT("BlockAll"));
	if (FallbackMesh.Succeeded())
	{
		RightDoorMesh->SetStaticMesh(FallbackMesh.Object);
	}
	RightDoorMesh->SetRelativeLocation(FVector(0.0f, 105.0f, 165.0f));
	RightDoorMesh->SetRelativeScale3D(FVector(0.22f, 2.05f, 3.3f));
}

void ASinanMagnetGate::BeginPlay()
{
	Super::BeginPlay();

	if (LeftDoorMesh)
	{
		LeftClosedLocation = LeftDoorMesh->GetRelativeLocation();
	}

	if (RightDoorMesh)
	{
		RightClosedLocation = RightDoorMesh->GetRelativeLocation();
	}

	for (ASinanMagnetSocket* Socket : RequiredSockets)
	{
		if (IsValid(Socket))
		{
			Socket->OnSocketPolarityChanged.AddUniqueDynamic(this, &ASinanMagnetGate::HandleSocketPolarityChanged);
		}
	}

	if (IsValid(RequiredBeacon))
	{
		RequiredBeacon->OnBeaconLit.AddUniqueDynamic(this, &ASinanMagnetGate::HandleBeaconLit);
	}

	RefreshGateState();
	OpenAlpha = bShouldBeOpen ? 1.0f : 0.0f;
	ApplyDoorOffsets();
}

void ASinanMagnetGate::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const float Target = bShouldBeOpen ? 1.0f : 0.0f;
	if (FMath::IsNearlyEqual(OpenAlpha, Target, KINDA_SMALL_NUMBER))
	{
		return;
	}

	const float Rate = 1.0f / FMath::Max(OpenDuration, 0.05f);
	OpenAlpha = FMath::FInterpConstantTo(OpenAlpha, Target, DeltaTime, Rate);
	ApplyDoorOffsets();
}

void ASinanMagnetGate::RefreshGateState()
{
	const bool bNewOpen = AreRequirementsMet();
	if (bNewOpen == bShouldBeOpen)
	{
		return;
	}

	bShouldBeOpen = bNewOpen;

	if (bShouldBeOpen && OpenSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, OpenSound, GetActorLocation());
	}
}

void ASinanMagnetGate::HandleSocketPolarityChanged(ASinanMagnetSocket* Socket, ESinanPolarity ActivePolarity)
{
	RefreshGateState();
}

void ASinanMagnetGate::HandleBeaconLit(ASinanMistBeacon* Beacon)
{
	RefreshGateState();
}

bool ASinanMagnetGate::AreRequirementsMet() const
{
	// An unwired gate stays shut rather than opening on a vacuous truth.
	if (RequiredSockets.Num() == 0 && !IsValid(RequiredBeacon))
	{
		return false;
	}

	for (const ASinanMagnetSocket* Socket : RequiredSockets)
	{
		if (IsValid(Socket) && !Socket->IsSatisfied())
		{
			return false;
		}
	}

	if (IsValid(RequiredBeacon) && !RequiredBeacon->IsLit())
	{
		return false;
	}

	return true;
}

void ASinanMagnetGate::ApplyDoorOffsets()
{
	const float Smooth = FMath::SmoothStep(0.0f, 1.0f, OpenAlpha);

	if (LeftDoorMesh)
	{
		LeftDoorMesh->SetRelativeLocation(LeftClosedLocation + FVector(0.0f, -DoorSlideDistance * Smooth, 0.0f));
	}

	if (RightDoorMesh)
	{
		RightDoorMesh->SetRelativeLocation(RightClosedLocation + FVector(0.0f, DoorSlideDistance * Smooth, 0.0f));
	}
}

// ---------------------------------------------------------------------------
// ASinanInterferenceOre
// ---------------------------------------------------------------------------

ASinanInterferenceOre::ASinanInterferenceOre()
{
	PrimaryActorTick.bCanEverTick = true;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	OreMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("OreMesh"));
	OreMesh->SetupAttachment(RootScene);
	OreMesh->SetCollisionProfileName(TEXT("BlockAll"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> FallbackMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (FallbackMesh.Succeeded())
	{
		OreMesh->SetStaticMesh(FallbackMesh.Object);
	}
	OreMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 80.0f));
	OreMesh->SetRelativeScale3D(FVector(1.3f, 1.1f, 1.6f));

	OreLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("OreLight"));
	OreLight->SetupAttachment(RootScene);
	OreLight->SetRelativeLocation(FVector(0.0f, 0.0f, 180.0f));
	OreLight->SetUseInverseSquaredFalloff(false);
	OreLight->SetLightFalloffExponent(2.4f);
	OreLight->SetIntensity(ActiveLightIntensity);
	OreLight->SetAttenuationRadius(780.0f);
	OreLight->SetVolumetricScatteringIntensity(0.45f);
	OreLight->SetCastShadows(false);
	OreLight->SetLightColor(SinanMechanismStyle::OreActiveColor);
}

void ASinanInterferenceOre::BeginPlay()
{
	Super::BeginPlay();

	if (UWorld* World = GetWorld())
	{
		if (USinanMagneticSubsystem* Subsystem = World->GetSubsystem<USinanMagneticSubsystem>())
		{
			Subsystem->RegisterInterference(this);
		}
	}

	if (OreLight)
	{
		OreLight->SetAttenuationRadius(FMath::Clamp(InterferenceRadius * 0.5f, 400.0f, 1600.0f));
	}

	if (IsValid(NeutralizeSocket))
	{
		NeutralizeSocket->OnSocketPolarityChanged.AddUniqueDynamic(this, &ASinanInterferenceOre::HandleSocketPolarityChanged);
	}

	bIsNeutralized = false;
	RefreshNeutralizedState();
	ApplyLightState();
}

void ASinanInterferenceOre::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		if (USinanMagneticSubsystem* Subsystem = World->GetSubsystem<USinanMagneticSubsystem>())
		{
			Subsystem->UnregisterInterference(this);
		}
	}

	Super::EndPlay(EndPlayReason);
}

void ASinanInterferenceOre::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (PingTimeRemaining > 0.0f)
	{
		PingTimeRemaining = FMath::Max(0.0f, PingTimeRemaining - DeltaTime);
	}

	ApplyLightState();
}

float ASinanInterferenceOre::GetEffectiveInterferenceStrength() const
{
	return bIsNeutralized ? 0.0f : InterferenceStrength;
}

void ASinanInterferenceOre::RefreshNeutralizedState()
{
	const bool bNewNeutralized = IsValid(NeutralizeSocket) && NeutralizeSocket->IsSatisfied();
	if (bNewNeutralized == bIsNeutralized)
	{
		return;
	}

	bIsNeutralized = bNewNeutralized;
	ApplyLightState();

	if (bIsNeutralized)
	{
		if (UWorld* World = GetWorld())
		{
			if (ASinanGameMode* GameMode = World->GetAuthGameMode<ASinanGameMode>())
			{
				GameMode->BroadcastToast(FText::FromString(TEXT("干扰磁矿已被反相中和，司南恢复定极！")));
			}
		}
	}
}

void ASinanInterferenceOre::PulsePing()
{
	PingTimeRemaining = PingDuration;
	ApplyLightState();
}

void ASinanInterferenceOre::HandleSocketPolarityChanged(ASinanMagnetSocket* Socket, ESinanPolarity ActivePolarity)
{
	RefreshNeutralizedState();
}

void ASinanInterferenceOre::ApplyLightState()
{
	if (!OreLight)
	{
		return;
	}

	if (bIsNeutralized)
	{
		OreLight->SetLightColor(SinanMechanismStyle::OreCalmColor);
		OreLight->SetIntensity(CalmLightIntensity);
	}
	else
	{
		const float Time = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
		const float Flicker = 0.75f + 0.25f * FMath::Sin(Time * 9.0f) * FMath::Sin(Time * 2.3f + 1.1f);
		OreLight->SetLightColor(SinanMechanismStyle::OreActiveColor);
		OreLight->SetIntensity(ActiveLightIntensity * Flicker);
	}

	const float PingAlpha = FMath::Clamp(PingTimeRemaining / PingDuration, 0.0f, 1.0f);
	if (PingAlpha > 0.0f)
	{
		OreLight->SetIntensity(OreLight->Intensity + PingIntensityBoost * PingAlpha);
	}
}

// ---------------------------------------------------------------------------
// ASinanMistBeacon
// ---------------------------------------------------------------------------

ASinanMistBeacon::ASinanMistBeacon()
{
	PrimaryActorTick.bCanEverTick = false;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));

	BeaconMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BeaconMesh"));
	BeaconMesh->SetupAttachment(RootScene);
	BeaconMesh->SetCollisionProfileName(TEXT("BlockAll"));
	if (CylinderMesh.Succeeded())
	{
		BeaconMesh->SetStaticMesh(CylinderMesh.Object);
	}
	BeaconMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 130.0f));
	BeaconMesh->SetRelativeScale3D(FVector(0.55f, 0.55f, 2.6f));

	BeaconLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("BeaconLight"));
	BeaconLight->SetupAttachment(RootScene);
	BeaconLight->SetRelativeLocation(FVector(0.0f, 0.0f, 280.0f));
	BeaconLight->SetUseInverseSquaredFalloff(false);
	BeaconLight->SetLightFalloffExponent(2.2f);
	BeaconLight->SetIntensity(0.0f);
	BeaconLight->SetAttenuationRadius(1600.0f);
	BeaconLight->SetVolumetricScatteringIntensity(0.55f);
	BeaconLight->SetCastShadows(false);
	BeaconLight->SetLightColor(SinanMechanismStyle::BeaconGold);
	BeaconLight->SetVisibility(false);

	LightPillarMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LightPillarMesh"));
	LightPillarMesh->SetupAttachment(RootScene);
	LightPillarMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	LightPillarMesh->SetCastShadow(false);
	if (CylinderMesh.Succeeded())
	{
		LightPillarMesh->SetStaticMesh(CylinderMesh.Object);
	}
	LightPillarMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 2300.0f));
	LightPillarMesh->SetRelativeScale3D(FVector(0.28f, 0.28f, 40.0f));
	LightPillarMesh->SetVisibility(false);
}

void ASinanMistBeacon::BeginPlay()
{
	Super::BeginPlay();

	UMaterialInterface* BeamMaterial = PillarMaterial;
	if (!BeamMaterial)
	{
		BeamMaterial = LoadObject<UMaterialInterface>(
			nullptr, TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent.Widget3DPassThrough_Translucent"));
	}

	if (BeamMaterial && LightPillarMesh)
	{
		PillarMID = LightPillarMesh->CreateAndSetMaterialInstanceDynamicFromMaterial(0, BeamMaterial);
		if (PillarMID)
		{
			PillarMID->SetVectorParameterValue(TEXT("Color"), SinanMechanismStyle::BeaconGold);
		}
	}

	if (BeaconLight)
	{
		BeaconLight->SetVisibility(bIsLit);
		BeaconLight->SetIntensity(bIsLit ? LitLightIntensity : 0.0f);
	}

	if (LightPillarMesh)
	{
		LightPillarMesh->SetVisibility(bIsLit);
	}
}

bool ASinanMistBeacon::CanInteract_Implementation(AActor* Interactor) const
{
	return bCanManualIgnite && !bIsLit;
}

FText ASinanMistBeacon::GetInteractPrompt_Implementation(AActor* Interactor) const
{
	return FText::FromString(TEXT("[E] 点燃引路烽火碑"));
}

void ASinanMistBeacon::OnInteract_Implementation(AActor* Interactor)
{
	IgniteBeacon();
}

void ASinanMistBeacon::SetHighlighted_Implementation(bool bHighlight)
{
	bIsHighlighted = bHighlight;

	if (bIsLit || !BeaconLight)
	{
		return;
	}

	BeaconLight->SetVisibility(bHighlight);
	BeaconLight->SetIntensity(bHighlight ? HighlightLightIntensity : 0.0f);
}

void ASinanMistBeacon::IgniteBeacon()
{
	if (bIsLit)
	{
		return;
	}

	bIsLit = true;

	if (BeaconLight)
	{
		BeaconLight->SetVisibility(true);
		BeaconLight->SetIntensity(LitLightIntensity);
	}

	if (LightPillarMesh)
	{
		LightPillarMesh->SetVisibility(true);
	}

	if (IgniteVFX)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, IgniteVFX, GetActorLocation() + FVector(0.0f, 0.0f, 240.0f));
	}

	if (IgniteSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, IgniteSound, GetActorLocation());
	}

	if (UWorld* World = GetWorld())
	{
		if (ASinanGameMode* GameMode = World->GetAuthGameMode<ASinanGameMode>())
		{
			GameMode->AdvanceGuideToZone(ZoneIndex + 1);
		}
	}

	OnBeaconLit.Broadcast(this);
}

void ASinanMistBeacon::PulsePing()
{
	if (!BeaconLight)
	{
		return;
	}

	BeaconLight->SetVisibility(true);
	BeaconLight->SetIntensity(PingFlashIntensity);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PingTimerHandle);
		World->GetTimerManager().SetTimer(
			PingTimerHandle, this, &ASinanMistBeacon::EndPulsePing, PingFlashDuration, false);
	}

	USoundBase* Chime = PingSound ? PingSound.Get() : IgniteSound.Get();
	if (Chime)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Chime, GetActorLocation(), 0.7f);
	}
}

void ASinanMistBeacon::EndPulsePing()
{
	if (!BeaconLight)
	{
		return;
	}

	BeaconLight->SetIntensity(bIsLit ? LitLightIntensity : 0.0f);
	BeaconLight->SetVisibility(bIsLit || bIsHighlighted);
}

// ---------------------------------------------------------------------------
// ASinanFinalAltar
// ---------------------------------------------------------------------------

ASinanFinalAltar::ASinanFinalAltar()
{
	PrimaryActorTick.bCanEverTick = true;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	AltarBaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AltarBaseMesh"));
	AltarBaseMesh->SetupAttachment(RootScene);
	AltarBaseMesh->SetCollisionProfileName(TEXT("BlockAll"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderMesh.Succeeded())
	{
		AltarBaseMesh->SetStaticMesh(CylinderMesh.Object);
	}
	AltarBaseMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 25.0f));
	AltarBaseMesh->SetRelativeScale3D(FVector(5.0f, 5.0f, 0.5f));

	GiantSpoonMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GiantSpoonMesh"));
	GiantSpoonMesh->SetupAttachment(RootScene);
	GiantSpoonMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		GiantSpoonMesh->SetStaticMesh(CubeMesh.Object);
	}
	GiantSpoonMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 120.0f));
	GiantSpoonMesh->SetRelativeScale3D(FVector(2.2f, 0.45f, 0.18f));

	AltarLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("AltarLight"));
	AltarLight->SetupAttachment(RootScene);
	AltarLight->SetRelativeLocation(FVector(0.0f, 0.0f, 320.0f));
	AltarLight->SetUseInverseSquaredFalloff(false);
	AltarLight->SetLightFalloffExponent(2.0f);
	AltarLight->SetIntensity(IdleLightIntensity);
	AltarLight->SetAttenuationRadius(2000.0f);
	AltarLight->SetVolumetricScatteringIntensity(0.50f);
	AltarLight->SetCastShadows(false);
	AltarLight->SetLightColor(SinanMechanismStyle::BeaconGold);
}

void ASinanFinalAltar::BeginPlay()
{
	Super::BeginPlay();

	for (ASinanMagnetSocket* Socket : CardinalSockets)
	{
		if (IsValid(Socket))
		{
			Socket->OnSocketPolarityChanged.AddUniqueDynamic(this, &ASinanFinalAltar::HandleSocketPolarityChanged);
		}
	}

	SpoonYawDegrees = GiantSpoonMesh ? GiantSpoonMesh->GetRelativeRotation().Yaw : 0.0f;
	HandleSocketPolarityChanged(nullptr, ESinanPolarity::Neutral);
}

void ASinanFinalAltar::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!GiantSpoonMesh)
	{
		return;
	}

	if (!bIsSolved)
	{
		const float Time = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
		const float Speed = SpinSpeedDegPerSec * (1.0f + 0.35f * FMath::Sin(Time * 2.7f));
		SpoonYawDegrees = FMath::Fmod(SpoonYawDegrees + Speed * DeltaTime, 360.0f);
		GiantSpoonMesh->SetRelativeRotation(FRotator(5.0f * FMath::Sin(Time * 5.3f), SpoonYawDegrees, 0.0f));
		return;
	}

	if (bVictoryTriggered)
	{
		return;
	}

	const float Remaining = FMath::Abs(FMath::FindDeltaAngleDegrees(SpoonYawDegrees, TrueNorthYaw));
	const float SnapSpeed = FMath::GetMappedRangeValueClamped(FVector2D(0.0f, 180.0f), FVector2D(35.0f, 300.0f), Remaining);
	SpoonYawDegrees = FMath::FixedTurn(SpoonYawDegrees, TrueNorthYaw, SnapSpeed * DeltaTime);
	GiantSpoonMesh->SetRelativeRotation(FRotator(0.0f, SpoonYawDegrees, 0.0f));

	if (Remaining <= 0.5f)
	{
		SpoonYawDegrees = TrueNorthYaw;
		GiantSpoonMesh->SetRelativeRotation(FRotator(0.0f, TrueNorthYaw, 0.0f));
		TriggerAltarVictory();
	}
}

bool ASinanFinalAltar::AreAllSocketsSatisfied() const
{
	if (CardinalSockets.Num() == 0)
	{
		return false;
	}

	for (const ASinanMagnetSocket* Socket : CardinalSockets)
	{
		if (!IsValid(Socket) || !Socket->IsSatisfied())
		{
			return false;
		}
	}

	return true;
}

void ASinanFinalAltar::HandleSocketPolarityChanged(ASinanMagnetSocket* Socket, ESinanPolarity ActivePolarity)
{
	if (bIsSolved)
	{
		return;
	}

	bIsSolved = AreAllSocketsSatisfied();
}

void ASinanFinalAltar::TriggerAltarVictory()
{
	bVictoryTriggered = true;

	if (AltarLight)
	{
		AltarLight->SetLightColor(SinanMechanismStyle::BeaconGold);
		AltarLight->SetIntensity(VictoryLightIntensity);
	}

	const FVector BurstLocation = GiantSpoonMesh ? GiantSpoonMesh->GetComponentLocation() : GetActorLocation();

	if (VictoryVFX)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, VictoryVFX, BurstLocation);
	}

	if (VictorySound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, VictorySound, BurstLocation);
	}

	if (UWorld* World = GetWorld())
	{
		if (ASinanGameMode* GameMode = World->GetAuthGameMode<ASinanGameMode>())
		{
			GameMode->TriggerVictory();
		}
	}
}

// ---------------------------------------------------------------------------
// ASinanZoneVolume
// ---------------------------------------------------------------------------

ASinanZoneVolume::ASinanZoneVolume()
{
	PrimaryActorTick.bCanEverTick = false;

	VolumeBox = CreateDefaultSubobject<UBoxComponent>(TEXT("VolumeBox"));
	SetRootComponent(VolumeBox);
	VolumeBox->SetBoxExtent(FVector(400.0f, 400.0f, 250.0f));
	VolumeBox->SetCollisionProfileName(TEXT("Trigger"));
	VolumeBox->SetGenerateOverlapEvents(true);

	RespawnPoint = CreateDefaultSubobject<USceneComponent>(TEXT("RespawnPoint"));
	RespawnPoint->SetupAttachment(VolumeBox);
	RespawnPoint->SetRelativeLocation(FVector(0.0f, 0.0f, 120.0f));
}

void ASinanZoneVolume::BeginPlay()
{
	Super::BeginPlay();

	if (VolumeBox)
	{
		VolumeBox->OnComponentBeginOverlap.AddDynamic(this, &ASinanZoneVolume::HandleOverlapBegin);
	}
}

void ASinanZoneVolume::HandleOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	const APawn* Pawn = Cast<APawn>(OtherActor);
	if (!Pawn || !Pawn->IsPlayerControlled())
	{
		return;
	}

	UWorld* World = GetWorld();
	ASinanGameMode* GameMode = World ? World->GetAuthGameMode<ASinanGameMode>() : nullptr;
	if (!GameMode)
	{
		return;
	}

	if (bIsKillZone)
	{
		GameMode->ResetCurrentZoneLodestones();
		GameMode->RespawnPlayer();
		return;
	}

	const FTransform RespawnTransform = RespawnPoint ? RespawnPoint->GetComponentTransform() : GetActorTransform();
	GameMode->SetCurrentZone(ZoneIndex, RespawnTransform);
}

void ASinanMistBeacon::ResetBeacon()
{
	bIsLit = false;
	if (LightPillarMesh)
	{
		LightPillarMesh->SetVisibility(false, true);
	}
	if (BeaconLight)
	{
		BeaconLight->SetIntensity(0.0f);
	}
}

void ASinanFinalAltar::ResetAltar()
{
	bIsSolved = false;
	bVictoryTriggered = false;
	if (AltarLight)
	{
		AltarLight->SetIntensity(IdleLightIntensity);
	}
}
