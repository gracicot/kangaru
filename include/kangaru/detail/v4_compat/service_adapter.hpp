#ifndef KANGARU5_DETAIL_COMPATIBILITY_V4_SERVICE_ADAPTER_HPP
#define KANGARU5_DETAIL_COMPATIBILITY_V4_SERVICE_ADAPTER_HPP

#include "construct_function.hpp"
#include "exceptions.hpp"
#include "utility.hpp"
#include "single.hpp"

#ifndef KANGARU5_MODULES
#include "../concepts.hpp"
#include "../polymorphic_source.hpp"
	
#include <type_traits>
#endif

#include "../define.hpp"

KANGARU5_EXPORT namespace kangaru::v4_compat {
	struct autocall_second_step;
	
	template<typename Service>
	struct service_adapter {
		template<typename... Args>
			requires(
				    not std::derived_from<Service, kgr::abstract>
				and (... and not_self<Args, service_adapter>)
				and detail::constructible_with_construct_result<Service, detail::construct_result_t<Service, Args&&...>>
			)
		explicit(sizeof...(Args) == 1) constexpr service_adapter(Args&&... args) : service(detail::v4_constructor<Service>(KANGARU5_FWD(args)...)) {}
		
		template<typename... Args>
			requires(
				    not std::derived_from<Service, kgr::abstract>
				and (... and not_self<Args, service_adapter>)
				and detail::constructible_via_emplace_only<Service, detail::construct_result_t<Service, Args&&...>>
			)
		explicit(sizeof...(Args) == 1) constexpr service_adapter(Args&&... args) : service() {
			detail::v4_constructor_emplace(service, KANGARU5_FWD(args)...);
		}
		
		template<injectable T, forwarded<service_adapter> Self>
		constexpr KANGARU5_PROVIDE_FUNCTION_FRIEND auto provide(KANGARU5_PROVIDE_FUNCTION_THIS Self&& source) -> decltype(KANGARU5_FWD(source).service.forward()) {
			if constexpr (std::derived_from<Service, kgr::abstract>) {
				throw kgr::abstract_not_found{};
			} else {
				return KANGARU5_FWD(source).service.forward();
			}
		}
		
		Service service;
		
		template<service_definition S>
		friend auto attribute(allow_empty_injection<service_adapter<S>>) -> std::true_type;
		
		template<service_definition S>
		friend auto attribute(allow_runtime_caching<service_adapter<S>>) ->
			std::bool_constant<std::derived_from<S, kgr::single>>;
		
		template<service_definition S>
		friend auto attribute(assume_runtime_cached<service_adapter<S>>) ->
			std::bool_constant<std::derived_from<S, kgr::abstract> or std::derived_from<S, kgr::supplied>>;
		
		template<service_definition S>
		friend auto attribute(overrides_in_cache<service_adapter<S>>) -> detail::parent_types_or_empty_t<S>;
		
		// TODO: Move to autocall.hpp
		template<service_definition S>
			requires(service_definition_has_autocall<S>)
		friend auto attribute(second_step_init<service_adapter<S>>) -> autocall_second_step;
	};
	
	template<source Source>
	struct with_service_adapter {
		template<injectable T, forwarded<with_service_adapter> Self>
			requires(service_definition<std::remove_cvref_t<T>> and wrapping_source_of<Self, T>)
		constexpr KANGARU5_PROVIDE_FUNCTION_FRIEND auto provide(KANGARU5_PROVIDE_FUNCTION_THIS Self&& source) -> T {
			if constexpr (reference<T>) {
				return kangaru::provide<detail::forward_like_t<T, service_adapter<std::remove_cvref_t<T>>>>(KANGARU5_FWD(source).source).service;
			} else {
				return kangaru::provide<service_adapter<T>>(KANGARU5_FWD(source).source).service;
			}
		}
		
		Source source;
	};
	
	namespace kgr {
		template<typename T>
		using service_type = decltype(std::declval<T>().forward());
	}
}

namespace kangaru::v4_compat::detail {
	template<typename T>
	struct service_adapter_type {};
	
	template<typename T>
	struct service_adapter_type<service_adapter<T>> {
		using type = T;
	};
	
	template<typename T>
	using service_adapter_type_t = typename service_adapter_type<T>::type;
}

KANGARU5_EXPORT namespace kangaru {
	template<v4_compat::service_definition Service>
		requires(
			    requires{ typename Service::parent_types; }
			and requires{ typename v4_compat::detail::override_wrap_service_t<typename Service::parent_types, v4_compat::service_adapter>; }
		)
	struct overrides_in_cache<v4_compat::service_adapter<Service>> {
		using type = typename v4_compat::detail::override_wrap_service_t<typename Service::parent_types, v4_compat::service_adapter>;
	};
}

#include "../undef.hpp"

#endif // KANGARU5_DETAIL_COMPATIBILITY_V4_SERVICE_ADAPTER_HPP
