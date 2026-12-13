#include "vql/table.h"
#include "vql/debug.h"

#include "suite_helpers.h"

namespace props
{
    DERIVE_PROP(pos3, PROP_ROOT(vec3));
    DERIVE_PROP(vel3, PROP_ROOT(vec3));
    
    DERIVE_PROP(damage, PROP_ROOT(float));
        DERIVE_PROP(magical_damage,  damage);
        DERIVE_PROP(physical_damage, damage);
    DERIVE_PROP(health, PROP_ROOT(float));
    DERIVE_PROP(dummy, PROP_ROOT(float));
    
    DERIVE_PROP(resistance, PROP_ROOT(float));
        DERIVE_PROP(aura,  resistance);
        DERIVE_PROP(armor, resistance);
}

namespace labels
{
    DEFINE_LABEL(navigation);
    DEFINE_LABEL(npc);
    DEFINE_LABEL(dummy);
}

struct [[=vql::pluralise]] [[=labels::navigation()]] physics_data
{
    [[=props::pos3()]]
    vec3 position;

    [[=props::vel3()]]
    vec3 vel;
};

struct damage_types
{
    [[=props::magical_damage()]]
    [[=vql::rename("magic_dmgs")]]
    float magic;
    
    [[=props::physical_damage()]]
    [[=vql::rename("physical_dmgs")]]
    float physical;

    friend bool operator==(const damage_types& a, const damage_types& b) noexcept
    {
        return a.magic == b.magic && a.physical == b.physical;
    }
};

namespace vtl
{
template<>
struct suite_helper<damage_types>
{
    inline static std::string to_string(const damage_types& v)
    {
        return std::format("({}, {})", v.magic, v.physical);
    }

    inline static bool equals(const damage_types& a, const damage_types& b)
    {
        return a == b;
    }
};
}

namespace props
{
    DERIVE_PROP(damages, PROP_ROOT(damage_types));
}

struct [[=vql::pluralise]] [[=labels::npc()]] enemy
{
    [[=props::health()]]
    float hp;

    [[=props::aura()]]
    float aura;

    [[=props::armor()]]
    float armor;

    [[=props::damages()]]
    damage_types dmg;

    [[=vql::flatten]]
    physics_data phys;
};

namespace systems
{
SYSTEM
push_back_once_default
{
    decltype(auto) PROCESS(vql::Table auto& t)
    {
        return t.push_back();
    }
};

SYSTEM
get_count
{
    decltype(auto) PROCESS(const vql::Table auto& t)
    {
        return t.count();
    }
};

SYSTEM [[=vql::needs<props::health>]]
heal
{
    decltype(auto) PROCESS(vql::Table auto& t, float by = 10zu)
    {
        auto hps = vql::view<props::health>(t);
        for (float& hp : hps)
            hp += by;
    }
};

SYSTEM [[=vql::needs<props::vel3>]]
accelerate
{
    decltype(auto) PROCESS(vql::Table auto& t, float factor)
    {
        auto vels = vql::view<props::vel3>(t);
        for (vec3& v : vels)
            v.x += factor;
    }
};

SYSTEM [[=vql::needs<labels::navigation>]]
move
{
    decltype(auto) PROCESS(vql::Table auto& t)
    {
        auto positions = vql::view<props::pos3>(t);
        auto vels = vql::view<props::vel3>(t);
        auto p = positions.begin();
        auto v = vels.cbegin();
        for (; p != positions.end(); ++p, ++v)
            *p = *p + *v;
    }
};

SYSTEM [[=vql::needs<props::damage>, =vql::needs<props::damage>]]
calculate_damage
{
    decltype(auto) PROCESS(vql::Table auto& t)
    {
        auto dmg1 = vql::view<props::damage, 0zu>(t);
        auto dmg2 = vql::view<props::damage, 1zu>(t);
        auto d1 = dmg1.cbegin();
        auto d2 = dmg2.cbegin();
        
        float s = 0zu;
        for (; d1 != dmg1.cend(); ++d1, ++d2)
            s += *d1 + *d2;
        return s;
    }
};
}

