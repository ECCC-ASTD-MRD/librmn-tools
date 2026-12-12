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
// #define USE_C_CODE
#if defined(__x86_64__) && ! defined(USE_C_CODE)
#include <immintrin.h>
#else
#undef __AVX2__
#undef __AVX512F__
#endif

#include <rmn/fst_mask.h>

#define STATIC static

// build 8 bit mask from 8 values (1 where s[x] == value, 0 elsewhere
// s     [IN] : source array
// value [IN] : special value
// return 8 bit mask (LittleEndian style) in lower 8 bits of 32 bit integer
// LSB is associated with s[0]
STATIC  uint32_t mask32_eq_w08(uint32_t *s, uint32_t value){
#if defined(__AVX2__)
  __m256i s8 = _mm256_loadu_si256 ((__m256i const *)s) ;      // 8 values slice
  __m256i v8 = _mm256_set1_epi32(value) ;                     // special value
  __m256i t8 = _mm256_cmpeq_epi32(s8, v8) ;                   // s[] == value
  int32_t m8 = _mm256_movemask_ps((__m256)t8) ;               // 8 bits mask
#else
  uint32_t m8 = 0 ;
  for(int i=0 ; i<8 ; i++){                                   // 1 bit at a time
    m8 |= ( (s[i] == value) ? (1 << i) : 0 ) ;
  }
#endif
  return m8 ;
}

#if defined(WITH_FLOAT_MASKS)
// build 8 bit mask from 8 float values (1 where s[x] > value, 0 elsewhere
STATIC  uint32_t mask32_gt_f08(float *s, float value){
#if defined(__AVX2__)
  __m256 s8 = _mm256_loadu_ps (s) ;                           // 8 values slice
  __m256 v8 = _mm256_set1_ps(value) ;                         // special value
  __m256 t8 = _mm256_cmp_ps(s8, v8, _CMP_GT_OQ) ;             // s[] > value
  int32_t m8 = _mm256_movemask_ps(t8) ;                       // 8 bits mask
#else
  uint32_t m8 = 0 ;
  for(int i=0 ; i<8 ; i++){                                   // 1 bit at a time
    m8 |= ( (s[i] > value) ? (1 << i) : 0 ) ;
  }
#endif
  return m8 ;
}
// build 8 bit mask from 8 float values (1 where s[x] > value, 0 elsewhere
STATIC  uint32_t mask32_lt_f08(float *s, float value){
#if defined(__AVX2__)
  __m256 s8 = _mm256_loadu_ps (s) ;                           // 8 values slice
  __m256 v8 = _mm256_set1_ps(value) ;                         // special value
  __m256 t8 = _mm256_cmp_ps(v8, s8, _CMP_GT_OQ) ;             // s[] < value (value > s[])
  int32_t m8 = _mm256_movemask_ps(t8) ;                       // 8 bits mask
#else
  uint32_t m8 = 0 ;
  for(int i=0 ; i<8 ; i++){                                   // 1 bit at a time
    m8 |= ( (s[i] > value) ? (1 << i) : 0 ) ;
  }
#endif
  return m8 ;
}
#endif

// for now only used on AVX512 capable CPUs
#if defined(__AVX512F__)
// build 16 bit mask from 16 values (1 where s[x] == value, 0 elsewhere
// s     [IN] : source array
// value [IN] : special value
// return 16 bit mask (LittleEndian style) in lower 16 bits of 32 bit integer
// LSB is associated with s[0]
STATIC uint32_t mask32_eq_w16(uint32_t *s, uint32_t value){
  uint32_t m16 ;
#if defined(__AVX512F__)
  __mmask16 m0 ;
  __m512i v0 = _mm512_loadu_epi32(s) ;      // 16 values slice
  __m512i vc = _mm512_set1_epi32(value) ;   // special value
  m0 = _mm512_cmpeq_epi32_mask(v0, vc) ;    // 16 bits mask ( s[] == value )
  m16 = m0 ;
#else
  int32_t m0 = mask32_eq_w08(s     , value) ;  // 8 values slice
  int32_t m1 = mask32_eq_w08(s +  8, value) ;  // 8 values slice
  m16 = ( m0 | (m1 << 8) ) ;
#endif
  return m16 ;
}
#endif

#if defined(WITH_FLOAT_MASKS)
// build 16 bit mask from 16 float values (1 where s[x] > value, 0 elsewhere
STATIC uint32_t mask32_gt_f16(float *s, float value){
  uint32_t m16 ;
#if defined(__AVX512F__)
  __mmask16 m0 ;
  __m512 v0 = _mm512_loadu_ps(s) ;          // 16 values slice
  __m512 vc = _mm512_set1_ps(value) ;       // special value
  m0 = _mm512_cmplt_ps_mask(vc, v0) ;       // 16 bits mask s[] > value (value < s[] )
  m16 = m0 ;
#else
  int32_t m0 = mask32_gt_f08(s     , value) ;  // 8 values slice
  int32_t m1 = mask32_gt_f08(s +  8, value) ;  // 8 values slice
  m16 = ( m0 | (m1 << 8) ) ;
#endif
  return m16 ;
}
// build 16 bit mask from 16 float values (1 where s[x] < value, 0 elsewhere
STATIC uint32_t mask32_lt_f16(float *s, float value){
  uint32_t m16 ;
#if defined(__AVX512F__)
  __mmask16 m0 ;
  __m512 v0 = _mm512_loadu_ps(s) ;          // 16 values slice
  __m512 vc = _mm512_set1_ps(value) ;       // special value
  m0 = _mm512_cmplt_ps_mask(v0, vc) ;       // 16 bits mask ( s[] < value )
  m16 = m0 ;
#else
  int32_t m0 = mask32_lt_f08(s     , value) ;  // 8 values slice
  int32_t m1 = mask32_lt_f08(s +  8, value) ;  // 8 values slice
  m16 = ( m0 | (m1 << 8) ) ;
#endif
  return m16 ;
}
#endif

// build 32 bit mask from 32 values (1 where s[x] == value, 0 elsewhere
// s     [IN] : source array
// value [IN] : special value
// return 32 bit mask (LittleEndian style) in 32 bit integer
// LSB is associated with s[0]
STATIC uint32_t mask32_eq_w32(uint32_t *s, uint32_t value){
#if defined(__AVX512F__)
  // 16 value slices if AVX512 is available
  int32_t m0 = mask32_eq_w16(s     , value) ;
  int32_t m1 = mask32_eq_w16(s + 16, value) ;
  return ( m0 | (m1 << 16) ) ;
#else
  // 8 value slices otherwise
  int32_t m0 = mask32_eq_w08(s     , value) ;
  int32_t m1 = mask32_eq_w08(s +  8, value) ;
  int32_t m2 = mask32_eq_w08(s + 16, value) ;
  int32_t m3 = mask32_eq_w08(s + 24, value) ;
  return ( m0 | (m1 << 8) | (m2 << 16) | (m3 << 24) ) ;
#endif
}

#if defined(WITH_FLOAT_MASKS)
// build 32 bit mask from 32 float values (1 where s[x] > value, 0 elsewhere
STATIC uint32_t mask32_gt_f32(float *s, float value){
#if defined(__AVX512F__)
  // 16 value slices if AVX512 is available
  int32_t m0 = mask32_gt_f16(s     , value) ;
  int32_t m1 = mask32_gt_f16(s + 16, value) ;
  return ( m0 | (m1 << 16) ) ;
#else
  // 8 value slices otherwise
  int32_t m0 = mask32_gt_f08(s     , value) ;
  int32_t m1 = mask32_gt_f08(s +  8, value) ;
  int32_t m2 = mask32_gt_f08(s + 16, value) ;
  int32_t m3 = mask32_gt_f08(s + 24, value) ;
  return ( m0 | (m1 << 8) | (m2 << 16) | (m3 << 24) ) ;
#endif
}
// build 32 bit mask from 32 float values (1 where s[x] < value, 0 elsewhere
STATIC uint32_t mask32_lt_f32(float *s, float value){
#if defined(__AVX512F__)
  // 16 value slices if AVX512 is available
  int32_t m0 = mask32_lt_f16(s     , value) ;
  int32_t m1 = mask32_lt_f16(s + 16, value) ;
  return ( m0 | (m1 << 16) ) ;
#else
  // 8 value slices otherwise
  int32_t m0 = mask32_lt_f08(s     , value) ;
  int32_t m1 = mask32_lt_f08(s +  8, value) ;
  int32_t m2 = mask32_lt_f08(s + 16, value) ;
  int32_t m3 = mask32_lt_f08(s + 24, value) ;
  return ( m0 | (m1 << 8) | (m2 << 16) | (m3 << 24) ) ;
#endif
}
// build 32 bit mask from 32 float values (1 where s[x] >= value, 0 elsewhere
STATIC uint32_t mask32_ge_f32(float *s, float value){
  return (~ mask32_lt_f32(s, value)) ;   // >= ==> NOT <
}
// build 32 bit mask from 32 float values (1 where s[x] <= value, 0 elsewhere
STATIC uint32_t mask32_le_f32(float *s, float value){
  return (~ mask32_gt_f32(s, value)) ;   // <= ==> NOT >
}
#endif

