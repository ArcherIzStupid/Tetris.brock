#include <iostream>
#include <SFML/Graphics.hpp>
#include <vector>
#include <list>
#include <iterator>
#include <ctime>
#include <string>
#include <cmath>
#include <cstring>

enum class GameState {
    TITLE,
    PLAYING,
    GAME_OVER
};

// Configuration constants matching NES Tetris (at 60 FPS)
const float DAS_DELAY = 16.0f / 60.0f;  // ~0.266 seconds
const float DAS_SPEED = 6.0f / 60.0f;   // ~0.100 seconds

bool leftHeld = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A);
bool rightHeld = sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D);

// State variables
sf::Keyboard::Key activeDirection = sf::Keyboard::Key::Unknown;
float dasTimer = 0.0f;
bool isInitialTapHandled = false;
bool isDasCharged = false; // Tracks if the initial delay has passed

bool collisionThisDrop = false;

struct Point { int x, y; };

// --- STANDARD TETRIS GEOMETRIC LAYOUT CENTERS ---
const Point shapes[7][4] = {
    { {0,1}, {1,1}, {2,1}, {3,1} }, // I
    { {0,0}, {1,0}, {1,1}, {2,1} }, // Z
    { {1,0}, {2,0}, {0,1}, {1,1} }, // S
    { {1,0}, {0,1}, {1,1}, {2,1} }, // T
    { {0,0}, {0,1}, {1,1}, {2,1} }, // L
    { {2,0}, {0,1}, {1,1}, {2,1} }, // J
    { {0,0}, {1,0}, {0,1}, {1,1} }  // O
};

const int GRID_WIDTH = 10;
const int GRID_HEIGHT = 20;

const sf::Color pieceColors[] = {
    sf::Color::Cyan, sf::Color::Red, sf::Color::Green, sf::Color::Magenta,
    sf::Color{255, 165, 0}, sf::Color::Blue, sf::Color::Yellow
};

class Tetromino;
bool checkCollision(const Tetromino& piece, sf::Vector2i nextPos, const int matrix[GRID_HEIGHT][GRID_WIDTH]);

class Tetromino {
public:
    Point blocks[4];
    int colorId;
    int typeId;

    void spawn(int type) {
        typeId = type;
        colorId = type + 1;
        for (int i = 0; i < 4; i++) {
            blocks[i] = shapes[type][i];
        }
    }

    // --- GEOMETRIC ROTATION ENGINE ---
    void rotate(const int matrix[GRID_HEIGHT][GRID_WIDTH], sf::Vector2i& currentPos) {
        if (typeId == 6) return; // The square 'O' piece doesn't need to rotate

        Tetromino tempPiece = *this;

        if (typeId == 0) {
            // 'I' Long Piece 4x4 Grid Matrix Pivot
            for (int i = 0; i < 4; i++) {
                int oldX = blocks[i].x;
                int oldY = blocks[i].y;
                tempPiece.blocks[i].x = 2 - (oldY - 1);
                tempPiece.blocks[i].y = 1 + (oldX - 1);
            }
        } else {
            Point pivot = {1, 1};

            for (int i = 0; i < 4; i++) {
                int relativeX = blocks[i].x - pivot.x;
                int relativeY = blocks[i].y - pivot.y;

                tempPiece.blocks[i].x = pivot.x - relativeY;
                tempPiece.blocks[i].y = pivot.y + relativeX;
            }
        }

        // Apply Wall-Kick/Collision verification
        if (!checkCollision(tempPiece, currentPos, matrix)) {
            *this = tempPiece;
        }
    }
};

bool checkCollision(const Tetromino& piece, sf::Vector2i nextPos, const int matrix[GRID_HEIGHT][GRID_WIDTH]) {
    for (int i = 0; i < 4; i++) {
        int targetX = nextPos.x + piece.blocks[i].x;
        int targetY = nextPos.y + piece.blocks[i].y;

        if (targetX < 0 || targetX >= GRID_WIDTH) {
            collisionThisDrop = true;
            return true;
        }
        if (targetY >= GRID_HEIGHT) {
            collisionThisDrop = true;
            return true;
        }

        if (targetY >= 0 && matrix[targetY][targetX] > 0) {
            collisionThisDrop = true;
            return true;
        }
    }
    return false;
}

