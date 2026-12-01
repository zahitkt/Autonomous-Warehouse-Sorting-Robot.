#pragma once
#include <string>
#include <vector>

// size 
const int COLS      = 20;   // tiles across
const int ROWS      = 14;   // tiles down
const int TILE      = 40;   // pixels per tile
const int SIDEBAR_W = 300;  // pixels for the side bar

struct Point {
    int x;
    int y;
};
inline bool operator==(const Point& a, const Point& b) { return a.x == b.x && a.y == b.y; }

enum class Tile  { Empty, Shelf, Dock };          
enum class Dir   { Up, Right, Down, Left };
enum class State { Idle, PlanPickup, GoToPickup, PlanDrop, GoToShelf, Done };

struct Package {
    int    id;
    int    targetShelf;      // shelf id this package must go to
    Point  dockPos;          // where it starts
    bool   carried   = false;
    bool   stored    = false;
    double startTime = 0;
    double endTime   = 0;
};

struct Shelf {
    int   id;
    Point pos;
    int   packageId = -1;    // -1 is empty
};

// controllable settings
struct Settings {
    int         numShelves  = 10;
    int         numPackages = 6;
    double      speed       = 1.0;
    std::string modeName    = "Medium";
};
