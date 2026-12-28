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

struct provided2 {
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
	provided2 i;
};

struct nonsingle2 : kgr::service<s2, kgr::dependency<kangaru::compat::provided_service<provided2>>> {};
struct single2 : kgr::single_service<s2, kgr::dependency<kangaru::compat::provided_service<provided2>>> {};
struct unique2 : kgr::unique_service<s2, kgr::dependency<kangaru::compat::provided_service<provided2>>> {};
struct shared2 : kgr::shared_service<s2, kgr::dependency<kangaru::compat::provided_service<provided2>>> {};

struct provided3 {
	int value;
	friend auto service_map(provided3 const&) -> kangaru::compat::provided_service<provided3>;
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
	provided3 i;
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

struct provided10 {
	int value;
	friend auto service_map(provided10 const&) -> kangaru::compat::provided_service<provided10>;
};

struct s10_1 {
	provided10 i;
	friend auto service_map(s10_1&&) -> kgr::autowire;
	friend auto service_map(s10_1 const&) -> kgr::autowire_single;
	friend auto service_map(std::unique_ptr<s10_1>) -> kgr::autowire_unique;
	friend auto service_map(std::shared_ptr<s10_1>) -> kgr::autowire_shared;
};

struct s10_2 {
	s10_1 s1;
	provided10 i;
	friend auto service_map(s10_2&&) -> kgr::autowire;
};

struct s10_3 {
	s10_1& s1;
	provided10 i;
	friend auto service_map(s10_3&&) -> kgr::autowire;
};

struct s10_4 {
	std::unique_ptr<s10_1> s1;
	provided10 i;
	friend auto service_map(s10_4&&) -> kgr::autowire;
};

struct s10_5 {
	std::shared_ptr<s10_1> s1;
	provided10 i;
	friend auto service_map(s10_5&&) -> kgr::autowire;
};

struct provided11 {
	int value;
	friend auto service_map(provided11 const&) -> kangaru::compat::provided_service<provided11>;
};

struct s11_1 {
	provided11 i;
	friend auto service_map(s11_1&&) -> kgr::autowire;
	friend auto service_map(s11_1 const&) -> kgr::autowire_single;
	friend auto service_map(std::unique_ptr<s11_1>) -> kgr::autowire_unique;
	friend auto service_map(std::shared_ptr<s11_1>) -> kgr::autowire_shared;
};

struct s11_2 {
	s11_1 s1;
	provided11 i;
};

struct s11_3 {
	s11_1& s1;
	provided11 i;
};

struct s11_4 {
	std::unique_ptr<s11_1> s1;
	provided11 i;
};

struct s11_5 {
	std::shared_ptr<s11_1> s1;
	provided11 i;
};

struct provided12 {
	int value;
	friend auto service_map(provided12) -> kangaru::compat::provided;
};

struct s12_1 {
	provided12 i;
};

struct s12_2 {
	provided12& i;
};

struct s12_3 {
	provided12&& i;
};

struct s12_4 {
	provided12 const& i;
};

struct s12_5 {
	provided12 const&& i;
};

struct cached13 {
	cached13() = default;
	int value;
	friend auto attribute(kangaru::allow_runtime_caching<cached13&>) -> std::true_type;
};

struct s13service;

struct s13 {
	cached13& c;
	
	friend auto service_map(s13 const&) -> s13service;
};

struct s13service : kgr::service<s13, kgr::autowire> {};

struct cached14 {
	cached14() = default;
	int value;
	friend auto attribute(kangaru::allow_runtime_caching<cached14&>) -> std::true_type;
};

struct unmapped14 {
	cached14& c;
};

struct s14service;

struct s14 {
	unmapped14 u;
	
	friend auto service_map(s14 const&) -> s14service;
};

struct s14service : kgr::service<s14, kgr::autowire> {};

struct cached15 {
	cached15() = default;
	int value;
	friend auto attribute(kangaru::allow_runtime_caching<cached15&>) -> std::true_type;
};

struct s15service;

struct s15 {
	cached15& c;
	
	friend auto service_map(s15 const&) -> s15service;
};

struct s15service : kgr::service<s15, kgr::dependency<kangaru::compat::provided_service<cached15&>>> {};

struct cached16 {
	cached16() = default;
	int value;
	friend auto attribute(kangaru::allow_runtime_caching<cached16&>) -> std::true_type;
};

struct unmapped16 {
	cached16& c;
};

struct s16service;

struct s16 {
	unmapped16 u;
	
