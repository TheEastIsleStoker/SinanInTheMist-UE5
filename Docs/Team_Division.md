# 《司南听雾》(Sinan in the Mist) 团队分工与工作量文档

> **项目名称**：《司南听雾》(Sinan in the Mist)  
> **主题**：中国古代四大发明 · 指南针（东汉青铜司南）  
> **技术栈**：Unreal Engine 5.3.2（纯 C++ 架构 + Enhanced Input + 纯 C++ UMG + Lumen 体积雾 + UE Editor Python 自动化构建 + Blender 5.3.1 程序化建模）  
> **GitHub 仓库**：`https://github.com/TheEastIsleStoker/SinanInTheMist-UE5`

---

## 一、成员职责总览与工作量占比

本课程为 Unreal Engine 游戏开发课程，因此**四位成员均深度参与 UE 5.3.2 引擎开发与实机集成**，按核心系统复杂度、引擎开发深度与交付工作量划分如下：

| 成员 | 角色定位 | 占比 | 核心负责领域（均含 UE5 核心交付） |
| :--- | :--- | :---: | :--- |
| **李凌雨辰** | **组长 / 主程 · 核心架构与物理系统** | **35%** | UE5 C++ 工程架构、3D 矢量磁场子系统、阻尼弹簧司南物理、第一人称角色与运行时 EnhancedInput、听磁共鸣机制、Shipping 打包与核心 Bug 排错 |
| **付金泽** | **玩法程序 · 磁场机关与动态引导** | **23%** | 全部 8 类可交互/联动磁场机关 C++ 实现、五境游戏状态机、实时动态分步引导算法与逐阶罗盘导航目标更新 |
| **何海洋** | **关卡与技术美术 · 五境地形、光照与材质** | **22%** | UE5 主关卡 `L_SinanMist` 五境地形动线与机关装配、UE Python 自动化建图管线、16 份自定义 PBR/世界坐标/动态材质、全局体积雾与平衡光照调优 |
| **贾鑫海** | **UI 程序与视听资产 · 纯 C++ UMG 与青铜资产集成** | **20%** | 全套纯 C++ 中文 UMG/Slate 界面与 3D 世界空间标牌、8 件汉代青铜模型规范建模与导入、二十四山向刻度盘/五境石碑贴图与 6 份编钟音效 UE 集成测试 |

---

## 二、各成员详细分工与交付清单

### 1. 李凌雨辰（组长 / 核心系统与磁场物理架构 — 35%）

**核心职责**：统筹整个项目的技术方案、模块接口规范、核心 C++ 底层运行机制、角色控制手感以及最终 Windows `Shipping` 打包发布与深度排错。

