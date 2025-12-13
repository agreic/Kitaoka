# Kitaoka Airway Tree Model

A C++ implementation of the three-dimensional model of the human airway tree, based on the algorithm described by Kitaoka et al. (1999).

## Overview

This project implements a deterministic 3D model of the human bronchial tree that generates anatomically realistic airway structures. The algorithm uses:

- **Murray's Law** for optimal diameter reduction at bifurcations
- **Volume-filling** constraints to guide branch growth within lung boundaries
- **Flow-optimized** branching angles based on the Horsfield model
- **Asymmetric branching** with major and minor daughter branches

## Features

- Header-only core implementation (easy to integrate)
- No external dependencies (pure C++20)
- Multiple export formats (PLY, OBJ, VTK, CSV)
- Configurable parameters for different lung models
- Comprehensive unit test suite

## Building

### Requirements

- C++20 compatible compiler (clang++ 14+, g++ 11+)
- Make

### Quick Start

```bash
# Build the main program
make

# Build and run
make run

# Build and run tests
make test
```

### Build Targets

| Target | Description |
|--------|-------------|
| `make` | Build the main program |
| `make tests` | Build the test suite |
| `make test` | Build and run tests |
| `make run` | Build and run with default parameters |
| `make run-fast` | Run in fast mode (fewer branches) |
| `make run-symmetric` | Run with symmetric branching (Weibel-like) |
| `make run-highres` | Run in high resolution mode |
| `make debug` | Build with debug flags and address sanitizer |
| `make clean` | Clean build files |
| `make help` | Show all available targets |

## Usage

```bash
./kitaoka [options]

Options:
  -h, --help           Show help message
  -o, --output DIR     Output directory (default: ./output)
  -m, --mode MODE      Generation mode: default, symmetric, fast, highres
  -g, --max-gen N      Maximum generation number (default: 23)
  -d, --min-diam D     Minimum diameter in cm (default: 0.04)
  -s, --seed SEED      Random seed (default: 0 = random)
  -v, --verbose        Verbose output
```

### Examples

```bash
# Generate default human airway tree
./kitaoka

# Generate with symmetric branching (Weibel model)
./kitaoka -m symmetric

# Generate fast preview
./kitaoka -m fast -v

# Generate high resolution tree
./kitaoka -m highres -o ./my_output

# Generate with specific parameters
./kitaoka -g 18 -d 0.1 -s 12345
```

## Output Files

The program generates the following files in the output directory:

| File | Format | Description |
|------|--------|-------------|
| `airway_tree.ply` | Stanford PLY | 3D mesh for visualization |
| `airway_tree.obj` | Wavefront OBJ | Centerline representation |
| `airway_tree.vtp` | VTK PolyData | For ParaView visualization |
| `airway_tree.csv` | CSV | Branch data for analysis |
| `statistics.txt` | Text | Tree statistics summary |

### Visualization

The PLY file can be opened in:
- [MeshLab](https://www.meshlab.net/)
- [Blender](https://www.blender.org/)
- [ParaView](https://www.paraview.org/)
- Most 3D visualization software

## Project Structure

```
Kitaoka/
├── include/                 # Header files
│   ├── Vector3D.h          # 3D vector mathematics
│   ├── Matrix3x3.h         # 3x3 rotation matrices
│   ├── BoundingBox.h       # Axis-aligned bounding boxes
│   ├── Constants.h         # Physical constants
│   ├── Random.h            # Random number generation
│   ├── Branch.h            # Airway branch structure
│   ├── AirwayTree.h        # Tree container and traversal
│   ├── LungVolume.h        # Lung volume representation
│   ├── KitaokaParameters.h # Algorithm parameters
│   ├── KitaokaGenerator.h  # Main generation algorithm
│   ├── Exporter.h          # File export utilities
│   └── TestFramework.h     # Unit testing framework
├── src/
│   └── main.cpp            # Main program entry point
├── tests/
│   ├── test_main.cpp       # Test runner
│   ├── test_vector3d.cpp   # Vector3D tests
│   ├── test_matrix3x3.cpp  # Matrix3x3 tests
│   ├── test_branch.cpp     # Branch tests
│   ├── test_lung_volume.cpp      # LungVolume tests
│   └── test_kitaoka_generator.cpp # Generator tests
├── output/                  # Generated output files
├── Makefile
└── README.md
```

## Algorithm Details

### Branching Process

1. Start with the trachea (generation 0)
2. For each terminal branch, create two daughter branches
3. Calculate daughter diameters using Murray's law: d³ = d₁³ + d₂³
4. Calculate branching angles based on flow optimization
5. Rotate bifurcation plane by 90° between generations
6. Continue until diameter threshold or generation limit reached

### Murray's Law

The algorithm uses Murray's law with configurable exponent:

```
D^n = D₁^n + D₂^n
```

where n = 3 for optimal laminar flow.

### Branching Angles

Angles are calculated based on flow split:

- Major daughter: smaller angle (typically 15°)
- Minor daughter: larger angle (typically 35°)

### Volume Filling

When enabled, branches are constrained to grow within the lung volume boundary, simulating realistic space-filling behavior.

## Configuration

### Default Parameters

```cpp
Initial diameter:     1.8 cm (trachea)
Minimum diameter:     0.04 cm (terminal bronchiole)
L/D ratio:            3.0
Murray exponent:      3.0
Flow split ratio:     0.6 (60% to major branch)
Max generation:       23
```

### Parameter Presets

- **default**: Standard human airway tree
- **symmetric**: Equal branching (Weibel model-like)
- **fast**: Lower resolution for quick previews
- **highres**: Higher resolution for detailed models

## References

1. Kitaoka H, Takaki R, Suki B. "A three-dimensional model of the human airway tree." J Appl Physiol. 1999;87(6):2207-2217.

2. Murray CD. "The physiological principle of minimum work: I. The vascular system and the cost of blood volume." Proc Natl Acad Sci USA. 1926;12(3):207-214.

3. Weibel ER. "Morphometry of the Human Lung." Academic Press, 1963.

4. Horsfield K, Cumming G. "Morphology of the bronchial tree in man." J Appl Physiol. 1968;24(3):373-383.

## License

This implementation is provided for educational and research purposes.

## Author

Aurimas Greicius, December 2025