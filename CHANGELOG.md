# Changelog

## 0.7.0

### Fixed

- The training applied the derivative of the sigmoid to a value that had already
  passed through the sigmoid, so all the steps were wrong.
- The window fed pixels from 0 to 255 to a network trained on values from 0 to 1,
  and did not center the drawing.
- Closing the training window during the training could crash the program.
- The training from the window lost the model if the output file existed.
- A model file with missing neurons or weights was loaded with random numbers in
  their place. Some wrong files crashed the program.
- `numrec` returned 0 after errors and crashed on an empty data file or a wrong
  list of layers.
- CI passed even if the tests failed.

### Added

- Training on batches in several threads, with AVX2 where it is available.
- ReLU hidden layers and the softmax output with the cross-entropy loss.
- Options `--batch-size`, `--activation`, `--seed` and `--threads`.
- Progress and cancelling in the training window.
- Tests of the network, model files, both programs and the training on MNIST.
- clang-tidy, shellcheck, sanitizers and coverage in CI.

### Changed

- The training is repeatable: the same seed gives the same model.
- New defaults: hidden layers 256 and 128, 15 epochs, learning rate 0.1. The
  learning rate is now for the average of a batch, up to 1.
- Model files store the activation functions. Older files are read as before,
  but older versions of the programs can't use the new files.
- Both programs have one version number.
