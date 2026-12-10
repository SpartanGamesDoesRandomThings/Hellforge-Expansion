#pragma once
#include <stdint.h>
#define HF_TYPE_U8 1u
#define HF_TYPE_U16 2u
#define HF_TYPE_U32 3u
#define HF_TYPE_I32 4u
#define HF_TYPE_F32 5u
#define HF_TYPE_U64 6u
#define HF_TYPE_BYTES 7u /* raw bytes the research has not split into values: copied, never set */

// Match the production SDK descriptor used by header-only navigation tests.
typedef struct HfField {
    const char* component;
    uint32_t layout;
    uint16_t offset;
    uint16_t size;
    uint32_t type;
    uint32_t line;
} HfField;
