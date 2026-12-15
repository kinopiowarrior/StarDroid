#!/usr/bin/env python3
"""Verify and archive StarDroid 1.9.41 against its signed package and predecessor."""
from seal_normal1934 import main

if __name__ == '__main__':
    main(version='1.9.41', build=222, previous_version='1.9.40', previous_build=221,
         base_hash='bd03f2db85beb31d8ac41a9662690189a0390ebe13555781a7545a733c94ea81',
         additions_tag='1941', engine_build=222, room_build=222, nearby_build=222, save_schema=37)
