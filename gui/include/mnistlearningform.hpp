// Copyright (c) 2025 Vitalii Shkibtan. All rights reserved.

#ifndef GUI_INCLUDE_MNISTLEARNINGFORM_HPP_
#define GUI_INCLUDE_MNISTLEARNINGFORM_HPP_

#include <QDialog>
#include <QFutureWatcher>
#include <QLabel>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QString>

#include <atomic>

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
    void onTrainButtonClick();
    void onCloseButtonClick();
    void onFinished();
    void updateButtons();

 private:
    // Runs in the background thread. Returns the text of the error.
    QString train(const QString& aTrainFile, const QString& aOutputFile);
    void showProgress(int aEpoch, int aEpochs, double aLoss);

    QLineEdit *m_trainFileEdit = nullptr;
    QLineEdit *m_outputFileEdit = nullptr;
    QProgressBar *m_progressBar = nullptr;
    QLabel *m_statusLabel = nullptr;
    QPushButton *m_trainButton = nullptr;
    QPushButton *m_closeButton = nullptr;

    QFutureWatcher<QString> m_watcher;
    std::atomic<bool> m_isCancelled{false};
};

#endif  // GUI_INCLUDE_MNISTLEARNINGFORM_HPP_
