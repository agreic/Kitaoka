/**
 * @file main.cpp
 * @brief Main entry point for the Kitaoka airway tree model
 * 
 * This program generates a 3D model of the human airway tree using
 * the algorithm described by Kitaoka et al. (1999):
 * "A three-dimensional model of the human airway tree"
 * 
 * @author Aurimas Greicius
 * @date Dec 13, 2025
 */

#include <iostream>
#include <chrono>
#include <string>
#include <filesystem>

#include "KitaokaGenerator.h"
#include "Exporter.h"
#include "LungVolume.h"

namespace fs = std::filesystem;

void printUsage(const char* programName) {
    std::cout << "Usage: " << programName << " [options]\n\n"
              << "Options:\n"
              << "  -h, --help           Show this help message\n"
              << "  -o, --output DIR     Output directory (default: ./output)\n"
              << "  -m, --mode MODE      Generation mode: default, symmetric, fast, highres\n"
              << "  -l, --lung-shape SHAPE Lung volume shape: ellipsoid, left, right, full (default: ellipsoid)\n"
              << "  -g, --max-gen N      Maximum generation number (default: 23)\n"
              << "  -d, --min-diam D     Minimum diameter in cm (default: 0.04)\n"
              << "  -s, --seed SEED      Random seed (default: 0 = random)\n"
              << "  -v, --verbose        Verbose output\n"
              << "\nGeneration Modes:\n"
              << "  default     Full Kitaoka algorithm with all optimization rules\n"
              << "  symmetric   Weibel-like symmetric branching (r=0.5, fixed flow ratio)\n"
              << "  fast        Reduced ruleset, lower resolution (min diameter=0.1cm, max gen=15)\n"
              << "  highres     Higher resolution (min diameter=0.02cm, max gen=28)\n"
              << "\nLung Shapes:\n"
              << "  ellipsoid   Simple ellipsoid shape for testing\n"
              << "  left        Anatomically-inspired left lung (smaller, accounts for heart)\n"
              << "  right       Anatomically-inspired right lung (larger, 3 lobes)\n"
              << "  full        Complete both lungs (union of left and right)\n"
              << "\nOutput files:\n"
              << "  airway_tree.ply      3D mesh (viewable in MeshLab, Blender, etc.)\n"
              << "  airway_tree.obj      Centerlines (OBJ format)\n"
              << "  airway_tree.csv      Branch data for analysis\n"
              << "  statistics.txt       Tree statistics summary\n";
}

