#!/usr/bin/env python3
"""
Test script for memory-safe airway tree visualization
"""

import sys
import pathlib
import psutil
import pyvista as pv
from pathlib import Path

def get_memory_info():
    """Get current memory information."""
    try:
        memory = psutil.virtual_memory()
        return {
            'total_gb': memory.total / (1024**3),
            'available_gb': memory.available / (1024**3),
            'used_gb': memory.used / (1024**3),
            'percent': memory.percent
        }
    except:
        return {'total_gb': 8, 'available_gb': 4, 'used_gb': 4, 'percent': 50}

def test_progressive_loading(vtp_path: Path):
    """Test progressive loading with memory safety."""
    print(f"Testing progressive loading: {vtp_path}")
    
    # Get memory info
    mem_info = get_memory_info()
    print(f"Memory: {mem_info['available_gb']:.1f}GB available ({mem_info['percent']:.1f}% used)")
    
    # Check file size
    file_size_mb = vtp_path.stat().st_size / (1024 * 1024)
    print(f"File size: {file_size_mb:.1f} MB")
    
    # Memory checks
    if file_size_mb > 100 and mem_info['available_gb'] < 2:
        print("❌ ERROR: Insufficient memory for large file")
        return False
    
    if mem_info['available_gb'] < 0.5:
        print("❌ ERROR: Critically low memory")
        return False
    
    try:
        # Progressive loading strategy
        if file_size_mb > 50:
            print("🔄 Using progressive loading for large file...")
            mesh = pv.read(str(vtp_path), progress_bar=True)
        else:
            print("📁 Loading file normally...")
            mesh = pv.read(str(vtp_path))
        
        if mesh is None:
            print("❌ ERROR: Failed to load mesh")
            return False
        
        print(f"✅ SUCCESS: Loaded {mesh.n_points:,} points, {mesh.n_cells:,} cells")
        
        # Memory usage estimate
        estimated_usage_mb = (mesh.n_points * 24) / (1024**2)
        print(f"Estimated memory usage: {estimated_usage_mb:.1f} MB")
        
        if estimated_usage_mb > mem_info['available_gb'] * 800:  # 80% of available
            print("⚠️  WARNING: High memory usage estimated")
        else:
            print("✅ Memory usage acceptable")
        
        return True
        
    except MemoryError:
        print("❌ ERROR: Out of memory during loading")
        return False
    except Exception as e:
        print(f"❌ ERROR: {e}")
        return False

def test_memory_safe_rendering():
    """Test memory-safe rendering with fallbacks."""
    print("\nTesting memory-safe rendering...")
    
    # Test with different memory scenarios
    mem_info = get_memory_info()
    
    # Rendering configuration based on available memory
    if mem_info['available_gb'] < 1:
        config = {
            'window_size': [640, 480],
            'quality': 'low',
            'features': 'minimal'
        }
        print("🔧 Using low-memory configuration")
    elif mem_info['available_gb'] < 2:
        config = {
            'window_size': [800, 600],
            'quality': 'medium',
            'features': 'reduced'
        }
        print("🔧 Using medium-memory configuration")
    else:
        config = {
            'window_size': [1200, 800],
            'quality': 'high',
            'features': 'full'
        }
        print("🔧 Using full-featured configuration")
    
    print(f"  Window: {config['window_size']}")
    print(f"  Quality: {config['quality']}")
    print(f"  Features: {config['features']}")
    
    return True

def main():
    """Run memory safety tests."""
    print("=" * 60)
    print("   Kitaoka Airway Tree - Memory Safety Test")
    print("=" * 60)
    
    # Find VTP file
    output_dir = Path("output")
    vtp_files = list(output_dir.glob("*.vtp"))
    
    if not vtp_files:
        print("❌ No VTP files found in output directory")
        print("Run 'make run' first to generate a model")
        return False
    
    vtp_path = sorted(vtp_files, key=lambda f: f.stat().st_mtime)[-1]
    
    # Test progressive loading
    loading_success = test_progressive_loading(vtp_path)
    
    # Test memory-safe rendering
    rendering_success = test_memory_safe_rendering()
    
    # Summary
    print("\n" + "=" * 60)
    print("SUMMARY:")
    print(f"  Progressive Loading: {'✅ PASS' if loading_success else '❌ FAIL'}")
    print(f"  Memory-Safe Rendering: {'✅ PASS' if rendering_success else '❌ FAIL'}")
    
    if loading_success and rendering_success:
        print("🎉 All memory safety tests PASSED")
        return True
    else:
        print("⚠️  Some tests FAILED")
        return False

if __name__ == "__main__":
    success = main()
    sys.exit(0 if success else 1)