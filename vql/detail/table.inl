#pragma once

#include <format>
#include <print>

#define _VQL_IMP_IT_FUNC(func_name, it_name, ...)                                                                                                              \
template <TableLayoutLike Layout, TableMetadata Metadata>                                                                                                      \
template <Property P>                                                                                                                                          \
auto table<Layout, Metadata>::func_name() noexcept                                                                                                             \
{                                                                                                                                                              \
    static constexpr auto [underlying, I, offset] = get_prop(^^P);                                                                                             \
    using it_type = [:underlying:];                                                                                                                            \
    static constexpr meta_info v = view_members[I];                                                                                                            \
    static constexpr size_t Stride = size_of(template_arguments_of(type_of(v))[0]);                                                                            \
    __VA_ARGS__ it_type* address = reinterpret_cast<__VA_ARGS__ it_type*>(reinterpret_cast<__VA_ARGS__ std::byte*>(&views.[:v:].func_name()) + offset);        \
    return it_name<it_type, Stride>(address);                                                                                                                  \
}

namespace vql
{
namespace detail
{
    consteval bool can_flatten_member(meta_info m)
    {
        return annotations_of_with_type(m, ^^flatten_t).size() > 0zu && is_class_type(type_of(m)) && is_table_layout_like(type_of(m));
    }

    // TODO: warning about flattening non-class types or not table-layout-like types
    consteval meta_infos collect_members_for(meta_info layout)
    {
        meta_infos ret;
        auto members = std::meta::nonstatic_data_members_of(layout, std::meta::access_context::current());
        for (meta_info m : members)
        {
            meta_info t = type_of(m);
            if (!can_flatten_member(m))
            {
                meta_infos rename_annotations = annotations_of_with_type(m, ^^rename);
                if (rename_annotations.size() > 0zu)
                    ret.push_back(data_member_spec(t, { .name = extract<rename>(rename_annotations[0]).name }));
                else if (annotations_of_with_type(layout, ^^pluralise_t).size() != 0zu)
                    ret.push_back(data_member_spec(t, { .name = std::format("{}s", identifier_of(m)) }));
                else
                    ret.push_back(data_member_spec(t, { .name = identifier_of(m) }));
            }
            else
            {
                ret.append_range(collect_members_for(t));
            }
        }
        return ret;
    }

    consteval meta_infos collect_root_props_for(meta_info layout)
    {
        meta_infos ret;
        auto members = std::meta::nonstatic_data_members_of(layout, std::meta::access_context::current());
        for (meta_info m : members)
        {
            meta_info underlying_type = type_of(m);
            if (!can_flatten_member(m))
            {
                ret.push_back(^^null_type);
                meta_infos annotations = annotations_of(m);
                for (meta_info a : annotations)
                {
                    meta_info prop_type = remove_cvref(type_of(a));
                    if (are_convertible_types(underlying_type, prop_target_type(prop_type)))
                    {
                        ret.back() = prop_type;
                        break;
                    }
                }
            }
            else
            {
                ret.append_range(collect_root_props_for(underlying_type));
            }
        }
        return ret;
    }

    consteval std::vector<size_t> collect_offsets_for(meta_info layout, size_t base_offset)
    {
        std::vector<size_t> ret;
        for (meta_info m : nonstatic_data_members_of(layout, std::meta::access_context::current()))
        {
            size_t offset = static_cast<size_t>(offset_of(m).bytes);
            if (!can_flatten_member(m))
                ret.push_back(base_offset + offset);
            else
                ret.append_range(collect_offsets_for(type_of(m), base_offset + offset));
        }
        return ret;
    }

