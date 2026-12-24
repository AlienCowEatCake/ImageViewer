/*
 *  Copyright 2011 The LibYuv Project Authors. All rights reserved.
 *
 *  Use of this source code is governed by a BSD-style license
 *  that can be found in the LICENSE file in the root of the source
 *  tree. An additional intellectual property rights grant can be found
 *  in the file PATENTS. All contributing project authors may
 *  be found in the AUTHORS file in the root of the source tree.
 */

#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "../unit_test/unit_test.h"
#include "libyuv/cpu_id.h"
#include "libyuv/planar_functions.h"
#include "libyuv/scale.h"
#include "libyuv/scale_row.h"

#define STRINGIZE(line) #line
#define FILELINESTR(file, line) file ":" STRINGIZE(line)

#if (defined(__riscv) && !defined(__clang__)) || defined(__hexagon__)
#define DISABLE_SLOW_TESTS
#undef ENABLE_FULL_TESTS
#endif

#ifndef DISABLE_SLOW_TESTS
// FULL TESTS test many variations of the same code.
#define ENABLE_FULL_TESTS
#endif

namespace libyuv {

// Test scaling with C vs Opt and return maximum pixel difference. 0 = exact.
static int I420TestFilter(int src_width,
                          int src_height,
                          int dst_width,
                          int dst_height,
                          FilterMode f,
                          int benchmark_iterations,
                          int disable_cpu_flags,
                          int benchmark_cpu_info) {
  if (!SizeValid(src_width, src_height, dst_width, dst_height)) {
    return 0;
  }

  int i, j;
  int src_width_uv = (Abs(src_width) + 1) >> 1;
  int src_height_uv = (Abs(src_height) + 1) >> 1;

  int64_t src_y_plane_size = (Abs(src_width)) * (Abs(src_height));
  int64_t src_uv_plane_size = (src_width_uv) * (src_height_uv);

  int src_stride_y = Abs(src_width);
  int src_stride_uv = src_width_uv;

  align_buffer_page_end(src_y, src_y_plane_size);
  align_buffer_page_end(src_u, src_uv_plane_size);
  align_buffer_page_end(src_v, src_uv_plane_size);
  if (!src_y || !src_u || !src_v) {
    printf("Skipped.  Alloc failed " FILELINESTR(__FILE__, __LINE__) "\n");
    return 0;
  }
  MemRandomize(src_y, src_y_plane_size);
  MemRandomize(src_u, src_uv_plane_size);
  MemRandomize(src_v, src_uv_plane_size);

  int dst_width_uv = (dst_width + 1) >> 1;
  int dst_height_uv = (dst_height + 1) >> 1;

  int64_t dst_y_plane_size = (dst_width) * (dst_height);
  int64_t dst_uv_plane_size = (dst_width_uv) * (dst_height_uv);

  int dst_stride_y = dst_width;
  int dst_stride_uv = dst_width_uv;

  align_buffer_page_end(dst_y_c, dst_y_plane_size);
  align_buffer_page_end(dst_u_c, dst_uv_plane_size);
  align_buffer_page_end(dst_v_c, dst_uv_plane_size);
  align_buffer_page_end(dst_y_opt, dst_y_plane_size);
  align_buffer_page_end(dst_u_opt, dst_uv_plane_size);
  align_buffer_page_end(dst_v_opt, dst_uv_plane_size);
  if (!dst_y_c || !dst_u_c || !dst_v_c || !dst_y_opt || !dst_u_opt ||
      !dst_v_opt) {
    printf("Skipped.  Alloc failed " FILELINESTR(__FILE__, __LINE__) "\n");
    return 0;
  }

  MaskCpuFlags(disable_cpu_flags);  // Disable all CPU optimization.
  double c_time = get_time();
  I420Scale(src_y, src_stride_y, src_u, src_stride_uv, src_v, src_stride_uv,
            src_width, src_height, dst_y_c, dst_stride_y, dst_u_c,
            dst_stride_uv, dst_v_c, dst_stride_uv, dst_width, dst_height, f);
  c_time = (get_time() - c_time);

  MaskCpuFlags(benchmark_cpu_info);  // Enable all CPU optimization.
  double opt_time = get_time();
  for (i = 0; i < benchmark_iterations; ++i) {
    I420Scale(src_y, src_stride_y, src_u, src_stride_uv, src_v, src_stride_uv,
              src_width, src_height, dst_y_opt, dst_stride_y, dst_u_opt,
              dst_stride_uv, dst_v_opt, dst_stride_uv, dst_width, dst_height,
              f);
  }
  opt_time = (get_time() - opt_time) / benchmark_iterations;
  // Report performance of C vs OPT.
  printf("filter %d - %8d us C - %8d us OPT\n", f,
         static_cast<int>(c_time * 1e6), static_cast<int>(opt_time * 1e6));

  // C version may be a little off from the optimized. Order of
  //  operations may introduce rounding somewhere. So do a difference
  //  of the buffers and look to see that the max difference is not
  //  over 3.
  int max_diff = 0;
  for (i = 0; i < (dst_height); ++i) {
    for (j = 0; j < (dst_width); ++j) {
      int abs_diff = Abs(dst_y_c[(i * dst_stride_y) + j] -
                         dst_y_opt[(i * dst_stride_y) + j]);
      if (abs_diff > max_diff) {
        max_diff = abs_diff;
      }
    }
  }

  for (i = 0; i < (dst_height_uv); ++i) {
    for (j = 0; j < (dst_width_uv); ++j) {
      int abs_diff = Abs(dst_u_c[(i * dst_stride_uv) + j] -
                         dst_u_opt[(i * dst_stride_uv) + j]);
      if (abs_diff > max_diff) {
        max_diff = abs_diff;
      }
      abs_diff = Abs(dst_v_c[(i * dst_stride_uv) + j] -
                     dst_v_opt[(i * dst_stride_uv) + j]);
      if (abs_diff > max_diff) {
        max_diff = abs_diff;
      }
    }
  }

  free_aligned_buffer_page_end(dst_y_c);
  free_aligned_buffer_page_end(dst_u_c);
  free_aligned_buffer_page_end(dst_v_c);
  free_aligned_buffer_page_end(dst_y_opt);
  free_aligned_buffer_page_end(dst_u_opt);
  free_aligned_buffer_page_end(dst_v_opt);
  free_aligned_buffer_page_end(src_y);
  free_aligned_buffer_page_end(src_u);
  free_aligned_buffer_page_end(src_v);

  return max_diff;
}

// Test scaling with 8 bit C vs 12 bit C and return maximum pixel difference.
// 0 = exact.
static int I420TestFilter_12(int src_width,
                             int src_height,
                             int dst_width,
                             int dst_height,
                             FilterMode f,
                             int benchmark_iterations,
                             int disable_cpu_flags,
                             int benchmark_cpu_info) {
  if (!SizeValid(src_width, src_height, dst_width, dst_height)) {
    return 0;
  }

  int i;
  int src_width_uv = (Abs(src_width) + 1) >> 1;
  int src_height_uv = (Abs(src_height) + 1) >> 1;

  int64_t src_y_plane_size = (Abs(src_width)) * (Abs(src_height));
  int64_t src_uv_plane_size = (src_width_uv) * (src_height_uv);

  int src_stride_y = Abs(src_width);
  int src_stride_uv = src_width_uv;

  align_buffer_page_end(src_y, src_y_plane_size);
  align_buffer_page_end(src_u, src_uv_plane_size);
  align_buffer_page_end(src_v, src_uv_plane_size);
  align_buffer_page_end(src_y_12, src_y_plane_size * 2);
  align_buffer_page_end(src_u_12, src_uv_plane_size * 2);
  align_buffer_page_end(src_v_12, src_uv_plane_size * 2);
  if (!src_y || !src_u || !src_v || !src_y_12 || !src_u_12 || !src_v_12) {
    printf("Skipped.  Alloc failed " FILELINESTR(__FILE__, __LINE__) "\n");
    return 0;
  }
  uint16_t* p_src_y_12 = reinterpret_cast<uint16_t*>(src_y_12);
  uint16_t* p_src_u_12 = reinterpret_cast<uint16_t*>(src_u_12);
  uint16_t* p_src_v_12 = reinterpret_cast<uint16_t*>(src_v_12);

  MemRandomize(src_y, src_y_plane_size);
  MemRandomize(src_u, src_uv_plane_size);
  MemRandomize(src_v, src_uv_plane_size);

  for (i = 0; i < src_y_plane_size; ++i) {
    p_src_y_12[i] = src_y[i];
  }
  for (i = 0; i < src_uv_plane_size; ++i) {
    p_src_u_12[i] = src_u[i];
    p_src_v_12[i] = src_v[i];
  }

  int dst_width_uv = (dst_width + 1) >> 1;
  int dst_height_uv = (dst_height + 1) >> 1;

  int dst_y_plane_size = (dst_width) * (dst_height);
  int dst_uv_plane_size = (dst_width_uv) * (dst_height_uv);

  int dst_stride_y = dst_width;
  int dst_stride_uv = dst_width_uv;

  align_buffer_page_end(dst_y_8, dst_y_plane_size);
  align_buffer_page_end(dst_u_8, dst_uv_plane_size);
  align_buffer_page_end(dst_v_8, dst_uv_plane_size);
  align_buffer_page_end(dst_y_12, dst_y_plane_size * 2);
  align_buffer_page_end(dst_u_12, dst_uv_plane_size * 2);
  align_buffer_page_end(dst_v_12, dst_uv_plane_size * 2);

  uint16_t* p_dst_y_12 = reinterpret_cast<uint16_t*>(dst_y_12);
  uint16_t* p_dst_u_12 = reinterpret_cast<uint16_t*>(dst_u_12);
  uint16_t* p_dst_v_12 = reinterpret_cast<uint16_t*>(dst_v_12);

  MaskCpuFlags(disable_cpu_flags);  // Disable all CPU optimization.
  I420Scale(src_y, src_stride_y, src_u, src_stride_uv, src_v, src_stride_uv,
            src_width, src_height, dst_y_8, dst_stride_y, dst_u_8,
            dst_stride_uv, dst_v_8, dst_stride_uv, dst_width, dst_height, f);
  MaskCpuFlags(benchmark_cpu_info);  // Enable all CPU optimization.
  for (i = 0; i < benchmark_iterations; ++i) {
    I420Scale_12(p_src_y_12, src_stride_y, p_src_u_12, src_stride_uv,
                 p_src_v_12, src_stride_uv, src_width, src_height, p_dst_y_12,
                 dst_stride_y, p_dst_u_12, dst_stride_uv, p_dst_v_12,
                 dst_stride_uv, dst_width, dst_height, f);
  }

  // Expect an exact match.
  int max_diff = 0;
  for (i = 0; i < dst_y_plane_size; ++i) {
    int abs_diff = Abs(dst_y_8[i] - p_dst_y_12[i]);
    if (abs_diff > max_diff) {
      max_diff = abs_diff;
    }
  }
  for (i = 0; i < dst_uv_plane_size; ++i) {
    int abs_diff = Abs(dst_u_8[i] - p_dst_u_12[i]);
    if (abs_diff > max_diff) {
      max_diff = abs_diff;
    }
    abs_diff = Abs(dst_v_8[i] - p_dst_v_12[i]);
    if (abs_diff > max_diff) {
      max_diff = abs_diff;
    }
  }

  free_aligned_buffer_page_end(dst_y_8);
  free_aligned_buffer_page_end(dst_u_8);
  free_aligned_buffer_page_end(dst_v_8);
  free_aligned_buffer_page_end(dst_y_12);
  free_aligned_buffer_page_end(dst_u_12);
  free_aligned_buffer_page_end(dst_v_12);
  free_aligned_buffer_page_end(src_y);
  free_aligned_buffer_page_end(src_u);
  free_aligned_buffer_page_end(src_v);
  free_aligned_buffer_page_end(src_y_12);
  free_aligned_buffer_page_end(src_u_12);
  free_aligned_buffer_page_end(src_v_12);

  return max_diff;
}

// Test scaling with 8 bit C vs 16 bit C and return maximum pixel difference.
// 0 = exact.
static int I420TestFilter_16(int src_width,
                             int src_height,
                             int dst_width,
                             int dst_height,
                             FilterMode f,
                             int benchmark_iterations,
                             int disable_cpu_flags,
                             int benchmark_cpu_info) {
  if (!SizeValid(src_width, src_height, dst_width, dst_height)) {
    return 0;
  }

  int i;
  int src_width_uv = (Abs(src_width) + 1) >> 1;
  int src_height_uv = (Abs(src_height) + 1) >> 1;

  int64_t src_y_plane_size = (Abs(src_width)) * (Abs(src_height));
  int64_t src_uv_plane_size = (src_width_uv) * (src_height_uv);

  int src_stride_y = Abs(src_width);
  int src_stride_uv = src_width_uv;

  align_buffer_page_end(src_y, src_y_plane_size);
  align_buffer_page_end(src_u, src_uv_plane_size);
  align_buffer_page_end(src_v, src_uv_plane_size);
  align_buffer_page_end(src_y_16, src_y_plane_size * 2);
  align_buffer_page_end(src_u_16, src_uv_plane_size * 2);
  align_buffer_page_end(src_v_16, src_uv_plane_size * 2);
  if (!src_y || !src_u || !src_v || !src_y_16 || !src_u_16 || !src_v_16) {
    printf("Skipped.  Alloc failed " FILELINESTR(__FILE__, __LINE__) "\n");
    return 0;
  }
  uint16_t* p_src_y_16 = reinterpret_cast<uint16_t*>(src_y_16);
  uint16_t* p_src_u_16 = reinterpret_cast<uint16_t*>(src_u_16);
  uint16_t* p_src_v_16 = reinterpret_cast<uint16_t*>(src_v_16);

  MemRandomize(src_y, src_y_plane_size);
  MemRandomize(src_u, src_uv_plane_size);
  MemRandomize(src_v, src_uv_plane_size);

  for (i = 0; i < src_y_plane_size; ++i) {
    p_src_y_16[i] = src_y[i];
  }
  for (i = 0; i < src_uv_plane_size; ++i) {
    p_src_u_16[i] = src_u[i];
    p_src_v_16[i] = src_v[i];
  }

  int dst_width_uv = (dst_width + 1) >> 1;
  int dst_height_uv = (dst_height + 1) >> 1;

  int dst_y_plane_size = (dst_width) * (dst_height);
  int dst_uv_plane_size = (dst_width_uv) * (dst_height_uv);

  int dst_stride_y = dst_width;
  int dst_stride_uv = dst_width_uv;

  align_buffer_page_end(dst_y_8, dst_y_plane_size);
  align_buffer_page_end(dst_u_8, dst_uv_plane_size);
  align_buffer_page_end(dst_v_8, dst_uv_plane_size);
  align_buffer_page_end(dst_y_16, dst_y_plane_size * 2);
  align_buffer_page_end(dst_u_16, dst_uv_plane_size * 2);
  align_buffer_page_end(dst_v_16, dst_uv_plane_size * 2);

  uint16_t* p_dst_y_16 = reinterpret_cast<uint16_t*>(dst_y_16);
  uint16_t* p_dst_u_16 = reinterpret_cast<uint16_t*>(dst_u_16);
  uint16_t* p_dst_v_16 = reinterpret_cast<uint16_t*>(dst_v_16);

  MaskCpuFlags(disable_cpu_flags);  // Disable all CPU optimization.
  I420Scale(src_y, src_stride_y, src_u, src_stride_uv, src_v, src_stride_uv,
            src_width, src_height, dst_y_8, dst_stride_y, dst_u_8,
            dst_stride_uv, dst_v_8, dst_stride_uv, dst_width, dst_height, f);
  MaskCpuFlags(benchmark_cpu_info);  // Enable all CPU optimization.
  for (i = 0; i < benchmark_iterations; ++i) {
    I420Scale_16(p_src_y_16, src_stride_y, p_src_u_16, src_stride_uv,
                 p_src_v_16, src_stride_uv, src_width, src_height, p_dst_y_16,
                 dst_stride_y, p_dst_u_16, dst_stride_uv, p_dst_v_16,
                 dst_stride_uv, dst_width, dst_height, f);
  }

  // Expect an exact match.
  int max_diff = 0;
  for (i = 0; i < dst_y_plane_size; ++i) {
    int abs_diff = Abs(dst_y_8[i] - p_dst_y_16[i]);
    if (abs_diff > max_diff) {
      max_diff = abs_diff;
    }
  }
  for (i = 0; i < dst_uv_plane_size; ++i) {
    int abs_diff = Abs(dst_u_8[i] - p_dst_u_16[i]);
    if (abs_diff > max_diff) {
      max_diff = abs_diff;
    }
    abs_diff = Abs(dst_v_8[i] - p_dst_v_16[i]);
    if (abs_diff > max_diff) {
      max_diff = abs_diff;
    }
  }

  free_aligned_buffer_page_end(dst_y_8);
  free_aligned_buffer_page_end(dst_u_8);
  free_aligned_buffer_page_end(dst_v_8);
  free_aligned_buffer_page_end(dst_y_16);
  free_aligned_buffer_page_end(dst_u_16);
  free_aligned_buffer_page_end(dst_v_16);
  free_aligned_buffer_page_end(src_y);
  free_aligned_buffer_page_end(src_u);
  free_aligned_buffer_page_end(src_v);
  free_aligned_buffer_page_end(src_y_16);
  free_aligned_buffer_page_end(src_u_16);
  free_aligned_buffer_page_end(src_v_16);

  return max_diff;
}

// Test scaling with C vs Opt and return maximum pixel difference. 0 = exact.
static int I444TestFilter(int src_width,
                          int src_height,
                          int dst_width,
                          int dst_height,
                          FilterMode f,
                          int benchmark_iterations,
                          int disable_cpu_flags,
                          int benchmark_cpu_info) {
  if (!SizeValid(src_width, src_height, dst_width, dst_height)) {
    return 0;
  }

  int i, j;
  int src_width_uv = Abs(src_width);
  int src_height_uv = Abs(src_height);

  int64_t src_y_plane_size = (Abs(src_width)) * (Abs(src_height));
  int64_t src_uv_plane_size = (src_width_uv) * (src_height_uv);

  int src_stride_y = Abs(src_width);
  int src_stride_uv = src_width_uv;

  align_buffer_page_end(src_y, src_y_plane_size);
  align_buffer_page_end(src_u, src_uv_plane_size);
  align_buffer_page_end(src_v, src_uv_plane_size);
  if (!src_y || !src_u || !src_v) {
    printf("Skipped.  Alloc failed " FILELINESTR(__FILE__, __LINE__) "\n");
    return 0;
  }
  MemRandomize(src_y, src_y_plane_size);
  MemRandomize(src_u, src_uv_plane_size);
  MemRandomize(src_v, src_uv_plane_size);

  int dst_width_uv = dst_width;
  int dst_height_uv = dst_height;

  int64_t dst_y_plane_size = (dst_width) * (dst_height);
  int64_t dst_uv_plane_size = (dst_width_uv) * (dst_height_uv);

  int dst_stride_y = dst_width;
  int dst_stride_uv = dst_width_uv;

  align_buffer_page_end(dst_y_c, dst_y_plane_size);
  align_buffer_page_end(dst_u_c, dst_uv_plane_size);
  align_buffer_page_end(dst_v_c, dst_uv_plane_size);
  align_buffer_page_end(dst_y_opt, dst_y_plane_size);
  align_buffer_page_end(dst_u_opt, dst_uv_plane_size);
  align_buffer_page_end(dst_v_opt, dst_uv_plane_size);
  if (!dst_y_c || !dst_u_c || !dst_v_c || !dst_y_opt || !dst_u_opt ||
      !dst_v_opt) {
    printf("Skipped.  Alloc failed " FILELINESTR(__FILE__, __LINE__) "\n");
    return 0;
  }

  MaskCpuFlags(disable_cpu_flags);  // Disable all CPU optimization.
  double c_time = get_time();
  I444Scale(src_y, src_stride_y, src_u, src_stride_uv, src_v, src_stride_uv,
            src_width, src_height, dst_y_c, dst_stride_y, dst_u_c,
            dst_stride_uv, dst_v_c, dst_stride_uv, dst_width, dst_height, f);
  c_time = (get_time() - c_time);

  MaskCpuFlags(benchmark_cpu_info);  // Enable all CPU optimization.
  double opt_time = get_time();
  for (i = 0; i < benchmark_iterations; ++i) {
    I444Scale(src_y, src_stride_y, src_u, src_stride_uv, src_v, src_stride_uv,
              src_width, src_height, dst_y_opt, dst_stride_y, dst_u_opt,
              dst_stride_uv, dst_v_opt, dst_stride_uv, dst_width, dst_height,
              f);
  }
  opt_time = (get_time() - opt_time) / benchmark_iterations;
  // Report performance of C vs OPT.
  printf("filter %d - %8d us C - %8d us OPT\n", f,
         static_cast<int>(c_time * 1e6), static_cast<int>(opt_time * 1e6));

  // C version may be a little off from the optimized. Order of
  //  operations may introduce rounding somewhere. So do a difference
  //  of the buffers and look to see that the max difference is not
  //  over 3.
  int max_diff = 0;
  for (i = 0; i < (dst_height); ++i) {
    for (j = 0; j < (dst_width); ++j) {
      int abs_diff = Abs(dst_y_c[(i * dst_stride_y) + j] -
                         dst_y_opt[(i * dst_stride_y) + j]);
      if (abs_diff > max_diff) {
        max_diff = abs_diff;
      }
    }
  }

  for (i = 0; i < (dst_height_uv); ++i) {
    for (j = 0; j < (dst_width_uv); ++j) {
      int abs_diff = Abs(dst_u_c[(i * dst_stride_uv) + j] -
                         dst_u_opt[(i * dst_stride_uv) + j]);
      if (abs_diff > max_diff) {
        max_diff = abs_diff;
      }
      abs_diff = Abs(dst_v_c[(i * dst_stride_uv) + j] -
                     dst_v_opt[(i * dst_stride_uv) + j]);
      if (abs_diff > max_diff) {
        max_diff = abs_diff;
      }
    }
  }

  free_aligned_buffer_page_end(dst_y_c);
  free_aligned_buffer_page_end(dst_u_c);
  free_aligned_buffer_page_end(dst_v_c);
  free_aligned_buffer_page_end(dst_y_opt);
  free_aligned_buffer_page_end(dst_u_opt);
  free_aligned_buffer_page_end(dst_v_opt);
  free_aligned_buffer_page_end(src_y);
  free_aligned_buffer_page_end(src_u);
  free_aligned_buffer_page_end(src_v);

  return max_diff;
}

// Test scaling with 8 bit C vs 12 bit C and return maximum pixel difference.
// 0 = exact.
static int I444TestFilter_12(int src_width,
                             int src_height,
                             int dst_width,
                             int dst_height,
                             FilterMode f,
                             int benchmark_iterations,
                             int disable_cpu_flags,
                             int benchmark_cpu_info) {
  if (!SizeValid(src_width, src_height, dst_width, dst_height)) {
    return 0;
  }

  int i;
  int src_width_uv = Abs(src_width);
  int src_height_uv = Abs(src_height);

  int64_t src_y_plane_size = (Abs(src_width)) * (Abs(src_height));
  int64_t src_uv_plane_size = (src_width_uv) * (src_height_uv);

  int src_stride_y = Abs(src_width);
  int src_stride_uv = src_width_uv;

  align_buffer_page_end(src_y, src_y_plane_size);
  align_buffer_page_end(src_u, src_uv_plane_size);
  align_buffer_page_end(src_v, src_uv_plane_size);
  align_buffer_page_end(src_y_12, src_y_plane_size * 2);
  align_buffer_page_end(src_u_12, src_uv_plane_size * 2);
  align_buffer_page_end(src_v_12, src_uv_plane_size * 2);
  if (!src_y || !src_u || !src_v || !src_y_12 || !src_u_12 || !src_v_12) {
    printf("Skipped.  Alloc failed " FILELINESTR(__FILE__, __LINE__) "\n");
    return 0;
  }
  uint16_t* p_src_y_12 = reinterpret_cast<uint16_t*>(src_y_12);
  uint16_t* p_src_u_12 = reinterpret_cast<uint16_t*>(src_u_12);
  uint16_t* p_src_v_12 = reinterpret_cast<uint16_t*>(src_v_12);

  MemRandomize(src_y, src_y_plane_size);
  MemRandomize(src_u, src_uv_plane_size);
  MemRandomize(src_v, src_uv_plane_size);

  for (i = 0; i < src_y_plane_size; ++i) {
    p_src_y_12[i] = src_y[i];
  }
  for (i = 0; i < src_uv_plane_size; ++i) {
    p_src_u_12[i] = src_u[i];
    p_src_v_12[i] = src_v[i];
  }

  int dst_width_uv = dst_width;
  int dst_height_uv = dst_height;

  int dst_y_plane_size = (dst_width) * (dst_height);
  int dst_uv_plane_size = (dst_width_uv) * (dst_height_uv);

  int dst_stride_y = dst_width;
  int dst_stride_uv = dst_width_uv;

  align_buffer_page_end(dst_y_8, dst_y_plane_size);
  align_buffer_page_end(dst_u_8, dst_uv_plane_size);
  align_buffer_page_end(dst_v_8, dst_uv_plane_size);
  align_buffer_page_end(dst_y_12, dst_y_plane_size * 2);
  align_buffer_page_end(dst_u_12, dst_uv_plane_size * 2);
  align_buffer_page_end(dst_v_12, dst_uv_plane_size * 2);

  uint16_t* p_dst_y_12 = reinterpret_cast<uint16_t*>(dst_y_12);
  uint16_t* p_dst_u_12 = reinterpret_cast<uint16_t*>(dst_u_12);
  uint16_t* p_dst_v_12 = reinterpret_cast<uint16_t*>(dst_v_12);

  MaskCpuFlags(disable_cpu_flags);  // Disable all CPU optimization.
  I444Scale(src_y, src_stride_y, src_u, src_stride_uv, src_v, src_stride_uv,
            src_width, src_height, dst_y_8, dst_stride_y, dst_u_8,
            dst_stride_uv, dst_v_8, dst_stride_uv, dst_width, dst_height, f);
  MaskCpuFlags(benchmark_cpu_info);  // Enable all CPU optimization.
  for (i = 0; i < benchmark_iterations; ++i) {
    I444Scale_12(p_src_y_12, src_stride_y, p_src_u_12, src_stride_uv,
                 p_src_v_12, src_stride_uv, src_width, src_height, p_dst_y_12,
                 dst_stride_y, p_dst_u_12, dst_stride_uv, p_dst_v_12,
                 dst_stride_uv, dst_width, dst_height, f);
  }

  // Expect an exact match.
  int max_diff = 0;
  for (i = 0; i < dst_y_plane_size; ++i) {
    int abs_diff = Abs(dst_y_8[i] - p_dst_y_12[i]);
    if (abs_diff > max_diff) {
      max_diff = abs_diff;
    }
  }
  for (i = 0; i < dst_uv_plane_size; ++i) {
    int abs_diff = Abs(dst_u_8[i] - p_dst_u_12[i]);
    if (abs_diff > max_diff) {
      max_diff = abs_diff;
    }
    abs_diff = Abs(dst_v_8[i] - p_dst_v_12[i]);
    if (abs_diff > max_diff) {
      max_diff = abs_diff;
    }
  }

  free_aligned_buffer_page_end(dst_y_8);
  free_aligned_buffer_page_end(dst_u_8);
  free_aligned_buffer_page_end(dst_v_8);
  free_aligned_buffer_page_end(dst_y_12);
  free_aligned_buffer_page_end(dst_u_12);
  free_aligned_buffer_page_end(dst_v_12);
  free_aligned_buffer_page_end(src_y);
  free_aligned_buffer_page_end(src_u);
  free_aligned_buffer_page_end(src_v);
  free_aligned_buffer_page_end(src_y_12);
  free_aligned_buffer_page_end(src_u_12);
  free_aligned_buffer_page_end(src_v_12);

  return max_diff;
}

// Test scaling with 8 bit C vs 16 bit C and return maximum pixel difference.
// 0 = exact.
static int I444TestFilter_16(int src_width,
                             int src_height,
                             int dst_width,
                             int dst_height,
                             FilterMode f,
                             int benchmark_iterations,
                             int disable_cpu_flags,
                             int benchmark_cpu_info) {
  if (!SizeValid(src_width, src_height, dst_width, dst_height)) {
    return 0;
  }

  int i;
  int src_width_uv = Abs(src_width);
  int src_height_uv = Abs(src_height);

  int64_t src_y_plane_size = (Abs(src_width)) * (Abs(src_height));
  int64_t src_uv_plane_size = (src_width_uv) * (src_height_uv);

  int src_stride_y = Abs(src_width);
  int src_stride_uv = src_width_uv;

  align_buffer_page_end(src_y, src_y_plane_size);
  align_buffer_page_end(src_u, src_uv_plane_size);
  align_buffer_page_end(src_v, src_uv_plane_size);
  align_buffer_page_end(src_y_16, src_y_plane_size * 2);
  align_buffer_page_end(src_u_16, src_uv_plane_size * 2);
  align_buffer_page_end(src_v_16, src_uv_plane_size * 2);
  if (!src_y || !src_u || !src_v || !src_y_16 || !src_u_16 || !src_v_16) {
    printf("Skipped.  Alloc failed " FILELINESTR(__FILE__, __LINE__) "\n");
    return 0;
  }
  uint16_t* p_src_y_16 = reinterpret_cast<uint16_t*>(src_y_16);
  uint16_t* p_src_u_16 = reinterpret_cast<uint16_t*>(src_u_16);
  uint16_t* p_src_v_16 = reinterpret_cast<uint16_t*>(src_v_16);

  MemRandomize(src_y, src_y_plane_size);
  MemRandomize(src_u, src_uv_plane_size);
  MemRandomize(src_v, src_uv_plane_size);

  for (i = 0; i < src_y_plane_size; ++i) {
    p_src_y_16[i] = src_y[i];
  }
  for (i = 0; i < src_uv_plane_size; ++i) {
    p_src_u_16[i] = src_u[i];
    p_src_v_16[i] = src_v[i];
  }

  int dst_width_uv = dst_width;
  int dst_height_uv = dst_height;

  int dst_y_plane_size = (dst_width) * (dst_height);
  int dst_uv_plane_size = (dst_width_uv) * (dst_height_uv);

  int dst_stride_y = dst_width;
  int dst_stride_uv = dst_width_uv;

  align_buffer_page_end(dst_y_8, dst_y_plane_size);
  align_buffer_page_end(dst_u_8, dst_uv_plane_size);
  align_buffer_page_end(dst_v_8, dst_uv_plane_size);
  align_buffer_page_end(dst_y_16, dst_y_plane_size * 2);
  align_buffer_page_end(dst_u_16, dst_uv_plane_size * 2);
  align_buffer_page_end(dst_v_16, dst_uv_plane_size * 2);

  uint16_t* p_dst_y_16 = reinterpret_cast<uint16_t*>(dst_y_16);
  uint16_t* p_dst_u_16 = reinterpret_cast<uint16_t*>(dst_u_16);
  uint16_t* p_dst_v_16 = reinterpret_cast<uint16_t*>(dst_v_16);

  MaskCpuFlags(disable_cpu_flags);  // Disable all CPU optimization.
  I444Scale(src_y, src_stride_y, src_u, src_stride_uv, src_v, src_stride_uv,
            src_width, src_height, dst_y_8, dst_stride_y, dst_u_8,
            dst_stride_uv, dst_v_8, dst_stride_uv, dst_width, dst_height, f);
  MaskCpuFlags(benchmark_cpu_info);  // Enable all CPU optimization.
  for (i = 0; i < benchmark_iterations; ++i) {
    I444Scale_16(p_src_y_16, src_stride_y, p_src_u_16, src_stride_uv,
                 p_src_v_16, src_stride_uv, src_width, src_height, p_dst_y_16,
                 dst_stride_y, p_dst_u_16, dst_stride_uv, p_dst_v_16,
                 dst_stride_uv, dst_width, dst_height, f);
  }

  // Expect an exact match.
  int max_diff = 0;
  for (i = 0; i < dst_y_plane_size; ++i) {
    int abs_diff = Abs(dst_y_8[i] - p_dst_y_16[i]);
    if (abs_diff > max_diff) {
      max_diff = abs_diff;
    }
  }
  for (i = 0; i < dst_uv_plane_size; ++i) {
    int abs_diff = Abs(dst_u_8[i] - p_dst_u_16[i]);
    if (abs_diff > max_diff) {
      max_diff = abs_diff;
    }
    abs_diff = Abs(dst_v_8[i] - p_dst_v_16[i]);
    if (abs_diff > max_diff) {
      max_diff = abs_diff;
    }
  }

  free_aligned_buffer_page_end(dst_y_8);
  free_aligned_buffer_page_end(dst_u_8);
  free_aligned_buffer_page_end(dst_v_8);
  free_aligned_buffer_page_end(dst_y_16);
  free_aligned_buffer_page_end(dst_u_16);
  free_aligned_buffer_page_end(dst_v_16);
  free_aligned_buffer_page_end(src_y);
  free_aligned_buffer_page_end(src_u);
  free_aligned_buffer_page_end(src_v);
  free_aligned_buffer_page_end(src_y_16);
  free_aligned_buffer_page_end(src_u_16);
  free_aligned_buffer_page_end(src_v_16);

  return max_diff;
}

// Test scaling with C vs Opt and return maximum pixel difference. 0 = exact.
static int NVTestFilter(int src_width,
                        int src_height,
                        int dst_width,
                        int dst_height,
                        FilterMode f,
                        int subsample_x,
                        int subsample_y,
                        int (*NVScale)(const uint8_t* src_y,
                                       int src_stride_y,
                                       const uint8_t* src_uv,
                                       int src_stride_uv,
                                       int src_width,
                                       int src_height,
                                       uint8_t* dst_y,
                                       int dst_stride_y,
                                       uint8_t* dst_uv,
                                       int dst_stride_uv,
                                       int dst_width,
                                       int dst_height,
                                       enum FilterMode filtering),
                        int benchmark_iterations,
                        int disable_cpu_flags,
                        int benchmark_cpu_info) {
  if (!SizeValid(src_width, src_height, dst_width, dst_height)) {
    return 0;
  }

  int i, j;
  int src_width_uv = subsample_x ? ((Abs(src_width) + 1) >> 1) : Abs(src_width);
  int src_height_uv =
      subsample_y ? ((Abs(src_height) + 1) >> 1) : Abs(src_height);

  int64_t src_y_plane_size = (Abs(src_width)) * (Abs(src_height));
  int64_t src_uv_plane_size = (src_width_uv) * (src_height_uv) * 2;

  int src_stride_y = Abs(src_width);
  int src_stride_uv = src_width_uv * 2;

  align_buffer_page_end(src_y, src_y_plane_size);
  align_buffer_page_end(src_uv, src_uv_plane_size);
  if (!src_y || !src_uv) {
    printf("Skipped.  Alloc failed " FILELINESTR(__FILE__, __LINE__) "\n");
    return 0;
  }
  MemRandomize(src_y, src_y_plane_size);
  MemRandomize(src_uv, src_uv_plane_size);

  int dst_width_uv = subsample_x ? ((dst_width + 1) >> 1) : dst_width;
  int dst_height_uv = subsample_y ? ((dst_height + 1) >> 1) : dst_height;

  int64_t dst_y_plane_size = (dst_width) * (dst_height);
  int64_t dst_uv_plane_size = (dst_width_uv) * (dst_height_uv) * 2;

  int dst_stride_y = dst_width;
  int dst_stride_uv = dst_width_uv * 2;

  align_buffer_page_end(dst_y_c, dst_y_plane_size);
  align_buffer_page_end(dst_uv_c, dst_uv_plane_size);
  align_buffer_page_end(dst_y_opt, dst_y_plane_size);
  align_buffer_page_end(dst_uv_opt, dst_uv_plane_size);
  if (!dst_y_c || !dst_uv_c || !dst_y_opt || !dst_uv_opt) {
    printf("Skipped.  Alloc failed " FILELINESTR(__FILE__, __LINE__) "\n");
    return 0;
  }

  MaskCpuFlags(disable_cpu_flags);  // Disable all CPU optimization.
  double c_time = get_time();
  NVScale(src_y, src_stride_y, src_uv, src_stride_uv, src_width, src_height,
          dst_y_c, dst_stride_y, dst_uv_c, dst_stride_uv, dst_width, dst_height,
          f);
  c_time = (get_time() - c_time);

  MaskCpuFlags(benchmark_cpu_info);  // Enable all CPU optimization.
  double opt_time = get_time();
  for (i = 0; i < benchmark_iterations; ++i) {
    NVScale(src_y, src_stride_y, src_uv, src_stride_uv, src_width, src_height,
            dst_y_opt, dst_stride_y, dst_uv_opt, dst_stride_uv, dst_width,
            dst_height, f);
  }
  opt_time = (get_time() - opt_time) / benchmark_iterations;
  // Report performance of C vs OPT.
  printf("filter %d - %8d us C - %8d us OPT\n", f,
         static_cast<int>(c_time * 1e6), static_cast<int>(opt_time * 1e6));

  // C version may be a little off from the optimized. Order of
  //  operations may introduce rounding somewhere. So do a difference
  //  of the buffers and look to see that the max difference is not
  //  over 3.
  int max_diff = 0;
  for (i = 0; i < (dst_height); ++i) {
    for (j = 0; j < (dst_width); ++j) {
      int abs_diff = Abs(dst_y_c[(i * dst_stride_y) + j] -
                         dst_y_opt[(i * dst_stride_y) + j]);
      if (abs_diff > max_diff) {
        max_diff = abs_diff;
      }
    }
  }

  for (i = 0; i < (dst_height_uv); ++i) {
    for (j = 0; j < (dst_width_uv * 2); ++j) {
      int abs_diff = Abs(dst_uv_c[(i * dst_stride_uv) + j] -
                         dst_uv_opt[(i * dst_stride_uv) + j]);
      if (abs_diff > max_diff) {
        max_diff = abs_diff;
      }
    }
  }

  free_aligned_buffer_page_end(dst_y_c);
  free_aligned_buffer_page_end(dst_uv_c);
  free_aligned_buffer_page_end(dst_y_opt);
  free_aligned_buffer_page_end(dst_uv_opt);
  free_aligned_buffer_page_end(src_y);
  free_aligned_buffer_page_end(src_uv);

  return max_diff;
}

static int NV12TestFilter(int src_width,
                          int src_height,
                          int dst_width,
                          int dst_height,
                          FilterMode f,
                          int benchmark_iterations,
                          int disable_cpu_flags,
                          int benchmark_cpu_info) {
  return NVTestFilter(src_width, src_height, dst_width, dst_height, f, 1, 1,
                      NV12Scale, benchmark_iterations, disable_cpu_flags,
                      benchmark_cpu_info);
}

static int NV16TestFilter(int src_width,
                          int src_height,
                          int dst_width,
                          int dst_height,
                          FilterMode f,
                          int benchmark_iterations,
                          int disable_cpu_flags,
                          int benchmark_cpu_info) {
  return NVTestFilter(src_width, src_height, dst_width, dst_height, f, 1, 0,
                      NV16Scale, benchmark_iterations, disable_cpu_flags,
                      benchmark_cpu_info);
}

static int NV24TestFilter(int src_width,
                          int src_height,
                          int dst_width,
                          int dst_height,
                          FilterMode f,
                          int benchmark_iterations,
                          int disable_cpu_flags,
                          int benchmark_cpu_info) {
  return NVTestFilter(src_width, src_height, dst_width, dst_height, f, 0, 0,
                      NV24Scale, benchmark_iterations, disable_cpu_flags,
                      benchmark_cpu_info);
}

static int PxxxTestFilter(int src_width,
                          int src_height,
                          int dst_width,
                          int dst_height,
                          FilterMode f,
                          int subsample_x,
                          int subsample_y,
                          int (*PxxxScale)(const uint16_t* src_y,
                                           int src_stride_y,
                                           const uint16_t* src_uv,
                                           int src_stride_uv,
                                           int src_width,
                                           int src_height,
                                           uint16_t* dst_y,
                                           int dst_stride_y,
                                           uint16_t* dst_uv,
                                           int dst_stride_uv,
                                           int dst_width,
                                           int dst_height,
                                           enum FilterMode filtering),
                          int benchmark_iterations,
                          int disable_cpu_flags,
                          int benchmark_cpu_info) {
  if (!SizeValid(src_width, src_height, dst_width, dst_height)) {
    return 0;
  }

  int i, j;
  int src_width_uv = subsample_x ? ((Abs(src_width) + 1) >> 1) : Abs(src_width);
  int src_height_uv =
      subsample_y ? ((Abs(src_height) + 1) >> 1) : Abs(src_height);

  int64_t src_y_plane_size = (Abs(src_width)) * (Abs(src_height));
  int64_t src_uv_plane_size = (src_width_uv) * (src_height_uv) * 2;

  int src_stride_y = Abs(src_width);
  int src_stride_uv = src_width_uv * 2;

  align_buffer_page_end(src_y, src_y_plane_size * 2);
  align_buffer_page_end(src_uv, src_uv_plane_size * 2);
  if (!src_y || !src_uv) {
    printf("Skipped.  Alloc failed " FILELINESTR(__FILE__, __LINE__) "\n");
    return 0;
  }
  uint16_t* p_src_y = reinterpret_cast<uint16_t*>(src_y);
  uint16_t* p_src_uv = reinterpret_cast<uint16_t*>(src_uv);
  MemRandomize(src_y, src_y_plane_size * 2);
  MemRandomize(src_uv, src_uv_plane_size * 2);
  for (i = 0; i < src_y_plane_size; ++i) {
    // Replicate top 6 bits into the low 6 bits (e.g. 0x3ff -> 0xffff).
    p_src_y[i] =
        static_cast<uint16_t>((p_src_y[i] & 0xffc0) | (p_src_y[i] >> 10));
  }
  for (i = 0; i < src_uv_plane_size; ++i) {
    p_src_uv[i] =
        static_cast<uint16_t>((p_src_uv[i] & 0xffc0) | (p_src_uv[i] >> 10));
  }

  int dst_width_uv = subsample_x ? ((dst_width + 1) >> 1) : dst_width;
  int dst_height_uv = subsample_y ? ((dst_height + 1) >> 1) : dst_height;

  int64_t dst_y_plane_size = (dst_width) * (dst_height);
  int64_t dst_uv_plane_size = (dst_width_uv) * (dst_height_uv) * 2;

  int dst_stride_y = dst_width;
  int dst_stride_uv = dst_width_uv * 2;

  align_buffer_page_end(dst_y_c, dst_y_plane_size * 2);
  align_buffer_page_end(dst_uv_c, dst_uv_plane_size * 2);
  align_buffer_page_end(dst_y_opt, dst_y_plane_size * 2);
  align_buffer_page_end(dst_uv_opt, dst_uv_plane_size * 2);
  if (!dst_y_c || !dst_uv_c || !dst_y_opt || !dst_uv_opt) {
    printf("Skipped.  Alloc failed " FILELINESTR(__FILE__, __LINE__) "\n");
    return 0;
  }
  uint16_t* p_dst_y_c = reinterpret_cast<uint16_t*>(dst_y_c);
  uint16_t* p_dst_uv_c = reinterpret_cast<uint16_t*>(dst_uv_c);
  uint16_t* p_dst_y_opt = reinterpret_cast<uint16_t*>(dst_y_opt);
  uint16_t* p_dst_uv_opt = reinterpret_cast<uint16_t*>(dst_uv_opt);

  MaskCpuFlags(disable_cpu_flags);  // Disable all CPU optimization.
  double c_time = get_time();
  PxxxScale(p_src_y, src_stride_y, p_src_uv, src_stride_uv, src_width,
            src_height, p_dst_y_c, dst_stride_y, p_dst_uv_c, dst_stride_uv,
            dst_width, dst_height, f);
  c_time = (get_time() - c_time);

  MaskCpuFlags(benchmark_cpu_info);  // Enable all CPU optimization.
  double opt_time = get_time();
  for (i = 0; i < benchmark_iterations; ++i) {
    PxxxScale(p_src_y, src_stride_y, p_src_uv, src_stride_uv, src_width,
              src_height, p_dst_y_opt, dst_stride_y, p_dst_uv_opt,
              dst_stride_uv, dst_width, dst_height, f);
  }
  opt_time = (get_time() - opt_time) / benchmark_iterations;
  printf("filter %d - %8d us C - %8d us OPT\n", f,
         static_cast<int>(c_time * 1e6), static_cast<int>(opt_time * 1e6));

  int max_diff = 0;
  for (i = 0; i < dst_height; ++i) {
    for (j = 0; j < dst_width; ++j) {
      uint16_t c = p_dst_y_c[(i * dst_stride_y) + j];
      uint16_t opt = p_dst_y_opt[(i * dst_stride_y) + j];
      int abs_diff = Abs(static_cast<int>(c) - static_cast<int>(opt));
      if (abs_diff > max_diff) {
        max_diff = abs_diff;
      }
    }
  }
  for (i = 0; i < dst_height_uv; ++i) {
    for (j = 0; j < (dst_width_uv * 2); ++j) {
      uint16_t c = p_dst_uv_c[(i * dst_stride_uv) + j];
      uint16_t opt = p_dst_uv_opt[(i * dst_stride_uv) + j];
      int abs_diff = Abs(static_cast<int>(c) - static_cast<int>(opt));
      if (abs_diff > max_diff) {
        max_diff = abs_diff;
      }
    }
  }

  free_aligned_buffer_page_end(dst_y_c);
  free_aligned_buffer_page_end(dst_uv_c);
  free_aligned_buffer_page_end(dst_y_opt);
  free_aligned_buffer_page_end(dst_uv_opt);
  free_aligned_buffer_page_end(src_y);
  free_aligned_buffer_page_end(src_uv);

  return max_diff;
}

static int P010TestFilter(int src_width,
                          int src_height,
                          int dst_width,
                          int dst_height,
                          FilterMode f,
                          int benchmark_iterations,
                          int disable_cpu_flags,
                          int benchmark_cpu_info) {
  return PxxxTestFilter(src_width, src_height, dst_width, dst_height, f, 1, 1,
                        P010Scale, benchmark_iterations, disable_cpu_flags,
                        benchmark_cpu_info);
}

static int P210TestFilter(int src_width,
                          int src_height,
                          int dst_width,
                          int dst_height,
                          FilterMode f,
                          int benchmark_iterations,
                          int disable_cpu_flags,
                          int benchmark_cpu_info) {
  return PxxxTestFilter(src_width, src_height, dst_width, dst_height, f, 1, 0,
                        P210Scale, benchmark_iterations, disable_cpu_flags,
                        benchmark_cpu_info);
}

static int P410TestFilter(int src_width,
                          int src_height,
                          int dst_width,
                          int dst_height,
                          FilterMode f,
                          int benchmark_iterations,
                          int disable_cpu_flags,
                          int benchmark_cpu_info) {
  return PxxxTestFilter(src_width, src_height, dst_width, dst_height, f, 0, 0,
                        P410Scale, benchmark_iterations, disable_cpu_flags,
                        benchmark_cpu_info);
}

// The following adjustments in dimensions ensure the scale factor will be
// exactly achieved.
// 2 is chroma subsample.
#define DX(x, nom, denom) static_cast<int>(((Abs(x) / nom + 1) / 2) * nom * 2)
#define SX(x, nom, denom) static_cast<int>(((x / nom + 1) / 2) * denom * 2)

#define TEST_FACTOR1(DISABLED_, name, filter, nom, denom, max_diff)          \
  TEST_F(LibYUVScaleTest, I420ScaleDownBy##name##_##filter) {                \
    int diff = I420TestFilter(                                               \
        SX(benchmark_width_, nom, denom), SX(benchmark_height_, nom, denom), \
        DX(benchmark_width_, nom, denom), DX(benchmark_height_, nom, denom), \
        kFilter##filter, benchmark_iterations_, disable_cpu_flags_,          \
        benchmark_cpu_info_);                                                \
    ASSERT_LE(diff, max_diff);                                               \
  }                                                                          \
  TEST_F(LibYUVScaleTest, I444ScaleDownBy##name##_##filter) {                \
    int diff = I444TestFilter(                                               \
        SX(benchmark_width_, nom, denom), SX(benchmark_height_, nom, denom), \
        DX(benchmark_width_, nom, denom), DX(benchmark_height_, nom, denom), \
        kFilter##filter, benchmark_iterations_, disable_cpu_flags_,          \
        benchmark_cpu_info_);                                                \
    ASSERT_LE(diff, max_diff);                                               \
  }                                                                          \
  TEST_F(LibYUVScaleTest, NV12ScaleDownBy##name##_##filter) {                \
    int diff = NV12TestFilter(                                               \
        SX(benchmark_width_, nom, denom), SX(benchmark_height_, nom, denom), \
        DX(benchmark_width_, nom, denom), DX(benchmark_height_, nom, denom), \
        kFilter##filter, benchmark_iterations_, disable_cpu_flags_,          \
        benchmark_cpu_info_);                                                \
    ASSERT_LE(diff, max_diff);                                               \
  }                                                                          \
  TEST_F(LibYUVScaleTest, P010ScaleDownBy##name##_##filter) {                \
    int diff = P010TestFilter(                                               \
        SX(benchmark_width_, nom, denom), SX(benchmark_height_, nom, denom), \
        DX(benchmark_width_, nom, denom), DX(benchmark_height_, nom, denom), \
        kFilter##filter, benchmark_iterations_, disable_cpu_flags_,          \
        benchmark_cpu_info_);                                                \
    ASSERT_LE(diff, max_diff);                                               \
  }

// Test a scale factor with None, Bilinear, and Box (plus Linear when
// ENABLE_LINEAR_TESTS is defined).  Expect exact for SIMD vs C except
// ScaleRowDown34 and ScaleRowDown38 Linear/Bilinear/Box.
#if defined(ENABLE_LINEAR_TESTS)
#define TEST_FACTOR_LINEAR(DISABLED_, name, nom, denom, boxdiff) \
  TEST_FACTOR1(DISABLED_, name, Linear, nom, denom, boxdiff)
#else
#define TEST_FACTOR_LINEAR(DISABLED_, name, nom, denom, boxdiff)
#endif

#ifndef DISABLE_SLOW_TESTS
#define TEST_FACTOR(name, nom, denom, boxdiff)        \
  TEST_FACTOR1(, name, None, nom, denom, 0)           \
  TEST_FACTOR_LINEAR(, name, nom, denom, boxdiff)     \
  TEST_FACTOR1(, name, Bilinear, nom, denom, boxdiff) \
  TEST_FACTOR1(, name, Box, nom, denom, boxdiff)
#else
#if defined(ENABLE_FULL_TESTS)
#define TEST_FACTOR(name, nom, denom, boxdiff)                 \
  TEST_FACTOR1(DISABLED_, name, None, nom, denom, 0)           \
  TEST_FACTOR_LINEAR(DISABLED_, name, nom, denom, boxdiff)     \
  TEST_FACTOR1(DISABLED_, name, Bilinear, nom, denom, boxdiff) \
  TEST_FACTOR1(DISABLED_, name, Box, nom, denom, boxdiff)
#else
#define TEST_FACTOR(name, nom, denom, boxdiff)                 \
  TEST_FACTOR1(DISABLED_, name, Bilinear, nom, denom, boxdiff) \
  TEST_FACTOR1(DISABLED_, name, Box, nom, denom, boxdiff)
#endif
#endif

TEST_FACTOR(2, 1, 2, 0)
TEST_FACTOR(4, 1, 4, 0)
TEST_FACTOR(3by4, 3, 4, 1)
TEST_FACTOR(3by8, 3, 8, 1)
TEST_FACTOR(3, 1, 3, 0)

// Targeted smoke tests for kFilterLinear (without multiplying every factor
// and resolution) and for 12-bit / NV16 / NV24 / P210 / P410 wrappers that
// share ScalePlane / UVScale kernels with I420 / I444 / NV12 / P010.
#if !defined(ENABLE_LINEAR_TESTS) && !defined(DISABLE_SLOW_TESTS)
TEST_FACTOR1(, 2, Linear, 1, 2, 0)
#endif

#define TEST_FACTOR_MIRROR(fmt, filter, nom, denom)                          \
  TEST_F(LibYUVScaleTest, fmt##ScaleDownBy##denom##_##filter) {              \
    int diff = fmt##TestFilter(                                              \
        SX(benchmark_width_, nom, denom), SX(benchmark_height_, nom, denom), \
        DX(benchmark_width_, nom, denom), DX(benchmark_height_, nom, denom), \
        kFilter##filter, benchmark_iterations_, disable_cpu_flags_,          \
        benchmark_cpu_info_);                                                \
    ASSERT_EQ(0, diff);                                                      \
  }

