#ifndef KANGARU5_DETAIL_CONCEPTS_HPP
#define KANGARU5_DETAIL_CONCEPTS_HPP
// IWYU pragma: private, include <kangaru/kangaru.hpp>

#include "utility.hpp"

#ifndef KANGARU5_MODULES
#include <concepts>
#include <type_traits>
#endif

#include "define.hpp"

namespace kangaru::detail::concepts_private {
	template<typename Type, typename... Pack>
	consteval auto count_type_in_pack() -> std::size_t {
		return ((std::same_as<Type, Pack> ? std::size_t{1} : std::size_t{0}) + ... + std::size_t{0});
	}
}

KANGARU5_EXPORT namespace kangaru {
	template<typename T, typename U>
	concept different_from = not std::same_as<T, U>;
	
	template<typename Forwarded, typename T>
	concept forwarded = std::same_as<T, std::remove_cvref_t<Forwarded>>;
	
	template<typename T>
	concept object = std::is_object_v<T>;
	
	template<typename T>
	concept forwarded_object = object<std::remove_reference_t<T>>;
	
	template<typename T>
	concept unqualified_object = object<T> and not std::is_const_v<T> and not std::is_volatile_v<T>;
	
	template<typename T>
	concept reference = not object<T> and not unqualified_object<T> and std::is_reference_v<T>;
	
	template<typename T>
	concept lvalue_reference = reference<T> and std::is_lvalue_reference_v<T>;
	
	template<typename T>
	concept rvalue_reference = reference<T> and std::is_rvalue_reference_v<T>;
	
	template<typename T>
	concept movable_object = unqualified_object<T> and std::move_constructible<T>;
	
	template<typename T>
	concept forwarded_movable_object = movable_object<std::remove_cvref_t<T>>;
	
	template<typename T>
	concept copiable_object =
		    movable_object<T>
		and std::copy_constructible<T>;
	
	template<typename T>
	concept forwarded_copiable_object = copiable_object<std::remove_cvref_t<T>>;
	
	template<typename T>
	concept function_object = movable_object<T>;
	
	template<typename T>
	concept forwarded_function =
		   function_object<std::remove_cvref_t<T>>
		or std::is_function_v<std::remove_cvref_t<T>>;
	
	template<typename T, typename Self>
	concept not_self = unqualified_object<Self> and different_from<std::decay_t<T>, Self>;
	
	template<typename T>
	concept pointer = object<T> and std::is_pointer_v<T>;
	
	template<typename T>
	concept pointer_to_member = std::is_member_pointer_v<T>;
	
	template<typename T>
	concept pointer_to_member_function = pointer_to_member<T> and std::is_member_function_pointer_v<T>;
	
	template<typename T>
	concept pointer_to_data_member = pointer_to_member<T> and std::is_member_object_pointer_v<T>;
	
	template<typename T>
	concept type_predicate = function_object<T> and std::default_initializable<T> and not pointer<T>;
	
	template<typename T>
	concept weak_injectable =
		    not std::is_array_v<T>
		and not std::is_abstract_v<T>
		and different_from<void, T>
		and (unqualified_object<T> or reference<T>);
	
	template<typename From, typename To>
	concept user_defined_convertible_to =
		    std::is_class_v<std::remove_cvref_t<From>>
		and requires(From&& from) {
			{ KANGARU5_FWD(from).operator To() };
		};
	
	// Matches more our usage of syntax for function calling
	template<typename F, typename... Args>
	concept callable = forwarded_function<F> and requires(F&& f) {
		KANGARU5_FWD(f)(detail::declval<Args>()...);
	};
	
	template<typename R, typename F, typename... Args>
	concept callable_returns =
		    callable<F, Args...>
		and requires(F&& f) {
			{ KANGARU5_FWD(f)(detail::declval<Args>()...) } -> std::same_as<R>;
		};
	
	template<typename F, typename T, typename... Args>
	concept callable_template_1t = forwarded_function<F> and requires(F&& f, Args&&... args) {
		KANGARU5_FWD(f).template operator()<T>(detail::declval<Args>()...);
	};
	
	template<typename R, typename F, typename T, typename...Args>
	concept callable_template_1t_returns =
		    callable_template_1t<F, T, Args...>
		and requires(F&& f) {
			{ KANGARU5_FWD(f).template operator()<T>(detail::declval<Args>()...) } -> std::same_as<R>;
		};
	
	template<typename F, typename... Args>
		requires(callable<F, Args...>)
	using call_result_t = decltype(std::declval<F>()(detail::declval<Args>()...));
	
	template<typename F, typename T, typename... Args>
		requires(callable_template_1t<F, T, Args...>)
	using call_result_template_1t_t = decltype(std::declval<F>().template operator()<T>(detail::declval<Args>()...));
	
	template<typename T, typename U>
	concept allows_construction_of = std::constructible_from<U, T&&>;
	
	template<typename From, typename To>
	concept explicitly_castable_to = requires(From&& from) {
		static_cast<To>(KANGARU5_FWD(from));
	};
	
	template<typename From, typename To>
	concept conversion_materializes_temporary =
		    not (std::is_lvalue_reference_v<To> and not std::is_const_v<std::remove_reference_t<To>>)
		and not object<To>
		and std::convertible_to<From, To>
		and not user_defined_convertible_to<From, To>
		and not std::derived_from<std::remove_cvref_t<From>, std::remove_cvref_t<To>>
		and (
			   not reference<From>
			or not std::same_as<std::remove_cvref_t<To>, std::remove_cvref_t<From>>
		);
	
	template<typename From, typename To>
	concept safe_convertible_to =
		    std::convertible_to<From, To>
		and not conversion_materializes_temporary<From, To>;
	
	template<typename... Pack>
	concept pack_distinct = (... and (detail::concepts_private::count_type_in_pack<Pack, Pack...>() == 1));
}

#include "undef.hpp"

#endif // KANGARU5_DETAIL_CONCEPTS_HPP
