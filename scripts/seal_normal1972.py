#!/usr/bin/env python3
"""Seal build 253 against the complete audited 1.9.71 source archive."""
from seal_normal1934 import main

if __name__=='__main__':
    main(version='1.9.72',build=253,previous_version='1.9.71',previous_build=252,
         base_hash='a8304bdb0e33961033c29fa83426ad44bd66e5bca7b6f8e41d4e9d4bb1a92050',
         additions_tag='1972',engine_build=253,room_build=253,nearby_build=253,save_schema=66)
