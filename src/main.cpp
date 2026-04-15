#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <deque>
#include <random>
#include <string>

namespace {
constexpr int kGridWidth = 30;
constexpr int kGridHeight = 20;
constexpr int kCellSize = 26;
constexpr int kStepMs = 110;
constexpr int kHudHeight = 40;

constexpr COLORREF kWindowBg = RGB(16, 22, 30);
constexpr COLORREF kGridA = RGB(22, 33, 44);
constexpr COLORREF kGridB = RGB(28, 41, 54);
constexpr COLORREF kSnakeHead = RGB(97, 220, 142);
constexpr COLORREF kSnakeBody = RGB(64, 178, 114);
constexpr COLORREF kFood = RGB(235, 94, 94);
constexpr COLORREF kHudText = RGB(227, 236, 248);

struct Vec2 {
    int x = 0;
    int y = 0;

    bool operator==(const Vec2& other) const {
        return x == other.x && y == other.y;
    }

    Vec2 operator+(const Vec2& other) const {
        return {x + other.x, y + other.y};
    }
};

struct Game {
    std::deque<Vec2> snake;
    Vec2 direction{1, 0};
    Vec2 queuedDirection{1, 0};
    Vec2 food{10, 10};
    bool alive = true;
    int score = 0;
    std::mt19937 rng{std::random_device{}()};

    void reset() {
        snake.clear();
        snake.push_back({kGridWidth / 2, kGridHeight / 2});
        snake.push_back({kGridWidth / 2 - 1, kGridHeight / 2});
        snake.push_back({kGridWidth / 2 - 2, kGridHeight / 2});
        direction = {1, 0};
        queuedDirection = direction;
        alive = true;
        score = 0;
        spawnFood();
    }

    bool occupies(const Vec2& cell) const {
        return std::find(snake.begin(), snake.end(), cell) != snake.end();
    }

    void spawnFood() {
        std::uniform_int_distribution<int> xDist(0, kGridWidth - 1);
        std::uniform_int_distribution<int> yDist(0, kGridHeight - 1);
        do {
            food = {xDist(rng), yDist(rng)};
        } while (occupies(food));
    }

    static bool isOpposite(const Vec2& a, const Vec2& b) {
        return a.x == -b.x && a.y == -b.y;
    }

    void queueDirection(Vec2 next) {
        if (next == direction || isOpposite(next, direction)) {
            return;
        }
        queuedDirection = next;
    }

    void tick() {
        if (!alive) {
            return;
        }

        if (!isOpposite(queuedDirection, direction)) {
            direction = queuedDirection;
        }

        const Vec2 nextHead = snake.front() + direction;
        if (nextHead.x < 0 || nextHead.y < 0 || nextHead.x >= kGridWidth || nextHead.y >= kGridHeight) {
            alive = false;
            return;
        }

        const bool ate = (nextHead == food);
        if (!ate) {
            snake.pop_back();
        }

        if (occupies(nextHead)) {
            alive = false;
            return;
        }

        snake.push_front(nextHead);
        if (ate) {
            score += 10;
            spawnFood();
        }
    }
};

Game g_game;

int clientWidth() {
    return kGridWidth * kCellSize;
}

int clientHeight() {
    return kGridHeight * kCellSize + kHudHeight;
}

void drawCell(HDC dc, int gx, int gy, COLORREF color, int inset = 1) {
    RECT rc{
        gx * kCellSize + inset,
        gy * kCellSize + kHudHeight + inset,
        (gx + 1) * kCellSize - inset,
        (gy + 1) * kCellSize + kHudHeight - inset
    };
    HBRUSH brush = CreateSolidBrush(color);
    FillRect(dc, &rc, brush);
    DeleteObject(brush);
}

void drawHud(HDC dc, RECT client) {
    RECT hudRect{0, 0, client.right, kHudHeight};
    HBRUSH hudBrush = CreateSolidBrush(RGB(12, 18, 25));
    FillRect(dc, &hudRect, hudBrush);
    DeleteObject(hudBrush);

    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, kHudText);

    std::string left = "Score: " + std::to_string(g_game.score);
    TextOutA(dc, 10, 12, left.c_str(), static_cast<int>(left.size()));

