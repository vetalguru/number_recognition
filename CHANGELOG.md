# Changelog

## 0.10.0

### Added

- Ready packages in the releases: a zip file for Windows and a deb package for
  Ubuntu and Debian. They have a trained model, and the window opens it at
  start.
- The programs build and pass their tests on Windows, with MSYS2.
- An icon and an entry in the menu of applications.

### Changed

- The choice between the AVX2 loops and the usual ones no longer needs Linux.
  The models stay the same.

## 0.9.0

### Added

- Random turns, shifts and sizes of the training images, on by default. Options
  `--rotation`, `--shift`, `--scale` and `--no-augmentation`, the section
  "augmentation" in settings files and a check box in the training window.

### Changed

- The default training has 30 epochs instead of 15, because the changed images
  take longer to learn.

## 0.8.0

### Added

- Activation functions `tanh`, `softsign` and `hard-sigmoid` next to `relu` and
  `logistic`, a separate one for each hidden layer.
- Settings files: `--config` and **Load settings...** in the window. Examples are
  in `configs`.
- Layers, activation function, epochs and learning rate in the training window.
- Option `--loss`. The network can have no hidden layers.

### Changed

- The network is split into `Network`, `DenseLayer`, `Activation`, `Loss` and
  `Trainer`. They replace the classes `Perceptron` and `Neuron`.
- The training is 2.3 times faster: numbers in single precision, less waiting
  between threads.
- The learning rate depends on the activation functions unless it is set.
- `--hidden-layers` takes functions, like `256:tanh,128`. The old form works.
- Model files store the function of each layer. All older files are read as
  before, but older versions of the programs can't use the new files.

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
