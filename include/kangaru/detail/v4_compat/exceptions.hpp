#ifndef KANGARU5_DETAIL_COMPATIBILITY_V4_EXCEPTIONS_HPP
#define KANGARU5_DETAIL_COMPATIBILITY_V4_EXCEPTIONS_HPP

#ifndef KANGARU5_MODULES
#include "../exceptions.hpp"
#endif

#include "../define.hpp"

KANGARU5_EXPORT namespace kangaru::v4_compat::kgr {
	struct service_not_found : exception {};
	
	struct supplied_not_found : service_not_found {
		inline char const* what() const noexcept override {
			return "No instance found for the requested supplied service";
		}
	};
	
	struct abstract_not_found : service_not_found {
		inline char const* what() const noexcept override {
			return "No instance found for the requested abstract service";
		}
	};
}

#include "../undef.hpp"

#endif // KANGARU5_DETAIL_COMPATIBILITY_V4_EXCEPTIONS_HPP
