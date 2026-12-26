// Copyright (c) 2025 Vitalii Shkibtan. All rights reserved.

#include "include/mnistlearningform.hpp"

#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QMetaObject>
#include <QStringList>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>

#include <algorithm>
#include <stdexcept>
#include <string>
#include <vector>

#include "include/activation.hpp"
#include "include/augmentation.hpp"
#include "include/mnistcsvdataset.hpp"
#include "include/modelfile.hpp"
#include "include/network.hpp"
#include "include/trainer.hpp"

namespace {
constexpr char kCancelled[] = "Training is cancelled";
constexpr int kEditWidth = 300;
constexpr int kLearningRateDecimals = 4;
}  // namespace

MnistLearningForm::MnistLearningForm(QWidget *parent)
    : QDialog(parent) {
    setWindowTitle("Learn model");

    m_progressBar = new QProgressBar();
    m_progressBar->setValue(0);
    m_statusLabel = new QLabel();

    m_trainButton = new QPushButton("Train model");
    m_closeButton = new QPushButton("Close");
    auto *buttonsLayout = new QHBoxLayout();
    buttonsLayout->addStretch();
    buttonsLayout->addWidget(m_trainButton);
    buttonsLayout->addWidget(m_closeButton);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(createFilesBox());
    mainLayout->addWidget(createSettingsBox());
    mainLayout->addWidget(m_progressBar);
    mainLayout->addWidget(m_statusLabel);
    mainLayout->addLayout(buttonsLayout);

    connect(m_trainFileEdit, &QLineEdit::textChanged,
            this, &MnistLearningForm::updateButtons);
    connect(m_outputFileEdit, &QLineEdit::textChanged,
            this, &MnistLearningForm::updateButtons);
    connect(m_trainButton, &QPushButton::clicked,
            this, &MnistLearningForm::onTrainButtonClick);
    connect(m_closeButton, &QPushButton::clicked,
            this, &MnistLearningForm::onCloseButtonClick);
    connect(&m_watcher, &QFutureWatcher<QString>::finished,
            this, &MnistLearningForm::onFinished);
    setConfig(Config());
    updateButtons();
}

QWidget *MnistLearningForm::createFilesBox() {
    m_trainFileEdit = new QLineEdit();
    m_trainFileEdit->setMinimumWidth(kEditWidth);
    m_outputFileEdit = new QLineEdit();
    auto *trainFileButton = new QPushButton("File...");
    auto *outputFileButton = new QPushButton("File...");

    auto *box = new QGroupBox();
    auto *layout = new QGridLayout(box);
    layout->addWidget(new QLabel("Train file: "), 0, 0, Qt::AlignRight);
    layout->addWidget(m_trainFileEdit, 0, 1);
    layout->addWidget(trainFileButton, 0, 2);
    layout->addWidget(new QLabel("Output file: "), 1, 0, Qt::AlignRight);
    layout->addWidget(m_outputFileEdit, 1, 1);
    layout->addWidget(outputFileButton, 1, 2);

    connect(trainFileButton, &QPushButton::clicked,
            this, &MnistLearningForm::onTrainFileButtonClick);
    connect(outputFileButton, &QPushButton::clicked,
            this, &MnistLearningForm::onOutputFileButtonClick);
    return box;
}

