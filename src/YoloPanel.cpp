#include "YoloPanel.h"
#include <opencv2/dnn.hpp>
#include <opencv2/imgproc.hpp>
#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QDoubleSpinBox>
#include <QElapsedTimer>
#include <QFile>
#include <QFileDialog>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QSpinBox>
#include <QStringList>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>
#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>
#include <stdexcept>

namespace demo
{
    namespace
    {
        enum Format
        {
            EndToEnd,
            ClassScores,
            Objectness,
            Classification
        };

        enum Processing
        {
            BoxesOnly,
            Edges,
            Threshold,
            DominantHue,
            Blur
        };

        constexpr const char* processingNames[] = {
            "仅绘制检测框", "Canny 边缘提取", "Otsu 自动二值化", "HSV 主色分析", "高斯模糊"};

        struct Detection
        {
            cv::Rect2d box;
            float score;
            int label;
        };

        QByteArray readFile(const QString& path)
        {
            QFile file(path);
            if (!file.open(QIODevice::ReadOnly))
            {
                throw std::runtime_error(file.errorString().toStdString());
            }
            return file.readAll();
        }

        struct Example
        {
            const char* title;
            const char* model;
            const char* image;
            const char* labels;
            Format format;
            int size;
        };

        const Example examples[] = {
            {"YOLO26n · 街景检测", "yolo26n.onnx", "bus.jpg", "coco.names.txt", ClassScores, 640},
            {"YOLO26n · 球员检测",
                "yolo26n.onnx",
                "zidane.jpg",
                "coco.names.txt",
                ClassScores,
                640},
            {"YOLO26n · 端到端检测",
                "yolo26n-e2e.onnx",
                "bus.jpg",
                "coco.names.txt",
                EndToEnd,
                640},
            {"YOLO11n · 街景检测", "yolo11n.onnx", "bus.jpg", "coco.names.txt", ClassScores, 640},
            {"YOLOv5nu · 街景检测", "yolov5nu.onnx", "bus.jpg", "coco.names.txt", ClassScores, 640},
            {"YOLO26n-cls · 图像分类",
                "yolo26n-cls.onnx",
                "bus.jpg",
                "imagenet.names.txt",
                Classification,
                224},
        };

        QString exampleFolder(const Example& example)
        {
            QDir dir(QCoreApplication::applicationDirPath());
            do
            {
                if (dir.exists(QString("models/yolo/%1").arg(example.model)) &&
                    dir.exists(QString("models/yolo/%1").arg(example.image)))
                {
                    return dir.absoluteFilePath("models/yolo");
                }
            } while (dir.cdUp());
            return {};
        }