#define TEST_FACTOR_MIRROR_12(fmt, filter, nom, denom)                       \
  TEST_F(LibYUVScaleTest, fmt##ScaleDownBy##denom##_##filter##_12) {         \
    int diff = fmt##TestFilter_12(                                           \
        SX(benchmark_width_, nom, denom), SX(benchmark_height_, nom, denom), \
        DX(benchmark_width_, nom, denom), DX(benchmark_height_, nom, denom), \
        kFilter##filter, benchmark_iterations_, disable_cpu_flags_,          \
        benchmark_cpu_info_);                                                \
    ASSERT_EQ(0, diff);                                                      \
  }

TEST_FACTOR_MIRROR_12(I420, Bilinear, 1, 2)
TEST_FACTOR_MIRROR_12(I420, Box, 1, 2)
TEST_FACTOR_MIRROR_12(I420, Box, 1, 4)
TEST_FACTOR_MIRROR_12(I444, Bilinear, 1, 2)
TEST_FACTOR_MIRROR_12(I444, Box, 1, 2)
TEST_FACTOR_MIRROR_12(I444, Box, 1, 4)
TEST_FACTOR_MIRROR(NV16, Bilinear, 1, 2)
TEST_FACTOR_MIRROR(NV16, Box, 1, 2)
TEST_FACTOR_MIRROR(NV24, Bilinear, 1, 2)
TEST_FACTOR_MIRROR(NV24, Box, 1, 2)
TEST_FACTOR_MIRROR(P210, Bilinear, 1, 2)
TEST_FACTOR_MIRROR(P210, Box, 1, 2)
TEST_FACTOR_MIRROR(P410, Bilinear, 1, 2)
TEST_FACTOR_MIRROR(P410, Box, 1, 2)
#undef TEST_FACTOR_MIRROR
#undef TEST_FACTOR_MIRROR_12

