#!/usr/bin/env python3
"""Seal build 254 against the complete audited 1.9.72 source archive."""
from seal_normal1934 import main

if __name__=='__main__':
    main(version='1.9.73',build=254,previous_version='1.9.72',previous_build=253,
         base_hash='e983ac1836172121962c824cae25c3dd4318323abea97606a7a1794f5fa57b3f',
         additions_tag='1973',engine_build=254,room_build=254,nearby_build=254,save_schema=66)
