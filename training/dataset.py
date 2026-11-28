"""Reads random segments of the SignalTrain captures from disk for training and validation."""

from dataclasses import dataclass
from pathlib import Path

import numpy as np
import soundfile as sf
import torch

from training.signaltrain import VALIDATION_FRACTION, Capture, captures


def _read_slice(path: Path, start: int, length: int) -> np.ndarray:
    """Samples [start, start + length) of a mono file, read from disk without loading the rest."""
    with sf.SoundFile(path) as audio_file:
        audio_file.seek(start)
        return audio_file.read(length, dtype="float32")


@dataclass
class SignalTrainDataset:
    """Every capture of one split and its usable length; the audio stays on disk until a batch is read."""

    captures: list[Capture]
    lengths: list[int]

    @classmethod
    def load(cls, split: str) -> "SignalTrainDataset":
        """Lists the captures of the split ("Train" or "Test") and reads only their file headers."""
        found = captures(split)
        lengths = []
        for capture in found:
            input_frames = sf.info(capture.input_file).frames
            target_frames = sf.info(capture.target_file).frames
            lengths.append(min(input_frames, target_frames))
        return cls(found, lengths)

    def _segment(
        self, rng: np.random.Generator, index: int, segment_length: int, validation: bool
    ) -> tuple[np.ndarray, np.ndarray]:
        """One random segment of a capture.

        Returns inputs (samples, 3) = [audio, peak_reduction, switch] and target (samples, 1).
        """
        capture = self.captures[index]
        length = self.lengths[index]
        validation_start = int(length * (1.0 - VALIDATION_FRACTION))
        first, last = (validation_start, length) if validation else (0, validation_start)
        start = int(rng.integers(first, last - segment_length))
        audio = _read_slice(capture.input_file, start, segment_length)
        target = _read_slice(capture.target_file, start, segment_length)
        settings = np.full((segment_length, 2), [capture.peak_reduction, capture.switch], dtype="float32")
        inputs = np.column_stack([audio, settings])
        return inputs, target[:, None]

    def batch(
        self, rng: np.random.Generator, segment_count: int, segment_length: int, validation: bool = False
    ) -> tuple[torch.Tensor, torch.Tensor]:
        """Random segments as model inputs (segments, samples, 3) and targets (segments, samples, 1)."""
        indices = rng.integers(0, len(self.captures), size=segment_count)
        inputs, targets = [], []
        for index in indices:
            segment_inputs, segment_target = self._segment(rng, int(index), segment_length, validation)
            inputs.append(segment_inputs)
            targets.append(segment_target)
        batch_inputs = np.stack(inputs)
        batch_targets = np.stack(targets)
        return torch.from_numpy(batch_inputs), torch.from_numpy(batch_targets)
