#include "warehouse.h"
#include <algorithm>
#include <random>

static const double STEP_TIME   = 0.25;  // how long movements and action take
static const double ACTION_TIME = 0.50;  

Warehouse::Warehouse()
    : robotPos{1, ROWS - 1}, robotDir(Dir::Up), carryingIdx(-1), state(State::Idle),
      totalTime(0), pathIdx(0), timer(0), currentTarget(-1) {}

bool Warehouse::isRunning() const {
    return state != State::Idle && state != State::Done;
}

void Warehouse::generate(const Settings& s) {
    std::mt19937 rng(std::random_device{}());

    grid.assign(ROWS, std::vector<Tile>(COLS, Tile::Empty));
    shelves.clear();
    packages.clear();
    locationLog.clear();
    path.clear();
    pathIdx = 0;

    int numShelves  = std::max(1, std::min(30, s.numShelves));
    int numPackages = std::max(1, std::min(std::min(numShelves, 12), s.numPackages));

    // shalf placed in pairs so robot reach
    const int rackCols[6] = {4, 5, 9, 10, 14, 15};
    std::vector<Point> slots;
    for (int y = 1; y <= ROWS - 2; y++)
        for (int c = 0; c < 6; c++) slots.push_back(Point{rackCols[c], y});

    std::shuffle(slots.begin(), slots.end(), rng);
    slots.resize(numShelves);
    std::sort(slots.begin(), slots.end(), [](const Point& a, const Point& b) {
        return a.y != b.y ? a.y < b.y : a.x < b.x;
    });

    for (int i = 0; i < numShelves; i++) {
        Shelf sh;
        sh.id  = i + 1;
        sh.pos = slots[i];
        shelves.push_back(sh);
        grid[sh.pos.y][sh.pos.x] = Tile::Shelf;
    }

    // Packages arrive on dock area with diffrent assigned shelves.
    std::vector<int> ids;
    for (int i = 1; i <= numShelves; i++) ids.push_back(i);
    std::shuffle(ids.begin(), ids.end(), rng);

    for (int i = 0; i < numPackages; i++) {
        Package p;
        p.id          = i + 1;
        p.targetShelf = ids[i];
        p.dockPos     = Point{0, i + 1};
        packages.push_back(p);
        grid[p.dockPos.y][p.dockPos.x] = Tile::Dock;
    }

    // reset robot
    robotPos      = Point{1, ROWS - 1};
    robotDir      = Dir::Up;
    carryingIdx   = -1;
    currentTarget = -1;
    state         = State::Idle;
    totalTime     = 0;
    timer         = 0;
}

void Warehouse::start() {
    if (state == State::Idle) {
        state     = State::PlanPickup;
        totalTime = 0;
        timer     = 0;
    }
}

// pick closest package at dock
void Warehouse::planPickup() {
    int best = -1;
    std::vector<Point> bestPath, tmp;

    for (size_t i = 0; i < packages.size(); i++) {
        if (packages[i].stored) continue;
        if (!findPathNextTo(grid, robotPos, packages[i].dockPos, tmp)) continue;
        if (best == -1 || tmp.size() < bestPath.size()) {
            best     = (int)i;
            bestPath = tmp;
        }
    }

    if (best == -1) {          // no more box = done
        state = State::Done;
        return;
    }

    currentTarget = best;
    packages[best].startTime = totalTime;
    path    = bestPath;
    pathIdx = 0;
    state   = State::GoToPickup;
}

// plan route to tile next to shelf
void Warehouse::planDrop() {
    const Shelf& sh = shelves[packages[currentTarget].targetShelf - 1];
    if (!findPathNextTo(grid, robotPos, sh.pos, path)) {
        state = State::Done; 
        return;
    }
    pathIdx = 0;
    state   = State::GoToShelf;
}

void Warehouse::update(double dt) {
    if (!isRunning()) return;

    totalTime += dt;
    timer -= dt;
    if (timer > 0) return;

    switch (state) {
    case State::PlanPickup:
        planPickup();
        break;

    case State::GoToPickup:
        if (pathIdx < path.size()) {                 // keep walking
            Point next = path[pathIdx++];
            robotDir = dirTo(robotPos, next);
            robotPos = next;
            timer = STEP_TIME;
        } else {                                     // arrived face package and grab
            Package& p = packages[currentTarget];
            robotDir    = dirTo(robotPos, p.dockPos);
            p.carried   = true;
            carryingIdx = currentTarget;
            state       = State::PlanDrop;
            timer       = ACTION_TIME;
        }
        break;

    case State::PlanDrop:
        planDrop();
        break;

    case State::GoToShelf:
        if (pathIdx < path.size()) {
            Point next = path[pathIdx++];
            robotDir = dirTo(robotPos, next);
            robotPos = next;
            timer = STEP_TIME;
        } else {                                     // arrived so face shelf and place
            Package& p = packages[currentTarget];
            Shelf&  sh = shelves[p.targetShelf - 1];
            robotDir     = dirTo(robotPos, sh.pos);
            sh.packageId = p.id;
            p.carried    = false;
            p.stored     = true;
            p.endTime    = totalTime;
            locationLog[p.id] = sh.id;               // keep log
            carryingIdx  = -1;
            state        = State::PlanPickup;
            timer        = ACTION_TIME;
        }
        break;

    default:
        break;
    }
}
