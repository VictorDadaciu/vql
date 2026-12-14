#pragma once

#include "iterator.h"
#include "labels.h"
#include "properties.h"
#include "utils.h"

#include <ranges>

#define VQL_SYSTEM struct

#define VQL_PROCESS static operator()

#ifndef VQL_KEEP_PREFIX
#define SYSTEM  VQL_SYSTEM
#define PROCESS VQL_PROCESS
#endif

namespace vql
{
namespace detail
{
    consteval meta_infos collect_members_for(meta_info);
    consteval meta_infos collect_root_props_for(meta_info);
    consteval meta_infos collect_labels_for(meta_info);
    consteval std::vector<size_t> collect_offsets_for(meta_info, size_t = 0zu);

    struct prop_info
    {
        meta_info underlying_type = ^^null_type;
        size_t view_index = null_value;
        size_t offset = null_value;

        consteval operator bool() { return underlying_type != ^^null_type; }

        friend consteval bool operator==(const prop_info& a, const prop_info& b) noexcept
        {
            return a.underlying_type == b.underlying_type && a.view_index == b.view_index && a.offset == b.offset;
        }
    };

    struct handle_data
    {
        size_t row_index = null_value;
        uint32_t generation = null_value32;
    };

    template <bool Exists>
    struct internal_handle_data;

    template <>
    struct internal_handle_data<false> {};

    template <>
    struct internal_handle_data<true>
    {
        void invalidate_handle(size_t) noexcept;
        void refresh_handle(size_t) noexcept;
        uint32_t get_free_handle_data_index() noexcept;
        void clear(size_t) noexcept;

