#include <kangaru/kangaru.hpp>
#include <kangaru/compat.hpp>

#include <fmt/core.h>
#include <catch2/catch_test_macros.hpp>

struct not_mapped {};

struct definition1;
struct service_1 {
	friend auto service_map(service_1&&) -> definition1;
};

struct definition_dependent_on_not_mapped;
struct service_dependent_on_not_mapped {
	not_mapped nm;
	friend auto service_map(service_dependent_on_not_mapped const&) -> definition_dependent_on_not_mapped;
};

struct definition_not_mapped : kgr::service<not_mapped> {};
struct definition1 : kgr::service<service_1> {};
struct definition_dependent_on_not_mapped : kgr::service<service_dependent_on_not_mapped, kgr::dependency<definition_not_mapped>> {};

struct nonsingle1;
struct single1;
struct unique1;
struct shared1;

struct s1 {
	friend auto service_map(s1&&) -> nonsingle1;
	friend auto service_map(s1&) -> single1;
	friend auto service_map(std::unique_ptr<s1>) -> unique1;
	friend auto service_map(std::shared_ptr<s1>) -> shared1;
};

struct nonsingle1 : kgr::service<s1> {};
struct single1 : kgr::single_service<s1> {};
struct unique1 : kgr::unique_service<s1> {};
struct shared1 : kgr::shared_service<s1> {};

struct intrinsic2 {
	int value;
};

struct nonsingle2;
struct single2;
struct unique2;
struct shared2;

struct s2 {
	friend auto service_map(s2&&) -> nonsingle2;
	friend auto service_map(s2&) -> single2;
	friend auto service_map(std::unique_ptr<s2>) -> unique2;
	friend auto service_map(std::shared_ptr<s2>) -> shared2;
	intrinsic2 i;
};

struct nonsingle2 : kgr::service<s2, kgr::dependency<kangaru::compat::intrinsic_service<intrinsic2>>> {};
struct single2 : kgr::single_service<s2, kgr::dependency<kangaru::compat::intrinsic_service<intrinsic2>>> {};
struct unique2 : kgr::unique_service<s2, kgr::dependency<kangaru::compat::intrinsic_service<intrinsic2>>> {};
struct shared2 : kgr::shared_service<s2, kgr::dependency<kangaru::compat::intrinsic_service<intrinsic2>>> {};

struct intrinsic3 {
	int value;
	friend auto service_map(intrinsic3 const&) -> kangaru::compat::intrinsic_service<intrinsic3>;
};

struct nonsingle3;
struct single3;
struct unique3;
struct shared3;

struct s3 {
	friend auto service_map(s3&&) -> nonsingle3;
	friend auto service_map(s3&) -> single3;
	friend auto service_map(std::unique_ptr<s3>) -> unique3;
	friend auto service_map(std::shared_ptr<s3>) -> shared3;
	intrinsic3 i;
};

struct nonsingle3 : kgr::service<s3, kgr::autowire> {};
struct single3 : kgr::single_service<s3, kgr::autowire> {};
struct unique3 : kgr::unique_service<s3, kgr::autowire> {};
struct shared3 : kgr::shared_service<s3, kgr::autowire> {};

struct s4d {};

struct nonsingle4;
struct single4;
struct unique4;
struct shared4;

struct s4 {
	friend auto service_map(s4&&) -> nonsingle4;
	friend auto service_map(s4&) -> single4;
	friend auto service_map(std::unique_ptr<s4>) -> unique4;
	friend auto service_map(std::shared_ptr<s4>) -> shared4;
	s4d d;
};

struct dep_nonsingle4 : kgr::service<s4d> {};
struct nonsingle4 : kgr::service<s4, kgr::dependency<dep_nonsingle4>> {};
struct single4 : kgr::single_service<s4, kgr::dependency<dep_nonsingle4>> {};
struct unique4 : kgr::unique_service<s4, kgr::dependency<dep_nonsingle4>> {};
struct shared4 : kgr::shared_service<s4, kgr::dependency<dep_nonsingle4>> {};

struct dep_nonsingle5;
struct s5d {
	friend auto service_map(s5d) -> dep_nonsingle5;
};

struct dep_nonsingle5 : kgr::service<s5d> {};
struct nonsingle5;
struct single5;
struct unique5;
struct shared5;

