#pragma once

#include <string>
#include <vector>

#include <opencv2/core.hpp>

#include "core/sketch_image.hpp"
#include "core/contour.hpp"
#include "core/contour_extraction.hpp"
#include "core/contour_simplification.hpp"
#include "core/mesh_generation.hpp"
#include "core/mesh.hpp"

namespace sketch3d::service
{

/**
 * @brief High-level configuration for a full sketch → contour → mesh pipeline.
 *
 * This mirrors the state that was previously stored inside MainWindow, but is
 * expressed as a plain struct so that it can be populated from HTTP requests
 * or other frontends.
 */
struct PipelineConfig
{
    /// Path to the sketch image on disk (PNG / JPG / BMP, etc.).
    std::string imagePath;

    /// Contour extraction parameters.
    ContourExtractionConfig contour;

    /// Simplification parameters.
    SimplificationConfig simplification;

    /// Extrusion and revolution parameters.
    ExtrusionConfig extrusion;
    RevolutionConfig revolution;

    /// If true, generate an extruded mesh; otherwise, generate a revolved mesh.
    bool useExtrusion = true;

    /// Directory used to store experiment CSV files (relative or absolute).
    /// By default this mirrors the Qt GUI behavior, which writes CSV files
    /// to ../experiments relative to the build/ directory.
    std::string experimentDir = "../experiments";
};

/**
 * @brief Load a sketch image from disk into a SketchImage wrapper.
 *
 * This replaces the Qt-based image loading that previously lived in
 * MainWindow::updateSketchFromImage.
 *
 * @return true on success, false if the image could not be loaded.
 */
bool loadSketchFromFile(const std::string& path, SketchImage& outSketch);

/**
 * @brief Run contour extraction on the sketch specified by the pipeline config.
 *
 * The function loads the sketch image from disk, applies the given contour
 * extraction configuration, and fills the outContours vector.
 */
ContourExtractionMetrics runContourExtraction(
    const PipelineConfig& config,
    std::vector<Contour2D>& outContours);

/**
 * @brief Simplify the longest contour from the provided set.
 *
 * The function modifies the vector so that the longest contour is replaced
 * with its simplified counterpart while preserving other contours.
 */
SimplificationMetrics runSimplificationOnLongest(
    const PipelineConfig& config,
    std::vector<Contour2D>& contours);

/**
 * @brief Generate a 3D mesh from the longest contour using the pipeline config.
 *
 * This function assumes that contours were already extracted (and optionally
 * simplified) and will read the longest one to build either an extruded or
 * revolved mesh.
 */
MeshGenerationMetrics runMeshGeneration(
    const PipelineConfig& config,
    const std::vector<Contour2D>& contours,
    Mesh3D& meshOut);

/**
 * @brief Run Experiment 1 (contour extraction methods) on the given image.
 *
 * The behavior mirrors MainWindow::runExperiment1, but is independent of
 * any GUI state. CSV files are written under config.experimentDir.
 */
void runExperiment1(const PipelineConfig& config);

/**
 * @brief Run Experiment 2 (simplification vs quality) on the given image.
 *
 * The behavior mirrors MainWindow::runExperiment2.
 */
void runExperiment2(const PipelineConfig& config);

/**
 * @brief Run Experiment 3 (3D methods comparison) on the given image.
 *
 * The behavior mirrors MainWindow::runExperiment3.
 */
void runExperiment3(const PipelineConfig& config);

} // namespace sketch3d::service



