#!/usr/bin/env python3
"""Build just the replay and observer instrumentation, with no other device suites."""
from build_instrumentation import main

if __name__ == '__main__':
    main(focused=True)
