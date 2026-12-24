// Copyright (c) 2025 Vitalii Shkibtan. All rights reserved.

#ifndef GUI_INCLUDE_DRAWWIDGET_HPP_
#define GUI_INCLUDE_DRAWWIDGET_HPP_

#include <QImage>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPoint>
#include <QWidget>

#include "include/digitimage.hpp"

class DrawWidget final : public QWidget {
    Q_OBJECT

 public:
    explicit DrawWidget(QWidget *parent = nullptr);

    DigitDrawing drawing() const;

 public slots:
    void clear();

 protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;

 private:
    void drawTo(const QPoint& aPoint);

    QImage m_image;
    QPoint m_lastPoint;
};

#endif  // GUI_INCLUDE_DRAWWIDGET_HPP_