struct s5 {
	friend auto service_map(s5&&) -> nonsingle5;
	friend auto service_map(s5&) -> single5;
	friend auto service_map(std::unique_ptr<s5>) -> unique5;
	friend auto service_map(std::shared_ptr<s5>) -> shared5;
	s5d d;
};

struct nonsingle5 : kgr::service<s5, kgr::dependency<dep_nonsingle5>> {};
struct single5 : kgr::single_service<s5, kgr::dependency<dep_nonsingle5>> {};
struct unique5 : kgr::unique_service<s5, kgr::dependency<dep_nonsingle5>> {};
struct shared5 : kgr::shared_service<s5, kgr::dependency<dep_nonsingle5>> {};

struct dep_nonsingle6;
struct s6d {
	friend auto service_map(s6d) -> dep_nonsingle6;
};

struct dep_nonsingle6 : kgr::service<s6d> {};

struct nonsingle6;
struct single6;
struct unique6;
struct shared6;

struct s6 {
	friend auto service_map(s6&&) -> nonsingle6;
	friend auto service_map(s6&) -> single6;
	friend auto service_map(std::unique_ptr<s6>) -> unique6;
	friend auto service_map(std::shared_ptr<s6>) -> shared6;
	s6d d;
};

struct nonsingle6 : kgr::service<s6, kgr::dependency<dep_nonsingle6>> {};
struct single6 : kgr::single_service<s6, kgr::dependency<dep_nonsingle6>> {};
struct unique6 : kgr::unique_service<s6, kgr::dependency<dep_nonsingle6>> {};
struct shared6 : kgr::shared_service<s6, kgr::dependency<dep_nonsingle6>> {};

struct service7_1;
struct s7_1 {
	int value;
	friend auto service_map(s7_1 const&) -> service7_1;
};

struct s7_2 { s7_1 s1; };
struct s7_3 { std::unique_ptr<s7_1> s1; };

struct service7_1 : kgr::service<s7_1> {
	static constexpr auto construct() -> kgr::inject_result<int> {
		return kgr::inject(42);
	}
};

struct service8_1;
struct unique8;
struct s8_1 {
	int value;
	friend auto service_map(s8_1 const&) -> service8_1;
	friend auto service_map(std::unique_ptr<s8_1>) -> unique8;
};

struct s8_2 { std::unique_ptr<s8_1> s1; };

struct service8_1 : kgr::service<s8_1> {
	static constexpr auto construct() -> kgr::inject_result<int> {
		return kgr::inject(42);
	}
};

struct unique8 : kgr::unique_service<s8_1> {
	static constexpr auto construct() -> kgr::inject_result<int> {
		return kgr::inject(24);
	}
};

struct s9 {
	friend auto service_map(s9&&) -> kgr::autowire;
	friend auto service_map(s9&) -> kgr::autowire_single;
	friend auto service_map(std::unique_ptr<s9>) -> kgr::autowire_unique;
	friend auto service_map(std::shared_ptr<s9>) -> kgr::autowire_shared;
};

struct intrinsic10 {
	int value;
	friend auto service_map(intrinsic10 const&) -> kangaru::compat::intrinsic_service<intrinsic10>;
};

struct s10_1 {
	intrinsic10 i;
	friend auto service_map(s10_1&&) -> kgr::autowire;
	friend auto service_map(s10_1 const&) -> kgr::autowire_single;
	friend auto service_map(std::unique_ptr<s10_1>) -> kgr::autowire_unique;
	friend auto service_map(std::shared_ptr<s10_1>) -> kgr::autowire_shared;
};

struct s10_2 {
	s10_1 s1;
	intrinsic10 i;
	friend auto service_map(s10_2&&) -> kgr::autowire;
};

struct s10_3 {
	s10_1& s1;
	intrinsic10 i;
	friend auto service_map(s10_3&&) -> kgr::autowire;
};

struct s10_4 {
	std::unique_ptr<s10_1> s1;
	intrinsic10 i;
	friend auto service_map(s10_4&&) -> kgr::autowire;
};

struct s10_5 {
	std::shared_ptr<s10_1> s1;
	intrinsic10 i;
	friend auto service_map(s10_5&&) -> kgr::autowire;
};

struct intrinsic11 {
	int value;
	friend auto service_map(intrinsic11 const&) -> kangaru::compat::intrinsic_service<intrinsic11>;
};

