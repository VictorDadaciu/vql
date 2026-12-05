#pragma once

#include "utils.h"

// TODO: support multiple inheritance for labels and properties
#define VQL_DEFINE_LABEL(name) struct name : public vql::label_root_t

#define VQL_DERIVE_LABEL(name, base)        \
struct name : public base                   \
{                                           \
    static_assert(vql::Label<base>);        \
};

#ifndef VQL_KEEP_PREFIX
#define DEFINE_LABEL    VQL_DEFINE_LABEL
#define DERIVE_LABEL    VQL_DERIVE_LABEL
#endif

namespace vql
{
struct label_root_t {};

consteval bool is_label(meta_info);

template <typename T>
concept Label = is_label(^^T);
}

#include "detail/labels.inl"
