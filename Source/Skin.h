#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
// New skins subclass Skin. They only draw, so switching never touches sound.
struct Skin : juce::LookAndFeel_V4 {
  float time = 0, level = 0;
  juce::Colour accent { 0xffff1f2d };
  virtual void background(juce::Graphics&, int w, int h) = 0;
};

struct SignatureSkin : Skin {
  SignatureSkin() {
    setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1a0609));
    setColour(juce::TextButton::textColourOffId, juce::Colours::white); setColour(juce::TextButton::textColourOnId, juce::Colours::white);
    setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff120506));
    setColour(juce::ComboBox::outlineColourId, accent.darker());
    setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff120506));
    setColour(juce::PopupMenu::highlightedBackgroundColourId, accent.darker());
  }
  void background(juce::Graphics& g, int w, int h) override {
    g.setGradientFill({juce::Colour(0xff17171a), 0, 0, juce::Colour(0xff030303), 0, (float) h, false});
    g.fillAll();
    g.setColour(juce::Colours::white.withAlpha(0.025f));       // brushed metal
    for (int y = 0; y < h; y += 3) g.drawHorizontalLine(y, 0, (float) w);
    for (int i = 0; i < 14; ++i) {                             // circuit traces with travelling pulses
      float y = 30.0f + i * 63, bend = 200.0f + (i * 137) % 900;
      juce::Path t; t.startNewSubPath(0, y); t.lineTo(bend, y); t.lineTo(bend + 30, y + 30); t.lineTo((float) w, y + 30);
      g.setColour(accent.withAlpha(0.12f)); g.strokePath(t, juce::PathStrokeType(1.5f));
      float len = t.getLength(), d = std::fmod(time * (90 + i * 11) + i * 211, len);
      for (int k = 0; k < 8; ++k) {
        auto pt = t.getPointAlongPath(juce::jmax(0.0f, d - k * 9));
        g.setColour(accent.withAlpha(0.8f * (1 - k / 8.0f)));
        g.fillEllipse(pt.x - 3, pt.y - 3, 6, 6);
      }
    }
    float x = std::fmod(time * 180, w + 600.0f) - 300;          // chrome reflection sweep
    g.setGradientFill({juce::Colours::transparentWhite, x - 150, 0, juce::Colours::transparentWhite, x + 150, 0, false});
    auto grad = juce::ColourGradient(juce::Colours::transparentWhite, x - 150, 0, juce::Colours::transparentWhite, x + 150, 0, false);
    grad.addColour(0.5, juce::Colours::white.withAlpha(0.05f));
    g.setGradientFill(grad); g.fillAll();
  }
  void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override {
    auto c = juce::Rectangle<int>(x, y, w, h).toFloat().getCentre();
    float r = juce::jmin(w, h) * 0.5f - 3, a = a0 + pos * (a1 - a0);
    float glow = 0.7f + 0.3f * juce::jmin(1.0f, level * 3 + 0.3f * std::sin(time * 2 + x * 0.02f));
    juce::Path ring, val;
    ring.addCentredArc(c.x, c.y, r, r, 0, a0, a1, true); val.addCentredArc(c.x, c.y, r, r, 0, a0, a, true);
    g.setColour(juce::Colour(0xff35090c)); g.strokePath(ring, juce::PathStrokeType(3));
    g.setColour(accent.withAlpha(0.25f * glow)); g.strokePath(val, juce::PathStrokeType(7));
    g.setColour(accent.withAlpha(juce::jlimit(0.0f, 1.0f, glow))); g.strokePath(val, juce::PathStrokeType(3));
    float k = r - 4;
    g.setGradientFill({juce::Colour(0xffd9dde2), c.x - k, c.y - k, juce::Colour(0xff26282c), c.x + k, c.y + k, false});
    g.fillEllipse(c.x - k, c.y - k, 2 * k, 2 * k);
    g.setColour(juce::Colour(0xff111113)); g.fillEllipse(c.x - k + 3, c.y - k + 3, 2 * k - 6, 2 * k - 6);
    g.setColour(juce::Colours::white);
    g.drawLine({c.getPointOnCircumference(k * 0.35f, a), c.getPointOnCircumference(k - 2, a)}, 2.5f);
  }
  void drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle style, juce::Slider&) override {
    if (style == juce::Slider::LinearHorizontal) {   // horizontal slider: dark track, red lit section, metal cap
      const float cy = y + h * 0.5f;
      g.setColour(juce::Colours::black); g.fillRoundedRectangle((float) x, cy - 3, (float) w, 6, 3);
      g.setColour(accent); g.fillRoundedRectangle((float) x, cy - 2, pos - x, 4, 2);
      juce::Rectangle<float> cap(pos - 8, cy - 11, 16, 22);
      g.setGradientFill({juce::Colour(0xffeef0f3), cap.getX(), 0, juce::Colour(0xff45484e), cap.getRight(), 0, false});
      g.fillRoundedRectangle(cap, 3); g.setColour(accent); g.fillRect(pos - 1, cap.getY() + 2, 2.0f, 18.0f);
      return;
    }
    float cx = x + w * 0.5f;
    g.setColour(juce::Colours::black); g.fillRoundedRectangle(cx - 3, (float) y, 6, (float) h, 3);
    for (float ly = (float) (y + h - 4); ly > y; ly -= 7) {
      g.setColour(ly >= pos ? accent : juce::Colour(0xff35090c));
      g.fillRect(cx + 9, ly, 7.0f, 4.0f);
    }
    juce::Rectangle<float> cap(cx - 13, pos - 7, 26, 14);
    g.setGradientFill({juce::Colour(0xffeef0f3), 0, cap.getY(), juce::Colour(0xff45484e), 0, cap.getBottom(), false});
    g.fillRoundedRectangle(cap, 3); g.setColour(accent); g.fillRect(cap.getX() + 2, pos - 1, 22.0f, 2.0f);
  }
  void drawButtonBackground(juce::Graphics& g, juce::Button&, const juce::Colour& bg, bool over, bool down) override {
    auto r = g.getClipBounds().toFloat().reduced(1);   // hardware-style key: dark body, red edge that lights up
    g.setGradientFill({down ? accent.darker(0.4f) : bg.brighter(0.25f), 0, r.getY(), bg.darker(0.5f), 0, r.getBottom(), false});
    g.fillRoundedRectangle(r, 4); g.setColour(accent.withAlpha(down || over ? 1.0f : 0.65f)); g.drawRoundedRectangle(r, 4, down ? 2.0f : 1.2f);
  }
  void drawToggleButton(juce::Graphics& g, juce::ToggleButton& b, bool, bool down) override {
    auto r = b.getLocalBounds().toFloat().reduced(2).translated(0, down ? 1.5f : 0);
    g.setColour(b.getToggleState() ? accent : juce::Colour(0xff2a1214)); g.fillRoundedRectangle(r, 3);
    g.setColour(juce::Colour(0xff8a8d93)); g.drawRoundedRectangle(r, 3, 1);
    g.setColour(juce::Colours::white); g.setFont(13.0f); g.drawText(b.getButtonText(), r, juce::Justification::centred);
  }
};
