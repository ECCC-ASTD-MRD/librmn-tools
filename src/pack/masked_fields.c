// Hopefully useful code for C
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
// Author:
//     M. Valin, Environnement Canada, 2026
//

#if defined(__AVX2__)
#include <immintrin.h>
#endif

#include <rmn/masked_fields.h>

// ======================= build mask using special values =======================

static uint32_t exp_ff_ = EXP_FF ;

// return address of first finite (not NaN, Inf, -Inf) value in s
// s [IN] : array of floats
// n [IN] : dimension of s
void *first_finite_float(void *s, int n){
  uint32_t *src = (uint32_t *) s ;
  while(n>0){
    if((src[0] & EXP_FF) != EXP_FF) return src ;  // found a "finite" value
    src++ ;
  }
  return &exp_ff_ ;  // no finite float found
}

// identify and plug "not finite" values in array s (pure C version)
// s       [IN] : input array of floats
// d      [OUT] : output array of floats
// mask   [OUT] : packed 2bit values (1 per element of s)
//                00 : finite value
//                01 : NaN (Not a Number) (Quiet or Signaling)
//                10 : positive Infinity
//                11 : negative Infinity
// pattern [IN] : initial bit pattern used to replace "not finite" values in s
//                if pattern == EXP_FF, the first "finite" value from s[] will be used
// n       [IN] : dimension of s
// "not finite" values found in s get replaced with a "finite" value
// pattern may get updated to a value from s[] closer to the replaced value
// return number of "finite" values
uint32_t mask32_InfNan_C(void * restrict s, void * restrict d, uint32_t * restrict mask, uint32_t pattern, int n){
  int32_t * restrict f = (int32_t *)s ;
  int32_t * restrict g = (int32_t *)d ;
  uint32_t finite = 0 ;
  if((pattern & EXP_FF) == EXP_FF){ uint32_t *p = first_finite_float(s, n) ; pattern = *p ; }
  while(n > 15){
    if((f[8] & EXP_FF) != EXP_FF) pattern = f[8] ;
    uint32_t m32 = 0 ;
    for(int i=0 ; i<16 ; i++){
      int32_t f0 = f[i] ;                                                 // get value
      uint32_t tag = (f0 < 0) ? 3 : 2 ;                                   // +Inf or -Inf
      uint32_t mant0 = ((f0 << 9) == 0) ? 0xFFFFFFFF : 0 ;                // mantissa is 0 ?
      uint32_t is_nf = ((f0 & EXP_FF) == EXP_FF) ? 0xFFFFFFFF : 0 ;       // +Inf or -Inf or NaN
      finite = finite + (is_nf ? 0 : 1) ;
      uint32_t is_nan = is_nf & (~mant0) ;                                // NaN : not_finite and mantissa != 0
      tag = tag & is_nf ;                                                 // set tag to 0 if finite
      tag = is_nan ? 1 : tag ;                                            // replace +-Inf with NaN if appropriate
      tag <<= (2 * i) ;                                                   // shift mask bits into position
      m32 |= tag ;                                                        // or into mask
      g[i] = is_nf ? pattern : f[i] ;                                     // replace non finite values with pattern
    }
    mask[0] = m32 ;
    mask++ ;
    f += 16 ;
    g += 16 ;
    n -= 16 ;
  }
  if(n > 0){
    uint32_t m32 = 0 ;
    for(int i=0 ; i<16 ; i++){
      if(i == n) break ;
      int32_t f0 = f[i] ;                                                 // get value
      uint32_t tag = (f0 < 0) ? 3 : 2 ;                                   // +Inf or -Inf
      uint32_t mant0 = ((f0 << 9) == 0) ? 0xFFFFFFFF : 0 ;                // mantissa is 0 ?
      uint32_t is_nf = ((f0 & EXP_FF) == EXP_FF) ? 0xFFFFFFFF : 0 ;       // +Inf or -Inf or NaN
      finite = finite + (is_nf ? 0 : 1) ;
      uint32_t is_nan = is_nf & (~mant0) ;                                // NaN : not_finite and mantissa != 0
      tag = tag & is_nf ;                                                 // set tag to 0 if finite
      tag = is_nan ? 1 : tag ;                                            // replace +-Inf with NaN if appropriate
      tag <<= (2 * i) ;                                                   // shift mask bits into position
      m32 |= tag ;                                                        // or into mask
      g[i] = is_nf ? pattern : f[i] ;                                     // replace non finite values with pattern
    }
    mask[0] = m32 ;
  }
  return finite ;
}

