/*
 * SPDX-FileCopyrightText: 2026 recelilious and the Paneport contributors
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

/* The platform that the shaders generated at run time name. The values for iOS are the
 * counterparts of those for macOS: iOS 17 is the first with Metal 3.1 and iOS 18 the first with
 * Metal 3.2, as macOS 14 and macOS 15 are. Apple's compiler writes the same numbers into the
 * libraries that it makes for these targets. */

#pragma once

#include "metallib_writer.hpp"

#ifdef __APPLE__
#include <TargetConditionals.h>
#endif

namespace dxmt::air_platform {

#if defined(__APPLE__) && TARGET_OS_IPHONE
inline constexpr char triple_metal_310[] = "air64-apple-ios17.0.0";
inline constexpr char triple_metal_320[] = "air64-apple-ios18.0.0";
inline constexpr unsigned sdk_major = 18;
inline constexpr auto metallib_platform = metallib::Platform::MTLBPlatform_iOS;
inline constexpr auto metallib_os = metallib::OS::MTLBOS_iOS;
inline constexpr uint16_t os_major = 17;
inline constexpr uint16_t os_minor = 0;
#else
inline constexpr char triple_metal_310[] = "air64-apple-macosx14.0.0";
inline constexpr char triple_metal_320[] = "air64-apple-macosx15.0.0";
inline constexpr unsigned sdk_major = 15;
inline constexpr auto metallib_platform = metallib::Platform::MTLBPlatform_macOS;
inline constexpr auto metallib_os = metallib::OS::MTLBOS_macOS;
inline constexpr uint16_t os_major = 14;
inline constexpr uint16_t os_minor = 4;
#endif

} // namespace dxmt::air_platform
