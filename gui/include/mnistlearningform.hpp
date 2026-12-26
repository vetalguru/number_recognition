// Copyright (c) 2025 Vitalii Shkibtan. All rights reserved.

#ifndef GUI_INCLUDE_MNISTLEARNINGFORM_HPP_
#define GUI_INCLUDE_MNISTLEARNINGFORM_HPP_

#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDoubleSpinBox>
#include <QFutureWatcher>
#include <QLabel>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QSpinBox>
#include <QString>

#include <atomic>

#include "include/config.hpp"

// Trains a model in a background thread and saves it to a file
class MnistLearningForm final : public QDialog {
    Q_OBJECT

 public:
    explicit MnistLearningForm(QWidget *parent = nullptr);
    ~MnistLearningForm() override;

    MnistLearningForm(const MnistLearningForm&) = delete;
    MnistLearningForm& operator=(const MnistLearningForm&) = delete;
    MnistLearningForm(MnistLearningForm&&) = delete;
    MnistLearningForm& operator=(MnistLearningForm&&) = delete;

    void setFiles(const QString& aTrainFile, const QString& aOutputFile);
    // Shows the settings in the fields of the window
    void setConfig(const Config& aConfig);
    // The settings from the fields. Throws std::invalid_argument if they are
    // wrong.
    Config config() const;
    bool isTraining() const;

 signals:
    // aError is empty if the model is saved
    void trainingFinished(const QString& aError);

 public slots:
    void startTraining();
    void cancelTraining();
    // Stops the training if the window is closed
    void done(int aResult) override;

 private slots:
    void onTrainFileButtonClick();
    void onOutputFileButtonClick();
    void onConfigButtonClick();
    void onTrainButtonClick();
    void onCloseButtonClick();
    void onFinished();
    void updateButtons();

 private:
    QWidget *createFilesBox();
    QWidget *createSettingsBox();

    // Runs in the background thread. Returns the text of the error.
    QString train(const QString& aTrainFile, const QString& aOutputFile,
                  const Config& aConfig);
    void showProgress(int aEpoch, int aEpochs, double aLoss);

    QLineEdit *m_trainFileEdit = nullptr;
    QLineEdit *m_outputFileEdit = nullptr;
    QWidget *m_settingsBox = nullptr;
    QLineEdit *m_layersEdit = nullptr;
    QComboBox *m_activationBox = nullptr;
    QSpinBox *m_epochsBox = nullptr;
    QDoubleSpinBox *m_learningRateBox = nullptr;
    QCheckBox *m_augmentationBox = nullptr;
    QProgressBar *m_progressBar = nullptr;
    QLabel *m_statusLabel = nullptr;
    QPushButton *m_trainButton = nullptr;
    QPushButton *m_closeButton = nullptr;

    Config m_config;  // The settings that have no fields come from here
    QFutureWatcher<QString> m_watcher;
    std::atomic<bool> m_isCancelled{false};
};

#endif  // GUI_INCLUDE_MNISTLEARNINGFORM_HPP_