// build mask array from n values (1 where s[x] == value, 0 elsewhere
// where s[0..n-1] == value, set bit i in mask to 1
// m    [OUT] : result 32 bit mask array
// s     [IN] : source array
// value [IN] : special value
// n     [IN] : number of values in source array
// opt   [IN] : options (see fst_mask.h)
// return number of values
// LSB is associated with s[0]
int32_t mask32_eq(uint32_t * restrict m, uint32_t * restrict s, uint32_t value, int n, int opt){
  (void) (opt) ;
  uint32_t negate = (opt & INVERT_MASK) ? (~0) : 0 ;
  int32_t n0 = 0 ;
  while(n > 31){                    // blocks of 32 values
    *m = mask32_eq_w32(s, value) ^ negate ;
    n0 += _mm_popcnt_u32(*m) ;
    s += 32 ; m++ ; n -= 32 ;
  }
  if(n > 0){                        // up to 31 values left
    uint32_t mask = 0 ;
    for(int i=0 ; i<31 ; i++){
      if(i == n) break ;
      if(s[i] == value){
        mask |= (1 << i) ;
      }
    }
    *m = mask ^ negate ;
    n0 += _mm_popcnt_u32(*m) ;
  }
  return n0 ;
}

// ======================================= compress and mask =======================================

// where s[0..31] != value, copy s[i] into destination array d
// d    [OUT] : destination array
// m    [OUT] : result 32 bit mask
// s     [IN] : source array
// value [IN] : special value
// return number of values copied from s into d, set m[0] to 32 bit mask value
STATIC int32_t compress_mask32_w32(uint32_t * restrict d, uint32_t * restrict m, uint32_t * restrict s, uint32_t value){
  uint32_t mask = mask32_eq_w32(s, value), count = 0 ;  // build 32 bit mask
  *m = mask ;
  if(mask == 0xFFFFFFFF) return 0 ;

  for(int i=0 ; i<32 ; i++){
    if( (mask & (1 << i)) == 0 ) { *d = s[i] ; d++ ; count++ ; }
  }
  return count ;
}
// special case of above if n < 32 (n == 32 O.K.)
STATIC int32_t compress_mask32_w31(uint32_t * restrict d, uint32_t * restrict m, uint32_t * restrict s, uint32_t value, int n){
  if(n == 0) return 0 ;                                  // nothing to do
  uint32_t mask = mask32_eq_w32(s, value), count = 0 ;  // build <= 32 bit mask
  *m = mask ;
  if( mask == (0xFFFFFFFF >> (32-n)) ) return 0 ;        // all relevant values == value

  for(int i=0 ; i<32 ; i++){
    if(i == n) break ;
    if( (mask & (1 << i)) == 0 ) { *d = s[i] ; d++ ; count++ ; }
  }
  return count ;
}

// where s[0..n-1] != value, copy s[i] into destination array d
// d    [OUT] : destination array
// m    [OUT] : result 32 bit mask array
// s     [IN] : source array
// value [IN] : special value
// n     [IN] : number of values in source array
// return number of values copied from s into d
// this function should work "in place" as destination array is at worst the same length as the source array
int32_t compress_mask32_w(uint32_t * restrict d, uint32_t * restrict m, uint32_t * restrict s, uint32_t value, int n, int opt){
  (void) (opt) ;
  int32_t total = 0 ;
  while(n > 31){                    // blocks of 32 values
    int32_t count = compress_mask32_w32(d, m, s, value) ;
    s += 32 ; d += count ; m++ ; n -= 32 ; total += count ;
  }
  if(n > 0){
    total += compress_mask32_w31(d, m, s, value, n) ;
  }
  return total ;
}

void print_mask32_2D(FILE *f, char *header, uint32_t *m, int ni, int nj){
  uint8_t mask[nj][ni] ;
  int col = 0, row = 0, ninj = ni*nj ;
  while(ninj > 0){
    for(int i=0 ; i<32 && i<ninj ; i++) {
      mask[row][col] = ((m[0] >> i) & 1) ;
      col++ ;
      if(col == ni){row++ ; col = 0; }
    }
    m++ ; ninj -= 32 ;
  }
  for(int j=nj-1 ; j>=0 ; j--){
    fprintf(f, "%s%3d ", header, j) ;
    for(int i=0 ; i<ni ; i++) { fprintf(f, "%1d", mask[j][i] ? 1 : 0) ; }
    fprintf(f, "\n") ;
  }
}

// ======================================= print_mask =======================================

// print mask in big endian style (LSB left)
void print_mask32(FILE *f, char *header, uint32_t *m, int n){
  fprintf(f, "%s0123456789ABCDEF0123456789ABCDEF\n", header) ;
  char bits[32] ;
  while(n > 0){
    fprintf(f, "%s", header) ;
    for(int i=0 ; i<32 ; i++){ bits[i] = ' ' ; }
    for(int i=0 ; i<32 && i<n ; i++) { bits[31-i] = ((m[0] >> i) & 1) ? '1' : '0' ; }
    for(int i=0 ; i<32        ; i++) { fprintf(f, "%c", bits[31-i]) ; } ;
    fprintf(f, " %8.8x\n", m[0]) ;
    n -= 32 ; m++ ;
  }
}

// ======================================= compress_store =======================================

// ZEN4 has a very slow _mm512_mask_compressstoreu_epi32, use _mm512_maskz_compress_epi32
// this should also be O.K. performance wise for Intel CPUs
#define ZEN4_SAFE

// this function may store up to 16 extra 32 bit words in dst in ZEN4_SAFE mode
// but dst should be large enough anyway as all 16 words could have to be stored
// copy from src[i] into dst[] where corresponding mask bit is 1
// dst  [OUT] : output array
// mask  [IN] : mask array
// src   [IN] : source array
// return number of useful values stored into dst
// mask bits are LittleEndian style, bit 0 is LSB
static int32_t compress_store_32(uint32_t * restrict dst, uint32_t mask, uint32_t * restrict src) {
//   if(mask == 0) return 0 ;
#if defined(__AVX512F__)
  __mmask16 m0 = mask & 0xFFFF, m1 = (mask >> 16) ;
  __m512i v0, v1 ;
  v0 = _mm512_loadu_epi32 (src) ;
  v1 = _mm512_loadu_epi32 (src + 16) ;
#if defined(ZEN4_SAFE)
  v0 = _mm512_maskz_compress_epi32(m0, v0) ;             // much faster on ZEN4, O.K. on Intel
  _mm512_storeu_epi32 (dst, v0) ;                        // may store up to 16 extra elements in dst
#else
  _mm512_mask_compressstoreu_epi32 (dst, m0, v0) ;       // very slow on ZEN4, O.K. on Intel
#endif
  dst += _mm_popcnt_u32(m0) ;
#if defined(ZEN4_SAFE)
  v1 = _mm512_maskz_compress_epi32(m1, v1) ;             // much faster on ZEN4, O.K. on Intel
  _mm512_storeu_epi32 (dst, v1) ;                        // may store up to 16 extra elements in dst
#else
  _mm512_mask_compressstoreu_epi32 (dst, m1, v1) ;       // very slow on ZEN4, O.K. on Intel
#endif
  return _mm_popcnt_u32(mask) ;
#else
//   if(mask == 0xFFFFFFFF) { for(int i=0 ; i<32 ; i++) { dst[i] = src[i] ; } ; return 32 ; } ;
  uint32_t* dst0 = dst ;
  for(int i=0 ; i<32 ; i++){
    if(mask & (1 << i)) *dst++ = src[i] ;
  }
  return (dst - dst0) ;
#endif
}
// copy from src[i] into dst[] where mask bit is 1
// variant of above if n <= 32
// dst  [OUT] : output array
// mask  [IN] : mask array
// src   [IN] : source array
// return number of useful values stored into dst
// mask bits are LittleEndian style, bit 0 is LSB
static int32_t compress_store_31(uint32_t* restrict dst, uint32_t mask, uint32_t* restrict src, int n) {
  if(n < 0 || n > 32) return -1 ;
  uint32_t* dst0 = dst ;
  for(int i=0 ; i<32 ; i++){
    if(i == n) break ;
    if(mask & (1 << i)) *dst++ = src[i] ;
  }
  return (dst - dst0) ;
}

