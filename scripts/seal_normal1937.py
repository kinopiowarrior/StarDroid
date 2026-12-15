#!/usr/bin/env python3
"""Verify and archive StarDroid 1.9.37 against its signed package and predecessor."""
from seal_normal1934 import main

if __name__ == '__main__':
    main(version='1.9.37', build=218, previous_version='1.9.36', previous_build=217,
         base_hash='c9b55bace7b1c7406c17b8325b46c81d4c25362134d3d29da094be7757bcc682',
         additions_tag='1937', engine_build=217, room_build=217, nearby_build=217, save_schema=35)
