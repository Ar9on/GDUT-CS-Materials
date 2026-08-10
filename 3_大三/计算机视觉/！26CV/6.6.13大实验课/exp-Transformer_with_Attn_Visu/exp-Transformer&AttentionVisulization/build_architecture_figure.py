import os
from PIL import Image, ImageDraw, ImageFont


OUT_DIR = "outputs"
os.makedirs(OUT_DIR, exist_ok=True)
OUT_PATH = os.path.abspath(os.path.join(OUT_DIR, "captioning_transformer_architecture.png"))

W, H = 1800, 1050
img = Image.new("RGB", (W, H), "#FFFFFF")
d = ImageDraw.Draw(img)

FONT_PATHS = [
    r"C:\Windows\Fonts\msyh.ttc",
    r"C:\Windows\Fonts\simhei.ttf",
    r"C:\Windows\Fonts\simsun.ttc",
]
FONT_PATH = next((p for p in FONT_PATHS if os.path.exists(p)), None)


def font(size):
    return ImageFont.truetype(FONT_PATH, size=size) if FONT_PATH else ImageFont.load_default()


f_title = font(48)
f_h = font(31)
f = font(25)
f_small = font(21)
f_tiny = font(19)

colors = {
    "blue": "#2F6B9A",
    "blue_dark": "#1F4D78",
    "blue_light": "#E8F1FA",
    "green": "#2F7D5C",
    "green_light": "#EAF6EF",
    "orange": "#B86B21",
    "orange_light": "#FFF1E0",
    "purple": "#6F58A8",
    "purple_light": "#F0ECFA",
    "gray": "#4A5568",
    "red": "#9B1C1C",
    "red_light": "#FDECEC",
}


def rounded_box(xy, fill, outline, radius=26, width=3):
    d.rounded_rectangle(xy, radius=radius, fill=fill, outline=outline, width=width)


def center_text(xy, lines, fill="#111827", line_gap=8, title=False, small=False):
    x1, y1, x2, y2 = xy
    if isinstance(lines, str):
        lines = [lines]
    fonts = []
    for i in range(len(lines)):
        if title and i == 0:
            fonts.append(f_h)
        elif small:
            fonts.append(f_small)
        else:
            fonts.append(f)
    sizes = []
    for line, ft in zip(lines, fonts):
        b = d.textbbox((0, 0), line, font=ft)
        sizes.append((b[2] - b[0], b[3] - b[1]))
    total_h = sum(h for _, h in sizes) + line_gap * (len(lines) - 1)
    y = y1 + ((y2 - y1) - total_h) / 2
    for line, ft, (tw, th) in zip(lines, fonts, sizes):
        d.text((x1 + ((x2 - x1) - tw) / 2, y), line, font=ft, fill=fill)
        y += th + line_gap


def arrow(start, end, color="#334155", width=5):
    import math

    d.line([start, end], fill=color, width=width)
    sx, sy = start
    ex, ey = end
    ang = math.atan2(ey - sy, ex - sx)
    length, spread = 20, 0.45
    p1 = (ex - length * math.cos(ang - spread), ey - length * math.sin(ang - spread))
    p2 = (ex - length * math.cos(ang + spread), ey - length * math.sin(ang + spread))
    d.polygon([end, p1, p2], fill=color)


title = "CaptioningTransformer 模型结构"
b = d.textbbox((0, 0), title, font=f_title)
d.text(((W - (b[2] - b[0])) / 2, 42), title, font=f_title, fill=colors["blue_dark"])

subtitle = "图像特征 + 已生成 caption token  →  Transformer Decoder  →  下一个词的概率分布"
b = d.textbbox((0, 0), subtitle, font=f_small)
d.text(((W - (b[2] - b[0])) / 2, 112), subtitle, font=f_small, fill=colors["gray"])

img_in = (90, 245, 410, 385)
vis_proj = (520, 245, 880, 385)
visual_memory = (990, 245, 1345, 385)
tok_in = (90, 650, 410, 790)
embed = (520, 590, 880, 710)
pos = (520, 765, 880, 885)
target = (990, 650, 1345, 790)
decoder = (1415, 385, 1730, 690)
output = (1435, 765, 1710, 900)

