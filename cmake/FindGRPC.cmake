# FindGRPC.cmake - Find gRPC installation
# This module defines:
#  GRPC_FOUND - System has gRPC
#  GRPC_INCLUDE_DIRS - gRPC include directories
#  GRPC_LIBRARIES - Libraries needed to use gRPC

find_package(PkgConfig REQUIRED)
pkg_check_modules(PC_GRPC QUIET grpc++)

find_path(GRPC_INCLUDE_DIR
    NAMES grpc++/grpc++.h
    PATHS ${PC_GRPC_INCLUDE_DIRS}
)

find_library(GRPC_LIBRARY
    NAMES grpc++
    PATHS ${PC_GRPC_LIBRARY_DIRS}
)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(GRPC
    REQUIRED_VARS GRPC_LIBRARY GRPC_INCLUDE_DIR
)

if(GRPC_FOUND)
    set(GRPC_LIBRARIES ${GRPC_LIBRARY})
    set(GRPC_INCLUDE_DIRS ${GRPC_INCLUDE_DIR})
endif()

mark_as_advanced(GRPC_INCLUDE_DIR GRPC_LIBRARY)
