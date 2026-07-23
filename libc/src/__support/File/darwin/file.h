//===--- Darwin specialization of the File data structure ------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "hdr/types/off_t.h"
#include "src/__support/File/file.h"
#include "src/__support/macros/config.h"

namespace LIBC_NAMESPACE_DECL {

FileIOResult darwin_file_write(File *, const void *, size_t);
FileIOResult darwin_file_read(File *, void *, size_t);
ErrorOr<off_t> darwin_file_seek(File *, off_t, int);
int darwin_file_close(File *);

class DarwinFile : public File {
  int fd;

public:
  constexpr DarwinFile(int file_descriptor, uint8_t *buffer, size_t buffer_size,
                       int buffer_mode, bool owned, File::ModeFlags modeflags)
      : File(&darwin_file_write, &darwin_file_read, &darwin_file_seek,
             &darwin_file_close, buffer, buffer_size, buffer_mode, owned,
             modeflags),
        fd(file_descriptor) {}

  int get_fd() const { return fd; }
};

// Create a File object and associate it with a fd.
ErrorOr<DarwinFile *> create_file_from_fd(int fd, const char *mode);

} // namespace LIBC_NAMESPACE_DECL
