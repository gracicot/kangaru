add_library(kangaru-example INTERFACE)

target_compile_options(kangaru-example INTERFACE
	$<$<OR:$<CXX_COMPILER_ID:Clang>,$<CXX_COMPILER_ID:AppleClang>>:-Werror -Wall -Wextra -Wno-unused-parameter -Wno-unused-private-field -Wno-unused-variable>
	$<$<CXX_COMPILER_ID:GNU>:-Werror -Wall -Wextra -Wno-missing-field-initializers -Wno-unused-variable -Wno-unused-parameter -Wno-unused-but-set-variable -Wno-comment>
	$<$<AND:$<CXX_COMPILER_ID:GNU>,$<VERSION_LESS:$<CXX_COMPILER_VERSION>,14>>:-Wno-missing-field-initializers>
	$<$<CXX_COMPILER_ID:MSVC>:/wd4464 /wd4702 /wd4100 /wd4458 /wd4457 /wd4456 /w14165 /w44242 /w44254 /w44263 /w34265 /w34287 /w44296 /w44365 /w44388 /w14545 /w14546 /w14547 /w14549 /w14555 /w34619 /w34640 /w24826 /w14905 /w14906 /w14928 /w45038 /W4>
)

target_link_libraries(kangaru-example INTERFACE kangaru::kangaru)

add_subdirectory(abstract_factory)
add_subdirectory(cars)
add_subdirectory(example1)
add_subdirectory(example2)
add_subdirectory(example3)
add_subdirectory(example4)
add_subdirectory(example5)
add_subdirectory(example6)
add_subdirectory(example7)
add_subdirectory(example8)
add_subdirectory(example9)
add_subdirectory(readme_example)
add_subdirectory(wandbox_example)
