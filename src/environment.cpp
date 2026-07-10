#include "environment.h"

#include "rlgl.h"

#include <cmath>

namespace
{
constexpr float hexVerticalSpacing = 1.7320508f;
constexpr float columnBaseY = -2.35f;

Color FadeColor(Color color, float amount)
{
    if (amount < 0.0f) amount = 0.0f;
    if (amount > 1.0f) amount = 1.0f;

    return {
        static_cast<unsigned char>(static_cast<float>(color.r) * amount),
        static_cast<unsigned char>(static_cast<float>(color.g) * amount),
        static_cast<unsigned char>(static_cast<float>(color.b) * amount),
        color.a
    };
}

unsigned int HashTile(int x, int y, int salt)
{
    unsigned int value = static_cast<unsigned int>((x + 31) * 73856093) ^
                         static_cast<unsigned int>((y + 47) * 19349663) ^
                         static_cast<unsigned int>((salt + 17) * 83492791);

    value ^= value >> 13;
    value *= 1274126177u;
    return value ^ (value >> 16);
}

float HashFloat(int x, int y, int salt)
{
    return static_cast<float>(HashTile(x, y, salt) & 0xffffu) / 65535.0f;
}

float GetTileHeight(int column, int row, int columns, int rows)
{
    const float centerX = (static_cast<float>(columns) - 1.0f) * 0.5f;
    const float centerY = (static_cast<float>(rows) - 1.0f) * 0.5f;
    const float dx = (static_cast<float>(column) - centerX) / centerX;
    const float dy = (static_cast<float>(row) - centerY) / centerY;
    const float distance = std::sqrt((dx * dx) + (dy * dy));
    const float rim = (distance > 0.72f) ? 0.54f : 0.0f;
    const float island = (HashFloat(column, row, 4) > 0.84f) ? 0.32f : 0.0f;

    return 0.18f + rim + island + HashFloat(column, row, 9) * 0.18f;
}

bool IsTileActive(int column, int row, int columns, int rows)
{
    const float centerX = (static_cast<float>(columns) - 1.0f) * 0.5f;
    const float centerY = (static_cast<float>(rows) - 1.0f) * 0.5f;
    const float dx = (static_cast<float>(column) - centerX) / centerX;
    const float dy = (static_cast<float>(row) - centerY) / centerY;
    const float distance = (dx * dx * 0.86f) + (dy * dy * 1.2f);

    if (distance > 1.08f)
    {
        return false;
    }

    return !(distance > 0.82f && HashFloat(column, row, 21) > 0.72f);
}

std::array<Vector3, 6> GetHexPoints(Vector3 center, float radius)
{
    std::array<Vector3, 6> points = {};
    const float angleStep = 2.0f * PI / 6.0f;

    for (int i = 0; i < 6; i++)
    {
        const float angle = static_cast<float>(i) * angleStep;

        points[static_cast<size_t>(i)] = {
            center.x + std::cos(angle) * radius,
            center.y,
            center.z + std::sin(angle) * radius
        };
    }

    return points;
}

Vector3 GetHexCenter(int column, int row, int columns, int rows, float radius)
{
    const float horizontalDistance = 1.5f * radius;
    const float verticalDistance = hexVerticalSpacing * radius;
    const float totalWidth = (static_cast<float>(columns) - 1.0f) * horizontalDistance;
    const float totalHeight = (static_cast<float>(rows) - 1.0f) * verticalDistance;
    const float startX = -totalWidth * 0.5f;
    const float startZ = -totalHeight * 0.5f;
    const float columnOffset = (column % 2 == 0) ? -verticalDistance * 0.25f : verticalDistance * 0.25f;

    return {
        startX + static_cast<float>(column) * horizontalDistance,
        0.0f,
        startZ + columnOffset + static_cast<float>(row) * verticalDistance
    };
}

float GetHexArea(float radius)
{
    return 3.0f * hexVerticalSpacing * radius * radius * 0.5f;
}

bool IsPointInsideHex(Vector3 point, const HexTile &tile)
{
    if (!tile.active)
    {
        return false;
    }

    bool isInside = false;

    for (int i = 0, j = 5; i < 6; j = i++)
    {
        const Vector3 &current = tile.points[static_cast<size_t>(i)];
        const Vector3 &previous = tile.points[static_cast<size_t>(j)];
        const bool crossesZ = (current.z > point.z) != (previous.z > point.z);

        if (!crossesZ)
        {
            continue;
        }

        const float edgeX = (previous.x - current.x) * (point.z - current.z) / (previous.z - current.z) + current.x;

        if (point.x < edgeX)
        {
            isInside = !isInside;
        }
    }

    return isInside;
}

bool GetMousePointOnGround(Camera3D camera, Vector3 *point)
{
    const Ray mouseRay = GetMouseRay(GetMousePosition(), camera);

    if (std::abs(mouseRay.direction.y) < 0.0001f)
    {
        return false;
    }

    const float distance = -mouseRay.position.y / mouseRay.direction.y;

    if (distance < 0.0f)
    {
        return false;
    }

    point->x = mouseRay.position.x + mouseRay.direction.x * distance;
    point->y = 0.0f;
    point->z = mouseRay.position.z + mouseRay.direction.z * distance;

    return true;
}

void DrawHexOutline(const HexTile &tile, Color color)
{
    rlSetLineWidth(3.0f);

    for (int i = 0; i < 6; i++)
    {
        const Vector3 &start = tile.points[static_cast<size_t>(i)];
        const Vector3 &end = tile.points[static_cast<size_t>((i + 1) % 6)];

        DrawLine3D(start, end, color);
    }

    rlSetLineWidth(1.0f);
}

void DrawFilledHex(const HexTile &tile, Color color)
{
    rlBegin(RL_TRIANGLES);

    for (int i = 0; i < 6; i++)
    {
        const Vector3 &current = tile.points[static_cast<size_t>(i)];
        const Vector3 &next = tile.points[static_cast<size_t>((i + 1) % 6)];

        rlColor4ub(color.r, color.g, color.b, color.a);
        rlVertex3f(tile.center.x, tile.center.y + 0.01f, tile.center.z);

        rlColor4ub(color.r, color.g, color.b, color.a);
        rlVertex3f(next.x, next.y + 0.01f, next.z);

        rlColor4ub(color.r, color.g, color.b, color.a);
        rlVertex3f(current.x, current.y + 0.01f, current.z);
    }

    rlEnd();
}

void DrawHexColumnTop(const HexTile &tile, Color color)
{
    DrawFilledHex(tile, color);

    for (int i = 0; i < 6; i++)
    {
        const Vector3 &current = tile.points[static_cast<size_t>(i)];
        const Vector3 &next = tile.points[static_cast<size_t>((i + 1) % 6)];
        const Vector3 innerCurrent = {
            tile.center.x + (current.x - tile.center.x) * 0.82f,
            tile.center.y + 0.014f,
            tile.center.z + (current.z - tile.center.z) * 0.82f
        };
        const Vector3 innerNext = {
            tile.center.x + (next.x - tile.center.x) * 0.82f,
            tile.center.y + 0.014f,
            tile.center.z + (next.z - tile.center.z) * 0.82f
        };

        DrawLine3D(innerCurrent, innerNext, FadeColor(GOLD, 0.92f));
    }

}

void DrawHexColumnSides(const HexTile &tile)
{
    const Color sideColors[6] = {
        { 84, 55, 20, 255 },
        { 62, 39, 15, 255 },
        { 42, 29, 15, 255 },
        { 70, 45, 18, 255 },
        { 96, 61, 19, 255 },
        { 57, 37, 17, 255 }
    };

    rlBegin(RL_TRIANGLES);

    for (int i = 0; i < 6; i++)
    {
        const Vector3 &topA = tile.points[static_cast<size_t>(i)];
        const Vector3 &topB = tile.points[static_cast<size_t>((i + 1) % 6)];
        const Vector3 bottomA = { topA.x, columnBaseY, topA.z };
        const Vector3 bottomB = { topB.x, columnBaseY, topB.z };
        const Color side = sideColors[i];
        const Color lowSide = FadeColor(side, 0.48f);

        rlColor4ub(side.r, side.g, side.b, side.a);
        rlVertex3f(topA.x, topA.y, topA.z);
        rlColor4ub(side.r, side.g, side.b, side.a);
        rlVertex3f(topB.x, topB.y, topB.z);
        rlColor4ub(lowSide.r, lowSide.g, lowSide.b, lowSide.a);
        rlVertex3f(bottomB.x, bottomB.y, bottomB.z);

        rlColor4ub(side.r, side.g, side.b, side.a);
        rlVertex3f(topA.x, topA.y, topA.z);
        rlColor4ub(lowSide.r, lowSide.g, lowSide.b, lowSide.a);
        rlVertex3f(bottomB.x, bottomB.y, bottomB.z);
        rlColor4ub(lowSide.r, lowSide.g, lowSide.b, lowSide.a);
        rlVertex3f(bottomA.x, bottomA.y, bottomA.z);
    }

    rlEnd();

    for (int i = 0; i < 6; i++)
    {
        const Vector3 &top = tile.points[static_cast<size_t>(i)];
        const Vector3 bottom = { top.x, columnBaseY, top.z };
        DrawLine3D(top, bottom, { 34, 24, 16, 155 });
    }

}
}

