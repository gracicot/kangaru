#ifndef KANGARU5_DETAIL_COMPAT_CONTAINER_HPP
#define KANGARU5_DETAIL_COMPAT_CONTAINER_HPP

#include "concepts.hpp"
#include "service_map.hpp"
#include "polymorphic.hpp"
#include "injector.hpp"
#include "injection.hpp"
#include "type_id.hpp"
#include "predicate.hpp"

#ifndef KANGARU5_MODULES
#include "../attributes.hpp"
#include "../container_common.hpp"
#include "../heap_storage.hpp"
#include "../cache_types.hpp"
#include "../cache.hpp"
#endif

#include "../define.hpp"

KANGARU5_EXPORT namespace kangaru::compat::kgr {
	struct container;
}

namespace kangaru::compat::detail {
	template<service_definition Service>
	struct default_or_service {
		using type = Service;
	};
	
	template<service_definition Service>
		requires(requires{ typename Service::default_service; })
	struct default_or_service<Service> {
		using type = typename Service::default_service;
	};
	
	template<service_definition Service>
	using default_or_service_t = typename default_or_service<Service>::type;
	
	struct cached_source {
	private:
		template<injectable T>
		struct mapping {};
		
		template<injectable T> requires(service_definition<T>)
		struct mapping<polymorphic_service_adapter<T>> {
			using service = default_or_service_t<T>;
			using type = with_polymorphic_service_cast<
				with_cast_from<
					service_adapter<service>,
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
	
	struct injected_construct_parameter_construction {
		template<injectable Type, forwarded_source Source>
			requires(
				    std::derived_from<injected_construct_parameter_type_t<Type>, kgr::single>
				and source_of<Source, polymorphic_service_adapter<injected_construct_parameter_type_t<Type>>>
			)
		constexpr auto operator()(Source&& source) const -> Type {
			return Type(
				kangaru::provide<kgr::service_type<injected_construct_parameter_type_t<Type>>>(
					kangaru::provide<polymorphic_service_adapter<injected_construct_parameter_type_t<Type>>>(KANGARU5_FWD(source))
				)
			);
		}
		
		template<injectable Type, forwarded_source Source>
			requires(
				    not std::derived_from<injected_construct_parameter_type_t<Type>, kgr::single>
				and source_of<Source, service_adapter<injected_construct_parameter_type_t<Type>>>
			)
		constexpr auto operator()(Source&& source) const -> Type {
			return Type(
				kangaru::provide<service_adapter<injected_construct_parameter_type_t<Type>>>(KANGARU5_FWD(source))
			);
		}
	};
	
	using container_cache_type = map_insert_as_assign<polymorphic_map<std::unordered_map<type_id, any_source_of_one_ref>>>;
	using container_construction = construction_with_alternative<injected_construct_parameter_construction, basic_exhaustive_construction<make_service_injector_function>>;
	using container_cache_type_base = polymorphic_map<std::unordered_map<type_id, any_source_of_one_ref>>;
	
	struct throw_if_service_not_found {
		template<typename Service>
			requires(
				(
					   std::derived_from<service_adapter_type_t<Service>, kgr::supplied>
					or std::derived_from<service_adapter_type_t<Service>, kgr::abstract>
				) and not requires{ typename service_adapter_type_t<Service>::default_service; }
			)
		constexpr auto provide() const -> Service {
			if constexpr (std::derived_from<service_adapter_type_t<Service>, kgr::supplied>) {
				throw kgr::supplied_not_found{};
			} else {
				throw kgr::abstract_not_found{};
			}
		}
	};
	
	inline constexpr auto compat_container_base() {
		return make_container_base(allow_assume_cached, throw_if_service_not_found{}, none_source{}).source;
	}
	
	using compat_container_base_t = decltype(compat_container_base());
	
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

	template<typename Container, typename State>
	constexpr auto container_source(Container& container, State& state) {
		auto rebound_state = State::rebind(
			KANGARU5_FWD(state),
			KANGARU5_NO_ADL(fwd_ref)(KANGARU5_FWD(state).source)
		);
		
		return with_recursion{
			with_alternative{
				KANGARU5_NO_ADL(make_source_with_passthrough<5>)(
					cache_with_two_step_init{
						rebound_state,
						call_second_step_with_transformed_source{
							second_step_from_attribute{},
							detail::get_container_from_source{},
						}
					}
				),
				composed_source{
					external_reference_source{container},
					KANGARU5_NO_ADL(fwd_ref)(KANGARU5_FWD(state).source.source.source.source)
				},
			},
		};
	}
	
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
	
