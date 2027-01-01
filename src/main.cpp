#include "maploader.h"
#include "raylib.h"
#include "raymath.h"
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

enum ENTITY_STATE
{
    IDLE,
    WALKING,
    ATTACKING,
    DEAD
};

enum GAME_STATE
{
    RUNNING,
    PAUSED,
    GAME_OVER,
    EXITING
};

struct SpriteAnimation
{
    Vector2 position;
    int current_frame;
    int frame_count;
    float frame_time;
    float animation_timer;
};

struct Entity
{
    Vector2 position;
    Vector2 direction;
    Texture2D texture;
    SpriteAnimation animation;
    ENTITY_STATE state;
    float width;
    float height;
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
    const u16 targetFPS = 144;
    const u16 screen_width = 1366;
    const u16 screen_height = 768;
    const u16 background_width = 1920;
    const u16 background_height = 1664;
    const u16 half_width = 683;
    const u16 half_height = 384;

    InitWindow(screen_width, screen_height, "Slash");
    SetTargetFPS(targetFPS);

    Camera2D camera;
    camera.rotation = 0.0f;
    camera.offset = {half_width, half_height};
    camera.zoom = 2.0f;

    /* Player Stuff */
    Entity player = {.position = {half_width, half_height}, .width = 16, .height = 16, .speed = 128.0f, .health = 3};
    player.state = IDLE;

    Texture2D player_idle_animation = LoadTexture("assets/entities/units/knight/knight_idle.png");
    Texture2D player_walk_animation = LoadTexture("assets/entities/units/knight/knight_walk.png");
    Texture2D player_attack_animation = LoadTexture("assets/entities/units/knight/knight_attack-01.png");
    Texture2D player_death_animation = LoadTexture("assets/entities/units/knight/knight_death.png");
    player.texture = player_idle_animation;

    player.animation = {player.position, 0, 6, 0.12f, 0.0f};
    float frame_width = (float)player.texture.width / player.animation.frame_count;
    float frame_height = (float)player.texture.height;
    float art_scale = 2.0f;

    /* Enemy Stuff */
    Entity enemy = {.position = {100, 100}, .width = 32, .height = 64, .speed = 16.0f, .health = 1};

    Texture2D tileset_buildings = LoadTexture("assets/maps/buildings.png");
    Texture2D tileset_terrain = LoadTexture("assets/maps/terrain.png");
    TileMap tilemap_background = LoadCSVMap("assets/maps/castleville_background.csv", 32);
    TileMap tilemap_midground = LoadCSVMap("assets/maps/castleville_midground.csv", 32);
    TileMap tilemap_foreground = LoadCSVMap("assets/maps/castleville_foreground.csv", 32);

