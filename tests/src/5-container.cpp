#include "container_test_helper.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_template_test_macros.hpp>
#include <kangaru/kangaru.hpp>
#include <map>

#include <fmt/core.h>

struct service_a {
	service_a() = default;
	int i;
	friend auto attribute(kangaru::allow_runtime_caching<service_a&>) -> std::true_type;
};

struct service_b {
	service_a& a;
	
	friend auto attribute(kangaru::allow_runtime_caching<service_b&>) -> std::true_type;
};

struct service_non_strict {
	service_a const& a;
	
	friend auto attribute(kangaru::allow_runtime_caching<service_non_strict&>) -> std::true_type;
};

struct service_aggregate {
	service_a& sa;
	service_b& sb;
};

struct service_c {
	explicit service_c(service_aggregate services) noexcept : services{services} {}
	service_aggregate services;
	
	friend auto attribute(kangaru::allow_runtime_caching<service_c&>) -> std::true_type;
};

struct service_d {
	explicit service_d(service_c& c, service_aggregate services) noexcept : sc{c}, services{services} {}
	service_c& sc;
	service_aggregate services;
	
	friend auto attribute(kangaru::allow_runtime_caching<std::shared_ptr<service_d>>) -> std::true_type;
};

struct stateful_source {
	constexpr auto provide() {
		return ++state;
	}
	
	int state;
};

struct int_source {
	auto provide() & -> int {
		return 3;
	}
	
	auto provide() && -> int {
		return 4;
	}
	
	auto provide() const& -> int {
		return 5;
	}
	
	auto provide() const&& -> int {
		return 6;
	}
};

struct int_wrapper {
	int i;
};

struct service_child_1 : service_a {
	service_child_1() = default;
	friend auto attribute(kangaru::allow_runtime_caching<service_child_1&>) -> std::true_type;
	friend auto attribute(kangaru::overrides_in_cache<service_child_1&>) -> service_a&;
};

struct service_child_2 : service_a {
	service_child_2() = default;
	friend auto attribute(kangaru::allow_runtime_caching<service_child_2&>) -> std::true_type;
	friend auto attribute(kangaru::overrides_in_cache<service_child_2&>) -> service_a&;
};

struct shared_abstract {
	shared_abstract() = default;
	std::int32_t value;
	friend auto attribute(kangaru::allow_runtime_caching<std::shared_ptr<shared_abstract>>) -> std::true_type;
};

struct shared_concrete : shared_abstract {
	shared_concrete() = default;
	friend auto attribute(kangaru::allow_runtime_caching<std::shared_ptr<shared_concrete>>) -> std::true_type;
	friend auto attribute(kangaru::overrides_in_cache<std::shared_ptr<shared_concrete>>)
		-> std::shared_ptr<shared_abstract>;
};

struct dynamic_provided_abstract {
	explicit constexpr dynamic_provided_abstract(std::int32_t value) : value{value} {}
	virtual ~dynamic_provided_abstract() = 0;
	
	std::int32_t value;
	
	friend auto attribute(kangaru::assume_runtime_cached<std::shared_ptr<dynamic_provided_abstract>>) -> std::true_type;
};

dynamic_provided_abstract::~dynamic_provided_abstract() = default;

struct dynamic_provided_concrete : dynamic_provided_abstract {
	explicit constexpr dynamic_provided_concrete(std::int32_t value) : dynamic_provided_abstract{value} {}
	
	friend auto attribute(kangaru::assume_runtime_cached<std::shared_ptr<dynamic_provided_concrete>>) -> std::true_type;
	friend auto attribute(kangaru::overrides_in_cache<std::shared_ptr<dynamic_provided_concrete>>)
		-> std::shared_ptr<dynamic_provided_abstract>;
};

struct has_second_step {
	has_second_step() = default;
	int a = 0;
	
	static auto init(has_second_step& instance) -> void {
		instance.a += 9;
	}
	
	friend auto attribute(kangaru::allow_runtime_caching<has_second_step&>) -> std::true_type;
	friend auto attribute(kangaru::second_step_init<has_second_step&>) -> kangaru::call_function<
		[](has_second_step& instance, [[maybe_unused]] kangaru::forwarded_source auto&& source) {
			has_second_step::init(instance);
		}
	>;
};

