#include <iostream>
#include <SFML/Graphics.hpp>
#include <SFML/Window.hpp>
#include <vector>
#include <list>
#include <iterator>
#include <ctime>
#include <string>
#include <cmath>
#include <cstring>
#include <optional>
#include <algorithm>
#include <fstream>
#include "json/json-develop/single_include/nlohmann/json.hpp"
#include <queue>
#include <random>

using json = nlohmann::json;

enum class GameOptions {
    StartingLevel,
    GameType,
    totalItems
};

enum class GameTypes {
    Human,
    AI
};

enum class TitleOptions {
    Play,
    Settings,
    Stats
};

// --- PLAYER SAVE DATA STRUCTURES ---
struct GameRecord {
    int startingLevel = 0;
    int endingLevel = 0;
    int linesCleared = 0;
    int points = 0;
    GameTypes gameType;
};

struct PlayerSaveData {
    int highScore = 0;
    int totalLinesCleared = 0;
    int totalGamesPlayed = 0;
    std::vector<GameRecord> games;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(GameRecord, startingLevel, endingLevel, linesCleared, points, gameType)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(PlayerSaveData, highScore, totalLinesCleared, totalGamesPlayed, games)

void recordGameOver(int startLvl, int endLvl, int lines, int pts, GameTypes gameType, const std::string& filename = "PlayerDat.json") {
    PlayerSaveData saveData;

    // 1. Load existing save file if it exists
    std::ifstream inFile(filename);
    if (inFile.is_open()) {
        try {
            json j;
            inFile >> j;
            saveData = j.get<PlayerSaveData>();
        } catch (const json::exception& e) {
            std::cerr << "Warning: Could not parse " << filename << ", creating new save (" << e.what() << ")\n";
        }
        inFile.close();
    }

    // 2. Append this run and update lifetime totals
    saveData.games.push_back({startLvl, endLvl, lines, pts, gameType});
    saveData.totalGamesPlayed += 1;
    saveData.totalLinesCleared += lines;
    if (pts > saveData.highScore && gameType != GameTypes::AI) {
        saveData.highScore = pts;
    }

    // 3. Save updated data back to PlayerDat.json
    std::ofstream outFile(filename);
    if (outFile.is_open()) {
        json j = saveData;
        outFile << j.dump(4);
    } else {
        std::cerr << "Error: Could not open " << filename << " for writing.\n";
    }
}

enum class GameState {
    TITLE,
    PLAYING,
    GAME_OVER
};

enum class SettingsOptions {
    dasDelayMs,
    dasSpeedMs,
    showAnimations,
    moveLeft,
    moveRight,
    softDrop,
    hardDrop,
    rotateCW,
    rotateCCW,
    holdCurrentPiece,
    totalItems
};

enum class AiAction {
    Hold,
    Left,
    Right,
    RotateCW,
    RotateCCW,
    Down,
    HardDrop
};

SettingsOptions selectedOption = SettingsOptions::dasDelayMs;

// Configurable DAS / ARR settings (initialized near NES Tetris 60 FPS defaults)
float dasDelayMs = 270.0f; // ~16 frames at 60fps
float dasSpeedMs = 100.0f; // ~6 frames at 60fps
bool showAnimations = true;

// Configurable Key Bindings
sf::Keyboard::Key keyMoveLeft  = sf::Keyboard::Key::A;
sf::Keyboard::Key keyMoveRight = sf::Keyboard::Key::D;
sf::Keyboard::Key keySoftDrop  = sf::Keyboard::Key::Space;
sf::Keyboard::Key keyHardDrop  = sf::Keyboard::Key::S;
sf::Keyboard::Key keyRotateCCW = sf::Keyboard::Key::Left;
sf::Keyboard::Key keyRotateCW  = sf::Keyboard::Key::Right;
sf::Keyboard::Key keyHold = sf::Keyboard::Key::F;

bool leftHeld = false;
bool rightHeld = false;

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

// Helper to convert SFML 3 Key enum to readable string for the Settings UI
std::string keyToString(sf::Keyboard::Key key) {
    switch (key) {
        case sf::Keyboard::Key::A: return "A";
        case sf::Keyboard::Key::B: return "B";
        case sf::Keyboard::Key::C: return "C";
        case sf::Keyboard::Key::D: return "D";
        case sf::Keyboard::Key::E: return "E";
        case sf::Keyboard::Key::F: return "F";
        case sf::Keyboard::Key::G: return "G";
        case sf::Keyboard::Key::H: return "H";
        case sf::Keyboard::Key::I: return "I";
        case sf::Keyboard::Key::J: return "J";
        case sf::Keyboard::Key::K: return "K";
        case sf::Keyboard::Key::L: return "L";
        case sf::Keyboard::Key::M: return "M";
        case sf::Keyboard::Key::N: return "N";
        case sf::Keyboard::Key::O: return "O";
        case sf::Keyboard::Key::P: return "P";
        case sf::Keyboard::Key::Q: return "Q";
        case sf::Keyboard::Key::R: return "R";
        case sf::Keyboard::Key::S: return "S";
        case sf::Keyboard::Key::T: return "T";
        case sf::Keyboard::Key::U: return "U";
        case sf::Keyboard::Key::V: return "V";
        case sf::Keyboard::Key::W: return "W";
        case sf::Keyboard::Key::X: return "X";
        case sf::Keyboard::Key::Y: return "Y";
        case sf::Keyboard::Key::Z: return "Z";
        case sf::Keyboard::Key::Num0: return "0";
        case sf::Keyboard::Key::Num1: return "1";
        case sf::Keyboard::Key::Num2: return "2";
        case sf::Keyboard::Key::Num3: return "3";
        case sf::Keyboard::Key::Num4: return "4";
        case sf::Keyboard::Key::Num5: return "5";
        case sf::Keyboard::Key::Num6: return "6";
        case sf::Keyboard::Key::Num7: return "7";
        case sf::Keyboard::Key::Num8: return "8";
        case sf::Keyboard::Key::Num9: return "9";
        case sf::Keyboard::Key::Left: return "LEFT";
        case sf::Keyboard::Key::Right: return "RIGHT";
        case sf::Keyboard::Key::Up: return "UP";
        case sf::Keyboard::Key::Down: return "DOWN";
        case sf::Keyboard::Key::Space: return "SPACE";
        case sf::Keyboard::Key::LShift: return "L-SHIFT";
        case sf::Keyboard::Key::RShift: return "R-SHIFT";
        case sf::Keyboard::Key::LControl: return "L-CTRL";
        case sf::Keyboard::Key::RControl: return "R-CTRL";
        case sf::Keyboard::Key::Tab: return "TAB";
        default: return "KEY " + std::to_string(static_cast<int>(key));
    }
}

// Move forward (++dir)
SettingsOptions& operator++(SettingsOptions& settingsOption) {
    using IntType = std::underlying_type_t<SettingsOptions>;
    auto next = (static_cast<IntType>(settingsOption) + 1) % static_cast<IntType>(SettingsOptions::totalItems);
    settingsOption = static_cast<SettingsOptions>(next);
    return settingsOption;
}

// Move backward (--dir)
SettingsOptions& operator--(SettingsOptions& settingsOption) {
    using IntType = std::underlying_type_t<SettingsOptions>;
    constexpr auto count = static_cast<IntType>(SettingsOptions::totalItems);
    // Adding 'count' before modulo prevents negative remainders
    auto prev = (static_cast<IntType>(settingsOption) - 1 + count) % count;
    settingsOption = static_cast<SettingsOptions>(prev);
    return settingsOption;
}

// Move forward (++dir)
GameOptions& operator++(GameOptions& settingsOption) {
    using IntType = std::underlying_type_t<GameOptions>;
    auto next = (static_cast<IntType>(settingsOption) + 1) % static_cast<IntType>(GameOptions::totalItems);
    settingsOption = static_cast<GameOptions>(next);
    return settingsOption;
}

// Move backward (--dir)
GameOptions& operator--(GameOptions& settingsOption) {
    using IntType = std::underlying_type_t<GameOptions>;
    constexpr auto count = static_cast<IntType>(GameOptions::totalItems);
    // Adding 'count' before modulo prevents negative remainders
    auto prev = (static_cast<IntType>(settingsOption) - 1 + count) % count;
    settingsOption = static_cast<GameOptions>(prev);
    return settingsOption;
}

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
        currentHeldKey = keyMoveLeft;
        moveDir = sf::Vector2i(-1, 0);
    } else if (rightHeld && !leftHeld) {
        currentHeldKey = keyMoveRight;
        moveDir = sf::Vector2i(1, 0);
    }

    // Reset DAS only when the player releases or switches direction
    if (currentHeldKey != activeDirection) {
        activeDirection = currentHeldKey;
        dasTimer = 0.0f;
        isInitialTapHandled = false;
        isDasCharged = false;
    }

    float dasDelaySec = dasDelayMs / 1000.0f;
    float dasSpeedSec = dasSpeedMs / 1000.0f;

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
                if (dasTimer >= dasDelaySec) {
                    sf::Vector2i nextPos = currentPiecePos + moveDir;
                    if (!checkCollision(currentPiece, nextPos, boardGrid)) {
                        currentPiecePos = nextPos;
                    }
                    isDasCharged = true;
                    dasTimer -= dasDelaySec;
                }
            }
            else {
                while (dasTimer >= dasSpeedSec) {
                    sf::Vector2i nextPos = currentPiecePos + moveDir;
                    if (!checkCollision(currentPiece, nextPos, boardGrid)) {
                        currentPiecePos = nextPos;
                    }
                    dasTimer -= dasSpeedSec;
                }
            }
        }
    }
}

