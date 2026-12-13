#pragma once

#include "table.h"

namespace vql
{
consteval bool is_table_group_layout_like(meta_info);

template <typename T>
concept TableGroupLayoutLike = is_table_group_layout_like(^^T);

template <TableGroupLayoutLike Layout>
class table_group
{
    static constexpr auto layout_members = std::define_static_array(nonstatic_data_members_of(^^Layout, std::meta::access_context::current()));
    static constexpr size_t size = layout_members.size();

public:
    table_group() _VQL_TRAIT_SUFFIX(default_constructible) = default;

    table_group(const table_group&) _VQL_TRAIT_SUFFIX(copy_constructible) = default;
    table_group(table_group&&) _VQL_TRAIT_SUFFIX(move_constructible) = default;

    table_group& operator=(const table_group&) _VQL_TRAIT_SUFFIX(copy_assignable) = default;
    table_group& operator=(table_group&&) _VQL_TRAIT_SUFFIX(move_assignable) = default;

    ~table_group() = default;

    template <typename System> void apply(auto&&...);
    template <typename System> void apply(auto&&...) const;
    void apply(auto&&, auto&&...);
    void apply(auto&&, auto&&...) const;

    Layout tables;
};

template <typename T>
concept TableGroup = is_template_of(^^T, ^^table_group);

template <typename System> void apply(TableGroup auto& t, auto&&... args) { return t.template apply<System>(args...); }
template <typename System> void apply(const TableGroup auto& t, auto&&... args) { return t.template apply<System>(args...); }
void apply(auto&& system, TableGroup auto& t, auto&&... args) { return t.template apply(system, args...); }
void apply(auto&& system, const TableGroup auto& t, auto&&... args) { return t.template apply(system, args...); }
}

#include "detail/table_group.inl"
