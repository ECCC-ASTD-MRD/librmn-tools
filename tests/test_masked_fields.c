#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <rmn/misc_helpers.h>
#include <rmn/timers.h>

// nullify restrict from function prototypes
#define restrict
#include <rmn/masked_fields.h>

// print mask as n 2 bit elements, 3 positions per element
void print_2bits(uint32_t *mask, int n){
  while(n > 15){
    uint32_t m0 = mask[0] ;
    for(int i=0 ; i<16 ; i++){
      fprintf(stderr, "%d%d ", (m0>>1)&1, m0&1) ;
      m0 >>= 2 ;
    }
    n -= 16 ;
    mask++ ;
  }
  fprintf(stderr, "\n");
}

// print mask as n 1 bit elements, 3 positions per element
void print_1bit(uint32_t *mask, int n){
  while(n > 31){
    uint32_t m0 = mask[0] ;
    for(int i=0 ; i<32 ; i++){
      fprintf(stderr, " %d ", m0&1) ;
      m0 >>= 1 ;
    }
    n -= 32 ;
    mask++ ;
  }
  fprintf(stderr, "\n");
}

static int StAtUs = 0 ;
// static  char *msg = "" ;
#undef FAIL
#define FAIL(ERR,...) { StAtUs = ERR ; fprintf(stderr, __VA_ARGS__); goto fail ; }

#undef XIT
#define XIT(CODE) { status = CODE ; goto fail ; }

#define NI 64
#define NJ 64
#define NINJ (NI*NJ)
#define NMASK ((NINJ+15)/16)

static void set_f(uint32_t *f){
  for(int i=0 ; i<NINJ ; i++) { f[i] = (i & 0x1F) + 32 ; }
  f[8] = EXP_FF ;                                                  // +Inf
  for(int i=0 ; i<NINJ ; i+=9) { f[i] = EXP_FF ; }                 // +Inf
  for(int i=1 ; i<NINJ ; i+=11) { f[i] = EXP_FF + 0x400000 ; }     // Quiet NaN
  for(int i=2 ; i<NINJ ; i+=17) { f[i] = EXP_FF + 0x80000000 ; }   // -Inf
}

static void set_nf(uint32_t *f, uint32_t v){
  v |= EXP_FF ;
  for(int i=0 ; i<NINJ ; i++) { f[i] = (i & 0x1F) + 32 ; }
  f[8] = v ;
  for(int i=0 ; i<NINJ ; i+= 9) { f[i] = v ; }
  for(int i=1 ; i<NINJ ; i+=11) { f[i] = v ; }
  for(int i=2 ; i<NINJ ; i+=17) { f[i] = v ; }
}

static uint32_t is_finite(uint32_t v){
  return ( (v & EXP_FF) != EXP_FF) ;
}

static uint32_t count_finite(void *f_, int n){
  uint32_t *f = (uint32_t *)f_ ;
  uint32_t count = 0 ;
  for(int i=0 ; i<n ; i++){
    if( is_finite(f[i]) ) count++ ;
  }
  return count ;
}

static uint32_t compare(void *a_, void *b_, uint32_t n){
  uint32_t count = n ;
  uint32_t *a = (uint32_t *)a_, *b = (uint32_t *)b_ ;
  for(uint32_t i=0 ; i<n ; i++){
    if(a[i] == b[i]){
      count-- ;
    }
  }
  return count ;
}

