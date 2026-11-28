"""Exports the trained weights as JSON for RTNeural's PyTorch loader (torch_helpers)."""

import json

import numpy as np
import torch

from training.dataset import SignalTrainDataset
from training.model import CompressorNet
from training.signaltrain import REPO_ROOT, SAMPLE_RATE
from training.train import CHECKPOINT_FILE

MODEL_FILE = REPO_ROOT / "models" / "compressor.json"
PARITY_FILE = REPO_ROOT / "tests" / "data" / "parity.json"
PARITY_SECONDS = 1


def export_weights(model: CompressorNet) -> None:
    """Writes every weight under its PyTorch name, as RTNeural::torch_helpers expects."""
    named_tensors = model.state_dict()
    weights = {name: tensor.tolist() for name, tensor in named_tensors.items()}
    MODEL_FILE.parent.mkdir(exist_ok=True)
    MODEL_FILE.write_text(json.dumps(weights))


def export_parity(model: CompressorNet) -> None:
    """Writes one second of unseen Test input and the model's output, for the C++ parity test."""
    dataset = SignalTrainDataset.load("Test")
    rng = np.random.default_rng(0)
    inputs, _ = dataset.batch(rng, 1, PARITY_SECONDS * SAMPLE_RATE)
    with torch.no_grad():
        expected, _ = model(inputs)
    parity = {"inputs": inputs[0].tolist(), "expected": expected[0, :, 0].tolist()}
    PARITY_FILE.parent.mkdir(parents=True, exist_ok=True)
    PARITY_FILE.write_text(json.dumps(parity))


def main() -> None:
    """Loads the best training checkpoint and exports its weights and parity clip."""
    model = CompressorNet()
    trained_weights = torch.load(CHECKPOINT_FILE)
    model.load_state_dict(trained_weights)
    export_weights(model)
    export_parity(model)
    print(f"exported {CHECKPOINT_FILE.name} -> {MODEL_FILE} and {PARITY_FILE}")


if __name__ == "__main__":
    main()
