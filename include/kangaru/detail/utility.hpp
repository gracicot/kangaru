#ifndef KANGARU5_DETAIL_UTILITY_HPP
#define KANGARU5_DETAIL_UTILITY_HPP
// IWYU pragma: private, include <kangaru/kangaru.hpp>

#ifndef KANGARU5_MODULES
#include <type_traits>
#include <utility>
#include <tuple>
#endif

#include "define.hpp"

namespace kangaru::detail {
	namespace utility_private {
		template<typename>
		struct make_sequence_tuple_impl;
		
		template<std::size_t... S>
		struct make_sequence_tuple_impl<std::index_sequence<S...>> {
			using type = std::tuple<std::integral_constant<std::size_t, S>...>;
		};
	}
	
	template<typename T, typename U> [[nodiscard]]
	constexpr auto forward_like(U&& x) noexcept -> auto&& {
		constexpr bool is_const = std::is_const_v<std::remove_reference_t<T>>;
		if constexpr (std::is_lvalue_reference_v<T&&>) {
			if constexpr (is_const) {
				return std::as_const(x);
			} else {
				return static_cast<U&>(x);
			}
		} else {
			if constexpr (is_const) {
				return std::move(std::as_const(x));
			} else {
				return std::move(x);
			}
		}
	}
	
	[[noreturn]]
	void unimplemented_noreturn();
	
	template<typename T>
	auto declval() -> T {
		KANGARU5_NO_ADL(unimplemented_noreturn)();
	}
	
	template<typename T>
	auto decay_copy(T&& v) -> std::decay_t<T> {
		return KANGARU5_FWD(v);
	}
	
	template<typename T> requires std::is_function_v<T>
	using function_pointer_t = T*;
	
	template<typename T, typename U>
	using forward_like_t = decltype(::kangaru::detail::forward_like<T>(std::declval<U&>()));
	
	template<typename T, std::size_t>
	using expand = T;
	
	template<std::size_t Size>
	using make_sequence_tuple = typename utility_private::make_sequence_tuple_impl<std::make_index_sequence<Size>>::type;
	
	template<typename... Ts>
	using sequence_tuple_for = typename utility_private::make_sequence_tuple_impl<std::index_sequence_for<Ts...>>::type;
	
	template<typename Tuple>
	using sequence_tuple_for_tuple = typename utility_private::make_sequence_tuple_impl<std::make_index_sequence<std::tuple_size_v<Tuple>>>::type;
	
	template<template<typename...> typename, typename>
	inline constexpr auto is_specialisation_of_v = false;
	
	template<template<typename...> typename Primary, typename... Args>
	inline constexpr auto is_specialisation_of_v<Primary, Primary<Args...>> = true;
	
	template<typename T>
	using type_identity = T;
	
	template<typename TType, typename... Ts>
	using ttype_t = typename TType::template ttype<Ts...>::type;
	
	template<typename>
	inline constexpr auto sequence_size = 0;
	
	template<std::size_t... S>
	inline constexpr auto sequence_size<std::index_sequence<S...>> = sizeof...(S);

	// Faster conditional implementation
	template<bool b>
	struct conditional;

	template<>
	struct conditional<true> {
		template<typename A, typename>
		using type = A;
	};

	template<>
	struct conditional<false> {
		template<typename, typename B>
		using type = B;
	};
	
	template<bool condition, typename A, typename B>
	using conditional_t = typename conditional<condition>::template type<A, B>;
}


#include "undef.hpp"

#endif // KANGARU5_DETAIL_UTILITY_HPP
