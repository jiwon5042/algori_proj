#!/usr/bin/env python3
"""Generate report-ready plots from the N-Queens benchmark CSV files."""

from pathlib import Path

import matplotlib.pyplot as plt
import pandas as pd


ROOT = Path(__file__).resolve().parents[1]
RESULTS = ROOT / "results"


def load_results(filename: str) -> pd.DataFrame:
    path = RESULTS / filename
    if not path.is_file():
        raise FileNotFoundError(f"Missing benchmark data: {path}. Run `make benchmark` first.")
    frame = pd.read_csv(path)
    required = {"algorithm", "n", "status", "trimmed_mean_ms", "avg_transitions"}
    missing = required.difference(frame.columns)
    if missing:
        raise ValueError(f"{path} is missing columns: {', '.join(sorted(missing))}")
    return frame


def add_timeout_markers(ax, frame: pd.DataFrame, *, x_log: bool = False) -> None:
    timed_out = frame[frame["status"] == "TIMEOUT"]
    if timed_out.empty:
        return
    y = pd.to_numeric(timed_out["timeout_ms"], errors="coerce").fillna(10000)
    y = y.clip(lower=1)
    ax.scatter(
        timed_out["n"],
        y,
        marker="X",
        s=65,
        color="black",
        zorder=5,
        label="Timeout",
    )
    if x_log:
        ax.set_xscale("log")


def plot_track_a(frame: pd.DataFrame) -> None:
    fig, ax = plt.subplots(figsize=(9, 5.5))
    for algorithm, group in frame.groupby("algorithm", sort=False):
        complete = group[group["status"] == "COMPLETED"].copy()
        complete["trimmed_mean_ms"] = pd.to_numeric(
            complete["trimmed_mean_ms"], errors="coerce"
        )
        complete = complete.dropna(subset=["trimmed_mean_ms"])
        if not complete.empty:
            ax.plot(
                complete["n"],
                complete["trimmed_mean_ms"].clip(lower=1e-6),
                marker="o",
                linewidth=2,
                label=algorithm,
            )
    add_timeout_markers(ax, frame)
    ax.set_yscale("log")
    ax.set_xlabel("Board size N")
    ax.set_ylabel("Trimmed mean runtime (ms)")
    ax.set_title("Track A: All-solutions runtime")
    ax.grid(True, which="both", linestyle="--", alpha=0.35)
    ax.legend()
    fig.tight_layout()
    fig.savefig(RESULTS / "track_a_time.png", dpi=300)
    plt.close(fig)


def plot_track_b_time(frame: pd.DataFrame) -> None:
    fig, ax = plt.subplots(figsize=(9, 5.5))
    for algorithm, group in frame.groupby("algorithm", sort=False):
        complete = group[group["status"] == "COMPLETED"].copy()
        complete["trimmed_mean_ms"] = pd.to_numeric(
            complete["trimmed_mean_ms"], errors="coerce"
        )
        complete = complete.dropna(subset=["trimmed_mean_ms"])
        if not complete.empty:
            ax.plot(
                complete["n"],
                complete["trimmed_mean_ms"].clip(lower=1e-6),
                marker="o",
                linewidth=2,
                label=algorithm,
            )
    add_timeout_markers(ax, frame, x_log=True)
    ax.set_xscale("log")
    ax.set_yscale("log")
    ax.set_xlabel("Board size N (log scale)")
    ax.set_ylabel("Trimmed mean runtime (ms, log scale)")
    ax.set_title("Track B: Single-solution runtime")
    ax.grid(True, which="both", linestyle="--", alpha=0.35)
    ax.legend()
    fig.tight_layout()
    fig.savefig(RESULTS / "track_b_time.png", dpi=300)
    plt.close(fig)


def plot_track_b_transitions(frame: pd.DataFrame) -> None:
    fig, ax = plt.subplots(figsize=(9, 5.5))
    for algorithm, group in frame.groupby("algorithm", sort=False):
        group = group.copy()
        group["avg_transitions"] = pd.to_numeric(
            group["avg_transitions"], errors="coerce"
        )
        group = group.dropna(subset=["avg_transitions"])
        group = group[group["avg_transitions"] > 0]
        if not group.empty:
            ax.plot(
                group["n"],
                group["avg_transitions"],
                marker="o",
                linewidth=2,
                label=algorithm,
            )
    ax.set_yscale("log")
    ax.set_xlabel("Board size N")
    ax.set_ylabel("Average state transitions (log scale)")
    ax.set_title("Track B: Search effort")
    ax.grid(True, which="both", linestyle="--", alpha=0.35)
    ax.legend()
    fig.tight_layout()
    fig.savefig(RESULTS / "track_b_transitions.png", dpi=300)
    plt.close(fig)


def main() -> None:
    RESULTS.mkdir(parents=True, exist_ok=True)
    track_a = load_results("track_a_all.csv")
    track_b = load_results("track_b_single.csv")
    plot_track_a(track_a)
    plot_track_b_time(track_b)
    plot_track_b_transitions(track_b)
    print(f"Saved three 300 DPI plots in {RESULTS}")


if __name__ == "__main__":
    main()
