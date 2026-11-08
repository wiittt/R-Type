// Spécification des systèmes : déplacer-et-résoudre, durée de vie, rapport de touches.
// Ces tests ne compilent qu'une fois aabb.hpp et les systèmes écrits (voir les signatures).
#include <cmath>
#include <cstdio>
#include "engine/physics/aabb.hpp"
#include "engine/ecs/systems.hpp"
#include "engine/physics/physics_config.hpp"
#include "game/game_systems.hpp"

static int failures = 0;

#define CHECK(cond) \
    do { if (!(cond)) { std::fprintf(stderr, "FAIL ligne %d : %s\n", __LINE__, #cond); ++failures; } } while (0)

static auto near(float a, float b, float eps = 0.01f) -> bool
{
    return std::abs(a - b) < eps;
}

static constexpr float DT = 1.F / 60.F;
static constexpr float FLOOR_Y = 500.F;
static constexpr float FLOOR_HEIGHT = 50.F;
static constexpr float PLAYER_START_Y = 390.F;
static constexpr float PLAYER_SIZE_X = 50.F;
static constexpr float PLAYER_SIZE_Y = 100.F;
static constexpr float MOVE_SPEED = 400.F;
static constexpr float WALK_DISTANCE = 300.F;
static constexpr float CEILING_HEIGHT = 50.F;
static constexpr float JUMP_SPEED = -900.F;
static constexpr float FALL_SPEED = 3000.F;
static constexpr float ZERO_VELOCITY = 0.F;
static constexpr float FULL_GRAVITY_SCALE = 1.F;   // gravity_scale : multiplicateur de physics_config.gravity

// ================================================================ chevauchement

static void test_overlap()
{
    aabb a = make_aabb(aabb_config{.pos={0, 0}, .offset={0, 0}, .size={10, 10}}); // [0,10] x [0,10]

    CHECK(overlaps(a, make_aabb(aabb_config{.pos={5, 5}, .offset={0, 0}, .size={10, 10}})));   // superposés
    CHECK(overlaps(a, make_aabb(aabb_config{.pos={-3, 2}, .offset={0, 0}, .size={5, 5}})));    // entre par la gauche
    CHECK(!overlaps(a, make_aabb(aabb_config{.pos={10, 0}, .offset={0, 0}, .size={10, 10}}))); // bords qui se touchent (droite)
    CHECK(!overlaps(a, make_aabb(aabb_config{.pos={0, 10}, .offset={0, 0}, .size={10, 10}}))); // bords qui se touchent (bas)
    CHECK(!overlaps(a, make_aabb(aabb_config{.pos={20, 20}, .offset={0, 0}, .size={5, 5}})));  // séparés
    CHECK(overlaps(a, make_aabb(aabb_config{.pos={0, 0}, .offset={4, 4}, .size={10, 10}})));   // le décalage compte : [4,14]
    CHECK(!overlaps(a, make_aabb(aabb_config{.pos={0, 0}, .offset={10, 0}, .size={10, 10}}))); // décalé de 10 : touche seulement
}

// ================================================================ déplacer et résoudre

static registry make_physics_world()
{
    registry r;

    r.set_resource<physics_config>();
    r.register_component<component::position>();
    r.register_component<component::velocity>();
    r.register_component<component::gravity_scale>();
    r.register_component<component::collider>();
    r.register_component<component::grounded>();
    r.register_component<component::solid>();
    r.add_system<component::velocity, component::gravity_scale>(gravity_system);
    r.add_system<component::position, component::velocity, component::collider,
        component::grounded, component::solid>(move_and_collide_system);
    return r;
}

static auto add_solid(registry &r, vec2 pos, vec2 size) -> entity_t
{
    auto e = r.spawn_entity();

    r.add_component(e, component::position{pos});
    r.add_component(e, component::collider{.size=size, .offset={}});
    r.add_component(e, component::solid{});
    return e;
}

static auto add_actor(registry &r, vec2 pos, vec2 size, vec2 vel, float gravity) -> entity_t
{
    auto e = r.spawn_entity();

    r.add_component(e, component::position{pos});
    r.add_component(e, component::velocity{vel});
    r.add_component(e, component::collider{.size=size, .offset={}});
    r.add_component(e, component::grounded{});
    r.add_component(e, component::gravity_scale{gravity});
    return e;
}

static void run(registry &r, int ticks)
{
    for (int i = 0; i < ticks; ++i)
        r.run_systems(DT);
}

static auto pos_of(registry &r, entity_t e) -> vec2 { return r.get_components<component::position>()[e]->p; }
static auto vel_of(registry &r, entity_t e) -> vec2 { return r.get_components<component::velocity>()[e]->v; }
static auto grounded_of(registry &r, entity_t e) -> bool { return r.get_components<component::grounded>()[e]->on_ground; }

static void test_lands_on_floor_and_stays()
{
    auto r = make_physics_world();
    add_solid(r, {0, FLOOR_Y}, {1000, FLOOR_HEIGHT});
    auto p = add_actor(r, {100, PLAYER_START_Y}, {PLAYER_SIZE_X, PLAYER_SIZE_Y}, {0, ZERO_VELOCITY}, FULL_GRAVITY_SCALE);

    run(r, 120);
    CHECK(near(pos_of(r, p).y, 400.F));     // bas de l'acteur = 500 = haut du sol
    CHECK(vel_of(r, p).y == 0.F);
    CHECK(grounded_of(r, p));
    run(r, 120);
    CHECK(near(pos_of(r, p).y, 400.F));     // ne s'enfonce pas avec le temps
    CHECK(grounded_of(r, p));
}

static void test_wall_on_the_right()
{
    auto r = make_physics_world();
    add_solid(r, {300, 0}, {PLAYER_SIZE_X, 1000});
    auto p = add_actor(r, {100, 100}, {PLAYER_SIZE_X, PLAYER_SIZE_Y}, {MOVE_SPEED, ZERO_VELOCITY}, 0.F);

    run(r, 60);
    CHECK(near(pos_of(r, p).x, 250.F));     // bord droit (x + 50) collé au mur (300)
    CHECK(vel_of(r, p).x == 0.F);
    CHECK(near(pos_of(r, p).y, 100.F));
}

static void test_wall_on_the_left()
{
    auto r = make_physics_world();
    add_solid(r, {0, 0}, {PLAYER_SIZE_X, 1000});
    auto p = add_actor(r, {200, 100}, {PLAYER_SIZE_X, PLAYER_SIZE_Y}, {-MOVE_SPEED, ZERO_VELOCITY}, 0.F);

    run(r, 60);
    CHECK(near(pos_of(r, p).x, 50.F));      // bord gauche collé au bord droit du mur (50)
    CHECK(vel_of(r, p).x == 0.F);
}

static void test_ceiling()
{
    auto r = make_physics_world();
    add_solid(r, {0, 0}, {1000, CEILING_HEIGHT});
    auto p = add_actor(r, {100, 100}, {PLAYER_SIZE_X, PLAYER_SIZE_Y}, {0, JUMP_SPEED}, 0.F);

    run(r, 30);
    CHECK(near(pos_of(r, p).y, 50.F));      // haut de l'acteur sous le plafond
    CHECK(vel_of(r, p).y == 0.F);
    CHECK(!grounded_of(r, p));              // se cogner la tête n'est pas "au sol"
}

static void test_jump_cycle()
{
    auto r = make_physics_world();
    add_solid(r, {0, FLOOR_Y}, {1000, FLOOR_HEIGHT});
    auto p = add_actor(r, {100, 400}, {PLAYER_SIZE_X, PLAYER_SIZE_Y}, {0, ZERO_VELOCITY}, FULL_GRAVITY_SCALE);

    run(r, 5);
    CHECK(grounded_of(r, p));
    r.get_components<component::velocity>()[p]->v.y = JUMP_SPEED;   // impulsion de saut
    run(r, 1);
    CHECK(!grounded_of(r, p));              // décollé
    CHECK(pos_of(r, p).y < 400.F);
    run(r, 120);
    CHECK(grounded_of(r, p));               // retombé
    CHECK(near(pos_of(r, p).y, 400.F));
}

static void test_touching_edges_is_not_a_collision()
{
    auto r = make_physics_world();
    add_solid(r, {0, FLOOR_Y}, {1000, FLOOR_HEIGHT});
    auto p = add_actor(r, {100, 400}, {PLAYER_SIZE_X, PLAYER_SIZE_Y}, {0, ZERO_VELOCITY}, 0.F); // bas = 500 pile

    run(r, 5);
    CHECK(near(pos_of(r, p).x, 100.F));
    CHECK(near(pos_of(r, p).y, 400.F));
}

static void test_walk_along_the_floor()
{
    auto r = make_physics_world();
    add_solid(r, {0, FLOOR_Y}, {5000, FLOOR_HEIGHT});
    auto p = add_actor(r, {100, 400}, {PLAYER_SIZE_X, PLAYER_SIZE_Y}, {0, ZERO_VELOCITY}, FULL_GRAVITY_SCALE);

    run(r, 5);
    r.get_components<component::velocity>()[p]->v.x = MOVE_SPEED;
    run(r, 30);                              // 0,5 s à 400 px/s = 200 px
    CHECK(near(pos_of(r, p).x, WALK_DISTANCE, 0.5f)); // le sol ne bloque pas le déplacement horizontal
    CHECK(near(pos_of(r, p).y, 400.F));
    CHECK(grounded_of(r, p));
}

static void test_two_floor_tiles()
{
    auto r = make_physics_world();
    add_solid(r, {0, 500}, {100, 50});
    add_solid(r, {100, 500}, {100, 50});
    auto p = add_actor(r, {75, 300}, {50, 100}, {0, 0}, 1.F);   // à cheval sur les deux

    run(r, 120);
    CHECK(near(pos_of(r, p).y, 400.F));
    CHECK(grounded_of(r, p));
}

static void test_fast_fall_does_not_tunnel_thick_floor()
{
    auto r = make_physics_world();
    add_solid(r, {0, FLOOR_Y}, {1000, 60});      // plus épais que 3000 px/s * dt = 50 px
    auto p = add_actor(r, {100, 0}, {PLAYER_SIZE_X, PLAYER_SIZE_Y}, {0, FALL_SPEED}, FULL_GRAVITY_SCALE);   // 3000 px/s = plafond de chute

    run(r, 20);
    CHECK(near(pos_of(r, p).y, 400.F));
    CHECK(grounded_of(r, p));
}

static void test_no_double_move_with_position_system()
{
    auto r = make_physics_world();
    r.add_system<component::position, component::velocity, component::collider>(position_system);
    auto with_collider = add_actor(r, {0, 0}, {10, 10}, {60, 0}, 0.F);
    auto ghost = r.spawn_entity();            // pas de collider : position_system s'en charge

    r.add_component(ghost, component::position{{0, 0}});
    r.add_component(ghost, component::velocity{{60, 0}});
    run(r, 60);
    CHECK(near(pos_of(r, with_collider).x, 60.F));   // 60 et pas 120
    CHECK(near(pos_of(r, ghost).x, 60.F));
}

// ================================================================ durée de vie

static void test_lifetime_kills_after_delay()
{
    registry r;

    r.register_component<component::lifetime>();
    r.register_component<component::position>();
    r.add_system<component::lifetime>(lifetime_system);
    auto shortlived = r.spawn_entity();
    auto longlived = r.spawn_entity();
    auto immortal = r.spawn_entity();
    r.add_component(shortlived, component::lifetime{0.5f});
    r.add_component(shortlived, component::position{{1, 1}});
    r.add_component(longlived, component::lifetime{5.F});
    r.add_component(immortal, component::position{{2, 2}});

    run(r, 29);                              // 0,483 s
    CHECK(r.is_alive(shortlived));
    run(r, 3);                               // 0,533 s
    CHECK(!r.is_alive(shortlived));
    CHECK(r.is_alive(longlived));
    CHECK(r.is_alive(immortal));
    CHECK(!r.get_components<component::position>()[shortlived].has_value());
    CHECK(r.get_components<component::position>()[immortal].has_value());
    auto next = r.spawn_entity();
    CHECK(std::size_t(next) == std::size_t(shortlived));   // id recyclé
}

static void test_lifetime_many_at_once()
{
    registry r;

    r.register_component<component::lifetime>();
    r.add_system<component::lifetime>(lifetime_system);
    for (int i = 0; i < 10; ++i)
        r.add_component(r.spawn_entity(), component::lifetime{0.1f});
    run(r, 8);                               // tous expirent au même tick, sans plantage
    for (std::size_t i = 0; i < 10; ++i)
        CHECK(!r.is_alive(r.entity_from_index(i)));
}

// ================================================================ rapport de touches

static registry make_hit_world()
{
    registry r;

    r.register_component<component::position>();
    r.register_component<component::collider>();
    r.register_component<component::hit_box>();
    r.register_component<component::owner>();
    r.register_component<component::touches>();
    r.add_system<component::position, component::hit_box, component::collider,
        component::owner, component::touches>(hit_report_system);
    return r;
}

static auto add_body(registry &r, vec2 pos, vec2 size) -> entity_t
{
    auto e = r.spawn_entity();

    r.add_component(e, component::position{pos});
    r.add_component(e, component::collider{.size=size, .offset={}});
    return e;
}

static auto add_attack(registry &r, vec2 pos, vec2 size, vec2 offset = {}) -> entity_t
{
    auto e = r.spawn_entity();

    r.add_component(e, component::position{pos});
    r.add_component(e, component::hit_box{.size=size, .offset=offset});
    r.add_component(e, component::touches{});
    return e;
}

static auto victims_of(registry &r, entity_t e) -> std::vector<std::size_t>
{
    return r.get_components<component::touches>()[e]->victims;
}

static void test_hit_reports_overlapping_victim()
{
    auto r = make_hit_world();
    auto victim = add_body(r, {100, 100}, {50, 100});
    auto far_body = add_body(r, {900, 900}, {50, 100});
    auto atk = add_attack(r, {120, 120}, {30, 30});

    run(r, 1);
    auto v = victims_of(r, atk);
    CHECK(v.size() == 1);
    CHECK(!v.empty() && v[0] == std::size_t(victim));
    (void)far_body;
}

static void test_hit_offset_and_multiple_victims()
{
    auto r = make_hit_world();
    auto a = add_body(r, {100, 100}, {50, 100});
    auto b = add_body(r, {130, 100}, {50, 100});
    auto atk = add_attack(r, {0, 0}, {60, 60}, {110, 110});   // couvre [110,170] x [110,170]

    run(r, 1);
    auto v = victims_of(r, atk);
    CHECK(v.size() == 2);
    CHECK(v.size() == 2 && v[0] == std::size_t(a) && v[1] == std::size_t(b));   // ordre des ids
}

static void test_hit_excludes_owner_and_self()
{
    auto r = make_hit_world();
    auto player = add_body(r, {100, 100}, {50, 100});
    auto other = add_body(r, {110, 100}, {50, 100});
    auto atk = add_attack(r, {100, 100}, {60, 60});

    r.add_component(atk, component::owner{std::size_t(player)});
    r.add_component(atk, component::collider{.size={10, 10}, .offset={}});      // l'attaque a aussi un corps
    run(r, 1);
    auto v = victims_of(r, atk);
    CHECK(v.size() == 1);
    CHECK(!v.empty() && v[0] == std::size_t(other));         // ni le propriétaire, ni soi-même
}

static void test_hit_without_owner_component()
{
    auto r = make_hit_world();
    auto filler = add_body(r, {1000, 1000}, {10, 10});        // ids bas sans owner
    auto victim = add_body(r, {100, 100}, {50, 100});
    auto atk = add_attack(r, {110, 110}, {20, 20});           // id plus grand que owners.size()

    run(r, 1);
    CHECK(victims_of(r, atk).size() == 1);
    (void)filler; (void)victim;
}

static void test_hit_report_is_cleared_every_tick()
{
    auto r = make_hit_world();
    add_body(r, {100, 100}, {50, 100});
    auto atk = add_attack(r, {110, 110}, {20, 20});

    run(r, 1);
    CHECK(victims_of(r, atk).size() == 1);
    r.get_components<component::position>()[atk]->p = {800, 800};
    run(r, 1);
    CHECK(victims_of(r, atk).empty());                        // pas d'accumulation
    run(r, 1);
    CHECK(victims_of(r, atk).empty());
}

// ================================================================ monde complet

static void test_full_world_setup()
{
    registry r;

    register_components(r);
    register_physics_systems(r);
    auto floor = r.spawn_entity();
    r.add_component(floor, component::position{{0, 500}});
    r.add_component(floor, component::collider{.size={5000, 50}, .offset={}});
    r.add_component(floor, component::solid{});

    auto p = r.spawn_entity();
    r.add_component(p, component::position{{100, 400}});
    r.add_component(p, component::velocity{});
    r.add_component(p, component::collider{.size={50, 100}, .offset={}});
    r.add_component(p, component::grounded{});
    r.add_component(p, component::gravity_scale{1.F});
    r.add_component(p, component::move_stats{});
    r.add_component(p, component::input_actions{});
    r.add_component(p, component::state{});
    auto &in = r.get_components<component::input_actions>()[p].value();

    run(r, 5);
    CHECK(grounded_of(r, p));
    in.right = true;
    run(r, 30);                              // 0,5 s à 400 px/s
    CHECK(near(pos_of(r, p).x, 300.F, 0.5f));
    in.right = false;
    in.jump = true;
    run(r, 1);
    CHECK(!grounded_of(r, p));               // l'input de saut a bien décollé le joueur
    CHECK(pos_of(r, p).y < 400.F);
    in.jump = false;
    run(r, 120);
    CHECK(grounded_of(r, p));
    CHECK(near(pos_of(r, p).y, 400.F));
}

static void test_gravity_comes_from_config()
{
    auto r = make_physics_world();
    r.get_resource<physics_config>().gravity = 1000.F;
    auto p = add_actor(r, {0, 0}, {10, 10}, {0, 0}, 1.F);

    run(r, 6);                               // 0,1 s à 1000 px/s²
    CHECK(near(vel_of(r, p).y, 100.F, 0.5F));
}

auto main() -> int
{
    test_overlap();
    test_lands_on_floor_and_stays();
    test_wall_on_the_right();
    test_wall_on_the_left();
    test_ceiling();
    test_jump_cycle();
    test_touching_edges_is_not_a_collision();
    test_walk_along_the_floor();
    test_two_floor_tiles();
    test_fast_fall_does_not_tunnel_thick_floor();
    test_no_double_move_with_position_system();
    test_lifetime_kills_after_delay();
    test_lifetime_many_at_once();
    test_hit_reports_overlapping_victim();
    test_hit_offset_and_multiple_victims();
    test_hit_excludes_owner_and_self();
    test_hit_without_owner_component();
    test_hit_report_is_cleared_every_tick();
    test_full_world_setup();
    std::puts((failures != 0) ? "DES TESTS ECHOUENT" : "tous les tests de physique passent");
    return (failures != 0) ? 1 : 0;
}