//===- darwin-aarch64 floating point env manipulation functions -*- C++ -*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#ifndef LLVM_LIBC_SRC___SUPPORT_FPUTIL_AARCH64_FENV_DARWIN_IMPL_H
#define LLVM_LIBC_SRC___SUPPORT_FPUTIL_AARCH64_FENV_DARWIN_IMPL_H

#include "src/__support/macros/attributes.h" // LIBC_INLINE
#include "src/__support/macros/config.h"
#include "src/__support/macros/properties/architectures.h"

#if !defined(LIBC_TARGET_ARCH_IS_AARCH64) || !defined(__APPLE__)
#error "Invalid include"
#endif

#include <arm_acle.h>

#include "hdr/fenv_macros.h"
#include "hdr/stdint_proxy.h"
#include "hdr/types/fenv_t.h"
#include "src/__support/FPUtil/FPBits.h"

namespace LIBC_NAMESPACE_DECL {
namespace fputil {

struct FEnv {
  struct FPState {
    uint64_t StatusWord;
    uint64_t ControlWord;
  };

  static_assert(
      sizeof(fenv_t) == sizeof(FPState),
      "Internal floating point state does not match the public fenv_t type.");

  static constexpr uint32_t TONEAREST = 0x0;
  static constexpr uint32_t UPWARD = 0x1;
  static constexpr uint32_t DOWNWARD = 0x2;
  static constexpr uint32_t TOWARDZERO = 0x3;

  // FPSR exception status flag bit positions (arm64 hardware encoding).
  static constexpr uint32_t INVALID_F = 0x1;
  static constexpr uint32_t DIVBYZERO_F = 0x2;
  static constexpr uint32_t OVERFLOW_F = 0x4;
  static constexpr uint32_t UNDERFLOW_F = 0x8;
  static constexpr uint32_t INEXACT_F = 0x10;
  static constexpr uint32_t FLUSHTOZERO_F = 0x80;

  // FPCR exception trap enable bit positions (arm64 hardware encoding).
  static constexpr uint32_t TRAP_INVALID = 0x00000100;
  static constexpr uint32_t TRAP_DIVBYZERO = 0x00000200;
  static constexpr uint32_t TRAP_OVERFLOW = 0x00000400;
  static constexpr uint32_t TRAP_UNDERFLOW = 0x00000800;
  static constexpr uint32_t TRAP_INEXACT = 0x00001000;
  static constexpr uint32_t TRAP_DENORMAL = 0x00008000;
  static constexpr uint32_t FLUSH_TO_ZERO = 0x01000000;

  static constexpr uint32_t ROUNDING_CONTROL_BIT_POSITION = 22;

  LIBC_INLINE static uint32_t getStatusValueForExcept(int excepts) {
    return ((excepts & FE_INVALID) ? INVALID_F : 0) |
           ((excepts & FE_DIVBYZERO) ? DIVBYZERO_F : 0) |
           ((excepts & FE_OVERFLOW) ? OVERFLOW_F : 0) |
           ((excepts & FE_UNDERFLOW) ? UNDERFLOW_F : 0) |
           ((excepts & FE_INEXACT) ? INEXACT_F : 0);
  }

  LIBC_INLINE static int exceptionStatusToMacro(uint32_t status) {
    return ((status & INVALID_F) ? FE_INVALID : 0) |
           ((status & DIVBYZERO_F) ? FE_DIVBYZERO : 0) |
           ((status & OVERFLOW_F) ? FE_OVERFLOW : 0) |
           ((status & UNDERFLOW_F) ? FE_UNDERFLOW : 0) |
           ((status & INEXACT_F) ? FE_INEXACT : 0);
  }

  LIBC_INLINE static uint32_t getControlWordForExcept(int excepts) {
    return ((excepts & FE_INVALID) ? TRAP_INVALID : 0) |
           ((excepts & FE_DIVBYZERO) ? TRAP_DIVBYZERO : 0) |
           ((excepts & FE_OVERFLOW) ? TRAP_OVERFLOW : 0) |
           ((excepts & FE_UNDERFLOW) ? TRAP_UNDERFLOW : 0) |
           ((excepts & FE_INEXACT) ? TRAP_INEXACT : 0);
  }

  LIBC_INLINE static int controlWordToExcept(uint32_t control) {
    return ((control & TRAP_INVALID) ? FE_INVALID : 0) |
           ((control & TRAP_DIVBYZERO) ? FE_DIVBYZERO : 0) |
           ((control & TRAP_OVERFLOW) ? FE_OVERFLOW : 0) |
           ((control & TRAP_UNDERFLOW) ? FE_UNDERFLOW : 0) |
           ((control & TRAP_INEXACT) ? FE_INEXACT : 0);
  }

  LIBC_INLINE static uint32_t get_control_word() { return __arm_rsr("fpcr"); }

  LIBC_INLINE static void set_control_word(uint32_t fpcr) {
    __arm_wsr("fpcr", fpcr);
  }

  LIBC_INLINE static uint32_t get_status_word() { return __arm_rsr("fpsr"); }