// copy from src[i] into dst[] where mask bit is 1
// dst  [OUT] : output array
// mask  [IN] : mask array
// src   [IN] : source array
// n     [IN] : number of values in src
// return number of useful values stored into dst
// mask bits are LittleEndian style, bit 0 is LSB
int32_t compress_store(uint32_t* restrict dst, uint32_t *mask, uint32_t* restrict src, int n) {
  uint32_t* dst0 = dst ;
  while(n > 31){
    dst += compress_store_32(dst, mask[0], src) ;
    src += 32 ; mask++ ; n -=32 ;
  }
  if(n > 0){
    dst += compress_store_31(dst, mask[0], src, n) ;
  }
  return (dst - dst0) ;
}

// ======================================= expand_load =======================================

// dst  [OUT] : output array
// mask  [IN] : mask array
// src   [IN] : source array
// n     [IN] : number of values in src
// return number of values copied from src
// mask bits are LittleEndian style, bit 0 is LSB
static int32_t expand_load_32(uint32_t* restrict dst, uint32_t mask, uint32_t* restrict src, uint32_t value) {
#if defined(__AVX512F__)
  __m512i v0, v1, vc ;
  __mmask16 m0 = mask & 0xFFFF, m1 = mask >> 16 ;
  v0 = _mm512_maskz_expandloadu_epi32 (m0, src) ;
  vc = _mm512_set1_epi32(value) ;
  v1 = _mm512_mask_mov_epi32 (vc, m0, v0) ;
  _mm512_storeu_epi32 (dst, v1) ;
  src += _mm_popcnt_u32(m0) ;
  dst += 16 ;
  v0 = _mm512_maskz_expandloadu_epi32 (m1, src) ;
  v1 = _mm512_mask_mov_epi32 (vc, m1, v0) ;
  _mm512_storeu_epi32 (dst, v1) ;
  return _mm_popcnt_u32(mask) ;
#else
  uint32_t* src0 = src ;
  for(int i=0 ; i<32 ; i++){
    if(mask & (1 << i)){
      dst[i] = *src ; src++ ;
    }else{
      dst[i] = value ;
    }
  }
  return (src - src0) ;
#endif
}
// variant of above where n <= 32
static int32_t expand_load_31(uint32_t* restrict dst, uint32_t mask, uint32_t* restrict src, uint32_t value, int n) {
  if(n < 0 || n > 32) return -1 ;
  if(n == 0) return 0 ;             // nothing to do
  uint32_t* src0 = src ;
  for(int i=0 ; i<32 ; i++){
    if(i == n) break ;
    if(mask & (1 << i)){
      dst[i] = *src ; src++ ;
    }else{
      dst[i] = value ;
    }
  }
  return (src - src0) ;
}

int32_t expand_load(uint32_t* restrict dst, uint32_t *mask, uint32_t* restrict src, uint32_t value, int n) {
  uint32_t* src0 = src ;
  while(n > 31){
    src += expand_load_32(dst, mask[0], src, value) ;
    dst += 32 ;
    mask++ ;
    n -=32 ;
  }
  if(n > 0){
    src += expand_load_31(dst, mask[0], src, value, n) ;
  }
  return (src - src0) ;
}

// ======================================= RLE encoders =======================================

// #define DEBUG_STATS(CODE)  CODE
#define DEBUG_STATS(CODE)

// the following static vars are only used/updated for analysis purposes
static int32_t micro  = 0, small  = 0, large  = 0, xlarge  = 0, arb  = 0 ;
static int32_t micro_ = 0, small_ = 0, large_ = 0, xlarge_ = 0 ;
static int32_t token_no = 0 ;
static int32_t rle_1[34] ;

void rle1_stats(char *msg){
  fprintf(stderr, "%s : counts = ", msg) ;
  for(int i=0 ; i<16 ; i++) fprintf(stderr, "%d ", rle_1[i]) ;
  fprintf(stderr, "\n") ;
  for(int i=0 ; i<32 ; i++) rle_1[i] = 0 ;
}

void rle_stats(char *msg){
  if(token_no == 0) return ;
  fprintf(stderr, "%s : counts = %6d %6d %6d %6d %6d, pop = %6d %6d %6d %6d, total = %d, tokens = %d\n",
          msg, micro, small, large, xlarge, arb, micro_, small_, large_, xlarge_, micro_+small_+large_+xlarge_+arb, token_no) ;
  micro  = small  = large  = xlarge   = arb  = 0 ;
  micro_ = small_ = large_ = xlarge_  = 0 ;
  token_no = 0 ;
}

// partial encoding of a single byte repeat count
// byte  [IN] : byte to be repeated
// count [IN] : repeat count (up to 
// return byte/encoded token/length in bits of encoded token/residual repeat count
// in a rle_token struct
// in case of error, all members of the returned struc will be 0
// only bytes 0x00 and 0xFF are eligible for a repeat count
static rle_token _set_rle8_token_(uint8_t byte, uint32_t count){
  rle_token r = (rle_token) { 0, {0}, 0, 0} ;   // NULL TOKEN
  if(count == 0)     goto end ;       // ERROR : zero count
  if(count > 0xFFFF) goto end ;       // ERROR : count cannot use more than 16 bits
  r.byte = byte ;
  if(byte != 0x00 && byte != 0xFF){   // byte not eligible for repeat count
    r.code = byte ;                   // 0bbyyttee : 0 bit followed by byte
    r.bits = 9 ;                      // token needs 9 bits
    r.left = count - 1 ;              // count must be 1 for byte that cannot be repeated
DEBUG_STATS(arb++ ;)
    goto end ;
  }
// codes 000000000b or 011111111 will never be returned (used for special functions)
// 1010b or 1011b would be the returned code (0 or 1 repeated once)
  if(count < RLE_SMALL_OFFSET){           //  4 bit micro RLE count (1 - 2)
    r.code = ((byte == 0) ? RLE_MICRO_0 : RLE_MICRO_1) + (count - RLE_MICRO_OFFSET) ;
    r.bits = 4 ;
DEBUG_STATS(micro++ ; micro_ += count ;)
  }else if(count < RLE_LARGE_OFFSET){     //  8 bit small RLE count (3 - 18)
    r.code = ((byte == 0) ? RLE_SMALL_0 : RLE_SMALL_1) + (count - RLE_SMALL_OFFSET) ;
    r.bits = 8 ;
DEBUG_STATS(small++ ; small_ += count ;)
  }else if(count <= RLE_MAX_COUNT){       // 12 bit large RLE count (19 - 274)
    r.code = ((byte == 0) ? RLE_LARGE_0 : RLE_LARGE_1) + (count - RLE_LARGE_OFFSET) ;
    r.bits = 12 ;
DEBUG_STATS(large++ ; large_ += count ;)
  }else{                                  // > RLE_MAX_COUNT,  12 bit large RLE count (RLE_MAX_COUNT)
    r.code = ((byte == 0) ? RLE_LARGE_0 : RLE_LARGE_1) + (RLE_MAX_COUNT - RLE_LARGE_OFFSET) ;
    r.bits = 12 ;
    r.left = count - (RLE_MAX_COUNT) ;    // we have leftovers
DEBUG_STATS(xlarge++ ; xlarge_ += RLE_MAX_COUNT ;)
  }
end:
  return r ;
}
// partial encoding of a single nibble (4 bits) repeat count
static rle_token _set_rle4_token_(uint8_t byte, uint32_t count){
  rle_token r = (rle_token) { 0, {0}, 0, 0} ;   // NULL TOKEN
  if(count == 0)     goto end ;       // ERROR : zero count
  if(count > 0xFFFF) goto end ;       // ERROR : count cannot use more than 16 bits
  r.byte = byte ;
  if(byte != 0x0 && byte != 0xF){     // byte not eligible for repeat count
    r.code = byte ;                   // 0nibl : 0 bit followed by nibble
    r.bits = 5 ;                      // token needs 5 bits
    r.left = count - 1 ;              // count must be 1 for byte that cannot be repeated
DEBUG_STATS(arb++ ;)
    goto end ;
  }
// codes 00000b or 01111 will never be returned (used for special functions)
// 1010b or 1011b would be the returned code (0 or 1 repeated once)
  if(count < RLE_SMALL_OFFSET){           //  4 bit micro RLE count (1 - 2)
    r.code = ((byte == 0) ? RLE_MICRO_0 : RLE_MICRO_1) + (count - RLE_MICRO_OFFSET) ;
    r.bits = 4 ;
DEBUG_STATS(micro++ ; micro_ += count ;)
  }else if(count < RLE_LARGE_OFFSET){     //  8 bit small RLE count (3 - 18)
    r.code = ((byte == 0) ? RLE_SMALL_0 : RLE_SMALL_1) + (count - RLE_SMALL_OFFSET) ;
    r.bits = 8 ;
DEBUG_STATS(small++ ; small_ += count ;)
  }else if(count <= RLE_MAX_COUNT){       // 12 bit large RLE count (19 - 274)
    r.code = ((byte == 0) ? RLE_LARGE_0 : RLE_LARGE_1) + (count - RLE_LARGE_OFFSET) ;
    r.bits = 12 ;
DEBUG_STATS(large++ ; large_ += count ;)
  }else{                                  // > RLE_MAX_COUNT,  12 bit large RLE count (RLE_MAX_COUNT)
    r.code = ((byte == 0) ? RLE_LARGE_0 : RLE_LARGE_1) + (RLE_MAX_COUNT - RLE_LARGE_OFFSET) ;
    r.bits = 12 ;
    r.left = count - (RLE_MAX_COUNT) ;    // we have leftovers
DEBUG_STATS(xlarge++ ; xlarge_ += RLE_MAX_COUNT ;)
  }
end:
  return r ;
}

