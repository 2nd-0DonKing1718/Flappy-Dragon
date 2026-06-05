#include <SFML/Graphics.hpp>
#include <vector>
#include <random>
#include <string>
#include <fstream>
#include <algorithm>

// --- MOUNTAIN CLASS ---
class Mountain {
public:
    sf::Sprite topMtn;
    sf::Sprite bottomMtn;
    float speed = -3.5f;
    bool passed = false;

    Mountain(float xPosition, const sf::Texture& mtnTex) {
        float gapHeight = 220.f;
        float minHeight = 80.f;

        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_real_distribution<float> dist(minHeight, 600.f - gapHeight - minHeight);
        float topPoint = dist(gen);

        // Bottom Volcano
        bottomMtn.setTexture(mtnTex);
        bottomMtn.setScale({ 0.4f, 0.7f });
        bottomMtn.setPosition({ xPosition, topPoint + gapHeight });

        // Top Volcano (Flipped)
        topMtn.setTexture(mtnTex);
        topMtn.setScale({ 0.4f, -0.7f });
        topMtn.setPosition({ xPosition, topPoint });
    }

    void update() {
        topMtn.move({ speed, 0.f });
        bottomMtn.move({ speed, 0.f });
    }

    void draw(sf::RenderWindow& window) {
        window.draw(topMtn);
        window.draw(bottomMtn);
    }
};

int main() {
    auto window = sf::RenderWindow(sf::VideoMode({ 400, 600 }), "Dragon: Volcano Escape");
    window.setFramerateLimit(60);

    // --- ASSET LOADING (SFML 3.0 Strict) ---
    sf::Font font;
    if (!font.openFromFile("arial.ttf")) return -1;

    sf::Texture dragonTexture;
    if (!dragonTexture.loadFromFile("bird.png")) return -1;

    sf::Texture bgTexture;
    if (!bgTexture.loadFromFile("background.png")) return -1;

    sf::Texture mtnTexture;
    if (!mtnTexture.loadFromFile("mountain.png")) return -1;

    // --- SPRITE SETUP ---
    sf::Sprite bgSprite(bgTexture);
    bgSprite.setTextureRect(sf::IntRect({ 0, 0 }, { 400, 600 }));

    sf::Sprite dragon(dragonTexture);
    sf::Vector2u texSize = dragonTexture.getSize();
    dragon.setOrigin({ texSize.x / 2.f, texSize.y / 2.f });
    dragon.setScale({ 0.15f, 0.15f });
    dragon.setPosition({ 100.f, 300.f });

    // --- UI & STATE ---
    bool isGameOver = false;
    int score = 0, highScore = 0;
    std::ifstream readFile("highscore.txt");
    if (readFile.is_open()) { readFile >> highScore; readFile.close(); }

    sf::Text scoreText(font), highScoreText(font), gameOverText(font);
    scoreText.setCharacterSize(60);
    scoreText.setFillColor(sf::Color::White);
    scoreText.setOutlineThickness(3);
    scoreText.setOutlineColor(sf::Color::Black);
    scoreText.setPosition({ 175.f, 20.f });
    scoreText.setString("0");

    highScoreText.setCharacterSize(20);
    highScoreText.setFillColor(sf::Color::Yellow);
    highScoreText.setPosition({ 10.f, 10.f });
    highScoreText.setString("Best: " + std::to_string(highScore));

    gameOverText.setString("VOLCANO CRASH!\nPress R to Restart");
    gameOverText.setCharacterSize(30);
    gameOverText.setFillColor(sf::Color::Red);
    gameOverText.setOutlineThickness(2);
    sf::FloatRect textBounds = gameOverText.getGlobalBounds();
    gameOverText.setOrigin({ textBounds.size.x / 2.f, textBounds.size.y / 2.f });
    gameOverText.setPosition({ 200.f, 300.f });

    // --- GAMEPLAY CONSTANTS ---
    float velocity = 0.f;
    const float gravity = 0.5f, flapStrength = -8.0f;
    std::vector<Mountain> mountains;
    sf::Clock mtnClock;
    float spawnTimer = 2.0f;

    while (window.isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) window.close();

            if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
                if (keyPressed->code == sf::Keyboard::Key::Space && !isGameOver) {
                    velocity = flapStrength;
                }
                if (keyPressed->code == sf::Keyboard::Key::R && isGameOver) {
                    isGameOver = false;
                    score = 0;
                    velocity = 0;
                    dragon.setPosition({ 100.f, 300.f });
                    dragon.setRotation(sf::degrees(0));
                    mountains.clear();
                    mtnClock.restart();
                    scoreText.setString("0");
                }
            }
        }

        if (!isGameOver) {
            velocity += gravity;
            dragon.move({ 0.f, velocity });
            dragon.setRotation(sf::degrees(std::clamp(velocity * 3.0f, -30.f, 45.f)));

            if (mtnClock.getElapsedTime().asSeconds() > spawnTimer) {
                mountains.push_back(Mountain(500.f, mtnTexture));
                mtnClock.restart();
            }

            for (int i = 0; i < (int)mountains.size(); i++) {
                mountains[i].update();

                if (!mountains[i].passed && dragon.getPosition().x > mountains[i].bottomMtn.getPosition().x) {
                    score++;
                    mountains[i].passed = true;
                    scoreText.setString(std::to_string(score));
                }

                // Tight Hitbox for fair gameplay
                sf::FloatRect dBounds = dragon.getGlobalBounds();
                sf::FloatRect dragonHitbox({ dBounds.position.x + dBounds.size.x * 0.3f,
                                             dBounds.position.y + dBounds.size.y * 0.3f },
                    { dBounds.size.x * 0.4f, dBounds.size.y * 0.4f });

                if (dragonHitbox.findIntersection(mountains[i].topMtn.getGlobalBounds()) ||
                    dragonHitbox.findIntersection(mountains[i].bottomMtn.getGlobalBounds()) ||
                    dragon.getPosition().y > 590 || dragon.getPosition().y < 10) {

                    isGameOver = true;
                    if (score > highScore) {
                        highScore = score;
                        highScoreText.setString("Best: " + std::to_string(highScore));
                        std::ofstream writeFile("highscore.txt");
                        writeFile << highScore;
                    }
                }

                if (mountains[i].bottomMtn.getPosition().x < -300.f) {
                    mountains.erase(mountains.begin() + i);
                    i--;
                }
            }
        }

        // --- RENDER SECTION ---
        window.clear(sf::Color(30, 10, 10)); // Dark red clear color
        window.draw(bgSprite);

        for (auto& m : mountains) {
            m.draw(window);
        }

        window.draw(dragon);
        window.draw(scoreText);
        window.draw(highScoreText);

        if (isGameOver) {
            window.draw(gameOverText);
        }

        window.display();
    }
    return 0;
}