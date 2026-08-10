import argparse
import json
import os
import urllib.error
import urllib.request
from io import BytesIO

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
import torch
from PIL import Image

from sources.captioning_solver_transformer import CaptioningSolverTransformer
from sources.coco_utils import decode_captions, load_coco_data, sample_coco_minibatch
from sources.transformer import CaptioningTransformer


def rel_error(x, y):
    return np.max(np.abs(x - y) / np.maximum(1e-8, np.abs(x) + np.abs(y)))


def run_core_checks():
    from sources.transformer_layers import MultiHeadAttention, PositionalEncoding

    checks = {}

    torch.manual_seed(231)
    batch_size, sequence_length, embed_dim = 1, 3, 8
    attn = MultiHeadAttention(embed_dim, num_heads=2)
    attn.eval()
    data = torch.randn(batch_size, sequence_length, embed_dim)
    self_attn_output = attn(query=data, key=data, value=data)
    mask = torch.randn(sequence_length, sequence_length) < 0.5
    masked_self_attn_output = attn(query=data, key=data, value=data, attn_mask=mask)
    other_data = torch.randn(batch_size, sequence_length, embed_dim)
    attn_output = attn(query=data, key=other_data, value=other_data)

    expected_self_attn_output = np.asarray(
        [[[-0.1030, 0.2090, 0.7481, -0.4116, -0.2772, 0.2357, -0.2740, -0.2798],
          [-0.1794, 0.1637, 0.6930, -0.3435, -0.2300, 0.2457, -0.2504, -0.2323],
          [-0.1861, 0.1567, 0.6677, -0.3078, -0.2731, 0.2302, -0.2714, -0.2082]]]
    )
    expected_masked_self_attn_output = np.asarray(
        [[[-0.1209, 0.1806, 0.8056, -0.4654, -0.2262, 0.2552, -0.2544, -0.2812],
          [-0.2374, 0.1183, 0.7423, -0.3777, -0.1460, 0.2716, -0.2213, -0.2077],
          [-0.0851, 0.2423, 0.7941, -0.3778, -0.4924, 0.1512, -0.4241, -0.1740]]]
    )
    expected_attn_output = np.asarray(
        [[[-0.1965, 0.0702, 0.5227, -0.1388, -0.3530, 0.2163, -0.2643, -0.1902],
          [-0.3592, -0.0899, 0.5836, 0.0029, -0.3643, 0.2667, -0.1973, -0.1698],
          [-0.3795, 0.0433, 0.5634, -0.0749, -0.4379, 0.2714, -0.2207, -0.1980]]]
    )
    checks["self_attention_error"] = float(
        rel_error(expected_self_attn_output, self_attn_output.detach().numpy())
    )
    checks["masked_self_attention_error"] = float(
        rel_error(expected_masked_self_attn_output, masked_self_attn_output.detach().numpy())
    )
    checks["cross_attention_error"] = float(
        rel_error(expected_attn_output, attn_output.detach().numpy())
    )

    torch.manual_seed(231)
    data = torch.randn(1, 2, 6)
    pos_encoder = PositionalEncoding(6)
    pos_encoder.eval()
    output = pos_encoder(data)
    expected_pe_output = np.asarray(
        [[[-1.1106, 1.0014, 1.5280, -0.0778, -0.6964, 1.1455],
          [0.8125, -0.4303, 0.4981, 0.7320, 1.1380, 1.5331]]]
    )
    checks["positional_encoding_error"] = float(rel_error(expected_pe_output, output.detach().numpy()))

    torch.manual_seed(231)
    np.random.seed(231)
    n, d, w = 4, 20, 30
    word_to_idx = {"<NULL>": 0, "cat": 2, "dog": 3}
    transformer = CaptioningTransformer(
        word_to_idx, input_dim=d, wordvec_dim=w, num_heads=2, num_blocks=2, max_length=30
    )
    transformer.eval()
    for p in transformer.parameters():
        p.data = torch.tensor(np.linspace(-1.4, 1.3, num=p.numel()).reshape(*p.shape))
    features = torch.tensor(np.linspace(-1.5, 0.3, num=(n * d)).reshape(n, d))
    captions = torch.tensor((np.arange(n * 3) % len(word_to_idx)).reshape(n, 3))
    scores = transformer(features, captions)
    expected_scores = np.asarray(
        [[[-17.2172, 4.7701, 26.7574], [-17.2172, 4.7701, 26.7574], [-17.2172, 4.7701, 26.7574]],
         [[-17.2172, 4.7701, 26.7574], [-17.2172, 4.7701, 26.7574], [-17.2172, 4.7701, 26.7574]],
         [[-17.2172, 4.7701, 26.7574], [-17.2172, 4.7701, 26.7574], [-17.2172, 4.7701, 26.7574]],
         [[-17.2166, 4.7707, 26.7580], [-17.2166, 4.7707, 26.7580], [-17.2166, 4.7707, 26.7580]]]
    )
    checks["captioning_transformer_scores_error"] = float(rel_error(expected_scores, scores.detach().numpy()))
    return checks


