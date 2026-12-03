#ifndef KANGARU5_COMPATIBILITY_V4_HPP
#define KANGARU5_COMPATIBILITY_V4_HPP

#include "kangaru.hpp"

#include "detail/define.hpp"

// TODO: Remove references to unexported symbols
namespace kangaru::v4_compat::detail {
	using kangaru::detail::call_result_t;
	using kangaru::detail::expand;
	using kangaru::detail::forward_like_t;
	using kangaru::detail::conditional_t;
	using kangaru::detail::is_specialisation_of_v;
}

namespace kangaru::v4_compat::kgr {
	struct in_place_t {} constexpr in_place{};
	
	struct single {
		single() = default;
		single(single const&) = delete;
		single(single&&) = default;
		auto operator=(single const&) -> single& = delete;
		auto operator=(single&&) -> single& = default;
	};
	
	struct polymorphic {};
	struct final {};
	struct supplied {};
	struct abstract : polymorphic, single {};
	
	template<typename T>
	struct defaults_to {
		using default_service = T;
	};
	
	template<typename... Types>
	struct overrides : polymorphic {
		using parent_types = kangaru::override_type_list<Types...>;
	};
}

namespace kangaru::v4_compat::kgr {
	struct service_not_found : exception {};
	
	struct supplied_not_found : service_not_found {
		inline char const* what() const noexcept override {
			return "No instance found for the requested supplied service";
		}
	};
	
	struct abstract_not_found : service_not_found {
		inline char const* what() const noexcept override {
			return "No instance found for the requested abstract service";
		}
	};
}

namespace kangaru::v4_compat::detail {
	template<typename T>
	concept v4_source = object<T> and not std::is_polymorphic_v<T> and requires(T source) {
		{ source.forward() } -> different_from<void>;
	};
	
	template<typename Service>
	concept service_with_second_step = requires{
		typename Service::autocall_functions;
		typename Service::map;
	};
}

namespace kangaru::v4_compat::detail {
	[[noreturn]]
	auto unimplemented_noreturn() -> void;
	
	template<v4_source>
	struct parent_types_or_empty {
		using type = kangaru::override_type_list<>;
	};
	
	template<v4_source Service>
		requires(requires{ typename Service::parent_types; })
	struct parent_types_or_empty<Service> {
		using type = typename Service::parent_types;
	};
	
	template<v4_source T>
	using parent_types_or_empty_t = typename parent_types_or_empty<T>::type;
	
	template<v4_source Service>
	struct default_or_service {
		using type = Service;
	};
	
	template<v4_source Service>
		requires(requires{ typename Service::default_service; })
	struct default_or_service<Service> {
		using type = typename Service::default_service;
	};
	
	template<v4_source Service>
	using default_or_service_t = typename default_or_service<Service>::type;
}

namespace kangaru::v4_compat::detail {
	template<typename T, typename... Args>
	concept v4_source_construct_callable = requires(Args&&... args) {
		{ T::construct(KANGARU5_FWD(args)...) } -> different_from<void>;
	};
	
	template<typename T, typename... Args>
	concept default_constructible_emplaceable =
		    std::default_initializable<T>
		and requires(T& v4source, Args&&... args) {
			{ v4source.emplace(KANGARU5_FWD(args)...) } -> std::same_as<void>;
		};
	
	template<typename T, typename... Args>
	using construct_result_t = decltype(T::construct(std::declval<Args>()...));
	
	template<typename T, typename ConstructResult>
	inline constexpr auto constructible_via_emplace_only = false;
	
	template<typename T, typename... Args>
	inline constexpr auto constructible_via_emplace_only<T, std::tuple<Args...>> =
		    (... and (not deducer<std::remove_cvref_t<Args>>))
		and not std::constructible_from<T, kgr::in_place_t, Args&&...>
		and default_constructible_emplaceable<T, Args&&...>;
	
	template<typename T, typename ConstructResult>
	inline constexpr auto constructible_with_construct_result = false;
	
	template<typename T, typename... Args>
	inline constexpr auto constructible_with_construct_result<T, std::tuple<Args...>> =
		    (... and (not deducer<std::remove_cvref_t<Args>>))
		and std::constructible_from<T, kgr::in_place_t, Args&&...>;
	
	template<unqualified_object T, typename... Args>
		requires(constructible_with_construct_result<T, construct_result_t<T, Args&&...>>)
	constexpr auto v4_constructor(Args&&... args) -> T {
		auto injected = T::construct(KANGARU5_FWD(args)...);
		
		return std::apply([]<typename... A>(A&&... a) -> T {
			return T(kgr::in_place, KANGARU5_FWD(a)...);
		}, std::move(injected));
	}
	
	template<unqualified_object T, typename... Args>
		requires(constructible_via_emplace_only<T, construct_result_t<T, Args&&...>>)
	constexpr auto v4_constructor_emplace(T& service, Args&&... args) -> void {
		auto injected = T::construct(KANGARU5_FWD(args)...);
		
		std::apply([&service]<typename... A>(A&&... a) -> void {
			service.emplace(KANGARU5_FWD(a)...);
		}, std::move(injected));
	}
	
	struct autocall_second_step;
	
	template<typename V4Source>
	struct v4_source_wrapper {
		template<typename... Args>
			requires(
				    not std::derived_from<V4Source, kgr::abstract>
				and (... and not_self<Args, v4_source_wrapper>)
				and constructible_with_construct_result<V4Source, construct_result_t<V4Source, Args&&...>>
			)
		explicit(sizeof...(Args) == 1) constexpr v4_source_wrapper(Args&&... args) : v4_source(KANGARU5_NO_ADL(v4_constructor<V4Source>)(KANGARU5_FWD(args)...)) {}
		
		template<typename... Args>
			requires(
				    not std::derived_from<V4Source, kgr::abstract>
				and (... and not_self<Args, v4_source_wrapper>)
				and constructible_via_emplace_only<V4Source, construct_result_t<V4Source, Args&&...>>
			)
		explicit(sizeof...(Args) == 1) constexpr v4_source_wrapper(Args&&... args) : v4_source() {
			v4_constructor_emplace(v4_source, KANGARU5_FWD(args)...);
		}
		
		template<injectable T, forwarded<v4_source_wrapper> Self>
		constexpr KANGARU5_PROVIDE_FUNCTION_FRIEND auto provide(KANGARU5_PROVIDE_FUNCTION_THIS Self&& source) -> decltype(KANGARU5_FWD(source).v4_source.forward()) {
			if constexpr (std::derived_from<V4Source, kgr::abstract>) {
				throw kgr::abstract_not_found{};
			} else {
				return KANGARU5_FWD(source).v4_source.forward();
			}
		}
		
		constexpr auto v4_service() & -> V4Source& {
			return v4_source;
		}
		
		constexpr auto v4_service() && -> V4Source&& {
			return std::move(v4_source);
		}
		
		constexpr auto v4_service() const& -> V4Source const& {
			return v4_source;
		}
		
		constexpr auto v4_service() const&& -> V4Source const&& {
			return std::move(v4_source);
		}
		
	private:
		V4Source v4_source;
		
		template<detail::v4_source S>
		friend auto attribute(allow_empty_injection<v4_source_wrapper<S>>) -> std::true_type;
		
		template<detail::v4_source S>
		friend auto attribute(allow_runtime_caching<v4_source_wrapper<S>>) -> std::bool_constant<std::derived_from<S, kgr::single>>;
		
		template<detail::v4_source S>
		friend auto attribute(assume_runtime_cached<v4_source_wrapper<S>>) -> std::bool_constant<std::derived_from<S, kgr::abstract> or std::derived_from<S, kgr::supplied>>;
		
		template<detail::v4_source S>
			requires(service_with_second_step<S>)
		friend auto attribute(second_step_init<v4_source_wrapper<S>>) -> autocall_second_step;
	};
	
	template<source Source>
	struct with_v4_source_wrapper {
		template<injectable T, forwarded<with_v4_source_wrapper> Self>
			requires(v4_source<std::remove_cvref_t<T>> and wrapping_source_of<Self, T>)
		constexpr KANGARU5_PROVIDE_FUNCTION_FRIEND auto provide(KANGARU5_PROVIDE_FUNCTION_THIS Self&& source) -> T {
			if constexpr (reference<T>) {
				return kangaru::provide<detail::forward_like_t<T, v4_source_wrapper<std::remove_cvref_t<T>>>>(KANGARU5_FWD(source).source).v4_service();
			} else {
				return kangaru::provide<v4_source_wrapper<T>>(KANGARU5_FWD(source).source).v4_service();
			}
		}
		
		Source source;
	};
	
	template<typename T>
	struct v4_source_wrapper_type {};
	
	template<typename T>
	struct v4_source_wrapper_type<v4_source_wrapper<T>> {
		using type = T;
	};
	
	template<typename T>
	using v4_source_wrapper_type_t = typename v4_source_wrapper_type<T>::type;
	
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
	struct v4_parameter_dependency_sequence {};
	
	template<typename Function, std::size_t max, typename... Args>
		requires(sizeof...(Args) < max and callable<Function, Args...>)
	struct v4_parameter_dependency_sequence<Function, max, Args...> {
		using type = std::index_sequence_for<Args...>;
		using return_type = decltype(
			std::declval<Function>()(
				std::declval<Args>()...
			)
		);
	};
	
