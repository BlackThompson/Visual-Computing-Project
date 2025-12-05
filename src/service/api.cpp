#include "service/api.hpp"

#include <filesystem>
#include <fstream>

#include <opencv2/imgcodecs.hpp>

namespace sketch3d::service
{

namespace
{

const sketch3d::Contour2D* selectLongestContour(
    const std::vector<sketch3d::Contour2D>& contours)
{
    if (contours.empty())
        return nullptr;

    const sketch3d::Contour2D* best = &contours.front();
    for (const auto& c : contours)
    {
        if (c.length > best->length)
            best = &c;
    }
    return best;
}

void appendCsvRow(const std::string& path,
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

} // namespace

bool loadSketchFromFile(const std::string& path, SketchImage& outSketch)
{
    cv::Mat img = cv::imread(path, cv::IMREAD_COLOR);
    if (img.empty())
    {
        outSketch = SketchImage{};
        return false;
    }

    PreprocessOptions opts;
    // For now we simply record that we converted to gray in the contour
    // extraction stage; this mirrors the behavior of the Qt UI which loaded
    // color images and converted them on demand.
    opts.convertedToGray = false;

    outSketch = SketchImage(img, path, /*fromCanvas=*/false, opts);
    return true;
}

ContourExtractionMetrics runContourExtraction(
    const PipelineConfig& config,
    std::vector<Contour2D>& outContours)
{
    SketchImage sketch;
    if (!loadSketchFromFile(config.imagePath, sketch))
    {
        outContours.clear();
        return ContourExtractionMetrics{};
    }

    return extractContours(sketch, config.contour, outContours);
}

SimplificationMetrics runSimplificationOnLongest(
    const PipelineConfig& config,
    std::vector<Contour2D>& contours)
{
    SimplificationMetrics metrics;

    if (contours.empty())
        return metrics;

    const Contour2D* base = selectLongestContour(contours);
    if (!base)
        return metrics;

    Contour2D simplified;
    metrics = simplifyContour(*base, config.simplification, simplified);

    for (auto& c : contours)
    {
        if (&c == base)
        {
            c = simplified;
            break;
        }
    }

    return metrics;
}

MeshGenerationMetrics runMeshGeneration(
    const PipelineConfig& config,
    const std::vector<Contour2D>& contours,
    Mesh3D& meshOut)
{
    MeshGenerationMetrics metrics;

    const Contour2D* base = selectLongestContour(contours);
    if (!base)
        return metrics;

    if (config.useExtrusion)
    {
        metrics = generateExtrudedMesh(*base, config.extrusion, meshOut);
    }
    else
    {
        metrics = generateRevolvedMesh(*base, config.revolution, meshOut);
    }

    return metrics;
}

void runExperiment1(const PipelineConfig& config)
{
    SketchImage sketch;
    if (!loadSketchFromFile(config.imagePath, sketch))
        return;

    std::filesystem::create_directories(config.experimentDir);
    const std::string path =
        config.experimentDir + "/experiment1_contour_methods.csv";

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

    ContourExtractionConfig cfg = config.contour;

    struct MethodInfo
    {
        ContourMethod method;
        const char* name;
    };

    MethodInfo methods[] = {
        {ContourMethod::Canny, "canny"},
        {ContourMethod::OtsuThreshold, "otsu"},
        {ContourMethod::AdaptiveThreshold, "adaptive"}};

    for (const auto& m : methods)
    {
        cfg.method = m.method;
        std::vector<Contour2D> tmpContours;
        auto metrics = extractContours(sketch, cfg, tmpContours);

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

void runExperiment2(const PipelineConfig& config)
{
    SketchImage sketch;
    if (!loadSketchFromFile(config.imagePath, sketch))
        return;

    std::filesystem::create_directories(config.experimentDir);
    const std::string path =
        config.experimentDir + "/experiment2_simplification.csv";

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

    std::vector<Contour2D> contours;
    auto contourMetrics = extractContours(sketch, config.contour, contours);
    (void)contourMetrics;

    const Contour2D* base = selectLongestContour(contours);
    if (!base)
        return;

    SimplificationConfig cfg = config.simplification;

    struct Level
    {
        const char* name;
        float epsilon;
        int targetPts;
        SimplificationMethod method;
    };

    // Keep the original Douglas–Peucker sweep, and add one Uniform resample
    // configuration for direct comparison at a medium complexity.
    Level levels[] = {
        {"none", 0.0f, 0, SimplificationMethod::None},
        {"douglas_low", 1.0f, 128, SimplificationMethod::DouglasPeucker},
        {"douglas_medium", 3.0f, 64, SimplificationMethod::DouglasPeucker},
        {"douglas_high", 6.0f, 32, SimplificationMethod::DouglasPeucker},
        {"uniform_64", 0.0f, 64, SimplificationMethod::UniformResample}};

    for (const auto& lvl : levels)
    {
        SimplificationMetrics simpMetrics;
        Contour2D simplified;

        cfg.method = lvl.method;
        cfg.epsilon = lvl.epsilon;
        cfg.targetPointCount = lvl.targetPts;

        simpMetrics = simplifyContour(*base, cfg, simplified);

        Mesh3D mesh;
        MeshGenerationMetrics meshMetrics;
        if (config.useExtrusion)
        {
            meshMetrics = generateExtrudedMesh(
                simplified, config.extrusion, mesh);
        }
        else
        {
            meshMetrics = generateRevolvedMesh(
                simplified, config.revolution, mesh);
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

void runExperiment3(const PipelineConfig& config)
{
    SketchImage sketch;
    if (!loadSketchFromFile(config.imagePath, sketch))
        return;

    std::filesystem::create_directories(config.experimentDir);
    const std::string path =
        config.experimentDir + "/experiment3_3d_methods.csv";

    const std::vector<std::string> header = {
        "method",
        "vertices",
        "triangles",
        "build_time_ms"};

    std::vector<Contour2D> contours;
    auto contourMetrics = extractContours(sketch, config.contour, contours);
    (void)contourMetrics;

    const Contour2D* base = selectLongestContour(contours);
    if (!base)
        return;

    Contour2D simplified;
    auto simplMetrics = simplifyContour(*base, config.simplification, simplified);
    (void)simplMetrics;

    {
        Mesh3D mesh;
        auto m = generateExtrudedMesh(
            simplified, config.extrusion, mesh);

        std::vector<std::string> row;
        row.emplace_back("extrusion");
        row.emplace_back(std::to_string(m.stats.vertexCount));
        row.emplace_back(std::to_string(m.stats.triangleCount));
        row.emplace_back(std::to_string(m.buildTimeMs));
        appendCsvRow(path, header, row);
    }

    {
        Mesh3D mesh;
        auto m = generateRevolvedMesh(
            simplified, config.revolution, mesh);

        std::vector<std::string> row;
        row.emplace_back("revolution");
        row.emplace_back(std::to_string(m.stats.vertexCount));
        row.emplace_back(std::to_string(m.stats.triangleCount));
        row.emplace_back(std::to_string(m.buildTimeMs));
        appendCsvRow(path, header, row);
    }
}

} // namespace sketch3d::service



