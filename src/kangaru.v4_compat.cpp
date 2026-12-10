module;

#include <array>
#include <exception>
#include <type_traits>
#include <cstddef>
#include <cstdlib>
#include <memory>
#include <limits>
#include <concepts>
#include <utility>
#include <any>
#include <unordered_map>
#include <iterator>
#include <string_view>
#include <vector>
#include <span>
#include <new>
#include <cstdint>
#include <functional>
#include <compare>
#include <initializer_list>
#include <algorithm>
#include <tuple>
#include <typeindex>
#include <version>

// TODO: Remove uses of detail
#include <kangaru/detail/utility.hpp>

export module kangaru.v4_compat;

import kangaru;

#define KANGARU5_MODULES

extern "C++" {
	#include "kangaru/v4_compat.hpp"
}
