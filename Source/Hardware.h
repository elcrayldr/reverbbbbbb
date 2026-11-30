// CRAY LDR VOCAL SPACE - componentes graficos de hardware analogico de rack
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <functional>
#include <vector>

namespace ui
{
constexpr int kW = 1920, kH = 354;   // frontal 2U (19" x 3.5")
constexpr int kEar = 44;
constexpr int kSecX[8] = { 56, 292, 488, 744, 920, 1096, 1352, 1648 };
constexpr int kSecW[8] = { 236, 196, 256, 176, 176, 256, 296, 216 };
inline const char* const kSecName[8] = { "INPUT", "REVERB ENGINE", "SPACE", "REFLECTIONS",
                                         "MODULATION", "TONE", "VOCAL CONTROL", "OUTPUT" };
}

namespace hw
{
using namespace juce;

namespace col
{
    inline const Colour print    { 0xfff2f2ee };   // blanco tecnico
    inline const Colour amber    { 0xffffb23a };
    inline const Colour ledRed   { 0xffe5302a };
    inline const Colour ledGreen { 0xff3cd45a };
}

inline Font silk (float h, bool bold = true)
{
    return Font (FontOptions ("Bahnschrift", h, bold ? Font::bold : Font::plain));
}
inline Font mono (float h)
{
    return Font (FontOptions ("Consolas", h, Font::bold));
}

inline Point<float> polar (Point<float> c, float r, float a)
{
    return { c.x + r * std::sin (a), c.y - r * std::cos (a) };
}

inline void drawScrew (Graphics& g, Point<float> c, float r, float rot)
{
    g.setColour (Colours::black.withAlpha (0.55f));
    g.fillEllipse (c.x - r, c.y - r + 1.2f, 2 * r, 2 * r);
    g.setGradientFill (ColourGradient (Colour (0xffe9eaec), c.x - r * 0.6f, c.y - r * 0.7f,
                                       Colour (0xff62656a), c.x + r * 0.7f, c.y + r * 0.8f, false));
    g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r);
    g.setColour (Colours::black.withAlpha (0.6f));
    g.drawEllipse (c.x - r, c.y - r, 2 * r, 2 * r, 0.9f);
    for (int k = 0; k < 2; ++k)
    {
        const float a = rot + (float) k * MathConstants<float>::halfPi;
        g.setColour (Colours::black.withAlpha (0.75f));
        g.drawLine (Line<float> (polar (c, r * 0.68f, a), polar (c, r * 0.68f, a + MathConstants<float>::pi)), r * 0.26f);
    }
}

inline void engravedText (Graphics& g, const String& t, Rectangle<float> r, Font f, Justification j, float alpha = 0.95f)
{
    g.setFont (f);
    g.setColour (Colours::black.withAlpha (0.7f));
    g.drawText (t, r.translated (0.0f, 1.2f), j, false);
    g.setColour (col::print.withAlpha (alpha));
    g.drawText (t, r, j, false);
}

// ---------- Textura de metal cepillado ----------
inline Image makeBrushedTexture (int w, int h, int earPx)
{
    Image img (Image::RGB, w, h, false);
    Image::BitmapData bd (img, Image::BitmapData::writeOnly);
    Random rng (0xC8A7);
    std::vector<float> rowOff ((size_t) h);
    for (auto& v : rowOff) v = (rng.nextFloat() - 0.5f) * 2.0f;

    for (int y = 0; y < h; ++y)
    {
        float streak = 0.0f;
        const float vy = 1.0f + 0.10f * (0.5f - (float) y / (float) h);
        for (int x = 0; x < w; ++x)
        {
            streak = streak * 0.985f + (rng.nextFloat() - 0.5f) * 0.12f;
            const bool ear = x < earPx || x >= w - earPx;
            float r, g, b, amp;
            if (ear) { r = 176; g = 178; b = 182; amp = 11.0f; }
            else     { r = 44;  g = 46;  b = 50;  amp = 8.0f; }
            const float n = rowOff[(size_t) y] * 0.6f + streak * 9.0f + (rng.nextFloat() - 0.5f) * 0.5f;
            const float k = n * amp / 4.0f;
            auto cl = [] (float v) { return (uint8) jlimit (0.0f, 255.0f, v); };
            bd.setPixelColour (x, y, Colour (cl ((r + k) * vy), cl ((g + k) * vy), cl ((b + k) * vy)));
        }
    }
    return img;
}

// ---------- Chasis ----------
class Chassis : public Component
{
public:
    Chassis()
    {
        setInterceptsMouseClicks (false, false);
        tex = makeBrushedTexture (ui::kW * 2, ui::kH * 2, ui::kEar * 2);
        setBufferedToImage (true);
    }