int main(int argc, char **argv){
  TIME_LOOP_DATA ;
  uint32_t f[NINJ], g[NINJ], r[NINJ], mask[NMASK] ;
  uint32_t count ;
  uint32_t nf[] = { (0x7FC << 20), (0x7F8 << 20), ((uint32_t)0xFF8 << 20) } ;   // NaN, +Inf, -Inf
  timer_max = 1 ; timer_min = 0 ;
  int test = 0, test_1 = 0, test_n = 0, verbose = 1 ;
  if(argc > 1){ test_1 = test_n = atoi(argv[1]) ; }
  if(argc > 2){ test_n = atoi(argv[2]) ; }
  if(argc > 3) verbose = 0 ;

  goto start ;

success:
  fprintf(stderr, "SUCCESS\n") ;
  return 0 ;

fail:
  return StAtUs ;

start:
  for(test = test_1 ; test <= test_n ; test++){
    switch (test) {
      case 0:{
        fprintf(stderr, "=============== minimal test ===============\n") ;
        uint32_t errors = 0 ;

        memset(mask, 0, sizeof(mask)) ;
        set_f(f) ;
        uint32_t count63 = count_finite(f, 63) ;
        fprintf(stderr, "expecting %d finite values from f[%d]\n", count63, 63) ;

        uint32_t *index_ = first_finite_float(f, NINJ), index = *index_ ;
        fprintf(stderr, "first finite = %d, at index %ld\n", index, index_ - f) ;
        print_2bits(mask, 64) ;
        fprintf(stderr, "\n") ;

        count = mask32_InfNan(f, g, mask, EXP_FF, 63) ;
        fprintf(stderr, "after mask32_InfNan (63), count = %d\n", count) ;
        if(count != count63) { FAIL(1, "bad count : expecting %d, got %d\n", count63, count) ; }
        for(int i=0 ; i<63 ; i++){ fprintf(stderr, "%2x ", g[i]); } ; fprintf(stderr, "\n");
        print_2bits(mask, 64) ;
        memset(r, 0, sizeof(r)) ; restore_NaN_Inf(g, r, mask, 63) ; errors = compare(f, r, 63) ;
        fprintf(stderr, "after restore_NaN_Inf, errors = %d\n", errors) ;
        if(errors > 0){ FAIL(1, "%d errors during restore\n", errors) ; }
        fprintf(stderr, "\n") ;

        count = mask32_InfNan_C(f, g, mask, EXP_FF, 63) ;
        fprintf(stderr, "after mask32_InfNan_C (63), count = %d\n", count) ;
        if(count != count63) { FAIL(1, "bad count : expecting %d, got %d\n", count63, count) ; }
        for(int i=0 ; i<63 ; i++){ fprintf(stderr, "%2x ", g[i]); } ; fprintf(stderr, "\n");
        print_2bits(mask, 64) ;
        memset(r, 0, sizeof(r)) ; restore_NaN_Inf(g, r, mask, 63) ; errors = compare(f, r, 63) ;
        fprintf(stderr, "after restore_NaN_Inf, errors = %d\n", errors) ;
        if(errors > 0){ FAIL(1, "%d errors during restore\n", errors) ; }
        fprintf(stderr, "\n") ;

        count = mask32_InfNan_AVX2(f, g, mask, EXP_FF, 63) ;
        fprintf(stderr, "after mask32_InfNan_AVX2 (63), count = %d\n", count) ;
        if(count != count63) { FAIL(1, "bad count : expecting %d, got %d\n", count63, count) ; }
        for(int i=0 ; i<63 ; i++){ fprintf(stderr, "%2x ", g[i]); } ; fprintf(stderr, "\n");
        print_2bits(mask, 64) ;
        memset(r, 0, sizeof(r)) ; restore_NaN_Inf(g, r, mask, 63) ; errors = compare(f, r, 63) ;
        fprintf(stderr, "after restore_NaN_Inf, errors = %d\n", errors) ;
        if(errors > 0){ FAIL(1, "%d errors during restore\n", errors) ; }
        fprintf(stderr, "\n") ;

        set_nf(f, nf[0]) ;    // use NaN for "not finite"
        count = mask32_NF(f, g, mask, EXP_FF, 63) ;
        fprintf(stderr, "after mask32_NF (63), count = %d\n", count) ;
        if(count != count63) { FAIL(1, "bad count : expecting %d, got %d\n", count63, count) ; }
        for(int i=0 ; i<63 ; i++){ fprintf(stderr, "%2x ", g[i]); } ; fprintf(stderr, "\n");
        print_1bit(mask, 64) ;
        memset(r, 0, sizeof(r)) ; restore_NaN(g, r, mask, 63) ; errors = compare(f, r, 63) ;
        fprintf(stderr, "after restore_NaN, errors = %d\n", errors) ;
        if(errors > 0){ FAIL(1, "%d errors during restore\n", errors) ; }
        fprintf(stderr, "\n") ;

        set_nf(f, nf[1]) ;    // use +Inf for "not finite"
        count = mask32_NF_C(f, g, mask, EXP_FF, 63) ;
        fprintf(stderr, "after mask32_NF_C (63), count = %d\n", count) ;
        if(count != count63) { FAIL(1, "bad count : expecting %d, got %d\n", count63, count) ; }
        for(int i=0 ; i<63 ; i++){ fprintf(stderr, "%2x ", g[i]); } ; fprintf(stderr, "\n");
        print_1bit(mask, 64) ;
        memset(r, 0, sizeof(r)) ; restore_Inf(g, r, mask, 63) ; errors = compare(f, r, 63) ;
        fprintf(stderr, "after restore_Inf, errors = %d\n", errors) ;
        if(errors > 0){ FAIL(1, "%d errors during restore\n", errors) ; }
        fprintf(stderr, "\n") ;

        set_nf(f, nf[2]) ;    // use -Inf for "not finite"
        count = mask32_NF_AVX2(f, g, mask, EXP_FF, 63) ;
        fprintf(stderr, "after mask32_NF_AVX2 (63), count = %d\n", count) ;
        if(count != count63) { FAIL(1, "bad count : expecting %d, got %d\n", count63, count) ; }
        for(int i=0 ; i<63 ; i++){ fprintf(stderr, "%2x ", g[i]); } ; fprintf(stderr, "\n");
        print_1bit(mask, 64) ;
        memset(r, 0, sizeof(r)) ; restore_M1(g, r, mask, 63, nf+2) ; errors = compare(f, r, 63) ;
        fprintf(stderr, "after restore_M1, errors = %d\n", errors) ;
        if(errors > 0){ FAIL(1, "%d errors during restore\n", errors) ; }
        fprintf(stderr, "\n") ;

        break ;
      }

      case 1:{
        fprintf(stderr, "=============== full test ===============\n") ;
        uint32_t errors = 0 ;

        uint32_t count0 = count_finite(f, NINJ) ;
        fprintf(stderr, "expecting %d finite values from f[%d]\n", count0, NINJ) ;

        count = mask32_InfNan(f, g, mask, EXP_FF, NINJ) ;
        fprintf(stderr, "after mask32_InfNan (%d), count = %d\n", NINJ, count) ;
        if(count != count0) { FAIL(1, "bad count : expecting %d, got %d\n", count0, count) ; }
        for(int i=0 ; i<63 ; i++){ fprintf(stderr, "%2x ", g[i]); } ; fprintf(stderr, "\n");
        print_2bits(mask, 64) ;
        memset(r, 0, sizeof(r)) ; restore_NaN_Inf(g, r, mask, NINJ) ; errors = compare(f, r, NINJ) ;
        fprintf(stderr, "after restore_NaN_Inf, errors = %d\n", errors) ;
        if(errors > 0){ FAIL(1, "%d errors during restore\n", errors) ; }
        fprintf(stderr, "\n") ;

        count = mask32_InfNan_C(f, g, mask, EXP_FF, NINJ) ;
        fprintf(stderr, "after mask32_InfNan_C (%d), count = %d\n", NINJ, count) ;
        if(count != count0) { FAIL(1, "bad count : expecting %d, got %d\n", count0, count) ; }
        for(int i=0 ; i<63 ; i++){ fprintf(stderr, "%2x ", g[i]); } ; fprintf(stderr, "\n");
        print_2bits(mask, 64) ;
        fprintf(stderr, "\n") ;

        count = mask32_InfNan_AVX2(f, g, mask, EXP_FF, NINJ) ;
        fprintf(stderr, "after mask32_InfNan_AVX2 (%d), count = %d\n", NINJ, count) ;
        if(count != count0) { FAIL(1, "bad count : expecting %d, got %d\n", count0, count) ; }
        for(int i=0 ; i<63 ; i++){ fprintf(stderr, "%2x ", g[i]); } ; fprintf(stderr, "\n");
        print_2bits(mask, 64) ;
        fprintf(stderr, "\n") ;

        set_nf(f, nf[0]) ;    // use NaN for "not finite"
        count = mask32_NF(f, g, mask, EXP_FF, NINJ) ;
        fprintf(stderr, "after mask32_NF (%d), count = %d\n", NINJ, count) ;
        if(count != count0) { FAIL(1, "bad count : expecting %d, got %d\n", count0, count) ; }
        for(int i=0 ; i<63 ; i++){ fprintf(stderr, "%2x ", g[i]); } ; fprintf(stderr, "\n");
        print_1bit(mask, 64) ;
        memset(r, 0, sizeof(r)) ; restore_NaN(g, r, mask, NINJ) ; errors = compare(f, r, NINJ) ;
        fprintf(stderr, "after restore_NaN, errors = %d\n", errors) ;
        if(errors > 0){ FAIL(1, "%d errors during restore\n", errors) ; }
        fprintf(stderr, "\n") ;

        count = mask32_NF_C(f, g, mask, EXP_FF, NINJ) ;
        fprintf(stderr, "after mask32_NF_C (%d), count = %d\n", NINJ, count) ;
        if(count != count0) { FAIL(1, "bad count : expecting %d, got %d\n", count0, count) ; }
        for(int i=0 ; i<63 ; i++){ fprintf(stderr, "%2x ", g[i]); } ; fprintf(stderr, "\n");
        print_1bit(mask, 64) ;
        memset(r, 0, sizeof(r)) ; restore_NaN(g, r, mask, NINJ) ; errors = compare(f, r, NINJ) ;
        fprintf(stderr, "after restore_NaN, errors = %d\n", errors) ;
        if(errors > 0){ FAIL(1, "%d errors during restore\n", errors) ; }
        fprintf(stderr, "\n") ;

        set_nf(f, nf[2]) ;    // use -Inf for "not finite"
        count = mask32_NF_AVX2(f, g, mask, EXP_FF, NINJ) ;
        fprintf(stderr, "after mask32_NF_AVX2 (%d), count = %d\n", NINJ, count) ;
        if(count != count0) { FAIL(1, "bad count : expecting %d, got %d\n", count0, count) ; }
        for(int i=0 ; i<63 ; i++){ fprintf(stderr, "%2x ", g[i]); } ; fprintf(stderr, "\n");
        print_1bit(mask, 64) ;
        memset(r, 0, sizeof(r)) ; restore_M1(g, r, mask, NINJ, nf+2) ; errors = compare(f, r, NINJ) ;
        fprintf(stderr, "after restore_M1, errors = %d\n", errors) ;
        if(errors > 0){ FAIL(1, "%d errors during restore\n", errors) ; }
        fprintf(stderr, "\n") ;

        break ;
      }

      case 2:{
        fprintf(stderr, "=============== timing test ===============\n") ;
        uint32_t errors = 0 ;

        set_f(f) ;
        uint32_t count0 = count_finite(f, NINJ) ;
        TIME_LOOP_EZ(100, NINJ, count = mask32_InfNan(f, g, mask, 0, NINJ)  ) ;
        fprintf(stderr, "count = %d, ", count) ;
        fprintf(stderr, "mask32_InfNan      : %s\n",timer_msg);
        TIME_LOOP_EZ(100, NINJ, count = mask32_InfNan_C(f, g, mask, 0, NINJ)  ) ;
        fprintf(stderr, "count = %d, ", count) ;
        fprintf(stderr, "mask32_InfNan_C    : %s\n",timer_msg);
        TIME_LOOP_EZ(100, NINJ, count = mask32_InfNan_AVX2(f, g, mask, 0, NINJ)  ) ;
        fprintf(stderr, "count = %d, ", count) ;
        fprintf(stderr, "mask32_InfNan_AVX2 : %s\n",timer_msg);

        memset(r, 0, sizeof(r)) ; restore_NaN_Inf(g, r, mask, NINJ) ; errors = compare(f, r, NINJ) ;
        fprintf(stderr, "after restore_NaN_Inf, errors = %d\n\n", errors) ;
        if(errors > 0){ FAIL(1, "%d errors during restore\n", errors) ; }

        set_nf(f, nf[0]) ;    // use NaN for "not finite"
        TIME_LOOP_EZ(100, NINJ, count = mask32_NF(f, g, mask, 0, NINJ)  ) ;
        fprintf(stderr, "count = %d, ", count) ;
        fprintf(stderr, "mask32_NF          : %s\n",timer_msg);
        TIME_LOOP_EZ(100, NINJ, count = mask32_NF_C(f, g, mask, 0, NINJ)  ) ;
        fprintf(stderr, "count = %d, ", count) ;
        fprintf(stderr, "mask32_NF_C        : %s\n",timer_msg);
        TIME_LOOP_EZ(100, NINJ, count = mask32_NF_AVX2(f, g, mask, 0, NINJ)  ) ;
        fprintf(stderr, "count = %d, ", count) ;
        fprintf(stderr, "mask32_NF_AVX2     : %s\n",timer_msg);

        memset(r, 0, sizeof(r)) ; restore_M1(g, r, mask, NINJ, nf) ; errors = compare(f, r, NINJ) ;
        fprintf(stderr, "after restore_M1, errors = %d\n\n", errors) ;
        if(errors > 0){ FAIL(1, "%d errors during restore\n", errors) ; }

        count = mask32_InfNan(f, g, mask, 0, NINJ) ;
        fprintf(stderr, "after mask32_InfNan, count = %d\n", count) ;
        memset(r, 0, sizeof(r)) ;
        TIME_LOOP_EZ(100, NINJ, restore_NaN_Inf(g, r, mask, NINJ)  ) ;
        fprintf(stderr, "restore_NaN_Inf    : %s\n",timer_msg);
        errors = compare(f, r, NINJ) ;
        fprintf(stderr, "after restore_NaN_Inf, errors = %d\n\n", errors) ;
        if(errors > 0){ FAIL(1, "%d errors during restore\n", errors) ; }

        set_nf(f, nf[0]) ;    // use NaN for "not finite"
        memset(r, 0, sizeof(r)) ;
        count = mask32_NF(f, g, mask, EXP_FF, NINJ) ;
        fprintf(stderr, "after mask32_NF (%d), count = %d\n", NINJ, count) ;
        TIME_LOOP_EZ(100, NINJ, restore_NaN(g, r, mask, NINJ)  ) ;
        fprintf(stderr, "restore_NaN        : %s\n",timer_msg);
        errors = compare(f, r, NINJ) ;
        fprintf(stderr, "after restore_NaN, errors = %d\n\n", errors) ;
        if(errors > 0){ FAIL(1, "%d errors during restore\n", errors) ; }

        memset(r, 0, sizeof(r)) ;
        TIME_LOOP_EZ(100, NINJ, restore_M1(g, r, mask, NINJ, nf)  ) ;
        fprintf(stderr, "restore_M1         : %s\n",timer_msg);
        errors = compare(f, r, NINJ) ;
        fprintf(stderr, "after restore_M1, errors = %d\n\n", errors) ;
        if(errors > 0){ FAIL(1, "%d errors during restore\n", errors) ; }

        if(count != count0) { FAIL(1, "bad count : expecting %d, got %d\n", count0, count) ; }
        break ;
      }

      case 3:{
        fprintf(stderr, "=============== timing test (in place) ===============\n") ;

        set_f(f) ;
        TIME_LOOP_EZ(100, NINJ, count = mask32_InfNan(f, f, mask, 0, NINJ)  ) ;
        fprintf(stderr, "count = %d, ", count) ;
        fprintf(stderr, "mask32_InfNan      : %s\n",timer_msg);
        TIME_LOOP_EZ(100, NINJ, count = mask32_InfNan_C(f, f, mask, 0, NINJ)  ) ;
        fprintf(stderr, "count = %d, ", count) ;
        fprintf(stderr, "mask32_InfNan_C    : %s\n",timer_msg);
        TIME_LOOP_EZ(100, NINJ, count = mask32_InfNan_AVX2(f, f, mask, 0, NINJ)  ) ;
        fprintf(stderr, "count = %d, ", count) ;
        fprintf(stderr, "mask32_InfNan_AVX2 : %s\n",timer_msg);
        if(count != NINJ) { FAIL(1, "bad count : expecting %d, got %d\n", NINJ, count) ; }

        TIME_LOOP_EZ(100, NINJ, count = mask32_NF(f, f, mask, 0, NINJ)  ) ;
        fprintf(stderr, "count = %d, ", count) ;
        fprintf(stderr, "mask32_NF          : %s\n",timer_msg);
        TIME_LOOP_EZ(100, NINJ, count = mask32_NF_C(f, f, mask, 0, NINJ)  ) ;
        fprintf(stderr, "count = %d, ", count) ;
        fprintf(stderr, "mask32_NF_C        : %s\n",timer_msg);
        TIME_LOOP_EZ(100, NINJ, count = mask32_NF_AVX2(f, f, mask, 0, NINJ)  ) ;
        fprintf(stderr, "count = %d, ", count) ;
        fprintf(stderr, "mask32_NF_AVX2     : %s\n",timer_msg);

        if(count != NINJ) { FAIL(1, "bad count : expecting %d, got %d\n", NINJ, count) ; }
        break ;
      }
      default:{
        fprintf(stderr, "non existent mask test %d\n", test);
        break ;
      }

    }
  }
  if(timer_max == timer_min && verbose) fprintf(stderr, "timer_max == timer_min\n") ; // suppress warnings

  goto success ;
}
