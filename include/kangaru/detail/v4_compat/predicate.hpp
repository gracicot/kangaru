#ifndef KANGARU5_DETAIL_COMPATIBILITY_V4_PREDICATE_HPP
#define KANGARU5_DETAIL_COMPATIBILITY_V4_PREDICATE_HPP

#include "type_id.hpp"
#include "polymorphic.hpp"

#include "../define.hpp"

KANGARU5_EXPORT namespace kangaru::v4_compat::kgr {
	struct all {
		constexpr inline bool operator()(type_id_t) const noexcept {
			return true;
		}
	};
	
	template<injectable... Services>
	struct except {
		constexpr bool operator()(type_id_t id) const noexcept {
			return !(... or (id == type_id<polymorphic_service_adapter<Services>>()));
		}
	};
	
	template<injectable... Services>
	struct only {
		constexpr bool operator()(type_id_t id) const noexcept {
			return (... or (id == type_id<polymorphic_service_adapter<Services>>()));
		}
	};
}

#include "../undef.hpp"

#endif // KANGARU5_DETAIL_COMPATIBILITY_V4_PREDICATE_HPP
