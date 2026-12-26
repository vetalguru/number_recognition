// Copyright (c) 2025 Vitalii Shkibtan. All rights reserved.

#ifndef GUI_INCLUDE_MAINWINDOW_HPP_
#define GUI_INCLUDE_MAINWINDOW_HPP_

#include <QGroupBox>
#include <QMainWindow>
#include <QProgressBar>
#include <QString>

#include <array>
#include <optional>

#include "include/network.hpp"

class DrawWidget;

class MainWindow final : public QMainWindow {
    Q_OBJECT

 public:
    explicit MainWindow(QWidget *parent = nullptr);

    // Throws std::runtime_error if the file is not a model for MNIST images.
    // The current model stays then.
    void openModel(const QString& aFileName);

    // Opens the model installed with the program, if there is one.
    // aProgramDir is the directory of the program.
    void openInstalledModel(const QString& aProgramDir);

 private slots:
    // Main menu
    void onModelFileOpen();
    void onLearnModel();
    void onAbout();

    // Buttons
    void onRecognizeButtonClick();
    void onClearButtonClick();

 private:
    QWidget *createDrawBox();
    QWidget *createResultBox();
    void createMenu();

    static constexpr int kNumberClasses = 10;  // numbers from 0 to 9
    std::array<QProgressBar *, kNumberClasses> m_progressBars{};
    DrawWidget *m_drawWidget = nullptr;
    QGroupBox *m_resultBox = nullptr;

    std::optional<Network> m_network;
};

#endif  // GUI_INCLUDE_MAINWINDOW_HPP_
