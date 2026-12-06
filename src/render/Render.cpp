#include "render/Render.hpp"
#include "board/Board.hpp"
#include "board/RestoreMoveInfo.hpp"
#include "board/Direction.hpp"

#include <cstdio>
#include <iostream>
#include <cstdlib>
#include <stdexcept>
#include <SDL2/SDL2_gfxPrimitives.h>

namespace
{
	constexpr int WindowWidth = 1400;
	constexpr int WindowHeight = 1000;


	constexpr int GridSize = Board::BoardSize + 2;
	constexpr int GridVerticalMargin = 30;
	constexpr int GridHorizontalMargin = 60;
	constexpr int GridHeight = WindowHeight - 2 * GridVerticalMargin;
	constexpr int GridWidth = WindowWidth - 2 * GridHorizontalMargin;

	constexpr int GridSpacing = (GridWidth < GridHeight ? 
                                    GridWidth /(GridSize - 1)
                                :   GridHeight / (GridSize - 1));
	constexpr int GridLineLen = GridWidth < GridHeight ? GridWidth : GridHeight;

    constexpr int StoneSize = GridSpacing * 0.8f; // Size of the stone based on the board size

	constexpr const char *RepoFontPath = "assets/DejaVuSans-Bold.ttf";

	// Returns the repo font
	TTF_Font *loadRepoFont(int size)
	{
		return TTF_OpenFont(RepoFontPath, size);
	}
}

Render::Render()
    :   _renderer(nullptr), _window(nullptr), _texture(nullptr), _surface(nullptr),
        _font(nullptr), _hoveredMove(Move::InvalidMove), _hoveredMoveLegal(false),
        _hoveredStone(Stone::NONE)
{}

Render::~Render()
{
    if (this->_texture)
        SDL_DestroyTexture(this->_texture);
    if (this->_surface)
        SDL_FreeSurface(this->_surface);
    if (this->_font)
        TTF_CloseFont(this->_font);
    if (this->_renderer)
        SDL_DestroyRenderer(this->_renderer);
    if (this->_window)
        SDL_DestroyWindow(this->_window);
    TTF_Quit();
    SDL_Quit();
}

// ---------------- Initialization ----------------
void Render::initRender()
{
    if (std::getenv("WSL_DISTRO_NAME") != nullptr
        || std::getenv("WSL_INTEROP") != nullptr) {
        setenv("SDL_VIDEODRIVER", "x11", 0);
        setenv("LIBGL_ALWAYS_SOFTWARE", "1", 1);
    }

    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        throw (std::runtime_error(
            std::string("SDL not initialized: ") + SDL_GetError()));
    }
    if (TTF_Init() < 0) {
        throw (std::runtime_error(
            std::string("SDL_ttf not initialized: ") + TTF_GetError()));
    }
    this->_window = SDL_CreateWindow("Gomoku", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, WindowWidth, WindowHeight, SDL_WINDOW_SHOWN);
    if (!this->_window) {
        throw (std::runtime_error(
            std::string("Window could not be created: ") + SDL_GetError()));
    }

    this->_renderer = SDL_CreateRenderer(this->_window, -1,
        SDL_RENDERER_SOFTWARE);
    if (!this->_renderer) {
        throw (std::runtime_error(
            std::string("Renderer could not be created: ") + SDL_GetError()));
    }

    this->_font = loadRepoFont(32);

    if (!this->_font) {
        this->_font = TTF_OpenFont(
            "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", 32);
    }
    if (!this->_font) {
        this->_font = TTF_OpenFont(
            "/usr/share/fonts/google-noto-vf/NotoSans[wght].ttf", 32);
    }
    if (!this->_font) {
        std::cerr << "Font could not be loaded - TTF_Error: "<< TTF_GetError() << std::endl;
    }
}

// ---------------- Rendering ----------------
void Render::renderBackground()
{
    if (!this->_renderer) {
        std::cerr << "Renderer not initialized" << std::endl;
        return;
    }
    SDL_SetRenderDrawColor(this->_renderer, 102, 51, 0, 255);
    SDL_RenderClear(this->_renderer);
}

