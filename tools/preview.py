"""Preview a trusted local API 2 package using the matching Vitro build."""
from __future__ import annotations

import argparse
import json
import locale
import os
from pathlib import Path
import subprocess
import tempfile
from concurrent.futures import ThreadPoolExecutor
from typing import NamedTuple


class Frame(NamedTuple):
    name: str
    png: bytes


def stamp(folder: Path) -> tuple:
    files = [folder / "manifest.json", folder / "face.json"]
    assets = folder / "assets"
    if assets.is_dir() and not assets.is_symlink() and not getattr(assets, "is_junction", lambda: False)():
        files.extend(sorted(assets.glob("*.png")))
    return tuple((f.name, f.stat().st_mtime_ns, f.stat().st_size) for f in files)


def render(tool: Path, folder: Path) -> list[Frame]:
    with tempfile.TemporaryDirectory(prefix="vitro-preview-") as temp:
        output = Path(temp) / "preview"
        result = subprocess.run(
            [str(tool), "--preview", str(output), str(folder)],
            capture_output=True, timeout=30,
            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
        )
        if result.returncode:
            reason = result.stderr.decode(locale.getpreferredencoding(False), errors="replace").strip()
            raise ValueError(reason or f"Preview failed ({result.returncode})")
        manifests = list((output / "plugins").glob("*/*/manifest.json"))
        if len(manifests) != 1:
            raise ValueError("Expected exactly one validated package")
        manifest = json.loads(manifests[0].read_text(encoding="utf-8-sig"))
        frames = []
        for cols, rows in manifest["spans"]:
            name = f"{cols}x{rows}"
            png = output / f"{manifest['id']}-{name}.png"
            if png.parent != output or not png.is_file():
                raise ValueError(f"Preview for {name} missing. Check the validator version.")
            frames.append(Frame(name, png.read_bytes()))
        return frames


def watch(tool: Path, folder: Path) -> None:
    import tkinter as tk
    from tkinter import ttk

    root = tk.Tk()
    root.title(f"Vitro Widgets · {folder.name}")
    root.minsize(440, 300)
    controls = ttk.Frame(root, padding=12)
    controls.pack(fill="x")
    sizes = ttk.Combobox(controls, state="readonly", width=12)
    sizes.pack(side="left")
    status = tk.StringVar(value="Loading…")
    tk.Label(root, textvariable=status, anchor="w", justify="left",
             wraplength=520, padx=14, pady=10).pack(fill="x", side="bottom")
    canvas = tk.Label(root, background="#edf2f8", padx=16, pady=16)
    canvas.pack(fill="both", expand=True)
    frames = []
    latest = None
    pending = None

    def display(event=None):
        if frames:
            frame = frames[max(0, sizes.current())]
            photo = tk.PhotoImage(data=frame.png, format="png")
            canvas.image = photo.subsample(max(1, (photo.width() + 899) // 900, (photo.height() + 639) // 640))
            canvas.configure(image=canvas.image)

    sizes.bind("<<ComboboxSelected>>", display)

    def refresh():
        nonlocal latest
        latest = None

    ttk.Button(controls, text="Refresh", command=refresh).pack(side="right")
    with ThreadPoolExecutor(max_workers=1) as worker:
        def poll():
            nonlocal pending, latest
            try:
                current = stamp(folder)
                if pending and pending.done():
                    done, pending = pending, None
                    if current == latest:
                        frames[:] = done.result()
                        names = [f.name for f in frames]
                        sizes["values"] = names
                        sizes.set(sizes.get() if sizes.get() in names else names[0])
                        display()
                        status.set(f"{len(frames)} sizes · Save to refresh")
                if pending is None and current != latest:
                    latest = current
                    status.set("Rendering…")
                    pending = worker.submit(render, tool, folder)
            except (OSError, ValueError, KeyError, TypeError, subprocess.TimeoutExpired, tk.TclError) as exc:
                status.set(f"{exc} · Last valid preview retained")
            root.after(400, poll)

        poll()
        root.mainloop()


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("folder", type=Path)
    cli.add_argument("--tool", required=True, type=Path, help="Trusted widget_package_tool.exe")
    cli.add_argument("--once", action="store_true", help="Validate all sizes without opening a window")
    args = cli.parse_args()
    folder = args.folder.resolve(strict=True)
    tool = args.tool.resolve(strict=True)
    if not tool.is_file() or not folder.is_dir() or (os.name == "nt" and tool.suffix.lower() != ".exe"):
        cli.error("Provide a widget folder and a trusted native executable")
    if args.once:
        try:
            for frame in render(tool, folder):
                print(frame.name, len(frame.png), "bytes")
        except (OSError, ValueError, KeyError, TypeError, subprocess.TimeoutExpired) as exc:
            cli.exit(1, f"{exc}\n")
    else:
        watch(tool, folder)


if __name__ == "__main__":
    main()
