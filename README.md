[![build](https://github.com/vetalguru/number_recognition/actions/workflows/build.yml/badge.svg?branch=master)](https://github.com/vetalguru/number_recognition/actions/workflows/build.yml)

# number_recognition

A neural network that recognizes handwritten digits. The network is a
multilayer perceptron written from scratch in C++17: there are no machine
learning libraries inside. It comes with the MNIST data set and two programs:

- `numrec` trains models and checks them from the command line;
- `numrecognition` is a window where you draw a digit and see the answer.

With the default settings the network recognizes **98.62%** of the 10,000 MNIST
test images. The training on all 60,000 images takes 21 seconds on a cloud
machine with 4 virtual cores.

## Download

The [releases](https://github.com/vetalguru/number_recognition/releases) have
both programs with a trained model, so there is nothing to build or train.

**Windows 10 and 11.** Unpack `number_recognition-<version>-windows-x64.zip`
and start `numrecognition.exe`. The program is not signed, so Windows may warn
you at the first start: choose **More info > Run anyway**.

**Ubuntu 24.04, 26.04 and Debian 13.** Install the package and start
**Number recognition** from the menu or `numrecognition` in a terminal:

```sh
sudo apt install ./number-recognition_<version>_amd64.deb
```

To train your own model you also need the
[MNIST images](data/mnist/mnist_datasets_csv.zip), they are not in the packages.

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

On Windows use the CLANG64 shell of [MSYS2](https://www.msys2.org) and the same
commands. The packages are `git` and, with the prefix
`mingw-w64-clang-x86_64-`, `clang`, `cmake`, `ninja`, `boost` and `qt6-base`.

CMake unpacks the MNIST data to `build/mnist`. Useful options:

| Option | Default | Meaning |
| --- | --- | --- |
| `NUMREC_BUILD_GUI` | `ON` | Build the window, needs Qt 6 |
| `NUMREC_BUILD_TESTS` | `ON` | Build the tests |
| `NUMREC_SANITIZE` | empty | Sanitizers, for example `address,undefined` or `thread` |
| `NUMREC_COVERAGE` | `OFF` | Measure the test coverage |
| `NUMREC_MODEL` | empty | Trained model to put into the package |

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
| `--config` | | JSON file with the settings, see below |
| `--hidden-layers` | `256:relu,128:relu` | Size and activation function of each hidden layer |
| `--activation` | `relu` | Function of the layers without their own one |
| `--loss` | `cross-entropy` | `cross-entropy` with the softmax output or `squared-error` with the sigmoid one |
| `--epochs` | `30` | Passes over the training data |
| `--learning-rate` | by the functions | Size of the training step |
| `--batch-size` | `32` | Images in one training step |
| `--rotation` | `15` | Turn the images at random by up to so many degrees |
| `--shift` | `1` | Move them by up to so many pixels |
| `--scale` | `0.15` | Resize them by up to this part of the size |
| `--no-augmentation` | | Don't change the images |
| `--seed` | `1` | First weights and the order of the images |
| `--threads` | one for each CPU | Number of threads |

The same seed gives the same model for any number of threads. On another type
of CPU the last digits of the weights may differ.

### Activation functions

Each hidden layer has its own function:

```sh
--hidden-layers 256:tanh,128:softsign    # different functions
--hidden-layers 256,128 --activation tanh  # the same one
```

| Name | Formula | Learning rate | MNIST test |
| --- | --- | --- | --- |
| `relu` | max(0, x) | 0.1 | 98.62% |
| `logistic` or `sigmoid` | 1 / (1 + e<sup>-x</sup>) | 1.0 | 98.76% |
| `tanh` | tanh(x) | 0.2 | 98.38% |
| `softsign` | x / (1 + \|x\|) | 0.4 | 98.49% |
| `hard-sigmoid` | x / 6 + 1/2, cut to 0..1 | 1.0 | 98.64% |

The learning rate is the one the program takes if you don't set yours. For
different functions it takes the smallest one. The accuracy is for two layers
of 256 and 128 neurons and seed 1; another seed changes it by 0.1 - 0.2%.

### Random changes of the images

In each epoch the program turns, moves and resizes every training image a
little, so the network learns the digits and not the exact pixels. It gets
better at untidy digits, like those drawn in the window. The files with test
images are never changed.

### Settings file

The files in `configs` are examples:

```json
{
  "network": {
    "hidden": [
      {"size": 256, "activation": "tanh"},
      {"size": 128, "activation": "softsign"}
    ],
    "loss": "cross-entropy"
  },
  "training": {
    "epochs": 30,
    "learning_rate": 0.2,
    "batch_size": 32,
    "seed": 1
  },
  "augmentation": {
    "rotation": 15,
    "shift": 1,
    "scale": 0.15
  }
}
```

All fields are optional. Options of the command line win over the file. A
misspelled field is an error.

The exit code is not 0 if anything goes wrong. The programs write their messages
to the screen, and `numrec` also adds them to `recognition.log`.

A CSV file has one image in a line: the digit and then 784 pixels, row by row,
from 0 (background) to 255 (ink). A header line is optional.

## Window

The window of an installed program has a model already, so go to step 3.

1. Get a model: train it with `numrec` or with **Model > Learn model**. There
   you choose the layers, the activation function, the number of epochs and the
   learning rate, or load them from a settings file.
2. Open it with **File > Open model file...**.
3. Draw a digit and press **Recognize**.

The drawing is prepared the way MNIST was: the digit is scaled to fit 20x20
pixels and put on a 28x28 field by its center of mass. So its size and place on
the canvas don't matter.

## How it works

The training is stochastic gradient descent on small shuffled batches. The parts
of the network don't know about each other's details:

| Class | Job |
| --- | --- |
| `Activation` | One activation function. The network finds it by its name. |
| `Loss` | Turns the last sums into answers and compares them with the right ones |
| `DenseLayer` | Weights of one layer: sums, gradients and updates |
| `Network` | Puts layers and functions together, gives answers |
| `Trainer` | Epochs, order of the images, progress and cancelling |
| `Samples` | Images for the training. `augment()` wraps them and changes each one at random. |
| `Config` | All the settings, from a file, the command line or the window |

To add an activation function, write its formula and derivative in
`lib/src/activation.cpp` and add it to the list there. The files, the command
line, the window and the tests of the training pick it up by themselves.

The tests compare each function, the answers and all the gradients with a simple
version of the network in double precision. The inner loops work on four vectors
at a time and use AVX2 if the CPU has it. Each thread updates its own neurons,
so the result does not depend on the number of threads.

| Directory | Contents |
| --- | --- |
| `lib` | The network, the CSV reader, model files, preparation of drawings |
| `cmd` | `numrec` |
| `gui` | `numrecognition` |
| `configs` | Examples of settings |
| `packaging` | Icon and other files of the packages |
| `tests` | Tests, some of them train on real MNIST images |

Model files are JSON. Files of all older versions still load.

## License

[MIT](LICENSE)
