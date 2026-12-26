#pragma once

#include "CoreMinimal.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/ISinanInteractable.h"
#include "Core/SinanTypes.h"
#include "GameFramework/Actor.h"
#include "SinanMechanisms.generated.h"

class ASinanLodestone;
class ASinanMagnetSocket;
class ASinanMistBeacon;
class UAudioComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UNiagaraSystem;
class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSinanOnBeaconLit, ASinanMistBeacon*, Beacon);

/** 八卦青铜旋转桥 — yaw driven by the polarity sitting in ControlSocket. */
UCLASS()
class CLASSWORK2_API ASinanRotBridge : public AActor
{
	GENERATED_BODY()

public:
	ASinanRotBridge();

	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Bridge")
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Bridge")
	TObjectPtr<USceneComponent> BridgePivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Bridge")
	TObjectPtr<UStaticMeshComponent> BridgeMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Bridge")
	TObjectPtr<ASinanMagnetSocket> ControlSocket;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Bridge")
	float NeutralYaw = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Bridge")
	float YangYaw = 90.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Bridge")
	float YinYaw = -90.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Bridge")
	float RotationSpeedDegPerSec = 52.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Bridge")
	TObjectPtr<USoundBase> RotateSound;

	UFUNCTION(BlueprintPure, Category = "Sinan|Bridge")
	float GetTargetYaw() const { return TargetYaw; }

	UFUNCTION()
	void HandleSocketPolarityChanged(ASinanMagnetSocket* Socket, ESinanPolarity ActivePolarity);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	float ComputeTargetYaw() const;
	void StartRotateSound();
	void StopRotateSound();

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> ActiveRotateSound;

	float CurrentYaw = 0.0f;
	float TargetYaw = 0.0f;
	bool bIsRotating = false;
};

/** 双扇青铜磁引门 — slides open once every requirement is satisfied. */
UCLASS()
class CLASSWORK2_API ASinanMagnetGate : public AActor
{
	GENERATED_BODY()

public:
	ASinanMagnetGate();

	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Gate")
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Gate")
	TObjectPtr<UStaticMeshComponent> LeftDoorMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Gate")
	TObjectPtr<UStaticMeshComponent> RightDoorMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Gate")
	TObjectPtr<UStaticMeshComponent> FrameMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Gate")
	TArray<TObjectPtr<ASinanMagnetSocket>> RequiredSockets;

	/** Optional: the gate also opens once this beacon is lit (Zone 1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Gate")
	TObjectPtr<ASinanMistBeacon> RequiredBeacon;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Gate")
	float DoorSlideDistance = 175.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Gate")
	float OpenDuration = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Gate")
	TObjectPtr<USoundBase> OpenSound;

	UFUNCTION(BlueprintPure, Category = "Sinan|Gate")
	bool IsOpen() const { return bShouldBeOpen; }

	UFUNCTION(BlueprintPure, Category = "Sinan|Gate")
	float GetOpenAlpha() const { return OpenAlpha; }

	UFUNCTION(BlueprintCallable, Category = "Sinan|Gate")
	void RefreshGateState();

	UFUNCTION()
	void HandleSocketPolarityChanged(ASinanMagnetSocket* Socket, ESinanPolarity ActivePolarity);

	UFUNCTION()
	void HandleBeaconLit(ASinanMistBeacon* Beacon);

protected:
	virtual void BeginPlay() override;

private:
	bool AreRequirementsMet() const;
	void ApplyDoorOffsets();

	FVector LeftClosedLocation = FVector::ZeroVector;
	FVector RightClosedLocation = FVector::ZeroVector;
	float OpenAlpha = 0.0f;
	bool bShouldBeOpen = false;
};

/** 玄铁干扰磁矿 — scrambles the bronze spoon until NeutralizeSocket holds its required polarity. */
UCLASS()
class CLASSWORK2_API ASinanInterferenceOre : public AActor
{
	GENERATED_BODY()

public:
	ASinanInterferenceOre();

	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Ore")
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Ore")
	TObjectPtr<UStaticMeshComponent> OreMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Ore")
	TObjectPtr<UPointLightComponent> OreLight;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Ore")
	float InterferenceRadius = 1400.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Ore")
	float InterferenceStrength = 2.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Ore")
	TObjectPtr<ASinanMagnetSocket> NeutralizeSocket;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Sinan|Ore")
	bool bIsNeutralized = false;

	UFUNCTION(BlueprintPure, Category = "Sinan|Ore")
	bool IsNeutralized() const { return bIsNeutralized; }

	/** InterferenceStrength while active, 0 once neutralized. */
	UFUNCTION(BlueprintPure, Category = "Sinan|Ore")
	float GetEffectiveInterferenceStrength() const;

	UFUNCTION(BlueprintCallable, Category = "Sinan|Ore")
	void RefreshNeutralizedState();

	UFUNCTION(BlueprintCallable, Category = "Sinan|Ore")
	void PulsePing();

	UFUNCTION()
	void HandleSocketPolarityChanged(ASinanMagnetSocket* Socket, ESinanPolarity ActivePolarity);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void ApplyLightState();

	float PingTimeRemaining = 0.0f;

