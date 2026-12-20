#ifndef KANGARU5_DETAIL_MODULAR_CONTAINER_HPP
#define KANGARU5_DETAIL_MODULAR_CONTAINER_HPP
// IWYU pragma: private, include <kangaru/kangaru.hpp>

#include "source.hpp"
#include "source_types.hpp"
#include "source_wrappers.hpp"
#include "utility.hpp"
#include "incremental_source.hpp"
#include "in_place.hpp"
#include "recursive_source.hpp"
#include "injector.hpp"

#ifndef KANGARU5_MODULES
#include <utility>
#include <type_traits>
#endif

#include "define.hpp"

namespace kangaru::detail::modular_container_private {
	template<spread_callable<1> Function, construction Construction>
	struct module_initializer {
		explicit constexpr module_initializer(Function function) : function{std::move(function)} {}
		constexpr module_initializer(Function function, Construction construction) :
			function{std::move(function)}, construction{std::move(construction)} {}
		
		template<forwarded_source Source>
		constexpr auto operator()(Source&& source) && ->
			with_source_reference_wrapping<
				reference_source<
					call_result_t<
						call_result_t<
							make_strict_optional_injector_function,
							ref_result_t<
								with_recursion<
									with_construction<std::remove_reference_t<Source>, Construction>
								> const&
							>
						>&,
						Function&&
					>
				>
			>
		requires(
			callable<
				call_result_t<
					make_strict_optional_injector_function,
					ref_result_t<
						with_recursion<
							with_construction<std::remove_reference_t<Source>, Construction>
						> const&
					>
				>&,
				Function&&
			>
		) {
			auto const injection_source = with_recursion{with_construction{KANGARU5_FWD(source), construction}};
			auto injector = make_strict_optional_injector(KANGARU5_NO_ADL(ref)(injection_source));
			using type = decltype(std::move(injector)(std::move(function)));
			auto construct_source = in_place_construct{[&]() -> type { return std::move(injector)(std::move(function)); }};
			return with_source_reference_wrapping{reference_source<type>{std::move(construct_source)}};
		};
		
	private:
		Function function;
		
		KANGARU5_NO_UNIQUE_ADDRESS
		Construction construction = {};
	};
	
	// This type is to workaround clang 18 and older. If those entities are defined in the private scope of a class,
	// clang will reject this code.
	template<typename...  Modules>
	struct modular_container_base {
		template<typename T, std::size_t... S> requires(sizeof...(Modules) > 0)
		consteval static auto index_of(std::index_sequence<S...>) {
			return ((source_of<source_reference_wrapper<spread_call_result_t<Modules, 1>>, T> ? S : 0) + ...);
		}
		
		struct module_for_type {
			template<injectable T> requires(sizeof...(Modules) > 0)
			using type = std::tuple_element_t<
				index_of<T>(std::index_sequence_for<Modules...>{}),
				std::tuple<source_reference_wrapper<spread_call_result_t<Modules, 1>>...>
			>;
		};
	};
	
	template<typename...  Modules>
	struct modular_container_base_const {
		template<typename T, std::size_t... S> requires(sizeof...(Modules) > 0)
		consteval static auto index_of(std::index_sequence<S...>) {
			return ((source_of<source_reference_wrapper<spread_call_result_t<Modules, 1> const>, T> ? S : 0) + ...);
		}
		
		struct module_for_type {
			template<injectable T> requires(sizeof...(Modules) > 0)
			using type = std::tuple_element_t<
				index_of<T>(std::index_sequence_for<Modules...>{}),
				std::tuple<source_reference_wrapper<spread_call_result_t<Modules, 1> const>...>
			>;
		};
	};
} // namespace kangaru::detail::modular_container_private

KANGARU5_EXPORT namespace kangaru {
	template<construction Construction = exhaustive_construction, spread_callable<1>... Modules>
		requires(
			std::constructible_from<
				incremental_source<
					detail::modular_container_private::module_initializer<Modules, Construction>...
				>,
				detail::modular_container_private::module_initializer<Modules, Construction>...
			>
		)
	struct modular_container {
	private:
		using impl_type = incremental_source<detail::modular_container_private::module_initializer<Modules, Construction>...>;
		
		template<forwarded<modular_container> Self>
		static constexpr auto container_source(Self&& source) {
			using base = detail::conditional_t<
				std::is_const_v<std::remove_reference_t<Self>>,
				detail::modular_container_private::modular_container_base_const<Modules...>,
				detail::modular_container_private::modular_container_base<Modules...>
			>;
			
			return with_recursion{
				with_construction{
					sealed_source{
						KANGARU5_NO_ADL(make_source_with_provide_using_source<
							base::module_for_type::template type
						>)(
							KANGARU5_NO_ADL(fwd_ref)(KANGARU5_FWD(source).impl)
						)
					},
					source.construction
				}
			};
		}
		
		template<forwarded<modular_container> Self>
		using container_source_t = decltype(container_source(std::declval<Self>()));
		
	public:
		template<typename... M>
			requires(true and ... and (spread_callable<std::decay_t<M>, 1> and std::constructible_from<Modules, M&&>))
		constexpr modular_container(Construction construction, M&&... modules) requires(not spread_callable<Construction, 1>) :
			impl{detail::modular_container_private::module_initializer<Modules, Construction>{KANGARU5_FWD(modules), construction}...},
			construction{std::move(construction)} {}
		
		template<typename... M>
			requires(true and ... and (spread_callable<std::decay_t<M>, 1> and std::constructible_from<Modules, M&&>))
		explicit(sizeof...(Modules) == 1) constexpr modular_container(M&&... modules) requires(std::default_initializable<Construction>) :
			impl{detail::modular_container_private::module_initializer<Modules, Construction>{KANGARU5_FWD(modules)}...} {}
		
		template<injectable T, forwarded<modular_container> Self> requires(source_of<container_source_t<Self>, T>)
		constexpr KANGARU5_PROVIDE_FUNCTION_FRIEND auto provide(KANGARU5_PROVIDE_FUNCTION_THIS Self&& source) -> T {
			return kangaru::provide<T>(container_source(KANGARU5_FWD(source)));
		}
		
	private:
		impl_type impl;
		
		KANGARU5_NO_UNIQUE_ADDRESS
		Construction construction = {};
	};
	
	template<construction Construction, spread_callable<1>... Modules>
		requires(not spread_callable<Construction, 1>)
	modular_container(Construction, Modules...) -> modular_container<Construction, Modules...>;
	
	template<spread_callable<1>... Modules>
	modular_container(Modules...) -> modular_container<exhaustive_construction, Modules...>;
	
	template<typename... Modules> requires((... and spread_callable<Modules, 1>))
	using module_dependencies = tied_source<spread_call_result_t<std::decay_t<Modules>, 1>...>;
} // namespace kangaru

#include "undef.hpp"

#endif // KANGARU5_DETAIL_MODULAR_CONTAINER_HPP
