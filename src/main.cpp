#include <SFML/Graphics.hpp>
#include <vector>
#include <random>
#include <string>

const int WINDOW_W = 800;
const int WINDOW_H = 600;

struct Bullet {
    sf::RectangleShape shape;
    sf::Vector2f vel;
    bool active = true;
    Bullet(sf::Vector2f pos, sf::Vector2f velocity, sf::Vector2f size = {4, 12}) {
        shape.setSize(size);
        shape.setFillColor(sf::Color::White);
        shape.setPosition(pos);
        vel = velocity;
    }
    void update(float dt) {
        shape.move(vel * dt);
        if (shape.getPosition().y < -20 || shape.getPosition().y > WINDOW_H + 20) active = false;
    }
};

struct Alien {
    sf::RectangleShape shape;
    bool alive = true;
    Alien(sf::Vector2f pos, sf::Vector2f size = {34, 22}) {
        shape.setSize(size);
        shape.setFillColor(sf::Color(180, 240, 180)); // cute greenish
        shape.setPosition(pos);
    }
};

int main() {
    sf::RenderWindow window({WINDOW_W, WINDOW_H}, "Cute Space Invaders - Prototype");
    window.setFramerateLimit(60);

    // Player
    sf::RectangleShape playerShape({64, 16});
    playerShape.setFillColor(sf::Color(120, 200, 255));
    playerShape.setPosition(WINDOW_W / 2.f - 32.f, WINDOW_H - 60.f);
    const float PLAYER_SPEED = 360.f;
    int lives = 3;
    float playerFireCooldown = 0.f;

    std::vector<Bullet> playerBullets;
    std::vector<Bullet> alienBullets;

    // Alien grid
    std::vector<Alien> aliens;
    const int cols = 10;
    const int rows = 4;
    const float hpad = 12.f;
    const float vpad = 16.f;
    const float startX = 60.f;
    const float startY = 60.f;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            sf::Vector2f pos(startX + c * (34 + hpad), startY + r * (22 + vpad));
            aliens.emplace_back(pos);
        }
    }
    float alienDirection = 1.f; // 1 right, -1 left
    float alienSpeed = 40.f;
    float alienDescendAmount = 20.f;
    float alienMoveTimer = 0.f;
    float alienMoveInterval = 0.8f; // will speed up as aliens die

    int score = 0;
    bool gameOver = false;
    bool won = false;

    std::random_device rd;
    std::mt19937 rng(rd());
    std::uniform_real_distribution<float> shootChance(0.f, 1.f);

    sf::Font font;
    // Use default font fallback if not found; better to include a TTF in repo later
    if (!font.loadFromFile("assets/Roboto-Regular.ttf")) {
        // Not fatal — fallback to a built-in shape-less display (score will still render but may not show text)
    }

    sf::Text infoText, scoreText;
    infoText.setFont(font);
    infoText.setCharacterSize(20);
    infoText.setFillColor(sf::Color::White);
    scoreText = infoText;

    sf::Clock clock;
    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();
        sf::Event e;
        while (window.pollEvent(e)) {
            if (e.type == sf::Event::Closed) window.close();
            if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::R && gameOver) {
                // reset
                aliens.clear();
                for (int r = 0; r < rows; ++r)
                    for (int c = 0; c < cols; ++c)
                        aliens.emplace_back(sf::Vector2f(startX + c * (34 + hpad), startY + r * (22 + vpad)));
                playerShape.setPosition(WINDOW_W / 2.f - 32.f, WINDOW_H - 60.f);
                playerBullets.clear(); alienBullets.clear();
                lives = 3; score = 0; gameOver = false; won = false;
                alienSpeed = 40.f; alienMoveInterval = 0.8f;
            }
        }

        if (!gameOver) {
            // Input
            float dir = 0.f;
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Left)) dir -= 1.f;
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Right)) dir += 1.f;
            playerShape.move(dir * PLAYER_SPEED * dt, 0);
            // keep inside window
            if (playerShape.getPosition().x < 0) playerShape.setPosition(0, playerShape.getPosition().y);
            if (playerShape.getPosition().x + playerShape.getSize().x > WINDOW_W)
                playerShape.setPosition(WINDOW_W - playerShape.getSize().x, playerShape.getPosition().y);

            // Shooting
            playerFireCooldown -= dt;
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Space) && playerFireCooldown <= 0.f) {
                sf::Vector2f ppos = playerShape.getPosition();
                sf::Vector2f bpos(ppos.x + playerShape.getSize().x/2.f - 2.f, ppos.y - 12.f);
                playerBullets.emplace_back(bpos, sf::Vector2f(0, -420.f));
                playerFireCooldown = 0.35f;
            }

            // Update bullets
            for (auto &b : playerBullets) b.update(dt);
            for (auto &b : alienBullets) b.update(dt);

            // Clean bullets
            playerBullets.erase(std::remove_if(playerBullets.begin(), playerBullets.end(),
                [](const Bullet &b){ return !b.active; }), playerBullets.end());
            alienBullets.erase(std::remove_if(alienBullets.begin(), alienBullets.end(),
                [](const Bullet &b){ return !b.active; }), alienBullets.end());

            // Alien movement: using a timer to emulate classic step movement
            alienMoveTimer += dt;
            if (alienMoveTimer >= alienMoveInterval) {
                alienMoveTimer = 0.f;
                // compute bounding box of alive aliens
                float minx = 1e9, maxx = -1e9;
                for (auto &a : aliens) if (a.alive) {
                    minx = std::min(minx, a.shape.getPosition().x);
                    maxx = std::max(maxx, a.shape.getPosition().x + a.shape.getSize().x);
                }
                bool hitEdge = false;
                if (alienDirection > 0 && maxx + 10.f >= WINDOW_W) hitEdge = true;
                if (alienDirection < 0 && minx - 10.f <= 0) hitEdge = true;

                if (hitEdge) {
                    for (auto &a : aliens) if (a.alive) a.shape.move(0, alienDescendAmount);
                    alienDirection *= -1.f;
                } else {
                    for (auto &a : aliens) if (a.alive) a.shape.move(alienDirection * alienSpeed * alienMoveInterval, 0);
                }
            }

            // Alien shooting (randomly)
            for (size_t i = 0; i < aliens.size(); ++i) {
                if (!aliens[i].alive) continue;
                // simple probability per second per alien; scaled by dt
                float p = 0.6f * dt / (aliens.size() / 10.f); // adjust so rate depends on count
                if (shootChance(rng) < p) {
                    sf::Vector2f apos = aliens[i].shape.getPosition();
                    sf::Vector2f bpos(apos.x + aliens[i].shape.getSize().x/2.f - 2.f, apos.y + aliens[i].shape.getSize().y + 4.f);
                    alienBullets.emplace_back(bpos, sf::Vector2f(0, 160.f), sf::Vector2f(4, 10));
                }
            }

            // Collisions: player bullets vs aliens
            for (auto &b : playerBullets) {
                if (!b.active) continue;
                for (auto &a : aliens) {
                    if (!a.alive) continue;
                    if (b.shape.getGlobalBounds().intersects(a.shape.getGlobalBounds())) {
                        a.alive = false;
                        b.active = false;
                        score += 100;
                        // speed up aliens & reduce interval slightly
                        alienSpeed += 1.1f;
                        alienMoveInterval = std::max(0.12f, alienMoveInterval * 0.98f);
                        break;
                    }
                }
            }

            // Alien bullets vs player
            for (auto &b : alienBullets) {
                if (!b.active) continue;
                if (b.shape.getGlobalBounds().intersects(playerShape.getGlobalBounds())) {
                    b.active = false;
                    lives -= 1;
                    if (lives <= 0) {
                        gameOver = true;
                        won = false;
                    }
                }
            }

            // Aliens reaching player
            for (auto &a : aliens) if (a.alive) {
                if (a.shape.getPosition().y + a.shape.getSize().y >= playerShape.getPosition().y - 6.f) {
                    gameOver = true;
                    won = false;
                }
            }

            // Win condition
            bool anyAlive = false;
            for (auto &a : aliens) if (a.alive) { anyAlive = true; break; }
            if (!anyAlive) { gameOver = true; won = true; }

            // Remove bullets that hit things already marked inactive
            playerBullets.erase(std::remove_if(playerBullets.begin(), playerBullets.end(),
                [](const Bullet &b){ return !b.active; }), playerBullets.end());
            alienBullets.erase(std::remove_if(alienBullets.begin(), alienBullets.end(),
                [](const Bullet &b){ return !b.active; }), alienBullets.end());
        }

        // Render
        window.clear(sf::Color(10, 12, 30)); // dark night blue

        // draw player
        window.draw(playerShape);

        // draw aliens
        for (auto &a : aliens) if (a.alive) window.draw(a.shape);

        // draw bullets
        for (auto &b : playerBullets) window.draw(b.shape);
        for (auto &b : alienBullets) window.draw(b.shape);

        // UI
        scoreText.setString("Score: " + std::to_string(score));
        scoreText.setPosition(8, 8);
        window.draw(scoreText);

        infoText.setString("Lives: " + std::to_string(lives));
        infoText.setPosition(WINDOW_W - 120, 8);
        window.draw(infoText);

        if (gameOver) {
            sf::Text endText;
            endText.setFont(font);
            endText.setCharacterSize(36);
            endText.setFillColor(sf::Color::White);
            endText.setPosition(120, WINDOW_H/2 - 30);
            if (won) endText.setString("You won! Press R to restart");
            else endText.setString("Game Over! Press R to restart");
            window.draw(endText);
        }

        window.display();
    }

    return 0;
}