    void paint (Graphics& g) override
    {
        const float W = (float) ui::kW, H = (float) ui::kH, E = (float) ui::kEar;
        g.setImageResamplingQuality (Graphics::highResamplingQuality);
        g.drawImage (tex, 0, 0, ui::kW, ui::kH, 0, 0, tex.getWidth(), tex.getHeight());

        // Reflejo especular longitudinal y sombreado perimetral del frontal metalico.
        g.setGradientFill (ColourGradient (Colour (0x26ffffff), 0.0f, 0.0f,
                                           Colour (0x08000000), 0.0f, H * 0.58f, false));
        g.fillRect (0.0f, 0.0f, W, H);
        g.setGradientFill (ColourGradient (Colour (0x00000000), 0.0f, H * 0.52f,
                                           Colour (0x65000000), 0.0f, H, false));
        g.fillRect (0.0f, 0.0f, W, H);
        g.setColour (Colours::white.withAlpha (0.10f));
        g.fillRect (E + 1.0f, 2.0f, W - 2.0f * E - 2.0f, 0.7f);
        g.setColour (Colours::black.withAlpha (0.30f));
        g.fillRect (E + 1.0f, H - 3.0f, W - 2.0f * E - 2.0f, 1.0f);

        // juntas orejas / placa
        for (float x : { E, W - E })
        {
            g.setColour (Colours::black.withAlpha (0.8f));
            g.fillRect (x - 1.0f, 0.0f, 2.0f, H);
            g.setColour (Colours::white.withAlpha (0.16f));
            g.fillRect (x + (x < W * 0.5f ? 1.0f : -2.0f), 0.0f, 1.0f, H);
        }
        g.setColour (Colours::white.withAlpha (0.28f));  g.fillRect (0.0f, 0.0f, W, 1.5f);
        g.setColour (Colours::black.withAlpha (0.85f));  g.fillRect (0.0f, H - 2.0f, W, 2.0f);

        // ranuras y tornillos de rack
        for (float cx : { E * 0.5f, W - E * 0.5f })
            for (float cy : { H * 0.22f, H * 0.78f })
            {
                g.setColour (Colours::black.withAlpha (0.9f));
                g.fillRoundedRectangle (cx - 8.0f, cy - 17.0f, 16.0f, 34.0f, 8.0f);
                g.setColour (Colours::white.withAlpha (0.22f));
                g.drawRoundedRectangle (cx - 8.5f, cy - 16.5f, 17.0f, 35.0f, 8.5f, 0.8f);
                drawScrew (g, { cx, cy }, 9.5f, cx * 0.37f + cy);
            }
        // tornillos de placa
        for (float x : { 66.0f, W - 66.0f })
            for (float y : { 17.0f, H - 17.0f })
                drawScrew (g, { x, y }, 6.0f, x * 0.21f + y);

        // logotipo y rotulos superiores
        engravedText (g, "CRAY LDR", { 88.0f, 4.0f, 260.0f, 28.0f }, silk (23.0f).withExtraKerningFactor (0.22f), Justification::centredLeft);
        engravedText (g, "VOCAL SPACE  //  STUDIO REVERB PROCESSOR", { W * 0.5f - 330.0f, 6.0f, 660.0f, 24.0f },
                      silk (15.0f).withExtraKerningFactor (0.28f), Justification::centred, 0.8f);
        engravedText (g, "2U  19\" RACK UNIT", { W - 330.0f, 8.0f, 245.0f, 20.0f },
                      silk (11.0f).withExtraKerningFactor (0.2f), Justification::centredRight, 0.55f);

        // secciones
        for (int i = 0; i < 8; ++i)
        {
            const float sx = (float) ui::kSecX[i], sw = (float) ui::kSecW[i];
            Rectangle<float> r (sx + 0.5f, 34.5f, sw - 1.0f, 306.0f);
            g.setColour (Colours::black.withAlpha (0.12f));
            g.fillRoundedRectangle (r, 4.0f);
            g.setColour (Colours::black.withAlpha (0.65f));
            g.drawRoundedRectangle (r, 4.0f, 1.4f);
            g.setColour (Colours::white.withAlpha (0.14f));
            g.drawRoundedRectangle (r.reduced (1.4f), 3.0f, 0.8f);

            engravedText (g, String::formatted ("%02d", i + 1) + "   " + ui::kSecName[i],
                          { sx + 12.0f, 37.0f, sw - 24.0f, 18.0f },
                          silk (13.0f).withExtraKerningFactor (0.16f), Justification::centredLeft);
            g.setColour (col::print.withAlpha (0.55f));
            g.fillRect (sx + 10.0f, 57.0f, sw - 20.0f, 1.2f);
        }

        engravedText (g, "CRAY LDR AUDIO  -  VOCAL SPACE  -  VST3 WIN x64", { W * 0.5f - 300.0f, 341.0f, 600.0f, 12.0f },
                      silk (9.5f).withExtraKerningFactor (0.25f), Justification::centred, 0.4f);
    }

private:
    Image tex;
};

