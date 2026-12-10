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

namespace kangaru::v4_compat::detail {
	// TODO: Remove
	template<source Source>
	struct with_v4_injection {
		Source source;
		
		template<injectable T, forwarded<with_v4_injection> Self>
			requires(std::derived_from<injected_construct_parameter_type_t<T>, kgr::single> and wrapping_source_of<Self, polymorphic_service_adapter<injected_construct_parameter_type_t<T>>>)
		constexpr KANGARU5_PROVIDE_FUNCTION_FRIEND auto provide(KANGARU5_PROVIDE_FUNCTION_THIS Self&& source) -> T {
			return T(
				kangaru::provide<kgr::service_type<injected_construct_parameter_type_t<T>>>(
					kangaru::provide<polymorphic_service_adapter<injected_construct_parameter_type_t<T>>>(KANGARU5_FWD(source).source)
				)
			);
		}
		
		template<injectable T, forwarded<with_v4_injection> Self>
			requires(not std::derived_from<injected_construct_parameter_type_t<T>, kgr::single> and wrapping_source_of<Self, service_adapter<injected_construct_parameter_type_t<T>>>)
		constexpr KANGARU5_PROVIDE_FUNCTION_FRIEND auto provide(KANGARU5_PROVIDE_FUNCTION_THIS Self&& source) -> T {
			return T(
				kangaru::provide<service_adapter<injected_construct_parameter_type_t<T>>>(KANGARU5_FWD(source).source)
			);
		}
		
		template<injectable T, forwarded<with_v4_injection> Self>
			requires(not requires{ typename injected_construct_parameter_type_t<T>; } and wrapping_source_of<Self, T>)
		constexpr KANGARU5_PROVIDE_FUNCTION_FRIEND auto provide(KANGARU5_PROVIDE_FUNCTION_THIS Self&& source) -> T {
			return kangaru::provide<T>(KANGARU5_FWD(source).source);
		}
	};
}

#include "../undef.hpp"

#endif // KANGARU5_DETAIL_COMPATIBILITY_V4_CONSTRUCT_INJECTION_HPP
