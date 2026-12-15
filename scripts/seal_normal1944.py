#!/usr/bin/env python3
"""Verify and archive StarDroid 1.9.44 against its signed package and predecessor."""
from seal_normal1934 import main

if __name__ == '__main__':
    main(version='1.9.44', build=225, previous_version='1.9.43', previous_build=224,
         base_hash='2f42c5125a4e34012fc8e1d8c2de6a9e8ab7d3e19a64a764a73ab30597e6ccdb',
         additions_tag='1944', engine_build=225, room_build=225, nearby_build=225, save_schema=40)
