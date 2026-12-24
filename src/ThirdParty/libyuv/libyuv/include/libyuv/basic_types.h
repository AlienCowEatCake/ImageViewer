/*
 *  Copyright 2011 The LibYuv Project Authors. All rights reserved.
 *
 *  Use of this source code is governed by a BSD-style license
 *  that can be found in the LICENSE file in the root of the source
 *  tree. An additional intellectual property rights grant can be found
 *  in the file PATENTS. All contributing project authors may
 *  be found in the AUTHORS file in the root of the source tree.
 */

#ifndef INCLUDE_LIBYUV_BASIC_TYPES_H_
#define INCLUDE_LIBYUV_BASIC_TYPES_H_

#if !defined(LIBYUV_API)
#if defined(_WIN32) || defined(__CYGWIN__)
#if defined(LIBYUV_BUILDING_SHARED_LIBRARY)
#define LIBYUV_API __declspec(dllexport)
#elif defined(LIBYUV_USING_SHARED_LIBRARY)
#define LIBYUV_API __declspec(dllimport)
#else
#define LIBYUV_API
#endif  // LIBYUV_BUILDING_SHARED_LIBRARY
#elif defined(__GNUC__) && (__GNUC__ >= 4) && !defined(__APPLE__) && \
    (defined(LIBYUV_BUILDING_SHARED_LIBRARY) ||                      \
     defined(LIBYUV_USING_SHARED_LIBRARY))
#define LIBYUV_API __attribute__((visibility("default")))
#else
#define LIBYUV_API
#endif  // __GNUC__
#endif  // LIBYUV_API

// Optional deprecation attribute for legacy APIs. Off by default so existing
// callers building with -Werror are unaffected; define
// LIBYUV_ENABLE_DEPRECATED_WARNINGS to flag legacy API usage at compile time.
#if !defined(LIBYUV_DEPRECATED)
#if defined(LIBYUV_ENABLE_DEPRECATED_WARNINGS)
#if defined(__GNUC__) || defined(__clang__)
#define LIBYUV_DEPRECATED __attribute__((deprecated))
#elif defined(_MSC_VER)
#define LIBYUV_DEPRECATED __declspec(deprecated)
#else
#define LIBYUV_DEPRECATED
#endif
#else
#define LIBYUV_DEPRECATED
#endif
#endif  // LIBYUV_DEPRECATED

// Master switch to exclude deprecated/legacy categories for smaller builds.
// Individual sub-flags may also be defined independently.
#ifdef LIBYUV_DISABLE_LEGACY
#ifndef LIBYUV_DISABLE_COMPARE
#define LIBYUV_DISABLE_COMPARE
#endif
#ifndef LIBYUV_DISABLE_EFFECTS
#define LIBYUV_DISABLE_EFFECTS
#endif
#ifndef LIBYUV_DISABLE_ARGB1555_4444
#define LIBYUV_DISABLE_ARGB1555_4444
#endif
#ifndef LIBYUV_DISABLE_AR64
#define LIBYUV_DISABLE_AR64
#endif
#ifndef LIBYUV_DISABLE_LEGACY_API
#define LIBYUV_DISABLE_LEGACY_API
#endif
#endif  // LIBYUV_DISABLE_LEGACY

#endif  // INCLUDE_LIBYUV_BASIC_TYPES_H_
