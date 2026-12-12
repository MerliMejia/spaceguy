#include "finiteStateMachine.h"

namespace FSM {
void Machine::run() {
  if (currentState != nullptr) {
    if (currentState->onEnter && !currentState->hasEntered) {
      currentState->onEnter();
      currentState->hasEntered = true;
    }

    if (currentState->onUpdate) {
      currentState->onUpdate();
    }

    for (auto &transition : currentState->transitions) {
      if (transition.conditions()) {
        currentState->hasEntered = false;
        if (currentState->onExit) {
          currentState->onExit();
        }
        currentState = transition.to;
        break;
      }
    }
  }
}
} // namespace FSM
