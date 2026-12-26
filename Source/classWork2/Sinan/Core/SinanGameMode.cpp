#include "Core/SinanGameMode.h"

#include "Components/ExponentialHeightFogComponent.h"
#include "Core/SinanMagneticSubsystem.h"
#include "Core/SinanPlayerController.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Gameplay/SinanLodestone.h"
#include "Gameplay/SinanMagnetSocket.h"
#include "Gameplay/SinanMechanisms.h"
#include "Kismet/GameplayStatics.h"
#include "Player/SinanCharacter.h"
#include "Player/SinanCompassComponent.h"

ASinanGameMode::ASinanGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = ASinanCharacter::StaticClass();
	PlayerControllerClass = ASinanPlayerController::StaticClass();
}

void ASinanGameMode::StartPlay()
{
	Super::StartPlay();

	ElapsedPlaySeconds = 0.0f;
	CurrentZoneIndex = 1;

	if (const APlayerController* PlayerController = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
	{
		if (const APawn* PlayerPawn = PlayerController->GetPawn())
		{
			InitialStartTransform = PlayerPawn->GetActorTransform();
			CurrentRespawnTransform = InitialStartTransform;
			bHasRespawnTransform = true;
		}
	}

	AdvanceGuideToZone(1);
	UpdateDynamicGuidance();
	SetFlowState(bStartInMainMenu ? ESinanFlowState::MainMenu : ESinanFlowState::Playing);
}

void ASinanGameMode::Tick(const float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (FlowState == ESinanFlowState::Playing)
	{
		ElapsedPlaySeconds += DeltaSeconds;
		GuidanceRefreshAccum += DeltaSeconds;
		if (GuidanceRefreshAccum >= 0.2f)
		{
			GuidanceRefreshAccum = 0.0f;
			UpdateDynamicGuidance();
		}
	}
}

void ASinanGameMode::StartGame()
{
	const bool bFromMainMenu = (FlowState == ESinanFlowState::MainMenu);
	UpdateDynamicGuidance();
	SetFlowState(ESinanFlowState::Playing);
	if (bFromMainMenu)
	{
		ElapsedPlaySeconds = 0.0f;
		BroadcastToast(FText::FromString(TEXT("按 [Q] 听磁共鸣，跟随顶部箭头与手中司南寻找第一座烽火碑")));
	}
}

void ASinanGameMode::TogglePause()
{
	if (FlowState == ESinanFlowState::Playing)
	{
		SetFlowState(ESinanFlowState::Paused);
	}
	else if (FlowState == ESinanFlowState::Paused)
	{
		SetFlowState(ESinanFlowState::Playing);
	}
}

void ASinanGameMode::RestartGame()
{
	ElapsedPlaySeconds = 0.0f;
	CurrentZoneIndex = 1;
	CurrentRespawnTransform = InitialStartTransform;

	if (UWorld* World = GetWorld())
	{
		if (const APlayerController* PC = World->GetFirstPlayerController())
		{
			if (const APawn* Pawn = PC->GetPawn())
			{
				if (USinanCompassComponent* Compass = Pawn->FindComponentByClass<USinanCompassComponent>())
				{
					Compass->ResetHeldStoneToHome();
				}
			}
		}

		for (TActorIterator<ASinanLodestone> StoneIt(World); StoneIt; ++StoneIt)
		{
			if (IsValid(*StoneIt))
			{
				StoneIt->ResetToHome();
			}
		}

		for (TActorIterator<ASinanMistBeacon> BeaconIt(World); BeaconIt; ++BeaconIt)
		{
			if (IsValid(*BeaconIt))
			{
				BeaconIt->ResetBeacon();
			}
		}

		for (TActorIterator<ASinanFinalAltar> AltarIt(World); AltarIt; ++AltarIt)
		{
			if (IsValid(*AltarIt))
			{
				AltarIt->ResetAltar();
			}
		}

		if (AExponentialHeightFog* HeightFog = Cast<AExponentialHeightFog>(UGameplayStatics::GetActorOfClass(World, AExponentialHeightFog::StaticClass())))
		{
			if (UExponentialHeightFogComponent* FogComp = HeightFog->GetComponent())
			{
				FogComp->SetFogDensity(0.026f);
			}
		}
	}

	AdvanceGuideToZone(1);
	UpdateDynamicGuidance();
	RespawnPlayer();
	OnZoneChanged.Broadcast(CurrentZoneIndex);
	SetFlowState(ESinanFlowState::Playing);
	BroadcastToast(FText::FromString(TEXT("秘境重启，磁脉与迷雾已重置")));
}

void ASinanGameMode::TriggerVictory()
{
	if (FlowState == ESinanFlowState::Victory)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (AExponentialHeightFog* HeightFog = Cast<AExponentialHeightFog>(UGameplayStatics::GetActorOfClass(World, AExponentialHeightFog::StaticClass())))
		{
			if (UExponentialHeightFogComponent* FogComp = HeightFog->GetComponent())
			{
				FogComp->SetFogDensity(0.004f);
			}
		}
	}

	SetFlowState(ESinanFlowState::Victory);
	BroadcastToast(FText::FromString(TEXT("天枢定极，迷雾尽散！")));
}

