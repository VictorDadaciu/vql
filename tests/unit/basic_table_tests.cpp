#include "vql/table.h"
#include "vql/debug.h"

#include "suite_helpers.h"

#include <algorithm>
#include <numeric>
#include <string>

DERIVE_PROP(stat, PROP_ROOT(int));

struct [[=vql::pluralise]] object_metadata
{
    char name;

    [[=vql::rename("metadata_ids")]]
    size_t id;
};

struct [[=vql::pluralise]] character
{
    [[=vql::flatten]] object_metadata metadata;
    [[=stat()]] int hp;
    float dmg;
    nontrivial nt;
};

struct basic_table_tests : vtl::suite
{
    VTL_TESTS_BEGIN(basic_table_tests);
    VTL_TEST(initial_capacity_constructor);
    VTL_TEST(fill_constructor);
    VTL_TEST(copy_constructor);
    VTL_TEST(move_constructor);
    VTL_TEST(copy_operator);
    VTL_TEST(move_operator);
    VTL_TEST(push_back);
    VTL_TEST(append);
    VTL_TEST(resize);
    VTL_TEST(clear);
    VTL_TEST(reserve);
    VTL_TEST(shrink_to_fit);
    VTL_TESTS_END();

    void set_up() override
    {
        nontrivial::reset();
    }

    void tear_down() override
    {
        nontrivial::reset();
    }

    void initial_capacity_constructor()
    {
        // default
        {
            vql::table<character> chs;
            auto& vs = chs.views;
            VTL_EQUALS(chs.count(), 0zu);
            VTL_EQUALS(chs.capacity(), 1zu);
            VTL_EQUALS(vs.names.count(), 0zu);
            VTL_EQUALS(vs.names.capacity(), 1zu);
            VTL_EQUALS(vs.names.begin(), vs.names.end());
            VTL_EQUALS(vs.dmgs.count(), 0zu);
            VTL_EQUALS(vs.dmgs.capacity(), 1zu);
            VTL_EQUALS(vs.dmgs.begin(), vs.dmgs.end());

            VTL_EQUALS(nontrivial::constructed, 0zu);
            VTL_EQUALS(nontrivial::copy_constructed, 0zu);
            VTL_EQUALS(nontrivial::move_constructed, 0zu);
        }
        // non-zero value
        {
            vql::table<character> chs(50zu);
            auto& vs = chs.views;
            VTL_EQUALS(chs.count(), 0zu);
            VTL_EQUALS(chs.capacity(), 50zu);
            VTL_EQUALS(vs.names.count(), 0zu);
            VTL_EQUALS(vs.names.capacity(), 50zu);
            VTL_EQUALS(vs.names.begin(), vs.names.end());
            VTL_EQUALS(vs.dmgs.count(), 0zu);
            VTL_EQUALS(vs.dmgs.capacity(), 50zu);
            VTL_EQUALS(vs.dmgs.begin(), vs.dmgs.end());

            VTL_EQUALS(nontrivial::constructed, 0zu);
            VTL_EQUALS(nontrivial::copy_constructed, 0zu);
            VTL_EQUALS(nontrivial::move_constructed, 0zu);
        }
    }

    void fill_constructor()
    {
        character c {
            .metadata {
                .name = 'c',
                .id = 1zu,
            },
            .hp = 100,
            .dmg = 15.5f,
            .nt = nontrivial(10zu)
        };
        {
            vql::table<character> chs(50zu, c);
            auto& vs = chs.views;
            VTL_EQUALS(chs.count(), 50zu);
            VTL_EQUALS(chs.capacity(), 64zu);
            VTL_EQUALS(vs.names.count(), 50zu);
            VTL_EQUALS(vs.names.capacity(), 64zu);
            VTL_EQUALS(vs.names.end() - vs.names.begin(), 50z);
            VTL_EQUALS(vs.dmgs.count(), 50zu);
            VTL_EQUALS(vs.dmgs.capacity(), 64zu);
            VTL_EQUALS(vs.dmgs.end() - vs.dmgs.begin(), 50z);
            
            VTL_EQUALS(nontrivial::constructed, 1zu);
            VTL_EQUALS(nontrivial::copy_constructed, 50zu);
            VTL_EQUALS(nontrivial::move_constructed, 0zu);
            
            for (const auto& name : vs.names)
                VTL_EQUALS(name, 'c');
            for (const auto& dmg : vs.dmgs)
               VTL_EQUALS(dmg, 15.5f);
        }
        VTL_EQUALS(nontrivial::destructed, 50zu);
    }

