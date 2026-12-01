#include "render.h"
#include <cstdio>
#include <string>

static sf::Font g_font;
static bool     g_fontOk = false;

bool loadFont() {
    if (g_font.openFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")) {
        g_fontOk = true;
        return true;
    }

    return false;
}

static sf::Color packageColor(int id) {
    static const sf::Color pal[12] = {
        sf::Color(231, 76, 60),  sf::Color(52, 152, 219), sf::Color(46, 204, 113),
        sf::Color(241, 196, 15), sf::Color(155, 89, 182), sf::Color(230, 126, 34),
        sf::Color(26, 188, 156), sf::Color(233, 30, 99),  sf::Color(121, 85, 72),
        sf::Color(0, 150, 136),  sf::Color(63, 81, 181),  sf::Color(139, 195, 74)};
    return pal[(id - 1) % 12];
}

static void drawRect(sf::RenderWindow& w, float x, float y, float width, float height,
                     sf::Color fill, sf::Color outline = sf::Color::Transparent, float thick = 0) {
    sf::RectangleShape r(sf::Vector2f(width, height));
    r.setPosition(sf::Vector2f(x, y));
    r.setFillColor(fill);
    r.setOutlineColor(outline);
    r.setOutlineThickness(thick);
    w.draw(r);
}

static void drawText(sf::RenderWindow& w, const std::string& str, float x, float y,
                     unsigned size, sf::Color color) {
    if (!g_fontOk) return;
    sf::Text t(g_font, str, size);          
    t.setFillColor(color);
    t.setPosition(sf::Vector2f(x, y));
    w.draw(t);
}

static void drawTextCentered(sf::RenderWindow& w, const std::string& str, float cx, float cy,
                             unsigned size, sf::Color color) {
    if (!g_fontOk) return;
    sf::Text t(g_font, str, size);
    t.setFillColor(color);
    sf::FloatRect b = t.getLocalBounds();  
    t.setOrigin(sf::Vector2f(b.position.x + b.size.x / 2.f, b.position.y + b.size.y / 2.f));
    t.setPosition(sf::Vector2f(cx, cy));
    w.draw(t);
}

static std::string stateName(State s) {
    switch (s) {
    case State::Idle:       return "Ready";
    case State::PlanPickup: return "Choosing Package";
    case State::GoToPickup: return "Going to Packages";
    case State::PlanDrop:   return "Planning Route";
    case State::GoToShelf:  return "Going to Shelf";
    case State::Done:       return "Finshed";
    }
    return "";
}

static std::string fmt(double v) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.2f s", v);
    return buf;
}

// main