	template<typename Function, std::size_t max, typename... Args>
		requires(sizeof...(Args) < max and not callable<Function, Args...>)
	struct v4_parameter_dependency_sequence<Function, max, Args...> :
		v4_parameter_dependency_sequence<Function, max, placeholder_deducer, Args...> {};
	
	template<typename F, std::size_t max>
	using v4_parameter_dependency_sequence_t = typename v4_parameter_dependency_sequence<F, max>::type;
	
	template<typename F, std::size_t max>
	using v4_dependency_return_type_t = typename v4_parameter_dependency_sequence<F, max>::return_type;
	
	template<typename F, kangaru::deducer Deducer, typename>
	inline constexpr auto callable_with_deducer_sequence_v = false;
	
	template<typename F, std::size_t... S, kangaru::deducer Deducer>
	inline constexpr auto callable_with_deducer_sequence_v<F, Deducer, std::index_sequence<S...>> =
		callable_with_deducers<F, detail::expand<Deducer, S>...>;
	
	template<source Source, template<source_ref> typename Deducer, std::size_t max>
	struct basic_v4_source_injector {
		explicit constexpr basic_v4_source_injector(Source source) : source(std::move(source)) {}
		
		template<allows_construction_of<Source> S>
			requires(not std::same_as<std::remove_cvref_t<S>, Source>)
		explicit constexpr basic_v4_source_injector(S&& source) : source(KANGARU5_FWD(source)) {}
		
		
		template<typename F, typename..., typename Seq = v4_parameter_dependency_sequence_t<F, max>>
		constexpr auto operator()(F&& function) & -> v4_dependency_return_type_t<F, max> requires callable_with_deducer_sequence_v<F, Deducer<Source&>, Seq> {
			return expand_deducers(Seq{}, KANGARU5_FWD(function), source);
		}
		
		template<typename F, typename..., typename Seq = v4_parameter_dependency_sequence_t<F, max>>
		constexpr auto operator()(F&& function) && -> v4_dependency_return_type_t<F, max> requires callable_with_deducer_sequence_v<F, Deducer<Source&&>, Seq> {
			return expand_deducers(Seq{}, KANGARU5_FWD(function), std::move(source));
		}
		
		template<typename F, typename..., typename Seq = v4_parameter_dependency_sequence_t<F, max>>
		constexpr auto operator()(F&& function) const& -> v4_dependency_return_type_t<F, max> requires callable_with_deducer_sequence_v<F, Deducer<Source const&>, Seq> {
			return expand_deducers(Seq{}, KANGARU5_FWD(function), source);
		}
		
		template<typename F, typename..., typename Seq = v4_parameter_dependency_sequence_t<F, max>>
		constexpr auto operator()(F&& function) const&& -> v4_dependency_return_type_t<F, max> requires callable_with_deducer_sequence_v<F, Deducer<Source const&&>, Seq> {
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
	struct make_basic_v4_source_injector_function {
		template<forwarded_source Source>
		inline constexpr auto operator()(Source&& source) const -> basic_v4_source_injector<deduced_source_type<Source>, Deducer, max> {
			return basic_v4_source_injector<deduced_source_type<Source>, Deducer, max>{
				KANGARU5_FWD(source)
			};
		}
	};
	
	template<template<typename> typename Deducer, std::size_t max>
	inline constexpr auto make_basic_v4_source_injector = make_basic_v4_source_injector_function<Deducer, max>{};
	
	using make_v4_source_injector_function = make_basic_v4_source_injector_function<basic_deducer, 16>;
	inline constexpr auto make_v4_source_injector = make_v4_source_injector_function{};
}

namespace kangaru::v4_compat::kgr {
	template<typename T>
	using service_type = decltype(std::declval<T>().forward());
}

namespace kangaru::v4_compat::detail {
	template<typename Service>
	struct polymorphic_v4_source : any_source_of_ref<kgr::service_type<Service>> {
		using any_source_of_ref<kgr::service_type<Service>>::any_source_of_ref;
		
		explicit polymorphic_v4_source(kangaru::any_source_of_one_ref const& source) noexcept :
			any_source_of_ref<kgr::service_type<Service>>{source} {}
		
		constexpr auto provide() -> kgr::service_type<Service> {
			return kangaru::provide<kgr::service_type<Service>>(static_cast<any_source_of_ref<kgr::service_type<Service>>&>(*this));
		}
	};
}

// service map
namespace kangaru::v4_compat::kgr {
	template<typename M = void>
	struct map_t {};
	
	template<typename...>
	struct map {};
}

namespace kangaru::v4_compat::detail::service_map_impl {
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
	
	template<injectable Type>
	struct converting_placeholder_source {
		template<injectable T>
			requires(
				    std::same_as<std::remove_cvref_t<Type>, std::remove_cvref_t<T>>
				and (
					   std::convertible_to<Type, T>
					or std::convertible_to<Type&&, T>
				)
			)
		auto provide() const -> T;
	};
	
	template<typename Map>
	struct map_type_source {
		template<injectable T> requires(std::same_as<kgr::map_t<Map>, T>)
		auto provide() const -> T;
	};
	
	template<template<typename...> typename TT>
	struct tt_exists { using type = void; };
	
	template<typename T>
	concept indirect_mapping = requires {
		typename tt_exists<T::template mapped_service>;
	};
	
	template<typename T>
	concept mapping = v4_source<T> or indirect_mapping<T>;
	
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

namespace kangaru::v4_compat::detail {
	template<typename T>
	concept map_list = detail::is_specialisation_of_v<kgr::map, T>;
	
	template<typename T, typename Map>
	concept map_exists_for =
		    injectable<T>
		and map_list<Map>
		and requires{ typename service_map_impl::lookup_map_t<T, Map>; };
}

// service map
namespace kangaru::v4_compat::kgr {
	template<injectable T, detail::map_list Map = map<>>
	using mapped_service_t = detail::service_map_impl::lookup_map_t<T, Map>;
}

// autowire impl
namespace kangaru::v4_compat::detail {
	template<map_list Map>
	struct autowire_placeholder_deducer {
		using is_deducer = kangaru_strict_deducer_tag;
		
		template<weak_deducible T>
			requires(injectable<T> and detail::map_exists_for<T, Map>)
		operator T ();
		
		template<weak_deducible T>
			requires(injectable<T&> and detail::map_exists_for<T, Map>)
		operator T& () const;
		
		template<weak_deducible T>
			requires(injectable<T const&> and detail::map_exists_for<T, Map>)
		operator T const& () const;
		
		template<weak_deducible T>
			requires(injectable<T&&> and detail::map_exists_for<T, Map>)
		operator T&& () const;
		
		template<weak_deducible T>
			requires(injectable<T const&&> and detail::map_exists_for<T, Map>)
		operator T const&& () const;
	};
	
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

	template<source Source, template<source_ref> typename Deducer, map_list Map, std::size_t max>
	struct basic_autowire_injector {
		explicit constexpr basic_autowire_injector(Source source) : source(std::move(source)) {}
		
		template<allows_construction_of<Source> S>
			requires(not std::same_as<std::remove_cvref_t<S>, Source>)
		explicit constexpr basic_autowire_injector(S&& source) : source(KANGARU5_FWD(source)) {}
		
		
		template<typename F, typename..., typename Seq = autowire_sequence_t<F, Map, max>>
		constexpr auto operator()(F&& function) & -> autowire_return_type_t<F, Map, max> requires callable_with_deducer_sequence_v<F, Deducer<Source&>, Seq> {
			return expand_deducers(Seq{}, KANGARU5_FWD(function), source);
		}
		
		template<typename F, typename..., typename Seq = autowire_sequence_t<F, Map, max>>
		constexpr auto operator()(F&& function) && -> autowire_return_type_t<F, Map, max> requires callable_with_deducer_sequence_v<F, Deducer<Source&&>, Seq> {
			return expand_deducers(Seq{}, KANGARU5_FWD(function), std::move(source));
		}
		
		template<typename F, typename..., typename Seq = autowire_sequence_t<F, Map, max>>
		constexpr auto operator()(F&& function) const& -> autowire_return_type_t<F, Map, max> requires callable_with_deducer_sequence_v<F, Deducer<Source const&>, Seq> {
			return expand_deducers(Seq{}, KANGARU5_FWD(function), source);
		}
		
		template<typename F, typename..., typename Seq = autowire_sequence_t<F, Map, max>>
		constexpr auto operator()(F&& function) const&& -> autowire_return_type_t<F, Map, max> requires callable_with_deducer_sequence_v<F, Deducer<Source const&&>, Seq> {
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
	
	inline constexpr auto make_fast_autowire_injector = make_fast_autowire_injector_function{};
	inline constexpr auto make_autowire_injector = make_autowire_injector_function{};
	inline constexpr auto make_slow_autowire_injector = make_slow_autowire_injector_function{};
	inline constexpr auto make_optional_autowire_injector = make_optional_autowire_injector_function{};
}

// autocall
namespace kangaru::v4_compat::detail {
	template<map_list Map, typename... Functions>
	struct autocall_base {
		using autocall_functions = std::tuple<Functions...>;
		using map = Map;
	};
}

namespace kangaru::v4_compat::kgr {
	template<typename T, std::decay_t<T> t>
	using method = std::integral_constant<std::decay_t<T>, t>;
	
	template<typename M, typename... Ps>
	struct invoke : M {};
	
