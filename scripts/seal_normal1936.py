#!/usr/bin/env python3
"""Verify and archive StarDroid 1.9.36 against its signed package and predecessor."""
from seal_normal1934 import main

if __name__ == '__main__':
    main(version='1.9.36', build=217, previous_version='1.9.35', previous_build=216,
         base_hash='657bfb909dfa239db4ea2c0c389b3e5bbdeb8b09c99aa2114e3f09ab0ac16714',
         additions_tag='1936', engine_build=217, room_build=217, nearby_build=217, save_schema=35)
