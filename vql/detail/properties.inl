#pragma once

namespace vql
{
consteval bool is_property_root(meta_info r)
{
    return is_template_of(r, ^^property_root);
}

consteval bool is_property(meta_info r)
{
    return !has_physical_size(r) && property_root_of(r) != ^^null_type;
}

consteval meta_info property_root_of(meta_info base)
{
    do
    {
        base = base_of(base);
        if (base == ^^null_type) return ^^null_type;
        else if (is_property_root(base)) return base;
    } while (true);
    return ^^null_type;
}

consteval meta_info prop_target_type(meta_info r)
{
    if (!is_property(r)) return ^^null_type;
    return template_arguments_of(property_root_of(r))[0];
}
}