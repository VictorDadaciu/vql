#pragma once

#include "utils.h"

#define VQL_PROP_ROOT(underlying) vql::property_root<underlying>

#define VQL_DERIVE_PROP(name, base)                                       \
struct name : public base                                                 \
{                                                                         \
    using base::target_t;                                                 \
    using base::root_t;                                                   \
    using prop_t = name;                                                  \
}

#ifndef VQL_KEEP_PREFIX
#define PROP_ROOT       VQL_PROP_ROOT
#define DERIVE_PROP     VQL_DERIVE_PROP
#endif

namespace vql
{
consteval bool is_property_root(meta_info);
consteval bool is_property(meta_info);

template <typename T>
concept PropertyRoot = is_property_root(^^T);

template <typename T>
concept Property = is_property(^^T);

template <PhysicalData T> requires (!PropertyRoot<T> && !Property<T>)
struct property_root
{
    using target_t = T;
    using root_t = property_root<T>;
};
}

#include "detail/properties.inl"