	template<typename... Functions>
	struct autocall : detail::autocall_base<map<>, Functions...> {};
	
	template<typename... Maps, typename... Functions>
	struct autocall<map<Maps...>, Functions...> : detail::autocall_base<map<Maps...>, Functions...> {};
}

namespace kangaru::v4_compat::detail {
	template<typename T>
	using source_wrapper_for = detail::conditional_t<
		std::derived_from<T, kgr::single>,
		kgr::service_type<T>,
		detail::v4_source_wrapper<T>
	>;
	
	template<v4_source Service>
	struct construct_injected {
		source_wrapper_for<Service> service;
		
		constexpr auto forward() -> kgr::service_type<Service> {
			if constexpr (std::derived_from<Service, kgr::single>) {
				return static_cast<kgr::service_type<Service>>(service);
			} else {
				return kangaru::provide<kgr::service_type<Service>>(service);
			}
		}
	};
	
	template<typename T>
	using remove_rvalue_reference_t = detail::conditional_t<
		std::is_rvalue_reference_v<T>,
		std::remove_reference_t<T>,
		T
	>;
}

namespace kangaru::v4_compat::kgr {
	template<detail::v4_source T>
	using inject_t = detail::construct_injected<T>;
	
	template<typename... Args>
	constexpr auto inject(Args&&... args) -> std::tuple<detail::remove_rvalue_reference_t<Args>...> {
		return std::tuple<detail::remove_rvalue_reference_t<Args>...>{
			KANGARU5_FWD(args)...
		};
	}
	
	template<typename... Ts>
	using inject_result = std::tuple<detail::remove_rvalue_reference_t<Ts>...>;
}

namespace kangaru::v4_compat::detail {
	template<typename T, template<typename> typename Wrapper>
	struct override_wrap_service {
		using type = kangaru::override_type_list<>;
	};
	
	template<typename... Parents, template<typename> typename Wrapper>
	struct override_wrap_service<kangaru::override_type_list<Parents...>, Wrapper> {
		using type = kangaru::override_type_list<Wrapper<Parents>...>;
	};
	
	template<typename OverrideTuple, template<typename> typename Wrapper>
	using override_wrap_service_t = typename override_wrap_service<OverrideTuple, Wrapper>::type;
}

namespace kangaru::v4_compat::detail {
	template<source Source, injectable Primary>
	struct with_polymorphic_v4_cast {
		Source source;
		
		template<injectable T, forwarded<with_polymorphic_v4_cast> Self> requires(wrapping_source_of<Self, T>)
		constexpr KANGARU5_PROVIDE_FUNCTION_FRIEND auto provide(KANGARU5_PROVIDE_FUNCTION_THIS Self&& source) -> T {
			return kangaru::provide<T>(KANGARU5_FWD(source).source);
		}
		
		constexpr operator any_source_of_one_ref() noexcept {
			return any_source_of_one_ref{any_source_of_ref<Primary>{source}};
		}
		
		template<injectable T> requires source_of<Source&, T>
		constexpr operator any_source_of_ref<T>() & {
			return any_source_of_ref<T>{source};
		}
		
		template<injectable T> requires source_of<Source const&, T>
		constexpr operator any_source_of_ref<T>() const& {
			return any_source_of_ref<T>{source};
		}
		
		template<kangaru::source S, injectable P>
		friend auto attribute(second_step_init<with_polymorphic_v4_cast<S, P>>)
			-> call_second_step_from_attribute_on_wrapped_source;
	};
	
	template<typename T>
	struct construct_injected_type {};
	
	template<v4_source Service>
	struct construct_injected_type<construct_injected<Service>> {
		using type = Service;
	};
	
	template<v4_source Service>
	using construct_injected_type_t = typename construct_injected_type<Service>::type;
	
	template<source Source>
	struct with_v4_injection {
		Source source;
		
		template<injectable T, forwarded<with_v4_injection> Self>
			requires(std::derived_from<construct_injected_type_t<T>, kgr::single> and wrapping_source_of<Self, polymorphic_v4_source<construct_injected_type_t<T>>>)
		constexpr KANGARU5_PROVIDE_FUNCTION_FRIEND auto provide(KANGARU5_PROVIDE_FUNCTION_THIS Self&& source) -> T {
			return T(
				kangaru::provide<kgr::service_type<construct_injected_type_t<T>>>(
					kangaru::provide<polymorphic_v4_source<construct_injected_type_t<T>>>(KANGARU5_FWD(source).source)
				)
			);
		}
		
		template<injectable T, forwarded<with_v4_injection> Self>
			requires(not std::derived_from<construct_injected_type_t<T>, kgr::single> and wrapping_source_of<Self, detail::v4_source_wrapper<construct_injected_type_t<T>>>)
		constexpr KANGARU5_PROVIDE_FUNCTION_FRIEND auto provide(KANGARU5_PROVIDE_FUNCTION_THIS Self&& source) -> T {
			return T(
				kangaru::provide<detail::v4_source_wrapper<construct_injected_type_t<T>>>(KANGARU5_FWD(source).source)
			);
		}
		
		template<injectable T, forwarded<with_v4_injection> Self>
			requires(not requires{ typename construct_injected_type_t<T>; } and wrapping_source_of<Self, T>)
		constexpr KANGARU5_PROVIDE_FUNCTION_FRIEND auto provide(KANGARU5_PROVIDE_FUNCTION_THIS Self&& source) -> T {
			return kangaru::provide<T>(KANGARU5_FWD(source).source);
		}
	};
}

namespace kangaru {
	template<v4_compat::detail::v4_source Service>
		requires(
			    requires{ typename Service::parent_types; }
			and requires{ typename v4_compat::detail::override_wrap_service_t<typename Service::parent_types, v4_compat::detail::polymorphic_v4_source>; }
		)
	struct overrides_in_cache<v4_compat::detail::with_polymorphic_v4_cast<with_cast_from<v4_compat::detail::v4_source_wrapper<Service>, v4_compat::kgr::service_type<Service>>, v4_compat::kgr::service_type<Service>>> {
		using type = typename v4_compat::detail::override_wrap_service_t<typename Service::parent_types, v4_compat::detail::polymorphic_v4_source>;
	};
	
	template<v4_compat::detail::v4_source Service>
		requires(
			    requires{ typename Service::parent_types; }
			and requires{ typename v4_compat::detail::override_wrap_service_t<typename Service::parent_types, v4_compat::detail::v4_source_wrapper>; }
		)
	struct overrides_in_cache<v4_compat::detail::v4_source_wrapper<Service>> {
		using type = typename v4_compat::detail::override_wrap_service_t<typename Service::parent_types, v4_compat::detail::v4_source_wrapper>;
	};
}

namespace kangaru::v4_compat::kgr {
	template<typename Type>
	struct generic_service {
		constexpr generic_service() : empty{} {}
		
		~generic_service() requires(std::is_trivially_destructible_v<Type>) = default;
		constexpr ~generic_service() requires(not std::is_trivially_destructible_v<Type>) {
			std::destroy_at(std::addressof(object));
		}
		
		constexpr generic_service(generic_service&& other) noexcept requires(std::move_constructible<Type>) {
			emplace(std::move(other.instance()));
		}
		
		constexpr generic_service& operator=(generic_service&& other) noexcept requires(std::is_move_assignable_v<Type>){
			emplace(std::move(other.instance()));
			return *this;
		}
		
		generic_service(const generic_service& other) = delete;
		generic_service& operator=(const generic_service& other) = delete;
		
		template<typename... Args>
			requires(constructor_callable<Type, Args&&...>)
		explicit(sizeof...(Args) == 0) constexpr generic_service(in_place_t, Args&&... args) :
			object{KANGARU5_NO_ADL(constructor<Type>)(KANGARU5_FWD(args)...)} {}
		
		template<typename... Args> requires(constructor_callable<Type, Args&&...>)
		constexpr void emplace(Args&&... args) {
			std::construct_at(std::addressof(object), KANGARU5_NO_ADL(construct_in_place<Type>)(KANGARU5_FWD(args)...));
		}
		
	protected:
		constexpr auto instance() -> Type& {
			return object;
		}
		
		constexpr auto instance() const -> Type const& {
			return object;
		}
		
	private:
		union {
			char empty = {};
			Type object;
		};
	};
	
	template<typename Type>
	struct generic_service<Type&> {
		generic_service() = default;
		
		generic_service(generic_service&& other) = default;
		generic_service& operator=(generic_service&& other) = default;
		
		generic_service(const generic_service& other) = delete;
		generic_service& operator=(const generic_service& other) = delete;
		
		constexpr generic_service(in_place_t, Type& ref) {
			emplace(ref);
		}
		
		constexpr void emplace(Type& ref) {
			object = &ref;
		}
		
	protected:
		constexpr auto instance() -> Type& {
			return *object;
		}
		
		constexpr auto instance() const -> Type const& {
			return *object;
		}
		
	private:
		Type* object;
	};
	
	/**
	 * This class is simply a list of definition the current service depends on to be constructed.
	 */
	template<typename... Args>
	using dependency = std::tuple<Args...>;
}

namespace kangaru::v4_compat::detail {
	/**
	 * This is the base for default non-single and single service.
	 * 
	 * Contains all the shared logic between single and non single services.
	 */
	template<typename Type>
	struct basic_service_base : kgr::generic_service<Type> {
		using kgr::generic_service<Type>::generic_service;
		
