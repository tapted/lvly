#pragma once

#include <string>

#include "obj.h"

namespace ui {

class Label : public Obj {
 public:
  struct Config {
    Obj::Config obj;
    std::string text;
  };

  explicit Label(const Config& config);
  ~Label() override = default;

  void set_text(const std::string& text);
};

}  // namespace ui