    const char* right = g_game.alive ? "Arrows / WASD to move" : "Game Over - Press R to restart";
    SIZE textSize{};
    GetTextExtentPoint32A(dc, right, lstrlenA(right), &textSize);
    TextOutA(dc, client.right - textSize.cx - 10, 12, right, lstrlenA(right));
}

void drawScene(HDC dc, HWND hwnd) {
    RECT client{};
    GetClientRect(hwnd, &client);

    HBRUSH background = CreateSolidBrush(kWindowBg);
    FillRect(dc, &client, background);
    DeleteObject(background);

    drawHud(dc, client);

    for (int y = 0; y < kGridHeight; ++y) {
        for (int x = 0; x < kGridWidth; ++x) {
            drawCell(dc, x, y, ((x + y) % 2 == 0) ? kGridA : kGridB, 0);
        }
    }

    drawCell(dc, g_game.food.x, g_game.food.y, kFood, 2);

    bool head = true;
    for (const auto& segment : g_game.snake) {
        drawCell(dc, segment.x, segment.y, head ? kSnakeHead : kSnakeBody, 2);
        head = false;
    }

    if (!g_game.alive) {
        RECT overlay{0, kHudHeight, client.right, client.bottom};
        HBRUSH shade = CreateSolidBrush(RGB(60, 14, 14));
        BLENDFUNCTION blend{AC_SRC_OVER, 0, 80, 0};
        HDC memDc = CreateCompatibleDC(dc);
        HBITMAP bmp = CreateCompatibleBitmap(dc, client.right, client.bottom - kHudHeight);
        HBITMAP old = static_cast<HBITMAP>(SelectObject(memDc, bmp));
        FillRect(memDc, &overlay, shade);
        AlphaBlend(dc, 0, kHudHeight, client.right, client.bottom - kHudHeight, memDc, 0, kHudHeight, client.right, client.bottom - kHudHeight, blend);
        SelectObject(memDc, old);
        DeleteObject(bmp);
        DeleteObject(shade);
        DeleteDC(memDc);
    }
}

LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_KEYDOWN:
            switch (wParam) {
                case VK_ESCAPE:
                    PostQuitMessage(0);
                    return 0;
                case 'R':
                    if (!g_game.alive) {
                        g_game.reset();
                        InvalidateRect(hwnd, nullptr, FALSE);
                    }
                    return 0;
                case VK_UP:
                case 'W':
                    g_game.queueDirection({0, -1});
                    return 0;
                case VK_DOWN:
                case 'S':
                    g_game.queueDirection({0, 1});
                    return 0;
                case VK_LEFT:
                case 'A':
                    g_game.queueDirection({-1, 0});
                    return 0;
                case VK_RIGHT:
                case 'D':
                    g_game.queueDirection({1, 0});
                    return 0;
                default:
                    break;
            }
            break;
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC dc = BeginPaint(hwnd, &ps);
            drawScene(dc, hwnd);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        default:
            break;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

}  // namespace

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int showCmd) {
    constexpr char kClassName[] = "SnakeGameWindowClass";

    WNDCLASSA wc{};
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = windowProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = kClassName;

    if (!RegisterClassA(&wc)) {
        return 1;
    }

    RECT wr{0, 0, clientWidth(), clientHeight()};
    AdjustWindowRect(&wr, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE);

    int windowWidth = wr.right - wr.left;
    int windowHeight = wr.bottom - wr.top;

    HWND hwnd = CreateWindowExA(
        0,
        kClassName,
        "Snake Game",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        windowWidth,
        windowHeight,
        nullptr,
        nullptr,
        instance,
        nullptr
    );

    if (!hwnd) {
        return 1;
    }

    g_game.reset();
    ShowWindow(hwnd, SW_SHOWNORMAL);
    UpdateWindow(hwnd);
    InvalidateRect(hwnd, nullptr, TRUE);
    SetFocus(hwnd);

    auto lastTick = std::chrono::steady_clock::now();
    MSG msg{};

    while (true) {
        if (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                return 0;
            }
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        const auto now = std::chrono::steady_clock::now();
        if (std::chrono::duration_cast<std::chrono::milliseconds>(now - lastTick).count() >= kStepMs) {
            g_game.tick();
            InvalidateRect(hwnd, nullptr, FALSE);
            lastTick = now;
        }

        Sleep(1);
    }
}
