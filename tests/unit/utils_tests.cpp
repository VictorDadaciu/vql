#include "suite_helpers.h"

#include <vql/utils.h>

class utils_tests : public vtl::suite
{
public:
    VTL_TESTS_BEGIN(utils_tests);
    VTL_TEST(alloc_aligned_bytes);
    VTL_TESTS_END();

    void alloc_aligned_bytes()
    {
        for (size_t i = 0zu; i < 100zu; ++i)
        {
            {
                vql::aligned_bytes bytes = vql::allocate_aligned_bytes(64);
                VTL_EQUALS(reinterpret_cast<std::intptr_t>(bytes.get()) % 64, 0l);
            }
            {
                vql::aligned_bytes bytes = vql::allocate_aligned_bytes(65);
                VTL_EQUALS(reinterpret_cast<std::intptr_t>(bytes.get()) % 64, 0l);
            }
        }
    }
};

VTL_REGISTER_SUITE(utils_tests);
