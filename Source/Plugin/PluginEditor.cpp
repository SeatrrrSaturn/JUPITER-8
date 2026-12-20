#include "PluginEditor.h"
#include "PluginProcessor.h"
#include <cmath>
#include <functional>
#include <set>
#include <vector>

using namespace juce;
using namespace jp8;

//==============================================================================
namespace
{
    constexpr float kDesW = 1960.0f;
    constexpr float kDesH = 860.0f;

    // Main panel column boundaries (signal flow: MASTER | LFO | VCO MOD | VCO-1 |
    // VCO-2 | HPF | VCF | VCA | ENV-1 | ENV-2).
    constexpr float S0  = 18.0f;
    constexpr float S1  = 196.0f;
    constexpr float S2  = 350.0f;
    constexpr float S3  = 586.0f;
    constexpr float S4  = 738.0f;
    constexpr float S5  = 966.0f;
    constexpr float S6  = 1062.0f;
    constexpr float S7  = 1384.0f;
    constexpr float S8  = 1514.0f;
    constexpr float S9  = 1728.0f;
    constexpr float S10 = 1942.0f;

    constexpr float kPanelY = 42.0f, kPanelH = 478.0f;
    constexpr float kStripY = 532.0f, kStripH = 168.0f;

    // Muted 1980s Roland palette: charcoal powder-coat, silver caps, matte orange
    // levers, restrained warm LEDs, deep ivory keys.
    const Colour cChassis     (0xff0d0e10);
    const Colour cPanelBase   (0xff242528);
    const Colour cStripBase   (0xff1f2023);
    const Colour cSilk        (0xffdedbd2);
    const Colour cSilkDim     (0xffaaa9a4);
    const Colour cSilkFaint   (0xff6d6e6d);
    const Colour cLeverOrange (0xffb2522a);
    const Colour cLeverHi     (0xffc76a3e);
    const Colour cLeverLo     (0xff75331b);

    Font silkFont (float size, bool bold = false)
    {
        return Font (FontOptions ("Bahnschrift", size, bold ? Font::bold : Font::plain)
                         .withKerningFactor (0.035f));
    }
    Font silkWide (float size, bool bold = true)
    {
        return Font (FontOptions ("Bahnschrift", size, bold ? Font::bold : Font::plain)
                         .withKerningFactor (0.10f));
    }
    Font logoPlateFont (float size)
    {
        return Font (FontOptions ("Bahnschrift", size, Font::bold)
                         .withKerningFactor (0.16f));
    }

    void drawText (Graphics& g, const String& s, float x, float y, float w, float h,
                   const Font& f, Colour c, Justification j = Justification::centred)
    {
        g.setFont (f);
        g.setColour (c);
        g.drawText (s, Rectangle<float> (x, y, w, h), j, false);
    }

    void silkText (Graphics& g, const String& s, float x, float y, float w, float h,
                   float size, bool bold = false, Colour c = cSilk,
                   Justification j = Justification::centred, float tracking = 0.035f)
    {
        g.setFont (Font (FontOptions ("Bahnschrift", size, bold ? Font::bold : Font::plain)
                             .withKerningFactor (tracking)));
        g.setColour (c);
        g.drawText (s, Rectangle<float> (x, y, w, h), j, false);
    }

    Image makeGrainTexture (int w, int h, Colour base, float amp, int seed)
    {
        Image img (Image::RGB, jmax (1, w), jmax (1, h), true);
        Random rng (seed);
        Image::BitmapData bd (img, Image::BitmapData::writeOnly);
        const int br = base.getRed(), bg = base.getGreen(), bb = base.getBlue();
        for (int y = 0; y < h; ++y)
        {
            for (int x = 0; x < w; ++x)
            {
                const float n = (rng.nextFloat() - 0.5f) * amp;
                const float n2 = (rng.nextFloat() - 0.5f) * amp * 0.6f;
                const int r = jlimit (0, 255, (int) std::lround (br + n + n2));
                const int gg = jlimit (0, 255, (int) std::lround (bg + n + n2));
                const int b = jlimit (0, 255, (int) std::lround (bb + n + n2));
                bd.setPixelColour (x, y, Colour::fromRGB ((uint8) r, (uint8) gg, (uint8) b));
            }
        }
        return img;
    }

    void drawScrew (Graphics& g, float cx, float cy, float r = 2.4f)
    {
        g.setColour (Colour (0x66000000));
        g.fillEllipse (cx - r + 0.5f, cy - r + 0.7f, r * 2.0f, r * 2.0f);
        g.setGradientFill (ColourGradient (Colour (0xff6d6f72), cx - r * 0.6f, cy - r * 0.7f,
                                           Colour (0xff2a2b2d), cx + r * 0.7f, cy + r * 0.8f, false));
        g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour (Colour (0xff161718));
        g.drawLine (cx - r * 0.55f, cy - r * 0.55f, cx + r * 0.55f, cy + r * 0.55f, 1.0f);
    }

    // Waveform glyph types: 0 sine, 1 saw, 2 pulse, 3 square, 4 triangle, 5 noise.
    void drawWaveGlyph (Graphics& g, int type, float cx, float cy, float w, float h, Colour col)
    {
        const float x0 = cx - w * 0.5f, y0 = cy - h * 0.5f;
        const float mid = y0 + h * 0.5f, hh = h * 0.46f;
        Path p;
        switch (type)
        {
            case 0:
                for (int i = 0; i <= 16; ++i)
                {
                    const float t = i / 16.0f;
                    const float px = x0 + t * w, py = mid - std::sin (t * MathConstants<float>::twoPi) * hh;
                    if (i == 0) p.startNewSubPath (px, py); else p.lineTo (px, py);
                }
                break;
            case 1:
                p.startNewSubPath (x0, mid + hh);
                p.lineTo (x0 + w * 0.82f, mid - hh);
                p.lineTo (x0 + w * 0.82f, mid + hh);
                p.lineTo (x0 + w, mid + hh);
                break;
            case 2:
                p.startNewSubPath (x0, mid + hh);
                p.lineTo (x0 + w * 0.28f, mid + hh);
                p.lineTo (x0 + w * 0.28f, mid - hh);
                p.lineTo (x0 + w * 0.78f, mid - hh);
                p.lineTo (x0 + w * 0.78f, mid + hh);
                p.lineTo (x0 + w, mid + hh);
                break;
            case 3:
                p.startNewSubPath (x0, mid + hh);
                p.lineTo (x0 + w * 0.5f, mid + hh);
                p.lineTo (x0 + w * 0.5f, mid - hh);
                p.lineTo (x0 + w, mid - hh);
                break;
            case 4:
                p.startNewSubPath (x0, mid + hh);
                p.lineTo (x0 + w * 0.25f, mid - hh);
                p.lineTo (x0 + w * 0.75f, mid + hh);
                p.lineTo (x0 + w, mid + hh);
                break;
            default:
            {
                static const float offs[] = { 0.0f, -0.75f, 0.45f, -0.5f, 0.85f, -0.25f, 0.6f, -0.9f, 0.35f };
                p.startNewSubPath (x0, mid - offs[0] * hh);
                for (int i = 1; i <= 8; ++i)
                    p.lineTo (x0 + i * w / 8.0f, mid - offs[i] * hh);
                break;
            }
        }
        g.setColour (col);
        g.strokePath (p, PathStrokeType (1.35f, PathStrokeType::curved, PathStrokeType::rounded));
    }

    void drawJack (Graphics& g, float cx, float cy, float r)
    {
        // Recess + drop shadow.
        g.setColour (Colour (0x66000000));
        g.fillEllipse (cx - r - 3.0f, cy - r - 2.4f, (r + 3.0f) * 2.0f, (r + 3.0f) * 2.0f);
        g.setColour (Colour (0xff08090a));
        g.fillEllipse (cx - r - 2.4f, cy - r - 2.4f, (r + 2.4f) * 2.0f, (r + 2.4f) * 2.0f);

        // Machined chrome outer ring.
        g.setGradientFill (ColourGradient (Colour (0xfff3f2ec), cx - r * 0.55f, cy - r * 0.65f,
                                           Colour (0xff686c70), cx + r * 0.65f, cy + r * 0.75f, false));
        g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour (Colour (0xff2d3033));
        g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, 1.1f);
        g.setColour (Colour (0xff9a9da0));
        g.drawEllipse (cx - r + 2.0f, cy - r + 2.0f, r * 2.0f - 4.0f, r * 2.0f - 4.0f, 0.8f);

        // Barrel cavity and inner sleeve.
        const float br = r * 0.66f;
        g.setGradientFill (ColourGradient (Colour (0xff121314), cx - br * 0.5f, cy - br * 0.5f,
                                           Colour (0xff404347), cx + br * 0.7f, cy + br * 0.7f, false));
        g.fillEllipse (cx - br, cy - br, br * 2.0f, br * 2.0f);
        g.setColour (Colour (0xff050506));
        g.drawEllipse (cx - br, cy - br, br * 2.0f, br * 2.0f, 1.2f);
        const float ir = r * 0.38f;
        g.setColour (Colour (0xff8c9093));
        g.drawEllipse (cx - ir, cy - ir, ir * 2.0f, ir * 2.0f, 1.6f);
        g.setColour (Colour (0xff040405));
        g.fillEllipse (cx - ir * 0.68f, cy - ir * 0.68f, ir * 1.36f, ir * 1.36f);

        // Specular arc on the upper-left of the ring.
        Path arc;
        arc.addCentredArc (cx, cy, r - 1.8f, r - 1.8f, 0.0f,
                           degreesToRadians (-150.0f), degreesToRadians (-55.0f), true);
        g.setColour (Colour (0xb0ffffff));
        g.strokePath (arc, PathStrokeType (1.2f));
    }
}

//==============================================================================
// Parameter-attached control base
//==============================================================================
class ParamControl : public Component
{
public:
    ParamControl (Jp8Processor& p, const char* paramId)
        : proc (p), param (p.apvts.getParameter (paramId))
    {
        jassert (param != nullptr);
        att = std::make_unique<ParameterAttachment> (*param, [this] (float v)
        {
            value = v;
            onValueChanged();
            repaint();
        });
        value = param->convertFrom0to1 (param->getValue());
        att->sendInitialUpdate();
    }

    ~ParamControl() override { att.reset(); }

    float actual() const { return value; }
    float norm01() const { return jlimit (0.0f, 1.0f, param->convertTo0to1 (value)); }
    float minVal() const { auto r = param->getNormalisableRange(); return r.start; }
    float maxVal() const { auto r = param->getNormalisableRange(); return r.end; }

protected:
    virtual void onValueChanged() {}
    void markEdited() { proc.setManual (true); }
    void setDuringDrag (float actualValue) { value = actualValue; att->setValueAsPartOfGesture (actualValue); }
    void setComplete (float actualValue) { value = actualValue; att->setValueAsCompleteGesture (actualValue); }
    void resetToDefault()
    {
        markEdited();
        setComplete (param->convertFrom0to1 (param->getDefaultValue()));
    }

