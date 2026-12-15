#!/usr/bin/env python3
"""Verify and archive StarDroid 1.9.39 against its signed package and predecessor."""
from seal_normal1934 import main

if __name__ == '__main__':
    main(version='1.9.39', build=220, previous_version='1.9.38', previous_build=219,
         base_hash='444760fcd93bd2a614b5427fa634d12d2b9e15665ebc9231140f7aaeb970f167',
         additions_tag='1939', engine_build=217, room_build=217, nearby_build=217, save_schema=35)
