//
// Created by martin on 8/24/24.
//

#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <random>
#include <ctime>

#include "Chip8.h"

#include <cstring>
#include <fstream>

unsigned char chip8_fontset[80] = {
    0xF0, 0x90, 0x90, 0x90, 0xF0, //0
    0x20, 0x60, 0x20, 0x20, 0x70, //1
    0xF0, 0x10, 0xF0, 0x80, 0xF0, //2
    0xF0, 0x10, 0xF0, 0x10, 0xF0, //3
    0x90, 0x90, 0xF0, 0x10, 0x10, //4
    0xF0, 0x80, 0xF0, 0x10, 0xF0, //5
    0xF0, 0x80, 0xF0, 0x90, 0xF0, //6
    0xF0, 0x10, 0x20, 0x40, 0x40, //7
    0xF0, 0x90, 0xF0, 0x90, 0xF0, //8
    0xF0, 0x90, 0xF0, 0x10, 0xF0, //9
    0xF0, 0x90, 0xF0, 0x90, 0x90, //A
    0xE0, 0x90, 0xE0, 0x90, 0xE0, //B
    0xF0, 0x80, 0x80, 0x80, 0xF0, //C
    0xE0, 0x90, 0x90, 0x90, 0xE0, //D
    0xF0, 0x80, 0xF0, 0x80, 0xF0, //E
    0xF0, 0x80, 0xF0, 0x80, 0x80  //F
};

Chip8::Chip8() {};

Chip8::~Chip8() {};

void Chip8::init() {
    pc = 0x200;
    opcode = 0;
    I = 0;
    sp = 0;
    drawFlag = false;

    for(int i = 0; i < 2048; ++i) {
        video[i] = 0;
    }

    for(int i = 0; i < 16; ++i) {
        stack[i] = 0;
        keypad[i] = 0;
        V[i] = 0;
    }

    for(int i = 0; i < 4096; ++i) {
        memory[i] = 0;
    }

    for(int i = 0; i < 80; ++i) {
        memory[0x50 + i] = chip8_fontset[i];       //Desde 0x50 a 0x0A0 se almacena la fuente.
    }

    delayTimer = 0;
    soundTimer = 0;

    srand(time(nullptr));
 }

void Chip8::loadRom(const char *filename) {
    init();
    std::ifstream file(filename, std::ios::binary | std::ios::ate); //Crea un objeto ifstream, abre filename en binario y se mueve al final del archivo
    if(file.is_open()) {
        std::streampos size = file.tellg();       //Devuelve la posicion actual del puntero (tamaño del archivo)
        char* buffer = new char[size];            //Array dinamico en memoria de tamaño del archivo

        file.seekg(0, std::ios::beg);       //Mueve el puntero al principio del archivo
        file.read(buffer, size);                //Lee el contenido del archivo y lo almacena en buffer
        file.close();                             //Cierra el archivo

        for(long i = 0; i < size; ++i) {
            memory[0x200 + i] = buffer[i];        //Carga el buffer en memoria
        }

        delete[] buffer;
    }
}

