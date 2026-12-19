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
    constexpr float kDesH = 780.0f;

    // Horizontal section offsets for the widened main panel (base layout was 1640 wide).
    constexpr float kDxLfo  = 24.0f;
    constexpr float kDxMod  = 56.0f;
    constexpr float kDxVco1 = 108.0f;
    constexpr float kDxVco2 = 144.0f;
    constexpr float kDxHpf  = 216.0f;
    constexpr float kDxVcf  = 244.0f;
    constexpr float kDxVca  = 292.0f;
    constexpr float kDxEnv1 = 314.0f;
    constexpr float kDxEnv2 = 320.0f;

    const Colour cOrange    (0xffea5f20);
    const Colour cPanel     (0xff1c1d20);
    const Colour cText      (0xfff1f1ee);
    const Colour cDim       (0xffb2b5ba);
    const Colour cCream     (0xffe6ddc4);
    const Colour cAmber     (0xfff0ad38);
    const Colour cGreen     (0xff43bd62);
    const Colour cRed       (0xffe0523c);
    const Colour cRedLed    (0xffff3c1c);

    // Clean, non-skeuomorphic panel typography: Segoe UI for controls,
    // Century Gothic for the brand / logo blocks.
    // All engraving / label text is scaled up a little for readability.
    constexpr float kTextScale = 1.28f;
    Font uiFont (float size, bool bold = false)
    {
        return Font (FontOptions ("Segoe UI", size * 1.18f, bold ? Font::bold : Font::plain));
    }
    Font brandFont (float size, bool bold = true)
    {
        return Font (FontOptions ("Segoe UI", size * kTextScale, bold ? Font::bold : Font::plain)
                         .withKerningFactor (0.045f));
    }
    Font displayFont (float size, bool bold = true)
    {
        return Font (FontOptions ("Century Gothic", size * 1.12f, bold ? Font::bold : Font::plain)
                         .withKerningFactor (0.10f));
    }
    Font logoFont (float size)
    {
        return Font (FontOptions ("Century Gothic", size, Font::bold | Font::italic)
                         .withKerningFactor (0.02f));
    }

    void drawText (Graphics& g, const String& s, float x, float y, float w, float h,
                   const Font& f, Colour c, Justification j = Justification::centred)
    {
        g.setFont (f);
        g.setColour (c);
        g.drawText (s, Rectangle<float> (x, y, w, h), j, false);
    }

    void drawSectionHeader (Graphics& g, const String& name, float x, float y, float w, float h = 24.0f, float fontSize = 10.5f)
    {
        Rectangle<float> r (x, y, w, h);
        g.setColour (cOrange);
        g.fillRoundedRectangle (r, 3.0f);
        drawText (g, name, x, y, w, h, brandFont (fontSize), Colour (0xff151618));
    }

    void drawTicks (Graphics& g, float cx, float cy, float r0, float r1, int count, Colour c,
                    float startDeg = -135.0f, float endDeg = 135.0f, float thick = 1.1f)
    {
        g.setColour (c);
        for (int i = 0; i < count; ++i)
        {
            const float t = count > 1 ? (float) i / (float) (count - 1) : 0.0f;
            const float a = degreesToRadians (startDeg + (endDeg - startDeg) * t);
            g.drawLine (cx + std::sin (a) * r0, cy - std::cos (a) * r0,
                        cx + std::sin (a) * r1, cy - std::cos (a) * r1, thick);
        }
    }

    // waveform glyph types: 0 sine, 1 saw, 2 pulse, 3 square, 4 triangle, 5 noise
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

    void drawAroundText (Graphics& g, float cx, float cy, float radius, const char* const* labels, int n,
                         float fontH, Colour col, float startDeg = -135.0f, float endDeg = 135.0f)
    {
        for (int i = 0; i < n; ++i)
        {
            const float t = n > 1 ? (float) i / (float) (n - 1) : 0.0f;
            const float a = degreesToRadians (startDeg + (endDeg - startDeg) * t);
            const float px = cx + std::sin (a) * radius, py = cy - std::cos (a) * radius;
            drawText (g, labels[i], px - 21.0f, py - 6.0f, 42.0f, 12.0f, brandFont (fontH), col);
        }
    }

    void drawAroundGlyph (Graphics& g, float cx, float cy, float radius, const int* types, int n,
                          Colour col, float startDeg = -135.0f, float endDeg = 135.0f)
    {
        for (int i = 0; i < n; ++i)
        {
            const float t = n > 1 ? (float) i / (float) (n - 1) : 0.0f;
            const float a = degreesToRadians (startDeg + (endDeg - startDeg) * t);
            const float px = cx + std::sin (a) * radius, py = cy - std::cos (a) * radius;
            drawWaveGlyph (g, types[i], px, py, 12.0f, 9.0f, col);
        }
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
    float norm01() const { return param->convertTo0to1 (value); }

    bool discrete() const
    {
        if (dynamic_cast<AudioParameterChoice*> (param) != nullptr || dynamic_cast<AudioParameterBool*> (param) != nullptr)
            return true;
        if (auto* pf = dynamic_cast<AudioParameterFloat*> (param))
            return pf->range.interval > 0.0f;
        return false;
    }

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
class FaderControl : public ParamControl
{
public:
    FaderControl (Jp8Processor& p, const char* id) : ParamControl (p, id)
    {
        setMouseCursor (MouseCursor::UpDownResizeCursor);
    }

    float yForNorm (float n) const
    {
        return kPad + (1.0f - n) * ((float) getHeight() - 2.0f * kPad);
    }
    float normForY (float y) const
    {
        return jlimit (0.0f, 1.0f, 1.0f - (y - kPad) / ((float) getHeight() - 2.0f * kPad));
    }

    void paint (Graphics& g) override
    {
        const float w = (float) getWidth(), h = (float) getHeight(), cx = w * 0.5f;

        // tick ladder behind the slot
        for (int i = 0; i <= 10; ++i)
        {
            const float y = yForNorm (i / 10.0f);
            g.setColour (Colours::white.withAlpha (i % 5 == 0 ? 0.50f : 0.26f));
            const float inset = i % 5 == 0 ? 0.0f : 3.0f;
            g.fillRect (inset, y - 0.5f, w - 2.0f * inset, 1.0f);
        }

        // flat slot
        g.setColour (Colour (0xff0a0b0c));
        g.fillRoundedRectangle (cx - 2.0f, kPad - 2.0f, 4.0f, h - 2.0f * kPad + 4.0f, 2.0f);
        g.setColour (Colours::white.withAlpha (0.06f));
        g.fillRect (cx - 0.5f, kPad, 1.0f, h - 2.0f * kPad);

        // flat JP-8 style slider cap (no gradient, no shadow)
        const float y = yForNorm (norm01());
        const Rectangle<float> cap (cx - 11.0f, y - 6.5f, 22.0f, 13.0f);
        g.setColour (Colour (0xff25272b));
        g.fillRoundedRectangle (cap, 2.4f);
        g.setColour (Colour (0xff50535a));
        g.drawRoundedRectangle (cap, 2.4f, 1.0f);
        g.setColour (Colour (0xfff4f4f0));
        g.fillRect (cap.getX() + 2.5f, cap.getCentreY() - 1.0f, cap.getWidth() - 5.0f, 2.0f);
    }

    void mouseDown (const MouseEvent& e) override
    {
        markEdited();
        dragging = true;
        att->beginGesture();
        setFromY (e.position.y);
    }
    void mouseDrag (const MouseEvent& e) override
    {
        if (dragging) setFromY (e.position.y);
    }
    void mouseUp (const MouseEvent&) override
    {
        if (dragging) { att->endGesture(); dragging = false; }
    }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w) override
    {
        markEdited();
        const float n = jlimit (0.0f, 1.0f, norm01() + w.deltaY * 0.8f);
        setComplete (param->convertFrom0to1 (n));
    }
    void mouseDoubleClick (const MouseEvent&) override { resetToDefault(); }

private:
    static constexpr float kPad = 8.0f;
    bool dragging = false;

    void setFromY (float y)
    {
        setDuringDrag (param->convertFrom0to1 (normForY (y)));
    }
};

