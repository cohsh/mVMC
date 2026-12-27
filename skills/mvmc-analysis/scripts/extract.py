"""Extract mVMC measurements as TSV or JSON, optionally rendering an SVG."""
import argparse
from io import BytesIO
from pathlib import Path

import numpy as np

from mvmc_data import ENERGY_COLUMNS, PATH_COLUMNS, read_corr, read_energy, read_green, write_table


def extract(args):
    if args.kind == "energy":
        return read_energy(args.table), ENERGY_COLUMNS, "Total energy"
    if args.kind == "green":
        data = read_green(args.table, args.indices)
        count = data.shape[1] // 2 - 1
        indices = tuple(name + str(i) for i in range(1, count + 1) for name in ("site", "spin"))
        label = "One-body Green function" if count == 2 else "Two-body Green function"
        if args.indices:
            label += " (" + " ".join(map(str, args.indices)) + ")"
        return data, indices + ("real", "imag"), label
    label = "{} orbitals {} {}".format(args.channel, *args.orbitals)
    return read_corr(args.table, args.channel, args.orbitals), PATH_COLUMNS, label


def save_plot(path, kind, label, data):
    if path.suffix.lower() != ".svg":
        raise ValueError("--svg needs a new file with the .svg extension")
    from matplotlib.figure import Figure

    x = np.arange(1, len(data) + 1)
    if kind == "corr":
        x, y, xlabel = data[:, 0], data[:, 1:3], "Reciprocal path distance"
    elif kind == "green":
        y, xlabel = data[:, -2:], "Selected row in file order"
    else:
        y, xlabel = data[:, :2], "Record in file order"
    figure = Figure(figsize=(8, 4.8), constrained_layout=True)
    axes = figure.subplots(2, 1, sharex=True)
    axes[0].set_title(label, loc="left")
    axes[1].set_xlabel(xlabel)
    for ax, values, name, color in zip(axes, y.T, ("Real", "Imaginary"), ("#14548a", "#9c4221")):
        if kind == "green":
            ax.scatter(x, values, s=12, color=color)
        else:
            ax.plot(x, values, marker="." if len(x) < 150 else None, color=color)
        ax.set_ylabel(name)
        ax.grid(axis="y", alpha=0.25)
    buffer = BytesIO()
    figure.savefig(buffer, format="svg")
    with path.open("xb") as stream:
        stream.write(buffer.getvalue())


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="kind")
    common = argparse.ArgumentParser(add_help=False)
    common.add_argument("table", type=Path)
    common.add_argument("--format", choices=("tsv", "json"), default="tsv")
    common.add_argument("--svg", type=Path, help="write a new SVG using Matplotlib")
    sub.add_parser("energy", parents=[common], help="ordinary six-column energy history")
    green = sub.add_parser("green", parents=[common], help="one or two ordered bilinears")
    green.add_argument("--indices", type=int, nargs="+", help="all four or eight operator labels")
    corr = sub.add_parser("corr", parents=[common], help="momentum path from greenr2k")
    corr.add_argument("--channel", default="S.S", help="UpUp, DownDown, Density, SzSz, S+S- or S.S")
    corr.add_argument("--orbitals", type=int, nargs=2, default=(1, 1), metavar=("I", "J"))
    args = parser.parse_args(argv)
    if not args.kind:
        parser.error("choose energy, green or corr")
    try:
        values, names, label = extract(args)
        if args.svg:
            save_plot(args.svg, args.kind, label, values)
        write_table(values, names, label=label, fmt=args.format)
    except (ImportError, OSError, ValueError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