// Scale down by 8 from benchmark_width_ x benchmark_height_ (rounded down to
// a multiple of 16) rather than scaling up the source by 8x (59 MP at 720p).
#define SX8(x) ((x) < 0 ? -(((-x) / 16) * 16) : ((x) / 16) * 16)
#define DX8(x) ((Abs(x) / 16) * 2)
#define TEST_DOWN8_1(filter)                                                 \
  TEST_F(LibYUVScaleTest, I420ScaleDownBy8_##filter) {                       \
    int diff = I420TestFilter(SX8(benchmark_width_), SX8(benchmark_height_), \
                              DX8(benchmark_width_), DX8(benchmark_height_), \
                              kFilter##filter, benchmark_iterations_,        \
                              disable_cpu_flags_, benchmark_cpu_info_);      \
    ASSERT_EQ(0, diff);                                                      \
  }                                                                          \
  TEST_F(LibYUVScaleTest, I444ScaleDownBy8_##filter) {                       \
    int diff = I444TestFilter(SX8(benchmark_width_), SX8(benchmark_height_), \
                              DX8(benchmark_width_), DX8(benchmark_height_), \
                              kFilter##filter, benchmark_iterations_,        \
                              disable_cpu_flags_, benchmark_cpu_info_);      \
    ASSERT_EQ(0, diff);                                                      \
  }                                                                          \
  TEST_F(LibYUVScaleTest, NV12ScaleDownBy8_##filter) {                       \
    int diff = NV12TestFilter(SX8(benchmark_width_), SX8(benchmark_height_), \
                              DX8(benchmark_width_), DX8(benchmark_height_), \
                              kFilter##filter, benchmark_iterations_,        \
                              disable_cpu_flags_, benchmark_cpu_info_);      \
    ASSERT_EQ(0, diff);                                                      \
  }                                                                          \
  TEST_F(LibYUVScaleTest, P010ScaleDownBy8_##filter) {                       \
    int diff = P010TestFilter(SX8(benchmark_width_), SX8(benchmark_height_), \
                              DX8(benchmark_width_), DX8(benchmark_height_), \
                              kFilter##filter, benchmark_iterations_,        \
                              disable_cpu_flags_, benchmark_cpu_info_);      \
    ASSERT_EQ(0, diff);                                                      \
  }