struct non_cached_with_second_step {
	explicit constexpr non_cached_with_second_step(has_second_step first) : first{first} {}
	has_second_step first;
	int a = 0;
	
	static auto init(non_cached_with_second_step& instance) -> void {
		instance.a += 9;
	}
	
	friend auto attribute(kangaru::second_step_init<non_cached_with_second_step>) -> kangaru::call_function<
		[](non_cached_with_second_step& instance, [[maybe_unused]] kangaru::forwarded_source auto&& source) {
			non_cached_with_second_step::init(instance);
		}
	>;
};

struct circular_dep_2;

struct circular_dep_1 {
	circular_dep_1() = default;
	std::shared_ptr<circular_dep_2> dep;
	
	friend auto attribute(kangaru::allow_runtime_caching<circular_dep_1&>) -> std::true_type;
	friend auto attribute(kangaru::second_step_init<circular_dep_1&>) ->
		kangaru::assign_member<&circular_dep_1::dep>;
};

struct circular_dep_2 {
	circular_dep_1& dep;
	friend auto attribute(kangaru::allow_runtime_caching<std::shared_ptr<circular_dep_2>>) -> std::true_type;
};

struct deep_circular_1;

struct deep_circular_4 {
	deep_circular_4() { fmt::println("dc4"); }
	std::weak_ptr<deep_circular_1> dep;
	
	friend auto attribute(kangaru::allow_runtime_caching<std::shared_ptr<deep_circular_4>>) -> std::true_type;
	friend auto attribute(kangaru::second_step_init<std::shared_ptr<deep_circular_4>>) ->
		kangaru::call_second_step_on_dereference<kangaru::assign_member<&deep_circular_4::dep, std::shared_ptr<deep_circular_1>>>;
};

struct deep_circular_3 {
	deep_circular_3() { fmt::println("dc3"); }
	std::shared_ptr<deep_circular_4> dep;
	
	friend auto attribute(kangaru::allow_runtime_caching<std::shared_ptr<deep_circular_3>>) -> std::true_type;
	friend auto attribute(kangaru::second_step_init<std::shared_ptr<deep_circular_3>>) ->
		kangaru::call_second_step_on_dereference<kangaru::assign_member<&deep_circular_3::dep>>;
};

struct deep_circular_2 {
	deep_circular_2() { fmt::println("dc2"); }
	std::shared_ptr<deep_circular_3> dep;
	
	friend auto attribute(kangaru::allow_runtime_caching<std::shared_ptr<deep_circular_2>>) -> std::true_type;
	friend auto attribute(kangaru::second_step_init<std::shared_ptr<deep_circular_2>>) ->
		kangaru::call_second_step_on_dereference<kangaru::assign_member<&deep_circular_2::dep>>;
};

struct deep_circular_1 {
	deep_circular_1() { fmt::println("dc1"); }
	std::shared_ptr<deep_circular_2> dep;
	
	friend auto attribute(kangaru::allow_runtime_caching<std::shared_ptr<deep_circular_1>>) -> std::true_type;
	friend auto attribute(kangaru::second_step_init<std::shared_ptr<deep_circular_1>>) ->
		kangaru::call_second_step_on_dereference<kangaru::assign_member<&deep_circular_1::dep>>;
};

struct alias_container {
	static auto make_container(auto&&... args) {
		return kangaru::container{std::forward<decltype(args)>(args)...};
	}
};

struct alias_polymorphic_container {
	static auto make_container(auto&&... args) {
		return kangaru::polymorphic_container{std::forward<decltype(args)>(args)...};
	}
};