float evaluateBoardCost(const int grid[GRID_HEIGHT][GRID_WIDTH], int linesCleared) {
    int colHeights[GRID_WIDTH] = {0};
    int holes = 0;
    int blocksAboveHoles = 0;
    int rightLaneBlocks = 0;

    // 1. Measure column heights, holes, blocks above holes, and right-well usage
    for (int x = 0; x < GRID_WIDTH; ++x) {
        bool foundTop = false;
        int blocksInCol = 0;

        for (int y = 0; y < GRID_HEIGHT; ++y) {
            if (grid[y][x] > 0) {
                if (!foundTop) {
                    colHeights[x] = GRID_HEIGHT - y;
                    foundTop = true;
                }
                blocksInCol++;
                if (x == GRID_WIDTH - 1) {
                    rightLaneBlocks++;
                }
            } else if (foundTop) {
                holes++;
                blocksAboveHoles += blocksInCol;
            }
        }
    }

    // 2. Measure aggregate height, max height, bumpiness, and unwanted wells
    int aggregateHeight = 0;
    int maxHeight = 0;
    int bumpiness = 0;
    int unwantedWells = 0;

    // Determine the height of the main 9-column stack (cols 0..8)
    int stackMaxHeight = 0;
    for (int x = 0; x < GRID_WIDTH - 1; ++x) {
        if (colHeights[x] > stackMaxHeight) stackMaxHeight = colHeights[x];
    }

    // Switch to survival burn mode once the main stack reaches row 12 (out of 20)
    bool burnMode = (stackMaxHeight >= 10);

    for (int x = 0; x < GRID_WIDTH; ++x) {
        aggregateHeight += colHeights[x];
        if (colHeights[x] > maxHeight) maxHeight = colHeights[x];

        // In Tetris mode, measure bumpiness across cols 0..8; in Burn mode, all 10 cols
        int bumpLimit = burnMode ? (GRID_WIDTH - 1) : (GRID_WIDTH - 2);
        if (x < bumpLimit) {
            bumpiness += std::abs(colHeights[x] - colHeights[x + 1]);
        }

        // Penalize deep 1-wide trenches (in Tetris mode, allow col 9 to be a deep well)
        int wellLimit = burnMode ? GRID_WIDTH : (GRID_WIDTH - 1);
        if (x < wellLimit) {
            int leftH = (x == 0) ? GRID_HEIGHT : colHeights[x - 1];
            int rightH = (x == GRID_WIDTH - 1) ? GRID_HEIGHT : colHeights[x + 1];
            int minNeighbor = std::min(leftH, rightH);
            if (minNeighbor - colHeights[x] >= 3) {
                unwantedWells += (minNeighbor - colHeights[x]);
            }
        }
    }

    // 3. Line clear scoring: hold for Tetrises when safe, burn aggressively when high
    float lineCost = 0.0f;
    if (linesCleared == 4) {
        lineCost = -250.0f; // Always slam a 4-line Tetris!
    } else if (linesCleared > 0) {
        if (burnMode) {
            // Danger zone: strongly reward burning ANY lines to survive
            lineCost = -35.0f * linesCleared;
        } else {
            // Safe zone: slightly discourage 1-2 line clears so it builds up to 4,
            // while allowing 3-line clears if needed
            lineCost = (linesCleared == 3) ? -10.0f : (6.0f * linesCleared);
        }
    }

    // 4. Quadratic danger penalty once stack passes row 12
    float dangerPenalty = 0.0f;
    if (maxHeight > 12) {
        dangerPenalty = std::pow(static_cast<float>(maxHeight - 12), 2.0f) * 3.5f;
    }

    // 5. Weighted sum (Lower = Better)
    float totalCost = 0.0f;
    totalCost += aggregateHeight * (burnMode ? 0.85f : 0.45f);
    totalCost += maxHeight * (burnMode ? 1.50f : 0.75f);
    totalCost += dangerPenalty;
    totalCost += holes * 16.0f;
    totalCost += blocksAboveHoles * 2.00f;
    totalCost += bumpiness * 0.70f;
    totalCost += rightLaneBlocks * (burnMode ? 0.0f : 3.20f);
    totalCost += unwantedWells * 3.20f;
    totalCost += lineCost;

    return totalCost;
}


// --- BFS REACHABILITY SEARCH ---
struct SearchNode {
    Tetromino piece;
    sf::Vector2i pos;
    int rot;
    std::vector<AiAction> actions;
};