		template<typename T, typename... Args>
		constexpr auto call(T method, Args&&... args) -> std::invoke_result_t<T, Type&, Args...> {
			return std::invoke(method, this->instance(), KANGARU5_FWD(args)...);
		}
	};
	
	template<typename, typename>
	struct basic_service;
	
	template<typename Type, typename... Deps>
	struct basic_service<Type, kgr::dependency<Deps...>> : basic_service_base<Type> {
		using basic_service_base<Type>::basic_service_base;
		
		template<typename... Args>
		static constexpr auto construct(kgr::inject_t<Deps>... deps, Args&&... args) -> kgr::inject_result<kgr::service_type<Deps>..., Args...> {
			return kgr::inject(deps.forward()..., KANGARU5_FWD(args)...);
		}
	};
} // namespace detail

namespace kangaru::v4_compat::kgr {
	/**
	 * This class is the default single service.
	 * 
	 * It hold the service as value, and returns it by reference.
	 */
	template<typename Type, typename Deps = dependency<>>
	struct single_service : detail::basic_service<Type, Deps>, single {
		using detail::basic_service<Type, Deps>::basic_service;
		
		constexpr auto forward() -> Type& {
			return this->instance();
		}
	};
	
	/**
	 * This class is a service definition for a single service managed by an external system.
	 * 
	 * It hold the service as a reference to the instance, and returns it by reference.
	 */
	template<typename Type>
	struct extern_service : single_service<Type&>, supplied {};
	
	/**
	 * This is the default non-single service.
	 * 
	 * It hold and return the service by value.
	 */
	template<typename Type, typename Deps = dependency<>>
	struct service : detail::basic_service<Type, Deps> {
		using detail::basic_service<Type, Deps>::basic_service;
		
		constexpr auto forward() -> Type {
			return std::move(this->instance());
		}
	};
	
	/**
	 * This class is the service definition for a non-single heap allocated service.
	 * 
	 * It works for both case where you need a shared pointer non-single service,
	 * because they are implicitly constructible from a unique pointer.
	 * 
	 * It will hold the service as a std::unique_ptr, and inject it as a std::unique_ptr
	 */
	template<typename, typename = dependency<>>
	struct unique_service;
	
	template<typename Type, typename... Deps>
	struct unique_service<Type, dependency<Deps...>> : generic_service<std::unique_ptr<Type>> {
		using generic_service<std::unique_ptr<Type>>::generic_service;
		
		template<typename... Args> requires(std::constructible_from<Type, service_type<Deps>..., Args...>)
		static constexpr auto construct(inject_t<Deps>... deps, Args&&... args) -> inject_result<std::unique_ptr<Type>>
		{
			return inject(std::make_unique<Type>(deps.forward()..., KANGARU5_FWD(args)...));
		}
		
		constexpr auto forward() -> std::unique_ptr<Type> {
			return std::move(this->instance());
		}
		
		template<typename T, typename... Args>
		constexpr auto call(T method, Args&&... args) -> std::invoke_result_t<T, Type&, Args...> {
			return std::invoke(method, *this->instance(), KANGARU5_FWD(args)...);
		}
	};
	
	/**
	 * This class is a service definition when a single should be injected as a shared pointer.
	 * 
	 * It will hold the service as a std::shared_ptr and inject it a s a std::shared_ptr
	 */
	template<typename, typename = dependency<>>
	struct shared_service;
	
	template<typename Type, typename... Deps>
	struct shared_service<Type, dependency<Deps...>> : generic_service<std::shared_ptr<Type>>, single {
		using generic_service<std::shared_ptr<Type>>::generic_service;
		
		template<typename... Args> requires(std::constructible_from<Type, service_type<Deps>..., Args...>)
		static constexpr auto construct(inject_t<Deps>... deps, Args&&... args) -> inject_result<std::shared_ptr<Type>>
		{
			return inject(std::make_shared<Type>(deps.forward()..., KANGARU5_FWD(args)...));
		}
		
		constexpr auto forward() -> std::shared_ptr<Type> {
			return this->instance();
		}
		
		template<typename T, typename... Args>
		constexpr auto call(T method, Args&&... args) -> std::invoke_result_t<T, Type&, Args...> {
			return std::invoke(method, *this->instance(), KANGARU5_FWD(args)...);
		}
	};
	
	/**
	 * This class is a service definition for a single service managed by an external system.
	 * 
	 * It hold and injects the service as a shared pointer to the supplied instance.
	 */
	template<typename Type>
	struct extern_shared_service : shared_service<Type>, supplied {
		using shared_service<Type>::shared_service;
		
		static constexpr auto construct(std::shared_ptr<Type> instance) -> inject_result<std::shared_ptr<Type>> {
			return inject(std::move(instance));
		}
	};
	
	/**
	 * This class is a abstract service that a kgr::single_service can override.
	 * 
	 * It cannot be constructed, but only overrided.
	 */
	template<typename T>
	struct abstract_service : abstract {
		auto forward() -> T&;
	};
	
	/**
	 * This class is an abstract service that can be overrided by kgr::shared_service
	 * 
	 * As it is abstract, a service that overrides it must be instanciated by the container before usage.
	 */
	template<typename T>
	struct abstract_shared_service : abstract {
		auto forward() -> std::shared_ptr<T>;
	};
}

namespace kangaru::v4_compat::kgr {
	struct container;
}

namespace kangaru::v4_compat::detail {
	struct cached_source {
	private:
		template<injectable T>
		struct mapping {};
		
		template<injectable T> requires(v4_source<T>)
		struct mapping<polymorphic_v4_source<T>> {
			using service = default_or_service_t<T>;
			using type = with_polymorphic_v4_cast<
				with_cast_from<
					v4_source_wrapper<service>,
					kgr::service_type<service>
				>,
				kgr::service_type<service>
			>&;
		};
		
	public:
		template<injectable T>
		using source_for = typename mapping<T>::type;
	};
	
	struct predicate_not_single_has_autocall {
		template<injectable T>
		consteval bool operator()() const {
			return not allow_runtime_caching_v<T> and not std::same_as<second_step_init_t<T>, noop_second_step>;
		}
	};
	
	struct get_container_from_source {
		constexpr auto operator()(forwarded_source auto&& source) const -> kgr::container& {
			return kangaru::provide<kgr::container&>(KANGARU5_FWD(source).source.source.source.source.source.alternative);
		}
	};
	
	using container_cache_type = map_insert_as_assign<polymorphic_map<std::unordered_map<type_id, any_source_of_one_ref>>>;
	using container_construction = basic_exhaustive_construction<make_v4_source_injector_function>;
	using container_cache_type_base = polymorphic_map<std::unordered_map<type_id, any_source_of_one_ref>>;
	
	struct throw_if_service_not_found {
		template<typename Service>
			requires(
				(
					   std::derived_from<v4_source_wrapper_type_t<Service>, kgr::supplied>
					or std::derived_from<v4_source_wrapper_type_t<Service>, kgr::abstract>
				) and not requires{ typename v4_source_wrapper_type_t<Service>::default_service; }
			)
		constexpr auto provide() const -> Service {
			if constexpr (std::derived_from<v4_source_wrapper_type_t<Service>, kgr::supplied>) {
				throw kgr::supplied_not_found{};
			} else {
				throw kgr::abstract_not_found{};
			}
		}
	};
	
	inline constexpr auto v4_container_base() {
		return make_container_base(allow_assume_cached, throw_if_service_not_found{}, none_source{}).source;
	}
	
	using v4_container_base_t = decltype(v4_container_base());
	
	template<typename T>
	struct overrides_types {
		using type = kangaru::override_type_list<>;
	};
}

KANGARU5_EXPORT namespace kangaru::v4_compat::kgr {
	using type_id_t = std::uint64_t;

	template<typename T>
	constexpr auto type_id() -> type_id_t {
		return static_cast<std::uint64_t>(std::hash<kangaru::type_id>{}(type_id_for<T>()));
	}
}

namespace kangaru::v4_compat::kgr {
	struct all {
		constexpr inline bool operator()(type_id_t) const noexcept {
			return true;
		}
	};
	
	template<injectable... Services>
	struct except {
		constexpr bool operator()(type_id_t id) const noexcept {
			return !(... or (id == type_id<detail::polymorphic_v4_source<Services>>()));
		}
	};
	
	template<injectable... Services>
	struct only {
		constexpr bool operator()(type_id_t id) const noexcept {
			return (... or (id == type_id<detail::polymorphic_v4_source<Services>>()));
		}
	};
}

namespace kangaru::v4_compat::detail {
	struct container_heap_storage {
		constexpr container_heap_storage() = default;
		
		constexpr container_heap_storage(std::vector<runtime_dynamic_storage> container) noexcept :
			container{std::move(container)} {}
		
		constexpr container_heap_storage(
			std::vector<runtime_dynamic_storage> container,
			default_allocator allocator
		) noexcept :
			container{std::move(container)},
			allocator{std::move(allocator)} {}
		
		container_heap_storage(container_heap_storage const&) = delete;
		auto operator=(container_heap_storage const&) -> container_heap_storage& = delete;
		
		constexpr container_heap_storage(container_heap_storage&& other) noexcept :
			container{std::move(other.container)}, allocator{std::move(other.allocator)} {}
		
