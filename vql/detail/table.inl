#pragma once

#include <cstring>
#include <format>
#include <numeric>
#include <print>

namespace vql
{
namespace detail
{
    inline consteval prop_info get_nested_prop(meta_info prop, meta_info r, size_t& index, size_t base_offset = 0zu)
    {
        for (meta_info m : nonstatic_data_members_of(r, std::meta::access_context::current()))
        {
            meta_infos annotations = annotations_of(m);
            size_t offset = base_offset + static_cast<size_t>(offset_of(m).bytes);
            meta_info underlying_type = type_of(m);
            for (meta_info a : annotations)
            {
                meta_info prop_type = remove_const(type_of(a));
                if (are_convertible_types(underlying_type, prop_target_type(prop_type)) && is_descendent_of(prop_type, prop))
                    if (index-- == 0zu)
                        return prop_info{underlying_type, null_value, offset};
            }
            if (!is_table_layout_like(underlying_type))
                continue;
            auto nested_prop = detail::get_nested_prop(prop, underlying_type, index, offset);
            if (nested_prop) return nested_prop;
        }
        return prop_info{};
    }

    consteval bool can_flatten_member(meta_info m)
    {
        return annotations_of_with_type(m, ^^flatten_t).size() > 0zu && is_class_type(type_of(m)) && is_table_layout_like(type_of(m));
    }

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
                    meta_info prop_type = remove_const(type_of(a));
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

    consteval meta_infos collect_labels_for(meta_info layout)
    {
        meta_infos ret;
        bool ignore_nested_labels = false;
        for (meta_info a : annotations_of(layout))
        {
            meta_info label_type = remove_const(type_of(a));
            if (is_label(label_type)) ret.push_back(label_type);
            else if (label_type == ^^ignore_nested_labels_t) ignore_nested_labels = true;
        }
        if (ignore_nested_labels)
            return ret;
        for (meta_info m : std::meta::nonstatic_data_members_of(layout, std::meta::access_context::current()))
            if (can_flatten_member(m))
                ret.append_range(collect_labels_for(type_of(m)));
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

    inline void internal_handle_data<true>::invalidate_handle(size_t row_index) noexcept
    {
        uint32_t handle_data_index = handle_data_indices[row_index];
        if (handle_data_index >= handle_datas.size()) return;
        handle_datas[handle_data_index].row_index = static_cast<size_t>(free_handle_data_index);
        free_handle_data_index = handle_data_index;
        ++handle_datas[handle_data_index].generation;
    }

    inline void internal_handle_data<true>::refresh_handle(size_t row_index) noexcept
    {
        uint32_t handle_data_index = handle_data_indices[row_index];
        if (handle_data_index >= handle_datas.size()) return;
        handle_datas[handle_data_index].row_index = static_cast<uint32_t>(row_index);
    }

    inline uint32_t internal_handle_data<true>::get_free_handle_data_index() noexcept
    {
        if (free_handle_data_index == null_value32)
        {
            uint32_t ret = static_cast<uint32_t>(handle_datas.size());
            handle_datas.push_back(handle_data{null_value, 0u});
            return ret;
        }
        uint32_t ret = free_handle_data_index;
        free_handle_data_index = static_cast<uint32_t>(handle_datas[free_handle_data_index].row_index);
        return ret;
    }

    inline void internal_handle_data<true>::clear(size_t n) noexcept
    {
        for (size_t i = 0zu; i < n; ++i) invalidate_handle(i);
        handle_datas.clear();
        free_handle_data_index = null_value32;
    }
}

consteval bool is_table_layout_like(meta_info r)
{
    return is_class_type(r) &&
        nonstatic_data_members_of(r, std::meta::access_context::current()).size() > 0 &&
        is_move_constructible_type(r) &&
        is_move_assignable_type(r);
}

consteval meta_infos get_system_queries(meta_info s)
{
    meta_infos ret;
    for (auto a : annotations_of(s))
    {
        meta_info t = remove_const(type_of(a));
        if (is_template_of(t, ^^needs_t)) ret.push_back(t);
    }
    return ret;
}

#define _VQL_GET_PARENT() reinterpret_cast<const table<Layout>*>(reinterpret_cast<const std::byte*>(this) - s_offset)

template <TableLayoutLike Layout>
template <typename T, size_t Index>
size_t table<Layout>::column_view<T, Index>::count() const noexcept
{
    return _VQL_GET_PARENT()->count();
}

template <TableLayoutLike Layout>
template <typename T, size_t Index>
size_t table<Layout>::column_view<T, Index>::capacity() const noexcept
{
    return _VQL_GET_PARENT()->capacity();
}

template <TableLayoutLike Layout>
template <typename T, size_t Index>
size_t table<Layout>::column_view<T, Index>::front(size_t i) const noexcept
{
    return _VQL_GET_PARENT()->front(i);
}

template <TableLayoutLike Layout>
template <typename T, size_t Index>
size_t table<Layout>::column_view<T, Index>::back(size_t i) const noexcept
{
    return _VQL_GET_PARENT()->back(i);
}

template <TableLayoutLike Layout>
void table<Layout>::allocate_and_initialize_views()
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
    if constexpr (is_handled)
        total += next_multiple_of_power_of_2<cache_line_size>(sizeof(uint32_t) * m_capacity);

