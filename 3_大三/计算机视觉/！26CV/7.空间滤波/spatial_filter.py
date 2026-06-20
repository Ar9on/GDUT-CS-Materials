from __future__ import annotations

import numpy as np


def spatial_filter(image_matrix, filter_type: str, kernel_size: int = 3):
    """Apply a spatial filter to a 2-D gray image matrix.

    Parameters
    ----------
    image_matrix:
        Two-dimensional image matrix.
    filter_type:
        One of "mean", "max", "min", "median", "laplacian".
    kernel_size:
        Window size for mean/max/min/median filters. It must be odd.

    Returns
    -------
    numpy.ndarray
        Filtered image matrix.
    """
    image = np.asarray(image_matrix, dtype=np.float64)
    if image.ndim != 2:
        raise ValueError("image_matrix must be a two-dimensional matrix")

    name = filter_type.strip().lower()
    if name in {"mean", "average", "均值滤波"}:
        reducer = np.mean
    elif name in {"max", "maximum", "最大值滤波"}:
        reducer = np.max
    elif name in {"min", "minimum", "最小值滤波"}:
        reducer = np.min
    elif name in {"median", "中值滤波"}:
        reducer = np.median
    elif name in {"laplacian", "laplace", "拉普拉斯", "laplacian算子"}:
        return _laplacian_sharpen(image)
    else:
        raise ValueError(f"Unknown filter_type: {filter_type}")

    if kernel_size % 2 == 0 or kernel_size < 1:
        raise ValueError("kernel_size must be a positive odd number")

    radius = kernel_size // 2
    padded = np.pad(image, radius, mode="edge")
    output = np.zeros_like(image, dtype=np.float64)

    for row in range(image.shape[0]):
        for col in range(image.shape[1]):
            window = padded[row : row + kernel_size, col : col + kernel_size]
            output[row, col] = reducer(window)

    return output


def _laplacian_sharpen(image: np.ndarray):
    """Sharpen an image with the 4-neighbor Laplacian operator."""
    kernel = np.array(
        [
            [0, -1, 0],
            [-1, 4, -1],
            [0, -1, 0],
        ],
        dtype=np.float64,
    )
    padded = np.pad(image, 1, mode="edge")
    laplacian = np.zeros_like(image, dtype=np.float64)

    for row in range(image.shape[0]):
        for col in range(image.shape[1]):
            window = padded[row : row + 3, col : col + 3]
            laplacian[row, col] = np.sum(window * kernel)

    sharpened = image + laplacian
    return np.clip(sharpened, 0, 255)


if __name__ == "__main__":
    sample = np.array(
        [
            [10, 10, 10, 10],
            [10, 80, 80, 10],
            [10, 80, 80, 10],
            [10, 10, 10, 10],
        ],
        dtype=np.float64,
    )
    print(spatial_filter(sample, "mean", 3))
