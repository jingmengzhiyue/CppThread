import argparse
import csv
import math
import subprocess
import sys
from pathlib import Path
from queue import Empty, Queue
from threading import Thread


MODES = {
    "one": ("1 thread", "#b6a7ee", "--"),
    "two": ("2 threads", "#83bdf0", "-"),
    "four": ("4 threads", "#63d8cb", "-."),
}


def checkpoints(stream):
    for row in csv.DictReader(stream):
        mode = row["mode"]
        if mode not in MODES:
            raise ValueError(f"unknown mode: {mode}")
        yield mode, (
            int(row["points"]), float(row["pi"]), float(row["ms"]),
            row["status"], float(row["tol"]),
        )


def main():
    parser = argparse.ArgumentParser(description="Show Monte Carlo pi checkpoints from 10_pi.")
    parser.add_argument("--out", type=Path, default=Path("build/pi.png"))
    parser.add_argument("--no-show", action="store_true", help="Save the plot without opening a window.")
    parser.add_argument("--run", nargs=argparse.REMAINDER, metavar="DEMO",
                        help="Run the demo directly. Put the executable and its options last.")
    args = parser.parse_args()
    if args.run == []:
        parser.error("--run needs the path to the 10_pi executable")

    import matplotlib

    if args.no_show:
        matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    ink = "#e6edf1"
    surface = "#1b2631"
    plt.rcParams.update({
        "font.size": 12, "text.color": ink, "axes.labelcolor": ink,
        "xtick.color": "#aab9c5", "ytick.color": "#aab9c5",
        "axes.edgecolor": "#aab9c5", "grid.color": "#aab9c5",
        "figure.facecolor": surface, "axes.facecolor": surface,
        "legend.facecolor": "#111820", "legend.edgecolor": "#435564",
    })
    fig, (samples, timing, comparison) = plt.subplots(
        1, 3, figsize=(15.5, 4.9), width_ratios=(1, 1.2, 0.85), layout="constrained",
    )
    # Agg 没有 GUI 事件循环，改用同步读取来生成完整的图。
    no_show = args.no_show or matplotlib.get_backend().lower() == "agg"
    if no_show and not args.no_show:
        print(f"Matplotlib is using Agg; saving the plot to {args.out}.", file=sys.stderr)
    for ax in (samples, timing):
        ax.axhline(math.pi, color=ink, linestyle=":", linewidth=1, label="True π")
        ax.grid(alpha=0.2)
        ax.set_ylabel("Estimated π")
        ax.ticklabel_format(axis="y", useOffset=False)
    samples.set_xlabel("Samples (millions)")
    timing.set_xlabel("Sampling time (ms)")

    labels = {mode: label for mode, (label, _, _) in MODES.items()}
    series = {mode: [] for mode in labels}
    sample_line, = samples.plot([], [], color=ink, marker=".")
    lines, targets = {}, {}
    for mode, (label, color, style) in MODES.items():
        lines[mode], = timing.plot([], [], color=color, linestyle=style, marker=".", label=label)
        targets[mode], = timing.plot([], [], color=color, marker="o", linestyle="none",
                                     markersize=9, markerfacecolor="none", markeredgewidth=2)
    title = fig.suptitle("Waiting for the first checkpoint…" if args.run and not no_show else "")
    band = None
    comparison.set_axis_off()
    comparison.set_title("Time comparison", loc="left", fontweight="bold")
    waiting = comparison.text(0.05, 0.5, "Shown after all three runs", transform=comparison.transAxes)

    def update_plot(active):
        nonlocal band
        rows = series[active or "one"]
        points, pi, _, status, tol = rows[-1]
        if band is None:
            band = [ax.axhspan(math.pi - tol, math.pi + tol, color="#24464a",
                               label="Tolerance band") for ax in (samples, timing)]
        sample_line.set_data([r[0] / 1e6 for r in rows], [r[1] for r in rows])
        sample_line.set_label(labels[active] if active else "Same samples (all modes)")
        samples.legend(loc="upper center", bbox_to_anchor=(0.5, -0.22), ncols=2,
                       borderaxespad=0, columnspacing=1)

        for mode, line in lines.items():
            history = series[mode]
            visible = active is None or mode == active
            line.set_data([r[2] for r in history], [r[1] for r in history])
            line.set_visible(visible)
            target = targets[mode]
            target.set_data([], [])
            if visible and history and history[-1][3] == "reached":
                target.set_data([history[-1][2]], [history[-1][1]])

        handles = [band[1], timing.lines[0]] + [
            line for line in lines.values() if line.get_visible()
        ]
        marker = next((target for target in targets.values() if len(target.get_xdata())), None)
        if marker is not None:
            marker.set_label("Target reached")
            handles.append(marker)
        timing.legend(handles=handles, loc="upper center", bbox_to_anchor=(0.5, -0.22), ncols=2,
                      borderaxespad=0, columnspacing=1)
        for ax in (samples, timing):
            ax.relim()
            ax.autoscale_view()

        if active:
            title.set_text(f"{labels[active]}   |   {points / 1e6:g}M samples   |   π ≈ {pi:.6f}   |   {status}")
        elif args.run and not no_show:
            title.set_text("1 vs 2 vs 4 threads")
        fig.canvas.draw_idle()

    def finish():
        if any(not rows or rows[-1][3] not in {"reached", "limit"} for rows in series.values()):
            raise ValueError("expected completed CSV for all three modes from 10_pi")
        update_plot(None)
        results = [rows[-1] for rows in series.values()]
        times = [row[2] for row in results]
        all_reached = all(row[3] == "reached" for row in results)
        ratios = [f"{times[0] / ms:.2f}x" for ms in times] if all_reached else [""] * len(times)
        waiting.remove()
        comparison.set_axis_on()
        comparison.set_title("Time to target" if all_reached else "Sampling time",
                             loc="left", fontweight="bold")
        bars = comparison.barh(list(labels.values()), times,
                               color=[color for _, color, _ in MODES.values()], height=0.5)
        comparison.set_ylim(len(times) - 0.58, -0.55)
        comparison.set_xlim(0, max(times) * 1.16)
        comparison.set_xlabel("Time (ms) · speedup vs 1 thread" if all_reached else "Sampling time (ms)")
        comparison.grid(axis="x", alpha=0.2)
        comparison.set_axisbelow(True)
        for bar, row, ratio in zip(bars, results, ratios):
            _, _, ms, status, _ = row
            detail = ratio if all_reached else status
            comparison.annotate(f"{ms:.1f} ms · {detail}", (0, bar.get_y()), xytext=(4, 3),
                                textcoords="offset points", va="bottom", color=ink)
        args.out.parent.mkdir(parents=True, exist_ok=True)
        fig.savefig(args.out, dpi=160)
        for label, row, ratio in zip(labels.values(), results, ratios):
            points, pi, ms, status, _ = row
            speed = f" | {ratio} vs 1 thread" if ratio else ""
            print(f"{label:<9} {status:<7} {points / 1e6:g}M | pi={pi:.6f} | {ms:.1f} ms{speed}", flush=True)

    if args.run and not no_show:
        # 直接读取子进程的管道，避开 Windows PowerShell 5.1 的原生管道缓冲。
        try:
            process = subprocess.Popen([*args.run, "--live"], stdout=subprocess.PIPE, text=True)
        except OSError as error:
            parser.error(f"could not start 10_pi: {error}")

        pending = Queue()

        def read():
            try:
                for point in checkpoints(process.stdout):
                    pending.put(point)
            except (KeyError, ValueError, OSError) as error:
                pending.put(error)
            finally:
                pending.put(None)

        errors = []

        def refresh():
            try:
                point = pending.get_nowait()
            except Empty:
                return True
            if point is None:
                try:
                    if process.wait():
                        raise ValueError(f"10_pi exited with status {process.returncode}")
                    finish()
                except (ValueError, OSError) as error:
                    errors.append(str(error))
                    plt.close(fig)
                return False
            if isinstance(point, Exception):
                errors.append(f"invalid CSV from 10_pi: {point}")
                plt.close(fig)
                return False
            mode, row = point
            series[mode].append(row)
            update_plot(mode)
            return True

        reader = Thread(target=read)
        reader.start()
        timer = fig.canvas.new_timer(interval=80)
        timer.add_callback(refresh)
        timer.start()
        try:
            plt.show(block=True)
        finally:
            timer.stop()
            if process.poll() is None:
                process.terminate()
            reader.join()
            process.stdout.close()
            process.wait()
        if errors:
            parser.error(errors[0])
    else:
        try:
            stream = sys.stdin
            if args.run:
                result = subprocess.run(args.run, stdout=subprocess.PIPE, text=True, check=True)
                stream = result.stdout.splitlines()
            for mode, row in checkpoints(stream):
                series[mode].append(row)
            finish()
        except (KeyError, ValueError, OSError, subprocess.CalledProcessError) as error:
            parser.error(f"could not read checkpoints: {error}")
        if not no_show:
            plt.show(block=True)


if __name__ == "__main__":
    main()
