#pragma once
#include <vector>
#include "types.h"

typedef std::vector<std::vector<Tile>> Grid;   // access as gridyx

bool inBounds(Point p);
bool isWalkable(const Grid& grid, Point p);
bool isAdjacent(Point a, Point b);
Dir  dirTo(Point from, Point to);

bool findPathNextTo(const Grid& grid, Point start, Point target, std::vector<Point>& path);
