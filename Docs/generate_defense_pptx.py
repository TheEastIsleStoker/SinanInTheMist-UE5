# -*- coding: utf-8 -*-
"""
Generate 13-slide defense presentation for 《司南听雾》(Sinan in the Mist).
Han bronze & misty valley visual identity, 16:9 widescreen, embedded custom diagrams & game art.
"""
import os
from PIL import Image, ImageDraw, ImageFont
from pptx import Presentation
from pptx.util import Inches, Pt
from pptx.dml.color import RGBColor
from pptx.enum.text import PP_ALIGN, MSO_ANCHOR
from pptx.enum.shapes import MSO_SHAPE

ROOT = r"C:\ProgramD\UEProject\classWork2"
ART_TEX = os.path.join(ROOT, "ArtAssets", "Textures")
OUT_PPTX = os.path.join(ROOT, "Docs", "SinanInTheMist_Defense.pptx")
TMP_DIR = r"C:\Users\TheEast\.gemini\antigravity\brain\afb9415f-86c2-4735-8698-d1cc3eb6c118\scratch"
os.makedirs(TMP_DIR, exist_ok=True)

# Visual Theme Palette (matches in-game Han Bronze & Deep Mist Valley)
C_BG       = RGBColor(0x0D, 0x14, 0x1B)  # Deep Mist Obsidian-Indigo
C_CARD     = RGBColor(0x15, 0x20, 0x2B)  # Elevated Slate Card
C_CARD_ALT = RGBColor(0x1B, 0x28, 0x36)  # Lighter Card Accent
C_GOLD     = RGBColor(0xCF, 0xA3, 0x55)  # Han Bronze Gold
C_GOLD_DIM = RGBColor(0x8C, 0x6E, 0x38)  # Muted Bronze Border
C_JADE     = RGBColor(0x2E, 0xC4, 0xB6)  # Patina Jade / Yin Blue
C_CINNABAR = RGBColor(0xDF, 0x4A, 0x30)  # Cinnabar Red / Yang Red
C_TEXT     = RGBColor(0xF2, 0xEC, 0xE0)  # Parchment White
C_MUTED    = RGBColor(0xA6, 0xB4, 0xC2)  # Mist Silver-Gray
C_DARK_TXT = RGBColor(0x0D, 0x14, 0x1B)

FONT_CN = "Microsoft YaHei"


def find_pil_font(size, bold=False):
    candidates = [
        r"C:\Windows\Fonts\msyhbd.ttc" if bold else r"C:\Windows\Fonts\msyh.ttc",
        r"C:\Windows\Fonts\simhei.ttf",
        r"C:\Windows\Fonts\simsun.ttc",
    ]
    for path in candidates:
        if os.path.exists(path):
            return ImageFont.truetype(path, size)
    return ImageFont.load_default()