    void copy_constructor()
    {
        character c {
            .metadata {
                .name = 'c',
                .id = 1zu,
            },
            .hp = 100,
            .dmg = 15.5f,
            .nt = nontrivial(10zu)
        };
        {
            vql::table<character> chs1(50zu, c);
            vql::table<character> chs2(chs1);
            VTL_ASSERT(&chs1.views != &chs2.views);
            VTL_EQUALS(nontrivial::constructed, 1zu);
            VTL_EQUALS(nontrivial::copy_constructed, 100zu);
            VTL_EQUALS(nontrivial::copy_assigned, 0zu);
            VTL_EQUALS(nontrivial::move_constructed, 0zu);
            {
                auto& vs = chs1.views;
                VTL_EQUALS(chs1.count(), 50zu);
                VTL_EQUALS(chs1.capacity(), 64zu);
                VTL_EQUALS(vs.names.count(), 50zu);
                VTL_EQUALS(vs.names.capacity(), 64zu);
                VTL_EQUALS(vs.names.end() - vs.names.begin(), 50z);
                VTL_EQUALS(vs.dmgs.count(), 50zu);
                VTL_EQUALS(vs.dmgs.capacity(), 64zu);
                VTL_EQUALS(vs.dmgs.end() - vs.dmgs.begin(), 50z);
                
                for (const auto& name : vs.names)
                    VTL_EQUALS(name, 'c');
                for (const auto& dmg : vs.dmgs)
                   VTL_EQUALS(dmg, 15.5f);
            }
            {
                auto& vs = chs2.views;
                VTL_EQUALS(chs2.count(), 50zu);
                VTL_EQUALS(chs2.capacity(), 64zu);
                VTL_EQUALS(vs.names.count(), 50zu);
                VTL_EQUALS(vs.names.capacity(), 64zu);
                VTL_EQUALS(vs.names.end() - vs.names.begin(), 50z);
                VTL_EQUALS(vs.dmgs.count(), 50zu);
                VTL_EQUALS(vs.dmgs.capacity(), 64zu);
                VTL_EQUALS(vs.dmgs.end() - vs.dmgs.begin(), 50z);
                
                for (const auto& name : vs.names)
                    VTL_EQUALS(name, 'c');
                for (const auto& dmg : vs.dmgs)
                   VTL_EQUALS(dmg, 15.5f);
            }
        }
        VTL_EQUALS(nontrivial::destructed, 100zu);
    }

    void move_constructor()
    {
        character c {
            .metadata {
                .name = 'c',
                .id = 1zu,
            },
            .hp = 100,
            .dmg = 15.5f,
            .nt = nontrivial(10zu)
        };
        {
            vql::table<character> chs1(50zu, c);
            vql::table<character> chs2(std::move(chs1));
            VTL_EQUALS(nontrivial::constructed, 1zu);
            VTL_EQUALS(nontrivial::copy_constructed, 50zu);
            VTL_EQUALS(nontrivial::copy_assigned, 0zu);
            VTL_EQUALS(nontrivial::move_constructed, 0zu);
            VTL_EQUALS(nontrivial::move_assigned, 0zu);
            {
                auto& vs = chs2.views;
                VTL_EQUALS(chs2.count(), 50zu);
                VTL_EQUALS(chs2.capacity(), 64zu);
                VTL_EQUALS(vs.names.count(), 50zu);
                VTL_EQUALS(vs.names.capacity(), 64zu);
                VTL_EQUALS(vs.names.end() - vs.names.begin(), 50z);
                VTL_EQUALS(vs.dmgs.count(), 50zu);
                VTL_EQUALS(vs.dmgs.capacity(), 64zu);
                VTL_EQUALS(vs.dmgs.end() - vs.dmgs.begin(), 50z);
                
                for (const auto& name : vs.names)
                VTL_EQUALS(name, 'c');
                for (const auto& dmg : vs.dmgs)
                VTL_EQUALS(dmg, 15.5f);
            }
        }
        VTL_EQUALS(nontrivial::destructed, 100zu);
    }

