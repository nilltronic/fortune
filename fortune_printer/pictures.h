// pictures.h - the small black-and-white pictures a fortune pack can carry (EXPERIMENTAL)
//
// A pack file can hold pictures in its header lines, written by the pack editor:
//   # image: 128x96:BASE64          the picture printed on every slip from this pack
//   # image[rock]: 96x96:BASE64     a named picture, used by a fortune that starts with {rock}
// The data is a bitmap: rows of (width + 7) / 8 bytes, most significant bit first, 1 = black.
// The editor (editor.html) and this file follow the same rules.

#pragma once
#include <Arduino.h>

#define PIC_MIN   8     // smallest width or height, in pixels
#define PIC_MAX_W 384   // widest picture (the printer is 384 pixels across)
#define PIC_MAX_H 200   // tallest picture (about 25 mm of paper)

// Decodes "WxH:BASE64" into a bitmap. Returns a malloc'd buffer the caller must free(),
// or nullptr if the text is not a valid picture (wrong size, bad data, out of memory).
static uint8_t* decodePictureText(const char* s, size_t len, int& w, int& h) {
  const char* p = s;
  const char* end = s + len;
  while (p < end && *p == ' ') p++;

  int ww = 0, hh = 0;
  if (p >= end || *p < '0' || *p > '9') return nullptr;
  while (p < end && *p >= '0' && *p <= '9') {
    ww = ww * 10 + (*p - '0');
    if (ww > 9999) return nullptr;
    p++;
  }
  if (p >= end || *p != 'x') return nullptr;
  p++;
  if (p >= end || *p < '0' || *p > '9') return nullptr;
  while (p < end && *p >= '0' && *p <= '9') {
    hh = hh * 10 + (*p - '0');
    if (hh > 9999) return nullptr;
    p++;
  }
  if (p >= end || *p != ':') return nullptr;
  p++;
  if (ww < PIC_MIN || ww > PIC_MAX_W || hh < PIC_MIN || hh > PIC_MAX_H) return nullptr;

  size_t want = (size_t)((ww + 7) / 8) * hh;
  uint8_t* out = (uint8_t*)malloc(want);
  if (!out) return nullptr;

  size_t n = 0;
  uint32_t acc = 0;
  int nbits = 0;
  for (; p < end; p++) {
    char c = *p;
    int v;
    if (c >= 'A' && c <= 'Z') v = c - 'A';
    else if (c >= 'a' && c <= 'z') v = c - 'a' + 26;
    else if (c >= '0' && c <= '9') v = c - '0' + 52;
    else if (c == '+') v = 62;
    else if (c == '/') v = 63;
    else if (c == '=') break;   // padding: the data is complete
    else continue;              // ignore spaces and anything else
    acc = (acc << 6) | (uint32_t)v;
    nbits += 6;
    if (nbits >= 8) {
      nbits -= 8;
      if (n >= want) { free(out); return nullptr; }   // more data than the size says
      out[n++] = (uint8_t)((acc >> nbits) & 0xFF);
      acc &= (1u << nbits) - 1;
    }
  }
  if (n != want) { free(out); return nullptr; }
  w = ww;
  h = hh;
  return out;
}

static uint8_t* decodePicture(const String& data, int& w, int& h) {
  return decodePictureText(data.c_str(), data.length(), w, h);
}
