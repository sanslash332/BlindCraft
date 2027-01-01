// SPDX-License-Identifier: MIT
#pragma once

#include <algorithm>
#include <optional>
#include <string>
#include <vector>

namespace bc {

// A speech cursor over a bounded list owned by the game. An unset cursor
// follows the newest row; browsing anchors a row across appends and evictions.
class MenuHistory {
 public:
  void update(const std::vector<std::string>& rows) {
    if (rows == rows_) return;
    if (cursor_ && !rows.empty()) {
      // Match the longest old suffix against the new prefix, not individual
      // text values: identical messages can occupy different rows.
      size_t shared = std::min(rows_.size(), rows.size());
      while (shared && !std::equal(rows_.end() - shared, rows_.end(), rows.begin())) --shared;
      const size_t removed = rows_.size() - shared;
      *cursor_ = *cursor_ < removed ? 0 : *cursor_ - removed;
    } else if (rows.empty()) {
      cursor_.reset();
    }
    rows_ = rows;
  }

  void move(bool older) {
    const auto at = position();
    if (!at) return;
    if (older && *at > 0) cursor_ = *at - 1;
    if (!older) {
      if (*at + 1 < rows_.size() - 1) cursor_ = *at + 1;
      else cursor_.reset();
    }
  }

  size_t size() const { return rows_.size(); }
  std::optional<size_t> position() const {
    if (rows_.empty()) return std::nullopt;
    return cursor_.value_or(rows_.size() - 1);
  }
  const std::string& row(size_t at) const { return rows_[at]; }

 private:
  std::vector<std::string> rows_;
  std::optional<size_t> cursor_;
};

} // namespace bc