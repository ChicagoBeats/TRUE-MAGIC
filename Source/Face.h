#pragma once

inline int rowsIn(int c) { for (int b : bigCats) if (b == c) return 20 + extra; return 20; }
inline int idOf(int c, int row) {
  if (row < 20) return c * 20 + row;
  for (int b = 0; b < 8; ++b) if (bigCats[b] == c) return basePresets + b * extra + row - 20;
  return c * 20;
}
// Stays open while you audition: categories on the left, presets on the right, wheel or arrow keys to move
struct Browser : juce::Component {
  struct Model : juce::ListBoxModel {
    std::function<int()> count; std::function<juce::String(int)> text; std::function<void(int)> chosen;
    int getNumRows() override { return count(); }
    void paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool selected) override {
      if (selected) g.fillAll(juce::Colour(0xff9c0f1a));
      g.setColour(juce::Colours::white); g.setFont(19.0f); g.drawText(text(row), 14, 0, w - 18, h, juce::Justification::centredLeft);
    }
    void selectedRowsChanged(int row) override { if (row >= 0) chosen(row); }
  };
  // wheel rolls from one category into the next
  struct Wheel : juce::MouseListener {
    std::function<void(int)> turn;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { if (w.deltaY != 0) turn(w.deltaY < 0 ? 1 : -1); }
  };
  void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override {}
  void go(int d) { cats.selectRow((cat + d + 32) % 32); if (d < 0) list.scrollToEnsureRowIsOnscreen(rowsIn(cat) - 1); }
  Browser() {
    catWheel.turn = [this](int d) { if (ready()) go(d); }; cats.addMouseListener(&catWheel, true);
    listWheel.turn = [this](int d) {
      auto* v = list.getViewport();
      const bool edge = d > 0 ? v->getViewPositionY() + v->getViewHeight() >= v->getViewedComponent()->getHeight() : v->getViewPositionY() <= 0;
      if (edge && lastEdge == d && ready()) { go(d); lastEdge = 0; } else lastEdge = edge ? d : 0;
    };
    list.addMouseListener(&listWheel, true);
    cm.count = [] { return 32; }; cm.text = [](int r) { return juce::String(recipes[r].cat); };
    cm.chosen = [this](int c) { if (c != cat) { cat = c; list.deselectAllRows(); list.updateContent(); list.scrollToEnsureRowIsOnscreen(0); list.repaint(); } };
    pm.count = [this] { return rowsIn(cat); }; pm.text = [this](int r) { return presetName(idOf(cat, r)); };
    pm.chosen = [this](int r) { if (onPick) onPick(idOf(cat, r)); };
    for (auto* l : { &cats, &list }) { l->setRowHeight(30); l->setColour(juce::ListBox::backgroundColourId, juce::Colour(0xff100406)); addAndMakeVisible(*l); }
    cats.setModel(&cm); list.setModel(&pm);
    close.onClick = [this] { setVisible(false); }; addAndMakeVisible(close);
  }
  void show(int preset) {
    if (preset >= 0) { cat = recipeOf(preset); list.updateContent(); list.repaint(); }
    cats.selectRow(cat);
    if (preset >= 0) list.selectRow(variantOf(preset));
  }
  void resized() override {
    cats.setBounds(8, 40, 260, getHeight() - 48); list.setBounds(276, 40, getWidth() - 284, getHeight() - 48);
    close.setBounds(getWidth() - 90, 7, 80, 28);
  }
  void paint(juce::Graphics& g) override {
    g.fillAll(juce::Colour(0xfa1a0608)); g.setColour(juce::Colour(0xffff1f2d)); g.drawRect(getLocalBounds(), 2);
    g.setColour(juce::Colours::white); g.setFont(20.0f); g.drawText("Preset browser", 14, 6, 300, 28, juce::Justification::centredLeft);
  }
  bool ready() {   // stops a trackpad flick from racing through every category
    const auto now = juce::Time::getMillisecondCounter(); if (now - last < 120) return false; last = now; return true; }
  Wheel catWheel, listWheel; int lastEdge = 0; juce::uint32 last = 0;
  std::function<void(int)> onPick; int cat = 0; Model cm, pm;
  juce::ListBox cats { "Categories" }, list { "Presets" }; juce::TextButton close { "Close" };
};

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
    name.setBounds(752, 337, 274, 33); name.onClick = [this] { openBrowser(); }; addAndMakeVisible(name);
    button(before, "<", 0, 0, [this] { step(-1); }); before.setBounds(722, 337, 28, 33);
    button(after, ">", 0, 0, [this] { step(1); }); after.setBounds(1028, 337, 28, 33);
    dial.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); dial.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    dial.setRange(0, numPresets - 1, 1); dial.setBounds(842, 420, 100, 100); addAndMakeVisible(dial);
    dial.onValueChange = [this] { pick((int) dial.getValue()); };
    button(browse, "BROWSE", 758, 451, [this] { openBrowser(); });
    button(write, "SAVE", 758, 533, [this] { file(true); });
    button(open, "LOAD", 758, 492, [this] { file(false); });
    kb.setKeyWidth(1180.0f / 36); kb.setAvailableRange(36, 96); kb.setLowestVisibleKey(36); kb.setBounds(375, 618, 1180, 184); addAndMakeVisible(kb);
    button(dice, "RANDOM", 0, 0, [this] { randomSound(); }); dice.setBounds(1600, 742, 160, 50);
    button(undo, "BACK", 0, 0, [this] {
      if (history.empty()) return;
      p.setStateInformation(history.back().getData(), (int) history.back().getSize()); history.pop_back(); showName(); repaint(); });
    undo.setBounds(1620, 798, 120, 30);
    browser.onPick = [this](int i) { pick(i); }; browser.setBounds(40, 120, 1694, 490); addChildComponent(browser);
    showName();
    setSize(1774, 887);
  }
  void pick(int i) {
    if (i != p.preset) p.applyPreset(i);
    dial.setValue(i, juce::dontSendNotification); showName();
    if (browser.isVisible()) browser.show(i);
    repaint();
  }
  // start from a random preset so it stays musical, then mutate it
  void randomSound() {
    juce::MemoryBlock before; p.getStateInformation(before); history.push_back(before);
    if (history.size() > 50) history.erase(history.begin());
    auto& r = juce::Random::getSystemRandom();
    auto v = [&r](float a, float b) { return a + r.nextFloat() * (b - a); };
    p.applyPreset(r.nextInt(numPresets));
    p.set("cut", v(400, 12000)); p.set("res", v(0.6f, 3)); p.set("udet", v(0.1f, 0.5f)); p.set("uspread", v(0.3f, 1));
    p.set("uvoices", (float) (1 + 2 * r.nextInt(3))); p.set("dmix", v(0, 0.35f)); p.set("rmix", v(0.05f, 0.45f));
    p.set("cmix", r.nextFloat() < 0.3f ? v(0.2f, 0.6f) : 0); p.set("pmix", r.nextFloat() < 0.15f ? v(0.2f, 0.6f) : 0);
    if (r.nextFloat() < 0.4f) { p.newTable(); p.set("wtpos", v(0, 1)); p.set("wtscan", v(0, 0.6f)); }
    if (!p.files.isEmpty() && r.nextFloat() < 0.35f) { p.index = r.nextInt(p.files.size()); p.load(p.files[p.index]); p.set("slev", v(0.4f, 0.9f)); }
    dial.setValue(p.preset, juce::dontSendNotification); showName(); name.setButtonText("Random: " + name.getButtonText()); repaint();
  }
  void showName() { name.setButtonText(p.preset < 0 ? juce::String("Choose a preset") : presetName(p.preset)); }
  void openBrowser() { browser.setVisible(!browser.isVisible()); if (browser.isVisible()) { browser.show(p.preset); browser.toFront(true); } }
  void step(int d) {   // previous or next preset, rolling into the neighbouring category
    if (p.preset < 0) { pick(0); return; }
    const int c = recipeOf(p.preset), n = rowsIn(c);
    const int row = variantOf(p.preset) + d;
    if (row >= n) pick(idOf((c + 1) % 32, 0));
    else if (row < 0) pick(idOf((c + 31) % 32, rowsIn((c + 31) % 32) - 1));
    else pick(idOf(c, row));
  }
  void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override {
    const auto at = e.getEventRelativeTo(this).getPosition();
    if (juce::Rectangle<int>(704, 180, 370, 225).contains(at) && w.deltaY != 0) step(w.deltaY > 0 ? -1 : 1);
  }
  void file(bool save) {
    chooser = std::make_unique<juce::FileChooser>(save ? "Save preset" : "Load preset", juce::File(), "*.tmpreset");
    int flags = save ? juce::FileBrowserComponent::saveMode : juce::FileBrowserComponent::openMode;
    chooser->launchAsync(flags | juce::FileBrowserComponent::canSelectFiles, [this, save](const juce::FileChooser& c) {
      auto f = c.getResult(); if (f == juce::File()) return;
      juce::MemoryBlock m;
      if (save) { p.getStateInformation(m); f.withFileExtension("tmpreset").replaceWithData(m.getData(), m.getSize()); }
      else if (f.loadFileAsData(m)) { p.setStateInformation(m.getData(), (int) m.getSize()); showName(); repaint(); }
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
  Processor& p; Skin& skin; juce::Image img; juce::MidiKeyboardComponent kb; Browser browser; juce::TextButton name, before, after, dice, undo; std::vector<juce::MemoryBlock> history; juce::Slider dial, bend, modWheel;
  juce::TextButton browse, write, open, newer, back, fwd; std::unique_ptr<juce::FileChooser> chooser;
  juce::OwnedArray<juce::Slider> sliders; juce::OwnedArray<juce::ToggleButton> toggles;
  juce::OwnedArray<APVTS::SliderAttachment> sa; juce::OwnedArray<APVTS::ButtonAttachment> ba;
};
