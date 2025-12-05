#include "ui/main_window.hpp"

#include "ui/mesh_view_widget.hpp"
#include "ui/sketch_canvas_widget.hpp"

#include <QWidget>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QPushButton>
#include <QFileDialog>
#include <QComboBox>
#include <QMessageBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QImage>
#include <QPixmap>

#include <opencv2/imgcodecs.hpp>

#include <filesystem>
#include <fstream>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    contourCfg_.method = sketch3d::ContourMethod::Canny;
    contourCfg_.blurKernelSize = 5;
    contourCfg_.cannyThreshold1 = 50.0;
    contourCfg_.cannyThreshold2 = 150.0;
    contourCfg_.adaptiveBlockSize = 11;
    contourCfg_.adaptiveC = 2.0;

    simplCfg_.method = sketch3d::SimplificationMethod::DouglasPeucker;
    simplCfg_.epsilon = 2.0f;
    simplCfg_.targetPointCount = 64;

    extrudeCfg_.height = 1.0f;
    revolveCfg_.radialSegments = 64;

    buildUi();
}

void MainWindow::buildUi()
{
    QWidget* central = new QWidget(this);
    QHBoxLayout* rootLayout = new QHBoxLayout(central);

    // Give the main layout some breathing room and prioritize the 3D view.
    rootLayout->setContentsMargins(12, 12, 12, 12);
    rootLayout->setSpacing(12);

    // Left: controls (sketch, contours, mesh, experiments)
    QWidget* leftPanel = new QWidget(central);
    QVBoxLayout* leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(0, 0, 8, 0);
    leftLayout->setSpacing(10);
    leftPanel->setMinimumWidth(360);
    leftPanel->setMaximumWidth(480);

    // Sketch group
    QGroupBox* sketchGroup = new QGroupBox(tr("Sketch Input"), leftPanel);
    QVBoxLayout* sketchLayout = new QVBoxLayout(sketchGroup);

    QPushButton* loadBtn = new QPushButton(tr("Load sketch image..."), sketchGroup);
    loadBtn->setToolTip(tr("Open a 2D image file from disk to use as the current sketch."));
    connect(loadBtn, &QPushButton::clicked, this, &MainWindow::onLoadSketchImage);
    sketchLayout->addWidget(loadBtn);

    // Put preview and canvas side by side so they do not overlap when resized.
    QHBoxLayout* sketchRow = new QHBoxLayout();

    QWidget* previewPanel = new QWidget(sketchGroup);
    QVBoxLayout* previewLayout = new QVBoxLayout(previewPanel);
    previewLayout->addWidget(new QLabel(tr("Loaded sketch"), previewPanel));
    sketchPreviewLabel_ = new QLabel(previewPanel);
    sketchPreviewLabel_->setFixedSize(256, 256);
    sketchPreviewLabel_->setFrameShape(QFrame::Box);
    sketchPreviewLabel_->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    previewLayout->addWidget(sketchPreviewLabel_);

    QWidget* canvasPanel = new QWidget(sketchGroup);
    QVBoxLayout* canvasLayout = new QVBoxLayout(canvasPanel);
    canvasLayout->addWidget(new QLabel(tr("Drawing canvas"), canvasPanel));
    canvas_ = new SketchCanvasWidget(canvasPanel);
    canvas_->setMinimumSize(256, 256);
    canvas_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    connect(canvas_, &SketchCanvasWidget::sketchUpdated,
            this, &MainWindow::onCanvasUpdated);
    canvasLayout->addWidget(canvas_);

    sketchRow->addWidget(previewPanel);
    sketchRow->addWidget(canvasPanel, 1);
    sketchLayout->addLayout(sketchRow);

    QPushButton* clearCanvasBtn = new QPushButton(tr("Clear canvas"), sketchGroup);
    clearCanvasBtn->setToolTip(tr("Erase the drawing canvas and start a new sketch."));
    connect(clearCanvasBtn, &QPushButton::clicked, canvas_, &SketchCanvasWidget::clear);
    sketchLayout->addWidget(clearCanvasBtn);

    leftLayout->addWidget(sketchGroup);

    // Contour group
    QGroupBox* contourGroup = new QGroupBox(tr("Contour Extraction"), leftPanel);
    QFormLayout* contourForm = new QFormLayout(contourGroup);

    contourMethodCombo_ = new QComboBox(contourGroup);
    contourMethodCombo_->addItem(tr("Canny"));
    contourMethodCombo_->addItem(tr("Otsu"));
    contourMethodCombo_->addItem(tr("Adaptive"));
    contourMethodCombo_->setToolTip(tr("Edge / thresholding method used before contour extraction."));
    contourForm->addRow(tr("Method"), contourMethodCombo_);

    blurSpin_ = new QSpinBox(contourGroup);
    blurSpin_->setRange(0, 31);
    blurSpin_->setValue(contourCfg_.blurKernelSize);
    blurSpin_->setToolTip(tr("Size of the Gaussian blur kernel (odd values, 0 disables blur)."));
    contourForm->addRow(tr("Blur kernel"), blurSpin_);

    cannyT1Spin_ = new QDoubleSpinBox(contourGroup);
    cannyT1Spin_->setRange(0.0, 500.0);
    cannyT1Spin_->setValue(contourCfg_.cannyThreshold1);
    cannyT1Spin_->setToolTip(tr("Lower Canny edge threshold (used only by the Canny method)."));
    contourForm->addRow(tr("Canny T1"), cannyT1Spin_);

    cannyT2Spin_ = new QDoubleSpinBox(contourGroup);
    cannyT2Spin_->setRange(0.0, 500.0);
    cannyT2Spin_->setValue(contourCfg_.cannyThreshold2);
    cannyT2Spin_->setToolTip(tr("Upper Canny edge threshold (used only by the Canny method)."));
    contourForm->addRow(tr("Canny T2"), cannyT2Spin_);

    adaptiveBlockSpin_ = new QSpinBox(contourGroup);
    adaptiveBlockSpin_->setRange(3, 31);
    adaptiveBlockSpin_->setValue(contourCfg_.adaptiveBlockSize);
    adaptiveBlockSpin_->setToolTip(tr("Neighbourhood size (pixels) used by adaptive thresholding."));
    contourForm->addRow(tr("Adaptive block"), adaptiveBlockSpin_);

    adaptiveCSpin_ = new QDoubleSpinBox(contourGroup);
    adaptiveCSpin_->setRange(-20.0, 20.0);
    adaptiveCSpin_->setValue(contourCfg_.adaptiveC);
    adaptiveCSpin_->setToolTip(tr("Offset subtracted from the local mean in adaptive thresholding."));
    contourForm->addRow(tr("Adaptive C"), adaptiveCSpin_);

    QPushButton* extractBtn = new QPushButton(tr("Extract contours"), contourGroup);
    extractBtn->setToolTip(tr("Run the selected method on the current sketch and compute contours."));
    connect(extractBtn, &QPushButton::clicked, this, &MainWindow::onExtractContours);
    contourForm->addRow(extractBtn);

    contourMetricsLabel_ = new QLabel(tr("No contours extracted yet."), contourGroup);
    contourMetricsLabel_->setObjectName("MetricsLabel");
    contourMetricsLabel_->setWordWrap(true);
    contourForm->addRow(contourMetricsLabel_);

    leftLayout->addWidget(contourGroup);

    // Simplification group
    QGroupBox* simplGroup = new QGroupBox(tr("Contour Simplification"), leftPanel);
    QFormLayout* simplForm = new QFormLayout(simplGroup);

    simplMethodCombo_ = new QComboBox(simplGroup);
    simplMethodCombo_->addItem(tr("None"));
    simplMethodCombo_->addItem(tr("Douglas-Peucker"));
    simplMethodCombo_->addItem(tr("Uniform resample"));
    simplMethodCombo_->setToolTip(tr("Choose how to reduce the number of points in the contour."));
    simplForm->addRow(tr("Method"), simplMethodCombo_);

    simplEpsilonSpin_ = new QDoubleSpinBox(simplGroup);
    simplEpsilonSpin_->setRange(0.0, 20.0);
    simplEpsilonSpin_->setValue(simplCfg_.epsilon);
    simplEpsilonSpin_->setToolTip(tr("Douglas–Peucker epsilon (pixels). Higher values simplify more aggressively."));
    simplForm->addRow(tr("Epsilon"), simplEpsilonSpin_);

    simplTargetSpin_ = new QSpinBox(simplGroup);
    simplTargetSpin_->setRange(4, 512);
    simplTargetSpin_->setValue(simplCfg_.targetPointCount);
    simplTargetSpin_->setToolTip(tr("Target number of points for uniform resampling."));
    simplForm->addRow(tr("Target points"), simplTargetSpin_);

    QPushButton* simplBtn = new QPushButton(tr("Apply simplification"), simplGroup);
    simplBtn->setToolTip(tr("Simplify the longest contour using the chosen method and parameters."));
    connect(simplBtn, &QPushButton::clicked, this, &MainWindow::onApplySimplification);
    simplForm->addRow(simplBtn);

    simplMetricsLabel_ = new QLabel(tr("No simplification applied yet."), simplGroup);
    simplMetricsLabel_->setObjectName("MetricsLabel");
    simplMetricsLabel_->setWordWrap(true);
    simplForm->addRow(simplMetricsLabel_);

    leftLayout->addWidget(simplGroup);

    // 3D generation and experiments group
    QGroupBox* meshGroup = new QGroupBox(tr("3D Generation & Experiments"), leftPanel);
    QFormLayout* meshForm = new QFormLayout(meshGroup);

    // Simple combo to switch between extrusion and revolution.
    QComboBox* methodCombo = new QComboBox(meshGroup);
    methodCombo->addItem(tr("Extrusion"));
    methodCombo->addItem(tr("Revolution"));
    methodCombo->setToolTip(tr("Pick the 3D generation method used to build the mesh."));
    connect(methodCombo,
            QOverload<int>::of(&QComboBox::currentIndexChanged),
            [this](int idx) {
                useExtrusion_ = (idx == 0);
            });
    meshForm->addRow(tr("3D method"), methodCombo);

    extrudeHeightSpin_ = new QDoubleSpinBox(meshGroup);
    extrudeHeightSpin_->setRange(0.1, 5.0);
    extrudeHeightSpin_->setValue(extrudeCfg_.height);
    extrudeHeightSpin_->setToolTip(tr("Depth of the extrusion along +Z."));
    meshForm->addRow(tr("Extrusion height"), extrudeHeightSpin_);

    revolveSegmentsSpin_ = new QSpinBox(meshGroup);
    revolveSegmentsSpin_->setRange(8, 256);
    revolveSegmentsSpin_->setValue(revolveCfg_.radialSegments);
    revolveSegmentsSpin_->setToolTip(tr("Number of segments around the revolution axis."));
    meshForm->addRow(tr("Revolution segments"), revolveSegmentsSpin_);

    QPushButton* genBtn = new QPushButton(tr("Generate 3D mesh"), meshGroup);
    genBtn->setToolTip(tr("Build the 3D mesh from the current (optionally simplified) contour."));
    connect(genBtn, &QPushButton::clicked, this, &MainWindow::onGenerateMesh);
    meshForm->addRow(genBtn);

    QPushButton* exportBtn = new QPushButton(tr("Export mesh as OBJ"), meshGroup);
    exportBtn->setToolTip(tr("Save the current mesh to a Wavefront OBJ file on disk."));
    connect(exportBtn, &QPushButton::clicked, this, &MainWindow::onExportMesh);
    meshForm->addRow(exportBtn);

    QLabel* expSectionLabel = new QLabel(tr("Experiments"), meshGroup);
    expSectionLabel->setObjectName("SectionLabel");
    meshForm->addRow(expSectionLabel);

    QPushButton* exp1Btn = new QPushButton(tr("Run Experiment 1 (contour methods)"), meshGroup);
    exp1Btn->setToolTip(tr("Compare all contour extraction methods and log results to CSV."));
    connect(exp1Btn, &QPushButton::clicked, this, &MainWindow::onRunExperiment1);
    meshForm->addRow(exp1Btn);

    QPushButton* exp2Btn = new QPushButton(tr("Run Experiment 2 (simplification vs quality)"), meshGroup);
    exp2Btn->setToolTip(tr("Vary simplification strength and measure its effect on mesh quality."));
    connect(exp2Btn, &QPushButton::clicked, this, &MainWindow::onRunExperiment2);
    meshForm->addRow(exp2Btn);

    QPushButton* exp3Btn = new QPushButton(tr("Run Experiment 3 (3D methods)"), meshGroup);
    exp3Btn->setToolTip(tr("Compare extrusion and revolution meshes for the same contour."));
    connect(exp3Btn, &QPushButton::clicked, this, &MainWindow::onRunExperiment3);
    meshForm->addRow(exp3Btn);

    // Camera parameters
    camDistanceSpin_ = new QDoubleSpinBox(meshGroup);
    camDistanceSpin_->setRange(1.0, 10.0);
    camDistanceSpin_->setValue(3.0);
    camDistanceSpin_->setToolTip(tr("Distance of the orbit camera from the mesh center."));
    meshForm->addRow(tr("Camera distance"), camDistanceSpin_);

    camYawSpin_ = new QDoubleSpinBox(meshGroup);
    camYawSpin_->setRange(-3.14, 3.14);
    camYawSpin_->setValue(0.0);
    camYawSpin_->setToolTip(tr("Horizontal rotation (radians) of the orbit camera."));
    meshForm->addRow(tr("Camera yaw"), camYawSpin_);

    camPitchSpin_ = new QDoubleSpinBox(meshGroup);
    camPitchSpin_->setRange(-1.5, 1.5);
    camPitchSpin_->setValue(0.3);
    camPitchSpin_->setToolTip(tr("Vertical rotation (radians) of the orbit camera."));
    meshForm->addRow(tr("Camera pitch"), camPitchSpin_);

    meshMetricsLabel_ = new QLabel(tr("No 3D mesh generated yet."), meshGroup);
    meshMetricsLabel_->setObjectName("MetricsLabel");
    meshMetricsLabel_->setWordWrap(true);
    meshForm->addRow(meshMetricsLabel_);

    leftLayout->addWidget(meshGroup);
    leftLayout->addStretch(1);

    // Right: 3D view
    meshView_ = new MeshViewWidget(central);

    rootLayout->addWidget(leftPanel);
    rootLayout->addWidget(meshView_, 1);

    rootLayout->setStretch(0, 0);
    rootLayout->setStretch(1, 1);

    setCentralWidget(central);
}