// identify and plug "not finite" values in array s (pure C version)
// s       [IN] : input array of floats
// d      [OUT] : output array of floats
// mask   [OUT] : packed 1bit values (1 per element of s)
//            0 : finite value
//            1 : not finite value, replace with v[0]
// pattern [IN] : initial bit pattern used to replace "not finite" values in s
//                if pattern == EXP_FF, the first "finite" value from s[] will be used
// n       [IN] : dimension of s
// "not finite" values found in s get replaced with a "finite" value
// pattern may get updated to a value from s[] closer to the replaced value
// return number of "finite" values
uint32_t mask32_NF_C(void * restrict s, void * restrict d, uint32_t * restrict mask, uint32_t pattern, int n){
  int32_t * restrict f = (int32_t *)s ;
  int32_t * restrict g = (int32_t *)d ;
  uint32_t finite = 0 ;
  if((pattern & EXP_FF) == EXP_FF){ uint32_t *p = first_finite_float(s, n) ; pattern = *p ; }
  while(n > 31){
    if((f[8] & EXP_FF) != EXP_FF) pattern = f[8] ;
    uint32_t m32 = 0 ;
    for(int i=0 ; i<32 ; i++){
      int32_t f0 = f[i] ;                                                 // get value
      uint32_t is_nf = ((f0 & EXP_FF) == EXP_FF) ;                        // +Inf or -Inf or NaN
      finite = finite + (is_nf ? 0 : 1) ;
      uint32_t tag = (is_nf ? 1 : 0) << i ;                               // shift mask bit into position
      m32 = m32 | tag ;                                                   // or into mask
      g[i] = is_nf ? pattern : f[i] ;                                     // replace non finite values with pattern
    }
    mask[0] = m32 ;
    f += 32 ; g += 32 ; n -= 32 ; mask++ ;
  }
  if(n > 0){
    uint32_t m32 = 0 ;
    for(int i=0 ; i<32 ; i++){
      if(i == n) break ;
      int32_t f0 = f[i] ;                                                 // get value
      uint32_t is_nf = ((f0 & EXP_FF) == EXP_FF) ;                        // +Inf or -Inf or NaN
      finite = finite + (is_nf ? 0 : 1) ;
      uint32_t tag = (is_nf ? 1 : 0) ;
      tag <<= i ;                                                         // shift mask bit into position
      m32 = m32 | tag ;                                                   // or into mask
      g[i] = is_nf ? pattern : f[i] ;                                     // replace non finite values with pattern
    }
    mask[0] = m32 ;
  }
  return finite ;
}


#if defined(__AVX2__)

// shift count for the 16 2bit mask elements
static uint32_t stab[] = {0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 22, 24, 26, 28, 30 } ;
// shift count for the 32 1bit mask elements
static uint32_t dtab[] = { 0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14, 15,
                          16 ,17, 18 ,19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31 } ;

