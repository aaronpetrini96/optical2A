"""Exports the trained weights as JSON for RTNeural's PyTorch loader (torch_helpers)."""

import json

import torch

from training.model import CompressorNet
from training.signaltrain import REPO_ROOT
from training.train import CHECKPOINT_FILE

MODEL_FILE = REPO_ROOT / "models" / "compressor.json"


def export_weights(model: CompressorNet) -> None:
    """Writes every weight under its PyTorch name, as RTNeural::torch_helpers expects."""
    named_tensors = model.state_dict()
    weights = {name: tensor.tolist() for name, tensor in named_tensors.items()}
    MODEL_FILE.parent.mkdir(exist_ok=True)
    MODEL_FILE.write_text(json.dumps(weights))


def main() -> None:
    """Loads the best training checkpoint and exports it to MODEL_FILE."""
    model = CompressorNet()
    trained_weights = torch.load(CHECKPOINT_FILE)
    model.load_state_dict(trained_weights)
    export_weights(model)
    print(f"exported {CHECKPOINT_FILE.name} -> {MODEL_FILE}")


if __name__ == "__main__":
    main()