void MainWindow::onLoadSketchImage()
{
    const QString filename = QFileDialog::getOpenFileName(
        this, tr("Open sketch image"), QString(), tr("Images (*.png *.jpg *.jpeg *.bmp)"));
    if (filename.isEmpty())
        return;

    QImage img;
    if (!img.load(filename))
        return;

    updateSketchFromImage(img, filename);
}

void MainWindow::onCanvasUpdated(const QImage& image)
{
    updateSketchFromImage(image, QStringLiteral("canvas"));
}

void MainWindow::updateSketchFromImage(const QImage& image, const QString& label)
{
    // Update preview with a scaled version of the image.
    if (sketchPreviewLabel_)
    {
        sketchPreviewLabel_->setPixmap(
            QPixmap::fromImage(image).scaled(sketchPreviewLabel_->size(),
                                             Qt::KeepAspectRatio,
                                             Qt::SmoothTransformation));
    }

    cv::Mat mat = qimageToMat(image);
    sketch3d::PreprocessOptions opts;
    sketch_ = sketch3d::SketchImage(mat, label.toStdString(), label == "canvas", opts);
}

void MainWindow::onExtractContours()
{
    if (!sketch_.isValid())
    {
        QMessageBox::warning(this,
                             tr("No sketch available"),
                             tr("Please load an image or draw on the canvas before extracting contours."));
        return;
    }

    // Update config from UI.
    int methodIdx = contourMethodCombo_->currentIndex();
    if (methodIdx == 0)
        contourCfg_.method = sketch3d::ContourMethod::Canny;
    else if (methodIdx == 1)
        contourCfg_.method = sketch3d::ContourMethod::OtsuThreshold;
    else
        contourCfg_.method = sketch3d::ContourMethod::AdaptiveThreshold;

    contourCfg_.blurKernelSize = blurSpin_->value();
    contourCfg_.cannyThreshold1 = cannyT1Spin_->value();
    contourCfg_.cannyThreshold2 = cannyT2Spin_->value();
    contourCfg_.adaptiveBlockSize = adaptiveBlockSpin_->value();
    contourCfg_.adaptiveC = adaptiveCSpin_->value();

    contourMetrics_ = sketch3d::extractContours(sketch_, contourCfg_, contours_);

    if (contourMetricsLabel_)
    {
        contourMetricsLabel_->setText(
            tr("Contours: %1 | Avg length: %2 px | Time: %3 ms")
                .arg(contourMetrics_.contourCount)
                .arg(QString::number(contourMetrics_.averageLength, 'f', 1))
                .arg(QString::number(contourMetrics_.processingTimeMs, 'f', 2)));
    }
}