    void copy_operator()
    {
        character c {
            .metadata {
                .name = 'c',
                .id = 1zu,
            },
            .hp = 100,
            .dmg = 15.5f,
            .nt = nontrivial(10zu)
        };
        vql::table<character> chs1(50zu, c);
        vql::table<character> chs2;
        chs2 = chs1;
        VTL_ASSERT(&chs1.views != &chs2.views);
        VTL_EQUALS(nontrivial::constructed, 1zu);
        VTL_EQUALS(nontrivial::copy_constructed, 100zu);
        VTL_EQUALS(nontrivial::copy_assigned, 0zu);
        VTL_EQUALS(nontrivial::move_constructed, 0zu);
        {
            auto& vs = chs1.views;
            VTL_EQUALS(chs1.count(), 50zu);
            VTL_EQUALS(chs1.capacity(), 64zu);
            VTL_EQUALS(vs.names.count(), 50zu);
            VTL_EQUALS(vs.names.capacity(), 64zu);
            VTL_EQUALS(vs.names.end() - vs.names.begin(), 50z);
            VTL_EQUALS(vs.dmgs.count(), 50zu);
            VTL_EQUALS(vs.dmgs.capacity(), 64zu);
            VTL_EQUALS(vs.dmgs.end() - vs.dmgs.begin(), 50z);
            
            for (const auto& name : vs.names)
                VTL_EQUALS(name, 'c');
            for (const auto& dmg : vs.dmgs)
                VTL_EQUALS(dmg, 15.5f);
        }
        {
            auto& vs = chs2.views;
            VTL_EQUALS(chs2.count(), 50zu);
            VTL_EQUALS(chs2.capacity(), 64zu);
            VTL_EQUALS(vs.names.count(), 50zu);
            VTL_EQUALS(vs.names.capacity(), 64zu);
            VTL_EQUALS(vs.names.end() - vs.names.begin(), 50z);
            VTL_EQUALS(vs.dmgs.count(), 50zu);
            VTL_EQUALS(vs.dmgs.capacity(), 64zu);
            VTL_EQUALS(vs.dmgs.end() - vs.dmgs.begin(), 50z);
            
            for (const auto& name : vs.names)
                VTL_EQUALS(name, 'c');
            for (const auto& dmg : vs.dmgs)
                VTL_EQUALS(dmg, 15.5f);
        }
    }
    
    void move_operator()
    {
        character c {
            .metadata {
                .name = 'c',
                .id = 1zu,
            },
            .hp = 100,
            .dmg = 15.5f,
            .nt = nontrivial(10zu)
        };
        {
            vql::table<character> chs1(50zu, c);
            vql::table<character> chs2;
            chs2 = std::move(chs1);
            VTL_EQUALS(nontrivial::constructed, 1zu);
            VTL_EQUALS(nontrivial::copy_constructed, 50zu);
            VTL_EQUALS(nontrivial::copy_assigned, 0zu);
            VTL_EQUALS(nontrivial::move_constructed, 0zu);
            VTL_EQUALS(nontrivial::move_assigned, 0zu);
            {
                auto& vs = chs2.views;
                VTL_EQUALS(chs2.count(), 50zu);
                VTL_EQUALS(chs2.capacity(), 64zu);
                VTL_EQUALS(vs.names.count(), 50zu);
                VTL_EQUALS(vs.names.capacity(), 64zu);
                VTL_EQUALS(vs.names.end() - vs.names.begin(), 50z);
                VTL_EQUALS(vs.dmgs.count(), 50zu);
                VTL_EQUALS(vs.dmgs.capacity(), 64zu);
                VTL_EQUALS(vs.dmgs.end() - vs.dmgs.begin(), 50z);
                
                for (const auto& name : vs.names)
                    VTL_EQUALS(name, 'c');
                for (const auto& dmg : vs.dmgs)
                   VTL_EQUALS(dmg, 15.5f);
            }
        }
        VTL_EQUALS(nontrivial::destructed, 100zu);
    }
    