struct query_table_tests : vtl::suite
{
    VTL_TESTS_BEGIN(query_table_tests);
    VTL_TEST(query_simple_root_property);
    VTL_TEST(query_flattened_root_property);
    VTL_TEST(query_complex_root_property);
    VTL_TEST(query_nested_property);
    VTL_TEST(front_and_back);
    VTL_TEST(simple_systems);
    VTL_TESTS_END();

    void query_simple_root_property()
    {
        vql::table<enemy> enemies(50zu, enemy{});
        {
            auto aura_v = enemies.view<props::aura>();
            VTL_EQUALS(&aura_v.begin(), &enemies.views.auras.begin());
            VTL_EQUALS(&aura_v.cbegin(), &enemies.views.auras.cbegin());
            VTL_EQUALS(&aura_v.rbegin(), &enemies.views.auras.rbegin());
            VTL_EQUALS(&aura_v.crbegin(), &enemies.views.auras.crbegin());
            VTL_EQUALS(&aura_v.end(), &enemies.views.auras.end());
            VTL_EQUALS(&aura_v.cend(), &enemies.views.auras.cend());
            VTL_EQUALS(&aura_v.rend(), &enemies.views.auras.rend());
            VTL_EQUALS(&aura_v.crend(), &enemies.views.auras.crend());

            for (auto it = aura_v.begin(); it != aura_v.end(); ++it)
                VTL_EQUALS(*it, 0.f);
            for (auto it = aura_v.cbegin(); it != aura_v.cend(); ++it)
                VTL_EQUALS(*it, 0.f);
            for (auto it = aura_v.rbegin(); it != aura_v.rend(); ++it)
                VTL_EQUALS(*it, 0.f);
            for (auto it = aura_v.crbegin(); it != aura_v.crend(); ++it)
                VTL_EQUALS(*it, 0.f);
            for (float f : enemies.views.auras)
                VTL_EQUALS(f, 0.f);

            for (float& a : aura_v)
                a = 3.f;
            for (auto it = aura_v.begin(); it != aura_v.end(); ++it)
                VTL_EQUALS(*it, 3.f);
            for (auto it = aura_v.cbegin(); it != aura_v.cend(); ++it)
                VTL_EQUALS(*it, 3.f);
            for (auto it = aura_v.rbegin(); it != aura_v.rend(); ++it)
                VTL_EQUALS(*it, 3.f);
            for (auto it = aura_v.crbegin(); it != aura_v.crend(); ++it)
                VTL_EQUALS(*it, 3.f);
            for (float f : enemies.views.auras)
                VTL_EQUALS(f, 3.f);
        }
        {
            auto armor_v = enemies.view<props::armor>();
            VTL_EQUALS(&armor_v.begin(), &enemies.views.armors.begin());
            VTL_EQUALS(&armor_v.cbegin(), &enemies.views.armors.cbegin());
            VTL_EQUALS(&armor_v.rbegin(), &enemies.views.armors.rbegin());
            VTL_EQUALS(&armor_v.crbegin(), &enemies.views.armors.crbegin());
            VTL_EQUALS(&armor_v.end(), &enemies.views.armors.end());
            VTL_EQUALS(&armor_v.cend(), &enemies.views.armors.cend());
            VTL_EQUALS(&armor_v.rend(), &enemies.views.armors.rend());
            VTL_EQUALS(&armor_v.crend(), &enemies.views.armors.crend());

            for (auto it = armor_v.begin(); it != armor_v.end(); ++it)
                VTL_EQUALS(*it, 0.f);
            for (auto it = armor_v.cbegin(); it != armor_v.cend(); ++it)
                VTL_EQUALS(*it, 0.f);
            for (auto it = armor_v.rbegin(); it != armor_v.rend(); ++it)
                VTL_EQUALS(*it, 0.f);
            for (auto it = armor_v.crbegin(); it != armor_v.crend(); ++it)
                VTL_EQUALS(*it, 0.f);
            for (float f : enemies.views.armors)
                VTL_EQUALS(f, 0.f);

            for (float& a : armor_v)
                a = 3.f;
            for (auto it = armor_v.begin(); it != armor_v.end(); ++it)
                VTL_EQUALS(*it, 3.f);
            for (auto it = armor_v.cbegin(); it != armor_v.cend(); ++it)
                VTL_EQUALS(*it, 3.f);
            for (auto it = armor_v.rbegin(); it != armor_v.rend(); ++it)
                VTL_EQUALS(*it, 3.f);
            for (auto it = armor_v.crbegin(); it != armor_v.crend(); ++it)
                VTL_EQUALS(*it, 3.f);
            for (float f : enemies.views.armors)
                VTL_EQUALS(f, 3.f);
        }
        {
            auto aura_v = enemies.view<props::aura>();
            auto armor_v = enemies.view<props::armor>();
            VTL_ASSERT(&aura_v.begin()   != &armor_v.begin());
            VTL_ASSERT(&aura_v.cbegin()  != &armor_v.cbegin());
            VTL_ASSERT(&aura_v.rbegin()  != &armor_v.rbegin());
            VTL_ASSERT(&aura_v.crbegin() != &armor_v.crbegin());
            VTL_ASSERT(&aura_v.end()     != &armor_v.end());
            VTL_ASSERT(&aura_v.cend()    != &armor_v.cend());
            VTL_ASSERT(&aura_v.rend()    != &armor_v.rend());
            VTL_ASSERT(&aura_v.crend()   != &armor_v.crend());

            auto res_v = enemies.view<props::resistance>();
            VTL_EQUALS(&aura_v.begin(),   &res_v.begin());
            VTL_EQUALS(&aura_v.cbegin(),  &res_v.cbegin());
            VTL_EQUALS(&aura_v.rbegin(),  &res_v.rbegin());
            VTL_EQUALS(&aura_v.crbegin(), &res_v.crbegin());
            VTL_EQUALS(&aura_v.end(),     &res_v.end());
            VTL_EQUALS(&aura_v.cend(),    &res_v.cend());
            VTL_EQUALS(&aura_v.rend(),    &res_v.rend());
            VTL_EQUALS(&aura_v.crend(),   &res_v.crend());
        }
    }