//==============================================================================
class KnobControl : public ParamControl
{
public:
    KnobControl (Jp8Processor& p, const char* id) : ParamControl (p, id)
    {
        setMouseCursor (MouseCursor::UpDownResizeCursor);
    }

    static constexpr float kStart = -2.3561945f; // -135 deg
    static constexpr float kEnd   =  2.3561945f; // +135 deg

    // Flat Jupiter-8 style knob: fluted black skirt, plain top face, white index line.
    void paint (Graphics& g) override
    {
        const float w = (float) getWidth(), h = (float) getHeight();
        const float cx = w * 0.5f, cy = h * 0.5f;
        const float r = jmin (w, h) * 0.5f - 3.0f;
        if (r < 4.0f) return;

        // fluted skirt (flat black, no gradient / shadow)
        g.setColour (Colour (0xff111214));
        g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);

        const int knurls = 34;
        for (int i = 0; i < knurls; ++i)
        {
            const float a = (float) i / (float) knurls * MathConstants<float>::twoPi;
            const float sx = cx + std::cos (a) * r * 0.80f, sy = cy + std::sin (a) * r * 0.80f;
            const float ex = cx + std::cos (a) * r * 0.985f, ey = cy + std::sin (a) * r * 0.985f;
            g.setColour (i % 2 == 0 ? Colour (0xff303237) : Colour (0xff060708));
            g.drawLine (sx, sy, ex, ey, jmax (1.0f, r * 0.075f));
        }

        // flat top face with a single hairline bevel
        const float fr = r * 0.70f;
        g.setColour (Colour (0xff202226));
        g.fillEllipse (cx - fr, cy - fr, fr * 2.0f, fr * 2.0f);
        g.setColour (Colour (0xff3c3f45));
        g.drawEllipse (cx - fr, cy - fr, fr * 2.0f, fr * 2.0f, 1.1f);
        g.setColour (Colour (0xff16181b));
        g.drawEllipse (cx - fr + 2.2f, cy - fr + 2.2f, fr * 2.0f - 4.4f, fr * 2.0f - 4.4f, 0.9f);

        // white pointer line from the centre to the skirt edge (Jupiter-8 look)
        const float a = kStart + (kEnd - kStart) * jlimit (0.0f, 1.0f, norm01());
        const float dx = std::sin (a), dy = -std::cos (a);
        Path p;
        p.startNewSubPath (cx + dx * fr * 0.06f, cy + dy * fr * 0.06f);
        p.lineTo (cx + dx * r * 0.94f, cy + dy * r * 0.94f);
        g.setColour (Colour (0xfff5f5f1));
        g.strokePath (p, PathStrokeType (jmax (2.2f, r * 0.15f), PathStrokeType::curved, PathStrokeType::rounded));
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
        if (!dragging) return;
        const float dy = e.position.y - lastY;
        lastY = e.position.y;

        if (discrete())
        {
            const float range = jmax (1.0f, maxVal() - minVal());
            accum -= dy * (1.0f / 34.0f) * range;
            const int step = accum > 0.5f ? 1 : (accum < -0.5f ? -1 : 0);
            if (step != 0)
            {
                accum -= (float) step;
                const float cur = jlimit (minVal(), maxVal(), std::round (value) + (float) step);
                setDuringDrag (cur);
            }
        }
        else
        {
            accum -= dy * (1.0f / 150.0f);
            const float n = jlimit (0.0f, 1.0f, dragStartNorm + accum);
            setDuringDrag (param->convertFrom0to1 (n));
        }
    }

    void mouseUp (const MouseEvent&) override
    {
        if (dragging) { att->endGesture(); dragging = false; }
    }

    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w) override
    {
        markEdited();
        if (discrete())
        {
            const float step = w.deltaY > 0 ? 1.0f : (w.deltaY < 0 ? -1.0f : 0.0f);
            setComplete (jlimit (minVal(), maxVal(), std::round (value) + step));
        }
        else
        {
            const float n = jlimit (0.0f, 1.0f, norm01() + w.deltaY * 0.06f);
            setComplete (param->convertFrom0to1 (n));
        }
    }
    void mouseDoubleClick (const MouseEvent&) override { resetToDefault(); }

private:
    bool dragging = false;
    float dragStartNorm = 0.0f, accum = 0.0f, lastY = 0.0f;
};

//==============================================================================
class SwitchControl : public ParamControl
{
public:
    SwitchControl (Jp8Processor& p, const char* id) : ParamControl (p, id)
    {
        setMouseCursor (MouseCursor::PointingHandCursor);
    }

    int steps() const { return jmax (1, (int) std::lround (maxVal() - minVal())); }
    int curIndex() const { return jlimit (0, steps(), (int) std::lround (value - minVal())); }

    void paint (Graphics& g) override
    {
        const float w = (float) getWidth(), h = (float) getHeight();
        const float cx = w * 0.5f;
        const float capR = jlimit (4.0f, 6.2f, w * 0.28f);
        const float topY = capR + 3.0f, botY = h - capR - 3.0f;

        // flat plate / slot
        g.setColour (Colour (0xff0c0d0f));
        g.fillRoundedRectangle (cx - 7.0f, 1.0f, 14.0f, h - 2.0f, 3.6f);
        g.setColour (Colour (0xff34373c));
        g.drawRoundedRectangle (cx - 7.0f, 1.0f, 14.0f, h - 2.0f, 3.6f, 1.0f);

        g.setColour (Colour (0xff020203));
        g.fillRoundedRectangle (cx - 2.2f, topY - 2.0f, 4.4f, botY - topY + 4.0f, 2.2f);

        const float t = (float) curIndex() / (float) steps();
        const float y = topY + t * (botY - topY);

        // flat slim lever thumb (no gradient, no gloss)
        g.setColour (Colour (0xffd7d9dc));
        g.fillEllipse (cx - capR, y - capR, capR * 2.0f, capR * 2.0f);
        g.setColour (Colour (0xff4d5056));
        g.drawEllipse (cx - capR, y - capR, capR * 2.0f, capR * 2.0f, 1.0f);
        g.setColour (Colour (0xff2b2d31));
        g.fillRect (cx - capR * 0.50f, y - 0.8f, capR, 1.6f);
    }

    void mouseDown (const MouseEvent& e) override
    {
        markEdited();
        setFromY (e.position.y);
    }
    void mouseDrag (const MouseEvent& e) override
    {
        setFromY (e.position.y);
    }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w) override
    {
        markEdited();
        const int dir = w.deltaY > 0 ? 1 : (w.deltaY < 0 ? -1 : 0);
        const int idx = jlimit (0, steps(), curIndex() + dir);
        setComplete (minVal() + (float) idx);
    }

private:
    void setFromY (float y)
    {
        const float h = (float) getHeight();
        const float capR = jlimit (4.0f, 6.2f, (float) getWidth() * 0.28f);
        const float topY = capR + 3.0f, botY = h - capR - 3.0f;
        const float t = jlimit (0.0f, 1.0f, (y - topY) / jmax (1.0f, botY - topY));
        const int idx = jlimit (0, steps(), (int) std::lround (t * (float) steps()));
        const float nv = minVal() + (float) idx;
        if (std::fabs (nv - value) > 0.01f)
            setComplete (nv);
    }
};

