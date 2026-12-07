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
    
    DERIVE_PROP(resistance, PROP_ROOT(float));
        DERIVE_PROP(aura,  resistance);
        DERIVE_PROP(armor, resistance);
}

struct [[=vql::pluralise]] physics_data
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

struct [[=vql::pluralise]] enemy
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

struct query_table_tests : vtl::suite
{
    VTL_TESTS_BEGIN(query_table_tests);
    VTL_TEST(query_simple_root_property);
    VTL_TEST(query_flattened_root_property);
    VTL_TEST(query_complex_root_property);
    VTL_TEST(query_nested_property);
    VTL_TESTS_END();

    void query_simple_root_property()
    {
        vql::table<enemy> enemies(50zu, enemy{});
        // aura
        {
            {
                vql::iterator<float> it = enemies.begin<props::aura>();
                VTL_EQUALS(&it, &enemies.views.auras.begin());
            }
            {
                vql::const_iterator<float> it = enemies.cbegin<props::aura>();
                VTL_EQUALS(&it, &enemies.views.auras.cbegin());
            }
            {
                vql::reverse_iterator<float> it = enemies.rbegin<props::aura>();
                VTL_EQUALS(&it, &enemies.views.auras.rbegin());
            }
            {
                vql::const_reverse_iterator<float> it = enemies.crbegin<props::aura>();
                VTL_EQUALS(&it, &enemies.views.auras.crbegin());
            }
            {
                vql::iterator<float> it = enemies.end<props::aura>();
                VTL_EQUALS(&it, &enemies.views.auras.end());
            }
            {
                vql::const_iterator<float> it = enemies.cend<props::aura>();
                VTL_EQUALS(&it, &enemies.views.auras.cend());
            }
            {
                vql::reverse_iterator<float> it = enemies.rend<props::aura>();
                VTL_EQUALS(&it, &enemies.views.auras.rend());
            }
            {
                vql::const_reverse_iterator<float> it = enemies.crend<props::aura>();
                VTL_EQUALS(&it, &enemies.views.auras.crend());
            }
            for (auto it = enemies.begin<props::aura>(); it != enemies.end<props::aura>(); ++it)
                VTL_EQUALS(*it, 0.f);
            for (auto it = enemies.cbegin<props::aura>(); it != enemies.cend<props::aura>(); ++it)
                VTL_EQUALS(*it, 0.f);
            for (auto it = enemies.rbegin<props::aura>(); it != enemies.rend<props::aura>(); ++it)
                VTL_EQUALS(*it, 0.f);
            for (auto it = enemies.crbegin<props::aura>(); it != enemies.crend<props::aura>(); ++it)
                VTL_EQUALS(*it, 0.f);
            for (float f : enemies.views.auras)
                VTL_EQUALS(f, 0.f);

            for (auto it = enemies.begin<props::aura>(); it != enemies.end<props::aura>(); ++it)
                *it = 3.f;
            for (auto it = enemies.begin<props::aura>(); it != enemies.end<props::aura>(); ++it)
                VTL_EQUALS(*it, 3.f);
            for (auto it = enemies.cbegin<props::aura>(); it != enemies.cend<props::aura>(); ++it)
                VTL_EQUALS(*it, 3.f);
            for (auto it = enemies.rbegin<props::aura>(); it != enemies.rend<props::aura>(); ++it)
                VTL_EQUALS(*it, 3.f);
            for (auto it = enemies.crbegin<props::aura>(); it != enemies.crend<props::aura>(); ++it)
                VTL_EQUALS(*it, 3.f);
            for (float f : enemies.views.auras)
                VTL_EQUALS(f, 3.f);
        }
        // armor
        {
            {
                vql::iterator<float> it = enemies.begin<props::armor>();
                VTL_EQUALS(&it, &enemies.views.armors.begin());
            }
            {
                vql::const_iterator<float> it = enemies.cbegin<props::armor>();
                VTL_EQUALS(&it, &enemies.views.armors.cbegin());
            }
            {
                vql::reverse_iterator<float> it = enemies.rbegin<props::armor>();
                VTL_EQUALS(&it, &enemies.views.armors.rbegin());
            }
            {
                vql::const_reverse_iterator<float> it = enemies.crbegin<props::armor>();
                VTL_EQUALS(&it, &enemies.views.armors.crbegin());
            }
            {
                vql::iterator<float> it = enemies.end<props::armor>();
                VTL_EQUALS(&it, &enemies.views.armors.end());
            }
            {
                vql::const_iterator<float> it = enemies.cend<props::armor>();
                VTL_EQUALS(&it, &enemies.views.armors.cend());
            }
            {
                vql::reverse_iterator<float> it = enemies.rend<props::armor>();
                VTL_EQUALS(&it, &enemies.views.armors.rend());
            }
            {
                vql::const_reverse_iterator<float> it = enemies.crend<props::armor>();
                VTL_EQUALS(&it, &enemies.views.armors.crend());
            }
            for (auto it = enemies.begin<props::armor>(); it != enemies.end<props::armor>(); ++it)
                VTL_EQUALS(*it, 0.f);
            for (auto it = enemies.cbegin<props::armor>(); it != enemies.cend<props::armor>(); ++it)
                VTL_EQUALS(*it, 0.f);
            for (auto it = enemies.rbegin<props::armor>(); it != enemies.rend<props::armor>(); ++it)
                VTL_EQUALS(*it, 0.f);
            for (auto it = enemies.crbegin<props::armor>(); it != enemies.crend<props::armor>(); ++it)
                VTL_EQUALS(*it, 0.f);
            for (float f : enemies.views.armors)
                VTL_EQUALS(f, 0.f);

            for (auto it = enemies.begin<props::armor>(); it != enemies.end<props::armor>(); ++it)
                *it = 3.f;
            for (auto it = enemies.begin<props::armor>(); it != enemies.end<props::armor>(); ++it)
                VTL_EQUALS(*it, 3.f);
            for (auto it = enemies.cbegin<props::armor>(); it != enemies.cend<props::armor>(); ++it)
                VTL_EQUALS(*it, 3.f);
            for (auto it = enemies.rbegin<props::armor>(); it != enemies.rend<props::armor>(); ++it)
                VTL_EQUALS(*it, 3.f);
            for (auto it = enemies.crbegin<props::armor>(); it != enemies.crend<props::armor>(); ++it)
                VTL_EQUALS(*it, 3.f);
            for (float f : enemies.views.armors)
                VTL_EQUALS(f, 3.f);
        }
        {
            VTL_ASSERT(&enemies.begin<props::aura>()   != &enemies.begin<props::armor>());
            VTL_ASSERT(&enemies.cbegin<props::aura>()  != &enemies.cbegin<props::armor>());
            VTL_ASSERT(&enemies.rbegin<props::aura>()  != &enemies.rbegin<props::armor>());
            VTL_ASSERT(&enemies.crbegin<props::aura>() != &enemies.crbegin<props::armor>());
            VTL_ASSERT(&enemies.end<props::aura>()     != &enemies.end<props::armor>());
            VTL_ASSERT(&enemies.cend<props::aura>()    != &enemies.cend<props::armor>());
            VTL_ASSERT(&enemies.rend<props::aura>()    != &enemies.rend<props::armor>());
            VTL_ASSERT(&enemies.crend<props::aura>()   != &enemies.crend<props::armor>());
            VTL_EQUALS(&enemies.begin<props::aura>(),   &enemies.begin<props::resistance>());
            VTL_EQUALS(&enemies.cbegin<props::aura>(),  &enemies.cbegin<props::resistance>());
            VTL_EQUALS(&enemies.rbegin<props::aura>(),  &enemies.rbegin<props::resistance>());
            VTL_EQUALS(&enemies.crbegin<props::aura>(), &enemies.crbegin<props::resistance>());
            VTL_EQUALS(&enemies.end<props::aura>(),     &enemies.end<props::resistance>());
            VTL_EQUALS(&enemies.cend<props::aura>(),    &enemies.cend<props::resistance>());
            VTL_EQUALS(&enemies.rend<props::aura>(),    &enemies.rend<props::resistance>());
            VTL_EQUALS(&enemies.crend<props::aura>(),   &enemies.crend<props::resistance>());
        }
    }