void MainWindow::onApplySimplification()
{
    if (contours_.empty())
    {
        QMessageBox::warning(this,
                             tr("No contours available"),
                             tr("Extract contours first, then apply simplification."));
        return;
    }

    int idx = simplMethodCombo_->currentIndex();
    if (idx == 0)
        simplCfg_.method = sketch3d::SimplificationMethod::None;
    else if (idx == 1)
        simplCfg_.method = sketch3d::SimplificationMethod::DouglasPeucker;
    else
        simplCfg_.method = sketch3d::SimplificationMethod::UniformResample;

    simplCfg_.epsilon = static_cast<float>(simplEpsilonSpin_->value());
    simplCfg_.targetPointCount = simplTargetSpin_->value();

    const sketch3d::Contour2D* base = selectLongestContour();
    if (!base)
        return;

    sketch3d::Contour2D simplified;
    simplMetrics_ = sketch3d::simplifyContour(*base, simplCfg_, simplified);

    if (simplMetricsLabel_)
    {
        simplMetricsLabel_->setText(
            tr("Original points: %1 | Simplified: %2 | Reduction: %3 | MSE: %4")
                .arg(simplMetrics_.originalPointCount)
                .arg(simplMetrics_.simplifiedPointCount)
                .arg(QString::number(simplMetrics_.reductionRatio, 'f', 2))
                .arg(QString::number(simplMetrics_.meanSquaredError, 'g', 3)));
    }

    // Replace the longest contour with the simplified one.
    for (auto& c : contours_)
    {
        if (&c == base)
        {
            c = simplified;
            break;
        }
    }
}