HexGrid CreateHexGrid(int columns, int rows, float radius)
{
    HexGrid grid = {};
    grid.columns = columns;
    grid.rows = rows;
    grid.radius = radius;
    grid.width = ((static_cast<float>(columns) - 1.0f) * 1.5f * radius) + (2.0f * radius);
    grid.height = ((static_cast<float>(rows) - 1.0f) * hexVerticalSpacing * radius) + (hexVerticalSpacing * radius);
    grid.tiles.reserve(static_cast<size_t>(columns * rows));

    for (int row = 0; row < rows; row++)
    {
        for (int column = 0; column < columns; column++)
        {
            HexTile tile = {};
            tile.x = column;
            tile.y = row;
            tile.center = GetHexCenter(column, row, columns, rows, radius);
            tile.center.y = GetTileHeight(column, row, columns, rows);
            tile.points = GetHexPoints(tile.center, radius);
            tile.radius = radius;
            tile.area = GetHexArea(radius);
            tile.height = tile.center.y - columnBaseY;
            tile.active = IsTileActive(column, row, columns, rows);
            tile.hovered = false;
            tile.selected = false;

            grid.tiles.push_back(tile);
        }
    }

    return grid;
}

HexTile *GetHexTile(HexGrid &grid, int x, int y)
{
    if (x < 0 || y < 0 || x >= grid.columns || y >= grid.rows)
    {
        return nullptr;
    }

    return &grid.tiles[static_cast<size_t>(y * grid.columns + x)];
}

