#ifndef KANGARU5_DETAIL_COMPAT_AUTOWIRE_SERVICES_HPP
#define KANGARU5_DETAIL_COMPAT_AUTOWIRE_SERVICES_HPP

#include "services.hpp"
#include "autowire.hpp"
#include "service_map.hpp"
#include "container.hpp"

#ifndef KANGARU5_MODULES
#include "../deducer.hpp"
#endif

#include "../define.hpp"

namespace kangaru::compat::detail {
	template<template<typename, typename> typename, template<typename> typename, typename, std::size_t>
	struct autowire_map;
	
	template<template<typename, typename> class service_type, template<typename> typename Unwrap, typename... Maps, std::size_t max_dependencies>
	struct autowire_map<service_type, Unwrap, kgr::map<Maps...>, max_dependencies> {
		template<typename T>
		using mapped_service = service_type<
			Unwrap<T>,
			autowire_map<kgr::service, std::decay_t, kgr::map<Maps...>, max_dependencies>
		>;
	};
	
	template<map_list Map = kgr::map<>, std::size_t max_dependencies = 8>
	using autowire_tag = detail::autowire_map<kgr::service, std::decay_t, Map, max_dependencies>;
	
	template<typename T>
	using unwrap_pointer_t = std::decay_t<decltype(*std::declval<T>())>;
}

