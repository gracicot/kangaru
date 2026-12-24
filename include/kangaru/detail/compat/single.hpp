#ifndef KANGARU5_DETAIL_COMPAT_DEFINITION_HPP
#define KANGARU5_DETAIL_COMPAT_DEFINITION_HPP

#include "concepts.hpp"

#ifndef KANGARU5_MODULES
#include "../attributes.hpp"
#endif

#include "../define.hpp"

KANGARU5_EXPORT namespace kangaru::compat::kgr {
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

#include "../undef.hpp"

#endif // KANGARU5_DETAIL_COMPAT_DEFINITION_HPP
