#ifndef KANGARU5_DETAIL_CONTAINER_COMMON_HPP
#define KANGARU5_DETAIL_CONTAINER_COMMON_HPP
// IWYU pragma: private, include <kangaru/kangaru.hpp>

#include "attributes.hpp"
#include "concepts.hpp"
#include "injector.hpp"
#include "recursive_source.hpp"
#include "source_types.hpp"
#include "source_wrappers.hpp"
#include "source.hpp"
#include "exceptions.hpp"
#include "source_traits.hpp"

#ifndef KANGARU5_MODULES
#include <cstdlib>
#include <exception>
#endif

#include "define.hpp"

namespace kangaru::detail::container_common_private {
	template<injectable T>
	struct default_type_to_source_mapping {};
	
	template<object T>
	struct default_type_to_source_mapping<T&> {
		using type = reference_source<T>;
	};
	
	template<object T>
	struct default_type_to_source_mapping<T&&> {
		using type = rvalue_source<T>;
	};
	
	template<object T>
	struct default_type_to_source_mapping<std::shared_ptr<T>> {
		using type = shared_pointer_source<T>;
	};
	
	template<injectable T>
		requires(unqualified_object<T>)
	struct default_type_to_source_mapping<T> {
		using type = object_source<T>;
	};
	
	// Banned types. References to shared pointer are not allowed in the default mapping.
	template<object T>
	struct default_type_to_source_mapping<std::shared_ptr<T>&> {};
	
	template<object T>
	struct default_type_to_source_mapping<std::shared_ptr<T> const&> {};
	
	template<object T>
	struct default_type_to_source_mapping<std::shared_ptr<T>&&> {};
	
	template<object T>
	struct default_type_to_source_mapping<std::shared_ptr<T> const&&> {};
	
	// Banning source of a mapped source, a bit like provide_using source
	template<object T>
	struct default_type_to_source_mapping<pointer_source<T>> {};
	
	template<object T>
	struct default_type_to_source_mapping<reference_source<T>> {};
	
	template<object T>
	struct default_type_to_source_mapping<rvalue_source<T>> {};
	
	template<object T>
	struct default_type_to_source_mapping<shared_pointer_source<T>> {};
	
	template<object T>
	struct default_type_to_source_mapping<object_source<T>> {};

}

