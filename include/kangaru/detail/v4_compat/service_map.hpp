#ifndef KANGARU5_DETAIL_COMPATIBILITY_V4_SERVICE_MAP_HPP
#define KANGARU5_DETAIL_COMPATIBILITY_V4_SERVICE_MAP_HPP

#include "concepts.hpp"
#include "service_adapter.hpp"
#include "injection.hpp"
#include "utility.hpp"

#ifndef KANGARU5_MODULES
#include "../utility.hpp"
#include "../source.hpp"
#endif

#include "../define.hpp"

KANGARU5_EXPORT namespace kangaru::v4_compat::kgr {
	template<typename M = void>
	struct map_t {};
	
	template<typename...>
	struct map {};
}

namespace kangaru::v4_compat::detail::service_map_private {
	auto service_map(auto&&) requires false;
	
	template<typename T>
	struct constify {
		using type = T const;
	};
	
	template<typename T>
	struct constify<T&&> {
		using type = T const&&;
	};
	
	template<typename T>
	struct constify<T&> {
		using type = T const&;
	};
	
	template<typename T>
	using constify_t = typename constify<T>::type;
	
	template<injectable T>
	struct exact_placeholder_source {
		auto provide() const -> T;
	};
	
	template<template<typename...> typename TT>
	struct tt_exists { using type = void; };
	
	template<typename T>
	concept indirect_mapping = requires {
		typename tt_exists<T::template mapped_service>;
	};
	
	template<typename T>
	concept mapping = service_definition<T> or indirect_mapping<T>;
	
	template<typename Mapping, typename>
		requires(mapping<Mapping>)
	struct evaluate_indirect_map {
		using type = Mapping;
	};
	
	template<typename IndirectMapping, typename Service>
		requires(indirect_mapping<IndirectMapping>)
	struct evaluate_indirect_map<IndirectMapping, Service> {
		using type = typename IndirectMapping::template mapped_service<Service>;
	};
	
	template<typename Mapping, typename Service>
	using evaluate_indirect_map_t = typename evaluate_indirect_map<Mapping, Service>::type;
	
	template<typename Mapping, typename Service>
	concept mapping_for =
		    mapping<Mapping>
		and (
			   std::convertible_to<kgr::service_type<evaluate_indirect_map_t<Mapping, Service>>, Service&>
			or std::convertible_to<kgr::service_type<evaluate_indirect_map_t<Mapping, Service>>, Service&&>
		);
	
	template<typename Map>
	struct service_map_function {
		template<typename Arg>
		auto operator()(Arg&& arg) const -> decltype(service_map(std::declval<Arg>(), std::declval<kgr::map_t<Map>>()));
	};
	
	struct unnamed_service_map_function {
		template<typename Arg>
		auto operator()(Arg&& arg) const -> decltype(service_map(std::declval<Arg>()));
	};
	
	template<typename T>
	using ref_mutable_service_map_deducer = filtered_value_category_deducer<
		basic_deducer<exact_placeholder_source<T>&>,
		reference_kind::lvalue_reference_and_rvalue_reference
	>;
	
	template<typename T>
	using ref_const_service_map_deducer = filtered_value_category_deducer<
		basic_deducer<exact_placeholder_source<constify_t<T>>&>,
		reference_kind::lvalue_const_reference_and_rvalue_const_reference
	>;
	
	template<typename T>
	using prvalue_service_map_deducer = filtered_value_category_deducer<
		basic_deducer<exact_placeholder_source<T>&>,
		reference_kind::none
	>;
	
	template<typename T>
	concept mapped_unnamed_prvalue =
		    callable<unnamed_service_map_function, prvalue_service_map_deducer<T>>
		and requires(
			unnamed_service_map_function service_map,
			prvalue_service_map_deducer<T> type
		) {
			{ service_map(KANGARU5_FWD(type)) } -> mapping_for<T>;
		};
	
	template<typename T>
	concept mapped_unnamed_ref_mutable =
		    callable<unnamed_service_map_function, ref_mutable_service_map_deducer<T>>
		and requires(
			unnamed_service_map_function service_map,
			ref_mutable_service_map_deducer<T> type
		) {
			{ service_map(KANGARU5_FWD(type)) } -> mapping_for<T>;
		};
	
	template<typename T>
	concept mapped_unnamed_ref_const =
		    callable<unnamed_service_map_function, ref_const_service_map_deducer<T>>
		and requires(
			unnamed_service_map_function service_map,
			ref_const_service_map_deducer<T> type
		) {
			{ service_map(KANGARU5_FWD(type)) } -> mapping_for<T>;
		};
	
