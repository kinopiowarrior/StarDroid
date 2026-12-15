#!/usr/bin/env python3
"""Verify and archive StarDroid 1.9.45 against its signed package and predecessor."""
from seal_normal1934 import main

if __name__ == '__main__':
    main(version='1.9.45', build=226, previous_version='1.9.44', previous_build=225,
         base_hash='fa68b6684caadb8699b3ac9ed5566ff068087772aeabff0d603e7a321e71dae5',
         additions_tag='1945', engine_build=226, room_build=226, nearby_build=226, save_schema=41)