void lockPieceToGrid(const Tetromino& piece, sf::Vector2i pos, int matrix[GRID_HEIGHT][GRID_WIDTH]) {
    for (int i = 0; i < 4; i++) {
        int gridX = pos.x + piece.blocks[i].x;
        int gridY = pos.y + piece.blocks[i].y;
        if (gridY >= 0 && gridY < GRID_HEIGHT && gridX >= 0 && gridX < GRID_WIDTH) {
            matrix[gridY][gridX] = piece.colorId;
        }
    }
}

// Finds all completed rows without collapsing them yet
std::vector<int> findFullLines(const int matrix[GRID_HEIGHT][GRID_WIDTH]) {
    std::vector<int> fullRows;
    for (int y = 0; y < GRID_HEIGHT; y++) {
        bool lineComplete = true;
        for (int x = 0; x < GRID_WIDTH; x++) {
            if (matrix[y][x] == 0) {
                lineComplete = false;
                break;
            }
        }
        if (lineComplete) {
            fullRows.push_back(y);
        }
    }
    return fullRows;
}

// Collapses the specified rows after the animation finishes
void collapseLines(int matrix[GRID_HEIGHT][GRID_WIDTH], const std::vector<int>& clearedRows) {
    for (int row : clearedRows) {
        for (int dropY = row; dropY > 0; dropY--) {
            for (int x = 0; x < GRID_WIDTH; x++) {
                matrix[dropY][x] = matrix[dropY - 1][x];
            }
        }
        for (int x = 0; x < GRID_WIDTH; x++) {
            matrix[0][x] = 0;
        }
    }
}

void drawPiece(sf::RenderWindow& window, const Tetromino& piece, sf::Vector2i piecePosition, float blockW, float blockH, float offsetX, float offsetY) {
    sf::RectangleShape blockSprite(sf::Vector2f(blockW - 1.f, blockH - 1.f));
    blockSprite.setFillColor(pieceColors[piece.colorId - 1]);

    for (int i = 0; i < 4; i++) {
        float screenX = offsetX + static_cast<float>(piecePosition.x + piece.blocks[i].x) * blockW;
        float screenY = offsetY + static_cast<float>(piecePosition.y + piece.blocks[i].y) * blockH;

        blockSprite.setPosition({screenX, screenY});
        window.draw(blockSprite);
    }
}

void drawBoardMatrix(sf::RenderWindow& window, const int matrix[GRID_HEIGHT][GRID_WIDTH], float blockW, float blockH, float offsetX, float offsetY) {
    sf::RectangleShape blockSprite(sf::Vector2f(blockW - 1.f, blockH - 1.f));

    for (int y = 0; y < GRID_HEIGHT; ++y) {
        for (int x = 0; x < GRID_WIDTH; ++x) {
            if (matrix[y][x] > 0) {
                int colorIdx = matrix[y][x] - 1;
                blockSprite.setFillColor(pieceColors[colorIdx]);

                float screenX = offsetX + static_cast<float>(x) * blockW;
                float screenY = offsetY + static_cast<float>(y) * blockH;

                blockSprite.setPosition({screenX, screenY});
                window.draw(blockSprite);
            }
        }
    }
}

