/*
 *  Copyright 2011 The LibYuv Project Authors. All rights reserved.
 *
 *  Use of this source code is governed by a BSD-style license
 *  that can be found in the LICENSE file in the root of the source
 *  tree. An additional intellectual property rights grant can be found
 *  in the file PATENTS. All contributing project authors may
 *  be found in the AUTHORS file in the root of the source tree.
 */

#ifndef UNIT_TEST_UNIT_TEST_H_  // NOLINT
#define UNIT_TEST_UNIT_TEST_H_

// pragma to disable warning for ASSERT_NE
#include <gtest/gtest.h>  // IWYU pragma: export

#include "../unit_test/test_utils.h"

#ifdef LIBYUV_DISABLE_LEGACY
#undef ENABLE_ROW_TESTS
#endif

class LibYUVTest : public ::testing::Test {
 protected:
  LibYUVTest();

  int benchmark_iterations_;  // Default 1. Use 1000 for benchmarking.
  int benchmark_width_;       // Default 128.  Use 640 for benchmarking VGA.
  int benchmark_height_;      // Default 72.  Use 360 for benchmarking VGA.
  int benchmark_pixels_div1280_;  // Total pixels to benchmark / 1280.
  int disable_cpu_flags_;         // Default 1.  Use -1 for benchmarking.
  int benchmark_cpu_info_;        // Default -1.  Use 1 to disable SIMD.
  bool is_max_cpu_tier_;          // True on the highest ISA tier pass.
};

class LibYUVColorTest : public LibYUVTest {};
class LibYUVConvertTest : public LibYUVTest {};
class LibYUVScaleTest : public LibYUVTest {};
class LibYUVRotateTest : public LibYUVTest {};
class LibYUVPlanarTest : public LibYUVTest {};
class LibYUVBaseTest : public LibYUVTest {};
class LibYUVCompareTest : public LibYUVTest {};

#ifdef LIBYUV_DISABLE_COMPARE
namespace libyuv {
static inline uint32_t HashDjb2(const uint8_t* src,
                                uint64_t count,
                                uint32_t seed) {
  uint32_t hash = seed;
  while (count--) {
    hash = hash * 33 + *src++;
  }
  return hash;
}
}  // namespace libyuv
#endif  // LIBYUV_DISABLE_COMPARE

#endif  // UNIT_TEST_UNIT_TEST_H_  NOLINT