    void push_back()
    {
        {
            vql::table<character> chs;
            const auto& vs = chs.views;
            {
                for (size_t n = chs.count(), i = 0zu; i < 10zu; ++i)
                {
                    VTL_EQUALS(chs.push_back(), n);
                    VTL_EQUALS(vs.names[n], '\0');
                    VTL_EQUALS(vs.hps[n], 0);
                    
                    ++n;
                    VTL_EQUALS(chs.count(), n);
                    VTL_EQUALS(chs.capacity(), vql::next_power_of_2(n));
                    VTL_EQUALS(vs.names.count(), n);
                    VTL_EQUALS(vs.names.capacity(), vql::next_power_of_2(n));
                    VTL_EQUALS(vs.dmgs.count(), n);
                    VTL_EQUALS(vs.dmgs.capacity(), vql::next_power_of_2(n));
                }
                VTL_EQUALS(nontrivial::constructed, 10zu);
                VTL_EQUALS(nontrivial::copy_constructed, 0zu);
                VTL_EQUALS(nontrivial::copy_assigned, 0zu);
                VTL_EQUALS(nontrivial::move_constructed, 15zu);
                VTL_EQUALS(nontrivial::move_assigned, 0zu);
            }
            VTL_EQUALS(nontrivial::destructed, 0zu);
            {
                for (size_t n = chs.count(), i = 0zu; i < 10zu; ++i)
                {
                    character c {
                        .metadata {
                            .name = 'c',
                            .id = n,
                        },
                        .hp = 100,
                        .dmg = 15.5f,
                        .nt = nontrivial(10zu)
                    };
                    
                    VTL_EQUALS(chs.push_back(c), n);
                    VTL_EQUALS(vs.metadata_ids[n], n);
                    VTL_EQUALS(vs.hps[n], 100);
                    
                    ++n;
                    VTL_EQUALS(chs.count(), n);
                    VTL_EQUALS(chs.capacity(), vql::next_power_of_2(n));
                    VTL_EQUALS(vs.names.count(), n);
                    VTL_EQUALS(vs.names.capacity(), vql::next_power_of_2(n));
                    VTL_EQUALS(vs.dmgs.count(), n);
                    VTL_EQUALS(vs.dmgs.capacity(), vql::next_power_of_2(n));
                }
                VTL_EQUALS(nontrivial::constructed, 20zu);
                VTL_EQUALS(nontrivial::copy_constructed, 10zu);
                VTL_EQUALS(nontrivial::copy_assigned, 0zu);
                VTL_EQUALS(nontrivial::move_constructed, 31zu);
                VTL_EQUALS(nontrivial::move_assigned, 0zu);
            }
            VTL_EQUALS(nontrivial::destructed, 10zu);
            {
                for (size_t n = chs.count(), i = 0zu; i < 10zu; ++i)
                {
                    character c {
                        .metadata {
                            .name = 'c',
                            .id = n,
                        },
                        .hp = 100,
                        .dmg = 15.5f,
                        .nt = nontrivial(10zu)
                    };
                    
                    VTL_EQUALS(chs.push_back(std::move(c)), n);
                    VTL_EQUALS(vs.metadata_ids[n], n);
                    VTL_EQUALS(vs.hps[n], 100);
                    
                    ++n;
                    VTL_EQUALS(chs.count(), n);
                    VTL_EQUALS(chs.capacity(), vql::next_power_of_2(n));
                    VTL_EQUALS(vs.names.count(), n);
                    VTL_EQUALS(vs.names.capacity(), vql::next_power_of_2(n));
                    VTL_EQUALS(vs.dmgs.count(), n);
                    VTL_EQUALS(vs.dmgs.capacity(), vql::next_power_of_2(n));
                }
                VTL_EQUALS(nontrivial::constructed, 30zu);
                VTL_EQUALS(nontrivial::copy_constructed, 10zu);
                VTL_EQUALS(nontrivial::copy_assigned, 0zu);
                VTL_EQUALS(nontrivial::move_constructed, 41zu);
                VTL_EQUALS(nontrivial::move_assigned, 0zu);
            }
            VTL_EQUALS(nontrivial::destructed, 20zu);
        }
        VTL_EQUALS(nontrivial::destructed, 50zu);
    }

