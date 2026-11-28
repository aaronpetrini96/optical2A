"""Trains the compressor model with truncated backpropagation through time (TBPTT)."""

import numpy as np
import torch

from training.dataset import SignalTrainDataset
from training.losses import esr, training_loss
from training.model import CompressorNet
from training.signaltrain import REPO_ROOT, SAMPLE_RATE

CHECKPOINT_FILE = REPO_ROOT / "checkpoints" / "compressor.pt"

WARM_UP_LENGTH = SAMPLE_RATE // 2
CHUNK_LENGTH = 2048
CHUNKS_PER_SEGMENT = 32
SEGMENT_LENGTH = WARM_UP_LENGTH + CHUNK_LENGTH * CHUNKS_PER_SEGMENT
BATCH_SIZE = 64
LEARNING_RATE = 1e-3
TRAINING_STEPS = 2000
VALIDATION_EVERY = 100


def train_batch(
    model: CompressorNet, optimizer: torch.optim.Optimizer, inputs: torch.Tensor, targets: torch.Tensor
) -> float:
    """Warm-up without gradients, then one optimizer step per chunk with the GRU state carried over."""
    with torch.no_grad():
        _, hidden = model(inputs[:, :WARM_UP_LENGTH])
    total_loss = 0.0
    for chunk_index in range(CHUNKS_PER_SEGMENT):
        start = WARM_UP_LENGTH + chunk_index * CHUNK_LENGTH
        end = start + CHUNK_LENGTH
        prediction, hidden = model(inputs[:, start:end], hidden)
        loss = training_loss(prediction, targets[:, start:end])
        optimizer.zero_grad()
        loss.backward()
        optimizer.step()
        hidden = hidden.detach()
        total_loss += loss.item()
    return total_loss / CHUNKS_PER_SEGMENT


def validate(model: CompressorNet, inputs: torch.Tensor, targets: torch.Tensor) -> float:
    """ESR of the model on whole segments, scored after the warm-up."""
    with torch.no_grad():
        prediction, _ = model(inputs)
    scored_prediction = prediction[:, WARM_UP_LENGTH:]
    scored_target = targets[:, WARM_UP_LENGTH:]
    return esr(scored_prediction, scored_target).item()


def main() -> None:
    """Trains on random Train segments, validates every VALIDATION_EVERY steps and saves the best model."""
    torch.manual_seed(0)
    rng = np.random.default_rng(0)
    dataset = SignalTrainDataset.load("Train")
    validation_inputs, validation_targets = dataset.batch(rng, BATCH_SIZE, SEGMENT_LENGTH, validation=True)
    model = CompressorNet()
    optimizer = torch.optim.Adam(model.parameters(), lr=LEARNING_RATE)
    best_esr = float("inf")
    CHECKPOINT_FILE.parent.mkdir(exist_ok=True)

    for step in range(1, TRAINING_STEPS + 1):
        inputs, targets = dataset.batch(rng, BATCH_SIZE, SEGMENT_LENGTH)
        average_loss = train_batch(model, optimizer, inputs, targets)
        if step % VALIDATION_EVERY == 0:
            validation_esr = validate(model, validation_inputs, validation_targets)
            print(f"step {step}: loss {average_loss:.4f}, validation ESR {validation_esr:.4f}")
            if validation_esr < best_esr:
                best_esr = validation_esr
                torch.save(model.state_dict(), CHECKPOINT_FILE)


if __name__ == "__main__":
    main()
