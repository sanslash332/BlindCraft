// BlindCraft - one-shot quick-command shortcut layers for Sound RTS controls.
// SPDX-License-Identifier: MIT
//
// Lets experienced players trigger a themed sublayer (Actions, Train/Upgrades,
// Build, Advanced Build) and press a single key to either execute an immediate
// order right away or arm a targeted/building order without cycling through
// the full `A` order list.
//
// Key design properties:
//   - Zero hardcoded keys: all triggers and layer shortcuts come from KeyMap
//     (cascading built-in defaults -> keymaps/en.keys -> keymaps/<lang>.keys
//     -> the player's keys/<lang>.ini), shared with the Key bindings menu.
//   - Strict one-shot ("hit or miss"): any fresh key press closes the active
//     sublayer immediately so the player can never get trapped in a modal state.
//   - Immediate orders (train, upgrade, research, stop, hold, siege, etc.) run
//     at once AND focus `orderKey_` so pressing Enter next queues another one.
#include <algorithm>
#include <string>
#include <vector>

#include "../core/KeyCombo.h"
#include "../core/Text.h"
#include "../platform/Win.h"
#include "Session.h"

using namespace BWAPI;

namespace bc {

namespace {

// Maps a QuickLayer enum to its short spoken name translation key.
const char* layerLangKey(QuickLayer layer) {
  switch (layer) {
    case QuickLayer::Actions: return "QUICK_LAYER_ACTIONS";
    case QuickLayer::Produce: return "QUICK_LAYER_PRODUCE";
    case QuickLayer::Build: return "QUICK_LAYER_BUILD";
    case QuickLayer::BuildAdvanced: return "QUICK_LAYER_BUILD_ADV";
    case QuickLayer::None: break;
  }
  return "";
}

// Converts a runtime KeyEvent into a portable KeyCombo for KeyMap lookups.
KeyCombo comboFromEvent(const KeyEvent& k) {
  KeyCombo c;
  c.vk = k.vk;
  c.ctrl = k.ctrl;
  c.shift = k.shift;
  c.alt = k.alt;
  return c;
}

// Returns the short order title before the first ", " separator (strips cost/notes).
std::string shortOrderLabel(const std::string& label) { return label.substr(0, label.find(", ")); }

}  // namespace

// Activates one of the four quick-command sublayers (Actions, Produce, Build,
// or Advanced Build) after Session::rtsKey() has resolved its [quick.triggers]
// ActionId and verified replay eligibility. Checks that the currently
// commanded units have at least one bound order in `layer` so the player is
// never placed into an empty sublayer.
void Session::enterQuickLayer(QuickLayer layer) {
  if (layer == QuickLayer::None) return;

  auto orders = currentOrders();
  if (orders.empty()) {
    ctx_.audio.error();
    ctx_.say(selection_.empty() ? "NO_UNITS_SELECTED" : "NO_ORDERS");
    return;
  }

  const char* ctxName = quickLayerContext(layer);
  const bool hasAny = std::any_of(orders.begin(), orders.end(), [&](const MenuItem& item) {
    return item.layer == layer && !item.orderId.empty() &&
           keys_.keyFor(ctxName, item.orderId).has_value();
  });
  if (!hasAny) {
    ctx_.audio.error();
    ctx_.say("QUICK_NO_ORDERS", {ctx_.t(layerLangKey(layer))});
    return;
  }

  setQuickLayer(layer);
  ctx_.audio.modeChange();
  ctx_.say(layerLangKey(layer));
}

void Session::setQuickLayer(QuickLayer layer) {
  if (quickLayer_ == layer) return;
  quickLayer_ = layer;
  syncHookAltKeys();
}

bool Session::handleQuickKey(const KeyEvent& k) {
  if (quickLayer_ == QuickLayer::None) return false;
  // Ignore key-repeat events (e.g. holding the Alt+<key> trigger slightly too
  // long) so auto-repeat never cancels the layer before the player presses a key.
  if (k.repeat) return true;

  // Always close the layer on the next key press ("hit or miss") so the player
  // can never be trapped inside a quick-command mode.
  const QuickLayer active = quickLayer_;
  setQuickLayer(QuickLayer::None);

  if (k.vk == vkey::Escape) {
    ctx_.audio.deselect();
    ctx_.say("QUICK_CANCELLED");
    return true;
  }

  if (k.vk == vkey::F1 && !k.ctrl && !k.alt && !k.shift) {
    speakQuickLayerHelp(active);
    return true;
  }

  const char* ctxName = quickLayerContext(active);
  std::vector<std::string> wanted = keys_.actionsFor(ctxName, comboFromEvent(k));
  // Allow Shift+<letter> to match a plain <letter> shortcut and queue it.
  if (wanted.empty() && k.shift && !k.ctrl && !k.alt) {
    KeyCombo plain;
    plain.vk = k.vk;
    wanted = keys_.actionsFor(ctxName, plain);
  }

  const auto orders = wanted.empty() ? std::vector<MenuItem>{} : currentOrders();
  std::vector<std::string> available;
  for (const auto& item : orders) available.push_back(item.layer == active ? toLower(item.orderId) : "");
  const auto result = matchQuickOrder(wanted, available);
  if (result.index == orders.size()) {
    ctx_.audio.error();
    ctx_.say(result.ambiguous ? "QUICK_AMBIGUOUS" : "QUICK_NO_MATCH");
    return true;
  }
  const MenuItem* match = &orders[result.index];

  if (match->immediate) {
    // Focus the order in `A` and lastRunOrder_ so pressing Enter immediately
    // afterwards queues/repeats the same immediate command.
    setOrderFocus(*match);
    queueNext_ = k.shift;
    match->run();
    queueNext_ = false;
  } else {
    // Targeted/building orders are armed (orderKey_ updated inside
    // announceSelectedOrder) without clobbering lastRunOrder_ until executed.
    follow_ = false;
    announceSelectedOrder(*match);
  }
  return true;
}

void Session::speakQuickLayerHelp(QuickLayer layer) {
  const char* ctxName = quickLayerContext(layer);
  auto orders = currentOrders();
  std::string list;
  for (const MenuItem& item : orders) {
    if (item.layer != layer || item.orderId.empty()) continue;
    for (const auto& key : keys_.keysFor(ctxName, item.orderId)) {
      const std::string keyText = key.name();
      if (keyText.empty()) continue;
      if (!list.empty()) list += ", ";
      list += keyText + " " + shortOrderLabel(item.label);
    }
  }
  if (list.empty()) {
    ctx_.say("QUICK_NO_ORDERS", {ctx_.t(layerLangKey(layer))});
    return;
  }
  ctx_.say("QUICK_HELP", {ctx_.t(layerLangKey(layer)), list});
}

}  // namespace bc
