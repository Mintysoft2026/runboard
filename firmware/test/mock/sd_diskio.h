// Mock of the ESP32 core's raw SD access, backed by a card image file (test only)
#pragma once
#include "Arduino.h"
#include <cstdio>
#include <cstdlib>
extern const char* g_rawImgPath; extern int g_rawReads; extern int g_rawWrites;
inline FILE*& rawImgFile() { static FILE* f = nullptr; return f; }
inline uint8_t sdcard_init(uint8_t, SPIT*, int) { if (!g_rawImgPath) return 0xFF; rawImgFile() = fopen(g_rawImgPath, "rb"); return rawImgFile() ? 0 : 0xFF; }
inline uint8_t sdcard_uninit(uint8_t) { if (rawImgFile()) fclose(rawImgFile()); rawImgFile() = nullptr; return 0; }
inline uint32_t sdcard_num_sectors(uint8_t) { FILE* f = rawImgFile(); fseek(f, 0, SEEK_END); return ftell(f) / 512; }
inline bool sd_read_raw(uint8_t, uint8_t* b, uint32_t s) { g_rawReads++; FILE* f = rawImgFile(); if (!f || fseek(f, (long)s * 512, SEEK_SET)) return false; return fread(b, 1, 512, f) == 512; }
inline bool sd_write_raw(uint8_t, uint8_t*, uint32_t) { g_rawWrites++; abort(); }
