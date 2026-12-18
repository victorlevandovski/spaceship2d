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

static void init_asteroid(Asteroid *asteroid)
{
    asteroid->visible = 0;
    asteroid->radius = (int) rand_between(20, 120);
    double min_radius = asteroid->radius * 0.75;

    asteroid->vertices[0] = (int) rand_between(min_radius, asteroid->radius);
    asteroid->vertices[18] = (int) rand_between(min_radius, asteroid->radius);
    asteroid->vertices[36] = (int) rand_between(min_radius, asteroid->radius);
    asteroid->vertices[54] = (int) rand_between(min_radius, asteroid->radius);

    asteroid->radius = (int) fmax(asteroid->vertices[0], fmax(asteroid->vertices[18], fmax(asteroid->vertices[36], asteroid->vertices[54])));

    for (int i = 0; i < 4; i++) {
        double from = (double) asteroid->vertices[i * 18];
        double to = (double) asteroid->vertices[i < 3 ? i * 18 + 18 : 0];
        double delta = (to - from) / 17.0;
        for (int j = 1; j < 18; j++) {
            from += delta;
            asteroid->vertices[i * 18 + j] = (int) rand_between(from * 0.99, from * 1.02);
            asteroid->radius = (int) fmax(asteroid->radius, asteroid->vertices[i * 18 + j]);
        }
    }
}

