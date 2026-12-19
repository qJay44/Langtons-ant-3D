#include "font.h"

#include "cglm/types-struct.h"

Font font_create(const char* fontPath, u32 height, u32 width) {
  Font font = {
    .atlasSize = 512
  };

  if (FT_Init_FreeType(&font.ft))
    LOG_ERROR("Could not initialize FreeType Library");

  if (FT_New_Face(font.ft, fontPath, 0, &font.face))
    LOG_ERRORf("Failed to load font [%s]", fontPath);

  FT_Set_Pixel_Sizes(font.face, width, height);
  font_load(&font);

  return font;
}

void font_load(Font* self) {
  float atlasSizeInv = 1.f / (float)self->atlasSize;
  self->atlasBuf = malloc(self->atlasSize * self->atlasSize * sizeof(u8));

  int atlasX = 0;
  int atlasY = 0;
  u32 maxRowHeight = 0;

  for (u8 c = 0; c < 128; c++) {
    if (FT_Load_Char(self->face, c, FT_LOAD_DEFAULT)) {
      LOG_WARNINGf("Failed to load glyph [%u]", c);
      continue;
    }

    FT_Render_Glyph(self->face->glyph, FT_RENDER_MODE_SDF);

    FT_Bitmap bmp = self->face->glyph->bitmap;
    FontGlyph glyph = {0};

    if (atlasX + bmp.width >= self->atlasSize) {
      atlasX = 0;
      atlasY += maxRowHeight + 1;
      maxRowHeight = 0;
    }

    for (u32 y = 0; y < bmp.rows; y++) {
      u8* src = bmp.buffer + y * abs(bmp.pitch);
      u8* dst = self->atlasBuf + atlasX + (atlasY + y) * self->atlasSize;
      memcpy(dst, src, bmp.width);
    }

    glyph.uv0.x = (float)atlasX * atlasSizeInv;
    glyph.uv0.y = (float)atlasY * atlasSizeInv;
    glyph.uv1.x = (float)(atlasX + bmp.width) * atlasSizeInv;
    glyph.uv1.y = (float)(atlasY + bmp.rows) * atlasSizeInv;

    glyph.width = bmp.width;
    glyph.height = bmp.rows;
    glyph.bearingX = self->face->glyph->bitmap_left;
    glyph.bearingY = self->face->glyph->bitmap_top;
    glyph.advance = self->face->glyph->advance.x >> 6;

    self->glyphs[c] = glyph;

    atlasX += bmp.width + 1;
    if (bmp.rows > maxRowHeight)
      maxRowHeight = bmp.rows;
  }
}

void font_delete(Font* self) {
  assert(self->face && self->ft);

  FT_Done_Face(self->face);
  FT_Done_FreeType(self->ft);
  free(self->atlasBuf);
  LOG_DEBUGf("Cleaned font objects for [%p]", self);
}

