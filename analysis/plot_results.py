#!/usr/bin/env python3
"""Generate graphs for the mixed data-center TCP experiment."""

from __future__ import annotations

import argparse
import csv
from collections import defaultdict
from pathlib import Path
from statistics import mean


def require_matplotlib():
    try:
        import matplotlib.pyplot as plt
    except ImportError as exc:
        raise SystemExit(
            "matplotlib is required for plotting. Install it with `python3 -m pip install matplotlib`."
        ) from exc
    return plt


def read_summary(path: Path) -> list[dict[str, str]]:
    if not path.exists():
        raise SystemExit(f"Summary CSV not found: {path}")

    with path.open(newline="") as csv_file:
        return list(csv.DictReader(csv_file))


def combo_label(row: dict[str, str]) -> str:
    return f"{row['protocol']} + {row['queue_type']}"


def grouped_metric(rows: list[dict[str, str]], metric: str) -> tuple[list[str], list[float]]:
    grouped: dict[str, list[float]] = defaultdict(list)
    for row in rows:
        grouped[combo_label(row)].append(float(row[metric]))

    labels = sorted(grouped)
    values = [mean(grouped[label]) for label in labels]
    return labels, values


def bar_chart(rows: list[dict[str, str]], metric: str, title: str, ylabel: str, output: Path) -> None:
    plt = require_matplotlib()
    labels, values = grouped_metric(rows, metric)

    fig, ax = plt.subplots(figsize=(10, 5))
    ax.bar(labels, values)
    ax.set_title(title)
    ax.set_ylabel(ylabel)
    ax.set_xlabel("TCP protocol + queue")
    ax.tick_params(axis="x", rotation=25)
    ax.grid(axis="y", alpha=0.3)
    fig.tight_layout()
    fig.savefig(output, dpi=160)
    plt.close(fig)


def dual_axis_bar_chart(
    rows: list[dict[str, str]],
    left_metric: str,
    right_metric: str,
    title: str,
    left_label: str,
    right_label: str,
    output: Path,
) -> None:
    plt = require_matplotlib()
    labels, left_values = grouped_metric(rows, left_metric)
    right_labels, right_values = grouped_metric(rows, right_metric)
    if labels != right_labels:
        raise SystemExit("Metric labels do not align for dual-axis chart")

    x_positions = list(range(len(labels)))
    width = 0.38

    fig, left_ax = plt.subplots(figsize=(11, 5.5))
    right_ax = left_ax.twinx()

    left_bars = left_ax.bar(
        [x - width / 2 for x in x_positions],
        left_values,
        width,
        label=left_label,
        color="#1f77b4",
    )
    right_bars = right_ax.bar(
        [x + width / 2 for x in x_positions],
        right_values,
        width,
        label=right_label,
        color="#ff7f0e",
    )

    left_ax.set_title(title)
    left_ax.set_ylabel(left_label)
    right_ax.set_ylabel(right_label)
    left_ax.set_xlabel("TCP protocol + queue")
    left_ax.set_xticks(x_positions)
    left_ax.set_xticklabels(labels, rotation=25, ha="right")
    left_ax.grid(axis="y", alpha=0.3)

    bars = [left_bars, right_bars]
    legend_labels = [bar.get_label() for bar in bars]
    left_ax.legend(bars, legend_labels, loc="upper left")
    fig.tight_layout()
    fig.savefig(output, dpi=160)
    plt.close(fig)


def normalized_mice_elephant_chart(rows: list[dict[str, str]], output: Path) -> None:
    plt = require_matplotlib()
    labels, mice_fct = grouped_metric(rows, "avg_mice_fct_ms")
    throughput_labels, elephant_throughput = grouped_metric(rows, "avg_elephant_throughput_mbps")
    if labels != throughput_labels:
        raise SystemExit("Metric labels do not align for normalized chart")

    max_fct = max(mice_fct)
    max_throughput = max(elephant_throughput)
    mice_score = [max_fct / value if value else 0.0 for value in mice_fct]
    elephant_score = [value / max_throughput if max_throughput else 0.0 for value in elephant_throughput]

    x_positions = list(range(len(labels)))
    width = 0.38

    fig, ax = plt.subplots(figsize=(11, 5.5))
    ax.bar(
        [x - width / 2 for x in x_positions],
        mice_score,
        width,
        label="Mice FCT score (higher is better)",
    )
    ax.bar(
        [x + width / 2 for x in x_positions],
        elephant_score,
        width,
        label="Elephant throughput score (higher is better)",
    )
    ax.set_title("Normalized Mice and Elephant Flow Trade-off")
    ax.set_ylabel("Normalized score")
    ax.set_xlabel("TCP protocol + queue")
    ax.set_xticks(x_positions)
    ax.set_xticklabels(labels, rotation=25, ha="right")
    ax.grid(axis="y", alpha=0.3)
    ax.legend()
    fig.tight_layout()
    fig.savefig(output, dpi=160)
    plt.close(fig)