        std::vector<Detection> decode(const cv::Mat& output,
            Format format,
            float confidence,
            float overlap,
            double scale,
            int left,
            int top,
            cv::Size image)
        {
            if (output.type() != CV_32F || output.dims != 3 || output.size[0] != 1)
            {
                throw std::runtime_error("Expected a batch-1 FP32 detection tensor.");
            }
            cv::Mat rows(
                output.size[1], output.size[2], CV_32F, const_cast<float*>(output.ptr<float>()));
            if (format == ClassScores)
            {
                rows = rows.t();
            }
            const int firstClass = format == Objectness ? 5 : 4;
            if ((format == EndToEnd && rows.cols != 6) ||
                (format != EndToEnd && rows.cols <= firstClass))
            {
                throw std::runtime_error("Detection output does not match the selected format.");
            }

            std::vector<Detection> candidates;
            std::vector<cv::Rect2d> boxes;
            std::vector<float> scores;
            std::vector<int> labels;
            for (int i = 0; i < rows.rows; ++i)
            {
                const float* row = rows.ptr<float>(i);
                if (!std::all_of(row,
                        row + rows.cols,
                        [](float value)
                        {
                            return std::isfinite(value);
                        }))
                {
                    continue;
                }
                if (format == EndToEnd && (row[5] < 0 || row[5] > 100000))
                {
                    continue;
                }
                const float* best = format == EndToEnd
                    ? row + 4
                    : std::max_element(row + firstClass, row + rows.cols);
                const float score = *best * (format == Objectness ? row[4] : 1.f);
                if (score <= confidence)
                {
                    continue;
                }
                const int label = format == EndToEnd ? int(row[5]) : int(best - row - firstClass);
                const double x1 = format == EndToEnd ? row[0] : row[0] - row[2] * .5;
                const double y1 = format == EndToEnd ? row[1] : row[1] - row[3] * .5;
                const double x2 = format == EndToEnd ? row[2] : row[0] + row[2] * .5;
                const double y2 = format == EndToEnd ? row[3] : row[1] + row[3] * .5;
                auto point = [&](double x, double y)
                {
                    return cv::Point2d(std::clamp((x - left) / scale, 0., double(image.width)),
                        std::clamp((y - top) / scale, 0., double(image.height)));
                };
                const auto start = point(x1, y1);
                const auto end = point(x2, y2);
                if (end.x <= start.x || end.y <= start.y)
                {
                    continue;
                }
                const cv::Rect2d box(start, end);
                candidates.push_back({box, score, label});
                boxes.push_back(box);
                scores.push_back(score);
                labels.push_back(label);
            }
            if (format == EndToEnd)
            {
                return candidates;
            }
            std::vector<int> keep;
            cv::dnn::NMSBoxesBatched(boxes, scores, labels, confidence, overlap, keep);
            std::vector<Detection> result;
            for (int index : keep)
            {
                result.push_back(candidates[index]);
            }
            return result;
        }

        QString processRegion(const cv::Mat& source, cv::Mat& destination, Processing processing)
        {
            if (processing == Blur)
            {
                const double sigma = std::clamp(std::min(source.rows, source.cols) / 12., 2., 36.);
                cv::GaussianBlur(source, destination, {}, sigma, sigma, cv::BORDER_REPLICATE);
                return {};
            }
            if (processing == DominantHue)
            {
                cv::Mat hsv;
                cv::cvtColor(source, hsv, cv::COLOR_RGB2HSV);
                std::array<int, 12> hues{};
                int colored = 0;
                for (int y = 0; y < hsv.rows; ++y)
                {
                    const auto* pixels = hsv.ptr<cv::Vec3b>(y);
                    for (int x = 0; x < hsv.cols; ++x)
                    {
                        if (pixels[x][1] >= 48 && pixels[x][2] >= 40)
                        {
                            ++hues[pixels[x][0] / 15];
                            ++colored;
                        }
                    }
                }
                if (colored == 0)
                {
                    return "低饱和度或暗色";
                }
                const auto peak = std::max_element(hues.begin(), hues.end());
                const int degrees = int(peak - hues.begin()) * 30;
                return QString("主色相 %1–%2°（%3% 彩色像素）")
                    .arg(degrees)
                    .arg(degrees + 29)
                    .arg(100. * *peak / colored, 0, 'f', 0);
            }

            cv::Mat gray;
            cv::cvtColor(source, gray, cv::COLOR_RGB2GRAY);
            if (processing == Edges)
            {
                cv::Canny(gray, gray, 60, 150);
                cv::cvtColor(gray, destination, cv::COLOR_GRAY2RGB);
                return {};
            }
            const double threshold =
                cv::threshold(gray, gray, 0, 255, cv::THRESH_BINARY | cv::THRESH_OTSU);
            cv::cvtColor(gray, destination, cv::COLOR_GRAY2RGB);
            return QString("阈值 %1").arg(threshold, 0, 'f', 0);
        }

