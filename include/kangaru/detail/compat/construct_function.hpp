#ifndef KANGARU5_DETAIL_COMPAT_CONSTRUCT_FUNCTION_HPP
#define KANGARU5_DETAIL_COMPAT_CONSTRUCT_FUNCTION_HPP

#include "single.hpp"

#ifndef KANGARU5_MODULES
#include "../deducer.hpp"
#include "../concepts.hpp"

#include <concepts>
#include <tuple>
#endif

#include "../define.hpp"

KANGARU5_EXPORT namespace kangaru::compat::kgr {
	struct in_place_t {} constexpr inline in_place{};
}

namespace kangaru::compat::detail {
	template<typename T, typename... Args>
	concept service_construct_callable = requires(Args&&... args) {
		{ T::construct(KANGARU5_FWD(args)...) } -> different_from<void>;
	};
	
	template<typename T, typename... Args>
	concept default_constructible_emplaceable =
		    std::default_initializable<T>
		and requires(T& service, Args&&... args) {
			{ service.emplace(KANGARU5_FWD(args)...) } -> std::same_as<void>;
		};
	
	template<typename T, typename... Args>
	using construct_result_t = decltype(T::construct(std::declval<Args>()...));
	
	template<typename T, typename ConstructResult>
	inline constexpr auto constructible_via_emplace_only = false;
	
	template<typename T, typename... Args>
	inline constexpr auto constructible_via_emplace_only<T, std::tuple<Args...>> =
		    (... and (not deducer<std::remove_cvref_t<Args>>))
		and not std::constructible_from<T, kgr::in_place_t, Args&&...>
		and default_constructible_emplaceable<T, Args&&...>;
	
	template<typename T, typename ConstructResult>
	inline constexpr auto constructible_with_construct_result = false;
	
	template<typename T, typename... Args>
	inline constexpr auto constructible_with_construct_result<T, std::tuple<Args...>> =
		    (... and (not deducer<std::remove_cvref_t<Args>>))
		and std::constructible_from<T, kgr::in_place_t, Args&&...>;
	
	template<unqualified_object T, typename... Args>
		requires(constructible_with_construct_result<T, construct_result_t<T, Args&&...>>)
	constexpr auto service_constructor(Args&&... args) -> T {
		auto injected = T::construct(KANGARU5_FWD(args)...);
		
		return std::apply([]<typename... A>(A&&... a) -> T {
			return T(kgr::in_place, KANGARU5_FWD(a)...);
		}, std::move(injected));
	}
	
	template<unqualified_object T, typename... Args>
		requires(constructible_via_emplace_only<T, construct_result_t<T, Args&&...>>)
	constexpr auto service_constructor_emplace(T& service, Args&&... args) -> void {
		auto injected = T::construct(KANGARU5_FWD(args)...);
		
		std::apply([&service]<typename... A>(A&&... a) -> void {
			service.emplace(KANGARU5_FWD(a)...);
		}, std::move(injected));
	}
}

#include "../undef.hpp"

#endif // KANGARU5_DETAIL_COMPAT_CONSTRUCT_FUNCTION_HPP
