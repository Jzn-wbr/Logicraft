#include "world.hpp"
#include "circuit_ports.hpp"

#include <algorithm>
#include <cmath>
#include <random>

const std::map<BlockType, BlockInfo> BLOCKS = {
    {BlockType::Air, {"Air", false, {0.7f, 0.85f, 1.0f}}},
    {BlockType::Grass, {"Grass", true, {0.2f, 0.7f, 0.2f}}},
    {BlockType::Dirt, {"Dirt", true, {0.62f, 0.4f, 0.22f}}},
    {BlockType::Stone, {"Stone", true, {0.78f, 0.78f, 0.78f}}},
    {BlockType::Wood, {"Wood", true, {0.8f, 0.65f, 0.45f}}},
    {BlockType::Leaves, {"Leaves", true, {0.25f, 0.6f, 0.25f}}},
    {BlockType::Water, {"Water", false, {0.2f, 0.4f, 0.9f}}},
    {BlockType::Plank, {"Plank", true, {0.75f, 0.6f, 0.4f}}},
    {BlockType::Sand, {"Sand", true, {0.9f, 0.8f, 0.6f}}},
    {BlockType::Glass, {"Glass", true, {0.82f, 0.93f, 0.98f}}},
    {BlockType::AndGate, {"AND", true, {0.18f, 0.7f, 0.32f}}},
    {BlockType::OrGate, {"OR", true, {0.92f, 0.56f, 0.18f}}},
    {BlockType::NotGate, {"NOT", true, {0.45f, 0.25f, 0.7f}}},
    {BlockType::XorGate, {"XOR", true, {0.2f, 0.5f, 0.9f}}},
    {BlockType::DFlipFlop, {"FLIPFLOP D", true, {0.2f, 0.78f, 0.72f}}},
    {BlockType::AddGate, {"ADD", true, {0.9f, 0.42f, 0.3f}}},
    {BlockType::Counter, {"Counter", true, {0.8f, 0.8f, 0.25f}}},
    {BlockType::Led, {"LED", true, {0.95f, 0.9f, 0.2f}}},
    {BlockType::Button, {"Button", true, {0.6f, 0.2f, 0.2f}}},
    {BlockType::Wire, {"Wire", true, {0.61f, 0.11f, 0.25f}}},
    {BlockType::Sign, {"Sign", false, {0.85f, 0.7f, 0.45f}}},
    {BlockType::Splitter, {"Splitter", true, {0.2f, 0.75f, 0.7f}}},
    {BlockType::Merger, {"Merger", true, {0.75f, 0.4f, 0.85f}}},
    {BlockType::Decoder, {"Decoder", true, {0.35f, 0.55f, 0.85f}}},
    {BlockType::Multiplexer, {"Mux", true, {0.55f, 0.35f, 0.85f}}},
    {BlockType::Comparator, {"Comparator", true, {0.25f, 0.52f, 0.86f}}},
    {BlockType::Clock, {"CLK", true, {0.9f, 0.82f, 0.25f}}},
};

const std::vector<BlockType> HOTBAR = {BlockType::Dirt, BlockType::Grass, BlockType::Wood,
                                       BlockType::Stone, BlockType::Glass, BlockType::NotGate,
                                       BlockType::Splitter, BlockType::Merger};
const std::vector<BlockType> INVENTORY_ALLOWED = {BlockType::Dirt, BlockType::Grass,     BlockType::Wood,
                                                  BlockType::Stone, BlockType::Glass,     BlockType::AndGate,
                                                  BlockType::OrGate, BlockType::NotGate,  BlockType::XorGate,
                                                  BlockType::DFlipFlop, BlockType::AddGate, BlockType::Counter,
                                                  BlockType::Led,   BlockType::Button,    BlockType::Wire,
                                                  BlockType::Sign,  BlockType::Splitter,  BlockType::Merger,
                                                  BlockType::Decoder, BlockType::Multiplexer, BlockType::Comparator,
                                                  BlockType::Clock};

bool isSolid(BlockType b) { return BLOCKS.at(b).solid; }

bool occludesFaces(BlockType b)
{
    if (b == BlockType::Wire)
        return false;
    if (b == BlockType::Glass)
        return false;
    return isSolid(b);
}

bool isTransparent(BlockType b)
{
    if (b == BlockType::Wire)
        return true;
    if (b == BlockType::Glass)
        return true;
    return !isSolid(b);
}

World::World(int w, int h, int d)
    : width(w), height(h), depth(d), tiles(w * h * d, BlockType::Air), orientation(w * h * d, 0), power(w * h * d, 0),
      powerWidth(w * h * d, 8), cableFaults(w * h * d), buttonState(w * h * d, 0), buttonValue(w * h * d, 0),
      buttonWidth(w * h * d, 0), splitterWidth(w * h * d, 1), splitterOrder(w * h * d, 0),
      clockFreq(w * h * d, 0), signText(w * h * d)
{
}

BlockType World::get(int x, int y, int z) const { return tiles[index(x, y, z)]; }

void World::set(int x, int y, int z, BlockType b)
{
    int idx = index(x, y, z);
    if (isDirectional(tiles[idx]))
        portOutputs.erase(idx);
    tiles[idx] = b;
    orientation[idx] = 0;
    power[idx] = 0;
    powerWidth[idx] = b == BlockType::Wire ? 1 : 8;
    cableFaults[idx] = {};
    if (b != BlockType::Button)
    {
        buttonState[idx] = 0;
        buttonValue[idx] = 0;
        buttonWidth[idx] = 0;
    }
    else
    {
        buttonValue[idx] = 1; // default button payload is 1 (1-bit)
        buttonWidth[idx] = 1; // default to 1-bit bus
    }
    splitterWidth[idx] = 1;
    splitterOrder[idx] = 0;
    if (b != BlockType::Clock)
    {
        clockFreq[idx] = 0;
    }
    else
    {
        clockFreq[idx] = 60; // default frequency
    }
    if (b != BlockType::Sign)
        signText[idx].clear();
}

