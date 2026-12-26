#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ISinanInteractable.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class USinanInteractable : public UInterface
{
	GENERATED_BODY()
};

class CLASSWORK2_API ISinanInteractable
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Sinan|Interaction")
	bool CanInteract(AActor* Interactor) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Sinan|Interaction")
	FText GetInteractPrompt(AActor* Interactor) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Sinan|Interaction")
	void OnInteract(AActor* Interactor);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Sinan|Interaction")
	void SetHighlighted(bool bHighlight);
};