rounded_box(img_in, colors["green_light"], colors["green"])
center_text(img_in, ["图像特征", "512 维 PCA fc7"])
rounded_box(vis_proj, colors["green_light"], colors["green"])
center_text(vis_proj, ["visual_projection_layer", "512 → 256"])
rounded_box(visual_memory, colors["green_light"], colors["green"])
center_text(visual_memory, ["visual memory", "视觉记忆"])

rounded_box(tok_in, colors["orange_light"], colors["orange"])
center_text(tok_in, ["caption token", "<START>, a, dog, ..."])
rounded_box(embed, colors["orange_light"], colors["orange"])
center_text(embed, ["embedding_layer", "token → 256 维词向量"])
rounded_box(pos, colors["orange_light"], colors["orange"])
center_text(pos, ["positional_encoding_layer", "加入位置信息"])
rounded_box(target, colors["orange_light"], colors["orange"])
center_text(target, ["target sequence", "文本输入序列"])

rounded_box(decoder, colors["purple_light"], colors["purple"], radius=32)
d.text((1460, 410), "TransformerDecoder", font=f_h, fill="#111827")
d.text((1456, 455), "2 个 DecoderBlock", font=f_small, fill="#334155")
d.text((1462, 660), "num_heads = 2", font=f_tiny, fill="#334155")

rounded_box(output, colors["blue_light"], colors["blue"])
center_text(output, ["output_layer", "256 → 词表概率分布"])

for x1, y1, x2, y2, text in [
    (1465, 500, 1680, 545, "masked self-attention"),
    (1465, 555, 1680, 600, "cross-attention"),
    (1465, 610, 1680, 655, "feed-forward network"),
]:
    d.rounded_rectangle((x1, y1, x2, y2), radius=12, fill="#FFFFFF", outline="#A78BFA", width=2)
    bb = d.textbbox((0, 0), text, font=f_tiny)
    d.text((x1 + (x2 - x1 - (bb[2] - bb[0])) / 2, y1 + (y2 - y1 - (bb[3] - bb[1])) / 2 - 1), text, font=f_tiny, fill="#4C1D95")

arrow((410, 315), (520, 315), colors["green"])
arrow((880, 315), (990, 315), colors["green"])
arrow((1345, 315), (1415, 495), colors["green"])
arrow((410, 720), (520, 650), colors["orange"])
arrow((700, 710), (700, 765), colors["orange"])
arrow((880, 825), (990, 720), colors["orange"])
arrow((1345, 720), (1415, 585), colors["orange"])
arrow((1572, 690), (1572, 765), colors["blue"])

note1 = (95, 430, 880, 525)
rounded_box(note1, "#F8FAFC", "#CBD5E1", radius=18, width=2)
center_text(note1, ["图像分支：将整张图片的 VGG16 fc7 全局特征投影到 256 维，", "作为 decoder 中 cross-attention 关注的 visual memory。"], fill="#334155", line_gap=4, small=True)

note2 = (95, 905, 880, 995)
rounded_box(note2, "#F8FAFC", "#CBD5E1", radius=18, width=2)
center_text(note2, ["文本分支：caption token 先转成词向量，再加上位置编码，", "作为 decoder 的 target sequence 输入。"], fill="#334155", line_gap=4, small=True)

note3 = (1010, 865, 1345, 995)
rounded_box(note3, colors["red_light"], "#FCA5A5", radius=18, width=2)
center_text(note3, ["输出含义", "每个时间步预测", "下一个 token 的概率"], fill=colors["red"], line_gap=5)
arrow((1435, 835), (1345, 925), colors["red"], width=4)

legend = (1010, 430, 1345, 550)
d.rounded_rectangle(legend, radius=18, fill="#FFFFFF", outline="#CBD5E1", width=2)
d.text((1030, 448), "颜色说明", font=f_small, fill=colors["gray"])
d.rounded_rectangle((1030, 490, 1065, 520), radius=6, fill=colors["green_light"], outline=colors["green"], width=2)
d.text((1075, 489), "图像特征流", font=f_tiny, fill=colors["gray"])
d.rounded_rectangle((1190, 490, 1225, 520), radius=6, fill=colors["orange_light"], outline=colors["orange"], width=2)
d.text((1235, 489), "文本 token 流", font=f_tiny, fill=colors["gray"])

img.save(OUT_PATH, quality=95)
print(OUT_PATH)
