#ifndef KANGARU5_DETAIL_COMPATIBILITY_V4_DEFINITION_HPP
#define KANGARU5_DETAIL_COMPATIBILITY_V4_DEFINITION_HPP

#include "concepts.hpp"

#ifndef KANGARU5_MODULES
#include "../attributes.hpp"
#endif

#include "../define.hpp"

KANGARU5_EXPORT namespace kangaru::v4_compat::kgr {
	// TODO: Place this one in the right header
	struct in_place_t {} constexpr inline in_place{};
	
	struct single {
		single() = default;
		single(single const&) = delete;
		single(single&&) = default;
		auto operator=(single const&) -> single& = delete;
		auto operator=(single&&) -> single& = default;
	};
	
	struct polymorphic {};
	struct final {};
	struct supplied {};
	struct abstract : polymorphic, single {};
	
	template<typename T>
	struct defaults_to {
		using default_service = T;
	};
	
	template<typename... Types>
	struct overrides : polymorphic {
		using parent_types = kangaru::override_type_list<Types...>;
	};
}

// TODO: Private details
namespace kangaru::v4_compat::detail {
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
	
	template<service_definition Service>
	struct default_or_service {
		using type = Service;
	};
	
	template<service_definition Service>
		requires(requires{ typename Service::default_service; })
	struct default_or_service<Service> {
		using type = typename Service::default_service;
	};
	
	template<service_definition Service>
	using default_or_service_t = typename default_or_service<Service>::type;
}

#include "../undef.hpp"

#endif // KANGARU5_DETAIL_COMPATIBILITY_V4_DEFINITION_HPP