    void append()
    {
        {
            vql::table<character> chs;
            auto& vs = chs.views;
            {
                VTL_EQUALS(chs.append(10zu), 0zu);
                VTL_EQUALS(chs.count(), 10zu);
                VTL_EQUALS(chs.capacity(), 16zu);
                VTL_EQUALS(vs.names.count(), 10zu);
                VTL_EQUALS(vs.names.capacity(), 16zu);
                VTL_EQUALS(vs.dmgs.count(), 10zu);
                VTL_EQUALS(vs.dmgs.capacity(), 16zu);

                for (const auto& name : vs.names)
                    VTL_EQUALS(name, '\0');
                for (const auto& hp : vs.hps)
                    VTL_EQUALS(hp, 0);

                VTL_EQUALS(nontrivial::constructed, 10zu);
                VTL_EQUALS(nontrivial::copy_constructed, 0zu);
                VTL_EQUALS(nontrivial::copy_assigned, 0zu);
                VTL_EQUALS(nontrivial::move_constructed, 0zu);
                VTL_EQUALS(nontrivial::move_assigned, 0zu);
            }
            VTL_EQUALS(nontrivial::destructed, 0zu);
            {
                character c {
                    .metadata {
                        .name = 'c',
                        .id = 5zu,
                    },
                    .hp = 100,
                    .dmg = 15.5f,
                    .nt = nontrivial(10zu)
                };
                VTL_EQUALS(chs.append(10zu, c), 10zu);
                VTL_EQUALS(chs.count(), 20zu);
                VTL_EQUALS(chs.capacity(), 32zu);
                VTL_EQUALS(vs.names.count(), 20zu);
                VTL_EQUALS(vs.names.capacity(), 32zu);
                VTL_EQUALS(vs.dmgs.count(), 20zu);
                VTL_EQUALS(vs.dmgs.capacity(), 32zu);

                for (auto it = vs.names.cbegin() + 10zu; it != vs.names.cend(); ++it)
                    VTL_EQUALS(*it, 'c');
                for (auto it = vs.hps.cbegin() + 10zu; it != vs.hps.cend(); ++it)
                    VTL_EQUALS(*it, 100);

                VTL_EQUALS(nontrivial::constructed, 11zu);
                VTL_EQUALS(nontrivial::copy_constructed, 10zu);
                VTL_EQUALS(nontrivial::copy_assigned, 0zu);
                VTL_EQUALS(nontrivial::move_constructed, 10zu);
                VTL_EQUALS(nontrivial::move_assigned, 0zu);
            }
            VTL_EQUALS(nontrivial::destructed, 1zu);
            {
                character c {
                    .metadata {
                        .name = 'd',
                        .id = 5zu,
                    },
                    .hp = 95,
                    .dmg = 15.5f,
                    .nt = nontrivial(10zu)
                };
                vql::table<character> temp(10zu, c);
                VTL_EQUALS(chs.append(temp), 20zu);
                VTL_EQUALS(chs.count(), 30zu);
                VTL_EQUALS(chs.capacity(), 32zu);
                VTL_EQUALS(vs.names.count(), 30zu);
                VTL_EQUALS(vs.names.capacity(), 32zu);
                VTL_EQUALS(vs.dmgs.count(), 30zu);
                VTL_EQUALS(vs.dmgs.capacity(), 32zu);

                for (auto it = vs.names.cbegin() + 20zu; it != vs.names.cend(); ++it)
                    VTL_EQUALS(*it, 'd');
                for (auto it = vs.hps.cbegin() + 20zu; it != vs.hps.cend(); ++it)
                    VTL_EQUALS(*it, 95);

                VTL_EQUALS(nontrivial::constructed, 12zu);
                VTL_EQUALS(nontrivial::copy_constructed, 30zu);
                VTL_EQUALS(nontrivial::copy_assigned, 0zu);
                VTL_EQUALS(nontrivial::move_constructed, 10zu);
                VTL_EQUALS(nontrivial::move_assigned, 0zu);
            }
            VTL_EQUALS(nontrivial::destructed, 12zu);
            {
                character c {
                    .metadata {
                        .name = 'e',
                        .id = 5zu,
                    },
                    .hp = 90,
                    .dmg = 15.5f,
                    .nt = nontrivial(10zu)
                };
                vql::table<character> temp(10zu, c);
                VTL_EQUALS(chs.append(std::move(temp)), 30zu);
                VTL_EQUALS(chs.count(), 40zu);
                VTL_EQUALS(chs.capacity(), 64zu);
                VTL_EQUALS(vs.names.count(), 40zu);
                VTL_EQUALS(vs.names.capacity(), 64zu);
                VTL_EQUALS(vs.dmgs.count(), 40zu);
                VTL_EQUALS(vs.dmgs.capacity(), 64zu);

                for (auto it = vs.names.cbegin() + 30zu; it != vs.names.cend(); ++it)
                    VTL_EQUALS(*it, 'e');
                for (auto it = vs.hps.cbegin() + 30zu; it != vs.hps.cend(); ++it)
                    VTL_EQUALS(*it, 90);

                VTL_EQUALS(nontrivial::constructed, 13zu);
                VTL_EQUALS(nontrivial::copy_constructed, 40zu);
                VTL_EQUALS(nontrivial::copy_assigned, 0zu);
                VTL_EQUALS(nontrivial::move_constructed, 50zu);
                VTL_EQUALS(nontrivial::move_assigned, 0zu);
            }
            VTL_EQUALS(nontrivial::destructed, 23zu);
        }
        VTL_EQUALS(nontrivial::destructed, 63zu);
    }
    
