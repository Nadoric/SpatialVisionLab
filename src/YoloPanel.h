#pragma once

#include <QImage>
#include <QFutureWatcher>
#include <QWidget>

class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;

namespace demo
{
    class YoloImagePreview;

    struct YoloResult
    {
        QImage image;
        QString summary;
        QString error;
    };

    class YoloPanel : public QWidget
    {
      public:
        explicit YoloPanel(QWidget* parent = nullptr);
        ~YoloPanel() override;
        bool isBusy() const;

      private:
        void run();
        void updateImages();

        QLineEdit* model_;
        QLineEdit* labels_;
        QComboBox* format_;
        QComboBox* processing_;
        QSpinBox* size_;
        QDoubleSpinBox* confidence_;
        QDoubleSpinBox* overlap_;
        YoloImagePreview* before_;
        YoloImagePreview* after_;
        QLabel* status_;
        QPushButton* save_;
        QWidget* controls_;
        QImage image_;
        QImage result_;
        QFutureWatcher<YoloResult>* watcher_ = nullptr;
    };
} // namespace demo
