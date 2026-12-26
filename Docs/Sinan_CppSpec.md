# 《司南听雾》(Sinan in the Mist) UE 5.3.2 C++ Architecture Spec

- **Project**: `C:\ProgramD\UEProject\classWork2`
- **Module / API**: `classWork2` (`CLASSWORK2_API`)
- **Modules enabled**: `Core`, `CoreUObject`, `Engine`, `InputCore`, `EnhancedInput`, `UMG`, `Slate`, `SlateCore`, `Niagara`
- **Source Root**: `Source/classWork2/Sinan/`

## Mandatory UE 5.3.2 C++ Rules
1. Every `UObject*`/`AActor*`/`UActorComponent*`/`UUserWidget*`/`UInputAction*`/`UInputMappingContext*`/`UMaterialInstanceDynamic*` member MUST be `UPROPERTY()` with `TObjectPtr<T>`.
2. Always include explicit headers (`Engine/World.h`, `Engine/StaticMesh.h`, `GameFramework/PlayerController.h`, `TimerManager.h`, `NiagaraFunctionLibrary.h`, `NiagaraSystem.h`, `Kismet/GameplayStatics.h`, etc.) — never rely on transitive includes.
3. All `.h`/`.cpp` saved as UTF-8 without BOM. Chinese UI strings use `FText::FromString(TEXT("..."))` and `FCoreStyle::GetDefaultFontStyle("Bold"/"Regular", Size)`.
4. Every world-space label uses concrete non-abstract `USinanWorldLabelWidget` (never instantiate abstract `UUserWidget`).
5. All `EditAnywhere, BlueprintReadWrite` (NOT `EditInstanceOnly`) on actor reference arrays/pointers so UE Python editor scripts can wire `LinkedSockets`/`LinkedMechanisms`/`RequiredSockets` cleanly!
6. Provide `/Engine/BasicShapes/Cube.Cube` or `Cylinder.Cylinder` fallback meshes in constructors so everything works even before custom FBXs are assigned.

---

## Batch A: `Core/`, `Player/`, `UI/`

### 1. `Core/SinanTypes.h`
- `UENUM(BlueprintType) enum class ESinanPolarity : uint8 { Neutral, NorthYang, SouthYin };`
- `UENUM(BlueprintType) enum class ESinanFlowState : uint8 { MainMenu, Playing, Paused, Victory };`
- `USTRUCT(BlueprintType) struct FSinanFieldSample`:
  - `FVector Direction = FVector::ForwardVector;` (horizontal normalized vector the bronze spoon points toward)
  - `float InterferenceLevel = 0.0f;` (`0..1`, how strongly disrupted by nearby interference ore)
  - `float NearestBeaconDist = 0.0f;`
- Inline helper namespace `SinanMeta`:
  - `GetPolarityName(ESinanPolarity)` -> `中性`, `阳极 · N`, `阴极 · S`
  - `GetPolarityShort(ESinanPolarity)` -> `空`, `阳`, `阴`
  - `GetPolarityColor(ESinanPolarity)` -> Neutral parchment `(0.86,0.82,0.74)`, NorthYang vermilion-gold `(0.92,0.32,0.18)`, SouthYin jade-cyan `(0.18,0.78,0.72)`
  - `GetOppositePolarity(ESinanPolarity)` -> flips `NorthYang <-> SouthYin`
  - `GetZoneTitle(int32 ZoneIndex)`:
    - 1: `第一境 · 迷雾辨向`
    - 2: `第二境 · 磁石旋桥`
    - 3: `第三境 · 磁矿扰针`
    - 4: `第四境 · 双极连环`
    - 5: `第五境 · 天枢定极`

### 2. `Core/ISinanInteractable.h`
- `UINTERFACE(MinimalAPI, Blueprintable) class USinanInteractable : public UInterface`
- `class CLASSWORK2_API ISinanInteractable`:
  - `CanInteract(AActor* Interactor) const`
  - `GetInteractPrompt(AActor* Interactor) const`
  - `OnInteract(AActor* Interactor)`
  - `SetHighlighted(bool bHighlight)`
  All `BlueprintNativeEvent, BlueprintCallable`.

