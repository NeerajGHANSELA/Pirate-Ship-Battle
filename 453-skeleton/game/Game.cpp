//
// Created by mohammad on 29/01/25.
//

#include "Game.hpp"

#include "../GLDebug.h"
#include "../Log.h"

#include <functional>

#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>
#include "InputManager.hpp"

#include <cmath>
#include <ctime>
#include <glm/gtc/type_ptr.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
//======================================================================================================================

Game::Game()
{
    asset_path = AssetPath::Instance();
    time = Time::Instance();

    glfwWindowHint(GLFW_SAMPLES, 32);
    window = std::make_unique<Window>(800, 800, "Pirate ship game");

    // ImGui setup
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window->getGLFWwindow(), false);
    ImGui_ImplOpenGL3_Init("#version 330 core");

    glEnable(GL_MULTISAMPLE);
    int samples = 0;
    glGetIntegerv(GL_SAMPLES, &samples);
    Log::info("MSAA Samples: {0}", samples);

    GLDebug::enable(); // ON Submission you may comments this out to avoid unnecessary prints to the console

    // Initializing shaders
    basic_shader = std::make_unique<ShaderProgram>(
        asset_path->Get("shaders/basic.vert"),
        asset_path->Get("shaders/basic.frag"));

    input_manager = std::make_shared<InputManager>(*window);
    window->setCallbacks(input_manager);

    // Part IV
    sprite_quad = std::make_unique<SpriteQuad>();

    // Textures
    // Player's ship textures
    player_health_4 = std::make_unique<Texture>(asset_path->Get("textures/sprites/ships/ship (6).png"), GL_NEAREST); // unique pointer to the player texture

    player_health_3 = std::make_unique<Texture>(asset_path->Get("textures/sprites/ships/ship (6).png"), GL_NEAREST);

    player_health_2 = std::make_unique<Texture>(asset_path->Get("textures/sprites/ships/ship (12).png"), GL_NEAREST);

    player_health_1 = std::make_unique<Texture>(asset_path->Get("textures/sprites/ships/ship (18).png"), GL_NEAREST);

    player_health_0 = std::make_unique<Texture>(asset_path->Get("textures/sprites/ships/ship (22).png"), GL_NEAREST);

    first_explosion = std::make_unique<Texture>(asset_path->Get("textures/sprites/effects/explosion3.png"), GL_NEAREST);

    second_explosion = std::make_unique<Texture>(asset_path->Get("textures/sprites/effects/explosion2.png"), GL_NEAREST);

    third_explosion = std::make_unique<Texture>(asset_path->Get("textures/sprites/effects/explosion1.png"), GL_NEAREST);

    destroyed_ship = std::make_unique<Texture>(asset_path->Get("textures/sprites/ships/ship (22).png"), GL_NEAREST);

    // Enemy ship textures.
    enemy_texture = std::make_unique<Texture>(asset_path->Get("textures/sprites/ships/ship (2).png"), GL_NEAREST);
    enemy_destroyed_texture = std::make_unique<Texture>(asset_path->Get("textures/sprites/ships/ship (20).png"), GL_NEAREST);
    cannonball_texture = std::make_unique<Texture>(asset_path->Get("textures/sprites/ship_parts/cannonBall.png"), GL_NEAREST);
    crocodile_texture = std::make_unique<Texture>(asset_path->Get("textures/sprites/crocodile.png"), GL_NEAREST);

    srand(static_cast<unsigned>(std::time(0))); // use the global time as seed for random generator

    // Create pirate ships and store them to the vector pirate_ships.
    CreatePirateShips();
}

//======================================================================================================================

