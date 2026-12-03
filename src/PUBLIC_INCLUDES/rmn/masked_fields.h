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

#include <stdint.h>

// float exponent that identifies Not a Number and Infinity
#define EXP_FF 0x7F800000

void *first_finite_float(void *s, int n);
uint32_t mask32_InfNan_C(void * restrict s, void * restrict d, uint32_t * restrict mask, uint32_t pattern, int n);
uint32_t mask32_InfNan_AVX2(void * restrict s, void * restrict d, uint32_t * restrict mask, uint32_t pattern, int n);
uint32_t mask32_InfNan(void * restrict s, void * restrict d, uint32_t * restrict mask, uint32_t pattern, int n);

uint32_t mask32_NF_C(void * restrict s, void * restrict d, uint32_t * restrict mask, uint32_t pattern, int n);
uint32_t mask32_NF_AVX2(void * restrict s, void * restrict d, uint32_t * restrict mask, uint32_t pattern, int n);
uint32_t mask32_NF(void * restrict s, void * restrict d, uint32_t * restrict mask, uint32_t pattern, int n);

void restore_M3(void * restrict s_, void * restrict d_, uint32_t * restrict mask, int n, void * restrict v_);
void restore_M1(void * restrict s_, void * restrict d_, uint32_t * restrict mask, int n, void * restrict v_);

void restore_NaN(void * restrict s, void * restrict d, uint32_t * restrict mask, int n);
void restore_Inf(void * restrict s, void * restrict d, uint32_t * restrict mask, int n);
void restore_NaN_Inf(void * restrict s, void * restrict d, uint32_t * restrict mask, int n);
