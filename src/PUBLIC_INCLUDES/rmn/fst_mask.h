// Hopefully useful functions for C and FORTRAN
// Copyright (C) 2026  Environnement Canada
//
// This code is free software; you can redistribute it and/or
// modify it under the terms of the GNU Lesser General Public
// License as published by the Free Software Foundation,
// version 2.1 of the License.
//
// This code is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
// Library General Public License for more details.
//
// RLE encoding/decoding for use in fst record bit masks
//
#if ! defined(RLE_MICRO_0)

// 101n   n = rep count - 1
// #define RLE_MICRO_0 0xA
#define RLE_MICRO_0 0b1010
// 110n
// #define RLE_MICRO_1 0xC
#define RLE_MICRO_1 0b1100
#define RLE_MICRO_OFFSET 1

// 1001nnnn   nnnnnnnn = rep count - 3
// #define RLE_SMALL_0 0x90
#define RLE_SMALL_0 0b10010000
// 1110nnnn
// #define RLE_SMALL_1 0xE0
#define RLE_SMALL_1 0b11100000
#define RLE_SMALL_OFFSET 3

// 1000nnnnnnnn   nnnnnnnn = rep count - 19
// #define RLE_LARGE_0 0x800
#define RLE_LARGE_0 0b100000000000
// 1111nnnnnnnn
// #define RLE_LARGE_1 0xF00
#define RLE_LARGE_1 0b111100000000
#define RLE_LARGE_OFFSET 19

#define RLE_MAX_COUNT (RLE_LARGE_OFFSET + 255)

#include <stdint.h>
#include <stdio.h>
// use Big Endian stream encoding
#include <rmn/be_stream.h>

// 64 bit item
typedef struct{
  uint32_t code ;    // encoded repeat count and 0x00 / 0xFF byte marker
  union{
    uint16_t left ;  // leftover repeat count (used when encoding)
    uint16_t count ; // repeat count (used when decoding)
  };
  uint8_t  bits ;    // number of bits needed for code
  uint8_t  byte ;    // repeated byte (0x00 / 0xFF)
}rle_token ;

rle_token set_rle8_token(uint8_t byte, uint32_t count);
rle_token get_rle8_token(bitstream *stream);
int32_t put_rle8_count(uint8_t byte, uint32_t count, bitstream *stream);

rle_token set_rle4_token(uint8_t byte, uint32_t count);
rle_token get_rle4_token(bitstream *stream);
int32_t put_rle4_count(uint8_t byte, uint32_t count, bitstream *stream);

// properly terminate an RLE8 or RLE4 stream with a special token (count == 0, byte == 0)
#define RLE8_END 0x00
#define RLE4_END 0x0
#define TERMINATE_RLE8_STREAM(S) put_rle8_count(RLE8_END, 0, S)
#define TERMINATE_RLE4_STREAM(S) put_rle4_count(RLE4_END, 0, S)

int32_t fst_rle8_encode(uint8_t  * restrict mask, int32_t n, bitstream * restrict stream);
int32_t fst_rle4_encode(uint8_t  * restrict mask, int32_t n, bitstream * restrict stream);
int32_t fst_rle2_encode(uint32_t * restrict mask, int32_t n, bitstream * restrict stream, uint32_t rtok);
int32_t fst_rle1_encode(uint32_t * restrict mask, int32_t n, bitstream * restrict stream);

int32_t fst_rle8_decode(uint8_t  * restrict mask, int32_t nmax, bitstream * restrict stream);
int32_t fst_rle4_decode(uint8_t  * restrict mask, int32_t nmax, bitstream * restrict stream);
int32_t fst_rle2_decode(uint32_t * restrict mask, int32_t nmax, bitstream * restrict stream);
int32_t fst_rle1_decode(uint32_t * restrict mask, int32_t nmax, bitstream * restrict stream);

void rle_stats(char *msg);
void rle1_stats(char *msg);

typedef struct{
  uint32_t *first ;
  uint32_t *limit ;
  union{
    uint32_t *in ;    // used for insertion
    uint32_t *out ;   // used for extraction
  } ;
  union{
    int32_t empty ;     // used for insertion
    int32_t avail ;     // used for extraction
  } ;
  uint32_t token ;
} mask_stream ;

typedef union{
  float f32 ;
  int32_t i32 ;
  uint32_t u32 ;
  int16_t i16 ;
  uint16_t u16 ;
  int8_t i8 ;
  uint8_t u8 ;
} special_value ;

// mask options
#define INVERT_MASK   1024
#define COMPUTE_MASK   512
#define MASK_EQ          1
// #define MASK_GT          2
// #define MASK_GE          3
// #define MASK_LT          4
// #define MASK_LE          5

// build a mask according to the relationship between s[i] and value
int32_t mask32_eq(uint32_t * restrict m, uint32_t * restrict s, uint32_t value, int n, int opt);

// compress/expand using a mask
int32_t compress_store(uint32_t * restrict dst, uint32_t * mask, uint32_t * restrict src, int n);
int32_t expand_load(uint32_t * restrict dst, uint32_t * mask, uint32_t * restrict src, uint32_t value, int n);

// print a bit mask
void print_mask32(FILE *f, char *header, uint32_t *m, int n);
void print_mask32_2D(FILE *f, char *header, uint32_t *m, int ni, int nj);

#endif
