#pragma once

#include <QMainWindow>

#include <vector>
#include <string>

#include "core/sketch_image.hpp"
#include "core/contour.hpp"
#include "core/contour_extraction.hpp"
#include "core/contour_simplification.hpp"
#include "core/mesh_generation.hpp"
#include "io/obj_export.hpp"

class MeshViewWidget;
class SketchCanvasWidget;
class QComboBox;
class QSpinBox;
class QDoubleSpinBox;
class QLabel;

/**
 * @brief Main Qt window hosting the sketch controls, 3D view, and experiments.
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void onLoadSketchImage();
    void onCanvasUpdated(const QImage& image);

    void onExtractContours();
    void onApplySimplification();
    void onGenerateMesh();
    void onExportMesh();

    void onRunExperiment1();
    void onRunExperiment2();
    void onRunExperiment3();

private:
    void buildUi();

    // Helpers
    void updateMeshView();
    void updateSketchFromImage(const QImage& image, const QString& label);
    static cv::Mat qimageToMat(const QImage& img);
    static void appendCsvRow(const std::string& path,
                             const std::vector<std::string>& header,
                             const std::vector<std::string>& row);
    const sketch3d::Contour2D* selectLongestContour() const;

    // Experiment implementations (mirror the previous ImGui-based logic).
    void runExperiment1();
    void runExperiment2();
    void runExperiment3();

private:
    // UI widgets
    MeshViewWidget* meshView_ = nullptr;
    SketchCanvasWidget* canvas_ = nullptr;
    QLabel* sketchPreviewLabel_ = nullptr;

    // Small summary labels that surface key metrics to the user.
    QLabel* contourMetricsLabel_ = nullptr;
    QLabel* simplMetricsLabel_ = nullptr;
    QLabel* meshMetricsLabel_ = nullptr;

    QComboBox* contourMethodCombo_ = nullptr;
    QSpinBox* blurSpin_ = nullptr;
    QDoubleSpinBox* cannyT1Spin_ = nullptr;
    QDoubleSpinBox* cannyT2Spin_ = nullptr;
    QSpinBox* adaptiveBlockSpin_ = nullptr;
    QDoubleSpinBox* adaptiveCSpin_ = nullptr;

    QComboBox* simplMethodCombo_ = nullptr;
    QDoubleSpinBox* simplEpsilonSpin_ = nullptr;
    QSpinBox* simplTargetSpin_ = nullptr;

    QDoubleSpinBox* extrudeHeightSpin_ = nullptr;
    QSpinBox* revolveSegmentsSpin_ = nullptr;

    QDoubleSpinBox* camDistanceSpin_ = nullptr;
    QDoubleSpinBox* camYawSpin_ = nullptr;
    QDoubleSpinBox* camPitchSpin_ = nullptr;

    // Application state (similar to the earlier AppState structure).
    sketch3d::SketchImage sketch_;
    std::vector<sketch3d::Contour2D> contours_;
    sketch3d::ContourExtractionConfig contourCfg_;
    sketch3d::ContourExtractionMetrics contourMetrics_;

    sketch3d::SimplificationConfig simplCfg_;
    sketch3d::SimplificationMetrics simplMetrics_;

    sketch3d::Mesh3D mesh_;
    sketch3d::ExtrusionConfig extrudeCfg_;
    sketch3d::RevolutionConfig revolveCfg_;
    sketch3d::MeshGenerationMetrics meshMetrics_;

    bool useExtrusion_ = true;

    std::string experimentDir_ = "../experiments";
};


