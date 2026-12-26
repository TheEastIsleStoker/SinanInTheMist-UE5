#pragma once

#include "CoreMinimal.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Core/ISinanInteractable.h"
#include "Core/SinanTypes.h"
#include "GameFramework/Actor.h"
#include "SinanMagnetSocket.generated.h"

class ASinanLodestone;
class ASinanMagnetSocket;
class UNiagaraSystem;
class USinanWorldLabelWidget;
class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSinanOnSocketPolarityChanged, ASinanMagnetSocket*, Socket, ESinanPolarity, ActivePolarity);

/**
 * 磁座 — bronze pedestal that accepts a lodestone of EITHER polarity so players can experiment with R.
 * Neutral RequiredPolarity = dual-direction control (any placed stone satisfies it); a specific polarity
 * still accepts placement but reports a clear mismatch until the player flips the stone.
 */
UCLASS()
class CLASSWORK2_API ASinanMagnetSocket : public AActor, public ISinanInteractable
{
	GENERATED_BODY()

public:
	ASinanMagnetSocket();

	virtual void Tick(float DeltaTime) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Socket")
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Socket")
	TObjectPtr<UStaticMeshComponent> SocketMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Socket")
	TObjectPtr<USceneComponent> StoneSnapPoint;

	/** World-space pedestal label driven by the concrete USinanWorldLabelWidget. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Socket")
	TObjectPtr<UWidgetComponent> LabelWidgetComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Socket")
	TObjectPtr<UPointLightComponent> SocketLight;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Socket")
	FText SocketName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Socket")
	ESinanPolarity RequiredPolarity = ESinanPolarity::Neutral;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Socket")
	TObjectPtr<UNiagaraSystem> PlaceVFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Socket")
	TObjectPtr<USoundBase> PlaceSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Socket")
	TObjectPtr<USoundBase> RemoveSound;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Sinan|Socket")
	TObjectPtr<ASinanLodestone> SlottedStone;

	UPROPERTY(BlueprintAssignable, Category = "Sinan|Socket")
	FSinanOnSocketPolarityChanged OnSocketPolarityChanged;

	// ISinanInteractable
	virtual bool CanInteract_Implementation(AActor* Interactor) const override;
	virtual FText GetInteractPrompt_Implementation(AActor* Interactor) const override;
	virtual void OnInteract_Implementation(AActor* Interactor) override;
	virtual void SetHighlighted_Implementation(bool bHighlight) override;

	UFUNCTION(BlueprintPure, Category = "Sinan|Socket")
	bool IsOccupied() const;

	/** Polarity of the slotted stone, Neutral while the socket is empty. */
	UFUNCTION(BlueprintPure, Category = "Sinan|Socket")
	ESinanPolarity GetActivePolarity() const;

	/** Occupied AND (RequiredPolarity == Neutral OR slotted polarity matches). */
	UFUNCTION(BlueprintPure, Category = "Sinan|Socket")
	bool IsSatisfied() const;

	UFUNCTION(BlueprintCallable, Category = "Sinan|Socket")
	bool PlaceStone(ASinanLodestone* Stone);

	UFUNCTION(BlueprintCallable, Category = "Sinan|Socket")
	ASinanLodestone* RemoveStone(bool bPlayFeedback = true);

	UFUNCTION(BlueprintCallable, Category = "Sinan|Socket")
	void FlipSlottedStone();

	/** Briefly flares SocketLight when hit by the player's Q magnetic pulse. */
	UFUNCTION(BlueprintCallable, Category = "Sinan|Socket")
	void PulsePing();

protected:
	virtual void BeginPlay() override;

private:
	void BroadcastPolarityChanged();
	void RefreshLabelAndLight();
	void ApplyLabelToWidget();
	void UpdateLabelFacing();
	void ApplySocketLight();

	FText CachedLabelTitle;
	FText CachedLabelStatus;
	FLinearColor CachedStatusColor = FLinearColor::White;
	bool bLabelDirty = true;
	bool bIsHighlighted = false;

	bool bSnapAnimating = false;
	float SnapAnimElapsed = 0.0f;
	float PingTimeRemaining = 0.0f;

	ESinanPolarity LastBroadcastPolarity = ESinanPolarity::Neutral;
	bool bLastSatisfied = false;

	static constexpr float SnapDuration = 0.16f;
	static constexpr float PingDuration = 1.0f;
	static constexpr float IdleLightIntensity = 2.2f;
	static constexpr float MatchedLightIntensity = 5.5f;
	static constexpr float MismatchedLightIntensity = 4.2f;
	static constexpr float PingIntensityBoost = 4.5f;
	static constexpr float HighlightIntensityBoost = 1.8f;
};
