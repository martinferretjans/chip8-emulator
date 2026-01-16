//
// Created by martin on 8/23/24.
//

#ifndef CHIP8_H
#define CHIP8_H

#include <cstdint>

class Chip8 {
private:
    uint8_t V[16]{};            //V registers
    uint8_t memory[4096]{};
    uint16_t I{};               //Index register
    uint16_t pc{};              //Program counter
    uint16_t opcode{};          //Current opcode
    uint16_t stack[16]{};
    uint8_t sp{};               //Stack pointer
    uint8_t delayTimer{};
    uint8_t soundTimer{};


public:
    void init();
    uint8_t keypad[16]{};
    uint32_t video[64 * 32]{};
    bool drawFlag;

    Chip8();
    ~Chip8();

    void cycle();
    void loadRom(const char* filename);
};



#endif //CHIP8_H