	friend auto service_map(s16 const&) -> s16service;
};

struct s16service : kgr::service<s16, kgr::dependency<kangaru::compat::provided_service<unmapped16>>> {};

struct s17_1service;

struct s17_1 {
	int val;
	friend auto service_map(s17_1 const&) -> s17_1service;
};

struct s17_1service : kgr::single_service<s17_1> {};

struct s17_2service;

struct s17_2 {
	inline static auto called = 0;
	
	int val;
	void call(s17_1& s) {
		val = s.val;
		++called;
	}
	friend auto service_map(s17_2 const&) -> s17_2service;
};

struct s17_2service : kgr::service<s17_2>, kgr::autocall<
	kgr::method<decltype(&s17_2::call), &s17_2::call>
> {};

struct s18_1service;

struct s18_1 {
	int val;
	friend auto service_map(s18_1 const&) -> s18_1service;
};

struct s18_1service : kgr::single_service<s18_1> {};

struct s18_2service;

struct s18_2 {
	inline static auto called = 0;
	
	int val;
	void call(s18_1& s) {
		val = s.val;
		++called;
	}
	friend auto service_map(s18_2 const&) -> s18_2service;
};

struct s18_2service : kgr::single_service<s18_2>, kgr::autocall<
	kgr::method<decltype(&s18_2::call), &s18_2::call>
> {};

struct s19_1service;

struct s19_1 {
	int val;
	friend auto service_map(s19_1 const&) -> s19_1service;
};

struct s19_1service : kgr::single_service<s19_1> {};

struct s19_2service;

struct s19_2 {
	s19_1& s1;
	friend auto service_map(s19_2 const&) -> s19_2service;
};

struct s19_2service : kgr::service<s19_2, kgr::dependency<s19_1service>> {};

struct s19_3service;

struct s19_3 {
	inline static auto called = 0;
	
	int val;
	void call(s19_2 s) {
		val = s.s1.val;
		++called;
	}
	friend auto service_map(s19_3 const&) -> s19_3service;
};

struct s19_3service : kgr::service<s19_3>, kgr::autocall<
	kgr::method<decltype(&s19_3::call), &s19_3::call>
> {};

struct s20_1 {
	s20_1() = default;
	int val;
	friend auto attribute(kangaru::allow_runtime_caching<s20_1&>) -> std::true_type;
};

struct s20_2 {
	s20_1& s1;
};

struct s20_3service;

struct s20_3 {
	inline static auto called = 0;
	
	int val;
	void call(s20_2 s) {
		val = s.s1.val;
		++called;
	}
	friend auto service_map(s20_3 const&) -> s20_3service;
};

struct s20_3service : kgr::service<s20_3>, kgr::autocall<
	kgr::method<decltype(&s20_3::call), &s20_3::call>
> {};

struct s21_1 {
	s21_1() = default;
	int val;
	friend auto attribute(kangaru::allow_runtime_caching<s21_1&>) -> std::true_type;
};

struct s21_2service;

struct s21_2 {
	inline static auto called = 0;
	
	int val;
	void call(s21_1& s) {
		val = s.val;
		++called;
	}
	friend auto service_map(s21_2 const&) -> s21_2service;
};

struct s21_2service : kgr::service<s21_2>, kgr::autocall<
	kgr::method<decltype(&s21_2::call), &s21_2::call>
> {};

// TODO: Templatize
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
	