    //--------------------------------------------------------------------------------------
    //
    // Main game loop
    while (!WindowShouldClose()) // Detect window close button or ESC key
    {
        float delta_time = GetFrameTime();
        // Start Draw
        //----------------------------------------------------------------------------------
        //

        if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))
        {
            player.state = WALKING;
            player.position.y -= player.speed * delta_time;
        }

        if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))
        {
            player.state = WALKING;
            player.position.x -= player.speed * delta_time;
        }

        if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))
        {
            player.state = WALKING;
            player.position.y += player.speed * delta_time;
        }

        if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT))
        {
            player.state = WALKING;
            player.position.x += player.speed * delta_time;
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
            player.state = ATTACKING;
            player.animation.current_frame = 0;
            // Tells us what direction the player is facing
            player.direction = Vector2Subtract(GetMousePosition(), player.position);

            // Get distance from player to enemy
            Vector2 enemy_player_distance_vector = Vector2Subtract(enemy.position, player.position);

            // Normalise the distance so you get only the angle
            Vector2 enemy_player_distance_normal_vector = Vector2Normalize(enemy_player_distance_vector);

            // the dot product gives the cosine of the angle between the player and the enemy
            // 1 means dead ahead (0deg), 0 means exactly sideways (90deg), −1 means directly behind (180deg).
            float dot_product = Vector2DotProduct(player.direction, enemy_player_distance_normal_vector);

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
            player.position.x = half_width;
            player.position.y = half_height;
            player.health--;
            enemy.health = 1;
        }

        camera.target = player.position;
        camera.target.x = Clamp(camera.target.x, half_width, background_width - half_width);
        camera.target.y = Clamp(camera.target.y, half_height, background_height - half_height);

        if (player.state == IDLE || player.state == WALKING)
        {
            // increase animation according to delta_time so that animation speed isnt tied to framerate
            player.animation.animation_timer += delta_time;
            // advance frame according to the frame time
            if (player.animation.animation_timer >= player.animation.frame_time)
            {
                // reset animation timer
                player.animation.animation_timer = 0;
                // advance current frame
                player.animation.current_frame++;
                // wrap the frames around using modulo
                player.animation.current_frame = player.animation.current_frame % player.animation.frame_count;
            }
        }
        else if (player.state == ATTACKING)
        {
            // increase animation according to delta_time so that animation speed isnt tied to framerate
            player.animation.animation_timer += delta_time;
            // advance frame according to the frame time
            if (player.animation.animation_timer >= player.animation.frame_time)
            {
                // reset animation timer
                player.animation.animation_timer = 0;
                player.animation.current_frame++;
                if (player.animation.current_frame == player.animation.frame_count) player.state = IDLE;
                // advance current frame
            }
        }
        else
        {
            // increase animation according to delta_time so that animation speed isnt tied to framerate
            player.animation.animation_timer += delta_time;
            // advance frame according to the frame time
            if (player.animation.animation_timer >= player.animation.frame_time)
            {
                // reset animation timer
                player.animation.animation_timer = 0;
                // advance current frame
                player.animation.current_frame++;
                if (player.animation.current_frame == player.animation.frame_count) break;
            }
        }
        Rectangle animation_source_rectangle = {player.animation.current_frame * frame_width, 0.0f, frame_width,
                                                frame_height};
        Rectangle animation_destination_rectanlge = {player.position.x, player.position.y, (frame_width * art_scale),
                                                     (frame_width * art_scale)};
        Vector2 origin = {(frame_width * art_scale) / 2.0f, (frame_height * art_scale) / 2.0f};

        if (!(IsKeyDown(KEY_W) || IsKeyDown(KEY_A) || IsKeyDown(KEY_S) || IsKeyDown(KEY_D) || IsKeyDown(KEY_UP) ||
              IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_RIGHT)) &&
            player.state != ATTACKING)

        {

            player.state = IDLE;
        }

        printf("X: %f, Y: %f\n", player.position.x, player.position.y);

        if (player.position.x >= 1562)
        {
            player.position.x = 1562;
        }
        else if (player.position.x <= 364)
        {
            player.position.x = 364;
        }

        if (player.position.y >= 1454)
        {
            player.position.y = 1454;
        }
        else if (player.position.y <= 217)
        {
            player.position.y = 217;
        }
        BeginDrawing();

        BeginMode2D(camera);

        /* Close game on player death */
        if (player.health <= 0)
        {
            EndDrawing();
            CloseWindow();
            return 0;
        }

        if (enemy.health > 0)
        {
            DrawRectangle(enemy.position.x, enemy.position.y, enemy.width, enemy.height, BLUE);
        }

        DrawTileMap(tilemap_background, tileset_terrain);
        ClearBackground(BLACK);
        switch (player.state)
        {
            case IDLE:
                DrawTexturePro(player_idle_animation, animation_source_rectangle, animation_destination_rectanlge,
                               origin, 0.0f, WHITE);
                break;
            case WALKING:
                DrawTexturePro(player_walk_animation, animation_source_rectangle, animation_destination_rectanlge,
                               origin, 0.0f, WHITE);
                break;
            case ATTACKING:
                DrawTexturePro(player_attack_animation, animation_source_rectangle, animation_destination_rectanlge,
                               origin, 0.0f, WHITE);
                break;
            case DEAD:
                DrawTexturePro(player_death_animation, animation_source_rectangle, animation_destination_rectanlge,
                               origin, 0.0f, WHITE);
                break;
            default:
                DrawTexturePro(player_idle_animation, animation_source_rectangle, animation_destination_rectanlge,
                               origin, 0.0f, WHITE);
        }
        DrawTileMap(tilemap_midground, tileset_buildings);
        DrawTileMap(tilemap_foreground, tileset_terrain);

        // End Draw
        //----------------------------------------------------------------------------------
        //
        EndMode2D();
        EndDrawing();
        //----------------------------------------------------------------------------------
    }
    // De-Initialization
    //--------------------------------------------------------------------------------------
    UnloadTexture(player_attack_animation);
    UnloadTexture(player_walk_animation);
    UnloadTexture(player_idle_animation);
    UnloadTexture(player_death_animation);
    UnloadTexture(tileset_buildings);
    UnloadTexture(tileset_terrain);
    CloseWindow(); // Close window and OpenGL context
    //--------------------------------------------------------------------------------------

    return 0;
}
