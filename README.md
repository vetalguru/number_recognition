[![build](https://github.com/vetalguru/number_recognition/actions/workflows/build.yml/badge.svg?branch=master)](https://github.com/vetalguru/number_recognition/actions/workflows/build.yml)

# number_recognition

A neural network that recognizes handwritten digits. The network is a
multilayer perceptron written from scratch in C++17: there are no machine
learning libraries inside. It comes with the MNIST data set and two programs:

- `numrec` trains models and checks them from the command line;
- `numrecognition` is a window where you draw a digit and see the answer.

With the default settings the network recognizes **98.17%** of the 10,000 MNIST
test images. The training on all 60,000 images takes 37 seconds on a cloud
machine with 4 virtual cores.

## Build

You need a C++17 compiler, CMake 3.25, Boost 1.74 (JSON and Program Options)
and Qt 6 for the window. On Ubuntu 24.04:

```sh
sudo apt-get install g++ cmake libboost-json-dev libboost-program-options-dev qt6-base-dev
git clone --recurse-submodules https://github.com/vetalguru/number_recognition.git
cd number_recognition
cmake -S . -B build
cmake --build build -j
ctest --test-dir build
```

CMake unpacks the MNIST data to `build/mnist`. Useful options:

| Option | Default | Meaning |
| --- | --- | --- |
| `NUMREC_BUILD_GUI` | `ON` | Build the window, needs Qt 6 |
| `NUMREC_BUILD_TESTS` | `ON` | Build the tests |
| `NUMREC_SANITIZE` | empty | Sanitizers, for example `address,undefined` or `thread` |
| `NUMREC_COVERAGE` | `OFF` | Measure the test coverage |

## Command line

Train a model:

```sh
build/cmd/numrec --mode training \
    --train-data build/mnist/mnist_train.csv \
    --test-data build/mnist/mnist_test.csv \
    --output-model model.json
```

Recognize the images of a CSV file:

```sh
build/cmd/numrec --mode recognition \
    --data build/mnist/mnist_test.csv \
    --model model.json \
    --result result.txt
```

Training options:

| Option | Default | Meaning |
| --- | --- | --- |
| `--hidden-layers` | `256,128` | Sizes of the hidden layers |
| `--epochs` | `15` | Passes over the training data |
| `--learning-rate` | `0.1` | Size of the training step |
| `--batch-size` | `32` | Images in one training step |
| `--activation` | `relu` | Activation of the hidden layers: `relu` or `sigmoid` |
| `--seed` | `1` | First weights and the order of the images |
| `--threads` | `0` | Number of threads, 0 is one for each CPU |

The same seed gives the same model for any number of threads. On another type
of CPU the last digits of the weights may differ.

The exit code is not 0 if anything goes wrong. The programs write their messages
to the screen, and `numrec` also adds them to `recognition.log`.

A CSV file has one image in a line: the digit and then 784 pixels, row by row,
from 0 (background) to 255 (ink). A header line is optional.

## Window

1. Get a model: train it with `numrec` or with **Model > Learn model**.
2. Open it with **File > Open model file...**.
3. Draw a digit and press **Recognize**.

The drawing is prepared the way MNIST was: the digit is scaled to fit 20x20
pixels and put on a 28x28 field by its center of mass. So its size and place on
the canvas don't matter.

## How it works

- The hidden layers use ReLU or the sigmoid. The output layer is softmax: ten
  probabilities that add up to 1.
- The training is stochastic gradient descent on small shuffled batches with the
  cross-entropy loss.
- The tests compare the gradients with numeric ones, for all the activation
  functions.
- The inner loops work on four vectors at a time and use AVX2 if the CPU has it.
  Each thread updates its own neurons, so the result does not depend on the
  number of threads.

| Directory | Contents |
| --- | --- |
| `lib` | The network, the CSV reader, model files, preparation of drawings |
| `cmd` | `numrec` |
| `gui` | `numrecognition` |
| `tests` | Tests, some of them train on real MNIST images |

Model files are JSON. Files made by versions before 0.7 still load.

## License

[MIT](LICENSE)