    void resize()
    {
        {
            vql::table<character> chs(10zu, character{});
            auto& vs = chs.views;

            chs.resize(10zu);
            VTL_EQUALS(chs.count(), 10zu);
            VTL_EQUALS(chs.capacity(), 16zu);
            for (const auto& name : vs.names)
                VTL_EQUALS(name, '\0');
            for (const auto& hp : vs.hps)
                VTL_EQUALS(hp, 0);
            VTL_EQUALS(nontrivial::constructed, 1zu);
            VTL_EQUALS(nontrivial::copy_constructed, 10zu);
            VTL_EQUALS(nontrivial::copy_assigned, 0zu);
            VTL_EQUALS(nontrivial::move_constructed, 0zu);
            VTL_EQUALS(nontrivial::move_assigned, 0zu);
            VTL_EQUALS(nontrivial::destructed, 1zu);

            chs.resize(5zu);
            VTL_EQUALS(chs.count(), 5zu);
            VTL_EQUALS(chs.capacity(), 16zu);
            for (const auto& name : vs.names)
                VTL_EQUALS(name, '\0');
            for (const auto& hp : vs.hps)
                VTL_EQUALS(hp, 0);
            VTL_EQUALS(nontrivial::constructed, 1zu);
            VTL_EQUALS(nontrivial::copy_constructed, 10zu);
            VTL_EQUALS(nontrivial::copy_assigned, 0zu);
            VTL_EQUALS(nontrivial::move_constructed, 0zu);
            VTL_EQUALS(nontrivial::move_assigned, 0zu);
            VTL_EQUALS(nontrivial::destructed, 6zu);

            chs.resize(15zu);
            VTL_EQUALS(chs.count(), 15zu);
            VTL_EQUALS(chs.capacity(), 16zu);
            for (const auto& name : vs.names)
                VTL_EQUALS(name, '\0');
            for (const auto& hp : vs.hps)
                VTL_EQUALS(hp, 0);
            VTL_EQUALS(nontrivial::constructed, 11zu);
            VTL_EQUALS(nontrivial::copy_constructed, 10zu);
            VTL_EQUALS(nontrivial::copy_assigned, 0zu);
            VTL_EQUALS(nontrivial::move_constructed, 0zu);
            VTL_EQUALS(nontrivial::move_assigned, 0zu);
            VTL_EQUALS(nontrivial::destructed, 6zu);
        }
        {
            vql::table<character> chs(10zu, character{});
            auto& vs = chs.views;

            chs.resize(10zu);
            VTL_EQUALS(chs.count(), 10zu);
            VTL_EQUALS(chs.capacity(), 16zu);
            for (const auto& name : vs.names)
                VTL_EQUALS(name, '\0');
            for (const auto& hp : vs.hps)
                VTL_EQUALS(hp, 0);
            VTL_EQUALS(nontrivial::constructed, 12zu);
            VTL_EQUALS(nontrivial::copy_constructed, 20zu);
            VTL_EQUALS(nontrivial::copy_assigned, 0zu);
            VTL_EQUALS(nontrivial::move_constructed, 0zu);
            VTL_EQUALS(nontrivial::move_assigned, 0zu);
            VTL_EQUALS(nontrivial::destructed, 22zu);

            character c {
                .metadata {
                    .name = 'c',
                    .id = 5zu,
                },
                .hp = 100,
                .dmg = 15.5f,
                .nt = nontrivial(10zu)
            };
            chs.resize(5zu, c);
            VTL_EQUALS(chs.count(), 5zu);
            VTL_EQUALS(chs.capacity(), 16zu);
            for (const auto& name : vs.names)
                VTL_EQUALS(name, '\0');
            for (const auto& hp : vs.hps)
                VTL_EQUALS(hp, 0);
            VTL_EQUALS(nontrivial::constructed, 13zu);
            VTL_EQUALS(nontrivial::copy_constructed, 20zu);
            VTL_EQUALS(nontrivial::copy_assigned, 0zu);
            VTL_EQUALS(nontrivial::move_constructed, 0zu);
            VTL_EQUALS(nontrivial::move_assigned, 0zu);
            VTL_EQUALS(nontrivial::destructed, 27zu);

            chs.resize(15zu, c);
            VTL_EQUALS(chs.count(), 15zu);
            VTL_EQUALS(chs.capacity(), 16zu);
            for (auto it = vs.names.cbegin() + 10zu; it != vs.names.cend(); ++it)
                VTL_EQUALS(*it, 'c');
            for (auto it = vs.hps.cbegin() + 10zu; it != vs.hps.cend(); ++it)
                VTL_EQUALS(*it, 100);
            VTL_EQUALS(nontrivial::constructed, 13zu);
            VTL_EQUALS(nontrivial::copy_constructed, 30zu);
            VTL_EQUALS(nontrivial::copy_assigned, 0zu);
            VTL_EQUALS(nontrivial::move_constructed, 0zu);
            VTL_EQUALS(nontrivial::move_assigned, 0zu);
            VTL_EQUALS(nontrivial::destructed, 27zu);
        }
    }
    