### 3. `Core/SinanMagneticSubsystem.h/.cpp`
- `UCLASS() class CLASSWORK2_API USinanMagneticSubsystem : public UWorldSubsystem`
- Tracks registered `TArray<TWeakObjectPtr<AActor>> InterferenceSources`, `TArray<TWeakObjectPtr<AActor>> LodestoneSources`, and `FVector GuidingTargetLocation` + `bool bHasGuidingTarget` + `float GlobalInterferenceScale`.
- `void RegisterInterference(ASinanInterferenceOre* Ore)` / `UnregisterInterference(ASinanInterferenceOre* Ore)`
- `void RegisterLodestone(ASinanLodestone* Stone)` / `UnregisterLodestone(ASinanLodestone* Stone)`
- `void SetGuidingTarget(const FVector& WorldLocation)`
- `FSinanFieldSample SampleFieldAt(const FVector& WorldPos, const AActor* IgnoreActor = nullptr) const`:
  - Base vector points horizontally from `WorldPos` toward `GuidingTargetLocation` (or `+X` if none) with strength `1.0f`.
  - Nearby loose/slotted `ASinanLodestone` within `550 cm` (excluding `IgnoreActor` and held stones) gently pull/push the needle (`strength = 0.7f * falloff`).
  - Active (non-neutralized) `ASinanInterferenceOre` within its `InterferenceRadius` (default `1200 cm`) injects strong swirling/deflecting horizontal magnetic vector (using `World->GetTimeSeconds()` oscillation + radial pull) and raises `InterferenceLevel` up to `1.0f`!
  - Returns normalized `Direction`, `InterferenceLevel`, and `NearestBeaconDist`.

### 4. `Core/SinanGameMode.h/.cpp` & `Core/SinanPlayerController.h/.cpp`
- `ASinanGameMode : public AGameModeBase`:
  - Defaults `DefaultPawnClass = ASinanCharacter::StaticClass()`, `PlayerControllerClass = ASinanPlayerController::StaticClass()`.
  - Tracks `ESinanFlowState FlowState` (starts `MainMenu` if `bStartInMainMenu`), `int32 CurrentZoneIndex = 1`, `float ElapsedPlaySeconds`, `FTransform InitialStartTransform`, `FTransform CurrentRespawnTransform`, `bool bHasRespawnTransform`.
  - Methods: `StartGame()`, `TogglePause()`, `RestartGame()`, `TriggerVictory()`, `SetCurrentZone(int32 NewZone, const FTransform& RespawnTransform)`, `ResetCurrentZoneLodestones()` (resets held lodestone AND all lodestones in `CurrentZoneIndex`), `RespawnPlayer()`, `BroadcastToast(const FText&)`, `AdvanceGuideToZone(int32 NextZoneIndex)` (finds unlit `ASinanMistBeacon` or `ASinanFinalAltar` and updates `USinanMagneticSubsystem::SetGuidingTarget`!).
  - On `TriggerVictory()`: finds `AExponentialHeightFog` in world and smoothly lowers fog density (or clears it to `0.004f`) so the entire misty valley opens up gloriously!
  - Delegates: `OnFlowStateChanged(ESinanFlowState)`, `OnZoneChanged(int32)`, `OnToastMessage(const FText&)`.
- `ASinanPlayerController : public APlayerController`:
  - Creates & owns `USinanHUDWidget` + `USinanMenuWidget` (with `TSubclassOf` defaults).
  - Applies visibility BEFORE `SetInputMode` and `SetPause(!bPlaying)`.
  - Rebinds HUD on `OnPossess` cleanly.

