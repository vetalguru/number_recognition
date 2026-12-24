// Copyright (c) 2025 Vitalii Shkibtan. All rights reserved.

#include "include/mnistlearningform.hpp"

#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QMetaObject>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>

#include <stdexcept>
#include <vector>

#include "include/mnistcsvdataset.hpp"
#include "include/modelfile.hpp"
#include "include/perceptron.hpp"

namespace {
constexpr char kCancelled[] = "Training is cancelled";
constexpr int kEditWidth = 300;
}  // namespace

MnistLearningForm::MnistLearningForm(QWidget *parent)
    : QDialog(parent) {
    setWindowTitle("Learn model");

    m_trainFileEdit = new QLineEdit();
    m_trainFileEdit->setMinimumWidth(kEditWidth);
    m_outputFileEdit = new QLineEdit();
    auto *trainFileButton = new QPushButton("File...");
    auto *outputFileButton = new QPushButton("File...");

    auto *inputBox = new QGroupBox();
    auto *inputLayout = new QGridLayout(inputBox);
    inputLayout->addWidget(new QLabel("Train file: "), 0, 0, Qt::AlignRight);
    inputLayout->addWidget(m_trainFileEdit, 0, 1);
    inputLayout->addWidget(trainFileButton, 0, 2);
    inputLayout->addWidget(new QLabel("Output file: "), 1, 0, Qt::AlignRight);
    inputLayout->addWidget(m_outputFileEdit, 1, 1);
    inputLayout->addWidget(outputFileButton, 1, 2);

    m_progressBar = new QProgressBar();
    m_progressBar->setRange(0, TrainingOptions().epochs);
    m_progressBar->setValue(0);
    m_statusLabel = new QLabel();

    m_trainButton = new QPushButton("Train model");
    m_closeButton = new QPushButton("Close");
    auto *buttonsLayout = new QHBoxLayout();
    buttonsLayout->addStretch();
    buttonsLayout->addWidget(m_trainButton);
    buttonsLayout->addWidget(m_closeButton);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(inputBox);
    mainLayout->addWidget(m_progressBar);
    mainLayout->addWidget(m_statusLabel);
    mainLayout->addLayout(buttonsLayout);

    connect(trainFileButton, &QPushButton::clicked,
            this, &MnistLearningForm::onTrainFileButtonClick);
    connect(outputFileButton, &QPushButton::clicked,
            this, &MnistLearningForm::onOutputFileButtonClick);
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
    updateButtons();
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

void MnistLearningForm::updateButtons() {
    const bool isRunning = isTraining();
    m_trainFileEdit->setEnabled(!isRunning);
    m_outputFileEdit->setEnabled(!isRunning);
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
    m_isCancelled = false;
    m_progressBar->setValue(0);
    m_statusLabel->setText("Training...");
    m_watcher.setFuture(QtConcurrent::run(
        [this, trainFile = m_trainFileEdit->text(),
         outputFile = m_outputFileEdit->text()] {
            return train(trainFile, outputFile);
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
                                 const QString& aOutputFile) {
    try {
        const MnistCsvDataSet trainSet(aTrainFile.toStdString());
        if (!trainSet.isLoaded()) {
            return "Failed to load training data: " +
                   QString::fromStdString(trainSet.error());
        }

        std::vector<std::size_t> layers{MnistCsvDataSet::kMnistImageSize};
        layers.insert(layers.end(), kDefaultHiddenLayers.begin(),
                      kDefaultHiddenLayers.end());
        layers.push_back(MnistCsvDataSet::kMnistNumClasses);
        Perceptron network(layers);

        TrainingOptions options;
        options.isCancelled = [this] { return m_isCancelled.load(); };
        options.onEpoch = [this](const EpochReport& aReport) {
            QMetaObject::invokeMethod(this, [this, aReport] {
                showProgress(aReport.epoch, aReport.epochs, aReport.loss);
            }, Qt::QueuedConnection);
        };

        switch (network.train(trainSet.samples(), options)) {
            case TrainingResult::COMPLETED:
                break;
            case TrainingResult::CANCELLED:
                return kCancelled;
            case TrainingResult::DIVERGED:
                return "Training failed: the weights overflowed";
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