        YoloResult infer(QImage image,
            QString model,
            QString names,
            Format format,
            int size,
            float confidence,
            float overlap,
            Processing processing)
        {
            try
            {
                QElapsedTimer timer;
                timer.start();
                const auto bytes = readFile(model);
                auto net = cv::dnn::readNetFromONNX(bytes.constData(), std::size_t(bytes.size()));
                QStringList labels;
                if (!names.isEmpty())
                {
                    labels = QString::fromUtf8(readFile(names)).split('\n');
                }
                auto name = [&](int index) -> QString
                {
                    if (index < labels.size() && !labels[index].trimmed().isEmpty())
                    {
                        return labels[index].trimmed();
                    }
                    return QString("#%1").arg(index);
                };
                image = image.convertToFormat(QImage::Format_RGB888);
                cv::Mat rgb(image.height(),
                    image.width(),
                    CV_8UC3,
                    image.bits(),
                    std::size_t(image.bytesPerLine()));
                cv::Mat input;
                const double scale = double(size) / std::max(rgb.cols, rgb.rows);
                const int width = std::max(1, int(std::round(rgb.cols * scale)));
                const int height = std::max(1, int(std::round(rgb.rows * scale)));
                const int left = (size - width) / 2;
                const int top = (size - height) / 2;
                if (format == Classification)
                {
                    const int side = std::min(rgb.cols, rgb.rows);
                    cv::resize(
                        rgb(cv::Rect((rgb.cols - side) / 2, (rgb.rows - side) / 2, side, side)),
                        input,
                        {size, size});
                }
                else
                {
                    cv::resize(rgb, input, {width, height});
                    cv::copyMakeBorder(input,
                        input,
                        top,
                        size - height - top,
                        left,
                        size - width - left,
                        cv::BORDER_CONSTANT,
                        {114, 114, 114});
                }
                net.setInput(cv::dnn::blobFromImage(input, 1. / 255.));
                const auto outputs = net.getUnconnectedOutLayersNames();
                if (outputs.size() != 1)
                {
                    throw std::runtime_error(
                        "Choose a single-output detection or classification model.");
                }
                const auto output = net.forward(outputs.front()).clone();
                QStringList summary;
                if (format == Classification)
                {
                    if (output.type() != CV_32F || output.dims != 2 || output.rows != 1 ||
                        output.cols == 0)
                    {
                        throw std::runtime_error("Expected [1, classes] classification output.");
                    }
                    const float* scores = output.ptr<float>();
                    if (!std::all_of(scores,
                            scores + output.cols,
                            [](float value)
                            {
                                return std::isfinite(value);
                            }))
                    {
                        throw std::runtime_error("Classification returned invalid scores.");
                    }
                    std::vector<int> indices(output.cols);
                    std::iota(indices.begin(), indices.end(), 0);
                    const int count = std::min(5, output.cols);
                    std::partial_sort(indices.begin(),
                        indices.begin() + count,
                        indices.end(),
                        [scores](int a, int b)
                        {
                            return scores[a] > scores[b];
                        });
                    for (int i = 0; i < count; ++i)
                    {
                        summary << QString("%1  %2%")
                                       .arg(name(indices[i]))
                                       .arg(scores[indices[i]] * 100, 0, 'f', 1);
                    }
                }
                else
                {
                    auto detections =
                        decode(output, format, confidence, overlap, scale, left, top, rgb.size());
                    std::vector<QString> details(detections.size());
                    if (processing != BoxesOnly && !detections.empty())
                    {
                        // 始终从原图读取，重叠目标不会对同一区域重复叠加处理。
                        const auto source = rgb.clone();
                        for (std::size_t i = 0; i < detections.size(); ++i)
                        {
                            const auto& box = detections[i].box;
                            const cv::Rect region(
                                cv::Point(int(std::floor(box.x)), int(std::floor(box.y))),
                                cv::Point(int(std::ceil(box.x + box.width)),
                                    int(std::ceil(box.y + box.height))));
                            const auto clipped = region & cv::Rect({}, rgb.size());
                            if (!clipped.empty())
                            {
                                auto destination = rgb(clipped);
                                details[i] =
                                    processRegion(source(clipped), destination, processing);
                            }
                        }
                    }
                    QPainter painter(&image);
                    painter.setPen(QPen(QColor("#17e5bf"), 2));
                    for (std::size_t i = 0; i < detections.size(); ++i)
                    {
                        const auto& detection = detections[i];
                        const auto& box = detection.box;
                        const QRectF rect(box.x, box.y, box.width, box.height);
                        painter.drawRect(rect);
                        QString caption = QString("%1  %2%")
                                              .arg(name(detection.label))
                                              .arg(detection.score * 100, 0, 'f', 1);
                        if (!details[i].isEmpty())
                        {
                            caption += " · " + details[i];
                        }
                        const int badgeWidth = std::min(
                            image.width(), painter.fontMetrics().horizontalAdvance(caption) + 10);
                        const QPointF anchor(std::min(box.x, double(image.width() - badgeWidth)),
                            std::max(0., box.y - 24));
                        const QRectF badge(anchor, QSizeF(badgeWidth, 24));
                        painter.fillRect(badge, QColor("#123c39"));
                        painter.drawText(badge, Qt::AlignCenter, caption);
                    }
                    summary << QString("检测到 %1 个目标").arg(detections.size());
                    if (processing != BoxesOnly)
                    {
                        summary << QString("OpenCV %1（%2 个区域）")
                                       .arg(processingNames[processing])
                                       .arg(detections.size());
                    }
                }
                summary << QString("%1 ms（含模型加载）").arg(timer.elapsed());
                return {image, summary.join("  ·  "), {}};
            }
            catch (const std::exception& error)
            {
                return {{}, {}, QString::fromUtf8(error.what())};
            }
        }
    } // namespace

