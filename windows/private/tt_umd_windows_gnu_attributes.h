// SPDX-FileCopyrightText: © 2026 Tenstorrent Inc.
//
// SPDX-License-Identifier: Apache-2.0

// Forced-include for a tt-umd source that uses a GCC attribute MSVC does not understand and that
// carries no meaning for the Windows build: tls_model (silicon_tlb_window.cpp). It is applied by
// windows/cmake/umd_windows_targets.cmake, so an attribute anywhere else stays a compile error.

#pragma once

#define __attribute__(x)
