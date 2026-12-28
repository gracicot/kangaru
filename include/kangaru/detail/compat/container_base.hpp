#ifndef KANGARU5_DETAIL_COMPAT_CONTAINER_BASE_HPP
#define KANGARU5_DETAIL_COMPAT_CONTAINER_BASE_HPP

#include "service_map.hpp"
#include "single.hpp"
#include "container.hpp"
#include "injection.hpp"
#include "service_adapter.hpp"
#include "construct_function.hpp"

#ifndef KANGARU5_MODULES

#endif

#include "../define.hpp"

KANGARU5_EXPORT namespace kangaru::compat {
	template<template<typename> typename Mapping, map_list Map = kgr::map<>>
	struct container_mapping_with_service_map {
	private:
		template<injectable T>
		struct mapping {};
		
		template<injectable T>
			requires(
				    requires{ typename kgr::mapped_service_t<T, Map>; }
				and std::same_as<T, kgr::service_type<kgr::mapped_service_t<T, Map>>>
			)
		struct mapping<T> {
			using type = compat::service_adapter<kgr::mapped_service_t<T, Map>>;
		};
		
		template<injectable T>
			requires(
				    requires{ typename Mapping<T>; }
				and not requires{ typename kgr::mapped_service_t<T, Map>; }
			)
		struct mapping<T> {
			using type = Mapping<T>;
		};
		
	public:
		template<injectable T>
		using source_for = typename mapping<T>::type;
	};
	
	template<map_list Map = kgr::map<>, template<typename> typename Deducer = basic_deducer>
	struct basic_mapped_service_construction {
		template<injectable Type, forwarded_source Source>
			requires(
				    requires{ typename kgr::mapped_service_t<Type, Map>; }
				and std::same_as<Type, kgr::service_type<kgr::mapped_service_t<Type, Map>>>
				and not std::derived_from<kgr::mapped_service_t<Type, Map>, kgr::single>
				and callable<
					call_result_t<make_basic_service_injector_function<Deducer, 16>, with_filter<fwd_ref_result_t<Source&&>, Type>>,
					constructor_function<
						service_adapter<kgr::mapped_service_t<Type, Map>>
					>
				>
			)
		constexpr auto operator()(Source&& source) const -> Type {
			auto service = KANGARU5_NO_ADL(make_basic_service_injector<Deducer, 16>)(
				KANGARU5_NO_ADL(make_source_with_filter<Type>)(KANGARU5_NO_ADL(fwd_ref)(KANGARU5_FWD(source)))
			)(
				constructor_function<
					service_adapter<kgr::mapped_service_t<Type, Map>>
				>{}
			);
			static_assert(callable_template_1t<second_step_from_attribute, decltype(service), decltype(service)&, Source&&>);
			// TODO: Maybe second step should be lvalue?
			second_step_from_attribute{}.template operator()<decltype(service)>(service, KANGARU5_FWD(source));
			return kangaru::provide<Type>(std::move(service));
		}
		
		template<injectable Type, forwarded_source Source>
			requires(
				    requires{ typename kgr::mapped_service_t<Type, Map>; }
				and std::same_as<Type, kgr::service_type<kgr::mapped_service_t<Type, Map>>>
				and not std::derived_from<kgr::mapped_service_t<Type, Map>, kgr::single>
				and not callable<
					call_result_t<make_basic_service_injector_function<Deducer, 16>, with_filter<fwd_ref_result_t<Source&&>, Type>>,
					constructor_function<
						service_adapter<kgr::mapped_service_t<Type, Map>>
					>
				>
				and callable<
					constructor_function<
						service_adapter<kgr::mapped_service_t<Type, Map>>
					>,
					with_filter<fwd_ref_result_t<Source&&>, Type>
				>
			)
		constexpr auto operator()(Source&& source) const -> Type {
			auto service = constructor<service_adapter<kgr::mapped_service_t<Type, Map>>>(
				KANGARU5_NO_ADL(make_source_with_filter<Type>)(KANGARU5_NO_ADL(fwd_ref)(KANGARU5_FWD(source)))
			);
			static_assert(callable_template_1t<second_step_from_attribute, decltype(service), decltype(service)&, Source&&>);
			second_step_from_attribute{}.template operator()<decltype(service)>(service, KANGARU5_FWD(source));
			return kangaru::provide<Type>(service);
		}
		
		template<injectable Type, forwarded_source Source>
			requires(
				    requires{ typename detail::service_adapter_type_t<Type>; }
				and not callable<
					call_result_t<make_basic_service_injector_function<Deducer, 16>, Source&&>,
					constructor_function<Type>
				>
				and callable<
					constructor_function<Type>,
					Source&&
				>
			)
		constexpr auto operator()(Source&& source) const -> Type {
			return constructor<Type>(KANGARU5_FWD(source));
		}
	};
	
	using mapped_service_construction = basic_mapped_service_construction<kgr::map<>, basic_deducer>;
}

