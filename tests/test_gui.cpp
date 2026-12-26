// Copyright (c) 2026 Vitalii Shkibtan. All rights reserved.

#include <gtest/gtest.h>

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QLineEdit>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QSignalSpy>
#include <QSpinBox>
#include <QTest>
#include <QTimer>

#include <algorithm>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "include/drawwidget.hpp"
#include "include/mainwindow.hpp"
#include "include/mnistlearningform.hpp"
#include "include/modelfile.hpp"
#include "include/testfiles.hpp"

namespace {
constexpr int kTimeout = 120'000;

// Drags the pressed mouse from one point to another
void drag(QWidget *aWidget, const QPoint& aFrom, const QPoint& aTo) {
    QTest::mousePress(aWidget, Qt::LeftButton, Qt::NoModifier, aFrom);
    QMouseEvent moveEvent(QEvent::MouseMove, aTo, aWidget->mapToGlobal(aTo),
                     Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(aWidget, &moveEvent);
    QTest::mouseRelease(aWidget, Qt::LeftButton, Qt::NoModifier, aTo);
}

std::uint8_t inkAt(const DigitDrawing& aDrawing, std::size_t aX,
                   std::size_t aY) {
    return aDrawing.ink.at(aY * aDrawing.width + aX);
}

bool isEmpty(const DigitDrawing& aDrawing) {
    return std::all_of(aDrawing.ink.begin(), aDrawing.ink.end(),
                       [](std::uint8_t aInk) { return aInk == 0; });
}

// Answers the next message box and returns its text through aText
void answerMessageBox(QMessageBox::StandardButton aButton, QString *aText) {
    QTimer::singleShot(100, [aButton, aText] {
        auto *box = qobject_cast<QMessageBox *>(
            QApplication::activeModalWidget());
        ASSERT_NE(box, nullptr);
        *aText = box->text();
        box->button(aButton)->click();
    });
}
}  // namespace

TEST(DrawWidgetTest, DrawsAndClears) {
    DrawWidget widget;
    EXPECT_TRUE(isEmpty(widget.drawing()));

    drag(&widget, {50, 40}, {200, 40});

    EXPECT_EQ(inkAt(widget.drawing(), 120, 40), 255);
    EXPECT_EQ(inkAt(widget.drawing(), 120, 100), 0);
    EXPECT_EQ(widget.grab().toImage().pixelColor(120, 40), QColor(Qt::black));
    widget.clear();
    EXPECT_TRUE(isEmpty(widget.drawing()));
}

TEST(DrawWidgetTest, ClickLeavesDot) {
    DrawWidget widget;

    QTest::mouseClick(&widget, Qt::RightButton, Qt::NoModifier, {60, 70});
    EXPECT_TRUE(isEmpty(widget.drawing()));
    QTest::mouseClick(&widget, Qt::LeftButton, Qt::NoModifier, {60, 70});
    EXPECT_EQ(inkAt(widget.drawing(), 60, 70), 255);
}

class MainWindowTest : public TempDirTest {
 protected:
    MainWindowTest() {
        m_window.show();
    }

    void click(const char *aName) {
        QTest::mouseClick(m_window.findChild<QPushButton *>(aName),
                          Qt::LeftButton);
    }

    QString title() const {
        return m_window.findChild<QGroupBox *>("result")->title();
    }

    // A network that always answers 7
    std::string saveSeven() const {
        NetworkConfig config;
        config.hidden.clear();
        Network network(config);
        std::vector<float> biases(config.outputs, 0.0F);
        biases[7] = 20.0F;
        network.setWeights(0,
            std::vector<float>(config.inputs * config.outputs, 0.0F), biases);
        modelfile::save(path("seven.json"), network);
        return path("seven.json");
    }