    Jp8Processor& proc;
    RangedAudioParameter* param;
    std::unique_ptr<ParameterAttachment> att;
    float value = 0.0f;
};

//==============================================================================
// Rotary control: black knurled skirt, spun silver cap, raised pointer fin.
//==============================================================================
class Jp8Knob : public ParamControl
{
public:
    Jp8Knob (Jp8Processor& p, const char* id, float diameter) : ParamControl (p, id), diam (diameter)
    {
        setMouseCursor (MouseCursor::UpDownResizeCursor);
    }

    bool hitTest (int x, int y) override
    {
        const float rr = diam * 0.5f + 13.0f;
        return Point<float> ((float) x, (float) y).getDistanceFrom (getLocalBounds().toFloat().getCentre()) <= rr;
    }

    void paint (Graphics& g) override
    {
        const auto b = getLocalBounds().toFloat();
        const float cx = b.getCentreX(), cy = b.getCentreY();
        const float r = diam * 0.5f;
        const float n = norm01();

        // Fine engraved tick ring (270 degrees).
        const int ticks = 11;
        for (int i = 0; i < ticks; ++i)
        {
            const float a = degreesToRadians (-135.0f + 270.0f * (float) i / (float) (ticks - 1));
            const bool major = (i == 0 || i == ticks / 2 || i == ticks - 1);
            const float r0 = r + (major ? 4.2f : 5.6f);
            const float r1 = r + (major ? 9.2f : 7.8f);
            g.setColour (Colour (0xffd8d5cb).withAlpha (major ? 0.60f : 0.32f));
            g.drawLine (cx + std::sin (a) * r0, cy - std::cos (a) * r0,
                        cx + std::sin (a) * r1, cy - std::cos (a) * r1, major ? 1.25f : 0.9f);
        }

        // Contact shadow.
        g.setColour (Colour (0x66000000));
        g.fillEllipse (cx - r - 1.5f, cy - r + 1.5f, (r + 1.5f) * 2.0f, (r + 1.5f) * 2.0f);

        // Fluted black skirt.
        g.setColour (Colour (0xff070809));
        g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
        const int teeth = 44;
        for (int i = 0; i < teeth; ++i)
        {
            const float a0 = -MathConstants<float>::pi + (float) i * MathConstants<float>::twoPi / (float) teeth;
            const float a1 = -MathConstants<float>::pi + (float) (i + 1) * MathConstants<float>::twoPi / (float) teeth;
            const float am = 0.5f * (a0 + a1);
            float br = 0.090f + 0.085f * jmax (0.0f, std::cos (am + 2.2f)) + 0.020f * std::cos (am * 2.0f);
            if (i % 2 != 0) br *= 0.70f;
            const float rr = r * (0.985f - 0.018f * (float) (i % 2));
            Path p;
            p.startNewSubPath (cx, cy);
            p.lineTo (cx + std::cos (a0) * rr, cy + std::sin (a0) * rr);
            p.lineTo (cx + std::cos (a1) * rr, cy + std::sin (a1) * rr);
            p.closeSubPath();
            g.setColour (Colour::fromFloatRGBA (br * 1.02f, br * 1.03f, br * 1.07f, 1.0f));
            g.fillPath (p);
        }
        g.setColour (Colour (0xff3f4246));
        g.drawEllipse (cx - r + 0.7f, cy - r + 0.7f, r * 2.0f - 1.4f, r * 2.0f - 1.4f, 1.1f);
        g.setColour (Colour (0xff090a0b));
        g.fillEllipse (cx - r * 0.80f, cy - r * 0.80f, r * 1.60f, r * 1.60f);
        g.setColour (Colour (0xff35383c));
        g.drawEllipse (cx - r * 0.80f, cy - r * 0.80f, r * 1.60f, r * 1.60f, 1.0f);

        // Chamfer just outside the silver cap.
        g.setColour (Colour (0xff030405));
        g.fillEllipse (cx - r * 0.69f, cy - r * 0.69f, r * 1.38f, r * 1.38f);

        // Spun silver cap.
        const float topR = r * 0.62f;
        g.setGradientFill (ColourGradient (Colour (0xfffcfbf4), cx - topR * 0.62f, cy - topR * 0.68f,
                                           Colour (0xffa1a5a8), cx + topR * 0.64f, cy + topR * 0.72f, false));
        g.fillEllipse (cx - topR, cy - topR, topR * 2.0f, topR * 2.0f);
        for (int i = 0; i < 18; ++i)
        {
            const float a = -MathConstants<float>::pi + (float) i * MathConstants<float>::twoPi / 18.0f;
            const float sx = std::cos (a), sy = std::sin (a);
            g.setColour (i % 2 == 0 ? Colour (0x16ffffff) : Colour (0x16000000));
            g.drawLine (cx + sx * topR * 0.32f, cy + sy * topR * 0.32f,
                        cx + sx * topR * 0.96f, cy + sy * topR * 0.96f, 0.8f);
        }
        g.setGradientFill (ColourGradient (Colour (0x88fffdf6), cx - topR * 0.52f, cy - topR * 0.56f,
                                           Colour (0x00fffdf6), cx + topR * 0.10f, cy + topR * 0.14f, true));
        g.fillEllipse (cx - topR, cy - topR, topR * 2.0f, topR * 2.0f);
        g.setGradientFill (ColourGradient (Colour (0x00000000), cx - topR * 0.05f, cy - topR * 0.05f,
                                           Colour (0x4e070708), cx + topR * 0.78f, cy + topR * 0.82f, true));
        g.fillEllipse (cx - topR, cy - topR, topR * 2.0f, topR * 2.0f);
        g.setColour (Colour (0xff4d5256));
        g.drawEllipse (cx - topR, cy - topR, topR * 2.0f, topR * 2.0f, 1.25f);
        Path arc;
        arc.addCentredArc (cx, cy, topR - 2.0f, topR - 2.0f, 0.0f,
                           degreesToRadians (-148.0f), degreesToRadians (-52.0f), true);
        g.setColour (Colour (0xbbffffff));
        g.strokePath (arc, PathStrokeType (1.15f));
        // Center boss.
        g.setColour (Colour (0x55000000));
        g.fillEllipse (cx - topR * 0.15f + 0.5f, cy - topR * 0.15f + 0.7f, topR * 0.30f, topR * 0.30f);
        g.setColour (Colour (0xccd9dbda));
        g.fillEllipse (cx - topR * 0.12f, cy - topR * 0.12f, topR * 0.24f, topR * 0.24f);

        // Raised cream pointer line with soft contact shadow.
        const float a = degreesToRadians (-135.0f + 270.0f * n);
        const float px = std::sin (a), py = -std::cos (a);
        const float lw = jmax (2.1f, r * 0.115f);
        g.setColour (Colour (0x88000000));
        g.drawLine (cx + px * (r * 0.12f) + 1.2f, cy + py * (r * 0.12f) + 1.5f,
                    cx + px * (r * 0.92f) + 1.2f, cy + py * (r * 0.92f) + 1.5f, lw);
        g.setColour (Colour (0xfff3f1e8));
        g.drawLine (cx + px * (r * 0.10f), cy + py * (r * 0.10f),
                    cx + px * (r * 0.92f), cy + py * (r * 0.92f), lw);
        g.setColour (Colour (0x55a9acaf));
        g.drawLine (cx + px * (r * 0.18f) + 0.9f, cy + py * (r * 0.18f) - 0.9f,
                    cx + px * (r * 0.84f) + 0.9f, cy + py * (r * 0.84f) - 0.9f, 0.7f);
    }

    void mouseDown (const MouseEvent& e) override
    {
        markEdited();
        att->beginGesture();
        dragging = true;
        dragStartNorm = norm01();
        accum = 0.0f;
        lastY = e.position.y;
    }
    void mouseDrag (const MouseEvent& e) override
    {
        if (! dragging) return;
        const float dy = e.position.y - lastY;
        lastY = e.position.y;
        const float fine = e.mods.isShiftDown() ? 0.22f : 1.0f;
        accum -= dy * (1.0f / 170.0f) * fine;
        const float n = jlimit (0.0f, 1.0f, dragStartNorm + accum);
        setDuringDrag (param->convertFrom0to1 (n));
    }
    void mouseUp (const MouseEvent&) override
    {
        if (dragging) { att->endGesture(); dragging = false; }
    }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w) override
    {
        markEdited();
        const float n = jlimit (0.0f, 1.0f, norm01() + w.deltaY * 0.06f);
        setComplete (param->convertFrom0to1 (n));
    }
    void mouseDoubleClick (const MouseEvent&) override { resetToDefault(); }

private:
    float diam = 40.0f;
    bool dragging = false;
    float dragStartNorm = 0.0f, accum = 0.0f, lastY = 0.0f;
};

//==============================================================================
// Multi-position toggle lever: recessed gate, detent notches, thick matte
// plastic handle with white indicator line. Click cycles, drag selects nearest.
//==============================================================================
class Jp8Lever : public ParamControl
{
public:
    Jp8Lever (Jp8Processor& p, const char* id, int nPositions, Colour colour = cLeverOrange)
        : ParamControl (p, id), positions (jmax (2, nPositions)), body (colour)
    {
        setMouseCursor (MouseCursor::PointingHandCursor);
    }

    int index() const
    {
        return jlimit (0, positions - 1, (int) std::lround (norm01() * (float) (positions - 1)));
    }

    static float travelY (float h, float t) // t: 0 bottom .. 1 top, local coords
    {
        const float gateTop = 6.0f, gateH = h - 12.0f, pad = 9.0f;
        return gateTop + pad + (1.0f - jlimit (0.0f, 1.0f, t)) * (gateH - 2.0f * pad);
    }

