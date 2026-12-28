#ifndef KANGARU5_DETAIL_IN_PLACE_HPP
#define KANGARU5_DETAIL_IN_PLACE_HPP
// IWYU pragma: private, include <kangaru/kangaru.hpp>

#include "concepts.hpp"
#include "utility.hpp"

#ifndef KANGARU5_MODULES
#include <type_traits>
#include <utility>
#include <tuple>
#endif

#include "define.hpp"

namespace kangaru::detail::in_place_private {
	template<unqualified_object T>
	struct function_returning_type {
		auto operator()() const -> T;
	};
}

KANGARU5_EXPORT namespace kangaru {
	template<callable F> requires(unqualified_object<call_result_t<F>>)
	struct in_place_construct {
		explicit constexpr in_place_construct(F function) : function(std::move(function)) {}
		
		constexpr operator call_result_t<F>() && {
			return std::move(function)();
		}
		
	private:
		F function;
	};
	
	template<typename T>
	concept in_place_constructible =
		    unqualified_object<T>
		and std::constructible_from<
			T,
			in_place_construct<detail::in_place_private::function_returning_type<T>>
		>;
	
	template<typename>
	struct in_place_construct_result {};
	
	template<callable F>
	struct in_place_construct_result<in_place_construct<F>> {
		using type = call_result_t<F>;
	};
	
	template<typename F>
	using in_place_construct_result_t = typename in_place_construct_result<F>::type;
	
	template<typename F>
	constexpr auto materialize_in_place(in_place_construct<F> in_place) -> call_result_t<F> {
		return std::move(in_place);
	}
}

#include "undef.hpp"

#endif // KANGARU5_DETAIL_IN_PLACE_HPP