// ---------- LookAndFeel de hardware ----------
class RackLookAndFeel : public LookAndFeel_V4
{
public:
    void drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider& s) override
    {
        const bool selector = (bool) s.getProperties().getWithDefault ("selector", false);
        const Rectangle<float> area ((float) x, (float) y, (float) w, (float) h);
        const float d = jmin (area.getWidth(), area.getHeight());
        const auto c = area.getCentre();
        const float R = d * 0.5f;
        const float angle = a0 + pos * (a1 - a0);
        const float bodyR = R * (selector ? 0.80f : 0.64f);

        if (! selector)
        {
            for (int i = 0; i < 11; ++i)
            {
                const float a = a0 + ((float) i / 10.0f) * (a1 - a0);
                const bool major = (i % 5 == 0);
                g.setColour (col::print.withAlpha (major ? 0.95f : 0.65f));
                g.drawLine (Line<float> (polar (c, bodyR + R * 0.10f, a), polar (c, R * (major ? 0.98f : 0.88f), a)),
                            major ? 1.8f : 1.2f);
            }
        }

        // sombra
        g.setColour (Colours::black.withAlpha (0.5f));
        g.fillEllipse (Rectangle<float> (bodyR * 2.0f + 6.0f, bodyR * 2.0f + 6.0f).withCentre ({ c.x + 1.5f, c.y + 3.5f }));

        // faldon con moleteado
        g.setGradientFill (ColourGradient (Colour (0xff55585d), c.x - bodyR * 0.8f, c.y - bodyR * 0.9f,
                                           Colour (0xff0b0c0d), c.x + bodyR * 0.8f, c.y + bodyR * 0.9f, false));
        g.fillEllipse (c.x - bodyR, c.y - bodyR, 2 * bodyR, 2 * bodyR);
        g.setColour (Colours::black.withAlpha (0.55f));
        for (int i = 0; i < 60; ++i)
        {
            const float a = (float) i * MathConstants<float>::twoPi / 60.0f;
            g.drawLine (Line<float> (polar (c, bodyR * 0.90f, a), polar (c, bodyR * 0.99f, a)), 1.0f);
        }

        // tapa mecanizada
        const float capR = bodyR * 0.80f;
        if (selector)
            g.setGradientFill (ColourGradient (Colour (0xff4a4d52), c.x - capR * 0.5f, c.y - capR * 0.6f,
                                               Colour (0xff121314), c.x + capR * 0.9f, c.y + capR * 0.9f, false));
        else
            g.setGradientFill (ColourGradient (Colour (0xffe9ebee), c.x - capR * 0.5f, c.y - capR * 0.6f,
                                               Colour (0xff7b7e83), c.x + capR * 0.9f, c.y + capR * 0.9f, false));
        g.fillEllipse (c.x - capR, c.y - capR, 2 * capR, 2 * capR);
        for (float r = capR * 0.12f; r < capR; r += 1.6f)
        {
            g.setColour (((int) (r * 2.0f) & 1) ? Colours::white.withAlpha (0.05f) : Colours::black.withAlpha (0.07f));
            g.drawEllipse (c.x - r, c.y - r, 2 * r, 2 * r, 0.7f);
        }
        g.setColour (Colours::black.withAlpha (0.5f));
        g.drawEllipse (c.x - capR, c.y - capR, 2 * capR, 2 * capR, 1.0f);

        Path hl;
        hl.addCentredArc (c.x, c.y, capR - 0.8f, capR - 0.8f, 0.0f, -1.9f, -0.3f, true);
        g.setColour (Colours::white.withAlpha (0.55f));
        g.strokePath (hl, PathStrokeType (1.2f));

        // indicador de posicion
        Path ind;
        ind.startNewSubPath (polar (c, capR * 0.28f, angle));
        ind.lineTo (polar (c, capR * 0.92f, angle));
        g.setColour (selector ? col::print : Colour (0xff101113));
        g.strokePath (ind, PathStrokeType (2.8f, PathStrokeType::curved, PathStrokeType::rounded));
        const auto dot = polar (c, bodyR * 0.90f, angle);
        g.setColour (col::print);
        g.fillEllipse (dot.x - 1.8f, dot.y - 1.8f, 3.6f, 3.6f);
    }

    void drawComboBox (Graphics& g, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, ComboBox&) override
    {
        const Rectangle<float> outer (0.5f, 0.5f, (float) width - 1.0f, (float) height - 1.0f);
        g.setColour (Colours::black.withAlpha (0.75f));
        g.fillRoundedRectangle (outer.translated (0.0f, 1.5f), 3.0f);
        g.setGradientFill (ColourGradient (Colour (0xff777b80), outer.getX(), outer.getY(),
                                           Colour (0xff25282c), outer.getRight(), outer.getBottom(), false));
        g.fillRoundedRectangle (outer, 3.0f);
        const auto display = outer.reduced (2.0f);
        g.setGradientFill (ColourGradient (Colour (0xff090a0b), display.getX(), display.getY(),
                                           Colour (0xff1a1b1d), display.getX(), display.getBottom(), false));
        g.fillRoundedRectangle (display, 2.0f);
        g.setColour (Colours::white.withAlpha (0.18f));
        g.drawRoundedRectangle (display, 2.0f, 0.7f);

        const float cx = (float) buttonX + (float) buttonW * 0.5f;
        const float cy = (float) buttonY + (float) buttonH * 0.5f;
        Path arrow;
        arrow.addTriangle (cx - 4.5f, cy - 2.0f, cx + 4.5f, cy - 2.0f, cx, cy + 3.5f);
        g.setColour (col::amber.withAlpha (isButtonDown ? 1.0f : 0.88f));
        g.fillPath (arrow);
    }

    int getSliderThumbRadius (Slider&) override { return 15; }

    Slider::SliderLayout getSliderLayout (Slider& s) override
    {
        if (s.getSliderStyle() == Slider::LinearVertical)
        {
            Slider::SliderLayout l;
            l.sliderBounds = s.getLocalBounds().reduced (0, 16);
            return l;
        }
        return LookAndFeel_V4::getSliderLayout (s);
    }

    void drawLinearSlider (Graphics& g, int x, int y, int w, int h, float sliderPos, float, float,
                           Slider::SliderStyle, Slider&) override
    {
        const float cx = (float) x + (float) w * 0.5f;
        for (int i = 0; i < 11; ++i)
        {
            const float ty = (float) y + (float) h - (float) i * ((float) h / 10.0f);
            const bool mj = (i % 5 == 0);
            g.setColour (col::print.withAlpha (0.85f));
            g.drawLine (cx - 21.0f, ty, cx - (mj ? 12.0f : 15.0f), ty, 1.2f);
            g.drawLine (cx + 21.0f, ty, cx + (mj ? 12.0f : 15.0f), ty, 1.2f);
        }
        Rectangle<float> slot (cx - 3.5f, (float) y - 3.0f, 7.0f, (float) h + 6.0f);
        g.setColour (Colours::black);
        g.fillRoundedRectangle (slot, 3.5f);
        g.setColour (Colours::white.withAlpha (0.14f));
        g.drawRoundedRectangle (slot.expanded (0.8f), 4.0f, 0.8f);

        Rectangle<float> cap (cx - 17.0f, sliderPos - 14.0f, 34.0f, 28.0f);
        g.setColour (Colours::black.withAlpha (0.5f));
        g.fillRoundedRectangle (cap.translated (2.0f, 4.0f), 4.0f);
        g.setGradientFill (ColourGradient (Colour (0xff62656a), cap.getX(), cap.getY(),
                                           Colour (0xff141517), cap.getX(), cap.getBottom(), false));
        g.fillRoundedRectangle (cap, 4.0f);
        for (int k = 1; k < 7; ++k)
        {
            const float ly = cap.getY() + (float) k * 4.0f;
            if (std::abs (ly - sliderPos) < 3.0f) continue;
            g.setColour (Colours::black.withAlpha (0.45f));
            g.drawLine (cap.getX() + 3.0f, ly, cap.getRight() - 3.0f, ly, 1.0f);
            g.setColour (Colours::white.withAlpha (0.08f));
            g.drawLine (cap.getX() + 3.0f, ly + 1.0f, cap.getRight() - 3.0f, ly + 1.0f, 0.8f);
        }
        g.setColour (col::print);
        g.fillRect (cap.getX() + 3.0f, sliderPos - 1.0f, cap.getWidth() - 6.0f, 2.0f);
        g.setColour (Colours::white.withAlpha (0.35f));
        g.drawRoundedRectangle (cap.reduced (0.5f), 4.0f, 1.0f);
    }
};

