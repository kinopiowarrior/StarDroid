#!/usr/bin/env python3
"""Verify and archive StarDroid 1.9.40 against its signed package and predecessor."""
from seal_normal1934 import main

if __name__ == '__main__':
    main(version='1.9.40', build=221, previous_version='1.9.39', previous_build=220,
         base_hash='ccf6dd534a6e953a7dbb20339015f9db76efacae7e77c5ee34d2d54758c7d84c',
         additions_tag='1940', engine_build=221, room_build=221, nearby_build=221, save_schema=36)
