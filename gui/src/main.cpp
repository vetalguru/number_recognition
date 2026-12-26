// Copyright (c) 2025 Vitalii Shkibtan. All rights reserved.

#include <QApplication>
#include <QIcon>

#include "include/mainwindow.hpp"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setWindowIcon(QIcon(":/numrecognition.png"));
    QApplication::setDesktopFileName("numrecognition");
    MainWindow w;
    w.openInstalledModel(QApplication::applicationDirPath());
    w.show();
    return app.exec();
}
