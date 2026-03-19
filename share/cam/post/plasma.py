#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""
SheetCAM-compatible post-processor for Inkscape CAM (plasma / laser / waterjet).

Reads a JSON job description from stdin and writes Mach3/Mach4-style G-code
targeted at plasma tables, laser cutters, and waterjet machines.
"""

POST_NAME        = "Plasma / SheetCAM"
POST_DESCRIPTION = "Plasma, laser, waterjet – Mach3/Mach4 style G-code"
POST_EXT         = ".tap"

import sys
import json


def _read_job():
    import sys
    if len(sys.argv) > 1:
        with open(sys.argv[1], 'r', encoding='utf-8') as f:
            return json.loads(f.read())
    return json.loads(sys.stdin.read())


def _fmt(v, decimals=3):
    return f"{v:.{decimals}f}"


def generate(job: dict) -> list[str]:
    lines = []
    machine  = job.get("machine", {})
    tools    = {t["id"]: t for t in job.get("tools", [])}
    ops      = sorted(job.get("operations", []), key=lambda o: o.get("order", 0))

    machine_type = machine.get("type", "plasma")
    safe_z       = float(machine.get("safe_z", 5.0))
    preamble     = machine.get("preamble", "").strip()
    postamble    = machine.get("postamble", "").strip()

    lines.append(f"( Inkscape CAM – {POST_NAME} )")
    lines.append(f"( Job: {job.get('name', '')} )")
    lines.append(f"( Machine: {machine.get('name', '')} – {machine_type} )")
    lines.append("")

    if preamble:
        lines += preamble.splitlines()
    else:
        lines.append("G90")      # absolute coordinates
        lines.append("G21")      # metric
        lines.append("G40")      # cancel kerf compensation
        lines.append("M5")       # torch/laser off
    lines.append("")

    for op in ops:
        if not op.get("enabled", True):
            continue

        tool_id = op.get("tool_id", "")
        tool    = tools.get(tool_id, {})
        op_type = op.get("type", "profile")
        op_name = op.get("name", op_type)
        feed    = float(op.get("feed_rate_override") or tool.get("feed_rate", 3000.0))
        power   = float(op.get("power_override") or tool.get("power_percent", 100.0))
        pierce_delay = float(tool.get("pierce_delay", 0.5))
        kerf    = float(tool.get("diameter", 0.0))

        lines.append(f"( Op: {op_name} – {op_type} )")
        if kerf > 0:
            # Enable kerf compensation (G41 = left, G42 = right)
            lines.append(f"G41 D{_fmt(kerf / 2.0)}  ( kerf left compensation )")

        for pid in op.get("path_ids", []):
            lines.append(f"( Path: {pid} )")

        if op_type == "pierce":
            lines.append(f"M3  ( torch/laser on )")
            if pierce_delay > 0:
                lines.append(f"G4 P{_fmt(pierce_delay)}  ( pierce dwell )")
            lines.append(f"M5  ( torch/laser off )")
        elif op_type == "mark":
            lines.append(f"M3  ( mark on )")
            lines.append(f"G1 F{int(feed)}")
            lines.append(f"M5  ( mark off )")
        else:  # profile / cut
            lines.append(f"M3  ( torch/laser on )")
            if pierce_delay > 0:
                lines.append(f"G4 P{_fmt(pierce_delay)}  ( pierce dwell )")
            lines.append(f"G1 F{int(feed)}")
            lines.append(f"M5  ( torch/laser off )")

        if kerf > 0:
            lines.append("G40  ( cancel kerf compensation )")
        lines.append("")

    # Footer
    lines.append("M5  ( torch/laser off )")
    lines.append("G0 X0 Y0  ( return to origin )")
    lines.append("M30  ( end program )")

    if postamble:
        lines.append("")
        lines += postamble.splitlines()

    return lines


if __name__ == "__main__":
    job = _read_job()
    print("\n".join(generate(job)))
