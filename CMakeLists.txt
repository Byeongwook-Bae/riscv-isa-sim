cmake_minimum_required(VERSION 3.8)
project(riscv-isa-sim-wrapper LANGUAGES NONE)

include(ExternalProject)

# Spike 소스 및 빌드 디렉토리 설정
set(SPIKE_SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR})
set(SPIKE_BUILD_DIR ${CMAKE_CURRENT_BINARY_DIR}/build)
set(SPIKE_INSTALL_DIR ${CMAKE_CURRENT_BINARY_DIR}/install)

# Spike를 autotools로 빌드
ExternalProject_Add(spike-build
    SOURCE_DIR "${SPIKE_SRC_DIR}"
    DOWNLOAD_COMMAND ""
    CONFIGURE_COMMAND ${SPIKE_SRC_DIR}/configure 
        --prefix=${SPIKE_INSTALL_DIR}
        CC=${CMAKE_C_COMPILER}
        CXX=${CMAKE_CXX_COMPILER}
        CFLAGS=-fPIC
        CXXFLAGS=-fPIC
    BUILD_COMMAND make -j
    BUILD_IN_SOURCE 0
    BINARY_DIR ${SPIKE_BUILD_DIR}
    INSTALL_COMMAND make install
    BUILD_BYPRODUCTS 
        ${SPIKE_INSTALL_DIR}/lib/libriscv.so
        ${SPIKE_INSTALL_DIR}/lib/libfesvr.a
        ${SPIKE_INSTALL_DIR}/lib/libdisasm.a
        ${SPIKE_INSTALL_DIR}/lib/libsoftfloat.so
        ${SPIKE_INSTALL_DIR}/lib/libcustomext.so
)

# IMPORTED 라이브러리 타겟 생성
add_library(riscv SHARED IMPORTED GLOBAL)
set_target_properties(riscv PROPERTIES
    IMPORTED_LOCATION ${SPIKE_INSTALL_DIR}/lib/libriscv.so
    IMPORTED_NO_SONAME TRUE
)
add_dependencies(riscv spike-build)

add_library(fesvr STATIC IMPORTED GLOBAL)
set_target_properties(fesvr PROPERTIES
    IMPORTED_LOCATION ${SPIKE_INSTALL_DIR}/lib/libfesvr.a
)
add_dependencies(fesvr spike-build)

add_library(disasm STATIC IMPORTED GLOBAL)
set_target_properties(disasm PROPERTIES
    IMPORTED_LOCATION ${SPIKE_INSTALL_DIR}/lib/libdisasm.a
)
add_dependencies(disasm spike-build)

add_library(softfloat SHARED IMPORTED GLOBAL)
set_target_properties(softfloat PROPERTIES
    IMPORTED_LOCATION ${SPIKE_INSTALL_DIR}/lib/libsoftfloat.so
    IMPORTED_NO_SONAME TRUE
)
add_dependencies(softfloat spike-build)

# 인클루드 디렉토리를 부모 스코프로 전달
set(SPIKE_INCLUDE_DIRS ${SPIKE_INSTALL_DIR}/include PARENT_SCOPE)
set(SPIKE_INCLUDE_DIRS ${SPIKE_INSTALL_DIR}/include CACHE STRING "Spike include directories" FORCE)