	template<typename T>
	concept mapped_unnamed =
		   mapped_unnamed_ref_mutable<T>
		or mapped_unnamed_ref_const<T>
		or mapped_unnamed_prvalue<T>;
	
	template<typename T, typename Map>
	concept mapped_named_prvalue =
		    callable<service_map_function<Map>, prvalue_service_map_deducer<T>>
		and requires(
			service_map_function<Map> service_map,
			prvalue_service_map_deducer<T> type
		) {
			{ service_map(KANGARU5_FWD(type)) } -> mapping_for<T>;
		};
	
	template<typename T, typename Map>
	concept mapped_named_ref_mutable =
		    callable<service_map_function<Map>, ref_mutable_service_map_deducer<T>>
		and requires(
			service_map_function<Map> service_map,
			ref_mutable_service_map_deducer<T> type
		) {
			{ service_map(KANGARU5_FWD(type)) } -> mapping_for<T>;
		};
	
	template<typename T, typename Map>
	concept mapped_named_ref_const =
		    callable<service_map_function<Map>, ref_const_service_map_deducer<T>>
		and requires(
			service_map_function<Map> service_map,
			ref_const_service_map_deducer<T> type
		) {
			{ service_map(KANGARU5_FWD(type)) } -> mapping_for<T>;
		};
	
	template<typename T, typename Map>
	concept mapped_named =
		   mapped_named_ref_mutable<T, Map>
		or mapped_named_ref_const<T, Map>
		or mapped_named_prvalue<T, Map>;
	
	template<typename T>
	using service_map_result_t = detail::call_result_t<
		unnamed_service_map_function,
		T
	>;
	
	template<typename T, typename Map>
	using named_service_map_result_t = detail::call_result_t<
		service_map_function<Map>,
		T
	>;
	
	template<typename T, typename>
	struct lookup_map {};
	
	template<typename T, typename First, typename... Maps>
		requires(mapped_named<T, First>)
	struct lookup_map<T, kgr::map<First, Maps...>> {
		using type = evaluate_indirect_map_t<named_service_map_result_t<T, First>, T>;
	};
	
	template<typename T, typename First, typename... Maps>
		requires(not mapped_named<T, First>)
	struct lookup_map<T, kgr::map<First, Maps...>> : lookup_map<T, kgr::map<Maps...>> {};
	
	template<typename T>
		requires(mapped_named<T, void>)
	struct lookup_map<T, kgr::map<>> {
		using type = evaluate_indirect_map_t<named_service_map_result_t<T, void>, T>;
	};
	
	template<typename T>
		requires(not mapped_named<T, void> and mapped_unnamed<T>)
	struct lookup_map<T, kgr::map<>> {
		using type = evaluate_indirect_map_t<service_map_result_t<T>, T>;
	};
	
	template<typename T, typename Map>
	using lookup_map_t = typename lookup_map<T, Map>::type;
}

KANGARU5_EXPORT namespace kangaru::v4_compat {
	template<typename T>
	concept map_list = detail::is_specialisation_of_v<kgr::map, T>;
	
	namespace kgr {
		template<injectable T, map_list Map = map<>>
		using mapped_service_t = detail::service_map_private::lookup_map_t<T, Map>;
	}
	
	template<typename T, typename Map>
	concept map_exists_for =
		    injectable<T>
		and map_list<Map>
		and requires{ typename detail::service_map_private::lookup_map_t<T, Map>; };
	
	template<source Source, map_list Map>
	struct with_service_map_lookup {
		Source source;
		
		template<injectable T, forwarded<with_service_map_lookup> Self>
			requires(
				    not service_definition<T>
				and requires{ typename kgr::mapped_service_t<T, Map>; }
				and std::same_as<T, kgr::service_type<kgr::inject_t<kgr::mapped_service_t<T, Map>>>>
				and wrapping_source_of<Self, kgr::inject_t<kgr::mapped_service_t<T, Map>>>
			)
		constexpr KANGARU5_PROVIDE_FUNCTION_FRIEND auto provide(KANGARU5_PROVIDE_FUNCTION_THIS Self&& source) -> T {
			return kangaru::provide<injected_construct_parameter<kgr::mapped_service_t<T, Map>>>(KANGARU5_FWD(source).source).forward();
		}
	};
	
	template<map_list Map, forwarded_source Source>
	inline constexpr auto make_source_with_service_map_lookup(Source&& source) {
		return with_service_map_lookup<deduced_source_type<Source>, Map>{KANGARU5_FWD(source)};
	}
}

#include "../undef.hpp"

#endif // KANGARU5_DETAIL_COMPATIBILITY_V4_SERVICE_MAP_HPP
