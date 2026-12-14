#ifndef KANGARU5_DETAIL_COMPATIBILITY_V4_AUTOCALL_HPP
#define KANGARU5_DETAIL_COMPATIBILITY_V4_AUTOCALL_HPP

#include "service_map.hpp"
#include "injector.hpp"
#include "service_adapter.hpp"
#include "container.hpp"

#ifndef KANGARU5_MODULES
#include "../concepts.hpp"
#endif

#include "../define.hpp"

namespace kangaru::v4_compat {
	template<typename Service>
	concept service_definition_has_autocall = requires{
		typename Service::autocall_functions;
		typename Service::map;
	};
}

namespace kangaru::v4_compat::detail {
	template<map_list Map, typename... Functions>
	struct autocall_base {
		using autocall_functions = std::tuple<Functions...>;
		using map = Map;
	};
}

KANGARU5_EXPORT namespace kangaru::v4_compat::kgr {
	template<typename T, std::decay_t<T> t>
	using method = std::integral_constant<std::decay_t<T>, t>;
	
	template<typename M, typename... Ps>
	struct invoke : M {};
	
	template<typename... Functions>
	struct autocall : detail::autocall_base<map<>, Functions...> {};
	
	template<typename... Maps, typename... Functions>
	struct autocall<map<Maps...>, Functions...> : detail::autocall_base<map<Maps...>, Functions...> {};
}

namespace kangaru::v4_compat::detail {
	template<typename Service, typename F, typename... Args>
	concept service_call_callable = service_definition<Service> and requires(Service& service, F&& function, Args&&... args) {
		{ service.call(KANGARU5_FWD(function), KANGARU5_FWD(args)...) };
	};
	
	template<service_definition Service, typename F>
	struct service_call_function {
		Service& service;
		template<typename... Args>
			requires(service_call_callable<Service, typename F::value_type, Args&&...>)
		constexpr auto operator()(Args&&... args) const -> decltype(service.call(F::value, KANGARU5_FWD(args)...)) {
			return service.call(F::value, KANGARU5_FWD(args)...);
		}
	};
	
	template<typename Source, typename Service, typename Function>
	concept autocall_function_invocable =
		    service_definition<Service>
		and forwarded_source<Source>
		and not pointer_to_data_member<typename Function::value_type>
		and callable<
			detail::call_result_t<make_service_injector_function, make_source_from_mapped_container_or_fwd_ref_result_t<typename Service::map, Source&&>>,
			service_call_function<Service, Function>
		>;
	
	template<typename Source, typename Service, typename Function, typename... Services>
	concept autocall_invoke_invocable =
		    service_definition<Service>
		and forwarded_source<Source>
		and std::same_as<kgr::container&, Source>
		and not pointer_to_data_member<typename Function::value_type>
		and (... and service_definition<Services>)
		and requires(Source&& container, service_call_function<Service, Function> function) {
			{ container.template invoke<Services...>(function) };
		};
	
	template<typename Source, typename Service, typename Function>
	inline constexpr auto autocall_entry_callable = autocall_function_invocable<Source, Service, Function>;
	
	template<typename Source, typename Service, typename Function, typename... Services>
	inline constexpr auto autocall_entry_callable<Source, Service, kgr::invoke<Function, Services...>> =
		autocall_invoke_invocable<Source, Service, Function, Services...>;
	
	template<typename Source, typename Service, typename Functions>
	inline constexpr auto autocall_entries_callable = false;
	
	template<typename Source, typename Service, typename... Functions>
	inline constexpr auto autocall_entries_callable<Source, Service, std::tuple<Functions...>> =
		(... and autocall_entry_callable<Source, Service, Functions>);
}

KANGARU5_EXPORT namespace kangaru::v4_compat {
	struct autocall_second_step {
		template<injectable T, forwarded_source Source, service_definition Service = decltype(std::declval<T>().service)>
			requires(
				    service_definition_has_autocall<Service>
				and detail::autocall_entries_callable<Source, Service, typename Service::autocall_functions>
			)
		constexpr auto operator()(service_adapter<Service>& object, Source&& source) const -> void {
			std::apply([&](auto... functions) {
				(autocall_one(functions, KANGARU5_FWD(source), object.service), ...);
			}, typename Service::autocall_functions{});
		}
		
	private:
		template<forwarded_source Source, service_definition Service, typename F>
		static constexpr auto autocall_one(F, Source&& source, Service& service) -> void {
			KANGARU5_NO_ADL(make_service_injector)(KANGARU5_NO_ADL(make_source_from_mapped_container_or_fwd_ref<typename Service::map>)(KANGARU5_FWD(source)))(
				detail::service_call_function<Service, F>{service}
			);
		}
		
		template<forwarded_source Source, service_definition Service, typename F, service_definition... Services>
			requires(std::same_as<kgr::container&, Source&&>)
		static constexpr auto autocall_one(kgr::invoke<F, Services...>, Source&& container, Service& service) -> void {
			container.template invoke<Services...>(detail::service_call_function<Service, F>{service});
		}
	};
}

KANGARU5_EXPORT namespace kangaru {
	template<v4_compat::service_definition Service>
		requires(v4_compat::service_definition_has_autocall<Service>)
	struct second_step_init<v4_compat::service_adapter<Service>> {
		using type = v4_compat::autocall_second_step;
	};
}

#include "../undef.hpp"

#endif // KANGARU5_DETAIL_COMPATIBILITY_V4_AUTOCALL_HPP
