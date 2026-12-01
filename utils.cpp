#include "utils.h"
#include <algorithm>
#include <queue>

bool inBounds(Point p) {
    return p.x >= 0 && p.x < COLS && p.y >= 0 && p.y < ROWS;
}

bool isWalkable(const Grid& grid, Point p) {
    return inBounds(p) && grid[p.y][p.x] == Tile::Empty;
}

bool isAdjacent(Point a, Point b) {
    return std::abs(a.x - b.x) + std::abs(a.y - b.y) == 1;
}

Dir dirTo(Point from, Point to) {
    if (to.x > from.x) return Dir::Right;
    if (to.x < from.x) return Dir::Left;
    if (to.y > from.y) return Dir::Down;
    return Dir::Up;
}

bool findPathNextTo(const Grid& grid, Point start, Point target, std::vector<Point>& path) {
    path.clear();
    if (isAdjacent(start, target)) return true;   // already there

    std::vector<std::vector<bool>>  seen(ROWS, std::vector<bool>(COLS, false));
    std::vector<std::vector<Point>> parent(ROWS, std::vector<Point>(COLS, Point{-1, -1}));
    std::queue<Point> q;
    q.push(start);
    seen[start.y][start.x] = true;

    const int dx[4] = {0, 1, 0, -1};
    const int dy[4] = {-1, 0, 1, 0};

    while (!q.empty()) {
        Point cur = q.front();
        q.pop();

        if (isAdjacent(cur, target)) {            // found a tile next to the target
            Point p = cur;
            while (!(p == start)) {
                path.push_back(p);
                p = parent[p.y][p.x];
            }
            std::reverse(path.begin(), path.end());
            return true;
        }

        for (int d = 0; d < 4; d++) {
            Point n{cur.x + dx[d], cur.y + dy[d]};
            if (!isWalkable(grid, n) || seen[n.y][n.x]) continue;
            seen[n.y][n.x] = true;
            parent[n.y][n.x] = cur;
            q.push(n);
        }
    }
    return false;
}
