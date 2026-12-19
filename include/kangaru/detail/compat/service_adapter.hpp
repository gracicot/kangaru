#ifndef KANGARU5_DETAIL_COMPAT_SERVICE_ADAPTER_HPP
#define KANGARU5_DETAIL_COMPAT_SERVICE_ADAPTER_HPP

#include "construct_function.hpp"
#include "exceptions.hpp"
#include "utility.hpp"
#include "single.hpp"
#include "concepts.hpp"

#ifndef KANGARU5_MODULES
#include "../concepts.hpp"
#include "../polymorphic_source.hpp"
	
#include <type_traits>
#endif

#include "../define.hpp"

namespace kangaru::compat::detail {
	template<service_definition>
	struct parent_types_or_empty {
		using type = kangaru::override_type_list<>;
	};
	
	template<service_definition Service>
		requires(requires{ typename Service::parent_types; })
	struct parent_types_or_empty<Service> {
		using type = typename Service::parent_types;
	};
	
	template<service_definition T>
	using parent_types_or_empty_t = typename parent_types_or_empty<T>::type;
}

KANGARU5_EXPORT namespace kangaru::compat {
	struct autocall_second_step;
	
	template<service_definition Service>
	struct service_adapter {
		template<typename... Args>
			requires(
				    not std::derived_from<Service, kgr::abstract>
				and (... and not_self<Args, service_adapter>)
				and detail::constructible_with_construct_result<Service, detail::construct_result_t<Service, Args&&...>>
			)
		explicit(sizeof...(Args) == 1) constexpr service_adapter(Args&&... args) : service(detail::service_constructor<Service>(KANGARU5_FWD(args)...)) {}
		
		template<typename... Args>
			requires(
				    not std::derived_from<Service, kgr::abstract>
				and (... and not_self<Args, service_adapter>)
				and detail::constructible_via_emplace_only<Service, detail::construct_result_t<Service, Args&&...>>
			)
		explicit(sizeof...(Args) == 1) constexpr service_adapter(Args&&... args) : service() {
			detail::service_constructor_emplace(service, KANGARU5_FWD(args)...);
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
		
		// autocall attribute defined in autocall.hpp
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

namespace kangaru::compat::detail {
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
	template<compat::service_definition Service>
		requires(
			    requires{ typename Service::parent_types; }
			and requires{ typename compat::detail::override_wrap_service_t<typename Service::parent_types, compat::service_adapter>; }
		)
	struct overrides_in_cache<compat::service_adapter<Service>> {
		using type = typename compat::detail::override_wrap_service_t<typename Service::parent_types, compat::service_adapter>;
	};
}

#include "../undef.hpp"

#endif // KANGARU5_DETAIL_COMPAT_SERVICE_ADAPTER_HPP
