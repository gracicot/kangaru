#ifndef KANGARU5_DETAIL_COMPAT_AUTOWIRE_HPP
#define KANGARU5_DETAIL_COMPAT_AUTOWIRE_HPP

#include "service_map.hpp"
#include "injector.hpp"

#ifndef KANGARU5_MODULES
#include "../deducer.hpp"
#endif

#include "../define.hpp"

KANGARU5_EXPORT namespace kangaru::compat {
	template<map_list Map>
	struct placeholder_mapped_service_source {
		template<injectable T> requires(map_exists_for<T, Map>)
		constexpr auto provide() const -> T {
			detail::unimplemented_noreturn();
		}
	};
	
	template<map_list Map>
	using placeholder_mapped_service_deducer = basic_deducer<placeholder_mapped_service_source<Map> const&>;
}

namespace kangaru::compat::detail {
	template<typename F, map_list Map, std::size_t max>
	using mapped_service_sequence_t = std::make_index_sequence<parameter_spread_arity<F, placeholder_mapped_service_deducer<Map>, max>>;
}

KANGARU5_EXPORT namespace kangaru::compat {
	template<typename F, typename Map, std::size_t max>
	concept mapped_service_spread_callable = forwarded_function<F> and map_list<Map> and requires {
		typename detail::mapped_service_sequence_t<F, Map, max>;
	};
	
	template<typename F, map_list Map, std::size_t max>
	using mapped_service_return_type_t = parameter_spread_call_result_t<F, placeholder_mapped_service_deducer<Map>, max>;
	
	template<source Source, template<source_ref> typename Deducer, map_list Map, std::size_t max>
	struct basic_mapped_service_spread_injector {
		explicit constexpr basic_mapped_service_spread_injector(Source source) : source(std::move(source)) {}
		
		template<allows_construction_of<Source> S>
			requires(not std::same_as<std::remove_cvref_t<S>, Source>)
		explicit constexpr basic_mapped_service_spread_injector(S&& source) : source(KANGARU5_FWD(source)) {}
		
		
		template<typename F, typename..., typename Seq = detail::mapped_service_sequence_t<F, Map, max>>
		constexpr auto operator()(F&& function) & -> mapped_service_return_type_t<F, Map, max> requires detail::callable_with_deducer_sequence_v<F, Deducer<Source&>, Seq> {
			return expand_deducers(Seq{}, KANGARU5_FWD(function), source);
		}
		
		template<typename F, typename..., typename Seq = detail::mapped_service_sequence_t<F, Map, max>>
		constexpr auto operator()(F&& function) && -> mapped_service_return_type_t<F, Map, max> requires detail::callable_with_deducer_sequence_v<F, Deducer<Source&&>, Seq> {
			return expand_deducers(Seq{}, KANGARU5_FWD(function), std::move(source));
		}
		
		template<typename F, typename..., typename Seq = detail::mapped_service_sequence_t<F, Map, max>>
		constexpr auto operator()(F&& function) const& -> mapped_service_return_type_t<F, Map, max> requires detail::callable_with_deducer_sequence_v<F, Deducer<Source const&>, Seq> {
			return expand_deducers(Seq{}, KANGARU5_FWD(function), source);
		}
		
		template<typename F, typename..., typename Seq = detail::mapped_service_sequence_t<F, Map, max>>
		constexpr auto operator()(F&& function) const&& -> mapped_service_return_type_t<F, Map, max> requires detail::callable_with_deducer_sequence_v<F, Deducer<Source const&&>, Seq> {
			return expand_deducers(Seq{}, KANGARU5_FWD(function), std::move(source));
		}
		
	private:
		template<std::size_t... s>
		static constexpr auto expand_deducers(std::index_sequence<s...>, auto&& function, auto&& source) -> decltype(auto) {
			using deducer = Deducer<decltype(source)>;
			return KANGARU5_NO_ADL(call_with_deducers)(KANGARU5_FWD(function), (void(s), deducer{KANGARU5_FWD(source)})...);
		}
		
		Source source;
	};
	
	template<template<typename> typename Deducer, map_list Map, std::size_t max>
	struct make_basic_mapped_service_spread_injector_function {
		template<forwarded_source Source>
		inline constexpr auto operator()(Source&& source) const -> basic_mapped_service_spread_injector<deduced_source_type<Source>, Deducer, Map, max> {
			return basic_mapped_service_spread_injector<deduced_source_type<Source>, Deducer, Map, max>{
				KANGARU5_FWD(source)
			};
		}
	};
	
	template<template<typename> typename Deducer, map_list Map, std::size_t max>
	inline constexpr auto make_basic_mapped_service_spread_injector = make_basic_mapped_service_spread_injector_function<Deducer, Map, max>{};
	
	using make_fast_mapped_service_spread_injector_function = make_basic_mapped_service_spread_injector_function<basic_deducer, kgr::map<>, 4>;
	using make_mapped_service_spread_injector_function = make_basic_mapped_service_spread_injector_function<basic_deducer, kgr::map<>, 8>;
	using make_slow_mapped_service_spread_injector_function = make_basic_mapped_service_spread_injector_function<basic_deducer, kgr::map<>, 16>;
	using make_optional_mapped_service_spread_injector_function = make_basic_mapped_service_spread_injector_function<basic_deducer, kgr::map<>, 1>;
	
	// TODO: Better names than slow and fast
	inline constexpr auto make_fast_mapped_service_spread_injector = make_fast_mapped_service_spread_injector_function{};
	inline constexpr auto make_mapped_service_spread_injector = make_mapped_service_spread_injector_function{};
	inline constexpr auto make_slow_mapped_service_spread_injector = make_slow_mapped_service_spread_injector_function{};
	inline constexpr auto make_optional_mapped_service_spread_injector = make_optional_mapped_service_spread_injector_function{};
}

#include "../undef.hpp"

#endif // KANGARU5_DETAIL_COMPAT_AUTOWIRE_HPP
