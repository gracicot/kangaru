set(VCPKG_TARGET_ARCHITECTURE arm64)
set(VCPKG_CRT_LINKAGE dynamic)
set(VCPKG_LIBRARY_LINKAGE static)

set(VCPKG_CMAKE_SYSTEM_NAME Linux)
set(X_VCPKG_RPATH_KEEP_SYSTEM_PATHS ON)

set(VCPKG_C_DEBUG  "${VCPKG_C_DEBUG} -fno-omit-frame-pointer")
set(VCPKG_CXX_DEBUG "${VCPKG_CXX_DEBUG} -fno-omit-frame-pointer")

set(VCPKG_C_FLAGS_DEBUG "${VCPKG_C_FLAGS_DEBUG} -fsanitize=address,undefined")
set(VCPKG_CXX_FLAGS_DEBUG "${VCPKG_CXX_FLAGS_DEBUG} -fsanitize=address,undefined")
set(VCPKG_LINKER_FLAGS_DEBUG "${VCPKG_LINKER_FLAGS_DEBUG} -fsanitize=address,undefined")
