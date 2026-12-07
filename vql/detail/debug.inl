#pragma once

#include <print>

namespace vql::debug
{
namespace detail
{
    inline std::string pretty_type(const std::string& type)
    {
        if (type == "std::__cxx11::basic_string<char>")
            return "std::string";
        else if (type == "long unsigned int")
            return "size_t";
        return type;
    }
}

template <typename T> requires (is_template_of(^^T, ^^table))
void print()
{
    std::println("{}", std::meta::display_string_of(^^T));
    std::println("{}", "{");
    template for (constexpr meta_info m : std::define_static_array(std::meta::nonstatic_data_members_of(^^decltype(T::views), std::meta::access_context::unchecked())))
    {
        std::string pretty_type = detail::pretty_type(std::string(std::meta::display_string_of(std::meta::dealias(^^typename [:type_of(m):]::value_t))));
        std::println("\t{:<15}: [{}]", std::meta::identifier_of(m), pretty_type);
    }
    std::println("{}", "}");
}
}