		constexpr auto operator=(container_heap_storage&& rhs) noexcept -> container_heap_storage& {
			if (this == &rhs) return *this;
			using std::swap;
			swap(container, rhs.container);
			swap(allocator, rhs.allocator);
			return *this;
		}
		
		KANGARU5_CONSTEXPR_VOIDSTAR ~container_heap_storage() {
			for (auto it = container.rbegin(); it < container.rend(); ++it) {
				it->deleter(it->ptr, std::addressof(allocator));
			}
		}
		
		template<unqualified_object T, typename... Args> requires(constructor_callable<T, Args&&...>)
		constexpr auto emplace(Args&&... args) {
			auto ptr = std::unique_ptr<T, destroy>{
				construct<T>(allocator, KANGARU5_FWD(args)...),
				destroy{std::addressof(allocator)},
			};
			
			container.push_back(runtime_dynamic_storage{
				ptr.get(),
				destroyer<T>(),
			});
			
			return ptr.release();
		}
		
		constexpr auto move_all_from(container_heap_storage&& other) {
			container.reserve(other.container.size() + container.size());
			container.insert(container.cend(), other.container.begin(), other.container.end());
			other.container.clear();
		}
		
	private:
		struct destroy {
			default_allocator* allocator;
			
			template<typename ObjectType>
			constexpr auto operator()(ObjectType* ptr) const noexcept -> void {
				destroyer<ObjectType>()(ptr, allocator);
			}
		};
		
		template<typename ObjectType>
		static constexpr auto destroyer() {
			return [](void* ptr, void* allocator) KANGARU5_CONSTEXPR_VOIDSTAR noexcept {
				auto const object_ptr = static_cast<ObjectType*>(ptr);
				std::destroy_at(object_ptr);
				static_cast<default_allocator*>(allocator)->deallocate_object<ObjectType>(object_ptr);
			};
		}
		
		template<unqualified_object T, typename... Args> requires(constructor_callable<T, Args...>)
		constexpr auto construct(default_allocator& allocator, Args&&... args) -> T* {
			auto ptr = std::unique_ptr<T, deallocate_uninitialized>{
				allocator.allocate_object<T>(),
				deallocate_uninitialized{std::addressof(allocator)}
			};
			
			std::construct_at(ptr.get(), in_place_construct{[&] {
				return KANGARU5_NO_ADL(constructor<T>)(KANGARU5_FWD(args)...);
			}});
			
			return ptr.release();
		}
		
		struct deallocate_uninitialized {
			default_allocator* allocator;
			
			template<typename ObjectType>
			constexpr auto operator()(ObjectType* ptr) const {
				allocator->deallocate_object<ObjectType>(ptr);
			}
		};
		
		std::vector<runtime_dynamic_storage> container;
		default_allocator allocator;
	};
	
	template<source Source, detail::map_list Map>
	struct with_service_map_lookup {
		Source source;
		
		template<injectable T, forwarded<with_service_map_lookup> Self>
			requires(
					not detail::v4_source<T>
				and requires{ typename kgr::mapped_service_t<T, Map>; }
				and std::same_as<T, kgr::service_type<kgr::inject_t<kgr::mapped_service_t<T, Map>>>>
				and wrapping_source_of<Self, kgr::inject_t<kgr::mapped_service_t<T, Map>>>
			)
		constexpr KANGARU5_PROVIDE_FUNCTION_FRIEND auto provide(KANGARU5_PROVIDE_FUNCTION_THIS Self&& source) -> T {
			return kangaru::provide<kgr::inject_t<kgr::mapped_service_t<T, Map>>>(KANGARU5_FWD(source).source).forward();
		}
	};
	
	template<detail::map_list Map, forwarded_source Source>
	inline constexpr auto make_source_with_service_map_lookup(Source&& source) {
		return with_service_map_lookup<deduced_source_type<Source>, Map>{KANGARU5_FWD(source)};
	}

	template<typename Container, typename State>
	constexpr auto container_source(Container& container, State& state) {
		auto rebound_state = State::rebind(
			KANGARU5_FWD(state),
			KANGARU5_NO_ADL(fwd_ref)(KANGARU5_FWD(state).source)
		);
		
		return with_recursion{
			with_alternative{
				with_v4_injection{
					KANGARU5_NO_ADL(make_source_with_passthrough<5>)(
						cache_with_two_step_init{
							rebound_state,
							call_second_step_with_transformed_source{
								second_step_from_attribute{},
								detail::get_container_from_source{},
							}
						}
					),
				},
				composed_source{
					external_reference_source{container},
					KANGARU5_NO_ADL(fwd_ref)(KANGARU5_FWD(state).source.source.source.source)
				},
			},
		};
	}
	
