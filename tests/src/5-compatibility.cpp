#include <kangaru/kangaru.hpp>
#include <kangaru/compat.hpp>

#include <fmt/core.h>
#include <catch2/catch_test_macros.hpp>

struct service_0 {};
struct service_1 { service_0 s0; };
struct service_2 {
	std::shared_ptr<service_1> s1;
};

struct service_3 {
	std::shared_ptr<service_1> s1;
	service_2 s2;

	auto init()  {
		fmt::println("Arachide");
	}
};

struct service_4 {
	service_3& s3;
};


struct definition0 : kgr::single_service<service_0> {};
struct definition1 : kgr::shared_service<service_1, kgr::autowire> {};
struct definition2 : kgr::service<service_2, kgr::autowire> {};
struct definition3 : kgr::single_service<service_3, kgr::dependency<definition1, definition2>>, kgr::autocall<kgr::method<decltype(&service_3::init), &service_3::init>> {};
struct definition4 : kgr::unique_service<service_4, kgr::autowire> {};

auto service_map(service_0 const&) -> definition0;
auto service_map(std::shared_ptr<service_1>) -> definition1;
auto service_map(service_2 const&) -> definition2;
auto service_map(service_3 const&) -> definition3;
auto service_map(std::unique_ptr<service_4> const&) -> definition4;

// TODO: Proper test coverage
TEST_CASE("Compatibility layer allow to use v4 service", "[compatibility]") {
	auto base = kangaru::compat::make_compat_container_base();
	
	auto container = kangaru::container{base};
	kangaru::provide<std::shared_ptr<service_1>>(container);
	kangaru::provide<service_3&>(container);
	kangaru::provide<std::unique_ptr<service_4>>(container);
}
