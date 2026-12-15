#!/usr/bin/env python3
"""Verify and archive StarDroid 1.9.35 against its signed package and predecessor."""
from seal_normal1934 import main

if __name__ == '__main__':
    main(version='1.9.35', build=216, previous_version='1.9.34', previous_build=215,
         base_hash='ca7763a823e680e70183b2df7206b03329df7fc1e5dafdd2cf971ce1f9eededb',
         additions_tag='1935')
