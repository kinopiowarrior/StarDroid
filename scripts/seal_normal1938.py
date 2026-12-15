#!/usr/bin/env python3
"""Verify and archive StarDroid 1.9.38 against its signed package and predecessor."""
from seal_normal1934 import main

if __name__ == '__main__':
    main(version='1.9.38', build=219, previous_version='1.9.37', previous_build=218,
         base_hash='6df3435e92c94fe167654288731de7479a0ed2d01379c708f32cdc9cd503c31e',
         additions_tag='1938', engine_build=217, room_build=217, nearby_build=217, save_schema=35)