  LIBC_INLINE static void set_status_word(uint32_t fpsr) {
    __arm_wsr("fpsr", fpsr);
  }
};

LIBC_INLINE int enable_except(int excepts) {
  uint32_t control_word = FEnv::get_control_word();
  int old_excepts = FEnv::controlWordToExcept(control_word);
  control_word |= FEnv::getControlWordForExcept(excepts);
  FEnv::set_control_word(control_word);
  return old_excepts;
}

LIBC_INLINE int disable_except(int excepts) {
  uint32_t control_word = FEnv::get_control_word();
  int old_excepts = FEnv::controlWordToExcept(control_word);
  control_word &= ~FEnv::getControlWordForExcept(excepts);
  FEnv::set_control_word(control_word);
  return old_excepts;
}

LIBC_INLINE int get_except() {
  uint32_t control_word = FEnv::get_control_word();
  return FEnv::controlWordToExcept(control_word);
}

LIBC_INLINE int clear_except(int excepts) {
  uint32_t status_word = FEnv::get_status_word();
  status_word &= ~FEnv::getStatusValueForExcept(excepts);
  FEnv::set_status_word(status_word);
  return 0;
}

LIBC_INLINE int test_except(int excepts) {
  uint32_t status_word = FEnv::get_status_word();
  return FEnv::exceptionStatusToMacro(status_word &
                                      FEnv::getStatusValueForExcept(excepts));
}

LIBC_INLINE int set_except(int excepts) {
  uint32_t status_word = FEnv::get_status_word();
  status_word |= FEnv::getStatusValueForExcept(excepts);
  FEnv::set_status_word(status_word);
  return 0;
}

LIBC_INLINE int raise_except(int excepts) {
  float zero = 0.0f;
  float one = 1.0f;
  float large_value = FPBits<float>::max_normal().get_val();
  float small_value = FPBits<float>::min_normal().get_val();
  auto divfunc = [](float a, float b) {
    __asm__ __volatile__("ldr  s0, %0\n\t"
                         "ldr  s1, %1\n\t"
                         "fdiv s0, s0, s1\n\t"
                         : // No outputs
                         : "m"(a), "m"(b)
                         : "s0", "s1" /* s0 and s1 are clobbered */);
  };

  uint32_t to_raise = FEnv::getStatusValueForExcept(excepts);
  int result = 0;

  if (to_raise & FEnv::INVALID_F) {
    divfunc(zero, zero);
    if (!(FEnv::get_status_word() & FEnv::INVALID_F))
      result = -1;
  }

  if (to_raise & FEnv::DIVBYZERO_F) {
    divfunc(one, zero);
    if (!(FEnv::get_status_word() & FEnv::DIVBYZERO_F))
      result = -1;
  }
  if (to_raise & FEnv::OVERFLOW_F) {
    divfunc(large_value, small_value);
    if (!(FEnv::get_status_word() & FEnv::OVERFLOW_F))
      result = -1;
  }
  if (to_raise & FEnv::UNDERFLOW_F) {
    divfunc(small_value, large_value);
    if (!(FEnv::get_status_word() & FEnv::UNDERFLOW_F))
      result = -1;
  }
  if (to_raise & FEnv::INEXACT_F) {
    float two = 2.0f;
    float three = 3.0f;
    divfunc(two, three);
    if (!(FEnv::get_status_word() & FEnv::INEXACT_F))
      result = -1;
  }
  return result;
}

LIBC_INLINE int get_round() {
  uint32_t rounding_mode =
      (FEnv::get_control_word() >> FEnv::ROUNDING_CONTROL_BIT_POSITION) & 0x3;
  switch (rounding_mode) {
  case FEnv::TONEAREST:
    return FE_TONEAREST;
  case FEnv::DOWNWARD:
    return FE_DOWNWARD;
  case FEnv::UPWARD:
    return FE_UPWARD;
  case FEnv::TOWARDZERO:
    return FE_TOWARDZERO;
  default:
    return -1; // Error value.
  }
}

LIBC_INLINE int set_round(int mode) {
  uint32_t bit_value;
  switch (mode) {
  case FE_TONEAREST:
    bit_value = FEnv::TONEAREST;
    break;
  case FE_DOWNWARD:
    bit_value = FEnv::DOWNWARD;
    break;
  case FE_UPWARD:
    bit_value = FEnv::UPWARD;
    break;
  case FE_TOWARDZERO:
    bit_value = FEnv::TOWARDZERO;
    break;
  default:
    return 1; // To indicate failure
  }

  uint32_t control_word = FEnv::get_control_word();
  control_word &= ~(0x3u << FEnv::ROUNDING_CONTROL_BIT_POSITION);
  control_word |= (bit_value << FEnv::ROUNDING_CONTROL_BIT_POSITION);
  FEnv::set_control_word(control_word);

  return 0;
}

LIBC_INLINE int get_env(fenv_t *envp) {
  FEnv::FPState *state = reinterpret_cast<FEnv::FPState *>(envp);
  state->ControlWord = FEnv::get_control_word();
  state->StatusWord = FEnv::get_status_word();
  return 0;
}

LIBC_INLINE int set_env(const fenv_t *envp) {
  if (envp == FE_DFL_ENV) {
    // Default status and control words bits are all zeros so we just
    // write zeros.
    FEnv::set_status_word(0);
    FEnv::set_control_word(0);
    return 0;
  }
  const FEnv::FPState *state = reinterpret_cast<const FEnv::FPState *>(envp);
  FEnv::set_control_word(static_cast<uint32_t>(state->ControlWord));
  FEnv::set_status_word(static_cast<uint32_t>(state->StatusWord));
  return 0;
}

} // namespace fputil
} // namespace LIBC_NAMESPACE_DECL

#endif // LLVM_LIBC_SRC___SUPPORT_FPUTIL_AARCH64_FENV_DARWIN_IMPL_H