struct CandidatePlacement {
    float step1Cost;
    int resultingGrid[GRID_HEIGHT][GRID_WIDTH];
    std::vector<AiAction> actions;
    bool usedHold;
    Tetromino remainingHoldPiece;
    bool hasRemainingHold;
};

// Finds all reachable landings for a piece and appends them to 'candidates'
void collectPiecePlacements(
    const Tetromino& startPiece,
    const int boardGrid[GRID_HEIGHT][GRID_WIDTH],
    bool usedHold,
    const std::optional<Tetromino>& nextHoldState,
    std::vector<CandidatePlacement>& candidates
) {
    int highestBlockY = GRID_HEIGHT;
    for (int y = 0; y < GRID_HEIGHT; ++y) {
        for (int x = 0; x < GRID_WIDTH; ++x) {
            if (boardGrid[y][x] > 0) {
                highestBlockY = y;
                break;
            }
        }
        if (highestBlockY != GRID_HEIGHT) break;
    }

    bool visited[14][24][4] = {{{false}}};
    std::queue<SearchNode> q;

    SearchNode root;
    root.piece = startPiece;
    root.pos = sf::Vector2i(3, 0);
    root.rot = 0;
    if (usedHold) root.actions.push_back(AiAction::Hold);

    if (checkCollision(root.piece, root.pos, boardGrid)) return;

    visited[root.pos.x + 2][root.pos.y + 2][0] = true;
    q.push(root);

    while (!q.empty()) {
        SearchNode curr = q.front();
        q.pop();

        // Project instant HardDrop from current BFS node
        sf::Vector2i dropPos = curr.pos;
        while (!checkCollision(curr.piece, dropPos + sf::Vector2i(0, 1), boardGrid)) {
            dropPos.y += 1;
        }

        CandidatePlacement cand;
        std::memcpy(cand.resultingGrid, boardGrid, sizeof(cand.resultingGrid));
        lockPieceToGrid(curr.piece, dropPos, cand.resultingGrid);

        std::vector<int> cleared = findFullLines(cand.resultingGrid);
        if (!cleared.empty()) {
            collapseLines(cand.resultingGrid, cleared);
        }

        cand.step1Cost = evaluateBoardCost(cand.resultingGrid, static_cast<int>(cleared.size()));
        if (usedHold && !nextHoldState.has_value()) {
            cand.step1Cost += 2.5f; // Slight penalty for burning an empty Hold slot unnecessarily
        }
        cand.actions = curr.actions;
        cand.actions.push_back(AiAction::HardDrop);
        cand.usedHold = usedHold;
        cand.hasRemainingHold = nextHoldState.has_value();
        if (nextHoldState.has_value()) {
            cand.remainingHoldPiece = *nextHoldState;
        }
        candidates.push_back(std::move(cand));

        // 1. Expand Move Left
        sf::Vector2i leftPos = curr.pos + sf::Vector2i(-1, 0);
        if (!checkCollision(curr.piece, leftPos, boardGrid) && !visited[leftPos.x + 2][leftPos.y + 2][curr.rot]) {
            visited[leftPos.x + 2][leftPos.y + 2][curr.rot] = true;
            SearchNode next = curr;
            next.pos = leftPos;
            next.actions.push_back(AiAction::Left);
            q.push(next);
        }

        // 2. Expand Move Right
        sf::Vector2i rightPos = curr.pos + sf::Vector2i(1, 0);
        if (!checkCollision(curr.piece, rightPos, boardGrid) && !visited[rightPos.x + 2][rightPos.y + 2][curr.rot]) {
            visited[rightPos.x + 2][rightPos.y + 2][curr.rot] = true;
            SearchNode next = curr;
            next.pos = rightPos;
            next.actions.push_back(AiAction::Right);
            q.push(next);
        }

        // 3. Expand Move Down (near stack only, for overhang tucks)
        if (curr.pos.y >= highestBlockY - 4) {
            sf::Vector2i downPos = curr.pos + sf::Vector2i(0, 1);
            if (!checkCollision(curr.piece, downPos, boardGrid) && !visited[downPos.x + 2][downPos.y + 2][curr.rot]) {
                visited[downPos.x + 2][downPos.y + 2][curr.rot] = true;
                SearchNode next = curr;
                next.pos = downPos;
                next.actions.push_back(AiAction::Down);
                q.push(next);
            }
        }

        // 4. Expand Rotate CW
        if (curr.piece.typeId != 6) {
            Tetromino rotPiece = curr.piece;
            sf::Vector2i rotPos = curr.pos;
            rotPiece.rotate(boardGrid, rotPos);
            int nextRot = (curr.rot + 1) % 4;

            if (!checkCollision(rotPiece, rotPos, boardGrid) && !visited[rotPos.x + 2][rotPos.y + 2][nextRot]) {
                visited[rotPos.x + 2][rotPos.y + 2][nextRot] = true;
                SearchNode next = curr;
                next.piece = rotPiece;
                next.pos = rotPos;
                next.rot = nextRot;
                next.actions.push_back(AiAction::RotateCW);
                q.push(next);
            }
        }

        // 5. Expand Rotate CCW
        if (curr.piece.typeId != 6) {
            Tetromino rotPiece = curr.piece;
            sf::Vector2i rotPos = curr.pos;
            rotPiece.rotate(boardGrid, rotPos);
            rotPiece.rotate(boardGrid, rotPos);
            rotPiece.rotate(boardGrid, rotPos);
            int nextRot = (curr.rot + 3) % 4;

            if (!checkCollision(rotPiece, rotPos, boardGrid) && !visited[rotPos.x + 2][rotPos.y + 2][nextRot]) {
                visited[rotPos.x + 2][rotPos.y + 2][nextRot] = true;
                SearchNode next = curr;
                next.piece = rotPiece;
                next.pos = rotPos;
                next.rot = nextRot;
                next.actions.push_back(AiAction::RotateCCW);
                q.push(next);
            }
        }
    }
}

// Fast 2nd-ply evaluator: sweeps all rotations and columns for 'piece' on 'grid'
float findBestSecondStepCost(const Tetromino& piece, const int grid[GRID_HEIGHT][GRID_WIDTH]) {
    float bestStep2Cost = 1e9f;
    int maxRotations = (piece.typeId == 6) ? 1 : 4;

    Tetromino rotPiece = piece;
    for (int r = 0; r < maxRotations; ++r) {
        if (r > 0) {
            sf::Vector2i dummyPos(3, 0);
            rotPiece.rotate(grid, dummyPos);
        }

        for (int x = -2; x < GRID_WIDTH; ++x) {
            sf::Vector2i pos(x, 0);
            if (checkCollision(rotPiece, pos, grid)) continue;

            while (!checkCollision(rotPiece, pos + sf::Vector2i(0, 1), grid)) {
                pos.y += 1;
            }

            int tempGrid[GRID_HEIGHT][GRID_WIDTH];
            std::memcpy(tempGrid, grid, sizeof(tempGrid));
            lockPieceToGrid(rotPiece, pos, tempGrid);

            std::vector<int> cleared = findFullLines(tempGrid);
            if (!cleared.empty()) {
                collapseLines(tempGrid, cleared);
            }

            float cost = evaluateBoardCost(tempGrid, static_cast<int>(cleared.size()));
            if (cost < bestStep2Cost) {
                bestStep2Cost = cost;
            }
        }
    }
    return bestStep2Cost;
}