KANGARU5_EXPORT namespace kangaru {
	template<injectable T>
	using default_source_mapping = typename detail::container_common_private::default_type_to_source_mapping<T>::type;
	
	template<injectable T> requires(allow_runtime_caching_v<default_source_mapping<T>>)
	using default_source_mapping_runtime_cached = default_source_mapping<T>;
	
	template<template<typename> typename Mapping>
	struct source_mapping_with_reference {
		template<injectable T>
		using source_for = Mapping<T>&;
	};
	
	struct throw_if_not_found {
		template<injectable T> requires(assume_runtime_cached_v<T>)
		[[noreturn]]
		constexpr auto provide() const -> T {
			throw not_found_exception{};
		}
	};
	
	struct abort_if_not_found {
		template<injectable T> requires(assume_runtime_cached_v<T>)
		[[noreturn]]
		constexpr auto provide() const -> T {
			std::abort();
		}
	};
	
	struct terminate_if_not_found {
		template<injectable T> requires(assume_runtime_cached_v<T>)
		[[noreturn]]
		constexpr auto provide() const -> T {
			std::terminate();
		}
	};
	
	template<typename Source, template<typename> typename Mapping>
	struct not_found_with_provide_mapped {
		template<injectable T, forwarded<not_found_with_provide_mapped> Self>
			requires(
				    wrapping_source_of<Self, T>
				and not requires {
					typename Mapping<T>;
					requires wrapping_source_of<Self, Mapping<T>>;
				}
			)
		constexpr KANGARU5_PROVIDE_FUNCTION_FRIEND auto provide(KANGARU5_PROVIDE_FUNCTION_THIS Self&& source) -> T {
			return kangaru::provide<T>(KANGARU5_FWD(source).source);
		}
		
		Source source;
	};
	
	template<template<typename> typename Mapping, forwarded_source Source>
	inline constexpr auto make_source_not_found_with_provide_mapped(Source&& source) {
		return not_found_with_provide_mapped<deduced_source_type<Source>, Mapping>{KANGARU5_FWD(source)};
	}
	
	template<source Source, construction Construction, template<typename> typename Mapping>
	struct container_base {
		Source source;
		Construction construction;
		
		template<injectable T>
		using source_for = Mapping<T>;
	};
	
	// TODO: Remove lambda, use simple results
	template<template<typename> typename Mapping, source Source, make_injector MakeInjector, injectable_function<MakeInjector>... Functions>
	struct container_lambda_mapping {
	private:
		template<injectable T>
		struct mapping {};
		
		template<injectable T>
			requires(
				    requires{ typename Mapping<T>; }
				and source_of<Source&, Mapping<T>>
				and source_of<Source&&, Mapping<T>>
				and not allow_runtime_caching_v<Mapping<T>>
				and not requires{ typename select_source_of<T, injection_result_t<Functions, MakeInjector>...>; }
			)
		struct mapping<T> {
			using type = Mapping<T>;
		};
		
		template<injectable T>
			requires(
				    requires{ typename Mapping<T>; }
				and allow_runtime_caching_v<Mapping<T>>
				and not requires{ typename select_source_of<T, injection_result_t<Functions, MakeInjector>...>; }
			)
		struct mapping<T> {
			using type = Mapping<T>;
		};
		
		template<injectable T>
			requires(
				requires{ typename select_source_of<T, injection_result_t<Functions, MakeInjector>...>; }
			)
		struct mapping<T> {
			using type = select_source_of<T, injection_result_t<Functions, MakeInjector>...>;
		};
		
	public:
		template<injectable T>
		using source_for = typename mapping<T>::type;
	};
}

namespace kangaru::detail::container_common_private {
	template<template<typename> typename Mapping, typename MakeInjector, typename... Lambdas, forwarded_source Source, construction Construction>
	auto make_container_base_impl(Source&& source, Construction const& construction) {
		using mapping = container_lambda_mapping<Mapping, deduced_source_type<Source>, MakeInjector, Lambdas...>;
		return container_base<deduced_source_type<Source>, Construction, mapping::template source_for>{
			KANGARU5_FWD(source),
			construction
		};
	}
}