Game::~Game()
{
    // ImGui cleanup
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

//======================================================================================================================

void Game::Run()
{
    while (!window->shouldClose())
    {
        glfwPollEvents(); // Propagate events to the callback class (InputManager)
        time->Update();

        Update(time->DeltaTimeSec());

        // Provided textures are not in sRGB, we will NOT turn it on
        // https://www.viewsonic.com/library/creative-work/srgb-vs-adobe-rgb-which-one-to-use/
        // glEnable(GL_FRAMEBUFFER_SRGB); // Expect Colour to be encoded in sRGB standard (as opposed to RGB)
        glClearColor(0.2f, 0.6f, 0.8f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); // Clear render screen (all zero) and depth (all max depth)

        RenderObjects();

        glDisable(GL_FRAMEBUFFER_SRGB); // disable sRGB for things like imgui (if used)

        // Starting the new ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        RenderImGui();

        ImGui::Render();                                        // Render the ImGui window
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData()); // Some middleware thing

        window->swapBuffers(); // Swap the buffers while displaying the previous
    }
}

//======================================================================================================================

void Game::Update(float const deltaTime)
{
    // Get the window from the window object
    GLFWwindow *window_ptr = window->getGLFWwindow();

    // If the 'R' key is pressed, reset the game
    if (glfwGetKey(window_ptr, GLFW_KEY_R) == GLFW_PRESS)
    {
        // Reset the game
        ResetGame();
        return;
    }

    // if the player ship is destroyed or player has won, stop the game.
    if (player_ship_destroyed || player_won)
    {
        if (player_ship_destroyed)
        {
            explosion_timer += deltaTime; // start the explosion timer.
        }
        return; // if the player ship is destroyed, do not process any more input
    }

    // Can only press right or left one at a time
    // If the left arrow is pressed, rotate the ship counter-clockwise.
    if (glfwGetKey(window_ptr, GLFW_KEY_LEFT) == GLFW_PRESS)
    {
        player_rotation_rad += ship_rotation_speed_rad_per_sec * deltaTime; // theta = angular_speed * deltaTime
    }
    // If the right arrow is pressed, rotate the ship clockwise.
    else if (glfwGetKey(window_ptr, GLFW_KEY_RIGHT) == GLFW_PRESS)
    {
        player_rotation_rad -= ship_rotation_speed_rad_per_sec * deltaTime;
    }
    // Can only press up or down one at a time
    // If the up arrow key is pressed, move the ship forward in the direction it is facing.
    if (glfwGetKey(window_ptr, GLFW_KEY_UP) == GLFW_PRESS)
    {
        player_position += glm::vec3(
            ship_movement_speed_ndc_per_sec * deltaTime * std::cos(player_rotation_rad), // x-translation = speed * deltaTime * cos(theta)
            ship_movement_speed_ndc_per_sec * deltaTime * std::sin(player_rotation_rad), // y-translation = speed * deltaTime * sin(theta)
            0.f);                                                                        // No translation in z-axis
    }
    // if the down arrow key is pressed, move the ship backward in the direction it is facing.
    else if (glfwGetKey(window_ptr, GLFW_KEY_DOWN) == GLFW_PRESS)
    {
        player_position -= glm::vec3(
            ship_movement_speed_ndc_per_sec * deltaTime * std::cos(player_rotation_rad),
            ship_movement_speed_ndc_per_sec * deltaTime * std::sin(player_rotation_rad),
            0.f);
    }

    cannon_reload_timer += deltaTime; // increment the timer

    // Cannonball cannonball;
    // If the space key is pressed, create a cannonball
    if (glfwGetKey(window_ptr, GLFW_KEY_SPACE) == GLFW_PRESS)
    {
        // if cannon_reload_timer is less than or equal to cannon_reload_time_sec, do not create a cannonball
        if (cannon_reload_timer >= cannon_reload_time_sec)
        {
            CreateCannonball();
            cannon_reload_timer = 0.f; // reset the timerc
        }
    }

    if (cannonball.is_cannonball_active)
    {
        // Check whether the cannonball has hit a pirate ship
        for (int i = 0; i < pirate_ships.size(); i++)
        {
            PirateShip &pirate_ship = pirate_ships[i];
            bool collision = CollisionCheck(cannonball.position, cannonball.collision_radius, pirate_ship.position, pirate_ship_collision_radius);

            if (collision)
            {
                // if the pirate ship has already been destroyed, skip the iteration
                if (pirate_ship.destroyed)
                {
                    cannonball.is_cannonball_active = false;
                    break;
                }
                else
                {
                    cannonball.is_cannonball_active = false; // cannonball has hit the ship -> disappear.

                    pirate_ship.life -= 1;
                    if (pirate_ship.life == 0)
                    {
                        pirate_ship.destroyed = true;
                        CreateCrocodiles(pirate_ship.position);
                    }

                    score += 1;
                    if (score == number_of_pirateships)
                    {
                        player_won = true;
                    }
                    break;
                }
            }
        }

        // if cannonball is active and none of the pirate ships have been hit. Check whether the player has been hit
        if (cannonball.is_cannonball_active)
        {
            bool collision = CollisionCheck(cannonball.position, cannonball.collision_radius, player_position, player_collision_radius);

            if (collision)
            {
                // decrease the health of the player by 1
                health -= 1;

                // remove the cannonball from the vector cannonballs
                cannonball.is_cannonball_active = false;

                // if the health of the player == 0, end the game
                if (health == 0)
                {
                    player_ship_destroyed = true;
                }
            }
        }

        // If the cannonball is still active, it has not it either the pirate ship or the player's ship.
        if (cannonball.is_cannonball_active)
        {
            cannonball.lifetime -= deltaTime;

            // check whether the cannonball has reached the end of the screen
            if (cannonball.position.y >= 1.f || cannonball.position.y <= -1.f)
            {
                // flip the y-direction of the cannonball
                cannonball.direction.y = -cannonball.direction.y;
            }
            else if (cannonball.position.x >= 1.f || cannonball.position.x <= -1.f)
            {
                // flip the x-direction of the cannonball
                cannonball.direction.x = -cannonball.direction.x;
            }
            cannonball.position += glm::vec3(
                cannonball_movement_speed_ndc_per_sec * deltaTime * cannonball.direction.x,
                cannonball_movement_speed_ndc_per_sec * deltaTime * cannonball.direction.y,
                0.f);

            cannonball.lifetime -= deltaTime;

            if (cannonball.lifetime <= 0.f)
            {
                cannonball.is_cannonball_active = false;
            }
        }
    }

    // Rotate the pirate ships when they reach the end of the screen
    for (int i = 0; i < pirate_ships.size(); i++)
    {
        PirateShip &pirate_ship = pirate_ships[i];

        float x_position = pirate_ship.position.x;

        if (pirate_ship.heading_direction == "right")
        {
            if (x_position >= pirate_ship_max_x_position)
            {
                // pirate ship has reached the right end of the screen
                // rotate its heading to the left end of the screen
                pirate_ship.heading_direction_rad = M_PI; // facing left
                pirate_ship.heading_direction = "left";
            }
        }
        else if (pirate_ship.heading_direction == "left")
        {
            if (x_position <= pirate_ship_min_x_position)
            {
                // pirate ship has reached the left end of the screen
                // rotate its heading to the right end of the screen
                pirate_ship.heading_direction_rad = 0.f; // facing right
                pirate_ship.heading_direction = "right";
            }
        }
    }

    // Pirate ships movement
    for (int i = 0; i < pirate_ships.size(); i++)
    {
        PirateShip &pirate_ship = pirate_ships[i];

        // If there is a collision between the player's and the pirate ship.
        bool collision = CollisionCheck(player_position, player_collision_radius, pirate_ship.position, pirate_ship_collision_radius);
        if (collision)
        {
            // if the pirate ship has already been destroyed, skip this iteration
            if (pirate_ship.destroyed)
            {
                continue;
            }
            else
            {
                // both take damage
                pirate_ship.life -= 1;
                health -= 1; // player takes damage and health decreases by 1

                // The pirate ship has been destroyed so change its texture to a destroyed ship texture
                if (pirate_ship.life == 0)
                {
                    // Remove the pirate ship from the pirate_ships vector
                    pirate_ship.destroyed = true;
                    CreateCrocodiles(pirate_ship.position); // create crocodiles around the destroyed pirate ship
                }

                // Check whether the player still has some health left
                if (health == 0)
                {
                    player_ship_destroyed = true;
                }
                else
                {
                    // Increase the score by 1 for destroying a pirate ship
                    score += 1;
                    if (score == number_of_pirateships)
                    {
                        player_won = true;
                    }
                }
                return;
            }
        }

        if (pirate_ship.destroyed)
        {
            continue; // skip movement for destroyed ships
        }
        else
        {
            // Move the pirate ship towards its heading direction
            if (pirate_ship.heading_direction == "left")
            {
                // Move the pirate to the right side of the screen.
                pirate_ship.position.x -= ship_movement_speed_ndc_per_sec * deltaTime * 1.f; // x-translation = speed * deltaTime * cos(0) = speed * deltaTime * 1
            }
            else
            {
                // Move the pirate to the left side of the screen.
                pirate_ship.position.x += ship_movement_speed_ndc_per_sec * deltaTime * 1.f; // x-translation = speed * deltaTime * cos(pi) = speed * deltaTime * -1
            }
        }
    }

    // Crocodiles movement
    float crocodile_rotation_rads = croc_rotation_speed_rad_per_sec * deltaTime;
    for (int i = 0; i < crocodiles.size(); i++)
    {
        Crocodile &crocodile = crocodiles[i];

        crocodile.heading_direction_rad -= crocodile_rotation_rads; // rotate clockwise
        crocodile.position = glm::vec3(
            crocodile.ship_position.x + crocodile.radius * std::cos(crocodile.heading_direction_rad),
            crocodile.ship_position.y + crocodile.radius * std::sin(crocodile.heading_direction_rad),
            0.f);
    }
}