uint8_t World::getOrientation(int x, int y, int z) const { return orientation[index(x, y, z)]; }

void World::setOrientation(int x, int y, int z, uint8_t turns)
{
    int i = index(x, y, z);
    const uint8_t next = isDirectional(tiles[i]) ? turns & 3 : 0;
    if (orientation[i] != next)
        portOutputs.erase(i);
    orientation[i] = next;
}

bool World::hasRotatedBlocks() const
{
    return std::any_of(orientation.begin(), orientation.end(), [](uint8_t turns) { return turns != 0; });
}

uint8_t World::getPower(int x, int y, int z) const { return power[index(x, y, z)]; }

uint8_t World::getPowerWidth(int x, int y, int z) const { return powerWidth[index(x, y, z)]; }

void World::setPower(int x, int y, int z, uint8_t v) { power[index(x, y, z)] = v; }

void World::setPowerWidth(int x, int y, int z, uint8_t w)
{
    powerWidth[index(x, y, z)] = std::clamp<uint8_t>(w, 1, 8);
}

uint8_t World::getButtonState(int x, int y, int z) const { return buttonState[index(x, y, z)]; }

void World::setButtonState(int x, int y, int z, uint8_t v) { buttonState[index(x, y, z)] = v; }

uint8_t World::getButtonValue(int x, int y, int z) const { return buttonValue[index(x, y, z)]; }

void World::setButtonValue(int x, int y, int z, uint8_t v)
{
    int i = index(x, y, z);
    uint8_t width = buttonWidth[i];
    if (width == 0)
        width = 8;
    uint8_t mask = (width >= 8) ? 0xFFu : static_cast<uint8_t>((1u << width) - 1u);
    buttonValue[i] = static_cast<uint8_t>(v & mask);
}

uint8_t World::getButtonWidth(int x, int y, int z) const { return buttonWidth[index(x, y, z)]; }

void World::setButtonWidth(int x, int y, int z, uint8_t bits)
{
    int i = index(x, y, z);
    uint8_t clamped = static_cast<uint8_t>(std::clamp<int>(bits, 1, 8));
    buttonWidth[i] = clamped;
    uint8_t mask = (clamped >= 8) ? 0xFFu : static_cast<uint8_t>((1u << clamped) - 1u);
    buttonValue[i] &= mask; // trim stored payload to the new width
}

uint8_t World::getSplitterWidth(int x, int y, int z) const { return splitterWidth[index(x, y, z)]; }
void World::setSplitterWidth(int x, int y, int z, uint8_t bits)
{
    int i = index(x, y, z);
    splitterWidth[i] = static_cast<uint8_t>(std::clamp<int>(bits, 1, 7));
}
uint8_t World::getSplitterOrder(int x, int y, int z) const { return splitterOrder[index(x, y, z)]; }
void World::setSplitterOrder(int x, int y, int z, uint8_t order)
{
    int i = index(x, y, z);
    splitterOrder[i] = static_cast<uint8_t>(order & 0x1u);
}

uint8_t World::getClockFreq(int x, int y, int z) const { return clockFreq[index(x, y, z)]; }
void World::setClockFreq(int x, int y, int z, uint8_t freq)
{
    int i = index(x, y, z);
    uint8_t clamped = static_cast<uint8_t>(std::clamp<int>(freq, 1, 255));
    clockFreq[i] = clamped;
}

void World::toggleButton(int x, int y, int z)
{
    int idx = index(x, y, z);
    buttonState[idx] = buttonState[idx] ? 0 : 1;
}

int World::index(int x, int y, int z) const { return (y * depth + z) * width + x; }

int World::totalSize() const { return static_cast<int>(tiles.size()); }

void World::overwritePower(const std::vector<uint8_t> &next, const std::vector<uint8_t> &nextW)
{
    power = next;
    powerWidth = nextW;
}

int World::getWidth() const { return width; }
int World::getHeight() const { return height; }
int World::getDepth() const { return depth; }

void World::generate(unsigned seed)
{
    std::mt19937 rng(seed);
    (void)rng;

    int surface = height / 4;
    std::fill(power.begin(), power.end(), 0);
    std::fill(powerWidth.begin(), powerWidth.end(), 8);
    std::fill(buttonState.begin(), buttonState.end(), 0);
    std::fill(buttonWidth.begin(), buttonWidth.end(), 0);
    std::fill(splitterWidth.begin(), splitterWidth.end(), 1);
    std::fill(splitterOrder.begin(), splitterOrder.end(), 0);
    for (int z = 0; z < depth; ++z)
    {
        for (int x = 0; x < width; ++x)
        {
            for (int y = 0; y < height; ++y)
            {
                BlockType b = BlockType::Air;
                if (y == 0)
                {
                    b = BlockType::Stone;
                }
                else if (y < surface - 2)
                {
                    b = BlockType::Stone;
                }
                else if (y < surface - 1)
                {
                    b = BlockType::Dirt;
                }
                else if (y == surface - 1)
                {
                    b = BlockType::Grass;
                }
                set(x, y, z, b);
            }
        }
    }
}

bool World::inside(int x, int y, int z) const
{
    return x >= 0 && x < width && y >= 0 && y < height && z >= 0 && z < depth;
}

int World::surfaceY(int x, int z) const
{
    for (int y = height - 1; y >= 0; --y)
    {
        if (isSolid(get(x, y, z)))
        {
            return y + 1;
        }
    }
    return height / 2;
}

const std::string &World::getSignText(int x, int y, int z) const
{
    static const std::string empty;
    int idx = index(x, y, z);
    if (idx < 0 || idx >= static_cast<int>(signText.size()))
        return empty;
    return signText[idx];
}

void World::setSignText(int x, int y, int z, const std::string &text)
{
    int idx = index(x, y, z);
    if (idx < 0 || idx >= static_cast<int>(signText.size()))
        return;
    signText[idx] = text;
}

