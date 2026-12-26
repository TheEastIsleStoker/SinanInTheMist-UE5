#include "Core/SinanMagneticSubsystem.h"
#include "EngineUtils.h"

#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Sinan/Gameplay/SinanLodestone.h"
#include "Sinan/Gameplay/SinanMechanisms.h"
#include "Sinan/Player/SinanCompassComponent.h"

void USinanMagneticSubsystem::RegisterInterference(ASinanInterferenceOre* Ore)
{
	if (IsValid(Ore))
	{
		InterferenceSources.AddUnique(Ore);
	}
}

void USinanMagneticSubsystem::UnregisterInterference(ASinanInterferenceOre* Ore)
{
	InterferenceSources.Remove(Ore);
}

void USinanMagneticSubsystem::RegisterLodestone(ASinanLodestone* Stone)
{
	if (IsValid(Stone))
	{
		LodestoneSources.AddUnique(Stone);
	}
}

void USinanMagneticSubsystem::UnregisterLodestone(ASinanLodestone* Stone)
{
	LodestoneSources.Remove(Stone);
}

void USinanMagneticSubsystem::SetGuidingTarget(const FVector& WorldLocation)
{
	GuidingTargetLocation = WorldLocation;
	bHasGuidingTarget = true;
}

FSinanFieldSample USinanMagneticSubsystem::SampleFieldAt(const FVector& WorldPos, const AActor* IgnoreActor) const
{
	FSinanFieldSample Sample;

	FVector GuidingDirection = FVector::ForwardVector;
	if (bHasGuidingTarget)
	{
		FVector TargetDelta = GuidingTargetLocation - WorldPos;
		TargetDelta.Z = 0.0f;
		if (!TargetDelta.IsNearlyZero())
		{
			GuidingDirection = TargetDelta.GetSafeNormal();
		}
	}

	FVector FieldVector = GuidingDirection;
	float TotalInterference = 0.0f;
	float NearestBeaconDistance = TNumericLimits<float>::Max();
	const UWorld* World = GetWorld();
	const float TimeSeconds = World ? World->GetTimeSeconds() : 0.0f;

	for (const TWeakObjectPtr<AActor>& SourcePtr : LodestoneSources)
	{
		ASinanLodestone* Stone = Cast<ASinanLodestone>(SourcePtr.Get());
		if (!IsValid(Stone) || Stone == IgnoreActor || IsHeldStone(Stone))
		{
			continue;
		}

		FVector Delta = Stone->GetActorLocation() - WorldPos;
		Delta.Z = 0.0f;
		const float Distance = Delta.Size();
		if (Distance <= 550.0f && Distance > KINDA_SMALL_NUMBER)
		{
			const float Falloff = 1.0f - (Distance / 550.0f);
			const float DirectionSign = Stone->Polarity == ESinanPolarity::SouthYin ? -1.0f : 1.0f;
			FieldVector += Delta.GetSafeNormal() * (0.7f * Falloff * DirectionSign);
		}
	}

	for (const TWeakObjectPtr<AActor>& SourcePtr : InterferenceSources)
	{
		ASinanInterferenceOre* Ore = Cast<ASinanInterferenceOre>(SourcePtr.Get());
		if (!IsValid(Ore) || Ore->bIsNeutralized)
		{
			continue;
		}

		FVector Delta = WorldPos - Ore->GetActorLocation();
		Delta.Z = 0.0f;
		const float Distance = Delta.Size();
		if (Distance > Ore->InterferenceRadius)
		{
			continue;
		}

		const float RadiusFalloff = Ore->InterferenceRadius > KINDA_SMALL_NUMBER
			? 1.0f - FMath::Clamp(Distance / Ore->InterferenceRadius, 0.0f, 1.0f)
			: 0.0f;
		const float Oscillation = FMath::Sin(TimeSeconds * 4.2f + Distance * 0.015f);
		const FVector RadialDirection = Distance > KINDA_SMALL_NUMBER
			? Delta.GetSafeNormal()
			: FVector::ForwardVector;
		const FVector SwirlDirection(-RadialDirection.Y, RadialDirection.X, 0.0f);
		const float Strength = Ore->InterferenceStrength * RadiusFalloff * GlobalInterferenceScale;

		FieldVector += RadialDirection * (0.55f * Strength);
		FieldVector += SwirlDirection * (0.85f * Strength * Oscillation);
		FieldVector += FVector::ForwardVector * (0.25f * Strength * FMath::Cos(TimeSeconds * 3.1f));

		TotalInterference = FMath::Max(
			TotalInterference,
			FMath::Clamp(RadiusFalloff * FMath::Max(GlobalInterferenceScale, 0.0f), 0.0f, 1.0f));
	}

	Sample.InterferenceLevel = FMath::Clamp(TotalInterference, 0.0f, 1.0f);
	Sample.Direction = FieldVector.GetSafeNormal(0.0f, GuidingDirection);
	if (Sample.Direction.IsNearlyZero())
	{
		Sample.Direction = GuidingDirection;
	}
	Sample.Direction.Z = 0.0f;
	Sample.Direction = Sample.Direction.GetSafeNormal();

	if (World)
	{
		for (TActorIterator<AActor> ActorIt(World, AActor::StaticClass()); ActorIt; ++ActorIt)
		{
			const AActor* Actor = *ActorIt;
			if (!IsValid(Actor) || Actor == IgnoreActor)
			{
				continue;
			}

			if (Actor->IsA<ASinanMistBeacon>() || Actor->IsA<ASinanFinalAltar>())
			{
				NearestBeaconDistance = FMath::Min(
					NearestBeaconDistance,
					FVector::Dist(WorldPos, Actor->GetActorLocation()));
			}
		}
	}

	Sample.NearestBeaconDist = NearestBeaconDistance == TNumericLimits<float>::Max()
		? 0.0f
		: NearestBeaconDistance;

	return Sample;
}

bool USinanMagneticSubsystem::IsHeldStone(const ASinanLodestone* Stone) const
{
	const APlayerController* PlayerController = GetWorld()
		? GetWorld()->GetFirstPlayerController()
		: nullptr;
	const APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!Pawn)
	{
		return false;
	}

	const USinanCompassComponent* CompassComponent = Pawn->FindComponentByClass<USinanCompassComponent>();
	return CompassComponent && CompassComponent->HeldStone == Stone;
}