//======================================================================================================================

void Game::ResetGame()
{
    player_position = glm::vec3(0.f, 0.f, 0.f); // reset the player's position to the center of the screen

    player_rotation_rad = 0.f; // reset the player's rotation to 0

    // reset the player's score and health
    score = 0;
    health = player_start_health;

    player_ship_destroyed = false; // reset the player ship destroyed flag

    player_won = false; // reset the player won flag

    pirate_ships.clear(); // remove all the pirate ships
    crocodiles.clear();

    cannonball.is_cannonball_active = false;

    explosion_timer = 0.f;

    CreatePirateShips(); // Create all the pirate ships again and store them into the vector pirate_ships.
}

//======================================================================================================================

void Game::CreatePirateShips()
{
    for (int i = 0; i < number_of_pirateships; i++)
    {
        PirateShip pirate_ship;

        // randomly choose the spawn side
        // 0 -> left
        // 1 -> right
        int spawn_side = rand() % 2;

        float spawn_y_position = spawn_y_positions[i];

        if (spawn_side == 0)
        {
            // spawn the pirate_ship from the left side of the screen
            pirate_ship.position = glm::vec3(pirate_ship_spawn_x_left, spawn_y_position, 0.f);
            pirate_ship.heading_direction_rad = 0.f; // facing right
            pirate_ship.life = 1;
            pirate_ship.spawn_side = "left";
            pirate_ship.heading_direction = "right";
        }
        else
        {
            // spawn the pirate_ship from the right side of the screen
            pirate_ship.position = glm::vec3(pirate_ship_spawn_x_right, spawn_y_position, 0.f);
            pirate_ship.heading_direction_rad = M_PI; // facing left
            pirate_ship.life = 1;
            pirate_ship.spawn_side = "right";
            pirate_ship.heading_direction = "left";
        }

        pirate_ships.push_back(pirate_ship); // add the new pirate ship to the vector
    }
}

