#pragma once

#include <kangaru/kangaru.hpp>
#include <kangaru/v4_compat.hpp>

namespace kangaru::v4_compat::kgr::detail {
	template<typename F, typename... Args>
	struct is_callable {
		static constexpr auto value = kangaru::callable<F, Args...>;
	};
	
	template<typename Service, typename... Args>
	struct is_service_valid {
		static constexpr auto value = requires(kgr::container& container, Args&&... args) {
			{ container.service<Service>(std::forward<Args>(args)...) } -> std::same_as<service_type<Service>>;
		};
	};
	
	template<typename Service, typename... Args>
	struct is_construction_valid {
		static constexpr auto value = requires(kgr::container& container, Args&&... args) {
			{ container.replace<Service>(std::forward<Args>(args)...) };
		};
	};
	
	template<typename Service, typename... Args>
	struct is_emplace_valid {
		static constexpr auto value = requires(kgr::container& container, Args&&... args) {
			{ container.emplace<Service>(std::forward<Args>(args)...) } -> std::same_as<bool>;
		};
	};
	
	template<typename Service>
	struct is_single {
		static constexpr auto value = std::derived_from<Service, single>;
	};
	
	template<typename Service>
	struct is_service {
		static constexpr auto value = kangaru::v4_compat::service_definition<Service>;
	};
	
	template<typename Service>
	struct is_supplied_service {
		static constexpr auto value = std::derived_from<Service, supplied>;
	};
	
	template<typename Service, typename F>
	struct is_valid_autocall_function {
		static constexpr auto value = kangaru::v4_compat::detail::autocall_entry_callable<kgr::container&, Service, F>;
	};
	
	template<typename Map, typename Service>
	struct is_complete_map {
		static constexpr auto value = requires{ typename kgr::mapped_service_t<Service, Map>; };
	};
}
