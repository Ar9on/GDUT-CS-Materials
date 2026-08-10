from __future__ import annotations

import shutil
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont

from spatial_filter import spatial_filter


ROOT = Path(__file__).resolve().parent
OUT_DIR = ROOT / "outputs"


def find_source_image() -> Path:
    matches = sorted(ROOT.parent.glob("6.6.13*/K-means/fruit.jpg"))
    if not matches:
        raise FileNotFoundError("Could not find fruit.jpg under ../6.6.13*/K-means/")
    return matches[0]


def to_gray(image_path: Path, size=(360, 270)) -> np.ndarray:
    image = Image.open(image_path).convert("L")
    image.thumbnail(size)
    canvas = Image.new("L", size, 255)
    offset = ((size[0] - image.width) // 2, (size[1] - image.height) // 2)
    canvas.paste(image, offset)
    return np.asarray(canvas, dtype=np.float64)


def add_salt_pepper_noise(gray: np.ndarray, amount=0.08, seed=7) -> np.ndarray:
    rng = np.random.default_rng(seed)
    noisy = gray.copy()
    mask = rng.random(gray.shape)
    noisy[mask < amount / 2] = 0
    noisy[(mask >= amount / 2) & (mask < amount)] = 255
    return noisy


def normalize_laplacian_response(gray: np.ndarray) -> np.ndarray:
    padded = np.pad(gray, 1, mode="edge")
    kernel = np.array([[0, -1, 0], [-1, 4, -1], [0, -1, 0]], dtype=np.float64)
    response = np.zeros_like(gray)

    for row in range(gray.shape[0]):
        for col in range(gray.shape[1]):
            window = padded[row : row + 3, col : col + 3]
            response[row, col] = np.sum(window * kernel)

    response = np.abs(response)
    if response.max() > 0:
        response = response / response.max() * 255
    return response


def save_gray(array: np.ndarray, path: Path) -> None:
    image = Image.fromarray(np.clip(array, 0, 255).astype(np.uint8), mode="L")
    image.save(path)


def load_font(size=18):
    candidates = [
        Path("C:/Windows/Fonts/msyh.ttc"),
        Path("C:/Windows/Fonts/simhei.ttf"),
        Path("C:/Windows/Fonts/arial.ttf"),
    ]
    for candidate in candidates:
        if candidate.exists():
            return ImageFont.truetype(str(candidate), size=size)
    return ImageFont.load_default()


def make_grid(items, out_path: Path, cell_w=360, cell_h=270, label_h=34) -> None:
    font = load_font(18)
    cols = 3
    rows = int(np.ceil(len(items) / cols))
    grid = Image.new("RGB", (cols * cell_w, rows * (cell_h + label_h)), "white")
    draw = ImageDraw.Draw(grid)

    for index, (label, path) in enumerate(items):
        row, col = divmod(index, cols)
        x = col * cell_w
        y = row * (cell_h + label_h)
        img = Image.open(path).convert("RGB").resize((cell_w, cell_h))
        grid.paste(img, (x, y + label_h))
        draw.rectangle((x, y, x + cell_w, y + label_h), fill=(245, 247, 250))
        draw.text((x + 10, y + 6), label, font=font, fill=(20, 20, 20))

    grid.save(out_path)


def generate_images() -> dict[str, Path]:
    source_image = find_source_image()
    OUT_DIR.mkdir(exist_ok=True)
    shutil.copy2(source_image, OUT_DIR / "fruit_original_color.jpg")

    gray = to_gray(source_image)
    noisy = add_salt_pepper_noise(gray)

    results = {
        "original_gray": gray,
        "noise_salt_pepper": noisy,
        "mean_filter": spatial_filter(noisy, "mean", 3),
        "max_filter": spatial_filter(gray, "max", 3),
        "min_filter": spatial_filter(gray, "min", 3),
        "median_filter": spatial_filter(noisy, "median", 3),
        "laplacian_edge": normalize_laplacian_response(gray),
        "laplacian_sharpen": spatial_filter(gray, "laplacian", 3),
    }

    paths = {}
    for name, array in results.items():
        path = OUT_DIR / f"{name}.png"
        save_gray(array, path)
        paths[name] = path

    make_grid(
        [
            ("Original gray", paths["original_gray"]),
            ("Salt-pepper noise", paths["noise_salt_pepper"]),
            ("Mean filter", paths["mean_filter"]),
            ("Median filter", paths["median_filter"]),
            ("Laplacian edge", paths["laplacian_edge"]),
            ("Laplacian sharpen", paths["laplacian_sharpen"]),
        ],
        OUT_DIR / "spatial_filter_comparison.png",
    )
    make_grid(
        [
            ("Original gray", paths["original_gray"]),
            ("Max filter", paths["max_filter"]),
            ("Min filter", paths["min_filter"]),
        ],
        OUT_DIR / "max_min_filter_comparison.png",
    )
    return paths


def main() -> None:
    paths = generate_images()
    print(f"Saved images to: {OUT_DIR}")
    for path in paths.values():
        print(path)
    print(OUT_DIR / "spatial_filter_comparison.png")
    print(OUT_DIR / "max_min_filter_comparison.png")


if __name__ == "__main__":
    main()