//==============================================================================
class LedButton : public Component
{
public:
    // bound to parameter
    LedButton (Jp8Processor& p, const char* id, float targetValue, String label, Colour colour, bool lightPad, bool toggle = false)
        : proc (p), text (std::move (label)), col (colour), light (lightPad), toggleMode (toggle), target (targetValue)
    {
        darkText = col.getPerceivedBrightness() > 0.50f;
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

    // free / callback button
    LedButton (Jp8Processor& p, String label, Colour colour, bool lightPad, std::function<void()> cb)
        : proc (p), text (std::move (label)), col (colour), light (lightPad), onClick (std::move (cb))
    {
        darkText = col.getPerceivedBrightness() > 0.50f;
        setMouseCursor (MouseCursor::PointingHandCursor);
    }

    ~LedButton() override { att.reset(); }

    void setActive (bool a)
    {
        if (active != a) { active = a; repaint(); }
    }
    bool isActive() const { return active; }

    void refreshActive()
    {
        if (param == nullptr) return;
        if (toggleMode) setActive (actual >= 0.5f);
        else setActive (std::fabs (actual - target) < 0.5f);
    }

    void paint (Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced (0.5f);
        const float round = 4.0f;
        const float fs = jlimit (7.5f, 12.6f, r.getHeight() * 0.45f);

        // Fixed solid-colour keycap (Jupiter-8 style discrete buttons, no gradient).
        // State is shown only by the internal LED dot.
        g.setColour (col);
        g.fillRoundedRectangle (r, round);
        g.setColour (darkText ? Colour (0x66101010) : Colour (0x66000000));
        g.drawRoundedRectangle (r, round, 1.0f);
        if (hover)
        {
            g.setColour (Colours::white.withAlpha (0.28f));
            g.drawRoundedRectangle (r.reduced (1.4f), round - 0.7f, 1.0f);
        }

        drawText (g, text, r.getX(), r.getY(), r.getWidth(), r.getHeight(),
                  brandFont (fs / kTextScale), darkText ? Colour (0xff17181a) : Colour (0xfff6f2e8));

        // small round status LED in the upper-left corner (lights up when selected)
        {
            const float lx = r.getX() + 7.5f, ly = r.getY() + 7.0f;
            if (active)
            {
                g.setColour (Colour (0x99ffd28a));
                g.fillEllipse (lx - 3.6f, ly - 3.6f, 7.2f, 7.2f);
                g.setColour (Colour (0xffff5a26));
                g.fillEllipse (lx - 2.4f, ly - 2.4f, 4.8f, 4.8f);
                g.setColour (Colour (0xffffe0c4));
                g.fillEllipse (lx - 1.1f, ly - 1.5f, 1.8f, 1.8f);
            }
            else
            {
                g.setColour (Colour (0xff161214));
                g.fillEllipse (lx - 2.4f, ly - 2.4f, 4.8f, 4.8f);
                g.setColour (Colour (0x55ffffff));
                g.drawEllipse (lx - 2.4f, ly - 2.4f, 4.8f, 4.8f, 0.8f);
            }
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
        if (was && getLocalBounds().contains (e.getPosition()))
            trigger();
    }

private:
    Jp8Processor& proc;
    RangedAudioParameter* param = nullptr;
    std::unique_ptr<ParameterAttachment> att;
    String text;
    Colour col;
    bool light = false, toggleMode = false, darkText = false;
    float target = 0.0f, actual = 0.0f;
    bool active = false, pressed = false, hover = false;
    std::function<void()> onClick;

    void trigger()
    {
        if (onClick != nullptr) { onClick(); return; }
        if (param == nullptr) return;
        proc.setManual (true);
        float nv;
        if (toggleMode) nv = (actual >= 0.5f) ? 0.0f : 1.0f;
        else nv = target;
        actual = nv;
        refreshActive();
        repaint();
        att->setValueAsCompleteGesture (nv);
    }
};

//==============================================================================
class PatchDisplay : public Component
{
public:
    void setState (int patchIndex, bool manualFlag)
    {
        if (idx != patchIndex || man != manualFlag)
        {
            idx = patchIndex;
            man = manualFlag;
            repaint();
        }
    }
    void setFlash (bool f)
    {
        if (flash != f) { flash = f; repaint(); }
    }

    void paint (Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();

        // flat bezel + dark glass (no gradients)
        g.setColour (Colour (0xff15171a));
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (Colour (0xff34373d));
        g.drawRoundedRectangle (r.reduced (0.8f), 5.0f, 1.2f);

        const auto glass = r.reduced (7.0f, 6.0f);
        g.setColour (Colour (0xff160808));
        g.fillRoundedRectangle (glass, 3.0f);
        g.setColour (Colour (0xff32120e));
        g.drawRoundedRectangle (glass, 3.0f, 1.2f);

        // top mini caption
        const String cap = man ? "MANUAL" : (flash ? "WRITE OK" : "PATCH NUMBER");
        drawText (g, cap, glass.getX(), glass.getY() + 1.5f, glass.getWidth(), 10.0f,
                  brandFont (6.6f), man ? Colour (0xffff8a3a) : Colour (0xffb54a2a));

        const int bank = idx / 8, prog = idx % 8;
        const float cy = glass.getCentreY() + 6.0f;
        const float dw = 20.0f, dh = 30.0f;
        const float c1 = glass.getX() + glass.getWidth() * 0.30f;
        const float c2 = glass.getX() + glass.getWidth() * 0.70f;
        drawDigit (g, man ? -1 : bank + 1, c1, cy, dw, dh, cRedLed);
        drawDigit (g, man ? -1 : prog + 1, c2, cy, dw, dh, cRedLed);

        // small lit dots bottom corners
        g.setColour (cRedLed.withAlpha (0.55f));
        g.fillEllipse (glass.getX() + 6.0f, glass.getBottom() - 7.5f, 2.4f, 2.4f);
        g.fillEllipse (glass.getRight() - 8.4f, glass.getBottom() - 7.5f, 2.4f, 2.4f);
    }

private:
    int idx = 0;
    bool man = false, flash = false;

    static void drawDigit (Graphics& g, int digit, float cx, float cy, float w, float h, Colour col)
    {
        static const int map[10] = { 63, 6, 91, 79, 102, 109, 125, 7, 127, 111 };
        const int on = digit >= 0 && digit <= 9 ? map[digit] : 64; // '-' shows middle segment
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

        // unlit ghosts
        g.setColour (col.withAlpha (0.07f));
        for (const auto& s : segs)
            g.fillRoundedRectangle (s.r, rr);

        const Colour bright = digit < 0 ? col.withAlpha (0.6f) : col;
        // glow
        g.setColour (bright.withAlpha (0.22f));
        for (const auto& s : segs)
            if (on & s.bit) g.fillRoundedRectangle (s.r.expanded (1.8f), rr + 1.5f);
        // lit
        g.setColour (bright);
        for (const auto& s : segs)
            if (on & s.bit) g.fillRoundedRectangle (s.r, rr);
        // hot core
        g.setColour (Colour (0xffffb090).withAlpha (digit < 0 ? 0.12f : 0.35f));
        for (const auto& s : segs)
            if (on & s.bit)
                g.fillRoundedRectangle (s.r.withSizeKeepingCentre (s.r.getWidth() * 0.72f, jmax (1.2f, s.r.getHeight() * 0.42f)), rr * 0.5f);
    }
};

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
        const float w = (float) getWidth();
        const float step = jmin (28.0f, w / 8.0f);
        for (int i = 0; i < 8; ++i)
        {
            const float cx = 10.0f + (float) i * step, cy = 10.0f, r = 5.2f;
            const float a = jlimit (0.0f, 1.0f, lv[i]);

            g.setColour (Colour (0xff0c0d0f));
            g.fillEllipse (cx - r - 1.2f, cy - r - 1.2f, (r + 1.2f) * 2.0f, (r + 1.2f) * 2.0f);
            g.setColour (Colour (0xff35383e));
            g.drawEllipse (cx - r - 1.2f, cy - r - 1.2f, (r + 1.2f) * 2.0f, (r + 1.2f) * 2.0f, 1.0f);

            if (a > 0.02f)
            {
                g.setColour (Colour (0xffff5a1e).withAlpha (0.26f * a));
                g.fillEllipse (cx - r - 3.4f, cy - r - 3.4f, (r + 3.4f) * 2.0f, (r + 3.4f) * 2.0f);
            }
            g.setColour (Colour (0xff2b211c).interpolatedWith (Colour (0xffff6a2c), a));
            g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);

            drawText (g, String (i + 1), cx - 10.0f, cy + 6.5f, 20.0f, 10.0f, brandFont (6.8f), cDim);
        }
    }

private:
    float lv[8] = {};
};

//==============================================================================
class KeyboardComponent : public Component, private Timer
{
public:
    explicit KeyboardComponent (Jp8Processor& p) : proc (p) { startTimerHz (60); }
    ~KeyboardComponent() override { stopTimer(); }