void drawScene(sf::RenderWindow& win, const Warehouse& wh, const Settings& s) {
    win.clear(sf::Color(30, 30, 30));

    // Floor
    for (int y = 0; y < ROWS; y++) {
        for (int x = 0; x < COLS; x++) {
            sf::Color c = (wh.grid[y][x] == Tile::Dock) ? sf::Color(240, 215, 140)
                                                        : sf::Color(245, 245, 245);
            drawRect(win, x * TILE, y * TILE, TILE, TILE, c, sf::Color(200, 200, 200), -1);
        }
    }
    drawTextCentered(win, "Boxes", TILE / 2, ROWS * TILE - 12, 10, sf::Color(120, 100, 40));

    // shelves
    for (const Shelf& sh : wh.shelves) {
        float px = sh.pos.x * TILE, py = sh.pos.y * TILE;
        bool isTarget = (wh.carryingIdx >= 0 &&
                         wh.packages[wh.carryingIdx].targetShelf == sh.id);
        drawRect(win, px + 2, py + 2, TILE - 4, TILE - 4, sf::Color(139, 94, 60),
                 isTarget ? sf::Color(255, 235, 0) : sf::Color(90, 60, 35), isTarget ? -3 : -1);
        drawTextCentered(win, std::to_string(sh.id), px + TILE / 2 - 4, py + TILE / 2 - 4, 14,
                         sf::Color::White);
        if (sh.packageId > 0)   // stored package (small box in corner)
            drawRect(win, px + TILE - 16, py + TILE - 16, 11, 11, packageColor(sh.packageId),
                     sf::Color::White, 1);
    }

    // packages waiting at start
    for (const Package& p : wh.packages) {
        if (p.carried || p.stored) continue;
        float px = p.dockPos.x * TILE, py = p.dockPos.y * TILE;
        drawRect(win, px + 8, py + 8, TILE - 16, TILE - 16, packageColor(p.id), sf::Color::Black, 1);
        drawTextCentered(win, std::to_string(p.targetShelf), px + TILE / 2, py + TILE / 2 - 2, 12,
                         sf::Color::White);
    }

    // planned path
    for (size_t i = wh.pathIdx; i < wh.path.size(); i++) {
        float dx = static_cast<float>(wh.path[i].x * TILE + TILE / 2 - 4);
        float dy = static_cast<float>(wh.path[i].y * TILE + TILE / 2 - 4);
        sf::CircleShape dot(4.f);
        dot.setFillColor(sf::Color(100, 180, 255));
        dot.setPosition(sf::Vector2f(dx, dy));
        win.draw(dot);
    }

    // robot
    float rx = static_cast<float>(wh.robotPos.x * TILE);
    float ry = static_cast<float>(wh.robotPos.y * TILE);
    drawRect(win, rx + 5, ry + 5, TILE - 10, TILE - 10, sf::Color(41, 98, 255), sf::Color::Black, 1);
    float fx = 0, fy = 0;                       // facing indicator
    switch (wh.robotDir) {
    case Dir::Up:    fy = -13; break;
    case Dir::Down:  fy = 13;  break;
    case Dir::Left:  fx = -13; break;
    case Dir::Right: fx = 13;  break;
    }
    sf::CircleShape eye(5.f);
    eye.setFillColor(sf::Color(255, 220, 0));
    eye.setPosition(sf::Vector2f(rx + TILE / 2 - 5 + fx, ry + TILE / 2 - 5 + fy));
    win.draw(eye);
    if (wh.carryingIdx >= 0) {                  // box being carried
        const Package& p = wh.packages[wh.carryingIdx];
        drawRect(win, rx + TILE / 2 - 7, ry + TILE / 2 - 7, 14, 14, packageColor(p.id),
                 sf::Color::White, 1);
    }

    // side controls
    float sx = static_cast<float>(COLS * TILE);
    drawRect(win, sx, 0, SIDEBAR_W, ROWS * TILE, sf::Color(40, 44, 52));
    sf::Color white(230, 230, 230), grey(150, 150, 150), blue(0, 150, 255);

    float y = 8;
    drawText(win, "Warehouse Robot", sx + 12, y, 18, blue);            y += 30;
    drawText(win, "Mode: " + s.modeName, sx + 12, y, 14, white);         y += 20;
    drawText(win, "Shelves: " + std::to_string(s.numShelves), sx + 12, y, 14, white);   y += 20;
    drawText(win, "Packages: " + std::to_string(s.numPackages), sx + 12, y, 14, white); y += 20;
    char sp[32]; std::snprintf(sp, sizeof(sp), "Speed: %.1fx", s.speed);
    drawText(win, sp, sx + 12, y, 14, white);                            y += 20;
    drawText(win, "Status: " + stateName(wh.state), sx + 12, y, 14, sf::Color(120, 220, 120)); y += 20;
    drawText(win, "Time: " + fmt(wh.totalTime), sx + 12, y, 16, blue); y += 30;

    drawText(win, "Space to Start", sx + 12, y, 12, white); y += 18;
    drawText(win, "R to Reset layout", sx + 12, y, 12, white); y += 18;
    drawText(win, "1/2/3 to change Difficulty", sx + 12, y, 12, white); y += 18;
    drawText(win, "Up/Down to change Package count", sx + 12, y, 12, white); y += 18;
    drawText(win, "Left/Right to change Shelf count", sx + 12, y, 12, white); y += 18;
    drawText(win, "+/- to change Speed", sx + 12, y, 12, white); y += 18;
    drawText(win, "ESC to Exit", sx + 12, y, 12, white); y += 26;

    drawText(win, "Package Time", sx + 12, y, 14, blue);             y += 22;
    for (const Package& p : wh.packages) {
        std::string line = "Package " + std::to_string(p.id) + " to Shelf " + std::to_string(p.targetShelf);
        if (p.stored)        line += "  " + fmt(p.endTime - p.startTime);
        else if (p.carried)  line += "  (carrying)";
        else                 line += "  waiting";
        drawText(win, line, sx + 12, y, 12, p.stored ? white : grey);
        drawRect(win, sx + 280, y + 2, 10, 10, packageColor(p.id));   // colour swatch
        y += 17;
    }

    if (wh.state == State::Done) {
        y += 8;
        drawText(win, "Total Time: " + fmt(wh.totalTime), sx + 12, y, 18, blue);
    }
}
