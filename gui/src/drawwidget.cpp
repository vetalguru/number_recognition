// Copyright (c) 2025 Vitalii Shkibtan. All rights reserved.

#include "include/drawwidget.hpp"

#include <QPainter>
#include <QPen>

namespace {
constexpr int kFieldSize = 280;
// In MNIST a line is about a tenth of the digit wide
constexpr int kPenWidth = 20;
constexpr int kWhite = 255;
}  // namespace

DrawWidget::DrawWidget(QWidget *parent)
    : QWidget(parent)
    , m_image(kFieldSize, kFieldSize, QImage::Format_Grayscale8) {
    m_image.fill(Qt::white);
    setFixedSize(m_image.size());
}

void DrawWidget::clear() {
    m_image.fill(Qt::white);
    update();
}

void DrawWidget::paintEvent(QPaintEvent * /*event*/) {
    QPainter painter(this);
    painter.drawImage(0, 0, m_image);
}

void DrawWidget::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        m_lastPoint = event->pos();
        drawTo(event->pos());  // A click leaves a dot
    }
}

void DrawWidget::mouseMoveEvent(QMouseEvent *event) {
    if ((event->buttons() & Qt::LeftButton) != 0) {
        drawTo(event->pos());
    }
}

void DrawWidget::drawTo(const QPoint& aPoint) {
    QPainter painter(&m_image);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(Qt::black, kPenWidth, Qt::SolidLine, Qt::RoundCap,
                        Qt::RoundJoin));
    if (aPoint == m_lastPoint) {
        painter.drawPoint(aPoint);
    } else {
        painter.drawLine(m_lastPoint, aPoint);
    }
    m_lastPoint = aPoint;
    update();
}

DigitDrawing DrawWidget::drawing() const {
    DigitDrawing result;
    result.width = static_cast<std::size_t>(m_image.width());
    result.height = static_cast<std::size_t>(m_image.height());
    result.ink.reserve(result.width * result.height);
    for (int y = 0; y < m_image.height(); ++y) {
        const uchar *line = m_image.constScanLine(y);
        for (int x = 0; x < m_image.width(); ++x) {
            result.ink.push_back(static_cast<std::uint8_t>(kWhite - line[x]));
        }
    }
    return result;
}
