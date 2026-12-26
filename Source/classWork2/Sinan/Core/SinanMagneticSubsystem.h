#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "SinanTypes.h"
#include "SinanMagneticSubsystem.generated.h"

class ASinanInterferenceOre;
class ASinanLodestone;

UCLASS()
class CLASSWORK2_API USinanMagneticSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	UPROPERTY(Transient)
	TArray<TWeakObjectPtr<AActor>> InterferenceSources;

	UPROPERTY(Transient)
	TArray<TWeakObjectPtr<AActor>> LodestoneSources;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Magnetism")
	FVector GuidingTargetLocation = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sinan|Magnetism")
	bool bHasGuidingTarget = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sinan|Magnetism", meta = (ClampMin = "0.0"))
	float GlobalInterferenceScale = 1.0f;

	void RegisterInterference(ASinanInterferenceOre* Ore);
	void UnregisterInterference(ASinanInterferenceOre* Ore);

	void RegisterLodestone(ASinanLodestone* Stone);
	void UnregisterLodestone(ASinanLodestone* Stone);

	UFUNCTION(BlueprintCallable, Category = "Sinan|Magnetism")
	void SetGuidingTarget(const FVector& WorldLocation);

	UFUNCTION(BlueprintPure, Category = "Sinan|Magnetism")
	FSinanFieldSample SampleFieldAt(const FVector& WorldPos, const AActor* IgnoreActor = nullptr) const;

private:
	bool IsHeldStone(const ASinanLodestone* Stone) const;
};