namespace kangaru::compat::detail {
	template<template<typename> typename Mapping, make_injector MakeInjector, typename... Lambdas, forwarded_source Source, construction Construction>
	auto make_container_base_impl(Source&& source, Construction const& construction) {
		using mapping = container_lambda_mapping<Mapping, deduced_source_type<Source>, MakeInjector, Lambdas...>;
		return container_base<deduced_source_type<Source>, Construction, mapping::template source_for>{
			KANGARU5_FWD(source),
			construction
		};
	}
}

KANGARU5_EXPORT namespace kangaru::compat {
	template<typename Type>
	struct provided_service {
		explicit constexpr provided_service(kgr::in_place_t, Type object) requires(injectable<Type>) : object{std::move(object)} {}
		
		static constexpr auto construct(Type object) -> kgr::inject_result<Type> requires(injectable<Type>) {
			return kgr::inject(object);
		}
		
		constexpr auto forward() const -> Type {
			return object;
		}
		
	private:
		Type object;
	};
	
	template<typename Type>
		requires(reference<Type>)
	struct provided_service<Type> {
		explicit constexpr provided_service(kgr::in_place_t, std::remove_reference_t<Type>* object) : object{object} {}
		
		static constexpr auto construct(Type object) -> kgr::inject_result<std::remove_reference_t<Type>*> {
			return kgr::inject(std::addressof(object));
		}
		
		constexpr auto forward() const -> Type {
			return static_cast<Type>(*object);
		}
		
	private:
		std::remove_reference_t<Type>* object;
	};
	
	struct provided {
		template<injectable T>
		using mapped_service = provided_service<T>;
	};
}