    void query_flattened_root_property()
    {
        vql::table<enemy> enemies(50zu, enemy{});
        // pos3
        {
            {
                vql::iterator<vec3> it = enemies.begin<props::pos3>();
                VTL_EQUALS(&it, &enemies.views.positions.begin());
            }
            {
                vql::const_iterator<vec3> it = enemies.cbegin<props::pos3>();
                VTL_EQUALS(&it, &enemies.views.positions.cbegin());
            }
            {
                vql::reverse_iterator<vec3> it = enemies.rbegin<props::pos3>();
                VTL_EQUALS(&it, &enemies.views.positions.rbegin());
            }
            {
                vql::const_reverse_iterator<vec3> it = enemies.crbegin<props::pos3>();
                VTL_EQUALS(&it, &enemies.views.positions.crbegin());
            }
            {
                vql::iterator<vec3> it = enemies.end<props::pos3>();
                VTL_EQUALS(&it, &enemies.views.positions.end());
            }
            {
                vql::const_iterator<vec3> it = enemies.cend<props::pos3>();
                VTL_EQUALS(&it, &enemies.views.positions.cend());
            }
            {
                vql::reverse_iterator<vec3> it = enemies.rend<props::pos3>();
                VTL_EQUALS(&it, &enemies.views.positions.rend());
            }
            {
                vql::const_reverse_iterator<vec3> it = enemies.crend<props::pos3>();
                VTL_EQUALS(&it, &enemies.views.positions.crend());
            }
            for (auto it = enemies.begin<props::pos3>(); it != enemies.end<props::pos3>(); ++it)
                VTL_EQUALS(*it, vec3{});
            for (auto it = enemies.cbegin<props::pos3>(); it != enemies.cend<props::pos3>(); ++it)
                VTL_EQUALS(*it, vec3{});
            for (auto it = enemies.rbegin<props::pos3>(); it != enemies.rend<props::pos3>(); ++it)
                VTL_EQUALS(*it, vec3{});
            for (auto it = enemies.crbegin<props::pos3>(); it != enemies.crend<props::pos3>(); ++it)
                VTL_EQUALS(*it, vec3{});
            for (vec3 f : enemies.views.positions)
                VTL_EQUALS(f, vec3{});

            vec3 _3{3.f, 3.f, 3.f};
            for (auto it = enemies.begin<props::pos3>(); it != enemies.end<props::pos3>(); ++it)
                *it = _3;
            for (auto it = enemies.begin<props::pos3>(); it != enemies.end<props::pos3>(); ++it)
                VTL_EQUALS(*it, _3);
            for (auto it = enemies.cbegin<props::pos3>(); it != enemies.cend<props::pos3>(); ++it)
                VTL_EQUALS(*it, _3);
            for (auto it = enemies.rbegin<props::pos3>(); it != enemies.rend<props::pos3>(); ++it)
                VTL_EQUALS(*it, _3);
            for (auto it = enemies.crbegin<props::pos3>(); it != enemies.crend<props::pos3>(); ++it)
                VTL_EQUALS(*it, _3);
            for (vec3 f : enemies.views.positions)
                VTL_EQUALS(f, _3);
        }
        // vel3
        {
            {
                vql::iterator<vec3> it = enemies.begin<props::vel3>();
                VTL_EQUALS(&it, &enemies.views.vels.begin());
            }
            {
                vql::const_iterator<vec3> it = enemies.cbegin<props::vel3>();
                VTL_EQUALS(&it, &enemies.views.vels.cbegin());
            }
            {
                vql::reverse_iterator<vec3> it = enemies.rbegin<props::vel3>();
                VTL_EQUALS(&it, &enemies.views.vels.rbegin());
            }
            {
                vql::const_reverse_iterator<vec3> it = enemies.crbegin<props::vel3>();
                VTL_EQUALS(&it, &enemies.views.vels.crbegin());
            }
            {
                vql::iterator<vec3> it = enemies.end<props::vel3>();
                VTL_EQUALS(&it, &enemies.views.vels.end());
            }
            {
                vql::const_iterator<vec3> it = enemies.cend<props::vel3>();
                VTL_EQUALS(&it, &enemies.views.vels.cend());
            }
            {
                vql::reverse_iterator<vec3> it = enemies.rend<props::vel3>();
                VTL_EQUALS(&it, &enemies.views.vels.rend());
            }
            {
                vql::const_reverse_iterator<vec3> it = enemies.crend<props::vel3>();
                VTL_EQUALS(&it, &enemies.views.vels.crend());
            }
            for (auto it = enemies.begin<props::vel3>(); it != enemies.end<props::vel3>(); ++it)
                VTL_EQUALS(*it, vec3{});
            for (auto it = enemies.cbegin<props::vel3>(); it != enemies.cend<props::vel3>(); ++it)
                VTL_EQUALS(*it, vec3{});
            for (auto it = enemies.rbegin<props::vel3>(); it != enemies.rend<props::vel3>(); ++it)
                VTL_EQUALS(*it, vec3{});
            for (auto it = enemies.crbegin<props::vel3>(); it != enemies.crend<props::vel3>(); ++it)
                VTL_EQUALS(*it, vec3{});
            for (vec3 f : enemies.views.vels)
                VTL_EQUALS(f, vec3{});

            vec3 _3{3.f, 3.f, 3.f};
            for (auto it = enemies.begin<props::vel3>(); it != enemies.end<props::vel3>(); ++it)
                *it = _3;
            for (auto it = enemies.begin<props::vel3>(); it != enemies.end<props::vel3>(); ++it)
                VTL_EQUALS(*it, _3);
            for (auto it = enemies.cbegin<props::vel3>(); it != enemies.cend<props::vel3>(); ++it)
                VTL_EQUALS(*it, _3);
            for (auto it = enemies.rbegin<props::vel3>(); it != enemies.rend<props::vel3>(); ++it)
                VTL_EQUALS(*it, _3);
            for (auto it = enemies.crbegin<props::vel3>(); it != enemies.crend<props::vel3>(); ++it)
                VTL_EQUALS(*it, _3);
            for (vec3 f : enemies.views.vels)
                VTL_EQUALS(f, _3);
        }
        {
            VTL_ASSERT(&enemies.begin<props::pos3>()   != &enemies.begin<props::vel3>());
            VTL_ASSERT(&enemies.cbegin<props::pos3>()  != &enemies.cbegin<props::vel3>());
            VTL_ASSERT(&enemies.rbegin<props::pos3>()  != &enemies.rbegin<props::vel3>());
            VTL_ASSERT(&enemies.crbegin<props::pos3>() != &enemies.crbegin<props::vel3>());
            VTL_ASSERT(&enemies.end<props::pos3>()     != &enemies.end<props::vel3>());
            VTL_ASSERT(&enemies.cend<props::pos3>()    != &enemies.cend<props::vel3>());
            VTL_ASSERT(&enemies.rend<props::pos3>()    != &enemies.rend<props::vel3>());
            VTL_ASSERT(&enemies.crend<props::pos3>()   != &enemies.crend<props::vel3>());
        }
    }

