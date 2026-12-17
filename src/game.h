#pragma once

#include <stdint.h>

#include "lib_math.h"

#define GAME_WORLD_SIZE 16384
#define GAME_WORLD_SIZE_2 8192

#define PLAYER_RADIUS 16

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

typedef enum {
    SPACESHIP_STATE_FREE,
    SPACESHIP_STATE_EXPLOSION,
} SpaceshipState;

typedef struct {
    Transform transform;
    SpaceshipControls controls;
    Vec2 velocity;
    SpaceshipState state;
} Spaceship;

typedef struct {
    Transform transform;
    int vertices[72]; // distances from center for each vertex at angles 0-360, step by 5 deg
    int radius;
    int visible;
} Asteroid;

typedef struct {
    Spaceship *player;
    Asteroid *asteroids[1024];
    unsigned int num_asteroids;
} World;

typedef struct {
    int state;
} Game;

void game_init_world(World *world);
void game_update_world(World *world, double delta_time);
void game_draw_world(World *world, Screen *screen);
void game_process_input(World *world, const int keys[256]);
