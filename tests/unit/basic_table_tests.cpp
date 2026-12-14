#include "vql/table.h"
#include "vql/debug.h"

#include "suite_helpers.h"

#include <algorithm>
#include <numeric>
#include <string>

struct [[=vql::pluralise]] object_metadata
{
    char name;

    [[=vql::rename("metadata_ids")]]
    size_t id;
};

struct [[=vql::pluralise, =vql::handled]]
character
{
    [[=vql::flatten]] object_metadata metadata;
    int hp;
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
    VTL_TEST(subscript_operator);
    VTL_TEST(push_back);
    VTL_TEST(pop_back);
    VTL_TEST(append);
    VTL_TEST(resize);
    VTL_TEST(clear);
    VTL_TEST(reserve);
    VTL_TEST(shrink_to_fit);
    VTL_TEST(front_and_back);
    VTL_TEST(remove);
    VTL_TEST(unordered_remove);
    VTL_TEST(remove_if);
    VTL_TEST(unordered_remove_if);
    VTL_TEST(sort);
    VTL_TEST(stable_sort);
    VTL_TEST(handles);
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
            .nt = 10zu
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
            
            for (auto name : vs.names)
                VTL_EQUALS(name, 'c');
            for (auto dmg : vs.dmgs)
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
            .nt = 10zu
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
                
                for (auto name : vs.names)
                    VTL_EQUALS(name, 'c');
                for (auto dmg : vs.dmgs)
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
                
                for (auto name : vs.names)
                    VTL_EQUALS(name, 'c');
                for (auto dmg : vs.dmgs)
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
            .nt = 10zu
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
                
                for (auto name : vs.names)
                VTL_EQUALS(name, 'c');
                for (auto dmg : vs.dmgs)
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
            .nt = 10zu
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
            
            for (auto name : vs.names)
                VTL_EQUALS(name, 'c');
            for (auto dmg : vs.dmgs)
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
            
            for (auto name : vs.names)
                VTL_EQUALS(name, 'c');
            for (auto dmg : vs.dmgs)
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
            .nt = 10zu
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
                
                for (auto name : vs.names)
                    VTL_EQUALS(name, 'c');
                for (auto dmg : vs.dmgs)
                   VTL_EQUALS(dmg, 15.5f);
            }
        }
        VTL_EQUALS(nontrivial::destructed, 100zu);
    }

    void subscript_operator()
    {
        character c {
            .metadata {
                .name = 'c',
                .id = 1zu,
            },
            .hp = 100,
            .dmg = 15.5f,
            .nt = 10zu
        };
        vql::table<character> chs(50zu, c);
        for (size_t i = 0zu; i < chs.count(); ++i)
            VTL_EQUALS(chs[i].hp, c.hp);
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
                        .nt = 10zu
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
                        .nt = 10zu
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

                for (auto name : vs.names)
                    VTL_EQUALS(name, '\0');
                for (auto hp : vs.hps)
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
                    .nt = 10zu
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
                    .nt = 10zu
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
                    .nt = 10zu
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
            for (auto name : vs.names)
                VTL_EQUALS(name, '\0');
            for (auto hp : vs.hps)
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
            for (auto name : vs.names)
                VTL_EQUALS(name, '\0');
            for (auto hp : vs.hps)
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
            for (auto name : vs.names)
                VTL_EQUALS(name, '\0');
            for (auto hp : vs.hps)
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
            for (auto name : vs.names)
                VTL_EQUALS(name, '\0');
            for (auto hp : vs.hps)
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
                .nt = 10zu
            };
            chs.resize(5zu, c);
            VTL_EQUALS(chs.count(), 5zu);
            VTL_EQUALS(chs.capacity(), 16zu);
            for (auto name : vs.names)
                VTL_EQUALS(name, '\0');
            for (auto hp : vs.hps)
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

    void front_and_back()
    {
        vql::table<character> chs(10zu, character{});
        for (size_t i = 0zu; i < chs.count(); ++i)
        {
            VTL_EQUALS(chs.front(i), i);
            VTL_EQUALS(chs.back(i), chs.count() - i - 1zu);
            VTL_EQUALS(chs.views.dmgs.front(i), i);
            VTL_EQUALS(chs.views.dmgs.back(i), chs.count() - i - 1zu);
        }
        for (size_t i = chs.count(); i < chs.count() + 5zu; ++i)
        {
            VTL_EQUALS(chs.front(i), chs.count() - 1zu);
            VTL_EQUALS(chs.back(i), 0zu);
            VTL_EQUALS(chs.views.dmgs.front(i), chs.count() - 1zu);
            VTL_EQUALS(chs.views.dmgs.back(i), 0zu);
        }
    }

    void remove()
    {
        vql::table<character> chs(10zu);
        for (size_t i = 0; i < chs.capacity(); ++i)
            chs.push_back({
                .metadata {
                    .name = static_cast<char>(i),
                    .id = i,
                },
                .hp = static_cast<int>(i),
                .dmg = static_cast<float>(i),
                .nt = i
            });

        nontrivial::reset();
        VTL_EQUALS(chs.count(), 10zu);
        chs.remove(3);
        VTL_EQUALS(chs.count(), 9zu);
        for (size_t i = 0zu; i < 3; ++i)
            VTL_EQUALS(chs.views.nts[i].x, i);
        for (size_t i = 3zu; i < chs.count(); ++i)
            VTL_EQUALS(chs.views.nts[i].x, i + 1zu);
        chs.remove(8);
        VTL_EQUALS(chs.count(), 8zu);
        for (size_t i = 0zu; i < 3; ++i)
            VTL_EQUALS(chs.views.nts[i].x, i);
        for (size_t i = 3zu; i < chs.count(); ++i)
            VTL_EQUALS(chs.views.nts[i].x, i + 1zu);

        VTL_EQUALS(nontrivial::constructed, 0zu);
        VTL_EQUALS(nontrivial::copy_constructed, 0zu);
        VTL_EQUALS(nontrivial::copy_assigned, 0zu);
        VTL_EQUALS(nontrivial::move_constructed, 0zu);
        VTL_EQUALS(nontrivial::move_assigned, 6zu);
        VTL_EQUALS(nontrivial::destructed, 2zu);
    }

    void unordered_remove()
    {
        vql::table<character> chs(10zu);
        for (size_t i = 0; i < chs.capacity(); ++i)
            chs.push_back({
                .metadata {
                    .name = static_cast<char>(i),
                    .id = i,
                },
                .hp = static_cast<int>(i),
                .dmg = static_cast<float>(i),
                .nt = i
            });

        nontrivial::reset();
        VTL_EQUALS(chs.count(), 10zu);
        chs.unordered_remove(3);
        VTL_EQUALS(chs.count(), 9zu);
        for (size_t i = 0zu; i < 3; ++i)
            VTL_EQUALS(chs.views.nts[i].x, i);
        VTL_EQUALS(chs.views.nts[3].x, 9zu);
        for (size_t i = 4zu; i < chs.count(); ++i)
            VTL_EQUALS(chs.views.nts[i].x, i);
        chs.remove(8);
        VTL_EQUALS(chs.count(), 8zu);
        for (size_t i = 0zu; i < 3; ++i)
            VTL_EQUALS(chs.views.nts[i].x, i);
        VTL_EQUALS(chs.views.nts[3].x, 9zu);
        for (size_t i = 4zu; i < chs.count(); ++i)
            VTL_EQUALS(chs.views.nts[i].x, i);

        VTL_EQUALS(nontrivial::constructed, 0zu);
        VTL_EQUALS(nontrivial::copy_constructed, 0zu);
        VTL_EQUALS(nontrivial::copy_assigned, 0zu);
        VTL_EQUALS(nontrivial::move_constructed, 0zu);
        VTL_EQUALS(nontrivial::move_assigned, 1zu);
        VTL_EQUALS(nontrivial::destructed, 2zu);
    }

    void remove_if()
    {
        vql::table<character> chs(10zu);
        for (size_t i = 0; i < chs.capacity(); ++i)
            chs.push_back({
                .metadata {
                    .name = static_cast<char>(i),
                    .id = i,
                },
                .hp = static_cast<int>(i),
                .dmg = static_cast<float>(i),
                .nt = i
            });

        nontrivial::reset();
        VTL_EQUALS(chs.remove_if([](const auto& t, size_t i) { return t.views.hps[i] > 100; }), 0zu);
        VTL_EQUALS(chs.remove_if([](const auto& t, size_t i) { return t.views.hps[i] % 2; }), 5zu);
        for (int hp : chs.views.hps)
            VTL_EQUALS(hp % 2, 0);

        VTL_EQUALS(nontrivial::constructed, 0zu);
        VTL_EQUALS(nontrivial::copy_constructed, 0zu);
        VTL_EQUALS(nontrivial::copy_assigned, 0zu);
        VTL_EQUALS(nontrivial::move_constructed, 0zu);
        VTL_EQUALS(nontrivial::move_assigned, 4zu);
        VTL_EQUALS(nontrivial::destructed, 5zu);

        nontrivial::reset();
        VTL_EQUALS(chs.remove_if([](const auto& t, size_t i) { return t.views.hps[i] < 100; }), 5zu);

        VTL_EQUALS(nontrivial::constructed, 0zu);
        VTL_EQUALS(nontrivial::copy_constructed, 0zu);
        VTL_EQUALS(nontrivial::copy_assigned, 0zu);
        VTL_EQUALS(nontrivial::move_constructed, 0zu);
        VTL_EQUALS(nontrivial::move_assigned, 0zu);
        VTL_EQUALS(nontrivial::destructed, 5zu);
    }

    void unordered_remove_if()
    {
        vql::table<character> chs(10zu);
        for (size_t i = 0; i < chs.capacity(); ++i)
            chs.push_back({
                .metadata {
                    .name = static_cast<char>(i),
                    .id = i,
                },
                .hp = static_cast<int>(i),
                .dmg = static_cast<float>(i),
                .nt = i
            });

        nontrivial::reset();
        VTL_EQUALS(chs.unordered_remove_if([](const auto& t, size_t i) { return t.views.hps[i] > 100; }), 0zu);
        VTL_EQUALS(chs.unordered_remove_if([](const auto& t, size_t i) { return t.views.hps[i] % 2; }), 5zu);
        for (int hp : chs.views.hps)
            VTL_EQUALS(hp % 2, 0);

        VTL_EQUALS(nontrivial::constructed, 0zu);
        VTL_EQUALS(nontrivial::copy_constructed, 0zu);
        VTL_EQUALS(nontrivial::copy_assigned, 0zu);
        VTL_EQUALS(nontrivial::move_constructed, 0zu);
        VTL_EQUALS(nontrivial::move_assigned, 2zu);
        VTL_EQUALS(nontrivial::destructed, 5zu);

        nontrivial::reset();
        VTL_EQUALS(chs.unordered_remove_if([](const auto& t, size_t i) { return t.views.hps[i] < 100; }), 5zu);

        VTL_EQUALS(nontrivial::constructed, 0zu);
        VTL_EQUALS(nontrivial::copy_constructed, 0zu);
        VTL_EQUALS(nontrivial::copy_assigned, 0zu);
        VTL_EQUALS(nontrivial::move_constructed, 0zu);
        VTL_EQUALS(nontrivial::move_assigned, 0zu);
        VTL_EQUALS(nontrivial::destructed, 5zu);
    }

    void pop_back()
    {
        vql::table<character> chs(10zu, character{});
        nontrivial::reset();
        VTL_EQUALS(chs.pop_back(), 9zu);
        VTL_EQUALS(chs.pop_back(), 8zu);
        VTL_EQUALS(chs.pop_back(), 7zu);
        VTL_EQUALS(chs.pop_back(), 6zu);
        VTL_EQUALS(chs.pop_back(), 5zu);

        VTL_EQUALS(nontrivial::constructed, 0zu);
        VTL_EQUALS(nontrivial::copy_constructed, 0zu);
        VTL_EQUALS(nontrivial::copy_assigned, 0zu);
        VTL_EQUALS(nontrivial::move_constructed, 0zu);
        VTL_EQUALS(nontrivial::move_assigned, 0zu);
        VTL_EQUALS(nontrivial::destructed, 5zu);
    }

    void sort()
    {
        auto shuffled = generate_random_numbers(100zu);
        vql::table<character> chs(100zu);
        auto& vs = chs.views;
        for (size_t i = 0; i < chs.capacity(); ++i)
            chs.push_back({
                .metadata {
                    .name = static_cast<char>(shuffled[i]),
                    .id = shuffled[i],
                },
                .hp = static_cast<int>(shuffled[i]),
                .dmg = static_cast<float>(shuffled[i]),
                .nt = shuffled[i]
            });
        bool out_of_order = false;
        for (size_t i = 0zu; i < chs.count() - 1zu; ++i)
        {
            if (vs.nts[i].x > vs.nts[i + 1zu].x)
            {
                out_of_order = true;
                break;
            }
        }
        VTL_ASSERT(out_of_order);
        chs.sort([](auto&& t, size_t l, size_t r) { const auto& vs = t.views; return vs.hps[l] < vs.hps[r]; });
        for (size_t i = 0zu; i < chs.count() - 1zu; ++i)
            VTL_ASSERT(vs.nts[i].x < vs.nts[i + 1zu].x);
    }

    void stable_sort()
    {
        auto shuffled = generate_random_numbers(100zu);
        vql::table<character> chs(100zu);
        auto& vs = chs.views;
        for (size_t i = 0; i < chs.capacity(); ++i)
            chs.push_back({
                .metadata {
                    .name = static_cast<char>(shuffled[i]),
                    .id = shuffled[i],
                },
                .hp = static_cast<int>(shuffled[i]),
                .dmg = static_cast<float>(shuffled[i]),
                .nt = shuffled[i]
            });
        bool out_of_order = false;
        for (size_t i = 0zu; i < chs.count() - 1zu; ++i)
        {
            if (vs.nts[i].x > vs.nts[i + 1zu].x)
            {
                out_of_order = true;
                break;
            }
        }
        VTL_ASSERT(out_of_order);
        chs.stable_sort([](auto&& t, size_t l, size_t r) { const auto& vs = t.views; return vs.hps[l] < vs.hps[r]; });
        for (size_t i = 0zu; i < chs.count() - 1zu; ++i)
            VTL_ASSERT(vs.nts[i].x < vs.nts[i + 1zu].x);
    }
    
    void handles()
    {
        {
            vql::table<character> chs(100zu, {});
            chs.views.hps[99zu] = 100;
            auto h = chs.get_handle(99zu);
            VTL_ASSERT(h.valid());
            VTL_EQUALS(h.index(), 99zu);
            VTL_EQUALS(h.get().hp, 100);
            VTL_EQUALS(chs.remove_if([](const auto& t, size_t i) { return i < 98zu; }), 98zu);
            VTL_ASSERT(h.valid());
            VTL_EQUALS(h.index(), 1zu);
            VTL_EQUALS(h.get().hp, 100);
        }
        {
            vql::table<character> chs(100zu, {});
            chs.views.hps[99zu] = 100;
            auto h = chs.get_handle(99zu);
            VTL_EQUALS(chs.unordered_remove_if([](const auto& t, size_t i) { return i < 98zu; }), 98zu);
            VTL_ASSERT(h.valid());
            VTL_EQUALS(h.index(), 0zu);
            VTL_EQUALS(h.get().hp, 100);
        }
        {
            vql::table<character> chs(100zu, {});
            chs.views.hps[99zu] = 100;
            auto h = chs.get_handle(49zu);
            VTL_EQUALS(chs.remove_if([](const auto& t, size_t i) { return i < 50zu; }), 50zu);
            VTL_ASSERT(!h.valid());
        }
        {
            vql::table<character> chs(100zu, {});
            chs.views.hps[99zu] = 100;
            auto h = chs.get_handle(49zu);
            VTL_EQUALS(chs.unordered_remove_if([](const auto& t, size_t i) { return i < 50zu; }), 50zu);
            VTL_ASSERT(!h.valid());
        }
        {
            vql::table<character> chs(100zu, {});
            chs.views.hps[99zu] = 100;
            auto h = chs.get_handle(99zu);
            chs.pop_back();
            VTL_ASSERT(!h.valid());
        }
        {
            vql::table<character> chs(100zu, {});
            chs.views.hps[99zu] = 100;
            auto h = chs.get_handle(99zu);
            chs.resize(50zu);
            VTL_ASSERT(!h.valid());
        }
        {
            vql::table<character> chs(100zu, {});
            chs.views.hps[99zu] = 100;
            auto h = chs.get_handle(99zu);
            chs.clear();
            VTL_ASSERT(!h.valid());
        }
        {
            vql::table<character> chs(100zu, {});
            auto h1 = chs.get_handle(98zu);
            auto h2 = chs.get_handle(99zu);
            chs.swap(98zu, 99zu);
            VTL_EQUALS(h1.index(), 99zu);
            VTL_EQUALS(h2.index(), 98zu);
        }
        {
            vql::table<character> chs(100zu, {});
            auto h = chs.get_handle(49zu);
            VTL_EQUALS(h.index(), 49zu);
            VTL_EQUALS(&h.table(), &chs);
            chs.append(100zu);
            VTL_EQUALS(h.index(), 49zu);
            chs.resize(300zu);
            VTL_EQUALS(h.index(), 49zu);
        }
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
}
