#ifndef KANGARU5_DETAIL_COMPAT_UTILITY_HPP
#define KANGARU5_DETAIL_COMPAT_UTILITY_HPP

#ifndef KANGARU5_MODULES
#include "../utility.hpp"
#include "../attributes.hpp"
#endif

#include "../define.hpp"

// Will likely stay a header until CMake fixes private modules:
// https://gitlab.kitware.com/cmake/cmake/-/work_items/27544
// TODO: Remove when upgrading to CMake 4.6.0
namespace kangaru::compat::detail {
	using kangaru::detail::call_result_t;
	using kangaru::detail::expand;
	using kangaru::detail::forward_like_t;
	using kangaru::detail::conditional_t;
	using kangaru::detail::is_specialisation_of_v;
	using kangaru::detail::unimplemented_noreturn;
}

namespace kangaru::compat::detail {
	template<typename T, template<typename> typename Wrapper>
	struct override_wrap_service {
		using type = kangaru::override_type_list<>;
	};
	
	template<typename... Parents, template<typename> typename Wrapper>
	struct override_wrap_service<kangaru::override_type_list<Parents...>, Wrapper> {
		using type = kangaru::override_type_list<Wrapper<Parents>...>;
	};
	
	template<typename OverrideTuple, template<typename> typename Wrapper>
	using override_wrap_service_t = typename override_wrap_service<OverrideTuple, Wrapper>::type;
}

#include "../undef.hpp"

#endif // KANGARU5_DETAIL_COMPAT_UTILITY_HPP