void MainWindow::onGenerateMesh()
{
    if (contours_.empty())
    {
        QMessageBox::warning(this,
                             tr("No contours available"),
                             tr("Extract (and optionally simplify) contours before generating a 3D mesh."));
        return;
    }

    extrudeCfg_.height = static_cast<float>(extrudeHeightSpin_->value());
    revolveCfg_.radialSegments = revolveSegmentsSpin_->value();

    const sketch3d::Contour2D* base = selectLongestContour();
    if (!base)
        return;

    if (useExtrusion_)
    {
        meshMetrics_ = sketch3d::generateExtrudedMesh(*base, extrudeCfg_, mesh_);
    }
    else
    {
        meshMetrics_ = sketch3d::generateRevolvedMesh(*base, revolveCfg_, mesh_);
    }

    if (meshMetricsLabel_)
    {
        meshMetricsLabel_->setText(
            tr("Vertices: %1 | Triangles: %2 | Build time: %3 ms")
                .arg(meshMetrics_.stats.vertexCount)
                .arg(meshMetrics_.stats.triangleCount)
                .arg(QString::number(meshMetrics_.buildTimeMs, 'f', 2)));
    }

    updateMeshView();
}

void MainWindow::onExportMesh()
{
    if (mesh_.empty())
    {
        QMessageBox::warning(this,
                             tr("No mesh to export"),
                             tr("Generate a 3D mesh before exporting it as an OBJ file."));
        return;
    }

    const QString filename = QFileDialog::getSaveFileName(
        this, tr("Export mesh as OBJ"), QStringLiteral("mesh.obj"),
        tr("Wavefront OBJ (*.obj)"));
    if (filename.isEmpty())
        return;

    sketch3d::exportMeshToObj(mesh_, filename.toStdString());
}