KANGARU5_EXPORT namespace kangaru::compat::kgr {
	template<in_place_constructible Type, map_list Map, std::size_t max_dependencies>
	struct service<Type, detail::autowire_tag<Map, max_dependencies>> : generic_service<Type> {
		template<forwarded_source Source, typename... Args>
			requires(
				detail::inject_constructor_with_additional_args_callable<
					Type,
					detail::call_result_t<
						make_basic_mapped_service_spread_injector_function<basic_deducer, Map, max_dependencies>,
						make_source_from_mapped_container_or_fwd_ref_result_t<Map, Source>
					>,
					Args&&...
				>
			)
		constexpr service(in_place_t, Source&& source, Args&&... args) :
			generic_service<Type>{in_place,
				in_place_construct{[&] {
					return detail::inject_constructor_with_additional_args<Type>(
						KANGARU5_NO_ADL(make_basic_mapped_service_spread_injector<basic_deducer, Map, max_dependencies>)(
							KANGARU5_NO_ADL(make_source_from_mapped_container_or_fwd_ref<Map>)(KANGARU5_FWD(source))
						),
						KANGARU5_FWD(args)...
					);
				}}
			} {}
		
		service() = default;
		
		template<forwarded_source Source, typename... Args>
			requires(
				detail::inject_constructor_with_additional_args_callable<
					Type,
					detail::call_result_t<
						make_basic_mapped_service_spread_injector_function<basic_deducer, Map, max_dependencies>,
						make_source_from_mapped_container_or_fwd_ref_result_t<Map, Source>
					>,
					Args&&...
				>
			)
		constexpr void emplace(Source&& source, Args&&... args) {
			generic_service<Type>::emplace(
				in_place_construct{[&]() {
					return detail::inject_constructor_with_additional_args<Type>(
						KANGARU5_NO_ADL(make_basic_mapped_service_spread_injector<basic_deducer, Map, max_dependencies>)(
							KANGARU5_NO_ADL(make_source_from_mapped_container_or_fwd_ref<Map>)(KANGARU5_FWD(source))
						),
						KANGARU5_FWD(args)...
					);
				}}
			);
		}
		
		constexpr auto forward() -> Type {
			return std::move(generic_service<Type>::instance());
		}
		
		template<typename... Args>
		static constexpr auto construct(inject_t<container_service> container_service, Args&&... args) {
			return inject(container_service.forward(), KANGARU5_FWD(args)...);
		}
		
		template<forwarded_source Source, typename... Args>
			requires(not deducer<std::remove_cvref_t<Source>>)
		static constexpr auto construct(Source&& source, Args&&... args) {
			return inject(KANGARU5_FWD(source), KANGARU5_FWD(args)...);
		}
		
		template<typename T, typename... Args>
		constexpr auto call(T method, Args&&... args) -> std::invoke_result_t<T, Type&, Args&&...> {
			return std::invoke(method, this->instance(), KANGARU5_FWD(args)...);
		}
	};
	
	template<typename Type, map_list Map, std::size_t max_dependencies>
	struct single_service<Type, detail::autowire_tag<Map, max_dependencies>> : generic_service<Type>, single {
		template<forwarded_source Source, typename... Args>
			requires(
				detail::inject_constructor_with_additional_args_callable<
					Type,
					detail::call_result_t<
						make_basic_mapped_service_spread_injector_function<basic_deducer, Map, max_dependencies>,
						make_source_from_mapped_container_or_fwd_ref_result_t<Map, Source&&>
					>,
					Args&&...
				>
			)
		constexpr single_service(in_place_t, Source&& source, Args&&... args) :
			generic_service<Type>{in_place,
				in_place_construct{[&] {
					return detail::inject_constructor_with_additional_args<Type>(
						KANGARU5_NO_ADL(make_basic_mapped_service_spread_injector<basic_deducer, Map, max_dependencies>)(
							KANGARU5_NO_ADL(make_source_from_mapped_container_or_fwd_ref<Map>)(KANGARU5_FWD(source))
						),
						KANGARU5_FWD(args)...
					);
				}}
			} {}
		
		single_service() = default;
		
		template<forwarded_source Source, typename... Args>
			requires(
				detail::inject_constructor_with_additional_args_callable<
					Type,
					detail::call_result_t<
						make_basic_mapped_service_spread_injector_function<basic_deducer, Map, max_dependencies>,
						make_source_from_mapped_container_or_fwd_ref_result_t<Map, Source&&>
					>,
					Args&&...
				>
			)
		constexpr void emplace(Source&& source, Args&&... args) {
			generic_service<Type>::emplace(
				in_place_construct{[&] {
					return detail::inject_constructor_with_additional_args<Type>(
						KANGARU5_NO_ADL(make_basic_mapped_service_spread_injector<basic_deducer, Map, max_dependencies>)(
							KANGARU5_NO_ADL(make_source_from_mapped_container_or_fwd_ref<Map>)(KANGARU5_FWD(source))
						),
						KANGARU5_FWD(args)...
					);
				}}
			);
		}
		
		constexpr auto forward() -> Type& {
			return generic_service<Type>::instance();
		}
		
		template<typename... Args>
		static constexpr auto construct(inject_t<container_service> container_service, Args&&... args) {
			return inject(container_service.forward(), KANGARU5_FWD(args)...);
		}
		
		template<forwarded_source Source, typename... Args>
			requires(not deducer<std::remove_cvref_t<Source>>)
		static constexpr auto construct(Source&& source, Args&&... args) {
			return inject(KANGARU5_FWD(source), KANGARU5_FWD(args)...);
		}
		
		template<typename T, typename... Args>
		constexpr auto call(T method, Args&&... args) -> std::invoke_result_t<T, Type&, Args&&...> {
			return std::invoke(method, this->instance(), KANGARU5_FWD(args)...);
		}
	};
	
	template<typename Type, map_list Map, std::size_t max_dependencies>
	struct unique_service<Type, detail::autowire_tag<Map, max_dependencies>> : generic_service<std::unique_ptr<Type>> {
		template<forwarded_source Source, typename... Args>
			requires(
				detail::inject_constructor_with_additional_args_callable<
					Type,
					detail::call_result_t<
						make_basic_mapped_service_spread_injector_function<basic_deducer, Map, max_dependencies>,
						make_source_from_mapped_container_or_fwd_ref_result_t<Map, Source&&>
					>,
					Args&&...
				>
			)
		constexpr unique_service(in_place_t, Source&& source, Args&&... args) :
			generic_service<std::unique_ptr<Type>>{in_place,
				std::make_unique<Type>(
					in_place_construct{
						[&] {
							return detail::inject_constructor_with_additional_args<Type>(
								KANGARU5_NO_ADL(make_basic_mapped_service_spread_injector<basic_deducer, Map, max_dependencies>)(
									KANGARU5_NO_ADL(make_source_from_mapped_container_or_fwd_ref<Map>)(KANGARU5_FWD(source))
								),
								KANGARU5_FWD(args)...
							);
						}
					}
				)
			} {}
		
		unique_service() = default;
		
		template<forwarded_source Source, typename... Args>
			requires(
				detail::inject_constructor_with_additional_args_callable<
					Type,
					detail::call_result_t<
						make_basic_mapped_service_spread_injector_function<basic_deducer, Map, max_dependencies>,
						make_source_from_mapped_container_or_fwd_ref_result_t<Map, Source&&>
					>,
					Args&&...
				>
			)
		constexpr void emplace(Source&& source, Args&&... args) {
			generic_service<std::unique_ptr<Type>>::emplace(
				std::make_unique<Type>(
					in_place_construct{
						[&] {
							return detail::inject_constructor_with_additional_args<Type>(
								KANGARU5_NO_ADL(make_basic_mapped_service_spread_injector<basic_deducer, Map, max_dependencies>)(
									KANGARU5_NO_ADL(make_source_from_mapped_container_or_fwd_ref<Map>)(KANGARU5_FWD(source))
								),
								KANGARU5_FWD(args)...
							);
						}
					}
				)
			);
		}
		
		template<typename... Args>
		static constexpr auto construct(inject_t<container_service> container_service, Args&&... args) {
			return inject(container_service.forward(), KANGARU5_FWD(args)...);
		}
		
		template<forwarded_source Source, typename... Args>
			requires(not deducer<std::remove_cvref_t<Source>>)
		static constexpr auto construct(Source&& source, Args&&... args) {
			return inject(KANGARU5_FWD(source), KANGARU5_FWD(args)...);
		}
		
		constexpr auto forward() -> std::unique_ptr<Type> {
			return std::move(this->instance());
		}
		
		template<typename T, typename... Args>
		constexpr auto call(T method, Args&&... args) -> std::invoke_result_t<T, Type&, Args&&...> {
			return std::invoke(method, *this->instance(), KANGARU5_FWD(args)...);
		}
	};
	
	template<typename Type, map_list Map, std::size_t max_dependencies>
	struct shared_service<Type, detail::autowire_tag<Map, max_dependencies>> : generic_service<std::shared_ptr<Type>> {
		template<forwarded_source Source, typename... Args>
			requires(
				detail::inject_constructor_with_additional_args_callable<
					Type,
					detail::call_result_t<
						make_basic_mapped_service_spread_injector_function<basic_deducer, Map, max_dependencies>,
						make_source_from_mapped_container_or_fwd_ref_result_t<Map, Source&&>
					>,
					Args&&...
				>
			)
		constexpr shared_service(in_place_t, Source&& source, Args&&... args) :
			generic_service<std::shared_ptr<Type>>{in_place,
				std::make_shared<Type>(
					in_place_construct{
						[&] {
							return detail::inject_constructor_with_additional_args<Type>(
								KANGARU5_NO_ADL(make_basic_mapped_service_spread_injector<basic_deducer, Map, max_dependencies>)(
									KANGARU5_NO_ADL(make_source_from_mapped_container_or_fwd_ref<Map>)(KANGARU5_FWD(source))
								),
								KANGARU5_FWD(args)...
							);
						}
					}
				)
			} {}
		
		shared_service() = default;
		
		template<forwarded_source Source, typename... Args>
			requires(
				detail::inject_constructor_with_additional_args_callable<
					Type,
					detail::call_result_t<
						make_basic_mapped_service_spread_injector_function<basic_deducer, Map, max_dependencies>,
						make_source_from_mapped_container_or_fwd_ref_result_t<Map, Source&&>
					>,
					Args&&...
				>
			)
		constexpr void emplace(Source&& source, Args&&... args) {
			generic_service<std::shared_ptr<Type>>::emplace(
				std::make_shared<Type>(
					in_place_construct{
						[&] {
							return detail::inject_constructor_with_additional_args<Type>(
								KANGARU5_NO_ADL(make_basic_mapped_service_spread_injector<basic_deducer, Map, max_dependencies>)(
									KANGARU5_NO_ADL(make_source_from_mapped_container_or_fwd_ref<Map>)(KANGARU5_FWD(source))
								),
								KANGARU5_FWD(args)...
							);
						}
					}
				)
			);
		}
		
		template<typename... Args>
		static constexpr auto construct(inject_t<container_service> container_service, Args&&... args) {
			return inject(container_service.forward(), KANGARU5_FWD(args)...);
		}
		
		template<forwarded_source Source, typename... Args>
			requires(not deducer<std::remove_cvref_t<Source>>)
		static constexpr auto construct(Source&& source, Args&&... args) {
			return inject(KANGARU5_FWD(source), KANGARU5_FWD(args)...);
		}
		
		auto forward() -> std::shared_ptr<Type> {
			return this->instance();
		}
		
		template<typename T, typename... Args>
		constexpr auto call(T method, Args&&... args) -> std::invoke_result_t<T, Type&, Args&&...> {
			return std::invoke(method, *this->instance(), KANGARU5_FWD(args)...);
		}
	};
	
	using autowire = detail::autowire_map<service, std::decay_t, map<>, 8>;
	using autowire_single = detail::autowire_map<single_service, std::decay_t, map<>, 8>;
	using autowire_unique = detail::autowire_map<unique_service, detail::unwrap_pointer_t, map<>, 8>;
	using autowire_shared = detail::autowire_map<shared_service, detail::unwrap_pointer_t, map<>, 8>;

	template<map_list Map, std::size_t max_dependencies = 8>
	using mapped_autowire = detail::autowire_map<service, std::decay_t, Map, max_dependencies>;
	
	template<typename T, map_list Map = map<>, std::size_t max_dependencies = 8>
	using autowire_service = service<T, mapped_autowire<Map, max_dependencies>>;
	
	template<typename T, map_list Map = map<>, std::size_t max_dependencies = 8>
	using autowire_single_service = single_service<T, mapped_autowire<Map, max_dependencies>>;
	
	template<typename T, map_list Map = map<>, std::size_t max_dependencies = 8>
	using autowire_unique_service = unique_service<T, mapped_autowire<Map, max_dependencies>>;
	
	template<typename T, map_list Map = map<>, std::size_t max_dependencies = 8>
	using autowire_shared_service = shared_service<T, mapped_autowire<Map, max_dependencies>>;
}

#include "../undef.hpp"

#endif // KANGARU5_DETAIL_COMPAT_AUTOWIRE_SERVICES_HPP