void updateInput(float dt, sf::Vector2i& currentPiecePos, const Tetromino& currentPiece, const int boardGrid[GRID_HEIGHT][GRID_WIDTH]) {
    sf::Keyboard::Key currentHeldKey = sf::Keyboard::Key::Unknown;
    sf::Vector2i moveDir(0, 0);

    if (leftHeld && !rightHeld) {
        currentHeldKey = sf::Keyboard::Key::A;
        moveDir = sf::Vector2i(-1, 0);
    } else if (rightHeld && !leftHeld) {
        currentHeldKey = sf::Keyboard::Key::D;
        moveDir = sf::Vector2i(1, 0);
    }

    // Reset DAS only when the player releases or switches direction
    if (currentHeldKey != activeDirection) {
        activeDirection = currentHeldKey;
        dasTimer = 0.0f;
        isInitialTapHandled = false;
        isDasCharged = false;
    }

    if (activeDirection != sf::Keyboard::Key::Unknown) {
        if (!isInitialTapHandled) {
            sf::Vector2i nextPos = currentPiecePos + moveDir;
            if (!checkCollision(currentPiece, nextPos, boardGrid)) {
                currentPiecePos = nextPos;
            }
            isInitialTapHandled = true;
            dasTimer = 0.0f;
        }
        else {
            dasTimer += dt;

            if (!isDasCharged) {
                // Wait for the initial 16-frame hold delay
                if (dasTimer >= DAS_DELAY) {
                    sf::Vector2i nextPos = currentPiecePos + moveDir;
                    if (!checkCollision(currentPiece, nextPos, boardGrid)) {
                        currentPiecePos = nextPos;
                    }
                    isDasCharged = true;
                    dasTimer -= DAS_DELAY; // Keep leftover frame time for smooth speed
                }
            }
            else {
                // Repeat every 6 frames while held
                while (dasTimer >= DAS_SPEED) {
                    sf::Vector2i nextPos = currentPiecePos + moveDir;
                    if (!checkCollision(currentPiece, nextPos, boardGrid)) {
                        currentPiecePos = nextPos;
                    }
                    dasTimer -= DAS_SPEED;
                }
            }
        }
    }
}

