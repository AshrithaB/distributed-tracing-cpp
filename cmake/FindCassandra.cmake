# FindCassandra.cmake - Find Cassandra C++ driver
# This module defines:
#  CASSANDRA_FOUND - System has Cassandra driver
#  CASSANDRA_INCLUDE_DIRS - Cassandra include directories
#  CASSANDRA_LIBRARIES - Libraries needed to use Cassandra

find_package(PkgConfig REQUIRED)
pkg_check_modules(PC_CASSANDRA QUIET cassandra)

find_path(CASSANDRA_INCLUDE_DIR
    NAMES cassandra.h
    PATHS ${PC_CASSANDRA_INCLUDE_DIRS}
)

find_library(CASSANDRA_LIBRARY
    NAMES cassandra
    PATHS ${PC_CASSANDRA_LIBRARY_DIRS}
)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(Cassandra
    REQUIRED_VARS CASSANDRA_LIBRARY CASSANDRA_INCLUDE_DIR
)

if(CASSANDRA_FOUND)
    set(CASSANDRA_LIBRARIES ${CASSANDRA_LIBRARY})
    set(CASSANDRA_INCLUDE_DIRS ${CASSANDRA_INCLUDE_DIR})
endif()

mark_as_advanced(CASSANDRA_INCLUDE_DIR CASSANDRA_LIBRARY)
