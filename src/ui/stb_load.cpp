#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#include "../../third_party/stb/stb_image.h"
#include "stb_load.h"
unsigned char* stbLoadRGBA(const unsigned char* data, int len, int* w, int* h) { int n; return stbi_load_from_memory(data, len, w, h, &n, 4); }
void stbFree(unsigned char* p) { stbi_image_free(p); }
