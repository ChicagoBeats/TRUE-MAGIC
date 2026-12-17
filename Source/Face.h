#pragma once

inline int rowsIn(int c) { if (c >= 42) return 25; if (c >= 32) return 500; for (int b : bigCats) if (b == c) return 20 + extra; return 20; }
inline int idOf(int c, int row) {
  if (c >= 42) return trinityStart + (c - 42) * 25 + row;
  if (c >= 32) return emoStart + (c - 32) * 500 + row;
  if (row < 20) return c * 20 + row;
  for (int b = 0; b < 8; ++b) if (bigCats[b] == c) return basePresets + b * extra + row - 20;
  return c * 20;
}
// Stays open while you audition: categories on the left, presets on the right, wheel or arrow keys to move
struct Browser : juce::Component, juce::Timer {
  static constexpr int idleMs = 10000;
  juce::uint32 used = 0;
  void touch() { used = juce::Time::getMillisecondCounter(); }
  void timerCallback() override {
    if (!isVisible()) return;
    if (isMouseOverOrDragging(true)) touch();
    else if (juce::Time::getMillisecondCounter() - used > idleMs) setVisible(false);
  }
  struct Model : juce::ListBoxModel {
    std::function<int()> count; std::function<juce::String(int)> text; std::function<void(int)> chosen;
    int getNumRows() override { return count(); }
    void paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool selected) override {
      if (selected) g.fillAll(juce::Colour(0xff9c0f1a));
      g.setColour(juce::Colours::white); g.setFont(25.0f); g.drawText(text(row), 14, 0, w - 18, h, juce::Justification::centredLeft);
    }
    void selectedRowsChanged(int row) override { if (row >= 0) chosen(row); }
  };
  // wheel rolls from one category into the next
  struct Wheel : juce::MouseListener {
    std::function<void(int)> turn;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { if (w.deltaY != 0) turn(w.deltaY < 0 ? 1 : -1); }
  };
  void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override {}
  void go(int d) { cats.selectRow((cat + d + numCats) % numCats); if (d < 0) list.scrollToEnsureRowIsOnscreen(rowsIn(cat) - 1); }
  Browser() {
    catWheel.turn = [this](int d) { if (ready()) go(d); }; cats.addMouseListener(&catWheel, true);
    listWheel.turn = [this](int d) {
      auto* v = list.getViewport();
      const bool edge = d > 0 ? v->getViewPositionY() + v->getViewHeight() >= v->getViewedComponent()->getHeight() : v->getViewPositionY() <= 0;
      if (edge && lastEdge == d && ready()) { go(d); lastEdge = 0; } else lastEdge = edge ? d : 0;
    };
    list.addMouseListener(&listWheel, true);
    cm.count = [] { return numCats; }; cm.text = [](int r) { return catName(r); };
    cm.chosen = [this](int c) { if (c != cat) { cat = c; list.deselectAllRows(); list.updateContent(); list.scrollToEnsureRowIsOnscreen(0); list.repaint(); } };
    pm.count = [this] { return rowsIn(cat); }; pm.text = [this](int r) { return presetName(idOf(cat, r)); };
    pm.chosen = [this](int r) { touch(); if (onPick) onPick(idOf(cat, r)); };
    startTimer(500);
    for (auto* l : { &cats, &list }) { l->setRowHeight(34); l->setColour(juce::ListBox::backgroundColourId, juce::Colour(0xff100406)); addAndMakeVisible(*l); }
    cats.setModel(&cm); list.setModel(&pm);
    close.onClick = [this] { setVisible(false); }; addAndMakeVisible(close);
  }
  void show(int preset) {
    touch();
    if (preset >= 0) { cat = recipeOf(preset); list.updateContent(); list.repaint(); }
    cats.selectRow(cat);
    if (preset >= 0) list.selectRow(variantOf(preset));
  }
  void resized() override {
    cats.setBounds(8, 40, 240, getHeight() - 48); list.setBounds(256, 40, getWidth() - 264, getHeight() - 48);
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

// Lazy randomizer: click a section to randomise it, right-click to lock it, Full Mix skips locked ones
struct Lazy : juce::Component {
  struct Section : juce::TextButton {
    bool locked = false; juce::String title;
    void mouseDown(const juce::MouseEvent& e) override {
      if (!e.mods.isPopupMenu()) { juce::TextButton::mouseDown(e); return; }
      locked = !locked; setButtonText(locked ? title + " (locked)" : title);
      setColour(buttonColourId, juce::Colour(locked ? 0xff3a3a3e : 0xff1a0609)); repaint();
    }
  };
  Lazy(Processor& pr) : p(pr) {
    const char* names[] {"Oscillators","Filter","Envelopes","LFO","Effects","Wavetable","Unison","FULL MIX"};
    for (int i = 0; i < 8; ++i) {
      auto& b = sec[i]; b.title = names[i]; b.setButtonText(names[i]); b.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1a0609));
      b.setBounds(2 + (i % 2) * 180, 24 + (i / 2) * 28, 176, 26); addAndMakeVisible(b);
      b.onClick = [this, i] { run(i); };
    }
    amount.setSliderStyle(juce::Slider::LinearHorizontal); amount.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    amount.setRange(0.05, 1); amount.setValue(0.5); amount.setBounds(90, 138, 266, 24); addAndMakeVisible(amount);
    undo.setBounds(2, 168, 176, 28); redo.setBounds(182, 168, 176, 28); addAndMakeVisible(undo); addAndMakeVisible(redo);
    undo.onClick = [this] { swap(past, future); }; redo.onClick = [this] { swap(future, past); };
  }
  juce::MemoryBlock snapshot() { juce::MemoryBlock m; p.getStateInformation(m); return m; }
  void swap(std::vector<juce::MemoryBlock>& from, std::vector<juce::MemoryBlock>& to) {
    if (from.empty()) return;
    to.push_back(snapshot()); p.setStateInformation(from.back().getData(), (int) from.back().getSize()); from.pop_back();
    if (done) done();
  }
  // moves a control from where it is now by up to the Amount, inside safe limits (0..1 of its travel)
  void nudge(const juce::String& id, float lo = 0, float hi = 1) {
    auto* q = p.state.getParameter(id);
    const float n = q->getValue() + (float) amount.getValue() * (juce::Random::getSystemRandom().nextFloat() - 0.5f) * 0.7f;
    q->beginChangeGesture(); q->setValueNotifyingHost(juce::jlimit(lo, hi, n)); q->endChangeGesture();
  }
  void apply(int i, bool full) {
    auto& r = juce::Random::getSystemRandom();
    if (i == 0) for (int o = 0; o < numOsc; ++o) {
      if (p.val(oid(o,"on").toRawUTF8()) < 0.5f) continue;
      if (!full && r.nextFloat() < 0.4f * (float) amount.getValue()) p.set(oid(o,"wave"), (float) r.nextInt(4));
      nudge(oid(o,"fine"), 0.4f, 0.6f); nudge(oid(o,"pw"), 0.15f, 0.85f); nudge(oid(o,"pan"), 0.1f, 0.9f); nudge(oid(o,"level"), 0.3f, 1);
    }
    if (i == 1) { nudge("cut", 0.35f, 1); nudge("res", 0, 0.7f); nudge("drive", 0, 0.6f); nudge("fenv"); nudge("ktrk"); }
    if (i == 2) { for (auto id : {"aa","fa"}) nudge(id, 0, 0.65f); for (auto id : {"ad","fd","ar","fr","fs"}) nudge(id, 0.05f, 0.85f); nudge("as", 0.2f, 1); }
    if (i == 3) { nudge("lrate"); nudge("lpitch", 0, 0.35f); nudge("lcut", 0, 0.7f); }
    if (i == 4) { nudge("dtime"); nudge("dfb", 0, 0.7f); nudge("dmix", 0, 0.45f); nudge("rsize"); nudge("rmix", 0, 0.55f);
                  nudge("cmix", 0, 0.7f); nudge("pmix", 0, 0.5f); nudge("lmix", 0, 0.4f); for (auto id : {"eqlo","eqmid","eqhi"}) nudge(id, 0.3f, 0.7f); }
    if (i == 5) { if (!full) p.newTable(); nudge("wtpos"); nudge("wtscan"); nudge("wtenv"); }
    if (i == 6) { nudge("uvoices"); nudge("udet", 0, 0.6f); nudge("uspread"); }
  }
  void run(int i) {
    if (sec[i].locked) return;
    past.push_back(snapshot()); if (past.size() > 50) past.erase(past.begin());
    future.clear();
    if (i < 7) apply(i, false); else for (int k = 0; k < 7; ++k) if (!sec[k].locked) apply(k, true);
    if (done) done();
  }
  void paint(juce::Graphics& g) override {
    g.setColour(juce::Colour(0xffe8eaee)); g.setFont(juce::Font(18.0f, juce::Font::bold));
    g.drawText("RANDOMIZER", 0, 2, getWidth(), 20, juce::Justification::centred);
    g.setFont(16.0f); g.drawText("Amount", 4, 138, 86, 24, juce::Justification::centredLeft);
  }
  Processor& p; Section sec[8]; juce::Slider amount; juce::TextButton undo { "Undo" }, redo { "Redo" };
  std::vector<juce::MemoryBlock> past, future; std::function<void()> done;
};