**具体完成的 UE5 内容与对应文件**：
1. **UE 5.3.2 C++ 工程搭建与模块配置**
   - 配置 [classWork2.uproject](file:///C:/ProgramD/UEProject/classWork2/classWork2.uproject)、[classWork2.Build.cs](file:///C:/ProgramD/UEProject/classWork2/Source/classWork2/classWork2.Build.cs)、[classWork2.Target.cs](file:///C:/ProgramD/UEProject/classWork2/Source/classWork2.Target.cs) 与 [classWork2Editor.Target.cs](file:///C:/ProgramD/UEProject/classWork2/Source/classWork2Editor.Target.cs)，接入 `EnhancedInput`、`UMG`、`Slate`、`SlateCore`、`Niagara` 模块。
   - 配置 [DefaultEngine.ini](file:///C:/ProgramD/UEProject/classWork2/Config/DefaultEngine.ini)、[DefaultInput.ini](file:///C:/ProgramD/UEProject/classWork2/Config/DefaultInput.ini)、[DefaultGame.ini](file:///C:/ProgramD/UEProject/classWork2/Config/DefaultGame.ini)（默认地图、GameMode、DX12/Lumen、Shipping Cook 列表与始终烘焙目录）。
2. **核心公共类型、交互接口与 3D 矢量磁场子系统**
   - [SinanTypes.h](file:///C:/ProgramD/UEProject/classWork2/Source/classWork2/Sinan/Core/SinanTypes.h)、[ISinanInteractable.h](file:///C:/ProgramD/UEProject/classWork2/Source/classWork2/Sinan/Core/ISinanInteractable.h)：定义磁极枚举（`NorthYang / SouthYin / Neutral`）、游戏流程状态（`MainMenu / Playing / Paused / Victory`）、磁场采样结构 `FSinanFieldSample` 及统一交互接口。
   - [SinanMagneticSubsystem.h](file:///C:/ProgramD/UEProject/classWork2/Source/classWork2/Sinan/Core/SinanMagneticSubsystem.h) / [SinanMagneticSubsystem.cpp](file:///C:/ProgramD/UEProject/classWork2/Source/classWork2/Sinan/Core/SinanMagneticSubsystem.cpp)：基于 `UWorldSubsystem` 实现实时 3D 矢量磁场叠加模型，融合当前引路目标向量、周围 550 cm 内天然磁石偶极吸斥力与玄铁干扰磁矿的径向/旋涡振荡扰动场。
3. **第一人称角色、手持司南物理与运行时输入系统**
   - [SinanCharacter.h](file:///C:/ProgramD/UEProject/classWork2/Source/classWork2/Sinan/Player/SinanCharacter.h) / [SinanCharacter.cpp](file:///C:/ProgramD/UEProject/classWork2/Source/classWork2/Sinan/Player/SinanCharacter.cpp)：实现第一人称视角、手持汉代青铜司南盘/勺运行时装配、纯代码构建的 `UInputMappingContext`（支持 `WASD`/方向键移动、鼠标视角、跳跃、交互、翻极、听磁共鸣、举起检视、本境重置、暂停）。
   - [SinanCompassComponent.h](file:///C:/ProgramD/UEProject/classWork2/Source/classWork2/Sinan/Player/SinanCompassComponent.h) / [SinanCompassComponent.cpp](file:///C:/ProgramD/UEProject/classWork2/Source/classWork2/Sinan/Player/SinanCompassComponent.cpp)：实现二阶阻尼弹簧司南磁勺转动动力学（`AngularAccel = k·Δθ - c·ω + PerlinJitter`）、射线焦点高亮追踪、单手磁石浮空跟随、对准磁座直接按 `R` 翻极以及 `Q` 键 3200 cm 范围「听磁共鸣」脉冲广播。
   - [SinanPlayerController.h](file:///C:/ProgramD/UEProject/classWork2/Source/classWork2/Sinan/Core/SinanPlayerController.h) / [SinanPlayerController.cpp](file:///C:/ProgramD/UEProject/classWork2/Source/classWork2/Sinan/Core/SinanPlayerController.cpp)：管理 HUD/Menu 生命周期、输入模式切换（`GameOnly` ↔ `GameAndUI`）与视口焦点控制。
4. **疑难问题排错与最终发布打包**
   - 定位并修复 `ASinanPlayerController` 禁用 Tick 导致输入失效、`EnhancedInput` 在 `PawnClientRestart` 阶段静默丢弃映射上下文、主菜单可见性同步等底层问题；完成 `RunUAT BuildCookRun` Windows `Shipping` 独立可执行程序打包与 GitHub 版本管理。

---

### 2. 付金泽（玩法程序 · 磁场机关与动态引导 — 23%）

**核心职责**：负责游戏中所有解谜核心 Actor 的 C++ 行为实现、机关之间的委托联动逻辑，以及五境全局流程管理与实时动态任务指引算法。

**具体完成的 UE5 内容与对应文件**：
1. **可搬运天然磁石系统**
   - [SinanLodestone.h](file:///C:/ProgramD/UEProject/classWork2/Source/classWork2/Sinan/Gameplay/SinanLodestone.h) / [SinanLodestone.cpp](file:///C:/ProgramD/UEProject/classWork2/Source/classWork2/Sinan/Gameplay/SinanLodestone.cpp)：实现磁石拾取/放置/重置归位（`ResetToHome()`）、按 `R` 触发 180° 平滑翻转动画、动态驱动材质实例参数 `PolarityColor` 与极性点光源变色、手持碰撞防遮挡处理及向磁场子系统的注册/注销。
2. **青铜磁座交互核心**
   - [SinanMagnetSocket.h](file:///C:/ProgramD/UEProject/classWork2/Source/classWork2/Sinan/Gameplay/SinanMagnetSocket.h) / [SinanMagnetSocket.cpp](file:///C:/ProgramD/UEProject/classWork2/Source/classWork2/Sinan/Gameplay/SinanMagnetSocket.cpp)：实现空座置入、空手取出、手持无缝交换、原位按 `R` 翻极、缓动吸附动画、极性匹配校验（支持单极与双向中立磁控）及 `OnSocketPolarityChanged` 动态多播委托。
3. **六大场景联动机关实现**
   - [SinanMechanisms.h](file:///C:/ProgramD/UEProject/classWork2/Source/classWork2/Sinan/Gameplay/SinanMechanisms.h) / [SinanMechanisms.cpp](file:///C:/ProgramD/UEProject/classWork2/Source/classWork2/Sinan/Gameplay/SinanMechanisms.cpp)：
     - `ASinanRotBridge`：八卦青铜旋转桥，监听控制磁座极性切换并平滑插值旋转至 `NeutralYaw / YangYaw / YinYaw`；
     - `ASinanMagnetGate`：双扇青铜磁引门，支持多磁座 + 烽火碑复合解锁条件和平滑双开动画；
     - `ASinanInterferenceOre`：玄铁干扰磁矿，持续发射强扰动磁场，当关联屏蔽磁座满足阴极要求时即时中和并弹出全屏提示；
     - `ASinanMistBeacon`：引路烽火碑，点燃后激活金色光柱、播放编钟音效并推进关卡引导，支持听磁脉冲远程闪耀回响；
     - `ASinanFinalAltar`：天枢观星巨型司南总坛，监听东/西/南/北四方磁座，全部匹配后巨型磁勺停止狂转并定极指北触发通关；
     - `ASinanZoneVolume`：境域切换触发器与深渊坠落安全重生区。
4. **五境流程状态机与动态任务引导**
   - [SinanGameMode.h](file:///C:/ProgramD/UEProject/classWork2/Source/classWork2/Sinan/Core/SinanGameMode.h) / [SinanGameMode.cpp](file:///C:/ProgramD/UEProject/classWork2/Source/classWork2/Sinan/Core/SinanGameMode.cpp)：实现主菜单/游玩/暂停/通关流转、通关散雾效果、`G` 键本境磁石防卡关重置，以及 `UpdateDynamicGuidance()` 实时检测五境机关状态并动态更新当前目标文案、提示与司南逐阶引导坐标。

---

### 3. 何海洋（关卡与技术美术 · 五境地形、光照与材质 — 22%）

**核心职责**：负责 UE5 五境迷雾山谷的关卡空间与谜题动线搭建、UE Editor Python 自动化建图与资产管线、全部 16 份自定义材质的节点搭建，以及全场景体积雾、曝光与光照均衡调优。

**具体完成的 UE5 内容与对应文件**：
1. **五境迷雾山谷主关卡设计与装配**
   - [L_SinanMist.umap](file:///C:/ProgramD/UEProject/classWork2/Content/SinanMist/Maps/L_SinanMist.umap)：构建全长 131 米、包含 5 个递进境域的完整 3D 雾谷关卡（第一境·迷雾辨向、第二境·磁石旋桥、第三境·磁矿扰针、第四境·双极连环、第五境·天枢定极），精准校准旋桥跨度重叠（避免卡脚）、双门尺寸、各境出生点与重生体积、五境石碑与沿路引导石灯。
2. **UE5 Editor Python 自动化导入与建图脚本**
   - [ue_build_sinan_5zones.py](file:///C:/ProgramD/UEProject/classWork2/Docs/ue_build_sinan_5zones.py)：编写全自动资产导入管线（8 件 FBX 1:1 cm 尺寸导入、法线贴图 `TC_NORMALMAP` 配置、Walkable/高精度网格 `CTF_USE_COMPLEX_AS_SIMPLE` 复杂碰撞设置、BGM 循环设置），实现可一键重建、可复现的关卡装配与机关引用绑定。
3. **16 份自定义材质图搭建**
   - `Content/SinanMist/Materials/`：使用 `MaterialEditingLibrary` 构建青铜/暗铜/鎏金/玄铁等 PBR 材质、世界坐标无缝平铺的谷底青石与崖壁法线材质（`M_Sinan_ValleyFloor`、`M_Sinan_CliffRock`）、带发光掩码的汉代二十四山向刻度盘材质（`M_Sinan_Dial`）、受 C++ 动态驱动的磁石核心变色材质（`M_Sinan_LodestoneCore`）、半透明金色烽火光柱材质（`M_Sinan_LightPillar`）及 5 份境域石碑材质。
4. **全局光照、体积雾与后期曝光均衡优化**
   - 调优 `Moon_DirectionalLight`、`Mist_SkyLight` 环境补光、`Sinan_VolumetricMist` 体积雾密度与散射分布、`PP_SinanMistAtmosphere` 固定曝光区间与 Bloom 参数；协同将全场景交互点光源切换为平滑非平方反比衰减并补充沿路石灯，彻底解决“局部过曝、暗部死黑”问题。

---

### 4. 贾鑫海（UI 程序与视听资产 · 纯 C++ UMG 与青铜资产集成 — 20%）

**核心职责**：负责游戏全部纯 C++ 自建中文 UMG/Slate 界面与 3D 空间标牌开发，主导 8 件汉代青铜 3D 模型的 1:1 规范化雕刻导出、定制贴图与编钟音效制作，并完成全量视听资产在 UE5 中的集成与试玩验收。

**具体完成的 UE5 内容与对应文件**：
1. **探索态 HUD 与四层引导界面（纯 C++ UMG）**
   - [SinanHUDWidget.h](file:///C:/ProgramD/UEProject/classWork2/Source/classWork2/Sinan/UI/SinanHUDWidget.h) / [SinanHUDWidget.cpp](file:///C:/ProgramD/UEProject/classWork2/Source/classWork2/Sinan/UI/SinanHUDWidget.cpp)：纯代码构建完整 `WidgetTree`，包含顶部二十四山向罗盘条（动态旋转金色箭头、目标名称与实时距离米数、磁场平稳/强磁干扰双色状态栏、听磁共鸣冷却条）、左上角境域名称 + 手持磁石极性卡 + 动态换行实时目标指引卡、中心动态准星、中下部 `[E]/[R]` 交互提示胶囊、顶部 Toast 横幅与左下角快捷键速查栏。
2. **主菜单、暂停与通关结算界面（纯 C++ UMG）**
   - [SinanMenuWidget.h](file:///C:/ProgramD/UEProject/classWork2/Source/classWork2/Sinan/UI/SinanMenuWidget.h) / [SinanMenuWidget.cpp](file:///C:/ProgramD/UEProject/classWork2/Source/classWork2/Sinan/UI/SinanMenuWidget.cpp)：实现主菜单（含三步玩法速览与「踏入迷雾」入口）、半透明暂停菜单（继续探索/重置本境/重新开始/退出）及通关结算页（精确显示通关用时与《论衡·是应篇》司南典故致敬）。
3. **3D 世界空间磁座状态牌**
   - [SinanWorldLabelWidget.h](file:///C:/ProgramD/UEProject/classWork2/Source/classWork2/Sinan/UI/SinanWorldLabelWidget.h) / [SinanWorldLabelWidget.cpp](file:///C:/ProgramD/UEProject/classWork2/Source/classWork2/Sinan/UI/SinanWorldLabelWidget.cpp)：实现挂载于 `ASinanMagnetSocket` 的具体 `UUserWidget` 子类，随玩家视角广告牌旋转并按当前匹配状态变色显示磁座名称、极性需求与导通状态。
4. **汉代青铜 3D 模型、定制贴图与编钟音效管线集成**
   - 统筹并验收 8 件汉代青铜资产（[Docs/SculptScripts/](file:///C:/ProgramD/UEProject/classWork2/Docs/SculptScripts/) → `ArtAssets/FBX/` → `Content/SinanMist/Meshes/`：`SM_SinanPlate`、`SM_SinanSpoon`、`SM_Lodestone`、`SM_MagnetSocket`、`SM_RotBridge`、`SM_BronzeGate`、`SM_MistBeacon`、`SM_CelestialAltar`）。
   - 制作并集成 11 张贴图（汉代二十四山向刻度盘漫反射/发光掩码、青石/崖壁法线、五境导引石碑贴图）与 6 份青铜编钟/雾谷氛围 WAV 音效，完成五境全流程通关试玩验收与 [SinanMist_Guide.md](file:///C:/ProgramD/UEProject/classWork2/Docs/SinanMist_Guide.md) 游玩文档撰写。

---

## 三、协作流程与版本交付节点

| 阶段 | 主要协作内容 | 牵头与协同 |
| :--- | :--- | :--- |
| **阶段一：架构立项与接口冻结** | 确立“纯指南针（汉代司南）”单发明聚焦方案，冻结 `ISinanInteractable`、磁场采样与机关事件接口 | 李凌雨辰牵头，全员评审 |
| **阶段二：C++ 系统与机关并行开发** | 核心磁场/司南物理/输入（李）与六大机关/流程引导（付）、UMG 界面（贾）并行开发并编译通过 | 李凌雨辰、付金泽、贾鑫海 |
| **阶段三：资产生产与五境自动化建图** | 8 件青铜模型 + 11 张贴图 + 6 份编钟音效导入（贾），五境地形、16 份材质与光照管线装配（何） | 何海洋、贾鑫海 |
| **阶段四：全流程排错、体验打磨与发布** | 修复控制器输入 Tick / EnhancedInput 时序 / 门框碰撞等 Bug，重调全场景平衡光照与四层动态指引，完成 Shipping 打包与 GitHub 推送 | 李凌雨辰统筹，全员联调验收 |