	template<detail::map_list Map, typename Container, typename S>
	inline constexpr auto mapped_container_source(Container& container, S& state) {
		return KANGARU5_NO_ADL(make_source_with_service_map_lookup<Map>)(KANGARU5_NO_ADL(container_source)(container, state));
	}
}

KANGARU5_EXPORT namespace kangaru::v4_compat::kgr {
	struct container_service;
	template<typename Pred>
	struct filtered_fork_service;
	
	struct container {
		container(detail::container_cache_type cache = {}, detail::container_heap_storage storage = {}) :
			state{
				KANGARU5_NO_ADL(make_source_with_cache_asymmetric<detail::cached_source::source_for>)(
					with_dereference{
						with_heap_storage{
							KANGARU5_NO_ADL(make_source_with_source_wrapping)(
								KANGARU5_NO_ADL(make_source_with_source_wrapping)(
									KANGARU5_NO_ADL(make_source_with_construction)(
										KANGARU5_NO_ADL(seal_source)(detail::v4_container_base()),
										KANGARU5_NO_ADL(make_construction_with_two_step_init_if<detail::predicate_not_single_has_autocall>)(
											detail::container_construction{},
											second_step_from_attribute{}
										)
									)
								)
							),
							std::move(storage),
						},
					},
					std::move(cache)
				),
			} {}
		
	private:
		with_cache_asymmetric<
			with_dereference<
				with_heap_storage<
					with_source_wrapping<
						with_source_wrapping<
							with_construction<
								sealed_source<detail::v4_container_base_t>,
								construction_with_two_step_init_if<
									detail::container_construction,
									second_step_from_attribute,
									detail::predicate_not_single_has_autocall
								>
							>
						>
					>,
					detail::container_heap_storage
				>
			>,
			detail::container_cache_type,
			detail::cached_source::source_for
		> state;
		
	public:
		template<injectable T> requires(detail::service_map_impl::mapped_unnamed<T>)
		constexpr auto provide() -> T
			requires(
				source_of<decltype(detail::mapped_container_source<map<>>(*this, state)), T>
			)
		{
			return kangaru::provide<T>(detail::mapped_container_source<map<>>(*this, state));
		}
		
		template<detail::v4_source Service>
			requires(std::derived_from<Service, single>)
		constexpr auto service() -> service_type<Service>
			requires(
				source_of<
					decltype(detail::container_source(*this, state)),
					detail::polymorphic_v4_source<Service>
				>
			)
		{
			return kangaru::provide<service_type<Service>>(kangaru::provide<detail::polymorphic_v4_source<Service>>(detail::container_source(*this, state)));
		}
		
		template<detail::v4_source Service, typename... Args>
			requires(not std::derived_from<Service, single>)
		constexpr auto service(Args&&... args)
			-> service_type<Service>
			requires(
				detail::inject_constructor_with_additional_args_callable<
					detail::v4_source_wrapper<Service>,
					decltype(detail::make_v4_source_injector(detail::container_source(*this, state))),
					Args&&...
				>
			)
		{
			auto service = detail::inject_constructor_with_additional_args<detail::v4_source_wrapper<Service>>(
				detail::make_v4_source_injector(detail::container_source(*this, state)),
				KANGARU5_FWD(args)...
			);
			static_assert(callable_template_1t<second_step_from_attribute, decltype(service), decltype(service)&, container&>);
			second_step_from_attribute{}.operator()<decltype(service)>(service, *this);
			return kangaru::provide<service_type<Service>>(std::move(service));
		}
		
		template<detail::map_list Map = map<>, typename Function, typename... Args>
			requires(not detail::map_list<Function>)
		constexpr auto invoke(Function&& function, Args&&... args)
			-> detail::call_result_t<
				detail::inject_with_additional_args_function,
				detail::call_result_t<detail::make_v4_source_injector_function, decltype(detail::mapped_container_source<Map>(*this, state))>,
				Function&&,
				Args&&...
			>
			requires(
				detail::inject_with_additional_args_callable<
					detail::call_result_t<detail::make_v4_source_injector_function, decltype(detail::mapped_container_source<Map>(*this, state))>,
					Function&&,
					Args&&...
				>
			)
		{
			return detail::inject_with_additional_args(
				detail::make_v4_source_injector(detail::mapped_container_source<Map>(*this, state)),
				KANGARU5_FWD(function),
				KANGARU5_FWD(args)...
			);
		}
		
		template<detail::map_list Map, typename Function, typename... Args>
		constexpr auto invoke(Map, Function&& function, Args&&... args) -> decltype(invoke<Map>(KANGARU5_FWD(function), KANGARU5_FWD(args)...)) {
			return invoke<Map>(KANGARU5_FWD(function), KANGARU5_FWD(args)...);
		}
		
		template<detail::v4_source... Services, typename Function, typename... Args>
			requires(sizeof...(Services) > 0 and callable<Function&&, service_type<Services>..., Args&&...>)
		constexpr auto invoke(Function&& function, Args&&... args) -> decltype(
			KANGARU5_FWD(function)(service<Services>()..., KANGARU5_FWD(args)...)
		) {
			return KANGARU5_FWD(function)(service<Services>()..., KANGARU5_FWD(args)...);
		}
		
		template<detail::v4_source Service>
			requires(
				cache_map_stores<detail::container_cache_type, detail::polymorphic_v4_source<Service>>
			)
		bool contains() {
			constexpr auto id = KANGARU5_NO_ADL(type_id_for<detail::polymorphic_v4_source<Service>>)();
			auto& cache = state;
			return cache.contains(id);
		}
		
		template<detail::v4_source Service, typename... Args>
			requires(
				cache_map_stores<detail::container_cache_type, detail::polymorphic_v4_source<Service>>
			)
		constexpr auto emplace(Args&&... args) -> bool
			requires(
				detail::inject_constructor_with_additional_args_callable<
					detail::v4_source_wrapper<Service>,
					detail::call_result_t<detail::make_v4_source_injector_function, decltype(detail::container_source(*this, state))>,
					Args&&...
				>
			)
		{
			return contains<Service>() ? false : (replace<Service>(KANGARU5_FWD(args)...), true);
		}
		
		template<detail::v4_source Service, typename... Args>
			requires(
				cache_map_stores<detail::container_cache_type, detail::polymorphic_v4_source<Service>>
			)
		constexpr auto replace(Args&&... args)
			-> void
			requires(
				detail::inject_constructor_with_additional_args_callable<
					detail::v4_source_wrapper<Service>,
					detail::call_result_t<detail::make_v4_source_injector_function, decltype(detail::container_source(*this, state))>,
					Args&&...
				>
			)
		{
			using contained_type = detail::with_polymorphic_v4_cast<with_cast_from<detail::v4_source_wrapper<Service>, service_type<Service>>, service_type<Service>>;
			constexpr auto id = KANGARU5_NO_ADL(type_id_for<detail::polymorphic_v4_source<Service>>)();
			
			auto& heap_storage = state.source.source;
			auto& cache = state;
			
			auto const ptr = heap_storage.template emplace<contained_type>(
				in_place_construct{[&] {
					return contained_type{
						with_cast_from<detail::v4_source_wrapper<Service>, service_type<Service>>{
							detail::inject_constructor_with_additional_args<detail::v4_source_wrapper<Service>>(
								detail::make_v4_source_injector(detail::container_source(*this, state)),
								KANGARU5_FWD(args)...
							)
						},
					};
				}}
			);
			
			cache.insert_or_assign(id, *ptr);
			static_assert(callable_template_1t<second_step_from_attribute, contained_type, contained_type&, container&>);
			second_step_from_attribute{}.template operator()<contained_type>(*ptr, *this);
		}
		
		/*
		 * This function merges a container with another.
		 * The receiving container will prefer it's own instances in a case of conflicts.
		 */
		inline void merge(container&& other) {
			state.insert(other.state.begin(), other.state.end());
			state.source.source.storage.move_all_from(std::move(other.state.source.source.storage));
		}
		
		/*
		 * This function merges a container with another.
		 * The receiving container will prefer it's own instances in a case of conflicts.
		 */
		inline void merge(container& other) {
			merge(std::move(other));
		}
		
		/**
		 * This function will add all services form the container sent as parameter into this one.
		 * Note that the lifetime of the container sent as parameter must be at least as long as this one.
		 * If the container you rebase from won't live long enough, consider using the merge function.
		 * 
		 * It takes a predicate type as argument to filter.
		 */
		template<typename Predicate = all>
		void rebase(container const& other, Predicate predicate = {}) {
			for (auto const& [type, source] : other.state) {
				if (predicate(static_cast<type_id_t>(std::hash<kangaru::type_id>{}(type)))) {
					auto elem = std::array{std::pair{type, source}};
					state.insert(elem.begin(), elem.end());
				}
			}
		}
		
		template<typename Predicate = all>
		auto fork(Predicate predicate = {}) const& -> container {
			auto cache = detail::container_cache_type{};
			
			for (auto const& [type, source] : state) {
				if (predicate(static_cast<type_id_t>(std::hash<kangaru::type_id>{}(type)))) {
					auto elem = std::array{std::pair{type, source}};
					cache.insert(elem.begin(), elem.end());
				}
			}
			
			return container{
				std::move(cache),
				detail::container_heap_storage{},
			};
		}
		
		friend auto service_map(container const&) -> container_service;
		friend auto service_map(container&&) -> filtered_fork_service<all>;
	};
	
	struct container_service {
		explicit constexpr container_service(in_place_t, container& c) : c{std::addressof(c)} {}
		
		static constexpr auto construct(container& container) {
			return inject(container);
		}
		
		constexpr auto forward() const -> container& {
			return *c;
		}
		
	private:
		container* c;
	};
	
	template<typename Predicate>
	struct filtered_fork_service {
		explicit filtered_fork_service(in_place_t, container& c) : c{c.fork(Predicate{})} {}
		
		static auto construct(container& container) {
			return inject(container);
		}
		
		auto forward() -> container {
			return std::move(c);
		}
		
	private:
		container c;
	};
	
	using fork_service = filtered_fork_service<all>;
}

namespace kangaru::v4_compat::detail {
	template<typename Type>
	concept v4_container_service_like =
		    v4_source<Type>
		and (
			std::same_as<kgr::container_service, Type>
			or detail::is_specialisation_of_v<kgr::filtered_fork_service, Type>
		);
}

namespace kangaru::v4_compat::detail {
	template<typename Service, typename... Args>
	concept valid_service = v4_source<Service> and requires(kgr::container& container, Args&&... args) {
		{ container.service<Service>(KANGARU5_FWD(args)...) } -> std::same_as<kgr::service_type<Service>>;
	};
	
	template<typename Function, typename... Args>
	concept valid_invoke = forwarded_function<Function> and requires(kgr::container& container, Args&&... args) {
		{ container.invoke(KANGARU5_FWD(args)...) };
	};
	
	template<typename Map, typename Function, typename... Args>
	concept valid_mapped_invoke =
		    map_list<Map>
		and forwarded_function<Function>
		and requires(kgr::container& container, Function&& function, Args&&... args) {
			{ container.invoke(Map{}, KANGARU5_FWD(function), KANGARU5_FWD(args)...) };
		};
	
	template<map_list Map, typename Function, typename... Args>
	using container_mapped_invoke_result_t = decltype(
		std::declval<kgr::container&>().invoke(Map{}, std::declval<Function>(), std::declval<Args>()...)
	);
	
	template<map_list Map, typename Function, typename... Args>
	using container_invoke_result_t = decltype(
		std::declval<kgr::container&>().invoke(std::declval<Function>(), std::declval<Args>()...)
	);
	
	template<map_list Map>
	struct container_with_mapped_provide {
		explicit container_with_mapped_provide(kgr::container& container) : c{std::addressof(container)} {}
		
		template<injectable T, forwarded<container_with_mapped_provide> Self>
			requires(
				requires(Self&& source) {
					{ source.c->template service<kgr::mapped_service_t<T, Map>>() } -> std::same_as<T>;
				}
			)
		constexpr KANGARU5_PROVIDE_FUNCTION_FRIEND auto provide(KANGARU5_PROVIDE_FUNCTION_THIS Self&& source) -> T {
			return source.c->template service<kgr::mapped_service_t<T, Map>>();
		}
		
	private:
		kgr::container* c;
	};
	
	template<typename T>
	using unwrap_pointer_t = std::decay_t<decltype(*std::declval<T>())>;
	
	template<map_list Map>
	constexpr auto container_as_source_mapped_service(kgr::container& container) {
		return container_with_mapped_provide<Map>{container};
	}
	
	template<map_list Map = kgr::map<>, forwarded_source Source>
	constexpr auto container_as_source_mapped_service(Source&& source) {
		return KANGARU5_NO_ADL(fwd_ref)(KANGARU5_FWD(source));
	}
	
	template<map_list Map, typename Container>
	using container_as_source_mapped_service_result_t = decltype(KANGARU5_NO_ADL(container_as_source_mapped_service<Map>)(std::declval<Container>()));
}

namespace kangaru::v4_compat::detail {
	template<typename Service, typename F, typename... Args>
	concept service_call_callable = v4_source<Service> and requires(Service& service, F&& function, Args&&... args) {
		{ service.call(KANGARU5_FWD(function), KANGARU5_FWD(args)...) };
	};
	
	template<v4_source Service, typename F>
	struct service_call_function {
		Service& service;
		template<typename... Args>
			requires(service_call_callable<Service, typename F::value_type, Args&&...>)
		constexpr auto operator()(Args&&... args) const -> decltype(service.call(F::value, KANGARU5_FWD(args)...)) {
			return service.call(F::value, KANGARU5_FWD(args)...);
		}
	};
	
	template<typename Source, typename Service, typename Function>
	concept autocall_function_invocable =
		    v4_source<Service>
		and forwarded_source<Source>
		and not pointer_to_data_member<typename Function::value_type>
		and callable<
			detail::call_result_t<make_v4_source_injector_function, container_as_source_mapped_service_result_t<typename Service::map, Source&&>>,
			service_call_function<Service, Function>
		>;
	
