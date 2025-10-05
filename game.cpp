#include "raylib.h"
#include <vector>
#include <string>
#include <cstdlib>
#include <ctime>
#include <algorithm>

struct Player {
    Vector2 position;
    Vector2 size;
    float speed;
    int health;
    int score;
    int zombiesKilled;
    bool isInvincible;
    float invincibleTimer;
    Color color;
};

struct Zombie {
    Vector2 position;
    Vector2 size;
    float speed;
    bool active;
    Color color;
    bool isBoss;
    int level; // Уровень зомби для балансировки
};

struct PowerUp {
    Vector2 position;
    Vector2 size;
    int type;
    bool active;
};

struct Particle {
    Vector2 position;
    Vector2 velocity;
    float life;
    Color color;
};

class Game {
private:
    // Основные переменные
    const int screenWidth = 1200;
    const int screenHeight = 800;
    const int roadWidth = 400;

    Player player;
    std::vector<Zombie> zombies;
    std::vector<PowerUp> powerUps;
    std::vector<Particle> particles;

    // Таймеры
    float zombieSpawnTimer = 0;
    float powerUpSpawnTimer = 0;
    float gameTimer = 0;

    // Переменные для движения дороги
    float roadLineOffset = 0;
    float roadSpeed = 2.0f;

    // Цвета
    Color roadColor = { 100, 80, 60, 255 };
    Color sandColor = { 210, 180, 140, 255 };
    Color finishColor = { 255, 0, 0, 255 };

    // Состояния игры
    enum GameState { MENU, LEVEL_SELECT, PLAYING, PAUSED, FINISHED, GAME_OVER };
    GameState gameState = MENU;

    // Система уровней
    enum Level { EASY, MEDIUM, HARD };
    Level currentLevel = EASY;
    bool bossSpawned = false;

    // Параметры уровней
    struct LevelSettings {
        int zombiesToFinish;
        int bossScoreThreshold;
        float zombieSpeedMultiplier;
        int zombieHealth;
        bool hasBoss;
        const char* name;
    };

    LevelSettings levels[3] = {
        {20, 0, 1.0f, 1, false, "EASY"},      // Уровень 1: 20 зомби, без босса
        {35, 500, 1.3f, 2, true, "MEDIUM"},   // Уровень 2: 35 зомби, босс при 500 очках
        {50, 300, 1.8f, 3, true, "HARD"}      // Уровень 3: 50 зомби, босс при 300 очках
    };

public:
    Game() {
        InitWindow(screenWidth, screenHeight, "Driver vs Zombies");
        InitializePlayer();
        SetTargetFPS(60);
        std::srand(std::time(0));
    }

    ~Game() {
        CloseWindow();
    }

private:
    void InitializePlayer() {
        player.position = { screenWidth / 2.0f - 30, static_cast<float>(screenHeight) - 150 };
        player.size = { 60, 100 };
        player.speed = 2.5f;
        player.health = 100;
        player.score = 0;
        player.zombiesKilled = 0;
        player.isInvincible = false;
        player.invincibleTimer = 0;
        player.color = { 0, 50, 160, 255 };
    }

    LevelSettings& GetCurrentLevelSettings() {
        return levels[currentLevel];
    }

public:
    void SpawnZombie() {
        Zombie zombie;
        zombie.size = { 40, 60 };

        LevelSettings& settings = GetCurrentLevelSettings();
        zombie.speed = (1.5f + (std::rand() % 2)) * settings.zombieSpeedMultiplier;
        zombie.active = true;

        // Цвет зомби в зависимости от уровня
        switch (currentLevel) {
        case EASY:
            zombie.color = { 100, 200, 100, 255 }; // Зеленый
            break;
        case MEDIUM:
            zombie.color = { 200, 150, 50, 255 }; // Оранжевый
            break;
        case HARD:
            zombie.color = { 150, 50, 50, 255 }; // Красный
            break;
        }

        zombie.isBoss = false;
        zombie.level = currentLevel;

        float roadLeft = (screenWidth - roadWidth) / 2;

        // Зомби появляются только сверху
        zombie.position = {
            roadLeft + (float)(std::rand() % roadWidth),
            -zombie.size.y // Начинают выше экрана
        };

        zombies.push_back(zombie);
    }

