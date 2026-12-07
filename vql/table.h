#pragma once

#include "iterator.h"
#include "labels.h"
#include "properties.h"
#include "utils.h"

#include <ranges>

namespace vql
{
namespace detail
{
    consteval meta_infos collect_members_for(meta_info);
    consteval meta_infos collect_root_props_for(meta_info);
    consteval std::vector<size_t> collect_offsets_for(meta_info, size_t = 0zu);

    struct prop_info
    {
        meta_info underlying_type;
        size_t view_index;
        size_t offset;

        friend consteval bool operator==(const prop_info& a, const prop_info& b) noexcept
        {
            return a.underlying_type == b.underlying_type && a.view_index == b.view_index && a.offset == b.offset;
        }
    };

    consteval prop_info get_nested_prop(meta_info, meta_info, size_t = 0zu);
}
consteval bool is_table_layout_like(meta_info);

template <class T>
concept TableLayoutLike = is_table_layout_like(^^T);

struct flatten_t {};
static constexpr flatten_t flatten = {};

struct pluralise_t {};
static constexpr pluralise_t pluralise = {};

struct rename
{
    const char* name;
    constexpr rename(auto&& n) : name(std::define_static_string(n)) {}
};

struct handled {};
struct vacuumed {};

template <class T>
concept TableMetadatum = (^^T == ^^handled) || (^^T == ^^vacuumed);

template <TableMetadatum... Specs> requires (is_set({ ^^Specs... }))
struct table_metadata
{
public:
    static constexpr bool is_handled  = is_in_types(^^handled,  { ^^Specs... });
    static constexpr bool is_vacuumed = is_in_types(^^vacuumed, { ^^Specs... });
};

template <class T>
concept TableMetadata = (is_template_of(^^T, ^^table_metadata));

#define _VQL_TRAIT_SUFFIX(_trait_func) \
noexcept((std::meta::is_nothrow_##_trait_func##_type(^^Layout))) \
requires (std::meta::is_##_trait_func##_type(^^Layout))

template <TableLayoutLike Layout, TableMetadata Metadata = table_metadata<>>
class table
{
    static constexpr auto layout_members = std::define_static_array(detail::collect_members_for(^^Layout));
    static constexpr auto layout_props   = std::define_static_array(detail::collect_root_props_for(^^Layout));
    static constexpr auto layout_offsets = std::define_static_array(detail::collect_offsets_for(^^Layout));

public:
    using layout = Layout;
    using metadata = Metadata;

    template <typename T, size_t Index>
    class column_view
    {
        static constexpr size_t s_offset = 16zu + Index * sizeof(column_view);

    public:
        using value_t = T;
        using ref_t = value_t&;
        using ptr_t = value_t*;

        size_t count() const noexcept;
        size_t capacity() const noexcept;

        ref_t operator[](size_t i)
        {
            assert(i < count());
            return m_ptr[i];
        }
        const ref_t operator[](size_t i) const
        {
            assert(i < count());
            return m_ptr[i];
        }

        iterator<T> begin() noexcept { return iterator<T>(m_ptr); }
        const_iterator<T> cbegin() const noexcept { return const_iterator<T>(m_ptr); }
        reverse_iterator<T> rbegin() noexcept { return reverse_iterator<T>(m_ptr + count() - 1); }
        const_reverse_iterator<T> crbegin() const noexcept { return const_reverse_iterator<T>(m_ptr + count() - 1); }

        iterator<T> end() noexcept { return iterator<T>(m_ptr + count()); }
        const_iterator<T> cend() const noexcept { return const_iterator<T>(m_ptr + count()); }
        reverse_iterator<T> rend() noexcept { return reverse_iterator<T>(m_ptr - 1); }
        const_reverse_iterator<T> crend() const noexcept { return const_reverse_iterator<T>(m_ptr - 1); }

    private:
        friend table;

        column_view() : m_ptr() {}
        column_view(const ptr_t) = delete;
        column_view(const column_view&) = delete;
        column_view(column_view&&) = delete;

        column_view& operator=(const column_view&) = delete;
        column_view& operator=(column_view&&) = delete;

        ptr_t m_ptr{};
    };

private:
    void allocate_and_initialize_views();
    void reallocate(size_t);
    constexpr size_t calculate_new_capacity_for(size_t) const noexcept;
    std::pair<size_t, size_t> reallocate_if_needed(size_t);
    void swap_views(table&) noexcept;

    template <size_t I> auto& get_layout_member(Layout&);
    template <size_t I> const auto& get_layout_member(const Layout&);
    template <size_t I> auto&& get_layout_member(Layout&&);

    struct column_views;
    consteval
    {
        meta_infos member_specs;
        template for (constexpr auto I : std::views::iota(0zu, layout_members.size()))
        {
            constexpr meta_info m = layout_members[I];
            constexpr meta_info view_type = substitute(^^column_view, std::vector{type_of(m), std::meta::reflect_constant(I)});
            constexpr meta_info mem_spec = std::meta::data_member_spec(view_type, { .name = std::meta::identifier_of(m) });
            member_specs.push_back(mem_spec);
        }
        define_aggregate(^^column_views, member_specs);
    }
    static constexpr auto view_members = std::define_static_array(nonstatic_data_members_of(^^column_views, std::meta::access_context::current()));
    static constexpr size_t size = view_members.size();
    static consteval detail::prop_info get_prop(meta_info);

public:
    explicit table(size_t=1zu);

    table(size_t, const Layout&) _VQL_TRAIT_SUFFIX(copy_constructible);
    table(const table&) _VQL_TRAIT_SUFFIX(copy_constructible);
    table(table&&);

    table& operator=(const table&) _VQL_TRAIT_SUFFIX(copy_assignable);
    table& operator=(table&&);

    ~table();

    size_t count() const noexcept { return m_count; }
    size_t capacity() const noexcept { return m_capacity; }

    size_t push_back() _VQL_TRAIT_SUFFIX(default_constructible);
    size_t push_back(const Layout&) _VQL_TRAIT_SUFFIX(copy_constructible);
    size_t push_back(Layout&&);

    size_t append(size_t) _VQL_TRAIT_SUFFIX(default_constructible);
    size_t append(size_t, const Layout&) _VQL_TRAIT_SUFFIX(copy_constructible);
    size_t append(const table&) _VQL_TRAIT_SUFFIX(copy_constructible);
    size_t append(table&&);

    void resize(size_t) _VQL_TRAIT_SUFFIX(default_constructible);
    void resize(size_t, const Layout&) _VQL_TRAIT_SUFFIX(copy_constructible);

    void swap(table& other) noexcept;
    friend void swap(table& a, table& b) noexcept { a.swap(b); }

    void clear() noexcept;
    void reserve(size_t);
    void shrink_to_fit();

    template <Property P> auto begin() noexcept;
    template <Property P> auto cbegin() noexcept;
    template <Property P> auto rbegin() noexcept;
    template <Property P> auto crbegin() noexcept;

    template <Property P> auto end() noexcept;
    template <Property P> auto cend() noexcept;
    template <Property P> auto rend() noexcept;
    template <Property P> auto crend() noexcept;

private:
    size_t m_capacity;
    size_t m_count;
public:
    column_views views;
private:
    aligned_bytes m_data;
};
}

#include "detail/table.inl"