//======================================================================================================================

// Position: Position of the destroyed pirate ship
void Game::CreateCrocodiles(glm::vec3 position)
{
    int max_number_of_crocodiles = 4;

    for (int i = 0; i < max_number_of_crocodiles; i++)
    {
        Crocodile crocodile;

        // Setting the position of the crocodile
        switch (i)
        {
        case 0: // Top crocodile
            crocodile.position = glm::vec3(
                position.x,
                position.y + crocodile.radius,
                0.f);
            crocodile.heading_direction_rad = 0.f; // facing right
            break;
        case 1: // right crocodile
            crocodile.position = glm::vec3(
                position.x + crocodile.radius,
                position.y,
                0.f);
            crocodile.heading_direction_rad = -(M_PI / 2.f); // facing down
            break;
        case 2: // bottom crocodile
            crocodile.position = glm::vec3(
                position.x,
                position.y - crocodile.radius,
                0.f);
            crocodile.heading_direction_rad = M_PI; // facing left
            break;
        case 3: // left crocodile
            crocodile.position = glm::vec3(
                position.x - crocodile.radius,
                position.y,
                0.f);
            crocodile.heading_direction_rad = M_PI / 2.f; // facing up
            break;
        }
        crocodile.ship_position = position; // store the ship position for reference
        crocodiles.push_back(crocodile);
    }
}

