#ifndef KANGARU5_COMPATIBILITY_V4_HPP
#define KANGARU5_COMPATIBILITY_V4_HPP

#include "detail/v4_compat/autocall.hpp"
#include "detail/v4_compat/autowire.hpp"
#include "detail/v4_compat/autowire_services.hpp"
#include "detail/v4_compat/concepts.hpp"
#include "detail/v4_compat/construct_function.hpp"
#include "detail/v4_compat/container.hpp"
#include "detail/v4_compat/container_base.hpp"
#include "detail/v4_compat/exceptions.hpp"
#include "detail/v4_compat/injection.hpp"
#include "detail/v4_compat/injector.hpp"
#include "detail/v4_compat/operators.hpp"
#include "detail/v4_compat/optional.hpp"
#include "detail/v4_compat/polymorphic.hpp"
#include "detail/v4_compat/predicate.hpp"
#include "detail/v4_compat/service_adapter.hpp"
#include "detail/v4_compat/service_map.hpp"
#include "detail/v4_compat/services.hpp"
#include "detail/v4_compat/single.hpp"
#include "detail/v4_compat/type_id.hpp"
#include "detail/v4_compat/utility.hpp"

#ifndef KANGARU5_MODULES
#include "kangaru.hpp"
#endif

#include "detail/define.hpp"

KANGARU5_EXPORT namespace kgr = kangaru::v4_compat::kgr;
static_assert(std::same_as<kgr::container, kangaru::v4_compat::kgr::container>);

#include "detail/undef.hpp"

#endif // KANGARU5_COMPATIBILITY_V4_HPP