void MainWindow::onRunExperiment1()
{
    runExperiment1();
}

void MainWindow::onRunExperiment2()
{
    runExperiment2();
}

void MainWindow::onRunExperiment3()
{
    runExperiment3();
}

void MainWindow::updateMeshView()
{
    if (!meshView_)
        return;

    const float distance = static_cast<float>(camDistanceSpin_->value());
    const float yaw = static_cast<float>(camYawSpin_->value());
    const float pitch = static_cast<float>(camPitchSpin_->value());

    meshView_->setMesh(mesh_);
    meshView_->setCameraParameters(distance, yaw, pitch);
}

cv::Mat MainWindow::qimageToMat(const QImage& img)
{
    QImage tmp = img.convertToFormat(QImage::Format_BGR888);
    cv::Mat mat(tmp.height(), tmp.width(), CV_8UC3,
                const_cast<uchar*>(tmp.bits()),
                static_cast<size_t>(tmp.bytesPerLine()));
    return mat.clone();
}

void MainWindow::appendCsvRow(const std::string& path,
                              const std::vector<std::string>& header,
                              const std::vector<std::string>& row)
{
    const bool writeHeader = !std::ifstream(path).good();
    std::ofstream out(path, std::ios::app);
    if (!out)
        return;

    if (writeHeader)
    {
        for (std::size_t i = 0; i < header.size(); ++i)
        {
            out << header[i];
            if (i + 1 < header.size())
                out << ",";
        }
        out << "\n";
    }

    for (std::size_t i = 0; i < row.size(); ++i)
    {
        out << row[i];
        if (i + 1 < row.size())
            out << ",";
    }
    out << "\n";
}