//======================================================================================================================

void Game::CreateCannonball()
{
    if (cannonball.is_cannonball_active)
    {
        return;
    }

    cannonball.heading_direction_rad = player_rotation_rad - (M_PI / 2.f); // 90 degrees to the right of the player ship.
    cannonball.position = player_position;
    cannonball.position = glm::vec3(
        cannonball.position.x + 0.2f * std::cos(cannonball.heading_direction_rad),
        cannonball.position.y + 0.2f * std::sin(cannonball.heading_direction_rad),
        0.f);

    cannonball.direction = glm::vec2(
        std::cos(cannonball.heading_direction_rad),
        std::sin(cannonball.heading_direction_rad));

    cannonball.lifetime = cannon_reload_time_sec; // lifetime of the cannonball

    cannonball.is_cannonball_active = true;
}

//======================================================================================================================

bool Game::CollisionCheck(glm::vec3 position1, float pos1_radius, glm::vec3 position2, float pos2_radius)
{
    float distance_x = position1.x - position2.x;
    float distance_y = position1.y - position2.y;
    float distance = std::sqrt((distance_x * distance_x) + (distance_y * distance_y));

    float collision_distance = pos1_radius + pos2_radius;
    if (distance <= collision_distance)
    {
        return true; // collision detected
    }
    else
    {
        return false; // no collision
    }
}

//======================================================================================================================