    void SpawnBoss() {
        Zombie boss;
        boss.size = { 80, 100 };

        LevelSettings& settings = GetCurrentLevelSettings();
        boss.speed = 1.0f * settings.zombieSpeedMultiplier;
        boss.active = true;
        boss.color = { 200, 50, 50, 255 };
        boss.isBoss = true;
        boss.level = currentLevel;

        float roadLeft = (screenWidth - roadWidth) / 2;
        boss.position = { roadLeft + roadWidth / 2 - boss.size.x / 2, -boss.size.y };

        zombies.push_back(boss);
        bossSpawned = true;
    }

    void SpawnPowerUp() {
        PowerUp powerUp;
        powerUp.size = { 40, 40 };
        powerUp.type = std::rand() % 3;
        powerUp.active = true;

        float roadLeft = (screenWidth - roadWidth) / 2;
        powerUp.position = {
            roadLeft + (float)(std::rand() % (roadWidth - 40)),
            (float)(std::rand() % (screenHeight - 200)) // Не появляются слишком низко
        };

        powerUpSpawnTimer = 0;
        powerUps.push_back(powerUp);
    }

    void AddParticles(Vector2 position, Color color, int count) {
        for (int i = 0; i < count; i++) {
            Particle p;
            p.position = position;
            p.velocity = { (float)(std::rand() % 100 - 50) / 10.0f,
                         (float)(std::rand() % 100 - 50) / 10.0f };
            p.life = 1.0f;
            p.color = color;
            particles.push_back(p);
        }
    }

    void UpdateParticles() {
        for (auto it = particles.begin(); it != particles.end();) {
            it->position.x += it->velocity.x;
            it->position.y += it->velocity.y;
            it->life -= 0.02f;

            if (it->life <= 0) {
                it = particles.erase(it);
            }
            else {
                ++it;
            }
        }
    }

    void CheckCollisions() {
        // Столкновения с зомби
        for (auto& zombie : zombies) {
            if (zombie.active && CheckCollisionRecs(
                { player.position.x, player.position.y, player.size.x, player.size.y },
                { zombie.position.x, zombie.position.y, zombie.size.x, zombie.size.y })) {

                if (!player.isInvincible) {
                    // Урон зависит от уровня зомби
                    int damage = zombie.isBoss ? 20 : (10 * zombie.level);
                    player.health -= damage;
                }

                AddParticles(zombie.position, zombie.color, zombie.isBoss ? 20 : 10);
                zombie.active = false;
                player.zombiesKilled++;

                // Очки зависят от уровня зомби
                int points = zombie.isBoss ? 500 : (100 * (zombie.level + 1));
                player.score += points;

                if (player.zombiesKilled % 5 == 0) {
                    player.isInvincible = true;
                    player.invincibleTimer = 7.0f;
                }
            }
        }

        // Столкновения с бонусами
        for (auto& powerUp : powerUps) {
            if (powerUp.active && CheckCollisionRecs(
                { player.position.x, player.position.y, player.size.x, player.size.y },
                { powerUp.position.x, powerUp.position.y, powerUp.size.x, powerUp.size.y })) {

                switch (powerUp.type) {
                case 0: // Щит
                    player.health += 20;
                    if (player.health > 100) player.health = 100;
                    break;
                case 1: // Нитро
                    player.speed += 0.5f;
                    if (player.speed > 6.0f) player.speed = 6.0f;
                    break;
                case 2: // Канистра
                    player.score += 500;
                    break;
                }

                AddParticles(powerUp.position, YELLOW, 15);
                powerUp.active = false;
            }
        }
    }