    void query_flattened_root_property()
    {
        vql::table<enemy> enemies(50zu, enemy{});
        {
            auto pos_v = enemies.view<props::pos3>();
            VTL_EQUALS(&pos_v.begin(), &enemies.views.positions.begin());
            VTL_EQUALS(&pos_v.cbegin(), &enemies.views.positions.cbegin());
            VTL_EQUALS(&pos_v.rbegin(), &enemies.views.positions.rbegin());
            VTL_EQUALS(&pos_v.crbegin(), &enemies.views.positions.crbegin());
            VTL_EQUALS(&pos_v.end(), &enemies.views.positions.end());
            VTL_EQUALS(&pos_v.cend(), &enemies.views.positions.cend());
            VTL_EQUALS(&pos_v.rend(), &enemies.views.positions.rend());
            VTL_EQUALS(&pos_v.crend(), &enemies.views.positions.crend());

            for (auto it = pos_v.begin(); it != pos_v.end(); ++it)
                VTL_EQUALS(*it, vec3{});
            for (auto it = pos_v.cbegin(); it != pos_v.cend(); ++it)
                VTL_EQUALS(*it, vec3{});
            for (auto it = pos_v.rbegin(); it != pos_v.rend(); ++it)
                VTL_EQUALS(*it, vec3{});
            for (auto it = pos_v.crbegin(); it != pos_v.crend(); ++it)
                VTL_EQUALS(*it, vec3{});
            for (vec3 f : enemies.views.positions)
                VTL_EQUALS(f, vec3{});

            vec3 _3{3.f, 3.f, 3.f};
            for (vec3& v : pos_v)
                v = _3;
            for (auto it = pos_v.begin(); it != pos_v.end(); ++it)
                VTL_EQUALS(*it, _3);
            for (auto it = pos_v.cbegin(); it != pos_v.cend(); ++it)
                VTL_EQUALS(*it, _3);
            for (auto it = pos_v.rbegin(); it != pos_v.rend(); ++it)
                VTL_EQUALS(*it, _3);
            for (auto it = pos_v.crbegin(); it != pos_v.crend(); ++it)
                VTL_EQUALS(*it, _3);
            for (vec3 f : enemies.views.positions)
                VTL_EQUALS(f, _3);
        }
        {
            auto vel_v = enemies.view<props::vel3>();
            VTL_EQUALS(&vel_v.begin(), &enemies.views.vels.begin());
            VTL_EQUALS(&vel_v.cbegin(), &enemies.views.vels.cbegin());
            VTL_EQUALS(&vel_v.rbegin(), &enemies.views.vels.rbegin());
            VTL_EQUALS(&vel_v.crbegin(), &enemies.views.vels.crbegin());
            VTL_EQUALS(&vel_v.end(), &enemies.views.vels.end());
            VTL_EQUALS(&vel_v.cend(), &enemies.views.vels.cend());
            VTL_EQUALS(&vel_v.rend(), &enemies.views.vels.rend());
            VTL_EQUALS(&vel_v.crend(), &enemies.views.vels.crend());

            for (auto it = vel_v.begin(); it != vel_v.end(); ++it)
                VTL_EQUALS(*it, vec3{});
            for (auto it = vel_v.cbegin(); it != vel_v.cend(); ++it)
                VTL_EQUALS(*it, vec3{});
            for (auto it = vel_v.rbegin(); it != vel_v.rend(); ++it)
                VTL_EQUALS(*it, vec3{});
            for (auto it = vel_v.crbegin(); it != vel_v.crend(); ++it)
                VTL_EQUALS(*it, vec3{});
            for (vec3 f : enemies.views.vels)
                VTL_EQUALS(f, vec3{});

            vec3 _3{3.f, 3.f, 3.f};
            for (vec3& v : vel_v)
                v = _3;
            for (auto it = vel_v.begin(); it != vel_v.end(); ++it)
                VTL_EQUALS(*it, _3);
            for (auto it = vel_v.cbegin(); it != vel_v.cend(); ++it)
                VTL_EQUALS(*it, _3);
            for (auto it = vel_v.rbegin(); it != vel_v.rend(); ++it)
                VTL_EQUALS(*it, _3);
            for (auto it = vel_v.crbegin(); it != vel_v.crend(); ++it)
                VTL_EQUALS(*it, _3);
            for (vec3 f : enemies.views.vels)
                VTL_EQUALS(f, _3);
        }
        {
            auto pos_v = enemies.view<props::pos3>();
            auto vel_v = enemies.view<props::vel3>();
            VTL_ASSERT(&pos_v.begin()   != &vel_v.begin());
            VTL_ASSERT(&pos_v.cbegin()  != &vel_v.cbegin());
            VTL_ASSERT(&pos_v.rbegin()  != &vel_v.rbegin());
            VTL_ASSERT(&pos_v.crbegin() != &vel_v.crbegin());
            VTL_ASSERT(&pos_v.end()     != &vel_v.end());
            VTL_ASSERT(&pos_v.cend()    != &vel_v.cend());
            VTL_ASSERT(&pos_v.rend()    != &vel_v.rend());
            VTL_ASSERT(&pos_v.crend()   != &vel_v.crend());
        }
    }