KANGARU5_EXPORT namespace kangaru {
	template<source Source>
	struct allow_assume_cached_using_t {
		Source source_if_not_found;
	};
	
	template<forwarded_source Source>
	inline constexpr auto allow_assume_cached_using(Source&& source) {
		// TODO: We do not support in place construct?
		return allow_assume_cached_using_t{KANGARU5_FWD(source)};
	}
	
	inline constexpr auto allow_assume_cached = allow_assume_cached_using_t{
		kangaru::throw_if_not_found{}
	};
	
	template<
		template<typename> typename Mapping = default_source_mapping,
		make_injector MakeInjector,
		forwarded_source Source,
		injectable_function<MakeInjector>... Lambdas
	>
		requires(
			    not injectable_function<Source&&, MakeInjector>
			and not injectable_function<Source&&, make_spread_injector_function>
		)
	inline constexpr auto make_container_base(MakeInjector make_injector, Source&& source, Lambdas&&... lambdas) {
		return detail::container_common_private::make_container_base_impl<Mapping, MakeInjector, Lambdas...>(
			KANGARU5_NO_ADL(make_source_with_filter<injection_result_t<Lambdas, MakeInjector>...>)(
				KANGARU5_FWD(source)
			),
			construction_with_alternative{
				select_function_for_type{
					call_with_injector{
						KANGARU5_FWD(lambdas),
						make_injector,
					}...,
				},
				basic_exhaustive_construction{make_injector},
			}
		);
	}
	
	template<
		template<typename> typename Mapping = default_source_mapping,
		forwarded_source Source,
		injectable_function<make_spread_injector_function>... Lambdas
	> requires(not injectable_function<Source&&, make_spread_injector_function>)
	inline constexpr auto make_container_base(Source&& source, Lambdas&&... lambdas) {
		return KANGARU5_NO_ADL(make_container_base<Mapping>)(
			make_spread_injector_function{},
			KANGARU5_FWD(source),
			KANGARU5_FWD(lambdas)...
		);
	}
	
	template<
		template<typename> typename Mapping = default_source_mapping,
		injectable_function<make_spread_injector_function>... Lambdas
	>
	inline constexpr auto make_container_base(Lambdas&&... lambdas) {
		return KANGARU5_NO_ADL(make_container_base<Mapping>)(
			make_spread_injector_function{},
			none_source{},
			KANGARU5_FWD(lambdas)...
		);
	}
	
	template<
		template<typename> typename Mapping = default_source_mapping,
		make_injector MakeInjector,
		forwarded_source IfNotFound,
		forwarded_source Source,
		injectable_function<MakeInjector>... Lambdas
	>
		requires(
			    not injectable_function<Source&&, MakeInjector>
			and not injectable_function<Source&&, make_spread_injector_function>
		)
	inline constexpr auto make_container_base(
		allow_assume_cached_using_t<IfNotFound> assume_cache,
		MakeInjector make_injector,
		Source&& source,
		Lambdas&&... lambdas
	) {
		return detail::container_common_private::make_container_base_impl<Mapping, MakeInjector, Lambdas...>(
			KANGARU5_NO_ADL(make_source_with_filter<injection_result_t<Lambdas, MakeInjector>...>)(with_alternative{
				KANGARU5_FWD(source),
				KANGARU5_NO_ADL(make_source_not_found_with_provide_mapped<Mapping>)(std::move(assume_cache.source_if_not_found))
			}),
			construction_with_alternative{
				select_function_for_type{
					call_with_injector{
						KANGARU5_FWD(lambdas),
						make_injector,
					}...,
				},
				basic_exhaustive_construction{make_injector},
			}
		);
	}
	
	template<
		template<typename> typename Mapping = default_source_mapping,
		forwarded_source IfNotFound,
		forwarded_source Source,
		injectable_function<make_spread_injector_function>... Lambdas
	>
		requires(
			    not injectable_function<IfNotFound&&, make_spread_injector_function>
			and not injectable_function<Source&&, make_spread_injector_function>
		)
	inline constexpr auto make_container_base(
		allow_assume_cached_using_t<IfNotFound> assume_cache,
		Source&& source,
		Lambdas&&... lambdas
	) {
		return KANGARU5_NO_ADL(make_container_base<Mapping>)(
			std::move(assume_cache),
			make_spread_injector_function{},
			KANGARU5_FWD(source),
			KANGARU5_FWD(lambdas)...
		);
	}
	
	template<
		template<typename> typename Mapping = default_source_mapping,
		forwarded_source IfNotFound,
		injectable_function<make_spread_injector_function>... Lambdas
	> requires(not injectable_function<IfNotFound, make_spread_injector_function>)
	inline constexpr auto make_container_base(
		allow_assume_cached_using_t<IfNotFound> assume_cache,
		Lambdas&&... lambdas
	) {
		return KANGARU5_NO_ADL(make_container_base<Mapping>)(
			std::move(assume_cache),
			make_spread_injector_function{},
			none_source{},
			KANGARU5_FWD(lambdas)...
		);
	}
	
	template<template<typename> typename Mapping = default_source_mapping, forwarded_source IfNotFound>
	inline constexpr auto make_container_base(allow_assume_cached_using_t<IfNotFound> assume_cache) {
		return detail::container_common_private::make_container_base_impl<Mapping, make_spread_injector_function>(
			KANGARU5_NO_ADL(make_source_not_found_with_provide_mapped<Mapping>)(std::move(assume_cache.source_if_not_found)),
			exhaustive_construction{}
		);
	}
}

#include "undef.hpp"

#endif // # KANGARU5_DETAIL_SOURCE_TYPES_HPP