    void UpdateGame() {
        if (gameState != PLAYING) return;

        float deltaTime = GetFrameTime();
        gameTimer += deltaTime;

        // Обновление движения дороги
        roadLineOffset += roadSpeed;
        if (roadLineOffset >= 40) {
            roadLineOffset = 0;
        }

        // Автоматическое движение вперед (вверх по экрану)
        player.position.y -= player.speed * 0.1f;

        // Управление влево-вправо
        if (IsKeyDown(KEY_RIGHT) && player.position.x < (screenWidth - roadWidth) / 2 + roadWidth - player.size.x)
            player.position.x += player.speed;
        if (IsKeyDown(KEY_LEFT) && player.position.x > (screenWidth - roadWidth) / 2)
            player.position.x -= player.speed;

        // Неуязвимость
        if (player.isInvincible) {
            player.invincibleTimer -= deltaTime;
            if (player.invincibleTimer <= 0) {
                player.isInvincible = false;
            }
        }

        // Спавн зомби (чаще на сложных уровнях)
        zombieSpawnTimer += deltaTime;
        float spawnInterval = 2.0f - (currentLevel * 0.3f); // Быстрее спавн на сложных уровнях
        if (zombieSpawnTimer >= spawnInterval) {
            SpawnZombie();
            zombieSpawnTimer = 0;
        }

        // Спавн босса
        LevelSettings& settings = GetCurrentLevelSettings();
        if (settings.hasBoss && player.score >= settings.bossScoreThreshold && !bossSpawned) {
            SpawnBoss();
        }

        // Спавн бонусов
        powerUpSpawnTimer += deltaTime;
        if (powerUpSpawnTimer >= 10.0f) {
            SpawnPowerUp();
        }

        // Движение зомби к игроку (только сверху вниз)
        for (auto& zombie : zombies) {
            if (zombie.active) {
                // Зомби движутся только вниз к игроку
                Vector2 direction = {
                    player.position.x - zombie.position.x,
                    (player.position.y + 50) - zombie.position.y // Целимся немного впереди машины
                };

                float length = sqrt(direction.x * direction.x + direction.y * direction.y);
                if (length > 0) {
                    direction.x /= length;
                    direction.y /= length;
                }

                zombie.position.x += direction.x * zombie.speed;
                zombie.position.y += direction.y * zombie.speed;

                // Деактивация зомби, если они ушли за экран снизу
                if (zombie.position.y > screenHeight + 100) {
                    zombie.active = false;
                }
            }
        }

        // Финиш при достижении нужного количества зомби
        if (player.zombiesKilled >= settings.zombiesToFinish) {
            gameState = FINISHED;
            player.score += 1000 * (currentLevel + 1); // Бонус за уровень
        }

        // Здоровье
        if (player.health <= 0) {
            gameState = GAME_OVER;
        }

        CheckCollisions();
        UpdateParticles();

        // Очистка
        zombies.erase(std::remove_if(zombies.begin(), zombies.end(),
            [](const Zombie& z) { return !z.active; }), zombies.end());

        powerUps.erase(std::remove_if(powerUps.begin(), powerUps.end(),
            [](const PowerUp& p) { return !p.active; }), powerUps.end());
    }

    void DrawFinishFlag(float progress) {
        float roadLeft = (screenWidth - roadWidth) / 2;

        // Основа флага - красная полоса
        DrawRectangle(roadLeft, 0, roadWidth, 50, RED);

        // Шахматный узор флага
        int cellSize = 10;
        for (int y = 0; y < 5; y++) {
            for (int x = 0; x < roadWidth / cellSize; x++) {
                if ((x + y) % 2 == 0) {
                    DrawRectangle(roadLeft + x * cellSize, y * cellSize, cellSize, cellSize, WHITE);
                }
            }
        }

        // Древко флага
        DrawRectangle(roadLeft + roadWidth / 2 - 2, 0, 4, 50, BROWN);

        // Текст FINISH
        DrawText("FINISH", screenWidth / 2 - 50, 15, 20, BLACK);

        // Прогресс-бар уничтожения зомби
        DrawRectangle(roadLeft, 50, (int)(roadWidth * progress), 10, GREEN);
        DrawText(TextFormat("%d/%d", player.zombiesKilled, GetCurrentLevelSettings().zombiesToFinish),
            screenWidth / 2 - 30, 55, 12, WHITE);
    }

