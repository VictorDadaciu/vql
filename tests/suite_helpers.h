#pragma once

#include <vql/iterator.h>

#include <vtl/suite.h>

#include <algorithm>
#include <iostream>
#include <iterator>
#include <random>
#include <sstream>
#include <vector>

struct nontrivial
{
    inline static size_t constructed = 0zu;
    inline static size_t copy_constructed = 0zu;
    inline static size_t move_constructed = 0zu;
    inline static size_t copy_assigned = 0zu;
    inline static size_t move_assigned = 0zu;
    inline static size_t destructed = 0zu;
    
    inline static void reset()
    {
        constructed = 0zu;
        copy_constructed = 0zu;
        move_constructed = 0zu;
        copy_assigned = 0zu;
        move_assigned = 0zu;
        destructed = 0zu;
    }
    
    nontrivial(size_t other = 0zu) : x(other)
    {
        ++constructed;
    }
    
    nontrivial(const nontrivial& other) : x(other.x)
    {
        ++copy_constructed;
    }
    
    nontrivial(nontrivial&& other) : x(other.x)
    {
        ++move_constructed;
    }
    
    nontrivial& operator=(const nontrivial& other)
    {
        x = other.x;
        ++copy_assigned;
        return *this;
    }
    
    nontrivial& operator=(nontrivial&& other)
    {
        x = other.x;
        ++move_assigned;
        return *this;
    }

    friend bool operator==(const nontrivial& a, const nontrivial& b) noexcept
    {
        return a.x == b.x;
    }
    
    ~nontrivial()
    {
        ++destructed;
    }
    
    size_t x;
};

struct vec3
{
    float x, y, z;

    friend bool operator==(const vec3& a, const vec3& b) noexcept
    {
        return a.x == b.x && a.y == b.y && a.z == b.z;
    }

    friend vec3 operator+(const vec3& a, const vec3& b) noexcept
    {
        return vec3{ a.x + b.x, a.y + b.y, a.z + b.z };
    }
};

static_assert(!std::is_trivially_copy_constructible_v<nontrivial>);
static_assert(!std::is_trivially_move_constructible_v<nontrivial>);

inline std::vector<size_t> generate_random_numbers(size_t n)
{
    std::vector<size_t> ret(n);
    std::iota(ret.begin(), ret.end(), 0zu);
    std::random_device rd;
    std::mt19937 g(rd());
    std::shuffle(ret.begin(), ret.end(), g);
    return ret;
}

namespace vtl
{
template<typename T, size_t Stride>
struct suite_helper<vql::detail::forward_iterator_base<T, Stride>>
{
    using type = vql::detail::forward_iterator_base<T, Stride>;

    inline static std::string to_string(const type& it)
    {
        return std::format("address: {}", reinterpret_cast<std::intptr_t>(&it));
    }

    inline static bool equals(const type& a, const type& b)
    {
        return a == b;
    }
};

template<typename T, size_t Stride>
struct suite_helper<vql::detail::reverse_iterator_base<T, Stride>>
{
    using type = vql::detail::reverse_iterator_base<T, Stride>;

    inline static std::string to_string(const type& it)
    {
        return std::format("address: {}", reinterpret_cast<std::intptr_t>(&it));
    }

    inline static bool equals(const type& a, const type& b)
    {
        return a == b;
    }
};

template<typename T>
struct suite_helper<T*>
{
    inline static std::string to_string(const T* v)
    {
        return std::format("address: {}", reinterpret_cast<std::intptr_t>(v));
    }

    inline static bool equals(const T* a, const T* b)
    {
        return a == b;
    }
};

template<>
struct suite_helper<vec3>
{
    inline static std::string to_string(const vec3& v)
    {
        return std::format("({}, {}, {})", v.x, v.y, v.z);
    }

    inline static bool equals(const vec3& a, const vec3& b)
    {
        return a == b;
    }
};
}
