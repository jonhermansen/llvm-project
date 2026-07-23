add_entrypoint_object(
  clock_gettime
  SRCS
    clock_gettime.cpp
  HDRS
    # The public header is part of the parent directory's library.
  DEPENDS
    libc.src.__support.time.clock_gettime
    libc.src.errno.errno
)

add_entrypoint_object(
  nanosleep
  SRCS
    nanosleep.cpp
  HDRS
    ../nanosleep.h
  DEPENDS
    libc.hdr.types.struct_timespec
    libc.src.__support.OSUtil.osutil
    libc.src.errno.errno
)

add_entrypoint_object(
  gettimeofday
  SRCS
    gettimeofday.cpp
  HDRS
    ../gettimeofday.h
  DEPENDS
    libc.src.__support.OSUtil.osutil
    libc.src.errno.errno
)