void ASinanGameMode::SetCurrentZone(const int32 NewZone, const FTransform& RespawnTransform)
{
	const int32 ClampedZone = FMath::Max(1, NewZone);
	if (!bHasRespawnTransform)
	{
		InitialStartTransform = RespawnTransform;
	}
	CurrentRespawnTransform = RespawnTransform;
	bHasRespawnTransform = true;

	if (CurrentZoneIndex != ClampedZone)
	{
		CurrentZoneIndex = ClampedZone;
		OnZoneChanged.Broadcast(CurrentZoneIndex);
		AdvanceGuideToZone(CurrentZoneIndex);
		UpdateDynamicGuidance();
		BroadcastToast(FText::FromString(FString::Printf(TEXT("已进入 %s"), *SinanMeta::GetZoneTitle(CurrentZoneIndex).ToString())));
	}
}

void ASinanGameMode::ResetCurrentZoneLodestones()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	int32 ResetCount = 0;
	if (const APlayerController* PC = World->GetFirstPlayerController())
	{
		if (const APawn* Pawn = PC->GetPawn())
		{
			if (USinanCompassComponent* Compass = Pawn->FindComponentByClass<USinanCompassComponent>())
			{
				if (IsValid(Compass->GetHeldStone()))
				{
					Compass->ResetHeldStoneToHome();
					++ResetCount;
				}
			}
		}
	}

	for (TActorIterator<ASinanLodestone> StoneIt(World); StoneIt; ++StoneIt)
	{
		if (IsValid(*StoneIt) && StoneIt->GetZoneIndex() == CurrentZoneIndex)
		{
			StoneIt->ResetToHome();
			++ResetCount;
		}
	}

	BroadcastToast(FText::FromString(ResetCount > 0 ? TEXT("本境磁石已全部归位") : TEXT("当前境域无可重置磁石")));
}

void ASinanGameMode::RespawnPlayer()
{
	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (!PC || !bHasRespawnTransform)
	{
		return;
	}

	APawn* PlayerPawn = PC->GetPawn();
	if (!PlayerPawn)
	{
		RestartPlayer(PC);
		return;
	}

	if (ACharacter* Char = Cast<ACharacter>(PlayerPawn))
	{
		if (UCharacterMovementComponent* MoveComp = Char->GetCharacterMovement())
		{
			MoveComp->StopMovementImmediately();
		}
	}

	PlayerPawn->SetActorLocationAndRotation(
		CurrentRespawnTransform.GetLocation(),
		CurrentRespawnTransform.GetRotation().Rotator(),
		false,
		nullptr,
		ETeleportType::TeleportPhysics);
	PC->SetControlRotation(CurrentRespawnTransform.GetRotation().Rotator());
}

void ASinanGameMode::BroadcastToast(const FText& Message)
{
	OnToastMessage.Broadcast(Message);
}

