#pragma once

namespace vql
{
namespace detail
{
    inline consteval meta_infos update_queries(meta_info m, meta_infos queries)
    {
        meta_infos labels;
        for (meta_info label : annotations_of(m))
        {
            meta_info label_type = remove_const(type_of(label));
            if (is_label(label_type)) labels.push_back(label_type);
        }

        meta_infos ret;
        for (auto query : queries)
        {
            meta_info underlying = template_arguments_of(query)[0];
            bool found = false;
            if (is_label(underlying))
            {
                bool should_find = std::meta::extract<size_t>(template_arguments_of(query)[1]) > 0zu;
                for (auto label : labels)
                {
                    if (is_descendent_of(label, underlying))
                    {
                        if (!should_find) return { ^^null_type };
                        found = true;
                        break;
                    }
                }
            }
            if (!found) ret.push_back(query);
        }
        return ret;
    }
}

consteval bool is_table_group_layout_like(meta_info layout)
{
    if (!is_class_type(layout))
        return false;

    for (meta_info m : nonstatic_data_members_of(layout, std::meta::access_context::current()))
        if (!is_template_of(remove_cvref(type_of(m)), ^^table))
            return false;
    
    return true;
}

template <TableGroupLayoutLike Layout>
template <typename System>
void table_group<Layout>::apply(auto&&... args)
{
    template for (constexpr size_t I : std::views::iota(0zu, size))
    {
        static constexpr auto m = layout_members[I];
        using table_t = [:remove_cvref(type_of(m)):];
        if constexpr (table_t::matches(detail::update_queries(m, get_system_queries(^^System))))
            System{}(tables.[:m:], args...);
    }
}

template <TableGroupLayoutLike Layout>
template <typename System>
void table_group<Layout>::apply(auto&&... args) const
{
    template for (constexpr size_t I : std::views::iota(0zu, size))
    {
        static constexpr auto m = layout_members[I];
        using table_t = [:remove_cvref(type_of(m)):];
        if constexpr (table_t::matches(detail::update_queries(m, get_system_queries(^^System))))
            System{}(tables.[:m:], args...);
    }
}

template <TableGroupLayoutLike Layout>
void table_group<Layout>::apply(auto&& system, auto&&... args)
{
    template for (constexpr size_t I : std::views::iota(0zu, size))
    {
        static constexpr auto m = layout_members[I];
        using table_t = [:remove_cvref(type_of(m)):];
        if constexpr (table_t::matches(detail::update_queries(m, get_system_queries(std::meta::dealias(^^std::decay_t<decltype(system)>)))))
            system(tables.[:m:], args...);
    }
}

template <TableGroupLayoutLike Layout>
void table_group<Layout>::apply(auto&& system, auto&&... args) const
{
    template for (constexpr size_t I : std::views::iota(0zu, size))
    {
        static constexpr auto m = layout_members[I];
        using table_t = [:remove_cvref(type_of(m)):];
        if constexpr (table_t::matches(detail::update_queries(m, get_system_queries(std::meta::dealias(^^std::decay_t<decltype(system)>)))))
            system(tables.[:m:], args...);
    }
}
}
