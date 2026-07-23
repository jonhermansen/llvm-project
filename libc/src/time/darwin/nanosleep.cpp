//===-- Darwin implementation of nanosleep --------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "src/time/nanosleep.h"

#include "src/__support/OSUtil/darwin/syscall.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include <sys/syscall.h>

#ifndef SYS___semwait_signal_nocancel
#define SYS___semwait_signal_nocancel 423
#endif

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(int, nanosleep, (const timespec *req, timespec *rem)) {
  int ret = LIBC_NAMESPACE::syscall_impl<int>(
      SYS___semwait_signal_nocancel, 0, 0, 1, 1,
      static_cast<long>(req->tv_sec), static_cast<long>(req->tv_nsec));
  if (ret < 0) {
    libc_errno = -ret;
    return -1;
  }
  return ret;
}

} // namespace LIBC_NAMESPACE_DECL