const HexTile *GetHexTile(const HexGrid &grid, int x, int y)
{
    if (x < 0 || y < 0 || x >= grid.columns || y >= grid.rows)
    {
        return nullptr;
    }

    return &grid.tiles[static_cast<size_t>(y * grid.columns + x)];
}

void DrawHexGrid(const HexGrid &grid, Color color, HexSelection selection)
{
    (void)selection;

    for (const HexTile &tile : grid.tiles)
    {
        if (!tile.active)
        {
            continue;
        }

        DrawHexColumnSides(tile);
    }

    for (const HexTile &tile : grid.tiles)
    {
        if (!tile.active)
        {
            continue;
        }

        Color topColor = { 199, 117, 16, 255 };

        if (((tile.x + tile.y) % 3) == 0)
        {
            topColor = { 226, 143, 22, 255 };
        }

        DrawHexColumnTop(tile, topColor);
        DrawHexOutline(tile, color);
    }
}

HexSelection GetMouseHexSelection(Camera3D camera, const HexGrid &grid)
{
    Vector3 mousePoint = {};

    if (!GetMousePointOnGround(camera, &mousePoint))
    {
        return { false, -1, -1 };
    }

    for (const HexTile &tile : grid.tiles)
    {
        if (!tile.active)
        {
            continue;
        }

        if (IsPointInsideHex(mousePoint, tile))
        {
            return { true, tile.x, tile.y };
        }
    }

    return { false, -1, -1 };
}
