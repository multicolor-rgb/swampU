#include "ui_draw.hpp"

#include <algorithm>
#include <cmath>

namespace swampu
{

UiDraw::UiDraw(std::vector<UIVertex> &out, int targetWidth, int targetHeight,
               size_t maxVertices, int designWidth, int designHeight)
   : out_(out), maxVertices_(maxVertices)
{
   const int dw = designWidth > 0 ? designWidth : (targetWidth > 0 ? targetWidth : 854);
   const int dh = designHeight > 0 ? designHeight : (targetHeight > 0 ? targetHeight : 480);
   designWidth_ = static_cast<float>(dw);
   designHeight_ = static_cast<float>(dh);
   if (out_.capacity() < maxVertices_) out_.reserve(maxVertices_);
}

UIVertex UiDraw::makeVertex(float px, float py, const UiColor &c) const
{
   // Piksele logiczne (y w dol) -> NDC (y w gore).
   const float nx = (px / designWidth_) * 2.0f - 1.0f;
   const float ny = 1.0f - (py / designHeight_) * 2.0f;
   return UIVertex{nx, ny, c.r, c.g, c.b, c.a};
}

void UiDraw::addRect(float x0, float y0, float x1, float y1, const UiColor &c)
{
   if (x1 < x0) std::swap(x0, x1);
   if (y1 < y0) std::swap(y0, y1);
   if (out_.size() + 6 > maxVertices_) return;
   const UIVertex a = makeVertex(x0, y0, c);
   const UIVertex b = makeVertex(x1, y0, c);
   const UIVertex d = makeVertex(x1, y1, c);
   const UIVertex e = makeVertex(x0, y1, c);
   out_.push_back(a); out_.push_back(b); out_.push_back(d);
   out_.push_back(a); out_.push_back(d); out_.push_back(e);
}

void UiDraw::addFrame(float x0, float y0, float x1, float y1, float t, const UiColor &c)
{
   addRect(x0, y0, x1, y0 + t, c);
   addRect(x0, y1 - t, x1, y1, c);
   addRect(x0, y0 + t, x0 + t, y1 - t, c);
   addRect(x1 - t, y0 + t, x1, y1 - t, c);
}

void UiDraw::addTriangle(float ax, float ay, float bx, float by, float cx, float cy, const UiColor &c)
{
   if (out_.size() + 3 > maxVertices_) return;
   out_.push_back(makeVertex(ax, ay, c));
   out_.push_back(makeVertex(bx, by, c));
   out_.push_back(makeVertex(cx, cy, c));
}

void UiDraw::addLine(float x0, float y0, float x1, float y1, float thick, const UiColor &c)
{
   const float dx = x1 - x0, dy = y1 - y0;
   const float len = std::sqrt(dx * dx + dy * dy);
   if (len < 1.0e-4f) return;
   const float nx = -dy / len * (thick * 0.5f);
   const float ny = dx / len * (thick * 0.5f);
   if (out_.size() + 6 > maxVertices_) return;
   const UIVertex a = makeVertex(x0 + nx, y0 + ny, c);
   const UIVertex b = makeVertex(x0 - nx, y0 - ny, c);
   const UIVertex d = makeVertex(x1 - nx, y1 - ny, c);
   const UIVertex e = makeVertex(x1 + nx, y1 + ny, c);
   out_.push_back(a); out_.push_back(b); out_.push_back(d);
   out_.push_back(a); out_.push_back(d); out_.push_back(e);
}

void UiDraw::addDashedLine(float x0, float y0, float x1, float y1, float thick,
                           float dash, float gap, const UiColor &c)
{
   const float dx = x1 - x0, dy = y1 - y0;
   const float len = std::sqrt(dx * dx + dy * dy);
   if (len < 1.0f) return;
   const float ux = dx / len, uy = dy / len;
   for (float p = 0.0f; p < len; p += dash + gap) {
      const float q = std::min(p + dash, len);
      addLine(x0 + ux * p, y0 + uy * p, x0 + ux * q, y0 + uy * q, thick, c);
   }
}

void UiDraw::addDiamond(float cx, float cy, float r, float thick, const UiColor &c)
{
   addLine(cx - r, cy, cx, cy - r, thick, c);
   addLine(cx, cy - r, cx + r, cy, thick, c);
   addLine(cx + r, cy, cx, cy + r, thick, c);
   addLine(cx, cy + r, cx - r, cy, thick, c);
}

void UiDraw::addCorners(float cx, float cy, float r, float t, const UiColor &c)
{
   const float k = r * 0.48f;
   addLine(cx - r, cy - r, cx - r + k, cy - r, t, c);
   addLine(cx - r, cy - r, cx - r, cy - r + k, t, c);
   addLine(cx + r, cy - r, cx + r - k, cy - r, t, c);
   addLine(cx + r, cy - r, cx + r, cy - r + k, t, c);
   addLine(cx - r, cy + r, cx - r + k, cy + r, t, c);
   addLine(cx - r, cy + r, cx - r, cy + r - k, t, c);
   addLine(cx + r, cy + r, cx + r - k, cy + r, t, c);
   addLine(cx + r, cy + r, cx + r, cy + r - k, t, c);
}

void UiDraw::addCircle(float cx, float cy, float r, int segments, const UiColor &c)
{
   if (segments < 3) segments = 3;
   if (out_.size() + static_cast<size_t>(segments) * 3 > maxVertices_) return;
   float prevX = cx + r, prevY = cy;
   for (int i = 1; i <= segments; ++i) {
      const float a = (static_cast<float>(i) / static_cast<float>(segments)) * 2.0f * kPi;
      const float x = cx + std::cos(a) * r;
      const float y = cy + std::sin(a) * r;
      addTriangle(cx, cy, prevX, prevY, x, y, c);
      prevX = x;
      prevY = y;
   }
}

void UiDraw::addArc(float cx, float cy, float rInner, float rOuter,
                    float angleStart, float angleEnd, int segments, const UiColor &c)
{
   if (segments < 1) segments = 1;
   if (out_.size() + static_cast<size_t>(segments) * 6 > maxVertices_) return;
   float a0 = angleStart;
   float c0 = std::cos(a0), s0 = std::sin(a0);
   for (int i = 1; i <= segments; ++i) {
      const float a1 = angleStart + (angleEnd - angleStart) *
                       (static_cast<float>(i) / static_cast<float>(segments));
      const float c1 = std::cos(a1), s1 = std::sin(a1);
      const float ix0 = cx + c0 * rInner, iy0 = cy + s0 * rInner;
      const float ox0 = cx + c0 * rOuter, oy0 = cy + s0 * rOuter;
      const float ix1 = cx + c1 * rInner, iy1 = cy + s1 * rInner;
      const float ox1 = cx + c1 * rOuter, oy1 = cy + s1 * rOuter;
      const UIVertex vi0 = makeVertex(ix0, iy0, c);
      const UIVertex vo0 = makeVertex(ox0, oy0, c);
      const UIVertex vo1 = makeVertex(ox1, oy1, c);
      const UIVertex vi1 = makeVertex(ix1, iy1, c);
      out_.push_back(vi0); out_.push_back(vo0); out_.push_back(vo1);
      out_.push_back(vi0); out_.push_back(vo1); out_.push_back(vi1);
      c0 = c1;
      s0 = s1;
   }
}

float UiDraw::textWidth(const char *text, int scale) const
{
   int count = 0;
   const char *p = text;
   while (*p != '\0') {
      decodeUtf8(p);
      ++count;
   }
   if (count == 0) return 0.0f;
   return static_cast<float>(count * (kFontWidth + 1) * scale - scale);
}

float UiDraw::addText(const char *text, float x, float y, int scale, const UiColor &c, Align align)
{
   if (scale < 1) scale = 1;
   const float width = textWidth(text, scale);
   if (align == AlignRight) x -= width;
   else if (align == AlignCenter) x -= width * 0.5f;

   const float adv = static_cast<float>((kFontWidth + 1) * scale);
   float cx = x;
   const char *p = text;
   while (*p != '\0') {
      const uint32_t cp = decodeUtf8(p);
      const uint8_t *rows = fontGlyph(cp);
      if (rows) {
         for (int row = 0; row < kFontHeight; ++row) {
            const uint8_t bits = rows[row];
            if (!bits) continue;
            // Sklejaj poziome odcinki w jeden quad (mniej trojkatow).
            int col = 0;
            while (col < kFontWidth) {
               if ((bits & (1u << col)) == 0) { ++col; continue; }
               const int start = col;
               while (col < kFontWidth && (bits & (1u << col)) != 0) ++col;
               addRect(cx + static_cast<float>(start * scale),
                       y + static_cast<float>(row * scale),
                       cx + static_cast<float>(col * scale),
                       y + static_cast<float>((row + 1) * scale), c);
            }
         }
      }
      cx += adv;
   }
   return width;
}

} // namespace swampu