    void query_complex_root_property()
    {
        vql::table<enemy> enemies(50zu, enemy{});
        {
            auto dmgs_v = enemies.view<props::damages>();
            VTL_EQUALS(&dmgs_v.begin(), &enemies.views.dmgs.begin());
            VTL_EQUALS(&dmgs_v.cbegin(), &enemies.views.dmgs.cbegin());
            VTL_EQUALS(&dmgs_v.rbegin(), &enemies.views.dmgs.rbegin());
            VTL_EQUALS(&dmgs_v.crbegin(), &enemies.views.dmgs.crbegin());
            VTL_EQUALS(&dmgs_v.end(), &enemies.views.dmgs.end());
            VTL_EQUALS(&dmgs_v.cend(), &enemies.views.dmgs.cend());
            VTL_EQUALS(&dmgs_v.rend(), &enemies.views.dmgs.rend());
            VTL_EQUALS(&dmgs_v.crend(), &enemies.views.dmgs.crend());

            for (auto it = dmgs_v.begin(); it != dmgs_v.end(); ++it)
                VTL_EQUALS(*it, damage_types{});
            for (auto it = dmgs_v.cbegin(); it != dmgs_v.cend(); ++it)
                VTL_EQUALS(*it, damage_types{});
            for (auto it = dmgs_v.rbegin(); it != dmgs_v.rend(); ++it)
                VTL_EQUALS(*it, damage_types{});
            for (auto it = dmgs_v.crbegin(); it != dmgs_v.crend(); ++it)
                VTL_EQUALS(*it, damage_types{});
            for (const damage_types& f : enemies.views.dmgs)
                VTL_EQUALS(f, damage_types{});

            damage_types _3{3.f, 3.f};
            for (damage_types& dmg : dmgs_v)
                dmg = _3;
            for (auto it = dmgs_v.begin(); it != dmgs_v.end(); ++it)
                VTL_EQUALS(*it, _3);
            for (auto it = dmgs_v.cbegin(); it != dmgs_v.cend(); ++it)
                VTL_EQUALS(*it, _3);
            for (auto it = dmgs_v.rbegin(); it != dmgs_v.rend(); ++it)
                VTL_EQUALS(*it, _3);
            for (auto it = dmgs_v.crbegin(); it != dmgs_v.crend(); ++it)
                VTL_EQUALS(*it, _3);
            for (const damage_types& f : enemies.views.dmgs)
                VTL_EQUALS(f, _3);
        }
    }

