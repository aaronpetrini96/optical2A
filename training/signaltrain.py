"""SignalTrain LA-2A dataset: where the captures live and which settings each one was recorded at."""

import re
from pathlib import Path
from typing import NamedTuple

REPO_ROOT = Path(__file__).resolve().parent.parent
DATASET_DIR = REPO_ROOT / "SignalTrain_LA2A_Dataset_1.1"

SAMPLE_RATE = 44_100
VALIDATION_FRACTION = 0.1

# target_235_LA2A_2c__0__65.wav: capture 235, switch 0 (Compress), peak reduction 65
TARGET_PATTERN = re.compile(r"target_(\d+)_LA2A_\dc__([01])__(\d+)\.wav")


class Capture(NamedTuple):
    """One input/target pair and the LA-2A settings it was recorded at, scaled to 0–1."""

    input_file: Path
    target_file: Path
    switch: float
    peak_reduction: float


def captures(split: str) -> list[Capture]:
    """Every capture in the split folder ("Train" or "Test") that has both an input and a target."""
    found = []
    for target_file in sorted((DATASET_DIR / split).glob("target_*.wav")):
        capture_id, switch, peak_reduction = TARGET_PATTERN.fullmatch(target_file.name).groups()
        input_file = target_file.with_name(f"input_{capture_id}_.wav")
        if input_file.exists():
            found.append(Capture(input_file, target_file, float(switch), float(peak_reduction) / 100))
    return found
