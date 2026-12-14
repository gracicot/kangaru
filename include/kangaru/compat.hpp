#ifndef KANGARU5_COMPATIBILITY_V4_HPP
#define KANGARU5_COMPATIBILITY_V4_HPP

#include "detail/compat/autocall.hpp"
#include "detail/compat/autowire.hpp"
#include "detail/compat/autowire_services.hpp"
#include "detail/compat/concepts.hpp"
#include "detail/compat/construct_function.hpp"
#include "detail/compat/container.hpp"
#include "detail/compat/container_base.hpp"
#include "detail/compat/exceptions.hpp"
#include "detail/compat/injection.hpp"
#include "detail/compat/injector.hpp"
#include "detail/compat/operators.hpp"
#include "detail/compat/optional.hpp"
#include "detail/compat/polymorphic.hpp"
#include "detail/compat/predicate.hpp"
#include "detail/compat/service_adapter.hpp"
#include "detail/compat/service_map.hpp"
#include "detail/compat/services.hpp"
#include "detail/compat/single.hpp"
#include "detail/compat/type_id.hpp"
#include "detail/compat/utility.hpp"

#ifndef KANGARU5_MODULES
#include "kangaru.hpp"
#endif

#include "detail/define.hpp"

KANGARU5_EXPORT namespace kgr = kangaru::compat::kgr;
static_assert(std::same_as<kgr::container, kangaru::compat::kgr::container>);

#include "detail/undef.hpp"

#endif // KANGARU5_COMPATIBILITY_V4_HPP