TEMPLATE_TEST_CASE("Container act a bit like kangaru 4", "[container]",
	(alias_container),
	(alias_polymorphic_container)
) {
	auto container = TestType::make_container();
	
	static_assert(not kangaru::source_of<decltype(container)&, empty>);
	static_assert(kangaru::source_of<decltype(container)&, empty_injectable>);
	
	if constexpr (std::same_as<TestType, alias_polymorphic_container>) {
		auto c = TestType::make_container(kangaru::none_source{}, kangaru::exhaustive_construction{}, kangaru::polymorphic_map<std::map<kangaru::type_id, kangaru::any_source_of_one_ref>>{});
		c.template provide<service_c&>();
	} else {
		auto c = TestType::make_container(kangaru::none_source{}, kangaru::exhaustive_construction{}, std::map<kangaru::type_id, void*>{});
		c.template provide<service_c&>();
	}
	
	SECTION("Default construction is non strict") {
		static_assert(kangaru::source_of<decltype(container)&, service_non_strict>);
		
		SECTION("Can replace construction with strict") {
			auto container = TestType::make_container(
				kangaru::none_source{},
				kangaru::exhaustive_strict_construction{}
			);
			
			static_assert(kangaru::source_of<decltype(container)&, service_b&>);
			static_assert(not kangaru::source_of<decltype(container)&, service_non_strict&>);
		}
	}
	
	SECTION("Allow replacing") {
		auto& a1 = container.template provide<service_a&>();
		CHECK(container.template has_in_cache<service_a&>());
		auto& a2 = container.template replace<service_a&>(kangaru::reference_source<service_a>{});
		auto& a3 = container.template provide<service_a&>();
		
		CHECK(std::addressof(a1) != std::addressof(a2));
		CHECK(std::addressof(a2) == std::addressof(a3));
	}
	
	SECTION("Containers are movable") {
		auto& a1 = container.template provide<service_a&>();
		auto c = std::move(container);
		container = {};
		auto& a2 = c.template provide<service_a&>();
		CHECK(std::addressof(a1) == std::addressof(a2));
	}
	
	SECTION("Allow replacing instances") {
		SECTION("Replacing keeps old instance alive") {
			auto& b = container.template provide<service_b&>();
			REQUIRE(container.template has_in_cache<service_a&>());
			REQUIRE(container.template has_in_cache<service_b&>());
			
			SECTION("Can get directly from cache") {
				auto b_ref = std::as_const(container).template get_from_cache<service_b&>();
				REQUIRE(b_ref);
				CHECK(std::addressof(*b_ref) == std::addressof(b));
			}
			
			container.template replace<service_a&>(kangaru::reference_source{service_a{}});
			auto& a = kangaru::provide<service_a&>(container);
			CHECK(std::addressof(a) != std::addressof(b.a));
		}
		
		SECTION("Replacing without override") {
			REQUIRE(not container.template has_in_cache<service_a&>());
			
			SECTION("Access empty cache") {
				auto a_ref = std::as_const(container).template get_from_cache<service_a&>();
				REQUIRE(not a_ref);
			}
			
			auto& a1 = container.template provide<service_a&>();
			REQUIRE(container.template has_in_cache<service_a&>());
			a1.i = 8;
			
			auto injector = kangaru::make_spread_injector(kangaru::ref(container));
			auto& ac2 = container.template replace<service_a&>(kangaru::in_place_construct{[&]{
				return injector([](service_a& previous) {
					auto new_value = service_a{};
					new_value.i = previous.i - 1;
					return kangaru::reference_source{new_value};
				});
			}});
			
			auto& a2 = container.template provide<service_a&>();
			CHECK(a2.i == 7);
			CHECK(std::addressof(a2) == std::addressof(ac2));
			
			auto new_value = service_a{};
			new_value.i = 2;
			container.template replace<service_a&>(kangaru::reference_source{new_value});
			
			CHECK(kangaru::provide<service_a&>(container).i == 2);
		}
		
		SECTION("Replacing with override") {
			if constexpr (std::same_as<TestType, alias_polymorphic_container>) {
				auto& ac1 = container.template provide<service_child_1&>();
				CHECK(container.template has_in_cache<service_child_1&>());
				CHECK(container.template has_in_cache<service_a&>());
				ac1.i = 9;
				
				auto injector = kangaru::make_spread_injector(kangaru::ref(container));
				auto& ac2 = container.template replace<service_child_2&>(kangaru::in_place_construct{[&]{
					return injector([](service_a& previous) {
						auto new_value = service_child_2{};
						new_value.i = previous.i - 1;
						return kangaru::reference_source{new_value};
					});
				}});
				
				auto& a = container.template provide<service_a&>();
				CHECK(a.i == 8);
				CHECK(std::addressof(static_cast<service_a&>(ac2)) == std::addressof(a));
			}
		}
	}
	
	SECTION("Can create scoped instances") {
		auto& a1 = std::same_as<TestType, alias_polymorphic_container>
			? static_cast<service_a&>(container.template provide<service_child_1&>())
			: container.template provide<service_a&>();
		
		SECTION("Base source is a copy") {
			auto container = TestType::make_container(stateful_source{.state = 0});
			CHECK(kangaru::provide<int>(container) == 1);
			auto s = container.scoped();
			CHECK(kangaru::provide<int>(s) == 2);
			CHECK(kangaru::provide<int>(container) == 2);
		}
		
		SECTION("Scoping inherit the parent's instances") {
			auto c = container.scoped();
			auto& a2 = container.template provide<service_a&>();
			CHECK(std::addressof(a1) == std::addressof(a2));
			
			auto& b1 = container.template provide<service_b&>();
			auto& b2 = c.template provide<service_b&>();
			
			CHECK(std::addressof(b1) != std::addressof(b2));
			c.template provide<service_c&>();
			CHECK(c.template has_in_cache<service_c&>());
			
			if constexpr (std::same_as<TestType, alias_polymorphic_container>) {
				container.template replace<service_child_2&>(kangaru::reference_source{service_child_2{}});
				auto& a1 = container.template provide<service_child_1&>();
				auto& a = container.template provide<service_a&>();
				CHECK(std::addressof(a1) != std::addressof(a));
			}
		}
		
		SECTION("Scoping erase don't affect parent or child") {
			auto c = container.scoped();
			REQUIRE(c.template has_in_cache<service_a&>());
			c.template erase<service_a&>();
			REQUIRE(not c.template has_in_cache<service_a&>());
			REQUIRE(container.template has_in_cache<service_a&>());
			c.template provide<service_a&>();
			REQUIRE(c.template has_in_cache<service_a&>());
			REQUIRE(container.template has_in_cache<service_a&>());
			container.template erase<service_a&>();
			REQUIRE(c.template has_in_cache<service_a&>());
			REQUIRE(not container.template has_in_cache<service_a&>());
			
			if constexpr (std::same_as<alias_polymorphic_container, TestType>) {
				c.template replace<std::shared_ptr<shared_concrete>>(kangaru::shared_pointer_source<shared_concrete>{});
				REQUIRE(c.template has_in_cache<std::shared_ptr<shared_concrete>>());
				REQUIRE(c.template has_in_cache<std::shared_ptr<shared_abstract>>());
				REQUIRE(not container.template has_in_cache<std::shared_ptr<shared_concrete>>());
				REQUIRE(not container.template has_in_cache<std::shared_ptr<shared_abstract>>());
			}
			
			SECTION("Scope scope is similar") {
				auto cc = c.scoped();
				REQUIRE(cc.template has_in_cache<service_a&>());
				cc.template provide<service_b&>();
				REQUIRE(not c.template has_in_cache<service_b&>());
				REQUIRE(not container.template has_in_cache<service_b&>());
			}
		}
		
		CHECK(not container.template has_in_cache<service_c&>());
	}
	
	SECTION("Reuse instances that can override each other") {
		auto& a1 = container.template provide<service_child_1&>();
		auto& a = container.template provide<service_a&>();
		auto& c = container.template provide<service_c&>();
		
		if (std::same_as<alias_polymorphic_container, TestType>) {
			CHECK(std::addressof(c.services.sa) == std::addressof(a1));
		} else {
			// Does not override on non polymorphic container
			CHECK(std::addressof(c.services.sa) == std::addressof(a));
		}
	}
	
	SECTION("Reuses instances") {
		REQUIRE(not container.template has_in_cache<service_a&>());
		auto& a = container.template provide<service_a&>();
		auto& b = container.template provide<service_b&>();
		CHECK(std::addressof(a) == std::addressof(b.a));
		
		auto& c = container.template provide<service_c&>();
		
		CHECK(std::addressof(c.services.sa) == std::addressof(a));
	}
	
	SECTION("Can forget instances") {
		SECTION("Erase don't delete existing instances") {
			auto& a = container.template provide<service_a&>();
			a.i = 8;
			REQUIRE(a.i == 8);
			REQUIRE(container.template has_in_cache<service_a&>());
			container.template erase<service_a&>();
			REQUIRE(not container.template has_in_cache<service_a&>());
			
			SECTION("Access erased object is null") {
				auto a_ref = std::as_const(container).template get_from_cache<service_a&>();
				REQUIRE(not a_ref);
			}
			
			auto& a2 = container.template provide<service_a&>();
			CHECK(std::addressof(a) != std::addressof(a2));
			
			// If a is deleted, asan will trigger
			REQUIRE(a.i == 8);
		}
		
		SECTION("Erase don't erase overrides") {
			if constexpr (std::same_as<TestType, alias_polymorphic_container>) {
				auto& a1 = container.template provide<service_child_1&>();
				a1.i = 8;
				REQUIRE(container.template has_in_cache<service_child_1&>());
				REQUIRE(container.template has_in_cache<service_a&>());
				auto& a = container.template provide<service_a&>();
				CHECK(a.i == 8);
				CHECK(std::addressof(a1) == std::addressof(a));
				
				SECTION("Access polymorphic object") {
					auto a1_ref = std::as_const(container).template get_from_cache<service_child_1&>();
					REQUIRE(a1_ref);
					CHECK(&a1 == std::addressof(*a1_ref));
					kangaru::optional<service_a&> a_ref = std::as_const(container).template get_from_cache<service_a&>();
					REQUIRE(a_ref);
					CHECK(&(container.template provide<service_a&>()) == &*a_ref);
				}
				
				container.template erase<service_child_1&>();
				REQUIRE(not container.template has_in_cache<service_child_1&>());
				REQUIRE(container.template has_in_cache<service_a&>());
				
				auto& a_after = container.template provide<service_a&>();
				CHECK(std::addressof(a_after) == std::addressof(a));
				
				SECTION("Access polymorphic object") {
					auto a1_ref = std::as_const(container).template get_from_cache<service_child_1&>();
					REQUIRE(not a1_ref);
					auto a_ref = std::as_const(container).template get_from_cache<service_a&>();
					REQUIRE(a_ref);
					CHECK(std::addressof(a1) == std::addressof(*a_ref));
				}
			}
		}
	}
	
	SECTION("Works with injectors") {
		auto injector = kangaru::make_spread_injector(kangaru::ref(container));
		
		injector([](service_a& a, service_c& c) {
			CHECK(std::addressof(c.services.sa) == std::addressof(a));
			CHECK(std::addressof(c.services.sb.a) == std::addressof(a));
		});
	}
	
	SECTION("Simple caching of shared pointers") {
		SECTION("Can get directly from cache") {
			auto d_ref = std::as_const(container).template get_from_cache<std::shared_ptr<service_d>>();
			REQUIRE(not d_ref);
		}
		
		auto s = kangaru::provide<std::shared_ptr<service_d>>(container);
		CHECK(s == kangaru::provide<std::shared_ptr<service_d>>(container));
		CHECK(container.template has_in_cache<std::shared_ptr<service_d>>());
		
		SECTION("Can get directly from cache") {
			auto d_ref = std::as_const(container).template get_from_cache<std::shared_ptr<service_d>>();
			REQUIRE(d_ref);
			CHECK(*d_ref == s);
		}
	}
	
	SECTION("Allow injection using shared pointers") {
		auto container = TestType::make_container();
		
		SECTION("Simple caching of shared pointers") {
			auto s = kangaru::provide<std::shared_ptr<shared_abstract>>(container);
			CHECK(s == kangaru::provide<std::shared_ptr<shared_abstract>>(container));
			static_assert(not kangaru::source_of<decltype(container)&, std::shared_ptr<shared_abstract>&>);
			static_assert(not kangaru::source_of<decltype(container)&, std::shared_ptr<shared_abstract> const&>);
			static_assert(not kangaru::source_of<decltype(container)&, std::shared_ptr<shared_abstract>&&>);
			static_assert(not kangaru::source_of<decltype(container)&, std::shared_ptr<shared_abstract> const&&>);
			
			auto injector = kangaru::make_simple_injector(kangaru::ref(container));
			auto take_by_value = [](std::shared_ptr<shared_abstract>) {};
			auto take_by_ref = [](std::shared_ptr<shared_abstract>&) {};
			auto take_by_const_ref = [](std::shared_ptr<shared_abstract> const&) {};
			auto take_by_rref = [](std::shared_ptr<shared_abstract>&&) {};
			auto take_by_const_rref = [](std::shared_ptr<shared_abstract> const&&) {};
			
			static_assert(kangaru::callable<decltype(injector)&, decltype(take_by_value)>);
			static_assert(not kangaru::callable<decltype(injector)&, decltype(take_by_ref)>);
			static_assert(kangaru::callable<decltype(injector)&, decltype(take_by_const_ref)>);
			static_assert(kangaru::callable<decltype(injector)&, decltype(take_by_rref)>);
			static_assert(kangaru::callable<decltype(injector)&, decltype(take_by_const_rref)>);
		}
		
		SECTION("Allow shared pointers to override") {
			if constexpr (std::same_as<TestType, alias_polymorphic_container>) {
				kangaru::provide<std::shared_ptr<shared_concrete>>(container)->value = 16;
				CHECK(kangaru::provide<std::shared_ptr<shared_abstract>>(container)->value == 16);
			}
		}
	}
	
	SECTION("Supports second step for cached types") {
		auto& a = kangaru::provide<has_second_step&>(container);
		CHECK(a.a == 9);
		auto b = kangaru::provide<non_cached_with_second_step>(container);
		CHECK(b.a == 9);
	}
	
	SECTION("Supports circular dependency using second step init") {
		auto& dep1 = kangaru::provide<circular_dep_1&>(container);
		auto dep2 = kangaru::provide<std::shared_ptr<circular_dep_2>>(container);
		
		CHECK(dep1.dep == dep2);
		CHECK(std::addressof(dep2->dep) == std::addressof(dep1));
	}
	
	SECTION("Supports deep circular dependency using second step init") {
		auto dep2 = kangaru::provide<std::shared_ptr<deep_circular_2>>(container);
		auto dep4 = kangaru::provide<std::shared_ptr<deep_circular_4>>(container);
		CHECK(dep2->dep == dep4->dep.lock()->dep->dep);
	}
}