QWidget *MnistLearningForm::createSettingsBox() {
    m_layersEdit = new QLineEdit();
    m_layersEdit->setToolTip("Sizes separated by commas. A layer can have its "
                             "own function: 256:tanh,128:softsign");
    m_activationBox = new QComboBox();
    m_activationBox->setToolTip("For the layers without their own function");
    for (const std::string& name : activationNames()) {
        m_activationBox->addItem(QString::fromStdString(name));
    }
    m_epochsBox = new QSpinBox();
    m_epochsBox->setRange(1, kMaxEpochs);
    m_learningRateBox = new QDoubleSpinBox();
    m_learningRateBox->setDecimals(kLearningRateDecimals);
    m_learningRateBox->setRange(0.0, kMaxLearningRate);
    m_learningRateBox->setSingleStep(0.1);
    m_learningRateBox->setSpecialValueText("Auto");
    m_augmentationBox = new QCheckBox("Turn, move and resize them at random");
    m_augmentationBox->setToolTip("The model gets better at untidy digits, "
                                  "and the training takes longer");
    auto *configButton = new QPushButton("Load settings...");

    m_settingsBox = new QGroupBox();
    auto *layout = new QFormLayout(m_settingsBox);
    layout->addRow("Hidden layers: ", m_layersEdit);
    layout->addRow("Activation: ", m_activationBox);
    layout->addRow("Epochs: ", m_epochsBox);
    layout->addRow("Learning rate: ", m_learningRateBox);
    layout->addRow("Images: ", m_augmentationBox);
    layout->addRow(configButton);

    connect(configButton, &QPushButton::clicked,
            this, &MnistLearningForm::onConfigButtonClick);
    return m_settingsBox;
}

MnistLearningForm::~MnistLearningForm() {
    // The background thread uses this object
    m_isCancelled = true;
    m_watcher.waitForFinished();
}

void MnistLearningForm::setFiles(const QString& aTrainFile,
                                 const QString& aOutputFile) {
    m_trainFileEdit->setText(aTrainFile);
    m_outputFileEdit->setText(aOutputFile);
}

void MnistLearningForm::setConfig(const Config& aConfig) {
    m_config = aConfig;
    const std::vector<LayerConfig>& layers = aConfig.network.hidden;
    const std::string common =
        layers.empty() ? LayerConfig().activation : layers.front().activation;
    const bool isCommon = std::all_of(layers.begin(), layers.end(),
        [&](const LayerConfig& aLayer) { return aLayer.activation == common; });

    QStringList items;
    for (const LayerConfig& layer : layers) {
        items << QString::fromStdString(isCommon ? std::to_string(layer.size)
                                                 : toString({layer}));
    }
    m_layersEdit->setText(items.join(","));
    m_activationBox->setCurrentText(findActivation(common).name());
    m_epochsBox->setValue(aConfig.training.epochs);
    m_learningRateBox->setValue(aConfig.training.learningRate);
    m_augmentationBox->setChecked(aConfig.augmentation.isEnabled());
}

Config MnistLearningForm::config() const {
    Config result = m_config;
    result.network.hidden.clear();
    if (!m_layersEdit->text().isEmpty()) {
        result.network.hidden =
            parseLayers(m_layersEdit->text().remove(' ').toStdString(),
                        m_activationBox->currentText().toStdString());
    }
    result.training.epochs = m_epochsBox->value();
    result.training.learningRate = m_learningRateBox->value();
    if (!m_augmentationBox->isChecked()) {
        result.augmentation = AugmentationConfig::none();
    } else if (!result.augmentation.isEnabled()) {
        result.augmentation = AugmentationConfig();
    }
    return result;
}

bool MnistLearningForm::isTraining() const {
    return m_watcher.isRunning();
}

void MnistLearningForm::onTrainFileButtonClick() {
    const QString path = QFileDialog::getOpenFileName(this,
        "Open MNIST Train File", QString(), "MNIST CSV Train File (*.csv)");
    if (!path.isEmpty()) {
        m_trainFileEdit->setText(path);
    }
}

void MnistLearningForm::onOutputFileButtonClick() {
    // The question about an existing file comes with the "Train" button,
    // because the name can also be typed in
    QString path = QFileDialog::getSaveFileName(this,
        "Save model file", QString(), "MNIST Trained model file (*.json)",
        nullptr, QFileDialog::DontConfirmOverwrite);
    if (path.isEmpty()) {
        return;
    }
    if (QFileInfo(path).suffix().isEmpty()) {
        path += ".json";
    }
    m_outputFileEdit->setText(path);
}