void Render::renderGrid()
{
    if (!this->_renderer) {
        std::cerr << "Renderer not initialized" << std::endl;
        return;
    }
    SDL_Rect boardSurface = {
        GridHorizontalMargin,
        GridVerticalMargin,
        GridLineLen + 1,
        GridLineLen + 1
    };
    SDL_SetRenderDrawColor(this->_renderer, 194, 137, 75, 255);
    SDL_RenderFillRect(this->_renderer, &boardSurface);

    SDL_SetRenderDrawColor(this->_renderer, 76, 45, 24, 255);
    for (int i = 0; i < GridSize; ++i) {
        const int coordinateX = GridHorizontalMargin + i * GridSpacing;
        const int coordinateY = GridVerticalMargin + i * GridSpacing;
        SDL_RenderDrawLine(this->_renderer, coordinateX, GridVerticalMargin,
            coordinateX, GridVerticalMargin + GridLineLen);
        SDL_RenderDrawLine(this->_renderer, GridHorizontalMargin, coordinateY,
            GridHorizontalMargin + GridLineLen, coordinateY);
    }

    const int outerStarPoints[] = {3, static_cast<int>(Board::BoardSize) - 4};
    const int center = static_cast<int>(Board::BoardSize) / 2;
    for (const int x : outerStarPoints) {
        for (const int y : outerStarPoints) {
            filledCircleRGBA(this->_renderer,
                GridHorizontalMargin + (x + 1) * GridSpacing,
                GridVerticalMargin + (y + 1) * GridSpacing,
                5, 76, 45, 24, 255);
        }
    }
    filledCircleRGBA(this->_renderer,
        GridHorizontalMargin + (center + 1) * GridSpacing,
        GridVerticalMargin + (center + 1) * GridSpacing,
        3, 120, 85, 55, 180);
}

void Render::renderStone(int x, int y, Stone stone, bool preview)
{
    if (!this->_renderer) {
        std::cerr << "Renderer not initialized" << std::endl;
        return;
    }

    const int centerX = GridHorizontalMargin + (x + 1) * GridSpacing;
    const int centerY = GridVerticalMargin + (y + 1) * GridSpacing;
    const int radius = StoneSize / 2;

    Uint8 red = 235;
    Uint8 green = 232;
    Uint8 blue = 220;
    Uint8 alpha = preview ? 100 : 255;

    if (stone == Stone::P2) {
        red = 12;
        green = 12;
        blue = 14;
    }

    filledCircleRGBA(
        this->_renderer,
        centerX,
        centerY,
        radius,
        red,
        green,
        blue,
        alpha
    );

    if (stone == Stone::P2) {
        filledCircleRGBA(
            this->_renderer,
            centerX - radius / 3,
            centerY - radius / 3,
            radius / 4,
            255,
            255,
            255,
            preview ? 80 : 180
        );
    }
}

void Render::renderStones(Board &board)
{
    for (int x = 0; x < Board::BoardSize; x++) {
        for (int y = 0; y < Board::BoardSize; y++) {
            Stone stone = board.getStoneAt(x, y);
            if (stone != Stone::NONE) {
                renderStone(x, y, stone);
            }
        }
    }
}

void Render::renderText(const char *text, int x, int y, int size, SDL_Color color)
{
    if (!this->_font)
        return;
    if (TTF_SetFontSize(this->_font, size) < 0) {
        std::cerr << "Font size could not be changed - TTF_Error: " << TTF_GetError() << std::endl;
        return;
    }

    SDL_Surface *surface = TTF_RenderText_Blended(this->_font, text, color);
    if (!surface) {
        std::cerr << "Text could not be rendered - TTF_Error: " << TTF_GetError() << std::endl;
        return;
    }

    SDL_Texture *texture = SDL_CreateTextureFromSurface(this->_renderer, surface);
    if (!texture) {
        std::cerr << "Text texture could not be created - SDL_Error: " << SDL_GetError() << std::endl;
        SDL_FreeSurface(surface);
        return;
    }

    SDL_Rect destination = {
        x - surface->w / 2,
        y - surface->h / 2,
        surface->w,
        surface->h
    };
    SDL_RenderCopy(this->_renderer, texture, nullptr, &destination);
    SDL_DestroyTexture(texture);
    SDL_FreeSurface(surface);
}