    void paint (Graphics& g) override
    {
        const float w = (float) getWidth(), h = (float) getHeight();
        const float cx = w * 0.5f;

        // Gate plate with inset shadow.
        const Rectangle<float> plate (cx - 11.0f, 6.0f, 22.0f, h - 12.0f);
        g.setColour (Colour (0x66000000));
        g.fillRoundedRectangle (plate.translated (0.4f, 1.2f), 5.0f);
        g.setGradientFill (ColourGradient (Colour (0xff1d1e21), plate.getX(), plate.getY(),
                                           Colour (0xff101113), plate.getX(), plate.getBottom(), false));
        g.fillRoundedRectangle (plate, 5.0f);
        g.setColour (Colour (0xff3a3c40));
        g.drawRoundedRectangle (plate, 5.0f, 1.0f);
        g.setColour (Colour (0x22ffffff));
        g.drawLine (plate.getX() + 3.0f, plate.getY() + 1.2f, plate.getRight() - 3.0f, plate.getY() + 1.2f, 0.7f);

        // Slot.
        const Rectangle<float> slot (cx - 3.1f, 11.0f, 6.2f, h - 22.0f);
        g.setColour (Colour (0xff040405));
        g.fillRoundedRectangle (slot, 3.0f);
        g.setColour (Colour (0x33000000));
        g.drawRoundedRectangle (slot.expanded (1.2f), 3.8f, 1.0f);

        // Detent notches on the right edge of the plate.
        for (int i = 0; i < positions; ++i)
        {
            const float y = travelY (h, (float) i / (float) (positions - 1));
            const bool cur = (i == index());
            g.setColour (Colour (0xffdedbd2).withAlpha (cur ? 0.80f : 0.30f));
            g.fillRect (plate.getRight() - 5.5f, y - 0.6f, cur ? 4.0f : 2.8f, 1.3f);
        }

        // Lever handle at current detent.
        const float t = (float) index() / (float) (positions - 1);
        const float y = travelY (h, t);
        const Rectangle<float> handle (cx - 10.5f, y - 7.5f, 21.0f, 15.0f);

        // Contact shadow + stem thickness.
        g.setColour (Colour (0x66000000));
        g.fillRoundedRectangle (handle.translated (1.0f, 4.0f), 4.2f);
        g.setColour (Colour (0xff0d0d0e));
        g.fillRoundedRectangle (cx - 4.8f, y + 4.0f, 9.6f, 8.0f, 2.5f);

        // Matte paddle body.
        g.setGradientFill (ColourGradient (body.brighter (0.10f), handle.getX(), handle.getY(),
                                           body.darker (0.18f), handle.getX(), handle.getBottom(), false));
        g.fillRoundedRectangle (handle, 4.2f);
        g.setColour (body.darker (0.62f));
        g.fillRoundedRectangle (handle.getX() + 0.8f, handle.getBottom() - 2.6f, handle.getWidth() - 1.6f, 2.8f, 2.2f);
        g.setColour (body.brighter (0.35f).withAlpha (0.55f));
        g.drawLine (handle.getX() + 3.5f, handle.getY() + 1.7f, handle.getRight() - 3.5f, handle.getY() + 1.7f, 1.0f);
        g.setColour (Colour (0x99000000));
        g.drawRoundedRectangle (handle, 4.2f, 1.0f);
        // Left/right chamfer shading for thickness.
        g.setColour (Colour (0x33000000));
        g.drawLine (handle.getX() + 1.7f, handle.getY() + 4.0f, handle.getX() + 1.7f, handle.getBottom() - 4.0f, 1.1f);
        g.setColour (Colour (0x22ffffff));
        g.drawLine (handle.getRight() - 1.8f, handle.getY() + 4.0f, handle.getRight() - 1.8f, handle.getBottom() - 4.0f, 0.8f);

        // White indicator line.
        g.setColour (Colour (0xfff2eee3));
        g.fillRoundedRectangle (cx - 6.0f, y - 1.05f, 12.0f, 2.1f, 1.0f);
    }

    void mouseDown (const MouseEvent& e) override
    {
        markEdited();
        startY = e.position.y;
        startIdx = index();
        dragging = false;
    }
    void mouseDrag (const MouseEvent& e) override
    {
        if (! dragging && std::fabs (e.position.y - startY) < 2.5f) return;
        if (! dragging) { dragging = true; att->beginGesture(); }
        const float h = (float) getHeight();
        const float pad = 9.0f, gateTop = 6.0f, gateH = h - 12.0f;
        const float t = 1.0f - jlimit (0.0f, 1.0f, (e.position.y - (gateTop + pad)) / jmax (1.0f, gateH - 2.0f * pad));
        const int idx = jlimit (0, positions - 1, (int) std::lround (t * (float) (positions - 1)));
        if (idx != index()) setIdx (idx, false);
    }
    void mouseUp (const MouseEvent& e) override
    {
        if (dragging) { att->endGesture(); dragging = false; return; }
        if (getLocalBounds().contains (e.getPosition()))
            setIdx ((startIdx + 1) % positions, true);
    }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w) override
    {
        markEdited();
        const int dir = w.deltaY > 0 ? 1 : (w.deltaY < 0 ? -1 : 0);
        if (dir != 0) setIdx ((index() + dir + positions) % positions, true);
    }
    void mouseDoubleClick (const MouseEvent&) override { resetToDefault(); }

private:
    int positions = 2;
    Colour body;
    float startY = 0.0f;
    int startIdx = 0;
    bool dragging = false;

    void setIdx (int idx, bool complete)
    {
        markEdited();
        const float actualValue = minVal() + (maxVal() - minVal()) * (float) idx / (float) (positions - 1);
        if (complete) setComplete (actualValue);
        else setDuringDrag (actualValue);
    }
};

//==============================================================================
// Raised push button: bevelled keycap with bottom lip, small status LED dot.
// Supports fixed-colour keycaps (arpeggio) and restrained dark buttons.
//==============================================================================
class Jp8Button : public Component
{
public:
    Jp8Button (Jp8Processor& p, const char* id, float targetValue, String label,
               Colour face, Colour ink, bool toggleMode = false)
        : proc (p), text (std::move (label)), faceCol (face), inkCol (ink), toggle (toggleMode), target (targetValue)
    {
        param = p.apvts.getParameter (id);
        if (param != nullptr)
        {
            att = std::make_unique<ParameterAttachment> (*param, [this] (float v)
            {
                actual = v;
                refreshActive();
                repaint();
            });
            actual = param->convertFrom0to1 (param->getValue());
            att->sendInitialUpdate();
        }
        refreshActive();
        setMouseCursor (MouseCursor::PointingHandCursor);
    }

    Jp8Button (Jp8Processor& p, String label, Colour face, Colour ink, std::function<void()> cb)
        : proc (p), text (std::move (label)), faceCol (face), inkCol (ink), onClick (std::move (cb))
    {
        setMouseCursor (MouseCursor::PointingHandCursor);
    }

    ~Jp8Button() override { att.reset(); }

    void setActive (bool a) { if (active != a) { active = a; repaint(); } }
    bool isActive() const { return active; }

    void paint (Graphics& g) override
    {
        const auto full = getLocalBounds().toFloat();
        const float press = pressed ? 1.4f : 0.0f;
        const Rectangle<float> lip (full.getX() + 1.0f, full.getY() + 4.0f, full.getWidth() - 2.0f, full.getHeight() - 4.0f);
        const Rectangle<float> r (full.getX() + 1.2f, full.getY() + 0.6f + press, full.getWidth() - 2.4f, full.getHeight() - 5.0f);
        const float round = 4.2f;

        // Drop shadow + thickness lip.
        g.setColour (Colour (0x78000000));
        g.fillRoundedRectangle (lip.translated (0.0f, 1.4f), round);
        g.setColour (pressed ? faceCol.darker (0.58f) : faceCol.darker (0.50f));
        g.fillRoundedRectangle (lip, round);
        g.setColour (Colour (0x66000000));
        g.drawRoundedRectangle (lip, round, 1.0f);

        // Raised cap face: thin top gradient for physical bevel, no glossy glare.
        g.setGradientFill (ColourGradient (faceCol.brighter (pressed ? 0.02f : 0.10f), r.getX(), r.getY(),
                                           faceCol.darker (pressed ? 0.10f : 0.05f), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, round);
        g.setColour (Colour (0x99000000));
        g.drawRoundedRectangle (r, round, 1.1f);
        g.setColour (Colours::white.withAlpha (pressed ? 0.10f : 0.20f));
        g.drawLine (r.getX() + 4.0f, r.getY() + 1.5f, r.getRight() - 4.0f, r.getY() + 1.5f, 0.9f);
        g.setColour (Colour (0x55000000));
        g.drawLine (r.getX() + 4.0f, r.getBottom() - 1.5f, r.getRight() - 4.0f, r.getBottom() - 1.5f, 0.9f);
        if (hover)
        {
            g.setColour (Colours::white.withAlpha (0.20f));
            g.drawRoundedRectangle (r.reduced (1.2f), round - 0.6f, 0.9f);
        }

        // Label with a tiny dark keyline for legibility on both dark and coloured caps.
        const float fs = jlimit (8.0f, 12.5f, r.getHeight() * 0.38f);
        const auto f = silkFont (fs, true);
        g.setFont (f);
        g.setColour (Colour (0x66000000));
        g.drawText (text, r.translated (0.0f, 1.0f).withTrimmedBottom (1.0f), Justification::centred, false);
        g.setColour (inkCol);
        g.drawText (text, r.withTrimmedBottom (1.0f), Justification::centred, false);

        // Small round status LED.
        const float lx = r.getX() + 6.2f, ly = r.getY() + 6.0f;
        g.setColour (Colour (0x88000000));
        g.fillEllipse (lx - 2.5f, ly - 2.5f, 5.0f, 5.0f);
        if (active)
        {
            g.setColour (Colour (0x88ff7a3a));
            g.fillEllipse (lx - 4.4f, ly - 4.4f, 8.8f, 8.8f);
            g.setColour (Colour (0xfff05a28));
            g.fillEllipse (lx - 2.0f, ly - 2.0f, 4.0f, 4.0f);
            g.setColour (Colour (0xffffe0c8));
            g.fillEllipse (lx - 1.0f, ly - 1.2f, 1.6f, 1.6f);
        }
        else
        {
            g.setColour (Colour (0xff151516));
            g.fillEllipse (lx - 1.9f, ly - 1.9f, 3.8f, 3.8f);
            g.setColour (Colour (0x44ffffff));
            g.drawEllipse (lx - 1.9f, ly - 1.9f, 3.8f, 3.8f, 0.7f);
        }
        juce::ignoreUnused (inkCol);
    }

    void mouseEnter (const MouseEvent&) override { hover = true; repaint(); }
    void mouseExit (const MouseEvent&) override { hover = false; pressed = false; repaint(); }
    void mouseDown (const MouseEvent&) override { pressed = true; repaint(); }
    void mouseUp (const MouseEvent& e) override
    {
        const bool was = pressed;
        pressed = false;
        repaint();
        if (was && getLocalBounds().contains (e.getPosition())) trigger();
    }

private:
    Jp8Processor& proc;
    RangedAudioParameter* param = nullptr;
    std::unique_ptr<ParameterAttachment> att;
    String text;
    Colour faceCol, inkCol;
    bool toggle = false;
    float target = 0.0f, actual = 0.0f;
    bool active = false, pressed = false, hover = false;
    std::function<void()> onClick;

    void refreshActive()
    {
        if (param == nullptr) return;
        if (toggle) setActive (actual >= 0.5f);
        else setActive (std::fabs (actual - target) < 0.5f);
    }

    void trigger()
    {
        if (onClick != nullptr) { onClick(); return; }
        if (param == nullptr) return;
        proc.setManual (true);
        const float nv = toggle ? ((actual >= 0.5f) ? 0.0f : 1.0f) : target;
        actual = nv;
        refreshActive();
        repaint();
        att->setValueAsCompleteGesture (nv);
    }
};

//==============================================================================
// Small dim red LED patch display.
//==============================================================================
class PatchDisplay : public Component
{
public:
    void setState (int patchIndex, bool manualFlag)
    {
        if (idx != patchIndex || man != manualFlag) { idx = patchIndex; man = manualFlag; repaint(); }
    }
    void setFlash (bool f) { if (flash != f) { flash = f; repaint(); } }