    class YoloImagePreview : public QWidget
    {
      public:
        explicit YoloImagePreview(QString placeholder) : placeholder_(std::move(placeholder))
        {
            setMinimumSize(120, 180);
        }

        void setImage(const QImage& image)
        {
            image_ = image;
            update();
        }

      protected:
        void paintEvent(QPaintEvent*) override
        {
            QPainter painter(this);
            painter.fillRect(rect(), QColor("#101c2c"));
            if (image_.isNull())
            {
                painter.setPen(QColor("#dce8f4"));
                painter.drawText(rect(), Qt::AlignCenter, placeholder_);
                return;
            }

            // 按当前视口直接绘制，折叠侧栏和调整窗口时都保持原图比例。
            const QSize fitted = image_.size().scaled(size(), Qt::KeepAspectRatio);
            const QPoint origin((width() - fitted.width()) / 2, (height() - fitted.height()) / 2);
            painter.setRenderHint(QPainter::SmoothPixmapTransform);
            painter.drawImage(QRect(origin, fitted), image_);
        }

      private:
        QString placeholder_;
        QImage image_;
    };

    YoloPanel::YoloPanel(QWidget* parent) : QWidget(parent)
    {
        setObjectName("yoloWorkspace");
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(12, 8, 12, 8);
        auto* toolbar = new QHBoxLayout;
        auto* settings = new QPushButton("隐藏参数", this);
        settings->setCheckable(true);
        settings->setChecked(true);
        toolbar->addWidget(settings);
        toolbar->addStretch();
        layout->addLayout(toolbar);

        auto* body = new QHBoxLayout;
        auto* sidebar = new QScrollArea(this);
        sidebar->setWidgetResizable(true);
        sidebar->setFrameShape(QFrame::NoFrame);
        sidebar->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        sidebar->setFixedWidth(290);
        controls_ = new QWidget(this);
        auto* form = new QFormLayout(controls_);
        form->setContentsMargins(4, 0, 8, 4);
        form->setRowWrapPolicy(QFormLayout::WrapAllRows);
        form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
        auto* exampleList = new QComboBox(controls_);
        exampleList->setObjectName("yoloExampleList");
        for (const auto& item : examples)
        {
            exampleList->addItem(item.title);
        }
        form->addRow("示例", exampleList);
        auto fileField = [&](const QString& title, const QString& filter, QLineEdit*& field)
        {
            auto* row = new QWidget(controls_);
            auto* line = new QHBoxLayout(row);
            line->setContentsMargins(0, 0, 0, 0);
            field = new QLineEdit(row);
            auto* browse = new QPushButton("浏览…", row);
            line->addWidget(field);
            line->addWidget(browse);
            form->addRow(title, row);
            connect(browse,
                &QPushButton::clicked,
                this,
                [this, edit = field, title, filter]
                {
                    const auto path =
                        QFileDialog::getOpenFileName(this, title, edit->text(), filter);
                    if (!path.isEmpty())
                    {
                        edit->setText(path);
                    }
                });
        };
        fileField("ONNX 模型", "ONNX (*.onnx)", model_);
        fileField("类别名称（可选）", "文本文件 (*.txt)", labels_);
        model_->setPlaceholderText("选择已导出的 YOLO ONNX 模型");
        labels_->setPlaceholderText("每行一个类别，第一行对应类别 0");
        format_ = new QComboBox(controls_);
        format_->addItems({"YOLO26 / YOLOv10 端到端检测",
            "YOLOv8 / YOLO11 检测",
            "YOLOv5 检测",
            "YOLO 分类（Top 5）"});
        form->addRow("输出格式", format_);
        processing_ = new QComboBox(controls_);
        processing_->setObjectName("yoloProcessing");
        for (const auto* name : processingNames)
        {
            processing_->addItem(name);
        }
        form->addRow("检测后处理", processing_);
        size_ = new QSpinBox(controls_);
        size_->setRange(32, 2048);
        size_->setSingleStep(32);
        size_->setValue(640);
        form->addRow("模型输入边长", size_);
        confidence_ = new QDoubleSpinBox(controls_);
        confidence_->setRange(.01, .99);
        confidence_->setValue(.25);
        form->addRow("置信度阈值", confidence_);
        overlap_ = new QDoubleSpinBox(controls_);
        overlap_->setRange(.01, .99);
        overlap_->setValue(.45);
        form->addRow("NMS IoU 阈值", overlap_);
        auto* buttons = new QGridLayout;
        auto* open = new QPushButton("打开图片…", controls_);
        auto* example = new QPushButton("加载示例", controls_);
        auto* execute = new QPushButton("开始推理", controls_);
        save_ = new QPushButton("保存结果…", controls_);
        save_->setEnabled(false);
        buttons->addWidget(example, 0, 0, 1, 2);
        buttons->addWidget(open, 1, 0);
        buttons->addWidget(execute, 1, 1);
        buttons->addWidget(save_, 2, 0, 1, 2);
        form->addRow(buttons);
        sidebar->setWidget(controls_);
        body->addWidget(sidebar);
        connect(settings,
            &QPushButton::toggled,
            this,
            [settings, sidebar](bool visible)
            {
                sidebar->setVisible(visible);
                settings->setText(visible ? "隐藏参数" : "显示参数");
            });

        before_ = new YoloImagePreview("请打开图片");
        after_ = new YoloImagePreview("等待推理");
        const auto addPreview = [body](const QString& title, YoloImagePreview* preview)
        {
            auto* pane = new QVBoxLayout;
            auto* caption = new QLabel(title);
            caption->setStyleSheet("font-weight:700;color:#38546e;");
            pane->addWidget(caption);
            pane->addWidget(preview, 1);
            body->addLayout(pane, 1);
        };
        addPreview("原始图像", before_);
        addPreview("推理结果", after_);
        layout->addLayout(body, 1);

        status_ = new QLabel("选择模型和图片后开始推理。", this);
        status_->setWordWrap(true);
        status_->setTextFormat(Qt::PlainText);
        layout->addWidget(status_);

        const auto updateFormat = [this](int index)
        {
            confidence_->setEnabled(index != Classification);
            overlap_->setEnabled(index == ClassScores || index == Objectness);
            processing_->setEnabled(index != Classification);
        };
        connect(format_, &QComboBox::currentIndexChanged, this, updateFormat);
        updateFormat(format_->currentIndex());
        connect(example,
            &QPushButton::clicked,
            this,
            [this, exampleList]
            {
                const auto& selected = examples[exampleList->currentIndex()];
                const QString path = exampleFolder(selected);
                if (path.isEmpty())
                {
                    status_->setText(QString("示例需要 models/yolo 下的 %1 和 %2。")
                            .arg(selected.model, selected.image));
                    return;
                }
                const QDir folder(path);
                const QImage image(folder.filePath(selected.image));
                if (image.isNull())
                {
                    status_->setText("无法读取示例图片。");
                    return;
                }
                model_->setText(folder.filePath(selected.model));
                labels_->setText(
                    folder.exists(selected.labels) ? folder.filePath(selected.labels) : QString{});
                format_->setCurrentIndex(selected.format);
                size_->setValue(selected.size);
                confidence_->setValue(.25);
                overlap_->setValue(.45);
                image_ = image;
                result_ = {};
                save_->setEnabled(false);
                status_->setText(QString("已加载%1，点击开始推理。").arg(selected.title));
                updateImages();
            });
        example->setObjectName("yoloExample");
        execute->setObjectName("yoloRun");
        save_->setObjectName("yoloSave");
        status_->setObjectName("yoloStatus");
        connect(open,
            &QPushButton::clicked,
            this,
            [this]
            {
                const auto path = QFileDialog::getOpenFileName(
                    this, "打开图片", {}, "图片 (*.png *.jpg *.jpeg *.bmp *.webp)");
                if (path.isEmpty())
                {
                    return;
                }
                const QImage image(path);
                if (image.isNull())
                {
                    status_->setText("无法读取图片。");
                    return;
                }
                image_ = image;
                result_ = {};
                save_->setEnabled(false);
                status_->setText(path);
                updateImages();
            });
        connect(execute, &QPushButton::clicked, this, &YoloPanel::run);
        connect(save_,
            &QPushButton::clicked,
            this,
            [this]
            {
                const auto path = QFileDialog::getSaveFileName(
                    this, "保存结果", "yolo-result.png", "PNG (*.png)");
                if (!path.isEmpty() && !result_.save(path, "PNG"))
                {
                    status_->setText("无法保存结果。");
                }
            });
    }

