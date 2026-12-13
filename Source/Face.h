#pragma once

// The person's mockup as the faceplate, with real controls laid over it (image coordinates, 1774x887)
struct Face : juce::Component {
  Face(Processor& pr, Skin& sk) : p(pr), skin(sk), kb(pr.keys, juce::MidiKeyboardComponent::horizontalKeyboard) {
    img = juce::ImageCache::getFromMemory(BinaryData::faceplate_png, BinaryData::faceplate_pngSize);
    const int ox[] {72,113,154,196,240,282,355,400,445};
    for (int i = 0; i < 9; ++i) {
      knob(oid(i,"semi"), ox[i], 222); knob(oid(i,"fine"), ox[i], 267); fader(oid(i,"level"), ox[i], 313, 82);
      auto* t = toggles.add(new juce::ToggleButton(juce::String(i + 1))); t->setBounds(ox[i] - 17, 395, 34, 20); addAndMakeVisible(t);
      ba.add(new APVTS::ButtonAttachment(p.state, oid(i,"on"), *t));
    }
    knob("cut",522,222); knob("res",592,245,80); knob("ftype",522,267); knob("fenv",518,340); knob("ktrk",569,340); knob("drive",621,340);
    const char* amp[] {"aa","ad","as","ar"}; const char* flt[] {"fa","fd","fs","fr"};
    for (int i = 0; i < 4; ++i) { int x = 1152 + i * 46; knob(amp[i],x,222); knob(flt[i],x,267); fader(amp[i],x,313,82); }
    const char* lfo[] {"lrate","lpitch","lcut"}; const char* m1[] {"fm","ratio","slev"}; const char* m2[] {"stune","sstart","srev"};
    for (int i = 0; i < 3; ++i) {
      knob(lfo[i], 1367 + i * 49, 222); fader(lfo[i], 1367 + i * 49, 313, 82);
      knob(m1[i], 1540 + i * 49, 222); knob(m2[i], 1540 + i * 49, 267); fader(m1[i], 1540 + i * 49, 313, 82);
    }
    const char* wt[] {"wtpos","wtscan","wtenv","wtlev"}; const int wx[] {65,118,174,230};
    for (int i = 0; i < 4; ++i) { knob(wt[i], wx[i], 473); fader(wt[i], wx[i], 515, 72); }
    button(newer, "NEW", 0, 0, [this] { p.newTable(); repaint(); }); newer.setBounds(200, 427, 52, 22);
    button(back, "<", 0, 0, [this] { p.useTable(p.tableSeed - 1); repaint(); }); back.setBounds(48, 427, 28, 22);
    button(fwd, ">", 0, 0, [this] { p.useTable(p.tableSeed + 1); repaint(); }); fwd.setBounds(80, 427, 28, 22);
    knob("udet",579,473); knob("uspread",638,473); knob("uvoices",698,473); fader("udet",579,515,72); fader("uspread",638,515,72);
    for (auto* w : { &bend, &modWheel }) { w->setSliderStyle(juce::Slider::LinearVertical); w->setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0); addAndMakeVisible(*w); }
    bend.setRange(0, 16383, 1); bend.setValue(8192); bend.setBounds(25, 622, 36, 105); modWheel.setRange(0, 1); modWheel.setBounds(100, 622, 36, 105);
    bend.onValueChange = [this] { p.pitchWheel = (int) bend.getValue(); };
    bend.onDragEnd = [this] { bend.setValue(8192); };
    modWheel.onValueChange = [this] { p.params.modw = (float) modWheel.getValue(); };
    knob("ratio",315,473); knob("fm",417,473); fader("ratio",315,515,72); fader("fm",417,515,72);
    const char* fx[] {"rmix","dmix","cmix","pmix","lmix"}; const char* q[] {"eqlo","eqmid","eqhi","eqfq"};
    for (int i = 0; i < 5; ++i) { knob(fx[i], 1091 + i * 51, 473); fader(fx[i], 1091 + i * 51, 515, 72); }
    for (int i = 0; i < 4; ++i) { knob(q[i], 1397 + i * 58, 473); fader(q[i], 1397 + i * 58, 515, 72); }
    knob("master",1686,473,52); fader("master",1688,515,75);
    juce::String cat;
    for (int c = 0; c < 32; ++c) {
      juce::PopupMenu sub; for (int j = c * 20; j < c * 20 + 20; ++j) sub.addItem(j + 1, presetName(j));
      for (int b = 0; b < 8; ++b) if (bigCats[b] == c)
        for (int h = 0; h < extra; h += 100) {
          juce::PopupMenu page; const int end = juce::jmin(extra, h + 100);
          for (int j = h; j < end; ++j) { const int id = basePresets + b * extra + j; page.addItem(id + 1, presetName(id)); }
          sub.addSubMenu(juce::String(h + 21) + " to " + juce::String(end + 20), page);
        }
      list.getRootMenu()->addSubMenu(recipes[c].cat, sub);
    }
    list.setTextWhenNothingSelected("Choose a preset"); list.setBounds(722, 337, 334, 33); addAndMakeVisible(list);
    list.onChange = [this] { if (list.getSelectedId() > 0) pick(list.getSelectedId() - 1); };
    dial.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); dial.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    dial.setRange(0, numPresets - 1, 1); dial.setBounds(842, 420, 100, 100); addAndMakeVisible(dial);
    dial.onValueChange = [this] { pick((int) dial.getValue()); };
    button(browse, "BROWSE", 758, 451, [this] { list.showPopup(); });
    button(write, "WRITE", 758, 533, [this] { file(true); });
    button(open, "LOAD", 758, 492, [this] { file(false); });
    kb.setKeyWidth(1180.0f / 36); kb.setAvailableRange(36, 96); kb.setLowestVisibleKey(36); kb.setBounds(375, 618, 1180, 184); addAndMakeVisible(kb);
    if (p.preset >= 0) list.setSelectedId(p.preset + 1, juce::dontSendNotification);
    setSize(1774, 887);
  }
  void pick(int i) {
    if (i != p.preset) p.applyPreset(i);
    list.setSelectedId(i + 1, juce::dontSendNotification); dial.setValue(i, juce::dontSendNotification); repaint();
  }
  void file(bool save) {
    chooser = std::make_unique<juce::FileChooser>(save ? "Save preset" : "Load preset", juce::File(), "*.tmpreset");
    int flags = save ? juce::FileBrowserComponent::saveMode : juce::FileBrowserComponent::openMode;
    chooser->launchAsync(flags | juce::FileBrowserComponent::canSelectFiles, [this, save](const juce::FileChooser& c) {
      auto f = c.getResult(); if (f == juce::File()) return;
      juce::MemoryBlock m;
      if (save) { p.getStateInformation(m); f.withFileExtension("tmpreset").replaceWithData(m.getData(), m.getSize()); }
      else if (f.loadFileAsData(m)) p.setStateInformation(m.getData(), (int) m.getSize());
    });
  }
  void button(juce::TextButton& b, const char* t, int x, int y, std::function<void()> fn) {
    b.setButtonText(t); b.setBounds(x, y, 62, 26); b.onClick = fn; addAndMakeVisible(b);
  }
  void add(const juce::String& id, juce::Rectangle<int> r, juce::Slider::SliderStyle st) {
    auto* s = sliders.add(new juce::Slider(st, juce::Slider::NoTextBox)); s->setBounds(r);
    s->setPopupDisplayEnabled(true, true, this); addAndMakeVisible(s); sa.add(new APVTS::SliderAttachment(p.state, id, *s));
  }
  void knob(const juce::String& id, int x, int y, int d = 40) { add(id, {x - d / 2, y - d / 2, d, d}, juce::Slider::RotaryHorizontalVerticalDrag); }
  void fader(const juce::String& id, int x, int y, int h) { add(id, {x - 17, y, 34, h}, juce::Slider::LinearVertical); }
  void paint(juce::Graphics& g) override {
    g.drawImageAt(img, 0, 0);
    g.setColour(juce::Colour(0xff0c0406)); g.fillRect(722, 374, 334, 28);
    g.setColour(juce::Colours::white); g.setFont(16.0f);
    g.drawText(p.preset < 0 ? juce::String("Factory") : juce::String(recipes[recipeOf(p.preset)].cat), 722, 374, 334, 28, juce::Justification::centred);
    // sections with no engine behind them yet are dimmed and labelled
    for (auto r : { juce::Rectangle<int>{342,455,48,132}, {445,455,52,132}, 
                    {758,492,0,0}, {965,450,62,110}, {195,605,172,195}, {1610,605,148,125} }) {
      if (r.isEmpty()) continue;
      g.setColour(juce::Colour(0xc0000000)); g.fillRect(r);
      g.setColour(juce::Colours::grey); g.drawFittedText("Not yet", r, juce::Justification::centred, 1);
    }
    g.setColour(juce::Colours::white); g.setFont(12.0f);
    g.drawText("Table " + juce::String(p.tableSeed), 50, 588, 200, 13, juce::Justification::centred);
    g.setColour(juce::Colour(0xff0c0406)); g.fillRect(678, 525, 42, 32);
    g.setColour(skin.accent); g.setFont(22.0f); g.drawText(juce::String((int) p.val("uvoices")), 678, 525, 42, 32, juce::Justification::centred);
    g.setColour(skin.accent.withAlpha(0.35f + 0.25f * std::sin(skin.time * 2)));
    g.drawRoundedRectangle(6, 6, 1762, 875, 16, 4);
    float x = std::fmod(skin.time * 250, 1774.0f); g.fillEllipse(x - 40, 415, 80, 4); g.fillEllipse(1774 - x - 40, 597, 80, 4);
    for (int i = 0; i < 12; ++i) {
      g.setColour(i < skin.level * 12 ? juce::Colours::lime : juce::Colour(0xff102010)); g.fillRect(1722, 585 - i * 7, 22, 5);
    }
  }
  Processor& p; Skin& skin; juce::Image img; juce::MidiKeyboardComponent kb; juce::ComboBox list; juce::Slider dial, bend, modWheel;
  juce::TextButton browse, write, open, newer, back, fwd; std::unique_ptr<juce::FileChooser> chooser;
  juce::OwnedArray<juce::Slider> sliders; juce::OwnedArray<juce::ToggleButton> toggles;
  juce::OwnedArray<APVTS::SliderAttachment> sa; juce::OwnedArray<APVTS::ButtonAttachment> ba;
};
