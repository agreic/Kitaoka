# AGENTS.md

## Project Overview
C++20/Python 3.10+ hybrid scientific computing project implementing the Kitaoka et al. (1999) airway tree generation algorithm. Header-only C++ design with Python visualization layer. Emphasis on performance, numerical stability, and modularity.

## Build Commands

### C++ Build System (Makefile)
```bash
# Primary commands
make                    # Build main program
make tests              # Build test suite
make test               # Build and run all tests
make run                # Build and run program
make debug              # Debug build with address sanitizer

# Specialized execution modes
make run-fast           # Fast mode generation
make run-symmetric      # Symmetric branching mode
make run-highres        # High resolution mode

# Utility commands
make clean              # Clean build artifacts
make distclean          # Clean build and output files
make info               # Show build configuration
make help               # Display all available targets
```

### Python Environment
```bash
uv run main.py          # Run visualization (auto-finds latest VTP)
uv run main.py file.vtp # Visualize specific VTP file
```

### Single Test Execution
To run a single test, temporarily modify `tests/test_main.cpp` by commenting out unwanted test file includes, then rebuild with `make tests && make test`.

## Code Style Guidelines

### C++ Standards
- **Language**: C++20 with clang++ (`-std=c++20 -Wall -Wextra -Wpedantic`)
- **Naming**: PascalCase classes, camelCase functions/variables
- **Headers**: Doxygen documentation with `@file`, `@brief`, `@author`, `@date`
- **Header Guards**: Uppercase filename pattern (`#ifndef VECTOR3D_H`)
- **Code Quality**: Use `constexpr`, `noexcept`, RAII principles
- **Namespace**: All code in `Kitaoka` namespace
- **Error Handling**: Exceptions with descriptive messages, bounds checking

### Python Standards
- **Language**: Python 3.10+ with UV package manager
- **Formatting**: Black-style formatting, type hints required
- **Documentation**: Google-style docstrings
- **Import Order**: Standard library first, then third-party
- **Type Syntax**: Use union syntax (`Path | None`)

### Testing Standards
- **Framework**: Custom header-only test framework (`TestFramework.h`)
- **Test Naming**: `TEST(ClassName_MethodName)` pattern
- **Assertions**: Use `ASSERT_*` macros:
  - `ASSERT_EQ(expected, actual)` - Equality
  - `ASSERT_NEAR(expected, actual, tolerance)` - Floating point
  - `ASSERT_TRUE(condition)` - Boolean truth
  - `ASSERT_THROWS(expr, exceptionType)` - Exception testing
- **Organization**: Group tests by functionality with section comments

## Architecture Guidelines

### Header-Only Design
Core implementation resides in `include/` directory:
- **Math**: `Vector3D.h`, `Matrix3x3.h` - Mathematical primitives
- **Geometry**: `Branch.h`, `AirwayTree.h`, `BoundingBox.h` - Geometric structures
- **Algorithm**: `KitaokaGenerator.h`, `KitaokaParameters.h` - Core algorithm
- **Utilities**: `Random.h`, `Constants.h`, `Exporter.h` - Supporting functionality

### Minimal Source Files
Only `main.cpp` in `src/` directory - keeps implementation header-only for easy integration.

### Error Handling
- Validate all inputs and throw meaningful exceptions
- Use `std::runtime_error` for general errors
- Use `std::out_of_range` for bounds violations
- Never allow undefined behavior

### Output Formats
Support multiple formats as needed:
- **PLY**: Stanford PLY for 3D mesh visualization
- **OBJ**: Wavefront OBJ for centerline representation
- **VTK**: VTK PolyData for ParaView visualization
- **CSV**: Branch data for analysis

## Development Workflow

### Testing First
Always write tests before implementation using the existing test framework pattern.

### Debug Development
Use `make debug` for development builds with address sanitizer and debug symbols.

### Incremental Development
Test each component independently before integration.

### Code Review
Ensure all tests pass before committing changes.

### Documentation
Required for all public interfaces using Doxygen format.

### C++/Python Integration
- C++ handles computational core and file export
- Python handles 3D visualization via PyVista
- Data exchange through VTK files

## Best Practices

### Standard Library Preference
- Use STL containers (`std::vector`, `std::array`) over custom implementations
- Use STL algorithms (`std::sort`, `std::find`) over manual loops
- Use `std::chrono` for time measurements
- Use `std::random` for random number generation

### Dependencies
Heavy justification required for any external libraries. Current dependencies:
- **C++**: None (standard library only)
- **Python**: PyVista for 3D visualization

### Scientific Computing
- Numerical accuracy over code cleverness
- Use appropriate tolerances for floating-point comparisons (`1e-9` default)
- Avoid catastrophic cancellation in mathematical operations
- Consider numerical stability in algorithm design

### Performance
- Profile before optimizing
- Use `constexpr` for compile-time computations
- Use `noexcept` for functions that don't throw
- Prefer stack allocation over heap allocation when possible

### Memory Management
- Use smart pointers (`std::unique_ptr`, `std::shared_ptr`) over raw pointers
- Follow RAII principles for resource management
- No memory leaks allowed

### Exception Safety
- Provide strong exception guarantee where possible
- Never throw exceptions from destructors
- Use RAII for cleanup in exception scenarios

## Prohibited Patterns

### Dependencies
- No external libraries without strong justification
- No Boost, no Eigen, no other third-party C++ libraries

### Code Style
- No raw pointers when smart pointers suffice
- No magic numbers - use named constants from `Constants.h`
- No `using namespace` directives in headers
- No C-style casts - use `static_cast`/`reinterpret_cast`
- No undefined behavior or implementation-specific code

### Performance
- No premature optimization
- No micro-optimizations without profiling data
- No unnecessary memory allocations
- No virtual function calls in hot paths without justification

### Error Handling
- No exceptions in destructors
- No silent failures - always report errors
- No undefined behavior as error handling mechanism

## File Organization

### New Files
- Headers go in `include/`
- Tests go in `tests/` with `test_` prefix
- Source files only in `src/` (minimal usage)
- Output files go to `output/` directory

### Naming Conventions
- Files: PascalCase for headers (`Vector3D.h`), snake_case for tests (`test_vector3d.cpp`)
- Classes: PascalCase (`Vector3D`, `KitaokaGenerator`)
- Functions: camelCase (`calculateLength`, `generateTree`)
- Variables: camelCase (`outputDir`, `maxGeneration`)
- Constants: UPPER_CASE (`PI`, `DEFAULT_TOLERANCE`)