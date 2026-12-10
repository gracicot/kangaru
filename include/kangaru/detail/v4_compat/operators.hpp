#ifndef KANGARU5_DETAIL_COMPATIBILITY_V4_OPERATORS_HPP
#define KANGARU5_DETAIL_COMPATIBILITY_V4_OPERATORS_HPP

#include "service_map.hpp"
#include "services.hpp"
#include "container.hpp"

#ifndef KANGARU5_MODULES
#include "../concepts.hpp"
#include "../optional.hpp"

#include <memory>
#endif

#include "../define.hpp"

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
	
	template<object Container, service_definition Service>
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
	
	template<object Container, service_definition Service>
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

KANGARU5_EXPORT namespace kangaru::v4_compat::kgr {
	using invoker = detail::basic_invoker<container*>;
	
	template<map_list Map>
	using mapped_invoker = detail::basic_invoker<container*, Map>;
	
	using forked_invoker = detail::basic_invoker<container>;
	
	template<map_list Map>
	using forked_mapped_invoker = detail::basic_invoker<container, Map>;
	
	template<service_definition Service>
	using generator = detail::basic_generator<container*, Service>;
	
	template<service_definition Service>
	using forked_generator = detail::basic_generator<container, Service>;
	
	template<service_definition Service>
	using lazy = detail::basic_lazy<container*, Service>;
	
	template<service_definition Service>
	using forked_lazy = detail::basic_lazy<container, Service>;
	
	// services
	using invoker_service = service<invoker, dependency<container_service>>;
	
	template<map_list Map>
	using mapped_invoker_service = service<mapped_invoker<Map>, dependency<container_service>>;
	
	using forked_invoker_service = service<forked_invoker, dependency<filtered_fork_service<all>>>;
	
	template<map_list Map, typename Predicate = all>
	using forked_mapped_invoker_service = service<forked_mapped_invoker<Map>, dependency<filtered_fork_service<Predicate>>>;
	
	template<service_definition Service>
	using generator_service = service<generator<Service>, dependency<container_service>>;
	
	template<service_definition Service, typename Predicate = all>
	using forked_generator_service = service<forked_generator<Service>, dependency<filtered_fork_service<Predicate>>>;
	
	template<service_definition Service>
	using lazy_service = service<lazy<Service>, dependency<container_service>>;
	
	template<service_definition Service, typename Predicate = all>
	using forked_lazy_service = service<forked_lazy<Service>, dependency<filtered_fork_service<Predicate>>>;
}


#include "../undef.hpp"

#endif // KANGARU5_DETAIL_COMPATIBILITY_V4_OPERATORS_HPP