    void paint (Graphics& g) override
    {
        build();
        const float w = (float) getWidth(), h = (float) getHeight();

        // flat chassis (no gradients anywhere on the keyboard)
        g.setColour (Colour (0xff111214));
        g.fillRoundedRectangle (0.0f, 0.0f, w, h, 5.0f);
        g.setColour (Colour (0xff2e3136));
        g.drawRoundedRectangle (0.5f, 0.5f, w - 1.0f, h - 1.0f, 5.0f, 1.0f);
        g.setColour (Colour (0xff060708));
        g.fillRect (keyX0 - 1.0f, keyY0 - 2.0f, keyW + 2.0f, keyH + 4.0f);

        // white keys: idle solid flat ivory; sounding key glows in the current LFO hue
        for (const auto& k : whites)
        {
            const float e = keyEnvFor (k.note);
            const Rectangle<float> r = k.rect.reduced (0.45f, 0.0f);
            Colour col (0xfff2efe6);
            if (e > 0.0015f)
            {
                const Colour lit = lfoColour (0.42f + 0.58f * e);
                col = col.interpolatedWith (lit, jlimit (0.0f, 0.92f, e * 1.5f));
            }
            g.setColour (col);
            g.fillRect (r);
            g.setColour (Colour (0xff1b1c1e));
            g.drawRect (r, 1.0f);
            if (k.note % 12 == 0)
                drawText (g, "C" + String (k.note / 12 - 1), r.getX(), r.getBottom() - 16.0f, r.getWidth(), 11.0f,
                          uiFont (7.2f, true), e > 0.55f ? Colour (0xaa161616) : Colour (0xff8b8d90));
        }

        // black keys: idle solid flat black; sounding key glows in the current LFO hue
        for (const auto& k : blacks)
        {
            const float e = keyEnvFor (k.note);
            const Rectangle<float> r = k.rect;
            Colour col (0xff17181b);
            if (e > 0.0015f)
            {
                const Colour lit = lfoColour (0.30f + 0.70f * e);
                col = col.interpolatedWith (lit, jlimit (0.0f, 0.96f, e * 1.45f));
            }
            g.setColour (col);
            g.fillRoundedRectangle (r, 2.0f);
            g.setColour (Colour (0xff050506));
            g.drawRoundedRectangle (r, 2.0f, 1.0f);
            if (e > 0.04f)
            {
                g.setColour (lfoColour (0.68f + 0.32f * e).withAlpha (0.28f + 0.62f * e));
                g.drawRoundedRectangle (r.reduced (1.2f), 1.4f, 1.0f);
            }
        }

        // flat red felt strip on top
        g.setColour (Colour (0xffb93a2a));
        g.fillRect (keyX0, keyY0 - 2.0f, keyW, 2.5f);
    }

    void mouseDown (const MouseEvent& e) override
    {
        press (noteAt (e.position));
    }
    void mouseDrag (const MouseEvent& e) override
    {
        const int n = noteAt (e.position);
        if (n != curNote)
        {
            release();
            press (n);
        }
    }
    void mouseUp (const MouseEvent&) override { release(); }

private:
    struct Key
    {
        int note;
        Rectangle<float> rect;
    };

    Jp8Processor& proc;
    std::vector<Key> whites, blacks;
    std::set<int> held;
    int curNote = -1;
    float keyX0 = 12.0f, keyY0 = 9.0f, keyW = 100.0f, keyH = 100.0f;
    float env[128] = {};
    float lfo = 0.0f;

    float keyEnvFor (int note) const
    {
        return (note >= 0 && note < 128) ? jlimit (0.0f, 1.0f, proc.uiKeyEnv (note)) : 0.0f;
    }

    // LFO -1..+1 sweeps the full hue wheel; brightness follows ENV-2 level.
    Colour lfoColour (float brightness) const
    {
        const float hue = 0.5f + 0.5f * jlimit (-1.0f, 1.0f, proc.uiLfo());
        return Colour::fromHSV (hue, 0.82f, jlimit (0.0f, 1.0f, brightness), 1.0f);
    }

    void tick()
    {
        bool changed = false, any = false;
        for (int n = 36; n <= 84; ++n)
        {
            const float e = proc.uiKeyEnv (n);
            if (std::abs (e - env[n]) > 0.003f)
            {
                env[n] = e;
                changed = true;
            }
            if (env[n] > 0.0015f) any = true;
        }
        if (any)
        {
            lfo = proc.uiLfo();
            changed = true;       // hue moves continuously while any key is sounding
        }
        if (changed) repaint();
    }

    void timerCallback() override { tick(); }

    static bool isBlackNote (int n)
    {
        const int pc = n % 12;
        return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
    }

    void build()
    {
        whites.clear();
        blacks.clear();
        const float w = (float) getWidth(), h = (float) getHeight();
        const float cheek = 13.0f;
        keyX0 = cheek;
        keyY0 = 9.0f;
        keyW = jmax (100.0f, w - 2.0f * cheek);
        keyH = jmax (40.0f, h - keyY0 - 4.0f);

        int numWhite = 0;
        for (int n = 36; n <= 84; ++n)
            if (! isBlackNote (n)) ++numWhite;
        const float ww = keyW / (float) numWhite;

        int wi = 0;
        for (int n = 36; n <= 84; ++n)
        {
            if (isBlackNote (n)) continue;
            const Rectangle<float> r (keyX0 + (float) wi * ww, keyY0, ww, keyH);
            whites.push_back ({ n, r });
            if (n + 1 <= 84 && isBlackNote (n + 1))
            {
                const float bw = ww * 0.62f;
                blacks.push_back ({ n + 1, Rectangle<float> (r.getRight() - bw * 0.5f, keyY0, bw, keyH * 0.62f) });
            }
            ++wi;
        }
    }

    int noteAt (Point<float> p)
    {
        build();
        for (const auto& k : blacks)
            if (k.rect.contains (p)) return k.note;
        for (const auto& k : whites)
            if (k.rect.contains (p)) return k.note;
        return -1;
    }

    void press (int n)
    {
        if (n < 0) return;
        curNote = n;
        held.insert (n);
        proc.uiNoteOn (n);
        repaint();
    }