    void query_nested_property()
    {
        vql::table<enemy> enemies(50zu, enemy{});
        {
            auto magic_v = enemies.view<props::magical_damage>();
            VTL_EQUALS(&magic_v.begin(), &enemies.views.dmgs[0].magic);
            VTL_EQUALS(&magic_v.cbegin(), const_cast<const float*>(&enemies.views.dmgs[0].magic));
            VTL_EQUALS(&magic_v.rbegin(), &enemies.views.dmgs[49].magic);
            VTL_EQUALS(&magic_v.crbegin(), const_cast<const float*>(&enemies.views.dmgs[49].magic));
            VTL_EQUALS(&magic_v.end(), &enemies.views.dmgs[49].magic + 2);
            VTL_EQUALS(&magic_v.cend(), const_cast<const float*>(&enemies.views.dmgs[49].magic + 2));
            VTL_EQUALS(&magic_v.rend(), &enemies.views.dmgs[0].magic - 2);
            VTL_EQUALS(&magic_v.crend(), const_cast<const float*>(&enemies.views.dmgs[0].magic - 2));

            for (auto it = magic_v.begin(); it != magic_v.end(); ++it)
                VTL_EQUALS(*it, 0.f);
            for (auto it = magic_v.cbegin(); it != magic_v.cend(); ++it)
                VTL_EQUALS(*it, 0.f);
            for (auto it = magic_v.rbegin(); it != magic_v.rend(); ++it)
                VTL_EQUALS(*it, 0.f);
            for (auto it = magic_v.crbegin(); it != magic_v.crend(); ++it)
                VTL_EQUALS(*it, 0.f);
            for (const damage_types& dt : enemies.views.dmgs)
                VTL_EQUALS(dt.magic, 0.f);

            for (float& a : magic_v)
                a = 3.f;
            for (auto it = magic_v.begin(); it != magic_v.end(); ++it)
                VTL_EQUALS(*it, 3.f);
            for (auto it = magic_v.cbegin(); it != magic_v.cend(); ++it)
                VTL_EQUALS(*it, 3.f);
            for (auto it = magic_v.rbegin(); it != magic_v.rend(); ++it)
                VTL_EQUALS(*it, 3.f);
            for (auto it = magic_v.crbegin(); it != magic_v.crend(); ++it)
                VTL_EQUALS(*it, 3.f);
            for (const damage_types& dt : enemies.views.dmgs)
                VTL_EQUALS(dt.magic, 3.f);
        }
        {
            auto phys_v = enemies.view<props::physical_damage>();
            VTL_EQUALS(&phys_v.begin(), &enemies.views.dmgs[0].physical);
            VTL_EQUALS(&phys_v.cbegin(), const_cast<const float*>(&enemies.views.dmgs[0].physical));
            VTL_EQUALS(&phys_v.rbegin(), &enemies.views.dmgs[49].physical);
            VTL_EQUALS(&phys_v.crbegin(), const_cast<const float*>(&enemies.views.dmgs[49].physical));
            VTL_EQUALS(&phys_v.end(), &enemies.views.dmgs[49].physical + 2);
            VTL_EQUALS(&phys_v.cend(), const_cast<const float*>(&enemies.views.dmgs[49].physical + 2));
            VTL_EQUALS(&phys_v.rend(), &enemies.views.dmgs[0].physical - 2);
            VTL_EQUALS(&phys_v.crend(), const_cast<const float*>(&enemies.views.dmgs[0].physical - 2));

            for (auto it = phys_v.begin(); it != phys_v.end(); ++it)
                VTL_EQUALS(*it, 0.f);
            for (auto it = phys_v.cbegin(); it != phys_v.cend(); ++it)
                VTL_EQUALS(*it, 0.f);
            for (auto it = phys_v.rbegin(); it != phys_v.rend(); ++it)
                VTL_EQUALS(*it, 0.f);
            for (auto it = phys_v.crbegin(); it != phys_v.crend(); ++it)
                VTL_EQUALS(*it, 0.f);
            for (const damage_types& dt : enemies.views.dmgs)
                VTL_EQUALS(dt.physical, 0.f);

            for (float& a : phys_v)
                a = 3.f;
            for (auto it = phys_v.begin(); it != phys_v.end(); ++it)
                VTL_EQUALS(*it, 3.f);
            for (auto it = phys_v.cbegin(); it != phys_v.cend(); ++it)
                VTL_EQUALS(*it, 3.f);
            for (auto it = phys_v.rbegin(); it != phys_v.rend(); ++it)
                VTL_EQUALS(*it, 3.f);
            for (auto it = phys_v.crbegin(); it != phys_v.crend(); ++it)
                VTL_EQUALS(*it, 3.f);
            for (const damage_types& dt : enemies.views.dmgs)
                VTL_EQUALS(dt.physical, 3.f);
        }
        {
            auto magic_v = enemies.view<props::magical_damage>();
            auto phys_v = enemies.view<props::physical_damage>();
            VTL_ASSERT(&magic_v.begin()   != &phys_v.begin());
            VTL_ASSERT(&magic_v.cbegin()  != &phys_v.cbegin());
            VTL_ASSERT(&magic_v.rbegin()  != &phys_v.rbegin());
            VTL_ASSERT(&magic_v.crbegin() != &phys_v.crbegin());
            VTL_ASSERT(&magic_v.end()     != &phys_v.end());
            VTL_ASSERT(&magic_v.cend()    != &phys_v.cend());
            VTL_ASSERT(&magic_v.rend()    != &phys_v.rend());
            VTL_ASSERT(&magic_v.crend()   != &phys_v.crend());

            auto dmg_v = enemies.view<props::damage>();
            VTL_EQUALS(&magic_v.begin(),   &dmg_v.begin());
            VTL_EQUALS(&magic_v.cbegin(),  &dmg_v.cbegin());
            VTL_EQUALS(&magic_v.rbegin(),  &dmg_v.rbegin());
            VTL_EQUALS(&magic_v.crbegin(), &dmg_v.crbegin());
            VTL_EQUALS(&magic_v.end(),     &dmg_v.end());
            VTL_EQUALS(&magic_v.cend(),    &dmg_v.cend());
            VTL_EQUALS(&magic_v.rend(),    &dmg_v.rend());
            VTL_EQUALS(&magic_v.crend(),   &dmg_v.crend());
        }
    }