	static constexpr float PingDuration = 1.5f;
	static constexpr float ActiveLightIntensity = 8.0f;
	static constexpr float CalmLightIntensity = 2.8f;
	static constexpr float PingIntensityBoost = 4.5f;
};

/** 引路烽火碑 — ignites on E, guides the compass to the next zone and flashes on Q pings. */
UCLASS()
class CLASSWORK2_API ASinanMistBeacon : public AActor, public ISinanInteractable
{
	GENERATED_BODY()

public:
	ASinanMistBeacon();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Beacon")
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Beacon")
	TObjectPtr<UStaticMeshComponent> BeaconMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Beacon")
	TObjectPtr<UPointLightComponent> BeaconLight;

	/** Vertical translucent golden beam, visible through the mist once lit. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Beacon")
	TObjectPtr<UStaticMeshComponent> LightPillarMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Beacon")
	int32 ZoneIndex = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Beacon")
	bool bCanManualIgnite = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Beacon")
	TObjectPtr<UNiagaraSystem> IgniteVFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Beacon")
	TObjectPtr<USoundBase> IgniteSound;

	/** Optional distant chime used by PulsePing; falls back to IgniteSound. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Beacon")
	TObjectPtr<USoundBase> PingSound;

	/** Optional translucent material for the light pillar; engine fallback is used when unset. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Beacon")
	TObjectPtr<UMaterialInterface> PillarMaterial;

	UPROPERTY(BlueprintAssignable, Category = "Sinan|Beacon")
	FSinanOnBeaconLit OnBeaconLit;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Sinan|Beacon")
	bool bIsLit = false;

	// ISinanInteractable
	virtual bool CanInteract_Implementation(AActor* Interactor) const override;
	virtual FText GetInteractPrompt_Implementation(AActor* Interactor) const override;
	virtual void OnInteract_Implementation(AActor* Interactor) override;
	virtual void SetHighlighted_Implementation(bool bHighlight) override;

	UFUNCTION(BlueprintPure, Category = "Sinan|Beacon")
	bool IsLit() const { return bIsLit; }

	UFUNCTION(BlueprintPure, Category = "Sinan|Beacon")
	int32 GetZoneIndex() const { return ZoneIndex; }

	UFUNCTION(BlueprintCallable, Category = "Sinan|Beacon")
	void IgniteBeacon();

	UFUNCTION(BlueprintCallable, Category = "Sinan|Beacon")
	void ResetBeacon();

	/** Flashes the beacon light and plays a distant chime so players can locate it through fog. */
	UFUNCTION(BlueprintCallable, Category = "Sinan|Beacon")
	void PulsePing();

protected:
	virtual void BeginPlay() override;

private:
	void EndPulsePing();

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> PillarMID;

	FTimerHandle PingTimerHandle;
	bool bIsHighlighted = false;

	static constexpr float LitLightIntensity = 11.0f;
	static constexpr float HighlightLightIntensity = 3.2f;
	static constexpr float PingFlashIntensity = 14.0f;
	static constexpr float PingFlashDuration = 1.2f;
};

/** 天枢观星巨型司南总坛 — spins wildly until all four cardinal sockets match, then snaps to True North. */
UCLASS()
class CLASSWORK2_API ASinanFinalAltar : public AActor
{
	GENERATED_BODY()

public:
	ASinanFinalAltar();

	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Altar")
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Altar")
	TObjectPtr<UStaticMeshComponent> AltarBaseMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Altar")
	TObjectPtr<UStaticMeshComponent> GiantSpoonMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Altar")
	TObjectPtr<UPointLightComponent> AltarLight;

	/** Four sockets: East Yang, West Yin, South Yang, North Yin. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Altar")
	TArray<TObjectPtr<ASinanMagnetSocket>> CardinalSockets;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Altar")
	TObjectPtr<UNiagaraSystem> VictoryVFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Altar")
	TObjectPtr<USoundBase> VictorySound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Altar")
	float SpinSpeedDegPerSec = 240.0f;

	/** Relative yaw of GiantSpoonMesh that counts as True North. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Altar")
	float TrueNorthYaw = 0.0f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Sinan|Altar")
	bool bIsSolved = false;

	UFUNCTION(BlueprintPure, Category = "Sinan|Altar")
	bool IsSolved() const { return bIsSolved; }

	UFUNCTION(BlueprintPure, Category = "Sinan|Altar")
	bool AreAllSocketsSatisfied() const;

	UFUNCTION(BlueprintCallable, Category = "Sinan|Altar")
	void ResetAltar();

	UFUNCTION()
	void HandleSocketPolarityChanged(ASinanMagnetSocket* Socket, ESinanPolarity ActivePolarity);

protected:
	virtual void BeginPlay() override;

private:
	void TriggerAltarVictory();

	float SpoonYawDegrees = 0.0f;
	bool bVictoryTriggered = false;

	static constexpr float IdleLightIntensity = 7.5f;
	static constexpr float VictoryLightIntensity = 15.0f;
};

/** Zone trigger — updates the current zone / respawn transform, or kills and resets when bIsKillZone. */
UCLASS()
class CLASSWORK2_API ASinanZoneVolume : public AActor
{
	GENERATED_BODY()

public:
	ASinanZoneVolume();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Zone")
	TObjectPtr<UBoxComponent> VolumeBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Zone")
	TObjectPtr<USceneComponent> RespawnPoint;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Zone")
	int32 ZoneIndex = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Zone")
	bool bIsKillZone = false;

	UFUNCTION()
	void HandleOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

protected:
	virtual void BeginPlay() override;
};