    m_data = allocate_aligned_bytes(total);
    std::byte* block = reinterpret_cast<std::byte*>(m_data.get());
    template for (constexpr auto I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        using view_type = [:std::meta::type_of(v):];
        views.[:v:].m_ptr = reinterpret_cast<view_type::ptr_t>(block);
        block += sizes[I];
    }
    if constexpr (is_handled)
        m_handles.handle_data_indices = reinterpret_cast<uint32_t*>(block);
}

template <TableLayoutLike Layout>
void table<Layout>::reallocate(size_t new_capacity)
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
    if constexpr (is_handled)
    {
        memcpy(t.m_handles.handle_data_indices, m_handles.handle_data_indices, sizeof(uint32_t) * m_count);
        std::swap(m_handles.handle_data_indices, t.m_handles.handle_data_indices);
    }
    swap_views(t);
    m_capacity = new_capacity;
    m_data.swap(t.m_data);
}

template <TableLayoutLike Layout>
constexpr size_t table<Layout>::calculate_new_capacity_for(size_t needed) const noexcept
{
    assert(m_capacity < needed);
    return next_power_of_2(needed);
}

template <TableLayoutLike Layout>
std::pair<size_t, size_t> table<Layout>::reallocate_if_needed(size_t n)
{
    if (n > m_capacity) reallocate(calculate_new_capacity_for(n));
    return {m_count, n};
}

template <TableLayoutLike Layout>
table<Layout>::table(size_t initial_capacity) : m_capacity(initial_capacity), m_count()
{
    assert(initial_capacity > 0zu);
    allocate_and_initialize_views();
}

template <TableLayoutLike Layout>
table<Layout>::table(size_t initial_count, const Layout& w) _VQL_TRAIT_SUFFIX(copy_constructible)
    : m_capacity(calculate_new_capacity_for(initial_count)), m_count(0zu)
{
    assert(initial_count > 0zu);
    allocate_and_initialize_views();
    append(initial_count, w);
}

template <TableLayoutLike Layout>
table<Layout>::table(const table& other) _VQL_TRAIT_SUFFIX(copy_constructible) : m_capacity(other.m_capacity), m_count(other.m_count)
{
    allocate_and_initialize_views();
    template for (constexpr size_t I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        auto& view = views.[:v:];
        const auto& other_view = other.views.[:v:];
        std::uninitialized_copy(other_view.cbegin(), other_view.cend(), view.begin());
    }
    if constexpr (is_handled)
    {
        memcpy(m_handles.handle_data_indices, other.m_handles.handle_data_indices, sizeof(uint32_t) * m_count);
        m_handles.free_handle_data_index = other.m_handles.free_handle_data_index;
        m_handles.handle_datas = other.m_handles.handle_datas;
    }
}