    void paint (Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();

        g.setColour (Colour (0x66000000));
        g.fillRoundedRectangle (r.translated (0.6f, 1.6f), 5.0f);
        g.setColour (Colour (0xff17181a));
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (Colour (0xff3b3d41));
        g.drawRoundedRectangle (r.reduced (0.6f), 5.0f, 1.1f);

        const auto glass = r.reduced (5.5f, 5.0f);
        g.setGradientFill (ColourGradient (Colour (0xff170909), glass.getX(), glass.getY(),
                                           Colour (0xff0d0606), glass.getRight(), glass.getBottom(), false));
        g.fillRoundedRectangle (glass, 3.0f);
        g.setColour (Colour (0xff35150f));
        g.drawRoundedRectangle (glass, 3.0f, 1.0f);

        const String cap = man ? "MANUAL" : (flash ? "WRITE OK" : "PATCH");
        drawText (g, cap, glass.getX(), glass.getY() + 1.5f, glass.getWidth(), 9.0f,
                  silkFont (5.6f, true), man ? Colour (0xccff8a3a) : Colour (0xaa9a4326));

        const int bank = idx / 8, prog = idx % 8;
        const float cy = glass.getCentreY() + 5.5f;
        const float dw = 14.5f, dh = 22.0f;
        const float c1 = glass.getX() + glass.getWidth() * 0.31f;
        const float c2 = glass.getX() + glass.getWidth() * 0.69f;
        drawDigit (g, man ? -1 : bank + 1, c1, cy, dw, dh, Colour (0xffe84a2a));
        drawDigit (g, man ? -1 : prog + 1, c2, cy, dw, dh, Colour (0xffe84a2a));
    }

private:
    int idx = 0;
    bool man = false, flash = false;

    static void drawDigit (Graphics& g, int digit, float cx, float cy, float w, float h, Colour col)
    {
        static const int map[10] = { 63, 6, 91, 79, 102, 109, 125, 7, 127, 111 };
        const int on = digit >= 0 && digit <= 9 ? map[digit] : 64;
        const float hw = w * 0.5f, hh = h * 0.5f, t = w * 0.24f;
        const float rr = t * 0.38f;
        struct Seg { Rectangle<float> r; int bit; };
        const Seg segs[7] = {
            { { cx - hw + t * 0.5f, cy - hh, w - t, t }, 1 },
            { { cx + hw - t, cy - hh + t * 0.55f, t, hh - t * 0.85f }, 2 },
            { { cx + hw - t, cy + t * 0.12f, t, hh - t * 0.75f }, 4 },
            { { cx - hw + t * 0.5f, cy + hh - t, w - t, t }, 8 },
            { { cx - hw, cy + t * 0.12f, t, hh - t * 0.75f }, 16 },
            { { cx - hw, cy - hh + t * 0.55f, t, hh - t * 0.85f }, 32 },
            { { cx - hw + t * 0.5f, cy - t * 0.5f, w - t, t }, 64 }
        };
        g.setColour (col.withAlpha (0.06f));
        for (const auto& s : segs) g.fillRoundedRectangle (s.r, rr);
        const Colour bright = digit < 0 ? col.withAlpha (0.55f) : col;
        g.setColour (bright.withAlpha (0.16f));
        for (const auto& s : segs) if (on & s.bit) g.fillRoundedRectangle (s.r.expanded (1.4f), rr + 1.0f);
        g.setColour (bright);
        for (const auto& s : segs) if (on & s.bit) g.fillRoundedRectangle (s.r, rr);
        g.setColour (Colour (0xffffb090).withAlpha (digit < 0 ? 0.10f : 0.26f));
        for (const auto& s : segs)
            if (on & s.bit)
                g.fillRoundedRectangle (s.r.withSizeKeepingCentre (s.r.getWidth() * 0.7f, jmax (1.0f, s.r.getHeight() * 0.4f)), rr * 0.5f);
    }
};

//==============================================================================
// Eight small round voice LEDs.
//==============================================================================
class VoiceLeds : public Component
{
public:
    void setLevels (const float* v)
    {
        bool ch = false;
        for (int i = 0; i < 8; ++i)
            if (std::fabs (lv[i] - v[i]) > 0.015f) { lv[i] = v[i]; ch = true; }
        if (ch) repaint();
    }

    void paint (Graphics& g) override
    {
        const float step = 21.5f;
        for (int i = 0; i < 8; ++i)
        {
            const float cx = 10.0f + (float) i * step, cy = 8.0f, r = 3.1f;
            const float a = jlimit (0.0f, 1.0f, lv[i]);
            g.setColour (Colour (0xff08090a));
            g.fillEllipse (cx - r - 1.2f, cy - r - 1.2f, (r + 1.2f) * 2.0f, (r + 1.2f) * 2.0f);
            g.setColour (Colour (0xff3a3c40));
            g.drawEllipse (cx - r - 1.2f, cy - r - 1.2f, (r + 1.2f) * 2.0f, (r + 1.2f) * 2.0f, 0.8f);
            if (a > 0.02f)
            {
                g.setColour (Colour (0xffff5a24).withAlpha (0.22f * a));
                g.fillEllipse (cx - r - 2.6f, cy - r - 2.6f, (r + 2.6f) * 2.0f, (r + 2.6f) * 2.0f);
            }
            g.setColour (Colour (0xff241c18).interpolatedWith (Colour (0xfff05a28), 0.15f + 0.85f * a));
            g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
            if (a > 0.3f)
            {
                g.setColour (Colour (0xccffe0c8).withAlpha (0.55f * a));
                g.fillEllipse (cx - 1.1f, cy - 1.3f, 1.8f, 1.8f);
            }
            drawText (g, String (i + 1), cx - 8.0f, cy + 5.5f, 16.0f, 9.0f, silkFont (6.2f), Colour (0xff8e8d88));
        }
    }

private:
    float lv[8] = {};
};

//==============================================================================
// Output jacks, soft power pilot, level LED strip.
//==============================================================================
class OutputBlock : public Component
{
public:
    void setLevel (float v)
    {
        if (std::fabs (v - level) > 0.012f) { level = v; repaint(); }
    }

    void paint (Graphics& g) override
    {
        silkText (g, "OUTPUT", 14.0f, 8.0f, 90.0f, 14.0f, 9.6f, true, cSilk, Justification::centredLeft, 0.08f);

        // Level meter.
        silkText (g, "LEVEL", 14.0f, 31.0f, 62.0f, 12.0f, 7.6f, false, cSilkDim, Justification::centredLeft);
        const int lit = jlimit (0, 5, (int) std::ceil (level * 5.0f - 0.05f));
        for (int i = 0; i < 5; ++i)
        {
            const float cx = 18.0f + (float) i * 13.0f, cy = 55.0f, r = 2.7f;
            g.setColour (Colour (0xff08090a));
            g.fillEllipse (cx - r - 1.0f, cy - r - 1.0f, (r + 1.0f) * 2.0f, (r + 1.0f) * 2.0f);
            const bool on = i < lit;
            if (on)
            {
                g.setColour (Colour (0x99ff6a32));
                g.fillEllipse (cx - r - 2.0f, cy - r - 2.0f, (r + 2.0f) * 2.0f, (r + 2.0f) * 2.0f);
            }
            g.setColour (on ? Colour (0xfff25a2a) : Colour (0xff2a201b));
            g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
            if (on) { g.setColour (Colour (0xbbffe2cc)); g.fillEllipse (cx - 1.0f, cy - 1.1f, 1.5f, 1.5f); }
        }
        silkText (g, "PHONES", 88.0f, 88.0f, 66.0f, 12.0f, 8.0f, true, cSilk);
        silkText (g, "MAIN OUT", 156.0f, 88.0f, 76.0f, 12.0f, 8.0f, true, cSilk);
        drawJack (g, 121.0f, 68.0f, 12.5f);
        drawJack (g, 194.0f, 68.0f, 12.5f);

        // Soft power pilot LED.
        const float px = 274.0f, py = 50.0f;
        g.setColour (Colour (0x66ff602e));
        g.fillEllipse (px - 6.5f, py - 6.5f, 13.0f, 13.0f);
        g.setColour (Colour (0xff0a0808));
        g.fillEllipse (px - 4.3f, py - 4.3f, 8.6f, 8.6f);
        g.setColour (Colour (0xffe24a24));
        g.fillEllipse (px - 3.0f, py - 3.0f, 6.0f, 6.0f);
        g.setColour (Colour (0xccffd8c0));
        g.fillEllipse (px - 1.3f, py - 1.6f, 2.1f, 2.1f);
        silkText (g, "POWER", 248.0f, 60.0f, 52.0f, 12.0f, 7.4f, true, cSilkDim);
    }

private:
    float level = 0.0f;
};

//==============================================================================
// 49-key keybed: warm ivory naturals, deep brown-black sharps, physical gaps.
// Pressed keys still glow with ENV-2 brightness and LFO hue.
//==============================================================================
class KeyboardComponent : public Component, private Timer
{
public:
    explicit KeyboardComponent (Jp8Processor& p) : proc (p) { startTimerHz (60); }
    ~KeyboardComponent() override { stopTimer(); }

    void resized() override { build(); }