    void front_and_back()
    {
        vql::table<enemy> enemies(10zu, enemy{});
        for (size_t i = 0zu; i < enemies.count(); ++i)
        {
            VTL_EQUALS(enemies.view<props::health>().front(i), i);
            VTL_EQUALS(enemies.view<props::health>().back(i), enemies.count() - i - 1zu);
        }
        for (size_t i = enemies.count(); i < enemies.count() + 5zu; ++i)
        {
            VTL_EQUALS(enemies.view<props::health>().front(i), enemies.count() - 1zu);
            VTL_EQUALS(enemies.view<props::health>().back(i), 0zu);
        }
    }

    void simple_systems()
    {
        vql::table<enemy> enemies(50zu);
        VTL_EQUALS(enemies.apply<systems::push_back_once_default>(), 0zu);
        VTL_EQUALS(enemies.apply(systems::push_back_once_default{}), 1zu);
        VTL_EQUALS(enemies.apply([](vql::table<enemy>& t) { return t.push_back(); }), 2zu);
        VTL_EQUALS(vql::apply(systems::push_back_once_default{}, enemies), 3zu);

        VTL_EQUALS(enemies.count(), 4zu);
        VTL_EQUALS(enemies.capacity(), 50zu);
        for (float hp : enemies.views.hps)
            VTL_EQUALS(hp, 0.f);

        VTL_EQUALS(enemies.apply<systems::get_count>(), 4zu);
        VTL_EQUALS(enemies.apply(systems::get_count{}), 4zu);
        VTL_EQUALS(enemies.apply([](const vql::table<enemy>& t) { return t.count(); }), 4zu);
        VTL_EQUALS(vql::apply<systems::get_count>(enemies), 4zu);

        enemies.apply<systems::heal>();
        enemies.apply(systems::heal{}, 20.f);
        enemies.apply([](vql::table<enemy>& t, float by) {
            auto hps = vql::view<props::health>(t);
            for (float& hp : hps)
                hp += by;
        }, 30.f);
        vql::apply<systems::heal>(enemies, 40.f);
        vql::apply(systems::heal{}, enemies, 50.f);
        for (float hp : enemies.views.hps)
            VTL_EQUALS(hp, 150.f);

        vql::apply(systems::accelerate{}, enemies, 2.f);
        for (const vec3& v : enemies.views.vels)
        {
            VTL_EQUALS(v.x, 2.f);
            VTL_EQUALS(v.y, 0.f);
            VTL_EQUALS(v.z, 0.f);
        }
        vql::apply<systems::move>(enemies);
        for (const vec3& p : enemies.views.positions)
        {
            VTL_EQUALS(p.x, 2.f);
            VTL_EQUALS(p.y, 0.f);
            VTL_EQUALS(p.z, 0.f);
        }

        for (auto& d : enemies.views.dmgs)
        {
            d.magic = 4.f;
            d.physical = 12.f;
        }
        VTL_EQUALS(enemies.apply<systems::calculate_damage>(), 64.f);
    }
};