#ifndef DISABLE_SLOW_TESTS
TEST_DOWN8_1(None)
TEST_DOWN8_1(Bilinear)
TEST_DOWN8_1(Box)
#endif
#undef TEST_DOWN8_1
#undef SX8
#undef DX8
#undef TEST_FACTOR_LINEAR
#undef TEST_FACTOR1
#undef TEST_FACTOR
#undef SX
#undef DX

#define TEST_SCALETO1(DISABLED_, name, width, height, filter, max_diff,       \
                      max_diff16)                                             \
  TEST_F(LibYUVScaleTest, I420##name##To##width##x##height##_##filter) {      \
    int diff = I420TestFilter(benchmark_width_, benchmark_height_, width,     \
                              height, kFilter##filter, benchmark_iterations_, \
                              disable_cpu_flags_, benchmark_cpu_info_);       \
    ASSERT_LE(diff, max_diff);                                                \
  }                                                                           \
  TEST_F(LibYUVScaleTest, I444##name##To##width##x##height##_##filter) {      \
    int diff = I444TestFilter(benchmark_width_, benchmark_height_, width,     \
                              height, kFilter##filter, benchmark_iterations_, \
                              disable_cpu_flags_, benchmark_cpu_info_);       \
    ASSERT_LE(diff, max_diff);                                                \
  }                                                                           \
  TEST_F(LibYUVScaleTest,                                                     \
         DISABLED_##I420##name##To##width##x##height##_##filter##_16) {       \
    int diff = I420TestFilter_16(                                             \
        benchmark_width_, benchmark_height_, width, height, kFilter##filter,  \
        benchmark_iterations_, disable_cpu_flags_, benchmark_cpu_info_);      \
    ASSERT_LE(diff, max_diff16);                                              \
  }                                                                           \
  TEST_F(LibYUVScaleTest,                                                     \
         DISABLED_##I444##name##To##width##x##height##_##filter##_16) {       \
    int diff = I444TestFilter_16(                                             \
        benchmark_width_, benchmark_height_, width, height, kFilter##filter,  \
        benchmark_iterations_, disable_cpu_flags_, benchmark_cpu_info_);      \
    ASSERT_LE(diff, max_diff16);                                              \
  }                                                                           \
  TEST_F(LibYUVScaleTest, NV12##name##To##width##x##height##_##filter) {      \
    int diff = NV12TestFilter(benchmark_width_, benchmark_height_, width,     \
                              height, kFilter##filter, benchmark_iterations_, \
                              disable_cpu_flags_, benchmark_cpu_info_);       \
    ASSERT_LE(diff, max_diff);                                                \
  }                                                                           \
  TEST_F(LibYUVScaleTest, P010##name##To##width##x##height##_##filter) {      \
    int diff = P010TestFilter(benchmark_width_, benchmark_height_, width,     \
                              height, kFilter##filter, benchmark_iterations_, \
                              disable_cpu_flags_, benchmark_cpu_info_);       \
    ASSERT_LE(diff, max_diff);                                                \
  }                                                                           \
  TEST_F(LibYUVScaleTest, I420##name##From##width##x##height##_##filter) {    \
    int diff = I420TestFilter(width, height, Abs(benchmark_width_),           \
                              Abs(benchmark_height_), kFilter##filter,        \
                              benchmark_iterations_, disable_cpu_flags_,      \
                              benchmark_cpu_info_);                           \
    ASSERT_LE(diff, max_diff);                                                \
  }                                                                           \
  TEST_F(LibYUVScaleTest, I444##name##From##width##x##height##_##filter) {    \
    int diff = I444TestFilter(width, height, Abs(benchmark_width_),           \
                              Abs(benchmark_height_), kFilter##filter,        \
                              benchmark_iterations_, disable_cpu_flags_,      \
                              benchmark_cpu_info_);                           \
    ASSERT_LE(diff, max_diff);                                                \
  }                                                                           \
  TEST_F(LibYUVScaleTest,                                                     \
         DISABLED_##I420##name##From##width##x##height##_##filter##_16) {     \
    int diff = I420TestFilter_16(width, height, Abs(benchmark_width_),        \
                                 Abs(benchmark_height_), kFilter##filter,     \
                                 benchmark_iterations_, disable_cpu_flags_,   \
                                 benchmark_cpu_info_);                        \
    ASSERT_LE(diff, max_diff16);                                              \
  }                                                                           \
  TEST_F(LibYUVScaleTest,                                                     \
         DISABLED_##I444##name##From##width##x##height##_##filter##_16) {     \
    int diff = I444TestFilter_16(width, height, Abs(benchmark_width_),        \
                                 Abs(benchmark_height_), kFilter##filter,     \
                                 benchmark_iterations_, disable_cpu_flags_,   \
                                 benchmark_cpu_info_);                        \
    ASSERT_LE(diff, max_diff16);                                              \
  }                                                                           \
  TEST_F(LibYUVScaleTest, NV12##name##From##width##x##height##_##filter) {    \
    int diff = NV12TestFilter(width, height, Abs(benchmark_width_),           \
                              Abs(benchmark_height_), kFilter##filter,        \
                              benchmark_iterations_, disable_cpu_flags_,      \
                              benchmark_cpu_info_);                           \
    ASSERT_LE(diff, max_diff);                                                \
  }                                                                           \
  TEST_F(LibYUVScaleTest, P010##name##From##width##x##height##_##filter) {    \
    int diff = P010TestFilter(width, height, Abs(benchmark_width_),           \
                              Abs(benchmark_height_), kFilter##filter,        \
                              benchmark_iterations_, disable_cpu_flags_,      \
                              benchmark_cpu_info_);                           \
    ASSERT_LE(diff, max_diff);                                                \
  }

