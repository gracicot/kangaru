import kangaru.v4_compat;

struct a {
	friend auto service_map(a const&) -> kgr::autowire;
};

int main() {
	kgr::container{}.invoke([](a) {});
}
