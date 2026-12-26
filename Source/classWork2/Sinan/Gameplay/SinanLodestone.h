#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/ISinanInteractable.h"
#include "Core/SinanTypes.h"
#include "SinanLodestone.generated.h"

class ASinanMagnetSocket;
class UMaterialInstanceDynamic;
class USoundBase;

UCLASS(Blueprintable)
class CLASSWORK2_API ASinanLodestone : public AActor, public ISinanInteractable
{
	GENERATED_BODY()

public:
	ASinanLodestone();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaTime) override;

	virtual bool CanInteract_Implementation(AActor* Interactor) const override;
	virtual FText GetInteractPrompt_Implementation(AActor* Interactor) const override;
	virtual void OnInteract_Implementation(AActor* Interactor) override;
	virtual void SetHighlighted_Implementation(bool bHighlight) override;

	UFUNCTION(BlueprintCallable, Category = "Sinan|Lodestone")
	void FlipPolarity();

	UFUNCTION(BlueprintCallable, Category = "Sinan|Lodestone")
	void SetPolarity(ESinanPolarity NewPolarity, bool bPlayFeedback = true);

	UFUNCTION(BlueprintCallable, Category = "Sinan|Lodestone")
	void PulsePing();

	UFUNCTION(BlueprintCallable, Category = "Sinan|Lodestone")
	void ResetToHome();

	UFUNCTION(BlueprintCallable, Category = "Sinan|Lodestone")
	void RefreshVisuals();

	UFUNCTION(BlueprintCallable, Category = "Sinan|Lodestone")
	void SetHeldBy(AActor* NewHolder);

	UFUNCTION(BlueprintCallable, Category = "Sinan|Lodestone")
	void SetSlottedIn(ASinanMagnetSocket* Socket);

	UFUNCTION(BlueprintPure, Category = "Sinan|Lodestone")
	ESinanPolarity GetPolarity() const { return Polarity; }

	UFUNCTION(BlueprintPure, Category = "Sinan|Lodestone")
	int32 GetZoneIndex() const { return ZoneIndex; }

	UFUNCTION(BlueprintPure, Category = "Sinan|Lodestone")
	bool IsHeld() const { return bIsHeld; }

	UFUNCTION(BlueprintPure, Category = "Sinan|Lodestone")
	bool IsSlotted() const { return bIsSlotted; }

	UFUNCTION(BlueprintPure, Category = "Sinan|Lodestone")
	ASinanMagnetSocket* GetSlottedSocket() const { return CurrentSocket.Get(); }

	UFUNCTION(BlueprintPure, Category = "Sinan|Lodestone")
	ASinanMagnetSocket* GetCurrentSocket() const { return CurrentSocket.Get(); }

	UFUNCTION(BlueprintPure, Category = "Sinan|Lodestone")
	AActor* GetHolderActor() const { return HolderActor.Get(); }

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Lodestone")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Lodestone")
	TObjectPtr<UStaticMeshComponent> StoneMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Lodestone")
	TObjectPtr<UPointLightComponent> GlowLight;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Lodestone")
	ESinanPolarity Polarity = ESinanPolarity::NorthYang;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Lodestone")
	int32 ZoneIndex = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Audio")
	TObjectPtr<USoundBase> PickupSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Audio")
	TObjectPtr<USoundBase> FlipSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Visual")
	float GlowIntensity = 3.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Visual")
	float HighlightIntensityBoost = 1.45f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Visual")
	float PingIntensityBoost = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Visual")
	float PingDuration = 1.8f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Visual")
	float FlipDuration = 0.22f;

protected:
	void UpdateCollisionState();
	void ApplyGlowIntensity();
	void ApplyMeshFlip();

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> DynamicMaterials;

	TWeakObjectPtr<ASinanMagnetSocket> CurrentSocket;
	TWeakObjectPtr<AActor> HolderActor;
	TWeakObjectPtr<USceneComponent> HomeAttachParent;

	ESinanPolarity InitialPolarity = ESinanPolarity::NorthYang;
	FTransform HomeTransform = FTransform::Identity;
	FTransform HomeRelativeTransform = FTransform::Identity;
	FQuat MeshBaseQuat = FQuat::Identity;

	bool bIsHeld = false;
	bool bIsSlotted = false;
	bool bIsHighlighted = false;
	bool bFlipAnimating = false;
	float FlipAnimElapsed = 0.0f;
	float FlipRollDegrees = 0.0f;
	float FlipStartRollDegrees = 0.0f;
	float FlipTargetRollDegrees = 0.0f;
	float PingTimeRemaining = 0.0f;
};

namespace SinanHand
{
	CLASSWORK2_API ASinanLodestone* GetHeldStone(const AActor* Interactor);
	CLASSWORK2_API void SetHeldStone(AActor* Interactor, ASinanLodestone* Stone);
}