        std::vector<handle_data> handle_datas{};
        uint32_t* handle_data_indices{};
        uint32_t free_handle_data_index = null_value32;
    };
}

consteval bool is_table_layout_like(meta_info);
consteval meta_infos get_system_queries(meta_info);

template <class T>
concept TableLayoutLike = is_table_layout_like(^^T);

struct flatten_t {};
static constexpr flatten_t flatten = {};

struct pluralise_t {};
static constexpr pluralise_t pluralise = {};

struct ignore_nested_labels_t {};
static constexpr ignore_nested_labels_t ignore_nested_labels = {};

struct rename
{
    const char* name;
    constexpr rename(auto&& n) : name(std::define_static_string(n)) {}
};

struct handled_t {};
static constexpr handled_t handled = {};

#define _VQL_TRAIT_SUFFIX(_trait_func) \
noexcept((std::meta::is_nothrow_##_trait_func##_type(^^Layout))) \
requires (std::meta::is_##_trait_func##_type(^^Layout))

template <TableLayoutLike Layout>
class table;

template <typename T>
concept Table = is_template_of(^^T, ^^table);

template <typename F, typename T>
concept Predicate = Table<T> &&
                    requires(F f, T t, size_t i)
                    {
                        { f(t, i) } -> std::convertible_to<bool>;
                    };

template <typename F, typename T>
concept Compare = Table<T> &&
                requires(F f, T t, size_t a, size_t b)
                {
                    { f(t, a, b) } -> std::convertible_to<bool>;
                };

template <TableLayoutLike Layout>
class table_handle
{
public:
    table_handle(const table_handle&) = default;
    table_handle(table_handle&&) = default;

    table_handle& operator=(const table_handle&) = default;
    table_handle& operator=(table_handle&&) = default;

    ~table_handle() = default;

    friend bool operator<  (const table_handle& a, const table_handle& b) noexcept { return a.m_data_index < b.m_data_index; }
    friend bool operator<= (const table_handle& a, const table_handle& b) noexcept { return a.m_data_index <= b.m_data_index; }
    friend bool operator== (const table_handle& a, const table_handle& b) noexcept { return a.m_data_index == b.m_data_index && a.m_generation == b.m_generation; }
    friend bool operator!= (const table_handle& a, const table_handle& b) noexcept { return a.m_data_index != b.m_data_index || a.m_generation != b.m_generation; }
    friend bool operator>= (const table_handle& a, const table_handle& b) noexcept { return a.m_data_index >= b.m_data_index; }
    friend bool operator>  (const table_handle& a, const table_handle& b) noexcept { return a.m_data_index > b.m_data_index; }
    friend auto operator<=>(const table_handle& a, const table_handle& b) noexcept { return a.m_data_index <=> b.m_data_index; }

    bool valid() const noexcept;
    operator bool() const noexcept { return valid(); };

    size_t index() const noexcept;

    [[nodiscard]]
    Layout get() const noexcept { return m_table[index()]; };

    vql::table<Layout>& table() noexcept { return m_table; }
    const vql::table<Layout>& table() const noexcept { return m_table; }

private:
    friend vql::table<Layout>;

    table_handle(vql::table<Layout>&) noexcept;

    vql::table<Layout>& m_table;
    uint32_t m_data_index = null_value32;
    uint32_t m_generation = null_value32;
};

template <TableLayoutLike Layout>
class table
{
    static constexpr auto layout_members = std::define_static_array(detail::collect_members_for(^^Layout));
    static constexpr auto layout_props   = std::define_static_array(detail::collect_root_props_for(^^Layout));
    static constexpr auto layout_labels  = std::define_static_array(detail::collect_labels_for(^^Layout));
    static constexpr auto layout_offsets = std::define_static_array(detail::collect_offsets_for(^^Layout));

public:
    using layout = Layout;
    static constexpr bool is_handled = annotations_of_with_type(^^Layout, ^^handled_t).size() > 0zu; 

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
        size_t front(size_t = 0zu) const noexcept;
        size_t back(size_t = 0zu) const noexcept;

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

        iterator<value_t> begin() noexcept { return iterator<value_t>(m_ptr); }
        const_iterator<value_t> cbegin() const noexcept { return const_iterator<value_t>(m_ptr); }
        reverse_iterator<value_t> rbegin() noexcept { return reverse_iterator<value_t>(m_ptr + count() - 1); }
        const_reverse_iterator<value_t> crbegin() const noexcept { return const_reverse_iterator<value_t>(m_ptr + count() - 1); }

        iterator<value_t> end() noexcept { return iterator<value_t>(m_ptr + count()); }
        const_iterator<value_t> cend() const noexcept { return const_iterator<value_t>(m_ptr + count()); }
        reverse_iterator<value_t> rend() noexcept { return reverse_iterator<value_t>(m_ptr - 1); }
        const_reverse_iterator<value_t> crend() const noexcept { return const_reverse_iterator<value_t>(m_ptr - 1); }

        template <typename U, size_t Offset>
        class property_view
        {
        public:
            static constexpr size_t Stride = sizeof(value_t);
            using underlying_t = U;
            using u_ref_t = underlying_t&;
            using u_ptr_t = underlying_t*;

            property_view(const property_view&) = default;
            property_view(property_view&&) = default;

            property_view& operator=(const property_view&) = default;
            property_view& operator=(property_view&&) = default;

            size_t count() const noexcept { return m_view.count(); }
            size_t capacity() const noexcept { return m_view.capacity(); }
            size_t front(size_t i = 0zu) const noexcept { return m_view.front(i); }
            size_t back(size_t i = 0zu) const noexcept { return m_view.back(i); }

#define _VQL_IMP_IT_FUNC(it_name, func_name, ...)                                                                                                                   \
it_name<underlying_t, Stride> func_name() __VA_ARGS__ noexcept                                                                                                      \
{                                                                                                                                                                   \
    __VA_ARGS__ underlying_t* address = reinterpret_cast<__VA_ARGS__ underlying_t*>(reinterpret_cast<__VA_ARGS__ std::byte*>(&m_view.func_name()) + Offset);        \
    return it_name<underlying_t, Stride>(address);                                                                                                                  \
}

            _VQL_IMP_IT_FUNC(iterator, begin);
            _VQL_IMP_IT_FUNC(reverse_iterator, rbegin);
            _VQL_IMP_IT_FUNC(const_iterator, cbegin, const);
            _VQL_IMP_IT_FUNC(const_reverse_iterator, crbegin, const);

            _VQL_IMP_IT_FUNC(iterator, end);
            _VQL_IMP_IT_FUNC(reverse_iterator, rend);
            _VQL_IMP_IT_FUNC(const_iterator, cend, const);
            _VQL_IMP_IT_FUNC(const_reverse_iterator, crend, const);

            u_ref_t operator[](size_t i)
            {
                assert(i < count());
                return *(begin() + i);
            }

            const u_ref_t operator[](size_t i) const
            {
                assert(i < count());
                return *(cbegin() + i);
            }

        private:
            friend table;
            friend column_view;

            property_view(column_view& view) : m_view(view) {}

            column_view& m_view;
        };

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

    template <size_t I> auto& get_layout_member(Layout&) const;
    template <size_t I> const auto& get_layout_member(const Layout&) const;

    struct column_views;
    consteval
    {
        meta_infos member_specs;
        template for (constexpr auto I : std::views::iota(0zu, layout_members.size()))
        {
            constexpr meta_info m = layout_members[I];
            constexpr meta_info view_type = substitute(^^column_view, std::vector{type_of(m), std::meta::reflect_constant(I)});
            constexpr meta_info mem_spec = data_member_spec(view_type, { .name = identifier_of(m) });
            member_specs.push_back(mem_spec);
        }
        define_aggregate(^^column_views, member_specs);
    }
    static constexpr auto view_members = std::define_static_array(nonstatic_data_members_of(^^column_views, std::meta::access_context::current()));
    static constexpr size_t size = view_members.size();
    static consteval detail::prop_info get_prop(meta_info, size_t = 0zu);
    static consteval detail::prop_info get_prop_or_throw(meta_info, size_t = 0zu);
    
    size_t unordered_remove_if_helper(Predicate<table> auto&&);
    void apply_permutation(const table&, const std::vector<size_t>&);

public:
    explicit table(size_t=1zu);

    table(size_t, const Layout&) _VQL_TRAIT_SUFFIX(copy_constructible);
    table(const table&) _VQL_TRAIT_SUFFIX(copy_constructible);
    table(table&&);

    table& operator=(const table&) _VQL_TRAIT_SUFFIX(copy_assignable);
    table& operator=(table&&);

    ~table();

    [[nodiscard]]
    Layout operator[](size_t) const _VQL_TRAIT_SUFFIX(copy_assignable);

    size_t count() const noexcept { return m_count; }
    size_t capacity() const noexcept { return m_capacity; }
    size_t front(size_t = 0zu) const noexcept;
    size_t back(size_t = 0zu) const noexcept;

    size_t push_back() _VQL_TRAIT_SUFFIX(default_constructible);
    size_t push_back(const Layout&) _VQL_TRAIT_SUFFIX(copy_constructible);
    size_t push_back(Layout&&);

    size_t pop_back();

    size_t append(size_t) _VQL_TRAIT_SUFFIX(default_constructible);
    size_t append(size_t, const Layout&) _VQL_TRAIT_SUFFIX(copy_constructible);
    size_t append(const table&) _VQL_TRAIT_SUFFIX(copy_constructible);
    size_t append(table&&);

    void resize(size_t) _VQL_TRAIT_SUFFIX(default_constructible);
    void resize(size_t, const Layout&) _VQL_TRAIT_SUFFIX(copy_constructible);

    void swap(table& other) noexcept;
    void swap(size_t, size_t);
    friend void swap(table& a, table& b) noexcept { a.swap(b); }

    void clear() noexcept;
    void reserve(size_t);
    void shrink_to_fit();

    void remove(size_t);
    void unordered_remove(size_t);
    size_t remove_if(Predicate<table> auto&&);
    size_t unordered_remove_if(Predicate<table> auto&&);

    void sort(Compare<table> auto&&);
    void stable_sort(Compare<table> auto&&);

    template <Property P, size_t I = 0zu> auto view() noexcept;
    template <Property P, size_t I = 0zu> const auto view() const noexcept;

    static consteval bool matches(std::initializer_list<meta_info>);
    static consteval bool matches(meta_infos);

    template <typename System> decltype(auto) apply(auto&&...);
    template <typename System> decltype(auto) apply(auto&&...) const;
    decltype(auto) apply(auto&&, auto&&...);
    decltype(auto) apply(auto&&, auto&&...) const;

    [[nodiscard]]
    table_handle<Layout> get_handle(size_t) requires (is_handled);

private:
    friend table_handle<Layout>;

    size_t m_capacity;
    size_t m_count;
public:
    column_views views;
private:
    [[no_unique_address]] detail::internal_handle_data<is_handled> m_handles;
    aligned_bytes m_data;
};

template <Property P, size_t I = 0zu> auto view(vql::Table auto& t) noexcept { return t.template view<P, I>(); }
template <Property P, size_t I = 0zu> const auto view(const vql::Table auto& t) noexcept { return t.template view<P, I>(); }

template <typename System> decltype(auto) apply(Table auto& t, auto&&... args) { return t.template apply<System>(args...); }
template <typename System> decltype(auto) apply(const Table auto& t, auto&&... args) { return t.template apply<System>(args...); }
decltype(auto) apply(auto&& system, Table auto& t, auto&&... args) { return t.template apply(system, args...); }
decltype(auto) apply(auto&& system, const Table auto& t, auto&&... args) { return t.template apply(system, args...); }

template <typename T, size_t N = 1zu> requires (is_property(^^T) || is_label(^^T)) struct needs_t{};
template <typename T, size_t N = 1zu> requires (is_property(^^T) || is_label(^^T)) static constexpr auto needs = needs_t<T, N>();
template <typename T> requires (is_property(^^T) || is_label(^^T)) static constexpr auto rejects = needs_t<T, 0zu>();
}

#include "detail/table.inl"
