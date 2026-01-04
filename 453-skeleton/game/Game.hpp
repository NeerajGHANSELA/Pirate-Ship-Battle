//
// Created by mohammad on 27/01/25.
// Updated by jeffrey on 30/09/25
//

#pragma once

#include "../ShaderProgram.h"
#include "../AssetPath.h"
#include "../Window.h"
#include "../Geometry.h"
#include "../Texture.h"

#include "Time.hpp"
#include "InputManager.hpp"
#include "SpriteQuad.hpp"

struct PirateShip
{
    glm::vec3 position;
    float heading_direction_rad; // 0 -> facing right, pi -> facing left
    float life;
    std::string spawn_side;        // "left" or "right"
    std::string heading_direction; // "left" or "right"
    bool destroyed = false;
    float destruction_timer = 0.f;
};

struct Cannonball
{
    glm::vec3 position;
    glm::vec2 direction;
    float heading_direction_rad;
    float lifetime;
    float collision_radius = 0.05f;
    bool is_cannonball_active = false;
};

struct Crocodile
{
    glm::vec3 position;          // position of the crocodile
    float heading_direction_rad; // direction the crocodile is facing
    float radius = 0.16f;        // radius from the center of the ship to the crocodile.
    glm::vec3 ship_position;     // position of the ship around which the crocodile is rotating
};

class Game
{
public:
    // Configures the game and data
    Game();

    // Executes the game
    void Run();

    // Cleans up the game and data
    ~Game();

    // Delete copy constructor and copy assignment operator (Rule of 3)
    Game(const Game &) = delete;            // Copy constructor
    Game &operator=(const Game &) = delete; // Copy assignment

private:
    // Process game logic
    void Update(float deltaTime);

    // Render assests
    void RenderObjects();

    void RenderImGui();

    void ResetGame();

    // Create all the pirate ships and store them into a vector pirate_ships. They are not rendered yet.
    void CreatePirateShips();

    bool CollisionCheck(glm::vec3 position1, float pos1_radius, glm::vec3 position2, float pos2_radius);

    void CreateCannonball();

    void ExplosionEffect(glm::ivec2 explosion_dimensions, std::unique_ptr<Texture> *explosion_texture, glm::vec3 position);

    // Function to create 4 crocodiles.
    // Position: position around which the crocodiles will be created.
    void CreateCrocodiles(glm::vec3 position);

    // Unless explicitly stated in the doc, you may change these. You many (and encouraged!) to add more

    // Ship Constants
    static constexpr float ship_movement_speed_ndc_per_sec = 0.4f;
    static constexpr float ship_rotation_speed_rad_per_sec = 6.0f;
    static constexpr float croc_rotation_speed_rad_per_sec = 1.5f;

    // Player Ship Constants
    static constexpr int player_start_health = 4;

    // Enemy Ship Constants
    static constexpr int number_of_pirateships = 10; // was 8, I changed it to 10

    // Cannonball Constants
    static constexpr float cannon_reload_time_sec = 0.5f;
    static constexpr float cannonball_movement_speed_ndc_per_sec = 3.0f;
    static constexpr float cannonball_player_col_cooldown_time_sec = 0.1f;

    // Crocodile Constants
    static constexpr float crocodile_rotation_speed_rad_per_sec = 6.0f;

    // System References
    std::shared_ptr<AssetPath> asset_path;
    std::shared_ptr<Time> time;

    // Context management and rendering
    std::unique_ptr<Window> window;
    std::shared_ptr<InputManager> input_manager;
    std::unique_ptr<ShaderProgram> basic_shader;
    std::unique_ptr<GPU_Geometry> modifiable_geom; // DONT USE THIS (OR SIMILAR ADDED) FOR PART IV
    // std::unique_ptr<GPU_Geometry> enemy_geom;
    std::unique_ptr<SpriteQuad> sprite_quad; // MUST USE THIS FOR PART IV

    // Textures
    // Player textures
    std::unique_ptr<Texture> player_health_4;
    std::unique_ptr<Texture> player_health_3;
    std::unique_ptr<Texture> player_health_2;
    std::unique_ptr<Texture> player_health_1;
    std::unique_ptr<Texture> player_health_0;
    std::unique_ptr<Texture> first_explosion;
    std::unique_ptr<Texture> second_explosion;
    std::unique_ptr<Texture> third_explosion;
    std::unique_ptr<Texture> destroyed_ship;

    // Enemy textures
    std::unique_ptr<Texture> enemy_texture;
    std::unique_ptr<Texture> enemy_destroyed_texture;

    // Cannonball Texture
    std::unique_ptr<Texture> cannonball_texture;

    // Crocodile Texture
    std::unique_ptr<Texture> crocodile_texture;

    // Game variables
    int score = 0;
    int health = 4;
    float player_rotation_rad = 0.0f;
    glm::vec3 player_position{0.f, 0.f, 0.f};
    bool player_ship_destroyed = false;
    bool player_won = false;

    // explosion animation timer
    float explosion_timer = 0.f;                             // keeps track of the explotion animation
    float first_explosion_end = 0.1f;                        // time taken to end the first explotion animation.
    float second_explosion_end = first_explosion_end + 0.2f; // time taken to end the second explotion animation.
    float third_explosion_end = second_explosion_end + 0.3f; // time take to end the third exploation animation.

    // Collision radii
    float player_collision_radius = 0.07f;
    float pirate_ship_collision_radius = 0.07f;

    // Pirate ships vairables
    std::vector<PirateShip> pirate_ships;                                                                     // create a vector where each index represents a pirate ship
    std::vector<float> spawn_y_positions = {-0.9f, -0.7f, -0.5f, -0.3f, -0.1f, 0.1f, 0.3f, 0.5f, 0.7f, 0.9f}; // possible y positions for spawning pirate ships
    int spawn_y_positions_length = spawn_y_positions.size();
    float pirate_ship_spawn_x_left = -1.2f; // spawn position on the left side of the screen.
    float pirate_ship_spawn_x_right = 1.2f; //
    float pirate_ship_min_x_position = -1.2f;
    float pirate_ship_max_x_position = 1.2f;

    float pirate_first_explosion_end = 0.1f;
    float pirate_second_explosion_end = pirate_first_explosion_end + 0.1f;
    float pirate_third_explosion_end = pirate_second_explosion_end + 0.1f;

    // Cannonballs variables
    float cannon_reload_timer = cannon_reload_time_sec; // timer to track the cannon reload time. Starts ready to be fired.
    Cannonball cannonball;

    // Crocodiles variables
    std::vector<Crocodile> crocodiles; // vector of size 4.
};