    void DrawZombie(Vector2 position, Vector2 size, bool isBoss, Color color) {
        // Тело зомби
        DrawRectangleV(position, size, color);

        // Голова
        Rectangle head = { position.x + size.x / 2 - (isBoss ? 15 : 10),
                          position.y + 5,
                          isBoss ? 30 : 20,
                          isBoss ? 25 : 20 };
        DrawRectangleRec(head, Fade(color, 0.7f));

        // Глаза
        DrawRectangle(head.x + (isBoss ? 5 : 3), head.y + (isBoss ? 8 : 5), 5, 5, BLACK);
        DrawRectangle(head.x + head.width - (isBoss ? 10 : 8), head.y + (isBoss ? 8 : 5), 5, 5, BLACK);

        // Руки
        Rectangle leftArm = { position.x - (isBoss ? 10 : 5),
                             position.y + (isBoss ? 15 : 10),
                             isBoss ? 15 : 10,
                             isBoss ? 25 : 15 };
        Rectangle rightArm = { position.x + size.x,
                              position.y + (isBoss ? 15 : 10),
                              isBoss ? 15 : 10,
                              isBoss ? 25 : 15 };
        DrawRectangleRec(leftArm, color);
        DrawRectangleRec(rightArm, color);

        // Ноги
        Rectangle leftLeg = { position.x + (isBoss ? 10 : 5),
                             position.y + size.y,
                             isBoss ? 15 : 10,
                             isBoss ? 20 : 15 };
        Rectangle rightLeg = { position.x + size.x - (isBoss ? 25 : 15),
                              position.y + size.y,
                              isBoss ? 15 : 10,
                              isBoss ? 20 : 15 };
        DrawRectangleRec(leftLeg, Fade(color, 0.7f));
        DrawRectangleRec(rightLeg, Fade(color, 0.7f));

        if (isBoss) {
            DrawText("BOSS", position.x + size.x / 2 - 20, position.y - 20, 15, RED);
        }
    }

    void DrawPowerUp(Vector2 position, int type) {
        Color color;

        switch (type) {
        case 0: // Щит
            color = BLUE;
            // Рисуем щит
            DrawCircle(position.x + 20, position.y + 20, 18, color);
            DrawCircle(position.x + 20, position.y + 20, 15, SKYBLUE);
            DrawRectangle(position.x + 10, position.y + 15, 20, 10, color);
            DrawText("S", position.x + 15, position.y + 12, 20, WHITE);
            break;

        case 1: // Нитро
            color = RED;
            // Рисуем канистру нитро
            DrawRectangleRounded({ position.x + 5, position.y + 5, 30, 30 }, 0.3f, 8, color);
            DrawRectangleRounded({ position.x + 8, position.y + 8, 24, 24 }, 0.3f, 8, ORANGE);
            DrawRectangle(position.x + 15, position.y, 10, 8, color);
            DrawText("N", position.x + 15, position.y + 10, 20, WHITE);
            break;

        case 2: // Топливо/очки
            color = GREEN;
            // Рисуем канистру топлива
            DrawRectangleRounded({ position.x, position.y + 10, 40, 20 }, 0.4f, 8, color);
            DrawRectangleRounded({ position.x + 3, position.y + 13, 34, 14 }, 0.4f, 8, LIME);
            DrawRectangle(position.x + 15, position.y + 5, 10, 8, color);
            DrawText("$", position.x + 15, position.y + 12, 20, WHITE);
            break;
        }

        // Анимация партиклов вокруг бонуса
        if ((int)(GetTime() * 10) % 2 == 0) {
            DrawCircleLines(position.x + 20, position.y + 20, 22, Fade(color, 0.7f));
        }
    }

