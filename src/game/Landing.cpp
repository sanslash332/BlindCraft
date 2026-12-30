// SPDX-License-Identifier: MIT
//
// Terran buildings that lift off, land and take add-ons. StarCraft wants an
// exact spot for a landing, so "land at the middle of square W6" fails
// whenever anything is there; here BlindCraft tries every spot on the
// square instead. An add-on goes on the building's right; with no room
// there (a cliff, the map's edge, another building), StarCraft just says
// "can't build there". Then BlindCraft says what's in the way, lifts the
// building, lands it nearby where there's room and builds the add-on, as
// StarCraft itself does when a sighted player places one elsewhere.
#include <algorithm>
#include <climits>

#include "Session.h"

using namespace BWAPI;

namespace bc {

namespace {

constexpr uint64_t kAddonGiveUpMs = 45000;

// Where a 4-wide Terran building's add-on goes: right of it, one tile down.
TilePosition addonTile(TilePosition p, UnitType type) { return TilePosition(p.x + type.tileWidth(), p.y + 1); }

// Is `a` an add-on of yours that no building has?
bool unattached(Unit a) {
  if (!a->getType().isAddon() || a->getPlayer() != Broodwar->self()) return false;
  for (Unit b : Broodwar->self()->getUnits())
    if (b->getAddon() == a) return false;
  return true;
}

}  // namespace

bool Session::addonRoom(TilePosition p, UnitType type) const {
  if (!type.canBuildAddon()) return true;
  // Machine Shop stands for any add-on: they are all 2 by 2. Units that can
  // move are pushed aside by an add-on, so only ground and buildings count.
  return Broodwar->canBuildHere(addonTile(p, type), UnitTypes::Terran_Machine_Shop, nullptr, true);
}

TilePosition Session::landingSpot(Unit b, const std::set<TilePosition>& taken, std::string* why, bool* withAddonRoom) {
  const UnitType type = b->getType();
  if (withAddonRoom) *withAddonRoom = false;
  // Where to look: the whole square, or 8 tiles round the cursor.
  int x0, y0, x1, y1;
  TilePosition middle;
  if (rts_ && !zoom_) {
    const int s = squareSize();
    x0 = squareX_ * s;
    y0 = squareY_ * s;
    x1 = std::min(x0 + s, mapW_);
    y1 = std::min(y0 + s, mapH_);
    middle = TilePosition(x0 + s / 2 - type.tileWidth() / 2, y0 + s / 2 - type.tileHeight() / 2);
  } else {
    x0 = std::max(0, cursor_.x - 8);
    y0 = std::max(0, cursor_.y - 8);
    x1 = std::min(mapW_, cursor_.x + 8);
    y1 = std::min(mapH_, cursor_.y + 8);
    middle = TilePosition(cursor_.x - type.tileWidth() / 2, cursor_.y - type.tileHeight() / 2);
  }
  auto inArea = [&](TilePosition p) { return p.x >= x0 && p.y >= y0 && p.x < x1 && p.y < y1; };
  // Spots it would most like: where it took off, then onto its own add-on.
  std::vector<TilePosition> favourites;
  if (auto it = liftedFrom_.find(b->getID()); it != liftedFrom_.end() && inArea(it->second))
    favourites.push_back(it->second);
  for (Unit a : Broodwar->self()->getUnits())
    if (unattached(a) && a->getType().whatBuilds().first == type) {
      const TilePosition p(a->getTilePosition().x - type.tileWidth(), a->getTilePosition().y - 1);
      if (inArea(p)) favourites.push_back(p);
    }
  auto fits = [&](TilePosition p) { return p.isValid() && !taken.count(p) && Broodwar->canBuildHere(p, type, nullptr, true); };
  for (TilePosition p : favourites)
    if (fits(p)) {
      if (withAddonRoom) *withAddonRoom = type.canBuildAddon();
      return p;
    }
  std::vector<TilePosition> spots;
  for (int y = y0; y + type.tileHeight() <= y1; ++y)
    for (int x = x0; x + type.tileWidth() <= x1; ++x) spots.push_back(TilePosition(x, y));
  std::sort(spots.begin(), spots.end(),
            [&](TilePosition a, TilePosition c) { return a.getApproxDistance(middle) < c.getApproxDistance(middle); });
  for (int pass = type.canBuildAddon() ? 0 : 1; pass < 2; ++pass)
    for (TilePosition p : spots)
      if (fits(p) && (pass == 1 || addonRoom(p, type))) {
        if (withAddonRoom) *withAddonRoom = pass == 0;
        return p;
      }
  if (why) {
    if (rts_ && !zoom_) fitOnSquare(type, squareX_, squareY_, why, nullptr);
    else *why = ctx_.t("BUILD_NO_ROOM");
  }
  return TilePositions::Invalid;
}

std::string Session::addonBlocker(Unit b) const {
  const TilePosition a = addonTile(b->getTilePosition(), b->getType());
  for (int dy = 0; dy < 2; ++dy)
    for (int dx = 0; dx < 2; ++dx) {
      const TilePosition t(a.x + dx, a.y + dy);
      if (!t.isValid()) return ctx_.t("ADDON_WHY_EDGE");
      if (!Broodwar->isBuildable(t)) return ctx_.t("ADDON_WHY_GROUND");
      if (Broodwar->hasCreep(t)) return ctx_.t("ADDON_WHY_CREEP");
      for (Unit u : Broodwar->getUnitsOnTile(t))
        if (u != b && !u->getType().canMove() && !u->isFlying()) return ctx_.t("ADDON_WHY_UNIT", {d_.name(u->getType())});
      if (!Broodwar->isExplored(t)) return ctx_.t("BUILD_UNEXPLORED");
    }
  return ctx_.t("BUILD_NO_ROOM");
}

void Session::addonElsewhere(Unit b, UnitType addon) {
  const std::string why = addonBlocker(b);
  const UnitType type = b->getType();
  if (!b->canLift()) {  // training something, say
    ctx_.audio.error();
    ctx_.say("ADDON_BUSY", {d_.name(addon), unitName(b), why});
    return;
  }
  // The nearest spot within 12 tiles with room for both.
  const TilePosition here = b->getTilePosition();
  TilePosition best = TilePositions::Invalid;
  int bestDist = INT_MAX;
  for (int dy = -12; dy <= 12; ++dy)
    for (int dx = -12; dx <= 12; ++dx) {
      const TilePosition p(here.x + dx, here.y + dy);
      const int d = std::max(std::abs(dx), std::abs(dy));
      if (d >= bestDist || !p.isValid()) continue;
      // Its own footprint counts as taken while it stands there; spots that
      // overlap it are skipped rather than guessed at.
      if (Broodwar->canBuildHere(p, type, nullptr, true) && addonRoom(p, type)) {
        best = p;
        bestDist = d;
      }
    }
  ctx_.note("addon", unitLabel(b) + " " + addon.getName() + ": no room (" + why + "), move to " +
                         (best.isValid() ? "(" + std::to_string(best.x) + "," + std::to_string(best.y) + ")" : "nowhere"));
  if (!best.isValid()) {
    ctx_.audio.error();
    ctx_.say("ADDON_NOWHERE", {d_.name(addon), unitName(b), why});
    return;
  }
  addonJobs_.erase(std::remove_if(addonJobs_.begin(), addonJobs_.end(),
                                  [&](const AddonJob& j) { return j.building == b->getID(); }),
                   addonJobs_.end());
  AddonJob j;
  j.building = b->getID();
  j.addon = addon;
  j.landAt = best;
  j.sinceMs = ctx_.nowMs;
  addonJobs_.push_back(j);
  watch(b);
  voiceYes();
  ctx_.say("ADDON_MOVING", {d_.name(addon), unitName(b), why,
                            squareName(best.x / squareSize(), best.y / squareSize())});
}

void Session::checkAddonJobs() {
  for (auto it = addonJobs_.begin(); it != addonJobs_.end();) {
    AddonJob& j = *it;
    Unit b = Broodwar->getUnit(j.building);
    auto done = [&] { it = addonJobs_.erase(it); };
    if (!b || !b->exists()) {
      done();
      continue;
    }
    const std::string name = unitName(b);
    if (ctx_.nowMs - j.sinceMs > kAddonGiveUpMs) {
      ctx_.note("addon", unitLabel(b) + " gave up: " + unitState(b));
      ctx_.audio.error();
      ctx_.announce("ADDON_GAVE_UP", {d_.name(j.addon), name});
      done();
      continue;
    }
    if (ctx_.nowMs - j.triedMs < 1000) {
      ++it;
      continue;
    }
    j.triedMs = ctx_.nowMs;
    bool ok = true;
    if (j.stage == 0) {  // lift off
      if (b->isLifted()) j.stage = 1;
      else ok = b->lift();
    }
    if (j.stage == 1 && b->isLifted()) {  // land where there's room
      if (b->getOrder() != Orders::BuildingLand) ok = b->land(j.landAt);
    }
    if (j.stage == 1 && !b->isLifted() && b->getTilePosition() == j.landAt && b->isIdle()) j.stage = 2;
    else if (j.stage == 1 && !b->isLifted() && b->getTilePosition() != j.landAt) {
      // Landed somewhere else (the spot was taken meanwhile): try the add-on here.
      j.stage = 2;
    }
    if (j.stage == 2) {
      ok = b->buildAddon(j.addon);
      ctx_.note("addon", unitLabel(b) + " build " + j.addon.getName() + ": " + (ok ? "accepted" : bwapiError()));
      if (ok) ctx_.announce("ADDON_STARTED", {d_.name(j.addon)});
      else {
        ctx_.audio.error();
        ctx_.announce("ADDON_NOWHERE", {d_.name(j.addon), name, addonBlocker(b)});
      }
      done();
      continue;
    }
    if (!ok) ctx_.note("addon", unitLabel(b) + " stage " + std::to_string(j.stage) + " refused: " + bwapiError());
    ++it;
  }
}

} // namespace bc
