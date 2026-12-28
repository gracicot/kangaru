#ifndef KANGARU5_DETAIL_INJECTOR_HPP
#define KANGARU5_DETAIL_INJECTOR_HPP
// IWYU pragma: private, include <kangaru/kangaru.hpp>

#include "source.hpp"
#include "deducer.hpp"
#include "concepts.hpp"
#include "utility.hpp"
#include "source_reference_wrapper.hpp"

#ifndef KANGARU5_MODULES
#include <type_traits>
#include <utility>
#include <concepts>
#endif

#include "define.hpp"

namespace kangaru::detail::injector_private {
	// TODO: Remove workaround once this issue is fixed:
	// https://github.com/llvm/llvm-project/issues/199545
	template<typename Function, typename Deducer, std::size_t... S>
	inline constexpr auto callable_clang_22_workaround =
		callable<Function, detail::expand<Deducer, S>...>;
	
	template<typename Function, typename Deducer, typename Sequence>
	struct spread_parameter_sequence_impl {};
	
	template<typename Function, typename Deducer>
		requires(callable<Function>)
	struct spread_parameter_sequence_impl<Function, Deducer, std::index_sequence<>> {
		static constexpr auto value = std::size_t{0};
		using type = std::index_sequence<>;
		using return_type = decltype(std::declval<Function>()());
	};
	
	template<typename Function, typename Deducer, std::size_t head, std::size_t... tail>
		requires(callable_clang_22_workaround<Function, Deducer, head, tail...>)
	struct spread_parameter_sequence_impl<Function, Deducer, std::index_sequence<head, tail...>> {
		static constexpr auto value = std::size_t{1} + sizeof...(tail);
		using type = std::index_sequence<head, tail...>;
		using return_type = decltype(
			std::declval<Function>()(
				std::declval<Deducer>(),
				(tail, std::declval<Deducer>())...
			)
		);
	};
	
	template<typename Function, typename Deducer, std::size_t head, std::size_t... tail>
	struct spread_parameter_sequence_impl<Function, Deducer, std::index_sequence<head, tail...>> :
		spread_parameter_sequence_impl<Function, Deducer, std::index_sequence<(tail - 1)...>> {};
	
	template<typename F, typename Deducer, std::size_t max>
	using spread_parameter_sequence = spread_parameter_sequence_impl<F, Deducer, std::make_index_sequence<max>>;
	
	template<typename F, typename Deducer, std::size_t max>
	using spread_parameter_sequence_t = typename spread_parameter_sequence<F, Deducer, max>::type;
	
	template<template<typename Deducer, std::size_t nth> typename Expand, typename Function, typename Deducer, typename, typename = std::index_sequence<>>
	struct composable_spread_sequence {};
	
	template<template<typename Deducer, std::size_t nth> typename Expand, typename Function, typename Deducer, std::size_t... drop>
		requires(callable<Function, Expand<kangaru::placeholder_deducer, drop>...>)
	struct composable_spread_sequence<Expand, Function, Deducer, std::index_sequence<>, std::index_sequence<drop...>> {
		using type = std::index_sequence<>;
	};
	
	template<template<typename Deducer, std::size_t nth> typename Expand, typename Function, typename Deducer, std::size_t head, std::size_t... tail, std::size_t... drop>
		requires(callable<Function, Deducer, Expand<Deducer, tail>..., detail::expand<kangaru::placeholder_deducer, drop>...>)
	struct composable_spread_sequence<Expand, Function, Deducer, std::index_sequence<head, tail...>, std::index_sequence<drop...>> {
		using type = std::index_sequence<head, tail...>;
	};
	
	template<template<typename Deducer, std::size_t nth> typename Expand, typename Function, typename Deducer, std::size_t head, std::size_t... tail, std::size_t... drop>
	struct composable_spread_sequence<Expand, Function, Deducer, std::index_sequence<head, tail...>, std::index_sequence<drop...>> :
		composable_spread_sequence<Expand, Function, Deducer, std::index_sequence<(tail - 1)...>, std::index_sequence<drop..., sizeof...(drop)>> {};
	