// identify and plug "not finite" values in array s (AVX2 version) (see mask32_InfNan_C)
uint32_t mask32_InfNan_AVX2(void * restrict s, void * restrict d, uint32_t * restrict mask, uint32_t pattern, int n){
  int32_t * restrict f = (int32_t *)s ;
  int32_t * restrict g = (int32_t *)d ;
  uint32_t finite = 0 ;
  __m256i vs_07      = _mm256_lddqu_si256((__m256i const *)(stab  )) ;
  __m256i vs_8f      = _mm256_lddqu_si256((__m256i const *)(stab+8)) ;
  __m256i tag_nan    = _mm256_set1_epi32(1) ;               // NaN
  __m256i tag_infp   = _mm256_set1_epi32(2) ;               // +Inf
  __m256i tag_infm   = _mm256_set1_epi32(3) ;               // -Inf
  __m256i not_finite = _mm256_set1_epi32(EXP_FF) ;          // +Inf or -Inf or NaN
  __m256i zero       = _mm256_xor_si256(vs_07, vs_07) ;
  __m256i vf0, vf1, pat, vm0, vm1, mant0, is_nf, is_nan ;
  if((pattern & EXP_FF) == EXP_FF){ uint32_t *p = first_finite_float(s, n) ; pattern = *p ; }
  while(n > 15){
    vf0 = _mm256_lddqu_si256((__m256i const *)(f  )) ;                              // get 8 values
    if((f[8] & EXP_FF) != EXP_FF) pattern = f[8] ;
    pat = _mm256_set1_epi32(pattern) ;

    vm0 = (__m256i)_mm256_blendv_ps((__m256)tag_infp, (__m256)tag_infm, (__m256)vf0 ) ;
    mant0 = _mm256_cmpeq_epi32( _mm256_slli_epi32(vf0, 9), zero ) ;                 // mantissa is 0 ?
    is_nf = _mm256_cmpeq_epi32(not_finite, _mm256_and_si256(not_finite, vf0)) ;     // +Inf or -Inf or NaN
    finite += (8 - _mm_popcnt_u32(_mm256_movemask_ps((__m256)is_nf))) ;
    vm0 = _mm256_and_si256(vm0, is_nf) ;                                            // set vm0 to 0 where finite
    is_nan = _mm256_andnot_si256(mant0, is_nf) ;                                    // NaN : mantissa != 0 and not_finite
    vm0 = (__m256i)_mm256_blendv_ps((__m256)vm0, (__m256)tag_nan, (__m256)is_nan) ; // replace +-Inf with NaN where appropriate
    vm0 = _mm256_sllv_epi32(vm0, vs_07) ;                                           // shift mask bits into position

    vf0 = (__m256i)_mm256_blendv_ps((__m256)vf0, (__m256)pat, (__m256)is_nf);       // replace non finite values with pattern
    _mm256_storeu_si256((__m256i *)(g  ), vf0) ;                                    // store plugged values
    vf1 = _mm256_lddqu_si256((__m256i const *)(f+8)) ;                              // get 8 values

    vm1 = (__m256i)_mm256_blendv_ps((__m256)tag_infp, (__m256)tag_infm, (__m256)vf1 ) ;
    mant0 = _mm256_cmpeq_epi32( _mm256_slli_epi32(vf1, 9), zero ) ;                 // mantissa is 0 ?
    is_nf = _mm256_cmpeq_epi32(not_finite, _mm256_and_si256(not_finite, vf1)) ;     // +Inf or -Inf or NaN
    finite += (8 - _mm_popcnt_u32(_mm256_movemask_ps((__m256)is_nf))) ;
    vm1 = _mm256_and_si256(vm1, is_nf) ;                                            // set vm1 to 0 where finite
    is_nan = _mm256_andnot_si256(mant0, is_nf) ;                                    // NaN : mantissa != 0 and not_finite
    vm1 = (__m256i)_mm256_blendv_ps((__m256)vm1, (__m256)tag_nan, (__m256)is_nan) ; // replace +-Inf with NaN where appropriate
    vm1 = _mm256_sllv_epi32(vm1, vs_8f) ;                                           // shift mask bits into position

    vf1 = (__m256i)_mm256_blendv_ps((__m256)vf1, (__m256)pat, (__m256)is_nf);       // replace non finite values with pattern
    _mm256_storeu_si256((__m256i *)(g+8), vf1) ;                                    // store plugged values

    // fold 16 x 2 bit mask values into 32 bit Little Endian mask
    vm0 = _mm256_or_si256(vm0, vm1) ;                                               // [0-7] | [8-15]
    __m128i vm = _mm_or_si128(_mm256_extracti128_si256(vm0,0), _mm256_extracti128_si256(vm0,1)) ;  // [0,1,2,3] | [4,5,6,7]
    vm = _mm_or_si128(vm, _mm_shuffle_epi32(vm, 0b11101110)) ;                      // [0,1,2,3] | [2,3,2,3]
    vm = _mm_or_si128(vm, _mm_shuffle_epi32(vm, 0b01010101)) ;                      // [0,1,2,3] | [1,1,1,1]
    _mm_storeu_si32(mask, vm) ;                                                     // store folded OR result

    n -= 16 ; f += 16 ; g += 16 ; mask++ ;                                          // bump pointers
  }
  if(n == 0) goto end ;        // nothing left
  int start = 0 ;
  if(n > 7){                 // 8 or more, process 8 values
    start = 8 ;
    vf0 = _mm256_lddqu_si256((__m256i const *)(f  )) ;                              // get 8 values
    pat = _mm256_set1_epi32(pattern) ;

    vm0 = (__m256i)_mm256_blendv_ps((__m256)tag_infp, (__m256)tag_infm, (__m256)vf0 ) ;
    mant0 = _mm256_cmpeq_epi32( _mm256_slli_epi32(vf0, 9), zero ) ;                 // mantissa is 0 ?
    is_nf = _mm256_cmpeq_epi32(not_finite, _mm256_and_si256(not_finite, vf0)) ;     // +Inf or -Inf or NaN
    finite += (8 - _mm_popcnt_u32(_mm256_movemask_ps((__m256)is_nf))) ;
    vm0 = _mm256_and_si256(vm0, is_nf) ;                                            // set vm0 to 0 where finite
    is_nan = _mm256_andnot_si256(mant0, is_nf) ;                                    // NaN : mantissa != 0 and not_finite
    vm0 = (__m256i)_mm256_blendv_ps((__m256)vm0, (__m256)tag_nan, (__m256)is_nan) ; // replace +-Inf with NaN where appropriate
    vm0 = _mm256_sllv_epi32(vm0, vs_07) ;                                           // shift mask bits into position

    vf0 = (__m256i)_mm256_blendv_ps((__m256)vf0, (__m256)pat, (__m256)is_nf);       // replace non finite values with pattern
    _mm256_storeu_si256((__m256i *)(g  ), vf0) ;                                    // store plugged values

    __m128i vm = _mm_or_si128(_mm256_extracti128_si256(vm0,0), _mm256_extracti128_si256(vm0,1)) ;  // [0,1,2,3] | [4,5,6,7]
    vm = _mm_or_si128(vm, _mm_shuffle_epi32(vm, 0b11101110)) ;                      // [0,1,2,3] | [2,3,2,3]
    vm = _mm_or_si128(vm, _mm_shuffle_epi32(vm, 0b01010101)) ;                      // [0,1,2,3] | [1,1,1,1]
    _mm_storeu_si32(mask, vm) ;                                                     // store folded OR result
  }
  if(n == 8) goto end ;                                                             // nothing left
  uint32_t m32 = mask[0] ;
  for(int i=start ; i<15 ; i++){
    if(i >= n) break ;
    int32_t f0 = f[i] ;                                                             // get value
    uint32_t tag = (f0 < 0) ? 3 : 2 ;                                               // +Inf or -Inf
    uint32_t mant0 = ((f0 << 9) == 0) ? 0xFFFFFFFF : 0 ;                            // mantissa is 0 ?
    uint32_t is_nf = ((f0 & EXP_FF) == EXP_FF) ? 0xFFFFFFFF : 0 ;                   // +Inf or -Inf or NaN
    finite = finite + (is_nf ? 0 : 1) ;
    uint32_t is_nan = is_nf & (~mant0) ;                                            // NaN : not_finite and mantissa != 0
    tag = tag & is_nf ;                                                             // set tag to 0 if finite
    tag = is_nan ? 1 : tag ;                                                        // replace +-Inf with NaN if appropriate
    tag <<= (2 * i) ;                                                               // shift mask bits into position
    m32 |= tag ;                                                                    // or into mask
    g[i] = is_nf ? pattern : f[i] ;                                                 // replace non finite values with pattern
  }
  mask[0] = m32 ;
end:
  return finite ;
}