void MnistLearningForm::onConfigButtonClick() {
    const QString path = QFileDialog::getOpenFileName(this,
        "Open settings", QString(), "JSON file (*.json)");
    if (path.isEmpty()) {
        return;
    }
    try {
        setConfig(loadConfig(path.toStdString()));
    } catch (const std::exception& e) {
        QMessageBox::warning(this, "Unable to load settings", e.what());
    }
}

void MnistLearningForm::updateButtons() {
    const bool isRunning = isTraining();
    m_trainFileEdit->setEnabled(!isRunning);
    m_outputFileEdit->setEnabled(!isRunning);
    m_settingsBox->setEnabled(!isRunning);
    m_trainButton->setEnabled(!isRunning &&
                              !m_trainFileEdit->text().isEmpty() &&
                              !m_outputFileEdit->text().isEmpty());
    m_closeButton->setText(isRunning ? "Cancel" : "Close");
}

void MnistLearningForm::onTrainButtonClick() {
    const QString outputFile = m_outputFileEdit->text();
    if (QFileInfo::exists(outputFile) &&
        QMessageBox::question(this, "Save model file",
            outputFile + " already exists.\nDo you want to replace it?") !=
                QMessageBox::Yes) {
        return;
    }
    startTraining();
}

void MnistLearningForm::onCloseButtonClick() {
    if (isTraining()) {
        cancelTraining();
    } else {
        close();
    }
}

void MnistLearningForm::startTraining() {
    if (isTraining()) {
        return;
    }
    Config settings;
    try {
        settings = config();
    } catch (const std::invalid_argument& e) {
        m_statusLabel->setText(e.what());
        return;
    }
    m_isCancelled = false;
    m_progressBar->setRange(0, settings.training.epochs);
    m_progressBar->setValue(0);
    m_statusLabel->setText("Training...");
    m_watcher.setFuture(QtConcurrent::run(
        [this, trainFile = m_trainFileEdit->text(),
         outputFile = m_outputFileEdit->text(), settings] {
            return train(trainFile, outputFile, settings);
        }));
    updateButtons();
}

void MnistLearningForm::cancelTraining() {
    m_isCancelled = true;
}

void MnistLearningForm::done(int aResult) {
    cancelTraining();
    m_watcher.waitForFinished();
    QDialog::done(aResult);
}

QString MnistLearningForm::train(const QString& aTrainFile,
                                 const QString& aOutputFile,
                                 const Config& aConfig) {
    try {
        const MnistCsvDataSet trainSet(aTrainFile.toStdString());
        if (!trainSet.isLoaded()) {
            return "Failed to load training data: " +
                   QString::fromStdString(trainSet.error());
        }

        Network network(aConfig.network, aConfig.training.seed);
        Trainer trainer(aConfig.training);
        trainer.setIsCancelled([this] { return m_isCancelled.load(); });
        trainer.setOnEpoch([this](const EpochReport& aReport) {
            QMetaObject::invokeMethod(this, [this, aReport] {
                showProgress(aReport.epoch, aReport.epochs, aReport.loss);
            }, Qt::QueuedConnection);
        });

        const Samples samples = augment(
            trainSet.samples(), aConfig.augmentation, aConfig.training.seed);
        switch (trainer.train(&network, samples)) {
            case TrainingResult::COMPLETED:
                break;
            case TrainingResult::CANCELLED:
                return kCancelled;
            case TrainingResult::DIVERGED:
                return "Training failed: try a lower learning rate";
        }
        modelfile::save(aOutputFile.toStdString(), network);
    } catch (const std::exception& e) {
        return e.what();
    }
    return {};
}

void MnistLearningForm::showProgress(int aEpoch, int aEpochs, double aLoss) {
    m_progressBar->setValue(aEpoch);
    m_statusLabel->setText(QString("Epoch %1 of %2, loss: %3")
        .arg(aEpoch).arg(aEpochs).arg(aLoss, 0, 'f', 4));
}

void MnistLearningForm::onFinished() {
    const QString error = m_watcher.result();
    updateButtons();
    m_statusLabel->setText(error.isEmpty() ? "Model saved successfully!"
                                           : error);
    emit trainingFinished(error);
}
