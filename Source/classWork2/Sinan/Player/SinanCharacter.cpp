#include "Player/SinanCharacter.h"

#include "Core/SinanGameMode.h"
#include "Player/SinanCompassComponent.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

ASinanCharacter::ASinanCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	OverrideInputComponentClass = UEnhancedInputComponent::StaticClass();

	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = true;
	bUseControllerRotationRoll = false;

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->MaxWalkSpeed = 520.f;
		Movement->bOrientRotationToMovement = false;
		Movement->AirControl = 0.35f;
	}

	if (USkeletalMeshComponent* BodyMesh = GetMesh())
	{
		BodyMesh->SetOwnerNoSee(true);
		BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
	FirstPersonCamera->SetRelativeLocation(FVector(0.f, 0.f, 64.f));
	FirstPersonCamera->bUsePawnControlRotation = true;
	FirstPersonCamera->FieldOfView = 90.f;

	SinanPivot = CreateDefaultSubobject<USceneComponent>(TEXT("SinanPivot"));
	SinanPivot->SetupAttachment(FirstPersonCamera);
	SinanPivot->SetRelativeLocation(SinanRestOffset);
	SinanPivot->SetRelativeRotation(FRotator(18.f, 0.f, 0.f));

	SinanPlateMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SinanPlateMesh"));
	SinanPlateMesh->SetupAttachment(SinanPivot);
	SinanPlateMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	SinanSpoonMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SinanSpoonMesh"));
	SinanSpoonMesh->SetupAttachment(SinanPlateMesh);
	SinanSpoonMesh->SetRelativeLocation(FVector(0.f, 0.f, 3.f));
	SinanSpoonMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	// Keeps the spoon's own scale regardless of the (possibly squashed) plate fallback scale.
	SinanSpoonMesh->SetUsingAbsoluteScale(true);

	StoneHoldPoint = CreateDefaultSubobject<USceneComponent>(TEXT("StoneHoldPoint"));
	StoneHoldPoint->SetupAttachment(FirstPersonCamera);
	StoneHoldPoint->SetRelativeLocation(FVector(58.f, 25.f, -18.f));

	CompassComponent = CreateDefaultSubobject<USinanCompassComponent>(TEXT("CompassComponent"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> FallbackCube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (FallbackCube.Succeeded())
	{
		SinanPlateMesh->SetStaticMesh(FallbackCube.Object);
		SinanPlateMesh->SetRelativeScale3D(FVector(0.22f, 0.22f, 0.03f));

		SinanSpoonMesh->SetStaticMesh(FallbackCube.Object);
		SinanSpoonMesh->SetRelativeScale3D(FVector(0.14f, 0.04f, 0.02f));
	}
}

void ASinanCharacter::BeginPlay()
{
	Super::BeginPlay();

	EnsureRuntimeInputAssets();
	RegisterMappingContext();

	// Load sculpted Han bronze Sinan plate & spoon + dial materials + chime audio at runtime
	if (UStaticMesh* PlateSM = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/SinanMist/Meshes/SM_SinanPlate.SM_SinanPlate")))
	{
		SinanPlateMesh->SetStaticMesh(PlateSM);
		SinanPlateMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		SinanPlateMesh->SetRelativeScale3D(FVector(1.0f));
		if (UMaterialInterface* MatBronze = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/SinanMist/Materials/M_Sinan_Bronze.M_Sinan_Bronze")))
		{
			SinanPlateMesh->SetMaterial(0, MatBronze);
		}
		if (UMaterialInterface* MatDial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/SinanMist/Materials/M_Sinan_Dial.M_Sinan_Dial")))
		{
			SinanPlateMesh->SetMaterial(1, MatDial);
		}
		if (UMaterialInterface* MatGold = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/SinanMist/Materials/M_Sinan_Gold.M_Sinan_Gold")))
		{
			SinanPlateMesh->SetMaterial(2, MatGold);
		}
	}

	if (UStaticMesh* SpoonSM = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/SinanMist/Meshes/SM_SinanSpoon.SM_SinanSpoon")))
	{
		SinanSpoonMesh->SetStaticMesh(SpoonSM);
		SinanSpoonMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		SinanSpoonMesh->SetRelativeScale3D(FVector(1.0f));
		if (UMaterialInterface* MatSpoon = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/SinanMist/Materials/M_Sinan_BronzeDark.M_Sinan_BronzeDark")))
		{
			SinanSpoonMesh->SetMaterial(0, MatSpoon);
		}
		if (UMaterialInterface* MatGold = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/SinanMist/Materials/M_Sinan_GoldGlow.M_Sinan_GoldGlow")))
		{
			SinanSpoonMesh->SetMaterial(1, MatGold);
		}
	}

	if (CompassComponent)
	{
		CompassComponent->SpoonHoverHeight = 1.6f;
		if (!CompassComponent->PulseChimeSound)
		{
			CompassComponent->PulseChimeSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/SinanMist/Audio/SFX_MagneticPulse.SFX_MagneticPulse"));
		}
		if (!CompassComponent->FlipChimeSound)
		{
			CompassComponent->FlipChimeSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/SinanMist/Audio/SFX_PolarityFlip.SFX_PolarityFlip"));
		}
	}
}

void ASinanCharacter::EnsureRuntimeInputAssets()
{
	auto CreateRuntimeAction = [this](const TCHAR* Name, EInputActionValueType ValueType, bool bTriggerWhenPaused = false) -> UInputAction*
	{
		UInputAction* Action = NewObject<UInputAction>(this, Name);
		Action->ValueType = ValueType;
		Action->bTriggerWhenPaused = bTriggerWhenPaused;
		RuntimeInputObjects.Add(Action);
		return Action;
	};

	if (!MoveAction)          { MoveAction = CreateRuntimeAction(TEXT("IA_SinanMove"), EInputActionValueType::Axis2D); }
	if (!LookAction)          { LookAction = CreateRuntimeAction(TEXT("IA_SinanLook"), EInputActionValueType::Axis2D); }
	if (!JumpAction)          { JumpAction = CreateRuntimeAction(TEXT("IA_SinanJump"), EInputActionValueType::Boolean); }
	if (!InteractAction)      { InteractAction = CreateRuntimeAction(TEXT("IA_SinanInteract"), EInputActionValueType::Boolean); }
	if (!FlipPolarityAction)  { FlipPolarityAction = CreateRuntimeAction(TEXT("IA_SinanFlipPolarity"), EInputActionValueType::Boolean); }
	if (!MagneticPulseAction) { MagneticPulseAction = CreateRuntimeAction(TEXT("IA_SinanMagneticPulse"), EInputActionValueType::Boolean); }
	if (!InspectAction)       { InspectAction = CreateRuntimeAction(TEXT("IA_SinanInspect"), EInputActionValueType::Boolean); }
	if (!ResetZoneAction)     { ResetZoneAction = CreateRuntimeAction(TEXT("IA_SinanResetZone"), EInputActionValueType::Boolean); }
	if (!PauseAction)         { PauseAction = CreateRuntimeAction(TEXT("IA_SinanPause"), EInputActionValueType::Boolean, true); }
	else                      { PauseAction->bTriggerWhenPaused = true; }

	if (RuntimeMappingContext)
	{
		return;
	}

	UInputMappingContext* Context = NewObject<UInputMappingContext>(this, TEXT("IMC_SinanRuntime"));
	RuntimeInputObjects.Add(Context);

	auto MapForwardKey = [this, Context](const FKey& Key, bool bNegate)
	{
		FEnhancedActionKeyMapping& Mapping = Context->MapKey(MoveAction.Get(), Key);
		UInputModifierSwizzleAxis* Swizzle = NewObject<UInputModifierSwizzleAxis>(Context);
		Swizzle->Order = EInputAxisSwizzle::YXZ;
		RuntimeInputObjects.Add(Swizzle);
		Mapping.Modifiers.Add(Swizzle);
		if (bNegate)
		{
			UInputModifierNegate* Negate = NewObject<UInputModifierNegate>(Context);
			RuntimeInputObjects.Add(Negate);
			Mapping.Modifiers.Add(Negate);
		}
	};

	auto MapRightKey = [this, Context](const FKey& Key, bool bNegate)
	{
		FEnhancedActionKeyMapping& Mapping = Context->MapKey(MoveAction.Get(), Key);
		if (bNegate)
		{
			UInputModifierNegate* Negate = NewObject<UInputModifierNegate>(Context);
			RuntimeInputObjects.Add(Negate);
			Mapping.Modifiers.Add(Negate);
		}
	};

	// WASD + Arrow keys fallback
	MapForwardKey(EKeys::W, false);
	MapForwardKey(EKeys::Up, false);
	MapForwardKey(EKeys::S, true);
	MapForwardKey(EKeys::Down, true);
	MapRightKey(EKeys::D, false);
	MapRightKey(EKeys::Right, false);
	MapRightKey(EKeys::A, true);
	MapRightKey(EKeys::Left, true);

	// Mouse 2D look (invert Y so moving mouse up looks up)
	{
		FEnhancedActionKeyMapping& MapLook = Context->MapKey(LookAction.Get(), EKeys::Mouse2D);
		UInputModifierNegate* NegateY = NewObject<UInputModifierNegate>(Context);
		NegateY->bX = false;
		NegateY->bY = true;
		NegateY->bZ = false;
		RuntimeInputObjects.Add(NegateY);
		MapLook.Modifiers.Add(NegateY);
	}

	Context->MapKey(JumpAction.Get(), EKeys::SpaceBar);
	Context->MapKey(InteractAction.Get(), EKeys::E);
	Context->MapKey(FlipPolarityAction.Get(), EKeys::R);

	Context->MapKey(MagneticPulseAction.Get(), EKeys::Q);
	Context->MapKey(MagneticPulseAction.Get(), EKeys::LeftMouseButton);

	Context->MapKey(InspectAction.Get(), EKeys::F);
	Context->MapKey(InspectAction.Get(), EKeys::RightMouseButton);

	Context->MapKey(ResetZoneAction.Get(), EKeys::G);

	Context->MapKey(PauseAction.Get(), EKeys::P);
	Context->MapKey(PauseAction.Get(), EKeys::Tab);
	Context->MapKey(PauseAction.Get(), EKeys::Escape);

	RuntimeMappingContext = Context;
}

void ASinanCharacter::RegisterMappingContext()
{
	EnsureRuntimeInputAssets();

	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!PlayerController)
	{
		return;
	}

	ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer();
	if (!LocalPlayer)
	{
		return;
	}

	UEnhancedInputLocalPlayerSubsystem* InputSubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer);
	if (!InputSubsystem || !RuntimeMappingContext)
	{
		return;
	}

	if (!InputSubsystem->HasMappingContext(RuntimeMappingContext.Get()))
	{
		FModifyContextOptions Options;
		Options.bForceImmediately = true;
		InputSubsystem->AddMappingContext(RuntimeMappingContext.Get(), 0, Options);
	}
}

void ASinanCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();
	RegisterMappingContext();
}

void ASinanCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();
	RegisterMappingContext();
}

void ASinanCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	EnsureRuntimeInputAssets();

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EnhancedInput)
	{
		return;
	}

	EnhancedInput->BindAction(MoveAction.Get(), ETriggerEvent::Triggered, this, &ASinanCharacter::HandleMove);
	EnhancedInput->BindAction(LookAction.Get(), ETriggerEvent::Triggered, this, &ASinanCharacter::HandleLook);

	EnhancedInput->BindAction(JumpAction.Get(), ETriggerEvent::Started, this, &ASinanCharacter::HandleJumpStarted);
	EnhancedInput->BindAction(JumpAction.Get(), ETriggerEvent::Completed, this, &ASinanCharacter::HandleJumpCompleted);

	EnhancedInput->BindAction(InteractAction.Get(), ETriggerEvent::Started, this, &ASinanCharacter::HandleInteract);
	EnhancedInput->BindAction(FlipPolarityAction.Get(), ETriggerEvent::Started, this, &ASinanCharacter::HandleFlipPolarity);
	EnhancedInput->BindAction(MagneticPulseAction.Get(), ETriggerEvent::Started, this, &ASinanCharacter::HandleMagneticPulse);

	EnhancedInput->BindAction(InspectAction.Get(), ETriggerEvent::Started, this, &ASinanCharacter::HandleInspectStarted);
	EnhancedInput->BindAction(InspectAction.Get(), ETriggerEvent::Completed, this, &ASinanCharacter::HandleInspectCompleted);

	EnhancedInput->BindAction(ResetZoneAction.Get(), ETriggerEvent::Started, this, &ASinanCharacter::HandleResetZone);
	EnhancedInput->BindAction(PauseAction.Get(), ETriggerEvent::Started, this, &ASinanCharacter::HandlePause);
}

void ASinanCharacter::HandleMove(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	if (Controller)
	{
		if (!FMath::IsNearlyZero(Axis.Y))
		{
			AddMovementInput(GetActorForwardVector(), Axis.Y);
		}
		if (!FMath::IsNearlyZero(Axis.X))
		{
			AddMovementInput(GetActorRightVector(), Axis.X);
		}
	}
}

void ASinanCharacter::HandleLook(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	AddControllerYawInput(Axis.X * LookSensitivity);
	AddControllerPitchInput(Axis.Y * LookSensitivity);
}

void ASinanCharacter::HandleJumpStarted(const FInputActionValue& Value)
{
	Jump();
}

void ASinanCharacter::HandleJumpCompleted(const FInputActionValue& Value)
{
	StopJumping();
}

void ASinanCharacter::HandleInteract(const FInputActionValue& Value)
{
	if (CompassComponent)
	{
		CompassComponent->TryInteract();
	}
}

void ASinanCharacter::HandleFlipPolarity(const FInputActionValue& Value)
{
	if (CompassComponent)
	{
		CompassComponent->TryFlipHeldPolarity();
	}
}

void ASinanCharacter::HandleMagneticPulse(const FInputActionValue& Value)
{
	if (CompassComponent)
	{
		CompassComponent->TryEmitMagneticPulse();
	}
}

void ASinanCharacter::HandleInspectStarted(const FInputActionValue& Value)
{
	if (!CompassComponent)
	{
		return;
	}

	if (bInspectIsToggle)
	{
		CompassComponent->ToggleInspectSinan();
	}
	else
	{
		CompassComponent->SetInspectingSinan(true);
	}
}

void ASinanCharacter::HandleInspectCompleted(const FInputActionValue& Value)
{
	if (!CompassComponent || bInspectIsToggle)
	{
		return;
	}

	CompassComponent->SetInspectingSinan(false);
}

void ASinanCharacter::HandleResetZone(const FInputActionValue& Value)
{
	if (CompassComponent)
	{
		CompassComponent->ResetHeldStoneToHome();
	}

	if (UWorld* World = GetWorld())
	{
		if (ASinanGameMode* SinanGameMode = World->GetAuthGameMode<ASinanGameMode>())
		{
			SinanGameMode->ResetCurrentZoneLodestones();
		}
	}
}

void ASinanCharacter::HandlePause(const FInputActionValue& Value)
{
	if (UWorld* World = GetWorld())
	{
		if (ASinanGameMode* SinanGameMode = World->GetAuthGameMode<ASinanGameMode>())
		{
			SinanGameMode->TogglePause();
		}
	}
}
