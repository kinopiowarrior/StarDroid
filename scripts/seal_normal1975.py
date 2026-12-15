#!/usr/bin/env python3
"""Seal build 256 against the complete audited 1.9.74 source archive."""
from seal_normal1934 import main

if __name__=='__main__':
    main(version='1.9.75',build=256,previous_version='1.9.74',previous_build=255,
         base_hash='d999d7158e466ecb1ded6d876b8c8263a998ac0dbf7f953a7c1380c5d59f7c08',
         additions_tag='1975',engine_build=256,room_build=256,nearby_build=256,save_schema=67)