template <TableLayoutLike Layout>
table<Layout>::table(table&& other)
    : m_capacity(other.m_capacity), m_count(other.m_count), views(), m_data(std::move(other.m_data))
{
    template for (constexpr auto I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        views.[:v:].m_ptr = other.views.[:v:].m_ptr;
        other.views.[:v:].m_ptr = nullptr;
    }
    if constexpr (is_handled)
    {
        m_handles = std::move(other.m_handles);
        other.m_handles.handle_data_indices = nullptr;
        other.m_handles.free_handle_data_index = null_value32;
    }
}

template <TableLayoutLike Layout>
table<Layout>& table<Layout>::operator=(const table& other) _VQL_TRAIT_SUFFIX(copy_assignable)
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
    if constexpr (is_handled)
    {
        m_handles.clear(m_count);
        memcpy(m_handles.handle_data_indices, other.m_handles.handle_data_indices, sizeof(uint32_t) * m_count);
        m_handles.free_handle_data_index = other.m_handles.free_handle_data_index;
        m_handles.handle_datas = other.m_handles.handle_datas;
    }
    return *this;
}

template <TableLayoutLike Layout>
table<Layout>& table<Layout>::operator=(table&& other)
{
    m_capacity = other.m_capacity;
    m_count = other.m_count;
    template for (constexpr auto I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        views.[:v:].m_ptr = other.views.[:v:].m_ptr;
    }
    if constexpr (is_handled)
    {
        m_handles = std::move(other.m_handles);
        other.m_handles.handle_data_indices = nullptr;
        other.m_handles.free_handle_data_index = null_value32;
    }
    m_data = std::move(other.m_data);
    return *this;
}

template <TableLayoutLike Layout>
table<Layout>::~table()
{
    clear();
    m_capacity = 0zu;
    m_data.reset();
    template for (constexpr auto I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        views.[:v:].m_ptr = nullptr;
    }
    if constexpr (is_handled)
        m_handles.handle_data_indices = nullptr;
}

template <TableLayoutLike Layout>
Layout table<Layout>::operator[](size_t i) const _VQL_TRAIT_SUFFIX(copy_assignable) // should ideally copy_construct
{
    assert(i < m_count);
    Layout w;
    template for (constexpr size_t I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        get_layout_member<I>(w) = views.[:v:][i];
    }
    return w;
}

template <TableLayoutLike Layout>
size_t table<Layout>::front(size_t i) const noexcept
{
    assert(m_count);
    return std::min(i, m_count - 1zu);
}

template <TableLayoutLike Layout>
size_t table<Layout>::back(size_t i) const noexcept
{
    assert(m_count);
    return std::max(static_cast<int64_t>(m_count) - static_cast<int64_t>(i) - 1z, 0z);
}

template <TableLayoutLike Layout>
size_t table<Layout>::push_back() _VQL_TRAIT_SUFFIX(default_constructible)
{
    auto [old_count, new_count] = reallocate_if_needed(m_count + 1zu);
    template for (constexpr size_t I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        std::construct_at(&views.[:v:].end());
    }
    if constexpr (is_handled)
        m_handles.handle_data_indices[m_count] = null_value32;
    m_count = new_count;
    return old_count;
}

template <TableLayoutLike Layout>
template <size_t I>
auto& table<Layout>::get_layout_member(Layout& w) const
{
    return *reinterpret_cast<[:type_of(view_members[I]):]::value_t*>(reinterpret_cast<std::byte*>(&w) + layout_offsets[I]);
}

template <TableLayoutLike Layout>
template <size_t I>
const auto& table<Layout>::get_layout_member(const Layout& w) const
{
    return *reinterpret_cast<const [:type_of(view_members[I]):]::value_t*>(reinterpret_cast<const std::byte*>(&w) + layout_offsets[I]);
}

