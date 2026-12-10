#ifndef KANGARU5_DETAIL_COMPATIBILITY_V4_INJECTOR_HPP
#define KANGARU5_DETAIL_COMPATIBILITY_V4_INJECTOR_HPP

#include "utility.hpp"

#ifndef KANGARU5_MODULES
#include "../constructor.hpp"
#include "../concepts.hpp"
#include "../injector.hpp"
#endif

#include "../define.hpp"

namespace kangaru::v4_compat::detail {
	template<reference Function, reference... Args>
	struct inject_with_additional_args_function_impl {
		Function function;
		std::tuple<Args...> args;
		
		template<deducer... Deducers> requires(callable<Function, Deducers..., Args...>)
		constexpr auto operator()(Deducers... deduce) const -> decltype(auto) {
			return std::apply([&](Args... args) -> decltype(auto) {
				return KANGARU5_FWD(function)(deduce..., KANGARU5_FWD(args)...);
			}, std::move(args));
		}
	};
	
	struct inject_with_additional_args_function {
		template<forwarded_injector Injector, forwarded_function Function, typename... Args>
			requires(callable<Injector&&, inject_with_additional_args_function_impl<Function&&, Args&&...>>)
		constexpr auto operator()(Injector&& inject, Function&& function, Args&&... args) const -> call_result_t<Injector&&, inject_with_additional_args_function_impl<Function&&, Args&&...>> {
			return inject(inject_with_additional_args_function_impl<Function&&, Args&&...>{
				KANGARU5_FWD(function),
				std::forward_as_tuple(KANGARU5_FWD(args)...)
			});
		}
	};
	
	template<typename Injector, typename Function, typename... Args>
	concept inject_with_additional_args_callable =
		    forwarded_function<Function>
		and forwarded_injector<Injector>
		and callable<inject_with_additional_args_function, Injector&&, Function&&, Args&&...>;
	
	template<forwarded_injector Injector, forwarded_function Function, typename... Args>
	using inject_with_additional_args_result_t =
		call_result_t<inject_with_additional_args_function, Injector&&, Function&&, Args&&...>;
	
	template<forwarded_injector Injector, forwarded_function Function, typename... Args>
		requires(inject_with_additional_args_callable<Injector&&, Function&&, Args&&...>)
	auto inject_with_additional_args(Injector&& inject, Function&& function, Args&&... args) -> inject_with_additional_args_result_t<Injector&&, Function&&, Args&&...> {
		return inject_with_additional_args_function{}(KANGARU5_FWD(inject), KANGARU5_FWD(function), KANGARU5_FWD(args)...);
	}
	
	template<unqualified_object Type>
	struct inject_constructor_with_additional_args_function {
		template<forwarded_injector Injector, typename... Args>
			requires(callable<Injector&&, inject_with_additional_args_function_impl<constructor_function<Type>&&, Args&&...>>)
		constexpr auto operator()(Injector&& inject, Args&&... args) const -> Type {
			return inject(inject_with_additional_args_function_impl<constructor_function<Type>&&, Args&&...>{
				constructor_function<Type>{},
				std::forward_as_tuple(KANGARU5_FWD(args)...)
			});
		}
	};
	
	template<typename Type, typename Injector, typename... Args>
	concept inject_constructor_with_additional_args_callable =
		    unqualified_object<Type>
		and forwarded_injector<Injector>
		and callable<inject_constructor_with_additional_args_function<Type>, Injector&&, Args&&...>;
	
	template<unqualified_object Type, forwarded_injector Injector, typename... Args>
		requires(inject_constructor_with_additional_args_callable<Type, Injector&&, Args&&...>)
	auto inject_constructor_with_additional_args(Injector&& inject, Args&&... args) -> Type {
		return inject_constructor_with_additional_args_function<Type>{}(KANGARU5_FWD(inject), KANGARU5_FWD(args)...);
	}
	
	template<typename Function, std::size_t max, typename...>
	struct service_injection_sequence {};
	