    void clear()
    {
        vql::table<character> chs(10zu);
        chs.clear();
        VTL_EQUALS(chs.count(), 0zu);
        VTL_EQUALS(chs.capacity(), 10zu);
        VTL_EQUALS(nontrivial::constructed, 0zu);
        VTL_EQUALS(nontrivial::copy_constructed, 0zu);
        VTL_EQUALS(nontrivial::copy_assigned, 0zu);
        VTL_EQUALS(nontrivial::move_constructed, 0zu);
        VTL_EQUALS(nontrivial::move_assigned, 0zu);
        VTL_EQUALS(nontrivial::destructed, 0zu);

        chs.append(20zu);
        chs.clear();
        VTL_EQUALS(chs.count(), 0zu);
        VTL_EQUALS(chs.capacity(), 32zu);
        VTL_EQUALS(nontrivial::constructed, 20zu);
        VTL_EQUALS(nontrivial::copy_constructed, 0zu);
        VTL_EQUALS(nontrivial::copy_assigned, 0zu);
        VTL_EQUALS(nontrivial::move_constructed, 0zu);
        VTL_EQUALS(nontrivial::move_assigned, 0zu);
        VTL_EQUALS(nontrivial::destructed, 20zu);
    }  

    void reserve()
    {
        vql::table<character> chs(10zu);
        chs.clear();
        VTL_EQUALS(chs.count(), 0zu);
        VTL_EQUALS(chs.capacity(), 10zu);
        VTL_EQUALS(nontrivial::constructed, 0zu);
        VTL_EQUALS(nontrivial::copy_constructed, 0zu);
        VTL_EQUALS(nontrivial::copy_assigned, 0zu);
        VTL_EQUALS(nontrivial::move_constructed, 0zu);
        VTL_EQUALS(nontrivial::move_assigned, 0zu);
        VTL_EQUALS(nontrivial::destructed, 0zu);

        chs.reserve(10zu);
        VTL_EQUALS(chs.count(), 0zu);
        VTL_EQUALS(chs.capacity(), 10zu);
        VTL_EQUALS(nontrivial::constructed, 0zu);
        VTL_EQUALS(nontrivial::copy_constructed, 0zu);
        VTL_EQUALS(nontrivial::copy_assigned, 0zu);
        VTL_EQUALS(nontrivial::move_constructed, 0zu);
        VTL_EQUALS(nontrivial::move_assigned, 0zu);
        VTL_EQUALS(nontrivial::destructed, 0zu);

        chs.reserve(20zu);
        VTL_EQUALS(chs.count(), 0zu);
        VTL_EQUALS(chs.capacity(), 20zu);
        VTL_EQUALS(nontrivial::constructed, 0zu);
        VTL_EQUALS(nontrivial::copy_constructed, 0zu);
        VTL_EQUALS(nontrivial::copy_assigned, 0zu);
        VTL_EQUALS(nontrivial::move_constructed, 0zu);
        VTL_EQUALS(nontrivial::move_assigned, 0zu);
        VTL_EQUALS(nontrivial::destructed, 0zu);

        chs.append(10zu);
        VTL_EQUALS(chs.count(), 10zu);
        VTL_EQUALS(chs.capacity(), 20zu);
        VTL_EQUALS(nontrivial::constructed, 10zu);
        VTL_EQUALS(nontrivial::copy_constructed, 0zu);
        VTL_EQUALS(nontrivial::copy_assigned, 0zu);
        VTL_EQUALS(nontrivial::move_constructed, 0zu);
        VTL_EQUALS(nontrivial::move_assigned, 0zu);
        VTL_EQUALS(nontrivial::destructed, 0zu);

        chs.reserve(30zu);
        VTL_EQUALS(chs.count(), 10zu);
        VTL_EQUALS(chs.capacity(), 30zu);
        VTL_EQUALS(nontrivial::constructed, 10zu);
        VTL_EQUALS(nontrivial::copy_constructed, 0zu);
        VTL_EQUALS(nontrivial::copy_assigned, 0zu);
        VTL_EQUALS(nontrivial::move_constructed, 10zu);
        VTL_EQUALS(nontrivial::move_assigned, 0zu);
        VTL_EQUALS(nontrivial::destructed, 0zu);
    }