    MainWindow m_window;
};

TEST_F(MainWindowTest, Recognizes) {
    m_window.openModel(QString::fromStdString(saveSeven()));
    EXPECT_TRUE(m_window.windowTitle().startsWith("seven.json"));
    drag(m_window.findChild<DrawWidget *>(), {50, 40}, {200, 40});

    click("recognize");

    const auto bars = m_window.findChildren<QProgressBar *>();
    ASSERT_EQ(bars.size(), 10);
    EXPECT_EQ(title(), "Result: 7");
    EXPECT_EQ(bars.at(7)->value(), 100);
    EXPECT_EQ(bars.at(0)->value(), 0);

    click("clear");
    EXPECT_EQ(title(), "Result:");
    EXPECT_EQ(bars.at(7)->value(), 0);
    EXPECT_TRUE(isEmpty(m_window.findChild<DrawWidget *>()->drawing()));
}

TEST_F(MainWindowTest, AsksForModelAndDrawing) {
    QString text;
    answerMessageBox(QMessageBox::Ok, &text);
    click("recognize");
    EXPECT_TRUE(text.contains("without a learned model"));

    m_window.openModel(QString::fromStdString(saveSeven()));
    answerMessageBox(QMessageBox::Ok, &text);
    click("recognize");
    EXPECT_TRUE(text.contains("draw a number"));
}

TEST_F(MainWindowTest, KeepsModelIfNewOneIsWrong) {
    m_window.openModel(QString::fromStdString(saveSeven()));
    NetworkConfig small;
    small.inputs = 2;
    modelfile::save(path("small.json"), Network(small));

    EXPECT_THROW(m_window.openModel(QString::fromStdString(path("none"))),
                 std::runtime_error);
    EXPECT_THROW(m_window.openModel(
        QString::fromStdString(path("small.json"))), std::runtime_error);

    drag(m_window.findChild<DrawWidget *>(), {50, 40}, {200, 40});
    click("recognize");
    EXPECT_EQ(title(), "Result: 7");
}

TEST_F(MainWindowTest, OpensInstalledModel) {
    const QString root = QString::fromStdString(path(""));
    const QString seven = QString::fromStdString(saveSeven());
    ASSERT_TRUE(QDir(root).mkpath("bin"));
    ASSERT_TRUE(QDir(root).mkpath("share/number_recognition"));
    const QString title = m_window.windowTitle();

    m_window.openInstalledModel(root + "/bin");
    EXPECT_EQ(m_window.windowTitle(), title);

    // A broken file is not a reason to fail at start
    write("bin/model.json", "{");
    m_window.openInstalledModel(root + "/bin");
    EXPECT_EQ(m_window.windowTitle(), title);

    ASSERT_TRUE(QFile::copy(seven,
                            root + "/share/number_recognition/model.json"));
    m_window.openInstalledModel(root + "/bin");
    EXPECT_TRUE(m_window.windowTitle().startsWith("model.json"));
    drag(m_window.findChild<DrawWidget *>(), {50, 40}, {200, 40});
    click("recognize");
    EXPECT_EQ(this->title(), "Result: 7");
}

class LearningFormTest : public TempDirTest {
 protected:
    void setFiles(MnistLearningForm *aForm, const std::string& aTrainFile) {
        aForm->setFiles(QString::fromStdString(aTrainFile),
                        QString::fromStdString(path("model.json")));
    }