	template<typename Function, std::size_t max, typename... Args>
		requires(sizeof...(Args) < max and callable<Function, Args...>)
	struct service_injection_sequence<Function, max, Args...> {
		using type = std::index_sequence_for<Args...>;
		using return_type = decltype(
			std::declval<Function>()(
				std::declval<Args>()...
			)
		);
	};
	
	template<typename Function, std::size_t max, typename... Args>
		requires(sizeof...(Args) < max and not callable<Function, Args...>)
	struct service_injection_sequence<Function, max, Args...> :
		service_injection_sequence<Function, max, placeholder_deducer, Args...> {};
	
	template<typename F, std::size_t max>
	using service_injection_sequence_t = typename service_injection_sequence<F, max>::type;
	
	template<typename F, std::size_t max>
	using service_injection_return_type_t = typename service_injection_sequence<F, max>::return_type;
	
	template<typename F, kangaru::deducer Deducer, typename>
	inline constexpr auto callable_with_deducer_sequence_v = false;
	
	template<typename F, std::size_t... S, kangaru::deducer Deducer>
	inline constexpr auto callable_with_deducer_sequence_v<F, Deducer, std::index_sequence<S...>> =
		callable_with_deducers<F, detail::expand<Deducer, S>...>;
}

KANGARU5_EXPORT namespace kangaru::v4_compat {
	template<source Source, template<source_ref> typename Deducer, std::size_t max>
	struct basic_service_injector {
		explicit constexpr basic_service_injector(Source source) : source(std::move(source)) {}
		
		template<allows_construction_of<Source> S>
			requires(not std::same_as<std::remove_cvref_t<S>, Source>)
		explicit constexpr basic_service_injector(S&& source) : source(KANGARU5_FWD(source)) {}
		
		
		template<typename F, typename..., typename Seq = detail::service_injection_sequence_t<F, max>>
		constexpr auto operator()(F&& function) & -> detail::service_injection_return_type_t<F, max> requires detail::callable_with_deducer_sequence_v<F, Deducer<Source&>, Seq> {
			return expand_deducers(Seq{}, KANGARU5_FWD(function), source);
		}
		
		template<typename F, typename..., typename Seq = detail::service_injection_sequence_t<F, max>>
		constexpr auto operator()(F&& function) && -> detail::service_injection_return_type_t<F, max> requires detail::callable_with_deducer_sequence_v<F, Deducer<Source&&>, Seq> {
			return expand_deducers(Seq{}, KANGARU5_FWD(function), std::move(source));
		}
		
		template<typename F, typename..., typename Seq = detail::service_injection_sequence_t<F, max>>
		constexpr auto operator()(F&& function) const& -> detail::service_injection_return_type_t<F, max> requires detail::callable_with_deducer_sequence_v<F, Deducer<Source const&>, Seq> {
			return expand_deducers(Seq{}, KANGARU5_FWD(function), source);
		}
		
		template<typename F, typename..., typename Seq = detail::service_injection_sequence_t<F, max>>
		constexpr auto operator()(F&& function) const&& -> detail::service_injection_return_type_t<F, max> requires detail::callable_with_deducer_sequence_v<F, Deducer<Source const&&>, Seq> {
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
	
	template<template<typename> typename Deducer, std::size_t max>
	struct make_basic_service_injector_function {
		template<forwarded_source Source>
		inline constexpr auto operator()(Source&& source) const -> basic_service_injector<deduced_source_type<Source>, Deducer, max> {
			return basic_service_injector<deduced_source_type<Source>, Deducer, max>{
				KANGARU5_FWD(source)
			};
		}
	};
	
	template<template<typename> typename Deducer, std::size_t max>
	inline constexpr auto make_basic_service_injector = make_basic_service_injector_function<Deducer, max>{};
	
	using make_service_injector_function = make_basic_service_injector_function<basic_deducer, 16>;
	inline constexpr auto make_service_injector = make_service_injector_function{};
}


#include "../undef.hpp"

#endif // KANGARU5_DETAIL_COMPATIBILITY_V4_INJECTOR_HPP