void Render::renderMenu(PlayerType player1, PlayerType player2, AIDifficulty difficulty,
    bool capturesOn, bool freeThreesOn)
{
    if (!this->_renderer) {
        std::cerr << "Renderer not initialized" << std::endl;
        return;
    }

    SDL_SetRenderDrawColor(this->_renderer, 102, 51, 0, 255);
    SDL_RenderClear(this->_renderer);

    const SDL_Color lightText{255, 255, 255, 255};
    renderText("GOMOKU", 700, 110, 72, lightText);
    renderText("GAME", 350, 220, 32, lightText);
    renderText("SETTINGS", 1050, 220, 32, lightText);

    roundedBoxRGBA(this->_renderer, 150, 280, 550, 400, 20,
        225, 205, 180, 255);
    roundedBoxRGBA(this->_renderer, 150, 450, 550, 570, 20,
        225, 205, 200, 255);
    renderText("PLAY", 350, 340, 36);
    renderText("EXIT", 350, 510, 36);

    const auto renderChoice = [this](const char *label, int left, int top,
        int width, int height, bool selected, int textSize) {
        roundedBoxRGBA(this->_renderer, left, top, left + width, top + height, 12,
            selected ? 194 : 225, selected ? 137 : 205,
            selected ? 75 : 180, 255);
        renderText(label, left + width / 2, top + height / 2, textSize);
    };

    roundedBoxRGBA(this->_renderer, 760, 280, 1360, 460, 20,
        76, 45, 24, 255);
    renderText("PLAYERS", 1060, 305, 28, lightText);
    renderText("PLAYER 1", 850, 360, 22, lightText);
    renderText("PLAYER 2", 850, 425, 22, lightText);
    renderChoice("HUMAN", 960, 335, 145, 50,
        player1 == PlayerType::HUMAN, 20);
    renderChoice("AI", 1120, 335, 145, 50,
        player1 == PlayerType::AI, 20);
    renderChoice("HUMAN", 960, 400, 145, 50,
        player2 == PlayerType::HUMAN, 20);
    renderChoice("AI", 1120, 400, 145, 50,
        player2 == PlayerType::AI, 20);

    roundedBoxRGBA(this->_renderer, 760, 480, 1360, 650, 20,
        76, 45, 24, 255);
    renderText("AI DIFFICULTY", 1060, 505, 28, lightText);

    const AIDifficulty difficulties[] = {
        AIDifficulty::Easy, AIDifficulty::Medium, AIDifficulty::Hard
    };
    const char *difficultyNames[] = {"EASY", "MEDIUM", "HARD"};
    for (int i = 0; i < 3; ++i) {
        const int left = 790 + i * 180;
        renderChoice(difficultyNames[i], left, 530, 160, 70,
            difficulty == difficulties[i], 22);
    }

    roundedBoxRGBA(this->_renderer, 760, 670, 1360, 910, 20,
        76, 45, 24, 255);
    renderText("GAME RULES", 1060, 695, 28, lightText);
    renderText("CAPTURES", 930, 760, 22, lightText);
    renderText("FREE-THREES", 930, 850, 22, lightText);
    renderChoice("ON", 1050, 725, 110, 70, capturesOn, 22);
    renderChoice("OFF", 1175, 725, 110, 70, !capturesOn, 22);
    renderChoice("ON", 1050, 815, 110, 70, freeThreesOn, 22);
    renderChoice("OFF", 1175, 815, 110, 70, !freeThreesOn, 22);

    SDL_RenderPresent(this->_renderer);
}

bool Render::isStartButton(int x, int y) const
{
    return (x >= 150 && x <= 550 && y >= 280 && y <= 400);
}

bool Render::isExitButton(int x, int y) const
{
    return (x >= 150 && x <= 550 && y >= 450 && y <= 570);
}

