# 司南听雾 · Sinan in the Mist (UE 5.3.2 C++)

一款以中国古代四大发明——**指南针（东汉青铜司南）**为主题的 Unreal Engine 5.3.2 纯 C++ 第一人称 3D 浓雾磁场解谜游戏。

> “司南之杓，投之于地，其柢指南。” —— 东汉·王充《论衡·是应篇》

---

## 核心特性

- **真实 3D 矢量磁场系统（`USinanMagneticSubsystem`）**：实时叠加当前目标引路场、天然磁石双极（阳极·N / 阴极·S）与玄铁干扰磁矿的扰动场。
- **阻尼物理手持青铜司南（`USinanCompassComponent`）**：第一人称手持汉代青铜司南地盘与磁勺，采用二阶阻尼弹簧模拟真实回摆指极；踏入干扰磁矿范围后磁勺受噪声剧烈抖动，中和干扰后恢复定极。
- **听磁共鸣探索（`Q` / 左键）**：敲击司南释放青铜编钟共鸣脉冲，令浓雾中的引路烽火碑、天然磁石、青铜磁座与干扰磁矿短暂发光鸣响。
- **阴阳翻极连锁机关（`E` / `R`）**：支持手持或直接对准磁座按 `R` 翻转磁极（阳极·N 朱砂红 ↔ 阴极·S 玄青蓝），驱动八卦青铜旋转桥、反相磁矿屏蔽器、双极青铜磁门与终极天枢观星台。
- **四层动态游戏内引导 + 纯 C++ 中文 UMG**：左上角实时分步任务指引卡、顶部二十四山向罗盘与实时目标距离（米）、交互按键胶囊提示、磁座世界空间实时状态牌以及主菜单/暂停/通关结算界面。
- **8 件程序化精雕汉代青铜资产 + 定制贴图与编钟音效**：全套 Blender 5.3.1 脚本 1:1 cm 建模导出，配套汉代二十四山向刻度盘贴图、青石/崖壁法线贴图与 6 份编钟/雾谷氛围音效。

---

## 五境关卡流程（`L_SinanMist`）

1. **第一境 · 迷雾辨向**：熟悉手持司南与听磁共鸣，在浓雾中定位并点燃引路烽火碑开启青铜磁门。
2. **第二境 · 磁石旋桥**：拾取天然磁石并按 `R` 翻转为阳极置入「旋桥磁座」，驱动八卦青铜桥旋转 90° 跨越深渊。
3. **第三境 · 磁矿扰针**：应对玄铁干扰磁矿造成的指针狂乱抖动，将天然磁石翻转为阴极置入「反相屏蔽座」中和干扰、恢复司南定极。
4. **第四境 · 双极连环**：借助双向磁控「阴阳旋桥座」先以阴极通往北侧孤岛取回第二枚磁石，再换阳极接通东岸，完成双极磁门座配对。
5. **第五境 · 天枢定极**：步入终极「天枢观星台」，将四枚磁石按青龙（东·阳）、白虎（西·阴）、朱雀（南·阳）、玄武（北·阴）归位，巨型司南指北定极、迷雾尽散通关。

---

## 操作说明

| 按键 | 功能 |
| :--- | :--- |
| `W / A / S / D` 或 方向键 + 鼠标 | 移动与第一人称视角 |
| `Space` | 跳跃 |
| `E` | 拾取 / 置入 / 交换磁石、点燃引路烽火碑 |
| `R` | 翻转手中（或准星所指磁座内）磁石的阴阳磁极（`阳极·N ↔ 阴极·S`） |
| `Q` / 鼠标左键 | 听磁共鸣（释放磁场脉冲探测周围机关与烽火） |
| `F` / 鼠标右键 | 举起 / 放下手持司南近距离观察 |
| `G` | 重置本境所有磁石归位（防卡关） |
| `Esc` / `P` / `Tab` | 暂停与菜单 |

---

## 目录结构

```text
classWork2/
├── classWork2.uproject
├── Config/                          # 引擎、打包与 EnhancedInput 配置
├── Source/classWork2/Sinan/         # 24 个纯 C++ 核心源码文件
│   ├── Core/                        # SinanTypes, ISinanInteractable, SinanMagneticSubsystem, SinanGameMode, SinanPlayerController
│   ├── Player/                      # SinanCharacter, SinanCompassComponent
│   ├── Gameplay/                    # SinanLodestone, SinanMagnetSocket, SinanMechanisms
│   └── UI/                          # SinanHUDWidget, SinanMenuWidget, SinanWorldLabelWidget
├── Content/SinanMist/               # UE5 资产（Meshes, Materials, Textures, Audio, Maps/L_SinanMist.umap）
├── ArtAssets/                       # 原始 FBX 模型、PNG 贴图与 WAV 音效
└── Docs/                            # 设计文档、游玩指南、Blender 雕刻脚本与 UE5 关卡构建脚本
```

---

## 本地构建与运行

- **环境要求**：Unreal Engine 5.3.2、Visual Studio 2022（C++ 游戏开发工作负载）
- **运行方式**：
  1. 克隆本仓库后右键 `classWork2.uproject` → **Generate Visual Studio project files**（或直接双击 `classWork2.uproject` 按提示自动编译）。
  2. 打开编辑器后自动加载 `/Game/SinanMist/Maps/L_SinanMist`，点击 **Play** 即可试玩。
  3. 详细说明见 [`Docs/SinanMist_Guide.md`](Docs/SinanMist_Guide.md)。