// identify and plug "not finite" values in array s (AVX2 version) (see mask32_NF_C)
uint32_t mask32_NF_AVX2(void * restrict s, void * restrict d, uint32_t * restrict mask, uint32_t pattern, int n){
  int32_t * restrict f = (int32_t *)s ;
  int32_t * restrict g = (int32_t *)d ;
  uint32_t finite = 0 ;
  __m256i vs_00      = _mm256_lddqu_si256((__m256i const *)(dtab   )) ;
  __m256i vs_01      = _mm256_lddqu_si256((__m256i const *)(dtab+ 8)) ;
  __m256i vs_02      = _mm256_lddqu_si256((__m256i const *)(dtab+16)) ;
  __m256i vs_03      = _mm256_lddqu_si256((__m256i const *)(dtab+24)) ;
  __m256i not_finite = _mm256_set1_epi32(EXP_FF) ;          // +Inf or -Inf or NaN
  __m256i zero       = _mm256_xor_si256(vs_00, vs_00) ;
  __m256i vf0, vf1, vf2, vf3, pat, vm0, vm1, vm2, vm3, is_nf ;
  if((pattern & EXP_FF) == EXP_FF){ uint32_t *p = first_finite_float(s, n) ; pattern = *p ; }
  while(n > 31){
    if((f[8] & EXP_FF) != EXP_FF) pattern = f[16] ;
    pat = _mm256_set1_epi32(pattern) ;

    vf0 = _mm256_lddqu_si256((__m256i const *)(f   )) ;                             // get 8 values
    is_nf = _mm256_cmpeq_epi32(not_finite, _mm256_and_si256(not_finite, vf0)) ;     // +Inf or -Inf or NaN
    finite += (8 - _mm_popcnt_u32(_mm256_movemask_ps((__m256)is_nf))) ;
    vm0 = _mm256_sub_epi32(zero, is_nf) ;                                           // set vm1 to 0 where finite, 1 elsewhere
    vm0 = _mm256_sllv_epi32(vm0, vs_00) ;                                           // shift mask bits into position
    vf0 = (__m256i)_mm256_blendv_ps((__m256)vf0, (__m256)pat, (__m256)is_nf);       // replace non finite values with pattern
    _mm256_storeu_si256((__m256i *)(g  ), vf0) ;                                    // store plugged values

    vf1 = _mm256_lddqu_si256((__m256i const *)(f+ 8)) ;                             // get 8 values
    is_nf = _mm256_cmpeq_epi32(not_finite, _mm256_and_si256(not_finite, vf1)) ;     // +Inf or -Inf or NaN
    finite += (8 - _mm_popcnt_u32(_mm256_movemask_ps((__m256)is_nf))) ;
    vm1 = _mm256_sub_epi32(zero, is_nf) ;                                           // set vm1 to 0 where finite, 1 elsewhere
    vm1 = _mm256_sllv_epi32(vm1, vs_01) ;                                           // shift mask bits into position
    vf1 = (__m256i)_mm256_blendv_ps((__m256)vf1, (__m256)pat, (__m256)is_nf);       // replace non finite values with pattern
    _mm256_storeu_si256((__m256i *)(g+ 8), vf1) ;                                   // store plugged values

    vf2 = _mm256_lddqu_si256((__m256i const *)(f+16)) ;                             // get 8 values
    is_nf = _mm256_cmpeq_epi32(not_finite, _mm256_and_si256(not_finite, vf2)) ;     // +Inf or -Inf or NaN
    finite += (8 - _mm_popcnt_u32(_mm256_movemask_ps((__m256)is_nf))) ;
    vm2 = _mm256_sub_epi32(zero, is_nf) ;                                           // set vm2 to 0 where finite, 1 elsewhere
    vm2 = _mm256_sllv_epi32(vm2, vs_02) ;                                           // shift mask bits into position
    vf2 = (__m256i)_mm256_blendv_ps((__m256)vf2, (__m256)pat, (__m256)is_nf);       // replace non finite values with pattern
    _mm256_storeu_si256((__m256i *)(g+16), vf2) ;                                   // store plugged values

    vf3 = _mm256_lddqu_si256((__m256i const *)(f+24)) ;                             // get 8 values
    is_nf = _mm256_cmpeq_epi32(not_finite, _mm256_and_si256(not_finite, vf3)) ;     // +Inf or -Inf or NaN
    finite += (8 - _mm_popcnt_u32(_mm256_movemask_ps((__m256)is_nf))) ;
    vm3 = _mm256_sub_epi32(zero, is_nf) ;                                           // set vm3 to 0 where finite, 1 elsewhere
    vm3 = _mm256_sllv_epi32(vm3, vs_03) ;                                           // shift mask bits into position
    vf3 = (__m256i)_mm256_blendv_ps((__m256)vf3, (__m256)pat, (__m256)is_nf);       // replace non finite values with pattern
    _mm256_storeu_si256((__m256i *)(g+24), vf3) ;                                   // store plugged values

    // fold 32 x 1 bit mask values into 32 bit Little Endian mask
    vm0 = _mm256_or_si256(vm0, vm1) ;                                               // [ 0- 7] | [ 8-15]
    vm2 = _mm256_or_si256(vm2, vm3) ;                                               // [16-23] | [24-31]
    vm0 = _mm256_or_si256(vm0, vm2) ;
    __m128i vm = _mm_or_si128(_mm256_extracti128_si256(vm0,0), _mm256_extracti128_si256(vm0,1)) ;  // [0,1,2,3] | [4,5,6,7]
    vm = _mm_or_si128(vm, _mm_shuffle_epi32(vm, 0b11101110)) ;                      // [0,1,2,3] | [2,3,2,3]
    vm = _mm_or_si128(vm, _mm_shuffle_epi32(vm, 0b01010101)) ;                      // [0,1,2,3] | [1,1,1,1]
    _mm_storeu_si32(mask, vm) ;                                                     // store folded OR result

    n -= 32 ; f += 32 ; g += 32 ; mask++ ;                                          // bump pointers
  }
  if(n == 0) goto end ;        // nothing left
  int start = 0 ;
  if(n > 15){                 // 16 or more, process 16 values
    start = 16 ;
    pat = _mm256_set1_epi32(pattern) ;

    vf0 = _mm256_lddqu_si256((__m256i const *)(f   )) ;                             // get 8 values
    is_nf = _mm256_cmpeq_epi32(not_finite, _mm256_and_si256(not_finite, vf0)) ;     // +Inf or -Inf or NaN
    finite += (8 - _mm_popcnt_u32(_mm256_movemask_ps((__m256)is_nf))) ;
    vm0 = _mm256_sub_epi32(zero, is_nf) ;                                           // set vm1 to 0 where finite, 1 elsewhere
    vm0 = _mm256_sllv_epi32(vm0, vs_00) ;                                           // shift mask bits into position
    vf0 = (__m256i)_mm256_blendv_ps((__m256)vf0, (__m256)pat, (__m256)is_nf);       // replace non finite values with pattern
    _mm256_storeu_si256((__m256i *)(g   ), vf0) ;                                   // store plugged values

    vf1 = _mm256_lddqu_si256((__m256i const *)(f+ 8)) ;                             // get 8 values
    is_nf = _mm256_cmpeq_epi32(not_finite, _mm256_and_si256(not_finite, vf1)) ;     // +Inf or -Inf or NaN
    finite += (8 - _mm_popcnt_u32(_mm256_movemask_ps((__m256)is_nf))) ;
    vm1 = _mm256_sub_epi32(zero, is_nf) ;                                           // set vm1 to 0 where finite, 1 elsewhere
    vm1 = _mm256_sllv_epi32(vm1, vs_01) ;                                           // shift mask bits into position
    vf1 = (__m256i)_mm256_blendv_ps((__m256)vf1, (__m256)pat, (__m256)is_nf);       // replace non finite values with pattern
    _mm256_storeu_si256((__m256i *)(g+ 8), vf1) ;                                   // store plugged values

    vm0 = _mm256_or_si256(vm0, vm1) ;
    __m128i vm = _mm_or_si128(_mm256_extracti128_si256(vm0,0), _mm256_extracti128_si256(vm0,1)) ;  // [0,1,2,3] | [4,5,6,7]
    vm = _mm_or_si128(vm, _mm_shuffle_epi32(vm, 0b11101110)) ;                      // [0,1,2,3] | [2,3,2,3]
    vm = _mm_or_si128(vm, _mm_shuffle_epi32(vm, 0b01010101)) ;                      // [0,1,2,3] | [1,1,1,1]
    _mm_storeu_si32(mask, vm) ;                                                     // store folded OR result
  }
  if(n == 16) goto end ;                                                            // nothing left
  uint32_t m32 = mask[0] ;
  for(int i=start ; i<31 ; i++){
    if(i >= n) break ;
    int32_t f0 = f[i] ;                                                             // get value
    uint32_t is_nf = ((f0 & EXP_FF) == EXP_FF) ? 0xFFFFFFFF : 0 ;                   // +Inf or -Inf or NaN
    finite = finite + (is_nf ? 0 : 1) ;
    uint32_t tag = is_nf ? 1 : 0 ;                                                  // set tag to 0 if finite
    m32 = m32 | (tag <<= i) ;                                                            // shift mask bit into position, or into mask
    g[i] = is_nf ? pattern : f[i] ;                                                 // replace non finite values with pattern
  }
  mask[0] = m32 ;
end:
  return finite ;
}

