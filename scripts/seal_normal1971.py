#!/usr/bin/env python3
from seal_normal1934 import main

if __name__ == '__main__':
    # Presentation-only release. Game, replay and room formats are unchanged.
    main(version='1.9.71', build=252, previous_version='1.9.70', previous_build=251,
         base_hash='f83258205633a60cec46ec5da3af94f002da5fe617ecad7ff6294d180334880a',
         additions_tag='1971', engine_build=251, room_build=251, nearby_build=251, save_schema=65)
