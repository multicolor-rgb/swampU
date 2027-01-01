#pragma once
// ============================================================================
//  SwampU — wspolny rysownik UI 2D (DRC + HUD TV): prostokaty, ramki, linie,
//  luki, okregi, trojkaty i tekst UTF-8 z polskimi znakami (font7x10).
//  Wspolrzedne w pikselach logicznych (designWidth x designHeight), mapowane
//  do NDC docelowego ekranu (targetWidth x targetHeight).
// ============================================================================
#include <cstddef>
#include <vector>

#include "font7x10.hpp"
#include "math.hpp"
#include "vertex.hpp"

namespace swampu
{

struct UiColor
{
   float r, g, b, a;
};

inline UiColor uiAlpha(const UiColor &c, float a) { return UiColor{c.r, c.g, c.b, c.a * a}; }
inline UiColor uiLerp(const UiColor &a, const UiColor &b, float t)
{
   return UiColor{lerpf(a.r, b.r, t), lerpf(a.g, b.g, t), lerpf(a.b, b.b, t), lerpf(a.a, b.a, t)};
}

// Wspolna paleta (cieply piasek + bagienna zielen + bursztyn).
inline constexpr UiColor kUiBg{0.030f, 0.062f, 0.052f, 1.0f};
inline constexpr UiColor kUiPanel{0.060f, 0.112f, 0.094f, 0.96f};
inline constexpr UiColor kUiPanelLight{0.085f, 0.150f, 0.124f, 0.96f};
inline constexpr UiColor kUiBorder{0.190f, 0.305f, 0.245f, 1.0f};
inline constexpr UiColor kUiAccent{0.890f, 0.660f, 0.320f, 1.0f};
inline constexpr UiColor kUiCream{0.925f, 0.885f, 0.760f, 1.0f};
inline constexpr UiColor kUiMuted{0.560f, 0.660f, 0.580f, 1.0f};
inline constexpr UiColor kUiGreen{0.540f, 0.760f, 0.430f, 1.0f};
inline constexpr UiColor kUiOrange{0.960f, 0.520f, 0.230f, 1.0f};
inline constexpr UiColor kUiRed{0.860f, 0.320f, 0.240f, 1.0f};
inline constexpr UiColor kUiDark{0.020f, 0.040f, 0.035f, 0.90f};

class UiDraw
{
public:
   enum Align
   {
      AlignLeft = 0,
      AlignRight = 1,
      AlignCenter = 2
   };

   UiDraw(std::vector<UIVertex> &out, int targetWidth, int targetHeight,
          size_t maxVertices, int designWidth = 0, int designHeight = 0);

   bool full() const { return out_.size() >= maxVertices_; }
   size_t size() const { return out_.size(); }

   void addRect(float x0, float y0, float x1, float y1, const UiColor &c);
   void addFrame(float x0, float y0, float x1, float y1, float t, const UiColor &c);
   void addTriangle(float ax, float ay, float bx, float by, float cx, float cy, const UiColor &c);
   void addLine(float x0, float y0, float x1, float y1, float thick, const UiColor &c);
   void addDashedLine(float x0, float y0, float x1, float y1, float thick,
                      float dash, float gap, const UiColor &c);
   void addDiamond(float cx, float cy, float r, float thick, const UiColor &c);
   void addCorners(float cx, float cy, float r, float t, const UiColor &c);
   void addCircle(float cx, float cy, float r, int segments, const UiColor &c);
   void addArc(float cx, float cy, float rInner, float rOuter,
               float angleStart, float angleEnd, int segments, const UiColor &c);

   float textWidth(const char *text, int scale) const;
   float addText(const char *text, float x, float y, int scale, const UiColor &c,
                 Align align = AlignLeft);

private:
   UIVertex makeVertex(float px, float py, const UiColor &c) const;

   std::vector<UIVertex> &out_;
   size_t maxVertices_ = 64000;
   float designWidth_ = 854.0f;
   float designHeight_ = 480.0f;
};

} // namespace swampu