uint32_t mask32_InfNan(void * restrict s, void * restrict d, uint32_t * restrict mask, uint32_t pattern, int n){
  return mask32_InfNan_AVX2(s, d, mask, pattern, n) ;
}
uint32_t mask32_NF(void * restrict s, void * restrict d, uint32_t * restrict mask, uint32_t pattern, int n){
  return mask32_NF_AVX2(s, d, mask, pattern, n) ;
}

#else

uint32_t mask32_InfNan_AVX2(void * restrict s, void * restrict d, uint32_t * restrict mask, uint32_t pattern, int n){
  return mask32_InfNan_C(s, d, mask, pattern, n) ;
}
uint32_t mask32_InfNan(void * restrict s, void * restrict d, uint32_t * restrict mask, uint32_t pattern, int n){
  return mask32_InfNan_C(s, d, mask, pattern, n) ;
}

uint32_t mask32_NF_AVX2(void * restrict s, void * restrict d, uint32_t * restrict mask, uint32_t pattern, int n){
  return mask32_NF_C(s, d, mask, pattern, n) ;
}
uint32_t mask32_NF(void * restrict s, void * restrict d, uint32_t * restrict mask, uint32_t pattern, int n){
  return mask32_NF_C(s, d, mask, pattern, n) ;
}

#endif