KANGARU5_EXPORT namespace kangaru::compat {
	template<
		template<typename> typename Mapping = default_source_mapping,
		map_list Map,
		template<typename> typename Deducer,
		make_injector MakeInjector,
		forwarded_source Source,
		injectable_function<MakeInjector>... Lambdas
	>
		requires(
			    not injectable_function<Source&&, MakeInjector>
			and not injectable_function<Source&&, make_spread_injector_function>
		)
	inline constexpr auto make_container_base(
		compat::basic_mapped_service_construction<Map, Deducer> service_construction,
		MakeInjector make_injector,
		Source&& source,
		Lambdas&&... lambdas
	) {
		return compat::detail::make_container_base_impl<
			container_mapping_with_service_map<Mapping, Map>::template source_for,
			MakeInjector,
			Lambdas...
		>(
			KANGARU5_NO_ADL(make_source_with_filter<injection_result_t<Lambdas, MakeInjector>...>)(
				KANGARU5_FWD(source)
			),
			construction_with_alternative{
				service_construction,
				construction_with_alternative{
					select_function_for_type{
						call_with_injector{
							KANGARU5_FWD(lambdas),
							make_injector,
						}...,
					},
					basic_exhaustive_construction{make_injector},
				}
			}
		);
	}
	
	template<
		template<typename> typename Mapping = default_source_mapping,
		map_list Map,
		template<typename> typename Deducer,
		forwarded_source Source,
		injectable_function<make_spread_injector_function>... Lambdas
	> requires(not injectable_function<Source&&, make_spread_injector_function>)
	inline constexpr auto make_container_base(
		compat::basic_mapped_service_construction<Map, Deducer> service_construction,
		Source&& source,
		Lambdas&&... lambdas
	) {
		return KANGARU5_NO_ADL(make_container_base<Mapping>)(
			service_construction,
			make_spread_injector_function{},
			KANGARU5_FWD(source),
			KANGARU5_FWD(lambdas)...
		);
	}
		
	template<
		template<typename> typename Mapping = default_source_mapping,
		map_list Map,
		template<typename> typename Deducer,
		injectable_function<make_spread_injector_function>... Lambdas
	>
	inline constexpr auto make_container_base(
		compat::basic_mapped_service_construction<Map, Deducer> service_construction,
		Lambdas&&... lambdas
	) {
		return KANGARU5_NO_ADL(make_container_base<Mapping>)(
			service_construction,
			make_spread_injector_function{},
			none_source{},
			KANGARU5_FWD(lambdas)...
		);
	}
	
	template<
		template<typename> typename Mapping = default_source_mapping,
		map_list Map,
		template<typename> typename Deducer,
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
		compat::basic_mapped_service_construction<Map, Deducer> service_construction,
		allow_assume_cached_using_t<IfNotFound> assume_cache,
		MakeInjector make_injector,
		Source&& source,
		Lambdas&&... lambdas
	) {
		return compat::detail::make_container_base_impl<container_mapping_with_service_map<Mapping, Map>::template source_for, MakeInjector, Lambdas...>(
			KANGARU5_NO_ADL(make_source_with_filter<injection_result_t<Lambdas, MakeInjector>...>)(with_alternative{
				KANGARU5_FWD(source),
				KANGARU5_NO_ADL(make_source_not_found_with_provide_mapped<Mapping>)(std::move(assume_cache.source_if_not_found))
			}),
			construction_with_alternative{
				service_construction,
				construction_with_alternative{
					select_function_for_type{
						call_with_injector{
							KANGARU5_FWD(lambdas),
							make_injector,
						}...,
					},
					basic_exhaustive_construction{make_injector},
				}
			}
		);
	}
	
	template<
		template<typename> typename Mapping = default_source_mapping,
		map_list Map,
		template<typename> typename Deducer,
		forwarded_source IfNotFound,
		forwarded_source Source,
		injectable_function<make_spread_injector_function>... Lambdas
	>
		requires(
			    not injectable_function<IfNotFound&&, make_spread_injector_function>
			and not injectable_function<Source&&, make_spread_injector_function>
		)
	inline constexpr auto make_container_base(
		compat::basic_mapped_service_construction<Map, Deducer> service_construction,
		allow_assume_cached_using_t<IfNotFound> assume_cache,
		Source&& source,
		Lambdas&&... lambdas
	) {
		return KANGARU5_NO_ADL(make_container_base<Mapping>)(
			service_construction,
			std::move(assume_cache),
			make_spread_injector_function{},
			KANGARU5_FWD(source),
			KANGARU5_FWD(lambdas)...
		);
	}
	
	template<
		template<typename> typename Mapping = default_source_mapping,
		map_list Map,
		template<typename> typename Deducer,
		forwarded_source IfNotFound,
		injectable_function<make_spread_injector_function>... Lambdas
	> requires(not injectable_function<IfNotFound, make_spread_injector_function>)
	inline constexpr auto make_container_base(
		compat::basic_mapped_service_construction<Map, Deducer> service_construction,
		allow_assume_cached_using_t<IfNotFound> assume_cache,
		Lambdas&&... lambdas
	) {
		return KANGARU5_NO_ADL(make_container_base<Mapping>)(
			service_construction,
			std::move(assume_cache),
			make_spread_injector_function{},
			none_source{},
			KANGARU5_FWD(lambdas)...
		);
	}
	
	template<
		template<typename> typename Mapping = default_source_mapping,
		map_list Map,
		template<typename> typename Deducer,
		forwarded_source IfNotFound
	>
	inline constexpr auto make_container_base(
		compat::basic_mapped_service_construction<Map, Deducer> service_construction,
		allow_assume_cached_using_t<IfNotFound> assume_cache
	) {
		return detail::make_container_base_impl<container_mapping_with_service_map<Mapping, Map>::template source_for, make_spread_injector_function>(
			KANGARU5_NO_ADL(make_source_not_found_with_provide_mapped<Mapping>)(std::move(assume_cache.source_if_not_found)),
			construction_with_alternative{
				service_construction,
				exhaustive_construction{},
			}
		);
	}
	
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
	inline constexpr auto make_container_base(
		MakeInjector make_injector,
		Source&& source,
		Lambdas&&... lambdas
	) {
		return KANGARU5_NO_ADL(make_container_base<Mapping>)(
			compat::mapped_service_construction{},
			make_injector,
			KANGARU5_FWD(source),
			KANGARU5_FWD(lambdas)...
		);
	}
	
	template<
		template<typename> typename Mapping = default_source_mapping,
		forwarded_source Source,
		injectable_function<make_spread_injector_function>... Lambdas
	>
		requires(not injectable_function<Source&&, make_spread_injector_function>)
	inline constexpr auto make_container_base(
		Source&& source,
		Lambdas&&... lambdas
	) {
		return KANGARU5_NO_ADL(make_container_base<Mapping>)(
			compat::mapped_service_construction{},
			make_spread_injector_function{},
			KANGARU5_FWD(source),
			KANGARU5_FWD(lambdas)...
		);
	}
		
	template<
		template<typename> typename Mapping = default_source_mapping,
		injectable_function<make_spread_injector_function>... Lambdas
	>
	inline constexpr auto make_container_base(
		Lambdas&&... lambdas
	) {
		return KANGARU5_NO_ADL(make_container_base<Mapping>)(
			compat::mapped_service_construction{},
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
		return KANGARU5_NO_ADL(make_container_base<Mapping>)(
			compat::mapped_service_construction{},
			std::move(assume_cache),
			make_injector,
			KANGARU5_FWD(source),
			KANGARU5_FWD(lambdas)...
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
			compat::mapped_service_construction{},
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
			compat::mapped_service_construction{},
			std::move(assume_cache),
			make_spread_injector_function{},
			none_source{},
			KANGARU5_FWD(lambdas)...
		);
	}
	
	template<
		template<typename> typename Mapping = default_source_mapping,
		forwarded_source IfNotFound
	>
	inline constexpr auto make_container_base(
		allow_assume_cached_using_t<IfNotFound> assume_cache
	) {
		return KANGARU5_NO_ADL(make_container_base<Mapping>)(
			compat::mapped_service_construction{},
			std::move(assume_cache)
		);
	}
}


#include "../undef.hpp"

#endif // KANGARU5_DETAIL_COMPAT_CONTAINER_BASE_HPP
