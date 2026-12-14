#ifndef KANGARU5_DETAIL_COMPATIBILITY_V4_CONSTRUCT_INJECTION_HPP
#define KANGARU5_DETAIL_COMPATIBILITY_V4_CONSTRUCT_INJECTION_HPP

#include "service_adapter.hpp"
#include "polymorphic.hpp"
#include "utility.hpp"

#ifndef KANGARU5_MODULES
#include <concepts>
#endif

#include "../define.hpp"

namespace kangaru::v4_compat::detail {
	template<typename T>
	using source_wrapper_for = detail::conditional_t<
		std::derived_from<T, kgr::single>,
		kgr::service_type<T>,
		service_adapter<T>
	>;
	
	template<typename T>
	using remove_rvalue_reference_t = detail::conditional_t<
		std::is_rvalue_reference_v<T>,
		std::remove_reference_t<T>,
		T
	>;
}

KANGARU5_EXPORT namespace kangaru::v4_compat {
	template<service_definition Service>
	struct injected_construct_parameter {
		detail::source_wrapper_for<Service> service;
		
		constexpr auto forward() -> kgr::service_type<Service> {
			if constexpr (std::derived_from<Service, kgr::single>) {
				return static_cast<kgr::service_type<Service>>(service);
			} else {
				return kangaru::provide<kgr::service_type<Service>>(service);
			}
		}
	};
}

KANGARU5_EXPORT namespace kangaru::v4_compat::kgr {
	template<service_definition Service>
	using inject_t = injected_construct_parameter<Service>;
	
	template<typename... Args>
	constexpr auto inject(Args&&... args) -> std::tuple<detail::remove_rvalue_reference_t<Args>...> {
		return std::tuple<detail::remove_rvalue_reference_t<Args>...>{
			KANGARU5_FWD(args)...
		};
	}
	
	template<typename... Ts>
	using inject_result = std::tuple<detail::remove_rvalue_reference_t<Ts>...>;
}

namespace kangaru::v4_compat::detail {
	template<typename T>
	struct injected_construct_parameter_type {};
	
	template<service_definition Service>
	struct injected_construct_parameter_type<kgr::inject_t<Service>> {
		using type = Service;
	};
	
	template<service_definition Service>
	using injected_construct_parameter_type_t = typename injected_construct_parameter_type<Service>::type;
}

#include "../undef.hpp"

#endif // KANGARU5_DETAIL_COMPATIBILITY_V4_CONSTRUCT_INJECTION_HPP
