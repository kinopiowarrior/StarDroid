# EUD string/program allocation and save cap — test103

After the GRP fix, the original Binggeul Turret Defense 1.5.5 map passed its former
startup boundary and accepted the test's ordinary movement command at frame120.
Its frame240 checkpoint then failed while serializing a 35,682,512-byte STR/STRx
allocation. The old saved-string limit was only33,554,432 bytes (32MiB). The GRP
overlay contained836 DWORDs, below its separate4,096-word cap.

Protected EUD maps store compiled programs inside STR/STRx. The native UMS and
replay loaders already admit whole CHK scenarios up to64MiB. Test103 applies one
64MiB raw-string limit consistently when loading a string section, allocating its
DWORD-padded virtual memory, encoding it in a save, and validating restored state.
The helper checks the unpadded size before addition, so oversized sizes cannot
wrap when rounding to DWORD alignment. The virtual arena ends at0x1D1943C8 and does not overlap the fixed trigger,
imported graphics, or MPQ virtual arenas.

The aggregate saved-game limit remains64MiB. The trigger/program section's own
save bound remains32MiB. A large string block still has to fit alongside every
other saved field; the change does not bypass the total-byte bound or trust
unvalidated length fields. No input map or authored program is changed.

`tests/native_eud_graphics103.cpp` tests cap−1/cap/cap+1 and size_t overflow,
exactly filling the aggregate save budget, exceeding that aggregate budget,
truncated/oversized saved length fields, and the unchanged default trigger cap.
The original-map corpus is the authority for Binggeul's later save continuation,
replay, and remaining boundaries; passing these focused bounds tests alone does
not establish map completion.