std::vector<AiAction> computeBestAiPlan(
    const Tetromino& currentPiece,
    const Tetromino& nextPiece,
    const std::optional<Tetromino>& heldPiece,
    const int boardGrid[GRID_HEIGHT][GRID_WIDTH]
) {
    std::vector<CandidatePlacement> step1Candidates;

    // 1A. Collect placements for playing currentPiece directly (Hold stays as heldPiece)
    collectPiecePlacements(currentPiece, boardGrid, false, heldPiece, step1Candidates);

    // 1B. Collect placements if we press Hold first
    if (heldPiece.has_value()) {
        if (heldPiece->typeId != currentPiece.typeId) {
            // Swapping puts currentPiece into Hold
            collectPiecePlacements(*heldPiece, boardGrid, true, currentPiece, step1Candidates);
        }
    } else if (nextPiece.typeId != currentPiece.typeId) {
        // Hold was empty: currentPiece goes into Hold, nextPiece becomes active
        collectPiecePlacements(nextPiece, boardGrid, true, currentPiece, step1Candidates);
    }

    if (step1Candidates.empty()) return {};

    // 2. Sort Step 1 candidates and keep only the top 8 (Beam Search)
    std::sort(step1Candidates.begin(), step1Candidates.end(),
        [](const CandidatePlacement& a, const CandidatePlacement& b) {
            return a.step1Cost < b.step1Cost;
        });

    const size_t BEAM_WIDTH = 8;
    if (step1Candidates.size() > BEAM_WIDTH) {
        step1Candidates.resize(BEAM_WIDTH);
    }

    // 3. Evaluate Step 2 (Lookahead) on each of the top 8 boards
    float bestCombinedCost = 1e9f;
    std::vector<AiAction> bestPlan = step1Candidates[0].actions;

    for (const auto& cand : step1Candidates) {
        float bestStep2 = 1e9f;

        if (!cand.usedHold && !cand.hasRemainingHold) {
            // If Hold was empty and unused on Step 1, Step 2 plays nextPiece (and can even hold it if needed)
            bestStep2 = findBestSecondStepCost(nextPiece, cand.resultingGrid);
        } else {
            // Normal case: Step 2 plays nextPiece directly...
            bestStep2 = findBestSecondStepCost(nextPiece, cand.resultingGrid);

            // ...or swaps nextPiece with whatever is sitting in the Hold slot!
            if (cand.hasRemainingHold && cand.remainingHoldPiece.typeId != nextPiece.typeId) {
                float holdStep2 = findBestSecondStepCost(cand.remainingHoldPiece, cand.resultingGrid);
                if (holdStep2 < bestStep2) {
                    bestStep2 = holdStep2;
                }
            }
        }

        // Combine immediate score (0.35 weight) + future 2-piece board state (1.0 weight)
        float combinedCost = (cand.step1Cost * 0.35f) + bestStep2;
        if (combinedCost < bestCombinedCost) {
            bestCombinedCost = combinedCost;
            bestPlan = cand.actions;
        }
    }

    return bestPlan;
}

