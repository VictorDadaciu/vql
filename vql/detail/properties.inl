#pragma once

namespace vql
{
consteval bool is_property_root(meta_info r)
{
    return is_template_of(r, ^^property_root);
}

consteval bool is_property(meta_info base)
{
    if (has_physical_size(base)) return false;
    do
    {
        base = base_of(base);
        if (base == ^^null_type) return false;
        else if (is_template_of(base, ^^property_root)) return true;
    } while (true);
    return false;
}
}