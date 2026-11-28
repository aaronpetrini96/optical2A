"""Conditioned GRU compressor model: audio plus knob values in, compressed audio out."""

import torch
from torch import nn


class CompressorNet(nn.Module):
    """A single-layer GRU followed by a linear output, matching RTNeural's GRULayerT and DenseT."""

    def __init__(self, input_size: int = 3, hidden_size: int = 32) -> None:
        super().__init__()
        self.gru = nn.GRU(input_size=input_size, hidden_size=hidden_size, batch_first=True)
        self.output = nn.Linear(hidden_size, 1)

    def forward(
        self, inputs: torch.Tensor, hidden: torch.Tensor | None = None
    ) -> tuple[torch.Tensor, torch.Tensor]:
        """Maps (segments, samples, 3) to (segments, samples, 1), continuing from the given GRU state."""
        states, hidden = self.gru(inputs, hidden)
        outputs = self.output(states)
        return outputs, hidden
