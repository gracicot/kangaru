include("$ENV{VCPKG_ROOT}/triplets/arm64-linux.cmake")

set(VCPKG_C_DEBUG  "${VCPKG_C_DEBUG} -fno-omit-frame-pointer")
set(VCPKG_CXX_DEBUG "${VCPKG_CXX_DEBUG} -fno-omit-frame-pointer")

set(VCPKG_C_FLAGS_DEBUG "${VCPKG_C_FLAGS_DEBUG} -fsanitize=address,undefined")
set(VCPKG_CXX_FLAGS_DEBUG "${VCPKG_CXX_FLAGS_DEBUG} -fsanitize=address,undefined")
set(VCPKG_LINKER_FLAGS_DEBUG "${VCPKG_LINKER_FLAGS_DEBUG} -fsanitize=address,undefined")
