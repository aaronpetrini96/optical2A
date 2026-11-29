"""Training loss (ESR + L1 + multi-resolution STFT) and the ESR metric."""

import auraloss
import torch

_spectral_loss = auraloss.freq.MultiResolutionSTFTLoss()


def esr(prediction: torch.Tensor, target: torch.Tensor) -> torch.Tensor:
    """Error-to-signal ratio over the whole batch: 0 is a perfect match, 1 is as bad as silence."""
    return torch.sum((target - prediction) ** 2) / torch.sum(target**2)


def training_loss(prediction: torch.Tensor, target: torch.Tensor) -> torch.Tensor:
    """ESR plus L1 waveform error plus multi-resolution STFT error, for tensors shaped (segments, samples, 1)."""
    waveform_error = torch.mean(torch.abs(prediction - target))
    prediction_channels = prediction.transpose(1, 2)
    target_channels = target.transpose(1, 2)
    spectral_error = _spectral_loss(prediction_channels, target_channels)
    return esr(prediction, target) + waveform_error + spectral_error