int main(int argc, char** argv) {
    auto startTime = std::chrono::high_resolution_clock::now();
    
    // Default options
    std::string outputDir = "./output";
    std::string mode = "default";
    std::string lungShape = "ellipsoid";
    int maxGeneration = 23;
    double minDiameter = 0.04;
    uint64_t seed = 0;
    bool verbose = false;

    // Parse command line arguments
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        
        if (arg == "-h" || arg == "--help") {
            printUsage(argv[0]);
            return 0;
        } else if ((arg == "-o" || arg == "--output") && i + 1 < argc) {
            outputDir = argv[++i];
        } else if ((arg == "-m" || arg == "--mode") && i + 1 < argc) {
            mode = argv[++i];
        } else if ((arg == "-l" || arg == "--lung-shape") && i + 1 < argc) {
            lungShape = argv[++i];
        } else if ((arg == "-g" || arg == "--max-gen") && i + 1 < argc) {
            maxGeneration = std::stoi(argv[++i]);
        } else if ((arg == "-d" || arg == "--min-diam") && i + 1 < argc) {
            minDiameter = std::stod(argv[++i]);
        } else if ((arg == "-s" || arg == "--seed") && i + 1 < argc) {
            seed = std::stoull(argv[++i]);
        } else if (arg == "-v" || arg == "--verbose") {
            verbose = true;
        }
    }

    std::cout << "============================================\n";
    std::cout << "   Kitaoka Airway Tree Model Generator\n";
    std::cout << "============================================\n\n";

    // Create output directory
    if (!fs::exists(outputDir)) {
        fs::create_directories(outputDir);
        std::cout << "Created output directory: " << outputDir << "\n";
    }

    // Set up parameters based on mode
    Kitaoka::KitaokaParameters params;
    if (mode == "symmetric") {
        params = Kitaoka::KitaokaParameters::symmetric();
        std::cout << "Mode: Symmetric (Weibel-like)\n";
    } else if (mode == "fast") {
        params = Kitaoka::KitaokaParameters::fast();
        std::cout << "Mode: Fast (low resolution)\n";
    } else if (mode == "highres") {
        params = Kitaoka::KitaokaParameters::highResolution();
        std::cout << "Mode: High Resolution\n";
    } else {
        params = Kitaoka::KitaokaParameters::defaultHuman();
        std::cout << "Mode: Default (Kitaoka)\n";
    }

    // Apply command line overrides
    params.maxGeneration = maxGeneration;
    params.minimumDiameter = minDiameter;
    params.randomSeed = seed;
    params.validate();

    std::cout << "\nParameters:\n";
    std::cout << "  Initial diameter: " << params.initialDiameter << " cm\n";
    std::cout << "  Minimum diameter: " << params.minimumDiameter << " cm\n";
    std::cout << "  Max generation: " << params.maxGeneration << "\n";
    std::cout << "  L/D ratio: " << params.lengthToDiameterRatio << "\n";
    std::cout << "  Diameter exponent (n): " << params.diameterExponent << "\n";
    std::cout << "  Flow dividing ratio (r): " << params.flowDividingRatio << "\n\n";

    // Create lung volume based on shape selection
    Kitaoka::LungVolume::Shape shape;
    if (lungShape == "left") {
        shape = Kitaoka::LungVolume::Shape::LEFT_LUNG;
        std::cout << "Lung shape: Left lung (smaller, accounting for heart space)\n";
    } else if (lungShape == "right") {
        shape = Kitaoka::LungVolume::Shape::RIGHT_LUNG;
        std::cout << "Lung shape: Right lung (larger, 3 lobes)\n";
    } else if (lungShape == "full") {
        shape = Kitaoka::LungVolume::Shape::FULL_LUNGS;
        std::cout << "Lung shape: Complete lungs (both left and right)\n";
    } else {
        shape = Kitaoka::LungVolume::Shape::ELLIPSOID;
        std::cout << "Lung shape: Ellipsoid (simplified for testing)\n";
    }
    
    Kitaoka::LungVolume lungVolume(shape);
    std::cout << "Lung volume: " << lungVolume.getVolume() << " cm³\n\n";

    // Create generator
    Kitaoka::KitaokaGenerator generator(params);
    generator.setLungVolume(lungVolume);

    // Set up progress callback
    if (verbose) {
        generator.setProgressCallback([](size_t generated, size_t queueSize) {
            if (generated % 1000 == 0) {
                std::cout << "  Generated " << generated << " branches (queue: " 
                          << queueSize << ")\n";
            }
        });
    }

    // Generate tree
    std::cout << "Generating airway tree...\n";
    auto genStart = std::chrono::high_resolution_clock::now();
    
    // Set trachea position
    Kitaoka::Vector3D tracheaStart(0, 0, 20);
    Kitaoka::Vector3D tracheaDir(0, 0, -1);
    
    if (lungShape == "left") {
        tracheaStart = Kitaoka::Vector3D(-3, 0, 20);
        tracheaDir = Kitaoka::Vector3D(-0.3, 0, -0.95).normalized();
    } else if (lungShape == "right") {
        tracheaStart = Kitaoka::Vector3D(3, 0, 20);
        tracheaDir = Kitaoka::Vector3D(0.3, 0, -0.95).normalized();
    }
    
    auto tree = generator.generate(tracheaStart, tracheaDir);
    
    auto genEnd = std::chrono::high_resolution_clock::now();
    auto genTime = std::chrono::duration_cast<std::chrono::milliseconds>(genEnd - genStart);
    
    std::cout << "Generation complete in " << genTime.count() << " ms\n\n";

    // Get statistics
    const auto& stats = tree->getStatistics();
    std::cout << "Tree Statistics:\n";
    std::cout << "  Total branches: " << stats.totalBranches << "\n";
    std::cout << "  Terminal branches: " << stats.terminalBranches << "\n";
    std::cout << "  Maximum generation: " << stats.maxGeneration << "\n";
    std::cout << "  Total airway volume: " << stats.totalVolume << " cm³\n";
    std::cout << "  Total surface area: " << stats.totalSurfaceArea << " cm²\n";
    std::cout << "  Total centerline length: " << stats.totalLength << " cm\n\n";

    // Export files
    std::cout << "Exporting files...\n";
    
    std::string plyPath = outputDir + "/airway_tree.ply";
    if (Kitaoka::Exporter::exportToPLY(*tree, plyPath)) {
        std::cout << "  Exported: " << plyPath << "\n";
    }
    
    std::string objPath = outputDir + "/airway_tree.obj";
    if (Kitaoka::Exporter::exportToOBJ(*tree, objPath)) {
        std::cout << "  Exported: " << objPath << "\n";
    }
    
    std::string csvPath = outputDir + "/airway_tree.csv";
    if (Kitaoka::Exporter::exportToCSV(*tree, csvPath)) {
        std::cout << "  Exported: " << csvPath << "\n";
    }
    
    std::string statsPath = outputDir + "/statistics.txt";
    if (Kitaoka::Exporter::exportStatistics(*tree, statsPath)) {
        std::cout << "  Exported: " << statsPath << "\n";
    }

    // Export VTK if requested
    std::string vtkPath = outputDir + "/airway_tree.vtp";
    if (Kitaoka::Exporter::exportToVTK(*tree, vtkPath)) {
        std::cout << "  Exported: " << vtkPath << "\n";
    }

    auto endTime = std::chrono::high_resolution_clock::now();
    auto totalTime = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
    
    std::cout << "\nTotal execution time: " << totalTime.count() << " ms\n";
    std::cout << "\nDone! Open the PLY file in a 3D viewer to visualize the airway tree.\n";
    
    return 0;
}