int main()
{
    unsigned int screenWidth = 740;
    unsigned int screenHeight = 740;
    // Load assets once
    sf::Texture backgroundTexture;
    if (!backgroundTexture.loadFromFile("C:/Users/aethe/OneDrive/Desktop/Tetris/Assets/Background.png")) {
        std::cout << "Error: Could not load image file!" << std::endl;
        return -1;
    }
    backgroundTexture.setRepeated(true);
    sf::Font font;
    if (!font.openFromFile("C:/Users/aethe/OneDrive/Desktop/Tetris/Assets/ARIAL.TTF")) {
        std::cout << "Error: Could not load font file! Text will not render.\n";
    }
    srand(static_cast<int>(time(0)));
    // Window stays open across Title, Playing, and Game Over states
    sf::RenderWindow window(sf::VideoMode({screenWidth, screenHeight}), "Tetris.brock");
    sf::Sprite background(backgroundTexture);

    // Tracks the full window size for the background and a centered 740x740 view for the game
    sf::View gameView(sf::FloatRect({0.f, 0.f}, {static_cast<float>(screenWidth), static_cast<float>(screenHeight)}));
    sf::View bgView(sf::FloatRect({0.f, 0.f}, {static_cast<float>(screenWidth), static_cast<float>(screenHeight)}));

    auto updateViews = [&](unsigned int winW, unsigned int winH) {
        if (winW == 0 || winH == 0) return; // Avoid division by zero when minimized

        // 1. Background view covers the entire actual window 1:1 in pixels
        bgView.setSize({static_cast<float>(winW), static_cast<float>(winH)});
        bgView.setCenter({winW / 2.f, winH / 2.f});
        bgView.setViewport(sf::FloatRect({0.f, 0.f}, {1.f, 1.f}));

        // 2. Game view keeps the 740x740 aspect ratio centered in the window
        float windowRatio = static_cast<float>(winW) / static_cast<float>(winH);
        float gameRatio   = static_cast<float>(screenWidth) / static_cast<float>(screenHeight);

        float sizeX = 1.f;
        float sizeY = 1.f;
        float posX  = 0.f;
        float posY  = 0.f;

        if (windowRatio > gameRatio) {
            // Window is wider than tall (pillarbox)
            sizeX = gameRatio / windowRatio;
            posX  = (1.f - sizeX) / 2.f;
        } else {
            // Window is taller than wide (letterbox)
            sizeY = windowRatio / gameRatio;
            posY  = (1.f - sizeY) / 2.f;
        }

        gameView.setViewport(sf::FloatRect({posX, posY}, {sizeX, sizeY}));
    };

    window.requestFocus();
    GameState currentState = GameState::TITLE;
    int selectedStartLevel = 0;
    float tileWidth = static_cast<float>(screenWidth) / 20.f;
    float tileHeight = static_cast<float>(screenHeight) / 20.f;
    float startX = 5.f * tileWidth;
    float endX = 15.f * tileWidth;
    float startY = 0.f;
    float endY = 20.f * tileHeight;
    int boardGrid[GRID_HEIGHT][GRID_WIDTH] = { 0 };
    std::list dropSpeeds = {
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



    // --- GAME TYPE SETUP ---

    GameOptions selectedGameOption = GameOptions::StartingLevel;
    GameTypes selectedGameType = GameTypes::Human;

    sf::Text levelSelectText(font, "> START LEVEL: < 0 >", 26);
    levelSelectText.setFillColor(sf::Color::Yellow);
    levelSelectText.setPosition({tileWidth * 6.2f, tileHeight * 9.f});

    sf::Text gameTypeText(font, "  GAME TYPE: < HUMAN >", 26);
    gameTypeText.setFillColor(sf::Color::White);
    gameTypeText.setPosition({tileWidth * 6.2f, tileHeight * 10.5f});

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

    // --- HOLD PIECE SETUP ---
    std::optional<Tetromino> heldPiece;
    sf::RectangleShape holdWindow({tileWidth * 3.5f, tileHeight * 5.f});
    holdWindow.setPosition({tileWidth * 15.75f, tileHeight * 7.5f});
    holdWindow.setFillColor(sf::Color(0, 0, 0, 180));
    holdWindow.setOutlineColor(sf::Color::White);
    holdWindow.setOutlineThickness(2.f);
    sf::Text holdTitleText(font, "HELD", 24);
    holdTitleText.setFillColor(sf::Color::White);
    holdTitleText.setPosition({tileWidth * 16.25f, tileHeight * 8.f});

    sf::RectangleShape playfieldBackdrop({endX - startX, endY - startY});
    playfieldBackdrop.setPosition({startX, startY});
    playfieldBackdrop.setFillColor(sf::Color::Black);
    sf::VertexArray gridLines(sf::PrimitiveType::Lines, 64);
    sf::Color lineVisualColor{255, 255, 255, 50};
    size_t vertexIndex = 0;
    for (int i = 0; i <= 10; ++i) {
        float x = startX + (i * tileWidth);
        gridLines[vertexIndex++] = sf::Vertex{{x, startY}, lineVisualColor};
        gridLines[vertexIndex++] = sf::Vertex{{x, endY}, lineVisualColor};
    }
    for (int j = 0; j <= 20; ++j) {
        float y = startY + (j * tileHeight);
        gridLines[vertexIndex++] = sf::Vertex{{startX, y}, lineVisualColor};
        gridLines[vertexIndex++] = sf::Vertex{{endX, y}, lineVisualColor};
    }

    sf::RectangleShape playfieldBorder({endX - startX, endY - startY});
    playfieldBorder.setPosition({startX, startY});
    playfieldBorder.setFillColor(sf::Color::Transparent);
    playfieldBorder.setOutlineColor(sf::Color::Black);
    playfieldBorder.setOutlineThickness(4.f);
    bool spaceHeld = false;
    bool sHeld = false;
    bool holdHeld = false;
    const float SOFT_DROP_SPEED = 2.f / 60.f;

    // --- LINE CLEAR ANIMATION STATE ---
    bool isClearingLines = false;
    float lineClearTimer = 0.f;
    int clearStep = 0;
    const float CLEAR_STEP_DELAY = 3.f / 60.f;
    std::vector<int> clearingRows;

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

    // --- SETTINGS MENU SETUP ---
    bool settings = false;
    bool isRebindingKey = false;

    sf::RectangleShape settingsWindow({tileWidth * 13.f, tileHeight * 15.f});
    settingsWindow.setPosition({tileWidth * 3.5f, tileHeight * 2.5f});
    settingsWindow.setFillColor(sf::Color(0, 0, 0, 235));
    settingsWindow.setOutlineColor(sf::Color::Cyan);
    settingsWindow.setOutlineThickness(3.f);

    sf::Text settingsTitleText(font, "SETTINGS", 34);
    settingsTitleText.setFillColor(sf::Color::Cyan);
    settingsTitleText.setPosition({tileWidth * 7.2f, tileHeight * 3.1f});

    sf::Text settingsHintText(font, "ARROWS: ADJUST/NAV | ENTER: SELECT | ESC: BACK", 14);
    settingsHintText.setFillColor(sf::Color(180, 180, 180));
    settingsHintText.setPosition({tileWidth * 4.3f, tileHeight * 16.4f});
    sf::Text settingsItemText(font, "", 20);
    float flashTimer = 20.f / 60.f;
    float flashTime = 0.f;

    // --- AI SETUP ---
    std::vector<AiAction> aiActionQueue;
    size_t aiActionIndex = 0;
    float aiMoveTimer = 0.f;
    const float AI_STEP_DELAY = 0.5f / 60.f; // Speed of AI inputs (seconds per action)

    // --- 7-BAG RANDOMIZER SETUP ---
    std::mt19937 rng(static_cast<unsigned int>(std::time(nullptr)));
    std::vector<int> pieceBag;
    
    auto drawFromBag = [&]() -> int {
        if (pieceBag.empty()) {
            pieceBag = {0, 1, 2, 3, 4, 5, 6};
            std::shuffle(pieceBag.begin(), pieceBag.end(), rng);
        }
        int nextId = pieceBag.back();
        pieceBag.pop_back();
        return nextId;
    };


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
        settings = false;
        isRebindingKey = false;

        flashTime = 0.f;

        pieceBag.clear();
        currentPiece.spawn(drawFromBag());
        currentPiecePos = sf::Vector2i(3, 0);

        nextPiece.spawn(drawFromBag());


        heldPiece.reset();

        aiActionQueue.clear();
        aiActionIndex = 0;
        aiMoveTimer = 0.f;
        if (selectedGameType == GameTypes::AI) {
            aiActionQueue = computeBestAiPlan(currentPiece, nextPiece, heldPiece, boardGrid);
        }

        scoreValueText.setString("0");
        levelValueText.setString(std::to_string(level));
        linesValueText.setString("0");
        currentState = GameState::PLAYING;
    };
    // Helper lambda to spawn the next piece and check for Game Over
    auto spawnNextAndCheckGameOver = [&]() {
        currentPiece = nextPiece;
        currentPiecePos = sf::Vector2i(3, 0);
        currentPiece = nextPiece;
        currentPiecePos = sf::Vector2i(3, 0);
        nextPiece.spawn(drawFromBag());

        if (checkCollision(currentPiece, currentPiecePos, boardGrid)) {
            finalScoreText.setString("FINAL SCORE: " + std::to_string(score));
            currentState = GameState::GAME_OVER;
            recordGameOver(startingLevel, level, totalLinesCleared, score, selectedGameType);
        } else if (selectedGameType == GameTypes::AI) {
            aiActionQueue = computeBestAiPlan(currentPiece, nextPiece, heldPiece, boardGrid);
            aiActionIndex = 0;
            aiMoveTimer = 0.f;
        }
    };
    // Helper lambda to award points and advance pieces after line clear
    auto finalizeLineClear = [&]() {
        int linesCleared = static_cast<int>(clearingRows.size());
        collapseLines(boardGrid, clearingRows);
        totalLinesCleared += linesCleared;
        const int linePoints[] = {0, 40, 100, 300, 1200};
        if (linesCleared >= 1 && linesCleared <= 4) {
            score += linePoints[linesCleared] * (level + 1);
        }
        int calculatedLevel = totalLinesCleared / 10;
        if (calculatedLevel > startingLevel) {
            level = calculatedLevel;
            dropSpeed = (level > 29) ? (1.f / 60.f) : *std::next(dropSpeeds.begin(), level);
        }
        scoreValueText.setString(std::to_string(score));
        levelValueText.setString(std::to_string(level));
        linesValueText.setString(std::to_string(totalLinesCleared));
        clearingRows.clear();
        isClearingLines = false;
        dropTimer = 0.f;
        lockTimer = 0.f;
        spawnNextAndCheckGameOver();
    };

    auto lockAndAdvance = [&]() {
        lockPieceToGrid(currentPiece, currentPiecePos, boardGrid);
        lockTimer = 0.f;
        dropTimer = 0.f;
        clearingRows = findFullLines(boardGrid);

        if (!clearingRows.empty()) {
            if (showAnimations) {
                isClearingLines = true;
                lineClearTimer = 0.f;
                clearStep = 0;
                if (clearingRows.size() == 4) flashTime = flashTimer;
            } else {
                finalizeLineClear();
            }
        } else {
            spawnNextAndCheckGameOver();
        }
    };
    // --- 1. EVENT HANDLING ---
    auto handleEvents = [&]() {
        while (const std::optional<sf::Event> event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
                return;
            }
            if (const auto* resized = event->getIf<sf::Event::Resized>()) {
                updateViews(resized->size.x, resized->size.y);
            }
            if (event->is<sf::Event::FocusLost>() && currentState == GameState::PLAYING) {
                isPaused = true;
                settings = false;
                isRebindingKey = false;
                pauseSelection = 0;
                leftHeld = rightHeld = spaceHeld = false;
            }
                if (!window.hasFocus()) continue;
                    if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
                        switch (currentState) {
                            case GameState::TITLE:
                                if (keyPressed->code == sf::Keyboard::Key::W || keyPressed->code == sf::Keyboard::Key::Up) {
                                    --selectedGameOption;
                                } else if (keyPressed->code == sf::Keyboard::Key::S || keyPressed->code == sf::Keyboard::Key::Down) {
                                    ++selectedGameOption;
                                } else if (keyPressed->code == sf::Keyboard::Key::Left || keyPressed->code == sf::Keyboard::Key::A) {
                                    if (selectedGameOption == GameOptions::StartingLevel) {
                                        selectedStartLevel = (selectedStartLevel > 0) ? selectedStartLevel - 1 : 30;
                                    } else if (selectedGameOption == GameOptions::GameType) {
                                        selectedGameType = (selectedGameType == GameTypes::Human) ? GameTypes::AI : GameTypes::Human;
                                    }
                                } else if (keyPressed->code == sf::Keyboard::Key::Right || keyPressed->code == sf::Keyboard::Key::D) {
                                    if (selectedGameOption == GameOptions::StartingLevel) {
                                        selectedStartLevel = (selectedStartLevel < 30) ? selectedStartLevel + 1 : 0;
                                    } else if (selectedGameOption == GameOptions::GameType) {
                                        selectedGameType = (selectedGameType == GameTypes::Human) ? GameTypes::AI : GameTypes::Human;
                                    }
                                } else if (keyPressed->code == sf::Keyboard::Key::Enter) {
                                    startNewGame(selectedStartLevel);
                                }
                            
                                // Update menu cursor & colors
                                levelSelectText.setString((selectedGameOption == GameOptions::StartingLevel ? "> " : "  ") +
                                    std::string("START LEVEL: < ") + std::to_string(selectedStartLevel) + " >");
                                levelSelectText.setFillColor(selectedGameOption == GameOptions::StartingLevel ? sf::Color::Yellow : sf::Color::White);
                            
                                gameTypeText.setString((selectedGameOption == GameOptions::GameType ? "> " : "  ") +
                                    std::string("GAME TYPE: < ") + (selectedGameType == GameTypes::AI ? "AI" : "HUMAN") + " >");
                                gameTypeText.setFillColor(selectedGameOption == GameOptions::GameType ? sf::Color::Yellow : sf::Color::White);
                                break;
                            
                            case GameState::GAME_OVER:
                                if (keyPressed->code == sf::Keyboard::Key::Enter) {
                                    currentState = GameState::TITLE;
                                }
                                break;
                            case GameState::PLAYING:
                                // --- SETTINGS SUBMENU INPUT ---
                                if (isPaused && settings) {
                                    if (isRebindingKey) {
                                        if (keyPressed->code != sf::Keyboard::Key::Escape && keyPressed->code != sf::Keyboard::Key::Enter) {
                                            if (selectedOption == SettingsOptions::moveLeft) keyMoveLeft = keyPressed->code;
                                            else if (selectedOption == SettingsOptions::moveRight) keyMoveRight = keyPressed->code;
                                            else if (selectedOption == SettingsOptions::softDrop) keySoftDrop = keyPressed->code;
                                            else if (selectedOption == SettingsOptions::hardDrop) keyHardDrop = keyPressed->code;
                                            else if (selectedOption == SettingsOptions::rotateCW) keyRotateCW = keyPressed->code;
                                            else if (selectedOption == SettingsOptions::rotateCCW) keyRotateCCW = keyPressed->code;
                                            else if (selectedOption == SettingsOptions::holdCurrentPiece) keyHold = keyPressed->code;
                                        }
                                        isRebindingKey = false;
                                    } else {
                                        if (keyPressed->code == sf::Keyboard::Key::Escape) {
                                            settings = false;
                                        } else if (keyPressed->code == sf::Keyboard::Key::Up || keyPressed->code == sf::Keyboard::Key::W) {
                                            --selectedOption;
                                        } else if (keyPressed->code == sf::Keyboard::Key::Down || keyPressed->code == sf::Keyboard::Key::S) {
                                            ++selectedOption;
                                        } else if (keyPressed->code == sf::Keyboard::Key::Left || keyPressed->code == sf::Keyboard::Key::A) {
                                            if (selectedOption == SettingsOptions::dasDelayMs) dasDelayMs = std::max(20.0f, dasDelayMs - 10.0f);
                                            else if (selectedOption == SettingsOptions::dasSpeedMs) dasSpeedMs = std::max(20.0f, dasSpeedMs - 10.0f);
                                            else if (selectedOption == SettingsOptions::showAnimations) showAnimations = !showAnimations;
                                        } else if (keyPressed->code == sf::Keyboard::Key::Right || keyPressed->code == sf::Keyboard::Key::D) {
                                            if (selectedOption == SettingsOptions::dasDelayMs) dasDelayMs = std::min(500.0f, dasDelayMs + 10.0f);
                                            else if (selectedOption == SettingsOptions::dasSpeedMs) dasSpeedMs = std::min(200.0f, dasSpeedMs + 10.0f);
                                            else if (selectedOption == SettingsOptions::showAnimations) showAnimations = !showAnimations;
                                        } else if (keyPressed->code == sf::Keyboard::Key::Enter || keyPressed->code == sf::Keyboard::Key::Space) {
                                            if (selectedOption == SettingsOptions::showAnimations) {
                                                showAnimations = !showAnimations;
                                            } else if (static_cast<int>(selectedOption) >= 3) {
                                                isRebindingKey = true;
                                            }
                                        }
                                    }                   
                                }
                                // --- PAUSE MENU INPUT ---
                                else if (keyPressed->code == sf::Keyboard::Key::Escape) {
                                    isPaused = !isPaused;
                                    settings = false;
                                    isRebindingKey = false;
                                    pauseSelection = 0;
                                    leftHeld = rightHeld = spaceHeld = false;
                                } else if (isPaused) {
                                    if (keyPressed->code == sf::Keyboard::Key::Up || keyPressed->code == sf::Keyboard::Key::W) {
                                        pauseSelection = (pauseSelection > 0) ? pauseSelection - 1 : 3;
                                    } else if (keyPressed->code == sf::Keyboard::Key::Down || keyPressed->code == sf::Keyboard::Key::S) {
                                        pauseSelection = (pauseSelection < 3) ? pauseSelection + 1 : 0;
                                    } else if (keyPressed->code == sf::Keyboard::Key::Enter || keyPressed->code == sf::Keyboard::Key::Space) {
                                        if (pauseSelection == 0) isPaused = false;
                                        else if (pauseSelection == 1) {
                                            settings = true;
                                            selectedOption = static_cast<SettingsOptions>(0);
                                            isRebindingKey = false;
                                        }
                                        else if (pauseSelection == 2) {
                                            recordGameOver(startingLevel, level, totalLinesCleared, score, selectedGameType);
                                            startNewGame(startingLevel);
                                        }
                                        else if (pauseSelection == 3) {
                                            isPaused = false;
                                            recordGameOver(startingLevel, level, totalLinesCleared, score, selectedGameType);
                                            currentState = GameState::TITLE;
                                        }
                                    }
                                }
                                // --- ACTIVE GAMEPLAY INPUT ---
                                else if (!(selectedGameType == GameTypes::AI)) {
                                    if (keyPressed->code == keyMoveLeft) leftHeld = true;
                                    else if (keyPressed->code == keyMoveRight) rightHeld = true;
                                    else if (keyPressed->code == keySoftDrop) spaceHeld = true;
                                    else if (keyPressed->code == keyHardDrop) sHeld = true;
                                    else if (keyPressed->code == keyHold) holdHeld = true;
                                    else if (!isClearingLines && keyPressed->code == keyRotateCCW) {
                                        // Counter-clockwise rotation (3x clockwise)
                                        currentPiece.rotate(boardGrid, currentPiecePos);
                                        currentPiece.rotate(boardGrid, currentPiecePos);
                                        currentPiece.rotate(boardGrid, currentPiecePos);
                                    } else if (!isClearingLines && keyPressed->code == keyRotateCW) {
                                        currentPiece.rotate(boardGrid, currentPiecePos);
                                    }
                                }
                                break;
                            }
                        }
                        if (const auto* keyReleased = event->getIf<sf::Event::KeyReleased>()) {
                            if (keyReleased->code == keyMoveLeft) leftHeld = false;
                            else if (keyReleased->code == keyMoveRight) rightHeld = false;
                            else if (keyReleased->code == keySoftDrop) spaceHeld = false;
                            else if (keyReleased->code == keyHardDrop) sHeld = false;
                            else if (keyReleased->code == keyHold) holdHeld = false;
                        }
                    }
                };
                // --- 2. GAMEPLAY LOGIC ---
                auto updateGameplay = [&](float dt) {
                    if (currentState != GameState::PLAYING || !window.hasFocus() || isPaused) return;
                    // Handle line clear animation
                    if (isClearingLines) {
                        if (!showAnimations) {
                            finalizeLineClear();
                            return;
                        }
                        lineClearTimer += dt;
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
                            finalizeLineClear();
                        }
                    }
                    return;
                }
                // Handle active piece movement and gravity
                dropTimer += dt;
                if (selectedGameType == GameTypes::Human) {
                    updateInput(dt, currentPiecePos, currentPiece, boardGrid);
                } else {
                    float effectiveAiDelay = std::min(AI_STEP_DELAY, dropSpeed * 0.15f);
                    aiMoveTimer += dt;
                    while (aiMoveTimer >= effectiveAiDelay && aiActionIndex < aiActionQueue.size()) {
                        aiMoveTimer -= effectiveAiDelay;
                        AiAction act = aiActionQueue[aiActionIndex++];
                    
                        if (act == AiAction::Hold) {
                            if (!heldPiece.has_value()) {
                                heldPiece = currentPiece;
                                currentPiece = nextPiece;
                                currentPiecePos = sf::Vector2i(3, 0);
                                nextPiece.spawn(drawFromBag());
                            } else {
                                Tetromino temp = currentPiece;
                                currentPiece = *heldPiece;
                                heldPiece = temp;
                                currentPiecePos = sf::Vector2i(3, 0);
                            }
                        } else if (act == AiAction::Left) {
                            sf::Vector2i nextPos = currentPiecePos + sf::Vector2i(-1, 0);
                            if (!checkCollision(currentPiece, nextPos, boardGrid)) currentPiecePos = nextPos;
                        } else if (act == AiAction::Right) {
                            sf::Vector2i nextPos = currentPiecePos + sf::Vector2i(1, 0);
                            if (!checkCollision(currentPiece, nextPos, boardGrid)) currentPiecePos = nextPos;
                        } else if (act == AiAction::RotateCW) {
                            currentPiece.rotate(boardGrid, currentPiecePos);
                        } else if (act == AiAction::RotateCCW) {
                            currentPiece.rotate(boardGrid, currentPiecePos);
                            currentPiece.rotate(boardGrid, currentPiecePos);
                            currentPiece.rotate(boardGrid, currentPiecePos);
                        } else if (act == AiAction::Down) {
                            sf::Vector2i nextPos = currentPiecePos + sf::Vector2i(0, 1);
                            if (!checkCollision(currentPiece, nextPos, boardGrid)) {
                                currentPiecePos = nextPos;
                                score += 1;
                                scoreValueText.setString(std::to_string(score));
                            }
                        } else if (act == AiAction::HardDrop) {
                            sHeld = true; // Triggers your existing hard-drop & lockAndAdvance() right below!
                            break;
                        }
                    }
                }
                float currentDropSpeed = (spaceHeld && SOFT_DROP_SPEED < dropSpeed) ? SOFT_DROP_SPEED : dropSpeed;
                sf::Vector2i belowPos = currentPiecePos + sf::Vector2i(0, 1);
                if (checkCollision(currentPiece, belowPos, boardGrid)) {
                    lockTimer += dt;
                    dropTimer = 0.f;
                    if (lockTimer >= currentDropSpeed) {
                        lockPieceToGrid(currentPiece, currentPiecePos, boardGrid);
                        lockTimer = 0.f;
                        clearingRows = findFullLines(boardGrid);
                        if (!clearingRows.empty()) {
                            if (showAnimations) {
                                isClearingLines = true;
                                lineClearTimer = 0.f;
                                clearStep = 0;
                                if (clearingRows.size() == 4) flashTime = flashTimer;
                            } else {
                                finalizeLineClear();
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
                if(sHeld) {
                    while(!checkCollision(currentPiece, currentPiecePos + sf::Vector2i(0, 1), boardGrid)) {
                        currentPiecePos.y += 1;
                        score += 2;
                    }
                    scoreValueText.setString(std::to_string(score));
                    lockAndAdvance();
                    sHeld = false;
                }
                if(holdHeld) {
                    if(!heldPiece.has_value()) {
                        heldPiece = currentPiece;
                        spawnNextAndCheckGameOver();
                    } else {
                        Tetromino temp = currentPiece;
                        currentPiece = *heldPiece;
                        heldPiece = temp;
                        currentPiecePos = sf::Vector2i(3, 0);
                    }
                    holdHeld = false;
                }
            };
        // --- 3. RENDERING ---
    auto renderGame = [&](float dt) {
        window.clear(sf::Color::Black);
        // 1. Draw the tiled background across the entire window
        window.setView(bgView);
        sf::Vector2u winSize = window.getSize();
        background.setTextureRect(sf::IntRect({0, 0}, {static_cast<int>(winSize.x), static_cast<int>(winSize.y)}));
        window.draw(background);

        // 2. Switch to the centered 740x740 game view for all UI and gameplay
        window.setView(gameView);

        if (currentState == GameState::TITLE) {
            window.draw(titleBackdrop);
            window.draw(gameTitleText);
            window.draw(levelSelectText);
            window.draw(gameTypeText);
            window.draw(pressStartText);
            window.display();
            return;
        }
        // Draw Side Panels & Playfield Backdrop
        window.draw(UIwindow);
        window.draw(nextWindow);
        window.draw(holdWindow);
        window.draw(playfieldBackdrop);
        if (!isPaused) {
            drawBoardMatrix(window, boardGrid, tileWidth, tileHeight, startX, startY);
            if (!isClearingLines && currentState == GameState::PLAYING) {
                drawPiece(window, currentPiece, currentPiecePos, tileWidth, tileHeight, startX, startY);
            }
            window.draw(gridLines);
        } else if (!settings) {
            auto updateMenuOption = [](sf::Text& text, const std::string& label, bool selected) {
                text.setString((selected ? "> " : "  ") + label);
                text.setFillColor(selected ? sf::Color::Yellow : sf::Color::White);
            };
            updateMenuOption(resumeOptionText, "RESUME", pauseSelection == 0);
            updateMenuOption(settingsOptionText, "SETTINGS", pauseSelection == 1);
            updateMenuOption(restartOptionText, "RESTART", pauseSelection == 2);
            updateMenuOption(titleOptionText, "TITLE", pauseSelection == 3);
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
        window.draw(holdTitleText);
        // Draw Next Piece Preview
        if (!isPaused) {
            float previewTileW = tileWidth * 0.75f;
            float previewTileH = tileHeight * 0.75f;
            float previewOffsetX = tileWidth * 16.35f;
            float previewOffsetY = tileHeight * 3.5f;
            if (nextPiece.typeId == 0) previewOffsetX -= previewTileW * 0.5f;
            else if (nextPiece.typeId == 6) previewOffsetX += previewTileW * 0.5f;
            drawPiece(window, nextPiece, sf::Vector2i(0, 0), previewTileW, previewTileH, previewOffsetX, previewOffsetY);
            if(heldPiece.has_value()) {
                float previewTileW = tileWidth * 0.75f;
                float previewTileH = tileHeight * 0.75f;
                float holdOffsetX = tileWidth * 16.35f;
                float holdOffsetY = tileHeight * 9.5f;

                if (heldPiece->typeId == 0) holdOffsetX -= previewTileW * 0.5f;      // Center 'I' piece
                else if (heldPiece->typeId == 6) holdOffsetX += previewTileW * 0.5f; // Center 'O' piece

                drawPiece(window, *heldPiece, sf::Vector2i(0, 0), previewTileW, previewTileH, holdOffsetX, holdOffsetY);
                drawPiece(window, *heldPiece, sf::Vector2i(0, 0), previewTileW, previewTileH, holdOffsetX, holdOffsetY);
            }
        }
        // Draw Settings Overlay
        if (isPaused && settings) {
            window.draw(settingsWindow);
            window.draw(settingsTitleText);
            window.draw(settingsHintText);
            std::vector<std::string> options = {
                "AUTO-REPEAT DELAY: < " + std::to_string(static_cast<int>(dasDelayMs)) + " ms >",
                "AUTO-REPEAT SPEED: < " + std::to_string(static_cast<int>(dasSpeedMs)) + " ms >",
                std::string("SHOW ANIMATIONS:   < ") + (showAnimations ? "ON" : "OFF") + " >",
                "MOVE LEFT:         " + ((isRebindingKey && selectedOption == SettingsOptions::moveLeft) ? "[PRESS KEY]" : keyToString(keyMoveLeft)),
                "MOVE RIGHT:        " + ((isRebindingKey && selectedOption == SettingsOptions::moveRight) ? "[PRESS KEY]" : keyToString(keyMoveRight)),
                "SOFT DROP:         " + ((isRebindingKey && selectedOption == SettingsOptions::softDrop) ? "[PRESS KEY]" : keyToString(keySoftDrop)),
                "HARD DROP:         " + ((isRebindingKey && selectedOption == SettingsOptions::hardDrop) ? "[PRESS KEY]" : keyToString(keyHardDrop)),
                "ROTATE CW:         " + ((isRebindingKey && selectedOption == SettingsOptions::rotateCW) ? "[PRESS KEY]" : keyToString(keyRotateCW)),
                "ROTATE CCW:        " + ((isRebindingKey && selectedOption == SettingsOptions::rotateCCW) ? "[PRESS KEY]" : keyToString(keyRotateCCW)),
                "HOLD CURRENT PIECE " + ((isRebindingKey && selectedOption == SettingsOptions::holdCurrentPiece) ? "[PRESS KEY]" : keyToString(keyHold)),
                "BACK TO PAUSE MENU"
            };
            for (size_t i = 0; i < options.size(); ++i) {
                bool isSelected = (static_cast<SettingsOptions>(i) == selectedOption);
                settingsItemText.setString((isSelected ? "> " : "  ") + options[i]);
                settingsItemText.setFillColor(isSelected ? sf::Color::Yellow : sf::Color::White);
                // Add extra spacing before the final "BACK" button
                float yOffset = (i == 10) ? (tileHeight * 14.8f) : (tileHeight * (4.8f + i * 1.15f));
                settingsItemText.setPosition({tileWidth * 4.2f, yOffset});
                window.draw(settingsItemText);
            }
        }
        // Draw Game Over Overlay
        if (currentState == GameState::GAME_OVER) {
            window.draw(titleBackdrop);
            window.draw(gameOverTitleText);
            window.draw(finalScoreText);
            window.draw(returnTitleText);
        }
        // Draw Tetris 4-Line Flash Overlay
        if (flashTime > 0.f && showAnimations) {
            int remainingFrames = static_cast<int>(flashTime / (1.f / 60.f));
            if (remainingFrames % 4 < 2) {
                sf::RectangleShape flashOverlay({static_cast<float>(screenWidth), static_cast<float>(screenHeight)});
                flashOverlay.setFillColor(sf::Color(255, 255, 255, 160));
                window.draw(flashOverlay);
            }
            flashTime -= dt;
        }
        window.display();
    };
    // --- MAIN LOOP ---
    while (window.isOpen()) {
        float timeDelta = gameClock.restart().asSeconds();
        handleEvents();
        updateGameplay(timeDelta);
        renderGame(timeDelta);
    }
    return 0;
}