void game_init_world(World *world)
{
    world->num_asteroids = 0;

    int grid_size = 512;
    int grid_sections = 32;
    int half_grid = (int) (grid_size * grid_sections * 0.5);

    for (int gx = 0; gx < grid_sections; ++gx) {
        for (int gy = 0; gy < grid_sections; ++gy) {
            Asteroid *asteroid = malloc(sizeof(Asteroid));
            init_asteroid(asteroid);
            asteroid->transform = (Transform) {
                .position = {
                    .x = rand_between(gx * grid_size - half_grid + asteroid->radius, gx * grid_size - half_grid - asteroid->radius + grid_size),
                    .y = rand_between(gy * grid_size - half_grid + asteroid->radius, gy * grid_size - half_grid - asteroid->radius + grid_size)
                },
                .rotation = 0.0,
            };
            world->asteroids[world->num_asteroids++] = asteroid;
        }
    }

    for (int t = 0; t < 32; t++) {
        world->torpedoes[t] = NULL;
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
    player->state = SPACESHIP_STATE_FREE;
    player->torpedo_reload_timer = 0.0;

    world->player = player;
}

static void get_spaceship_vertices(Vec2i *vertices, Spaceship *spaceship)
{
    vertices[0] = vec2i_rotate((Vec2i) {16, 0}, spaceship->transform.rotation);
    vertices[1] = vec2i_rotate((Vec2i) {-16, 8}, spaceship->transform.rotation);
    vertices[2] = vec2i_rotate((Vec2i) {-16, -8}, spaceship->transform.rotation);
}

static int player_intersects_asteroid(Spaceship *player, Asteroid *asteroid)
{
    Vec2i spaceship_vertices[3];
    get_spaceship_vertices(spaceship_vertices, player);

    Vec2 v0 = {(double) spaceship_vertices[0].x, (double) spaceship_vertices[0].y};
    Vec2 v1 = {(double) spaceship_vertices[1].x, (double) spaceship_vertices[1].y};
    Vec2 v2 = {(double) spaceship_vertices[2].x, (double) spaceship_vertices[2].y};

    Vec2 asteroid_relative_position = vec2_subtract(asteroid->transform.position, player->transform.position);

    Vec2 vector_to_player = vec2_subtract(player->transform.position, asteroid->transform.position);
    double angle_to_player = vec2_angle(vector_to_player) * RAD2DEG;
    if (angle_to_player < 0.0) angle_to_player += 360.0;
    int closest_asteroid_vertice_index = (int) clamp(angle_to_player / 5, 0.0, 71.0);

    int closest_asteroid_radius = asteroid->vertices[closest_asteroid_vertice_index];

    if (vec2_distance(asteroid_relative_position, v0) < closest_asteroid_radius) return 1;
    if (vec2_distance(asteroid_relative_position, v1) < closest_asteroid_radius) return 1;
    if (vec2_distance(asteroid_relative_position, v2) < closest_asteroid_radius) return 1;

    return 0;
}

static void fire_torpedo(World *world, Spaceship *spaceship)
{
    if (world->player->torpedo_reload_timer > EPSILON)
        return;

    world->player->torpedo_reload_timer = TORPEDO_RELOAD_TIME;

    for (int t = 0; t < 32; t++) {
        if (world->torpedoes[t] != NULL)
            continue;

        Torpedo *torpedo = malloc(sizeof(Torpedo));
        torpedo->transform = spaceship->transform;
        Vec2 torpedo_velocity = vec2_rotate((Vec2) {.x = 200.0, .y = 0.0}, spaceship->transform.rotation);
        torpedo->velocity = vec2_add(spaceship->velocity, torpedo_velocity);
        torpedo->timer = 0.0;
        world->torpedoes[t] = torpedo;
        break;
    }
}

void game_update_world(World *world, double delta_time)
{
    if (world->player->state != SPACESHIP_STATE_FREE)
        return;

    if (world->player->torpedo_reload_timer > 0.0) {
        world->player->torpedo_reload_timer -= delta_time;
        world->player->torpedo_reload_timer = fmax(world->player->torpedo_reload_timer, 0.0);
    }

    for (int t = 0; t < 32; t++) {
        if (world->torpedoes[t] == NULL)
            continue;

        world->torpedoes[t]->timer += delta_time;

        if (world->torpedoes[t]->timer > TORPEDO_FLIGHT_TIME) {
            free(world->torpedoes[t]);
            world->torpedoes[t] = NULL;
            continue;
        }

        world->torpedoes[t]->transform.position = vec2_add(world->torpedoes[t]->transform.position, vec2_multiply(world->torpedoes[t]->velocity, delta_time));
    }

    if (world->player->controls.input_fire) {
        fire_torpedo(world, world->player);
    }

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

    for (int a = 0; a < world->num_asteroids; ++a) {
        Asteroid *asteroid = world->asteroids[a];

        if (!world->asteroids[a]->visible)
            continue;

        if (vec2_distance(world->player->transform.position, asteroid->transform.position) > asteroid->radius + PLAYER_RADIUS)
            continue;

        if (!player_intersects_asteroid(world->player, asteroid))
            continue;

        world->player->state = SPACESHIP_STATE_EXPLOSION;
    }
}

void game_draw_world(World *world, Screen *screen)
{
    Vec2i offset = {
        .x = (int) -world->player->transform.position.x + screen->width_2,
        .y = (int) -world->player->transform.position.y + screen->height_2,
    };

    for (int a = 0; a < world->num_asteroids; ++a) {
        Asteroid *asteroid = world->asteroids[a];
        asteroid->visible = 0;

        int position_x = (int) asteroid->transform.position.x + offset.x;
        int position_y = (int) asteroid->transform.position.y + offset.y;

        if (position_x + asteroid->radius < 0 || position_x - asteroid->radius > screen->width)
            continue;

        if (position_y + asteroid->radius < 0 || position_y - asteroid->radius > screen->height)
            continue;

        asteroid->visible = 1;

        int vx_prev = (int) (asteroid->vertices[71] * cos(355 * DEG2RAD));
        int vy_prev = (int) (asteroid->vertices[71] * sin(355 * DEG2RAD));

        for (int deg = 0, v = 0; deg < 360; deg += 5, v++) {
            int vx = (int) (asteroid->vertices[v] * cos(deg * DEG2RAD));
            int vy = (int) (asteroid->vertices[v] * sin(deg * DEG2RAD));
            render_line(
                screen,
                (Vec2i) {(int) asteroid->transform.position.x + offset.x + vx_prev, (int) asteroid->transform.position.y + offset.y + vy_prev},
                (Vec2i) {(int) asteroid->transform.position.x + offset.x + vx, (int) asteroid->transform.position.y + offset.y + vy},
                0x999988
            );
            vx_prev = vx;
            vy_prev = vy;
        }
    }

    for (int t = 0; t < 32; t++) {
        if (world->torpedoes[t] == NULL)
            continue;

        Torpedo *torpedo = world->torpedoes[t];

        Vec2i position = {
            .x = (int) torpedo->transform.position.x + offset.x,
            .y = (int) torpedo->transform.position.y + offset.y,
        };

        Vec2i p1 = vec2i_rotate((Vec2i) {-4, 0}, torpedo->transform.rotation);
        Vec2i p2 = vec2i_rotate((Vec2i) {4, 0}, torpedo->transform.rotation);

        render_line(screen, vec2i_add(p1, position), vec2i_add(p2, position), 0xff0000);
    }

    uint32_t spaceship_color = world->player->state == SPACESHIP_STATE_FREE ? 0xffffff : 0xff0000;

    Vec2i vertices[3];
    get_spaceship_vertices(vertices, world->player);

    Vec2i position = {
        .x = screen->width_2,
        .y = screen->height_2,
    };

    render_line(screen, vec2i_add(vertices[0], position), vec2i_add(vertices[1], position), spaceship_color);
    render_line(screen, vec2i_add(vertices[1], position), vec2i_add(vertices[2], position), spaceship_color);
    render_line(screen, vec2i_add(vertices[2], position), vec2i_add(vertices[0], position), spaceship_color);

    if (world->player->controls.current_thrust > 0.0 && world->player->state == SPACESHIP_STATE_FREE) {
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

    if (keys[32])
        world->player->controls.input_fire = 1;
    else
        world->player->controls.input_fire = 0;
}
