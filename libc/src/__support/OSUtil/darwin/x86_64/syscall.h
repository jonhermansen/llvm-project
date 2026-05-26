//===------ inline implementation of Darwin x86_64 syscalls ------* C++ *--===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC___SUPPORT_OSUTIL_DARWIN_X86_64_SYSCALL_H
#define LLVM_LIBC_SRC___SUPPORT_OSUTIL_DARWIN_X86_64_SYSCALL_H

#include "src/__support/common.h"
#include "src/__support/macros/config.h"

// Darwin x86_64 BSD syscall convention:
//   rax = syscall number OR'd with 0x2000000
//   args in rdi, rsi, rdx, r10, r8, r9
//   return in rax; carry flag set on error (rax = errno)
//
// We negate rax on error so callers can use the Linux convention
// (negative return = error, -ret = errno).

#define REGISTER_DECL_0                                                        \
  register long rax __asm__("rax") = 0x2000000 | number;
#define REGISTER_DECL_1                                                        \
  REGISTER_DECL_0                                                             \
  register long rdi __asm__("rdi") = arg1;
#define REGISTER_DECL_2                                                        \
  REGISTER_DECL_1                                                             \
  register long rsi __asm__("rsi") = arg2;
#define REGISTER_DECL_3                                                        \
  REGISTER_DECL_2                                                             \
  register long rdx __asm__("rdx") = arg3;
#define REGISTER_DECL_4                                                        \
  REGISTER_DECL_3                                                             \
  register long r10 __asm__("r10") = arg4;
#define REGISTER_DECL_5                                                        \
  REGISTER_DECL_4                                                             \
  register long r8 __asm__("r8") = arg5;
#define REGISTER_DECL_6                                                        \
  REGISTER_DECL_5                                                             \
  register long r9 __asm__("r9") = arg6;

#define REGISTER_CONSTRAINT_0 "r"(rax)
#define REGISTER_CONSTRAINT_1 REGISTER_CONSTRAINT_0, "r"(rdi)
#define REGISTER_CONSTRAINT_2 REGISTER_CONSTRAINT_1, "r"(rsi)
#define REGISTER_CONSTRAINT_3 REGISTER_CONSTRAINT_2, "r"(rdx)
#define REGISTER_CONSTRAINT_4 REGISTER_CONSTRAINT_3, "r"(r10)
#define REGISTER_CONSTRAINT_5 REGISTER_CONSTRAINT_4, "r"(r8)
#define REGISTER_CONSTRAINT_6 REGISTER_CONSTRAINT_5, "r"(r9)

#define SYSCALL_INSTR(input_constraint)                                        \
  LIBC_INLINE_ASM("syscall\n"                                                 \
                   "jnc 1f\n"                                                  \
                   "negq %%rax\n"                                              \
                   "1:"                                                        \
                   : "=r"(rax)                                                 \
                   : input_constraint                                          \
                   : "rcx", "r11", "memory", "cc")

namespace LIBC_NAMESPACE_DECL {

[[gnu::always_inline]] LIBC_INLINE long syscall_impl(long number) {
  REGISTER_DECL_0;
  SYSCALL_INSTR(REGISTER_CONSTRAINT_0);
  return rax;
}

[[gnu::always_inline]] LIBC_INLINE long syscall_impl(long number, long arg1) {
  REGISTER_DECL_1;
  SYSCALL_INSTR(REGISTER_CONSTRAINT_1);
  return rax;
}

[[gnu::always_inline]] LIBC_INLINE long syscall_impl(long number, long arg1,
                                                     long arg2) {
  REGISTER_DECL_2;
  SYSCALL_INSTR(REGISTER_CONSTRAINT_2);
  return rax;
}

[[gnu::always_inline]] LIBC_INLINE long syscall_impl(long number, long arg1,
                                                     long arg2, long arg3) {
  REGISTER_DECL_3;
  SYSCALL_INSTR(REGISTER_CONSTRAINT_3);
  return rax;
}

[[gnu::always_inline]] LIBC_INLINE long
syscall_impl(long number, long arg1, long arg2, long arg3, long arg4) {
  REGISTER_DECL_4;
  SYSCALL_INSTR(REGISTER_CONSTRAINT_4);
  return rax;
}

[[gnu::always_inline]] LIBC_INLINE long syscall_impl(long number, long arg1,
                                                     long arg2, long arg3,
                                                     long arg4, long arg5) {
  REGISTER_DECL_5;
  SYSCALL_INSTR(REGISTER_CONSTRAINT_5);
  return rax;
}

[[gnu::always_inline]] LIBC_INLINE long syscall_impl(long number, long arg1,
                                                     long arg2, long arg3,
                                                     long arg4, long arg5,
                                                     long arg6) {
  REGISTER_DECL_6;
  SYSCALL_INSTR(REGISTER_CONSTRAINT_6);
  return rax;
}

} // namespace LIBC_NAMESPACE_DECL

#undef REGISTER_DECL_0
#undef REGISTER_DECL_1
#undef REGISTER_DECL_2
#undef REGISTER_DECL_3
#undef REGISTER_DECL_4
#undef REGISTER_DECL_5
#undef REGISTER_DECL_6

#undef REGISTER_CONSTRAINT_0
#undef REGISTER_CONSTRAINT_1
#undef REGISTER_CONSTRAINT_2
#undef REGISTER_CONSTRAINT_3
#undef REGISTER_CONSTRAINT_4
#undef REGISTER_CONSTRAINT_5
#undef REGISTER_CONSTRAINT_6

#endif // LLVM_LIBC_SRC___SUPPORT_OSUTIL_DARWIN_X86_64_SYSCALL_H