    consteval prop_info get_nested_prop(meta_info prop, meta_info r, size_t base_offset)
    {
        for (meta_info m : nonstatic_data_members_of(r, std::meta::access_context::current()))
        {
            meta_infos annotations = annotations_of(m);
            size_t offset = static_cast<size_t>(offset_of(m).bytes);
            meta_info underlying_type = type_of(m);
            for (meta_info a : annotations)
            {
                meta_info prop_type = remove_cvref(type_of(a));
                if (are_convertible_types(underlying_type, prop_target_type(prop_type)) && is_descendent_of(prop_type, prop))
                    return detail::prop_info{underlying_type, std::numeric_limits<size_t>::max(), base_offset + offset};
            }
            if (!is_table_layout_like(underlying_type))
                continue;
            prop_info nested_prop = get_nested_prop(prop, underlying_type, base_offset + offset);
            if (nested_prop.underlying_type != ^^null_type)
                return nested_prop;
        }
        return detail::prop_info{^^null_type, std::numeric_limits<size_t>::max(), std::numeric_limits<size_t>::max()};
    }
}

consteval bool is_table_layout_like(meta_info r)
{
    return is_class_type(r) &&
        nonstatic_data_members_of(r, std::meta::access_context::current()).size() > 0 &&
        is_move_constructible_type(r) &&
        is_move_assignable_type(r);
}

template <TableLayoutLike Layout, TableMetadata Metadata>
template <typename T, size_t Index>
size_t table<Layout, Metadata>::column_view<T, Index>::count() const noexcept
{
    return reinterpret_cast<const table<Layout, Metadata>*>(reinterpret_cast<const std::byte*>(this) - s_offset)->count();
}

template <TableLayoutLike Layout, TableMetadata Metadata>
template <typename T, size_t Index>
size_t table<Layout, Metadata>::column_view<T, Index>::capacity() const noexcept
{
    return reinterpret_cast<const table<Layout, Metadata>*>(reinterpret_cast<const std::byte*>(this) - s_offset)->capacity();
}

template <TableLayoutLike Layout, TableMetadata Metadata>
void table<Layout, Metadata>::allocate_and_initialize_views()
{
    std::array<size_t, size> sizes;
    size_t total{};
    template for (constexpr auto I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        using view_type = [:std::meta::type_of(v):];
        sizes[I] = next_multiple_of_power_of_2<cache_line_size>(sizeof(typename view_type::value_t) * m_capacity);
        total += sizes[I];
    }
    m_data = allocate_aligned_bytes(total);
    std::byte* block = reinterpret_cast<std::byte*>(m_data.get());
    template for (constexpr auto I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        using view_type = [:std::meta::type_of(v):];
        views.[:v:].m_ptr = reinterpret_cast<view_type::ptr_t>(block);
        block += sizes[I];
    }
}

template <TableLayoutLike Layout, TableMetadata Metadata>
void table<Layout, Metadata>::reallocate(size_t new_capacity)
{
    new_capacity = new_capacity > 0zu ? new_capacity : 1zu;
    table t(new_capacity);
    template for (constexpr size_t I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        auto& view = views.[:v:];
        auto& new_view = t.views.[:v:];
        std::uninitialized_move(view.begin(), view.end(), new_view.begin());
    }
    swap_views(t);
    m_capacity = new_capacity;
    m_data.swap(t.m_data);
}

template <TableLayoutLike Layout, TableMetadata Metadata>
constexpr size_t table<Layout, Metadata>::calculate_new_capacity_for(size_t needed) const noexcept
{
    assert(m_capacity < needed);
    return next_power_of_2(needed);
}

template <TableLayoutLike Layout, TableMetadata Metadata>
std::pair<size_t, size_t> table<Layout, Metadata>::reallocate_if_needed(size_t n)
{
    if (n > m_capacity) reallocate(calculate_new_capacity_for(n));
    return {m_count, n};
}

template <TableLayoutLike Layout, TableMetadata Metadata>
table<Layout, Metadata>::table(size_t initial_capacity) : m_capacity(initial_capacity), m_count()
{
    assert(initial_capacity > 0zu);
    allocate_and_initialize_views();
}

template <TableLayoutLike Layout, TableMetadata Metadata>
table<Layout, Metadata>::table(size_t initial_count, const Layout& w) _VQL_TRAIT_SUFFIX(copy_constructible)
    : m_capacity(calculate_new_capacity_for(initial_count)), m_count(0zu)
{
    assert(initial_count > 0zu);
    allocate_and_initialize_views();
    append(initial_count, w);
}

template <TableLayoutLike Layout, TableMetadata Metadata>
table<Layout, Metadata>::table(const table& other) _VQL_TRAIT_SUFFIX(copy_constructible) : m_capacity(other.m_capacity), m_count(other.m_count)
{
    allocate_and_initialize_views();
    template for (constexpr size_t I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        auto& view = views.[:v:];
        const auto& other_view = other.views.[:v:];
        std::uninitialized_copy(other_view.cbegin(), other_view.cend(), view.begin());
    }
}

template <TableLayoutLike Layout, TableMetadata Metadata>
table<Layout, Metadata>::table(table&& other)
    : m_capacity(other.m_capacity), m_count(other.m_count), views(), m_data(std::move(other.m_data))
{
    template for (constexpr auto I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        views.[:v:].m_ptr = other.views.[:v:].m_ptr;
    }
}

template <TableLayoutLike Layout, TableMetadata Metadata>
table<Layout, Metadata>& table<Layout, Metadata>::operator=(const table& other) _VQL_TRAIT_SUFFIX(copy_assignable)
{
    m_capacity = other.m_capacity;
    m_count = other.m_count;
    m_data.reset();
    allocate_and_initialize_views();
    template for (constexpr size_t I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        auto& view = views.[:v:];
        const auto& other_view = other.views.[:v:];
        std::uninitialized_copy(other_view.cbegin(), other_view.cend(), view.begin());
    }
    return *this;
}

template <TableLayoutLike Layout, TableMetadata Metadata>
table<Layout, Metadata>& table<Layout, Metadata>::operator=(table&& other)
{
    m_capacity = other.m_capacity;
    m_count = other.m_count;
    template for (constexpr auto I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        views.[:v:].m_ptr = other.views.[:v:].m_ptr;
    }
    m_data = std::move(other.m_data);
    return *this;
}

template <TableLayoutLike Layout, TableMetadata Metadata>
table<Layout, Metadata>::~table()
{
    clear();
    m_capacity = 0zu;
    m_data.reset();
}

template <TableLayoutLike Layout, TableMetadata Metadata>
size_t table<Layout, Metadata>::push_back() _VQL_TRAIT_SUFFIX(default_constructible)
{
    auto [old_count, new_count] = reallocate_if_needed(m_count + 1zu);
    template for (constexpr size_t I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        std::construct_at(&views.[:v:].end());
    }
    m_count = new_count;
    return old_count;
}

template <TableLayoutLike Layout, TableMetadata Metadata>
template <size_t I>
auto& table<Layout, Metadata>::get_layout_member(Layout& w)
{
    return *reinterpret_cast<[:type_of(view_members[I]):]::value_t*>(reinterpret_cast<std::byte*>(&w) + layout_offsets[I]);
}

template <TableLayoutLike Layout, TableMetadata Metadata>
template <size_t I>
const auto& table<Layout, Metadata>::get_layout_member(const Layout& w)
{
    return *reinterpret_cast<const [:type_of(view_members[I]):]::value_t*>(reinterpret_cast<const std::byte*>(&w) + layout_offsets[I]);
}

template <TableLayoutLike Layout, TableMetadata Metadata>
template <size_t I>
auto&& table<Layout, Metadata>::get_layout_member(Layout&& w)
{
    return std::move(*reinterpret_cast<[:type_of(view_members[I]):]::value_t*>(reinterpret_cast<const std::byte*>(&w) + layout_offsets[I]));
}

template <TableLayoutLike Layout, TableMetadata Metadata>
size_t table<Layout, Metadata>::push_back(const Layout& w) _VQL_TRAIT_SUFFIX(copy_constructible)
{
    auto [old_count, new_count] = reallocate_if_needed(m_count + 1zu);
    template for (constexpr size_t I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        const auto& value = get_layout_member<I>(w);
        std::construct_at(&views.[:v:].end(), value);
    }
    m_count = new_count;
    return old_count;
}

template <TableLayoutLike Layout, TableMetadata Metadata>
size_t table<Layout, Metadata>::push_back(Layout&& w)
{
    auto [old_count, new_count] = reallocate_if_needed(m_count + 1zu);
    template for (constexpr size_t I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        auto&& value = get_layout_member<I>(w);
        std::construct_at(&views.[:v:].end(), std::move(value));
    }
    m_count = new_count;
    return old_count;
}

template <TableLayoutLike Layout, TableMetadata Metadata>
size_t table<Layout, Metadata>::append(size_t n) _VQL_TRAIT_SUFFIX(default_constructible)
{
    if (n == 0zu) return m_count;
    auto [old_count, new_count] = reallocate_if_needed(m_count + n);
    m_count = new_count;
    template for (constexpr size_t I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        auto& view = views.[:v:];
        auto ite = view.end();
        for (auto it = view.begin() + old_count; it != ite; ++it)
            std::construct_at(&it);
    }
    return old_count;
}

template <TableLayoutLike Layout, TableMetadata Metadata>
size_t table<Layout, Metadata>::append(size_t n, const Layout& w) _VQL_TRAIT_SUFFIX(copy_constructible)
{
    if (n == 0zu) return m_count;
    auto [old_count, new_count] = reallocate_if_needed(m_count + n);
    m_count = new_count;
    template for (constexpr size_t I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        auto& view = views.[:v:];
        auto ite = view.end();
        const auto& value = get_layout_member<I>(w);
        for (auto it = view.begin() + old_count; it != ite; ++it)
            std::construct_at(&it, value);
    }
    return old_count;
}

template <TableLayoutLike Layout, TableMetadata Metadata>
size_t table<Layout, Metadata>::append(const table<Layout, Metadata>& other) _VQL_TRAIT_SUFFIX(copy_constructible)
{
    if (other.m_count == 0zu) return m_count;
    auto [old_count, new_count] = reallocate_if_needed(m_count + other.m_count);
    template for (constexpr size_t I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        auto& view = views.[:v:];
        const auto& other_view = other.views.[:v:];
        std::uninitialized_copy(other_view.cbegin(), other_view.cend(), view.end());
    }
    m_count = new_count;
    return old_count;
}

template <TableLayoutLike Layout, TableMetadata Metadata>
size_t table<Layout, Metadata>::append(table<Layout, Metadata>&& other)
{
    if (other.m_count == 0zu) return m_count;
    auto [old_count, new_count] = reallocate_if_needed(m_count + other.m_count);
    template for (constexpr size_t I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        auto& view = views.[:v:];
        auto& other_view = other.views.[:v:];
        std::uninitialized_move(other_view.begin(), other_view.end(), view.end());
    }
    m_count = new_count;
    return old_count;
}

template <TableLayoutLike Layout, TableMetadata Metadata>
void table<Layout, Metadata>::resize(size_t n) _VQL_TRAIT_SUFFIX(default_constructible)
{
    if (n == m_count) return;
    else if (n > m_count)
    {
        append(n - m_count);
        return;
    }
    template for (constexpr size_t I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        auto& view = views.[:v:];
        std::destroy(view.cbegin() + n, view.cend());
    }
    m_count = n;
}

template <TableLayoutLike Layout, TableMetadata Metadata>
void table<Layout, Metadata>::resize(size_t n, const Layout& w) _VQL_TRAIT_SUFFIX(copy_constructible)
{
    if (n == m_count) return;
    else if (n > m_count)
    {
        append(n - m_count, w);
        return;
    }
    template for (constexpr size_t I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        auto& view = views.[:v:];
        std::destroy(view.cbegin() + n, view.cend());
    }
    m_count = n;
}

template <TableLayoutLike Layout, TableMetadata Metadata>
void table<Layout, Metadata>::swap_views(table& other) noexcept
{
    template for (constexpr auto I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        std::swap(views.[:v:].m_ptr, other.views.[:v:].m_ptr);
    }
}

template <TableLayoutLike Layout, TableMetadata Metadata>
void table<Layout, Metadata>::swap(table<Layout, Metadata>& other) noexcept
{
    std::swap(m_capacity, other.m_capacity);
    std::swap(m_count, other.m_count);
    swap_views(other);
    std::swap(m_data, other.m_data);
}

template <TableLayoutLike Layout, TableMetadata Metadata>
void table<Layout, Metadata>::clear() noexcept
{
    template for (constexpr size_t I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        const auto& view = views.[:v:];
        std::ranges::destroy(view.cbegin(), view.cend());
    }
    m_count = 0zu;
}

template <TableLayoutLike Layout, TableMetadata Metadata>
void table<Layout, Metadata>::reserve(size_t new_capacity) { if (new_capacity > m_capacity) reallocate(new_capacity); }

template <TableLayoutLike Layout, TableMetadata Metadata>
void table<Layout, Metadata>::shrink_to_fit() { if (m_count < m_capacity) reallocate(m_count); }

template <TableLayoutLike Layout, TableMetadata Metadata>
consteval detail::prop_info table<Layout, Metadata>::get_prop(meta_info prop)
{
    for (size_t i = 0zu; i < size; ++i)
    {
        meta_info view_type = template_arguments_of(type_of(view_members[i]))[0];
        if (is_descendent_of(layout_props[i], prop))
            return detail::prop_info{view_type, i, 0zu};
        if (!is_table_layout_like(view_type))
            continue;
        detail::prop_info nested_prop = detail::get_nested_prop(prop, view_type);
        if (nested_prop.underlying_type != ^^null_type)
        {
            nested_prop.view_index = i;
            return nested_prop;
        }
    }
    throw std::meta::exception("VQL ERROR: Requested property not found in table", prop);
}

_VQL_IMP_IT_FUNC(begin, iterator);
_VQL_IMP_IT_FUNC(end, iterator);
_VQL_IMP_IT_FUNC(rbegin, reverse_iterator);
_VQL_IMP_IT_FUNC(rend, reverse_iterator);
_VQL_IMP_IT_FUNC(cbegin, const_iterator, const);
_VQL_IMP_IT_FUNC(cend, const_iterator, const);
_VQL_IMP_IT_FUNC(crbegin, const_reverse_iterator, const);
_VQL_IMP_IT_FUNC(crend, const_reverse_iterator, const);
}