	template<typename Function, typename Deducer, std::size_t max>
	using composable_spread_sequence_t = typename composable_spread_sequence<detail::expand, Function, Deducer, spread_parameter_sequence_t<Function, placeholder_deducer, max>>::type;
	
	template<typename F, kangaru::deducer Deducer, typename Sequence>
	inline constexpr auto callable_with_deducer_sequence_v = false;
	
	template<typename F, std::size_t... S, kangaru::deducer Deducer>
	inline constexpr auto callable_with_deducer_sequence_v<F, Deducer, std::index_sequence<S...>> =
		callable_with_deducers<F, detail::expand<Deducer, S>...>;
	
	template<typename F, typename Deducer, std::size_t n, typename = std::make_index_sequence<n>>
	struct call_with_deducer_sequence_result {};
	
	template<typename F, typename Deducer, std::size_t n, std::size_t... S>
		requires(callable_with_deducers<F, detail::expand<Deducer, S>...>)
	struct call_with_deducer_sequence_result<F, Deducer, n, std::index_sequence<S...>> {
		using type = call_with_deducers_result_t<F, detail::expand<Deducer, S>...>;
	};
} // namespace kangaru::detail::injector_private

KANGARU5_EXPORT namespace kangaru {
	template<typename T>
	concept injector = function_object<T>;
	
	template<typename F>
	concept make_injector = copiable_object<F> and function_object<F>;
	
	template<typename T>
	concept forwarded_injector = injector<std::remove_cvref_t<T>>;
	
	// TODO: Consider better names
	template<typename Function, typename MakeInjector>
	concept injectable_function =
		    forwarded_function<Function>
		and requires(MakeInjector const& make_injector, placeholder_source source, Function&& function) {
			make_injector(detail::decay_copy(source))(KANGARU5_FWD(function));
		};
	
	template<forwarded_function Function, make_injector MakeInjector>
		requires(injectable_function<Function, MakeInjector>)
	using injection_result_t = decltype(std::declval<MakeInjector const&>()(detail::declval<placeholder_source>())(detail::declval<Function>()));
	
	template<typename F, typename Parameter, std::size_t max>
	using parameter_spread_call_result_t = typename detail::injector_private::spread_parameter_sequence_impl<F, Parameter, std::make_index_sequence<max>>::return_type;
	
	template<typename F, typename Parameter, std::size_t max>
		requires(requires{ typename parameter_spread_call_result_t<F, Parameter, max>; })
	inline constexpr auto parameter_spread_arity = detail::injector_private::spread_parameter_sequence_impl<F, Parameter, std::make_index_sequence<max>>::value;
	
	template<typename F, std::size_t n>
	concept fixed_callable = forwarded_function<F> and detail::injector_private::callable_with_deducer_sequence_v<F, placeholder_deducer, std::make_index_sequence<n>>;
	
	template<typename F, std::size_t n>
	using fixed_call_result_t = typename detail::injector_private::call_with_deducer_sequence_result<F, placeholder_deducer, n>::type;
	
	template<source Source, template<source_ref> typename Deducer, std::size_t N>
	struct basic_fixed_injector {
		explicit constexpr basic_fixed_injector(Source source) : source(std::move(source)) {}
		
		template<allows_construction_of<Source> S>
			requires(not std::same_as<std::remove_cvref_t<S>, Source>)
		explicit constexpr basic_fixed_injector(S&& source) : source(KANGARU5_FWD(source)) {}
		
		template<fixed_callable<N> F>
			requires(detail::injector_private::callable_with_deducer_sequence_v<F, Deducer<Source&>, std::make_index_sequence<N>>)
		constexpr auto operator()(F&& function) & -> fixed_call_result_t<F, N> {
			return expand_deducers(std::make_index_sequence<N>{}, KANGARU5_FWD(function), source);
		}
		
		template<fixed_callable<N> F>
			requires(detail::injector_private::callable_with_deducer_sequence_v<F, Deducer<Source const&>, std::make_index_sequence<N>>)
		constexpr auto operator()(F&& function) const& -> fixed_call_result_t<F, N> {
			return expand_deducers(std::make_index_sequence<N>{}, KANGARU5_FWD(function), source);
		}
		
		template<fixed_callable<N> F>
			requires(detail::injector_private::callable_with_deducer_sequence_v<F, Deducer<Source&&>, std::make_index_sequence<N>>)
		constexpr auto operator()(F&& function) && -> fixed_call_result_t<F, N> {
			return expand_deducers(std::make_index_sequence<N>{}, KANGARU5_FWD(function), std::move(source));
		}
		
		template<fixed_callable<N> F>
			requires(detail::injector_private::callable_with_deducer_sequence_v<F, Deducer<Source const&&>, std::make_index_sequence<N>>)
		constexpr auto operator()(F&& function) const&& -> fixed_call_result_t<F, N> {
			return expand_deducers(std::make_index_sequence<N>{}, KANGARU5_FWD(function), std::move(source));
		}
		
	private:
		template<std::size_t... s>
		static constexpr auto expand_deducers(std::index_sequence<s...>, auto&& function, auto&& source) -> decltype(auto) {
			using deducer = Deducer<decltype(source)>;
			return KANGARU5_NO_ADL(call_with_deducers)(KANGARU5_FWD(function), (void(s), deducer{KANGARU5_FWD(source)})...);
		}
		
		Source source;
	};
	
	template<source Source, std::size_t max>
	using fixed_injector = basic_fixed_injector<Source, basic_deducer, max>;
	
	template<source Source>
	using simple_injector = fixed_injector<Source, 1>;
	
	struct make_simple_injector_function {
		template<typename Source> requires source<std::remove_cvref_t<Source>>
		inline constexpr auto operator()(Source&& source) const -> simple_injector<deduced_source_type<Source>> {
			return simple_injector<deduced_source_type<Source>>{KANGARU5_FWD(source)};
		}
	};
	
	inline constexpr auto make_simple_injector = make_simple_injector_function{};
	
	template<std::size_t N>
	struct make_fixed_injector_function {
		template<typename Source> requires source<std::remove_cvref_t<Source>>
		inline constexpr auto operator()(Source&& source) const -> fixed_injector<deduced_source_type<Source>, N> {
			return fixed_injector<deduced_source_type<Source>, N>{KANGARU5_FWD(source)};
		}
	};
	
	template<std::size_t N>
	inline constexpr auto make_fixed_injector = make_fixed_injector_function<N>{};
	
	template<source Source, std::size_t max>
	using strict_fixed_injector = basic_fixed_injector<Source, strict_deducer, max>;
	
	template<source Source>
	using strict_simple_injector = strict_fixed_injector<Source, 1>;
	
	struct make_strict_simple_injector_function {
		template<typename Source> requires source<std::remove_cvref_t<Source>>
		inline constexpr auto operator()(Source&& source) const -> strict_simple_injector<deduced_source_type<Source>> {
			return strict_simple_injector<deduced_source_type<Source>>{KANGARU5_FWD(source)};
		}
	};
	
	inline constexpr auto make_strict_simple_injector = make_strict_simple_injector_function{};
	
	template<std::size_t N>
	struct make_strict_fixed_injector_function {
		template<typename Source> requires source<std::remove_cvref_t<Source>>
		inline constexpr auto operator()(Source&& source) const -> strict_fixed_injector<deduced_source_type<Source>, N> {
			return strict_fixed_injector<deduced_source_type<Source>, N>{KANGARU5_FWD(source)};
		}
	};
	
	template<std::size_t N>
	inline constexpr auto make_strict_fixed_injector = make_strict_fixed_injector_function<N>{};
	
	template<typename F, std::size_t max>
	concept spread_callable = forwarded_function<F> and requires {
		typename detail::injector_private::spread_parameter_sequence_impl<F, placeholder_deducer, std::make_index_sequence<max>>::type;
	};
	
	template<typename F, std::size_t max> requires spread_callable<F, max>
	using spread_call_result_t = typename detail::injector_private::spread_parameter_sequence_impl<F, placeholder_deducer, std::make_index_sequence<max>>::return_type;
	
	template<source Source, template<source_ref> typename Deducer, std::size_t max>
	struct basic_composable_spread_injector;
	
	template<source Source, template<source_ref> typename Deducer, std::size_t max>
	struct basic_spread_injector {
		explicit constexpr basic_spread_injector(Source source) : source(std::move(source)) {}
		
		template<allows_construction_of<Source> S>
			requires(not std::same_as<std::remove_cvref_t<S>, Source>)
		explicit constexpr basic_spread_injector(S&& source) : source(KANGARU5_FWD(source)) {}
		
		template<spread_callable<max> F, typename..., typename Seq = detail::injector_private::spread_parameter_sequence_t<F, placeholder_deducer, max>>
			requires(detail::injector_private::callable_with_deducer_sequence_v<F, Deducer<Source&>, Seq>)
		constexpr auto operator()(F&& function) & -> spread_call_result_t<F, detail::sequence_size<Seq>> {
			return expand_deducers(Seq{}, KANGARU5_FWD(function), source);
		}
		
		template<spread_callable<max> F, typename..., typename Seq = detail::injector_private::spread_parameter_sequence_t<F, placeholder_deducer, max>>
			requires(detail::injector_private::callable_with_deducer_sequence_v<F, Deducer<Source&&>, Seq>)
		constexpr auto operator()(F&& function) && -> spread_call_result_t<F, detail::sequence_size<Seq>> {
			return expand_deducers(Seq{}, KANGARU5_FWD(function), std::move(source));
		}
		
		template<spread_callable<max> F, typename..., typename Seq = detail::injector_private::spread_parameter_sequence_t<F, placeholder_deducer, max>>
			requires(detail::injector_private::callable_with_deducer_sequence_v<F, Deducer<Source const&>, Seq>)
		constexpr auto operator()(F&& function) const& -> spread_call_result_t<F, detail::sequence_size<Seq>> {
			return expand_deducers(Seq{}, KANGARU5_FWD(function), source);
		}
		
		template<spread_callable<max> F, typename..., typename Seq = detail::injector_private::spread_parameter_sequence_t<F, placeholder_deducer, max>>
			requires(detail::injector_private::callable_with_deducer_sequence_v<F, Deducer<Source const&&>, Seq>)
		constexpr auto operator()(F&& function) const&& -> spread_call_result_t<F, detail::sequence_size<Seq>> {
			return expand_deducers(Seq{}, KANGARU5_FWD(function), std::move(source));
		}
		
	private:
		template<std::size_t... s>
		static constexpr auto expand_deducers(std::index_sequence<s...>, auto&& function, auto&& source) -> decltype(auto) {
			using deducer = Deducer<decltype(source)>;
			return KANGARU5_NO_ADL(call_with_deducers)(KANGARU5_FWD(function), (void(s), deducer{KANGARU5_FWD(source)})...);
		}
		
		friend struct basic_composable_spread_injector<Source, Deducer, max>;
		
		Source source;
	};
	
	template<source Source>
	using fast_spread_injector = basic_spread_injector<Source, basic_deducer, 4>;
	
	template<source Source>
	using spread_injector = basic_spread_injector<Source, basic_deducer, 8>;
	
	template<source Source>
	using slow_spread_injector = basic_spread_injector<Source, basic_deducer, 16>;
	
	template<source Source>
	using optional_injector = basic_spread_injector<Source, basic_deducer, 1>;
	
	// TODO: Should we constrain?
	template<template<typename> typename Deducer, std::size_t max>
	struct make_basic_spread_injector_function {
		template<forwarded_source Source>
		inline constexpr auto operator()(Source&& source) const -> basic_spread_injector<deduced_source_type<Source>, Deducer, max> {
			return basic_spread_injector<deduced_source_type<Source>, Deducer, max>{
				KANGARU5_FWD(source)
			};
		}
	};
	
	template<template<typename> typename Deducer, std::size_t max>
	inline constexpr auto make_basic_spread_injector = make_basic_spread_injector_function<Deducer, max>{};
	
	using make_fast_spread_injector_function = make_basic_spread_injector_function<basic_deducer, 4>;
	using make_spread_injector_function = make_basic_spread_injector_function<basic_deducer, 8>;
	using make_slow_spread_injector_function = make_basic_spread_injector_function<basic_deducer, 16>;
	using make_optional_injector_function = make_basic_spread_injector_function<basic_deducer, 1>;
	
	inline constexpr auto make_fast_spread_injector = make_fast_spread_injector_function{};
	inline constexpr auto make_spread_injector = make_spread_injector_function{};
	inline constexpr auto make_slow_spread_injector = make_slow_spread_injector_function{};
	inline constexpr auto make_optional_injector = make_optional_injector_function{};
	
	template<source Source>
	using strict_fast_spread_injector = basic_spread_injector<Source, strict_deducer, 4>;
	
	template<source Source>
	using strict_spread_injector = basic_spread_injector<Source, strict_deducer, 8>;
	
	template<source Source>
	using strict_slow_spread_injector = basic_spread_injector<Source, strict_deducer, 16>;
	
	template<source Source>
	using strict_optional_injector = basic_spread_injector<Source, strict_deducer, 1>;
	
	using make_strict_fast_spread_injector_function = make_basic_spread_injector_function<strict_deducer, 4>;
	using make_strict_spread_injector_function = make_basic_spread_injector_function<strict_deducer, 8>;
	using make_strict_slow_spread_injector_function = make_basic_spread_injector_function<strict_deducer, 16>;
	using make_strict_optional_injector_function = make_basic_spread_injector_function<strict_deducer, 1>;
	
	inline constexpr auto make_strict_spread_injector = make_strict_spread_injector_function{};
	inline constexpr auto make_strict_slow_spread_injector = make_strict_slow_spread_injector_function{};
	inline constexpr auto make_strict_fast_spread_injector = make_strict_fast_spread_injector_function{};
	
	template<source Source, template<source_ref> typename Deducer, std::size_t max>
	struct basic_composable_spread_injector {
		explicit constexpr basic_composable_spread_injector(Source source) : source(std::move(source)) {}
		explicit constexpr basic_composable_spread_injector(basic_spread_injector<Source, Deducer, max> injector) : source(std::move(injector).source) {}
		
		template<allows_construction_of<Source> S>
			requires(not std::same_as<std::remove_cvref_t<S>, Source>)
		explicit constexpr basic_composable_spread_injector(S&& source) : source(KANGARU5_FWD(source)) {}
		
		template<spread_callable<max> F, typename..., typename Seq = detail::injector_private::composable_spread_sequence_t<F, Deducer<Source&>, max>>
			requires(detail::injector_private::callable_with_deducer_sequence_v<F, Deducer<Source&>, Seq>)
		constexpr auto operator()(F&& function) & -> spread_call_result_t<F, detail::sequence_size<Seq>> {
			return expand_deducers(Seq{}, KANGARU5_FWD(function), source);
		}
		
		template<spread_callable<max> F, typename..., typename Seq = detail::injector_private::composable_spread_sequence_t<F, Deducer<Source&&>, max>>
			requires(detail::injector_private::callable_with_deducer_sequence_v<F, Deducer<Source&&>, Seq>)
		constexpr auto operator()(F&& function) && -> spread_call_result_t<F, detail::sequence_size<Seq>> {
			return expand_deducers(Seq{}, KANGARU5_FWD(function), std::move(source));
		}
		
		template<spread_callable<max> F, typename..., typename Seq = detail::injector_private::composable_spread_sequence_t<F, Deducer<Source const&>, max>>
			requires(detail::injector_private::callable_with_deducer_sequence_v<F, Deducer<Source const&>, Seq>)
		constexpr auto operator()(F&& function) const& -> spread_call_result_t<F, detail::sequence_size<Seq>> {
			return expand_deducers(Seq{}, KANGARU5_FWD(function), source);
		}
		
		template<spread_callable<max> F, typename..., typename Seq = detail::injector_private::composable_spread_sequence_t<F, Deducer<Source const&&>, max>>
			requires(detail::injector_private::callable_with_deducer_sequence_v<F, Deducer<Source const&&>, Seq>)
		constexpr auto operator()(F&& function) const&& -> spread_call_result_t<F, detail::sequence_size<Seq>> {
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
	
	template<source Source>
	using fast_composable_spread_injector = basic_composable_spread_injector<Source, basic_deducer, 4>;
	
	template<source Source>
	using composable_spread_injector = basic_composable_spread_injector<Source, basic_deducer, 8>;
	
	template<source Source>
	using slow_composable_spread_injector = basic_composable_spread_injector<Source, basic_deducer, 16>;
	
	template<source Source>
	using composable_optional_injector = basic_composable_spread_injector<Source, basic_deducer, 1>;
	
	template<template<typename> typename Deducer, std::size_t max>
	struct make_basic_composable_spread_injector_function {
		template<forwarded_source Source>
		inline constexpr auto operator()(Source&& source) const -> basic_composable_spread_injector<deduced_source_type<Source>, Deducer, max> {
			return basic_composable_spread_injector<deduced_source_type<Source>, Deducer, max>{
				KANGARU5_FWD(source)
			};
		}
	};
	
	template<template<typename> typename Deducer, std::size_t max>
	inline constexpr auto make_basic_composable_spread_injector = make_basic_composable_spread_injector_function<Deducer, max>{};
	
	using make_fast_composable_spread_injector_function = make_basic_composable_spread_injector_function<basic_deducer, 4>;
	using make_composable_spread_injector_function = make_basic_composable_spread_injector_function<basic_deducer, 8>;
	using make_slow_composable_spread_injector_function = make_basic_composable_spread_injector_function<basic_deducer, 16>;
	using make_composable_optional_injector_function = make_basic_composable_spread_injector_function<basic_deducer, 1>;
	
	inline constexpr auto make_fast_composable_spread_injector = make_fast_composable_spread_injector_function{};
	inline constexpr auto make_composable_spread_injector = make_composable_spread_injector_function{};
	inline constexpr auto make_slow_composable_spread_injector = make_slow_composable_spread_injector_function{};
	inline constexpr auto make_composable_optional_injector = make_optional_injector_function{};
	
	template<source Source>
	using strict_fast_composable_spread_injector = basic_composable_spread_injector<Source, strict_deducer, 4>;
	
	template<source Source>
	using strict_composable_spread_injector = basic_composable_spread_injector<Source, strict_deducer, 8>;
	
	template<source Source>
	using strict_slow_composable_spread_injector = basic_composable_spread_injector<Source, strict_deducer, 16>;
	
	template<source Source>
	using strict_composable_optional_injector = basic_composable_spread_injector<Source, strict_deducer, 1>;
	
	using make_strict_fast_composable_spread_injector_function = make_basic_composable_spread_injector_function<strict_deducer, 4>;
	using make_strict_composable_spread_injector_function = make_basic_composable_spread_injector_function<strict_deducer, 8>;
	using make_strict_slow_composable_spread_injector_function = make_basic_composable_spread_injector_function<strict_deducer, 16>;
	using make_composable_strict_optional_injector_function = make_basic_composable_spread_injector_function<strict_deducer, 1>;
	
	inline constexpr auto make_strict_composable_spread_injector = make_strict_composable_spread_injector_function{};
	inline constexpr auto make_strict_slow_composable_spread_injector = make_strict_slow_composable_spread_injector_function{};
	inline constexpr auto make_strict_fast_composable_spread_injector = make_strict_fast_composable_spread_injector_function{};
	inline constexpr auto make_strict_optional_injector = make_strict_optional_injector_function{};
	
	template<injector Injector1, injector Injector2>
	struct concatenated_injector {
		// TODO: Support immovable sources
		explicit constexpr concatenated_injector(Injector1 injector1, Injector2 injector2) noexcept :
			injector1{std::move(injector1)}, injector2{std::move(injector2)} {}
		
		constexpr static auto call_function(auto&& function, deducer auto... deduce_first) {
			// Workaround for clang bug: https://github.com/llvm/llvm-project/issues/61589
			using helper = decltype_helper<decltype(function), decltype(deduce_first)...>;
			return [&function, deduce_first...](deducer auto... deduce_second) -> decltype(std::declval<helper>()(deduce_second...)) {
				return KANGARU5_FWD(function)(detail::decay_copy(deduce_first)..., deduce_second...);
			};
		}
		
		template<typename Injector, typename Function>
		struct inner_injector {
			Injector injector;
			Function function;
			
			constexpr auto operator()(deducer auto... deduce_first) -> decltype(KANGARU5_FWD(injector)(call_function(KANGARU5_FWD(function), deduce_first...))) {
				return KANGARU5_FWD(injector)(call_function(KANGARU5_FWD(function), deduce_first...));
			}
		};
		
		template<typename F>
		constexpr auto operator()(F&& function) & -> decltype(std::declval<Injector1&>()(inner_injector<Injector2&, F&&>{std::declval<Injector2&>(), KANGARU5_FWD(function)})) {
			return injector1(inner_injector<Injector2&, F&&>{injector2, KANGARU5_FWD(function)});
		}
		
		template<typename F>
		constexpr auto operator()(F&& function) const& -> decltype(std::declval<Injector1 const&>()(inner_injector<Injector2 const&, F&&>{std::declval<Injector2 const&>(), KANGARU5_FWD(function)})) {
			return injector1(inner_injector<Injector2 const&, F&&>{injector2, KANGARU5_FWD(function)});
		}
		
		template<typename F>
		constexpr auto operator()(F&& function) && -> decltype(std::declval<Injector1&&>()(inner_injector<Injector2&&, F&&>{std::declval<Injector2&&>(), KANGARU5_FWD(function)})) {
			return std::move(injector1)(inner_injector<Injector2&&, F&&>{std::move(injector2), KANGARU5_FWD(function)});
		}
		
		template<typename F>
		constexpr auto operator()(F&& function) const&& -> decltype(std::declval<Injector1 const&&>()(inner_injector<Injector2 const&&, F&&>{std::declval<Injector2 const&&>(), KANGARU5_FWD(function)})) {
			return std::move(injector1)(inner_injector<Injector2 const&&, F&&>{std::move(injector2), KANGARU5_FWD(function)});
		}
		
	private:
		template<typename F, typename... DeduceFirst>
		struct decltype_helper {
			template<typename... Args>
			auto operator()(Args...) -> decltype(std::declval<F>()(std::declval<DeduceFirst>()..., std::declval<Args>()...));
		};
		
		Injector1 injector1;
		Injector2 injector2;
	};
	
	template<forwarded_injector Injector1, forwarded_injector... Injectors>
	inline constexpr auto concat(Injector1&& first, Injectors&&... rest) {
		if constexpr (sizeof...(rest) > 1) {
			return concatenated_injector{KANGARU5_FWD(first), KANGARU5_NO_ADL(concat)(KANGARU5_FWD(rest)...)};
		} else {
			return concatenated_injector{KANGARU5_FWD(first), KANGARU5_FWD(rest)...};
		}
	}
	
	template<function_object Function, function_object MakeInjector>
	struct call_with_injector {
	private:
		template<injectable T, forwarded<Function> F>
		struct template_call {
			KANGARU5_NO_UNIQUE_ADDRESS
			F&& func;
			
			template<deducer... Deducers>
			constexpr auto operator()(Deducers... deduce) const
				-> call_result_t<F&&, exclude_deducer<decltype(deduce), T>...>
			// TODO: It seems we need to check the return type here but it's a bit unclear why.
			//       Skipping this check or putting this check anywhere else completely fails.
			requires(
				callable_returns<
					T,
					F&&,
					exclude_deducer<decltype(deduce), T>...
				>
			) {
				return KANGARU5_FWD(func)(KANGARU5_NO_ADL(exclude_deduction<T>)(deduce)...);
			}
			
			// TODO: We can't enforce exclude deducer properly if we want to generally call the template
			//
			// constexpr auto operator()(deducer auto... deduce) const -> decltype(auto)
			// requires callable_template_1t<
			// 	F&&,
			// 	T,
			// 	exclude_deducer<decltype(deduce), T>...
			// > {
			// 	return KANGARU5_FWD(func).template operator()<T>(KANGARU5_NO_ADL(exclude_deduction<T>)(deduce)...);
			// }
		};
		
	public:
		constexpr call_with_injector()
			requires(std::default_initializable<Function> and std::default_initializable<MakeInjector>) :
			function{},
			make_injector{} {}
		
		explicit constexpr call_with_injector(Function function)
			requires(std::default_initializable<MakeInjector>) :
			function{std::move(function)},
			make_injector{} {}
		
		constexpr call_with_injector(Function function, MakeInjector make_injector) :
			function{std::move(function)},
			make_injector{std::move(make_injector)} {}
		
		template<forwarded_source Source> requires(callable<call_result_t<MakeInjector const&, fwd_ref_result_t<Source&&>>, Function&>)
		constexpr auto operator()(Source&& source) & -> call_result_t<call_result_t<MakeInjector const&, fwd_ref_result_t<Source&&>>, Function&> {
			return std::as_const(make_injector)(KANGARU5_NO_ADL(fwd_ref)(KANGARU5_FWD(source)))(function);
		}
		
		template<forwarded_source Source> requires(callable<call_result_t<MakeInjector const&, fwd_ref_result_t<Source&&>>, Function&&>)
		constexpr auto operator()(Source&& source) && -> call_result_t<call_result_t<MakeInjector const&, fwd_ref_result_t<Source&&>>, Function&&> {
			return std::as_const(make_injector)(KANGARU5_NO_ADL(fwd_ref)(KANGARU5_FWD(source)))(std::move(function));
		}
		
		template<forwarded_source Source> requires(callable<call_result_t<MakeInjector const&, fwd_ref_result_t<Source&&>>, Function const&>)
		constexpr auto operator()(Source&& source) const& -> call_result_t<call_result_t<MakeInjector const&, fwd_ref_result_t<Source&&>>, Function const&> {
			return std::as_const(make_injector)(KANGARU5_NO_ADL(fwd_ref)(KANGARU5_FWD(source)))(function);
		}
		
		template<forwarded_source Source> requires(callable<call_result_t<MakeInjector const&, fwd_ref_result_t<Source&&>>, Function const&&>)
		constexpr auto operator()(Source&& source) const&& -> call_result_t<call_result_t<MakeInjector const&, fwd_ref_result_t<Source&&>>, Function const&&> {
			return std::as_const(make_injector)(KANGARU5_NO_ADL(fwd_ref)(KANGARU5_FWD(source)))(std::move(function));
		}
		
		template<injectable T, forwarded_source Source> requires(callable<call_result_t<MakeInjector const&, fwd_ref_result_t<Source&&>>, template_call<T, Function&>>)
		constexpr auto operator()(Source&& source) & -> T {
			return std::as_const(make_injector)(KANGARU5_NO_ADL(fwd_ref)(KANGARU5_FWD(source)))(template_call<T, Function&>{function});
		}
		
		template<injectable T, forwarded_source Source> requires(callable<call_result_t<MakeInjector const&, fwd_ref_result_t<Source&&>>, template_call<T, Function&&>>)
		constexpr auto operator()(Source&& source) && -> T {
			return std::as_const(make_injector)(KANGARU5_NO_ADL(fwd_ref)(KANGARU5_FWD(source)))(template_call<T, Function&&>{std::move(function)});
		}
		
		template<injectable T, forwarded_source Source> requires(callable<call_result_t<MakeInjector const&, fwd_ref_result_t<Source&&>>, template_call<T, Function const&>>)
		constexpr auto operator()(Source&& source) const& -> T {
			return std::as_const(make_injector)(KANGARU5_NO_ADL(fwd_ref)(KANGARU5_FWD(source)))(template_call<T, Function const&>{function});
		}
		
		template<injectable T, forwarded_source Source> requires(callable<call_result_t<MakeInjector const&, fwd_ref_result_t<Source&&>>, template_call<T, Function const&&>>)
		constexpr auto operator()(Source&& source) const&& -> T {
			return std::as_const(make_injector)(KANGARU5_NO_ADL(fwd_ref)(KANGARU5_FWD(source)))(template_call<T, Function const&&>{std::move(function)});
		}
		
	private:
		KANGARU5_NO_UNIQUE_ADDRESS
		Function function;
		
		KANGARU5_NO_UNIQUE_ADDRESS
		MakeInjector make_injector;
	};
} // namespace kangaru

#include "undef.hpp"

#endif // KANGARU5_DETAIL_INJECTOR_HPP