	template<map_list Map, typename Container, typename S>
	inline constexpr auto make_source_with_service_map_lookup_from_container_source(Container& container, S& state) {
		return KANGARU5_NO_ADL(make_source_with_service_map_lookup<Map>)(KANGARU5_NO_ADL(container_source)(container, state));
	}
}

KANGARU5_EXPORT namespace kangaru::compat::kgr {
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
										KANGARU5_NO_ADL(seal_source)(detail::compat_container_base()),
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
								sealed_source<detail::compat_container_base_t>,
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
		template<injectable T> requires(map_exists_for<T, kgr::map<>>)
		constexpr auto provide() -> T
			requires(
				source_of<decltype(detail::make_source_with_service_map_lookup_from_container_source<map<>>(*this, state)), T>
			)
		{
			return kangaru::provide<T>(detail::make_source_with_service_map_lookup_from_container_source<map<>>(*this, state));
		}
		
		template<service_definition Service>
			requires(std::derived_from<Service, single>)
		constexpr auto service() -> service_type<Service>
			requires(
				source_of<
					decltype(detail::container_source(*this, state)),
					polymorphic_service_adapter<Service>
				>
			)
		{
			return kangaru::provide<service_type<Service>>(kangaru::provide<polymorphic_service_adapter<Service>>(detail::container_source(*this, state)));
		}
		
		template<service_definition Service, typename... Args>
			requires(not std::derived_from<Service, single>)
		constexpr auto service(Args&&... args)
			-> service_type<Service>
			requires(
				detail::inject_constructor_with_additional_args_callable<
					service_adapter<Service>,
					detail::call_result_t<make_service_injector_function, decltype(detail::container_source(*this, state))>,
					Args&&...
				>
			)
		{
			auto service = detail::inject_constructor_with_additional_args<service_adapter<Service>>(
				KANGARU5_NO_ADL(make_service_injector)(detail::container_source(*this, state)),
				KANGARU5_FWD(args)...
			);
			static_assert(callable_template_1t<second_step_from_attribute, decltype(service), decltype(service)&, container&>);
			second_step_from_attribute{}.operator()<decltype(service)>(service, *this);
			return kangaru::provide<service_type<Service>>(std::move(service));
		}
		
		template<map_list Map = map<>, typename Function, typename... Args>
			requires(not map_list<Function>)
		constexpr auto invoke(Function&& function, Args&&... args)
			-> detail::call_result_t<
				detail::inject_with_additional_args_function,
				detail::call_result_t<make_service_injector_function, decltype(detail::make_source_with_service_map_lookup_from_container_source<Map>(*this, state))>,
				Function&&,
				Args&&...
			>
			requires(
				detail::inject_with_additional_args_callable<
					detail::call_result_t<make_service_injector_function, decltype(detail::make_source_with_service_map_lookup_from_container_source<Map>(*this, state))>,
					Function&&,
					Args&&...
				>
			)
		{
			return detail::inject_with_additional_args(
				KANGARU5_NO_ADL(make_service_injector)(detail::make_source_with_service_map_lookup_from_container_source<Map>(*this, state)),
				KANGARU5_FWD(function),
				KANGARU5_FWD(args)...
			);
		}
		
		template<map_list Map, typename Function, typename... Args>
		constexpr auto invoke(Map, Function&& function, Args&&... args) -> decltype(invoke<Map>(KANGARU5_FWD(function), KANGARU5_FWD(args)...)) {
			return invoke<Map>(KANGARU5_FWD(function), KANGARU5_FWD(args)...);
		}
		
		template<service_definition... Services, typename Function, typename... Args>
			requires(sizeof...(Services) > 0 and callable<Function&&, service_type<Services>..., Args&&...>)
		constexpr auto invoke(Function&& function, Args&&... args) -> decltype(
			KANGARU5_FWD(function)(service<Services>()..., KANGARU5_FWD(args)...)
		) {
			return KANGARU5_FWD(function)(service<Services>()..., KANGARU5_FWD(args)...);
		}
		
		template<service_definition Service>
			requires(
				cache_map_stores<detail::container_cache_type, polymorphic_service_adapter<Service>>
			)
		bool contains() {
			constexpr auto id = KANGARU5_NO_ADL(type_id_for<polymorphic_service_adapter<Service>>)();
			auto& cache = state;
			return cache.contains(id);
		}
		
		template<service_definition Service, typename... Args>
			requires(
				cache_map_stores<detail::container_cache_type, polymorphic_service_adapter<Service>>
			)
		constexpr auto emplace(Args&&... args) -> bool
			requires(
				detail::inject_constructor_with_additional_args_callable<
					service_adapter<Service>,
					detail::call_result_t<make_service_injector_function, decltype(detail::container_source(*this, state))>,
					Args&&...
				>
			)
		{
			return contains<Service>() ? false : (replace<Service>(KANGARU5_FWD(args)...), true);
		}
		
		template<service_definition Service, typename... Args>
			requires(
				cache_map_stores<detail::container_cache_type, polymorphic_service_adapter<Service>>
			)
		constexpr auto replace(Args&&... args)
			-> void
			requires(
				detail::inject_constructor_with_additional_args_callable<
					service_adapter<Service>,
					detail::call_result_t<make_service_injector_function, decltype(detail::container_source(*this, state))>,
					Args&&...
				>
			)
		{
			using contained_type = with_polymorphic_service_cast<with_cast_from<service_adapter<Service>, service_type<Service>>, service_type<Service>>;
			constexpr auto id = KANGARU5_NO_ADL(type_id_for<polymorphic_service_adapter<Service>>)();
			
			auto& heap_storage = state.source.source;
			auto& cache = state;
			
			auto const ptr = heap_storage.template emplace<contained_type>(
				in_place_construct{[&] {
					return contained_type{
						with_cast_from<service_adapter<Service>, service_type<Service>>{
							detail::inject_constructor_with_additional_args<service_adapter<Service>>(
								KANGARU5_NO_ADL(make_service_injector)(detail::container_source(*this, state)),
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
				if (predicate(type)) {
					auto elem = std::array{std::pair{type, source}};
					state.insert(elem.begin(), elem.end());
				}
			}
		}
		
		template<typename Predicate = all>
		auto fork(Predicate predicate = {}) const& -> container {
			auto cache = detail::container_cache_type{};
			
			for (auto const& [type, source] : state) {
				if (predicate(type)) {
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

KANGARU5_EXPORT namespace kangaru::compat {
	template<typename Type>
	concept container_service_like =
		    service_definition<Type>
		and (
			std::same_as<kgr::container_service, Type>
			or detail::is_specialisation_of_v<kgr::filtered_fork_service, Type>
		);
	
	template<typename Service, typename... Args>
	concept valid_service =
		    service_definition<Service>
		and requires(kgr::container& container, Args&&... args) {
			{ container.service<Service>(KANGARU5_FWD(args)...) } -> std::same_as<kgr::service_type<Service>>;
		};
	
	template<typename Function, typename... Args>
	concept valid_invoke =
		    forwarded_function<Function>
		and requires(kgr::container& container, Args&&... args) {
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
	struct source_from_mapped_container {
		explicit source_from_mapped_container(kgr::container& container) : c{std::addressof(container)} {}
		
		template<injectable T, forwarded<source_from_mapped_container> Self>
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
	
	template<map_list Map>
	constexpr auto make_source_from_mapped_container(kgr::container& container) {
		return source_from_mapped_container<Map>{container};
	}
	
	template<map_list Map = kgr::map<>>
	constexpr auto make_source_from_mapped_container_or_fwd_ref(kgr::container& container) {
		return source_from_mapped_container<Map>{container};
	}
	
	template<map_list Map = kgr::map<>, forwarded_source Source>
	constexpr auto make_source_from_mapped_container_or_fwd_ref(Source&& source) {
		return KANGARU5_NO_ADL(fwd_ref)(KANGARU5_FWD(source));
	}
	
	template<map_list Map, typename Container>
	using make_source_from_mapped_container_or_fwd_ref_result_t = decltype(KANGARU5_NO_ADL(make_source_from_mapped_container_or_fwd_ref<Map>)(std::declval<Container>()));
}

#include "../undef.hpp"

#endif // KANGARU5_DETAIL_COMPAT_CONTAINER_HPP