	template<typename Source, typename Service, typename Function, typename... Services>
	concept autocall_invoke_invocable =
		    v4_source<Service>
		and forwarded_source<Source>
		and std::same_as<kgr::container&, Source>
		and not pointer_to_data_member<typename Function::value_type>
		and (... and v4_source<Services>)
		and requires(kgr::container& container, service_call_function<Service, Function> function) {
			{ container.invoke<Services...>(function) };
		};
	
	template<typename Source, typename Service, typename Function>
	inline constexpr auto autocall_entry_callable = autocall_function_invocable<Source, Service, Function>;
	
	template<typename Source, typename Service, typename Function, typename... Services>
	inline constexpr auto autocall_entry_callable<Source, Service, kgr::invoke<Function, Services...>> =
		autocall_invoke_invocable<Source, Service, Function, Services...>;
	
	template<typename Source, typename Service, typename Functions>
	inline constexpr auto autocall_entries_callable = false;
	
	template<typename Source, typename Service, typename... Functions>
	inline constexpr auto autocall_entries_callable<Source, Service, std::tuple<Functions...>> =
		(... and autocall_entry_callable<Source, Service, Functions>);
	
	struct autocall_second_step {
		template<injectable T, forwarded_source Source, v4_source Service = decltype(std::declval<T>().v4_service())>
			requires(
				    service_with_second_step<Service>
				and autocall_entries_callable<Source, Service, typename Service::autocall_functions>
			)
		constexpr auto operator()(v4_source_wrapper<Service>& object, Source&& source) const -> void {
			std::apply([&](auto... functions) {
				(autocall_one(functions, KANGARU5_FWD(source), object.v4_service()), ...);
			}, typename Service::autocall_functions{});
		}
		
	private:
		template<forwarded_source Source, v4_source Service, typename F>
		static constexpr auto autocall_one(F, Source&& source, Service& service) -> void {
			KANGARU5_NO_ADL(make_v4_source_injector)(KANGARU5_NO_ADL(container_as_source_mapped_service<typename Service::map>)(KANGARU5_FWD(source)))(
				service_call_function<Service, F>{service}
			);
		}
		
