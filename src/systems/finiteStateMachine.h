#pragma once

#include <functional>
#include <vector>
namespace FSM {

struct State;

struct Transition {
  std::function<bool()> conditions;
  State *to = nullptr;
};

struct State {
  std::function<void()> onEnter;
  std::function<void()> onUpdate;
  std::function<void()> onExit;
  std::vector<Transition> transitions;
};

struct Machine {
  bool hasEnteredCurrentState = false;
  State *currentState = nullptr;

  void run();
};

} // namespace FSM