bool collidesAt(const World &world, float px, float py, float pz, float playerHeight)
{
    float halfWidth = 0.3f;
    int minX = static_cast<int>(std::floor(px - halfWidth));
    int maxX = static_cast<int>(std::floor(px + halfWidth));
    int minZ = static_cast<int>(std::floor(pz - halfWidth));
    int maxZ = static_cast<int>(std::floor(pz + halfWidth));
    int minY = static_cast<int>(std::floor(py));
    int maxY = static_cast<int>(std::floor(py + playerHeight));
    for (int x = minX; x <= maxX; ++x)
    {
        for (int z = minZ; z <= maxZ; ++z)
        {
            for (int y = minY; y <= maxY; ++y)
            {
                if (world.inside(x, y, z) && isSolid(world.get(x, y, z)))
                {
                    return true;
                }
            }
        }
    }
    return false;
}

bool blockIntersectsPlayer(const Player &player, int bx, int by, int bz, float playerHeight)
{
    float halfWidth = 0.3f;
    float minX = player.x - halfWidth;
    float maxX = player.x + halfWidth;
    float minZ = player.z - halfWidth;
    float maxZ = player.z + halfWidth;
    float minY = player.y;
    float maxY = player.y + playerHeight;
    return (bx + 1 > minX && bx < maxX && bz + 1 > minZ && bz < maxZ && by + 1 > minY && by < maxY);
}

HitInfo raycast(const World &world, float ox, float oy, float oz, float dx, float dy, float dz, float maxDist)
{
    const float epsilon = 1e-6f;
    ox += dx * 0.01f;
    oy += dy * 0.01f;
    oz += dz * 0.01f;

    int x = static_cast<int>(std::floor(ox));
    int y = static_cast<int>(std::floor(oy));
    int z = static_cast<int>(std::floor(oz));

    float invDx = (std::abs(dx) < epsilon) ? 1e30f : 1.0f / dx;
    float invDy = (std::abs(dy) < epsilon) ? 1e30f : 1.0f / dy;
    float invDz = (std::abs(dz) < epsilon) ? 1e30f : 1.0f / dz;

    int stepX = (dx > 0) ? 1 : (dx < 0 ? -1 : 0);
    int stepY = (dy > 0) ? 1 : (dy < 0 ? -1 : 0);
    int stepZ = (dz > 0) ? 1 : (dz < 0 ? -1 : 0);

    float nextX = (dx > 0) ? (x + 1.0f) : static_cast<float>(x);
    float nextY = (dy > 0) ? (y + 1.0f) : static_cast<float>(y);
    float nextZ = (dz > 0) ? (z + 1.0f) : static_cast<float>(z);

    float tMaxX = (stepX != 0) ? (nextX - ox) * invDx : 1e30f;
    float tMaxY = (stepY != 0) ? (nextY - oy) * invDy : 1e30f;
    float tMaxZ = (stepZ != 0) ? (nextZ - oz) * invDz : 1e30f;

    float tDeltaX = (stepX != 0) ? std::abs(invDx) : 1e30f;
    float tDeltaY = (stepY != 0) ? std::abs(invDy) : 1e30f;
    float tDeltaZ = (stepZ != 0) ? std::abs(invDz) : 1e30f;

    float t = 0.0f;
    int nx = 0, ny = 0, nz = 0;
    for (int i = 0; i < 4096 && t <= maxDist; ++i)
    {
        if (tMaxX < tMaxY)
        {
            if (tMaxX < tMaxZ)
            {
                x += stepX;
                t = tMaxX;
                tMaxX += tDeltaX;
                nx = (stepX > 0) ? -1 : 1;
                ny = 0;
                nz = 0;
            }
            else
            {
                z += stepZ;
                t = tMaxZ;
                tMaxZ += tDeltaZ;
                nx = 0;
                ny = 0;
                nz = (stepZ > 0) ? -1 : 1;
            }
        }
        else
        {
            if (tMaxY < tMaxZ)
            {
                y += stepY;
                t = tMaxY;
                tMaxY += tDeltaY;
                nx = 0;
                ny = (stepY > 0) ? -1 : 1;
                nz = 0;
            }
            else
            {
                z += stepZ;
                t = tMaxZ;
                tMaxZ += tDeltaZ;
                nx = 0;
                ny = 0;
                nz = (stepZ > 0) ? -1 : 1;
            }
        }

        if (world.inside(x, y, z))
        {
            BlockType b = world.get(x, y, z);
            if (isSolid(b) || b == BlockType::Sign)
            {
                return {x, y, z, nx, ny, nz, true};
            }
        }
    }
    return {0, 0, 0, 0, 0, 0, false};
}

namespace
{
std::array<int, 3> coordinates(const World &world, int flat)
{
    return {flat % world.getWidth(), flat / world.getWidth() / world.getDepth(),
            flat / world.getWidth() % world.getDepth()};
}

void collectCableNetwork(const World &world, int start, int label, std::vector<int> &labels, std::vector<int> &cells)
{
    cells.clear();
    cells.push_back(start);
    labels[start] = label;
    const auto [sx, sy, sz] = coordinates(world, start);
    const uint8_t width = world.getPowerWidth(sx, sy, sz);
    for (size_t cursor = 0; cursor < cells.size(); ++cursor)
    {
        const auto [x, y, z] = coordinates(world, cells[cursor]);
        for (const auto &[dx, dy, dz] : circuitDirections)
        {
            const int nx = x + dx, ny = y + dy, nz = z + dz;
            if (!world.inside(nx, ny, nz) || world.get(nx, ny, nz) != BlockType::Wire ||
                world.getPowerWidth(nx, ny, nz) != width)
                continue;
            const int flat = world.index(nx, ny, nz);
            if (labels[flat] == -1)
            {
                labels[flat] = label;
                cells.push_back(flat);
            }
        }
    }
}
} // namespace

const CableFault &World::getCableFault(int x, int y, int z) const { return cableFaults[index(x, y, z)]; }