const sketch3d::Contour2D* MainWindow::selectLongestContour() const
{
    if (contours_.empty())
        return nullptr;

    const sketch3d::Contour2D* best = &contours_.front();
    for (const auto& c : contours_)
    {
        if (c.length > best->length)
            best = &c;
    }
    return best;
}

// Experiment implementations (ported from the previous ImGui-based code).

void MainWindow::runExperiment1()
{
    if (!sketch_.isValid())
    {
        QMessageBox::warning(this,
                             tr("No sketch available"),
                             tr("Please load an image or draw on the canvas before running Experiment 1."));
        return;
    }

    std::filesystem::create_directories(experimentDir_);
    const std::string path = experimentDir_ + "/experiment1_contour_methods.csv";

    const std::vector<std::string> header = {
        "method",
        "contour_count",
        "avg_length",
        "time_ms",
        "blur_kernel",
        "canny_t1",
        "canny_t2",
        "adaptive_block",
        "adaptive_c"};

    sketch3d::ContourExtractionConfig cfg = contourCfg_;

    struct MethodInfo
    {
        sketch3d::ContourMethod method;
        const char* name;
    };

    MethodInfo methods[] = {
        {sketch3d::ContourMethod::Canny, "canny"},
        {sketch3d::ContourMethod::OtsuThreshold, "otsu"},
        {sketch3d::ContourMethod::AdaptiveThreshold, "adaptive"}};

    for (const auto& m : methods)
    {
        cfg.method = m.method;
        std::vector<sketch3d::Contour2D> tmpContours;
        auto metrics = sketch3d::extractContours(sketch_, cfg, tmpContours);

        std::vector<std::string> row;
        row.emplace_back(m.name);
        row.emplace_back(std::to_string(metrics.contourCount));
        row.emplace_back(std::to_string(metrics.averageLength));
        row.emplace_back(std::to_string(metrics.processingTimeMs));
        row.emplace_back(std::to_string(cfg.blurKernelSize));
        row.emplace_back(std::to_string(cfg.cannyThreshold1));
        row.emplace_back(std::to_string(cfg.cannyThreshold2));
        row.emplace_back(std::to_string(cfg.adaptiveBlockSize));
        row.emplace_back(std::to_string(cfg.adaptiveC));

        appendCsvRow(path, header, row);
    }
}

