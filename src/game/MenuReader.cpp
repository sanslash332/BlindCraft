// SPDX-License-Identifier: MIT
#include "MenuReader.h"

#include <algorithm>
#include <cctype>

#include "../core/KeyCombo.h"
#include "../platform/Launcher.h"

namespace bc {

namespace {

constexpr uint32_t kCancelButton = 0x40, kDefaultButton = 0x80000;
constexpr uint64_t kClickStepMs = 50;

// Dialog names and control numbers are StarCraft's own (rez\*.bin).
constexpr const char* kMainMenu = "MainMenu";
constexpr int kMainSinglePlayer = 3;
constexpr const char* kGameType = "Delete";  // the box that asks "Original or Expansion"
constexpr int kTypeOriginal = 6, kTypeExpansion = 7;
constexpr const char* kLogin = "Login";
constexpr int kLoginOk = 4;
// Verified in rez\gluChat.bin (the lobby of an already-created game).
constexpr const char* kLobby = "Chat";
constexpr int kLobbyEdit = 10, kLobbyHistory = 11;
constexpr const char* kRaces = "RaceSelection";
constexpr const char* kScore = "End";
constexpr int kScoreColumns[] = {10, 11, 12, 8};                  // the headings
constexpr int kScoreFirstRow = 14, kScoreRowStep = 6, kScoreRows = 8;  // name, then a number per column

// A campaign's button on the race screen.
int campaignButton(int campaign) {
  static const int buttons[] = {7, 8, 6, 6, 7, 8};
  return buttons[campaign - 1];
}

// ... and the other way round; 0 for any other button.
int campaignOf(Screen screen, int button) {
  const int first = screen == Screen::ExpansionCampaign ? 4 : 1;
  for (int c = first; c < first + 3; ++c)
    if (campaignButton(c) == button) return c;
  return 0;
}

bool isBriefing(Screen s) {
  return s == Screen::BriefingTerran || s == Screen::BriefingZerg || s == Screen::BriefingProtoss;
}

// One line of speech from several of text: a pause where one sentence or
// heading ends, none where a sentence only wraps.
std::string flow(const std::string& text) {
  std::string out;
  size_t from = 0;
  while (from <= text.size()) {
    const size_t end = std::min(text.find('\n', from), text.size());
    const bool indented = from < text.size() && text[from] == ' ';
    const std::string line = trim(text.substr(from, end - from));
    from = end + 1;
    if (line.empty()) continue;
    if (!out.empty()) {
      const bool ended = std::ispunct(static_cast<unsigned char>(out.back())) != 0;
      const bool wraps = indented || std::islower(static_cast<unsigned char>(line.front())) != 0;
      out += ended || wraps ? " " : ". ";
    }
    out += line;
  }
  return out;
}

bool equal(const RECT& a, const RECT& b) {
  return a.left == b.left && a.top == b.top && a.right == b.right && a.bottom == b.bottom;
}

bool createScreen(Screen screen, const std::string& name) {
  return screen == Screen::Create || screen == Screen::CreateMulti || name == "Create" || name == "CreateMulti";
}

bool singleProfileShortcut(const DialogControl& c, const std::string& screen) {
  return c.isListBox() && screen == kLogin && c.entries.size() == 1;
}

bool usesNativeListKeys(const DialogControl& c, const std::string& screen) {
  return c.isListBox() && !c.disabled() && !singleProfileShortcut(c, screen);
}

bool isEditableField(const DialogControl& c) {
  return c.type == DialogControl::Type::Edit && !c.disabled();
}

std::optional<MenuLayout::Point> center(MenuLayout::Rect r) {
  return MenuLayout::rowCenter({r, 0, r.bottom - r.top, 1, 1}, 0);
}

std::optional<MenuLayout::Point> comboRowCenter(const DialogControl& c, int index) {
  const auto rows = MenuLayout::comboEntries(c.layoutRect(), c.rowHeight, (c.direction & 1) != 0);
  return MenuLayout::rowCenter({rows, c.firstShown, c.rowHeight, c.rowsShown,
                                static_cast<int>(c.entries.size())}, index);
}

// Work in logical pixels until posting to the same game window; the existing
// click path also handles BWAPI's scaled window mode.
bool clientPoint(HWND window, MenuLayout::Point p, POINT& at) {
  RECT client{};
  if (!window || !GetClientRect(window, &client) || client.right <= 0 || client.bottom <= 0) return false;
  at = {static_cast<LONG>(static_cast<int64_t>(p.x) * client.right / MenuLayout::kWidth),
        static_cast<LONG>(static_cast<int64_t>(p.y) * client.bottom / MenuLayout::kHeight)};
  return true;
}

bool dragCombo(HWND window, MenuLayout::Point p, bool release = false) {
  POINT at{};
  if (GetForegroundWindow() != window || p.x < 0 || p.x >= MenuLayout::kWidth || p.y < 0 ||
      p.y >= MenuLayout::kHeight || !clientPoint(window, p, at)) return false;
  return PostMessageW(window, release ? WM_LBUTTONUP : WM_MOUSEMOVE, release ? 0 : MK_LBUTTON,
                      MAKELPARAM(at.x, at.y)) != 0;
}

}  // namespace

// ---- what is on the screen

MenuReader::View MenuReader::look(const std::vector<GameDialog>& dialogs, bool inMatch, Screen screen) const {
  View v;
  for (const GameDialog& d : dialogs) {
    v.items.clear();
    bool button = false;
    for (const DialogControl& c : d.controls) {
      if (!c.visible()) continue;
      const bool named = !c.text.empty();
      if (!(c.isText() && named) && !(c.isButton() && named) && !(c.isOption() && named) && !c.hasEntries() &&
          c.type != DialogControl::Type::Edit)
        continue;
      button = button || c.isButton();
      v.items.push_back(c);
    }
    if (v.items.empty() || (inMatch && !button)) continue;
    v.address = d.address;
    v.name = d.name;
    v.rect = d.rect;
    v.screen = screen;
    break;
  }
  if (!v.address) {
    v.items.clear();
    return v;
  }
  if (v.name == kScore) joinScores(v);
  // Texts, then lists and options, then buttons, the way out last; each in
  // reading order, the campaigns in the order of the story.
  struct Place {
    int group, row, column;
  };
  auto place = [&v](const DialogControl& c) {
    Place p{2, static_cast<int>(c.rect.top) / 10, static_cast<int>(c.rect.left)};
    if (c.isText()) p.group = v.name == kMainMenu ? 4 : 0;
    else if (!c.isButton()) p.group = 1;
    else if (c.flags & kCancelButton) p.group = 3;
    if (v.name == kRaces)
      if (const int campaign = campaignOf(v.screen, c.index)) p = {1, 0, campaign};
    return p;
  };
  std::stable_sort(v.items.begin(), v.items.end(), [&](const DialogControl& a, const DialogControl& b) {
    const Place p = place(a), q = place(b);
    if (p.group != q.group) return p.group < q.group;
    return p.row != q.row ? p.row < q.row : p.column < q.column;
  });
  return v;
}

// The score screen's table: one line for each player, each number with its
// heading, instead of loose names and numbers.
void MenuReader::joinScores(View& v) const {
  std::vector<int> joined(std::begin(kScoreColumns), std::end(kScoreColumns));
  for (int row = 0; row < kScoreRows; ++row) {
    const int name = kScoreFirstRow + row * kScoreRowStep;
    const auto player = std::find_if(v.items.begin(), v.items.end(), [name](const DialogControl& c) { return c.index == name; });
    if (player == v.items.end()) continue;
    std::string scores;
    for (int column = 0; column < 4; ++column) {
      const DialogControl *heading = v.find(kScoreColumns[column]), *number = v.find(name + 1 + column);
      if (heading && number) scores += (scores.empty() ? "" : ", ") + heading->text + " " + number->text;
      joined.push_back(name + 1 + column);
    }
    player->text += ": " + scores + ".";
  }
  v.items.erase(std::remove_if(v.items.begin(), v.items.end(), [&joined](const DialogControl& c) {
                  return std::find(joined.begin(), joined.end(), c.index) != joined.end();
                }), v.items.end());
}

// Text that isn't read out by itself: a briefing's subtitles, which are
// spoken by StarCraft's actors, the version number, and what appears next to
// a campaign when the mouse is on it.
bool MenuReader::quiet(const View& v, const DialogControl& c) {
  return (isBriefing(v.screen) && c.index == -10) || v.name == kMainMenu || v.name == kRaces;
}

void MenuReader::frame(bool inMatch, uint64_t settleMs) {
  std::vector<GameDialog> dialogs;
  const bool atMenus = !inMatch && ctx_.starcraft.mode() == GameMode::Menus;
  const Screen screen = atMenus ? ctx_.starcraft.screen() : Screen::Unknown;
  if (atMenus || inMatch) {
    dialogs = ctx_.starcraft.dialogs([inMatch](const GameDialog& d) {
      if (!d.visible() || d.name == "TitleDlg") return false;
      return !inMatch || (!startsWith(d.name, "Stat") && d.name != "Minimap" && d.name != "TextBox");
    });
  }
  View v = look(dialogs, inMatch, screen);
  v.screen = screen;
  frontCurrent_ = v.same(shown_);
  syncLobbyHistory(v);
  if (combo_ && advanceCombo(v)) return;
  if (frontCurrent_) refreshFocusedCombo(v);
  if (frontCurrent_ || click_.window) syncEditFocus(v);  // don't wait for speech to settle
  const uint64_t now = ctx_.nowMs;
  bool changed = !v.same(pending_) || v.items.size() != pending_.items.size();
  for (size_t i = 0; !changed && i < v.items.size(); ++i) {
    const DialogControl &a = v.items[i], &b = pending_.items[i];
    // Moving: StarCraft slides its menus in.
    changed = a.address != b.address || a.text != b.text || a.checked != b.checked || a.selected != b.selected ||
              a.current != b.current || a.comboOpen() != b.comboOpen() ||
              a.disabled() != b.disabled() || a.entries != b.entries || !equal(a.rect, b.rect);
  }
  if (changed) {
    if (!v.same(pending_) || now - changedMs_ >= settleMs) movingSinceMs_ = now;
    changedMs_ = now;
  }
  pending_ = v;
  // Something may never stand still; that is no reason to say nothing. The
  // score screen counts its numbers up for a few seconds.
  const uint64_t patience = settleMs + (v.name == kScore ? 8000 : 1500);
  if (now - changedMs_ < settleMs && now - movingSinceMs_ < patience) return;
  if (v.items.empty()) {
    if (!shown_.items.empty()) {
      shown_ = View();
      focusChanged();
    }
    return;
  }
  if (travel(v)) {
    shown_ = View();
    return;
  }
  if (v.same(shown_)) update(std::move(v));
  else show(std::move(v));
  frontCurrent_ = true;
  syncEditFocus(shown_);
}

void MenuReader::menuFrame(bool automatic) {
  // Keep up with the player's keys and StarCraft's lists, but don't read its
  // memory on every one of its frames.
  if ((click_.window && (!combo_ || click_.step != 3) && ctx_.nowMs >= click_.atMs) ||
      ctx_.nowMs - lastLookMs_ >= 30) {
    lastLookMs_ = ctx_.nowMs;
    frame(false, automatic ? 1500 : 150);
  }
  work();
  ctx_.keys.setStarCraftKeys(wantedKeys());
}

void MenuReader::gameFrame() {
  if ((click_.window && (!combo_ || click_.step != 3) && ctx_.nowMs >= click_.atMs) ||
      ctx_.nowMs - lastLookMs_ >= (combo_ ? 30u : 100u)) {
    lastLookMs_ = ctx_.nowMs;
    frame(true, 250);
  }
  work();
  ctx_.keys.setStarCraftKeys(wantedKeys());
}

void MenuReader::rest() {
  shown_ = View();
  pending_ = View();
  abortClick();
  combo_.reset();
  comboRelease_.reset();
  popupOpen_ = false;
  frontCurrent_ = false;
  syncLobbyHistory(shown_);
  focusChanged();
  acted_ = false;
  ctx_.keys.setStarCraftKeys(StarCraftKeys::None);
}

StarCraftKeys MenuReader::wantedKeys() const {
  if (shown_.items.empty()) return StarCraftKeys::None;
  if (combo_) {
    if (combo_->transition.closing()) return StarCraftKeys::ComboClosing;
    return popupOpen_ ? StarCraftKeys::ComboOpen : StarCraftKeys::Combo;
  }
  if (!frontCurrent_) return StarCraftKeys::None;
  const DialogControl& c = shown_.items[item_];
  if (c.isCombo()) return StarCraftKeys::Combo;
  const bool lobby = historyAvailable_ && historyDialog_ == shown_.address;
  if (lobby && c.address == historyList_) return StarCraftKeys::LobbyHistory;
  // Classic already handles navigation in its listboxes without a focus click.
  if (usesNativeListKeys(c, shown_.name)) return StarCraftKeys::Typing;
  if (isEditableField(c)) {
    if (!editActive_) return StarCraftKeys::FocusPending;
    return lobby && c.index == kLobbyEdit ? StarCraftKeys::LobbyEdit : StarCraftKeys::Typing;
  }
  return StarCraftKeys::Buttons;
}

// ---- native focus and combo transactions

void MenuReader::syncLobbyHistory(const View& live) {
  const auto* list = live.screen == Screen::Lobby && live.name == kLobby ? live.find(kLobbyHistory) : nullptr;
  if (!list || !list->isListBox()) list = nullptr;
  historyAvailable_ = list != nullptr;
  // A modal over the same lobby may hide the list, but it hasn't left the room.
  if (!list && live.screen == Screen::Lobby) return;
  const uint32_t dialog = list ? live.address : 0, control = list ? list->address : 0;
  if (historyDialog_ != dialog || historyList_ != control) {
    history_ = {};
    historyDialog_ = dialog;
    historyList_ = control;
    ctx_.keys.invalidateKeyRepeats();
    ctx_.keys.invalidateLobbyHistory();
  }
  if (list && list->entriesReadable) history_.update(list->entries);
}

void MenuReader::focusChanged() {
  if (click_.window && !combo_) abortClick();
  editActive_ = false;
  focusAttempt_.reset();
  ctx_.keys.invalidateKeyRepeats();
}

void MenuReader::syncEditFocus(const View& live) {
  editActive_ = false;
  if (shown_.items.empty()) return;
  const auto& c = shown_.items[item_];
  const auto* current = live.same(shown_) ? live.at(c.address) : nullptr;
  if (!current || !isEditableField(*current) ||
      ctx_.keys.passthrough() || !ctx_.keys.isGameFocused()) {
    if (click_.window) abortClick();
    focusAttempt_.reset();  // also when the click was released but not yet confirmed
    return;
  }
  if (current->editActive()) {
    editActive_ = true;
    if (click_.window && click_.step != 3) abortClick();
    focusAttempt_.reset();
    return;
  }
  const auto point = center(current->layoutRect());
  // Discard any queued click whose target has moved.
  if (click_.window && (!point || point->x != click_.x || point->y != click_.y)) abortClick();
  if (focusAttempt_.timedOut(ctx_.nowMs)) {
    abortClick();
    ctx_.audio.error();
    ctx_.say("SCREEN_FOCUS_UNAVAILABLE");
  }
  if (!focusAttempt_.canStart() || click_.step) return;
  const HWND window = GetForegroundWindow();
  const bool posted = point && window && click(point->x, point->y, window);
  focusAttempt_.begin(ctx_.nowMs, posted);
  if (!posted) {
    ctx_.audio.error();
    ctx_.say("SCREEN_FOCUS_UNAVAILABLE");
  }
}

void MenuReader::refreshFocusedCombo(const View& live) {
  if (shown_.items.empty()) return;
  auto& shown = shown_.items[item_];
  if (!shown.isCombo()) return;
  const auto* current = live.at(shown.address);
  if (!current || !current->isCombo()) return;
  // Keep the last announced value while the mouse highlight is transient.
  // Refresh the real bounds/open state even if the rest of the lobby is busy.
  if (current->comboOpen() || current->current < 0) {
    shown.flags = current->flags;
    return;
  }
  const bool changed = entryValue(shown) != entryValue(*current);
  shown = *current;
  if (changed && ctx_.keys.isGameFocused() && !ctx_.keys.passthrough())
    ctx_.sayText(entryValue(shown));
}

void MenuReader::changeCombo(uint16_t key) {
  if (combo_ || click_.step || !ctx_.keys.isGameFocused()) return;
  const auto& c = shown_.items[item_];
  if (c.disabled() || c.comboOpen() || c.entries.size() <= 1 || c.current < 0) {
    ctx_.audio.error();
    ctx_.say("SCREEN_UNAVAILABLE");
    return;
  }
  const int count = static_cast<int>(c.entries.size());
  int target = 0;
  if (key == vkey::End) target = count - 1;
  else if (key != vkey::Home) {
    const bool next = key == vkey::Down || key == vkey::Right;
    target = (c.current + (next ? 1 : count - 1)) % count;
  }
  if (target == c.current) {
    ctx_.sayText(entryValue(c));
    return;
  }
  const auto point = center(c.layoutRect());
  const HWND window = GetForegroundWindow();
  if (!point || !window || !click(point->x, point->y, window)) {
    ctx_.audio.error();
    ctx_.say("SCREEN_COMBO_FAILED");
    return;
  }
  combo_ = ComboChange{shown_.address, c.address, window, MenuCombo(target, c.current, ctx_.nowMs)};
}

void MenuReader::cancelCombo(int tab) {
  if (!combo_) return;
  if (tab) combo_->tabs.push_back(tab);
  if (combo_->transition.closing()) return;  // Tab is deferred; the value is already committed to the game queue
  comboRelease_.reset();
  combo_->transition.cancel();
  if (click_.step == 0 || click_.step == 3) return;  // await close, or restore highlight before release
  abortClick();
  combo_.reset();  // no down was sent
  popupOpen_ = false;
  if (tab) move(tab, true);
}

void MenuReader::finishCombo(MenuCombo::Action result, View& front) {
  const auto op = std::move(*combo_);
  combo_.reset();
  comboRelease_.reset();
  popupOpen_ = false;
  abortClick();
  const auto it = std::find_if(front.items.begin(), front.items.end(), [&op](const DialogControl& c) {
    return c.address == op.control && c.isCombo();
  });
  if (front.same(shown_) && it != front.items.end()) {
    if (result != MenuCombo::Action::Done) refreshFocusedCombo(front);
    item_ = static_cast<size_t>(it - front.items.begin());
    pending_ = front;
    shown_ = std::move(front);
    frontCurrent_ = true;
    front = {};
    if (result == MenuCombo::Action::Done) {
      ctx_.audio.menuMove();
      ctx_.sayText(entryValue(shown_.items[item_]));
    }
    if (!op.tabs.empty() && !ctx_.keys.passthrough() && ctx_.keys.isGameFocused())
      applyMove(MenuLayout::moveCursor(shown_.items.size(), item_, op.tabs, [this](size_t i) {
        return usable(shown_.items[i]);
      }), result != MenuCombo::Action::Done);
  }
  if (result == MenuCombo::Action::Failed) {
    if (ctx_.log) ctx_.log("Native combo change failed in " + shown_.name + ": waiting for popup or selection");
    if (ctx_.keys.isGameFocused()) {
      ctx_.audio.error();
      ctx_.say("SCREEN_COMBO_FAILED", {}, op.tabs.empty());
    }
  }
}

bool MenuReader::advanceCombo(View& front) {
  using Action = MenuCombo::Action;
  auto& op = *combo_;
  const auto* c = front.address == op.dialog && front.same(shown_) ? front.at(op.control) : nullptr;
  const auto* original = shown_.at(op.control);
  if (!ctx_.keys.isGameFocused() || GetForegroundWindow() != op.window || ctx_.keys.passthrough() ||
      !c || !c->isCombo() || c->disabled() || !original || c->entries != original->entries) {
    finishCombo(Action::Cancelled, front);
    return !front.address && frontCurrent_;
  }

  if (click_.step == 1 || click_.step == 2) {
    const auto point = center(c->layoutRect());
    if (!c->comboOpen() && c->current == original->current && point && point->x == click_.x && point->y == click_.y)
      return true;
    finishCombo(Action::Failed, front);
    return !front.address;
  }

  // CTRL_TOP belongs to the same control. A read of its transient highlight
  // (bSelectedIndex) is not proof of a committed choice (bCurrStr).
  popupOpen_ = c->comboOpen();
  const auto point = popupOpen_ ? comboRowCenter(*c, op.transition.destination()) : std::nullopt;
  const auto geometry = popupOpen_ ? std::optional<MenuCombo::Popup>{{c->firstShown, c->rowsShown,
      static_cast<int>(c->entries.size()), c->selected, point.has_value()}} : std::nullopt;
  const auto action = op.transition.observe(ctx_.nowMs, popupOpen_ ? std::nullopt : std::optional<int>(c->current),
                                             geometry);
  switch (action) {
    case Action::Wait: return true;
    case Action::Move:
      if (click_.step == 3 && point && dragCombo(op.window, *point)) return true;
      break;
    case Action::ScrollUp: case Action::ScrollDown: {
      // A held pointer past the first/last row scrolls the native list.
      const auto spot = MenuLayout::comboScrollPoint(c->layoutRect(), c->rowHeight, (c->direction & 1) != 0,
                                                     action == Action::ScrollUp);
      if (click_.step == 3 && spot && dragCombo(op.window, *spot)) return true;
      break;
    }
    case Action::Release:
      if (click_.step == 3 && point) {
        comboRelease_ = point;
        return true;
      }
      break;
    case Action::Done: case Action::Cancelled:
      finishCombo(action, front);
      return !front.address;  // the restored parent has already been read
    case Action::Failed: break;
  }
  finishCombo(Action::Failed, front);
  return !front.address;
}

void MenuReader::flushComboRelease() {
  if (!combo_ || !comboRelease_) return;
  const auto point = *comboRelease_;
  comboRelease_.reset();
  if (click_.step != 3 || !ctx_.keys.commitComboRelease([&] {
        return ctx_.keys.isGameFocused() && dragCombo(combo_->window, point, true);
      })) return;
  click_ = {};
  combo_->transition.released();
}

// ---- saying it

std::string MenuReader::label(const View& v, const DialogControl& c) const {
  if (v.name == kRaces)
    if (const int campaign = campaignOf(v.screen, c.index)) return ctx_.t("CAMPAIGN_" + std::to_string(campaign));
  if (c.isCombo()) {
    std::vector<MenuLayout::StaticLabel> labels;
    if (c.text.empty())
      for (const auto& item : v.items)
        if (item.isText()) labels.push_back({item.layoutRect(), item.text});
    const auto kind = createScreen(v.screen, v.name) ? MenuLayout::DialogKind::CreateGame
                                                    : MenuLayout::DialogKind::Other;
    const auto field = MenuLayout::labelFor(kind, c.index, c.layoutRect(), labels);
    if (field) {
      if (field->key.empty()) return flow(field->text);
      if (field->player) return ctx_.t(std::string(field->key), {arg(field->player)});
      return ctx_.t(std::string(field->key));
    }
  }
  return flow(c.text);
}

std::string MenuReader::entryValue(const DialogControl& c) const {
  if (c.entries.empty()) return ctx_.t("SCREEN_LIST_EMPTY");
    const int selected = c.isCombo() ? c.current : c.selected;
    if (selected < 0 || static_cast<size_t>(selected) >= c.entries.size()) return ctx_.t("SCREEN_LIST_NONE");
    return flow(c.entries[static_cast<size_t>(selected)]) + ", " +
      ctx_.t("MENU_POSITION", {arg(selected + 1), arg(c.entries.size())});
}

std::string MenuReader::historyValue() const {
  const auto at = history_.position();
  if (!at) return ctx_.t("SCREEN_LIST_EMPTY");
  return flow(history_.row(*at)) + ", " + ctx_.t("MENU_POSITION", {arg(*at + 1), arg(history_.size())});
}

std::string MenuReader::describe(size_t item) const {
  const DialogControl& c = shown_.items[item];
  std::string s;
  if (c.isCombo()) {
    const auto name = label(shown_, c);
    s = ctx_.t("SCREEN_COMBO") + (name.empty() ? "" : ", " + name) + ", " + entryValue(c);
    if (c.disabled() || c.entries.size() <= 1) s += ", " + ctx_.t("SCREEN_UNAVAILABLE");
    return s;
  }
  if (c.isListBox()) {
    if (historyAvailable_ && historyDialog_ == shown_.address && c.address == historyList_)
      return ctx_.t("SCREEN_LOBBY_HISTORY") + ", " + historyValue();
    return ctx_.t("SCREEN_LIST") + ", " + entryValue(c);
  }
  if (c.type == DialogControl::Type::Edit)
    return ctx_.t("SCREEN_EDIT", {c.text.empty() ? ctx_.t("SCREEN_EDIT_EMPTY") : c.text});
  s = label(shown_, c);
  if (c.isOption()) s += ", " + ctx_.t(c.checked ? "SCREEN_CHECKED" : "SCREEN_NOT_CHECKED");
  if (c.disabled() && !c.isText()) s += ", " + ctx_.t("SCREEN_UNAVAILABLE");
  if (!s.empty() && s.back() == '.') s.pop_back();
  if (shown_.items.size() > 1)
    s += ", " + ctx_.t("MENU_POSITION", {arg(item + 1), arg(shown_.items.size())});
  return s;
}

std::string MenuReader::texts(const View& v) const {
  std::string all;
  for (const DialogControl& c : v.items)
    if (c.isText() && !quiet(v, c)) all += c.text + "\n";
  return flow(all);
}

bool MenuReader::onlyText() const {
  return std::none_of(shown_.items.begin(), shown_.items.end(), usable);
}

size_t MenuReader::firstItem(const View& v) const {
  const auto& items = v.items;
  auto first = [&items](auto&& ok) {
    return static_cast<size_t>(std::find_if(items.begin(), items.end(), ok) - items.begin());
  };
  size_t i = first([&v](const DialogControl& c) {
    return isEditableField(c) || usesNativeListKeys(c, v.name);
  });
  if (createScreen(v.screen, v.name)) {
    const auto map = first([](const DialogControl& c) { return c.isListBox() && !c.disabled(); });
    if (map != items.size()) return map;
  }
  if (i == items.size() && v.name != kRaces)
    i = first([](const DialogControl& c) { return c.isButton() && (c.flags & kDefaultButton) && !c.disabled(); });
  if (i == items.size()) i = first([](const DialogControl& c) { return c.isButton() && !c.disabled(); });
  if (i == items.size()) i = first(usable);
  return i == items.size() ? 0 : i;
}

void MenuReader::speakScreen(bool interrupt) {
  std::string key = "screen." + shown_.name;
  if (shown_.screen == Screen::ExpansionCampaign && shown_.name == kRaces) key += ".expansion";
  std::string head = ctx_.tr.trOr(key, "");
  const std::string body = texts(shown_);
  if (!head.empty() && !body.empty()) head += ". ";
  head += body;
  if (!head.empty()) {
    ctx_.sayText(head, interrupt);
    interrupt = false;
  }
  if (onlyText()) {
    if (!explained_ || acted_) ctx_.announce("SCREEN_ENTER_GOES_ON");
  } else {
    speakItem(interrupt);
  }
}

void MenuReader::speakItem(bool interrupt) {
  ctx_.sayText(describe(item_), interrupt);
}

void MenuReader::show(View v) {
  // A screen the player asked for replaces what is being said; one that
  // comes by itself (the briefing after the story) waits its turn.
  const bool interrupt = acted_;
  shown_ = std::move(v);
  item_ = firstItem(shown_);
  focusChanged();
  campaignPressMs_ = 0;
  speakScreen(interrupt);
  if (!explained_ && !onlyText()) {
    explained_ = true;
    ctx_.announce("SCREEN_KEYS");
  }
  acted_ = false;
}

void MenuReader::update(View v) {
  const View old = std::move(shown_);
  const uint32_t focus = old.items[item_].address;
  shown_ = std::move(v);

  if (campaignPressMs_ && ctx_.nowMs - campaignPressMs_ > 5000) {
    campaignPressMs_ = 0;
    ctx_.audio.error();
    ctx_.say("CAMPAIGN_NOT_STARTED");
  }

  // New text, such as the objectives while a briefing goes on. It is said
  // after what changed under the player's fingers.
  std::string news;
  for (const DialogControl& c : shown_.items) {
    if (!c.isText() || quiet(shown_, c)) continue;
    const DialogControl* before = old.at(c.address);
    if (!before || before->text != c.text) news += c.text + "\n";
  }
  const auto sayNews = [&] {
    if (!news.empty()) ctx_.sayText(flow(news), false);
  };

  size_t at = 0;
  while (at < shown_.items.size() && shown_.items[at].address != focus) ++at;
  if (at == shown_.items.size()) {
    item_ = firstItem(shown_);
    focusChanged();
    if (!onlyText()) speakItem(false);
    sayNews();
    return;
  }
  item_ = at;
  const DialogControl& before = *old.at(focus);
  // refreshFocusedCombo already handled the committed value. Don't overwrite
  // it with the transient value of an open or temporarily unreadable popup.
  if (before.isCombo() && shown_.items[item_].isCombo() &&
      (shown_.items[item_].comboOpen() || shown_.items[item_].current < 0))
    shown_.items[item_] = before;
  const DialogControl& c = shown_.items[item_];
  if (c.isOption() && c.checked != before.checked) {
    ctx_.say(c.checked ? "SCREEN_CHECKED" : "SCREEN_NOT_CHECKED");
  } else if (c.isListBox() && c.address != historyList_ && c.selected != before.selected && c.selected >= 0) {
    ctx_.sayText(entryValue(c));
  } else if (c.type == DialogControl::Type::Edit && c.text != before.text) {
    if (c.text.size() > before.text.size() && startsWith(c.text, before.text))
      ctx_.sayText(c.text.substr(before.text.size()));
    else
      ctx_.sayText(c.text.empty() ? ctx_.t("SCREEN_EDIT_EMPTY") : c.text);
  }
  sayNews();
}

// ---- keys

void MenuReader::key(const KeyEvent& k) {
  const bool historyKey = k.kind == KeyEvent::Kind::LobbyHistory;
  if ((!historyKey && k.kind != KeyEvent::Kind::Key) || k.alt || k.ctrl || shown_.items.empty() ||
      (!frontCurrent_ && !combo_) || !ctx_.keys.isGameFocused() || ctx_.keys.passthrough() ||
      (k.shift && k.vk != vkey::Tab)) return;
  acted_ = true;
  const auto mode = wantedKeys();
  if (historyKey) {
    if (!ctx_.keys.currentLobbyHistory(k) || ctx_.starcraft.mode() != GameMode::Menus ||
        ctx_.starcraft.screen() != Screen::Lobby) return;
    if (mode == StarCraftKeys::LobbyHistory && (k.vk == vkey::Up || k.vk == vkey::Down)) {
      history_.move(k.vk == vkey::Up);
    } else if (mode == StarCraftKeys::LobbyEdit && (k.vk == vkey::PageUp || k.vk == vkey::PageDown)) {
      history_.move(k.vk == vkey::PageUp);
    } else return;
    ctx_.sayText(historyValue());
    return;
  }
  switch (k.vk) {
    case vkey::F1:
      ctx_.say(mode == StarCraftKeys::Combo || mode == StarCraftKeys::ComboOpen ||
               mode == StarCraftKeys::ComboClosing ? "SCREEN_HELP_COMBO"
               : mode == StarCraftKeys::LobbyHistory ? "SCREEN_HELP_LOBBY_HISTORY"
               : mode == StarCraftKeys::LobbyEdit ? "SCREEN_HELP_LOBBY_EDIT"
               : mode == StarCraftKeys::Typing ? "SCREEN_HELP_TYPING"
               : mode == StarCraftKeys::FocusPending ? "SCREEN_HELP_FOCUS_PENDING" : "SCREEN_HELP");
      return;
    case vkey::F2:
      speakScreen(true);
      return;
    case vkey::Tab:
      if (combo_) cancelCombo(k.shift ? -1 : 1);
      else move(k.shift ? -1 : 1, true);
      return;
    case vkey::Escape:
      if (combo_ && popupOpen_) cancelCombo(0);
      return;
  }
  if (mode == StarCraftKeys::Typing || mode == StarCraftKeys::FocusPending ||
      mode == StarCraftKeys::LobbyHistory || mode == StarCraftKeys::LobbyEdit) return;
  if (mode == StarCraftKeys::Combo || mode == StarCraftKeys::ComboOpen || mode == StarCraftKeys::ComboClosing) {
    switch (k.vk) {
      case vkey::Up: case vkey::Down: case vkey::Left: case vkey::Right: case vkey::Home: case vkey::End:
        changeCombo(k.vk);
        return;
      case vkey::Return: case vkey::Space:
        if (!k.repeat && !combo_) activate();
        return;
      default: return;
    }
  }
  switch (k.vk) {
    case vkey::Down: move(1, false); return;
    case vkey::Up: move(-1, false); return;
    case vkey::Home: case vkey::End:
      item_ = k.vk == vkey::Home ? 0 : shown_.items.size() - 1;
      focusChanged();
      ctx_.keys.setStarCraftKeys(wantedKeys());
      ctx_.audio.menuMove();
      speakItem();
      return;
    case vkey::Return: case vkey::Space:
      if (!k.repeat) activate();
      return;
    default: return;
  }
}

void MenuReader::move(int dir, bool usableOnly) {
  const int directions[] = {dir};
  applyMove(MenuLayout::moveCursor(shown_.items.size(), item_, directions, [this, usableOnly](size_t i) {
    return !usableOnly || usable(shown_.items[i]);
  }), true);
}

void MenuReader::applyMove(MenuLayout::CursorMove next, bool interrupt) {
  const size_t before = item_;
  item_ = next.index;
  if (item_ != before) focusChanged();
  ctx_.keys.setStarCraftKeys(wantedKeys());
  if (next.wrapped) ctx_.audio.menuWrap();
  else ctx_.audio.menuMove();
  speakItem(interrupt);
}

void MenuReader::activate() {
  if (onlyText()) {  // the story: a click turns the page
    click(static_cast<int>(shown_.rect.left + shown_.rect.right) / 2,
          static_cast<int>(shown_.rect.top + shown_.rect.bottom) / 2);
    return;
  }
  const DialogControl& c = shown_.items[item_];
  if (c.isText()) {
    speakItem();
    return;
  }
  if (c.disabled()) {
    ctx_.audio.error();
    ctx_.say("SCREEN_UNAVAILABLE");
    return;
  }
  if (c.isCombo()) {
    if (c.entries.size() <= 1) {
      ctx_.audio.error();
      ctx_.say("SCREEN_UNAVAILABLE");
    } else {
      ctx_.sayText(entryValue(c));
    }
    return;
  }
  if (singleProfileShortcut(c, shown_.name)) {
    // Skip the single-profile selector without changing other list behavior.
    const auto* ok = shown_.find(kLoginOk);
    if (ok && ok->isButton() && !ok->disabled()) press(*ok);
    else ctx_.audio.error();
    return;
  }
  press(c);
}

void MenuReader::press(const DialogControl& c) {
  ctx_.audio.select();
  if (shown_.name == kRaces && campaignOf(shown_.screen, c.index)) campaignPressMs_ = ctx_.nowMs;
  click(static_cast<int>(c.hot.left + c.hot.right) / 2, static_cast<int>(c.hot.top + c.hot.bottom) / 2);
}

bool MenuReader::click(int x, int y, HWND window) {
  if (click_.step || (window && GetForegroundWindow() != window)) return false;
  click_ = {x, y, 1, 0, window, 0};
  return true;
}

void MenuReader::abortClick() {
  // Pair a posted down with an up even if the operation was interrupted.
  // Don't aim the release at any control; on the normal combo cancellation
  // path we instead restore the original native highlight before releasing.
  if (click_.window && click_.step == 3) PostMessageW(click_.window, WM_LBUTTONUP, 0, MAKELPARAM(-1, -1));
  click_ = {};
}

void MenuReader::work() {
  if (!click_.step || ctx_.nowMs < click_.atMs) return;
  if (combo_ && click_.step == 3) return;  // hold until the native highlight is verified
  const HWND window = click_.window ? click_.window : findStarCraftWindow();
  if (click_.window && (GetForegroundWindow() != window || ctx_.keys.passthrough())) {
    abortClick();
    return;
  }
  POINT point{};
  if (!clientPoint(window, {click_.x, click_.y}, point)) {
    abortClick();
    return;
  }
  const LPARAM at = MAKELPARAM(point.x, point.y);
  bool posted = false;
  switch (click_.step) {
    case 1: posted = PostMessageW(window, WM_MOUSEMOVE, 0, at) != 0; break;
    case 2:
      posted = PostMessageW(window, WM_LBUTTONDOWN, MK_LBUTTON, at) != 0;
      click_.downAt = at;
      break;
    default:
      if (at == click_.downAt && PostMessageW(window, WM_LBUTTONUP, 0, at)) click_ = {};
      else abortClick();
      return;
  }
  if (!posted) {
    abortClick();
    return;
  }
  ++click_.step;
  click_.atMs = ctx_.nowMs + kClickStepMs;
}

// ---- straight to a campaign

void MenuReader::startCampaign(int number) {
  campaign_ = number >= 1 && number <= kCampaigns ? number : 0;
  travelStep_ = 0;
  travelPressMs_ = 0;
}

// Returns true if the screen is only passed through and needn't be read.
bool MenuReader::travel(const View& v) {
  if (!campaign_) return false;
  const bool original = campaign_ <= 3;
  int step = 0, button = 0;
  if (v.name == kMainMenu) {
    step = 1;
    button = kMainSinglePlayer;
  } else if (v.name == kGameType && v.find(kTypeOriginal) && v.find(kTypeExpansion)) {
    step = 2;
    button = original ? kTypeOriginal : kTypeExpansion;
  } else if (v.name == kLogin) {
    // With one player name there is nothing to choose.
    step = 3;
    const auto list = std::find_if(v.items.begin(), v.items.end(), [](const DialogControl& c) { return c.isListBox(); });
    if (list != v.items.end() && list->entries.size() == 1) button = kLoginOk;
  } else if (v.name == kRaces) {
    step = 4;
    if ((v.screen == Screen::ExpansionCampaign) != original) button = campaignButton(campaign_);
  } else {
    return false;  // a question for the player; go on afterwards
  }
  if (step < travelStep_) {  // the player went back: they want something else
    campaign_ = 0;
    return false;
  }
  if (step > travelStep_) travelPressMs_ = 0;
  travelStep_ = step;
  const DialogControl* c = button ? v.find(button) : nullptr;
  if (!c) {
    if (step != 3) campaign_ = 0;  // not the screen it should be
    return false;
  }
  if (click_.step) return true;
  if (travelPressMs_ == 0) {
    travelPressMs_ = ctx_.nowMs;
  } else if (ctx_.nowMs - travelPressMs_ < 4000) {
    return true;  // give it time
  } else {
    campaign_ = 0;  // it won't go further: let the player see where they are
    return false;
  }
  click(static_cast<int>(c->hot.left + c->hot.right) / 2, static_cast<int>(c->hot.top + c->hot.bottom) / 2);
  return true;
}

} // namespace bc