    void paint (Graphics& g) override
    {
        build();
        const float w = (float) getWidth(), h = (float) getHeight();

        // Keybed chassis recess.
        g.setGradientFill (ColourGradient (Colour (0xff141414), 0.0f, 0.0f,
                                           Colour (0xff0a0a0b), 0.0f, h, false));
        g.fillRoundedRectangle (0.0f, 0.0f, w, h, 6.0f);
        g.setColour (Colour (0xff34363a));
        g.drawRoundedRectangle (0.5f, 0.5f, w - 1.0f, h - 1.0f, 6.0f, 1.0f);
        g.setColour (Colour (0xff050506));
        g.fillRoundedRectangle (keyX0 - 2.0f, keyY0 - 3.0f, keyW + 4.0f, keyH + 5.0f, 2.5f);

        // White keys.
        for (const auto& k : whites)
        {
            const float e = keyEnvFor (k.note);
            const Rectangle<float> r = k.rect.reduced (0.55f, 0.0f);
            Colour top (0xffefe6cf), bot (0xffe0d4b7);
            if (e > 0.0015f)
            {
                const Colour lit = lfoColour (0.48f + 0.52f * e);
                const float mix = jlimit (0.0f, 0.92f, e * 1.35f);
                top = top.interpolatedWith (lit, mix);
                bot = bot.interpolatedWith (lit.darker (0.12f), mix);
            }
            g.setGradientFill (ColourGradient (top, r.getX(), r.getY(), bot, r.getX(), r.getBottom(), false));
            g.fillRoundedRectangle (r, 1.2f);
            // Front lip thickness.
            g.setColour (Colour (0xffcbbd9d));
            g.fillRect (r.getX() + 0.8f, r.getBottom() - 3.4f, r.getWidth() - 1.6f, 2.6f);
            g.setColour (Colour (0xfff8f1df).withAlpha (0.55f));
            g.drawLine (r.getX() + 1.0f, r.getY() + 0.8f, r.getRight() - 1.0f, r.getY() + 0.8f, 0.7f);
            g.setColour (Colour (0xff3b3327).withAlpha (0.85f));
            g.drawRoundedRectangle (r, 1.2f, 1.0f);
        }

        // Black keys, with shadow / thickness.
        for (const auto& k : blacks)
        {
            const float e = keyEnvFor (k.note);
            const Rectangle<float> r = k.rect;
            g.setColour (Colour (0x77000000));
            g.fillRoundedRectangle (r.translated (1.8f, 2.4f), 2.4f);
            Colour top (0xff2a231d), bot (0xff14110e);
            if (e > 0.0015f)
            {
                const Colour lit = lfoColour (0.34f + 0.66f * e);
                const float mix = jlimit (0.0f, 0.95f, e * 1.4f);
                top = top.interpolatedWith (lit, mix);
                bot = bot.interpolatedWith (lit.darker (0.18f), mix);
            }
            g.setGradientFill (ColourGradient (top, r.getX(), r.getY(), bot, r.getX(), r.getBottom(), false));
            g.fillRoundedRectangle (r, 2.3f);
            // Front face + upper highlight.
            g.setColour (Colour (0xff0d0b09));
            g.fillRoundedRectangle (r.getX() + 1.0f, r.getBottom() - 5.0f, r.getWidth() - 2.0f, 4.2f, 1.6f);
            g.setColour (Colour (0x33ffeedd));
            g.drawLine (r.getX() + 2.2f, r.getY() + 1.2f, r.getRight() - 2.2f, r.getY() + 1.2f, 0.8f);
            g.setColour (Colour (0xdd050505));
            g.drawRoundedRectangle (r, 2.3f, 1.0f);
            if (e > 0.04f)
            {
                g.setColour (lfoColour (0.66f + 0.34f * e).withAlpha (0.25f + 0.6f * e));
                g.drawRoundedRectangle (r.reduced (1.3f), 1.5f, 1.0f);
            }
        }

        // Red felt strip along the key backs.
        g.setColour (Colour (0xff8f2c22));
        g.fillRect (keyX0, keyY0 - 3.0f, keyW, 3.0f);
        g.setColour (Colour (0xff4d1511));
        g.fillRect (keyX0, keyY0 - 0.8f, keyW, 0.8f);
    }

    void mouseDown (const MouseEvent& e) override { press (noteAt (e.position)); }
    void mouseDrag (const MouseEvent& e) override
    {
        const int n = noteAt (e.position);
        if (n != curNote) { release(); press (n); }
    }
    void mouseUp (const MouseEvent&) override { release(); }

private:
    struct Key { int note; Rectangle<float> rect; };
    Jp8Processor& proc;
    std::vector<Key> whites, blacks;
    int curNote = -1;
    float keyX0 = 12.0f, keyY0 = 10.0f, keyW = 100.0f, keyH = 100.0f;
    float env[128] = {};
    float lfo = 0.0f;

    static bool isBlackNote (int n)
    {
        const int pc = n % 12;
        return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
    }

    float keyEnvFor (int note) const
    {
        return (note >= 0 && note < 128) ? jlimit (0.0f, 1.0f, proc.uiKeyEnv (note)) : 0.0f;
    }

    Colour lfoColour (float brightness) const
    {
        const float hue = 0.5f + 0.5f * jlimit (-1.0f, 1.0f, proc.uiLfo());
        return Colour::fromHSV (hue, 0.72f, jlimit (0.0f, 1.0f, brightness), 1.0f);
    }

    void tick()
    {
        bool changed = false, any = false;
        for (int n = 36; n <= 84; ++n)
        {
            const float e = proc.uiKeyEnv (n);
            if (std::abs (e - env[n]) > 0.003f) { env[n] = e; changed = true; }
            if (env[n] > 0.0015f) any = true;
        }
        if (any) { lfo = proc.uiLfo(); changed = true; }
        if (changed) repaint();
    }
    void timerCallback() override { tick(); }

    void build()
    {
        whites.clear();
        blacks.clear();
        const float w = (float) getWidth(), h = (float) getHeight();
        if (w < 10.0f || h < 20.0f) return;
        const float cheek = 13.0f;
        keyX0 = cheek;
        keyY0 = 10.0f;
        keyW = jmax (100.0f, w - 2.0f * cheek);
        keyH = jmax (30.0f, h - keyY0 - 4.0f);

        int numWhite = 0;
        for (int n = 36; n <= 84; ++n) if (! isBlackNote (n)) ++numWhite;
        const float ww = keyW / (float) numWhite;

        int wi = 0;
        for (int n = 36; n <= 84; ++n)
        {
            if (isBlackNote (n)) continue;
            const Rectangle<float> r (keyX0 + (float) wi * ww, keyY0, ww, keyH);
            whites.push_back ({ n, r });
            if (n + 1 <= 84 && isBlackNote (n + 1))
            {
                const float bw = ww * 0.60f;
                blacks.push_back ({ n + 1, Rectangle<float> (r.getRight() - bw * 0.5f, keyY0, bw, keyH * 0.61f) });
            }
            ++wi;
        }
    }

    int noteAt (Point<float> p)
    {
        build();
        for (const auto& k : blacks) if (k.rect.contains (p)) return k.note;
        for (const auto& k : whites) if (k.rect.contains (p)) return k.note;
        return -1;
    }
    void press (int n)
    {
        if (n < 0) return;
        curNote = n;
        proc.uiNoteOn (n);
        repaint();
    }
    void release()
    {
        if (curNote >= 0)
        {
            proc.uiNoteOff (curNote);
            curNote = -1;
            repaint();
        }
    }
};

//==============================================================================
struct Jp8Editor::Impl
{
    Jp8Editor& ed;
    Jp8Processor& proc;
    OwnedArray<Component> owned;
    std::vector<std::pair<Component*, Rectangle<float>>> placed;

    Array<Jp8Button*> bankBtns, progBtns;
    Jp8Button* manualBtn = nullptr;
    Jp8Button* writeBtn = nullptr;
    PatchDisplay* display = nullptr;
    VoiceLeds* leds = nullptr;
    OutputBlock* output = nullptr;
    KeyboardComponent* keys = nullptr;

    Image panelTex, stripTex;
    int selectedBank = 0, lastCur = -999, flash = 0;
    bool lastManual = false;

    Impl (Jp8Editor& e, Jp8Processor& p) : ed (e), proc (p)
    {
        build();
    }

    // ---- construction helpers ----
    Jp8Knob* addKnob (const char* id, float cx, float cy, float diam)
    {
        auto* c = new Jp8Knob (proc, id, diam);
        owned.add (c);
        ed.addAndMakeVisible (c);
        const float box = diam + 24.0f;
        placed.push_back ({ c, { cx - box * 0.5f, cy - box * 0.5f, box, box } });
        return c;
    }

    Jp8Lever* addLever (const char* id, int positions, float cx, float cy, float height,
                        Colour col = cLeverOrange)
    {
        auto* c = new Jp8Lever (proc, id, positions, col);
        owned.add (c);
        ed.addAndMakeVisible (c);
        placed.push_back ({ c, { cx - 17.0f, cy - height * 0.5f, 34.0f, height } });
        return c;
    }

    Jp8Button* addChoice (const char* id, float target, const String& s, Colour face, Colour ink,
                          float x, float y, float w, float h, bool toggle = false)
    {
        auto* c = new Jp8Button (proc, id, target, s, face, ink, toggle);
        owned.add (c);
        ed.addAndMakeVisible (c);
        placed.push_back ({ c, { x, y, w, h } });
        return c;
    }

    Jp8Button* addFree (const String& s, Colour face, Colour ink, float x, float y, float w, float h,
                        std::function<void()> cb)
    {
        auto* c = new Jp8Button (proc, s, face, ink, std::move (cb));
        owned.add (c);
        ed.addAndMakeVisible (c);
        placed.push_back ({ c, { x, y, w, h } });
        return c;
    }

    static float leverY (float cy, float H, int idx, int pos)
    {
        return cy - H * 0.5f + Jp8Lever::travelY (H, (float) idx / (float) (pos - 1));
    }