template <TableLayoutLike Layout>
size_t table<Layout>::push_back(const Layout& w) _VQL_TRAIT_SUFFIX(copy_constructible)
{
    auto [old_count, new_count] = reallocate_if_needed(m_count + 1zu);
    template for (constexpr size_t I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        const auto& value = get_layout_member<I>(w);
        std::construct_at(&views.[:v:].end(), value);
    }
    if constexpr (is_handled)
        m_handles.handle_data_indices[m_count] = null_value32;
    m_count = new_count;
    return old_count;
}

template <TableLayoutLike Layout>
size_t table<Layout>::push_back(Layout&& w)
{
    auto [old_count, new_count] = reallocate_if_needed(m_count + 1zu);
    template for (constexpr size_t I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        auto&& value = get_layout_member<I>(w);
        std::construct_at(&views.[:v:].end(), std::move(value));
    }
    if constexpr (is_handled)
        m_handles.handle_data_indices[m_count] = null_value32;
    m_count = new_count;
    return old_count;
}

template <TableLayoutLike Layout>
size_t table<Layout>::append(size_t n) _VQL_TRAIT_SUFFIX(default_constructible)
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
    if constexpr (is_handled)
        memset(m_handles.handle_data_indices + old_count, 0b11111111, sizeof(uint32_t) * (new_count - old_count));
    return old_count;
}

template <TableLayoutLike Layout>
size_t table<Layout>::append(size_t n, const Layout& w) _VQL_TRAIT_SUFFIX(copy_constructible)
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
    if constexpr (is_handled)
        memset(m_handles.handle_data_indices + old_count, 0b11111111, sizeof(uint32_t) * (new_count - old_count));
    return old_count;
}

template <TableLayoutLike Layout>
size_t table<Layout>::append(const table<Layout>& other) _VQL_TRAIT_SUFFIX(copy_constructible)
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
    if constexpr (is_handled)
        memset(m_handles.handle_data_indices + old_count, 0b11111111, sizeof(uint32_t) * (new_count - old_count));
    m_count = new_count;
    return old_count;
}

template <TableLayoutLike Layout>
size_t table<Layout>::append(table<Layout>&& other)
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
    if constexpr (is_handled)
        memset(m_handles.handle_data_indices + old_count, 0b11111111, sizeof(uint32_t) * (new_count - old_count));
    m_count = new_count;
    return old_count;
}

template <TableLayoutLike Layout>
void table<Layout>::resize(size_t n) _VQL_TRAIT_SUFFIX(default_constructible)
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
    if constexpr (is_handled)
    {
        for (size_t i = n; i < m_count; ++i)
            m_handles.invalidate_handle(i);
    }
    m_count = n;
}

template <TableLayoutLike Layout>
void table<Layout>::resize(size_t n, const Layout& w) _VQL_TRAIT_SUFFIX(copy_constructible)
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

template <TableLayoutLike Layout>
void table<Layout>::swap_views(table& other) noexcept
{
    template for (constexpr auto I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        std::swap(views.[:v:].m_ptr, other.views.[:v:].m_ptr);
    }
}

template <TableLayoutLike Layout>
void table<Layout>::swap(table<Layout>& other) noexcept
{
    std::swap(m_capacity, other.m_capacity);
    std::swap(m_count, other.m_count);
    swap_views(other);
    std::swap(m_data, other.m_data);
    if constexpr (is_handled)
        std::swap(m_handles, other.m_handles);
}

template <TableLayoutLike Layout>
void table<Layout>::swap(size_t a, size_t b)
{
    assert(a < m_count);
    assert(b < m_count);
    template for (constexpr size_t I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        const auto& view = views.[:v:];
        std::swap(view[a], view[b]);
    }
    if constexpr (is_handled)
    {
        std::swap(m_handles.handle_data_indices[a], m_handles.handle_data_indices[b]);
        m_handles.refresh_handle(a);
        m_handles.refresh_handle(b);
    }
}

template <TableLayoutLike Layout>
void table<Layout>::clear() noexcept
{
    template for (constexpr size_t I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        const auto& view = views.[:v:];
        std::ranges::destroy(view.cbegin(), view.cend());
    }
    m_count = 0zu;
    if constexpr (is_handled)
        m_handles.clear(m_count);
}

