#include "PluginEditor.h"
#include "PluginProcessor.h"
#include <cmath>
#include <functional>
#include <vector>

using namespace juce;
using namespace jp8;

//==============================================================================
namespace
{
    constexpr float kDesW = 1960.0f;
    constexpr float kDesH = 900.0f;

    // Top panel module matrix: MASTER | LFO | VCO MODULATOR | VCO-1 | VCO-2 |
    // HPF | VCF | VCA | ENV-1 | ENV-2.
    constexpr float S0  = 18.0f;
    constexpr float S1  = 164.0f;
    constexpr float S2  = 314.0f;
    constexpr float S3  = 564.0f;
    constexpr float S4  = 742.0f;
    constexpr float S5  = 992.0f;
    constexpr float S6  = 1084.0f;
    constexpr float S7  = 1424.0f;
    constexpr float S8  = 1544.0f;
    constexpr float S9  = 1743.0f;
    constexpr float S10 = 1942.0f;

    constexpr float kPanelY = 34.0f,  kPanelH = 412.0f;
    constexpr float kStripY = 456.0f, kStripH = 232.0f;

    // Dark charcoal powder-coat panel, off-white silkscreen, spun silver knobs,
    // graphite hardware levers, restrained burnt-orange accents, colour caps
    // concentrated in the middle control strip.
    const Colour cChassis    (0xff0c0d0f);
    const Colour cPanelBase  (0xff232427);
    const Colour cStripBase  (0xff202124);
    const Colour cSilk       (0xffe0ddd4);
    const Colour cSilkDim    (0xffadaca7);
    const Colour cSilkFaint  (0xff777876);
    const Colour cAccent     (0xffc65a25);
    const Colour cLeverDark  (0xff383a3e);
    const Colour cLeverOrange(0xffb4542a);