    void build()
    {
        panelTex = makeGrainTexture ((int) (kDesW - 20.0f), (int) kPanelH, cPanelBase, 10.0f, 0x4a5038);
        stripTex = makeGrainTexture ((int) (kDesW - 20.0f), (int) kStripH, cStripBase, 9.0f, 0x51ed27);

        // ================= MAIN PANEL CONTROLS =================
        // MASTER
        addKnob (ids::volume, 102.0f, 140.0f, 64.0f);
        addKnob (ids::balance, 102.0f, 264.0f, 48.0f);
        addKnob (ids::masterTune, 102.0f, 384.0f, 46.0f);

        // LFO
        addKnob (ids::lfoRate, 236.0f, 158.0f, 50.0f);
        addLever (ids::lfoWave, 4, 310.0f, 166.0f, 72.0f);
        addLever (ids::lfoDelay, 4, 236.0f, 310.0f, 76.0f);

        // VCO MODULATOR
        addKnob (ids::vcoModLfo, 388.0f, 154.0f, 42.0f);
        addKnob (ids::vcoModEnv, 446.0f, 154.0f, 42.0f);
        addLever (ids::vcoModDest, 3, 534.0f, 162.0f, 68.0f);
        addKnob (ids::pwmAmount, 388.0f, 306.0f, 42.0f);
        addLever (ids::pwmSource, 3, 534.0f, 306.0f, 68.0f);
        addKnob (ids::crossMod, 540.0f, 414.0f, 40.0f);

        // VCO-1
        addLever (ids::vco1Range, 4, 620.0f, 204.0f, 88.0f);
        addLever (ids::vco1Wave, 4, 700.0f, 204.0f, 88.0f);

        // VCO-2
        addLever (ids::vco2Range, 4, 760.0f, 196.0f, 84.0f);
        addKnob (ids::vco2Fine, 850.0f, 172.0f, 44.0f);
        addLever (ids::vco2Wave, 4, 918.0f, 196.0f, 84.0f);
        addLever (ids::vco2Sync, 2, 762.0f, 318.0f, 58.0f);
        addLever (ids::vco2LowFreq, 2, 824.0f, 318.0f, 58.0f);
        addKnob (ids::sourceMix, 910.0f, 316.0f, 40.0f);

        // HPF
        addLever (ids::hpfCutoff, 5, 1000.0f, 238.0f, 110.0f);

        // VCF
        addKnob (ids::vcfCutoff, 1124.0f, 158.0f, 78.0f);
        addKnob (ids::vcfRes, 1234.0f, 152.0f, 64.0f);
        addKnob (ids::vcfEnvAmt, 1108.0f, 308.0f, 38.0f);
        addKnob (ids::vcfLfoAmt, 1164.0f, 308.0f, 38.0f);
        addKnob (ids::vcfKbd, 1220.0f, 308.0f, 38.0f);
        addLever (ids::vcfSlope, 2, 1280.0f, 314.0f, 60.0f);
        addLever (ids::vcfEnvSel, 2, 1346.0f, 314.0f, 60.0f);

        // VCA
        addKnob (ids::vcaLevel, 1444.0f, 162.0f, 58.0f);
        addKnob (ids::vcaLfoAmt, 1444.0f, 306.0f, 42.0f);

        // ENV-1
        const float env1X[4] = { 1544.0f, 1594.0f, 1644.0f, 1694.0f };
        addKnob (ids::env1A, env1X[0], 160.0f, 36.0f);
        addKnob (ids::env1D, env1X[1], 160.0f, 36.0f);
        addKnob (ids::env1S, env1X[2], 160.0f, 36.0f);
        addKnob (ids::env1R, env1X[3], 160.0f, 36.0f);
        addLever (ids::env1Kbd, 2, 1560.0f, 336.0f, 60.0f);
        addLever (ids::env1Polarity, 2, 1660.0f, 336.0f, 60.0f);

        // ENV-2
        const float env2X[4] = { 1758.0f, 1808.0f, 1858.0f, 1908.0f };
        addKnob (ids::env2A, env2X[0], 160.0f, 36.0f);
        addKnob (ids::env2D, env2X[1], 160.0f, 36.0f);
        addKnob (ids::env2S, env2X[2], 160.0f, 36.0f);
        addKnob (ids::env2R, env2X[3], 160.0f, 36.0f);
        addLever (ids::env2Kbd, 2, 1790.0f, 336.0f, 60.0f);

        // ================= LOWER STRIP =================
        const Colour btnDark (0xff2c2d30);
        const Colour btnInk (0xffe6e1d3);
        const Colour arpCols[8] = {
            Colour (0xffe6d68f), Colour (0xffedd05a), Colour (0xffdca360), Colour (0xffc47836),
            Colour (0xffc25a34), Colour (0xffab332d), Colour (0xff88262a), Colour (0xff5c1f27) };
        static const char* const arpLabels[8] = { "1", "2", "3", "4", "UP", "DOWN", "U/D", "RND" };
        for (int i = 0; i < 8; ++i)
        {
            const float x = (i < 4) ? (28.0f + (float) i * 48.0f) : (226.0f + (float) (i - 4) * 48.0f);
            const Colour ink = (i >= 4) ? Colour (0xfff1e9dc) : Colour (0xff221d12);
            if (i < 4) addChoice (ids::arpRange, (float) (i + 1), arpLabels[i], arpCols[i], ink, x, 584.0f, 42.0f, 40.0f);
            else       addChoice (ids::arpMode, (float) (i - 3), arpLabels[i], arpCols[i], ink, x, 584.0f, 42.0f, 40.0f);
        }
        addKnob (ids::arpRate, 474.0f, 608.0f, 46.0f);

        // Assign mode (restrained dark caps, light legends).
        addChoice (ids::assignMode, 0.0f, "SOLO",   Colour (0xff2e2e30), btnInk, 540.0f, 568.0f, 56.0f, 30.0f);
        addChoice (ids::assignMode, 1.0f, "UNISON", Colour (0xff2c302d), btnInk, 601.0f, 568.0f, 56.0f, 30.0f);
        addChoice (ids::assignMode, 2.0f, "POLY-1", Colour (0xff2b2d32), btnInk, 662.0f, 568.0f, 56.0f, 30.0f);
        addChoice (ids::assignMode, 3.0f, "POLY-2", Colour (0xff292c32), btnInk, 723.0f, 568.0f, 56.0f, 30.0f);
        addChoice (ids::keyHold, 1.0f, "HOLD", Colour (0xff2e2f2e), btnInk, 540.0f, 606.0f, 56.0f, 28.0f, true);
        addChoice (ids::portamentoOn, 1.0f, "PORTA", Colour (0xff2e2e30), btnInk, 601.0f, 606.0f, 56.0f, 28.0f, true);
        addKnob (ids::portamentoTime, 716.0f, 648.0f, 42.0f);

        // Patch section.
        display = new PatchDisplay();
        owned.add (display);
        ed.addAndMakeVisible (display);
        placed.push_back ({ display, { 816.0f, 566.0f, 112.0f, 50.0f } });

        writeBtn = addFree ("WRITE", btnDark, btnInk, 938.0f, 568.0f, 58.0f, 23.0f, [this]
        {
            proc.writePatch();
            flash = 12;
            syncState();
        });
        manualBtn = addFree ("MANUAL", btnDark, btnInk, 938.0f, 596.0f, 58.0f, 23.0f, [this]
        {
            proc.setManual (true);
            syncState();
        });

        for (int i = 0; i < 8; ++i)
        {
            const float bx = 1010.0f + (float) i * 41.0f;
            auto* pb = addFree (String (i + 1), btnDark, btnInk, bx, 564.0f, 36.0f, 30.0f, [this, i]
            {
                proc.loadPatch (selectedBank * 8 + i);
                syncState();
            });
            progBtns.add (pb);
            auto* bb = addFree (String::charToString ((juce::juce_wchar) ('A' + i)), btnDark, btnInk,
                                bx, 602.0f, 36.0f, 30.0f, [this, i]
            {
                selectedBank = i;
                syncState();
            });
            bankBtns.add (bb);
        }

        // Voice LEDs.
        leds = new VoiceLeds();
        owned.add (leds);
        ed.addAndMakeVisible (leds);
        placed.push_back ({ leds, { 1378.0f, 564.0f, 180.0f, 24.0f } });

        // Output block (jacks, level, pilot).
        output = new OutputBlock();
        owned.add (output);
        ed.addAndMakeVisible (output);
        placed.push_back ({ output, { 1578.0f, 540.0f, 364.0f, 154.0f } });

        // Keyboard.
        keys = new KeyboardComponent (proc);
        owned.add (keys);
        ed.addAndMakeVisible (keys);
        placed.push_back ({ keys, { 12.0f, 712.0f, kDesW - 24.0f, 128.0f } });

        lastCur = proc.getCurrentPatchIndex();
        selectedBank = lastCur / 8;
        syncState();
    }

    void syncState()
    {
        const int cur = proc.getCurrentPatchIndex();
        const bool man = proc.isManual();
        const bool curChanged = cur != lastCur;
        if (curChanged) { lastCur = cur; if (! man) selectedBank = cur / 8; }

        for (int i = 0; i < 8; ++i)
        {
            if (auto* b = bankBtns[i]) b->setActive (i == selectedBank);
            if (auto* b = progBtns[i]) b->setActive (cur == selectedBank * 8 + i);
        }
        if (manualBtn) manualBtn->setActive (man);
        if (writeBtn) writeBtn->setActive (flash > 0);
        if (display) { display->setState (cur, man); display->setFlash (flash > 0); }
        if (flash > 0) --flash;

        float lv[8];
        float mx = 0.0f;
        for (int i = 0; i < 8; ++i) { lv[i] = proc.uiVoiceLed (i); mx = jmax (mx, lv[i]); }
        if (leds) leds->setLevels (lv);
        if (output) output->setLevel (mx);

        if (curChanged || man != lastManual)
        {
            lastManual = man;
            ed.repaint();
        }
    }

    void resized (int W, int H)
    {
        const float s = (float) W / kDesW;
        for (auto& pl : placed)
            pl.first->setBounds (roundToInt (pl.second.getX() * s),
                                 roundToInt (pl.second.getY() * s),
                                 jmax (1, roundToInt (pl.second.getWidth() * s)),
                                 jmax (1, roundToInt (pl.second.getHeight() * s)));
        juce::ignoreUnused (H);
    }

    //==========================================================================
    void paint (Graphics& g)
    {
        g.fillAll (cChassis);
        const float s = (float) ed.getWidth() / kDesW;
        const Graphics::ScopedSaveState ss (g);
        g.addTransform (AffineTransform::scale (s));
        paintAll (g);
    }

    void paintAll (Graphics& g)
    {
        paintChassis (g);
        paintMainPanel (g);
        paintLowerStrip (g);
        paintFooter (g);
    }

    void paintChassis (Graphics& g)
    {
        g.setGradientFill (ColourGradient (Colour (0xff151619), 0.0f, 0.0f,
                                           Colour (0xff090a0b), 0.0f, kDesH, false));
        g.fillRect (0.0f, 0.0f, kDesW, kDesH);

        // Top bezel.
        g.setGradientFill (ColourGradient (Colour (0xff17181b), 0.0f, 0.0f,
                                           Colour (0xff0f1012), 0.0f, 40.0f, false));
        g.fillRect (0.0f, 0.0f, kDesW, 40.0f);
        g.setColour (Colour (0xff35373b));
        g.fillRect (0.0f, 39.0f, kDesW, 1.0f);
        g.setColour (Colour (0xff060607));
        g.fillRect (0.0f, 40.0f, kDesW, 2.0f);

        // Small corner nameplate, not a hero logotype.
        const Rectangle<float> plate (1748.0f, 7.0f, 190.0f, 26.0f);
        g.setColour (Colour (0xff1c1d20));
        g.fillRoundedRectangle (plate, 3.5f);
        g.setColour (Colour (0xff4c4e52));
        g.drawRoundedRectangle (plate, 3.5f, 1.0f);
        g.setColour (Colour (0x22ffffff));
        g.drawLine (plate.getX() + 4.0f, plate.getY() + 1.3f, plate.getRight() - 4.0f, plate.getY() + 1.3f, 0.7f);
        drawText (g, "JUPITER-8", plate.getX(), plate.getY() + 1.0f, plate.getWidth(), 22.0f,
                  logoPlateFont (16.0f), Colour (0xffe8e4d9));
        drawText (g, "PROGRAMMABLE POLYPHONIC SYNTHESIZER", 1488.0f, 15.0f, 248.0f, 10.0f,
                  silkFont (5.8f, false), Colour (0xff7c7d7d), Justification::centredRight);
    }

    void paintPanelSurface (Graphics& g, const Image& tex, Rectangle<float> r)
    {
        Path clip;
        clip.addRoundedRectangle (r, 8.0f);
        {
            const Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (clip);
            g.drawImageAt (tex, (int) r.getX(), (int) r.getY());
            // Subtle ambient falloff: slightly lighter top, darker lower edge.
            g.setGradientFill (ColourGradient (Colour (0x14ffffff), r.getX(), r.getY(),
                                               Colour (0x24000000), r.getX(), r.getBottom(), false));
            g.fillRect (r);
            g.setGradientFill (ColourGradient (Colour (0x00000000), r.getX(), r.getY(),
                                               Colour (0x26000000), r.getX(), r.getY() + 26.0f, false));
            g.fillRect (r);
        }
        // Machined edge bevel: highlight on top/left, shadow on bottom/right.
        g.setColour (Colour (0x33000000));
        g.fillRoundedRectangle (r.getX() + 2.0f, r.getY() + 3.0f, r.getWidth() - 2.0f, r.getHeight() - 2.0f, 8.0f);
        // Re-fill interior cleanly above shadow edge only at border; clip again to interior.
        {
            const Graphics::ScopedSaveState ss (g);
            Path inner;
            inner.addRoundedRectangle (r.reduced (1.0f), 7.5f);
            g.reduceClipRegion (inner);
            g.setColour (Colour (0xff3f4145));
            g.drawRoundedRectangle (r.reduced (0.7f), 8.0f, 1.2f);
            g.setColour (Colour (0x24ffffff));
            g.drawLine (r.getX() + 9.0f, r.getY() + 1.5f, r.getRight() - 9.0f, r.getY() + 1.5f, 1.0f);
            g.setColour (Colour (0x66000000));
            g.drawLine (r.getX() + 9.0f, r.getBottom() - 1.6f, r.getRight() - 9.0f, r.getBottom() - 1.6f, 1.2f);
        }
    }

