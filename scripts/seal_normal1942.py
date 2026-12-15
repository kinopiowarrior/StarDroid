#!/usr/bin/env python3
"""Verify and archive StarDroid 1.9.42 against its signed package and predecessor."""
from seal_normal1934 import main

if __name__ == '__main__':
    main(version='1.9.42', build=223, previous_version='1.9.41', previous_build=222,
         base_hash='38f3526496a2e160cc3b8a137493e94245fbb2a592092f1629073ad53ae4316e',
         additions_tag='1942', engine_build=223, room_build=223, nearby_build=223, save_schema=38)
