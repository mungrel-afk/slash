#include "raylib.h"
#include "raymath.h"
#include "maploader.h"
#include <cmath>
#include <cstdint>
#include <cstdio>
using namespace std;

typedef int8_t i8;
typedef int16_t i16;
typedef int32_t i32;
typedef int64_t i64;

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

struct Entity
{
    Vector2 position_vector;
    Vector2 direction_vector;
    int width;
    int height;
    float speed;
    int health;
    int attack_range = 128;
    float attack_arc = 120.00;
};

float Interpolate(float goal, float current, float interpolant)
{
    float difference = goal - current;
    if (difference > interpolant) return current + interpolant;
    if (difference < -interpolant) return current - interpolant;
    return goal;
}

float SquareFloat(float x) { return x * x; }

int main()
{
    // Initialization
    //--------------------------------------------------------------------------------------
    const u16 screenWidth = 1366;
    const u16 screenHeight = 768;
    const u16 half_width = 683;
    const u16 half_height = 384;
    InitWindow(screenWidth, screenHeight, "Slash");
    int targetFPS = 144;
    SetTargetFPS(targetFPS);
    Camera2D camera;

    /* Player Stuff */
    Entity player = {.position_vector = {half_width, half_height},
                     .width = 32,
                     .height = 32,
                     .speed = 128.0f,
                     .health = 3};

    Entity enemy = {.position_vector = {100, 100}, .width = 32, .height = 64, .speed = 16.0f, .health = 1};

    camera.rotation = 0.0f;
    camera.offset = {half_width, half_height};
    camera.zoom = 2.0f;

    Texture2D tileset_texture = LoadTexture("assets/Castle.png");
    TileMap tilemap_background = load_csv_map("assets/facele_background.csv", 32);
    TileMap tilemap_midground = load_csv_map("assets/facele_midground.csv", 32);
    TileMap tilemap_foreground = load_csv_map("assets/facele_foreground.csv", 32);

    //--------------------------------------------------------------------------------------
    //
    // Main game loop
    while (!WindowShouldClose()) // Detect window close button or ESC key
    {
        float deltaTime = GetFrameTime();
        // Draw
        //----------------------------------------------------------------------------------
        //
        camera.target = player.position_vector;

        if (IsKeyDown(KEY_W))
        {
            player.position_vector.y -= player.speed * deltaTime;
        }
        if (IsKeyDown(KEY_A))
        {
            player.position_vector.x -= player.speed * deltaTime;
        }
        if (IsKeyDown(KEY_S))
        {
            player.position_vector.y += player.speed * deltaTime;
        }
        if (IsKeyDown(KEY_D))
        {
            player.position_vector.x += player.speed * deltaTime;
        }
        if (IsKeyDown(KEY_LEFT_SHIFT))
        {
            player.speed = 256.0f;
        }
        else
        {
            player.speed = 128.0f;
        }

        /* Attack
         * The main idea for an Attack is that the player creates a hitbox in the direction they're facing then when
         * that hitbox overlaps with the enemies hurtbox it substracts some amount of health */
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        {
            // Tells us what direction the player is facing
            player.direction_vector = Vector2Subtract(GetMousePosition(), player.position_vector);

            // Get distance from player to enemy
            Vector2 enemy_player_distance_vector = Vector2Subtract(enemy.position_vector, player.position_vector);

            // Normalise the distance so you get only the angle
            Vector2 enemy_player_distance_normal_vector = Vector2Normalize(enemy_player_distance_vector);

            // the dot product gives the cosine of the angle between the player and the enemy
            // 1 means dead ahead (0deg), 0 means exactly sideways (90deg), −1 means directly behind (180deg).
            float dot_product = Vector2DotProduct(player.direction_vector, enemy_player_distance_normal_vector);

            // Checks if the cosine of the angle is greater than or equal to the players arc swing angle in degrees
            // divided by 2 The reason for the divide is because you want to check for either side of the players
            // direction vector
            //
            //       /
            //      /
            //     / 60deg top half
            //   P --->                  [120deg swing]
            //     \ 60deg bottom half
            //      \
            //       \
            //
            if (dot_product >= cos(player.attack_arc / 2))
            {
                if (Vector2LengthSqr(enemy_player_distance_vector) <= SquareFloat(player.attack_range))
                {
                    enemy.health--;
                }
            }
        }

        if (IsKeyPressed(KEY_R))
        {
            player.position_vector.x = screenWidth / 2;
            player.position_vector.y = screenHeight / 2;
            player.health--;
            enemy.health = 1;
        }

        BeginDrawing();
        BeginMode2D(camera);

        draw_tile_map(tilemap_background, tileset_texture);
        draw_tile_map(tilemap_midground, tileset_texture);
        draw_tile_map(tilemap_foreground, tileset_texture);

        /* Close game on player death */
        if (player.health <= 0)
        {
            EndDrawing();
            CloseWindow();
            return 0;
        }

        DrawRectangle(player.position_vector.x, player.position_vector.y, player.width, player.height, WHITE);

        if (enemy.health > 0)
        {
            DrawRectangle(enemy.position_vector.x, enemy.position_vector.y, enemy.width, enemy.height, BLUE);
        }

        ClearBackground(BLACK);
        EndMode2D();
        EndDrawing();
        //----------------------------------------------------------------------------------
    }
    // De-Initialization
    //--------------------------------------------------------------------------------------
    CloseWindow(); // Close window and OpenGL context
    //--------------------------------------------------------------------------------------

    return 0;
}
