#!/usr/bin/env python3

from __future__ import annotations

import subprocess
from pathlib import Path

import numpy as np
import soundfile as sf


ROOT = Path(__file__).resolve().parents[1]
VENV_PYTHON = ROOT / ".venv" / "bin" / "python"
PIPER_VOICES = ROOT / "Tools" / "piper-voices"
ASSETS = ROOT / "Assets" / "voices"
PHONE_ASSETS = ROOT / "Assets" / "phone"


STATIONS = {
    "snowglass": {
        "model": "en_GB-cori-high",
        "digits": ["zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine"],
        "length_scale": 1.08,
        "noise_scale": 0.54,
        "noise_w_scale": 0.78,
    },
    "buran3": {
        "model": "ru_RU-irina-medium",
        "digits": ["ноль", "один", "два", "три", "четыре", "пять", "шесть", "семь", "восемь", "девять"],
        "length_scale": 0.95,
        "noise_scale": 0.72,
        "noise_w_scale": 0.92,
    },
    "little_birch": {
        "model": "en_US-ryan-high",
        "digits": ["zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine"],
        "length_scale": 0.86,
        "noise_scale": 0.66,
        "noise_w_scale": 0.88,
    },
    "aurora_gate": {
        "model": "en_GB-cori-high",
        "digits": ["zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine"],
        "length_scale": 1.22,
        "noise_scale": 0.40,
        "noise_w_scale": 0.70,
    },
    "volna9": {
        "model": "ru_RU-irina-medium",
        "digits": ["ноль", "один", "два", "три", "четыре", "пять", "шесть", "семь", "восемь", "девять"],
        "length_scale": 0.90,
        "noise_scale": 0.82,
        "noise_w_scale": 1.00,
    },
    "meridian": {
        "model": "en_US-ryan-high",
        "digits": ["zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine"],
        "length_scale": 1.00,
        "noise_scale": 0.52,
        "noise_w_scale": 0.76,
    },
    "night_harbor": {
        "model": "en_GB-cori-high",
        "digits": ["zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine"],
        "length_scale": 1.12,
        "noise_scale": 0.46,
        "noise_w_scale": 0.74,
    },
    "sable_orbit": {
        "model": "en_US-ryan-high",
        "digits": ["zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine"],
        "length_scale": 0.94,
        "noise_scale": 0.60,
        "noise_w_scale": 0.82,
    },
    "cedar_room": {
        "model": "en_GB-cori-high",
        "digits": ["zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine"],
        "length_scale": 1.28,
        "noise_scale": 0.38,
        "noise_w_scale": 0.68,
    },
    "scarlet_echo": {
        "model": "ru_RU-irina-medium",
        "digits": ["ноль", "один", "два", "три", "четыре", "пять", "шесть", "семь", "восемь", "девять"],
        "length_scale": 0.88,
        "noise_scale": 0.86,
        "noise_w_scale": 1.04,
    },
}

