#ifndef KANGARU5_DETAIL_COMPAT_SERVICE_MAP_HPP
#define KANGARU5_DETAIL_COMPAT_SERVICE_MAP_HPP

#include "concepts.hpp"
#include "service_adapter.hpp"
#include "injection.hpp"
#include "utility.hpp"

#ifndef KANGARU5_MODULES
#include "../utility.hpp"
#include "../source.hpp"
#endif

#include "../define.hpp"

KANGARU5_EXPORT namespace kangaru::compat::kgr {
	template<typename M = void>
	struct map_t {};
	
	template<typename...>
	struct map {};
}

namespace kangaru::compat::detail::service_map_private {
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
		auto operator()(Arg&& arg) const -> decltype(service_map(KANGARU5_NO_ADL(declval<Arg>)(), KANGARU5_NO_ADL(declval<kgr::map_t<Map>>)()));
	};
	
	struct unnamed_service_map_function {
		template<typename Arg>
		auto operator()(Arg&& arg) const -> decltype(service_map(KANGARU5_NO_ADL(declval<Arg>)()));
	};
	
	template<typename T>
	using ref_mutable_service_map_deducer = filtered_value_category_deducer<
		basic_deducer<placeholder_source_of<T>&>,
		reference_kind::lvalue_reference_and_rvalue_reference
	>;
	
	template<typename T>
	using ref_const_service_map_deducer = filtered_value_category_deducer<
		basic_deducer<placeholder_source_of<constify_t<T>>&>,
		reference_kind::lvalue_const_reference_and_rvalue_const_reference
	>;
	
	template<typename T>
	using prvalue_service_map_deducer = filtered_value_category_deducer<
		basic_deducer<placeholder_source_of<T>&>,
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
	struct unnamed_service_map_result {};
	
	template<typename T>
		requires(callable<unnamed_service_map_function, T>)
	struct unnamed_service_map_result<T> {
		using type = call_result_t<unnamed_service_map_function, T>;
	};
	
	template<typename T>
		requires(
			    not callable<unnamed_service_map_function, T>
			and mapped_unnamed_ref_mutable<T>
		)
	struct unnamed_service_map_result<T> {
		using type = call_result_t<unnamed_service_map_function, ref_mutable_service_map_deducer<T>>;
	};

	template<typename T>
		requires(
			    not callable<unnamed_service_map_function, T>
			and not mapped_unnamed_ref_mutable<T>
			and mapped_unnamed_ref_const<T>
		)
	struct unnamed_service_map_result<T> {
		using type = call_result_t<unnamed_service_map_function, ref_const_service_map_deducer<T>>;
	};

	template<typename T>
		requires(
			not callable<unnamed_service_map_function, T>
			and not mapped_unnamed_ref_mutable<T>
			and not mapped_unnamed_ref_const<T>
			and mapped_unnamed_prvalue<T>
		)
	struct unnamed_service_map_result<T> {
		using type = call_result_t<unnamed_service_map_function, prvalue_service_map_deducer<T>>;
	};
	
	template<typename T>
		requires(mapped_unnamed<T>)
	using unnamed_service_map_result_t = typename unnamed_service_map_result<T>::type;
	
	template<typename T, typename Map>
	struct named_service_map_result {};
	
	template<typename T, typename Map>
		requires(callable<service_map_function<Map>, T>)
	struct named_service_map_result<T, Map> {
		using type = call_result_t<service_map_function<Map>, T>;
	};
	
	template<typename T, typename Map>
		requires(
			    not callable<service_map_function<Map>, T>
			and mapped_named_ref_mutable<T, Map>
		)
	struct named_service_map_result<T, Map> {
		using type = call_result_t<service_map_function<Map>, ref_mutable_service_map_deducer<T>>;
	};

	template<typename T, typename Map>
		requires(
			    not callable<service_map_function<Map>, T>
			and not mapped_named_ref_mutable<T, Map>
			and mapped_named_ref_const<T, Map>
		)
	struct named_service_map_result<T, Map> {
		using type = call_result_t<service_map_function<Map>, ref_const_service_map_deducer<T>>;
	};

	template<typename T, typename Map>
		requires(
			    not callable<service_map_function<Map>, T>
			and not mapped_named_ref_mutable<T, Map>
			and not mapped_named_ref_const<T, Map>
			and mapped_named_prvalue<T, Map>
		)
	struct named_service_map_result<T, Map> {
		using type = call_result_t<service_map_function<Map>, prvalue_service_map_deducer<T>>;
	};
	
	template<typename T, typename Map>
		requires(mapped_named<T, Map>)
	using named_service_map_result_t = typename named_service_map_result<T, Map>::type;
	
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
		using type = evaluate_indirect_map_t<unnamed_service_map_result_t<T>, T>;
	};
	
	template<typename T, typename Map>
	using lookup_map_t = typename lookup_map<T, Map>::type;
}

KANGARU5_EXPORT namespace kangaru::compat {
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
}

#include "../undef.hpp"

#endif // KANGARU5_DETAIL_COMPAT_SERVICE_MAP_HPP
