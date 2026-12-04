# optical2A

A neural model of the LA-2A optical leveling amplifier, trained in PyTorch and run in real time in a JUCE plugin (AU, VST3, Standalone) with RTNeural.

## Features

- Two units, one per channel (dual mono), each with Gain, Peak Reduction, Comp/Limit switch, Mix and Bypass
- Stereo link: moving a control on one unit moves the same control on the other
- Gain-reduction meter on each unit
- Global bypass, exposed to the host

## How it works

The model is a single-layer GRU (32 units) followed by a linear output. Each sample it takes three inputs: the audio, the Peak Reduction setting (0–1) and the Comp/Limit switch (0/1).

The LA-2A releases over tens of milliseconds to several seconds, longer than a typical training chunk. So training uses truncated backpropagation through time: each segment starts with a 0.5 s warm-up without gradients, then runs 32 chunks of 2048 samples, with the GRU state carried across chunks. The loss is ESR + L1 + multi-resolution STFT ([auraloss](https://github.com/csteinmetz1/auraloss)).

The trained weights are exported as JSON and loaded by RTNeural's `GRULayerT` and `DenseT`. The model was trained at 44.1 kHz; at other sample rates RTNeural's sample-rate correction adjusts the GRU's delay. The Gain knob is makeup gain applied after the model.

A parity test (`tests/parity_test.cpp`) runs one second of unseen test audio through the C++ model and checks that it matches the PyTorch output within 1e-4.

## Building

```bash
git clone --recursive https://github.com/aaronpetrini96/optical2A.git
cd optical2A
cmake --preset mac_ninja_multi
cmake --build --preset mac_ninja_multi_release
```

Windows uses the `win_ninja_multi` presets. JUCE and RTNeural are git submodules in `libs/`.

## Credits

- Dataset: [SignalTrain LA-2A Dataset](https://doi.org/10.5281/zenodo.3824876) by Benjamin Colburn and Scott H. Hawley, licensed under CC BY 4.0. See [*SignalTrain: Profiling Audio Compressors with Deep Neural Networks*](https://arxiv.org/abs/1905.11928).
- [JUCE](https://juce.com), [RTNeural](https://github.com/jatinchowdhury18/RTNeural), [auraloss](https://github.com/csteinmetz1/auraloss)
- Fonts: Arimo and Barlow Condensed (SIL OFL), Permanent Marker (Apache 2.0); licences in `Resources/Fonts/`

## Trademark

LA-2A is a trademark of its owner. This project is not affiliated with or endorsed by them; the name only identifies the hardware that was modelled.