// partial encoding of a single byte repeat count
// byte  [IN] : byte to be repeated
// count [IN] : repeat count (up to 
// return byte/encoded token/length in bits of encoded token/residual repeat count
// in a rle_token struct
// in case of error, all members of the returned struc will be 0
rle_token set_rle8_token(uint8_t byte, uint32_t count){
  return _set_rle8_token_(byte, count) ;
}
rle_token set_rle4_token(uint8_t byte, uint32_t count){
  return _set_rle4_token_(byte, count) ;
}
// partial encoding of a single byte repeat count
// byte      [IN] : byte to be repeated
// count     [IN] : repeat count (MUST BE <= 0xFF)
// stream [INOUT] : bit stream to receive encoded data
// returns the total number of bits used for encoding
static int32_t _put_rle8_count_(uint8_t byte, uint32_t count, bitstream *stream){
  int32_t totbits = 0 ;
  while(count > 0){
    rle_token r = _set_rle8_token_(byte, count) ;
    uint32_t code = r.code ;
    STREAM_PUT_NBITS(*stream, code, r.bits) ;
DEBUG_STATS(token_no++ ;)
    count = r.left ;
    totbits += r.bits ;
  }
  return totbits ;
}
static int32_t _put_rle4_count_(uint8_t byte, uint32_t count, bitstream *stream){
  int32_t totbits = 0 ;
  while(count > 0){
    rle_token r = _set_rle4_token_(byte, count) ;
    uint32_t code = r.code ;
    STREAM_PUT_NBITS(*stream, code, r.bits) ;
DEBUG_STATS(token_no++ ;)
    count = r.left ;
    totbits += r.bits ;
  }
  return totbits ;
}

// encode a single byte repeat count
// byte      [IN] : byte to be repeated
// count     [IN] : repeat count
// stream [INOUT] : bit stream to receive encoded data
// returns the total number of bits used for encoding
// if count == 0, put end of sequence code into stream
int32_t put_rle8_count(uint8_t byte, uint32_t count, bitstream *stream){
  int32_t totbits = 0 ;

  if(count == 0){
    byte =  byte ? 0xFF : 0 ;             // end of sequence byte can only be 0x00 or 0xFF
    STREAM_PUT_NBITS(*stream, byte, 9) ;  // end of sequence code (0 bit followed by 8 bit byte)
    return 9 ;
  }

  while(count > RLE_MAX_COUNT){
    totbits += _put_rle8_count_(byte, RLE_MAX_COUNT, stream) ;
    count -= RLE_MAX_COUNT ;
  }
  if(count > 0) totbits += _put_rle8_count_(byte, count, stream) ;

  return totbits ;
}
int32_t put_rle4_count(uint8_t byte, uint32_t count, bitstream *stream){
  int32_t totbits = 0 ;

  if(count == 0){
    byte =  byte ? 0xF : 0 ;              // end of sequence byte can only be 0x0 or 0xF
    STREAM_PUT_NBITS(*stream, byte, 5) ;  // end of sequence code (0 bit followed by 8 bit byte)
    return 5 ;
  }

  while(count > RLE_MAX_COUNT){
    totbits += _put_rle4_count_(byte, RLE_MAX_COUNT, stream) ;
    count -= RLE_MAX_COUNT ;
  }
  if(count > 0) totbits += _put_rle4_count_(byte, count, stream) ;

  return totbits ;
}

// bit stream layout for rle8_encode :
// code code ... code end_code
// code format :
//            0b0xxxxxxxx     byte other than 0x00 or 0xFF  ( 9 bits)
//            0b101N          0xOO repeated N+1 times       ( 4 bits) (1 -> 2)
//            0b110N          0xFF repeated N+1 times       ( 4 bits) (1 -> 2)
//            0b1001NNNN      0xOO repeated N+3 times       ( 8 bits) (3 -> 18)
//            0b1110NNNN      0xFF repeated N+3 times       ( 8 bits) (3 -> 18)
//            0b1000NNNNNNNN  0xOO repeated N+19 times      (12 bits) (19 -> 274)
//            0b1111NNNNNNNN  0xFF repeated N+19 times      (12 bits) (19 -> 274)
// end_code : 0b000000000   (9 bits set to 0)
// only bytes 0x00 and 0xFF are eligible for a repeat count
// if the repeat count is larger than 274 (19+255), multiple repeat codes are emitted
//
// encode a mask array, run length encoding of 8 bit elements (bytes)
// mask      [IN] : mask byte array
// n         [IN] : number of mask bits
// stream [INOUT] : bit stream to receive encoded data
// returns the total number of bits used for encoding
// an end of sequence code is added to the stream
int32_t rle8_encode(uint8_t * restrict mask, int32_t n, bitstream * restrict stream){
  uint32_t old = 0xFFFF ;   // impossible previous byte
  uint32_t count = 0 ;      // no count
  uint32_t totbits = 0 ;
  n = (n+7) / 8 ;
  while(n > 0){
    uint32_t current = mask[0] ;
    if(current == old){     // same as previous byte, bump count
      count++ ;
    }else{
      if(count > 0){        // emit count
        totbits += put_rle8_count(old, count, stream) ;
      }
      old = current ;       // set previous byte to current byte
      count = 1 ;           // reset count
    }
    n-- ;
    mask++ ;                // point to next mask byte
  }
  if(count > 0) totbits += put_rle8_count(old, count, stream) ;
  TERMINATE_RLE8_STREAM(stream) ;
  return totbits ;
}

// bit stream layout for rle4_encode :
// code code ... code end_code
// code format :
//            0b0xxxx         nibble other than 0x0 or 0xF  ( 5 bits)
//            0b101N          0xO repeated N+1 times        ( 4 bits) (1 -> 2)
//            0b110N          0xF repeated N+1 times        ( 4 bits) (1 -> 2)
//            0b1001NNNN      0xO repeated N+3 times        ( 8 bits) (3 -> 18)
//            0b1110NNNN      0xF repeated N+3 times        ( 8 bits) (3 -> 18)
//            0b1000NNNNNNNN  0xO repeated N+19 times       (12 bits) (19 -> 274)
//            0b1111NNNNNNNN  0xF repeated N+19 times       (12 bits) (19 -> 274)
// end_code : 0b00000      (5 bits set to 0)
// only nnibbles 0x0 and 0xF are eligible for a repeat count
// if the repeat count is larger than 274 (19+255), multiple repeat codes are emitted
//
// encode a mask array, run length encoding of 4 bit elements (nibbles)
// mask      [IN] : mask byte array
// n         [IN] : number of mask bits
// stream [INOUT] : bit stream to receive encoded data
// returns the total number of bits used for encoding
// an end of sequence code is added to the stream
int32_t rle4_encode(uint8_t * restrict mask, int32_t n, bitstream * restrict stream){
  uint32_t old = 0xFFFF ;   // impossible previous byte
  uint32_t count = 0 ;      // no count
  uint32_t totbits = 0, current ;
  n = (n+3) / 4 ;           // number of nibbles
//   while(n > 0){
  for(int i=0 ; i<n ; i++){
    if(i&1){
      current = mask[0] >> 4 ;     // get upper nibble
      mask++ ;                     // point to next mask byte
    }else{
      current = mask[0] & 0xF ;    // get lower nibble
    }
    if(current == old){     // same as previous byte, bump count
      count++ ;
    }else{
      if(count > 0){        // emit count
        totbits += put_rle4_count(old, count, stream) ;
      }
      old = current ;       // set previous byte to current byte
      count = 1 ;           // reset count
    }
  }
  if(count > 0) totbits += put_rle4_count(old, count, stream) ;
  TERMINATE_RLE4_STREAM(stream) ;
  return totbits ;
}