    void release()
    {
        if (curNote >= 0)
        {
            proc.uiNoteOff (curNote);
            held.erase (curNote);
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

    Array<LedButton*> bankBtns, progBtns;
    LedButton* manualBtn = nullptr;
    LedButton* writeBtn = nullptr;
    PatchDisplay* display = nullptr;
    VoiceLeds* leds = nullptr;
    KeyboardComponent* keys = nullptr;

    int selectedBank = 0, lastCur = -999, flash = 0;
    bool lastManual = false;
    float curDx = 0.0f;

    Impl (Jp8Editor& e, Jp8Processor& p) : ed (e), proc (p)
    {
        build();
    }

    // ---- construction helpers ----
    FaderControl* addFader (const char* id, float cx, float top, float h = 170.0f, float w = 22.0f)
    {
        auto* c = new FaderControl (proc, id);
        owned.add (c);
        ed.addAndMakeVisible (c);
        placed.push_back ({ c, { cx - w * 0.5f + curDx, top, w, h } });
        return c;
    }

    KnobControl* addKnob (const char* id, float cx, float cy, float size)
    {
        auto* c = new KnobControl (proc, id);
        owned.add (c);
        ed.addAndMakeVisible (c);
        placed.push_back ({ c, { cx - size * 0.5f + curDx, cy - size * 0.5f, size, size } });
        return c;
    }

    SwitchControl* addSwitch (const char* id, float cx, float top, float h, float w = 22.0f)
    {
        auto* c = new SwitchControl (proc, id);
        owned.add (c);
        ed.addAndMakeVisible (c);
        placed.push_back ({ c, { cx - w * 0.5f + curDx, top, w, h } });
        return c;
    }

    LedButton* addChoice (const char* id, float target, const String& s, Colour col,
                          float x, float y, float w, float h, bool light = false, bool toggle = false)
    {
        auto* c = new LedButton (proc, id, target, s, col, light, toggle);
        owned.add (c);
        ed.addAndMakeVisible (c);
        placed.push_back ({ c, { x + curDx, y, w, h } });
        return c;
    }

    LedButton* addFree (const String& s, Colour col, bool light, float x, float y, float w, float h, std::function<void()> cb)
    {
        auto* c = new LedButton (proc, s, col, light, std::move (cb));
        owned.add (c);
        ed.addAndMakeVisible (c);
        placed.push_back ({ c, { x + curDx, y, w, h } });
        return c;
    }

    void build()
    {
        // ---- SYSTEM column (left) ----
        curDx = 0.0f;
        addKnob (ids::volume, 81.0f, 100.0f, 56.0f);
        addKnob (ids::balance, 81.0f, 180.0f, 46.0f);
        addKnob (ids::arpRate, 81.0f, 250.0f, 46.0f);
        addKnob (ids::masterTune, 81.0f, 326.0f, 44.0f);

        // ---- LFO ----
        curDx = kDxLfo;
        addFader (ids::lfoRate, 188.0f, 132.0f, 166.0f);
        addFader (ids::lfoDelay, 248.0f, 132.0f, 166.0f);
        addKnob (ids::lfoWave, 223.0f, 326.0f, 36.0f);

        // ---- VCO MODULATOR ----
        curDx = kDxMod;
        addFader (ids::vcoModLfo, 338.0f, 132.0f, 166.0f);
        addFader (ids::vcoModEnv, 366.0f, 132.0f, 166.0f);
        addSwitch (ids::vcoModDest, 394.0f, 140.0f, 56.0f);
        addFader (ids::pwmAmount, 470.0f, 132.0f, 166.0f);
        addSwitch (ids::pwmSource, 507.0f, 140.0f, 56.0f);
        addFader (ids::crossMod, 566.0f, 132.0f, 166.0f);

        // ---- VCO-1 ----
        curDx = kDxVco1;
        addKnob (ids::vco1Range, 640.0f, 196.0f, 50.0f);
        addKnob (ids::vco1Wave, 708.0f, 196.0f, 50.0f);

        // ---- VCO-2 ----
        curDx = kDxVco2;
        addSwitch (ids::vco2Sync, 784.0f, 140.0f, 44.0f);
        addSwitch (ids::vco2LowFreq, 784.0f, 216.0f, 44.0f);
        addKnob (ids::vco2Range, 878.0f, 198.0f, 48.0f);
        addKnob (ids::vco2Fine, 932.0f, 198.0f, 38.0f);
        addKnob (ids::vco2Wave, 990.0f, 198.0f, 36.0f);
        addKnob (ids::sourceMix, 880.0f, 322.0f, 44.0f);

        // ---- HPF ----
        curDx = kDxHpf;
        addFader (ids::hpfCutoff, 1048.0f, 132.0f, 166.0f);

        // ---- VCF ----
        curDx = kDxVcf;
        addFader (ids::vcfCutoff, 1118.0f, 132.0f, 166.0f);
        addFader (ids::vcfRes, 1150.0f, 132.0f, 166.0f);
        addFader (ids::vcfEnvAmt, 1182.0f, 132.0f, 166.0f);
        addFader (ids::vcfLfoAmt, 1214.0f, 132.0f, 166.0f);
        addFader (ids::vcfKbd, 1246.0f, 132.0f, 166.0f);
        addSwitch (ids::vcfSlope, 1280.0f, 138.0f, 44.0f, 24.0f);
        addSwitch (ids::vcfEnvSel, 1280.0f, 214.0f, 44.0f, 24.0f);

        // ---- VCA ----
        curDx = kDxVca;
        addFader (ids::vcaLevel, 1326.0f, 132.0f, 166.0f);
        addFader (ids::vcaLfoAmt, 1360.0f, 132.0f, 166.0f);

        // ---- ENV-1 (faders end at 280 so bottom switch labels stay clear) ----
        curDx = kDxEnv1;
        addFader (ids::env1A, 1412.0f, 132.0f, 148.0f, 20.0f);
        addFader (ids::env1D, 1436.0f, 132.0f, 148.0f, 20.0f);
        addFader (ids::env1S, 1460.0f, 132.0f, 148.0f, 20.0f);
        addFader (ids::env1R, 1484.0f, 132.0f, 148.0f, 20.0f);
        addSwitch (ids::env1Kbd, 1416.0f, 304.0f, 30.0f, 18.0f);
        addSwitch (ids::env1Polarity, 1470.0f, 304.0f, 30.0f, 18.0f);

        // ---- ENV-2 ----
        curDx = kDxEnv2;
        addFader (ids::env2A, 1526.0f, 132.0f, 148.0f, 20.0f);
        addFader (ids::env2D, 1550.0f, 132.0f, 148.0f, 20.0f);
        addFader (ids::env2S, 1574.0f, 132.0f, 148.0f, 20.0f);
        addFader (ids::env2R, 1598.0f, 132.0f, 148.0f, 20.0f);
        addSwitch (ids::env2Kbd, 1532.0f, 304.0f, 30.0f, 18.0f);

        curDx = 0.0f;

        // ---- LOWER STRIP : ARPEGGIO (one row of 8 fixed-colour keycaps) ----
        // Jupiter-8 arpeggio keycaps: 1-4 Range (light yellow -> deep orange),
        // then UP / DOWN / U-D / RND Mode (orange red -> dark wine). Single row, no gradients.
        const Colour arpCols[8] = {
            Colour (0xfff2e079), Colour (0xfff7cf2b), Colour (0xfff5a34a), Colour (0xffe46a1e),
            Colour (0xffe84a1e), Colour (0xffd82227), Colour (0xffaa141c), Colour (0xff6b101d) };
        static const char* const arpLabels[8] = { "1", "2", "3", "4", "UP", "DOWN", "U/D", "RND" };
        for (int i = 0; i < 8; ++i)
        {
            if (i < 4) addChoice (ids::arpRange, (float) (i + 1), arpLabels[i], arpCols[i], 26.0f + (float) i * 50.0f, 424.0f, 44.0f, 28.0f);
            else       addChoice (ids::arpMode, (float) (i - 3), arpLabels[i], arpCols[i], 26.0f + (float) i * 50.0f, 424.0f, 44.0f, 28.0f);
        }

        // ---- LOWER STRIP : ASSIGN (white / green / blue / deep blue keycaps) ----
        const Colour cCapWhite (0xffe6e0cf), cCapGreen (0xff8ccc62), cCapBlue (0xff64b1e6), cCapDeepBlue (0xff2c5ea8);
        addChoice (ids::assignMode, 0.0f, "SOLO", cCapWhite, 470.0f, 424.0f, 56.0f, 28.0f);
        addChoice (ids::assignMode, 1.0f, "UNISON", cCapGreen, 532.0f, 424.0f, 56.0f, 28.0f);
        addChoice (ids::assignMode, 2.0f, "POLY-1", cCapBlue, 594.0f, 424.0f, 56.0f, 28.0f);
        addChoice (ids::assignMode, 3.0f, "POLY-2", cCapDeepBlue, 656.0f, 424.0f, 56.0f, 28.0f);
        addChoice (ids::keyHold, 1.0f, "HOLD", cCapGreen, 470.0f, 460.0f, 56.0f, 30.0f, true, true);
        addChoice (ids::portamentoOn, 1.0f, "PORTA", cCapWhite, 532.0f, 460.0f, 60.0f, 30.0f, true, true);
        addFader (ids::portamentoTime, 752.0f, 428.0f, 78.0f);

        // ---- LOWER STRIP : PATCH ----
        display = new PatchDisplay();
        owned.add (display);
        ed.addAndMakeVisible (display);
        placed.push_back ({ display, { 806.0f, 414.0f, 142.0f, 62.0f } });

        for (int i = 0; i < 8; ++i)
        {
            const float bx = 990.0f + (float) i * 54.0f;
            auto* pb = addFree (String (i + 1), cCapWhite, true, bx, 422.0f, 46.0f, 28.0f, [this, i]
            {
                proc.loadPatch (selectedBank * 8 + i);
                syncState();
            });
            progBtns.add (pb);
            auto* bb = addFree (String::charToString ((juce::juce_wchar) ('A' + i)), cCapBlue, true,
                                bx, 462.0f, 46.0f, 30.0f, [this, i]
            {
                selectedBank = i;
                syncState();
            });
            bankBtns.add (bb);
        }

        manualBtn = addFree ("MANUAL", cCapGreen, true, 806.0f, 486.0f, 64.0f, 26.0f, [this]
        {
            proc.setManual (true);
            syncState();
        });
        writeBtn = addFree ("WRITE", cCapDeepBlue, true, 878.0f, 486.0f, 64.0f, 26.0f, [this]
        {
            proc.writePatch();
            flash = 10;
            syncState();
        });

        // ---- LOWER STRIP : VOICE LEDs ----
        leds = new VoiceLeds();
        owned.add (leds);
        ed.addAndMakeVisible (leds);
        placed.push_back ({ leds, { 1480.0f, 412.0f, 320.0f, 32.0f } });

        // ---- KEYBOARD ----
        keys = new KeyboardComponent (proc);
        owned.add (keys);
        ed.addAndMakeVisible (keys);
        placed.push_back ({ keys, { 16.0f, 518.0f, kDesW - 32.0f, 204.0f } });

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
        if (display) { display->setState (cur, man); display->setFlash (flash > 0); }
        if (flash > 0) --flash;
        if (leds)
        {
            float lv[8];
            for (int i = 0; i < 8; ++i) lv[i] = proc.uiVoiceLed (i);
            leds->setLevels (lv);
        }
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
        g.fillAll (Colour (0xff0b0b0c));
        const float s = (float) ed.getWidth() / kDesW;
        const Graphics::ScopedSaveState ss (g);
        g.addTransform (AffineTransform::scale (s));
        paintAll (g);
    }

    void paintAll (Graphics& g)
    {
        paintHeader (g);
        paintMainPanel (g);
        paintLowerStrip (g);
        paintFooter (g);
    }

    void paintHeader (Graphics& g)
    {
        // flat header, no gradients
        g.setColour (Colour (0xff111214));
        g.fillRect (0.0f, 0.0f, kDesW, 56.0f);
        g.setColour (cOrange);
        g.fillRect (0.0f, 54.0f, kDesW, 2.5f);

        // left brand block
        g.setColour (cOrange);
        g.fillRoundedRectangle (20.0f, 15.0f, 3.0f, 25.0f, 1.5f);
        drawText (g, "SEATER SATURN", 33.0f, 10.0f, 360.0f, 20.0f, displayFont (13.5f), Colour (0xfff4f4f1), Justification::centredLeft);
        drawText (g, "JP-8 CIRCUIT-LEVEL SYNTHESIS  /  8-VOICE", 33.0f, 30.0f, 380.0f, 12.0f, brandFont (7.4f, false), Colour (0xff94979d), Justification::centredLeft);

        // clean flat logotype
        const Rectangle<float> logoRect (1470.0f, 2.0f, 470.0f, 46.0f);
        g.setColour (Colour (0xfff6f6f3));
        g.setFont (logoFont (43.0f));
        g.drawText ("JUPITER-8", logoRect, Justification::centredRight, false);
        drawText (g, "PROGRAMMABLE POLYPHONIC SYNTHESIZER", 1470.0f, 39.0f, 470.0f, 10.0f, brandFont (7.0f, false), Colour (0xff8c8f95), Justification::centredRight);
    }

void paintMainPanel (Graphics& g)
    {
        const Rectangle<float> panel (10.0f, 56.0f, kDesW - 20.0f, 310.0f);

        // flat matte panel, no gradient, no texture, no shadow
        g.setColour (cPanel);
        g.fillRoundedRectangle (panel, 7.0f);
        g.setColour (Colour (0xff303338));
        g.drawRoundedRectangle (panel.reduced (0.7f), 7.0f, 1.2f);

        // ---- section headers ----
        drawSectionHeader (g, "LFO", 176.0f, 66.0f, 174.0f);
        drawSectionHeader (g, "VCO MODULATOR", 362.0f, 66.0f, 320.0f);
        drawSectionHeader (g, "VCO-1", 694.0f, 66.0f, 174.0f);
        drawSectionHeader (g, "VCO-2", 880.0f, 66.0f, 332.0f);
        drawSectionHeader (g, "HPF", 1224.0f, 66.0f, 86.0f, 24.0f, 9.5f);
        drawSectionHeader (g, "VCF", 1324.0f, 66.0f, 256.0f);
        drawSectionHeader (g, "VCA", 1592.0f, 66.0f, 94.0f, 24.0f, 9.5f);
        drawSectionHeader (g, "ENV-1", 1698.0f, 66.0f, 110.0f);
        drawSectionHeader (g, "ENV-2", 1820.0f, 66.0f, 112.0f);

        // ---- SYSTEM column ----
        {
            drawTicks (g, 81.0f, 100.0f, 29.0f, 34.0f, 11, Colours::white.withAlpha (0.55f));
            drawText (g, "VOLUME", 41.0f, 137.0f, 80.0f, 13.0f, brandFont (8.5f), cText);

            drawTicks (g, 81.0f, 180.0f, 24.0f, 28.0f, 11, Colours::white.withAlpha (0.55f));
            drawText (g, "L", 44.0f, 174.0f, 12.0f, 12.0f, brandFont (7.5f), cDim);
            drawText (g, "R", 106.0f, 174.0f, 12.0f, 12.0f, brandFont (7.5f), cDim);
            drawText (g, "BALANCE", 41.0f, 211.0f, 80.0f, 13.0f, brandFont (8.5f), cText);

            drawTicks (g, 81.0f, 250.0f, 21.0f, 25.0f, 11, Colours::white.withAlpha (0.55f));
            drawText (g, "ARPEGGIO", 31.0f, 277.0f, 100.0f, 11.0f, brandFont (8.0f), cText);
            drawText (g, "RATE", 31.0f, 289.0f, 100.0f, 11.0f, brandFont (8.0f), cText);

            drawTicks (g, 81.0f, 326.0f, 20.0f, 24.0f, 11, Colours::white.withAlpha (0.55f));
            drawText (g, "MASTER TUNE", 21.0f, 352.0f, 120.0f, 13.0f, brandFont (8.0f), cText);
        }

        // ---- LFO ----
        {
            Graphics::ScopedSaveState ss (g);
            g.setOrigin (kDxLfo, 0.0f);
            drawText (g, "RATE", 158.0f, 96.0f, 60.0f, 15.0f, brandFont (8.5f), cText);
            drawText (g, "DELAY TIME", 208.0f, 96.0f, 80.0f, 15.0f, brandFont (8.5f), cText);

            drawTicks (g, 223.0f, 326.0f, 18.0f, 21.5f, 4, Colours::white.withAlpha (0.55f));
            static const int lfoGlyphs[4] = { 0, 1, 3, 5 };
            drawAroundGlyph (g, 223.0f, 326.0f, 23.0f, lfoGlyphs, 4, Colours::white.withAlpha (0.82f));
            drawText (g, "WAVE FORM", 173.0f, 348.0f, 100.0f, 13.0f, brandFont (8.0f), cText);
        }

        // ---- VCO MODULATOR ----
        {
            Graphics::ScopedSaveState ss (g);
            g.setOrigin (kDxMod, 0.0f);
            drawText (g, "FREQ MOD", 310.0f, 95.0f, 80.0f, 13.0f, brandFont (8.0f), cText);
            drawText (g, "LFO", 322.0f, 110.0f, 30.0f, 12.0f, brandFont (7.0f), cDim);
            drawText (g, "ENV", 348.0f, 110.0f, 30.0f, 12.0f, brandFont (7.0f), cDim);

            drawText (g, "DEST", 372.0f, 120.0f, 44.0f, 12.0f, brandFont (7.2f), cText);
            drawText (g, "VCO-1", 408.0f, 143.0f, 40.0f, 11.0f, brandFont (7.2f), cText, Justification::centredLeft);
            drawText (g, "BOTH", 408.0f, 163.0f, 40.0f, 11.0f, brandFont (7.2f), cText, Justification::centredLeft);
            drawText (g, "VCO-2", 408.0f, 183.0f, 40.0f, 11.0f, brandFont (7.2f), cText, Justification::centredLeft);

            drawText (g, "PWM", 445.0f, 99.0f, 50.0f, 13.0f, brandFont (8.0f), cText);
            drawText (g, "SRC", 492.0f, 120.0f, 50.0f, 12.0f, brandFont (7.2f), cText);
            drawText (g, "LFO", 518.0f, 143.0f, 38.0f, 11.0f, brandFont (7.0f), cText, Justification::centredLeft);
            drawText (g, "MANUAL", 518.0f, 163.0f, 40.0f, 11.0f, brandFont (6.8f), cText, Justification::centredLeft);
            drawText (g, "ENV-1", 518.0f, 183.0f, 40.0f, 11.0f, brandFont (7.0f), cText, Justification::centredLeft);

            drawText (g, "CROSS", 540.0f, 95.0f, 50.0f, 12.0f, brandFont (8.0f), cText);
            drawText (g, "MOD", 540.0f, 107.0f, 50.0f, 12.0f, brandFont (8.0f), cText);
        }

        // ---- VCO-1 ----
        {
            Graphics::ScopedSaveState ss (g);
            g.setOrigin (kDxVco1, 0.0f);
            drawTicks (g, 640.0f, 196.0f, 26.0f, 30.0f, 4, Colours::white.withAlpha (0.55f));
            static const char* const ranges[4] = { "16'", "8'", "4'", "2'" };
            drawAroundText (g, 640.0f, 196.0f, 39.0f, ranges, 4, 8.2f, cText);
            drawText (g, "RANGE", 610.0f, 243.0f, 60.0f, 13.0f, brandFont (8.0f), cText);

            drawTicks (g, 708.0f, 196.0f, 26.0f, 30.0f, 4, Colours::white.withAlpha (0.55f));
            static const int w1Glyphs[4] = { 4, 1, 2, 3 }; // TRI, SAW, PULSE, SQUARE
            drawAroundGlyph (g, 708.0f, 196.0f, 37.0f, w1Glyphs, 4, Colours::white.withAlpha (0.86f));
            drawText (g, "WAVEFORM", 670.0f, 243.0f, 76.0f, 13.0f, brandFont (8.0f), cText);
        }

        // ---- VCO-2 ----
        {
            Graphics::ScopedSaveState ss (g);
            g.setOrigin (kDxVco2, 0.0f);
            drawText (g, "SYNC", 766.0f, 98.0f, 36.0f, 12.0f, brandFont (8.0f), cText);
            drawText (g, "OFF", 798.0f, 142.0f, 30.0f, 11.0f, brandFont (7.2f), cText, Justification::centredLeft);
            drawText (g, "ON", 798.0f, 168.0f, 30.0f, 11.0f, brandFont (7.2f), cText, Justification::centredLeft);

            drawText (g, "LOW FREQ", 764.0f, 193.0f, 52.0f, 12.0f, brandFont (7.6f), cText);
            drawText (g, "NORMAL", 798.0f, 220.0f, 32.0f, 11.0f, brandFont (6.2f), cText, Justification::centredLeft);
            drawText (g, "LOW", 798.0f, 244.0f, 40.0f, 11.0f, brandFont (6.4f), cText, Justification::centredLeft);

            drawTicks (g, 878.0f, 198.0f, 25.0f, 29.0f, 4, Colours::white.withAlpha (0.55f));
            static const char* const ranges[4] = { "16'", "8'", "4'", "2'" };
            drawAroundText (g, 878.0f, 198.0f, 33.0f, ranges, 4, 8.0f, cText);
            drawText (g, "RANGE", 848.0f, 243.0f, 58.0f, 13.0f, brandFont (8.0f), cText);

            drawTicks (g, 932.0f, 198.0f, 20.0f, 24.0f, 9, Colours::white.withAlpha (0.5f));
            drawText (g, "-", 902.0f, 214.0f, 16.0f, 12.0f, brandFont (9.0f), cDim);
            drawText (g, "+", 946.0f, 214.0f, 16.0f, 12.0f, brandFont (9.0f), cDim);
            drawText (g, "FINE TUNE", 906.0f, 243.0f, 54.0f, 13.0f, brandFont (7.4f), cText);

            drawTicks (g, 990.0f, 198.0f, 19.0f, 22.5f, 4, Colours::white.withAlpha (0.55f));
            static const int w2Glyphs[4] = { 0, 1, 2, 5 }; // SINE, SAW, PULSE, NOISE
            drawAroundGlyph (g, 990.0f, 198.0f, 27.0f, w2Glyphs, 4, Colours::white.withAlpha (0.86f));
            drawText (g, "WAVEFORM", 955.0f, 243.0f, 70.0f, 13.0f, brandFont (7.4f), cText);

            drawTicks (g, 880.0f, 322.0f, 21.0f, 24.5f, 11, Colours::white.withAlpha (0.5f));
            drawText (g, "SOURCE MIX", 825.0f, 278.0f, 110.0f, 13.0f, brandFont (8.0f), cText);
            drawText (g, "VCO-1", 806.0f, 316.0f, 42.0f, 12.0f, brandFont (7.0f), cDim, Justification::centredRight);
            drawText (g, "VCO-2", 913.0f, 316.0f, 42.0f, 12.0f, brandFont (7.0f), cDim, Justification::centredLeft);
        }

        // ---- HPF ----
        {
            Graphics::ScopedSaveState ss (g);
            g.setOrigin (kDxHpf, 0.0f);
            drawText (g, "CUT OFF", 1009.0f, 100.0f, 62.0f, 15.0f, brandFont (8.0f), cText);
        }

        // ---- VCF ----
        {
            Graphics::ScopedSaveState ss (g);
            g.setOrigin (kDxVcf, 0.0f);
            drawText (g, "CUTOFF", 1100.0f, 100.0f, 36.0f, 14.0f, brandFont (7.6f), cText);
            drawText (g, "RES", 1132.0f, 100.0f, 32.0f, 14.0f, brandFont (7.6f), cText);
            drawText (g, "ENV", 1160.0f, 95.0f, 32.0f, 12.0f, brandFont (7.6f), cText);
            drawText (g, "MOD", 1160.0f, 106.0f, 32.0f, 12.0f, brandFont (7.2f), cDim);
            drawText (g, "LFO", 1192.0f, 95.0f, 32.0f, 12.0f, brandFont (7.6f), cText);
            drawText (g, "MOD", 1192.0f, 106.0f, 32.0f, 12.0f, brandFont (7.2f), cDim);
            drawText (g, "KYBD", 1228.0f, 100.0f, 32.0f, 14.0f, brandFont (7.6f), cText);

            drawText (g, "SLOPE", 1258.0f, 99.0f, 44.0f, 12.0f, brandFont (7.4f), cText);
            drawText (g, "24", 1298.0f, 138.0f, 16.0f, 12.0f, brandFont (7.4f), cText, Justification::centredLeft);
            drawText (g, "12", 1298.0f, 164.0f, 16.0f, 12.0f, brandFont (7.4f), cText, Justification::centredLeft);

            drawText (g, "ENV", 1262.0f, 196.0f, 36.0f, 12.0f, brandFont (7.4f), cText);
            drawText (g, "1", 1298.0f, 232.0f, 16.0f, 12.0f, brandFont (7.4f), cText, Justification::centredLeft);
            drawText (g, "2", 1298.0f, 258.0f, 16.0f, 12.0f, brandFont (7.4f), cText, Justification::centredLeft);

            drawText (g, "IR3109 4-POLE OTA LADDER", 1100.0f, 306.0f, 170.0f, 11.0f, brandFont (6.8f, false), Colours::white.withAlpha (0.56f));
            drawText (g, "24 / 12 dB PER OCTAVE", 1100.0f, 318.0f, 170.0f, 11.0f, brandFont (6.8f, false), Colours::white.withAlpha (0.42f));
        }

        // ---- VCA ----
        {
            Graphics::ScopedSaveState ss (g);
            g.setOrigin (kDxVca, 0.0f);
            drawText (g, "LEVEL", 1302.0f, 99.0f, 48.0f, 13.0f, brandFont (7.4f), cText);
            drawText (g, "LFO", 1342.0f, 95.0f, 28.0f, 12.0f, brandFont (7.4f), cText);
            drawText (g, "MOD", 1342.0f, 106.0f, 28.0f, 12.0f, brandFont (7.0f), cDim);
        }

        // ---- ENV-1 ----
        {
            Graphics::ScopedSaveState ss (g);
            g.setOrigin (kDxEnv1, 0.0f);
            drawText (g, "A", 1398.0f, 100.0f, 28.0f, 14.0f, brandFont (9.5f), cText);
            drawText (g, "D", 1422.0f, 100.0f, 28.0f, 14.0f, brandFont (9.5f), cText);
            drawText (g, "S", 1446.0f, 100.0f, 28.0f, 14.0f, brandFont (9.5f), cText);
            drawText (g, "R", 1470.0f, 100.0f, 28.0f, 14.0f, brandFont (9.5f), cText);

            drawText (g, "KYBD", 1392.0f, 282.0f, 48.0f, 11.0f, brandFont (6.6f), cText);
            drawText (g, "FOLLOW", 1392.0f, 292.0f, 48.0f, 11.0f, brandFont (6.6f), cText);
            drawText (g, "OFF", 1430.0f, 306.0f, 22.0f, 10.0f, brandFont (6.4f), cDim, Justification::centredLeft);
            drawText (g, "ON", 1430.0f, 321.0f, 22.0f, 10.0f, brandFont (6.4f), cDim, Justification::centredLeft);

            drawText (g, "POLARITY", 1442.0f, 282.0f, 48.0f, 11.0f, brandFont (6.4f), cText);
            drawText (g, "+", 1480.0f, 306.0f, 14.0f, 10.0f, brandFont (7.0f), cDim, Justification::centredLeft);
            drawText (g, "-", 1480.0f, 321.0f, 14.0f, 10.0f, brandFont (7.0f), cDim, Justification::centredLeft);
        }

        // ---- ENV-2 ----
        {
            Graphics::ScopedSaveState ss (g);
            g.setOrigin (kDxEnv2, 0.0f);
            drawText (g, "A", 1512.0f, 100.0f, 28.0f, 14.0f, brandFont (9.5f), cText);
            drawText (g, "D", 1536.0f, 100.0f, 28.0f, 14.0f, brandFont (9.5f), cText);
            drawText (g, "S", 1560.0f, 100.0f, 28.0f, 14.0f, brandFont (9.5f), cText);
            drawText (g, "R", 1584.0f, 100.0f, 28.0f, 14.0f, brandFont (9.5f), cText);

            drawText (g, "KYBD", 1506.0f, 282.0f, 48.0f, 11.0f, brandFont (6.6f), cText);
            drawText (g, "FOLLOW", 1506.0f, 292.0f, 48.0f, 11.0f, brandFont (6.6f), cText);
            drawText (g, "OFF", 1544.0f, 306.0f, 22.0f, 10.0f, brandFont (6.4f), cDim, Justification::centredLeft);
            drawText (g, "ON", 1544.0f, 321.0f, 22.0f, 10.0f, brandFont (6.4f), cDim, Justification::centredLeft);
        }
    }

    void paintLowerStrip (Graphics& g)
    {
        const Rectangle<float> strip (10.0f, 372.0f, kDesW - 20.0f, 140.0f);
        // flat lower strip, no gradient / shadow
        g.setColour (Colour (0xff16171a));
        g.fillRoundedRectangle (strip, 7.0f);
        g.setColour (Colour (0xff2c2f34));
        g.drawRoundedRectangle (strip.reduced (0.7f), 7.0f, 1.2f);

        drawSectionHeader (g, "ARPEGGIO", 26.0f, 380.0f, 394.0f, 22.0f, 9.5f);
        drawSectionHeader (g, "ASSIGN MODE", 468.0f, 380.0f, 104.0f, 22.0f, 9.5f);
        drawSectionHeader (g, "PATCH", 806.0f, 380.0f, 60.0f, 22.0f, 9.5f);
        drawSectionHeader (g, "VOICE", 1470.0f, 380.0f, 80.0f, 22.0f, 9.5f);

        drawText (g, "RANGE", 26.0f, 406.0f, 60.0f, 12.0f, brandFont (7.4f), cDim, Justification::centredLeft);
        drawText (g, "MODE", 226.0f, 406.0f, 60.0f, 12.0f, brandFont (7.4f), cDim, Justification::centredLeft);

        drawText (g, "TIME", 716.0f, 408.0f, 72.0f, 12.0f, brandFont (7.6f), cDim);

        // info block
        const int cur = proc.getCurrentPatchIndex();
        const bool man = proc.isManual();
        String patchName = man ? String ("MANUAL") : proc.getPatchName (cur);
        drawText (g, patchName, 1470.0f, 446.0f, 450.0f, 16.0f, brandFont (11.0f), man ? Colour (0xffff8a3a) : Colour (0xfff2f2f2), Justification::centredLeft);
        drawText (g, "8 VOICES / 2 VCO / IR3109 VCF / IR3R01 ENV", 1470.0f, 466.0f, 450.0f, 11.0f, brandFont (6.9f, false), cDim, Justification::centredLeft);
        drawText (g, "2x OVERSAMPLED DSP / SEATER SATURN", 1470.0f, 479.0f, 400.0f, 11.0f, brandFont (6.9f, false), cDim, Justification::centredLeft);
        drawText (g, "64 FACTORY PATCHES / VST3", 1470.0f, 492.0f, 400.0f, 11.0f, brandFont (6.9f, false), cDim, Justification::centredLeft);

        // separators
        g.setColour (Colours::black.withAlpha (0.45f));
        g.fillRect (445.0f, 392.0f, 1.0f, 108.0f);
        g.fillRect (788.0f, 392.0f, 1.0f, 108.0f);
        g.fillRect (1446.0f, 392.0f, 1.0f, 108.0f);
        g.setColour (Colours::white.withAlpha (0.05f));
        g.fillRect (446.5f, 392.0f, 1.0f, 108.0f);
        g.fillRect (789.5f, 392.0f, 1.0f, 108.0f);
        g.fillRect (1447.5f, 392.0f, 1.0f, 108.0f);
    }

    void paintFooter (Graphics& g)
    {
        g.setColour (Colour (0xff0f1012));
        g.fillRect (0.0f, 726.0f, kDesW, 54.0f);
        g.setColour (Colour (0xff292c30));
        g.fillRect (0.0f, 726.0f, kDesW, 1.0f);

        g.setColour (cOrange);
        g.fillRoundedRectangle (20.0f, 738.0f, 3.0f, 27.0f, 1.5f);
        drawText (g, "SEATER SATURN", 34.0f, 733.0f, 320.0f, 22.0f, displayFont (14.0f), Colour (0xfff2f2ef), Justification::centredLeft);
        drawText (g, "JUPITER-8 CIRCUIT-LEVEL MODEL  /  VST3", 34.0f, 754.0f, 360.0f, 12.0f, brandFont (7.2f, false), Colour (0xff8e9197), Justification::centredLeft);

        drawText (g, "SERVICE NOTES OPH124  /  IR3109  /  IR3R01  /  DUAL VCO POLYPHONIC ENGINE", 680.0f, 744.0f, 620.0f, 16.0f, brandFont (7.6f, false), Colour (0xff8a8d93), Justification::centred);

        drawText (g, "64 PATCHES  /  8 VOICES", 1380.0f, 741.0f, 560.0f, 16.0f, brandFont (7.8f, true), Colour (0xffb3b6bc), Justification::centredRight);
        drawText (g, "V 1.0", 1380.0f, 755.0f, 560.0f, 14.0f, brandFont (7.0f, false), Colour (0xff777a80), Justification::centredRight);
    }
};

//==============================================================================
Jp8Editor::Jp8Editor (Jp8Processor& processor)
    : AudioProcessorEditor (processor)
{
    impl = std::make_unique<Impl> (*this, processor);
    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) kDesW / (double) kDesH);
    setResizeLimits (1230, 490, 3920, 1560);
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