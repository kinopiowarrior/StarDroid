#!/usr/bin/env python3
"""Verify the small C++ adaptation against pinned, unmodified upstream puff."""
from pathlib import Path
import hashlib

ROOT=Path(__file__).resolve().parents[1]
HASHES={
    'puff.c':'5b9d75aeb5baf3575415bc6ade3f2a02e50b6b971b3f8b4fda2b03543bc6e52f',
    'puff.h':'969b7be2a930db0cdcb19b0e5b29ae6741f5a8f663b6dba6d647e12ec60cfa8e',
    'LICENSE':'845efc77857d485d91fb3e0b884aaa929368c717ae8186b66fe1ed2495753243',
}


def verify():
    upstream=ROOT/'vendor/puff'
    for name,digest in HASHES.items():
        assert hashlib.sha256((upstream/name).read_bytes()).hexdigest()==digest,name
    source=(upstream/'puff.c').read_text()
    license=(upstream/'puff.h').read_text().split('/*\n * See puff.c')[0]
    changes=[
        ('#include <setjmp.h>             /* for setjmp(), longjmp(), and jmp_buf */\n#include "puff.h"               /* prototype for puff() */\n',''),
        ('int puff(unsigned char *dest,','static inline int puff(unsigned char *dest,'),
        ('    static int virgin = 1;\n',''),
        ('    static short lencnt[MAXBITS+1], lensym[FIXLCODES];','    short lencnt[MAXBITS+1], lensym[FIXLCODES];'),
        ('    static short distcnt[MAXBITS+1], distsym[MAXDCODES];','    short distcnt[MAXBITS+1], distsym[MAXDCODES];'),
        ('    static struct huffman lencode, distcode;','    struct huffman lencode, distcode;'),
        ('    /* build fixed huffman tables if first call (may not be thread safe) */\n    if (virgin) {','    /* Local fixed tables avoid shared mutable initialization. */\n    {'),
        ('        /* do this just once */\n        virgin = 0;\n',''),
    ]
    for before,after in changes:
        assert source.count(before)==1,before
        source=source.replace(before,after)
    head='''// StarDroid adaptation of Mark Adler puff2.3 from zlib v1.3.1.
// Altered source: header-only private namespace, inline entry point, and
// per-call fixed Huffman tables for thread safety. DEFLATE decoding is unchanged.
// Source provenance and exact upstream hashes: docs/MPQ_ZLIB100.md.
#ifndef BWGAME_PUFF100_H
#define BWGAME_PUFF100_H
#include <setjmp.h>
namespace bwgame { namespace data_loading { namespace puff_detail100 {
#define NIL ((unsigned char *)0)
'''
    tail='''
#undef NIL
#undef local
#undef MAXBITS
#undef MAXLCODES
#undef MAXDCODES
#undef MAXCODES
#undef FIXLCODES
} } }
#endif
'''
    assert (ROOT/'native-engine/puff100.h').read_bytes()==(head+license+source+tail).encode()
    assert (ROOT/'app/src/main/assets/native/puff-license.txt').read_text()==license
    return dict(upstreamSha256=HASHES,mechanicalAdaptationVerified=True,fullPackagedLicenseVerified=True)


if __name__=='__main__':
    import json
    print(json.dumps(verify()))
