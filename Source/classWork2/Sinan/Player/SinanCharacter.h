#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "SinanCharacter.generated.h"

class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class UInputModifierNegate;
class USceneComponent;
class USinanCompassComponent;
class UStaticMeshComponent;

/**
 * First-person explorer carrying the Han Sinan: bronze plate + damped-spring spoon on the
 * camera, a lodestone hold point, and zero-asset Enhanced Input created at runtime.
 */
UCLASS()
class CLASSWORK2_API ASinanCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ASinanCharacter();

	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual void PawnClientRestart() override;
	virtual void NotifyControllerChanged() override;

	/** Registers RuntimeMappingContext on the owning local player's EnhancedInput subsystem. */
	void RegisterMappingContext();

	UCameraComponent* GetFirstPersonCamera() const { return FirstPersonCamera.Get(); }
	USceneComponent* GetSinanPivot() const { return SinanPivot.Get(); }
	UStaticMeshComponent* GetSinanPlateMesh() const { return SinanPlateMesh.Get(); }
	UStaticMeshComponent* GetSinanSpoonMesh() const { return SinanSpoonMesh.Get(); }
	USceneComponent* GetStoneHoldPoint() const { return StoneHoldPoint.Get(); }
	USinanCompassComponent* GetCompassComponent() const { return CompassComponent.Get(); }

	FVector GetSinanRestOffset() const { return SinanRestOffset; }
	FVector GetSinanInspectOffset() const { return SinanInspectOffset; }

	/** Camera-space rest position of the held Sinan. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Sinan")
	FVector SinanRestOffset = FVector(48.f, -22.f, -22.f);

	/** Camera-space position of the held Sinan while inspecting it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Sinan")
	FVector SinanInspectOffset = FVector(36.f, 0.f, -11.f);

protected:
	virtual void BeginPlay() override;

	/** Creates the Enhanced Input actions / mapping context when no assets were assigned. */
	void EnsureRuntimeInputAssets();

	void HandleMove(const FInputActionValue& Value);
	void HandleLook(const FInputActionValue& Value);
	void HandleJumpStarted(const FInputActionValue& Value);
	void HandleJumpCompleted(const FInputActionValue& Value);
	void HandleInteract(const FInputActionValue& Value);
	void HandleFlipPolarity(const FInputActionValue& Value);
	void HandleMagneticPulse(const FInputActionValue& Value);
	void HandleInspectStarted(const FInputActionValue& Value);
	void HandleInspectCompleted(const FInputActionValue& Value);
	void HandleResetZone(const FInputActionValue& Value);
	void HandlePause(const FInputActionValue& Value);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Components")
	TObjectPtr<UCameraComponent> FirstPersonCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Components")
	TObjectPtr<USceneComponent> SinanPivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Components")
	TObjectPtr<UStaticMeshComponent> SinanPlateMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Components")
	TObjectPtr<UStaticMeshComponent> SinanSpoonMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Components")
	TObjectPtr<USceneComponent> StoneHoldPoint;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Components")
	TObjectPtr<USinanCompassComponent> CompassComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Input")
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Input")
	TObjectPtr<UInputAction> InteractAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Input")
	TObjectPtr<UInputAction> FlipPolarityAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Input")
	TObjectPtr<UInputAction> MagneticPulseAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Input")
	TObjectPtr<UInputAction> InspectAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Input")
	TObjectPtr<UInputAction> ResetZoneAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Input")
	TObjectPtr<UInputAction> PauseAction;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Input")
	TObjectPtr<UInputMappingContext> RuntimeMappingContext;

	UPROPERTY()
	TObjectPtr<UInputModifierNegate> NegateAxisModifier;

	UPROPERTY()
	TObjectPtr<UInputModifierNegate> NegateYModifier;

	/** Keeps all dynamically created EnhancedInput actions/contexts/modifiers alive for GC. */
	UPROPERTY()
	TArray<TObjectPtr<UObject>> RuntimeInputObjects;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Input")
	float LookSensitivity = 1.f;

	/** true: F / RMB toggles the raised Sinan; false: hold to keep it raised. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Input")
	bool bInspectIsToggle = false;
};
