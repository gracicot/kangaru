#ifndef KANGARU5_DETAIL_COMPATIBILITY_V4_TYPE_ID_HPP
#define KANGARU5_DETAIL_COMPATIBILITY_V4_TYPE_ID_HPP

#ifndef KANGARU5_MODULES
#include "../type_id.hpp"
#endif

#include "../define.hpp"

KANGARU5_EXPORT namespace kangaru::v4_compat::kgr {
	using type_id_t = kangaru::type_id;
	
	template<typename T>
	constexpr auto type_id() -> kangaru::type_id {
		return type_id_for<T>();
	}
}

#include "../undef.hpp"

#endif // KANGARU5_DETAIL_COMPATIBILITY_V4_TYPE_ID_HPP
