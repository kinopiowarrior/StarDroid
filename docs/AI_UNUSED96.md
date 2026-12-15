# AI opcode 74

Data Rescue's replacement `ZLOx` script encountered opcode 74 (`scout_with`) at byte 46238, followed by unit 37 (Zergling), and stopped its AI thread. The instruction has a two-byte operand. BWAPI's original script emulator explicitly implements it as an inert instruction after consuming that operand, and PyMS documents it as unused. Retail 1.16.1.1 dispatch 0x45C342 likewise calls the WORD reader 0x45B010 and continues. StarDroid now consumes the bounded operand and continues with the next instruction. It does not invent a scouting order or turn unknown commands into no-ops.

Primary references:

- [BWAPI Scout_With.cpp](https://github.com/bwapi/bwapi/blob/d727fed68558c506163048ea889131d8cbb33915/bwapi/BWScriptEmulator/Scout_With.cpp)
- [PyMS command names and operand layout](https://github.com/poiuyqwert/PyMS/blob/bfc5d3aad0b5614a5aff72c223f8efa00afddfa4/PyMS/FileFormats/AIBIN.py)
- [PyMS AI command help](https://github.com/poiuyqwert/PyMS/blob/bfc5d3aad0b5614a5aff72c223f8efa00afddfa4/PyMS/PyAI/HelpContent.py)

The regression in `tests/native_eud_save96.cpp` uses real base and expansion AI indexes. Operand bytes deliberately resemble another opcode; the script must reach a wait, preserve resources, execute the following `give_money` instruction, and continue identically after save/restore. A truncated operand and unknown opcode still stop the thread with an explicit diagnostic. No persistent state or save schema change is required for this instruction.