def build_five_zone_diagram(path):
    """Draw a crisp 1600x620 top-down 5-zone level topology map."""
    W, H = 1600, 620
    img = Image.new("RGBA", (W, H), (13, 20, 27, 255))
    d = ImageDraw.Draw(img)

    f_title = find_pil_font(22, bold=True)
    f_sub   = find_pil_font(16, bold=False)
    f_sm    = find_pil_font(14, bold=False)

    # Subtle grid
    for x in range(0, W, 64):
        d.line([(x, 0), (x, H)], fill=(24, 36, 48, 255), width=1)
    for y in range(0, H, 64):
        d.line([(0, y), (W, y)], fill=(24, 36, 48, 255), width=1)

    zones = [
        (30,  295, "第一境 · 迷雾辨向", "X: 0–22m | 教学",    (26, 40, 52)),
        (335, 620, "第二境 · 磁石旋桥", "X: 22–46m | 跨渊",   (28, 43, 55)),
        (660, 945, "第三境 · 磁矿扰针", "X: 46–72m | 反相",   (36, 32, 48)),
        (985, 1290,"第四境 · 双极连环", "X: 72–101m | 双向桥",(26, 44, 54)),
        (1330,1570,"第五境 · 天枢定极", "X: 101–131m | 终局", (38, 38, 30)),
    ]

    for x0, x1, title, sub, fill_c in zones:
        d.rounded_rectangle([x0, 95, x1, 525], radius=14, fill=fill_c, outline=(140, 110, 56), width=2)
        d.text((x0 + 14, 18), title, fill=(207, 163, 85), font=f_title)
        d.text((x0 + 14, 48), sub,   fill=(166, 180, 194), font=f_sm)

    # Gates between zones
    for gx in [315, 640, 965, 1310]:
        d.rectangle([gx - 8, 255, gx + 8, 365], fill=(207, 163, 85), outline=(242, 236, 224), width=2)
        d.text((gx - 14, 372), "磁门", fill=(207, 163, 85), font=f_sm)

    # Zone 1 internals
    d.ellipse([60, 290, 96, 326], fill=(46, 196, 182), outline=(242, 236, 224), width=2)
    d.text((52, 334), "出生点", fill=(242, 236, 224), font=f_sm)
    for mx, my in [(135, 255), (170, 355), (205, 220), (225, 335)]:
        d.rectangle([mx, my, mx + 26, my + 42], fill=(64, 78, 92), outline=(110, 128, 145))
    d.ellipse([235, 175, 275, 215], fill=(245, 190, 68), outline=(255, 240, 190), width=2)
    d.text((220, 148), "烽火碑 Z1", fill=(245, 190, 68), font=f_sm)
    d.line([(96, 308), (190, 285), (255, 195), (305, 310)], fill=(46, 196, 182), width=3)

    # Zone 2 internals: chasm + rotating bridge
    d.rectangle([442, 110, 512, 510], fill=(10, 15, 22), outline=(80, 96, 115), width=2)
    d.text((456, 480), "深渊", fill=(140, 156, 172), font=f_sm)
    d.rectangle([428, 286, 526, 334], fill=(168, 130, 66), outline=(242, 236, 224), width=2)
    d.text((442, 260), "八卦旋桥", fill=(242, 236, 224), font=f_sm)
    d.ellipse([362, 370, 392, 400], fill=(46, 196, 182), outline=(242, 236, 224), width=2)
    d.text((348, 406), "磁石(S→N)", fill=(46, 196, 182), font=f_sm)
    d.rectangle([395, 210, 427, 242], fill=(223, 74, 48), outline=(242, 236, 224), width=2)
    d.text((365, 184), "旋桥座(阳)", fill=(223, 74, 48), font=f_sm)
    d.ellipse([555, 360, 595, 400], fill=(245, 190, 68), outline=(255, 240, 190), width=2)
    d.text((540, 406), "烽火碑 Z2", fill=(245, 190, 68), font=f_sm)

    # Zone 3 internals: Interference Ore + Neutralize Socket
    d.ellipse([755, 290, 885, 420], fill=(120, 28, 145, 90), outline=(210, 80, 230), width=2)
    d.polygon([(820, 325), (846, 365), (820, 390), (794, 365)], fill=(190, 55, 215), outline=(255, 210, 255))
    d.text((775, 426), "玄铁干扰磁矿", fill=(228, 135, 245), font=f_sm)
    d.ellipse([695, 185, 725, 215], fill=(223, 74, 48), outline=(242, 236, 224), width=2)
    d.text((675, 158), "磁石(N→S)", fill=(223, 74, 48), font=f_sm)
    d.rectangle([752, 242, 784, 274], fill=(46, 196, 182), outline=(242, 236, 224), width=2)
    d.text((712, 216), "反相屏蔽座(阴)", fill=(46, 196, 182), font=f_sm)
    d.ellipse([880, 190, 920, 230], fill=(245, 190, 68), outline=(255, 240, 190), width=2)
    d.text((862, 164), "烽火碑 Z3", fill=(245, 190, 68), font=f_sm)

    # Zone 4 internals: Dual turntable bridge + North Island + Twin gate sockets
    d.rectangle([1072, 110, 1148, 510], fill=(10, 15, 22), outline=(80, 96, 115), width=2)
    d.rounded_rectangle([1060, 112, 1160, 218], radius=8, fill=(32, 54, 66), outline=(46, 196, 182), width=2)
    d.text((1076, 120), "北侧孤岛", fill=(46, 196, 182), font=f_sm)
    d.ellipse([1095, 155, 1125, 185], fill=(46, 196, 182), outline=(242, 236, 224), width=2)
    d.text((1078, 190), "隐藏磁石", fill=(242, 236, 224), font=f_sm)
    d.rounded_rectangle([1060, 402, 1160, 505], radius=8, fill=(32, 48, 60), outline=(207, 163, 85), width=2)
    d.text((1076, 478), "南控半岛", fill=(207, 163, 85), font=f_sm)
    d.rectangle([1094, 424, 1126, 456], fill=(207, 163, 85), outline=(242, 236, 224), width=2)
    d.text((1068, 456), "双向桥座", fill=(242, 236, 224), font=f_sm)
    # Cross bridge (Yin=N/S, Yang=W/E)
    d.rectangle([1056, 290, 1164, 330], fill=(168, 130, 66), outline=(242, 236, 224), width=2)
    d.rectangle([1092, 222, 1128, 398], fill=(46, 196, 182, 120), outline=(46, 196, 182), width=2)
    # East sockets & beacon
    d.rectangle([1235, 210, 1265, 240], fill=(223, 74, 48), outline=(242, 236, 224), width=2)
    d.rectangle([1235, 375, 1265, 405], fill=(46, 196, 182), outline=(242, 236, 224), width=2)
    d.text((1205, 184), "阳门座", fill=(223, 74, 48), font=f_sm)
    d.text((1205, 410), "阴门座", fill=(46, 196, 182), font=f_sm)
    d.ellipse([1185, 290, 1225, 330], fill=(245, 190, 68), outline=(255, 240, 190), width=2)
    d.text((1175, 335), "烽火Z4", fill=(245, 190, 68), font=f_sm)

    # Zone 5 internals: Grand Celestial Altar + 4 Cardinal Sockets
    cx, cy = 1450, 310
    d.ellipse([cx - 64, cy - 64, cx + 64, cy + 64], fill=(64, 52, 30), outline=(207, 163, 85), width=3)
    d.ellipse([cx - 32, cy - 32, cx + 32, cy + 32], fill=(207, 163, 85), outline=(242, 236, 224), width=2)
    d.text((cx - 34, cy - 10), "天枢坛", fill=(13, 20, 27), font=f_sm)
    cardinals = [
        (cx + 88, cy, (223, 74, 48), "东·阳"),
        (cx - 88, cy, (46, 196, 182), "西·阴"),
        (cx, cy + 94, (223, 74, 48), "南·阳"),
        (cx, cy - 94, (46, 196, 182), "北·阴"),
    ]
    for px, py, col, lbl in cardinals:
        d.rectangle([px - 16, py - 16, px + 16, py + 16], fill=col, outline=(242, 236, 224), width=2)
        d.text((px - 22, py + 20 if py >= cy else py - 36), lbl, fill=col, font=f_sm)

    # Legend bar at bottom
    legend_y = 555
    legends = [
        ((245, 190, 68), "引路烽火碑 (点亮开磁门)"),
        ((223, 74, 48),  "阳极·N (朱砂红)"),
        ((46, 196, 182), "阴极·S (玄青蓝)"),
        ((190, 55, 215), "玄铁干扰磁矿"),
        ((207, 163, 85), "青铜磁门 / 旋桥 / 天枢总坛"),
    ]
    lx = 40
    for col, txt in legends:
        d.rounded_rectangle([lx, legend_y + 4, lx + 20, legend_y + 24], radius=4, fill=col)
        d.text((lx + 28, legend_y + 4), txt, fill=(215, 224, 232), font=f_sub)
        lx += 295 if "总坛" not in txt else 320

    img.save(path)


