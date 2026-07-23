//===-- Internal header for Darwin signals ----------------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_SIGNAL_DARWIN_SIGNAL_UTILS_H
#define LLVM_LIBC_SRC_SIGNAL_DARWIN_SIGNAL_UTILS_H

#include "hdr/types/sigset_t.h"
#include "src/__support/common.h"
#include "src/__support/macros/config.h"

#include <signal.h>

namespace LIBC_NAMESPACE_DECL {

// On Darwin, sigset_t is uint32_t. These helpers operate on it directly.

LIBC_INLINE constexpr sigset_t full_set() {
  return static_cast<sigset_t>(~0U);
}

LIBC_INLINE constexpr sigset_t empty_set() { return static_cast<sigset_t>(0); }

// Set the bit corresponding to |signal| in |set|. Return true on success
// and false on failure. The function will fail if |signal| is greater than
// NSIG or negative.
LIBC_INLINE constexpr bool add_signal(sigset_t &set, int signal) {
  if (signal > NSIG || signal <= 0)
    return false;
  set |= static_cast<sigset_t>(1U << (signal - 1));
  return true;
}

// Reset the bit corresponding to |signal| in |set|. Return true on success
// and false on failure. The function will fail if |signal| is greater than
// NSIG or negative.
LIBC_INLINE constexpr bool delete_signal(sigset_t &set, int signal) {
  if (signal > NSIG || signal <= 0)
    return false;
  set &= ~static_cast<sigset_t>(1U << (signal - 1));
  return true;
}

} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_SIGNAL_DARWIN_SIGNAL_UTILS_H
