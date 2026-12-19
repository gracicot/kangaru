#include <kangaru/kangaru.hpp>
#include <kangaru/compat.hpp>

#include <fmt/core.h>
#include <catch2/catch_test_macros.hpp>

struct not_mapped {};
struct service_1 {};
struct service_dependent_on_not_mapped {
	not_mapped nm;
};

struct definition_not_mapped : kgr::service<not_mapped> {};
struct definition1 : kgr::service<service_1> {};
struct definition_dependent_on_not_mapped : kgr::service<service_dependent_on_not_mapped, kgr::dependency<definition_not_mapped>> {};

struct s1 {};
struct nonsingle1 : kgr::service<s1> {};
struct single1 : kgr::single_service<s1> {};
struct unique1 : kgr::unique_service<s1> {};
struct shared1 : kgr::shared_service<s1> {};

auto service_map(service_1&&) -> definition1;
auto service_map(service_dependent_on_not_mapped const&) -> definition_dependent_on_not_mapped;

auto service_map(s1&&) -> nonsingle1;
auto service_map(s1&) -> single1;
auto service_map(std::unique_ptr<s1>) -> unique1;
auto service_map(std::shared_ptr<s1>) -> shared1;

struct intrinsic2 {
	int value;
};

struct s2 { intrinsic2 i; };
struct nonsingle2 : kgr::service<s2, kgr::dependency<kangaru::compat::intrinsic_service<intrinsic2>>> {};
struct single2 : kgr::single_service<s2, kgr::dependency<kangaru::compat::intrinsic_service<intrinsic2>>> {};
struct unique2 : kgr::unique_service<s2, kgr::dependency<kangaru::compat::intrinsic_service<intrinsic2>>> {};
struct shared2 : kgr::shared_service<s2, kgr::dependency<kangaru::compat::intrinsic_service<intrinsic2>>> {};

auto service_map(s2&&) -> nonsingle2;
auto service_map(s2&) -> single2;
auto service_map(std::unique_ptr<s2>) -> unique2;
auto service_map(std::shared_ptr<s2>) -> shared2;

struct intrinsic3 {
	int value;
};

struct s3 { intrinsic3 i; };
struct nonsingle3 : kgr::service<s3, kgr::autowire> {};
struct single3 : kgr::single_service<s3, kgr::autowire> {};
struct unique3 : kgr::unique_service<s3, kgr::autowire> {};
struct shared3 : kgr::shared_service<s3, kgr::autowire> {};

auto service_map(intrinsic3 const&) -> kangaru::compat::intrinsic_service<intrinsic3>;
auto service_map(s3&&) -> nonsingle3;
auto service_map(s3&) -> single3;
auto service_map(std::unique_ptr<s3>) -> unique3;
auto service_map(std::shared_ptr<s3>) -> shared3;

struct s4d {};
struct s4 { s4d d; };
struct dep_nonsingle4 : kgr::service<s4d> {};
struct nonsingle4 : kgr::service<s4, kgr::dependency<dep_nonsingle4>> {};
struct single4 : kgr::single_service<s4, kgr::dependency<dep_nonsingle4>> {};
struct unique4 : kgr::unique_service<s4, kgr::dependency<dep_nonsingle4>> {};
struct shared4 : kgr::shared_service<s4, kgr::dependency<dep_nonsingle4>> {};

auto service_map(s4&&) -> nonsingle4;
auto service_map(s4&) -> single4;
auto service_map(std::unique_ptr<s4>) -> unique4;
auto service_map(std::shared_ptr<s4>) -> shared4;

struct s5d {};
struct s5 { s5d d; };
struct dep_nonsingle5 : kgr::service<s5d> {};
struct nonsingle5 : kgr::service<s5, kgr::dependency<dep_nonsingle5>> {};
struct single5 : kgr::single_service<s5, kgr::dependency<dep_nonsingle5>> {};
struct unique5 : kgr::unique_service<s5, kgr::dependency<dep_nonsingle5>> {};
struct shared5 : kgr::shared_service<s5, kgr::dependency<dep_nonsingle5>> {};

auto service_map(s5d) -> dep_nonsingle5;
auto service_map(s5&&) -> nonsingle5;
auto service_map(s5&) -> single5;
auto service_map(std::unique_ptr<s5>) -> unique5;
auto service_map(std::shared_ptr<s5>) -> shared5;

struct s6d {};
struct s6 { s6d d; };
struct dep_nonsingle6 : kgr::service<s6d> {};
struct nonsingle6 : kgr::service<s6, kgr::dependency<dep_nonsingle6>> {};
struct single6 : kgr::single_service<s6, kgr::dependency<dep_nonsingle6>> {};
struct unique6 : kgr::unique_service<s6, kgr::dependency<dep_nonsingle6>> {};
struct shared6 : kgr::shared_service<s6, kgr::dependency<dep_nonsingle6>> {};