void Chip8::cycle() {
    opcode = (memory[pc] << 8u | memory[pc+1]); //El codigo de operacion es de 16 bits, guarda en su parte alta la primera parte de la
                                                //instruccion, y luego en su parte baja el resto. (1 instruccion a traves de 2 bytes, o sea
                                                //dos posiciones del arreglo). | = OR, <<8u mueve 8 bits hacia la izq.

    pc +=2;                                     //Incrementamos el program counter
    uint8_t x;
    uint8_t y;
    uint8_t byte;


    switch(opcode & 0xF000) {                   //Leemos el primer byte de la instruccion para poder filtrarla.

        case 0x0000:
            switch(opcode & 0x000F) {

                //CLS (Clear screen)
                case 0x0000:
                    //for(int i = 0; i < 2048; ++i) {
                    //    video[i] = 0;
                    //}
                    memset(video, 0, sizeof(video));
                    drawFlag = true;
                    break;

                //RET (Return from subroutine)
                case 0x000E:
                    --sp;
                    pc = stack[sp];
                    break;
            }
            break;

        //JP (Jumps to addr 1nnn = Program count turns into nnn)
        case 0x1000:
            pc = opcode & 0x0FFF;
            break;

        //CALL (Calls to subroutine at nnn, aumenta el sp, se pone el pc en tope del stack, el pc luego se setea en nnn)
        case 0x2000:
            stack[sp] = pc;
            ++sp;
            pc = opcode & 0x0FFF;
            break;

        //3xkk: SE Vx, byte (Skips to next instruction if V[x] = kk)
        case 0x3000:
            x = (opcode & 0x0F00) >> 8;
            byte = opcode & 0x00FF;
            if(V[x] == byte) {
                pc+=2;
            }
            break;

        //4xkk: Same as above but !=
        case 0x4000:
            x = (opcode & 0x0F00) >> 8;
            byte = opcode & 0x00FF;
            if(V[x] != byte) {
                pc+=2;
            }
            break;

        //5xy0: SE Vx, Vy (Skips to next instruction if V[x] = V[y])
        case 0x5000:
            x = (opcode & 0x0F00) >> 8;
            y = (opcode & 0x00F0) >> 4;
            if(V[x] == V[y]) {
                pc+=2;
            }
            break;

        //6xkk: LD Vx, byte (Puts kk value into V[x])
        case 0x6000:
            x = (opcode & 0x0F00) >> 8;
            byte = (opcode & 0x00FF);
            V[x] = byte;
            break;

        //7xkk: ADD Vx, byte (Set V[x] = V[x] + kk)
        case 0x7000:
            x = (opcode & 0x0F00) >> 8;
            byte = (opcode & 0x00FF);
            V[x] = V[x] + byte;
            break;

        case 0x8000:
            x = (opcode & 0x0F00) >> 8;
            y = (opcode & 0x00F0) >> 4;
            switch(opcode & 0x000F) {

                //8xy0: LD Vx, Vy (Set V[x] = V[y])
                case 0x0000:
                    //x = (opcode & 0x0F00) >> 8;
                    //y = (opcode & 0x00F0) >> 4;
                    V[x] = V[y];
                    break;

                //8xy1: OR Vx, Vy (Set V[x] = V[x] OR V[y])
                case 0x0001:
                    V[x] |= V[y];
                    break;

                //8xy2: AND Vx, Vy (Set V[x] = V[x] AND V[y])
                case 0x0002:
                    V[x] &= V[y];
                    break;

                //8xy3: XOR Vx, Vy (Set V[x] = V[x] XOR V[y])
                case 0x0003:
                    V[x] ^= V[y];
                    break;

                //8xy4: ADD Vx, Vy, VF = 0, 1.(If V[x] + V[y] > 255, set V[F] to 1, otherwise to 0.)
                case 0x0004:
                    //Estaba el sum, lo cambie por el +=;
                    V[x] += V[y];
                    if(V[x] > 0x00FF) {
                        V[0xF] = 1;
                    } else {
                        V[0xF] = 0;
                    }
                    V[x] &= 0xFF;
                    break;

                //8xy5: SUB Vx, Vy (If V[x] > V[y], set V[F] to 1, otherwise to 0. Then V[x] -= V[y])
                case 0x0005:
                    if(V[x] > V[y]) {
                        V[0xF] = 1;
                    } else {
                        V[0xF] = 0;
                    }
                    V[x] -= V[y];
                    break;

                //8xy6: SHR Vx {, Vy} (Set Vx = Vx SHR 1. If the least significant bit of Vx is 1, V[F] = 1, otherwise 0. Then Vx >> 1.)
                case 0x0006:
                    V[0xF] = V[x] & 0x1;
                    V[x] >>= 1;
                    break;

                //8xy7: SUBN Vx, Vy (If Vy > Vx, set V[F] to 1, otherwise 0. Then V[x] = V[y] - V[x].)
                case 0x0007:
                    if(V[y] > V[x]) {
                        V[0xF] = 1;
                    } else {
                        V[0xF] = 0;
                    }
                    V[x] = V[y] - V[x];
                    break;

                //8xyE: SHL Vx {, Vy} (If the most significant (leftmost) bit of Vx is 1, then V[F] = 1, otherwise 0. Then Vx << 1)
                case 0x000E:
                    V[0xF] = V[x] >> 7;
                    V[x] <<= 1;
                    break;
            }
            break;

        //9xy0: SNE Vx, Vy (Skip next instruction if Vx != Vy)
        case 0x9000:
            x = (opcode & 0x0F00) >> 8;
            y = (opcode & 0x00F0) >> 4;
            if(V[x] != V[y]) {
                pc += 2;
            }
            break;

        //Annn: LD I, addr (Set I to nnn)
        case 0xA000:
            I = (opcode & 0x0FFF);
            break;

        //Bnnn: JP V0, addr (Jump (set Program Counter) to nnn + V0)
        case 0xB000:
            pc = (opcode & 0x0FFF) + V[0];
            break;

        //Cxkk: RND Vx, byte (Set Vx = random AND kk)
        case 0xC000:
            x = (opcode & 0x0F00) >> 8;
            V[x] = rand() % (0xFF + 1) & (opcode & 0x00FF);
            break;

        //Dxyn: DRW Vx, Vy, nibble (Display n-byte sprite starting at memory location I at (V[x], V[y]), set V[F] = Collision)
        case 0xD000: {
            x = (opcode & 0x0F00) >> 8;
            y = (opcode & 0x00F0) >> 4;
            uint8_t nibble = (opcode & 0x000F);
            uint8_t pixel;
            V[0xF] = 0;
            for(int spr_y = 0; spr_y < nibble; spr_y++) {
                pixel = memory[I + spr_y];
                for(int spr_x = 0; spr_x < nibble; spr_x++) {
                    if(pixel & (0x80 >> spr_y) != 0) {
                        if(video[(x + spr_x + (y + spr_y) * 64)] == 1) {
                            V[0xF] = 1;
                        }
                        video[(x + spr_x + (y + spr_y) * 64)] ^= 1;
                    }
                }
            }
            drawFlag = true;
            }
            break;


        case 0xE000:
            x = (opcode & 0x0F00) >> 8;

            switch(opcode & 0x00FF) {

                //Ex9E: SKP Vx (Skips next instruction (pc+=2) if key with the value of Vx is pressed)
                case 0x009E:
                    if(keypad[V[x]] != 0) {
                        pc += 2;
                    }
                    break;

                //Ex9E: SKNP Vx (Skips next instruction (pc+=2) if key with the value of Vx is NOT pressed)
                case 0x00A1:
                    if(keypad[V[x]] == 0) {
                        pc += 2;
                    }
                    break;
            }
            break;

        case 0xF000:
            x = (opcode & 0x0F00) >> 8;

            switch (opcode & 0x00FF) {

                //Fx07: LD Vx, DT (Value of DT is placed into Vx)
                case 0x0007:
                    V[x] = delayTimer;
                    break;

                //Fx0A: LD Vx, k (Wait for a key to press, store the value of the key in Vx)
                case 0x000A: {
                    bool key_pressed = false;
                    for(int i = 0; i < 16; ++i) {
                        if(keypad[i] != 0) {
                            V[x] = i;
                            key_pressed = true;
                        }
                    }
                    if(!key_pressed) {
                        pc-=2;
                    }
                    }
                    break;

                //Fx15: LD DT, Vx (Set delay timer to Vx)
                case 0x0015:
                    delayTimer = V[x];
                    break;

                //Fx18: LD ST, Vx (Set sound timer to Vx)
                case 0x0018:
                    soundTimer = V[x];

                //Fx1E: ADD I, Vx (Add Vx to I)
                case 0x001E:
                    I =+ V[x];
                    break;

                //Fx29: LD F, Vx (Set I to the location of sprite for digit Vx)
                case 0x0029:
                    I = V[x] * 0x5;
                    break;

                //Fx33: LD B, Vx (Store binary coded decimal in memory locations I, I+2 and I+3. The hundreds go at I, the tens at I+1, the ones at I+2)
                case 0x0033:
                    memory[I] = V[x] / 100;
                    memory[I+1] = (V[x] / 10) % 10;
                    memory[I+2] = (V[x] / 100) % 10;
                    break;

                //Fx55: LD [i], Vx (Stores registers V0 through Vx in memory starting at location I);
                case 0x0055:
                    for(int i = 0; i <= x; ++i) {
                        memory[I+i] = V[i];
                    }
                    I += x + 1;
                    break;

                //Fx65: LD Vx, [i] (Read registers V0 through Vx from memory starting at location I);
                case 0x0065:
                    for(int i = 0; i <= x; ++i) {
                        V[i] = memory[I+i];
                    }
                    I += x + 1;
                    break;
            }
    }
    if(delayTimer > 0) {
        --delayTimer;
    }
    if(soundTimer > 0) {
        // if(soundTimer == 1) {
        //
        // }
        --soundTimer;
    }
}



