#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/SinanTypes.h"
#include "SinanCompassComponent.generated.h"

class ASinanCharacter;
class ASinanLodestone;
class UCameraComponent;
class USceneComponent;
class UStaticMeshComponent;
class UNiagaraSystem;
class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSinanOnPromptChanged, const FText&, NewPrompt);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSinanOnHeldStoneChanged, ASinanLodestone*, NewHeldStone);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSinanOnFocusChanged, bool, bHasFocusedTarget);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSinanOnPulseTriggered, float, CooldownSeconds);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FSinanOnCompassTelemetry, float, HeadingDegrees, float, TargetRelativeAngle, float, InterferenceLevel, float, PulseCooldownAlpha);

UCLASS(ClassGroup = (Sinan), meta = (BlueprintSpawnableComponent))
class CLASSWORK2_API USinanCompassComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USinanCompassComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Sinan|Interaction")
	bool TryInteract();

	UFUNCTION(BlueprintCallable, Category = "Sinan|Interaction")
	bool TryPickUpStone(ASinanLodestone* Stone);

	UFUNCTION(BlueprintCallable, Category = "Sinan|Interaction")
	ASinanLodestone* ReleaseHeldStone();

	UFUNCTION(BlueprintCallable, Category = "Sinan|Interaction")
	bool TryFlipHeldPolarity();

	UFUNCTION(BlueprintCallable, Category = "Sinan|Interaction")
	void ResetHeldStoneToHome();

	UFUNCTION(BlueprintCallable, Category = "Sinan|Compass")
	bool TryEmitMagneticPulse();

	UFUNCTION(BlueprintCallable, Category = "Sinan|Compass")
	void SetInspectingSinan(bool bInspect);

	UFUNCTION(BlueprintCallable, Category = "Sinan|Compass")
	void ToggleInspectSinan();

	UFUNCTION(BlueprintCallable, Category = "Sinan|Interaction")
	void RefreshPrompt();

	UFUNCTION(BlueprintPure, Category = "Sinan|Interaction")
	ASinanLodestone* GetHeldStone() const { return HeldStone.Get(); }

	UFUNCTION(BlueprintPure, Category = "Sinan|Interaction")
	AActor* GetFocusedActor() const { return FocusedActor.Get(); }

	UFUNCTION(BlueprintPure, Category = "Sinan|Compass")
	float GetPulseCooldownAlpha() const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Interaction")
	float TraceDistance = 380.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Interaction")
	float StoneFollowSpeed = 18.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Interaction")
	float StoneBobAmplitude = 1.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Compass")
	float PulseCooldown = 3.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Compass")
	float PulseRadius = 2600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Compass")
	float SpoonStiffness = 38.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Compass")
	float SpoonDamping = 6.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Compass")
	float SpoonHoverHeight = 2.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Compass")
	float SpoonMeshYawOffset = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Compass")
	float InterferenceJitterThreshold = 0.22f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Compass")
	float InterferenceJitterFrequency = 11.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Compass")
	float InterferenceJitterAcceleration = 1800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Compass")
	float InspectInterpSpeed = 12.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|FX")
	TObjectPtr<UNiagaraSystem> PulseVFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Audio")
	TObjectPtr<USoundBase> PulseChimeSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Audio")
	TObjectPtr<USoundBase> FlipChimeSound;

	UPROPERTY(BlueprintAssignable, Category = "Sinan|Events")
	FSinanOnPromptChanged OnPromptChanged;

	UPROPERTY(BlueprintAssignable, Category = "Sinan|Events")
	FSinanOnHeldStoneChanged OnHeldStoneChanged;

	UPROPERTY(BlueprintAssignable, Category = "Sinan|Events")
	FSinanOnFocusChanged OnFocusChanged;

	UPROPERTY(BlueprintAssignable, Category = "Sinan|Events")
	FSinanOnPulseTriggered OnPulseTriggered;

	UPROPERTY(BlueprintAssignable, Category = "Sinan|Events")
	FSinanOnCompassTelemetry OnCompassTelemetry;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Sinan|Interaction")
	TObjectPtr<ASinanLodestone> HeldStone;

protected:
	void CacheOwnerParts();
	void UpdateFocusTrace();
	void SetFocusActor(AActor* NewFocus);
	void UpdateHeldStone(float DeltaTime);
	void UpdateSpoonPhysics(float DeltaTime);
	void UpdateInspectLerp(float DeltaTime);
	void BroadcastTelemetry();
	void PingIfSupported(AActor* Target) const;

	UPROPERTY(Transient)
	TObjectPtr<ASinanCharacter> OwnerCharacter;

	UPROPERTY(Transient)
	TObjectPtr<UCameraComponent> CameraComp;

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> SinanPivot;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> PlateMesh;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> SpoonMesh;

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> HoldPoint;

	UPROPERTY(Transient)
	TObjectPtr<AActor> FocusedActor;

	FText CachedPrompt;
	float PulseCooldownRemaining = 0.0f;
	float SpoonYaw = 0.0f;
	float SpoonAngularVel = 0.0f;
	float JitterSeed = 0.0f;
	float CachedInterference = 0.0f;
	float CachedTargetWorldYaw = 0.0f;
	bool bIsInspecting = false;
};
