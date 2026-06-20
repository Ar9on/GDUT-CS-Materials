from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont


def histogram_equalization(gray: np.ndarray) -> np.ndarray:
    """对灰度图进行直方图均衡化。"""
    hist = np.bincount(gray.ravel(), minlength=256)
    cdf = hist.cumsum()
    cdf_min = cdf[hist > 0][0]

    lut = np.round((cdf - cdf_min) / (gray.size - cdf_min) * 255)
    lut = np.clip(lut, 0, 255).astype(np.uint8)
    return lut[gray]


def basic_lbp(gray: np.ndarray) -> np.ndarray:
    """计算 3x3 基本 LBP 特征图。"""
    h, w = gray.shape
    lbp = np.zeros((h - 2, w - 2), dtype=np.uint8)

    offsets = [
        (-1, -1), (-1, 0), (-1, 1), (0, 1),
        (1, 1), (1, 0), (1, -1), (0, -1),
    ]

    for y in range(1, h - 1):
        for x in range(1, w - 1):
            center = gray[y, x]
            value = 0
            for i, (dy, dx) in enumerate(offsets):
                if gray[y + dy, x + dx] >= center:
                    value += 2 ** i
            lbp[y - 1, x - 1] = value

    return lbp


def draw_compare(original: np.ndarray, equalized: np.ndarray, lbp: np.ndarray, save_path: Path) -> None:
    """生成原图、均衡化结果、LBP 结果的横向对比图。"""
    original_img = Image.fromarray(original).resize((240, 240))
    equalized_img = Image.fromarray(equalized).resize((240, 240))

    lbp_vis = (lbp.astype(np.float32) / max(1, lbp.max()) * 255).astype(np.uint8)
    lbp_img = Image.fromarray(lbp_vis).resize((240, 240))

    canvas = Image.new("RGB", (780, 300), "white")
    draw = ImageDraw.Draw(canvas)
    try:
        font = ImageFont.truetype("simhei.ttf", 18)
    except OSError:
        font = ImageFont.load_default()

    items = [
        ("原始灰度图", original_img),
        ("直方图均衡化", equalized_img),
        ("LBP 特征图", lbp_img),
    ]
    for i, (title, img) in enumerate(items):
        x = 20 + i * 260
        draw.text((x + 65, 14), title, fill=(0, 0, 0), font=font)
        canvas.paste(img.convert("RGB"), (x, 50))
        draw.rectangle((x, 50, x + 240, 290), outline=(180, 180, 180), width=1)

    canvas.save(save_path)


def process_image(image_path: str, output_dir: str = "outputs") -> None:
    image_path = Path(image_path)
    output_dir = Path(output_dir)
    output_dir.mkdir(parents=True, exist_ok=True)

    gray = np.array(Image.open(image_path).convert("L"))
    equalized = histogram_equalization(gray)
    lbp = basic_lbp(gray)

    Image.fromarray(gray).save(output_dir / "01_gray.png")
    Image.fromarray(equalized).save(output_dir / "02_equalized.png")

    lbp_vis = (lbp.astype(np.float32) / max(1, lbp.max()) * 255).astype(np.uint8)
    Image.fromarray(lbp_vis).save(output_dir / "03_lbp.png")
    draw_compare(gray, equalized, lbp, output_dir / "04_compare.png")

    print("处理完成，结果已保存到：", output_dir.resolve())
    print("灰度图：", output_dir / "01_gray.png")
    print("均衡化结果：", output_dir / "02_equalized.png")
    print("LBP 结果：", output_dir / "03_lbp.png")
    print("对比图：", output_dir / "04_compare.png")


if __name__ == "__main__":
    # 将这里替换为你的真实图片路径，例如 r"D:\test\face.jpg"
    process_image("input.jpg", "outputs")