def overall_score_chart(rows: list[dict[str, str]], output: Path) -> None:
    plt = require_matplotlib()
    labels = [combo_label(row) for row in rows]

    mice_fct = [float(row["avg_mice_fct_ms"]) for row in rows]
    throughput = [float(row["avg_elephant_throughput_mbps"]) for row in rows]
    loss_rate = [float(row["packet_loss_rate"]) for row in rows]
    latency = [float(row["avg_latency_ms"]) for row in rows]
    fairness = [float(row["fairness_index"]) for row in rows]

    min_fct = min(mice_fct)
    max_throughput = max(throughput)
    min_loss = min(loss_rate)
    min_latency = min(latency)

    scores = []
    for fct, thr, loss, delay, fair in zip(mice_fct, throughput, loss_rate, latency, fairness):
        fct_score = min_fct / fct if fct else 0.0
        throughput_score = thr / max_throughput if max_throughput else 0.0
        loss_score = min_loss / loss if loss else 1.0
        latency_score = min_latency / delay if delay else 0.0
        scores.append((fct_score + throughput_score + loss_score + latency_score + fair) / 5.0)

    fig, ax = plt.subplots(figsize=(10, 5))
    ax.bar(labels, scores, color="#2ca02c")
    ax.set_title("Overall Performance Score")
    ax.set_ylabel("Normalized score (higher is better)")
    ax.set_xlabel("TCP protocol + queue")
    ax.tick_params(axis="x", rotation=25)
    ax.grid(axis="y", alpha=0.3)
    fig.tight_layout()
    fig.savefig(output, dpi=160)
    plt.close(fig)


def read_queue_trace(path: Path) -> tuple[list[float], list[float]]:
    times: list[float] = []
    queues: list[float] = []
    with path.open(newline="") as csv_file:
        reader = csv.DictReader(csv_file)
        for row in reader:
            times.append(float(row["time_s"]))
            queues.append(float(row["queue_occupancy_packets"]))
    return times, queues


def queue_plot(log_dir: Path, output: Path) -> None:
    plt = require_matplotlib()
    queue_files = sorted(log_dir.glob("queue_*.csv"))
    if not queue_files:
        return

    fig, ax = plt.subplots(figsize=(10, 5))
    for path in queue_files[:8]:
        times, queues = read_queue_trace(path)
        label = path.stem.removeprefix("queue_").replace("_run", " run ")
        ax.plot(times, queues, label=label, linewidth=1.5)

    ax.set_title("Bottleneck Queue Occupancy Over Time")
    ax.set_xlabel("Time (s)")
    ax.set_ylabel("Queue occupancy (packets)")
    ax.grid(alpha=0.3)
    ax.legend(fontsize="small")
    fig.tight_layout()
    fig.savefig(output, dpi=160)
    plt.close(fig)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--summary", default="results/results_summary.csv", help="Summary CSV path")
    parser.add_argument("--logs", default="results/logs", help="Directory containing queue traces")
    parser.add_argument("--output", default="analysis/graphs", help="Output graph directory")
    args = parser.parse_args()

    summary_path = Path(args.summary)
    log_dir = Path(args.logs)
    output_dir = Path(args.output)
    output_dir.mkdir(parents=True, exist_ok=True)

    rows = read_summary(summary_path)
    if not rows:
        raise SystemExit(f"No rows found in {summary_path}")

    bar_chart(
        rows,
        "avg_mice_fct_ms",
        "Average Mice Flow Completion Time",
        "FCT (ms)",
        output_dir / "avg_mice_fct_ms.png",
    )
    bar_chart(
        rows,
        "p95_mice_fct_ms",
        "95th Percentile Mice Flow Completion Time",
        "FCT (ms)",
        output_dir / "p95_mice_fct_ms.png",
    )
    bar_chart(
        rows,
        "avg_elephant_throughput_mbps",
        "Average Elephant Throughput",
        "Throughput (Mbps)",
        output_dir / "avg_elephant_throughput_mbps.png",
    )
    bar_chart(
        rows,
        "packet_loss_count",
        "Packet Loss Count",
        "Packets",
        output_dir / "packet_loss_count.png",
    )
    bar_chart(
        rows,
        "fairness_index",
        "Jain Fairness Index",
        "Fairness index",
        output_dir / "fairness_index.png",
    )
    bar_chart(
        rows,
        "packet_loss_rate",
        "Packet Loss Rate",
        "Loss rate",
        output_dir / "packet_loss_rate.png",
    )
    bar_chart(
        rows,
        "avg_queue_occupancy",
        "Average Bottleneck Queue Occupancy",
        "Queue occupancy (packets)",
        output_dir / "avg_queue_occupancy.png",
    )
    bar_chart(
        rows,
        "avg_latency_ms",
        "Average Latency",
        "Latency (ms)",
        output_dir / "avg_latency_ms.png",
    )
    dual_axis_bar_chart(
        rows,
        "avg_mice_fct_ms",
        "avg_elephant_throughput_mbps",
        "Side-by-Side Mice FCT and Elephant Throughput",
        "Average mice FCT (ms)",
        "Average elephant throughput (Mbps)",
        output_dir / "mice_fct_vs_elephant_throughput.png",
    )
    normalized_mice_elephant_chart(rows, output_dir / "normalized_mice_elephant_tradeoff.png")
    dual_axis_bar_chart(
        rows,
        "avg_latency_ms",
        "avg_jitter_ms",
        "Latency and Jitter by Combination",
        "Average latency (ms)",
        "Average jitter (ms)",
        output_dir / "latency_vs_jitter.png",
    )
    dual_axis_bar_chart(
        rows,
        "packet_loss_count",
        "avg_queue_occupancy",
        "Packet Loss and Average Queue Occupancy",
        "Packet loss count",
        "Average queue occupancy (packets)",
        output_dir / "loss_vs_queue_occupancy.png",
    )
    overall_score_chart(rows, output_dir / "overall_performance_score.png")
    queue_plot(log_dir, output_dir / "queue_occupancy_over_time.png")

    print(f"Wrote graphs to {output_dir}")


if __name__ == "__main__":
    main()
