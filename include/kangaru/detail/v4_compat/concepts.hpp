#ifndef KANGARU5_DETAIL_COMPATIBILITY_V4_CONCEPTS_HPP
#define KANGARU5_DETAIL_COMPATIBILITY_V4_CONCEPTS_HPP

#ifndef KANGARU5_MODULES
#include "../concepts.hpp"

#include <type_traits>
#endif

#include "../define.hpp"

KANGARU5_EXPORT namespace kangaru::v4_compat {
	template<typename T>
	concept service_definition = object<T> and not std::is_polymorphic_v<T> and requires(T source) {
		{ source.forward() } -> different_from<void>;
	};
}

#include "../undef.hpp"

#endif // KANGARU5_DETAIL_COMPATIBILITY_V4_CONCEPTS_HPP