template <TableLayoutLike Layout>
void table<Layout>::reserve(size_t new_capacity) { if (new_capacity > m_capacity) reallocate(new_capacity); }

template <TableLayoutLike Layout>
void table<Layout>::shrink_to_fit() { if (m_count < m_capacity) reallocate(m_count); }

template <TableLayoutLike Layout>
void table<Layout>::remove(size_t i)
{
    assert(i < m_count);
    size_t new_count = back();
    if (i < new_count)
    {
        template for (constexpr size_t I : std::views::iota(0zu, size))
        {
            constexpr meta_info v = view_members[I];
            auto& view = views.[:v:];
            std::move(view.begin() + i + 1, view.end(), view.begin() + i);
            std::destroy_at(&view[new_count]);
        }
        if constexpr (is_handled)
        {
            m_handles.invalidate_handle(new_count);
            for (size_t j = i; j < new_count; ++j)
            {
                m_handles.handle_data_indices[j] = m_handles.handle_data_indices[j + 1];
                m_handles.refresh_handle(j);
            }
        }
        m_count = new_count;
    }
    else
        pop_back();
}

template <TableLayoutLike Layout>
void table<Layout>::unordered_remove(size_t i)
{
    assert(i < m_count);
    size_t new_count = back();
    if (i < new_count)
    {
        template for (constexpr size_t I : std::views::iota(0zu, size))
        {
            constexpr meta_info v = view_members[I];
            auto& view = views.[:v:];
            view[i] = std::move(view[new_count]);
            std::destroy_at(&view[new_count]);
        }
        if constexpr (is_handled)
        {
            m_handles.invalidate_handle(i);
            m_handles.handle_data_indices[i] = m_handles.handle_data_indices[new_count];
            m_handles.refresh_handle(i);
        }
        m_count = new_count;
    }
    else
        pop_back();
}

// TODO: profile and see different options
template <TableLayoutLike Layout>
size_t table<Layout>::remove_if(Predicate<table<Layout>> auto&& pred)
{
    size_t last = 0zu;
    for (size_t i = 0zu; i < m_count; ++i)
    {
        if (!pred(*this, i))
        {
            if (i != last)
            {
                template for (constexpr size_t I : std::views::iota(0zu, size))
                {
                    constexpr meta_info v = view_members[I];
                    auto& view = views.[:v:];
                    view[last] = std::move(view[i]);
                }
                if constexpr (is_handled)
                {
                    m_handles.handle_data_indices[last] = m_handles.handle_data_indices[i];
                    m_handles.refresh_handle(last);
                }
            }
            ++last;
        }
        else
        {
            if constexpr (is_handled)
                m_handles.invalidate_handle(i);
        }
    }
    template for (constexpr size_t I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        auto& view = views.[:v:];
        std::destroy(view.cbegin() + last, view.cend());
    }
    std::swap(last, m_count);
    return last - m_count;
}

template <TableLayoutLike Layout>
size_t table<Layout>::unordered_remove_if_helper(Predicate<table<Layout>> auto&& pred)
{
    size_t l = 0zu;
    size_t r = back();
    while (true)
    {
        while (true)
        {
            if (l > r) return l;
            if (pred(*this, l)) break;
            ++l;
        }
        while (true)
        {
            if (l == r) return l;
            if (!pred(*this, r)) break;
            if constexpr (is_handled)
                m_handles.invalidate_handle(r);
            --r;
        }
        template for (constexpr size_t I : std::views::iota(0zu, size))
        {
            constexpr meta_info v = view_members[I];
            auto& view = views.[:v:];
            view[l] = std::move(view[r]);
        }
        if constexpr (is_handled)
        {
            m_handles.invalidate_handle(l);
            m_handles.handle_data_indices[l] = m_handles.handle_data_indices[r];
            m_handles.refresh_handle(l);
        }
        ++l;
        --r;
    }
}