bool Render::isPlayerButton(PlayerID player, PlayerType type, int x, int y) const
{
    const int left = type == PlayerType::HUMAN ? 960 : 1120;
    const int top = player == PlayerID::P1 ? 335 : 400;
    return (x >= left && x <= left + 145 && y >= top && y <= top + 50);
}

bool Render::isDifficultyButton(AIDifficulty difficulty, int x, int y) const
{
    int left = 790;
    if (difficulty == AIDifficulty::Medium)
        left += 180;
    else if (difficulty == AIDifficulty::Hard)
        left += 360;
    return (x >= left && x <= left + 160 && y >= 530 && y <= 600);
}

bool Render::isCaptureButton(bool enabled, int x, int y) const
{
    const int left = enabled ? 1050 : 1175;
    return (x >= left && x <= left + 110 && y >= 725 && y <= 795);
}

bool Render::isFreeThreeButton(bool enabled, int x, int y) const
{
    const int left = enabled ? 1050 : 1175;
    return (x >= left && x <= left + 110 && y >= 815 && y <= 885);
}

Move Render::pixelToGrid(int x, int y) const
{
    const int gridX = (x - GridHorizontalMargin + GridSpacing / 2)
        / GridSpacing - 1;
    const int gridY = (y - GridVerticalMargin + GridSpacing / 2)
        / GridSpacing - 1;

    if (gridX < 0 || gridX >= Board::BoardSize || gridY < 0
        || gridY >= Board::BoardSize)
        return Move::InvalidMove;
    return Move(static_cast<Board::size_t>(gridX), static_cast<Board::size_t>(gridY));
}

void Render::renderVictory(Board &board, Stone winner, PlayerID lastPlayer,
    double moveTime)
{
    const auto winningLine = board.getWinningLine();
    const SDL_Color lightText{255, 255, 255, 255};
    SDL_Event event;

    _hoveredMoveLegal = false;
    _hintMove = Move::InvalidMove;
    _showHelp = false;

    while (true) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT)
                exit(0);
            if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) {
                _showHelp = true;
                return;
            }
            if (event.type == SDL_MOUSEBUTTONDOWN
                && event.button.button == SDL_BUTTON_LEFT
                && event.button.x >= 1080 && event.button.x <= 1320
                && event.button.y >= 330 && event.button.y <= 400) {
                _showHelp = true;
                return;
            }
        }

        renderGame(board, lastPlayer, moveTime, board.getCapture(PlayerID::P1),
            board.getCapture(PlayerID::P2), false);
        const int pulse = static_cast<int>((SDL_GetTicks() / 100) % 10);
        for (const Move &move : winningLine) {
            if (move == Move::InvalidMove)
                continue;
            const int centerX = GridHorizontalMargin + (move.x + 1) * GridSpacing;
            const int centerY = GridVerticalMargin + (move.y + 1) * GridSpacing;
            aacircleRGBA(this->_renderer, centerX, centerY,
                StoneSize / 2 + 5 + pulse, 255, 220, 40, 255);
            aacircleRGBA(this->_renderer, centerX, centerY,
                StoneSize / 2 + 9 + pulse, 255, 170, 20, 180);
            aacircleRGBA(this->_renderer, centerX, centerY,
                StoneSize / 2 + 13 + pulse, 255, 235, 100, 100);
        }

        roundedBoxRGBA(this->_renderer, 1060, 200, 1340, 310, 18,
            76, 45, 24, 245);
        if (winner == Stone::NONE) {
            renderText("DRAW", 1200, 255, 36, lightText);
        } else {
            renderText(winner == Stone::P1 ? "PLAYER 1 WINS!" : "PLAYER 2 WINS!",
                1200, 255, 27, lightText);
        }
        roundedBoxRGBA(this->_renderer, 1080, 330, 1320, 400, 14,
            194, 137, 75, 255);
        renderText("RETURN TO MENU", 1200, 365, 20);
        SDL_RenderPresent(this->_renderer);
        SDL_Delay(16);
    }
}

