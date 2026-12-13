#include "vql/table_group.h"
#include "vql/debug.h"

#include "suite_helpers.h"

namespace props
{
    DERIVE_PROP(health, PROP_ROOT(size_t));
    DERIVE_PROP(damage, PROP_ROOT(size_t));
}

namespace labels
{
    DEFINE_LABEL(invulnerable);
}

struct [[=labels::invulnerable()]] building
{
    uint8_t levels;
};

struct [[=vql::pluralise]] [[=vql::ignore_nested_labels]] house
{
    [[=vql::flatten]]
    building base;

    [[=props::health()]]
    size_t hp;
};

struct [[=vql::pluralise]] person
{
    [[=props::health()]]
    uint16_t hp;

    [[=props::damage()]]
    uint16_t dmg;
};

struct map_elements
{
    [[=labels::invulnerable()]]
    vql::table<person> allies;
    vql::table<person> enemies;

    vql::table<building> city;
    vql::table<house> houses;
};

namespace systems
{
SYSTEM [[=vql::rejects<labels::invulnerable>, =vql::needs<props::health>]]
take_damage
{
    void PROCESS(vql::Table auto& table, size_t how_much)
    {
        auto hps = vql::view<props::health>(table);
        for (auto& hp : hps)
            hp -= how_much;
    }
};

SYSTEM [[=vql::needs<props::damage>]]
raise_damage
{
    void PROCESS(vql::Table auto& table)
    {
        auto dmgs = vql::view<props::damage>(table);
        for (auto& d : dmgs)
            d += 4;
    }
};
}

struct table_group_tests : vtl::suite
{
    VTL_TESTS_BEGIN(table_group_tests);
    VTL_TEST(apply);
    VTL_TESTS_END();

    void apply()
    {
        vql::table_group<map_elements> map_elements{};
        vql::apply([](vql::Table auto& table){
            table.append(30zu);
        }, map_elements);
        auto& tables = map_elements.tables;
        VTL_EQUALS(tables.allies.count(), 30zu);
        VTL_EQUALS(tables.enemies.count(), 30zu);
        VTL_EQUALS(tables.city.count(), 30zu);
        VTL_EQUALS(tables.houses.count(), 30zu);

        map_elements.apply<systems::take_damage>(20zu);
        for (uint16_t hp : tables.allies.views.hps)
            VTL_EQUALS(hp, (uint16_t)0);
        for (uint16_t hp : tables.enemies.views.hps)
            VTL_ASSERT(hp > 0);
        map_elements.apply(systems::raise_damage{});
        for (uint16_t d : tables.allies.views.dmgs)
            VTL_ASSERT(d > (uint16_t)0);
        for (uint16_t d : tables.enemies.views.dmgs)
            VTL_ASSERT(d > (uint16_t)0);
    }
};

VTL_REGISTER_SUITE(table_group_tests);