    void shrink_to_fit()
    {
        vql::table<character> chs;
        chs.shrink_to_fit();
        VTL_EQUALS(chs.count(), 0zu);
        VTL_EQUALS(chs.capacity(), 1zu);
        VTL_EQUALS(nontrivial::constructed, 0zu);
        VTL_EQUALS(nontrivial::copy_constructed, 0zu);
        VTL_EQUALS(nontrivial::copy_assigned, 0zu);
        VTL_EQUALS(nontrivial::move_constructed, 0zu);
        VTL_EQUALS(nontrivial::move_assigned, 0zu);
        VTL_EQUALS(nontrivial::destructed, 0zu);

        chs.append(10zu);
        chs.shrink_to_fit();
        VTL_EQUALS(chs.count(), 10zu);
        VTL_EQUALS(chs.capacity(), 10zu);
        VTL_EQUALS(nontrivial::constructed, 10zu);
        VTL_EQUALS(nontrivial::copy_constructed, 0zu);
        VTL_EQUALS(nontrivial::copy_assigned, 0zu);
        VTL_EQUALS(nontrivial::move_constructed, 10zu);
        VTL_EQUALS(nontrivial::move_assigned, 0zu);
        VTL_EQUALS(nontrivial::destructed, 0zu);

        chs.append(20zu);
        chs.shrink_to_fit();
        VTL_EQUALS(chs.count(), 30zu);
        VTL_EQUALS(chs.capacity(), 30zu);
        VTL_EQUALS(nontrivial::constructed, 30zu);
        VTL_EQUALS(nontrivial::copy_constructed, 0zu);
        VTL_EQUALS(nontrivial::copy_assigned, 0zu);
        VTL_EQUALS(nontrivial::move_constructed, 50zu);
        VTL_EQUALS(nontrivial::move_assigned, 0zu);
        VTL_EQUALS(nontrivial::destructed, 0zu);
    }
};

VTL_REGISTER_SUITE(basic_table_tests);

namespace compile_time
{
    class empty{};
    class privates{int x;};
    struct publics{int x;};
    struct both{int x; private: int y;};

    static_assert(!vql::TableLayoutLike<int>);
    static_assert(!vql::TableLayoutLike<empty>);
    static_assert(!vql::TableLayoutLike<privates>);
    static_assert(vql::TableLayoutLike<publics>);
    static_assert(vql::TableLayoutLike<both>);
    static_assert(!vql::TableLayoutLike<std::string>);

    static_assert(vql::TableMetadatum<vql::vacuumed>);
    static_assert(vql::TableMetadatum<vql::handled>);

    static_assert(!vql::table_metadata<>::is_vacuumed);
    static_assert(!vql::table_metadata<>::is_handled);
    static_assert(vql::table_metadata<vql::vacuumed>::is_vacuumed);
    static_assert(!vql::table_metadata<vql::vacuumed>::is_handled);
    static_assert(!vql::table_metadata<vql::handled>::is_vacuumed);
    static_assert(vql::table_metadata<vql::handled>::is_handled);
    static_assert(vql::table_metadata<vql::vacuumed, vql::handled>::is_vacuumed);
    static_assert(vql::table_metadata<vql::vacuumed, vql::handled>::is_handled);
    static_assert(!vql::table<both, vql::table_metadata<>>::metadata::is_vacuumed);
    static_assert(!vql::table<both, vql::table_metadata<>>::metadata::is_handled);
}