template <TableLayoutLike Layout>
size_t table<Layout>::unordered_remove_if(Predicate<table<Layout>> auto&& pred)
{
    size_t last = unordered_remove_if_helper(std::move(pred));
    template for (constexpr size_t I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        auto& view = views.[:v:];
        std::destroy(view.cbegin() + last, view.cend());
    }
    std::swap(last, m_count);
    return last - m_count;
}

template <TableLayoutLike Layout>
size_t table<Layout>::pop_back()
{
    size_t b = back();
    template for (constexpr size_t I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        auto& view = views.[:v:];
        std::destroy_at(&view[b]);
    }
    if constexpr (is_handled)
        m_handles.invalidate_handle(b);
    return --m_count;
}

template <TableLayoutLike Layout>
void table<Layout>::apply_permutation(const table<Layout>& from, const std::vector<size_t>& indices)
{
    m_count = from.m_count;
    template for (constexpr size_t I : std::views::iota(0zu, size))
    {
        constexpr meta_info v = view_members[I];
        auto& view = views.[:v:];
        const auto& from_view = from.views.[:v:];
        for (size_t i = 0zu; i < m_count; ++i)
            std::construct_at(&view[i], std::move(from_view[indices[i]]));
    }
    if constexpr (is_handled)
    {
        for (size_t i = 0zu; i < m_count; ++i)
        {
            m_handles.handle_data_indices[i] = from.m_handles.handle_data_indices[indices[i]];
            m_handles.refresh_handle(i);
        }
    }
}

template <TableLayoutLike Layout>
void table<Layout>::sort(Compare<table<Layout>> auto&& comp)
{
    std::vector<size_t> indices(m_count);
    std::iota(indices.begin(), indices.end(), 0zu);
    std::sort(indices.begin(), indices.end(), [this, &comp](const size_t a, const size_t b) { return comp(*this, a, b); });

    table t(m_count);
    t.m_handles.handle_datas = std::move(m_handles.handle_datas);
    t.m_handles.free_handle_data_index = m_handles.free_handle_data_index;
    t.apply_permutation(*this, indices);
    *this = std::move(t);
}

template <TableLayoutLike Layout>
void table<Layout>::stable_sort(Compare<table<Layout>> auto&& comp)
{
    std::vector<size_t> indices(m_count);
    std::iota(indices.begin(), indices.end(), 0zu);
    std::stable_sort(indices.begin(), indices.end(), [this, &comp](const size_t a, const size_t b) { return comp(*this, a, b); });

    table t(m_count);
    t.m_handles.handle_datas = std::move(m_handles.handle_datas);
    t.m_handles.free_handle_data_index = m_handles.free_handle_data_index;
    t.apply_permutation(*this, indices);
    *this = std::move(t);
}

template <TableLayoutLike Layout>
consteval detail::prop_info table<Layout>::get_prop(meta_info prop, size_t index)
{
    for (size_t i = 0zu; i < size; ++i)
    {
        meta_info view_type = template_arguments_of(type_of(view_members[i]))[0];
        if (is_descendent_of(layout_props[i], prop))
            if (index-- == 0zu)
               return detail::prop_info{view_type, i, 0zu};
        if (!is_table_layout_like(view_type))
            continue;
        auto info = detail::get_nested_prop(prop, view_type, index);
        if (info)
        {
            info.view_index = i;
            return info;
        }
    }
    return detail::prop_info{};
}

template <TableLayoutLike Layout>
consteval detail::prop_info table<Layout>::get_prop_or_throw(meta_info prop, size_t index)
{
    auto prop_info = get_prop(prop, index);
    if (!prop_info) throw std::meta::exception("VQL ERROR: Requested property not found in table", prop);
    return prop_info;
}

template <TableLayoutLike Layout>
template <Property P, size_t Ith>
auto table<Layout>::view() noexcept
{
    static constexpr auto [underlying_type, I, Offset] = get_prop_or_throw(^^P, Ith);
    static constexpr meta_info v = view_members[I];
    using p_view = [:substitute(^^[:type_of(v):]::property_view, { underlying_type, std::meta::reflect_constant(Offset) }):];
    return p_view(views.[:v:]);
}

