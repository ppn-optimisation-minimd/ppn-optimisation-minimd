import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.patches import Patch
import numpy as np
from PIL import Image

methods = [
    "MiniMD",
    "MiniMD opti",
    "MiniMD\nopti LLM",
    "SosieMD",
    "SosieMD\nopti LLM",
]

temps = [47.53, 44.05, 11.13, 16.91, 8.48]
efficacite = [59.9, 74.9, 92.2, 76.5, 93.5]
complexite = [1.17, 1.48, 1.02, 2.08, 1.02]

colors = ["#7F7F7F", "#56B4E9", "#0072B2", "#E69F00", "#D55E00"]
hatches = ["", "", "//", "//", "//"]

x = np.arange(len(methods))
base_t = temps[0]

labels_temps = [f"{temps[0]:.2f}"] + [
    f"{v:.2f}\n({base_t / v:.1f}×)" for v in temps[1:]
]
labels_eff = [f"{v:.1f}%" for v in efficacite]
labels_comp = [f"{v:.2f}" for v in complexite]

panels = [
    ("comparaison_temps.png", temps, "Temps d'exécution (s)", (0, 58), labels_temps, None),
    ("comparaison_array_access.png", efficacite, "Efficacité accès tableaux (%)", (0, 109), labels_eff, 100),
    ("comparaison_flot.png", complexite, "Complexité du flot", (1, 2.3), labels_comp, None),
]

legend_handles = [
    Patch(
        facecolor="white",
        edgecolor="#222222",
        linewidth=0.7,
        hatch="//",
        label="Généré et/ou optimisé par LLM",
    )
]

def measure_margins(path):
    arr = np.array(Image.open(path).convert("RGB"))
    non_white = np.any(arr < 250, axis=2)
    rows = np.where(non_white.any(axis=1))[0]
    cols = np.where(non_white.any(axis=0))[0]
    h, w, _ = arr.shape
    return w, h, int(rows[0]), int(h - 1 - rows[-1]), int(cols[0]), int(w - 1 - cols[-1])

for filename, vals, title, ylim, lbls, hline_val in panels:
    fig, ax = plt.subplots(figsize=(6, 4))
    bars = ax.bar(x, vals, width=0.65, color=colors, edgecolor="#222222", linewidth=0.7)
    for bar, h in zip(bars, hatches):
        if h:
            bar.set_hatch(h)

    ax.set_title(title, fontsize=11, pad=10)
    ax.set_ylim(*ylim)
    ax.set_xticks(x)
    ax.set_xticklabels(methods, fontsize=8.5)
    ax.grid(axis="y", linestyle=":", alpha=0.6)
    ax.set_axisbelow(True)
    ax.spines["top"].set_visible(False)
    ax.spines["right"].set_visible(False)
    bar_labels = ax.bar_label(bars, labels=lbls, padding=2.5, fontsize=7.8)

    if hline_val is not None:
        ax.axhline(hline_val, color="#666666", linestyle="--", linewidth=0.8, zorder=1)
        for txt in bar_labels:
            txt.set_zorder(3)
            txt.set_bbox(dict(facecolor="white", edgecolor="none", pad=0.8, alpha=0.9))

    leg = ax.legend(
        handles=legend_handles,
        loc="upper center",
        bbox_to_anchor=(0.5, -0.14),
        frameon=False,
        fontsize=9.5,
        handlelength=2.4,
        handleheight=1.2,
        borderpad=0.0,
        borderaxespad=0.0,
    )

    plt.tight_layout(rect=[0.01, 0.0, 0.99, 0.985])
    fig.canvas.draw()
    pos = ax.get_position()
    fig.subplots_adjust(left=pos.x0, right=pos.x1, bottom=0.165, top=pos.y1)
    fig.canvas.draw()
    renderer = fig.canvas.get_renderer()
    leg_bbox = leg.get_window_extent(renderer)
    xtick_bboxes = [t.get_window_extent(renderer) for t in ax.get_xticklabels()]
    min_xtick_y0 = min(b.y0 for b in xtick_bboxes)

    fig.savefig(filename, dpi=300)
    plt.close(fig)

    w, h, top_px, bot_px, left_px, right_px = measure_margins(filename)