def build_arch_diagram(path):
    """Draw a crisp 1500x660 4-layer C++ architecture & delegate decoupling diagram."""
    W, H = 1500, 660
    img = Image.new("RGBA", (W, H), (13, 20, 27, 255))
    d = ImageDraw.Draw(img)

    f_hdr  = find_pil_font(22, bold=True)
    f_item = find_pil_font(17, bold=False)
    f_tag  = find_pil_font(15, bold=True)

    cols = [
        (30,  365, "Core 核心层 (5 组)", (207, 163, 85), [
            "SinanTypes.h  磁极/状态枚举",
            "ISinanInteractable  统一交互接口",
            "USinanMagneticSubsystem",
            "  └ 3D 矢量磁场实时采样",
            "ASinanGameMode",
            "  └ 状态机 & 五境动态指引",
            "ASinanPlayerController",
            "  └ UI 生命周期 & 输入模式",
        ]),
        (395, 730, "Player 玩家层 (2 组)", (46, 196, 182), [
            "ASinanCharacter",
            "  └ 第一人称 & 运行时 IMC",
            "  └ WASD/方向键/视角/手持司南",
            "USinanCompassComponent",
            "  └ 二阶阻尼弹簧磁勺动力学",
            "  └ 焦点射线 & 浮空持石",
            "  └ Q 听磁共鸣 (3200cm 脉冲)",
            "  └ 实时向 HUD 推送遥测委托",
        ]),
        (760, 1110, "Gameplay 机关层 (3 组)", (223, 74, 48), [
            "ASinanLodestone  天然磁石",
            "  └ 180° 翻转 & PolarityColor",
            "ASinanMagnetSocket  青铜磁座",
            "  └ 置入/取出/无缝交换/原位翻极",
            "ASinanRotBridge  八卦旋桥",
            "ASinanMagnetGate  双扇磁门",
            "ASinanInterferenceOre  干扰矿",
            "ASinanMistBeacon / FinalAltar",
        ]),
        (1140, 1470, "UI 纯 C++ 界面层 (3 组)", (148, 186, 224), [
            "USinanHUDWidget",
            "  └ 二十四山向罗盘 & 距离(m)",
            "  └ 左上动态任务卡 & 极性卡",
            "  └ [E]/[R] 胶囊 & Toast 横幅",
            "USinanMenuWidget",
            "  └ 主菜单三步速览 / 暂停 / 结算",
            "USinanWorldLabelWidget",
            "  └ 磁座 3D 空间实时状态牌",
        ]),
    ]

    for x0, x1, title, accent, items in cols:
        d.rounded_rectangle([x0, 30, x1, 490], radius=14, fill=(21, 32, 43), outline=accent, width=3)
        d.rounded_rectangle([x0, 30, x1, 84], radius=14, fill=accent)
        d.rectangle([x0, 68, x1, 84], fill=accent)
        d.text((x0 + 18, 44), title, fill=(13, 20, 27), font=f_hdr)
        y = 104
        for line in items:
            col = (242, 236, 224) if not line.startswith("  ") else (166, 180, 194)
            d.text((x0 + 18, y), line, fill=col, font=f_item)
            y += 44

    # Bottom event bus banner
    d.rounded_rectangle([30, 525, 1470, 635], radius=12, fill=(27, 40, 54), outline=(207, 163, 85), width=2)
    d.text((55, 540), "零耦合动态多播事件总线（Dynamic Multicast Delegates）", fill=(207, 163, 85), font=f_hdr)
    bus_txt = "OnSocketPolarityChanged (磁座→桥/门/矿/总坛)   |   OnBeaconLit (烽火→磁门/引导)   |   OnCompassTelemetry (司南→HUD)   |   OnFlowStateChanged (GameMode→PC/Menu)"
    d.text((55, 582), bus_txt, fill=(242, 236, 224), font=f_tag)

    # Arrows connecting layers down to bus
    for cx in [197, 562, 935, 1305]:
        d.line([(cx, 490), (cx, 525)], fill=(207, 163, 85), width=3)
        d.polygon([(cx, 525), (cx - 8, 513), (cx + 8, 513)], fill=(207, 163, 85))

    img.save(path)


# -------------------- PPTX Helpers --------------------
def set_slide_bg(slide, color=C_BG):
    bg = slide.background
    fill = bg.fill
    fill.solid()
    fill.fore_color.rgb = color


def add_rect(slide, left, top, width, height, fill_rgb, border_rgb=None, border_pt=1.2, rounded=True):
    shape_type = MSO_SHAPE.ROUNDED_RECTANGLE if rounded else MSO_SHAPE.RECTANGLE
    shp = slide.shapes.add_shape(shape_type, Inches(left), Inches(top), Inches(width), Inches(height))
    if rounded and hasattr(shp, "adjustments") and len(shp.adjustments) > 0:
        shp.adjustments[0] = 0.06
    shp.fill.solid()
    shp.fill.fore_color.rgb = fill_rgb
    if border_rgb:
        shp.line.color.rgb = border_rgb
        shp.line.width = Pt(border_pt)
    else:
        shp.line.fill.background()
    return shp


def add_text(slide, left, top, width, height, text, size=18, color=C_TEXT, bold=False, align=PP_ALIGN.LEFT):
    tb = slide.shapes.add_textbox(Inches(left), Inches(top), Inches(width), Inches(height))
    tf = tb.text_frame
    tf.word_wrap = True
    tf.margin_left = Inches(0.04)
    tf.margin_right = Inches(0.04)
    tf.margin_top = Inches(0.02)
    tf.margin_bottom = Inches(0.02)
    p = tf.paragraphs[0]
    p.alignment = align
    r = p.add_run()
    r.text = text
    r.font.name = FONT_CN
    r.font.size = Pt(size)
    r.font.bold = bold
    r.font.color.rgb = color
    return tb


def add_bullets(slide, left, top, width, height, lines, size=15.5, color=C_TEXT, space_after=8, bullet_prefix="▪ "):
    tb = slide.shapes.add_textbox(Inches(left), Inches(top), Inches(width), Inches(height))
    tf = tb.text_frame
    tf.word_wrap = True
    tf.margin_left = Inches(0.04)
    tf.margin_right = Inches(0.04)
    tf.margin_top = Inches(0.02)
    tf.margin_bottom = Inches(0.02)
    for idx, item in enumerate(lines):
        p = tf.paragraphs[0] if idx == 0 else tf.add_paragraph()
        p.space_after = Pt(space_after)
        p.line_spacing = 1.22
        if isinstance(item, tuple):
            lead, body = item
            r0 = p.add_run()
            r0.text = bullet_prefix + lead
            r0.font.name = FONT_CN
            r0.font.size = Pt(size)
            r0.font.bold = True
            r0.font.color.rgb = C_GOLD
            r1 = p.add_run()
            r1.text = body
            r1.font.name = FONT_CN
            r1.font.size = Pt(size)
            r1.font.color.rgb = color
        else:
            r = p.add_run()
            r.text = bullet_prefix + item
            r.font.name = FONT_CN
            r.font.size = Pt(size)
            r.font.color.rgb = color
    return tb


def add_header(slide, kicker, title, slide_num, total=13):
    set_slide_bg(slide)
    # Top thin bronze line
    add_rect(slide, 0, 0, 13.333, 0.07, C_GOLD, rounded=False)
    add_text(slide, 0.6, 0.25, 9.0, 0.35, kicker.upper(), size=11.5, color=C_JADE, bold=True)
    add_text(slide, 0.6, 0.54, 11.8, 0.62, title, size=28, color=C_TEXT, bold=True)
    add_rect(slide, 0.6, 1.22, 12.13, 0.02, C_GOLD_DIM, rounded=False)
    # Footer
    add_text(slide, 0.6, 7.06, 9.0, 0.3, "《司南听雾 · Sinan in the Mist》 | UE 5.3.2 C++ 课程期末答辩", size=10, color=C_MUTED)
    add_text(slide, 11.3, 7.06, 1.43, 0.3, f"{slide_num:02d} / {total:02d}", size=10.5, color=C_GOLD, bold=True, align=PP_ALIGN.RIGHT)