    Font silkFont (float size, bool bold = false)
    {
        return Font (FontOptions ("Bahnschrift", size, bold ? Font::bold : Font::plain)
                         .withKerningFactor (0.03f));
    }
    Font logoFont (float size)
    {
        return Font (FontOptions ("Bahnschrift", size, Font::bold).withKerningFactor (0.16f));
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

    // 0 sine, 1 saw, 2 pulse, 3 square, 4 triangle, 5 noise.
    void drawWaveGlyph (Graphics& g, int type, float cx, float cy, float w, float h, Colour col)
    {
        const float x0 = cx - w * 0.5f, y0 = cy - h * 0.5f;
        const float mid = y0 + h * 0.5f, hh = h * 0.46f;
        Path p;
        switch (type)
        {
            case 0:
                p.startNewSubPath (x0, mid);
                p.cubicTo (x0 + w * 0.15f, mid - hh * 1.32f, x0 + w * 0.35f, mid - hh * 1.32f, x0 + w * 0.5f, mid);
                p.cubicTo (x0 + w * 0.65f, mid + hh * 1.32f, x0 + w * 0.85f, mid + hh * 1.32f, x0 + w, mid);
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
        g.strokePath (p, PathStrokeType (1.45f, PathStrokeType::curved, PathStrokeType::rounded));
    }

    void drawJack (Graphics& g, float cx, float cy, float r)
    {
        g.setColour (Colour (0x66000000));
        g.fillEllipse (cx - r - 3.0f, cy - r - 2.4f, (r + 3.0f) * 2.0f, (r + 3.0f) * 2.0f);
        g.setColour (Colour (0xff08090a));
        g.fillEllipse (cx - r - 2.4f, cy - r - 2.4f, (r + 2.4f) * 2.0f, (r + 2.4f) * 2.0f);

        g.setGradientFill (ColourGradient (Colour (0xfff3f2ec), cx - r * 0.55f, cy - r * 0.65f,
                                           Colour (0xff686c70), cx + r * 0.65f, cy + r * 0.75f, false));
        g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour (Colour (0xff2d3033));
        g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, 1.1f);
        g.setColour (Colour (0xff9a9da0));
        g.drawEllipse (cx - r + 2.0f, cy - r + 2.0f, r * 2.0f - 4.0f, r * 2.0f - 4.0f, 0.8f);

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
// Rotary control: fluted black skirt, spun silver cap, raised pointer fin.
//==============================================================================
class Jp8Knob : public ParamControl
{
public:
    Jp8Knob (Jp8Processor& p, const char* id, float /*diameter*/) : ParamControl (p, id)
    {
        setMouseCursor (MouseCursor::UpDownResizeCursor);
    }

    float radius() const
    {
        return jmax (8.0f, (jmin ((float) getWidth(), (float) getHeight()) - 24.0f) * 0.5f);
    }

    bool hitTest (int x, int y) override
    {
        const float rr = radius() + 13.0f;
        return Point<float> ((float) x, (float) y).getDistanceFrom (getLocalBounds().toFloat().getCentre()) <= rr;
    }

    void paint (Graphics& g) override
    {
        const auto b = getLocalBounds().toFloat();
        const float cx = b.getCentreX(), cy = b.getCentreY();
        const float r = radius();
        const float n = norm01();

        const int ticks = 11;
        for (int i = 0; i < ticks; ++i)
        {
            const float a = degreesToRadians (-135.0f + 270.0f * (float) i / (float) (ticks - 1));
            const bool major = (i == 0 || i == ticks / 2 || i == ticks - 1);
            const float r0 = r + (major ? 4.0f : 5.3f);
            const float r1 = r + (major ? 8.8f : 7.4f);
            g.setColour (Colour (0xffd8d5cb).withAlpha (major ? 0.58f : 0.32f));
            g.drawLine (cx + std::sin (a) * r0, cy - std::cos (a) * r0,
                        cx + std::sin (a) * r1, cy - std::cos (a) * r1, major ? 1.2f : 0.85f);
        }

        g.setColour (Colour (0x66000000));
        g.fillEllipse (cx - r - 1.5f, cy - r + 1.5f, (r + 1.5f) * 2.0f, (r + 1.5f) * 2.0f);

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

        // Chamfer + brushed cap.
        g.setColour (Colour (0xff030405));
        g.fillEllipse (cx - r * 0.69f, cy - r * 0.69f, r * 1.38f, r * 1.38f);
        const float topR = r * 0.61f;
        g.setGradientFill (ColourGradient (Colour (0xfff5f4ed), cx - topR * 0.62f, cy - topR * 0.68f,
                                           Colour (0xff94989b), cx + topR * 0.64f, cy + topR * 0.72f, false));
        g.fillEllipse (cx - topR, cy - topR, topR * 2.0f, topR * 2.0f);
        for (int i = 0; i < 18; ++i)
        {
            const float a = -MathConstants<float>::pi + (float) i * MathConstants<float>::twoPi / 18.0f;
            const float sx = std::cos (a), sy = std::sin (a);
            g.setColour (i % 2 == 0 ? Colour (0x16ffffff) : Colour (0x18000000));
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
        g.strokePath (arc, PathStrokeType (1.1f));
        g.setColour (Colour (0x55000000));
        g.fillEllipse (cx - topR * 0.15f + 0.5f, cy - topR * 0.15f + 0.7f, topR * 0.30f, topR * 0.30f);
        g.setColour (Colour (0xccd9dbda));
        g.fillEllipse (cx - topR * 0.12f, cy - topR * 0.12f, topR * 0.24f, topR * 0.24f);

        const float a = degreesToRadians (-135.0f + 270.0f * n);
        const float px = std::sin (a), py = -std::cos (a);
        const float lw = jmax (2.0f, r * 0.115f);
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
    bool dragging = false;
    float dragStartNorm = 0.0f, accum = 0.0f, lastY = 0.0f;
};

//==============================================================================
// Multi-position hardware lever switch: metal frame plate, recessed gate,
// detent notches, thick matte paddle with white index line.
//==============================================================================
class Jp8Lever : public ParamControl
{
public:
    Jp8Lever (Jp8Processor& p, const char* id, int nPositions, Colour colour = cLeverDark)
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
        const float plateTop = 4.0f, plateH = h - 8.0f, pad = 11.0f;
        return plateTop + pad + (1.0f - jlimit (0.0f, 1.0f, t)) * (plateH - 2.0f * pad);
    }

    void paint (Graphics& g) override
    {
        const float w = (float) getWidth(), h = (float) getHeight();
        const float cx = w * 0.5f;

        const Rectangle<float> plate (cx - 14.0f, 4.0f, 28.0f, h - 8.0f);
        g.setColour (Colour (0x66000000));
        g.fillRoundedRectangle (plate.translated (0.7f, 1.5f), 5.0f);
        g.setGradientFill (ColourGradient (Colour (0xff3c3e42), plate.getX(), plate.getY(),
                                           Colour (0xff1a1b1e), plate.getX(), plate.getBottom(), false));
        g.fillRoundedRectangle (plate, 5.0f);
        g.setColour (Colour (0xff585b60));
        g.drawRoundedRectangle (plate, 5.0f, 1.0f);
        g.setColour (Colour (0x22ffffff));
        g.drawLine (plate.getX() + 4.0f, plate.getY() + 1.3f, plate.getRight() - 4.0f, plate.getY() + 1.3f, 0.8f);

        // Wide recessed gate (a switch gate, not a fader slot).
        const Rectangle<float> slot (cx - 6.0f, 10.0f, 12.0f, h - 20.0f);
        g.setColour (Colour (0xff040405));
        g.fillRoundedRectangle (slot, 4.5f);
        g.setColour (Colour (0xff151618));
        g.fillRoundedRectangle (slot.reduced (1.2f), 3.6f);
        g.setColour (Colour (0xff5a5d62));
        g.drawRoundedRectangle (slot.expanded (1.1f), 5.2f, 0.9f);
        g.setColour (Colour (0x26000000));
        g.drawLine (cx, slot.getY() + 4.0f, cx, slot.getBottom() - 4.0f, 1.4f);

        // Position ticks just outside the left edge of the frame.
        for (int i = 0; i < positions; ++i)
        {
            const float y = travelY (h, (float) i / (float) (positions - 1));
            const bool cur = (i == index());
            g.setColour (Colour (0xfff0ede3).withAlpha (cur ? 0.94f : 0.36f));
            g.fillRect (cx - 19.6f, y - 0.8f, cur ? 4.4f : 3.0f, 1.6f);
        }

        const float t = (float) index() / (float) (positions - 1);
        const float y = travelY (h, t);
        const Rectangle<float> handle (cx - 17.0f, y - 10.0f, 34.0f, 20.0f);

        // Contact shadow + stem collar.
        g.setColour (Colour (0x8a000000));
        g.fillRoundedRectangle (handle.translated (1.4f, 5.2f), 6.0f);
        g.setColour (Colour (0xff0b0b0c));
        g.fillRoundedRectangle (cx - 7.0f, y + 5.0f, 14.0f, 10.0f, 4.0f);

        // Thick overhanging paddle: dark lower lip + bevelled top face.
        g.setColour (body.darker (0.74f));
        g.fillRoundedRectangle (handle.getX(), handle.getY() + 3.4f, handle.getWidth(), 17.0f, 6.0f);
        g.setColour (Colour (0xaa000000));
        g.drawRoundedRectangle (handle.getX(), handle.getY() + 3.4f, handle.getWidth(), 17.0f, 6.0f, 1.0f);

        const Rectangle<float> face (handle.getX(), handle.getY(), handle.getWidth(), 17.2f);
        g.setGradientFill (ColourGradient (body.brighter (0.24f), face.getX(), face.getY(),
                                           body.darker (0.16f), face.getX(), face.getBottom(), false));
        g.fillRoundedRectangle (face, 5.8f);
        // Moulded side grips.
        g.setGradientFill (ColourGradient (body.darker (0.42f), face.getX(), 0.0f,
                                           body.darker (0.06f), face.getX() + 6.0f, 0.0f, false));
        g.fillRoundedRectangle (face.getX() + 0.6f, face.getY() + 2.4f, 5.2f, face.getHeight() - 5.0f, 2.2f);
        g.setGradientFill (ColourGradient (body.darker (0.42f), face.getRight(), 0.0f,
                                           body.darker (0.06f), face.getRight() - 6.0f, 0.0f, false));
        g.fillRoundedRectangle (face.getRight() - 5.8f, face.getY() + 2.4f, 5.2f, face.getHeight() - 5.0f, 2.2f);

        g.setColour (body.brighter (0.54f).withAlpha (0.62f));
        g.drawLine (face.getX() + 6.0f, face.getY() + 2.0f, face.getRight() - 6.0f, face.getY() + 2.0f, 1.1f);
        g.setColour (Colours::white.withAlpha (0.10f));
        g.fillRoundedRectangle (face.getX() + 7.0f, face.getY() + 2.6f, face.getWidth() - 14.0f, 3.2f, 1.6f);
        g.setColour (body.darker (0.72f));
        g.fillRoundedRectangle (face.getX() + 2.0f, face.getBottom() - 4.4f, face.getWidth() - 4.0f, 3.8f, 2.2f);
        g.setColour (Colour (0xdd000000));
        g.drawRoundedRectangle (face, 5.8f, 1.05f);
        g.setColour (Colour (0x33000000));
        g.drawLine (face.getX() + 6.4f, face.getY() + 6.0f, face.getX() + 6.4f, face.getBottom() - 6.4f, 1.0f);
        g.setColour (Colour (0x2affffff));
        g.drawLine (face.getRight() - 6.4f, face.getY() + 6.0f, face.getRight() - 6.4f, face.getBottom() - 6.4f, 0.8f);

        // White indicator line on the raised top face.
        g.setColour (Colour (0xfff5f1e6));
        g.fillRoundedRectangle (cx - 8.5f, y - 0.7f, 17.0f, 2.5f, 1.25f);
        g.setColour (Colour (0x55000000));
        g.fillRect (cx - 7.0f, y + 1.8f, 14.0f, 0.8f);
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
        const float pad = 11.0f, plateTop = 4.0f, plateH = h - 8.0f;
        const float t = 1.0f - jlimit (0.0f, 1.0f, (e.position.y - (plateTop + pad)) / jmax (1.0f, plateH - 2.0f * pad));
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
// Raised colour keycap with bevelled lip and small status LED dot.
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
        const float round = 4.0f;

        g.setColour (Colour (0x7a000000));
        g.fillRoundedRectangle (lip.translated (0.0f, 1.4f), round);
        g.setColour (pressed ? faceCol.darker (0.58f) : faceCol.darker (0.48f));
        g.fillRoundedRectangle (lip, round);
        g.setColour (Colour (0x66000000));
        g.drawRoundedRectangle (lip, round, 1.0f);

        g.setGradientFill (ColourGradient (faceCol.brighter (pressed ? 0.02f : 0.11f), r.getX(), r.getY(),
                                           faceCol.darker (pressed ? 0.10f : 0.05f), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, round);
        g.setColour (Colour (0x99000000));
        g.drawRoundedRectangle (r, round, 1.1f);
        g.setColour (Colours::white.withAlpha (pressed ? 0.10f : 0.22f));
        g.drawLine (r.getX() + 4.0f, r.getY() + 1.5f, r.getRight() - 4.0f, r.getY() + 1.5f, 0.9f);
        g.setColour (Colour (0x55000000));
        g.drawLine (r.getX() + 4.0f, r.getBottom() - 1.5f, r.getRight() - 4.0f, r.getBottom() - 1.5f, 0.9f);
        if (hover)
        {
            g.setColour (Colours::white.withAlpha (0.22f));
            g.drawRoundedRectangle (r.reduced (1.2f), round - 0.6f, 0.9f);
        }

        const float fs = jlimit (8.6f, 13.5f, r.getHeight() * 0.34f);
        const auto f = silkFont (fs, true);
        g.setFont (f);
        g.setColour (Colour (0x55000000));
        g.drawText (text, r.translated (0.0f, 1.1f).withTrimmedBottom (1.0f), Justification::centred, false);
        g.setColour (inkCol);
        g.drawText (text, r.withTrimmedBottom (1.0f), Justification::centred, false);

        // Small status LED at the top-left corner.
        const float lx = r.getX() + 7.0f, ly = r.getY() + 6.6f;
        g.setColour (Colour (0x88000000));
        g.fillEllipse (lx - 2.7f, ly - 2.7f, 5.4f, 5.4f);
        if (active)
        {
            g.setColour (Colour (0x88ff7a3a));
            g.fillEllipse (lx - 4.8f, ly - 4.8f, 9.6f, 9.6f);
            g.setColour (Colour (0xfff05a28));
            g.fillEllipse (lx - 2.2f, ly - 2.2f, 4.4f, 4.4f);
            g.setColour (Colour (0xffffe0c8));
            g.fillEllipse (lx - 1.1f, ly - 1.3f, 1.8f, 1.8f);
        }
        else
        {
            g.setColour (Colour (0xff171718));
            g.fillEllipse (lx - 2.1f, ly - 2.1f, 4.2f, 4.2f);
            g.setColour (Colour (0x55ffffff));
            g.drawEllipse (lx - 2.1f, ly - 2.1f, 4.2f, 4.2f, 0.7f);
        }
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
// Large metal-bezel red LED patch display.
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

        // Metal bezel.
        g.setColour (Colour (0x70000000));
        g.fillRoundedRectangle (r.translated (0.8f, 2.0f), 6.0f);
        g.setGradientFill (ColourGradient (Colour (0xff474a4e), r.getX(), r.getY(),
                                           Colour (0xff26282b), r.getX(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (Colour (0xff62656a));
        g.drawRoundedRectangle (r.reduced (0.7f), 5.6f, 1.2f);
        g.setColour (Colour (0x22ffffff));
        g.drawLine (r.getX() + 8.0f, r.getY() + 1.6f, r.getRight() - 8.0f, r.getY() + 1.6f, 0.9f);

        const auto screen = r.reduced (13.0f, 11.0f).withTrimmedBottom (22.0f);
        g.setColour (Colour (0xff08090a));
        g.fillRoundedRectangle (screen.expanded (3.2f), 4.5f);
        g.setColour (Colour (0xff1c1d1f));
        g.drawRoundedRectangle (screen.expanded (3.2f), 4.5f, 1.0f);
        g.setGradientFill (ColourGradient (Colour (0xff1b0b0a), screen.getX(), screen.getY(),
                                           Colour (0xff0e0605), screen.getRight(), screen.getBottom(), false));
        g.fillRoundedRectangle (screen, 3.2f);
        g.setColour (Colour (0xff3c1a13));
        g.drawRoundedRectangle (screen, 3.2f, 1.0f);

        const float mx = screen.getX() + 5.0f, my = screen.getY() + 4.0f;
        g.setColour (Colour (0xffffb090).withAlpha (0.10f));
        g.fillRoundedRectangle (mx, my, screen.getWidth() - 10.0f, 2.0f, 1.0f);

        const int bank = idx / 8, prog = idx % 8;
        const float dw = 32.0f, dh = 46.0f;
        const float cy = screen.getCentreY() + 1.0f;
        const float c1 = screen.getX() + screen.getWidth() * 0.31f;
        const float c2 = screen.getX() + screen.getWidth() * 0.69f;
        const Colour led = flash ? Colour (0xffff6a3c) : Colour (0xffe54928);
        drawDigit (g, man ? -1 : bank + 1, c1, cy, dw, dh, led);
        drawDigit (g, man ? -1 : prog + 1, c2, cy, dw, dh, led);

        const String cap = flash ? "WRITE OK" : (man ? "MANUAL" : "PATCH NUMBER");
        silkText (g, cap, r.getX(), r.getBottom() - 25.0f, r.getWidth(), 14.0f, 8.2f, true,
                  flash ? Colour (0xffff8a52) : (man ? Colour (0xffe6c9b0) : Colour (0xffc7c2b4)),
                  Justification::centred, 0.12f);

        drawScrew (g, r.getX() + 8.5f, r.getY() + 9.0f, 2.6f);
        drawScrew (g, r.getRight() - 8.5f, r.getY() + 9.0f, 2.6f);
        drawScrew (g, r.getX() + 8.5f, r.getBottom() - 9.5f, 2.6f);
        drawScrew (g, r.getRight() - 8.5f, r.getBottom() - 9.5f, 2.6f);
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
        g.setColour (col.withAlpha (0.022f));
        for (const auto& s : segs) g.fillRoundedRectangle (s.r, rr);
        const Colour bright = digit < 0 ? col.withAlpha (0.42f) : col;
        g.setColour (bright.withAlpha (0.16f));
        for (const auto& s : segs) if (on & s.bit) g.fillRoundedRectangle (s.r.expanded (2.0f), rr + 1.4f);
        g.setColour (bright);
        for (const auto& s : segs) if (on & s.bit) g.fillRoundedRectangle (s.r, rr);
        g.setColour (Colour (0xffffb090).withAlpha (digit < 0 ? 0.08f : 0.26f));
        for (const auto& s : segs)
            if (on & s.bit)
                g.fillRoundedRectangle (s.r.withSizeKeepingCentre (s.r.getWidth() * 0.7f, jmax (1.1f, s.r.getHeight() * 0.4f)), rr * 0.5f);
    }
};

//==============================================================================
// Eight round voice LEDs.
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
        const float step = 24.0f;
        const float r = 4.0f;
        for (int i = 0; i < 8; ++i)
        {
            const float cx = 10.0f + (float) i * step, cy = 9.0f;
            const float a = jlimit (0.0f, 1.0f, lv[i]);
            g.setColour (Colour (0xff08090a));
            g.fillEllipse (cx - r - 1.5f, cy - r - 1.5f, (r + 1.5f) * 2.0f, (r + 1.5f) * 2.0f);
            g.setColour (Colour (0xff4b4e52));
            g.drawEllipse (cx - r - 1.5f, cy - r - 1.5f, (r + 1.5f) * 2.0f, (r + 1.5f) * 2.0f, 0.8f);
            if (a > 0.02f)
            {
                g.setColour (Colour (0xffff5a24).withAlpha (0.24f * a));
                g.fillEllipse (cx - r - 3.0f, cy - r - 3.0f, (r + 3.0f) * 2.0f, (r + 3.0f) * 2.0f);
            }
            g.setColour (Colour (0xff241c18).interpolatedWith (Colour (0xfff05a28), 0.15f + 0.85f * a));
            g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
            if (a > 0.3f)
            {
                g.setColour (Colour (0xccffe0c8).withAlpha (0.55f * a));
                g.fillEllipse (cx - 1.4f, cy - 1.7f, 2.3f, 2.3f);
            }
            drawText (g, String (i + 1), cx - 9.0f, cy + 6.8f, 18.0f, 10.0f, silkFont (6.8f), Colour (0xff9e9c96));
        }
    }

private:
    float lv[8] = {};
};

//==============================================================================
// Tiny level meter in the VOICE block.
//==============================================================================
class LevelMeter : public Component
{
public:
    void setLevel (float v)
    {
        if (std::fabs (v - level) > 0.012f) { level = v; repaint(); }
    }
    void paint (Graphics& g) override
    {
        silkText (g, "LEVEL", 0.0f, 0.0f, 50.0f, 10.0f, 6.6f, false, cSilkDim, Justification::centredLeft);
        const int lit = jlimit (0, 5, (int) std::ceil (level * 5.0f - 0.05f));
        for (int i = 0; i < 5; ++i)
        {
            const float cx = 6.0f + (float) i * 11.5f, cy = 18.0f, r = 2.5f;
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
    }
private:
    float level = 0.0f;
};

//==============================================================================
// Keyboard keybed: warm ivory naturals, deep brown-black sharps.
// Glow brightness follows ENV-2, hue follows LFO.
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
        g.setGradientFill (ColourGradient (Colour (0xff151515), 0.0f, 0.0f,
                                           Colour (0xff0a0a0b), 0.0f, h, false));
        g.fillRoundedRectangle (0.0f, 0.0f, w, h, 5.0f);
        g.setColour (Colour (0xff393b3f));
        g.drawRoundedRectangle (0.5f, 0.5f, w - 1.0f, h - 1.0f, 5.0f, 1.0f);
        g.setColour (Colour (0xff050506));
        g.fillRoundedRectangle (keyX0 - 2.0f, keyY0 - 3.0f, keyW + 4.0f, keyH + 5.0f, 2.5f);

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
            g.setColour (Colour (0xffcbbd9d));
            g.fillRect (r.getX() + 0.8f, r.getBottom() - 3.4f, r.getWidth() - 1.6f, 2.6f);
            g.setColour (Colour (0xfff8f1df).withAlpha (0.55f));
            g.drawLine (r.getX() + 1.0f, r.getY() + 0.8f, r.getRight() - 1.0f, r.getY() + 0.8f, 0.7f);
            g.setColour (Colour (0xff3b3327).withAlpha (0.85f));
            g.drawRoundedRectangle (r, 1.2f, 1.0f);
        }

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
    float keyX0 = 10.0f, keyY0 = 10.0f, keyW = 100.0f, keyH = 100.0f;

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

    void timerCallback() override
    {
        bool changed = false, any = false;
        static float lastLfo = 0.0f;
        for (int n = 36; n <= 84; ++n)
            if (proc.uiKeyEnv (n) > 0.0015f) { any = true; break; }
        if (any)
        {
            const float l = proc.uiLfo();
            if (std::abs (l - lastLfo) > 0.005f) { lastLfo = l; changed = true; }
            changed = true;
        }
        if (changed) repaint();
    }

    void build()
    {
        whites.clear();
        blacks.clear();
        const float w = (float) getWidth(), h = (float) getHeight();
        if (w < 10.0f || h < 20.0f) return;
        const float cheek = 10.0f;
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
// Mini fader used only in the keyboard-left LFO modulation panel.
//==============================================================================
class Jp8MiniSlider : public ParamControl
{
public:
    Jp8MiniSlider (Jp8Processor& p, const char* id) : ParamControl (p, id)
    {
        setMouseCursor (MouseCursor::UpDownResizeCursor);
    }

    void paint (Graphics& g) override
    {
        const float w = (float) getWidth(), h = (float) getHeight();
        const float cx = w * 0.5f;
        const float top = 9.0f, bot = h - 9.0f, span = bot - top;
        const float n = norm01();

        // Scale ticks.
        for (int i = 0; i <= 4; ++i)
        {
            const float y = top + (float) i / 4.0f * span;
            g.setColour (Colour (0xffd8d5cb).withAlpha (i == 0 || i == 4 ? 0.48f : 0.25f));
            g.fillRect (3.0f, y - 0.5f, 4.0f, 1.0f);
        }

        // Recessed slot.
        g.setColour (Colour (0x70000000));
        g.fillRoundedRectangle (cx - 6.0f, top - 1.0f, 13.0f, span + 4.0f, 5.0f);
        g.setColour (Colour (0xff08090a));
        g.fillRoundedRectangle (cx - 4.6f, top - 2.0f, 10.2f, span + 4.0f, 5.0f);
        g.setColour (Colour (0xff474a4e));
        g.drawRoundedRectangle (cx - 4.6f, top - 2.0f, 10.2f, span + 4.0f, 5.0f, 0.8f);

        // Fader cap.
        const float y = bot - n * span;
        const Rectangle<float> cap (cx - 10.0f, y - 8.0f, 20.0f, 16.0f);
        g.setColour (Colour (0x70000000));
        g.fillRoundedRectangle (cap.translated (1.0f, 2.4f), 3.6f);
        g.setGradientFill (ColourGradient (Colour (0xff54575c), cap.getX(), cap.getY(),
                                           Colour (0xff25272a), cap.getX(), cap.getBottom(), false));
        g.fillRoundedRectangle (cap, 3.6f);
        g.setColour (Colour (0xffb9bcbd).withAlpha (0.42f));
        g.drawLine (cap.getX() + 3.0f, cap.getY() + 1.5f, cap.getRight() - 3.0f, cap.getY() + 1.5f, 0.9f);
        g.setColour (Colour (0xcc000000));
        g.drawRoundedRectangle (cap, 3.6f, 1.0f);
        g.setColour (Colour (0xfff3efe3));
        g.fillRoundedRectangle (cx - 7.0f, y - 1.0f, 14.0f, 2.0f, 1.0f);
    }

    void mouseDown (const MouseEvent& e) override
    {
        markEdited();
        att->beginGesture();
        dragStart = norm01();
        startY = e.position.y;
    }
    void mouseDrag (const MouseEvent& e) override
    {
        const float fine = e.mods.isShiftDown() ? 0.25f : 1.0f;
        const float span = jmax (20.0f, (float) getHeight() - 36.0f);
        const float n = jlimit (0.0f, 1.0f, dragStart - (e.position.y - startY) / span * fine);
        setDuringDrag (param->convertFrom0to1 (n));
    }
    void mouseUp (const MouseEvent&) override { att->endGesture(); }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w) override
    {
        markEdited();
        const float n = jlimit (0.0f, 1.0f, norm01() + w.deltaY * 0.06f);
        setComplete (param->convertFrom0to1 (n));
    }
    void mouseDoubleClick (const MouseEvent&) override { resetToDefault(); }

private:
    float dragStart = 0.0f, startY = 0.0f;
};

//==============================================================================
// Rubberised performance lever (BEND springs back; MOD drives vcoModLfo).
//==============================================================================
class RubberWheel : public Component
{
public:
    enum Mode { Bend, Mod };
    RubberWheel (Jp8Processor& p, Mode m, String labelText)
        : proc (p), mode (m), label (std::move (labelText))
    {
        setMouseCursor (MouseCursor::LeftRightResizeCursor);
        if (mode == Mod)
        {
            param = p.apvts.getParameter (ids::vcoModLfo);
            if (param != nullptr)
            {
                att = std::make_unique<ParameterAttachment> (*param, [this] (float v)
                {
                    val = param->convertTo0to1 (v);
                    repaint();
                });
                val = param->getValue();
                att->sendInitialUpdate();
            }
        }
    }
    ~RubberWheel() override { att.reset(); }

    void paint (Graphics& g) override
    {
        const float w = (float) getWidth(), h = (float) getHeight();
        drawText (g, label, 0.0f, 0.0f, w, 9.0f, silkFont (6.0f, true), cSilkDim);

        const Rectangle<float> track (3.0f, 10.0f, w - 6.0f, h - 13.0f);
        g.setColour (Colour (0xff08090a));
        g.fillRoundedRectangle (track, 4.5f);
        g.setColour (Colour (0xff3e4145));
        g.drawRoundedRectangle (track, 4.5f, 1.0f);
        g.setColour (Colour (0x66000000));
        g.fillRoundedRectangle (track.reduced (2.0f).withTrimmedTop (2.0f), 3.0f);

        const float pw = 28.0f;
        const float travel = w - 6.0f - pw;
        const float px = (mode == Bend)
                             ? 3.0f + travel * 0.5f + jlimit (-1.0f, 1.0f, bend) * travel * 0.48f
                             : 3.0f + jlimit (0.0f, 1.0f, val) * travel;
        const Rectangle<float> cap (px, 11.5f, pw, h - 16.0f);
        g.setColour (Colour (0x88000000));
        g.fillRoundedRectangle (cap.translated (1.2f, 1.8f), 4.0f);
        g.setGradientFill (ColourGradient (Colour (0xff3d3c3c), cap.getX(), cap.getY(),
                                           Colour (0xff161515), cap.getX(), cap.getBottom(), false));
        g.fillRoundedRectangle (cap, 4.0f);
        // Rubber ribs.
        for (int i = 1; i <= 4; ++i)
        {
            const float y = cap.getY() + cap.getHeight() * (float) i / 5.0f;
            g.setColour (Colour (0x55000000));
            g.drawLine (cap.getX() + 3.0f, y, cap.getRight() - 3.0f, y, 1.0f);
            g.setColour (Colour (0x22ffffff));
            g.drawLine (cap.getX() + 3.0f, y + 1.1f, cap.getRight() - 3.0f, y + 1.1f, 0.7f);
        }
        g.setColour (Colour (0xfff1ede1));
        g.fillRoundedRectangle (cap.getCentreX() - 1.1f, cap.getY() + 2.5f, 2.2f, cap.getHeight() - 5.0f, 1.1f);
        g.setColour (Colour (0xaa000000));
        g.drawRoundedRectangle (cap, 4.0f, 1.0f);
    }

    void mouseDown (const MouseEvent& e) override
    {
        dragStart = (mode == Bend ? bend : val);
        startX = e.position.x;
        if (mode == Mod && param != nullptr) { proc.setManual (true); att->beginGesture(); }
    }
    void mouseDrag (const MouseEvent& e) override
    {
        const float dx = e.position.x - startX;
        if (mode == Bend)
        {
            bend = jlimit (-1.0f, 1.0f, dragStart + dx / 52.0f);
            proc.getEngine().setPitchBend (bend * 2.0f);
            repaint();
        }
        else if (param != nullptr)
        {
            const float n = jlimit (0.0f, 1.0f, dragStart + dx / 60.0f);
            val = n;
            att->setValueAsPartOfGesture (param->convertFrom0to1 (n));
            repaint();
        }
    }
    void mouseUp (const MouseEvent&) override
    {
        if (mode == Bend)
        {
            bend = 0.0f;
            proc.getEngine().setPitchBend (0.0f);
            repaint();
        }
        else if (att != nullptr) att->endGesture();
    }
    void mouseDoubleClick (const MouseEvent&) override
    {
        if (mode == Bend) { bend = 0.0f; proc.getEngine().setPitchBend (0.0f); repaint(); }
        else if (param != nullptr)
        {
            proc.setManual (true);
            att->setValueAsCompleteGesture (param->convertFrom0to1 (param->getDefaultValue()));
        }
    }

private:
    Jp8Processor& proc;
    Mode mode;
    String label;
    RangedAudioParameter* param = nullptr;
    std::unique_ptr<ParameterAttachment> att;
    float val = 0.0f, bend = 0.0f, dragStart = 0.0f, startX = 0.0f;
};

//==============================================================================
// Keyboard-left performance block: four LFO modulation mini faders,
// portamento knob + switch, rubber BEND/MOD levers.
//==============================================================================
class PerformancePanel : public Component
{
public:
    explicit PerformancePanel (Jp8Processor& p)
    {
        sliders[0] = new Jp8MiniSlider (p, ids::vcoModLfo);
        sliders[1] = new Jp8MiniSlider (p, ids::vcfLfoAmt);
        sliders[2] = new Jp8MiniSlider (p, ids::vcaLfoAmt);
        sliders[3] = new Jp8MiniSlider (p, ids::pwmAmount);
        for (auto* s : sliders) { addAndMakeVisible (s); owned.add (s); }

        portaKnob = new Jp8Knob (p, ids::portamentoTime, 40.0f);
        owned.add (portaKnob); addAndMakeVisible (portaKnob);
        portaLever = new Jp8Lever (p, ids::portamentoOn, 2, cLeverDark);
        owned.add (portaLever); addAndMakeVisible (portaLever);

        bend = new RubberWheel (p, RubberWheel::Bend, "BEND");
        mod = new RubberWheel (p, RubberWheel::Mod, "MOD");
        owned.add (bend); owned.add (mod);
        addAndMakeVisible (bend); addAndMakeVisible (mod);

        const Rectangle<int> init[8] = { { 12, 16, 28, 78 }, { 40, 16, 28, 78 }, { 68, 16, 28, 78 }, { 96, 16, 28, 78 },
                                         { 126, 18, 64, 64 }, { 188, 28, 40, 44 },
                                         { 14, 106, 96, 34 }, { 120, 106, 98, 34 } };
        for (int i = 0; i < 8; ++i) baseBounds[i] = init[i];
    }

    void resized() override
    {
        const float sx = (float) getWidth() / 232.0f, sy = (float) getHeight() / 146.0f;
        for (int i = 0; i < 4; ++i) sliders[i]->setBounds (scaled (baseBounds[i], sx, sy));
        portaKnob->setBounds (scaled (baseBounds[4], sx, sy));
        portaLever->setBounds (scaled (baseBounds[5], sx, sy));
        bend->setBounds (scaled (baseBounds[6], sx, sy));
        mod->setBounds (scaled (baseBounds[7], sx, sy));
    }

    void paint (Graphics& g) override
    {
        const float sx = (float) getWidth() / 232.0f, sy = (float) getHeight() / 146.0f;
        const Graphics::ScopedSaveState ss (g);
        g.addTransform (AffineTransform::scale (sx, sy));

        g.setColour (Colour (0x70000000));
        g.fillRoundedRectangle (0.8f, 2.0f, 230.4f, 144.0f, 5.0f);
        g.setGradientFill (ColourGradient (Colour (0xff242528), 0.0f, 0.0f,
                                           Colour (0xff191a1d), 0.0f, 146.0f, false));
        g.fillRoundedRectangle (0.0f, 0.0f, 232.0f, 146.0f, 5.0f);
        g.setColour (Colour (0xff3a3c40));
        g.drawRoundedRectangle (0.5f, 0.5f, 231.0f, 145.0f, 5.0f, 1.0f);
        g.setColour (Colour (0x22ffffff));
        g.drawLine (8.0f, 1.6f, 224.0f, 1.6f, 0.8f);

        silkText (g, "LFO MODULATION", 10.0f, 3.0f, 112.0f, 10.0f, 6.6f, true, cSilk, Justification::centredLeft, 0.08f);
        silkText (g, "PORTAMENTO", 120.0f, 3.0f, 104.0f, 10.0f, 6.6f, true, cSilk, Justification::centred, 0.08f);
        g.setColour (Colour (0x1cffffff)); g.fillRect (12.0f, 14.0f, 108.0f, 1.0f);
        g.setColour (Colour (0x1cffffff)); g.fillRect (128.0f, 14.0f, 96.0f, 1.0f);

        static const char* const names[4] = { "VCO", "VCF", "VCA", "PWM" };
        const float cxs[4] = { 26.0f, 54.0f, 82.0f, 110.0f };
        for (int i = 0; i < 4; ++i)
            silkText (g, names[i], cxs[i] - 13.0f, 95.0f, 26.0f, 10.0f, 6.2f, true, cSilkDim);

        silkText (g, "TIME", 138.0f, 80.0f, 42.0f, 10.0f, 6.2f, true, cSilkDim);
        silkText (g, "ON", 200.0f, 15.0f, 16.0f, 9.0f, 5.8f, true, cSilkDim);
        silkText (g, "OFF", 200.0f, 78.0f, 18.0f, 9.0f, 5.8f, true, cSilkDim);

        g.setColour (Colour (0x1cffffff)); g.fillRect (124.0f, 94.0f, 102.0f, 1.0f);
    }

private:
    Jp8Processor* p = nullptr;
    OwnedArray<Component> owned;
    Jp8MiniSlider* sliders[4] = {};
    Jp8Knob* portaKnob = nullptr;
    Jp8Lever* portaLever = nullptr;
    RubberWheel* bend = nullptr;
    RubberWheel* mod = nullptr;
    Rectangle<int> baseBounds[8];

    static Rectangle<int> scaled (Rectangle<int> r, float sx, float sy)
    {
        return { roundToInt (r.getX() * sx), roundToInt (r.getY() * sy),
                 jmax (1, roundToInt (r.getWidth() * sx)), jmax (1, roundToInt (r.getHeight() * sy)) };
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
    LevelMeter* meter = nullptr;
    KeyboardComponent* keys = nullptr;
    PerformancePanel* perf = nullptr;

    Image panelTex, stripTex;
    int selectedBank = 0, lastCur = -999, flash = 0;
    bool lastManual = false;

    Impl (Jp8Editor& e, Jp8Processor& p) : ed (e), proc (p) { build(); }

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
                        Colour col = cLeverDark)
    {
        auto* c = new Jp8Lever (proc, id, positions, col);
        owned.add (c);
        ed.addAndMakeVisible (c);
        placed.push_back ({ c, { cx - 20.0f, cy - height * 0.5f, 40.0f, height } });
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

        // ================= TOP PANEL =================
        // MASTER
        addKnob (ids::volume, 93.0f, 134.0f, 76.0f);
        addKnob (ids::balance, 93.0f, 256.0f, 56.0f);
        addKnob (ids::masterTune, 93.0f, 354.0f, 54.0f);

        // LFO
        addKnob (ids::lfoRate, 204.0f, 146.0f, 54.0f);
        addLever (ids::lfoWave, 4, 274.0f, 166.0f, 94.0f);
        addLever (ids::lfoDelay, 4, 204.0f, 318.0f, 94.0f);

        // VCO MODULATOR
        addKnob (ids::vcoModLfo, 352.0f, 148.0f, 44.0f);
        addKnob (ids::vcoModEnv, 410.0f, 148.0f, 44.0f);
        addLever (ids::vcoModDest, 3, 502.0f, 158.0f, 68.0f);
        addKnob (ids::pwmAmount, 352.0f, 284.0f, 44.0f);
        addLever (ids::pwmSource, 3, 502.0f, 284.0f, 68.0f);
        addKnob (ids::crossMod, 438.0f, 388.0f, 44.0f);

        // VCO-1
        addLever (ids::vco1Range, 4, 608.0f, 236.0f, 140.0f, cLeverDark);
        addLever (ids::vco1Wave, 4, 690.0f, 236.0f, 140.0f, cLeverDark);

        // VCO-2
        addLever (ids::vco2Range, 4, 774.0f, 236.0f, 140.0f, cLeverDark);
        addKnob (ids::vco2Fine, 878.0f, 186.0f, 46.0f);
        addLever (ids::vco2Wave, 4, 946.0f, 236.0f, 140.0f, cLeverDark);
        addLever (ids::vco2Sync, 2, 770.0f, 368.0f, 58.0f);
        addLever (ids::vco2LowFreq, 2, 842.0f, 368.0f, 58.0f);
        addKnob (ids::sourceMix, 936.0f, 362.0f, 46.0f);

        // HPF
        addLever (ids::hpfCutoff, 5, 1024.0f, 230.0f, 130.0f);

        // VCF
        addKnob (ids::vcfCutoff, 1156.0f, 154.0f, 86.0f);
        addKnob (ids::vcfRes, 1276.0f, 150.0f, 68.0f);
        addKnob (ids::vcfEnvAmt, 1372.0f, 162.0f, 52.0f);
        addKnob (ids::vcfLfoAmt, 1128.0f, 312.0f, 40.0f);
        addKnob (ids::vcfKbd, 1192.0f, 312.0f, 40.0f);
        addLever (ids::vcfSlope, 2, 1266.0f, 318.0f, 62.0f);
        addLever (ids::vcfEnvSel, 2, 1340.0f, 318.0f, 62.0f);

        // VCA
        addKnob (ids::vcaLevel, 1484.0f, 164.0f, 66.0f);
        addKnob (ids::vcaLfoAmt, 1484.0f, 316.0f, 42.0f);

        // ENV-1
        const float env1X[4] = { 1567.0f, 1617.0f, 1667.0f, 1717.0f };
        addKnob (ids::env1A, env1X[0], 158.0f, 36.0f);
        addKnob (ids::env1D, env1X[1], 158.0f, 36.0f);
        addKnob (ids::env1S, env1X[2], 158.0f, 36.0f);
        addKnob (ids::env1R, env1X[3], 158.0f, 36.0f);
        addLever (ids::env1Kbd, 2, 1580.0f, 328.0f, 58.0f);
        addLever (ids::env1Polarity, 2, 1690.0f, 328.0f, 58.0f);

        // ENV-2
        const float env2X[4] = { 1766.0f, 1816.0f, 1866.0f, 1916.0f };
        addKnob (ids::env2A, env2X[0], 158.0f, 36.0f);
        addKnob (ids::env2D, env2X[1], 158.0f, 36.0f);
        addKnob (ids::env2S, env2X[2], 158.0f, 36.0f);
        addKnob (ids::env2R, env2X[3], 158.0f, 36.0f);
        addLever (ids::env2Kbd, 2, 1820.0f, 328.0f, 58.0f);

        // ================= MIDDLE CONTROL STRIP =================
        const Colour cream (0xffdcd1b3), creamInk (0xff2b261d);
        const Colour arpCols[8] = {
            Colour (0xffd9c987), Colour (0xffdfc45c), Colour (0xffcf9b5c), Colour (0xffb97639),
            Colour (0xffb45333), Colour (0xff9d302c), Colour (0xff7f262b), Colour (0xff571f26) };
        static const char* const arpLabels[8] = { "1", "2", "3", "4", "UP", "DOWN", "U/D", "RND" };
        for (int i = 0; i < 8; ++i)
        {
            const float x = (i < 4) ? (32.0f + (float) i * 62.0f) : (292.0f + (float) (i - 4) * 62.0f);
            const Colour ink = (i >= 4) ? Colour (0xfff4ece0) : Colour (0xff241f14);
            if (i < 4) addChoice (ids::arpRange, (float) (i + 1), arpLabels[i], arpCols[i], ink, x, 502.0f, 54.0f, 64.0f);
            else       addChoice (ids::arpMode, (float) (i - 3), arpLabels[i], arpCols[i], ink, x, 502.0f, 54.0f, 64.0f);
        }
        addKnob (ids::arpRate, 590.0f, 548.0f, 58.0f);

        // Assign mode: cream caps like the original hardware.
        addChoice (ids::assignMode, 0.0f, "SOLO",   cream, creamInk, 656.0f, 504.0f, 82.0f, 62.0f);
        addChoice (ids::assignMode, 1.0f, "UNISON", cream, creamInk, 746.0f, 504.0f, 82.0f, 62.0f);
        addChoice (ids::assignMode, 2.0f, "POLY-1", cream, creamInk, 836.0f, 504.0f, 82.0f, 62.0f);
        addChoice (ids::assignMode, 3.0f, "POLY-2", cream, creamInk, 926.0f, 504.0f, 82.0f, 62.0f);
        addChoice (ids::keyHold, 1.0f, "HOLD", Colour (0xff4d9957), Colour (0xff10220f),
                   656.0f, 584.0f, 82.0f, 60.0f, true);
        addChoice (ids::portamentoOn, 1.0f, "PORTA", Colour (0xffa9b795), Colour (0xff202416),
                   746.0f, 584.0f, 82.0f, 60.0f, true);
        addKnob (ids::portamentoTime, 938.0f, 594.0f, 60.0f);

        // Patch memory display + buttons.
        display = new PatchDisplay();
        owned.add (display);
        ed.addAndMakeVisible (display);
        placed.push_back ({ display, { 1060.0f, 494.0f, 208.0f, 118.0f } });

        manualBtn = addFree ("MANUAL", Colour (0xff4f9e59), Colour (0xff10220f), 1060.0f, 624.0f, 100.0f, 40.0f, [this]
        {
            proc.setManual (true);
            syncState();
        });
        writeBtn = addFree ("WRITE", Colour (0xffbd5730), Colour (0xfff4ebdd), 1170.0f, 624.0f, 100.0f, 40.0f, [this]
        {
            proc.writePatch();
            flash = 12;
            syncState();
        });

        const Colour presetCols[8] = {
            Colour (0xffd7bf43), Colour (0xffd8b93b), Colour (0xffd4ab34), Colour (0xffd19f30),
            Colour (0xffcf8b2f), Colour (0xffc97a2a), Colour (0xffc06628), Colour (0xffb45825) };
        for (int i = 0; i < 8; ++i)
        {
            const float bx = 1288.0f + (float) i * 54.0f;
            auto* pb = addFree (String (i + 1), cream, creamInk, bx, 500.0f, 48.0f, 58.0f, [this, i]
            {
                proc.loadPatch (selectedBank * 8 + i);
                syncState();
            });
            progBtns.add (pb);
            auto* bb = addFree (String::charToString ((juce::juce_wchar) ('A' + i)), presetCols[i], creamInk,
                                bx, 584.0f, 48.0f, 58.0f, [this, i]
            {
                selectedBank = i;
                syncState();
            });
            bankBtns.add (bb);
        }

        // Voice LEDs + level meter.
        leds = new VoiceLeds();
        owned.add (leds);
        ed.addAndMakeVisible (leds);
        placed.push_back ({ leds, { 1740.0f, 488.0f, 196.0f, 28.0f } });

        meter = new LevelMeter();
        owned.add (meter);
        ed.addAndMakeVisible (meter);
        placed.push_back ({ meter, { 1748.0f, 592.0f, 72.0f, 34.0f } });

        // ================= KEYBOARD + PERFORMANCE PANEL =================
        perf = new PerformancePanel (proc);
        owned.add (perf);
        ed.addAndMakeVisible (perf);
        placed.push_back ({ perf, { 20.0f, 720.0f, 232.0f, 146.0f } });

        keys = new KeyboardComponent (proc);
        owned.add (keys);
        ed.addAndMakeVisible (keys);
        placed.push_back ({ keys, { 258.0f, 720.0f, 1682.0f, 146.0f } });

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
        if (meter) meter->setLevel (mx);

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
        paintKeyboardHull (g);
        paintFooter (g);
    }

    void paintChassis (Graphics& g)
    {
        g.setGradientFill (ColourGradient (Colour (0xff16171a), 0.0f, 0.0f,
                                           Colour (0xff090a0b), 0.0f, kDesH, false));
        g.fillRect (0.0f, 0.0f, kDesW, kDesH);

        // Top bezel with vent slots, like the rear grille of the original.
        g.setGradientFill (ColourGradient (Colour (0xff191a1d), 0.0f, 0.0f,
                                           Colour (0xff101113), 0.0f, 34.0f, false));
        g.fillRect (0.0f, 0.0f, kDesW, 34.0f);
        for (int i = 0; i < 74; ++i)
        {
            const float x = 22.0f + (float) i * 20.0f;
            g.setColour (Colour (0xff050506));
            g.fillRoundedRectangle (x, 11.0f, 12.0f, 5.0f, 2.5f);
            g.setColour (Colour (0x22ffffff));
            g.drawLine (x + 2.0f, 16.6f, x + 10.0f, 16.6f, 0.7f);
        }
        g.setColour (Colour (0xff3a3c40));
        g.fillRect (0.0f, 33.0f, kDesW, 1.0f);
        g.setColour (Colour (0xff060607));
        g.fillRect (0.0f, 34.0f, kDesW, 2.0f);

        // Compact corner nameplate.
        const Rectangle<float> plate (1748.0f, 6.0f, 190.0f, 24.0f);
        g.setColour (Colour (0xff1c1d20));
        g.fillRoundedRectangle (plate, 3.0f);
        g.setColour (Colour (0xff4f5155));
        g.drawRoundedRectangle (plate, 3.0f, 1.0f);
        g.setColour (Colour (0x22ffffff));
        g.drawLine (plate.getX() + 4.0f, plate.getY() + 1.3f, plate.getRight() - 4.0f, plate.getY() + 1.3f, 0.7f);
        drawText (g, "JUPITER-8", plate.getX(), plate.getY() + 0.5f, plate.getWidth(), 21.0f,
                  logoFont (15.5f), Colour (0xffe9e5da));
        drawText (g, "PROGRAMMABLE POLYPHONIC SYNTHESIZER", 1510.0f, 13.0f, 226.0f, 10.0f,
                  silkFont (5.8f), Colour (0xff7f8081), Justification::centredRight);
    }

    void paintPanelSurface (Graphics& g, const Image& tex, Rectangle<float> r)
    {
        Path clip;
        clip.addRoundedRectangle (r, 7.0f);
        {
            const Graphics::ScopedSaveState ss (g);
            g.reduceClipRegion (clip);
            g.drawImageAt (tex, (int) r.getX(), (int) r.getY());
            g.setGradientFill (ColourGradient (Colour (0x10ffffff), r.getX(), r.getY(),
                                               Colour (0x26000000), r.getX(), r.getBottom(), false));
            g.fillRect (r);
        }
        g.setColour (Colour (0x44000000));
        g.fillRoundedRectangle (r.getX() + 2.0f, r.getY() + 3.0f, r.getWidth() - 2.0f, r.getHeight() - 2.0f, 7.0f);
        {
            const Graphics::ScopedSaveState ss (g);
            Path inner;
            inner.addRoundedRectangle (r.reduced (1.0f), 6.5f);
            g.reduceClipRegion (inner);
            g.setColour (Colour (0xff404246));
            g.drawRoundedRectangle (r.reduced (0.7f), 7.0f, 1.2f);
            g.setColour (Colour (0x26ffffff));
            g.drawLine (r.getX() + 8.0f, r.getY() + 1.4f, r.getRight() - 8.0f, r.getY() + 1.4f, 1.0f);
            g.setColour (Colour (0x66000000));
            g.drawLine (r.getX() + 8.0f, r.getBottom() - 1.5f, r.getRight() - 8.0f, r.getBottom() - 1.5f, 1.2f);
        }
    }

    void sectionTitle (Graphics& g, const String& name, float x, float w)
    {
        g.setColour (cAccent);
        g.fillRect (x + 11.0f, 44.5f, 2.8f, 10.5f);
        silkText (g, name, x + 18.5f, 43.0f, w - 24.0f, 14.0f, 9.8f, true, cSilk,
                  Justification::centredLeft, 0.09f);
    }

    void divider (Graphics& g, float x)
    {
        g.setColour (Colour (0x26000000));
        g.fillRect (x + 0.7f, 64.0f, 1.0f, 372.0f);
        g.setColour (Colour (0x16ffffff));
        g.fillRect (x, 64.0f, 1.0f, 372.0f);
        g.setColour (Colour (0xff45474b));
        g.fillRect (x - 0.5f, 64.0f, 1.0f, 9.0f);
    }

    void knobLabel (Graphics& g, const String& s, float cx, float y, float w = 90.0f, float fs = 9.0f,
                    bool bold = true, float alpha = 0.94f)
    {
        silkText (g, s, cx - w * 0.5f, y, w, 13.0f, fs, bold, cSilk.withAlpha (alpha));
    }

    void detentLabels (Graphics& g, float cx, float cy, float H, int positions,
                       const StringArray& topToBottom, float x, float w = 38.0f, float fs = 8.0f)
    {
        for (int row = 0; row < positions; ++row)
        {
            const int idx = positions - 1 - row;
            const float y = leverY (cy, H, idx, positions);
            silkText (g, topToBottom[row], x, y - 6.0f, w, 12.0f, fs, true, cSilk.withAlpha (0.82f),
                      Justification::centredLeft);
        }
    }

    void waveDetents (Graphics& g, float cx, float cy, float H, int positions,
                      const int* glyphBottomToTop, float gx, float gw = 13.0f)
    {
        for (int idx = 0; idx < positions; ++idx)
        {
            const float y = leverY (cy, H, idx, positions);
            drawWaveGlyph (g, glyphBottomToTop[idx], gx, y, gw, gw * 0.74f, cSilk.withAlpha (0.86f));
        }
    }

    void paintMainPanel (Graphics& g)
    {
        const Rectangle<float> panel (10.0f, kPanelY, kDesW - 20.0f, kPanelH);
        paintPanelSurface (g, panelTex, panel);
        drawScrew (g, 20.0f, 44.0f); drawScrew (g, 1940.0f, 44.0f);
        drawScrew (g, 20.0f, 438.0f); drawScrew (g, 1940.0f, 438.0f);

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
        knobLabel (g, "VOLUME", 93.0f, 177.0f, 114.0f, 11.0f);
        knobLabel (g, "BALANCE", 93.0f, 292.0f, 114.0f, 10.0f);
        silkText (g, "L", 58.0f, 250.0f, 16.0f, 13.0f, 8.2f, true, cSilkDim);
        silkText (g, "R", 130.0f, 250.0f, 16.0f, 13.0f, 8.2f, true, cSilkDim);
        knobLabel (g, "MASTER TUNE", 93.0f, 386.0f, 140.0f, 9.8f);
        silkText (g, "-", 58.0f, 347.0f, 16.0f, 13.0f, 9.0f, true, cSilkDim);
        silkText (g, "+", 128.0f, 347.0f, 16.0f, 13.0f, 9.0f, true, cSilkDim);
        silkText (g, "8 VOICE", 38.0f, 420.0f, 110.0f, 10.0f, 6.2f, false, cSilk.withAlpha (0.4f));

        // ---- LFO ----
        silkText (g, "WAVE FORM", 234.0f, 86.0f, 82.0f, 13.0f, 8.8f, true, cSilk);
        static const int lfoGlyphs[4] = { 0, 1, 3, 5 };
        waveDetents (g, 274.0f, 166.0f, 94.0f, 4, lfoGlyphs, 301.0f, 16.0f);
        knobLabel (g, "RATE", 204.0f, 184.0f, 80.0f, 9.8f);
        silkText (g, "0.05 - 40 Hz", 166.0f, 199.0f, 80.0f, 12.0f, 7.0f, false, cSilkDim.withAlpha (0.85f));
        silkText (g, "DELAY TIME", 158.0f, 246.0f, 96.0f, 13.0f, 9.0f, true, cSilk);
        detentLabels (g, 204.0f, 318.0f, 94.0f, 4, { "3", "2", "1", "OFF" }, 228.0f, 34.0f, 8.8f);
        silkText (g, "VR1  VR2", S1 + 11.0f, 420.0f, 70.0f, 10.0f, 6.2f, false, cSilk.withAlpha (0.4f), Justification::centredLeft);

        // ---- VCO MODULATOR ----
        knobLabel (g, "FREQ MOD", 378.0f, 83.0f, 102.0f, 9.4f);
        knobLabel (g, "LFO", 352.0f, 182.0f, 56.0f, 8.8f, true, 0.92f);
        knobLabel (g, "ENV", 410.0f, 182.0f, 56.0f, 8.8f, true, 0.92f);
        silkText (g, "DEST", 468.0f, 84.0f, 68.0f, 13.0f, 9.0f, true, cSilk);
        detentLabels (g, 502.0f, 158.0f, 68.0f, 3, { "VCO-2", "BOTH", "VCO-1" }, 526.0f, 36.0f, 7.8f);
        g.setColour (Colour (0x1cffffff)); g.fillRect (330.0f, 206.0f, 220.0f, 1.0f);
        g.setColour (Colour (0x40000000)); g.fillRect (330.0f, 207.0f, 220.0f, 1.0f);
        silkText (g, "PWM", 322.0f, 220.0f, 60.0f, 13.0f, 9.2f, true, cSilk);
        knobLabel (g, "AMOUNT", 352.0f, 319.0f, 66.0f, 8.2f, true, 0.88f);
        silkText (g, "SRC", 468.0f, 220.0f, 68.0f, 13.0f, 9.0f, true, cSilk);
        detentLabels (g, 502.0f, 284.0f, 68.0f, 3, { "ENV-1", "MANUAL", "LFO" }, 526.0f, 36.0f, 7.4f);
        knobLabel (g, "CROSS MOD", 438.0f, 336.0f, 96.0f, 8.8f);
        silkText (g, "VR3 - VR6", S2 + 11.0f, 420.0f, 80.0f, 10.0f, 6.2f, false, cSilk.withAlpha (0.4f), Justification::centredLeft);

        // ---- VCO-1 ----
        silkText (g, "RANGE", 572.0f, 106.0f, 72.0f, 14.0f, 9.8f, true, cSilk);
        detentLabels (g, 608.0f, 236.0f, 140.0f, 4, { "2'", "4'", "8'", "16'" }, 628.0f, 36.0f, 10.2f);
        silkText (g, "WAVEFORM", 658.0f, 106.0f, 84.0f, 14.0f, 9.0f, true, cSilk);
        static const int v1Glyphs[4] = { 4, 1, 2, 3 };
        waveDetents (g, 690.0f, 236.0f, 140.0f, 4, v1Glyphs, 725.0f, 17.0f);
        silkText (g, "3046 EXPO PAIR", S3 + 11.0f, 420.0f, 100.0f, 10.0f, 6.2f, false, cSilk.withAlpha (0.42f), Justification::centredLeft);

        // ---- VCO-2 ----
        silkText (g, "RANGE", 742.0f, 106.0f, 64.0f, 14.0f, 9.8f, true, cSilk);
        detentLabels (g, 774.0f, 236.0f, 140.0f, 4, { "2'", "4'", "8'", "16'" }, 798.0f, 34.0f, 10.2f);
        knobLabel (g, "FINE TUNE", 878.0f, 122.0f, 88.0f, 9.4f);
        silkText (g, "WAVEFORM", 902.0f, 106.0f, 88.0f, 14.0f, 9.0f, true, cSilk);
        static const int v2Glyphs[4] = { 0, 1, 2, 5 };
        waveDetents (g, 946.0f, 236.0f, 140.0f, 4, v2Glyphs, 976.0f, 17.0f);
        g.setColour (Colour (0x1cffffff)); g.fillRect (752.0f, 302.0f, 232.0f, 1.0f);
        g.setColour (Colour (0x40000000)); g.fillRect (752.0f, 303.0f, 232.0f, 1.0f);
        silkText (g, "SYNC", 744.0f, 311.0f, 56.0f, 13.0f, 9.0f, true, cSilk);
        detentLabels (g, 770.0f, 368.0f, 58.0f, 2, { "ON", "OFF" }, 792.0f, 28.0f, 8.2f);
        silkText (g, "LO FREQ", 806.0f, 311.0f, 72.0f, 13.0f, 8.8f, true, cSilk);
        detentLabels (g, 842.0f, 368.0f, 58.0f, 2, { "LOW", "NORM" }, 864.0f, 30.0f, 7.4f);
        silkText (g, "SOURCE MIX", 882.0f, 308.0f, 110.0f, 13.0f, 8.8f, true, cSilk);
        silkText (g, "VCO-1", 880.0f, 402.0f, 42.0f, 12.0f, 7.4f, false, cSilkDim, Justification::centredRight);
        silkText (g, "VCO-2", 936.0f, 402.0f, 42.0f, 12.0f, 7.4f, false, cSilkDim, Justification::centredLeft);
        silkText (g, "3046 / SYNC", S4 + 10.0f, 420.0f, 90.0f, 10.0f, 6.2f, false, cSilk.withAlpha (0.42f), Justification::centredLeft);

        // ---- HPF ----
        silkText (g, "CUT OFF", 984.0f, 107.0f, 82.0f, 14.0f, 9.8f, true, cSilk);
        detentLabels (g, 1024.0f, 230.0f, 130.0f, 5, { "4", "3", "2", "1", "OFF" }, 1048.0f, 34.0f, 9.4f);
        silkText (g, "VR10", 1000.0f, 128.0f, 50.0f, 10.0f, 7.0f, false, cSilk.withAlpha (0.68f));
        silkText (g, "26A / TR19A", S5 + 9.0f, 420.0f, 80.0f, 10.0f, 6.2f, false, cSilk.withAlpha (0.42f), Justification::centredLeft);

        // ---- VCF ----
        knobLabel (g, "CUTOFF", 1156.0f, 206.0f, 124.0f, 11.6f);
        knobLabel (g, "RESONANCE", 1276.0f, 198.0f, 136.0f, 10.2f);
        knobLabel (g, "ENV AMT", 1372.0f, 201.0f, 72.0f, 8.8f);
        g.setColour (Colour (0x1cffffff)); g.fillRect (1096.0f, 242.0f, 316.0f, 1.0f);
        g.setColour (Colour (0x40000000)); g.fillRect (1096.0f, 243.0f, 316.0f, 1.0f);
        knobLabel (g, "LFO MOD", 1128.0f, 262.0f, 66.0f, 8.8f, true, 0.92f);
        knobLabel (g, "KYBD", 1192.0f, 262.0f, 62.0f, 9.0f, true, 0.92f);
        silkText (g, "SLOPE", 1236.0f, 261.0f, 62.0f, 14.0f, 9.2f, true, cSilk);
        detentLabels (g, 1266.0f, 318.0f, 62.0f, 2, { "12", "24" }, 1290.0f, 26.0f, 8.8f);
        silkText (g, "ENV", 1312.0f, 261.0f, 56.0f, 14.0f, 9.2f, true, cSilk);
        detentLabels (g, 1340.0f, 318.0f, 62.0f, 2, { "2", "1" }, 1364.0f, 22.0f, 8.8f);
        silkText (g, "IR3109 4-POLE OTA LADDER", 1094.0f, 416.0f, 220.0f, 11.0f, 6.6f, false,
                  cSilk.withAlpha (0.5f), Justification::centredLeft);
        silkText (g, "24/12 dB PER OCTAVE", 1094.0f, 428.0f, 170.0f, 10.0f, 6.0f, false,
                  cSilk.withAlpha (0.38f), Justification::centredLeft);

        // ---- VCA ----
        knobLabel (g, "LEVEL", 1484.0f, 204.0f, 90.0f, 10.4f);
        g.setColour (Colour (0x1cffffff)); g.fillRect (1436.0f, 242.0f, 98.0f, 1.0f);
        g.setColour (Colour (0x40000000)); g.fillRect (1436.0f, 243.0f, 98.0f, 1.0f);
        knobLabel (g, "LFO MOD", 1484.0f, 264.0f, 84.0f, 8.8f, true, 0.92f);
        silkText (g, "TL458", S7 + 10.0f, 420.0f, 60.0f, 10.0f, 6.2f, false, cSilk.withAlpha (0.42f), Justification::centredLeft);

        // ---- ENV-1 / ENV-2 ----
        static const char* const envLetters[4] = { "A", "D", "S", "R" };
        static const char* const envNames[4] = { "ATTACK", "DECAY", "SUSTAIN", "RELEASE" };
        const float e1x[4] = { 1567.0f, 1617.0f, 1667.0f, 1717.0f };
        const float e2x[4] = { 1766.0f, 1816.0f, 1866.0f, 1916.0f };
        for (int i = 0; i < 4; ++i)
        {
            silkText (g, envLetters[i], e1x[i] - 12.0f, 102.0f, 24.0f, 18.0f, 12.2f, true, cSilk);
            silkText (g, envNames[i], e1x[i] - 25.0f, 184.0f, 50.0f, 13.0f, 7.8f, false, cSilkDim.withAlpha (0.94f));
            silkText (g, envLetters[i], e2x[i] - 12.0f, 102.0f, 24.0f, 18.0f, 12.2f, true, cSilk);
            silkText (g, envNames[i], e2x[i] - 25.0f, 184.0f, 50.0f, 13.0f, 7.8f, false, cSilkDim.withAlpha (0.94f));
        }
        silkText (g, "KBD FOLLOW", 1530.0f, 262.0f, 100.0f, 14.0f, 9.0f, true, cSilk);
        detentLabels (g, 1580.0f, 328.0f, 58.0f, 2, { "ON", "OFF" }, 1602.0f, 30.0f, 8.2f);
        silkText (g, "POLARITY", 1648.0f, 262.0f, 84.0f, 14.0f, 9.0f, true, cSilk);
        detentLabels (g, 1690.0f, 328.0f, 58.0f, 2, { "-", "+" }, 1712.0f, 20.0f, 9.0f);
        silkText (g, "IR3R01", S8 + 11.0f, 420.0f, 60.0f, 10.0f, 6.2f, false, cSilk.withAlpha (0.42f), Justification::centredLeft);

        silkText (g, "KBD FOLLOW", 1776.0f, 262.0f, 100.0f, 14.0f, 9.0f, true, cSilk);
        detentLabels (g, 1820.0f, 328.0f, 58.0f, 2, { "ON", "OFF" }, 1842.0f, 30.0f, 8.2f);
        silkText (g, "IR3R01", S9 + 11.0f, 420.0f, 60.0f, 10.0f, 6.2f, false, cSilk.withAlpha (0.42f), Justification::centredLeft);
    }

    void stripDivider (Graphics& g, float x)
    {
        g.setColour (Colour (0x56000000)); g.fillRect (x + 0.8f, 470.0f, 1.0f, 198.0f);
        g.setColour (Colour (0x14ffffff)); g.fillRect (x, 470.0f, 1.0f, 198.0f);
    }

    void bracket (Graphics& g, float x1, float x2, float y, bool ticksDown = true)
    {
        g.setColour (Colour (0xffd8d5cb).withAlpha (0.5f));
        g.fillRect (x1, y, x2 - x1, 1.0f);
        const float dy = ticksDown ? 4.0f : -4.0f;
        g.fillRect (x1, y, 1.0f, dy);
        g.fillRect (x2 - 1.0f, y, 1.0f, dy);
    }

    void paintLowerStrip (Graphics& g)
    {
        const Rectangle<float> strip (10.0f, kStripY, kDesW - 20.0f, kStripH);
        paintPanelSurface (g, stripTex, strip);
        drawScrew (g, 20.0f, 466.0f); drawScrew (g, 1940.0f, 466.0f);
        drawScrew (g, 20.0f, 678.0f); drawScrew (g, 1940.0f, 678.0f);
        stripDivider (g, 642.0f);
        stripDivider (g, 1040.0f);
        stripDivider (g, 1728.0f);

        // ---- ARPEGGIO ----
        silkText (g, "ARPEGGIO", 32.0f, 468.0f, 500.0f, 13.0f, 8.8f, true, cSilk, Justification::centred, 0.12f);
        bracket (g, 32.0f, 532.0f, 486.0f, true);
        bracket (g, 32.0f, 272.0f, 576.0f, false);
        bracket (g, 292.0f, 532.0f, 576.0f, false);
        silkText (g, "RANGE", 32.0f, 582.0f, 240.0f, 11.0f, 7.2f, true, cSilkDim);
        silkText (g, "MODE", 292.0f, 582.0f, 240.0f, 11.0f, 7.2f, true, cSilkDim);
        silkText (g, "RATE", 556.0f, 474.0f, 68.0f, 12.0f, 8.4f, true, cSilkDim);
        silkText (g, "1 - 20 Hz", 556.0f, 594.0f, 68.0f, 11.0f, 7.0f, false, cSilkDim.withAlpha (0.86f));

        // ---- ASSIGN MODE ----
        silkText (g, "ASSIGN MODE", 656.0f, 468.0f, 352.0f, 13.0f, 8.8f, true, cSilk, Justification::centred, 0.12f);
        bracket (g, 656.0f, 1008.0f, 486.0f, true);
        silkText (g, "PORTA TIME", 890.0f, 648.0f, 96.0f, 12.0f, 8.0f, true, cSilkDim);

        // ---- PATCH MEMORY ----
        silkText (g, "PATCH MEMORY", 1060.0f, 470.0f, 210.0f, 13.0f, 7.8f, true, cSilk, Justification::centredLeft, 0.10f);
        silkText (g, "PATCH NUMBER 1-8", 1288.0f, 470.0f, 426.0f, 12.0f, 7.8f, true, cSilk, Justification::centred, 0.10f);
        bracket (g, 1288.0f, 1714.0f, 490.0f, true);
        silkText (g, "PATCH PRESET  A - H", 1288.0f, 562.0f, 426.0f, 12.0f, 7.8f, true, cSilk, Justification::centred, 0.10f);
        bracket (g, 1288.0f, 1714.0f, 578.0f, true);

        // ---- VOICE + patch name + outputs ----
        silkText (g, "VOICE", 1748.0f, 466.0f, 100.0f, 14.0f, 9.8f, true, cSilk, Justification::centredLeft, 0.10f);
        const int cur = proc.getCurrentPatchIndex();
        const bool man = proc.isManual();
        const String patchName = man ? String ("MANUAL") : proc.getPatchName (cur);
        silkText (g, patchName, 1748.0f, 524.0f, 184.0f, 18.0f, 12.0f, true,
                  man ? Colour (0xffe39a5f) : Colour (0xffeee8da), Justification::centredLeft, 0.05f);
        silkText (g, "8 VOICES / 2 VCO", 1748.0f, 548.0f, 184.0f, 11.0f, 7.4f, false, cSilkDim.withAlpha (0.9f), Justification::centredLeft);
        silkText (g, "IR3109 VCF / IR3R01 ENV", 1748.0f, 562.0f, 184.0f, 11.0f, 7.4f, false, cSilkDim.withAlpha (0.9f), Justification::centredLeft);
        silkText (g, "2x OVERSAMPLED DSP / VST3", 1748.0f, 576.0f, 184.0f, 11.0f, 7.4f, false, cSilkDim.withAlpha (0.9f), Justification::centredLeft);

        // Jacks + pilot LED.
        drawJack (g, 1786.0f, 646.0f, 11.5f);
        drawJack (g, 1862.0f, 646.0f, 11.5f);
        silkText (g, "PHONES", 1756.0f, 661.0f, 60.0f, 11.0f, 7.2f, true, cSilk);
        silkText (g, "MAIN OUT", 1828.0f, 661.0f, 68.0f, 11.0f, 7.2f, true, cSilk);
        const float px = 1908.0f, py = 640.0f;
        g.setColour (Colour (0x66ff602e));
        g.fillEllipse (px - 7.0f, py - 7.0f, 14.0f, 14.0f);
        g.setColour (Colour (0xff0a0808));
        g.fillEllipse (px - 4.5f, py - 4.5f, 9.0f, 9.0f);
        g.setColour (Colour (0xffe24a24));
        g.fillEllipse (px - 3.2f, py - 3.2f, 6.4f, 6.4f);
        g.setColour (Colour (0xccffd8c0));
        g.fillEllipse (px - 1.4f, py - 1.7f, 2.2f, 2.2f);
        silkText (g, "POWER", 1882.0f, 651.0f, 52.0f, 10.0f, 6.2f, true, cSilkDim);

        // Bottom metal trim.
        g.setColour (Colour (0x55000000)); g.fillRect (22.0f, 680.0f, 1912.0f, 1.0f);
        g.setColour (Colour (0x16ffffff)); g.fillRect (22.0f, 681.0f, 1912.0f, 1.0f);
    }

    void paintKeyboardHull (Graphics& g)
    {
        const Rectangle<float> hull (12.0f, 712.0f, 1936.0f, 162.0f);
        g.setColour (Colour (0x66000000));
        g.fillRoundedRectangle (hull.translated (0.0f, 2.0f), 6.0f);
        g.setGradientFill (ColourGradient (Colour (0xff1a1b1e), hull.getX(), hull.getY(),
                                           Colour (0xff0c0d0f), hull.getX(), hull.getBottom(), false));
        g.fillRoundedRectangle (hull, 6.0f);
        g.setColour (Colour (0xff3d3f43));
        g.drawRoundedRectangle (hull, 6.0f, 1.2f);
        g.setColour (Colour (0x22ffffff));
        g.drawLine (hull.getX() + 10.0f, hull.getY() + 1.6f, hull.getRight() - 10.0f, hull.getY() + 1.6f, 1.0f);
    }

    void paintFooter (Graphics& g)
    {
        g.setColour (Colour (0xff0c0d0f));
        g.fillRect (0.0f, 878.0f, kDesW, 22.0f);
        g.setColour (Colour (0xff2c2e32));
        g.fillRect (0.0f, 878.0f, kDesW, 1.0f);
        silkText (g, "SEATER SATURN", 20.0f, 882.0f, 160.0f, 13.0f, 8.8f, true, Colour (0xffcfc9bc),
                  Justification::centredLeft, 0.12f);
        silkText (g, "SERVICE NOTES  /  OPH124  /  IR3109  /  IR3R01  /  circuit-level synthesis  /  2x oversampled",
                  440.0f, 883.0f, 1080.0f, 12.0f, 6.8f, false, Colour (0xff7d7f81));
        silkText (g, "64 PATCHES  /  8 VOICES  /  VST3", 1600.0f, 883.0f, 340.0f, 12.0f, 6.8f, false,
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
    setResizeLimits (1230, 565, 3920, 1800);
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