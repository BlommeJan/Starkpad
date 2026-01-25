#!/usr/bin/env python3
"""
Quick test script for StarkPad Web Config API
"""

import sys
import json
from api_capabilities import get_capabilities
from config_validator import validate_config
from icon_manager import list_icons

def test_capabilities():
    """Test capabilities endpoint"""
    print("Testing capabilities...")
    caps = get_capabilities()
    print(f"  ✓ Action types: {len(caps['actionTypes'])}")
    print(f"  ✓ Keycodes: {len(caps['keycodes'])}")
    print(f"  ✓ Keyboard languages: {caps['keyboardLanguages']}")
    return True

def test_icons():
    """Test icon listing"""
    print("\nTesting icon listing...")
    icons = list_icons()
    print(f"  ✓ Total icons: {icons['total']}")
    if icons['total'] > 0:
        print(f"  ✓ First icon: {icons['icons'][0]['name']}")
    return True

def test_config_validation():
    """Test config validation"""
    print("\nTesting config validation...")
    
    # Load actual config
    config_path = "/home/arduino/Starkpad/lv_port_linux/ui-config/config.json"
    with open(config_path, 'r') as f:
        config_data = json.load(f)
    
    try:
        validate_config(config_data)
        print("  ✓ Config validation passed")
        return True
    except Exception as e:
        print(f"  ✗ Config validation failed: {e}")
        return False

def main():
    """Run all tests"""
    print("=" * 60)
    print("StarkPad Web Config API Test")
    print("=" * 60)
    
    tests = [
        test_capabilities,
        test_icons,
        test_config_validation
    ]
    
    results = []
    for test in tests:
        try:
            results.append(test())
        except Exception as e:
            print(f"  ✗ Test failed with exception: {e}")
            results.append(False)
    
    print("\n" + "=" * 60)
    passed = sum(results)
    total = len(results)
    print(f"Results: {passed}/{total} tests passed")
    print("=" * 60)
    
    return 0 if all(results) else 1

if __name__ == '__main__':
    sys.exit(main())