def build_presentation():
    arch_png = os.path.join(TMP_DIR, "sinan_arch_diagram.png")
    map_png  = os.path.join(TMP_DIR, "sinan_5zone_map.png")
    build_arch_diagram(arch_png)
    build_five_zone_diagram(map_png)

    prs = Presentation()
    prs.slide_width = Inches(13.333)
    prs.slide_height = Inches(7.5)
    blank = prs.slide_layouts[6]

    # =========================================================================
    # SLIDE 1: COVER
    # =========================================================================
    s = prs.slides.add_slide(blank)
    set_slide_bg(s)
    add_rect(s, 0, 0, 13.333, 0.12, C_GOLD, rounded=False)
    add_rect(s, 0, 7.38, 13.333, 0.12, C_GOLD_DIM, rounded=False)
    add_rect(s, 0.7, 1.05, 0.09, 4.9, C_GOLD, rounded=False)

    add_text(s, 1.05, 1.05, 7.8, 0.45, "UNREAL ENGINE 5.3.2 · 四大发明主题 3D 解谜游戏期末答辩", size=13.5, color=C_JADE, bold=True)
    add_text(s, 1.05, 1.65, 7.8, 1.1, "司  南  ·  听  雾", size=54, color=C_GOLD, bold=True)
    add_text(s, 1.05, 2.75, 7.8, 0.6, "Sinan in the Mist", size=24, color=C_TEXT, bold=False)
    add_text(s, 1.05, 3.55, 7.5, 0.95,
             "聚焦中国古代指南针（东汉青铜司南）\n纯 C++ 三维矢量磁场 · 阻尼物理司南 · 体积雾听磁探索 · 五境机关解谜",
             size=16, color=C_MUTED)

    add_rect(s, 1.05, 4.85, 7.3, 1.15, C_CARD, C_GOLD_DIM, 1.2)
    add_text(s, 1.28, 4.98, 6.8, 0.35, "汇报小组成员（UE5 课程团队）", size=12.5, color=C_GOLD, bold=True)
    add_text(s, 1.28, 5.36, 6.8, 0.45, "李凌雨辰（组长）  ·  付金泽  ·  何海洋  ·  贾鑫海", size=18, color=C_TEXT, bold=True)

    # Embedded Sinan 24-Mountain Dial artwork on right!
    dial_path = os.path.join(ART_TEX, "T_SinanDial_D.png")
    if os.path.exists(dial_path):
        add_rect(s, 8.75, 1.35, 3.95, 3.95, C_CARD, C_GOLD, 2.0)
        s.shapes.add_picture(dial_path, Inches(8.9), Inches(1.5), width=Inches(3.65), height=Inches(3.65))
        add_text(s, 8.75, 5.42, 3.95, 0.4, "游戏实装：汉代二十四山向青铜地盘贴图", size=12, color=C_GOLD, align=PP_ALIGN.CENTER)

    add_text(s, 1.05, 6.45, 11.5, 0.4, "GitHub 开源仓库：github.com/TheEastIsleStoker/SinanInTheMist-UE5", size=12.5, color=C_MUTED)

    # =========================================================================
    # SLIDE 2: BACKGROUND & DESIGN PHILOSOPHY
    # =========================================================================
    s = prs.slides.add_slide(blank)
    add_header(s, "01 · Design Concept", "选题背景与文化立意：聚焦“指南针 · 汉代司南”", 2)

    # Left card: Quote & Historical Anchor
    add_rect(s, 0.6, 1.5, 5.8, 5.2, C_CARD, C_GOLD_DIM, 1.5)
    add_text(s, 0.9, 1.75, 5.2, 0.4, "文化锚点 · 东汉青铜司南", size=20, color=C_GOLD, bold=True)
    add_rect(s, 0.9, 2.3, 5.2, 1.35, C_CARD_ALT, C_GOLD, 1.2)
    add_text(s, 1.1, 2.48, 4.8, 1.0,
             "“司南之杓，投之于地，其柢指南。”\n—— 东汉 · 王充《论衡·是应篇》",
             size=18, color=C_TEXT, bold=True)
    add_bullets(s, 0.9, 3.9, 5.2, 2.5, [
        ("单一发明聚焦：", "避免同时塞入四大发明导致玩法失焦、工期膨胀，深挖“指南针”一条核心机制线。"),
        ("历史器物交互化：", "还原青铜方盘二十四山向刻度与天然磁石磁勺，将其转化为玩家手中的核心解谜仪器。"),
        ("浓雾 × 指极：", "以 UE5 体积雾制造视觉受限，凸显司南“辨方位、听回响、定阴阳”的不可替代性。"),
    ], size=14.5, space_after=10)

    # Right 3 stacked pillars
    pillars = [
        ("体量克制 · 体验完整", C_GOLD,
         "单张五境连贯大关卡（131m 动线），约 8–12 分钟完整通关，起承转合节奏紧凑。"),
        ("纯 C++ 工程化架构", C_JADE,
         "24 份 UE5 C++ 源码覆盖磁场子系统、阻尼物理、六大机关、纯代码 UMG 与运行时输入。"),
        ("艺术与程序管线闭环", C_CINNABAR,
         "8 件 Blender 1:1 cm 汉代青铜资产 + 16 份自定义材质 + UE Python 一键建图 + 297.9 MB Shipping 包。"),
    ]
    for i, (ptit, pcol, pdesc) in enumerate(pillars):
        top = 1.5 + i * 1.8
        add_rect(s, 6.75, top, 5.95, 1.55, C_CARD, pcol, 1.6)
        add_rect(s, 6.75, top, 0.14, 1.55, pcol, rounded=False)
        add_text(s, 7.1, top + 0.18, 5.3, 0.4, ptit, size=18.5, color=pcol, bold=True)
        add_text(s, 7.1, top + 0.65, 5.35, 0.78, pdesc, size=14.5, color=C_TEXT)

    # =========================================================================
    # SLIDE 3: CORE GAMEPLAY LOOP & CONTROLS
    # =========================================================================
    s = prs.slides.add_slide(blank)
    add_header(s, "02 · Core Gameplay Loop", "核心玩法循环：观针 · 听音 · 翻极 · 破雾", 3)

    steps = [
        ("01 观针辨向", C_GOLD,     "手持司南实时阻尼指极\n按 [F/右键] 举起细看\n配合顶部罗盘与距离导航"),
        ("02 听磁共鸣", C_JADE,     "按 [Q/左键] 释放脉冲\n触发汉代青铜编钟回响\n32m 内烽火/磁石高亮闪耀"),
        ("03 阴阳翻极", C_CINNABAR, "按 [E] 拾取/置入/交换\n按 [R] 翻转 阳极(红)↔阴极(蓝)\n驱动旋桥、屏蔽矿与磁门"),
        ("04 点火破雾", C_GOLD,     "逐境点燃引路烽火碑\n升起金光柱开启青铜门\n终极天枢定极驱散全谷迷雾"),
    ]
    for i, (st, sc, sd) in enumerate(steps):
        lx = 0.6 + i * 3.12
        add_rect(s, lx, 1.55, 2.82, 2.55, C_CARD, sc, 1.8)
        add_rect(s, lx, 1.55, 2.82, 0.56, sc, rounded=False)
        add_text(s, lx + 0.12, 1.63, 2.58, 0.4, st, size=18, color=C_DARK_TXT, bold=True, align=PP_ALIGN.CENTER)
        add_text(s, lx + 0.16, 2.28, 2.5, 1.65, sd, size=14.5, color=C_TEXT)
        if i < 3:
            add_text(s, lx + 2.83, 2.5, 0.3, 0.5, "➜", size=22, color=C_GOLD, bold=True, align=PP_ALIGN.CENTER)

    # Controls quick-table
    add_rect(s, 0.6, 4.45, 12.13, 2.35, C_CARD, C_GOLD_DIM, 1.3)
    add_text(s, 0.85, 4.6, 5.0, 0.4, "全套第一人称键鼠操作（运行时 EnhancedInput）", size=17, color=C_GOLD, bold=True)
    ctrl_left = [
        ("WASD / 方向键 + 鼠标：", "第一人称自由移动与视角转向"),
        ("Space：", "跳跃跨越台阶与衔接处"),
        ("E 键：", "拾取 / 置入 / 无缝交换天然磁石、点燃烽火碑"),
        ("R 键：", "翻转手中（或准星所指磁座内）磁石的阴阳磁极"),
    ]
    ctrl_right = [
        ("Q 键 / 鼠标左键：", "听磁共鸣（释放 3200 cm 磁场探测脉冲）"),
        ("F 键 / 鼠标右键：", "举起 / 放下手持司南，近距离读盘"),
        ("G 键：", "一键重置当前境域所有磁石归位（防卡关）"),
        ("Esc / P / Tab：", "打开暂停菜单（继续 / 重置 / 重开 / 退出）"),
    ]
    add_bullets(s, 0.85, 5.05, 5.7, 1.65, ctrl_left, size=14, space_after=5)
    add_bullets(s, 6.85, 5.05, 5.7, 1.65, ctrl_right, size=14, space_after=5)

    # =========================================================================
    # SLIDE 4: TECH INNOVATION 1 - 3D MAGNETIC FIELD & DAMPED SPRING
    # =========================================================================
    s = prs.slides.add_slide(blank)
    add_header(s, "03 · Core Tech ①", "技术创新一：3D 矢量磁场子系统与阻尼弹簧司南物理", 4)

    # Left: Magnetic Subsystem
    add_rect(s, 0.6, 1.5, 5.9, 5.25, C_CARD, C_GOLD, 1.5)
    add_text(s, 0.88, 1.72, 5.4, 0.42, "USinanMagneticSubsystem（世界子系统）", size=19, color=C_GOLD, bold=True)
    add_rect(s, 0.88, 2.25, 5.34, 0.9, C_CARD_ALT, C_JADE, 1.2)
    add_text(s, 1.0, 2.37, 5.1, 0.68,
             "B(p, t) = B_guide + Σ B_lodestone(±1, r<5.5m) + Σ B_ore(radial + swirl·sin(ωt))",
             size=13.5, color=C_JADE, bold=True, align=PP_ALIGN.CENTER)
    add_bullets(s, 0.88, 3.35, 5.35, 3.2, [
        ("逐阶动态引路基准场：", "随玩家完成每步解谜动态切换目标（磁石→磁座→烽火碑→磁门），始终提供有效导引向量。"),
        ("天然磁石偶极场：", "550 cm 范围内按距离线性衰减，阳极(+1)吸引、阴极(-1)排斥，手持磁石自动排除免自扰。"),
        ("玄铁矿旋涡扰动场：", "在干扰半径内叠加径向推力与切向正弦振荡，并输出归一化 InterferenceLevel [0,1]。"),
    ], size=14.5, space_after=10)

    # Right: Damped Spring Spoon
    add_rect(s, 6.83, 1.5, 5.9, 5.25, C_CARD, C_JADE, 1.5)
    add_text(s, 7.1, 1.72, 5.4, 0.42, "USinanCompassComponent（阻尼磁勺物理）", size=19, color=C_JADE, bold=True)
    add_rect(s, 7.1, 2.25, 5.34, 0.9, C_CARD_ALT, C_CINNABAR, 1.2)
    add_text(s, 7.22, 2.37, 5.1, 0.68,
             "α = Stiffness · Δθ_shortest − Damping · ω + Perlin1D(t) · Interference",
             size=13.5, color=C_CINNABAR, bold=True, align=PP_ALIGN.CENTER)
    add_bullets(s, 7.1, 3.35, 5.35, 3.2, [
        ("无奇点最短角度差：", "利用 FindDeltaAngleDegrees 在地盘局部空间求解 Δθ，跨越 ±180° 绝不抽搐绕圈。"),
        ("真实回摆惯性：", "二阶阻尼弹簧模拟青铜磁勺在光滑铜盘上的微幅过冲与自然回稳，帧步长钳位 ≤0.05s。"),
        ("强干扰视觉反馈：", "进入玄铁磁矿区后注入一维 Perlin 噪声角加速度，磁勺剧烈狂抖并与顶部红警同步联动。"),
        ("TG_PostUpdateWork：", "在摄像机更新后执行组件 Tick，保证手持司南与浮空磁石零抖动贴合视角。"),
    ], size=14.2, space_after=9)

    # =========================================================================
    # SLIDE 5: TECH INNOVATION 2 - PURE C++ ARCHITECTURE
    # =========================================================================
    s = prs.slides.add_slide(blank)
    add_header(s, "04 · Core Tech ②", "技术创新二：24 份纯 C++ 模块架构与事件解耦设计", 5)
    s.shapes.add_picture(arch_png, Inches(0.6), Inches(1.42), width=Inches(12.13))

    # =========================================================================
    # SLIDE 6: 5-ZONE LEVEL DESIGN OVERVIEW
    # =========================================================================
    s = prs.slides.add_slide(blank)
    add_header(s, "05 · Level Design", "五境迷雾山谷关卡设计（L_SinanMist · 131 米递进动线）", 6)
    s.shapes.add_picture(map_png, Inches(0.6), Inches(1.42), width=Inches(12.13))
    add_rect(s, 0.6, 6.22, 12.13, 0.65, C_CARD, C_GOLD_DIM, 1.0)
    add_text(s, 0.85, 6.33, 11.6, 0.42,
             "关卡设计节奏：教学（Z1 迷雾辨向） ➜ 进阶（Z2 磁石旋桥） ➜ 转折（Z3 磁矿扰针） ➜ 综合（Z4 双极连环） ➜ 高潮（Z5 天枢定极）",
             size=15, color=C_GOLD, bold=True, align=PP_ALIGN.CENTER)

    # =========================================================================
    # SLIDE 7: MECHANISMS & PUZZLE HIGHLIGHTS
    # =========================================================================
    s = prs.slides.add_slide(blank)
    add_header(s, "06 · Mechanisms & Puzzles", "核心机关设计与解谜交互亮点", 7)

    mechs = [
        ("八卦青铜旋转桥（ASinanRotBridge）", C_GOLD, [
            ("极性定角度：", "监听 ControlSocket 极性，平滑插值旋转至 Neutral / Yang / Yin 三个目标偏航角。"),
            ("单/双向复用：", "第二境单向阳极接通东岸；第四境支持中立双向磁控——阴极连北岛取宝、阳极切回东岸。"),
            ("无缝通行：", "桥长 600 cm 并做 1.06 倍边缘冗余搭接 + 复杂网格碰撞，确保过桥平滑不卡脚。"),
        ]),
        ("玄铁干扰矿 & 反相屏蔽（ASinanInterferenceOre）", C_CINNABAR, [
            ("核心转折体验：", "第三境释放强旋涡干扰场，让玩家切身感受“指南针失灵”的紧张感。"),
            ("反相中和：", "拾取阳极磁石翻转为阴极（蓝）置入屏蔽座，瞬间归零干扰场并弹出 Toast 提示。"),
        ]),
        ("磁座无缝交换 & 原位翻极（ASinanMagnetSocket）", C_JADE, [
            ("极简操作体验：", "空手对准磁座按 [R] 可直接原位翻极；手持磁石按 [E] 可与槽内磁石一键无缝交换。"),
            ("防卡关设计：", "深渊底部配置安全重生区 + 随时按 [G] 一键重置本境磁石归位，杜绝软锁。"),
        ]),
        ("天枢观星总坛（ASinanFinalAltar）", C_GOLD, [
            ("终局仪式感：", "四方磁座对应青龙(东·阳)、白虎(西·阴)、朱雀(南·阳)、玄武(北·阴)。"),
            ("破雾通关：", "未齐前巨型磁勺狂转；四极归位后磁勺稳稳定极指北，全谷雾密度由 0.026 降至 0.004 迷雾尽散！"),
        ]),
    ]
    for i, (mt, mc, mb) in enumerate(mechs):
        col = i % 2
        row = i // 2
        lx = 0.6 + col * 6.2
        ty = 1.48 + row * 2.75
        add_rect(s, lx, ty, 5.93, 2.52, C_CARD, mc, 1.5)
        add_text(s, lx + 0.22, ty + 0.16, 5.5, 0.4, mt, size=17.5, color=mc, bold=True)
        add_bullets(s, lx + 0.22, ty + 0.64, 5.5, 1.78, mb, size=13.8, space_after=6)

    # =========================================================================
    # SLIDE 8: 3D ASSETS, MATERIALS & LIGHTING OPTIMIZATION
    # =========================================================================
    s = prs.slides.add_slide(blank)
    add_header(s, "07 · Art, Materials & Lighting", "汉代青铜资产、自动化材质管线与平衡光照调优", 8)

    # Left: 8 Bronze Assets + Python pipeline
    add_rect(s, 0.6, 1.48, 6.2, 2.9, C_CARD, C_GOLD_DIM, 1.4)
    add_text(s, 0.85, 1.65, 5.7, 0.38, "8 件 1:1 cm 汉代青铜精雕资产 + UE Python 自动管线", size=17, color=C_GOLD, bold=True)
    add_bullets(s, 0.85, 2.1, 5.7, 2.2, [
        ("手持器物：", "SM_SinanPlate（24cm 方盘）+ SM_SinanSpoon（16cm 磁勺）"),
        ("核心机关：", "SM_Lodestone、SM_MagnetSocket、SM_RotBridge（6m）、SM_BronzeGate（3.8m）"),
        ("地标建筑：", "SM_MistBeacon（3.4m 烽火碑）、SM_CelestialAltar（3.6m 浑天总坛）"),
        ("16 份材质：", "世界坐标无缝石面法线、发光刻度盘、动态极性核心与半透明光柱"),
    ], size=13.8, space_after=6)

    # Left bottom: Lighting Before/After optimization
    add_rect(s, 0.6, 4.58, 6.2, 2.22, C_CARD, C_JADE, 1.5)
    add_text(s, 0.85, 4.74, 5.7, 0.38, "光照与体积雾平衡迭代（解决“局部过曝、暗部死黑”）", size=16.5, color=C_JADE, bold=True)
    add_bullets(s, 0.85, 5.18, 5.7, 1.55, [
        ("平滑点光源：", "全场景交互与路灯点光源改为非平方反比衰减，压低近场刺眼热点与体积散射。"),
        ("全局层次：", "SkyLight 补光 0.95→1.65、雾密度 0.052→0.026、Bloom 0.78→0.32、锁定 EV100 稳定曝光。"),
        ("手持降眩：", "手持天然磁石时光源强度自动减半，既清晰辨色又不遮挡视野。"),
    ], size=13.5, space_after=5)

    # Right: Real artwork showcase (Dial + Stele Z1 & Z5)
    add_rect(s, 7.05, 1.48, 5.68, 5.32, C_CARD, C_GOLD, 1.5)
    add_text(s, 7.28, 1.65, 5.2, 0.38, "实装游戏纹理展示（汉代刻度盘 & 五境石碑）", size=16.5, color=C_GOLD, bold=True)
    if os.path.exists(dial_path):
        s.shapes.add_picture(dial_path, Inches(7.35), Inches(2.15), width=Inches(2.45), height=Inches(2.45))
        add_text(s, 7.35, 4.66, 2.45, 0.32, "T_SinanDial_D 刻度盘", size=12, color=C_MUTED, align=PP_ALIGN.CENTER)
    stele1 = os.path.join(ART_TEX, "T_SinanStele_Z1_D.png")
    stele5 = os.path.join(ART_TEX, "T_SinanStele_Z5_D.png")
    if os.path.exists(stele1):
        s.shapes.add_picture(stele1, Inches(10.0), Inches(2.15), width=Inches(2.45))
        add_text(s, 10.0, 3.45, 2.45, 0.3, "第一境导引石碑", size=11.5, color=C_MUTED, align=PP_ALIGN.CENTER)
    if os.path.exists(stele5):
        s.shapes.add_picture(stele5, Inches(10.0), Inches(3.85), width=Inches(2.45))
        add_text(s, 10.0, 5.15, 2.45, 0.3, "第五境终极石碑", size=11.5, color=C_MUTED, align=PP_ALIGN.CENTER)
    add_text(s, 7.28, 5.6, 5.2, 1.05,
             "另配有 6 份定制青铜编钟与雾谷氛围 WAV 音效：\nBGM_MistValley（循环）+ 磁脉共鸣 / 翻极 / 落座 / 旋桥 / 烽火钟鸣",
             size=13.5, color=C_TEXT)

    # =========================================================================
    # SLIDE 9: PURE C++ UMG & 4-LAYER GUIDANCE
    # =========================================================================
    s = prs.slides.add_slide(blank)
    add_header(s, "08 · Pure C++ UMG & UX", "纯 C++ 中文 UMG 界面与四层游戏内动态引导", 9)

    layers = [
        ("第一层 · 主菜单三步速览", C_GOLD,
         "USinanMenuWidget 纯代码构建主菜单、暂停与通关结算页；进入前用三句话讲清「听磁寻路 → 阴阳控机 → 破雾定极」。"),
        ("第二层 · 左上角实时动态任务卡", C_JADE,
         "ASinanGameMode::UpdateDynamicGuidance() 每 0.2s 感知五境全部机关与手持极性状态，精准推送下一步操作与完成进度（如 2/4）。"),
        ("第三层 · 顶部罗盘与实时距离(m)", C_GOLD,
         "USinanHUDWidget 动态旋转金色箭头并随步骤自动切换指向目标（如“指向【旋桥磁座】：偏右 18° · 7m”），附强磁干扰红警与脉冲冷却条。"),
        ("第四层 · 交互胶囊与 3D 磁座标牌", C_CINNABAR,
         "准星对准目标显示精确 [E]/[R] 提示；磁座上方挂载 USinanWorldLabelWidget 面向摄像机，实时变色显示名称、极性需求与导通状态。"),
    ]
    for i, (lt, lc, ld) in enumerate(layers):
        ty = 1.48 + i * 1.34
        add_rect(s, 0.6, ty, 12.13, 1.15, C_CARD, lc, 1.4)
        add_rect(s, 0.6, ty, 0.16, 1.15, lc, rounded=False)
        add_text(s, 0.95, ty + 0.12, 4.2, 0.38, lt, size=17, color=lc, bold=True)
        add_text(s, 0.95, ty + 0.54, 11.55, 0.55, ld, size=14.2, color=C_TEXT)

    # =========================================================================
    # SLIDE 10: REAL ENGINEERING BUGFIX POSTMORTEM
    # =========================================================================
    s = prs.slides.add_slide(blank)
    add_header(s, "09 · Engineering Debugging", "开发历程与核心 UE5 C++ 排错复盘", 10)

    bugs = [
        ("排错案例 ①：开始游戏后角色完全无法移动", C_CINNABAR,
         "现象：点击「踏入迷雾」切入游玩态后，WASD 与鼠标视角完全零响应。",
         "根因：查 UE5 源码发现 ASinanPlayerController 误设 PrimaryActorTick.bCanEverTick = false 阻断了 PlayerTick() 输入轮询；且 EnhancedInput 仅在 PawnClientRestart() 调用 AddMappingContext 时 GetPlayerInput() 为空被静默丢弃。",
         "修复：恢复控制器 Tick，独立强引用保活修饰器，并在 BeginPlay / ControllerChanged / Playing 切换时多重强制注册。"),
        ("排错案例 ②：进入游戏卡死在隐形主菜单", C_GOLD,
         "现象：启动 PIE 或 exe 后画面静止、无按钮且操作锁定。",
         "根因：MenuWidget 创建后初始化为 Collapsed，切换至 MainMenu 时仅调用 SetPause(true) 而漏设 MenuWidget 为 Visible。",
         "修复：在 HandleFlowStateChanged 与 ApplyFlowState 双向同步可见性并优化 GameAndUI 点击焦点。"),
        ("排错案例 ③：青铜磁门打开后依然撞墙穿不过", C_JADE,
         "现象：双扇门已平滑拉开，但门洞中央存在空气墙阻挡通行。",
         "根因：ASinanMagnetGate 默认 FrameMesh 占位方块带 BlockAll 碰撞覆盖门洞中心，且与关卡石墙重复。",
         "修复：将 FrameMesh 改为顶部无碰撞青铜门楣，并校准桥面/烽火碑/总坛相对高度与 1:1 cm 碰撞体。"),
    ]
    for i, (bt, bc, b1, b2, b3) in enumerate(bugs):
        ty = 1.48 + i * 1.8
        add_rect(s, 0.6, ty, 12.13, 1.62, C_CARD, bc, 1.5)
        add_text(s, 0.85, ty + 0.12, 11.6, 0.36, bt, size=17, color=bc, bold=True)
        add_text(s, 0.85, ty + 0.50, 11.6, 0.30, b1, size=13.5, color=C_MUTED)
        add_text(s, 0.85, ty + 0.82, 11.6, 0.36, b2, size=13.5, color=C_TEXT)
        add_text(s, 0.85, ty + 1.20, 11.6, 0.34, b3, size=13.5, color=C_JADE, bold=True)

    # =========================================================================
    # SLIDE 11: TEAM DIVISION & UE5 CONTRIBUTIONS
    # =========================================================================
    s = prs.slides.add_slide(blank)
    add_header(s, "10 · Team Division", "团队分工与全员 UE5 模块交付占比", 11)

    members = [
        ("李凌雨辰", "组长 / 主程 · 核心系统", 35, C_GOLD, [
            "UE5 C++ 工程搭建与 INI 打包配置",
            "USinanMagneticSubsystem 3D 矢量磁场",
            "ASinanCharacter 与运行时 EnhancedInput",
            "USinanCompassComponent 阻尼司南与脉冲",
            "Shipping 独立打包、Git 管理与核心排错",
        ]),
        ("付金泽", "玩法程序 · 机关与引导", 23, C_JADE, [
            "ASinanLodestone 天然磁石翻转与变色",
            "ASinanMagnetSocket 放置/交换/原位翻极",
            "旋桥 / 磁门 / 干扰矿 / 烽火碑 / 总坛 C++",
            "ASinanGameMode 状态机与本境重置",
            "五境实时动态分步引导与逐阶导航算法",
        ]),
        ("何海洋", "关卡与技术美术 · 场景光照", 22, C_CINNABAR, [
            "主关卡 L_SinanMist 五境地形与动线装配",
            "ue_build_sinan_5zones.py 自动建图管线",
            "16 份自定义 PBR / 世界坐标 / 动态材质",
            "网格复杂碰撞与机关引用装配校准",
            "全局体积雾、曝光与非平方反比光照调优",
        ]),
        ("贾鑫海", "UI 程序与视听 · UMG 与资产", 20, RGBColor(0x94, 0xBA, 0xE0), [
            "USinanHUDWidget 罗盘/任务卡/交互胶囊",
            "USinanMenuWidget 主菜单/暂停/结算页",
            "USinanWorldLabelWidget 3D 磁座标牌",
            "8 件汉代青铜模型 1:1 规范建模与导入",
            "11 张贴图 & 6 份编钟音效 UE 集成验收",
        ]),
    ]
    for i, (name, role, pct, col, items) in enumerate(members):
        lx = 0.6 + i * 3.09
        add_rect(s, lx, 1.48, 2.86, 5.28, C_CARD, col, 1.6)
        add_rect(s, lx, 1.48, 2.86, 0.88, C_CARD_ALT, rounded=False)
        add_text(s, lx + 0.14, 1.54, 1.7, 0.42, name, size=20, color=C_TEXT, bold=True)
        add_text(s, lx + 1.82, 1.54, 0.92, 0.42, f"{pct}%", size=21, color=col, bold=True, align=PP_ALIGN.RIGHT)
        add_text(s, lx + 0.14, 1.98, 2.58, 0.32, role, size=12.5, color=col, bold=True)
        # Visual progress bar
        add_rect(s, lx + 0.14, 2.48, 2.58, 0.14, C_BG, rounded=True)
        add_rect(s, lx + 0.14, 2.48, 2.58 * (pct / 40.0), 0.14, col, rounded=True)
        add_bullets(s, lx + 0.12, 2.78, 2.62, 3.85, items, size=13.2, space_after=8)

    # =========================================================================
    # SLIDE 12: LIVE DEMO & DELIVERABLES
    # =========================================================================
    s = prs.slides.add_slide(blank)
    add_header(s, "11 · Live Demo & Deliverables", "工程交付成果与实机演示导览", 12)

    # Top metrics strip
    stats = [
        ("24 份", "纯 C++ 核心源码"),
        ("5 大境域", "131m 递进关卡"),
        ("8 件", "1:1 cm 汉代青铜资产"),
        ("297.9 MB", "Windows Shipping 独立包"),
    ]
    for i, (val, lbl) in enumerate(stats):
        lx = 0.6 + i * 3.09
        add_rect(s, lx, 1.48, 2.86, 1.35, C_CARD, C_GOLD, 1.5)
        add_text(s, lx + 0.1, 1.62, 2.66, 0.58, val, size=30, color=C_GOLD, bold=True, align=PP_ALIGN.CENTER)
        add_text(s, lx + 0.1, 2.28, 2.66, 0.38, lbl, size=14, color=C_TEXT, align=PP_ALIGN.CENTER)

    # Live Demo Roadmap
    add_rect(s, 0.6, 3.12, 12.13, 3.65, C_CARD, C_JADE, 1.5)
    add_text(s, 0.9, 3.3, 11.5, 0.42, "现场实机演示动线（约 2–2.5 分钟 · UE5 编辑器 PIE / Shipping 独立版）", size=19, color=C_JADE, bold=True)
    demo_steps = [
        ("① 主菜单与第一境（35s）：", "展示三步速览进入游戏，按 [F] 近观手持司南，按 [Q] 听磁共鸣，随动态任务卡与距离指针点燃第一座烽火碑开磁门。"),
        ("② 第二境·磁石旋桥（35s）：", "拾取天然磁石按 [R] 演示 180° 红阳翻极动画，置入旋桥磁座驱动八卦青铜桥平滑旋转 90° 跨渊。"),
        ("③ 第三境·磁矿扰针（30s）：", "步入干扰区展示司南剧烈抖动与顶部红警，用阴极磁石反相屏蔽磁矿，瞬间恢复平稳定极。"),
        ("④ 进阶机制与交付核验（25s）：", "展示暂停菜单 / [G] 键防卡关重置 / 第四境双向旋桥或第五境天枢总坛定极破雾。"),
    ]
    add_bullets(s, 0.9, 3.85, 11.5, 2.7, demo_steps, size=15, space_after=11)

    # =========================================================================
    # SLIDE 13: SUMMARY & THANKS
    # =========================================================================
    s = prs.slides.add_slide(blank)
    set_slide_bg(s)
    add_rect(s, 0, 0, 13.333, 0.12, C_GOLD, rounded=False)
    add_rect(s, 0, 7.38, 13.333, 0.12, C_GOLD_DIM, rounded=False)

    add_text(s, 1.0, 1.35, 11.33, 0.45, "SINAN IN THE MIST · UNREAL ENGINE 5.3.2", size=14, color=C_JADE, bold=True, align=PP_ALIGN.CENTER)
    add_text(s, 1.0, 2.0, 11.33, 1.05, "感  谢  聆  听", size=54, color=C_GOLD, bold=True, align=PP_ALIGN.CENTER)
    add_text(s, 1.0, 3.25, 11.33, 0.85,
             "“司南之杓，投之于地，其柢指南。”\n以现代 3D 引擎物理与交互语言，重现千年青铜磁脉",
             size=19, color=C_TEXT, align=PP_ALIGN.CENTER)

    add_rect(s, 2.8, 4.55, 7.73, 1.5, C_CARD, C_GOLD_DIM, 1.4)
    add_text(s, 3.0, 4.75, 7.33, 0.45, "汇报团队：李凌雨辰 · 付金泽 · 何海洋 · 贾鑫海", size=18, color=C_GOLD, bold=True, align=PP_ALIGN.CENTER)
    add_text(s, 3.0, 5.30, 7.33, 0.45, "GitHub：https://github.com/TheEastIsleStoker/SinanInTheMist-UE5", size=14.5, color=C_MUTED, align=PP_ALIGN.CENTER)

    prs.save(OUT_PPTX)
    print(f"PPTX_GENERATED: {OUT_PPTX} | slides={len(prs.slides)} | size_kb={os.path.getsize(OUT_PPTX)/1024:.1f}")


if __name__ == "__main__":
    build_presentation()