		template<v4_source Service, typename F, v4_source... Services>
		static constexpr auto autocall_one(kgr::invoke<F, Services...>, kgr::container& container, Service& service) -> void {
			container.invoke<Services...>(service_call_function<Service, F>{service});
		}
	};
}

namespace kangaru::v4_compat::detail {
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
}

namespace kangaru::v4_compat::kgr {
	template<in_place_constructible Type, detail::map_list Map, std::size_t max_dependencies>
	struct service<Type, detail::autowire_tag<Map, max_dependencies>> : generic_service<Type> {
		template<forwarded_source Source, typename... Args>
			requires(
				detail::inject_constructor_with_additional_args_callable<
					Type,
					detail::call_result_t<
						detail::make_basic_autowire_injector_function<basic_deducer, Map, max_dependencies>,
						detail::container_as_source_mapped_service_result_t<Map, Source>
					>,
					Args&&...
				>
			)
		constexpr service(in_place_t, Source&& source, Args&&... args) :
			generic_service<Type>{in_place,
				in_place_construct{[&] {
					return detail::inject_constructor_with_additional_args<Type>(
						detail::make_basic_autowire_injector<basic_deducer, Map, max_dependencies>(
							detail::container_as_source_mapped_service<Map>(KANGARU5_FWD(source))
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
						detail::make_basic_autowire_injector_function<basic_deducer, Map, max_dependencies>,
						detail::container_as_source_mapped_service_result_t<Map, Source>
					>,
					Args&&...
				>
			)
		constexpr void emplace(Source&& source, Args&&... args) {
			generic_service<Type>::emplace(
				in_place_construct{[&]() {
					return detail::inject_constructor_with_additional_args<Type>(
						detail::make_basic_autowire_injector<basic_deducer, Map, max_dependencies>(
							detail::container_as_source_mapped_service<Map>(KANGARU5_FWD(source))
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
	
	template<typename Type, detail::map_list Map, std::size_t max_dependencies>
	struct single_service<Type, detail::autowire_tag<Map, max_dependencies>> : generic_service<Type>, single {
		template<forwarded_source Source, typename... Args>
			requires(
				detail::inject_constructor_with_additional_args_callable<
					Type,
					detail::call_result_t<
						detail::make_basic_autowire_injector_function<basic_deducer, Map, max_dependencies>,
						detail::container_as_source_mapped_service_result_t<Map, Source&&>
					>,
					Args&&...
				>
			)
		constexpr single_service(in_place_t, Source&& source, Args&&... args) :
			generic_service<Type>{in_place,
				in_place_construct{[&] {
					return detail::inject_constructor_with_additional_args<Type>(
						detail::make_basic_autowire_injector<basic_deducer, Map, max_dependencies>(
							detail::container_as_source_mapped_service<Map>(KANGARU5_FWD(source))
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
						detail::make_basic_autowire_injector_function<basic_deducer, Map, max_dependencies>,
						detail::container_as_source_mapped_service_result_t<Map, Source&&>
					>,
					Args&&...
				>
			)
		constexpr void emplace(Source&& source, Args&&... args) {
			generic_service<Type>::emplace(
				in_place_construct{[&] {
					return detail::inject_constructor_with_additional_args<Type>(
						detail::make_basic_autowire_injector<basic_deducer, Map, max_dependencies>(
							detail::container_as_source_mapped_service<Map>(KANGARU5_FWD(source))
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
	
	template<typename Type, detail::map_list Map, std::size_t max_dependencies>
	struct unique_service<Type, detail::autowire_tag<Map, max_dependencies>> : generic_service<std::unique_ptr<Type>> {
		template<forwarded_source Source, typename... Args>
			requires(
				detail::inject_constructor_with_additional_args_callable<
					Type,
					detail::call_result_t<
						detail::make_basic_autowire_injector_function<basic_deducer, Map, max_dependencies>,
						detail::container_as_source_mapped_service_result_t<Map, Source&&>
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
								detail::make_basic_autowire_injector<basic_deducer, Map, max_dependencies>(
									detail::container_as_source_mapped_service<Map>(KANGARU5_FWD(source))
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
						detail::make_basic_autowire_injector_function<basic_deducer, Map, max_dependencies>,
						detail::container_as_source_mapped_service_result_t<Map, Source&&>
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
								detail::make_basic_autowire_injector<basic_deducer, Map, max_dependencies>(
									detail::container_as_source_mapped_service<Map>(KANGARU5_FWD(source))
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
	
	template<typename Type, detail::map_list Map, std::size_t max_dependencies>
	struct shared_service<Type, detail::autowire_tag<Map, max_dependencies>> : generic_service<std::shared_ptr<Type>> {
		template<forwarded_source Source, typename... Args>
			requires(
				detail::inject_constructor_with_additional_args_callable<
					Type,
					detail::call_result_t<
						detail::make_basic_autowire_injector_function<basic_deducer, Map, max_dependencies>,
						detail::container_as_source_mapped_service_result_t<Map, Source&&>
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
								detail::make_basic_autowire_injector<basic_deducer, Map, max_dependencies>(
									detail::container_as_source_mapped_service<Map>(KANGARU5_FWD(source))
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
						detail::make_basic_autowire_injector_function<basic_deducer, Map, max_dependencies>,
						detail::container_as_source_mapped_service_result_t<Map, Source&&>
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
								detail::make_basic_autowire_injector<basic_deducer, Map, max_dependencies>(
									detail::container_as_source_mapped_service<Map>(KANGARU5_FWD(source))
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
}

namespace kangaru::v4_compat::kgr {
	template<detail::map_list Map, std::size_t max_dependencies = 8>
	using mapped_autowire = detail::autowire_map<service, std::decay_t, Map, max_dependencies>;
	
	template<typename T, detail::map_list Map = map<>, std::size_t max_dependencies = 8>
	using autowire_service = service<T, mapped_autowire<Map, max_dependencies>>;
	
	template<typename T, detail::map_list Map = map<>, std::size_t max_dependencies = 8>
	using autowire_single_service = single_service<T, mapped_autowire<Map, max_dependencies>>;
	
	template<typename T, detail::map_list Map = map<>, std::size_t max_dependencies = 8>
	using autowire_unique_service = unique_service<T, mapped_autowire<Map, max_dependencies>>;
	
	template<typename T, detail::map_list Map = map<>, std::size_t max_dependencies = 8>
	using autowire_shared_service = shared_service<T, mapped_autowire<Map, max_dependencies>>;
}

// operator
namespace kangaru::v4_compat::detail {
	inline constexpr auto dereference(forwarded_object auto&& c) -> auto& {
		return c;
	}
	
	inline constexpr auto dereference(object auto* c) -> auto& {
		return *c;
	}
	
	template<object Container, map_list Map = kgr::map<>>
	struct basic_invoker {
		explicit basic_invoker(std::remove_pointer_t<Container>& container) requires(std::is_pointer_v<Container>) :
			container{std::addressof(container)} {}
		
		explicit basic_invoker(Container container) requires(not std::is_pointer_v<Container>) :
			container{std::move(container)} {}
		
		template<typename F, typename... Args>
			requires(different_from<kgr::map<>, Map> and valid_mapped_invoke<Map, F&&, Args&&...>)
		auto operator()(F&& f, Args&&... args) const -> container_mapped_invoke_result_t<Map, F&&, Args&&...> {
			return dereference(container).invoke(Map{}, KANGARU5_FWD(f), KANGARU5_FWD(args)...);
		}
		
		template<map_list M, typename F, typename... Args>
			requires(std::same_as<kgr::map<>, Map> and valid_mapped_invoke<M, F&&, Args&&...>)
		auto operator()(M map, F&& f, Args&&... args) const -> container_mapped_invoke_result_t<M, F&&, Args&&...> {
			return dereference(container).invoke(map, KANGARU5_FWD(f), KANGARU5_FWD(args)...);
		}
		
		template<map_list M = kgr::map<>, typename F, typename... Args>
			requires(std::same_as<kgr::map<>, Map> and valid_mapped_invoke<M, F&&, Args&&...>)
		auto operator()(F&& f, Args&&... args) const -> container_mapped_invoke_result_t<M, F&&, Args&&...> {
			return dereference(container).invoke(M{}, KANGARU5_FWD(f), KANGARU5_FWD(args)...);
		}
		
	private:
		Container container;
		
		friend auto service_map(basic_invoker) -> kgr::service<
			basic_invoker,
			kgr::dependency<
				detail::conditional_t<
					std::is_pointer_v<Container>,
					kgr::container_service,
					kgr::fork_service
				>
			>
		> { unimplemented_noreturn(); }
	};
	
	template<object Container, v4_source Service>
		requires(not std::derived_from<Service, kgr::single>)
	struct basic_generator {
		explicit basic_generator(std::remove_pointer_t<Container>& container) requires(std::is_pointer_v<Container>) :
			container{std::addressof(container)} {}
		
		explicit basic_generator(Container container) requires(not std::is_pointer_v<Container>) :
			container{std::move(container)} {}
		
		template<typename... Args> requires(valid_service<Service, Args&&...>)
		auto operator()(Args&&... args) const -> kgr::service_type<Service> {
			return dereference(container).template service<Service>(KANGARU5_FWD(args)...);
		}
		
	private:
		Container container;
		
		friend auto service_map(basic_generator) -> kgr::service<
			basic_generator,
			kgr::dependency<
				detail::conditional_t<
					std::is_pointer_v<Container>,
					kgr::container_service,
					kgr::fork_service
				>
			>
		> { unimplemented_noreturn(); }
	};
	
	template<object Container, v4_source Service>
	struct basic_lazy {
	private:
		using rvalue = std::remove_reference_t<kgr::service_type<Service>>&&;
		using pointer = std::remove_cvref_t<kgr::service_type<Service>>*;
		
	public:
		explicit basic_lazy(std::remove_pointer_t<Container>& container) requires(std::is_pointer_v<Container>) :
			container{std::addressof(container)} {}
		
		explicit basic_lazy(Container container) requires(not std::is_pointer_v<Container>) :
			container{std::move(container)} {}
		
		auto get() -> kgr::service_type<Service>& requires(valid_service<Service>) {
			if (!service) {
				service.emplace(dereference(container).template service<Service>());
			}
			
			return service.value();
		}
		
		auto operator->() requires(valid_service<Service>) {
			return &get();
		}
		
		auto operator*() & -> kgr::service_type<Service>& requires(valid_service<Service>) {
			return get();
		}
		
		auto operator*() && -> std::remove_reference_t<kgr::service_type<Service>>&& requires(valid_service<Service>) {
			return std::move(get());
		}
		
	private:
		optional<kgr::service_type<Service>> service;
		Container container;
		
		friend auto service_map(basic_lazy) -> kgr::service<
			basic_lazy,
			kgr::dependency<
				detail::conditional_t<
					std::is_pointer_v<Container>,
					kgr::container_service,
					kgr::fork_service
				>
			>
		> { unimplemented_noreturn(); }
	};
}

namespace kangaru::v4_compat::kgr {
	using invoker = detail::basic_invoker<container*>;
	
	template<detail::map_list Map>
	using mapped_invoker = detail::basic_invoker<container*, Map>;
	
	using forked_invoker = detail::basic_invoker<container>;
	
	template<detail::map_list Map>
	using forked_mapped_invoker = detail::basic_invoker<container, Map>;
	
	template<detail::v4_source Service>
	using generator = detail::basic_generator<container*, Service>;
	
	template<detail::v4_source Service>
	using forked_generator = detail::basic_generator<container, Service>;
	
	template<detail::v4_source Service>
	using lazy = detail::basic_lazy<container*, Service>;
	
	template<detail::v4_source Service>
	using forked_lazy = detail::basic_lazy<container, Service>;
	
	// services
	using invoker_service = service<invoker, dependency<container_service>>;
	
	template<detail::map_list Map>
	using mapped_invoker_service = service<mapped_invoker<Map>, dependency<container_service>>;
	
	using forked_invoker_service = service<forked_invoker, dependency<filtered_fork_service<all>>>;
	
	template<detail::map_list Map, typename Predicate = all>
	using forked_mapped_invoker_service = service<forked_mapped_invoker<Map>, dependency<filtered_fork_service<Predicate>>>;
	
	template<detail::v4_source Service>
	using generator_service = service<generator<Service>, dependency<container_service>>;
	
	template<detail::v4_source Service, typename Predicate = all>
	using forked_generator_service = service<forked_generator<Service>, dependency<filtered_fork_service<Predicate>>>;
	
	template<detail::v4_source Service>
	using lazy_service = service<lazy<Service>, dependency<container_service>>;
	
	template<detail::v4_source Service, typename Predicate = all>
	using forked_lazy_service = service<forked_lazy<Service>, dependency<filtered_fork_service<Predicate>>>;
}

KANGARU5_EXPORT namespace kangaru::v4_compat {
	template<template<typename> typename Mapping, v4_compat::detail::map_list Map = kgr::map<>>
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
			using type = v4_compat::detail::v4_source_wrapper<kgr::mapped_service_t<T, Map>>;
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
	
	template<detail::map_list Map = kgr::map<>>
	struct mapped_service_construction {
		template<injectable Type, forwarded_source Source>
			requires(
				    not detail::v4_container_service_like<kgr::mapped_service_t<Type, Map>>
				and requires{ typename kgr::mapped_service_t<Type, Map>; }
				and std::same_as<Type, kgr::service_type<kgr::mapped_service_t<Type, Map>>>
				and not std::derived_from<kgr::mapped_service_t<Type, Map>, kgr::single>
				and callable<
					detail::call_result_t<detail::make_v4_source_injector_function, Source&&>,
					constructor_function<
						detail::v4_source_wrapper<kgr::mapped_service_t<Type, Map>>
					>
				>
			)
		constexpr auto operator()(Source&& source) const -> Type {
			return kangaru::provide<Type>(detail::make_v4_source_injector(KANGARU5_FWD(source))(
				constructor_function<
					detail::v4_source_wrapper<kgr::mapped_service_t<Type, Map>>
				>{}
			));
		}
		
		template<injectable Type, forwarded_source Source>
			requires(
				    not detail::v4_container_service_like<kgr::mapped_service_t<Type, Map>>
				and requires{ typename kgr::mapped_service_t<Type, Map>; }
				and std::same_as<Type, kgr::service_type<kgr::mapped_service_t<Type, Map>>>
				and not std::derived_from<kgr::mapped_service_t<Type, Map>, kgr::single>
				and not callable<
					detail::call_result_t<detail::make_v4_source_injector_function, Source&&>,
					constructor_function<
						detail::v4_source_wrapper<kgr::mapped_service_t<Type, Map>>
					>
				>
				and callable<
					constructor_function<
						detail::v4_source_wrapper<kgr::mapped_service_t<Type, Map>>
					>,
					Source&&
				>
			)
		constexpr auto operator()(Source&& source) const -> Type {
			return kangaru::provide<Type>(
				constructor<detail::v4_source_wrapper<kgr::mapped_service_t<Type, Map>>>(
					KANGARU5_FWD(source)
				)
			);
		}
		
		template<injectable Type, forwarded_source Source>
			requires(
				    not detail::v4_container_service_like<Type>
				and requires{ typename detail::v4_source_wrapper_type_t<Type>; }
				and not callable<
					detail::call_result_t<detail::make_v4_source_injector_function, Source&&>,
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
		explicit constexpr intrinsic_service(in_place_t, Type object) : object{std::move(object)} {}
		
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
		explicit constexpr intrinsic_service(in_place_t, Type* object) : object{object} {}
		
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
		detail::map_list Map = kgr::map<>,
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
		detail::map_list Map = kgr::map<>,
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
		detail::map_list Map = kgr::map<>,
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
		detail::map_list Map = kgr::map<>,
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
		detail::map_list Map = kgr::map<>,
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
		detail::map_list Map = kgr::map<>,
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
		detail::map_list Map = kgr::map<>,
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
	
	template<detail::map_list Map = kgr::map<>, template<typename> typename Mapping = default_source_mapping>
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

KANGARU5_EXPORT namespace kangaru::v4_compat::kgr {
	using kangaru::optional;
}

KANGARU5_EXPORT namespace kgr = kangaru::v4_compat::kgr;
static_assert(std::same_as<kgr::container, kangaru::v4_compat::kgr::container>);

#include "detail/undef.hpp"

#endif // KANGARU5_COMPATIBILITY_V4_HPP