// mask bit set to 1 where (s[i] & mpat) == (pat & mpat)
// similar to mask32_NF
// using (pat & mpat) instead of EXP_FF and (s[i] & mpat) instead of (s[i] & EXP_FF) for comparison
// (pat & mpat) done once and broadcast, one more vector register needed for mpat
// masked pattern search, replacement of hits using rep
uint32_t mask32_M1_C(void * restrict s, void * restrict d, uint32_t * restrict mask, uint32_t pat, uint32_t mpat, uint32_t rep, int n){
  (void) (s) ;
  (void) (d) ;
  (void) (mask) ;
  (void) (pat) ;
  (void) (mpat) ;
  (void) (rep) ;
  (void) (n) ;
  return 0 ;
}

// ======================= restore special values using mask =======================
#include <stdio.h>
// replace values from s[] with values from v[], according to mask[], store into d[]
// s_   [IN] : source array
// d_  [OUT] : destination array
// mask [IN] : mask array (2 bit elements)
//             00 : keep source
//             01 : replace with v[0]
//             10 : replace with v[1]
//             11 : replace with v[2]
// n    [IN] : number of values
// v_   [IN] : replacement values (3 values)
// mask[i] is a set of 16 2 bit elements, Little Endian style (LSB -> MSB)
void restore_M3(void * restrict s_, void * restrict d_, uint32_t * restrict mask, int n, void * restrict v_){
  uint32_t *f = (uint32_t *)s_ ;
  uint32_t *g = (uint32_t *)d_ ;
  uint32_t *v = (uint32_t *)v_ ;
  uint32_t v1 = v[0], v2 = v[1], v3 = v[2] ;
  while(n > 15){
    uint32_t m0 = mask[0] ;
    for(int i=0, i2=0 ; i<16 ; i++, i2=i2+2){
      uint32_t m2 = 0b11 & (m0 >> i2) ;
      uint32_t t = f[i] ;
      t = (m2 == 0b01) ? v1 : t ;
      t = (m2 == 0b10) ? v2 : t ;
      t = (m2 == 0b11) ? v3 : t ;
      g[i] = t ;
      }
    f += 16 ; g += 16 ; n -= 16 ; mask++ ;
  }
  if(n > 0){    // some leftovers
    uint32_t m0 = mask[0] ;
    for(int i=0, i2=0 ; i<16 ; i++, i2=i2+2){
      if(i == n) break ;
      uint32_t m2 = 0b11 & (m0 >> i2) ;
      uint32_t t = f[i] ;
      t = (m2 == 0b01) ? v1 : t ;
      t = (m2 == 0b10) ? v2 : t ;
      t = (m2 == 0b11) ? v3 : t ;
      g[i] = t ;
    }
  }
}

