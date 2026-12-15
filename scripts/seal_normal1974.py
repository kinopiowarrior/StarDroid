#!/usr/bin/env python3
"""Seal build 255 against the complete audited 1.9.73 source archive."""
from seal_normal1934 import main

if __name__=='__main__':
    main(version='1.9.74',build=255,previous_version='1.9.73',previous_build=254,
         base_hash='fae34f7f058059975acf39e6e16159382ca2d3debfd528117888724e2fa5edc8',
         additions_tag='1974',engine_build=255,room_build=255,nearby_build=255,save_schema=66)
