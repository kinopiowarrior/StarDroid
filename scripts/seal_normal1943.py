#!/usr/bin/env python3
"""Verify and archive StarDroid 1.9.43 against its signed package and predecessor."""
from seal_normal1934 import main

if __name__ == '__main__':
    main(version='1.9.43', build=224, previous_version='1.9.42', previous_build=223,
         base_hash='cc167601584abf9f6954f05e150930483ade004736aab0167ce3e74c8fffa884',
         additions_tag='1943', engine_build=224, room_build=224, nearby_build=224, save_schema=39)
