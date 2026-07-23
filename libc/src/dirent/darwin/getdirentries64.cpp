//===-- Darwin implementation of getdirentries64 ---------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "src/dirent/getdirentries64.h"

#include "src/__support/OSUtil/darwin/syscall.h"
#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include <sys/syscall.h>

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(ssize_t, getdirentries64,
                   (int fd, char *buf, ssize_t nbytes, off_t *basep)) {
  long ret = LIBC_NAMESPACE::syscall_impl<long>(
      SYS_getdirentries64, fd, reinterpret_cast<long>(buf), nbytes,
      reinterpret_cast<long>(basep));
  if (ret < 0) {
    libc_errno = static_cast<int>(-ret);
    return -1;
  }
  return static_cast<ssize_t>(ret);
}

} // namespace LIBC_NAMESPACE_DECL