// ---------- Celda de control (potenciometro o fader con rotulo y lectura) ----------
class KnobCell : public Component
{
public:
    using Fmt = std::function<String (float)>;
    std::function<void (const String&, const String&)> onTouch;

    KnobCell (AudioProcessorValueTreeState& apvts, const String& paramId, const String& caption, Fmt f,
              Slider::SliderStyle style = Slider::RotaryHorizontalVerticalDrag)
        : text (caption), fmt (std::move (f)), linear (style == Slider::LinearVertical)
    {
        slider.setSliderStyle (style);
        slider.setTextBoxStyle (Slider::NoTextBox, true, 0, 0);
        if (! linear)
            slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
        addAndMakeVisible (slider);
        attachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (apvts, paramId, slider);
        slider.onValueChange = [this]
        {
            repaint();
            if (onTouch && slider.isMouseOverOrDragging())
                onTouch (text, valueText());
        };
    }

    String valueText() const { return fmt ? fmt ((float) slider.getValue()) : String (slider.getValue()); }

    void resized() override
    {
        const int top = 18, bottom = 24;
        if (linear) slider.setBounds (getWidth() / 2 - 23, top, 46, getHeight() - top - bottom);
        else        slider.setBounds (0, top, getWidth(), getHeight() - top - bottom);
    }