#if defined(ENABLE_LINEAR_TESTS)
#define TEST_SCALETO_LINEAR(DISABLED_, name, width, height) \
  TEST_SCALETO1(DISABLED_, name, width, height, Linear, 0, 2)
#else
#define TEST_SCALETO_LINEAR(DISABLED_, name, width, height)
#endif

#ifndef DISABLE_SLOW_TESTS
// Full filter set for canonical arbitrary resolutions (1x1, 640x360).
#define TEST_SCALETO_FULL(name, width, height)         \
  TEST_SCALETO1(, name, width, height, None, 0, 0)     \
  TEST_SCALETO_LINEAR(, name, width, height)           \
  TEST_SCALETO1(, name, width, height, Bilinear, 0, 2) \
  TEST_SCALETO1(, name, width, height, Box, 0, 2)
// Bilinear-only for additional resolution/aspect-ratio coverage.
#define TEST_SCALETO(name, width, height) \
  TEST_SCALETO1(, name, width, height, Bilinear, 0, 2)
#else
#if defined(ENABLE_FULL_TESTS)
#define TEST_SCALETO_FULL(name, width, height)                  \
  TEST_SCALETO1(DISABLED_, name, width, height, None, 0, 0)     \
  TEST_SCALETO_LINEAR(DISABLED_, name, width, height)           \
  TEST_SCALETO1(DISABLED_, name, width, height, Bilinear, 0, 2) \
  TEST_SCALETO1(DISABLED_, name, width, height, Box, 0, 2)