int main()
{
    unsigned int screenWidth = 740;
    unsigned int screenHight = 740;

    // Load assets once
    sf::Texture backgroundTexture;
    if (!backgroundTexture.loadFromFile("/Users/student/Archer/C++/Tetris/Background.jpg.png")) {
        std::cout << "Error: Could not load image file!" << std::endl;
        return -1;
    }

    sf::Font font;
    if (!font.openFromFile("/Users/student/Archer/C++/Tetris/arial/ARIAL.TTF")) {
        std::cout << "Error: Could not load font file! Text will not render.\n";
    }

    srand(static_cast<unsigned int>(time(0)));

    // Window stays open across Title, Playing, and Game Over states
    sf::RenderWindow window(sf::VideoMode({screenWidth, screenHight}), "Tetris.brock");
    sf::Sprite background(backgroundTexture);
    window.requestFocus();

    GameState currentState = GameState::TITLE;
    int selectedStartLevel = 0;

    float tileWidth = static_cast<float>(screenWidth) / 20.f;
    float tileHeight = static_cast<float>(screenHight) / 20.f;

    float startX = 5.f * tileWidth;
    float endX = 15.f * tileWidth;
    float startY = 0.f;
    float endY = 20.f * tileHeight;

    int boardGrid[GRID_HEIGHT][GRID_WIDTH] = { 0 };

    std::list<float> dropSpeeds = {
        48/60.f, 43/60.f, 38/60.f, 33/60.f, 28/60.f, 23/60.f, 18/60.f, 13/60.f, 8/60.f, 6/60.f, 5/60.f,
        5/60.f,  5/60.f,  4/60.f,  4/60.f,  4/60.f,  3/60.f,  3/60.f,  3/60.f,  2/60.f,  2/60.f,
        2/60.f,  2/60.f,  2/60.f,  2/60.f,  2/60.f,  2/60.f,  2/60.f,  2/60.f,  1/60.f
    };

    int score = 0;
    int totalLinesCleared = 0;
    int level = 0;
    int startingLevel = 0;
    float dropSpeed = *dropSpeeds.begin();
    // --- TITLE SCREEN UI SETUP ---
    sf::RectangleShape titleBackdrop({tileWidth * 12.f, tileHeight * 11.f});
    titleBackdrop.setPosition({tileWidth * 4.f, tileHeight * 4.f});
    titleBackdrop.setFillColor(sf::Color(0, 0, 0, 210));
    titleBackdrop.setOutlineColor(sf::Color::White);
    titleBackdrop.setOutlineThickness(3.f);
    sf::Text gameTitleText(font, "TETRIS.BROCK", 44);
    gameTitleText.setFillColor(sf::Color::Cyan);
    gameTitleText.setPosition({tileWidth * 5.2f, tileHeight * 5.2f});
    sf::Text levelSelectText(font, "START LEVEL: < 0 >", 26);
    levelSelectText.setFillColor(sf::Color::White);
    levelSelectText.setPosition({tileWidth * 6.2f, tileHeight * 9.f});
    sf::Text pressStartText(font, "PRESS ENTER TO START", 22);
    pressStartText.setFillColor(sf::Color::Yellow);
    pressStartText.setPosition({tileWidth * 6.1f, tileHeight * 12.f});
    // --- GAME OVER UI SETUP ---
    sf::Text gameOverTitleText(font, "GAME OVER", 42);
    gameOverTitleText.setFillColor(sf::Color::Red);
    gameOverTitleText.setPosition({tileWidth * 6.3f, tileHeight * 6.f});
    sf::Text finalScoreText(font, "FINAL SCORE: 0", 26);
    finalScoreText.setFillColor(sf::Color::Yellow);
    finalScoreText.setPosition({tileWidth * 6.5f, tileHeight * 9.f});
    sf::Text returnTitleText(font, "PRESS ENTER FOR TITLE", 20);
    returnTitleText.setFillColor(sf::Color::White);
    returnTitleText.setPosition({tileWidth * 6.2f, tileHeight * 12.f});
    // --- GAMEPLAY UI FONTS & TEXT SETUP ---
    sf::Text scoreTitleText(font, "SCORE", 24);
    scoreTitleText.setFillColor(sf::Color::White);
    scoreTitleText.setPosition({tileWidth * 1.f, tileHeight * 2.f});
    sf::Text scoreValueText(font, "0", 24);
    scoreValueText.setFillColor(sf::Color::Yellow);
    scoreValueText.setPosition({tileWidth * 1.f, tileHeight * 3.f});
    sf::Text levelTitleText(font, "LEVEL", 24);
    levelTitleText.setFillColor(sf::Color::White);
    levelTitleText.setPosition({tileWidth * 1.f, tileHeight * 5.f});
    sf::Text levelValueText(font, "0", 24);
    levelValueText.setFillColor(sf::Color::Cyan);
    levelValueText.setPosition({tileWidth * 1.f, tileHeight * 6.f});
    sf::Text linesTitleText(font, "LINES", 24);
    linesTitleText.setFillColor(sf::Color::White);
    linesTitleText.setPosition({tileWidth * 1.f, tileHeight * 8.f});
    sf::Text linesValueText(font, "0", 24);
    linesValueText.setFillColor(sf::Color::Green);
    linesValueText.setPosition({tileWidth * 1.f, tileHeight * 9.f});
    sf::RectangleShape UIwindow({tileWidth * 3.5f, tileHeight * 9.f});
    UIwindow.setPosition({tileWidth * 0.75f, tileHeight * 1.5f});
    UIwindow.setFillColor(sf::Color(0, 0, 0, 180));
    UIwindow.setOutlineColor(sf::Color::White);
    UIwindow.setOutlineThickness(2.f);
    Tetromino currentPiece;
    sf::Vector2i currentPiecePos(3, 0);
    sf::Clock gameClock;
    float dropTimer = 0.f;
    float lockTimer = 0.f;
    // --- NEXT PIECE SETUP ---
    Tetromino nextPiece;
    sf::RectangleShape nextWindow({tileWidth * 3.5f, tileHeight * 5.f});
    nextWindow.setPosition({tileWidth * 15.75f, tileHeight * 1.5f});
    nextWindow.setFillColor(sf::Color(0, 0, 0, 180));
    nextWindow.setOutlineColor(sf::Color::White);
    nextWindow.setOutlineThickness(2.f);
    sf::Text nextTitleText(font, "NEXT", 24);
    nextTitleText.setFillColor(sf::Color::White);
    nextTitleText.setPosition({tileWidth * 16.25f, tileHeight * 2.f});
    sf::RectangleShape playfieldBackdrop({endX - startX, endY - startY});
    playfieldBackdrop.setPosition({startX, startY});
    playfieldBackdrop.setFillColor(sf::Color::Black);
    sf::VertexArray gridLines(sf::PrimitiveType::Lines, 64);
    sf::Color lineVisualColor{255, 255, 255, 50};
    size_t vertexIndex = 0;
    for (int i = 0; i <= 10; ++i) {
    float x = startX + (i * tileWidth);
    gridLines[vertexIndex++] = sf::Vertex({x, startY}, lineVisualColor);
    gridLines[vertexIndex++] = sf::Vertex({x, endY}, lineVisualColor);
    }
    for (int j = 0; j <= 20; ++j) {
    float y = startY + (j * tileHeight);
    gridLines[vertexIndex++] = sf::Vertex({startX, y}, lineVisualColor);
    gridLines[vertexIndex++] = sf::Vertex({endX, y}, lineVisualColor);
    }
    sf::RectangleShape playfieldBorder({endX - startX, endY - startY});
    playfieldBorder.setPosition({startX, startY});
    playfieldBorder.setFillColor(sf::Color::Transparent);
    playfieldBorder.setOutlineColor(sf::Color::Black);
    playfieldBorder.setOutlineThickness(4.f);
    bool spaceHeld = false;
    const float SOFT_DROP_SPEED = 2.f / 60.f;
    // --- LINE CLEAR ANIMATION STATE ---
    bool isClearingLines = false;
    float lineClearTimer = 0.f;
    int clearStep = 0;
    const float CLEAR_STEP_DELAY = 3.f / 60.f;
    std::vector clearingRows;
    // --- PAUSE MENU SETUP ---
    bool isPaused = false;
    int pauseSelection = 0; // 0 = Resume, 1 = Settings, 2 = Restart, 3 = Title
    sf::Text pausedTitleText(font, "PAUSED", 36);
    pausedTitleText.setFillColor(sf::Color::White);
    pausedTitleText.setPosition({startX + tileWidth * 2.2f, tileHeight * 6.f});
    sf::Text resumeOptionText(font, "> RESUME", 24);
    resumeOptionText.setFillColor(sf::Color::Yellow);
    resumeOptionText.setPosition({startX + tileWidth * 2.5f, tileHeight * 9.f});
    sf::Text settingsOptionText(font, "  SETTINGS", 24);
    settingsOptionText.setFillColor(sf::Color::White);
    settingsOptionText.setPosition({startX + tileWidth * 2.5f, tileHeight * 10.5f});
    sf::Text restartOptionText(font, "  RESTART", 24);
    restartOptionText.setFillColor(sf::Color::White);
    restartOptionText.setPosition({startX + tileWidth * 2.5f, tileHeight * 12.f});
    sf::Text titleOptionText(font, "  TITLE", 24);
    titleOptionText.setFillColor(sf::Color::White);
    titleOptionText.setPosition({startX + tileWidth * 2.5f, tileHeight * 13.5f});
    float flashTimer = 20.f / 60.f;
    float flashTime = 0.f;
    // Helper lambda to initialize/reset a fresh game
    auto startNewGame = [&](int startLvl) {
    leftHeld = false;
    rightHeld = false;
    spaceHeld = false;
    activeDirection = sf::Keyboard::Key::Unknown;
    dasTimer = 0.0f;
    isInitialTapHandled = false;
    isDasCharged = false;
    collisionThisDrop = false;
    std::memset(boardGrid, 0, sizeof(boardGrid));
    score = 0;
    totalLinesCleared = 0;
    level = startLvl;
    startingLevel = startLvl;
    dropSpeed = (level > 29) ? (1.f / 60.f) : *std::next(dropSpeeds.begin(), level);
    dropTimer = 0.f;
    lockTimer = 0.f;
    isClearingLines = false;
    clearingRows.clear();
    isPaused = false;
    flashTime = 0.f;
    currentPiece.spawn(rand() % 7);
    currentPiecePos = sf::Vector2i(3, 0);
    nextPiece.spawn(rand() % 7);
    scoreValueText.setString("0");
    levelValueText.setString(std::to_string(level));
    linesValueText.setString("0");
    currentState = GameState::PLAYING;
    };
    // Helper lambda to spawn the next piece and check for Game Over
    auto spawnNextAndCheckGameOver = & {
    currentPiece = nextPiece;
    currentPiecePos = sf::Vector2i(3, 0);
    nextPiece.spawn(rand() % 7);
    spaceHeld = false;
    if (checkCollision(currentPiece, currentPiecePos, boardGrid)) {
    finalScoreText.setString("FINAL SCORE: " + std::to_string(score));
    currentState = GameState::GAME_OVER;
    }
    };
    while (window.isOpen())
    {
    float timeDelta = gameClock.restart().asSeconds();
    while (const std::optionalsf::Event event = window.pollEvent())
    {
    if (event->issf::Event::Closed()) {
    window.close();
    return 0;
    }
    // Automatically pause if window loses focus during active play
    if (event->issf::Event::FocusLost() && currentState == GameState::PLAYING) {
    isPaused = true;
    pauseSelection = 0;
    leftHeld = false;
    rightHeld = false;
    spaceHeld = false;
    }
    if (window.hasFocus()) {
    if (const auto* keyPressed = event->getIfsf::Event::KeyPressed()) {
    // --- 1. TITLE SCREEN INPUT ---
    if (currentState == GameState::TITLE) {
    if (keyPressed->code == sf::Keyboard::Key::Left || keyPressed->code == sf::Keyboard::Key::A) {
    selectedStartLevel = (selectedStartLevel > 0) ? selectedStartLevel - 1 : 19;
    levelSelectText.setString("START LEVEL: < " + std::to_string(selectedStartLevel) + " >");
    }
    else if (keyPressed->code == sf::Keyboard::Key::Right || keyPressed->code == sf::Keyboard::Key::D) {
    selectedStartLevel = (selectedStartLevel < 19) ? selectedStartLevel + 1 : 0;
    levelSelectText.setString("START LEVEL: < " + std::to_string(selectedStartLevel) + " >");
    }
    else if (keyPressed->code == sf::Keyboard::Key::Enter) {
    startNewGame(selectedStartLevel);
    }
    }
    // --- 2. GAME OVER INPUT ---
    else if (currentState == GameState::GAME_OVER) {
    if (keyPressed->code == sf::Keyboard::Key::Enter) {
    currentState = GameState::TITLE;
    }
    }
    // --- 3. PLAYING INPUT ---
    else if (currentState == GameState::PLAYING) {
    if (keyPressed->code == sf::Keyboard::Key::Escape) {
    isPaused = !isPaused;
    pauseSelection = 0;
    leftHeld = false;
    rightHeld = false;
    spaceHeld = false;
    }
    else if (isPaused) {
    if (keyPressed->code == sf::Keyboard::Key::Up || keyPressed->code == sf::Keyboard::Key::W) {
    pauseSelection = (pauseSelection > 0) ? pauseSelection - 1 : 3;
    }
    else if (keyPressed->code == sf::Keyboard::Key::Down || keyPressed->code == sf::Keyboard::Key::S) {
    pauseSelection = (pauseSelection < 3) ? pauseSelection + 1 : 0;
    }
    else if (keyPressed->code == sf::Keyboard::Key::Enter || keyPressed->code == sf::Keyboard::Key::Space) {
    if (pauseSelection == 0) {
    isPaused = false;
    } else {
    isPaused = false;
    currentState = GameState::TITLE;
    }
    }
    }
    else {
    if (keyPressed->code == sf::Keyboard::Key::A) {
    leftHeld = true;
    }
    else if (keyPressed->code == sf::Keyboard::Key::D) {
    rightHeld = true;
    }
    else if (keyPressed->code == sf::Keyboard::Key::Space) {
    spaceHeld = true;
    }
    else if (!isClearingLines && keyPressed->code == sf::Keyboard::Key::Left) {
    currentPiece.rotate(boardGrid, currentPiecePos);
    currentPiece.rotate(boardGrid, currentPiecePos);
    currentPiece.rotate(boardGrid, currentPiecePos);
    }
    else if (!isClearingLines && keyPressed->code == sf::Keyboard::Key::Right) {
    currentPiece.rotate(boardGrid, currentPiecePos);
    }
    }
    }
    }
    if (const auto* keyReleased = event->getIfsf::Event::KeyReleased()) {
    if (keyReleased->code == sf::Keyboard::Key::A) {
    leftHeld = false;
    }
    else if (keyReleased->code == sf::Keyboard::Key::D) {
    rightHeld = false;
    }
    else if (keyReleased->code == sf::Keyboard::Key::Space) {
    spaceHeld = false;
    }
    }
    }
    }
    // --- GAMEPLAY UPDATES ---
    if (currentState == GameState::PLAYING && window.hasFocus() && !isPaused) {
    if (isClearingLines) {
    lineClearTimer += timeDelta;
    while (lineClearTimer >= CLEAR_STEP_DELAY && isClearingLines) {
    lineClearTimer -= CLEAR_STEP_DELAY;
    if (clearStep < GRID_WIDTH / 2) {
    int leftCol = clearStep;
    int rightCol = (GRID_WIDTH - 1) - clearStep;
    for (int row : clearingRows) {
    boardGrid[row][leftCol] = 0;
    boardGrid[row][rightCol] = 0;
    }
    clearStep++;
    } else {
    int linesCleared = static_cast(clearingRows.size());
    collapseLines(boardGrid, clearingRows);
    totalLinesCleared += linesCleared;
    if (linesCleared == 1) {
    score += 40 * (level + 1);
    } else if (linesCleared == 2) {
    score += 100 * (level + 1);
    } else if (linesCleared == 3) {
    score += 300 * (level + 1);
    } else if (linesCleared == 4) {
    score += 1200 * (level + 1);
    }
    int calculatedLevel = totalLinesCleared / 10;
    if (calculatedLevel > startingLevel) {
    level = calculatedLevel;
    if (level > 29) {
    dropSpeed = 1.f / 60.f;
    } else {
    dropSpeed = *std::next(dropSpeeds.begin(), level);
    }
    }
    scoreValueText.setString(std::to_string(score));
    levelValueText.setString(std::to_string(level));
    linesValueText.setString(std::to_string(totalLinesCleared));
    clearingRows.clear();
    isClearingLines = false;
    dropTimer = 0.f;
    lockTimer = 0.f;
    spawnNextAndCheckGameOver();
    }
    }
    }
    else {
    dropTimer += timeDelta;
    updateInput(timeDelta, currentPiecePos, currentPiece, boardGrid);
    float currentDropSpeed = dropSpeed;
    if (spaceHeld && SOFT_DROP_SPEED < dropSpeed) {
    currentDropSpeed = SOFT_DROP_SPEED;
    }
    sf::Vector2i belowPos = currentPiecePos + sf::Vector2i(0, 1);
    bool isGrounded = checkCollision(currentPiece, belowPos, boardGrid);
    if (isGrounded) {
    lockTimer += timeDelta;
    dropTimer = 0.f;
    if (lockTimer >= currentDropSpeed) {
    lockPieceToGrid(currentPiece, currentPiecePos, boardGrid);
    lockTimer = 0.f;
    clearingRows = findFullLines(boardGrid);
    if (!clearingRows.empty()) {
    isClearingLines = true;
    lineClearTimer = 0.f;
    clearStep = 0;
    if (clearingRows.size() == 4) {
    flashTime = flashTimer;
    }
    } else {
    spawnNextAndCheckGameOver();
    }
    }
    } else {
    lockTimer = 0.f;
    if (dropTimer >= currentDropSpeed) {
    currentPiecePos = belowPos;
    if (spaceHeld) {
    score += 1;
    scoreValueText.setString(std::to_string(score));
    }
    dropTimer = 0.f;
    }
    }
    }
    }
    // --- RENDER EVERYTHING ---
    window.clear(sf::Color::Black);
    window.draw(background);
    if (currentState == GameState::TITLE) {
    window.draw(titleBackdrop);
    window.draw(gameTitleText);
    window.draw(levelSelectText);
    window.draw(pressStartText);
    }
    else {
    // Draw Playfield & Side Panels (for both PLAYING and GAME_OVER)
    window.draw(UIwindow);
    window.draw(nextWindow);
    window.draw(playfieldBackdrop);
    if (!isPaused) {
    drawBoardMatrix(window, boardGrid, tileWidth, tileHeight, startX, startY);
    if (!isClearingLines && currentState == GameState::PLAYING) {
    drawPiece(window, currentPiece, currentPiecePos, tileWidth, tileHeight, startX, startY);
    }
    window.draw(gridLines);
    } else {
    resumeOptionText.setString((pauseSelection == 0) ? "> RESUME" : "  RESUME");
    resumeOptionText.setFillColor((pauseSelection == 0) ? sf::Color::Yellow : sf::Color::White);
    settingsOptionText.setString((pauseSelection == 1) ? "> SETTINGS" : "  SETTINGS");
    settingsOptionText.setFillColor((pauseSelection == 1) ? sf::Color::Yellow : sf::Color::White);
    restartOptionText.setString((pauseSelection == 2) ? "> RESTART" : "  RESTART");
    restartOptionText.setFillColor((pauseSelection == 2) ? sf::Color::Yellow : sf::Color::White);
    titleOptionText.setString((pauseSelection == 3) ? "> TITLE" : "  TITLE");
    titleOptionText.setFillColor((pauseSelection == 3) ? sf::Color::Yellow : sf::Color::White);
    window.draw(pausedTitleText);
    window.draw(resumeOptionText);
    window.draw(settingsOptionText);
    window.draw(restartOptionText);
    window.draw(titleOptionText);
    }
    window.draw(playfieldBorder);
    window.draw(scoreTitleText);
    window.draw(scoreValueText);
    window.draw(levelTitleText);
    window.draw(levelValueText);
    window.draw(linesTitleText);
    window.draw(linesValueText);
    window.draw(nextTitleText);
    if (!isPaused) {
    float previewTileW = tileWidth * 0.75f;
    float previewTileH = tileHeight * 0.75f;
    float previewOffsetX = tileWidth * 16.35f;
    float previewOffsetY = tileHeight * 3.5f;
    if (nextPiece.typeId == 0) {
    previewOffsetX -= previewTileW * 0.5f;
    } else if (nextPiece.typeId == 6) {
    previewOffsetX += previewTileW * 0.5f;
    }
    drawPiece(window, nextPiece, sf::Vector2i(0, 0), previewTileW, previewTileH, previewOffsetX, previewOffsetY);
    }
    // Draw Game Over overlay on top of the frozen board
    if (currentState == GameState::GAME_OVER) {
    window.draw(titleBackdrop);
    window.draw(gameOverTitleText);
    window.draw(finalScoreText);
    window.draw(returnTitleText);
    }
    if (flashTime > 0.f) {
    int remainingFrames = static_cast(flashTime / (1.f / 60.f));
    if (remainingFrames % 4 < 2) {
    window.clear(sf::Color::White);
    }
    flashTime -= timeDelta;
    }
    }
    window.display();
    }
    return 0;
    }