    void paint (Graphics& g) override
    {
        g.setColour (col::print.withAlpha (0.92f));
        g.setFont (silk (13.5f).withExtraKerningFactor (0.1f));
        g.drawText (text, 0, 0, getWidth(), 18, Justification::centred, false);

        auto win = Rectangle<float> (0.0f, (float) getHeight() - 22.0f, (float) getWidth(), 22.0f)
                       .withSizeKeepingCentre (jmin ((float) getWidth() - 4.0f, 82.0f), 19.0f);
        g.setGradientFill (ColourGradient (Colour (0xff000000), win.getX(), win.getY(),
                                           Colour (0xff17130a), win.getX(), win.getBottom(), false));
        g.fillRoundedRectangle (win, 3.0f);
        g.setColour (Colours::white.withAlpha (0.2f));
        g.drawRoundedRectangle (win, 3.0f, 0.9f);
        g.setColour (col::amber);
        g.setFont (mono (12.5f));
        g.drawText (valueText(), win, Justification::centred, false);
    }

    Slider slider;

private:
    String text;
    Fmt fmt;
    bool linear;
    std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> attachment;
};

// ---------- Selector rotativo de motor (4 posiciones) ----------
class EngineSelector : public Component
{
public:
    EngineSelector (AudioProcessorValueTreeState& apvts, const String& paramId, StringArray n)
        : names (std::move (n))
    {
        slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (Slider::NoTextBox, true, 0, 0);
        slider.getProperties().set ("selector", true);
        slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
        slider.setMouseDragSensitivity (120);
        addAndMakeVisible (slider);
        attachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (apvts, paramId, slider);
        slider.onValueChange = [this] { repaint(); };
    }

    void resized() override
    {
        slider.setBounds (Rectangle<int> (110, 110).withCentre ({ getWidth() / 2, getHeight() / 2 }));
    }

    void paint (Graphics& g) override
    {
        const Point<float> c ((float) getWidth() * 0.5f, (float) getHeight() * 0.5f);
        const int active = (int) std::lround (slider.getValue());
        for (int i = 0; i < names.size(); ++i)
        {
            const float a = MathConstants<float>::pi * (1.25f + 0.5f * (float) i);
            const bool on = (i == active);
            g.setColour (on ? col::amber : col::print.withAlpha (0.85f));
            g.drawLine (Line<float> (polar (c, 49.0f, a), polar (c, 56.0f, a)), on ? 2.4f : 1.4f);
            const auto p = polar (c, 59.0f, a);
            const bool left = std::sin (a) < 0.0f;
            Rectangle<float> r = left ? Rectangle<float> (p.x - 49.0f, p.y - 8.0f, 47.0f, 16.0f)
                                      : Rectangle<float> (p.x + 2.0f, p.y - 8.0f, 47.0f, 16.0f);
            g.setFont (silk (11.0f).withExtraKerningFactor (0.08f));
            g.drawText (names[i], r, left ? Justification::centredRight : Justification::centredLeft, false);
        }
    }

    Slider slider;

private:
    StringArray names;
    std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> attachment;
};

// ---------- LED ----------
class LedLamp : public Component
{
public:
    LedLamp (Colour c, String lbl = {}) : colour (c), label (std::move (lbl)) { setInterceptsMouseClicks (false, false); }
    void setOn (bool b) { if (b != on) { on = b; repaint(); } }

    void paint (Graphics& g) override
    {
        const float labelH = label.isNotEmpty() ? 13.0f : 0.0f;
        const float d = jmin ((float) getWidth(), (float) getHeight() - labelH) - 2.0f;
        const Rectangle<float> r (((float) getWidth() - d) * 0.5f, 1.0f, d, d);
        g.setColour (Colour (0xff050505));
        g.fillEllipse (r.expanded (1.5f));
        g.setColour (Colours::white.withAlpha (0.2f));
        g.drawEllipse (r.expanded (1.5f), 0.8f);
        const auto lens = r.reduced (d * 0.12f);
        if (on)
        {
            g.setColour (colour.withAlpha (0.22f));
            g.fillEllipse (r.expanded (1.0f));
            g.setGradientFill (ColourGradient (colour.brighter (0.7f), lens.getCentreX(), lens.getCentreY(),
                                               colour.darker (0.25f), lens.getRight(), lens.getBottom(), true));
        }
        else
            g.setColour (colour.withMultipliedBrightness (0.2f).withMultipliedSaturation (0.7f));
        g.fillEllipse (lens);
        g.setColour (Colours::white.withAlpha (on ? 0.5f : 0.22f));
        g.fillEllipse (lens.getX() + d * 0.12f, lens.getY() + d * 0.08f, d * 0.22f, d * 0.16f);

        if (label.isNotEmpty())
        {
            g.setColour (col::print.withAlpha (0.85f));
            g.setFont (silk (9.5f).withExtraKerningFactor (0.1f));
            g.drawText (label, 0, getHeight() - 13, getWidth(), 13, Justification::centred, false);
        }
    }

private:
    Colour colour;
    String label;
    bool on = false;
};