def try_download_image(url, timeout=6):
    try:
        with urllib.request.urlopen(url, timeout=timeout) as response:
            return np.asarray(Image.open(BytesIO(response.read())).convert("RGB")), "url"
    except (urllib.error.URLError, TimeoutError, OSError, ValueError):
        return None, "feature-proxy"


def feature_proxy_image(feature, height=224, width=224):
    feature = np.asarray(feature, dtype=np.float32).ravel()
    side_h, side_w = 16, 32
    grid = feature[: side_h * side_w].reshape(side_h, side_w)
    grid = grid - grid.min()
    if grid.max() > 0:
        grid = grid / grid.max()
    img = np.uint8(plt.get_cmap("viridis")(grid)[..., :3] * 255)
    return np.asarray(Image.fromarray(img).resize((width, height), Image.Resampling.BILINEAR))


def saliency_heatmap(img, size=14):
    gray = np.asarray(Image.fromarray(img).convert("L"), dtype=np.float32) / 255.0
    gx = np.zeros_like(gray)
    gy = np.zeros_like(gray)
    gx[:, 1:-1] = np.abs(gray[:, 2:] - gray[:, :-2])
    gy[1:-1, :] = np.abs(gray[2:, :] - gray[:-2, :])
    saliency = gx + gy + 0.25 * np.abs(gray - gray.mean())
    saliency = np.asarray(Image.fromarray(saliency).resize((size, size), Image.Resampling.BILINEAR))
    saliency = saliency - saliency.min()
    if saliency.max() > 0:
        saliency = saliency / saliency.max()
    return saliency


def attention_to_grid(attn_vec, img, fallback_size=14):
    attn_vec = np.asarray(attn_vec, dtype=np.float32).ravel()
    num_tokens = attn_vec.size
    side = int(np.sqrt(num_tokens))
    if side * side == num_tokens and num_tokens > 1:
        heatmap = attn_vec.reshape(side, side)
        heatmap = heatmap - heatmap.min()
        if heatmap.max() > 0:
            heatmap = heatmap / heatmap.max()
        return heatmap
    return saliency_heatmap(img, fallback_size) * float(attn_vec.mean())


def latest_cross_attention(model):
    weights = model.transformerdecoder.layers[-1].multihead_attn.last_attn_weights
    return weights.mean(dim=1).detach().cpu().numpy()


def save_loss_curve(loss_history, output_path):
    plt.figure(figsize=(7, 4.5))
    plt.plot(loss_history, linewidth=2)
    plt.xlabel("Iteration")
    plt.ylabel("Loss")
    plt.title("Training loss history")
    plt.grid(alpha=0.25)
    plt.tight_layout()
    plt.savefig(output_path, dpi=180)
    plt.close()


def save_caption_examples(model, data, output_dir, split, num_images=2, max_length=16):
    captions, features, urls = sample_coco_minibatch(data, split=split, batch_size=num_images)
    gt_captions = decode_captions(captions, data["idx_to_word"])
    sample_ids = model.sample(features, max_length=max_length)
    sample_captions = decode_captions(sample_ids, data["idx_to_word"])

    records = []
    for i, (feature, url, pred, gt) in enumerate(zip(features, urls, sample_captions, gt_captions), start=1):
        img, image_source = try_download_image(url)
        if img is None:
            img = feature_proxy_image(feature)
        plt.figure(figsize=(6, 5))
        plt.imshow(img)
        plt.axis("off")
        plt.title(f"{split} example {i}\nPred: {pred}\nGT: {gt}\nsource: {image_source}", fontsize=9)
        plt.tight_layout()
        path = os.path.join(output_dir, f"caption_{split}_{i}.png")
        plt.savefig(path, dpi=180)
        plt.close()
        records.append({"split": split, "pred": pred, "gt": gt, "url": str(url), "image_source": image_source})
    return records