void Render::renderCaptureAnimation(Board &board,
    const RestoreMoveInfo &moveInfo, double moveTime)
{
    Move capturedStones[16];
    int capturedCount = 0;
    for (int i = 0; i < StepDir::nDirection; ++i) {
        const auto direction = static_cast<StepDir::Direction>(i);
        const StepDir step = StepDir::DirectionVectors(direction);
        for (int signIndex = 0; signIndex < 2; ++signIndex) {
            const auto sign = signIndex == 0
                ? StepDir::DirectionSign::NEGATIVE : StepDir::DirectionSign::POSITIVE;
            if (!moveInfo.captured(direction, sign))
                continue;
            const int signMultiplier = signIndex == 0 ? -1 : 1;
            for (int distance = 1; distance <= 2; ++distance) {
                capturedStones[capturedCount++] = Move(
                    static_cast<Board::size_t>(moveInfo._move.x
                        + signMultiplier * step.x * distance),
                    static_cast<Board::size_t>(moveInfo._move.y
                        + signMultiplier * step.y * distance));
            }
        }
    }

    const Uint32 animationDuration = 450;
    const Uint32 startTime = SDL_GetTicks();
    SDL_Event event;
    while (true) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT
                || (event.type == SDL_KEYDOWN
                    && event.key.keysym.sym == SDLK_ESCAPE))
                exit(0);
        }

        const Uint32 elapsed = SDL_GetTicks() - startTime;
        if (elapsed >= animationDuration)
            break;
        const float progress = static_cast<float>(elapsed) / animationDuration;
        const Uint8 alpha = static_cast<Uint8>(255 * (1.0f - progress));
        renderGame(board, moveInfo._player, moveTime,
            board.getCapture(PlayerID::P1), board.getCapture(PlayerID::P2), false);

        for (int i = 0; i < capturedCount; ++i) {
            const int centerX = GridHorizontalMargin
                + (capturedStones[i].x + 1) * GridSpacing;
            const int centerY = GridVerticalMargin
                + (capturedStones[i].y + 1) * GridSpacing;
            int radius = StoneSize / 2
                - static_cast<int>(progress * (StoneSize / 2 - 4));
            if (radius < 4)
                radius = 4;
            const Stone capturedStone = getOther(toStone(moveInfo._player));
            const Uint8 red = capturedStone == Stone::P1 ? 235 : 12;
            const Uint8 green = capturedStone == Stone::P1 ? 232 : 12;
            const Uint8 blue = capturedStone == Stone::P1 ? 220 : 14;
            filledCircleRGBA(this->_renderer, centerX, centerY, radius,
                red, green, blue, alpha);
            aacircleRGBA(this->_renderer, centerX, centerY, radius + 5,
                255, 135, 35, alpha);
        }

        const int moveX = GridHorizontalMargin + (moveInfo._move.x + 1) * GridSpacing;
        const int moveY = GridVerticalMargin + (moveInfo._move.y + 1) * GridSpacing;
        aacircleRGBA(this->_renderer, moveX, moveY, StoneSize / 2 + 10,
            255, 205, 70, alpha);
        SDL_RenderPresent(this->_renderer);
        SDL_Delay(16);
    }
}

Move Render::detectPlayerMove(Board &board, PlayerID player,
    PlayerID lastPlayer, double moveTime,
    uint16_t player1Captures, uint16_t player2Captures,
    const std::function<Move(void)> &suggest, bool &undo)
{
    SDL_Event event;
    undo = false;
    _hintMove = Move::InvalidMove;
    _hintStone = toStone(player);
    _hoveredMove = Move::InvalidMove;
    _hoveredMoveLegal = false;
    _hoveredStone = toStone(player);

    while (true) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT)
                exit(0);

            if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE)
                exit(0);

            if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_h) {
                _hintMove = suggest();
                renderGame(board, lastPlayer, moveTime, player1Captures, player2Captures);
            }

            if (event.type == SDL_KEYDOWN
                && (event.key.keysym.sym == SDLK_u || event.key.keysym.sym == SDLK_BACKSPACE)) {
                undo = true;
                _hintMove = Move::InvalidMove;
                return Move::InvalidMove;
            }

            if (event.type == SDL_MOUSEMOTION) {
                Move move = pixelToGrid(event.motion.x, event.motion.y);
                if (move == _hoveredMove)
                    continue;

                _hoveredMove = move;
                _hoveredMoveLegal = (move != Move::InvalidMove) && board.isMoveLegal(move, player);
                renderGame(board, lastPlayer, moveTime, player1Captures, player2Captures);
            }

            if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
                Move move = pixelToGrid(event.button.x, event.button.y);
                if (move == _hoveredMove) {
                    if (_hoveredMoveLegal) {
                        _hintMove = Move::InvalidMove;
                        _hoveredMoveLegal = false;
                        return move;
                    }
                } else if (move != Move::InvalidMove && board.isMoveLegal(move, player)) {
                    _hintMove = Move::InvalidMove;
                    _hoveredMoveLegal = false;
                    return move;
                }
            }
        }
        SDL_Delay(10);
    }
}