// replace values from s[] with values from v[], according to mask[], store into d[]
// s_   [IN] : source array
// d_  [OUT] : destination array
// mask [IN] : mask array (1 bit elements)
//             0 : keep source
//             1 : replace with v[0]
// n    [IN] : number of values
// v_   [IN] : replacement values (3 values)
// mask[i] is a set of 32 1 bit elements, Little Endian style (LSB -> MSB)
void restore_M1(void * restrict s_, void * restrict d_, uint32_t * restrict mask, int n, void * restrict v_){
  uint32_t *f = (uint32_t *)s_ ;
  uint32_t *g = (uint32_t *)d_ ;
  uint32_t *v = (uint32_t *)v_ ;
  uint32_t v1 = v[0] ;
  while(n > 31){
    uint32_t m0 = mask[0] ;
    for(int i=0 ; i<32 ; i++){
      uint32_t m2 = (m0 >> i) & 1 ;
      g[i] = (m2 == 0) ? f[i] : v1 ;
      }
    f += 32 ; g += 32 ; n -= 32 ; mask++ ;
  }
  if(n > 0){    // some leftovers
    uint32_t m0 = mask[0] ;
    for(int i=0 ; i<32 ; i++){
      if(i == n) break ;
      uint32_t m2 = (m0 >> i) & 1 ;
      g[i] = (m2 == 0) ? f[i] : v1 ;
    }
  }
}

