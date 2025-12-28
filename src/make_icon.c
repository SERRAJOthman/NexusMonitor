#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


// ICO Header
#pragma pack(push, 1)
typedef struct {
  uint16_t idReserved;
  uint16_t idType;
  uint16_t idCount;
} ICONDIR;

typedef struct {
  uint8_t bWidth;
  uint8_t bHeight;
  uint8_t bColorCount;
  uint8_t bReserved;
  uint16_t wPlanes;
  uint16_t wBitCount;
  uint32_t dwBytesInRes;
  uint32_t dwImageOffset;
} ICONDIRENTRY;

typedef struct {
  uint32_t biSize;
  int32_t biWidth;
  int32_t biHeight; // Height is double for ICO (XOR + AND) usually, but here we
                    // treat strictly
  uint16_t biPlanes;
  uint16_t biBitCount;
  uint32_t biCompression;
  uint32_t biSizeImage;
  int32_t biXPelsPerMeter;
  int32_t biYPelsPerMeter;
  uint32_t biClrUsed;
  uint32_t biClrImportant;
} BITMAPINFOHEADER_ICO;
#pragma pack(pop)

int main() {
  int width = 32;
  int height = 32;
  int data_size = width * height * 4;   // 32-bit RGBA
  int mask_size = (width * height) / 8; // 1 bit per pixel

  // Total size of image data = Header + XOR Mask (Pixels) + AND Mask
  int image_total_size = sizeof(BITMAPINFOHEADER_ICO) + data_size + mask_size;

  FILE *f = fopen("src/app_icon.ico", "wb");
  if (!f)
    return 1;

  // 1. Write Directory Header
  ICONDIR dir;
  dir.idReserved = 0;
  dir.idType = 1; // Icon
  dir.idCount = 1;
  fwrite(&dir, sizeof(ICONDIR), 1, f);

  // 2. Write Directory Entry
  ICONDIRENTRY entry;
  entry.bWidth = width;
  entry.bHeight = height;
  entry.bColorCount = 0;
  entry.bReserved = 0;
  entry.wPlanes = 1;
  entry.wBitCount = 32;
  entry.dwBytesInRes = image_total_size;
  entry.dwImageOffset = sizeof(ICONDIR) + sizeof(ICONDIRENTRY);
  fwrite(&entry, sizeof(ICONDIRENTRY), 1, f);

  // 3. Write Info Header
  BITMAPINFOHEADER_ICO bmi;
  bmi.biSize = sizeof(BITMAPINFOHEADER_ICO);
  bmi.biWidth = width;
  bmi.biHeight = height * 2; // XOR + AND height combined in header for ICO
  bmi.biPlanes = 1;
  bmi.biBitCount = 32;
  bmi.biCompression = 0;
  bmi.biSizeImage = data_size + mask_size;
  bmi.biXPelsPerMeter = 0;
  bmi.biYPelsPerMeter = 0;
  bmi.biClrUsed = 0;
  bmi.biClrImportant = 0;
  fwrite(&bmi, sizeof(BITMAPINFOHEADER_ICO), 1, f);

  // 4. Write Pixel Data (XOR Mask) - Bottom-Up
  // We want a green matrix-like icon with black background
  // 32x32 RGBA
  uint8_t *pixels = (uint8_t *)malloc(data_size);
  memset(pixels, 0, data_size); // Black transparent? No, alpha is 4th byte.

  // Draw something: A Green 'N' maybe? Or just a box.
  for (int y = 0; y < height; y++) {
    for (int x = 0; x < width; x++) {
      int idx = (y * width + x) * 4;

      // Default: Black opaque
      pixels[idx + 0] = 0;   // B
      pixels[idx + 1] = 0;   // G
      pixels[idx + 2] = 0;   // R
      pixels[idx + 3] = 255; // Alpha

      // Border Green
      if (x == 0 || x == width - 1 || y == 0 || y == height - 1) {
        pixels[idx + 1] = 255; // Green
      }

      // Diagonal 'N' shape
      if (x == y || x == 5 || x == width - 6) {
        pixels[idx + 1] = 200; // Green
        pixels[idx + 0] = 50;
      }
    }
  }
  fwrite(pixels, 1, data_size, f);
  free(pixels);

  // 5. Write AND Mask (1 bit per pixel)
  // 0 = Opaque, 1 = Transparent
  // We want all opaque for now
  uint8_t *mask = (uint8_t *)malloc(mask_size);
  memset(mask, 0, mask_size); // All opaque
  fwrite(mask, 1, mask_size, f);
  free(mask);

  fclose(f);
  printf("Created src/app_icon.ico\n");
  return 0;
}
