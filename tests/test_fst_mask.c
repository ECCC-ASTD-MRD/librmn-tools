#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include <rmn/fst_mask.h>
#include <rmn/fst_mask.h>
#include <rmn/timers.h>

#define NI 65
#define NJ 65
#define NINJ (NI*NJ)

int32_t fill_array(int32_t orig[NJ][NI], int32_t svalue){
  int32_t expected ;
  svalue = 0 ;
  for(int j=0 ; j<NJ ; j++){
    for(int i=0 ; i<NI ; i++){
      orig[j][i] = 1 + i + NI*j ;
    }
  }
  expected = NI*NJ ;
  for(int i=0 ; i<NI ; i++){ orig[0][i] = orig[NJ-1][i] = svalue ; }  // top and bottom rows
  expected -= (2*NI) ;
  for(int j=0 ; j<NJ ; j++){ orig[j][0] = orig[j][NI-1] = svalue ; }  // first and last column
  expected -= (2*(NJ-2)) ;
  for(int j=NJ/4 ; j<3*NJ/4 ; j++){
    for(int i=NI/4 ; i<3*NI/4 ; i++){                                 // centered square
        orig[j][i] = svalue ;
        expected-- ;
    }
  }
  return expected ;
}

void fill_array_f(void *orig, int32_t n){
  uint32_t *f = (uint32_t *)orig ;
  for(int i=0 ; i<n ; i++){ f[i] = i ; }
  for(int i=47 ; i<n ; i+=113){
    f[i-11] = 0x7F800000u | 0x80000000u ; // -Inf
    f[i-17] = 0x7F800000u ;               // +Inf
    f[i-22] = 0x7F800000u | 0x00400000u ; // NaN
  }
}

void fill_mask_2(void *mask_, int32_t n){
  uint32_t *mask = (uint32_t *)mask_ ;
  int32_t nw = (n + 15) / 16 ;    // number of 32 bit words in mask
  for(int i=0 ; i<nw ; i++){ mask[i] = 0 ; }
  for(int i=0 ; i<nw ; i+=3){ mask[i] = 0b01000000100000001100000000000000 ; }
fprintf(stderr, "fill_mask_2 : n = %d, nw = %d\n", n, nw) ;
}