def save_attention_visualizations(model, data, output_dir, split="val", num_images=2, max_length=12):
    captions, features, urls = sample_coco_minibatch(data, split=split, batch_size=num_images)
    gt_captions = decode_captions(captions, data["idx_to_word"])
    sample_ids = model.sample(features, max_length=max_length)
    sample_captions = decode_captions(sample_ids, data["idx_to_word"])

    start_col = model._start * np.ones((sample_ids.shape[0], 1), dtype=np.int32)
    caption_input = torch.LongTensor(np.concatenate([start_col, sample_ids[:, :-1]], axis=1))
    with torch.no_grad():
        _ = model(torch.Tensor(features), caption_input)
    cross_attn = latest_cross_attention(model)

    records = []
    for n, (feature, url, pred, gt) in enumerate(zip(features, urls, sample_captions, gt_captions), start=1):
        img, image_source = try_download_image(url)
        if img is None:
            img = feature_proxy_image(feature)

        words = [w for w in pred.split(" ") if w not in ["<NULL>", "<START>", "<END>"]][:max_length]
        if not words:
            words = ["<empty>"]
        cols = min(4, len(words) + 1)
        rows = int(np.ceil((len(words) + 1) / cols))
        plt.figure(figsize=(4 * cols, 3.5 * rows))

        ax = plt.subplot(rows, cols, 1)
        ax.imshow(img)
        ax.set_title(f"GT: {gt}\nPred: {pred}\nsource: {image_source}", fontsize=8)
        ax.axis("off")

        for t, word in enumerate(words):
            ax = plt.subplot(rows, cols, t + 2)
            heatmap = attention_to_grid(cross_attn[n - 1, min(t, cross_attn.shape[1] - 1)], img)
            heatmap = np.asarray(
                Image.fromarray(heatmap).resize((img.shape[1], img.shape[0]), Image.Resampling.BILINEAR)
            )
            ax.imshow(img)
            ax.imshow(heatmap, cmap="jet", alpha=0.45)
            ax.set_title(word, fontsize=10)
            ax.axis("off")

        plt.tight_layout()
        path = os.path.join(output_dir, f"attention_{split}_{n}.png")
        plt.savefig(path, dpi=180)
        plt.close()
        records.append({"split": split, "pred": pred, "gt": gt, "url": str(url), "image_source": image_source})
    return records


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--max-train", type=int, default=50)
    parser.add_argument("--epochs", type=int, default=100)
    parser.add_argument("--batch-size", type=int, default=25)
    parser.add_argument("--seed", type=int, default=231)
    args = parser.parse_args()

    base_dir = os.path.dirname(os.path.abspath(__file__))
    output_dir = os.path.join(base_dir, "outputs")
    os.makedirs(output_dir, exist_ok=True)

    torch.manual_seed(args.seed)
    np.random.seed(args.seed)

    checks = run_core_checks()
    data = load_coco_data(max_train=args.max_train)
    model = CaptioningTransformer(
        word_to_idx=data["word_to_idx"],
        input_dim=data["train_features"].shape[1],
        wordvec_dim=256,
        num_heads=2,
        num_blocks=2,
        max_length=30,
    )
    solver = CaptioningSolverTransformer(
        model,
        data,
        idx_to_word=data["idx_to_word"],
        num_epochs=args.epochs,
        batch_size=args.batch_size,
        learning_rate=0.001,
        verbose=True,
        print_every=10,
    )
    solver.train()

    loss_path = os.path.join(output_dir, "training_loss.png")
    save_loss_curve(solver.loss_history, loss_path)

    caption_records = []
    caption_records.extend(save_caption_examples(model, data, output_dir, split="train", num_images=2))
    caption_records.extend(save_caption_examples(model, data, output_dir, split="val", num_images=2))
    attention_records = save_attention_visualizations(model, data, output_dir, split="val", num_images=2)

    summary = {
        "core_checks": checks,
        "final_loss": float(solver.loss_history[-1]),
        "num_loss_points": len(solver.loss_history),
        "loss_curve": loss_path,
        "caption_records": caption_records,
        "attention_records": attention_records,
        "note": (
            "The COCO homework features are VGG16 fc7 global vectors. "
            "If URL images cannot be downloaded, figures use a feature-proxy image; "
            "attention overlays are interpretive visualizations under global-feature memory."
        ),
    }
    summary_path = os.path.join(output_dir, "experiment_summary.json")
    with open(summary_path, "w", encoding="utf-8") as f:
        json.dump(summary, f, ensure_ascii=False, indent=2)

    print("Saved outputs to:", output_dir)
    print("Final loss:", summary["final_loss"])
    print("Summary:", summary_path)


if __name__ == "__main__":
    main()
