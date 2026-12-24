/*
 *  Copyright 2024 The LibYuv Project Authors. All rights reserved.
 *
 *  Use of this source code is governed by a BSD-style license
 *  that can be found in the LICENSE file in the root of the source
 *  tree. An additional intellectual property rights grant can be found
 *  in the file PATENTS. All contributing project authors may
 *  be found in the AUTHORS file in the root of the source tree.
 */

#include "libyuv/scale_row.h"

#ifdef __cplusplus
namespace libyuv {
extern "C" {
#endif

// Note: every register written by an inline asm block (vector, general
// purpose, mask/predicate, "cc" for flags and "memory" for stores) must be
// listed in its clobber list, even when the ABI treats it as caller-saved.
// With LTO/LTCG the compiler may keep values live in any register across the
// asm statement, and other OS ABIs (e.g. Windows) differ in which registers
// are callee-saved. List "memory" first, then "cc", then registers.

#if !defined(LIBYUV_DISABLE_SME) && \
    (defined(CLANG_HAS_SME) || defined(GCC_HAS_SME)) && defined(__aarch64__)

#if defined(__clang__)
#pragma clang attribute push( \
    __attribute__((target("arch=armv8.5-a+i8mm+sme"))), apply_to = function)
#elif defined(__GNUC__)
#pragma GCC push_options
#pragma GCC target("arch=armv8.5-a+i8mm+sve2+sme")
#endif

__arm_locally_streaming void ScaleRowDown2_SME(const uint8_t* src_ptr,
                                               ptrdiff_t src_stride,
                                               uint8_t* dst,
                                               int dst_width) {
  // Streaming-SVE only, no use of ZA tile.
  (void)src_stride;
  int vl;
  asm volatile(
      "cntb     %x[vl]                                       \n"
      "subs     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "b.lt     2f                                           \n"

      "1:                                                    \n"
      "ptrue    p0.b                                         \n"
      "ld2b     {z0.b, z1.b}, p0/z, [%[src_ptr]]             \n"
      "incb     %[src_ptr], all, mul #2                      \n"
      "subs     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "st1b     {z1.b}, p0, [%[dst_ptr]]                     \n"
      "incb     %[dst_ptr]                                   \n"
      "b.ge     1b                                           \n"

      "2:                                                    \n"
      "adds     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "b.eq     99f                                          \n"

      "whilelt  p0.b, wzr, %w[dst_width]                     \n"
      "ld2b     {z0.b, z1.b}, p0/z, [%[src_ptr]]             \n"
      "st1b     {z1.b}, p0, [%[dst_ptr]]                     \n"

      "99:                                                   \n"
      : [src_ptr] "+r"(src_ptr),      // %[src_ptr]
        [dst_ptr] "+r"(dst),          // %[dst_ptr]
        [dst_width] "+r"(dst_width),  // %[dst_width]
        [vl] "=&r"(vl)                // %[vl]
      :
      : "memory", "cc", "z0", "z1", "p0");
}

__arm_locally_streaming void ScaleRowDown2_16_SME(const uint16_t* src_ptr,
                                                  ptrdiff_t src_stride,
                                                  uint16_t* dst,
                                                  int dst_width) {
  // Streaming-SVE only, no use of ZA tile.
  (void)src_stride;
  int vl;
  asm volatile(
      "cnth     %x[vl]                                       \n"
      "subs     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "b.lt     2f                                           \n"

      "1:                                                    \n"
      "ptrue    p0.h                                         \n"
      "ld2h     {z0.h, z1.h}, p0/z, [%[src_ptr]]             \n"
      "incb     %[src_ptr], all, mul #2                      \n"
      "subs     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "st1h     {z1.h}, p0, [%[dst_ptr]]                     \n"
      "incb     %[dst_ptr]                                   \n"
      "b.ge     1b                                           \n"

      "2:                                                    \n"
      "adds     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "b.eq     99f                                          \n"

      "whilelt  p0.h, wzr, %w[dst_width]                     \n"
      "ld2h     {z0.h, z1.h}, p0/z, [%[src_ptr]]             \n"
      "st1h     {z1.h}, p0, [%[dst_ptr]]                     \n"

      "99:                                                   \n"
      : [src_ptr] "+r"(src_ptr),      // %[src_ptr]
        [dst_ptr] "+r"(dst),          // %[dst_ptr]
        [dst_width] "+r"(dst_width),  // %[dst_width]
        [vl] "=&r"(vl)                // %[vl]
      :
      : "memory", "cc", "z0", "z1", "p0");
}

#define SCALEUVROWDOWN2BOX_SVE                               \
  "ld2h     {z0.h, z1.h}, p0/z, [%[src_uv]]              \n" \
  "ld2h     {z2.h, z3.h}, p0/z, [%[src2_uv]]             \n" \
  "incb     %[src_uv], all, mul #2                       \n" \
  "incb     %[src2_uv], all, mul #2                      \n" \
  "uaddlb   z4.h, z0.b, z1.b                             \n" \
  "uaddlt   z5.h, z0.b, z1.b                             \n" \
  "uaddlb   z6.h, z2.b, z3.b                             \n" \
  "uaddlt   z7.h, z2.b, z3.b                             \n" \
  "add      z4.h, z4.h, z6.h                             \n" \
  "add      z5.h, z5.h, z7.h                             \n" \
  "rshrnb   z0.b, z4.h, #2                               \n" \
  "rshrnt   z0.b, z5.h, #2                               \n" \
  "st1h     {z0.h}, p0, [%[dst_uv]]                      \n" \
  "incb     %[dst_uv], all, mul #1                       \n"

__arm_locally_streaming void ScaleUVRowDown2Box_SME(const uint8_t* src_uv,
                                                    ptrdiff_t src_stride,
                                                    uint8_t* dst_uv,
                                                    int dst_width) {
  // Streaming-SVE only, no use of ZA tile.
  const uint8_t* src2_uv = src_uv + src_stride;
  int vl;
  asm volatile(
      "cnth     %x[vl]                                       \n"
      "ptrue    p1.b                                         \n"
      "subs     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "b.lt     2f                                           \n"

      "ptrue    p0.h                                         \n"
      "1:                                                    \n"  //
      SCALEUVROWDOWN2BOX_SVE
      "subs     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "b.ge     1b                                           \n"

      "2:                                                    \n"
      "adds     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "b.eq     99f                                          \n"

      "whilelt  p0.h, wzr, %w[dst_width]                     \n"  //
      SCALEUVROWDOWN2BOX_SVE

      "99:                                                   \n"
      : [src_uv] "+r"(src_uv),        // %[src_uv]
        [src2_uv] "+r"(src2_uv),      // %[src2_uv]
        [dst_uv] "+r"(dst_uv),        // %[dst_uv]
        [dst_width] "+r"(dst_width),  // %[dst_width]
        [vl] "=&r"(vl)                // %[vl]
      :
      : "memory", "cc", "z0", "z1", "z2", "z3", "z4", "z5", "z6", "z7", "p0",
        "p1");
}

#undef SCALEUVROWDOWN2BOX_SVE

__arm_locally_streaming void ScaleARGBRowDown2_SME(const uint8_t* src_argb,
                                                   ptrdiff_t src_stride,
                                                   uint8_t* dst_argb,
                                                   int dst_width) {
  // Streaming-SVE only, no use of ZA tile.
  (void)src_stride;
  int vl;
  asm volatile(
      "cntw     %x[vl]                                       \n"
      "subs     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "b.lt     2f                                           \n"

      "1:                                                    \n"
      "ptrue    p0.b                                         \n"
      "ld2w     {z0.s, z1.s}, p0/z, [%[src_argb]]            \n"
      "incb     %[src_argb], all, mul #2                     \n"
      "subs     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "st1w     {z1.s}, p0, [%[dst_argb]]                    \n"
      "incb     %[dst_argb]                                  \n"
      "b.ge     1b                                           \n"

      "2:                                                    \n"
      "adds     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "b.eq     99f                                          \n"

      "whilelt  p0.s, wzr, %w[dst_width]                     \n"
      "ld2w     {z0.s, z1.s}, p0/z, [%[src_argb]]            \n"
      "st1w     {z1.s}, p0, [%[dst_argb]]                    \n"

      "99:                                                   \n"
      : [src_argb] "+r"(src_argb),    // %[src_argb]
        [dst_argb] "+r"(dst_argb),    // %[dst_argb]
        [dst_width] "+r"(dst_width),  // %[dst_width]
        [vl] "=&r"(vl)                // %[vl]
      :
      : "memory", "cc", "z0", "z1", "p0");
}

#define SCALEARGBROWDOWN2BOX_SVE                               \
  "ld2w     {z0.s, z1.s}, p0/z, [%[src_argb]]              \n" \
  "ld2w     {z2.s, z3.s}, p0/z, [%[src2_argb]]             \n" \
  "incb     %[src_argb], all, mul #2                       \n" \
  "incb     %[src2_argb], all, mul #2                      \n" \
  "uaddlb   z4.h, z0.b, z1.b                               \n" \
  "uaddlt   z5.h, z0.b, z1.b                               \n" \
  "uaddlb   z6.h, z2.b, z3.b                               \n" \
  "uaddlt   z7.h, z2.b, z3.b                               \n" \
  "add      z4.h, z4.h, z6.h                               \n" \
  "add      z5.h, z5.h, z7.h                               \n" \
  "rshrnb   z0.b, z4.h, #2                                 \n" \
  "rshrnt   z0.b, z5.h, #2                                 \n" \
  "st1w     {z0.s}, p0, [%[dst_argb]]                      \n" \
  "incb     %[dst_argb], all, mul #1                       \n"

__arm_locally_streaming void ScaleARGBRowDown2Box_SME(const uint8_t* src_argb,
                                                      ptrdiff_t src_stride,
                                                      uint8_t* dst_argb,
                                                      int dst_width) {
  // Streaming-SVE only, no use of ZA tile.
  const uint8_t* src2_argb = src_argb + src_stride;
  int vl;
  asm volatile(
      "cntw     %x[vl]                                       \n"
      "ptrue    p1.b                                         \n"
      "subs     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "b.lt     2f                                           \n"

      "ptrue    p0.s                                         \n"
      "1:                                                    \n"  //
      SCALEARGBROWDOWN2BOX_SVE
      "subs     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "b.ge     1b                                           \n"

      "2:                                                    \n"
      "adds     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "b.eq     99f                                          \n"

      "whilelt  p0.s, wzr, %w[dst_width]                     \n"  //
      SCALEARGBROWDOWN2BOX_SVE

      "99:                                                   \n"
      : [src_argb] "+r"(src_argb),    // %[src_argb]
        [src2_argb] "+r"(src2_argb),  // %[src2_argb]
        [dst_argb] "+r"(dst_argb),    // %[dst_argb]
        [dst_width] "+r"(dst_width),  // %[dst_width]
        [vl] "=&r"(vl)                // %[vl]
      :
      : "memory", "cc", "z0", "z1", "z2", "z3", "z4", "z5", "z6", "z7", "p0",
        "p1");
}

// Scale UV columns by 3 box filter using Streaming SVE.
__arm_locally_streaming void ScaleUVAddCols3_SME(int dst_width,
                                                 int scaleval,
                                                 const uint16_t* src_uv,
                                                 uint8_t* dst_uv) {
  // Streaming-SVE only, no use of ZA tile.
  int vl;
  int vl_w;
  asm volatile(
      "cnth     %x[vl]                                       \n"
      "cntw     %x[vl_w]                                     \n"
      "dup      z6.h, %w[scaleval]                           \n"
      "ptrue    p3.h                                         \n"
      "subs     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "b.lt     2f                                           \n"

      "ptrue    p0.s                                         \n"
      "ptrue    p1.h                                         \n"
      "1:                                                    \n"
      "ld3w     {z0.s, z1.s, z2.s}, p0/z, [%[src_uv]]        \n"
      "incb     %[src_uv], all, mul #3                       \n"
      "ld3w     {z3.s, z4.s, z5.s}, p0/z, [%[src_uv]]        \n"
      "incb     %[src_uv], all, mul #3                       \n"
      "subs     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "add      z0.h, z0.h, z1.h                             \n"
      "add      z3.h, z3.h, z4.h                             \n"
      "add      z0.h, z0.h, z2.h                             \n"
      "add      z3.h, z3.h, z5.h                             \n"
      "umulh    z0.h, p3/m, z0.h, z6.h                       \n"
      "umulh    z3.h, p3/m, z3.h, z6.h                       \n"
      "uzp1     z0.b, z0.b, z3.b                             \n"
      "st1h     {z0.h}, p1, [%[dst_uv]]                      \n"
      "incb     %[dst_uv]                                    \n"
      "b.ge     1b                                           \n"

      "2:                                                    \n"
      "adds     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "b.eq     99f                                          \n"

      "whilelt  p0.s, wzr, %w[dst_width]                     \n"
      "whilelt  p2.s, %w[vl_w], %w[dst_width]                \n"
      "whilelt  p1.h, wzr, %w[dst_width]                     \n"
      "ld3w     {z0.s, z1.s, z2.s}, p0/z, [%[src_uv]]        \n"
      "incb     %[src_uv], all, mul #3                       \n"
      "ld3w     {z3.s, z4.s, z5.s}, p2/z, [%[src_uv]]        \n"
      "add      z0.h, z0.h, z1.h                             \n"
      "add      z3.h, z3.h, z4.h                             \n"
      "add      z0.h, z0.h, z2.h                             \n"
      "add      z3.h, z3.h, z5.h                             \n"
      "umulh    z0.h, p3/m, z0.h, z6.h                       \n"
      "umulh    z3.h, p3/m, z3.h, z6.h                       \n"
      "uzp1     z0.b, z0.b, z3.b                             \n"
      "st1h     {z0.h}, p1, [%[dst_uv]]                      \n"

      "99:                                                   \n"
      : [src_uv] "+r"(src_uv),        // %[src_uv]
        [dst_uv] "+r"(dst_uv),        // %[dst_uv]
        [dst_width] "+r"(dst_width),  // %[dst_width]
        [vl] "=&r"(vl),               // %[vl]
        [vl_w] "=&r"(vl_w)            // %[vl_w]
      : [scaleval] "r"(scaleval)      // %[scaleval]
      : "memory", "cc", "z0", "z1", "z2", "z3", "z4", "z5", "z6", "p0", "p1",
        "p2", "p3");
}

#define SCALEROWDOWN4BOX_SVE                             \
  "ld1w     {z0.s}, p0/z, [%[src0]]                  \n" \
  "ld1w     {z1.s}, p0/z, [%[src1]]                  \n" \
  "ld1w     {z2.s}, p0/z, [%[src2]]                  \n" \
  "ld1w     {z3.s}, p0/z, [%[src3]]                  \n" \
  "incb     %[src0]                                  \n" \
  "incb     %[src1]                                  \n" \
  "incb     %[src2]                                  \n" \
  "incb     %[src3]                                  \n" \
  "mov      z4.d, z17.d                              \n" \
  "udot     z4.s, z0.b, z16.b                        \n" \
  "udot     z4.s, z1.b, z16.b                        \n" \
  "udot     z4.s, z2.b, z16.b                        \n" \
  "udot     z4.s, z3.b, z16.b                        \n" \
  "lsr      z4.s, z4.s, #4                           \n" \
  "st1b     {z4.s}, p0, [%[dst]]                     \n" \
  "add      %[dst], %[dst], %x[vl]                   \n"

__arm_locally_streaming void ScaleRowDown4Box_SME(const uint8_t* src_ptr,
                                                  ptrdiff_t src_stride,
                                                  uint8_t* dst_ptr,
                                                  int dst_width) {
  const uint8_t* src1 = src_ptr + src_stride;
  const uint8_t* src2 = src1 + src_stride;
  const uint8_t* src3 = src2 + src_stride;
  int vl;
  asm volatile(
      "cntw     %x[vl]                                       \n"
      "dup      z16.b, #1                                    \n"
      "dup      z17.s, #8                                    \n"
      "subs     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "b.lt     2f                                           \n"

      "ptrue    p0.s                                         \n"
      "1:                                                    \n"  //
      SCALEROWDOWN4BOX_SVE
      "subs     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "b.ge     1b                                           \n"

      "2:                                                    \n"
      "adds     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "b.eq     99f                                          \n"

      "whilelt  p0.s, wzr, %w[dst_width]                     \n"  //
      SCALEROWDOWN4BOX_SVE

      "99:                                                   \n"
      : [src0] "+r"(src_ptr), [src1] "+r"(src1), [src2] "+r"(src2),
        [src3] "+r"(src3), [dst] "+r"(dst_ptr), [dst_width] "+r"(dst_width),
        [vl] "=&r"(vl)
      :
      : "memory", "cc", "z0", "z1", "z2", "z3", "z4", "z16", "z17", "p0");
}

#undef SCALEROWDOWN4BOX_SVE

#define SCALEROWDOWN4BOX_16_TAIL_SVE                     \
  "ld1d     {z0.d}, p0/z, [%[src0]]                  \n" \
  "ld1d     {z1.d}, p0/z, [%[src1]]                  \n" \
  "ld1d     {z2.d}, p0/z, [%[src2]]                  \n" \
  "ld1d     {z3.d}, p0/z, [%[src3]]                  \n" \
  "incb     %[src0]                                  \n" \
  "incb     %[src1]                                  \n" \
  "incb     %[src2]                                  \n" \
  "incb     %[src3]                                  \n" \
  "uaddlb   z4.s, z0.h, z1.h                         \n" \
  "uaddlt   z5.s, z0.h, z1.h                         \n" \
  "uaddlb   z6.s, z2.h, z3.h                         \n" \
  "uaddlt   z7.s, z2.h, z3.h                         \n" \
  "add      z4.s, z4.s, z5.s                         \n" \
  "add      z6.s, z6.s, z7.s                         \n" \
  "add      z4.s, z4.s, z6.s                         \n" \
  "lsr      z5.d, z4.d, #32                          \n" \
  "add      z4.s, z4.s, z5.s                         \n" \
  "rshrnb   z4.h, z4.s, #4                           \n" \
  "st1h     {z4.d}, p0, [%[dst]]                     \n" \
  "add      %[dst], %[dst], %x[vl], lsl #1           \n"

__arm_locally_streaming void ScaleRowDown4Box_16_SME(const uint16_t* src_ptr,
                                                     ptrdiff_t src_stride,
                                                     uint16_t* dst_ptr,
                                                     int dst_width) {
  const uint16_t* src1 = src_ptr + src_stride;
  const uint16_t* src2 = src1 + src_stride;
  const uint16_t* src3 = src2 + src_stride;
  int vl;
  asm volatile(
      "cntw     %x[vl]                                       \n"
      "subs     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "b.lt     2f                                           \n"

      "ptrue    p0.b                                         \n"
      "1:                                                    \n"
      "ld1h     {z0.h}, p0/z, [%[src0]]                      \n"
      "ld1h     {z1.h}, p0/z, [%[src0], #1, mul vl]          \n"
      "ld1h     {z2.h}, p0/z, [%[src1]]                      \n"
      "ld1h     {z3.h}, p0/z, [%[src1], #1, mul vl]          \n"
      "incb     %[src0], all, mul #2                         \n"
      "incb     %[src1], all, mul #2                         \n"
      "uaddlb   z4.s, z0.h, z2.h                             \n"
      "uaddlt   z5.s, z0.h, z2.h                             \n"
      "uaddlb   z6.s, z1.h, z3.h                             \n"
      "uaddlt   z7.s, z1.h, z3.h                             \n"
      "add      z4.s, z4.s, z5.s                             \n"
      "add      z6.s, z6.s, z7.s                             \n"
      "ld1h     {z0.h}, p0/z, [%[src2]]                      \n"
      "ld1h     {z1.h}, p0/z, [%[src2], #1, mul vl]          \n"
      "ld1h     {z2.h}, p0/z, [%[src3]]                      \n"
      "ld1h     {z3.h}, p0/z, [%[src3], #1, mul vl]          \n"
      "incb     %[src2], all, mul #2                         \n"
      "incb     %[src3], all, mul #2                         \n"
      "uaddlb   z5.s, z0.h, z2.h                             \n"
      "uaddlt   z7.s, z0.h, z2.h                             \n"
      "add      z4.s, z4.s, z5.s                             \n"
      "add      z4.s, z4.s, z7.s                             \n"
      "uaddlb   z5.s, z1.h, z3.h                             \n"
      "uaddlt   z7.s, z1.h, z3.h                             \n"
      "add      z6.s, z6.s, z5.s                             \n"
      "add      z6.s, z6.s, z7.s                             \n"
      "uzp1     z0.s, z4.s, z6.s                             \n"
      "uzp2     z1.s, z4.s, z6.s                             \n"
      "add      z4.s, z0.s, z1.s                             \n"
      "rshrnb   z4.h, z4.s, #4                               \n"
      "st1h     {z4.s}, p0, [%[dst]]                         \n"
      "add      %[dst], %[dst], %x[vl], lsl #1               \n"
      "subs     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "b.ge     1b                                           \n"

      "2:                                                    \n"
      "adds     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "b.eq     99f                                          \n"

      "cntd     %x[vl]                                       \n"
      "3:                                                    \n"
      "whilelt  p0.d, wzr, %w[dst_width]                     \n"  //
      SCALEROWDOWN4BOX_16_TAIL_SVE
      "subs     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "b.gt     3b                                           \n"

      "99:                                                   \n"
      : [src0] "+r"(src_ptr), [src1] "+r"(src1), [src2] "+r"(src2),
        [src3] "+r"(src3), [dst] "+r"(dst_ptr), [dst_width] "+r"(dst_width),
        [vl] "=&r"(vl)
      :
      : "memory", "cc", "z0", "z1", "z2", "z3", "z4", "z5", "z6", "z7", "p0");
}

#undef SCALEROWDOWN4BOX_16_TAIL_SVE

#define SCALEARGBROWDOWN4BOX_SVE                             \
  "ld4w     {z0.s, z1.s, z2.s, z3.s}, p0/z, [%[src0]]    \n" \
  "incb     %[src0], all, mul #4                         \n" \
  "uaddlb   z4.h, z0.b, z1.b                             \n" \
  "uaddlt   z5.h, z0.b, z1.b                             \n" \
  "uaddlb   z6.h, z2.b, z3.b                             \n" \
  "uaddlt   z7.h, z2.b, z3.b                             \n" \
  "add      z4.h, z4.h, z6.h                             \n" \
  "add      z5.h, z5.h, z7.h                             \n" \
  "ld4w     {z0.s, z1.s, z2.s, z3.s}, p0/z, [%[src1]]    \n" \
  "incb     %[src1], all, mul #4                         \n" \
  "uaddlb   z6.h, z0.b, z1.b                             \n" \
  "uaddlt   z7.h, z0.b, z1.b                             \n" \
  "add      z4.h, z4.h, z6.h                             \n" \
  "add      z5.h, z5.h, z7.h                             \n" \
  "uaddlb   z6.h, z2.b, z3.b                             \n" \
  "uaddlt   z7.h, z2.b, z3.b                             \n" \
  "add      z4.h, z4.h, z6.h                             \n" \
  "add      z5.h, z5.h, z7.h                             \n" \
  "ld4w     {z0.s, z1.s, z2.s, z3.s}, p0/z, [%[src2]]    \n" \
  "incb     %[src2], all, mul #4                         \n" \
  "uaddlb   z6.h, z0.b, z1.b                             \n" \
  "uaddlt   z7.h, z0.b, z1.b                             \n" \
  "add      z4.h, z4.h, z6.h                             \n" \
  "add      z5.h, z5.h, z7.h                             \n" \
  "uaddlb   z6.h, z2.b, z3.b                             \n" \
  "uaddlt   z7.h, z2.b, z3.b                             \n" \
  "add      z4.h, z4.h, z6.h                             \n" \
  "add      z5.h, z5.h, z7.h                             \n" \
  "ld4w     {z0.s, z1.s, z2.s, z3.s}, p0/z, [%[src3]]    \n" \
  "incb     %[src3], all, mul #4                         \n" \
  "uaddlb   z6.h, z0.b, z1.b                             \n" \
  "uaddlt   z7.h, z0.b, z1.b                             \n" \
  "add      z4.h, z4.h, z6.h                             \n" \
  "add      z5.h, z5.h, z7.h                             \n" \
  "uaddlb   z6.h, z2.b, z3.b                             \n" \
  "uaddlt   z7.h, z2.b, z3.b                             \n" \
  "add      z4.h, z4.h, z6.h                             \n" \
  "add      z5.h, z5.h, z7.h                             \n" \
  "rshrnb   z0.b, z4.h, #4                               \n" \
  "rshrnt   z0.b, z5.h, #4                               \n" \
  "st1w     {z0.s}, p0, [%[dst]]                         \n" \
  "incb     %[dst]                                       \n"

__arm_locally_streaming void ScaleARGBRowDown4Box_SME(const uint8_t* src_argb,
                                                      ptrdiff_t src_stride,
                                                      uint8_t* dst_argb,
                                                      int dst_width) {
  const uint8_t* src1 = src_argb + src_stride;
  const uint8_t* src2 = src1 + src_stride;
  const uint8_t* src3 = src2 + src_stride;
  int vl;
  asm volatile(
      "cntw     %x[vl]                                       \n"
      "subs     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "b.lt     2f                                           \n"

      "ptrue    p0.s                                         \n"
      "1:                                                    \n"  //
      SCALEARGBROWDOWN4BOX_SVE
      "subs     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "b.ge     1b                                           \n"

      "2:                                                    \n"
      "adds     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "b.eq     99f                                          \n"

      "whilelt  p0.s, wzr, %w[dst_width]                     \n"  //
      SCALEARGBROWDOWN4BOX_SVE

      "99:                                                   \n"
      : [src0] "+r"(src_argb), [src1] "+r"(src1), [src2] "+r"(src2),
        [src3] "+r"(src3), [dst] "+r"(dst_argb), [dst_width] "+r"(dst_width),
        [vl] "=&r"(vl)
      :
      : "memory", "cc", "z0", "z1", "z2", "z3", "z4", "z5", "z6", "z7", "p0");
}

#undef SCALEARGBROWDOWN4BOX_SVE

#define SCALEUVROWDOWN4BOX_SVE                               \
  "mov      z4.s, #0                                     \n" \
  "mov      z5.s, #0                                     \n" \
  "ld2b     {z0.b, z1.b}, p0/z, [%[src0]]                \n" \
  "incb     %[src0], all, mul #2                         \n" \
  "udot     z4.s, z0.b, z2.b                             \n" \
  "udot     z5.s, z1.b, z2.b                             \n" \
  "ld2b     {z0.b, z1.b}, p0/z, [%[src1]]                \n" \
  "incb     %[src1], all, mul #2                         \n" \
  "udot     z4.s, z0.b, z2.b                             \n" \
  "udot     z5.s, z1.b, z2.b                             \n" \
  "ld2b     {z0.b, z1.b}, p0/z, [%[src2]]                \n" \
  "incb     %[src2], all, mul #2                         \n" \
  "udot     z4.s, z0.b, z2.b                             \n" \
  "udot     z5.s, z1.b, z2.b                             \n" \
  "ld2b     {z0.b, z1.b}, p0/z, [%[src3]]                \n" \
  "incb     %[src3], all, mul #2                         \n" \
  "udot     z4.s, z0.b, z2.b                             \n" \
  "udot     z5.s, z1.b, z2.b                             \n" \
  "trn1     z0.h, z4.h, z5.h                             \n" \
  "rshrnb   z0.b, z0.h, #4                               \n" \
  "st1b     {z0.h}, p1, [%[dst]]                         \n" \
  "add      %[dst], %[dst], %x[vl], lsl #1               \n"

__arm_locally_streaming void ScaleUVRowDown4Box_SME(const uint8_t* src_uv,
                                                    ptrdiff_t src_stride,
                                                    uint8_t* dst_uv,
                                                    int dst_width) {
  const uint8_t* src1 = src_uv + src_stride;
  const uint8_t* src2 = src1 + src_stride;
  const uint8_t* src3 = src2 + src_stride;
  int vl, tmp;
  asm volatile(
      "dup      z2.b, #1                                     \n"
      "cntw     %x[vl]                                       \n"
      "subs     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "b.lt     2f                                           \n"

      "ptrue    p0.b                                         \n"
      "ptrue    p1.h                                         \n"
      "1:                                                    \n"  //
      SCALEUVROWDOWN4BOX_SVE
      "subs     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "b.ge     1b                                           \n"

      "2:                                                    \n"
      "adds     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "b.eq     99f                                          \n"

      "lsl      %w[tmp], %w[dst_width], #2                   \n"
      "whilelt  p0.b, wzr, %w[tmp]                           \n"
      "lsl      %w[tmp], %w[dst_width], #1                   \n"
      "whilelt  p1.h, wzr, %w[tmp]                           \n"  //
      SCALEUVROWDOWN4BOX_SVE

      "99:                                                   \n"
      : [src0] "+r"(src_uv), [src1] "+r"(src1), [src2] "+r"(src2),
        [src3] "+r"(src3), [dst] "+r"(dst_uv), [dst_width] "+r"(dst_width),
        [vl] "=&r"(vl), [tmp] "=&r"(tmp)
      :
      : "memory", "cc", "z0", "z1", "z2", "z4", "z5", "p0", "p1");
}

#undef SCALEUVROWDOWN4BOX_SVE

#define SCALEUVROWDOWN4BOX_16_SVE                            \
  "ld4w     {z0.s, z1.s, z2.s, z3.s}, p0/z, [%[src0]]    \n" \
  "incb     %[src0], all, mul #4                         \n" \
  "uaddlb   z4.s, z0.h, z1.h                             \n" \
  "uaddlt   z5.s, z0.h, z1.h                             \n" \
  "uaddlb   z6.s, z2.h, z3.h                             \n" \
  "uaddlt   z7.s, z2.h, z3.h                             \n" \
  "add      z4.s, z4.s, z6.s                             \n" \
  "add      z5.s, z5.s, z7.s                             \n" \
  "ld4w     {z0.s, z1.s, z2.s, z3.s}, p0/z, [%[src1]]    \n" \
  "incb     %[src1], all, mul #4                         \n" \
  "uaddlb   z6.s, z0.h, z1.h                             \n" \
  "uaddlt   z7.s, z0.h, z1.h                             \n" \
  "add      z4.s, z4.s, z6.s                             \n" \
  "add      z5.s, z5.s, z7.s                             \n" \
  "uaddlb   z6.s, z2.h, z3.h                             \n" \
  "uaddlt   z7.s, z2.h, z3.h                             \n" \
  "add      z4.s, z4.s, z6.s                             \n" \
  "add      z5.s, z5.s, z7.s                             \n" \
  "ld4w     {z0.s, z1.s, z2.s, z3.s}, p0/z, [%[src2]]    \n" \
  "incb     %[src2], all, mul #4                         \n" \
  "uaddlb   z6.s, z0.h, z1.h                             \n" \
  "uaddlt   z7.s, z0.h, z1.h                             \n" \
  "add      z4.s, z4.s, z6.s                             \n" \
  "add      z5.s, z5.s, z7.s                             \n" \
  "uaddlb   z6.s, z2.h, z3.h                             \n" \
  "uaddlt   z7.s, z2.h, z3.h                             \n" \
  "add      z4.s, z4.s, z6.s                             \n" \
  "add      z5.s, z5.s, z7.s                             \n" \
  "ld4w     {z0.s, z1.s, z2.s, z3.s}, p0/z, [%[src3]]    \n" \
  "incb     %[src3], all, mul #4                         \n" \
  "uaddlb   z6.s, z0.h, z1.h                             \n" \
  "uaddlt   z7.s, z0.h, z1.h                             \n" \
  "add      z4.s, z4.s, z6.s                             \n" \
  "add      z5.s, z5.s, z7.s                             \n" \
  "uaddlb   z6.s, z2.h, z3.h                             \n" \
  "uaddlt   z7.s, z2.h, z3.h                             \n" \
  "add      z4.s, z4.s, z6.s                             \n" \
  "add      z5.s, z5.s, z7.s                             \n" \
  "rshrnb   z0.h, z4.s, #4                               \n" \
  "rshrnt   z0.h, z5.s, #4                               \n" \
  "st1w     {z0.s}, p0, [%[dst]]                         \n" \
  "incb     %[dst]                                       \n"

__arm_locally_streaming void ScaleUVRowDown4Box_16_SME(const uint16_t* src_uv,
                                                       ptrdiff_t src_stride,
                                                       uint16_t* dst_uv,
                                                       int dst_width) {
  const uint16_t* src1 = src_uv + src_stride;
  const uint16_t* src2 = src1 + src_stride;
  const uint16_t* src3 = src2 + src_stride;
  int vl;
  asm volatile(
      "cntw     %x[vl]                                       \n"
      "subs     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "b.lt     2f                                           \n"

      "ptrue    p0.s                                         \n"
      "1:                                                    \n"  //
      SCALEUVROWDOWN4BOX_16_SVE
      "subs     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "b.ge     1b                                           \n"

      "2:                                                    \n"
      "adds     %w[dst_width], %w[dst_width], %w[vl]         \n"
      "b.eq     99f                                          \n"

      "whilelt  p0.s, wzr, %w[dst_width]                     \n"  //
      SCALEUVROWDOWN4BOX_16_SVE

      "99:                                                   \n"
      : [src0] "+r"(src_uv), [src1] "+r"(src1), [src2] "+r"(src2),
        [src3] "+r"(src3), [dst] "+r"(dst_uv), [dst_width] "+r"(dst_width),
        [vl] "=&r"(vl)
      :
      : "memory", "cc", "z0", "z1", "z2", "z3", "z4", "z5", "z6", "z7", "p0");
}

#undef SCALEUVROWDOWN4BOX_16_SVE

#if defined(__clang__)
#pragma clang attribute pop
#elif defined(__GNUC__)
#pragma GCC pop_options
#endif

#endif  // !defined(LIBYUV_DISABLE_SME) && (defined(CLANG_HAS_SME) ||
        // defined(GCC_HAS_SME)) && defined(__aarch64__)

#ifdef __cplusplus
}  // extern "C"
}  // namespace libyuv
#endif
