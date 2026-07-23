//===-- Darwin implementation of fork --------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "src/unistd/fork.h"

#include "src/__support/common.h"
#include "src/__support/libc_errno.h"
#include "src/__support/macros/config.h"
#include "src/__support/macros/properties/architectures.h"
#include <sys/syscall.h>

// Darwin fork returns child PID in the primary register (x0/rax) to BOTH
// parent and child.  A secondary register (x1 on aarch64, edx on x86_64)
// is 0 in the parent and 1 in the child.  The generic syscall_impl only
// captures the primary register, so we inline the syscall here.

namespace LIBC_NAMESPACE_DECL {

LLVM_LIBC_FUNCTION(pid_t, fork, (void)) {
  long pid;
  long is_child;

#ifdef LIBC_TARGET_ARCH_IS_ANY_ARM
  register long x16 __asm__("x16") = SYS_fork;
  register long x0 __asm__("x0");
  register long x1 __asm__("x1");
  LIBC_INLINE_ASM("svc 0x80\n"
                   "b.cc 1f\n"
                   "neg x0, x0\n"
                   "1:"
                   : "=r"(x0), "=r"(x1)
                   : "r"(x16)
                   : "memory", "cc");
  pid = x0;
  is_child = x1;
#elif defined(LIBC_TARGET_ARCH_IS_X86_64)
  register long rax __asm__("rax") = 0x2000000 | SYS_fork;
  register long rdx __asm__("rdx");
  LIBC_INLINE_ASM("syscall\n"
                   "jnc 1f\n"
                   "negq %%rax\n"
                   "1:"
                   : "+r"(rax), "=r"(rdx)
                   :
                   : "rcx", "r11", "memory", "cc");
  pid = rax;
  is_child = rdx;
#else
#error "Unsupported architecture for Darwin fork"
#endif

  if (pid < 0) {
    libc_errno = static_cast<int>(-pid);
    return -1;
  }
  return is_child ? 0 : static_cast<pid_t>(pid);
}

} // namespace LIBC_NAMESPACE_DECL