VTL_REGISTER_SUITE(query_table_tests);

namespace compile_time
{
static_assert(!vql::table<enemy>::matches({^^vql::needs_t<props::dummy>}));
static_assert(!vql::table<enemy>::matches({^^vql::needs_t<props::dummy, 0zu>}));
static_assert(!vql::table<enemy>::matches({^^vql::needs_t<labels::dummy>}));
static_assert(vql::table<enemy>::matches({^^vql::needs_t<labels::dummy, 0zu>}));

static_assert(vql::table<enemy>::matches({^^vql::needs_t<props::aura>}));
static_assert(!vql::table<enemy>::matches({^^vql::needs_t<props::aura, 2zu>}));

static_assert(vql::table<enemy>::matches({^^vql::needs_t<props::resistance>}));
static_assert(vql::table<enemy>::matches({^^vql::needs_t<props::resistance, 2zu>}));
static_assert(!vql::table<enemy>::matches({^^vql::needs_t<props::resistance, 3zu>}));

static_assert(vql::table<enemy>::matches({^^vql::needs_t<props::resistance>, ^^vql::needs_t<props::health>, ^^vql::needs_t<labels::npc>}));
static_assert(vql::table<enemy>::matches({^^vql::needs_t<props::magical_damage>, ^^vql::needs_t<props::damage>, ^^vql::needs_t<labels::navigation>}));
static_assert(vql::table<enemy>::matches({^^vql::needs_t<props::physical_damage>, ^^vql::needs_t<props::armor>, ^^vql::needs_t<labels::npc>, ^^vql::needs_t<labels::navigation>}));
}
