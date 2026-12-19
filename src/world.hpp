#pragma once

#include "world_types.hpp"

#include <functional>
#include <map>
#include <unordered_map>
#include <vector>

extern const std::map<BlockType, BlockInfo> BLOCKS;
extern const std::vector<BlockType> HOTBAR;
extern const std::vector<BlockType> INVENTORY_ALLOWED;

bool isSolid(BlockType b);
bool isTransparent(BlockType b);
bool occludesFaces(BlockType b);

struct CableFault
{
    std::array<uint8_t, 6> incompatibleWidths{};
    uint8_t conflictingSources = 0;
    uint8_t networkMismatch = 0;
    bool multipleSources = false;

    bool hasError() const { return networkMismatch || multipleSources; }

    bool operator==(const CableFault &other) const
    {
        return incompatibleWidths == other.incompatibleWidths &&
               conflictingSources == other.conflictingSources && networkMismatch == other.networkMismatch &&
               multipleSources == other.multipleSources;
    }
};

using CellChangeCallback = std::function<void(int, int, int)>;

class World
{
public:
    uint64_t tick() const { return simulationTick; }
    void setTick(uint64_t value) { simulationTick = value; }
    World(int w, int h, int d);

    BlockType get(int x, int y, int z) const;
    void set(int x, int y, int z, BlockType b);
    uint8_t getOrientation(int x, int y, int z) const;
    void setOrientation(int x, int y, int z, uint8_t turns);
    bool hasRotatedBlocks() const;
    uint8_t getPower(int x, int y, int z) const;
    uint8_t getPowerWidth(int x, int y, int z) const;
    const CableFault &getCableFault(int x, int y, int z) const;
    std::vector<std::array<int, 3>> cableNetwork(int x, int y, int z) const;
    uint8_t requiredInputWidth(int x, int y, int z, int dx, int dy, int dz) const;
    uint8_t suggestedCableWidth(const HitInfo &face) const;
    void inferLegacyCableWidths();
    void setPower(int x, int y, int z, uint8_t v);
    void setPowerWidth(int x, int y, int z, uint8_t w);
    uint8_t getButtonState(int x, int y, int z) const;
    void setButtonState(int x, int y, int z, uint8_t v);
    uint8_t getButtonValue(int x, int y, int z) const;
    void setButtonValue(int x, int y, int z, uint8_t v);
    uint8_t getButtonWidth(int x, int y, int z) const;
    void setButtonWidth(int x, int y, int z, uint8_t bits);
    uint8_t getSplitterWidth(int x, int y, int z) const;
    void setSplitterWidth(int x, int y, int z, uint8_t bits);
    uint8_t getSplitterOrder(int x, int y, int z) const;
    void setSplitterOrder(int x, int y, int z, uint8_t order);
    uint8_t getClockFreq(int x, int y, int z) const;
    void setClockFreq(int x, int y, int z, uint8_t freq);
    void toggleButton(int x, int y, int z);
    int index(int x, int y, int z) const;
    int totalSize() const;
    void overwritePower(const std::vector<uint8_t> &next, const std::vector<uint8_t> &nextWidth);
    int getWidth() const;
    int getHeight() const;
    int getDepth() const;
    void generate(unsigned seed);
    bool inside(int x, int y, int z) const;
    int surfaceY(int x, int z) const;

    const std::string &getSignText(int x, int y, int z) const;
    void setSignText(int x, int y, int z, const std::string &text);

private:
    friend void updateLogic(World &, const CellChangeCallback &, const CellChangeCallback &);
    struct PortSignal { uint8_t value = 0, width = 0; };
    uint64_t simulationTick = 0;
    int width;
    int height;
    int depth;
    std::vector<BlockType> tiles;
    std::vector<uint8_t> orientation;
    std::vector<uint8_t> power;
    std::vector<uint8_t> powerWidth;
    std::vector<CableFault> cableFaults;
    std::unordered_map<int, std::array<PortSignal, 6>> portOutputs;
    std::vector<uint8_t> buttonState;
    std::vector<uint8_t> buttonValue;
    std::vector<uint8_t> buttonWidth;
    std::vector<uint8_t> splitterWidth;
    std::vector<uint8_t> splitterOrder;
    std::vector<uint8_t> clockFreq;
    std::vector<std::string> signText;
};

HitInfo raycast(const World &world, float ox, float oy, float oz, float dx, float dy, float dz, float maxDist);

bool collidesAt(const World &world, float px, float py, float pz, float playerHeight);
bool blockIntersectsPlayer(const Player &player, int bx, int by, int bz, float playerHeight);

void updateLogic(World &world, const CellChangeCallback &onChange = {}, const CellChangeCallback &onCableChange = {});