    void sectionTitle (Graphics& g, const String& name, float x, float w)
    {
        silkText (g, name, x + 12.0f, 52.5f, w - 20.0f, 18.0f, 12.2f, true, cSilk,
                  Justification::centredLeft, 0.10f);
    }

    void divider (Graphics& g, float x)
    {
        g.setColour (Colour (0x26000000));
        g.fillRect (x + 0.7f, 82.0f, 1.0f, 424.0f);
        g.setColour (Colour (0x16ffffff));
        g.fillRect (x, 82.0f, 1.0f, 424.0f);
        g.setColour (Colour (0xff46484b));
        g.fillRect (x - 0.5f, 82.0f, 1.0f, 10.0f);
    }

    void knobLabel (Graphics& g, const String& s, float cx, float y, float w = 90.0f, float fs = 8.4f,
                    bool bold = true, float alpha = 0.94f)
    {
        silkText (g, s, cx - w * 0.5f, y, w, 13.0f, fs, bold, cSilk.withAlpha (alpha));
    }

    void detentLabels (Graphics& g, float cx, float cy, float H, int positions,
                       const StringArray& topToBottom, float x, float w = 38.0f, float fs = 7.2f)
    {
        for (int row = 0; row < positions; ++row)
        {
            const int idx = positions - 1 - row;
            const float y = leverY (cy, H, idx, positions);
            silkText (g, topToBottom[row], x, y - 6.0f, w, 12.0f, fs, true, cSilk.withAlpha (0.80f),
                      Justification::centredLeft);
        }
    }

    void waveDetents (Graphics& g, float cx, float cy, float H, int positions,
                      const int* glyphBottomToTop, float gx, float gw = 12.0f)
    {
        for (int idx = 0; idx < positions; ++idx)
        {
            const float y = leverY (cy, H, idx, positions);
            drawWaveGlyph (g, glyphBottomToTop[idx], gx, y, gw, gw * 0.72f, cSilk.withAlpha (0.84f));
        }
    }

    void paintMainPanel (Graphics& g)
    {
        const Rectangle<float> panel (10.0f, kPanelY, kDesW - 20.0f, kPanelH);
        paintPanelSurface (g, panelTex, panel);

        // Corner screws.
        drawScrew (g, 20.0f, 51.0f); drawScrew (g, 1940.0f, 51.0f);
        drawScrew (g, 20.0f, 511.0f); drawScrew (g, 1940.0f, 511.0f);

        // Section titles + fine dividers (no colour blocks).
        sectionTitle (g, "MASTER", S0, S1 - S0);
        sectionTitle (g, "LFO", S1, S2 - S1);
        sectionTitle (g, "VCO MODULATOR", S2, S3 - S2);
        sectionTitle (g, "VCO-1", S3, S4 - S3);
        sectionTitle (g, "VCO-2", S4, S5 - S4);
        sectionTitle (g, "HPF", S5, S6 - S5);
        sectionTitle (g, "VCF", S6, S7 - S6);
        sectionTitle (g, "VCA", S7, S8 - S7);
        sectionTitle (g, "ENV-1", S8, S9 - S8);
        sectionTitle (g, "ENV-2", S9, S10 - S9);
        divider (g, S1); divider (g, S2); divider (g, S3); divider (g, S4); divider (g, S5);
        divider (g, S6); divider (g, S7); divider (g, S8); divider (g, S9);

        // ---- MASTER ----
        knobLabel (g, "VOLUME", 102.0f, 180.0f, 114.0f, 11.6f);
        knobLabel (g, "BALANCE", 102.0f, 298.0f, 114.0f, 10.4f);
        silkText (g, "L", 58.0f, 256.0f, 16.0f, 13.0f, 8.2f, true, cSilkDim);
        silkText (g, "R", 130.0f, 256.0f, 16.0f, 13.0f, 8.2f, true, cSilkDim);
        knobLabel (g, "MASTER TUNE", 102.0f, 418.0f, 140.0f, 10.4f);
        silkText (g, "-", 60.0f, 376.0f, 16.0f, 13.0f, 9.2f, true, cSilkDim);
        silkText (g, "+", 128.0f, 376.0f, 16.0f, 13.0f, 9.2f, true, cSilkDim);

        // ---- LFO ----
        knobLabel (g, "RATE", 236.0f, 192.0f, 80.0f, 10.4f);
        silkText (g, "0.05 - 40 Hz", 196.0f, 208.0f, 80.0f, 12.0f, 7.2f, false, cSilkDim.withAlpha (0.88f));
        silkText (g, "WAVE FORM", 264.0f, 91.0f, 86.0f, 14.0f, 9.2f, true, cSilk);
        static const int lfoGlyphs[4] = { 0, 1, 3, 5 }; // bottom to top: sine, saw, square, noise
        waveDetents (g, 310.0f, 166.0f, 72.0f, 4, lfoGlyphs, 337.5f, 13.0f);
        silkText (g, "DELAY TIME", 192.0f, 250.0f, 104.0f, 14.0f, 9.6f, true, cSilk);
        detentLabels (g, 236.0f, 310.0f, 76.0f, 4, { "3", "2", "1", "OFF" }, 256.0f, 34.0f, 9.0f);
        silkText (g, "VR1  VR2", S1 + 12.0f, 488.0f, 70.0f, 10.0f, 6.2f, false, cSilk.withAlpha (0.42f), Justification::centredLeft);

        // ---- VCO MODULATOR ----
        knobLabel (g, "FREQ MOD", 414.0f, 89.0f, 112.0f, 10.2f);
        knobLabel (g, "LFO", 388.0f, 180.0f, 58.0f, 9.2f, true, 0.92f);
        knobLabel (g, "ENV", 446.0f, 180.0f, 58.0f, 9.2f, true, 0.92f);
        silkText (g, "DEST", 500.0f, 90.0f, 64.0f, 14.0f, 9.6f, true, cSilk);
        detentLabels (g, 534.0f, 162.0f, 68.0f, 3, { "VCO-2", "BOTH", "VCO-1" }, 553.0f, 34.0f, 8.2f);
        g.setColour (Colour (0x1cffffff)); g.fillRect (362.0f, 220.0f, 214.0f, 1.0f);
        g.setColour (Colour (0x40000000)); g.fillRect (362.0f, 221.0f, 214.0f, 1.0f);
        knobLabel (g, "PWM", 388.0f, 236.0f, 68.0f, 10.2f);
        knobLabel (g, "AMOUNT", 388.0f, 342.0f, 70.0f, 8.8f, true, 0.88f);
        silkText (g, "SRC", 500.0f, 236.0f, 64.0f, 14.0f, 9.6f, true, cSilk);
        detentLabels (g, 534.0f, 306.0f, 68.0f, 3, { "ENV-1", "MANUAL", "LFO" }, 553.0f, 33.0f, 7.5f);
        knobLabel (g, "CROSS MOD", 540.0f, 374.0f, 96.0f, 9.2f);

        // ---- VCO-1 ----
        silkText (g, "RANGE", 584.0f, 107.0f, 72.0f, 14.0f, 9.6f, true, cSilk);
        detentLabels (g, 620.0f, 204.0f, 88.0f, 4, { "2'", "4'", "8'", "16'" }, 638.0f, 38.0f, 10.0f);
        silkText (g, "WAVEFORM", 660.0f, 107.0f, 82.0f, 14.0f, 9.0f, true, cSilk);
        static const int v1Glyphs[4] = { 4, 1, 2, 3 }; // TRI, SAW, PULSE, SQUARE
        waveDetents (g, 700.0f, 204.0f, 88.0f, 4, v1Glyphs, 726.0f, 14.0f);
        silkText (g, "3046 EXPO PAIR", 598.0f, 488.0f, 100.0f, 10.0f, 6.2f, false, cSilk.withAlpha (0.40f), Justification::centredLeft);

        // ---- VCO-2 ----
        silkText (g, "RANGE", 740.0f, 107.0f, 64.0f, 14.0f, 9.6f, true, cSilk);
        detentLabels (g, 760.0f, 196.0f, 84.0f, 4, { "2'", "4'", "8'", "16'" }, 778.0f, 36.0f, 9.4f);
        knobLabel (g, "FINE TUNE", 850.0f, 208.0f, 84.0f, 9.6f);
        silkText (g, "WAVEFORM", 866.0f, 107.0f, 96.0f, 14.0f, 9.0f, true, cSilk);
        static const int v2Glyphs[4] = { 0, 1, 2, 5 }; // SINE, SAW, PULSE, NOISE
        waveDetents (g, 918.0f, 196.0f, 84.0f, 4, v2Glyphs, 944.0f, 14.0f);
        g.setColour (Colour (0x1cffffff)); g.fillRect (750.0f, 252.0f, 200.0f, 1.0f);
        g.setColour (Colour (0x40000000)); g.fillRect (750.0f, 253.0f, 200.0f, 1.0f);
        silkText (g, "SYNC", 734.0f, 267.0f, 60.0f, 14.0f, 9.4f, true, cSilk);
        detentLabels (g, 762.0f, 318.0f, 58.0f, 2, { "ON", "OFF" }, 780.0f, 32.0f, 8.8f);
        silkText (g, "LO FREQ", 786.0f, 267.0f, 76.0f, 14.0f, 9.2f, true, cSilk);
        detentLabels (g, 824.0f, 318.0f, 58.0f, 2, { "LOW", "NORM" }, 842.0f, 34.0f, 8.2f);
        silkText (g, "SOURCE MIX", 846.0f, 267.0f, 116.0f, 14.0f, 9.4f, true, cSilk);
        silkText (g, "VCO-1", 858.0f, 350.0f, 44.0f, 13.0f, 8.0f, false, cSilkDim, Justification::centredRight);
        silkText (g, "VCO-2", 914.0f, 350.0f, 44.0f, 13.0f, 8.0f, false, cSilkDim, Justification::centredLeft);
        silkText (g, "3046 / SYNC", 750.0f, 488.0f, 90.0f, 10.0f, 6.2f, false, cSilk.withAlpha (0.40f), Justification::centredLeft);

        // ---- HPF ----
        silkText (g, "CUT OFF", 958.0f, 107.0f, 84.0f, 14.0f, 10.2f, true, cSilk);
        detentLabels (g, 1000.0f, 238.0f, 110.0f, 5, { "4", "3", "2", "1", "OFF" }, 1022.0f, 36.0f, 9.6f);
        silkText (g, "VR10", 972.0f, 128.0f, 56.0f, 10.0f, 7.2f, false, cSilk.withAlpha (0.66f));
        silkText (g, "26A / TR19A", 972.0f, 488.0f, 88.0f, 10.0f, 6.2f, false, cSilk.withAlpha (0.40f), Justification::centredLeft);

        // ---- VCF ----
        knobLabel (g, "CUTOFF", 1124.0f, 210.0f, 120.0f, 11.6f);
        knobLabel (g, "RESONANCE", 1234.0f, 202.0f, 134.0f, 10.6f);
        g.setColour (Colour (0x1cffffff)); g.fillRect (1074.0f, 240.0f, 300.0f, 1.0f);
        g.setColour (Colour (0x40000000)); g.fillRect (1074.0f, 241.0f, 300.0f, 1.0f);
        knobLabel (g, "ENV MOD", 1108.0f, 258.0f, 64.0f, 9.0f, true, 0.92f);
        knobLabel (g, "LFO MOD", 1164.0f, 258.0f, 64.0f, 9.0f, true, 0.92f);
        knobLabel (g, "KYBD", 1220.0f, 258.0f, 60.0f, 9.2f, true, 0.92f);
        silkText (g, "SLOPE", 1250.0f, 257.0f, 60.0f, 14.0f, 9.4f, true, cSilk);
        detentLabels (g, 1280.0f, 314.0f, 60.0f, 2, { "12", "24" }, 1298.0f, 28.0f, 9.0f);
        silkText (g, "ENV", 1318.0f, 257.0f, 56.0f, 14.0f, 9.4f, true, cSilk);
        detentLabels (g, 1346.0f, 314.0f, 60.0f, 2, { "2", "1" }, 1364.0f, 18.0f, 9.2f);
        silkText (g, "IR3109 4-POLE OTA LADDER", 1074.0f, 484.0f, 214.0f, 11.0f, 6.6f, false,
                  cSilk.withAlpha (0.50f), Justification::centredLeft);
        silkText (g, "24/12 dB PER OCTAVE", 1074.0f, 496.0f, 170.0f, 10.0f, 6.0f, false,
                  cSilk.withAlpha (0.38f), Justification::centredLeft);

        // ---- VCA ----
        knobLabel (g, "LEVEL", 1444.0f, 204.0f, 88.0f, 10.4f);
        g.setColour (Colour (0x1cffffff)); g.fillRect (1398.0f, 240.0f, 104.0f, 1.0f);
        g.setColour (Colour (0x40000000)); g.fillRect (1398.0f, 241.0f, 104.0f, 1.0f);
        knobLabel (g, "LFO MOD", 1444.0f, 251.0f, 86.0f, 9.2f, true, 0.92f);
        silkText (g, "TL458", 1404.0f, 488.0f, 60.0f, 10.0f, 6.2f, false, cSilk.withAlpha (0.40f), Justification::centredLeft);

        // ---- ENV-1 / ENV-2 ----
        static const char* const envLetters[4] = { "A", "D", "S", "R" };
        static const char* const envNames[4] = { "ATTACK", "DECAY", "SUSTAIN", "RELEASE" };
        const float e1x[4] = { 1544.0f, 1594.0f, 1644.0f, 1694.0f };
        const float e2x[4] = { 1758.0f, 1808.0f, 1858.0f, 1908.0f };
        for (int i = 0; i < 4; ++i)
        {
            silkText (g, envLetters[i], e1x[i] - 12.0f, 102.0f, 24.0f, 18.0f, 12.5f, true, cSilk);
            silkText (g, envNames[i], e1x[i] - 25.0f, 189.0f, 50.0f, 13.0f, 8.0f, false, cSilkDim.withAlpha (0.94f));
            silkText (g, envLetters[i], e2x[i] - 12.0f, 102.0f, 24.0f, 18.0f, 12.5f, true, cSilk);
            silkText (g, envNames[i], e2x[i] - 25.0f, 189.0f, 50.0f, 13.0f, 8.0f, false, cSilkDim.withAlpha (0.94f));
        }
        silkText (g, "KBD FOLLOW", 1510.0f, 263.0f, 100.0f, 14.0f, 9.0f, true, cSilk);
        detentLabels (g, 1560.0f, 336.0f, 60.0f, 2, { "ON", "OFF" }, 1580.0f, 32.0f, 8.8f);
        silkText (g, "POLARITY", 1618.0f, 263.0f, 84.0f, 14.0f, 9.0f, true, cSilk);
        detentLabels (g, 1660.0f, 336.0f, 60.0f, 2, { "-", "+" }, 1680.0f, 22.0f, 9.8f);
        silkText (g, "IR3R01", 1526.0f, 488.0f, 60.0f, 10.0f, 6.2f, false, cSilk.withAlpha (0.40f), Justification::centredLeft);

        silkText (g, "KBD FOLLOW", 1730.0f, 263.0f, 110.0f, 14.0f, 9.0f, true, cSilk);
        detentLabels (g, 1790.0f, 336.0f, 60.0f, 2, { "ON", "OFF" }, 1810.0f, 32.0f, 8.8f);
        silkText (g, "IR3R01", 1740.0f, 488.0f, 60.0f, 10.0f, 6.2f, false, cSilk.withAlpha (0.40f), Justification::centredLeft);
    }

