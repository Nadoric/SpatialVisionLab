#pragma once
#include "Algorithms.h"
#include <QMainWindow>
#include <QFutureWatcher>
#include <functional>

class QListWidget;
class QTextBrowser;
class QPlainTextEdit;
class QDoubleSpinBox;
class QLabel;
class QPushButton;
class QCloseEvent;
class QTabWidget;
class QTextDocument;

namespace demo
{
    class PointCloudView;
    class RgbdPanel;
    class YoloPanel;

    struct JobOutcome
    {
        Result result;
        QString error;
        double milliseconds = 0;
    };

    class MainWindow : public QMainWindow
    {
        Q_OBJECT

      public:
        explicit MainWindow(QWidget* parent = nullptr);
        ~MainWindow() override;

        bool isBusy() const;

        RgbdPanel* rgbdPanel() const
        {
            return rgbdPanel_;
        }

        const Result& currentResult() const
        {
            return workspace().current;
        }

        const Cloud::ConstPtr originalCloud() const
        {
            return workspace().original;
        }

        void loadSample(int kind); // 0=桌面场景，1=球面，2=ICP。也供自动验证调用。
        void selectOperation(Operation operation);
        void executeSelected();
        void undo();
        void reset();

      protected:
        void closeEvent(QCloseEvent*) override;

      private:
        struct CloudWorkspace
        {
            Cloud::Ptr original;
            Cloud::Ptr target;
            Result current;
            std::vector<Result> history;
        };

        void buildUi();
        void updateWorkspace();
        bool isOpen3dWorkspace() const;
        CloudWorkspace& workspace();
        const CloudWorkspace& workspace() const;
        void updateSpecification();
        void refresh();
        void fitViews();
        void appendLog(const QString& message);
        void setBusy(bool busy);
        void openCloud(bool target);
        void saveResult(bool mesh);
        void openNativeViewer();
        void runTask(const QString& label,
            std::function<Result()> work,
            std::function<void(const Result&)> success);
        const Specification& specification() const;
        QListWidget* operations_ = nullptr;
        QLabel* heading_ = nullptr;
        QLabel* workspaceTitle_ = nullptr;
        QAction* nativeViewerAction_ = nullptr;
        QTabWidget* workspaceTabs_ = nullptr;
        QWidget* pointWorkspace_ = nullptr;
        QWidget* pclPage_ = nullptr;
        QWidget* open3dPage_ = nullptr;
        std::array<int, 2> selectedRows_{};
        QTextBrowser* help_ = nullptr;
        QPlainTextEdit* log_ = nullptr;
        std::array<QTextDocument*, 2> workspaceLogs_{};
        std::array<QDoubleSpinBox*, 4> parameters_{};
        std::array<QLabel*, 4> parameterLabels_{};
        QLabel* summary_ = nullptr;
        QLabel* parameterTitle_ = nullptr;
        QLabel* targetLabel_ = nullptr;
        QPushButton* runButton_ = nullptr;
        QWidget* operationPanel_ = nullptr;
        PointCloudView* originalView_ = nullptr;
        PointCloudView* resultView_ = nullptr;
        RgbdPanel* rgbdPanel_ = nullptr;
        RgbdPanel* open3dRgbdPanel_ = nullptr;
        YoloPanel* yoloPanel_ = nullptr;
        std::vector<QAction*> changingActions_;
        QFutureWatcher<JobOutcome>* watcher_ = nullptr;
        CloudWorkspace pclData_;
        CloudWorkspace open3dData_;
    };
} // namespace demo
