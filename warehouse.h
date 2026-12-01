#pragma once
#include <map>
#include <vector>
#include "types.h"
#include "utils.h"

class Warehouse {
public:
    Grid                 grid;
    std::vector<Shelf>   shelves;
    std::vector<Package> packages;

    // robot
    Point  robotPos;
    Dir    robotDir;
    int    carryingIdx;          
    State  state;
    double totalTime;

    // current route
    std::vector<Point> path;
    size_t             pathIdx;

    // Memory of every package
    std::map<int, int> locationLog;

    Warehouse();
    void generate(const Settings& s); 
    void start();                      
    void update(double dt);             
    bool isRunning() const;

private:
    double timer;                       
    int    currentTarget;              

    void planPickup();
    void planDrop();
};