void MainWindow::runExperiment2()
{
    if (!sketch_.isValid())
    {
        QMessageBox::warning(this,
                             tr("No sketch available"),
                             tr("Please load an image or draw on the canvas before running Experiment 2."));
        return;
    }

    std::filesystem::create_directories(experimentDir_);
    const std::string path = experimentDir_ + "/experiment2_simplification.csv";

    const std::vector<std::string> header = {
        "method",
        "epsilon",
        "target_points",
        "orig_points",
        "simp_points",
        "reduction_ratio",
        "mse",
        "vertices",
        "triangles"};

    // Ensure we have contours using the current extraction config.
    contourMetrics_ = sketch3d::extractContours(sketch_, contourCfg_, contours_);
    const sketch3d::Contour2D* base = selectLongestContour();
    if (!base)
        return;

    sketch3d::SimplificationConfig cfg = simplCfg_;

    struct Level
    {
        const char* name;
        float epsilon;
        int targetPts;
        sketch3d::SimplificationMethod method;
    };

    // Same presets as the HTTP service experiment implementation, including
    // a Uniform resample level for direct comparison.
    Level levels[] = {
        {"none", 0.0f, 0, sketch3d::SimplificationMethod::None},
        {"douglas_low", 1.0f, 128, sketch3d::SimplificationMethod::DouglasPeucker},
        {"douglas_medium", 3.0f, 64, sketch3d::SimplificationMethod::DouglasPeucker},
        {"douglas_high", 6.0f, 32, sketch3d::SimplificationMethod::DouglasPeucker},
        {"uniform_64", 0.0f, 64, sketch3d::SimplificationMethod::UniformResample}};

    for (const auto& lvl : levels)
    {
        sketch3d::SimplificationMetrics simpMetrics;
        sketch3d::Contour2D simplified;

        cfg.method = lvl.method;
        cfg.epsilon = lvl.epsilon;
        cfg.targetPointCount = lvl.targetPts;

        simpMetrics = sketch3d::simplifyContour(*base, cfg, simplified);

        // Generate mesh using the currently selected 3D method.
        sketch3d::Mesh3D mesh;
        sketch3d::MeshGenerationMetrics meshMetrics;
        if (useExtrusion_)
        {
            meshMetrics = sketch3d::generateExtrudedMesh(
                simplified, extrudeCfg_, mesh);
        }
        else
        {
            meshMetrics = sketch3d::generateRevolvedMesh(
                simplified, revolveCfg_, mesh);
        }

        std::vector<std::string> row;
        row.emplace_back(lvl.name);
        row.emplace_back(std::to_string(cfg.epsilon));
        row.emplace_back(std::to_string(cfg.targetPointCount));
        row.emplace_back(std::to_string(simpMetrics.originalPointCount));
        row.emplace_back(std::to_string(simpMetrics.simplifiedPointCount));
        row.emplace_back(std::to_string(simpMetrics.reductionRatio));
        row.emplace_back(std::to_string(simpMetrics.meanSquaredError));
        row.emplace_back(std::to_string(meshMetrics.stats.vertexCount));
        row.emplace_back(std::to_string(meshMetrics.stats.triangleCount));

        appendCsvRow(path, header, row);
    }
}

void MainWindow::runExperiment3()
{
    if (!sketch_.isValid())
    {
        QMessageBox::warning(this,
                             tr("No sketch available"),
                             tr("Please load an image or draw on the canvas before running Experiment 3."));
        return;
    }

    std::filesystem::create_directories(experimentDir_);
    const std::string path = experimentDir_ + "/experiment3_3d_methods.csv";

    const std::vector<std::string> header = {
        "method",
        "vertices",
        "triangles",
        "build_time_ms"};

    // Use the current contour and simplification configuration.
    contourMetrics_ = sketch3d::extractContours(sketch_, contourCfg_, contours_);
    const sketch3d::Contour2D* base = selectLongestContour();
    if (!base)
        return;

    sketch3d::Contour2D simplified;
    simplMetrics_ = sketch3d::simplifyContour(*base, simplCfg_, simplified);

    {
        sketch3d::Mesh3D mesh;
        auto m = sketch3d::generateExtrudedMesh(
            simplified, extrudeCfg_, mesh);

        std::vector<std::string> row;
        row.emplace_back("extrusion");
        row.emplace_back(std::to_string(m.stats.vertexCount));
        row.emplace_back(std::to_string(m.stats.triangleCount));
        row.emplace_back(std::to_string(m.buildTimeMs));
        appendCsvRow(path, header, row);
    }

    {
        sketch3d::Mesh3D mesh;
        auto m = sketch3d::generateRevolvedMesh(
            simplified, revolveCfg_, mesh);

        std::vector<std::string> row;
        row.emplace_back("revolution");
        row.emplace_back(std::to_string(m.stats.vertexCount));
        row.emplace_back(std::to_string(m.stats.triangleCount));
        row.emplace_back(std::to_string(m.buildTimeMs));
        appendCsvRow(path, header, row);
    }
}


