# 《司南听雾》(Sinan in the Mist) — 项目与游玩指南

> **主题**：中国古代四大发明 · **指南针（汉代青铜司南）**  
> **引擎**：Unreal Engine 5.3.2（纯 C++ 核心框架 + 程序化汉代青铜雕刻资产 + 自建中文 UMG UI）  
> **项目路径**：`C:\ProgramD\UEProject\classWork2`  
> **可执行文件**：`C:\ProgramD\UEProject\classWork2\Build\Windows\classWork2.exe`

---

## 一、核心玩法与亮点

1. **真实三维矢量磁场系统（`USinanMagneticSubsystem`）**
   - 场景中的引路烽火碑、可搬运天然磁石（阳极·N / 阴极·S）与玄铁干扰磁矿实时叠加为 3D 磁场矢量。
   - 手持青铜司南（`SM_SinanPlate` + `SM_SinanSpoon`）通过二阶阻尼弹簧物理实时旋转指极，进入干扰区后磁勺会受 Perlin 噪声扰动剧烈抖动，需要反相屏蔽才能恢复定极。
2. **「听磁共鸣」迷雾探索（`Q` / 鼠标左键）**
   - 浓厚体积雾遮蔽远景，玩家敲击司南释放磁脉共鸣：触发青铜编钟混响，并让周围 3200 cm 内的烽火碑、磁座、磁石与干扰磁矿短暂发光鸣响，以“观针 + 听音”双维度辨向。
3. **阴阳翻极与连锁机关（`E` / `R`）**
   - 手持磁石或准星对准已置入磁石的磁座时，按 `R` 可实时翻转磁极（阳极·N 朱砂红 ↔ 阴极·S 玄青蓝），驱动八卦旋转桥、反相磁矿屏蔽器、双极磁门与终极天枢观星坛。

---

## 二、操作按键

| 按键 | 功能 |
| :--- | :--- |
| `W / A / S / D` + 鼠标 | 第一人称移动与视角控制 |
| `Space` | 跳跃 |
| `E` | 拾取 / 置入 / 交换磁石、点燃引路烽火碑 |
| `R` | 翻转手中（或所指磁座内）磁石的阴阳磁极（`阳极·N ↔ 阴极·S`） |
| `Q` / 鼠标左键 | 听磁共鸣（释放磁场脉冲，令迷雾中的烽火与磁座发光鸣响） |
| `F` / 鼠标右键 | 举起 / 放下手持司南，近距离观察二十四山向刻度盘与磁勺指极 |
| `G` | 重置当前境域的所有磁石归位（防卡关） |
| `Esc` / `P` / `Tab` | 打开暂停与操作说明菜单 |

---

## 三、五境迷雾关卡流程（`L_SinanMist`）

1. **第一境 · 迷雾辨向**：熟悉体积雾与手持司南阻尼指向，按 `Q` 听磁共鸣定位并点燃第一座引路烽火碑，开启青铜磁门。
2. **第二境 · 磁石旋桥**：拾取深渊旁的天然磁石，按 `R` 翻转为阳极置入「旋桥磁座」，驱动八卦青铜桥旋转 90° 跨越深渊，点燃第二座烽火碑。
3. **第三境 · 磁矿扰针**：踏入玄铁干扰磁矿辐射区，司南指针狂乱抖动；寻得天然磁石并翻转为阴极置入「反相屏蔽座」，中和磁场干扰、恢复司南定极并开启通往第四境的磁门。
4. **第四境 · 双极连环**：利用双向磁控「阴阳旋桥座」——先置入阴极将桥转向北侧孤岛取回隐藏磁石，再翻转为阳极切回东西通途，携双磁石分别匹配左阳/右阴双磁座并点燃烽火碑开启重门。
5. **第五境 · 天枢定极**：步入终极「天枢观星台」，将四方磁石按青龙（东·阳）、白虎（西·阴）、朱雀（南·阳）、玄武（北·阴）归位。巨型司南磁勺定极指北、浓雾尽散，通关结算！

---

## 四、项目结构一览

- **C++ 核心代码（24 文件）**：`Source/classWork2/Sinan/`
  - `Core/`：`SinanTypes.h`、`ISinanInteractable.h`、`SinanMagneticSubsystem.*`、`SinanGameMode.*`、`SinanPlayerController.*`
  - `Player/`：`SinanCharacter.*`、`SinanCompassComponent.*`
  - `Gameplay/`：`SinanLodestone.*`、`SinanMagnetSocket.*`、`SinanMechanisms.*`
  - `UI/`：`SinanWorldLabelWidget.*`、`SinanHUDWidget.*`、`SinanMenuWidget.*`
- **高精度汉代青铜资产（8 件 FBX，Blender 5.3.1 程序化雕刻，1:1 cm 导出）**：`Content/SinanMist/Meshes/`
  - `SM_SinanPlate`、`SM_SinanSpoon`、`SM_Lodestone`、`SM_MagnetSocket`、`SM_RotBridge`、`SM_BronzeGate`、`SM_MistBeacon`、`SM_CelestialAltar`
- **定制贴图（11 张）与编钟音效（6 份）**：`Content/SinanMist/Textures/`、`Content/SinanMist/Audio/`
- **自动化构建脚本**：`Docs/ue_build_sinan_5zones.py`、`Docs/SculptScripts/`
