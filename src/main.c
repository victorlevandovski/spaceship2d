#include <stdlib.h>
#include <stdio.h>

#include "lib/fenster_ext.h"

#include "game.h"

#define SCREEN_W 1080
#define SCREEN_H 1080

#define MAX_FPS 60.0
#define FRAME_MS (1000.0 / MAX_FPS)

int main()
{
    uint32_t *buf = malloc(SCREEN_W * SCREEN_H * sizeof(uint32_t));
    struct fenster f = { .title = "spaceship2d", .width = SCREEN_W, .height = SCREEN_H, .buf = buf };
    fenster_open(&f);

    Screen screen;
    screen.buffer = f.buf;
    screen.width = SCREEN_W;
    screen.height = SCREEN_H;
    screen.width_2 = SCREEN_W / 2;
    screen.height_2 = SCREEN_H / 2;

    World *world = malloc(sizeof(World));
    game_init_world(world);

    int accu = 0;
    int64_t last = 0;
    int64_t prev = fenster_time();
    char label_fps[32];
    char label_stats[64];
    char label_debug[128];

    while (fenster_loop(&f) == 0) {
        int64_t now = fenster_time();
        double delta_time = (double) (now - prev) * 0.001;

        if (f.keys[27])
            break;

        game_process_input(world, f.keys);
        game_update_world(world, delta_time);

        memset(f.buf, 0, f.width * f.height * sizeof(uint32_t));
        game_draw_world(world, &screen);

        fenster_text(&f, 8, 8, label_fps, 2, 0x666666);

        if (now - last > 999) {
            last = now;
            snprintf(label_fps, sizeof(label_fps), "FPS: %d", accu);
            accu = 0;
        }

        // if (now - prev < FRAME_MS) {
        //     fenster_sleep(FRAME_MS - (now - prev));
        // }

        accu += 1;
        prev = now;
    }
    
    fenster_close(&f);
    free(buf);
    
    return 0;
}