void Render::renderGame(Board &board, PlayerID player, double moveTime,
    uint16_t player1Captures, uint16_t player2Captures, bool present)
{
    if (!this->_renderer || !this->_window) {
        std::cerr << "Renderer or window not initialized." << std::endl;
        return;
    }

    renderBackground();
    renderGrid();
    renderStones(board);

    if (_hoveredMoveLegal)
        renderStone(_hoveredMove.x, _hoveredMove.y, _hoveredStone, true);

    if (_hintMove != Move::InvalidMove) {
        renderStone(_hintMove.x, _hintMove.y, _hintStone, true);
        const int hintX = GridHorizontalMargin + (_hintMove.x + 1) * GridSpacing;
        const int hintY = GridVerticalMargin + (_hintMove.y + 1) * GridSpacing;
        aacircleRGBA(this->_renderer, hintX, hintY, StoneSize / 2 + 4,
            70, 180, 255, 255);
        aacircleRGBA(this->_renderer, hintX, hintY, StoneSize / 2 + 8,
            40, 130, 255, 180);
        aacircleRGBA(this->_renderer, hintX, hintY, StoneSize / 2 + 12,
            100, 220, 255, 100);
    }

    if (_showHelp)
        renderText("H: HINT   U: UNDO", 1200, 480, 22, SDL_Color{255, 255, 255, 255});

    roundedBoxRGBA(this->_renderer, 1050, 700, 1350, 900, 20,
        225, 205, 180, 255);
    renderText("LAST MOVE", 1200, 720, 24);

    char turnText[32];
    std::snprintf(turnText, sizeof(turnText), "TURNS: %llu",
        static_cast<unsigned long long>(board.getTurnCount()));
    renderText(turnText, 1200, 755, 24);

    char playerText[32];
    std::snprintf(playerText, sizeof(playerText), "PLAYER %d",
        toInt(player) + 1);
    renderText(playerText, 1200, 800, 26);

    char timeText[32];
    std::snprintf(timeText, sizeof(timeText), "%.2f s", moveTime);
    const SDL_Color timeColor = moveTime < 0.5
        ? SDL_Color{0, 128, 0, 255}
        : SDL_Color{200, 0, 0, 255};
    renderText(timeText, 1200, 850, 34, timeColor);

    if (board.capturesEnabled()) {
        roundedBoxRGBA(this->_renderer, 1050, 520, 1350, 680, 20,
            205, 185, 155, 255);
        renderText("CAPTURES", 1200, 565, 26);
        filledCircleRGBA(this->_renderer, 1095, 625, 16, 235, 232, 220, 255);
        filledCircleRGBA(this->_renderer, 1235, 625, 16, 12, 12, 14, 255);
        char player1CapturesText[8];
        char player2CapturesText[8];
        std::snprintf(player1CapturesText, sizeof(player1CapturesText), "%u",
            player1Captures);
        std::snprintf(player2CapturesText, sizeof(player2CapturesText), "%u",
            player2Captures);
        renderText(player1CapturesText, 1140, 625, 30);
        renderText(player2CapturesText, 1280, 625, 30);
    }

    if (present)
        SDL_RenderPresent(this->_renderer);
}