template <TableLayoutLike Layout>
template <Property P, size_t Ith>
const auto table<Layout>::view() const noexcept
{
    static constexpr auto [underlying_type, I, Offset] = get_prop_or_throw(^^P, Ith);
    static constexpr meta_info v = view_members[I];
    using p_view = [:substitute(^^[:type_of(v):]::property_view, { underlying_type, std::meta::reflect_constant(Offset) }):];
    return p_view(views.[:v:]);
}

template <TableLayoutLike Layout>
consteval bool table<Layout>::matches(std::initializer_list<meta_info> queries)
{
    return matches(meta_infos(queries));
}

template <TableLayoutLike Layout>
consteval bool table<Layout>::matches(meta_infos queries)
{
    if (queries.size() > 0zu && queries[0] == ^^null_type) return false;
    for (meta_info q : queries)
    {
        meta_info underlying = template_arguments_of(q)[0];
        size_t n = std::meta::extract<size_t>(template_arguments_of(q)[1]);
        if (is_label(underlying))
        {
            bool should_find = n > 0zu;
            bool found = false;
            for (auto label : layout_labels)
            {
                if (is_descendent_of(label, underlying))
                {
                    found = true;
                    break;
                }
            }
            if (found != should_find) return false;
        }
        else if (is_property(underlying))
            if ((n == 0zu && get_prop(underlying)) || !get_prop(underlying, n - 1zu)) return false;
    }
    return true;
}

template <TableLayoutLike Layout>
template <typename System>
decltype(auto) table<Layout>::apply(auto&&... args)
{
    static_assert(matches(get_system_queries(^^System)), "VQL ERROR: Trying to apply system to table which does not match its specs");
    return System{}(*this, args...);
}

template <TableLayoutLike Layout>
template <typename System>
decltype(auto) table<Layout>::apply(auto&&... args) const
{
    static_assert(matches(get_system_queries(^^System)), "VQL ERROR: Trying to apply system to table which does not match its specs");
    return System{}(*this, args...);
}

template <TableLayoutLike Layout>
decltype(auto) table<Layout>::apply(auto&& system, auto&&... args)
{
    static_assert(matches(get_system_queries(std::meta::dealias(^^std::decay_t<decltype(system)>))), "VQL ERROR: Trying to apply system to table which does not match its specs");
    return system(*this, args...);
}

template <TableLayoutLike Layout>
decltype(auto) table<Layout>::apply(auto&& system, auto&&... args) const
{
    static_assert(matches(get_system_queries(std::meta::dealias(^^std::decay_t<decltype(system)>))), "VQL ERROR: Trying to apply system to table which does not match its specs");
    return system(*this, args...);
}

template <TableLayoutLike Layout>
table_handle<Layout>::table_handle(vql::table<Layout>& t) noexcept : m_table(t) {}

template <TableLayoutLike Layout>
bool table_handle<Layout>::valid() const noexcept
{
    const auto& handle_datas = m_table.m_handles.handle_datas;
    return m_data_index < handle_datas.size() ? m_generation == handle_datas[m_data_index].generation : false;
};

template <TableLayoutLike Layout>
size_t table_handle<Layout>::index() const noexcept
{
    const auto& handle_datas = m_table.m_handles.handle_datas;
    return valid() ? handle_datas[m_data_index].row_index : null_value;
};

template <TableLayoutLike Layout>
table_handle<Layout> table<Layout>::get_handle(size_t i) requires (table<Layout>::is_handled)
{
    assert(i < m_count);
    table_handle<Layout> ret(*this);
    ret.m_data_index = m_handles.handle_data_indices[i];
    if (ret.m_data_index != null_value32)
    {
        ret.m_generation = m_handles.handle_datas[ret.m_data_index].generation;
        return ret;
    }
    ret.m_data_index = m_handles.get_free_handle_data_index();
    detail::handle_data& hd = m_handles.handle_datas[ret.m_data_index];
    hd.row_index = i;
    m_handles.handle_data_indices[i] = ret.m_data_index;
    ret.m_generation = hd.generation;
    return ret;
}
}