    void query_complex_root_property()
    {
        vql::table<enemy> enemies(50zu, enemy{});
        {
            {
                vql::iterator<damage_types> it = enemies.begin<props::damages>();
                VTL_EQUALS(&it, &enemies.views.dmgs.begin());
            }
            {
                vql::const_iterator<damage_types> it = enemies.cbegin<props::damages>();
                VTL_EQUALS(&it, &enemies.views.dmgs.cbegin());
            }
            {
                vql::reverse_iterator<damage_types> it = enemies.rbegin<props::damages>();
                VTL_EQUALS(&it, &enemies.views.dmgs.rbegin());
            }
            {
                vql::const_reverse_iterator<damage_types> it = enemies.crbegin<props::damages>();
                VTL_EQUALS(&it, &enemies.views.dmgs.crbegin());
            }
            {
                vql::iterator<damage_types> it = enemies.end<props::damages>();
                VTL_EQUALS(&it, &enemies.views.dmgs.end());
            }
            {
                vql::const_iterator<damage_types> it = enemies.cend<props::damages>();
                VTL_EQUALS(&it, &enemies.views.dmgs.cend());
            }
            {
                vql::reverse_iterator<damage_types> it = enemies.rend<props::damages>();
                VTL_EQUALS(&it, &enemies.views.dmgs.rend());
            }
            {
                vql::const_reverse_iterator<damage_types> it = enemies.crend<props::damages>();
                VTL_EQUALS(&it, &enemies.views.dmgs.crend());
            }
            for (auto it = enemies.begin<props::damages>(); it != enemies.end<props::damages>(); ++it)
                VTL_EQUALS(*it, damage_types{});
            for (auto it = enemies.cbegin<props::damages>(); it != enemies.cend<props::damages>(); ++it)
                VTL_EQUALS(*it, damage_types{});
            for (auto it = enemies.rbegin<props::damages>(); it != enemies.rend<props::damages>(); ++it)
                VTL_EQUALS(*it, damage_types{});
            for (auto it = enemies.crbegin<props::damages>(); it != enemies.crend<props::damages>(); ++it)
                VTL_EQUALS(*it, damage_types{});
            for (damage_types f : enemies.views.dmgs)
                VTL_EQUALS(f, damage_types{});

            damage_types _3{3.f, 3.f};
            for (auto it = enemies.begin<props::damages>(); it != enemies.end<props::damages>(); ++it)
                *it = _3;
            for (auto it = enemies.begin<props::damages>(); it != enemies.end<props::damages>(); ++it)
                VTL_EQUALS(*it, _3);
            for (auto it = enemies.cbegin<props::damages>(); it != enemies.cend<props::damages>(); ++it)
                VTL_EQUALS(*it, _3);
            for (auto it = enemies.rbegin<props::damages>(); it != enemies.rend<props::damages>(); ++it)
                VTL_EQUALS(*it, _3);
            for (auto it = enemies.crbegin<props::damages>(); it != enemies.crend<props::damages>(); ++it)
                VTL_EQUALS(*it, _3);
            for (damage_types f : enemies.views.dmgs)
                VTL_EQUALS(f, _3);
        }
    }