struct s11_1 {
	intrinsic11 i;
	friend auto service_map(s11_1&&) -> kgr::autowire;
	friend auto service_map(s11_1 const&) -> kgr::autowire_single;
	friend auto service_map(std::unique_ptr<s11_1>) -> kgr::autowire_unique;
	friend auto service_map(std::shared_ptr<s11_1>) -> kgr::autowire_shared;
};

struct s11_2 {
	s11_1 s1;
	intrinsic11 i;
};

struct s11_3 {
	s11_1& s1;
	intrinsic11 i;
};

struct s11_4 {
	std::unique_ptr<s11_1> s1;
	intrinsic11 i;
};

struct s11_5 {
	std::shared_ptr<s11_1> s1;
	intrinsic11 i;
};

struct intrinsic12 {
	int value;
	friend auto service_map(intrinsic12) -> kangaru::compat::intrinsic;
};

struct s12_1 {
	intrinsic12 i;
};

struct s12_2 {
	intrinsic12& i;
};

struct s12_3 {
	intrinsic12&& i;
};

struct s12_4 {
	intrinsic12 const& i;
};

struct s12_5 {
	intrinsic12 const&& i;
};

TEST_CASE("Compatibility layer allow to use v4 service in v5 container", "[compatibility]") {
	SECTION("Only mapped service accepted") {
		auto base = kangaru::compat::make_container_base();
		auto container = kangaru::container{base};
		
		kangaru::provide<service_1>(container);
		static_assert(not kangaru::source_of<decltype(container), not_mapped>);
	}
	
	SECTION("Can depend on not mapped") {
		auto base = kangaru::compat::make_container_base();
		auto container = kangaru::container{base};
		
		kangaru::provide<service_dependent_on_not_mapped>(container);
	}
	
	SECTION("All basic service empty constructible") {
		auto base = kangaru::compat::make_container_base();
		auto container = kangaru::container{base};
		
		[[maybe_unused]]
		auto service1 = kangaru::provide<s1>(container);
		
		[[maybe_unused]]
		auto& single1 = kangaru::provide<s1&>(container);
		auto unique1 = kangaru::provide<std::unique_ptr<s1>>(container);
		auto shared1 = kangaru::provide<std::shared_ptr<s1>>(container);
	}
	
	SECTION("All basic services dependent on intrinsic") {
		auto base = kangaru::compat::make_container_base(kangaru::object_source{intrinsic2{42}});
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
		auto base = kangaru::compat::make_container_base(kangaru::object_source{intrinsic3{42}});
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
		auto base = kangaru::compat::make_container_base();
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
		auto base = kangaru::compat::make_container_base();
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
		auto base = kangaru::compat::make_container_base();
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
	
	SECTION("Unmapped consumer of unique ptr to mapped non single") {
		auto base = kangaru::compat::make_container_base();
		auto container = kangaru::container{base};
		
		auto s1 = kangaru::provide<s7_1>(container);
		auto s2 = kangaru::provide<s7_2>(container);
		auto s3 = kangaru::provide<s7_3>(container);
		
		CHECK(s1.value == 42);
		CHECK(s2.s1.value == 42);
		CHECK(s3.s1->value == 42);
	}
	
	SECTION("Unmapped consumer of unique ptr to mapped unique_ptr") {
		auto base = kangaru::compat::make_container_base();
		auto container = kangaru::container{base};
		
		auto s1 = kangaru::provide<s8_1>(container);
		auto s2 = kangaru::provide<s8_2>(container);
		
		CHECK(s1.value == 42);
		CHECK(s2.s1->value == 24);
	}
	
	SECTION("Autowire service map no dep") {
		auto base = kangaru::compat::make_container_base();
		auto container = kangaru::container{base};
		static_assert(kangaru::source_of<decltype(container), s9>);
		static_assert(kangaru::source_of<decltype(container), s9&>);
		static_assert(kangaru::source_of<decltype(container), std::unique_ptr<s9>>);
		static_assert(kangaru::source_of<decltype(container), std::shared_ptr<s9>>);
	}
	
	SECTION("Autowire service dep injected mapped") {
		auto base = kangaru::compat::make_container_base(kangaru::object_source{intrinsic10{10}});
		auto container = kangaru::container{base};
		
		auto s1 = kangaru::provide<s10_1>(container);
		auto s2 = kangaru::provide<s10_2>(container);
		auto s3 = kangaru::provide<s10_3>(container);
		auto s4 = kangaru::provide<s10_4>(container);
		auto s5 = kangaru::provide<s10_5>(container);
		
		CHECK(s1.i.value == 10);
		CHECK(s2.s1.i.value == 10);
		CHECK(s3.s1.i.value == 10);
		CHECK(s4.s1->i.value == 10);
		CHECK(s5.s1->i.value == 10);
		
		CHECK(s2.s1.i.value == s2.i.value);
		CHECK(s3.s1.i.value == s3.i.value);
		CHECK(s4.s1->i.value == s4.i.value);
		CHECK(s5.s1->i.value == s5.i.value);
		
		SECTION("Intrinsic missing") {
			auto base = kangaru::compat::make_container_base();
			auto container = kangaru::container{base};
			static_assert(kangaru::compat::map_exists_for<intrinsic10, kgr::map<>>);
			static_assert(not kangaru::source_of<decltype(container), intrinsic10>);
		}
	}
	
	SECTION("Autowire service dep injected not mapped") {
		auto base = kangaru::compat::make_container_base(kangaru::object_source{intrinsic11{11}});
		auto container = kangaru::container{base};
		
		auto s1 = kangaru::provide<s11_1>(container);
		auto s2 = kangaru::provide<s11_2>(container);
		auto s3 = kangaru::provide<s11_3>(container);
		auto s4 = kangaru::provide<s11_4>(container);
		auto s5 = kangaru::provide<s11_5>(container);
		
		CHECK(s1.i.value == 11);
		CHECK(s2.s1.i.value == 11);
		CHECK(s3.s1.i.value == 11);
		CHECK(s4.s1->i.value == 11);
		CHECK(s5.s1->i.value == 11);
		
		CHECK(s2.s1.i.value == s2.i.value);
		CHECK(s3.s1.i.value == s3.i.value);
		CHECK(s4.s1->i.value == s4.i.value);
		CHECK(s5.s1->i.value == s5.i.value);
	}
	
	SECTION("Intrinsic indirect map prvalue") {
		auto base = kangaru::compat::make_container_base(
			kangaru::compat::basic_mapped_service_construction<kgr::map<>, kangaru::strict_deducer>{},
			kangaru::make_strict_spread_injector_function{},
			kangaru::object_source{intrinsic12{12}}
		);
		auto container = kangaru::container{base};
		
		auto s1 = kangaru::provide<s12_1>(container);
		static_assert(not kangaru::source_of<decltype(container), s12_2>);
		static_assert(not kangaru::source_of<decltype(container), s12_3>);
		static_assert(not kangaru::source_of<decltype(container), s12_4>);
		static_assert(not kangaru::source_of<decltype(container), s12_5>);
		
		CHECK(s1.i.value == 12);
	}
	
	SECTION("Intrinsic indirect map ref") {
		auto base = kangaru::compat::make_container_base(
			kangaru::compat::basic_mapped_service_construction<kgr::map<>, kangaru::strict_deducer>{},
			kangaru::make_strict_spread_injector_function{},
			kangaru::reference_source{intrinsic12{12}}
		);
		auto container = kangaru::container{base};
		
		static_assert(not kangaru::source_of<decltype(container), s12_1>);
		auto s2 = kangaru::provide<s12_2>(container);
		static_assert(not kangaru::source_of<decltype(container), s12_3>);
		static_assert(not kangaru::source_of<decltype(container), s12_4>);
		static_assert(not kangaru::source_of<decltype(container), s12_5>);
		
		CHECK(s2.i.value == 12);
	}
	
	SECTION("Intrinsic indirect map ref") {
		// auto base = kangaru::compat::make_container_base<kgr::map<>, kangaru::strict_deducer>(kangaru::make_strict_spread_injector_function{}, kangaru::rvalue_source{intrinsic12{12}});
		// auto container = kangaru::container{base};
		//
		// static_assert(not kangaru::source_of<decltype(std::move(container)), s12_1>);
		// static_assert(not kangaru::source_of<decltype(std::move(container)), s12_2>);
		// auto s3 = kangaru::provide<s12_3>(std::move(container));
		// static_assert(not kangaru::source_of<decltype(std::move(container)), s12_4>);
		// static_assert(not kangaru::source_of<decltype(std::move(container)), s12_5>);
		//
		// CHECK(s3.i.value == 12);
	}
}