    void stripDivider (Graphics& g, float x)
    {
        g.setColour (Colour (0x50000000)); g.fillRect (x + 0.8f, 548.0f, 1.0f, 138.0f);
        g.setColour (Colour (0x12ffffff)); g.fillRect (x, 548.0f, 1.0f, 138.0f);
    }

    void paintLowerStrip (Graphics& g)
    {
        const Rectangle<float> strip (10.0f, kStripY, kDesW - 20.0f, kStripH);
        paintPanelSurface (g, stripTex, strip);
        drawScrew (g, 20.0f, 541.0f); drawScrew (g, 1940.0f, 541.0f);
        drawScrew (g, 20.0f, 691.0f); drawScrew (g, 1940.0f, 691.0f);
        stripDivider (g, 520.0f);
        stripDivider (g, 796.0f);
        stripDivider (g, 1368.0f);
        stripDivider (g, 1568.0f);

        // ---- ARPEGGIO ----
        silkText (g, "ARPEGGIO", 28.0f, 539.0f, 130.0f, 16.0f, 11.2f, true, cSilk, Justification::centredLeft, 0.09f);
        silkText (g, "RANGE", 28.0f, 562.0f, 192.0f, 12.0f, 8.4f, false, cSilkDim);
        silkText (g, "MODE", 226.0f, 562.0f, 192.0f, 12.0f, 8.4f, false, cSilkDim);
        silkText (g, "RATE", 442.0f, 562.0f, 64.0f, 12.0f, 8.4f, true, cSilkDim);
        silkText (g, "1 - 20 Hz", 442.0f, 644.0f, 64.0f, 11.0f, 7.0f, false, cSilkDim.withAlpha (0.85f));

        // ---- ASSIGN ----
        silkText (g, "ASSIGN MODE", 540.0f, 539.0f, 140.0f, 16.0f, 11.2f, true, cSilk, Justification::centredLeft, 0.09f);
        silkText (g, "PORTA TIME", 660.0f, 600.0f, 112.0f, 12.0f, 8.4f, true, cSilkDim);

        // ---- PATCH ----
        silkText (g, "PATCH", 816.0f, 539.0f, 70.0f, 16.0f, 11.2f, true, cSilk, Justification::centredLeft, 0.09f);
        silkText (g, "PATCH NUMBER", 1008.0f, 548.0f, 140.0f, 11.0f, 7.4f, false, cSilkDim, Justification::centredLeft);
        silkText (g, "PATCH BANK", 1008.0f, 635.0f, 110.0f, 11.0f, 7.4f, false, cSilkDim, Justification::centredLeft);

        // ---- VOICE + PATCH NAME + NOTES ----
        silkText (g, "VOICE", 1378.0f, 539.0f, 80.0f, 16.0f, 11.2f, true, cSilk, Justification::centredLeft, 0.09f);
        const int cur = proc.getCurrentPatchIndex();
        const bool man = proc.isManual();
        const String patchName = man ? String ("MANUAL") : proc.getPatchName (cur);
        silkText (g, patchName, 1380.0f, 595.0f, 178.0f, 17.0f, 11.2f, true,
                  man ? Colour (0xffe08a4e) : Colour (0xffe9e3d6), Justification::centredLeft, 0.04f);
        silkText (g, "8 VOICES / 2 VCO", 1380.0f, 618.0f, 176.0f, 11.0f, 7.4f, false, cSilkDim.withAlpha (0.9f), Justification::centredLeft);
        silkText (g, "IR3109 VCF / IR3R01 ENV", 1380.0f, 631.0f, 176.0f, 11.0f, 7.4f, false, cSilkDim.withAlpha (0.9f), Justification::centredLeft);
        silkText (g, "2x OVERSAMPLED DSP", 1380.0f, 644.0f, 176.0f, 11.0f, 7.4f, false, cSilkDim.withAlpha (0.9f), Justification::centredLeft);
        silkText (g, "64 FACTORY PATCHES / VST3", 1380.0f, 657.0f, 176.0f, 11.0f, 7.4f, false, cSilkDim.withAlpha (0.9f), Justification::centredLeft);
    }

    void paintFooter (Graphics& g)
    {
        g.setColour (Colour (0xff0d0e10));
        g.fillRect (0.0f, 842.0f, kDesW, 18.0f);
        g.setColour (Colour (0xff2b2d31));
        g.fillRect (0.0f, 842.0f, kDesW, 1.0f);
        silkText (g, "SEATER SATURN", 20.0f, 844.5f, 150.0f, 13.0f, 8.8f, true, Colour (0xffcfc9bc),
                  Justification::centredLeft, 0.12f);
        silkText (g, "SERVICE NOTES  /  OPH124  /  IR3109  /  IR3R01  /  circuit-level synthesis  /  2x oversampled",
                  420.0f, 845.5f, 1120.0f, 12.0f, 6.8f, false, Colour (0xff7d7f81));
        silkText (g, "64 PATCHES  /  8 VOICES  /  VST3", 1600.0f, 845.5f, 340.0f, 12.0f, 6.8f, false,
                  Colour (0xff7d7f81), Justification::centredRight);
    }
};

//==============================================================================
Jp8Editor::Jp8Editor (Jp8Processor& processor)
    : AudioProcessorEditor (processor)
{
    impl = std::make_unique<Impl> (*this, processor);
    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) kDesW / (double) kDesH);
    setResizeLimits (1230, 540, 3920, 1720);
    setSize ((int) kDesW, (int) kDesH);
    startTimerHz (30);
}

Jp8Editor::~Jp8Editor()
{
    stopTimer();
    removeAllChildren();
    impl.reset();
}

void Jp8Editor::paint (Graphics& g)
{
    impl->paint (g);
}

void Jp8Editor::resized()
{
    impl->resized (getWidth(), getHeight());
}

void Jp8Editor::timerCallback()
{
    impl->syncState();
}