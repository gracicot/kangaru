#ifndef KANGARU5_DETAIL_COMPATIBILITY_V4_POLYMORPHIC_HPP
#define KANGARU5_DETAIL_COMPATIBILITY_V4_POLYMORPHIC_HPP

#include "utility.hpp"
#include "concepts.hpp"
#include "service_adapter.hpp"

#ifndef KANGARU5_MODULES
#include "../source.hpp"
#include "../polymorphic_source.hpp"
#include "../attributes.hpp"
#include "../source_wrappers.hpp"
#endif

#include "../define.hpp"

KANGARU5_EXPORT namespace kangaru::v4_compat {
	template<typename Service>
	struct polymorphic_service_adapter : any_source_of_ref<kgr::service_type<Service>> {
		using any_source_of_ref<kgr::service_type<Service>>::any_source_of_ref;
		
		explicit polymorphic_service_adapter(kangaru::any_source_of_one_ref const& source) noexcept :
			any_source_of_ref<kgr::service_type<Service>>{source} {}
		
		constexpr auto provide() -> kgr::service_type<Service> {
			return kangaru::provide<kgr::service_type<Service>>(static_cast<any_source_of_ref<kgr::service_type<Service>>&>(*this));
		}
	};
	
	template<source Source, injectable Primary>
	struct with_polymorphic_service_cast {
		Source source;
		
		template<injectable T, forwarded<with_polymorphic_service_cast> Self> requires(wrapping_source_of<Self, T>)
		constexpr KANGARU5_PROVIDE_FUNCTION_FRIEND auto provide(KANGARU5_PROVIDE_FUNCTION_THIS Self&& source) -> T {
			return kangaru::provide<T>(KANGARU5_FWD(source).source);
		}
		
		constexpr operator any_source_of_one_ref() noexcept {
			return any_source_of_one_ref{any_source_of_ref<Primary>{source}};
		}
		
		template<injectable T> requires source_of<Source&, T>
		constexpr operator any_source_of_ref<T>() & {
			return any_source_of_ref<T>{source};
		}
		
		template<injectable T> requires source_of<Source const&, T>
		constexpr operator any_source_of_ref<T>() const& {
			return any_source_of_ref<T>{source};
		}
		
		template<kangaru::source S, injectable P>
		friend auto attribute(overrides_in_cache<with_polymorphic_service_cast<S, P>>)
			-> v4_compat::detail::override_wrap_service_t<v4_compat::detail::override_wrap_service_t<overrides_in_cache_t<S>, detail::service_adapter_type_t>, polymorphic_service_adapter>;
		
		template<kangaru::source S, injectable P>
		friend auto attribute(second_step_init<with_polymorphic_service_cast<S, P>>)
			-> call_second_step_from_attribute_on_wrapped_source;
	};
}

#include "../undef.hpp"

#endif // KANGARU5_DETAIL_COMPATIBILITY_V4_POLYMORPHIC_HPP