void Game::ExplosionEffect(glm::ivec2 explosion_dimensions, std::unique_ptr<Texture> *explosion_texture, glm::vec3 position)
{
    // Extracting the individual dimensions
    float explosion_dimen_x = static_cast<float>(explosion_dimensions.x);
    float explosion_dimen_y = static_cast<float>(explosion_dimensions.y);
    // Calculating the aspect ratio.
    float explosion_aspect_ratio = explosion_dimen_x / explosion_dimen_y;

    float explosion_scale_y = 0.1f;
    float explosion_scale_x = explosion_scale_y * explosion_aspect_ratio;

    glm::vec3 explosion_scaling(explosion_scale_x, explosion_scale_y, 1.f);
    glm::vec3 rotation_around_z_axis(0.0f, 0.0f, 1.0f);

    // Build a transformation matrix. Scale -> rotate -> translate
    // Translate the explosion to the player's position
    glm::mat4 transformation_matrix = glm::mat4(1.0f);
    transformation_matrix = glm::translate(transformation_matrix, position);
    transformation_matrix = glm::rotate(transformation_matrix, 0.f, rotation_around_z_axis);
    transformation_matrix = glm::scale(transformation_matrix, explosion_scaling);

    GLint loc = glGetUniformLocation(*basic_shader, "transformation_matrix");
    glUniformMatrix4fv(loc, 1, GL_FALSE, glm::value_ptr(transformation_matrix)); // set the values of the transformation_matrix uniform

    (*explosion_texture)->bind(); // bind the explosion texture
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

//======================================================================================================================

void Game::RenderObjects()
{
    basic_shader->use(); // Use "this" shader to render
    sprite_quad->bind(); // MUST USE THIS FOR PART IV

    // Render player
    {
        glm::ivec2 player_texture_dimensions;        // dimensions of the current player texture
        glm::ivec2 explosion_dimensions;             // dimensions of the explosion texture
        std::unique_ptr<Texture> *player_texture;    // pointer to the current player texture
        std::unique_ptr<Texture> *explosion_texture; // pointer to the explosion texture.

        // Get the dimensions of the player texture
        if (health == 4)
        {
            player_texture_dimensions = player_health_4->getDimensions();
            player_texture = &player_health_4;
        }
        else if (health == 3)
        {
            player_texture_dimensions = player_health_3->getDimensions();
            player_texture = &player_health_3;
        }
        else if (health == 2)
        {
            player_texture_dimensions = player_health_2->getDimensions();
            player_texture = &player_health_2;
        }
        else if (health == 1)
        {
            player_texture_dimensions = player_health_1->getDimensions();
            player_texture = &player_health_1;
        }
        else if (health == 0)
        {
            player_texture_dimensions = destroyed_ship->getDimensions();
            player_texture = &destroyed_ship;

            if (explosion_timer < first_explosion_end)
            {
                explosion_texture = &first_explosion;
            }
            else if (explosion_timer >= first_explosion_end && explosion_timer < second_explosion_end)
            {
                explosion_texture = &second_explosion;
            }
            else if (explosion_timer >= second_explosion_end && explosion_timer <= third_explosion_end)
            {
                explosion_texture = &third_explosion;
            }
            else
            {
                // explosion timer has passed its limit.
                explosion_texture = nullptr;
            }
        }

        // Extracting the individual dimensions
        float texture_dimen_x = static_cast<float>(player_texture_dimensions.x);
        float texture_dimen_y = static_cast<float>(player_texture_dimensions.y);

        // Calculating the aspect ratio.
        float aspect_ratio = texture_dimen_x / texture_dimen_y;

        // Set the players uniform transformation
        float player_scale_y = 0.08f;
        float player_scale_x = player_scale_y * aspect_ratio;

        glm::vec3 player_scaling(player_scale_x, player_scale_y, 1.f);
        glm::vec3 rotation_around_z_axis(0.0f, 0.0f, 1.0f);

        // Build a transformation matrix. Scale -> rotate -> translate
        // Used Chatgpt to know how to build a matrix.
        glm::mat4 transformation_matrix = glm::mat4(1.0f);
        transformation_matrix = glm::translate(transformation_matrix, player_position);
        transformation_matrix = glm::rotate(transformation_matrix, player_rotation_rad, rotation_around_z_axis);
        transformation_matrix = glm::scale(transformation_matrix, player_scaling);

        GLint loc = glGetUniformLocation(*basic_shader, "transformation_matrix");    // Get the location of the transformation_matrix uniform from the shader program.
        glUniformMatrix4fv(loc, 1, GL_FALSE, glm::value_ptr(transformation_matrix)); // set the values of the transformation_matrix uniform

        (*player_texture)->bind(); // Deferencing the pointer to get the texture and binding the current player texture
        glDrawArrays(GL_TRIANGLES, 0, 6);

        // Rendering the explosion once the ship is destroyed
        if (health == 0)
        {
            if (explosion_texture != nullptr)
            {
                explosion_dimensions = (*explosion_texture)->getDimensions();
                ExplosionEffect(explosion_dimensions, explosion_texture, player_position);
            }
        }
    }

    // Render enemy
    {
        std::unique_ptr<Texture> *explosion_texture; // pointer to the explosion texture.
        glm::ivec2 explosion_dimensions;             // dimensions of the explosion texture

        for (int i = 0; i < pirate_ships.size(); i++)
        {
            // Render all the pirate ships

            // get the dimensions of the enemy texture
            glm::ivec2 pirate_texture_dimensions = enemy_texture->getDimensions();
            // Extracting the individual dimensions
            float pirate_texture_dimen_x = static_cast<float>(pirate_texture_dimensions.x);
            float pirate_texture_dimen_y = static_cast<float>(pirate_texture_dimensions.y);

            // Calculating the aspect ratio.
            float pirate_aspect_ratio = pirate_texture_dimen_x / pirate_texture_dimen_y;

            // Set the enemy's uniform transformation
            float pirate_scale_y = 0.08f;
            float pirate_scale_x = pirate_scale_y * pirate_aspect_ratio;

            glm::vec3 pirate_scaling(pirate_scale_x, pirate_scale_y, 1.f);
            glm::vec3 rotation_around_z_axis(0.0f, 0.0f, 1.0f);
            glm::vec3 pirate_translation = pirate_ships[i].position;
            float pirate_rotation_rad = pirate_ships[i].heading_direction_rad;

            // Build a transformation matrix. Scale -> rotate -> translate
            glm::mat4 enemy_transformation_matrix = glm::mat4(1.0f);
            enemy_transformation_matrix = glm::translate(enemy_transformation_matrix, pirate_translation);
            enemy_transformation_matrix = glm::rotate(enemy_transformation_matrix, pirate_rotation_rad, rotation_around_z_axis);
            enemy_transformation_matrix = glm::scale(enemy_transformation_matrix, pirate_scaling);

            GLint loc_enemy_transformation_matrix = glGetUniformLocation(*basic_shader, "transformation_matrix");
            glUniformMatrix4fv(loc_enemy_transformation_matrix, 1, GL_FALSE, glm::value_ptr(enemy_transformation_matrix));

            if (pirate_ships[i].destroyed)
            {
                enemy_destroyed_texture->bind();                           // transformation being applied to the enemy_texture.
                pirate_ships[i].destruction_timer += time->DeltaTimeSec(); // increment the destruction timer for every destroyed pirate ship.
                float destruction_timer = pirate_ships[i].destruction_timer;

                if (destruction_timer < pirate_first_explosion_end)
                {
                    explosion_texture = &first_explosion;
                }
                else if (destruction_timer >= pirate_first_explosion_end && destruction_timer < pirate_second_explosion_end)
                {
                    explosion_texture = &second_explosion;
                }
                else if (destruction_timer >= pirate_second_explosion_end && destruction_timer <= pirate_third_explosion_end)
                {
                    explosion_texture = &third_explosion;
                }
                else
                {
                    // explosion timer has passed its limit.
                    explosion_texture = nullptr;
                }

                if (explosion_texture != nullptr)
                {
                    explosion_dimensions = (*explosion_texture)->getDimensions();
                    ExplosionEffect(explosion_dimensions, explosion_texture, pirate_ships[i].position);
                }
            }
            else
            {
                enemy_texture->bind(); // transformation being applied to the enemy_texture.
            }
            glDrawArrays(GL_TRIANGLES, 0, 6);
        }
    }

    // Render the cannonball only if its active
    {
        if (cannonball.is_cannonball_active)
        {
            glm::ivec2 cannonball_texture_dimensions = cannonball_texture->getDimensions();
            // Extracting the individual dimensions
            float cannonball_texture_dimen_x = static_cast<float>(cannonball_texture_dimensions.x);
            float cannonball_texture_dimen_y = static_cast<float>(cannonball_texture_dimensions.y);

            // Calculating the aspect ratio.
            float cannonball_aspect_ratio = cannonball_texture_dimen_x / cannonball_texture_dimen_y;

            // Set the enemy's uniform transformation
            float cannonball_scale_y = 0.02f;
            float cannonball_scale_x = cannonball_scale_y * cannonball_aspect_ratio;

            glm::vec3 cannonball_scaling(cannonball_scale_x, cannonball_scale_y, 1.f);
            glm::vec3 rotation_around_z_axis(0.0f, 0.0f, 1.0f);
            glm::vec3 cannonball_translation = cannonball.position;
            float cannonball_rotation_rad = cannonball.heading_direction_rad;

            glm::mat4 cannonball_transformation_matrix = glm::mat4(1.0f);
            cannonball_transformation_matrix = glm::translate(cannonball_transformation_matrix, cannonball_translation);
            cannonball_transformation_matrix = glm::rotate(cannonball_transformation_matrix, cannonball_rotation_rad, rotation_around_z_axis);
            cannonball_transformation_matrix = glm::scale(cannonball_transformation_matrix, cannonball_scaling);

            GLint loc_cannonball_transformation_matrix = glGetUniformLocation(*basic_shader, "transformation_matrix");
            glUniformMatrix4fv(loc_cannonball_transformation_matrix, 1, GL_FALSE, glm::value_ptr(cannonball_transformation_matrix));

            cannonball_texture->bind();
            glDrawArrays(GL_TRIANGLES, 0, 6);
        }
    }

    // Render the crocodiles
    {
        for (int i = 0; i < crocodiles.size(); i++)
        {
            // get the dimensions of the enemy texture
            glm::ivec2 crocodile_texture_dimensions = crocodile_texture->getDimensions();
            // Extracting the individual dimensions
            float crocodile_texture_dimen_x = static_cast<float>(crocodile_texture_dimensions.x);
            float crocodile_texture_dimen_y = static_cast<float>(crocodile_texture_dimensions.y);

            // Calculating the aspect ratio.
            float crocodile_aspect_ratio = crocodile_texture_dimen_x / crocodile_texture_dimen_y;

            // Set the enemy's uniform transformation
            float crocodile_scale_y = 0.038f;
            float crocodile_scale_x = crocodile_scale_y * crocodile_aspect_ratio;

            glm::vec3 crocodile_scaling(crocodile_scale_x, crocodile_scale_y, 1.f);
            glm::vec3 rotation_around_z_axis(0.0f, 0.0f, 1.0f);
            glm::vec3 crocodile_translation = crocodiles[i].position;
            float crocodile_rotation_rad = crocodiles[i].heading_direction_rad - (M_PI / 2.f); // subtracting another 90 degrees so the crocodiles can always face perependicular to the radius

            // Build a transformation matrix. Scale -> rotate -> translate
            glm::mat4 crocodile_transformation_matrix = glm::mat4(1.0f);
            crocodile_transformation_matrix = glm::translate(crocodile_transformation_matrix, crocodile_translation);
            crocodile_transformation_matrix = glm::rotate(crocodile_transformation_matrix, crocodile_rotation_rad, rotation_around_z_axis);
            crocodile_transformation_matrix = glm::scale(crocodile_transformation_matrix, crocodile_scaling);

            GLint loc_enemy_transformation_matrix = glGetUniformLocation(*basic_shader, "transformation_matrix");
            glUniformMatrix4fv(loc_enemy_transformation_matrix, 1, GL_FALSE, glm::value_ptr(crocodile_transformation_matrix));

            crocodile_texture->bind(); // transformation being applied to the crocodile_texture.
            glDrawArrays(GL_TRIANGLES, 0, 6);
        }
    }

    // glDrawArraysInstanced(...) // Bonus 3 ;)
}

//======================================================================================================================

void Game::RenderImGui()
{
    {
        // Putting the text-containing window in the top-left of the screen.
        ImGui::SetNextWindowPos(ImVec2(5, 5));

        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.0f, 0.0f, 0.0f, 1.0f)); // Green text
        // Setting flags
        ImGuiWindowFlags textWindowFlags = ImGuiWindowFlags_NoMove |           // text "window" should not move
                                           ImGuiWindowFlags_NoResize |         // should not resize
                                           ImGuiWindowFlags_NoCollapse |       // should not collapse
                                           ImGuiWindowFlags_NoSavedSettings |  // don't want saved settings mucking things up
                                           ImGuiWindowFlags_AlwaysAutoResize | // window should auto-resize to fit the text
                                           ImGuiWindowFlags_NoBackground |     // window should be transparent; only the text should be visible
                                           ImGuiWindowFlags_NoDecoration |     // no decoration; only the text should be visible
                                           ImGuiWindowFlags_NoTitleBar;        // no title; only the text should be visible

        // Begin a new window with these flags. (bool *)0 is the "default" value for its argument.
        ImGui::Begin("scoreText", (bool *)0, textWindowFlags);

        // Scale up text a little, and set its value
        ImGui::SetWindowFontScale(1.5f);
    }
    //===========================================================================
    // TODO: Print correct information to screen --------------------------------

    ImGui::Text("Score: %d", score);   // Second parameter (int) gets passed into "%d"
    ImGui::Text("Health: %d", health); // Second parameter (int) gets passed into "%d"
    if (player_ship_destroyed)
    {
        ImGui::Text("Game Over!");
        ImGui::Text("Press R to Restart");
    }

    if (player_won)
    {
        ImGui::Text("You Won!");
        ImGui::Text("Press R to Restart");
    }

    //===========================================================================
    {
        // End the window.
        ImGui::End();

        ImGui::PopStyleColor();
    }
}

//======================================================================================================================
