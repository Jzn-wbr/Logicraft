#include "snapshot.hpp"
#include "world.hpp"
#include <sstream>
#include <iostream>

int main(int argc, char **argv)
{
    World world(2, 1, 1);
    world.set(0, 0, 0, BlockType::Button);
    world.setButtonWidth(0, 0, 0, 5);
    world.setButtonValue(0, 0, 0, 3);
    world.set(1, 0, 0, BlockType::Wire);
    world.setPowerWidth(1, 0, 0, 5);
    world.setTick(1234);
    std::stringstream bytes;
    uint32_t seed = 0;
    if (!writeSnapshot(bytes, world, 17))
        return 1;
    World restored(2, 1, 1);
    if (!readSnapshot(bytes, restored, seed) || seed != 17 || restored.tick() != 1234 ||
        restored.getButtonWidth(0, 0, 0) != 5 || restored.getButtonValue(0, 0, 0) != 3 ||
        restored.getPowerWidth(1, 0, 0) != 5)
        return 2;

    std::stringstream truncated(bytes.str().substr(0, bytes.str().size() - 1));
    seed = 99;
    restored.set(0, 0, 0, BlockType::Glass);
    if (readSnapshot(truncated, restored, seed) || seed != 99 || restored.get(0, 0, 0) != BlockType::Glass)
        return 3;

    for (unsigned char version : {8, 9})
    {
        // Handcrafted legacy button, five bits carrying the value three.
        std::string fixture("BULLDOG\0", 8);
        for (unsigned char n : {version, (unsigned char)1, (unsigned char)1, (unsigned char)1, (unsigned char)0})
        {
            fixture.push_back(n);
            fixture.append(3, '\0');
        }
        fixture.append("\x0f\x03\x01\x03\x05", 5);
        if (version == 9)
            fixture.append("\x01\x00", 2);
        fixture.append(4, '\0');
        std::istringstream in(fixture);
        World old(1, 1, 1);
        if (!readSnapshot(in, old, seed) || old.getButtonWidth(0, 0, 0) != 5)
            return 4;
    }

    World legacy(96, 48, 96);
    for (int i = 1; i < argc; ++i)
        if (!loadWorldFromFile(legacy, argv[i], seed))
            return 5;

    // v10 omitted the width of wires. Recover it from their connected driver.
    std::string currentBytes = bytes.str();
    std::string oldBytes = currentBytes.substr(0, 28);
    oldBytes[8] = 10;
    for (int cell = 0; cell < 2; ++cell)
        oldBytes.append(currentBytes, 36 + 10 * cell, 8);
    oldBytes.append(currentBytes, 56, std::string::npos);
    std::istringstream oldWithWire(oldBytes);
    World oldCable(2, 1, 1);
    if (!readSnapshot(oldWithWire, oldCable, seed) || oldCable.tick() != 0 || oldCable.getPowerWidth(1, 0, 0) != 5)
        return 18;

    for (uint8_t turns = 0; turns < 4; ++turns)
    {
        World circuit(5, 1, 5);
        circuit.set(2, 0, 2, BlockType::NotGate);
        circuit.setOrientation(2, 0, 2, turns);
        auto [dx, dz] = rotateHorizontal(1, 0, turns);
        circuit.set(2 + dx, 0, 2 + dz, BlockType::Wire);
        circuit.setPower(2 + dx, 0, 2 + dz, 1);
        circuit.setPowerWidth(2 + dx, 0, 2 + dz, 3);
        circuit.set(2 - dx, 0, 2 - dz, BlockType::Wire);
        circuit.setPowerWidth(2 - dx, 0, 2 - dz, 3);

        std::stringstream encoded;
        World decoded(5, 1, 5);
        if (!writeSnapshot(encoded, circuit, 42) || !readSnapshot(encoded, decoded, seed) ||
            decoded.getOrientation(2, 0, 2) != turns ||
            static_cast<unsigned char>(encoded.str()[8]) != 13)
            return 6;
        // Version 12 used the same cell bytes. Its last signal widths become fixed cable widths.
        std::string legacyBytes = encoded.str();
        legacyBytes[8] = 12;
        std::istringstream legacyV12(legacyBytes);
        if (!readSnapshot(legacyV12, decoded, seed) || decoded.getPowerWidth(2 - dx, 0, 2 - dz) != 3)
            return 12;
        updateLogic(decoded);
        if (decoded.getPower(2 - dx, 0, 2 - dz) != 6 || decoded.getPowerWidth(2 - dx, 0, 2 - dz) != 3)
            return 7;

        if (turns)
        {
            std::string invalid = encoded.str();
            invalid[36 + 12 * 10 + 9] = 4; // orientation of the center cell
            std::istringstream corrupted(invalid);
            if (readSnapshot(corrupted, decoded, seed) || decoded.getOrientation(2, 0, 2) != turns)
                return 8;
        }
    }

    // A driver changing width never resizes the installed cable, even when driving zero.
    World bus(5, 1, 3);
    bus.set(0, 0, 1, BlockType::Button);
    for (int x = 1; x < 5; ++x)
        bus.set(x, 0, 1, BlockType::Wire);
    bus.setButtonWidth(0, 0, 1, 8);
    int cableChanges = 0;
    updateLogic(bus, {}, [&](int, int, int) { ++cableChanges; });
    if (bus.getCableFault(1, 0, 1).incompatibleWidths[0] != 8 || cableChanges != 4 ||
        bus.getCableFault(4, 0, 1).networkMismatch != 8 || !bus.getCableFault(4, 0, 1).hasError() ||
        bus.getPowerWidth(4, 0, 1) != 1 || bus.getPower(4, 0, 1) != 0)
        return 9;
    bus.toggleButton(0, 0, 1);
    updateLogic(bus);
    if (bus.getPower(4, 0, 1) != 0 || bus.getPowerWidth(4, 0, 1) != 1)
        return 20;

    // The disconnected 8-bit segment stays isolated from a valid live 1-bit segment.
    bus.setPowerWidth(3, 0, 1, 8);
    bus.setPowerWidth(4, 0, 1, 8);
    bus.setButtonWidth(0, 0, 1, 1);
    bus.setButtonValue(0, 0, 1, 1);
    bus.setButtonState(0, 0, 1, 1);
    updateLogic(bus);
    if (bus.getPower(2, 0, 1) != 1 || bus.getPower(3, 0, 1) != 0 ||
        bus.getCableFault(2, 0, 1).incompatibleWidths[1] != 8 ||
        bus.getCableFault(3, 0, 1).incompatibleWidths[0] != 1 ||
        bus.getCableFault(1, 0, 1).networkMismatch != 8 || bus.getCableFault(4, 0, 1).networkMismatch != 1)
        return 10;

    // A source is counted by output, including when it is off.
    bus.set(2, 0, 0, BlockType::Button);
    updateLogic(bus);
    if (!bus.getCableFault(1, 0, 1).multipleSources || bus.getPower(2, 0, 1) != 0 ||
        bus.getCableFault(1, 0, 1).conflictingSources != 1 ||
        bus.getCableFault(2, 0, 1).conflictingSources != (1u << 4))
        return 11;
    bus.setButtonWidth(2, 0, 0, 4);
    updateLogic(bus);
    if (bus.getPowerWidth(2, 0, 1) != 1 || !bus.getCableFault(2, 0, 1).multipleSources ||
        bus.getCableFault(2, 0, 1).incompatibleWidths[4] != 4)
        return 13;
    bus.set(2, 0, 0, BlockType::Air);
    updateLogic(bus);
    if (bus.getCableFault(1, 0, 1).multipleSources || bus.getPower(2, 0, 1) != 1)
        return 14;
    bus.setPowerWidth(3, 0, 1, 1);
    bus.setPowerWidth(4, 0, 1, 1);
    updateLogic(bus);
    if (bus.getCableFault(1, 0, 1).hasError() || bus.getCableFault(4, 0, 1).hasError() ||
        bus.getPower(4, 0, 1) != 1)
        return 21;

    // Two contacts from the same button are a single source.
    World loop(2, 1, 2);
    loop.set(0, 0, 0, BlockType::Button);
    loop.toggleButton(0, 0, 0);
    loop.set(1, 0, 0, BlockType::Wire);
    loop.set(0, 0, 1, BlockType::Wire);
    loop.set(1, 0, 1, BlockType::Wire);
    updateLogic(loop);
    if (loop.getCableFault(1, 0, 1).multipleSources || loop.getPower(1, 0, 1) != 1 ||
        loop.cableNetwork(0, 0, 1).size() != 3)
        return 15;

    World conversion(7, 1, 6);
    conversion.set(1, 0, 2, BlockType::Button);
    conversion.toggleButton(1, 0, 2);
    conversion.set(2, 0, 2, BlockType::Wire);
    conversion.set(3, 0, 2, BlockType::Merger);
    conversion.set(5, 0, 2, BlockType::Button);
    conversion.setButtonWidth(5, 0, 2, 7);
    conversion.set(4, 0, 2, BlockType::Wire);
    conversion.setPowerWidth(4, 0, 2, 7);
    conversion.set(3, 0, 3, BlockType::Wire);
    conversion.setPowerWidth(3, 0, 3, 8);
    conversion.set(3, 0, 4, BlockType::Splitter);
    conversion.set(2, 0, 4, BlockType::Wire);
    conversion.set(4, 0, 4, BlockType::Wire);
    conversion.setPowerWidth(4, 0, 4, 7);
    for (int tick = 0; tick < 3; ++tick)
        updateLogic(conversion);
    if (conversion.getPower(3, 0, 3) != 1 || conversion.getPowerWidth(3, 0, 3) != 8 ||
        conversion.getPower(2, 0, 4) != 1 || conversion.getPowerWidth(2, 0, 4) != 1 ||
        conversion.getPower(4, 0, 4) != 0 || conversion.getPowerWidth(4, 0, 4) != 7)
        return 16;
    if (conversion.suggestedCableWidth({3, 0, 2, 0, 0, 1, true}) != 8)
        return 19;

    // A map saved just before the adapter was removed still opens with its other cells intact.
    currentBytes[36] = retiredAdapterId;
    currentBytes[36 + 9] = 3;
    std::istringstream withRetiredBlock(currentBytes);
    World reloaded(2, 1, 1);
    if (!readSnapshot(withRetiredBlock, reloaded, seed) || seed != 17 ||
        reloaded.get(0, 0, 0) != BlockType::Air || reloaded.get(1, 0, 0) != BlockType::Wire ||
        reloaded.getPowerWidth(1, 0, 0) != 5)
        return 17;
    return 0;
}