std::vector<std::array<int, 3>> World::cableNetwork(int x, int y, int z) const
{
    if (!inside(x, y, z) || get(x, y, z) != BlockType::Wire)
        return {};
    std::vector<int> labels(totalSize(), -1), cells;
    collectCableNetwork(*this, index(x, y, z), 0, labels, cells);
    std::vector<std::array<int, 3>> result;
    result.reserve(cells.size());
    for (int flat : cells)
        result.push_back(coordinates(*this, flat));
    return result;
}

uint8_t World::requiredInputWidth(int x, int y, int z, int dx, int dy, int dz) const
{
    const BlockType type = get(x, y, z);
    const auto [px, pz] = rotateHorizontal(dx, dz, 4 - getOrientation(x, y, z));
    if (dy != 0)
        return 0;
    if ((type == BlockType::DFlipFlop && px == -1 && pz == 0) ||
        (type == BlockType::AddGate && px == 0 && pz == -1) ||
        (type == BlockType::Decoder && px == 1 && pz == 0))
        return 1;
    if (type == BlockType::Merger && px == -1 && pz == 0)
        return getSplitterWidth(x, y, z);
    return 0;
}

uint8_t World::suggestedCableWidth(const HitInfo &face) const
{
    const auto type = get(face.x, face.y, face.z);
    if (type == BlockType::Wire)
        return getPowerWidth(face.x, face.y, face.z);
    if (type == BlockType::Button)
        return getButtonWidth(face.x, face.y, face.z);
    uint8_t required = requiredInputWidth(face.x, face.y, face.z, face.nx, face.ny, face.nz);
    if (required)
        return required;
    const auto output = portOutputs.find(index(face.x, face.y, face.z));
    const std::array<int, 3> offset{face.nx, face.ny, face.nz};
    const auto direction = std::find(circuitDirections.begin(), circuitDirections.end(), offset);
    if (output != portOutputs.end() && direction != circuitDirections.end())
    {
        uint8_t width = output->second[direction - circuitDirections.begin()].width;
        if (width)
            return width;
    }
    return 1;
}

void World::inferLegacyCableWidths()
{
    struct LegacyNetwork
    {
        std::vector<int> cells;
        std::vector<std::pair<int, int>> ports;
    };
    std::vector<int> labels(totalSize(), -1);
    std::vector<LegacyNetwork> networks;
    for (int flat = 0; flat < totalSize(); ++flat)
    {
        if (tiles[flat] != BlockType::Wire || labels[flat] != -1)
            continue;
        int label = static_cast<int>(networks.size());
        auto &network = networks.emplace_back();
        collectCableNetwork(*this, flat, label, labels, network.cells);
        for (int cell : network.cells)
        {
            const auto [x, y, z] = coordinates(*this, cell);
            for (size_t face = 0; face < circuitDirections.size(); ++face)
            {
                const auto [dx, dy, dz] = circuitDirections[face];
                const int nx = x + dx, ny = y + dy, nz = z + dz;
                if (inside(nx, ny, nz))
                {
                    BlockType neighbor = get(nx, ny, nz);
                    if (neighbor == BlockType::Button || isDirectional(neighbor))
                        network.ports.emplace_back(index(nx, ny, nz), static_cast<int>(face) ^ 1);
                }
            }
        }
    }
    if (networks.empty())
        return;

    // Infer absent width data in a scratch world so the saved tick and circuit memory survive migration.
    World scratch = *this;
    int stablePasses = 0;
    for (int pass = 0; pass < 16 && stablePasses < 2; ++pass)
    {
        updateLogic(scratch);
        bool changed = false;
        for (const LegacyNetwork &network : networks)
        {
            uint8_t width = 0;
            bool disagreement = false;
            for (const auto &[source, face] : network.ports)
            {
                uint8_t emitted = 0;
                if (tiles[source] == BlockType::Button)
                    emitted = buttonWidth[source];
                else if (auto it = scratch.portOutputs.find(source); it != scratch.portOutputs.end())
                    emitted = it->second[face].width;
                if (!emitted)
                    continue;
                if (width && width != emitted)
                {
                    disagreement = true;
                    break;
                }
                width = emitted;
            }
            if (!disagreement && width && width != scratch.powerWidth[network.cells.front()])
            {
                changed = true;
                for (int cell : network.cells)
                    scratch.powerWidth[cell] = width;
            }
        }
        stablePasses = changed ? 0 : stablePasses + 1;
    }
    for (const LegacyNetwork &network : networks)
        for (int cell : network.cells)
        {
            powerWidth[cell] = scratch.powerWidth[cell];
            power[cell] &= static_cast<uint8_t>((1u << powerWidth[cell]) - 1u);
        }
}