    void query_nested_property()
    {
        vql::table<enemy> enemies(50zu, enemy{});
        // magic
        {
            {
                vql::iterator<float, 8> it = enemies.begin<props::magical_damage>();
                VTL_EQUALS(static_cast<float*>(&it), &enemies.views.dmgs[0].magic);
            }
            {
                vql::const_iterator<float, 8> it = enemies.cbegin<props::magical_damage>();
                VTL_EQUALS(static_cast<const float*>(&it), const_cast<const float*>(&enemies.views.dmgs[0].magic));
            }
            {
                vql::reverse_iterator<float, 8> it = enemies.rbegin<props::magical_damage>();
                VTL_EQUALS(static_cast<float*>(&it), &enemies.views.dmgs[49].magic);
            }
            {
                vql::const_reverse_iterator<float, 8> it = enemies.crbegin<props::magical_damage>();
                VTL_EQUALS(static_cast<const float*>(&it), const_cast<const float*>(&enemies.views.dmgs[49].magic));
            }
            {
                vql::iterator<float, 8> it = enemies.end<props::magical_damage>();
                VTL_EQUALS(static_cast<float*>(&it), &enemies.views.dmgs[49].magic + 2);
            }
            {
                vql::const_iterator<float, 8> it = enemies.cend<props::magical_damage>();
                VTL_EQUALS(static_cast<const float*>(&it), const_cast<const float*>(&enemies.views.dmgs[49].magic + 2));
            }
            {
                vql::reverse_iterator<float, 8> it = enemies.rend<props::magical_damage>();
                VTL_EQUALS(static_cast<float*>(&it), &enemies.views.dmgs[0].magic - 2);
            }
            {
                vql::const_reverse_iterator<float, 8> it = enemies.crend<props::magical_damage>();
                VTL_EQUALS(static_cast<const float*>(&it), const_cast<const float*>(&enemies.views.dmgs[0].magic - 2));
            }
            for (auto it = enemies.begin<props::magical_damage>(); it != enemies.end<props::magical_damage>(); ++it)
                VTL_EQUALS(*it, 0.f);
            for (auto it = enemies.cbegin<props::magical_damage>(); it != enemies.cend<props::magical_damage>(); ++it)
                VTL_EQUALS(*it, 0.f);
            for (auto it = enemies.rbegin<props::magical_damage>(); it != enemies.rend<props::magical_damage>(); ++it)
                VTL_EQUALS(*it, 0.f);
            for (auto it = enemies.crbegin<props::magical_damage>(); it != enemies.crend<props::magical_damage>(); ++it)
                VTL_EQUALS(*it, 0.f);
            for (auto f : enemies.views.dmgs)
                VTL_EQUALS(f.magic, 0.f);

            for (auto it = enemies.begin<props::magical_damage>(); it != enemies.end<props::magical_damage>(); ++it)
                *it = 3.f;
            for (auto it = enemies.begin<props::magical_damage>(); it != enemies.end<props::magical_damage>(); ++it)
                VTL_EQUALS(*it, 3.f);
            for (auto it = enemies.cbegin<props::magical_damage>(); it != enemies.cend<props::magical_damage>(); ++it)
                VTL_EQUALS(*it, 3.f);
            for (auto it = enemies.rbegin<props::magical_damage>(); it != enemies.rend<props::magical_damage>(); ++it)
                VTL_EQUALS(*it, 3.f);
            for (auto it = enemies.crbegin<props::magical_damage>(); it != enemies.crend<props::magical_damage>(); ++it)
                VTL_EQUALS(*it, 3.f);
            for (auto f : enemies.views.dmgs)
                VTL_EQUALS(f.magic, 3.f);
        }
        // physical
        {
            {
                vql::iterator<float, 8> it = enemies.begin<props::physical_damage>();
                VTL_EQUALS(static_cast<float*>(&it), &enemies.views.dmgs[0].physical);
            }
            {
                vql::const_iterator<float, 8> it = enemies.cbegin<props::physical_damage>();
                VTL_EQUALS(static_cast<const float*>(&it), const_cast<const float*>(&enemies.views.dmgs[0].physical));
            }
            {
                vql::reverse_iterator<float, 8> it = enemies.rbegin<props::physical_damage>();
                VTL_EQUALS(static_cast<float*>(&it), &enemies.views.dmgs[49].physical);
            }
            {
                vql::const_reverse_iterator<float, 8> it = enemies.crbegin<props::physical_damage>();
                VTL_EQUALS(static_cast<const float*>(&it), const_cast<const float*>(&enemies.views.dmgs[49].physical));
            }
            {
                vql::iterator<float, 8> it = enemies.end<props::physical_damage>();
                VTL_EQUALS(static_cast<float*>(&it), &enemies.views.dmgs[49].physical + 2);
            }
            {
                vql::const_iterator<float, 8> it = enemies.cend<props::physical_damage>();
                VTL_EQUALS(static_cast<const float*>(&it), const_cast<const float*>(&enemies.views.dmgs[49].physical + 2));
            }
            {
                vql::reverse_iterator<float, 8> it = enemies.rend<props::physical_damage>();
                VTL_EQUALS(static_cast<float*>(&it), &enemies.views.dmgs[0].physical - 2);
            }
            {
                vql::const_reverse_iterator<float, 8> it = enemies.crend<props::physical_damage>();
                VTL_EQUALS(static_cast<const float*>(&it), const_cast<const float*>(&enemies.views.dmgs[0].physical - 2));
            }
            for (auto it = enemies.begin<props::physical_damage>(); it != enemies.end<props::physical_damage>(); ++it)
                VTL_EQUALS(*it, 0.f);
            for (auto it = enemies.cbegin<props::physical_damage>(); it != enemies.cend<props::physical_damage>(); ++it)
                VTL_EQUALS(*it, 0.f);
            for (auto it = enemies.rbegin<props::physical_damage>(); it != enemies.rend<props::physical_damage>(); ++it)
                VTL_EQUALS(*it, 0.f);
            for (auto it = enemies.crbegin<props::physical_damage>(); it != enemies.crend<props::physical_damage>(); ++it)
                VTL_EQUALS(*it, 0.f);
            for (auto f : enemies.views.dmgs)
                VTL_EQUALS(f.physical, 0.f);

            for (auto it = enemies.begin<props::physical_damage>(); it != enemies.end<props::physical_damage>(); ++it)
                *it = 3.f;
            for (auto it = enemies.begin<props::physical_damage>(); it != enemies.end<props::physical_damage>(); ++it)
                VTL_EQUALS(*it, 3.f);
            for (auto it = enemies.cbegin<props::physical_damage>(); it != enemies.cend<props::physical_damage>(); ++it)
                VTL_EQUALS(*it, 3.f);
            for (auto it = enemies.rbegin<props::physical_damage>(); it != enemies.rend<props::physical_damage>(); ++it)
                VTL_EQUALS(*it, 3.f);
            for (auto it = enemies.crbegin<props::physical_damage>(); it != enemies.crend<props::physical_damage>(); ++it)
                VTL_EQUALS(*it, 3.f);
            for (auto f : enemies.views.dmgs)
                VTL_EQUALS(f.physical, 3.f);
        }
        {
            VTL_ASSERT(&enemies.begin<props::magical_damage>()   != &enemies.begin<props::physical_damage>());
            VTL_ASSERT(&enemies.cbegin<props::magical_damage>()  != &enemies.cbegin<props::physical_damage>());
            VTL_ASSERT(&enemies.rbegin<props::magical_damage>()  != &enemies.rbegin<props::physical_damage>());
            VTL_ASSERT(&enemies.crbegin<props::magical_damage>() != &enemies.crbegin<props::physical_damage>());
            VTL_ASSERT(&enemies.end<props::magical_damage>()     != &enemies.end<props::physical_damage>());
            VTL_ASSERT(&enemies.cend<props::magical_damage>()    != &enemies.cend<props::physical_damage>());
            VTL_ASSERT(&enemies.rend<props::magical_damage>()    != &enemies.rend<props::physical_damage>());
            VTL_ASSERT(&enemies.crend<props::magical_damage>()   != &enemies.crend<props::physical_damage>());
            
            VTL_EQUALS(&enemies.begin<props::magical_damage>(),   &enemies.begin<props::damage>());
            VTL_EQUALS(&enemies.cbegin<props::magical_damage>(),  &enemies.cbegin<props::damage>());
            VTL_EQUALS(&enemies.rbegin<props::magical_damage>(),  &enemies.rbegin<props::damage>());
            VTL_EQUALS(&enemies.crbegin<props::magical_damage>(), &enemies.crbegin<props::damage>());
            VTL_EQUALS(&enemies.end<props::magical_damage>(),     &enemies.end<props::damage>());
            VTL_EQUALS(&enemies.cend<props::magical_damage>(),    &enemies.cend<props::damage>());
            VTL_EQUALS(&enemies.rend<props::magical_damage>(),    &enemies.rend<props::damage>());
            VTL_EQUALS(&enemies.crend<props::magical_damage>(),   &enemies.crend<props::damage>());
        }
    }
};

VTL_REGISTER_SUITE(query_table_tests);

namespace compile_time
{
}