PHONE_CLIPS = {
    "norad_relay": {
        "model": "en_US-ryan-high",
        "text": "NORAD relay. Western watch confirms a scheduled launch corridor, but telemetry is running four minutes old. Treat fast returns as suspicious, not immediate proof.",
        "length_scale": 1.0,
        "noise_scale": 0.56,
        "noise_w_scale": 0.82,
    },
    "weather_desk": {
        "model": "en_GB-cori-high",
        "text": "Weather desk. Auroral absorption is rising over the polar cap. Expect weak echoes, skip zones, and smeared voices on the upper shortwave band.",
        "length_scale": 1.04,
        "noise_scale": 0.50,
        "noise_w_scale": 0.76,
    },
    "sector_command": {
        "model": "en_US-ryan-high",
        "text": "Sector command. Give us your read. Rival nets are active and launch rumors are multiplying. If the numbers traffic agrees with the scope, do not sit on it.",
        "length_scale": 0.96,
        "noise_scale": 0.62,
        "noise_w_scale": 0.86,
    },
    "listening_post_kilo": {
        "model": "en_GB-cori-high",
        "text": "Listening post Kilo. We copied a repeat burst from the east. It matches some of your traffic, but there was obvious multipath and the final group was buried in noise.",
        "length_scale": 1.02,
        "noise_scale": 0.58,
        "noise_w_scale": 0.80,
    },
    "outbound_command_red": {
        "model": "en_US-ryan-high",
        "text": "Command return. Matching traffic and a fast polar track justify a faster move to the red board.",
        "length_scale": 0.94,
        "noise_scale": 0.64,
        "noise_w_scale": 0.88,
    },
    "outbound_command_hold": {
        "model": "en_US-ryan-high",
        "text": "Command return. Hold amber unless the scope hardens. Radio traffic alone will not move their board.",
        "length_scale": 0.98,
        "noise_scale": 0.58,
        "noise_w_scale": 0.82,
    },
    "outbound_kilo_soft": {
        "model": "en_GB-cori-high",
        "text": "Kilo return. Their copy broke up as well. Final groups remain soft.",
        "length_scale": 1.03,
        "noise_scale": 0.54,
        "noise_w_scale": 0.78,
    },
    "outbound_kilo_clear": {
        "model": "en_GB-cori-high",
        "text": "Kilo return. Similar burst copied off-axis. Multipath present on the tail group.",
        "length_scale": 1.0,
        "noise_scale": 0.56,
        "noise_w_scale": 0.80,
    },
}


def render_line(model_name: str, text: str, out_path: Path, *, length_scale: float, noise_scale: float, noise_w_scale: float) -> None:
    model = PIPER_VOICES / f"{model_name}.onnx"
    config = PIPER_VOICES / f"{model_name}.onnx.json"

    result = subprocess.run(
        [
            str(VENV_PYTHON),
            "-m",
            "piper",
            "-m",
            str(model),
            "-c",
            str(config),
            "-f",
            str(out_path),
            "--length-scale",
            str(length_scale),
            "--noise-scale",
            str(noise_scale),
            "--noise-w-scale",
            str(noise_w_scale),
            "--sentence-silence",
            "0.02",
        ],
        input=text.encode("utf-8"),
        check=True,
    )


def trim_and_normalize(path: Path) -> None:
    data, sample_rate = sf.read(path, always_2d=False)

    if data.ndim > 1:
        data = data[:, 0]

    threshold = 0.01
    idx = np.flatnonzero(np.abs(data) > threshold)

    if len(idx) > 0:
        start = max(0, int(idx[0]) - int(sample_rate * 0.015))
        end = min(len(data), int(idx[-1]) + int(sample_rate * 0.04))
        data = data[start:end]

    peak = float(np.max(np.abs(data))) if len(data) else 0.0
    if peak > 0.0:
        data = data * (0.9 / peak)

    sf.write(path, data, sample_rate)


def main() -> None:
    for station_name, spec in STATIONS.items():
        station_dir = ASSETS / station_name
        station_dir.mkdir(parents=True, exist_ok=True)

        for digit, text in enumerate(spec["digits"]):
            out_path = station_dir / f"{digit}.wav"
            render_line(
                spec["model"],
                text,
                out_path,
                length_scale=spec["length_scale"],
                noise_scale=spec["noise_scale"],
                noise_w_scale=spec["noise_w_scale"],
            )
            trim_and_normalize(out_path)
            print(f"rendered {out_path.relative_to(ROOT)}")

    PHONE_ASSETS.mkdir(parents=True, exist_ok=True)

    for clip_name, spec in PHONE_CLIPS.items():
        out_path = PHONE_ASSETS / f"{clip_name}.wav"
        render_line(
            spec["model"],
            spec["text"],
            out_path,
            length_scale=spec["length_scale"],
            noise_scale=spec["noise_scale"],
            noise_w_scale=spec["noise_w_scale"],
        )
        trim_and_normalize(out_path)
        print(f"rendered {out_path.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
