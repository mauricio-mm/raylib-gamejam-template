#ifndef ENVIRONMENT_H
#define ENVIRONMENT_H

#include "raylib.h"

#include <array>
#include <vector>

struct HexSelection
{
    bool isSelected;
    int x;
    int y;
};

struct HexTile
{
    int x;
    int y;
    Vector3 center;
    std::array<Vector3, 6> points;
    float radius;
    float area;
    float height;
    bool active;
    bool hovered;
    bool selected;
};

struct HexGrid
{
    int columns;
    int rows;
    float radius;
    float width;
    float height;
    std::vector<HexTile> tiles;
};

HexGrid CreateHexGrid(int columns, int rows, float radius);
HexTile *GetHexTile(HexGrid &grid, int x, int y);
const HexTile *GetHexTile(const HexGrid &grid, int x, int y);
void DrawHexGrid(const HexGrid &grid, Color color, HexSelection selection);
HexSelection GetMouseHexSelection(Camera3D camera, const HexGrid &grid);

#endif