#else
#define TEST_SCALETO_FULL(name, width, height)                  \
  TEST_SCALETO1(DISABLED_, name, width, height, Bilinear, 0, 2) \
  TEST_SCALETO1(DISABLED_, name, width, height, Box, 0, 2)
#endif
#define TEST_SCALETO(name, width, height) \
  TEST_SCALETO1(DISABLED_, name, width, height, Bilinear, 0, 2)
#endif

TEST_SCALETO_FULL(Scale, 1, 1)
TEST_SCALETO(Scale, 569, 480)
TEST_SCALETO_FULL(Scale, 640, 360)
#ifndef DISABLE_SLOW_TESTS
TEST_SCALETO(Scale, 256, 144) /* 128x72 * 2 */
TEST_SCALETO(Scale, 264, 216)
TEST_SCALETO(Scale, 320, 240)
TEST_SCALETO(Scale, 1280, 720)
TEST_SCALETO(Scale, 1920, 1080)
TEST_SCALETO(Scale, 1080, 1920)  // for rotated phones
#endif                           // DISABLE_SLOW_TESTS

// Arbitrary-size smoke tests for kFilterLinear and mirror formats.
#if !defined(ENABLE_LINEAR_TESTS) && !defined(DISABLE_SLOW_TESTS)
TEST_F(LibYUVScaleTest, I420ScaleTo640x360_Linear) {
  int diff = I420TestFilter(benchmark_width_, benchmark_height_, 640, 360,
                            kFilterLinear, benchmark_iterations_,
                            disable_cpu_flags_, benchmark_cpu_info_);
  ASSERT_EQ(0, diff);
}
#endif

#define TEST_SCALETO_MIRROR(fmt, width, height)                                \
  TEST_F(LibYUVScaleTest, fmt##ScaleTo##width##x##height##_Bilinear) {         \
    int diff = fmt##TestFilter(benchmark_width_, benchmark_height_, width,     \
                               height, kFilterBilinear, benchmark_iterations_, \
                               disable_cpu_flags_, benchmark_cpu_info_);       \
    ASSERT_EQ(0, diff);                                                        \
  }                                                                            \
  TEST_F(LibYUVScaleTest, fmt##ScaleFrom##width##x##height##_Bilinear) {       \
    int diff = fmt##TestFilter(width, height, Abs(benchmark_width_),           \
                               Abs(benchmark_height_), kFilterBilinear,        \
                               benchmark_iterations_, disable_cpu_flags_,      \
                               benchmark_cpu_info_);                           \
    ASSERT_EQ(0, diff);                                                        \
  }

#define TEST_SCALETO_MIRROR_12(fmt, width, height)                           \
  TEST_F(LibYUVScaleTest, fmt##ScaleTo##width##x##height##_Bilinear_12) {    \
    int diff = fmt##TestFilter_12(                                           \
        benchmark_width_, benchmark_height_, width, height, kFilterBilinear, \
        benchmark_iterations_, disable_cpu_flags_, benchmark_cpu_info_);     \
    ASSERT_LE(diff, 2);                                                      \
  }                                                                          \
  TEST_F(LibYUVScaleTest, fmt##ScaleFrom##width##x##height##_Bilinear_12) {  \
    int diff = fmt##TestFilter_12(width, height, Abs(benchmark_width_),      \
                                  Abs(benchmark_height_), kFilterBilinear,   \
                                  benchmark_iterations_, disable_cpu_flags_, \
                                  benchmark_cpu_info_);                      \
    ASSERT_LE(diff, 2);                                                      \
  }

TEST_SCALETO_MIRROR_12(I420, 640, 360)
TEST_SCALETO_MIRROR_12(I444, 640, 360)
TEST_SCALETO_MIRROR(NV16, 640, 360)
TEST_SCALETO_MIRROR(NV24, 640, 360)
TEST_SCALETO_MIRROR(P210, 640, 360)
TEST_SCALETO_MIRROR(P410, 640, 360)
#undef TEST_SCALETO_MIRROR
#undef TEST_SCALETO_MIRROR_12
#undef TEST_SCALETO_LINEAR
#undef TEST_SCALETO_FULL
#undef TEST_SCALETO1
#undef TEST_SCALETO

#define TEST_SCALESWAPXY1(DISABLED_, name, filter, max_diff, max_diff16)   \
  TEST_F(LibYUVScaleTest, I420##name##SwapXY_##filter) {                   \
    int diff = I420TestFilter(benchmark_width_, benchmark_height_,         \
                              benchmark_height_, benchmark_width_,         \
                              kFilter##filter, benchmark_iterations_,      \
                              disable_cpu_flags_, benchmark_cpu_info_);    \
    ASSERT_LE(diff, max_diff);                                             \
  }                                                                        \
  TEST_F(LibYUVScaleTest, I444##name##SwapXY_##filter) {                   \
    int diff = I444TestFilter(benchmark_width_, benchmark_height_,         \
                              benchmark_height_, benchmark_width_,         \
                              kFilter##filter, benchmark_iterations_,      \
                              disable_cpu_flags_, benchmark_cpu_info_);    \
    ASSERT_LE(diff, max_diff);                                             \
  }                                                                        \
  TEST_F(LibYUVScaleTest, DISABLED_##I420##name##SwapXY_##filter##_16) {   \
    int diff = I420TestFilter_16(benchmark_width_, benchmark_height_,      \
                                 benchmark_height_, benchmark_width_,      \
                                 kFilter##filter, benchmark_iterations_,   \
                                 disable_cpu_flags_, benchmark_cpu_info_); \
    ASSERT_LE(diff, max_diff16);                                           \
  }                                                                        \
  TEST_F(LibYUVScaleTest, DISABLED_##I444##name##SwapXY_##filter##_16) {   \
    int diff = I444TestFilter_16(benchmark_width_, benchmark_height_,      \
                                 benchmark_height_, benchmark_width_,      \
                                 kFilter##filter, benchmark_iterations_,   \
                                 disable_cpu_flags_, benchmark_cpu_info_); \
    ASSERT_LE(diff, max_diff16);                                           \
  }                                                                        \
  TEST_F(LibYUVScaleTest, NV12##name##SwapXY_##filter) {                   \
    int diff = NV12TestFilter(benchmark_width_, benchmark_height_,         \
                              benchmark_height_, benchmark_width_,         \
                              kFilter##filter, benchmark_iterations_,      \
                              disable_cpu_flags_, benchmark_cpu_info_);    \
    ASSERT_LE(diff, max_diff);                                             \
  }                                                                        \
  TEST_F(LibYUVScaleTest, P010##name##SwapXY_##filter) {                   \
    int diff = P010TestFilter(benchmark_width_, benchmark_height_,         \
                              benchmark_height_, benchmark_width_,         \
                              kFilter##filter, benchmark_iterations_,      \
                              disable_cpu_flags_, benchmark_cpu_info_);    \
    ASSERT_LE(diff, max_diff);                                             \
  }

// Test scale with swapped width and height.
#ifndef DISABLE_SLOW_TESTS
#if defined(ENABLE_LINEAR_TESTS)
TEST_SCALESWAPXY1(, Scale, None, 0, 0)
TEST_SCALESWAPXY1(, Scale, Linear, 0, 2)
#endif
TEST_SCALESWAPXY1(, Scale, Bilinear, 0, 2)
TEST_SCALESWAPXY1(, Scale, Box, 0, 2)
#else
TEST_SCALESWAPXY1(DISABLED_, Scale, Bilinear, 0, 2)
TEST_SCALESWAPXY1(DISABLED_, Scale, Box, 0, 2)
#endif
#undef TEST_SCALESWAPXY1

