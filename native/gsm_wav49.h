#pragma once
// Decoder-only embedding of libgsm1.0.24. See vendor/libgsm/COPYRIGHT and UPSTREAM.json.
// Original source files are compiled inside a private C++ namespace. The two
// adapted headers suppress C linkage here, avoiding exports/global collisions.
#include <cstdio>
#include <cassert>
#include <cstdint>
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wregister"
#endif
namespace naudio_gsm { namespace {
#define STARDROID_GSM_LOCAL 1
#define WAV49 1
#include "../vendor/libgsm/add.c"
#include "../vendor/libgsm/long_term.c"
#include "../vendor/libgsm/rpe.c"
#include "../vendor/libgsm/short_term.c"
#include "../vendor/libgsm/decode.c"
#include "../vendor/libgsm/gsm_decode.c"
#include "../vendor/libgsm/table.c"
static_assert(sizeof(word)==2, "GSM samples require 16-bit short");
}}
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif
// Do not leak the old codec's short macro names into the game engine.
#undef FILTER
#undef GSM_ABS
#undef GSM_ADD
#undef GSM_H
#undef GSM_L_ADD
#undef GSM_L_MULT
#undef GSM_MAGIC
#undef GSM_MAJOR
#undef GSM_MINOR
#undef GSM_MULT
#undef GSM_MULT_R
#undef GSM_OPT_FAST
#undef GSM_OPT_FRAME_CHAIN
#undef GSM_OPT_FRAME_INDEX
#undef GSM_OPT_LTP_CUT
#undef GSM_OPT_VERBOSE
#undef GSM_OPT_WAV49
#undef GSM_P
#undef GSM_PATCHLEVEL
#undef GSM_SUB
#undef GSM_TABLE_C
#undef MAX_LONGWORD
#undef MAX_WORD
#undef MIN_LONGWORD
#undef MIN_WORD
#undef NeedFunctionPrototypes
#undef P
#undef P0
#undef P1
#undef P2
#undef P3
#undef P4
#undef P5
#undef P6
#undef P7
#undef P8
#undef PRIVATE_H
#undef PROTO_H
#undef SASL
#undef SASR
#undef STARDROID_GSM_LOCAL
#undef STEP
#undef STEP_A
#undef STEP_B
#undef STEP_C
#undef STEP_D
#undef STEP_E
#undef STEP_F
#undef STEP_G
#undef STEP_H
#undef WAV49
#undef gsm_debug_longword
#undef gsm_debug_longwords
#undef gsm_debug_word
#undef gsm_debug_words
#undef saturate
