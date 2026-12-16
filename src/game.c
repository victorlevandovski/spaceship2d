#include "game.h"

#include <stdlib.h>
#include <math.h>
#include "lib_math.h"

static void render_line(Screen *screen, Vec2i from, Vec2i to, uint32_t c)
{
    int dx = abs(to.x - from.x), sx = from.x < to.x ? 1 : -1;
    int dy = abs(to.y - from.y), sy = from.y < to.y ? 1 : -1;
    int err = (dx > dy ? dx : -dy) / 2, e2;
    for (;;) {
        if (from.x >= 0 && from.x < screen->width && from.y >= 0 && from.y < screen->height) {
            pixel(screen, from.x, from.y) = c;
        }
        if (from.x == to.x && from.y == to.y) {
            break;
        }
        e2 = err;
        if (e2 > -dx) {
            err -= dy;
            from.x += sx;
        }
        if (e2 < dy) {
            err += dx;
            from.y += sy;
        }
    }
}

void game_init_world(World *world)
{
    world->num_asteroids = 0;

    for (int a = 0; a < 100; ++a) {
        Asteroid *asteroid = malloc(sizeof(Asteroid));
        asteroid->transform = (Transform) {
            .position = {.x = rand_between(-1920, 1920), .y = rand_between(-1920, 1920)},
            .rotation = 0.0,
        };

        world->asteroids[a] = asteroid;
        ++world->num_asteroids;
    }

    Spaceship *player = malloc(sizeof(Spaceship));
    player->transform = (Transform) {
        .position = {.x = 0.0, .y = 0.0},
        .rotation = 0.0,
    };
    player->velocity = (Vec2) {.x = 0.0, .y = 0.0};
    player->controls = (SpaceshipControls) {
        .current_thrust = 0.0,
        .current_rudder = 0.0,
        .target_thrust = 0.0,
        .target_rudder = 0.0,
        .input_thrust = 0.0,
        .input_rudder = 0.0,
    };

    world->player = player;
}

void game_update_world(World *world, double delta_time)
{
    world->player->transform.rotation += delta_time * world->player->controls.input_rudder * 3.0;

    if (world->player->controls.input_thrust != 0) {
        world->player->controls.current_thrust = 100.0;
        Vec2 thrust = {.x = world->player->controls.current_thrust, .y = 0.0};
        thrust = vec2_rotate(thrust, world->player->transform.rotation);
        world->player->velocity = vec2_add(world->player->velocity, vec2_multiply(thrust, delta_time));
    } else {
        world->player->controls.current_thrust = 0.0;
    }

    world->player->transform.position = vec2_add(world->player->transform.position, vec2_multiply(world->player->velocity, delta_time));
}

void game_draw_world(World *world, Screen *screen)
{
    Vec2i offset = {
        .x = (int) -world->player->transform.position.x + screen->width_2,
        .y = (int) -world->player->transform.position.y + screen->height_2,
    };

    for (int a = 0; a < world->num_asteroids; ++a) {
        Asteroid *asteroid = world->asteroids[a];
        render_line(
            screen,
            (Vec2i) {(int) asteroid->transform.position.x + offset.x - 2, (int) asteroid->transform.position.y + offset.y - 2},
            (Vec2i) {(int) asteroid->transform.position.x + offset.x + 2, (int) asteroid->transform.position.y + offset.y + 2},
            0xffcc00
        );
        render_line(
            screen,
            (Vec2i) {(int) asteroid->transform.position.x + offset.x - 2, (int) asteroid->transform.position.y + offset.y + 2},
            (Vec2i) {(int) asteroid->transform.position.x + offset.x + 2, (int) asteroid->transform.position.y + offset.y - 2},
            0xffcc00
        );
    }


    Vec2i nose = vec2i_rotate((Vec2i) {16, 0}, world->player->transform.rotation);
    Vec2i side1 = vec2i_rotate((Vec2i) {-16, 8}, world->player->transform.rotation);
    Vec2i side2 = vec2i_rotate((Vec2i) {-16, -8}, world->player->transform.rotation);

    Vec2i position = {
        .x = screen->width_2,
        .y = screen->height_2,
    };

    render_line(screen, vec2i_add(side1, position), vec2i_add(nose, position), 0xffcc00);
    render_line(screen, vec2i_add(nose, position), vec2i_add(side2, position), 0xffcc00);
    render_line(screen, vec2i_add(side2, position), vec2i_add(side1, position), 0xffcc00);

    if (world->player->controls.current_thrust > 0.0) {
        Vec2i p1 = vec2i_rotate((Vec2i) {-32, 0}, world->player->transform.rotation);
        Vec2i p2 = vec2i_rotate((Vec2i) {-18, 4}, world->player->transform.rotation);
        Vec2i p3 = vec2i_rotate((Vec2i) {-18, -4}, world->player->transform.rotation);

        render_line(screen, vec2i_add(p1, position), vec2i_add(p2, position), 0xff0000);
        render_line(screen, vec2i_add(p2, position), vec2i_add(p3, position), 0xff0000);
        render_line(screen, vec2i_add(p1, position), vec2i_add(p3, position), 0xff0000);
    }
}

void game_process_input(World *world, const int keys[256])
{
    if (keys[19])
        world->player->controls.input_rudder = -1;
    else if (keys[20])
        world->player->controls.input_rudder = 1;
    else
        world->player->controls.input_rudder = 0;

    if (keys[17])
        world->player->controls.input_thrust = 1;
    else
        world->player->controls.input_thrust = 0;
}