TEMPLATE_TEST_CASE("Container uses the base source", "[container]",
	(alias_container),
	(alias_polymorphic_container)
) {
	SECTION("Forwards") {
		auto container = TestType::make_container(int_source{});
		
		SECTION("lvalues") {
			auto& a = container.template provide<mapped_ref_dependent_on<int>&>();
			CHECK(a.value == 3);
		}
		
		SECTION("rvalues") {
			auto& a = std::move(container).template provide<mapped_ref_dependent_on<int>&>();
			CHECK(a.value == 4);
		}
		
		using deep = mapped_ref_dependent_on<unmapped_dependent_on<mapped_ref_dependent_on<int>>>;
		
		SECTION("lvalues deep") {
			auto& c = container.template provide<deep&>();
			CHECK(c.value.value.value == 3);
		}
		
		SECTION("rvalues deep") {
			auto& c = std::move(container).template provide<deep&>();
			CHECK(c.value.value.value == 4);
		}
		
		SECTION("lvalues direct") {
			auto i = container.template provide<int>();
			CHECK(i == 3);
		}
		
		SECTION("rvalues direct") {
			auto i = std::move(container).template provide<int>();
			CHECK(i == 4);
		}
		
		SECTION("lvalues deep direct") {
			auto w = container.template provide<int_wrapper>();
			CHECK(w.i == 3);
		}
		
		SECTION("rvalues deep direct") {
			auto w = std::move(container).template provide<int_wrapper>();
			CHECK(w.i == 4);
		}
	}
	
	SECTION("Supports provided services") {
		auto base = kangaru::make_container_base(kangaru::object_source{kangaru::reference_source{unmapped_concrete{8.5f}}});
		auto container = TestType::make_container(base);
		auto& c = kangaru::provide<unmapped_concrete&>(container);
		CHECK(c.value == 8.5f);
	}
	
	SECTION("container base source with factory functions") {
		auto base = kangaru::make_container_base(
			kangaru::constructor_function<kangaru::reference_source<agg_unmapped_dependent_on<std::shared_ptr<dynamic_provided_abstract>>>>{},
			[]() -> kangaru::object_source<std::shared_ptr<dynamic_provided_abstract>> {
				return kangaru::object_source<std::shared_ptr<dynamic_provided_abstract>>{std::make_shared<dynamic_provided_concrete>(3)};
			}
		);
		
		auto container = kangaru::container{base};
		auto provided = kangaru::provide<std::shared_ptr<dynamic_provided_abstract>>(container);
		
		CHECK(provided->value == 3);
		CHECK(kangaru::provide<agg_unmapped_dependent_on<std::shared_ptr<dynamic_provided_abstract>>>(container).value == provided);
	}
	
	SECTION("container base source with dynamic supplied instances") {
		auto container = TestType::make_container(
			kangaru::make_container_base(kangaru::allow_assume_cached)
		);
		
		CHECK_THROWS_AS(kangaru::provide<std::shared_ptr<dynamic_provided_abstract>>(container), kangaru::not_found_exception);
		
		SECTION("Can provide the instance dynamically using replace") {
			auto provided = container.template replace<std::shared_ptr<dynamic_provided_concrete>>(
				kangaru::construct_in_place<kangaru::shared_pointer_source<dynamic_provided_concrete>>(15)
			);
			
			auto from_container = kangaru::provide<std::shared_ptr<dynamic_provided_concrete>>(container);
			CHECK(from_container == provided);
			CHECK(from_container->value == 15);
			
			auto unmapped = kangaru::provide<unmapped_dependent_on<std::shared_ptr<dynamic_provided_concrete>>>(container);
			CHECK(unmapped.value == from_container);
			
			if constexpr (std::same_as<alias_polymorphic_container, TestType>) {
				auto from_container = kangaru::provide<std::shared_ptr<dynamic_provided_abstract>>(container);
				CHECK(from_container == provided);
				
				auto mapped = kangaru::provide<mapped_value_dependent_on<std::shared_ptr<dynamic_provided_abstract>>>(container);
				CHECK(mapped.value == from_container);
				
				auto unmapped = kangaru::provide<unmapped_dependent_on<std::shared_ptr<dynamic_provided_abstract>>>(container);
				CHECK(unmapped.value == from_container);
			}
			
			static_assert(not kangaru::source_of<decltype(container)&, mapped_value_dependent_on<int>>);
			static_assert(not kangaru::source_of<decltype(container)&, unmapped_dependent_on<int>>);
			static_assert(not kangaru::source_of<decltype(container)&, float>);
		}
	}
	
	SECTION("container base source with dynamic supplied instances and factory functions") {
		auto base = kangaru::make_container_base(
			kangaru::allow_assume_cached,
			kangaru::throw_if_not_found{},
			kangaru::constructor_function<kangaru::reference_source<agg_unmapped_dependent_on<std::shared_ptr<dynamic_provided_abstract>>>>{},
			[]() -> kangaru::object_source<std::shared_ptr<dynamic_provided_abstract>> {
				return kangaru::object_source<std::shared_ptr<dynamic_provided_abstract>>{std::make_shared<dynamic_provided_concrete>(3)};
			}
		);
		
		auto container = TestType::make_container(base);
		auto provided = kangaru::provide<std::shared_ptr<dynamic_provided_abstract>>(container);
		
		SECTION ("Provide directly") {
			CHECK(provided->value == 3);
			CHECK(kangaru::provide<agg_unmapped_dependent_on<std::shared_ptr<dynamic_provided_abstract>>>(container).value == provided);
			CHECK(kangaru::provide<agg_unmapped_dependent_on<agg_unmapped_dependent_on<std::shared_ptr<dynamic_provided_abstract>>>>(container).value.value == provided);
		}
		
		static_assert(not kangaru::source_of<decltype(container)&, mapped_value_dependent_on<int>>);
		static_assert(not kangaru::source_of<decltype(container)&, unmapped_dependent_on<int>>);
		static_assert(not kangaru::source_of<decltype(container)&, float>);
	}
}

