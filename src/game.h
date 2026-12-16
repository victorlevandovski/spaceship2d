#pragma once

#include <stdint.h>

#include "lib_math.h"

#define pixel(s, x, y) ((s)->buffer[(((s)->height - (y) - 1) * (s)->width) + (x)])

typedef struct {
    uint32_t *buffer;
    int width;
    int height;
    int width_2;
    int height_2;
} Screen;

typedef struct {
    Vec2 position;
    double rotation;
} Transform;

typedef struct {
    double current_thrust;
    double current_rudder;
    double target_thrust;
    double target_rudder;
    int input_thrust;
    int input_rudder;
} SpaceshipControls;

typedef struct {
    Transform transform;
    SpaceshipControls controls;
    Vec2 velocity;
} Spaceship;

typedef struct {
    Transform transform;
} Asteroid;

typedef struct {
    Spaceship *player;
    Asteroid *asteroids[1000];
    unsigned int num_asteroids;
} World;

void game_init_world(World *world);
void game_update_world(World *world, double delta_time);
void game_draw_world(World *world, Screen *screen);
void game_process_input(World *world, const int keys[256]);