    void DrawCar(Vector2 position, Vector2 size, Color color) {
        // Основной кузов
        DrawRectangleV(position, size, color);

        // Верхняя часть машины
        Rectangle roof = { position.x + 10, position.y + 10, size.x - 20, 30 };
        DrawRectangleRec(roof, color);

        // Лобовое стекло
        Rectangle windshield = { position.x + 15, position.y + 15, size.x - 30, 10 };
        DrawRectangleRec(windshield, SKYBLUE);

        // Фары
        DrawRectangle(position.x + 5, position.y + 5, 8, 5, YELLOW);
        DrawRectangle(position.x + size.x - 13, position.y + 5, 8, 5, YELLOW);

        // Колеса
        DrawRectangle(position.x - 3, position.y + 20, 6, 25, BLACK);
        DrawRectangle(position.x + size.x - 3, position.y + 20, 6, 25, BLACK);
        DrawRectangle(position.x - 3, position.y + size.y - 25, 6, 25, BLACK);
        DrawRectangle(position.x + size.x - 3, position.y + size.y - 25, 6, 25, BLACK);

        // Водитель
        Rectangle driver = { position.x + size.x / 2 - 8, position.y + 25, 16, 20 };
        DrawRectangleRec(driver, ORANGE);
        DrawRectangle(driver.x + 3, driver.y + 5, 10, 8, BLACK);
    }

