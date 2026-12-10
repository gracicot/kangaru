#ifndef KANGARU5_DETAIL_COMPATIBILITY_V4_CONTAINER_BASE_HPP
#define KANGARU5_DETAIL_COMPATIBILITY_V4_CONTAINER_BASE_HPP

#include "service_map.hpp"
#include "single.hpp"
#include "container.hpp"
#include "service_adapter.hpp"
#include "construct_function.hpp"

#ifndef KANGARU5_MODULES

#endif

#include "../define.hpp"

KANGARU5_EXPORT namespace kangaru::v4_compat {
	template<template<typename> typename Mapping, map_list Map = kgr::map<>>
	struct container_mapping_with_v4_service_map {
	private:
		template<injectable T>
		struct mapping {};
		
		template<injectable T>
			requires(
				    requires{ typename kgr::mapped_service_t<T, Map>; }
				and std::same_as<T, kgr::service_type<kgr::mapped_service_t<T, Map>>>
			)
		struct mapping<T> {
			using type = v4_compat::service_adapter<kgr::mapped_service_t<T, Map>>;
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
	
	template<map_list Map = kgr::map<>>
	struct mapped_service_construction {
		template<injectable Type, forwarded_source Source>
			requires(
				    not container_service_like<kgr::mapped_service_t<Type, Map>>
				and requires{ typename kgr::mapped_service_t<Type, Map>; }
				and std::same_as<Type, kgr::service_type<kgr::mapped_service_t<Type, Map>>>
				and not std::derived_from<kgr::mapped_service_t<Type, Map>, kgr::single>
				and callable<
					detail::call_result_t<make_service_injector_function, Source&&>,
					constructor_function<
						service_adapter<kgr::mapped_service_t<Type, Map>>
					>
				>
			)
		constexpr auto operator()(Source&& source) const -> Type {
			return kangaru::provide<Type>(KANGARU5_NO_ADL(make_service_injector)(KANGARU5_FWD(source))(
				constructor_function<
					service_adapter<kgr::mapped_service_t<Type, Map>>
				>{}
			));
		}
		
		template<injectable Type, forwarded_source Source>
			requires(
				    not container_service_like<kgr::mapped_service_t<Type, Map>>
				and requires{ typename kgr::mapped_service_t<Type, Map>; }
				and std::same_as<Type, kgr::service_type<kgr::mapped_service_t<Type, Map>>>
				and not std::derived_from<kgr::mapped_service_t<Type, Map>, kgr::single>
				and not callable<
					detail::call_result_t<make_service_injector_function, Source&&>,
					constructor_function<
						service_adapter<kgr::mapped_service_t<Type, Map>>
					>
				>
				and callable<
					constructor_function<
						service_adapter<kgr::mapped_service_t<Type, Map>>
					>,
					Source&&
				>
			)
		constexpr auto operator()(Source&& source) const -> Type {
			return kangaru::provide<Type>(
				constructor<service_adapter<kgr::mapped_service_t<Type, Map>>>(
					KANGARU5_FWD(source)
				)
			);
		}
		
		template<injectable Type, forwarded_source Source>
			requires(
				    not container_service_like<Type>
				and requires{ typename detail::service_adapter_type_t<Type>; }
				and not callable<
					detail::call_result_t<make_service_injector_function, Source&&>,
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
}

namespace kangaru::v4_compat::detail {
	template<template<typename> typename Mapping, std::size_t max, typename... Lambdas, forwarded_source Source, construction Construction>
	auto make_container_base_impl(Source&& source, Construction const& construction) {
		using mapping = container_lambda_mapping<Mapping, deduced_source_type<Source>, max, Lambdas...>;
		return container_base<deduced_source_type<Source>, Construction, mapping::template source_for>{
			KANGARU5_FWD(source),
			construction
		};
	}
}

KANGARU5_EXPORT namespace kangaru::v4_compat {
	template<injectable Type>
	struct intrinsic_service {
		explicit constexpr intrinsic_service(kgr::in_place_t, Type object) : object{std::move(object)} {}
		
		static constexpr auto construct(Type object) {
			return inject(object);
		}
		
		constexpr auto forward() const -> Type {
			return object;
		}
		
	private:
		Type object;
	};
	
	template<injectable Type>
		requires(reference<Type>)
	struct intrinsic_service<Type> {
		explicit constexpr intrinsic_service(kgr::in_place_t, Type* object) : object{object} {}
		
		static constexpr auto construct(Type object) {
			return inject(std::addressof(object));
		}
		
		constexpr auto forward() const -> Type {
			return static_cast<Type>(*object);
		}
		
	private:
		std::remove_reference_t<Type>* object;
	};
}

KANGARU5_EXPORT namespace kangaru::v4_compat {
	template<
		map_list Map = kgr::map<>,
		std::size_t max = 8,
		template<typename> typename Mapping = default_source_mapping,
		make_injector MakeInjector,
		forwarded_source Source,
		reflectable_function<max>... Lambdas
	> requires(not reflectable_function<Source, max>)
	inline constexpr auto make_compat_container_base(MakeInjector make_injector, Source&& source, Lambdas&&... lambdas) {
		return detail::make_container_base_impl<container_mapping_with_v4_service_map<Mapping, Map>::template source_for, max, Lambdas...>(
			KANGARU5_NO_ADL(make_source_with_filter<reflected_return_type<Lambdas, max>...>)(
				KANGARU5_FWD(source)
			),
			construction_with_alternative{
				mapped_service_construction<Map>{},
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
		map_list Map = kgr::map<>,
		std::size_t max = 8,
		template<typename> typename Mapping = default_source_mapping,
		forwarded_source Source,
		reflectable_function<max>... Lambdas
	> requires(not reflectable_function<Source, max>)
	inline constexpr auto make_compat_container_base(Source&& source, Lambdas&&... lambdas) {
		return KANGARU5_NO_ADL(make_compat_container_base<Map, max, Mapping>)(
			make_basic_spread_injector_function<basic_deducer, max>{},
			KANGARU5_FWD(source),
			KANGARU5_FWD(lambdas)...
		);
	}
	
	template<
		map_list Map = kgr::map<>,
		std::size_t max = 8,
		template<typename> typename Mapping = default_source_mapping,
		reflectable_function<max>... Lambdas
	>
	inline constexpr auto make_compat_container_base(Lambdas&&... lambdas) {
		return KANGARU5_NO_ADL(make_compat_container_base<Map, max, Mapping>)(
			make_basic_spread_injector_function<basic_deducer, max>{},
			none_source{},
			KANGARU5_FWD(lambdas)...
		);
	}
	
	template<
		map_list Map = kgr::map<>,
		std::size_t max = 8,
		template<typename> typename Mapping = default_source_mapping,
		make_injector MakeInjector,
		forwarded_source IfNotFound,
		forwarded_source Source,
		reflectable_function<max>... Lambdas
	> requires(not reflectable_function<IfNotFound, max> and not reflectable_function<Source, max>)
	inline constexpr auto make_compat_container_base(
		MakeInjector make_injector,
		allow_assume_cached_t,
		IfNotFound&& source_if_not_found,
		Source&& source,
		Lambdas&&... lambdas
	) {
		return detail::make_container_base_impl<container_mapping_with_v4_service_map<Mapping, Map>::template source_for, max, Lambdas...>(
			KANGARU5_NO_ADL(make_source_with_filter<reflected_return_type<Lambdas, max>...>)(with_alternative{
				KANGARU5_FWD(source),
				KANGARU5_NO_ADL(make_source_not_found_with_provide_mapped<Mapping>)(KANGARU5_FWD(source_if_not_found))
			}),
			construction_with_alternative{
				mapped_service_construction<Map>{},
				construction_with_alternative{
					select_function_for_type{
						call_with_injector{
							KANGARU5_FWD(lambdas),
							make_injector,
						}...,
					},
					basic_exhaustive_construction{make_injector},
				},
			}
		);
	}
	
	template<
		map_list Map = kgr::map<>,
		std::size_t max = 8,
		template<typename> typename Mapping = default_source_mapping,
		forwarded_source IfNotFound,
		forwarded_source Source,
		reflectable_function<max>... Lambdas
	> requires(not reflectable_function<IfNotFound, max> and not reflectable_function<Source, max>)
	inline constexpr auto make_compat_container_base(
		allow_assume_cached_t,
		IfNotFound&& source_if_not_found,
		Source&& source,
		Lambdas&&... lambdas
	) {
		return KANGARU5_NO_ADL(make_compat_container_base<Map, max, Mapping>)(
			make_basic_spread_injector_function<basic_deducer, max>{},
			allow_assume_cached,
			KANGARU5_FWD(source_if_not_found),
			KANGARU5_FWD(source),
			KANGARU5_FWD(lambdas)...
		);
	}
	
	template<
		map_list Map = kgr::map<>,
		std::size_t max = 8,
		template<typename> typename Mapping = default_source_mapping,
		forwarded_source IfNotFound,
		reflectable_function<max>... Lambdas
	> requires(not reflectable_function<IfNotFound, max>)
	inline constexpr auto make_compat_container_base(
		allow_assume_cached_t,
		IfNotFound&& source_if_not_found,
		Lambdas&&... lambdas
	) {
		return KANGARU5_NO_ADL(make_compat_container_base<Map, max, Mapping>)(
			make_basic_spread_injector_function<basic_deducer, max>{},
			allow_assume_cached,
			KANGARU5_FWD(source_if_not_found),
			none_source{},
			KANGARU5_FWD(lambdas)...
		);
	}
	
	template<
		map_list Map = kgr::map<>,
		std::size_t max = 8,
		template<typename> typename Mapping = default_source_mapping,
		reflectable_function<max>... Lambdas
	>
	inline constexpr auto make_compat_container_base(
		allow_assume_cached_t,
		Lambdas&&... lambdas
	) {
		return KANGARU5_NO_ADL(make_compat_container_base<Map, max, Mapping>)(
			make_basic_spread_injector_function<basic_deducer, max>{},
			allow_assume_cached,
			throw_if_not_found{},
			none_source{},
			KANGARU5_FWD(lambdas)...
		);
	}
	
	template<map_list Map = kgr::map<>, template<typename> typename Mapping = default_source_mapping>
	inline constexpr auto make_compat_container_base(allow_assume_cached_t) {
		return detail::make_container_base_impl<container_mapping_with_v4_service_map<Mapping, Map>::template source_for, 0>(
			KANGARU5_NO_ADL(make_source_not_found_with_provide_mapped<Mapping>)(throw_if_not_found{}),
			construction_with_alternative{
				mapped_service_construction<Map>{},
				exhaustive_construction{},
			}
		);
	}
}


#include "../undef.hpp"

#endif // KANGARU5_DETAIL_COMPATIBILITY_V4_CONTAINER_BASE_HPP