auto service_map(s6d) -> dep_nonsingle6;
auto service_map(s6&&) -> nonsingle6;
auto service_map(s6&) -> single6;
auto service_map(std::unique_ptr<s6>) -> unique6;
auto service_map(std::shared_ptr<s6>) -> shared6;

TEST_CASE("Compatibility layer allow to use v4 service in v5 container", "[compatibility]") {
	SECTION("Only mapped service accepted") {
		auto base = kangaru::compat::make_compat_container_base();
		auto container = kangaru::container{base};
		
		kangaru::provide<service_1>(container);
		static_assert(not kangaru::source_of<decltype(container), not_mapped>);
	}
	
	SECTION("Can depend on not mapped") {
		auto base = kangaru::compat::make_compat_container_base();
		auto container = kangaru::container{base};
		
		kangaru::provide<service_dependent_on_not_mapped>(container);
	}
	
	SECTION("All basic service empty constructible") {
		auto base = kangaru::compat::make_compat_container_base();
		auto container = kangaru::container{base};
		
		[[maybe_unused]]
		auto service1 = kangaru::provide<s1>(container);
		
		[[maybe_unused]]
		auto& single1 = kangaru::provide<s1&>(container);
		auto unique1 = kangaru::provide<std::unique_ptr<s1>>(container);
		auto shared1 = kangaru::provide<std::shared_ptr<s1>>(container);
	}
	
	SECTION("All basic services dependent on intrinsic") {
		auto base = kangaru::compat::make_compat_container_base(kangaru::object_source{intrinsic2{42}});
		auto container = kangaru::container{base};
		
		[[maybe_unused]]
		auto service2 = kangaru::provide<s2>(container);
		
		[[maybe_unused]]
		auto& single2 = kangaru::provide<s2&>(container);
		auto unique2 = kangaru::provide<std::unique_ptr<s2>>(container);
		auto shared2 = kangaru::provide<std::shared_ptr<s2>>(container);
		
		CHECK(service2.i.value == 42);
		CHECK(single2.i.value == 42);
		CHECK(unique2->i.value == 42);
		CHECK(shared2->i.value == 42);
	}
	
	SECTION("All basic services dependent on intrinsic autowired") {
		auto base = kangaru::compat::make_compat_container_base(kangaru::object_source{intrinsic3{42}});
		auto container = kangaru::container{base};
		
		[[maybe_unused]]
		auto service3 = kangaru::provide<s3>(container);
		
		[[maybe_unused]]
		auto& single3 = kangaru::provide<s3&>(container);
		auto unique3 = kangaru::provide<std::unique_ptr<s3>>(container);
		auto shared3 = kangaru::provide<std::shared_ptr<s3>>(container);
		
		CHECK(service3.i.value == 42);
		CHECK(single3.i.value == 42);
		CHECK(unique3->i.value == 42);
		CHECK(shared3->i.value == 42);
	}
	
	SECTION("All basic services dependent on non single not mapped") {
		auto base = kangaru::compat::make_compat_container_base();
		auto container = kangaru::container{base};
		
		[[maybe_unused]]
		auto service4 = kangaru::provide<s4>(container);
		
		[[maybe_unused]]
		auto& single4 = kangaru::provide<s4&>(container);
		auto unique4 = kangaru::provide<std::unique_ptr<s4>>(container);
		auto shared4 = kangaru::provide<std::shared_ptr<s4>>(container);
		
		static_assert(not kangaru::source_of<decltype(container), s4d>);
	}
	
	SECTION("All basic services dependent on non single mapped") {
		auto base = kangaru::compat::make_compat_container_base();
		auto container = kangaru::container{base};
		
		[[maybe_unused]]
		auto service5 = kangaru::provide<s5>(container);
		
		[[maybe_unused]]
		auto& single5 = kangaru::provide<s5&>(container);
		auto unique5 = kangaru::provide<std::unique_ptr<s5>>(container);
		auto shared5 = kangaru::provide<std::shared_ptr<s5>>(container);
		
		[[maybe_unused]]
		auto sd = kangaru::provide<s5d>(container);
	}
	
	SECTION("All basic services dependent on non single mapped") {
		auto base = kangaru::compat::make_compat_container_base();
		auto container = kangaru::container{base};
		
		[[maybe_unused]]
		auto service6 = kangaru::provide<s6>(container);
		
		[[maybe_unused]]
		auto& single6 = kangaru::provide<s6&>(container);
		auto unique6 = kangaru::provide<std::unique_ptr<s6>>(container);
		auto shared6 = kangaru::provide<std::shared_ptr<s6>>(container);
		
		[[maybe_unused]]
		auto sd1 = kangaru::provide<s6d>(container);
		auto sd2 = kangaru::provide<std::unique_ptr<s6d>>(container);
	}
}