// ---------- Medidor VU analogico ----------
class VuMeter : public Component
{
public:
    VuMeter (String tag) : tagText (std::move (tag)) { setInterceptsMouseClicks (false, false); }

    // rms/peak lineales; 0 VU = -18 dBFS RMS
    void setLevels (float rms, float peak)
    {
        const float db = jlimit (-20.0f, 3.5f, 20.0f * std::log10 (jmax (rms, 1.0e-5f)) + 18.0f);
        shown += 0.45f * (db - shown);
        const bool pk = peak > 0.89f;
        if (std::abs (shown - lastDrawn) > 0.02f || pk != peakOn)
        {
            peakOn = pk;
            lastDrawn = shown;
            repaint();
        }
    }

    void paint (Graphics& g) override
    {
        const auto b = getLocalBounds().toFloat();
        g.setGradientFill (ColourGradient (Colour (0xff484a4f), 0, 0, Colour (0xff0b0c0d), 0, b.getBottom(), false));
        g.fillRoundedRectangle (b, 6.0f);
        g.setColour (Colours::white.withAlpha (0.18f));
        g.drawRoundedRectangle (b.reduced (0.5f), 6.0f, 1.0f);

        const auto f = b.reduced (7.0f);
        g.setGradientFill (ColourGradient (Colour (0xfff4e6b6), f.getCentreX(), f.getBottom(),
                                           Colour (0xffb08f44), f.getCentreX() + f.getWidth() * 0.7f, f.getBottom(), true));
        g.fillRoundedRectangle (f, 3.0f);

        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (f.toNearestInt());

        const Point<float> P (f.getCentreX(), f.getBottom() + 28.0f);
        const float rS = P.y - (f.getY() + 24.0f);
        const float th = 0.78f;
        auto angleFor = [th] (float vu) { return -th + 2.0f * th * ((vu + 20.0f) / 23.0f); };

        // zona roja y arco
        Path arc, red;
        arc.addCentredArc (P.x, P.y, rS + 3.0f, rS + 3.0f, 0.0f, angleFor (-20.0f), angleFor (0.0f), true);
        red.addCentredArc (P.x, P.y, rS + 3.0f, rS + 3.0f, 0.0f, angleFor (0.0f), angleFor (3.0f), true);
        g.setColour (Colour (0xff231d10));
        g.strokePath (arc, PathStrokeType (1.4f));
        g.setColour (Colour (0xffc4322b));
        g.strokePath (red, PathStrokeType (4.0f));

        for (int v = -20; v <= 3; ++v)
        {
            const bool major = (v == -20 || v == -10 || v == -7 || v == -5 || v == -3 || v == 0 || v == 3);
            const float a = angleFor ((float) v);
            g.setColour (v > 0 ? Colour (0xffc4322b) : Colour (0xff231d10));
            g.drawLine (Line<float> (polar (P, rS - (major ? 8.0f : 4.0f), a), polar (P, rS + 1.0f, a)), major ? 1.5f : 0.9f);
            if (major)
            {
                g.setFont (silk (9.5f));
                const auto tp = polar (P, rS - 16.0f, a);
                g.drawText (v == 3 ? "+3" : String (std::abs (v)), Rectangle<float> (tp.x - 10.0f, tp.y - 6.0f, 20.0f, 12.0f),
                            Justification::centred, false);
            }
        }

        g.setColour (Colour (0xff231d10));
        g.setFont (silk (15.0f));
        g.drawText ("VU", Rectangle<float> (f.getX() + 8.0f, f.getBottom() - 22.0f, 40.0f, 18.0f), Justification::centredLeft, false);
        g.setFont (silk (10.0f).withExtraKerningFactor (0.12f));
        g.drawText (tagText, Rectangle<float> (f.getRight() - 48.0f, f.getBottom() - 20.0f, 40.0f, 14.0f), Justification::centredRight, false);

        // lampara de pico
        const Point<float> lp (f.getRight() - 12.0f, f.getY() + 12.0f);
        g.setColour (Colour (0xff231d10));
        g.setFont (silk (8.5f));
        g.drawText ("PEAK", Rectangle<float> (lp.x - 36.0f, lp.y - 6.0f, 26.0f, 12.0f), Justification::centredRight, false);
        g.setColour (Colours::black);
        g.fillEllipse (lp.x - 5.5f, lp.y - 5.5f, 11.0f, 11.0f);
        g.setColour (peakOn ? col::ledRed.brighter (0.4f) : col::ledRed.withMultipliedBrightness (0.25f));
        g.fillEllipse (lp.x - 4.0f, lp.y - 4.0f, 8.0f, 8.0f);

        // aguja
        const float a = angleFor (shown);
        g.setColour (Colours::black.withAlpha (0.25f));
        g.drawLine (Line<float> (P.translated (2.0f, 2.0f), polar (P, rS + 6.0f, a).translated (2.0f, 2.0f)), 1.6f);
        g.setColour (Colour (0xff0e0e0e));
        g.drawLine (Line<float> (P, polar (P, rS + 6.0f, a)), 1.5f);

        // reflejo del cristal
        Path glare;
        glare.startNewSubPath (f.getX(), f.getY());
        glare.lineTo (f.getX() + f.getWidth() * 0.62f, f.getY());
        glare.lineTo (f.getX() + f.getWidth() * 0.34f, f.getBottom());
        glare.lineTo (f.getX(), f.getBottom());
        glare.closeSubPath();
        g.setColour (Colours::white.withAlpha (0.10f));
        g.fillPath (glare);
    }

private:
    String tagText;
    float shown = -20.0f, lastDrawn = -99.0f;
    bool peakOn = false;
};