//                        Quiet NaN      +Infinity      -Infinity
static uint32_t nf[] = { (0x7FCu << 20), (0x7F8u << 20), (0xFF8u << 20) } ;

// replace "not finite" values from s[] with "Quiet" NaN, according to mask[], store into d[]
// s    [IN] : source array (float)
// d   [OUT] : destination array (float)
// mask [IN] : mask array (1 bit elements)
//             0 : finite value
//             1 : "not finite" value, restore to NaN
// n    [IN] : number of values
// mask[i] is a set of 32 1 bit elements, Little Endian style (LSB -> MSB)
void restore_NaN(void * restrict s, void * restrict d, uint32_t * restrict mask, int n){
  restore_M1(s, d, mask, n, nf) ;
}

// replace "not finite" values from s[] with +Infinity, according to mask[], store into d[]
// s    [IN] : source array (float)
// d   [OUT] : destination array (float)
// mask [IN] : mask array (1 bit elements)
//             0 : finite value
//             1 : "not finite" value, restore to +Infinity
// n    [IN] : number of values
// mask[i] is a set of 32 1 bit elements, Little Endian style (LSB -> MSB)
void restore_Inf(void * restrict s, void * restrict d, uint32_t * restrict mask, int n){
  restore_M1(s, d, mask, n, nf+1) ;
}

// replace "not finite" values from s[] with Inf, -Inf, NaN, according to mask[], store into d[]
// s    [IN] : source array (float)
// d   [OUT] : destination array (float)
// mask [IN] : mask array (2 bit elements)
//             00 : finite value
//             01 : NaN (Not a Number)
//             10 : positive Infinity
//             11 : negative Infinity
// n    [IN] : number of values
// mask[i] is a set of 16 2 bit elements, Little Endian style (LSB -> MSB)
void restore_NaN_Inf(void * restrict s, void * restrict d, uint32_t * restrict mask, int n){
  restore_M3(s, d, mask, n, nf) ;
}