void ASinanGameMode::AdvanceGuideToZone(const int32 NextZoneIndex)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	AActor* GuideActor = nullptr;
	int32 BestZone = TNumericLimits<int32>::Max();

	for (TActorIterator<ASinanMistBeacon> BeaconIt(World); BeaconIt; ++BeaconIt)
	{
		ASinanMistBeacon* Beacon = *BeaconIt;
		if (!IsValid(Beacon) || Beacon->IsLit() || Beacon->GetZoneIndex() < NextZoneIndex)
		{
			continue;
		}

		if (Beacon->GetZoneIndex() < BestZone)
		{
			BestZone = Beacon->GetZoneIndex();
			GuideActor = Beacon;
		}
	}

	if (!GuideActor)
	{
		for (TActorIterator<ASinanFinalAltar> AltarIt(World); AltarIt; ++AltarIt)
		{
			if (IsValid(*AltarIt))
			{
				GuideActor = *AltarIt;
				break;
			}
		}
	}

	if (GuideActor)
	{
		CurrentGuideTargetLocation = GuideActor->GetActorLocation();
		bHasGuideTargetLocation = true;
		if (USinanMagneticSubsystem* MagneticSubsystem = World->GetSubsystem<USinanMagneticSubsystem>())
		{
			MagneticSubsystem->SetGuidingTarget(CurrentGuideTargetLocation);
		}
	}
}

float ASinanGameMode::GetDistanceToGuideTargetMeters(const FVector& FromLocation) const
{
	if (!bHasGuideTargetLocation)
	{
		return -1.0f;
	}
	return FVector::Dist2D(FromLocation, CurrentGuideTargetLocation) / 100.0f;
}

