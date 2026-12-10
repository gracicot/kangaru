#ifndef KANGARU5_DETAIL_COMPATIBILITY_V4_AUTOWIRE_HPP
#define KANGARU5_DETAIL_COMPATIBILITY_V4_AUTOWIRE_HPP

#include "service_map.hpp"
#include "injector.hpp"

#ifndef KANGARU5_MODULES
#include "../deducer.hpp"
#endif

#include "../define.hpp"

KANGARU5_EXPORT namespace kangaru::v4_compat {
	// TODO: Can this be done with a placeholder source?
	template<map_list Map>
	struct autowire_placeholder_deducer {
		using is_deducer = kangaru_strict_deducer_tag;
		
		template<weak_deducible T>
			requires(injectable<T> and map_exists_for<T, Map>)
		operator T ();
		
		template<weak_deducible T>
			requires(injectable<T&> and map_exists_for<T&, Map>)
		operator T& () const;
		
		template<weak_deducible T>
			requires(injectable<T const&> and map_exists_for<T const&, Map>)
		operator T const& () const;
		
		template<weak_deducible T>
			requires(injectable<T&&> and map_exists_for<T&&, Map>)
		operator T&& () const;
		
		template<weak_deducible T>
			requires(injectable<T const&&> and map_exists_for<T const&&, Map>)
		operator T const&& () const;
	};
}

namespace kangaru::v4_compat::detail {
	template<typename Function, map_list Map, std::size_t... S>
	inline constexpr auto callable_clang_22_workaround =
		callable<Function, expand<autowire_placeholder_deducer<Map>, S>...>;
	
	template<typename Function, map_list Map, typename>
	struct autowire_sequence_impl {};
	
	template<typename Function, map_list Map>
		requires(callable<Function>)
	struct autowire_sequence_impl<Function, Map, std::index_sequence<>> {
		using type = std::index_sequence<>;
		using return_type = decltype(std::declval<Function>()());
	};
	
	template<typename Function, map_list Map, std::size_t head, std::size_t... tail>
		requires(callable_clang_22_workaround<Function, Map, head, tail...>)
	struct autowire_sequence_impl<Function, Map, std::index_sequence<head, tail...>> {
		using type = std::index_sequence<head, tail...>;
		using return_type = decltype(
			std::declval<Function>()(
				std::declval<autowire_placeholder_deducer<Map>>(),
				(tail, std::declval<autowire_placeholder_deducer<Map>>())...
			)
		);
	};
	
	template<typename Function, map_list Map, std::size_t head, std::size_t... tail>
	struct autowire_sequence_impl<Function, Map, std::index_sequence<head, tail...>> :
		autowire_sequence_impl<Function, Map, std::index_sequence<(tail - 1)...>> {};
	
	template<typename F, map_list Map, std::size_t max>
	using autowire_sequence = autowire_sequence_impl<F, Map, std::make_index_sequence<max>>;
	
	template<typename F, map_list Map, std::size_t max>
	using autowire_sequence_t = typename autowire_sequence<F, Map, max>::type;
	
	template<typename F, map_list Map, std::size_t max>
	using autowire_return_type_t = typename autowire_sequence<F, Map, max>::return_type;
}

KANGARU5_EXPORT namespace kangaru::v4_compat {
	// TODO: Better name
	template<source Source, template<source_ref> typename Deducer, map_list Map, std::size_t max>
	struct basic_autowire_injector {
		explicit constexpr basic_autowire_injector(Source source) : source(std::move(source)) {}
		
		template<allows_construction_of<Source> S>
			requires(not std::same_as<std::remove_cvref_t<S>, Source>)
		explicit constexpr basic_autowire_injector(S&& source) : source(KANGARU5_FWD(source)) {}
		
		
		template<typename F, typename..., typename Seq = detail::autowire_sequence_t<F, Map, max>>
		constexpr auto operator()(F&& function) & -> detail::autowire_return_type_t<F, Map, max> requires detail::callable_with_deducer_sequence_v<F, Deducer<Source&>, Seq> {
			return expand_deducers(Seq{}, KANGARU5_FWD(function), source);
		}
		
		template<typename F, typename..., typename Seq = detail::autowire_sequence_t<F, Map, max>>
		constexpr auto operator()(F&& function) && -> detail::autowire_return_type_t<F, Map, max> requires detail::callable_with_deducer_sequence_v<F, Deducer<Source&&>, Seq> {
			return expand_deducers(Seq{}, KANGARU5_FWD(function), std::move(source));
		}
		
		template<typename F, typename..., typename Seq = detail::autowire_sequence_t<F, Map, max>>
		constexpr auto operator()(F&& function) const& -> detail::autowire_return_type_t<F, Map, max> requires detail::callable_with_deducer_sequence_v<F, Deducer<Source const&>, Seq> {
			return expand_deducers(Seq{}, KANGARU5_FWD(function), source);
		}
		
		template<typename F, typename..., typename Seq = detail::autowire_sequence_t<F, Map, max>>
		constexpr auto operator()(F&& function) const&& -> detail::autowire_return_type_t<F, Map, max> requires detail::callable_with_deducer_sequence_v<F, Deducer<Source const&&>, Seq> {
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
	struct make_basic_autowire_injector_function {
		template<forwarded_source Source>
		inline constexpr auto operator()(Source&& source) const -> basic_autowire_injector<deduced_source_type<Source>, Deducer, Map, max> {
			return basic_autowire_injector<deduced_source_type<Source>, Deducer, Map, max>{
				KANGARU5_FWD(source)
			};
		}
	};
	
	template<template<typename> typename Deducer, map_list Map, std::size_t max>
	inline constexpr auto make_basic_autowire_injector = make_basic_autowire_injector_function<Deducer, Map, max>{};
	
	using make_fast_autowire_injector_function = make_basic_autowire_injector_function<basic_deducer, kgr::map<>, 4>;
	using make_autowire_injector_function = make_basic_autowire_injector_function<basic_deducer, kgr::map<>, 8>;
	using make_slow_autowire_injector_function = make_basic_autowire_injector_function<basic_deducer, kgr::map<>, 16>;
	using make_optional_autowire_injector_function = make_basic_autowire_injector_function<basic_deducer, kgr::map<>, 1>;
	
	// TODO: Better names than slow and fast
	inline constexpr auto make_fast_autowire_injector = make_fast_autowire_injector_function{};
	inline constexpr auto make_autowire_injector = make_autowire_injector_function{};
	inline constexpr auto make_slow_autowire_injector = make_slow_autowire_injector_function{};
	inline constexpr auto make_optional_autowire_injector = make_optional_autowire_injector_function{};
}

#include "../undef.hpp"

#endif // KANGARU5_DETAIL_COMPATIBILITY_V4_AUTOWIRE_HPP