### 5. `Player/SinanCompassComponent.h/.cpp` & `Player/SinanCharacter.h/.cpp`
- `USinanCompassComponent : public UActorComponent`:
  - Handles:
    1. Camera `LineTraceSingleByChannel` (`TraceDistance = 380.f`) for `ISinanInteractable` highlighting & prompts;
    2. Holding an `ASinanLodestone* HeldStone` (smoothly interpolated to character's `StoneHoldPoint` with subtle float bob);
    3. **Flipping held Lodestone polarity (`TryFlipHeldPolarity()` on `R`)** with chime & HUD update;
    4. **Live Han Sinan bronze spoon physics**: every tick samples `USinanMagneticSubsystem::SampleFieldAt(OwnerLoc, HeldStone)`, computes target spoon yaw relative to the held `SinanPlateMesh`, and integrates a damped spring (`SpoonYaw`, `SpoonAngularVel`, `Stiffness = 38.f`, `Damping = 6.2f`, plus subtle jitter when `InterferenceLevel > 0.25f`) to rotate `SinanSpoonMesh` realistically!
    5. **Magnetic Pulse (`TryEmitMagneticPulse()` on `Q`/`LMB`, cooldown `3.5s`)**: plays bronze chime sound, spawns Niagara pulse VFX if set, pings nearby `ASinanMistBeacon` / `ASinanMagnetSocket` / `ASinanInterferenceOre` / `ASinanLodestone` within `2600 cm` to briefly flash glow & chime, and broadcasts `OnPulseTriggered(float Cooldown)` + compass heading/interference telemetry to HUD!
    6. **Inspect Sinan (`SetInspectingSinan(bool)` on `F`/`RMB`)**: smoothly lerps the held `SinanPivot` closer to center-screen so player can clearly admire the carved 24-mountain Han bronze dial and spinning spoon!
  - Delegates: `OnPromptChanged(FText)`, `OnHeldStoneChanged(ASinanLodestone*)`, `OnFocusChanged(bool)`, `OnCompassTelemetry(float HeadingDegrees, float TargetRelativeAngle, float InterferenceLevel, float PulseCooldownAlpha)`.
- `ASinanCharacter : public ACharacter`:
  - `UCameraComponent* FirstPersonCamera` at `(0, 0, 64)`.
  - `USceneComponent* SinanPivot` attached to camera (rest at `(48, -22, -22)`, inspect at `(36, 0, -11)`).
  - `UStaticMeshComponent* SinanPlateMesh` (attached to `SinanPivot`, `NoCollision`, default fallback cube `(0.22, 0.22, 0.03)`).
  - `UStaticMeshComponent* SinanSpoonMesh` (attached to `SinanPlateMesh`, at `(0, 0, 3.0)`, `NoCollision`, default fallback cube `(0.14, 0.04, 0.02)`).
  - `USceneComponent* StoneHoldPoint` attached to camera at `(58, 25, -18)`.
  - `USinanCompassComponent* CompassComponent`.
  - Runtime zero-asset Enhanced Input (`EnsureRuntimeInputAssets` + `PawnClientRestart`):
    - `W/A/S/D` Move, `Mouse2D` Look (Negate Y), `SpaceBar` Jump, `E` Interact, `R` Flip Polarity, `Q` & `LeftMouseButton` Magnetic Pulse, `F` & `RightMouseButton` Inspect Sinan (Hold/Toggle), `G` Reset Zone Lodestones, `P`/`Tab`/`Escape` Pause (`bTriggerWhenPaused = true`).

### 6. `UI/SinanWorldLabelWidget.h/.cpp`, `UI/SinanHUDWidget.h/.cpp`, `UI/SinanMenuWidget.h/.cpp`
- Concrete `USinanWorldLabelWidget` (non-abstract `UUserWidget`) for world-space bronze pedestal labels.
- `USinanHUDWidget`:
  - Aesthetic: deep misty indigo-charcoal (`#0D141B` @ 82%), bronze gold (`#CFA355`), patina jade (`#2EC4B6`), cinnabar (`#DF4A30`), parchment (`#F2ECE0`).
  - Top-center **Compass & Magnetic Telemetry Bar**: displays cardinal direction + arrow toward Sinan bearing (`北 N / 东 E / 南 S / 西 W`) AND live status (`磁场平稳 · 司南定极` in jade-gold vs `⚠ 检测到强磁干扰！` in cinnabar when `InterferenceLevel > 0.35`).
  - Top-left: Zone title (`第一境 · 迷雾辨向` .. `第五境 · 天枢定极`) + Held Lodestone Polarity Card (`手持磁石：【阳极 · N】 按 [R] 翻转` or `手持司南 · 空手`).
  - Center dot crosshair (changes color on interactable focus) + Center-bottom interaction prompt pill.
  - Top-below-compass Toast banner (2.6s auto-hide timer, cleaned in `NativeDestruct`).
  - Bottom-left subtle controls hint (`[WASD] 移动  [E] 拾取/置入  [R] 翻转磁极  [Q/左键] 听磁共鸣  [F/右键] 举起司南  [G] 重置本境  [Esc/P] 菜单`).
- `USinanMenuWidget`:
  - `MainMenu`: Title `司  南  ·  听  雾`, subtitle `东汉指南针意象 · 3D 浓雾磁场解谜`, concise gameplay intro, `踏入迷雾` / `退出游戏`.
  - `Paused`: `继续探索`, `重置本境磁石 (G)`, `重新开始`, `退出游戏`.
  - `Victory`: `天 枢 定 极  ·  迷 雾 尽 散`, elapsed time (`通关耗时：XX 分 XX 秒`), Wang Chong *Lunheng* tribute (`“司南之杓，投之于地，其柢指南。” —— 东汉·王充《论衡·是应篇》\n\n辨方位、破迷雾、通山海，千年磁脉至今长明。`), `再探秘境` / `退出游戏`.

---

## Batch B: `Gameplay/`

### 7. `Gameplay/SinanLodestone.h/.cpp`
- Implements `ISinanInteractable`.
- `UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UStaticMeshComponent> StoneMesh;`
- `UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UPointLightComponent> GlowLight;` (casts soft cinnabar or jade-cyan glow through the mist!)
- `UPROPERTY(EditAnywhere, BlueprintReadWrite) ESinanPolarity Polarity = ESinanPolarity::NorthYang;`
- `UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 ZoneIndex = 1;`
- `UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<USoundBase> PickupSound;`
- `UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<USoundBase> FlipSound;`
- Registers/unregisters with `USinanMagneticSubsystem` in `BeginPlay`/`EndPlay`.
- `FlipPolarity()`: toggles `NorthYang <-> SouthYin`, plays `FlipSound`, updates `GlowLight` color & dynamic material `PolarityColor` on all material slots, triggers a crisp `0.22s` 180-degree flip spin animation in `Tick`!
- `PulsePing()`: briefly boosts `GlowLight` intensity for `1.8s` when hit by player's `Q` Magnetic Pulse!
- `ResetToHome()`: cleanly detaches from socket or player hand, restores `InitialPolarity` and `HomeTransform`.

### 8. `Gameplay/SinanMagnetSocket.h/.cpp`
- Implements `ISinanInteractable`.
- `DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSinanOnSocketPolarityChanged, ASinanMagnetSocket*, Socket, ESinanPolarity, ActivePolarity);`
- Components: `UStaticMeshComponent* SocketMesh`, `USceneComponent* StoneSnapPoint`, `UWidgetComponent* LabelWidgetComp` (uses `USinanWorldLabelWidget`), `UPointLightComponent* SocketLight`.
- Properties (ALL `EditAnywhere, BlueprintReadWrite`):
  - `FText SocketName` (e.g. `旋桥磁座`, `反相屏蔽座`, `东青龙磁座`)
  - `ESinanPolarity RequiredPolarity = ESinanPolarity::Neutral;` (`Neutral` = accepts either polarity, useful for dual-direction bridges! Specific polarity = still allows placing either polarity OR shows clear mismatch feedback while only activating gates on match — let's allow placing EITHER polarity on ANY socket so players can experiment with `R`, and sockets clearly display `需求：【阳极·N】` or `双向磁控：【阳/阴】` and show whether matched!)
  - `TObjectPtr<UNiagaraSystem> PlaceVFX;`
  - `TObjectPtr<USoundBase> PlaceSound;`
  - `TObjectPtr<USoundBase> RemoveSound;`
- Interaction: Empty+Holding -> place (with 0.16s snap-down animation); Occupied+Empty -> pick up; Occupied+Holding -> seamless swap!
- Broadcasts `OnSocketPolarityChanged(this, ActivePolarity)` whenever a stone is placed, removed, or flipped.
- `PulsePing()` briefly flares `SocketLight`.

### 9. `Gameplay/SinanMechanisms.h/.cpp`
All concrete magnetic mechanisms in one clean pair of files:
- **`ASinanRotBridge : public AActor`** (八卦青铜旋转桥):
  - `USceneComponent* RootScene`, `USceneComponent* BridgePivot`, `UStaticMeshComponent* BridgeMesh` (attached to `BridgePivot`).
  - `UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<ASinanMagnetSocket> ControlSocket;`
  - `UPROPERTY(EditAnywhere, BlueprintReadWrite) float NeutralYaw = 0.0f;`
  - `UPROPERTY(EditAnywhere, BlueprintReadWrite) float YangYaw = 90.0f;` (when socket has `NorthYang`)
  - `UPROPERTY(EditAnywhere, BlueprintReadWrite) float YinYaw = -90.0f;` (when socket has `SouthYin`)
  - `UPROPERTY(EditAnywhere, BlueprintReadWrite) float RotationSpeedDegPerSec = 52.0f;`
  - `UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<USoundBase> RotateSound;`
  - Subscribes via `AddUniqueDynamic` to `ControlSocket->OnSocketPolarityChanged` in `BeginPlay`, smoothly rotates `BridgePivot` yaw toward target angle!
- **`ASinanMagnetGate : public AActor`** (双扇青铜磁引门):
  - `USceneComponent* RootScene`, `UStaticMeshComponent* LeftDoorMesh`, `UStaticMeshComponent* RightDoorMesh`, `UStaticMeshComponent* FrameMesh`.
  - `UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<TObjectPtr<ASinanMagnetSocket>> RequiredSockets;`
  - `UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<ASinanMistBeacon> RequiredBeacon;` (optional: Zone 1 gate opens when Zone 1 beacon is lit!)
  - `UPROPERTY(EditAnywhere, BlueprintReadWrite) float DoorSlideDistance = 175.0f;`
  - `UPROPERTY(EditAnywhere, BlueprintReadWrite) float OpenDuration = 1.2f;`
  - `UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<USoundBase> OpenSound;`
  - Opens smoothly (sliding LeftDoor `-Y` and RightDoor `+Y`) when ALL `RequiredSockets` match their `RequiredPolarity` (and `RequiredBeacon`, if set, is lit)!
- **`ASinanInterferenceOre : public AActor`** (玄铁干扰磁矿):
  - `UStaticMeshComponent* OreMesh`, `UPointLightComponent* OreLight`.
  - `UPROPERTY(EditAnywhere, BlueprintReadWrite) float InterferenceRadius = 1400.0f;`
  - `UPROPERTY(EditAnywhere, BlueprintReadWrite) float InterferenceStrength = 2.6f;`
  - `UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<ASinanMagnetSocket> NeutralizeSocket;` (when this socket holds its `RequiredPolarity`, `bIsNeutralized = true`, ore light shifts from violent purple-red to calm dim jade, interference stops, and toast `"干扰磁矿已被反相中和，司南恢复定极！"` fires!).
  - Registers/unregisters with `USinanMagneticSubsystem`.
- **`ASinanMistBeacon : public AActor, public ISinanInteractable`** (引路烽火碑):
  - `UStaticMeshComponent* BeaconMesh`, `UPointLightComponent* BeaconLight`, `UStaticMeshComponent* LightPillarMesh` (vertical translucent golden beam visible through fog once lit!).
  - `UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 ZoneIndex = 1;`
  - `UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bCanManualIgnite = true;`
  - `UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UNiagaraSystem> IgniteVFX;`
  - `UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<USoundBase> IgniteSound;`
  - `UPROPERTY(BlueprintAssignable) FSinanOnBeaconLit OnBeaconLit;`
  - Pressing `E` (or calling `IgniteBeacon()`) lights the beacon, activates `BeaconLight` + `LightPillarMesh`, spawns VFX/chime, notifies `ASinanGameMode::AdvanceGuideToZone(ZoneIndex + 1)`, and broadcasts `OnBeaconLit`.
  - `PulsePing()` briefly flashes `BeaconLight` + plays distant chime so players can locate it through thick fog with `Q`!
- **`ASinanFinalAltar : public AActor`** (天枢观星巨型司南总坛):
  - `UStaticMeshComponent* AltarBaseMesh`, `UStaticMeshComponent* GiantSpoonMesh`, `UPointLightComponent* AltarLight`.
  - `UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<TObjectPtr<ASinanMagnetSocket>> CardinalSockets;` (4 sockets: East Yang, West Yin, South Yang, North Yin).
  - `UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<UNiagaraSystem> VictoryVFX;`
  - `UPROPERTY(EditAnywhere, BlueprintReadWrite) TObjectPtr<USoundBase> VictorySound;`
  - Watches all `CardinalSockets`; spins `GiantSpoonMesh` wildly until all 4 match their required polarities -> snaps `GiantSpoonMesh` majestically to True North, bursts golden light & chime, and triggers `ASinanGameMode::TriggerVictory()`!
- **`ASinanZoneVolume : public AActor`**:
  - `UBoxComponent* VolumeBox`, `USceneComponent* RespawnPoint`, `int32 ZoneIndex = 1`, `bool bIsKillZone = false`.
  - On overlap: KillZone resets lodestones & respawns player; normal Zone updates `ASinanGameMode::SetCurrentZone`.