// Box filter boxes of more than 256 pixels, such as 1280x720 to 1x1, used to
// overflow the 16 bit row sums and the 16.16 reciprocal of the box area,
// producing dark or black output.  A constant image must scale to itself.
TEST_F(LibYUVScaleTest, ScalePlaneBox_LargeBox) {
  static const struct {
    int src_width, src_height, dst_width, dst_height;
  } kSizes[] = {{569, 480, 17, 1},   {1280, 720, 17, 1}, {1280, 720, 1, 1},
                {300, 300, 1, 1},    {640, 512, 1, 2},   {1920, 1080, 4, 4},
                {3840, 2160, 16, 9}, {257, 600, 1, 1}};
  for (const auto& s : kSizes) {
    const int src_size = s.src_width * s.src_height;
    const int dst_size = s.dst_width * s.dst_height;
    align_buffer_page_end(src, src_size);
    align_buffer_page_end(dst, dst_size);
    align_buffer_page_end(src16, src_size * 2);
    align_buffer_page_end(dst16, dst_size * 2);
    uint16_t* p_src16 = reinterpret_cast<uint16_t*>(src16);
    uint16_t* p_dst16 = reinterpret_cast<uint16_t*>(dst16);
    memset(src, 255, src_size);
    for (int i = 0; i < src_size; ++i) {
      p_src16[i] = 65535;
    }
    memset(dst, 0, dst_size);
    memset(dst16, 0, dst_size * 2);
    ScalePlane(src, s.src_width, s.src_width, s.src_height, dst, s.dst_width,
               s.dst_width, s.dst_height, kFilterBox);
    ScalePlane_16(p_src16, s.src_width, s.src_width, s.src_height, p_dst16,
                  s.dst_width, s.dst_width, s.dst_height, kFilterBox);
    for (int i = 0; i < dst_size; ++i) {
      EXPECT_EQ(255, dst[i]) << s.src_width << "x" << s.src_height << " to "
                             << s.dst_width << "x" << s.dst_height;
      EXPECT_EQ(65535, p_dst16[i])
          << s.src_width << "x" << s.src_height << " to " << s.dst_width << "x"
          << s.dst_height;
    }
    free_aligned_buffer_page_end(src);
    free_aligned_buffer_page_end(dst);
    free_aligned_buffer_page_end(src16);
    free_aligned_buffer_page_end(dst16);
  }
}

TEST_F(LibYUVScaleTest, P010Scale_InvalidDimensions) {
  uint16_t dummy[4] = {0};
  EXPECT_EQ(-1, P010Scale(dummy, 32769, dummy, 32770, 32769, 4, dummy, 4, dummy,
                          4, 4, 4, kFilterBilinear));
  EXPECT_EQ(-1, P010Scale(dummy, 4, dummy, 4, 4, 32769, dummy, 4, dummy, 4, 4,
                          4, kFilterBilinear));
  EXPECT_EQ(-1, P010Scale(dummy, 4, dummy, 4, 4, -32769, dummy, 4, dummy, 4, 4,
                          4, kFilterBilinear));
}

TEST_F(LibYUVScaleTest, ScalePlaneDown2_16_UnalignedWidths) {
  const int kDstWidths[] = {1, 7, 8, 9, 15, 16, 17, 24, 31, 33};
  const FilterMode kFilters[] = {kFilterNone, kFilterLinear, kFilterBilinear,
                                 kFilterBox};
  const int kDstH = 4;
  for (int dst_w : kDstWidths) {
    const int src_w = dst_w * 2;
    const int src_h = kDstH * 2;
    align_buffer_page_end(src8, src_w * src_h * 2);
    align_buffer_page_end(dst_c8, dst_w * kDstH * 2);
    align_buffer_page_end(dst_opt8, dst_w * kDstH * 2);
    uint16_t* src = reinterpret_cast<uint16_t*>(src8);
    uint16_t* dst_c = reinterpret_cast<uint16_t*>(dst_c8);
    uint16_t* dst_opt = reinterpret_cast<uint16_t*>(dst_opt8);
    MemRandomize(src8, src_w * src_h * 2);
    for (FilterMode f : kFilters) {
      MaskCpuFlags(disable_cpu_flags_);
      EXPECT_EQ(0, ScalePlane_16(src, src_w, src_w, src_h, dst_c, dst_w, dst_w,
                                 kDstH, f));
      MaskCpuFlags(benchmark_cpu_info_);
      EXPECT_EQ(0, ScalePlane_16(src, src_w, src_w, src_h, dst_opt, dst_w,
                                 dst_w, kDstH, f));
      for (int i = 0; i < dst_w * kDstH; ++i) {
        ASSERT_EQ(dst_c[i], dst_opt[i])
            << "dst_w=" << dst_w << " filter=" << f << " i=" << i;
      }
    }
    free_aligned_buffer_page_end(src8);
    free_aligned_buffer_page_end(dst_c8);
    free_aligned_buffer_page_end(dst_opt8);
  }
}

TEST_F(LibYUVScaleTest, P010Scale_MatchesReference) {
  static const struct {
    int src_w, src_h, dst_w, dst_h;
    FilterMode f;
    int max_ref_diff;
  } kCases[] = {
      {130, 36, 65, 18, kFilterNone, 0},
      {130, 36, 65, 18, kFilterLinear, 0},
      {130, 36, 65, 18, kFilterBilinear, 0},
      {130, 36, 65, 18, kFilterBox, 0},
      {132, 40, 33, 10, kFilterBox, 0},   // Exact 4x4 box (Y exact, UV box)
      {256, 128, 64, 32, kFilterBox, 0},  // Exact 4x4 box (Y & UV aligned)
      {136, 40, 34, 10, kFilterBox, 0},   // Exact 4x4 box (Y & UV odd tail)
      {132, 40, 33, 10, kFilterBilinear, 0},
      {132, 40, 33, 10, kFilterLinear, 0},
      {132, 40, 33, 10, kFilterNone, 0},
      {138, 30, 46, 10, kFilterBox, 0},      // 1/3 Box odd tail
      {114, 70, 31, 19, kFilterBox, 0},      // Fractional Box
      {34, 22, 68, 44, kFilterBilinear, 0},  // Up2 Bilinear
      {34, 22, 68, 44, kFilterLinear, 0},    // Up2 Linear
      {34, 22, 68, 44, kFilterNone, 0},      // Up2 None
      {2, 4, 4, 8, kFilterBilinear,
       -1},  // src_uv_width == 1 Up2 (UVScale_16 keeps vertical bilinear)
      {42, 20, 42, 54, kFilterBilinear, 0},   // Vertical-only Up
      {42, 54, 42, 20, kFilterBilinear, 0},   // Vertical-only Down
      {113, 71, 47, 29, kFilterBilinear, 0},  // Arbitrary Down
      {37, 23, 91, 59, kFilterBilinear, 0},   // Arbitrary Up
      {192, 108, 128, 72, kFilterBilinear,
       0},  // 2/3 Bilinear (1080p->720p ratio)
      {192, 108, 128, 72, kFilterLinear, 0},     // 2/3 Linear
      {128, 72, 192, 108, kFilterBilinear, 0},   // 3/2 Bilinear Up
      {128, 72, 192, 108, kFilterLinear, 0},     // 3/2 Linear Up
      {192, -108, 128, 72, kFilterBilinear, 0},  // Inverted 2/3 Bilinear
      {64, -36, 32, 18, kFilterBox, 0},          // Negative src_height invert
  };

  for (const auto& c : kCases) {
    const int abs_sh = Abs(c.src_h);
    const int src_uv_w = (c.src_w + 1) / 2;
    const int src_uv_h = (abs_sh + 1) / 2;
    const int dst_uv_w = (c.dst_w + 1) / 2;
    const int dst_uv_h = (c.dst_h + 1) / 2;
    align_buffer_page_end(src_y8, c.src_w * abs_sh * 2);
    align_buffer_page_end(src_uv8, src_uv_w * src_uv_h * 4);
    align_buffer_page_end(dst_y_c8, c.dst_w * c.dst_h * 2);
    align_buffer_page_end(dst_uv_c8, dst_uv_w * dst_uv_h * 4);
    align_buffer_page_end(dst_y_opt8, c.dst_w * c.dst_h * 2);
    align_buffer_page_end(dst_uv_opt8, dst_uv_w * dst_uv_h * 4);
    align_buffer_page_end(ref_u8, src_uv_w * src_uv_h * 2);
    align_buffer_page_end(ref_v8, src_uv_w * src_uv_h * 2);
    align_buffer_page_end(ref_dy8, c.dst_w * c.dst_h * 2);
    align_buffer_page_end(ref_du8, dst_uv_w * dst_uv_h * 2);
    align_buffer_page_end(ref_dv8, dst_uv_w * dst_uv_h * 2);
    align_buffer_page_end(ref_duv8, dst_uv_w * dst_uv_h * 4);

    uint16_t* src_y = reinterpret_cast<uint16_t*>(src_y8);
    uint16_t* src_uv = reinterpret_cast<uint16_t*>(src_uv8);
    uint16_t* dst_y_c = reinterpret_cast<uint16_t*>(dst_y_c8);
    uint16_t* dst_uv_c = reinterpret_cast<uint16_t*>(dst_uv_c8);
    uint16_t* dst_y_opt = reinterpret_cast<uint16_t*>(dst_y_opt8);
    uint16_t* dst_uv_opt = reinterpret_cast<uint16_t*>(dst_uv_opt8);
    uint16_t* ref_u = reinterpret_cast<uint16_t*>(ref_u8);
    uint16_t* ref_v = reinterpret_cast<uint16_t*>(ref_v8);
    uint16_t* ref_dy = reinterpret_cast<uint16_t*>(ref_dy8);
    uint16_t* ref_du = reinterpret_cast<uint16_t*>(ref_du8);
    uint16_t* ref_dv = reinterpret_cast<uint16_t*>(ref_dv8);
    uint16_t* ref_duv = reinterpret_cast<uint16_t*>(ref_duv8);

    // Exercise full 16-bit range (including replicated MSB low bits).
    MemRandomize(src_y8, c.src_w * abs_sh * 2);
    MemRandomize(src_uv8, src_uv_w * src_uv_h * 4);

    // Reference: split UV at full 16-bit depth, I420Scale_16, merge back.
    MaskCpuFlags(disable_cpu_flags_);
    if (c.src_h < 0) {
      SplitUVPlane_16(src_uv + (src_uv_h - 1) * src_uv_w * 2, -src_uv_w * 2,
                      ref_u, src_uv_w, ref_v, src_uv_w, src_uv_w, src_uv_h, 16);
      ASSERT_EQ(0, I420Scale_16(src_y + (abs_sh - 1) * c.src_w, -c.src_w, ref_u,
                                src_uv_w, ref_v, src_uv_w, c.src_w, abs_sh,
                                ref_dy, c.dst_w, ref_du, dst_uv_w, ref_dv,
                                dst_uv_w, c.dst_w, c.dst_h, c.f));
    } else {
      SplitUVPlane_16(src_uv, src_uv_w * 2, ref_u, src_uv_w, ref_v, src_uv_w,
                      src_uv_w, src_uv_h, 16);
      ASSERT_EQ(0,
                I420Scale_16(src_y, c.src_w, ref_u, src_uv_w, ref_v, src_uv_w,
                             c.src_w, abs_sh, ref_dy, c.dst_w, ref_du, dst_uv_w,
                             ref_dv, dst_uv_w, c.dst_w, c.dst_h, c.f));
    }
    MergeUVPlane_16(ref_du, dst_uv_w, ref_dv, dst_uv_w, ref_duv, dst_uv_w * 2,
                    dst_uv_w, dst_uv_h, 16);

    ASSERT_EQ(0, P010Scale(src_y, c.src_w, src_uv, src_uv_w * 2, c.src_w,
                           c.src_h, dst_y_c, c.dst_w, dst_uv_c, dst_uv_w * 2,
                           c.dst_w, c.dst_h, c.f));
    MaskCpuFlags(benchmark_cpu_info_);
    ASSERT_EQ(0, P010Scale(src_y, c.src_w, src_uv, src_uv_w * 2, c.src_w,
                           c.src_h, dst_y_opt, c.dst_w, dst_uv_opt,
                           dst_uv_w * 2, c.dst_w, c.dst_h, c.f));

    for (int i = 0; i < c.dst_w * c.dst_h; ++i) {
      ASSERT_EQ(dst_y_c[i], dst_y_opt[i])
          << "Y C vs OPT " << c.src_w << "x" << c.src_h << "->" << c.dst_w
          << "x" << c.dst_h << " f=" << c.f << " i=" << i;
      if (c.max_ref_diff >= 0) {
        ASSERT_LE(
            Abs(static_cast<int>(dst_y_opt[i]) - static_cast<int>(ref_dy[i])),
            c.max_ref_diff)
            << "Y vs ref " << c.src_w << "x" << c.src_h << "->" << c.dst_w
            << "x" << c.dst_h << " f=" << c.f << " i=" << i;
      }
    }
    for (int i = 0; i < dst_uv_w * dst_uv_h * 2; ++i) {
      ASSERT_EQ(dst_uv_c[i], dst_uv_opt[i])
          << "UV C vs OPT " << c.src_w << "x" << c.src_h << "->" << c.dst_w
          << "x" << c.dst_h << " f=" << c.f << " i=" << i;
      if (c.max_ref_diff >= 0) {
        ASSERT_LE(
            Abs(static_cast<int>(dst_uv_opt[i]) - static_cast<int>(ref_duv[i])),
            c.max_ref_diff)
            << "UV vs ref " << c.src_w << "x" << c.src_h << "->" << c.dst_w
            << "x" << c.dst_h << " f=" << c.f << " i=" << i;
      }
    }

    free_aligned_buffer_page_end(src_y8);
    free_aligned_buffer_page_end(src_uv8);
    free_aligned_buffer_page_end(dst_y_c8);
    free_aligned_buffer_page_end(dst_uv_c8);
    free_aligned_buffer_page_end(dst_y_opt8);
    free_aligned_buffer_page_end(dst_uv_opt8);
    free_aligned_buffer_page_end(ref_u8);
    free_aligned_buffer_page_end(ref_v8);
    free_aligned_buffer_page_end(ref_dy8);
    free_aligned_buffer_page_end(ref_du8);
    free_aligned_buffer_page_end(ref_dv8);
    free_aligned_buffer_page_end(ref_duv8);
  }
}