// ---------- Medidor de reduccion de ganancia del de-esser ----------
class GrMeter : public Component
{
public:
    GrMeter() { setInterceptsMouseClicks (false, false); }
    void setGr (float db)
    {
        if (std::abs (db - gr) > 0.05f) { gr = db; repaint(); }
    }

    void paint (Graphics& g) override
    {
        g.setColour (col::print.withAlpha (0.92f));
        g.setFont (silk (12.0f).withExtraKerningFactor (0.1f));
        g.drawText ("DE-ESS", 0, 0, getWidth(), 16, Justification::centred, false);

        const Rectangle<float> win (4.0f, 22.0f, 24.0f, 12.0f * 17.0f + 8.0f);
        g.setColour (Colours::black);
        g.fillRoundedRectangle (win, 3.0f);
        g.setColour (Colours::white.withAlpha (0.2f));
        g.drawRoundedRectangle (win, 3.0f, 0.9f);

        for (int i = 0; i < 12; ++i)
        {
            const bool lit = gr > (float) i * 1.5f;
            const Colour c = (i < 9) ? col::amber : col::ledRed;
            const Rectangle<float> seg (win.getX() + 4.0f, win.getY() + 4.0f + (float) i * 17.0f, 16.0f, 13.0f);
            g.setColour (lit ? c : c.withMultipliedBrightness (0.16f));
            g.fillRoundedRectangle (seg, 2.0f);
            if (i % 2 == 0)
            {
                g.setColour (col::print.withAlpha (0.85f));
                g.setFont (silk (10.0f));
                g.drawText (String (juce::roundToInt ((float) i * 1.5f)), (int) win.getRight() + 3, (int) seg.getY(), 22, 13,
                            Justification::centredLeft, false);
            }
        }
        g.setColour (col::print.withAlpha (0.92f));
        g.setFont (silk (11.0f).withExtraKerningFactor (0.1f));
        g.drawText ("GR dB", 0, getHeight() - 16, getWidth(), 14, Justification::centred, false);
    }

private:
    float gr = 0.0f;
};

// ---------- Pantalla LCD empotrada ----------
class LcdDisplay : public Component
{
public:
    LcdDisplay() { setInterceptsMouseClicks (false, false); }
    void setMain (const String& s) { if (s != main) { main = s; repaint(); } }
    void setLine2 (const String& s) { if (s != line2) { line2 = s; repaint(); } }

    void paint (Graphics& g) override
    {
        const auto b = getLocalBounds().toFloat();
        g.setGradientFill (ColourGradient (Colour (0xff3a3c40), 0, 0, Colour (0xff0a0b0c), 0, b.getBottom(), false));
        g.fillRoundedRectangle (b, 5.0f);
        const auto gl = b.reduced (5.0f);
        g.setGradientFill (ColourGradient (Colour (0xff0a0805), gl.getX(), gl.getY(), Colour (0xff1a1409), gl.getX(), gl.getBottom(), false));
        g.fillRoundedRectangle (gl, 3.0f);
        g.setColour (Colours::white.withAlpha (0.16f));
        g.drawRoundedRectangle (gl, 3.0f, 0.8f);

        g.setFont (mono (21.0f));
        g.setColour (col::amber.withAlpha (0.07f));
        g.drawText (String::repeatedString ("8", 8), Rectangle<float> (gl.getX() + 6.0f, gl.getY() + 1.0f, gl.getWidth() - 8.0f, 24.0f), Justification::centredLeft, false);
        g.setColour (col::amber);
        g.drawText (main, Rectangle<float> (gl.getX() + 6.0f, gl.getY() + 1.0f, gl.getWidth() - 8.0f, 24.0f), Justification::centredLeft, false);
        g.setFont (mono (11.5f));
        g.setColour (col::amber.withAlpha (0.85f));
        g.drawText (line2, Rectangle<float> (gl.getX() + 6.0f, gl.getY() + 25.0f, gl.getWidth() - 8.0f, 16.0f), Justification::centredLeft, false);
    }

private:
    String main, line2 { "READY" };
};

