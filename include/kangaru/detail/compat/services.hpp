#ifndef KANGARU5_DETAIL_COMPAT_SERVICES_HPP
#define KANGARU5_DETAIL_COMPAT_SERVICES_HPP

#include "single.hpp"
#include "construct_function.hpp"
#include "injection.hpp"

#ifndef KANGARU5_MODULES
#include "../constructor.hpp"

#include <type_traits>
#include <concepts>
#include <memory>
#include <functional>
#include <utility>
#endif

#include "../define.hpp"

KANGARU5_EXPORT namespace kangaru::compat::kgr {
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
			object(KANGARU5_NO_ADL(constructor<Type>)(KANGARU5_FWD(args)...)) {}
		
		template<typename... Args>
			requires(constructor_callable<Type, Args&&...>)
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
	
	template<typename... Args>
	using dependency = std::tuple<Args...>;
}

namespace kangaru::compat::detail {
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

KANGARU5_EXPORT namespace kangaru::compat::kgr {
	template<typename Type, typename Deps = dependency<>>
	struct single_service : detail::basic_service<Type, Deps>, single {
		using detail::basic_service<Type, Deps>::basic_service;
		
		constexpr auto forward() -> Type& {
			return this->instance();
		}
	};
	
	template<typename Type>
	struct extern_service : single_service<Type&>, supplied {};
	
	template<typename Type, typename Deps = dependency<>>
	struct service : detail::basic_service<Type, Deps> {
		using detail::basic_service<Type, Deps>::basic_service;
		
		constexpr auto forward() -> Type {
			return std::move(this->instance());
		}
	};
	
	template<typename, typename = dependency<>>
	struct unique_service;
	
	template<typename Type, typename... Deps>
	struct unique_service<Type, dependency<Deps...>> {
		unique_service() = default;
		
		template<typename... Args>
			requires(constructor_callable<Type, Args&&...>)
		explicit(sizeof...(Args) == 0) constexpr unique_service(in_place_t, Args&&... args) :
			object{std::make_unique<Type>(KANGARU5_NO_ADL(construct_in_place<Type>)(KANGARU5_FWD(args)...))} {}
		
		template<typename... Args>
			requires(constructor_callable<Type, Args&&...>)
		void emplace(Args&&... args) {
			object = std::make_unique<Type>(KANGARU5_NO_ADL(construct_in_place<Type>)(KANGARU5_FWD(args)...));
		}
		
		template<forwarded<std::unique_ptr<Type>> Arg>
			requires(std::assignable_from<std::unique_ptr<Type>&, Arg&&>)
		void emplace(Arg&& instance) {
			object = std::move(instance);
		}
		
		template<typename... Args>
		static constexpr auto construct(kgr::inject_t<Deps>... deps, Args&&... args) -> kgr::inject_result<kgr::service_type<Deps>..., Args...> {
			return kgr::inject(deps.forward()..., KANGARU5_FWD(args)...);
		}
		
		constexpr auto forward() -> std::unique_ptr<Type> {
			return std::move(object);
		}
		
		template<typename T, typename... Args>
		constexpr auto call(T method, Args&&... args) -> std::invoke_result_t<T, Type&, Args...> {
			return std::invoke(method, *object, KANGARU5_FWD(args)...);
		}
		
	protected:
		constexpr auto instance() -> std::unique_ptr<Type>& {
			return object;
		}
		
	private:
		std::unique_ptr<Type> object;
	};
	
	template<typename, typename = dependency<>>
	struct shared_service;
	
	template<typename Type, typename... Deps>
	struct shared_service<Type, dependency<Deps...>> : single {
		shared_service() = default;
		
		template<typename... Args>
			requires(constructor_callable<Type, Args&&...>)
		explicit(sizeof...(Args) == 0) constexpr shared_service(in_place_t, Args&&... args) :
			object{std::make_shared<Type>(KANGARU5_NO_ADL(construct_in_place<Type>)(KANGARU5_FWD(args)...))} {}
		
		template<typename... Args>
			requires(constructor_callable<Type, Args&&...>)
		void emplace(Args&&... args) {
			object = std::make_shared<Type>(KANGARU5_NO_ADL(construct_in_place<Type>)(KANGARU5_FWD(args)...));
		}
		
		template<forwarded<std::shared_ptr<Type>> Arg>
			requires(std::assignable_from<std::shared_ptr<Type>&, Arg&&>)
		void emplace(Arg&& instance) {
			object = KANGARU5_FWD(instance);
		}
		
		template<typename... Args>
		static constexpr auto construct(kgr::inject_t<Deps>... deps, Args&&... args) -> kgr::inject_result<kgr::service_type<Deps>..., Args...> {
			return kgr::inject(deps.forward()..., KANGARU5_FWD(args)...);
		}
		
		constexpr auto forward() -> std::shared_ptr<Type> {
			return object;
		}
		
		template<typename T, typename... Args>
		constexpr auto call(T method, Args&&... args) -> std::invoke_result_t<T, Type&, Args...> {
			return std::invoke(method, *object, KANGARU5_FWD(args)...);
		}
		
	protected:
		constexpr auto instance() -> std::shared_ptr<Type>& {
			return object;
		}
		
	private:
		std::shared_ptr<Type> object;
	};
	
	template<typename Type>
	struct extern_shared_service : shared_service<Type>, supplied {
		using shared_service<Type>::shared_service;
		
		static constexpr auto construct(std::shared_ptr<Type> instance) -> inject_result<std::shared_ptr<Type>> {
			return inject(std::move(instance));
		}
	};
	
	template<typename T>
	struct abstract_service : abstract {
		auto forward() -> T&;
	};
	
	template<typename T>
	struct abstract_shared_service : abstract {
		auto forward() -> std::shared_ptr<T>;
	};
}

#include "../undef.hpp"

#endif // KANGARU5_DETAIL_COMPAT_SERVICES_HPP