    void DrawGame() {
        BeginDrawing();
        ClearBackground(sandColor);

        // Дорога
        float roadLeft = (screenWidth - roadWidth) / 2;
        DrawRectangle(roadLeft, 0, roadWidth, screenHeight, roadColor);

        // Разделительная линия с движением
        for (int i = -40; i < screenHeight; i += 40) {
            DrawRectangle(screenWidth / 2 - 5, i + (int)roadLineOffset, 10, 20, YELLOW);
        }

        // Финишный флаг
        float progress = (float)player.zombiesKilled / GetCurrentLevelSettings().zombiesToFinish;
        if (progress > 1.0f) progress = 1.0f;
        DrawFinishFlag(progress);

        // Бонусы с красивой графикой
        for (const auto& powerUp : powerUps) {
            if (powerUp.active) {
                DrawPowerUp(powerUp.position, powerUp.type);
            }
        }

        // Зомби
        for (const auto& zombie : zombies) {
            if (zombie.active) {
                DrawZombie(zombie.position, zombie.size, zombie.isBoss, zombie.color);
            }
        }

        // Машина
        DrawCar(player.position, player.size, player.color);

        // Частицы
        for (const auto& particle : particles) {
            DrawCircleV(particle.position, 2, Fade(particle.color, particle.life));
        }

        // HUD
        DrawRectangle(10, 10, 300, 160, Fade(BLACK, 0.5f));
        DrawText("Driver vs Zombies", 20, 15, 20, YELLOW);
        DrawText(TextFormat("Level: %s", GetCurrentLevelSettings().name), 20, 40, 20, WHITE);
        DrawText(TextFormat("Score: %d", player.score), 20, 65, 20, WHITE);
        DrawText(TextFormat("Health: %d", player.health), 20, 90, 20, WHITE);
        DrawText(TextFormat("Speed: %.1f", player.speed), 20, 115, 20, WHITE);
        DrawText(TextFormat("Zombies: %d/%d", player.zombiesKilled, GetCurrentLevelSettings().zombiesToFinish), 20, 140, 20, WHITE);

        if (player.isInvincible) {
            DrawText("INVINCIBLE!", screenWidth / 2 - 60, 70, 25, YELLOW);
        }

        // Сообщения о паузе
        if (gameState == PAUSED) {
            DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.5f));
            DrawText("PAUSED", screenWidth / 2 - 80, screenHeight / 2 - 50, 40, YELLOW);
            DrawText("Press P to continue", screenWidth / 2 - 120, screenHeight / 2, 30, WHITE);
        }

        // Сообщения о завершении
        if (gameState == FINISHED) {
            DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.7f));
            DrawText("LEVEL COMPLETED!", screenWidth / 2 - 150, screenHeight / 2 - 50, 40, GREEN);
            DrawText(TextFormat("Final Score: %d", player.score), screenWidth / 2 - 120, screenHeight / 2, 30, WHITE);
            DrawText("Press R to return to menu", screenWidth / 2 - 140, screenHeight / 2 + 50, 20, YELLOW);
        }

        if (gameState == GAME_OVER) {
            DrawRectangle(0, 0, screenWidth, screenHeight, Fade(BLACK, 0.7f));
            DrawText("GAME OVER", screenWidth / 2 - 100, screenHeight / 2 - 50, 40, RED);
            DrawText(TextFormat("Score: %d", player.score), screenWidth / 2 - 80, screenHeight / 2, 30, WHITE);
            DrawText("Press R to return to menu", screenWidth / 2 - 140, screenHeight / 2 + 50, 20, YELLOW);
        }

        EndDrawing();
    }

    void DrawMenu() {
        BeginDrawing();
        ClearBackground(BLACK);

        // Заголовок
        DrawText("DRIVER VS ZOMBIES", screenWidth / 2 - 200, 100, 40, YELLOW);

        // Кнопки меню
        Rectangle levelSelectBtn = { screenWidth / 2 - 100, 200, 200, 50 };
        Rectangle continueBtn = { screenWidth / 2 - 100, 270, 200, 50 };
        Rectangle exitBtn = { screenWidth / 2 - 100, 340, 200, 50 };

        // Рисуем кнопки
        DrawRectangleRec(levelSelectBtn, BLUE);
        DrawRectangleRec(continueBtn, gameState == PLAYING ? GREEN : GRAY);
        DrawRectangleRec(exitBtn, RED);

        // Текст на кнопках
        DrawText("SELECT LEVEL", levelSelectBtn.x + 30, levelSelectBtn.y + 15, 20, WHITE);
        DrawText("CONTINUE", continueBtn.x + 50, continueBtn.y + 15, 20, WHITE);
        DrawText("EXIT", exitBtn.x + 80, exitBtn.y + 15, 20, WHITE);

        // Инструкции
        DrawText("Use LEFT/RIGHT arrows to move", screenWidth / 2 - 150, 450, 20, WHITE);
        DrawText("Destroy zombies to finish levels!", screenWidth / 2 - 140, 480, 20, WHITE);
        DrawText("Avoid zombies and collect powerups!", screenWidth / 2 - 170, 510, 20, WHITE);

        EndDrawing();
    }

    void DrawLevelSelect() {
        BeginDrawing();
        ClearBackground(BLACK);

        // Заголовок
        DrawText("SELECT LEVEL", screenWidth / 2 - 150, 100, 40, YELLOW);

        // Кнопки уровней
        Rectangle easyBtn = { screenWidth / 2 - 100, 180, 200, 60 };
        Rectangle mediumBtn = { screenWidth / 2 - 100, 260, 200, 60 };
        Rectangle hardBtn = { screenWidth / 2 - 100, 340, 200, 60 };
        Rectangle backBtn = { screenWidth / 2 - 100, 420, 200, 50 };

        // Рисуем кнопки
        DrawRectangleRec(easyBtn, GREEN);
        DrawRectangleRec(mediumBtn, ORANGE);
        DrawRectangleRec(hardBtn, RED);
        DrawRectangleRec(backBtn, GRAY);

        // Текст на кнопках
        DrawText("EASY", easyBtn.x + 70, easyBtn.y + 20, 25, WHITE);
        DrawText("20 zombies, no boss", easyBtn.x + 30, easyBtn.y + 45, 15, WHITE);

        DrawText("MEDIUM", mediumBtn.x + 55, mediumBtn.y + 20, 25, WHITE);
        DrawText("35 zombies, 1 boss", mediumBtn.x + 40, mediumBtn.y + 45, 15, WHITE);

        DrawText("HARD", hardBtn.x + 70, hardBtn.y + 20, 25, WHITE);
        DrawText("50 zombies, 1 boss", hardBtn.x + 40, hardBtn.y + 45, 15, WHITE);

        DrawText("BACK", backBtn.x + 75, backBtn.y + 15, 20, WHITE);

        EndDrawing();
    }

    void UpdateMenu() {
        Vector2 mousePoint = GetMousePosition();

        Rectangle levelSelectBtn = { screenWidth / 2 - 100, 200, 200, 50 };
        Rectangle continueBtn = { screenWidth / 2 - 100, 270, 200, 50 };
        Rectangle exitBtn = { screenWidth / 2 - 100, 340, 200, 50 };

        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            if (CheckCollisionPointRec(mousePoint, levelSelectBtn)) {
                gameState = LEVEL_SELECT;
            }
            else if (CheckCollisionPointRec(mousePoint, continueBtn) && gameState == PLAYING) {
                gameState = PLAYING;
            }
            else if (CheckCollisionPointRec(mousePoint, exitBtn)) {
                CloseWindow();
            }
        }
    }

    void UpdateLevelSelect() {
        Vector2 mousePoint = GetMousePosition();

        Rectangle easyBtn = { screenWidth / 2 - 100, 180, 200, 60 };
        Rectangle mediumBtn = { screenWidth / 2 - 100, 260, 200, 60 };
        Rectangle hardBtn = { screenWidth / 2 - 100, 340, 200, 60 };
        Rectangle backBtn = { screenWidth / 2 - 100, 420, 200, 50 };

        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            if (CheckCollisionPointRec(mousePoint, easyBtn)) {
                currentLevel = EASY;
                RestartGame();
                gameState = PLAYING;
            }
            else if (CheckCollisionPointRec(mousePoint, mediumBtn)) {
                currentLevel = MEDIUM;
                RestartGame();
                gameState = PLAYING;
            }
            else if (CheckCollisionPointRec(mousePoint, hardBtn)) {
                currentLevel = HARD;
                RestartGame();
                gameState = PLAYING;
            }
            else if (CheckCollisionPointRec(mousePoint, backBtn)) {
                gameState = MENU;
            }
        }
    }

    void RestartGame() {
        InitializePlayer();
        zombies.clear();
        powerUps.clear();
        particles.clear();
        gameState = PLAYING;
        bossSpawned = false;
        gameTimer = 0;
        roadLineOffset = 0;
    }

    void Run() {
        while (!WindowShouldClose()) {
            // Обработка глобальных клавиш
            if (IsKeyPressed(KEY_ESCAPE)) {
                if (gameState == PLAYING) {
                    gameState = PAUSED;
                }
                else if (gameState == PAUSED) {
                    gameState = PLAYING;
                }
                else if (gameState == LEVEL_SELECT) {
                    gameState = MENU;
                }
                else if (gameState == MENU) {
                    break;
                }
            }

            if (IsKeyPressed(KEY_P) && gameState == PLAYING) {
                gameState = PAUSED;
            }
            else if (IsKeyPressed(KEY_P) && gameState == PAUSED) {
                gameState = PLAYING;
            }

            if ((gameState == FINISHED || gameState == GAME_OVER) && IsKeyPressed(KEY_R)) {
                gameState = MENU;
                RestartGame();
            }

            // Обновление в зависимости от состояния
            switch (gameState) {
            case MENU:
                UpdateMenu();
                DrawMenu();
                break;
            case LEVEL_SELECT:
                UpdateLevelSelect();
                DrawLevelSelect();
                break;
            case PLAYING:
            case PAUSED:
                if (gameState == PLAYING) {
                    UpdateGame();
                }
                DrawGame();
                break;
            case FINISHED:
            case GAME_OVER:
                DrawGame();
                break;
            }
        }
    }
};

int main() {
    Game game;
    game.Run();
    return 0;
}