// ---------- Interruptor mecanico ----------
class RackSwitch : public Button
{
public:
    RackSwitch (String up, String down) : Button ("rackSwitch"), upText (std::move (up)), downText (std::move (down))
    {
        setClickingTogglesState (true);
    }

    void paintButton (Graphics& g, bool, bool) override
    {
        const bool down = getToggleState();      // palanca abajo = bypass
        const float cx = (float) getWidth() * 0.5f;
        const float cy = (float) getHeight() * 0.5f;

        g.setColour (col::print.withAlpha (0.9f));
        g.setFont (silk (9.5f).withExtraKerningFactor (0.08f));
        g.drawText (upText, 0, 0, getWidth(), 12, Justification::centred, false);
        g.drawText (downText, 0, getHeight() - 12, getWidth(), 12, Justification::centred, false);

        // tuerca hexagonal
        Path hex;
        hex.addPolygon ({ cx, cy }, 6, 17.0f, 0.0f);
        g.setColour (Colours::black.withAlpha (0.5f));
        g.fillPath (hex, AffineTransform::translation (1.5f, 3.0f));
        g.setGradientFill (ColourGradient (Colour (0xffd4d6d9), cx - 14.0f, cy - 14.0f, Colour (0xff6e7176), cx + 14.0f, cy + 14.0f, false));
        g.fillPath (hex);
        g.setColour (Colours::black.withAlpha (0.55f));
        g.strokePath (hex, PathStrokeType (1.0f));
        g.setColour (Colour (0xff101112));
        g.fillEllipse (cx - 8.0f, cy - 8.0f, 16.0f, 16.0f);

        // palanca
        const float tipY = down ? cy + 30.0f : cy - 30.0f;
        Path lever;
        lever.startNewSubPath (cx, cy);
        lever.lineTo (cx, tipY);
        g.setColour (Colours::black.withAlpha (0.45f));
        g.strokePath (lever, PathStrokeType (7.0f, PathStrokeType::curved, PathStrokeType::rounded), AffineTransform::translation (2.0f, 2.0f));
        g.setGradientFill (ColourGradient (Colour (0xfff0f1f2), cx - 4.0f, 0.0f, Colour (0xff7d8085), cx + 4.0f, 0.0f, false));
        g.strokePath (lever, PathStrokeType (7.0f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setGradientFill (ColourGradient (Colour (0xffffffff), cx - 3.0f, tipY - 4.0f, Colour (0xff8a8d92), cx + 4.0f, tipY + 5.0f, true));
        g.fillEllipse (cx - 7.0f, tipY - 7.0f, 14.0f, 14.0f);
    }

private:
    String upText, downText;
};

class RackPushButton : public Button
{
public:
    explicit RackPushButton (String caption) : Button ("rackPushButton"), text (std::move (caption))
    {
        setMouseCursor (MouseCursor::PointingHandCursor);
    }

    void paintButton (Graphics& g, bool highlighted, bool down) override
    {
        const auto b = getLocalBounds().toFloat();
        const auto bezel = b.reduced (1.0f);
        g.setColour (Colours::black.withAlpha (0.72f));
        g.fillRoundedRectangle (bezel.translated (0.0f, 2.0f), 4.0f);
        g.setGradientFill (ColourGradient (Colour (0xff777b80), bezel.getX(), bezel.getY(),
                                           Colour (0xff17191c), bezel.getRight(), bezel.getBottom(), false));
        g.fillRoundedRectangle (bezel, 4.0f);
        const auto cap = bezel.reduced (3.0f).translated (0.0f, down ? 1.5f : 0.0f);
        g.setGradientFill (ColourGradient (down ? Colour (0xff17191c) : Colour (0xffd7d9dc),
                                           cap.getX(), cap.getY(),
                                           down ? Colour (0xff34373b) : Colour (0xff55595e),
                                           cap.getRight(), cap.getBottom(), false));
        g.fillRoundedRectangle (cap, 2.5f);
        g.setColour (Colours::white.withAlpha (highlighted ? 0.48f : 0.22f));
        g.drawRoundedRectangle (cap.reduced (0.5f), 2.0f, 0.8f);
        const auto led = Rectangle<float> (cap.getRight() - 12.0f, cap.getCentreY() - 2.5f, 5.0f, 5.0f);
        g.setColour (getToggleState() ? col::amber : col::amber.withMultipliedBrightness (0.18f));
        g.fillEllipse (led);
        g.setColour (col::print.withAlpha (0.96f));
        g.setFont (mono (9.5f));
        g.drawText (text, cap.reduced (5.0f, 0.0f).withTrimmedRight (10.0f), Justification::centred, false);
    }

private:
    String text;
};

} // namespace hw