// XY morph pad: corners A-D each roll a random style, RANDOMIZE PAD rolls all four. Right-click the pad to lock the corners.
struct XYPad : juce::Component {
  XYPad(Processor& pr) : p(pr) {
    const char* n[] {"A","B","C","D"};
    for (int i = 0; i < 4; ++i) {
      corners[i].setButtonText(n[i]); corners[i].setBounds(10 + i * 40, 130, 38, 22); addAndMakeVisible(corners[i]);
      corners[i].onClick = [this, i] { p.randomiseCorner(i); repaint(); };
    }
    rnd.setBounds(10, 156, 160, 24); addAndMakeVisible(rnd); rnd.onClick = [this] { p.randomiseAll(); repaint(); };
    mix.setSliderStyle(juce::Slider::LinearHorizontal); mix.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0); mix.setBounds(46, 184, 124, 20); addAndMakeVisible(mix);
    mixA.reset(new APVTS::SliderAttachment(p.state, "morphmix", mix));
    power.setButtonText("XY POWER"); power.setBounds(10, 208, 160, 22); addAndMakeVisible(power);
    powerA.reset(new APVTS::ButtonAttachment(p.state, "morphon", power));
  }
  juce::Rectangle<int> pad() const { return { 10, 22, 160, 104 }; }
  void move(const juce::MouseEvent& e) {
    p.ensureReady(); p.turnOn(); const auto r = pad();
    auto put = [this](const char* id, float v) { p.state.getParameter(id)->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, v)); };
    put("morphx", (e.x - r.getX()) / (float) r.getWidth()); put("morphy", (e.y - r.getY()) / (float) r.getHeight());
  }
  void mouseDown(const juce::MouseEvent& e) override {
    if (e.mods.isPopupMenu()) { p.state.state.setProperty("morphlock", !p.morphLocked(), nullptr); repaint(); return; }
    if (pad().contains(e.getPosition())) { dragging = true; p.state.getParameter("morphx")->beginChangeGesture(); p.state.getParameter("morphy")->beginChangeGesture(); move(e); }
  }
  void mouseDrag(const juce::MouseEvent& e) override { if (dragging) move(e); }
  void mouseUp(const juce::MouseEvent&) override {
    if (dragging) { p.state.getParameter("morphx")->endChangeGesture(); p.state.getParameter("morphy")->endChangeGesture(); dragging = false; }
  }
  void paint(juce::Graphics& g) override {
    g.fillAll(juce::Colour(0xff0c0406)); g.setColour(juce::Colours::white); g.setFont(15.0f);
    g.drawText(p.morphLocked() ? "XY MORPH  (LOCKED)" : "XY MORPH", 0, 3, getWidth(), 18, juce::Justification::centred);
    g.setFont(13.0f); g.drawText("MIX", 8, 184, 36, 20, juce::Justification::centredLeft);
    const juce::Colour c[] { juce::Colour(0xff8a2be2), juce::Colour(0xff10d070), juce::Colour(0xffff2f9f), juce::Colour(0xff20c8ff) };
    const auto r = pad(); const bool on = p.state.getRawParameterValue("morphon")->load() > 0.5f;
    for (int y = 0; y < r.getHeight(); y += 5) for (int x = 0; x < r.getWidth(); x += 5) {
      const float fx = x / (float) r.getWidth(), fy = y / (float) r.getHeight();
      g.setColour(c[0].interpolatedWith(c[1], fx).interpolatedWith(c[2].interpolatedWith(c[3], fx), fy).withMultipliedBrightness(on ? 1.0f : 0.35f)); g.fillRect(r.getX() + x, r.getY() + y, 5, 5);
    }
    g.setColour(juce::Colours::white); g.setFont(13.0f);
    g.drawText("A", r.getX() + 3, r.getY() + 2, 14, 14, juce::Justification::left); g.drawText("B", r.getRight() - 17, r.getY() + 2, 14, 14, juce::Justification::right);
    g.drawText("C", r.getX() + 3, r.getBottom() - 16, 14, 14, juce::Justification::left); g.drawText("D", r.getRight() - 17, r.getBottom() - 16, 14, 14, juce::Justification::right);
    const float dx = r.getX() + p.state.getRawParameterValue("morphx")->load() * r.getWidth(), dy = r.getY() + p.state.getRawParameterValue("morphy")->load() * r.getHeight();
    g.setColour(juce::Colours::white.withAlpha(0.85f)); g.fillEllipse(dx - 8, dy - 8, 16, 16); g.setColour(juce::Colours::black); g.drawEllipse(dx - 8, dy - 8, 16, 16, 1.5f);
    g.setColour(p.morphLocked() ? juce::Colours::yellow : juce::Colour(0xffff1f2d)); g.drawRect(r, 1);
  }
  Processor& p; juce::TextButton corners[4]; juce::TextButton rnd { "RANDOMIZE PAD" }; juce::Slider mix; juce::ToggleButton power; bool dragging = false;
  std::unique_ptr<APVTS::SliderAttachment> mixA; std::unique_ptr<APVTS::ButtonAttachment> powerA;
};