#if 0
static void printBits(size_t const size, void const * const ptr)
{
  uint32_t *b = (uint32_t*) ptr;
  uint32_t c = *b ;
  for (int i = size-1; i >= 0; i--)  fprintf(stderr, "%c", (c & (1 << i)) ? '1' : '0') ;
}
#endif
//
// emit_count_12 repeat count encoding
// 0b               (N = 1) [ 1.. 2]
// 10bb             (N = 2) [ 3.. 6]
// 110bbb           (N = 3) [ 7..14]
// 1110bbbb         (N = 4) [15..30]
// 1....10b.....b
// <- N -><- N -> (N-1 bits set to 1, 1 bit set to 0, N bits for repeat count
// repeat count = (2^N) - 1 + [ 0 .. (2^N) -1 ]
//
static uint32_t emit_count_12(uint32_t count,  bitstream *stream){
  uint32_t bits = 32 - __builtin_clz((count+1)/2) ;
  uint32_t token1 = ( ~(0xFFFFFFFF << (bits-1)) ) << 1 ;
  uint32_t offset = ~(0xFFFFFFFF << bits) ;
  uint32_t token2 = count - offset ;
  STREAM_PUT_NBITS(*stream, token1, bits) ;     // insert repeat count header
  STREAM_PUT_NBITS(*stream, token2, bits) ;     // insert count - offset
DEBUG_STATS(rle_1[bits]++ ;)                    // collect stats
  return (bits * 2) ;                           // bits written into stream
}
//
// bit stream layout for Run Length Encoding of 2 bit elements :
// - BB       2 bit value eligible for repeat count (one of 00 01 10 11)
// - BHW      8/16/24/32 bits, number of encoded bit pairs
// - sequence of elements, either
//    XX      2 bit value (other than the eligible value)
//   or
//    BBr...r repeatable value followed by repeat count (see above)
// - BHW      8/16/24/32 bits, number of bits needed to encode source
//
// NOTE : the mask is expected in LITTLE ENDIAN mode (right to left)
//        the first encoded 2 bit value will be the LSBs of mask[0] (bits 0 and 1)
//        the 4 possible tokens are 00 01 10 11, only 1 of which can receive a repeat count
//        the encoded bit stream is BIG ENDIAN (left to right encoding)
//
// encode a mask array, Run Length Encoding of 2 bit elements
// mask_     [IN] : mask byte array
// n         [IN] : number of mask bit pairs to encode
// stream [INOUT] : bit stream to receive encoded data
// rrep      [IN] : value that can get a repeat count (one of 00 01 10 11)
// returns the total number of bits used for encoding, -1 in case of error
int32_t rle2_encode(void * restrict mask_, int32_t n, bitstream * restrict stream, uint32_t rrep){
  uint32_t *mask = (uint32_t *)mask_ ;
  if(n <= 0) return -1 ;                             // invalid count
  if(rrep > 3) return -1 ;                          // invalid repeat target
  (void) (stream) ;
  uint32_t putbits = 0, count = 0, mbits = 0 ;

  STREAM_PUT_NBITS(*stream, rrep, 2) ;              // 2 bit value eligible for repeat counts
  putbits += 2 ;                                    // update output bit counter
  STREAM_PUT_BHW(*stream, n, mbits) ;               // number of 2 bit elements
  putbits += mbits ;                                // update output bit counter
  uint32_t t2 = rrep | (rrep << 2), t4 = t2 | (t2 << 4), t8 = t4 | (t4 << 8), tf = t8 | (t8 << 16) ;
#define NEW_STYLE
#if defined(NEW_STYLE)
  n = n + n ;                                       // number of bits to encode (2 x number of bit pairs)
  while(n > 0){
    uint32_t mask0 = mask[0] ;
    uint32_t tok = mask0 ^ tf ;                     // transform sequence of rep into sequence of 0b00
    int32_t valid = (n > 32) ? 32 : n ;             // number of valid bits in mask0 (even number)
    mask++ ;
    while(valid > 0){
      uint32_t bitpair = (mask0 & 3) ;              // next bit pair
      // count trailing zeroes, force to even value, repeat count will be half of result
      int32_t reps = ( (tok == 0) ? 32 : __builtin_ctz(tok) & (~1) ) ;
      if(bitpair == rrep){                          // bit pair that can be repeated
        reps = (reps > valid) ? valid : reps ;      // reps cannot exceed valid
        count += (reps >> 1) ;                      // update repeat count

      }else{                                        // bit pair that cannot be repeated
        if(count != 0){                             // write rrep and repeat count into stream
          STREAM_PUT_NBITS(*stream, rrep, 2) ;
          putbits += 2 ;                            // update output bit counter
          uint32_t tbits = emit_count_12(count, stream) ;
          putbits += tbits ;                        // emit repeat count, update output bit counter
        }
        count = 0 ;                                 // reset repeat count to 0
        reps = 2 ;                                  // 2 bits processed from mask0 and tok
        STREAM_PUT_NBITS(*stream, bitpair, 2) ;     // write bit pair into stream
        putbits += 2 ;                              // update output bit counter
      }   // (bitpair == rrep)
        mask0 >>= reps ;                            // eliminate processed bits from mask0 and tok
        tok   >>= reps ;
        valid -= reps ;                             // update valid bits count
    }
    n -= 32 ;                                       // update processed mask bits counter
#else    // new style
  while(n > 0){
    uint32_t mask0 = mask[0], valid = (n > 15) ? 16 : n ;  // number of valid 2 bit mask elements
    mask++ ;
    for(uint32_t i=0 ; i<valid ; i++){
      uint32_t bitpair = (mask0 & 3) ;
      if(bitpair == rrep){                          // bit pair value that can be repeated
        uint32_t tok = mask0 ^ tf ;                 // transform rep sequences into 0b00 sequences
        uint32_t reps = ( (tok == 0) ? (valid*2) : (__builtin_ctz(tok) >> 1) ) ;  // count trailing zeroes, divide by 2
        reps = (i+reps > valid) ? valid-i : reps ;  // i + reps cannot exceed valid
        count += reps ;                             // bump count by number of repetitions
        i += (reps - 1) ;                           // bump loop index
        mask0 >>= (reps + reps) ;                   // remove processed bit pairs
      }else{
        if(count > 0){                              // write value and repeat count into stream
          STREAM_PUT_NBITS(*stream, rrep, 2) ;
          putbits += 2 ;                            // update output bit counter
          uint32_t tbits = emit_count_12(count, stream) ;
          putbits += tbits ;                        // emit repeat count, update output bit counter
          count = 0 ;                               // reset repeat count to 0
        }
        mask0 >>= 2 ;
        STREAM_PUT_NBITS(*stream, bitpair, 2) ;     // write bit pair into stream
        putbits += 2 ;                              // update output bit counter
      }
    }
    n -= 16 ;                                       // update processed mask bits counter
#endif    // new style
  }
  if(count > 0){                                    // in case last bit pair was rrep
    STREAM_PUT_NBITS(*stream, rrep, 2) ;
    putbits += 2 ;                                  // update output bit counter
    uint32_t tbits = emit_count_12(count, stream) ;
    putbits += tbits ;                              // emit repeat count, update output bit counter
  }
  STREAM_PUT_BHW(*stream, putbits, mbits) ;         // number of bits used for encoding
  putbits += mbits ;                                // update output bit counter
  return putbits ;
}
//
// bit stream encoding for Run Length Encoding of 1 bit tokens
// bit stream layout :
// B                1 bit , 0 if bit sequence to be encoded starts with 0, 1 if it starts with 1
// BHW              8/16/24/32 bits, number of source bits encoded
// alternated repeat counts 1s, 0s, 1s, ...  or 0s, 1s, 0s, ...  (variable number of bits for repeat counts)
// BHW              8/16/24/32 bits, number of bits needed to encode source
//
// NOTE : the mask is expected in LITTLE ENDIAN mode (right to left)
//        the first encoded bit will be the LSB of mask[0]
//        the encoded bit stream is BIG ENDIAN (left to right encoding)
//
// encode a mask array, run length of 1 bit elements
// mask      [IN] : mask byte array
// n         [IN] : number of mask bits to encode
// stream [INOUT] : bit stream to receive encoded data
// returns the total number of bits used for encoding
int32_t rle1_encode(uint32_t * restrict mask, int32_t n, bitstream * restrict stream){
  if(n <= 0) return 0 ;
  uint32_t nmask = n ;
  int32_t last = (n & 31) ? (n & 31) : 32 ;   // number of valid bits in last token
  uint32_t totbits = 0, count = 1, avail = 0, token, putbits = 0, bits = 0 ;
  n = (n + (8 * sizeof(int32_t)) - 1) / (8 * sizeof(int32_t)) ;    // size of mask in 32 bit units
  uint32_t *limit = mask + n, *out = mask ;
  uint32_t target = mask[0] & 1 ;             // get first bit to encode (LSB of mask[0])
  uint32_t mode = target ? 0xFFFFFFFF : 0 ;   // encoding 0s or 1s
  STREAM_PUT_NBITS(*stream, target, 1) ;
  putbits += 1 ;
  STREAM_PUT_BHW(*stream, nmask, bits) ;
  putbits += bits ;

  while((count > 0) && (totbits < nmask)){    // make sure the total count never exceeds nmask
    count = 0 ;
    while(1){
      if(avail == 0){                         // need new source bits ?
        if(out >= limit) break ;              // no more source data is available
        token = *out ; out++ ;                // get next mask data
        avail = (out == limit) ? last : 32 ;  // last mask word may have less than 32 valid bits
      }
      target = token ^ mode ;                 // invert if we are checking for a sequence of 1s
      // count trailing 0s ("avail" if target is 0)
      uint32_t count0 = (target == 0) ? avail : __builtin_ctz(target) ;
      avail -= count0 ;                       // bump down available bit count
      token >>= count0 ;                      // get rid of counted bits
      count += count0 ;                       // bump local count
      if(count0 == 0 || avail > 0) break ;    // end of bit sequence
    }
    totbits += count ;                        // bump counter for bits analyzed
    if(count > 0){
//       bits = 32 - __builtin_clz((count+1)/2) ;
//       uint32_t token1 = ( ~(0xFFFFFFFF << (bits-1)) ) << 1 ;
//       uint32_t offset = ~(0xFFFFFFFF << bits) ;
//       uint32_t token2 = count - offset ;
//       STREAM_PUT_NBITS(*stream, token1, bits) ;     // insert repeat count header
//       STREAM_PUT_NBITS(*stream, token2, bits) ;     // insert count - offset
//       putbits += (bits * 2) ;                       // bump bits sent to stream counter
      putbits += emit_count_12(count, stream) ;  // emit repeat count
    }
    mode = ~mode ;                            // invert encoding target (0s or 1s)
  }
  // store number of bits used to encode data (will be checked by decoder)
  STREAM_PUT_BHW(*stream, putbits, bits) ;
  putbits += bits ;
  return putbits ;   // total number of bits used for encoding
}

// ======================================= RLE decoders =======================================

// decode byte repeat counts
// stream [INOUT] : bit stream containing encoded data
// return rle_token struct
// if an end of sequence code is detected, a count of 0 is returned
rle_token get_rle8_token(bitstream *stream){
  rle_token r = (rle_token) { 0, 0, 0, 0} ;
  uint32_t bits ;
  STREAM_PEEK_NBITS(*stream, bits, 4) ;
  if(0 == (bits >> 3)){                   // byte transmitted "as is" with no repeat count
    STREAM_FAST_GET_NBITS(*stream, bits, 9) ;
    if(bits == 0){
      DEBUG_STATS( fprintf(stderr, "END marker detected\n"); )
      goto end ;
    }
//     if(bits == 0xFF) bits = 0 ;        // 000000000 or 011111111 are equivalent
    r.bits = 9 ;
    r.code = r.byte = bits ;
    r.count = (bits == RLE8_END) ? 0 : 1 ;    // count is set to 0 for terminating code
DEBUG_STATS(arb++ ;)
  }else{
    r.byte = (bits & 0x4) ? 0xFF : 0x00 ;  // 11xx is a repeat count for 0xFF, 10xx is a repeat count for 0x00
    bits &= 0x7 ;
    uint32_t token = 0 ;
    switch(bits){
      case 0b010:    // 1010b RLE_MICRO_0 (0 repeated once)
      case 0b011:    // 1011b RLE_MICRO_0 (0 repeated twice)
      case 0b100:    // 1100b RLE_MICRO_1 (FF repeated once)
      case 0b101:    // 1101b RLE_MICRO_1 (FF repeated twice)
        STREAM_FAST_GET_NBITS(*stream, token, 4) ;
        r.count = 1 + (token & 1) ;
        r.bits = 4 ;
DEBUG_STATS(micro++ ; micro_ += r.count ;)
        break ;
      case 0b001:    // 1001b RLE_SMALL_0
      case 0b110:    // 1110b RLE_SMALL_1
        STREAM_FAST_GET_NBITS(*stream, token, 8) ;
        r.count = 3 + (token & 0xF) ;
        r.bits = 8 ;
DEBUG_STATS(small++ ; small_ += r.count ;)
        break ;
      case 0b000:    // 1000b RLE_LARGE_0
      case 0b111:    // 1111b RLE_LARGE_1
        STREAM_FAST_GET_NBITS(*stream, token, 12) ;
        r.count = 19 + (token & 0xFF) ;
        r.bits = 12 ;
DEBUG_STATS(large++ ; large_ += r.count ;)
        break ;
    }
    r.code = token ;
  }
end:
  return r ;
}
// decode nibble(4 bit) repeat counts
// stream [INOUT] : bit stream containing encoded data
// return rle_token struct
// if an end of sequence code is detected, a count of 0 is returned
rle_token get_rle4_token(bitstream *stream){
  rle_token r = (rle_token) { 0, 0, 0, 0} ;
  uint32_t bits ;
  STREAM_PEEK_NBITS(*stream, bits, 4) ;
  if(0 == (bits >> 3)){                   // byte transmitted "as is" with no repeat count
    STREAM_FAST_GET_NBITS(*stream, bits, 5) ;
    if(bits == 0){
      DEBUG_STATS( fprintf(stderr, "END marker detected\n"); )
      goto end ;
    }
//     if(bits == 0xF) bits = 0 ;        // 00000 or 01111 are equivalent
    r.bits = 5 ;
    r.code = r.byte = bits ;
    r.count = (bits == RLE4_END) ? 0 : 1 ;    // count is set to 0 for terminating code
DEBUG_STATS(arb++ ;)
  }else{
    r.byte = (bits & 0x4) ? 0xF : 0x0 ;    // 11xx is a repeat count for 0xF, 10xx is a repeat count for 0x0
    bits &= 0x7 ;
    uint32_t token = 0 ;
    switch(bits){
      case 0b010:    // 1010b RLE_MICRO_0 (0 repeated once)
      case 0b011:    // 1011b RLE_MICRO_0 (0 repeated twice)
      case 0b100:    // 1100b RLE_MICRO_1 (F repeated once)
      case 0b101:    // 1101b RLE_MICRO_1 (F repeated twice)
        STREAM_FAST_GET_NBITS(*stream, token, 4) ;
        r.count = 1 + (token & 1) ;
        r.bits = 4 ;
DEBUG_STATS(micro++ ; micro_ += r.count ;)
        break ;
      case 0b001:    // 1001b RLE_SMALL_0
      case 0b110:    // 1110b RLE_SMALL_1
        STREAM_FAST_GET_NBITS(*stream, token, 8) ;
        r.count = 3 + (token & 0xF) ;
        r.bits = 8 ;
DEBUG_STATS(small++ ; small_ += r.count ;)
        break ;
      case 0b000:    // 1000b RLE_LARGE_0
      case 0b111:    // 1111b RLE_LARGE_1
        STREAM_FAST_GET_NBITS(*stream, token, 12) ;
        r.count = 19 + (token & 0xFF) ;
        r.bits = 12 ;
DEBUG_STATS(large++ ; large_ += r.count ;)
        break ;
    }
    r.code = token ;
  }
end:
DEBUG_STATS(token_no++ ;)
  return r ;
}

// decode RLE stream (8 bit elements)
// mask     [OUT] : decoded mask array
// nmax      [IN] : max number of decoded mask bits
// stream [INOUT] : bit stream representing RLE encoded mask array
// return number of bytes decoded (-1 in case of error)
int32_t rle8_decode(uint8_t * restrict mask, int32_t nmax, bitstream * restrict stream){
  bitstream stream_save = *stream ;          // save stream state
  int32_t count = 0, totbits = 0, nrep ;

  rle_token code = get_rle8_token(stream) ;   // get first token
  totbits = code.bits ;
  // loop until END marker is detected
  while(code.count > 0){                     // count is 0 for END marker
    nrep = code.count ;                      // repeat count for this token
    count += nrep ;                          // bump total count
    if(count > nmax) goto fail ;             // error, excess count
    for(int i=0 ; i<nrep ; i++) {            // copy byte into mask according to repeat count
      mask[i] = code.byte ;
    }
    mask += nrep ;                           // bump mask pointer
    code = get_rle8_token(stream) ;           // get next token
    totbits += code.bits ;
  }
  return count ;                             // total byte count

fail:
  *stream = stream_save ;                    // restore stream state in case of error
  return -1 ;
}
// decode RLE stream (4 bit elements)
// mask     [OUT] : decoded mask array
// nmax      [IN] : max number of decoded mask bits
// stream [INOUT] : bit stream representing RLE encoded mask array
// return number of nibbles decoded (-1 in case of error)
int32_t rle4_decode(uint8_t * restrict mask, int32_t nmax, bitstream * restrict stream){
  bitstream stream_save = *stream ;          // save stream state
  int32_t count = 0, totbits = 0, nrep, low_nibble = 1 ;

  nmax *= 2 ;                                // convert into nibbles (4 bits)
  rle_token code = get_rle4_token(stream) ;  // get first token
  totbits = code.bits ;
  // loop until END marker is detected
  while(code.count > 0){                     // count is 0 for END marker
    nrep = code.count ;                      // repeat count for this token
    count += nrep ;                          // bump total count
    if(count > nmax) goto fail ;             // error, excess count
    for(int i=0 ; i<nrep ; i++) {            // copy nibble into mask according to repeat count
      if(low_nibble){
        mask[0] = code.byte & 0xF ;          // set mask value to lower nibble
      }else{
        mask[0] |= ((code.byte & 0xF) << 4) ;  // add upper nibble to previous lower nibble
        mask++ ;
      }
      low_nibble = 1 - low_nibble ;          // alternate low/high nibble
    }
    code = get_rle4_token(stream) ;          // get next token
    totbits += code.bits ;
  }
  return count ;                             // total nibble count

fail:
  *stream = stream_save ;                    // restore stream state in case of error
  return -1 ;
}

// see rle2_encode for encoded stream layout
//
// decode RLE stream (2 bit elements)
// mask_    [OUT] : decoded mask array
// npair     [IN] : max number of bit pairs to decode from stream
// stream [INOUT] : bit stream representing RLE encoded mask array
// return number of bit pairs inserted into the mask array (negative value or zero in case of error)
// NOTE : storing into the mask array is done the LITTLE ENDIAN way (first bit is LSB of mask[0])
int32_t rle2_decode(void * restrict mask_, int32_t npair, bitstream * restrict stream){
  uint32_t *mask = (uint32_t *)mask_ ;
  uint32_t maskpairs = 0, rrep, getbits = 0, mbits, nelem, nmask, npairs ;
  int32_t valid = 0 ;       // number of valid bits in accum
  uint64_t accum = 0 ;      // temporary accumulator for mask bits
  uint64_t token64 = 0 ;    // used for insertion into mask
  bitstream stream0 = *stream ;

  if(mask == NULL || stream == NULL || npair < 0 ) goto fail ;

  STREAM_GET_NBITS(*stream, rrep, 2) ;            // 2 bit element eligible for repeat counts
  STREAM_GET_BHW(*stream, nelem, mbits) ;         // expected number of 2 bit elements
  npairs = npair ;
  npairs = (npairs > nelem) ? nelem : npairs ;
  if(nelem > npairs) goto fail ;                  // destination mask array is too small
// fprintf(stderr, "rle2_decode : nelem = %d, npairs = %d\n", nelem, npairs) ;
  // while all needed bits have been extracted from stream and mask has been properly filled
  getbits = 2 + mbits ;
  maskpairs = 0 ;
  nmask = nelem ;
  uint64_t t1 = rrep, t2 = t1 | (t1 << 2), t4 = t2 | (t2 << 4), t8 = t4 | (t4 << 8), t16 = t8 | (t8 << 16) ;
  while(maskpairs < nmask){
    uint32_t bpair, token1, token2 ;
    STREAM_GET_NBITS(*stream, bpair, 2) ;                   // get bit pair
    getbits += 2 ;

    if(bpair == rrep){                                      // a repeat count will follow the repeatable bpair
      STREAM_PEEK_NBITS(*stream, bpair, 32) ;
      // count leading ones by complementing and counting leading zeroes, then add 1 to account for 0 following sequence of 1s
      uint32_t tbits = __builtin_clz(~bpair) + 1 ;          // get number of bits used for encoded repeat count
      STREAM_GET_NBITS(*stream, token1, tbits) ;            // skip preamble bits
      STREAM_GET_NBITS(*stream, token2, tbits) ;            // get encoded repeat count
      uint32_t offset = ~(0xFFFFFFFF << tbits) ;            // encoding offset for repeat count of tbits bits
      token2 += offset ;                                    // add offset to get real repeat count
      getbits += (2 * tbits) ;                              // extracted bits
//       if(maskpairs+token2 > nmask) token2 = nmask - maskpairs ;
      maskpairs += token2 ;                                 // bump mask bits count (bit pairs)
      while(token2 >15){                                    // insert 16 bit pairs into accumulator (right to left)
        if(valid > 32){ mask[0] = accum ; valid -= 32 ; accum >>= 32 ; mask++ ; }  // room enough for 32 bits
        accum |= (t16 << valid) ; valid += 32 ;
        token2 -= 16 ;
      }
      if(valid > 32){ mask[0] = accum ; valid -= 32 ; accum >>= 32 ; mask++ ; }    // room enough for 32 bits
      for(uint32_t i=0 ; i<token2 ; i++){                   // repeat bpair (up to 15 times, 30 bits max)
        accum |= (t1 << valid) ; valid += 2 ;               // insert a single bit pair into accumulator (right to left)
      }
    }else{                                                  // non repeatable bpair
      token64 = bpair ;                                     // bit pair to insert
      if(valid > 32){ mask[0] = accum ; valid -= 32 ; accum >>= 32 ; mask++ ; }    // room enough for 32 bits
      accum = accum | (token64 << valid) ;                  // insert bit pair into accumulator (right to left)
      valid += 2 ;
      maskpairs++ ;                                         // inserted 2 bits (1 pair)
    }
  }
  // store leftovers
  if(valid > 32){ mask[0] = accum ; valid -= 32 ; accum >>= 32 ; mask++ ; }
  if(valid > 0) mask[0] = accum ;
  // get and check number of bits used to encode data (stored at end of stream by encoder)
  uint32_t expected, bitse ;
  STREAM_GET_BHW(*stream, expected, bitse) ;
  if(bitse == 0) goto fail ;
  if(getbits != expected){     // OOPS ! encoding/decoding mismatch
    fprintf(stderr, "getbits = %d, expected = %u, bitse = %d\n", getbits, expected, bitse) ;
    goto fail ;
  }
// fprintf(stderr, "rle2_decode : maskpairs = %d, npairs = %d, nmask = %d\n", maskpairs, npairs, nmask) ;
  return maskpairs ;

fail:
fprintf(stderr, "rle2_decode : ERROR\n");
  *stream = stream0 ;
//   maskpairs = (maskpairs == 0) ? 0x7FFFFFFF : maskpairs ;
  return -maskpairs ;
}

// see rle1_encode for encoded stream layout
//
// decode RLE stream (1 bit elements)
// mask     [OUT] : decoded mask array
// nbits     [IN] : number of bits to decode from stream
// stream [INOUT] : bit stream representing RLE encoded mask array
// return number of bits inserted into the mask array (negative value in case of error)
// NOTE : storing into the mask array is done the LITTLE ENDIAN way (first bit is LSB of mask[0])
int32_t rle1_decode(uint32_t * restrict mask, int32_t nbits, bitstream * restrict stream){
  bitstream stream0 = *stream ;
  int32_t getbits = 0 ;     // cumulative number of bits extracted from stresm
  int32_t maskbits = 0 ;    // cumulative number of bits stored into mask
  int32_t valid = 0 ;       // number of valid bits in accum
  uint64_t accum = 0 ;      // temporary accumulator for mask bits
  uint64_t insert64 ;       // all 0s or all 1s according to bit inserted
  uint64_t token64 ;        // used for insertion
  uint32_t mode, bits2 ;
  STREAM_GET_NBITS(*stream, mode, 1) ;      // start with 0s or 1s ?
  insert64 = mode ? (~0L) : 0L ;            // set all bits of insert64 to mode
  getbits += 1 ;
  int32_t nmask ;           // expected number of decoded mask bits
  STREAM_GET_BHW(*stream, nmask, bits2) ;
  getbits += bits2 ;

  // while all needed bits have been extracted from stream and mask has been properly filled
  while((getbits < nbits) && (maskbits < nmask)){
    uint32_t tbits, token, token1, token2 ;
    STREAM_PEEK_NBITS(*stream, token, 32) ;
    tbits = __builtin_clz(~token) + 1 ;
DEBUG_STATS(rle_1[tbits]++ ;) // collect statistics
    STREAM_GET_NBITS(*stream, token1, tbits) ;
    STREAM_GET_NBITS(*stream, token2, tbits) ;
    uint32_t offset = ~(0xFFFFFFFF << tbits) ;
    token2 += offset ;
    getbits += (2 * tbits) ;
    maskbits += token2 ;
    if(insert64 == 0){
      while(token2 > 32){    // insert 32 x 0 bits
        if(valid > 32){ mask[0] = accum ; valid -= 32 ; accum >>= 32 ; mask++ ; }
        token2 -= 32 ;
        valid += 32 ;
      }
    }else{
      token64 = insert64 >> 32 ;
      while(token2 > 32){    // insert 32 x 1 bits
        if(valid > 32){ mask[0] = accum ; valid -= 32 ; accum >>= 32 ; mask++ ; }
        accum = accum | (token64 << valid) ;
        token2 -= 32 ;
        valid += 32 ;
      }
    }
    if(valid > 32){ mask[0] = accum ; valid -= 32 ; accum >>= 32 ; mask++ ; }
    token64 = ((insert64 >> (64-token2)) << valid ) ;
    accum |= token64 ;
    valid += token2 ;
    insert64 = (~insert64) ;
  }
  // store leftovers
  if(valid > 32){ mask[0] = accum ; valid -= 32 ; accum >>= 32 ; mask++ ; }
  if(valid > 0) mask[0] = accum ;

// get and check number of bits used to encode data (stored at end of stream by encoder)
  int32_t expected, bitse ;
  STREAM_GET_BHW(*stream, expected, bitse) ;
  if(bitse == 0) goto fail ;
  if(getbits != expected){     // inconsistency detected in decoding
    fprintf(stderr, "getbits = %d, expected = %u, bitse = %d\n", getbits, expected, bitse) ;
    goto fail ;
  }
  // check that the expected number of mask bits have been decoded
  if(maskbits != nmask) goto fail ;
  return maskbits ;

fail:
  *stream = stream0 ;      // restore stream as it was
  return (-maskbits) ;     // return -1 * decoded bits
}

#if 0
// used to prevent compiler from calling memcpy
static uint32_t dummy = 0 ;
void set_useless_symbol(void){
  dummy++ ;
}
// specialized (n == 32) version
static int32_t load_expand_32(uint32_t * restrict d, uint32_t * restrict s, uint32_t plug, uint32_t mask){
  uint32_t *s0 = s ;        // start of source
  if(mask == 0         ){ for(uint32_t i=0 ; i<32 ; i++) { d[i] = s[i] ; return 32 ; } }
  if(mask == 0xFFFFFFFF){ for(uint32_t i=0 ; i<32 ; i++) { d[i] = plug ; return  0 ; } }
  for(int i=0 ; i<32 ; i++){
    if((mask >> i) & 1){
      d[i] = plug ;                  // plug destination
    }else{
      d[i] = *s ; s++ ;              // copy, then bump source pointer
    }
  }
  return (s - s0) ;
}
// expand using mask, up to 32 values
// d   [OUT] : destination array
// s    [IN] : source array
// mask [IN] : 32 bit control mask
// n    [IN] : number of valid bits in mask (up to 32)
// return number of values copied from source to destination
static int32_t load_expand_n(uint32_t * restrict d, uint32_t * restrict s, uint32_t plug, uint32_t mask, uint32_t n){
  if(n ==  0) return 0 ;     // nothing to do
  if(n == 32) return load_expand_32(d, s, plug, mask) ;

  uint32_t *s0 = s ;        // start of source
  n = (n > 32) ? 32 : n ;
  uint32_t emask = 0xFFFFFFFF >> (32 - n) ;

  if(mask == 0){                 // copy all values from source
    for(uint32_t i=0 ; i<32 ; i++) { if(i == n) break ; d[i] = s[i] + dummy ; }
    return n ;
  }
  if((mask & emask) == emask){   // plug all values
    for(uint32_t i=0 ; i<32 ; i++) { if(i == n) break ; d[i] = plug ; }
    return 0 ;
  }

  for(uint32_t i=0 ; i<32 ; i++){         // plug if mask bit is 1, copy otherwise
    if(i == n) break ;
    if((mask >> i) & 1){
      d[i] = plug ;                  // plug destination
    }else{
      d[i] = *s ; s++ ;              // copy, then bump source pointer
    }
  }
  return (s - s0) ;
}

// expand using mask
// d   [OUT] : destination array
// s    [IN] : source array
// mask [IN] : control mask array (32 bit items)
// n    [IN] : number of valid bits in mask array
// return number of values copied from source to destination
int32_t load_expand(uint32_t * restrict d, uint32_t * restrict s, uint32_t plug, uint32_t * restrict mask, uint32_t n){
  int32_t total = 0 ;
  while(n > 31){
    int32_t partial = load_expand_32(d, s, plug, *mask) ; // 32 values slice
    s += partial ; d += 32 ; mask++ ; n -= 32 ;
    total += partial ;
  }
  if(n > 0) total += load_expand_n(d, s, plug, *mask, n) ;          // remaining (< 32) values
  return total ;
}
int32_t store_compress_32(uint32_t * restrict d, uint32_t * restrict s, uint32_t mask){
  uint32_t *d0 = d ;        // start of destination
  if(mask == 0         ){ for(uint32_t i=0 ; i<32 ; i++) { d[i] = s[i] | dummy ; return 32 ; } }
  if(mask == 0xFFFFFFFF){ return  0 ; }
  for(int i=0 ; i<32 ; i++){     // skip if mask bit is 1, copy otherwise
    if((mask >> i) & 1){
      s++ ;                      // do not copy source
    }else{
      d[i] = *s ;                // copy
      s++ ;
    }
  }
  return (d - d0) ;
}

int32_t store_compress_n(uint32_t * restrict d, uint32_t * restrict s, uint32_t mask, uint32_t n){
  if(n == 32) return store_compress_32(d, s, mask) ;
  if(n ==  0) return 0 ;
  if(mask == 0){ for(uint32_t i=0 ; i<32 ; i++) { d[i] = s[i] | dummy ; return 32 ; } }

  uint32_t *d0 = d ;        // start of destination
  n = (n > 32) ? 32 : n ;
  uint32_t emask = 0xFFFFFFFF >> (32 - n) ;
  if((mask & emask) == emask){ return  0 ; }

  for(uint32_t i=0 ; i<32 ; i++){   // skip if mask bit is 1, copy otherwise
    if(i == n) break ;
    if((mask >> i) & 1){
      s++ ;                         // do not copy source
    }else{
      d[i] = *s ;                   // copy
      s++ ;
    }
  }
  return (d - d0) ;
}

// expand using mask
// d    [OUT] : destination array
// s     [IN] : source array
// mask [OUT] : control mask array (32 bit items)
// n     [IN] : number of values
// return number of values copied from source to destination
int32_t store_compress(uint32_t * restrict d, uint32_t * restrict s, uint32_t * restrict mask, uint32_t n){
  int32_t total = 0 ;
  while(n > 31){
    int32_t partial = store_compress_32(d, s, *mask) ;
    d += partial ; s += 32 ; mask++ ; n -= 32 ;
    total += partial ;
  }
  if(n > 0) total += store_compress_n(d, s, *mask, n) ;
  return total ;
}
#endif