int main(int argc, char **argv){
  (void) (argc) ;
  (void) (argv) ;
  TIME_LOOP_DATA ;
  rle_token r ;
  int32_t count = 0, lastcount ;
  uint32_t totbits = 0 ;
  ssize_t navail = 0, ssize = 0 ;
  bitstream stream = NULL_BITSTREAM ;

//   fprintf(stderr,"fst98 mask test\n");

  int test = 0, test_1 = 0, test_n = 0, verbose = 1 ;
  if(argc > 1){ test_1 = test_n = atoi(argv[1]) ; }
  if(argc > 2){ test_n = atoi(argv[2]) ; }
  if(argc > 3) verbose = 0 ;

  for(test = test_1 ; test <= test_n ; test++){
    switch (test) {
      case 0:{
        fprintf(stderr,"===== single repeat count =====\n");
        totbits = 0 ;
        fprintf(stderr,"max repeat count = %d\n", RLE_MAX_COUNT) ;
        for(uint32_t byte = 0 ; byte < 256 ; byte += 127){
          if(byte > 128) byte = 0xFF ;
          uint32_t nbits = 0 ;
          for(count=1 ; count<4096 ; count++){
            r = set_rle8_token(byte, count) ;
            if(r.bits != nbits){
              fprintf(stderr,"r.bits != nbits : count %4d, byte %2.2x, code %6.1x, nbits %2d, left %4d\n",
                      count, r.byte, r.code, r.bits, r.left);
              nbits = r.bits ;
            }
            if((count - r.left) > RLE_MAX_COUNT){
              fprintf(stderr,"ERROR : count = %d, residual %d is too small (<%d)\n",
                      count, r.left, count - RLE_MAX_COUNT) ;
              exit(6) ;
            }
            lastcount = count ;
          }
          count = lastcount ;     // last used count in loop
          fprintf(stderr,"                  count %4d, byte %2.2x, code %6.1x, nbits %2d, left %4d\n",
                  count, r.byte, r.code, r.bits, r.left);
          if((count - r.left) > RLE_MAX_COUNT){
            fprintf(stderr,"ERROR : count = %d, residual %d is too small (<%d)\n",
                    count, r.left, count - RLE_MAX_COUNT) ;
            exit(6) ;
          }
        }
        fprintf(stderr, "SUCCESS\n\n");
        break ;
      }    // case
      case 1:{
        fprintf(stderr,"===== RLE stream : write  / read back =====\n");
        navail = 0, ssize = 0 ;
        stream = NULL_BITSTREAM ;
        InitStream(&stream, NULL, 1024l*1024l, BIT_FULL_INIT|BIT_INSERT|BIT_XTRACT|SET_BIG_ENDIAN) ;
        ssize = STREAM_BITS_EMPTY(stream) ;
        fprintf(stderr, "test_rle (after create) : size of stream = %ld bits", ssize) ;
        navail = StreamAvailableBits(&stream) ;
        fprintf(stderr, ", bits available in stream = %ld\n", navail) ;

        // write counts into stream
        totbits = 0 ;
        for(uint32_t byte = 0 ; byte < 256 ; byte += 127){
          if(byte > 127) byte = 0xFF ;
          fprintf(stderr, "test_rle : byte = %2.2x\n", byte);
          for(count=0 ; count<=80*1024 ; count+=1024){
            if(count == 0) continue ;  // skip count == 0
            uint32_t kount = ((byte == 0x00) || (byte == 0xFF)) ? count : count/1024 ;
            totbits += put_rle8_count(byte, kount, &stream) ;
            navail = StreamAvailableBits(&stream) ;
            if(navail != totbits){
              fprintf(stderr, "test_rle : bits available in stream = %ld, totbits = %d\n", navail, totbits) ;
              exit(1) ;
            }
          }
        }
        STREAM_REWIND(stream, 1) ;
        navail = StreamAvailableBits(&stream) ;
        fprintf(stderr, "test_rle (after rewind) : bits available = %ld, totbits = %d", navail, totbits) ;
        fprintf(stderr, ", space left = %ld", STREAM_BITS_EMPTY(stream)) ;
        fprintf(stderr, ", stream size = %ld\n", navail + STREAM_BITS_EMPTY(stream)) ;
        if(ssize != navail + STREAM_BITS_EMPTY(stream)) exit(2) ;

        STREAM_REWRITE(stream, 1) ;
        fprintf(stderr, "\n");
        navail = StreamAvailableBits(&stream) ;
        fprintf(stderr, "test_rle (after rewrite) : bits available = %ld", navail) ;
        fprintf(stderr, ", space left = %ld", STREAM_BITS_EMPTY(stream)) ;
        fprintf(stderr, ", stream size = %ld\n", navail + STREAM_BITS_EMPTY(stream)) ;

        // write again into stream
        fprintf(stderr, "\n");
        for(uint32_t byte = 0 ; byte < 256 ; byte += 127){
          if(byte > 127) byte = 0xFF ;
          fprintf(stderr, "write_rle : byte = %2.2x\n", byte);
          for(count=1 ; count<275 ; count++){
            uint32_t kount = ((byte == 0x00) || (byte == 0xFF)) ? count : 1 ;
            put_rle8_count(byte, kount, &stream) ;
          }
        }
        TERMINATE_RLE8_STREAM(&stream) ;

        fprintf(stderr, "\n");
        STREAM_REWIND(stream, 1) ;
        // read back stream
        for(uint32_t byte = 0 ; byte < 256 ; byte += 127){
          if(byte > 127) byte = 0xFF ;
          fprintf(stderr, "read_rle : byte = %2.2x\n", byte);
          for(count=1 ; count<275 ; count++){
            uint32_t kount = ((byte == 0x00) || (byte == 0xFF)) ? count : 1 ;
            r = get_rle8_token(&stream) ;
            if(r.byte != byte || r.count != kount){
              fprintf(stderr, "r.code = %4.4x\n", r.code) ;
              fprintf(stderr, "count = %d, byte = %2.2x, got r.count = %d, r.byte = %2.2x\n",
                      kount, byte, r.count, r.byte) ;
              exit(3) ;
            }
          }
        }
        r = get_rle8_token(&stream) ;    // get terminator token
        fprintf(stderr, "END TOKEN = %2.2x, count = %d\n", r.byte, r.count) ;
        if( ((r.byte != 0) && (r.byte != 0xFF)) || (r.count != 0) ){
          fprintf(stderr, "r.code = %4.4x\n", r.code) ;
          fprintf(stderr, "got r.count = %d, r.byte = %2.2x\n", r.count, r.byte) ;
          exit(4) ;
        }
        fprintf(stderr, "\nSUCCESS\n");
        break ;
      }    // case
      case 2:{
        fprintf(stderr,"===== test mask creation =====\n");
        uint32_t demo[] = { 0x76543210, 0xfedcba98, 0x76543210 } ;
        print_mask32(stderr, "test 2 : ", demo, 64+5) ;

        uint32_t array[130], mask[1+sizeof(array)/sizeof(uint32_t)/32] ;
        for(uint64_t i=0 ; i<sizeof(array)/sizeof(uint32_t) ; i++) array[i] = 1 + i ;
        for(uint64_t i=0 ; i<sizeof(array)/sizeof(uint32_t) ; i+=8) array[i] = 0 ;
        for(uint64_t i=7 ; i<sizeof(array)/sizeof(uint32_t) ; i+=8) array[i] = 0 ;
        fprintf(stderr, "array size %ld words, mask size %ld bits\n", sizeof(array)/sizeof(uint32_t), sizeof(mask)*8) ;
        mask32_eq(mask, array, 0, sizeof(array)/sizeof(uint32_t), 0);
        print_mask32(stderr, "mask 1 :", mask, sizeof(array)/sizeof(uint32_t)) ;
        fprintf(stderr, "\nSUCCESS\n");
        break ;
      }    // case
      case 3:{
        int32_t orig[NJ][NI], packed[NINJ], restored[NJ][NI], mask[1 + NINJ/32], count, svalue = 0, expected ;
        expected = fill_array(orig, svalue) ;
        count = mask32_eq((void *)mask, (void *)orig, svalue, NINJ, MASK_EQ | INVERT_MASK) ;
        fprintf(stderr, "build count = %d\n", count) ;
        if(verbose) print_mask32_2D(stderr, "row : ", (void *)mask, NI, NJ);
        count = compress_store((void *)packed, (void *)mask, (void *)orig, NINJ) ;
        fprintf(stderr, "store count = %d, expected = %d\n", count, expected) ;
        memset(restored, 0xFF, sizeof(restored)) ;
        count = expand_load((void *)restored, (void *)mask, (void *)packed, svalue, NINJ) ;
        fprintf(stderr, "load count = %d, expected = %d\n", count, expected) ;
        int32_t errors = 0 ;
        for(int j=0 ; j<NJ ; j++){
          for(int i=0 ; i<NI ; i++){
            if(orig[j][i] != restored[j][i]) errors++ ;
          }
        }
        fprintf(stderr, "restore errors = %d\n", errors) ;
        TIME_LOOP_EZ(100, NINJ, count = mask32_eq((void *)mask, (void *)orig, svalue, NINJ, MASK_EQ | INVERT_MASK) ) ;
        fprintf(stderr, "mask32_eq       : %s\n",timer_msg);
        TIME_LOOP_EZ(100, NINJ, count = compress_store((void *)packed, (void *)mask, (void *)orig, NINJ) ) ;
        fprintf(stderr, "compress_store     : %s\n",timer_msg);
        TIME_LOOP_EZ(100, NINJ, count = expand_load((void *)restored, (void *)mask, (void *)packed, svalue, NINJ) ) ;
        fprintf(stderr, "expand_load        : %s\n",timer_msg);
        if(timer_min > timer_max) fprintf(stderr, "timer_min > timer_max\n") ;  // get rid of unwanted warning
        break ;
      }    // case
      case 4:{
        int errors = 0 ;
        fprintf(stderr, "===== RLE8 test =====\n");
        bitstream stream = NULL_BITSTREAM ;
        ssize_t navail = 0, ssize = 0 ;
        InitStream(&stream, NULL, NINJ, BIT_FULL_INIT|BIT_INSERT|BIT_XTRACT|SET_BIG_ENDIAN) ;
        ssize = STREAM_BITS_EMPTY(stream) ;
        fprintf(stderr, "test_rle8 (after create) : size of stream = %ld bits", ssize) ;
        navail = StreamAvailableBits(&stream) ;
        fprintf(stderr, ", bits available in stream = %ld\n", navail) ;

        int32_t orig[NJ][NI], mask[1 + NINJ/32], /*rle[NINJ],*/ restored[1 + NINJ/32], count, rcount, svalue = 0, expected ;
        expected = fill_array(orig, svalue) ;
        count = mask32_eq((void *)mask, (void *)orig, svalue, NINJ, MASK_EQ) ;
        fprintf(stderr, "mask32_eq : %d elements, mask size = %ld, count = %d, expected = %d\n",
                NINJ, sizeof(mask), count, NINJ - expected) ;

        rcount = rle8_encode((void *)mask, NINJ, &stream) ;
        rle_stats("encoding stats8 :") ;
        navail = StreamAvailableBits(&stream) ;
        fprintf(stderr, "test_rle8 (after encode) : available in stream = %ld bits, rcount = %d\n", navail, rcount) ;

        STREAM_REWIND(stream, 1) ;
        memset(restored, 0, sizeof(restored));
        rcount = rle8_decode((void *)restored,  sizeof(restored) /*(rcount + 7 + 9)/8*/, &stream) ;
        rle_stats("decoding stats8 :") ;
        navail = StreamAvailableBits(&stream) ;
        fprintf(stderr, "test_rle8 (after decode) : available in stream = %ld bits, rcount = %d\n", navail, rcount) ;
        errors = 0 ;
        for(int i=0 ; i< (NINJ+31)/32 ; i++){
          if(mask[i] != restored[i]) errors++ ;
        }
        fprintf(stderr, "test_rle8 (after decode) : %d errors\n", errors) ;

        TIME_LOOP_EZ(100, NINJ*8, rle8_encode((void *)mask, NINJ, &stream) ; STREAM_REWRITE(stream, 1) ; ) ;
        fprintf(stderr, "rle8_encode : %s\n",timer_msg);
        STREAM_REWIND(stream, 1) ; STREAM_REWRITE(stream, 1) ;
        rle8_encode((void *)mask, NINJ, &stream) ;
        TIME_LOOP_EZ(100, NINJ*8, STREAM_REWIND(stream, 1) ; rle8_decode((void *)restored,  sizeof(restored), &stream) ;) ;
        fprintf(stderr, "rle8_decode : %s\n",timer_msg);
        fprintf(stderr, "\n") ;

        fprintf(stderr, "===== RLE4 test =====\n");
        STREAM_REWIND(stream, 1) ; STREAM_REWRITE(stream, 1) ;
        navail = StreamAvailableBits(&stream) ;
        ssize = STREAM_BITS_EMPTY(stream) ;
        fprintf(stderr, "test_rle4 (after rewrite) : size of stream = %ld bits", ssize) ;
        navail = StreamAvailableBits(&stream) ;
        fprintf(stderr, ", bits available in stream = %ld\n", navail) ;

        rcount = rle4_encode((void *)mask, NINJ, &stream) ;
        rle_stats("encoding stats4 :") ;
        navail = StreamAvailableBits(&stream) ;
        fprintf(stderr, "test_rle4 (after encode) : available in stream = %ld bits, rcount = %d\n", navail, rcount) ;

        STREAM_REWIND(stream, 1) ;
        memset(restored, 0, sizeof(restored));
        rcount = rle4_decode((void *)restored,  sizeof(restored) /*(rcount + 7 + 9)/8*/, &stream) ;
        rle_stats("decoding stats4 :") ;
        navail = StreamAvailableBits(&stream) ;
        fprintf(stderr, "test_rle4 (after decode) : available in stream = %ld bits, rcount = %d\n", navail, rcount) ;
        errors = 0 ;
        for(int i=0 ; i< (NINJ+31)/32 ; i++){
          if(mask[i] != restored[i]) errors++ ;
          if(errors == 1){
            fprintf(stderr, "i = %d, expected %8.8x, got %8.8x\n", i, mask[i], restored[i]) ;
          }
        }
        fprintf(stderr, "test_rle4 (after decode) : %d errors\n", errors) ;

        TIME_LOOP_EZ(100, NINJ*4, rle4_encode((void *)mask, NINJ, &stream) ; STREAM_REWRITE(stream, 1) ; ) ;
        fprintf(stderr, "rle4_encode : %s\n",timer_msg);
        STREAM_REWIND(stream, 1) ; STREAM_REWRITE(stream, 1) ;
        rle4_encode((void *)mask, NINJ, &stream) ;
        TIME_LOOP_EZ(100, NINJ*4, STREAM_REWIND(stream, 1) ; rle4_decode((void *)restored,  sizeof(restored), &stream) ;) ;
        fprintf(stderr, "rle4_decode : %s\n",timer_msg);
        fprintf(stderr, "\n") ;

        fprintf(stderr, "===== RLE2 test =====\n");
        uint32_t mask2[1 + NINJ/8], restored2[1 + NINJ/8] ;
        int npts = NINJ ;
        STREAM_REWIND(stream, 1) ; STREAM_REWRITE(stream, 1) ;
        ssize = STREAM_BITS_EMPTY(stream) ;
        fprintf(stderr, "test_rle2 (after rewrite) : size of stream = %ld bits", ssize) ;
        navail = StreamAvailableBits(&stream) ;
        fprintf(stderr, ", bits available in stream = %ld\n", navail) ;

        fill_mask_2(mask2, 4*sizeof(mask2)) ;
        rcount = rle2_encode(mask2, npts, &stream, 0b00);
        navail = StreamAvailableBits(&stream) ;
        fprintf(stderr, "test_rle2 (after encode) : available in stream = %ld bits, rcount = %d\n", navail, rcount) ;

        STREAM_REWIND(stream, 1) ;
        memset(restored2, 0, sizeof(restored));
        rcount = rle2_decode((void *)restored2,  sizeof(restored2)*16, &stream) ;
        navail = StreamAvailableBits(&stream) ;
        fprintf(stderr, "test_rle2 (after decode) : available in stream = %ld bits, rcount = %d\n", navail, rcount) ;
        errors = 0 ;
        uint32_t bits_in_last = 2 * (npts & 15) ;
        uint32_t lmask = ~(0xFFFFFFFFu << bits_in_last) ;
        fprintf(stderr, "%d bits in last word mask, tmask = %8.8x\n", bits_in_last, lmask) ;
        fprintf(stderr, "i = %d, mask2 %8.8x, restored2 %8.8x\n", npts/16, mask2[npts/16], restored2[npts/16]) ;
        for(int i=0 ; i<npts/16 ; i++){
          if(mask2[i] != restored2[i]){
            errors++ ;
            if(errors < 5) fprintf(stderr, "i = %d, expected %8.8x, got %8.8x\n", i, mask2[i], restored2[i]) ;
          }
        }
        if((mask2[npts/16] & lmask) != (restored2[npts/16] & lmask)){
          fprintf(stderr, "i = %d, expected %8.8x, got %8.8x\n", npts/16, mask2[npts/16], restored2[npts/16]) ;
          errors++ ;
        }
        fprintf(stderr, "test_rle2 (after decode) : %d errors\n", errors) ;
        if(errors > 0) exit(1) ;

        TIME_LOOP_EZ(100, NINJ*2, rle2_encode(mask2, npts, &stream, 0b00) ; STREAM_REWRITE(stream, 1) ; ) ;
        fprintf(stderr, "rle2_encode : %s\n",timer_msg);
        STREAM_REWIND(stream, 1) ; STREAM_REWRITE(stream, 1) ;
        rle2_encode(mask2, npts, &stream, 0b00) ;
        TIME_LOOP_EZ(100, NINJ*2, STREAM_REWIND(stream, 1) ; rle2_decode((void *)restored2,  sizeof(restored2)*16, &stream) ;) ;
        fprintf(stderr, "rle2_decode : %s\n",timer_msg);
        fprintf(stderr, "\n") ;

        fprintf(stderr, "\n") ;

        fprintf(stderr, "===== RLE1 test =====\n");
        STREAM_REWIND(stream, 1) ; STREAM_REWRITE(stream, 1) ;
        ssize = STREAM_BITS_EMPTY(stream) ;
        fprintf(stderr, "test_rle1 (after rewrite) : size of stream = %ld bits", ssize) ;
        navail = StreamAvailableBits(&stream) ;
        fprintf(stderr, ", bits available in stream = %ld\n", navail) ;

        rcount = rle1_encode((void *)mask, NINJ, &stream) ;
        rle1_stats("encoding stats1 :") ;
        navail = StreamAvailableBits(&stream) ;
        fprintf(stderr, "test_rle1 (after encode) : available in stream = %ld bits, rcount = %d\n", navail, rcount) ;
        STREAM_REWIND(stream, 1) ;
        memset(restored, 0, sizeof(restored));
        rcount = rle1_decode((void *)restored,  navail+32 , &stream) ;   // navail+32 is deliberately too large
        rle1_stats("decoding stats1 :") ;
        navail = StreamAvailableBits(&stream) ;
        fprintf(stderr, "test_rle1 (after decode) : available in stream = %ld bits, rcount = %d\n", navail, rcount) ;
        errors = 0 ;
        for(int i=0 ; i< (NINJ+31)/32 ; i++){
          if(mask[i] != restored[i]) errors++ ;
          if(errors == 1){
            fprintf(stderr, "i = %d, expected %8.8x, got %8.8x\n", i, mask[i], restored[i]) ;
          }
        }
        fprintf(stderr, "test_rle1 (after decode) : %d errors\n", errors) ;

        STREAM_REWIND(stream, 1) ; STREAM_REWRITE(stream, 1) ;
        TIME_LOOP_EZ(100, NINJ, rle1_encode((void *)mask, NINJ, &stream) ; STREAM_REWRITE(stream, 1) ; ) ;
        fprintf(stderr, "rle1_encode : %s\n",timer_msg);
        rle1_encode((void *)mask, NINJ, &stream) ;
        navail = StreamAvailableBits(&stream) ;
        TIME_LOOP_EZ(100, NINJ, STREAM_REWIND(stream, 1) ; rle1_decode((void *)restored, navail, &stream) ;) ;
        fprintf(stderr, "rle1_decode : %s\n",timer_msg);

        errors = 0 ;
        for(int i=0 ; i< (NINJ+31)/32 ; i++){
          if(mask[i] != restored[i]) errors++ ;
          if(errors == 1){
            fprintf(stderr, "i = %d, expected %8.8x, got %8.8x\n", i, mask[i], restored[i]) ;
          }
        }
        fprintf(stderr, "test_rle1 (after timing) : %d errors\n", errors) ;
        fprintf(stderr, "\n") ;

        break ;
      }    // case
      case 5:{
        fprintf(stderr, "===== RLE1 test =====\n");
        uint32_t totbits ;
        uint32_t mask[] = {                       0xFFFC07E3 ,
                                        0x00000001,
                              0x40FF000F,
                    0x00003FFF,
          0x00000001
        } ;
        uint32_t maskr[] = { 0, 0, 0, 0, 0 } ;
        for(uint32_t i=0 ; i<sizeof(mask)/sizeof(mask[0]) ; i++) { fprintf(stderr, "%8.8x ", mask[i]) ; } ; fprintf(stderr, "\n") ;
        bitstream stream = NULL_BITSTREAM ;
        InitStream(&stream, NULL, NINJ, BIT_FULL_INIT|BIT_INSERT|BIT_XTRACT|SET_BIG_ENDIAN) ;
        totbits = rle1_encode(mask, sizeof(mask)*8-30, &stream) ;
        STREAM_REWIND(stream, 1) ;
        navail = StreamAvailableBits(&stream) ;
        fprintf(stderr, "bits available in stream = %ld\n", navail) ;

        totbits = rle1_decode(maskr, navail-1, &stream) ;
        fprintf(stderr, "decode mask bits = %d\n", totbits) ;
        for(uint32_t i=0 ; i<sizeof(mask)/sizeof(mask[0]) ; i++) { fprintf(stderr, "%8.8x ", maskr[i]) ; } ; fprintf(stderr, "\n") ;
        fprintf(stderr, "\n") ;

        for(uint32_t i=0 ; i<sizeof(mask)/sizeof(mask[0]) ; i++) { mask[i] ^= 0xFFFFFFFFu ; } ;
        break ;
      }    // case
      case 6:{
        fprintf(stderr, "===== RLE2 test =====\n");
        uint32_t totbits = 0, getbits = 0, clip = 7 ;
        uint32_t mask[4], maskr[8] ;
        for(uint32_t i=0 ; i<sizeof(mask)/sizeof(mask[0]) ; i++) { mask[i] = ~ 0b1110010000 ; } ;
        bitstream stream = NULL_BITSTREAM ;
        InitStream(&stream, NULL, sizeof(mask)*2, BIT_FULL_INIT|BIT_INSERT|BIT_XTRACT|SET_BIG_ENDIAN) ;
        fprintf(stderr, "test_rle2 (after create) : size of stream = %ld bits", STREAM_BITS_EMPTY(stream)) ;
        navail = StreamAvailableBits(&stream) ;
        fprintf(stderr, ", bits available in stream = %ld\n", navail) ;

        mask[3] <<= (2*clip) ; mask[3] >>= (2*clip) ;   // set last 3 pairs to 0
        totbits = rle2_encode(mask, sizeof(mask)*4 - clip, &stream, 0b11);
        navail = StreamAvailableBits(&stream) ;
        fprintf(stderr, "totbits = %d, bits available in stream = %ld\n\n", totbits, navail) ;

        memset(maskr, 0, sizeof(maskr)) ;
        STREAM_REWIND(stream, 1) ;
        getbits = rle2_decode(maskr, sizeof(mask)*4, &stream) ;
        for(uint32_t i=0 ; i<4 ; i++){ fprintf(stderr, "%8.8x ", mask[i] ) ; } ; fprintf(stderr, " - MASK \n") ;
        for(uint32_t i=0 ; i<4 ; i++){ fprintf(stderr, "%8.8x ", maskr[i]) ; } ; fprintf(stderr, " - MASKR\n") ;
        navail = StreamAvailableBits(&stream) ;
        fprintf(stderr, "mask bits = %d, bits available in stream = %ld\n\n", getbits, navail) ;

        break ;
      }    // case
      default:{
        fprintf(stderr, "non existent mask test %d\n", test);
        break ;
      }    // case
    }    // switch
  }    // for
}    // main