void ASinanGameMode::UpdateDynamicGuidance()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FVector PlayerLoc = FVector::ZeroVector;
	ASinanLodestone* HeldStone = nullptr;
	if (const APlayerController* PC = World->GetFirstPlayerController())
	{
		if (const APawn* Pawn = PC->GetPawn())
		{
			PlayerLoc = Pawn->GetActorLocation();
			if (const USinanCompassComponent* Compass = Pawn->FindComponentByClass<USinanCompassComponent>())
			{
				HeldStone = Compass->GetHeldStone();
			}
		}
	}

	auto SetGuide = [this, World](const FString& Title, const FString& Hint, const FString& TargetName, const FVector& TargetLoc)
	{
		CurrentObjectiveTitle = FText::FromString(Title);
		CurrentObjectiveHint = FText::FromString(Hint);
		CurrentGuideTargetName = TargetName;
		CurrentGuideTargetLocation = TargetLoc;
		bHasGuideTargetLocation = true;
		if (USinanMagneticSubsystem* Mag = World->GetSubsystem<USinanMagneticSubsystem>())
		{
			Mag->SetGuidingTarget(TargetLoc);
		}
	};

	auto FindBeacon = [World](int32 Zone) -> ASinanMistBeacon*
	{
		for (TActorIterator<ASinanMistBeacon> It(World); It; ++It)
		{
			if (IsValid(*It) && It->GetZoneIndex() == Zone)
			{
				return *It;
			}
		}
		return nullptr;
	};

	auto FindGateInRange = [World](float MinX, float MaxX) -> ASinanMagnetGate*
	{
		for (TActorIterator<ASinanMagnetGate> It(World); It; ++It)
		{
			if (IsValid(*It))
			{
				const float X = It->GetActorLocation().X;
				if (X >= MinX && X <= MaxX)
				{
					return *It;
				}
			}
		}
		return nullptr;
	};

	auto FindSocketsInRange = [World](float MinX, float MaxX) -> TArray<ASinanMagnetSocket*>
	{
		TArray<ASinanMagnetSocket*> Out;
		for (TActorIterator<ASinanMagnetSocket> It(World); It; ++It)
		{
			if (IsValid(*It))
			{
				const float X = It->GetActorLocation().X;
				if (X >= MinX && X <= MaxX)
				{
					Out.Add(*It);
				}
			}
		}
		return Out;
	};

	auto FindLooseStones = [World](int32 Zone) -> TArray<ASinanLodestone*>
	{
		TArray<ASinanLodestone*> Out;
		for (TActorIterator<ASinanLodestone> It(World); It; ++It)
		{
			if (IsValid(*It) && It->GetZoneIndex() == Zone && !It->IsHeld() && !It->IsSlotted())
			{
				Out.Add(*It);
			}
		}
		return Out;
	};

	// ---------------- Zone 1: 迷雾辨向 ----------------
	if (CurrentZoneIndex == 1)
	{
		ASinanMistBeacon* Beacon = FindBeacon(1);
		ASinanMagnetGate* Gate = FindGateInRange(2000.f, 2400.f);
		if (Beacon && !Beacon->IsLit())
		{
			SetGuide(
				TEXT("当前目标：寻路并点燃【第一境引路烽火碑】"),
				TEXT("按 [Q] 听磁共鸣，跟随顶部金色指针与手中司南前往烽火碑，靠近按 [E] 点燃"),
				TEXT("引路烽火碑"),
				Beacon->GetActorLocation());
		}
		else if (Gate)
		{
			SetGuide(
				TEXT("当前目标：穿过前方开启的青铜磁门"),
				TEXT("烽火已明，穿过石门进入【第二境 · 磁石旋桥】"),
				TEXT("第二境磁门"),
				Gate->GetActorLocation());
		}
		return;
	}

	// ---------------- Zone 2: 磁石旋桥 ----------------
	if (CurrentZoneIndex == 2)
	{
		TArray<ASinanMagnetSocket*> Sockets = FindSocketsInRange(2200.f, 4600.f);
		ASinanMagnetSocket* BridgeSocket = Sockets.Num() > 0 ? Sockets[0] : nullptr;
		TArray<ASinanLodestone*> LooseStones = FindLooseStones(2);
		ASinanMistBeacon* Beacon = FindBeacon(2);
		ASinanMagnetGate* Gate = FindGateInRange(4400.f, 4800.f);

		if (BridgeSocket && !BridgeSocket->IsSatisfied())
		{
			if (BridgeSocket->IsOccupied())
			{
				SetGuide(
					TEXT("当前目标：将【旋桥磁座】内磁石翻转为【阳极·N】"),
					TEXT("极性不匹配！对准旋桥磁座按 [R] 直接翻转至阳极（朱砂红），旋转八卦青铜桥"),
					TEXT("旋桥磁座"),
					BridgeSocket->GetActorLocation());
			}
			else if (IsValid(HeldStone))
			{
				if (HeldStone->Polarity != ESinanPolarity::NorthYang)
				{
					SetGuide(
						TEXT("当前目标：按 [R] 将手中磁石翻转为【阳极·N】"),
						TEXT("旋桥磁座需要阳极（红光），翻转后走近悬崖旁磁座按 [E] 置入"),
						TEXT("旋桥磁座"),
						BridgeSocket->GetActorLocation());
				}
				else
				{
					SetGuide(
						TEXT("当前目标：将【阳极·N】磁石置入【旋桥磁座】"),
						TEXT("走近悬崖旁青铜磁座按 [E] 置入，驱动八卦青铜桥旋转 90° 接通东岸"),
						TEXT("旋桥磁座"),
						BridgeSocket->GetActorLocation());
				}
			}
			else if (LooseStones.Num() > 0)
			{
				SetGuide(
					TEXT("当前目标：在西岸石台拾取【天然磁石】"),
					TEXT("走近发光天然磁石按 [E] 拾取，随后按 [R] 翻转为阳极以驱动旋桥"),
					TEXT("天然磁石"),
					LooseStones[0]->GetActorLocation());
			}
		}
		else if (Beacon && !Beacon->IsLit())
		{
			SetGuide(
				TEXT("当前目标：跨过青铜旋桥，点燃【第二境烽火碑】"),
				TEXT("旋桥已接通！沿桥前往东岸，走近烽火碑按 [E] 点燃以开启青铜磁门"),
				TEXT("第二境烽火碑"),
				Beacon->GetActorLocation());
		}
		else if (Gate)
		{
			SetGuide(
				TEXT("当前目标：穿过青铜磁门进入【第三境 · 磁矿扰针】"),
				TEXT("前方区域存在玄铁干扰磁矿，司南指针将会抖动"),
				TEXT("第三境磁门"),
				Gate->GetActorLocation());
		}
		return;
	}

	// ---------------- Zone 3: 磁矿扰针 ----------------
	if (CurrentZoneIndex == 3)
	{
		ASinanInterferenceOre* Ore = Cast<ASinanInterferenceOre>(UGameplayStatics::GetActorOfClass(World, ASinanInterferenceOre::StaticClass()));
		ASinanMagnetSocket* NeutSocket = Ore ? Ore->NeutralizeSocket.Get() : nullptr;
		TArray<ASinanLodestone*> LooseStones = FindLooseStones(3);
		ASinanMistBeacon* Beacon = FindBeacon(3);
		ASinanMagnetGate* Gate = FindGateInRange(7000.f, 7400.f);

		if (Ore && !Ore->IsNeutralized() && NeutSocket)
		{
			if (NeutSocket->IsOccupied())
			{
				SetGuide(
					TEXT("当前目标：对准【反相屏蔽座】按 [R] 翻转为【阴极·S】"),
					TEXT("需阴极（玄青蓝）才能反相中和玄铁磁矿干扰，恢复司南定极"),
					TEXT("反相屏蔽座"),
					NeutSocket->GetActorLocation());
			}
			else if (IsValid(HeldStone))
			{
				if (HeldStone->Polarity != ESinanPolarity::SouthYin)
				{
					SetGuide(
						TEXT("当前目标：按 [R] 将手中磁石转为【阴极·S】"),
						TEXT("按 [R] 切换至玄青蓝阴极，再置入紫红干扰磁矿旁的【反相屏蔽座】"),
						TEXT("反相屏蔽座"),
						NeutSocket->GetActorLocation());
				}
				else
				{
					SetGuide(
						TEXT("当前目标：将阴极磁石置入【反相屏蔽座】"),
						TEXT("走向紫红玄铁巨石旁的青铜磁座按 [E] 置入，立即中和磁场干扰"),
						TEXT("反相屏蔽座"),
						NeutSocket->GetActorLocation());
				}
			}
			else if (LooseStones.Num() > 0)
			{
				SetGuide(
					TEXT("当前目标：先拾取天然磁石以屏蔽玄铁磁矿"),
					TEXT("干扰区内司南剧烈抖动，按 [Q] 可令磁石高亮，走近按 [E] 拾取"),
					TEXT("天然磁石"),
					LooseStones[0]->GetActorLocation());
			}
		}
		else if (Beacon && !Beacon->IsLit())
		{
			SetGuide(
				TEXT("当前目标：干扰已除！循司南点燃【第三境烽火碑】"),
				TEXT("司南已恢复平稳定极，走近东侧烽火碑按 [E] 点燃开启第三境磁门"),
				TEXT("第三境烽火碑"),
				Beacon->GetActorLocation());
		}
		else if (Gate)
		{
			SetGuide(
				TEXT("当前目标：穿过磁门进入【第四境 · 双极连环】"),
				TEXT("下一境需利用双向旋桥收集双磁石"),
				TEXT("第四境磁门"),
				Gate->GetActorLocation());
		}
		return;
	}

	// ---------------- Zone 4: 双极连环 ----------------
	if (CurrentZoneIndex == 4)
	{
		TArray<ASinanMagnetSocket*> Sockets = FindSocketsInRange(7200.f, 10100.f);
		ASinanMagnetSocket* BridgeSocket = nullptr;
		TArray<ASinanMagnetSocket*> GateSockets;
		for (ASinanMagnetSocket* S : Sockets)
		{
			if (S->RequiredPolarity == ESinanPolarity::Neutral)
			{
				BridgeSocket = S;
			}
			else
			{
				GateSockets.Add(S);
			}
		}

		int32 SatisfiedGateSockets = 0;
		ASinanMagnetSocket* WrongGateSocket = nullptr;
		ASinanMagnetSocket* EmptyGateSocket = nullptr;
		for (ASinanMagnetSocket* GS : GateSockets)
		{
			if (GS->IsSatisfied())
			{
				++SatisfiedGateSockets;
			}
			else if (GS->IsOccupied() && !WrongGateSocket)
			{
				WrongGateSocket = GS;
			}
			else if (!GS->IsOccupied() && !EmptyGateSocket)
			{
				EmptyGateSocket = GS;
			}
		}

		TArray<ASinanLodestone*> LooseStones = FindLooseStones(4);
		ASinanLodestone* NorthStone = nullptr;
		ASinanLodestone* SouthStone = nullptr;
		ASinanLodestone* EastStone = nullptr;
		for (ASinanLodestone* St : LooseStones)
		{
			const FVector Loc = St->GetActorLocation();
			if (Loc.Y < -350.f && Loc.X < 8700.f) { NorthStone = St; }
			else if (Loc.X >= 8700.f) { EastStone = St; }
			else { SouthStone = St; }
		}

		ASinanMistBeacon* Beacon = FindBeacon(4);
		ASinanMagnetGate* Gate = FindGateInRange(9900.f, 10300.f);

		if (Beacon && Beacon->IsLit() && SatisfiedGateSockets >= GateSockets.Num() && Gate)
		{
			SetGuide(
				TEXT("当前目标：穿过青铜重门，进入终极【第五境 · 天枢定极】"),
				TEXT("双极重门已开，前方即汉代天枢观星总坛"),
				TEXT("第五境重门"),
				Gate->GetActorLocation());
		}
		else if (SatisfiedGateSockets >= GateSockets.Num() && Beacon && !Beacon->IsLit())
		{
			SetGuide(
				TEXT("当前目标：双极门座已导通，按 [E] 点燃【第四境烽火碑】"),
				TEXT("点燃东岸烽火碑即可开启通往终极第五境的重门"),
				TEXT("第四境烽火碑"),
				Beacon->GetActorLocation());
		}
		else if (PlayerLoc.X > 8560.f)
		{
			if (WrongGateSocket)
			{
				SetGuide(
					FString::Printf(TEXT("当前目标：校准【%s】（进度 %d/2）"), *WrongGateSocket->SocketName.ToString(), SatisfiedGateSockets),
					FString::Printf(TEXT("对准该磁座按 [R] 翻转为【%s】即可导通"), *SinanMeta::GetPolarityName(WrongGateSocket->RequiredPolarity).ToString()),
					WrongGateSocket->SocketName.ToString(),
					WrongGateSocket->GetActorLocation());
			}
			else if (IsValid(HeldStone) && EmptyGateSocket)
			{
				SetGuide(
					FString::Printf(TEXT("当前目标：置入【%s】（进度 %d/2）"), *EmptyGateSocket->SocketName.ToString(), SatisfiedGateSockets),
					FString::Printf(TEXT("需【%s】，按 [R] 调好极性后按 [E] 置入磁门座"), *SinanMeta::GetPolarityName(EmptyGateSocket->RequiredPolarity).ToString()),
					EmptyGateSocket->SocketName.ToString(),
					EmptyGateSocket->GetActorLocation());
			}
			else if (EastStone)
			{
				SetGuide(
					FString::Printf(TEXT("当前目标：拾取东岸【天然磁石】（门座进度 %d/2）"), SatisfiedGateSockets),
					TEXT("东岸还备有一枚天然磁石，拾取后匹配剩余青铜磁门座"),
					TEXT("东岸磁石"),
					EastStone->GetActorLocation());
			}
			else if (NorthStone && BridgeSocket)
			{
				SetGuide(
					TEXT("当前目标：尚缺一枚磁石，返回南岸借旋桥前往北岛取石"),
					TEXT("将阴阳旋桥座调为阴极可接通北岛，取得北岛磁石再带回东岸"),
					TEXT("阴阳旋桥座"),
					BridgeSocket->GetActorLocation());
			}
		}
		else if (NorthStone)
		{
			if (BridgeSocket && BridgeSocket->GetActivePolarity() == ESinanPolarity::SouthYin)
			{
				SetGuide(
					TEXT("当前目标：过桥前往北侧孤岛，拾取隐藏【天然磁石】"),
					TEXT("南北向青铜桥已接通，拾取北岛磁石后再原路返回南岸磁座"),
					TEXT("北岛磁石"),
					NorthStone->GetActorLocation());
			}
			else if (BridgeSocket && BridgeSocket->IsOccupied())
			{
				SetGuide(
					TEXT("当前目标：对准【阴阳旋桥座】按 [R] 转为【阴极·S】"),
					TEXT("阴极（蓝光）令旋桥转向南北连通北侧孤岛，先取北岛磁石"),
					TEXT("阴阳旋桥座"),
					BridgeSocket->GetActorLocation());
			}
			else if (IsValid(HeldStone) && BridgeSocket)
			{
				SetGuide(
					TEXT("当前目标：按 [R] 转为【阴极·S】并置入【阴阳旋桥座】"),
					TEXT("双向旋桥：置入阴极（蓝）通北岛取宝，置入阳极（红）通东岸过关"),
					TEXT("阴阳旋桥座"),
					BridgeSocket->GetActorLocation());
			}
			else if (SouthStone)
			{
				SetGuide(
					TEXT("当前目标：拾取南岸【天然磁石】控制双向旋桥"),
					TEXT("先用阴极通往北岛拿第二枚磁石，再换阳极过桥到东岸"),
					TEXT("南岸磁石"),
					SouthStone->GetActorLocation());
			}
		}
		else
		{
			if (BridgeSocket && BridgeSocket->GetActivePolarity() != ESinanPolarity::NorthYang)
			{
				SetGuide(
					TEXT("当前目标：按 [R] 转手中磁石为【阳极·N】，与【阴阳旋桥座】按 [E] 交换"),
					TEXT("交换后旋桥立即转回东西向通往东岸，且手中仍留有一枚磁石可带过桥"),
					TEXT("阴阳旋桥座"),
					BridgeSocket->GetActorLocation());
			}
			else if (EmptyGateSocket)
			{
				SetGuide(
					FString::Printf(TEXT("当前目标：携磁石过桥前往东岸，匹配双极磁门座（%d/2）"), SatisfiedGateSockets),
					TEXT("沿西→东方向走过青铜旋桥，与东岸另一枚磁石一同配对左阳/右阴磁门座"),
					EmptyGateSocket->SocketName.ToString(),
					EmptyGateSocket->GetActorLocation());
			}
		}
		return;
	}

	// ---------------- Zone 5: 天枢定极 ----------------
	ASinanFinalAltar* Altar = Cast<ASinanFinalAltar>(UGameplayStatics::GetActorOfClass(World, ASinanFinalAltar::StaticClass()));
	if (Altar)
	{
		if (Altar->IsSolved())
		{
			SetGuide(
				TEXT("天枢定极完成！巨型司南正在指北破雾"),
				TEXT("四方磁极已归位，静待迷雾尽散迎来通关"),
				TEXT("天枢观星台"),
				Altar->GetActorLocation());
			return;
		}

		int32 Satisfied = 0;
		ASinanMagnetSocket* WrongSocket = nullptr;
		ASinanMagnetSocket* EmptySocket = nullptr;
		for (ASinanMagnetSocket* S : Altar->CardinalSockets)
		{
			if (!IsValid(S)) { continue; }
			if (S->IsSatisfied())
			{
				++Satisfied;
			}
			else if (S->IsOccupied() && !WrongSocket)
			{
				WrongSocket = S;
			}
			else if (!S->IsOccupied() && !EmptySocket)
			{
				EmptySocket = S;
			}
		}

		if (WrongSocket)
		{
			SetGuide(
				FString::Printf(TEXT("终极目标（%d/4）：校准【%s】极性"), Satisfied, *WrongSocket->SocketName.ToString()),
				FString::Printf(TEXT("对准【%s】按 [R] 翻转为【%s】即可归位"),
					*WrongSocket->SocketName.ToString(),
					*SinanMeta::GetPolarityName(WrongSocket->RequiredPolarity).ToString()),
				WrongSocket->SocketName.ToString(),
				WrongSocket->GetActorLocation());
		}
		else if (IsValid(HeldStone) && EmptySocket)
		{
			SetGuide(
				FString::Printf(TEXT("终极目标（%d/4）：归位【%s】"), Satisfied, *EmptySocket->SocketName.ToString()),
				FString::Printf(TEXT("该座需求【%s】，按 [R] 调极后走近按 [E] 置入"),
					*SinanMeta::GetPolarityName(EmptySocket->RequiredPolarity).ToString()),
				EmptySocket->SocketName.ToString(),
				EmptySocket->GetActorLocation());
		}
		else
		{
			TArray<ASinanLodestone*> LooseStones = FindLooseStones(5);
			ASinanLodestone* Nearest = nullptr;
			float BestDistSq = TNumericLimits<float>::Max();
			for (ASinanLodestone* St : LooseStones)
			{
				const float D = FVector::DistSquared(PlayerLoc, St->GetActorLocation());
				if (D < BestDistSq)
				{
					BestDistSq = D;
					Nearest = St;
				}
			}

			if (Nearest)
			{
				SetGuide(
					FString::Printf(TEXT("终极目标（%d/4）：拾取四角石台上的【天然磁石】"), Satisfied),
					TEXT("将四枚磁石按东阳·西阴·南阳·北阴归位天枢四方磁座即可破雾通关"),
					TEXT("四角天然磁石"),
					Nearest->GetActorLocation());
			}
		}
	}
}

void ASinanGameMode::SetFlowState(const ESinanFlowState NewState)
{
	FlowState = NewState;
	OnFlowStateChanged.Broadcast(FlowState);
}
