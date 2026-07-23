//===-- Implementation header for getdirentries64 ---------------*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC_DIRENT_GETDIRENTRIES64_H
#define LLVM_LIBC_SRC_DIRENT_GETDIRENTRIES64_H

#include "hdr/types/off_t.h"
#include "hdr/types/ssize_t.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {

ssize_t getdirentries64(int fd, char *buf, ssize_t nbytes, off_t *basep);

} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC_DIRENT_GETDIRENTRIES64_H