	SECTION("All basic services dependent on provided") {
		auto base = kangaru::compat::make_container_base(kangaru::object_source{provided2{42}});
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
	
	SECTION("All basic services dependent on provided autowired") {
		auto base = kangaru::compat::make_container_base(kangaru::object_source{provided3{42}});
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
		auto base = kangaru::compat::make_container_base(kangaru::object_source{provided10{10}});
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
		
		SECTION("provided missing") {
			auto base = kangaru::compat::make_container_base();
			auto container = kangaru::container{base};
			static_assert(kangaru::compat::map_exists_for<provided10, kgr::map<>>);
			static_assert(not kangaru::source_of<decltype(container), provided10>);
		}
	}
	
	SECTION("Autowire service dep injected not mapped") {
		auto base = kangaru::compat::make_container_base(kangaru::object_source{provided11{11}});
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
	
	SECTION("provided indirect map prvalue") {
		auto base = kangaru::compat::make_container_base(
			kangaru::compat::basic_mapped_service_construction<kgr::map<>, kangaru::strict_deducer>{},
			kangaru::make_strict_spread_injector_function{},
			kangaru::object_source{provided12{12}}
		);
		auto container = kangaru::container{base};
		
		auto s1 = kangaru::provide<s12_1>(container);
		static_assert(not kangaru::source_of<decltype(container), s12_2>);
		static_assert(not kangaru::source_of<decltype(container), s12_3>);
		static_assert(not kangaru::source_of<decltype(container), s12_4>);
		static_assert(not kangaru::source_of<decltype(container), s12_5>);
		
		CHECK(s1.i.value == 12);
	}
	
	SECTION("provided indirect map ref") {
		auto base = kangaru::compat::make_container_base(
			kangaru::compat::basic_mapped_service_construction<kgr::map<>, kangaru::strict_deducer>{},
			kangaru::make_strict_spread_injector_function{},
			kangaru::reference_source{provided12{12}}
		);
		auto container = kangaru::container{base};
		
		static_assert(not kangaru::source_of<decltype(container), s12_1>);
		auto s2 = kangaru::provide<s12_2>(container);
		static_assert(not kangaru::source_of<decltype(container), s12_3>);
		static_assert(not kangaru::source_of<decltype(container), s12_4>);
		static_assert(not kangaru::source_of<decltype(container), s12_5>);
		
		CHECK(s2.i.value == 12);
	}
	
	SECTION("provided indirect map ref") {
		// TODO: Enable after container base rework
		// 
		// auto base = kangaru::compat::make_container_base(
		// 	kangaru::compat::basic_mapped_service_construction<kgr::map<>, kangaru::strict_deducer>{},
		// 	kangaru::make_strict_spread_injector_function{},
		// 	kangaru::rvalue_source{provided12{12}}
		// );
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
	
	SECTION("Autowire dependent on cached") {
		auto base = kangaru::compat::make_container_base();
		auto container = kangaru::container{base};
		
		kangaru::provide<cached13&>(container).value = 13;
		auto s = kangaru::provide<s13>(container);
		CHECK(s.c.value == 13);
	}
	
	SECTION("Autowire dependent on not mapped") {
		auto base = kangaru::compat::make_container_base();
		auto container = kangaru::container{base};
		
		kangaru::provide<cached14&>(container).value = 14;
		auto s = kangaru::provide<s14>(container);
		CHECK(s.u.c.value == 14);
	}
	
	SECTION("Provided dependent on cached") {
		auto base = kangaru::compat::make_container_base();
		auto container = kangaru::container{base};
		
		kangaru::provide<cached15&>(container).value = 15;
		auto s = kangaru::provide<s15>(container);
		CHECK(s.c.value == 15);
	}
	
	SECTION("Provided dependent on not mapped") {
		auto base = kangaru::compat::make_container_base();
		auto container = kangaru::container{base};
		
		kangaru::provide<cached16&>(container).value = 16;
		auto s = kangaru::provide<s16>(container);
		CHECK(s.u.c.value == 16);
	}
	
	SECTION("Autocall dependency single") {
		auto base = kangaru::compat::make_container_base();
		auto container = kangaru::container{base};
		
		kangaru::provide<s17_1&>(container).val = 12;
		auto s = kangaru::provide<s17_2>(container);
		CHECK(s.called == 1);
		CHECK(s.val == 12);
	}
	
	SECTION("Autocall on single service called") {
		auto base = kangaru::compat::make_container_base();
		auto container = kangaru::container{base};
		
		kangaru::provide<s18_1&>(container).val = 12;
		auto s = kangaru::provide<s18_2&>(container);
		CHECK(s.called == 1);
		CHECK(s.val == 12);
	}
	
	SECTION("Autocall dependency nonsingle") {
		auto base = kangaru::compat::make_container_base();
		auto container = kangaru::container{base};
		
		kangaru::provide<s19_1&>(container).val = 12;
		auto s = kangaru::provide<s19_3>(container);
		CHECK(s.called == 1);
		CHECK(s.val == 12);
	}
	
	SECTION("Autocall dependency unmapped") {
		auto base = kangaru::compat::make_container_base();
		auto container = kangaru::container{base};
		
		kangaru::provide<s20_1&>(container).val = 12;
		auto s = kangaru::provide<s20_3>(container);
		CHECK(s.called == 1);
		CHECK(s.val == 12);
	}

	SECTION("Autocall dependency cached") {
		auto base = kangaru::compat::make_container_base();
		auto container = kangaru::container{base};
		
		kangaru::provide<s21_1&>(container).val = 12;
		auto s = kangaru::provide<s21_2>(container);
		CHECK(s.called == 1);
		CHECK(s.val == 12);
	}

	// TODO: Add test for all overloads of make_container_base
}