    YoloPanel::~YoloPanel()
    {
        if (watcher_)
        {
            watcher_->waitForFinished();
        }
    }

    bool YoloPanel::isBusy() const
    {
        return watcher_ != nullptr;
    }

    void YoloPanel::updateImages()
    {
        before_->setImage(image_);
        after_->setImage(result_);
    }

    void YoloPanel::run()
    {
        if (isBusy() || model_->text().trimmed().isEmpty() || image_.isNull())
        {
            status_->setText("请先选择 ONNX 模型和图片。");
            return;
        }
        watcher_ = new QFutureWatcher<YoloResult>(this);
        auto* watcher = watcher_;
        controls_->setEnabled(false);
        status_->setText("正在使用 CPU 推理…");
        connect(watcher,
            &QFutureWatcher<YoloResult>::finished,
            this,
            [this, watcher]
            {
                const auto output = watcher->result();
                watcher_ = nullptr;
                watcher->deleteLater();
                controls_->setEnabled(true);
                status_->setText(
                    output.error.isEmpty() ? output.summary : "推理失败：" + output.error);
                if (output.error.isEmpty())
                {
                    result_ = output.image;
                    save_->setEnabled(true);
                    updateImages();
                }
            });
        watcher->setFuture(QtConcurrent::run(infer,
            image_,
            model_->text().trimmed(),
            labels_->text().trimmed(),
            Format(format_->currentIndex()),
            size_->value(),
            float(confidence_->value()),
            float(overlap_->value()),
            Processing(processing_->currentIndex())));
    }
} // namespace demo