// The person's mockup as the faceplate, with real controls laid over it (image coordinates, 1774x887)
struct Face : juce::Component {
  Face(Processor& pr, Skin& sk) : p(pr), skin(sk), kb(pr.keys, juce::MidiKeyboardComponent::horizontalKeyboard), lazy(pr), xy(pr) {
    xy.setBounds(1580, 605, 180, 235); addAndMakeVisible(xy);
    lazy.setBounds(195, 605, 360, 200); lazy.done = [this] { repaint(); }; addAndMakeVisible(lazy);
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
    knob("fmfine",366,473); knob("fmfb",468,473); fader("fmfine",366,515,72); fader("fmfb",468,515,72);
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
    kb.setKeyWidth(995.0f / 29); kb.setAvailableRange(36, 96); kb.setLowestVisibleKey(36); kb.setBounds(560, 618, 995, 184); addAndMakeVisible(kb);
    browser.onPick = [this](int i) { pick(i); }; browser.setBounds(520, 170, 735, 442); addAndMakeVisible(browser); browser.show(p.preset);
    showName();
    setSize(1774, 887);
  }
  void pick(int i) {
    if (i != p.preset) { p.applyPreset(i); p.baseFor = -2; }
    dial.setValue(i, juce::dontSendNotification); showName();
    if (browser.isVisible()) browser.show(i);
    repaint();
  }
  void showName() { name.setButtonText(p.preset < 0 ? juce::String("Choose a preset") : presetName(p.preset)); }
  void openBrowser() { browser.setVisible(!browser.isVisible()); if (browser.isVisible()) { browser.show(p.preset); browser.toFront(true); } }
  void step(int d) {   // previous or next preset, rolling into the neighbouring category
    if (p.preset < 0) { pick(0); return; }
    const int c = recipeOf(p.preset), n = rowsIn(c);
    const int row = variantOf(p.preset) + d;
    if (row >= n) pick(idOf((c + 1) % numCats, 0));
    else if (row < 0) pick(idOf((c + numCats - 1) % numCats, rowsIn((c + numCats - 1) % numCats) - 1));
    else pick(idOf(c, row));
  }
  // click or scroll the artwork screen to bring the preset menu back
  void wake(const juce::MouseEvent& e) {
    if (!browser.isVisible() && juce::Rectangle<int>(704, 172, 370, 235).contains(e.getEventRelativeTo(this).getPosition())) openBrowser();
  }
  void mouseDown(const juce::MouseEvent& e) override { wake(e); }
  void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails&) override { wake(e); }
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
    g.drawText(p.preset < 0 ? juce::String("Factory") : catName(recipeOf(p.preset)), 722, 374, 334, 28, juce::Justification::centred);
    // sections with no engine behind them yet are dimmed and labelled
    for (auto r : { juce::Rectangle<int>{758,492,0,0}, {965,450,62,110} }) {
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
  Processor& p; Skin& skin; juce::Image img; juce::MidiKeyboardComponent kb; Browser browser; juce::TextButton name, before, after; Lazy lazy; XYPad xy; juce::Slider dial, bend, modWheel;
  juce::TextButton browse, write, open, newer, back, fwd; std::unique_ptr<juce::FileChooser> chooser;
  juce::OwnedArray<juce::Slider> sliders; juce::OwnedArray<juce::ToggleButton> toggles;
  juce::OwnedArray<APVTS::SliderAttachment> sa; juce::OwnedArray<APVTS::ButtonAttachment> ba;
};