    static QPushButton *button(const MnistLearningForm& aForm,
                               const QString& aText) {
        for (auto *item : aForm.findChildren<QPushButton *>()) {
            if (item->text() == aText) {
                return item;
            }
        }
        return nullptr;
    }
};

TEST_F(LearningFormTest, TrainsInBackground) {
    MnistLearningForm form;
    form.show();
    auto *trainButton = button(form, "Train model");
    EXPECT_FALSE(trainButton->isEnabled());
    setFiles(&form, write("images.csv", easyImages(200)));
    EXPECT_TRUE(trainButton->isEnabled());
    QSignalSpy finished(&form, &MnistLearningForm::trainingFinished);

    QTest::mouseClick(trainButton, Qt::LeftButton);

    EXPECT_FALSE(trainButton->isEnabled());
    ASSERT_TRUE(finished.wait(kTimeout));
    EXPECT_EQ(finished.at(0).at(0).toString(), "");
    EXPECT_FALSE(form.isTraining());
    EXPECT_TRUE(trainButton->isEnabled());
    const auto *bar = form.findChild<QProgressBar *>();
    EXPECT_EQ(bar->value(), bar->maximum());
    EXPECT_EQ(toString(modelfile::load(path("model.json")).config().hidden),
              toString(NetworkConfig().hidden));
}

TEST_F(LearningFormTest, TrainsWithChosenSettings) {
    MnistLearningForm form;
    form.show();
    setFiles(&form, write("images.csv", easyImages(50)));
    // The first line editor of the settings has the layers
    const auto edits = form.findChildren<QLineEdit *>();
    const auto layers = std::find_if(edits.begin(), edits.end(),
        [](const QLineEdit *aEdit) { return aEdit->text() == "256,128"; });
    ASSERT_NE(layers, edits.end());
    (*layers)->setText("12, 8:tanh");
    form.findChild<QComboBox *>()->setCurrentText("softsign");
    form.findChild<QSpinBox *>()->setValue(2);
    QSignalSpy finished(&form, &MnistLearningForm::trainingFinished);

    form.startTraining();

    ASSERT_TRUE(finished.wait(kTimeout));
    EXPECT_EQ(finished.at(0).at(0).toString(), "");
    EXPECT_EQ(form.findChild<QProgressBar *>()->maximum(), 2);
    EXPECT_EQ(toString(modelfile::load(path("model.json")).config().hidden),
              "12:softsign,8:tanh");

    (*layers)->setText("12,many");
    form.startTraining();
    EXPECT_FALSE(form.isTraining());
}

TEST_F(LearningFormTest, KeepsSettings) {
    MnistLearningForm form;
    for (const char *layers :
            {"30:tanh,20:tanh", "30:tanh,20:relu", "5:relu"}) {
        Config config;
        config.network.hidden = parseLayers(layers, "relu");
        config.network.loss = "squared-error";
        config.training.epochs = 7;
        config.training.learningRate = 0.25;
        config.training.batchSize = 9;
        config.augmentation.rotation = 3.0;

        form.setConfig(config);
        const Config result = form.config();

        EXPECT_EQ(toString(result.network.hidden), layers);
        EXPECT_EQ(result.network.loss, "squared-error");
        EXPECT_EQ(result.training.epochs, 7);
        EXPECT_DOUBLE_EQ(result.training.learningRate, 0.25);
        EXPECT_EQ(result.training.batchSize, 9U);
        EXPECT_DOUBLE_EQ(result.augmentation.rotation, 3.0);
    }
    Config config;
    config.network.hidden.clear();
    form.setConfig(config);
    EXPECT_TRUE(form.config().network.hidden.empty());

    auto *augmentation = form.findChild<QCheckBox *>();
    augmentation->setChecked(false);
    EXPECT_FALSE(form.config().augmentation.isEnabled());
    config.augmentation = AugmentationConfig::none();
    form.setConfig(config);
    EXPECT_FALSE(augmentation->isChecked());
    augmentation->setChecked(true);
    EXPECT_TRUE(form.config().augmentation.isEnabled());
}

TEST_F(LearningFormTest, AsksBeforeReplacingFile) {
    MnistLearningForm form;
    form.show();
    setFiles(&form, path("missing.csv"));
    write("model.json", "precious");
    QString text;

    answerMessageBox(QMessageBox::No, &text);
    QTest::mouseClick(button(form, "Train model"), Qt::LeftButton);
    EXPECT_TRUE(text.contains("already exists"));
    EXPECT_FALSE(form.isTraining());

    QSignalSpy finished(&form, &MnistLearningForm::trainingFinished);
    answerMessageBox(QMessageBox::Yes, &text);
    QTest::mouseClick(button(form, "Train model"), Qt::LeftButton);
    ASSERT_TRUE(finished.wait(kTimeout));
    EXPECT_TRUE(finished.at(0).at(0).toString().contains("Failed to load"));
    EXPECT_EQ(read(path("model.json")), "precious");
}

TEST_F(LearningFormTest, CancelStopsTraining) {
    MnistLearningForm form;
    form.show();
    setFiles(&form, write("images.csv", easyImages(5000)));
    QSignalSpy finished(&form, &MnistLearningForm::trainingFinished);

    form.startTraining();
    QTest::mouseClick(button(form, "Cancel"), Qt::LeftButton);

    ASSERT_TRUE(finished.wait(kTimeout));
    EXPECT_TRUE(finished.at(0).at(0).toString().contains("cancelled"));
    EXPECT_FALSE(std::filesystem::exists(path("model.json")));
    EXPECT_TRUE(form.isVisible());
}

// The first version went on with a deleted window
TEST_F(LearningFormTest, ClosingStopsTraining) {
    auto form = std::make_unique<MnistLearningForm>();
    form->show();
    setFiles(form.get(), write("images.csv", easyImages(5000)));

    form->startTraining();
    form->close();
    EXPECT_FALSE(form->isTraining());

    form->startTraining();
    form.reset();
    EXPECT_FALSE(std::filesystem::exists(path("model.json")));
}

int main(int argc, char *argv[]) {
    ::testing::InitGoogleTest(&argc, argv);
    const QApplication application(argc, argv);
    return RUN_ALL_TESTS();
}
