/*
** EPITECH PROJECT, 2026
** test_camera
** File description:
** camera framing, smoothing and vec2 operators
*/

#include <cmath>
#include <cstdlib>
#include <iostream>
#include "engine/render/camera.hpp"

namespace {
    constexpr float EPSILON = 0.01F;
    constexpr float CAMERA_MARGIN = 100.F;
    constexpr float CAMERA_MIN_WIDTH = 800.F;
    constexpr float CAMERA_MAX_WIDTH = 3200.F;
    constexpr float CAMERA_ASPECT_NUM = 16.F;
    constexpr float CAMERA_ASPECT_DEN = 9.F;
    constexpr float CAMERA_FOLLOW_SPEED = 5.F;
    constexpr float CAMERA_SMOOTHING_DT = 0.1F;
    constexpr float TWO_PLAYER_CENTER_X = 500.F;
    constexpr float TWO_PLAYER_CENTER_Y = 100.F;
    constexpr float TWO_PLAYER_WIDTH = 1200.F;
    constexpr float TWO_PLAYER_HEIGHT = 675.F;
    constexpr float ONE_PLAYER_WIDTH = 800.F;
    constexpr float ONE_PLAYER_HEIGHT = 450.F;
    constexpr float FAR_PLAYER_WIDTH = 3200.F;
    constexpr float FAR_PLAYER_HEIGHT = 1800.F;
    constexpr float SMOOTHING_ALPHA = 0.39347F;
    constexpr float START_X = 0.F;
    constexpr float START_Y = 0.F;
    constexpr float HALF = 2.F;
    constexpr float SCALE_X = 4.F;
    constexpr float SCALE_Y = 6.F;
    constexpr float VECTOR_DELTA = 1.F;
    constexpr float HUGE_DT = 1000.F;

    int failures = 0;
    void check(bool is_ok, char const *what) {
        if (!is_ok) { std::cerr << "FAIL: " << what << "\n"; ++failures; }
    }
    auto near(float val_a, float val_b) -> bool { return std::fabs(val_a - val_b) < EPSILON; }
}

int main()
{
    engine::camera_config cfg{.margin=CAMERA_MARGIN, .min_width=CAMERA_MIN_WIDTH, .max_width=CAMERA_MAX_WIDTH,
        .aspect=CAMERA_ASPECT_NUM / CAMERA_ASPECT_DEN, .follow_speed=CAMERA_FOLLOW_SPEED};

    //? Deux joueurs : boîte 1000x200 + marge 100 => 1200x400 ; largeur 1200, hauteur 675
    auto two = engine::target_camera({{{START_X, START_Y}, {100.F, 200.F}}, {{900.F, START_Y}, {1000.F, 200.F}}}, cfg);
    check(two.has_value(), "two players: camera exists");
    check(near(two->center.x, TWO_PLAYER_CENTER_X) && near(two->center.y, TWO_PLAYER_CENTER_Y), "two players: center (500,100)");
    check(near(two->size.x, TWO_PLAYER_WIDTH) && near(two->size.y, TWO_PLAYER_HEIGHT), "two players: size 1200x675");

    //? Un seul joueur : 300x400 => ratio donne 711, borné à min_width 800 => 800x450
    auto one = engine::target_camera({{{START_X, START_Y}, {100.F, 200.F}}}, cfg);
    check(near(one->size.x, ONE_PLAYER_WIDTH) && near(one->size.y, ONE_PLAYER_HEIGHT), "one player: min zoom 800x450");

    //? Très éloignés : borné à max_width 3200 => 3200x1800
    auto far = engine::target_camera({{{START_X, START_Y}, {100.F, 200.F}}, {{9900.F, START_Y}, {10000.F, 200.F}}}, cfg);
    check(near(far->size.x, FAR_PLAYER_WIDTH) && near(far->size.y, FAR_PLAYER_HEIGHT), "far apart: max zoom 3200x1800");

    //? Très hauts : la hauteur impose la largeur (2200*16/9 = 3911 => borné 3200)
    auto tall = engine::target_camera({{{START_X, START_Y}, {100.F, 200.F}}, {{START_X, 1800.F}, {100.F, 2000.F}}}, cfg);
    check(near(tall->size.x, CAMERA_MAX_WIDTH), "vertical spread uses height");

    //? Personne : pas de cible
    check(!engine::target_camera({}, cfg).has_value(), "no players: nullopt");

    //? Lissage : alpha = 1 - exp(-5*0.1) = 0.39347
    engine::camera from{.center={START_X, START_Y}, .size={CAMERA_MIN_WIDTH, ONE_PLAYER_HEIGHT}};
    engine::camera to{.center={100.F, START_Y}, .size={TWO_PLAYER_WIDTH, TWO_PLAYER_HEIGHT}};
    auto step = engine::update_camera(from, to, CAMERA_FOLLOW_SPEED, CAMERA_SMOOTHING_DT);
    check(near(step.center.x, 39.347F), "smoothing: x = 39.35");
    check(near(step.size.x, CAMERA_MIN_WIDTH + (400.F * SMOOTHING_ALPHA)), "smoothing: width");
    auto none = engine::update_camera(from, to, CAMERA_FOLLOW_SPEED, 0.F);
    check(none.center == from.center && none.size == from.size, "dt = 0: no move");
    auto huge = engine::update_camera(from, to, CAMERA_FOLLOW_SPEED, HUGE_DT);
    check(near(huge.center.x, 100.F), "huge dt: reaches target, no overshoot");

    //? Opérateurs vec2
    vec2 a{SCALE_X, SCALE_Y};
    check((a / HALF) == vec2(2.F, 3.F), "vec2 operator/");
    check((-a) == vec2(-SCALE_X, -SCALE_Y), "vec2 unary minus");
    a -= vec2{VECTOR_DELTA, VECTOR_DELTA};
    check(a == vec2(3.F, 5.F), "vec2 -=");
    a *= HALF;
    check(a == vec2(6.F, 10.F), "vec2 *=");
    a /= HALF;
    check(a == vec2(3.F, 5.F), "vec2 /=");

    if (failures == 0) std::cout << "test_camera: all passed\n";
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