void updateLogic(World &world, const CellChangeCallback &onChange, const CellChangeCallback &onCableChange)
{
    const uint64_t clockTick = world.tick() + 1;
    world.setTick(clockTick);
    int total = world.totalSize();
    std::vector<uint8_t> next(total, 0);
    std::vector<uint8_t> nextWidth(total, 8);
    struct DriverContact
    {
        int wire;
        int sourcePort;
        int face;
        uint8_t value, width;
    };
    std::vector<int> wires;
    std::vector<DriverContact> contacts;
    std::vector<int> dffIndices;
    std::vector<uint8_t> dffNextClk(total, 0);

    auto idx = [&](int x, int y, int z)
    { return world.index(x, y, z); };
    auto signalAt = [&](int x, int y, int z, int sourceX, int sourceY, int sourceZ) -> World::PortSignal
    {
        if (!world.inside(sourceX, sourceY, sourceZ))
            return {0, 8};
        BlockType source = world.get(sourceX, sourceY, sourceZ);
        if (source == BlockType::Wire)
            return {world.getPower(sourceX, sourceY, sourceZ), world.getPowerWidth(sourceX, sourceY, sourceZ)};
        if (source == BlockType::Button)
            return {world.getPower(sourceX, sourceY, sourceZ), world.getButtonWidth(sourceX, sourceY, sourceZ)};
        if (isDirectional(source))
        {
            auto result = world.portOutputs.find(idx(sourceX, sourceY, sourceZ));
            const std::array<int, 3> direction{x - sourceX, y - sourceY, z - sourceZ};
            const auto face = std::find(circuitDirections.begin(), circuitDirections.end(), direction);
            if (result != world.portOutputs.end() && face != circuitDirections.end())
            {
                auto signal = result->second[face - circuitDirections.begin()];
                if (signal.width)
                    return signal;
            }
        }
        return {0, 8};
    };

    decltype(world.portOutputs) outputSignals;
    auto emit = [&](int sx, int sy, int sz, int tx, int ty, int tz, uint8_t value, uint8_t width)
    {
        const std::array<int, 3> direction{tx - sx, ty - sy, tz - sz};
        const auto it = std::find(circuitDirections.begin(), circuitDirections.end(), direction);
        if (it == circuitDirections.end())
            return;
        const int portFace = static_cast<int>(it - circuitDirections.begin());
        const bool button = world.get(sx, sy, sz) == BlockType::Button;
        width = std::clamp<uint8_t>(width, 1, 8);
        value &= static_cast<uint8_t>((1u << width) - 1u);
        if (!button)
            outputSignals[idx(sx, sy, sz)][portFace] = {value, width};

        if (!world.inside(tx, ty, tz))
            return;
        const BlockType target = world.get(tx, ty, tz);
        if (target == BlockType::Wire)
        {
            const int port = idx(sx, sy, sz) * 7 + (button ? 6 : portFace);
            contacts.push_back({idx(tx, ty, tz), port, portFace ^ 1, value, width});
        }
        else if (target == BlockType::Led && value)
        {
            next[idx(tx, ty, tz)] = 1;
        }
    };

    for (int y = 0; y < world.getHeight(); ++y)
        for (int z = 0; z < world.getDepth(); ++z)
            for (int x = 0; x < world.getWidth(); ++x)
                nextWidth[idx(x, y, z)] = world.getPowerWidth(x, y, z);

    for (int y = 0; y < world.getHeight(); ++y)
    {
        for (int z = 0; z < world.getDepth(); ++z)
        {
            for (int x = 0; x < world.getWidth(); ++x)
            {
                BlockType b = world.get(x, y, z);
                if (b == BlockType::Wire)
                {
                    wires.push_back(idx(x, y, z));
                    continue;
                }
                uint8_t out = 0;
                const uint8_t turns = world.getOrientation(x, y, z);
                auto port = [&](int dx, int dy, int dz)
                {
                    const auto [rx, rz] = rotateHorizontal(dx, dz, turns);
                    return std::array<int, 3>{x + rx, y + dy, z + rz};
                };
                auto powerAtLocal = [&](int dx, int dy, int dz)
                {
                    const auto [px, py, pz] = port(dx, dy, dz);
                    const auto signal = signalAt(x, y, z, px, py, pz);
                    const uint8_t required = world.requiredInputWidth(x, y, z, px - x, py - y, pz - z);
                    return required && required != signal.width ? uint8_t{0} : signal.value;
                };
                auto widthAtLocal = [&](int dx, int dy, int dz)
                {
                    const auto [px, py, pz] = port(dx, dy, dz);
                    return signalAt(x, y, z, px, py, pz).width;
                };
                auto emitLocal = [&](int dx, int dy, int dz, uint8_t value, uint8_t width)
                {
                    const auto [px, py, pz] = port(dx, dy, dz);
                    emit(x, y, z, px, py, pz, value, width);
                };
                auto getLocal = [&](int dx, int dy, int dz)
                {
                    const auto [px, py, pz] = port(dx, dy, dz);
                    return world.inside(px, py, pz) ? world.get(px, py, pz) : BlockType::Air;
                };
                switch (b)
                {
                case BlockType::AndGate:
                {
                    uint8_t inA = powerAtLocal(-1, 0, 0);
                    uint8_t inB = powerAtLocal(+1, 0, 0);
                    uint8_t w = static_cast<uint8_t>(std::min(widthAtLocal(-1, 0, 0), widthAtLocal(+1, 0, 0)));
                    if (w == 0)
                        w = 8;
                    uint8_t mask = w >= 8 ? 0xFFu : static_cast<uint8_t>((1u << w) -1u);
                    out = static_cast<uint8_t>((inA & mask) & (inB & mask));
                    emitLocal(0, 0, 1, out, w);
                    break;
                }
                case BlockType::OrGate:
                {
                    uint8_t inA = powerAtLocal(-1, 0, 0);
                    uint8_t inB = powerAtLocal(+1, 0, 0);
                    uint8_t w = static_cast<uint8_t>(std::min(widthAtLocal(-1, 0, 0), widthAtLocal(+1, 0, 0)));
                    if (w == 0)
                        w = 8;
                    uint8_t mask = w >= 8 ? 0xFFu : static_cast<uint8_t>((1u << w) -1u);
                    out = static_cast<uint8_t>((inA & mask) | (inB & mask));
                    emitLocal(0, 0, 1, out, w);
                    break;
                }
                case BlockType::XorGate:
                {
                    uint8_t inA = powerAtLocal(-1, 0, 0);
                    uint8_t inB = powerAtLocal(+1, 0, 0);
                    uint8_t w = static_cast<uint8_t>(std::min(widthAtLocal(-1, 0, 0), widthAtLocal(+1, 0, 0)));
                    if (w == 0)
                        w = 8;
                    uint8_t mask = w >= 8 ? 0xFFu : static_cast<uint8_t>((1u << w) -1u);
                    out = static_cast<uint8_t>((inA & mask) ^ (inB & mask));
                    emitLocal(0, 0, 1, out, w);
                    break;
                }
                case BlockType::DFlipFlop:
                {
                    uint8_t storedQ = world.getPower(x, y, z);
                    uint8_t storedW = world.getPowerWidth(x, y, z);
                    if (storedW == 0)
                        storedW = 8;
                    uint8_t storedMask = storedW >= 8 ? 0xFFu : static_cast<uint8_t>((1u << storedW) -1u);
                    storedQ &= storedMask;
                    uint8_t dIn = powerAtLocal(+1, 0, 0);        // D on +X
                    uint8_t dW = widthAtLocal(+1, 0, 0);
                    if (dW == 0)
                        dW = 8;
                    uint8_t clk = powerAtLocal(-1, 0, 0) ? 1 : 0; // CLK on -X (bool)
                    uint8_t prevClk = world.getButtonState(x, y, z) ? 1 : 0;
                    uint8_t nextQ = storedQ;
                    uint8_t nextW = storedW ? storedW : dW;
                    if (clk && !prevClk)
                    {
                        uint8_t mask = dW >= 8 ? 0xFFu : static_cast<uint8_t>((1u << dW) -1u);
                        nextQ = static_cast<uint8_t>(dIn & mask); // latch on rising edge
                        nextW = dW;
                    }

                    emitLocal(0, 0, 1, nextQ, nextW);

                    next[idx(x, y, z)] = nextQ;
                    nextWidth[idx(x, y, z)] = nextW;
                    int flat = idx(x, y, z);
                    dffNextClk[flat] = clk ? 1 : 0;
                    dffIndices.push_back(flat);
                    out = nextQ;
                    break;
                }
                case BlockType::AddGate:
                {
                    uint8_t wP = widthAtLocal(-1, 0, 0);
                    uint8_t wQ = widthAtLocal(+1, 0, 0);
                    uint8_t bitWidth = static_cast<uint8_t>(std::min<uint8_t>(std::max<uint8_t>(wP ? wP : 1, wQ ? wQ : 1), 8));
                    if (bitWidth == 0)
                        bitWidth = 1;
                    uint8_t mask = bitWidth >= 8 ? 0xFFu : static_cast<uint8_t>((1u << bitWidth) -1u);

                    uint8_t p = powerAtLocal(-1, 0, 0) & mask;   // P on -X
                    uint8_t q = powerAtLocal(+1, 0, 0) & mask;   // Q on +X
                    uint8_t cin = powerAtLocal(0, 0, -1) ? 1 : 0; // Cin on -Z (bool)
                    uint16_t res = static_cast<uint16_t>(p) + static_cast<uint16_t>(q) +
                                   static_cast<uint16_t>(cin);
                    uint8_t sum = static_cast<uint8_t>(res & mask);
                    uint8_t cout = (res >> bitWidth) ? 0xFF : 0x00;
                    emitLocal(0, 0, 1, sum, bitWidth);
                    emitLocal(0, -1, 0, cout, 1);
                    out = 0;
                    break;
                }
                case BlockType::NotGate:
                {
                    uint8_t w = widthAtLocal(+1, 0, 0);
                    if (w == 0)
                        w = 8;
                    uint8_t mask = w >= 8 ? 0xFFu : static_cast<uint8_t>((1u << w) -1u);
                    uint8_t inA = powerAtLocal(+1, 0, 0) & mask; // input on +X (right)
                    out = static_cast<uint8_t>(~inA & mask);
                    emitLocal(-1, 0, 0, out, w);
                    break;
                }
                case BlockType::Button:
                {
                    uint8_t active = world.getButtonState(x, y, z) ? 1 : 0;
                    uint8_t width = world.getButtonWidth(x, y, z);
                    if (width == 0)
                        width = 8;
                    uint8_t mask = (width >= 8) ? 0xFFu : static_cast<uint8_t>((1u << width) -1u);
                    out = active ? static_cast<uint8_t>(world.getButtonValue(x, y, z) & mask) : 0;
                    break;
                }
                case BlockType::Counter:
                {
                    // Single input on +X
                    uint8_t val = powerAtLocal(+1, 0, 0);
                    next[idx(x, y, z)] = val;
                    nextWidth[idx(x, y, z)] = widthAtLocal(+1, 0, 0);
                    out = 0;
                    break;
                }
                case BlockType::Splitter:
                {
                    uint8_t busW = widthAtLocal(0, 0, -1);
                    if (busW == 0)
                        busW = 1;
                    uint8_t busMask = busW >= 8 ? 0xFFu : static_cast<uint8_t>((1u << busW) -1u);
                    uint8_t busVal = powerAtLocal(0, 0, -1) & busMask;
                    uint8_t wParam = world.getSplitterWidth(x, y, z);
                    uint8_t order = world.getSplitterOrder(x, y, z);
                    uint8_t w1 = std::clamp<uint8_t>(wParam, 1, static_cast<uint8_t>(std::max<int>(1, busW -1)));
                    uint8_t w2 = static_cast<uint8_t>(std::max<int>(1, busW - w1));
                    uint8_t mask1 = w1 >= 8 ? 0xFFu : static_cast<uint8_t>((1u << w1) -1u);
                    uint8_t mask2 = w2 >= 8 ? 0xFFu : static_cast<uint8_t>((1u << w2) -1u);
                    uint8_t out1 = 0, out2 = 0;
                    if (order == 0)
                    {
                        out1 = busVal & mask1;                     // LSB chunk -> B1 (-X)
                        out2 = static_cast<uint8_t>((busVal >> w1) & mask2); // remaining -> B2 (+X)
                    }
                    else
                    {
                        out2 = busVal & mask2;                     // LSB chunk -> B2 (+X)
                        out1 = static_cast<uint8_t>((busVal >> w2) & mask1); // MSB chunk -> B1 (-X)
                    }
                    emitLocal(-1, 0, 0, out1, w1); // B1 on -X
                    emitLocal(+1, 0, 0, out2, w2); // B2 on +X
                    out = 0;
                    break;
                }
                case BlockType::Merger:
                {
                    uint8_t wParam = world.getSplitterWidth(x, y, z);
                    uint8_t order = world.getSplitterOrder(x, y, z);
                    uint8_t inW1 = widthAtLocal(-1, 0, 0);
                    uint8_t inW2 = widthAtLocal(+1, 0, 0);
                    if (inW1 == 0)
                        inW1 = 8;
                    if (inW2 == 0)
                        inW2 = 8;
                    uint8_t w1 = std::clamp<uint8_t>(wParam, 1, 7);
                    uint8_t w2 = static_cast<uint8_t>(std::max<int>(1, std::min<int>(8 - w1, inW2)));
                    uint8_t mask1 = w1 >= 8 ? 0xFFu : static_cast<uint8_t>((1u << w1) -1u);
                    uint8_t mask2 = w2 >= 8 ? 0xFFu : static_cast<uint8_t>((1u << w2) -1u);
                    uint8_t in1 = powerAtLocal(-1, 0, 0) & mask1;
                    uint8_t in2 = powerAtLocal(+1, 0, 0) & mask2;
                    uint8_t busW = static_cast<uint8_t>(std::min<int>(8, w1 + w2));
                    uint8_t busVal = 0;
                    if (order == 0)
                        busVal = static_cast<uint8_t>(in1 | static_cast<uint8_t>(in2 << w1)); // B1 in LSB
                    else
                        busVal = static_cast<uint8_t>((in1 << w2) | in2); // B1 in MSB
                    emitLocal(0, 0, +1, busVal, busW); // BUS out on +Z
                    out = 0;
                    break;
                }
                case BlockType::Decoder:
                {
                    uint8_t selW = widthAtLocal(-1, 0, 0);
                    if (selW == 0)
                        selW = 8;
                    uint8_t effectiveSelW = std::max<uint8_t>(1, std::min<uint8_t>(selW, 3)); // clamp to 1-3 bits (up to 8 outs)
                    uint8_t selMask = effectiveSelW >= 8 ? 0xFFu : static_cast<uint8_t>((1u << effectiveSelW) -1u);
                    uint8_t selVal = powerAtLocal(-1, 0, 0) & selMask;
                    bool enable = (powerAtLocal(+1, 0, 0) & 0x1u) != 0;
                    uint8_t bit = static_cast<uint8_t>(selVal & 0x7u);
                    uint8_t outVal = enable ? static_cast<uint8_t>(1u << bit) : 0u;
                    uint8_t outW = static_cast<uint8_t>(1u << effectiveSelW);
                    emitLocal(0, 0, +1, outVal, outW);
                    out = 0;
                    break;
                }
                case BlockType::Multiplexer:
                {
                    uint8_t selW = widthAtLocal(-1, 0, 0);
                    if (selW == 0)
                        selW = 8;
                    uint8_t effectiveSelW = std::max<uint8_t>(1, std::min<uint8_t>(selW, 2)); // 2 bits max
                    uint8_t selMask = static_cast<uint8_t>((1u << effectiveSelW) -1u);
                    uint8_t selVal = powerAtLocal(-1, 0, 0) & selMask;

                    auto inputVal = [&](int dx, int dy, int dz, uint8_t &wOut) -> uint8_t
                    {
                        wOut = widthAtLocal(dx, dy, dz);
                        if (wOut == 0)
                            wOut = 8;
                        uint8_t mask = wOut >= 8 ? 0xFFu : static_cast<uint8_t>((1u << wOut) -1u);
                        return static_cast<uint8_t>(powerAtLocal(dx, dy, dz) & mask);
                    };

                    uint8_t widths[4] = {0, 0, 0, 0};
                    uint8_t values[4] = {0, 0, 0, 0};
                    // Inputs: 0=-Z, 1=+Z, 2=-Y, 3=+Y
                    values[0] = inputVal(0, 0, -1, widths[0]);
                    values[1] = inputVal(0, 0, 1, widths[1]);
                    values[2] = inputVal(0, -1, 0, widths[2]);
                    values[3] = inputVal(0, 1, 0, widths[3]);

                    uint8_t idxSel = static_cast<uint8_t>(selVal & 0x3u);
                    uint8_t outVal = values[idxSel];
                    uint8_t outWidth = widths[idxSel];
                    emitLocal(1, 0, 0, outVal, outWidth);
                    out = 0;
                    break;
                }
                case BlockType::Clock:
                {
                    uint8_t freq = world.getClockFreq(x, y, z);
                    if (freq == 0)
                        freq = 1;
                    uint16_t halfPeriod = static_cast<uint16_t>(256 - freq);
                    if (halfPeriod == 0)
                        halfPeriod = 1;
                    uint16_t period = static_cast<uint16_t>(halfPeriod * 2);
                    bool high = (clockTick % period) < halfPeriod;
                    emitLocal(0, 0, 1, high ? 1u : 0u, 1u);
                    out = 0;
                    break;
                }
                case BlockType::Comparator:
                {
                    uint8_t wA = widthAtLocal(-1, 0, 0);
                    uint8_t wB = widthAtLocal(+1, 0, 0);
                    BlockType bLeft = getLocal(-1, 0, 0);
                    BlockType bRight = getLocal(1, 0, 0);
                    bool leftConnected = (bLeft == BlockType::Wire || bLeft == BlockType::Button || bLeft == BlockType::Led ||
                                          bLeft == BlockType::AndGate || bLeft == BlockType::OrGate ||
                                          bLeft == BlockType::XorGate || bLeft == BlockType::NotGate ||
                                          bLeft == BlockType::DFlipFlop || bLeft == BlockType::AddGate ||
                                          bLeft == BlockType::Counter || bLeft == BlockType::Splitter ||
                                          bLeft == BlockType::Merger || bLeft == BlockType::Decoder ||
                                          bLeft == BlockType::Multiplexer || bLeft == BlockType::Comparator ||
                                          bLeft == BlockType::Clock);
                    bool rightConnected =
                        (bRight == BlockType::Wire || bRight == BlockType::Button || bRight == BlockType::Led ||
                         bRight == BlockType::AndGate || bRight == BlockType::OrGate || bRight == BlockType::XorGate ||
                         bRight == BlockType::NotGate || bRight == BlockType::DFlipFlop || bRight == BlockType::AddGate ||
                         bRight == BlockType::Counter || bRight == BlockType::Splitter || bRight == BlockType::Merger ||
                         bRight == BlockType::Decoder || bRight == BlockType::Multiplexer || bRight == BlockType::Comparator ||
                         bRight == BlockType::Clock);
                    if (!leftConnected && !rightConnected)
                    {
                        emitLocal(0, 0, -1, 0, 1);
                        emitLocal(0, 0, 1, 0, 1);
                        emitLocal(0, -1, 0, 0, 1);
                        break;
                    }
                    // Treat missing widths as 1-bit to avoid degenerate mask when only one side is connected
                    if (wA == 0)
                        wA = 1;
                    if (wB == 0)
                        wB = 1;
                    uint8_t w = static_cast<uint8_t>(std::max<uint8_t>(1, std::min<uint8_t>(std::min(wA, wB), 8)));
                    uint16_t mask16 = w >= 8 ? 0xFFu : static_cast<uint16_t>((1u << w) -1u);
                    // Swap A/B semantics: left face is B, right face is A
                    uint8_t bVal = static_cast<uint8_t>(powerAtLocal(-1, 0, 0) & mask16);
                    uint8_t a = static_cast<uint8_t>(powerAtLocal(+1, 0, 0) & mask16);
                    emitLocal(0, 0, -1, a > bVal ? 1u : 0u, 1);
                    emitLocal(0, 0, 1, a == bVal ? 1u : 0u, 1);
                    emitLocal(0, -1, 0, a < bVal ? 1u : 0u, 1);
                    out = 0;
                    break;
                }
                default:
                    out = 0;
                    break;
                }
                if (b == BlockType::Button)
                {
                    const int flat = idx(x, y, z);
                    next[flat] = out;
                    nextWidth[flat] = world.getButtonWidth(x, y, z);
                    for (const auto &[dx, dy, dz] : circuitDirections)
                        emit(x, y, z, x + dx, y + dy, z + dz, out, nextWidth[flat]);
                }
            }
        }
    }

    std::vector<int> labels(total, -1);
    struct Network
    {
        int sourcePort = -1;
        uint8_t value = 0;
        uint8_t incompatibleWidth = 0;
        bool multipleSources = false;
    };
    std::vector<Network> networks;
    std::vector<int> cells;
    for (int flat : wires)
    {
        if (labels[flat] != -1)
            continue;
        collectCableNetwork(world, flat, static_cast<int>(networks.size()), labels, cells);
        networks.emplace_back();
    }

    std::vector<CableFault> faults(total);
    for (const DriverContact &contact : contacts)
    {
        Network &network = networks[labels[contact.wire]];
        if (network.sourcePort < 0)
            network.sourcePort = contact.sourcePort;
        else if (network.sourcePort != contact.sourcePort)
            network.multipleSources = true;

        if (contact.width != nextWidth[contact.wire])
            faults[contact.wire].incompatibleWidths[contact.face] = contact.width;
        else
            network.value = contact.value;
    }
    for (const DriverContact &contact : contacts)
        if (networks[labels[contact.wire]].multipleSources)
            faults[contact.wire].conflictingSources |= static_cast<uint8_t>(1u << contact.face);

    for (int flat : wires)
    {
        Network &network = networks[labels[flat]];
        next[flat] = network.multipleSources ? 0 : network.value;
        CableFault &fault = faults[flat];
        fault.multipleSources = network.multipleSources;
        const auto [x, y, z] = coordinates(world, flat);
        for (size_t face = 0; face < circuitDirections.size(); ++face)
        {
            const auto [dx, dy, dz] = circuitDirections[face];
            const int tx = x + dx, ty = y + dy, tz = z + dz;
            if (!world.inside(tx, ty, tz))
                continue;
            const uint8_t otherWidth = world.get(tx, ty, tz) == BlockType::Wire ? world.getPowerWidth(tx, ty, tz) :
                                       world.requiredInputWidth(tx, ty, tz, -dx, -dy, -dz);
            if (otherWidth && otherWidth != nextWidth[flat])
                fault.incompatibleWidths[face] = otherWidth;
        }
        for (uint8_t incompatible : fault.incompatibleWidths)
            if (incompatible && (!network.incompatibleWidth || incompatible < network.incompatibleWidth))
                network.incompatibleWidth = incompatible;
    }

    for (int flat : wires)
    {
        CableFault &fault = faults[flat];
        fault.networkMismatch = networks[labels[flat]].incompatibleWidth;
        if (!(world.cableFaults[flat] == fault))
        {
            world.cableFaults[flat] = fault;
            if (onCableChange)
            {
                const auto [x, y, z] = coordinates(world, flat);
                onCableChange(x, y, z);
            }
        }
    }

    for (int y = 0; y < world.getHeight(); ++y)
    {
        for (int z = 0; z < world.getDepth(); ++z)
        {
            for (int x = 0; x < world.getWidth(); ++x)
            {
                if (world.get(x, y, z) != BlockType::Led)
                    continue;
                for (const auto &[dx, dy, dz] : circuitDirections)
                {
                    int nx = x + dx, ny = y + dy, nz = z + dz;
                    if (world.inside(nx, ny, nz) && world.get(nx, ny, nz) == BlockType::Wire && next[idx(nx, ny, nz)])
                        next[idx(x, y, z)] = 1;
                }
            }
        }
    }

    for (int flat : dffIndices)
    {
        int x = flat % world.getWidth();
        int y = (flat / world.getWidth()) / world.getDepth();
        int z = (flat / world.getWidth()) % world.getDepth();
        world.setButtonState(x, y, z, dffNextClk[flat]);
    }

    for (int y = 0; y < world.getHeight(); ++y)
    {
        for (int z = 0; z < world.getDepth(); ++z)
        {
            for (int x = 0; x < world.getWidth(); ++x)
            {
                int i = idx(x, y, z);
                if (onChange && world.getPower(x, y, z) != next[i])
                    onChange(x, y, z);

            }
        }
    }
    world.portOutputs = std::move(outputSignals);
    world.overwritePower(next, nextWidth);
}
