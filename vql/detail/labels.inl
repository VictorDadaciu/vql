#pragma once

namespace vql
{
consteval bool is_label(meta_info base)
{
    if (has_physical_size(base)) return false;
    do
    {
        base = base_of(base);
        if (base == ^^null_type) return false;
        else if (base == ^^label_root_t) return true;
    } while(true);
    return false;
}
}