TEST_F(LibYUVScaleTest, P010ScaleDownBy4_PreservesFullWhite) {
  const int src_w = 256, src_h = 128;
  const int dst_w = 64, dst_h = 32;
  const int src_uv_w = src_w / 2, src_uv_h = src_h / 2;
  const int dst_uv_w = dst_w / 2, dst_uv_h = dst_h / 2;
  const uint16_t kValues[] = {0xffffu, 0xffc0u};
  align_buffer_page_end(src_y8, src_w * src_h * 2);
  align_buffer_page_end(src_uv8, src_uv_w * src_uv_h * 4);
  align_buffer_page_end(dst_y8, dst_w * dst_h * 2);
  align_buffer_page_end(dst_uv8, dst_uv_w * dst_uv_h * 4);
  uint16_t* src_y = reinterpret_cast<uint16_t*>(src_y8);
  uint16_t* src_uv = reinterpret_cast<uint16_t*>(src_uv8);
  uint16_t* dst_y = reinterpret_cast<uint16_t*>(dst_y8);
  uint16_t* dst_uv = reinterpret_cast<uint16_t*>(dst_uv8);

  for (uint16_t val : kValues) {
    for (int i = 0; i < src_w * src_h; ++i) {
      src_y[i] = val;
    }
    for (int i = 0; i < src_uv_w * src_uv_h * 2; ++i) {
      src_uv[i] = val;
    }
    for (FilterMode f :
         {kFilterNone, kFilterLinear, kFilterBilinear, kFilterBox}) {
      MaskCpuFlags(benchmark_cpu_info_);
      ASSERT_EQ(
          0, P010Scale(src_y, src_w, src_uv, src_uv_w * 2, src_w, src_h, dst_y,
                       dst_w, dst_uv, dst_uv_w * 2, dst_w, dst_h, f));
      for (int i = 0; i < dst_w * dst_h; ++i) {
        ASSERT_EQ(val, dst_y[i]) << "Y val=" << val << " f=" << f << " i=" << i;
        ASSERT_EQ(0xffc0u, dst_y[i] & 0xffc0u);
      }
      for (int i = 0; i < dst_uv_w * dst_uv_h * 2; ++i) {
        ASSERT_EQ(val, dst_uv[i])
            << "UV val=" << val << " f=" << f << " i=" << i;
        ASSERT_EQ(0xffc0u, dst_uv[i] & 0xffc0u);
      }
    }
  }

  free_aligned_buffer_page_end(src_y8);
  free_aligned_buffer_page_end(src_uv8);
  free_aligned_buffer_page_end(dst_y8);
  free_aligned_buffer_page_end(dst_uv8);
}

TEST_F(LibYUVScaleTest, ScaleFilterCols_16_Exact) {
  const int kMaxSrc = 4096;
  const int kMaxDst = 1280;
  align_buffer_page_end(src8, (kMaxSrc + 2) * 2);
  align_buffer_page_end(dst_c8, kMaxDst * 2);
  align_buffer_page_end(dst_opt8, kMaxDst * 2);
  uint16_t* src = reinterpret_cast<uint16_t*>(src8);
  uint16_t* dst_c = reinterpret_cast<uint16_t*>(dst_c8);
  uint16_t* dst_opt = reinterpret_cast<uint16_t*>(dst_opt8);
  static const uint16_t kEdges[] = {0,     1,     2,     255,   256,  1023,
                                    32767, 32768, 32769, 65534, 65535};
  MemRandomize(src8, (kMaxSrc + 2) * 2);
  for (int i = 0; i < 121; ++i) {
    src[i] = kEdges[i % 11];
  }
  struct Case {
    int src_w;
    int dst_w;
    bool flip;
  };
  static const Case kCases[] = {
      {1920, 1280, false},  // 1080p -> 720p (dx = 1.5)
      {1280, 1920, false},  // 720p -> 1080p (dx = 0.667) -> clamped to kMaxDst
      {640, 960, false},    // Upscale (dx = 0.667)
      {1920, 960, false},   // dx = 2.0
      {1920, 640, false},   // dx = 3.0 (> 2.0 fallback)
      {1920, 513, false},   // dx = 3.74 odd width
      {192, 127, true},     // Negative dx (horizontal flip)
      {19, 13, false},     {17, 17, false}, {7, 1, false},   {16, 15, false},
      {32, 16, false},     {33, 31, false}, {97, 65, false}, {129, 85, false},
  };
  for (const auto& c : kCases) {
    if (c.dst_w > kMaxDst || c.src_w > kMaxSrc) {
      continue;
    }
    int x = 0, y = 0, dx = 0, dy = 0;
    ScaleSlope(c.flip ? -c.src_w : c.src_w, 16, c.dst_w, 16, kFilterBilinear,
               &x, &y, &dx, &dy);
    // Exact source tail buffer size to catch any 1-byte overread under ASan.
    align_buffer_page_end(s_exact8, (c.src_w + 1) * 2);
    uint16_t* s_exact = reinterpret_cast<uint16_t*>(s_exact8);
    memcpy(s_exact, src, c.src_w * 2);
    s_exact[c.src_w] = s_exact[c.src_w - 1];
    ScaleFilterCols_16_C(dst_c, s_exact, c.dst_w, x, dx);

    auto check = [&](void (*fn)(uint16_t*, const uint16_t*, int, int, int),
                     const char* name) {
      memset(dst_opt, 0xaa, c.dst_w * 2);
      fn(dst_opt, s_exact, c.dst_w, x, dx);
      for (int i = 0; i < c.dst_w; ++i) {
        ASSERT_EQ(dst_c[i], dst_opt[i])
            << name << " src_w=" << c.src_w << " dst_w=" << c.dst_w
            << " flip=" << c.flip << " i=" << i;
      }
    };
#if defined(HAS_SCALEFILTERCOLS_16_SSE2)
    if (TestCpuFlag(kCpuHasSSE2)) {
      check(ScaleFilterCols_16_SSE2, "SSE2");
    }
#endif
#if defined(HAS_SCALEFILTERCOLS_16_AVX2)
    if (TestCpuFlag(kCpuHasAVX2)) {
      check(ScaleFilterCols_16_AVX2, "AVX2");
    }
#endif
#if defined(HAS_SCALEFILTERCOLS_16_AVX512BW)
    if (TestCpuFlag(kCpuHasAVX512BW)) {
      check(ScaleFilterCols_16_AVX512BW, "AVX512BW");
    }
#endif
#if defined(HAS_SCALEFILTERCOLS_16_NEON)
    if (TestCpuFlag(kCpuHasNEON)) {
      check(ScaleFilterCols_16_NEON, "NEON");
    }
#endif
#if defined(HAS_SCALEFILTERCOLS_16_RVV)
    if (TestCpuFlag(kCpuHasRVV)) {
      check(ScaleFilterCols_16_RVV, "RVV");
    }
#endif
#if defined(HAS_SCALEFILTERCOLS_16_HVX)
    if (TestCpuFlag(kCpuHasHVX)) {
      check(ScaleFilterCols_16_HVX, "HVX");
    }
#endif
#if defined(HAS_SCALEFILTERCOLS_16_WASMSIMD)
    if (TestCpuFlag(kCpuHasWASMSIMD)) {
      check(ScaleFilterCols_16_WASMSIMD, "WASMSIMD");
    }
#endif
#if defined(HAS_SCALEFILTERCOLS_16_LSX)
    if (TestCpuFlag(kCpuHasLSX)) {
      check(ScaleFilterCols_16_LSX, "LSX");
    }
#endif
#if defined(HAS_SCALEFILTERCOLS_16_LASX)
    if (TestCpuFlag(kCpuHasLASX)) {
      check(ScaleFilterCols_16_LASX, "LASX");
    }
#endif
    free_aligned_buffer_page_end(s_exact8);
  }
  free_aligned_buffer_page_end(src8);
  free_aligned_buffer_page_end(dst_c8);
  free_aligned_buffer_page_end(dst_opt8);
}

TEST_F(LibYUVScaleTest, P010Scale1080pTo720p_Bilinear) {
  const int src_w = 1920, src_h = 1080;
  const int dst_w = 1280, dst_h = 720;
  const int src_uv_w = src_w / 2, src_uv_h = src_h / 2;
  const int dst_uv_w = dst_w / 2, dst_uv_h = dst_h / 2;
  align_buffer_page_end(src_y8, src_w * src_h * 2);
  align_buffer_page_end(src_uv8, src_uv_w * src_uv_h * 4);
  align_buffer_page_end(dst_y_c8, dst_w * dst_h * 2);
  align_buffer_page_end(dst_uv_c8, dst_uv_w * dst_uv_h * 4);
  align_buffer_page_end(dst_y_opt8, dst_w * dst_h * 2);
  align_buffer_page_end(dst_uv_opt8, dst_uv_w * dst_uv_h * 4);

  uint16_t* src_y = reinterpret_cast<uint16_t*>(src_y8);
  uint16_t* src_uv = reinterpret_cast<uint16_t*>(src_uv8);
  uint16_t* dst_y_c = reinterpret_cast<uint16_t*>(dst_y_c8);
  uint16_t* dst_uv_c = reinterpret_cast<uint16_t*>(dst_uv_c8);
  uint16_t* dst_y_opt = reinterpret_cast<uint16_t*>(dst_y_opt8);
  uint16_t* dst_uv_opt = reinterpret_cast<uint16_t*>(dst_uv_opt8);

  MemRandomize(src_y8, src_w * src_h * 2);
  MemRandomize(src_uv8, src_uv_w * src_uv_h * 4);

  MaskCpuFlags(disable_cpu_flags_);
  ASSERT_EQ(0, P010Scale(src_y, src_w, src_uv, src_uv_w * 2, src_w, src_h,
                         dst_y_c, dst_w, dst_uv_c, dst_uv_w * 2, dst_w, dst_h,
                         kFilterBilinear));
  MaskCpuFlags(benchmark_cpu_info_);
  for (int i = 0; i < benchmark_iterations_; ++i) {
    ASSERT_EQ(0, P010Scale(src_y, src_w, src_uv, src_uv_w * 2, src_w, src_h,
                           dst_y_opt, dst_w, dst_uv_opt, dst_uv_w * 2, dst_w,
                           dst_h, kFilterBilinear));
  }

  for (int i = 0; i < dst_w * dst_h; ++i) {
    ASSERT_EQ(dst_y_c[i], dst_y_opt[i]) << "Y mismatch at " << i;
  }
  for (int i = 0; i < dst_uv_w * dst_uv_h * 2; ++i) {
    ASSERT_EQ(dst_uv_c[i], dst_uv_opt[i]) << "UV mismatch at " << i;
  }

  free_aligned_buffer_page_end(src_y8);
  free_aligned_buffer_page_end(src_uv8);
  free_aligned_buffer_page_end(dst_y_c8);
  free_aligned_buffer_page_end(dst_uv_c8);
  free_aligned_buffer_page_end(dst_y_opt8);
  free_aligned_buffer_page_end(dst_uv_opt8);
}

}  // namespace libyuv
